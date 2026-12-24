#ifndef AI_COMPUTER_H
#define AI_COMPUTER_H
#pragma interface

// cComputer: a computer-controlled rider: the race's AI riders (cAI::Computers[5], cAI_initComputerRiders) and the
// podium/lodge actors (cAI::Actors[5], cAI_initComputerActors, constructed with isActor = 1). Both are
// `cComputer_cComputer(cMemMan_alloc(0x1A90, "ComputerRider" / "ComputerActorRider", 0x80000000, 0), 1, isActor)`.
// EA's source is d:/ssx/code/source/ai/computer.cpp (preview assert path); the header name is the unit's.
//
// Size 0x1A90: [R] the allocations above; = 0xF50 + sizeof(cRider) 0xB40.
// Bases (On Tour: class cComputer : cRiderHandler, cComputerState, with cRider a *virtual* base):
//   0x000-0xDF0  cRiderHandler (ai/riderhandler.h), exactly as in cPlayer (ai/player.h): 31 rider parts deriving
//                virtually from cRider, then cPlayerLights, MotionState, ControlState and the vptr (here
//                _vt$9cComputer).
//   0xDF0-0xF40  cComputerState (On Tour: size 0xD0, no vptr). Retail's is 0x150: its bools are words and the three
//                history tables have 15 entries (On Tour 7). Placed as a block: [R] cComputer::Init (cComputer_Init)
//                stores mGrabID = -1 at 0xE0C, mStartJumpPos/mEndJumpPos (t4Vector, sq) at 0xE50/0xE60, mTargetID = -1
//                at 0xE70, clears the three 0x3C tables at 0xE7C/0xEB8/0xEF4 and mCruiseLogicID (sh) at 0xF38 - every
//                one at On Tour's offset re-computed with 4-byte bools and 15-entry tables from 0xDF0.
//   0xF40-0xF50  cComputer's own fields (Input, cruiseLogic).
//   0xF50-0x1A90 cRider, the virtual base (ai/rider.h); its vtables there are _vt$9cComputer$6cRider (cComputer_cRider_vtbl,
//                deltas -0xF50/-0x1610) and _vt$9cComputer$13cScriptObject (cComputer_cScriptObject_vtbl).
//
// Member names are EA's, from SSX On Tour's PSP DWARF (cComputer, cComputerState, cRiderHandler), placed by:
//   [P] the July 2003 preview's inline accessors (getCurrentTarget lw 0xE20, setInput sw 0xEF0, setCruiseLogic
//       sh 0xEE8 + PMF 0xEF4, isAboutToRail lw ...), +0x50 in retail for cComputer's block;
//   [R] retail's constructor/Init and the out-of-line accessors in ai/control/handplantcontrol: cComputer_setInput
//       setInput (sw 0xF40), cComputer_getCurrentTarget getCurrentTarget (lw 0xE70), cComputer_isAboutToRail isAboutToRail (lw 0xE20),
//       cComputer_setCruiseLogic setCruiseLogic (PMF cComputer_mCruiseLogic[i] -> 0xF44, i -> 0xF38);
//   [U] how retail code uses the field (setIndividualRiderDifficulty, updateRiderDifficulty, the four
//       shouldRider* tests, chooseRandom*Grab, scorePath, checkForBlock ...);
//   [O] On Tour's member order alone, where the fields on both sides are placed by [P], [R] or [U].
// Unnamed fields are unk_XXX; rename only with evidence.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"

struct cInput;
struct cReplayFramePtr;

// g++ 2.95 pointer to member function (8 bytes): {delta, index, pfn | delta2}. The static cComputer::mCruiseLogic[4]
// ([O]; retail cComputer_mCruiseLogic) holds four non-virtual ones (index -1): cComputer_jumpSetupCruise, cComputer_followPathCruise, cComputer_avoidTargetCruise
// ([O] avoidTargetCruise) and cComputer_attackTargetCruise, each of which also switches the logic (writes cruiseLogic/mCruiseLogicID).
struct tComputerCruiseLogic {
    short delta;      // 0x0 [U] cComputer_getCruiseCmd (the call through it)
    short index;      // 0x2 [U] cComputer_getCruiseCmd tests it (-1 in every cComputer_mCruiseLogic entry: non-virtual)
    union {
        void* pfn;    // 0x4 [U] cComputer_getCruiseCmd (non-virtual)
        short delta2; // 0x4 [U] cComputer_getCruiseCmd (virtual: offset of the vptr)
    } u;
};

CHECK_OFFSET(tComputerCruiseLogic, delta, 0x0);
CHECK_OFFSET(tComputerCruiseLogic, index, 0x2);
CHECK_OFFSET(tComputerCruiseLogic, u, 0x4);
CHECK_SIZE(tComputerCruiseLogic, 0x8);

struct cAIPath;

struct cBxReplayFrame;
struct t4Vector;
struct tBoardPressCmd;
struct tCruiseCmd;
struct tGateCmd;
struct tNaturalAirCmd;
struct tPrewindCmd;
struct tRailslideCmd;
struct tSpinCmd;
struct tWipeoutCmd;
union tControlCmd;

// EA's cComputerState ([O] class cComputerState, a base of cComputer), the retail layout of the block cComputer
// inlines at 0xDF0 (see the notes above: 4-byte bools, 15-entry tables; size 0x150, [R] cComputer_writeToReplayFrame /
// readFromReplayFrame copy 336 bytes from +0xDF0). The members are cComputer's own, at offsets less 0xDF0. Code that
// reached them through the base (retail addresses mTargetID as +0x80 from a +0xDF0 pointer: followPathCruise,
// attackTargetCruise, avoidTargetCruise) uses this type for the base subobject.
struct cComputerState {
    float mDesiredSpeed;       // 0x000 [O]; [R] Init = 0; [U] float (cComputer_getPrewindCmd, cComputer_getGateCmd)
    float mAccuracy;           // 0x004 [O]; [R] Init = 1.0f
    float mRiderDifficulty;    // 0x008 [O]; [U] set by setIndividualRiderDifficulty / updateRiderDifficulty
    float mTrickDifficulty;    // 0x00C [O]; [U] set by the same; read by the four shouldRider* tests
                               //       (cComputer_shouldRiderWipeout, cComputer_shouldRiderUber, cComputer_shouldRiderTweak, cComputer_shouldRiderGrab)
    // mPathDifficulty's levels (names ours): [U] calculateDifficultyScore accepts a path for 0, 1 and 2 only when its
    // IsEasy, IsMedium and IsHard flag (On Tour's parameter names) is set.
    enum ePathDifficulty { kPD_Easy = 0, kPD_Medium = 1, kPD_Hard = 2 };
    short mPathDifficulty;     // 0x010 [O] short; [U] sh in updateRiderDifficulty, lh in calculateDifficultyScore
    char pad_012[0x2];
    int mShouldTakeShortcuts;  // 0x014 [O] (bool); [U] set by updateRiderDifficulty, read by scorePath
    int mShouldBeRandom;       // 0x018 [O] (bool); [U] set by updateRiderDifficulty
    // mGrabID's "no grab" (name ours): [R] Init stores -1; [U] cComputer_getSpinCmd picks a grab only while it is -1
    // and drops one by storing -1; cComputer_getNaturalAirCmd stores it.
    enum { kNoGrab = -1 };
    int mGrabID;               // 0x01C [O]; [R] Init = kNoGrab; [U] a grab 0..14 (AIrand() % 15) or kNoGrab
    int mIsSpinTrick;          // 0x020 [O] (bool); [R] Init = 0
    int mIsGonnaMessUp;        // 0x024 [O] (bool); [R] Init = 0
    int mIsNaturalAir;         // 0x028 [O] (bool); [R] Init = 0
    int mToPipe;               // 0x02C [O] (bool); [R] Init = 0
    int mToRail;               // 0x030 [O] (bool); [R] Init = 0; isAboutToRail (cComputer_isAboutToRail) tests it
    int mIsUber;               // 0x034 [O] (bool); [U] set by the chooseRandom*Grab functions
    int mIsTweak;              // 0x038 [O] (bool); [U] same
    float mHoldToLandTime;     // 0x03C [O]; [U] swc1 in chooseRandom*Grab
    float mGrabStartTime;      // 0x040 [O]; [U] same
    float mGrabEndTime;        // 0x044 [O]; [U] same
    float mSpinAxis;           // 0x048 [O]; [U] cComputer_getNaturalAirCmd, cComputer_setupPrewindState
    float mFlipAxis;           // 0x04C [O]; [U] same
    int mBoardPressTimer;      // 0x050 [O]; [R] Init = 0
    char pad_054[0xC];         // 0x054 t4Vector alignment
    t4Vector mStartJumpPos;    // 0x060 [O]; [R] Init (sq); [U] checkForJumpEvent (cComputer_checkForJumpEvent) stores
                               //      it
    t4Vector mEndJumpPos;      // 0x070 [O]; [R] Init (sq); [U] same
    // mTargetID's "no target" (name ours): [R] Init stores -1; [U] cComputer_checkForTargets drops a target by
    // storing -1 and treats any negative id as none.
    enum { kNoTarget = -1 };
    int mTargetID;             // 0x080 [P] getCurrentTarget (preview 0xE20); [R] Init = kNoTarget,
                               //       cComputer_getCurrentTarget
    int mWanderTime;           // 0x084 [O]; [R] Init = 0; [U] cComputer_checkForReset
    int mBadHeadingTime;       // 0x088 [O]; [R] Init = 0; [U] cComputer_checkForReset
    int GrabHistoryCounter[15]; // 0x08C [O] (On Tour [7]); [R] Init/resetCounters clear 0x3C bytes; [U]
                                //      cComputer_chooseRandomGrab
    int UberHistoryCounter[15]; // 0x0C8 [O]; [U] cComputer_chooseRandomUberGrab (chooseRandomUberGrab: sets mIsUber)
    int TweakHistoryCounter[15]; // 0x104 [O]; [U] cComputer_chooseRandomTweakGrab
    float mBlockTimer;         // 0x140 [O]; [R] Init = 0; [U] cComputer_checkForBlock (float)
    int mShouldIBlock;         // 0x144 [O] (bool); [R] Init = 0; [U] cComputer_checkForBlock
    short mCruiseLogicID;      // 0x148 [P] setCruiseLogic (preview sh 0xEE8); [R] Init = 1, cComputer_setCruiseLogic
    char pad_14A[0x6];         // 0x14A cComputerState is 16-byte aligned (t4Vector members)
};

CHECK_OFFSET(cComputerState, mDesiredSpeed, 0x000);
CHECK_OFFSET(cComputerState, mAccuracy, 0x004);
CHECK_OFFSET(cComputerState, mRiderDifficulty, 0x008);
CHECK_OFFSET(cComputerState, mTrickDifficulty, 0x00C);
CHECK_OFFSET(cComputerState, mPathDifficulty, 0x010);
CHECK_OFFSET(cComputerState, pad_012, 0x012);
CHECK_OFFSET(cComputerState, mShouldTakeShortcuts, 0x014);
CHECK_OFFSET(cComputerState, mShouldBeRandom, 0x018);
CHECK_OFFSET(cComputerState, mGrabID, 0x01C);
CHECK_OFFSET(cComputerState, mIsSpinTrick, 0x020);
CHECK_OFFSET(cComputerState, mIsGonnaMessUp, 0x024);
CHECK_OFFSET(cComputerState, mIsNaturalAir, 0x028);
CHECK_OFFSET(cComputerState, mToPipe, 0x02C);
CHECK_OFFSET(cComputerState, mToRail, 0x030);
CHECK_OFFSET(cComputerState, mIsUber, 0x034);
CHECK_OFFSET(cComputerState, mIsTweak, 0x038);
CHECK_OFFSET(cComputerState, mHoldToLandTime, 0x03C);
CHECK_OFFSET(cComputerState, mGrabStartTime, 0x040);
CHECK_OFFSET(cComputerState, mGrabEndTime, 0x044);
CHECK_OFFSET(cComputerState, mSpinAxis, 0x048);
CHECK_OFFSET(cComputerState, mFlipAxis, 0x04C);
CHECK_OFFSET(cComputerState, mBoardPressTimer, 0x050);
CHECK_OFFSET(cComputerState, pad_054, 0x054);
CHECK_OFFSET(cComputerState, mStartJumpPos, 0x060);
CHECK_OFFSET(cComputerState, mEndJumpPos, 0x070);
CHECK_OFFSET(cComputerState, mTargetID, 0x080);
CHECK_OFFSET(cComputerState, mWanderTime, 0x084);
CHECK_OFFSET(cComputerState, mBadHeadingTime, 0x088);
CHECK_OFFSET(cComputerState, GrabHistoryCounter, 0x08C);
CHECK_OFFSET(cComputerState, UberHistoryCounter, 0x0C8);
CHECK_OFFSET(cComputerState, TweakHistoryCounter, 0x104);
CHECK_OFFSET(cComputerState, mBlockTimer, 0x140);
CHECK_OFFSET(cComputerState, mShouldIBlock, 0x144);
CHECK_OFFSET(cComputerState, mCruiseLogicID, 0x148);
CHECK_OFFSET(cComputerState, pad_14A, 0x14A);
CHECK_SIZE(cComputerState, 0x150);

class cComputer : public cRiderHandler, public cComputerState {
public:
    // ---- cComputer ----
    cInput* Input;             // 0xF40 [P] setInput (preview 0xEF0); [R] cComputer_setInput; [O]
    // EA's cruise logic: a member-function pointer ([O] "void ::* cruiseLogic"; g++ 2.95 lays it out as
    // tComputerCruiseLogic).
    typedef void (cComputer::*tCruiseLogicFn)(tCruiseCmd*);
    tCruiseLogicFn cruiseLogic;    // 0xF44 [P] setCruiseLogic (preview 0xEF4); [R] Init = mCruiseLogic[1],
                               //       cComputer_setCruiseLogic; [U] cComputer_getCruiseCmd calls through it; [O] "void ::* cruiseLogic"
    // 0xF50: the cRider virtual base ([R] cComputer_cComputer: cRider_cRider(this + 0xF50) when in charge)

    // [R] cComputer_cComputer (ai/computer.cpp; isActor: a podium / lodge actor) and _$_9cComputer.
    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cComputer(int isActor) __asm__("cComputer_cComputer");
#else
    cComputer(int isActor);
#endif /* RETAIL_VTABLES */
    ~cComputer();
    // Overrides of cRiderHandler's virtuals (_vt$9cComputer, cComputer_vtbl slots 1-3) and of cRider's slot 20.
    virtual void getControlCmd(tControlCmd& _cmd) __asm__("cComputer_getControlCmd");
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cComputer_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cComputer_readFromReplayFrame");
    virtual float scorePath(cAIPath* tgt) __asm__("cComputer_scorePath");

    // Methods bound to their retail symbols by asm labels.
    void setIndividualRiderDifficulty(int level, int mode) __asm__("cComputer_setIndividualRiderDifficulty");
    void setAttributeLevels() __asm__("cComputer_setAttributeLevels");
    void initRiderDifficulty() __asm__("cComputer_initRiderDifficulty");
    void updateRiderDifficulty() __asm__("cComputer_updateRiderDifficulty");
    int chooseGrabMain(float airTime) __asm__("cComputer_chooseGrabMain");
    int chooseRandomGrab(float time) __asm__("cComputer_chooseRandomGrab");
    int chooseRandomTweakGrab(float time) __asm__("cComputer_chooseRandomTweakGrab");
    int chooseRandomUberGrab(float time) __asm__("cComputer_chooseRandomUberGrab");
    void resetCounters() __asm__("cComputer_resetCounters");
    int checkForReset() __asm__("cComputer_checkForReset");
    float calculateDifficultyScore(bool IsEasy, bool IsMedium, bool IsHard)
        __asm__("cComputer_calculateDifficultyScore");
    int myOpponentIndex() __asm__("cComputer_myOpponentIndex");
    bool isFarBehind() __asm__("cComputer_isFarBehind");
    bool isFarAhead() __asm__("cComputer_isFarAhead");
    int checkForAttack(int oppID) __asm__("cComputer_checkForAttack");
    int checkForBlock() __asm__("cComputer_checkForBlock");
    bool checkForPunching(int* side) __asm__("cComputer_checkForPunching");
    cRider* getRival() __asm__("cComputer_getRival"); // [O] returns cRider*
    float setupWarp() __asm__("cComputer_setupWarp");
    void setInput(cInput* input) __asm__("cComputer_setInput");
    int getCurrentTarget() __asm__("cComputer_getCurrentTarget");
    int isAboutToRail(float fparg0) __asm__("cComputer_isAboutToRail");
    void setCruiseLogic(int idx) __asm__("cComputer_setCruiseLogic");
    float calcTilt(const t4Vector* direction) __asm__("cComputer_calcTilt");
    void jumpSetupCruise(tCruiseCmd* cmd) __asm__("cComputer_jumpSetupCruise");
    void getCruiseCmd(tCruiseCmd& cruiseCmd) __asm__("cComputer_getCruiseCmd");
    void getPrewindCmd(tPrewindCmd& cmd) __asm__("cComputer_getPrewindCmd");
    void getBoardPressCmd(tBoardPressCmd& cmd) __asm__("cComputer_getBoardPressCmd");
    void getRailslideCmd(tRailslideCmd& cmd) __asm__("cComputer_getRailslideCmd");
    void setupEndSpin(float airTime) __asm__("cComputer_setupEndSpin");
    int getSpinCmd(tSpinCmd& cmd) __asm__("cComputer_getSpinCmd");
    void getNaturalAirCmd(tNaturalAirCmd& cmd) __asm__("cComputer_getNaturalAirCmd");
    void getWipeoutCmd(tWipeoutCmd& controlCmd) __asm__("cComputer_getWipeoutCmd");
    void getGateCmd(tGateCmd& cmd) __asm__("cComputer_getGateCmd");
    bool checkForJumpEvent(float& approachSpeed, int* below, int* toPipe, int* toRail, int* isSpin, int* isFlip)
        __asm__("cComputer_checkForJumpEvent");
    bool checkForSpeedZone(float& out, int* ok) __asm__("cComputer_checkForSpeedZone");
    bool checkForBoardPress(int* out) __asm__("cComputer_checkForBoardPress");
    bool checkForRail() __asm__("cComputer_checkForRail");
    bool checkForTargets(int* isAttack) __asm__("cComputer_checkForTargets");
    void setupPrewindState(int isSpin, int isFlip, int toRail, int toPipe) __asm__("cComputer_setupPrewindState");
    void setupCrouch(tCruiseCmd& cmd) __asm__("cComputer_setupCrouch");
    void setupRecklessCrouch(tCruiseCmd& cmd) __asm__("cComputer_setupRecklessCrouch");
    bool shouldRiderWipeout() __asm__("cComputer_shouldRiderWipeout");
    bool shouldRiderUber() __asm__("cComputer_shouldRiderUber");
    bool shouldRiderTweak() __asm__("cComputer_shouldRiderTweak");
    bool shouldRiderGrab() __asm__("cComputer_shouldRiderGrab");
    int updateRiderPathDifficulty(int RiderID, int Heat) __asm__("cComputer_updateRiderPathDifficulty");
    void followPathCruise(tCruiseCmd* cruiseCmd) __asm__("cComputer_followPathCruise");
    void attackTargetCruise(tCruiseCmd* cmd) __asm__("cComputer_attackTargetCruise");
    void avoidTargetCruise(tCruiseCmd* cmd) __asm__("cComputer_avoidTargetCruise");
    float calcTurn(const t4Vector& target) __asm__("cComputer_calcTurn");
    void Init() __asm__("cComputer_Init");
    t4Vector calculateTargetPos() __asm__("cComputer_calculateTargetPos");

    static cComputer::tCruiseLogicFn mCruiseLogic[4] __asm__("cComputer_mCruiseLogic");
};

CHECK_OFFSET(cComputer, Input, 0xF40);
CHECK_OFFSET(cComputer, cruiseLogic, 0xF44);
CHECK_SIZE(cComputer, 0x1A90);
RETAIL_VTABLE_ALIAS("_vt$9cComputer", "cComputer_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$6cRider", "cComputer_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$13cScriptObject", "cComputer_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif /* AI_COMPUTER_H */
