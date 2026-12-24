#ifndef AI_COMPUTER_H
#define AI_COMPUTER_H
#pragma interface

// cComputer: a rider the game steers: the opponents of a race (cAI::Computers) and the actors on the podium and in the
// lodge (cAI::Actors). Each tick it fills the same command a player's pad would (getControlCmd). On the ground one of
// four cruise logics steers; path events tell it where to jump, brake and press; grabs, wipeouts and the route it takes
// are rolled against its difficulty. Where the names and offsets come from: docs/classes/computer.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "ai/controlcmd.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"

struct cInput;
struct cReplayFramePtr;
struct cAIPath;
struct t4Vector;

// A km/h in cm/s, as the computer riders' code has it: a bit above units.h's kph2cps.
const float kKphInCps = 27.77778f;

// What a computer rider remembers from tick to tick; a replay frame holds it whole. The bools are words.
struct cComputerState {
    enum ePathDifficulty { kPD_Easy = 0, kPD_Medium = 1, kPD_Hard = 2 };
    enum { kNoGrab = -1, kNumGrabs = 15 };
    enum { kNoTarget = -1 };

    float mDesiredSpeed;       // 0x000 cm/s, from a jump or speed zone ahead; at the gate, how far it rocks
    float mAccuracy;           // 0x004
    float mRiderDifficulty;    // 0x008 0 to 100, 100 the best: how well it races
    float mTrickDifficulty;    // 0x00C 0 to 1: how often it tricks, and how seldom it messes up
    short mPathDifficulty;     // 0x010 ePathDifficulty: the paths it may take
    char pad_012[0x2];
    int mShouldTakeShortcuts;  // 0x014 bool
    int mShouldBeRandom;       // 0x018 bool: a random term in the choice of a path
    int mGrabID;               // 0x01C the grab it holds, 0 to 14, or kNoGrab
    int mIsSpinTrick;          // 0x020 bool: it spins or flips in this jump
    int mIsGonnaMessUp;        // 0x024 bool: it will not stop its spin in time
    int mIsNaturalAir;         // 0x028 bool: in the air without a jump
    int mToPipe;               // 0x02C bool: the jump leads into a pipe
    int mToRail;               // 0x030 bool: the jump leads onto a rail
    int mIsUber;               // 0x034 bool: the grab is an uber
    int mIsTweak;              // 0x038 bool: the grab is tweaked
    float mHoldToLandTime;     // 0x03C the end of the grab's animation, in seconds: it lets go before that
    float mGrabStartTime;      // 0x040 the air time left when it chose the grab
    float mGrabEndTime;        // 0x044 the latest air time left at which the grab still fits
    float mSpinAxis;           // 0x048 -1 to 1
    float mFlipAxis;           // 0x04C -1 to 1
    int mBoardPressTimer;      // 0x050 ticks left of leaning the other way first; -1 once it is over
    char pad_054[0xC];         // t4Vector alignment
    t4Vector mStartJumpPos;    // 0x060
    t4Vector mEndJumpPos;      // 0x070
    int mTargetID;             // 0x080 the rider it attacks or avoids, or kNoTarget
    int mWanderTime;           // 0x084 ticks off its path or lying on the ground
    int mBadHeadingTime;       // 0x088 ticks facing away from the path
    int GrabHistoryCounter[kNumGrabs];  // 0x08C how often it did each grab ...
    int UberHistoryCounter[kNumGrabs];  // 0x0C8 ... each uber ...
    int TweakHistoryCounter[kNumGrabs]; // 0x104 ... each tweak
    float mBlockTimer;         // 0x140 seconds mShouldIBlock still holds
    int mShouldIBlock;         // 0x144 bool
    short mCruiseLogicID;      // 0x148 cComputer::eCruiseLogic
    char pad_14A[0x6];         // t4Vector alignment

    // Retail reads these through the base's address in places, as inline functions of the base do (names ours).
    int getTargetID() const { return mTargetID; }
    float getSpinAxis() const { return mSpinAxis; }
    float getFlipAxis() const { return mFlipAxis; }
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
    // How it steers on the ground: the order of mCruiseLogic. Each logic hands over to another when it is time.
    enum eCruiseLogic {
        kCruise_JumpSetup = 0, kCruise_FollowPath = 1, kCruise_AvoidTarget = 2, kCruise_AttackTarget = 3
    };
    enum { kNoGrab = cComputerState::kNoGrab }; // two of the control states have a kNoGrab too
    typedef void (cComputer::*tCruiseLogicFn)(tCruiseCmd& cmd);

    // 0x000 cRiderHandler, 0xDF0 cComputerState
    cInput* Input;                 // 0xF40
    tCruiseLogicFn cruiseLogic;    // 0xF44 mCruiseLogic[mCruiseLogicID]
    // 0xF50 cRider, the virtual base

    static tCruiseLogicFn mCruiseLogic[4] __asm__("cComputer_mCruiseLogic");

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cComputer(bool isActor) __asm__("cComputer_cComputer");
#else
    cComputer(bool isActor);
#endif /* RETAIL_VTABLES */
    ~cComputer();
    void Init() __asm__("cComputer_Init");

    virtual void getControlCmd(tControlCmd& cmd) __asm__("cComputer_getControlCmd");
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cComputer_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cComputer_readFromReplayFrame");
    virtual float scorePath(cAIPath* path) __asm__("cComputer_scorePath");

    // The command of each control state.
    void getCruiseCmd(tCruiseCmd& cmd) __asm__("cComputer_getCruiseCmd");
    void getPrewindCmd(tPrewindCmd& cmd) __asm__("cComputer_getPrewindCmd");
    void getBoardPressCmd(tBoardPressCmd& cmd) __asm__("cComputer_getBoardPressCmd");
    void getRailslideCmd(tRailslideCmd& cmd) __asm__("cComputer_getRailslideCmd");
    void getNaturalAirCmd(tNaturalAirCmd& cmd) __asm__("cComputer_getNaturalAirCmd");
    void getSpinCmd(tSpinCmd& cmd) __asm__("cComputer_getSpinCmd");
    void getGateCmd(tGateCmd& cmd) __asm__("cComputer_getGateCmd");
    void getWipeoutCmd(tWipeoutCmd& cmd) __asm__("cComputer_getWipeoutCmd");

    // The cruise logics and what they steer with (ai/cmpturn.cpp).
    void jumpSetupCruise(tCruiseCmd& cmd) __asm__("cComputer_jumpSetupCruise");
    void followPathCruise(tCruiseCmd& cmd) __asm__("cComputer_followPathCruise");
    void avoidTargetCruise(tCruiseCmd& cmd) __asm__("cComputer_avoidTargetCruise");
    void attackTargetCruise(tCruiseCmd& cmd) __asm__("cComputer_attackTargetCruise");
    t4Vector calculateTargetPos() __asm__("cComputer_calculateTargetPos");
    float calcTurn(const t4Vector& desiredPos) __asm__("cComputer_calcTurn");
    float calcTilt(const t4Vector& norm) __asm__("cComputer_calcTilt");
    void setupCrouch(tCruiseCmd& cmd) __asm__("cComputer_setupCrouch");
    void setupRecklessCrouch(tCruiseCmd& cmd) __asm__("cComputer_setupRecklessCrouch");

    // What lies ahead on its path, and who is beside it.
    bool checkForJumpEvent(float& approachSpeed, bool& isPrewind, bool& toPipe, bool& toRail, bool& isSpin,
                           bool& isFlip)
        __asm__("cComputer_checkForJumpEvent");
    bool checkForSpeedZone(float& zoneSpeed, bool& isInZone) __asm__("cComputer_checkForSpeedZone");
    bool checkForBoardPress(bool& isReversed) __asm__("cComputer_checkForBoardPress");
    bool checkForRail() __asm__("cComputer_checkForRail");
    bool checkForTargets(bool& isAttack) __asm__("cComputer_checkForTargets");
    bool checkForAttack(int oppID) __asm__("cComputer_checkForAttack");
    int checkForBlock() __asm__("cComputer_checkForBlock");
    bool checkForPunching(bool& isPunchRight) __asm__("cComputer_checkForPunching");
    bool checkForReset() __asm__("cComputer_checkForReset");

    // Tricks.
    void setupPrewindState(bool isSpin, bool isFlip, bool toRail, bool toPipe) __asm__("cComputer_setupPrewindState");
    void setupEndSpin(float airTime) __asm__("cComputer_setupEndSpin");
    int chooseGrabMain(float airTime) __asm__("cComputer_chooseGrabMain");
    int chooseRandomGrab(float time) __asm__("cComputer_chooseRandomGrab");
    int chooseRandomTweakGrab(float time) __asm__("cComputer_chooseRandomTweakGrab");
    int chooseRandomUberGrab(float time) __asm__("cComputer_chooseRandomUberGrab");
    void resetCounters() __asm__("cComputer_resetCounters");
    bool shouldRiderWipeout() __asm__("cComputer_shouldRiderWipeout");
    bool shouldRiderUber() __asm__("cComputer_shouldRiderUber");
    bool shouldRiderTweak() __asm__("cComputer_shouldRiderTweak");
    bool shouldRiderGrab() __asm__("cComputer_shouldRiderGrab");

    // Difficulty.
    void setAttributeLevels() __asm__("cComputer_setAttributeLevels");
    void initRiderDifficulty() __asm__("cComputer_initRiderDifficulty");
    void updateRiderDifficulty() __asm__("cComputer_updateRiderDifficulty");
    int updateRiderPathDifficulty(int RiderID, int Heat) __asm__("cComputer_updateRiderPathDifficulty");
    void setIndividualRiderDifficulty(int CurrentRiderID, int DifficultyLevel)
        __asm__("cComputer_setIndividualRiderDifficulty");
    float calculateDifficultyScore(bool IsEasy, bool IsMedium, bool IsHard)
        __asm__("cComputer_calculateDifficultyScore");

    // The human it races, and the rubber band between the two.
    int myOpponentIndex() __asm__("cComputer_myOpponentIndex");
    cRider* getRival() __asm__("cComputer_getRival");
    bool isFarBehind() __asm__("cComputer_isFarBehind");
    bool isFarAhead() __asm__("cComputer_isFarAhead");
    float setupWarp() __asm__("cComputer_setupWarp");

    // EA wrote these in the class. An asm label can't stand on a definition, so they follow the class.
    void setInput(cInput* input) __asm__("cComputer_setInput");
    int getCurrentTarget() __asm__("cComputer_getCurrentTarget");
    int isAboutToRail(float airTime) __asm__("cComputer_isAboutToRail");
    void setCruiseLogic(int logic) __asm__("cComputer_setCruiseLogic");
};

inline void cComputer::setInput(cInput* input) { Input = input; }
inline int cComputer::getCurrentTarget() { return mTargetID; }
inline int cComputer::isAboutToRail(float airTime) { return mToRail && airTime < 1.0f; }
inline void cComputer::setCruiseLogic(int logic)
{
    cruiseLogic = mCruiseLogic[logic];
    mCruiseLogicID = logic;
}

CHECK_OFFSET(cComputer, Input, 0xF40);
CHECK_OFFSET(cComputer, cruiseLogic, 0xF44);
CHECK_SIZE(cComputer, 0x1A90);
RETAIL_VTABLE_ALIAS("_vt$9cComputer", "cComputer_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$6cRider", "cComputer_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$13cScriptObject", "cComputer_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$9cComputer$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif /* AI_COMPUTER_H */
