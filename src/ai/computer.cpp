#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beintoption.h"
#include "animation/rideranimbase.h"
#include "ai/rideranim.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "main/gamemode.h"
#include "bx/math3d.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"
#include "units.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "replay/replay.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("ai/computer", cComputer_cComputer);
#ifdef SKIP_ASM
/**
 * Constructs a computer rider and runs its Init (cComputer_Init).
 *
 * g++ 2.95 builds the cRider virtual base first when this is the complete object (both cAI callers), points the
 * 31 parts' virtual-base pointers at it (+0xF50), runs the cRiderHandler constructor not in charge and installs
 * cComputer's vtables (not in charge: patched copies on its own stack).
 *
 * @param isActor  nonzero for a podium or lodge actor (On Tour isActor): sets mIsActor
 */
cComputer::cComputer(int isActor)
{
    if (isActor)
        mIsActor = 1;
    Init();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_Init);
#ifdef SKIP_ASM
extern "C" void cComputer_initRiderDifficulty(void* self);
extern "C" void cComputer_resetCounters(void* self);
extern "C" void* MEM_fill_8E88(void* dst, int value, int size) __asm__("MEM_fill");

/**
 * Resets a computer rider's AI state.
 *
 * Clears its trick flags, timers and counters (mGrabID and later mTargetID = -1), zeroes mStartJumpPos and
 * mEndJumpPos, runs cComputer_initRiderDifficulty, sets mAccuracy = 1.0, installs the cruise logic member-function
 * pointer (cruiseLogic = cComputer::mCruiseLogic[1]; On Tour cComputer::mCruiseLogic) with mCruiseLogicID = 1, clears
 * the three 0x3C-byte history tables (GrabHistoryCounter, UberHistoryCounter, TweakHistoryCounter; MEM_fill) and runs
 * cComputer_resetCounters. Called at the end of cComputer_cComputer and by func_00108F88.
 */
void cComputer::Init()
{
    mGrabID = -1;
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
    mTargetID = -1;
    mAccuracy = 1.0f;
    cruiseLogic = cComputer::mCruiseLogic[1];
    mCruiseLogicID = 1;
    do {
        MEM_fill_8E88(&GrabHistoryCounter[0], 0, 0x3C);
        MEM_fill_8E88(&UberHistoryCounter[0], 0, 0x3C);
        MEM_fill_8E88(&TweakHistoryCounter[0], 0, 0x3C);
    } while (0);
    resetCounters();
}
#endif

//100%
INCLUDE_ASM("ai/computer", func_00108F88);
#ifdef SKIP_ASM
/**
 * Calls cComputer_Init on @p computer.
 *
 * Nothing in the build references it.
 *
 * @param computer  the computer rider
 */
extern "C" void func_00108F88(cComputer* computer) {
    computer->Init();
}
#endif

//100%
INCLUDE_ASM("ai/computer", _$_9cComputer);
#ifdef SKIP_ASM
#include "replay/bxreplayframe.h"
#include "object/being.h"

// g++'s names for ~cAngerFX and ~cDynamicSprayFX, which this destructor calls: retail's dtors are still views
// (visualfx/angerfx.cpp: no member for the +4 buffer yet; visualfx/boardwakefx.cpp: delete[] via cMemMan_free).
__asm__("_$_8cAngerFX = cAngerFX__cAngerFX");
__asm__("_$_15cDynamicSprayFX = cDynamicSprayFX__cDynamicSprayFX");

/**
 * Destroys a computer rider; cComputer has nothing of its own to release.
 *
 * g++ 2.95 destroys the cRiderHandler parts in reverse order (calling the out-of-line destructors of the FX and
 * wipeout-motion parts, inlining the others), then the cRider virtual base when in charge (_$_6cRider), and
 * frees the memory when deleting. It fills the destructor slot of cComputer_cScriptObject_vtbl and
 * cComputer_cRider_vtbl.
 */
cComputer::~cComputer()
{
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getControlCmd);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" float cComputer_setupWarp(void* self);
extern "C" void cComputer_getPrewindCmd(cComputer* self, tPrewindCmd* cmd);
extern "C" void cComputer_getGateCmd(cComputer* self, tGateCmd* cmd);
extern "C" void cComputer_getNaturalAirCmd(cComputer* self, tNaturalAirCmd* cmd);
extern "C" void cComputer_getRailslideCmd(cComputer* self, tRailslideCmd* cmd);
extern "C" int cComputer_getSpinCmd(cComputer* self, tSpinCmd* cmd);
extern "C" void cComputer_getWipeoutCmd(cComputer* computer, tWipeoutCmd* controlCmd);
extern "C" void cComputer_getBoardPressCmd(cComputer* self, tBoardPressCmd* cmd);

/**
 * Builds this computer rider's control command for the frame, the AI's stand-in for reading a pad.
 *
 * Zeroes the 8-byte command, applies the rubber-band time warp (cRider_updateTimeWarp() with cComputer_setupWarp's
 * factor), then fills it with the get*Cmd for the rider's control state: cruise (cComputer_getCruiseCmd), board press,
 * prewind, natural air, spin, gate, railslide or wipeout (cComputer_getWipeoutCmd); other states leave it empty.
 * Outside CS_Spin it clears mGrabEndTime.
 *
 * @param _cmd  the command to fill (On Tour tControlCmd&)
 */
// Clears the pad input, updates the rider, then runs the input handler for the rider state.
void cComputer::getControlCmd(tControlCmd& _cmd)
{
    MEM_fill(&_cmd, 0, 8);
    if (!PC_HOOK_HANDLED(track_warp, static_cast<cRider*>(this))) // PC: an imported track's own catch-up (pc/tracks)
        updateTimeWarp(setupWarp());
    int state = getControlState();
    switch (state) {
    case CS_Cruise:
        getCruiseCmd(_cmd.CruiseCmd);
        break;
    case CS_Prewind:
        getPrewindCmd(_cmd.PrewindCmd);
        break;
    case CS_Gate:
        getGateCmd(_cmd.GateCmd);
        break;
    case CS_NaturalAir:
        getNaturalAirCmd(_cmd.NaturalAirCmd);
        break;
    case CS_Railslide:
        getRailslideCmd(_cmd.RailslideCmd);
        break;
    case CS_Spin:
        getSpinCmd(_cmd.SpinCmd);
        break;
    case CS_Wipeout:
        getWipeoutCmd(_cmd.WipeoutCmd);
        break;
    case CS_BoardPress:
        getBoardPressCmd(_cmd.BoardPressCmd);
        break;
    case CS_Bump: case CS_Reset: case CS_FinishLine: case CS_Handplant: case CS_UberGrind: case CS_Void:
        break;
    }
    if (state != CS_Spin) {
        mGrabEndTime = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the AI rider into a replay frame: the rider handler state, then the computer state.
 *
 * Calls cRiderHandler_writeToReplayFrame, then the stream's first virtual (write) with the cComputerState block at
 * +0xDF0 (336 bytes, up to +0xF40: it includes mCruiseLogicID at +0xF38 but not the cruise-logic pointer at +0xF44,
 * which cComputer_readFromReplayFrame rebuilds).
 *
 * @param data      the replay frame stream written to (On Tour cReplayFramePtr* data)
 */
void cComputer::writeToReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::writeToReplayFrame(data);
    data->write((const char*)&mDesiredSpeed, 336);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cRiderHandler_readFromReplayFrame(void* self, void* src);

/**
 * Reads the AI rider back from a replay frame: the rider handler state, then the computer state.
 *
 * Calls cRiderHandler_readFromReplayFrame, then the stream's second virtual (read) into the cComputerState block at
 * +0xDF0 (336 bytes), and rebuilds the cruise-logic member-function pointer (+0xF44) from
 * cComputer::mCruiseLogic[mCruiseLogicID] (the short at +0xF38), as cComputer_setCruiseLogic does, since the saved
 * pointer is not portable between runs.
 *
 * @param data  the replay frame stream read from (On Tour cReplayFramePtr* data)
 */
void cComputer::readFromReplayFrame(cReplayFramePtr* data)
{
    cRiderHandler::readFromReplayFrame(data);
    data->read((char*)&mDesiredSpeed, 336);
    short state = mCruiseLogicID;
    cruiseLogic = cComputer::mCruiseLogic[state];
    mCruiseLogicID = state;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getCruiseCmd);
#ifdef SKIP_ASM
extern "C" int cComputer_checkForReset(void*);
extern "C" int cComputer_checkForBlock(void*);
extern "C" int cComputer_checkForPunching(void*, int*);

/**
 * Fills the computer rider's cruise command.
 *
 * Sets bit 12 of the command from cComputer_checkForReset and clears mToRail (+0xE20). When
 * cComputer_checkForPunching finds a punch it sets bit 19 (its flag set) or bit 18 (flag clear); otherwise when
 * cComputer_checkForBlock is true it sets both. Then it calls the current cruise logic, the pointer-to-member at
 * +0xF44 (set from cComputer::mCruiseLogic), with the command. cComputer_getControlCmd calls it.
 *
 * @param cruiseCmd  the cruise command
 */
void cComputer::getCruiseCmd(tCruiseCmd& cruiseCmd)
{
    int punchRight;
    cruiseCmd.Reset = checkForReset();
    mToRail = 0;
    if (checkForPunching(&punchRight)) {
        if (punchRight)
            cruiseCmd.AttackRight = 1;
        else
            cruiseCmd.AttackLeft = 1;
    } else if (checkForBlock()) {
        cruiseCmd.AttackRight = 1;
        cruiseCmd.AttackLeft = 1;
    }
    (this->*cruiseLogic)(&cruiseCmd);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getPrewindCmd);
#ifdef SKIP_ASM
/**
 * Builds the prewind command: speed crouch, jump timing at the lip, steering at the jump and the trick axes.
 *
 * Sets bit 14 when 5 km/h under mDesiredSpeed. For a pipe jump (mToPipe) it sets bit 13 until the rider is within 50 of
 * the jump's length from mStartJumpPos, and returns. Otherwise a jump event (PE_Jump) within 50 ahead sets bit 13 and
 * steers (low field of word 1) at the jump's end point minus half of the rider's +0x490 point minus its position. The
 * fields at bits 15-20 and 21-26 get mSpinAxis and mFlipAxis.
 *
 * @param cmd  the prewind command (On Tour tPrewindCmd)
 */
void cComputer::getPrewindCmd(tPrewindCmd& cmd)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* trk = rider->AIPath;
    int n = trk->getEventsInRange(rider->PrevPathParam, rider->PathParam + 50.0f, buf, 12);
    const int kNoJumpEvent = -1; // sel: no jump event in range
    int sel = kNoJumpEvent;
    if (Vec4Length(mVelocity) < mDesiredSpeed - 138.8889f)
        cmd.BoostHeld = 1;
    if (mToPipe) {
        t4Vector jumpSpan = Vec4SubNoClobber(mEndJumpPos, mStartJumpPos);
        t4Vector fromJumpStart = Vec4SubNoClobber(mPosition,
                mStartJumpPos);
        if (Vec4Length(fromJumpStart) < Vec4Length(jumpSpan) - 50.0f)
            cmd.JumpHeld = 1;
        return;
    }
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_Jump) {
            sel = i;
            cmd.JumpHeld = 1;
            break;
        }
    }
    float* ctl = (float*)(&mDesiredSpeed);
    if (sel != kNoJumpEvent) {
        cRider* riderBytes = this;
        t4Vector half = Vec4SubNoClobber(riderBytes->PathPos, riderBytes->mPosition);
        half = Vec4ScaleNoClobber(half, 0.5f);
        t4Vector pos = trk->getPathPos(0, buf[sel].ParamEnd);
        t4Vector toTarget = Vec4SubNoClobber(pos, half);
        cmd.PrewindTurn = (int)(calcTurn(toTarget) * 31.0f);
    }
    cmd.PrewindSpin = (int)(ctl[18] * 31.0f);
    cmd.PrewindFlip = (int)(ctl[19] * 31.0f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cComputer_getBoardPressCmd);
#ifdef SKIP_ASM
extern "C" int cComputer_checkForBoardPress(cComputer*, int*);

static inline float clamp_AD78(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Builds the board-press command: steering at the path target and, at a press event, the press and balance.
 *
 * The field at bits 18-23 gets the turn toward the path target (calcTurn). When checkForBoardPress
 * (cComputer_checkForBoardPress) finds a press event ahead, the low field of word 1 gets -31 for a positive event value and
 * +31 otherwise, and the field at bits 24-29 gets twice the side vector's z, clamped to 1 (when over 0.1 in
 * size); with no event the word-1 field is 0.
 *
 * @param cmd  the board-press command (On Tour tBoardPressCmd)
 */
void cComputer::getBoardPressCmd(tBoardPressCmd& cmd)
{
    int flag;
    int pressMarkerFound = checkForBoardPress(&flag);
    float pressDir = 1.0f;
    if (flag)
        pressDir = -1.0f;
    {
        t4Vector targetPos = calculateTargetPos();
        cmd.CruiseTurn = (int)(calcTurn(targetPos) * 31.0f);
    }
    if (pressMarkerFound) {
        cmd.BoardPress = (int)(pressDir * 31.0f);
        t4Vector sideAxis = mMatrix.row[0];
        float z = sideAxis.z + sideAxis.z;
        float y = clamp_AD78(z, -1.0f, 1.0f);
        if (AbsF(y) > 0.1f)
            cmd.RailBalance = (int)(y * 31.0f);
    } else {
        cmd.BoardPress = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getRailslideCmd);
#ifdef SKIP_ASM
extern "C" int cComputer_checkForJumpEvent(cComputer* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6);
extern "C" int cComputer_checkForSpeedZone(cComputer*, float*, int*);

static inline float clamp_AED8(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Builds the railslide command: jumping off at a jump event, balance, rail spins and speed pumping.
 *
 * Copies the jump event's toRail flag into mToRail (uninitialised stack data when there is no event) and always sets
 * bits 17-24. At a jump the rider has reached it sets bits 13-14 and calls setupPrewindState(). Otherwise the field at
 * bits 25-30 gets twice the side vector's z (clamped, when over 0.1), the low field of word 1 gets +31 for a negative
 * mSpinAxis and -31 otherwise (not for RailslideMode kRSM_FS or kRSM_BS, or channel-2 animation category
 * kANCAT_RailSpin), and bit 16 is set in a reached speed zone (cComputer_checkForSpeedZone) when 5 km/h too slow.
 *
 * @param cmd  the railslide command (On Tour tRailslideCmd)
 */
void cComputer::getRailslideCmd(tRailslideCmd& cmd)
{
    int below, toPipe, toRail, isSpin, isFlip, ok;
    int jumpEvent = checkForJumpEvent(mDesiredSpeed, &below, &toPipe, &toRail, &isSpin, &isFlip);
    mToRail = toRail;
    *(unsigned int*)&cmd |= 0x1FE0000;
    if (jumpEvent && below) {
        *(unsigned int*)&cmd |= 0x6000;
        setupPrewindState(isSpin, isFlip, toRail, toPipe);
        return;
    }
    t4Vector sideAxis = mMatrix.row[0];
    float z = sideAxis.z + sideAxis.z;
    float y = clamp_AED8(z, -1.0f, 1.0f);
    if (AbsF(y) > 0.1f)
        cmd.RailBalance = (int)(y * 31.0f);
    cRider* rider = this;
    if ((unsigned int)(rider->RailslideMode - kRSM_FS) >= 2 &&
        rider->mRiderAnim->getCurrentAnimCategory(2) != kANCAT_RailSpin) {
        float spinSign = (mSpinAxis < 0.0f) ? 1.0f : -1.0f;
        cmd.RailSpin = (int)(spinSign * 31.0f);
    }
    int speedMarkerFound = checkForSpeedZone(mDesiredSpeed, &ok);
    float len = Vec4Length(mVelocity);
    if (speedMarkerFound && ok && len < mDesiredSpeed - 138.8889f)
        *(unsigned int*)&cmd |= 0x10000;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupEndSpin);
#ifdef SKIP_ASM
/**
 * Stops the AI's spin and flip inputs in time to land, using the spin control's time predictions.
 *
 * Both axes are zeroed when heading for a rail with under 1 s of air. Otherwise, for a spin trick, the spin
 * stops when the current half turn (predictSpinSec) cannot finish within @p airTime + 0.1 s, or when another half
 * turn would not fit and the current one needs under 0.4 s; the flip uses the same test (predictFlipSec) and
 * stops both axes.
 *
 * @param airTime  air time left, in seconds (On Tour airTime)
 */
void cComputer::setupEndSpin(float airTime)
{
    float spinCur, spinNext, flipCur, flipNext;
    mRiderHandler->predictSpinSec(spinCur, spinNext);
    mRiderHandler->predictFlipSec(flipCur, flipNext);
    int stop = 0;
    if (mToRail && airTime < 1.0f)
        stop = 1;
    if (stop) {
        mFlipAxis = 0.0f;
        mSpinAxis = 0.0f;
        return;
    }
    if (!mIsSpinTrick)
        return;
    if (mSpinAxis != 0.0f) {
        float lim = airTime + 0.1f;
        if (lim < spinCur)
            mSpinAxis = 0.0f;
        else if (lim < spinNext && spinCur - 0.4f < 0.0f)
            mSpinAxis = 0.0f;
    }
    if (mFlipAxis != 0.0f) {
        float lim = airTime + 0.1f;
        if (lim < flipCur) {
            mFlipAxis = 0.0f;
            mSpinAxis = 0.0f;
        } else if (lim < flipNext && flipCur - 0.4f < 0.0f) {
            mFlipAxis = 0.0f;
            mSpinAxis = 0.0f;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getSpinCmd);
#ifdef SKIP_ASM
// Pad stick setter (an inline accessor: the value is expanded before the field mask).
static inline void SetW12_B250(tSpinCmd* pad, int v)
{
    pad->AirAdjRotLR = v;
}

extern "C" int cComputer_chooseGrabMain(char*, float);

/**
 * Builds the in-air trick command: spin and flip axes, the grab to hold, and when the grab starts and ends.
 *
 * Takes the air time left from the air predictor (100 when it has no landing) and counts frames with over 15 s of air
 * at rider +0x484; at 31 it sets bit 12 instead (probably a reset). A rider not set to mess up runs setupEndSpin(),
 * picks a grab with chooseGrabMain() when there is time and none is held, and drops it near the landing
 * (mHoldToLandTime + 0.3 s), 2 s into a non-uber (kANCAT_Uber) grab or before a rail; a messing-up rider picks a random
 * grab once it is not flipping. The command gets mSpinAxis, mFlipAxis, mGrabID (bits 16-23), the tweak/uber bit 14 and,
 * toward a rail, -31 at word 1 bits 12-17.
 *
 * @param cmd  the spin command (On Tour tSpinCmd)
 * @return -1 when no grab is chosen (mGrabID is kNoGrab); otherwise no value is set (On Tour's getSpinCmd
 *         returns nothing)
 */
// Returns -1 only when no trick is queued, and has no value otherwise (the caller ignores it): the retail
// tail keeps `lw E0C; li v0,-1` with no branch. The noop `v0 = -1` return arm survives reload as a USE,
// so jump2 only deletes the branch after sched2 and the compare loads stay.
int cComputer::getSpinCmd(tSpinCmd& cmd)
{
    cAirPredictor* obj = mAirPredictor;
    int simState = obj->SimState;
    int ok = 0;
    if (simState == cAirPredictor::kSS_SimDone || simState == cAirPredictor::kSS_SimCheckObjectsDone)
        ok = 1;
    float gap;
    if (ok) {
        gap = obj->TotalAirTime - obj->CurAirTime;
        if (gap > 15.0f)
            (mEndOfTheWorldTimer)++;
        else
            mEndOfTheWorldTimer = 0;
    } else {
        gap = 100.0f;
        mEndOfTheWorldTimer = 0;
    }
    if (mEndOfTheWorldTimer >= 31) {
        mEndOfTheWorldTimer = 0;
        cmd.Reset = 1;
    } else {
        if (mIsGonnaMessUp == 0) {
            setupEndSpin(gap);
            if (mGrabEndTime <= 0.0f)
                mGrabEndTime = 15.0f;
            if (mIsNaturalAir) {
                mGrabEndTime = gap;
                mIsNaturalAir = 0;
            } else if (mGrabID == cComputerState::kNoGrab && gap > 0.5f && gap < mGrabEndTime &&
                       mRiderAnim->getCurrentAnimCategory(2)
                           != kANCAT_Uber) {
                mGrabID = chooseGrabMain(gap);
            } else {
                int stop = 0;
                if (mToRail && gap < 1.0f)
                    stop = 1;
                if (stop) {
                    mIsTweak = 0;
                    mGrabID = cComputerState::kNoGrab;
                } else if (gap <= mHoldToLandTime + 0.3f ||
                           (mGrabStartTime - gap > 2.0f && mIsUber == 0)) {
                    mIsTweak = 0;
                    mGrabID = cComputerState::kNoGrab;
                    mIsUber = 0;
                }
            }
        } else if (mFlipAxis == 0.0f && mGrabID == cComputerState::kNoGrab) {
            mGrabID = (unsigned int)AIrand() % 15;
            if (AIrand() & 1)
                mIsTweak = 1;
        }
        float* ctl = (float*)(&mDesiredSpeed);
        cmd.SpinAdjust = (int)(ctl[18] * 31.0f);
        cmd.FlipAdjust = (int)(ctl[19] * 31.0f);
        cmd.GrabID = mGrabID;
        if (mIsUber)
            cmd.Tweak = 1;
        else if (mIsTweak)
            cmd.Tweak = 1;
        else
            cmd.Tweak = 0;
        if (mToRail == true)
            SetW12_B250(&cmd, -0x1F);
        if (mGrabID == cComputerState::kNoGrab)
            return -1;
    }
#ifdef HOST
    // clang compiles flowing off the end of a value-returning function to a trap (ud2); the caller ignores the value
    return -1;
#endif /* HOST */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cComputer_getNaturalAirCmd);
#ifdef SKIP_ASM
/**
 * Builds the command for natural (unplanned) air: random spins and flips sized to the air time.
 *
 * Takes the air time from the air predictor (0 without a landing), sets mIsNaturalAir and clears mIsGonnaMessUp,
 * mToRail and the grab. Over 1 s it spins in a random direction and over 3 s it also flips (either sets mIsSpinTrick).
 * Under 0.5 s with neither it steers at the path target (bits 24-29, negated calcTurn). Byte 2 gets mGrabID, which is
 * always cComputerState::kNoGrab here.
 *
 * @param cmd  the natural-air command (On Tour tNaturalAirCmd)
 */
void cComputer::getNaturalAirCmd(tNaturalAirCmd& cmd)
{
    cAirPredictor* airPredictor = mAirPredictor;
    int st = airPredictor->SimState;
    int ok = 0;
    if (st == cAirPredictor::kSS_SimDone || st == cAirPredictor::kSS_SimCheckObjectsDone)
        ok = 1;
    float airTimeLeft;
    if (ok)
        airTimeLeft = airPredictor->TotalAirTime - airPredictor->CurAirTime;
    else
        airTimeLeft = 0.0f;
    mIsSpinTrick = 0;
    mIsGonnaMessUp = 0;
    mIsNaturalAir = 1;
    mToRail = 0;
    mGrabID = cComputerState::kNoGrab;
    if (airTimeLeft > 1.0f) {
        mIsSpinTrick = 1;
        mSpinAxis = 1.0f;
        if (AIrand() & 1)
            mSpinAxis = -mSpinAxis;
    } else {
        mSpinAxis = 0.0f;
    }
    if (airTimeLeft > 3.0f) {
        mIsSpinTrick = 1;
        mFlipAxis = 1.0f;
        if (AIrand() & 1)
            mFlipAxis = -mFlipAxis;
    } else {
        mFlipAxis = 0.0f;
    }
    if (airTimeLeft < 0.5f && mFlipAxis == 0.0f && mSpinAxis == 0.0f) {
        t4Vector targetPos = calculateTargetPos();
        cmd.CruiseTurn = (int)(-calcTurn(targetPos) * 31.0f);
        mGrabID = cComputerState::kNoGrab;
    }
    cmd.GrabID = mGrabID;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getWipeoutCmd);
#ifdef SKIP_ASM
/**
 * Fills the computer rider's wipeout command: bit 12 is set from cComputer_checkForReset, the rest is kept.
 *
 * cComputer_getControlCmd calls it.
 *
 * @param controlCmd  the wipeout command (On Tour tWipeoutCmd): only Reset is set
 */
void cComputer::getWipeoutCmd(tWipeoutCmd& controlCmd)
{
    controlCmd.Reset = checkForReset();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getGateCmd);
#ifdef SKIP_ASM
/**
 * Builds the start-gate command: random rocking, then a timed pull-back and launch for the best computer
 * riders.
 *
 * With t = 180 minus the AI tick, riders with AI index 1-3 push forward (+31 at bits 12-17) once t is under
 * 33 - 10 * (index - 1), and riders 1-2 pull back (-31) once it is under 72. Otherwise every 20th tick stores
 * a new random value with a random sign in mDesiredSpeed and sends it as the rock input; AIrand() is not
 * reduced first (only scaled by 0.01), so only the low bits survive the 6-bit field.
 *
 * @param cmd  the gate command (On Tour tGateCmd)
 */
void cComputer::getGateCmd(tGateCmd& cmd)
{
    float framesLeft = 180.0f - (float)AITick();
    float th = 33.0f;
    th -= (float)((getAIIndex() - 1) * 10);
    if (framesLeft < th && getAIIndex() < 4) {
        cmd.Anticipate = 0x1F;
        return;
    }
    if (framesLeft < 72.0f && getAIIndex() < 3) {
        cmd.Anticipate = -0x1F;
        return;
    }
    if (AITick() % 20 == 0) {
        unsigned int randVal = AIrand();
        float* ctlSpeed = (float*)(&mDesiredSpeed);
        *ctlSpeed = (float)randVal * 0.01f;
        if ((AIrand() & 1) == 0)
            mDesiredSpeed = -mDesiredSpeed;
    }
    cmd.Anticipate = (int)(mDesiredSpeed * 31.0f);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForJumpEvent);
#ifdef SKIP_ASM
/**
 * Looks for a jump event on the rider's path just ahead and returns its settings and end points.
 *
 * Queries the rider's AIPath (getEventsInRange, vtable slot 1) for events from its PrevPathParam to 300 past its
 * PathParam and takes the first of type PE_Jump. Its flag word gives the approach speed (bits 4 up, km/h, returned in
 * cm/s) and the pipe, rail, spin and flip bits (3 down to 0); mStartJumpPos and mEndJumpPos are set from the event's
 * two path distances. The outputs are untouched when there is no event.
 *
 * @param approachSpeed  receives the speed to approach the jump at, in cm/s
 * @param below  receives 1 when the rider has reached the jump's start (On Tour isPrewind)
 * @param toPipe  receives the jump-into-pipe flag
 * @param toRail  receives the jump-onto-rail flag
 * @param isSpin  receives the spin flag
 * @param isFlip  receives the flip flag
 * @return true when a jump event was found, otherwise false
 */
bool cComputer::checkForJumpEvent(float& approachSpeed, int* below, int* toPipe, int* toRail, int* isSpin, int* isFlip)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* trk = rider->AIPath;
    int n = trk->getEventsInRange(rider->PrevPathParam, rider->PathParam + 300.0f, buf, 12);
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_Jump) {
            int fl = buf[i].Arg;
            approachSpeed = (float)(fl >> 4) * 27.77778f;
            *toPipe = (fl >> 3) & 1;
            *toRail = (fl >> 2) & 1;
            *isSpin = (fl >> 1) & 1;
            *isFlip = fl & 1;
            *below = (buf[i].ParamStart <= PathParam) ? 1 : 0;
            *(&mStartJumpPos) = trk->getPathPos(0, buf[i].ParamStart);
            *(&mEndJumpPos) = trk->getPathPos(0, buf[i].ParamEnd);
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForSpeedZone);
#ifdef SKIP_ASM
/**
 * Looks for a speed marker on the computer rider's path just ahead.
 *
 * Asks the rider's AIPath (getEventsInRange, vtable slot 1) for up to 12 markers between the rider's
 * PrevPathParam and PathParam plus 600. For the first marker of type PE_SpeedZone it stores the marker's value times
 * 27.77778 in @p out and in @p ok whether the marker's limit is at most PathParam, and returns true.
 *
 * @param out  receives the speed
 * @param ok  receives 1 when the rider is inside the zone
 * @return true when a speed marker was found, else false
 */
bool cComputer::checkForSpeedZone(float& out, int* ok)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* track = rider->AIPath;
    int n = track->getEventsInRange(rider->PrevPathParam, rider->PathParam + 600.0f, buf, 12);
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_SpeedZone) {
            out = (float)buf[i].Arg * 27.77778f;
            *ok = buf[i].ParamStart <= PathParam;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForBoardPress);
#ifdef SKIP_ASM
/**
 * Looks for a board-press marker on the computer rider's path just ahead.
 *
 * Asks the rider's AIPath (getEventsInRange) for up to 12 markers between PrevPathParam and PathParam plus 50.
 * For the first marker of type PE_BoardPress it stores in @p out whether its value is positive and returns true; @p out
 * is 0 otherwise.
 *
 * @param out  receives 1 for a positive marker value
 * @return true when a marker was found, else false
 */
bool cComputer::checkForBoardPress(int* out)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* track = rider->AIPath;
    int n = track->getEventsInRange(rider->PrevPathParam, rider->PathParam + 50.0f, buf, 12);
    *out = 0;
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_BoardPress) {
            *out = buf[i].Arg > 0;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForRail);
#ifdef SKIP_ASM
/**
 * Tells whether the computer rider's path has a marker of type PE_Railslide at its current position.
 *
 * Asks the rider's AIPath (getEventsInRange) for up to 12 markers between PrevPathParam and PathParam. Nothing
 * in the build references it.
 *
 * @return true when such a marker was found, else false
 */
bool cComputer::checkForRail()
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* track = rider->AIPath;
    int n = track->getEventsInRange(rider->PrevPathParam, rider->PathParam, buf, 12);
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_Railslide) return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForTargets);
#ifdef SKIP_ASM
extern "C" int cComputer_checkForAttack(char* self, int i);

static inline float Floor_BD10(float x)
{
    float t = TruncF(x);
    if (x < t)
        t -= 1.0f;
    return t;
}

static inline float Atan2_BD10(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            r += 3.1415927f;
        else
            r -= 3.1415927f;
    }
    return r;
}

/** The rider's facing: its matrix's front row (getFront). */
static inline t4Vector Fwd_BD10(cRider* o) { return o->mMatrix.row[1]; }


/**
 * Keeps or picks the rider this computer rider deals with (mTargetID) and says whether to attack it.
 *
 * Drops the target when it is over 1050 away or the rider has wandered over 600 from its path (PathDistXY). With
 * no target, within 540 of the path and on every 12th tick, it scores each active rider within 700 by its
 * distance times (|cos| + 1) of its bearing off the rider's facing for the rival (checkForAttack()), or times
 * (1 - cos) for the others, and takes the lowest.
 *
 * @param isAttack  receives whether the new target is the rival to attack; written only when one is picked
 * @return true when the rider has a target, otherwise false
 */
// On Tour: bool cComputer::checkForTargets(bool& isAttack); retail stores a word through isAttack.
bool cComputer::checkForTargets(int* isAttack)
{
    const float kAIMaxTargetDist = 700.0f;
    const float kAIMaxPathWanderDist = 600.0f;
    if (mTargetID >= 0) {
        if (static_cast<cRider*>(this)->mRelations[mTargetID].mDistance > kAIMaxTargetDist * 1.5f
            || static_cast<cRider*>(this)->PathDistXY > kAIMaxPathWanderDist)
            mTargetID = kNoTarget;
    }
    if (mTargetID < 0 && static_cast<cRider*>(this)->PathDistXY < kAIMaxPathWanderDist * 0.9f
        && AITick() % 12 == 0) {
        float bestScore = 1.0e10f;
        float aScore;
        int shouldAttack;
        int i;
        for (i = 0; i < 6; i++) {
            if (static_cast<cRider*>(this)->mRelations[i].mValid == 0)
                continue;
            aScore = static_cast<cRider*>(this)->mRelations[i].mDistance;
            if (aScore > kAIMaxTargetDist)
                continue;
            shouldAttack = checkForAttack(i);
            float del = static_cast<cRider*>(this)->mRelations[i].mAngle -
                        Atan2_BD10(Fwd_BD10(static_cast<cRider*>(this)).y,
                                   Fwd_BD10(static_cast<cRider*>(this)).x);
            float cosDelta = fCos(del - Floor_BD10(del * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f);
            if (shouldAttack)
                aScore *= AbsF(cosDelta) + 1.0f;
            else
                aScore *= 1.0f - cosDelta;
            if (aScore <= bestScore) {
                mTargetID = i;
                bestScore = aScore;
                *isAttack = shouldAttack;
            }
        }
    }
    return mTargetID >= 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupPrewindState);
#ifdef SKIP_ASM
extern "C" int cComputer_shouldRiderWipeout(cComputer*);

/**
 * Prepares the trick for a coming jump: which axes to rotate on, whether to mess it up, and where it lands.
 *
 * Clears mGrabID and mIsNaturalAir, sets mIsSpinTrick when @p isSpin or @p isFlip is set, rolls mIsGonnaMessUp with
 * shouldRiderWipeout() and stores @p toRail and @p toPipe in mToRail and mToPipe. For a spin trick mSpinAxis and
 * mFlipAxis become 1 for the requested rotations (0 otherwise), each with a random sign.
 *
 * @param isSpin  the jump asks for a spin (On Tour isSpin)
 * @param isFlip  the jump asks for a flip (On Tour isFlip)
 * @param toRail  the jump leads onto a rail (On Tour toRail)
 * @param toPipe  the jump leads into a pipe (On Tour toPipe)
 */
void cComputer::setupPrewindState(int isSpin, int isFlip, int toRail, int toPipe)
{
    mGrabID = -1;
    int* trickFlags = &mIsSpinTrick;
    *trickFlags = (isSpin || isFlip);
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
/**
 * Sets the cruise command's crouch field (CruiseCrouch) unless the rider is weak (mRiderDifficulty under 20).
 *
 * The field gets 31 below 833.3 cm/s (30 km/h) and 0.97 * 31 above it, or 0 for a weak rider.
 *
 * @param cmd  the cruise command (On Tour tCruiseCmd)
 */
void cComputer::setupCrouch(tCruiseCmd& cmd)
{
    tCruiseCmd* crouchCmd = (tCruiseCmd*)&cmd;
    float len = Vec4Length(mVelocity);
    float pressAmount = 0.97f;
    if (len < 833.33344f)
        pressAmount = 1.0f;
    if (mRiderDifficulty < 20.0f)
        pressAmount = 0.0f;
    crouchCmd->CruiseCrouch = (int)(pressAmount * 31.0f);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupRecklessCrouch);
#ifdef SKIP_ASM
/**
 * Sets the cruise command's crouch field as setupCrouch() does but for every rider, and sets BoostPressed and
 * BoostHeld.
 *
 * @param cmd  the cruise command (On Tour tCruiseCmd)
 */
void cComputer::setupRecklessCrouch(tCruiseCmd& cmd)
{
    tCruiseCmd* crouchCmd = (tCruiseCmd*)&cmd;
    float len = Vec4Length(*(&mVelocity));
    float pressAmount = 0.97f;
    if (len < 833.33344f)
        pressAmount = 1.0f;
    crouchCmd->CruiseCrouch = (int)(pressAmount * 31.0f);
    crouchCmd->BoostPressed = 1;
    crouchCmd->BoostHeld = 1;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderWipeout);
#ifdef SKIP_ASM
/**
 * Rolls whether this computer rider will mess up its next trick, more often for a low mTrickDifficulty.
 *
 * @return true when AIrand() % 100 is at least mTrickDifficulty * 100 (a 1 - mTrickDifficulty chance), else false
 */
bool cComputer::shouldRiderWipeout()
{
    unsigned int roll = AIrand();
    float thr = mTrickDifficulty * 100.0f;
    return thr <= (float)(roll % 100U);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderUber);
#ifdef SKIP_ASM
/**
 * Rolls whether this computer rider tries an uber trick; needs uber enabled and never at location 14.
 *
 * Requires mUberFlags bit 0 and a location ID other than 14; the chance is then mTrickDifficulty.
 *
 * @return true when the roll (AIrand() % 100 under mTrickDifficulty * 100) passes, otherwise false
 */
bool cComputer::shouldRiderUber()
{
    if ((unsigned int)mUberFlags & 1) {
        if (((cBENewRaceInterface*)cBE::getBE()->getInterface(0))->getLocationID() != 0xE) {
            unsigned int roll = AIrand();
            float thr = mTrickDifficulty * 100.0f;
            return (float)(roll % 100U) < thr;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderTweak);
#ifdef SKIP_ASM
/**
 * Rolls whether this computer rider tweaks its grab: a 30 + 70 * mTrickDifficulty percent chance.
 *
 * @return true when AIrand() % 100 is under 30 + 70 * mTrickDifficulty, otherwise false
 */
bool cComputer::shouldRiderTweak()
{
    unsigned int roll = AIrand();
    float thr = mTrickDifficulty * 70.0f + 30.0f;
    return (float)(roll % 100U) < thr;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_shouldRiderGrab);
#ifdef SKIP_ASM
/**
 * Rolls whether this computer rider grabs at all: a 60 + 40 * mTrickDifficulty percent chance.
 *
 * @return true when AIrand() % 100 is under 60 + 40 * mTrickDifficulty, otherwise false
 */
bool cComputer::shouldRiderGrab()
{
    unsigned int roll = AIrand();
    float thr = mTrickDifficulty * 40.0f + 60.0f;
    return (float)(roll % 100U) < thr;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_updateRiderPathDifficulty);
#ifdef SKIP_ASM
/**
 * Picks the path difficulty (0 easy, 1 medium, 2 hard) for a computer rider from its slot and the heat.
 *
 * Riders 1 and 2 take medium paths in heats 1-2 and hard ones after; rider 3 easy in heat 1, then medium;
 * rider 4 easy in heats 1-2, then medium; rider 5 and any other value always easy.
 *
 * @param RiderID  the rider's AI index, 1-5 (On Tour RiderID)
 * @param Heat  the heat number, 1-3 (On Tour Heat)
 * @return the path difficulty, 0-2 (the caller stores it in mPathDifficulty)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int cComputer::updateRiderPathDifficulty(int RiderID, int Heat)
{
    switch (RiderID) {
    case 1:
        if (Heat == 1)
            return 1;
        return (Heat == 2) ? 1 : 2;
    case 2:
        if (Heat == 1)
            return 1;
        return (Heat == 2) ? 1 : 2;
    case 3:
        if (Heat == 1)
            return 0;
        if (Heat == 2)
            return 1;
        return 1;
    case 4:
        if (Heat == 1)
            return 0;
        if (Heat == 2)
            return 0;
        return 1;
    case 5:
        if (Heat == 1)
            return 0;
        if (Heat == 2)
            return 0;
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setIndividualRiderDifficulty);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Applies the AI tuning for one difficulty level to this computer rider.
 *
 * Levels 1-5 each set skillA, skillB and the tune block's accel, speed and boost flag; level 1 has the highest
 * skill values and top speed, level 5 the lowest, and only level 1 leaves boost off. Mode 0 and mode 2 then
 * override skillA, skillB and speed with their own per-level tables (mode 0 lower, mode 2 higher). skillB is
 * written as a percentage and scaled by 0.01 at the end, even when @p level is outside 1-5 and nothing else changed.
 *
 * @param level  difficulty level, 1 to 5; other values leave the tuning as it was
 * @param mode   tuning variant: 0 and 2 apply their override tables, any other value keeps the base values
 */
// Applies the per-level AI tuning; mode 0 and mode 2 override the skill values with their own tables.
// skillB is stored as a percentage and scaled to 0..1 at the end.
void cComputer::setIndividualRiderDifficulty(int level, int mode)
{
    switch (level) {
    case 1:
        mRiderDifficulty = 100.0f;
        mTrickDifficulty = 86.9154f;
        mRubberBandBehind = -49670.14f;
        mRubberBandAhead = 47500.0f;
        mGlueStrengthLevel = 0;
        break;
    case 2:
        mRiderDifficulty = 80.389145f;
        mTrickDifficulty = 79.59984f;
        mRubberBandBehind = -70000.0f;
        mRubberBandAhead = 45000.0f;
        mGlueStrengthLevel = 1;
        break;
    case 3:
        mRiderDifficulty = 51.007576f;
        mTrickDifficulty = 68.90124f;
        mRubberBandBehind = -81571.18f;
        mRubberBandAhead = 40000.0f;
        mGlueStrengthLevel = 1;
        break;
    case 4:
        mRiderDifficulty = 46.6019f;
        mTrickDifficulty = 56.843075f;
        mRubberBandBehind = -80321.18f;
        mRubberBandAhead = 37500.0f;
        mGlueStrengthLevel = 1;
        break;
    case 5:
        mRiderDifficulty = 14.000701f;
        mTrickDifficulty = 42.441044f;
        mRubberBandBehind = -92500.0f;
        mRubberBandAhead = 32500.0f;
        mGlueStrengthLevel = 1;
        break;
    }
    if (mode == 0) {
        switch (level) {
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
    } else if (mode == 2) {
        switch (level) {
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
// From peak3project's fork (github.com/peak3project/ssx3).
#include "vtable.h"
// The AI's rider list (the game's +0xC object; ai/ai's sAiRiderList): riders at 0x28, their count at 0x78.
struct sAiRiderList
{
    char pad0[0x8];
    int frame;                  // 0x8: frame counter
    char padC[0x1C];
    char* mRiders[19];          // 0x28
    int mMode;                  // 0x74
    int mCount;                 // 0x78
    int pad7C;                  // 0x7C
    int f80;                    // 0x80
};

// The game singleton SSXApp (seg/seg_1FBE38's sApp / sGame; only the members this unit reads).
struct sGame {
    char pad_0x0[0xC];
    sAiRiderList* race;         // 0xC
    char pad_0x10[0x18];
    void* f28;                  // 0x28
};
struct sApp {
    char pad_0x0[0x84];
    sGame* game;                // 0x84
    char pad_0x88[0x38];
    cGameModeMan* GameModeMan;  // 0xC0 cSSXApp::GameModeMan (main/ssxapp.h)
};
extern sApp* SSXApp_UR __asm__("SSXApp");

static inline int ValidOr_UR(int v, int invalid, int def)
{
    if (v <= invalid)
        v = def;
    return v;
}

/**
 * Sets this computer rider's difficulty values for the race from its AI index (1-5) and the heat number.
 *
 * The level is the rider's getAIIndex() (1 if negative), the heat SSXApp->GameModeMan->iHeatNum. It sets
 * mPathDifficulty by updateRiderPathDifficulty(), mShouldTakeShortcuts for level 1 in the final heat
 * (cGameModeMan::kFinalHeat) and mShouldBeRandom in game modes kGAMEMODE_SLOPESTYLE, kGAMEMODE_TIMECHALLENGE and
 * kGAMEMODE_PNTSCHALLENGE, then calls setIndividualRiderDifficulty() with a profile difficulty setting
 * (cBENewPlayerInterface_getDifficultyLevel). Game events kGAMEEVENT_RIVALTIME and kGAMEEVENT_RIVALPOINTS force
 * mPathDifficulty to kPD_Easy and kPD_Hard. The
 * Super AI race rule (D_005308D0 bit 2, "kT_11SuperAI") then maxes both skills, enables shortcuts, sets the rider's
 * rubber-band thresholds to -100/100 with glue level AI_GLUE_SPEEDUP (+0xE4, mGlueStrengthLevel), mPathDifficulty to
 * kPD_Hard (levels 1-2) or kPD_Medium and returns; otherwise locations kLOCATION_ERA5 (+25%) and kLOCATION_CRA3 /
 * kLOCATION_DRA4 (+10%) raise mTrickDifficulty, capped at 1.
 */
void cComputer::updateRiderDifficulty()
{
    cRider* rider = this;
    int mode = SSXApp_UR->GameModeMan->iHeatNum;
    int aiIndex = rider->getAIIndex();
    int level = ValidOr_UR(aiIndex, -1, 1);
    mPathDifficulty = updateRiderPathDifficulty(level, mode);
    if (level == 1 && mode == cGameModeMan::kFinalHeat) {
        mShouldTakeShortcuts = 1;
    } else {
        mShouldTakeShortcuts = 0;
    }
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE) {
        mShouldBeRandom = 1;
    } else {
        mShouldBeRandom = 0;
    }
    setIndividualRiderDifficulty(level,
                                 ((cBENewPlayerInterface*)cBE::getBE()->getInterface(
            1))->getDifficultyLevel(cBENewRaceInterface_newRace.cGameMode == 0));
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALTIME) {
        mPathDifficulty = cComputer::kPD_Easy;
    } else if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_RIVALPOINTS) {
        mPathDifficulty = cComputer::kPD_Hard;
    }
    if ((cBERules_mRules.MyRules.Flags >> 2) & 1) {
        mTrickDifficulty = 1.0f;
        mRiderDifficulty = 100.0f;
        mShouldTakeShortcuts = 1;
        this->cGroundMotion::mRubberBandBehind = -100.0f;
        this->cGroundMotion::mRubberBandAhead = 100.0f;
        this->cGroundMotion::mGlueStrengthLevel = AI_GLUE_SPEEDUP;
        if (level == 1 || level == 2) {
            mPathDifficulty = cComputer::kPD_Hard;
        } else {
            mPathDifficulty = cComputer::kPD_Medium;
        }
        return;
    }
    if (iface->getLocationID() == kLOCATION_ERA5) {
        mTrickDifficulty += mTrickDifficulty * 0.25f;
    } else if (iface->getLocationID() == kLOCATION_CRA3
               || iface->getLocationID() == kLOCATION_DRA4) {
        mTrickDifficulty += mTrickDifficulty * 0.1f;
    }
    if (mTrickDifficulty > 1.0f) {
        mTrickDifficulty = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setAttributeLevels);
#ifdef SKIP_ASM
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);

/**
 * Sets every stat of the computer's rider to one level chosen by the current location.
 *
 * Reads the location DB's field 0x54 (segmentID, the peak) for the current race location
 * (cBENewRaceInterface_getLocationPeak1 on the new-race interface) and calls cBEStatInterface_setStatLevel for the
 * rider's AI index (rider vtable slot 7, getAIIndex) with level 7 on kPEAK_3, 4 on kPEAK_2 and 1 otherwise. Called from
 * cAI_initComputerRiders for each new computer.
 */
void cComputer::setAttributeLevels()
{
    cBEStatInterface* statInterface = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    void* newRaceInterface = cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_getLocationPeak1(newRaceInterface) == kPEAK_3)
    {
        statInterface->setStatLevel(getAIIndex(), 7);
    }
    else if (cBENewRaceInterface_getLocationPeak1(newRaceInterface) == kPEAK_2)
    {
        statInterface->setStatLevel(getAIIndex(), 4);
    }
    else
    {
        statInterface->setStatLevel(getAIIndex(), 1);
    }
}
#endif

//99.29% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("ai/computer", cComputer_initRiderDifficulty);
#ifdef SKIP_ASM
/**
 * Initialises this computer rider's difficulty by calling cComputer_updateRiderDifficulty().
 */
void cComputer::initRiderDifficulty()
{
    updateRiderDifficulty();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseGrabMain);
#ifdef SKIP_ASM
extern "C" int cComputer_chooseRandomUberGrab(cComputer* self, float t);
extern "C" int cComputer_chooseRandomTweakGrab(cComputer* self, float t);
extern "C" int cComputer_chooseRandomGrab(cComputer* self, float t);

/**
 * Picks the grab for a jump with the given air time: an uber, a tweak or a plain grab, tried in that order.
 *
 * Returns kNoGrab when the air time is 0.75 s or less, exactly 100 (getSpinCmd's value when the air predictor has no
 * landing), or under 1 s while the rider is heading for a rail (mToRail). Each kind is tried only when its
 * shouldRider*() roll passes and the kind before it found nothing.
 *
 * @param airTime  predicted air time left, in seconds (On Tour airTime)
 * @return the chosen grab slot (0-14), or kNoGrab for none
 */
int cComputer::chooseGrabMain(float airTime)
{
    int currentGrab = cComputerState::kNoGrab;
    int skip = mToRail != 0 && airTime < 1.0f;
    if (!skip && airTime > 0.75f && airTime != 100.0f)
    {
        if (shouldRiderUber()) currentGrab = chooseRandomUberGrab(airTime);
        if (currentGrab == cComputerState::kNoGrab)
        {
            if (shouldRiderTweak()) currentGrab = chooseRandomTweakGrab(airTime);
            if (currentGrab == cComputerState::kNoGrab)
            {
                if (shouldRiderGrab()) currentGrab = chooseRandomGrab(airTime);
            }
        }
    }
    return currentGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomGrab);
#ifdef SKIP_ASM
/**
 * Picks a random plain grab (slot 0-14) and times it against the air time; clears mIsUber and mIsTweak.
 *
 * Stores @p time in mGrabStartTime and reads the grab animation's marker times (cRiderAnimBase_getAIAnimEventTime keys 2 and 1,
 * divided by cRider_getGrabAnimSpeedScale()). When @p time is at least the key-2 time it sets mGrabEndTime = t -
 * key 2 and mHoldToLandTime = key 2 - key 1 and counts the grab in GrabHistoryCounter, which this function
 * never reads: the pick is purely random.
 *
 * @param time  air time available, in seconds (On Tour time)
 * @return the grab slot, or kNoGrab when its animation does not fit in the air time
 */
int cComputer::chooseRandomGrab(float time)
{
    cComputer* self = this;
    self->mIsUber = 0;
    self->mIsTweak = 0;
    self->mGrabStartTime = time;
    int idx = AIrand() % 15;
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    int anim = iface->getGrabAnim(self->getAIIndex(), idx);
    float spd = self->getGrabAnimSpeedScale();
    float grabTime = self->mRiderAnim->getAIAnimEventTime(anim, 2) / spd;
    float holdTime = self->mRiderAnim->getAIAnimEventTime(anim, 1) / spd;
    if (time < grabTime) return cComputerState::kNoGrab;
    self->mGrabEndTime = time - grabTime;
    self->mHoldToLandTime = grabTime - holdTime;
    if (idx != cComputerState::kNoGrab && idx < 15)
    {
        self->GrabHistoryCounter[idx]++;
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomTweakGrab);
#ifdef SKIP_ASM
/**
 * Picks the least-used tweak grab (slots 1-14) whose animation fits in the air time and sets mIsTweak.
 *
 * Skips slots with no tweak animation (kAID_Invalid) and, while the rider's uber timer runs, slots that also have an
 * uber variant (only checked when mUberFlags bit 0 is set). A slot fits when its tweak's key-2 time plus the plain
 * grab's key-1 time is under @p time; the lowest TweakHistoryCounter wins (the first one on ties), gets mGrabEndTime
 * and mHoldToLandTime and is counted. Clears mIsUber; mIsTweak is left as it was when nothing fits.
 *
 * @param time  air time available, in seconds (On Tour time)
 * @return the tweak slot, or kNoGrab when none fits
 */
int cComputer::chooseRandomTweakGrab(float time)
{
    cComputer* self = this;
    self->mIsUber = 0;
    self->mGrabStartTime = time;
    int found = cComputerState::kNoGrab;
    int best = 10000;
    int i = 1;
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    float spd = self->getGrabAnimSpeedScale();
    for (; i < 15; i++)
    {
        int anim = iface->getTweakAnim(self->getAIIndex(), i);
        if (anim == kAID_Invalid)
            continue;
        int alt = (self->mUberFlags & 1)
            ? iface->getUberAnim(self->getAIIndex(), i, self->mUberLevel >= 5)
            : kAID_Invalid;
        if (0.0f < self->mUberTimer && alt != kAID_Invalid)
            continue;
        int anim2 = iface->getGrabAnim(self->getAIIndex(), i);
        float normalTime = self->mRiderAnim->getAIAnimEventTime(anim2, 1) / spd;
        float tweakHoldTime = self->mRiderAnim->getAIAnimEventTime(anim, 1) / spd;
        float tweakTime = self->mRiderAnim->getAIAnimEventTime(anim, 2) / spd;
        float sum = tweakTime + normalTime;
        if (sum < time && self->TweakHistoryCounter[i] < best)
        {
            self->mIsTweak = 1;
            found = i;
            self->mHoldToLandTime = tweakTime - tweakHoldTime;
            self->mGrabEndTime = time - sum;
            best = self->TweakHistoryCounter[i];
        }
    }
    if (found != cComputerState::kNoGrab && found < 15)
    {
        self->TweakHistoryCounter[found]++;
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomUberGrab);
#ifdef SKIP_ASM
/**
 * Picks the least-used uber grab (slots 0-14) whose animation fits in the air time and sets mIsUber.
 *
 * Fails at once unless the rider's uber timer (mUberTimer) is running. The animation is the slot's uber variant
 * (cBEBAGTInterface_getUberAnim, with a flag for mUberLevel >= 5) and slots without one (kAID_Invalid) are skipped; the
 * fit test, timing fields and counting are as in chooseRandomTweakGrab(), on UberHistoryCounter. Clears mIsTweak but
 * never clears mIsUber, so a failed call can leave an older value.
 *
 * @param time  air time available, in seconds (On Tour time)
 * @return the uber slot, or kNoGrab when none fits or no uber is available
 */
int cComputer::chooseRandomUberGrab(float time)
{
    cComputer* self = this;
    self->mIsTweak = 0;
    if (self->mUberTimer <= 0.0f)
        return cComputerState::kNoGrab;
    self->mGrabStartTime = time;
    int found = cComputerState::kNoGrab;
    int best = 10000;
    int i = 0;
    cBEBAGTInterface* iface = (cBEBAGTInterface*)cBE::getBE()->getInterface(6);
    float spd = self->getGrabAnimSpeedScale();
    for (; i < 15; i++)
    {
        int anim = iface->getUberAnim(self->getAIIndex(), i, self->mUberLevel >= 5);
        if (anim == kAID_Invalid)
            continue;
        int anim2 = iface->getGrabAnim(self->getAIIndex(), i);
        float normalTime = self->mRiderAnim->getAIAnimEventTime(anim2, 1) / spd;
        float uberHoldTime = self->mRiderAnim->getAIAnimEventTime(anim, 1) / spd;
        float uberTime = self->mRiderAnim->getAIAnimEventTime(anim, 2) / spd;
        float sum = uberTime + normalTime;
        if (sum < time && self->UberHistoryCounter[i] < best)
        {
            self->mIsUber = 1;
            found = i;
            self->mHoldToLandTime = uberTime - uberHoldTime;
            self->mGrabEndTime = time - sum;
            best = self->UberHistoryCounter[i];
        }
    }
    if (found != cComputerState::kNoGrab && found < 15)
    {
        self->UberHistoryCounter[found]++;
    }
    return found;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_resetCounters);
#ifdef SKIP_ASM
/**
 * Clears the three grab history tables: GrabHistoryCounter, UberHistoryCounter and TweakHistoryCounter (15
 * entries each).
 */
void cComputer::resetCounters()
{
    for (int i = 0; i < 15; i++)
    {
        GrabHistoryCounter[i] = 0;
        UberHistoryCounter[i] = 0;
        TweakHistoryCounter[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForReset);
#ifdef SKIP_ASM
// The rider's facing direction (mMatrix front row), returned by value: retail copies it out (lq / sq) for each use.
static inline t4Vector riderFacing_0010D1A0(cRider* rider) { return rider->mMatrix.row[1]; }

static inline float atan2_0010D1A0(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927f;
        } else {
            a -= 3.1415927f;
        }
    }
    return a;
}

static inline float wrap_0010D1A0(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Returns whether the computer rider should reset: it has been going the wrong way or has been stuck for too long.
 *
 * When the rider's mTargetID is negative (no target), mBadHeadingTime counts the calls in which the rider's PathHeading
 * is more than 60 degrees off its facing (mMatrix front row), else it is zeroed; 61 or more means wrong way. MS_Wipeout
 * (cRider_getMotionState) counts mWanderTime up and cancels wrong way; MS_Railslide with any bad-heading count returns
 * 1 at once; MS_Air or a PathDistXY under 1000 zeroes mWanderTime and, in MS_Air, returns 1 once the air predictor's
 * CurAirTime passes 30 s; anything else counts mWanderTime up. The result is wrong way or mWanderTime >= 223, and
 * outside CS_Wipeout (cRider_getControlState) only while mTargetID is negative.
 *
 * @return 1 when the rider should reset, else 0
 */
int cComputer::checkForReset()
{
    float ang = atan2_0010D1A0(riderFacing_0010D1A0(this).y,
                               riderFacing_0010D1A0(this).x);
    float headingDiff = wrap_0010D1A0(this->cGroundMotion::PathHeading - ang);
    if (mTargetID < 0) {
        if (__builtin_fabsf(headingDiff) > deg2rad(60.0f)) {
            mBadHeadingTime++;
        } else {
            mBadHeadingTime = 0;
        }
    } else {
        mBadHeadingTime = 0;
    }
    int wrong = mBadHeadingTime >= 61;
    if (static_cast<cRider*>(this)->getMotionState() == MS_Wipeout) {
        wrong = 0;
        mWanderTime++;
    } else if (static_cast<cRider*>(this)->getMotionState() == MS_Railslide && mBadHeadingTime > 0) {
        return 1;
    } else if (static_cast<cRider*>(this)->getMotionState() == MS_Air ||
               this->cGroundMotion::PathDistXY < 1000.0f) {
        mWanderTime = 0;
        wrong = 0;
        if (static_cast<cRider*>(this)->getMotionState() == MS_Air &&
            this->cGroundMotion::mAirPredictor->CurAirTime > 30.0f) {
            return 1;
        }
    } else {
        mWanderTime++;
    }
    int stuck = wrong || mWanderTime >= 223;
    if (static_cast<cRider*>(this)->getControlState() != CS_Wipeout) {
        stuck = stuck && mTargetID < 0;
    }
    return stuck;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_scorePath);
#ifdef SKIP_ASM
extern "C" float cComputer_calculateDifficultyScore(cComputer* self, bool a1, bool a2, bool a3);
extern "C" int cAI_aiRidersOnPath(cAI* self, cAIPath* path);
extern "C" float cRider_calculateAheadDist(cRider* self, int arg1);
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);


static inline int speedLimit_10D410(int kind)
{
    if (kind == 1) {
        return 20;
    }
    if (kind == 2) {
        return 40;
    }
    if (kind == 3) {
        return 60;
    }
    if (kind == 4) {
        return 80;
    }
    if (kind == 5) {
        return 100;
    }
    if (kind == 6) {
        return 120;
    }
    return 0;
}

/**
 * Scores an AI path as a route choice for this computer rider (route selection); higher is better.
 *
 * The path's flag word (+0x38) holds a shortcut bit (0), hard, medium and easy bits (1-3), a speed rule (bits 4-6,
 * cAIPath::tPathSpeed: PS_SpeedLimit at most, PS_SpeedMinimum at least) and a speed (bits 7-9: 20-120 km/h). A path
 * that fails calculateDifficultyScore(), is a shortcut the rider may not take or breaks the speed rule scores 0; one
 * over 5000 from the point 796 ahead of the rider scores -1, and the rival's current path 100. Otherwise it sums
 * weighted terms (each /22): nearness, the speed-rule value, how few other computer riders use the path, the difficulty
 * score, the shortcut bonus and, with mShouldBeRandom, a random term.
 *
 * @param tgt  the candidate path (On Tour cAIPath* CurrentPath)
 * @return the score: 0 unusable, -1 too far, 100 the rival's path, otherwise the weighted sum
 */
float cComputer::scorePath(cAIPath* tgt)
{
    float sc[7];
    cAI* ai = SSXApp->Game->AI;
    int flags = tgt->PathAttributes;
    int kind = (flags >> 7) & 7;
    int lvl = (flags >> 4) & 7;
    int solo = flags & 1;
    if (kind > 8) {
        kind = 0;
    }
    int isMedium = (flags >> 2) & 1;
    int isHard = (flags >> 1) & 1;
    int isEasy = (flags >> 3) & 1;
    float base = calculateDifficultyScore(isEasy, isMedium, isHard);
    if (base <= 0.0f) {
        return 0.0f;
    }
    if (mShouldTakeShortcuts == 0 && solo != 0) {
        return 0.0f;
    }
    float speed = Vec4Length(*(&this->cGroundMotion::mVelocity)) * 0.036f;
    if (lvl == cAIPath::PS_SpeedLimit) {
        if ((float)speedLimit_10D410(kind) < speed) {
            return 0.0f;
        }
    } else if (lvl == cAIPath::PS_SpeedMinimum) {
        if (speed < (float)speedLimit_10D410(kind)) {
            return 0.0f;
        }
    }
    cRider* rider = this;
    float len = Vec4Length(*(&rider->mVelocity));
    float total = 22.0f;
    float lookAheadSec = DivF(rider->calculateAheadDist(1), len);    // a standing rider (len 0): +max, as on the EE
    t4Vector pos = Vec4AddNoClobber(*(&this->cGroundMotion::mPosition),
            Vec4Scale(*(&this->cGroundMotion::mVelocity), lookAheadSec));
    t4Vector out;
    float distOut;
    cPath_intersectPath(tgt, &pos, &out, &distOut, 1);
    float distToPath = distOut;
    float distScore = 100.0f - distToPath * distToPath * 0.000016f;
    if (distScore < 0.0f) {
        distScore = 0.0f;
    }
    if (5000.0f < distToPath) {
        return -1.0f;
    }
    sc[0] = distScore * 0.22727273f;
    cRider* rider2 = this;
    if (rider2->PissedOff != 0 && ai->Riders[rider2->PissedAIIndex]->AIPath == tgt) {
        return 100.0f;
    }
    float zero = 0.0f;
    sc[1] = zero;
    float w = 1.0f / total;
    sc[2] = (float)lvl * (w * (1.0f / 3.0f));
    int n = ai->aiRidersOnPath(tgt);
    n -= ((char*)tgt) == (char*)this->cGroundMotion::AIPath;
    float occupiedScore;
    if (n <= 0) {
        occupiedScore = 100.0f;
    } else if (n == 1) {
        occupiedScore = 25.0f;
    } else {
        occupiedScore = zero;
    }
    w = 5.0f / total;
    sc[3] = occupiedScore * w;
    w = base / total;
    sc[4] = w;
    w = 5.0f / total;
    if (mShouldTakeShortcuts != 0 && solo != 0) {
        sc[5] = w * 100.0f;
    } else {
        sc[5] = 0.0f;
    }
    w = 2.0f / total;
    if (mShouldBeRandom != 0) {
        sc[6] = (float)(AIrand() % 100) * w;
    } else {
        sc[6] = 0.0f;
    }
    float sum = 0.0f;
    for (int i = 0; i < 7; i++) {
        sum += sc[i];
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_calculateDifficultyScore);
#ifdef SKIP_ASM
/**
 * Rates how well a path's difficulty flags suit this rider's mPathDifficulty; 0 means unsuitable.
 *
 * Path difficulty kPD_Easy, kPD_Medium and kPD_Hard require @p IsEasy, @p IsMedium and @p IsHard respectively. Any
 * other value passes only when (IsEasy == IsMedium) equals IsHard, an odd test that is unused in practice since
 * mPathDifficulty is always one of the three. A passing path scores (4 - number of flags set) * 33.3, so a path meant
 * for fewer levels scores higher.
 *
 * @param IsEasy  the path suits easy riders
 * @param IsMedium  the path suits medium riders
 * @param IsHard  the path suits hard riders
 * @return 33.3 to 99.9 for a suitable path, otherwise 0
 */
float cComputer::calculateDifficultyScore(bool IsEasy, bool IsMedium, bool IsHard)
{
    short pathDifficulty = mPathDifficulty;
    if (pathDifficulty == kPD_Easy)
    {
        if (!IsEasy)
            return 0.0f;
    }
    else if (pathDifficulty == kPD_Medium)
    {
        if (!IsMedium)
            return 0.0f;
    }
    else if (pathDifficulty == kPD_Hard)
    {
        if (!IsHard)
            return 0.0f;
    }
    else if ((IsEasy == IsMedium) != IsHard)
        return 0.0f;
    int n = 4;
    if (IsEasy)
        n--;
    if (IsMedium)
        n--;
    if (IsHard)
        n--;
    return n * 33.3f;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_myOpponentIndex);
#ifdef SKIP_ASM
/**
 * Finds this rider's opponent: the first rider in its relation table that is both valid and human.
 *
 * Scans the six mRelations entries of the rider, testing mValid and the +0x4 word, which cAI_RefreshGroupAI()
 * fills with that rider's isHuman().
 *
 * @return the opponent's index (0-5), or -1 when there is none
 */
int cComputer::myOpponentIndex()
{
    sRiderPair* relation = mRelations;
    for (int i = 0; i < 6; i++, relation++)
    {
        if (relation->mValid != 0 && relation->IsHuman != 0)
            return i;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_isFarBehind);
#ifdef SKIP_ASM
extern "C" cRider* cComputer_getRival(cComputer* self);

/**
 * Tells whether this computer rider trails its opponent by more than its rubber-band threshold.
 *
 * Compares the opponent's mDistToFinish minus this rider's with the rider's mRubberBandBehind (a negative
 * distance set by the difficulty code). Without an opponent (cComputer_getRival, the rider at myOpponentIndex())
 * it is not behind.
 *
 * @return true when the difference is below mRubberBandBehind, otherwise false
 */
bool cComputer::isFarBehind()
{
    cRider* opponent = getRival();
    if (opponent == 0)
        return false;
    float relDist = opponent->getDistanceLeft() - mDistToFinish;
    if (relDist < this->cGroundMotion::mRubberBandBehind)
        return true;
    return false;
}
#endif
//100%
INCLUDE_ASM("ai/computer", cComputer_isFarAhead);
#ifdef SKIP_ASM
/**
 * Tells whether this computer rider leads its opponent by more than its rubber-band threshold.
 *
 * Compares the opponent's mDistToFinish minus this rider's with the rider's mRubberBandAhead. Without an
 * opponent (cComputer_getRival, the rider at myOpponentIndex()) it is not ahead.
 *
 * @return true when the difference is above mRubberBandAhead, otherwise false
 */
bool cComputer::isFarAhead()
{
    cRider* opponent = getRival();
    if (opponent == 0)
        return false;
    float relDist = opponent->getDistanceLeft() - mDistToFinish;
    if (this->cGroundMotion::mRubberBandAhead < relDist)
        return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForAttack);
#ifdef SKIP_ASM
/**
 * Tells whether another rider is this computer rider's rival, the one it attacks rather than avoids.
 *
 * @param oppID  index of the other rider
 * @return 1 when the rider is after an opponent (PissedOff) and PissedAIIndex equals @p oppID, otherwise 0
 */
int cComputer::checkForAttack(int oppID)
{
    cRider* rider = this;
    int shouldAttack = 0;
    if (rider->PissedOff != 0) {
        shouldAttack = rider->PissedAIIndex == oppID;
    }
    return shouldAttack;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForBlock);
#ifdef SKIP_ASM
/**
 * Decides whether this computer rider should block an attack, keeping each decision for two seconds.
 *
 * While mBlockTimer runs it counts down by 1/60 and returns mShouldIBlock; a negative timer is reset to 0. Otherwise,
 * on every sixth AI tick, it looks for another human rider within 200 whose channel-1 animation category is
 * kANCAT_Punch; the first one found starts a 2 s timer with a 25% chance of blocking.
 *
 * @return nonzero when the rider should block now, otherwise 0
 */
int cComputer::checkForBlock()
{
    float blockTimer = mBlockTimer;
    if (blockTimer < 0.0f)
    {
        mBlockTimer = 0.0f;
        return 0;
    }
    if (0.0f < blockTimer)
    {
        mBlockTimer = blockTimer - 1.0f / 60.0f;
        return mShouldIBlock;
    }
    if (AITick() % 6 != 0)
        return 0;
    cAI* ai = SSXApp->Game->AI;
    int i;
    for (i = 0; i < ai->NumberOfRidersAllocated; i++)
    {
        if (i == getAIIndex())
            continue;
        if (!ai->Riders[i]->isHuman())
            continue;
        if (!(this->cGroundMotion::mRelations[i].mDistance < 200.0f))
            continue;
        if (ai->Riders[i]->mRiderAnim->getCurrentAnimCategory(1) != kANCAT_Punch)
            continue;
        unsigned int randomRoll = AIrand() % 100;
        int* pf = (int*)(&mShouldIBlock);
        *pf = (float)randomRoll < 25.0f;
        mBlockTimer = 2.0f;
        return mShouldIBlock;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForPunching);
#ifdef SKIP_ASM
static inline int id_0010DBF0(char* vvself)
{
    cComputer* vself = (cComputer*)vvself;
    cComputer* self = (cComputer*)vself;
    return self->getAIIndex();
}

static inline float atan2_0010DBF0(float y, float x, float pi)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707964f;
        }
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += pi;
        } else {
            a -= pi;
        }
    }
    return a;
}

static inline float wrap_0010DBF0(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline bool isAggr_0010DBF0(void* agg, int a, int b)
{
    return ((cBEAggressionInterface*)agg)->getAggression(a, b) >= kAGG_HARD;
}

/**
 * Picks a rider beside the computer to punch: returns true and the side when one is close, at the side and disliked.
 *
 * Runs only every 6th AI tick. For each other rider i (by rider index, skipping its own getAIIndex) whose
 * mRelations[i].mDistance is under 200 and whose bearing (mRelations[i].mAngle) is 30 to 150 degrees off the rider's
 * facing (mMatrix front row), and towards whom the aggression interface (cBEAggressionInterface_getAggression on
 * cBEAggressionInterface_getThis) gives kAGG_HARD or more, it takes the first one when LastPunchTick + 120 is before
 * the current AI tick, sets @p side and stores the tick in LastPunchTick.
 *
 * @param side  receives 1 when the rider is on the side of a positive angle difference, else 0
 * @return true when a target was found, else false
 */
// Taunt check: finds a close rider beside us (30..150 degrees off our heading) that we're aggressive towards,
// at most every 120 frames; *side tells which side it is on.
bool cComputer::checkForPunching(int* side)
{
    if (AITick() % 6 != 0)
        return false;
    cAI* ai = SSXApp->Game->AI;
    int i;
    for (i = 0; i < ai->NumberOfRidersAllocated; i++)
    {
        float pi = 3.1415927f;
        float lo = deg2rad(30.0f);
        float hi = deg2rad(150.0f);
        if (i == id_0010DBF0(((char*)this)))
            continue;
        cRider* rider = this;
        if (!(rider->mRelations[i].mDistance < 200.0f))
            continue;
        t4Vector facingForY = rider->mMatrix.row[1];
        t4Vector facingForX = rider->mMatrix.row[1];
        float ang = atan2_0010DBF0(facingForY.y, facingForX.x, pi);
        float angleDiff = wrap_0010DBF0(ang - this->cGroundMotion::mRelations[i].mAngle);
        float ad = __builtin_fabsf(angleDiff);
        if (!(lo < ad))
            continue;
        if (!(ad < hi))
            continue;
        void* agg = cBEAggressionInterface_getThis();
        if (!isAggr_0010DBF0(agg, id_0010DBF0(((char*)this)), i))
            continue;
        if (!(this->cGroundMotion::LastPunchTick + 120 < AITick()))
            continue;
        *side = 0.0f < angleDiff;
        this->cGroundMotion::LastPunchTick = AITick();
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getRival);
#ifdef SKIP_ASM
/**
 * Returns the computer's opponent rider: SSXApp->Game->AI's Riders[myOpponentIndex()], or 0 when it has none.
 *
 * @return the opponent's cRider, or 0
 */
cRider* cComputer::getRival()
{
    int i = myOpponentIndex();
    if (i < 0)
        return 0;
    return SSXApp->Game->AI->Riders[i];
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setupWarp);
#ifdef SKIP_ASM
/**
 * Returns the rubber-band time warp for the computer rider: above 1 when it is too far behind its opponent, below 1
 * when too far ahead.
 *
 * Returns 1.0 without an opponent (cComputer_getRival), when the rider's mGlueStrengthLevel is AI_GLUE_NONE, in an
 * online race (newRace.cGamePath == 2) or within 50000 of the finish (mDistToFinish). Otherwise d = the opponent's
 * distance left minus the rider's. When d < mRubberBandBehind (AI_GLUE_SPEEDUP and AI_GLUE_ALL) it returns (d - k) / k
 * + 1 times 1.1, with k = mRubberBandBehind; when d > mRubberBandAhead (AI_GLUE_SLOWDOWN and AI_GLUE_ALL) it returns
 * 0.909 / ((d - k2) / k2 + 1), with k2 = mRubberBandAhead; else 1.0. The new-race interface is fetched and not used.
 *
 * @return the desired time scale for cRider_updateTimeWarp
 */
float cComputer::setupWarp()
{
    cBE::getBE()->getInterface(0);
    cRider* rival = getRival();
    if (rival == 0) return 1.0f;
    cRider* rider = this;
    if (rider->mGlueStrengthLevel == AI_GLUE_NONE) return 1.0f;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) return 1.0f;
    if (rider->mDistToFinish < 50000.0f) return 1.0f;
    float warpVal;
    float relDist = rival->getDistanceLeft() - this->cGroundMotion::mDistToFinish;
    cRider* rider2 = this;
    float k = rider2->mRubberBandBehind;
    if (relDist < k && (rider2->mGlueStrengthLevel == AI_GLUE_SPEEDUP || rider2->mGlueStrengthLevel == AI_GLUE_ALL))
    {
        warpVal = ((relDist - k) / k + 1.0f) * 1.1f;
    }
    else
    {
        cRider* rider3 = this;
        float rubberAhead = rider3->mRubberBandAhead;
        if (rubberAhead < relDist
            && (rider3->mGlueStrengthLevel == AI_GLUE_SLOWDOWN || rider3->mGlueStrengthLevel == AI_GLUE_ALL))
        {
            warpVal = 1.0f / ((relDist - rubberAhead) / rubberAhead + 1.0f);
            warpVal *= 0.9090909f;
        }
        else
            warpVal = 1.0f;
    }
    return warpVal;
}
#endif
