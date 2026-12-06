// pc/tracks/sounds.cpp: SSX Tricky's course sounds for imported tracks (round R2C; notes/tracks/TRICKY.md 22,
// COMPILER.md 19). Host build only.
//
// A compiled world may carry two sound members next to its .sdb / .ssb (tools/tracks/sndmember.py):
//  - data/worlds/<world>.bnk: a subset of the course's Tricky bank, an EA BNKl version 5 bank, the format SSX 3's
//    SND library reads (SNDbankadd uploads its sound-memory section). It is attached to bank slot 8, SSX 3's first
//    track bank slot (cSSXAudio::AttachAudioBank's), while the world is played. It is not a world resource: one
//    resource must fit a 128 KB pool block, and a Tricky course's sounds take 100-350 KB.
//  - data/worlds/<world>.snd: the hit sounds by instance handle and Tricky's parameters.
// Tricky's rules (SLUS_203.26, read only; described, not transcribed):
//  - A script sound (effect record 8, 0x2165c8) plays the course bank's patch at the object's position with a 3D
//    radius of 30 m (both of the voice's radii), unless the object is in the play history; it then stays there for
//    50 frames. The world scripts reach it through SSX 3's PlayAudio (cSSXAudio::WorldSound, hook
//    track_world_sound), whose SoundId the importer makes the patch | the frames it waits << 8 (SSX 3's scripts have
//    no wait): a delayed sound is queued here and counted down in AI ticks.
//  - A hit sound (0x216c50, from the rider's object tests): an object with one, hit by a rider while a camera is
//    within 40 m of the rider and the object is not in the play history, plays its patch at the rider's position at
//    the volume of curve 2 (0x20d928: piecewise linear over the rider's speed in cm/s), with the default radii.
// Presentation only: nothing here changes the simulation (the play history is this file's: InHistory).
// A rollback's re-simulation plays nothing (its hits and scripts already played when first simulated), and the
// delayed queue is not part of the rollback state. SSX3_TRACK_SOUND_LOG=1 logs each sound.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/rider.h"
#include "main/game.h"
#include "sound/bankmanager.h"
#include "sound/bankmonitor.h"
#include "sound/banksys.h"
#include "sound/ssxaudio.h"
#include "sound/streamsys.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#pragma clang diagnostic pop

#include "../../host/plat/audioout.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/rollback.h"
#include "pc_hook.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" int SNDSYS_getLargestUnusedMem(int outAddr);
extern "C" cSSXAudio* cAudioInterface_bxAudio(void);
extern "C" void* cSSXAudio_GetCurrAppliedVolumePtr(void* self, int a1, int a2);
extern "C" void cSndPlayOpts_OPTS_Radius(void* self, float a, float b);
extern "C" int cSSXAudio_GetClosestCamera(void* self, t4Vector* pos);

namespace {

const int kSlot = 8;                    ///< bank-manager slot: SSX 3's first track bank (cSSXAudio::AttachAudioBank)
const int kSfxVolume = 5;               ///< the volume class SSX 3's world sounds use (cSSXAudio::WorldSound)
const int kMaxHits = 16384;           ///< hit handles (Garibaldi 5,309, Elysium 5,349)
const int kMaxQueue = 64;
const int kMaxRecent = 256;             ///< play-history entries (a race keeps a few dozen within 50 ticks)
const unsigned int kMaxBank = 1u << 20;
const unsigned int kHeader = 60;           ///< the .snd member's header (sndmember.py)

struct Hit {
    unsigned int handle;
    unsigned int patch;
    tInstanceRecord* inst;              ///< resolved per tick, when a hit needs it
};

/** A play-history entry: @p key (an instance) plays nothing until the presented tick @p until. */
struct Recent {
    const void* key;
    int until;
};

struct Delayed {
    tInstanceRecord* inst;
    int patch;
    int frames;
};

struct Sounds {
    int loaded;
    unsigned int bankSize;
    float radius;                       ///< world sounds: both 3D radii (m)
    int history;                        ///< world sounds: play-history frames
    float range;                        ///< hit sounds: a camera this close to the rider (m)
    int hitHistory;
    int speed[4], volume[4];            ///< hit sounds: the volume curve
    int nHits;
    int ticks;                          ///< tick_end calls since the load: the hits' instances are resolved again
    int resolvedTick;                   ///< at the first hit of each tick (-1: none)
    int presented;                      ///< tick_end calls outside a rollback's re-simulation: the history's clock
    int nRecent;
    Recent recent[kMaxRecent];          ///< the play history (InHistory)
    int nQueue;
    int played, skipped;
    Hit hits[kMaxHits];
    Delayed queue[kMaxQueue];
};

Sounds sSnd;
unsigned char* sOrig;                   ///< the bank as read
unsigned char* sWork;                   ///< the attached copy: SNDbankadd resolves its patches in place

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }
unsigned int Be32(const unsigned char* p) { return (unsigned int)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int Log(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRACK_SOUND_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** Whether @p a and @p b are equal, ASCII case aside. */
int SameName(const char* a, const char* b)
{
    for (; *a && *b; a++, b++) {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/** Member @p want of the BIGF big @p path (through the overlay): its offset and size. @return 1 when found. */
int Member(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (SameName((const char*)dir + at, want)) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

/** The instance a compiled handle (section | RID << 8) names, or null (its section not loaded). */
tInstanceRecord* Instance(unsigned int handle)
{
    cWorld* w = cWorld_m_pTheWorld;
    if (!w || !w->m_pWorldCache)
        return 0;
    cWorldCacheTable* sec = w->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (!sec)
        return 0;
    unsigned int m = sec->m_pCacheTable[3].m_pDataTag[handle >> 8].m_bfuiMemLoc;
    return m ? (tInstanceRecord*)(unsigned long)(m << 2) : 0;
}

/** Whether bank slot 8 holds our bank; attaches a fresh copy when it does not. @return 1 when it is there. */
int Attached(cSSXAudio* audio)
{
    cBankManager& bm = *audio;
    cBankInstance& b = bm.mBank[kSlot];
    if (b.mBankStatus == USED && b.mpMainMemData == (char*)sWork)
        return 1;
    if (b.mBankStatus != EMPTY)
        return 0;               // someone else's bank (a retail world's): leave it
    memcpy(sWork, sOrig, sSnd.bankSize);
    int at = 0;
    const int largest = SNDSYS_getLargestUnusedMem((int)(long)&at);
    bm.BANK_Attach(kSlot, sWork, (int)sSnd.bankSize);
    if (b.mBankStatus != USED || b.mBankHandle < 0) {
        HostLog("tracks", "sounds: the bank did not attach (handle %d): no sound memory?", b.mBankHandle);
        return 0;
    }
    HostLog("tracks", "sounds: bank attached to slot %d (%u bytes, handle %d; the largest free sound memory was %d "
            "bytes)", kSlot, sSnd.bankSize, b.mBankHandle, largest);
    return 1;
}

/** The piecewise-linear volume curve (0x20d928) at speed @p x (cm/s). */
int Curve(int x)
{
    if (x < sSnd.speed[0])
        return sSnd.volume[0];
    for (int k = 1; k < 4; k++)
        if (x < sSnd.speed[k])
            return sSnd.volume[k - 1] + (x - sSnd.speed[k - 1]) * (sSnd.volume[k] - sSnd.volume[k - 1]) /
                   (sSnd.speed[k] - sSnd.speed[k - 1]);
    return sSnd.volume[3];
}

/**
 * Whether @p key is in the play history: Tricky's rule (an object plays again only after its history ticks), kept
 * here and not in cSSXAudio's history, which is game memory: a rollback restores it without the entries of the
 * ticks it re-simulates (which play nothing), so a held contact would play again after each rollback (round R2C2:
 * Megaplex's sync test, 351 hit sounds against 104). Its clock counts the presented ticks only.
 */
bool InHistory(const void* key)
{
    for (int i = 0; i < sSnd.nRecent; i++)
        if (sSnd.recent[i].key == key && sSnd.presented < sSnd.recent[i].until)
            return true;
    return false;
}

/** Puts @p key in the play history for @p ticks presented ticks, dropping the entries that have run out. */
void AddHistory(const void* key, int ticks)
{
    int j = 0;
    for (int i = 0; i < sSnd.nRecent; i++)
        if (sSnd.presented < sSnd.recent[i].until && sSnd.recent[i].key != key)
            sSnd.recent[j++] = sSnd.recent[i];
    sSnd.nRecent = j;
    if (j < kMaxRecent) {
        sSnd.recent[j].key = key;
        sSnd.recent[j].until = sSnd.presented + ticks;
        sSnd.nRecent = j + 1;
    }
}

/**
 * Starts patch @p patch of the attached bank as a one-shot positional voice at @p pos, volume @p vol (0-127), keyed
 * by @p key in the play history for @p history ticks; @p radius > 0 sets both 3D radii (OPTS_Radius), 0 keeps the
 * defaults. The push follows cSSXAudio::WorldSound's, without its map to a maximum of 80 (Tricky has none).
 */
int Play(cSSXAudio* self, int patch, t4Vector* pos, int vol, void* key, float radius, int viewport, int history)
{
    cBankManager& m = *(cBankSys*)self;
    cBankMonitor& s = m;
    m.mInst++;
    s.mCurrent[m.mInst] = m.mDefault;
    m.mPosition[m.mInst] = 0;
    s.mPosStatic[m.mInst] = 0;
    s.mVolControl[m.mInst] = 0;
    s.mCallback[m.mInst] = 0;
    s.mPtr[m.mInst] = 0;
    s.mViewport[m.mInst] = 0;
    s.mVanish[m.mInst] = 0;
    s.mRadius[m.mInst] = 0;
    s.mDelay[m.mInst].mCount = 0;
    s.mDelay[m.mInst].mTime = 100;
    s.mDelay[m.mInst].mFeedback = 90;
    s.mDelay[m.mInst].mLevel = 50;
    s.mExternalVol[m.mInst] = 0;
    s.mTwoPlayerPan[m.mInst] = 0;
    s.mTwoPlayerSide[m.mInst] = 0;
    s.mMapToMaxVol[m.mInst] = 0x7F;
    s.mCloseOnEnd[m.mInst] = 1;
    self->mBank[self->cBankSys::mInst] = kSlot;
    self->mPatch[self->cBankSys::mInst] = patch;
    s.mBaseVol[m.mInst] = vol;
    s.mCurrent[m.mInst].vol = vol;
    cStreamSys& pp = *self;
    pp.mVolControl[pp.mInst] = (float*)cSSXAudio_GetCurrAppliedVolumePtr(self, kSfxVolume, 0);
    m.mPosition[m.mInst] = pos;
    m.mPosStatic[m.mInst] = 1;
    if (radius > 0.0f)
        cSndPlayOpts_OPTS_Radius(static_cast<cBankMonitor*>(self), radius, -1.0f);
    cStreamSys* ss = static_cast<cStreamSys*>(self);
    ss->mViewport[ss->mInst] = viewport;
    int h = ((cBankSys*)self)->SFX_End();
    AddHistory(key, history);
    sSnd.played++;
    return h;
}

/** A script sound now: @p patch at instance @p inst (cSSXAudio::WorldSound's position, the matrix's row 3). */
void WorldSoundNow(cSSXAudio* audio, tInstanceRecord* inst, int patch)
{
    if (!Attached(audio) || InHistory(inst)) {
        sSnd.skipped++;
        if (Log())
            HostLog("tracks", "sounds: world patch %d at instance %p skipped (%s)", patch, (void*)inst,
                    Attached(audio) ? "in the play history" : "no bank");
        return;
    }
    static t4Vector pos[kMaxQueue];     // a static voice position must outlive the call (the voice reads it)
    static int next;
    t4Vector& p = pos[next++ % kMaxQueue];
    p = *(t4Vector*)inst->m_fmTransform.m[3];
    int h = Play(audio, patch, &p, 0x7F, inst, sSnd.radius, cSSXAudio_GetClosestCamera(audio, &p), sSnd.history);
    if (Log())
        HostLog("tracks", "sounds: world patch %d at (%.0f, %.0f, %.0f): voice %d", patch, (double)p.x,
                (double)p.y, (double)p.z, h);
}

}  // namespace

/**
 * Reads world @p world's sound members from the big at overlay path @p path (with the behaviour member, from
 * PcTracksRaceLoad). A world without them plays no Tricky sounds; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksSoundsLoad(const char* world, const char* path)
{
    char want[48];
    unsigned int off = 0, len = 0, boff = 0, blen = 0;
    PcTracksSoundsClear();
    snprintf(want, sizeof want, "data/worlds/%s.snd", world);
    if (!Member(path, want, &off, &len))
        return;
    static unsigned char buf[kHeader + kMaxHits * 8];
    char bwant[48];
    snprintf(bwant, sizeof bwant, "data/worlds/%s.bnk", world);
    if (len < kHeader || len > sizeof buf || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTS", 4) != 0 || Le32(buf + 4) != 1 || len != kHeader + Le32(buf + 8) * 8 ||
        !Member(path, bwant, &boff, &blen) || blen < 0x14 || blen > kMaxBank)
        HostFatal("tracks", "%s: %s / %s are not a version-1 sound member and a bank: recompile the track "
                  "(tools/tracks/compile.py)", world, want, bwant);
    if (!sOrig) {
        sOrig = (unsigned char*)malloc(kMaxBank);
        sWork = (unsigned char*)malloc(kMaxBank);
        if (!sOrig || !sWork)
            HostFatal("tracks", "sounds: out of memory");
    }
    if (PlatOverlayReadPath(path, boff, sOrig, blen, 0) != (long)blen || memcmp(sOrig, "BNKl", 4) != 0)
        HostFatal("tracks", "%s: %s is not an EA bank", world, bwant);
    sSnd.bankSize = blen;
    sSnd.nHits = (int)Le32(buf + 8);
    sSnd.radius = LeF(buf + 12);
    sSnd.history = (int)Le32(buf + 16);
    sSnd.range = LeF(buf + 20);
    sSnd.hitHistory = (int)Le32(buf + 24);
    for (int k = 0; k < 4; k++) {
        sSnd.speed[k] = (int)Le32(buf + 28 + 4 * k);
        sSnd.volume[k] = (int)Le32(buf + 44 + 4 * k);
    }
    for (int i = 0; i < sSnd.nHits; i++) {
        sSnd.hits[i].handle = Le32(buf + kHeader + 8 * i);
        sSnd.hits[i].patch = Le32(buf + kHeader + 8 * i + 4);
        sSnd.hits[i].inst = 0;
    }
    sSnd.loaded = 1;
    HostLog("tracks", "%s: sounds: %u-byte bank, %d hit instances, world radius %.0f m", world, blen, sSnd.nHits,
            (double)sSnd.radius);
}

/** Forgets the sounds (a world picked or left): detaches the bank if it is still ours. */
extern "C" void PcTracksSoundsClear(void)
{
    if (sSnd.loaded) {
        cSSXAudio* audio = cAudioInterface_bxAudio();
        if (audio) {
            cBankManager& bm = *audio;
            cBankInstance& b = bm.mBank[kSlot];
            if (b.mBankStatus == USED && b.mpMainMemData == (char*)sWork)
                bm.BANK_UnAttach(kSlot);
        }
        if (sSnd.played || sSnd.skipped)
            HostLog("tracks", "sounds: %d played, %d skipped this visit", sSnd.played, sSnd.skipped);
    }
    memset(&sSnd, 0, sizeof sSnd);
    sSnd.resolvedTick = -1;
}

/**
 * Hook track_world_sound (cSSXAudio::WorldSound, a world script's PlayAudio): on an imported track every world sound
 * is Tricky's (the patch | the frames to wait << 8). @return nonzero (handled) on an imported track.
 */
extern "C" int PcHook_track_world_sound(struct cSSXAudio* audio, struct tInstanceRecord* inst, int sound)
{
    if (!sSnd.loaded)
        return PcTracksActive() ? 1 : 0;        // an imported track without sounds: none of SSX 3's either
    if (!audio || !inst || PcRollbackResimulating())
        return 1;
    const int patch = sound & 0xFF, frames = sound >> 8;
    if (Log() && frames > 0)
        HostLog("tracks", "sounds: world patch %d at instance %p in %d frames", patch, (void*)inst, frames);
    if (frames > 0) {
        if (sSnd.nQueue < kMaxQueue) {
            Delayed& d = sSnd.queue[sSnd.nQueue++];
            d.inst = inst;
            d.patch = patch;
            d.frames = frames;
        }
        return 1;
    }
    WorldSoundNow(audio, inst, patch);
    return 1;
}

/**
 * Hook spu_reverb_area (SNDDRV_setupSpuReverb, after it set the work area's start @p start, 64-byte units, below which
 * SNDDRV_clipFreeGap keeps every sound-RAM allocation): the host's SPU2 RAM is raised (host/plat/audio.c) and its
 * reverb runs in its own buffer (host/plat/spu2.c), so the start moves to the RAM's end and a course bank that does
 * not fit the PS2's 2 MB still loads. Every world, the classic one too: the game allocates first fit from the bottom,
 * so an allocation that fitted below the PS2's work area keeps its address.
 */
extern "C" void PcHook_spu_reverb_area(short* start)
{
    *start = (short)PlatAudioSpuEndUnit();
}

/** Hook tick_end (pc/hooks.cpp): counts the delayed script sounds down one AI tick and plays those that are due. */
extern "C" void PcTracksSoundsTick(struct cGame* game)
{
    (void)game;
    sSnd.ticks++;
    if (PcRollbackResimulating())
        return;
    sSnd.presented++;
    if (!sSnd.loaded || !sSnd.nQueue)
        return;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    int j = 0;
    for (int i = 0; i < sSnd.nQueue; i++) {
        Delayed d = sSnd.queue[i];
        if (--d.frames > 0)
            sSnd.queue[j++] = d;
        else if (audio)
            WorldSoundNow(audio, d.inst, d.patch);
    }
    sSnd.nQueue = j;
}

/**
 * From hook track_object_hits (pc/tracks/hits.cpp): rider @p r's @p n static-object hits this test. An instance with
 * a hit sound plays it (0x216c50's rule).
 */
extern "C" void PcTracksSoundsHits(cRider* r, tIntersectInfo* hits, int n)
{
    if (!sSnd.loaded || !sSnd.nHits || !r || n <= 0 || PcRollbackResimulating())
        return;
    const int tick = sSnd.ticks;
    if (sSnd.resolvedTick != tick) {
        for (int i = 0; i < sSnd.nHits; i++)
            sSnd.hits[i].inst = Instance(sSnd.hits[i].handle);
        sSnd.resolvedTick = tick;
    }
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio)
        return;
    for (int k = 0; k < n; k++) {
        tInstanceRecord* inst = hits[k].Inst;
        int i = 0;
        while (i < sSnd.nHits && sSnd.hits[i].inst != inst)
            i++;
        if (!inst || i == sSnd.nHits)
            continue;
        if (audio->CameraInRange(&r->mPosition, sSnd.range) < 0 || InHistory(inst) ||
            !Attached(audio)) {
            sSnd.skipped++;
            continue;
        }
        const t4Vector& v = r->mVelocity;
        const int speed = (int)__builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        int vol = Curve(speed);
        vol = vol < 0 ? 0 : vol > 127 ? 127 : vol;
        int h = Play(audio, (int)sSnd.hits[i].patch, &r->mPosition, vol, inst, 0.0f, audio->GetClosestCamera1(r),
                     sSnd.hitHistory);
        if (Log())
            HostLog("tracks", "sounds: hit patch %u, rider %d at %d cm/s -> volume %d, at (%.0f, %.0f, %.0f): voice %d",
                    sSnd.hits[i].patch, r->mAIIndex, speed, vol, (double)r->mPosition.x, (double)r->mPosition.y,
                    (double)r->mPosition.z, h);
    }
}
