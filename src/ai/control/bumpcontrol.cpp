#include "common.h"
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
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
#endif

//100%
INCLUDE_ASM("ai/control/bumpcontrol", cBumpControl_update);
#ifdef SKIP_ASM
extern "C" void cRailslideControl_playGainFocusAnim(cRailslideControl*, bool);


/**
 * Updates the soft-collision reaction control (CS_Bump): steers while the bump clip plays, then returns to
 * cruise, natural air or the rail.
 *
 * The finish check (cRider_checkForFinishLine), the reset check (ResetPath, bit 12) and the rail attach
 * (cRider_checkRailBoardCollisions) may each end the tick. In the air it stops boosting and zeroes the turn
 * target; otherwise it passes BoostHeld/BoostPressed (bits 14/13) to cRider_setupBoostWarp and sets the rail balance
 * (bits 21-26) in rail motion or the turn target from CruiseTurn (bits 15-20, negated when moving against
 * mGroundForward). Crouch, brake and animation-turn targets go to 0. When the main clip completes, on a rail
 * it plays the rail cycle (cRailslideControl_playGainFocusAnim) and requests CS_Railslide; else it restores
 * the stance (cRider_undoRailslideModeOrientation) and requests CS_NaturalAir in the air or CS_Cruise.
 *
 * @param in  the command words (On Tour tBumpCmd)
 */
void cBumpControl::update(const tBumpCmd& in)
{
    if (checkForFinishLine())
        return;
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;
    if (getMotionState() == MS_Air)
    {
        setupBoostWarp(false, false);
        setupLean(0.0f);
    }
    else
    {
        int w = *(int*)&in;
        setupBoostWarp((w >> 14) & 1, (w >> 13) & 1);
        if (getMotionState() == MS_Railslide)
        {
            setupRailBalance(in.RailBalance * (1.0f / 31.0f));
        }
        else
        {
            cRider* rider = this;
            float turn = in.CruiseTurn * (1.0f / 31.0f);
            if (Vec4Dot(rider->mVelocity, rider->mGroundForward) < 0.0f)
                turn = -turn;
            rider->setupLean(turn);
        }
    }
    float z = 0.0f;
    setupCrouchBrake(z, z);
    cRider* rider2 = this;
    rider2->mSlewed[1].target = z;
    rider2->mSlewed[1].rate = 1.0f / 30.0f;
    if (mRiderAnim->isCurrentAnimEndFlag(2) == 0)
        return;
    if (getMotionState() == MS_Railslide)
    {
        mRiderHandler->playGainFocusAnim(false);
        setControlState(CS_Railslide);
    }
    else
    {
        undoRailslideModeOrientation();
        if (getMotionState() == MS_Air)
            setControlState(CS_NaturalAir);
        else
            setControlState(CS_Cruise);
    }
}
#endif
