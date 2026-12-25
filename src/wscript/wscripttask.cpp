#include "common.h"
#include "wscript/wscriptcache.h"
#include "sound/ssxaudio.h"
#include "be/beintnewrace.h"
#include "wscript/wscriptprocess.h"
#include "wscript/wscriptman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "replay/bxreplayframe.h"
#include "luno/lunotable.h"
#include "replay/playbackman.h"
#include "bx/memnew.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
extern "C" void writeToReplayFrame__12cWScriptTaskP15cReplayFramePtr(cWScriptTask* a, cBxReplayFrame* obj);
extern "C" void readFromReplayFrame__12cWScriptTaskP15cReplayFramePtr(cWScriptTask* a, cBxReplayFrame* obj);
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", __12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Constructs an empty script task: g++ stores cWScriptTask_vtbl (vptr at +0x40); zeroes its state, id and scripts.
 *
 * Clears the three task scripts (+0x8..+0x13), the process (+0x3C), the id (+0x4) and the state (+0x0).
 * cWScriptProcess::cWScriptProcess builds its task array with it before cWScriptTask::initTask fills each task.
 */
cWScriptTask::cWScriptTask()
{
    MEM_fill(TaskScriptCode, 0, 0xC);
    Process = 0;
    TaskId = 0;
    State = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("wscript/wscripttask", initTask__12cWScriptTaskP15cWScriptProcessP16tWScriptTaskData);
#ifdef SKIP_ASM
// cWScriptProcess::getScriptCode returns the code as an int; this view of it returns the pointer
void* cWScriptProcess_getScriptCode_2(void* self, int id) __asm__("cWScriptProcess_getScriptCode__FPv");

/**
 * Initialises a world-script task from its task data, resolving the data's script ids to script code.
 *
 * Stores @p process, copies the task id (TaskId; cWScriptProcess::gotoTask finds tasks by it), and turns the data's
 * 3 + 10 script resource ids into code pointers with cWScriptMan_getScriptCode() through the process's manager
 * (cWScriptProcess_getScriptCode).
 *
 * @param process  the cWScriptProcess the task belongs to
 * @param data     the task's data record
 */
void cWScriptTask::initTask(cWScriptProcess* process, tWScriptTaskData* data)
{
    int i;
    int j;
    Process = process;
    TaskId = data->TaskId;
    for (i = 0; i < 3; i++) {
        TaskScriptCode[i] = (char*)cWScriptProcess_getScriptCode_2(Process, data->TaskScriptId[i]);
    }
    for (j = 0; j < 10; j++) {
        EventScriptCode[j] = (char*)cWScriptProcess_getScriptCode_2(Process, data->EventScriptId[j]);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", update__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs one frame of a world-script task: a started task (kTaskState_Start) becomes running (kTaskState_Update), and a
 * running task runs its update script (slot 5, taskUpdate).
 */
void cWScriptTask::update()
{
    switch (State) {
    case kTaskState_Init:
        break;
    case kTaskState_Start:
        State = kTaskState_Update;
        taskUpdate();
        break;
    case kTaskState_Update:
        taskUpdate();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", dispatchTaskEvent__12cWScriptTaskRC13tWScriptEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Passes a world-script event to a running task (kTaskState_Update) as the matching event virtual.
 *
 * Event types (eWScriptEventType) kWSEvent_Collide .. kWSEvent_Event3 call the virtuals eventOnCollide ..
 * eventOnEvent3 (slots 7-16): on collide, jump, land, trick, wipeout, reset, collect and event 1-3. For a trick the
 * event's data (+0x4) is put in the script manager's word +0x29C while the handler runs.
 *
 * @param vmsg  the event (On Tour const tWScriptEvent& event): type in the first halfword
 */
// Same event dispatch as cWScriptProcess::dispatchProcessEvent for a running (kTaskState_Update) sub-process.
void cWScriptTask::dispatchTaskEvent(const struct tWScriptEvent& vmsg)
{
    unsigned short* msg = (unsigned short*)&vmsg;
    if (State != kTaskState_Update) {
        return;
    }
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
        Process->Manager->TrickDef = (tTrickNameDef*)(msg + 2);
        eventOnTrick();
        Process->Manager->TrickDef = 0;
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
INCLUDE_ASM("wscript/wscripttask", eventOnCollide__12cWScriptTask);
#ifdef SKIP_ASM
extern "C" void runScriptCode1__11cWScriptManP12cWScriptTaski(void* man, void* proc, void* script);

/**
 * Runs the task's on-collide script (EventScriptCode[0], +0x14), when it has one, through the process's script
 * manager (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnCollide()
{
    void* script = EventScriptCode[0];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnJump__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-jump script (EventScriptCode[1], +0x18), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnJump()
{
    void* script = EventScriptCode[1];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnLand__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-land script (EventScriptCode[2], +0x1C), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnLand()
{
    void* script = EventScriptCode[2];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnTrick__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-trick script (EventScriptCode[3], +0x20), when it has one, through the process's script
 * manager (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnTrick()
{
    void* script = EventScriptCode[3];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnWipeout__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-wipeout script (EventScriptCode[4], +0x24), when it has one, through the process's script
 * manager (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnWipeout()
{
    void* script = EventScriptCode[4];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnReset__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-reset script (EventScriptCode[5], +0x28), when it has one, through the process's script
 * manager (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnReset()
{
    void* script = EventScriptCode[5];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnCollect__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's on-collect script (EventScriptCode[6], +0x2C), when it has one, through the process's script
 * manager (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnCollect()
{
    void* script = EventScriptCode[6];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnEvent1__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's event-1 script (EventScriptCode[7], +0x30), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnEvent1()
{
    void* script = EventScriptCode[7];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnEvent2__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's event-2 script (EventScriptCode[8], +0x34), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnEvent2()
{
    void* script = EventScriptCode[8];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", eventOnEvent3__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's event-3 script (EventScriptCode[9], +0x38), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::eventOnEvent3()
{
    void* script = EventScriptCode[9];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", taskStart__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Starts the task once: sets its state to kTaskState_Start and runs its start script (TaskScriptCode[0], +0x8) when it
 * has one.
 */
void cWScriptTask::taskStart()
{
    if (State != kTaskState_Start) {
        State = kTaskState_Start;
        void* script = TaskScriptCode[0];
        if (script != 0) {
            runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", taskUpdate__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Runs the task's update script (TaskScriptCode[1], +0xC), when it has one, through the process's script manager
 * (cWScriptMan::runScriptCode1, On Tour cWScriptMan::runScriptCode).
 */
void cWScriptTask::taskUpdate()
{
    void* script = TaskScriptCode[1];
    if (script != 0) {
        runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", taskEnd__12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Ends the task once: sets its state to kTaskState_End and runs its end script (TaskScriptCode[2], +0x10) when it has
 * one.
 */
void cWScriptTask::taskEnd()
{
    if (State != kTaskState_End) {
        State = kTaskState_End;
        void* script = TaskScriptCode[2];
        if (script != 0) {
            runScriptCode1__11cWScriptManP12cWScriptTaski(Process->Manager, this, script);
        }
    }
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", writeToReplayFrame__12cWScriptTaskP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Writes a script task's state word (+0x0, 4 bytes) to a replay frame through the frame's first virtual.
 *
 * cWScriptProcess::writeToReplayFrame calls it for each of a process's tasks.
 *
 * @param obj  the replay frame
 * @return the frame call's result
 */
void cWScriptTask::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)&State, 4);
}
#endif

//100%
INCLUDE_ASM("wscript/wscripttask", readFromReplayFrame__12cWScriptTaskP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Reads a script task's state word (+0x0, 4 bytes) back from a replay frame through the frame's second virtual.
 *
 * cWScriptProcess::readFromReplayFrame calls it for each of a process's tasks.
 *
 * @param obj  the replay frame
 * @return the frame call's result
 */
void cWScriptTask::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)&State, 4);
}
#endif
