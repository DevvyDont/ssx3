#ifndef AI_AI_H
#define AI_AI_H
#pragma interface

// cAI: the AI / rider manager of a running event (one instance per cGame: cGame_load does
// `cAI_cAI(operator new(0xD0, "AI"))` and stores it in cGame::AI; reached as SSXApp->Game->AI). It owns every
// rider of the race (players, computer riders, podium/lodge actors, the mission rider), runs the AI state machine
// (game init, freeride, pre-race, countdown, race, end race, shutdown) and holds the focus and danger managers.
// EA's header is ../source/ai/ai.h (preview assert strings "idx >= 0 && idx < getNumRiders()" ...).
//
// Size 0xD0: [R] the allocation above. The 6-rider cap of the race is the fixed arrays at 0x28..0x74:
// Riders[6], Players[2], Computers[5], Actors[5], MissionRiders[1] (docs/subsystems/riders-cap.md).
// The host form has Players[6] (kMaxPlayers, below): online races seat up to 6 humans, one per rider.
//
// A real polymorphic class: every field at its retail offset; its virtuals (cAI_vtbl, 8 slots) put the vptr after
// all its data, at 0xCC, where g++ 2.95 puts it.
//   Base: cAIState (On Tour: size 0x24, 0x00-0x24; retail 0x00-0x28: its bools are words and it has the extra
//   EndOfRaceTimer), written out inline.
//   The seven AI state handlers are member objects (cAIStateHandler subclasses: a vptr each, cPreRaceHandler
//   also one int); the constructor builds them (vtable names from the preview, builds/x/v2/vtables_v2.tsv).
//
// Member names are EA's, from SSX On Tour's PSP DWARF (class cAI, base cAIState), placed at retail offsets by:
//   [P] the July 2003 preview's inline accessors (getAIState lw 0x0, getAITick 0x8, getEventTimerTick 0xC,
//       setComputerRidersActive 0x14, getCountdownTicksLeft 0x18, get/setPodiumActor 0x1C[i], getRider 0x24[i],
//       getPlayer 0x3C[i], getComputer 0x44[i], getActor 0x58[i], getMissionRider 0x6C[i], getNumRiders 0x74 ...
//       getNumMissionRiders 0x84, getComputerActorsActive 0x88, getFocusMan 0xA0, getDangerMan 0xA4).
//       Retail = preview + 4 from 0x18 on (retail adds EndOfRaceTimer at 0x18); the array sizes are the same;
//   [R] retail's constructor cAI_cAI (vtables, "FocusMan" 0x8E0 and "DangerMan" 0xB60 allocations, 0x74 = 0) and
//       cAI::init (cAI_init, clears the counts, the arrays and the state);
//   [U] how retail code uses the field;
//   [O] On Tour's member order alone, where the fields on both sides of it are placed by [P] or [R].
// On Tour has 4 riders / 4 players / 3 computers / 3 actors and byte bools; retail has 6 / 2 / 5 / 5 and word bools.
// Unnamed fields are unk_XXX; rename only with evidence.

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

// cAIStateHandler: one state of the AI's game-flow state machine (cAI::CurrentAIStateHandler; cAI::AIStateUpdate calls
// OnLoseState on the old handler, OnGainState on the new one and OnUpdate every tick, with the AI). [O] On Tour's
// cAIStateHandler (size 0x4: no data, only the vptr) and its subclasses cGameInitHandler, cFreerideHandler,
// cPreRaceHandler (0x8: mState), cCountdownHandler, cRaceHandler, cEndRaceHandler, cShutdownHandler; methods
// OnGainState / OnLoseState / OnUpdate (cAI& ai). [R] each subclass's vtable has those three slots in that order and
// nothing else (no destructor); cRaceHandler_vtbl's OnLoseState is the base's cAIStateHandler_OnLoseState__FPv,
// the base's only body (abstract: no retail table of its own). The constructors are inline (cAI's builds the
// members).
struct cAIStateHandler {
    cAIStateHandler() {}
    // 0x0: the vptr
    virtual void OnGainState(cAI& ai) = 0;                                       // 1
    virtual void OnLoseState(cAI& ai) __asm__("cAIStateHandler_OnLoseState__FPv"); // 2 (empty)
    virtual void OnUpdate(cAI& ai) = 0;                                          // 3
};

CHECK_SIZE(cAIStateHandler, 0x4);

struct cGameInitHandler : cAIStateHandler {
    cGameInitHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cGameInitHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cGameInitHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cGameInitHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$16cGameInitHandler", "cGameInitHandler_vtbl")

struct cFreerideHandler : cAIStateHandler {
    cFreerideHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cFreerideHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cFreerideHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cFreerideHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$16cFreerideHandler", "cFreerideHandler_vtbl")

// cPreRaceHandler: a cAIStateHandler with one int (On Tour size 0x8).
struct cPreRaceHandler : cAIStateHandler {
    int mState;   // 0x4 [O]; [U] OnGainState (cPreRaceHandler_OnGainState) clears it; no other access seen

    cPreRaceHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cPreRaceHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cPreRaceHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cPreRaceHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$15cPreRaceHandler", "cPreRaceHandler_vtbl")

CHECK_OFFSET(cPreRaceHandler, mState, 0x4);
CHECK_SIZE(cPreRaceHandler, 0x8);

struct cCountdownHandler : cAIStateHandler {
    cCountdownHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cCountdownHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cCountdownHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cCountdownHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$17cCountdownHandler", "cCountdownHandler_vtbl")

struct cRaceHandler : cAIStateHandler {
    cRaceHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cRaceHandler_OnGainState");
    virtual void OnUpdate(cAI& ai) __asm__("cRaceHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$12cRaceHandler", "cRaceHandler_vtbl")

struct cEndRaceHandler : cAIStateHandler {
    cEndRaceHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cEndRaceHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cEndRaceHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cEndRaceHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$15cEndRaceHandler", "cEndRaceHandler_vtbl")

struct cShutdownHandler : cAIStateHandler {
    cShutdownHandler() {}
    virtual void OnGainState(cAI& ai) __asm__("cShutdownHandler_OnGainState");
    virtual void OnLoseState(cAI& ai) __asm__("cShutdownHandler_OnLoseState");
    virtual void OnUpdate(cAI& ai) __asm__("cShutdownHandler_OnUpdate");
};
RETAIL_VTABLE_ALIAS("_vt$16cShutdownHandler", "cShutdownHandler_vtbl")

struct cBxReplayFrame;

struct cAIPath;

// The AI's state (cAI::CurrentAIState / PreviousAIState). [O] On Tour's enum tAIState, names and values. [U]
// cAI_forceAIState installs mGameInitHandler for 1 .. mShutdownHandler for 7, in this order; cAI_cAI starts in 1; the
// start gate opens in 5 (cGateControl_isLaunchAllowed).
enum tAIState {
    AIS_Null = 0, AIS_GameInit = 1, AIS_Freeride = 2, AIS_PreRace = 3, AIS_Countdown = 4, AIS_Race = 5, AIS_EndRace = 6,
    AIS_Shutdown = 7, AIS_NumStates = 8
};
// How the AI ranks the riders (cAI::RaceRankType). [O] On Tour's enum tRaceRankType, names and values. [U]
// cAI_UpdateRankingPlacement does nothing for 0, ranks by distance left for 1 and by the metrix points for 2.
enum tRaceRankType { AI_RR_None = 0, AI_RR_DistToFinish = 1, AI_RR_TotalPoints = 2 };

struct cAI {
    // ---- base cAIState (0x00-0x28) ----
    int CurrentAIState;             // 0x00 [P] getAIState; [O] tAIState; [U] setAIState/forceAIState
    int PreviousAIState;            // 0x04 [O]; [U] setAIState saves the old state here
    int AITick;                     // 0x08 [P] getAITick/setAITick; [R] commonInit zeroes it; [U] AITick()
    int EventTimerTick;             // 0x0C [P] get/set/incrementEventTimerTick, getRaceTimeElapsed; [U] race clock
    int IsAIReadyToRace;            // 0x10 [O] (bool); [R] init zeroes it, initComputerRiders sets 1
    int ComputerRidersActive;       // 0x14 [P] setComputerRidersActive (bool); [U] prepareToPurgeComputerRiders = 0
    int EndOfRaceTimer;             // 0x18 [O]; [R] commonInit = -1; [U] onlineAICheck counts it down to end the race
    int CountdownTicksLeft;         // 0x1C [P] get/setCountdownTicksLeft (preview 0x18); [U] cCountdownHandler
    int PodiumActorList[2];         // 0x20 [P] get/setPodiumActor (eBECharacters, "Index < kMaxNumberOfAIActors")
    // ---- cAI ----
    cRider* Riders[6];              // 0x28 [P] getRider; [R] init clears 6; [U] the init functions fill it
    // The two human slots in an online race (names ours): [U] cAI_InitPlayers gives the host's player 1 and the
    // guest's player 0 the remote input (cInputSync_createremoteinput), so the host is player 0, the guest player 1.
    enum { kHostPlayer = 0, kGuestPlayer = 1 };
    // Players[]'s size (name ours): 2 on the PS2. The host's online races seat up to 6 humans (one per rider:
    // docs/online/DESIGN.md section 6, change 10), so the host form has 6 and the fields after Players move by 16
    // bytes there. cAI is polymorphic, so its host layout is clang's anyway (include/layout.h): its users reach every
    // field by name, none by a literal offset (tools/port/offset_check.py), and new cAI allocates sizeof(cAI).
#ifdef HOST
    enum { kMaxPlayers = 6 };
#else
    enum { kMaxPlayers = 2 };
#endif /* HOST */
    cPlayer* Players[kMaxPlayers];  // 0x40 [P] getPlayer; [R] InitPlayers (PS2: 2 entries)
    cComputer* Computers[5];        // 0x48 [P] getComputer; [R] initComputerRiders ("ComputerRider", 0x1A90)
    cComputer* Actors[5];           // 0x5C [P] getActor; [R] initComputerActors
    cMissionRider* MissionRiders[1]; // 0x70 [P] getMissionRider; [R] initMissionRiders
    int RaceRankType;               // 0x74 [O] tRaceRankType (above); [R] cAI_cAI = 0; [U] cAI_setRaceRankType
    int NumberOfRidersAllocated;    // 0x78 [P] getNumRiders; [U] the init functions' next rider index
    int NumberOfPlayersAllocated;   // 0x7C [P] getNumPlayers
    // NumberOfPlayersAllocated in a one- and a two-player (split-screen) race (names ours): [U] the instant replay
    // marks only in a one-player race (cReplay_endMarkInstantReplay); Players[] has room for two (the host's for six).
    enum { kOnePlayer = 1, kTwoPlayers = 2 };
    int NumberOfComputersAllocated; // 0x80 [P] getNumComputers; [U] initComputerRiders
    int NumberOfActorsAllocated;    // 0x84 [P] getNumActors; [U] initComputerActors
    int NumberOfMissionRidersLoaded; // 0x88 [P] getNumMissionRiders; [U] initMissionRiders
    int ComputerActorsActive;       // 0x8C [P] get/setComputerActorsActive (bool)
    int MissionRidersActive;        // 0x90 [O] (bool); [U] init / purgeMissionRiders clear it
    int NumberOfActorsRequired;     // 0x94 [O]; [U] initAIActors(n) stores n, initComputerActors reads it
    cAIStateHandler* CurrentAIStateHandler;  // 0x98 [O]; [U] setAIState / forceAIState / AIStateUpdate
    cAIStateHandler* PreviousAIStateHandler; // 0x9C [O]; [U] setAIState
    const char* AIStateName;        // 0xA0 [O]; [U] forceAIState stores it
    cFocusMan* FocusMan;            // 0xA4 [P] getFocusMan; [R] cMemMan_alloc(0x8E0, "FocusMan")
    cDangerMan* DangerMan;          // 0xA8 [P] getDangerMan; [R] cDangerMan_cDangerMan(alloc(0xB60, "DangerMan"), this)
    cGameInitHandler mGameInitHandler;   // 0xAC [R] _vt$16cGameInitHandler (cGameInitHandler_vtbl)
    cFreerideHandler mFreerideHandler;   // 0xB0 [R] _vt$16cFreerideHandler (cFreerideHandler_vtbl)
    cPreRaceHandler mPreRaceHandler;     // 0xB4 [R] _vt$15cPreRaceHandler (cPreRaceHandler_vtbl)
    cCountdownHandler mCountdownHandler; // 0xBC [R] _vt$17cCountdownHandler (cCountdownHandler_vtbl)
    cRaceHandler mRaceHandler;           // 0xC0 [R] _vt$12cRaceHandler (cRaceHandler_vtbl)
    cEndRaceHandler mEndRaceHandler;     // 0xC4 [R] cEndRaceHandler_vtbl (unnamed in the preview); [O] the member here
    cShutdownHandler mShutdownHandler;   // 0xC8 [R] _vt$16cShutdownHandler (cShutdownHandler_vtbl)
    // 0xCC: the vptr ([R] _vt$3cAI = cAI_vtbl, stored by the ctor and the destructor)

    cAI() __asm__("cAI_cAI");
    // The virtuals in cAI_vtbl's slot order (names from On Tour, merged.tsv).
    virtual ~cAI();                                                                  // 1
    virtual void init() __asm__("cAI_init");                                         // 2
    virtual void update() __asm__("cAI_update");                                     // 3
    virtual void render() __asm__("cAI_render");                                     // 4
    virtual void restart(tAIState state) __asm__("cAI_restart");                          // 5 (tAIState)
    virtual void InitPlayers() __asm__("cAI_InitPlayers");                           // 6
    virtual void writeToReplayFrame(cReplayFramePtr* frame) __asm__("cAI_writeToReplayFrame");   // 7
    virtual void readFromReplayFrame(cReplayFramePtr* frame) __asm__("cAI_readFromReplayFrame"); // 8

    // Methods bound to their retail symbols by asm labels.
    void initAIRiders() __asm__("cAI_initAIRiders");
    void initAIActors(int n) __asm__("cAI_initAIActors");
    void initFreeride() __asm__("cAI_initFreeride");
    void setRaceRankType(tRaceRankType mode) __asm__("cAI_setRaceRankType");
    void reinitMissionRiders() __asm__("cAI_reinitMissionRiders");
    void updateAnimation() __asm__("cAI_updateAnimation");
    void loadRiders() __asm__("cAI_loadRiders");
    void* commonInit(bool flag) __asm__("cAI_commonInit");
    void initMissionRiders() __asm__("cAI_initMissionRiders");
    void initComputerRiders() __asm__("cAI_initComputerRiders");
    void initComputerActors() __asm__("cAI_initComputerActors");
    int isAILoadedAndReady() __asm__("cAI_isAILoadedAndReady");
    bool hasRaceStarted() __asm__("cAI_hasRaceStarted");
    bool isRaceFinished() __asm__("cAI_isRaceFinished");
    void swaploadPathFile(int filename) __asm__("cAI_swaploadPathFile");
    bool swaploadInjectedPathFile(unsigned int uiSectionID, unsigned int mode, int data)
        __asm__("cAI_swaploadInjectedPathFile");
    void removeInjectedFile(unsigned int worldSectionID) __asm__("cAI_removeInjectedFile");
    void prepareToPurgeComputerRiders() __asm__("cAI_prepareToPurgeComputerRiders");
    int isReadyToPurgeComputerRiders() __asm__("cAI_isReadyToPurgeComputerRiders");
    void prepareToPurgeComputerActors() __asm__("cAI_prepareToPurgeComputerActors");
    int isReadyToPurgeComputerActors() __asm__("cAI_isReadyToPurgeComputerActors");
    void prepareToPurgeMissionRiders() __asm__("cAI_prepareToPurgeMissionRiders");
    int isReadyToPurgeMissionRiders() __asm__("cAI_isReadyToPurgeMissionRiders");
    void purgeComputerRiders() __asm__("cAI_purgeComputerRiders");
    void purgeComputerActors() __asm__("cAI_purgeComputerActors");
    void purgeMissionRiders() __asm__("cAI_purgeMissionRiders");
    void cleanupActors() __asm__("cAI_cleanupActors");
    void cleanupAfterRace() __asm__("cAI_cleanupAfterRace");
    void cleanupAfterFreeride() __asm__("cAI_cleanupAfterFreeride");
    void shutdown() __asm__("cAI_shutdown");
    void resetRidersStatTotals() __asm__("cAI_resetRidersStatTotals");
    void purgeAnims() __asm__("cAI_purgeAnims");
    void finishRemotePlayer() __asm__("cAI_finishRemotePlayer");
    int syncCheckSum() __asm__("cAI_syncCheckSum");
    void applyPlayerRulesCustom(cPlayer* obj, int i) __asm__("cAI_applyPlayerRulesCustom");
    void applyComputerRulesCustom(cComputer* rider) __asm__("cAI_applyComputerRulesCustom");
    void updateOverlapList() __asm__("cAI_updateOverlapList");
    void setPodiumActorList(eBECharacters* src) __asm__("cAI_setPodiumActorList");
    void getPodiumActorList(int* dst) __asm__("cAI_getPodiumActorList");
    void onlineAICheck() __asm__("cAI_onlineAICheck");
    void UpdateGroupAI() __asm__("cAI_UpdateGroupAI");
    void UpdateAggression() __asm__("cAI_UpdateAggression");
    void UpdateRankingPlacement() __asm__("cAI_UpdateRankingPlacement");
    int ridersOnPath(cAIPath* value) __asm__("cAI_ridersOnPath");
    int aiRidersOnPath(cAIPath* path) __asm__("cAI_aiRidersOnPath");
    void setAIState(tAIState state) __asm__("cAI_setAIState");
    void AIStateUpdate() __asm__("cAI_AIStateUpdate");
    void* resolveRace() __asm__("cAI_resolveRace__FPv");
    void InitGroupAI() __asm__("cAI_InitGroupAI__FPv");
    void RefreshGroupAI() __asm__("cAI_RefreshGroupAI");
    void forceAIState(int state) __asm__("cAI_forceAIState");
    int isRiderCharacterRanked(int idx) __asm__("cAI_isRiderCharacterRanked");
    void reinitRiderPaths() __asm__("cAI_reinitRiderPaths");
    void teleportRiderToEnd(int which) __asm__("cAI_teleportRiderToEnd");
    void teleportRiderToEndInPosition(int n) __asm__("cAI_teleportRiderToEndInPosition");
    void prepareToPurgeExpiredRiders() __asm__("cAI_prepareToPurgeExpiredRiders");
    int isReadyToPurgeExpiredRiders() __asm__("cAI_isReadyToPurgeExpiredRiders");

    // EA wrote these in the class. An asm label can't stand on a definition, so they follow the class.
    cDangerMan* getDangerMan() const __asm__("cAI_getDangerMan");
    int getNumRiders() __asm__("cAI_getNumRiders");
    int getNumPlayers() __asm__("cAI_getNumPlayers");
    int getNumComputers() __asm__("cAI_getNumComputers");
    int getNumActors() __asm__("cAI_getNumActors");
    int getNumMissionRiders() __asm__("cAI_getNumMissionRiders");
    cRider* getRider(int index) __asm__("cAI_getRider");
    cPlayer* getPlayer(int index) __asm__("cAI_getPlayer");
    cComputer* getComputer(int index) __asm__("cAI_getComputer");
    cComputer* getActor(int index) __asm__("cAI_getActor");
    cMissionRider* getMissionRider(int index) __asm__("cAI_getMissionRider");
    void setComputerRidersActive(bool active) __asm__("cAI_setComputerRidersActive");
    void setComputerActorsActive(bool active) __asm__("cAI_setComputerActorsActive");
    int getComputerActorsActive() __asm__("cAI_getComputerActorsActive");
    int getAITick() __asm__("cAI_getAITick");
    void setAITick(int tick) __asm__("cAI_setAITick");
    int getEventTimerTick() __asm__("cAI_getEventTimerTick");
    void incrementEventTimerTick() __asm__("cAI_incrementEventTimerTick");
    void setEventTimerTick(int tick) __asm__("cAI_setEventTimerTick");
    int getRaceTimeElapsed() __asm__("cAI_getRaceTimeElapsed");
    int getAIState() __asm__("cAI_getAIState");
    int getCountdownTicksLeft() __asm__("cAI_getCountdownTicksLeft");
    void setCountdownTicksLeft(int ticksLeft) __asm__("cAI_setCountdownTicksLeft");
    void setPodiumActor(int index, eBECharacters value) __asm__("cAI_setPodiumActor");
    int getPodiumActor(int index) __asm__("cAI_getPodiumActor");
    int getEndOfRaceTimer() const __asm__("cAI_getEndOfRaceTimer");
    cFocusMan* getFocusMan() __asm__("cAI_getFocusMan");
    static void isPathFileLoaded() __asm__("cAI_isPathFileLoaded");
    static void loadAnims() __asm__("cAI_loadAnims");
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

extern char gPaths[];
extern char* kAnimBankName[1];

extern "C" int AITick();

#endif /* AI_AI_H */
