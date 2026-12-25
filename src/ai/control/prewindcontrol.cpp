#include "common.h"
#include "ai/control/animslider.h"
#include "ai/control/prewindcontrol.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "main/updaterate.h"
#include "sound/ssxaudio.h"
#include "units.h"

const float kPrewindRate = 5.000027f;
const float kPrewindRateRail = 5.00009f;

//100%
INCLUDE_ASM("ai/control/prewindcontrol", gainFocus__15cPrewindControl13eControlState);
#ifdef SKIP_ASM
void cPrewindControl::gainFocus(eControlState prev)
{
    AnimLean.RateSlide(0.0f, kAnimSliderFollowRate);
    playFromTable(kAnimPrewindTable);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", loseFocus__15cPrewindControl13eControlState);
#ifdef SKIP_ASM
void cPrewindControl::loseFocus(eControlState next)
{
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", update__15cPrewindControlRC11tPrewindCmd);
#ifdef SKIP_ASM
/** Crouches with the jump held and winds up the way the stick points. Letting go jumps, into that spin or flip. */
void cPrewindControl::update(const tPrewindCmd& cmd)
{
    if (checkForFinishLine())
        return;
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;

    if (!cmd.JumpHeld) {
        snapAxisIncrement(PrewindFlip.cur, PrewindSpin.cur, deg2rad(45.0f), 0.2f);
        if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS)
            mRiderAnim->setHeadingOffset(0.0f);
        playFromTable(kAnimIntoAirTable);
        RailslideMode = kRSM_None;
        verifyRailslideModeDEBUG();
        if (getMotionState() != MS_Air) {
            applyJumpPop(Crouch.cur);
            setMotionState(MS_Air);
            Lift__9cSSXAudioP6cRider(gSSXAudio, this);
        }
        setupLean(0.0f);
        setupCrouchBrake(0.0f, 0.0f);
        setControlState(CS_Spin);
        return;
    }

    const float kSpinFlipDeadZone = 0.2f;
    setupBoostWarp(cmd.BoostHeld, false);
    setupCrouchBrake(1.0f, 0.0f);
    float desTurn = bracket(-0.5f, cmd.getPrewindTurn(), 0.5f);
    float desBal = bracket(-0.5f, cmd.getRailBalance(), 0.5f);
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Land) {
        if (RailslideMode == kRSM_None)
            setupLean(desTurn);
        else
            setupRailBalance(desBal);
        PrewindSpin.RateSlide(0.0f, kPrewindRate * kUpdateTime);
        PrewindFlip.RateSlide(0.0f, kPrewindRate * kUpdateTime);
        return;
    }
    if (mRiderAnim->getCurrentAnimID(kSEQR_Body) == kAID_ChangeFakie) {
        setupLean(0.0f);
        PrewindSpin.RateSlide(0.0f, kPrewindRate * kUpdateTime);
        PrewindFlip.RateSlide(0.0f, kPrewindRate * kUpdateTime);
        return;
    }
    if (RailslideMode == kRSM_None && mSpinRate == 0.0f && isChangeFakieGround()) {
        mRiderAnim->play(kAID_ChangeFakie, false, -1.0f);
        return;
    }

    float rate = RailslideMode == kRSM_None ? kPrewindRate : kPrewindRateRail;
    float desSpin = cmd.getPrewindSpin();
    float desFlip = cmd.getPrewindFlip();
    if (desSpin < -kSpinFlipDeadZone)
        desSpin = -1.0f;
    else if (desSpin > kSpinFlipDeadZone)
        desSpin = 1.0f;
    else
        desSpin = 0.0f;
    if (desFlip < -kSpinFlipDeadZone)
        desFlip = -1.0f;
    else if (desFlip > kSpinFlipDeadZone)
        desFlip = 1.0f;
    else
        desFlip = 0.0f;
    PrewindSpin.RateSlide(desSpin, rate * AbsF(desSpin - PrewindSpin.cur) * kUpdateTime);
    PrewindFlip.RateSlide(desFlip, rate * AbsF(desFlip - PrewindFlip.cur) * kUpdateTime);
    if (RailslideMode == kRSM_None)
        setupLean(desTurn);
    else
        setupRailBalance(desBal);
    playFromTable(kAnimPrewindTable);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", playFromTable__15cPrewindControlPA4_i);
#ifdef SKIP_ASM
/** @param animTable  [0 for none, 1 to 8 for the direction of the wind-up][eRailslideMode] */
void cPrewindControl::playFromTable(int (*animTable)[5])
{
    float spin = PrewindSpin.cur;
    float flip = PrewindFlip.cur;
    float mag = AbsF(flip) < AbsF(spin) ? AbsF(spin) : AbsF(flip);
    float ang;
    if (IsRidingFakie)
        ang = ATan2F(-flip, -spin);
    else
        ang = ATan2F(-flip, spin);

    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID;
    if (mag == 0.0f)
        desID = animTable[0][RailslideMode];
    else if (AbsF(ang) > deg2rad(157.5f))
        desID = animTable[1][RailslideMode];
    else if (ang > deg2rad(112.5f))
        desID = animTable[2][RailslideMode];
    else if (ang > deg2rad(67.5f))
        desID = animTable[3][RailslideMode];
    else if (ang > deg2rad(22.5f))
        desID = animTable[4][RailslideMode];
    else if (ang < deg2rad(-112.5f))
        desID = animTable[5][RailslideMode];
    else if (ang < deg2rad(-67.5f))
        desID = animTable[6][RailslideMode];
    else if (ang < deg2rad(-22.5f))
        desID = animTable[7][RailslideMode];
    else
        desID = animTable[8][RailslideMode];
    if (desID != curID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_getFlipSpinInputAng);
#ifdef SKIP_ASM
/** @param isNull  set when the stick is centred: there is no angle then */
float cPrewindControl::getFlipSpinInputAng(bool& isNull) const
{
    float flipDir = PrewindFlip.cur;
    float spinDir = PrewindSpin.cur;
    if (AbsF(flipDir) < 0.1f)
        flipDir = 0.0f;
    if (AbsF(spinDir) < 0.1f)
        spinDir = 0.0f;
    isNull = flipDir == 0.0f && spinDir == 0.0f;
    if (isNull)
        return 0.0f;
    return ATan2F(flipDir, spinDir);
}
#endif
