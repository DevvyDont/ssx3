// pc/net/rollback.cpp: whole-state rollback of the simulation and its sync test (online N0a, part 1;
// notes/online/ROLLBACK.md, DESIGN.md §4.2.3, §4.3, §4.3.1, RESIDENCY.md H1-H3). Host build only.
//
// The rollback set is the game's memory: the arena up to its high-water mark (the presentation pool above it is
// outside, host/plat/rollset.c), the game's own .data / .bss (between the link's markers), the scratchpad and the VU
// memory. A point is the set's state at the entry of a game frame (cGame::update, hook update_begin, after
// cSSXApp::preUpdate fed the pads). Two kinds of state stay live instead of being taken back:
//  - across the restore (put back right after it): what the interrupts and the I/O threads write, the pad cache, the
//    EE timer's counters (TIMER_ticks, libticks) and the file layer (requests, the CDVD driver and its callback
//    thread's stack); cAppMan::TimerTick / FracTick are replayed (below) and then put back;
//  - across the whole rollback (saved before the restore, put back after the re-simulation): presentation state the
//    re-simulation must not change, the stream manager and the hull-page table (RESIDENCY H2), the stream foci, the
//    tags of the streamed images and light pages, BXrandom (each re-simulated frame starts from its first run's value:
//    its crowd / particle draws repeat), and the sound library's state (EA's snd globals and its heap): the
//    re-simulation's sound requests go to the restored copy and vanish with it. The stream manager's buffers and the
//    sound system's stream / FIFO buffers come from the presentation pool (host/plat/rollset.c), outside the set.
//
// Points are kept as a ring of journal entries (SSX3_ROLLBACK_SNAP=journal, Linux: the soft-dirty pages written in a
// frame, their contents before it from a shadow copy; =compare: the same journal, the written pages found by comparing
// with the shadow) or of full copies (=copy, the default on both hosts since N0A2). A restore to point g applies the
// entries from the newest back to g, each page once (the oldest content wins), or copies point g back.
//
// The re-simulation replays frames, not ticks (DESIGN §4.3.1): for each frame g..now-1 it sets the frame's recorded
// cAppMan::TimerTick and frame counter (the AI reads it), runs cGame::update (hooks world_pages / stream_refresh skip
// the page work, H3; hook stream_pause repeats the frame's stream pause decision), adds any vblank delivered meanwhile
// to the live timer, rotates cGarbageMan's can when the frame's render did, puts the next frame's pads (the cInputPad
// objects as preUpdate left them) and cAppMan::Tick in place, and closes the point again (re-simulated frames journal
// too). It must end on the target tick. The sound thread is held meanwhile (host/plat/audio.c PlatAudioHold; a rollback
// waits for a frame where the thread is idle).
//
// The sync test (SSX3_SYNCTEST=K, GGPO's SyncTest): at every frame entry, once K ticks of the race are recorded, roll
// back K ticks and re-simulate to the present; every re-simulated tick's state hash (pc/net/statehash, all groups but
// rand.bx) must equal its first run's, and the frame must simulate as many ticks as before. A difference is logged
// with the tick and the groups ("SYNC TEST FAILED"); SSX3_SYNCTEST_FATAL=1 makes it fatal. SSX3_ROLLBACK=1 runs the
// machinery (pool, records, points) without rolling back: the reference for the rendered-identity check.
//
// Options (environment; developer and test modes, read once): SSX3_SYNCTEST=K (1..60), SSX3_ROLLBACK=1,
// SSX3_ROLLBACK_SNAP=journal|compare|copy, SSX3_SYNCTEST_FROM=S (the first cAI::CurrentAIState taking part, default 4:
// the countdown), SSX3_ROLLBACK_LOG=N (the cost summary every N frames, default 600; 0 none), SSX3_SYNCTEST_PAUSE=N
// (every Nth first-run frame pauses as a stream stall would: the sync test of paused frames), SSX3_SYNCTEST_BX=scramble
// (re-simulated frames start from a scrambled BXrandom: the hash must still match, the simulation never reading it).
//
// The results gate (round N0F, notes/online/COVERAGE.md): the finish's game-flow change (cRaceHandler::OnUpdate's
// cGame::setState(kGFSM_Finishline), applied by the next frame's cGame::updateState) is held back while the tick that
// asked for it is not confirmed, so a predicted finish never starts the results; once confirmed, the frame that
// applies it is the first frame after that tick in every run (a rollback's re-simulation applies it there). On with
// rollback; SSX3_ROLLBACK_GATE=0 turns it off, SSX3_ROLLBACK_GATE_LAG=N makes the confirmed tick the newest one - N
// (default: K with the sync test, else 0; the online layer sets it with PcRollbackConfirm). SSX3_SYNCTEST_WRONG=N
// (the sync test's misprediction stand-in): every Nth rollback re-simulates with a wrong input (each pad held at its
// value from the frame before the window, as a prediction would), the next frame runs on from that state (a predicted
// frame), and the rollback after it goes back to the same point with the recorded input; its re-simulated ticks
// must match their first runs again, and the predicted frame's record takes the corrected hash.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "ealib/snd.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/garbageman.h"
#include "replay/replay.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "world/worldcache.h"

#include "../../host/gfx/nullgraphicsman.h"
#include "../../host/plat/arena.h"
#include "../../host/plat/audioout.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "rollback.h"
#include "sndseam.h"
#include "statehash.h"

// (no <stdlib.h>: its int64_t is not the game headers' one; host/plat/cheats.cpp does the same)
extern "C" char* getenv(const char* name);
extern "C" int atoi(const char* s);
extern "C" void* malloc(unsigned int n);
extern "C" void* realloc(void* p, unsigned int n);
extern "C" void free(void* p);
extern "C" void* calloc(unsigned int n, unsigned int size);
extern "C" int atexit(void (*fn)(void));

extern void* PadCache;                          // the pad cache (cPadCache, 0x2EFC): the timer interrupt fills it
extern int cGarbageMan_mCurCan;                 // cGarbageMan::mCurCan: the can the render rotates once a frame
extern "C" volatile int TIMER_ticks;            // ealib: the EE timer interrupt's counters
extern "C" volatile int libticks;
extern "C" unsigned int BXrandom[6];            // bx/bxrandom.cpp: the presentation's generator (cBxPseudoRng)
// EA's sound libraries' static state in hostdata (the ELF's order): snd, then Pathfinder (PATHI_) and speech (SPCHI_),
// up to the file layer's first variable (gFileSysOpts in .data, gFileDevice in .bss).
extern "C" char sndss[], gFileDevice[];         // .bss: sndss .. the codec's CODANew / CODADelete, PATHI_players
extern "C" char SNDSYS_getopts_ret[], gFileSysOpts[];   // .data: SNDSYS_getopts_ret .. SPCHI_randomHistory, opcount
// EA's system tasks (the timer's subscribers: the sound service runs from them) and the synchronous task tick.
extern "C" char systemtasksubs[0x100];
extern "C" int SYNCTASK_runTick;
// The sound units' own flags in hostdata (src/sound/ssxSFX.cpp: the long-air whoosh's state).
extern "C" int cSSXAudio_longAirFlag, cSSXAudio_prevLongAirFlag;
// The file layer's state (ealib: the async file requests, the STREAM and HLA request counters, the CDVD driver with its
// callback thread's stack): the loader and CDVD threads drive it.
extern "C" char pFileDeviceMem[], hashcollision[];

namespace {

enum {
    kPage = 4096,
    kMaxDepth = 60,                 // SSX3_SYNCTEST's limit (ticks)
    kRing = 2 * kMaxDepth + 8,      // frame records and points: catch-up and paused frames make more frames than ticks
    kMaxRanges = 12,
    kMaxKeep = 32,
    kPadBytes = 0x2A4,              // sizeof(cInputPad)
    kGroupBx = kStateHashGroupsPerRider * kStateHashRiders + 1,     // "rand.bx" (presentation: not compared)
    kMaxReports = 20,
};

enum eSnap { kSnapJournal, kSnapCompare, kSnapCopy };

/** An exact byte range [lo, hi). */
struct sRange {
    unsigned int lo, hi;
    const char* what;
};

/** One game frame, as its first run saw it (recorded at its entry; sims / hash at its tick_end). */
struct sFrameRec {
    int valid;
    const cAI* ai;                  // the race's AI (a rollback never crosses a race load)
    int aiTick, raceTick, aiState;
    int appTick;                    // cAppMan::Tick (the main loop raised it before the update)
    int timerTick;                  // cAppMan::TimerTick (the vblank interrupt's count)
    int frameCount;                 // the graphics manager's frame counter (DrawFrame)
    int can;                        // cGarbageMan::mCurCan
    unsigned int bx[6];             // BXrandom: the update's presentation draws (crowds, particles) start from it
    unsigned char pads[2][kPadBytes];   // SSXApp->InputPads[0..1] as preUpdate left them
    int sims;                       // ticks the frame simulated (tick_end): 0 or 1
    int paused;                     // cGame::IsStreamPaused after it (a stream pause), set at the next frame's entry
    unsigned long long hash;        // the state hash at its tick_end
    unsigned int groups[kStateHashGroups];
    int finishTick;                 // the results gate: the AI tick that asked for kGFSM_Finishline (-1 none), at entry
    int state;                      // cGame::mCurrentStateID at entry (the transitions' log)
};

/** A point's journal entry: the pages written during frame j, with their contents at point j. */
struct sJournal {
    unsigned int n, cap;
    unsigned int* page;             // the page's address; the range index in the low 12 bits' place is not needed:
    unsigned char* range;           // the set range each page belongs to (a page shared by two ranges is listed twice)
    char* data;                     // n × kPage bytes
};

/** Cost counters over a summary period. */
struct sCost {
    unsigned long long snapNs, snapMax, restoreNs, restoreMax, resimNs, resimMax, totalNs, totalMax;
    unsigned long long findNs, resetNs, bookNs, copyNs;    // a point's parts: find the written pages (pagemap read,
                                                            // or the compare), reset the tracking, bookkeeping, copies
    unsigned int frames, rollbacks, resimFrames, resimTicks, pages, pagesMax;
};

struct sRollback {
    int on;                         // -1 not read yet, 0 off, 1 on
    int depth;                      // the sync test's K (0: none)
    int snap;                       // eSnap
    int from;                       // the first AI state taking part
    int logEvery, fatal;
    int bxScramble;                 // SSX3_SYNCTEST_BX=scramble: re-simulated frames start from a different BXrandom
    int testPause;                  // SSX3_SYNCTEST_PAUSE=N: every Nth first-run race frame pauses (a stall's stand-in)
    unsigned int pausedFrames;      // first-run frames paused (a stall, or the test's)
    int active;                     // the ring holds points of the current race
    unsigned int ring;              // the points kept: kRing (journal modes), K + 10 full copies (copy mode)
    int inResim;
    unsigned int resimFrame;        // the frame being re-simulated
    int resimSims;
    unsigned int frame;             // the next frame's number
    unsigned int base;              // the oldest frame with a point
    unsigned int cur;               // the current (first-run) frame
    const cAI* ai;
    sRange set[kMaxRanges];
    int nset;
    unsigned int setBytes, setPages;
    unsigned int pageBase[kMaxRanges];  // each range's first page index in the shadow / bitmap
    unsigned int tracked[kMaxRanges][2];    // the page-rounded ranges for the write tracking
    sRange keepA[kMaxKeep], keepB[kMaxKeep];
    int nkeepA, nkeepB;
    char* keepBuf;
    unsigned char* noteBuf;         // the noted presentation ranges' live values during a rollback (KeepNotes)
    unsigned int noteCap;
    int notes;
    unsigned int keepBytes;
    sFrameRec rec[kRing];
    char* shadow;                   // journal modes: the set's pages at the newest point
    sJournal jr[kRing];
    char* copies[kRing];            // copy mode
    unsigned int* dirty;
    unsigned char* seen;
    sCost cost, total;
    unsigned int failures, bxDraws, reports, deferred;
    const char* diffDir;            // SSX3_SYNCTEST_DIFF=DIR: the state a re-simulation does not reproduce
    char* diffRef;                  // the set at the newest point, before the restore
    unsigned short* diffCount;      // per word of the set: the rollbacks after which it differed
    unsigned int diffRollbacks;
    int gate;                       // the results gate on (SSX3_ROLLBACK_GATE, default 1)
    int gateLag;                    // SSX3_ROLLBACK_GATE_LAG: the confirmed tick is the newest - this (-1: K)
    int confirmed;                  // the newest confirmed AI tick (PcRollbackConfirm, or the lag's stand-in)
    int confirmedSet;               // PcRollbackConfirm was called: the lag's stand-in is off
    int finishTick;                 // the AI tick that asked for kGFSM_Finishline (-1 none); frame records keep it
    int held;                       // the state the gate holds back during the current update (0 none)
    int lastState;                  // cGame::mCurrentStateID at the last update's end (the transitions' log)
    unsigned int holds, releases, releasesResim, transitions;
    int wrong;                      // SSX3_SYNCTEST_WRONG=N: every Nth rollback re-simulates with a wrong input
    int inWrong;                    // the current re-simulation is the wrong one
    int wrongPending;               // the next rollback is the correction (back to wrongG)
    unsigned int wrongG, wrongF;    // the wrong rollback's first frame, and the frame that ran on from its state
    unsigned int wrongCount, wrongRollbacks, wrongTicks, wrongDiffer, wrongFixed, wrongSkipped;
};

sRollback s = {-1};

unsigned long long Now()
{
    return HostMonotonicNs();
}

const char* SnapName(int m)
{
    return m == kSnapJournal ? "journal" : m == kSnapCompare ? "compare" : "copy";
}

/** The frame record of frame @p f (the ring's slot). */
sFrameRec& Rec(unsigned int f)
{
    return s.rec[f % kRing];
}

cNullGraphicsMan* Gfx()
{
    return static_cast<cNullGraphicsMan*>(static_cast<cGraphicsMan*>(GrMan));
}

void AddRange(sRange* list, int* n, int max, unsigned int lo, unsigned int hi, const char* what)
{
    if (hi <= lo)
        return;
    if (*n == max)
        HostFatal("rollback", "too many ranges (%s)", what);
    list[*n].lo = lo;
    list[*n].hi = hi;
    list[*n].what = what;
    (*n)++;
}

template <class T> void AddObject(sRange* list, int* n, const T* p, unsigned int bytes, const char* what)
{
    unsigned int a = (unsigned int)(unsigned long)p;
    AddRange(list, n, kMaxKeep, a, a + bytes, what);
}

void Summary(const char* when);

void DiffWrite();

void AtExit()
{
    if (s.on > 0)
        Summary("at exit");
    if (s.on > 0 && s.diffDir)
        DiffWrite();
}

void Init()
{
    const char* e;
    s.on = 0;
    s.depth = (e = getenv("SSX3_SYNCTEST")) ? atoi(e) : 0;
    if (s.depth < 0 || s.depth > kMaxDepth)
        HostFatal("rollback", "SSX3_SYNCTEST=%d: 0..%d ticks", s.depth, kMaxDepth);
    if (s.depth == 0 && !((e = getenv("SSX3_ROLLBACK")) && atoi(e)))
        return;
    if (!PlatPresPoolOn())
        HostFatal("rollback", "the presentation pool is off (SSX3_PRES_POOL=0): hull pages would be in the game heap");
    // full copies on both hosts (round N0A2, ROLLBACK.md §8: on Linux the journal's clear_refs walk made its frame-time
    // p99 worse than the copy's); SSX3_ROLLBACK_SNAP=journal / compare for comparisons
    s.snap = kSnapCopy;
    if ((e = getenv("SSX3_ROLLBACK_SNAP")) && *e)
        s.snap = !strcmp(e, "copy") ? kSnapCopy : !strcmp(e, "compare") ? kSnapCompare : kSnapJournal;
    s.from = (e = getenv("SSX3_SYNCTEST_FROM")) ? atoi(e) : AIS_Countdown;
    s.logEvery = (e = getenv("SSX3_ROLLBACK_LOG")) ? atoi(e) : 600;
    s.fatal = (e = getenv("SSX3_SYNCTEST_FATAL")) ? atoi(e) : 0;
    s.testPause = (e = getenv("SSX3_SYNCTEST_PAUSE")) ? atoi(e) : 0;
    s.bxScramble = (e = getenv("SSX3_SYNCTEST_BX")) && !strcmp(e, "scramble");
    s.diffDir = (e = getenv("SSX3_SYNCTEST_DIFF")) && *e ? e : 0;
    s.gate = (e = getenv("SSX3_ROLLBACK_GATE")) && *e ? atoi(e) : 1;
    s.gateLag = (e = getenv("SSX3_ROLLBACK_GATE_LAG")) && *e ? atoi(e) : -1;
    s.wrong = (e = getenv("SSX3_SYNCTEST_WRONG")) ? atoi(e) : 0;
    s.finishTick = -1;
    s.lastState = -1;

    s.on = 1;
    atexit(AtExit);
    HostLog("rollback", "on: sync test %d ticks, snapshots %s, from AI state %d", s.depth, SnapName(s.snap), s.from);
}

/** The rollback set and the kept-live ranges for the race whose world is @p game's (at activation). */
void BuildRanges(cGame* game)
{
    unsigned int lo, hi, poolLo, poolHi, top, data[4][2];
    int i, n;
    s.nset = 0;
    PlatArenaRange(&lo, &hi);
    PlatPresPoolRange(&poolLo, &poolHi);
    top = ((PlatArenaHighWater() + kPage - 1) & ~(kPage - 1)) + 0x100000;   // + 1 MB for the race's growth
    top = top < poolLo ? top : poolLo;
    AddRange(s.set, &s.nset, kMaxRanges, lo, top, "arena");
    n = PlatGameDataRanges(data, 4);
    for (i = 0; i < n; i++)
        AddRange(s.set, &s.nset, kMaxRanges, data[i][0], data[i][1], "game data");
    AddRange(s.set, &s.nset, kMaxRanges, 0x70000000u, 0x70004000u, "scratchpad");
    AddRange(s.set, &s.nset, kMaxRanges, 0x11000000u, 0x11010000u, "VU memory");
    s.setBytes = s.setPages = 0;
    for (i = 0; i < s.nset; i++) {
        s.tracked[i][0] = s.set[i].lo & ~(kPage - 1u);
        s.tracked[i][1] = (s.set[i].hi + kPage - 1) & ~(kPage - 1u);
        s.pageBase[i] = s.setPages;
        s.setPages += (s.tracked[i][1] - s.tracked[i][0]) / kPage;
        s.setBytes += s.set[i].hi - s.set[i].lo;
    }
    // kept live across the restore: what the interrupts write
    s.nkeepA = s.nkeepB = 0;
    AddObject(s.keepA, &s.nkeepA, (const char*)PadCache, 0x2EFC, "pad cache");
    AddObject(s.keepA, &s.nkeepA, &TIMER_ticks, 4, "TIMER_ticks");
    AddObject(s.keepA, &s.nkeepA, &libticks, 4, "libticks");
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)pFileDeviceMem,
             (unsigned int)(unsigned long)hashcollision, "file layer");
    // the sound subsystem (pc/net/sndseam.cpp): its heap objects are in the pool; its globals stay live, put back
    // before the re-simulation, which may run a mispredicted sound call against them
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)sndss, (unsigned int)(unsigned long)gFileDevice,
             "snd .bss");
    AddRange(s.keepA, &s.nkeepA, kMaxKeep, (unsigned int)(unsigned long)SNDSYS_getopts_ret,
             (unsigned int)(unsigned long)gFileSysOpts, "snd .data");
    AddObject(s.keepA, &s.nkeepA, systemtasksubs, sizeof systemtasksubs, "system tasks");
    AddObject(s.keepA, &s.nkeepA, &SYNCTASK_runTick, 4, "sync task tick");
    AddObject(s.keepA, &s.nkeepA, &cSSXAudio_longAirFlag, 4, "sound flags");
    AddObject(s.keepA, &s.nkeepA, &cSSXAudio_prevLongAirFlag, 4, "sound flags");
    if (sndgs.mm && (unsigned int)(unsigned long)sndgs.mm < s.set[0].hi)
        AddObject(s.keepA, &s.nkeepA, (const char*)sndgs.mm, (unsigned int)sndgs.mm->heapsize, "snd heap");
    // kept live across the whole rollback: presentation and sound
    cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    if (wc && wc->m_pSharedCacheTable) {
        AddObject(s.keepB, &s.nkeepB, &wc->m_StreamMan, sizeof wc->m_StreamMan, "stream manager");
        AddRange(s.keepB, &s.nkeepB, kMaxKeep, (unsigned int)(unsigned long)&wc->m_uiNumHullPage,
                 (unsigned int)(unsigned long)(&wc->m_iTouchStaleAge + 1), "hull page table");
        AddObject(s.keepB, &s.nkeepB, &wc->m_WorldView.m_StreamFocus[0], sizeof wc->m_WorldView.m_StreamFocus,
                  "stream foci");
        for (i = kBxStreamData_Image; i <= kBxStreamData_LightPage; i++) {
            const tWorldCacheDataTable& t = wc->m_pSharedCacheTable->m_pCacheTable[i];
            AddObject(s.keepB, &s.nkeepB, t.m_pDataTag, t.m_uiNumTag * sizeof *t.m_pDataTag, "streamed tags");
        }
    }
    AddObject(s.keepB, &s.nkeepB, BXrandom, sizeof(unsigned int) * 6, "BXrandom");
    // the riders' surface-sound state, which the sound callbacks of cSSXAudio::Update write in the render
    // (HandleGlide / HandleAIGlide / HandleCarve: the glide loop restarts when the surface differs from LastSnowType)
    for (i = 0; i < game->AI->NumberOfRidersAllocated && i < 6; i++)
        if (const cRider* r = game->AI->Riders[i])
            AddRange(s.keepB, &s.nkeepB, kMaxKeep, (unsigned int)(unsigned long)&r->LastMotionType[0],
                     (unsigned int)(unsigned long)(&r->LastSnowType[1] + 1), "rider sound state");
    s.keepBytes = 0;
    for (i = 0; i < s.nkeepA; i++)
        s.keepBytes += s.keepA[i].hi - s.keepA[i].lo;
    for (i = 0; i < s.nkeepB; i++)
        s.keepBytes += s.keepB[i].hi - s.keepB[i].lo;
    free(s.keepBuf);
    s.keepBuf = (char*)malloc(s.keepBytes);
    if (!s.keepBuf)
        HostFatal("rollback", "out of host memory (kept ranges, %u bytes)", s.keepBytes);
    HostLog("rollback", "set: %d ranges, %.1f MB (arena %#x..%#x); kept live: %d + %d ranges, %u KB", s.nset,
            s.setBytes / 1048576.0, s.set[0].lo, s.set[0].hi, s.nkeepA, s.nkeepB, s.keepBytes / 1024);
}

/** Saves (@p save) or puts back the kept ranges @p list into / from keepBuf at @p off; returns the next offset. */
unsigned int Keep(const sRange* list, int n, unsigned int off, int save)
{
    for (int i = 0; i < n; i++) {
        unsigned int len = list[i].hi - list[i].lo;
        if (save)
            memcpy(s.keepBuf + off, (const void*)(unsigned long)list[i].lo, len);
        else
            memcpy((void*)(unsigned long)list[i].lo, s.keepBuf + off, len);
        off += len;
    }
    return off;
}

/**
 * Saves (@p save) or puts back the presentation ranges the render noted in game memory (host/plat/rollset.c
 * PlatPresNote: the light halos' occlusion), into / from noteBuf: kept live like keepB.
 */
void KeepNotes(int save)
{
    const unsigned int* addr;
    const unsigned char* bytes;
    int n = PlatPresNotes(&addr, &bytes);
    if (save && s.noteCap < (unsigned int)n * 255u) {
        s.noteCap = (unsigned int)n * 255u + 4096u;
        s.noteBuf = (unsigned char*)realloc(s.noteBuf, s.noteCap);
        if (!s.noteBuf)
            HostFatal("rollback", "out of host memory (%u bytes of noted ranges)", s.noteCap);
    }
    s.notes = save ? n : s.notes;
    unsigned int off = 0;
    for (int i = 0; i < s.notes; i++) {
        if (save)
            memcpy(s.noteBuf + off, (const void*)(unsigned long)addr[i], bytes[i]);
        else
            memcpy((void*)(unsigned long)addr[i], s.noteBuf + off, bytes[i]);
        off += bytes[i];
    }
}

/** The shadow / bitmap index of page @p page of set range @p r. */
unsigned int PageIndex(int r, unsigned int page)
{
    return s.pageBase[r] + (page - s.tracked[r][0]) / kPage;
}

/** Copies page @p page of range @p r from @p src to the live memory, the bytes inside the range only. */
void PutPage(int r, unsigned int page, const char* src)
{
    unsigned int a = page > s.set[r].lo ? page : s.set[r].lo;
    unsigned int b = page + kPage < s.set[r].hi ? page + kPage : s.set[r].hi;
    memcpy((void*)(unsigned long)a, src + (a - page), b - a);
}

/** Copies the whole set (exact ranges) to @p dst, packed. */
void CopySet(char* dst)
{
    for (int i = 0; i < s.nset; i++) {
        memcpy(dst, (const void*)(unsigned long)s.set[i].lo, s.set[i].hi - s.set[i].lo);
        dst += s.set[i].hi - s.set[i].lo;
    }
}

/** SSX3_SYNCTEST_DIFF: counts the set's words that differ from @p ref (a CopySet image) after a re-simulation. */
void DiffCount(const char* ref)
{
    unsigned int w = 0;
    s.diffRollbacks++;
    for (int i = 0; i < s.nset; i++) {
        const unsigned int* live = (const unsigned int*)(unsigned long)s.set[i].lo;
        unsigned int n = (s.set[i].hi - s.set[i].lo) / 4;
        for (unsigned int k = 0; k < n; k++, w++, ref += 4)
            if (live[k] != *(const unsigned int*)ref && s.diffCount[w] < 0xFFFF)
                s.diffCount[w]++;
        ref += (s.set[i].hi - s.set[i].lo) & 3;
    }
}

/** SSX3_SYNCTEST_DIFF: DIR/diff.txt (runs of differing words: lo hi max-count range) and an arena dump. */
void DiffWrite()
{
    char path[512];
    snprintf(path, sizeof path, "%s/diff.txt", s.diffDir);
    FILE* f = fopen(path, "w");
    if (!f || !s.diffCount)
        return;
    fprintf(f, "# rollbacks %u\n", s.diffRollbacks);
    unsigned int w = 0;
    for (int i = 0; i < s.nset; i++) {
        unsigned int n = (s.set[i].hi - s.set[i].lo) / 4, k = 0;
        while (k < n) {
            if (!s.diffCount[w + k]) {
                k++;
                continue;
            }
            unsigned int a = k, mx = 0;
            while (k < n && s.diffCount[w + k]) {
                mx = s.diffCount[w + k] > mx ? s.diffCount[w + k] : mx;
                k++;
            }
            fprintf(f, "%#x %#x %u %s\n", s.set[i].lo + a * 4, s.set[i].lo + k * 4, mx, s.set[i].what);
        }
        w += n;
    }
    fclose(f);
    PlatArenaDump(s.diffDir);
}

/** Copies a packed CopySet image back over the set. */
void PutSet(const char* src)
{
    for (int i = 0; i < s.nset; i++) {
        memcpy((void*)(unsigned long)s.set[i].lo, src, s.set[i].hi - s.set[i].lo);
        src += s.set[i].hi - s.set[i].lo;
    }
}

/**
 * The written pages since the last call (journal modes) into s.dirty, the tracking reset for the next call.
 * @param resetAt  if not null, receives the time (Now) between the find and the reset
 * @return the number of pages
 */
unsigned int WrittenPages(unsigned long long* resetAt = 0)
{
    unsigned int n = 0;
    if (s.snap == kSnapJournal) {
        int got = PlatWrittenPagesIn(s.tracked, s.nset, s.dirty, s.setPages * 2);
        if (resetAt)
            *resetAt = Now();
        if (got < 0 || PlatWrittenPagesReset() < 0)
            HostFatal("rollback", "write tracking unavailable (SSX3_ROLLBACK_SNAP=compare or copy)");
        return (unsigned int)got;
    }
    for (int r = 0; r < s.nset; r++)        // compare: the pages that differ from the shadow
        for (unsigned int p = s.tracked[r][0]; p < s.tracked[r][1]; p += kPage)
            if (memcmp((const void*)(unsigned long)p, s.shadow + (unsigned long)PageIndex(r, p) * kPage, kPage))
                s.dirty[n++] = p;
    if (resetAt)
        *resetAt = Now();
    return n;
}

/** Makes room for @p n pages in journal entry @p j. */
void JournalReserve(sJournal& j, unsigned int n)
{
    if (n <= j.cap)
        return;
    j.cap = n > 2 * j.cap ? n : 2 * j.cap;
    j.page = (unsigned int*)realloc(j.page, j.cap * sizeof *j.page);
    j.range = (unsigned char*)realloc(j.range, j.cap);
    j.data = (char*)realloc(j.data, (unsigned long)j.cap * kPage);
    if (!j.page || !j.range || !j.data)
        HostFatal("rollback", "out of host memory (journal, %u pages)", j.cap);
}

/**
 * Closes point @p f: the journal entry of frame f - 1 (the pages it wrote, with their contents at point f - 1, the
 * shadow then following the live pages), or a full copy at point f. Its four parts are timed apart (sCost).
 */
void ClosePoint(unsigned int f)
{
    unsigned long long t0 = Now(), t1 = t0, t2 = t0, t3 = t0;
    unsigned int pages = 0;
    if (s.snap == kSnapCopy) {
        CopySet(s.copies[f % s.ring]);
    } else {
        sJournal& j = s.jr[(f - 1) % kRing];
        unsigned int n = WrittenPages(&t1);
        t2 = Now();
        j.n = 0;
        JournalReserve(j, n * 2);           // a page shared by two ranges is listed twice
        for (unsigned int i = 0; i < n; i++)
            for (int r = 0; r < s.nset; r++)
                if (s.dirty[i] >= s.tracked[r][0] && s.dirty[i] < s.tracked[r][1]) {
                    j.page[j.n] = s.dirty[i];
                    j.range[j.n++] = (unsigned char)r;
                }
        t3 = Now();
        for (unsigned int i = 0; i < j.n; i++) {
            char* shadowPage = s.shadow + (unsigned long)PageIndex(j.range[i], j.page[i]) * kPage;
            memcpy(j.data + (unsigned long)i * kPage, shadowPage, kPage);       // the page at point f - 1
            memcpy(shadowPage, (const void*)(unsigned long)j.page[i], kPage);   // the shadow follows the live page
        }
        pages = j.n;
    }
    unsigned long long t4 = Now(), dt = t4 - t0;
    if (s.snap == kSnapCopy) {
        s.cost.copyNs += dt;
    } else {
        s.cost.findNs += t1 - t0;
        s.cost.resetNs += t2 - t1;
        s.cost.bookNs += t3 - t2;
        s.cost.copyNs += t4 - t3;
    }
    s.cost.snapNs += dt;
    s.cost.snapMax = dt > s.cost.snapMax ? dt : s.cost.snapMax;
    s.cost.pages += pages;
    s.cost.pagesMax = pages > s.cost.pagesMax ? pages : s.cost.pagesMax;
}

/** Restores the set to point @p g from the newest point @p f (journal: entries g .. f - 1, each page once). */
void RestorePoint(unsigned int g, unsigned int f)
{
    if (s.snap == kSnapCopy) {
        PutSet(s.copies[g % s.ring]);
        return;
    }
    memset(s.seen, 0, (s.setPages + 7) / 8);
    unsigned int n = WrittenPages();        // written since point f (normally none): back to the shadow
    for (unsigned int i = 0; i < n; i++)
        for (int r = 0; r < s.nset; r++)
            if (s.dirty[i] >= s.tracked[r][0] && s.dirty[i] < s.tracked[r][1])
                PutPage(r, s.dirty[i], s.shadow + (unsigned long)PageIndex(r, s.dirty[i]) * kPage);
    for (unsigned int t = g; t < f; t++) {
        const sJournal& j = s.jr[t % kRing];
        for (unsigned int i = 0; i < j.n; i++) {
            unsigned int k = PageIndex(j.range[i], j.page[i]);
            if (s.seen[k / 8] & (1 << (k % 8)))
                continue;
            s.seen[k / 8] |= (unsigned char)(1 << (k % 8));
            const char* old = j.data + (unsigned long)i * kPage;
            PutPage(j.range[i], j.page[i], old);
            memcpy(s.shadow + (unsigned long)k * kPage, old, kPage);
        }
    }
    WrittenPages();                         // the restore's own writes: the shadow already holds them
}

void Deactivate()
{
    s.active = 0;
    s.ai = 0;
    PlatPresNotesClear();                   // the race's world goes
}

/** Starts the ring at point @p f of the race @p game runs: the set, the shadow (or the first copy). */
void Activate(cGame* game, unsigned int f)
{
    BuildRanges(game);
    s.ring = kRing;
    if (s.snap == kSnapCopy) {
        // the frames a K-tick window spans (paused frames add to it); a 32-bit host holds K + 10 full copies
        s.ring = s.depth + 10 + (s.testPause > 0 ? s.depth / s.testPause + 2 : 0);
        for (unsigned int i = 0; i < s.ring; i++) {
            free(s.copies[i]);
            s.copies[i] = (char*)malloc(s.setBytes);
            if (!s.copies[i])
                HostFatal("rollback", "out of host memory (%u full copies of %u bytes)", s.ring, s.setBytes);
        }
    } else {
        free(s.shadow);
        free(s.dirty);
        free(s.seen);
        s.shadow = (char*)malloc(s.setPages * kPage);
        s.dirty = (unsigned int*)malloc(s.setPages * 2 * sizeof *s.dirty);
        s.seen = (unsigned char*)malloc((s.setPages + 7) / 8);
        if (!s.shadow || !s.dirty || !s.seen)
            HostFatal("rollback", "out of host memory (shadow, %u pages)", s.setPages);
        for (int r = 0; r < s.nset; r++)
            memcpy(s.shadow + (unsigned long)s.pageBase[r] * kPage, (const void*)(unsigned long)s.tracked[r][0],
                   s.tracked[r][1] - s.tracked[r][0]);
        if (s.snap == kSnapJournal)
            WrittenPages();                 // tracking starts at this point
    }
    if (s.snap == kSnapCopy)
        CopySet(s.copies[f % s.ring]);
    if (s.diffDir) {
        free(s.diffRef);
        free(s.diffCount);
        s.diffRef = (char*)malloc(s.setBytes);
        s.diffCount = (unsigned short*)calloc(s.setBytes / 4 + s.nset, sizeof *s.diffCount);
        if (!s.diffRef || !s.diffCount)
            HostFatal("rollback", "out of host memory (SSX3_SYNCTEST_DIFF)");
    }
    s.active = 1;
    s.ai = game->AI;
    s.base = f;
    HostLog("rollback", "race frames from frame %u (AI tick %d, state %d)", f, game->AI->AITick,
            game->AI->CurrentAIState);
}

/**
 * True for a frame the rollback takes part in: a race with riders, its AI state from s.from on, and the replay
 * recording or starting the race (tReplayState kGameRecording, kPreRace .. kStartRace1): the post-race replay (the
 * playback states, kReplayEnd .. kReplayInit) plays the recorded race again with the same cAI from AI tick 1; it is
 * presentation, and its AI ticks run backwards against the ring's. The game flow must be in the race: the gate, riding
 * or the finish line (kGFSM_Gate .. kGFSM_Finishline); PostEvent's results and replay, End and the next heat's
 * reload are not (a restore there would put back a race the game is tearing down).
 */
bool Eligible(cGame* game)
{
    const cAI* ai = game ? game->AI : 0;
    int replay = game && game->Replay ? game->Replay->State : kGameRecording;
    return ai && ai->NumberOfRidersAllocated > 0 && ai->Riders[0] && ai->CurrentAIState >= s.from
           && SSXApp && SSXApp->InputPads[0] && SSXApp->InputPads[1] && game->World
           && (replay == kGameRecording || (replay >= kPreRace && replay <= kStartRace1))
           && game->mCurrentStateID >= kGFSM_Gate && game->mCurrentStateID <= kGFSM_Finishline;
}

void Record(cGame* game, unsigned int f)
{
    sFrameRec& r = Rec(f);
    const cAI* ai = game->AI;
    r.valid = 1;
    r.ai = ai;
    r.aiTick = ai->AITick;
    r.raceTick = ai->EventTimerTick;
    r.aiState = ai->CurrentAIState;
    r.appTick = cAppMan_TheAppMan->Tick;
    r.timerTick = cAppMan_TheAppMan->TimerTick;
    r.frameCount = GrMan->getCurrentFrameCount();
    r.can = cGarbageMan_mCurCan;
    memcpy(r.bx, BXrandom, sizeof r.bx);
    for (int i = 0; i < 2; i++)
        memcpy(r.pads[i], SSXApp->InputPads[i], kPadBytes);
    r.sims = 0;
    r.hash = 0;
    r.finishTick = s.finishTick;
    r.state = game->mCurrentStateID;
}

/** Logs a sync test failure: the frame, its ticks and what differs. */
void Fail(unsigned int g, const char* fmt, int a, int b)
{
    s.failures++;
    if (s.reports++ < kMaxReports) {
        const sFrameRec& r = Rec(s.resimFrame);
        char what[160];
        snprintf(what, sizeof what, fmt, a, b);
        HostLog("rollback", "SYNC TEST FAILED: frame %u (AI tick %d, race tick %d), rollback to frame %u: %s",
                s.resimFrame, r.aiTick, r.raceTick, g, what);
    }
    if (s.fatal)
        HostFatal("rollback", "SSX3_SYNCTEST_FATAL: the sync test failed");
}

/**
 * Rolls back from point @p f to point @p g and re-simulates frames g .. f - 1 with their recorded inputs.
 * @return false when the sound thread is busy (nothing done: the caller tries at a later frame)
 */
bool Rollback(cGame* game, unsigned int g, unsigned int f)
{
    if (!PlatAudioHold(1)) {
        s.deferred++;
        return false;
    }
    unsigned long long t0 = Now();
    cAppMan* app = cAppMan_TheAppMan;
    unsigned int off = Keep(s.keepA, s.nkeepA, 0, 1);
    Keep(s.keepB, s.nkeepB, off, 1);
    KeepNotes(1);
    if (s.diffDir)
        CopySet(s.diffRef);
    int liveTimer = app->TimerTick, liveFrames = GrMan->getCurrentFrameCount();
    float liveFrac = app->FracTick;
    RestorePoint(g, f);
    Keep(s.keepA, s.nkeepA, 0, 0);
    s.finishTick = Rec(g).finishTick;
    unsigned char wrongPads[2][kPadBytes];
    if (s.inWrong)                          // the prediction: each pad held at its value before the window
        memcpy(wrongPads, Rec(g != s.base ? g - 1 : g).pads, sizeof wrongPads);
    unsigned long long t1 = Now();
    s.inResim = 1;
    for (unsigned int j = g; j < f; j++) {
        const sFrameRec& r = Rec(j);
        const sFrameRec& next = Rec(j + 1);
        s.resimFrame = j;
        s.resimSims = 0;
        app->TimerTick = r.timerTick;
        Gfx()->setFrameCount(r.frameCount);
        memcpy(BXrandom, r.bx, sizeof r.bx);             // its presentation draws as in its first run
        if (s.bxScramble)                                   // the test that the simulation never reads BXrand
            for (int i = 0; i < 6; i++)
                BXrandom[i] ^= 0x9E3779B9u * (j + 1 + i);
        if (s.inWrong)
            for (int i = 0; i < 2; i++)
                memcpy(SSXApp->InputPads[i], wrongPads[i], kPadBytes);
        PcSndSeamResimBegin(j);
        game->update();
        PcSndSeamResimEnd();
        liveTimer += app->TimerTick - r.timerTick;          // vblanks delivered during the update
        if (s.resimSims != r.sims && !s.inWrong)
            Fail(g, "the frame simulated %d ticks; its first run %d", s.resimSims, r.sims);
        if (memcmp(r.bx, BXrandom, sizeof r.bx))
            s.bxDraws++;                                    // frames whose update drew BXrand (presentation)
        if (next.can != cGarbageMan_mCurCan)
            cGarbageMan::Update();                          // the frame's render rotated the cans
        for (int i = 0; i < 2; i++)
            memcpy(SSXApp->InputPads[i], next.pads[i], kPadBytes);
        app->Tick = next.appTick;
        ClosePoint(j + 1);
        Rec(j + 1).finishTick = s.finishTick;   // the point's state as re-simulated
        s.cost.resimFrames++;
        s.cost.resimTicks += r.sims;
    }
    s.inResim = 0;
    app->TimerTick = liveTimer;
    app->FracTick = liveFrac;
    Gfx()->setFrameCount(liveFrames);
    Keep(s.keepB, s.nkeepB, off, 0);
    KeepNotes(0);
    PlatAudioHold(0);
    if (s.diffDir)
        DiffCount(s.diffRef);
    if (game->AI->AITick != Rec(f).aiTick && !s.inWrong) {
        s.resimFrame = f;
        Fail(g, "the re-simulation ended on AI tick %d, not %d", game->AI->AITick, Rec(f).aiTick);
    }
    unsigned long long t2 = Now();
    s.cost.rollbacks++;
    s.cost.restoreNs += t1 - t0;
    s.cost.restoreMax = t1 - t0 > s.cost.restoreMax ? t1 - t0 : s.cost.restoreMax;
    s.cost.resimNs += t2 - t1;
    s.cost.resimMax = t2 - t1 > s.cost.resimMax ? t2 - t1 : s.cost.resimMax;
    return true;
}

/** The sync test at the entry of frame @p f: rolls back s.depth ticks when the ring holds them. */
void SyncTest(cGame* game, unsigned int f)
{
    int need = s.depth;
    unsigned int g = f;
    while (need > 0) {
        if (g == s.base || f - g >= s.ring - 2)
            return;                         // not enough history yet
        g--;
        const sFrameRec& r = Rec(g);
        if (!r.valid || r.ai != s.ai)
            return;
        need -= r.sims;
    }
    if (s.wrong > 0 && s.wrongPending) {    // the correction: back to the wrong rollback's point, the recorded input
        if (Rec(s.wrongG).valid && Rec(s.wrongG).ai == s.ai && f - s.wrongG < s.ring - 2 && s.wrongG >= s.base)
            g = s.wrongG;
        else
            s.wrongSkipped++;
        if (Rollback(game, g, f)) {
            s.wrongPending = 0;
            s.wrongF = 0;
        }
        return;
    }
    if (s.wrong > 0 && ++s.wrongCount % (unsigned int)s.wrong == 0) {
        s.inWrong = 1;
        if (Rollback(game, g, f)) {
            s.wrongRollbacks++;
            s.wrongPending = 1;
            s.wrongG = g;
            s.wrongF = f;
        }
        s.inWrong = 0;
        return;
    }
    Rollback(game, g, f);
}

/**
 * The results gate at a frame's entry (first run or re-simulation): holds a pending kGFSM_Finishline back for this
 * update while the tick that asked for it is newer than the confirmed tick. PcHook_update_end puts it back.
 */
void GateBegin(cGame* game)
{
    s.held = 0;
    if (!s.gate || !s.active || game->mPendingStateID != kGFSM_Finishline)
        return;
    if (s.finishTick < 0)
        s.finishTick = game->AI->AITick;    // (asked for before the ring started: the newest tick stands in)
    if (s.finishTick <= s.confirmed) {
        if (s.inResim)
            s.releasesResim++;
        else
            s.releases++;
        return;
    }
    s.held = game->mPendingStateID;
    game->mPendingStateID = 0;
    s.holds += !s.inResim;
}

/** The results gate at a frame's end: the held state is pending again; the transitions' log. */
void GateEnd(cGame* game)
{
    if (s.held && game->mPendingStateID == 0)
        game->mPendingStateID = s.held;
    s.held = 0;
    if (!s.active)
        return;
    int st = game->mCurrentStateID;
    // a first-run frame: a change from the previous frame; a re-simulated one: a change its first run did not make
    int was = s.inResim ? Rec(s.resimFrame).state : s.lastState;
    int firstRun = s.inResim ? Rec(s.resimFrame + 1).state : st;
    if (st != was && (!s.inResim || st != firstRun) && s.transitions++ < 64)
        HostLog("rollback", "game state %d -> %d in frame %u%s (AI tick %d, race tick %d, AI state %d; finish asked "
                "at AI tick %d, confirmed %d)", was, st, s.inResim ? s.resimFrame : s.cur,
                !s.inResim ? "" : s.inWrong ? " (a wrong re-simulation)" : " (re-simulated; not in its first run)",
                game->AI->AITick, game->AI->EventTimerTick, game->AI->CurrentAIState, s.finishTick, s.confirmed);
    if (!s.inResim)
        s.lastState = st;
}

void AddCost(sCost& a, const sCost& b)
{
    a.snapNs += b.snapNs;
    a.restoreNs += b.restoreNs;
    a.resimNs += b.resimNs;
    a.totalNs += b.totalNs;
    a.findNs += b.findNs;
    a.resetNs += b.resetNs;
    a.bookNs += b.bookNs;
    a.copyNs += b.copyNs;
    a.snapMax = b.snapMax > a.snapMax ? b.snapMax : a.snapMax;
    a.restoreMax = b.restoreMax > a.restoreMax ? b.restoreMax : a.restoreMax;
    a.resimMax = b.resimMax > a.resimMax ? b.resimMax : a.resimMax;
    a.totalMax = b.totalMax > a.totalMax ? b.totalMax : a.totalMax;
    a.frames += b.frames;
    a.rollbacks += b.rollbacks;
    a.resimFrames += b.resimFrames;
    a.resimTicks += b.resimTicks;
    a.pages += b.pages;
    a.pagesMax = b.pagesMax > a.pagesMax ? b.pagesMax : a.pagesMax;
}

void LogCost(const char* when, const sCost& c)
{
    double fr = c.frames ? c.frames : 1, rb = c.rollbacks ? c.rollbacks : 1;
    double points = c.frames + c.resimFrames ? c.frames + c.resimFrames : 1;
    unsigned int inUse, peak;
    int blocks;
    PlatPresPoolStats(&inUse, &peak, &blocks);
    HostLog("rollback", "%s: %u frames, %u rollbacks (%u frames, %u ticks re-simulated), %u failures", when, c.frames,
            c.rollbacks, c.resimFrames, c.resimTicks, s.failures);
    HostLog("rollback", "  per point %.3f ms (max %.3f): find %.3f, reset %.3f, bookkeeping %.3f, copies %.3f; "
            "%.0f pages (max %u)", c.snapNs / points / 1e6, c.snapMax / 1e6, c.findNs / points / 1e6,
            c.resetNs / points / 1e6, c.bookNs / points / 1e6, c.copyNs / points / 1e6, c.pages / points, c.pagesMax);
    HostLog("rollback", "  per rollback restore %.3f ms (max %.3f), re-sim %.3f ms (max %.3f; %.3f ms a tick, points "
            "included); per frame in all %.3f ms (max %.3f)", c.restoreNs / rb / 1e6, c.restoreMax / 1e6,
            c.resimNs / rb / 1e6, c.resimMax / 1e6, c.resimTicks ? c.resimNs / (double)c.resimTicks / 1e6 : 0.0,
            c.totalNs / fr / 1e6, c.totalMax / 1e6);
    HostLog("rollback", "  re-simulated frames drawing BXrand %u; pool %u KB (peak %u, %d blocks)", s.bxDraws,
            inUse / 1024, peak / 1024, blocks);
}

void Summary(const char* when)
{
    sCost c = s.total;
    AddCost(c, s.cost);
    LogCost(when, c);
    HostLog("rollback", "sync test %s: %u failures over %u rollbacks; %u deferred (the sound thread busy); %u "
            "paused first-run frames; sound driver ticks held %u", s.failures ? "FAILED" : "passed", s.failures,
            c.rollbacks, s.deferred, s.pausedFrames, PlatAudioHeldTicks());
    HostLog("rollback", "results gate: %u first-run frames held, released in %u first-run / %u re-simulated frames; "
            "wrong predictions: %u rollbacks (%u ticks, %u with another hash, %u predicted frames corrected, %u "
            "corrections not reachable)", s.holds, s.releases, s.releasesResim, s.wrongRollbacks, s.wrongTicks,
            s.wrongDiffer, s.wrongFixed, s.wrongSkipped);
    char seam[300];
    PcSndSeamStats(seam, sizeof seam);
    HostLog("rollback", "%s", seam);
}

} // namespace

/**
 * The hook update_begin (cGame::update's entry; include/pc_hook.h): with rollback on, the frame's record, the point
 * (journal entry or copy), with the sync test the rollback of SSX3_SYNCTEST ticks and their re-simulation, then the
 * results gate. A frame outside a race (or before s.from), or an AI tick that went back (a restart), ends the ring.
 * Off: returns at once; a re-simulated frame: the results gate only.
 * @param game the game module about to update
 */
extern "C" void PcHook_update_begin(struct cGame* game)
{
    if (s.on < 0)
        Init();
    if (!s.on)
        return;
    if (s.inResim) {
        GateBegin(game);
        return;
    }
    if (!Eligible(game) || (s.active && (game->AI != s.ai || game->AI->AITick < Rec(s.cur).aiTick))) {
        if (s.active)
            Deactivate();
        s.finishTick = -1;
        if (!Eligible(game))
            return;
    }
    if (s.active && PlatArenaHighWater() > s.set[0].hi) {   // the heap grew past the set: a new ring, a wider set
        HostLog("rollback", "the arena's high-water mark %#x passed the set's end %#x: the ring restarts",
                PlatArenaHighWater(), s.set[0].hi);
        Deactivate();
    }
    unsigned long long t0 = Now();
    unsigned int f = s.frame++;
    if (!s.active) {
        Activate(game, f);
    } else {
        s.rec[(f - 1) % kRing].paused = game->IsStreamPaused;  // the previous frame's stream pause decision
        s.pausedFrames += game->IsStreamPaused != 0;
        ClosePoint(f);
    }
    Record(game, f);
    s.cur = f;
    if (!s.confirmedSet)                    // the stand-in: the sync test's window (or the lag) is not confirmed
        s.confirmed = game->AI->AITick - (s.gateLag >= 0 ? s.gateLag : s.depth);
    if (s.depth > 0)
        SyncTest(game, f);
    GateBegin(game);
    PcSndSeamFrameBegin(f);                 // the first run of frame f: its sound calls are recorded
    unsigned long long dt = Now() - t0;
    s.cost.frames++;
    s.cost.totalNs += dt;
    s.cost.totalMax = dt > s.cost.totalMax ? dt : s.cost.totalMax;
    if (s.logEvery > 0 && s.cost.frames >= (unsigned int)s.logEvery) {
        LogCost("last frames", s.cost);
        AddCost(s.total, s.cost);
        memset(&s.cost, 0, sizeof s.cost);
    }
}

/**
 * The hook update_end (cGame::update's end): the results gate puts a held state back and logs the game-flow changes;
 * a first-run frame's sound calls are all recorded (pc/net/sndseam.cpp; the render's calls that follow are not the
 * frame's).
 * @param game the game module
 */
extern "C" void PcHook_update_end(struct cGame* game)
{
    if (s.on > 0 && game && game->AI)
        GateEnd(game);
    if (!s.inResim)
        PcSndSeamUpdateEnd();
}

extern "C" int PcHook_world_pages(struct cWorldCache* cache)
{
    (void)cache;
    return s.inResim;
}

extern "C" int PcHook_stream_refresh(struct cWorldView* view)
{
    (void)view;
    return s.inResim;
}

/**
 * The hook stream_pause (cGame::update's stream pause): a re-simulated frame pauses exactly when its first run did
 * (the page table it would read is the restored one, and the page work is skipped); with SSX3_SYNCTEST_PAUSE=N every
 * Nth first-run race frame pauses, so the sync test covers paused frames on a route without stalls.
 * @param game   the game module
 * @param forced receives 1 (pause, no streamer flush), 2 (no pause), or stays 0 (the game decides)
 */
extern "C" void PcHook_stream_pause(struct cGame* game, int* forced)
{
    (void)game;
    if (s.inResim)
        *forced = Rec(s.resimFrame).paused ? 1 : 2;
    else if (s.active && s.testPause > 0 && s.cur % (unsigned int)s.testPause == (unsigned int)s.testPause - 1)
        *forced = 1;
}

/**
 * The online layer's confirmed tick: every tick up to @p aiTick has its final inputs (the results gate releases a
 * finish asked for at or before it). The first call turns the sync test's stand-in off.
 * @param aiTick the newest confirmed AI tick
 */
extern "C" void PcRollbackConfirm(int aiTick)
{
    s.confirmed = aiTick;
    s.confirmedSet = 1;
}

extern "C" int PcRollbackResimulating(void)
{
    return s.inResim;
}

extern "C" int PcRollbackTickInput(struct cGame* game)
{
    (void)game;
    return s.inResim;
}

extern "C" int PcRollbackTickEnd(struct cGame* game)
{
    if (s.on <= 0 || !s.active || !game || !game->AI)
        return 0;
    if (s.finishTick < 0 && game->mPendingStateID == kGFSM_Finishline)
        s.finishTick = game->AI->AITick;    // cRaceHandler::OnUpdate asked for the results in this tick
    unsigned int g[kStateHashGroups];
    unsigned long long h = PcStateHash(game->AI, g);
    if (!s.inResim) {
        sFrameRec& r = Rec(s.cur);
        r.sims++;
        r.hash = h;
        memcpy(r.groups, g, sizeof g);
        return 0;
    }
    sFrameRec& r = Rec(s.resimFrame);
    s.resimSims++;
    if (s.inWrong) {                        // a wrong input: its ticks may differ (counted, not a failure)
        s.wrongTicks++;
        s.wrongDiffer += h != r.hash;
        return 1;
    }
    if (s.resimFrame == s.wrongF && s.wrongF) { // the predicted frame ran on from the wrong state: now corrected
        s.wrongFixed += h != r.hash;
        r.hash = h;
        memcpy(r.groups, g, sizeof g);
        return 1;
    }
    char diff[400];
    int n = 0;
    for (int i = 0; i < kStateHashGroups; i++)
        if (i != kGroupBx && g[i] != r.groups[i] && n < (int)sizeof diff - 24)
            n += snprintf(diff + n, sizeof diff - n, " %s", PcStateHashGroupName(i));
    if (n) {
        diff[n] = 0;
        s.failures++;
        if (s.reports++ < kMaxReports)
            HostLog("rollback", "SYNC TEST FAILED: AI tick %d (race tick %d), frame %u re-simulated: state hash "
                    "%016llx, first run %016llx; groups:%s", game->AI->AITick, game->AI->EventTimerTick,
                    s.resimFrame, h, r.hash, diff);
        if (s.fatal)
            HostFatal("rollback", "SSX3_SYNCTEST_FATAL: the sync test failed");
    }
    return 1;
}
