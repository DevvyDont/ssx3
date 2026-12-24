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
#include "bx/math3d.h"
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
#include "ai/control/prewindcontrol.h"
#include "bx/cubicspline.h"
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

extern t4VectorInit t4vect_Origin_12BE20 __asm__("t4vect_Origin");
extern t4VectorInit t4vect_ZAxis_12BE20 __asm__("t4vect_ZAxis");
static inline t4VectorInit AxisAngle_12BE20(const t4VectorInit& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return t4VectorInit(s * axis.x, s * axis.y, s * axis.z, c);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_gainFocus);
#ifdef SKIP_ASM
extern "C" void cPrewindControl_playFromTable(cPrewindControl*, int (*)[5]);

/**
 * Enters the prewind control: resets the animation-turn target and plays the prewind clip for the current
 * input.
 *
 * Sets the animation-turn channel (rider + 0x1FC) to target 0 at rate 1/30, then calls
 * cPrewindControl_playFromTable() with the prewind table kAnimPrewindTable (semantics 245-267).
 */
void cPrewindControl::gainFocus()
{
    cRider* rider = this;
    rider->mSlewed[1].rate = 1.0f / 30.0f;
    rider->mSlewed[1].target = 0.0f;
    playFromTable(kAnimPrewindTable);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_loseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when the prewind control loses focus.
 */
void cPrewindControl::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_update);
#ifdef SKIP_ASM
void cRider_verifyRailslideModeDEBUG_view(void* rider) __asm__("cRider_verifyRailslideModeDEBUG");


static inline float aiClamp_12E9B8(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Updates the prewind (charged jump) control: winds up while jump is held and takes off into the air control
 * on release.
 *
 * The finish, reset (ResetPath) and rail-attach checks may end the tick. On release (JumpHeld, bit 13, clear) it snaps
 * the prewind pair to pi/4 steps (cRider_snapAxisIncrement), resets the orientation offset for rail styles kRSM_FS /
 * kRSM_BS, plays the release clip from kAnimIntoAirTable, clears the rail style, takes off unless airborne
 * (cRider_applyJumpPop with the crouch value, MS_Air, cSSXAudio_Lift), zeroes the turn, crouch and brake targets and
 * requests CS_Spin.
 *
 * While held: boost from BoostHeld and a full crouch target. A kANCAT_Land clip sets the turn (PrewindTurn) or rail
 * balance (word 1, clamped to +-0.5) and zeroes the prewind targets; kAID_ChangeFakie zeroes the turn and prewind
 * targets. Else, with no rail style and no spin, cRider_isChangeFakieGround may start a reverse turn
 * (kAID_ChangeFakie). Otherwise PrewindSpin and PrewindFlip (bits 15-20, 21-26), snapped to -1, 0 or 1, become the
 * targets of the prewind channels (rider + 0x2A4, + 0x2B0), the turn or rail balance is set, and the prewind clip is
 * picked from kAnimPrewindTable.
 *
 * @param in  the command words (On Tour tPrewindCmd)
 */
void cPrewindControl::update(const tPrewindCmd& in)
{
    if (checkForFinishLine())
        return;
    if (checkForReset((*(int*)&in >> 12) & 1, eAR_None))
        return;
    if (checkRailBoardCollisions())
        return;
    int w = *(int*)&in;
    if ((w & 0x2000) == 0)
    {
        cRider* rider0 = this;
        rider0->snapAxisIncrement(*(float*)&rider0->mSlewed[16], *(float*)&rider0->mSlewed[15], deg2rad(45.0f), 0.2f);
        cRider* rider = this;
        if (rider->RailslideMode == kRSM_FS || rider->RailslideMode == kRSM_BS)
        {
            float fakieAngle = 0.0f;
            cRiderAnim* anim = (cRiderAnim*)rider->mRiderAnim;
            anim->OrientationOffset.P = t4vect_Origin_12BE20;
            anim->OrientationOffset.Q = AxisAngle_12BE20(t4vect_ZAxis_12BE20, -fakieAngle);
        }
        playFromTable(kAnimIntoAirTable);
        RailslideMode = kRSM_None;
        cRider_verifyRailslideModeDEBUG_view(static_cast<cRider*>(this));
        if (getMotionState() != MS_Air)
        {
            applyJumpPop(mSlewed[4].cur);
            setMotionState(MS_Air);
            cSSXAudio_Lift(gSSXAudio, static_cast<cRider*>(this));
        }
        float z = 0.0f;
        setupLean(z);
        setupCrouchBrake(z, z);
        setControlState(CS_Spin);
        return;
    }
    setupBoostWarp((w >> 14) & 1, false);
    float zero = 0.0f;
    setupCrouchBrake(1.0f, zero);
    float sx = aiClamp_12E9B8(in.PrewindTurn * (1.0f / 31.0f), -0.5f, 0.5f);
    float sy = aiClamp_12E9B8(in.RailBalance * (1.0f / 31.0f), -0.5f, 0.5f);
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Land)
    {
        cRider* rider = this;
        if (rider->RailslideMode == kRSM_None)
            rider->setupLean(sx);
        else
            rider->setupRailBalance(sy);
        cRider* rider1 = this;
        rider1->mSlewed[15].target = 0.0f;
        rider1->mSlewed[15].rate = 0.08333379f;
        cRider* rider2 = this;
        rider2->mSlewed[16].rate = 0.08333379f;
        rider2->mSlewed[16].target = 0.0f;
        return;
    }
    if (mRiderAnim->getCurrentAnimID(2) == kAID_ChangeFakie)
    {
        setupLean(zero);
        cRider* rider1 = this;
        rider1->mSlewed[15].target = zero;
        rider1->mSlewed[15].rate = 0.08333379f;
        cRider* rider2 = this;
        rider2->mSlewed[16].target = zero;
        rider2->mSlewed[16].rate = 0.08333379f;
        return;
    }
    cRider* rider = this;
    if (rider->RailslideMode == kRSM_None && rider->mSpinRate == zero && cRider_isChangeFakieGround((char*)rider))
    {
        mRiderAnim->play(kAID_ChangeFakie, false, -1.0f);
        return;
    }
    float rate = 5.00009f;
    if (RailslideMode == 0)
        rate = 5.000027f;
    float tx = in.PrewindSpin * (1.0f / 31.0f);
    float ty = in.PrewindFlip * (1.0f / 31.0f);
    if (tx < -0.2f)
        tx = -1.0f;
    else if (tx > 0.2f)
        tx = 1.0f;
    else
        tx = 0.0f;
    if (ty < -0.2f)
        ty = -1.0f;
    else if (ty > 0.2f)
        ty = 1.0f;
    else
        ty = 0.0f;
    float ux = tx;
    float uy = ty;
    cRider* rider3 = this;
    float spinDelta = ux - rider3->mSlewed[15].cur;
    rider3->mSlewed[15].target = ux;
    rider3->mSlewed[15].rate = rate * AbsF(spinDelta) * (1.0f / 60.0f);
    cRider* rider4 = this;
    rider4->mSlewed[16].target = uy;
    rider4->mSlewed[16].rate = rate * AbsF(uy - rider4->mSlewed[16].cur) * (1.0f / 60.0f);
    cRider* rider5 = this;
    if (rider5->RailslideMode == 0)
        rider5->setupLean(sx);
    else
        rider5->setupRailBalance(sy);
    playFromTable(kAnimPrewindTable);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_playFromTable);
#ifdef SKIP_ASM
static inline float aiAtan2_12EE30(float y, float x)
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
 * Plays the prewind or release clip for the prewind input's direction from a table of semantics.
 *
 * The row comes from the prewind spin and flip values (the rider's mSlewed[15] and [16]): row 0 when both are 0, else
 * rows 1-8 by atan2(-flip, spin) in pi/4 sectors (spin negated when IsRidingFakie); the column is the rail style
 * (RailslideMode). The clip plays on the main channel (blend -1) only if it is not already playing.
 *
 * @param tbl  semantic table of 9 rows of 5 (kAnimPrewindTable prewinds or kAnimIntoAirTable releases)
 */
void cPrewindControl::playFromTable(int (*tbl)[5])
{
    cRider* obj = this;
    float x = obj->mSlewed[15].cur;
    float y = obj->mSlewed[16].cur;
    float ax = AbsF(x);
    float ay = AbsF(y);
    float mag = (ay < ax) ? ax : ay;
    float angle;
    if (obj->IsRidingFakie)
        angle = aiAtan2_12EE30(-y, -x);
    else
        angle = aiAtan2_12EE30(-y, x);
    int cur = mRiderAnim->getCurrentAnimID(2);
    int anim;
    if (mag == 0.0f)
        anim = tbl[0][RailslideMode];
    else if (AbsF(angle) > deg2rad(157.5f))
        anim = tbl[1][RailslideMode];
    else if (angle > deg2rad(112.5f))
        anim = tbl[2][RailslideMode];
    else if (angle > deg2rad(67.5f))
        anim = tbl[3][RailslideMode];
    else if (angle > deg2rad(22.5f))
        anim = tbl[4][RailslideMode];
    else if (angle < -deg2rad(112.5f))
        anim = tbl[5][RailslideMode];
    else if (angle < -deg2rad(67.5f))
        anim = tbl[6][RailslideMode];
    else if (angle < -deg2rad(22.5f))
        anim = tbl[7][RailslideMode];
    else
        anim = tbl[8][RailslideMode];
    if (anim != cur)
        mRiderAnim->play(anim, false, -1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/control/prewindcontrol", cPrewindControl_getFlipSpinInputAng);
#ifdef SKIP_ASM
static inline float aiAtan2_12F118(float y, float x)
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
 * Returns the direction of the prewind input, the angle of (spin, flip), or reports that there is none.
 *
 * Reads the prewind spin and flip values (rider + 0x2A4, + 0x2B0) with a 0.1 dead zone. Called by the trick
 * scoring (cRiderMetrix_updateStaticHUD).
 *
 * @param out  set to 1 when both values are inside the dead zone, else 0 (On Tour bool& isNull)
 * @return atan2(flip, spin) in radians, or 0 when there is no input
 */
float cPrewindControl::getFlipSpinInputAng(int* out)
{
    cRider* obj = static_cast<cRider*>(this);
    float y = obj->mSlewed[16].cur;
    float x = obj->mSlewed[15].cur;
    if (AbsF(y) < 0.1f) y = 0.0f;
    if (AbsF(x) < 0.1f) x = 0.0f;
    int isNull = 0;
    if (y == 0.0f && x == 0.0f) isNull = 1;
    *out = isNull;
    if (isNull) return 0.0f;
    return aiAtan2_12F118(y, x);
}
#endif
