#include "vtable.h"
#include "pc_hook.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "main/gamemode.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/soundsys.h"
#include "sound/streamsys.h"
#include "world/instancerecord.h"
#include "main/game.h"
#include "sound/icepick/worldtriggermanager.h"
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
#include "ai/airpredictor.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "main/ssxappdtor.h"
#include "seg/libgcc.h"
#include "sound/audiointerface.h"
#include "sound/ssxsfx.h"

#ifdef SKIP_ASM
class cBankMonitorInstance;
// The monitor callback type (tMonitorCallback) under the name cSSXAudio_BigChallengeBegin's block spells it.
typedef tMonitorCallback sSndCallback;

#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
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

extern "C" void SNDSYS_entercritical();
extern "C" void SNDSYS_leavecritical();
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", AudioTable_evaluate);
#ifdef SKIP_ASM
/**
 * Evaluates a 5-point piecewise-linear curve at a value, clamping to the end values outside its keys.
 *
 * The curve holds 5 ascending keys at +0x0 and their values at +0x14. Between two keys it interpolates linearly; below
 * the first key it returns the first value and from the last key on the last value. It returns 0 only when no case
 * applies (a NaN input or unsorted keys). The audio code keeps its volume and pitch curves in
 * cSSXAudio::chatterVolumeCurve..cSSXAudio::wipeoutVolumeCurve
 * and gAudioTables (AudioTable_evaluateByIndex).
 *
 * @param x  the input value
 * @return the curve's value at @p x
 */
float AudioTable::evaluate(float x)
{
    for (int i = 1; i < 5; i++) {
        if (this->x[i - 1] <= x && x < this->x[i]) {
            float scaledRise = (x - this->x[i - 1]) * (y[i] - y[i - 1]);
            return y[i - 1] + scaledRise / (this->x[i] - this->x[i - 1]);
        }
    }
    if (x < this->x[0])
        return y[0];
    if (this->x[4] <= x)
        return y[4];
    return 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", AudioTable_evaluateByIndex);
#ifdef SKIP_ASM
/**
 * Evaluates audio curve gAudioTables[i] at a value (AudioTable_evaluate).
 *
 * cSSXAudio_GetGruntVol uses curve 3.
 *
 * @param i  the gAudioTables index
 * @param inputValue  the input value
 * @return the curve's value
 */
float AudioTable::evaluateByIndex(int i, float inputValue)
{
    return gAudioTables[i].evaluate(inputValue);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetGruntVol);
#ifdef SKIP_ASM
/**
 * Returns a rider's grunt volume (0..127) from the length of its velocity, through audio curve 3.
 *
 * Gets the rider's velocity (getVelocity), takes its 4-component length (VU0) and maps
 * it through AudioTable_evaluateByIndex(3, ...), clamped to 0..127. cSSXAudio_PlayGrunt uses it as the grunt's volume.
 *
 * @param src  the rider
 * @return the volume, 0..127
 */
int cSSXAudio::GetGruntVol(cRider* src)
{
    t4Vector* velocity = (t4Vector*)src->getVelocity();
    int level = (int)AudioTable::evaluateByIndex(3, Vec4LengthGpr(*velocity));
    if (level > 127) {
        level = 127;
    }
    if (level < 0) {
        level = 0;
    }
    return level;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SFX_Play2D);
#ifdef SKIP_ASM
/**
 * Plays a 2D (non-positional) sound effect from a bank at the sound-effects volume.
 *
 * Pushes a play-option level on the bank manager (mpVBankManager) with default options (the inlined
 * cBankSys::SFX_Begin(Bank, Patch)) and records @p bank in mBank and @p patch in mPatch for that level; sets the
 * level's volume-control pointer to cSSXAudio_GetCurrAppliedVolumePtr(this, 5, 0) (On Tour GetCurrAppliedVolumePtr(5, 0)); then plays it
 * with cBankSys_SFX_End. Virtual slot 1 of cSSXAudio_vtbl, overriding cBankSys's cBankSys_SFX_Play2D.
 *
 * @param bank   the sound bank (On Tour Bank)
 * @param patch  the patch in the bank (On Tour Patch)
 * @return cBankSys_SFX_End's result (the voice handle)
 */
int cSSXAudio::SFX_Play2D(int bank, int patch)
{
    cSSXAudio* self = this;
    snd0018AddVoice(self, bank, patch);
    cStreamSys& streamSys = *self;
    float* volumePtr = (float*)self->GetCurrAppliedVolumePtr(5, 0);
    streamSys.mVolControl[streamSys.mInst] = volumePtr;
    return ((cBankSys*)self)->SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SetCurTrickPower);
#ifdef SKIP_ASM
int cSSXAudio_GetNumViews_view(void* self) __asm__("cSSXAudio_GetNumViews");

/**
 * Records the current trick power for a rider that one of the listeners follows.
 *
 * @param rider  the rider (On Tour cRider* pRider)
 * @param value  trick power; stored for listener 0, or listener 1 in a two-view game
 */
void cSSXAudio::SetCurTrickPower(cRider* rider, float value)
{
    if (GetFocusRider(0) == rider) {
        mCurTrickPower[0] = value;
    } else if (cSSXAudio_GetNumViews_view(this) == 2 && GetFocusRider(1) == rider) {
        mCurTrickPower[1] = value;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetTrickPowerLevel);
#ifdef SKIP_ASM
/**
 * Returns a trick-power level for a view's focus rider: 0, 1 or 2 by mCurTrickPower, or 3 when none applies.
 *
 * Takes the focus rider of view @p which (cSSXAudio_GetFocusRider) and returns 3 unless its motion state is MS_Air. The
 * rider's mAirPredictor gives a gap (TotalAirTime minus CurAirTime) when its SimState is kSS_SimDone or
 * kSS_SimCheckObjectsDone, else 4. When the gap is at most 3 and mCurTrickPower[@p which] is above 0 the result is 0
 * below 0.25, 1 below 0.5 and 2 otherwise; every other case returns 3. Virtual slot 2 of cSSXAudio_vtbl.
 *
 * @param which  the view index (also indexes mCurTrickPower)
 * @param pitchScale  the caller's cheer pitch scale (cCrowdInstance_Update); not changed here
 * @param volumeScale  the caller's cheer volume scale; not changed here
 * @return 0, 1 or 2 by trick power, or 3
 */
int cSSXAudio::GetTrickPowerLevel(int which, int* pitchScale, int* volumeScale)
{
    int result = 3;
    cRider* rider = GetFocusRider(which);
    if (rider->getMotionState() != MS_Air) {
        return 3;
    }
    float trickPower = mCurTrickPower[which];
    int mode = rider->mAirPredictor->SimState;
    int ok = mode == cAirPredictor::kSS_SimDone || mode == cAirPredictor::kSS_SimCheckObjectsDone;
    float delta;
    if (ok) {
        cAirPredictor* airPredictor = rider->mAirPredictor;
        delta = airPredictor->TotalAirTime - airPredictor->CurAirTime;
    } else {
        delta = 4.0f;
    }
    if (delta <= 3.0f && trickPower > 0.0f) {
        if (trickPower < 0.25f) {
            result = 0;
        } else if (trickPower < 0.5f) {
            result = 1;
        } else {
            result = 2;
        }
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginWind);
#ifdef SKIP_ASM
static inline void snd10E0Init(void* vself, int a, int b)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
}


/**
 * Starts the looping wind sound once (bank 0, patch 0x20) with mWindVolume as its volume control.
 *
 * Does nothing while mWindPlaying is set. Opens a play-option level with the default options (the inlined SFX_Begin)
 * for bank 0, patch 0x20, points the level's volume control at mWindVolume, clears its +0x7C option, arms the callback
 * cSSXAudio_HandleWind (empty), plays it with cBankSys_SFX_End and sets mWindPlaying. The handle is not kept:
 * cSSXAudio_EndWind stops the sound through the same callback. Called by cSSXAudio_UpdateAirTimeVolume.
 *
 * @param vself  the audio system (cSSXAudio)
 */
// PORT: voice target stored as int
void cSSXAudio::BeginWind()
{
    cSSXAudio* self = this;
    if (self->mWindPlaying != 0) {
        return;
    }
    snd10E0Init(self, 0, 0x20);
    mVolControl[
            mInst] = &self->mWindVolume;
    mCloseOnEnd[
            mInst] = 0;
    cBankManager& bankManager = *self;
    tSndCallback k = static_cast<tSndCallback>(&cSSXAudio::HandleWind);
    cBankMonitor& playOpts = bankManager;
    playOpts.mCallback[bankManager.mInst] = k;
    ((cBankSys*)self)->SFX_End();
    self->mWindPlaying = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_EndWind);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stops the wind stream and clears mWindVolume and mWindPlaying.
 */
void cSSXAudio::EndWind()
{
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleWind));
    mWindVolume = 0.0f;
    mWindPlaying = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleWind);
#ifdef SKIP_ASM
/**
 * Does nothing: the bank monitor callback of the wind loop (armed by cSSXAudio_BeginWind).
 *
 * cSSXAudio_EndWind cancels the loop by this callback.
 */
void cSSXAudio::HandleWind(cBankMonitorInstance*, float)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayThunder);
#ifdef SKIP_ASM
static inline int snd1438AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

extern "C" int SNDover(int id);

/**
 * Plays a thunder clap, first stopping the previous one if it is still playing.
 *
 * On Tour's version takes a distance; this one always plays bank 8, patch 0x10.
 */
void cSSXAudio::PlayThunder()
{
    SNDSYS_entercritical();
    int soundFinished = SNDover(mThunderHandle) != 0;
    SNDSYS_leavecritical();
    if (!soundFinished) {
        BANKMONITOR_StopHandle(mThunderHandle, 1, 0.0f);
    }
    mThunderHandle = snd1438AddVoice(this, 8, 0x10, 5);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Surface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the sound surface class for the ground a rider is on.
 *
 * When cRider_getMotionState reports MS_Railslide the surface comes from mRailType, otherwise from the rider's
 * mSurfaceType (eSurfaceType). Powder, deep powder and impassable -> 1; loose snow -> 2; ice -> 3; rock, gravel and
 * wipe-out rock -> 7; wood -> 5; metal -> 4; glass -> 8; every other type (all listed, eST_Undefined and eST_Num too)
 * -> 0.
 *
 * @param rider  the rider (On Tour Rider)
 * @return the surface class (0 when the type has none)
 */
int cSSXAudio::Surface(cRider* rider)
{
    int x;
    if (rider->getMotionState() == MS_Railslide) {
        x = mRailType;
    } else {
        x = rider->mSurfaceType;
    }
    switch (x) {
    case eST_Snow_Powder: case eST_Snow_DeepPowder: case eST_Impassable:
        return 1;
    case eST_Snow_Loose:
        return 2;
    case eST_Ice_Surface:
        return 3;
    case eST_Rock_Surface: case eST_Gravel_Surface: case eST_Rock_WipeOut:
        return 7;
    case eST_Wood_Surface:
        return 5;
    case eST_Metal_Surface:
        return 4;
    case eST_Glass_Surface:
        return 8;
    case eST_Undefined: case eST_Snow_Packed: case eST_Water_Surface: case eST_Slush_Surface: case eST_Sand_Surface:
    case eST_BlackIce: case eST_Grass: case eST_Pavement: case eST_Concrete: case eST_Num:
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetBoardBank);
#ifdef SKIP_ASM
/**
 * Returns the board sound bank for a surface: 1 (BOARD) above 3, else 0x10 (SPUBOARD).
 *
 * cSSXAudio_BeginChatter asks with 0; cSSXAudio_BeginGlide and cSSXAudio_BeginCarve pass the rider's surface, whose patches start at surface *
 * 8.
 *
 * @param surfaceType  the surface
 * @return the bank number
 */
int cSSXAudio::GetBoardBank(int surfaceType)
{
    if (surfaceType > 3) {
        return 1;
    }
    return 0x10;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginChatter);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_ReplayMode(void* self);

/**
 * Starts a local human rider's chatter loop: board-bank patch 0, following the rider, with cSSXAudio_HandleChatter as callback.
 *
 * Only for a local human (mIsHuman and mIsLocal set). Opens a play-option level for bank cSSXAudio_GetBoardBank(0) and
 * patch 0 (the inlined SFX_Begin), sets volume 0 and volume control cSSXAudio_GetCurrAppliedVolumePtr(6, 0), follows
 * the rider's position (mPosition), arms the callback cSSXAudio_HandleChatter with the rider as user data,
 * sets the listening view (cSSXAudio_GetClosestCamera1) and a 3D distance of 100 (cSndPlayOpts_OPTS_Radius), clears the
 * +0x7C option and, when newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not replaying, gives the level the rider's own
 * viewport (mViewIndex). cBankSys_SFX_End plays it; the handle is not kept. Called by cSSXAudio_BeginRiderSound;
 * cSSXAudio_StopAllRiderSounds cancels the callback key.
 *
 * @param obj  the rider
 */
void cSSXAudio::BeginChatter(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (!ok) {
        return;
    }
    int flag = 0;
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        flag = cSSXAudio_ReplayMode(this) == 0;
    }
    int boardBank = GetBoardBank(0);
    cBankManager& bankManager = *(cBankSys*)this;
    cBankMonitor& playOpts = bankManager;
    bankManager.mInst++;
    playOpts.mCurrent[bankManager.mInst] = bankManager.mDefault;
    bankManager.mPosition[bankManager.mInst] = 0;
    playOpts.mPosStatic[bankManager.mInst] = 0;
    playOpts.mBaseVol[bankManager.mInst] = playOpts.mCurrent[bankManager.mInst].vol;
    playOpts.mVolControl[bankManager.mInst] = 0;
    playOpts.mCallback[bankManager.mInst] = 0;
    playOpts.mPtr[bankManager.mInst] = 0;
    playOpts.mViewport[bankManager.mInst] = 0;
    playOpts.mVanish[bankManager.mInst] = 0;
    playOpts.mRadius[bankManager.mInst] = 0;
    playOpts.mDelay[bankManager.mInst].mCount = 0;
    playOpts.mDelay[bankManager.mInst].mTime = 100;
    playOpts.mDelay[bankManager.mInst].mFeedback = 90;
    playOpts.mDelay[bankManager.mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager.mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager.mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager.mInst] = 0;
    playOpts.mMapToMaxVol[bankManager.mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankManager.mInst] = 1;
    mBank[this->cBankSys::mInst] = boardBank;
    mPatch[this->cBankSys::mInst] = 0;
    cBankManager* volumeManager = this;
    cBankMonitor& volumeOpts = *volumeManager;
    volumeOpts.mBaseVol[volumeManager->mInst] = 0;
    volumeOpts.mCurrent[volumeManager->mInst].vol
            = (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F && volumeOpts.mBaseVol[volumeOpts.mInst] < 0) ? 0
            : (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F ? (unsigned char)volumeOpts.mBaseVol[volumeOpts.mInst]
            : 0x7F);
    cStreamSys* pp = this;
    float* volumeControl = (float*)GetCurrAppliedVolumePtr(6, 0);
    pp->mVolControl[pp->mInst] = volumeControl;
    {
        cBankManager* optsManager = this;
        optsManager->mPosition[optsManager->mInst] = &obj->mPosition;
    }
    {
        cBankManager* optsManager = this;
        tSndCallback k = static_cast<tSndCallback>(&cSSXAudio::HandleChatter);
        cBankMonitor& callbackOpts = *optsManager;
        callbackOpts.mCallback[optsManager->mInst] = k;
    }
    {
        cBankManager* optsManager = this;
        optsManager->mPtr[optsManager->mInst] = obj;
    }
    {
        cStreamSys* pq = this;
        int listenerView = GetClosestCamera1(obj);
        pq->mViewport[pq->mInst] = listenerView;
    }
    OPTS_Radius(100.0f, -1.0f);
    mCloseOnEnd[
            mInst] = 0;
    if (flag) {
        mTwoPlayerPan[
                mInst] = 1;
        mTwoPlayerSide[
                mInst] =
            obj->mViewIndex;
    }
    ((cBankSys*)this)->SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginGlide);
#ifdef SKIP_ASM
static inline void snd1C88AddVoice(cSSXAudio* self, int a, int b)
{
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
}

/**
 * Starts a rider's glide loop on a surface: board-bank patch n * 8 + 4 for a local human, n * 8 + 6 for others.
 *
 * Both branches open a play-option level for bank cSSXAudio_GetBoardBank(@p n) with volume 0, volume control
 * cSSXAudio_GetCurrAppliedVolumePtr(6, 0), the rider's position (mPosition) to follow, the rider as user data, the
 * +0x7C option cleared and a 3D distance of 100 (cSndPlayOpts_OPTS_Radius). A local human (mIsHuman and mIsLocal set)
 * gets the callback cSSXAudio_HandleGlide, the listening view (cSSXAudio_GetClosestCamera1) and, when
 * newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not replaying, its own viewport (mViewIndex); other riders get
 * cSSXAudio_HandleAIGlide and no listening view. cBankSys_SFX_End plays it; the handle is not kept.
 *
 * Called by cSSXAudio_BeginRiderSound, and by cSSXAudio_HandleGlide / cSSXAudio_HandleAIGlide with the new surface when
 * the rider's surface changes.
 *
 * @param obj  the rider
 * @param n  the surface (its patches start at n * 8)
 */
void cSSXAudio::BeginGlide(cRider* obj, int n)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (ok) {
        int flag = 0;
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(this) == 0;
        }
        int boardBank = this->GetBoardBank(n);
        int patchNum = n * 8 + 4;
        snd1C88AddVoice(this, boardBank, patchNum);
        cBankManager* volumeManager = this;
        cBankMonitor& volumeOpts = *volumeManager;
        volumeOpts.mBaseVol[volumeManager->mInst] = 0;
        volumeOpts.mCurrent[volumeManager->mInst].vol
                = (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F && volumeOpts.mBaseVol[volumeOpts.mInst] < 0) ? 0
                : (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F
                ? (unsigned char)volumeOpts.mBaseVol[volumeOpts.mInst] : 0x7F);
        cStreamSys* pp = this;
        float* volumeControl = (float*)GetCurrAppliedVolumePtr(6, 0);
        pp->mVolControl[pp->mInst] = volumeControl;
        {
            cBankManager* optsManager = this;
            optsManager->mPosition[optsManager->mInst] = &obj->mPosition;
        }
        {
            cBankManager* optsManager = this;
            tSndCallback k = static_cast<tSndCallback>(&cSSXAudio::HandleGlide);
            cBankMonitor& callbackOpts = *optsManager;
            callbackOpts.mCallback[optsManager->mInst] = k;
        }
        {
            cBankManager* optsManager = this;
            optsManager->mPtr[optsManager->mInst] = obj;
        }
        {
            cStreamSys* pq = this;
            int listenerView = GetClosestCamera1(obj);
            pq->mViewport[pq->mInst] = listenerView;
        }
        mCloseOnEnd[
                mInst] = 0;
        OPTS_Radius(100.0f, -1.0f);
        if (flag) {
            mTwoPlayerPan[
                    mInst] = 1;
            mTwoPlayerSide[
                    mInst] = obj->mViewIndex;
        }
        ((cBankSys*)this)->SFX_End();
    } else {
        int boardBank = this->GetBoardBank(n);
        int patchNum = n * 8 + 6;
        snd1C88AddVoice(this, boardBank, patchNum);
        cBankManager* volumeManager = this;
        cBankMonitor& volumeOpts = *volumeManager;
        volumeOpts.mBaseVol[volumeManager->mInst] = 0;
        volumeOpts.mCurrent[volumeManager->mInst].vol
                = (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F && volumeOpts.mBaseVol[volumeOpts.mInst] < 0) ? 0
                : (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F
                ? (unsigned char)volumeOpts.mBaseVol[volumeOpts.mInst] : 0x7F);
        cStreamSys* pp = this;
        float* volumeControl = (float*)GetCurrAppliedVolumePtr(6, 0);
        pp->mVolControl[pp->mInst] = volumeControl;
        {
            cBankManager* optsManager = this;
            optsManager->mPosition[optsManager->mInst] = &obj->mPosition;
        }
        {
            cBankManager* optsManager = this;
            tSndCallback k = static_cast<tSndCallback>(&cSSXAudio::HandleAIGlide);
            cBankMonitor& callbackOpts = *optsManager;
            callbackOpts.mCallback[optsManager->mInst] = k;
        }
        mCloseOnEnd[
                mInst] = 0;
        {
            cBankManager* optsManager = this;
            optsManager->mPtr[optsManager->mInst] = obj;
        }
        OPTS_Radius(100.0f, -1.0f);
        ((cBankSys*)this)->SFX_End();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginCarve);
#ifdef SKIP_ASM
/**
 * Starts a local human rider's carve loop on a surface: board-bank patch n * 8 + 3 with cSSXAudio_HandleCarve.
 *
 * Only for a local human (mIsHuman and mIsLocal set). Opens a play-option level for bank cSSXAudio_GetBoardBank(@p n)
 * and patch @p n * 8 + 3 with volume 0, volume control cSSXAudio_GetCurrAppliedVolumePtr(6, 0), the rider's position
 * (mPosition) to follow, the callback cSSXAudio_HandleCarve, the +0x7C option cleared, the rider as user
 * data, the listening view (cSSXAudio_GetClosestCamera1), a 3D distance of 100 (cSndPlayOpts_OPTS_Radius) and, when
 * newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not replaying, its own viewport (mViewIndex). cBankSys_SFX_End plays
 * it; the handle is not kept. Called by cSSXAudio_BeginRiderSound, and by cSSXAudio_HandleCarve on a surface change.
 *
 * @param obj  the rider
 * @param n  the surface (its patches start at n * 8)
 */
void cSSXAudio::BeginCarve(cRider* obj, int n)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (!ok) {
        return;
    }
    int flag = 0;
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        flag = cSSXAudio_ReplayMode(this) == 0;
    }
    int boardBank = this->GetBoardBank(n);
    int patchNum = n * 8 + 3;
    cBankManager& bankManager = *(cBankSys*)this;
    cBankMonitor& playOpts = bankManager;
    bankManager.mInst++;
    playOpts.mCurrent[bankManager.mInst] = bankManager.mDefault;
    bankManager.mPosition[bankManager.mInst] = 0;
    playOpts.mPosStatic[bankManager.mInst] = 0;
    playOpts.mBaseVol[bankManager.mInst] = playOpts.mCurrent[bankManager.mInst].vol;
    playOpts.mVolControl[bankManager.mInst] = 0;
    playOpts.mCallback[bankManager.mInst] = 0;
    playOpts.mPtr[bankManager.mInst] = 0;
    playOpts.mViewport[bankManager.mInst] = 0;
    playOpts.mVanish[bankManager.mInst] = 0;
    playOpts.mRadius[bankManager.mInst] = 0;
    playOpts.mDelay[bankManager.mInst].mCount = 0;
    playOpts.mDelay[bankManager.mInst].mTime = 100;
    playOpts.mDelay[bankManager.mInst].mFeedback = 90;
    playOpts.mDelay[bankManager.mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager.mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager.mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager.mInst] = 0;
    playOpts.mMapToMaxVol[bankManager.mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankManager.mInst] = 1;
    mBank[this->cBankSys::mInst] = boardBank;
    mPatch[this->cBankSys::mInst] = patchNum;
    cBankManager* volumeManager = this;
    cBankMonitor& volumeOpts = *volumeManager;
    volumeOpts.mBaseVol[volumeManager->mInst] = 0;
    volumeOpts.mCurrent[volumeManager->mInst].vol
            = (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F && volumeOpts.mBaseVol[volumeOpts.mInst] < 0) ? 0
            : (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F ? (unsigned char)volumeOpts.mBaseVol[volumeOpts.mInst]
            : 0x7F);
    cStreamSys* pp = this;
    float* volumeControl = (float*)GetCurrAppliedVolumePtr(6, 0);
    pp->mVolControl[pp->mInst] = volumeControl;
    {
        cBankManager* optsManager = this;
        optsManager->mPosition[optsManager->mInst] = &obj->mPosition;
    }
    {
        cBankManager* optsManager = this;
        tSndCallback k = static_cast<tSndCallback>(&cSSXAudio::HandleCarve);
        cBankMonitor& callbackOpts = *optsManager;
        callbackOpts.mCallback[optsManager->mInst] = k;
    }
    mCloseOnEnd[
            mInst] = 0;
    {
        cBankManager* optsManager = this;
        optsManager->mPtr[optsManager->mInst] = obj;
    }
    {
        cStreamSys* pq = this;
        int listenerView = GetClosestCamera1(obj);
        pq->mViewport[pq->mInst] = listenerView;
    }
    OPTS_Radius(100.0f, -1.0f);
    if (flag) {
        mTwoPlayerPan[
                mInst] = 1;
        mTwoPlayerSide[
                mInst] = obj->mViewIndex;
    }
    ((cBankSys*)this)->SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginAllRiderSound);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_BeginRiderSound(cSSXAudio* self, cRider* rider);
extern "C" void cSSXAudio_StopAllRiderSounds(cSSXAudio* self);

/**
 * Starts the board sounds of every rider and resets the wind volume.
 *
 * Calls cSSXAudio_StopAllRiderSounds() first (which also stops the turbo sound), then BeginRiderSound() for each allocated
 * rider.
 */
void cSSXAudio::BeginAllRiderSound()
{
    StopAllRiderSounds();
    for (int i = 0; i < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated; i++) {
        BeginRiderSound(((cAI*)cAudioInterface_getAI())->Riders[i]);
    }
    mWindVolume = 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BeginRiderSound);
#ifdef SKIP_ASM
/**
 * Starts a rider's board sounds: records its sound state and surface, then starts its glide and carve loops.
 *
 * @param rider  the rider
 */
void cSSXAudio::BeginRiderSound(cRider* rider)
{
    int motion = rider->getMotionState();
    int n = Surface(rider);
    rider->LastMotionType[0] = motion;
    rider->LastMotionType[1] = motion;
    rider->LastSnowType[0] = n;
    rider->LastSnowType[1] = n;
    BeginChatter(rider);
    BeginGlide(rider, n);
    BeginCarve(rider, n);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StopRiderSound);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Stops a rider's sounds through the bank manager (the virtual BANKMONITOR_DestroyAllWithPtr), then destroys the
 * monitors of cSSXAudio_TurboUseCheck (cMonitor_MONITOR_DestroyAll1).
 *
 * @param Rider  the rider (On Tour cRider* Rider)
 */
void cSSXAudio::StopRiderSound(cRider* Rider)
{
    cBankManager* bankManager = this;
    bankManager->BANKMONITOR_DestroyAllWithPtr(Rider);
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1(static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck));
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StopAllRiderSounds);
#ifdef SKIP_ASM
/**
 * Stops every rider sound loop: the wind, the chatter, glide and carve loops, the turbo sound and the wipeout loops.
 *
 * Calls cSSXAudio_EndWind, then cancels the monitors armed with the callbacks cSSXAudio_HandleChatter,
 * cSSXAudio_HandleGlide, cSSXAudio_HandleAIGlide and cSSXAudio_HandleCarve through virtual slot 3 of the bank manager
 * (MusicSys.mpVStreamSys->mpVBankManager), and cSSXAudio_TurboUseCheck with cMonitor_MONITOR_DestroyAll1. When
 * mTurboRef is positive it stops mTurboHandle (cBankMonitor_BANKMONITOR_StopHandle, type 1, no fade) and clears
 * mTurboRef. Last it cancels cSSXAudio_HandleWipeoutSlide and cSSXAudio_HandleWipeoutTumble.
 */
void cSSXAudio::StopAllRiderSounds()
{
    EndWind();
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleChatter));
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleGlide));
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleAIGlide));
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleCarve));
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1(static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck));
    if (mTurboRef > 0) {
        BANKMONITOR_StopHandle(mTurboHandle, 1, 0.0f);
        mTurboRef = 0;
    }
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(
            static_cast<tSndCallback>(&cSSXAudio::HandleWipeoutSlide));
    static_cast<cBankManager*>(this)->BANKMONITOR_DestroyAll1(
            static_cast<tSndCallback>(&cSSXAudio::HandleWipeoutTumble));
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleChatter);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_ChatterProgram(cSSXAudio*, cRider*, int*, int*);

/**
 * Updates a chatter loop for one frame: in motion state MS_Ground its volume and bend come from
 * cSSXAudio_ChatterProgram.
 *
 * The instance's rider is its mPtr (its user data). Starts from volume 0 and bend 0x40; in MS_Ground
 * cSSXAudio_ChatterProgram fills both. MS_Wipeout, a finished rider (mFinishTime >= 0), cPauseState_Flags bit 0 or a
 * paused replay (cReplay_isPauseAI) force volume 0. Stores the volume in the instance's mBaseVol and passes the bend to
 * cBankMonitorInstance_PitchUpdate. A bank monitor callback, armed by cSSXAudio_BeginChatter.
 *
 * @param obj  the bank-monitor instance
 */
void cSSXAudio::HandleChatter(cBankMonitorInstance* obj, float)
{
    int volume;
    int pitchBend;
    cRider* rider = (cRider*)obj->mPtr;
    pitchBend = 0x40;
    volume = 0;
    if (rider->getMotionState() == MS_Ground) {
        ChatterProgram(rider, volume, pitchBend);
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    int pos = rider->mFinishTime >= 0.0f;
    if (pos) {
        volume = 0;
    }
    int paused = 0;
    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) {
        paused = 1;
    }
    if (paused) {
        volume = 0;
    }
    obj->mBaseVol = volume;
    obj->PitchUpdate(pitchBend);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleGlide);
#ifdef SKIP_ASM
extern "C" int cSSXAudio_GetSurfaceProgramType(cSSXAudio* self, int id, cRider* rider);
extern "C" void cSSXAudio_GlideProgram(cSSXAudio* self, int id, cRider* rider, int* out, int* size);

/**
 * Updates a human rider's glide loop for one frame: restarts it on a surface change, else sets its volume and
 * bend.
 *
 * Called for a bank-monitor instance whose rider is its mPtr. In motion states MS_Air and MS_Handplant only a surface
 * whose program type is keSurfaceProgram_Rail is switched to 9; MS_Wipeout, cPauseState_Flags bit 0 and a playing
 * replay (cReplay_isPauseAI) silence the loop. The volume goes to the instance's mBaseVol and the bend through
 * cBankMonitorInstance_PitchUpdate().
 *
 * @param obj  the bank-monitor instance (On Tour cBankMonitorInstance* Inst)
 */
// PORT: the rider pointer is passed to cSSXAudio_Surface/cSSXAudio_BeginGlide as an int (the unit declares them that
// way).
void cSSXAudio::HandleGlide(cBankMonitorInstance* obj, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)obj->mPtr;
    int st = rider->getMotionState();
    if (st != rider->LastMotionType[0]) {
        rider->LastMotionType[0] = st;
    }
    volume = 0;
    bend = 0x40;
    if (st == MS_Air || st == MS_Handplant) {
        if (GetSurfaceProgramType(rider->LastSnowType[0], rider) == keSurfaceProgram_Rail) {
            rider->LastSnowType[0] = 9;
        }
    } else {
        int id = Surface(rider);
        if (id != rider->LastSnowType[0]) {
            rider->LastSnowType[0] = id;
            obj->Reset();
            BeginGlide(rider, id);
        } else {
            GlideProgram(Surface(rider), rider, volume, bend);
        }
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    int paused = 0;
    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) {
        paused = 1;
    }
    if (paused) {
        volume = 0;
    }
    obj->mBaseVol = volume;
    obj->PitchUpdate(bend);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleAIGlide);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_AIGlideProgram(cSSXAudio* self, int id, cRider* rider, int* out, int* size);

/**
 * Updates a computer rider's glide loop for one frame, like HandleGlide() but only in motion states MS_Ground and
 * MS_Railslide.
 *
 * @param obj  the bank-monitor instance (On Tour cBankMonitorInstance* Inst)
 */
// PORT: the rider pointer is passed to cSSXAudio_Surface/cSSXAudio_BeginGlide as an int (the unit declares them that
// way).
void cSSXAudio::HandleAIGlide(cBankMonitorInstance* obj, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)obj->mPtr;
    int st = rider->getMotionState();
    if (st != rider->LastMotionType[0]) {
        rider->LastMotionType[0] = st;
    }
    volume = 0;
    bend = 0x40;
    if (st == MS_Ground || st == MS_Railslide) {
        int id = Surface(rider);
        if (id != rider->LastSnowType[0]) {
            rider->LastSnowType[0] = id;
            obj->Reset();
            BeginGlide(rider, Surface(rider));
        }
        AIGlideProgram(Surface(rider), rider, volume, bend);
    }
    int paused = 0;
    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) {
        paused = 1;
    }
    if (paused) {
        volume = 0;
    }
    obj->mBaseVol = volume;
    obj->PitchUpdate(bend);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleCarve);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_CarveProgram(cSSXAudio* self, int id, cRider* rider, int* out, int* size);

/**
 * Updates a rider's carve loop for one frame: restarts it on a surface change, else sets its volume and bend.
 *
 * Same structure as HandleGlide(), with the carve surface kept in the rider's +0x76C and CarveProgram().
 *
 * @param obj  the bank-monitor instance (On Tour cBankMonitorInstance* Inst)
 */
// PORT: the rider pointer is passed to cSSXAudio_Surface/cSSXAudio_BeginCarve as an int (the unit declares them that
// way).
void cSSXAudio::HandleCarve(cBankMonitorInstance* obj, float)
{
    int volume;
    int bend;
    cRider* rider = (cRider*)obj->mPtr;
    bend = 0x40;
    volume = 0;
    int st = rider->getMotionState();
    if (st == MS_Air || st == MS_Handplant) {
        if (GetSurfaceProgramType(rider->LastSnowType[1], rider) == keSurfaceProgram_Rail) {
            rider->LastSnowType[1] = 9;
        }
    } else {
        int id = Surface(rider);
        if (id != rider->LastSnowType[1]) {
            rider->LastSnowType[1] = id;
            obj->Reset();
            BeginCarve(rider, Surface(rider));
        } else {
            CarveProgram(Surface(rider), rider, volume, bend);
        }
    }
    if (rider->getMotionState() == MS_Wipeout) {
        volume = 0;
    }
    int paused = 0;
    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) {
        paused = 1;
    }
    if (paused) {
        volume = 0;
    }
    obj->mBaseVol = volume;
    obj->PitchUpdate(bend);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ChatterProgram);
#ifdef SKIP_ASM
/**
 * Computes a chatter loop's volume and pitch bend from the rider's audio speed through two curves.
 *
 * The volume is curve cSSXAudio::chatterVolumeCurve at mAudioSpeed (AudioTable_evaluate) and the bend is curve
 * cSSXAudio::chatterBendCurve at the same speed times 4096 (0x1000 is no bend). Called by cSSXAudio_HandleChatter.
 *
 * @param rider  the rider
 * @param out1  receives the volume
 * @param out2  receives the pitch bend
 */
void cSSXAudio::ChatterProgram(cRider* rider, int& out1, int& out2)
{
    float spd = rider->mAudioSpeed;
    AudioTable volumeCurve = cSSXAudio::chatterVolumeCurve;
    AudioTable bendCurve = cSSXAudio::chatterBendCurve;
    out1 = (int)volumeCurve.evaluate(spd);
    out2 = (int)(bendCurve.evaluate(spd) * 4096.0f);
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GlideProgram);
#ifdef SKIP_ASM
/**
 * Computes a human rider's glide-loop volume and pitch bend for a surface.
 *
 * Starts from volume 0 and bend 0x1000, then runs the program for the surface's type (cSSXAudio_GetSurfaceProgramType:
 * keSurfaceProgram_Hard, keSurfaceProgram_Soft or keSurfaceProgram_Rail).
 *
 * @param id  surface (On Tour Surface)
 * @param rider  the rider
 * @param out  receives the volume
 * @param size  receives the pitch bend (0x1000 is no bend)
 */
void cSSXAudio::GlideProgram(int id, cRider* rider, int& out, int& size)
{
    out = 0;
    size = 0x1000;
    int programType = GetSurfaceProgramType(id, rider);
    if (programType == keSurfaceProgram_Hard) {
        HardGlideProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Soft) {
        SoftGlideProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Rail) {
        RailGlideProgram(rider, out, size);
    }
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AIGlideProgram);
#ifdef SKIP_ASM
/**
 * Computes a computer rider's glide-loop volume and pitch bend for a surface, like GlideProgram().
 *
 * @param id  surface (On Tour Surface)
 * @param rider  the rider
 * @param out  receives the volume
 * @param size  receives the pitch bend (0x1000 is no bend)
 */
void cSSXAudio::AIGlideProgram(int id, cRider* rider, int& out, int& size)
{
    out = 0;
    size = 0x1000;
    int programType = GetSurfaceProgramType(id, rider);
    if (programType == keSurfaceProgram_Hard) {
        AIHardGlideProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Soft) {
        AISoftGlideProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Rail) {
        AIRailGlideProgram(rider, out, size);
    }
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CarveProgram);
#ifdef SKIP_ASM
/**
 * Computes a rider's carve-loop volume and pitch bend for a surface, like GlideProgram().
 *
 * @param id  surface (On Tour Surface)
 * @param rider  the rider
 * @param out  receives the volume
 * @param size  receives the pitch bend (0x1000 is no bend)
 */
void cSSXAudio::CarveProgram(int id, cRider* rider, int& out, int& size)
{
    out = 0;
    size = 0x1000;
    int programType = GetSurfaceProgramType(id, rider);
    if (programType == keSurfaceProgram_Hard) {
        HardCarveProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Soft) {
        SoftCarveProgram(rider, out, size);
    } else if (programType == keSurfaceProgram_Rail) {
        RailCarveProgram(rider, out, size);
    }
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetSurfaceProgramType);
#ifdef SKIP_ASM
/**
 * Classifies a surface for the glide and carve sound programs: 0, 1 or 2.
 *
 * Surfaces 1 and 2 give 1 and surfaces 4 to 8 give 2; surface 3 gives 2 only while the rider's motion state
 * (cRider_getMotionState) is 4, else 0; 0 and any other value give 0. cSSXAudio_GlideProgram, cSSXAudio_AIGlideProgram
 * and cSSXAudio_CarveProgram pick one of three programs by the result, and cSSXAudio_HandleGlide switches the rider's
 * surface to 9 when it is 2 in motion states 1 and 5.
 *
 * @param kind  the surface
 * @param rider  the rider
 * @return the program type: 0, 1 or 2
 */
int cSSXAudio::GetSurfaceProgramType(int kind, cRider* rider)
{
    int result;

    switch (kind) {
    case 3:
        result = ((rider->getMotionState() ^ 4) != 0) ? 0 : 2;
        break;
    case 1:
    case 2:
        result = 1;
        break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
        result = 2;
        break;
    case 0:
    default:
        result = 0;
        break;
    }
    return result;
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HardGlideProgram);
#ifdef SKIP_ASM
/**
 * Computes a rider's glide volume and bend for surface program 0 from its pressure, edging, braking and speed.
 *
 * The level is mAudioPressure * (1 - (mAudioEdging + mAudioBraking)), scaled by mAudioSpeed * 10 below speed 0.1. When
 * it differs from the rider's last glide level (mLastGlide at the rider's AI index) by more than 0.1 it moves only a
 * quarter of the way there. The level is stored back; the volume is curve cSSXAudio::hardGlideVolumeCurve at the level
 * and the bend curve cSSXAudio::hardGlideBendCurve at the level times 4096. cSSXAudio_GlideProgram runs it for program
 * type 0 and cSSXAudio_AIHardGlideProgram for computer riders.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::HardGlideProgram(cRider* rider, int& volume, int& pitch)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float prev = mLastGlide[idx];
    float levelDiff = prev - level;
    if (__builtin_fabsf(levelDiff) > 0.1f) {
        if (level < prev) {
            level = prev - levelDiff * 0.25f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.25f;
        }
    }
    AudioTable volumeCurve = cSSXAudio::hardGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = cSSXAudio::hardGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    pitch = (int)(bendCurve.evaluate(level) * 4096.0f);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SoftGlideProgram);
#ifdef SKIP_ASM
/**
 * Computes a rider's glide volume and bend for surface program 1 from its pressure, edging, braking and speed.
 *
 * The level is mAudioPressure * (1 - (mAudioEdging + mAudioBraking)), scaled by mAudioSpeed * 10 below speed 0.1. When
 * it differs from the rider's last glide level (mLastGlide at the rider's AI index) by more than 0.1 it moves only a
 * quarter of the way there. The level is stored back; the volume is curve cSSXAudio::softGlideVolumeCurve at the level
 * and the bend curve cSSXAudio::softGlideBendCurve at the level times 4096. cSSXAudio_GlideProgram runs it for program
 * type 1 and cSSXAudio_AISoftGlideProgram for computer riders.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::SoftGlideProgram(cRider* rider, int& volume, int& pitch)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float prev = mLastGlide[idx];
    float levelDiff = prev - level;
    if (__builtin_fabsf(levelDiff) > 0.1f) {
        if (level < prev) {
            level = prev - levelDiff * 0.25f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.25f;
        }
    }
    AudioTable volumeCurve = cSSXAudio::softGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = cSSXAudio::softGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    pitch = (int)(bendCurve.evaluate(level) * 4096.0f);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_RailGlideProgram);
#ifdef SKIP_ASM
/**
 * Computes a rider's glide volume and bend for surface program 2 from its pressure, edging, braking and speed.
 *
 * The level is mAudioPressure * (1 - (mAudioEdging + mAudioBraking)), scaled by mAudioSpeed * 10 below speed 0.1. When
 * it differs from the rider's last glide level (mLastGlide at the rider's AI index) by more than 0.1 it moves only a
 * quarter of the way there. The level is stored back; the volume is curve cSSXAudio::railGlideVolumeCurve at the level
 * and the bend curve cSSXAudio::railGlideBendCurve at the level times 4096. cSSXAudio_GlideProgram runs it for program
 * type 2 and cSSXAudio_AIRailGlideProgram for computer riders.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::RailGlideProgram(cRider* rider, int& volume, int& pitch)
{
    float level = rider->mAudioPressure;
    level *= 1.0f - (rider->mAudioEdging + rider->mAudioBraking);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    int idx = rider->getAIIndex();
    float prev = mLastGlide[idx];
    float levelDiff = prev - level;
    if (__builtin_fabsf(levelDiff) > 0.1f) {
        if (level < prev) {
            level = prev - levelDiff * 0.25f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.25f;
        }
    }
    AudioTable volumeCurve = cSSXAudio::railGlideVolumeCurve;
    mLastGlide[idx] = level;
    AudioTable bendCurve = cSSXAudio::railGlideBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    pitch = (int)(bendCurve.evaluate(level) * 4096.0f);
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AIHardGlideProgram);
#ifdef SKIP_ASM
/**
 * Runs the type-0 glide program (HardGlideProgram) for a computer rider. cSSXAudio_AIGlideProgram calls it for program
 * type 0.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::AIHardGlideProgram(cRider* rider, int& volume, int& pitch)
{
    HardGlideProgram(rider, volume, pitch);
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AISoftGlideProgram);
#ifdef SKIP_ASM
/**
 * Runs the type-1 glide program (SoftGlideProgram) for a computer rider. cSSXAudio_AIGlideProgram calls it for program
 * type 1.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::AISoftGlideProgram(cRider* rider, int& volume, int& pitch)
{
    SoftGlideProgram(rider, volume, pitch);
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AIRailGlideProgram);
#ifdef SKIP_ASM
/**
 * Runs the type-2 glide program (RailGlideProgram) for a computer rider. cSSXAudio_AIGlideProgram calls it for program
 * type 2.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::AIRailGlideProgram(cRider* rider, int& volume, int& pitch)
{
    RailGlideProgram(rider, volume, pitch);
}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HardCarveProgram);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline float* sndLevels5990(cSSXAudio* self) { return self->mLastCarveEdging; }

/**
 * Computes a rider's carve volume and bend for surface program 0 from its edging, braking, pressure and speed.
 *
 * The level is mAudioEdging + mAudioBraking. When it differs from the rider's last carve level (mLastCarveEdging at the
 * rider's AI index) by more than 0.1 it falls by half the gap or rises by an eighth of it. The level is stored back;
 * the volume is curve cSSXAudio::hardCarveVolumeCurve at the level and the bend curve cSSXAudio::hardCarveBendCurve at
 * mAudioPressure times 4096. Below mAudioSpeed 0.1 the volume is scaled by speed * 10. cSSXAudio_CarveProgram runs it
 * for program type 0.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::HardCarveProgram(cRider* rider, int& volume, int& pitch)
{
    float pressure = rider->mAudioPressure;
    float level = rider->mAudioEdging + rider->mAudioBraking;
    int idx = rider->getAIIndex();
    float prev = sndLevels5990(this)[idx];
    float levelDiff = prev - level;
    if (__builtin_fabsf(levelDiff) > 0.1f) {
        if (level < prev) {
            level = prev - levelDiff * 0.5f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.125f;
        }
    }
    AudioTable volumeCurve = cSSXAudio::hardCarveVolumeCurve;
    sndLevels5990(this)[idx] = level;
    AudioTable bendCurve = cSSXAudio::hardCarveBendCurve;
    volume = (int)volumeCurve.evaluate(level);
    pitch = (int)(bendCurve.evaluate(pressure) * 4096.0f);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        volume = (int)((float)volume * speed * 10.0f);
    }
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SoftCarveProgram);
#ifdef SKIP_ASM
/**
 * Computes the carve volume and bend on a soft surface from the rider's edging, braking and pressure.
 *
 * The level (edging + braking, scaled down below speed 0.1) is smoothed per AI index once it moves by more
 * than
 * 0.1: halfway on a drop, an eighth on a rise. Volume and bend come from two curves (cSSXAudio::softCarveVolumeCurve,
 * cSSXAudio::softCarveBendCurve).
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend (curve value times 4096)
 */
void cSSXAudio::SoftCarveProgram(cRider* rider, int& volume, int& pitch)
{
    float level = rider->mAudioEdging + rider->mAudioBraking;
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        level = level * speed * 10.0f;
    }
    float pressure = rider->mAudioPressure;
    int idx = rider->getAIIndex();
    float prev = mLastCarveEdging[idx];
    float diff = prev - level;
    if (__builtin_fabsf(diff) > 0.1f) {
        if (level < prev) {
            level = prev - diff * 0.5f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.125f;
        }
    }
    AudioTable volCurve = cSSXAudio::softCarveVolumeCurve;
    mLastCarveEdging[idx] = level;
    AudioTable bendCurve = cSSXAudio::softCarveBendCurve;
    volume = (int)volCurve.evaluate(level);
    pitch = (int)(bendCurve.evaluate(pressure) * 4096.0f);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_RailCarveProgram);
#ifdef SKIP_ASM
/**
 * Computes a rider's carve volume and bend for surface program 2: full volume, with the bend from its pressure.
 *
 * Smooths and stores the edging + braking level in mLastCarveEdging as cSSXAudio_HardCarveProgram does, but does not use it: the
 * volume is 127 and the bend is curve cSSXAudio::railCarveBendCurve at mAudioPressure times 4096. Below mAudioSpeed
 * 0.1 the volume is scaled by speed * 10. cSSXAudio_CarveProgram runs it for program type 2.
 *
 * @param rider  the rider
 * @param volume  receives the volume
 * @param pitch  receives the pitch bend
 */
void cSSXAudio::RailCarveProgram(cRider* rider, int& volume, int& pitch)
{
    float pressure = rider->mAudioPressure;
    float level = rider->mAudioEdging + rider->mAudioBraking;
    int idx = rider->getAIIndex();
    float prev = mLastCarveEdging[idx];
    float levelDiff = prev - level;
    if (__builtin_fabsf(levelDiff) > 0.1f) {
        if (level < prev) {
            level = prev - levelDiff * 0.5f;
        } else if (prev < level) {
            level = prev + (level - prev) * 0.125f;
        }
    }
    mLastCarveEdging[idx] = level;
    volume = 0x7F;
    AudioTable bendCurve = cSSXAudio::railCarveBendCurve;
    pitch = (int)(bendCurve.evaluate(pressure) * 4096.0f);
    float speed = rider->mAudioSpeed;
    if (speed < 0.1f) {
        volume = (int)((float)volume * speed * 10.0f);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Lift);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
#include "fakematch.h"
extern "C" void* memset(void* dst, int c, int n);
extern "C" void* cSSXAudio_GetCurrAppliedVolumePtr(void* self, int a1, int a2);
extern "C" int cBankSys_SFX_End(cBankSys* self);
extern "C" int cSSXAudio_GetClosestCamera1(void* self, void* obj);
extern "C" int cSSXAudio_ReplayMode(void* self);
extern "C" int cSSXAudio_GetFocusRider(void* self, int which);
extern "C" int cSSXAudio_Surface(void* self, int id);
void cSSXAudio_LiftWithAirTime_4170(void* self, char* obj) __asm__("cSSXAudio_LiftWithAirTime");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void SNDSYS_entercritical();
extern "C" int SNDover(int id);
extern "C" void SNDSYS_leavecritical();
extern "C" void cBankMonitor_BANKMONITOR_StopHandle(void* p, int idx, int a2, float v);

struct sSnd4170Ch {
    signed char vol;
    char pad1[0x17];
};
struct sSnd4170E16 {
    int f0;
    int f4;
    int f8;
    int fC;
};
struct sSnd4170Sub {
    char pad0[4];
    sSnd4170Ch def;          // 0x04
    volatile int cur;        // 0x1C
    sSnd4170Ch* ch;          // 0x20
    void* tgt[4];            // 0x24
    int* p34;                // 0x34
    int* vals;               // 0x38
    int* p3C;                // 0x3C
    char e40[4][8];          // 0x40
    int* p60;                // 0x60
    int* p64;                // 0x64
    int* p68;                // 0x68
    int* p6C;                // 0x6C
    sSnd4170E16* p70;        // 0x70
    int* p74;                // 0x74
    int* p78;                // 0x78
    int* p7C;                // 0x7C
    int* p80;                // 0x80
    int* p84;                // 0x84
};
struct sSnd4170Mgr {
    char pad0[0x1D8];
    sSnd4170Sub sub;         // 0x1D8
};
struct sSnd4170Sys {
    sSnd4170Mgr* mgr;
    int* a4;                 // 0x4
    int* a8;                 // 0x8
    char padC[0x118 - 0xC];
    sSnd4170Mgr** p118;      // 0x118
};

#if RETAIL_VTABLES
static inline int snd4170Add(void* vself, void* obj, int a, int b, int c, int flag)
{
    sSnd4170Sys* self = (sSnd4170Sys*)vself;
    sSnd4170Mgr* m = self->mgr;
    sSnd4170Sub* s = &m->sub;
    m->sub.cur++;
    s->ch[m->sub.cur] = m->sub.def;
    m->sub.tgt[m->sub.cur] = 0;
    s->p34[m->sub.cur] = 0;
    s->vals[m->sub.cur] = s->ch[m->sub.cur].vol;
    s->p3C[m->sub.cur] = 0;
    memset((char*)s + m->sub.cur * 8 + 0x40, 0, 8);
    s->p60[m->sub.cur] = 0;
    s->p64[m->sub.cur] = 0;
    s->p68[m->sub.cur] = 0;
    s->p6C[m->sub.cur] = 0;
    s->p70[m->sub.cur].f4 = 0;
    s->p70[m->sub.cur].f0 = 100;
    s->p70[m->sub.cur].f8 = 90;
    s->p70[m->sub.cur].fC = 50;
    s->p74[m->sub.cur] = 0;
    s->p80[m->sub.cur] = 0;
    s->p84[m->sub.cur] = 0;
    s->p78[m->sub.cur] = 0x7F;
    s->p7C[m->sub.cur] = 1;
    self->a4[self->mgr->sub.cur] = a;
    self->a8[self->mgr->sub.cur] = b;
    sSnd4170Mgr* m3 = *self->p118;
    sSnd4170Sub* s3 = &m3->sub;
    s3->vals[m3->sub.cur] = c;
    s3->ch[m3->sub.cur].vol = (s3->vals[s3->cur] < 0x7F && s3->vals[s3->cur] < 0) ? 0 : (s3->vals[s3->cur] < 0x7F ? (unsigned char)s3->vals[s3->cur] : 0x7F);
    sSnd4170Mgr** pp = self->p118;
    int r = (int)cSSXAudio_GetCurrAppliedVolumePtr(self, 6, 0);
    (*pp)->sub.p3C[(*pp)->sub.cur] = r;
    {
        sSnd4170Mgr* m2 = *self->p118;
        m2->sub.tgt[m2->sub.cur] = (char*)obj + 0x110;
    }
    {
        sSnd4170Mgr** pq = self->p118;
        int q = cSSXAudio_GetClosestCamera1(self, obj);
        (*pq)->sub.p64[(*pq)->sub.cur] = q;
    }
    if (flag) {
        (*self->p118)->sub.p80[(*self->p118)->sub.cur] = 1;
        (*self->p118)->sub.p84[(*self->p118)->sub.cur] = *(int*)((char*)obj + 0x870);
    }
    return cBankSys_SFX_End((cBankSys*)self);
}
#else
// The host form: the inlined SFX_Begin through cSSXAudio's cBankSys, then the play-option setters through its
// cStreamSys (both reach the one shared cBankManager).
static inline int snd4170Add(cSSXAudio* self, cRider* rider, int bankNum, int patchNum, int volume, int twoPlayer)
{
    cBankSys& bankSys = *self;
    cBankManager& m = bankSys;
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
    self->mBank[self->cBankSys::mInst] = bankNum;
    self->mPatch[self->cBankSys::mInst] = patchNum;
    cStreamSys& streamSys = *self;
    cBankManager& opts = streamSys;
    opts.mBaseVol[opts.mInst] = volume;
    int baseVol = opts.mBaseVol[opts.mInst];
    opts.mCurrent[opts.mInst].vol = baseVol < 0 ? 0 : (baseVol < 0x7F ? baseVol : 0x7F);
    opts.mVolControl[opts.mInst] = self->GetCurrAppliedVolumePtr(6, 0);
    opts.mPosition[opts.mInst] = &rider->mPosition;
    opts.mViewport[opts.mInst] = cSSXAudio_GetClosestCamera1(self, rider);
    if (twoPlayer) {
        opts.mTwoPlayerPan[opts.mInst] = 1;
        opts.mTwoPlayerSide[opts.mInst] = rider->mViewIndex;
    }
    return self->SFX_End();
}
#endif /* RETAIL_VTABLES */

static inline int clampVol_4170(int v, int lo, int hi)
{
    bool belowHi = v < hi;
    if (belowHi && v < lo) {
        return lo;
    }
    if (belowHi) {
        return v;
    }
    FM_BARRIER(); // FAKEMATCH: see cSSXAudio_Lift
    return hi;
}

/**
 * Plays the lift-off sound when the listener's rider leaves the ground, then runs LiftWithAirTime().
 *
 * The volume follows mAudioSpeed (64-127); the previous lift voice is stopped first, and the patch depends on
 * the
 * surface (bank 10, surface * 8 + 2). In an online game a local human's voice is tied to its view.
 *
 * @param obj  the rider
 */
// FAKEMATCH: per-function volatile view (`volatile int cur` in sSnd4170Sub) plus FM_BARRIER() before clampVol_4170's
// `return hi` (stops jump1 turning the second belowHi test into a movn; retail keeps the branch); plain form 90.49%
// (99.07% with the volatile view alone).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" void cSSXAudio_Lift(cSSXAudio* self, cRider* obj)
{
    int idx = -1;
    if (cSSXAudio_ReplayMode(self) != 0) {
        idx = 0;
    } else {
        bool ok = obj->mIsHuman && obj->mIsLocal;
        if (ok) {
            idx = obj->mViewIndex;
        }
    }
    if (cSSXAudio_GetFocusRider(self, idx) == (int)obj) {
        int volume = clampVol_4170((int)(obj->mAudioSpeed * 127.0f), 0x40, 0x7F);
        SNDSYS_entercritical();
        int soundFinished = SNDover(self->mCharLiftHandle) != 0;
        SNDSYS_leavecritical();
        if (!soundFinished) {
            self->BANKMONITOR_StopHandle(self->mCharLiftHandle, 1, 0.0f);
        }
        int flag = 0;
        bool ok2 = obj->mIsHuman && obj->mIsLocal;
        if (ok2) {
            cBE_getInterface_Fv(cBE_getBE(), 0);
            if (cBENewRaceInterface_newRace.cGamePath == 2) {
                flag = cSSXAudio_ReplayMode(self) == 0;
            }
        }
        int surface = cSSXAudio_Surface(self, (int)obj);
        int patch = surface * 8 + 2;
        self->mCharLiftHandle = snd4170Add(self, obj, 10, patch, volume, flag);
    }
    cSSXAudio_LiftWithAirTime_4170(self, (char*)obj);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_LiftWithAirTime);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_SetNeedLift(cSSXAudio* self, int i, bool v);
extern "C" void cSSXAudio_SpeakBigAir(cSSXAudio* self, cRider* rider);
extern "C" void cCrowdSys_RequestAnticipation(cCrowdSys* self, int i);


/**
 * Handles the air-time side of a lift-off, from the rider's air predictor.
 *
 * Unless the predictor is in state kSS_SimDone or kSS_SimCheckObjectsDone, it only calls cSSXAudio_SetNeedLift(.., 1).
 * Otherwise it calls cSSXAudio_SetNeedLift(.., 0) and cSSXAudio_SpeakBigAir(); for the listener's rider with more than 2 s of
 * predicted air time it also calls cCrowdSys_RequestAnticipation(), probably a crowd reaction.
 *
 * @param rider  the rider
 */
void cSSXAudio::LiftWithAirTime(cRider* rider)
{
    int simState = rider->mAirPredictor->SimState;
    int ok = simState == cAirPredictor::kSS_SimDone || simState == cAirPredictor::kSS_SimCheckObjectsDone;
    if (!ok) {
        SetNeedLift(rider->getAIIndex(), true);
        return;
    }
    int idx = -1;
    {
        SetNeedLift(rider->getAIIndex(), false);
    }
    float x = rider->mAirPredictor->TotalAirTime;
    this->SpeakBigAir((cRider*)(((char*)rider)));
    if (ReplayMode() != 0) {
        idx = 0;
    } else {
        int ok2 = rider->mIsHuman != 0 && rider->mIsLocal != 0;
        if (ok2) {
            idx = rider->mViewIndex;
        }
    }
    if (GetFocusRider(idx) == rider && x > 2.0f) {
        ((cCrowdSys*)this)->RequestAnticipation(idx);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateLift);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Runs LiftWithAirTime() for each rider flagged in mNeedLift, clearing the flags of riders that do not exist.
 */
void cSSXAudio::UpdateLift()
{
    cSSXAudio* audio = this;
    for (int i = 0; i < 6; i++) {
        if (audio->mNeedLift[i] != 0 && i < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated) {
            char* rider = (char*)((cAI*)cAudioInterface_getAI())->Riders[i];
            if (rider != 0) {
                LiftWithAirTime((cRider*)rider);
                continue;
            }
        }
        audio->mNeedLift[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetNeedLift);
#ifdef SKIP_ASM
/**
 * Returns mNeedLift[i] for a rider index below 6, else 0.
 *
 * Nothing calls it directly; cSSXAudio_SetNeedLift sets the flags and cSSXAudio_ResetLift clears them.
 *
 * @param i  the rider index
 * @return the flag, or 0 for an index of 6 or more
 */
int cSSXAudio::GetNeedLift(int i)
{
    if (i < 6) {
        return mNeedLift[i];
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SetNeedLift);
#ifdef SKIP_ASM
/**
 * Sets mNeedLift[i] for a rider index below 6; larger indexes are ignored.
 *
 * cSSXAudio_LiftWithAirTime calls it with the rider's AI index and 1 or 0.
 *
 * @param i  the rider index
 * @param needLift  the new flag
 */
void cSSXAudio::SetNeedLift(int i, bool needLift)
{
    if (i < 6) {
        mNeedLift[i] = needLift;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ResetLift);
#ifdef SKIP_ASM
/**
 * Clears the six mNeedLift flags.
 */
void cSSXAudio::ResetLift()
{
    int i;
    for (i = 5; i >= 0; i--) {
        mNeedLift[i] = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Land);
#ifdef SKIP_ASM
extern "C" void cCrowdSys_CancelAnticipation(cCrowdSys* self, int i);
extern "C" void cCrowdSys_PlayTrickCheer(cCrowdSys* self, int level, int i);

/**
 * Plays a rider's landing sound and the crowd's reaction to it.
 *
 * When the rider is the focus rider of its view (cSSXAudio_GetFocusRider with view 0 when replaying, mViewIndex for a
 * local human, else -1) the crowd reacts through cCrowdSys_CancelAnticipation (nothing gained) or cCrowdSys_PlayTrickCheer at level 0, 1 or 2
 * (gain below 0.25, below 0.65, above). Computer and non-local riders farther than 100 units from the camera
 * (cSSXAudio_CameraInRange) play nothing more. The volume comes from the landing curve cSSXAudio::landVolumeCurve
 * (AudioTable_evaluate) applied to the rider's +0x770, clamped to 0..127.
 *
 * A previous landing still playing (handle at +0x5FB8) is stopped. Then a play-option level is pushed with defaults
 * (the inlined SFX_Begin) for bank 10 and patch cSSXAudio_Surface's surface class * 8 + 1 for a local human, + 5
 * otherwise; the level gets the volume, the volume-control pointer cSSXAudio_GetCurrAppliedVolumePtr(this, 6, 0), a 3D
 * distance of 30 (cSndPlayOpts_OPTS_Radius), the rider's mPosition to follow, the listening view from
 * cSSXAudio_GetClosestCamera1, and, for a local human when newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not
 * replaying, its own viewport. cBankSys_SFX_End starts it and the new handle is stored at +0x5FB8.
 *
 * @param rider          the rider that landed (On Tour Rider)
 * @param powerupGained  power gained by the landing (On Tour PowerupGained); drives the crowd reaction
 */
void cSSXAudio::Land(cRider* rider, float powerupGained)
{
    cSSXAudio* self = this;
    int idx = -1;
    if (self->ReplayMode() != 0) {
        idx = 0;
    } else {
        int ok = rider->mIsHuman != 0 && rider->mIsLocal != 0;
        if (ok) {
            idx = rider->mViewIndex;
        }
    }
    if (self->GetFocusRider(idx) == rider) {
        if (powerupGained <= 0.0f) {
            ((cCrowdSys*)self)->CancelAnticipation(idx);
        } else if (powerupGained < 0.25f) {
            ((cCrowdSys*)self)->PlayTrickCheer(0, idx);
        } else if (powerupGained < 0.65f) {
            ((cCrowdSys*)self)->PlayTrickCheer(1, idx);
        } else {
            ((cCrowdSys*)self)->PlayTrickCheer(2, idx);
        }
    }
    if (rider->isComputer() != 0 || rider->mIsLocal == 0) {
        if (self->CameraInRange(*rider->getPosition(), 100.0f) < 0) {
            return;
        }
    }
    AudioTable landCurve = cSSXAudio::landVolumeCurve;
    int vol = (int)landCurve.evaluate(rider->LastLandSpeed);
    if (vol > 127) {
        vol = 127;
    }
    if (vol < 0) {
        vol = 0;
    }
    int patchNum;
    int local = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (local) {
        patchNum = self->Surface(rider) * 8 + 1;
    } else {
        patchNum = self->Surface(rider) * 8 + 5;
    }
    SNDSYS_entercritical();
    int soundFinished = SNDover(self->mCharLandHandle) != 0;
    SNDSYS_leavecritical();
    if (!soundFinished) {
        BANKMONITOR_StopHandle(self->mCharLandHandle, 1, 0.0f);
    }
    int flag = 0;
    int ok3 = rider->mIsHuman != 0 && rider->mIsLocal != 0;
    if (ok3) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(self) == 0;
        }
    }
    int bank = 10;
    cBankManager& bankMgr = *(cBankSys*)self;
    cBankMonitor& monitor = bankMgr;
    bankMgr.mInst++;
    monitor.mCurrent[bankMgr.mInst] = bankMgr.mDefault;
    bankMgr.mPosition[bankMgr.mInst] = 0;
    monitor.mPosStatic[bankMgr.mInst] = 0;
    monitor.mBaseVol[bankMgr.mInst] = monitor.mCurrent[bankMgr.mInst].vol;
    monitor.mVolControl[bankMgr.mInst] = 0;
    monitor.mCallback[bankMgr.mInst] = 0;
    monitor.mPtr[bankMgr.mInst] = 0;
    monitor.mViewport[bankMgr.mInst] = 0;
    monitor.mVanish[bankMgr.mInst] = 0;
    monitor.mRadius[bankMgr.mInst] = 0;
    monitor.mDelay[bankMgr.mInst].mCount = 0;
    monitor.mDelay[bankMgr.mInst].mTime = 100;
    monitor.mDelay[bankMgr.mInst].mFeedback = 90;
    monitor.mDelay[bankMgr.mInst].mLevel = 50;
    monitor.mExternalVol[bankMgr.mInst] = 0;
    monitor.mTwoPlayerPan[bankMgr.mInst] = 0;
    monitor.mTwoPlayerSide[bankMgr.mInst] = 0;
    monitor.mMapToMaxVol[bankMgr.mInst] = 0x7F;
    monitor.mCloseOnEnd[bankMgr.mInst] = 1;
    self->mBank[this->cBankSys::mInst] = bank;
    self->mPatch[this->cBankSys::mInst] = patchNum;
    cBankManager& bankMgrVol = *self;
    cBankMonitor& volMonitor = bankMgrVol;
    volMonitor.mBaseVol[bankMgrVol.mInst] = vol;
    volMonitor.mCurrent[bankMgrVol.mInst].vol
            = (volMonitor.mBaseVol[volMonitor.mInst] < 0x7F && volMonitor.mBaseVol[volMonitor.mInst] < 0) ? 0
            : (volMonitor.mBaseVol[volMonitor.mInst] < 0x7F ? (unsigned char)volMonitor.mBaseVol[volMonitor.mInst]
            : 0x7F);
    cStreamSys& pp = *self;
    float* volumePtr = (float*)self->GetCurrAppliedVolumePtr(6, 0);
    pp.mVolControl[pp.mInst] = volumePtr;
    OPTS_Radius(30.0f, -1.0f);
    {
        cBankManager& bankMgrPos = *self;
        bankMgrPos.mPosition[bankMgrPos.mInst] = &rider->mPosition;
    }
    {
        cStreamSys& pq = *self;
        int viewport = self->GetClosestCamera1(rider);
        pq.mViewport[pq.mInst] = viewport;
    }
    if (flag) {
        mTwoPlayerPan[
                mInst] = 1;
        mTwoPlayerSide[
                mInst] = rider->mViewIndex;
    }
    self->mCharLandHandle = ((cBankSys*)self)->SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayPauseSound);
#ifdef SKIP_ASM
/**
 * Plays bank 0, patch 0 as a 2D sound through virtual slot 1 of cSSXAudio_vtbl (cSSXAudio_SFX_Play2D).
 *
 * Called with the audio system when the pause menu opens, right after cSSXAudio_PauseAudio.
 *
 * @return the voice handle from the virtual call
 */
int cSSXAudio::PlayPauseSound()
{
    return SFX_Play2D(0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_MenuSound);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Plays a front-end menu sound.
 *
 * The cue (eMenuSoundType) maps to a patch: FEChallenge -> 0x10, FEMail -> 0x11, FEForward / IGForward -> 3, FEBack /
 * IGBack -> 4, FELeftRight / IGLeftRight -> 2, FEUpDown / IGUpDown -> 1, FEError / IGError -> 0xD, IGOverlayPopup ->
 * 0x12, SnowSwoosh -> 7; FEScrollText, FESelectText and unknown cues play nothing (kNoMenuSoundID). The patch is
 * started through virtual slot 1 of the object at this+0xC with (0, patch).
 *
 * @param cue  the menu sound type (On Tour eMenuSoundType type)
 */
void cSSXAudio::MenuSound(eMenuSoundType cue)
{
    int id = kNoMenuSoundID;
    switch (cue) {
    case keMenuSoundType_FEScrollText: case keMenuSoundType_FESelectText:
        id = kNoMenuSoundID;
        break;
    case keMenuSoundType_FEChallenge:
        id = 0x10;
        break;
    case keMenuSoundType_FEMail:
        id = 17;
        break;
    case keMenuSoundType_FEForward: case keMenuSoundType_IGForward:
        id = 3;
        break;
    case keMenuSoundType_FEBack: case keMenuSoundType_IGBack:
        id = 4;
        break;
    case keMenuSoundType_FELeftRight: case keMenuSoundType_IGLeftRight:
        id = 2;
        break;
    case keMenuSoundType_FEUpDown: case keMenuSoundType_IGUpDown:
        id = 1;
        break;
    case keMenuSoundType_FEError: case keMenuSoundType_IGError:
        id = 13;
        break;
    case keMenuSoundType_IGOverlayPopup:
        id = 18;
        break;
    case keMenuSoundType_SnowSwoosh:
        id = 7;
        break;
    }
    if (id != kNoMenuSoundID) {
        SFX_Play2D(0, id);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryExists);
#ifdef SKIP_ASM
static inline int ring5028Count(cSSXAudio* s)
{
    return (s->mPlayHistory.Head - s->mPlayHistory.Tail + s->mPlayHistory.ArraySize) % s->mPlayHistory.ArraySize;
}
static inline int ring5028Empty(cSSXAudio* s)
{
    return s->mPlayHistory.Head == s->mPlayHistory.Tail;
}
static inline int ring5028Get(cSSXAudio* s, int i)
{
    if (ring5028Empty(s) || i >= ring5028Count(s)) return -1;
    cCircBuffer* r = &s->mPlayHistory;
    return r->Array[(s->mPlayHistory.Tail + i) % s->mPlayHistory.ArraySize];
}

/**
 * Tells whether the play history holds a sound for an event that is still playing.
 *
 * The history (mPlayHistory) is a FIFO of 5-int records: event, voice handle, time, looping, hull. A record
 * with
 * handle 0 counts as playing.
 *
 * @param Ptr  event key: an instance pointer or a small event ID
 * @param Hull  collision hull (0 for most events)
 * @return true when a matching record is found, otherwise false
 */
bool cSSXAudio::PlayHistoryExists(int Ptr, int Hull)
{
    cSSXAudio* self = this;
    int n = ring5028Count(self);
    for (int i = 0; i < n; i += 5) {
        int x = ring5028Get(self, i);
        int y = ring5028Get(self, i + 4);
        if (Ptr == x && Hull == y) {
            int handle = ring5028Get(self, i + 1);
            if (handle != 0 &&
                BANKMONITOR_GetHandle(handle, 1) == 0) continue;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryUpdate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (helpers renamed for this function)
static inline int sndRingCount_5208(cSSXAudio* s)
{
    return (s->mPlayHistory.Head - s->mPlayHistory.Tail + s->mPlayHistory.ArraySize) % s->mPlayHistory.ArraySize;
}
static inline int sndRingEmpty_5208(cSSXAudio* s)
{
    return s->mPlayHistory.Head == s->mPlayHistory.Tail;
}
static inline int sndRingFull_5208(cSSXAudio* s)
{
    return (s->mPlayHistory.Head + 1) % s->mPlayHistory.ArraySize == s->mPlayHistory.Tail;
}
static inline int sndRingPop_5208(cSSXAudio* s)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (sndRingEmpty_5208(s)) return -1;
    int v = r->Array[r->Tail];
    if (++s->mPlayHistory.Tail >= s->mPlayHistory.ArraySize) s->mPlayHistory.Tail = 0;
    return v;
}
static inline void sndRingPush_5208(cSSXAudio* s, int v)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (sndRingFull_5208(s)) return;
    r->Array[r->Head] = v;
    if (++s->mPlayHistory.Head >= s->mPlayHistory.ArraySize) s->mPlayHistory.Head = 0;
}

/**
 * Ages the play history: drops records whose sound has ended or whose time has passed, stopping looping ones.
 *
 * Walks mPlayHistory once, popping each 5-word record (event key, voice handle, time, looping flag, hull). A record
 * with a negative handle, or with a nonzero handle the bank monitor no longer has (cBankMonitor_BANKMONITOR_GetHandle,
 * type 1), is dropped. A record whose time is still ahead of the bank clock (the bank monitor's mCounter) or is
 * kPlayHistoryNoTimeout goes back into the queue; any other is dropped, its voice stopped first
 * (cBankMonitor_BANKMONITOR_StopHandle, type 1, no fade) when the looping flag is set. Called by cSSXAudio_Update.
 *
 */
void cSSXAudio::PlayHistoryUpdate()
{
    cSSXAudio* self = this;
    int n = sndRingCount_5208(self) / 5;
    for (int i = 0; i < n; i++) {
        int eventId = sndRingPop_5208(self);
        int handle = sndRingPop_5208(self);
        int fireTime = sndRingPop_5208(self);
        int stop = sndRingPop_5208(self);
        int idx = sndRingPop_5208(self);
        if (handle < 0) continue;
        if (handle != 0 && BANKMONITOR_GetHandle(handle, 1) == 0) continue;
        cBankManager& mgr = *self;
        cBankMonitor& bank = mgr;
        if (mgr.mCounter < fireTime) {
            sndRingPush_5208(self, eventId);
            sndRingPush_5208(self, handle);
            sndRingPush_5208(self, fireTime);
            sndRingPush_5208(self, stop);
            sndRingPush_5208(self, idx);
        } else if (fireTime == kPlayHistoryNoTimeout) {
            sndRingPush_5208(self, eventId);
            sndRingPush_5208(self, handle);
            sndRingPush_5208(self, fireTime);
            sndRingPush_5208(self, stop);
            sndRingPush_5208(self, idx);
        } else if (stop != 0) {
            bank.BANKMONITOR_StopHandle(handle, 1, 0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryAdd);
#ifdef SKIP_ASM
static inline int ring5628Full(cSSXAudio* s)
{
    return (s->mPlayHistory.Head + 1) % s->mPlayHistory.ArraySize == s->mPlayHistory.Tail;
}
static inline int ring5628Pop(cSSXAudio* s)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5028Empty(s)) return -1;
    int v = r->Array[r->Tail];
    if (++s->mPlayHistory.Tail >= s->mPlayHistory.ArraySize) s->mPlayHistory.Tail = 0;
    return v;
}
static inline void ring5628Push(cSSXAudio* s, int v)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5628Full(s)) return;
    r->Array[r->Head] = v;
    if (++s->mPlayHistory.Head >= s->mPlayHistory.ArraySize) s->mPlayHistory.Head = 0;
}

/**
 * Adds a record to the play history, dropping (and stopping) the oldest record when the history is full.
 *
 * @param vself  the audio system
 * @param evt  event key: an instance pointer or a small event ID
 * @param Handle  the voice handle
 * @param Time  time stamp stored with the record (callers pass the bank clock plus a hold time)
 * @param Looping  looping flag
 * @param idx  collision hull (On Tour Hull)
 */
// PORT: the event pointer is stored in an int ring slot.
void cSSXAudio::PlayHistoryAdd(void* evt, int Handle, int Time, int Looping, int idx)
{
    // ORIGINAL-PTR: On Tour's DWARF declares cSSXAudio::PlayHistoryAdd(int Ptr, int Handle, int Time, int Looping,
    // int Hull) and its play history is a cCircBuffer of ints (int* Array): EA stored the pointer as an int.

    cSSXAudio* self = this;
    if (ring5628Full(self)) {
        ring5628Pop(self);
        BANKMONITOR_StopHandle(ring5628Pop(self), 1, 0.0f);
        ring5628Pop(self);
        ring5628Pop(self);
        ring5628Pop(self);
    }
    ring5628Push(self, (int)evt);
    ring5628Push(self, Handle);
    ring5628Push(self, Time);
    ring5628Push(self, Looping);
    ring5628Push(self, idx);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryUpdateTime);
#ifdef SKIP_ASM
static inline int ring5950Full(cSSXAudio* s)
{
    return (s->mPlayHistory.Head + 1) % s->mPlayHistory.ArraySize == s->mPlayHistory.Tail;
}
static inline int ring5950Pop(cSSXAudio* s)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5028Empty(s)) return -1;
    int v = r->Array[r->Tail];
    if (++s->mPlayHistory.Tail >= s->mPlayHistory.ArraySize) s->mPlayHistory.Tail = 0;
    return v;
}
static inline void ring5950Push(cSSXAudio* s, int v)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5950Full(s)) return;
    r->Array[r->Head] = v;
    if (++s->mPlayHistory.Head >= s->mPlayHistory.ArraySize) s->mPlayHistory.Head = 0;
}

/**
 * Changes the time stamp of the play-history records for an event and hull.
 *
 * The loop runs once per int rather than once per record, so it cycles the whole FIFO five times; the result
 * is
 * the same.
 *
 * @param evt  event key to look for (On Tour SearchPtr)
 * @param NewTime  new time stamp
 * @param idx  collision hull to look for (On Tour SearchHull)
 */
void cSSXAudio::PlayHistoryUpdateTime(int evt, int NewTime, int idx)
{
    cSSXAudio* self = this;
    int n = ring5028Count(self);
    for (int i = 0; i < n; i++) {
        int histPtr = ring5950Pop(self);
        int handle = ring5950Pop(self);
        int time = ring5950Pop(self);
        int looping = ring5950Pop(self);
        int hull = ring5950Pop(self);
        if (evt == histPtr && idx == hull) time = NewTime;
        ring5950Push(self, histPtr);
        ring5950Push(self, handle);
        ring5950Push(self, time);
        ring5950Push(self, looping);
        ring5950Push(self, hull);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayHistoryTimeout);
#ifdef SKIP_ASM
static inline int ring5CC8Full(cSSXAudio* s)
{
    return (s->mPlayHistory.Head + 1) % s->mPlayHistory.ArraySize == s->mPlayHistory.Tail;
}
static inline int ring5CC8Pop(cSSXAudio* s)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5028Empty(s)) return -1;
    int v = r->Array[r->Tail];
    if (++s->mPlayHistory.Tail >= s->mPlayHistory.ArraySize) s->mPlayHistory.Tail = 0;
    return v;
}
static inline void ring5CC8Push(cSSXAudio* s, int v)
{
    cCircBuffer* r = &s->mPlayHistory;
    if (ring5CC8Full(s)) return;
    r->Array[r->Head] = v;
    if (++s->mPlayHistory.Head >= s->mPlayHistory.ArraySize) s->mPlayHistory.Head = 0;
}

/**
 * Removes every play-history record for an event key, stopping its voice first when the record is looping.
 *
 * Pops each 5-word record of mPlayHistory: one whose event key is @p evt is dropped, after
 * cBankMonitor_BANKMONITOR_StopHandle (type 1, no fade) on its handle when its looping flag is set; the others go back
 * into the queue. Likely bug: the loop count is the number of words in the queue, not of records (cSSXAudio_PlayHistoryUpdate divides
 * by 5), so it cycles the queue five times; the outcome is the same. Nothing calls it directly.
 *
 * @param evt  the event key (an instance pointer or event id)
 */
void cSSXAudio::PlayHistoryTimeout(int evt)
{
    cSSXAudio* self = this;
    int n = ring5028Count(self);
    for (int i = 0; i < n; i++) {
        int eventId = ring5CC8Pop(self);
        int handle = ring5CC8Pop(self);
        int fireTime = ring5CC8Pop(self);
        int stop = ring5CC8Pop(self);
        int idx = ring5CC8Pop(self);
        if (evt == eventId) {
            if (stop != 0) {
                BANKMONITOR_StopHandle(handle, 1, 0.0f);
            }
        } else {
            ring5CC8Push(self, eventId);
            ring5CC8Push(self, handle);
            ring5CC8Push(self, fireTime);
            ring5CC8Push(self, stop);
            ring5CC8Push(self, idx);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CollisionSound);
#ifdef SKIP_ASM
// cSSXAudio_PlayHistoryExists takes the event pointer here (the unit declares (void*, int, int) later).
bool cSSXAudio_PlayHistoryExists_p(void* self, void* evt, int idx) __asm__("cSSXAudio_PlayHistoryExists");
extern "C" int cWorldTriggerManager_HandleCollision(void* mgr, void* evt, int id, void* rider, int vol);


/**
 * Plays the collision sound of a world instance a rider has hit, scaled by the rider's speed.
 *
 * Only for instances with collision sound data (m_pInstanceAudio), near a listener and not already playing for that
 * hull.
 * The sound ID is the hull's entry (or the first), played through the world trigger manager; the record is
 * kept
 * in the play history for 1000 ticks.
 *
 * @param rider  the rider
 * @param evt  the instance hit (On Tour tInstanceRecord* pInst)
 * @param idx  collision hull
 */
void cSSXAudio::CollisionSound(cRider* rider, tInstanceRecord* evt, int idx)
{
    if (evt->m_pInstanceAudio == 0) return;
    if (CameraInRange(*rider->getPosition(), 100.0f) < 0) return;
    if (cSSXAudio_PlayHistoryExists_p(this, evt, idx) != 0) return;
    t4Vector* hitVel = (t4Vector*)rider->getVelocity();
    int volume = (int)AudioTable::evaluateByIndex(0, Vec4LengthGpr(*hitVel));
    if (volume > 127) volume = 127;
    if (volume < 0) volume = 0;
    int* tbl = *(int**)((char*)evt->m_pInstanceAudio + 0x10);
    if (idx >= tbl[0]) idx = 0;
    int* ids = tbl + 2;
    int* trigger = ids;
    if (ids[idx] != 0) trigger = &ids[idx];
    int handle = cWorldTriggerManager_HandleCollision(gWorldTriggerManager, evt, *trigger, ((char*)rider), volume);
    if (handle < 0) return;
    PlayHistoryAdd(evt, handle,
                             mCounter + 1000, 0, idx);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Wipeout);
#ifdef SKIP_ASM
extern "C" void cCrowdSys_PlayFallCheer(cCrowdSys* self, int a1, int i);

/**
 * Makes the crowd react to a rider's wipeout by the size of its boost loss, then calls func_0028F108.
 *
 * The view is 0 when replaying, the rider's viewport (+0x870) for a local human, else -1; nothing happens unless the
 * rider is that view's focus rider (cSSXAudio_GetFocusRider). With |@p intensity| at 0 or below the crowd gets
 * cCrowdSys_CancelAnticipation, else cCrowdSys_PlayFallCheer with level 0 (below 0.25), 1 (below 0.65) or 2. Then func_0028F108(rider).
 * cRider_flagEventWipeout calls it with the boost from cRiderMetrix_evWipeout.
 *
 * @param rider  the rider
 * @param intensity  the boost change from cRiderMetrix_evWipeout
 */
void cSSXAudio::Wipeout(cRider* rider, float intensity)
{
    int idx = -1;
    if (ReplayMode() != 0) {
        idx = 0;
    } else {
        int ok = rider->mIsHuman != 0 && rider->mIsLocal != 0;
        if (PC_HOOK_HANDLED(snd_player, (struct cRider*)rider, __func__)) // PC: spectating, the watched rider's
            ok = !ok;
        if (ok) {
            idx = rider->mViewIndex;
            PC_HOOK(snd_player_view, (struct cRider*)rider, &idx); // PC: spectating, the watched rider's view (pc/net)
        }
    }
    cRider* focus = GetFocusRider(idx);
    PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
    if (focus != rider) {
        return;
    }
    float magnitude = AbsF(intensity);
    if (magnitude <= 0.0f) {
        ((cCrowdSys*)this)->CancelAnticipation(idx);
    } else if (magnitude < 0.25f) {
        ((cCrowdSys*)this)->PlayFallCheer(0, idx);
    } else if (magnitude < 0.65f) {
        ((cCrowdSys*)this)->PlayFallCheer(1, idx);
    } else {
        ((cCrowdSys*)this)->PlayFallCheer(2, idx);
    }
    func_0028F108(this, ((char*)rider));
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutStart);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * No code references it; it sits between cSSXAudio_Wipeout and cSSXAudio_WipeoutHit.
 */
void cSSXAudio::WipeoutStart() {

}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutHit);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
static inline void OPTS_Callback(cBankManager& m, tSndCallback cb)
{
    cBankMonitor& s = m;
    s.mCallback[m.mInst] = cb;
}

// The shared cBankManager reached through cSSXAudio's cBankSys (its virtual-base pointer at 0x0 on the PS2), as the
// inlined SFX_Begin reaches it.
static inline cBankManager& bankSysManager(cBankSys* bankSys)
{
    return *bankSys;
}

// The shared cBankManager reached through cSSXAudio's cStreamSys (cMusicSys's virtual-base pointer at 0x118, then
// cStreamSys's own, on the PS2), as the play-option setters after SFX_Begin reach it.
static inline cBankManager& streamBankManager(cSSXAudio& audio)
{
    cStreamSys& streamSys = audio;
    return streamSys;
}

// Callees declared by several functions below.
extern "C" {

}

static inline void optsVol_6310(struct cBankManager* m, int v)
{
    cBankMonitor& o = *m;
    o.mBaseVol[m->mInst] = v;
    o.mCurrent[m->mInst].vol = SND_MAX(0, SND_MIN(o.mBaseVol[o.mInst], 0x7F));
}

static inline void sfxBegin_6310(cSSXAudio* self, int a, int b)
{
    cBankManager* m = &bankSysManager(self);
    cBankMonitor& s = *m;
    m->mInst++;
    s.mCurrent[m->mInst] = m->mDefault;
    m->mPosition[m->mInst] = 0;
    s.mPosStatic[m->mInst] = 0;
    s.mBaseVol[m->mInst] = s.mCurrent[m->mInst].vol;
    s.mVolControl[m->mInst] = 0;
    s.mCallback[m->mInst] = 0;
    s.mPtr[m->mInst] = 0;
    s.mViewport[m->mInst] = 0;
    s.mVanish[m->mInst] = 0;
    s.mRadius[m->mInst] = 0;
    s.mDelay[m->mInst].mCount = 0;
    s.mDelay[m->mInst].mTime = 100;
    s.mDelay[m->mInst].mFeedback = 90;
    s.mDelay[m->mInst].mLevel = 50;
    s.mExternalVol[m->mInst] = 0;
    s.mTwoPlayerPan[m->mInst] = 0;
    s.mTwoPlayerSide[m->mInst] = 0;
    s.mMapToMaxVol[m->mInst] = 0x7F;
    s.mCloseOnEnd[m->mInst] = 1;
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
}

/**
 * Plays a rider's wipeout impact sound: bank 10 patch 9 in states 2 and 3, else a random bank-0 patch from 48.
 *
 * Computer and non-local riders (isComputer, or mIsLocal clear) farther than 100 units from every camera
 * (cSSXAudio_CameraInRange) play nothing. The volume is curve cSSXAudio::wipeoutVolumeCurve at the rider's
 * LastLandSpeed, clamped to 0..127. When the rider's mSurfaceType is eST_Snow_Powder or eST_Snow_DeepPowder the sound
 * is bank 10, patch 9; otherwise bank 0, patch 48 + (cSoundSys_SndRand & 0x7FFF) * 3 / 0x7FFF. Opens a play-option
 * level (the inlined SFX_Begin) with that volume, volume control cSSXAudio_GetCurrAppliedVolumePtr(5, 0), the rider's
 * mPosition to follow and the listening view (cSSXAudio_GetClosestCamera1), plus the rider's mViewIndex for a local
 * human when newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not replaying. cBankSys_SFX_End plays it; the handle is
 * not kept.
 *
 * Likely bug: a random value of 0x7FFF gives offset 3, patch 51, which is the wipeout-slide sound of cSSXAudio_WipeoutSlideStart.
 * Called by cRider_flagEventWipeout.
 *
 * @param obj  the rider
 */
void cSSXAudio::WipeoutHit(cRider* obj)
{
    if (obj->isComputer() || obj->mIsLocal == 0) {
        if (CameraInRange(*obj->getPosition(), 100.0f) < 0) {
            return;
        }
    }
    struct AudioTable curve = cSSXAudio::wipeoutVolumeCurve;
    int vol = (int)curve.evaluate(obj->LastLandSpeed);
    int bankNum = 0;
    int patchNum;
    if (vol > 0x7F) {
        vol = 0x7F;
    }
    if (vol < 0) {
        vol = 0;
    }
    int st = obj->mSurfaceType;
    if (st == eST_Snow_Powder)
        goto state23;
    if (st == eST_Snow_DeepPowder) {
state23:
        bankNum = 10;
        patchNum = 9;
    } else {
        cSoundSys& soundSys = streamBankManager(*this);
        patchNum = ((unsigned int)soundSys.SndRand() & 0x7FFF) * 3 / 0x7FFF + 0x30;
    }
    int flag = 0;
    int ok = obj->mIsHuman && obj->mIsLocal;
    if (ok) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(this) == 0;
        }
    }
    sfxBegin_6310(this, bankNum, patchNum);
    optsVol_6310(&streamBankManager(*this), vol);
    cStreamSys* pp = this;
    float* volumeControl = (float*)GetCurrAppliedVolumePtr(5, 0);
    pp->mVolControl[pp->mInst] = volumeControl;
    {
        cBankManager* optsManager = &streamBankManager(*this);
        optsManager->mPosition[optsManager->mInst] = &obj->mPosition;
    }
    {
        cStreamSys* pq = this;
        int listenerView = GetClosestCamera1(obj);
        pq->mViewport[pq->mInst] = listenerView;
    }
    if (flag) {
        streamBankManager(*this).mTwoPlayerPan[streamBankManager(*this).mInst] = 1;
        streamBankManager(*this).mTwoPlayerSide[streamBankManager(*this).mInst] = obj->mViewIndex;
    }
    SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutSlideStart);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts (prototype class): the play-option stack; push = cur++ and copy def into mCurrent[cur]. The
// allocation tags of its ctor (sound/ps2soundman) name the arrays: ch = mCurrent, p34 = mPosStatic,
// vals = mBaseVol, p3C = mVolControl, p60 = mPtr, p64 = mViewport, p68 = mVanish, p6C = mRadius, p70 = mDelay,
// p74 = mExternalVol, p78 = mMapToMaxVol, p7C = mCloseOnEnd, p80 = mTwoPlayerPan, p84 = mTwoPlayerSide.
// cBankManager as this unit sees it: only its cSndPlayOpts part at 0x1D8 is used here.
// handle lists (tCrowdEventData::tCrowdEventData clears them; tCrowdEventData_GetRandomSample picks from one) and their timing floats.
extern "C" void* __15tCrowdEventData(tCrowdEventData* self);
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
// Callees declared by several functions below.

/**
 * Starts a wiping-out rider's slide loop (bank 0, patch 51) unless it is already playing.
 *
 * Does nothing while the slide handle (mWipeoutSlideHandle of @p wipeoutControl's rider) is 0 or more. Computer and
 * non-local riders farther than 100 units from every camera (cSSXAudio_CameraInRange) get nothing. The volume is curve
 * cSSXAudio::wipeoutVolumeCurve at the rider's LastLandSpeed, clamped to 0..127. The play-option level (the inlined
 * SFX_Begin) gets that volume, volume control cSSXAudio_GetCurrAppliedVolumePtr(5, 0), the rider's mPosition to
 * follow, the listening view (cSSXAudio_GetClosestCamera1), @p wipeoutControl as user data, the callback
 * cSSXAudio_HandleWipeoutSlide (empty), the +0x7C option cleared and, for a local human when the byte at
 * newRace.cGamePath is kGAMEPATH_MULTIPLAYER and not replaying, the rider's mViewIndex. cBankSys_SFX_End's handle goes
 * to the rider's mWipeoutSlideHandle; cSSXAudio_WipeoutSlideEnd stops it.
 *
 * The wipeout control calls it when the rider's animation category is 29 or 25.
 *
 * @param wipeoutControl  the wipeout control (a part of the rider)
 */
void cSSXAudio::WipeoutSlideStart(cWipeoutControl* wipeoutControl)
{
    if (wipeoutControl->mWipeoutSlideHandle >= 0) {
        return;
    }
    if (wipeoutControl->isComputer() || wipeoutControl->mIsLocal == 0) {
        if (CameraInRange(*wipeoutControl->getPosition(), 100.0f) < 0) {
            return;
        }
    }
    AudioTable curve = cSSXAudio::wipeoutVolumeCurve;
    int vol = (int)curve.evaluate(wipeoutControl->LastLandSpeed);
    int patchNum = 51;
    if (vol > 0x7F) {
        vol = 0x7F;
    }
    if (vol < 0) {
        vol = 0;
    }
    int flag = 0;
    bool ok = wipeoutControl->mIsHuman && wipeoutControl->mIsLocal;
    if (ok) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(this) == 0;
        }
    }
    cBankManager* bankManager = &bankSysManager(this);
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[this->cBankSys::mInst] = 0;
    mPatch[this->cBankSys::mInst] = patchNum;
    cBankManager* volumeManager = &streamBankManager(*this);
    cBankMonitor& volumeOpts = *volumeManager;
    volumeOpts.mBaseVol[volumeManager->mInst] = vol;
    volumeOpts.mCurrent[volumeManager->mInst].vol
            = (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F && volumeOpts.mBaseVol[volumeOpts.mInst] < 0) ? 0
            : (volumeOpts.mBaseVol[volumeOpts.mInst] < 0x7F ? (unsigned char)volumeOpts.mBaseVol[volumeOpts.mInst]
            : 0x7F);
    cStreamSys* pp = this;
    float* volumeControl = (float*)GetCurrAppliedVolumePtr(5, 0);
    pp->mVolControl[pp->mInst] = volumeControl;
    {
        cBankManager* optsManager = &streamBankManager(*this);
        optsManager->mPosition[optsManager->mInst] = &wipeoutControl->mPosition;
    }
    {
        cStreamSys* pq = this;
        int listenerView = GetClosestCamera1(wipeoutControl);
        pq->mViewport[pq->mInst] = listenerView;
    }
    {
        cBankManager* optsManager = &streamBankManager(*this);
        optsManager->mPtr[optsManager->mInst] = wipeoutControl;
    }
    ::OPTS_Callback(streamBankManager(*this), static_cast<tSndCallback>(&cSSXAudio::HandleWipeoutSlide));
    streamBankManager(*this).mCloseOnEnd[streamBankManager(*this).mInst] = 0;
    if (flag) {
        streamBankManager(*this).mTwoPlayerPan[streamBankManager(*this).mInst] = 1;
        streamBankManager(*this).mTwoPlayerSide[streamBankManager(*this).mInst]
                = wipeoutControl->mViewIndex;
    }
    wipeoutControl->mWipeoutSlideHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleWipeoutSlide);
#ifdef SKIP_ASM
/**
 * Does nothing: the bank monitor callback of the wipeout-slide loop (armed by cSSXAudio_WipeoutSlideStart).
 *
 * cSSXAudio_StopAllRiderSounds cancels monitors by this callback.
 */
void cSSXAudio::HandleWipeoutSlide(cBankMonitorInstance*, float)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutSlideEnd);
#ifdef SKIP_ASM
/**
 * Stops a rider's wipeout-slide loop with a 0.75 fade and clears its handle.
 *
 * When the rider's mWipeoutSlideHandle is 0 or more it calls cBankMonitor_BANKMONITOR_StopHandle (type 1, fade 0.75) on
 * the bank monitor of cAudioInterface_bxAudio(), not of @p self, and sets the handle to -1. Called by the wipeout
 * control with its rider, and by the audio code for rider 0 (cSSXAudio_HandleMusicEvent among others).
 *
 * @param obj  the rider
 */
void cSSXAudio::WipeoutSlideEnd(cRider* obj)
{
    if (obj->mWipeoutSlideHandle >= 0) {
        cAudioInterface_bxAudio()->BANKMONITOR_StopHandle(
            obj->mWipeoutSlideHandle, 1, 0.75f);
        obj->mWipeoutSlideHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutTumbleStart);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts (prototype class): the play-option stack; push = cur++ and copy def into mCurrent[cur]. The
// allocation tags of its ctor (sound/ps2soundman) name the arrays: ch = mCurrent, p34 = mPosStatic,
// vals = mBaseVol, p3C = mVolControl, p60 = mPtr, p64 = mViewport, p68 = mVanish, p6C = mRadius, p70 = mDelay,
// p74 = mExternalVol, p78 = mMapToMaxVol, p7C = mCloseOnEnd, p80 = mTwoPlayerPan, p84 = mTwoPlayerSide.
// cBankManager as this unit sees it: only its cSndPlayOpts part at 0x1D8 is used here.
// handle lists (tCrowdEventData::tCrowdEventData clears them; tCrowdEventData_GetRandomSample picks from one) and their timing floats.
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
// Callees declared by several functions below.

/**
 * Starts the wipeout tumble sound of the rider a wipeout control drives, unless one is already playing.
 *
 * Does nothing while the rider's mWipeoutTumbleHandle is set (>= 0). Computer and non-local riders more than 100 units
 * from every camera (cSSXAudio_CameraInRange on the position from cRider vtable slot 5) are skipped. The volume is the
 * curve cSSXAudio::wipeoutVolumeCurve (AudioTable_evaluate) of the rider's LastLandSpeed, clamped to 0..127. A
 * play-option level is pushed with defaults (the inlined SFX_Begin) for bank 0, patch 52 and gets that volume, the
 * volume control cSSXAudio_GetCurrAppliedVolumePtr(vself, 5, 0), the rider's mPosition to follow, the view from
 * cSSXAudio_GetClosestCamera1, @p wipeoutControl as its pointer, the empty callback cSSXAudio_HandleWipeoutTumble
 * and mCloseOnEnd 0. For a local human (mIsHuman and mIsLocal) when the new-race game
 * path (newRace.cGamePath) is kGAMEPATH_MULTIPLAYER and not replaying, it also gets two-player pan on side mViewIndex.
 * cBankSys_SFX_End starts it and the handle is stored in mWipeoutTumbleHandle.
 *
 * @param wipeoutControl  the rider's wipeout control (a part of the rider)
 */
void cSSXAudio::WipeoutTumbleStart(cWipeoutControl* wipeoutControl)
{
    if (wipeoutControl->mWipeoutTumbleHandle >= 0) {
        return;
    }
    if (wipeoutControl->isComputer() || wipeoutControl->mIsLocal == 0) {
        if (CameraInRange(*wipeoutControl->getPosition(), 100.0f) < 0) {
            return;
        }
    }
    AudioTable curve = cSSXAudio::wipeoutVolumeCurve;
    int vol = (int)curve.evaluate(wipeoutControl->LastLandSpeed);
    int patchNum = 52;
    if (vol > 0x7F) {
        vol = 0x7F;
    }
    if (vol < 0) {
        vol = 0;
    }
    int flag = 0;
    bool ok = wipeoutControl->mIsHuman && wipeoutControl->mIsLocal;
    if (ok) {
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
            flag = cSSXAudio_ReplayMode(this) == 0;
        }
    }
    cBankManager* bankManager = &bankSysManager(this);
    cBankMonitor& playOpts = *bankManager;
    bankManager->mInst++;
    playOpts.mCurrent[bankManager->mInst] = bankManager->mDefault;
    bankManager->mPosition[bankManager->mInst] = 0;
    playOpts.mPosStatic[bankManager->mInst] = 0;
    playOpts.mBaseVol[bankManager->mInst] = playOpts.mCurrent[bankManager->mInst].vol;
    playOpts.mVolControl[bankManager->mInst] = 0;
    playOpts.mCallback[bankManager->mInst] = 0;
    playOpts.mPtr[bankManager->mInst] = 0;
    playOpts.mViewport[bankManager->mInst] = 0;
    playOpts.mVanish[bankManager->mInst] = 0;
    playOpts.mRadius[bankManager->mInst] = 0;
    playOpts.mDelay[bankManager->mInst].mCount = 0;
    playOpts.mDelay[bankManager->mInst].mTime = 100;
    playOpts.mDelay[bankManager->mInst].mFeedback = 90;
    playOpts.mDelay[bankManager->mInst].mLevel = 50;
    playOpts.mExternalVol[bankManager->mInst] = 0;
    playOpts.mTwoPlayerPan[bankManager->mInst] = 0;
    playOpts.mTwoPlayerSide[bankManager->mInst] = 0;
    playOpts.mMapToMaxVol[bankManager->mInst] = 0x7F;
    playOpts.mCloseOnEnd[bankManager->mInst] = 1;
    mBank[this->cBankSys::mInst] = 0;
    mPatch[this->cBankSys::mInst] = patchNum;
    cBankManager* volManager = &streamBankManager(*this);
    cBankMonitor& volOpts = *volManager;
    volOpts.mBaseVol[volManager->mInst] = vol;
    volOpts.mCurrent[volManager->mInst].vol
            = (volOpts.mBaseVol[volOpts.mInst] < 0x7F && volOpts.mBaseVol[volOpts.mInst] < 0) ? 0
            : (volOpts.mBaseVol[volOpts.mInst] < 0x7F ? (unsigned char)volOpts.mBaseVol[volOpts.mInst] : 0x7F);
    cStreamSys* pp = this;
    float* volControl = (float*)GetCurrAppliedVolumePtr(5, 0);
    pp->mVolControl[pp->mInst] = volControl;
    {
        cBankManager* levelManager = &streamBankManager(*this);
        levelManager->mPosition[levelManager->mInst] = &wipeoutControl->mPosition;
    }
    {
        cStreamSys* pq = this;
        int viewIndex = GetClosestCamera1(wipeoutControl);
        pq->mViewport[pq->mInst] = viewIndex;
    }
    {
        cBankManager* levelManager = &streamBankManager(*this);
        levelManager->mPtr[levelManager->mInst] = wipeoutControl;
    }
    ::OPTS_Callback(streamBankManager(*this), static_cast<tSndCallback>(&cSSXAudio::HandleWipeoutTumble));
    streamBankManager(*this).mCloseOnEnd[streamBankManager(*this).mInst] = 0;
    if (flag) {
        streamBankManager(*this).mTwoPlayerPan[streamBankManager(*this).mInst] = 1;
        streamBankManager(*this).mTwoPlayerSide[streamBankManager(*this).mInst]
                = wipeoutControl->mViewIndex;
    }
    wipeoutControl->mWipeoutTumbleHandle = SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleWipeoutTumble);
#ifdef SKIP_ASM
/**
 * Does nothing: the bank monitor callback of the wipeout tumble sound.
 *
 * cSSXAudio_WipeoutTumbleStart installs it as the play-option callback of the tumble voice.
 */
void cSSXAudio::HandleWipeoutTumble(cBankMonitorInstance*, float)
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutTumbleEnd);
#ifdef SKIP_ASM
/**
 * Stops a rider's wipeout tumble sound, if one is playing.
 *
 * When the rider's mWipeoutTumbleHandle is set (>= 0) it is stopped through cBankMonitor_BANKMONITOR_StopHandle (stop
 * mode 1, 0.75) on the cBankMonitor of cAudioInterface_bxAudio() (not
 * @p self), and the handle is reset to -1.
 *
 * @param obj  the rider (cRider)
 */
void cSSXAudio::WipeoutTumbleEnd(cRider* obj)
{
    if (obj->mWipeoutTumbleHandle >= 0) {
        cAudioInterface_bxAudio()->BANKMONITOR_StopHandle(
            obj->mWipeoutTumbleHandle, 1, 0.75f);
        obj->mWipeoutTumbleHandle = -1;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WipeoutEnd);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function; the retail image has no call or data reference to it).
 */
void cSSXAudio::WipeoutEnd() {

}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WorldSound);
#ifdef SKIP_ASM
#define SND_74A0_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_74A0_MAX(a, b) ((a) > (b) ? (a) : (b))

int cSSXAudio_GetClosestCamera_view(void* self, t4Vector* pos) __asm__("cSSXAudio_GetClosestCamera");

static inline void snd74A0AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_74A0_MAX(0, SND_74A0_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
}


// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
extern "C" int* cBENewRaceInterface_getLocation(void*);

/**
 * Plays a one-shot positional sound at a world instance, chosen by its patch number.
 *
 * Patch 0 plays nothing, 102 is skipped at location 0, and nothing plays while mLoadingLoopHandle is set or the
 * instance is
 * already in the play history. Patches below 100 use bank 2, 100-149 bank 8, 150-199 bank 9 and 200+ bank 4.
 *
 * @param evt  the instance (On Tour tInstanceRecord* pInst)
 * @param n  patch number
 */
void cSSXAudio::WorldSound(tInstanceRecord* evt, int n)
{
    // ORIGINAL-PTR: On Tour's DWARF declares cSSXAudio::PlayHistoryExists(int Ptr, int Hull): EA passed the
    // instance pointer as an int key.
    // PC: an imported track's world sounds are its source game's (pc/tracks/sounds.cpp)
    if (PC_HOOK_HANDLED(track_world_sound, this, evt, n)) return;
    if (n == 0) return;
    if (n == 102 && *cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0)) == 0) return;
    if (mLoadingLoopHandle >= 0) return;
    if (PlayHistoryExists((int)evt, 0) != 0) return;
    int pri = 80;
    t4Vector pos = *(t4Vector*)evt->m_fmTransform.m[3];
    int type = 2;
    int patch;
    if (n < 100) {
        patch = n;
    } else if (n < 150) {
        patch = n - 100;
        type = 8;
    } else if (n < 200) {
        patch = n - 150;
        type = 9;
    } else {
        patch = n - 200;
        type = 4;
    }
    snd74A0AddVoice(this, type, patch, 5);
    cStreamSys* streamSys;
    int closestCamera;
    cSSXAudio* sys = this;
    cBankManager& voiceMgr = *sys;
    voiceMgr.mPosition[voiceMgr.mInst] = &pos;
    cBankManager& voiceMgr2 = *sys;
    voiceMgr2.mPosStatic[voiceMgr2.mInst] = 1;
    OPTS_Radius(300.0f, -1.0f);
    streamSys = static_cast<cStreamSys*>(this);
    closestCamera = cSSXAudio_GetClosestCamera_view(sys, &pos);
    streamSys->mViewport[streamSys->mInst] = closestCamera;
    cBankManager& voiceMgr3 = *sys;
    voiceMgr3.mMapToMaxVol[voiceMgr3.mInst] = pri;
    int sfxHandle = ((cBankSys*)this)->SFX_End();
    PlayHistoryAdd(evt, sfxHandle,
                             mCounter + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AttachSound);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts (prototype class): the play-option stack; push = cur++ and copy def into mCurrent[cur]. The
// allocation tags of its ctor (sound/ps2soundman) name the arrays: ch = mCurrent, p34 = mPosStatic,
// vals = mBaseVol, p3C = mVolControl, p60 = mPtr, p64 = mViewport, p68 = mVanish, p6C = mRadius, p70 = mDelay,
// p74 = mExternalVol, p78 = mMapToMaxVol, p7C = mCloseOnEnd, p80 = mTwoPlayerPan, p84 = mTwoPlayerSide.
// cBankManager as this unit sees it: only its cSndPlayOpts part at 0x1D8 is used here.
// handle lists (tCrowdEventData::tCrowdEventData clears them; tCrowdEventData_GetRandomSample picks from one) and their timing floats.
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
// Callees declared by several functions below.
static inline void sndPushVoice(cBankSys* self, int a, int b)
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
    s.mCloseOnEnd[m.mInst] = 1;
    self->mBank[self->mInst] = a;
    self->mPatch[self->mInst] = b;
}


static inline int snd7950Commit(cSSXAudio* self, const t4Vector* tgt, float f, int pri)
{
    streamBankManager(*self).mPosition[streamBankManager(*self).mInst] = tgt;
    streamBankManager(*self).OPTS_Radius(f, -1.0f);
    streamBankManager(*self).mMapToMaxVol[streamBankManager(*self).mInst] = pri;
    return self->SFX_End();
}

/**
 * Attaches a positional sound to a world instance (or one mesh of it) in one of the 30 attachment slots.
 *
 * Uses the same patch filters and bank ranges as WorldSound(); an existing attachment of the same patch to
 * the
 * instance is replaced, and nothing happens when all slots are used. Patch 201 at location 8 gets a longer
 * range
 * and lower priority.
 *
 * @param obj  the instance (On Tour tInstanceRecord* pInst)
 * @param type  patch number
 * @param id  mesh index to follow, or tAttachSoundStruct::kModelMesh for the instance's model
 */
void cSSXAudio::AttachSound(tInstanceRecord* obj, int type, int id)
{
    if (type == 0)
        return;
    if (type == 102) {
        if (*cBENewRaceInterface_getLocation(cBE::getBE()->getInterface(0)) == 0)
            return;
    }
    if (mLoadingLoopHandle >= 0)
        return;
    if (obj->m_pActiveNode == 0)
        return;
    int i;
    for (i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true && AttachedSounds[i].inst == obj &&
            AttachedSounds[i].patch == type) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, 1, 0.0f);
            AttachedSounds[i].used = 0;
            break;
        }
    }
    for (i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == 0) {
            AttachedSounds[i].used = 1;
            break;
        }
    }
    if (i == 30)
        return;
    AttachedSounds[i].inst = obj;
    if (id == tAttachSoundStruct::kModelMesh) {
        t4Vector pos;
        pos = obj->m_pActiveNode->getRootTransform()->row[3];
        AttachedSounds[i].pos = pos;
    } else {
        if (obj->m_pActiveNode->hasAnimMats()) {
            t4Vector pos;
            pos = obj->m_pActiveNode->getAnimMat(id)->row[3];
            AttachedSounds[i].pos = pos;
        } else {
            t4Vector pos;
            pos = *(t4Vector*)&obj->m_fmTransform.m[3][0];
            AttachedSounds[i].pos = pos;
        }
    }
    AttachedSounds[i].mesh = id;
    int curBank;
    int curPatch;
    if (type < 100) {
        curBank = 2;
        curPatch = type;
    } else if (type < 150) {
        curBank = 8;
        curPatch = type - 100;
    } else if (type < 200) {
        curBank = 9;
        curPatch = type - 150;
    } else {
        curBank = 4;
        curPatch = type - 200;
    }
    float radius = 300.0f;
    int pri = 80;
    AttachedSounds[i].patch = type;
    if (type == 201) {
        if (*cBENewRaceInterface_getLocation(((cBE*)cAudioInterface_getBE())->getInterface(0)) == 8) {
            radius = 400.0f;
            pri = 50;
        }
    }
    sndPushVoice(this, curBank, curPatch);
    cStreamSys* streamSys = this;
    float* volumePtr = (float*)GetCurrAppliedVolumePtr(5, 0);
    streamSys->mVolControl[streamSys->mInst] = volumePtr;
    AttachedSounds[i].handle = snd7950Commit(this, &AttachedSounds[i].pos, radius, pri);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_DetachSound);
#ifdef SKIP_ASM
/**
 * Stops and frees every attached sound with the given instance and patch.
 *
 * @param inst  the instance (On Tour tInstanceRecord* pInst)
 * @param patch  patch number
 */
void cSSXAudio::DetachSound(tInstanceRecord* inst, int patch)
{
    for (int i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true &&
            AttachedSounds[i].inst == inst &&
            AttachedSounds[i].patch == patch) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, 1, 0.0f);
            AttachedSounds[i].used = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_InitAttachedSounds);
#ifdef SKIP_ASM
/**
 * Marks all 30 attached-sound slots unused.
 */
void cSSXAudio::InitAttachedSounds()
{
    int i;
    for (i = 29; i >= 0; i--) {
        AttachedSounds[i].used = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateAttachedSounds);
#ifdef SKIP_ASM
struct sSsVec4FA0 {
    float x, y, z, w;
    sSsVec4FA0() {}
} __attribute__((aligned(16)));

/**
 * Moves each attached sound to its instance's current position, freeing it once the instance has no model.
 */
void cSSXAudio::UpdateAttachedSounds()
{
    for (int i = 0; i < 30; i++) {
        if (AttachedSounds[i].used != true) continue;
        if (AttachedSounds[i].inst->m_pActiveNode == 0) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, 1, 0.0f);
            AttachedSounds[i].used = 0;
        } else if (AttachedSounds[i].mesh == tAttachSoundStruct::kModelMesh) {
            const t4Matrix* transform = AttachedSounds[i].inst->m_pActiveNode->getRootTransform();
            sSsVec4FA0 pos;
            pos = *(sSsVec4FA0*)&transform->row[3];
            *(sSsVec4FA0*)&AttachedSounds[i].pos = pos;
        } else if (AttachedSounds[i].inst->m_pActiveNode->hasAnimMats()) {
            const t4Matrix* transform = AttachedSounds[i].inst->m_pActiveNode->getAnimMat(AttachedSounds[i].mesh);
            sSsVec4FA0 pos;
            pos = *(sSsVec4FA0*)&transform->row[3];
            *(sSsVec4FA0*)&AttachedSounds[i].pos = pos;
        } else {
            sSsVec4FA0 pos;
            pos = *(sSsVec4FA0*)AttachedSounds[i].inst->m_fmTransform.m[3];
            *(sSsVec4FA0*)&AttachedSounds[i].pos = pos;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ResetAttachedSounds);
#ifdef SKIP_ASM
/**
 * Stops every attached sound and frees its slot.
 */
void cSSXAudio::ResetAttachedSounds()
{
    int i;
    for (i = 0; i < 30; i++) {
        if (AttachedSounds[i].used == true) {
            BANKMONITOR_StopHandle(AttachedSounds[i].handle, 1, 0.0f);
            AttachedSounds[i].used = 0;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Punch);
#ifdef SKIP_ASM
static inline bool snd8138Active(cRider* o)
{
    return o->mIsHuman && o->mIsLocal;
}

static inline int snd8138AddVoice(void* vself, cRider* obj, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    cBankManager& m2 = *self;
    m2.mPosition[m2.mInst] = &obj->mPosition;
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the punch sound when either rider is a local human, unless one is already in the play history (event
 * 5).
 *
 * @param obj  the rider
 * @param obj2  the opponent
 */
void cSSXAudio::Punch(cRider* obj, cRider* obj2)
{
    if (!snd8138Active(obj) && !snd8138Active(obj2)) {
        return;
    }
    if (PlayHistoryExists(5, 0) != 0) {
        return;
    }
    int handle = snd8138AddVoice(this, obj, 0, 90, 5);
    PlayHistoryAdd((void*)5, handle,
                             mCounter + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_RiderCollision);
#ifdef SKIP_ASM
static inline int snd8488Add(void* vself, cRider* obj, int a, int b, int c)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m3 = *self;
    cBankMonitor& s3 = m3;
    s3.mBaseVol[m3.mInst] = c;
    s3.mCurrent[m3.mInst].vol = (s3.mBaseVol[s3.mInst] < 0x7F && s3.mBaseVol[s3.mInst] < 0) ? 0
            : (s3.mBaseVol[s3.mInst] < 0x7F ? (unsigned char)s3.mBaseVol[s3.mInst] : 0x7F);
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(5, 0);
    pp.mVolControl[pp.mInst] = r;
    self->OPTS_Radius(100.0f, -1.0f);
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    cBankManager& m2 = *self;
    m2.mPosition[m2.mInst] = &obj->mPosition;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the collision sound of two riders that bump into each other, near a camera.
 *
 * Plays nothing when @p rider is more than 100 units from every camera (cSSXAudio_CameraInRange) or outside every camera
 * view (cSSXAudio_InCameraView), when neither rider is a local human (mIsHuman and mIsLocal), or while play-history event 7 is
 * still live (cSSXAudio_PlayHistoryExists). The volume is AudioTable_evaluateByIndex(1, length of the sum of both riders'
 * velocities, from cRider vtable slot 2). A play-option level is pushed with defaults for bank 0, patch 54 with that
 * volume, the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 5, 0), a 3D radius of 100 (cSndPlayOpts_OPTS_Radius), the view of @p rider
 * (cSSXAudio_GetClosestCamera1) and @p rider's mPosition to follow; cBankSys_SFX_End starts it and the handle goes into the play history
 * as event 7 for 50 ms past the monitor clock (cSSXAudio_PlayHistoryAdd).
 *
 * @param rider  the rider whose position the sound follows
 * @param opponent  the other rider
 */
void cSSXAudio::RiderCollision(cRider* rider, cRider* opponent)
{
    if (CameraInRange(*rider->getPosition(), 100.0f) < 0) return;
    if (InCameraView(*rider->getPosition(), 100.0f) == 0) return;
    bool okA = rider->mIsHuman && rider->mIsLocal;
    if (!okA) {
        bool okB = opponent->mIsHuman && opponent->mIsLocal;
        if (!okB) return;
    }
    if (PlayHistoryExists(7, 0) != 0) return;
    t4Vector sum = Vec4Add(*rider->getVelocity(), *opponent->getVelocity());
    int volume = (int)AudioTable::evaluateByIndex(1, (float)(int)Vec4Length(sum));
    int handle = snd8488Add(this, rider, 0, 54, volume);
    PlayHistoryAdd((void*)7, handle,
                             mCounter + 50, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_WallCollision);
#ifdef SKIP_ASM
static inline int snd89A8AddVoice(void* vself, cRider* obj, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    self->OPTS_Radius(100.0f, -1.0f);
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    cBankManager& m2 = *self;
    m2.mPosition[m2.mInst] = &obj->mPosition;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the wall-hit sound for a local human rider, unless one is already in the play history (event 6).
 *
 * @param obj  the rider
 */
void cSSXAudio::WallCollision(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (!ok) {
        return;
    }
    if (PlayHistoryExists(6, 0) != 0) {
        return;
    }
    int handle = snd89A8AddVoice(this, obj, 0, 54, 5);
    PlayHistoryAdd((void*)6, handle,
                             mCounter + 50, 0, 0);
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_KnockdownSFX);
#ifdef SKIP_ASM
/**
 * Plays the knockdown effect (patch 0x72) for a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::KnockdownSFX(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        cBankMonitor* bankMon = this;
        bankMon->MONITOR_Create(250, &cBankSys::Play2DCallback, GetCurrAppliedVolumePtr(9, 0), 0, 114,
                                0x7F, 0);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_TurboUseCheck);
#ifdef SKIP_ASM
/**
 * Returns 1: the monitor callback of the turbo sound.
 *
 * cSSXAudio_TurboOn and cSSXAudio_MaxPowerEvent destroy every monitor that uses it (cMonitor_MONITOR_DestroyAll1), and
 * cSSXAudio_MaxPowerEvent creates a 3-second one with it.
 *
 * @return 1
 */
int cSSXAudio::TurboUseCheck(cMonitorInstance*)
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_TurboOn);
#ifdef SKIP_ASM
static inline int snd8D90Add(void* vself, int a, int b)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(9, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

static inline void snd8D90Start(cSSXAudio* self, int a, int b)
{
    if (self->mTurboRef == 0) {
        cBankManager& m = *(cBankSys*)self;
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
        self->mBank[self->cBankSys::mInst] = a;
        self->mPatch[self->cBankSys::mInst] = b;
        cStreamSys& pp = *self;
        float* r = (float*)self->GetCurrAppliedVolumePtr(9, 0);
        pp.mVolControl[pp.mInst] = r;
        self->mTurboHandle = ((cBankSys*)self)->SFX_End();
    }
}

/**
 * Starts the turbo (boost) sound for a local human rider and counts the request.
 *
 * Does nothing while replaying or for a rider that is not a local human (mIsHuman and mIsLocal). Destroys every monitor
 * that uses the callback cSSXAudio_TurboUseCheck through cMonitor_MONITOR_DestroyAll1. When mTurboRef is 0 it starts
 * bank 0, patch 122 with the volume control cSSXAudio_GetCurrAppliedVolumePtr(this, 9, 0) and keeps its handle in
 * mTurboHandle; when @p flag is set it also plays the one-shot bank 0, patch 74 with the same control. mTurboRef then
 * grows by 1 (cSSXAudio_TurboOff counts it down).
 *
 * @param vself  the audio system
 * @param obj  the rider (cRider)
 * @param flag  nonzero when the boost has just been switched on (adds the one-shot)
 */
void cSSXAudio::TurboOn(cRider* obj, bool flag)
{
    cSSXAudio* self = this;
    if (self->ReplayMode() != 0) return;
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (!ok) return;
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1(static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck));
    snd8D90Start(self, 0, 122);
    if (flag != 0) {
        snd8D90Add(self, 0, 74);
    }
    self->mTurboRef = self->mTurboRef + 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_TurboOff);
#ifdef SKIP_ASM
/**
 * Releases one turbo-sound request of a local human rider and stops the sound when none is left.
 *
 * Does nothing while replaying or for a rider that is not a local human. Decrements mTurboRef; when it reaches 0
 * mTurboHandle is stopped (cBankMonitor_BANKMONITOR_StopHandle, mode 1, fade 0), and a count at or below 0 is reset to
 * 0.
 *
 * @param obj  the rider (cRider)
 */
void cSSXAudio::TurboOff(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        int n = --mTurboRef;
        if (n <= 0) {
            if (n == 0) {
                BANKMONITOR_StopHandle(mTurboHandle, 1, 0.0f);
            }
            mTurboRef = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_TurboDeny);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


static inline int IsReady299368(cRider* obj)
{
    return obj->mIsHuman != 0 && obj->mIsLocal != 0;
}

static inline void AddVoice299368(cSSXAudio* self, int a, int bb, int type)
{
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = bb;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
}

/**
 * Plays the turbo-denied sound (bank 9, patch 0x6C) for a rider, except during a replay.
 *
 * Only for a local human rider; first destroys the monitors of cSSXAudio_TurboUseCheck (cMonitor_MONITOR_DestroyAll1).
 *
 * @param obj  the rider
 */
void cSSXAudio::TurboDeny(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    if (!IsReady299368(obj) != PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) { // PC: spectating (pc/net)
        return;
    }
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1(static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck));
    AddVoice299368((this), 0, 108, 9);
    ((cBankSys*)(this))->SFX_End();
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_MaxPowerEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cSSXAudio_SpeakArcadeResult(cSSXAudio* self, cRider* obj, int flags);

/**
 * Reacts to a local human rider reaching maximum boost power: a delayed chime, a DJ line and a turbo-use monitor.
 *
 * Does nothing while replaying, for a rider that is not a local human, or once the rider is past the finish line
 * (mFinishTime >= 0). Creates a 400 ms monitor (cMonitor_MONITOR_Create) that plays bank 0, patch 107 at volume 127
 * through cBankSys_Play2DCallback with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 9, 0).
 * Then raises the DJ event cSSXAudio_SpeakArcadeResult with 0x10 when mUberLevel is eUS_SuperUberMax, 8 when it is 5 or more, else 4.
 * Finally destroys the monitors of cSSXAudio_TurboUseCheck and, when mTurboRef is 0, creates a 3000 ms one
 * with the rider as its pointer. The peak3 comment above it ("landing thud ... airborne-and-dropping") is wrong: +0x470
 * is mFinishTime.
 *
 * @param obj  the rider (cRider)
 */
void cSSXAudio::MaxPowerEvent(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (!ok) {
        return;
    }
    bool up = 0.0f <= obj->mFinishTime;
    if (up) {
        return;
    }
    cBankMonitor* bankMonitor = this;
    bankMonitor->MONITOR_Create(400, &cBankSys::Play2DCallback, GetCurrAppliedVolumePtr(9, 0), 0, 107,
                                0x7F, 0);
    int uberLevel = obj->mUberLevel;
    if (uberLevel == eUS_SuperUberMax) {
        this->SpeakArcadeResult((cRider*)(((char*)obj)), 0x10);
    } else if (uberLevel >= 5) {
        this->SpeakArcadeResult((cRider*)(((char*)obj)), 0x8);
    } else {
        this->SpeakArcadeResult((cRider*)(((char*)obj)), 0x4);
    }
    static_cast<cBankMonitor*>(this)->MONITOR_DestroyAll1(static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck));
    if (mTurboRef != 0) {
        return;
    }
    static_cast<cBankMonitor*>(this)->MONITOR_Create(3000, static_cast<tMonitorCallback>(&cSSXAudio::TurboUseCheck),
                                                     obj, 0, 0, 0, 0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_LoseMaxPowerEvent);
#ifdef SKIP_ASM
#define SND_97B8_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_97B8_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int snd97B8AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_97B8_MAX(0, SND_97B8_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Plays the lose-max-power sound for a local human rider that is still racing, while the game-flow state kGFSM_Riding
 * runs.
 *
 * Skipped during a replay and while the sound is muted (cPauseState_Flags bit 0, or the replay check).
 *
 * @param obj  the rider
 */
void cSSXAudio::LoseMaxPowerEvent(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (!ok) {
        return;
    }
    int playBeeps = 1;
    int pos = obj->mFinishTime >= 0.0f;
    if (pos) playBeeps = 0;
    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) playBeeps = 0;
    if (cAudioInterface_getGame()->mCurrentStateID != kGFSM_Riding) playBeeps = 0;
    if (playBeeps) {
        snd97B8AddVoice(this, 0, 105, 9);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UberRailDeny);
#ifdef SKIP_ASM
static inline int snd9B70AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Plays the uber-rail-denied sound (bank 9, patch 0x6C) for a local human rider, except during a replay.
 *
 * @param obj  the rider
 */
void cSSXAudio::UberRailDeny(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        snd9B70AddVoice(this, 0, 108, 9);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ChangePosition);
#ifdef SKIP_ASM
static inline int snd9E28AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
extern "C" bool cSSXAudio_IsRivalTimeEvent(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakOvertake(void* self, void* a, void* b);

/**
 * Reacts to a rider's race position changing: a sting for taking the lead, then a passing reaction.
 *
 * Only while the game-flow state kGFSM_Riding runs, with at least two players and computers, for a local human or the
 * listener's rider (outside game mode kGAMEMODE_RACE only when cSSXAudio_IsRivalTimeEvent() allows). Reaching first place plays bank
 * 9 patch 0x6D once (event 1). Then cSSXAudio_SpeakOvertake() gets (rider, passed rider) when moving up, or (passing rider,
 * rider).
 *
 * @param obj  the rider
 * @param pPrevPosRider  the rider now behind (On Tour pPrevPosRider), or 0
 * @param pNextPosRider  the rider now ahead (On Tour pNextPosRider), or 0
 * @param lim  old position
 * @param n  new position (0 is first)
 */
void cSSXAudio::ChangePosition(cRider* obj, cRider* pPrevPosRider, cRider* pNextPosRider, int lim, int n)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameMode != 0 && this->IsRivalTimeEvent() == 0) {
        return;
    }
    if (cAudioInterface_getGame()->mCurrentStateID != kGFSM_Riding) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (!ok) {
        cRider* focus = GetFocusRider(-1);
        PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
        if (focus != ((void*)obj)) {
            return;
        }
    }
    int cnt = ((cAI*)cAudioInterface_getAI())->NumberOfPlayersAllocated;
    if (cnt + ((cAI*)cAudioInterface_getAI())->NumberOfComputersAllocated < 2) {
        return;
    }
    if (n == 0 && PlayHistoryExists(1, 0) == 0 && ReplayMode() == 0) {
        int handle = snd9E28AddVoice(this, 0, 109, 9);
        PlayHistoryAdd((void*)1, handle,
                                 mCounter + 200, 0, 0);
    }
    if (n < lim) {
        if (((void*)pPrevPosRider) != 0) {
            SpeakOvertake(obj, pPrevPosRider);
        }
    } else {
        if (((void*)pNextPosRider) != 0) {
            SpeakOvertake(pNextPosRider, obj);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayerResetEvent);
#ifdef SKIP_ASM
static inline int sndA220AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

extern "C" void cSSXAudio_WipeoutSlideEnd(cSSXAudio* self, cRider* obj);
extern "C" void cSSXAudio_WipeoutTumbleEnd(cSSXAudio* self, cRider* obj);

/**
 * Resets a rider's sounds when the rider is put back on the course.
 *
 * For a local human when not replaying, plays bank 0, patch 123 with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 5, 0). Then
 * stops the wipeout slide and tumble sounds (cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd), releases the turbo sound (cSSXAudio_TurboOff)
 * while mTurboRef is above 0, and calls func_0028F108 when the rider is the focus rider (cSSXAudio_GetFocusRider(self,
 * -1)).
 *
 * @param obj  the rider (cRider)
 */
void cSSXAudio::PlayerResetEvent(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok && ReplayMode() == 0) {
        sndA220AddVoice(this, 0, 123, 5);
    }
    WipeoutSlideEnd(obj);
    WipeoutTumbleEnd(obj);
    if (mTurboRef > 0) {
        this->TurboOff(obj);
    }
    void* focus = GetFocusRider(-1);
    PC_HOOK(snd_focus_rider, (struct cRider**)&focus); // PC: spectating, the watched rider (pc/net)
    if (((void*)obj) == focus) {
        func_0028F108(this, obj);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Tweak);
#ifdef SKIP_ASM
static inline int sndA530AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the tweak sound (bank 9, patch 0x77) for a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::Tweak(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndA530AddVoice(this, 0, 119, 9);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PointsEvent);
#ifdef SKIP_ASM
static inline int sndA7D8AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Plays the points sound when a local human's score crosses a multiple of 100, except during a replay.
 *
 * The sound plays when points % 100 drops below the last value seen, stopping the previous points sound
 * first.
 *
 * @param obj  the rider
 * @param n  the rider's points
 */
void cSSXAudio::PointsEvent(cRider* obj, int n)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        int curPoints = n % 100;
        if (curPoints < mPointsLastValue) {
            SNDSYS_entercritical();
            int soundFinished = SNDover(mPointsEventHandle) != 0;
            SNDSYS_leavecritical();
            if (!soundFinished) {
                BANKMONITOR_StopHandle(mPointsEventHandle, 1, 0.0f);
            }
            mPointsEventHandle = sndA7D8AddVoice(this, 0, 77, 9);
        }
        mPointsLastValue = curPoints;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BoostBar);
#ifdef SKIP_ASM
/**
 * Resets the boost-bar tick pitch of a local human rider's view to its base, 0x1000.
 *
 * For a local human (mIsHuman and mIsLocal) sets mBoostBarPitchMult[mViewIndex] to 0x1000; cSSXAudio_UpdateBoostBar raises it by
 * 0x100 for every tick it plays while the bar fills. Its caller (cComputer, ai/computer.cpp) passes the bar's previous
 * value and the amount added as two more arguments, which the code does not use.
 *
 * @param obj  the rider (cRider)
 */
void cSSXAudio::BoostBar(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        int view = obj->mViewIndex;
        PC_HOOK(snd_player_view, (struct cRider*)obj, &view); // PC: spectating, the watched rider's view (pc/net)
        mBoostBarPitchMult[view] = 0x1000;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateBoostBar);
#ifdef SKIP_ASM
#define SND_AB40_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_AB40_MAX(a, b) ((a) > (b) ? (a) : (b))

// Views of the rider's HUD effects: cRiderMetrix::HUDfx (0x1B0) points at its cHUDFX array (0x9C each), and the
// boost bar reads entry 6 (+0x3A8). MaxDecay / CurDecay are cHUDFX's [O] names at the same offsets (ai/hudfx.h).
struct sMon_AB40 {
    char pad0[4];
    float MaxDecay;     // 0x4
    float CurDecay;     // 0x8
};
struct sMon1B0_AB40 {
    char pad[0x3A8];
    sMon_AB40 m;
};
struct sMon790_AB40 {
    char pad[0x1B0];
    sMon1B0_AB40* HUDfx;  // 0x1B0
};


static inline int sndAB40Add(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_AB40_MAX(0, SND_AB40_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the boost-bar sounds of each local view: a rising tick as the bar fills and a countdown beep as uber runs out.
 *
 * Does nothing while replaying. Handles riders 0..1 in the game path kGAMEPATH_MULTIPLAYER (newRace.cGamePath), else
 * rider 0; riders that are not local humans are skipped. The bar fill in tenths is floor(10 * CurDecay / MaxDecay) of
 * the rider's metrix HUD fx (mMetrix + 0x1B0, + 0x3A8); when it rose above mBoostBarPreviousValue[i] (and is above 0) a
 * 150 ms monitor (cMonitor_MONITOR_Create, callback cBankSys_Play2DCallbackWithPitchMult) plays bank
 * 0, patch 101 at volume 127 with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 9, 0) and pitch
 * mBoostBarPitchMult[mViewIndex], which then grows by 0x100. The half-seconds left of uber, floor(mUberTimer * 2), are
 * kept in mUberSecPreviousValue[i]; when they drop by one to a value below 13 that is even or below 5, and the rider is
 * not past the finish line, the game is not paused (cPauseState_Flags bit 0, cReplay_isPauseAI) and the game state is
 * kGFSM_Riding, bank 0, patch 104 plays at volume 127.
 *
 * @param vself  the audio system
 */
// PORT: PS2-only FPU asm
void cSSXAudio::UpdateBoostBar()
{
    cSSXAudio* self = this;
    if (self->ReplayMode() != 0) return;
    cBE::getBE()->getInterface(0);
    int n = 1;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) n = 2;
    for (int i = 0; i < n; i++) {
        cRider* viewRider = ((cAI*)cAudioInterface_getAI())->Riders[i];
        PC_HOOK(boost_bar_rider, i, &viewRider); // PC: online, the local human whatever its slot (pc/net/race.cpp)
        bool ok = viewRider->mIsHuman && viewRider->mIsLocal;
        if (PC_HOOK_HANDLED(snd_player, (struct cRider*)viewRider, __func__)) // PC: spectating (pc/net)
            ok = !ok;
        if (!ok) continue;
        cRider* rider = ((cAI*)cAudioInterface_getAI())->Riders[i];
        PC_HOOK(boost_bar_rider, i, &rider);
        sMon1B0_AB40* mon = ((sMon790_AB40*)rider->mMetrix)->HUDfx;
        sMon_AB40* mp = mon ? &mon->m : 0;
        int barTenths = (int)FloorF(mp->CurDecay / mp->MaxDecay * 10.0f);
        if (self->mBoostBarPreviousValue[i] < barTenths && barTenths > 0) {
            cBankMonitor* sub = this;
            float* volControl = (float*)self->GetCurrAppliedVolumePtr(9, 0);
            int view = rider->mViewIndex;
            PC_HOOK(snd_player_view, (struct cRider*)rider, &view); // PC: spectating, the watched rider's view
            sub->MONITOR_Create(150, &cBankSys::Play2DCallbackWithPitchMult, volControl, 0, 101, 0x7F,
                                self->mBoostBarPitchMult[view]);
            int nextView = rider->mViewIndex;
            PC_HOOK(snd_player_view, (struct cRider*)rider, &nextView);
            self->mBoostBarPitchMult[nextView] += 0x100;
        }
        self->mBoostBarPreviousValue[i] = barTenths;
        int w = (int)FloorF(rider->mUberTimer * 2.0f);
        if (w > 0) {
            if (w == self->mUberSecPreviousValue[i] - 1) {
                if (w >= 13) {
                } else if ((w & 1) && w >= 5) {
                } else {
                    int playBeep = 1;
                    int pos = rider->mFinishTime >= 0.0f;
                    if (pos) playBeep = 0;
                    if ((cPauseState_Flags & 1) || cAudioInterface_getGame()->Replay->isPauseAI() != 0) playBeep = 0;
                    if (cAudioInterface_getGame()->mCurrentStateID != kGFSM_Riding) playBeep = 0;
                    if (playBeep) {
                        sndAB40Add(self, 0, 104, 9);
                    }
                }
            }
        }
        self->mUberSecPreviousValue[i] = w;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StartUberSpin);
#ifdef SKIP_ASM
static inline int sndB0E0AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Starts the uber-spin sound for a local human rider, replacing one that is playing (mUberSpinHandle not
 * kNoUberSpinHandle); not during a replay.
 *
 * @param obj  the rider
 */
void cSSXAudio::StartUberSpin(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        if (mUberSpinHandle != kNoUberSpinHandle) {
            BANKMONITOR_StopHandle(mUberSpinHandle, 1, 0.0f);
        }
        mUberSpinHandle = sndB0E0AddVoice(this, 0, 102, 9);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_EndUberSpin);
#ifdef SKIP_ASM
/**
 * Stops the uber-spin sound, for a local human rider or when @p obj is 0.
 *
 * @param obj  the rider, or 0
 */
void cSSXAudio::EndUberSpin(cRider* obj)
{
    if (((void*)obj) != 0) {
        int ok = 0;
        if (obj->mIsHuman != 0) {
            ok = obj->mIsLocal != 0;
        }
        if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
            ok = !ok;
        if (!ok) {
            return;
        }
    }
    if (mUberSpinHandle != kNoUberSpinHandle) {
        BANKMONITOR_StopHandle(mUberSpinHandle, 1, 0.0f);
        mUberSpinHandle = -1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_LandedUberTrick);
#ifdef SKIP_ASM
static inline int sndB430AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

extern "C" void cSSXAudio_SpeakArcadeUberMilestone(cSSXAudio* self, cRider* obj, int ev);

/**
 * Plays the landed-uber-trick sound for a local human rider, except during a replay.
 *
 * When the count goes from below 4 to 4-8, also calls cSSXAudio_SpeakArcadeUberMilestone(rider, 1).
 *
 * @param obj  the rider
 * @param iNum  number of uber tricks just landed (On Tour iNum)
 * @param iPrevious  number landed before (On Tour iPrevious)
 */
void cSSXAudio::LandedUberTrick(cRider* obj, int iNum, int iPrevious)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndB430AddVoice(this, 0, 103, 9);
        int total = iPrevious + iNum;
        if (iPrevious < 4) {
            if (total >= 4) {
                if (total < 9) {
                    this->SpeakArcadeUberMilestone(obj, 1);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateLandedUber);
#ifdef SKIP_ASM
/**
 * Raises the DJ event cSSXAudio_SpeakArcadeUberMilestone when the focus rider's uber level reaches eUS_SuperUberMax.
 *
 * Does nothing while replaying. Takes the focus rider (cSSXAudio_GetFocusRider(self, -1)); when its mViewIndex differs
 * from the one remembered in mUberViewIndex it only records the new view. Otherwise, when the rider's mUberLevel is
 * eUS_SuperUberMax, differs from the level remembered in mLastUberLevel and the game state is kGFSM_Riding, it calls
 * cSSXAudio_SpeakArcadeUberMilestone(self, rider, 2). The level is remembered in mLastUberLevel every time.
 */
void cSSXAudio::UpdateLandedUber()
{
    if (ReplayMode() != 0) return;
    // PORT: cSSXAudio_GetFocusRider returns a rider pointer as int
    cRider* localRider = GetFocusRider(-1);
    PC_HOOK(snd_focus_rider, (struct cRider**)&localRider); // PC: spectating, the watched rider (pc/net)
    if (localRider->mViewIndex == mUberViewIndex) {
        if (localRider->mUberLevel == eUS_SuperUberMax && mLastUberLevel != localRider->mUberLevel &&
            cAudioInterface_getGame()->mCurrentStateID == kGFSM_Riding) {
            this->SpeakArcadeUberMilestone((cRider*)localRider, 2);
        }
    } else {
        mUberViewIndex = localRider->mViewIndex;
    }
    mLastUberLevel = localRider->mUberLevel;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_LandedMonsterCombo);
#ifdef SKIP_ASM
/**
 * Reports a landed monster combo by a local human rider: cSSXAudio_SpeakArcadeUberMilestone(rider, 8).
 *
 * @param obj  the rider
 */
void cSSXAudio::LandedMonsterCombo(cRider* obj)
{
    int ok = 0;
    if (obj->mIsHuman != 0) {
        ok = obj->mIsLocal != 0;
    }
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        this->SpeakArcadeUberMilestone(obj, 8);
    }
}
#endif

INCLUDE_ASM("sound/ssxSFX", func_0029B818);

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SwapBankStopped__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: called with a world trigger's swap-bank name when the trigger stops.
 *
 * cWorldTriggerManager_Update (the world-trigger update) calls it for each stopped trigger whose name (+0x40) is not
 * str_empty_j; func_0029B818 handles the same name when a trigger starts.
 */
void cSSXAudio::SwapBankStopped()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BindingsOn);
#ifdef SKIP_ASM
#define SND_B968_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_B968_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int sndB968AddVoice(void* vself, cRider* obj, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_B968_MAX(0, SND_B968_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    cBankManager& m3 = *self;
    m3.mPosition[m3.mInst] = &obj->mPosition;
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the bindings-on sound (bank 5, patch 0x50) at a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::BindingsOn(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndB968AddVoice(this, obj, 0, 80, 5);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BindingsOff);
#ifdef SKIP_ASM
#define SND_BCF8_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_BCF8_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int sndBCF8AddVoice(void* vself, cRider* obj, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_BCF8_MAX(0, SND_BCF8_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    cBankManager& m3 = *self;
    m3.mPosition[m3.mInst] = &obj->mPosition;
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the bindings-off sound (bank 5, patch 0x51) at a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::BindingsOff(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndBCF8AddVoice(this, obj, 0, 81, 5);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UndoBindings);
#ifdef SKIP_ASM
#define SND_C088_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_C088_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int sndC088AddVoice(void* vself, cRider* obj, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_C088_MAX(0, SND_C088_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    cBankManager& m3 = *self;
    m3.mPosition[m3.mInst] = &obj->mPosition;
    cStreamSys& viewOpts = *self;
    int listenerView = self->GetClosestCamera1(obj);
    viewOpts.mViewport[viewOpts.mInst] = listenerView;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the undo-bindings sound (bank 5, patch 0x52) at a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::UndoBindings(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndC088AddVoice(this, obj, 0, 82, 5);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CountdownStart__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: called when the start-gate countdown begins.
 *
 * cGFGateState_gainFocus calls it right before cSSXAudio_CountdownBeep(audio, 3), the first countdown beep.
 */
void cSSXAudio::CountdownStart()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CountdownBeep);
#ifdef SKIP_ASM
static inline int sndC420AddVoice(void* vself, cMusicSys* mon, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *mon;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays a start-gate countdown beep and, on the first and last beeps, prepares the race music.
 *
 * Does nothing while replaying. Plays bank 0, patch 78 with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self,
 * 5, 0). On beep 3, when the current song's tag (cMusicSys_GetSongTag) is kSONGTAG_CharTune or kSONGTAG_Peak1 .. 3 and
 * mRaceMusicOn is set, fades it over 2 seconds (cMusicSys_FadeOut). On beep 1, when no song is playing
 * (MusicSys.mSongPlaying) or the state is one of those, and mRaceMusicOn is set, it calls cSSXAudio_PickRandomSong,
 * cSSXAudio_StartLocationMusic(self, 0, 0, kPEAKBIT_FromLocation, 0) and cMusicSys_PauseSong on the music system.
 *
 * @param mode  the countdown second (3, 2, 1; cGFGateState passes 3 first, then each whole second left)
 */
void cSSXAudio::CountdownBeep(int mode)
{
    if (ReplayMode() != 0) {
        return;
    }
    cMusicSys* mon = this;
    sndC420AddVoice(this, mon, 0, 78, 5);
    if (mode == 3) {
        int st = GetSongTag();
        if (st == kSONGTAG_CharTune || st == kSONGTAG_Peak1 || st == kSONGTAG_Peak2 || st == kSONGTAG_Peak3) {
            if (mRaceMusicOn != 0) {
                FadeOut(2.0f);
            }
        }
    }
    if (mode == 1) {
        int st = GetSongTag();
        if (mSongPlaying == 0 || st == kSONGTAG_CharTune || st == kSONGTAG_Peak1 || st == kSONGTAG_Peak2
            || st == kSONGTAG_Peak3) {
            if (mRaceMusicOn != 0) {
                PickRandomSong();
                StartLocationMusic(0, 0, kPEAKBIT_FromLocation, 0);
                PauseSong();
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_CountdownGateDrop);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_StartDJIntro(cSSXAudio* self);
extern "C" void cSSXAudio_SpeakPALine8387(cSSXAudio* self);
extern "C" bool cSSXAudio_IsRaceEvent(void* self);
extern "C" int cSSXAudio_IsSlopestyleEvent(cSSXAudio* self);

static inline int snd7B0Add(void* vself, int a, int b)
{
    cSSXAudio* self = (cSSXAudio*)vself;
        cBankManager& m = *(cBankSys*)self;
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
        self->mBank[self->cBankSys::mInst] = a;
        self->mPatch[self->cBankSys::mInst] = b;
        cBankManager& m3 = *self;
        cBankMonitor& s3 = m3;
        s3.mBaseVol[m3.mInst] = 0x7F;
        s3.mCurrent[m3.mInst].vol = (s3.mBaseVol[s3.mInst] < 0x7F && s3.mBaseVol[s3.mInst] < 0) ? 0
                : (s3.mBaseVol[s3.mInst] < 0x7F ? (unsigned char)s3.mBaseVol[s3.mInst] : 0x7F);
        cStreamSys& pp = *self;
        float* r = (float*)self->GetCurrAppliedVolumePtr(9, 0);
        pp.mVolControl[pp.mInst] = r;
        return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the start-gate drop and starts the race's music and opening DJ line.
 *
 * Calls cMusicSys_ResumeSong on the music system and cSSXAudio_ResetLastMusicState (mLastMusicState = -1), stores the cAI's AITick in
 * mGruntCycle and plays bank 0, patch 98 (SFX_Play2D, virtual slot 1); when not replaying also bank 0, patch 94
 * at volume 127 with the volume control cSSXAudio_GetCurrAppliedVolumePtr(vself, 9, 0). With mRaceMusicOn set the music
 * system's vtable slot 4 gets 0. Unless play-history event 0 is live: in the game paths kGAMEPATH_SINGLEEVENT and
 * kGAMEPATH_MULTIPLAYER (newRace.cGamePath) cSSXAudio_StartDJIntro; otherwise on the last heat (cGameModeMan bIsLastHeat)
 * cSSXAudio_SpeakPALine8387, cSpeechSys_StartNextSpeech(SpeechSys, 0) and, when cSSXAudio_IsRaceEvent or cSSXAudio_IsSlopestyleEvent is nonzero, mSongAnnouncePending
 * = 1 and mSongAnnounceNum = the current song's value from cMusicSys_GetCurrentSongSedValue; in heat kHeat1 the latter unconditionally, in
 * kHeat2 under the same test. When mRaceMusicOn is 0 it is set to 1 and music slot 4 gets 37 (not replaying), or slot 4
 * gets 37 when replaying with mReplaySongPlaying set. Finally play-history event 0 is moved to 50 ms past the monitor
 * clock and mGateDropHeat records iHeatNum.
 *
 */
void cSSXAudio::CountdownGateDrop()
{
    cSSXAudio* self = this;
    cSSXAudio* base = (cSSXAudio*)this;
    ResumeSong();
    ResetLastMusicState();
    base->mGruntCycle = cAudioInterface_getGame()->AI->AITick;
    SFX_Play2D(0, 98);
    if (ReplayMode() == 0) {
        snd7B0Add(this, 0, 94);
    }
    if (base->mRaceMusicOn != 0) {
        base->SetMusicState(0);
    }
    cBE::getBE()->getInterface(0);
    if (PlayHistoryExists(0, 0) == 0) {
        int gamePath = cBENewRaceInterface_newRace.cGamePath;
        if (gamePath == kGAMEPATH_SINGLEEVENT) {
            this->StartDJIntro();
        } else if (gamePath == kGAMEPATH_MULTIPLAYER) {
            this->StartDJIntro();
        } else {
            int* gameModeMan = (int*)SSXApp->GameModeMan;
            if (gameModeMan[152 / 4] != 0) {
                this->SpeakPALine8387();
                static_cast<cSpeechSys*>(this)->StartNextSpeech(0);
                if (this->IsRaceEvent() != 0 || this->IsSlopestyleEvent() != 0) {
                    base->mSongAnnouncePending = 1;
                    base->mSongAnnounceNum = static_cast<cMusicSys*>(this)->GetCurrentSongSedValue();
                }
            } else {
                int heatNum = gameModeMan[0];
                if (heatNum == cGameModeMan::kHeat1) {
                    base->mSongAnnouncePending = 1;
                    base->mSongAnnounceNum = static_cast<cMusicSys*>(this)->GetCurrentSongSedValue();
                } else if (heatNum == cGameModeMan::kHeat2) {
                    if (this->IsRaceEvent() != 0 || this->IsSlopestyleEvent() != 0) {
                        base->mSongAnnouncePending = 1;
                        base->mSongAnnounceNum = static_cast<cMusicSys*>(this)->GetCurrentSongSedValue();
                    }
                }
            }
        }
    }
    if (base->mRaceMusicOn == 0) {
        if (ReplayMode() == 0) {
            base->mRaceMusicOn = 1;
            base->SetMusicState(37);
        } else if (base->mReplaySongPlaying != 0) {
            base->SetMusicState(37);
        }
    }
    PlayHistoryUpdateTime(0,
                                    mCounter + 50, 0);
    base->mGateDropHeat = *(int*)SSXApp->GameModeMan;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateTimedEvent);
#ifdef SKIP_ASM
// PORT: fptoui is libgcc's float -> unsigned conversion (__fixunssfsi).

/**
 * Plays the countdown beep near the end of a timed event.
 *
 * Only when the game mode is timed (GameModeMan + 0x88) and D_005308D0 bit 9 is clear, never during a replay.
 * Beeps once at 10, 8 and 6 seconds left and every second from 4 down to 1.
 */
void cSSXAudio::UpdateTimedEvent()
{
    if (ReplayMode() != 0) {
        return;
    }
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    if (((char*)gameModeMan) == 0) {
        return;
    }
    int ok = 0;
    if (gameModeMan->bIsTimedEvent != 0) {
        ok = ((cBERules_mRules.MyRules.Flags >> 9) & 1) ^ 1;
    }
    if (!ok && !PC_HOOK_HANDLED(net_finish_clock_sound)) { // PC: online, a Race's countdown (pc/net/leaver.cpp)
        return;
    }
    int elapsedSec = (int)((float)((cAI*)cAudioInterface_getAI())->EventTimerTick * (1.0f / 60.0f));
    int secsLeft = ((int)(fptoui((float)gameModeMan->uiTimeLimit * (1.0f / 60.0f))) - elapsedSec) % 3600;
    PC_HOOK(net_sound_clock, &secsLeft); // PC: online Jam: the local rider's own clock (pc/net/format.cpp)
    if (secsLeft <= 0) {
        return;
    }
    if (secsLeft != mLastTime && secsLeft < 11 && (secsLeft == 10 || secsLeft == 8 || secsLeft == 6 || secsLeft < 5)) {
        cBankMonitor* bankMon = this;
        bankMon->MONITOR_Create(450, &cBankSys::Play2DCallback, GetCurrAppliedVolumePtr(9, 0),
                                0, 78, 0x7F, 0);
    }
    mLastTime = secsLeft;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PauseSFX);
#ifdef SKIP_ASM
/**
 * Pauses all sound effects in the bank monitor, once.
 */
void cSSXAudio::PauseSFX()
{
    if (mSFXPaused == 0) {
        mSFXPaused = 1;
        mPaused = 1;
        BANKMONITOR_Pause();
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ResumeSFX);
#ifdef SKIP_ASM
/**
 * Resumes the paused sound effects and lets the bank monitor and world triggers catch up with the camera.
 */
void cSSXAudio::ResumeSFX()
{
    if (mSFXPaused != 0) {
        mSFXPaused = 0;
        BANKMONITOR_Resume();
        mPaused = 0;
        BANKMONITOR_CameraChange();
        gWorldTriggerManager->TouchAllUsed();
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayIconSound);
#ifdef SKIP_ASM
static inline int sndCED8AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

extern "C" void cSSXAudio_SpeakArcadeMultiplier(cSSXAudio* self, cRider* obj, int n);

/**
 * Plays the sound for a collected icon, and reports multiplier pickups.
 *
 * Icon types keIcon_SpeedBoost, keIcon_TrickBoost, keIcon_TrickMultiplier and keIcon_Points play patches 0x70, 0x71,
 * 0x75 and 0x76 (others 0x74). For keIcon_TrickMultiplier a multiplier of 2, 3, 5 or 10 also calls cSSXAudio_SpeakArcadeMultiplier() with
 * 1, 2, 4 or 8.
 *
 * @param kind  icon type (On Tour eIconType)
 * @param obj  the rider, or 0; a rider that is not a local human plays nothing
 * @param x  the icon's multiplier
 */
void cSSXAudio::PlayIconSound(eIconType kind, cRider* obj, float x)
{
    if (((void*)obj) != 0) {
        bool ok = obj->mIsHuman && obj->mIsLocal;
        if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
            ok = !ok;
        if (!ok) {
            return;
        }
    }
    int id = 116;
    if (kind == keIcon_SpeedBoost) {
        id = 0x70;
    } else if (kind == keIcon_TrickBoost) {
        id = 113;
    } else if (kind == keIcon_TrickMultiplier) {
        id = 117;
    } else if (kind == keIcon_Points) {
        id = 118;
    }
    sndCED8AddVoice(this, 0, id, 9);
    if (kind == keIcon_TrickMultiplier) {
        if (x == 2.0f) {
            this->SpeakArcadeMultiplier(obj, 1);
        } else if (x == 3.0f) {
            this->SpeakArcadeMultiplier(obj, 2);
        } else if (x == 5.0f) {
            this->SpeakArcadeMultiplier(obj, 4);
        } else if (x == 10.0f) {
            this->SpeakArcadeMultiplier(obj, 8);
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateTrackBanks);
#ifdef SKIP_ASM
extern "C" void cSSXAudio_StartTone(cSSXAudio* self);
extern "C" void cSSXAudio_StopTone(cSSXAudio* self, float v);

// On Tour cBankManager::BANK_Used(int): the bank slot holds a loaded bank.
static inline int sndIsOn(cBankInstance* bank)
{
    return bank->mBankStatus == USED;
}

/**
 * Follows the first rider's ground and switches the track sound banks when it changes.
 *
 * When the low byte of its mGroundPolyId differs from mLastPatchRID, a ground material below 22 calls
 * cSSXAudio_StartTone(); other materials stop the tone and both track banks with a 5-second fade.
 */
void cSSXAudio::UpdateTrackBanks()
{
    cRider* rider = ((cAI*)cAudioInterface_getAI())->Riders[0];
    int patchRID = (int)rider->mGroundPolyId;
    int ok = patchRID != -1;
    if (ok) {
        if ((patchRID & 0xFF) != (mLastPatchRID & 0xFF)) {
            mLastPatchRID = (unsigned int)patchRID;
            if (rider->mGroundMaterial < 22) {
                StartTone();
            } else {
                StopTone(5.029984f);

                cBankManager* bankMgr = this;
                cBankMonitor& bm = *bankMgr;
                cBankInstance* banks = bankMgr->mBank;
                int id = sndIsOn(&banks[8]);
                if (id) id = banks[8].mBankHandle; else id = -1;
                bm.BANKMONITOR_StopBank(id, 5.029984f);

                cBankManager* bankMgr2 = this;
                cBankMonitor& bm2 = *bankMgr2;
                cBankInstance* banks2 = bankMgr2->mBank;
                int id2 = sndIsOn(&banks2[9]);
                if (id2) id2 = banks2[9].mBankHandle; else id2 = -1;
                bm2.BANKMONITOR_StopBank(id2, 5.029984f);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StartTone);
#ifdef SKIP_ASM
static inline int sndD370AddVoice(void* vself, int a, int b)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(5, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Starts the track tone: plays bank 9, patch 0 when the track bank is loaded, and marks the tone as playing.
 *
 * When mTrackBankLoaded[1] is set the sound starts with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 5, 0) and its handle
 * goes to mToneHandle. mPlayingTone is set to 1 either way. cSSXAudio_UpdateTrackBanks and cSSXAudio_UpdateTone call it
 * (the latter once the previous tone voice has finished).
 */
void cSSXAudio::StartTone()
{
    if (mTrackBankLoaded[1] != 0) {
        mToneHandle = sndD370AddVoice(this, 9, 0);
    }
    mPlayingTone = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_UpdateTone);
#ifdef SKIP_ASM
/**
 * Restarts the track tone (cSSXAudio_StartTone) once the playing tone voice has finished.
 */
void cSSXAudio::UpdateTone()
{
    if (mPlayingTone != 0) {
        SNDSYS_entercritical();
        int done = SNDover(mToneHandle) != 0;
        SNDSYS_leavecritical();
        if (done) {
            StopTone(0.0f);
            StartTone();
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StopTone);
#ifdef SKIP_ASM
/**
 * Stops the track tone if one is playing.
 *
 * @param FadeTime  fade-out time in seconds (On Tour FadeTime)
 */
void cSSXAudio::StopTone(float FadeTime)
{
    if (mPlayingTone != 0) {
        int idx = mToneHandle;
        if (idx >= 0) {
            BANKMONITOR_StopHandle(idx, 1, FadeTime);
            mToneHandle = -1;
        }
        mPlayingTone = 0;
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_SetBigChallengeStarting__FPv);
#ifdef SKIP_ASM
/**
 * Sets mBigChallengeStarting to 1.
 *
 * The lodge overlay (fe/ovstateenterlodge.cpp) calls it when a big challenge is being started; cSSXAudio_BigChallengeBegin clears it.
 */
void cSSXAudio::SetBigChallengeStarting()
{
    mBigChallengeStarting = 1;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BigChallengeBegin);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: a non-empty `do { ... } while (0)` around the final monitor block; without it $17 / $18 swap. (Before
// the bank chain was real C++ (2026-11-28) it also needed a second pointer local `mon` for the hand vt[4] call; the
// real SetMusicState call doesn't. Scores then: 97.52% UNPOSITIONED plain, 99.61% without the wrapper only; not
// re-measured.) Byte-identical and behaves like the plain form; landed marked under the 2026-11-14 ruling (portable,
// behaviour-preserving steering only); replace it when an honest spelling matches.
// OPTS_Callback handlers handed to cSndPlayOpts: 8-byte pointer-to-member constants.
extern sSndCallback D_004A3648[];

extern sSndCallback D_004A3650_D6E0[] __asm__("D_004A3650");

extern sSndCallback D_004A3658[];

// g++ 2.95 vtable entry for a method taking (self, int).
struct sSndVtVI_D6E0 { short delta; short index; void (*fn)(void*, int); };

extern "C" void* cAudioInterface_getAI();

extern "C" void cSSXAudio_StartLocationMusic(void* self, int a1, int a2, int a3, int a4);

extern "C" void cSSXAudio_PickRandomSong(void* self);

extern "C" void cSSXAudio_EndUberSpin_D6E0(void* self, void* obj) __asm__("cSSXAudio_EndUberSpin");

extern "C" int cMusicSys_GetSongTag(void*);

// cBE interface lookup: cBE_getInterface__Fv takes (be, kind) despite its mangled name.
extern "C" void* cBE_getBE();

extern "C" cBEInterface* cBE_getInterface__Fv(void* be, int kind);

extern "C" void cMonitor_MONITOR_DestroyAll1_D6E0(void* bank, sSndCallback key) __asm__("cMonitor_MONITOR_DestroyAll1");

extern "C" int cMusicSys_IsOverlayArmed(void* monitor);
extern "C" void cMusicSys_ClearOverlayArmed(void* monitor);
extern "C" int cMusicSys_StartOverlay(void* monitor);
extern "C" int cBEMissionInterface_getAudioType(void* iface, int mission);
extern "C" int cSSXAudio_IsMusicRadioMode(void* self);
extern "C" int cSSXAudio_SetLastMusicState_D6E0(void* self, int a1) __asm__("cSSXAudio_SetLastMusicState");

/**
 * Starts the audio of a big challenge (mission): stops rider 0's wipeout and uber-spin sounds and picks the music.
 *
 * Clears mBigChallengeStarting and stops rider 0's wipeout slide and tumble sounds (cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd) and
 * its uber spin (cSSXAudio_EndUberSpin). When cMusicSys_IsOverlayArmed on the music system is nonzero, calls the music system's
 * vtable slot 3 with 8 if cSSXAudio_IsMusicRadioMode is nonzero, then cMusicSys_ClearOverlayArmed. With unk_608C == 2 (a radio mode) it stops
 * there. When the current song's state (cMusicSys_GetSongTag) is 1..3 it destroys the monitors of the three front-end
 * callbacks D_004A3648, D_004A3650 and D_004A3658 (cMonitor_MONITOR_DestroyAll1), calls cSSXAudio_SetLastMusicState(self, 18), cSSXAudio_PickRandomSong and
 * cSSXAudio_StartLocationMusic(self, 0, 0, -1, 0), and returns. Otherwise it stores the mission's audio type
 * (cBEMissionInterface_getAudioType) in mCurBigChallengeType and maps it to a track (1: 33, 2: 34, 3: 38, 0 and 4: -1);
 * when cMusicSys_StartOverlay is nonzero the music system's vtable slot 4 gets the track and mInBigChallenge is set;
 * cMusicSys_ClearOverlayArmed follows.
 *
 * @param mission  the mission id (the script's LocalMissionId)
 */
extern "C" void cSSXAudio_BigChallengeBegin(cSSXAudio* self, int mission)
{
    if (PC_HOOK_HANDLED(career_mission_sound, 0)) return; // PC: a co-op career: the challenge's rider's machine (pc/ctm)
    cMusicSys& bank = *self;
    self->mBigChallengeStarting = 0;
    cSSXAudio_WipeoutSlideEnd((cSSXAudio*)self, ((cAI*)cAudioInterface_getAI())->Riders[0]);
    cSSXAudio_WipeoutTumbleEnd((cSSXAudio*)self, ((cAI*)cAudioInterface_getAI())->Riders[0]);
    cSSXAudio_EndUberSpin_D6E0(((char*)self), 0);
    if (cMusicSys_IsOverlayArmed(&bank) != 0) {
        if (cSSXAudio_IsMusicRadioMode(((char*)self)) != 0) {
            self->SendMusicEvent(8);
        }
        cMusicSys_ClearOverlayArmed(&bank);
    }
    if (self->mRadioModeID == 2) {
        return;
    }
    if ((unsigned int)(self->GetSongTag() - 1) < 3) {
        self->MONITOR_DestroyAll1(D_004A3648[0]);
        self->MONITOR_DestroyAll1(D_004A3650_D6E0[0]);
        self->MONITOR_DestroyAll1(D_004A3658[0]);
        cSSXAudio_SetLastMusicState_D6E0(((char*)self), 18);
        cSSXAudio_PickRandomSong(((char*)self));
        cSSXAudio_StartLocationMusic(((char*)self), 0, 0, -1, 0);
        return;
    }
    int track = -1;
    int kind = cBEMissionInterface_getAudioType(cBE_getInterface__Fv(cBE_getBE(), 10), mission);
    self->mCurBigChallengeType = kind;
    switch (kind) {
    case 1: track = 33; break;
    case 2: track = 34; break;
    case 3: track = 38; break;
    case 0:
    case 4: track = -1; break;
    }
    do {
        if (self->StartOverlay() != 0) {
            self->SetMusicState(track);
            self->mInBigChallenge = 1;
        }
        self->ClearOverlayArmed();
    } while (0);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BigChallengeComplete);
#ifdef SKIP_ASM
static inline int sndD8E0AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Plays the big-challenge (mission) completion audio.
 *
 * When mInBigChallenge is set, the music system's vtable slot 4 gets track 39 and mCurBigChallengeType and
 * mInBigChallenge are cleared. Then bank 0, patch 109 plays with the volume control cSSXAudio_GetCurrAppliedVolumePtr(self, 9, 0) and the
 * DJ event cSSXAudio_SpeakArcadeResult is raised for rider 0 with 1. cWScriptMission_processComplete calls it.
 */
void cSSXAudio::BigChallengeComplete()
{
    if (PC_HOOK_HANDLED(career_mission_sound, 1)) return; // PC: a co-op career: the challenge's rider's machine (pc/ctm)
    if (mInBigChallenge != 0) {
        SetMusicState(39);
        mCurBigChallengeType = 0;
        mInBigChallenge = 0;
    }
    sndD8E0AddVoice(this, 0, 109, 9);
    this->SpeakArcadeResult(((cAI*)cAudioInterface_getAI())->Riders[0], 1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BigChallengeFailed);
#ifdef SKIP_ASM
/**
 * Ends a big-challenge's audio when the challenge is failed or quit.
 *
 * Only acts while mInBigChallenge is set: unless @p keep is set it plays menu sound 0xE (cSSXAudio_MenuSound), stops
 * rider 0's wipeout slide and tumble sounds (cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd) and the uber-spin
 * (cSSXAudio_EndUberSpin), calls virtual slot 4 of MusicSys with track 39, and clears mCurBigChallengeType and
 * mInBigChallenge.
 *
 * @param keep  On Tour's Quit: nonzero skips the failure sound
 */
void cSSXAudio::BigChallengeFailed(bool keep)
{
    if (PC_HOOK_HANDLED(career_mission_sound, 2)) return; // PC: a co-op career: the challenge's rider's machine (pc/ctm)
    if (mInBigChallenge != 0) {
        if (keep == 0) {
            MenuSound(keMenuSoundType_IGOverlayPopup);
        }
        WipeoutSlideEnd(((cAI*)cAudioInterface_getAI())->Riders[0]);
        WipeoutTumbleEnd(((cAI*)cAudioInterface_getAI())->Riders[0]);
        EndUberSpin(0);
        SetMusicState(39);
        mCurBigChallengeType = 0;
        mInBigChallenge = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandPlantSound);
#ifdef SKIP_ASM
static inline int sndDC48AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}

/**
 * Plays the handplant sound (bank 9, patch 0x61) for a local human rider.
 *
 * @param obj  the rider
 */
void cSSXAudio::HandPlantSound(cRider* obj)
{
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        sndDC48AddVoice(this, 0, 97, 9);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_Avalanche);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One cSndPlayOpts mDelay[] entry (reset to 100 / 0 / 90 / 50 on every push).
#define SND_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SND_OPTS_MAX(a, b) ((a) >= (b) ? (a) : (b))

// cSndPlayOpts (prototype class): the play-option stack; push = cur++ and copy def into mCurrent[cur]. The
// allocation tags of its ctor (sound/ps2soundman) name the arrays: ch = mCurrent, p34 = mPosStatic,
// vals = mBaseVol, p3C = mVolControl, p60 = mPtr, p64 = mViewport, p68 = mVanish, p6C = mRadius, p70 = mDelay,
// p74 = mExternalVol, p78 = mMapToMaxVol, p7C = mCloseOnEnd, p80 = mTwoPlayerPan, p84 = mTwoPlayerSide.
// cBankManager as this unit sees it: only its cSndPlayOpts part at 0x1D8 is used here.
// handle lists (tCrowdEventData::tCrowdEventData clears them; tCrowdEventData_GetRandomSample picks from one) and their timing floats.
// cSndPlayOpts::OPTS_Callback (prototype name): sets the handler of the voice being pushed.
// Callees declared by several functions below.

static inline void sndBeginVoice(cSSXAudio* self, int a, int b)
{
    cBankManager* m = &bankSysManager(self);
    cBankMonitor& s = *m;
    m->mInst++;
    s.mCurrent[m->mInst] = m->mDefault;
    m->mPosition[m->mInst] = 0;
    s.mPosStatic[m->mInst] = 0;
    s.mBaseVol[m->mInst] = s.mCurrent[m->mInst].vol;
    s.mVolControl[m->mInst] = 0;
    s.mCallback[m->mInst] = 0;
    s.mPtr[m->mInst] = 0;
    s.mViewport[m->mInst] = 0;
    s.mVanish[m->mInst] = 0;
    s.mRadius[m->mInst] = 0;
    s.mDelay[m->mInst].mCount = 0;
    s.mDelay[m->mInst].mTime = 100;
    s.mDelay[m->mInst].mFeedback = 90;
    s.mDelay[m->mInst].mLevel = 50;
    s.mExternalVol[m->mInst] = 0;
    s.mTwoPlayerPan[m->mInst] = 0;
    s.mTwoPlayerSide[m->mInst] = 0;
    s.mMapToMaxVol[m->mInst] = 0x7F;
    s.mCloseOnEnd[m->mInst] = 1;
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
}

extern "C" int cSSXAudio_GetAvalancheVolume(cSSXAudio* self, tAvalanchePositionalData* blk);
struct sQDEF0 {
    int w[4];
} __attribute__((aligned(16)));
struct sOutDEF0 {
    sQDEF0 q[2];
};
// cAvalanche_getAvalancheDataByPosition returns its record and takes the position by value. The PS2 ABI passes both
// by address (the result's and the position's), which is how this unit calls it; the host calls the by-value form.
#ifdef HOST
extern "C" tAvalanchePositionalData cAvalanche_getAvalancheDataByPosition(t3Vector position);
static inline void cAvalanche_getAvalancheDataByPosition_c(sOutDEF0* out, t3Vector* in)
{
    tAvalanchePositionalData data = cAvalanche::getAvalancheDataByPosition(*in);
    __builtin_memcpy(out, &data, sizeof(*out));
}
#else
extern "C" void cAvalanche_getAvalancheDataByPosition_c(sOutDEF0* out, t3Vector* in) __asm__("cAvalanche_getAvalancheDataByPosition");
#endif /* HOST */

/**
 * Starts (reference-counted) or stops the avalanche rumble loop that follows the avalanche near the focus rider.
 *
 * With @p on set, the first start (mAvalancheInstanceCount becomes 1) takes the focus rider (view 0 when replaying),
 * keeps its AI index (cRider vtable slot 7) in mpAvalancheRiderIndex, fills mAvalancheData from its position (slot 5)
 * through cAvalanche_getAvalancheDataByPosition and plays bank 8, patch 2 with the volume cSSXAudio_GetAvalancheVolume(mAvalancheData), the volume control
 * cSSXAudio_GetCurrAppliedVolumePtr(vself, 5, 0), mAvalancheData's position to follow, a 3D radius of 100 (cSndPlayOpts_OPTS_Radius), the callback
 * cSSXAudio_HandleAvalanche, the rider's view (cSSXAudio_GetClosestCamera1) and mExternalVol 1; the handle goes to
 * mAvalancheLoopHandle. With @p on clear, the last stop (count back to 0) stops that handle (mode 1, fade 2.0),
 * destroys the bank monitor's instances with that callback (its vtable slot 3) and resets mAvalancheHitHandles[0..2] to
 * -1. The peak3 comment above it ("Grind/ride loop sound") is wrong: visualfx/avalanche.cpp calls it.
 *
 * @param on  nonzero to start, 0 to stop
 */
void cSSXAudio::Avalanche(bool on)
{
    if (on != 0) {
        if (++mAvalancheInstanceCount == 1) {
            int id = -1;
            if (ReplayMode() != 0) {
                id = 0;
            }
            cRider* rider = GetFocusRider(id);
            mpAvalancheRiderIndex = rider->getAIIndex();
            {
                t3Vector* riderPos = (t3Vector*)rider->getPosition();
                sOutDEF0 out;
                t3Vector pos;
                pos.x = riderPos->x;
                pos.y = riderPos->y;
                pos.z = riderPos->z;
                cAvalanche_getAvalancheDataByPosition_c(&out, &pos);
                *(sOutDEF0*)&mAvalancheData = out;
            }
            sndBeginVoice(this, 8, 2);
            cStreamSys* streamSys = this;
            int volume = GetAvalancheVolume(&mAvalancheData);
            cBankManager& volManager = *streamSys;
            cBankMonitor& volOpts = volManager;
            volOpts.mBaseVol[volManager.mInst] = volume;
            volOpts.mCurrent[volManager.mInst].vol
                    = (volOpts.mBaseVol[volOpts.mInst] < 0x7F && volOpts.mBaseVol[volOpts.mInst] < 0) ? 0
                    : (volOpts.mBaseVol[volOpts.mInst] < 0x7F ? (unsigned char)volOpts.mBaseVol[volOpts.mInst]
                    : 0x7F);
            cStreamSys* pp = this;
            float* volControl = (float*)GetCurrAppliedVolumePtr(5, 0);
            pp->mVolControl[pp->mInst] = volControl;
            {
                cBankManager* levelManager = &streamBankManager(*this);
                levelManager->mPosition[levelManager->mInst] = &mAvalancheData.m_averagePosition;
            }
            streamBankManager(*this).OPTS_Radius(100.0f, -1.0f);
            ::OPTS_Callback(streamBankManager(*this), static_cast<tSndCallback>(&cSSXAudio::HandleAvalanche));
            {
                cStreamSys* pq = this;
                int viewIndex = GetClosestCamera1(rider);
                pq->mViewport[pq->mInst] = viewIndex;
            }
            streamBankManager(*this).mExternalVol[streamBankManager(*this).mInst] = 1;
            mAvalancheLoopHandle = SFX_End();
        }
    } else {
        if (--mAvalancheInstanceCount == 0) {
            streamBankManager(*this).BANKMONITOR_StopHandle(mAvalancheLoopHandle, 1, 2.0f);
            cBankManager* mg = &streamBankManager(*this);
            mg->BANKMONITOR_DestroyAll1(static_cast<tSndCallback>(&cSSXAudio::HandleAvalanche));
            for (int i = 2; i >= 0; i--) {
                mAvalancheHitHandles[i] = -1;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_GetAvalancheVolume);
#ifdef SKIP_ASM
/**
 * Returns the avalanche loop volume (0..127) for an avalanche's positional data.
 *
 * Computes (100 - m_distance * 0.01) * 1.27 * m_averageScale, scales it by 8.466667 and clamps the integer to 0..127.
 *
 * @param snd_  the avalanche data (tAvalanchePositionalData: m_averageScale at 0x10, m_distance at 0x14)
 * @return the volume, 0..127
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cSSXAudio::GetAvalancheVolume(tAvalanchePositionalData* snd_)
{
    float volume = (100.0f - snd_->m_distance * 0.01f) * 1.27f * snd_->m_averageScale;
    int n = (int)(volume * 8.466667f);
    if (n > 127)
        n = 127;
    if (n < 0)
        n = 0;
    volume = n;
    return (int)volume;
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_HandleAvalanche);
#ifdef SKIP_ASM
#ifdef HOST
static inline void cAvalanche_getAvalancheDataByPosition(tAvalanchePositionalData* out, float* pos)
{
    t3Vector position(pos[0], pos[1], pos[2]);
    *out = cAvalanche::getAvalancheDataByPosition(position);
}
#else
extern "C" void cAvalanche_getAvalancheDataByPosition(void *, float *);
#endif /* HOST */


/**
 * Updates the avalanche loop's voice: refreshes mAvalancheData around the avalanche rider and resets the volume.
 *
 * When mpAvalancheRiderIndex is below the cAI's NumberOfRidersAllocated, rebuilds mAvalancheData from that rider's
 * position (getPosition, through cAvalanche_getAvalancheDataByPosition) and stores
 * cSSXAudio_GetAvalancheVolume(mAvalancheData) into the voice's mBaseVol (its volume). cSSXAudio_Avalanche installs it
 * as the loop's callback.
 *
 * @param voice  the playing voice (cBankMonitorInstance)
 */
void cSSXAudio::HandleAvalanche(cBankMonitorInstance* voice, float)
{
    if (mpAvalancheRiderIndex < ((cAI*)cAudioInterface_getAI())->NumberOfRidersAllocated) {
        tAvalanchePositionalData positional;
        float riderPos[3];
        tAvalanchePositionalData* dst = &(*(&mAvalancheData));
        cRider* rider = ((cAI*)cAudioInterface_getAI())->Riders[mpAvalancheRiderIndex];
        float* pos = (float*)rider->getPosition();
        riderPos[0] = pos[0];
        riderPos[1] = pos[1];
        riderPos[2] = pos[2];
        cAvalanche_getAvalancheDataByPosition(&positional, riderPos);
        (*(&mAvalancheData)) = positional;
        voice->mBaseVol = GetAvalancheVolume(dst);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AvalancheGroundHit__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: called with the position of each avalanche ground hit.
 *
 * tActiveAvalanche_update calls it for every avalanche event that fires and every sound cue it reaches.
 */
void cSSXAudio::AvalancheGroundHit()
{
}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_AvalancheObjectHit);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function; the retail image has no call or data reference to it).
 */
void cSSXAudio::AvalancheObjectHit() {

}
#endif
//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_BonusSFX);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty function; the retail image has no call or data reference to it).
 */
void cSSXAudio::BonusSFX() {

}
#endif

//100%
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_ResetWipeoutRecoverHit);
#ifdef SKIP_ASM
/**
 * Resets the wipeout-recover progress of a rider's view: mLastWipeoutRecoverPercent[mViewIndex] = 0.
 *
 * cWipeoutControl_gainFocus calls it when a wipeout starts; cSSXAudio_PlayWipeoutRecoverHit compares against it.
 *
 * @param rider  the rider (cRider)
 */
void cSSXAudio::ResetWipeoutRecoverHit(cRider* rider)
{
    int idx = rider->mViewIndex;
    PC_HOOK(snd_player_view, (struct cRider*)rider, &idx); // PC: spectating, the watched rider's view (pc/net)
    mLastWipeoutRecoverPercent[idx] = 0;

}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayWipeoutRecoverHit);
#ifdef SKIP_ASM
#define SND_E590_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_E590_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int sndE590AddVoice(void* vself, int a, int b, int type, unsigned short pitch)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_E590_MAX(0, SND_E590_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    cBankManager& m3 = *self;
    m3.mCurrent[m3.mInst].pitchmult = pitch;
    return ((cBankSys*)self)->SFX_End();
}



/**
 * Plays a wipeout-recovery button hit for a local human rider, pitched up as the recovery progresses.
 *
 * The pitch uses the lower of @p x and the previous value for that view; @p x is then stored. Not during a
 * replay.
 *
 * @param obj  the rider
 * @param x  recovery progress (On Tour percent)
 */
void cSSXAudio::PlayWipeoutRecoverHit(cRider* obj, float x)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        int idx = obj->mViewIndex;
        PC_HOOK(snd_player_view, (struct cRider*)obj, &idx); // PC: spectating, the watched rider's view (pc/net)
        float prev = mLastWipeoutRecoverPercent[idx];
        unsigned short pitch = (int)(MinOf(x, prev) * 5.0f) * 80 + 0x1000;
        sndE590AddVoice(this, 0, 95, 9, pitch);
        mLastWipeoutRecoverPercent[idx] = x;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_PlayWipeoutRecoverFull);
#ifdef SKIP_ASM
#define SND_E970_MIN(a, b) ((a) < (b) ? (a) : (b))
#define SND_E970_MAX(a, b) ((a) > (b) ? (a) : (b))

static inline int sndE970AddVoice(void* vself, int a, int b, int type)
{
    cSSXAudio* self = (cSSXAudio*)vself;
    cBankManager& m = *(cBankSys*)self;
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
    self->mBank[self->cBankSys::mInst] = a;
    self->mPatch[self->cBankSys::mInst] = b;
    cBankManager& m2 = *self;
    cBankMonitor& s2 = m2;
    s2.mBaseVol[m2.mInst] = 0x7F;
    s2.mCurrent[m2.mInst].vol = SND_E970_MAX(0, SND_E970_MIN(s2.mBaseVol[s2.mInst], 0x7F));
    cStreamSys& pp = *self;
    float* r = (float*)self->GetCurrAppliedVolumePtr(type, 0);
    pp.mVolControl[pp.mInst] = r;
    return ((cBankSys*)self)->SFX_End();
}


/**
 * Plays the full-recovery sound once per recovery for a local human rider, except during a replay.
 *
 * @param obj  the rider
 */
void cSSXAudio::PlayWipeoutRecoverFull(cRider* obj)
{
    if (ReplayMode() != 0) {
        return;
    }
    bool ok = obj->mIsHuman && obj->mIsLocal;
    if (PC_HOOK_HANDLED(snd_player, (struct cRider*)obj, __func__)) // PC: spectating, the watched rider's (pc/net)
        ok = !ok;
    if (ok) {
        int idx = obj->mViewIndex;
        PC_HOOK(snd_player_view, (struct cRider*)obj, &idx); // PC: spectating, the watched rider's view (pc/net)
        if (mLastWipeoutRecoverPercent[idx] == 1.0f) {
            return;
        }
        sndE970AddVoice(this, 0, 0x60, 9);
        mLastWipeoutRecoverPercent[idx] = 1.0f;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ssxSFX", cSSXAudio_StopRiderLoops);
#ifdef SKIP_ASM
/**
 * Stops rider 0's looping sounds: the wipeout slide and tumble, the uber spin and the turbo.
 *
 * Calls cSSXAudio_WipeoutSlideEnd, cSSXAudio_WipeoutTumbleEnd and cSSXAudio_EndUberSpin for the cAI's rider 0; while mTurboRef is above 0 it
 * stops mTurboHandle (cBankMonitor_BANKMONITOR_StopHandle, mode 1, fade 0) and clears mTurboRef. cGame_update and
 * cGame_updateUI call it when they bring up overlay 34.
 */
void cSSXAudio::StopRiderLoops()
{
    WipeoutSlideEnd(((cAI*)cAudioInterface_getAI())->Riders[0]);
    WipeoutTumbleEnd(((cAI*)cAudioInterface_getAI())->Riders[0]);
    EndUberSpin(0);
    if (mTurboRef > 0) {
        BANKMONITOR_StopHandle(mTurboHandle, 1, 0.0f);
        mTurboRef = 0;
    }
}
#endif
