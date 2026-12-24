#include "common.h"
#include "ai/ai.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animmodel.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "replay/replay.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"
#include "wscript/wscriptman.h"

// A fall. The rider's animation throws him (Launch); then he flies and tumbles as the wipeout motion moves him (Air,
// Ground), till he is slow enough or the player has filled the recovery meter, and gets up (Recover). Where he can't,
// face down in the snow or without his board, he lies there (Stuck) and is put back on the track.
//
// The animations' names say it all: WH the hit, WA in the air, WG on the ground, WGI hitting the ground, WAR and WGR
// the recovery from them, WS stuck; NB without the board.
const float kWipeoutRecoverRate = 17.002617f;           // each press fills a sixtieth of this
const float kWipeoutRecoverRateSlower = 8.001495f;
const float kWipeoutRecoverRateFaster = 34.002766f;
const float kWipeoutRecoverDecayRate = 0.25019175f;     // and a second empties this much

extern int kAnimIDInvalid_ai;       // a packed tAnimID

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_gainFocus);
#ifdef SKIP_ASM
void cWipeoutControl::gainFocus(eControlState prev)
{
    mPowerUpTrickTimer = 0.0f;
    mPowerUpBoostTimer = 0.0f;
    IsNewImpact = false;
    RecoverPercent = 0.0f;
    cAudioInterface_bxAudio()->ResetWipeoutRecoverHit(this);
    RiderPrevPose = mAnimModel->getSkelPose()[mBoneHips];
    BoardPrevPose = mAnimModel->getSkelPose()[mBoneBoardChild];
    RiderPrevPose.P += mModelOffset;
    BoardPrevPose.P += mModelOffset;
    RiderState = kRS_Launch;
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WHitNoBoard) {
        // this fall begins with the board gone
        mRiderHandler->throwItem(mVelocity, t4vect_Zero, BoardPrevPose);
        LegIK = 0.0f;
    }
    SSXApp->Game->Replay->eventWipeout(mAIIndex, mMetrix->Totals);
    cWScriptMan::TheWScriptMan->eventWipeout();
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_update);
#ifdef SKIP_ASM
void cWipeoutControl::update(const tWipeoutCmd& cmd)
{
    setupBoostWarp(false, false);
    if (checkForReset(cmd.Reset, eAR_None))
        return;

    if (canRecover()) {
        RecoverPercent = rateslide(RecoverPercent, 0.0f, kWipeoutRecoverDecayRate * kUpdateTime);
        if (cmd.Recover) {
            float wipeoutRecoverRate = kWipeoutRecoverRate;
            switch (mWipeoutRecoveryMode) {
            case kWRM_Slower:
                wipeoutRecoverRate = kWipeoutRecoverRateSlower;
                break;
            case kWRM_Faster:
                wipeoutRecoverRate = kWipeoutRecoverRateFaster;
                break;
            }
            RecoverPercent += wipeoutRecoverRate * kUpdateTime;
            if (RecoverPercent >= 1.0f)
                cAudioInterface_bxAudio()->PlayWipeoutRecoverFull(this);
            else
                cAudioInterface_bxAudio()->PlayWipeoutRecoverHit(this, RecoverPercent);
        }
    }

    switch (RiderState) {
    case kRS_Launch:
        updateLaunch();
        break;
    case kRS_Air:
        updateAir();
        break;
    case kRS_Ground:
        updateGround();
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
/** tQuaternion::invert of a pose's rotation, with its members one by one, as the compiler leaves them here. */
static inline t4Vector invertRotation(const tPose& pose)
{
    t4Vector r;
    r.w = pose.Q.w;
    r.x = pose.Q.x;
    r.y = pose.Q.y;
    r.z = pose.Q.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

/** Lets the hit play out, then throws the rider (and his board, if he loses it) on as the animation moved them. */
void cWipeoutControl::updateLaunch()
{
    const tPose& curPose = mAnimModel->getSkelPose()[mBoneHips];
    const tPose& curBoardPose = mAnimModel->getSkelPose()[mBoneBoardChild];
    float framePercent = mRiderAnim->getCurrentAnimFramePercent(kSEQR_Body);
    if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body)) {
        cAnimSequence* animSeq = mRiderAnim->getCurrentAnimSequence(kSEQR_Body);
        float timeScale = animSeq->TimeScale;
        float invdTime = timeScale / ((framePercent - PrevFramePercent) * animSeq->SubAnims[0].TotalTime);
        // how fast the hips moved (not used) and turned over the last frame
        t4Vector initVel = (curPose.P - RiderPrevPose.P) * mRiderAnim->FrameRateFactor * invdTime;
        float twiceInvdTime = invdTime + invdTime;
        t4Vector dQ = curPose.Q - RiderPrevPose.Q;
        t4Vector angv = QuatMul(dQ, invertRotation(curPose));
        t4Vector initAngVel = t4Vector(angv.x, angv.y, angv.z, 0.0f) * twiceInvdTime;
        mRiderHandler->throwRider(mVelocity, initAngVel);
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WHitLoseBoard) {
            initVel = (curBoardPose.P - BoardPrevPose.P) * mRiderAnim->FrameRateFactor * invdTime;
            dQ = curBoardPose.Q - BoardPrevPose.Q;
            angv = QuatMul(dQ, invertRotation(curBoardPose));
            initAngVel = t4Vector(angv.x, angv.y, angv.z, 0.0f) * twiceInvdTime;
            mRiderHandler->throwItem(initVel, initAngVel, curBoardPose);
        }
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air) {
            RiderState = kRS_Air;
            playWipeoutHitTransitionAnim();
        } else {
            RiderState = kRS_Ground;
            playWipeoutHitTransitionAnim();
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlide ||
                mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlideNoBoard)
                cAudioInterface_bxAudio()->WipeoutSlideStart(this);
            else
                cAudioInterface_bxAudio()->WipeoutTumbleStart(this);
        }
        return;
    }
    if (framePercent < 0.95f) {
        PrevFramePercent = framePercent;
        RiderPrevPose = curPose;
        BoardPrevPose = curBoardPose;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateGround);
#ifdef SKIP_ASM
/** 0 up to 0, 1 from maxX on, linear in between. */
static inline float rampStepFromZero(float maxX, float x)
{
    float result = 0.0f;
    if (x >= 0.0f) {
        result = 1.0f;
        if (x <= maxX)
            result = x / maxX;
    }
    return result;
}

/** Tumbles or slides till he is slow enough to get up, sooner if the recovery meter is full or the race is over. */
void cWipeoutControl::updateGround()
{
    const float speed = Vec4Length(mVelocity);
    if (mViewIndex >= 0) {
        float speedScalar = rampStepFromZero(100.0f, cps2kph(speed));
        if (mIsLocal)
            SSXApp->Game->ViewMan->PlayerCamera[mViewIndex]->shakeCamera(eCST_Wipeout, speedScalar, 0.0f);
    }
    float tumbleRate = chooseTumbleAnimRate();
    vibrationRumble(tumbleRate * 0.5f);
    if (IsNewImpact) {
        IsNewImpact = false;
        vibrationBump(Vec4Length(LatestImpact));
        return;
    }
    if (isYardsale() && speed < kph2cps(1.0f)) {
        playWipeoutStuckAnim();
        RiderState = kRS_Stuck;
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
        return;
    }
    // a slide loops: it can end at any time
    if (!mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body) &&
        mRiderAnim->getCurrentAnimCategory(kSEQR_Body) != kANCAT_WSlide &&
        mRiderAnim->getCurrentAnimCategory(kSEQR_Body) != kANCAT_WSlideNoBoard)
        return;

    float recoverThresh = kph2cps(25.0f);
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WTumble)
        recoverThresh = kph2cps(60.0f);
    bool forceRecover = RecoverPercent >= 1.0f || isRaceOver();
    if ((!isYardsale() && speed < recoverThresh) || forceRecover) {
        if (mSurfaceType == eST_Rock_WipeOut || isYardsale()) {
            if (forceRecover) {
                checkForReset(false, eAR_UberWipeout);
                flagEventWipeoutRecover(true);
            } else if (speed < kph2cps(10.0f)) {
                playWipeoutStuckAnim();
                RiderState = kRS_Stuck;
            }
        } else {
            flagEventWipeoutRecover(forceRecover);
            if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WTumble)
                cAudioInterface_bxAudio()->PlayGrunt(this, keCharGruntLength_Long, false);
            playWipeoutGroundRecoverAnim();
            RiderState = kRS_Recover;
        }
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
    } else if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Air) {
        playWipeoutAirAnim();
        RiderState = kRS_Air;
        cAudioInterface_bxAudio()->WipeoutSlideEnd(this);
        cAudioInterface_bxAudio()->WipeoutTumbleEnd(this);
    } else {
        if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body))
            playWipeoutGroundAnim();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateAir);
#ifdef SKIP_ASM
/** Flies till he hits the ground. Head on into flat snow he sticks in it. A full meter lands him on his board. */
void cWipeoutControl::updateAir()
{
    chooseTumbleAnimRate();
    if (IsNewImpact) {
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground) {
            if (mGroundNormal.z > 0.9f && Vec4Dot(LatestImpact, mGroundNormal) < Vec4Length(LatestImpact) * -0.9f) {
                playWipeoutStuckAnim();
                mVelocity = mGroundNormal * Vec4Dot(mGroundNormal, mVelocity);
                RiderState = kRS_Stuck;
            } else {
                if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlide ||
                    mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlideNoBoard) {
                    playWipeoutGroundImpactAnim();
                    cAudioInterface_bxAudio()->WipeoutSlideStart(this);
                } else {
                    // the tumble goes on where it is
                    float fp = mRiderAnim->getCurrentAnimFramePercent(kSEQR_Body);
                    playWipeoutGroundAnim();
                    float len = mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->SubAnims[0].TotalTime;
                    mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->setSubAnimTime(0, len * fp);
                    cAudioInterface_bxAudio()->WipeoutTumbleStart(this);
                }
                RiderState = kRS_Ground;
            }
            cAudioInterface_bxAudio()->WipeoutHit(this);
        }
        IsNewImpact = false;
        vibrationBump(Vec4Length(LatestImpact));
        return;
    }

    if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body) ||
        mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlide ||
        mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlideNoBoard) {
        bool forceRecover = RecoverPercent >= 1.0f || isRaceOver();
        if (forceRecover) {
            if (!isYardsale()) {
                flagEventWipeoutRecover(forceRecover);
                playWipeoutAirRecoverAnim();
                RiderState = kRS_Recover;
            } else {
                checkForReset(false, eAR_UberWipeout);
                flagEventWipeoutRecover(true);
            }
        } else if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground) {
            playWipeoutGroundAnim();
            RiderState = kRS_Ground;
        } else if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body)) {
            playWipeoutAirAnim();
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateRecover);
#ifdef SKIP_ASM
/** Gets up, then rides on: on the ground in cruise, in the air as if he had just jumped. */
void cWipeoutControl::updateRecover()
{
    if (IsNewImpact) {
        IsNewImpact = false;
        vibrationBump(Vec4Length(LatestImpact));
        cAudioInterface_bxAudio()->Land(this, 0.0f);
    }
    if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground)
        vibrationRumble((1.0f - mRiderAnim->getCurrentAnimFramePercent(kSEQR_Body)) * 2.0f);
    if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body)) {
        if (mRiderHandler->WipeoutMotionState == cWipeoutMotion::kWMS_Ground) {
            mRiderAnim->play(kAID_CruiseFwd, false, -1.0f);
            setControlState(CS_Cruise);
            setMotionState(MS_Ground);
        } else {
            mMetrix->evTakeoff(IsRidingFakie != IsGoofyStance, false);
            mRiderAnim->play(kAID_AirCycle, false, -1.0f);
            setControlState(CS_Spin);
            setMotionState(MS_Air);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_updateStuck);
#ifdef SKIP_ASM
void cWipeoutControl::updateStuck()
{
    bool forceRecover = RecoverPercent >= 1.0f || isRaceOver();
    if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body) || forceRecover) {
        flagEventWipeoutRecover(forceRecover);
        checkForReset(false, eAR_Stuck);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutHitTransitionAnim);
#ifdef SKIP_ASM
/** From the hit to the way it throws him, in the air or on the ground. */
void cWipeoutControl::playWipeoutHitTransitionAnim()
{
    bool isAir = RiderState == kRS_Air;
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    switch (curID) {
    case kAID_WH_GrndFromLeft2RollRight: desID = isAir ? kAID_WA_RollRight : kAID_WG_RollRight; break;
    case kAID_WH_GrndFromRight2RollLeft: desID = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft; break;
    case kAID_WH_GrndFromBack2RollFwd: desID = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd; break;
    case kAID_WH_GrndFromBack2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_GrndFromFrontLow2CartFwd: desID = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd; break;
    case kAID_WH_GrndFromFront2CartBwd: desID = isAir ? kAID_WA_CartBwd : kAID_WG_CartBwd; break;
    case kAID_WH_GrndFromFront2FwdFaceUp: desID = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp; break;
    case kAID_WH_GrndFromFront2BwdFaceUp: desID = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp; break;
    case kAID_WH_GrndFromFront2RollBwd: desID = isAir ? kAID_WA_RollBwd : kAID_WG_RollBwd; break;
    case kAID_WH_GrndFromFront2BwdFaceDown: desID = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown; break;
    case kAID_WH_AirFromLeft2RollRight: desID = isAir ? kAID_WA_RollRight : kAID_WG_RollRight; break;
    case kAID_WH_AirFromRight2RollLeft: desID = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft; break;
    case kAID_WH_AirFromBack2RollFwd: desID = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd; break;
    case kAID_WH_AirFromBack2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_AirFromFrontLow2CartFwd: desID = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd; break;
    case kAID_WH_AirFromFront2BwdFaceUp: desID = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp; break;
    case kAID_WH_AirFromFront2BwdFaceDown: desID = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown; break;
    case kAID_WH_AirFromFront2RollBwd: desID = isAir ? kAID_WA_RollBwd : kAID_WG_RollBwd; break;
    case kAID_WH_AirFromFront2CartBwd: desID = isAir ? kAID_WA_CartBwd : kAID_WG_CartBwd; break;
    case kAID_WH_AirFromFront2FwdFaceUp: desID = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp; break;
    case kAID_WH_LandTiltFwd2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_LandTiltBwd2BwdFaceDown: desID = isAir ? kAID_WA_BwdFaceDown : kAID_WG_BwdFaceDown; break;
    case kAID_WH_LandOnHead2RollFwd: desID = isAir ? kAID_WA_RollFwd : kAID_WG_RollFwd; break;
    case kAID_WH_LandOnFeet2CartFwd: desID = isAir ? kAID_WA_CartFwd : kAID_WG_CartFwd; break;
    case kAID_WH_LandOnFeet2BwdFaceUp: desID = isAir ? kAID_WA_BwdFaceUp : kAID_WG_BwdFaceUp; break;
    case kAID_WH_LandOnFeet2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_LandOnFace2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_LandOnBack2FwdFaceUp: desID = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp; break;
    case kAID_WH_LandOnLeft2RollLeft: desID = isAir ? kAID_WA_RollLeft : kAID_WG_RollLeft; break;
    case kAID_WH_LandOnRight2RollRight: desID = isAir ? kAID_WA_RollRight : kAID_WG_RollRight; break;
    case kAID_WH_NoseFwd2FwdFaceDown: desID = isAir ? kAID_WA_FwdFaceDown : kAID_WG_FwdFaceDown; break;
    case kAID_WH_TailBwd2FwdFaceUp: desID = isAir ? kAID_WA_FwdFaceUp : kAID_WG_FwdFaceUp; break;
    case kAID_WH_LB_FromFront2FwdFaceDown: case kAID_WH_NB_LandOnFace2FwdFaceDown:
        desID = isAir ? kAID_WA_NB_FwdFaceDown : kAID_WG_NB_FwdFaceDown;
        break;
    }
    if (desID != curID) {
        mRiderAnim->play(desID, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutAirAnim);
#ifdef SKIP_ASM
/** Off the ground again: the same way through the air. */
void cWipeoutControl::playWipeoutAirAnim()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    if (!isYardsale()) {
        switch (curID) {
        case kAID_WG_RollRight: desID = kAID_WA_RollRight; break;
        case kAID_WG_RollLeft: desID = kAID_WA_RollLeft; break;
        case kAID_WG_RollFwd: desID = kAID_WA_RollFwd; break;
        case kAID_WG_RollBwd: desID = kAID_WA_RollBwd; break;
        case kAID_WG_CartFwd: desID = kAID_WA_CartFwd; break;
        case kAID_WG_CartBwd: desID = kAID_WA_CartBwd; break;
        case kAID_WG_FwdFaceDown: case kAID_WGI_FwdFaceDown: desID = kAID_WA_FwdFaceDown; break;
        case kAID_WG_BwdFaceDown: case kAID_WGI_BwdFaceDown: desID = kAID_WA_BwdFaceDown; break;
        case kAID_WG_FwdFaceUp: case kAID_WGI_FwdFaceUp: desID = kAID_WA_FwdFaceUp; break;
        case kAID_WG_BwdFaceUp: case kAID_WGI_BwdFaceUp: desID = kAID_WA_BwdFaceUp; break;
        case kAID_WG_NB_FwdFaceDown: case kAID_WA_RollRight: case kAID_WA_RollLeft: case kAID_WA_RollFwd:
        case kAID_WA_RollBwd: case kAID_WA_CartFwd: case kAID_WA_CartBwd: case kAID_WA_FwdFaceDown:
        case kAID_WA_BwdFaceDown: case kAID_WA_FwdFaceUp: case kAID_WA_BwdFaceUp: case kAID_WA_NB_FwdFaceDown:
            break;
        }
    } else {
        desID = kAID_WA_NB_FwdFaceDown;
    }
    if (desID != curID) {
        mRiderAnim->play(desID, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundAnim);
#ifdef SKIP_ASM
/** Onto the ground: the same way over the snow. */
void cWipeoutControl::playWipeoutGroundAnim()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    if (!isYardsale()) {
        switch (curID) {
        case kAID_WA_RollRight: desID = kAID_WG_RollRight; break;
        case kAID_WA_RollLeft: desID = kAID_WG_RollLeft; break;
        case kAID_WA_RollFwd: desID = kAID_WG_RollFwd; break;
        case kAID_WA_RollBwd: desID = kAID_WG_RollBwd; break;
        case kAID_WA_CartFwd: desID = kAID_WG_CartFwd; break;
        case kAID_WA_CartBwd: desID = kAID_WG_CartBwd; break;
        case kAID_WA_FwdFaceDown: case kAID_WGI_FwdFaceDown: desID = kAID_WG_FwdFaceDown; break;
        case kAID_WA_BwdFaceDown: case kAID_WGI_BwdFaceDown: desID = kAID_WG_BwdFaceDown; break;
        case kAID_WA_FwdFaceUp: case kAID_WGI_FwdFaceUp: desID = kAID_WG_FwdFaceUp; break;
        case kAID_WA_BwdFaceUp: case kAID_WGI_BwdFaceUp: desID = kAID_WG_BwdFaceUp; break;
        case kAID_WA_NB_FwdFaceDown:
            break;
        }
    } else {
        desID = kAID_WG_NB_FwdFaceDown;
    }
    if (desID != curID) {
        mRiderAnim->play(desID, false, -1.0f);
        chooseTumbleAnimRate();
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutAirRecoverAnim);
#ifdef SKIP_ASM
void cWipeoutControl::playWipeoutAirRecoverAnim()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    switch (curID) {
    case kAID_WA_RollRight: desID = kAID_WAR_FromRollRight; break;
    case kAID_WA_RollLeft: desID = kAID_WAR_FromRollLeft; break;
    case kAID_WA_RollFwd: desID = kAID_WAR_FromRollFwd; break;
    case kAID_WA_RollBwd: desID = kAID_WAR_FromRollBwd; break;
    case kAID_WA_CartFwd: desID = kAID_WAR_FromCartFwd; break;
    case kAID_WA_CartBwd: desID = kAID_WAR_FromCartBwd; break;
    case kAID_WA_FwdFaceDown: desID = kAID_WAR_FromFwdFaceDown; break;
    case kAID_WA_BwdFaceDown: desID = kAID_WAR_FromBwdFaceDown; break;
    case kAID_WA_FwdFaceUp: desID = kAID_WAR_FromFwdFaceUp; break;
    case kAID_WA_BwdFaceUp: desID = kAID_WAR_FromBwdFaceUp; break;
    }
    if (desID != curID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundRecoverAnim);
#ifdef SKIP_ASM
void cWipeoutControl::playWipeoutGroundRecoverAnim()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    switch (curID) {
    case kAID_WG_RollRight: desID = kAID_WGR_FromRollRight; break;
    case kAID_WG_RollLeft: desID = kAID_WGR_FromRollLeft; break;
    case kAID_WG_RollFwd: desID = kAID_WGR_FromRollFwd; break;
    case kAID_WG_RollBwd: desID = kAID_WGR_FromRollBwd; break;
    case kAID_WG_CartFwd: desID = kAID_WGR_FromCartFwd; break;
    case kAID_WG_CartBwd: desID = kAID_WGR_FromCartBwd; break;
    case kAID_WG_FwdFaceDown: case kAID_WGI_FwdFaceDown: desID = kAID_WGR_FromFwdFaceDown; break;
    case kAID_WG_BwdFaceDown: case kAID_WGI_BwdFaceDown: desID = kAID_WGR_FromBwdFaceDown; break;
    case kAID_WG_FwdFaceUp: case kAID_WGI_FwdFaceUp: desID = kAID_WGR_FromFwdFaceUp; break;
    case kAID_WG_BwdFaceUp: case kAID_WGI_BwdFaceUp: desID = kAID_WGR_FromBwdFaceUp; break;
    case kAID_WG_NB_FwdFaceDown: case kAID_WA_RollRight: case kAID_WA_RollLeft: case kAID_WA_RollFwd:
    case kAID_WA_RollBwd: case kAID_WA_CartFwd: case kAID_WA_CartBwd: case kAID_WA_FwdFaceDown:
    case kAID_WA_BwdFaceDown: case kAID_WA_FwdFaceUp: case kAID_WA_BwdFaceUp: case kAID_WA_NB_FwdFaceDown:
        break;
    }
    if (desID != curID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutStuckAnim);
#ifdef SKIP_ASM
/** Lies face down. The rider moves to where that animation begins, so that his hips stay where they are. */
void cWipeoutControl::playWipeoutStuckAnim()
{
    int desID = kAID_WS_NB_FwdFaceDown;
    if (!isYardsale())
        desID = kAID_WS_FwdFaceDown;
    tAnimBlendFrame blendFrame = mRiderAnim->getAIAnimFrame(desID, 0.0f, kAnimIDInvalid_ai);
    tPose newPose = mAnimModel->getFrameRoot(blendFrame, 0);
    tPose curPose;
    curPose.P = mAnimModel->getBoneOffset(mBoneHips);
    curPose.Q = mAnimModel->getBoneQuaternion(mBoneHips);
    tPose dPose = curPose * newPose.invert();
    getOrientation() = getOrientation() * dPose;
    updateOrientationImplicit();
    mRiderAnim->changeOrientationOffset(dPose.invert());
    mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_playWipeoutGroundImpactAnim);
#ifdef SKIP_ASM
void cWipeoutControl::playWipeoutGroundImpactAnim()
{
    switch (mRiderAnim->getCurrentAnimID(kSEQR_Body)) {
    case kAID_WA_FwdFaceDown: mRiderAnim->play(kAID_WGI_FwdFaceDown, false, -1.0f); break;
    case kAID_WA_BwdFaceDown: mRiderAnim->play(kAID_WGI_BwdFaceDown, false, -1.0f); break;
    case kAID_WA_FwdFaceUp: mRiderAnim->play(kAID_WGI_FwdFaceUp, false, -1.0f); break;
    case kAID_WA_BwdFaceUp: mRiderAnim->play(kAID_WGI_BwdFaceUp, false, -1.0f); break;
    case kAID_WA_NB_FwdFaceDown: mRiderAnim->play(kAID_WGI_NB_FwdFaceDown, false, -1.0f); break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_chooseTumbleAnimRate);
#ifdef SKIP_ASM
/**
 * Lets the tumble turn as fast as the wipeout motion does (one tumble is one turn), and at twice the speed once he may
 * get up.
 *
 * @return the turns he makes in one tumble, from a half to 2
 */
float cWipeoutControl::chooseTumbleAnimRate()
{
    const t4Vector& riderAngVel = mRiderHandler->RiderAngVelocity;
    float totTime = mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->SubAnims[0].TotalTime;
    float playRate = bracket(0.5f, Vec4Length(riderAngVel) * totTime * (1.0f / 6.2831855f), 2.0f);
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlide ||
        mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_WSlideNoBoard)
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 1.0f;
    else if (RecoverPercent >= 1.0f || isRaceOver())
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = MaxOf(playRate, 2.0f);
    else
        mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = playRate;
    return playRate;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_loseFocus);
#ifdef SKIP_ASM
/** Every other fall the rider has something to say about it. */
void cWipeoutControl::loseFocus(eControlState next)
{
    if ((AITick() & 1) == 0) {
        if (isHuman())
            flagEventReaction(kREACT_Neg, 0.0f);
        cAudioInterface_bxAudio()->SpeakWipeout(this);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_writeToReplayFrame);
#ifdef SKIP_ASM
void cWipeoutControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cWipeoutControlState*>(this), sizeof(cWipeoutControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/wipeoutcontrol", cWipeoutControl_readFromReplayFrame);
#ifdef SKIP_ASM
void cWipeoutControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cWipeoutControlState*>(this), sizeof(cWipeoutControlState));
}
#endif
