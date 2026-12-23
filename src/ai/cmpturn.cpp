#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "intersect/bxnash.h"
#include "animation/rideranimbase.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "fe/ferider.h"
#include "animation/animmodel.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "camera/trigger/cameratriggerman.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "replay/bxreplayframe.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "intersect/riderspheretree.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calcTilt);
#ifdef SKIP_ASM

/**
 * Returns how steeply a direction runs along the computer rider's slope, scaled by its accuracy setting.
 *
 * Takes the rider (the cRider virtual base), removes from @p direction its component along the rider's side
 * axis (mMatrix row 0), normalizes the rest and returns the negated dot product with the rider's up axis (mMatrix row
 * 2). When mAccuracy is not 1.0 the result is multiplied by 0.12667641 and by that value. Nothing in the build
 * references it.
 *
 * @param direction  the direction to measure
 * @return the slope value
 */
float cComputer::calcTilt(const t4Vector* direction)
{
    cRider* rider = this;
    t4Vector riderSide = rider->mMatrix.row[0];
    t4Vector riderUp = *(&rider->mMatrix.row[2]);
    t4Vector planarDir = Vec4SubNoClobber(*direction, Vec4ScaleNoClobber(riderSide, Vec4Dot(*direction, riderSide)));
    float slope = -Vec4Dot(Vec4Normalize(planarDir), riderUp);
    float accuracy = mAccuracy;
    if (accuracy == 1.0f)
        return slope;
    return slope * 0.12667641043663025f * accuracy;
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calcTurn);
#ifdef SKIP_ASM

extern t4Vector t4vect_ZAxis_v0348 __asm__("t4vect_ZAxis");
extern "C" float func_0031C228(float);

static inline float Atan2_0348(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707963705062866f;
        return -1.5707963705062866f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            r += 3.1415927410125732f;
        else
            r -= 3.1415927410125732f;
    }
    return r;
}

/**
 * Returns the steering amount that turns the computer rider towards a point.
 *
 * The up axis is the rider's mMatrix row 2 (t4vect_ZAxis when its z is not positive), the forward axis is the rider's
 * velocity (cBeing::getVelocity) and the side axis is their cross product. The direction from the rider's position
 * (cBeing::getPosition) to @p target is flattened (z = 0), normalized, made perpendicular to the up axis and normalized
 * again; its angle is atan2 of its side and forward parts (func_0031C228 for the arctangent). The result is |angle| *
 * 6.2897024: 0 below 0.02, at most 0.98, with the angle's sign. The cruise routines multiply it by 31 for the command's
 * turn field.
 *
 * @param target  the point to steer towards
 * @return the turn amount, -0.98 to 0.98
 */
float cComputer::calcTurn(t4Vector* target)
{
    t4Vector up = *(&mMatrix.row[2]);
    if (up.z <= 0.0f)
        up = t4vect_ZAxis_v0348;
    t4Vector fwd = *getVelocity();
    t4Vector side = Vec3Cross(fwd, up);
    t4Vector toTarget = Vec4Sub(*target, *getPosition());
    toTarget.z = 0.0f;
    toTarget = Vec4Normalize(toTarget);
    toTarget = Vec4Normalize(Vec4Sub(toTarget, Vec4Scale(up, Vec4Dot(toTarget, up))));
    float x = Vec4Dot(toTarget, fwd);
    float y = Vec4Dot(toTarget, side);
    float turnAngle = Atan2_0348(y, x);
    float turnAmount = AbsF(turnAngle) * 6.289702415466309f;
    if (turnAmount < 0.019999999552965164f) {
        turnAmount = 0.0f;
    } else {
        if (turnAmount > 0.9800000190734863f)
            turnAmount = 0.9800000190734863f;
        if (turnAngle < 0.0f)
            turnAmount = -turnAmount;
    }
    return turnAmount;
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calculateTargetPos);
#ifdef SKIP_ASM
/**
 * Returns the point the computer rider steers towards.
 *
 * Takes the rider (the cRider virtual base) and returns its AimTargetPos plus a tenth of the vector from its
 * mPosition to its PathPos. The
 * cruise routines hand it to cComputer_calcTurn for the turn amount.
 *
 * @return the target point
 */
t4Vector cComputer::calculateTargetPos()
{
    t4Vector toTarget = Vec4SubNoClobber(PathPos,
                                         mPosition);
    toTarget = Vec4Scale(toTarget, 0.1f);
    return Vec4AddNoClobber(AimTargetPos, toTarget);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_followPathCruise);
#ifdef SKIP_ASM

// EA's cruise logic table ([O] cComputer::mCruiseLogic, member-function pointers like cruiseLogic).
#if RETAIL_VTABLES
extern "C" cComputer::tCruiseLogicFn cComputer_mCruiseLogic[4];
#else
// The retail table holds g++ 2.95 member pointers ({delta, index, pfn}: tComputerCruiseLogic); a host member pointer
// has its compiler's layout, so the host builds the table from the four functions instead of taking the retail data.
extern "C" cComputer::tCruiseLogicFn cComputer_mCruiseLogic[4] = {
    &cComputer::jumpSetupCruise, &cComputer::followPathCruise, &cComputer::avoidTargetCruise,
    &cComputer::attackTargetCruise,
};
#endif /* RETAIL_VTABLES */

extern "C" float cComputer_calcTurn_0680(void*, t4Vector*) __asm__("cComputer_calcTurn");
extern "C" int cComputer_checkForSpeedZone_0680(void*, float*, int*) __asm__("cComputer_checkForSpeedZone");
extern "C" int cComputer_checkForBoardPress_0680(void*, int*) __asm__("cComputer_checkForBoardPress");
extern "C" void cComputer_setupRecklessCrouch_0680(void*, void*) __asm__("cComputer_setupRecklessCrouch");
extern "C" void cComputer_setupCrouch_0680(void*, void*) __asm__("cComputer_setupCrouch");
extern "C" int cComputer_checkForJumpEvent_0680(char* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6) __asm__("cComputer_checkForJumpEvent");
extern "C" int cComputer_checkForTargets_0680(char* self, int* out) __asm__("cComputer_checkForTargets");

/**
 * Fills a cruise command that follows the path, and switches the computer rider's cruise logic when needed.
 *
 * Sets the command's CruiseTurn from cComputer_calcTurn towards cComputer_calculateTargetPos's point (times 31). Then,
 * in order: - cComputer_checkForSpeedZone (speed in mDesiredSpeed, zone flag): more than 138.9 over that speed sets
 * CruiseBrake to 31 when in the zone; more than 138.9 under it crouches (cComputer_setupRecklessCrouch in the zone,
 * else cComputer_setupCrouch). - otherwise cComputer_checkForBoardPress (direction flag): fills BoardPress, the
 * opposite way for the first 60 ticks (counter mBoardPressTimer, then -1) and the given way after that. - otherwise
 * clears mBoardPressTimer, sets BoostHeld when the rider's BoostPowerBar is at least 0.9, its mUberTimer is positive
 * and mRiderDifficulty is over 50, and crouches. Last, a jump event (cComputer_checkForJumpEvent) clears mTargetID and
 * selects cruise entry 0; a target found by cComputer_checkForTargets selects entry 3 when attacking, or entry 2 when
 * that rider is not human (cBeing::isHuman). The entry's pointer-to-member goes to cruiseLogic and its index to
 * mCruiseLogicID. This function is entry 1 of the table cComputer_mCruiseLogic.
 *
 * @param cruiseCmd  the cruise command to fill
 */
void cComputer::followPathCruise(tCruiseCmd* cruiseCmd)
{
    t4Vector targetPos = calculateTargetPos();
    int x;
    int y;
    int below, toPipe, toRail, isSpin, isFlip;
    int z;
    cruiseCmd->CruiseTurn = (int)(cComputer_calcTurn_0680(this, &targetPos) * 31.0f);
    if (cComputer_checkForSpeedZone_0680(this, &mDesiredSpeed, &x)) {
        float sp = mDesiredSpeed;
        float len = Vec4Length(mVelocity);
        if (sp + 138.88890075683594f < len) {
            if (x)
                cruiseCmd->CruiseBrake = 0x1F;
        } else if (len < sp - 138.88890075683594f) {
            if (x)
                cComputer_setupRecklessCrouch_0680(this, cruiseCmd);
            else
                cComputer_setupCrouch_0680(this, cruiseCmd);
        }
    } else if (cComputer_checkForBoardPress_0680(this, &y)) {
        float turnSign = 1.0f;
        if (y)
            turnSign = -1.0f;
        int steerTimer = mBoardPressTimer;
        if (steerTimer == 0) {
            cruiseCmd->BoardPress = (int)(-turnSign * 31.0f);
            mBoardPressTimer = 60;
        } else if (steerTimer > 0) {
            mBoardPressTimer = steerTimer - 1;
            if (steerTimer - 1 <= 0)
                mBoardPressTimer = -1;
            cruiseCmd->BoardPress = (int)(-turnSign * 31.0f);
        } else {
            cruiseCmd->BoardPress = (int)(turnSign * 31.0f);
        }
    } else {
        mBoardPressTimer = 0;
        cRider* rider = this;
        if (rider->BoostPowerBar >= 0.8999999761581421f && rider->mUberTimer > 0.0f && mRiderDifficulty > 50.0f)
            cruiseCmd->BoostHeld = 1;
        cComputer_setupCrouch_0680(this, cruiseCmd);
    }
    // Retail reaches mDesiredSpeed and mTargetID below through the cComputerState base at +0xDF0.
    cComputerState* state = (cComputerState*)&mDesiredSpeed;
    z = 0;
    if (cComputer_checkForJumpEvent_0680((char*)this, &state->mDesiredSpeed, &below, &toPipe, &toRail, &isSpin,
            &isFlip)) {
        mTargetID = -1;
        cruiseLogic = cComputer_mCruiseLogic[0];
        mCruiseLogicID = 0;
    } else if (cComputer_checkForTargets_0680((char*)this, &z)) {
        if (z) {
            cruiseLogic = cComputer_mCruiseLogic[3];
            mCruiseLogicID = 3;
        } else if (!SSXApp->Game->AI->Riders[state->mTargetID]->isHuman()) {
            cruiseLogic = cComputer_mCruiseLogic[2];
            mCruiseLogicID = 2;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_jumpSetupCruise);
#ifdef SKIP_ASM

extern "C" int cComputer_checkForJumpEvent(cComputer* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6);
extern "C" void cComputer_setupPrewindState_09E0(char*, int, int, int, int) __asm__("cComputer_setupPrewindState");
extern "C" float cComputer_calcTurn_09E0(void*, t4Vector*) __asm__("cComputer_calcTurn");
extern "C" void cComputer_followPathCruise(void*, void*);
extern "C" void cComputer_setupRecklessCrouch(cComputer*, void*);

/**
 * Cruise logic 0: lines the computer rider up for the jump ahead and starts the prewind once it gets there.
 *
 * Without a jump event ahead (checkForJumpEvent(), which also sets mDesiredSpeed to the approach speed) it
 * switches to followPathCruise (logic 1, cComputer_followPathCruise) and runs it. Otherwise it steers at the path target
 * (CruiseTurn). At the jump start, within 10000 of its path (PathDistXY) and with the turn under 1 (always:
 * calcTurn caps it at 0.98) it calls setupPrewindState() and sets JumpPressed and JumpHeld; else it
 * crouches recklessly when 5 km/h too slow, or sets CruiseBrake to 31 when 5 km/h too fast.
 *
 * @param cmd  the cruise command being built (On Tour tCruiseCmd)
 */
void cComputer::jumpSetupCruise(tCruiseCmd* cmd)
{
    int below, toPipe, toRail, isSpin, isFlip;
    if (!checkForJumpEvent((float*)(&mDesiredSpeed), &below, &toPipe, &toRail, &isSpin, &isFlip)) {
        cruiseLogic = cComputer_mCruiseLogic[1];
        mCruiseLogicID = 1;
        cComputer_followPathCruise(((char*)this), cmd);
        return;
    }
    t4Vector targetPos = calculateTargetPos();
    float steer = cComputer_calcTurn_09E0(((char*)this), &targetPos);
    cmd->CruiseTurn = (int)(steer * 31.0f);
    cRider* rider = this;
    float len = Vec4Length(*(&rider->mVelocity));
    if (below && rider->PathDistXY < 10000.0f && AbsF(steer) < 1.0f) {
        cComputer_setupPrewindState_09E0(((char*)this), isSpin, isFlip, toRail, toPipe);
        cmd->JumpPressed = 1;
        cmd->JumpHeld = 1;
        return;
    }
    float sp = mDesiredSpeed;
    if (len < sp - 138.88890075683594f) {
        setupRecklessCrouch(cmd);
        return;
    }
    if (sp + 138.88890075683594f < len)
        cmd->CruiseBrake = 0x1F;
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_attackTargetCruise);
#ifdef SKIP_ASM

// cComputer from mDesiredSpeed on, the way retail reads mTargetID (0x80 past &mDesiredSpeed; probably EA's
// cComputerState base, which the flat ai/computer.h does not model).
extern "C" float cComputer_calcTurn_0B90(void*, t4Vector*) __asm__("cComputer_calcTurn");
extern "C" void cComputer_setupRecklessCrouch_0B90(void*, void*) __asm__("cComputer_setupRecklessCrouch");
extern "C" void cComputer_setupCrouch_0B90(void*, void*) __asm__("cComputer_setupCrouch");
extern "C" int cComputer_checkForJumpEvent_0B90(char* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6) __asm__("cComputer_checkForJumpEvent");
extern "C" int cComputer_checkForTargets_0B90(char* self, int* out) __asm__("cComputer_checkForTargets");
extern "C" float func_0031C228(float);
extern "C" void cRider_checkAIPathSwitch(void*, int);

static inline float Floor_0B90(float x)
{
    float t = TruncF(x);
    if (x < t)
        t -= 1.0f;
    return t;
}

static inline sRiderPair* Rec_0B90(cComputer* self)
{
    return &self->mRelations[self->mTargetID];
}

/**
 * Cruise logic 3: chases the target rider (mTargetID), crouching to catch up and braking to stay with it.
 *
 * With the target more than 90 degrees off its heading it follows the path and brakes (CruiseBrake) when the target
 * is over 200 away and slower. Otherwise it steers at a point 300 ahead of the
 * target along its velocity: within 15 degrees it crouches recklessly, within 50 it crouches, beyond that it
 * crouches when slower and brakes when faster. It then switches to jumpSetupCruise (dropping the target) at a
 * jump event, to followPathCruise when checkForTargets() finds none, or to avoidTargetCruise for a new target
 * it should not attack that is not human.
 *
 * @param cmd  the cruise command being built (On Tour tCruiseCmd)
 */
void cComputer::attackTargetCruise(tCruiseCmd* cmd)
{
    int below, toPipe, toRail, isSpin, isFlip;
    int z;
    sRiderPair* rec = Rec_0B90(this);
    cAI* list = SSXApp->Game->AI;
    cComputerState* ctl = (cComputerState*)(&mDesiredSpeed);
    cRider* tgt = list->Riders[ctl->mTargetID];
    float diff = rec->mAngle - PathHeading;
    float ang = diff - Floor_0B90(diff * 0.15915493667125702f + 0.5f) * 6.2831854820251465f;
    float mySpd = Vec4Length(*(&mVelocity));
    float absAng = AbsF(ang);
    // Angle thresholds: 90, 50 and 15 degrees in radians.
    float behindAng = 1.5707964897155762f;
    float wideAng = 0.8726646900177002f;
    float narrowAng = 0.2617994248867035f;
    float hisSpd = Vec4Length(*tgt->getVelocity());
    float steer;
    if (absAng > behindAng) {
        t4Vector pathPos = calculateTargetPos();
        steer = cComputer_calcTurn_0B90(((char*)this), &pathPos);
        if (Rec_0B90(this)->mDistance > 200.0f && hisSpd < mySpd)
            cmd->CruiseBrake = 0x1F;
    } else {
        t4Vector tgtDir = Vec4NormalizeNoClobber(*tgt->getVelocity());
        t4Vector aimPos = Vec4AddNoClobber(*tgt->getPosition(), Vec4ScaleNoClobber(tgtDir, 300.0f));
        if (absAng < wideAng) {
            if (absAng < narrowAng)
                cComputer_setupRecklessCrouch_0B90(((char*)this), cmd);
            else
                cComputer_setupCrouch_0B90(((char*)this), cmd);
        } else if (mySpd < hisSpd) {
            cComputer_setupCrouch_0B90(((char*)this), cmd);
        } else if (hisSpd < mySpd) {
            cmd->CruiseBrake = 0x1F;
        }
        steer = cComputer_calcTurn_0B90(((char*)this), &aimPos);
    }
    cmd->CruiseTurn = (int)(steer * 31.0f);
    z = 1;
    ctl = (cComputerState*)(&mDesiredSpeed);
    if (cComputer_checkForJumpEvent_0B90(((char*)this), &ctl->mDesiredSpeed, &below, &toPipe, &toRail, &isSpin,
            &isFlip)) {
        mTargetID = -1;
        cruiseLogic = cComputer_mCruiseLogic[0];
        mCruiseLogicID = 0;
    } else if (!cComputer_checkForTargets_0B90(((char*)this), &z)) {
        cruiseLogic = cComputer_mCruiseLogic[1];
        mCruiseLogicID = 1;
    } else if (!z && !list->Riders[ctl->mTargetID]->isHuman()) {
        cruiseLogic = cComputer_mCruiseLogic[2];
        mCruiseLogicID = 2;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_avoidTargetCruise);
#ifdef SKIP_ASM

// cComputer from mDesiredSpeed on, the way retail reads mTargetID (0x80 past &mDesiredSpeed; probably EA's
// cComputerState base, which the flat ai/computer.h does not model).
extern "C" float cComputer_calcTurn_0F88(void*, t4Vector*) __asm__("cComputer_calcTurn");
extern "C" void cComputer_setupRecklessCrouch_0F88(void*, void*) __asm__("cComputer_setupRecklessCrouch");
extern "C" void cComputer_setupCrouch_0F88(void*, void*) __asm__("cComputer_setupCrouch");
extern "C" int cComputer_checkForJumpEvent_0F88(char* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6) __asm__("cComputer_checkForJumpEvent");
extern "C" int cComputer_checkForTargets_0F88(char* self, int* out) __asm__("cComputer_checkForTargets");
extern "C" float func_0031C228(float);
extern "C" void cRider_checkAIPathSwitch(void*, int);

static inline float Floor_0F88(float x)
{
    float t = TruncF(x);
    if (x < t)
        t -= 1.0f;
    return t;
}

static inline sRiderPair* Rec_0F88(cComputer* self)
{
    return &self->mRelations[self->mTargetID];
}

/**
 * Cruise logic 2: keeps the computer rider out of the target rider's way (mTargetID) while following the
 * path.
 *
 * With the target more than 90 degrees off its heading it follows the path and crouches, recklessly when
 * slower than the target. Otherwise, when the target is outside atan(150 / distance) of the heading or not
 * slower, it follows the path and crouches. When it is in the way and slower, a computer target gets the same
 * (after re-picking the route with cRider_checkAIPathSwitch if they share a path), while a human target leaves the
 * steering at 0. It then switches to jumpSetupCruise at a jump event, to followPathCruise with no target, or
 * to attackTargetCruise when checkForTargets() picks a target to attack.
 *
 * @param cmd  the cruise command being built (On Tour tCruiseCmd)
 */
void cComputer::avoidTargetCruise(tCruiseCmd* cmd)
{
    int below, toPipe, toRail, isSpin, isFlip;
    int z;
    cComputerState* ctl = (cComputerState*)(&mDesiredSpeed);
    sRiderPair* rec = Rec_0F88(this);
    cRider* tgt = SSXApp->Game->AI->Riders[ctl->mTargetID];
    float diff = rec->mAngle - PathHeading;
    float ang = diff - Floor_0F88(diff * 0.15915493667125702f + 0.5f) * 6.2831854820251465f;
    float mySpd = Vec4Length(*(&mVelocity));
    float hisSpd = Vec4Length(*tgt->getVelocity());
    float steer = 0.0f;
    if (AbsF(ang) > 1.5707964897155762f) {
        t4Vector targetPos = calculateTargetPos();
        steer = cComputer_calcTurn_0F88(((char*)this), &targetPos);
        if (mySpd < hisSpd)
            cComputer_setupRecklessCrouch_0F88(((char*)this), cmd);
        else
            cComputer_setupCrouch_0F88(((char*)this), cmd);
    } else {
        float targetDist = Rec_0F88(this)->mDistance;
        float lim;
        if (targetDist == 0.0f) {
            lim = 1.5707963705062866f;
        } else {
            lim = func_0031C228(150.0f / targetDist);
            if (targetDist < 0.0f)
                lim += 3.1415927410125732f;
        }
        if (AbsF(ang) > lim || mySpd <= hisSpd) {
            t4Vector targetPos = calculateTargetPos();
            steer = cComputer_calcTurn_0F88(((char*)this), &targetPos);
            cComputer_setupCrouch_0F88(((char*)this), cmd);
        } else if (tgt->isComputer()) {
            if (tgt->AIPath == AIPath)
                cRider_checkAIPathSwitch((char*)static_cast<cRider*>(this), 0);
            t4Vector targetPos = calculateTargetPos();
            steer = cComputer_calcTurn_0F88(((char*)this), &targetPos);
            cComputer_setupCrouch_0F88(((char*)this), cmd);
        }
    }
    cmd->CruiseTurn = (int)(steer * 31.0f);
    z = 0;
    if (cComputer_checkForJumpEvent_0F88(((char*)this), (float*)(&mDesiredSpeed), &below, &toPipe, &toRail, &isSpin,
            &isFlip)) {
        mTargetID = -1;
        cruiseLogic = cComputer_mCruiseLogic[0];
        mCruiseLogicID = 0;
    } else if (!cComputer_checkForTargets_0F88(((char*)this), &z)) {
        cruiseLogic = cComputer_mCruiseLogic[1];
        mCruiseLogicID = 1;
    } else if (z) {
        cruiseLogic = cComputer_mCruiseLogic[3];
        mCruiseLogicID = 3;
    }
}
#endif
