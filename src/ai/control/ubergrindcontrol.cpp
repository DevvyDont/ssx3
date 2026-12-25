#include "common.h"
#include "ai/control/animslider.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "ai/ubergrindanim.h"
#include "eefpu.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"

const float kUberGrindBalanceRate = 3.5f * kUpdateTime; // On Tour: nUberGrindControl::kAnimSliderFollowRate

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", gainFocus__17cUberGrindControl13eControlState);
#ifdef SKIP_ASM
/** From any way of sliding into the grind, which is a front side one. */
void cUberGrindControl::gainFocus(eControlState prev)
{
    const tBEUberGrindAnim* grind = &kUberGrindAnim[CurrentGrind];
    if (RailslideMode == kRSM_BS) {
        mRiderAnim->setHeadingOffset(-1.5707964f);
        mRiderAnim->play(grind->BSIntoAnim, false, -1.0f);
    } else if (RailslideMode == kRSM_FS) {
        mRiderAnim->play(grind->FSIntoAnim, false, -1.0f);
    } else if (RailslideMode == kRSM_Fakie) {
        IsRidingFakie = false;
        mRiderAnim->IsFlipped = false;
        mRiderAnim->setHeadingOffset(-1.5707964f);
        mRiderAnim->play(grind->FakieIntoAnim, false, -1.0f);
    } else {
        mRiderAnim->setHeadingOffset(-1.5707964f);
        mRiderAnim->play(grind->RegIntoAnim, false, -1.0f);
    }
    flagEventBoostPowerUp(1, mMetrix->evUberGrindStart(grind->GrindName, RailslideMode));
    RailslideMode = kRSM_FS;
    GrindState = kGS_Locked;
    verifyRailslideModeDEBUG();
    mRiderAnim->blendOutAll(kSEQR_Graft, kBlendOutGraft);
    mRiderAnim->blendOutAll(kSEQR_GraftCycle, kBlendOutGraft);
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", update__17cUberGrindControlRC13tUberGrindCmd);
#ifdef SKIP_ASM
/** Into the grind, the hold for as long as its button stays down, and out of it: only then it counts. */
void cUberGrindControl::update(const tUberGrindCmd& cmd)
{
    const int kEventBailOut = 0;

    if (checkForReset(cmd.Reset, eAR_None))
        return;
    const tBEUberGrindAnim* grind = &kUberGrindAnim[CurrentGrind];
    if (checkRailBoardCollisions()) {
        if (GrindState == kGS_Hold)
            mRiderAnim->play(grind->LandAnim, false, -1.0f);
        return;
    }

    setupBoostWarp(cmd.BoostHeld, cmd.BoostPressed);
    setupRailBalance(cmd.getRailBalance());
    setupCrouchBrake(0.0f, 0.0f);
    if (GrindState == kGS_Locked) {
        AnimRailBalance.RateSlide(0.0f, kUberGrindBalanceRate);
        if (mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body)) {
            mRiderAnim->play(grind->CycleAnim, false, -1.0f);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 1.0f;
            GrindState = kGS_Hold;
        }
    }
    if (GrindState == kGS_Hold) {
        if (cmd.UberGrindID != CurrentGrind || getMotionState() == MS_Ground) {
            mRiderAnim->play(grind->OutOfAnim, false, -1.0f);
            mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->TimeScale = 1.0f;
            GrindState = kGS_Over;
        } else if (mRiderAnim->getCurrentAnimID(kSEQR_Body) != grind->LandAnim ||
                   mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body)) {
            if (getMotionState() != MS_Railslide)
                AnimRailBalance.RateSlide(0.0f, kUberGrindBalanceRate);
            else
                AnimRailBalance.RateSlide(mRiderHandler->RailOffCenter, kUberGrindBalanceRate);
            int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
            int desID;
            if (AbsF(AnimRailBalance.cur) < 0.1f)
                desID = grind->CycleAnim;
            else
                desID = grind->BalanceAnim;
            if (desID != curID)
                mRiderAnim->play(desID, false, -1.0f);
        }
    }
    if (GrindState == kGS_Over) {
        AnimRailBalance.RateSlide(0.0f, kUberGrindBalanceRate);
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Body) == kANCAT_UberGrind &&
            !mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body) &&
            !mRiderAnim->getCurrentAnimSequence(kSEQR_Body)->isEventSet(kEventBailOut))
            return;
        if (getMotionState() == MS_Railslide) {
            mRiderHandler->playGainFocusAnim(false);
            setControlState(CS_Railslide);
        } else {
            undoRailslideModeOrientation();
            if (getMotionState() == MS_Air)
                setControlState(CS_Spin);
            else
                setControlState(CS_Cruise);
        }
        flagEventBoostPowerUp(1, mMetrix->evUberGrindEnd(RailslideMode));
        if (mUberLevel < eUS_SuperUberMax) {
            mUberLevel++;
            if (mUberLevel == eUS_SuperUberMax)
                mUberTimer = 60.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", writeToReplayFrame__17cUberGrindControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cUberGrindControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cUberGrindControlState*>(this), sizeof(cUberGrindControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", readFromReplayFrame__17cUberGrindControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cUberGrindControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cUberGrindControlState*>(this), sizeof(cUberGrindControlState));
}
#endif
