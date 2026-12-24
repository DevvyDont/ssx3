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
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "units.h"
#include "be/beintbagt.h"
#include "be/beintstat.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
extern "C" int cRider_checkHandplantCollisions(void* rider, int on);
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_gainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Prepares cruising: clears the rider's proximity timer and its prewind gate.
 *
 * Zeroes ProximityActionDelay (counted up by cRider_checkForProximityAction) and JumpHeldSec, which
 * cRider_checkForPrewind tests: while it is 0 a held prewind button starts a prewind straight away.
 */
void cCruiseControl::gainFocus()
{
    ProximityActionDelay = 0.0f;
    JumpHeldSec = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_update);
#ifdef SKIP_ASM
extern "C" int cCruiseControl_checkAirMotion(cCruiseControl* self);


static inline float aiClamp_1620(float v, float lo, float hi)
{
    float r = lo;
    if (v >= lo)
        r = MinOf(v, hi);
    return r;
}

/**
 * Runs one frame of cruising (riding on the ground): checks the ways out of cruise, applies the stick and
 * buttons, and keeps the riding anim in step with speed, lean and braking.
 *
 * Leaves early at the finish line (cRider_checkForFinishLine), on a reset (bit 12), in the air, on a handplant (bit
 * 13), a rail or board collision, a prewind (bits 14-15) or a board press (word 1 bits 6-11). It then sets boost,
 * steering, crouch and brake (mSlewed[0], [4], [3]) and picks push-off kAID_GetGoing, turnaround kAID_ChangeFakie,
 * carves kAID_CruiseFwd .. kAID_CruiseFast and kAID_CruiseIce .. kAID_CruiseBobbleTS or brake slides kAID_CruiseBrake
 * .. kAID_CruiseBrakeStopHS.
 *
 * @param in  the cruise command (On Tour tCruiseCmd): button bits and 6-bit stick values scaled by 1/31
 */
void cCruiseControl::update(const tCruiseCmd& in)
{
    float floatZero = 0.0f;
    float x = in.CruiseTurn * (1.0f / 31.0f);
    float y = in.CruiseCrouch * (1.0f / 31.0f);
    float desBrake = in.CruiseBrake * (1.0f / 31.0f);
    cRider* rider = this;
    if (Vec4Dot(*(&rider->mVelocity), *(&rider->mGroundForward)) < floatZero)
        desBrake = floatZero;
    if (rider->checkForFinishLine())
        return;
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (checkAirMotion())
        return;
    if (*(int*)&in & 0x2000)
    {
        if (cRider_checkHandplantCollisions(static_cast<cRider*>(this), y > 0.5f))
            return;
        x = aiClamp_1620(x, -0.5f, 0.5f);
        y = 1.0f;
        desBrake = floatZero;
    }
    else
    {
        if (checkRailBoardCollisions())
            return;
    }
    int w = *(int*)&in;
    if (checkForPrewind((w >> 15) & 1, (w >> 14) & 1))
        return;
    if (*(int*)&in & 0x8000)
    {
        y = 1.0f;
        desBrake = 0.0f;
    }
    if (checkForBoardPress(in.BoardPress * (1.0f / 31.0f)))
        return;
    int w2 = *(int*)&in;
    if (checkForPunch((w2 >> 18) & 1, (w2 >> 19) & 1))
        x = aiClamp_1620(x, -0.5f, 0.5f);
    int w3 = *(int*)&in;
    setupBoostWarp((w3 >> 17) & 1, (w3 >> 16) & 1);
    setupLean(x);
    setupCrouchBrake(y, desBrake);
    checkForReaction();
    checkForProximityAction();
    int cur = mRiderAnim->getCurrentAnimID(2);
    int anim = cur;
    if (cur == kAID_GetGoing)
    {
        cRider* rider1 = this;
        rider1->mSlewed[1].target = 0.0f;
        rider1->mSlewed[1].rate = 1.0f / 30.0f;
        cRider* rider2 = this;
        rider2->mSlewed[3].target = 0.0f;
        rider2->mSlewed[3].rate = 1.0f / 30.0f;
        cRider* rider3 = this;
        rider3->mSlewed[4].rate = 1.0f / 30.0f;
        rider3->mSlewed[4].target = 0.0f;
    }
    else if (cur == kAID_ChangeFakie
             || (mSpinRate == 0.0f && cRider_isChangeFakieGround((char*)(static_cast<cRider*>(this)))))
    {
        anim = kAID_ChangeFakie;
        cRider* rider1 = this;
        rider1->mSlewed[1].target = 0.0f;
        rider1->mSlewed[1].rate = 1.0f / 30.0f;
        cRider* rider2 = this;
        rider2->mSlewed[3].rate = 1.0f / 30.0f;
        rider2->mSlewed[3].target = 0.0f;
    }
    else if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Land)
    {
        cRider* rider1 = this;
        rider1->mSlewed[1].target = 0.0f;
        rider1->mSlewed[1].rate = 1.0f / 30.0f;
    }
    else if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Bobble)
    {
        cRider* rider1 = this;
        rider1->mSlewed[1].rate = 1.0f / 30.0f;
        rider1->mSlewed[1].target = rider1->mSlewed[0].cur;
        cRider* rider2 = this;
        rider2->mSlewed[3].rate = 1.0f / 30.0f;
        rider2->mSlewed[3].target = 0.0f;
    }
    else
    {
        cRider* rider1 = this;
        float spd = Vec4Length(*(&rider1->mVelocity));
        if (rider1->mSlewed[3].cur == 0.0f)
        {
            rider1->mSlewed[1].target = rider1->mSlewed[0].cur;
            rider1->mSlewed[1].rate = 1.0f / 30.0f;
            if (spd < kph2cps(30.0f) && (y > 0.0f || AbsF(x) > 0.2f))
            {
                anim = kAID_GetGoing;
            }
            else
            {
                cRider* rider2 = this;
                if (rider2->mSurfaceType == eST_Ice_Surface)
                {
                    float absTurn = AbsF(rider2->mSlewed[0].cur);
                    if (rider2->mSlewed[4].cur <= (1.0f - absTurn) * 0.5f)
                        anim = kAID_CruiseIce;
                    else if (rider2->mBoostStrength > 0.0f && absTurn < 0.3f)
                        anim = kAID_CruiseFast;
                    else
                        anim = kAID_CruiseCrouchIce;
                }
                else if (AbsF(rider2->mSlewed[1].cur) > 0.6f &&
                         AbsF(rider2->mGroundSide.z) > 0.7f &&
                         (AIrand() & 1) == 0)
                {
                    cRider* rider3 = this;
                    float animTurn = rider3->mSlewed[1].cur;
                    if (rider3->IsRidingFakie != 0)
                        animTurn = -animTurn;
                    anim = animTurn < 0.0f ? kAID_CruiseBobbleHS : kAID_CruiseBobbleTS;
                }
                else
                {
                    cRider* rider3 = this;
                    if (rider3->mSlewed[4].cur <= (1.0f - AbsF(rider3->mSlewed[0].cur)) * 0.5f)
                        anim = kAID_CruiseFwd;
                    else if (rider3->mBoostStrength > 0.0f)
                        anim = kAID_CruiseFast;
                    else if (spd < kph2cps(60.0f) || (unsigned int)(rider3->mSurfaceType - eST_Snow_Powder) < 2)
                        anim = kAID_CruiseCrouchSlow;
                    else
                        anim = kAID_CruiseCrouch;
                }
            }
        }
        else
        {
            rider1->mSlewed[1].target = 0.0f;
            rider1->mSlewed[1].rate = 1.0f / 30.0f;
            float lim = kph2cps(25.0f);
            if (cur == kAID_CruiseBrakeStopTS || cur == kAID_CruiseBrakeStopHS)
                lim = kph2cps(35.0f);
            if (lim < spd)
            {
                anim = kAID_CruiseBrake;
            }
            else
            {
                cRider* rider2 = this;
                float brake = rider2->mSlewed[3].cur;
                if (AbsF(brake) < 0.8f)
                    anim = kAID_CruiseBrake;
                else if (brake > 0.0f)
                    anim = rider2->IsRidingFakie ? kAID_CruiseBrakeStopTS : kAID_CruiseBrakeStopHS;
                else
                    anim = rider2->IsRidingFakie ? kAID_CruiseBrakeStopHS : kAID_CruiseBrakeStopTS;
            }
        }
    }
    if (anim != cur)
        mRiderAnim->play(anim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves cruising; unless natural air follows, it fades out anim layer 0 while a punch plays on layer 1.
 *
 * A punch is a layer-1 anim of category kANCAT_Block or kANCAT_Punch (see cRider_checkForPunch); layer 0 fades over 0.1
 * s (cRiderAnimBase_blendOutAll) and layer 1's playback rate (+0x90) is set back to 1.
 *
 * @param next  the control state being entered (eControlState; CS_NaturalAir skips this)
 */
void cCruiseControl::loseFocus(int next)
{
    if (next != CS_NaturalAir)
    {
        if (mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Block ||
            mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch)
        {
            mRiderAnim->blendOutAll(0, 0.1f);
            mRiderAnim->getCurrentAnimSequence(1)->TimeScale = 1.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/cruisecontrol", cCruiseControl_checkAirMotion);
#ifdef SKIP_ASM
/**
 * Switches to natural-air control once the rider has left the ground.
 *
 * @return true when the motion state is MS_Air and the control state was set to CS_NaturalAir, otherwise false
 */
bool cCruiseControl::checkAirMotion()
{
    if (getMotionState() == MS_Air)
    {
        setControlState(CS_NaturalAir);
        return true;
    }
    return false;
}
#endif
