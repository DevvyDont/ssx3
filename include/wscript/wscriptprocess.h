#ifndef WSCRIPT_WSCRIPTPROCESS_H
#define WSCRIPT_WSCRIPTPROCESS_H
#pragma interface

// cWScriptProcess / cWScriptTask: a world-script process and its tasks. cWScriptMan::addProcess allocates a process
// (cMemMan_alloc(0x60, "WScriptProcess")) from a world section's process definition; the constructor resolves its
// 3 process scripts (start, update, end) and 10 event scripts and builds its "WScriptTasks" array (0x44 each), whose
// tasks have the same script slots. The manager runs one task of a process at a time (RunningTask) and dispatches
// the rider events (collide, jump, land, trick, wipeout, reset, collect, three custom events) to the process and to
// its running task. Methods in wscript/wscriptprocess and wscript/wscriptman.
//
// Real C++ classes (`#pragma interface`: no unit emits their vtables; the equates bind g++'s names, the preview's
// _vt$12cWScriptTask / _vt$15cWScriptProcess, to the retail tables). Member names are EA's, from SSX On Tour's PSP
// DWARF: cWScriptProcess derives from cWScriptProcessState (0x00-0x0F) and cWScriptTask from cWScriptTaskState
// (0x00); those state members are written out inline. Placed by:
//   [R] the retail constructors cWScriptProcess::cWScriptProcess / cWScriptTask::cWScriptTask and initTask;
//   [U] how retail code uses the field (every access through `this` in the methods falls on a member start);
//   [O] On Tour's member order; sizes 0x60 and 0x44 on both sides.
// The vtable pointers are g++ 2.95's, after the members.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"
#include "bx/memory.h"
#include "world/resourceid.h"

struct cWScriptMan;
struct cWScriptProcess;
struct tWScriptTaskData;            // wscript/wscriptcache.h
struct cReplayFramePtr;
namespace luno { class cLunoTable; }    // luno/lunotable.h
typedef luno::cLunoTable luno_cLunoTable;

// A task's or a process's run state (cWScriptTask::State, cWScriptProcess::State): [O] enum tTaskState, names and
// values (cWScriptTaskState::State; On Tour's cWScriptProcessState::State is a plain int). [U] retail uses them the
// same way for both: taskStart / taskEnd set 1 / 3 once, cWScriptTask::update and cWScriptProcess::update turn 1 into 2
// and run the update script in 2, dispatchTaskEvent only passes events to a task in 2, and cWScriptProcess::endTask,
// missionRestart and missionFail test 3 and 2.
enum tTaskState {
    kTaskState_Init = 0,
    kTaskState_Start = 1,
    kTaskState_Update = 2,
    kTaskState_End = 3
};

struct cWScriptTask {
    // cWScriptTaskState
    int State;                         // 0x00 [O] tTaskState; [U] taskEnd, abortTask, dispatchTaskEvent
    // cWScriptTask
    unsigned int TaskId;               // 0x04 [O]; [R] initTask; [U] getTaskId
    const char* TaskScriptCode[3];           // 0x08 [O]; [U] taskStart, taskUpdate, taskEnd
    const char* EventScriptCode[10];         // 0x14 [O]; [U] eventOnCollide (0x14) ... eventOnEvent3
                                       //      (0x38)
    cWScriptProcess* Process;          // 0x3C [O]; [R] initTask; [U] the event handlers
    // 0x40: the vptr (g++ 2.95 puts it after the data). [R] cWScriptTask_vtbl's 16 slots in this order, all
    // cWScriptTask_* (On Tour's methods of the same names). Defined as extern "C" functions, except the destructor.
    cWScriptTask();
    // [R] cWScriptProcess's destructor frees its task array (delete[], array cookie 0x10 before it) with cMemMan_free.
    static void operator delete[](void* p) { cMemMan_free(p); }
    virtual ~cWScriptTask();             // 1; g++'s own symbol _$_12cWScriptTask (the retail label renamed)
    virtual void update();                                          // 2
    virtual void dispatchTaskEvent(const struct tWScriptEvent& event); // 3
    virtual void taskStart();                                      // 4
    virtual void taskUpdate();                                     // 5
    virtual void taskEnd();                                        // 6
    virtual void eventOnCollide();                                 // 7
    virtual void eventOnJump();                                    // 8
    virtual void eventOnLand();                                    // 9
    virtual void eventOnTrick();                                   // 10
    virtual void eventOnWipeout();                                 // 11
    virtual void eventOnReset();                                   // 12
    virtual void eventOnCollect();                                 // 13
    virtual void eventOnEvent1();                                  // 14
    virtual void eventOnEvent2();                                  // 15
    virtual void eventOnEvent3();                                  // 16

    luno_cLunoTable* getLocalTable();
    void initTask(cWScriptProcess* process, tWScriptTaskData* data);
    unsigned int getTaskId() const { return TaskId; }
    void abortTask() { State = kTaskState_End; }
    void writeToReplayFrame(cReplayFramePtr* obj);
    void readFromReplayFrame(cReplayFramePtr* obj);
};

CHECK_OFFSET(cWScriptTask, TaskId, 0x04);
CHECK_OFFSET(cWScriptTask, EventScriptCode, 0x14);
CHECK_OFFSET(cWScriptTask, Process, 0x3C);
CHECK_SIZE(cWScriptTask, 0x44);
RETAIL_VTABLE_ALIAS("_vt$12cWScriptTask", "cWScriptTask_vtbl")

struct cBxReplayFrame;
struct tTrickNameDef;
struct tWScriptEvent;
struct tWScriptProcessData;

struct cWScriptProcess {
    // cWScriptProcessState
    int State;                         // 0x00 [O]; [R] ctor = 0; [U] clearState, end, endTask
    int NumTasks;                      // 0x04 [O]; [R] ctor = the definition's task count
    int RunningTask;                   // 0x08 [O]; [R] ctor = NumTasks (no task running); [U] advanceToTask
    unsigned int StateSectionId;       // 0x0C [O] cWScriptProcessState::SectionId (renamed here: the flat layout
                                       //      also has cWScriptProcess::SectionId); no retail method touches it
    // cWScriptProcess
    cWScriptMan* Manager;              // 0x10 [O]; [R] ctor
    cWScriptTask* Tasks;               // 0x14 [O]; [R] ctor's "WScriptTasks" array; [U] the destructor frees it
    cWScriptProcess* Next;             // 0x18 [O]; [R] ctor = 0; [U] getNext, setNext (cProcessList links)
    luno_cLunoTable* Local;            // 0x1C [O]; [R] ctor = 0; [U] getLocal, the destructor
    unsigned int ProcessId;            // 0x20 [O]; [R] ctor = the definition's id; [U] getProcessId
    unsigned int SectionId;            // 0x24 [O]; [R] ctor; [U] getSectionId, readFromReplayFrame
    const char* ProcessScriptCode[3];        // 0x28 [O]; [U] processStart, processUpdate, processEnd
    const char* EventScriptCode[10];         // 0x34 [O]; [U] eventOnCollide (0x34) ... eventOnEvent3
                                       //      (0x58)
    // 0x5C: the vptr (g++ 2.95 puts it after the data). [R] cWScriptProcess_vtbl's 16 slots in this order (the
    // ctor stores it; cWScriptMission_vtbl extends it).

    // Methods bound to their retail symbols by asm labels; the virtuals in cWScriptProcess_vtbl's slot order.
    cWScriptProcess(cWScriptMan* manager, int sectionId, const tWScriptProcessData* data);
    virtual ~cWScriptProcess();                                              // 1 (_$_15cWScriptProcess)
    virtual void processComplete();  // 2
    virtual int isMission() const;          // 3
    virtual void processStart();        // 4
    virtual void processUpdate();      // 5
    virtual void processEnd();            // 6
    virtual void eventOnCollide();    // 7
    virtual void eventOnJump();          // 8
    virtual void eventOnLand();          // 9
    virtual void eventOnTrick();        // 10
    virtual void eventOnWipeout();    // 11
    virtual void eventOnReset();        // 12
    virtual void eventOnCollect();    // 13
    virtual void eventOnEvent1();      // 14
    virtual void eventOnEvent2();      // 15
    virtual void eventOnEvent3();      // 16
    void update();
    void endTask();
    void clearState() { State = kTaskState_Init; }
    cWScriptProcess* getNext() const { return Next; }
    void setNext(cWScriptProcess* nextProcess) { Next = nextProcess; }
    unsigned int getSectionId() { return SectionId; }
    void setTrickDef(const tTrickNameDef* trickdef);
    luno_cLunoTable* getLocalTable() const { return Local; }
    unsigned int getProcessId() const { return ProcessId; }
    void runScriptCode(cWScriptProcess* process, const char* data);
    void runScriptCode(cWScriptTask* task, const char* data);
    void dispatchProcessEvent(const tWScriptEvent& vmsg);
    unsigned int getRunningTaskId() const;
    void dispatchTaskEvent(const tWScriptEvent& event);
    void gotoTask(unsigned int id);
    void advanceToTask(unsigned int id);
    const char* getScriptCode(tResourceID scriptId) const;
    void writeToReplayFrame(cReplayFramePtr* stream);
    void readFromReplayFrame(cReplayFramePtr* stream);
    bool isProcessEvent(unsigned int eventId) { return eventId < 10; }
    void end();
};

CHECK_OFFSET(cWScriptProcess, StateSectionId, 0x0C);
CHECK_OFFSET(cWScriptProcess, Manager, 0x10);
CHECK_OFFSET(cWScriptProcess, SectionId, 0x24);
CHECK_OFFSET(cWScriptProcess, ProcessScriptCode, 0x28);
CHECK_OFFSET(cWScriptProcess, EventScriptCode, 0x34);
CHECK_SIZE(cWScriptProcess, 0x60);
RETAIL_VTABLE_ALIAS("_vt$15cWScriptProcess", "cWScriptProcess_vtbl")

#endif
