#include "common.h"
#include "ai/airpredictor.h"
#include "ai/control/animslider.h"
#include "ai/control/handplantcontrol.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animsequencer.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"
#include "world/worldrecords.h"

const float kHandplantTooFastKPH = 80.0f;
const float kHandplantUndoSliderRate = 3.0f * kUpdateTime;

// Keeping the balance: the longer the handplant, the faster the rider falls over, and faster near the edge.
const float kHPTimeToEasy = 0.5013384f;
const float kHPTimeToHard = 5.000217f;
const float kHPEasyCenterRate = 1.0f;
const float kHPEasyEdgeRate = 1.5f;
const float kHPHardCenterRate = 4.0f;
const float kHPHardEdgeRate = 5.5f;
const float kHPBalanceResponse = 3.0f;

//100%
INCLUDE_ASM("ai/control/handplantcontrol", gainFocus__17cHandplantControl13eControlState);
#ifdef SKIP_ASM
/** Plays the way down onto the hand, in just the time the motion takes to get there. */
void cHandplantControl::gainFocus(eControlState prev)
{
    AnimLean.RateSlide(0.0f, kHandplantUndoSliderRate);
    Lean.RateSlide(0.0f, kHandplantUndoSliderRate);
    HandplantMode = kHM_Enter;
    cAudioInterface::bxAudio()->HandPlantSound(this);
    float enterAnimSec = mRiderAnim->getAIAnimDuration(kHandplantAnim[HandplantMode][HandplantType].TypeAnim);
    mRiderAnim->FrameRateFactor = enterAnimSec / EnterSec;
    playHandplantAnim((eHandplantMode)HandplantMode, (eHandplantType)HandplantType);
    mRiderAnim->FrameRateFactor = 1.0f;
    CurBalance = 0.0f;
    mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
    mRiderAnim->blendOutAll(kSEQR_GraftCycle, kBlendOutGraft);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", init__17cHandplantControlfRC14tIntersectInfob);
#ifdef SKIP_ASM
/** @param enterSec  how long the way to the edge takes  @param ti  the edge */
void cHandplantControl::init(float enterSec, const tIntersectInfo& ti, bool isToeside)
{
    EnterSec = enterSec;
    HandplantType = isToeside ? kHT_TS : kHT_HS;
    IsMissedHandplant = Vec4Length(mVelocity) > kph2cps(kHandplantTooFastKPH);
    IsRailSpline = ti.Spline && (ti.Spline->m_iFlags & 1);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", update__17cHandplantControlRC13tHandplantCmd);
#ifdef SKIP_ASM
void cHandplantControl::update(const tHandplantCmd& cmd)
{
    const int kEventLandable = 1;

    if (checkForReset(cmd.Reset, eAR_None))
        return;

    if (HandplantMode == kHM_Enter) {
        if (!mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body))
            return;
        if (cmd.Handplant && !IsMissedHandplant) {
            HandplantMode = kHM_Balance;
            flagEventBoostPowerUp(1, mMetrix->evHandplantStart(kTN_HANDPLANT_BAL));
        } else {
            HandplantMode = kHM_TransitionReflect;
            flagEventBoostPowerUp(1, mMetrix->evHandplantStart(kTN_HANDPLANT_TRANS));
        }
        playHandplantAnim((eHandplantMode)HandplantMode, (eHandplantType)HandplantType);
        EnterSec = 0.0f;    // from here on: how long the rider has been balancing
        return;
    }

    if (HandplantMode == kHM_Balance) {
        const float kHPAnimBalanceRate = 5.0f;
        const float dt = mTimeScale * kUpdateTime;
        EnterSec += dt;
        if (cmd.Handplant && AbsF(HandplantTilt.cur) < 1.0f) {
            float desBal = cmd.getHandplantBalance();
            if (IsRidingFakie)
                desBal = -desBal;
            if (HandplantType == kHT_TS)
                desBal = -desBal;
            HandplantBalance.RateSlide(desBal, dt * kHPAnimBalanceRate);
            CurBalance = rateslide(CurBalance, desBal, dt * kHPBalanceResponse);

            // Without help the rider falls to the side he leans to, once the easy time is over.
            float desTilt = CurBalance;
            if (CurBalance < 0.0f)
                desTilt = -1.0f;
            else if (CurBalance > 0.0f)
                desTilt = 1.0f;
            else if (EnterSec > kHPTimeToEasy || HandplantTilt.cur != 0.0f)
                desTilt = HandplantTilt.cur < 0.0f ? -1.0f : 1.0f;

            float weight = MinOf(EnterSec * (1.0f / kHPTimeToHard), 1.0f);
            float cenRate = weight * kHPHardCenterRate + (1.0f - weight) * kHPEasyCenterRate;
            float edgeRate = weight * kHPHardEdgeRate + (1.0f - weight) * kHPEasyEdgeRate;
            float tilt = AbsF(HandplantTilt.cur);
            HandplantTilt.RateSlide(desTilt, (edgeRate * tilt + cenRate * (1.0f - tilt)) * dt);
            return;
        }

        if (IsRailSpline && AbsF(HandplantTilt.cur) < 0.25f)
            HandplantMode = kHM_ExitBalanceCenter;
        else if (HandplantTilt.cur < -0.05f)
            HandplantMode = kHM_ExitBalanceThrough;
        else
            HandplantMode = kHM_ExitBalanceReflect;
        doLeanPoseAdjust(getOrientation());
        updateOrientationImplicit();
        Lean.Set(0.0f);
        TiltBwd.Set(0.0f);
        HandplantTilt.Set(0.0f);
        playHandplantAnim((eHandplantMode)HandplantMode, (eHandplantType)HandplantType);
        return;
    }

    if (getMotionState() == MS_Handplant) {
        flagEventBoostPowerUp(1, mMetrix->evHandplantEnd());
        setMotionState(MS_Air);
    }
    if (mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventLandable)) {
        if (checkRailBoardCollisions())
            return;
        if (getMotionState() == MS_Ground) {
            mRiderAnim->play(kAID_LandNormal, false, -1.0f);
            setControlState(CS_Cruise);
            return;
        }
    } else if (getMotionState() == MS_Air && mAirPredictor->isSimDone()) {
        // the way out must be over when the rider comes down
        float airTimeLeft = mAirPredictor->getAirTimeLeft();
        if (airTimeLeft > 0.0f) {
            cAnimSequence* seq = mRiderAnim->getCurrentAnimSequence(kSEQR_Body);
            float animRate = (seq->SubAnims[0].TotalTime - seq->SubAnims[0].Time) / airTimeLeft;
            seq->TimeScale = bracket(0.5f, animRate, 2.0f);
        }
    }
    if (!mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body))
        return;
    if (getMotionState() == MS_Air) {
        mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        setControlState(CS_NaturalAir);
    } else {
        mRiderAnim->play(kAID_LandNormal, false, -1.0f);
        setControlState(CS_Cruise);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", loseFocus__17cHandplantControl13eControlState);
#ifdef SKIP_ASM
void cHandplantControl::loseFocus(eControlState next)
{
    HandplantMode = kHM_None;
    HandplantBalance.RateSlide(0.0f, kHandplantUndoSliderRate);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", playHandplantAnim__17cHandplantControl14eHandplantModeQ222cHandplantControlState14eHandplantType);
#ifdef SKIP_ASM
/** Some of the animations start with the rider the other way round: he is turned first. */
void cHandplantControl::playHandplantAnim(eHandplantMode mode, eHandplantType type)
{
    if (kHandplantAnim[mode][type].IsRotate180) {
        t4Vector turned = QuatMul(t4Vector(t3Vector(getUp()), 0.0f), mRotation); // half a turn about the up axis
        mRotation = turned;
        updateOrientationImplicit();
        mRiderAnim->changeHeadingOffset(3.1415927f);
    }
    mRiderAnim->play(kHandplantAnim[mode][type].TypeAnim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", writeToReplayFrame__17cHandplantControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cHandplantControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cHandplantControlState*>(this), sizeof(cHandplantControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/handplantcontrol", readFromReplayFrame__17cHandplantControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cHandplantControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cHandplantControlState*>(this), sizeof(cHandplantControlState));
}
#endif
