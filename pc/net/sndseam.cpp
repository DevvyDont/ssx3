// pc/net/sndseam.cpp: the sound seam of online rollback (docs/online/ROLLBACK.md §6; DESIGN.md §4.3's sound row).
// Host build only.
//
// The sound subsystem (cSSXAudio and the src/sound units, EA's snd / Pathfinder / speech library, its driver thread)
// is outside the rollback set: its memory is in the presentation pool (every allocation made inside a seamed call,
// host/plat/rollset.c) or in kept ranges (its globals, pc/net/rollback.cpp), so a restore never takes it back. The
// simulation reaches it only through the seam: the functions of the subsystem that code outside it calls
// (sndseam_table.inc, tools/pc/sndseam_gen.py), which tools/pc/host_build.py links with --wrap: each call goes
// to the function's stub (sndseam_wrap.c, host/plat/seam.h), a test and a jump while the seam is off. Installed
// (rollback on), every call the main EE thread makes into the seam from outside it is:
//  - in a first-run race frame (cGame::update, from the hook update_begin to update_end): run, and recorded with the
//    frame: the function, the argument words it reads (addresses into the stack masked: a re-simulation runs on a
//    deeper stack), its result, and the handles of the sounds it started (SNDBANK_play, an inner seam);
//  - in a re-simulated frame: matched in order against the frame's record (a look-ahead of 8 calls). A matched call
//    is not run: its recorded result is returned, so the game objects end with the handles, flags and answers they
//    had, and nothing plays twice. A call that drew the game's presentation generator (cSoundSys::SndRand draws
//    BXrandom) leaves it as its first run did (round N0A3: the particles' draws that follow stay the same). A call
//    with no match (a misprediction changed the game) runs at once: a sound a corrected tick starts plays late, by
//    the re-simulation's length. Recorded calls the re-simulation did not make
//    are undone after the frame: the sounds they started stop (SNDstop). The frame's record becomes the re-simulated
//    one;
//  - anywhere else (the front end, the render's cSSXAudio::Update, loading): run, only counted as "inside" for the
//    pool.
//  - in the presentation scope (PcSndSeamPresentation, round R2D: pc/tracks' sounds, made on presented ticks only):
//    run inside, never recorded, so no re-simulation undoes them.
// Calls from inside the subsystem, and from other threads, always run. SSX3_SNDSEAM=0 leaves the seam out (the
// part 1 behaviour, for comparisons); SSX3_SNDSEAM_TEST=N treats every Nth matched call of a re-simulation as
// mispredicted (its sounds stopped, the call run again): the reconciliation's test.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../../host/plat/hostlog.h"
#include "../../host/plat/seam.h"
#include "nethub.h"
#include "sndseam.h"

// the seamed functions themselves (__real_; their types do not matter: only the addresses). Their --wrap stubs:
// sndseam_wrap.c.
#define SEAM(i, sym, words, inner) extern "C" char sndseam_##sym[] __asm__(PLAT_SEAM_PREFIX "__real_" #sym);
#include "sndseam_table.inc"
#undef SEAM

extern "C" int SNDstop(int handle);
extern "C" void PcNetGlueMusicTrace(const char* why);   // pc/net/netglue.cpp (round MU)
extern "C" unsigned int BXrandom[6];    // bx/bxrandom.cpp: the presentation generator (cSoundSys::SndRand draws it)

namespace {

/** A seamed function: its entry, name, the argument words a call is compared on, and whether it is inner. */
struct sSeamFn {
    void* entry;
    const char* name;
    int words;
    int inner;
};

#define SEAM(i, sym, words, inner) {sndseam_##sym, #sym, words, inner},
const sSeamFn kFns[] = {
#include "sndseam_table.inc"
};
#undef SEAM

enum {
    kFnCount = sizeof kFns / sizeof kFns[0],
    kRing = 2 * 60 + 8,             // as pc/net/rollback.cpp's ring of frames
    kWords = 8,
    kHandles = 4,
    kLookAhead = 8,
    kStackMark = 0x5EA45EA4,        // an argument word that pointed into the caller's stack
    kStarts = 16384,                // round N4B: the start log's entries (a power of 2)
};

/** Round N4B: a sound a race frame started (the start log: a snapshot's restore stops the later ones). */
struct sStart {
    unsigned int frame;
    int handle;                     // 0: stopped by a restore
};

/** One call into the seam, as a frame made it. */
struct sCall {
    int id;
    unsigned int args[kWords];
    sPlatSeamResult res;
    int handles[kHandles];          // the sounds it started (SNDBANK_play results)
    int nh;
    int bxSet;                      // the call drew BXrandom (cSoundSys::SndRand): its state after the call in bx
    unsigned int bx[6];
};

/** A frame's calls. */
struct sCalls {
    unsigned int frame;
    int n, cap;
    sCall* call;
};

struct sSeam {
    int on;
    int test;                       // SSX3_SNDSEAM_TEST=N
    sCalls ring[kRing];
    sCalls fresh;                   // the re-simulated frame's calls (then swapped into the ring)
    sCalls* rec;                    // the first-run frame being recorded, or 0
    sCalls* old;                    // the re-simulated frame's first-run record, or 0
    int resim, cursor;
    sCall* outer;                   // the call in progress at depth 0 (its result and handles go there)
    unsigned int bxBefore[6];       // BXrandom at the outer call's entry
    unsigned int recorded, replayed, mismatched, undone, stopped, other, testCount;
    int presentation;               // PcSndSeamPresentation
    unsigned int presented;
    unsigned int outerFrame;        // round N4B: the frame of the call in progress (its record's)
    sStart* starts;                 // round N4B: every handle a recorded call started, by frame (a ring of kStarts,
                                    // 128 KB: on the heap at the first start)
    unsigned int nStarts;           // entries written (the ring holds the newest kStarts)
    unsigned int lostFrame;         // the newest frame of an entry the ring overwrote (+ 1; 0: none)
    unsigned int forgot, forgotStopped;     // PcSndSeamForget: calls, sounds stopped
};

sSeam s;

sCall* Append(sCalls* c)
{
    if (c->n == c->cap) {
        c->cap = c->cap ? 2 * c->cap : 64;
        c->call = (sCall*)realloc(c->call, c->cap * sizeof *c->call);
        if (!c->call)
            HostFatal("sndseam", "out of host memory (%d calls)", c->cap);
    }
    sCall* r = &c->call[c->n++];
    memset(r, 0, sizeof *r);
    return r;
}

/** The call's compared words: the arguments it reads, an address into the stack replaced by a mark. */
void Key(sCall* c, int id, const unsigned int* args)
{
    unsigned int sp = (unsigned int)(unsigned long)args;
    c->id = id;
    for (int i = 0; i < kFns[id].words; i++)
        c->args[i] = args[i] - sp + 0x100000u < 0x200000u ? (unsigned int)kStackMark : args[i];
}

bool Same(const sCall& a, const sCall& b)
{
    return a.id == b.id && !memcmp(a.args, b.args, sizeof a.args);
}

/** Round N4B: the start log's entry of @p handle, among the newest 1024 (a recent frame's), set stopped. */
void Unlog(int handle)
{
    for (unsigned int i = 0; i < 1024 && i < s.nStarts && i < kStarts; i++)
        if (s.starts[(s.nStarts - 1 - i) & (kStarts - 1)].handle == handle) {
            s.starts[(s.nStarts - 1 - i) & (kStarts - 1)].handle = 0;
            return;
        }
}

/** Undoes a first-run call the re-simulation did not make: the sounds it started stop. */
void Undo(const sCall& c)
{
    s.undone++;
    for (int i = 0; i < c.nh; i++)
        if (c.handles[i] > 0) {
            SNDstop(c.handles[i]);
            Unlog(c.handles[i]);
            s.stopped++;
        }
}

int Decide(int id, const unsigned int* args, int depth, sPlatSeamResult* replay)
{
    if (kFns[id].inner)                     // SNDBANK_play inside a recorded call: note its handle
        return depth > 0 && s.outer ? kPlatSeamReport : kPlatSeamRun;
    if (depth > 0)
        return kPlatSeamRun;
    s.outer = 0;
    if (s.presentation) {                   // pc/tracks' presentation sounds: run inside, not recorded
        s.presented++;
        return kPlatSeamReport;
    }
    if (s.resim && s.old) {
        sCall key;
        memset(&key, 0, sizeof key);
        Key(&key, id, args);
        for (int k = s.cursor; k < s.old->n && k < s.cursor + kLookAhead; k++) {
            if (!Same(s.old->call[k], key))
                continue;
            if (s.test > 0 && ++s.testCount % (unsigned int)s.test == 0)
                break;                      // the test: as if mispredicted
            while (s.cursor < k)
                Undo(s.old->call[s.cursor++]);
            *Append(&s.fresh) = s.old->call[s.cursor++];
            *replay = s.fresh.call[s.fresh.n - 1].res;
            if (s.fresh.call[s.fresh.n - 1].bxSet)  // its draws of the presentation generator, as in its first run
                memcpy(BXrandom, s.fresh.call[s.fresh.n - 1].bx, sizeof BXrandom);
            s.replayed++;
            return kPlatSeamReplay;
        }
        s.mismatched++;
        s.outer = Append(&s.fresh);
        s.outerFrame = s.fresh.frame;
        *s.outer = key;
        memcpy(s.bxBefore, BXrandom, sizeof BXrandom);
        return kPlatSeamReport;
    }
    if (s.rec) {
        s.outer = Append(s.rec);
        s.outerFrame = s.rec->frame;
        Key(s.outer, id, args);
        memcpy(s.bxBefore, BXrandom, sizeof BXrandom);
        s.recorded++;
        return kPlatSeamReport;
    }
    s.other++;
    return kPlatSeamReport;                 // run, inside (the pool takes its allocations)
}

/**
 * Round MU: whether seamed function @p id moves the music (a song's start or stop, its state; the loading loop): its
 * calls are traced (PcNetGlueMusicTrace, after the call, under the function's name).
 */
bool MusicFn(int id)
{
    static signed char music[kFnCount + 1];
    if (!music[kFnCount]) {
        static const char* const kNames[] = {
            "InGameInit__9cSSXAudio", "InGameDeInit__9cSSXAudio", "StartLocationMusic__9cSSXAudioiiii",
            "CountdownBeep__9cSSXAudioi", "CountdownGateDrop__9cSSXAudio", "OnFinishEvent__9cSSXAudioP6cRider",
            "PartialRestart__9cSSXAudio", "RestartEvent__9cSSXAudio", "StartLoadingLoop__9cSSXAudio",
            "StopLoadingLoop__9cSSXAudiof", "StopSong__9cSSXAudio", "StartEventWithNoStartGate__9cSSXAudio",
            "HandleMusicEvent__9cSSXAudioii", "PlayPkTransSong__9cSSXAudio", "PauseSong__9cMusicSys", "ResumeSong__9cMusicSys"};
        for (int i = 0; i < kFnCount; i++) {
            music[i] = 0;
            for (unsigned int k = 0; k < sizeof kNames / sizeof kNames[0]; k++)
                music[i] |= !strcmp(kFns[i].name, kNames[k]);
        }
        music[kFnCount] = 1;
    }
    return music[id] != 0;
}

void Done(int id, const sPlatSeamResult* r)
{
    if (!kFns[id].inner && MusicFn(id))
        PcNetGlueMusicTrace(kFns[id].name);
    if (kFns[id].inner) {
        if (s.outer && s.outer->nh < kHandles)
            s.outer->handles[s.outer->nh++] = (int)r->eax;
        if (s.outer && (int)r->eax > 0) {   // round N4B: the start log
            if (!s.starts && !(s.starts = (sStart*)calloc(kStarts, sizeof *s.starts)))
                HostFatal("sndseam", "out of host memory (the start log)");
            sStart* e = &s.starts[s.nStarts++ & (kStarts - 1)];
            if (s.nStarts > kStarts && e->frame + 1 > s.lostFrame)
                s.lostFrame = e->frame + 1;
            e->frame = s.outerFrame;
            e->handle = (int)r->eax;
        }
        return;
    }
    if (s.outer) {
        s.outer->res = *r;
        if (memcmp(s.bxBefore, BXrandom, sizeof BXrandom)) {
            s.outer->bxSet = 1;
            memcpy(s.outer->bx, BXrandom, sizeof BXrandom);
        }
    }
    s.outer = 0;
}

/**
 * True when this process rolls back: SSX3_ROLLBACK, the sync test, or an online client (SSX3_CONNECT without
 * SSX3_SERVER, or round H2's process armed for the hub's races, PcNetHubWanted, as pc/net/netgame.cpp's Boot reads
 * them; that constructor turns rollback on only at the session's
 * start, and static initialisation runs in no set order between units, so the variables are read here).
 *
 * Round N1J: the online client was missing, so it rolled back without the seam. Its sound memory (the banks'
 * StaticSoundMem) stayed in the set, and every re-simulated frame ran its sound calls again: a looped sound started in
 * a re-simulated frame played twice, and the copy the game no longer knew outlived its bank. When the next location's
 * bank was loaded into the same memory, that voice's MicroTalk decoder read the new bytes as a raw-sample patch, wrote
 * thousands of samples past itself over EA's sound heap, and the mixer thread called a sample as a filter function
 * (docs/online/ROLLBACK.md §6.1).
 */
bool RollsBack()
{
    const char* e;
    if (((e = getenv("SSX3_ROLLBACK")) && atoi(e)) || ((e = getenv("SSX3_SYNCTEST")) && atoi(e) > 0))
        return true;
    const char* sv = getenv("SSX3_SERVER");
    const char* cn = getenv("SSX3_CONNECT");
    return (!(sv && *sv) && cn && *cn) || PcNetHubWanted();   // round H2: or armed for the hub's races
}

/** Installs the seam before the game runs, when this process rolls back (RollsBack; as host/plat/rollset.c's pool);
 * otherwise the stubs go straight to the functions. SSX3_SNDSEAM=0 leaves it out (comparisons only: online rollback
 * refuses to start without it, pc/net/rollback.cpp). */
struct sInstall {
    sInstall()
    {
        const char* e;
        if (!RollsBack() || ((e = getenv("SSX3_SNDSEAM")) && *e && !atoi(e)))
            return;
        s.test = (e = getenv("SSX3_SNDSEAM_TEST")) ? atoi(e) : 0;
        void* entries[kFnCount];
        for (int i = 0; i < kFnCount; i++)
            entries[i] = kFns[i].entry;
        PlatSeamInstall(entries, kFnCount, Decide, Done);
        s.on = 1;
    }
};

sInstall sInstallAtStart;

} // namespace

extern "C" int PcSndSeamOn(void)
{
    return s.on;
}

extern "C" void PcSndSeamFrameBegin(unsigned int frame)
{
    if (!s.on)
        return;
    s.rec = &s.ring[frame % kRing];
    s.rec->frame = frame;
    s.rec->n = 0;
}

extern "C" void PcSndSeamUpdateEnd(void)
{
    s.rec = 0;
}

extern "C" void PcSndSeamResimBegin(unsigned int frame)
{
    if (!s.on)
        return;
    s.rec = 0;
    s.old = &s.ring[frame % kRing];
    if (s.old->frame != frame)
        s.old = 0;                          // no record (cannot happen inside the ring): every call runs
    s.fresh.frame = frame;
    s.fresh.n = 0;
    s.cursor = 0;
    s.resim = 1;
}

extern "C" void PcSndSeamResimEnd(void)
{
    if (!s.on || !s.resim)
        return;
    s.resim = 0;
    if (!s.old)
        return;
    while (s.cursor < s.old->n)
        Undo(s.old->call[s.cursor++]);
    sCalls t = *s.old;                      // the frame's record becomes this run's
    *s.old = s.fresh;
    s.fresh = t;
    s.old = 0;
}

extern "C" int PcSndSeamCovers(unsigned int frame)
{
    return s.on && frame >= s.lostFrame;
}

extern "C" int PcSndSeamForget(unsigned int frame)
{
    int n = 0;
    if (!s.on)
        return 0;
    const unsigned int have = s.nStarts < kStarts ? s.nStarts : kStarts;
    for (unsigned int i = 0; i < have; i++) {
        sStart* e = &s.starts[(s.nStarts - 1 - i) & (kStarts - 1)];
        if (e->handle && e->frame >= frame) {
            SNDstop(e->handle);
            e->handle = 0;
            n++;
        }
    }
    for (int i = 0; i < kRing; i++)
        if (s.ring[i].frame >= frame)
            s.ring[i].n = 0;                // (their records are an abandoned timeline's: nothing replays them)
    s.forgot++;
    s.forgotStopped += n;
    return n;
}

extern "C" int PcSndSeamPresentation(int on)
{
    const int was = s.presentation;
    s.presentation = on;
    return was;
}

extern "C" void PcSndSeamStats(char* buf, int n)
{
    snprintf(buf, n, "sound seam %s: %u calls recorded, %u replayed, %u run in a re-simulation (no match), %u undone "
             "(%u sounds stopped), %u outside race frames, %u presentation; %u restores (%u sounds stopped)",
             s.on ? "on" : "off", s.recorded, s.replayed, s.mismatched, s.undone, s.stopped, s.other, s.presented,
             s.forgot, s.forgotStopped);
}
