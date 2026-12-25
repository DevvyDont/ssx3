#include "common.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "animation/animsequencer.h"
#include "bx/bxutil.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "units.h"

const float kRailBalanceFollowRate = 4.0f * kUpdateTime; // On Tour: nRailslideControl::kAnimSliderFollowRate

//100%
INCLUDE_ASM("ai/control/railslidecontrol", gainFocus__17cRailslideControl13eControlState);
#ifdef SKIP_ASM
void cRailslideControl::gainFocus(eControlState prev)
{
    RSpinAngle = 0.0f;
    JumpHeldSec = 0.0f;
    PrevGrindHeld = kNoGrind;
    AnimLean.RateSlide(0.0f, kRailBalanceFollowRate);
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", update__17cRailslideControlRC13tRailslideCmd);
#ifdef SKIP_ASM
/** Balances on a rail: the ways off it first, then the spins and presses on it. */
void cRailslideControl::update(const tRailslideCmd& cmd)
{
    const int kEventContinueSpin = 0;

    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (checkAirMotion(cmd))
        return;
    if (checkForPrewind(cmd.JumpHeld, cmd.JumpPressed))
        return;
    if (checkForUberGrind(cmd.UberGrindID))
        return;
    setupBoostWarp(cmd.BoostHeld, cmd.BoostPressed);
    setupRailBalance(cmd.getRailBalance());
    setupCrouchBrake(0.0f, 0.0f);
    checkForReaction();
    checkForProximityAction();

    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_RailSpin) {
        if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventContinueSpin))
            return;
        if (checkForBoardPress(cmd.getBoardPress()))
            return;
        if (cmd.getRailSpin() != 0.0f)
            chooseRailSpin(cmd.getRailSpin() < 0.0f);
        return;
    }

    if (checkForBoardPress(cmd.getBoardPress()))
        return;
    float desRailSpin = cmd.getRailSpin();
    if (cmd.getBoardPress() != 0.0f && desRailSpin == 0.0f)
        desRailSpin = cmd.getBoardPress();
    if (desRailSpin != 0.0f) {
        AnimRailBalance.RateSlide(0.0f, kRailBalanceFollowRate);
        chooseRailSpin(desRailSpin < 0.0f);
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_Land) {
        AnimRailBalance.RateSlide(0.0f, kRailBalanceFollowRate);
        return;
    }

    float offCenter = mRiderHandler->RailOffCenter * 1.2f;
    AnimRailBalance.RateSlide(bracket(-1.0f, offCenter, 1.0f), kRailBalanceFollowRate);
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID;
    if (RailslideMode == kRSM_BS)
        desID = kAID_RSBSBalance;
    else if (RailslideMode == kRSM_FS)
        desID = kAID_RSFSBalance;
    else
        desID = kAID_RSBalance;
    if (curID != desID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", loseFocus__17cRailslideControl13eControlState);
#ifdef SKIP_ASM
void cRailslideControl::loseFocus(eControlState next)
{
    AnimRailBalance.RateSlide(0.0f, kRailBalanceFollowRate);
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", chooseRailSpin__17cRailslideControlb);
#ifdef SKIP_ASM
static inline void setRailFakie(cRailslideControl* self, bool isFakie)
{
    self->IsRidingFakie = isFakie;
    self->mRiderAnim->IsFlipped = isFakie;
    self->AnimRailBalance.cur = -self->AnimRailBalance.cur;
    self->AnimRailBalance.target = -self->AnimRailBalance.target;
}

/** Turns the rider a quarter turn on the rail. */
void cRailslideControl::chooseRailSpin(bool isCCW)
{
    if (isCCW) {
        RSpinAngle -= deg2rad(90.0f);
        switch (RailslideMode) {
        case kRSM_Riding:
            mRiderAnim->setHeadingOffset(-1.5707964f);
            mRiderAnim->play(kAID_RSReg2FS, false, -1.0f);
            RailslideMode = kRSM_FS;
            break;
        case kRSM_Fakie:
            setRailFakie(this, false);
            mRiderAnim->setHeadingOffset(1.5707964f);
            mRiderAnim->play(kAID_RSFakie2BS, false, -1.0f);
            RailslideMode = kRSM_BS;
            break;
        case kRSM_FS:
            setRailFakie(this, true);
            mRiderAnim->setHeadingOffset(3.1415927f);
            mRiderAnim->play(kAID_RSFS2Reg, false, -1.0f);
            RailslideMode = kRSM_Fakie;
            break;
        case kRSM_BS:
            mRiderAnim->setHeadingOffset(0.0f);
            mRiderAnim->play(kAID_RSBS2Reg, false, -1.0f);
            RailslideMode = kRSM_Riding;
            break;
        }
    } else {
        RSpinAngle += deg2rad(90.0f);
        switch (RailslideMode) {
        case kRSM_Riding:
            mRiderAnim->setHeadingOffset(1.5707964f);
            mRiderAnim->play(kAID_RSReg2BS, false, -1.0f);
            RailslideMode = kRSM_BS;
            break;
        case kRSM_Fakie:
            setRailFakie(this, false);
            mRiderAnim->setHeadingOffset(-1.5707964f);
            mRiderAnim->play(kAID_RSFakie2FS, false, -1.0f);
            RailslideMode = kRSM_FS;
            break;
        case kRSM_FS:
            mRiderAnim->setHeadingOffset(0.0f);
            mRiderAnim->play(kAID_RSFS2Reg, false, -1.0f);
            RailslideMode = kRSM_Riding;
            break;
        case kRSM_BS:
            setRailFakie(this, true);
            mRiderAnim->setHeadingOffset(3.1415927f);
            mRiderAnim->play(kAID_RSBS2Reg, false, -1.0f);
            RailslideMode = kRSM_Fakie;
            break;
        }
    }
    flagEventBoostPowerUp(1, mMetrix->evRailSpin(RSpinAngle, RailslideMode));
    verifyRailslideModeDEBUG();
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", checkForUberGrind__17cRailslideControli);
#ifdef SKIP_ASM
/** @param grindHeld  the grind of the button that is held, or kNoGrind */
bool cRailslideControl::checkForUberGrind(int grindHeld)
{
    if (grindHeld != kNoGrind) {
        if (mUberTimer > 0.0f && ((mUberFlags >> 1) & 1)) {
            mRiderHandler->CurrentGrind = grindHeld;
            setControlState(CS_UberGrind);
            return true;
        }
        if (grindHeld != PrevGrindHeld)
            cAudioInterface::bxAudio()->UberRailDeny(this);
    }
    PrevGrindHeld = grindHeld;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", playGainFocusAnim__17cRailslideControlb);
#ifdef SKIP_ASM
void cRailslideControl::playGainFocusAnim(bool isLanding)
{
    if (RailslideMode == kRSM_BS) {
        if (isLanding)
            mRiderAnim->play(kAID_RSBSLandNormal, false, -1.0f);
        else
            mRiderAnim->play(kAID_RSBSBalance, false, -1.0f);
    } else if (RailslideMode == kRSM_FS) {
        if (isLanding)
            mRiderAnim->play(kAID_RSFSLandNormal, false, -1.0f);
        else
            mRiderAnim->play(kAID_RSFSBalance, false, -1.0f);
    } else {
        if (isLanding)
            mRiderAnim->play(kAID_RSLandNormal, false, -1.0f);
        else
            mRiderAnim->play(kAID_RSBalance, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", checkAirMotion__17cRailslideControlRC13tRailslideCmd);
#ifdef SKIP_ASM
/** Off the rail and into the air, with a spin if the stick asks for one. */
bool cRailslideControl::checkAirMotion(const tRailslideCmd& cmd)
{
    const int kEventContinueSpin = 0;

    if (getMotionState() != MS_Air)
        return false;
    if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_RailSpin) {
        if (!mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventContinueSpin))
            return false;
    }
    undoRailslideModeOrientation();
    if (cmd.getRailSpin() != 0.0f)
        setControlState(CS_Spin);
    else
        setControlState(CS_NaturalAir);
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", writeToReplayFrame__17cRailslideControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRailslideControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cRailslideControlState*>(this), sizeof(cRailslideControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", readFromReplayFrame__17cRailslideControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cRailslideControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cRailslideControlState*>(this), sizeof(cRailslideControlState));
}
#endif
