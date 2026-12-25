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
    virtual void init();                                                  // 2
    virtual void purge();                                                 // 3
    virtual void cleanRiderRanksPoints(); // 4
    virtual void cleanRiderRanksTime(); // 5
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded);          // 6
    virtual void riderGateHit(int iRider, int iGateID);                   // 7
    virtual void raceFinish(int iRider);                                  // 8
    virtual unsigned int getHeatScore(int iRider, int iHeat);             // 9
    virtual void writeToReplayFrame(cReplayFramePtr* data);               // 10
    virtual void readFromReplayFrame(cReplayFramePtr* data);              // 11
};

CHECK_SIZE(cGameModeHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$16cGameModeHandler", "cGameModeHandler_vtbl")

// The freestyle events without friends (Slopestyle, Super Pipe, Big Air): two heats and a final, by points.
struct cGMBigAirHandler : public cGameModeHandler {
    unsigned int uiScore[3][10];               // 0x04  by heat and rider

    virtual ~cGMBigAirHandler();
    virtual void init();
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded);
    virtual unsigned int getHeatScore(int iRider, int iHeat);
    virtual void raceFinish(int iRider);
    void buildRaceCharacterLineup() __asm__("buildRaceCharacterLineup");
    void fillScoreTable();
    virtual void writeToReplayFrame(cReplayFramePtr* data);
    virtual void readFromReplayFrame(cReplayFramePtr* data);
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
    virtual void init();
    virtual void raceFinish(int iRider);
    virtual void riderGateHit(int, int);
    virtual void writeToReplayFrame(cReplayFramePtr* data);
    virtual void readFromReplayFrame(cReplayFramePtr* data);
    void buildHeatLineups();
    void applyHeatLineup();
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
    virtual void init();
    virtual void raceFinish(int iRider);
    void buildLineup() __asm__("func_0023B0A8"); // name ours
    virtual void writeToReplayFrame(cReplayFramePtr* data);
    virtual void readFromReplayFrame(cReplayFramePtr* data);
};

CHECK_OFFSET(cGMMPRaceHandler, uiTime, 0x04);
CHECK_SIZE(cGMMPRaceHandler, 0x2C);
RETAIL_VTABLE_ALIAS("_vt$16cGMMPRaceHandler", "cGMMPRaceHandler_vtbl")

// A freestyle event with friends: one heat; in Slopestyle the two share a clock and race for the checkpoints' time.
struct cGMMPSlopeHandler : public cGameModeHandler {
    short LastCheckpointHit[2];                // 0x04  how many each of the two has passed

    virtual ~cGMMPSlopeHandler();
    virtual void init();
    virtual void raceFinish(int iRider);
    virtual bool riderCheckpointHit(int iRider, int iSecsAdded);
    virtual void writeToReplayFrame(cReplayFramePtr*);
    virtual void readFromReplayFrame(cReplayFramePtr*);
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
    virtual void init();
    virtual void raceFinish(int iRider);
    virtual bool riderCheckpointHit(int, int);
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
    virtual void init();
    virtual void raceFinish(int iRider);
    virtual bool riderCheckpointHit(int, int);
};

CHECK_OFFSET(cGMPointHandler, uiScoreToBeat, 0x04);
CHECK_OFFSET(cGMPointHandler, uiTrackProgress, 0x08);
CHECK_OFFSET(cGMPointHandler, mCurrentDifficulty, 0x0A);
CHECK_SIZE(cGMPointHandler, 0xC);
RETAIL_VTABLE_ALIAS("_vt$15cGMPointHandler", "cGMPointHandler_vtbl")

// No event at all: riding the mountain.
struct cGMFreerideHandler : public cGameModeHandler {
    virtual ~cGMFreerideHandler();

    virtual void init();
};

CHECK_SIZE(cGMFreerideHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$18cGMFreerideHandler", "cGMFreerideHandler_vtbl")

// A race against the rival, or between two friends.
struct cGMRivalTimeHandler : public cGameModeHandler {
    virtual ~cGMRivalTimeHandler();

    virtual void raceFinish(int iRider);
    virtual void init();
};

CHECK_SIZE(cGMRivalTimeHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$19cGMRivalTimeHandler", "cGMRivalTimeHandler_vtbl")

// A freestyle duel against the rival, or between two friends.
struct cGMRivalPointHandler : public cGameModeHandler {
    virtual ~cGMRivalPointHandler();

    virtual void raceFinish(int iRider);
    virtual void init();
};

CHECK_SIZE(cGMRivalPointHandler, 0x4);
RETAIL_VTABLE_ALIAS("_vt$20cGMRivalPointHandler", "cGMRivalPointHandler_vtbl")

// A menu's test event: one heat with any number of others.
struct cGMDebugHandler : public cGameModeHandler {
    virtual void init();
};

CHECK_SIZE(cGMDebugHandler, 0x4);


#endif /* MAIN_GAMEMODEHANDLER_H */
