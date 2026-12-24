#include "common.h"
#include "eefpu.h"
#include "pc_hook.h"
#include "be/beintoption.h"
#include "camera/camera.h"
#include "replay/playbackman.h"
#include "visualfx/transitionman.h"
#include "be/beintplayer.h"
#include "ai/controlcmd.h"
#include "ai/rideranim.h"
#include "ai/missionrider.h"
#include "visualfx/transitionobj.h"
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
#include "units.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "bx/ps2main.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_gainFocus);
#ifdef SKIP_ASM
// t4Vector with an element-wise constructor.
struct t4VectorInit : t4Vector
{
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

extern t4VectorInit t4vect_Origin_12BE20 __asm__("t4vect_Origin");
extern t4VectorInit t4vect_ZAxis_12BE20 __asm__("t4vect_ZAxis");

static inline t4VectorInit AxisAngle_12BE20(const t4VectorInit& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInit(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Enters the start-gate control: faces the rider by its stance and starts the gate rock (or sit) animation.
 *
 * Copies IsGoofyStance into the rider's stance word (+0x320) and the anim's (+0x18), resets mRiderAnim with its root at
 * the origin, turned half a circle about Z when the stance is nonzero. GateState kGS_Sit plays kAID_SitCycle; anything
 * else plays kAID_GateRock and becomes kGS_GateRock. Clears GateAnticipate, HeldAtExtremeSec and both thrusts.
 */
void cGateControl::gainFocus()
{
    cRider* rider0 = this;
    rider0->IsRidingFakie = rider0->IsGoofyStance;
    mRiderAnim->reset();
    cRider* rider1 = this;
    rider1->mRiderAnim->IsFlipped = rider1->IsRidingFakie;
    cRider* rider = this;
    float fakieAngle = 0.0f;
    if (rider->IsRidingFakie != 0) fakieAngle = 3.1415927f;
    cRiderAnim* anim = rider->mRiderAnim;
    anim->OrientationOffset.P = t4vect_Origin_12BE20;
    anim->OrientationOffset.Q = AxisAngle_12BE20(t4vect_ZAxis_12BE20, -fakieAngle);
    if (GateState == cGateControl::kGS_Sit)
    {
        mRiderAnim->play(kAID_SitCycle, false, -1.0f);
    }
    else
    {
        mRiderAnim->play(kAID_GateRock, false, -1.0f);
        GateState = cGateControl::kGS_GateRock;
    }
    GateAnticipate = 0.0f;
    HeldAtExtremeSec = 0.0f;
    CurThrustMin = 0.0f;
    CurThrustMax = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_update);
#ifdef SKIP_ASM
extern "C" void cGateControl_doSit(cGateControl* self, tGateCmd* cmd);
extern "C" void cGateControl_doGetupFromSit(cGateControl* self, tGateCmd* cmd);
extern "C" void cGateControl_doGateRock(cGateControl* self, tGateCmd* cmd);
extern "C" void cGateControl_doGateLaunch(cGateControl* self, tGateCmd* cmd);

/**
 * Runs the start gate for one tick: stops any boost, then runs the handler of the current gate state.
 *
 * Calls cRider_setupBoostWarp(rider, 0, 0), then by GateState: kGS_GateRock doGateRock, kGS_GateLaunch doGateLaunch,
 * kGS_Sit doSit, kGS_GetupFromSit doGetupFromSit.
 *
 * @param cmd  the gate command (On Tour tGateCmd), passed on to the state handler
 */
void cGateControl::update(const tGateCmd& cmd)
{
    setupBoostWarp(false, false);
    switch (GateState)
    {
    case kGS_GateRock:
        this->doGateRock(cmd);
        break;
    case kGS_GateLaunch:
        doGateLaunch(cmd);
        break;
    case kGS_Sit:
        this->doSit(cmd);
        break;
    case kGS_GetupFromSit:
        this->doGetupFromSit(cmd);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_isLaunchAllowed);
#ifdef SKIP_ASM
/**
 * Tells whether the rider may leave the gate: the race is running and its start handicap has elapsed.
 *
 * True in AI state AIS_Race once the race time in whole seconds (EventTimerTick / 60) reaches mStartHandicap.
 *
 * @return 1 when the launch is allowed, otherwise 0
 */
int cGateControl::isLaunchAllowed()
{
    int allowed = 0;
    cAI* gameAi = SSXApp->Game->AI;
    if (gameAi->CurrentAIState == AIS_Race)
    {
        allowed = mStartHandicap <= (int)(gameAi->EventTimerTick * (1.0f / 60.0f));
    }
    return allowed;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_isForceLaunch);
#ifdef SKIP_ASM
/**
 * Tells whether the rider has to launch: the AI is in the Race state or the rider has already finished.
 *
 * doGateRock calls it only after isLaunchAllowed(), which already requires the Race state, so there it is always true.
 *
 * @return true when the AI state is AIS_Race or mFinishTime >= 0, otherwise false
 */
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
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_doSit);
#ifdef SKIP_ASM
/**
 * Sit gate state: stands the rider up once the command pushes forward.
 *
 * When the command's signed 6-bit axis (bits 12-17, scaled by 1/31) is positive, plays anim 2 (get up) and
 * sets GateState to 3 (getup from sit).
 *
 * @param cmd  the gate command (On Tour tGateCmd)
 */
void cGateControl::doSit(const tGateCmd& cmd)
{
    if (PC_HOOK_HANDLED(gate_sit, static_cast<cRider*>(this))) // PC: a sit-down start's timed get-up (pc/sitstart.cpp)
        return;
    if (cmd.Anticipate * (1.0f / 31.0f) > 0.0f)
    {
        mRiderAnim->play(2, false, -1.0f);
        GateState = 3;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_doGetupFromSit);
#ifdef SKIP_ASM
// PORT: prototype mismatch. cRider_setControlState/cRider_setMotionState are defined with one param, but callers pass a
// mode in $a1.


// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector vu0Scale_12C130(const t4Vector& in, float s)
{
#if EE_INLINE_ASM
    t4Vector v = in;
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    t4Vector v = in;
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Getup-from-sit gate state: launches the rider at a fixed speed once the get-up animation is half done.
 *
 * Holds cRider_setupCrouchBrake(rider, 1, 0). While anim slot 2 still plays kAID_SitToCruiseFwd: if MS_Static and past
 * 50%, sets mVelocity = the matrix's front row * 555.56 and switches to MS_Ground. Once that anim is over:
 * CS_NaturalAir if airborne, else CS_Cruise, and GateState kGS_GateRock.
 *
 * @param cmd  the gate command (On Tour tGateCmd); not read
 */
void cGateControl::doGetupFromSit(const tGateCmd& cmd)
{
    if (PC_HOOK_HANDLED(gate_getup, static_cast<cRider*>(this))) // PC: a sit-down start held to GO (pc/sitstart.cpp)
        return;
    setupCrouchBrake(1.0f, 0.0f);
    if (mRiderAnim->getCurrentAnimID(2) == kAID_SitToCruiseFwd)
    {
        if (getMotionState() == MS_Static)
        {
            if (mRiderAnim->getCurrentAnimFramePercent(2) > 0.5f)
            {
                cRider* rider = this;
                *(&rider->mVelocity) = vu0Scale_12C130(*(&rider->mMatrix.row[1]), kph2cps(20.0f));
                setMotionState(MS_Ground);
            }
        }
    }
    else
    {
        if (getMotionState() == MS_Air)
        {
            setControlState(CS_NaturalAir);
        }
        else
        {
            setControlState(CS_Cruise);
        }
        GateState = cGateControl::kGS_GateRock;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_doGateRock);
#ifdef SKIP_ASM
/**
 * Gate rock state: rocks the rider toward the command's lean and launches it once the race allows.
 *
 * Moves GateAnticipate toward 0.62 (axis forward), 0 (back) or 0.31 (centre), faster for big gaps; each
 * change restarts HeldAtExtremeSec and stores the value in CurThrustMax (rising) or CurThrustMin (falling).
 * On launch the speed is 555.56, or (Max - Min) * 2027.78 * (1 - GateAnticipate) / (Held + 1) if higher when
 * pushing forward within 0.4 s of a change; it goes into CurThrustMax and GateState becomes 1. Also pins the
 * knee channel.
 *
 * @param cmd  the gate command (On Tour tGateCmd): bits 12-17 are the signed forward/back axis
 */
void cGateControl::doGateRock(const tGateCmd& cmd)
{
    float fy = cmd.Anticipate * (1.0f / 31.0f);
    float old = GateAnticipate;
    float target;
    if (fy > 0.0f)
        target = 0.62f;
    else if (fy < 0.0f)
        target = 0.0f;
    else
        target = 0.31f;
    float kneeOffset = getStartGateKneeOffset();
    cRider* rider = this;
    rider->mSlewed[18].rate = 0.0f;
    rider->mSlewed[18].target = kneeOffset;
    rider->mSlewed[18].cur = kneeOffset;
    float targetDist = __builtin_fabsf(target - GateAnticipate);
    float rate;
    if (targetDist >= 0.2f)
        rate = targetDist * 4.5f;
    else
        rate = 0.90000004f;
    float step = rate * (1.0f / 60.0f);
    float anticipate = GateAnticipate;
    float n;
    if (anticipate > target + step)
    {
        n = anticipate - step;
    }
    else
    {
        n = target;
        if (anticipate < target - step)
            n = anticipate + step;
    }
    GateAnticipate = n;
    HeldAtExtremeSec = HeldAtExtremeSec + 1.0f / 60.0f;
    if (old != n)
    {
        HeldAtExtremeSec = 0.0f;
        if (old < n)
            CurThrustMax = n;
        else
            CurThrustMin = n;
    }
    if (isLaunchAllowed() == 0) return;
    if (isForceLaunch() == 0) return;
    float z = 0.0f;
    if (target > 0.5f && HeldAtExtremeSec < 0.4f)
    {
        float extremeSec = HeldAtExtremeSec;
        z = (CurThrustMax - CurThrustMin) * kph2cps(73.0f) * (1.0f - GateAnticipate) / (extremeSec + 1.0f);
    }
    if (z < kph2cps(20.0f))
        z = kph2cps(20.0f);
    CurThrustMax = z;
    GateState = 1;
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_doGateLaunch);
#ifdef SKIP_ASM
/**
 * Gate launch state: pushes the rider out of the gate at the launch speed chosen by doGateRock.
 *
 * Moves GateAnticipate toward 1.0 by 0.015 per tick and holds cRider_setupCrouchBrake(rider, 1, 0). While Static
 * (MS_Static) with GateAnticipate >= 0.62, sets mVelocity = the front row * CurThrustMax and switches to Ground. At 1.0
 * plays kAID_CruiseCrouch and leaves the gate: CS_NaturalAir if airborne, else CS_Cruise.
 *
 * @param cmd  the gate command (On Tour tGateCmd); not read
 */
void cGateControl::doGateLaunch(const tGateCmd& cmd)
{
    float kneeOffset = getStartGateKneeOffset();
    cRider* riderObj = this;
    riderObj->mSlewed[18].rate = 0.0f;
    riderObj->mSlewed[18].target = kneeOffset;
    riderObj->mSlewed[18].cur = kneeOffset;
    float anticipateStep = 0.0150000015f;
    float anticipate = GateAnticipate;
    float n;
    if (anticipate > 1.015f)
    {
        n = anticipate - anticipateStep;
    }
    else
    {
        n = 1.0f;
        if (anticipate < 0.985f)
            n = anticipate + anticipateStep;
    }
    GateAnticipate = n;
    setupCrouchBrake(1.0f, 0.0f);
    if (getMotionState() == MS_Static && GateAnticipate >= 0.62f)
    {
        cRider* rider = this;
        *(&rider->mVelocity) = vu0Scale_12C130(*(&rider->mMatrix.row[1]), CurThrustMax);
        setMotionState(MS_Ground);
    }
    if (GateAnticipate == 1.0f)
    {
        mRiderAnim->play(kAID_CruiseCrouch, false, -1.0f);
        if (getMotionState() == MS_Air)
        {
            setControlState(CS_NaturalAir);
        }
        else
        {
            setControlState(CS_Cruise);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the gate control's state (its first 0x14 bytes, GateState to GateAnticipate) to a replay frame.
 *
 * @param obj  the replay frame (On Tour cReplayFramePtr); its virtual write (slot 1) does the copy
 */
void cGateControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cGateControlState*>(this), 20);
}
#endif

//100%
INCLUDE_ASM("ai/control/gatecontrol", cGateControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the gate control's state (its first 0x14 bytes, GateState to GateAnticipate) from a replay frame.
 *
 * @param obj  the replay frame (On Tour cReplayFramePtr); its virtual read (slot 2) does the copy
 */
void cGateControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cGateControlState*>(this), 20);
}
#endif
