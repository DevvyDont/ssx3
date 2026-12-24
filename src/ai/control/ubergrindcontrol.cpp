#include "common.h"
#include "eefpu.h"
#include "be/beintoption.h"
#include "ai/ubergrindanim.h"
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
#include "bx/mathconst.h"
#include "bx/ps2main.h"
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
static inline t4VectorInit AxisAngle_12FEC8(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInit(s * axis.x, s * axis.y, s * axis.z, c);
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", cUberGrindControl_gainFocus);
#ifdef SKIP_ASM
/**
 * Starts an uber grind: plays the entry anim of grind CurrentGrind for the rail stance and scores the trick.
 *
 * Picks the entry anim from kUberGrindAnim[CurrentGrind] (0x24 bytes each) by RailslideMode (kRSM_BS, kRSM_FS,
 * kRSM_Fakie, other), turns the anim heading offset a quarter turn (not from kRSM_FS; kRSM_Fakie also clears the switch
 * flag), reports the grind (cRiderMetrix_evUberGrindStart) for boost, then sets RailslideMode kRSM_FS, GrindState
 * kGS_Locked and fades anim layers 1 and 0.
 */
void cUberGrindControl::gainFocus()
{
    tBEUberGrindAnim* grind = &kUberGrindAnim[CurrentGrind];
    cRider* rider = this;
    int railStyle = rider->RailslideMode;
    if (railStyle == kRSM_BS) {
        cRiderAnim* anim = rider->mRiderAnim;
        anim->OrientationOffset.P = t4vect_Origin;
        anim->OrientationOffset.Q = AxisAngle_12FEC8(t4vect_ZAxis, 1.5707964f);
        mRiderAnim->play(grind->BSIntoAnim, false, -1.0f);
    } else if (railStyle == kRSM_FS) {
        rider->mRiderAnim->play(grind->FSIntoAnim, false, -1.0f);
    } else if (railStyle == kRSM_Fakie) {
        rider->IsRidingFakie = 0;
        mRiderAnim->IsFlipped = 0;
        cRiderAnim* anim = mRiderAnim;
        anim->OrientationOffset.P = t4vect_Origin;
        anim->OrientationOffset.Q = AxisAngle_12FEC8(t4vect_ZAxis, 1.5707964f);
        mRiderAnim->play(grind->FakieIntoAnim, false, -1.0f);
    } else {
        cRiderAnim* anim = rider->mRiderAnim;
        anim->OrientationOffset.P = t4vect_Origin;
        anim->OrientationOffset.Q = AxisAngle_12FEC8(t4vect_ZAxis, 1.5707964f);
        mRiderAnim->play(grind->RegIntoAnim, false, -1.0f);
    }
    float k = 0.33f;
    flagEventBoostPowerUp(1, mMetrix->evUberGrindStart(grind->GrindName,
            RailslideMode));
    RailslideMode = kRSM_FS;
    GrindState = cUberGrindControl::kGS_Locked;
    cRider_verifyRailslideModeDEBUG_view(static_cast<cRider*>(this));
    mRiderAnim->blendOutAll(1, k);
    mRiderAnim->blendOutAll(0, k);
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", cUberGrindControl_update);
#ifdef SKIP_ASM
/**
 * Runs one frame of an uber grind: the locked-in entry, the hold while the grind button stays down, the exit.
 *
 * GrindState kGS_Locked waits for the entry anim, then plays the hold anim (kGS_Hold). kGS_Hold ends when the held
 * grind id (UberGrindID) changes or the rider is on the ground, else leans with RailOffCenter and swaps hold anims.
 * kGS_Over waits out the exit anim, returns to CS_Railslide, CS_Spin or CS_Cruise, scores the grind and counts
 * mUberLevel up to eUS_SuperUberMax (reaching it sets mUberTimer to 60).
 *
 * @param in  the uber grind command (On Tour tUberGrindCmd): button bits, grind id and the rail balance value
 */
void cUberGrindControl::update(const tUberGrindCmd& in)
{
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    tBEUberGrindAnim* tbl = &kUberGrindAnim[CurrentGrind];
    if (checkRailBoardCollisions())
    {
        if (GrindState == kGS_Hold)
            mRiderAnim->play(tbl->LandAnim, false, -1.0f);
        return;
    }
    int w = *(int*)&in;
    float floatZero = 0.0f;
    setupBoostWarp((w >> 14) & 1, (w >> 13) & 1);
    setupRailBalance(in.RailBalance * (1.0f / 31.0f));
    setupCrouchBrake(floatZero, floatZero);
    if (GrindState == kGS_Locked)
    {
        cRider* rider0 = this;
        rider0->mSlewed[6].target = floatZero;
        rider0->mSlewed[6].rate = 0.058333337f;
        if (mRiderAnim->isCurrentAnimEndFlag(2))
        {
            mRiderAnim->play(tbl->CycleAnim, false, -1.0f);
            mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 1.0f;
            GrindState = kGS_Hold;
        }
    }
    if (GrindState == kGS_Hold)
    {
        if (in.UberGrindID != CurrentGrind || static_cast<cRider*>(this)->getMotionState() == MS_Ground)
        {
            mRiderAnim->play(tbl->OutOfAnim, false, -1.0f);
            mRiderAnim->getCurrentAnimSequence(2)->TimeScale = 1.0f;
            GrindState = kGS_Over;
        }
        else if (mRiderAnim->getCurrentAnimID(2) != tbl->LandAnim ||
                 mRiderAnim->isCurrentAnimEndFlag(2))
        {
            if (static_cast<cRider*>(this)->getMotionState() != MS_Railslide)
            {
                cRider* rider = this;
                rider->mSlewed[6].target = 0.0f;
                rider->mSlewed[6].rate = 0.058333337f;
            }
            else
            {
                cRider* rider = this;
                rider->mSlewed[6].target = rider->mRiderHandler->RailOffCenter;
                rider->mSlewed[6].rate = 0.058333337f;
            }
            int cur = mRiderAnim->getCurrentAnimID(2);
            int desAnim;
            if (AbsF(mSlewed[6].cur) < 0.1f)
                desAnim = tbl->CycleAnim;
            else
                desAnim = tbl->BalanceAnim;
            if (desAnim != cur)
                mRiderAnim->play(desAnim, false, -1.0f);
        }
    }
    if (GrindState == kGS_Over)
    {
        cRider* rider2 = this;
        rider2->mSlewed[6].target = 0.0f;
        rider2->mSlewed[6].rate = 0.058333337f;
        if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_UberGrind &&
            !mRiderAnim->isCurrentAnimEndFlag(2) &&
            !mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(0))
            return;
        if (static_cast<cRider*>(this)->getMotionState() == MS_Railslide)
        {
            mRiderHandler->playGainFocusAnim(false);
            setControlState(CS_Railslide);
        }
        else
        {
            undoRailslideModeOrientation();
            if (static_cast<cRider*>(this)->getMotionState() == MS_Air)
                setControlState(CS_Spin);
            else
                setControlState(CS_Cruise);
        }
        flagEventBoostPowerUp(1, mMetrix->evUberGrindEnd(RailslideMode));
        cRider* rider = this;
        if (rider->mUberLevel < eUS_SuperUberMax)
        {
            rider->mUberLevel = rider->mUberLevel + 1;
            if (mUberLevel == eUS_SuperUberMax)
                mUberTimer = 60.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", cUberGrindControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the uber grind state to a replay frame.
 *
 * Writes the 8 bytes at offset 0 (GrindState, CurrentGrind) through the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr*)
 */
void cUberGrindControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cUberGrindControlState*>(this), 0x8);
}
#endif

//100%
INCLUDE_ASM("ai/control/ubergrindcontrol", cUberGrindControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the uber grind state from a replay frame.
 *
 * Reads the 8 bytes at offset 0 (GrindState, CurrentGrind) through the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr*)
 */
void cUberGrindControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cUberGrindControlState*>(this), 0x8);
}
#endif
