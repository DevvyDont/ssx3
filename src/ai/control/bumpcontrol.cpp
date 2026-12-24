#include "common.h"
#include "ai/control/animslider.h"
#include "ai/controlcmd.h"
#include "ai/control/sliders.h"
#include "ai/rider.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "vu0.h"

//100%
INCLUDE_ASM("ai/control/bumpcontrol", cBumpControl_update);
#ifdef SKIP_ASM
/** Lets the rider steer on while the bump's animation plays, then goes back to the rail, the air or the ground. */
void cBumpControl::update(const tBumpCmd& cmd)
{
    if (checkForFinishLine())
        return;
    if (checkForReset(cmd.Reset, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;

    if (getMotionState() == MS_Air) {
        setupBoostWarp(false, false);
        setupLean(0.0f);
    } else {
        setupBoostWarp(cmd.BoostHeld, cmd.BoostPressed);
        if (getMotionState() == MS_Railslide) {
            setupRailBalance(cmd.getRailBalance());
        } else {
            float turn = cmd.getCruiseTurn();
            if (Vec4Dot(mVelocity, mGroundForward) < 0.0f)
                turn = -turn;
            setupLean(turn);
        }
    }
    setupCrouchBrake(0.0f, 0.0f);
    slideAnimLean(*this, 0.0f, kAnimSliderFollowRate);

    if (!mRiderAnim->isCurrentAnimEndFlag(kSEQR_Body))
        return;
    if (getMotionState() == MS_Railslide) {
        mRiderHandler->playGainFocusAnim(false);
        setControlState(CS_Railslide);
    } else {
        undoRailslideModeOrientation();
        if (getMotionState() == MS_Air)
            setControlState(CS_NaturalAir);
        else
            setControlState(CS_Cruise);
    }
}
#endif
