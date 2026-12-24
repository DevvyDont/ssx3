#include "common.h"
#include "bx/math3d.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/midisys.h"
#include "sound/fileparser.h"
#include "sound/banksys.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
class cBankMonitorInstance;
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
extern "C" void cCrowdSys_RequestAnticipation(cCrowdSys* self, int i);
extern "C" void cCrowdSys_CancelAnticipation(cCrowdSys* self, int i);
extern "C" void cCrowdSys_PlayTrickCheer(cCrowdSys* self, int level, int i);
extern "C" void cCrowdSys_PlayFallCheer(cCrowdSys* self, int a1, int i);
// From peak3project's fork (github.com/peak3project/ssx3).
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
static inline void OPTS_Callback(cBankManager& m, tSndCallback cb)
{
    cBankMonitor& s = m;
    s.mCallback[m.mInst] = cb;
}

extern "C" void* __15tCrowdEventData(tCrowdEventData* self);
extern "C" int sprintf(char* buf, const char* fmt, ...);
#endif

//100%
INCLUDE_ASM("sound/crowdsys", __15tCrowdEventData);
#ifdef SKIP_ASM
/**
 * Constructs a crowd sample list: no samples, all 5 pointers cleared.
 *
 * cCrowdSys_cCrowdSys runs it for the TRICK, FALL and ANTICIPATE lists of each of the 3 intensities.
 */
tCrowdEventData::tCrowdEventData()
{
    int i;
    mNumEventData = 0;
    for (i = 4; i >= 0; i--) {
        mpData[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_15tCrowdEventData);
#ifdef SKIP_ASM
extern "C" void tCrowdEventData_FreeSamples(tCrowdEventData*);

/**
 * Destroys a crowd sample list: frees its samples (tCrowdEventData_FreeSamples) and, with bit 0 of g++'s delete flag, the list itself.
 *
 * _$_9cCrowdSys runs it for each list.
 */
tCrowdEventData::~tCrowdEventData()
{
    FreeSamples();
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", tCrowdEventData_LoadSample);
#ifdef SKIP_ASM
extern "C" void* FILE_loadz(const char* name, int flags);

/**
 * Loads one crowd sample file (FILE_loadz) into the next free slot of a sample list; returns whether it was added.
 *
 * A full list (5 samples) or a failed load returns false. cCrowdSys_ReadSection calls it for the TRICK, FALL and ANTICIPATE
 * entries of crowd.inf.
 *
 * @param name  the file name
 * @param flags  the FILE_loadz flags (0)
 * @return true when the sample was added, else false
 */
bool tCrowdEventData::LoadSample(const char* name, int flags)
{
    if (mNumEventData >= 5 ||
        (mpData[mNumEventData] = FILE_loadz(name, flags), mpData[mNumEventData] == 0)) {
        return false;
    }
    mNumEventData++;
    return true;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", tCrowdEventData_GetRandomSample);
#ifdef SKIP_ASM
struct sSndRandList {
    unsigned int count;
    int items[1];
};

/**
 * Picks a random sample of a crowd sample list (items[BXrand() % count]), or 0 for an empty list.
 *
 * @param list  the sample list (tCrowdEventData)
 * @return the sample data, or 0
 */
extern "C" int tCrowdEventData_GetRandomSample(sSndRandList* list)
{
    if (list->count == 0) {
        return 0;
    }
    return list->items[BXrand() % list->count];
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", tCrowdEventData_FreeSamples);
#ifdef SKIP_ASM
/**
 * Frees every sample of a crowd sample list (cMemMan_free) and empties it.
 */
void tCrowdEventData::FreeSamples()
{
    tCrowdEventData* list = this;
    for (int i = 0; i < list->mNumEventData; i++) {
        if (list->mpData[i] != 0) {
            cMemMan_free(list->mpData[i]);
        }
        list->mpData[i] = 0;
    }
    list->mNumEventData = 0;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_cCrowdInstance);
#ifdef SKIP_ASM
struct cCrowdInstance_cCrowdInstance_sTriple {
    int a;
    int b;
    int c;
};

struct cCrowdInstance_cCrowdInstance_sChan {
    int e0;
    int e4;
    int e8;
    char pad[0x20 - 0xC];
    int index;      // +0x20
    char pad2[0x30 - 0x24];
    cCrowdInstance_cCrowdInstance_sChan() {}
};

// The constructor's view of a cCrowdInstance (sound/crowdsys.h): the named fields carry the class's member names at
// the same offsets (f10..f1C are the words of mCrowdPos, all ints here as the constructor stores them).
struct cCrowdInstance_cCrowdInstance_sObj {
    int mViewPort;
    char pad4[0x10 - 0x4];
    int f10;
    int f14;
    int f18;
    int f1C;
    cCrowdInstance_cCrowdInstance_sTriple triples[15];  // 0x20
    int mNumCrowdObjects;
    int mCrowdBank;
    int fDC;
    cCrowdInstance_cCrowdInstance_sChan chans[3];       // 0xE0
    int mNumCrowdAmbience;
    int mCheerHandle;
    int mLoudness;
    int mpVolControl;
    int mCheerState;
    int mAmbientCheerIntensity;
    int mCheerTimeLeft;
    int mCurrentCheer;
    cCrowdInstance_cCrowdInstance_sObj() __asm__("cCrowdInstance_cCrowdInstance");
};

/**
 * Constructs a crowd instance: no viewport, no crowd objects or ambient loops, no cheer.
 *
 * Sets mViewPort, mCrowdBank and the cheer handle mCheerHandle to -1, mAmbientCheerIntensity to 3 (none), the averaged
 * position, mNumCrowdObjects, mNumCrowdAmbience and the cheer fields to 0, clears the 15 crowd object slots and gives
 * the 3 ambient loops their index (index) and sampleID / handle -1. cCrowdSys_Init runs it on each element of its
 * "CrowdInstances" array.
 */
cCrowdInstance_cCrowdInstance_sObj::cCrowdInstance_cCrowdInstance_sObj()
    : mViewPort(-1), f10(0), f14(0), f18(0), f1C(0), mNumCrowdObjects(0), mCrowdBank(-1),
      mNumCrowdAmbience(0), mCheerHandle(-1), mLoudness(0), mpVolControl(0), mCheerState(0), mAmbientCheerIntensity(3),
      mCheerTimeLeft(0), mCurrentCheer(0)
{
    int i;
    for (i = 0; i < 15; i++) {
        triples[i].a = 0;
        triples[i].b = 0;
        triples[i].c = 0;
    }
    for (i = 0; i < 3; i++) {
        *(int*)((char*)this + i * 0x30 + 0x100) = i;
        *(int*)((char*)this + i * 0x30 + 0xE0) = -1;
        *(int*)((char*)this + i * 0x30 + 0xE4) = -1;
        *(int*)((char*)this + i * 0x30 + 0xE8) = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_14cCrowdInstance);
#ifdef SKIP_ASM
extern "C" void cCrowdInstance_StopCheer(cCrowdInstance* self);
extern "C" void cCrowdInstance_RemoveAllObjects(cCrowdInstance* self, float v);

/**
 * Destroys a crowd instance: stops its cheer (cCrowdInstance_StopCheer), removes all its crowd objects (cCrowdInstance_RemoveAllObjects(self, 0))
 * and, with bit 0 of g++'s delete flag, deletes it.
 *
 * cCrowdSys_Shutdown runs it on each element of the "CrowdInstances" array, from the last one down.
 */
cCrowdInstance::~cCrowdInstance()
{
    StopCheer();
    RemoveAllObjects(0.0f);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_Update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts (prototype class): the play-option stack; push = cur++ and copy def into mCurrent[cur]. The
// allocation tags of its ctor (sound/sndplayopts) name the arrays: ch = mCurrent, p34 = mPosStatic,
// vals = mBaseVol, p3C = mVolControl, p60 = mPtr, p64 = mViewport, p68 = mVanish, p6C = mRadius, p70 = mDelay,
// p74 = mExternalVol, p78 = mMapToMaxVol, p7C = mCloseOnEnd, p80 = mTwoPlayerPan, p84 = mTwoPlayerSide.
// cBankManager as this unit sees it: only its cSndPlayOpts part at 0x1D8 is used here.
// handle lists (tCrowdEventData::tCrowdEventData clears them; tCrowdEventData_GetRandomSample picks from one) and their timing floats.
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
// A crowd position vector (16-byte aligned, empty ctor, component access by index).
struct sCrowdVec {
    float x, y, z, w;
    sCrowdVec() {}
    float& operator[](int i) { return (&x)[i]; }
} __attribute__((aligned(16)));

// cBankSys::SFX_Begin as the crowd code uses it: pushes a voice (cSndPlayOpts push + the a4 / a8 values) with
// its mCloseOnEnd value as a parameter (the target keeps that 1 in a spilled pseudo that reload rematerialises
// after the mDelay stores; with a literal it is a fresh li).
static inline void crowdBegin(cBankSys* self, int a, int b, int closeOnEnd)
{
    cBankManager& m = *self;
    cBankMonitor& s = m;
    m.mInst++;
    s.mCurrent[m.mInst] = m.mDefault;
    m.mPosition[m.mInst] = 0;
    s.mPosStatic[m.mInst] = 0;
    s.mBaseVol[m.mInst] = s.mCurrent[m.mInst].vol;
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
    s.mCloseOnEnd[m.mInst] = closeOnEnd;
    self->mBank[self->mInst] = a;
    self->mPatch[self->mInst] = b;
}

// The crowd sound object (sound/crowdsys.cpp in the prototype; member names from its asserts where known).
struct sCrowdGrp4E88 {
    int key;                 // 0x00
    int handle;              // 0x04
    int cnt;                 // 0x08
    int pad0C;
    sCrowdVec vec;            // 0x10
    int idx;                 // 0x20
    char pad24[0xC];
};
struct sCrowdSlot4E88 {
    sCrowdVec* pCrowdObjectPos; // 0x00
    int loudness;                  // 0x04
    sCrowdGrp4E88* grp;      // 0x08
};
struct sCrowd4E88 {
    int mViewPort;           // 0x000
    char pad4[0xC];
    sCrowdVec vec10;          // 0x010
    sCrowdSlot4E88 slots[15]; // 0x020
    int count;               // 0x0D4
    int mCrowdBank;                 // 0x0D8
    char padDC[4];
    sCrowdGrp4E88 groups[3]; // 0x0E0
    int mode;                // 0x170
    int handle;              // 0x174
    int vol;                 // 0x178
    float* mpVolControl;                // 0x17C
    int state;               // 0x180
    char pad184[8];
    int mCurrentCheer;                // 0x18C
};
// The voice cBankMonitor_BANKMONITOR_GetHandle hands back (only its volume is set here).
struct sCrowdVoice {
    char pad0[0x64];
    int vol;                 // 0x64
};

/**
 * Updates a crowd instance each frame: its averaged position and loudness, its ambient loops and its cheer voice.
 *
 * With no crowd objects it does nothing. The objects' positions are averaged, each weighted by its loudness against the
 * loudest so far, and every quieter object adds a quarter of its loudness; with two or more ambient loops
 * (mNumCrowdAmbience) the same is done per loop. With one loop, that loop follows the overall average at the overall
 * loudness; otherwise each used loop follows its own. A loop whose voice is gone is restarted (bank mCrowdBank, its
 * sampleID, the vol control mpVolControl, viewport mViewPort, callback cCrowdSys_LoopPitchCallback); a live one just
 * gets the volume.
 * When a cheer is wanted (mCheerState), the crowd system's GetTrickPowerLevel (virtual slot 2, cSSXAudio's) gives the
 * anticipation intensity 0..2 or 3 (none); 1 and 2 are kept in mCurrentCheer, and state 1 with an intensity starts a
 * random ANTICIPATE sample of it (cMidiSys_OpenMidiOpts / cMidiSys_PlayMidi) at the averaged position, moving to state 2. A cheer
 * voice that has ended is stopped (cCrowdInstance_StopCheer) and mCurrentCheer cleared; a live one gets the loudness. The loudness
 * and position are stored in mLoudness and mCrowdPos. cCrowdSys_Update calls it for every instance.
 */
void cCrowdInstance_Update(sCrowd4E88* self)
{
    if (self->count == 0) {
        return;
    }
    int k = 0;
    int bonus = 0;
    sCrowdVec mean;
    mean[0] = 0;
    mean[1] = 0;
    mean[2] = 0;
    mean[3] = 0;
    sCrowdVec chanPos[3];
    int chanDist[3];
    int chanSum[3];
    int i;
    for (i = 0; i < 3; i++) {
        chanPos[i][0] = 0;
        chanPos[i][1] = 0;
        chanPos[i][2] = 0;
        chanPos[i][3] = 0;
        chanDist[i] = 0;
        chanSum[i] = 0;
    }
    sCrowdSlot4E88* pCurrCrowdObjectInfo;
    sCrowdGrp4E88* pCurrAmbientInfo;
    do {
        pCurrCrowdObjectInfo = &self->slots[k];
        pCurrAmbientInfo = pCurrCrowdObjectInfo->grp;
        k++;
        if (pCurrCrowdObjectInfo->pCrowdObjectPos != 0) {
            break;
        }
    } while (k < 15);
    mean = *pCurrCrowdObjectInfo->pCrowdObjectPos;
    int best = pCurrCrowdObjectInfo->loudness;
    chanPos[pCurrAmbientInfo->idx] = mean;
    chanDist[pCurrAmbientInfo->idx] = pCurrCrowdObjectInfo->loudness;
    for (i = 1; i < self->count; i++) {
        do {
            pCurrCrowdObjectInfo = &self->slots[k];
            pCurrAmbientInfo = pCurrCrowdObjectInfo->grp;
            k++;
            if (pCurrCrowdObjectInfo->pCrowdObjectPos != 0) {
                break;
            }
        } while (k < 15);
        float w = (float)pCurrCrowdObjectInfo->loudness / (float)(best + pCurrCrowdObjectInfo->loudness);
        mean[0] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[0] - mean[0]) * w;
        mean[1] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[1] - mean[1]) * w;
        mean[2] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[2] - mean[2]) * w;
        if (best < pCurrCrowdObjectInfo->loudness) {
            bonus += best >> 2;
            best = pCurrCrowdObjectInfo->loudness;
        } else {
            bonus += pCurrCrowdObjectInfo->loudness >> 2;
        }
        if (self->mode >= 2) {
            w = (float)pCurrCrowdObjectInfo->loudness /
                (float)(chanDist[pCurrAmbientInfo->idx] + pCurrCrowdObjectInfo->loudness);
            chanPos[pCurrAmbientInfo->idx][0] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[0] - chanPos[pCurrAmbientInfo->idx][0]) * w;
            chanPos[pCurrAmbientInfo->idx][1] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[1] - chanPos[pCurrAmbientInfo->idx][1]) * w;
            chanPos[pCurrAmbientInfo->idx][2] += ((*pCurrCrowdObjectInfo->pCrowdObjectPos)[2] - chanPos[pCurrAmbientInfo->idx][2]) * w;
            if (chanDist[pCurrAmbientInfo->idx] < pCurrCrowdObjectInfo->loudness) {
                chanSum[pCurrAmbientInfo->idx] += chanDist[pCurrAmbientInfo->idx] >> 2;
                chanDist[pCurrAmbientInfo->idx] = pCurrCrowdObjectInfo->loudness;
            } else {
                chanSum[pCurrAmbientInfo->idx] += pCurrCrowdObjectInfo->loudness >> 2;
            }
        }
    }
    best += bonus;
    if (self->mode == 1) {
        if (pCurrAmbientInfo->handle >= 0) {
            sCrowdVec* pos = &pCurrAmbientInfo->vec;
            pCurrAmbientInfo->vec = mean;
            sCrowdVoice* voiceInst
                    = (sCrowdVoice*)gpCrowdSys->BANKMONITOR_GetHandle(
                    pCurrAmbientInfo->handle, 1);
            if (voiceInst == 0) {
                crowdBegin(gpCrowdSys, self->mCrowdBank, pCurrAmbientInfo->key, 1);
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mPosition[bankMgr.mInst] = (const t4Vector*)pos;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    cBankMonitor& ss = bankMgr;
                    ss.mBaseVol[bankMgr.mInst] = best;
                    ss.mCurrent[bankMgr.mInst].vol = SND_MAX(0, SND_MIN(ss.mBaseVol[ss.mInst], 0x7F));
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mVolControl[bankMgr.mInst] = self->mpVolControl;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mExternalVol[bankMgr.mInst] = 1;
                }
                ::OPTS_Callback(*gpCrowdSys, &cCrowdSys::LoopPitchCallback);
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mPtr[bankMgr.mInst] = self;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mCloseOnEnd[bankMgr.mInst] = 0;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mViewport[bankMgr.mInst] = self->mViewPort;
                }
                pCurrAmbientInfo->handle = ((cBankSys*)gpCrowdSys)->SFX_End();
            } else {
                voiceInst->vol = best;
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            pCurrAmbientInfo = &self->groups[i];
            if (pCurrAmbientInfo->cnt != 0 && pCurrAmbientInfo->handle >= 0) {
                sCrowdVec* pos = &pCurrAmbientInfo->vec;
                pCurrAmbientInfo->vec = chanPos[pCurrAmbientInfo->idx];
                sCrowdVoice* voiceInst
                        = (sCrowdVoice*)gpCrowdSys->BANKMONITOR_GetHandle(
                        pCurrAmbientInfo->handle, 1);
                if (voiceInst == 0) {
                    crowdBegin(gpCrowdSys, self->mCrowdBank, pCurrAmbientInfo->key, 1);
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mPosition[bankMgr.mInst] = (const t4Vector*)pos;
                    }
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        cBankMonitor& ss = bankMgr;
                        ss.mBaseVol[bankMgr.mInst] = chanDist[pCurrAmbientInfo->idx]
                                + chanSum[pCurrAmbientInfo->idx];
                        ss.mCurrent[bankMgr.mInst].vol = SND_MAX(0, SND_MIN(ss.mBaseVol[ss.mInst],
                                0x7F));
                    }
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mVolControl[bankMgr.mInst] = self->mpVolControl;
                    }
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mExternalVol[bankMgr.mInst] = 1;
                    }
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mViewport[bankMgr.mInst] = self->mViewPort;
                    }
                    ::OPTS_Callback(*gpCrowdSys, &cCrowdSys::LoopPitchCallback);
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mPtr[bankMgr.mInst] = self;
                    }
                    {
                        cBankManager& bankMgr = *gpCrowdSys;
                        bankMgr.mCloseOnEnd[bankMgr.mInst] = 0;
                    }
                    pCurrAmbientInfo->handle = ((cBankSys*)gpCrowdSys)->SFX_End();
                } else {
                    voiceInst->vol = chanDist[pCurrAmbientInfo->idx] + chanSum[pCurrAmbientInfo->idx];
                }
            }
        }
    }
    int outA = 0x1000;
    int outB = 0x1000;
    if (self->state != 0) {
        cCrowdSys* sys = gpCrowdSys;
        int anticipateLevel = sys->GetTrickPowerLevel(self->mViewPort, &outA, &outB);
        if (anticipateLevel == 1 || anticipateLevel == 2) {
            self->mCurrentCheer = anticipateLevel;
        }
        if (self->state == 1 && anticipateLevel != 3) {
            ((cCrowdInstance*)self)->StopCheer();
            int cheerSample = tCrowdEventData_GetRandomSample(
                    (sSndRandList*)&gpCrowdSys->mCrowdData[anticipateLevel].mAnticipate);
            if (cheerSample != 0) {
                gpCrowdSys->OpenMidiOpts(self->mCrowdBank, cheerSample);
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mPosition[bankMgr.mInst] = (const t4Vector*)&self->vec10;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    cBankMonitor& ss = bankMgr;
                    ss.mBaseVol[bankMgr.mInst] = best * outB >> 12;
                    ss.mCurrent[bankMgr.mInst].vol = SND_MAX(0, SND_MIN(ss.mBaseVol[ss.mInst], 0x7F));
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mVolControl[bankMgr.mInst] = self->mpVolControl;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mExternalVol[bankMgr.mInst] = 1;
                }
                {
                    cBankManager& bankMgr = *gpCrowdSys;
                    bankMgr.mViewport[bankMgr.mInst] = self->mViewPort;
                }
                self->handle = gpCrowdSys->PlayMidi();
                if (self->handle >= 0) {
                    self->state = 2;
                }
            }
        }
    }
    if (self->handle >= 0) {
        sCrowdVoice* voiceInst
                = (sCrowdVoice*)gpCrowdSys->BANKMONITOR_GetHandle(
                self->handle, 2);
        if (voiceInst == 0) {
            ((cCrowdInstance*)self)->StopCheer();
            self->mCurrentCheer = 0;
        } else {
            int cheerVolume = best;
            if (self->state == 2) {
                ((cBankMonitorInstance*)voiceInst)->PitchUpdate(outA);
                cheerVolume = best * outB >> 12;
            }
            voiceInst->vol = cheerVolume;
        }
    }
    self->vol = best;
    self->vec10 = mean;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_SetObjectLoudness);
#ifdef SKIP_ASM
/**
 * Sets the loudness of one crowd object of a crowd instance, when that slot is in use.
 *
 * cCrowdSys_SetObjectLoudness calls it for a world trigger's crowd.
 *
 * @param i  the crowd object slot, or a negative value for none
 * @param newValue  the loudness, 0..127
 */
void cCrowdInstance::SetObjectLoudness(int i, int newValue)
{
    if (i >= 0) {
        if (mCrowdObjectsInfo[i].pCrowdObjectPos) {
            mCrowdObjectsInfo[i].loudness = newValue;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_AddObject);
#ifdef SKIP_ASM
#define SND_5D08_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_5D08_MAX(a, b) ((a) > (b) ? (a) : (b))

/**
 * Adds a crowd object to a crowd instance and starts or joins the ambient loop of its sample; returns its slot.
 *
 * Fails (-1) with 15 objects already or no position target in the current play-option level @p objectOpts. The object takes a
 * free slot with the level's position pointer and volume (as its loudness). It joins the ambient loop playing the same
 * sample (@p key); the first object also sets the instance's viewport, vol control and averaged position. Without a
 * matching loop it takes a free one (mNumCrowdAmbience grows), places it at the object and starts the sample from the
 * instance's bank mCrowdBank at the loop's position, with the object's loudness, the vol control, external volume, the
 * viewport and the callback cCrowdSys_LoopPitchCallback, keeping the handle. cCrowdSys_AddObject calls it.
 *
 * @param objectOpts  the current play-option level (cBankManager + 0x1D8) that describes the object
 * @param key  the ambient sample (patch) of the object
 * @return the crowd object slot, or -1
 */
int cCrowdInstance::AddObject(cBankMonitor* objectOpts, int key)
{
    int idx = -1;
    int cnt = mNumCrowdObjects;
    if (cnt >= 15 || objectOpts->mPosition[objectOpts->mInst] == 0) {
        return -1;
    }
    tCrowdObjectInfo* found = 0;
    int i;
    for (i = 0; i < 15; i++) {
        if (found == 0 && ((t4Vector*)mCrowdObjectsInfo[i].pCrowdObjectPos) == 0) {
            found = &mCrowdObjectsInfo[i];
            idx = i;
        }
    }
    mNumCrowdObjects++;
    found->pCrowdObjectPos = objectOpts->mPosition[objectOpts->mInst];
    found->loudness = objectOpts->mBaseVol[objectOpts->mInst];
    i = 0;
    do {
        if (mCrowdAmbientInfo[i].sampleID == key) {
            mCrowdAmbientInfo[i].numObjects++;
            found->pInfo = &mCrowdAmbientInfo[i];
            break;
        }
        i++;
    } while (i < 3);
    if (mNumCrowdObjects == 1) {
        mViewPort = objectOpts->mViewport[objectOpts->mInst];
        mpVolControl = objectOpts->mVolControl[objectOpts->mInst];
        mCrowdPos = *((t4Vector*)found->pCrowdObjectPos);
    }
    if (found->pInfo == 0) {
        int groupIndex = 0;
        do {
            if (mCrowdAmbientInfo[groupIndex].numObjects == 0) {
                found->pInfo = &mCrowdAmbientInfo[groupIndex];
                mCrowdAmbientInfo[groupIndex].sampleID = key;
                mCrowdAmbientInfo[groupIndex].numObjects++;
                mNumCrowdAmbience++;
                break;
            }
            groupIndex++;
        } while (groupIndex < 3);
        found->pInfo->averagePos = *((t4Vector*)found->pCrowdObjectPos);
        cCrowdSys* sys = gpCrowdSys;
        cBankManager& bankMgr = *sys;
        int crowdBank = mCrowdBank;
        cBankMonitor& playOpts = bankMgr;
        bankMgr.mInst++;
        playOpts.mCurrent[bankMgr.mInst] = bankMgr.mDefault;
        bankMgr.mPosition[bankMgr.mInst] = 0;
        playOpts.mPosStatic[bankMgr.mInst] = 0;
        playOpts.mBaseVol[bankMgr.mInst] = playOpts.mCurrent[bankMgr.mInst].vol;
        playOpts.mVolControl[bankMgr.mInst] = 0;
        playOpts.mCallback[bankMgr.mInst] = 0;
        playOpts.mPtr[bankMgr.mInst] = 0;
        playOpts.mViewport[bankMgr.mInst] = 0;
        playOpts.mVanish[bankMgr.mInst] = 0;
        playOpts.mRadius[bankMgr.mInst] = 0;
        playOpts.mDelay[bankMgr.mInst].mCount = 0;
        playOpts.mDelay[bankMgr.mInst].mTime = 100;
        playOpts.mDelay[bankMgr.mInst].mFeedback = 90;
        playOpts.mDelay[bankMgr.mInst].mLevel = 50;
        playOpts.mExternalVol[bankMgr.mInst] = 0;
        playOpts.mTwoPlayerPan[bankMgr.mInst] = 0;
        playOpts.mTwoPlayerSide[bankMgr.mInst] = 0;
        playOpts.mMapToMaxVol[bankMgr.mInst] = 0x7F;
        playOpts.mCloseOnEnd[bankMgr.mInst] = 1;
        sys->mBank[sys->mInst] = crowdBank;
        sys->mPatch[sys->mInst] = key;
        {
            cCrowdSys* crowdSys = gpCrowdSys;
            crowdSys->mPosition[
                    crowdSys->mInst] = &found->pInfo->averagePos;
            cBankManager& curBankMgr = *crowdSys;
            cBankMonitor& ss = curBankMgr;
            ss.mBaseVol[curBankMgr.mInst] = found->loudness;
            ss.mCurrent[curBankMgr.mInst].vol = SND_5D08_MAX(0, SND_5D08_MIN(ss.mBaseVol[ss.mInst],
                    0x7F));
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            curBankMgr.mVolControl[curBankMgr.mInst] = mpVolControl;
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            curBankMgr.mExternalVol[curBankMgr.mInst] = 1;
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            curBankMgr.mViewport[curBankMgr.mInst] = mViewPort;
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            tSndCallback k = &cCrowdSys::LoopPitchCallback;
            cBankMonitor& callbackOpts = curBankMgr;
            callbackOpts.mCallback[curBankMgr.mInst] = k;
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            curBankMgr.mPtr[curBankMgr.mInst] = this;
        }
        {
            cBankManager& curBankMgr = *gpCrowdSys;
            curBankMgr.mCloseOnEnd[curBankMgr.mInst] = 0;
        }
        found->pInfo->handle = ((cBankSys*)gpCrowdSys)->SFX_End();
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_RemoveObject);
#ifdef SKIP_ASM
/**
 * Removes a crowd object from a crowd instance, stopping its ambient loop when no object feeds it any more.
 *
 * Does nothing for a negative or unused slot. The slot is freed and its loop's numObjects drops; at 0 the loop's voice
 * is stopped (mode 1 with @p fade), its sampleID and handle reset to -1, mCurrentCheer cleared and mNumCrowdAmbience
 * lowered. When the last object goes, the cheer time mCheerTimeLeft is capped at 0.25, the cheer voice is stopped (only
 * when
 * @p fade is 0) and forgotten, a playing anticipation (state 2) drops back to 1, and mLoudness and mViewPort are reset.
 * cCrowdInstance_RemoveAllObjects and cCrowdSys_RemoveObject call it.
 *
 * @param idx  the crowd object slot
 * @param fade  the fade time for the loop's voice
 */
void cCrowdInstance::RemoveObject(int idx, float fade)
{
    if (idx < 0) return;
    if (mCrowdObjectsInfo[idx].pCrowdObjectPos == 0) return;
    tCrowdAmbientInfo* ambientInfo = mCrowdObjectsInfo[idx].pInfo;
    mNumCrowdObjects--;
    mCrowdObjectsInfo[idx].pCrowdObjectPos = 0;
    mCrowdObjectsInfo[idx].pInfo = 0;
    if (--ambientInfo->numObjects == 0) {
        if (ambientInfo->handle >= 0) {
            gpCrowdSys->BANKMONITOR_StopHandle(ambientInfo->handle, 1, fade);
        }
        ambientInfo->handle = -1;
        ambientInfo->sampleID = -1;
        mCurrentCheer = 0;
        mNumCrowdAmbience--;
    }
    if (mNumCrowdObjects != 0) return;
    if (mCheerTimeLeft > 0.25f) mCheerTimeLeft = 0.25f;
    if (mCheerHandle >= 0) {
        if (fade == 0.0f) {
            gpCrowdSys->BANKMONITOR_StopHandle(mCheerHandle, 2, fade);
        }
        mCheerHandle = -1;
        if (mCheerState == 2) mCheerState = 1;
    }
    mLoudness = 0;
    mViewPort = -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_RemoveAllObjects);
#ifdef SKIP_ASM
/**
 * Removes every crowd object of a crowd instance (cCrowdInstance_RemoveObject on each used slot) with the given fade.
 *
 * @param fade  the fade time for the ambient loops
 */
void cCrowdInstance::RemoveAllObjects(float fade)
{
    for (int i = 0; i < 15; i++) {
        if (mCrowdObjectsInfo[i].pCrowdObjectPos != 0) {
            RemoveObject(i, fade);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_PlayTrickCheer);
#ifdef SKIP_ASM
#define S64_MIN(a, b) ((a) < (b) ? (a) : (b))
#define S64_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts::OPTS_Vol as the crowd code inlines it: the level's base volume and its mCurrent volume, clamped to
// 0..127.
static inline void crowdOptsSetVol64A0(cBankMonitor* o, int i, int v)
{
    o->mBaseVol[i] = v;
}
static inline void crowdOptsUpdate64A0(cBankMonitor* o, int i)
{
    o->mCurrent[i].vol = S64_MAX(S64_MIN(o->mBaseVol[o->mInst], 0x7F), 0);
}

/**
 * Plays a TRICK cheer of a crowd instance at an intensity: a random sample of that intensity's TRICK list.
 *
 * Stops the current cheer (cCrowdInstance_StopCheer). With crowd objects present it records the intensity in
 * mAmbientCheerIntensity, sets the cheer time mCheerTimeLeft to mAttack + mDecay and, when the list has a sample, plays
 * it from bank mCrowdBank (cMidiSys_OpenMidiOpts / cMidiSys_PlayMidi) at the instance's averaged position, loudness mLoudness, vol
 * control mpVolControl, external volume and viewport mViewPort; the handle goes to mCheerHandle and mCurrentCheer
 * becomes intensity + 1. cCrowdSys_PlayTrickCheer calls it.
 *
 * @param idx  the crowd intensity (0..2)
 */
void cCrowdInstance::PlayTrickCheer(int idx)
{
    StopCheer();
    if (mNumCrowdObjects == 0) return;
    tCrowdData* crowdData = &((&gpCrowdSys->mCrowdData[0]))[idx];
    mAmbientCheerIntensity = idx;
    mCheerTimeLeft = crowdData->mAttack + crowdData->mDecay;
    int cheerSample = tCrowdEventData_GetRandomSample((sSndRandList*)crowdData);
    if (cheerSample == 0) return;
    gpCrowdSys->OpenMidiOpts(mCrowdBank, cheerSample);
    cBankManager& posMgr = *gpCrowdSys;
    posMgr.mPosition[posMgr.mInst] = &mCrowdPos;
    cBankManager& volMgr = *gpCrowdSys;
    crowdOptsSetVol64A0(&volMgr, volMgr.mInst, mLoudness);
    crowdOptsUpdate64A0(&volMgr, volMgr.mInst);
    cBankManager& ctlMgr = *gpCrowdSys;
    ctlMgr.mVolControl[ctlMgr.mInst] = mpVolControl;
    cBankManager& extMgr = *gpCrowdSys;
    extMgr.mExternalVol[extMgr.mInst] = 1;
    cBankManager& viewMgr = *gpCrowdSys;
    viewMgr.mViewport[viewMgr.mInst] = mViewPort;
    mCheerHandle = gpCrowdSys->PlayMidi();
    mCurrentCheer = idx + 1;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_PlayFallCheer);
#ifdef SKIP_ASM
#define S66_MIN(a, b) ((a) < (b) ? (a) : (b))
#define S66_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts::OPTS_Vol as the crowd code inlines it: the level's base volume and its mCurrent volume, clamped to
// 0..127.
static inline void crowdOptsSetVol6648(cBankMonitor* o, int i, int v)
{
    o->mBaseVol[i] = v;
}
static inline void crowdOptsUpdate6648(cBankMonitor* o, int i)
{
    o->mCurrent[i].vol = S66_MAX(S66_MIN(o->mBaseVol[o->mInst], 0x7F), 0);
}

/**
 * Plays a FALL cheer of a crowd instance at an intensity: a random sample of that intensity's FALL list.
 *
 * As cCrowdInstance_PlayTrickCheer with the FALL list (tCrowdData + 0x18); mCurrentCheer becomes ~intensity (negative). cCrowdSys_PlayFallCheer
 * calls it.
 *
 * @param idx  the crowd intensity (0..2)
 */
void cCrowdInstance::PlayFallCheer(int idx)
{
    StopCheer();
    if (mNumCrowdObjects == 0) return;
    tCrowdData* crowdData = &((&gpCrowdSys->mCrowdData[0]))[idx];
    mAmbientCheerIntensity = idx;
    mCheerTimeLeft = crowdData->mAttack + crowdData->mDecay;
    int cheerSample = tCrowdEventData_GetRandomSample((sSndRandList*)&crowdData->mFall);
    if (cheerSample == 0) return;
    gpCrowdSys->OpenMidiOpts(mCrowdBank, cheerSample);
    cBankManager& posMgr = *gpCrowdSys;
    posMgr.mPosition[posMgr.mInst] = &mCrowdPos;
    cBankManager& volMgr = *gpCrowdSys;
    crowdOptsSetVol6648(&volMgr, volMgr.mInst, mLoudness);
    crowdOptsUpdate6648(&volMgr, volMgr.mInst);
    cBankManager& ctlMgr = *gpCrowdSys;
    ctlMgr.mVolControl[ctlMgr.mInst] = mpVolControl;
    cBankManager& extMgr = *gpCrowdSys;
    extMgr.mExternalVol[extMgr.mInst] = 1;
    cBankManager& viewMgr = *gpCrowdSys;
    viewMgr.mViewport[viewMgr.mInst] = mViewPort;
    mCheerHandle = gpCrowdSys->PlayMidi();
    mCurrentCheer = ~idx;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_RequestAnticipation);
#ifdef SKIP_ASM
/**
 * Asks a crowd instance for an anticipation cheer: the cheer state mCheerState goes from 0 to 1 (cCrowdInstance_Update starts
 * it).
 */
void cCrowdInstance::RequestAnticipation()
{
    if (mCheerState == 0) {
        mCheerState = 1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_CancelAnticipation);
#ifdef SKIP_ASM
/**
 * Cancels a crowd instance's anticipation: stops the cheer when one is playing (state 2) and sets the state to 0.
 */
void cCrowdInstance::CancelAnticipation()
{
    if (mCheerState == 2) {
        StopCheer();
    }
    mCheerState = 0;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_StopCheer);
#ifdef SKIP_ASM
/**
 * Stops a crowd instance's cheer: caps the cheer time mCheerTimeLeft at 0.25, clears the state and stops the voice
 * mCheerHandle.
 *
 * The voice is stopped with cBankMonitor_BANKMONITOR_StopHandle (mode 2, fade 0) and mCheerHandle reset to -1.
 */
void cCrowdInstance::StopCheer()
{
    float lim = 0.25f;
    if (lim < mCheerTimeLeft) {
        mCheerTimeLeft = lim;
    }
    mCheerState = 0;
    if (mCheerHandle >= 0) {
        gpCrowdSys->BANKMONITOR_StopHandle(mCheerHandle, 2, 0.0f);
        mCheerHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdInstance_UpdateLoopPitch);
#ifdef SKIP_ASM
/**
 * Bends the pitch of a crowd ambient loop over a cheer's attack and decay, or resets the monitor once the voice is
 * gone.
 *
 * A voice handle (+4) below 0 resets the instance (cBankMonitorInstance_Reset). Otherwise, while the cheer time
 * mCheerTimeLeft is above 0 it is lowered by @p dt and the pitch bend (SNDpitchbend, in a sound-driver critical
 * section) is set from the intensity's tCrowdData: rising to 0x40 + mMaxBend during mAttack, then falling back to 0x40
 * over mDecay. cCrowdSys_LoopPitchCallback (the loops' callback) calls it.
 *
 * @param obj  the voice's monitor instance (cBankMonitorInstance)
 * @param dt  the elapsed time
 */
void cCrowdInstance::UpdateLoopPitch(cBankMonitorInstance* obj, float dt)
{
    if (obj->mHandle < 0) {
        obj->Reset();
        return;
    }
    float timeLeft = mCheerTimeLeft;
    if (!(timeLeft <= 0.0f)) {
        int idx = mAmbientCheerIntensity;
        cCrowdSys* base = gpCrowdSys;
        float rem = timeLeft - dt;
        mCheerTimeLeft = rem;
        tCrowdData* crowdData = &base->mCrowdData[idx];
        float decayTime = crowdData->mDecay;
        int vol = 0x40;
        if (decayTime < rem) {
            float bendOffset = crowdData->mMaxBend * (crowdData->mAttack - (rem - decayTime)) / crowdData->mAttack;
            vol = (int)bendOffset + 0x40;
        } else if (rem > 0.0f) {
            float bendOffset = crowdData->mMaxBend * rem / decayTime;
            vol = (int)bendOffset + 0x40;
        }
        SNDSYS_entercritical();
        SNDpitchbend(obj->mHandle, vol);
        SNDSYS_leavecritical();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_cCrowdSys);
#ifdef SKIP_ASM
/**
 * Constructs the crowd sound system.
 *
 * Builds the cMidiSys base (and, in a complete cCrowdSys, the virtual bases cSoundSys at +0x118 and cBankManager at
 * +0x120: g++ 2.95 does that and the vtable fix-up itself), starts with no crowd instances, constructs the three
 * tCrowdData sample lists (mCrowdData) and stores itself in gpCrowdSys.
 *
 * @param count       maximum number of banks (On Tour MaxBanks of the base constructors)
 * @param maxStreams  not used
 * @param audioMode   the audio mode (On Tour eSOUNDDEF_MODE), passed to the base constructors
 */
cCrowdSys::cCrowdSys(int count, int maxStreams, int audioMode)
    : cSoundSys(audioMode), cBankManager(count, audioMode), cMidiSys(count, audioMode), mNumInstances(0),
      mpCrowdInstances(0)
{
    gpCrowdSys = this;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", _$_9cCrowdSys);
#ifdef SKIP_ASM
/**
 * Destroys the crowd sound system: releases the crowd instances and sample banks (Shutdown) and clears gpCrowdSys.
 *
 * g++ 2.95 then destroys the three tCrowdData sample lists in reverse order (tCrowdEventData::~tCrowdEventData), runs
 * the cMidiSys base destructor and, for a complete object, destroys the virtual bases (cBankManager, cSoundSys).
 */
cCrowdSys::~cCrowdSys()
{
    Shutdown();
    gpCrowdSys = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_Update);
#ifdef SKIP_ASM
/**
 * Updates every crowd instance (cCrowdInstance_Update); the audio update cController_Update calls it each frame.
 */
void cCrowdSys::Update()
{
    for (int i = 0; i < mNumInstances; i++) {
        cCrowdInstance_Update((sCrowd4E88*)(&mpCrowdInstances[i]));
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_Init);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label

/**
 * Sets up the crowd system: @p n crowd instances, all sample lists cleared, then crowd.inf's GLOBAL and level sections.
 *
 * Allocates the instances (operator new[], "CrowdInstances") into mpCrowdInstances, clears every intensity's mAttack,
 * mDecay, mMaxBend and sample lists, gives each instance the cheer bank @p cheerBank (mCrowdBank), and reads the file
 * @p name with a FileParser: section "GLOBAL" and then section @p key go through cCrowdSys_ReadSection. cSSXAudio_InGameLoad
 * calls it with 2 instances in the multiplayer game path, else 1, and bank 5.
 *
 * @param name  the crowd.inf path
 * @param key  the section of the level
 * @param n  the number of crowd instances (viewports)
 * @param cheerBank  the bank the cheers play from
 */
void cCrowdSys::Init(const char* name, const char* key, int n, int cheerBank)
{
    mNumInstances = n;
    cCrowdInstance*& instances = mpCrowdInstances;
    instances = new ("CrowdInstances", 0, 0) cCrowdInstance[n];
    for (int i = 0; i < 3; i++) {
        mCrowdData[i].mAttack = 0.0f;
        mCrowdData[i].mDecay = 0.0f;
        mCrowdData[i].mMaxBend = 0.0f;
        mCrowdData[i].mAnticipate.FreeSamples();
        mCrowdData[i].mFall.FreeSamples();
        mCrowdData[i].mTrick.FreeSamples();
    }
    for (int i = 0; i < n; i++) {
        mpCrowdInstances[i].mCrowdBank = cheerBank;
    }
    FileParser infParser(name, 0x100);
    infParser.mPtr = infParser.mBasePtr;
    if (infParser.FindSection("GLOBAL")) ReadSection(&infParser);
    infParser.mPtr = infParser.mBasePtr;
    if (infParser.FindSection(key)) ReadSection(&infParser);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_Shutdown);
#ifdef SKIP_ASM
extern "C" void cCrowdSys_RemoveAllObjects(cCrowdSys* self);

/**
 * Shuts the crowd system down: removes all crowd objects, destroys the crowd instances and frees the sample lists.
 *
 * Calls cCrowdSys_RemoveAllObjects, deletes the instance array (delete[]: each cCrowdInstance::~cCrowdInstance from
 * the last one down, then cMemMan_free) and clears mpCrowdInstances and mNumInstances, then clears every intensity's
 * mAttack, mDecay, mMaxBend and its ANTICIPATE, FALL and TRICK lists (tCrowdEventData_FreeSamples). cSSXAudio_InGamePurge and
 * _$_9cCrowdSys call it.
 */
void cCrowdSys::Shutdown()
{
    RemoveAllObjects();
    if (mpCrowdInstances != 0) {
        delete[] mpCrowdInstances;
        mpCrowdInstances = 0;
        mNumInstances = 0;
    }
    for (int i = 0; i < 3; i++) {
        mCrowdData[i].mAttack = 0.0f;
        mCrowdData[i].mDecay = 0.0f;
        mCrowdData[i].mMaxBend = 0.0f;
        mCrowdData[i].mAnticipate.FreeSamples();
        mCrowdData[i].mFall.FreeSamples();
        mCrowdData[i].mTrick.FreeSamples();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_ReadSection);
#ifdef SKIP_ASM
extern "C" int strcasecmp(const char* a, const char* b);
extern "C" int FileParser_IsEOF(FileParser* self);
extern "C" bool FileParser_AssignString(FileParser* self, const char* name, char* out);
extern "C" bool FileParser_AssignFloat(FileParser* self, const char* name, float* out);

/**
 * Reads the crowd entries of one crowd.inf section until the end of the file.
 *
 * For each name, intensities 1..3 are tried: TRICK<n>, FALL<n> and ANTICIPATE<n> load a sample file into that list
 * (tCrowdEventData_LoadSample); ATTACK<n>, DECAY<n> and MAXBEND<n> set mAttack, mDecay and mMaxBend (FileParser_AssignFloat). Names
 * compare case-insensitively; others are skipped.
 *
 * @param parser  the FileParser positioned in the section
 */
void cCrowdSys::ReadSection(void* parser)
{
    cCrowdSys* crowdSys = this;
    char val[0x200];
    char key[0x200];
    while (!((FileParser*)parser)->IsEOF()) {
        const char* name = ((FileParser*)parser)->GetName();
        for (int i = 0; i < 3; i++) {
            sprintf(key, "TRICK%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mTrick.LoadSample(val, 0);
                break;
            }
            sprintf(key, "FALL%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mFall.LoadSample(val, 0);
                break;
            }
            sprintf(key, "ANTICIPATE%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignString(name, val);
                crowdSys->mCrowdData[i].mAnticipate.LoadSample(val, 0);
                break;
            }
            sprintf(key, "ATTACK%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mAttack);
                break;
            }
            sprintf(key, "DECAY%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mDecay);
                break;
            }
            sprintf(key, "MAXBEND%d", i + 1);
            if (strcasecmp(name, key) == 0) {
                ((FileParser*)parser)->AssignFloat(name, &crowdSys->mCrowdData[i].mMaxBend);
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_UnpackHandle);
#ifdef SKIP_ASM
/**
 * Splits a crowd object handle into its crowd instance (low 8 bits) and object slot (the rest).
 *
 * @param packedId  the handle from cCrowdSys_AddObject
 * @param outInstance  receives the crowd instance (viewport)
 * @param outSlot  receives the object slot
 */
void cCrowdSys::UnpackHandle(int packedId, int* outInstance, int* outSlot)
{
    *outInstance = packedId & 0xff;
    *outSlot = packedId >> 8;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_RemoveObject);
#ifdef SKIP_ASM
/**
 * Removes a crowd object by its handle (cCrowdInstance_RemoveObject), fading its ambient loop over @p fade.
 *
 * cWorldTriggerInstance_Stop calls it with 0.25 for a trigger with the crowd flag.
 *
 * @param id  the crowd object handle (cCrowdSys_AddObject), or negative for none
 * @param fade  the fade time
 */
void cCrowdSys::RemoveObject(int id, float fade)
{
    if (id >= 0 && mpCrowdInstances != 0) {
        int instance;
        int slot;
        UnpackHandle(id, &instance, &slot);
        mpCrowdInstances[instance].RemoveObject(slot, fade);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_SetObjectLoudness);
#ifdef SKIP_ASM
/**
 * Sets the loudness of a crowd object by its handle (cCrowdInstance_SetObjectLoudness).
 *
 * The world trigger update cWorldTriggerInstance_Update passes the trigger's level * 127.
 *
 * @param id  the crowd object handle (cCrowdSys_AddObject), or negative for none
 * @param value  the loudness, 0..127
 */
void cCrowdSys::SetObjectLoudness(int id, int value)
{
    if (id >= 0 && mpCrowdInstances != 0) {
        int instance;
        int slot;
        UnpackHandle(id, &instance, &slot);
        mpCrowdInstances[instance].SetObjectLoudness(slot, value);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_PlayTrickCheer);
#ifdef SKIP_ASM
/**
 * Plays a TRICK cheer at an intensity on the crowd instance of a viewport (cCrowdInstance_PlayTrickCheer), when instances exist.
 *
 * cSSXAudio_Land uses intensities 0..2 by the landed trick, and cSSXAudio_CheerOnStreamDoneCallback and cSSXAudio_OnFinishEvent use 0.
 *
 * @param slot  the crowd intensity (0..2)
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::PlayTrickCheer(int slot, int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].PlayTrickCheer(slot);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_PlayFallCheer);
#ifdef SKIP_ASM
/**
 * Plays a FALL cheer at an intensity on the crowd instance of a viewport (cCrowdInstance_PlayFallCheer), when instances exist.
 *
 * cSSXAudio_Wipeout (a wipeout) uses intensities 0..2.
 *
 * @param slot  the crowd intensity (0..2)
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::PlayFallCheer(int slot, int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].PlayFallCheer(slot);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_RequestAnticipation);
#ifdef SKIP_ASM
/**
 * Asks the crowd instance of a viewport for an anticipation cheer (cCrowdInstance_RequestAnticipation), when instances exist.
 *
 * cSSXAudio_LiftWithAirTime calls it as the rider leaves the ground.
 *
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::RequestAnticipation(int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].RequestAnticipation();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_CancelAnticipation);
#ifdef SKIP_ASM
/**
 * Cancels the anticipation cheer of a viewport's crowd instance (cCrowdInstance_CancelAnticipation), when instances exist.
 *
 * cSSXAudio_Land (nothing gained) and cSSXAudio_Wipeout call it.
 *
 * @param i  the crowd instance (viewport)
 */
void cCrowdSys::CancelAnticipation(int i)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance != 0) {
        crowdInstance[i].CancelAnticipation();
    }
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_OpenObjectOpts);
#ifdef SKIP_ASM
/**
 * Opens a play-option level for a crowd object: pushes a level of the bank manager's options with the defaults.
 *
 * Copies the default channel, clears the position, volume, callback and other options, sets the delay to {100, 0, 90,
 * 50}, mMapToMaxVol to 0x7F and mCloseOnEnd to 1 (the push of cBankSys's SFX_Begin, without a bank and patch). The
 * world trigger update cWorldTriggerInstance_Update fills it and adds the object with cCrowdSys_AddObject, which pops it.
 *
 */
void cCrowdSys::OpenObjectOpts()
{
    cBankManager* bankMgr = this;
    cBankMonitor& playOpts = *bankMgr;
    bankMgr->mInst++;
    playOpts.mCurrent[bankMgr->mInst] = playOpts.mDefault;
    bankMgr->mPosition[bankMgr->mInst] = 0;
    playOpts.mPosStatic[bankMgr->mInst] = 0;
    playOpts.mBaseVol[bankMgr->mInst] = playOpts.mCurrent[bankMgr->mInst].vol;
    playOpts.mVolControl[bankMgr->mInst] = 0;
    playOpts.mCallback[bankMgr->mInst] = 0;
    playOpts.mPtr[bankMgr->mInst] = 0;
    playOpts.mViewport[bankMgr->mInst] = 0;
    playOpts.mVanish[bankMgr->mInst] = 0;
    playOpts.mRadius[bankMgr->mInst] = 0;
    playOpts.mDelay[bankMgr->mInst].mCount = 0;
    playOpts.mDelay[bankMgr->mInst].mTime = 100;
    playOpts.mDelay[bankMgr->mInst].mFeedback = 90;
    playOpts.mDelay[bankMgr->mInst].mLevel = 50;
    playOpts.mExternalVol[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerPan[bankMgr->mInst] = 0;
    playOpts.mTwoPlayerSide[bankMgr->mInst] = 0;
    playOpts.mMapToMaxVol[bankMgr->mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankMgr->mInst] = 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/crowdsys", cCrowdSys_AddObject);
#ifdef SKIP_ASM
/**
 * Adds a crowd object from the current play-option level to the crowd instance of that level's viewport.
 *
 * Calls cCrowdInstance_AddObject on instance mViewport[cur] with the options and @p ambientPatch, then pops the level. Returns the handle
 * (slot << 8 | viewport) or -1 (no instances, or no free slot). The world trigger update cWorldTriggerInstance_Update keeps it.
 *
 * @param ambientPatch  the ambient sample (patch) of the object
 * @return the crowd object handle, or -1
 */
int cCrowdSys::AddObject(int ambientPatch)
{
    cCrowdInstance* crowdInstance = mpCrowdInstances;
    if (crowdInstance == 0) {
        return -1;
    }
    cBankMonitor& bankMonitor = *static_cast<cBankManager*>(this);
    int packedId = crowdInstance[bankMonitor.mViewport[bankMonitor.mInst]].AddObject(&bankMonitor, ambientPatch);
    if (packedId >= 0) {
        cBankMonitor& monitor = *static_cast<cBankManager*>(this);
        packedId = (packedId << 8) | monitor.mViewport[monitor.mInst];
    }
    mInst--;
    return packedId;
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_RemoveAllObjects);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Removes every crowd object of every crowd instance and destroys the bank monitor instances of the crowd callback.
 *
 * Calls cCrowdInstance_RemoveAllObjects(instance, 0) for each instance, then the bank monitor's vtable slot 3 with the
 * callback cCrowdSys_LoopPitchCallback. cSSXAudio_BANKMONITOR_DestroyAll and cCrowdSys_Shutdown call it.
 */
void cCrowdSys::RemoveAllObjects()
{
    for (int i = 0; i < mNumInstances; i++) {
        mpCrowdInstances[i].RemoveAllObjects(0.0f);
    }
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAll1(&cCrowdSys::LoopPitchCallback);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_LoopPitchCallback);
#ifdef SKIP_ASM
/**
 * Monitor callback of the crowd voices: forwards to cCrowdInstance_UpdateLoopPitch for the crowd instance stored in the voice's mPtr.
 *
 * cCrowdInstance_Update and cCrowdInstance_AddObject install it on the loop voices.
 *
 * @param obj  the voice's monitor instance
 * @param dt  the elapsed time
 */
void cCrowdSys::LoopPitchCallback(cBankMonitorInstance* obj, float dt)
{
    ((cCrowdInstance*)((char*)obj->mPtr))->UpdateLoopPitch(obj, dt);
}
#endif

//100%
INCLUDE_ASM("sound/crowdsys", cCrowdSys_GetCurrentCheer);
#ifdef SKIP_ASM
/**
 * Returns the cheer value unk_18C of a crowd instance, or 0 for an index past mNumInstances.
 *
 * The value is intensity + 1 for a TRICK cheer, ~intensity for a FALL cheer, the anticipation intensity 1 or 2, or 0.
 * cCrowdMan2d_spawnMarkers (main/crowdman2d.cpp) reads it for instance 0.
 *
 * @param i  the crowd instance (viewport)
 * @return the cheer value
 */
int cCrowdSys::GetCurrentCheer(int i)
{
    if (i < mNumInstances) {
        return mpCrowdInstances[i].mCurrentCheer;
    }
    return 0;
}
#endif
