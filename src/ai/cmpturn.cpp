#include "common.h"
#include "eefpu.h"
#include "units.h"
#include "vu0.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"

// How a computer rider steers on the ground. mCruiseLogic picks one of the four cruise logics a tick; each fills the
// cruise command and hands over to another when a jump comes up or a target comes or goes.

const float kAIMinTurnPercent = 0.02f;
const float kAIMaxTurnPercent = 0.98f;
const float kAIJumpSpeedDelta = 5.0f * kKphInCps;

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calcTilt);
#ifdef SKIP_ASM
/** How steeply a direction runs along the rider's slope. Nothing calls it. */
float cComputer::calcTilt(const t4Vector& norm)
{
    t4Vector side = getSide();
    t4Vector up = getUp();
    t4Vector uNorm = Vec4SubNoClobber(norm, Vec4ScaleNoClobber(side, Vec4Dot(norm, side)));
    float tilt = -Vec4Dot(Vec4Normalize(uNorm), up);
    if (mAccuracy == 1.0f)
        return tilt;
    return tilt * 0.12667641f * mAccuracy;
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calcTurn);
#ifdef SKIP_ASM
/** The steering, -0.98 to 0.98, that turns the rider towards a point; full lock is reached some 9 degrees off it. */
float cComputer::calcTurn(const t4Vector& desiredPos)
{
    t4Vector up = getUp();
    if (up.z <= 0.0f)
        up = t4vect_ZAxis;
    t4Vector front = *getVelocity();
    t4Vector side = Vec3Cross(front, up);
    t4Vector uIdeal = Vec4Sub(desiredPos, *getPosition());
    uIdeal.z = 0.0f;
    uIdeal = Vec4Normalize(uIdeal);
    uIdeal = Vec4Normalize(Vec4Sub(uIdeal, Vec4Scale(up, Vec4Dot(uIdeal, up))));
    float frontDot = Vec4Dot(uIdeal, front);
    float sideDot = Vec4Dot(uIdeal, side);
    float idealHeadingDel = ATan2F(sideDot, frontDot);
    float turn = AbsF(idealHeadingDel) * 6.2897024f;
    if (turn < kAIMinTurnPercent) {
        turn = 0.0f;
    } else {
        if (turn > kAIMaxTurnPercent)
            turn = kAIMaxTurnPercent;
        if (idealHeadingDel < 0.0f)
            turn = -turn;
    }
    return turn;
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_calculateTargetPos);
#ifdef SKIP_ASM
/** The point ahead on the path, moved by a tenth of the way the rider is off the path. */
t4Vector cComputer::calculateTargetPos()
{
    t4Vector OffPathDifference = Vec4SubNoClobber(PathPos, mPosition);
    OffPathDifference = Vec4Scale(OffPathDifference, 0.1f);
    return Vec4AddNoClobber(AimTargetPos, OffPathDifference);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_followPathCruise);
#ifdef SKIP_ASM
#ifdef HOST
// The PS2 keeps retail's table in the data.
cComputer::tCruiseLogicFn cComputer::mCruiseLogic[4] = {
    &cComputer::jumpSetupCruise, &cComputer::followPathCruise, &cComputer::avoidTargetCruise,
    &cComputer::attackTargetCruise,
};
#endif /* HOST */

/** Rides along the path at the speed its zones ask for, until a jump or another rider comes up. */
void cComputer::followPathCruise(tCruiseCmd& cmd)
{
    const float kSpeedZoneTol = 5.0f * kKphInCps;
    bool isInZone;
    bool isReversed;
    bool isPrewind, toPipe, toRail, isSpin, isFlip;
    bool isAttack;

    cmd.setCruiseTurn(calcTurn(calculateTargetPos()));
    if (checkForSpeedZone(mDesiredSpeed, isInZone)) {
        float speed = Vec4Length(mVelocity);
        if (speed > mDesiredSpeed + kSpeedZoneTol) {
            if (isInZone)
                cmd.setCruiseBrake(1.0f);
        } else if (speed < mDesiredSpeed - kSpeedZoneTol) {
            if (isInZone)
                setupRecklessCrouch(cmd);
            else
                setupCrouch(cmd);
        }
    } else if (checkForBoardPress(isReversed)) {
        // Leans the other way for a second first.
        float value = isReversed ? -1.0f : 1.0f;
        if (mBoardPressTimer == 0) {
            cmd.setBoardPress(-value);
            mBoardPressTimer = kFrameUpdateHz;
        } else if (mBoardPressTimer > 0) {
            mBoardPressTimer--;
            if (mBoardPressTimer <= 0)
                mBoardPressTimer = -1;
            cmd.setBoardPress(-value);
        } else {
            cmd.setBoardPress(value);
        }
    } else {
        mBoardPressTimer = 0;
        if (BoostPowerBar >= 0.9f && mUberTimer > 0.0f && mRiderDifficulty > 50.0f)
            cmd.BoostHeld = 1;
        setupCrouch(cmd);
    }

    isAttack = false;
    if (checkForJumpEvent(mDesiredSpeed, isPrewind, toPipe, toRail, isSpin, isFlip)) {
        mTargetID = kNoTarget;
        setCruiseLogic(kCruise_JumpSetup);
    } else if (checkForTargets(isAttack)) {
        if (isAttack)
            setCruiseLogic(kCruise_AttackTarget);
        else if (!SSXApp->Game->AI->Riders[getTargetID()]->isHuman())
            setCruiseLogic(kCruise_AvoidTarget);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_jumpSetupCruise);
#ifdef SKIP_ASM
/** Lines the rider up for the jump ahead at its approach speed, and starts the prewind once it gets there. */
void cComputer::jumpSetupCruise(tCruiseCmd& cmd)
{
    const float kAIJumpMaxDistThresh = 10000.0f;
    const float kAIJumpMaxTurnThresh = 1.0f;
    bool isPrewind, toPipe, toRail, isSpin, isFlip;

    if (!checkForJumpEvent(mDesiredSpeed, isPrewind, toPipe, toRail, isSpin, isFlip)) {
        setCruiseLogic(kCruise_FollowPath);
        followPathCruise(cmd);
        return;
    }
    float turnVal = calcTurn(calculateTargetPos());
    cmd.setCruiseTurn(turnVal);
    float speed = Vec4Length(mVelocity);
    if (isPrewind && PathDistXY < kAIJumpMaxDistThresh && AbsF(turnVal) < kAIJumpMaxTurnThresh) {
        setupPrewindState(isSpin, isFlip, toRail, toPipe);
        cmd.JumpPressed = 1;
        cmd.JumpHeld = 1;
        return;
    }
    if (speed < mDesiredSpeed - kAIJumpSpeedDelta) {
        setupRecklessCrouch(cmd);
        return;
    }
    if (speed > mDesiredSpeed + kAIJumpSpeedDelta)
        cmd.setCruiseBrake(1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/cmpturn", cComputer_attackTargetCruise);
#ifdef SKIP_ASM
/** Chases the target to cut in ahead of it; when it is behind, follows the path and lets it catch up. */
void cComputer::attackTargetCruise(tCruiseCmd& cmd)
{
    const float kAIOppInterceptDist = 300.0f;
    const float kAIFarAheadOfOppDist = 200.0f;
    bool isPrewind, toPipe, toRail, isSpin, isFlip;
    bool isAttack;

    cAI* aiPointer = SSXApp->Game->AI;
    cRider* OpponentRider = aiPointer->Riders[getTargetID()];
    float ang = minradian(mRelations[mTargetID].mAngle - PathHeading);
    float inFrontOfOppAngle = deg2rad(90.0f);
    float behindOppAngle = deg2rad(50.0f);
    float recklessAngle = deg2rad(15.0f);
    float MySpeed = Vec4Length(mVelocity);
    float OppSpeed = Vec4Length(*OpponentRider->getVelocity());
    float turnVal;
    if (AbsF(ang) > inFrontOfOppAngle) {
        turnVal = calcTurn(calculateTargetPos());
        if (mRelations[mTargetID].mDistance > kAIFarAheadOfOppDist && MySpeed > OppSpeed)
            cmd.setCruiseBrake(1.0f);
    } else {
        t4Vector uVel = Vec4NormalizeNoClobber(*OpponentRider->getVelocity());
        t4Vector FuturePos
            = Vec4AddNoClobber(*OpponentRider->getPosition(), Vec4ScaleNoClobber(uVel, kAIOppInterceptDist));
        if (AbsF(ang) < behindOppAngle) {
            if (AbsF(ang) < recklessAngle)
                setupRecklessCrouch(cmd);
            else
                setupCrouch(cmd);
        } else if (MySpeed < OppSpeed) {
            setupCrouch(cmd);
        } else if (MySpeed > OppSpeed) {
            cmd.setCruiseBrake(1.0f);
        }
        turnVal = calcTurn(FuturePos);
    }
    cmd.setCruiseTurn(turnVal);

    isAttack = true;
    if (checkForJumpEvent(mDesiredSpeed, isPrewind, toPipe, toRail, isSpin, isFlip)) {
        mTargetID = kNoTarget;
        setCruiseLogic(kCruise_JumpSetup);
    } else if (!checkForTargets(isAttack)) {
        setCruiseLogic(kCruise_FollowPath);
    } else if (!isAttack && !aiPointer->Riders[getTargetID()]->isHuman()) {
        setCruiseLogic(kCruise_AvoidTarget);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/cmpturn", cComputer_avoidTargetCruise);
#ifdef SKIP_ASM
/** Follows the path but keeps clear of the target: behind a slower computer rider on its own path it takes another. */
void cComputer::avoidTargetCruise(tCruiseCmd& cmd)
{
    const float kAIMinPassDist = 150.0f;
    bool isPrewind, toPipe, toRail, isSpin, isFlip;
    bool isAttack;

    cRider* targetRider = SSXApp->Game->AI->Riders[getTargetID()];
    float ang = minradian(mRelations[mTargetID].mAngle - PathHeading);
    float mySpeed = Vec4Length(mVelocity);
    float targetSpeed = Vec4Length(*targetRider->getVelocity());
    float turnVal = 0.0f;
    if (AbsF(ang) > deg2rad(90.0f)) {
        turnVal = calcTurn(calculateTargetPos());
        if (mySpeed < targetSpeed)
            setupRecklessCrouch(cmd);
        else
            setupCrouch(cmd);
    } else {
        float desAng = ATan2F(kAIMinPassDist, mRelations[mTargetID].mDistance);
        if (AbsF(ang) > desAng || mySpeed <= targetSpeed) {
            turnVal = calcTurn(calculateTargetPos());
            setupCrouch(cmd);
        } else if (targetRider->isComputer()) {
            if (targetRider->AIPath == AIPath)
                checkAIPathSwitch(false);
            turnVal = calcTurn(calculateTargetPos());
            setupCrouch(cmd);
        }
    }
    cmd.setCruiseTurn(turnVal);

    isAttack = false;
    if (checkForJumpEvent(mDesiredSpeed, isPrewind, toPipe, toRail, isSpin, isFlip)) {
        mTargetID = kNoTarget;
        setCruiseLogic(kCruise_JumpSetup);
    } else if (!checkForTargets(isAttack)) {
        setCruiseLogic(kCruise_FollowPath);
    } else if (isAttack) {
        setCruiseLogic(kCruise_AttackTarget);
    }
}
#endif
