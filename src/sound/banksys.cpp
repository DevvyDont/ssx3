#include "common.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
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
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("sound/banksys", cBankSys_cBankSys);
#ifdef SKIP_ASM
class cBankMonitorInstance;
// The monitor callback type (tMonitorCallback) under the name cSSXAudio_BigChallengeBegin's block spells it.
typedef tMonitorCallback sSndCallback;
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#include "ai/ridermetrix.h"

/**
 * Constructs the cBankSys part of the audio system and allocates its bank and patch tables.
 *
 * In a complete cBankSys it also builds the shared virtual bases (cSoundSys, cBankManager); g++ 2.95 does that, and
 * the vtable fix-up of a not-in-charge construction, itself. Records the instance in gBankSys and allocates the
 * 4-entry "mBank" and "mPath" tables (one entry per play-option level).
 *
 * @param count      maximum number of banks (On Tour MaxBanks), passed to cBankManager
 * @param audioMode  the audio mode (On Tour eSOUNDDEF_MODE), passed to the base constructors
 */
cBankSys::cBankSys(int count, int audioMode) : cSoundSys(audioMode), cBankManager(count, audioMode)
{
    gBankSys = this;
    mBank = new ("mBank", 0, 0) int[4];
    mPatch = new ("mPath", 0, 0) int[4];
}
#endif

//100%
INCLUDE_ASM("sound/banksys", _$_8cBankSys);
#ifdef SKIP_ASM
/**
 * Destroys the bank SFX system: frees mBank and mPatch and clears gBankSys.
 *
 * g++ 2.95 restores the class's vtables first (the stack-copy fix-up when a derived class destroys it) and, for a
 * complete object, destroys the virtual bases cBankManager and cSoundSys afterwards.
 */
cBankSys::~cBankSys()
{
    if (mBank) cMemMan_free(mBank);
    if (mPatch) cMemMan_free(mPatch);
    gBankSys = 0;
}
#endif

//100%
INCLUDE_ASM("sound/banksys", cBankSys_Play2DCallback);
#ifdef SKIP_ASM
extern "C" int cBankSys_SFX_End(cBankSys* self);



#define SND_0018_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_0018_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline void snd0018AddVoice(void* vself, int a, int b)
{
    cBankSys* self = (cBankSys*)vself;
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
    s.mCloseOnEnd[m.mInst] = 1;
    self->mBank[self->mInst] = a;
    self->mPatch[self->mInst] = b;
}

/**
 * Monitor callback that plays a delayed 2D sound effect (On Tour Play2DCallback(cMonitorInstance* Inst)).
 *
 * Works on gBankSys rather than @p self: SFX_Begin with the instance's bank and patch (mData1 / mData2), sets the
 * volume control pointer (mVolControl) from mPtr and the base volume from mData3 (the voice volume clamped to
 * 0..127), then SFX_End plays it.
 *
 * @param req  the cMonitorInstance that fired (On Tour Inst)
 * @return 1
 */
int cBankSys::Play2DCallback(cMonitorInstance* req)
{
    snd0018AddVoice(gBankSys, req->mData1, req->mData2);
    cBankManager& bankMgr = *gBankSys;
    bankMgr.mVolControl[bankMgr.mInst] = (float*)req->mPtr;
    cBankManager& bankMgrVol = *gBankSys;
    cBankMonitor& playOpts = bankMgrVol;
    playOpts.mBaseVol[bankMgrVol.mInst] = req->mData3;
    playOpts.mCurrent[bankMgrVol.mInst].vol =
        SND_0018_MAX(0, SND_0018_MIN(playOpts.mBaseVol[playOpts.mInst], 0x7F));
    gBankSys->SFX_End();
    return 1;
}
#endif
//100%
INCLUDE_ASM("sound/banksys", cBankSys_Play2DCallbackWithPitchMult);
#ifdef SKIP_ASM
#define SND_0358_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_0358_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline void snd0358AddVoice(void* vself, int a, int b)
{
    cBankSys* self = (cBankSys*)vself;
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
    s.mCloseOnEnd[m.mInst] = 1;
    self->mBank[self->mInst] = a;
    self->mPatch[self->mInst] = b;
}

/**
 * Monitor callback that plays a delayed 2D sound effect with a pitch multiplier (On Tour
 * Play2DCallbackWithPitchMult(cMonitorInstance* Inst)).
 *
 * Same as cBankSys_Play2DCallback (bank / patch from mData1 / mData2, volume control from mPtr, base volume from
 * mData3), and also stores mData4 in the current play options' pitch field (+0xC) before SFX_End. Works on gBankSys
 * rather than @p self.
 *
 * @param req  the cMonitorInstance that fired (On Tour Inst)
 * @return 1
 */
int cBankSys::Play2DCallbackWithPitchMult(cMonitorInstance* req)
{
    snd0358AddVoice(gBankSys, req->mData1, req->mData2);
    cBankManager& bankMgr = *gBankSys;
    bankMgr.mVolControl[bankMgr.mInst] = (float*)req->mPtr;
    cBankManager& bankMgrVol = *gBankSys;
    cBankMonitor& playOpts = bankMgrVol;
    playOpts.mBaseVol[bankMgrVol.mInst] = req->mData3;
    playOpts.mCurrent[bankMgrVol.mInst].vol =
        SND_0358_MAX(0, SND_0358_MIN(playOpts.mBaseVol[playOpts.mInst], 0x7F));
    cBankManager& bankMgrPitch = *gBankSys;
    bankMgrPitch.mCurrent[bankMgrPitch.mInst].pitchmult = req->mData4;
    gBankSys->SFX_End();
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/banksys", cBankSys_SFX_End);
#ifdef SKIP_ASM
extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
extern "C" int SNDBANK_play(int bank, int id, void* ch);


#define SND_06B8_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_06B8_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_06B8_FMAX(a, b) ((a) >= (b) ? (a) : (b))

// On Tour: cBankInstance::GetStatus() / Handle(), cBankManager::BANK_Used(int) / BANK_Handle(int).
static inline int snd06B8Status(cBankInstance* e)
{
    return e->mBankStatus;
}
static inline int snd06B8InstHandle(cBankInstance* e)
{
    return e->mBankHandle;
}
static inline bool snd06B8Used(cBankManager* m, int id)
{
    return snd06B8Status(&m->mBank[id]) == 1;
}
static inline int snd06B8Handle(cBankManager* m, int id)
{
    if (snd06B8Used(m, id)) return snd06B8InstHandle(&m->mBank[id]);
    return -1;
}

// On Tour: cSndPlayOpts::OPTS_GetCloseOnEnd().
static inline int snd06B8CloseOnEnd(cBankMonitor* o)
{
    return o->mCloseOnEnd[o->mInst];
}

/**
 * Plays the sound effect set up since SFX_Begin and pops its play-option level (On Tour SFX_End).
 *
 * Uses the play options of the current level (mInst) in the cBankManager's cBankMonitor (mpVBankManager + 0x1D8). A
 * positioned sound (mPosition set) starts at volume 0; otherwise a volume control (mVolControl) scales mBaseVol,
 * clamped to 0..127. Plays bank mBank[mInst] / patch mPatch[mInst] (SNDBANK_play, between SNDSYS_entercritical and
 * SNDSYS_leavecritical). Unless the play failed with CloseOnEnd set, creates a bank monitor for the voice
 * (BANKMONITOR_Create, then cBankMonitorInstance_SetBank) and queues the echoes from cDelayOpts: each repeat mTime later and
 * mFeedback percent quieter (starting from mLevel percent of the base volume), until mCount runs out or the volume
 * reaches 0 (cMonitor_MONITOR_Create, MONITOR_Create). Finally decrements mInst.
 *
 * @return the voice handle, negative when the play failed
 */
int cBankSys::SFX_End()
{
    cBankSys* self = this;
    cBankManager& bankMgr = *self;
    cBankMonitor& playOpts = bankMgr;
    int BaseVol = playOpts.mBaseVol[playOpts.mInst];
    if (bankMgr.mPosition[bankMgr.mInst] != 0) {
        playOpts.mBaseVol[bankMgr.mInst] = 0;
        playOpts.mCurrent[bankMgr.mInst].vol = SND_06B8_MAX(0,
                SND_06B8_MIN(playOpts.mBaseVol[playOpts.mInst], 0x7F));
    } else if (playOpts.mVolControl[playOpts.mInst] != 0) {
        float gain = *(float*)playOpts.mVolControl[playOpts.mInst];
        playOpts.mBaseVol[bankMgr.mInst] =
                (int)SND_06B8_FMAX(SND_06B8_MIN((float)playOpts.mBaseVol[playOpts.mInst] * gain, 127.0f), 0.0f);
        playOpts.mCurrent[playOpts.mInst].vol = SND_06B8_MAX(0, SND_06B8_MIN(playOpts.mBaseVol[playOpts.mInst],
                0x7F));
    }
    int Inst = mInst;
    SNDSYS_entercritical();
    int Handle = SNDBANK_play(snd06B8Handle((static_cast<cBankManager*>(this)), self->mBank[Inst]),
            self->mPatch[Inst],
            &mCurrent[
                    mInst]);
    SNDSYS_leavecritical();
    if (Handle >= 0 || !snd06B8CloseOnEnd(static_cast<cBankMonitor*>(this))) {
        cBankMonitorInstance* Mon = BANKMONITOR_Create(Handle, BaseVol, MONITOR_BANK);
        if (Mon != 0) {
            Mon->SetBank(snd06B8Handle((static_cast<cBankManager*>(this)), self->mBank[Inst]), self->mPatch[Inst]);
        }
        cDelayOpts* Delay = &mDelay[
                mInst];
        if (Delay->mCount > 0) {
            int DelayTime = 0;
            int Vol = BaseVol * Delay->mLevel / 100;
            while (Delay->mCount > 0) {
                Delay->mCount--;
                DelayTime += Delay->mTime;
                Vol = Vol * Delay->mFeedback / 100;
                if (Vol > 0x7F) Vol = 0x7F;
                if (Vol < 0) Vol = 0;
                if (Vol == 0) break;
                cBankMonitor& opts = *self;
                opts.MONITOR_Create(DelayTime, &cBankSys::Play2DCallback, opts.mVolControl[opts.mInst],
                        self->mBank[Inst], self->mPatch[Inst], Vol, 0);
            }
        }
    }
    mInst--;
    return Handle;
}
#endif
