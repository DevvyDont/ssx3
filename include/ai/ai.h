#ifndef AI_AI_H
#define AI_AI_H
#pragma interface

// cAI: everyone who rides. It owns the riders of the running event (players, computer riders, podium and lodge actors,
// the mission rider), updates and draws them, ranks them, and steps the event from its start gate to its end (the
// state handlers). One per cGame: SSXApp->Game->AI. Where the names and offsets come from: docs/classes/ai.md.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h" /* __builtin_delete: the deleting destructor */
#include "be/bedbprofile.h"

struct cRider;
struct cPlayer;
struct cComputer;
struct cMissionRider;
struct cFocusMan;
struct cDangerMan;

struct cAI;
struct cReplayFramePtr;

// One state of the event. cAI::AIStateUpdate calls the old one's OnLoseState and the new one's OnGainState on a change,
// and OnUpdate every tick.
struct cAIStateHandler {
    cAIStateHandler() {}
    virtual void OnGainState(cAI& ai) = 0;
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai) = 0;
};

inline void cAIStateHandler::OnLoseState(cAI&) {}

CHECK_SIZE(cAIStateHandler, 0x4);

struct cGameInitHandler : cAIStateHandler {
    cGameInitHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$16cGameInitHandler", "cGameInitHandler_vtbl")

struct cFreerideHandler : cAIStateHandler {
    cFreerideHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$16cFreerideHandler", "cFreerideHandler_vtbl")

struct cPreRaceHandler : cAIStateHandler {
    int mState;     // 0x4 cleared, never read

    cPreRaceHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$15cPreRaceHandler", "cPreRaceHandler_vtbl")

CHECK_OFFSET(cPreRaceHandler, mState, 0x4);
CHECK_SIZE(cPreRaceHandler, 0x8);

struct cCountdownHandler : cAIStateHandler {
    cCountdownHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$17cCountdownHandler", "cCountdownHandler_vtbl")

struct cRaceHandler : cAIStateHandler {
    cRaceHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$12cRaceHandler", "cRaceHandler_vtbl")

struct cEndRaceHandler : cAIStateHandler {
    cEndRaceHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$15cEndRaceHandler", "cEndRaceHandler_vtbl")

struct cShutdownHandler : cAIStateHandler {
    cShutdownHandler() {}
    virtual void OnGainState(cAI& ai);
    virtual void OnLoseState(cAI& ai);
    virtual void OnUpdate(cAI& ai);
};
RETAIL_VTABLE_ALIAS("_vt$16cShutdownHandler", "cShutdownHandler_vtbl")

struct cBxReplayFrame;

struct cAIPath;

enum tAIState {
    AIS_Null = 0, AIS_GameInit = 1, AIS_Freeride = 2, AIS_PreRace = 3, AIS_Countdown = 4, AIS_Race = 5, AIS_EndRace = 6,
    AIS_Shutdown = 7, AIS_NumStates = 8
};
// What the places go by.
enum tRaceRankType { AI_RR_None = 0, AI_RR_DistToFinish = 1, AI_RR_TotalPoints = 2 };

// The part of cAI that a replay frame holds. The bools are words.
struct cAIState {
    tAIState CurrentAIState;        // 0x00
    tAIState PreviousAIState;       // 0x04
    int AITick;                     // 0x08 ticks since the start gate
    int EventTimerTick;             // 0x0C ticks on the event's clock
    int IsAIReadyToRace;            // 0x10 bool
    int ComputerRidersActive;       // 0x14 bool: they are updated and drawn
    int EndOfRaceTimer;             // 0x18 online: ticks the riders still under way have left, or -1
    int CountdownTicksLeft;         // 0x1C
    int PodiumActorList[2];         // 0x20 eBECharacters
};

CHECK_SIZE(cAIState, 0x28);

struct cAI : public cAIState {
    // In an online race the host is player 0 and the guest player 1.
    enum { kHostPlayer = 0, kGuestPlayer = 1 };
    // The host's online races seat a human on every one of the six riders (docs/online/DESIGN.md section 6); the PS2
    // has two pads. The fields after Players lie further on there, which nobody may count on.
#ifdef HOST
    enum { kMaxPlayers = 6 };
#else
    enum { kMaxPlayers = 2 };
#endif /* HOST */
    enum { kOnePlayer = 1, kTwoPlayers = 2 }; // NumberOfPlayersAllocated, alone and in split screen

    cRider* Riders[6];              // 0x28 all of them, by AI index: players, mission rider, computers, actors
    cPlayer* Players[kMaxPlayers];  // 0x40
    cComputer* Computers[5];        // 0x48
    cComputer* Actors[5];           // 0x5C
    cMissionRider* MissionRiders[1]; // 0x70
    tRaceRankType RaceRankType;     // 0x74
    int NumberOfRidersAllocated;    // 0x78
    int NumberOfPlayersAllocated;   // 0x7C
    int NumberOfComputersAllocated; // 0x80
    int NumberOfActorsAllocated;    // 0x84
    int NumberOfMissionRidersLoaded; // 0x88
    int ComputerActorsActive;       // 0x8C bool
    int MissionRidersActive;        // 0x90 bool
    int NumberOfActorsRequired;     // 0x94 how many initComputerActors makes
    cAIStateHandler* CurrentAIStateHandler;  // 0x98
    cAIStateHandler* PreviousAIStateHandler; // 0x9C
    const char* AIStateName;        // 0xA0
    cFocusMan* FocusMan;            // 0xA4
    cDangerMan* DangerMan;          // 0xA8
    cGameInitHandler mGameInitHandler;   // 0xAC
    cFreerideHandler mFreerideHandler;   // 0xB0
    cPreRaceHandler mPreRaceHandler;     // 0xB4
    cCountdownHandler mCountdownHandler; // 0xBC
    cRaceHandler mRaceHandler;           // 0xC0
    cEndRaceHandler mEndRaceHandler;     // 0xC4
    cShutdownHandler mShutdownHandler;   // 0xC8
    // 0xCC the vptr

    cAI();
    virtual ~cAI();
    virtual void init();
    virtual void update();
    virtual void render();
    virtual void restart(tAIState state);
    virtual void InitPlayers();
    virtual void writeToReplayFrame(cReplayFramePtr* frame);
    virtual void readFromReplayFrame(cReplayFramePtr* frame);

    // An event's start and end.
    void commonInit(bool shouldInitHuman);
    void resolveRace();
    void initFreeride();
    void setRaceRankType(tRaceRankType type);
    void cleanupActors();
    void cleanupAfterRace();
    void cleanupAfterFreeride();
    void shutdown();
    void resetRidersStatTotals();
    bool hasRaceStarted();
    bool isRaceFinished();

    // Making the riders and loading them; a rider that goes is hidden first and deleted some frames later.
    void initAIRiders();
    void initAIActors(int numberOfActors);
    void initMissionRiders();
    void reinitMissionRiders();
    void initComputerRiders();
    void initComputerActors();
    void loadRiders();
    int isAILoadedAndReady();
    int isRiderCharacterRanked(int RiderID);
    void prepareToPurgeComputerRiders();
    int isReadyToPurgeComputerRiders();
    void purgeComputerRiders();
    void prepareToPurgeComputerActors();
    int isReadyToPurgeComputerActors();
    void purgeComputerActors();
    void prepareToPurgeMissionRiders();
    int isReadyToPurgeMissionRiders();
    void purgeMissionRiders();
    void prepareToPurgeExpiredRiders();
    int isReadyToPurgeExpiredRiders();
    void applyPlayerRulesCustom(cPlayer* pPlayer, int playerIndex);
    void applyComputerRulesCustom(cComputer* pComputer);

    // The state machine (ai/aistate.cpp).
    void setAIState(tAIState state);
    void forceAIState(tAIState state) __asm__("cAI_forceAIState");
    void AIStateUpdate();

    // What the riders know of each other (ai/aigroup.cpp).
    void InitGroupAI();
    void RefreshGroupAI();
    void UpdateGroupAI();
    void UpdateAggression();
    void UpdateRankingPlacement();
    int ridersOnPath(cAIPath* path);
    int aiRidersOnPath(cAIPath* path);

    // Animations, paths and the rest.
    void updateAnimation();
    void updateOverlapList();
    void reinitRiderPaths();
    void teleportRiderToEnd(int rider);
    void teleportRiderToEndInPosition(int position);
    void setPodiumActorList(eBECharacters* list);
    void getPodiumActorList(int* list) __asm__("cAI_getPodiumActorList");
    void loadAnims();
    void purgeAnims();
    void swaploadPathFile(const char* filename);
    bool swaploadInjectedPathFile(unsigned int uiSectionID, unsigned int uiUID, char* data)
        __asm__("cAI_swaploadInjectedPathFile");
    void removeInjectedFile(unsigned int uiSectionID);
    static int isPathFileLoaded();

    // Online.
    void onlineAICheck();
    void finishRemotePlayer();
    unsigned int syncCheckSum();

    // EA wrote these in the class. An asm label can't stand on a definition, so they follow the class.
    cDangerMan* getDangerMan() const;
    int getNumRiders();
    int getNumPlayers();
    int getNumComputers();
    int getNumActors();
    int getNumMissionRiders();
    cRider* getRider(int index);
    cPlayer* getPlayer(int index);
    cComputer* getComputer(int index);
    cComputer* getActor(int index);
    cMissionRider* getMissionRider(int index);
    void setComputerRidersActive(bool active);
    void setComputerActorsActive(bool active);
    int getComputerActorsActive();
    int getAITick();
    void setAITick(int tick);
    int getEventTimerTick();
    void incrementEventTimerTick();
    void setEventTimerTick(int tick);
    int getRaceTimeElapsed();
    int getAIState();
    int getCountdownTicksLeft();
    void setCountdownTicksLeft(int ticksLeft);
    void setPodiumActor(int index, eBECharacters value);
    int getPodiumActor(int index);
    int getEndOfRaceTimer() const;
    cFocusMan* getFocusMan();
};

inline cDangerMan* cAI::getDangerMan() const { return DangerMan; }
inline int cAI::getNumRiders() { return NumberOfRidersAllocated; }
inline int cAI::getNumPlayers() { return NumberOfPlayersAllocated; }
inline int cAI::getNumComputers() { return NumberOfComputersAllocated; }
inline int cAI::getNumActors() { return NumberOfActorsAllocated; }
inline int cAI::getNumMissionRiders() { return NumberOfMissionRidersLoaded; }
inline cRider* cAI::getRider(int index) { return Riders[index]; }
inline cPlayer* cAI::getPlayer(int index) { return Players[index]; }
inline cComputer* cAI::getComputer(int index) { return Computers[index]; }
inline cComputer* cAI::getActor(int index) { return Actors[index]; }
inline cMissionRider* cAI::getMissionRider(int index) { return MissionRiders[index]; }
inline void cAI::setComputerRidersActive(bool active) { ComputerRidersActive = active; }
inline void cAI::setComputerActorsActive(bool active) { ComputerActorsActive = active; }
inline int cAI::getComputerActorsActive() { return ComputerActorsActive; }
inline int cAI::getAITick() { return AITick; }
inline void cAI::setAITick(int tick) { AITick = tick; }
inline int cAI::getEventTimerTick() { return EventTimerTick; }
inline void cAI::incrementEventTimerTick() { EventTimerTick++; }
inline void cAI::setEventTimerTick(int tick) { EventTimerTick = tick; }
inline int cAI::getRaceTimeElapsed() { return (int)(EventTimerTick * (1.0f / 60.0f)); }
inline int cAI::getAIState() { return CurrentAIState; }
inline int cAI::getCountdownTicksLeft() { return CountdownTicksLeft; }
inline void cAI::setCountdownTicksLeft(int ticksLeft) { CountdownTicksLeft = ticksLeft; }
inline void cAI::setPodiumActor(int index, eBECharacters value) { PodiumActorList[index] = value; }
inline int cAI::getPodiumActor(int index) { return PodiumActorList[index]; }
inline int cAI::getEndOfRaceTimer() const { return EndOfRaceTimer; }
inline cFocusMan* cAI::getFocusMan() { return FocusMan; }

RETAIL_VTABLE_ALIAS("_vt$3cAI", "cAI_vtbl")

CHECK_OFFSET(cAI, CurrentAIState, 0x00);
CHECK_OFFSET(cAI, PreviousAIState, 0x04);
CHECK_OFFSET(cAI, AITick, 0x08);
CHECK_OFFSET(cAI, EventTimerTick, 0x0C);
CHECK_OFFSET(cAI, IsAIReadyToRace, 0x10);
CHECK_OFFSET(cAI, ComputerRidersActive, 0x14);
CHECK_OFFSET(cAI, EndOfRaceTimer, 0x18);
CHECK_OFFSET(cAI, CountdownTicksLeft, 0x1C);
CHECK_OFFSET(cAI, PodiumActorList, 0x20);
CHECK_OFFSET(cAI, Riders, 0x28);
CHECK_OFFSET(cAI, Players, 0x40);
CHECK_OFFSET(cAI, Computers, 0x48);
CHECK_OFFSET(cAI, Actors, 0x5C);
CHECK_OFFSET(cAI, MissionRiders, 0x70);
CHECK_OFFSET(cAI, RaceRankType, 0x74);
CHECK_OFFSET(cAI, NumberOfRidersAllocated, 0x78);
CHECK_OFFSET(cAI, NumberOfPlayersAllocated, 0x7C);
CHECK_OFFSET(cAI, NumberOfComputersAllocated, 0x80);
CHECK_OFFSET(cAI, NumberOfActorsAllocated, 0x84);
CHECK_OFFSET(cAI, NumberOfMissionRidersLoaded, 0x88);
CHECK_OFFSET(cAI, ComputerActorsActive, 0x8C);
CHECK_OFFSET(cAI, MissionRidersActive, 0x90);
CHECK_OFFSET(cAI, NumberOfActorsRequired, 0x94);
CHECK_OFFSET(cAI, CurrentAIStateHandler, 0x98);
CHECK_OFFSET(cAI, PreviousAIStateHandler, 0x9C);
CHECK_OFFSET(cAI, AIStateName, 0xA0);
CHECK_OFFSET(cAI, FocusMan, 0xA4);
CHECK_OFFSET(cAI, DangerMan, 0xA8);
CHECK_OFFSET(cAI, mGameInitHandler, 0xAC);
CHECK_OFFSET(cAI, mFreerideHandler, 0xB0);
CHECK_OFFSET(cAI, mPreRaceHandler, 0xB4);
CHECK_OFFSET(cAI, mCountdownHandler, 0xBC);
CHECK_OFFSET(cAI, mRaceHandler, 0xC0);
CHECK_OFFSET(cAI, mEndRaceHandler, 0xC4);
CHECK_OFFSET(cAI, mShutdownHandler, 0xC8);
CHECK_SIZE(cAI, 0xD0);

extern char gPaths[]; // a cPathSys: the paths of the loaded world
extern char* kAnimBankName[1];

extern "C" int AITick();

#endif /* AI_AI_H */
