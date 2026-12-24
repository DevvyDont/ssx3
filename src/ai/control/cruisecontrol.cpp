#include "common.h"
#include "ai/control/animslider.h"
#include "ai/controlcmd.h"
#include "ai/control/sliders.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "units.h"

static inline bool isPowder(int surfaceType)
{
    return surfaceType == eST_Snow_Powder || surfaceType == eST_Snow_DeepPowder;
}

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_gainFocus__FPv);
#ifdef SKIP_ASM
void cCruiseControl::gainFocus(eControlState prev)
{
    ProximityActionDelay = 0.0f;
    JumpHeldSec = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_update);
#ifdef SKIP_ASM
/** Riding on the ground: the ways out of it first, then the stick and the buttons, then the animation that fits. */
void cCruiseControl::update(const tCruiseCmd& cmd)
{
    float desTurn = cmd.getCruiseTurn();
    float desCrouch = cmd.getCruiseCrouch();
    float desBrake = cmd.getCruiseBrake();
    if (Vec4Dot(mVelocity, mGroundForward) < 0.0f)
        desBrake = 0.0f;

    if (checkForFinishLine())
        return;
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (checkAirMotion())
        return;
    if (cmd.Handplant) {
        if (checkHandplantCollisions(desCrouch > 0.5f))
            return;
        desTurn = bracket(-0.5f, desTurn, 0.5f);
        desCrouch = 1.0f;
        desBrake = 0.0f;
    } else {
        if (checkRailBoardCollisions())
            return;
    }
    if (checkForPrewind(cmd.JumpHeld, cmd.JumpPressed))
        return;
    if (cmd.JumpHeld) {
        desCrouch = 1.0f;
        desBrake = 0.0f;
    }
    if (checkForBoardPress(cmd.getBoardPress()))
        return;
    if (checkForPunch(cmd.AttackLeft, cmd.AttackRight))
        desTurn = bracket(-0.5f, desTurn, 0.5f);

    setupBoostWarp(cmd.BoostHeld, cmd.BoostPressed);
    setupLean(desTurn);
    setupCrouchBrake(desCrouch, desBrake);
    checkForReaction();
    checkForProximityAction();

    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    if (curID == kAID_GetGoing) {
        slideAnimLean(*this, 0.0f, kAnimSliderFollowRate);
        slideBrake(*this, 0.0f, kAnimSliderFollowRate);
        slideCrouch(*this, 0.0f, kAnimSliderFollowRate);
    } else if (curID == kAID_ChangeFakie || (mSpinRate == 0.0f && isChangeFakieGround())) {
        slideAnimLean(*this, 0.0f, kAnimSliderFollowRate);
        slideBrake(*this, 0.0f, kAnimSliderFollowRate);
        desID = kAID_ChangeFakie;
    } else if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Land) {
        slideAnimLean(*this, 0.0f, kAnimSliderFollowRate);
    } else if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Bobble) {
        slideAnimLean(*this, Lean.cur, kAnimSliderFollowRate);
        slideBrake(*this, 0.0f, kAnimSliderFollowRate);
    } else {
        float speed = Vec4Length(mVelocity);
        if (Brake.cur == 0.0f) {
            slideAnimLean(*this, Lean.cur, kAnimSliderFollowRate);
            if (speed < kph2cps(30.0f) && (desCrouch > 0.0f || AbsF(desTurn) > 0.2f)) {
                desID = kAID_GetGoing;
            } else if (mSurfaceType == eST_Ice_Surface) {
                float l = AbsF(Lean.cur);
                if (Crouch.cur <= (1.0f - l) * 0.5f)
                    desID = kAID_CruiseIce;
                else if (mBoostStrength > 0.0f && l < 0.3f)
                    desID = kAID_CruiseFast;
                else
                    desID = kAID_CruiseCrouchIce;
            } else if (AbsF(AnimLean.cur) > 0.6f && AbsF(mGroundSide.z) > 0.7f && (AIrand() & 1) == 0) {
                // a hard carve across a steep slope: the rider may lose balance
                float leanToToes = AnimLean.cur;
                if (IsRidingFakie)
                    leanToToes = -leanToToes;
                desID = leanToToes < 0.0f ? kAID_CruiseBobbleHS : kAID_CruiseBobbleTS;
            } else {
                if (Crouch.cur <= (1.0f - AbsF(Lean.cur)) * 0.5f)
                    desID = kAID_CruiseFwd;
                else if (mBoostStrength > 0.0f)
                    desID = kAID_CruiseFast;
                else if (speed < kph2cps(60.0f) || isPowder(mSurfaceType))
                    desID = kAID_CruiseCrouchSlow;
                else
                    desID = kAID_CruiseCrouch;
            }
        } else {
            slideAnimLean(*this, 0.0f, kAnimSliderFollowRate);
            float stopThreshSpeed = kph2cps(25.0f);
            if (curID == kAID_CruiseBrakeStopTS || curID == kAID_CruiseBrakeStopHS)
                stopThreshSpeed = kph2cps(35.0f);
            if (speed > stopThreshSpeed || AbsF(Brake.cur) < 0.8f)
                desID = kAID_CruiseBrake;
            else if (Brake.cur > 0.0f)
                desID = IsRidingFakie ? kAID_CruiseBrakeStopTS : kAID_CruiseBrakeStopHS;
            else
                desID = IsRidingFakie ? kAID_CruiseBrakeStopHS : kAID_CruiseBrakeStopTS;
        }
    }
    if (desID != curID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_loseFocus);
#ifdef SKIP_ASM
/** Lets go of a punch that is held, unless the rider takes it into the air. */
void cCruiseControl::loseFocus(eControlState next)
{
    if (next != CS_NaturalAir) {
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block ||
            mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch) {
            mRiderAnim->blendOutAll(kSEQR_GraftCycle, kBlendFast);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 1.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_checkAirMotion);
#ifdef SKIP_ASM
bool cCruiseControl::checkAirMotion()
{
    if (getMotionState() == MS_Air) {
        setControlState(CS_NaturalAir);
        return true;
    }
    return false;
}
#endif
