#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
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
#include "placementnew.h"
#include "units.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "sound/audiointerface.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
// t4Vector with an element-wise constructor.
struct t4VectorInit : t4Vector
{
    t4VectorInit() {}
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

void cRider_verifyRailslideModeDEBUG_view(void* rider) __asm__("cRider_verifyRailslideModeDEBUG");
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_gainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Enters the board-press control: starts in BP_Into with all timers and the ollie latch cleared.
 *
 * Sets State to 0 (BP_Into), clears BalanceSec, OffBalanceSec, PressTimer and IsOllieHeld, and clears the
 * rider's board-press jump latch (rider + 0x360).
 */
void cBoardPressControl::gainFocus()
{
    State = 0;
    JumpHeldSec = 0.0f;
    BalanceSec = 0.0f;
    OffBalanceSec = 0.0f;
    PressTimer = 0.0f;
    IsOllieHeld = 0;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_update);
#ifdef SKIP_ASM
extern "C" bool cBoardPressControl_checkAirMotion(cBoardPressControl*);
extern "C" void cBoardPressControl_handleIntoState(cBoardPressControl* self, tBoardPressCmd* in);
extern "C" void cBoardPressControl_handleBalanceState(cBoardPressControl* self, tBoardPressCmd* cmd);
extern "C" void cBoardPressControl_handleExitState(cBoardPressControl* self, tBoardPressCmd* in);
// PORT: cBoardPressControl_handleIntoAirState is defined with one param, but this caller passes the input in $a1.
void cBoardPressControl_handleIntoAirState_2(void* self, const void* in)
    __asm__("cBoardPressControl_handleIntoAirState__FPv");

static inline float aiClamp_12FC80(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

/**
 * Updates the board-press control (CS_BoardPress): steering, boost and the handler for the current press
 * phase.
 *
 * The finish, reset (bit 12), rail-attach, airborne (checkAirMotion) and jump (cRider_checkForPrewind with
 * JumpHeld/JumpPressed, bits 15/16) checks may each end the tick. Then boost from BoostHeld/BoostPressed
 * (bits 14/13), crouch and brake targets 0, and either the rail balance (bits 24-29, clamped to +-0.5) with a
 * rail style or the turn from CruiseTurn (bits 18-23) clamped to +-||pivot| - 0.5|. After the reaction and
 * proximity updates (cRider_checkForReaction, cRider_checkForProximityAction) it runs the State handler:
 * handleIntoState, handleBalanceState, cBoardPressControl_handleIntoAirState (BP_IntoAir, which only sets BP_Balance) or
 * handleExitState.
 *
 * @param in  the command (On Tour tBoardPressCmd)
 */
void cBoardPressControl::update(const tBoardPressCmd& in)
{
    if (checkForFinishLine())
        return;
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;
    if (this->checkAirMotion())
        return;
    int w = *(int*)&in;
    if (checkForPrewind((w >> 15) & 1, (w >> 16) & 1))
        return;
    int w2 = *(int*)&in;
    setupBoostWarp((w2 >> 14) & 1, (w2 >> 13) & 1);
    setupCrouchBrake(0.0f, 0.0f);
    cRider* rider = this;
    if (rider->RailslideMode != kRSM_None)
    {
        rider->setupRailBalance(aiClamp_12FC80(in.RailBalance * (1.0f / 31.0f), -0.5f, 0.5f));
    }
    else
    {
        float absPivot = AbsF(rider->mSlewed[12].cur);
        float maxTurn;
        if (absPivot > 0.5f)
            maxTurn = absPivot - 0.5f;
        else
            maxTurn = 0.5f - absPivot;
        setupLean(aiClamp_12FC80(in.CruiseTurn * (1.0f / 31.0f), -maxTurn, maxTurn));
    }
    checkForReaction();
    checkForProximityAction();
    switch (State)
    {
    case kBP_Into:
        this->handleIntoState(in);
        break;
    case kBP_Balance:
        this->handleBalanceState(in);
        break;
    case kBP_IntoAir:
        cBoardPressControl_handleIntoAirState_2(this, &in);
        break;
    case kBP_Exit:
        this->handleExitState(in);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves the board-press control: clears the press mode and lets the press and board depth decay to 0.
 *
 * Sets PressMode (rider + 0x330, On Tour ePressMode) to 0, the board-depth channel (rider + 0x274) to target
 * 0 at rate 1/60 and the press-depth channel (rider + 0x268) to target 0 at rate 1/30.
 */
void cBoardPressControl::loseFocus()
{
    cRider* rider = this;
    rider->PressMode = 0;
    cRider* rider2 = this;
    rider2->mSlewed[11].rate = 1.0f / 60.0f;
    rider2->mSlewed[11].target = 0.0f;
    cRider* rider3 = this;
    rider3->mSlewed[10].rate = 1.0f / 30.0f;
    rider3->mSlewed[10].target = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_changeFakieBoardPress);
#ifdef SKIP_ASM
static inline t4VectorInit AxisAngle_12FEC8(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInit(s * axis.x, s * axis.y, s * axis.z, c);
}

/**
 * Flips the rider's stance for a board pivot: toggles switch stance and swaps the nose and tail sides.
 *
 * Toggles the switch flag (IsRidingFakie), sets the animation orientation offset to a turn of 0 or pi about Z
 * (t4vect_Origin, t4vect_ZAxis) and copies the flag to the animator's IsFlipped; swaps rail styles kRSM_Riding and
 * kRSM_Fakie (RailslideMode) and negates the pivot value and target (mSlewed[12]).
 */
void cBoardPressControl::changeFakieBoardPress()
{
    IsRidingFakie ^= 1;
    cRider* rider = this;
    float fakieAngle = 0.0f;
    if (rider->IsRidingFakie != 0) fakieAngle = 3.1415927f;
    cRiderAnim* anim = rider->mRiderAnim;
    anim->OrientationOffset.P = t4vect_Origin;
    anim->OrientationOffset.Q = AxisAngle_12FEC8(t4vect_ZAxis, -fakieAngle);
    cRider* rider2 = this;
    rider2->mRiderAnim->IsFlipped = rider2->IsRidingFakie;
    cRider* rider3 = this;
    if (rider3->RailslideMode == kRSM_Riding)
    {
        rider3->RailslideMode = kRSM_Fakie;
    }
    else if (rider3->RailslideMode == kRSM_Fakie)
    {
        rider3->RailslideMode = kRSM_Riding;
    }
    mSlewed[12].cur = -mSlewed[12].cur;
    mSlewed[12].target = -mSlewed[12].target;
    cRider_verifyRailslideModeDEBUG_view(static_cast<cRider*>(this));
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkAirMotion);
#ifdef SKIP_ASM
/**
 * Handles a board press that has left the ground: finishes a pivot, then switches to the air control.
 *
 * Acts only in MS_Air and clears any rail style. In BP_IntoAir it sends the pivot (rider + 0x280) to 0 (clips
 * kAID_TailPivotL / kAID_TailPivotR) or to +-1 (clips kAID_NosePivotL / kAID_NosePivotR) and waits until it is within
 * 0.15 of that; then it scores the pivot and the press (cRiderMetrix_evPressPivot, cRiderMetrix_evPressEnd), plays
 * kAID_AirCycle and requests CS_Spin. Otherwise a playing pivot clip first sets BP_IntoAir, and any other clip gives
 * the ollie clip kAID_NoseOllie (nose) or kAID_TailOllie and CS_Spin.
 *
 * @return true when the rider is airborne (the caller's tick ends), false on the ground
 */
bool cBoardPressControl::checkAirMotion()
{
    int k = getMotionState();
    if (k != MS_Air)
        return false;
    cRider* rider = this;
    if (rider->RailslideMode != kRSM_None)
    {
        rider->RailslideMode = kRSM_None;
        cRider_verifyRailslideModeDEBUG_view(static_cast<cRider*>(this));
    }
    int anim = mRiderAnim->getCurrentAnimID(2);
    if (State == cBoardPressControl::kBP_IntoAir)
    {
        int ok = 0;
        if (anim == kAID_TailPivotL || anim == kAID_TailPivotR)
        {
            cRider* rider2 = this;
            rider2->mSlewed[12].target = 0.0f;
            rider2->mSlewed[12].rate = rider2->mTimeScale * 0.025000002f;
            ok = AbsF(mSlewed[12].cur) <= 0.15f;
        }
        else if (anim == kAID_NosePivotL || anim == kAID_NosePivotR)
        {
            cRider* rider2 = this;
            if (rider2->mSlewed[12].cur < 0.0f)
            {
                rider2->mSlewed[12].target = -1.0f;
                rider2->mSlewed[12].rate = rider2->mTimeScale * 0.025000002f;
            }
            else
            {
                rider2->mSlewed[12].target = 1.0f;
                rider2->mSlewed[12].rate = rider2->mTimeScale * 0.025000002f;
            }
            ok = 0.85f <= AbsF(mSlewed[12].cur);
        }
        if (ok == 0)
            return true;
        cRider* rider3 = this;
        flagEventBoostPowerUp(1, rider3->mMetrix->evPressPivot(rider3->PressMode));
        flagEventBoostPowerUp(1, mMetrix->evPressEnd());
        mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        setControlState(CS_Spin);
        return true;
    }
    if (anim == kAID_TailPivotL || anim == kAID_TailPivotR || anim == kAID_NosePivotL || anim == kAID_NosePivotR)
    {
        State = cBoardPressControl::kBP_IntoAir;
    }
    else
    {
        cRider* rider4 = this;
        if (rider4->PressMode == kPM_Nose)
            rider4->mRiderAnim->play(kAID_NoseOllie, false, -1.0f);
        else
            rider4->mRiderAnim->play(kAID_TailOllie, false, -1.0f);
        setControlState(CS_Spin);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_handleIntoState);
#ifdef SKIP_ASM
/**
 * Runs the press-in phase (BP_Into): pushes the press and board depth in, and enters the balance phase at
 * full depth.
 *
 * Letting go (BoardPress exactly 0 and |BoardPivot| < 0.5, word 1 bits 0-5 and 6-11) sends the press depth (rider +
 * 0x268) to 0 at 2 * mTimeScale / 60, plays the release clip kAID_TailOutof (tail) or kAID_NoseOutof and enters
 * BP_Exit. Otherwise the board depth (rider + 0x274) approaches 0.5 at mTimeScale / 60 and the press depth 1 at twice
 * that; at exactly 1 it scores the press (cRiderMetrix_evPressStart), enters BP_Balance and plays kAID_TailBalance with
 * the pivot at 1 (tail) or kAID_NoseBalance with it at 0.
 *
 * @param in  the command (On Tour tBoardPressCmd)
 */
void cBoardPressControl::handleIntoState(const tBoardPressCmd& in)
{
    float fx = in.BoardPress * (1.0f / 31.0f);
    float fy = in.BoardPivot * (1.0f / 31.0f);
    if (fx == 0.0f && AbsF(fy) < 0.5f)
    {
        cRider* rider = this;
        rider->mSlewed[10].target = 0.0f;
        rider->mSlewed[10].rate = rider->mTimeScale * 2.0f * (1.0f / 60.0f);
        State = cBoardPressControl::kBP_Exit;
        cRider* rider2 = this;
        if (rider2->PressMode == kPM_Tail)
        {
            rider2->mRiderAnim->play(kAID_TailOutof, false, -1.0f);
        }
        else
        {
            rider2->mRiderAnim->play(kAID_NoseOutof, false, -1.0f);
        }
        return;
    }
    cRider* rider = this;
    rider->mSlewed[11].rate = rider->mTimeScale * (1.0f / 60.0f);
    rider->mSlewed[11].target = 0.5f;
    cRider* rider2 = this;
    rider2->mSlewed[10].target = 1.0f;
    rider2->mSlewed[10].rate = rider2->mTimeScale * 2.0f * (1.0f / 60.0f);
    cRider* rider3 = this;
    if (rider3->mSlewed[10].cur == 1.0f)
    {
        flagEventBoostPowerUp(1, rider3->mMetrix->evPressStart(rider3->PressMode));
        State = cBoardPressControl::kBP_Balance;
        cRider* rider4 = this;
        if (rider4->PressMode == kPM_Tail)
        {
            rider4->mRiderAnim->play(kAID_TailBalance, false, -1.0f);
            cRider* rider5 = this;
            rider5->mSlewed[12].rate = 0.0f;
            rider5->mSlewed[12].target = 1.0f;
            rider5->mSlewed[12].cur = 1.0f;
        }
        else
        {
            rider4->mRiderAnim->play(kAID_NoseBalance, false, -1.0f);
            cRider* rider5 = this;
            rider5->mSlewed[12].target = 0.0f;
            rider5->mSlewed[12].cur = 0.0f;
            rider5->mSlewed[12].rate = 0.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_handleBalanceState);
#ifdef SKIP_ASM
extern "C" int cBoardPressControl_checkForFakie(cBoardPressControl* self);
extern "C" int cBoardPressControl_checkForOllie(cBoardPressControl* self, tBoardPressCmd* cmd);
extern "C" int cBoardPressControl_checkForPivot(cBoardPressControl* self, tBoardPressCmd* a1);
extern "C" int cBoardPressControl_checkForWipeout(cBoardPressControl* self, tBoardPressCmd* a1);
extern "C" int cBoardPressControl_checkForExit(cBoardPressControl* self, tBoardPressCmd* cmd);

/**
 * Runs the balance phase (BP_Balance): tries a reverse, an ollie, a pivot, the over-press crash and the exit,
 * in that order.
 *
 * The first of checkForFakie, checkForOllie, checkForPivot, checkForWipeout and checkForExit that returns nonzero ends
 * the tick. When it is checkForExit, the press depth (rider + 0x268) goes to 0 at 2 * mTimeScale / 60, the release clip
 * kAID_TailOutof (tail) or kAID_NoseOutof plays and State becomes BP_Exit.
 *
 * @param cmd  the command (On Tour tBoardPressCmd)
 */
void cBoardPressControl::handleBalanceState(const tBoardPressCmd& cmd)
{
    if (checkForFakie() != 0) return;
    if (checkForOllie(cmd) != 0) return;
    if (checkForPivot(cmd) != 0) return;
    if (checkForWipeout(cmd) != 0) return;
    if (checkForExit(cmd) != 0)
    {
        cRider* rider = this;
        rider->mSlewed[10].target = 0.0f;
        rider->mSlewed[10].rate = rider->mTimeScale * 2.0f * (1.0f / 60.0f);
        cRider* rider2 = this;
        if (rider2->PressMode == kPM_Tail)
        {
            rider2->mRiderAnim->play(kAID_TailOutof, false, -1.0f);
        }
        else
        {
            rider2->mRiderAnim->play(kAID_NoseOutof, false, -1.0f);
        }
        State = cBoardPressControl::kBP_Exit;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_handleIntoAirState__FPv);
#ifdef SKIP_ASM
/**
 * cBoardPressControl's handler for the BP_IntoAir state: sets the state word (+0) to 1 (BP_Balance).
 *
 * cBoardPressControl_update calls it for state 2 and passes the input in a1, which it ignores.
 */
void cBoardPressControl::handleIntoAirState()
{
    State = 1;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_handleExitState);
#ifdef SKIP_ASM
/**
 * Runs the release phase (BP_Exit): allows a re-press while the press depth drains, then leaves the board
 * press.
 *
 * While a release clip (kAID_TailOutof or kAID_NoseOutof) plays and the press depth (mSlewed[10].cur) is above 0,
 * pushing BoardPress past 0.5 the same way again re-presses: clip kAID_TailInto (tail) or kAID_NoseInto (nose),
 * PressMode to match, depth target 1 and BP_Into. Otherwise it scores the end of a nose or tail press
 * (cRiderMetrix_evPressEnd) and goes back to the rail (rail cycle clip, CS_Railslide) in rail motion, else to CS_Cruise
 * after restoring the stance (cRider_undoRailslideModeOrientation).
 *
 * @param in  the command (On Tour tBoardPressCmd)
 */
void cBoardPressControl::handleExitState(const tBoardPressCmd& in)
{
    int anim = mRiderAnim->getCurrentAnimID(2);
    cRider* rider;
    if ((anim == kAID_TailOutof || anim == kAID_NoseOutof) && 0.0f < (rider = this)->mSlewed[10].cur)
    {
        float fx = in.BoardPress * (1.0f / 31.0f);
        if ((fx < -0.5f && anim == kAID_TailOutof) || (0.5f < fx && anim == kAID_NoseOutof))
        {
            if (fx < 0.0f)
            {
                mRiderAnim->play(kAID_TailInto, false, -1.0f);
                PressMode = kPM_Tail;
            }
            else
            {
                mRiderAnim->play(kAID_NoseInto, false, -1.0f);
                PressMode = kPM_Nose;
            }
            cRider* rider2 = this;
            rider2->mSlewed[10].target = 1.0f;
            rider2->mSlewed[10].rate = rider2->mTimeScale * 2.0f * (1.0f / 60.0f);
            State = cBoardPressControl::kBP_Into;
        }
        return;
    }
    rider = this;
    if (rider->PressMode == kPM_Nose || rider->PressMode == kPM_Tail)
    {
        flagEventBoostPowerUp(1, rider->mMetrix->evPressEnd());
    }
    if (getMotionState() == MS_Railslide)
    {
        mRiderHandler->playGainFocusAnim(false);
        setControlState(CS_Railslide);
    }
    else
    {
        undoRailslideModeOrientation();
        setControlState(CS_Cruise);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkForFakie);
#ifdef SKIP_ASM
/**
 * Tries a reverse turn during a balanced board press, which swaps the press between nose and tail.
 *
 * Returns true at once while a reverse clip (kAID_NoseChangeFakie or kAID_TailChangeFakie) plays. Nothing is tried
 * while a pivot clip plays, off the ground (motion not MS_Ground) or with a spin rate (mSpinRate) set; otherwise, when
 * cRider_isChangeFakieGround starts a reverse turn, it plays kAID_NoseChangeFakie and makes a nose press a tail press,
 * or plays kAID_TailChangeFakie and makes it a nose press.
 *
 * @return true when a reverse is playing or was started, otherwise false
 */
bool cBoardPressControl::checkForFakie()
{
    int curAnimId = mRiderAnim->getCurrentAnimID(2);
    if (curAnimId == kAID_NoseChangeFakie || curAnimId == kAID_TailChangeFakie) return true;
    if (curAnimId == kAID_TailPivotL || curAnimId == kAID_TailPivotR || curAnimId == kAID_NosePivotL
        || curAnimId == kAID_NosePivotR) return false;
    if (getMotionState() != MS_Ground) return false;
    cRider* rider = this;
    if (rider->mSpinRate != 0.0f) return false;
    if (cRider_isChangeFakieGround((char*)rider) != 0)
    {
        cRider* rider2 = this;
        if (rider2->PressMode == kPM_Nose)
        {
            rider2->mRiderAnim->play(kAID_NoseChangeFakie, false, -1.0f);
            PressMode = kPM_Tail;
        }
        else
        {
            rider2->mRiderAnim->play(kAID_TailChangeFakie, false, -1.0f);
            PressMode = kPM_Nose;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkForOllie);
#ifdef SKIP_ASM
extern "C" void cBoardPressControl_blendOutOfPivot(cBoardPressControl*);
// PORT: prototype mismatch. cRider_setControlState/cRider_setMotionState are defined with one param, but callers pass a
// mode in $a1.

/**
 * Pops an ollie out of the board press when the ollie button (R3) is let go after being held.
 *
 * OllieHeld (bit 17) sets IsOllieHeld; once the bit is clear again, the pivot is finalised
 * (cBoardPressControl_blendOutOfPivot), clip kAID_TailOllie (|pivot| > 0.5) or kAID_NoseOllie plays, any rail style is
 * cleared, and the rider takes off (cRider_applyJumpPop with 1.0, MS_Air, CS_Spin, cSSXAudio_Lift).
 *
 * @param cmd  the command (On Tour tBoardPressCmd)
 * @return true when the ollie was started, otherwise false
 */
bool cBoardPressControl::checkForOllie(const tBoardPressCmd& cmd)
{
    int mask = 0x20000;
    if (*(int*)&cmd & mask) IsOllieHeld = 1;
    int ok = IsOllieHeld != 0 && (*(int*)&cmd & mask) == 0;
    float speed = AbsF(mSlewed[12].cur);
    if (!ok) return false;
    blendOutOfPivot();
    if (speed > 0.5f)
    {
        mRiderAnim->play(kAID_TailOllie, false, -1.0f);
    }
    else
    {
        mRiderAnim->play(kAID_NoseOllie, false, -1.0f);
    }
    cRider* rider = this;
    if (rider->RailslideMode != kRSM_None)
    {
        rider->RailslideMode = kRSM_None;
        cRider_verifyRailslideModeDEBUG_view(static_cast<cRider*>(this));
    }
    applyJumpPop(1.0f);
    setMotionState(MS_Air);
    setControlState(CS_Spin);
    cSSXAudio_Lift(gSSXAudio, static_cast<cRider*>(this));
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkForPivot);
#ifdef SKIP_ASM
extern "C" void cBoardPressControl_autoCompletePivot(cBoardPressControl*);


static inline float aiAtan2_08D8(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f) return y;
        if (y >= 0.0f) return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f) r += 3.1415927f;
        else r -= 3.1415927f;
    }
    return r;
}

static inline float aiWrap_08D8(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline void aiSetLean_08D8(char* vr, float v)
{
    cRider* r = (cRider*)vr;
    r->mSlewed[12].rate = 0.0f;
    r->mSlewed[12].cur = r->mSlewed[12].target = v;
}


/**
 * Drives the board pivot from the stick: turns the pivot toward the stick angle and plays the pivot clips.
 *
 * With both sticks under 0.1, when moving against mGroundForward, or with IsOllieHeld, the pivot springs back
 * (autoCompletePivot); once |pivot| is within 0.2 of 0 or 1 it is finalised (blendOutOfPivot; PressTimer = 1 when idle)
 * and false is returned. Otherwise atan2(BoardPivot, BoardPress) (pivot negated in switch stance) is compared with
 * pivot * pi: outside a pivot clip a gap of 27 degrees or more kicks the pivot to +-0.15 or +-0.85, else it turns by
 * gap * 2 * mTimeScale / 60. Between 0.15 and 0.85 the board depth targets 0.5 and the pivot clip plays
 * (kAID_NosePivotL / kAID_NosePivotR nose, kAID_TailPivotL / kAID_TailPivotR tail, by sign), flipping the stance
 * (changeFakieBoardPress) as a pivot starts.
 *
 * @param in  the command (On Tour tBoardPressCmd)
 * @return true while a pivot is in progress, false when there is none
 */
bool cBoardPressControl::checkForPivot(const tBoardPressCmd& in)
{
    cBoardPressControl* self = this;
    float stickX = in.BoardPress * (1.0f / 31.0f);
    float stickY = in.BoardPivot * (1.0f / 31.0f);
    float aa = AbsF(stickY);
    float ab = AbsF(stickX);
    float stickMag = aa < ab ? ab : aa;
    cRider* rider0;
    if (stickMag < 0.1f || Vec4Dot((rider0 = this)->mVelocity, rider0->mGroundForward) < 0.0f ||
        self->IsOllieHeld != 0)
    {
        self->autoCompletePivot();
        float absPivot = AbsF(self->mSlewed[12].cur);
        if (absPivot <= 0.2f || absPivot >= 0.8f)
        {
            if (stickMag < 0.1f)
                self->PressTimer = 1.0f;
            self->blendOutOfPivot();
            return false;
        }
        return true;
    }
    if (rider0->IsRidingFakie != 0)
        stickY = -stickY;
    float ang = aiAtan2_08D8(stickY, stickX);
    float curAngle = self->mSlewed[12].cur * 3.1415927f;
    float deltaAngle = aiWrap_08D8(ang - curAngle);
    int anim = self->mRiderAnim->getCurrentAnimID(2);
    int special = anim == kAID_TailPivotL || anim == kAID_TailPivotR || anim == kAID_NosePivotL
        || anim == kAID_NosePivotR;
    if (!special && AbsF(deltaAngle) >= deg2rad(27.0f))
    {
        cRider* rider = this;
        if (AbsF(rider->mSlewed[12].cur) > 0.5f)
        {
            if (deltaAngle > 0.0f)
                aiSetLean_08D8(((char*)rider), -0.85f);
            else
                aiSetLean_08D8(((char*)rider), 0.85f);
        }
        else
        {
            if (deltaAngle < 0.0f)
                aiSetLean_08D8(((char*)rider), -0.15f);
            else
                aiSetLean_08D8(((char*)rider), 0.15f);
        }
    }
    else
    {
        cRider* rider = this;
        float step = deltaAngle * (1.0f / 60.0f) * (rider->mTimeScale * 2.0f);
        float nh;
        if (curAngle < 0.0f && step > 0.0f)
            nh = aiWrap_08D8(curAngle + step - 6.2831855f);
        else if (curAngle > 0.0f && step < 0.0f)
            nh = aiWrap_08D8(curAngle + step + 6.2831855f);
        else
            nh = aiWrap_08D8(curAngle + step);
        aiSetLean_08D8(((char*)static_cast<cRider*>(this)), nh * 0.31830987f);
    }
    cRider* rider3 = this;
    float absPivot = AbsF(rider3->mSlewed[12].cur);
    if (absPivot >= 0.15f && absPivot <= 0.85f)
    {
        rider3->mSlewed[11].target = 0.5f;
        rider3->mSlewed[11].rate = rider3->mTimeScale * (1.0f / 60.0f);
        cRider* rider2 = this;
        int na;
        if (rider2->PressMode == kPM_Nose)
            na = rider2->mSlewed[12].cur > 0.0f ? kAID_NosePivotL : kAID_NosePivotR;
        else
            na = rider2->mSlewed[12].cur > 0.0f ? kAID_TailPivotL : kAID_TailPivotR;
        if (anim == na)
            return true;
        if (!special)
            self->changeFakieBoardPress();
        self->mRiderAnim->play(na, false, -1.0f);
        return true;
    }
    self->blendOutOfPivot();
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkForWipeout);
#ifdef SKIP_ASM
struct sCurvePt_130DD0
{
    float x, y;
};

struct sCurve_130DD0
{
    sCurvePt_130DD0 p[4];
};

extern sCurve_130DD0* kBPEasyBalanceRate;
extern sCurve_130DD0* kBPHardBalanceRate;

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorInit Scale_130DD0(const t4Vector& v, float s)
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

// PORT: PS2-only VU0 inline asm (vector divided by scalar).
static inline t4VectorInit Div_130DD0(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorInit r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorInit r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Lerp_130DD0(float x0, float y0, float x1, float y1, float x)
{
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}

static inline float Curve_130DD0(const sCurve_130DD0* c, float x)
{
    if (c->p[1].x < x)
    {
        if (c->p[2].x < x)
        {
            if (c->p[3].x < x)
                return c->p[3].y;
            return Lerp_130DD0(c->p[2].x, c->p[2].y, c->p[3].x, c->p[3].y, x);
        }
        return Lerp_130DD0(c->p[1].x, c->p[1].y, c->p[2].x, c->p[2].y, x);
    }
    if (x < c->p[0].x)
        return c->p[0].y;
    return Lerp_130DD0(c->p[0].x, c->p[0].y, c->p[1].x, c->p[1].y, x);
}

/**
 * Sets the board-depth target from the press input, and crashes the rider when the board stays at full depth
 * for over a second.
 *
 * BalanceSec counts the time in the press and OffBalanceSec the time at full depth (rider + 0x274 == 1). The target is
 * the press (word 1 bits 0-5, negated for a tail press, at least 0), capped at 0.5 + BalanceSec / 2 in the first second
 * and then snapped to 0 or 1 (1 when it or |BoardPivot| exceeds 0.5). The rate is 1 when crossing 0.5, else a blend
 * over 5 s of the curves kBPEasyBalanceRate and kBPHardBalanceRate, with the Whooh speech (cSSXAudio_SpeakOffBalance) above depth
 * 0.8. After 1 s at full depth it calls the hard crash cRider_flagEventWipeout with kAID_WH_TailBwd2FwdFaceUp (tail) or
 * kAID_WH_NoseFwd2FwdFaceDown (nose).
 *
 * @param in  the command (On Tour tBoardPressCmd)
 * @return true when the crash was started, otherwise false
 */
bool cBoardPressControl::checkForWipeout(const tBoardPressCmd& in)
{
    cRider* rider = this;
    float k = rider->mTimeScale * (1.0f / 60.0f);
    BalanceSec += k;
    if (rider->mSlewed[11].cur == 1.0f)
        OffBalanceSec += k;
    else
        OffBalanceSec = 0.0f;
    float desPress = in.BoardPress * (1.0f / 31.0f);
    if (PressMode == kPM_Tail)
        desPress = MaxOf(-desPress, 0.0f);
    else
        desPress = MaxOf(desPress, 0.0f);
    if (BalanceSec <= 1.0f)
    {
        desPress = MinOf(desPress, BalanceSec * 0.5f + 0.5f);
    }
    else
    {
        float absStickY = AbsF(in.BoardPivot * (1.0f / 31.0f));
        float stickMag = (desPress <= absStickY) ? absStickY : desPress;
        desPress = 0.0f;
        if (stickMag > 0.5f)
            desPress = 1.0f;
    }
    float desRate;
    if ((desPress <= 0.5f && mSlewed[11].cur > 0.5f) || (desPress >= 0.5f && mSlewed[11].cur < 0.5f))
    {
        desRate = 1.0f;
    }
    else
    {
        float easyRate = Curve_130DD0(kBPEasyBalanceRate, mSlewed[11].cur);
        float hardRate = Curve_130DD0(kBPHardBalanceRate, mSlewed[11].cur);
        float mix = MinOf(BalanceSec * 0.20000896f, 1.0f);
        desRate = easyRate * (1.0f - mix) + hardRate * mix;
        if (mSlewed[11].cur > 0.8f)
            cAudioInterface_bxAudio()->SpeakOffBalance(this);
    }
    cRider* rider3 = this;
    rider3->mSlewed[11].target = desPress;
    rider3->mSlewed[11].rate = desRate * k;
    if (OffBalanceSec > 1.0f)
    {
        tCollideInfo info;
        cRider* rider4 = this;
        float speed = Vec4Length(*(&rider4->mVelocity));
        info.Pos = rider4->mPosition;
        info.Reflect = Scale_130DD0(t4vect_ZAxis, -1.0f);
        info.Vel = speed;
        if (speed > 0.001f)
            info.Direct = Div_130DD0(mVelocity, speed);
        else
            info.Direct = t4vect_ZAxis;
        cRider* rider5 = this;
        if (rider5->PressMode == kPM_Tail)
            rider5->flagEventWipeout(kAID_WH_TailBwd2FwdFaceUp, 0, rider5->mSurfaceType, &info);
        else
            rider5->flagEventWipeout(kAID_WH_NoseFwd2FwdFaceDown, 0, rider5->mSurfaceType, &info);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_checkForExit);
#ifdef SKIP_ASM
/**
 * Decides when a balanced board press ends: after 0.5 s without input, or when the stick is pushed the other
 * way.
 *
 * PressTimer counts the time with BoardPress at 0 and |BoardPivot| < 0.5. Past 0.5 s, or with BoardPress
 * beyond 0.8 against the press (above 0.8 for tail, below -0.8 for nose), the board-depth target (rider +
 * 0x27C) becomes 0 at 2 * mTimeScale / 60.
 *
 * @param cmd  the command (On Tour tBoardPressCmd)
 * @return true when the board depth (rider + 0x274) is 0, or under 0.5 on a tick that asks to exit; else false
 */
bool cBoardPressControl::checkForExit(const tBoardPressCmd& cmd)
{
    float x = cmd.BoardPress * (1.0f / 31.0f);
    float y = cmd.BoardPivot * (1.0f / 31.0f);
    if (x == 0.0f && AbsF(y) < 0.5f)
    {
        PressTimer += mTimeScale * (1.0f / 60.0f);
    }
    else
    {
        PressTimer = 0.0f;
    }
    cRider* rider = this;
    if (PressTimer > 0.5f ||
        (rider->PressMode == kPM_Tail && x > 0.8f) ||
        (rider->PressMode == kPM_Nose && x < -0.8f))
    {
        rider->mSlewed[11].target = 0.0f;
        rider->mSlewed[11].rate = rider->mTimeScale * 2.0f * (1.0f / 60.0f);
        if (mSlewed[11].cur < 0.5f) return true;
    }
    if (mSlewed[11].cur == 0.0f) return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_forceExit);
#ifdef SKIP_ASM
/**
 * Ends a board press early: settles the pivot and scores the press.
 *
 * Runs cBoardPressControl_autoCompletePivot() and cBoardPressControl_blendOutOfPivot(), then scores the end
 * of a nose or tail press (cRiderMetrix_evPressEnd through cRider_flagEventBoostPowerUp). Called by the jump request
 * cRider_checkForPrewind and the soft-collision handler cRider_doBump.
 */
void cBoardPressControl::forceExit()
{
    autoCompletePivot();
    blendOutOfPivot();
    cRider* rider = this;
    int pressType = rider->PressMode;
    if (pressType >= 1 && pressType <= 2)
    {
        flagEventBoostPowerUp(1, rider->mMetrix->evPressEnd());
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_autoCompletePivot);
#ifdef SKIP_ASM
/**
 * Springs the board pivot toward its nearest rest position (-1, 0 or 1).
 *
 * Sets the pivot target (rider + 0x288) to -1 below -0.5, 1 above 0.5, else 0, with rate (rider + 0x284)
 * mTimeScale * 0.025.
 */
void cBoardPressControl::autoCompletePivot()
{
    cRider* rider = this;
    if (rider->mSlewed[12].cur < -0.5f)
    {
        rider->mSlewed[12].target = -1.0f;
        rider->mSlewed[12].rate = rider->mTimeScale * 0.025000002f;
    }
    else if (rider->mSlewed[12].cur > 0.5f)
    {
        rider->mSlewed[12].target = 1.0f;
        rider->mSlewed[12].rate = rider->mTimeScale * 0.025000002f;
    }
    else
    {
        rider->mSlewed[12].target = 0.0f;
        rider->mSlewed[12].rate = rider->mTimeScale * 0.025000002f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_blendOutOfPivot);
#ifdef SKIP_ASM
/**
 * Ends a board-press pivot: completes it into the other press or turns back to the press it started from.
 *
 * For pivot anims 0x25/0x26 a pivot (mSlewed[12]) of at most 0.5 scores a half turn (cRiderMetrix_evPressPivot), plays
 * press anim 0x1C and sets PressMode 1; otherwise it calls changeFakieBoardPress() (probably undoing the
 * stance swap checkForPivot made) and plays 0x24. Pivots 0x1D/0x1E mirror this but complete at 0.5 or more.
 */
void cBoardPressControl::blendOutOfPivot()
{
    int curAnimId = mRiderAnim->getCurrentAnimID(2);
    if (curAnimId >= 37 && curAnimId <= 38)
    {
        cRider* rider = this;
        if (AbsF(rider->mSlewed[12].cur) <= 0.5f)
        {
            flagEventBoostPowerUp(1, rider->mMetrix->evPressPivot(rider->PressMode));
            mRiderAnim->play(0x1C, false, -1.0f);
            PressMode = 1;
        }
        else
        {
            changeFakieBoardPress();
            mRiderAnim->play(36, false, -1.0f);
        }
    }
    else if (curAnimId >= 29 && curAnimId <= 0x1E)
    {
        cRider* rider = this;
        if (AbsF(rider->mSlewed[12].cur) >= 0.5f)
        {
            flagEventBoostPowerUp(1, rider->mMetrix->evPressPivot(rider->PressMode));
            mRiderAnim->play(36, false, -1.0f);
            PressMode = 2;
        }
        else
        {
            changeFakieBoardPress();
            mRiderAnim->play(0x1C, false, -1.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the board press state to a replay frame.
 *
 * Writes the 0x14 bytes at offset 0 (State .. IsOllieHeld) through the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr*)
 */
void cBoardPressControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cBoardPressControlState*>(this), 20);
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", cBoardPressControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the board press state from a replay frame.
 *
 * Reads the 0x14 bytes at offset 0 (State .. IsOllieHeld) through the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr*)
 */
void cBoardPressControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cBoardPressControlState*>(this), 20);
}
#endif
