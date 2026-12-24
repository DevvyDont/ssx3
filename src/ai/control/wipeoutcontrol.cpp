#include "common.h"
#include "minmax.h"
#include "pc_hook.h"
#include "vu0.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "main/gameviewman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "animation/animsequencer.h"
#include "ai/controlcmd.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
#include "vtable.h"
#include "animation/animmodel.h"
#include "ai/computer.h"
#include "replay/frameptr.h"
#include "bx/math3d.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "placementnew.h"
#include "units.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"
#include "sound/audiointerface.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
extern "C" int AITick();
struct cRider;
// t4Vector with an element-wise constructor.
struct t4VectorInit : t4Vector
{
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

extern t4VectorInit t4vect_Origin_12BE20 __asm__("t4vect_Origin");
extern char t4vect_Zero_view[] __asm__("t4vect_Zero");
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_gainFocus);
#ifdef SKIP_ASM
// [U] the wipeout handler passes the rider's mMetrix->Totals as the last argument.
extern void* cWScriptMan_TheWScriptMan;




/**
 * Enters the wipeout control: clears the power-up timers and recovery, and snapshots the hip and board poses.
 *
 * Zeroes mPowerUpBoostTimer, mPowerUpTrickTimer, IsNewImpact and RecoverPercent, clears the audio word of the rider's
 * view (cSSXAudio_ResetWipeoutRecoverHit), copies the hip and board-child bone poses (plus mModelOffset) into
 * RiderPrevPose and BoardPrevPose, and sets RiderState kRS_Launch. When
 * cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2) is kANCAT_WHitNoBoard it calls cWipeoutMotion_throwItem (rider
 * velocity, no spin, BoardPrevPose) and clears LegIK. Then notifies the replay (cReplay_eventWipeout) and queues
 * world-script op 0x70004 (cWScriptMan_eventWipeout).
 */
void cWipeoutControl::gainFocus()
{
    tPose* boardPrevPose = &(*(&BoardPrevPose));
    mPowerUpTrickTimer = 0.0f;
    mPowerUpBoostTimer = 0.0f;
    IsNewImpact = 0;
    RecoverPercent = 0.0f;
    cAudioInterface_bxAudio()->ResetWipeoutRecoverHit(this);
    cRider* rider = this;
    // a bone (pos, rot) is a pose (P, Q): copied whole
    RiderPrevPose = *(tPose*)&rider->mAnimModel->bones[rider->mBoneHips];
    BoardPrevPose = *(tPose*)&rider->mAnimModel->bones[rider->mBoneBoardChild];
    Vec4AddInPlaceSplitNoClobber(RiderPrevPose.P, mModelOffset);
    Vec4AddInPlaceSplitNoClobber(BoardPrevPose.P, mModelOffset);
    RiderState = kRS_Launch;
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WHitNoBoard)
    {
        mRiderHandler->throwItem(((&mVelocity)),
                (t4Vector*)t4vect_Zero_view, boardPrevPose);
        LegIK = 0.0f;
    }
    SSXApp->Game->Replay->eventWipeout(mAIIndex, mMetrix->Totals);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->eventWipeout();
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cWipeoutControl_updateAir(cWipeoutControl* self);
extern "C" void cWipeoutControl_updateGround(cWipeoutControl* self);
extern "C" void cWipeoutControl_updateRecover(cWipeoutControl* self);
extern "C" void cWipeoutControl_updateStuck(cWipeoutControl* self);


/**
 * Runs the wipeout control for one tick: reset check, the recovery button meter, then the wipeout state.
 *
 * Stops any boost; returns early when cRider_checkForReset() (command bit 12 = reset input) starts a reset. Unless
 * recovering (RiderState kRS_Recover), RecoverPercent decays toward 0 by 0.00417 per tick and each tick with bit 13 set
 * adds 17/60 (8/60 for mWipeoutRecoveryMode kWRM_Slower, 34/60 for kWRM_Faster) with a recover-hit or, at 1.0,
 * recover-full sound. Then by RiderState: updateLaunch, updateAir, updateGround, updateRecover or updateStuck.
 *
 * @param input  the wipeout command word (On Tour tWipeoutCmd)
 */
// Decays or charges the AI's 0x70 meter (updating its sound), then runs the current state's handler.
void cWipeoutControl::update(const tWipeoutCmd& input)
{
    setupBoostWarp(false, false);
    if (checkForReset((*(int*)&input >> 12) & 1, eAR_None)) {
        return;
    }
    bool isRecovering = RiderState == kRS_Recover;
    if (!isRecovering) {
        float prevRecover = RecoverPercent;
        float newRecover;
        if (prevRecover > 0.0041698627f) {
            newRecover = prevRecover - 0.0041698627f;
        } else {
            newRecover = 0.0f;
            if (prevRecover < -0.0041698627f) {
                newRecover = prevRecover + 0.0041698627f;
            }
        }
        RecoverPercent = newRecover;
        if (input.Recover) {
            float rate = 17.002617f;
            switch (mWipeoutRecoveryMode) {
            case kWRM_Slower:
                rate = 8.001495f;
                break;
            case kWRM_Faster:
                rate = 34.002766f;
                break;
            }
            RecoverPercent += rate * (1.0f / 60.0f);
            if (RecoverPercent >= 1.0f) {
                cAudioInterface_bxAudio()->PlayWipeoutRecoverFull(this);
            } else {
                cAudioInterface_bxAudio()->PlayWipeoutRecoverHit(this, RecoverPercent);
            }
        }
    }
    switch (RiderState) {
    case kRS_Launch:
        updateLaunch();
        break;
    case kRS_Air:
        this->updateAir();
        break;
    case kRS_Ground:
        this->updateGround();
        break;
    case kRS_Recover:
        updateRecover();
        break;
    case kRS_Stuck:
        updateStuck();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateLaunch);
#ifdef SKIP_ASM
extern "C" void cWipeoutControl_playWipeoutHitTransitionAnim(cWipeoutControl* self);

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorInit Sub_12CD20(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorInit Scale_12CD20(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorInit QuatMul_12CD20(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorInit Conj_12CD20(const tPose& p)
{
    t4VectorInit r;
    r.w = p.Q.w;
    r.x = p.Q.x;
    r.y = p.Q.y;
    r.z = p.Q.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

/**
 * Runs the launch phase of a wipeout (RS_Launch): when the crash clip ends, throws the body and switches to
 * the air or ground tumble.
 *
 * When the main-channel (2) clip completes, an angular velocity from the last two poses of the hips bone (mBoneHips)
 * goes to cWipeoutMotion_throwRider() with the rider's unchanged mVelocity; a kANCAT_WHitLoseBoard clip also throws the
 * board from the mBoneBoardChild poses (cWipeoutMotion_throwItem). RiderState then becomes RS_Air or RS_Ground from the
 * wipeout motion's state, the hit-transition clip plays, and on the ground the slide sound
 * (cSSXAudio_WipeoutSlideStart, categories kANCAT_WSlide / kANCAT_WSlideNoBoard) or the tumble sound
 * (cSSXAudio_WipeoutTumbleStart) starts. Before that, the two poses and the clip progress are recorded each tick while
 * the progress is below 0.95. A linear hip velocity is also computed but never used (On Tour's calcVelFromAnim,
 * inlined).
 */
void cWipeoutControl::updateLaunch()
{
    cRider* rider = this;
    tPose* nodes = (tPose*)rider->mAnimModel->bones;
    tPose* pose = &nodes[rider->mBoneHips];
    tPose* boardPose = &nodes[rider->mBoneBoardChild];
    float framePercent = rider->mRiderAnim->getCurrentAnimFramePercent(2);
    if (mRiderAnim->isCurrentAnimEndFlag(2))
    {
        cAnimSequence* an = mRiderAnim->getCurrentAnimSequence(2);
        float rate = an->TimeScale;
        float invDeltaTime = rate / ((framePercent - PrevFramePercent) * an->SubAnims[0].TotalTime);
        t4VectorInit vel = Scale_12CD20(Scale_12CD20(Sub_12CD20(pose->P, RiderPrevPose.P),
                                                     mRiderAnim->FrameRateFactor), invDeltaTime);
        float doubleInvDeltaTime = invDeltaTime + invDeltaTime;
        t4VectorInit deltaQuat = Sub_12CD20(pose->Q, RiderPrevPose.Q);
        t4VectorInit angVelQuat = QuatMul_12CD20(deltaQuat, Conj_12CD20(*pose));
        t4VectorInit angvel = Scale_12CD20(t4VectorInit(angVelQuat.x, angVelQuat.y, angVelQuat.z, 0.0f),
                                           doubleInvDeltaTime);
        mRiderHandler->throwRider(mVelocity, angvel);
        if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WHitLoseBoard)
        {
            vel = Scale_12CD20(Scale_12CD20(Sub_12CD20(boardPose->P, BoardPrevPose.P),
                                            mRiderAnim->FrameRateFactor), invDeltaTime);
            deltaQuat = Sub_12CD20(boardPose->Q, BoardPrevPose.Q);
            angVelQuat = QuatMul_12CD20(deltaQuat, Conj_12CD20(*boardPose));
            angvel = Scale_12CD20(t4VectorInit(angVelQuat.x, angVelQuat.y, angVelQuat.z, 0.0f), doubleInvDeltaTime);
            mRiderHandler->throwItem(&vel, &angvel, boardPose);
        }
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)
        {
            RiderState = kRS_Air;
            playWipeoutHitTransitionAnim();
        }
        else
        {
            RiderState = kRS_Ground;
            playWipeoutHitTransitionAnim();
            if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlide ||
                mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlideNoBoard)
                cAudioInterface_bxAudio()->WipeoutSlideStart((this));
            else
                cAudioInterface_bxAudio()->WipeoutTumbleStart((this));
        }
        return;
    }
    if (framePercent < 0.95f)
    {
        PrevFramePercent = framePercent;
        (*(&RiderPrevPose)) = *pose;
        (*(&BoardPrevPose)) = *boardPose;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateGround);
#ifdef SKIP_ASM
extern "C" void cWipeoutControl_playWipeoutAirAnim(cWipeoutControl* self);
extern "C" void cWipeoutControl_playWipeoutGroundAnim(cWipeoutControl* self);
extern "C" void cWipeoutControl_playWipeoutGroundRecoverAnim(cWipeoutControl* self);
extern "C" void cWipeoutControl_playWipeoutStuckAnim(cWipeoutControl* self);
extern "C" float cWipeoutControl_chooseTumbleAnimRate(cWipeoutControl* self);


static inline bool aiOk_12D160(void* vself)
{
    cWipeoutControl* self = (cWipeoutControl*)vself;
    return self->mFinishTime >= 0.0f;
}

static inline int aiIsOne_12D160(char* vr)
{
    cRider* r = (cRider*)vr;
    return r->mUseRootPoseOverride == 1;
}

static inline float aiRatio_12D160(float v, float hi)
{
    float t = 0.0f;
    if (v >= 0.0f)
    {
        t = 1.0f;
        if (v <= hi)
            t = v / hi;
    }
    return t;
}


/**
 * Runs the ground phase of a wipeout (RS_Ground): slides or tumbles until the rider can get up, sticks, or is
 * airborne again.
 *
 * Every tick: camera shake for a local rider with a view (eCST_Wipeout, km/h / 100 capped at 1), rumble at half the
 * tumble rate, and a new impact becomes a vibration bump that ends the tick. A detached board (mUseRootPoseOverride ==
 * 1) under 1 km/h goes to RS_Stuck. After the clip ends (at once for kANCAT_WSlide / kANCAT_WSlideNoBoard), a full
 * recovery meter or finished race, or an attached board under 25 km/h (60 km/h for kANCAT_WTumble), gets the rider up
 * (RS_Recover, the recover event cRider_flagEventWipeoutRecover, a long grunt for kANCAT_WTumble); on eST_Rock_WipeOut
 * it instead resets (eAR_UberWipeout) when recovery is allowed or goes to RS_Stuck under 10 km/h, and a detached board
 * resets once recovery is allowed. An airborne wipeout motion goes to RS_Air; otherwise a finished clip re-runs
 * playWipeoutGroundAnim(). These changes stop the slide and tumble sounds, which also stop on rock between 10 km/h and
 * the get-up limit although the state stays RS_Ground.
 */
void cWipeoutControl::updateGround()
{
    cRider* rider = this;
    float speed = Vec4Length(*(&rider->mVelocity));
    if (rider->mViewIndex >= 0)
    {
        float speedScalar = speed * 0.036f;
        float shakeRatio = aiRatio_12D160(speedScalar, 100.0f);
        cRider* rider2 = this;
        if (rider2->mIsLocal != 0)
        {
            SSXApp->Game->ViewMan->PlayerCamera[rider2->mViewIndex]->shakeCamera(4, shakeRatio, 0.0f);
        }
    }
    float k = chooseTumbleAnimRate();
    {
        cRider* rider3 = this;
        rider3->vibrationRumble(k * 0.5f);
    }
    if (IsNewImpact != 0)
    {
        IsNewImpact = 0;
        cRider* rider4 = this;
        rider4->vibrationBump(Vec4Length(*(&LatestImpact)));
        return;
    }
    if (aiIsOne_12D160((char*)static_cast<cRider*>(this)) && speed < kph2cps(1.0f))
    {
        playWipeoutStuckAnim();
        RiderState = cWipeoutControl::kRS_Stuck;
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
        return;
    }
    if (mRiderAnim->isCurrentAnimEndFlag(2) == 0 &&
        mRiderAnim->getCurrentAnimCategory(2) != kANCAT_WSlide &&
        mRiderAnim->getCurrentAnimCategory(2) != kANCAT_WSlideNoBoard)
        return;
    float lim = kph2cps(25.0f);
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WTumble)
        lim = kph2cps(60.0f);
    int fast = RecoverPercent >= 1.0f || aiOk_12D160(this);
    if ((!aiIsOne_12D160((char*)static_cast<cRider*>(this)) && speed < lim) || fast)
    {
        if (mSurfaceType == eST_Rock_WipeOut || aiIsOne_12D160((char*)static_cast<cRider*>(this)))
        {
            if (fast)
            {
                checkForReset(0, eAR_UberWipeout);
                flagEventWipeoutRecover(true);
            }
            else if (speed < kph2cps(10.0f))
            {
                playWipeoutStuckAnim();
                RiderState = cWipeoutControl::kRS_Stuck;
            }
        }
        else
        {
            flagEventWipeoutRecover(fast);
            if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WTumble)
                cAudioInterface_bxAudio()->PlayGrunt(this, keCharGruntLength_Long, false);
            playWipeoutGroundRecoverAnim();
            RiderState = cWipeoutControl::kRS_Recover;
        }
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
    }
    else if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air)
    {
        playWipeoutAirAnim();
        RiderState = cWipeoutControl::kRS_Air;
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
    }
    else
    {
        if (mRiderAnim->isCurrentAnimEndFlag(2) != 0)
            playWipeoutGroundAnim();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateAir);
#ifdef SKIP_ASM
extern "C" void cWipeoutControl_playWipeoutAirRecoverAnim(cWipeoutControl* self);
extern "C" void cWipeoutControl_playWipeoutGroundImpactAnim(cWipeoutControl* self);



static inline bool aiOk_12D4E8(void* vself)
{
    cWipeoutControl* self = (cWipeoutControl*)vself;
    return self->mFinishTime >= 0.0f;
}

static inline int aiIsOne_12D4E8(char* vr)
{
    cRider* r = (cRider*)vr;
    return r->mUseRootPoseOverride == 1;
}

/**
 * Runs the airborne phase of a wipeout (RS_Air): handles the body's landing impacts and starts the recovery
 * once it is allowed.
 *
 * Updates the tumble rate first (result unused). A new impact becomes a vibration bump; if the wipeout motion is on the
 * ground, a head-on hit on flat ground (mGroundNormal z > 0.9, impact within about 25 degrees of straight down into it)
 * goes to RS_Stuck and keeps only the normal part of mVelocity, else RS_Ground starts with the ground-impact clip and
 * slide sound (categories kANCAT_WSlide / kANCAT_WSlideNoBoard) or the ground tumble at the same progress and the
 * tumble sound; both play the wipeout-hit sound (cSSXAudio_WipeoutHit). Without an impact, once the clip ends (at once
 * for kANCAT_WSlide / kANCAT_WSlideNoBoard): a full meter or finished race recovers (RS_Recover) or, with the board
 * detached, resets (eAR_UberWipeout); else a grounded wipeout motion goes to RS_Ground and a finished air clip is
 * re-picked.
 */
void cWipeoutControl::updateAir()
{
    chooseTumbleAnimRate();
    if (IsNewImpact != 0)
    {
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground)
        {
            if (mGroundNormal.z > 0.9f &&
                Vec4Dot(*(&LatestImpact), *(&mGroundNormal)) <
                    Vec4Length(*(&LatestImpact)) * -0.9f)
            {
                playWipeoutStuckAnim();
                cRider* rider2 = this;
                t4Vector normalVel = Vec4ScaleNoClobber(*(&rider2->mGroundNormal),
                    Vec4Dot(*(&rider2->mGroundNormal), *(&rider2->mVelocity)));
                *(&rider2->mVelocity) = normalVel;
                RiderState = cWipeoutControl::kRS_Stuck;
            }
            else
            {
                if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlide ||
                    mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlideNoBoard)
                {
                    playWipeoutGroundImpactAnim();
                    cAudioInterface_bxAudio()->WipeoutSlideStart(this);
                }
                else
                {
                    float framePercent = mRiderAnim->getCurrentAnimFramePercent(2);
                    playWipeoutGroundAnim();
                    float animDuration = mRiderAnim->getCurrentAnimSequence(2)->SubAnims[0].TotalTime;
                    mRiderAnim->getCurrentAnimSequence(2)->setSubAnimTime(0, animDuration * framePercent);
                    cAudioInterface_bxAudio()->WipeoutTumbleStart(this);
                }
                RiderState = cWipeoutControl::kRS_Ground;
            }
            cAudioInterface_bxAudio()->WipeoutHit(this);
        }
        IsNewImpact = 0;
        cRider* rider3 = this;
        rider3->vibrationBump(Vec4Length(*(&LatestImpact)));
        return;
    }
    if (mRiderAnim->isCurrentAnimEndFlag(2) != 0 ||
        mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlide ||
        mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlideNoBoard)
    {
        int fast = RecoverPercent >= 1.0f || aiOk_12D4E8(this);
        if (fast)
        {
            if (!aiIsOne_12D4E8((char*)static_cast<cRider*>(this)))
            {
                flagEventWipeoutRecover(fast);
                playWipeoutAirRecoverAnim();
                RiderState = cWipeoutControl::kRS_Recover;
            }
            else
            {
                checkForReset(0, eAR_UberWipeout);
                flagEventWipeoutRecover(true);
            }
        }
        else if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground)
        {
            playWipeoutGroundAnim();
            RiderState = cWipeoutControl::kRS_Ground;
        }
        else if (mRiderAnim->isCurrentAnimEndFlag(2) != 0)
        {
            playWipeoutAirAnim();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateRecover);
#ifdef SKIP_ASM
/**
 * Runs the get-up phase of a wipeout (RS_Recover) and hands the rider back to normal control when the
 * recovery clip ends.
 *
 * A new impact gives a vibration bump and the landing sound (cSSXAudio_Land, 0 boost). While the wipeout
 * motion is on the ground the rumble is 2 * (1 - clip progress). When the main clip completes, on the ground
 * it plays semantic 5 and requests CS_Cruise and MS_Ground; in the air it starts a new takeoff in the trick
 * score (cRiderMetrix_evTakeoff, flag: IsRidingFakie differs from IsGoofyStance), plays the air cycle 0x11F and requests
 * CS_Spin and MS_Air.
 */
void cWipeoutControl::updateRecover()
{
    if (IsNewImpact != 0)
    {
        IsNewImpact = 0;
        cRider* rider = this;
        rider->vibrationBump(Vec4Length(*(&LatestImpact)));
        cAudioInterface_bxAudio()->Land(this, 0.0f);
    }
    cRider* rider = this;
    if (rider->mRiderHandler->WipeoutMotionState == 0)
    {
        // rider->vibrationRumble((1 - frame percent) * 2), written out: retail keeps the table (not the slot's
        // address, as g++ does for the virtual call) in a register across the argument's call.
#if RETAIL_VTABLES
        sVEntry<void(void*, float)>* vt = (sVEntry<void(void*, float)>*)VPTR_AT(rider, sizeof(cRiderState));
        void* thisp = vthis(rider, vt[kRiderVt_vibrationRumble]);
        float percentLeft = 1.0f - rider->mRiderAnim->getCurrentAnimFramePercent(2);
        vt[kRiderVt_vibrationRumble].fn(thisp, percentLeft + percentLeft);
#else
        float percentLeft = 1.0f - rider->mRiderAnim->getCurrentAnimFramePercent(2);
        rider->vibrationRumble(percentLeft + percentLeft);
#endif /* RETAIL_VTABLES */
    }
    if (mRiderAnim->isCurrentAnimEndFlag(2) != 0)
    {
        cRider* rider2 = this;
        if (rider2->mRiderHandler->WipeoutMotionState == 0)
        {
            rider2->mRiderAnim->play(5, false, -1.0f);
            setControlState(0);
            setMotionState(0);
        }
        else
        {
            rider2->mMetrix->evTakeoff(rider2->IsRidingFakie != rider2->IsGoofyStance, false);
            mRiderAnim->play(287, false, -1.0f);
            setControlState(5);
            setMotionState(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateStuck);
#ifdef SKIP_ASM
static inline int AiCheck_0012D9D8(char* vrider)
{
    cRider* rider = (cRider*)vrider;
    return rider->mFinishTime >= 0.0f;
}

/**
 * Runs the stuck phase of a wipeout (RS_Stuck): ends it with a reset when the stuck clip finishes or recovery
 * is allowed.
 *
 * Recovery is allowed when RecoverPercent >= 1 or the race is finished (mFinishTime >= 0). Then cRider_flagEventWipeoutRecover
 * (probably On Tour's flagEventWipeoutRecover; the RECOVERED! bonus only when recovery was allowed) runs,
 * followed by cRider_checkForReset() with eAR_Stuck (2).
 */
void cWipeoutControl::updateStuck()
{
    int flag = 0;
    if (RecoverPercent >= 1.0f || AiCheck_0012D9D8((char*)static_cast<cRider*>(this)))
    {
        flag = 1;
    }
    if (mRiderAnim->isCurrentAnimEndFlag(2) || flag)
    {
        flagEventWipeoutRecover(flag);
        checkForReset(0, eAR_Stuck);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutHitTransitionAnim);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Swaps the crash clip on the main channel for the matching tumble clip, the air or the ground variant.
 *
 * Crash semantics kAID_WH_GrndFromLeft2RollRight .. kAID_WH_NB_LandOnFace2FwdFaceDown map to air tumbles
 * kAID_WA_RollRight .. kAID_WA_NB_FwdFaceDown when RiderState is RS_Air, else to ground tumbles kAID_WG_RollRight ..
 * kAID_WG_NB_FwdFaceDown (several crash clips share a tumble). A changed clip is played (blend -1) and its rate set
 * with cWipeoutControl_chooseTumbleAnimRate().
 */
// Maps the rider's layer-2 animation to its base (or alternate) variant and replays it.
void cWipeoutControl::playWipeoutHitTransitionAnim()
{
    bool isAir = RiderState == kRS_Air;
    int cur = mRiderAnim->getCurrentAnimID(2);
    int next = cur;
    switch (cur) {
    case kAID_WH_GrndFromLeft2RollRight:
        next = isAir ? kAID_WA_RollRight : kAID_WG_RollRight;
        break;
    case kAID_WH_GrndFromRight2RollLeft:
        next = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft;
        break;
    case kAID_WH_GrndFromBack2RollFwd:
        next = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd;
        break;
    case kAID_WH_GrndFromBack2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_GrndFromFrontLow2CartFwd:
        next = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd;
        break;
    case kAID_WH_GrndFromFront2CartBwd:
        next = isAir ? kAID_WA_CartBwd : kAID_WG_CartBwd;
        break;
    case kAID_WH_GrndFromFront2FwdFaceUp:
        next = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp;
        break;
    case kAID_WH_GrndFromFront2BwdFaceUp:
        next = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp;
        break;
    case kAID_WH_GrndFromFront2RollBwd:
        next = isAir ? kAID_WA_RollBwd : kAID_WG_RollBwd;
        break;
    case kAID_WH_GrndFromFront2BwdFaceDown:
        next = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown;
        break;
    case kAID_WH_AirFromLeft2RollRight:
        next = isAir ? kAID_WA_RollRight : kAID_WG_RollRight;
        break;
    case kAID_WH_AirFromRight2RollLeft:
        next = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft;
        break;
    case kAID_WH_AirFromBack2RollFwd:
        next = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd;
        break;
    case kAID_WH_AirFromBack2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_AirFromFrontLow2CartFwd:
        next = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd;
        break;
    case kAID_WH_AirFromFront2BwdFaceUp:
        next = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp;
        break;
    case kAID_WH_AirFromFront2BwdFaceDown:
        next = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown;
        break;
    case kAID_WH_AirFromFront2RollBwd:
        next = isAir ? kAID_WA_RollBwd : kAID_WG_RollBwd;
        break;
    case kAID_WH_AirFromFront2CartBwd:
        next = isAir ? kAID_WA_CartBwd : kAID_WG_CartBwd;
        break;
    case kAID_WH_AirFromFront2FwdFaceUp:
        next = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp;
        break;
    case kAID_WH_LandTiltFwd2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_LandTiltBwd2BwdFaceDown:
        next = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown;
        break;
    case kAID_WH_LandOnHead2RollFwd:
        next = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd;
        break;
    case kAID_WH_LandOnFeet2CartFwd:
        next = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd;
        break;
    case kAID_WH_LandOnFeet2BwdFaceUp:
        next = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp;
        break;
    case kAID_WH_LandOnFeet2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_LandOnFace2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_LandOnBack2FwdFaceUp:
        next = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp;
        break;
    case kAID_WH_LandOnLeft2RollLeft:
        next = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft;
        break;
    case kAID_WH_LandOnRight2RollRight:
        next = isAir ? kAID_WA_RollRight : kAID_WG_RollRight;
        break;
    case kAID_WH_NoseFwd2FwdFaceDown:
        next = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown;
        break;
    case kAID_WH_TailBwd2FwdFaceUp:
        next = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp;
        break;
    case kAID_WH_LB_FromFront2FwdFaceDown: case kAID_WH_NB_LandOnFace2FwdFaceDown:
        next = isAir ? kAID_WA_NB_FwdFaceDown : kAID_WG_NB_FwdFaceDown;
        break;
    }
    if (next != cur) {
        mRiderAnim->play(next, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutAirAnim);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Switches the main channel to the airborne tumble clip that matches the current ground clip.
 *
 * With the board detached (mUseRootPoseOverride == 1) the clip is always kAID_WA_NB_FwdFaceDown. Otherwise ground
 * tumbles kAID_WG_RollRight .. kAID_WG_BwdFaceUp and ground impacts kAID_WGI_FwdFaceDown .. kAID_WGI_BwdFaceUp map to
 * air tumbles kAID_WA_RollRight .. kAID_WA_BwdFaceUp; other clips stay. A changed clip is played (blend -1) and its
 * rate set with cWipeoutControl_chooseTumbleAnimRate().
 */
// Picks the rider's layer-2 follow-up animation and replays it.
void cWipeoutControl::playWipeoutAirAnim()
{
    int cur = mRiderAnim->getCurrentAnimID(2);
    int next = cur;
    bool useRootPose = mUseRootPoseOverride == true;
    if (!useRootPose) {
        switch (cur) {
        case kAID_WG_RollRight: next = kAID_WA_RollRight; break;
        case kAID_WG_RollLeft: next = kAID_WA_RollLeft; break;
        case kAID_WG_RollFwd: next = kAID_WA_RollFwd; break;
        case kAID_WG_RollBwd: next = kAID_WA_RollBwd; break;
        case kAID_WG_CartFwd: next = kAID_WA_CartFwd; break;
        case kAID_WG_CartBwd: next = kAID_WA_CartBwd; break;
        case kAID_WG_FwdFaceDown: case kAID_WGI_FwdFaceDown: next = kAID_WA_FwdFaceDown; break;
        case kAID_WG_BwdFaceDown: case kAID_WGI_BwdFaceDown: next = kAID_WA_BwdFaceDown; break;
        case kAID_WG_FwdFaceUp: case kAID_WGI_FwdFaceUp: next = kAID_WA_FwdFaceUp; break;
        case kAID_WG_BwdFaceUp: case kAID_WGI_BwdFaceUp: next = kAID_WA_BwdFaceUp; break;
        case kAID_WG_NB_FwdFaceDown: case kAID_WA_RollRight: case kAID_WA_RollLeft: case kAID_WA_RollFwd:
        case kAID_WA_RollBwd: case kAID_WA_CartFwd:
        case kAID_WA_CartBwd: case kAID_WA_FwdFaceDown: case kAID_WA_BwdFaceDown: case kAID_WA_FwdFaceUp:
        case kAID_WA_BwdFaceUp: case kAID_WA_NB_FwdFaceDown:
            break;
        }
    } else {
        next = kAID_WA_NB_FwdFaceDown;
    }
    if (next != cur) {
        mRiderAnim->play(next, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundAnim);
#ifdef SKIP_ASM
/**
 * Switches the main channel to the ground tumble clip that matches the current air clip.
 *
 * The reverse of cWipeoutControl_playWipeoutAirAnim(): a detached board gives kAID_WG_NB_FwdFaceDown; otherwise air
 * tumbles kAID_WA_RollRight .. kAID_WA_BwdFaceUp and ground impacts kAID_WGI_FwdFaceDown .. kAID_WGI_BwdFaceUp map to
 * ground tumbles kAID_WG_RollRight .. kAID_WG_BwdFaceUp. A changed clip is played (blend -1) and its rate set with
 * cWipeoutControl_chooseTumbleAnimRate().
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// Reverse of cWipeoutControl_playWipeoutAirAnim: maps follow-up animations back to their base.
void cWipeoutControl::playWipeoutGroundAnim()
{
    int cur = mRiderAnim->getCurrentAnimID(2);
    int next = cur;
    bool useRootPose = mUseRootPoseOverride == true;
    if (!useRootPose) {
        switch (cur) {
        case kAID_WA_RollRight: next = kAID_WG_RollRight; break;
        case kAID_WA_RollLeft: next = kAID_WG_RollLeft; break;
        case kAID_WA_RollFwd: next = kAID_WG_RollFwd; break;
        case kAID_WA_RollBwd: next = kAID_WG_RollBwd; break;
        case kAID_WA_CartFwd: next = kAID_WG_CartFwd; break;
        case kAID_WA_CartBwd: next = kAID_WG_CartBwd; break;
        case kAID_WA_FwdFaceDown: case kAID_WGI_FwdFaceDown: next = kAID_WG_FwdFaceDown; break;
        case kAID_WA_BwdFaceDown: case kAID_WGI_BwdFaceDown: next = kAID_WG_BwdFaceDown; break;
        case kAID_WA_FwdFaceUp: case kAID_WGI_FwdFaceUp: next = kAID_WG_FwdFaceUp; break;
        case kAID_WA_BwdFaceUp: case kAID_WGI_BwdFaceUp: next = kAID_WG_BwdFaceUp; break;
        case kAID_WA_NB_FwdFaceDown:
            break;
        }
    } else {
        next = kAID_WG_NB_FwdFaceDown;
    }
    if (next != cur) {
        mRiderAnim->play(next, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutAirRecoverAnim);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Plays the in-air recovery clip that matches the current air tumble.
 *
 * Maps air tumbles kAID_WA_RollRight .. kAID_WA_BwdFaceUp to recovery clips kAID_WAR_FromRollRight ..
 * kAID_WAR_FromBwdFaceUp on the main channel (blend -1); any other clip is left playing.
 */
// Remaps the rider's current layer-2 animation to its follow-up and plays it.
void cWipeoutControl::playWipeoutAirRecoverAnim()
{
    int cur = mRiderAnim->getCurrentAnimID(2);
    int next = cur;
    switch (cur) {
    case kAID_WA_RollRight:
        next = kAID_WAR_FromRollRight;
        break;
    case kAID_WA_RollLeft:
        next = kAID_WAR_FromRollLeft;
        break;
    case kAID_WA_RollFwd:
        next = kAID_WAR_FromRollFwd;
        break;
    case kAID_WA_RollBwd:
        next = kAID_WAR_FromRollBwd;
        break;
    case kAID_WA_CartFwd:
        next = kAID_WAR_FromCartFwd;
        break;
    case kAID_WA_CartBwd:
        next = kAID_WAR_FromCartBwd;
        break;
    case kAID_WA_FwdFaceDown:
        next = kAID_WAR_FromFwdFaceDown;
        break;
    case kAID_WA_BwdFaceDown:
        next = kAID_WAR_FromBwdFaceDown;
        break;
    case kAID_WA_FwdFaceUp:
        next = kAID_WAR_FromFwdFaceUp;
        break;
    case kAID_WA_BwdFaceUp:
        next = kAID_WAR_FromBwdFaceUp;
        break;
    }
    if (next != cur) {
        mRiderAnim->play(next, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundRecoverAnim);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Plays the get-up clip that matches the current ground tumble.
 *
 * Maps ground tumbles kAID_WG_RollRight .. kAID_WG_BwdFaceUp and ground impacts kAID_WGI_FwdFaceDown ..
 * kAID_WGI_BwdFaceUp to get-up clips kAID_WGR_FromRollRight .. kAID_WGR_FromBwdFaceUp on the main channel (blend -1);
 * other clips, including the detached-board tumbles kAID_WG_NB_FwdFaceDown and kAID_WA_NB_FwdFaceDown, are left
 * playing.
 */
// Remaps the rider's current layer-2 animation to its follow-up and plays it.
void cWipeoutControl::playWipeoutGroundRecoverAnim()
{
    int cur = mRiderAnim->getCurrentAnimID(2);
    int next = cur;
    switch (cur) {
    case kAID_WG_RollRight:
        next = kAID_WGR_FromRollRight;
        break;
    case kAID_WG_RollLeft:
        next = kAID_WGR_FromRollLeft;
        break;
    case kAID_WG_RollFwd:
        next = kAID_WGR_FromRollFwd;
        break;
    case kAID_WG_RollBwd:
        next = kAID_WGR_FromRollBwd;
        break;
    case kAID_WG_CartFwd:
        next = kAID_WGR_FromCartFwd;
        break;
    case kAID_WG_CartBwd:
        next = kAID_WGR_FromCartBwd;
        break;
    case kAID_WG_FwdFaceDown: case kAID_WGI_FwdFaceDown:
        next = kAID_WGR_FromFwdFaceDown;
        break;
    case kAID_WG_BwdFaceDown: case kAID_WGI_BwdFaceDown:
        next = kAID_WGR_FromBwdFaceDown;
        break;
    case kAID_WG_FwdFaceUp: case kAID_WGI_FwdFaceUp:
        next = kAID_WGR_FromFwdFaceUp;
        break;
    case kAID_WG_BwdFaceUp: case kAID_WGI_BwdFaceUp:
        next = kAID_WGR_FromBwdFaceUp;
        break;
    case kAID_WG_NB_FwdFaceDown: case kAID_WA_RollRight: case kAID_WA_RollLeft: case kAID_WA_RollFwd:
    case kAID_WA_RollBwd: case kAID_WA_CartFwd: case kAID_WA_CartBwd: case kAID_WA_FwdFaceDown:
    case kAID_WA_BwdFaceDown: case kAID_WA_FwdFaceUp: case kAID_WA_BwdFaceUp: case kAID_WA_NB_FwdFaceDown:
        break;
    }
    if (next != cur) {
        mRiderAnim->play(next, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutStuckAnim);
#ifdef SKIP_ASM
// kAnimIDInvalid_ai is its own 8-byte config struct (config/symbol_addrs.txt), not D_004A4C00 + 8.
struct sCfg_E010 { int a; int b; };
extern sCfg_E010 kAnimIDInvalid_2_E010 __asm__("kAnimIDInvalid_ai");
extern "C" void func_0030ECD8(void* xf, void* model, void* buf, int a3);


// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorInit QuatMul_12E010(const t4VectorInit& a, const t4VectorInit& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorInit Sub_12E010(const t4VectorInit& a, const t4VectorInit& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline t4VectorInit Add_12E010(const t4VectorInit& a, const t4VectorInit& b)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline t4VectorInit Rot_12E010(const t4VectorInit& q, const t4VectorInit& v)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    t4VectorInit r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorInit Scale_12E010(const t4VectorInit& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorInit r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorInit Conj_12E010(const tPose& p)
{
    t4VectorInit r;
    r.w = (*(t4VectorInit*)&p.Q).w;
    r.x = (*(t4VectorInit*)&p.Q).x;
    r.y = (*(t4VectorInit*)&p.Q).y;
    r.z = (*(t4VectorInit*)&p.Q).z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline tPose Invert_12E010(const tPose& a)
{
    tPose r;
    (*(t4VectorInit*)&r.Q) = Conj_12E010(a);
    (*(t4VectorInit*)&r.P) = Add_12E010(
        Scale_12E010(Rot_12E010((*(t4VectorInit*)&r.Q), Sub_12E010((*(t4VectorInit*)&a.P), t4vect_Origin_12BE20)),
                     -1.0f),
        t4vect_Origin_12BE20);
    return r;
}

static inline tPose Combine_12E010(const tPose& a, const tPose& b)
{
    tPose r;
    (*(t4VectorInit*)&r.Q) = QuatMul_12E010((*(t4VectorInit*)&a.Q), (*(t4VectorInit*)&b.Q));
    (*(t4VectorInit*)&r.P) = Add_12E010(
        Rot_12E010((*(t4VectorInit*)&a.Q), Sub_12E010((*(t4VectorInit*)&b.P), t4vect_Origin_12BE20)),
        (*(t4VectorInit*)&a.P));
    return r;
}

/**
 * Plays the stuck clip (kAID_WS_NB_FwdFaceDown with the board detached, else kAID_WS_FwdFaceDown) with its root
 * re-based so the body does not jump.
 *
 * Samples the clip's first frame (cRiderAnimBase_getAIAnimFrame, func_0030ECD8), composes the hips bone's
 * current scaled local root with the inverse of that frame's root, applies the result to the rider's
 * mPosition/mRotation (then cRider_updateOrientationImplicit) and passes its inverse to
 * cRiderAnimBase_changeOrientationOffset() before playing the clip (blend -1).
 */
void cWipeoutControl::playWipeoutStuckAnim()
{
    cRider* rider = this;
    int anim = kAID_WS_NB_FwdFaceDown;
    if (rider->mUseRootPoseOverride != true)
        anim = kAID_WS_FwdFaceDown;
    tAnimBlendFrame frame = rider->mRiderAnim->getAIAnimFrame(anim, 0.0f, kAnimIDInvalid_2_E010.a);
    tPose newPose;
    func_0030ECD8(&newPose, mAnimModel, &frame, 0);
    cRider* rd = this;
    cAnimModel* trk = rd->mAnimModel;
    t4VectorInit* n = (t4VectorInit*)((rd->mBoneHips << 4) + (int)trk->localPos);
    tPose node;
    node.P = t4VectorInit(n->x * trk->ScaleVect.x, n->y * trk->ScaleVect.y,
                            n->z * trk->ScaleVect.z, n->w * trk->ScaleVect.w);
    node.Q = *(t4VectorInit*)((char*)rd->mAnimModel->localRot + (rd->mBoneHips << 4));
    tPose y = Combine_12E010(node, Invert_12E010(newPose));
    tPose* rx = (tPose*)(&mPosition);
    *rx = Combine_12E010(*rx, y);
    updateOrientationImplicit();
    cRider* rd3 = this;
    tPose w = Invert_12E010(y);
    rd3->mRiderAnim->changeOrientationOffset(w);
    mRiderAnim->play(anim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundImpactAnim);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Plays the ground-impact clip that follows the current air tumble.
 *
 * Maps air tumbles kAID_WA_FwdFaceDown .. kAID_WA_NB_FwdFaceDown to impact clips kAID_WGI_FwdFaceDown ..
 * kAID_WGI_NB_FwdFaceDown on the main channel (blend -1); for any other clip nothing is played.
 */
void cWipeoutControl::playWipeoutGroundImpactAnim()
{
    switch (mRiderAnim->getCurrentAnimID(2)) {
    case kAID_WA_FwdFaceDown:
        mRiderAnim->play(kAID_WGI_FwdFaceDown, false, -1.0f);
        break;
    case kAID_WA_BwdFaceDown:
        mRiderAnim->play(kAID_WGI_BwdFaceDown, false, -1.0f);
        break;
    case kAID_WA_FwdFaceUp:
        mRiderAnim->play(kAID_WGI_FwdFaceUp, false, -1.0f);
        break;
    case kAID_WA_BwdFaceUp:
        mRiderAnim->play(kAID_WGI_BwdFaceUp, false, -1.0f);
        break;
    case kAID_WA_NB_FwdFaceDown:
        mRiderAnim->play(kAID_WGI_NB_FwdFaceDown, false, -1.0f);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_chooseTumbleAnimRate);
#ifdef SKIP_ASM
static inline bool aiOk_12E528(void* vself)
{
    cWipeoutControl* self = (cWipeoutControl*)vself;
    return self->mFinishTime >= 0.0f;
}

static inline float aiClamp_12E528(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Sets the tumble clip's playback rate from how fast the body spins, and returns that rate.
 *
 * rate = |RiderAngVelocity| (the wipeout motion's, rider handler + 0x60) * clip duration / 2pi, the turns per clip
 * length, clamped to 0.5..2. The main sequence's rate (+0x90) becomes 1 for categories kANCAT_WSlide /
 * kANCAT_WSlideNoBoard, max(rate, 2) when recovery is allowed (meter full or race finished), else rate; as rate is at
 * most 2, the recovery case is always 2.
 *
 * @return the clamped rate (0.5..2), before the class and recovery adjustments
 */
float cWipeoutControl::chooseTumbleAnimRate()
{
    cRider* rider = this;
    cRiderHandler* handler = rider->mRiderHandler;
    cAnimSequence* animSeq = rider->mRiderAnim->getCurrentAnimSequence(2);
    float rawRate =
        Vec4Length(*(&handler->RiderAngVelocity)) * animSeq->SubAnims[0].TotalTime * (1.0f / 6.2831855f);
    float res = aiClamp_12E528(rawRate, 0.5f, 2.0f);
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlide ||
        mRiderAnim->getCurrentAnimCategory(2) == kANCAT_WSlideNoBoard)
    {
        mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 1.0f;
    }
    else if (RecoverPercent >= 1.0f || aiOk_12E528(this))
    {
        mRiderAnim->getCurrentAnimSequence(2)->TimeScale = MaxOf(res, 2.0f);
    }
    else
    {
        mRiderAnim->getCurrentAnimSequence(2)->TimeScale = res;
    }
    return res;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves the wipeout control: on even logic ticks, asks for a negative rider reaction and the wipeout speech.
 *
 * Only when the logic tick (AITick) is even: a human rider (rider vtable slot 8, isHuman) gets
 * reaction kREACT_Neg (cRider_flagEventReaction, kind 4, no delay), then cSSXAudio_SpeakWipeout requests the Wipeout_* speech. On
 * Tour's loseFocus also takes the next control state; this body has no such parameter.
 */
void cWipeoutControl::loseFocus()
{
    if ((AITick() & 1) == 0)
    {
        if (isHuman())
        {
            flagEventReaction(kREACT_Neg, 0.0f);
        }
        cAudioInterface_bxAudio()->SpeakWipeout(this);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the wipeout control's 0x80-byte state to a replay frame.
 *
 * Passes the cWipeoutControlState part (RiderState through RecoverPercent, 0x00-0x7F) to the frame's write
 * virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr)
 */
void cWipeoutControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cWipeoutControlState*>(this), 0x80);
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the wipeout control's 0x80-byte state back from a replay frame.
 *
 * Fills the cWipeoutControlState part (RiderState through RecoverPercent, 0x00-0x7F) through the frame's read
 * virtual (slot 2); the counterpart of cWipeoutControl_writeToReplayFrame().
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr)
 */
void cWipeoutControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cWipeoutControlState*>(this), 0x80);
}
#endif
