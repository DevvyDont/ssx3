#include "common.h"
#include "minmax.h"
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
#include "bx/ps2main.h"
#include "sound/audiointerface.h"
#include "visualfx/cutscenetransitionman.h"
#include "be/beintscore.h"

#ifdef SKIP_ASM
struct cRider;
extern "C" void cRailslideControl_playGainFocusAnim(cRailslideControl*, bool);
void cRider_verifyRailslideModeDEBUG_view(void* rider) __asm__("cRider_verifyRailslideModeDEBUG");
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_gainFocus);
#ifdef SKIP_ASM
/**
 * Prepares rail sliding: clears the rail spin angle, the prewind gate and the remembered grind button.
 *
 * Sets RSpinAngle 0, the rider word at +0x360 0 (see cCruiseControl_gainFocus) and PrevGrindHeld kNoGrind, and lets the
 * lean channel mSlewed[1] return to 0 (rate 1/15).
 */
void cRailslideControl::gainFocus()
{
    RSpinAngle = 0.0f;
    JumpHeldSec = 0.0f;
    PrevGrindHeld = kNoGrind;
    cRider* rider = this;
    rider->mSlewed[1].rate = 1.0f / 15.0f;
    rider->mSlewed[1].target = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_update);
#ifdef SKIP_ASM
extern "C" void cRailslideControl_chooseRailSpin(cRailslideControl* self, bool neg);
extern "C" int cRailslideControl_checkForUberGrind(cRailslideControl* self, int id);
extern "C" int cRailslideControl_checkAirMotion(cRailslideControl* self, tRailslideCmd* a1);

static inline float clamp_131D30(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

/**
 * Runs one frame of rail sliding: checks the ways off the rail, then handles board presses, rail spins and
 * the balance lean.
 *
 * Leaves early on a reset (bit 12), in the air, on a prewind (bits 13-14) or an uber grind (grind id in bits
 * 17-24); sets boost (bits 15-16) and rail balance (bits 25-30). Word 1 bits 6-11 start a board press and
 * bits 0-5 a rail spin (chooseRailSpin; during a spin anim, type 0xE, only after its event 0). Otherwise the
 * lean mSlewed[6] follows RailOffCenter and the slide anim 0x12-0x14 matches RailslideMode.
 *
 * @param in  the rail slide command (On Tour tRailslideCmd): button bits and 6-bit stick values
 */
void cRailslideControl::update(const tRailslideCmd& in)
{
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (checkAirMotion(in))
        return;
    int w = *(int*)&in;
    if (checkForPrewind((w >> 14) & 1, (w >> 13) & 1))
        return;
    if (checkForUberGrind(in.UberGrindID))
        return;
    int w2 = *(int*)&in;
    float k = 1.0f / 31.0f;
    float floatZero = 0.0f;
    setupBoostWarp((w2 >> 16) & 1, (w2 >> 15) & 1);
    setupRailBalance(in.RailBalance * k);
    setupCrouchBrake(floatZero, floatZero);
    checkForReaction();
    checkForProximityAction();
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_RailSpin) {
        if (!mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(0))
            return;
        if (checkForBoardPress(in.BoardPress * k))
            return;
        float fy = in.RailSpin * k;
        if (fy == floatZero)
            return;
        chooseRailSpin(fy < floatZero);
        return;
    }
    if (checkForBoardPress(in.BoardPress * k))
        return;
    float fx = in.BoardPress * k;
    float fy = in.RailSpin * k;
    float desRailSpin = fy;
    if (fx != floatZero && fy == floatZero)
        desRailSpin = fx;
    if (desRailSpin != 0.0f) {
        cRider* rider = this;
        rider->mSlewed[6].target = 0.0f;
        rider->mSlewed[6].rate = 1.0f / 15.0f;
        chooseRailSpin(desRailSpin < 0.0f);
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Land) {
        cRider* rider = this;
        rider->mSlewed[6].target = 0.0f;
        rider->mSlewed[6].rate = 1.0f / 15.0f;
        return;
    }
    cRider* rider = this;
    rider->mSlewed[6].target = clamp_131D30(rider->mRiderHandler->RailOffCenter * 1.2f, -1.0f, 1.0f);
    rider->mSlewed[6].rate = 1.0f / 15.0f;
    int cur = mRiderAnim->getCurrentAnimID(2);
    cRider* rider2 = this;
    int railStyle = rider2->RailslideMode;
    int anim;
    if (railStyle == kRSM_BS)
        anim = kAID_RSBSBalance;
    else {
        anim = kAID_RSBalance;
        if (railStyle == kRSM_FS) anim = kAID_RSFSBalance;
    }
    if (cur != anim)
        rider2->mRiderAnim->play(anim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_loseFocus);
#ifdef SKIP_ASM
/**
 * Leaves rail sliding: lets the rail lean channel mSlewed[6] return to 0 (rate 1/15).
 */
void cRailslideControl::loseFocus()
{
    cRider* rider = this;
    rider->mSlewed[6].rate = 1.0f / 15.0f;
    rider->mSlewed[6].target = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_chooseRailSpin);
#ifdef SKIP_ASM
struct sQuat_2060
{
    float x, y, z, w;
    sQuat_2060() {}
    sQuat_2060(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

extern sQuat_2060 t4vect_Origin_2060 __asm__("t4vect_Origin");
extern sQuat_2060 t4vect_ZAxis_2060 __asm__("t4vect_ZAxis");

static inline sQuat_2060 AxisAngle_2060(const sQuat_2060& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return sQuat_2060(s * axis.x, s * axis.y, s * axis.z, c);
}


static inline void setRot_2060(char* vanim, float a)
{
    cRiderAnim* anim = (cRiderAnim*)vanim;
    *(sQuat_2060*)&anim->OrientationOffset = t4vect_Origin_2060;
    *(sQuat_2060*)&anim->OrientationOffset.Q = AxisAngle_2060(t4vect_ZAxis_2060, -a);
}

static inline void flip_2060(cRailslideControl* self, int f)
{
    self->IsRidingFakie = f;
    self->mRiderAnim->IsFlipped = f;
    self->mSlewed[6].cur = -self->mSlewed[6].cur;
    self->mSlewed[6].target = -self->mSlewed[6].target;
}
/**
 * Turns the rider a quarter turn on the rail, switching the rail stance (RailslideMode) and playing its anim.
 *
 * With @p dir set RSpinAngle drops by pi/2 and the stance goes kRSM_Riding -> kRSM_FS -> kRSM_Fakie -> kRSM_BS ->
 * kRSM_Riding, else it grows by pi/2 and goes kRSM_Riding -> kRSM_BS -> kRSM_Fakie -> kRSM_FS -> kRSM_Riding. Entering
 * kRSM_Fakie sets the switch flag IsRidingFakie and the anim mirror, leaving it clears them; the anim heading offset
 * follows the stance (anims kAID_RSReg2FS .. kAID_RSBS2Reg). The spin is scored with cRiderMetrix_evRailSpin().
 *
 * @param dir  nonzero for one direction (On Tour isCCW), zero for the other
 */
void cRailslideControl::chooseRailSpin(bool dir)
{
    if (dir != 0) {
        RSpinAngle -= deg2rad(90.0f);
        switch (RailslideMode) {
    case kRSM_Riding:
        setRot_2060((char*)mRiderAnim, -1.5707964f);
        mRiderAnim->play(kAID_RSReg2FS, false, -1.0f);
        RailslideMode = kRSM_FS;
        break;
    case kRSM_Fakie:
        flip_2060(this, 0);
        setRot_2060((char*)mRiderAnim, 1.5707964f);
        mRiderAnim->play(kAID_RSFakie2BS, false, -1.0f);
        RailslideMode = kRSM_BS;
        break;
    case kRSM_FS:
        flip_2060(this, 1);
        setRot_2060((char*)mRiderAnim, 3.1415927f);
        mRiderAnim->play(kAID_RSFS2Reg, false, -1.0f);
        RailslideMode = kRSM_Fakie;
        break;
    case kRSM_BS:
        setRot_2060((char*)mRiderAnim, 0.0f);
        mRiderAnim->play(kAID_RSBS2Reg, false, -1.0f);
        RailslideMode = kRSM_Riding;
        break;
        }
    } else {
        RSpinAngle += deg2rad(90.0f);
        switch (RailslideMode) {
    case kRSM_Riding:
        setRot_2060((char*)mRiderAnim, 1.5707964f);
        mRiderAnim->play(kAID_RSReg2BS, false, -1.0f);
        RailslideMode = kRSM_BS;
        break;
    case kRSM_Fakie:
        flip_2060(this, 0);
        setRot_2060((char*)mRiderAnim, -1.5707964f);
        mRiderAnim->play(kAID_RSFakie2FS, false, -1.0f);
        RailslideMode = kRSM_FS;
        break;
    case kRSM_FS:
        setRot_2060((char*)mRiderAnim, 0.0f);
        mRiderAnim->play(kAID_RSFS2Reg, false, -1.0f);
        RailslideMode = kRSM_Riding;
        break;
    case kRSM_BS:
        flip_2060(this, 1);
        setRot_2060((char*)mRiderAnim, 3.1415927f);
        mRiderAnim->play(kAID_RSBS2Reg, false, -1.0f);
        RailslideMode = kRSM_Fakie;
        break;
        }
    }
    flagEventBoostPowerUp(1, mMetrix->evRailSpin(RSpinAngle, RailslideMode));
    cRider_verifyRailslideModeDEBUG_view(((char*)static_cast<cRider*>(this)));
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_checkForUberGrind);
#ifdef SKIP_ASM
// PORT: prototype mismatch. cRider_setControlState is defined with one param, but its body
// forwards $5 to cRiderHandler__setControlState.

/**
 * Starts an uber grind when a grind button is held and an uber is available, else plays the deny sound.
 *
 * With mUberTimer > 0 and mUberFlags bit 1 set it stores @p id as the uber grind control's CurrentGrind
 * (handler + 0x394) and switches to CS_UberGrind. A refused id plays cSSXAudio_UberRailDeny() once per new
 * press; PrevGrindHeld remembers the id.
 *
 * @param id  the grind held this frame (kNoGrind for none; On Tour grindHeld)
 * @return true when the uber grind started, otherwise false
 */
bool cRailslideControl::checkForUberGrind(int id)
{
    if (id != kNoGrind)
    {
        cRider* rider = this;
        if (rider->mUberTimer > 0.0f && ((rider->mUberFlags >> 1) & 1))
        {
            rider->mRiderHandler->CurrentGrind = id;
            setControlState(CS_UberGrind);
            return true;
        }
        if (id != PrevGrindHeld)
        {
            cAudioInterface_bxAudio()->UberRailDeny(this);
        }
    }
    PrevGrindHeld = id;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_playGainFocusAnim);
#ifdef SKIP_ASM
/**
 * Plays the anim for getting onto a rail in the current rail stance.
 *
 * kRSM_BS plays kAID_RSBSBalance, kRSM_FS kAID_RSFSBalance, any other kAID_RSBalance; with @p alt set the variants
 * kAID_RSBSLandNormal, kAID_RSFSLandNormal and kAID_RSLandNormal. cRider_checkRailBoardCollisions passes 1 when the
 * rider lands on the rail from natural air or spin control.
 *
 * @param alt  nonzero for the landing variants (On Tour isLanding)
 */
void cRailslideControl::playGainFocusAnim(bool alt)
{
    cRider* rider = this;
    int railStyle = rider->RailslideMode;
    if (railStyle == kRSM_BS)
    {
        if (alt)
            rider->mRiderAnim->play(kAID_RSBSLandNormal, false, -1.0f);
        else
            rider->mRiderAnim->play(kAID_RSBSBalance, false, -1.0f);
    }
    else if (railStyle == kRSM_FS)
    {
        if (alt)
            rider->mRiderAnim->play(kAID_RSFSLandNormal, false, -1.0f);
        else
            rider->mRiderAnim->play(kAID_RSFSBalance, false, -1.0f);
    }
    else
    {
        if (alt)
            rider->mRiderAnim->play(kAID_RSLandNormal, false, -1.0f);
        else
            rider->mRiderAnim->play(kAID_RSBalance, false, -1.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_checkAirMotion);
#ifdef SKIP_ASM
// PORT: prototype mismatch. cRider_setControlState is defined with one param, but its body
// forwards $5 to cRiderHandler__setControlState.

/**
 * Hands control to the air states when the rider has come off the rail into the air.
 *
 * Waits while a rail spin anim (kANCAT_RailSpin) has not reached its event 0, then leaves the rail stance
 * (cRider_undoRailslideModeOrientation) and switches to CS_Spin when the rail spin input (word 1 bits 0-5) is nonzero,
 * else to CS_NaturalAir.
 *
 * @param cmd  the rail slide command (On Tour tRailslideCmd)
 * @return true when the control state was changed, false when not in the air or still waiting
 */
bool cRailslideControl::checkAirMotion(const tRailslideCmd& cmd)
{
    if (getMotionState() != MS_Air)
    {
        return false;
    }
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_RailSpin)
    {
        if (!mRiderAnim->getCurrentAnimSequence(2)->Events.isSet1(0))
        {
            return false;
        }
    }
    undoRailslideModeOrientation();
    if (cmd.RailSpin * (1.0f / 31.0f) != 0.0f)
    {
        setControlState(CS_Spin);
    }
    else
    {
        setControlState(CS_NaturalAir);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the rail slide state to a replay frame.
 *
 * Writes the 8 bytes at offset 0 (RSpinAngle, PrevGrindHeld) through the frame's write virtual (slot 1).
 *
 * @param obj  replay frame to write to (On Tour cReplayFramePtr*)
 */
void cRailslideControl::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cRailslideControlState*>(this), 0x8);
}
#endif

//100%
INCLUDE_ASM("ai/control/railslidecontrol", cRailslideControl_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores the rail slide state from a replay frame.
 *
 * Reads the 8 bytes at offset 0 (RSpinAngle, PrevGrindHeld) through the frame's read virtual (slot 2).
 *
 * @param obj  replay frame to read from (On Tour cReplayFramePtr*)
 */
void cRailslideControl::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cRailslideControlState*>(this), 0x8);
}
#endif
