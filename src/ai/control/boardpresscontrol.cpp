#include "common.h"
#include "ai/control/animslider.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "bx/bxutil.h"
#include "bx/cfmgraph.h"
#include "bx/math3d.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"

// Riding on the board's nose or tail. The sliders: BoardPressInto is how far the rider is into the pose, BoardPressBal
// how far he leans over (at 1 he falls), BoardPressPivot which end he is on: 0 the nose, 1 or -1 the tail, and a pivot
// goes from one to the other.
const float kOlliePopStrength = 1.0f;
const float kBPTimeToEasy = 1.0f;               // seconds without much danger
const float kBPTimeToHard = 4.999776f;          // and until it is as hard as it gets
const float kBPWipeoutOffBalanceSec = 1.0f;
const float kBPBalanceRecoverRate = 1.0f;
const float kBPPivotEndThresh = 0.15f;
const float kBPPivotForceEndThresh = 0.2f;
const float kBPAutoPivotRate = 1.5f;
const float kBPManualPivotRate = 2.0f;
const float kBPIntoAnimRate = 2.0f;
const float kBPOutOfAnimRate = 2.0f;

// How fast the rider falls over, by how far he leans already.
extern const t2Vector* kBPEasyBalanceRate;
extern const t2Vector* kBPHardBalanceRate;

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", gainFocus__18cBoardPressControl13eControlState);
#ifdef SKIP_ASM
void cBoardPressControl::gainFocus(eControlState prev)
{
    State = kBP_Into;
    JumpHeldSec = 0.0f;
    BalanceSec = 0.0f;
    OffBalanceSec = 0.0f;
    PressTimer = 0.0f;
    IsOllieHeld = false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", update__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
void cBoardPressControl::update(const tBoardPressCmd& cmd)
{
    if (checkForFinishLine())
        return;
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;
    if (checkAirMotion())
        return;
    if (checkForPrewind(cmd.JumpHeld, cmd.JumpPressed))
        return;
    setupBoostWarp(cmd.BoostHeld, cmd.BoostPressed);
    setupCrouchBrake(0.0f, 0.0f);
    if (RailslideMode != kRSM_None) {
        setupRailBalance(bracket(-0.5f, cmd.getRailBalance(), 0.5f));
    } else {
        // no turning in the middle of a pivot
        float abp = AbsF(BoardPressPivot.cur);
        float maxTurn = abp > 0.5f ? abp - 0.5f : 0.5f - abp;
        setupLean(bracket(-maxTurn, cmd.getCruiseTurn(), maxTurn));
    }
    checkForReaction();
    checkForProximityAction();
    switch (State) {
    case kBP_Into:
        handleIntoState(cmd);
        break;
    case kBP_Balance:
        handleBalanceState(cmd);
        break;
    case kBP_IntoAir:
        handleIntoAirState(cmd);
        break;
    case kBP_Exit:
        handleExitState(cmd);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", loseFocus__18cBoardPressControl13eControlState);
#ifdef SKIP_ASM
void cBoardPressControl::loseFocus(eControlState next)
{
    PressMode = kPM_None;
    BoardPressBal.RateSlide(0.0f, kUpdateTime);
    BoardPressInto.RateSlide(0.0f, 2.0f * kUpdateTime);
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", changeFakieBoardPress__18cBoardPressControl);
#ifdef SKIP_ASM
/** The rider stays as he is and the board turns under him, so the stance changes. */
void cBoardPressControl::changeFakieBoardPress()
{
    IsRidingFakie ^= 1;
    mRiderAnim->setHeadingOffset(IsRidingFakie ? 3.1415927f : 0.0f);
    mRiderAnim->IsFlipped = IsRidingFakie;
    if (RailslideMode == kRSM_Riding)
        RailslideMode = kRSM_Fakie;
    else if (RailslideMode == kRSM_Fakie)
        RailslideMode = kRSM_Riding;
    BoardPressPivot.cur = -BoardPressPivot.cur;
    BoardPressPivot.target = -BoardPressPivot.target;
    verifyRailslideModeDEBUG();
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkAirMotion__18cBoardPressControl);
#ifdef SKIP_ASM
/**
 * Off the ground: goes on to the spin control, but a pivot is finished first.
 * @return false on the ground
 */
bool cBoardPressControl::checkAirMotion()
{
    if (getMotionState() != MS_Air)
        return false;
    if (RailslideMode != kRSM_None) {
        RailslideMode = kRSM_None;
        verifyRailslideModeDEBUG();
    }

    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    if (State == kBP_IntoAir) {
        bool donePivot = false;
        if (curID == kAID_TailPivotL || curID == kAID_TailPivotR) {
            BoardPressPivot.RateSlide(0.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
            donePivot = AbsF(BoardPressPivot.cur) <= kBPPivotEndThresh;
        } else if (curID == kAID_NosePivotL || curID == kAID_NosePivotR) {
            if (BoardPressPivot.cur < 0.0f)
                BoardPressPivot.RateSlide(-1.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
            else
                BoardPressPivot.RateSlide(1.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
            donePivot = AbsF(BoardPressPivot.cur) >= 1.0f - kBPPivotEndThresh;
        }
        if (!donePivot)
            return true;
        flagEventBoostPowerUp(1, mMetrix->evPressPivot(PressMode));
        flagEventBoostPowerUp(1, mMetrix->evPressEnd());
        mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        setControlState(CS_Spin);
        return true;
    }

    if (curID == kAID_TailPivotL || curID == kAID_TailPivotR || curID == kAID_NosePivotL || curID == kAID_NosePivotR) {
        State = kBP_IntoAir;
    } else {
        if (PressMode == kPM_Nose)
            mRiderAnim->play(kAID_NoseOllie, false, -1.0f);
        else
            mRiderAnim->play(kAID_TailOllie, false, -1.0f);
        setControlState(CS_Spin);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", handleIntoState__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/** Leans onto the end of the board; it counts once the rider is there. */
void cBoardPressControl::handleIntoState(const tBoardPressCmd& cmd)
{
    float desPress = cmd.getBoardPress();
    float desPivot = cmd.getBoardPivot();
    if (desPress == 0.0f && AbsF(desPivot) < 0.5f) {
        BoardPressInto.RateSlide(0.0f, mTimeScale * kBPOutOfAnimRate * kUpdateTime);
        State = kBP_Exit;
        if (PressMode == kPM_Tail)
            mRiderAnim->play(kAID_TailOutof, false, -1.0f);
        else
            mRiderAnim->play(kAID_NoseOutof, false, -1.0f);
        return;
    }
    BoardPressBal.RateSlide(0.5f, mTimeScale * kUpdateTime);
    BoardPressInto.RateSlide(1.0f, mTimeScale * kBPIntoAnimRate * kUpdateTime);
    if (BoardPressInto.cur == 1.0f) {
        flagEventBoostPowerUp(1, mMetrix->evPressStart(PressMode));
        State = kBP_Balance;
        if (PressMode == kPM_Tail) {
            mRiderAnim->play(kAID_TailBalance, false, -1.0f);
            BoardPressPivot.Set(1.0f);
        } else {
            mRiderAnim->play(kAID_NoseBalance, false, -1.0f);
            BoardPressPivot.Set(0.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", handleBalanceState__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
void cBoardPressControl::handleBalanceState(const tBoardPressCmd& cmd)
{
    if (checkForFakie())
        return;
    if (checkForOllie(cmd))
        return;
    if (checkForPivot(cmd))
        return;
    if (checkForWipeout(cmd))
        return;
    if (checkForExit(cmd)) {
        BoardPressInto.RateSlide(0.0f, mTimeScale * kBPOutOfAnimRate * kUpdateTime);
        if (PressMode == kPM_Tail)
            mRiderAnim->play(kAID_TailOutof, false, -1.0f);
        else
            mRiderAnim->play(kAID_NoseOutof, false, -1.0f);
        State = kBP_Exit;
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", handleIntoAirState__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/** Back on the ground before the pivot was over. */
void cBoardPressControl::handleIntoAirState(const tBoardPressCmd& cmd)
{
    State = kBP_Balance;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", handleExitState__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/** Stands up again. Pushing the same way before he is up starts over. */
void cBoardPressControl::handleExitState(const tBoardPressCmd& cmd)
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    if ((curID == kAID_TailOutof || curID == kAID_NoseOutof) && BoardPressInto.cur > 0.0f) {
        float desPress = cmd.getBoardPress();
        if ((desPress < -0.5f && curID == kAID_TailOutof) || (desPress > 0.5f && curID == kAID_NoseOutof)) {
            if (desPress < 0.0f) {
                mRiderAnim->play(kAID_TailInto, false, -1.0f);
                PressMode = kPM_Tail;
            } else {
                mRiderAnim->play(kAID_NoseInto, false, -1.0f);
                PressMode = kPM_Nose;
            }
            BoardPressInto.RateSlide(1.0f, mTimeScale * kBPIntoAnimRate * kUpdateTime);
            State = kBP_Into;
        }
        return;
    }
    if (PressMode == kPM_Nose || PressMode == kPM_Tail)
        flagEventBoostPowerUp(1, mMetrix->evPressEnd());
    if (getMotionState() == MS_Railslide) {
        mRiderHandler->playGainFocusAnim(false);
        setControlState(CS_Railslide);
    } else {
        undoRailslideModeOrientation();
        setControlState(CS_Cruise);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkForFakie__18cBoardPressControl);
#ifdef SKIP_ASM
/** Sliding backwards turns the rider round as in cruise, and the nose becomes the tail. */
bool cBoardPressControl::checkForFakie()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    if (curID == kAID_NoseChangeFakie || curID == kAID_TailChangeFakie)
        return true;
    if (curID == kAID_TailPivotL || curID == kAID_TailPivotR || curID == kAID_NosePivotL || curID == kAID_NosePivotR)
        return false;
    if (getMotionState() != MS_Ground)
        return false;
    if (mSpinRate != 0.0f)
        return false;
    if (isChangeFakieGround()) {
        if (PressMode == kPM_Nose) {
            mRiderAnim->play(kAID_NoseChangeFakie, false, -1.0f);
            PressMode = kPM_Tail;
        } else {
            mRiderAnim->play(kAID_TailChangeFakie, false, -1.0f);
            PressMode = kPM_Nose;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkForOllie__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/** Letting go of the ollie button jumps off the end of the board. */
bool cBoardPressControl::checkForOllie(const tBoardPressCmd& cmd)
{
    if (cmd.OllieHeld)
        IsOllieHeld = true;
    bool isOllie = IsOllieHeld && !cmd.OllieHeld;
    float abp = AbsF(BoardPressPivot.cur);
    if (!isOllie)
        return false;
    blendOutOfPivot();
    if (abp > 0.5f)
        mRiderAnim->play(kAID_TailOllie, false, -1.0f);
    else
        mRiderAnim->play(kAID_NoseOllie, false, -1.0f);
    if (RailslideMode != kRSM_None) {
        RailslideMode = kRSM_None;
        verifyRailslideModeDEBUG();
    }
    applyJumpPop(kOlliePopStrength);
    setMotionState(MS_Air);
    setControlState(CS_Spin);
    Lift__9cSSXAudioP6cRider(gSSXAudio, this);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkForPivot__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/**
 * Turns the board toward the stick's direction, round the end the rider stands on. With the stick let go the pivot goes
 * on to the nearer end by itself.
 * @return true while the board turns
 */
bool cBoardPressControl::checkForPivot(const tBoardPressCmd& cmd)
{
    float bpFB = cmd.getBoardPress();
    float bpLR = cmd.getBoardPivot();
    float pivMag = AbsF(bpLR) < AbsF(bpFB) ? AbsF(bpFB) : AbsF(bpLR);
    if (pivMag < 0.1f || Vec4Dot(mVelocity, mGroundForward) < 0.0f || IsOllieHeld) {
        autoCompletePivot();
        float abp = AbsF(BoardPressPivot.cur);
        if (abp <= kBPPivotForceEndThresh || abp >= 1.0f - kBPPivotForceEndThresh) {
            if (pivMag < 0.1f)
                PressTimer = 1.0f;
            blendOutOfPivot();
            return false;
        }
        return true;
    }

    if (IsRidingFakie)
        bpLR = -bpLR;
    float pivAng = ATan2F(bpLR, bpFB);
    float curAng = BoardPressPivot.cur * 3.1415927f;
    float delAng = minradian(pivAng - curAng);
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    bool isPivoting = curID == kAID_TailPivotL || curID == kAID_TailPivotR || curID == kAID_NosePivotL ||
                      curID == kAID_NosePivotR;
    if (!isPivoting && AbsF(delAng) >= kBPPivotEndThresh * 3.1415927f) {
        // start with a jerk
        if (AbsF(BoardPressPivot.cur) > 0.5f) {
            if (delAng > 0.0f)
                BoardPressPivot.Set(-(1.0f - kBPPivotEndThresh));
            else
                BoardPressPivot.Set(1.0f - kBPPivotEndThresh);
        } else {
            if (delAng < 0.0f)
                BoardPressPivot.Set(-kBPPivotEndThresh);
            else
                BoardPressPivot.Set(kBPPivotEndThresh);
        }
    } else {
        float angStep = delAng * kUpdateTime * (mTimeScale * kBPManualPivotRate);
        float newAng;
        if (curAng < 0.0f && angStep > 0.0f)
            newAng = minradian(curAng + angStep - 6.2831855f);
        else if (curAng > 0.0f && angStep < 0.0f)
            newAng = minradian(curAng + angStep + 6.2831855f);
        else
            newAng = minradian(curAng + angStep);
        BoardPressPivot.Set(newAng * (1.0f / 3.1415927f));
    }

    float abp = AbsF(BoardPressPivot.cur);
    if (abp >= kBPPivotEndThresh && abp <= 1.0f - kBPPivotEndThresh) {
        BoardPressBal.RateSlide(0.5f, mTimeScale * kUpdateTime * kBPBalanceRecoverRate);
        int desID;
        if (PressMode == kPM_Nose)
            desID = BoardPressPivot.cur > 0.0f ? kAID_NosePivotL : kAID_NosePivotR;
        else
            desID = BoardPressPivot.cur > 0.0f ? kAID_TailPivotL : kAID_TailPivotR;
        if (curID != desID) {
            if (!isPivoting)
                changeFakieBoardPress();
            mRiderAnim->play(desID, false, -1.0f);
        }
        return true;
    }
    blendOutOfPivot();
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkForWipeout__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/**
 * Keeps the balance: the stick is to be moved between pushing and letting go, sooner and sooner. A rider who leans all
 * the way over for a second falls.
 */
bool cBoardPressControl::checkForWipeout(const tBoardPressCmd& cmd)
{
    const float dt = mTimeScale * kUpdateTime;
    BalanceSec += dt;
    if (BoardPressBal.cur == 1.0f)
        OffBalanceSec += dt;
    else
        OffBalanceSec = 0.0f;

    float desPress = cmd.getBoardPress();
    if (PressMode == kPM_Tail)
        desPress = MaxOf(-desPress, 0.0f);
    else
        desPress = MaxOf(desPress, 0.0f);
    if (BalanceSec <= kBPTimeToEasy) {
        float limit = BalanceSec * 0.5f + 0.5f;
        desPress = MinOf(desPress, limit);
    } else {
        float desPivot = AbsF(cmd.getBoardPivot());
        float mag = desPress <= desPivot ? desPivot : desPress;
        desPress = mag > 0.5f ? 1.0f : 0.0f;
    }

    float desRate;
    if ((desPress <= 0.5f && BoardPressBal.cur > 0.5f) || (desPress >= 0.5f && BoardPressBal.cur < 0.5f)) {
        desRate = kBPBalanceRecoverRate;
    } else {
        float easyRate = cfmGraphEval(kBPEasyBalanceRate, BoardPressBal.cur);
        float hardRate = cfmGraphEval(kBPHardBalanceRate, BoardPressBal.cur);
        float weight = MinOf(BalanceSec * (1.0f / kBPTimeToHard), 1.0f);
        desRate = easyRate * (1.0f - weight) + hardRate * weight;
        if (BoardPressBal.cur > 0.8f)
            cAudioInterface::bxAudio()->SpeakOffBalance(this);
    }
    BoardPressBal.RateSlide(desPress, desRate * dt);

    if (OffBalanceSec > kBPWipeoutOffBalanceSec) {
        tCollideInfo tc;
        float speed = Vec4Length(mVelocity);
        tc.Pos = mPosition;
        tc.Reflect = t4vect_ZAxis * -1.0f;
        tc.Vel = speed;
        if (speed > 0.001f)
            tc.Direct = mVelocity / speed;
        else
            tc.Direct = t4vect_ZAxis;
        if (PressMode == kPM_Tail)
            flagEventWipeout(kAID_WH_TailBwd2FwdFaceUp, false, mSurfaceType, &tc);
        else
            flagEventWipeout(kAID_WH_NoseFwd2FwdFaceDown, false, mSurfaceType, &tc);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", checkForExit__18cBoardPressControlRC14tBoardPressCmd);
#ifdef SKIP_ASM
/** Half a second without the stick, or a push the other way, ends the press once the rider is near the middle. */
bool cBoardPressControl::checkForExit(const tBoardPressCmd& cmd)
{
    const float kBPBalanceForceExitRate = 2.0f;

    float desPress = cmd.getBoardPress();
    float desPivot = cmd.getBoardPivot();
    if (desPress == 0.0f && AbsF(desPivot) < 0.5f)
        PressTimer += mTimeScale * kUpdateTime;
    else
        PressTimer = 0.0f;
    if (PressTimer > 0.5f || (PressMode == kPM_Tail && desPress > 0.8f) ||
        (PressMode == kPM_Nose && desPress < -0.8f)) {
        BoardPressBal.RateSlide(0.0f, mTimeScale * kBPBalanceForceExitRate * kUpdateTime);
        if (BoardPressBal.cur < 0.5f)
            return true;
    }
    if (BoardPressBal.cur == 0.0f)
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", forceExit__18cBoardPressControl);
#ifdef SKIP_ASM
/** Something else takes over (a jump, a bump): the press counts for what it is. */
void cBoardPressControl::forceExit()
{
    autoCompletePivot();
    blendOutOfPivot();
    if (PressMode == kPM_Nose || PressMode == kPM_Tail)
        flagEventBoostPowerUp(1, mMetrix->evPressEnd());
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", autoCompletePivot__18cBoardPressControl);
#ifdef SKIP_ASM
void cBoardPressControl::autoCompletePivot()
{
    if (BoardPressPivot.cur < -0.5f)
        BoardPressPivot.RateSlide(-1.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
    else if (BoardPressPivot.cur > 0.5f)
        BoardPressPivot.RateSlide(1.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
    else
        BoardPressPivot.RateSlide(0.0f, mTimeScale * (kBPAutoPivotRate * kUpdateTime));
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", blendOutOfPivot__18cBoardPressControl);
#ifdef SKIP_ASM
/** Past the middle the pivot counts and the rider is on the other end; before it the board turns back. */
void cBoardPressControl::blendOutOfPivot()
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    if (curID == kAID_TailPivotL || curID == kAID_TailPivotR) {
        if (AbsF(BoardPressPivot.cur) <= 0.5f) {
            flagEventBoostPowerUp(1, mMetrix->evPressPivot(PressMode));
            mRiderAnim->play(kAID_NoseBalance, false, -1.0f);
            PressMode = kPM_Nose;
        } else {
            changeFakieBoardPress();
            mRiderAnim->play(kAID_TailBalance, false, -1.0f);
        }
    } else if (curID == kAID_NosePivotL || curID == kAID_NosePivotR) {
        if (AbsF(BoardPressPivot.cur) >= 0.5f) {
            flagEventBoostPowerUp(1, mMetrix->evPressPivot(PressMode));
            mRiderAnim->play(kAID_TailBalance, false, -1.0f);
            PressMode = kPM_Tail;
        } else {
            changeFakieBoardPress();
            mRiderAnim->play(kAID_NoseBalance, false, -1.0f);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", writeToReplayFrame__18cBoardPressControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cBoardPressControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cBoardPressControlState*>(this), sizeof(cBoardPressControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/boardpresscontrol", readFromReplayFrame__18cBoardPressControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cBoardPressControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cBoardPressControlState*>(this), sizeof(cBoardPressControlState));
}
#endif
