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
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "ai/control/wipeoutcontrol.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", cFinishLineControl_gainFocus);
#ifdef SKIP_ASM
/**
 * Enters the finish-line control: closes the rider's trick scoring and picks the first finish state.
 *
 * Ends the current trick and combo (cRiderMetrix_evReset(metrix, 1)). FinishState is 0 (Brake) when the rider moves
 * faster than nFinishLineControl_kFinishStopThreshCPS (277.78, set by a static initializer), is spinning (mSpinRate) or stands on a slope
 * (mGroundNormal.z < 0.8); otherwise 1 (IntoStance).
 */
void cFinishLineControl::gainFocus()
{
    mMetrix->evReset(true);
    cRider* rider = this;
    if (nFinishLineControl_kFinishStopThreshCPS < Vec4Length(*(&rider->mVelocity)))
    {
        FinishState = 0;
        return;
    }
    if (rider->mSpinRate != 0.0f)
    {
        FinishState = 0;
        return;
    }
    if (rider->mGroundNormal.z < 0.8f)
    {
        FinishState = 0;
        return;
    }
    FinishState = 1;
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", cFinishLineControl_update);
#ifdef SKIP_ASM
extern char t4vect_Zero_view[] __asm__("t4vect_Zero");


/**
 * Runs the finish-line control for one tick: brakes the rider, turns it into stance, plays its reaction.
 *
 * kFINISH_Brake: plays the change-fakie turn (kAID_ChangeFakie) when it runs or can start; else, on the ground,
 * kAID_CruiseBrake with a small lean and no boost or spin, and on flat ground velocity * 0.97 until the speed drops
 * under 277.78 or channel 3 (+0x214) reaches +-1 (then kFINISH_IntoStance). kFINISH_IntoStance: velocity * 0.93 until
 * lean and channel 3 settle, then kFINISH_Reaction with kAID_FinishCruiseToStand and a queued reaction (kind 1 when
 * ShouldCelebrateAtFinish, else 4). kFINISH_Reaction: holds the rider still and plays it (cRider_checkForReaction) at
 * anim speed 0.75; once cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 1) is kANCAT_None (probably the reaction is
 * over), mFinishTime = max(mFinishTime, 10) and kFINISH_Done.
 *
 * @param cmd  the command (On Tour const tFinishLineCmd&); not read here
 */
void cFinishLineControl::update(const tFinishLineCmd& cmd)
{
    int anim = mRiderAnim->getCurrentAnimID(2);
    int prev = anim;
    cRider* rider = this;
    rider->mSlewed[1].rate = 1.0f / 30.0f;
    rider->mSlewed[1].target = rider->mSlewed[0].cur;
    switch (FinishState)
    {
    case kFINISH_Brake:
        if (anim == kAID_ChangeFakie || (mSpinRate == 0.0f
                                         && cRider_isChangeFakieGround((char*)static_cast<cRider*>(this))))
        {
            anim = kAID_ChangeFakie;
            setupCrouchBrake(0.0f, 0.0f);
        }
        else
        {
            if (static_cast<cRider*>(this)->getMotionState() != MS_Ground)
                break;
            float floatZero = 0.0f;
            float turn = -0.1f;
            if (floatZero < mSlewed[0].cur)
                turn = 0.1f;
            anim = kAID_CruiseBrake;
            setupLean(turn);
            setupBoostWarp(false, false);
            mSpinRate = floatZero;
            if (mGroundNormal.z < 0.8f)
            {
                setupCrouchBrake(floatZero, floatZero);
            }
            else
            {
                Vec4ScaleInPlaceSplitNoClobber(*(&mVelocity), 0.97f);
                if (AbsF(mSlewed[3].cur) == 1.0f ||
                    Vec4Length(*(&mVelocity)) < nFinishLineControl_kFinishStopThreshCPS)
                {
                    FinishState = kFINISH_IntoStance;
                }
                else
                {
                    setupCrouchBrake(floatZero, 1.0f);
                }
            }
        }
        break;
    case kFINISH_IntoStance:
    {
        float floatZero = 0.0f;
        setupCrouchBrake(floatZero, floatZero);
        setupLean(floatZero);
        Vec4ScaleInPlaceSplitNoClobber(*(&mVelocity), 0.93f);
        if (AbsF(mSlewed[3].cur) < 0.2f &&
            mSlewed[0].cur == floatZero)
        {
            FinishState = kFINISH_Reaction;
            anim = kAID_FinishCruiseToStand;
            if (ShouldCelebrateAtFinish == true)
                flagEventReaction(kREACT_Pos, floatZero);
            else
                flagEventReaction(kREACT_Neg, floatZero);
        }
        break;
    }
    case kFINISH_Reaction:
        *(&mVelocity) = *(t4Vector*)t4vect_Zero_view;
        mRiderAnim->FrameRateFactor = 0.75f;
        checkForReaction();
        mRiderAnim->FrameRateFactor = 1.0f;
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_None)
        {
            mFinishTime = MaxOf(mFinishTime, 10.0f);
            FinishState = kFINISH_Done;
        }
        break;
    case kFINISH_Done:
        *(&mVelocity) = *(t4Vector*)t4vect_Zero_view;
        break;
    }
    if (anim != prev)
        mRiderAnim->play(anim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", cFinishLineControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the finish-line control's state (FinishState, 4 bytes) to a replay frame.
 *
 * @param obj  the replay frame (On Tour cReplayFramePtr); its virtual write (slot 1) does the copy
 */
void cFinishLineControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cFinishLineControlState*>(this), 0x4);
}
#endif

//100%
INCLUDE_ASM("ai/control/finishlinecontrol", cFinishLineControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the finish-line control's state (FinishState, 4 bytes) back from a replay frame.
 *
 * @param obj  the replay frame (On Tour cReplayFramePtr); its virtual read (slot 2) does the copy
 */
void cFinishLineControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cFinishLineControlState*>(this), 0x4);
}
#endif
