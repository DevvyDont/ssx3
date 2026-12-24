#include "common.h"
#include "minmax.h"
#include "eefpu.h"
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
#include "bx/cubicspline.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_gainFocus);
#ifdef SKIP_ASM
static inline float aiAtan2_12F620(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f) return y;
        if (y >= 0.0f) return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f) r += 3.1415927f;
        else r -= 3.1415927f;
    }
    return r;
}

/**
 * Enters the natural (passive) air control: remembers the stick input held at take-off and clears the prewind
 * targets.
 *
 * LimitMag = max(|turn|, crouch) and LimitAng = atan2(crouch, turn) from the current turn and crouch values
 * (rider + 0x1F0, + 0x220); IsPunchHeld and IsGrabHeld are set and InitGrabHeld = -1 (none yet). Both prewind
 * channels (rider + 0x2A4, + 0x2B0) get target 0 at rate 1/30.
 */
void cNaturalAirControl::gainFocus()
{
    cRider* rider = this;
    float curCrouch = rider->mSlewed[4].cur;
    float curMag = AbsF(rider->mSlewed[0].cur);
    if (curMag < curCrouch) curMag = curCrouch;
    LimitMag = curMag;
    float ang = aiAtan2_12F620(rider->mSlewed[4].cur, rider->mSlewed[0].cur);
    LimitAng = ang;
    IsPunchHeld = 1;
    IsGrabHeld = 1;
    InitGrabHeld = -1;
    cRider* rider1 = this;
    rider1->mSlewed[15].target = 0.0f;
    rider1->mSlewed[15].rate = 1.0f / 30.0f;
    cRider* rider2 = this;
    rider2->mSlewed[16].rate = 1.0f / 30.0f;
    rider2->mSlewed[16].target = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_update);
#ifdef SKIP_ASM
extern "C" int cRider_checkHandplantCollisions(void* rider, int on);

static inline float aiAtan2_12F730(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f) return y;
        if (y >= 0.0f) return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f) r += 3.1415927f;
        else r -= 3.1415927f;
    }
    return r;
}

static inline float aiWrap_12F730(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Updates the natural air control (CS_NaturalAir): keeps the input held from take-off and hands over to the
 * air control once it is released.
 *
 * The reset check (bit 12) may end the tick. Attacks (bits 14/15) go to cRider_checkForPunch(), whose result ends the
 * tick only while IsPunchHeld (still held from entry); a handplant (bit 13) may end it or else forces a crouch of 1;
 * rail attach may end it; boost is turned off. A grab held at entry (bits 16-23; kNoGrab for none) is latched in
 * InitGrabHeld; when it changes, IsGrabHeld drops and LimitMag becomes -1.
 *
 * CruiseTurn/CruiseCrouch is kept only while it matches the take-off input: when LimitMag is negative, the input's size
 * max(|turn|, crouch) is at most max(LimitMag - 0.5, 0), or its angle is over 90 degrees from LimitAng, LimitMag
 * becomes -1 and the input is zeroed. The result sets the turn and crouch targets (brake 0, animation turn = current
 * turn, all at rate 0.05). With turn, brake and crouch all 0 and no grab, it plays the air cycle kAID_AirCycle (unless
 * a kANCAT_IntoAir clip runs) and requests CS_Spin; otherwise, unless a kANCAT_IntoAir clip runs, it plays
 * kAID_CruiseAirFwd or kAID_CruiseAirCrouch by crouch against (1 - |turn|) / 2.
 *
 * @param in  the command words (On Tour tNaturalAirCmd)
 */
void cNaturalAirControl::update(const tNaturalAirCmd& in)
{
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (IsPunchHeld != 0)
    {
        IsPunchHeld = (*(int*)&in & 0xC000) != 0;
        if (checkForPunch((*(int*)&in >> 14) & 1, (*(int*)&in >> 15) & 1))
            return;
    }
    else
    {
        checkForPunch(false, false);
    }
    int w = *(int*)&in;
    float x = in.CruiseTurn * (1.0f / 31.0f);
    float y = in.CruiseCrouch * (1.0f / 31.0f);
    if (w & 0x2000)
    {
        if (cRider_checkHandplantCollisions((char*)static_cast<cRider*>(this), y > 0.5f))
            return;
        y = 1.0f;
    }
    if (checkRailBoardCollisions())
        return;
    setupBoostWarp(false, false);
    if (IsGrabHeld != 0 && InitGrabHeld == kNoGrab)
        InitGrabHeld = in.GrabID;
    if (in.GrabID != InitGrabHeld || in.GrabID == kNoGrab)
        IsGrabHeld = 0;
    if (IsGrabHeld == 0 && InitGrabHeld != kNoGrab)
        LimitMag = -1.0f;
    float ax = AbsF(x);
    float lim = y;
    if (y <= ax)
        lim = ax;
    float ang = aiAtan2_12F730(y, x);
    if (LimitMag < 0.0f || lim <= MaxOf(LimitMag - 0.5f, 0.0f) ||
        __builtin_fabsf(aiWrap_12F730(ang - LimitAng)) > deg2rad(90.0f))
    {
        LimitMag = -1.0f;
        y = 0.0f;
        x = y;
    }
    cRider* rider = this;
    rider->mSlewed[0].target = x;
    rider->mSlewed[0].rate = 0.050000004f;
    cRider* rider2 = this;
    rider2->mSlewed[1].rate = 0.050000004f;
    rider2->mSlewed[1].target = rider2->mSlewed[0].cur;
    cRider* rider3 = this;
    rider3->mSlewed[4].rate = 0.050000004f;
    rider3->mSlewed[4].target = y;
    cRider* rider4 = this;
    rider4->mSlewed[3].rate = 0.050000004f;
    rider4->mSlewed[3].target = 0.0f;
    int anim = mRiderAnim->getCurrentAnimID(2);
    cRider* rider5 = this;
    if (rider5->mSlewed[4].cur == 0.0f && rider5->mSlewed[3].cur == 0.0f && rider5->mSlewed[0].cur == 0.0f && IsGrabHeld == 0)
    {
        if (anim != kAID_AirCycle)
        {
            if (rider5->mRiderAnim->getCurrentAnimCategory(2) != kANCAT_IntoAir)
                mRiderAnim->play(kAID_AirCycle, false, -1.0f);
        }
        setControlState(CS_Spin);
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_IntoAir)
        return;
    int desAnim = kAID_CruiseAirCrouch;
    cRider* rider6 = this;
    if (rider6->mSlewed[4].cur <= (1.0f - AbsF(rider6->mSlewed[0].cur)) * 0.5f)
        desAnim = kAID_CruiseAirFwd;
    if (desAnim != anim)
        rider6->mRiderAnim->play(desAnim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves the natural air control: when going anywhere but cruise, ends an attack still playing on the upper
 * body.
 *
 * If @p next is not CS_Cruise and the channel-1 clip is a block or punch (kANCAT_Block or kANCAT_Punch), fades channel
 * 0 (the attack's held cycle) out over 0.1 s (cRiderAnimBase_blendOutAll) and restores channel 1's sequence rate to 1,
 * so an attack survives a landing only.
 *
 * @param next  control state being entered (eControlState)
 */
void cNaturalAirControl::loseFocus(int next)
{
    if (next)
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
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the natural air control's 0x14-byte state (LimitAng to InitGrabHeld) to a replay frame.
 *
 * Uses the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr)
 */
void cNaturalAirControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cNaturalAirControlState*>(this), 20);
}
#endif

//100%
INCLUDE_ASM("ai/control/naturalaircontrol", cNaturalAirControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the natural air control's 0x14-byte state (LimitAng to InitGrabHeld) back from a replay frame.
 *
 * Uses the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr)
 */
void cNaturalAirControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cNaturalAirControlState*>(this), 20);
}
#endif
