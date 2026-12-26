#ifndef WSCRIPT_WSCRIPTMAN_H
#define WSCRIPT_WSCRIPTMAN_H
#pragma interface

// cWScriptMan: runs the world's scripts, which are written in Luno (luno/): what an object does when it is hit, looked
// at or comes to life, the processes that wait for something to happen, and the Big Challenges (the "missions", which
// are processes too). One for the game, cWScriptMan::TheWScriptMan.
//
//   sections     each piece of the world has scripts of its own (world->m_pWScriptCache) and a table of globals
//   processes    are on one of three lists: idle, active, or waiting to be started at the next update
//   events       what happened in this frame (a jump, a landing, a trick ...); update hands them to the active
//                processes
//   the HUD      the scripts say what the HUD shows of a mission: points, a count, a clock, a height, a trick
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/wscriptman.md.

#include "layout.h"
#include "vtable.h"
#include "ai/ridermetrix.h"
#include "bx/memman.h"              // __builtin_delete (the destructors' delete)
#include "world/resourceid.h"
#include "wscript/missionmenuqueue.h"

struct cBeing;
struct cBxReplayFrame;
struct cReplayFramePtr;
struct cWorld;
struct cWScriptMission;
struct cWScriptProcess;
struct cWScriptTask;
struct tCollideInfo;
struct tInstanceRecord;
struct tIntersectInfo;
struct tWScriptMissionData;
struct tWScriptProcessData;
extern "C" void MEM_fill(void* dst, int value, int size);
namespace luno { class cLunoTable; }    // luno/lunotable.h
typedef luno::cLunoTable luno_cLunoTable;

// The things a mission has the rider collect. Which ones are collected is in the career (cBEMissionInterface).
struct cCollectPool {
    unsigned int PoolId;            // 0x000 kWScriptId_None: the pool is free
    int Size;                       // 0x004
    int NumInstIds;                 // 0x008
    tResourceID InstIds[64];        // 0x00C

    cCollectPool() { init(); }
    ~cCollectPool() {}
    void init();
    void collect(tResourceID instId);
    int collectCount();
    void collectInst(tResourceID* instIds, int size);
    void writeToReplayFrame(cReplayFramePtr* data);
    void readFromReplayFrame(cReplayFramePtr* data);
};

CHECK_SIZE(cCollectPool, 0x10C);

// Processes, linked by cWScriptProcess::Next. The list owns them.
struct cProcessList {
    cWScriptProcess* List;  // 0x0

    cProcessList();
    ~cProcessList();
    void deleteAll();
    void unloadSection(unsigned int sectionId);
    void addProcess(cWScriptProcess* process);          // at the front
    void addProcess(cWScriptMission* process);
    void appendProcess(cWScriptProcess* process);
    bool removeProcess(cWScriptProcess* process);
    cWScriptProcess* removeHead();
    int getCount() const;
    cWScriptProcess* findProcess(unsigned int processId) const;
    cWScriptProcess* findProcess(const char* name) const;
    bool findProcess(cWScriptProcess* process) const;
    cWScriptMission* findMission(unsigned int missionId) const;
    cWScriptMission* findMission(const char* name) const;
};

CHECK_SIZE(cProcessList, 0x4);

// What happened (names ours, after the event functions): the low half of tWScriptEvent::EventId.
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

// Whom it is for: the high half (names ours). All events so far go to everybody.
enum {
    kWSEvent_ToTask = 0x10000,      // the process's running task
    kWSEvent_ToProcess = 0x20000,
    kWSEvent_ToAll = 0x70000
};

struct tEventCollide {
    unsigned int InstId;            // a tResourceID
};

struct tWScriptEvent {
    unsigned int EventId;           // 0x0
    union {
        tEventCollide Collide;      // 0x4
        tTrickNameDef Trick;        // 0x4
    };
};

CHECK_SIZE(tWScriptEvent, 0xC);

struct tWScriptEventList {
    int NumEvents;                  // 0x000
    tWScriptEvent Events[32];       // 0x004

    void init()
    {
        NumEvents = 0;
        MEM_fill(Events, 0, sizeof(Events));
    }
    void push(tWScriptEvent event) { Events[NumEvents++] = event; }     // (name ours)
};

CHECK_SIZE(tWScriptEventList, 0x184);

enum { kNumCollectPools = 1, kNumGlobalTables = 50 };     // names ours; kMAX_SECTIONS tables

// "None" (names ours).
enum {
    kWScriptId_None = -1,           // a process, mission or pool
    kWScriptBeing_None = -1         // a rider
};

// What a script or the front end can ask of a process or a mission, or about one (names ours).
enum eWScriptMissionCmd {
    kMissionCmd_Stop = 0,
    kMissionCmd_Start = 1,
    kMissionCmd_EndTask = 2,
    kMissionCmd_Restart = 3,
    kMissionCmd_Complete = 4,
    kMissionCmd_Fail = 5,
    kMissionCmd_MenuStart = 8,          // for the front end (tMissionMenuQueue)
    kMissionCmd_MenuFail = 9,
    kMissionCmd_MenuUnused = 11,        // is queued like the two before, but nothing reads it
    kMissionCmd_IsReady = 12,           // from here on questions, but for UpdateWorld and End
    kMissionCmd_IsLocked = 13,
    kMissionCmd_IsAvailable = 14,
    kMissionCmd_IsCompleted = 15,
    kMissionCmd_IsShowIcon = 16,
    kMissionCmd_UpdateWorld = 17,
    kMissionCmd_End = 18,
    kMissionCmd_IsLast = 19             // of its chain
};

// What the front end asked of the local mission, the Big Challenge the player is in; done at the next update (names
// ours).
enum eWScriptLocalMissionCmd {
    kLocalMissionCmd_None = 0,
    kLocalMissionCmd_Start = 1,
    kLocalMissionCmd_Restart = 2,
    kLocalMissionCmd_Cancel = 3,
    kLocalMissionCmd_Quit = 4,
    kLocalMissionCmd_Preview = 5,
    kLocalMissionCmd_CancelPreview = 6
};

// A field of the current trick (names ours, after tTrickNameDef's). 12, where lateGrab would be, is not answered.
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

// Where a rider is to a gate (names ours).
enum eWScriptGateResult {
    kGate_Missed = -1,
    kGate_Near = 0,
    kGate_Passed = 1
};

// What a replay frame has of it, as it is.
struct cWScriptManState {
    int Being;                      // 0x000 the rider whose script runs
    bool32 MissionPointsEnable;     // 0x004 what the HUD shows of the mission, set by its scripts in every frame
    int MissionPoints;              // 0x008
    int MissionPointsGoal;          // 0x00C
    bool32 MissionCountEnable;      // 0x010
    int MissionCount;               // 0x014
    int MissionCountMax;            // 0x018
    bool32 MissionTicksEnable;      // 0x01C
    int MissionTicks;               // 0x020
    int MissionTicksDir;            // 0x024 up or down
    bool32 MissionHeightEnable;     // 0x028
    tResourceID MissionHeightInstId; // 0x02C the height above this object
    int MissionHeightBeing;         // 0x030
    bool32 MissionTrickEnable;      // 0x034
    tTrickNameDef MissionTrick;     // 0x038
    tWScriptEventList Events;       // 0x040
    tMissionMenuQueue MissionMenuQueue; // 0x1C4 for the front end
};

CHECK_SIZE(cWScriptManState, 0x28C);

struct cWScriptMan : public cWScriptManState {
    cWorld* World;                      // 0x28C
    tInstanceRecord* Inst;              // 0x290 for the script that runs: its object, and what hit it
    const tCollideInfo* CollideInfo;    // 0x294
    const tIntersectInfo* IntersectInfo; // 0x298
    const tTrickNameDef* TrickDef;      // 0x29C the trick that was landed
    unsigned int LocalMissionId;        // 0x2A0 the player's Big Challenge
    cWScriptProcess* CurrentProcess;    // 0x2A4
    cWScriptTask* CurrentTask;          // 0x2A8
    int LocalMissionCmd;                // 0x2AC eWScriptLocalMissionCmd
    unsigned int LocalMissionCmdId;     // 0x2B0
    cProcessList IdleList;              // 0x2B4
    cProcessList ActiveList;            // 0x2B8
    cProcessList AddList;               // 0x2BC to be started at the next update
    cCollectPool CollectPools[kNumCollectPools]; // 0x2C0
    luno_cLunoTable* GlobalTables[kNumGlobalTables]; // 0x3CC each section's globals

    cWScriptMan();
    virtual ~cWScriptMan();
    void init();
    void update();
    void render();

    // The world's sections: load and unload with the world, active when their processes may run.
    void loadSection(unsigned int sectionId);
    void unloadSection(unsigned int sectionId);
    void activeSection(unsigned int sectionId);
    void purgeSection(unsigned int sectionId);
    void purgeGlobalTables();
    void rebuildGlobalTables();
    void allocateGlobalTable(unsigned int sectionId);
    void initMissions();
    void setupMissions();
    void purgeMissions();
    void updateWorld();

    cWScriptProcess* addProcess(unsigned int sectionId, const tWScriptProcessData* data, bool start);
    cWScriptProcess* addProcess(unsigned int sectionId, const tWScriptMissionData* data, int key, bool start);
    void remProcess(unsigned int processId);
    void removeProcess(cWScriptProcess* process);
    void startProcess(cWScriptProcess* process);
    void stopProcess(cWScriptProcess* process);
    void processStart(cWScriptProcess* process);        // from the process itself
    void processEnd(cWScriptProcess* process);
    void processPass(cWScriptProcess* process);
    bool isProcessActive(cWScriptProcess* process) const;

    // What happens to the player.
    void eventCollide(tResourceID instId);
    void eventJump();
    void eventLand();
    void eventTrick(const tTrickNameDef* td);
    void eventWipeout();
    void eventReset();

    // Running scripts. A script code is a compiled Luno chunk; 0 is no script.
    const char* getScriptCode(tResourceID scriptId) const;
    void runScript(const tResourceID& scriptId);
    void runScript(const tResourceID& scriptId, tInstanceRecord* inst);
    void runScriptCode(cWScriptProcess* process, const char* data);
    void runScriptCode(cWScriptTask* task, const char* data);
    bool isFunc(unsigned int sectionId, unsigned int funcId) const;
    void runFunc(unsigned int sectionId, unsigned int funcId);
    void runGlobalScripts();

    // The scripts of an object.
    void doOnCollideScript(const tCollideInfo* tc, const tIntersectInfo* ti, cBeing* pBeing);
    bool hasOnFocusScript(tInstanceRecord* inst) const;
    bool hasOnLoseFocusScript(tInstanceRecord* inst) const;
    bool hasOnExpireScript(tInstanceRecord* inst) const;
    bool hasOnFrameUpdateScript(tInstanceRecord* inst);
    void doOnFocusScript(tInstanceRecord* inst);
    void doOnLoseFocusScript(tInstanceRecord* inst);
    void doOnInitScript(tInstanceRecord* inst);
    void doOnExpireScript(tInstanceRecord* inst);
    void doOnFrameUpdateScript(tInstanceRecord* inst);
    bool isFocusInstance(tInstanceRecord* inst) const;
    void upFocusScript(tInstanceRecord* inst);
    void downFocusScript(tInstanceRecord* inst);

    // What the scripts ask for (wscript/wscriptfunc.cpp).
    void gotoTask(unsigned int taskId);
    void advanceToTask(unsigned int taskId);
    void doProcessCmd(unsigned int processId, int cmd);
    int doMissionCmd(unsigned int missionId, int cmd, int being);
    int getCurrentTrick(int being, int cmd) const;
    int checkGate(tResourceID instId1, tResourceID instId2, tResourceID instId3);
    void updateMissionPoints(int points, int goal);
    void updateMissionCount(int count, int max);
    void updateMissionTicks(int ticks, int dir);
    void updateMissionHeight(int being, tInstanceRecord* inst);
    void updateMissionTrick(const tTrickNameDef& trickdef);
    void collectPool(unsigned int poolId, int size);
    void collect(int being, unsigned int poolId, tResourceID instId);
    int collectCount(unsigned int poolId);
    void collectInst(unsigned int poolId, tResourceID* instIds, int size);

    cWScriptMission* getCurrentMission();
    cWScriptMission* findMission(unsigned int missionId);

    // The local mission.
    void startLocalMission();
    bool previewLocalMission();
    void cancelPreviewLocalMission();
    void cancelLocalMission();
    void restartLocalMission();
    void quitLocalMission();
    void failActiveLocalMission();
    void processLocalMissionCmd();
    bool isLocalMissionActive() const;

    void writeToReplayFrame(cReplayFramePtr* data);
    void readFromReplayFrame(cReplayFramePtr* data);
    void writeReplayProcessList(const cProcessList& list, cReplayFramePtr* data);
    void readReplayProcessList(cProcessList& list, cReplayFramePtr* data);

    float getHeightCurr();
    void setTrickDef(const tTrickNameDef* trickdef) { TrickDef = trickdef; }
    bool isPointsEnabled() { return MissionPointsEnable; }
    int getNumPointsCurr() { return MissionPoints; }
    int getNumPointsGoal() { return MissionPointsGoal; }
    bool isCountEnabled() { return MissionCountEnable; }
    int getCountCurr() { return MissionCount; }
    int getCountMax() { return MissionCountMax; }
    bool isClockEnabled() { return MissionTicksEnable; }
    int getClockTicksCurr() { return MissionTicks; }
    int getClockDir() { return MissionTicksDir; }
    bool isHeightEnabled() { return MissionHeightEnable; }
    bool isTrickEnabled() { return MissionTrickEnable; }
    tTrickNameDef* getTrickCurr() { return &MissionTrick; }
    void setLocalMissionId(unsigned int missionId) { LocalMissionId = missionId; }
    unsigned int getLocalMissionId() const { return LocalMissionId; }
    static cWScriptMan* getTheWScriptMan() { return TheWScriptMan; }
    tInstanceRecord* getInst() { return Inst; }
    int getBeing() { return Being; }
    const tCollideInfo* getCollideInfo() { return CollideInfo; }
    const tIntersectInfo* getIntersectInfo() { return IntersectInfo; }
    void setInst(tInstanceRecord* inst) { Inst = inst; }
    luno_cLunoTable* getGlobalTable(int sectionId) { return GlobalTables[sectionId]; }
    cWScriptTask* getCurrentTask() { return CurrentTask; }
    void setCurrentTask(cWScriptTask* task) { CurrentTask = task; }
    cWScriptProcess* getCurrentProcess() { return CurrentProcess; }
    bool isMenuQueueReady() { return MissionMenuQueue.Current != MissionMenuQueue.Next; }
    void popMenuQueueEntry() { MissionMenuQueue.getNextEntry(); }
    tMissionMenuQueueEntry* getMenuQueueEntry() { return MissionMenuQueue.getEntry(); }
    void setBeing(int being) { Being = being; }

    static cWScriptMan* TheWScriptMan __asm__("cWScriptMan_TheWScriptMan");
};

CHECK_OFFSET(cWScriptMan, World, 0x28C);
CHECK_OFFSET(cWScriptMan, IdleList, 0x2B4);
CHECK_OFFSET(cWScriptMan, CollectPools, 0x2C0);
CHECK_OFFSET(cWScriptMan, GlobalTables, 0x3CC);
CHECK_SIZE(cWScriptMan, 0x498);
RETAIL_VTABLE_ALIAS("_vt$11cWScriptMan", "cWScriptMan_vtbl")

extern "C" void func_0030C8D8(int init, int prio);

#endif
