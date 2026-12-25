#ifndef WSCRIPT_WSCRIPTMAN_H
#define WSCRIPT_WSCRIPTMAN_H
#pragma interface

// cWScriptMan: the world script manager (one instance). cGame::load allocates it as
// `cWScriptMan_cWScriptMan(operator new(1176, "WScriptMan"))` and stores it in cGame::WScriptMan; the constructor also
// stores itself in the class static cWScriptMan::TheWScriptMan (cWScriptMan_TheWScriptMan). It runs the world's Luno
// scripts: global scripts per section, mission and process scripts (cWScriptProcess / cWScriptTask), the per-instance
// collide / focus / expire scripts, and the mission HUD state (points, count, clock, height, trick).
//
// Size 0x498 [R] (the allocation; On Tour 0x548). Real C++ classes (`#pragma interface`; the equate binds g++'s
// _vt$11cWScriptMan to the retail cWScriptMan_vtbl). Member names are EA's, from SSX On Tour's PSP DWARF: its
// cWScriptMan derives from cWScriptManState (0x000-0x28B here; 0x310 bytes in On Tour) and adds the members from World
// on. Placed by:
//   [R] retail's constructor cWScriptMan_cWScriptMan (wscript/wscriptman) and cWScriptMan_init;
//   [U] how retail code uses the field;
//   [O] On Tour's member order, where the fields on both sides are placed by [R] or [U].
// Retail differs from On Tour in three places: its trick definition is 8 bytes (On Tour's tTrickNameDef is 0xC), its
// events are 12 bytes (tWScriptEventList 0x184, On Tour 0x204), and it has no LastMedalWon (On Tour 0x328), so every
// member from CurrentProcess on sits 0x88 before its On Tour offset (World..LocalMissionId: 0x84). The vtable pointer
// is g++ 2.95's, after the members.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"              // __builtin_delete (the destructors' delete)
#include "wscript/missionmenuqueue.h"
#include "ai/ridermetrix.h"

struct cWorld;
struct tInstanceRecord;
struct tCollideInfo;
struct tIntersectInfo;
struct tTrickNameDef;
struct cWScriptProcess;
struct cWScriptMission;
struct cWScriptTask;
struct cReplayFramePtr;
namespace luno { class cLunoTable; }    // luno/lunotable.h
typedef luno::cLunoTable luno_cLunoTable;
struct tWScriptProcessData;
struct tWScriptMissionData;
struct cBxReplayFrame;

// A collect pool: the instances a mission collects (On Tour class cCollectPool : cCollectPoolState, 0x10C; no vptr).
// FLAT: cCollectPoolState's members. [R] cWScriptMan_cWScriptMan sets the 64 ids to -1 per 0x10C pool and runs
// cCollectPool_init (PoolId -1, Size / NumInstIds 0, ids -1). The unit's views cWScriptIdTable,
// cWScriptMan_collectPool_sSlot, sWSSlot_B9A0, cCollectPool_collect_sTable, sEntry_C4A8 (src/wscript/wscriptman.cpp)
// are this type.
struct cCollectPool {
    unsigned int PoolId;            // 0x000 [O]; [U] cWScriptMan_collectPool stores the id (-1 = unused);
                                    //       cCollectPool_collect / collectCount pass it to the BE mission interface
    int Size;                       // 0x004 [O]; [U] cWScriptMan_collectPool stores its size argument
    int NumInstIds;                 // 0x008 [O]; [U] cCollectPool_collect's loop bound; collectInst appends at it
    unsigned int InstIds[64];       // 0x00C [O] tResourceID[64]; [U] collect compares, collectInst appends

    // [O] cCollectPool() and ~cCollectPool(), inline: [R] cWScriptMan's ctor sets the 64 ids to -1 (retail's
    // tResourceID element constructors, written out as their count-down loop) and runs init(); its dtor runs the
    // (empty) element dtor loop over CollectPools.
    cCollectPool()
    {
        unsigned int* id = InstIds;
        for (int i = 63; i != -1; i--) {
            *id++ = 0xFFFFFFFF;
        }
        init();
    }
    ~cCollectPool() {}

    // Methods bound to their retail symbols by asm labels.
    void init() __asm__("cCollectPool_init");
    void collect(int id) __asm__("cCollectPool_collect");
    void writeToReplayFrame(cReplayFramePtr* stream) __asm__("cCollectPool_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* stream) __asm__("cCollectPool_readFromReplayFrame");
};

CHECK_OFFSET(cCollectPool, PoolId, 0x000);
CHECK_OFFSET(cCollectPool, Size, 0x004);
CHECK_OFFSET(cCollectPool, NumInstIds, 0x008);
CHECK_OFFSET(cCollectPool, InstIds, 0x00C);
CHECK_SIZE(cCollectPool, 0x10C);

// A process list: the head of a singly linked cWScriptProcess list (On Tour cProcessList, 4 bytes).
struct cProcessList {
    cWScriptProcess* List;  // 0x0 [O]

    // Methods bound to their retail symbols by asm labels.
    cProcessList() __asm__("cProcessList_cProcessList__FPv");
    ~cProcessList();                // [O]; g++'s own symbol _$_12cProcessList (the retail label renamed)
    void deleteAll() __asm__("cProcessList_deleteAll");
    void* removeHead() __asm__("cProcessList_removeHead");
    int getCount() const __asm__("cProcessList_getCount");
    void* findProcess1(unsigned int id) const __asm__("cProcessList_findProcess1");
    cWScriptMission* findMission(unsigned int id) const __asm__("cProcessList_findMission");
    void findMission1(char* name) __asm__("cProcessList_findMission1");
    void unloadSection(unsigned int sectionId) __asm__("cProcessList_unloadSection");
    cWScriptProcess* addProcess(void* node) __asm__("cProcessList_addProcess__FPvT0");
    cWScriptProcess* addProcess1(void* node) __asm__("cProcessList_addProcess1__FPvT0");
    void appendProcess(cWScriptProcess* node) __asm__("cProcessList_appendProcess");
    bool removeProcess(cWScriptProcess* node) __asm__("cProcessList_removeProcess");
    bool findProcess(cWScriptProcess* node) const __asm__("cProcessList_findProcess");
};

// One queued world-script event (On Tour struct tWScriptEvent : tWScriptEventBase {EventId}, then an anonymous
// union; retail 0xC, On Tour 0x10) and the 32-entry event list (On Tour tWScriptEventList; retail 4 + 32 x 0xC =
// 0x184, cWScriptMan::Events). [U] cWScriptMan_update copies the list and walks it (views sCmdList_309270,
// sCmd_309270: flags 0x0, the instance id 0x4 it looks up, a word 0x8). The union's members (Collide, Jump, Land,
// Trick) are the children of its DWARF entry; only Collide is laid out, the word at 0x8 stays unk_.
// A world-script event's type, EventId's low halfword (names ours). [U] cWScriptMan_eventCollide / eventJump /
// eventLand / eventTrick / eventWipeout / eventReset push 0x70000-0x70005, and cWScriptProcess_dispatchProcessEvent /
// cWScriptTask_dispatchTaskEvent call eventOnCollide, OnJump, OnLand, OnTrick, OnWipeout, OnReset, OnCollect,
// OnEvent1, OnEvent2 and OnEvent3 (virtual slots 7-16) for types 0-9.
enum eWScriptEventType {
    kWSEvent_Collide = 0,
    kWSEvent_Jump = 1,
    kWSEvent_Land = 2,
    kWSEvent_Trick = 3,
    kWSEvent_Wipeout = 4,
    kWSEvent_Reset = 5,
    kWSEvent_Collect = 6,
    kWSEvent_Event1 = 7,
    kWSEvent_Event2 = 8,
    kWSEvent_Event3 = 9
};

// A collide event's data (On Tour struct tEventCollide, 0x4: InstId), the first member of tWScriptEvent's union.
struct tEventCollide {
    unsigned int InstId;            // 0x0 [O] _tResourceID InstId; [U] the instance resource id update looks up
};

struct tWScriptEvent {
    unsigned int EventId;           // 0x0 [O] tWScriptEventBase::EventId; [U] masked and tested by update
    tEventCollide Collide;          // 0x4 [O] On Tour's anonymous union { Collide, Jump, Land, Trick } (member names
                                    //     from the DWARF entry's children); [U] update reads Collide.InstId for event
                                    //     type 0 (kWSEvent_Collide)
    int unk_08;                     // 0x8 [O] union
};

CHECK_OFFSET(tWScriptEvent, EventId, 0x0);
CHECK_OFFSET(tWScriptEvent, Collide, 0x4);
CHECK_OFFSET(tWScriptEvent, unk_08, 0x8);
CHECK_SIZE(tWScriptEvent, 0xC);

struct tWScriptEventList {
    int NumEvents;                  // 0x000 [O]; [U] update's loop bound
    tWScriptEvent Events[32];       // 0x004 [O]
};

CHECK_OFFSET(tWScriptEventList, NumEvents, 0x000);
CHECK_OFFSET(tWScriptEventList, Events, 0x004);
CHECK_SIZE(tWScriptEventList, 0x184);

struct cBeing;
struct nash_Node;

// World-script "none" values (names ours). [U] The script functions' parameter blocks default their ids and riders
// to -1; a mission, process or collect-pool id of -1 names nothing (cCollectPool_init's PoolId; doProcessCmd and
// doMissionCmd then act on the current process or mission), and cWScriptMan::Being is -1 when the script has no rider
// (RiderInTunnelFunc, SetGameModeFunc and others test it; a Being argument of -1 means the script's own rider).
enum {
    kWScriptId_None = -1,
    kWScriptBeing_None = -1
};

// A mission or process command (doMissionCmd's cmd, doProcessCmd's kind; names ours, from what doMissionCmd and
// doProcessCmd do with each). [U] 0-2 and 18 go to doProcessCmd: 0 stopProcess, 1 startProcess (from the idle list),
// 2 cWScriptProcess_endTask, 18 cWScriptProcess_end. 3-5 and 17 call the mission's missionRestart, processComplete,
// missionFail and missionUpdateWorld virtuals. 8, 9 and 11 are queued for the front end (tMissionMenuQueue): cGame's
// updateUI opens the big-challenge start overlay (29) for 8 and fails the mission (command 5) with the fail overlay
// (30) for 9; nothing in retail reads 11. 12-16 and 19 ask the BE mission interface: isMissionReady, isMissionLocked,
// isMissionAvailable, isMissionCompleted, isMissionShowIcon, and getNextMissionID == -1 (the last of its chain).
// cWScriptMan_processLocalMissionCmd sends 1, 3, 5 and 18.
enum eWScriptMissionCmd {
    kMissionCmd_Stop = 0,
    kMissionCmd_Start = 1,
    kMissionCmd_EndTask = 2,
    kMissionCmd_Restart = 3,
    kMissionCmd_Complete = 4,
    kMissionCmd_Fail = 5,
    kMissionCmd_MenuStart = 8,
    kMissionCmd_MenuFail = 9,
    kMissionCmd_IsReady = 12,
    kMissionCmd_IsLocked = 13,
    kMissionCmd_IsAvailable = 14,
    kMissionCmd_IsCompleted = 15,
    kMissionCmd_IsShowIcon = 16,
    kMissionCmd_UpdateWorld = 17,
    kMissionCmd_End = 18,
    kMissionCmd_IsLast = 19
};

// A local mission request (LocalMissionCmd; names ours). [U] startLocalMission, restartLocalMission,
// cancelLocalMission, quitLocalMission, previewLocalMission and cancelPreviewLocalMission store 1-6, and
// processLocalMissionCmd carries them out and clears the request to 0.
enum eWScriptLocalMissionCmd {
    kLocalMissionCmd_None = 0,
    kLocalMissionCmd_Start = 1,
    kLocalMissionCmd_Restart = 2,
    kLocalMissionCmd_Cancel = 3,
    kLocalMissionCmd_Quit = 4,
    kLocalMissionCmd_Preview = 5,
    kLocalMissionCmd_CancelPreview = 6
};

// A field of the current trick definition (getCurrentTrick's which; names ours, after On Tour's tTrickNameDef bit
// fields). [U] getCurrentTrick returns the field each names; 12, the place of the one field it does not return
// (lateGrab), has no case and gives 0, so it is not named.
enum eWScriptTrickField {
    kTrickField_Rail = 0,
    kTrickField_RailSpin = 1,
    kTrickField_Takeoff = 2,
    kTrickField_Orient = 3,
    kTrickField_Spin = 4,
    kTrickField_Reps = 5,
    kTrickField_Flip = 6,
    kTrickField_Special = 7,
    kTrickField_PostSpin = 8,
    kTrickField_UberGrind = 9,
    kTrickField_Grab = 10,
    kTrickField_ToLate = 11,
    kTrickField_Handplant = 13,
    kTrickField_Land = 14,
    kTrickField_Press = 15
};

// What cWScriptMan_checkGate says about the rider and a gate (names ours). [U] its returns: 1 when the rider went
// through the gate instance, 0 while it is within range of it, -1 when it missed it. CheckGateFunc plays the gate
// sound on kGate_Passed.
enum eWScriptGateResult {
    kGate_Missed = -1,
    kGate_Near = 0,
    kGate_Passed = 1
};

// cWScriptManState: [O] cWScriptMan's base (the mission HUD state, the event list and the mission menu queue; 0x310
// bytes in On Tour). [R] its constructor (inline here; it runs before cWScriptMan stores its vptr) sets
// MissionHeightInstId to -1 and constructs MissionMenuQueue.
struct cWScriptManState {
    int Being;                         // 0x000 [O]; [R] init = 0
    int MissionPointsEnable;           // 0x004 [O] (bool there); [R] init = 0; [U] isPointsEnabled
    int MissionPoints;                 // 0x008 [O]; [U] getNumPointsCurr, updateMissionPoints
    int MissionPointsGoal;             // 0x00C [O]; [U] getNumPointsGoal
    int MissionCountEnable;            // 0x010 [O] (bool there); [R] init = 0; [U] isCountEnabled
    int MissionCount;                  // 0x014 [O]; [U] getCountCurr
    int MissionCountMax;               // 0x018 [O]; [U] getCountMax
    int MissionTicksEnable;            // 0x01C [O] (bool there); [U] isClockEnabled
    int MissionTicks;                  // 0x020 [O]; [U] getClockTicksCurr
    int MissionTicksDir;               // 0x024 [O]; [U] getClockDir
    int MissionHeightEnable;           // 0x028 [O] (bool there); [U] getHeightCurr returns 0 while clear
    unsigned int MissionHeightInstId;  // 0x02C [O] (tResourceID); [R] ctor = -1; [U] getHeightCurr's instance
    int MissionHeightBeing;            // 0x030 [O]; [U] getHeightCurr's rider index
    int MissionTrickEnable;            // 0x034 [O] (bool there); [U] isTrickEnabled, updateMissionTrick
    tTrickNameDef MissionTrick;        // 0x038 [O] tTrickNameDef (8 bytes in retail); [U] updateMissionTrick
    char Events[0x184];                // 0x040 [O] tWScriptEventList: NumEvents + 32 events of 12 bytes; [U] eventJump,
                                       //       eventLand and eventCollide push onto it
    tMissionMenuQueue MissionMenuQueue; // 0x1C4 [O] tMissionMenuQueue (0xC8 on both); [R] tMissionMenuQueue::tMissionMenuQueue

    cWScriptManState() : MissionHeightInstId(0xFFFFFFFF) {}
};

CHECK_OFFSET(cWScriptManState, MissionHeightInstId, 0x02C);
CHECK_OFFSET(cWScriptManState, MissionTrick, 0x038);
CHECK_OFFSET(cWScriptManState, Events, 0x040);
CHECK_OFFSET(cWScriptManState, MissionMenuQueue, 0x1C4);
CHECK_SIZE(cWScriptManState, 0x28C);

struct cWScriptMan : public cWScriptManState {
    cWorld* World;                     // 0x28C [O]; [R] ctor = cWorld_m_pTheWorld
    tInstanceRecord* Inst;             // 0x290 [O]; [U] the doOn*Script instance
    tCollideInfo* CollideInfo;         // 0x294 [O]; [U] doOnCollideScript, updateWorld
    tIntersectInfo* IntersectInfo;     // 0x298 [O]; [U] doOnCollideScript, updateWorld
    tTrickNameDef* TrickDef;           // 0x29C [O]; [U] getCurrentTrick
    unsigned int LocalMissionId;       // 0x2A0 [O]; [U] cancelLocalMission, failActiveLocalMission
    cWScriptProcess* CurrentProcess;   // 0x2A4 [O]; [U] advanceToTask, doProcessCmd, the doOn*Script calls
    cWScriptTask* CurrentTask;         // 0x2A8 [O]; [U] runScriptCode1, readFromReplayFrame
    int LocalMissionCmd;               // 0x2AC [O]; [U] doMissionCmd, cancelLocalMission
    unsigned int LocalMissionCmdId;    // 0x2B0 [O]; [U] doMissionCmd, cancelLocalMission
    cProcessList IdleList;             // 0x2B4 [O]; [R] cProcessList_cProcessList; [U] addProcess takes from it
    cProcessList ActiveList;           // 0x2B8 [O]; [R] cProcessList_cProcessList
    cProcessList AddList;              // 0x2BC [O]; [R] cProcessList_cProcessList; [U] addProcess appends to it
    cCollectPool CollectPools[1];      // 0x2C0 [O]; [R] the ctor's one-pass loop, cCollectPool_init
    luno_cLunoTable* GlobalTables[50]; // 0x3CC [O] (60 in On Tour); [R] ctor MEM_fill(+0x3CC, 0, 200); [U] isFunc,
                                       //       purgeGlobalTables
    // 0x494: the vptr (g++ 2.95 puts it after the data). [R] cWScriptMan_vtbl (1 slot = the destructor; the ctor
    // stores it after the cWScriptManState part).

    // Methods bound to their retail symbols by asm labels.
    cWScriptMan() __asm__("cWScriptMan_cWScriptMan");
    virtual ~cWScriptMan();            // 1 (_$_11cWScriptMan)
    cWScriptProcess* addProcess(unsigned int sectionId, const tWScriptProcessData* data, bool front)
        __asm__("cWScriptMan_addProcess");
    cWScriptProcess* addProcess1(unsigned int sectionId, const tWScriptMissionData* data, int key, bool front)
        __asm__("cWScriptMan_addProcess1");
    void remProcess(int id) __asm__("cWScriptMan_remProcess");
    int getBeing() __asm__("cWScriptMan_getBeing");
    void setBeing(int being) __asm__("cWScriptMan_setBeing");
    int checkGate(unsigned int id0, unsigned int id1, unsigned int id2) __asm__("cWScriptMan_checkGate");
    void removeProcess(cWScriptProcess* node) __asm__("cWScriptMan_removeProcess");
    void processStart(cWScriptProcess* node) __asm__("cWScriptMan_processStart");
    void processEnd(cWScriptProcess* node) __asm__("cWScriptMan_processEnd");
    void processPass(cWScriptProcess* node) __asm__("cWScriptMan_processPass");
    void startProcess(cWScriptProcess* obj) __asm__("cWScriptMan_startProcess");
    void stopProcess(cWScriptProcess* obj) __asm__("cWScriptMan_stopProcess");
    void eventCollide(int value) __asm__("cWScriptMan_eventCollide");
    void eventJump() __asm__("cWScriptMan_eventJump");
    void eventLand() __asm__("cWScriptMan_eventLand");
    void eventTrick(const tTrickNameDef* td) __asm__("cWScriptMan_eventTrick");
    void eventWipeout() __asm__("cWScriptMan_eventWipeout");
    void eventReset() __asm__("cWScriptMan_eventReset");
    int getScriptCode(int id) const __asm__("cWScriptMan_getScriptCode");
    float getHeightCurr() __asm__("cWScriptMan_getHeightCurr");
    void runScript(int* handle) __asm__("cWScriptMan_runScript");
    void runScript1(int* handle, tInstanceRecord* inst) __asm__("cWScriptMan_runScript1");
    bool isFunc(unsigned int idx, unsigned int value) const __asm__("cWScriptMan_isFunc");
    void runFunc(unsigned int idx, unsigned int value) __asm__("cWScriptMan_runFunc");
    void runGlobalScripts() __asm__("cWScriptMan_runGlobalScripts");
    void doOnCollideScript(tCollideInfo* collideInfo, tIntersectInfo* intersectInfo, cBeing* obj)
        __asm__("cWScriptMan_doOnCollideScript");
    bool hasOnFocusScript(tInstanceRecord* inst) const __asm__("cWScriptMan_hasOnFocusScript");
    void doOnFocusScript(tInstanceRecord* inst) __asm__("cWScriptMan_doOnFocusScript");
    bool hasOnLoseFocusScript(tInstanceRecord* inst) const __asm__("cWScriptMan_hasOnLoseFocusScript");
    bool isFocusInstance(tInstanceRecord* obj) const __asm__("cWScriptMan_isFocusInstance");
    void upFocusScript(tInstanceRecord* obj) __asm__("cWScriptMan_upFocusScript");
    void downFocusScript(tInstanceRecord* obj) __asm__("cWScriptMan_downFocusScript");
    void doOnLoseFocusScript(tInstanceRecord* inst) __asm__("cWScriptMan_doOnLoseFocusScript");
    bool hasOnExpireScript(tInstanceRecord* inst) const __asm__("cWScriptMan_hasOnExpireScript");
    void doOnExpireScript(tInstanceRecord* inst) __asm__("cWScriptMan_doOnExpireScript");
    void doOnInitScript(tInstanceRecord* inst) __asm__("cWScriptMan_doOnInitScript");
    bool hasOnFrameUpdateScript(tInstanceRecord* inst) __asm__("cWScriptMan_hasOnFrameUpdateScript");
    void doOnFrameUpdateScript(tInstanceRecord* inst) __asm__("cWScriptMan_doOnFrameUpdateScript");
    void gotoTask(unsigned int id) __asm__("cWScriptMan_gotoTask");
    void advanceToTask(unsigned int id) __asm__("cWScriptMan_advanceToTask");
    void doProcessCmd(unsigned int id, int kind) __asm__("cWScriptMan_doProcessCmd");
    int doMissionCmd(unsigned int id, int cmd, int ctx) __asm__("cWScriptMan_doMissionCmd");
    void runScriptCode(void* obj, int data) __asm__("cWScriptMan_runScriptCode");
    void runScriptCode1(cWScriptTask* obj, int scriptCode) __asm__("cWScriptMan_runScriptCode1");
    void* getCurrentMission() __asm__("cWScriptMan_getCurrentMission");
    int getCurrentTrick(int beingIndex, int which) const __asm__("cWScriptMan_getCurrentTrick");
    void findMission(void* node) __asm__("cWScriptMan_findMission");
    void updateMissionPoints(int points, int goal) __asm__("cWScriptMan_updateMissionPoints__FPvii");
    void updateMissionCount(int count, int maxCount) __asm__("cWScriptMan_updateMissionCount__FPvii");
    void updateMissionTicks(int ticks, int dir) __asm__("cWScriptMan_updateMissionTicks__FPvii");
    void updateMissionHeight(int being, tInstanceRecord* src) __asm__("cWScriptMan_updateMissionHeight__FPviT0");
    void startLocalMission() __asm__("cWScriptMan_startLocalMission");
    bool previewLocalMission() __asm__("cWScriptMan_previewLocalMission");
    void cancelPreviewLocalMission() __asm__("cWScriptMan_cancelPreviewLocalMission");
    void cancelLocalMission() __asm__("cWScriptMan_cancelLocalMission");
    void restartLocalMission() __asm__("cWScriptMan_restartLocalMission");
    void quitLocalMission() __asm__("cWScriptMan_quitLocalMission");
    void failActiveLocalMission() __asm__("cWScriptMan_failActiveLocalMission");
    bool isProcessActive(cWScriptProcess* process) const __asm__("cWScriptMan_isProcessActive__FPvT0");
    bool isLocalMissionActive() const __asm__("cWScriptMan_isLocalMissionActive");
    void collectPool(unsigned int id, int size) __asm__("cWScriptMan_collectPool");
    void collect(int rider, unsigned int id, int instId) __asm__("cWScriptMan_collect");
    int collectCount(unsigned int id) __asm__("cWScriptMan_collectCount");
    void collectInst(int id, unsigned int* instIds, int size) __asm__("cWScriptMan_collectInst");
    void writeToReplayFrame(cReplayFramePtr* stream) __asm__("cWScriptMan_writeToReplayFrame");
    void writeReplayProcessList(const cProcessList& list, cReplayFramePtr* stream)
        __asm__("cWScriptMan_writeReplayProcessList");
    void readFromReplayFrame(cReplayFramePtr* stream) __asm__("cWScriptMan_readFromReplayFrame");
    void readReplayProcessList(cProcessList& list, cReplayFramePtr* stream)
        __asm__("cWScriptMan_readReplayProcessList");
    void setTrickDef(tTrickNameDef* trickDef) __asm__("cWScriptMan_setTrickDef");
    int isPointsEnabled() __asm__("cWScriptMan_isPointsEnabled");
    int getNumPointsCurr() __asm__("cWScriptMan_getNumPointsCurr");
    int getNumPointsGoal() __asm__("cWScriptMan_getNumPointsGoal");
    int isCountEnabled() __asm__("cWScriptMan_isCountEnabled");
    int getCountCurr() __asm__("cWScriptMan_getCountCurr");
    int getCountMax() __asm__("cWScriptMan_getCountMax");
    int isClockEnabled() __asm__("cWScriptMan_isClockEnabled");
    int getClockTicksCurr() __asm__("cWScriptMan_getClockTicksCurr");
    int getClockDir() __asm__("cWScriptMan_getClockDir");
    int isHeightEnabled() __asm__("cWScriptMan_isHeightEnabled");
    int isTrickEnabled() __asm__("cWScriptMan_isTrickEnabled");
    void setLocalMissionId(unsigned int missionId) __asm__("cWScriptMan_setLocalMissionId");
    int getLocalMissionId() const __asm__("cWScriptMan_getLocalMissionId");
    tInstanceRecord* getInst() __asm__("cWScriptMan_getInst");
    tCollideInfo* getCollideInfo() __asm__("cWScriptMan_getCollideInfo");
    tIntersectInfo* getIntersectInfo() __asm__("cWScriptMan_getIntersectInfo");
    void setInst(tInstanceRecord* inst) __asm__("cWScriptMan_setInst");
    luno_cLunoTable* getGlobalTable(int sectionId) __asm__("cWScriptMan_getGlobalTable");
    cWScriptTask* getCurrentTask() __asm__("cWScriptMan_getCurrentTask");
    void setCurrentTask(cWScriptTask* task) __asm__("cWScriptMan_setCurrentTask");
    cWScriptProcess* getCurrentProcess() __asm__("cWScriptMan_getCurrentProcess");
    bool isMenuQueueReady() __asm__("cWScriptMan_isMenuQueueReady");
    void popMenuQueueEntry() __asm__("cWScriptMan_popMenuQueueEntry");
    tMissionMenuQueueEntry* getMenuQueueEntry() __asm__("cWScriptMan_getMenuQueueEntry");
    void init() __asm__("cWScriptMan_init");
    void purgeGlobalTables() __asm__("cWScriptMan_purgeGlobalTables");
    void rebuildGlobalTables() __asm__("cWScriptMan_rebuildGlobalTables");
    void activeSection(unsigned int section) __asm__("cWScriptMan_activeSection");
    void setupMissions() __asm__("cWScriptMan_setupMissions");
    void updateWorld() __asm__("cWScriptMan_updateWorld");
    void purgeMissions() __asm__("cWScriptMan_purgeMissions");
    void purgeSection(unsigned int section) __asm__("cWScriptMan_purgeSection");
    void unloadSection(unsigned int i) __asm__("cWScriptMan_unloadSection");
    void initMissions() __asm__("cWScriptMan_initMissions");
    void processLocalMissionCmd() __asm__("cWScriptMan_processLocalMissionCmd");
    void update() __asm__("cWScriptMan_update");
    void render() __asm__("cWScriptMan_render__FPv");
    void* loadSection(unsigned int section) __asm__("cWScriptMan_loadSection__FPv");
    void* allocateGlobalTable(unsigned int i) __asm__("cWScriptMan_allocateGlobalTable");
    void updateMissionTrick(const tTrickNameDef& src) __asm__("cWScriptMan_updateMissionTrick");
    static int getTheWScriptMan() __asm__("cWScriptMan_getTheWScriptMan");

    static cWScriptMan* TheWScriptMan __asm__("cWScriptMan_TheWScriptMan");
};

inline bool cWScriptMan::isMenuQueueReady() { return MissionMenuQueue.Current != MissionMenuQueue.Next; }
inline tMissionMenuQueueEntry* cWScriptMan::getMenuQueueEntry() { return MissionMenuQueue.getEntry(); }
inline void cWScriptMan::popMenuQueueEntry() { MissionMenuQueue.getNextEntry(); }

CHECK_OFFSET(cWScriptMan, World, 0x28C);
CHECK_OFFSET(cWScriptMan, LocalMissionId, 0x2A0);
CHECK_OFFSET(cWScriptMan, CurrentProcess, 0x2A4);
CHECK_OFFSET(cWScriptMan, IdleList, 0x2B4);
CHECK_OFFSET(cWScriptMan, CollectPools, 0x2C0);
CHECK_OFFSET(cWScriptMan, GlobalTables, 0x3CC);
CHECK_SIZE(cWScriptMan, 0x498);
RETAIL_VTABLE_ALIAS("_vt$11cWScriptMan", "cWScriptMan_vtbl")

extern "C" int cCollectPool_collectCount(void* entry);
extern "C" void cCollectPool_collectInst(void* ep, unsigned int* instIds, int size);
extern "C" void func_0030C8D8(int init, int prio);

#endif
