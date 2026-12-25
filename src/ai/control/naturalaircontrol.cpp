#include "common.h"
#include "ai/control/animslider.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "units.h"

const float kNaturalAirLeanRate = 3.0f * kUpdateTime;
const float kNaturalAirCrouchRate = 3.0f * kUpdateTime;
const float kNaturalAirBrakeRate = 3.0f * kUpdateTime;
const float kSliderUnwindToPrewind = 2.0f * kUpdateTime;

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", gainFocus__18cNaturalAirControl13eControlState);
#ifdef SKIP_ASM
/** Remembers what the rider held when he left the ground: it goes on until it is let go. */
void cNaturalAirControl::gainFocus(eControlState prev)
{
    float mag = AbsF(Lean.cur);
    if (mag < Crouch.cur)
        mag = Crouch.cur;
    LimitMag = mag;
    LimitAng = ATan2F(Crouch.cur, Lean.cur);
    IsPunchHeld = true;
    IsGrabHeld = true;
    InitGrabHeld = kNoGrab;
    PrewindSpin.RateSlide(0.0f, kSliderUnwindToPrewind);
    PrewindFlip.RateSlide(0.0f, kSliderUnwindToPrewind);
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", update__18cNaturalAirControlRC14tNaturalAirCmd);
#ifdef SKIP_ASM
/**
 * Off the ground without a jump: the rider goes on in his riding pose for as long as the player holds what he held at
 * the edge. Once all is let go, the spin control takes over, and the sticks mean tricks.
 */
void cNaturalAirControl::update(const tNaturalAirCmd& cmd)
{
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (IsPunchHeld) {
        IsPunchHeld = cmd.AttackLeft || cmd.AttackRight;
        if (checkForPunch(cmd.AttackLeft, cmd.AttackRight))
            return;
    } else {
        checkForPunch(false, false);
    }

    float desTurn = cmd.getCruiseTurn();
    float desCrouch = cmd.getCruiseCrouch();
    if (cmd.Handplant) {
        if (checkHandplantCollisions(desCrouch > 0.5f))
            return;
        desCrouch = 1.0f;
    }
    if (checkRailBoardCollisions())
        return;
    setupBoostWarp(false, false);

    if (IsGrabHeld && InitGrabHeld == kNoGrab)
        InitGrabHeld = cmd.GrabID;
    if (cmd.GrabID != InitGrabHeld || cmd.GrabID == kNoGrab)
        IsGrabHeld = false;
    if (!IsGrabHeld && InitGrabHeld != kNoGrab)
        LimitMag = -1.0f;

    // The stick counts as let go when it is well inside of where it was, or a quarter turn away from it.
    float curMag = desCrouch;
    if (desCrouch <= AbsF(desTurn))
        curMag = AbsF(desTurn);
    float curAng = ATan2F(desCrouch, desTurn);
    if (LimitMag < 0.0f || curMag <= MaxOf(LimitMag - 0.5f, 0.0f) ||
        AbsF(minradian(curAng - LimitAng)) > deg2rad(90.0f)) {
        LimitMag = -1.0f;
        desCrouch = 0.0f;
        desTurn = 0.0f;
    }
    Lean.RateSlide(desTurn, kNaturalAirLeanRate);
    AnimLean.RateSlide(Lean.cur, kNaturalAirLeanRate);
    Crouch.RateSlide(desCrouch, kNaturalAirCrouchRate);
    Brake.RateSlide(0.0f, kNaturalAirBrakeRate);

    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    if (Crouch.cur == 0.0f && Brake.cur == 0.0f && Lean.cur == 0.0f && !IsGrabHeld) {
        if (curID != kAID_AirCycle && mRiderAnim->getCurrentAnimCategory(kSEQR_Body) != kANCAT_IntoAir)
            mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        setControlState(CS_Spin);
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) != kANCAT_IntoAir) {
        int desID = kAID_CruiseAirCrouch;
        if (Crouch.cur <= (1.0f - AbsF(Lean.cur)) * 0.5f)
            desID = kAID_CruiseAirFwd;
        if (desID != curID)
            mRiderAnim->play(desID, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_loseFocus);
#ifdef SKIP_ASM
/** Lets go of a punch that is held, unless the rider takes it back to the ground. */
void cNaturalAirControl::loseFocus(eControlState next)
{
    if (next != CS_Cruise) {
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Block ||
            mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_Punch) {
            mRiderAnim->blendOutAll(kSEQR_GraftCycle, kBlendFast);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Graft)->TimeScale = 1.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", writeToReplayFrame__18cNaturalAirControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cNaturalAirControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cNaturalAirControlState*>(this), sizeof(cNaturalAirControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", readFromReplayFrame__18cNaturalAirControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cNaturalAirControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cNaturalAirControlState*>(this), sizeof(cNaturalAirControlState));
}
#endif
