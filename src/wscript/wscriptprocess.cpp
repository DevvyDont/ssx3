#include "common.h"
#include "wscript/wscriptcache.h"
#include "sound/ssxaudio.h"
#include "be/beintnewrace.h"
#include "wscript/wscriptprocess.h"
#include "wscript/wscriptman.h"
#include "world/world.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "replay/bxreplayframe.h"
#include "luno/lunotable.h"
#include "replay/playbackman.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_cWScriptProcess);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");


/**
 * Constructs a world-script process for a world section from its process definition: resolves its scripts and
 * creates its tasks.
 *
 * Stores the manager (+0x10), section (+0x24) and the definition's id (+0x20), resolves the
 * definition's 3 script IDs into +0x28 (start script at +0x28, completion script at +0x30) and 10 more into
 * +0x34 with cWScriptMan_getScriptCode(), then allocates its "WScriptTasks" (0x44 bytes each) at +0x14 and
 * initialises each from its task record (tWScriptTaskData) with cWScriptTask::initTask().
 *
 * The state (+0x0), the Next process link (+0x18, On Tour Next) and the local table (+0x1C) start at 0; the task
 * count (+0x4) and the current task index (+0x8; equal to the count while no task runs) get the task count.
 *
 * @param man  the owning cWScriptMan (On Tour manager)
 * @param sectionId  the world section the process belongs to
 * @param def  the 0x40-byte process definition from the world (On Tour tWScriptProcessData)
 */
cWScriptProcess::cWScriptProcess(cWScriptMan* man, int sectionId, const tWScriptProcessData* def)
{
    MEM_fill(ProcessScriptCode, 0, 0xC);
    SectionId = (unsigned int)sectionId;
    Manager = man;
    ProcessId = (unsigned int)((int)def->ProcessId);
    Local = 0;
    for (int i = 0; i < 3; i++)
        ProcessScriptCode[i] = (char*)Manager->getScriptCode(def->ProcessScriptId[i]);
    for (int j = 0; j < 10; j++)
        EventScriptCode[j] = (char*)Manager->getScriptCode(def->EventScriptId[j]);
    int n = def->NumTasks;
    NumTasks = n;
    cWScriptTask** tasks = &Tasks;
    *tasks = new ("WScriptTasks", 0x20000000, 0) cWScriptTask[n];
    tWScriptTaskData* taskData = def->TaskData;
    for (int k = 0; k < NumTasks; k++, taskData++)
        Tasks[k].initTask(this, taskData);
    State = 0;
    RunningTask = NumTasks;
    Next = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", _$_15cWScriptProcess);
#ifdef SKIP_ASM
/**
 * Destroys a world-script process with its tasks and local Luno table (then frees it when the destructor is called
 * to delete it).
 *
 * delete[] Tasks runs each task's virtual destructor from last to first (the count is the array cookie 0x10 bytes
 * before the array) and frees the block with cMemMan_free; the local Luno table is deleted.
 */
cWScriptProcess::~cWScriptProcess()
{
    delete[] Tasks;
    delete Local;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_update);
#ifdef SKIP_ASM
/**
 * Updates a running script process for one frame: its current task first, then the process itself.
 *
 * State kTaskState_Start becomes kTaskState_Update and falls through; in kTaskState_Update the running task (when
 * RunningTask is below NumTasks) gets its virtual update (cWScriptTask_update), and if the state is still
 * kTaskState_Update afterwards the process's virtual processUpdate runs. Other states do nothing. cWScriptMan_update
 * calls it for every active process.
 */
void cWScriptProcess::update()
{
    switch (State) {
    case kTaskState_Init:
        break;
    case kTaskState_Start:
        State = kTaskState_Update;
    case kTaskState_Update: {
        int st = State;
        if (st == kTaskState_Update) {
            if (RunningTask < NumTasks) {
                Tasks[RunningTask].update();
            }
            if (State == st) {
                processUpdate();
            }
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_dispatchProcessEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Dispatches a process event to the matching virtual handler of the process.
 *
 * The event's first halfword (an eWScriptEventType) picks the handler: kWSEvent_Collide .. kWSEvent_Event3 call the
 * virtuals eventOnCollide, OnJump, OnLand, OnTrick, OnWipeout, OnReset, OnCollect, OnEvent1, OnEvent2, OnEvent3
 * (vtable slots 7-16). For a trick (kWSEvent_Trick) the manager's (+0x10)
 * TrickDef (+0x29C) points at the event's data (+0x4) during the call and is cleared after. Other ids are ignored.
 * cWScriptMan_update calls it for events flagged 0x20000.
 *
 * @param vmsg  the event (id halfword at +0x0, data from +0x4)
 */
void cWScriptProcess::dispatchProcessEvent(const tWScriptEvent& vmsg)
{
    unsigned short* msg = (unsigned short*)&vmsg;
    switch (*msg) {
    case kWSEvent_Collide:
        eventOnCollide();
        break;
    case kWSEvent_Jump:
        eventOnJump();
        break;
    case kWSEvent_Land:
        eventOnLand();
        break;
    case kWSEvent_Trick:
        Manager->TrickDef = (tTrickNameDef*)(msg + 2);
        eventOnTrick();
        Manager->TrickDef = 0;
        break;
    case kWSEvent_Wipeout:
        eventOnWipeout();
        break;
    case kWSEvent_Reset:
        eventOnReset();
        break;
    case kWSEvent_Collect:
        eventOnCollect();
        break;
    case kWSEvent_Event1:
        eventOnEvent1();
        break;
    case kWSEvent_Event2:
        eventOnEvent2();
        break;
    case kWSEvent_Event3:
        eventOnEvent3();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_getRunningTaskId);
#ifdef SKIP_ASM
/**
 * Returns the id of the task the world-script process is running.
 *
 * Reads the id word (+0x4) of the current task when the current index (+0x8) is below the task count (+0x4); the tasks
 * are 0x44-byte cWScriptTask records at +0x14.
 *
 * @return the task id, or 0xFFFFFFFF when no task is running
 */
unsigned int cWScriptProcess::getRunningTaskId() const
{
    int i = RunningTask;
    if (i < NumTasks) {
        return Tasks[i].TaskId;
    }
    return 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_dispatchTaskEvent);
#ifdef SKIP_ASM
/**
 * Passes a task event to the process's current task (RunningTask) through its virtual slot 3
 * (cWScriptTask_dispatchTaskEvent), if the index is below the task count (NumTasks).
 *
 * cWScriptMan_update calls it for events flagged 0x10000.
 *
 * @param event  the event (its address)
 */
void cWScriptProcess::dispatchTaskEvent(const tWScriptEvent& event)
{
    int i = RunningTask;
    if (i < NumTasks) {
        Tasks[i].dispatchTaskEvent(event);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnCollide);
#ifdef SKIP_ASM
extern "C" void cWScriptMan_runScriptCode(void* man, void* proc, void* script);

/**
 * Runs the world script process's on-collide script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x34, unless that is
 * null.
 */
void cWScriptProcess::eventOnCollide()
{
    void* script = EventScriptCode[0];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnJump);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-jump script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x38, unless that is
 * null.
 */
void cWScriptProcess::eventOnJump()
{
    void* script = EventScriptCode[1];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnLand);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-land script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x3C, unless that is
 * null.
 */
void cWScriptProcess::eventOnLand()
{
    void* script = EventScriptCode[2];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnTrick);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-trick script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x40, unless that is
 * null.
 */
void cWScriptProcess::eventOnTrick()
{
    void* script = EventScriptCode[3];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnWipeout);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-wipeout script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x44, unless that is
 * null.
 */
void cWScriptProcess::eventOnWipeout()
{
    void* script = EventScriptCode[4];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnReset);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-reset script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x48, unless that is
 * null.
 */
void cWScriptProcess::eventOnReset()
{
    void* script = EventScriptCode[5];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnCollect);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-collect script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x4C, unless that is
 * null.
 */
void cWScriptProcess::eventOnCollect()
{
    void* script = EventScriptCode[6];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnEvent1);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-event 1 script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x50, unless that is
 * null.
 */
void cWScriptProcess::eventOnEvent1()
{
    void* script = EventScriptCode[7];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnEvent2);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-event 2 script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x54, unless that is
 * null.
 */
void cWScriptProcess::eventOnEvent2()
{
    void* script = EventScriptCode[8];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_eventOnEvent3);
#ifdef SKIP_ASM
/**
 * Runs the world script process's on-event 3 script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x58, unless that is
 * null.
 */
void cWScriptProcess::eventOnEvent3()
{
    void* script = EventScriptCode[9];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_processStart);
#ifdef SKIP_ASM
/**
 * Starts a world-script process: gives it a fresh local table, runs its start script and starts its first task.
 *
 * Destroys any old luno table at +0x1C and creates a new 8-entry one ("ProcessLocalTable"), sets the state to 1
 * and the current task to 0, runs the script at +0x28 if there is one (cWScriptMan_runScriptCode), and moves the
 * process onto the manager's running list (cWScriptMan::processStart). If there are tasks, it calls the first
 * task's virtual slot 4, which marks a task active and runs its script at +0x8.
 */
void cWScriptProcess::processStart()
{
    delete Local;
    Local = new ("ProcessLocalTable", 0x20000000, 0) luno_cLunoTable(8);
    State = 1;
    RunningTask = 0;
    if (((void*)ProcessScriptCode[0]) != 0) {
        cWScriptMan_runScriptCode(((void*)Manager), this, ((void*)ProcessScriptCode[0]));
    }
    Manager->processStart(this);
    if (RunningTask < NumTasks) {
        Tasks[RunningTask].taskStart();
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_processUpdate);
#ifdef SKIP_ASM
/**
 * Runs the world script process's per-frame update script.
 *
 * Calls cWScriptMan_runScriptCode with the manager (+0x10), this process and the script code at +0x2C, unless that is
 * null.
 */
void cWScriptProcess::processUpdate()
{
    void* script = ProcessScriptCode[1];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_processEnd);
#ifdef SKIP_ASM
extern "C" void cWScriptProcess_end(cWScriptProcess* self);

/**
 * Runs the world script process's end script and ends the process.
 *
 * Sets the state (+0x0) to 3, runs the script code at +0x30 through cWScriptMan_runScriptCode when there is one and
 * calls cWScriptProcess_end.
 */
void cWScriptProcess::processEnd()
{
    State = kTaskState_End;
    void* script = ProcessScriptCode[2];
    if (script != 0) {
        cWScriptMan_runScriptCode(Manager, this, script);
    }
    end();
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_end);
#ifdef SKIP_ASM
/**
 * Ends a world-script process: marks it ended, takes it off the running list and deletes its local table.
 *
 * Sets the state to 3 and calls cWScriptMan::processEnd(), which moves the process from the manager's running
 * list (+0x2B8) back to the list at +0x2B4 if it is there. Then destroys the luno table at +0x1C and clears the
 * pointer.
 */
void cWScriptProcess::end()
{
    State = kTaskState_End;
    Manager->processEnd(this);
    delete Local;
    Local = 0;
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_processComplete);
#ifdef SKIP_ASM
/**
 * Completes a world-script process if its manager still has it on the running list.
 *
 * cWScriptMan_isProcessActive() looks for a process with the same id (+0x20) on the running list; when there is one,
 * this calls its virtual processEnd, which for cWScriptProcess (cWScriptProcess_processEnd) sets the state to 3, runs
 * the script at +0x30 and calls cWScriptProcess_end(). The task stepper cWScriptProcess_endTask calls it after the last
 * task.
 */
void cWScriptProcess::processComplete()
{
    if (Manager->isProcessActive(this) != 0) {
        processEnd();
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_endTask);
#ifdef SKIP_ASM
/**
 * Ends the process's current task and moves on to the next.
 *
 * Does nothing once the process has ended (kTaskState_End). Otherwise ends the running task (its virtual taskEnd);
 * if another task follows it becomes the running task and gets its virtual taskStart, else the process's own virtual
 * processComplete runs.
 */
void cWScriptProcess::endTask()
{
    if (State == kTaskState_End) {
        return;
    }
    Tasks[RunningTask].taskEnd();
    int next = RunningTask + 1;
    if (next < NumTasks) {
        RunningTask = next;
        cWScriptTask* nextTask = &Tasks[next];
        nextTask->taskStart();
    } else {
        processComplete();
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_gotoTask);
#ifdef SKIP_ASM
/**
 * Jumps a script process to the task with id @p id: aborts the current task and starts that one.
 *
 * Finds the first of the task count (+0x4) tasks whose id (+0x4) is @p id; marks the current task (index +0x8, when
 * valid) aborted (state 3), makes the found task current and calls its virtual slot 4 (cWScriptTask_taskStart). An
 * unknown id does nothing (On Tour asserts instead). cWScriptMan_gotoTask calls it on the manager's current process.
 *
 * @param id  the task id to go to
 */
void cWScriptProcess::gotoTask(unsigned int id)
{
    int i;
    for (i = 0; i < NumTasks; i++) {
        if (Tasks[i].TaskId == id) {
            if (RunningTask < NumTasks) {
                Tasks[RunningTask].State = 3;
            }
            RunningTask = i;
            Tasks[i].taskStart();
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_advanceToTask);
#ifdef SKIP_ASM
/**
 * Advances a script process to the task with id @p id: ends the current task and starts that one.
 *
 * Like cWScriptProcess_gotoTask, but the current task (index +0x8, when valid) is ended normally through its virtual
 * slot 6 (cWScriptTask_taskEnd) instead of being aborted; the found task becomes current and gets slot 4
 * (cWScriptTask_taskStart). An unknown id does nothing. cWScriptMan_advanceToTask calls it on the manager's current
 * process.
 *
 * @param id  the task id to advance to
 */
void cWScriptProcess::advanceToTask(unsigned int id)
{
    int i;
    for (i = 0; i < NumTasks; i++) {
        if (Tasks[i].TaskId == id) {
            if (RunningTask < NumTasks) {
                Tasks[RunningTask].taskEnd();
            }
            RunningTask = i;
            Tasks[i].taskStart();
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_getScriptCode__FPv);
#ifdef SKIP_ASM
/**
 * Returns the script code for a resource id: cWScriptMan_getScriptCode on the process's manager (+0x10).
 *
 * @param id  the script's resource ID; -1 means none
 * @return the code, or 0 when the id is invalid
 */
int cWScriptProcess::getScriptCode(int id) const
{
    return Manager->getScriptCode(id);
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_writeToReplayFrame);
#ifdef SKIP_ASM
class cWScriptTask_writeToReplayFrame_cObj;
extern "C" void cWScriptTask_writeToReplayFrame(cWScriptTask* a, cBxReplayFrame* obj);
extern "C" int cWScriptCache_getScriptBase(void* map, int id);

/**
 * Writes a script process's state to a replay frame.
 *
 * Writes the first 0x10 bytes (state, task count, current task index, +0xC) with the frame's first virtual, gets the
 * section's script base with cWScriptCache_getScriptBase (cWorld_m_pTheWorld's cache, section +0x24), writes whether
 * the process has a local table (+0x1C) and, if so, the table with luno_cLunoTable_writeToReplayFrame against that
 * base, then each task with cWScriptTask_writeToReplayFrame. cWScriptMan_writeReplayProcessList calls it for each
 * process in a list.
 *
 * @param stream  the replay frame
 */
void cWScriptProcess::writeToReplayFrame(cReplayFramePtr* stream)
{
    stream->write((const char*)&State, 0x10);
    int x = cWScriptCache_getScriptBase(cWorld_m_pTheWorld->m_pWScriptCache, (int)SectionId);
    int has = Local != 0;
    stream->write((const char*)&has, 4);
    if (has) {
        Local->writeToReplayFrame(stream, x);
    }
    int i;
    for (i = 0; i < NumTasks; i++) {
        Tasks[i].writeToReplayFrame(stream);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscriptprocess", cWScriptProcess_readFromReplayFrame);
#ifdef SKIP_ASM
class cWScriptTask_readFromReplayFrame_cObj;
extern "C" void cWScriptTask_readFromReplayFrame(cWScriptTask* a, cBxReplayFrame* obj);

/**
 * Reads a script process's state back from a replay frame (the reverse of cWScriptProcess_writeToReplayFrame).
 *
 * Reads the first 0x10 bytes with the frame's second virtual, gets the section's script base, destroys any local
 * table (+0x1C, delete) and clears it, reads the has-table flag and, if set, allocates a new 4-byte
 * "ProcessLocalTable" cLunoTable (constructed with 8) and fills it with luno_cLunoTable_readFromReplayFrame, then
 * reads each task with cWScriptTask_readFromReplayFrame. cWScriptMan_readReplayProcessList calls it for each process in
 * a list.
 *
 * @param stream  the replay frame
 */
void cWScriptProcess::readFromReplayFrame(cReplayFramePtr* stream)
{
    stream->read((char*)&State, 0x10);
    int x = cWScriptCache_getScriptBase(cWorld_m_pTheWorld->m_pWScriptCache, (int)SectionId);
    delete Local;
    Local = 0;
    int has;
    stream->read((char*)&has, 4);
    if (has) {
        luno_cLunoTable* localTable = new ("ProcessLocalTable", 0x20000000, 0) luno_cLunoTable(8);
        Local = localTable;
        localTable->readFromReplayFrame(stream, x);
    }
    int i;
    for (i = 0; i < NumTasks; i++) {
        Tasks[i].readFromReplayFrame(stream);
    }
}
#endif
