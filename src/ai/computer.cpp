#include "common.h"
#include "eefpu.h"
#include "minmax.h"
#include "pc_hook.h"
#include "units.h"
#include "vu0.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/computer.h"
#include "ai/rideranim.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "mem/memfill.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "path/aipath.h"
#include "replay/frameptr.h"

extern "C" int cBENewRaceInterface_getLocationPeak1(void* newRace);
extern "C" float cPath_intersectPath(cPath* path, const t4Vector& pos, t4Vector& iPos, float& iDistXY, int is2D);

const float kAIJumpSpeedDelta = 5.0f * kKphInCps;

// EA's deg2rad was a function, not a macro, and where retail loads an angle can depend on it.
static inline float Deg2Rad(float degrees) { return deg2rad(degrees); }

/** The way the rider faces, in radians. */
static inline float Heading(const cRider& rider)
{
    return ATan2F(rider.getFront().y, rider.getFront().x);
}

//100%
INCLUDE_ASM("ai/computer", cComputer_cComputer);
#ifdef SKIP_ASM
cComputer::cComputer(bool isActor)
{
    if (isActor)
        mIsActor = 1;
    Init();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_Init);
#ifdef SKIP_ASM
void cComputer::Init()
{
    mGrabID = kNoGrab;
    mIsSpinTrick = 0;
    mIsGonnaMessUp = 0;
    mIsNaturalAir = 0;
    mToRail = 0;
    mIsUber = 0;
    mIsTweak = 0;
    mToPipe = 0;
    mHoldToLandTime = 0.0f;
    mSpinAxis = 0.0f;
    mFlipAxis = 0.0f;
    mGrabStartTime = 0.0f;
    mGrabEndTime = 0.0f;
    mDesiredSpeed = 0.0f;
    mWanderTime = 0;
    mBadHeadingTime = 0;
    mCruiseLogicID = 0;
    mBlockTimer = 0.0f;
    mShouldIBlock = 0;
    mStartJumpPos = t4vect_Origin;
    mEndJumpPos = t4vect_Origin;
    mBoardPressTimer = 0;
    initRiderDifficulty();
    mTargetID = kNoTarget;
    mAccuracy = 1.0f;
    setCruiseLogic(kCruise_FollowPath);
    MEM_fill(GrabHistoryCounter, 0, sizeof(GrabHistoryCounter));
    MEM_fill(UberHistoryCounter, 0, sizeof(UberHistoryCounter));
    MEM_fill(TweakHistoryCounter, 0, sizeof(TweakHistoryCounter));
    resetCounters();
}
#endif

//100%
INCLUDE_ASM("ai/computer", func_00108F88);
#ifdef SKIP_ASM
/** Nothing calls it. */
extern "C" void func_00108F88(cComputer* computer)
{
    computer->Init();
}
#endif

//100%
INCLUDE_ASM("ai/computer", _$_9cComputer);
#ifdef SKIP_ASM
// g++'s names for two effects' destructors, which this one calls (visualfx/angerfx.cpp, dynamicsprayfx.cpp).
__asm__("_$_8cAngerFX = cAngerFX__cAngerFX");
__asm__("_$_15cDynamicSprayFX = cDynamicSprayFX__cDynamicSprayFX");

cComputer::~cComputer()
{
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getControlCmd);
#ifdef SKIP_ASM
/** The tick's command: what a pad gives a player, chosen for the control state the rider is in. */
void cComputer::getControlCmd(tControlCmd& cmd)
{
    MEM_fill(&cmd, 0, sizeof(cmd));
    if (!PC_HOOK_HANDLED(track_warp, static_cast<cRider*>(this))) // PC: an imported track's own catch-up (pc/tracks)
        updateTimeWarp(setupWarp());
    int CurrentControlState = getControlState();
    switch (CurrentControlState) {
    case CS_Cruise:
        getCruiseCmd(cmd.CruiseCmd);
        break;
    case CS_Prewind:
        getPrewindCmd(cmd.PrewindCmd);
        break;
    case CS_Gate:
        getGateCmd(cmd.GateCmd);
        break;
    case CS_NaturalAir:
        getNaturalAirCmd(cmd.NaturalAirCmd);
        break;
    case CS_Railslide:
        getRailslideCmd(cmd.RailslideCmd);
        break;
    case CS_Spin:
        getSpinCmd(cmd.SpinCmd);
        break;
    case CS_Wipeout:
        getWipeoutCmd(cmd.WipeoutCmd);
        break;
    case CS_BoardPress:
        getBoardPressCmd(cmd.BoardPressCmd);
        break;
    case CS_Bump: case CS_Reset: case CS_FinishLine: case CS_Handplant: case CS_UberGrind: case CS_Void:
        break;
    }
    if (CurrentControlState != CS_Spin)
        mGrabEndTime = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_writeToReplayFrame);
#ifdef SKIP_ASM
void cComputer::writeToReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::writeToReplayFrame(data);
    cComputerState* computerState = this;
    data->write((const char*)computerState, sizeof(cComputerState));
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_readFromReplayFrame);
#ifdef SKIP_ASM
/** Reads back what writeToReplayFrame wrote; the cruise logic comes from its number, as the frame holds no pointer. */
void cComputer::readFromReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::readFromReplayFrame(data);
    cComputerState* computerState = this;
    data->read((char*)computerState, sizeof(cComputerState));
    setCruiseLogic(mCruiseLogicID);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getCruiseCmd);
#ifdef SKIP_ASM
/** Punches or blocks a rider beside it, then steers as the cruise logic of the moment says. */
void cComputer::getCruiseCmd(tCruiseCmd& cmd)
{
    bool isRight;
    cmd.Reset = checkForReset();
    mToRail = 0;
    if (checkForPunching(isRight)) {
        if (isRight)
            cmd.AttackRight = 1;
        else
            cmd.AttackLeft = 1;
    } else if (checkForBlock()) {
        cmd.AttackRight = 1;
        cmd.AttackLeft = 1;
    }
    (this->*cruiseLogic)(cmd);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getPrewindCmd);
#ifdef SKIP_ASM
/** Holds the jump until the lip, winding up the trick; steers at the end of the jump, against its own drift. */
void cComputer::getPrewindCmd(tPrewindCmd& cmd)
{
    const float kAIJumpAnticipateDist = 50.0f;
    tPathEventNode events[12];
    cAIPath* currentAIPath = AIPath;
    int numevents = currentAIPath->getEventsInRange(PrevPathParam, PathParam + kAIJumpAnticipateDist, events, 12);
    const int kNoJump = -1;
    int JumpIndex = kNoJump;
    if (Vec4Length(mVelocity) < mDesiredSpeed - kAIJumpSpeedDelta)
        cmd.BoostHeld = 1;
    if (mToPipe) {
        t4Vector JumpVector = Vec4SubNoClobber(mEndJumpPos, mStartJumpPos);
        t4Vector DistanceVector = Vec4SubNoClobber(mPosition, mStartJumpPos);
        if (Vec4Length(DistanceVector) < Vec4Length(JumpVector) - kAIJumpAnticipateDist)
            cmd.JumpHeld = 1;
        return;
    }
    for (int i = 0; i < numevents; i++) {
        if (events[i].Type == PE_Jump) {
            JumpIndex = i;
            cmd.JumpHeld = 1;
            break;
        }
    }
    if (JumpIndex != kNoJump) {
        t4Vector OffPathDifference = Vec4SubNoClobber(PathPos, mPosition);
        OffPathDifference = Vec4ScaleNoClobber(OffPathDifference, 0.5f);
        t4Vector EndOfJumpPos = currentAIPath->getPathPos(events[JumpIndex].ParamEnd);
        cmd.setPrewindTurn(calcTurn(Vec4SubNoClobber(EndOfJumpPos, OffPathDifference)));
    }
    cmd.setPrewindSpin(getSpinAxis());
    cmd.setPrewindFlip(getFlipAxis());
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cComputer_getBoardPressCmd);
#ifdef SKIP_ASM
/** Steers along the path and leans the way the path's marker says, balancing against the board's tilt. */
void cComputer::getBoardPressCmd(tBoardPressCmd& cmd)
{
    bool isReversed;
    bool isBoardPress = checkForBoardPress(isReversed);
    float value = isReversed ? -1.0f : 1.0f;
    cmd.setCruiseTurn(calcTurn(calculateTargetPos()));
    if (isBoardPress) {
        cmd.setBoardPress(value);
        float turnVal = bracket(-1.0f, getSide().z * 2.0f, 1.0f);
        if (AbsF(turnVal) > 0.1f)
            cmd.setRailBalance(turnVal);
    } else {
        cmd.setBoardPress(0.0f);
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getRailslideCmd);
#ifdef SKIP_ASM
/** Balances and spins on the rail until a jump event ends it. */
void cComputer::getRailslideCmd(tRailslideCmd& cmd)
{
    const float kSpeedZoneTol = 5.0f * kKphInCps;
    bool isPrewind, toPipe, toRail, isSpin, isFlip;
#ifdef HOST
    toRail = false; // PC: retail leaves it unset without a jump event; every machine of an online race must agree
#endif
    bool isJump = checkForJumpEvent(mDesiredSpeed, isPrewind, toPipe, toRail, isSpin, isFlip);
    mToRail = toRail; // Retail bug: toRail holds nothing when there is no jump event.
    cmd.UberGrindID = -1;
    if (isJump && isPrewind) {
        cmd.JumpPressed = 1;
        cmd.JumpHeld = 1;
        setupPrewindState(isSpin, isFlip, toRail, toPipe);
        return;
    }
    float turnVal = bracket(-1.0f, getSide().z * 2.0f, 1.0f);
    if (AbsF(turnVal) > 0.1f)
        cmd.setRailBalance(turnVal);
    if (RailslideMode != kRSM_FS && RailslideMode != kRSM_BS
        && mRiderAnim->getCurrentAnimCategory(2) != kANCAT_RailSpin)
        cmd.setRailSpin(mSpinAxis < 0.0f ? 1.0f : -1.0f);
    bool isInZone;
    bool isSpeedZone = checkForSpeedZone(mDesiredSpeed, isInZone);
    float speed = Vec4Length(mVelocity);
    if (isSpeedZone && isInZone && speed < mDesiredSpeed - kSpeedZoneTol)
        cmd.BoostHeld = 1;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupEndSpin);
#ifdef SKIP_ASM
/** Lets go of the spin and the flip in time to land them: when the current half turn is all that still fits. */
void cComputer::setupEndSpin(float airTime)
{
    float secToCompleteCurSpin, secToCompleteNextSpin;
    float secToCompleteCurFlip, secToCompleteNextFlip;
    mRiderHandler->predictSpinSec(secToCompleteCurSpin, secToCompleteNextSpin);
    mRiderHandler->predictFlipSec(secToCompleteCurFlip, secToCompleteNextFlip);
    if (isAboutToRail(airTime)) {
        mFlipAxis = 0.0f;
        mSpinAxis = 0.0f;
        return;
    }
    if (!mIsSpinTrick)
        return;
    if (mSpinAxis != 0.0f) {
        if (secToCompleteCurSpin > airTime + 0.1f)
            mSpinAxis = 0.0f;
        else if (secToCompleteNextSpin > airTime + 0.1f && secToCompleteCurSpin - 0.4f < 0.0f)
            mSpinAxis = 0.0f;
    }
    if (mFlipAxis != 0.0f) {
        if (secToCompleteCurFlip > airTime + 0.1f) {
            mFlipAxis = 0.0f;
            mSpinAxis = 0.0f;
        } else if (secToCompleteNextFlip > airTime + 0.1f && secToCompleteCurFlip - 0.4f < 0.0f) {
            mFlipAxis = 0.0f;
            mSpinAxis = 0.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getSpinCmd);
#ifdef SKIP_ASM
/** Spins, flips and grabs for the air time that is left. */
void cComputer::getSpinCmd(tSpinCmd& cmd)
{
    const float kUnknownAirtime = 100.0f;
    const float kMaxAirtimeAllowed = 15.0f;
    const float kEndHoldTime = 0.5f;
    const float kHoldReleaseBuffer = 0.3f;
    const float kMaxHoldGrabTime = 2.0f;

    cAirPredictor* airPredictor = mAirPredictor;
    float airTime;
    if (airPredictor->isSimDone()) {
        airTime = airPredictor->getAirTimeLeft();
        if (airTime > kMaxAirtimeAllowed)
            mEndOfTheWorldTimer++;
        else
            mEndOfTheWorldTimer = 0;
    } else {
        airTime = kUnknownAirtime;
        mEndOfTheWorldTimer = 0;
    }
    if (mEndOfTheWorldTimer > 30) {
        mEndOfTheWorldTimer = 0;
        cmd.Reset = 1;
        return;
    }
    if (!mIsGonnaMessUp) {
        setupEndSpin(airTime);
        if (mGrabEndTime <= 0.0f)
            mGrabEndTime = kMaxAirtimeAllowed;
        if (mIsNaturalAir) {
            mGrabEndTime = airTime;
            mIsNaturalAir = 0;
        } else if (mGrabID == kNoGrab && airTime > kEndHoldTime && airTime < mGrabEndTime
                   && mRiderAnim->getCurrentAnimCategory(2) != kANCAT_Uber) {
            mGrabID = chooseGrabMain(airTime);
        } else if (isAboutToRail(airTime)) {
            mIsTweak = 0;
            mGrabID = kNoGrab;
        } else if (airTime <= mHoldToLandTime + kHoldReleaseBuffer
                   || (mGrabStartTime - airTime > kMaxHoldGrabTime && !mIsUber)) {
            mIsTweak = 0;
            mGrabID = kNoGrab;
            mIsUber = 0;
        }
    } else if (mFlipAxis == 0.0f && mGrabID == kNoGrab) {
        mGrabID = AIrand() % kNumGrabs;
        if (AIrand() & 1)
            mIsTweak = 1;
    }
    cmd.setSpinAdjust(getSpinAxis());
    cmd.setFlipAdjust(getFlipAxis());
    cmd.GrabID = mGrabID;
    if (mIsUber)
        cmd.Tweak = 1;
    else if (mIsTweak)
        cmd.Tweak = 1;
    else
        cmd.Tweak = 0;
    if (mToRail == true)
        cmd.setAirAdjRotLR(-1.0f);
    if (mGrabID == kNoGrab && mSpinAxis == 0.0f && mFlipAxis == 0.0f) {
        // empty in On Tour too
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cComputer_getNaturalAirCmd);
#ifdef SKIP_ASM
/** In the air without a jump: spins when there is over a second of it, flips over three, and steers in a short hop. */
void cComputer::getNaturalAirCmd(tNaturalAirCmd& cmd)
{
    cAirPredictor* airPredictor = mAirPredictor;
    float airTime;
    if (airPredictor->isSimDone())
        airTime = airPredictor->getAirTimeLeft();
    else
        airTime = 0.0f;
    mIsSpinTrick = 0;
    mIsGonnaMessUp = 0;
    mIsNaturalAir = 1;
    mToRail = 0;
    mGrabID = kNoGrab;
    if (airTime > 1.0f) {
        mIsSpinTrick = 1;
        mSpinAxis = 1.0f;
        if (AIrand() & 1)
            mSpinAxis = -mSpinAxis;
    } else {
        mSpinAxis = 0.0f;
    }
    if (airTime > 3.0f) {
        mIsSpinTrick = 1;
        mFlipAxis = 1.0f;
        if (AIrand() & 1)
            mFlipAxis = -mFlipAxis;
    } else {
        mFlipAxis = 0.0f;
    }
    if (airTime < 0.5f && mFlipAxis == 0.0f && mSpinAxis == 0.0f) {
        cmd.setCruiseTurn(-calcTurn(calculateTargetPos()));
        mGrabID = kNoGrab;
    }
    cmd.GrabID = mGrabID;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getWipeoutCmd);
#ifdef SKIP_ASM
void cComputer::getWipeoutCmd(tWipeoutCmd& cmd)
{
    cmd.Reset = checkForReset();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getGateCmd);
#ifdef SKIP_ASM
/** Rocks at random in the gate; the first two riders pull back in time, and the first three push off, best first. */
void cComputer::getGateCmd(tGateCmd& cmd)
{
    const float kAIStartCountdownLength = 180.0f;
    const float kAIStartGateBackTiming = 72.0f;
    float count = kAIStartCountdownLength - (float)AITick();
    float forwardTiming = 33.0f;
    forwardTiming -= (float)((getAIIndex() - 1) * 10);
    if (count < forwardTiming && getAIIndex() < 4) {
        cmd.setAnticipate(1.0f);
        return;
    }
    if (count < kAIStartGateBackTiming && getAIIndex() < 3) {
        cmd.setAnticipate(-1.0f);
        return;
    }
    if (AITick() % 20 == 0) {
        // Retail bug: the number is not brought below 100 first, so the command keeps only its lowest bits.
        unsigned int random = AIrand();
        float& desiredSpeed = mDesiredSpeed; // retail has the address before the arithmetic
        desiredSpeed = random * 0.01f;
        if ((AIrand() & 1) == 0)
            mDesiredSpeed = -mDesiredSpeed;
    }
    cmd.setAnticipate(mDesiredSpeed);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForJumpEvent);
#ifdef SKIP_ASM
/** Finds the next jump on the path: how fast to take it, and what kind it is. isPrewind: the rider has reached it. */
bool cComputer::checkForJumpEvent(float& approachSpeed, bool& isPrewind, bool& toPipe, bool& toRail, bool& isSpin,
                                  bool& isFlip)
{
    const float kAIJumpLookAheadDist = 300.0f;
    tPathEventNode events[12];
    cAIPath* currentAIPath = AIPath;
    int numevents = currentAIPath->getEventsInRange(PrevPathParam, PathParam + kAIJumpLookAheadDist, events, 12);
    for (int i = 0; i < numevents; i++) {
        if (events[i].Type == PE_Jump) {
            int flags = events[i].Arg;
            approachSpeed = (float)(flags >> 4) * kKphInCps;
            toPipe = (flags >> 3) & 1;
            toRail = (flags >> 2) & 1;
            isSpin = (flags >> 1) & 1;
            isFlip = flags & 1;
            isPrewind = PathParam >= events[i].ParamStart;
            mStartJumpPos = currentAIPath->getPathPos(events[i].ParamStart);
            mEndJumpPos = currentAIPath->getPathPos(events[i].ParamEnd);
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForSpeedZone);
#ifdef SKIP_ASM
bool cComputer::checkForSpeedZone(float& zoneSpeed, bool& isInZone)
{
    const float kAISpeedZoneLookAheadDist = 600.0f;
    tPathEventNode events[12];
    cAIPath* currentAIPath = AIPath;
    int numevents = currentAIPath->getEventsInRange(PrevPathParam, PathParam + kAISpeedZoneLookAheadDist, events, 12);
    for (int i = 0; i < numevents; i++) {
        if (events[i].Type == PE_SpeedZone) {
            zoneSpeed = (float)events[i].Arg * kKphInCps;
            isInZone = PathParam >= events[i].ParamStart;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForBoardPress);
#ifdef SKIP_ASM
bool cComputer::checkForBoardPress(bool& isReversed)
{
    const float kAIBoardPressLookAheadDist = 50.0f;
    tPathEventNode events[12];
    cAIPath* currentAIPath = AIPath;
    int numevents = currentAIPath->getEventsInRange(PrevPathParam, PathParam + kAIBoardPressLookAheadDist, events, 12);
    isReversed = false;
    for (int i = 0; i < numevents; i++) {
        if (events[i].Type == PE_BoardPress) {
            isReversed = events[i].Arg > 0;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForRail);
#ifdef SKIP_ASM
/** Nothing calls it. */
bool cComputer::checkForRail()
{
    tPathEventNode events[12];
    cAIPath* currentAIPath = AIPath;
    int numevents = currentAIPath->getEventsInRange(PrevPathParam, PathParam, events, 12);
    for (int i = 0; i < numevents; i++) {
        if (events[i].Type == PE_Railslide)
            return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForTargets);
#ifdef SKIP_ASM
/** Keeps its target or picks a new one, a near one: the rival rather beside it, any other rider rather ahead of it. */
bool cComputer::checkForTargets(bool& isAttack)
{
    const float kAIMaxTargetDist = 700.0f;
    const float kAIMaxPathWanderDist = 600.0f;
    if (mTargetID >= 0) {
        if (mRelations[mTargetID].mDistance > kAIMaxTargetDist * 1.5f || PathDistXY > kAIMaxPathWanderDist)
            mTargetID = kNoTarget;
    }
    if (mTargetID < 0 && PathDistXY < kAIMaxPathWanderDist * 0.9f && AITick() % (kFrameUpdateHz / 5) == 0) {
        float bestScore = 1.0e10f;
        float aScore;
        bool shouldAttack;
        for (int i = 0; i < 6; i++) {
            if (!mRelations[i].mValid)
                continue;
            aScore = mRelations[i].mDistance;
            if (aScore > kAIMaxTargetDist)
                continue;
            shouldAttack = checkForAttack(i);
            float cosDel = fCos(minradian(mRelations[i].mAngle - Heading(*this)));
            if (shouldAttack)
                aScore *= AbsF(cosDel) + 1.0f;
            else
                aScore *= 1.0f - cosDel;
            if (aScore <= bestScore) {
                mTargetID = i;
                bestScore = aScore;
                isAttack = shouldAttack;
            }
        }
    }
    return mTargetID >= 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupPrewindState);
#ifdef SKIP_ASM
/** Plans the trick of the jump ahead: what to turn, which way, and whether it goes wrong. */
void cComputer::setupPrewindState(bool isSpin, bool isFlip, bool toRail, bool toPipe)
{
    mGrabID = kNoGrab;
    int& isSpinTrick = mIsSpinTrick; // retail has the address before the test
    isSpinTrick = isSpin || isFlip;
    mIsGonnaMessUp = shouldRiderWipeout();
    mToRail = toRail;
    mToPipe = toPipe;
    mIsNaturalAir = 0;
    if (mIsSpinTrick) {
        mSpinAxis = isSpin ? 1.0f : 0.0f;
        mFlipAxis = isFlip ? 1.0f : 0.0f;
        if (AIrand() & 1)
            mSpinAxis = -mSpinAxis;
        if (AIrand() & 1)
            mFlipAxis = -mFlipAxis;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupCrouch);
#ifdef SKIP_ASM
/** Crouches for speed; the weakest riders don't. */
void cComputer::setupCrouch(tCruiseCmd& cmd)
{
    float crouch = 0.97f;
    if (Vec4Length(mVelocity) < 30.0f * kKphInCps)
        crouch = 1.0f;
    if (mRiderDifficulty < 20.0f)
        crouch = 0.0f;
    cmd.setCruiseCrouch(crouch);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupRecklessCrouch);
#ifdef SKIP_ASM
/** Crouches and boosts. */
void cComputer::setupRecklessCrouch(tCruiseCmd& cmd)
{
    float crouch = 0.97f;
    if (Vec4Length(mVelocity) < 30.0f * kKphInCps)
        crouch = 1.0f;
    cmd.setCruiseCrouch(crouch);
    cmd.BoostPressed = 1;
    cmd.BoostHeld = 1;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderWipeout);
#ifdef SKIP_ASM
/** The better a rider tricks, the less often one goes wrong. */
bool cComputer::shouldRiderWipeout()
{
    return mTrickDifficulty * 100.0f <= AIrand() % 100;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderUber);
#ifdef SKIP_ASM
/** None at the first peak's big air, and none when the rules forbid them. */
bool cComputer::shouldRiderUber()
{
    if (mUberFlags & 1) {
        cBENewRaceInterface* intRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        if (intRace->getLocationID() != kLOCATION_ABC1)
            return mTrickDifficulty * 100.0f > AIrand() % 100;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderTweak);
#ifdef SKIP_ASM
/** 30 to 100 times in 100. */
bool cComputer::shouldRiderTweak()
{
    return 30.0f + mTrickDifficulty * 70.0f > AIrand() % 100;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderGrab);
#ifdef SKIP_ASM
/** 60 to 100 times in 100. */
bool cComputer::shouldRiderGrab()
{
    return 60.0f + mTrickDifficulty * 40.0f > AIrand() % 100;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_updateRiderPathDifficulty);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/** The paths a rider may take: harder ones for the better riders and in the later heats. */
int cComputer::updateRiderPathDifficulty(int RiderID, int Heat)
{
    switch (RiderID) {
    case 1:
        if (Heat == 1)
            return kPD_Medium;
        return Heat == 2 ? kPD_Medium : kPD_Hard;
    case 2:
        if (Heat == 1)
            return kPD_Medium;
        return Heat == 2 ? kPD_Medium : kPD_Hard;
    case 3:
        if (Heat == 1)
            return kPD_Easy;
        if (Heat == 2)
            return kPD_Medium;
        return kPD_Medium;
    case 4:
        if (Heat == 1)
            return kPD_Easy;
        if (Heat == 2)
            return kPD_Easy;
        return kPD_Medium;
    case 5:
        if (Heat == 1)
            return kPD_Easy;
        if (Heat == 2)
            return kPD_Easy;
        return kPD_Easy;
    }
    return kPD_Easy;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setIndividualRiderDifficulty);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * The tuning of the five computer riders, the best first, and what changes on the easy (0) and the hard (2) level. The
 * rubber band numbers are leads over the human in cm: under the first setupWarp may speed a rider up, over the second
 * slow it down, if mGlueStrengthLevel says so.
 */
void cComputer::setIndividualRiderDifficulty(int CurrentRiderID, int DifficultyLevel)
{
    switch (CurrentRiderID) {
    case 1:
        mRiderDifficulty = 100.0f;
        mTrickDifficulty = 86.9154f;
        mRubberBandBehind = -49670.14f;
        mRubberBandAhead = 47500.0f;
        mGlueStrengthLevel = AI_GLUE_NONE;
        break;
    case 2:
        mRiderDifficulty = 80.389145f;
        mTrickDifficulty = 79.59984f;
        mRubberBandBehind = -70000.0f;
        mRubberBandAhead = 45000.0f;
        mGlueStrengthLevel = AI_GLUE_SLOWDOWN;
        break;
    case 3:
        mRiderDifficulty = 51.007576f;
        mTrickDifficulty = 68.90124f;
        mRubberBandBehind = -81571.18f;
        mRubberBandAhead = 40000.0f;
        mGlueStrengthLevel = AI_GLUE_SLOWDOWN;
        break;
    case 4:
        mRiderDifficulty = 46.6019f;
        mTrickDifficulty = 56.843075f;
        mRubberBandBehind = -80321.18f;
        mRubberBandAhead = 37500.0f;
        mGlueStrengthLevel = AI_GLUE_SLOWDOWN;
        break;
    case 5:
        mRiderDifficulty = 14.000701f;
        mTrickDifficulty = 42.441044f;
        mRubberBandBehind = -92500.0f;
        mRubberBandAhead = 32500.0f;
        mGlueStrengthLevel = AI_GLUE_SLOWDOWN;
        break;
    }
    if (DifficultyLevel == 0) {
        switch (CurrentRiderID) {
        case 1:
            mRiderDifficulty = 100.0f;
            mTrickDifficulty = 83.89308f;
            mRubberBandAhead = 45000.0f;
            break;
        case 2:
            mRiderDifficulty = 55.804974f;
            mTrickDifficulty = 64.64368f;
            mRubberBandAhead = 42500.0f;
            break;
        case 3:
            mRiderDifficulty = 40.250187f;
            mTrickDifficulty = 60.004498f;
            mRubberBandAhead = 37500.0f;
            break;
        case 4:
            mRiderDifficulty = 15.542302f;
            mTrickDifficulty = 52.004955f;
            mRubberBandAhead = 32500.0f;
            break;
        case 5:
            mRiderDifficulty = 7.954832f;
            mTrickDifficulty = 35.020264f;
            mRubberBandAhead = 30000.0f;
            break;
        }
    } else if (DifficultyLevel == 2) {
        switch (CurrentRiderID) {
        case 1:
            mRiderDifficulty = 100.0f;
            mTrickDifficulty = 100.0f;
            mRubberBandAhead = 50000.0f;
            break;
        case 2:
            mRiderDifficulty = 84.9981f;
            mTrickDifficulty = 82.68249f;
            mRubberBandAhead = 47500.0f;
            break;
        case 3:
            mRiderDifficulty = 74.998726f;
            mTrickDifficulty = 70.82238f;
            mRubberBandAhead = 40000.0f;
            break;
        case 4:
            mRiderDifficulty = 54.995834f;
            mTrickDifficulty = 59.944065f;
            mRubberBandAhead = 37500.0f;
            break;
        case 5:
            mRiderDifficulty = 29.981434f;
            mTrickDifficulty = 46.99877f;
            mRubberBandAhead = 32500.0f;
            break;
        }
    }
    mTrickDifficulty *= 0.01f;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_updateRiderDifficulty);
#ifdef SKIP_ASM
/** Sets how good the rider is, from its place among the computer riders (1 the best), the heat and the race's rules. */
void cComputer::updateRiderDifficulty()
{
    int CurrentHeat = SSXApp->GameModeMan->iHeatNum;
    int CurrentRiderID = getAIIndex();
    if (CurrentRiderID <= -1)
        CurrentRiderID = 1;
    mPathDifficulty = updateRiderPathDifficulty(CurrentRiderID, CurrentHeat);
    if (CurrentRiderID == 1 && CurrentHeat == cGameModeMan::kFinalHeat)
        mShouldTakeShortcuts = 1;
    else
        mShouldTakeShortcuts = 0;
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE)
        mShouldBeRandom = 1;
    else
        mShouldBeRandom = 0;

    cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int difficultyLevel = newPlayer->getDifficultyLevel(cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE);
    setIndividualRiderDifficulty(CurrentRiderID, difficultyLevel);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME)
        mPathDifficulty = kPD_Easy;
    else if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS)
        mPathDifficulty = kPD_Hard;

    if (cBERules_mRules.getSuperAI()) {
        mTrickDifficulty = 1.0f;
        mRiderDifficulty = 100.0f;
        mShouldTakeShortcuts = 1;
        mRubberBandBehind = -100.0f;
        mRubberBandAhead = 100.0f;
        mGlueStrengthLevel = AI_GLUE_SPEEDUP;
        if (CurrentRiderID == 1 || CurrentRiderID == 2)
            mPathDifficulty = kPD_Hard;
        else
            mPathDifficulty = kPD_Medium;
        return;
    }
    if (newRace->getLocationID() == kLOCATION_ERA5)
        mTrickDifficulty += mTrickDifficulty * 0.25f;
    else if (newRace->getLocationID() == kLOCATION_CRA3 || newRace->getLocationID() == kLOCATION_DRA4)
        mTrickDifficulty += mTrickDifficulty * 0.1f;
    if (mTrickDifficulty > 1.0f)
        mTrickDifficulty = 1.0f;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setAttributeLevels);
#ifdef SKIP_ASM
/** Every stat of the rider at one level, higher on each peak. */
void cComputer::setAttributeLevels()
{
    cBEStatInterface* intStat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface_getLocationPeak1(newRace) == kPEAK_3)
        intStat->setStatLevel(getAIIndex(), 7);
    else if (cBENewRaceInterface_getLocationPeak1(newRace) == kPEAK_2)
        intStat->setStatLevel(getAIIndex(), 4);
    else
        intStat->setStatLevel(getAIIndex(), 1);
}
#endif

//99.29% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("ai/computer", cComputer_initRiderDifficulty);
#ifdef SKIP_ASM
void cComputer::initRiderDifficulty()
{
    updateRiderDifficulty();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseGrabMain);
#ifdef SKIP_ASM
/** Rolls for an uber, a tweak or a plain grab, in that order; the next one when none of a kind fits the air time. */
int cComputer::chooseGrabMain(float airTime)
{
    const float kUnknownAirtime = 100.0f;
    int currentGrab = kNoGrab;
    if (!isAboutToRail(airTime) && airTime > 0.75f && airTime != kUnknownAirtime) {
        if (shouldRiderUber())
            currentGrab = chooseRandomUberGrab(airTime);
        if (currentGrab == kNoGrab) {
            if (shouldRiderTweak())
                currentGrab = chooseRandomTweakGrab(airTime);
            if (currentGrab == kNoGrab) {
                if (shouldRiderGrab())
                    currentGrab = chooseRandomGrab(airTime);
            }
        }
    }
    return currentGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomGrab);
#ifdef SKIP_ASM
/** A random plain grab, or kNoGrab when that one does not fit the air time. */
int cComputer::chooseRandomGrab(float time)
{
    mIsUber = 0;
    mIsTweak = 0;
    mGrabStartTime = time;
    int RandomGrab = AIrand() % kNumGrabs;
    cBEBAGTInterface* grabTable = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    int CurrentGrabAnim = grabTable->getGrabAnim(getAIIndex(), RandomGrab);
    float sc = getGrabAnimSpeedScale();
    float GrabTime = mRiderAnim->getAIAnimEventTime(CurrentGrabAnim, 2) / sc;
    float HoldTime = mRiderAnim->getAIAnimEventTime(CurrentGrabAnim, 1) / sc;
    if (time < GrabTime)
        return kNoGrab;
    mGrabEndTime = time - GrabTime;
    mHoldToLandTime = GrabTime - HoldTime;
    if (RandomGrab != kNoGrab && RandomGrab < kNumGrabs)
        GrabHistoryCounter[RandomGrab]++;
    return RandomGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomTweakGrab);
#ifdef SKIP_ASM
/** The tweak it has done least of those that fit the air time; one that could be an uber is left for that. */
int cComputer::chooseRandomTweakGrab(float time)
{
    mIsUber = 0;
    mGrabStartTime = time;
    int CurrentGrab = kNoGrab;
    int PreviousCount = 10000;
    int i = 1;
    cBEBAGTInterface* grabTable = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    float sc = getGrabAnimSpeedScale();
    for (; i < kNumGrabs; i++) {
        int CurrentTweakAnimID = grabTable->getTweakAnim(getAIIndex(), i);
        if (CurrentTweakAnimID == kAID_Invalid)
            continue;
        int CurrentUberAnimID = (mUberFlags & 1) ? grabTable->getUberAnim(getAIIndex(), i, mUberLevel >= 5)
                                                 : kAID_Invalid;
        if (mUberTimer > 0.0f && CurrentUberAnimID != kAID_Invalid)
            continue;
        int CurrentNormalAnimID = grabTable->getGrabAnim(getAIIndex(), i);
        float NormalTime = mRiderAnim->getAIAnimEventTime(CurrentNormalAnimID, 1) / sc;
        float TweakHoldTime = mRiderAnim->getAIAnimEventTime(CurrentTweakAnimID, 1) / sc;
        float TweakTime = mRiderAnim->getAIAnimEventTime(CurrentTweakAnimID, 2) / sc;
        float GrabTime = TweakTime + NormalTime;
        if (GrabTime < time && TweakHistoryCounter[i] < PreviousCount) {
            mIsTweak = 1;
            CurrentGrab = i;
            mHoldToLandTime = TweakTime - TweakHoldTime;
            mGrabEndTime = time - GrabTime;
            PreviousCount = TweakHistoryCounter[i];
        }
    }
    if (CurrentGrab != kNoGrab && CurrentGrab < kNumGrabs)
        TweakHistoryCounter[CurrentGrab]++;
    return CurrentGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomUberGrab);
#ifdef SKIP_ASM
/** The uber it has done least of those that fit the air time. */
int cComputer::chooseRandomUberGrab(float time)
{
    mIsTweak = 0;
    if (mUberTimer <= 0.0f)
        return kNoGrab;
    mGrabStartTime = time;
    int CurrentGrab = kNoGrab;
    int PreviousCount = 10000;
    int i = 0;
    cBEBAGTInterface* grabTable = (cBEBAGTInterface*)cBE::getBE()->getInterface(kInt_BAGT);
    float sc = getGrabAnimSpeedScale();
    for (; i < kNumGrabs; i++) {
        int CurrentUberAnimID = grabTable->getUberAnim(getAIIndex(), i, mUberLevel >= 5);
        if (CurrentUberAnimID == kAID_Invalid)
            continue;
        int CurrentNormalAnimID = grabTable->getGrabAnim(getAIIndex(), i);
        float NormalTime = mRiderAnim->getAIAnimEventTime(CurrentNormalAnimID, 1) / sc;
        float UberHoldTime = mRiderAnim->getAIAnimEventTime(CurrentUberAnimID, 1) / sc;
        float UberTime = mRiderAnim->getAIAnimEventTime(CurrentUberAnimID, 2) / sc;
        float GrabTime = UberTime + NormalTime;
        if (GrabTime < time && UberHistoryCounter[i] < PreviousCount) {
            mIsUber = 1;
            CurrentGrab = i;
            mHoldToLandTime = UberTime - UberHoldTime;
            mGrabEndTime = time - GrabTime;
            PreviousCount = UberHistoryCounter[i];
        }
    }
    if (CurrentGrab != kNoGrab && CurrentGrab < kNumGrabs)
        UberHistoryCounter[CurrentGrab]++;
    return CurrentGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_resetCounters);
#ifdef SKIP_ASM
void cComputer::resetCounters()
{
    for (int i = 0; i < kNumGrabs; i++) {
        GrabHistoryCounter[i] = 0;
        UberHistoryCounter[i] = 0;
        TweakHistoryCounter[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForReset);
#ifdef SKIP_ASM
/** Whether to go back to the path: the rider has faced away from it, been off it or lain on the ground for too long. */
bool cComputer::checkForReset()
{
    float badHeadingAng = deg2rad(60.0f);
    const int kAIBadHeadingResetTicks = 60;
    const float kAIWanderResetDist = 1000.0f;
    const int kAIWanderResetTicks = 222;

    float del = minradian(PathHeading - Heading(*this));
    if (mTargetID < 0) {
        if (AbsF(del) > badHeadingAng)
            mBadHeadingTime++;
        else
            mBadHeadingTime = 0;
    } else {
        mBadHeadingTime = 0;
    }
    bool offHeading = mBadHeadingTime > kAIBadHeadingResetTicks;
    if (getMotionState() == MS_Wipeout) {
        offHeading = false;
        mWanderTime++;
    } else if (getMotionState() == MS_Railslide && mBadHeadingTime > 0) {
        return true;
    } else if (getMotionState() == MS_Air || PathDistXY < kAIWanderResetDist) {
        mWanderTime = 0;
        offHeading = false;
        if (getMotionState() == MS_Air && mAirPredictor->getCurrentAirTime() > 30.0f)
            return true;
    } else {
        mWanderTime++;
    }
    bool should = offHeading || mWanderTime > kAIWanderResetTicks;
    if (getControlState() != CS_Wipeout)
        should = should && mTargetID < 0;
    return should;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_scorePath);
#ifdef SKIP_ASM
/**
 * How much the rider likes a path as its next one: 0 when it may not take it, -1 when it is too far away, 100 when its
 * rival is on it, otherwise the weighted sum of seven scores.
 */
float cComputer::scorePath(cAIPath* path)
{
    const float kPC_AbsoluteMaxDistance = 5000.0f;
    float IndividualScores[7];
    cAI* ai = SSXApp->Game->AI;
    int Score, Speed, SpeedVal;
    bool IsEasy, IsMedium, IsHard, IsShortcut;
    decodePathAttributes(path->PathAttributes, Score, Speed, SpeedVal, IsEasy, IsMedium, IsHard, IsShortcut);
    float CurrentDifficultyScore = calculateDifficultyScore(IsEasy, IsMedium, IsHard);
    if (CurrentDifficultyScore <= 0.0f)
        return 0.0f;
    if (!mShouldTakeShortcuts && IsShortcut)
        return 0.0f;
    float MySpeedKPH = cps2kph(Vec4Length(mVelocity));
    if (Speed == cAIPath::PS_SpeedLimit) {
        if (MySpeedKPH > SpeedLimitConvert((cAIPath::tSpeedLimit)SpeedVal))
            return 0.0f;
    } else if (Speed == cAIPath::PS_SpeedMinimum) {
        if (MySpeedKPH < SpeedLimitConvert((cAIPath::tSpeedLimit)SpeedVal))
            return 0.0f;
    }

    float speed = Vec4Length(mVelocity);
    float Average = 22.0f; // the sum of the weights
    // A standing rider's speed is 0: DivF gives the largest float then, as the EE does.
    t4Vector FutureRiderPosition
        = Vec4AddNoClobber(mPosition, Vec4Scale(mVelocity, DivF(calculateAheadDist(true), speed)));
    t4Vector PositionOnPath;
    float DistanceToPath;
    cPath_intersectPath(path, FutureRiderPosition, PositionOnPath, DistanceToPath, true);
    float DistanceRelation = 100.0f - DistanceToPath * DistanceToPath * 0.000016f;
    if (DistanceRelation < 0.0f)
        DistanceRelation = 0.0f;
    if (DistanceToPath > kPC_AbsoluteMaxDistance)
        return -1.0f;
    IndividualScores[0] = DistanceRelation * (5.0f / 22.0f);
    if (PissedOff && ai->Riders[PissedAIIndex]->AIPath == path)
        return 100.0f;
    float ScoreRelation = 0.0f; // the path's own Score, which On Tour starts to look at
    IndividualScores[1] = ScoreRelation;
    float weight = 1.0f / Average;
    IndividualScores[2] = Speed * (weight * (1.0f / 3.0f));

    int RidersOnPath = ai->aiRidersOnPath(path);
    bool AmIOnPath = path == AIPath;
    RidersOnPath -= AmIOnPath;
    float OccupiedScore;
    if (RidersOnPath <= 0)
        OccupiedScore = 100.0f;
    else if (RidersOnPath == 1)
        OccupiedScore = 25.0f;
    else
        OccupiedScore = 0.0f;
    weight = 5.0f / Average;
    IndividualScores[3] = OccupiedScore * weight;
    weight = CurrentDifficultyScore / Average;
    IndividualScores[4] = weight;
    weight = 5.0f / Average;
    if (mShouldTakeShortcuts && IsShortcut)
        IndividualScores[5] = weight * 100.0f;
    else
        IndividualScores[5] = 0.0f;
    weight = 2.0f / Average;
    if (mShouldBeRandom)
        IndividualScores[6] = AIrand() % 100 * weight;
    else
        IndividualScores[6] = 0.0f;
    float FinalScore = 0.0f;
    for (int i = 0; i < 7; i++)
        FinalScore += IndividualScores[i];
    return FinalScore;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_calculateDifficultyScore);
#ifdef SKIP_ASM
/** 0 for a path that is not meant for the rider's level; the fewer levels a path is meant for, the higher. */
float cComputer::calculateDifficultyScore(bool IsEasy, bool IsMedium, bool IsHard)
{
    if (mPathDifficulty == kPD_Easy) {
        if (!IsEasy)
            return 0.0f;
    } else if (mPathDifficulty == kPD_Medium) {
        if (!IsMedium)
            return 0.0f;
    } else if (mPathDifficulty == kPD_Hard) {
        if (!IsHard)
            return 0.0f;
    } else if ((IsEasy == IsMedium) != IsHard) {
        return 0.0f;
    }
    int LocalCounter = 4;
    if (IsEasy)
        LocalCounter--;
    if (IsMedium)
        LocalCounter--;
    if (IsHard)
        LocalCounter--;
    return LocalCounter * 33.3f;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_myOpponentIndex);
#ifdef SKIP_ASM
/** The first human among the other riders, or -1. */
int cComputer::myOpponentIndex()
{
    for (int i = 0; i < 6; i++) {
        if (mRelations[i].mValid && mRelations[i].IsHuman)
            return i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_isFarBehind);
#ifdef SKIP_ASM
bool cComputer::isFarBehind()
{
    cRider* MyOpponent = getRival();
    if (MyOpponent == 0)
        return false;
    float RelDist = MyOpponent->getDistanceLeft() - mDistToFinish;
    if (RelDist < cRiderState::mRubberBandBehind)
        return true;
    return false;
}
#endif
//100%
INCLUDE_ASM("ai/computer", cComputer_isFarAhead);
#ifdef SKIP_ASM
bool cComputer::isFarAhead()
{
    cRider* MyOpponent = getRival();
    if (MyOpponent == 0)
        return false;
    float RelDist = MyOpponent->getDistanceLeft() - mDistToFinish;
    if (RelDist > mRubberBandAhead)
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForAttack);
#ifdef SKIP_ASM
/** Whether it attacks that rider rather than avoids it: only the one it is after. */
bool cComputer::checkForAttack(int oppID)
{
    bool bAttack = false;
    if (PissedOff)
        bAttack = PissedAIIndex == oppID;
    return bAttack;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForBlock);
#ifdef SKIP_ASM
/** Blocks a human's punch close by one time in four; either way the decision holds for two seconds. */
int cComputer::checkForBlock()
{
    const float kAIPunchProximity = 200.0f;
    if (mBlockTimer < 0.0f) {
        mBlockTimer = 0.0f;
        return 0;
    }
    if (mBlockTimer > 0.0f) {
        mBlockTimer -= kUpdateTime;
        return mShouldIBlock;
    }
    if (AITick() % (kFrameUpdateHz / 10) != 0)
        return 0;
    cAI* ai = SSXApp->Game->AI;
    for (int i = 0; i < ai->NumberOfRidersAllocated; i++) {
        if (i != getAIIndex() && ai->Riders[i]->isHuman() && mRelations[i].mDistance < kAIPunchProximity
            && ai->Riders[i]->mRiderAnim->getCurrentAnimCategory(1) == kANCAT_Punch) {
            unsigned int random = AIrand() % 100;
            int& shouldIBlock = mShouldIBlock; // retail has the address before the test
            shouldIBlock = random < 25.0f;
            mBlockTimer = 2.0f;
            return mShouldIBlock;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForPunching);
#ifdef SKIP_ASM
/** Finds a rider it dislikes close beside it; at most one punch every two seconds. */
bool cComputer::checkForPunching(bool& isPunchRight)
{
    const float kAIPunchProximity = 200.0f;
    if (AITick() % (kFrameUpdateHz / 10) != 0)
        return false;
    cAI* ai = SSXApp->Game->AI;
    for (int i = 0; i < ai->NumberOfRidersAllocated; i++) {
        if (i == getAIIndex() || !(mRelations[i].mDistance < kAIPunchProximity))
            continue;
        float del = minradian(Heading(*this) - mRelations[i].mAngle);
        if (AbsF(del) > Deg2Rad(30.0f) && AbsF(del) < Deg2Rad(150.0f)) {
            bool doit = cBEAggressionInterface_getThis()->getAggression(getAIIndex(), i) >= kAGG_HARD;
            if (doit && LastPunchTick + 2 * kFrameUpdateHz < AITick()) {
                isPunchRight = del > 0.0f;
                LastPunchTick = AITick();
                return true;
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getRival);
#ifdef SKIP_ASM
/** The human it races, or 0. */
cRider* cComputer::getRival()
{
    int RivalIndex = myOpponentIndex();
    if (RivalIndex < 0)
        return 0;
    return SSXApp->Game->AI->Riders[RivalIndex];
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupWarp);
#ifdef SKIP_ASM
/** The rubber band: over 1 to speed the rider up when it is too far behind its rival, under 1 when too far ahead. */
float cComputer::setupWarp()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    cRider* RivalRider = getRival();
    if (RivalRider == 0)
        return 1.0f;
    if (mGlueStrengthLevel == AI_GLUE_NONE)
        return 1.0f;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
        return 1.0f;
    if (mDistToFinish < 50000.0f)
        return 1.0f;
    float warpVal;
    float relDist = RivalRider->getDistanceLeft() - mDistToFinish;
    if (relDist < mRubberBandBehind
        && (mGlueStrengthLevel == AI_GLUE_SPEEDUP || mGlueStrengthLevel == AI_GLUE_ALL)) {
        warpVal = ((relDist - mRubberBandBehind) / mRubberBandBehind + 1.0f) * 1.1f;
    } else if (relDist > mRubberBandAhead
               && (mGlueStrengthLevel == AI_GLUE_SLOWDOWN || mGlueStrengthLevel == AI_GLUE_ALL)) {
        warpVal = 1.0f / ((relDist - mRubberBandAhead) / mRubberBandAhead + 1.0f);
        warpVal *= 1.0f / 1.1f;
    } else {
        warpVal = 1.0f;
    }
    return warpVal;
}
#endif
