#include "common.h"
#include "ai/ai.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "pc_hook.h"
#include "replay/frameptr.h"
#include "units.h"
#include "vu0.h"

// Rocking in the gate. The rock is GateAnticipate: 0 all the way back, kGateRockAnimPercent all the way forward, 1 out
// of the gate.
const float kGateRockAnimPercent = 0.62f;
const float kGateRockRate = 4.5f;
const float kGateRockSmooth = 0.2f;
const float kGateLaunchFactor = 73.0f;
const float kGateLaunchMinKPH = 20.0f;

//100%
INCLUDE_ASM("ai/control/gatecontrol", gainFocus__12cGateControl13eControlState);
#ifdef SKIP_ASM
void cGateControl::gainFocus(eControlState prev)
{
    IsRidingFakie = IsGoofyStance;
    mRiderAnim->reset();
    mRiderAnim->IsFlipped = IsRidingFakie;
    mRiderAnim->setHeadingOffset(IsRidingFakie ? 3.1415927f : 0.0f);
    if (GateState == kGS_Sit) {
        mRiderAnim->play(kAID_SitCycle, false, -1.0f);
    } else {
        mRiderAnim->play(kAID_GateRock, false, -1.0f);
        GateState = kGS_GateRock;
    }
    GateAnticipate = 0.0f;
    HeldAtExtremeSec = 0.0f;
    CurThrustMin = 0.0f;
    CurThrustMax = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", update__12cGateControlRC8tGateCmd);
#ifdef SKIP_ASM
void cGateControl::update(const tGateCmd& cmd)
{
    setupBoostWarp(false, false);
    switch (GateState) {
    case kGS_GateRock:
        doGateRock(cmd);
        break;
    case kGS_GateLaunch:
        doGateLaunch(cmd);
        break;
    case kGS_Sit:
        doSit(cmd);
        break;
    case kGS_GetupFromSit:
        doGetupFromSit(cmd);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", isLaunchAllowed__12cGateControl);
#ifdef SKIP_ASM
/** The race runs, and this rider's handicap is over. */
bool cGateControl::isLaunchAllowed()
{
    cAI* pAI = SSXApp->Game->AI;
    bool isAllowed = false;
    if (pAI->CurrentAIState == AIS_Race)
        isAllowed = mStartHandicap <= (int)(pAI->EventTimerTick * kUpdateTime);
    return isAllowed;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", isForceLaunch__12cGateControl);
#ifdef SKIP_ASM
bool cGateControl::isForceLaunch()
{
    if (SSXApp->Game->AI->CurrentAIState == AIS_Race)
        return true;
    if (mFinishTime >= 0.0f)
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", doSit__12cGateControlRC8tGateCmd);
#ifdef SKIP_ASM
/** Sits in the snow until the player pushes forward. */
void cGateControl::doSit(const tGateCmd& cmd)
{
    if (PC_HOOK_HANDLED(gate_sit, static_cast<cRider*>(this))) // PC: a sit-down start's timed get-up (pc/sitstart.cpp)
        return;
    if (cmd.getAnticipate() > 0.0f) {
        mRiderAnim->play(kAID_SitToCruiseFwd, false, -1.0f);
        GateState = kGS_GetupFromSit;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", doGetupFromSit__12cGateControlRC8tGateCmd);
#ifdef SKIP_ASM
void cGateControl::doGetupFromSit(const tGateCmd& cmd)
{
    if (PC_HOOK_HANDLED(gate_getup, static_cast<cRider*>(this))) // PC: a sit-down start held to GO (pc/sitstart.cpp)
        return;
    setupCrouchBrake(1.0f, 0.0f);
    if (mRiderAnim->getCurrentAnimID(kSEQR_Body) == kAID_SitToCruiseFwd) {
        if (getMotionState() == MS_Static && mRiderAnim->getCurrentAnimFramePercent(kSEQR_Body) > 0.5f) {
            mVelocity = getFront() * kph2cps(20.0f);
            setMotionState(MS_Ground);
        }
    } else {
        if (getMotionState() == MS_Air)
            setControlState(CS_NaturalAir);
        else
            setControlState(CS_Cruise);
        GateState = kGS_GateRock;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", doGateRock__12cGateControlRC8tGateCmd);
#ifdef SKIP_ASM
/**
 * Rocks with the stick. A launch right at the end of a wide swing forward is the fastest: kGateLaunchFactor km/h, less
 * for a shorter swing and for every moment held there.
 */
void cGateControl::doGateRock(const tGateCmd& cmd)
{
    float prevValue = GateAnticipate;
    float desire;
    if (cmd.getAnticipate() > 0.0f)
        desire = kGateRockAnimPercent;
    else if (cmd.getAnticipate() < 0.0f)
        desire = 0.0f;
    else
        desire = kGateRockAnimPercent * 0.5f;
    KneeOffset.Set(getStartGateKneeOffset());

    float rate;
    if (AbsF(desire - GateAnticipate) >= kGateRockSmooth)
        rate = AbsF(desire - GateAnticipate) * kGateRockRate;
    else
        rate = kGateRockSmooth * kGateRockRate;
    GateAnticipate = rateslide(GateAnticipate, desire, rate * kUpdateTime);
    HeldAtExtremeSec += kUpdateTime;
    if (prevValue != GateAnticipate) {
        HeldAtExtremeSec = 0.0f;
        if (prevValue < GateAnticipate)
            CurThrustMax = GateAnticipate;
        else
            CurThrustMin = GateAnticipate;
    }

    if (isLaunchAllowed() && isForceLaunch()) {
        float launchSpeed = 0.0f;
        if (desire > 0.5f && HeldAtExtremeSec < 0.4f)
            launchSpeed = kph2cps(kGateLaunchFactor) * (CurThrustMax - CurThrustMin) * (1.0f - GateAnticipate) /
                          (HeldAtExtremeSec + 1.0f);
        if (launchSpeed < kph2cps(kGateLaunchMinKPH))
            launchSpeed = kph2cps(kGateLaunchMinKPH);
        CurThrustMax = launchSpeed;     // doGateLaunch pushes the rider out with it
        GateState = kGS_GateLaunch;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", doGateLaunch__12cGateControlRC8tGateCmd);
#ifdef SKIP_ASM
void cGateControl::doGateLaunch(const tGateCmd& cmd)
{
    KneeOffset.Set(getStartGateKneeOffset());
    GateAnticipate = rateslide(GateAnticipate, 1.0f, kGateRockRate * kGateRockSmooth * kUpdateTime);
    setupCrouchBrake(1.0f, 0.0f);
    if (getMotionState() == MS_Static && GateAnticipate >= kGateRockAnimPercent) {
        mVelocity = getFront() * CurThrustMax;
        setMotionState(MS_Ground);
    }
    if (GateAnticipate == 1.0f) {
        mRiderAnim->play(kAID_CruiseCrouch, false, -1.0f);
        if (getMotionState() == MS_Air)
            setControlState(CS_NaturalAir);
        else
            setControlState(CS_Cruise);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", writeToReplayFrame__12cGateControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGateControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cGateControlState*>(this), sizeof(cGateControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", readFromReplayFrame__12cGateControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGateControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cGateControlState*>(this), sizeof(cGateControlState));
}
#endif
