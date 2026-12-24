#ifndef MAIN_GAMEMODEHANDLER_H
#define MAIN_GAMEMODEHANDLER_H
#pragma interface

// The rules of each kind of event: a handler sets the event (or the next heat) up, is told of checkpoints and finishes,
// and decides who won and what comes next. cGameModeMan (main/gamemode.h) owns them and all they share.
// docs/classes/gamemodehandler.md has the evidence.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "main/gamemode.h"

struct cReplayFramePtr;

// The base. purge and the two cleanRiderRanks are for every event; the rest does nothing until a handler overrides it.
class cGameModeHandler {
public:
    static cGameModeMan* pManager __asm__("cGameModeHandler_pManager");

    virtual ~cGameModeHandler() {}                                        // 1
    virtual void init() __asm__("cGameModeHandler_init__FPv");                                                  // 2
    virtual void purge() __asm__("cGameModeHandler_purge");                                                 // 3
    virtual void cleanRiderRanksPoints() __asm__("cGameModeHandler_cleanRiderRanksPoints"); // 4
    virtual void cleanRiderRanksTime() __asm__("cGameModeHandler_cleanRiderRanksTime"); // 5
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded)
        __asm__("cGameModeHandler_riderCheckpointHit__FPv");          // 6
    virtual void riderGateHit(int iRider, int iGateID)
        __asm__("cGameModeHandler_riderGateHit__FPv");                   // 7
    virtual void raceFinish(int iRider)
        __asm__("cGameModeHandler_raceFinish__FPv");                                  // 8
    virtual unsigned int getHeatScore(int iRider, int iHeat)
        __asm__("cGameModeHandler_getHeatScore__FPv");             // 9
    virtual void writeToReplayFrame(cReplayFramePtr* data)
        __asm__("cGameModeHandler_writeToReplayFrame__FPv");               // 10
    virtual void readFromReplayFrame(cReplayFramePtr* data)
        __asm__("cGameModeHandler_readFromReplayFrame__FPv");              // 11
};

CHECK_SIZE(cGameModeHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$16cGameModeHandler", "cGameModeHandler_vtbl")

// The freestyle events without friends (Slopestyle, Super Pipe, Big Air): two heats and a final, by points.
struct cGMBigAirHandler : public cGameModeHandler {
    unsigned int uiScore[3][10];               // 0x04  by heat and rider

    virtual ~cGMBigAirHandler();
    virtual void init() __asm__("cGMBigAirHandler_init");
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded) __asm__("cGMBigAirHandler_riderCheckpointHit");
    virtual unsigned int getHeatScore(int iRider, int iHeat) __asm__("cGMBigAirHandler_getHeatScore");
    virtual void raceFinish(int iRider) __asm__("cGMBigAirHandler_raceFinish");
    void buildRaceCharacterLineup() __asm__("buildRaceCharacterLineup");
    void fillScoreTable() __asm__("cGMBigAirHandler_fillScoreTable");
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cGMBigAirHandler_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cGMBigAirHandler_readFromReplayFrame");
};

CHECK_OFFSET(cGMBigAirHandler, uiScore, 0x04);
CHECK_SIZE(cGMBigAirHandler, 0x7C);
RETAIL_VTABLE_ALIAS("_vt$16cGMBigAirHandler", "cGMBigAirHandler_vtbl")

// A race without friends: two heats and a final.
struct cGMRaceHandler : public cGameModeHandler {
    int unk_04;                                // 0x04
    int mHeat2Ready;                           // 0x08  the second heat's line-up is known: it is being ridden again
    int mHeat3Ready;                           // 0x0C  the final's ...
    int mLineup[3][6];                         // 0x10  by heat: the riders' characters, the player's first
    unsigned int uiTime[3][10];                // 0x58  by heat and rider, in ticks

    virtual ~cGMRaceHandler();
    virtual void init() __asm__("cGMRaceHandler_init");
    virtual void raceFinish(int iRider) __asm__("cGMRaceHandler_raceFinish");
    virtual void riderGateHit(int, int) __asm__("cGMRaceHandler_riderGateHit__FPv");
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cGMRaceHandler_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cGMRaceHandler_readFromReplayFrame");
    void buildHeatLineups() __asm__("cGMRaceHandler_buildHeatLineups");
    void applyHeatLineup() __asm__("cGMRaceHandler_applyHeatLineup");
};

CHECK_OFFSET(cGMRaceHandler, unk_04, 0x04);
CHECK_OFFSET(cGMRaceHandler, mHeat2Ready, 0x08);
CHECK_OFFSET(cGMRaceHandler, mHeat3Ready, 0x0C);
CHECK_OFFSET(cGMRaceHandler, mLineup, 0x10);
CHECK_OFFSET(cGMRaceHandler, uiTime, 0x58);
CHECK_SIZE(cGMRaceHandler, 0xD0);
RETAIL_VTABLE_ALIAS("_vt$14cGMRaceHandler", "cGMRaceHandler_vtbl")

// A race with friends: one heat.
struct cGMMPRaceHandler : public cGameModeHandler {
    unsigned int uiTime[10];                   // 0x04  in ticks

    virtual ~cGMMPRaceHandler();
    virtual void init() __asm__("cGMMPRaceHandler_init");
    virtual void raceFinish(int iRider) __asm__("cGMMPRaceHandler_raceFinish");
    void buildLineup() __asm__("func_0023B0A8"); // name ours
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cGMMPRaceHandler_writeToReplayFrame");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cGMMPRaceHandler_readFromReplayFrame");
};

CHECK_OFFSET(cGMMPRaceHandler, uiTime, 0x04);
CHECK_SIZE(cGMMPRaceHandler, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cGMMPRaceHandler", "cGMMPRaceHandler_vtbl")

// A freestyle event with friends: one heat; in Slopestyle the two share a clock and race for the checkpoints' time.
struct cGMMPSlopeHandler : public cGameModeHandler {
    short LastCheckpointHit[2];                // 0x04  how many each of the two has passed

    virtual ~cGMMPSlopeHandler();
    virtual void init() __asm__("cGMMPSlopeHandler_init");
    virtual void raceFinish(int iRider) __asm__("cGMMPSlopeHandler_raceFinish");
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded) __asm__("cGMMPSlopeHandler_riderCheckpointHit");
    virtual void writeToReplayFrame(cReplayFramePtr*) __asm__("cGMMPSlopeHandler_writeToReplayFrame__FPv");
    virtual void readFromReplayFrame(cReplayFramePtr*) __asm__("cGMMPSlopeHandler_readFromReplayFrame__FPv");
};

CHECK_OFFSET(cGMMPSlopeHandler, LastCheckpointHit, 0x04);
CHECK_SIZE(cGMMPSlopeHandler, 0x8);
RETAIL_VTABLE_ALIAS("_vt$17cGMMPSlopeHandler", "cGMMPSlopeHandler_vtbl")

// A peak's time challenge: the three medal goals are three difficulties.
struct cGMTimeHandler : public cGameModeHandler {
    unsigned int uiTimeToBeat;                 // 0x04  in ticks
    unsigned short uiTrackProgress;            // 0x08  the stations passed
    short mCurrentDifficulty;                  // 0x0A  0 to 2

    virtual ~cGMTimeHandler();
    virtual void init() __asm__("cGMTimeHandler_init");
    virtual void raceFinish(int iRider) __asm__("cGMTimeHandler_raceFinish");
    virtual bool riderCheckpointHit(int, int) __asm__("cGMTimeHandler_riderCheckpointHit");
};

CHECK_OFFSET(cGMTimeHandler, uiTimeToBeat, 0x04);
CHECK_OFFSET(cGMTimeHandler, uiTrackProgress, 0x08);
CHECK_OFFSET(cGMTimeHandler, mCurrentDifficulty, 0x0A);
CHECK_SIZE(cGMTimeHandler, 0xC);
RETAIL_VTABLE_ALIAS("_vt$14cGMTimeHandler", "cGMTimeHandler_vtbl")

// A peak's points challenge.
struct cGMPointHandler : public cGameModeHandler {
    int uiScoreToBeat;                         // 0x04
    unsigned short uiTrackProgress;            // 0x08  the stations passed
    short mCurrentDifficulty;                  // 0x0A  0 to 2

    virtual ~cGMPointHandler();
    virtual void init() __asm__("cGMPointHandler_init");
    virtual void raceFinish(int iRider) __asm__("cGMPointHandler_raceFinish");
    virtual bool riderCheckpointHit(int, int) __asm__("cGMPointHandler_riderCheckpointHit");
};

CHECK_OFFSET(cGMPointHandler, uiScoreToBeat, 0x04);
CHECK_OFFSET(cGMPointHandler, uiTrackProgress, 0x08);
CHECK_OFFSET(cGMPointHandler, mCurrentDifficulty, 0x0A);
CHECK_SIZE(cGMPointHandler, 0xC);
RETAIL_VTABLE_ALIAS("_vt$15cGMPointHandler", "cGMPointHandler_vtbl")

// No event at all: riding the mountain.
struct cGMFreerideHandler : public cGameModeHandler {
    virtual ~cGMFreerideHandler();

    virtual void init() __asm__("cGMFreerideHandler_init");
};

CHECK_SIZE(cGMFreerideHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$18cGMFreerideHandler", "cGMFreerideHandler_vtbl")

// A race against the rival, or between two friends.
struct cGMRivalTimeHandler : public cGameModeHandler {
    virtual ~cGMRivalTimeHandler();

    virtual void raceFinish(int iRider) __asm__("cGMRivalTimeHandler_raceFinish");
    virtual void init() __asm__("cGMRivalTimeHandler_init");
};

CHECK_SIZE(cGMRivalTimeHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$19cGMRivalTimeHandler", "cGMRivalTimeHandler_vtbl")

// A freestyle duel against the rival, or between two friends.
struct cGMRivalPointHandler : public cGameModeHandler {
    virtual ~cGMRivalPointHandler();

    virtual void raceFinish(int iRider) __asm__("cGMRivalPointHandler_raceFinish");
    virtual void init() __asm__("cGMRivalPointHandler_init");
};

CHECK_SIZE(cGMRivalPointHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$20cGMRivalPointHandler", "cGMRivalPointHandler_vtbl")

// A menu's test event: one heat with any number of others.
struct cGMDebugHandler : public cGameModeHandler {
    virtual void init() __asm__("cGMDebugHandler_init");
};

CHECK_SIZE(cGMDebugHandler, 0x4);


#endif /* MAIN_GAMEMODEHANDLER_H */
