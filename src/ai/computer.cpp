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
#include "path/basepath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "ai/ridermetrix.h"
#include "main/gamemode.h"
#include "path/pathsys.h"
#include "bx/math3d.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"

unsigned int AIrand();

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
extern "C" cComputer::tCruiseLogicFn cComputer_mCruiseLogic[4];
extern t4Vector t4vect_Origin;
extern "C" void cComputer_initRiderDifficulty(void* self);
extern "C" void cComputer_resetCounters(void* self);
extern "C" void* MEM_fill_8E88(void* dst, int value, int size) __asm__("MEM_fill");

// PORT: the unit later declares cComputer_Init without parameters; it takes the rider.
void cComputer_Init_self(char* self) __asm__("cComputer_Init");

/**
 * Resets a computer rider's AI state.
 *
 * Clears its trick flags, timers and counters (mGrabID and later mTargetID = -1), zeroes mStartJumpPos and
 * mEndJumpPos, runs cComputer_initRiderDifficulty, sets mAccuracy = 1.0, installs the cruise logic member-function
 * pointer (cruiseLogic = cComputer_mCruiseLogic[1]; On Tour cComputer::mCruiseLogic) with mCruiseLogicID = 1, clears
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
    cComputer_initRiderDifficulty(this);
    mTargetID = -1;
    mAccuracy = 1.0f;
    cruiseLogic = cComputer_mCruiseLogic[1];
    mCruiseLogicID = 1;
    do {
        MEM_fill_8E88(&GrabHistoryCounter[0], 0, 0x3C);
        MEM_fill_8E88(&UberHistoryCounter[0], 0, 0x3C);
        MEM_fill_8E88(&TweakHistoryCounter[0], 0, 0x3C);
    } while (0);
    cComputer_resetCounters(this);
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" float cComputer_setupWarp(void* self);
extern "C" void cRider_updateTimeWarp(void* self, float v);
int cRider_getControlState_A768(void*) __asm__("cRider_getControlState__FPv");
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
void cComputer::getControlCmd(tControlCmd* _cmd)
{
    MEM_fill(_cmd, 0, 8);
    if (!PC_HOOK_HANDLED(track_warp, static_cast<cRider*>(this))) // PC: an imported track's own catch-up (pc/tracks)
        updateTimeWarp(cComputer_setupWarp((char*)this));
    int state = cRider_getControlState_A768(static_cast<cRider*>(this));
    switch (state) {
    case CS_Cruise:
        getCruiseCmd(&_cmd->CruiseCmd);
        break;
    case CS_Prewind:
        getPrewindCmd(&_cmd->PrewindCmd);
        break;
    case CS_Gate:
        getGateCmd(&_cmd->GateCmd);
        break;
    case CS_NaturalAir:
        getNaturalAirCmd(&_cmd->NaturalAirCmd);
        break;
    case CS_Railslide:
        getRailslideCmd(&_cmd->RailslideCmd);
        break;
    case CS_Spin:
        getSpinCmd(&_cmd->SpinCmd);
        break;
    case CS_Wipeout:
        getWipeoutCmd(&_cmd->WipeoutCmd);
        break;
    case CS_BoardPress:
        getBoardPressCmd(&_cmd->BoardPressCmd);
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void cRiderHandler_writeToReplayFrame_A898(char*, void*) __asm__("cRiderHandler_writeToReplayFrame");

/**
 * Writes the AI rider into a replay frame: the rider handler state, then the computer state.
 *
 * Calls cRiderHandler_writeToReplayFrame, then the stream's first virtual (write) with the cComputerState block at
 * +0xDF0 (336 bytes, up to +0xF40: it includes mCruiseLogicID at +0xF38 but not the cruise-logic pointer at +0xF44,
 * which cComputer_readFromReplayFrame rebuilds).
 *
 * @param data      the replay frame stream written to (On Tour cReplayFramePtr* data)
 */
void cComputer::writeToReplayFrame(cBxReplayFrame* data)
{
    cRiderHandler_writeToReplayFrame_A898(((char*)this), data);
    data->write((const char*)&mDesiredSpeed, 336);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_readFromReplayFrame);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" cComputer::tCruiseLogicFn cComputer_mCruiseLogic_A8E8[4] __asm__("cComputer_mCruiseLogic");
extern "C" void cRiderHandler_readFromReplayFrame(void* self, void* src);

/**
 * Reads the AI rider back from a replay frame: the rider handler state, then the computer state.
 *
 * Calls cRiderHandler_readFromReplayFrame, then the stream's second virtual (read) into the cComputerState block at
 * +0xDF0 (336 bytes), and rebuilds the cruise-logic member-function pointer (+0xF44) from cComputer_mCruiseLogic[mCruiseLogicID]
 * (the short at +0xF38), as cComputer_setCruiseLogic does, since the saved pointer is not portable between runs.
 *
 * @param data  the replay frame stream read from (On Tour cReplayFramePtr* data)
 */
void cComputer::readFromReplayFrame(cBxReplayFrame* data)
{
    cRiderHandler_readFromReplayFrame(((char*)this), data);
    data->read((char*)&mDesiredSpeed, 336);
    short state = mCruiseLogicID;
    cruiseLogic = cComputer_mCruiseLogic_A8E8[state];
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
 * +0xF44 (set from cComputer_mCruiseLogic), with the command. cComputer_getControlCmd calls it.
 *
 * @param cruiseCmd  the cruise command
 */
void cComputer::getCruiseCmd(tCruiseCmd* cruiseCmd)
{
    int punchRight;
    cruiseCmd->Reset = cComputer_checkForReset(this);
    mToRail = 0;
    if (cComputer_checkForPunching(this, &punchRight)) {
        if (punchRight)
            cruiseCmd->AttackRight = 1;
        else
            cruiseCmd->AttackLeft = 1;
    } else if (cComputer_checkForBlock(this)) {
        cruiseCmd->AttackRight = 1;
        cruiseCmd->AttackLeft = 1;
    }
    (this->*cruiseLogic)(cruiseCmd);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getPrewindCmd);
#ifdef SKIP_ASM
extern "C" float cComputer_calcTurn_AA70(void*, t4Vector*) __asm__("cComputer_calcTurn");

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
void cComputer::getPrewindCmd(tPrewindCmd* cmd)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* trk = rider->AIPath;
    int n = trk->getEventsInRange(rider->PrevPathParam, rider->PathParam + 50.0f, buf, 12);
    const int kNoJumpEvent = -1; // sel: no jump event in range
    int sel = kNoJumpEvent;
    if (Vec4Length(mVelocity) < mDesiredSpeed - 138.88890075683594f)
        cmd->BoostHeld = 1;
    if (mToPipe) {
        t4Vector jumpSpan = Vec4SubNoClobber(mEndJumpPos, mStartJumpPos);
        t4Vector fromJumpStart = Vec4SubNoClobber(mPosition,
                mStartJumpPos);
        if (Vec4Length(fromJumpStart) < Vec4Length(jumpSpan) - 50.0f)
            cmd->JumpHeld = 1;
        return;
    }
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_Jump) {
            sel = i;
            cmd->JumpHeld = 1;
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
        cmd->PrewindTurn = (int)(cComputer_calcTurn_AA70(((char*)this), &toTarget) * 31.0f);
    }
    cmd->PrewindSpin = (int)(ctl[18] * 31.0f);
    cmd->PrewindFlip = (int)(ctl[19] * 31.0f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cComputer_getBoardPressCmd);
#ifdef SKIP_ASM

extern "C" int cComputer_checkForBoardPress(cComputer*, int*);
extern "C" float cComputer_calcTurn(void*, t4Vector*);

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
void cComputer::getBoardPressCmd(tBoardPressCmd* cmd)
{
    int flag;
    int pressMarkerFound = checkForBoardPress(&flag);
    float pressDir = 1.0f;
    if (flag)
        pressDir = -1.0f;
    {
        t4Vector targetPos = calculateTargetPos();
        cmd->CruiseTurn = (int)(cComputer_calcTurn(((char*)this), &targetPos) * 31.0f);
    }
    if (pressMarkerFound) {
        cmd->BoardPress = (int)(pressDir * 31.0f);
        t4Vector sideAxis = mMatrix.row[0];
        float z = sideAxis.z + sideAxis.z;
        float y = clamp_AD78(z, -1.0f, 1.0f);
        if (AbsF(y) > 0.1f)
            cmd->RailBalance = (int)(y * 31.0f);
    } else {
        cmd->BoardPress = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getRailslideCmd);
#ifdef SKIP_ASM

extern "C" int cComputer_checkForJumpEvent(cComputer* self, float* speed, int* below, int* o3, int* o4, int* o5, int* o6);
extern "C" void cComputer_setupPrewindState_AED8(char*, int, int, int, int) __asm__("cComputer_setupPrewindState");
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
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
void cComputer::getRailslideCmd(tRailslideCmd* cmd)
{
    int below, toPipe, toRail, isSpin, isFlip, ok;
    int jumpEvent = checkForJumpEvent((float*)(&mDesiredSpeed), &below, &toPipe, &toRail, &isSpin, &isFlip);
    mToRail = toRail;
    *(unsigned int*)cmd |= 0x1FE0000;
    if (jumpEvent && below) {
        *(unsigned int*)cmd |= 0x6000;
        cComputer_setupPrewindState_AED8(((char*)this), isSpin, isFlip, toRail, toPipe);
        return;
    }
    t4Vector sideAxis = mMatrix.row[0];
    float z = sideAxis.z + sideAxis.z;
    float y = clamp_AED8(z, -1.0f, 1.0f);
    if (AbsF(y) > 0.1f)
        cmd->RailBalance = (int)(y * 31.0f);
    cRider* rider = this;
    if ((unsigned int)(rider->RailslideMode - kRSM_FS) >= 2 &&
        cRiderAnimBase_getCurrentAnimCategory(rider->mRiderAnim, 2) != kANCAT_RailSpin) {
        float spinSign = (mSpinAxis < 0.0f) ? 1.0f : -1.0f;
        cmd->RailSpin = (int)(spinSign * 31.0f);
    }
    int speedMarkerFound = checkForSpeedZone((float*)(&mDesiredSpeed), &ok);
    float len = Vec4Length(mVelocity);
    if (speedMarkerFound && ok && len < mDesiredSpeed - 138.88890075683594f)
        *(unsigned int*)cmd |= 0x10000;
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
    mRiderHandler->predictSpinSec(&spinCur, &spinNext);
    mRiderHandler->predictFlipSec(&flipCur, &flipNext);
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

extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);
extern "C" void cComputer_setupEndSpin(cComputer*, float);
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
int cComputer::getSpinCmd(tSpinCmd* cmd)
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
        cmd->Reset = 1;
    } else {
        if (mIsGonnaMessUp == 0) {
            setupEndSpin(gap);
            if (mGrabEndTime <= 0.0f)
                mGrabEndTime = 15.0f;
            if (mIsNaturalAir) {
                mGrabEndTime = gap;
                mIsNaturalAir = 0;
            } else if (mGrabID == cComputerState::kNoGrab && gap > 0.5f && gap < mGrabEndTime &&
                       cRiderAnimBase_getCurrentAnimCategory(mRiderAnim, 2)
                           != kANCAT_Uber) {
                mGrabID = cComputer_chooseGrabMain(((char*)this), gap);
            } else {
                int stop = 0;
                if (mToRail && gap < 1.0f)
                    stop = 1;
                if (stop) {
                    mIsTweak = 0;
                    mGrabID = cComputerState::kNoGrab;
                } else if (gap <= mHoldToLandTime + 0.30000001192092896f ||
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
        cmd->SpinAdjust = (int)(ctl[18] * 31.0f);
        cmd->FlipAdjust = (int)(ctl[19] * 31.0f);
        cmd->GrabID = mGrabID;
        if (mIsUber)
            cmd->Tweak = 1;
        else if (mIsTweak)
            cmd->Tweak = 1;
        else
            cmd->Tweak = 0;
        if (mToRail == true)
            SetW12_B250(cmd, -0x1F);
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.

extern "C" float cComputer_calcTurn_B590(void*, t4Vector*) __asm__("cComputer_calcTurn");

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
void cComputer::getNaturalAirCmd(tNaturalAirCmd* cmd)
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
        cmd->CruiseTurn = (int)(-cComputer_calcTurn_B590(((char*)this), &targetPos) * 31.0f);
        mGrabID = cComputerState::kNoGrab;
    }
    cmd->GrabID = mGrabID;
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
void cComputer::getWipeoutCmd(tWipeoutCmd* controlCmd)
{
    controlCmd->Reset = cComputer_checkForReset(this);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_getGateCmd);
#ifdef SKIP_ASM
extern "C" int AITick();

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
void cComputer::getGateCmd(tGateCmd* cmd)
{
    float framesLeft = 180.0f - (float)AITick();
    float th = 33.0f;
    th -= (float)((getAIIndex() - 1) * 10);
    if (framesLeft < th && getAIIndex() < 4) {
        cmd->Anticipate = 0x1F;
        return;
    }
    if (framesLeft < 72.0f && getAIIndex() < 3) {
        cmd->Anticipate = -0x1F;
        return;
    }
    if (AITick() % 20 == 0) {
        unsigned int randVal = AIrand();
        float* ctlSpeed = (float*)(&mDesiredSpeed);
        *ctlSpeed = (float)randVal * 0.009999999776482582f;
        if ((AIrand() & 1) == 0)
            mDesiredSpeed = -mDesiredSpeed;
    }
    cmd->Anticipate = (int)(mDesiredSpeed * 31.0f);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_checkForJumpEvent);
#ifdef SKIP_ASM


extern "C" t4Vector cPath_getPathPos(cAIPath*, int, float);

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
bool cComputer::checkForJumpEvent(float* approachSpeed, int* below, int* toPipe, int* toRail, int* isSpin, int* isFlip)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* trk = rider->AIPath;
    int n = trk->getEventsInRange(rider->PrevPathParam, rider->PathParam + 300.0f, buf, 12);
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_Jump) {
            int fl = buf[i].Arg;
            *approachSpeed = (float)(fl >> 4) * 27.777780532836914f;
            *toPipe = (fl >> 3) & 1;
            *toRail = (fl >> 2) & 1;
            *isSpin = (fl >> 1) & 1;
            *isFlip = fl & 1;
            *below = (buf[i].ParamStart <= PathParam) ? 1 : 0;
            *(&mStartJumpPos) = cPath_getPathPos(trk, 0, buf[i].ParamStart);
            *(&mEndJumpPos) = cPath_getPathPos(trk, 0, buf[i].ParamEnd);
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
bool cComputer::checkForSpeedZone(float* out, int* ok)
{
    tPathEventNode buf[12];
    cRider* rider = this;
    cAIPath* track = rider->AIPath;
    int n = track->getEventsInRange(rider->PrevPathParam, rider->PathParam + 600.0f, buf, 12);
    for (int i = 0; i < n; i++) {
        if (buf[i].Type == PE_SpeedZone) {
            *out = (float)buf[i].Arg * 27.777780532836914f;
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
extern "C" float fCos(float);
extern "C" float func_0031C228(float);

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
        float bestScore = 10000000000.0f;
        float aScore;
        int shouldAttack;
        int i;
        for (i = 0; i < 6; i++) {
            if (static_cast<cRider*>(this)->mRelations[i].mValid == 0)
                continue;
            aScore = static_cast<cRider*>(this)->mRelations[i].mDistance;
            if (aScore > kAIMaxTargetDist)
                continue;
            shouldAttack = cComputer_checkForAttack(((char*)this), i);
            float del = static_cast<cRider*>(this)->mRelations[i].mAngle -
                        Atan2_BD10(Fwd_BD10(static_cast<cRider*>(this)).y,
                                   Fwd_BD10(static_cast<cRider*>(this)).x);
            float cosDelta = fCos(del - Floor_BD10(del * 0.15915493667125702f + 0.5f) * 6.2831854820251465f);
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

struct sObj_BFA8 {
    char pad[0xE0C];
    int fE0C;
    int fE10;
    int fE14;
    int fE18;
    int fE1C;
    int fE20;
    char padE24[0x14];
    float fE38;
    float fE3C;
};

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
void cComputer::setupCrouch(void* cmd)
{
    tCruiseCmd* crouchCmd = (tCruiseCmd*)cmd;
    float len = Vec4Length(mVelocity);
    float pressAmount = 0.97f;
    if (len < 833.3334350585938f)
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
void cComputer::setupRecklessCrouch(void* cmd)
{
    tCruiseCmd* crouchCmd = (tCruiseCmd*)cmd;
    float len = Vec4Length(*(&mVelocity));
    float pressAmount = 0.97f;
    if (len < 833.3334350585938f)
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_C258(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_getLocationID(void* iface);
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
        if (cBENewRaceInterface_getLocationID(cBE_getInterface_C258(cBE_getBE(), 0)) != 0xE) {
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
        mTrickDifficulty = 86.9153976f;
        mRubberBandBehind = -49670.1406f;
        mRubberBandAhead = 47500.0f;
        mGlueStrengthLevel = 0;
        break;
    case 2:
        mRiderDifficulty = 80.3891449f;
        mTrickDifficulty = 79.5998383f;
        mRubberBandBehind = -70000.0f;
        mRubberBandAhead = 45000.0f;
        mGlueStrengthLevel = 1;
        break;
    case 3:
        mRiderDifficulty = 51.007576f;
        mTrickDifficulty = 68.9012375f;
        mRubberBandBehind = -81571.1797f;
        mRubberBandAhead = 40000.0f;
        mGlueStrengthLevel = 1;
        break;
    case 4:
        mRiderDifficulty = 46.6018982f;
        mTrickDifficulty = 56.8430748f;
        mRubberBandBehind = -80321.1797f;
        mRubberBandAhead = 37500.0f;
        mGlueStrengthLevel = 1;
        break;
    case 5:
        mRiderDifficulty = 14.000701f;
        mTrickDifficulty = 42.4410439f;
        mRubberBandBehind = -92500.0f;
        mRubberBandAhead = 32500.0f;
        mGlueStrengthLevel = 1;
        break;
    }
    if (mode == 0) {
        switch (level) {
        case 1:
            mRiderDifficulty = 100.0f;
            mTrickDifficulty = 83.8930817f;
            mRubberBandAhead = 45000.0f;
            break;
        case 2:
            mRiderDifficulty = 55.8049736f;
            mTrickDifficulty = 64.6436768f;
            mRubberBandAhead = 42500.0f;
            break;
        case 3:
            mRiderDifficulty = 40.2501869f;
            mTrickDifficulty = 60.0044975f;
            mRubberBandAhead = 37500.0f;
            break;
        case 4:
            mRiderDifficulty = 15.5423021f;
            mTrickDifficulty = 52.0049553f;
            mRubberBandAhead = 32500.0f;
            break;
        case 5:
            mRiderDifficulty = 7.95483208f;
            mTrickDifficulty = 35.0202637f;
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
            mRiderDifficulty = 84.9981003f;
            mTrickDifficulty = 82.6824875f;
            mRubberBandAhead = 47500.0f;
            break;
        case 3:
            mRiderDifficulty = 74.9987259f;
            mTrickDifficulty = 70.8223801f;
            mRubberBandAhead = 40000.0f;
            break;
        case 4:
            mRiderDifficulty = 54.9958344f;
            mTrickDifficulty = 59.9440651f;
            mRubberBandAhead = 37500.0f;
            break;
        case 5:
            mRiderDifficulty = 29.9814339f;
            mTrickDifficulty = 46.9987717f;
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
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
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" short cComputer_updateRiderPathDifficulty(void* self, int level, int mode);
extern "C" int cBENewRaceInterface_getLocationID(void* iface);
extern "C" int cBENewPlayerInterface_getDifficultyLevel(void* iface, int flag);
void cComputer_setIndividualRiderDifficulty_UR(void* self, int level, int mode) __asm__("cComputer_setIndividualRiderDifficulty");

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
    mPathDifficulty = cComputer_updateRiderPathDifficulty(this, level, mode);
    if (level == 1 && mode == cGameModeMan::kFinalHeat) {
        mShouldTakeShortcuts = 1;
    } else {
        mShouldTakeShortcuts = 0;
    }
    cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_SLOPESTYLE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_PNTSCHALLENGE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE) {
        mShouldBeRandom = 1;
    } else {
        mShouldBeRandom = 0;
    }
    cComputer_setIndividualRiderDifficulty_UR(this, level,
            cBENewPlayerInterface_getDifficultyLevel(cBE_getInterface_Fv(cBE_getBE(), 1),
            cBENewRaceInterface_newRace.cGameMode == 0));
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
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
    if (cBENewRaceInterface_getLocationID(iface) == kLOCATION_ERA5) {
        mTrickDifficulty += mTrickDifficulty * 0.25f;
    } else if (cBENewRaceInterface_getLocationID(iface) == kLOCATION_CRA3
               || cBENewRaceInterface_getLocationID(iface) == kLOCATION_DRA4) {
        mTrickDifficulty += mTrickDifficulty * 0.10000000149011612f;
    }
    if (mTrickDifficulty > 1.0f) {
        mTrickDifficulty = 1.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_setAttributeLevels);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);
extern "C" void cBEStatInterface_setStatLevel(void* iface, int a1, int a2);

struct sVEntry10C9A8 { short delta; short index; int (*fn)(void*); };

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
    void* statInterface = cBE_getInterface_Fv(cBE_getBE(), 3);
    void* newRaceInterface = cBE_getInterface_Fv(cBE_getBE(), 0);
    if (cBENewRaceInterface_getLocationPeak1(newRaceInterface) == kPEAK_3)
    {
        cBEStatInterface_setStatLevel(statInterface, getAIIndex(), 7);
    }
    else if (cBENewRaceInterface_getLocationPeak1(newRaceInterface) == kPEAK_2)
    {
        cBEStatInterface_setStatLevel(statInterface, getAIIndex(), 4);
    }
    else
    {
        cBEStatInterface_setStatLevel(statInterface, getAIIndex(), 1);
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
extern "C" int cComputer_shouldRiderUber(void* self);
extern "C" int cComputer_shouldRiderTweak(void* self);
extern "C" int cComputer_shouldRiderGrab(void* self);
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
        if (cComputer_shouldRiderUber(this)) currentGrab = chooseRandomUberGrab(airTime);
        if (currentGrab == cComputerState::kNoGrab)
        {
            if (cComputer_shouldRiderTweak(this)) currentGrab = chooseRandomTweakGrab(airTime);
            if (currentGrab == cComputerState::kNoGrab)
            {
                if (cComputer_shouldRiderGrab(this)) currentGrab = chooseRandomGrab(airTime);
            }
        }
    }
    return currentGrab;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cComputer_chooseRandomGrab);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" unsigned short cBEBAGTInterface_getGrabAnim(void* self, int a1, int a2);
extern "C" float cRiderAnimBase_getAIAnimEventTime(char* self, int a1, int frame);

struct sVEntry10CBE0 { short delta; short index; int (*fn)(void*); };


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
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 6);
    int anim = cBEBAGTInterface_getGrabAnim(iface, self->getAIIndex(), idx);
    float spd = self->getGrabAnimSpeedScale();
    float grabTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 2) / spd;
    float holdTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 1) / spd;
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
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" unsigned short cBEBAGTInterface_getGrabAnim(void* self, int a1, int a2);
extern "C" int cBEBAGTInterface_getTweakAnim(void* self, int a1, int a2);
extern "C" int cBEBAGTInterface_getUberAnim(void* self, int a1, int a2, int a3);
extern "C" float cRiderAnimBase_getAIAnimEventTime(char* self, int a1, int frame);

struct sVEntry10CD20 { short delta; short index; int (*fn)(void*); };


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
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 6);
    float spd = self->getGrabAnimSpeedScale();
    for (; i < 15; i++)
    {
        int anim = cBEBAGTInterface_getTweakAnim(iface, self->getAIIndex(), i);
        if (anim == kAID_Invalid)
            continue;
        int alt = (self->mUberFlags & 1)
            ? cBEBAGTInterface_getUberAnim(iface, self->getAIIndex(), i,
                                           self->mUberLevel >= 5)
            : kAID_Invalid;
        if (0.0f < self->mUberTimer && alt != kAID_Invalid)
            continue;
        int anim2 = cBEBAGTInterface_getGrabAnim(iface, self->getAIIndex(), i);
        float normalTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim2, 1) / spd;
        float tweakHoldTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 1) / spd;
        float tweakTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 2) / spd;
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
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" unsigned short cBEBAGTInterface_getGrabAnim(void* self, int a1, int a2);
extern "C" int cBEBAGTInterface_getUberAnim(void* self, int a1, int a2, int a3);
extern "C" float cRiderAnimBase_getAIAnimEventTime(char* self, int a1, int frame);

struct sVEntry10CF68 { short delta; short index; int (*fn)(void*); };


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
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 6);
    float spd = self->getGrabAnimSpeedScale();
    for (; i < 15; i++)
    {
        int anim = cBEBAGTInterface_getUberAnim(iface, self->getAIIndex(), i, self->mUberLevel >= 5);
        if (anim == kAID_Invalid)
            continue;
        int anim2 = cBEBAGTInterface_getGrabAnim(iface, self->getAIIndex(), i);
        float normalTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim2, 1) / spd;
        float uberHoldTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 1) / spd;
        float uberTime = cRiderAnimBase_getAIAnimEventTime((char*)self->mRiderAnim, anim, 2) / spd;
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
struct sComputer_0010D170
{
    char pad[0xE7C];
    int a[15];
    int b[15];
    int c[15];
};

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
extern "C" float func_0031C228(float x);


// The rider's facing direction (mMatrix front row), returned by value: retail copies it out (lq / sq) for each use.
static inline t4Vector riderFacing_0010D1A0(cRider* rider) { return rider->mMatrix.row[1]; }

static inline float atan2_0010D1A0(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707963705062866f;
        }
        return -1.5707963705062866f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927410125732f;
        } else {
            a -= 3.1415927410125732f;
        }
    }
    return a;
}

static inline float wrap_0010D1A0(float x)
{
    return x - FloorF(x * 0.15915493667125702f + 0.5f) * 6.2831854820251465f;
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
        if (__builtin_fabsf(headingDiff) > 1.047197699546814f) {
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
extern "C" float cComputer_calculateDifficultyScore(cComputer* self, int a1, int a2, int a3);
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
    float speed = Vec4Length(*(&this->cGroundMotion::mVelocity)) * 0.035999998450279236f;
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
    float distScore = 100.0f - distToPath * distToPath * 1.5999999959603883e-05f;
    if (distScore < 0.0f) {
        distScore = 0.0f;
    }
    if (5000.0f < distToPath) {
        return -1.0f;
    }
    sc[0] = distScore * 0.22727273404598236f;
    cRider* rider2 = this;
    if (rider2->PissedOff != 0 && ai->Riders[rider2->PissedAIIndex]->AIPath == tgt) {
        return 100.0f;
    }
    float zero = 0.0f;
    sc[1] = zero;
    float w = 1.0f / total;
    sc[2] = (float)lvl * (w * 0.3333333432674408f);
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
float cComputer::calculateDifficultyScore(int IsEasy, int IsMedium, int IsHard)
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
    return n * 33.29999923706055f;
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
extern "C" cRider* cComputer_getRival(cComputer* self);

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
extern "C" int AITick();
extern "C" int cRiderAnimBase_getCurrentAnimCategory(void*, int);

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
        mBlockTimer = blockTimer - 0.01666666753590107f;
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
        if (cRiderAnimBase_getCurrentAnimCategory(ai->Riders[i]->mRiderAnim, 1) != kANCAT_Punch)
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
extern "C" int cBEAggressionInterface_getAggression(void* self, int a, int b);
void* cBEAggressionInterface_getThis();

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
            return 1.5707963705062866f;
        }
        return -1.5707963705062866f;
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
    return x - FloorF(x * 0.15915493667125702f + 0.5f) * 6.2831854820251465f;
}

static inline bool isAggr_0010DBF0(void* agg, int a, int b)
{
    return cBEAggressionInterface_getAggression(agg, a, b) >= kAGG_HARD;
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
        float pi = 3.1415927410125732f;
        float lo = 0.5235988497734070f;
        float hi = 2.6179940700531006f;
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
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");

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
    cBE_getInterface_Fv(cBE_getBE(), 0);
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
        warpVal = ((relDist - k) / k + 1.0f) * 1.100000023841858f;
    }
    else
    {
        cRider* rider3 = this;
        float rubberAhead = rider3->mRubberBandAhead;
        if (rubberAhead < relDist
            && (rider3->mGlueStrengthLevel == AI_GLUE_SLOWDOWN || rider3->mGlueStrengthLevel == AI_GLUE_ALL))
        {
            warpVal = 1.0f / ((relDist - rubberAhead) / rubberAhead + 1.0f);
            warpVal *= 0.9090908765792847f;
        }
        else
            warpVal = 1.0f;
    }
    return warpVal;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventReaction);
#ifdef SKIP_ASM
extern "C" int AITick();

/**
 * Flags a rider reaction (positive, uber, negative...) to show for a while, or clears it.
 *
 * With @p mode 0 (On Tour kREACT_None) ReactionEventType (+0x358) is cleared and ReactionEventTick (+0x354) set to -1. Otherwise
 * ReactionEventType = @p mode and ReactionEventTick = AITick (AITick) + (int)(@p forceDelaySec * 60), so the reaction lasts @p forceDelaySec seconds
 * of 60 Hz ticks. On Tour's eReactionType: 1 Pos, 2 UberPos, 3 EarnComboPos, 4 Neg, 5 UberOn, 6 UberOff.
 *
 * @param mode  the reaction (On Tour eReactionType react); 0 clears it
 * @param forceDelaySec  how long it lasts, in seconds (On Tour forceDelaySec)
 */
void cRider::flagEventReaction(int mode, float forceDelaySec)
{
    int reactionTick;
    if (mode == 0)
    {
        reactionTick = -1;
        ReactionEventType = 0;
    }
    else
    {
        int frames = (int)(forceDelaySec * 60.0f);
        reactionTick = AITick() + frames;
        ReactionEventType = mode;
    }
    ReactionEventTick = reactionTick;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventBoostPowerUp);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cBE_getBE();
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" float cBEStatInterface_getTrickAttrib(void* iface, int rider, int b);
extern "C" void cSSXAudio_BoostBar(void* mgr, void* rider, float cur, float amt);
extern "C" void cRider_flagEventReaction(cRider* self, int mode, float t);

static inline float clamp_10E098(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

/**
 * Adds an amount to the rider's boost meter (+0x2F8, kept in 0-1) and handles the uber unlock at a full
 * meter.
 *
 * Does nothing in kBOOST_Off (mBoostMode) or for a zero amount. A gain first calls a BE stat getter
 * (cBEStatInterface_getTrickAttrib, result unused) and is dropped unless @p mask shares a bit with mBoostSourceMask. It
 * notifies the audio system (cSSXAudio_BoostBar), then clamps. A gain that fills the meter with uber enabled
 * (mUberFlags) shows HUD message 5 when mUberTimer is 0, raises an mUberLevel of 0 or less by one and, at levels 1-9,
 * makes mUberTimer at least 20; a loss below eUS_SuperUberMax stops mUberTimer.
 *
 * @param mask  boost source flags (On Tour powerSourceFlags), tested against mBoostSourceMask for a gain
 * @param amt  amount to add, negative to drain (On Tour powerUp)
 */
void cRider::flagEventBoostPowerUp(int mask, float amt)
{
    if (mBoostMode == kBOOST_Off)
        return;
    float floatZero = 0.0f;
    if (amt == floatZero)
        return;
    if (amt > floatZero)
    {
        cBEStatInterface_getTrickAttrib(cBE_getInterface_Fv(cBE_getBE(), 3), mAIIndex, mStatsIndex);
        if ((mask & mBoostSourceMask) == 0)
            return;
    }
    cSSXAudio_BoostBar(cAudioInterface_bxAudio(), this, BoostPowerBar, amt);
    BoostPowerBar = clamp_10E098(BoostPowerBar + amt, floatZero, 1.0f);
    if (BoostPowerBar == 1.0f && amt > floatZero && mUberFlags != 0)
    {
        if (mUberTimer == floatZero)
            this->flagEventReaction(5, floatZero);
        if (mUberLevel <= 0)
            mUberLevel += 1;
        if (mUberLevel >= 1 && mUberLevel <= 9)
        {
            mUberTimer = MaxOf(mUberTimer, 20.0f);
        }
    }
    else if (amt < 0.0f && mUberLevel < eUS_SuperUberMax)
    {
        mUberTimer = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventBump);
#ifdef SKIP_ASM

extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_RiderCollision(void* snd, void* a, void* b);
extern "C" void cSSXAudio_SpeakRiderHit(void* snd, void* a, void* b, int c, int d);
void* cBEAggressionInterface_getThis();
extern "C" void cBEAggressionInterface_applyAggression(void* agg, int a, int b, int c);

/**
 * Reacts to a light bump from another rider: collision sound and a mild aggression event.
 *
 * Plays the rider-collision sound (cSSXAudio_RiderCollision, On Tour cSSXAudio::RiderCollision) and cSSXAudio_SpeakRiderHit(audio, attacker,
 * self, 1, 0), then reports aggression behaviour 0 (kAGG_MILDCONTACT) from @p attacker against @p self to cBEAggressionInterface_applyAggression (On Tour
 * cBEAggressionInterface::applyAggression). Each rider's id comes from its cBeing vtable (+0x6C0) slot 7 (On Tour
 * cBeing::getAIIndex).
 *
 * @param attacker  the rider that did the bumping (On Tour attacker)
 */
void cRider::flagEventBump(cRider* attacker)
{
    cSSXAudio_RiderCollision(cAudioInterface_bxAudio(), this, attacker);
    cSSXAudio_SpeakRiderHit(cAudioInterface_bxAudio(), attacker, this, 1, 0);
    void* agg = cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    cBEAggressionInterface_applyAggression(agg, rb, getAIIndex(), 0);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventBumpKnockdown);
#ifdef SKIP_ASM

extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_RiderCollision(void* snd, void* a, void* b);
extern "C" void cSSXAudio_SpeakRiderHit(void* snd, void* a, void* b, int c, int d);
void* cBEAggressionInterface_getThis();
extern "C" void cBEAggressionInterface_applyAggression(void* agg, int a, int b, int c);

/**
 * Reacts to a bump from another rider that knocked this one down: collision sound and a moderate aggression event.
 *
 * As cRider_flagEventBump, but cSSXAudio_SpeakRiderHit gets (attacker, self, 1, 1) and the aggression behaviour passed to
 * cBEAggressionInterface_applyAggression (On Tour cBEAggressionInterface::applyAggression) is 1 (kAGG_MODCONTACT).
 *
 * @param attacker  the rider that did the bumping (On Tour attacker)
 */
void cRider::flagEventBumpKnockdown(cRider* attacker)
{
    cSSXAudio_RiderCollision(cAudioInterface_bxAudio(), this, attacker);
    cSSXAudio_SpeakRiderHit(cAudioInterface_bxAudio(), attacker, this, 1, 1);
    void* agg = cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    cBEAggressionInterface_applyAggression(agg, rb, getAIIndex(), 1);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventPunch);
#ifdef SKIP_ASM

extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_Punch(void* snd, void* a, void* b);
extern "C" void cSSXAudio_SpeakRiderHit(void* snd, void* a, void* b, int c, int d);
void* cBEAggressionInterface_getThis();
extern "C" void cBEAggressionInterface_applyAggression(void* agg, int a, int b, int c);

/**
 * Reacts to a punch from another rider: punch sound and a hard-contact aggression event.
 *
 * Plays cSSXAudio_Punch(audio, attacker, self) and cSSXAudio_SpeakRiderHit(audio, attacker, self, 0, 0), then reports aggression
 * behaviour 2 (kAGG_HARDCONTACT) from @p attacker against @p self to cBEAggressionInterface_applyAggression (On Tour
 * cBEAggressionInterface::applyAggression), the ids from each rider's cBeing vtable slot 7.
 *
 * @param attacker  the rider that threw the punch (On Tour attacker)
 */
void cRider::flagEventPunch(cRider* attacker)
{
    cSSXAudio_Punch(cAudioInterface_bxAudio(), attacker, this);
    cSSXAudio_SpeakRiderHit(cAudioInterface_bxAudio(), attacker, this, 0, 0);
    void* agg = cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    cBEAggressionInterface_applyAggression(agg, rb, getAIIndex(), 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cRider_flagEventPunchKnockdown);
#ifdef SKIP_ASM

extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_Punch(void* snd, void* a, void* b);
extern "C" void cSSXAudio_SpeakRiderHit(void* snd, void* a, void* b, int c, int d);
extern "C" void cSSXAudio_KnockdownSFX(void* snd, void* obj);
void* cBEAggressionInterface_getThis();
extern "C" void cBEAggressionInterface_applyAggression(void* agg, int a, int b, int c);
extern "C" float cRiderMetrix_evFrag(char* self);
extern "C" void cRider_flagEventBoostPowerUp(cRider*, int, float);

/**
 * Reacts to a punch that knocked this rider down: sounds, the harshest aggression event and a frag reward for the
 * attacker.
 *
 * Plays cSSXAudio_Punch(attacker, self), cSSXAudio_SpeakRiderHit(audio, attacker, self, 0, 1) and cSSXAudio_KnockdownSFX for the
 * attacker, reports aggression behaviour 3 (kAGG_BERTUZZI) to cBEAggressionInterface_applyAggression, then gives the attacker
 * cRider_flagEventBoostPowerUp(attacker, 2, ...) with the boost from its metrix's cRiderMetrix_evFrag (On Tour
 * cRiderMetrix::evFrag). The prototype here declares flagEventBoostPowerUp as (rider, int, float): the float goes in
 * $f12, so the call is the same as On Tour's (float powerUp, int powerSourceFlags).
 *
 * @param attacker  the rider that threw the punch (On Tour attacker); it earns the frag
 */
void cRider::flagEventPunchKnockdown(cRider* attacker)
{
    cSSXAudio_Punch(cAudioInterface_bxAudio(), attacker, this);
    cSSXAudio_SpeakRiderHit(cAudioInterface_bxAudio(), attacker, this, 0, 1);
    cSSXAudio_KnockdownSFX(cAudioInterface_bxAudio(), attacker);
    void* agg = cBEAggressionInterface_getThis();
    int rb = attacker->getAIIndex();
    cBEAggressionInterface_applyAggression(agg, rb, getAIIndex(), 3);
    attacker->flagEventBoostPowerUp(2, cRiderMetrix_evFrag((char*)attacker->mMetrix));
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventPathCheckpoint);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" float cRiderMetrix_evCheckpoint(void*, int);

/**
 * Handles the rider passing a path checkpoint: scores it in checkpoint events.
 *
 * Copies +0xEC into +0xE8 first. Then, unless the rules word D_005308D0 has bit 9 set (On Tour
 * cBERules::getNoCheckPoints) and only while the new-race game event (newRace.cGameEvent) is kGAMEEVENT_SLOPESTYLE,
 * calls cRiderMetrix_evCheckpoint
 * (On Tour cRiderMetrix::evCheckpoint) on the rider's metrix (+0x790) with the checkpoint's first word (On Tour
 * tPathCheckpoint::TimeBonusSec).
 *
 * @param checkpoint  the checkpoint passed (On Tour tPathCheckpoint *cp): time bonus in seconds, then distance left
 */
void cRider::flagEventPathCheckpoint(int* checkpoint)
{
    PrevRanking = RaceRanking;
    if (((cBERules_mRules.MyRules.Flags >> 9) & 1) == 0)
    {
        cBE_getInterface_Fv(cBE_getBE(), 0);
        if (cBENewRaceInterface_newRace.cGameEvent == kGAMEEVENT_SLOPESTYLE)
        {
            cRiderMetrix_evCheckpoint(mMetrix, *checkpoint);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventPathEvent);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int* cBENewRaceInterface_getLocation(void* iface);
extern "C" void cRider_doFinishEvent(void* self);
extern "C" void cReplay_eventChapter(void* a, int b, int c);

static inline int state_0010E5D8() { return cBENewRaceInterface_newRace.cGameMode; }


/**
 * Handles a track-path event the rider reached: the finish line ends its race, a chapter marker tags the replay.
 *
 * A finish event (PE_FinishLine) counts when the game mode (cBENewRaceInterface_newRace.cGameMode) is kGAMEMODE_RACE to
 * kGAMEMODE_HALFPIPE, or kGAMEMODE_TIMECHALLENGE / kGAMEMODE_PNTSCHALLENGE with the game-mode manager's +0x98 set (On
 * Tour isLastHeat), or the location is kLOCATION_BRA2 or kLOCATION_ASS1 to kLOCATION_EHP3, or a game path is set; then
 * a rider not yet past the line (mFinishTime < 0) gets cRider_doFinishEvent. A chapter event (PE_Chapter) calls
 * cReplay_eventChapter on the game's replay with the rider's id (cBeing vtable slot 7) and the event's Arg.
 *
 * @p isPrev and @p isCur (On Tour isPrev/isCur) are not read.
 *
 * @param pathEvent  the path event node (On Tour tPathEventNode *ev)
 * @param isPrev  On Tour isPrev; unused
 * @param isCur  On Tour isCur; unused
 */
void cRider::flagEventPathEvent(tPathEventNode* pathEvent, int isPrev, int isCur)
{
    void* iface = cBE_getInterface_Fv(cBE_getBE(), 0);
    cGameModeMan* gameModeMan = SSXApp->GameModeMan;
    int location = *cBENewRaceInterface_getLocation(iface);
    int shouldTriggerFinishLine = 0;
    if (state_0010E5D8() == kGAMEMODE_RACE || state_0010E5D8() == kGAMEMODE_SLOPESTYLE
        || state_0010E5D8() == kGAMEMODE_HALFPIPE || state_0010E5D8() == kGAMEMODE_BIGAIR
        || (state_0010E5D8() == kGAMEMODE_TIMECHALLENGE && gameModeMan->bIsLastHeat != 0)
        || (state_0010E5D8() == kGAMEMODE_PNTSCHALLENGE && gameModeMan->bIsLastHeat != 0)
        || location == kLOCATION_ASS1 || location == kLOCATION_DSS2 || location == kLOCATION_ESS3
        || location == kLOCATION_ABA1 || location == kLOCATION_CBA2 || location == kLOCATION_EBA3
        || location == kLOCATION_BHP1 || location == kLOCATION_CHP2 || location == kLOCATION_EHP3
        || location == kLOCATION_BRA2
        || cBENewRaceInterface_newRace.cGamePath != 0)
        shouldTriggerFinishLine = 1;
    PC_HOOK(freeroam_finish, this, pathEvent->Type, &shouldTriggerFinishLine); // PC: finish zones (pc/net)
    if (pathEvent->Type == PE_FinishLine && shouldTriggerFinishLine != 0)
    {
        int ok = mFinishTime >= 0.0f;
        if (!ok)
            cRider_doFinishEvent(this);
    }
    if (pathEvent->Type == PE_Chapter)
    {
        void* tgt = SSXApp->Game->Replay;
        cReplay_eventChapter(tgt, getAIIndex(), pathEvent->Arg);
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventSpeedBoost);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float);
extern "C" void cSSXAudio_SpeakArcadeBoost(void*, void*, int);

/**
 * Adds time to the rider's speed power-up boost and plays the boost icon sound.
 *
 * mPowerUpBoostTimer (+0x2E8) += @p amount, then cSSXAudio_PlayIconSound(audio, 0, self, 1.0f) (On Tour icon type 0;
 * flagEventTrickBoost uses 1) and cSSXAudio_SpeakArcadeBoost(audio, self, 1), which On Tour's version lacks. Virtual (cRider vtable
 * entry 13 in the kRiderVt_* numbering, after initForMission); no direct callers.
 *
 * @param amount  seconds of boost to add (On Tour sec)
 */
void cRider::flagEventSpeedBoost(float amount)
{
    mPowerUpBoostTimer += amount;
    cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), 0, this, 1.0f);
    cSSXAudio_SpeakArcadeBoost(cAudioInterface_bxAudio(), this, 1);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventTrickBoost);
#ifdef SKIP_ASM
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float);
extern "C" void cSSXAudio_SpeakArcadeBoost(void*, void*, int);

/**
 * Adds @p amount to the rider's mPowerUpTrickTimer and plays the icon sound for type 1.
 *
 * Also calls cSSXAudio_SpeakArcadeBoost with 2 on the sound system. A cRider virtual (it is in six rider vtables).
 *
 * @param amount  the time to add
 */
void cRider::flagEventTrickBoost(float amount)
{
    mPowerUpTrickTimer += amount;
    cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), 1, this, 1.0f);
    cSSXAudio_SpeakArcadeBoost(cAudioInterface_bxAudio(), this, 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cRider_flagEventTrickMultiplier);
#ifdef SKIP_ASM
extern "C" float cRiderMetrix_evCollectMultiplier(char* self, float value);
extern "C" void cRider_flagEventBoostPowerUp(cRider*, int, float);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float);

/**
 * Handles a collected multiplier icon: in MS_Air and MS_Railslide hands it to the rider metrix and plays its sound.
 *
 * In those states it calls cRider_flagEventBoostPowerUp with source mask 4 and the boost returned by cRiderMetrix_evCollectMultiplier (the
 * metrix's multiplier handler, which returns 0), then cSSXAudio_PlayIconSound with type 2 (multiplier) and @p value. A
 * cRider virtual (it is in six rider vtables).
 *
 * @param value  the multiplier
 */
void cRider::flagEventTrickMultiplier(float value)
{
    if (getMotionState() == MS_Air || getMotionState() == MS_Railslide)
    {
        flagEventBoostPowerUp(4, cRiderMetrix_evCollectMultiplier((char*)mMetrix, value));
        cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), 2, this, value);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cRider_flagEventAddPoints);
#ifdef SKIP_ASM
extern "C" void cRider_flagEventBoostPowerUp(cRider*, int, float);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float);

/**
 * Adds trick points to the rider: the metrix's points handler (cRiderMetrix_evAddPoints) and the icon sound for type 3.
 *
 * cRiderMetrix_evAddPoints adds the points to the score; its result (0) goes to cRider_flagEventBoostPowerUp with
 * source mask 0x10.
 *
 * @param points  the points to add
 */
void cRider::flagEventAddPoints(int points)
{
    flagEventBoostPowerUp(0x10, mMetrix->evAddPoints(points));
    cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), 3, this, 1.0f);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventLand);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cRider_flagEventReaction(cRider* self, int mode, float t);
// cRider::flagEventBoostPowerUp takes (mask, amount); the retail code here sets the amount up first, which this order
// reproduces (on the PS2 the float travels in $f12 either way). The host passes the definition's order.
#ifdef HOST
static inline void cRider_flagEventBoostPowerUp_fi(void* self, float amount, int mask)
{
    static_cast<cRider*>(self)->flagEventBoostPowerUp(mask, amount);
}
#else
void cRider_flagEventBoostPowerUp_fi(void*, float, int) __asm__("cRider_flagEventBoostPowerUp");
#endif /* HOST */
void cRiderHandler_recordSprayBurst_impl(void* self, void* a, void* b, int c, float x) __asm__("cRiderHandler_recordSprayBurst__FPv");
extern "C" float cRiderMetrix_evLand(void* self, int stance, int alternate, int style, int flag);
extern "C" int cBEStatInterface_shouldCelebrateTrick(void* self, int rider, int value);
void cReplay_eventLand_10E910(void* self, int key, void* p) __asm__("cReplay_eventLand");
extern "C" void cSSXAudio_Land(void* mgr, void* rider, float v);


/**
 * Handles the rider landing: scores the trick, updates the uber meter, reacts, boosts and plays the landing sound.
 *
 * Takes the metrix totals before and after cRiderMetrix_evLand (On Tour cRiderMetrix::evLand(riding switch =
 * IsRidingFakie != IsGoofyStance, @p isPipe, @p rsm, @p pressMode)), whose result is the boost earned, and logs the
 * landing to the replay (cReplay_eventLand with mAIIndex and the metrix stats at +0xFC). Uber tricks landed
 * (Totals.NumUberTricks, metrix +0x114, grew) raise mUberLevel by that many, capped at eUS_SuperUberMax; reaching it
 * sets mUberTimer to 60.
 *
 * cRiderHandler_recordSprayBurst (rider-handler landing effect) gets the intersection's position/normal, its surface (+0x4C) and @p speed. A
 * local rider (cBeing vtable slot 8, isHuman) gets a reaction through cRider_flagEventReaction: 3 (EarnComboPos) when the
 * combo-link count (+0x134) grew, 2 (UberPos) when an uber trick landed, else 1 (Pos) when cBEStatInterface_shouldCelebrateTrick (On Tour
 * cBEStatInterface::shouldCelebrateTrick) agrees for the points gained (Totals.TotalPoints, +0x198). Then
 * cRider_flagEventBoostPowerUp(boost, 1), a positive boost clears mPowerUpTrickTimer, vtable slot 17 (vibrationBump)
 * rumbles with @p speed / 2, and cSSXAudio_Land (On Tour cSSXAudio::Land) plays the landing.
 *
 * @param isPipe  On Tour isPipe: landing in a half-pipe
 * @param rsm  On Tour eRailslideMode rsm: the rail-slide mode landed in
 * @param pressMode  On Tour ePressMode: the board press held on landing
 * @param evt  the ground intersection landed on (On Tour tIntersectInfo): position, normal, surface at +0x4C
 * @param speed  the landing speed (On Tour speed)
 */
void cRider::flagEventLand(int isPipe, int rsm, int pressMode, tIntersectInfo* evt, float speed)
{
    cRiderMetrix* metrix = mMetrix;
    int prevNumUber = metrix->Totals.NumUberTricks;
    int prevNumCombo = metrix->Totals.NumComboChainLinks;
    int prevPoints = metrix->Totals.TotalPoints;
    float powerUp = cRiderMetrix_evLand(metrix, IsRidingFakie != IsGoofyStance, isPipe, rsm, pressMode);
    cRiderMetrix* metrixAfter = mMetrix;
    int curNumUber = metrixAfter->Totals.NumUberTricks;
    int curNumCombo = metrixAfter->Totals.NumComboChainLinks;
    int curPoints = metrixAfter->Totals.TotalPoints;
    cReplay_eventLand_10E910(SSXApp->Game->Replay, mAIIndex, &metrixAfter->Totals);
    if (prevNumUber < curNumUber)
    {
        int uberLevel = mUberLevel;
        if (uberLevel < eUS_SuperUberMax)
        {
            int numUber = curNumUber - prevNumUber;
            int lim = eUS_SuperUberMax - uberLevel;
            int nv = uberLevel + (numUber < lim ? numUber : lim);
            mUberLevel = nv;
            if (nv == eUS_SuperUberMax)
                mUberTimer = 60.0f;
        }
    }
    mRiderHandler->recordSprayBurst(evt, &evt->Inorm, evt->Stype, speed);
    if (isHuman())
    {
        if (prevNumCombo < curNumCombo)
            this->flagEventReaction(3, 0.0f);
        else if (prevNumUber < curNumUber)
            this->flagEventReaction(2, 0.0f);
        else if (cBEStatInterface_shouldCelebrateTrick(cBE_getInterface_Fv(cBE_getBE(), 3), mAIIndex,
                curPoints - prevPoints))
            this->flagEventReaction(1, 0.0f);
    }
    cRider_flagEventBoostPowerUp_fi(((char*)this), powerUp, 1);
    if (0.0f < powerUp)
        mPowerUpTrickTimer = 0.0f;
    vibrationBump(speed * 0.5f);
    cSSXAudio_Land(gSSXAudio, ((char*)this), powerUp);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventWipeout);
#ifdef SKIP_ASM
extern "C" void func_0030ECD8(void* xf, void* model, void* buf, int a3);
extern "C" void cRiderAnimBase_changeOrientationOffset(void* self, void* xf);
extern "C" void cRiderAnimBase_changeHeadingOffset(void* self, float a);
extern "C" void cRiderAnimBase_play(void* self, int anim, int flags, float blend);
extern "C" void cRider_updateOrientationImplicit(cRider* self);
extern "C" void cRider_doLeanPoseAdjust(cRider* self, t4Vector* pos);
extern "C" void cRider_verifyRailslideModeDEBUG(cRider* self);
extern "C" void cRider_rotateOrientation(cRider* self, const t4Vector& axis, float angle);
extern "C" void fSinCos(float* s, float* c, float angle);
extern "C" float cRiderMetrix_evWipeout(cRiderMetrix* m, int a);
extern "C" void cSSXAudio_WipeoutHit(void* mgr, cRider* rider);
extern "C" void cSSXAudio_PlayGrunt(void* mgr, void* rider, int a, int b);
extern "C" void cSSXAudio_Wipeout(void* mgr, cRider* rider, float v);
void cRider_setControlState_EB30(void* self, int v) __asm__("cRider_setControlState__FPv");
void cRider_setMotionState_EB30(void* self, int v) __asm__("cRider_setMotionState__FPv");
struct sCfg_EB30 { int a; int b; };
extern sCfg_EB30 kAnimIDInvalid_2;

struct sQuat_EB30
{
    float x, y, z, w;
    sQuat_EB30() {}
    sQuat_EB30(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

extern sQuat_EB30 t4vect_Origin_EB30 __asm__("t4vect_Origin");
extern sQuat_EB30 t4vect_ZAxis_EB30 __asm__("t4vect_ZAxis");

static inline sQuat_EB30 AxisAngle_EB30(const sQuat_EB30& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return sQuat_EB30(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline t4Vector GetUp_EB30(cRider* rider) { return rider->mMatrix.row[2]; }

// Clears the anim's position offset and sets its heading quaternion to -angle about t4vect_ZAxis.
static inline void ResetAnimOrientation_EB30(char* vra, float angle)
{
    cRiderAnim* ra = (cRiderAnim*)vra;
    *(sQuat_EB30*)&ra->OrientationOffset = t4vect_Origin_EB30;
    *(sQuat_EB30*)&ra->OrientationOffset.Q = AxisAngle_EB30(t4vect_ZAxis_EB30, -angle);
}


struct sXf_EB30
{
    sQuat_EB30 pos;
    sQuat_EB30 rot;
};

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQuat_EB30 QuatMul_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sQuat_EB30 Sub_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sQuat_EB30 Add_EB30(const sQuat_EB30& a, const sQuat_EB30& b)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline sQuat_EB30 Rot_EB30(const sQuat_EB30& q, const sQuat_EB30& v)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sQuat_EB30 Scale_EB30(const sQuat_EB30& v, float s)
{
#if EE_INLINE_ASM
    sQuat_EB30 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sQuat_EB30 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sQuat_EB30 Conj_EB30(const sXf_EB30& p)
{
    sQuat_EB30 r;
    r.w = p.rot.w;
    r.x = p.rot.x;
    r.y = p.rot.y;
    r.z = p.rot.z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline sXf_EB30 Invert_EB30(const sXf_EB30& a)
{
    sXf_EB30 r;
    r.rot = Conj_EB30(a);
    r.pos = Add_EB30(Scale_EB30(Rot_EB30(r.rot, Sub_EB30(a.pos, t4vect_Origin_EB30)), -1.0f), t4vect_Origin_EB30);
    return r;
}

static inline sXf_EB30 Combine_EB30(const sXf_EB30& a, const sXf_EB30& b)
{
    sXf_EB30 r;
    r.rot = QuatMul_EB30(a.rot, b.rot);
    r.pos = Add_EB30(Rot_EB30(a.rot, Sub_EB30(b.pos, t4vect_Origin_EB30)), a.pos);
    return r;
}


/**
 * Puts the rider into a wipeout: rumble, scoring, sounds, impact effect, then the wipeout animation and states.
 *
 * Rumbles (cBeing vtable slot 17, vibrationBump) with the hit strength (+0x30 of @p evt) * 5, takes the boost from
 * cRiderMetrix_evWipeout (On Tour cRiderMetrix::evWipeout(@p isPunch)) and passes it to
 * cRider_flagEventBoostPowerUp(1), plays the hit (cSSXAudio_WipeoutHit), a grunt and the wipeout sound
 * (cSSXAudio_Wipeout), and spawns the impact effect (cRiderHandler_recordSprayBurst) with surface @p surf. CS_Void is set first; a rider
 * sliding sideways on a rail (RailslideMode kRSM_FS or kRSM_BS) is turned +/-90 degrees about its up axis and its anim
 * heading offset follows.
 *
 * It then clears RailslideMode, channels 0, 2 and 8 and PressMode, poses the first frame of @p anim
 * (cRiderAnimBase_getAIAnimFrame, func_0030ECD8), moves the rider so that pose's hip bone (mBoneHips) stays where it
 * is, stores the inverse as the anim orientation offset, plays @p anim and sets CS_Wipeout and MS_Wipeout.
 *
 * @param anim  the wipeout animation (On Tour tAIAnimID wipeoutAnim)
 * @param isPunch  On Tour isPunch: the wipeout came from a punch
 * @param surf  the surface hit (On Tour eSurfaceType surf), for the impact effect
 * @param evt  the collision (On Tour tCollideInfo): contact point/normal at +0x0/+0x20, strength at +0x30
 */
void cRider::flagEventWipeout(int anim, int isPunch, int surf, tCollideInfo* evt)
{
    vibrationBump(evt->Vel * 5.0f);
    float amt = cRiderMetrix_evWipeout(mMetrix, isPunch);
    flagEventBoostPowerUp(1, amt);
    cSSXAudio_WipeoutHit(cAudioInterface_bxAudio(), this);
    cSSXAudio_PlayGrunt(cAudioInterface_bxAudio(), this, 0, 0);
    cSSXAudio_Wipeout(cAudioInterface_bxAudio(), this, amt);
    mRiderHandler->recordSprayBurst(evt, &evt->Reflect, surf, evt->Vel);
    cRider_setControlState_EB30(this, CS_Void);
    if (RailslideMode == kRSM_FS) {
        float ang = 1.5707963705062866f;
        cRider_rotateOrientation(this, GetUp_EB30(this), ang);
        cRiderAnimBase_changeHeadingOffset(mRiderAnim, ang);
        ResetAnimOrientation_EB30((char*)mRiderAnim, 0.0f);
    } else if (RailslideMode == kRSM_BS) {
        float ang = -1.5707963705062866f;
        cRider_rotateOrientation(this, GetUp_EB30(this), ang);
        cRiderAnimBase_changeHeadingOffset(mRiderAnim, ang);
        ResetAnimOrientation_EB30((char*)mRiderAnim, 0.0f);
    }
    RailslideMode = kRSM_None;
    cRider_verifyRailslideModeDEBUG(this);
    cRider_doLeanPoseAdjust(this, &mPosition);
    cRider_updateOrientationImplicit(this);
    mSlewed[0].target = 0.0f;
    mSlewed[0].cur = 0.0f;
    mSlewed[0].rate = 0.0f;
    mSlewed[2].target = 0.0f;
    mSlewed[2].cur = 0.0f;
    mSlewed[2].rate = 0.0f;
    mSlewed[8].target = 0.0f;
    mSlewed[8].cur = 0.0f;
    mSlewed[8].rate = 0.0f;
    PressMode = kPM_None;
    tAnimBlendFrame frame = mRiderAnim->getAIAnimFrame(anim, kAnimIDInvalid_2.a, mSlewed[0].target);
    sXf_EB30 animPose;
    func_0030ECD8(&animPose, mAnimModel, &frame, 0);
    cAnimModel* trk = mAnimModel;
    sQuat_EB30* n = (sQuat_EB30*)((mBoneHips << 4) + (int)trk->localPos);
    sXf_EB30 node;
    node.pos = sQuat_EB30(n->x * trk->ScaleVect.x, n->y * trk->ScaleVect.y,
                          n->z * trk->ScaleVect.z, n->w * trk->ScaleVect.w);
    node.rot = *(sQuat_EB30*)((char*)mAnimModel->localRot + (mBoneHips << 4));
    sXf_EB30 y = Combine_EB30(node, Invert_EB30(animPose));
    *(sXf_EB30*)&mPosition = Combine_EB30(*(sXf_EB30*)&mPosition, y);
    cRider_updateOrientationImplicit(this);
    sXf_EB30 w = Invert_EB30(y);
    cRiderAnimBase_changeOrientationOffset(mRiderAnim, &w);
    cRiderAnimBase_play(mRiderAnim, anim, 0, -1.0f);
    cRider_setControlState_EB30(this, CS_Wipeout);
    cRider_setMotionState_EB30(this, MS_Wipeout);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventWorld);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cRider_flagEventBoostPowerUp(cRider*, int, float);
extern "C" void cRider_checkForReset(void* rider, int a, int b);


/**
 * Handles a world (script) event on the rider.
 *
 * @p kind 1-3 pass @p amt to flagEventSpeedBoost, flagEventTrickBoost and flagEventTrickMultiplier; 4 adds @p amt to
 * the boost meter (cRider_flagEventBoostPowerUp, source mask 8); 5 forces an automatic reset of kind 4
 * (cRider_checkForReset with 0, 4); 6 adds (int) @p amt points (cRider_flagEventAddPoints); 0 and 7 do nothing.
 * Called by AIEventFunc with a rider from the AI's list.
 *
 * @param kind  the event id
 * @param amt  the event's value
 */
void cRider::flagEventWorld(int kind, float amt)
{
    switch (kind) {
    case 0:
        break;
    case 1:
        flagEventSpeedBoost(amt);
        break;
    case 2:
        flagEventTrickBoost(amt);
        break;
    case 3:
        flagEventTrickMultiplier(amt);
        break;
    case 4:
        flagEventBoostPowerUp(8, amt);
        break;
    case 6:
        flagEventAddPoints((int)amt);
        break;
    case 5:
        cRider_checkForReset(((char*)this), 0, 4);
        break;
    case 7:
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/computer", cRider_flagEventWipeoutRecover);
#ifdef SKIP_ASM
extern "C" void cRider_flagEventBoostPowerUp(cRider*, int, float);

/**
 * Tells the rider metrix the rider got up after a wipeout and adds the boost it returns.
 *
 * Calls cRider_flagEventBoostPowerUp with source mask 1 and cRiderMetrix_evWipeoutRecover's result for the rider's
 * mMetrix.
 *
 * @param isUserRecover  whether the player recovered by hand (passed on to the metrix)
 */
void cRider::flagEventWipeoutRecover(int isUserRecover)
{
    flagEventBoostPowerUp(1, mMetrix->evWipeoutRecover(isUserRecover));
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventMissionStart__FPv);
#ifdef SKIP_ASM
/**
 * Tells the rider metrix a mission started: returns cRiderMetrix::evMissionStart on the rider's mMetrix.
 *
 * @return cRiderMetrix::evMissionStart's result (0.0)
 */
float cRider::flagEventMissionStart()
{
    return mMetrix->evMissionStart();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventMissionSuccess);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" float cRiderMetrix_evMissionSuccess(cRiderMetrix* metrix, int money);
extern "C" void cBERewardInterface_awardUserBigChallenge(void*, int, int);

/**
 * Rewards the rider for passing a mission: shows and adds the cash, and records the challenge award.
 *
 * Calls cRiderMetrix_evMissionSuccess (On Tour cRiderMetrix::evMissionSuccess) on the metrix (+0x790) with @p money, then cBERewardInterface_awardUserBigChallenge (On
 * Tour cBERewardInterface::awardUserBigChallenge) on BE interface 0xD with mAIIndex and @p peakID. On Tour adds a third
 * argument (ML) that retail does not have.
 *
 * @param peakID  the peak the mission belongs to (On Tour peakID)
 * @param money  the cash reward (On Tour money)
 */
void cRider::flagEventMissionSuccess(int peakID, int money)
{
    cRiderMetrix_evMissionSuccess(mMetrix, money);
    cBERewardInterface_awardUserBigChallenge(cBE_getInterface_Fv(cBE_getBE(), 13), mAIIndex, peakID);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_flagEventAddCollectible);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBERewardInterface_awardUserCollectible(void*, int, int);

/**
 * Credits the rider with a collected peak collectible: a cash event and the BE collectible reward check.
 *
 * Calls cRiderMetrix::evAddCash(kRMCS_Collectible, money) on mMetrix and cBERewardInterface_awardUserCollectible()
 * for the rider's mAIIndex.
 *
 * @param peakID  the peak whose collectible was taken (On Tour peakID)
 * @param money  the collectible's cash (On Tour money)
 */
void cRider::flagEventAddCollectible(int peakID, int money)
{
    if (PC_HOOK_HANDLED(freeroam_collectible, this)) // PC: no collectibles in a multi-rider free ride (pc/net)
        return;
    mMetrix->evAddCash(kRMCS_Collectible, money);
    cBERewardInterface_awardUserCollectible(cBE_getInterface_Fv(cBE_getBE(), 13), mAIIndex, peakID);
}
#endif

extern "C" void cAI_RefreshGroupAI(void* self);

//100%
INCLUDE_ASM("ai/computer", cAI_InitGroupAI__FPv);
#ifdef SKIP_ASM
/**
 * Initialises the group AI: just calls cAI_RefreshGroupAI.
 *
 * Called from cAI_commonInit.
 */
void cAI::InitGroupAI()
{
    cAI_RefreshGroupAI(this);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_RefreshGroupAI);
#ifdef SKIP_ASM
extern "C" bool cRider_isLoaded(void*);

// PORT: the unit declares this as returning void*; it returns nothing.
extern "C" void cAI_RefreshGroupAI_impl(cAI* self) __asm__("cAI_RefreshGroupAI");
/**
 * Rebuilds every race rider's relation table (mRelations) after the AI's rider list changes.
 *
 * For rider i and slot j it sets mValid when j != i, j is a race rider and cRider_isLoaded() holds for rider
 * i (not j); fills IsHuman with rider j's isHuman(); sets mDistance to 1e10 and clears mAngle and the
 * five words after it. It then stores the rider's distance left (cRider_getDistanceLeft) in TotalPathDistance and
 * sets PrevRanking to -1.
 */
void cAI::RefreshGroupAI()
{
    int i;
    for (i = 0; i < NumberOfRidersAllocated; i++)
    {
        int j;
        for (j = 0; j < 6; j++)
        {
            sRiderPair* relation = &Riders[i]->mRelations[j];
            int visible = 0;
            if (i != j && j < NumberOfRidersAllocated)
                visible = cRider_isLoaded(Riders[i]) != 0;
            relation->mValid = visible;
            if (j < NumberOfRidersAllocated)
            {
                Riders[i]->mRelations[j].IsHuman = Riders[j]->isHuman();
            }
            Riders[i]->mRelations[j].mDistance = 10000000000.0f;
            Riders[i]->mRelations[j].mAngle = 0.0f;
            Riders[i]->mRelations[j].CollideTick = 0;
            Riders[i]->mRelations[j].OverlapTick = 0;
            Riders[i]->mRelations[j].PunchTick = 0;
            Riders[i]->mRelations[j].mAggressive = 0;
            Riders[i]->mRelations[j].LastTauntTick = 0;
        }
        int none = -1;
        Riders[i]->TotalPathDistance = Riders[i]->getDistanceLeft();
        Riders[i]->PrevRanking = none;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_UpdateGroupAI);
#ifdef SKIP_ASM
void* cBEAggressionInterface_getThis();
extern "C" int cBEAggressionInterface_getAggression(void* agg, int a, int b);
extern "C" float func_0031C228(float x);
extern "C" void cAI_UpdateAggression(cAI* self);
extern "C" void cAI_UpdateRankingPlacement(cAI* self);


static inline float atan2_0010F560(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707963705062866f;
        }
        return -1.5707963705062866f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927410125732f;
        } else {
            a -= 3.1415927410125732f;
        }
    }
    return a;
}

static inline float wrap_0010F560(float x)
{
    return x - FloorF(x * 0.15915493667125702f + 0.5f) * 6.2831854820251465f;
}

/**
 * Updates every rider's view of its opponents every sixth tick: distance, bearing and whether they are aggressive.
 *
 * Runs when AITick % 6 == 0. Calls cAI_UpdateRankingPlacement (On Tour cAI::UpdateRankingPlacement) first, then works on the first
 * NumberOfRidersAllocated - NumberOfActorsAllocated riders (at least 2): each rider's mRubberBandBehind /
 * mRubberBandAhead pair is reset to -50000/50000, and for each valid pair (i, j) (rider i's mRelations[j].mValid set)
 * it stores the planar distance in both records, the bearing from j to i in j's record and the opposite bearing
 * (wrapped to -pi..pi) in i's, and marks the pair aggressive when cBEAggressionInterface_getAggression (On Tour
 * getAggression) is at least 2.
 *
 * Ends with cAI_UpdateAggression (On Tour cAI::UpdateAggression).
 */
void cAI::UpdateGroupAI()
{
    if (AITick % 6 != 0) {
        return;
    }
    UpdateRankingPlacement();
    int n = NumberOfRidersAllocated - NumberOfActorsAllocated;
    if (n < 2) {
        return;
    }
    for (int i = 0; i < n; i++) {
        Riders[i]->mRubberBandBehind = -50000.0f;
        Riders[i]->mRubberBandAhead = 50000.0f;
        for (int j = i + 1; j < n; j++) {
            if (Riders[i]->mRelations[j].mValid == 0) {
                continue;
            }
            t4Vector delta = Vec4Sub(*Riders[i]->getPosition(), *Riders[j]->getPosition());
            float dist;
            float dx = delta.x;
            float dy = delta.y;
            float sq = dx * dx + dy * dy;
            dist = SqrtF(sq);
            float ang = atan2_0010F560(dy, dx);
            Riders[i]->mRelations[j].mDistance = dist;
            Riders[j]->mRelations[i].mDistance = dist;
            Riders[i]->mRelations[j].mAngle = wrap_0010F560(ang + 3.1415927410125732f);
            Riders[j]->mRelations[i].mAngle = ang;
            if (cBEAggressionInterface_getAggression(cBEAggressionInterface_getThis(), i, j) >= 2) {
                Riders[i]->mRelations[j].mAggressive = 1;
            } else {
                Riders[i]->mRelations[j].mAggressive = 0;
            }
        }
    }
    UpdateAggression();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_UpdateAggression);
#ifdef SKIP_ASM
void* cBEAggressionInterface_getThis();
extern "C" int cBEAggressionInterface_getAggression(void* self, int a, int b);

/**
 * Refreshes each rider's aggression toward the others and picks a chase target.
 *
 * Skipped when NumberOfComputersAllocated is 0. For each rider i of NumberOfRidersAllocated: clears its chase flag
 * (PissedOff) and target (PissedAIIndex = -1), then for every other rider j stores cBEAggressionInterface_getAggression
 * (On Tour cBEAggressionInterface::getAggression(i, j)) in PissedOffType and, at kAGG_CHASE, sets the chase flag and
 * target j. Only the last j's level survives in PissedOffType (likely an oversight).
 */
void cAI::UpdateAggression()
{
    if (NumberOfComputersAllocated <= 0) return;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        Riders[i]->PissedOff = 0;
        Riders[i]->PissedAIIndex = -1;
        for (int j = 0; j < NumberOfRidersAllocated; j++)
        {
            if (i == j) continue;
            int curAgg = cBEAggressionInterface_getAggression(cBEAggressionInterface_getThis(), i, j);
            if (curAgg == kAGG_CHASE)
            {
                Riders[i]->PissedOff = 1;
                Riders[i]->PissedAIIndex = j;
            }
            Riders[i]->PissedOffType = curAgg;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_UpdateRankingPlacement);
#ifdef SKIP_ASM
extern "C" int cAI_isAILoadedAndReady(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_ChangePosition(void* mgr, void* rider, void* next, void* prev, int oldPos, int newPos);
extern "C" void SORT_shell(int n, int* keys, int* idx);

/**
 * Re-ranks the riders by the AI's RaceRankType and tells the audio system about each change of place.
 *
 * Does nothing for AI_RR_None or before cAI_isAILoadedAndReady. AI_RR_DistToFinish ranks racers by -(distance left + 20
 * x their current place RaceRanking), so a rider must gain 20 units to pass; AI_RR_TotalPoints ranks by the metrix's
 * +0x198 points. Keys are sorted largest first (SORT_shell). For each new place that differs from RaceRanking,
 * cSSXAudio_ChangePosition gets the rider, the riders after and before it and the old and new place; the place is
 * stored in RaceRanking. Actors get key 0xFFFF in AI_RR_DistToFinish, which sorts them ahead of every racer, but
 * -0xFFFF in AI_RR_TotalPoints. The two branches on mFinishTime >= 10 compute the same key.
 *
 */
void cAI::UpdateRankingPlacement()
{
    cAI* self = this;
    if (self->RaceRankType == AI_RR_None)
        return;
    if (cAI_isAILoadedAndReady(self) == 0)
        return;
    int idx[8];
    int keys[8];
    int i;
    for (i = 0; i < self->NumberOfRidersAllocated; i++)
    {
        idx[i] = i;
        cRider* rider = self->Riders[i];
        switch (self->RaceRankType)
        {
        case AI_RR_DistToFinish:
            if (rider->mIsActor)
                keys[i] = 0xFFFF;
            else
            {
                int far = rider->mFinishTime >= 10.0f;
                if (far)
                    keys[i] = -(int)(rider->getDistanceLeft() + (float)(rider->RaceRanking * 20));
                else
                    keys[i] = -(int)(rider->getDistanceLeft() + (float)(rider->RaceRanking * 20));
            }
            break;
        case AI_RR_TotalPoints:
            if (rider->mIsActor)
                keys[i] = -0xFFFF;
            else
                keys[i] = rider->mMetrix->Totals.TotalPoints;
            break;
        }
    }
    PC_HOOK(marathon_rank, self, keys); // PC: a Marathon Race's places by progress along the run (pc/net)
    // Re-read count into a local: GCSE makes this load redundant with the loop-test
    // loads and leaves a copy (a0 = v0) after each of them.
    int n = self->NumberOfRidersAllocated;
    SORT_shell(n, keys, idx);
    int j;
    for (j = 0; j < self->NumberOfRidersAllocated; j++)
    {
        if (self->Riders[idx[j]]->RaceRanking != j)
        {
            cRider* next = 0;
            cRider* prev = 0;
            if (j > 0)
                prev = self->Riders[idx[j - 1]];
            if (j < self->NumberOfRidersAllocated - 1)
                next = self->Riders[idx[j + 1]];
            cSSXAudio_ChangePosition(cAudioInterface_bxAudio(), self->Riders[idx[j]], next, prev, self->Riders[idx[j]]->RaceRanking, j);
        }
        self->Riders[idx[j]]->RaceRanking = j;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_ridersOnPath);
#ifdef SKIP_ASM
/**
 * Counts the riders whose AI path (cRider::AIPath, the pointer cRider_getAIPath returns) equals @p value.
 *
 * Goes over the AI's NumberOfRidersAllocated Riders. Nothing in the source calls it.
 *
 * @param value  the path to look for (On Tour cAIPath* path; cComputer_scorePath passes one to the similar
 *               cAI_aiRidersOnPath)
 * @return the number of matching riders
 */
int cAI::ridersOnPath(cAIPath* value)
{
    int count = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++) {
        cRider* rider = Riders[i];
        if (rider->AIPath == value) {
            count++;
        }
    }
    return count;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cAI_aiRidersOnPath);
#ifdef SKIP_ASM

/**
 * Counts the computer riders whose AI path (cRider::AIPath, the pointer cRider_getAIPath returns) is @p path.
 *
 * A rider counts when its isComputer virtual (slot 9) returns true. cComputer_scorePath uses it.
 *
 * @param path  the path to look for
 * @return the number of matching computer riders
 */
int cAI::aiRidersOnPath(cAIPath* path)
{
    int n = 0;
    for (int i = 0; i < NumberOfRidersAllocated; i++)
    {
        if (Riders[i]->isComputer())
        {
            if (Riders[i]->AIPath == path)
                n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_cRiderHandler);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "replay/bxreplayframe.h"
#include "object/being.h"
#include "world/patchrecord.h"

extern t4Vector t4vect_ZAxis;

/**
 * Constructs a rail-slide motion part: no spline yet (SplineID -1), centred on the rail, rail normal +Z.
 */
inline cRailslideMotion::cRailslideMotion()
{
    SplineID = tResourceID::Invalid();
    RailOffCenter = 0;
    RailNorm = t4vect_ZAxis;
}

/**
 * Constructs a gate control part in its first state, rocking in the gate (kGS_GateRock).
 */
inline cGateControl::cGateControl()
{
    GateState = kGS_GateRock;
}

/**
 * Constructs a rider's handler, a composite of 31 rider behaviour parts sharing one virtual cRider base.
 *
 * Compiler-generated g++ 2.95 code builds the cRider base and every part (motion, control and FX parts such as
 * cGroundMotion, cWipeoutMotion, cBoardTrailFX, cPunchFX, cCheatFX) and fixes up their vtables; the body then
 * points mRiderHandler at the object itself and starts in no motion state (MS_Num) and no control state (CS_Num).
 */
cRiderHandler::cRiderHandler()
{
    mRiderHandler = this;
    MotionState = MS_Num;
    ControlState = CS_Num;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler__setMotionState);
#ifdef SKIP_ASM

/**
 * Switches the rider handler to a new motion state, notifying the old and new states.
 *
 * Calls loseMotionState(@p mstate), stores @p mstate in MotionState, then calls gainMotionState() with the previous
 * state.
 *
 * @param mstate  the new motion state
 */
void cRiderHandler::_setMotionState(int mstate)
{
    loseMotionState(mstate);
    int old = MotionState;
    MotionState = mstate;
    gainMotionState(old);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_loseMotionState);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
// Motion-state dispatch: the second argument is passed through to the handler.
extern "C" void cGroundMotion_loseFocus(void* self, int a1);
void cAirMotion_loseFocus_a1(void* motion, int a1) __asm__("cAirMotion_loseFocus__FPv");
void cWipeoutMotion_loseFocus_a1(void* motion, int a1) __asm__("cWipeoutMotion_loseFocus__FPv");
extern "C" void cRailslideMotion_loseFocus(void* motion, int a1);
extern "C" void cHandplantMotion_loseFocus(void* motion, int a1);
extern "C" void cGroundMotion_gainFocus(void* self, int a1);
extern "C" void cRailslideMotion_gainFocus(void* motion, int a1);
extern "C" void cHandplantMotion_gainFocus(void* motion, int a1);

/**
 * Tells the current motion part (by MotionState) that it is losing focus, through its loseFocus function.
 *
 * Ground, air, wipeout, railslide and handplant have one; the static motion (MS_Static) and other values do nothing.
 *
 * @param a1  the motion state being switched to, passed on to loseFocus (On Tour next)
 */
void cRiderHandler::loseMotionState(int a1)
{
    switch (MotionState) {
    case MS_Ground:
        cGroundMotion_loseFocus(static_cast<cGroundMotion*>(this), a1);
        break;
    case MS_Air:
        cAirMotion_loseFocus_a1(static_cast<cAirMotion*>(this), a1);
        break;
    case MS_Wipeout:
        cWipeoutMotion_loseFocus_a1(static_cast<cWipeoutMotion*>(this), a1);
        break;
    case MS_Railslide:
        cRailslideMotion_loseFocus(static_cast<cRailslideMotion*>(this), a1);
        break;
    case MS_Handplant:
        cHandplantMotion_loseFocus(static_cast<cHandplantMotion*>(this), a1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_gainMotionState);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cGroundMotion_loseFocus(void* self, int a1);
void cAirMotion_loseFocus_a1(void* motion, int a1) __asm__("cAirMotion_loseFocus__FPv");
void cWipeoutMotion_loseFocus_a1(void* motion, int a1) __asm__("cWipeoutMotion_loseFocus__FPv");
extern "C" void cRailslideMotion_loseFocus(void* motion, int a1);
extern "C" void cHandplantMotion_loseFocus(void* motion, int a1);
extern "C" void cGroundMotion_gainFocus(void* self, int a1);
extern "C" void cRailslideMotion_gainFocus(void* motion, int a1);
extern "C" void cHandplantMotion_gainFocus(void* motion, int a1);

/**
 * Tells the new current motion part (by MotionState) that it has gained focus, through its gainFocus
 * function.
 *
 * Ground, air, wipeout, railslide and handplant have one; the static motion (MS_Static) and other values do nothing.
 *
 * @param prev  the motion state being left, passed on to gainFocus
 */
void cRiderHandler::gainMotionState(int prev)
{
    switch (MotionState) {
    case MS_Ground:
        cGroundMotion_gainFocus(static_cast<cGroundMotion*>(this), prev);
        break;
    case MS_Air:
        this->cAirMotion::gainFocus(prev);
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::gainFocus(prev);
        break;
    case MS_Railslide:
        cRailslideMotion_gainFocus(static_cast<cRailslideMotion*>(this), prev);
        break;
    case MS_Handplant:
        cHandplantMotion_gainFocus(static_cast<cHandplantMotion*>(this), prev);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_stepMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Runs one step of the current motion part, chosen by MotionState (all six motions have a step function).
 */
void cRiderHandler::stepMotion()
{
    switch (MotionState) {
    case MS_Ground:
        this->cGroundMotion::step();
        break;
    case MS_Air:
        this->cAirMotion::step();
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::step();
        break;
    case MS_Static:
        this->cStaticMotion::step();
        break;
    case MS_Railslide:
        this->cRailslideMotion::step();
        break;
    case MS_Handplant:
        this->cHandplantMotion::step();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_resolveMotion);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Runs the resolve function of the current motion part, chosen by MotionState (all six motions have one).
 */
void cRiderHandler::resolveMotion()
{
    switch (MotionState) {
    case MS_Ground:
        this->cGroundMotion::resolve();
        break;
    case MS_Air:
        this->cAirMotion::resolve();
        break;
    case MS_Wipeout:
        this->cWipeoutMotion::resolve();
        break;
    case MS_Static:
        static_cast<cStaticMotion*>(this)->resolve();
        break;
    case MS_Railslide:
        this->cRailslideMotion::resolve();
        break;
    case MS_Handplant:
        static_cast<cHandplantMotion*>(this)->resolve();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler__setControlState);
#ifdef SKIP_ASM

/**
 * Switches the rider handler to a new control state, telling the old and the new control part.
 *
 * Calls loseControlState(@p cstate) (so the old part learns the next state), stores @p cstate in ControlState, then
 * calls gainControlState() with the previous state.
 *
 * @param cstate  the new control state (eControlState)
 */
void cRiderHandler::_setControlState(int cstate)
{
    loseControlState(cstate);
    int old = ControlState;
    ControlState = cstate;
    gainControlState(old);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_loseControlState);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cBoardPressControl_loseFocus(void* m, int a1);
void cPrewindControl_loseFocus_a1(void* m, int a1) __asm__("cPrewindControl_loseFocus__FPv");
extern "C" void cSpinControl_loseFocus(void* m, int a1);
extern "C" void cRailslideControl_loseFocus(void* m, int a1);
extern "C" void cWipeoutControl_loseFocus(void* m, int a1);
extern "C" void cHandplantControl_loseFocus(void* m, int a1);

/**
 * Tells the current control part (by ControlState) that it is losing focus, through its loseFocus function.
 *
 * Only cruise, board press, prewind, natural air, spin, railslide, wipeout and handplant have one; bump,
 * gate, reset, finish line, uber grind and void do nothing.
 *
 * @param a1  the control state being switched to, passed on to loseFocus (On Tour next)
 */
// Controller-state dispatch: the second argument is passed through to the handler.
void cRiderHandler::loseControlState(int a1)
{
    switch (ControlState) {
    case CS_Cruise:
        this->cCruiseControl::loseFocus(a1);
        break;
    case CS_BoardPress:
        cBoardPressControl_loseFocus(static_cast<cBoardPressControl*>(this), a1);
        break;
    case CS_Prewind:
        cPrewindControl_loseFocus_a1(static_cast<cPrewindControl*>(this), a1);
        break;
    case CS_NaturalAir:
        this->cNaturalAirControl::loseFocus(a1);
        break;
    case CS_Spin:
        cSpinControl_loseFocus(static_cast<cSpinControl*>(this), a1);
        break;
    case CS_Railslide:
        cRailslideControl_loseFocus(static_cast<cRailslideControl*>(this), a1);
        break;
    case CS_Wipeout:
        cWipeoutControl_loseFocus(static_cast<cWipeoutControl*>(this), a1);
        break;
    case CS_Handplant:
        cHandplantControl_loseFocus(static_cast<cHandplantControl*>(this), a1);
        break;
    case CS_Bump: case CS_Gate: case CS_Reset: case CS_FinishLine: case CS_UberGrind: case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_gainControlState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cPrewindControl_gainFocus(void* p, int a1);
extern "C" void cNaturalAirControl_gainFocus(void* p, int a1);
extern "C" void cSpinControl_gainFocus(void* p, int a1);
extern "C" void cGateControl_gainFocus(void* p, int a1);
extern "C" void cRailslideControl_gainFocus(void* p, int a1);
extern "C" void cWipeoutControl_gainFocus(void* p, int a1);
extern "C" void cResetControl_gainFocus(void* p, int a1);
extern "C" void cFinishLineControl_gainFocus(void* p, int a1);
extern "C" void cHandplantControl_gainFocus(void* p, int a1);
extern "C" void cUberGrindControl_gainFocus(void* p, int a1);
/**
 * Tells the new current control part (by ControlState) that it has gained focus, through its gainFocus
 * function.
 *
 * Every control state but bump (CS_Bump) and void (CS_Void) has one.
 *
 * @param prev  the control state being left, passed on to gainFocus
 */
// Forwards to the handler for the AI's current state.
void cRiderHandler::gainControlState(int prev)
{
    switch (ControlState) {
    case CS_Cruise:
        static_cast<cCruiseControl*>(this)->gainFocus();
        break;
    case CS_BoardPress:
        static_cast<cBoardPressControl*>(this)->gainFocus();
        break;
    case CS_Prewind:
        cPrewindControl_gainFocus(static_cast<cPrewindControl*>(this), prev);
        break;
    case CS_NaturalAir:
        cNaturalAirControl_gainFocus(static_cast<cNaturalAirControl*>(this), prev);
        break;
    case CS_Spin:
        cSpinControl_gainFocus(static_cast<cSpinControl*>(this), prev);
        break;
    case CS_Gate:
        cGateControl_gainFocus(static_cast<cGateControl*>(this), prev);
        break;
    case CS_Railslide:
        cRailslideControl_gainFocus(static_cast<cRailslideControl*>(this), prev);
        break;
    case CS_Wipeout:
        cWipeoutControl_gainFocus(static_cast<cWipeoutControl*>(this), prev);
        break;
    case CS_Reset:
        cResetControl_gainFocus(static_cast<cResetControl*>(this), prev);
        break;
    case CS_FinishLine:
        cFinishLineControl_gainFocus(static_cast<cFinishLineControl*>(this), prev);
        break;
    case CS_Handplant:
        cHandplantControl_gainFocus(static_cast<cHandplantControl*>(this), prev);
        break;
    case CS_UberGrind:
        cUberGrindControl_gainFocus(static_cast<cUberGrindControl*>(this), prev);
        break;
    case CS_Bump:
    case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_updateControl);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Feeds this frame's control command to the current control part (by ControlState) through its update
 * function.
 *
 * States CS_Cruise .. CS_UberGrind each have one; the void state (CS_Void) does nothing.
 *
 * @param cmd  the control command (On Tour const tControlCmd&), passed on to the part's update
 */
// Forwards to the second handler for the AI's current state.
void cRiderHandler::updateControl(tControlCmd* cmd)
{
    switch (ControlState) {
    case CS_Cruise:
        this->cCruiseControl::update(&cmd->CruiseCmd);
        break;
    case CS_BoardPress:
        this->cBoardPressControl::update(&cmd->BoardPressCmd);
        break;
    case CS_Prewind:
        this->cPrewindControl::update(&cmd->PrewindCmd);
        break;
    case CS_Bump:
        this->cBumpControl::update(&cmd->BumpCmd);
        break;
    case CS_NaturalAir:
        this->cNaturalAirControl::update(&cmd->NaturalAirCmd);
        break;
    case CS_Spin:
        this->cSpinControl::update(&cmd->SpinCmd);
        break;
    case CS_Gate:
        this->cGateControl::update(&cmd->GateCmd);
        break;
    case CS_Railslide:
        this->cRailslideControl::update(&cmd->RailslideCmd);
        break;
    case CS_Wipeout:
        this->cWipeoutControl::update(&cmd->WipeoutCmd);
        break;
    case CS_Reset:
        this->cResetControl::update(&cmd->ResetCmd);
        break;
    case CS_FinishLine:
        this->cFinishLineControl::update(&cmd->FinishLineCmd);
        break;
    case CS_Handplant:
        this->cHandplantControl::update(&cmd->HandplantCmd);
        break;
    case CS_UberGrind:
        this->cUberGrindControl::update(&cmd->UberGrindCmd);
        break;
    case CS_Void:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler__getMotionStateName);
#ifdef SKIP_ASM
extern const char* cRiderHandler_motionStateNames[];
extern char str_Invalid[];

/**
 * Returns the name of the current motion state, "Ground" to "Handplant", for debug display.
 *
 * The bound check accepts 0-6 but the table cRiderHandler_motionStateNames has six entries, so MS_Num (6, the constructor's
 * initial value) reads the next data word as a string pointer.
 *
 * @return the state's name, or " -- Invalid -- " for a state above 6
 */
const char* cRiderHandler::_getMotionStateName()
{
    unsigned int state = (unsigned int)MotionState;
    if (state >= 7U) {
        return str_Invalid;
    }
    return cRiderHandler_motionStateNames[state];
}
#endif
//100%
INCLUDE_ASM("ai/computer", cRiderHandler__getControlStateName);
#ifdef SKIP_ASM
extern const char* ControlStateNames[];
extern char str_Invalid[];

/**
 * Returns the name of the current control state, "Cruise" to "Void", for debug display.
 *
 * The bound check accepts 0-14 but the table ControlStateNames has 14 entries, so CS_Num (14, the constructor's
 * initial value) reads the next data word as a string pointer.
 *
 * @return the state's name, or " -- Invalid -- " for a state above 14
 */
const char* cRiderHandler::_getControlStateName()
{
    unsigned int state = (unsigned int)ControlState;
    if (state >= 15U) {
        return str_Invalid;
    }
    return ControlStateNames[state];
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_resetRiderFX);
#ifdef SKIP_ASM
void cWorldPainterMan_reset_noarg() __asm__("cWorldPainterMan_reset__FPv");


/**
 * Resets all of the rider's visual FX parts, the world painter and the splash manager of the rider's view.
 *
 * Calls the reset entry of each of the 11 FX parts (BoardWake to Cheat; for most parts the function named
 * readFromReplayFrame, called without a stream), then cWorldPainterMan_reset() and, when the rider has a view
 * (mViewIndex >= 0), virtual slot 14 of cGame::SplashManager[mViewIndex].
 */
void cRiderHandler::resetRiderFX()
{
    this->cBoardWakeFX::reset();
    this->cBoardSparkFX::reset();
    this->cBoardTrailFX::reset();
    this->cSpeedBoostFX::reset();
    static_cast<cTrickBoostFX*>(this)->reset();
    this->cAirStreamerFX::reset();
    clearViewState();
    this->cPlayerIndicatorFX::reset();
    this->cDynamicSprayFX::reset();
    this->cPunchFX::reset();
    static_cast<cCheatFX*>(this)->reset();
    cWorldPainterMan_reset_noarg();
    int id = this->mViewIndex;
    if (id >= 0)
    {
        cSplashManager* obj = (cSplashManager*)SSXApp->Game->getSplashManager(id);
        if (((char*)obj) != 0)
        {
            obj->reset();
        }
    }
}
#endif

extern "C" void* cDynamicSprayFX_recordBurst(void*);

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_updateRiderFX);
#ifdef SKIP_ASM
extern "C" void cAngerFX_update(void*);
extern "C" void cBoardSparkFX_update(void*);
extern "C" void cDynamicSprayFX_update(void*);
extern "C" void cBoardTrailFX_update(void*);
extern int cRenderToggles_m_DisableAIVisualFX;


/**
 * Updates the rider's player lights and all 11 visual FX parts for this frame.
 *
 * Skipped for computer riders while the "Disable AI Visual FX" debug option (cRenderToggles_m_DisableAIVisualFX) is on. The lights
 * (PlayerLights, +0xD30) are reset first by cPlayerLights_Clear. On Tour's version takes an a_bIsLocalHuman flag
 * that this one lacks.
 */
void cRiderHandler::updateRiderFX()
{
    if (cRenderToggles_m_DisableAIVisualFX != 0) {
        if (isComputer())
            return;
    }
    Clear();
    this->cBoardWakeFX::update();
    cBoardSparkFX_update(static_cast<cBoardSparkFX*>(this));
    cBoardTrailFX_update(static_cast<cBoardTrailFX*>(this));
    this->cSpeedBoostFX::update();
    this->cTrickBoostFX::update();
    this->cAirStreamerFX::update();
    cAngerFX_update(static_cast<cAngerFX*>(this));
    this->cPlayerIndicatorFX::update();
    cDynamicSprayFX_update(static_cast<cDynamicSprayFX*>(this));
    this->cPunchFX::update();
    this->cCheatFX::update();
}
#endif
//100%
INCLUDE_ASM("ai/computer", cRiderHandler_renderRiderFX);
#ifdef SKIP_ASM
extern "C" void cAngerFX_render(void*);
extern int cRenderToggles_m_DisableAIVisualFX;


/**
 * Draws all 11 of the rider's visual FX parts.
 *
 * Skipped for computer riders while the "Disable AI Visual FX" debug option (cRenderToggles_m_DisableAIVisualFX) is on.
 */
void cRiderHandler::renderRiderFX()
{
    if (cRenderToggles_m_DisableAIVisualFX != 0) {
        if (isComputer())
            return;
    }
    this->cBoardWakeFX::render();
    this->cBoardSparkFX::render();
    this->cBoardTrailFX::render();
    this->cSpeedBoostFX::render();
    this->cTrickBoostFX::render();
    this->cAirStreamerFX::render();
    cAngerFX_render(static_cast<cAngerFX*>(this));
    this->cPlayerIndicatorFX::render();
    this->cDynamicSprayFX::render();
    this->cPunchFX::render();
    static_cast<cCheatFX*>(this)->render();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_recordSprayBurst__FPv);
#ifdef SKIP_ASM
// PORT: prototype mismatch. The project names this cRiderHandler_recordSprayBurst__FPv (one
// void* param), but every caller passes (self, vecA, vecB, int, float) and the
// body forwards them to cDynamicSprayFX_recordBurst with an extra 0 flag. The unit declares
// cDynamicSprayFX_recordBurst as (void*), so both are bound by asm label.
void cDynamicSprayFX_recordBurst_impl(void* self, void* a, void* b, int c, int flag, float x) __asm__("cDynamicSprayFX_recordBurst");

void cRiderHandler_recordSprayBurst_impl(void* self, void* a, void* b, int c, float x) __asm__("cRiderHandler_recordSprayBurst__FPv");

/**
 * Spawns the rider handler's landing / impact effect: forwards to cDynamicSprayFX_recordBurst on the effect at self + 0xB40.
 *
 * Callers pass the cRiderHandler as self; the extra 0 flag is inserted before @p x.
 *
 * @param pos  the contact position
 * @param dir  the contact normal
 * @param surfaceType  the surface type
 * @param x  the impact speed
 */
void cRiderHandler::recordSprayBurst(void* pos, void* dir, int surfaceType, float x)
{
    cDynamicSprayFX_recordBurst_impl(static_cast<cDynamicSprayFX*>(this), pos, dir, surfaceType, 0, x);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_writeToReplayFrame);
#ifdef SKIP_ASM
extern char gPaths[];
extern "C" void cRiderAnim_writeToReplayFrame(void* self, void* s);
extern "C" void cAnimModel_writeToReplayFrame(void* self, void* s);
extern "C" void cAirPredictor_writeToReplayFrame(void* self, void* s);
extern "C" void cRiderMetrix_writeToReplayFrame(void* self, void* s);
extern "C" int cPathSys_getTrackPathIndex(void* tree, void* path);
extern "C" int cPathSys_getAIPathIndex(void* tree, void* path);

/**
 * Writes the rider's state into one replay frame: the cRider, its helpers, every stateful part and its paths.
 *
 * In order: the first 0x6C0 bytes of the cRider; the rider anim, anim model, air predictor and metrix; the
 * line and wall hints (each the m_RID of the hint's patch, or -1, then the hint's 16 bytes); MotionState and
 * ControlState; each motion and control part that has state, and cCheatFX; 0x20 bytes each of mAIPathHint and
 * mTrackPathHint; and the IDs of the two paths (TrackPath and AIPath).
 *
 * @param data  the replay stream (On Tour cReplayFramePtr*), written through its virtual Write
 */
void cRiderHandler::writeToReplayFrame(cBxReplayFrame* data)
{
    cBxReplayFrame* st = data;
    st->write((const char*)static_cast<cRider*>(this), 1728);
    cRiderAnim_writeToReplayFrame(this->cGroundMotion::mRiderAnim, data);
    cAnimModel_writeToReplayFrame(this->cGroundMotion::mAnimModel, data);
    cAirPredictor_writeToReplayFrame(this->cGroundMotion::mAirPredictor, data);
    cRiderMetrix_writeToReplayFrame(this->cGroundMotion::mMetrix, data);
    unsigned int id0 = 0xFFFFFFFF;
    // The hint pointer, its mPatch and the patch's m_RID are read through plain pointers: direct member reads move
    // the rider load above the id0 store.
    tIntHint** lineHint = &this->cGroundMotion::mLineHint;
    const tPatchRecord** linePatch = &(*lineHint)->mPatch;
    const tPatchRecord* line = *linePatch;
    if (line != 0) {
        const unsigned int* lineId = &line->m_RID;
        id0 = *lineId;
    }
    st->write((const char*)&id0, 4);
    st->write((const char*)this->cGroundMotion::mLineHint, 0x10);
    unsigned int id1 = 0xFFFFFFFF;
    tIntHint** wallHint = &this->cGroundMotion::mWallHint;
    const tPatchRecord** wallPatch = &(*wallHint)->mPatch;
    const tPatchRecord* wall = *wallPatch;
    if (wall != 0) {
        const unsigned int* wallId = &wall->m_RID;
        id1 = *wallId;
    }
    st->write((const char*)&id1, 4);
    st->write((const char*)this->cGroundMotion::mWallHint, 0x10);
    st->write((const char*)&MotionState, 4);
    st->write((const char*)&ControlState, 4);
    this->cGroundMotion::writeToReplayFrame(data);
    this->cAirMotion::writeToReplayFrame(data);
    this->cWipeoutMotion::writeToReplayFrame(data);
    this->cRailslideMotion::writeToReplayFrame(data);
    this->cHandplantMotion::writeToReplayFrame(data);
    this->cBoardPressControl::writeToReplayFrame(data);
    this->cNaturalAirControl::writeToReplayFrame(data);
    this->cSpinControl::writeToReplayFrame(data);
    this->cGateControl::writeToReplayFrame(data);
    this->cRailslideControl::writeToReplayFrame(data);
    this->cWipeoutControl::writeToReplayFrame(data);
    this->cResetControl::writeToReplayFrame(data);
    this->cFinishLineControl::writeToReplayFrame(data);
    this->cHandplantControl::writeToReplayFrame(data);
    this->cUberGrindControl::writeToReplayFrame(data);
    this->cCheatFX::writeToReplayFrame(data);
    st->write((const char*)this->cGroundMotion::mAIPathHint, 0x20);
    st->write((const char*)this->cGroundMotion::mTrackPathHint, 0x20);
    int ids[2];
    ids[0] = cPathSys_getTrackPathIndex(gPaths, this->cGroundMotion::TrackPath);
    ids[1] = cPathSys_getAIPathIndex(gPaths, this->cGroundMotion::AIPath);
    PC_HOOK(marathon_replay_paths, this, ids, 1); // PC: a Marathon rider's own path system's (pc/net/marathon.cpp)
    st->write((const char*)ids, 8);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRiderHandler_readFromReplayFrame);
#ifdef SKIP_ASM
#include "world/worldcache.h"

extern char gPaths[];
extern "C" void cRiderAnim_readFromReplayFrame(void* self, void* s);
extern "C" void cAnimModel_readFromReplayFrame(void* self, void* s);
extern "C" void cAirPredictor_readFromReplayFrame(void* self, void* s);
extern "C" void cRiderMetrix_readFromReplayFrame(void* self, void* s);
extern "C" void cGroundMotion_readFromReplayFrame(void* self, void* s);
extern "C" void* cPathSys_getTrackPath(void* tree, int id);
extern "C" void* cPathSys_getAIPath(void* tree, int id);
extern "C" void cRiderAnimBase_setupAnimation(void* self, int a1);
extern "C" void cAnimModel_buildSkelMatrices(void* self);

static inline tPatchRecord* idxToPatch(unsigned int i)
{
    return (tPatchRecord*)(i << 2);
}

// A cache tag's record: the tag keeps its address >> 2 (0 = not loaded).
static inline tPatchRecord* tagToPatch(unsigned int memLoc)
{
    if (memLoc == 0) {
        return 0;
    }
    return idxToPatch(memLoc);
}

// A saved resource id: EA's local starts as tResourceID::Invalid() (retail stores -1 before reading it).
struct tSavedResourceID : public tResourceID {
    tSavedResourceID() : tResourceID(0xFFFFFFFF) {}
};

// The patch record that resource id @p id names, or 0 when its section is not loaded or its slot is empty: a section's
// cache table keeps each patch (type 1) as its address >> 2 (EA's inline world-cache lookup).
static inline tPatchRecord* getPatchRecord(tResourceID& id)
{
    cWorldCacheTable* table = cWorld_m_pTheWorld->m_pWorldCache->m_pSectionCacheTable[id.m_uiRID & 0xFF];
    if (table == 0) {
        return 0;
    }
    return tagToPatch(table->m_pCacheTable[1].m_pDataTag[id.m_uiRID >> 8].m_bfuiMemLoc);
}


/**
 * Restores the rider from one replay frame, reading back what cRiderHandler_writeToReplayFrame() wrote.
 *
 * Turns the saved world-object IDs back into hint patches (through the world cache) and the path IDs into
 * TrackPath and AIPath, resets the FX parts (all but the dynamic spray, which resetRiderFX() does
 * reset) and reads cCheatFX. It then copies mPosition into the focus box when there is one, updates the rider
 * anim (cRiderAnimBase_setupAnimation), rebuilds the skeleton matrices and refreshes the body spheres (cRider_updateCollideInfo).
 *
 * @param data  the replay stream (On Tour cReplayFramePtr*), read through its virtual Read
 */
void cRiderHandler::readFromReplayFrame(cBxReplayFrame* data)
{
    cBxReplayFrame* st = data;
    st->read((char*)static_cast<cRider*>(this), 1728);
    cRiderAnim_readFromReplayFrame(this->cGroundMotion::mRiderAnim, data);
    cAnimModel_readFromReplayFrame(this->cGroundMotion::mAnimModel, data);
    cAirPredictor_readFromReplayFrame(this->cGroundMotion::mAirPredictor, data);
    cRiderMetrix_readFromReplayFrame(this->cGroundMotion::mMetrix, data);
    int ids[2];
    tSavedResourceID lineId;
    st->read((char*)&lineId, 4);
    st->read((char*)this->cGroundMotion::mLineHint, 0x10);
    if (~lineId.m_uiRID != 0) {
        this->cGroundMotion::mLineHint->mPatch = getPatchRecord(lineId);
    }
    tSavedResourceID wallId;
    st->read((char*)&wallId, 4);
    st->read((char*)this->cGroundMotion::mWallHint, 0x10);
    if (~wallId.m_uiRID != 0) {
        this->cGroundMotion::mWallHint->mPatch = getPatchRecord(wallId);
    }
    st->read((char*)&MotionState, 4);
    st->read((char*)&ControlState, 4);
    cGroundMotion_readFromReplayFrame(((char*)this), data);
    this->cAirMotion::readFromReplayFrame(data);
    this->cWipeoutMotion::readFromReplayFrame(data);
    this->cRailslideMotion::readFromReplayFrame(data);
    this->cHandplantMotion::readFromReplayFrame(data);
    this->cBoardPressControl::readFromReplayFrame(data);
    this->cNaturalAirControl::readFromReplayFrame(data);
    this->cSpinControl::readFromReplayFrame(data);
    this->cGateControl::readFromReplayFrame(data);
    this->cRailslideControl::readFromReplayFrame(data);
    this->cWipeoutControl::readFromReplayFrame(data);
    this->cResetControl::readFromReplayFrame(data);
    this->cFinishLineControl::readFromReplayFrame(data);
    this->cHandplantControl::readFromReplayFrame(data);
    this->cUberGrindControl::readFromReplayFrame(data);
    this->cBoardWakeFX::reset();
    this->cBoardSparkFX::reset();
    this->cBoardTrailFX::reset();
    this->cSpeedBoostFX::reset();
    static_cast<cTrickBoostFX*>(this)->reset();
    this->cAirStreamerFX::reset();
    clearViewState();
    this->cPlayerIndicatorFX::reset();
    this->cPunchFX::reset();
    this->cCheatFX::readFromReplayFrame(data);
    st->read((char*)this->cGroundMotion::mAIPathHint, 0x20);
    st->read((char*)this->cGroundMotion::mTrackPathHint, 0x20);
    st->read((char*)ids, 8);
    this->cGroundMotion::TrackPath = (cTrackPath*)cPathSys_getTrackPath(gPaths, ids[0]);
    this->cGroundMotion::AIPath = (cAIPath*)cPathSys_getAIPath(gPaths, ids[1]);
    PC_HOOK(marathon_replay_paths, this, ids, 0); // PC: a Marathon rider's own path system's (pc/net/marathon.cpp)
    cFocusBox* focusBox = this->cGroundMotion::mFocusBox;
    if (focusBox != 0) {
        focusBox->Position = this->cGroundMotion::mPosition;
    }
    cRiderAnimBase_setupAnimation(this->cGroundMotion::mRiderAnim, 0);
    cAnimModel_buildSkelMatrices(this->cGroundMotion::mAnimModel);
    updateCollideInfo();
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_initPath);
#ifdef SKIP_ASM
extern "C" void* cPathSys_getStartpoint(void*, int, int);
extern char gPaths[];
extern "C" float cRider_getStartGateHorizOffset(void* self);


void cRider_putAt_112180(void* self, t4Vector* a, t4Vector* b, float t, int n) __asm__("cRider_putAt");
extern "C" float cPath_intersectPath1(void* path, void* a1, void* a2, void* a3, void* hint, int n);
t4Vector cPath_getPathPos_112180(void* path, int* inRange, float t) __asm__("cPath_getPathPos");

/**
 * Attaches the rider to its start point's track and AI paths, optionally placing it at the start gate first.
 *
 * Gets start point mAIIndex of type 1 from gPaths (cPathSys_getStartpoint, On Tour cPathSys::getStartpoint). With @p flag the
 * rider is put at the start position moved along the start direction by cRider_getStartGateHorizOffset (On Tour
 * getStartGateHorizOffset), facing that direction, with AI anim 5 (cRider_putAt, putAt).
 *
 * Then the path hints (mAIPathHint, mTrackPathHint) are reset (NodeID = -1), the start point's InitTrackPath and
 * InitAIPath are stored in TrackPath / AIPath, the distance to the finish (mDistToFinish and MinDistanceLeft) is the
 * track length (+0x38) minus the rider's position on the track path (0 if past the end), the AI path position goes to
 * PrevPathParam / PathParam, and IntersectPos is the AI path point 796 units ahead.
 *
 * @param flag  On Tour resetPosition: also move the rider to the start gate
 */
void cRider::initPath(int flag)
{
    tPathStartpoint* startPoint = (tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, mAIIndex);
    PC_HOOK(freeroam_spawn, this, &startPoint); // PC: a multi-rider free ride's start row (pc/net/freeride.cpp)
    if (flag)
    {
        t4Vector dir;
        t4Vector pos;
        dir.x = startPoint->Dir.x;
        dir.y = startPoint->Dir.y;
        dir.z = startPoint->Dir.z;
        dir.w = 0.0f;
        pos.x = startPoint->Pos.x;
        pos.y = startPoint->Pos.y;
        pos.z = startPoint->Pos.z;
        pos.w = 1.0f;
        Vec4AddInPlaceSplitByValueNoReorder(pos, Vec4ScaleNoClobber(dir, cRider_getStartGateHorizOffset((char*)this)));
        cRider_putAt_112180(((char*)this), &pos, &dir, 0.0f, 5);
        PC_HOOK(track_start, this, &pos, &dir);
    }
    mAIPathHint->NodeID = -1;
    mTrackPathHint->NodeID = -1;
    TrackPath = startPoint->InitTrackPath;
    AIPath = startPoint->InitAIPath;
    t4Vector up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 0.0f;
    up.w = 1.0f;
    float out;
    float res = cPath_intersectPath1(TrackPath, &mPosition, &up, &out, mTrackPathHint, 1);
    float trackLen = TrackPath->BaseDistanceLeft;
    if (trackLen < res)
        res = 0.0f;
    mDistToFinish = MinDistanceLeft = trackLen - res;
    PC_HOOK(track_path_init, this); // PC: an imported track's laps (pc/tracks)
    res = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
    PrevPathParam = PathParam = res;
    t4Vector pos2 = cPath_getPathPos_112180(AIPath, 0, res + 796.0f);
    *(&IntersectPos) = pos2;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_updateTrackPath);
#ifdef SKIP_ASM
extern tPathEventNode cRider_updateTrackPath_pathEventsPrev[];
extern "C" void* MEM_copy(void*, void*, int);
extern "C" void cRider_checkTrackPathEvents(cRider* self, float* a, float* b, t4Vector* c);
extern "C" void cRider_checkTrackPathSwitch(cRider* self, int a);
extern "C" float cPath_getLength(void* self);


/**
 * Tracks the rider along its track path: switches path when needed and raises the path events it enters and leaves.
 *
 * Copies the rider's current event list (PathEventsCur, NumPathEventsCur entries) to
 * cRider_updateTrackPath_pathEventsPrev, then cRider_checkTrackPathEvents (On Tour checkTrackPathEvents) gives the
 * distance from the path, the path position and point. While the rider has distance left (MinDistanceLeft > 0) it
 * calls cRider_checkTrackPathSwitch (On Tour checkTrackPathSwitch) with 0 when more than 500 off the path (only
 * every 60th AITick), with 1 within 200 of the path's end, or with 0 when the path's vtable slot 2 says to; a path
 * change resets mTrackPathHint and re-measures.
 *
 * Each event in the new list is reported with cRider_flagEventPathEvent as current, flagged as previous too
 * when it was in the old list; old events no longer present are reported as previous only.
 */
void cRider::updateTrackPath()
{
    MEM_copy(cRider_updateTrackPath_pathEventsPrev, PathEventsCur, NumPathEventsCur << 4);
    int n = NumPathEventsCur;
    t4Vector pathPos;
    float pathDistXY;
    float pathParam;
    checkTrackPathEvents(&pathDistXY, &pathParam, &pathPos);
    if (0.0f < MinDistanceLeft)
    {
        void* old = TrackPath;
        if (500.0f < pathDistXY && SSXApp->Game->AI->AITick % 60 == 0)
            this->checkTrackPathSwitch(0);
        else if (cPath_getLength(TrackPath) - 200.0f < pathParam)
            this->checkTrackPathSwitch(1);
        else
        {
            cTrackPath* trackPath = TrackPath;
            if (trackPath->isForkInPath(MinDistanceLeft, mDistToFinish))
                this->checkTrackPathSwitch(0);
        }
        if ((void*)TrackPath != old)
        {
            mTrackPathHint->NodeID = -1;
            checkTrackPathEvents(&pathDistXY, &pathParam, &pathPos);
        }
    }
    int i;
    for (i = 0; i < NumPathEventsCur; i++)
    {
        int j;
        for (j = 0; j < n; j++)
        {
            if (PathEventsCur[i].Type == cRider_updateTrackPath_pathEventsPrev[j].Type
                && PathEventsCur[i].Arg == cRider_updateTrackPath_pathEventsPrev[j].Arg)
            {
                cRider_updateTrackPath_pathEventsPrev[j].Type = 0;
                break;
            }
        }
        flagEventPathEvent(&PathEventsCur[i], j < n, 1);
    }
    for (i = 0; i < n; i++)
    {
        if (cRider_updateTrackPath_pathEventsPrev[i].Type)
            flagEventPathEvent(&cRider_updateTrackPath_pathEventsPrev[i], 1, 0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_calculateAheadDist);
#ifdef SKIP_ASM
/**
 * Returns how far ahead along the path the rider aims: the normal look-ahead or a short one.
 *
 * @param useNormalDistance  On Tour UseNormalDistance: use the normal look-ahead distance
 * @return 796.0 when @p useNormalDistance is set, else 200.0
 */
float cRider::calculateAheadDist(int useNormalDistance)
{
    float aheadDist = 796.0f;
    if (useNormalDistance == 0) {
        aheadDist = 200.0f;
    }
    return aheadDist;
}
#endif

// R5900 128-bit GPR quadword, for functions that copy/return a 16-byte
// block via a single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("ai/computer", cRider_setAimTarget);
#ifdef SKIP_ASM
/**
 * Makes the path look-ahead point the rider's aim target.
 *
 * Copies the 16-byte vector at +0x4A0 (the look-ahead point cRider_initPath and the path updates set) to +0x4B0. On
 * Tour's version takes a UseNormalDistance bool it never reads; retail's has no argument.
 *
 * @return the copied vector (an artefact of the C; the caller ignores it)
 */
extern "C" cQuad128 cRider_setAimTarget(cRider* self)
{
    cQuad128 aimPoint = *(cQuad128*)&self->IntersectPos;
    *(cQuad128*)&self->AimTargetPos = aimPoint;
    return aimPoint;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_isPipeJump__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is doing a pipe jump; a stub that always says no.
 *
 * @return always 0
 */
int cRider::isPipeJump()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_updateAIPath);
#ifdef SKIP_ASM


// PORT: the unit defines cRider_isPipeJump as int; here its result is used as a bool (xori 1).
bool cRider_isPipeJump_b(void* self) __asm__("cRider_isPipeJump__FPv");
// PORT: the unit defines cRider_setAimTarget(void* self); callers pass a second arg in $5.
cQuad128 cRider_setAimTarget_2(void* self, int a) __asm__("cRider_setAimTarget");
extern "C" float cPath_intersectPath1(void* path, void* a1, void* a2, void* a3, void* hint, int n);
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);
t4Vector cPath_getPathPos_1125C0(void* path, int* inRange, float t) __asm__("cPath_getPathPos");
extern "C" float cPath_getLength(void* self);
extern "C" void cRider_checkAIPathSwitch(cRider* self, int a);

static inline float atan2_001125C0(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f) {
            return y;
        }
        if (y >= 0.0f) {
            return 1.5707963705062866f;
        }
        return -1.5707963705062866f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f) {
        if (y > 0.0f) {
            a += 3.1415927410125732f;
        } else {
            a -= 3.1415927410125732f;
        }
    }
    return a;
}

/**
 * Follows the rider along its AI path: position on it, look-ahead aim point, path switching and the heading to aim for.
 *
 * Keeps the previous path position (+0x4C0 = +0x4C4), then intersects the rider's position (+0x110) with the AI path
 * (+0xAB8): cPath_intersectPath1 with mAIPathHint normally, or the hint-less cPath_intersectPath for a pipe jump (cRider_isPipeJump__FPv,
 * which always says no). The closest point goes to +0x490 and the distance off the path to +0x4C8. The aim point +0x4A0
 * is the path point cRider_calculateAheadDist further on, and cRider_setAimTarget copies it to the
 * aim target.
 *
 * While the rider still has distance left (+0x4D4 > 0) it calls cRider_checkAIPathSwitch with 0 when more than
 * 500 off the path (only every 60th AITick), with 1 within 200 of the path's end, or with 0 when the path's vtable slot
 * 2 says so. Finally +0x4CC = atan2 of the aim point minus the closest point (x/y).
 */
void cRider::updateAIPath()
{
    PrevPathParam = PathParam;
    int nf = !cRider_isPipeJump_b((char*)this);
    if (nf)
        PathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, nf);
    else
        PathParam = cPath_intersectPath(AIPath, &mPosition, &PathPos, &PathDistXY, 0);
    float k = calculateAheadDist(nf);
    *(&IntersectPos) = cPath_getPathPos_1125C0(AIPath, 0, PathParam + k);
    cRider_setAimTarget_2(((char*)this), nf);
    if (0.0f < MinDistanceLeft)
    {
        if (500.0f < PathDistXY && SSXApp->Game->AI->AITick % 60 == 0)
            checkAIPathSwitch(0);
        else if (cPath_getLength(AIPath) - 200.0f < PathParam)
            checkAIPathSwitch(1);
        else
        {
            cAIPath* aiPath = AIPath;
            if (aiPath->isForkInPath(PrevPathParam, PathParam))
                checkAIPathSwitch(0);
        }
    }
    float dx = IntersectPos.x - PathPos.x;
    float dy = IntersectPos.y - PathPos.y;
    PathHeading = atan2_001125C0(dy, dx);
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_checkTrackPathSwitch);
#ifdef SKIP_ASM

extern char gPaths[];
extern "C" int cPathSys_getNearTrackPaths(void* tree, void* pos, cTrackPath** out, int maxOut);
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);
t4Vector cPath_getPathPos_1127F0(void* path, int* inRange, float t) __asm__("cPath_getPathPos");

/**
 * Picks the best track path near the rider, optionally ignoring the current one.
 *
 * The probe point is the rider's position (+0x110) moved along its velocity (mVelocity) by the normal look-ahead
 * (cRider_calculateAheadDist(self, 1)), or the position itself when standing still. Up to 3 nearby track paths come from
 * cPathSys_getNearTrackPaths (On Tour cPathSys::getNearTrackPaths). Each (except the current one when @p skipCur) is scored by the
 * squared distance from the rider to its nearest point plus that from the probe to the point 796 further along; the
 * lowest wins and becomes the track path (+0xAB4).
 *
 * For the current path, a position more than 1592 away from the expected distance-to-finish (+0x4D0) resets
 * mTrackPathHint.
 *
 * @param skipCur  On Tour mustSwitch: never keep the current track path
 */
void cRider::checkTrackPathSwitch(int skipCur)
{
    cTrackPath* paths[3];
    t4Vector out;
    t4Vector pos;
    float len = Vec4Length(*(&mVelocity));
    void* best = TrackPath;
    float bestD = 9.999999933815813e+36f;
    if (len == 0.0f) {
        pos = *(&mPosition);
    } else {
        float aheadScale = calculateAheadDist(1) / len;
        pos = Vec4AddNoClobber(*(&mPosition), Vec4ScaleNoClobber(*(&mVelocity), aheadScale));
    }
    int n = cPathSys_getNearTrackPaths(gPaths, &pos, paths, 3);
    for (int i = 0; i < n; i++) {
        if (skipCur && paths[i] == (void*)TrackPath) {
            continue;
        }
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &pos, &out, &tOut, 1);
        if (paths[i] == (void*)TrackPath) {
            if (1592.0f < __builtin_fabsf(paths[i]->BaseDistanceLeft - mDistToFinish - nearParam)) {
                mTrackPathHint->NodeID = -1;
            }
        }
        nearParam += 796.0f;
        t4Vector aheadDelta = Vec4SubNoClobber(pos, cPath_getPathPos_1127F0(paths[i], 0, nearParam));
        t4Vector nearDelta = Vec4SubNoClobber(*(&mPosition), out);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (dist < bestD) {
            best = paths[i];
            bestD = dist;
        }
    }
    TrackPath = (cTrackPath*)best;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_checkAIPathSwitch);
#ifdef SKIP_ASM

extern char gPaths[];
extern "C" int cPathSys_getNearAIPaths(void* tree, void* pos, cAIPath** out, int maxOut, int a4);
extern "C" float cPath_getLength(void* self);
extern "C" float cPath_intersectPath1(void* path, void* a1, void* a2, void* a3, void* hint, int n);
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);
t4Vector cPath_getPathPos_112A50(void* path, int* inRange, float t) __asm__("cPath_getPathPos");


/**
 * Picks a better AI path near the rider and moves the rider onto it.
 *
 * The probe point is the rider's position moved 796 along its velocity (or the position when still). Up to 6 nearby AI
 * paths come from cPathSys_getNearAIPaths (On Tour cPathSys::getNearAIPaths); a path is skipped when it is the current
 * one and @p keep is set, or when the rider is within 200 of its end. A rider whose vtable slot 9 (isComputer) returns
 * true picks the path with the highest slot-20 score (cComputer_scorePath; cPlayer_scorePath returns 0), others the one
 * whose near and look-ahead points are closest. A winner equal to the current path counts as no change.
 *
 * On a change: the AI path (+0xAB8) is replaced, mAIPathHint reset, and the path position (+0x4C4 and +0x4C0), closest
 * point (+0x490), distance off the path (+0x4C8) and aim point (+0x4A0, 796 ahead) are recomputed.
 *
 * @param keep  On Tour mustSwitch: do not consider the current AI path
 */
void cRider::checkAIPathSwitch(int keep)
{
    if (PC_HOOK_HANDLED(track_path_switch, this, keep)) // PC: an imported track's own path switch (pc/tracks)
        return;
    cAIPath* paths[6];
    t4Vector out;
    t4Vector pos;
    float len = Vec4Length(*(&mVelocity));
    cAIPath* best = 0;
    float bestD = 9.999999933815813e+36f;
    float bestW = -1.0f;
    if (len == 0.0f) {
        pos = *(&mPosition);
    } else {
        pos = Vec4AddNoClobber(*(&mPosition), Vec4ScaleNoClobber(*(&mVelocity), 796.0f / len));
    }
    int n = cPathSys_getNearAIPaths(gPaths, &pos, paths, 6, 0);
    for (int i = 0; i < n; i++) {
        if (paths[i] == AIPath && keep) {
            continue;
        }
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &pos, &out, &tOut, 1);
        if (cPath_getLength(paths[i]) - 200.0f < nearParam) {
            continue;
        }
        t4Vector aheadDelta = Vec4SubNoClobberVolatile(pos, cPath_getPathPos_112A50(paths[i], 0, nearParam + 796.0f));
        t4Vector nearDelta = Vec4SubNoClobberVolatile(*(&mPosition), out);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (isComputer() == true) {
            dist = scorePath(paths[i]);
            if (bestW < dist) {
                best = paths[i];
                bestW = dist;
                if (best == AIPath) {
                    best = 0;
                }
            }
        } else {
            if (dist < bestD) {
                best = paths[i];
                bestD = dist;
                if (best == AIPath) {
                    best = 0;
                }
            }
        }
    }
    if (best != 0) {
        AIPath = best;
        mAIPathHint->NodeID = -1;
        float pathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
        PathParam = pathParam;
        *(&IntersectPos) = cPath_getPathPos_112A50(AIPath, 0, pathParam + 796.0f);
        PrevPathParam = PathParam;
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_switchToResetPath);
#ifdef SKIP_ASM


extern char gPaths[];
int cPathSys_getNearResetPaths_112D58(void* self, void* a1, void** out, int maxOut) __asm__("cPathSys_getNearResetPaths__FPv");
extern "C" float cPath_intersectPath(void* path, void* a1, void* a2, void* a3, int n);
extern "C" float cPath_intersectPath1(void* path, void* a1, void* a2, void* a3, void* hint, int n);
extern "C" float cPath_getLength(void* self);
t4Vector cAIPath_getResetPos_112D58(void* path, float* t) __asm__("cAIPath_getResetPos");

/**
 * Moves the rider onto the nearest reset path, ready to be put back on the course.
 *
 * Up to 6 reset paths near the rider (+0x110) come from cPathSys_getNearResetPaths__FPv (On Tour cPathSys::getNearResetPaths). For a
 * non-human rider (cBeing vtable slot 8) a path within 200 of its end is skipped; each candidate is scored by the
 * squared distance to its nearest point plus that to its reset position 796 further on (cAIPath_getResetPos), and the lowest
 * that differs from the current AI path wins.
 *
 * With no AI path at all it returns; otherwise the winner (if any) becomes the AI path, mAIPathHint is reset, the path
 * position (+0x4C4, +0x4C0) re-measured, and the closest point (+0x490) and aim point (+0x4A0, 796 on) are taken from
 * the path's reset positions.
 */
void cRider::switchToResetPath()
{
    if (PC_HOOK_HANDLED(track_reset_path, this)) // PC: an imported track's own reset placement (pc/tracks)
        return;
    void* paths[6];
    t4Vector pos;
    int n = cPathSys_getNearResetPaths_112D58(gPaths, &mPosition, paths, 6);
    void* best = 0;
    float bestD = 9.999999933815813e+36f;
    int i;
    for (i = 0; i < n; i++)
    {
        float tOut;
        float nearParam = cPath_intersectPath(paths[i], &mPosition, &pos, &tOut, 1);
        float len = cPath_getLength(paths[i]);
        if (isHuman() == 0 && len - 200.0f < nearParam)
            continue;
        float aheadParam = nearParam + 796.0f;
        t4Vector aheadDelta = Vec4SubNoClobber(*(&mPosition), cAIPath_getResetPos_112D58(paths[i], &aheadParam));
        t4Vector nearDelta = Vec4SubNoClobber(*(&mPosition), pos);
        float dist = Vec4Dot(nearDelta, nearDelta) + Vec4Dot(aheadDelta, aheadDelta);
        if (dist < bestD)
        {
            best = paths[i];
            bestD = dist;
            if (best == (void*)AIPath)
                best = 0;
        }
    }
    if (AIPath == 0)
        return;
    if (best)
        AIPath = (cAIPath*)best;
    mAIPathHint->NodeID = -1;
    PathParam = cPath_intersectPath1(AIPath, &mPosition, &PathPos, &PathDistXY, mAIPathHint, 1);
    *(&PathPos) = cAIPath_getResetPos_112D58(AIPath, (float*)(&PathParam));
    float aimParam = PathParam + 796.0f;
    *(&IntersectPos) = cAIPath_getResetPos_112D58(AIPath, &aimParam);
    PrevPathParam = PathParam;
}
#endif

extern "C" void cRider_flagEventPathCheckpoint(cRider* self, int* checkpoint);

//100%
INCLUDE_ASM("ai/computer", cRider_checkTrackPathEvents);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: an extra `dist` read and the `cp` pointer (cp->DistanceLeft re-read) keep jump.c under its duplicate-insn
// limit; plain form 97.81%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern float cPath_intersectPath1_2FB0(void* track, void* pos, void* iPos, float* iDistXY, tPathIntersectInfo* pi, int is2D) __asm__("cPath_intersectPath1");
extern char gPaths[];

// cTrackPath's vtable entry (g++ 2.95 layout: this-delta, index, fn).

/**
 * Measures the rider's progress on its track path, fires the checkpoints it passed and gathers the events in range.
 *
 * Intersects the rider with the track path (+0xAB4, mTrackPathHint) and sets mDistToFinish = path length (+0x38) - path
 * position. When the rider moved forward (below the previous distance at +0x4D4), every one of gPaths' 6 checkpoints
 * between the old and new distance (the list ends at a zero entry) goes to cRider_flagEventPathCheckpoint, the
 * path's vtable slot 1 collects up to 12 events in the covered range into +0x4DC (count in NumPathEventsCur), and +0x4D4
 * advances. Otherwise the same query runs on the empty range at the old distance.
 *
 * @param vself  the rider (this)
 * @param pathDistXY  receives the rider's distance from the path
 * @param pathParam  receives the rider's position along the path
 * @param pathPos  receives the nearest point on the path
 */
// cRider::checkTrackPathEvents(float& pathDistXY, float& pathParam, t4Vector& pathPos) (On Tour name)
extern "C" void cRider_checkTrackPathEvents(cRider* vself, float* pathDistXY, float* pathParam, t4Vector* pathPos)
{
    cRider* self = (cRider*)vself;
    float trackParam = cPath_intersectPath1_2FB0(self->TrackPath, &self->mPosition, pathPos, pathDistXY, self->mTrackPathHint, 1);
    *pathParam = trackParam;
    cTrackPath* track = self->TrackPath;
    float cur = self->MinDistanceLeft;
    float distLeft = track->BaseDistanceLeft - trackParam;
    PC_HOOK(track_path_dist, self, &distLeft); // PC: an imported track's laps (pc/tracks)
    self->mDistToFinish = distLeft;
    if (distLeft < cur)
    {
        cPathSys* tbl = (cPathSys*)gPaths;
        for (int i = 0; i < 6; i++)
        {
            tPathCheckpoint* cp = &tbl->CheckpointList[i];
            float dist = tbl->CheckpointList[i].DistanceLeft;
            if (dist == 0.0f || dist < self->mDistToFinish)
                break;
            if (cp->DistanceLeft < self->MinDistanceLeft)
                cRider_flagEventPathCheckpoint(self, (int*)cp);
        }
        cTrackPath* curTrack = self->TrackPath;
#if RETAIL_VTABLES
        sVEntry<int(void*, float, float, void*, int)>* vt =
            (sVEntry<int (void*, float, float, void*, int)>*)VPTR_OF(cPath, curTrack);
        self->NumPathEventsCur = vt[1].fn(vthis(curTrack, vt[1]), self->MinDistanceLeft, self->mDistToFinish, (char*)&self->PathEventsCur[0], 0xC);
#else
        self->NumPathEventsCur = curTrack->getEventsInRange(self->MinDistanceLeft, self->mDistToFinish,
                                                            &self->PathEventsCur[0], 0xC);
#endif /* RETAIL_VTABLES */
        self->MinDistanceLeft = self->mDistToFinish;
    }
    else
    {
#if RETAIL_VTABLES
        sVEntry<int(void*, float, float, void*, int)>* vt =
            (sVEntry<int(void*, float, float, void*, int)>*)VPTR_OF(cPath, track);
        self->NumPathEventsCur = vt[1].fn(vthis(track, vt[1]), cur, cur, (char*)&self->PathEventsCur[0], 0xC);
#else
        self->NumPathEventsCur = track->getEventsInRange(cur, cur, &self->PathEventsCur[0], 0xC);
#endif /* RETAIL_VTABLES */
    }
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_getDistanceLeft__FPv);
#ifdef SKIP_ASM
/**
 * Returns the distance the rider still has to go along the track path.
 *
 * @return mDistToFinish (+0x4D0)
 */
float cRider::getDistanceLeft()
{
    return mDistToFinish;
}
#endif

//100%
INCLUDE_ASM("ai/computer", cRider_getTotalPathDistance__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's total path distance, the float at +0x4D8 that cRider_setTotalPathDistance sets.
 *
 * cRider_estimateFinishTick and cRider_estimateFinishScore subtract mDistToFinish from it to get the distance covered.
 *
 * @return the float at +0x4D8
 */
float cRider::getTotalPathDistance()
{
    return TotalPathDistance;
}
#endif

//100%
INCLUDE_ASM("ai/computer", __13cAirPredictor);
#ifdef SKIP_ASM
extern "C" void cAirPredictor_reset(char* self);

/**
 * Constructs an air predictor: marks it unused and resets its flight state.
 *
 * Stores -1 at +0x30, then cAirPredictor_reset.
 */
cAirPredictor::cAirPredictor()
{
    GuessLandPatchRID = 0xFFFFFFFF;
    cAirPredictor_reset((char*)this);
}
#endif

//100%
INCLUDE_ASM("ai/computer", _$_13cAirPredictor);
#ifdef SKIP_ASM
void operator_delete(int* ptr);

/**
 * Destroys an air predictor; it owns nothing, so this only frees the object when asked.
 */
cAirPredictor::~cAirPredictor()
{
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAirPredictor__cAirPredictor(cAirPredictor* self, int flags) __asm__("_$_13cAirPredictor");
extern "C" void cAirPredictor__cAirPredictor(cAirPredictor* self, int flags)
{
    self->cAirPredictor::~cAirPredictor();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

