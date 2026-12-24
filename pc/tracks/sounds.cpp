// pc/tracks/sounds.cpp: SSX Tricky's course sounds for imported tracks (round R2C; docs/tracks/TRICKY.md 22,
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
//  - The ambient emitters (round R2D; TRICKY.md 22.8): the ADL's spheres and ellipsoids around instances. Each frame
//    0x22b370 tests every view's camera against them (a gain from one of six falloff curves, 0x22bc40) and 0x22d260
//    keeps a 40-slot table: a slot not touched this frame stops its voice (a 0.25 s fade, 0x22c5a0), a new one
//    starts a looped voice at the emitter at gain x 127, a playing one takes the new volume (0x22bf60). A source of
//    the crowd bank (ids 97-99) is a crowd object of the crowd system (round R2I, below); a swap sound loads its
//    bank into the one swap slot first and waits while a slot of another swap id holds it (0x22dc38).
//    Members: the .snd's version-2 emitters, data/worlds/<world>.cbk (the crowd bank, slot 9) and .swp (the swap
//    banks, one at a time in slot 27, the last of cSSXAudio's 28 after the script banks' 17-26).
//    Round PF1 (TRICKY.md 51): 0x22d260's caller marks every sphere and ellipsoid slot positional (its +20 = 1), and
//    0x22bf60 then starts the voice with the external volume on (the monitor's mExternalVol 1, mCloseOnEnd 0, its
//    mPosition the slot's): the volume is the falloff's gain x 127 wherever the camera is, the position only pans.
//    (SSX 3's own fade, Dist2Vol over 30 m from the voice, made an emitter wider than that silent: Megaplex's tube
//    top, 102 m, heard nowhere.) An emitter of an object the IR leaves out has no handle (0xFFFFFFFF): its offset is
//    its world position (0x22b370 tests no object flag: it plays whatever the object is).
//  - The crowd (round R2I; TRICKY.md 31): Tricky's crowd system is SSX 3's cCrowdSys (sound/crowdsys.h: the same
//    0x190-byte instances, CROWD.INF the same file, its cheers' .eam files the same bytes). A crowd source is a crowd
//    object of its view's instance, as 0x22bf60 makes it: cCrowdSys::OpenObjectOpts, the volume gain x 127, the
//    emitter's position, the view, cCrowdSys::AddObject(the patch) (0x2210e8 / 0x2212a0); a playing one takes
//    SetObjectLoudness (0x221000), a freed one RemoveObject with the 0.25 s fade (0x22c5a0 -> 0x220f98). The instances
//    play the ambient loops and the cheers (TRICK / FALL / ANTICIPATE, which SSX 3's own rider code asks for, by
//    Tricky's thresholds: cSSXAudio::Land = 0x217d50) from their cheer bank: Tricky's crowd bank (0x2113b0 gives
//    cCrowdSys::Init bank 3, CROWD), so while ours is attached the instances' mCrowdBank is slot 9 (CheerBank).
//    Their current cheer is the crowds' reaction (PcTracksSoundsCheer; pc/tracks/crowds.cpp).
//  - SSX (2000)'s hit sounds (round T7H; OG.md 19): an OG course's bank is its BNKl version 4 bank, made version 5
//    (tools/tracks/importers/og/ogsounds.py), and the .snd's version 3 carries its box hits: a hit chain's sounds
//    (effect record 7, 0x1fe810: bank 2's patch at the owner's position, its distance 100 m as SSX 3's mVanish with no
//    cut-off, the 50-frame play history) behind the owner's trigger box (its collision box grown by the rider's
//    sphere, as the toggles'). A rider inside the box plays them when the gate allows: once (the chain kills its
//    owner), after a Debounce's frames (0x126a10: the node refuses hits while it lives, 0x122ca0), or on every hit.
//    Each presented tick tests every rider (OG runs a hit chain for any rider's hit, 0x10f6cc).
//  - A boost volume's hit sound (round MX2; TRICKY.md 46.1): the rider's object query (0x25b878) takes Tricky's boost
//    volumes too, and the hit handler (0x13bd40) gives a non-solid one 0x216c50, the hit sound above (Megaplex's
//    conveyor and tube boosts). The port's boost volumes are pc/tracks forces, not instances: the .snd's version 4
//    lists a force's index and patch, and race.cpp asks for the sound when the force reaches a rider in a motion
//    state whose update makes the object test (PcTracksSoundsForce). The history's key is the force's entry here.
// Presentation only: nothing here changes the simulation (the play history is this file's: InHistory).
// A rollback's re-simulation plays nothing (its hits and scripts already played when first simulated), and the
// delayed queue and the ambient table are not part of the rollback state. Every sound call here runs in the sound
// seam's presentation scope (pc/net/sndseam.cpp, PcSndSeamPresentation: not recorded with the frame, so a
// re-simulation does not undo it) and on this file's copy of the presentation generator (BXrandom), so the game's own
// draws are the same with and without rollback. SSX3_TRACK_SOUND_LOG=1 logs each sound.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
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
#include "../net/sndseam.h"
#include "pc_hook.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" int SNDSYS_getLargestUnusedMem(int outAddr);
extern "C" cSSXAudio* cAudioInterface_bxAudio(void);
extern "C" void* cSSXAudio_GetCurrAppliedVolumePtr(void* self, int a1, int a2);
extern "C" void cSndPlayOpts_OPTS_Radius(void* self, float a, float b);
int cSSXAudio_GetClosestCamera_view(void* self, t4Vector* pos) __asm__("cSSXAudio_GetClosestCamera");
extern "C" int cSSXAudio_GetNumViews(void);
extern "C" void* cSSXAudio_GetCameraPos(void* self, int view) __asm__("cSSXAudio_GetCameraPos__FPvi");
extern "C" unsigned int BXrandom[6];    // bx/bxrandom.cpp: the presentation generator (cSoundSys_SndRand draws it)

namespace {

const int kSlot = 8;                    ///< bank-manager slot: SSX 3's first track bank (cSSXAudio::AttachAudioBank)
const int kSfxVolume = 5;               ///< the volume class SSX 3's world sounds use (cSSXAudio::WorldSound)
const int kMaxHits = 16384;           ///< hit handles (Garibaldi 5,309, Elysium 5,349)
const int kMaxQueue = 64;
const int kMaxRecent = 256;             ///< play-history entries (a race keeps a few dozen within 50 ticks)
const unsigned int kMaxBank = 1u << 20;
const unsigned int kHeader = 76;           ///< the .snd member's version-2 header (sndmember.py)
const int kCrowdSlot = 9;               ///< the crowd bank: SSX 3's second track bank slot (AttachAudioBank's 8 + 1)
const int kSwapSlot = 27;               ///< the swap banks: the last of cSSXAudio's 28 (the script banks take 17-26)
const int kMaxEmitters = 1024;          ///< ambient emitters (Megaplex 139)
const unsigned int kEmitterBytes = 52;
const unsigned int kHeaderBox = 84;     ///< the .snd member's version-3 header: version 2's + the box count, vanish
const unsigned int kBoxBytes = 72;      ///< a version-3 box hit (sndmember.py)
const int kMaxBox = 4096;               ///< box hits (SSX 2000's Elysium 1,7xx)
const int kMaxForceHits = 256;          ///< version 4: force hits (Megaplex 17; a world's forces are fewer)
const int kAmbient = 40;                ///< 0x22d260's table; the member's count must not exceed it
const int kCrowdPatches = 64;
const unsigned int kMaxSwap = 8u << 20; ///< the .swp member (Garibaldi's 12 banks: 0.7 MB)
const int kSwapBanks = 64;

struct Hit {
    unsigned int handle;
    unsigned int patch;
    tInstanceRecord* inst;              ///< resolved per tick, when a hit needs it
};

/** An SSX (2000) box hit (round T7H): a hit chain's sound behind its owner's trigger box. */
struct BoxHit {
    t4Vector at;                        ///< where it plays (the voice reads it while it plays)
    float centre[3], axis[3][3], len2[3];
    int patch, once, frames;
    int group;                          ///< the first entry of its owner (the gate is the owner's)
    int key;                            ///< the first entry of its group playing at its position (the history's key)
    int next;                           ///< presented tick from which the owner's chain runs again
    int done;                           ///< a once chain that ran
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

/** An ambient emitter (TRICKY.md 22.8; sndmember.py's version-2 record). */
struct Emitter {
    unsigned int handle;
    int type, bank, swap, cls, patch, id;   ///< bank: 0 the course bank, 1 the crowd bank, 2 a swap bank
    float off[3], rad[3], axis[3];
    tInstanceRecord* inst;              ///< resolved per presented tick (a placed emitter: none)
};

const unsigned int kPlaced = 0xFFFFFFFFu;   ///< an emitter's handle when it has no instance: its offset is its place

/** A slot of 0x22d260's table. */
struct Ambient {
    int used, em, touched, view;
    int voice;                          ///< -1 not started, -2 its voice ended, else the SND handle
    int swapHeld;                       ///< a swap sound that passed 0x22dc38 (its +64)
    float gain;
    t4Vector pos;                       ///< the voice's position (it reads it while it plays)
};

struct Sounds {
    int loaded;
    unsigned int bankSize;
    float radius;                       ///< world sounds: both 3D radii (m)
    float vanish;                       ///< version 3: world sounds' fall-off range (SSX 3's mVanish, m); 0: the radius
    int nBox;                           ///< version 3: SSX (2000)'s box hits
    int nForce;                         ///< version 4: Tricky's boost volumes' hit sounds
    int forceIndex[kMaxForceHits];      ///< the force's index in the behaviour member (race.cpp's force order)
    int forcePatch[kMaxForceHits];      ///< its patch; &forcePatch[i] is its key in the play history
    BoxHit* box;                        ///< kMaxBox (over 64 KB): on the heap from the first load
    int boxPlayed;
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
    Hit* hits;                          ///< kMaxHits (over 64 KB): on the heap from the first load (round R2I)
    Delayed queue[kMaxQueue];
    // ambient (round R2D)
    int nEm, slots;
    float fade, scale;                  ///< a stopping voice's fade (s); gain -> volume
    Emitter* em;                        ///< kMaxEmitters (over 64 KB): on the heap from the first load
    Ambient amb[kAmbient];
    unsigned int crowdSize;
    int cheerBankWas;                   ///< the crowd instances' cheer bank before ours (-1: not changed; CheerBank)
    int nSwap, swapIn;                  ///< the swap banks; the one attached (-1 none)
    unsigned int swapOff[kSwapBanks], swapSize[kSwapBanks];
    char swapName[kSwapBanks][32];
    int swapFreeAt;                     ///< presented tick from which the swap slot may change (its fade done)
    int ambStarted, ambStopped, ambWaited, ambFull;
    unsigned int rng[6];                ///< this file's copy of the presentation generator
};

Sounds sSnd;
unsigned char* sOrig;                   ///< the bank as read
unsigned char* sWork;                   ///< the attached copy: SNDbankadd resolves its patches in place
unsigned char* sCrowdOrig;
unsigned char* sCrowdWork;
unsigned char* sSwapData;               ///< the .swp member as read
unsigned char* sSwapWork;

/**
 * The scope of every sound call this file makes (round R2D): the sound seam's presentation scope (the call is not
 * recorded with the frame: a rollback's re-simulation neither replays nor undoes it) and this file's copy of the
 * presentation generator in BXrandom (cSoundSys_SndRand's draws stay out of the game's sequence).
 */
struct Presentation {
    unsigned int game[6];
    int was;
    Presentation();
    ~Presentation();
};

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

int sScopes;                            ///< Presentation's nesting: the outermost one swaps

Presentation::Presentation()
{
    was = PcSndSeamPresentation(1);
    if (sScopes++ == 0) {
        memcpy(game, BXrandom, sizeof game);
        memcpy(BXrandom, sSnd.rng, sizeof sSnd.rng);
    }
}

Presentation::~Presentation()
{
    if (--sScopes == 0) {
        memcpy(sSnd.rng, BXrandom, sizeof sSnd.rng);
        memcpy(BXrandom, game, sizeof game);
    }
    PcSndSeamPresentation(was);
}

/**
 * Whether bank slot @p slot holds our bank @p work; attaches a fresh copy of @p orig (@p size bytes) when the slot is
 * empty. @return 1 when it is there.
 */
int AttachAt(cSSXAudio* audio, int slot, unsigned char* work, const unsigned char* orig, unsigned int size,
             const char* what)
{
    cBankManager& bm = *audio;
    cBankInstance& b = bm.mBank[slot];
    if (b.mBankStatus == USED && b.mpMainMemData == (char*)work)
        return 1;
    if (b.mBankStatus != EMPTY)
        return 0;               // someone else's bank (a retail world's): leave it
    memcpy(work, orig, size);
    int at = 0;
    const int largest = SNDSYS_getLargestUnusedMem((int)(long)&at);
    bm.BANK_Attach(slot, work, (int)size);
    if (b.mBankStatus != USED || b.mBankHandle < 0) {
        HostLog("tracks", "sounds: %s did not attach (handle %d): no sound memory?", what, b.mBankHandle);
        return 0;
    }
    HostLog("tracks", "sounds: %s attached to slot %d (%u bytes, handle %d; the largest free sound memory was %d "
            "bytes)", what, slot, size, b.mBankHandle, largest);
    return 1;
}

/** Detaches bank slot @p slot if it holds our bank @p work. */
void DetachAt(cSSXAudio* audio, int slot, const unsigned char* work)
{
    cBankManager& bm = *audio;
    cBankInstance& b = bm.mBank[slot];
    if (work && b.mBankStatus == USED && b.mpMainMemData == (const char*)work)
        bm.BANK_UnAttach(slot);
}

/** Whether bank slot 8 holds the course bank; attaches a fresh copy when it does not. @return 1 when it is there. */
int Attached(cSSXAudio* audio)
{
    return AttachAt(audio, kSlot, sWork, sOrig, sSnd.bankSize, "the course bank");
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
 * Starts patch @p patch of the bank in slot @p slot as a positional voice at @p pos (null: none), volume @p vol
 * (0-127), on view @p viewport; @p radius > 0 sets both 3D radii (OPTS_Radius), 0 keeps the defaults. The push follows
 * cSSXAudio::WorldSound's, without its map to a maximum of 80 (Tricky has none). Play: the course bank's, keyed by
 * @p key in the play history for @p history ticks.
 */
int PlayIn(cSSXAudio* self, int slot, int patch, t4Vector* pos, int vol, float radius, int viewport,
           float vanish = 0.0f, int external = 0)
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
    self->mBank[self->cBankSys::mInst] = slot;
    self->mPatch[self->cBankSys::mInst] = patch;
    s.mBaseVol[m.mInst] = vol;
    s.mCurrent[m.mInst].vol = vol;
    cStreamSys& pp = *self;
    pp.mVolControl[pp.mInst] = (float*)cSSXAudio_GetCurrAppliedVolumePtr(self, kSfxVolume, 0);
    m.mPosition[m.mInst] = pos;
    m.mPosStatic[m.mInst] = 1;
    if (radius > 0.0f || vanish > 0.0f)
        cSndPlayOpts_OPTS_Radius(static_cast<cBankMonitor*>(self), radius, vanish > 0.0f ? vanish : -1.0f);
    if (external) {                     // 0x22bf60's positional slot: the volume as given, the position pans
        s.mExternalVol[m.mInst] = 1;
        s.mCloseOnEnd[m.mInst] = 0;
    }
    cStreamSys* ss = static_cast<cStreamSys*>(self);
    ss->mViewport[ss->mInst] = viewport;
    return ((cBankSys*)self)->SFX_End();
}

int Play(cSSXAudio* self, int patch, t4Vector* pos, int vol, void* key, float radius, int viewport, int history,
         float vanish = 0.0f)
{
    Presentation scope;
    int h = PlayIn(self, kSlot, patch, pos, vol, radius, viewport, vanish);
    AddHistory(key, history);
    sSnd.played++;
    return h;
}

/** A script sound now: @p patch at instance @p inst (cSSXAudio::WorldSound's position, the matrix's row 3). */
void WorldSoundNow(cSSXAudio* audio, tInstanceRecord* inst, int patch)
{
    Presentation scope;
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
    int h = Play(audio, patch, &p, 0x7F, inst, sSnd.radius, cSSXAudio_GetClosestCamera_view(audio, &p), sSnd.history,
                 sSnd.vanish);
    if (Log())
        HostLog("tracks", "sounds: world patch %d at (%.0f, %.0f, %.0f): voice %d", patch, (double)p.x,
                (double)p.y, (double)p.z, h);
}

/** 0x22bc40: falloff class @p cls at @p x (0 at the centre, 1 at the edge). */
float Falloff(int cls, float x)
{
    switch (cls) {
    case 0:
        return 1.0f - x * x;
    case 1:
        return 1.0f - x / (1.5f - 0.5f * x);
    case 2:
        return 1.0f - x;
    case 3: {
        const float u = 1.0f - x;
        return u / (1.5f - 0.5f * u);
    }
    case 4:
        return (1.0f - x) * (1.0f - x);
    default:
        return x <= 0.7f ? 1.0f : (1.0f - x) / 0.3f;
    }
}

/**
 * 0x22b370's test of emitter @p e against camera @p cam: the gain (0: outside), its centre in @p at. A sphere: x = the
 * distance over the radius. An ellipsoid: axes A (the record's), C = unit(Z x A), B = A x C with radii 0, 1, 2; x =
 * the sum of (axis . d / radius)^2 (a zero radius adds nothing), inside below 1.
 */
float Gain(const Emitter& e, const t4Vector& cam, t4Vector* at)
{
    static const float kOrigin[3] = {0.0f, 0.0f, 0.0f};
    const float* m = e.inst ? e.inst->m_fmTransform.m[3] : kOrigin;     // a placed emitter: the offset alone
    at->x = m[0] + e.off[0];
    at->y = m[1] + e.off[1];
    at->z = m[2] + e.off[2];
    at->w = 1.0f;
    const float d[3] = {cam.x - at->x, cam.y - at->y, cam.z - at->z};
    if (e.type == 0) {
        const float r = e.rad[0], dist = __builtin_sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        return r > 0.0f && dist < r ? Falloff(e.cls, dist / r) : 0.0f;
    }
    const float* A = e.axis;
    float C[3] = {-A[1], A[0], 0.0f};              // (0, 0, 1) x A
    const float n = __builtin_sqrtf(C[0] * C[0] + C[1] * C[1]);
    if (n > 0.0f) {
        C[0] /= n;
        C[1] /= n;
    }
    const float B[3] = {A[1] * C[2] - A[2] * C[1], A[2] * C[0] - A[0] * C[2], A[0] * C[1] - A[1] * C[0]};
    const float* ax[3] = {A, C, B};
    float x = 0.0f;
    for (int k = 0; k < 3; k++) {
        if (e.rad[k] == 0.0f)
            continue;
        const float p = (ax[k][0] * d[0] + ax[k][1] * d[1] + ax[k][2] * d[2]) / e.rad[k];
        x += p * p;
    }
    return x < 1.0f ? Falloff(e.cls, x) : 0.0f;
}

/** 0x22d260: emitter @p em heard at gain @p g on view @p view; the louder view keeps the slot. */
void Touch(int em, float g, int view, const t4Vector& at)
{
    int freeAt = -1;
    for (int i = 0; i < sSnd.slots; i++) {
        Ambient& a = sSnd.amb[i];
        if (!a.used) {
            if (freeAt < 0)
                freeAt = i;
            continue;
        }
        if (a.em != em)
            continue;
        if (!a.touched || g > a.gain) {
            a.gain = g;
            a.view = view;
        }
        a.touched = 1;
        return;
    }
    if (freeAt < 0) {
        sSnd.ambFull++;
        return;
    }
    Ambient& a = sSnd.amb[freeAt];
    memset(&a, 0, sizeof a);
    a.used = a.touched = 1;
    a.em = em;
    a.gain = g;
    a.view = view;
    a.voice = -1;
    a.pos = at;
}

int Volume(float g)
{
    const int v = (int)(g * sSnd.scale);
    return v < 0 ? 0 : v > 127 ? 127 : v;
}

/** The voice @p h's monitor (its mBaseVol), or null when it ended. */
cBankMonitorInstance* Voice(cSSXAudio* audio, int h)
{
    return h >= 0 ? static_cast<cBankMonitor*>(audio)->BANKMONITOR_GetHandle(h, 1) : 0;
}

void Stop(cSSXAudio* audio, int h, float fade)
{
    if (h >= 0) {
        static_cast<cBankMonitor*>(audio)->BANKMONITOR_StopHandle(h, 1, fade);
        sSnd.ambStopped++;
    }
}

/** 0x22dc38: whether a slot of another swap sound holds the swap bank. */
int SwapBusy(const Ambient& me)
{
    for (int i = 0; i < sSnd.slots; i++) {
        const Ambient& a = sSnd.amb[i];
        if (a.used && &a != &me && a.swapHeld && sSnd.em[a.em].id != sSnd.em[me.em].id)
            return 1;
    }
    return 0;
}

/**
 * Swap bank @p k in the swap slot: 0x21a548 loads it there, evicting the one before. The port swaps when the slot's
 * last voice has faded (the load's own delay on the PS2). @return 1 when it is attached.
 */
int SwapIn(cSSXAudio* audio, int k)
{
    if (sSnd.swapIn == k)
        return AttachAt(audio, kSwapSlot, sSwapWork, sSwapData + sSnd.swapOff[k], sSnd.swapSize[k],
                        sSnd.swapName[k]);
    if (sSnd.presented < sSnd.swapFreeAt)
        return 0;
    DetachAt(audio, kSwapSlot, sSwapWork);
    sSnd.swapIn = k;
    return AttachAt(audio, kSwapSlot, sSwapWork, sSwapData + sSnd.swapOff[k], sSnd.swapSize[k], sSnd.swapName[k]);
}

/**
 * 0x22bf60's crowd path for slot @p a (round R2I): a crowd object of the crowd system (cCrowdSys, SSX 3's own),
 * made as Tricky makes it (0x2210e8 OpenObjectOpts; the volume gain x 127, the slot's position, its view;
 * 0x2212a0 AddObject(patch)) and kept at the slot's gain (0x221000 SetObjectLoudness). Its instance plays the
 * crowd bank's loop and the cheers.
 */
void CrowdObject(cSSXAudio* audio, Ambient& a)
{
    cCrowdSys* cs = audio;
    if (a.voice >= 0) {
        cs->SetObjectLoudness(a.voice, Volume(a.gain));
        return;
    }
    if (!AttachAt(audio, kCrowdSlot, sCrowdWork, sCrowdOrig, sSnd.crowdSize, "the crowd bank"))
        return;
    cs->OpenObjectOpts();
    cBankManager& m = *audio;
    cBankMonitor& o = m;
    o.mBaseVol[m.mInst] = Volume(a.gain);
    o.mCurrent[m.mInst].vol = o.mBaseVol[m.mInst];
    cStreamSys& pp = *audio;
    pp.mVolControl[pp.mInst] = (float*)cSSXAudio_GetCurrAppliedVolumePtr(audio, kSfxVolume, 0);
    pp.mPosition[pp.mInst] = &a.pos;
    pp.mExternalVol[pp.mInst] = 1;
    pp.mCloseOnEnd[pp.mInst] = 0;
    pp.mViewport[pp.mInst] = a.view;
    a.voice = cs->AddObject(sSnd.em[a.em].patch);
    sSnd.ambStarted++;
    if (Log())
        HostLog("tracks", "sounds: crowd object %d (patch %d, view %d) at (%.0f, %.0f, %.0f) gain %.3f: handle %d",
                a.em, sSnd.em[a.em].patch, a.view, (double)a.pos.x, (double)a.pos.y, (double)a.pos.z,
                (double)a.gain, a.voice);
    if (a.voice < 0)
        a.voice = -2;                           // the instance is full (15 objects) or absent: as Tricky, none
}

/**
 * The crowd instances' cheer bank (cCrowdInstance::mCrowdBank, which cCrowdSys::Init sets to SSX 3's crowd bank 5):
 * slot 9, Tricky's crowd bank, while it is attached; the bank found before is put back at the world's clear.
 */
void CheerBank(cSSXAudio* audio, int on)
{
    cCrowdSys* cs = audio;
    cCrowdInstance* in = cs->mpCrowdInstances;
    const int n = in ? cs->mNumInstances : 0;
    for (int i = 0; i < n; i++) {
        cCrowdInstance* c = &in[i];
        if (on && c->mCrowdBank != kCrowdSlot) {
            if (sSnd.cheerBankWas < 0)
                sSnd.cheerBankWas = c->mCrowdBank;
            c->mCrowdBank = kCrowdSlot;
        } else if (!on && sSnd.cheerBankWas >= 0 && c->mCrowdBank == kCrowdSlot) {
            c->StopCheer();                     // a cheer of our bank: stopped before the bank leaves
            c->mCrowdBank = sSnd.cheerBankWas;
        }
    }
}

/** 0x22bf60 for slot @p a: starts its voice, or sets its volume. */
void Update(cSSXAudio* audio, Ambient& a)
{
    const Emitter& e = sSnd.em[a.em];
    if (a.voice == -2)
        return;                                 // an ended voice, or a crowd object the instance had no room for
    if (e.bank == 1) {
        CrowdObject(audio, a);
        return;
    }
    if (a.voice >= 0) {
        cBankMonitorInstance* v = Voice(audio, a.voice);
        if (v)
            v->mBaseVol = Volume(a.gain);
        else
            a.voice = -2;
        return;
    }
    int slot = kSlot;
    if (e.bank == 2) {
        if (SwapBusy(a)) {
            sSnd.ambWaited++;
            return;
        }
        a.swapHeld = 1;
        if (!SwapIn(audio, e.swap))
            return;
        slot = kSwapSlot;
    } else if (!Attached(audio)) {
        return;
    }
    a.voice = PlayIn(audio, slot, e.patch, &a.pos, Volume(a.gain), 0.0f, a.view, 0.0f, 1);
    sSnd.ambStarted++;
    if (Log())
        HostLog("tracks", "sounds: ambient %d (id %d, bank %d patch %d) at (%.0f, %.0f, %.0f) gain %.3f: voice %d",
                a.em, e.id, e.bank, e.patch, (double)a.pos.x, (double)a.pos.y, (double)a.pos.z, (double)a.gain,
                a.voice);
    if (a.voice < 0)
        a.voice = -2;
}

/** One presented tick of the ambient emitters (0x116774 -> 0x22b370 per view, then 0x22d370). */
void AmbientTick(void)
{
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!sSnd.nEm || !audio)
        return;
    Presentation scope;
    for (int i = 0; i < sSnd.slots; i++)
        sSnd.amb[i].touched = 0;
    const int views = cSSXAudio_GetNumViews();
    for (int v = 0; v < views && v < 2; v++) {
        const t4Vector* cam = (const t4Vector*)cSSXAudio_GetCameraPos(audio, v);
        if (!cam)
            continue;
        for (int k = 0; k < sSnd.nEm; k++) {
            Emitter& e = sSnd.em[k];
            if (v == 0)
                e.inst = e.handle == kPlaced ? 0 : Instance(e.handle);
            if (!e.inst && e.handle != kPlaced)
                continue;
            t4Vector at;
            const float g = Gain(e, *cam, &at);
            if (g > 0.0f)
                Touch(k, g, v, at);
        }
    }
    for (int i = 0; i < sSnd.slots; i++) {
        Ambient& a = sSnd.amb[i];
        if (!a.used)
            continue;
        if (a.touched) {
            Update(audio, a);
            continue;
        }
        if (a.voice >= 0 && sSnd.em[a.em].bank == 1) {  // 0x22c5a0: a crowd object leaves (0x220f98)
            static_cast<cCrowdSys*>(audio)->RemoveObject(a.voice, sSnd.fade);
            sSnd.ambStopped++;
        } else if (a.voice >= 0) {                  // 0x22c5a0: faded out, the slot freed
            Stop(audio, a.voice, sSnd.fade);
            if (sSnd.em[a.em].bank == 2)
                sSnd.swapFreeAt = sSnd.presented + (int)(sSnd.fade * 60.0f + 0.999f);
        }
        a.used = 0;
    }
    if (sSnd.crowdSize) {
        cBankInstance& b = static_cast<cBankManager&>(*audio).mBank[kCrowdSlot];
        CheerBank(audio, b.mBankStatus == USED && b.mpMainMemData == (char*)sCrowdWork);
    }
}

/** Reads world @p world's crowd bank (.cbk) and swap banks (.swp), if the big at @p path has them. */
void LoadBanks(const char* world, const char* path)
{
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.cbk", world);
    if (Member(path, want, &off, &len)) {
        if (!sCrowdOrig) {
            sCrowdOrig = (unsigned char*)malloc(kMaxBank);
            sCrowdWork = (unsigned char*)malloc(kMaxBank);
            if (!sCrowdOrig || !sCrowdWork)
                HostFatal("tracks", "sounds: out of memory");
        }
        if (len < 0x14 || len > kMaxBank || PlatOverlayReadPath(path, off, sCrowdOrig, len, 0) != (long)len ||
            memcmp(sCrowdOrig, "BNKl", 4) != 0)
            HostFatal("tracks", "%s: %s is not an EA bank", world, want);
        sSnd.crowdSize = len;
    }
    snprintf(want, sizeof want, "data/worlds/%s.swp", world);
    if (!Member(path, want, &off, &len))
        return;
    if (!sSwapData) {
        sSwapData = (unsigned char*)malloc(kMaxSwap);
        sSwapWork = (unsigned char*)malloc(kMaxBank);
        if (!sSwapData || !sSwapWork)
            HostFatal("tracks", "sounds: out of memory");
    }
    if (len < 12 || len > kMaxSwap || PlatOverlayReadPath(path, off, sSwapData, len, 0) != (long)len ||
        memcmp(sSwapData, "PCSW", 4) != 0 || Le32(sSwapData + 4) != 1 || Le32(sSwapData + 8) > (unsigned)kSwapBanks ||
        len < 12 + 40 * Le32(sSwapData + 8))
        HostFatal("tracks", "%s: %s is not a version-1 swap member: recompile the track", world, want);
    sSnd.nSwap = (int)Le32(sSwapData + 8);
    for (int k = 0; k < sSnd.nSwap; k++) {
        const unsigned char* r = sSwapData + 12 + 40 * k;
        sSnd.swapOff[k] = Le32(r);
        sSnd.swapSize[k] = Le32(r + 4);
        memcpy(sSnd.swapName[k], r + 8, 31);
        sSnd.swapName[k][31] = 0;
        if (sSnd.swapSize[k] < 0x14 || sSnd.swapSize[k] > kMaxBank || sSnd.swapOff[k] > len ||
            sSnd.swapSize[k] > len - sSnd.swapOff[k] || memcmp(sSwapData + sSnd.swapOff[k], "BNKl", 4) != 0)
            HostFatal("tracks", "%s: %s: swap bank %d is malformed", world, want, k);
    }
}

/**
 * SSX (2000)'s box hits (round T7H): each presented tick, a rider inside an owner's trigger box runs its chain's sounds
 * when the gate allows (once; a Debounce's frames; every hit), each at its position with the world sounds' options.
 */
void BoxTick(cGame* game)
{
    cAI* ai = game ? game->AI : 0;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!ai || !audio || !Attached(audio))
        return;
    for (int i = 0; i < sSnd.nBox; i++) {
        BoxHit& g = sSnd.box[i];
        if (g.group != i || g.done || sSnd.presented < g.next)
            continue;
        int who = -1;
        for (int r = 0; r < ai->NumberOfRidersAllocated && r < 6 && who < 0; r++) {
            const cRider* rd = ai->Riders[r];
            if (!rd)
                continue;
            const float d[3] = {rd->mPosition.x - g.centre[0], rd->mPosition.y - g.centre[1],
                                rd->mPosition.z - g.centre[2]};
            int in = 1;
            for (int a = 0; a < 3 && in; a++) {
                const float t = d[0] * g.axis[a][0] + d[1] * g.axis[a][1] + d[2] * g.axis[a][2];
                in = t <= g.len2[a] && -t <= g.len2[a];
            }
            if (in)
                who = r;
        }
        if (who < 0)
            continue;
        g.done = g.once;
        g.next = sSnd.presented + (g.frames > 0 ? g.frames : 1);
        Presentation scope;
        for (int k = i; k < sSnd.nBox && sSnd.box[k].group == i; k++) {
            BoxHit& b = sSnd.box[k];
            void* key = &sSnd.box[b.key];
            if (InHistory(key)) {
                sSnd.skipped++;
                if (Log())
                    HostLog("tracks", "sounds: box %d patch %d (rider %d) skipped (in the play history)", k, b.patch,
                            who);
                continue;
            }
            int h = Play(audio, b.patch, &b.at, 0x7F, key, sSnd.radius, cSSXAudio_GetClosestCamera_view(audio, &b.at),
                         sSnd.history, sSnd.vanish);
            sSnd.boxPlayed++;
            if (Log())
                HostLog("tracks", "sounds: box %d patch %d (rider %d) at (%.0f, %.0f, %.0f): voice %d", k, b.patch,
                        who, (double)b.at.x, (double)b.at.y, (double)b.at.z, h);
        }
    }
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
    PcTracksCrowdsLoad(world, path);
    PcTracksOgCrowdsLoad(world, path);
    PcTracksParticlesLoad(world, path);
    PcTracksScreensLoad(world, path);
    PcTracksLensLoad(world, path);
    snprintf(want, sizeof want, "data/worlds/%s.snd", world);
    if (!Member(path, want, &off, &len))
        return;
    const unsigned int kBuf = kHeaderBox + kMaxHits * 8 + kMaxEmitters * kEmitterBytes + kMaxBox * kBoxBytes + 4 +
                              kMaxForceHits * 8;
    static unsigned char* buf;          // the .snd member (over 64 KB): on the heap, at the first load (round R2I)
    if (!buf && !(buf = (unsigned char*)malloc(kBuf)))
        HostFatal("tracks", "sounds: out of memory");
    char bwant[48];
    snprintf(bwant, sizeof bwant, "data/worlds/%s.bnk", world);
    const int ok = len >= kHeader && len <= kBuf && PlatOverlayReadPath(path, off, buf, len, 0) == (long)len &&
                   memcmp(buf, "PCTS", 4) == 0;
    const unsigned int v = ok ? Le32(buf + 4) : 0;
    unsigned int body = 0;              // the size to the box hits' end (versions 3 and 4 have them); 0: malformed
    if (v >= 2 && v <= 4 && (v == 2 || len >= kHeaderBox) && Le32(buf + 8) <= (unsigned int)kMaxHits &&
        Le32(buf + 60) <= (unsigned int)kMaxEmitters && (v == 2 || Le32(buf + 76) <= (unsigned int)kMaxBox))
        body = (v == 2 ? kHeader : kHeaderBox) + Le32(buf + 8) * 8 + Le32(buf + 60) * kEmitterBytes +
               (v == 2 ? 0u : Le32(buf + 76) * kBoxBytes);
    const unsigned int nForce = v == 4 && len >= body + 4 ? Le32(buf + body) : 0;   // version 4: the force hits
    if (!body || Le32(buf + 72) > (unsigned int)kAmbient || nForce > (unsigned int)kMaxForceHits ||
        len != body + (v == 4 ? 4 + nForce * 8 : 0u) || !Member(path, bwant, &boff, &blen) || blen < 0x14 ||
        blen > kMaxBank)
        HostFatal("tracks", "%s: %s / %s are not a version-2, -3 or -4 sound member and a bank: recompile the track "
                  "(tools/tracks/compile.py)", world, want, bwant);
    if (!sOrig) {
        sOrig = (unsigned char*)malloc(kMaxBank);
        sWork = (unsigned char*)malloc(kMaxBank);
        if (!sOrig || !sWork)
            HostFatal("tracks", "sounds: out of memory");
    }
    if (!sSnd.hits) {
        sSnd.hits = (Hit*)malloc(sizeof(Hit) * kMaxHits);
        sSnd.em = (Emitter*)malloc(sizeof(Emitter) * kMaxEmitters);
        sSnd.box = (BoxHit*)malloc(sizeof(BoxHit) * kMaxBox);
        if (!sSnd.hits || !sSnd.em || !sSnd.box)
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
    const int v3 = v >= 3;              // version 4 keeps version 3's layout before its force hits
    const unsigned int head = v3 ? kHeaderBox : kHeader;
    sSnd.nBox = v3 ? (int)Le32(buf + 76) : 0;
    sSnd.vanish = v3 ? LeF(buf + 80) : 0.0f;
    for (int i = 0; i < sSnd.nHits; i++) {
        sSnd.hits[i].handle = Le32(buf + head + 8 * i);
        sSnd.hits[i].patch = Le32(buf + head + 8 * i + 4);
        sSnd.hits[i].inst = 0;
    }
    sSnd.nEm = (int)Le32(buf + 60);
    sSnd.fade = LeF(buf + 64);
    sSnd.scale = LeF(buf + 68);
    sSnd.slots = (int)Le32(buf + 72);
    const unsigned char* er = buf + head + 8 * sSnd.nHits;
    for (int i = 0; i < sSnd.nEm; i++, er += kEmitterBytes) {
        Emitter& e = sSnd.em[i];
        e.handle = Le32(er);
        e.type = er[4];
        e.bank = er[5];
        e.swap = er[6];
        e.cls = er[7];
        e.patch = (int)Le32(er + 8);
        e.id = (int)Le32(er + 12);
        for (int k = 0; k < 3; k++) {
            e.off[k] = LeF(er + 16 + 4 * k);
            e.rad[k] = LeF(er + 28 + 4 * k);
            e.axis[k] = LeF(er + 40 + 4 * k);
        }
        if (e.type > 1 || e.bank > 2 || e.cls > 5 || e.patch < 0 || (e.bank == 1 && e.patch >= kCrowdPatches))
            HostFatal("tracks", "%s: %s: emitter %d is malformed", world, want, i);
    }
    for (int i = 0; i < sSnd.nBox; i++, er += kBoxBytes) {
        BoxHit& b = sSnd.box[i];
        b.at.x = LeF(er);
        b.at.y = LeF(er + 4);
        b.at.z = LeF(er + 8);
        b.at.w = 1.0f;
        for (int k = 0; k < 3; k++) {
            b.centre[k] = LeF(er + 12 + 4 * k);
            for (int j = 0; j < 3; j++)
                b.axis[k][j] = LeF(er + 24 + 12 * k + 4 * j);
            b.len2[k] = b.axis[k][0] * b.axis[k][0] + b.axis[k][1] * b.axis[k][1] + b.axis[k][2] * b.axis[k][2];
        }
        b.patch = (int)Le32(er + 60);
        b.once = (int)Le32(er + 64);
        b.frames = (int)Le32(er + 68);
        b.next = 0;
        b.done = 0;
        b.group = i > 0 && !memcmp(b.centre, sSnd.box[i - 1].centre, sizeof b.centre) &&
                  !memcmp(b.axis, sSnd.box[i - 1].axis, sizeof b.axis) ? sSnd.box[i - 1].group : i;
        b.key = i;
        for (int k = b.group; k < i; k++)
            if (!memcmp(&sSnd.box[k].at, &b.at, sizeof b.at)) {
                b.key = sSnd.box[k].key;
                break;
            }
        if (b.patch < 0 || b.once > 1 || b.frames < 0)
            HostFatal("tracks", "%s: %s: box hit %d is malformed", world, want, i);
    }
    sSnd.nForce = (int)nForce;          // er: the box hits' end
    for (int i = 0; i < sSnd.nForce; i++) {
        sSnd.forceIndex[i] = (int)Le32(er + 4 + 8 * i);
        sSnd.forcePatch[i] = (int)Le32(er + 8 + 8 * i);
        if (sSnd.forceIndex[i] < 0 || sSnd.forcePatch[i] < 0)
            HostFatal("tracks", "%s: %s: force hit %d is malformed", world, want, i);
    }
    sSnd.cheerBankWas = -1;
    sSnd.swapIn = -1;
    LoadBanks(world, path);
    for (int i = 0; i < sSnd.nEm; i++)
        if ((sSnd.em[i].bank == 1 && !sSnd.crowdSize) || (sSnd.em[i].bank == 2 && sSnd.em[i].swap >= sSnd.nSwap))
            HostFatal("tracks", "%s: emitter %d names a bank the track does not carry", world, i);
    static const unsigned int seed[6] = {0x5EED0001u, 0x5EED0002u, 0x5EED0003u, 0x5EED0004u, 0x5EED0005u,
                                         0x5EED0006u};
    memcpy(sSnd.rng, seed, sizeof seed);    // a fixed start: the same draws on every run
    sSnd.loaded = 1;
    HostLog("tracks", "%s: sounds: %u-byte bank, %d hit instances, world radius %.0f m; %d ambient emitters, crowd "
            "bank %u bytes, %d swap banks", world, blen, sSnd.nHits, (double)sSnd.radius, sSnd.nEm, sSnd.crowdSize,
            sSnd.nSwap);
    if (v3)
        HostLog("tracks", "%s: sounds: %d box hits (SSX 2000's hit chains), world vanish %.0f m", world, sSnd.nBox,
                (double)sSnd.vanish);
    if (sSnd.nForce)
        HostLog("tracks", "%s: sounds: %d boost volumes with a hit sound", world, sSnd.nForce);
}

/** Member @p want of the BIGF big at overlay path @p path: its offset and size (pc/tracks/crowds.cpp). */
extern "C" int PcTracksBigMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    return Member(path, want, off, len);
}

/**
 * The game module's teardown (hook game_purge, cGame::purge, before cSSXAudio::InGameDeInit and InGamePurge): stops
 * this file's voices and detaches its banks while the game's audio is still up. InGamePurge unloads bank slots 0-16
 * with BANK_UnLoad, and cBankInstance::Unload frees a used slot's image with MEM_free when the slot's mAllocLocation is
 * keSoundMemLocation_Dynamic (0: what a slot that AllocMem never gave memory holds). The course bank (slot 8) and the
 * crowd bank (slot 9) are this file's host memory, so that free broke the game heap: the crash on Quit after a sound
 * had attached them (round T5F5; the user's logs: dlfree from BANK_UnLoad in InGamePurge). Retail's track banks in
 * those slots are stream data, detached when their world section goes (cSSXAudio::UnAttachAudioBank), before the
 * purge. The loaded members stay (PcTracksSoundsClear forgets them when location 22 is left); a later sound attaches
 * the banks again.
 */
extern "C" void PcTracksSoundsPurge(void)
{
    if (!sSnd.loaded)
        return;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio)
        return;
    Presentation scope;
    for (int i = 0; i < sSnd.slots; i++) {
        const Ambient& a = sSnd.amb[i];
        if (a.used && sSnd.em[a.em].bank == 1 && a.voice >= 0)
            static_cast<cCrowdSys*>(audio)->RemoveObject(a.voice, 0.0f);  // a crowd object (round R2I)
        else if (a.used)
            Stop(audio, a.voice, 0.0f);
        sSnd.amb[i].used = 0;           // no handle outlives the game module (the front end reuses them)
    }
    CheerBank(audio, 0);                // the crowd instances' cheers back on their own bank before slot 9 goes
    int detached = 0;
    const int slots[3] = {kSlot, kCrowdSlot, kSwapSlot};
    const unsigned char* const works[3] = {sWork, sCrowdWork, sSwapWork};
    cBankManager& bm = *audio;
    for (int k = 0; k < 3; k++) {
        const cBankInstance& b = bm.mBank[slots[k]];
        detached += works[k] && b.mBankStatus == USED && b.mpMainMemData == (const char*)works[k];
        DetachAt(audio, slots[k], works[k]);
    }
    sSnd.swapIn = -1;
    HostLog("tracks", "sounds: %d bank(s) detached before the game's audio purge", detached);
}

/**
 * The crowds' reaction (round R2I; pc/tracks/crowds.cpp): the crowd system's current cheer on view @p view
 * (cCrowdSys::GetCurrentCheer, as Tricky's CrowdBox update reads it: 0x2213f8 from 0x145da4): 0 none, intensity + 1
 * for a trick or anticipation cheer, ~intensity for a fall's. Called in the presentation scope (never recorded).
 */
extern "C" int PcTracksSoundsCheer(int view)
{
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio || view < 0)
        return 0;
    Presentation scope;
    return static_cast<cCrowdSys*>(audio)->GetCurrentCheer(view);
}

/** Forgets the sounds and the crowds (a world picked or left): detaches the banks that are still ours. */
extern "C" void PcTracksSoundsClear(void)
{
    PcTracksCrowdsClear();
    PcTracksOgCrowdsClear();
    PcTracksParticlesClear();
    PcTracksScreensClear();
    PcTracksLensClear();
    if (sSnd.loaded) {
        cSSXAudio* audio = cAudioInterface_bxAudio();
        if (audio) {
            Presentation scope;
            for (int i = 0; i < sSnd.slots; i++) {
                const Ambient& a = sSnd.amb[i];
                if (a.used && sSnd.em[a.em].bank == 1 && a.voice >= 0)
                    static_cast<cCrowdSys*>(audio)->RemoveObject(a.voice, 0.0f);
                else if (a.used)
                    Stop(audio, a.voice, 0.0f);
            }
            CheerBank(audio, 0);
            DetachAt(audio, kSlot, sWork);
            DetachAt(audio, kCrowdSlot, sCrowdWork);
            DetachAt(audio, kSwapSlot, sSwapWork);
        }
        if (sSnd.played || sSnd.skipped)
            HostLog("tracks", "sounds: %d played (%d box hits), %d skipped this visit", sSnd.played, sSnd.boxPlayed,
                    sSnd.skipped);
        if (sSnd.ambStarted || sSnd.ambWaited || sSnd.ambFull)
            HostLog("tracks", "sounds: ambient: %d voices started, %d stopped, %d swap waits, %d full-table drops",
                    sSnd.ambStarted, sSnd.ambStopped, sSnd.ambWaited, sSnd.ambFull);
    }
    Hit* hits = sSnd.hits;              // the heap tables stay for the next world
    Emitter* em = sSnd.em;
    BoxHit* box = sSnd.box;
    memset(&sSnd, 0, sizeof sSnd);
    sSnd.hits = hits;
    sSnd.em = em;
    sSnd.box = box;
    sSnd.resolvedTick = -1;
    sSnd.cheerBankWas = -1;
}

/**
 * Round T7T: a box row's sound (pc/tracks/particles.cpp, SSX 2000's fireworks: 0x1fe810 plays the course bank's patch
 * at the instance that runs the record) now, at @p at, as WorldSoundNow plays a script's. Each call takes a key of
 * its own in the play history: a box takes no new hit before its fires and sounds are over (particles.cpp), so OG's
 * history (0x1fd470, 50 frames per owner) never meets a repeat there. Presentation only, from the presented tick.
 */
extern "C" void PcTracksSoundsAt(int patch, const float at[3])
{
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!sSnd.loaded || !audio || !at || PcRollbackResimulating())
        return;
    Presentation scope;
    static t4Vector pos[kMaxQueue];     // a static voice position must outlive the call (the voice reads it)
    static int next;
    t4Vector& p = pos[next % kMaxQueue];
    const void* key = &pos[next++ % kMaxQueue];
    p.x = at[0], p.y = at[1], p.z = at[2], p.w = 1.0f;
    if (!Attached(audio)) {
        sSnd.skipped++;
        return;
    }
    int h = Play(audio, patch, &p, 0x7F, (void*)key, sSnd.radius, cSSXAudio_GetClosestCamera_view(audio, &p), sSnd.history,
                 sSnd.vanish);
    sSnd.boxPlayed++;
    if (Log())
        HostLog("tracks", "sounds: box row patch %d at (%.0f, %.0f, %.0f): voice %d", patch, (double)p.x, (double)p.y,
                (double)p.z, h);
}

/**
 * Hook track_world_sound (cSSXAudio::WorldSound, a world script's PlayAudio): on an imported track every world sound
 * is Tricky's (the patch | the frames to wait << 8), or a particle fire (the particle member's mark | the fire).
 * @return nonzero (handled) on an imported track.
 */
extern "C" int PcHook_track_world_sound(struct cSSXAudio* audio, struct tInstanceRecord* inst, int sound)
{
    if (PcTracksParticlesScript(inst, sound))
        return 1;                               // a particle fire (pc/tracks/particles.cpp), not a sound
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
    sSnd.ticks++;
    if (PcRollbackResimulating())
        return;
    sSnd.presented++;
    PcTracksCrowdsTick(game);
    PcTracksOgCrowdsTick(game);
    PcTracksParticlesTick(game);
    PcTracksScreensTick(game);
    if (!sSnd.loaded)
        return;
    AmbientTick();
    if (sSnd.nBox)
        BoxTick(game);
    if (!sSnd.nQueue)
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
    Presentation scope;
    for (int k = 0; k < n; k++) {
        tInstanceRecord* inst = hits[k].Inst;
        int i = 0;
        while (i < sSnd.nHits && sSnd.hits[i].inst != inst)
            i++;
        if (!inst || i == sSnd.nHits)
            continue;
        if (audio->CameraInRange(r->mPosition, sSnd.range) < 0 || InHistory(inst) ||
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

/** The world's boost volumes with a hit sound (the .snd's version 4; 0 none): race.cpp's PcTracksSoundsForce range. */
extern "C" int PcTracksSoundsForceHits(void)
{
    return sSnd.loaded ? sSnd.nForce : 0;
}

/** Force hit @p i's force: its index in the behaviour member (race.cpp's force order), or -1 out of range. */
extern "C" int PcTracksSoundsForceIndex(int i)
{
    return i >= 0 && i < PcTracksSoundsForceHits() ? sSnd.forceIndex[i] : -1;
}

/**
 * From race.cpp (PcTracksTickInput, round MX2): force hit @p i's boost volume reaches rider @p r in a motion state
 * whose update makes Tricky's object test. It plays as an object hit does (0x216c50 from the hit handler 0x13bd40):
 * a camera within range of the rider, the volume not in the play history (the key is its entry here, one per
 * volume, every rider's), the patch at the rider's position at the volume curve's level for its speed.
 */
extern "C" void PcTracksSoundsForce(cRider* r, int i)
{
    if (!r || i < 0 || i >= PcTracksSoundsForceHits() || PcRollbackResimulating())
        return;
    cSSXAudio* audio = cAudioInterface_bxAudio();
    if (!audio)
        return;
    Presentation scope;
    void* key = &sSnd.forcePatch[i];
    if (audio->CameraInRange(r->mPosition, sSnd.range) < 0 || InHistory(key) || !Attached(audio)) {
        sSnd.skipped++;
        return;
    }
    const t4Vector& v = r->mVelocity;
    const int speed = (int)__builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    int vol = Curve(speed);
    vol = vol < 0 ? 0 : vol > 127 ? 127 : vol;
    int h = Play(audio, sSnd.forcePatch[i], &r->mPosition, vol, key, 0.0f, audio->GetClosestCamera1(r),
                 sSnd.hitHistory);
    if (Log())
        HostLog("tracks", "sounds: boost volume (force %d) patch %d, rider %d at %d cm/s -> volume %d, at (%.0f, "
                "%.0f, %.0f): voice %d", sSnd.forceIndex[i], sSnd.forcePatch[i], r->mAIIndex, speed, vol,
                (double)r->mPosition.x, (double)r->mPosition.y, (double)r->mPosition.z, h);
}
