#include "common.h"
#include "ai/control/animslider.h"
#include "ai/control/finishlinecontrol.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "eefpu.h"
#include "minmax.h"
#include "replay/frameptr.h"

const float kFinishGroundNormMinZ = 0.8f;      // steeper than this the rider goes on sliding

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", gainFocus__18cFinishLineControl13eControlState);
#ifdef SKIP_ASM
/** The trick in progress is lost, as with a reset. A rider who is slow enough skips the braking. */
void cFinishLineControl::gainFocus(eControlState prev)
{
    mMetrix->evReset(true);
    if (Vec4Length(mVelocity) > nFinishLineControl_kFinishStopThreshCPS || mSpinRate != 0.0f ||
        mGroundNormal.z < kFinishGroundNormMinZ)
        FinishState = kFINISH_Brake;
    else
        FinishState = kFINISH_IntoStance;
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", update__18cFinishLineControlRC14tFinishLineCmd);
#ifdef SKIP_ASM
/** Brakes, comes to a stand, cheers or sulks, and stays. */
void cFinishLineControl::update(const tFinishLineCmd& cmd)
{
    int curID = mRiderAnim->getCurrentAnimID(kSEQR_Body);
    int desID = curID;
    AnimLean.RateSlide(Lean.cur, kAnimSliderFollowRate);

    switch (FinishState) {
    case kFINISH_Brake:
        if (curID == kAID_ChangeFakie || (mSpinRate == 0.0f && isChangeFakieGround())) {
            desID = kAID_ChangeFakie;
            setupCrouchBrake(0.0f, 0.0f);
        } else if (getMotionState() == MS_Ground) {
            float desLean = -0.1f;
            if (Lean.cur > 0.0f)
                desLean = 0.1f;
            desID = kAID_CruiseBrake;
            setupLean(desLean);
            setupBoostWarp(false, false);
            mSpinRate = 0.0f;
            if (mGroundNormal.z < kFinishGroundNormMinZ) {
                setupCrouchBrake(0.0f, 0.0f);
            } else {
                mVelocity *= 0.97f;
                if (AbsF(Brake.cur) == 1.0f || Vec4Length(mVelocity) < nFinishLineControl_kFinishStopThreshCPS)
                    FinishState = kFINISH_IntoStance;
                else
                    setupCrouchBrake(0.0f, 1.0f);
            }
        }
        break;
    case kFINISH_IntoStance:
        setupCrouchBrake(0.0f, 0.0f);
        setupLean(0.0f);
        mVelocity *= 0.93f;
        if (AbsF(Brake.cur) < 0.2f && Lean.cur == 0.0f) {
            FinishState = kFINISH_Reaction;
            desID = kAID_FinishCruiseToStand;
            if (ShouldCelebrateAtFinish == true)
                flagEventReaction(kREACT_Pos, 0.0f);
            else
                flagEventReaction(kREACT_Neg, 0.0f);
        }
        break;
    case kFINISH_Reaction:
        mVelocity = t4vect_Zero;
        mRiderAnim->FrameRateFactor = 0.75f;
        checkForReaction();
        mRiderAnim->FrameRateFactor = 1.0f;
        if (mRiderAnim->getCurrentAnimCategory(kSEQR_Graft) == kANCAT_None) {
            mFinishTime = MaxOf(mFinishTime, 10.0f);
            FinishState = kFINISH_Done;
        }
        break;
    case kFINISH_Done:
        mVelocity = t4vect_Zero;
        break;
    }
    if (desID != curID)
        mRiderAnim->play(desID, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", writeToReplayFrame__18cFinishLineControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cFinishLineControl::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)static_cast<cFinishLineControlState*>(this), sizeof(cFinishLineControlState));
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", readFromReplayFrame__18cFinishLineControlP15cReplayFramePtr);
#ifdef SKIP_ASM
void cFinishLineControl::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)static_cast<cFinishLineControlState*>(this), sizeof(cFinishLineControlState));
}
#endif
