#include "common.h"
#include "world/instancerecord.h"
#include "luno/lunovar.h"
#include "luno/lunotable.h"
#include "sound/ssxaudio.h"
#include "wscript/wscriptmission.h"
#include "replay/frameptr.h"
#include "wscript/wscriptprocess.h"
#include "wscript/wscriptman.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "object/instancenode.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "be/beintmission.h"
#include "replay/playbackman.h"
#include "bx/memnew.h"
#include "bx/memory.h"

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030C8D8);
#ifdef SKIP_ASM
struct sColour_C8D8 {
    float a, b, c, d;
};

struct sKey_C8D8 {
    unsigned int idx : 8;
    unsigned int id : 24;
    int pad;
};

struct sPair_C8D8 {
    int a;
    int b;
};

CFM_SAV_DECLARE(wscript)
extern sColour_C8D8 D_004FC400;
extern sColour_C8D8 D_004FC410;
extern sPair_C8D8 kNullNameField_wscript;
extern sKey_C8D8 D_004A58C8;
WPR_DECLARE(wscript)

static inline void Key_C8D8(sKey_C8D8* p, int i)
{
    p->idx = i;
    p->id = i;
}

static inline void Pair_C8D8(sPair_C8D8* p)
{
    p->b = 0;
    p->a = 0;
}


/**
 * Builds wscriptman.cpp's static constants (this unit's g++ static initialisation routine).
 *
 * Acts only when @p init is nonzero and @p prio is DEFAULT_INIT_PRIORITY; there is no destruction branch. Fills the 56
 * four-float constants cfm_sav_* (the same values every unit's static initialiser starts with, as in
 * path/pathsys), gives the key D_004A58C8 -1 in both its 8-bit index and 24-bit id fields, zeroes the two-word
 * kNullNameField_wscript, numbers the 14 keys kWPR_* from 0 to 13 (index and id alike), then sets the unit's own
 * two constants D_004FC400 = (1, 0.2, 0.2, 0.7) and D_004FC410 = (0.5, 0.9, 0.9, 0.9). func_0030D498 runs it with (1,
 * DEFAULT_INIT_PRIORITY).
 *
 * @param init  nonzero to build the constants
 * @param prio  initialisation priority; nothing happens unless it is DEFAULT_INIT_PRIORITY
 */
// Static initialisation of the colour tables and colour keys.
extern "C" void func_0030C8D8(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY && init) {
        CFM_SAV_CONSTRUCT(wscript);
        Key_C8D8(&D_004A58C8, -1);
        Pair_C8D8(&kNullNameField_wscript);
        WPR_CONSTRUCT(wscript);
        D_004FC400.a = 1.0f;
        D_004FC400.b = 0.2f;
        D_004FC400.c = 0.2f;
        D_004FC400.d = 0.7f;
        D_004FC410.a = 0.5f;
        D_004FC410.b = 0.9f;
        D_004FC410.c = 0.9f;
        D_004FC410.d = 0.9f;
    }
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030D238);
#ifdef SKIP_ASM
/**
 * Stores @p firstWord in the first word of @p dest and @p secondWord in the second.
 *
 * An out-of-line inline method emitted after this unit's static initialiser; nothing in the build calls it.
 *
 * @param dest  the two-word object to fill
 * @param firstWord  value for the word at +0x0
 * @param secondWord  value for the word at +0x4
 */
extern "C" void func_0030D238(void* dest, int firstWord, int secondWord)
{
    int* words = (int*)dest;
    words[0] = firstWord;
    words[1] = secondWord;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030D248);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged.
 *
 * One of three identical out-of-line copies here (func_0030D248, func_0030D250, func_0030D258), the shape of an
 * empty inline constructor that returns this; nothing in the build calls it.
 *
 * @param value  the value to return
 * @return @p value
 */
extern "C" int func_0030D248(int value) {
    return value;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030D250);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged.
 *
 * Identical to func_0030D248 and func_0030D258 (the shape of an empty inline constructor that returns this); nothing in
 * the build calls it.
 *
 * @param value  the value to return
 * @return @p value
 */
extern "C" int func_0030D250(int value) {
    return value;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030D258);
#ifdef SKIP_ASM
/**
 * Returns @p value unchanged.
 *
 * Identical to func_0030D248 and func_0030D250 (the shape of an empty inline constructor that returns this); nothing in
 * the build calls it.
 *
 * @param value  the value to return
 * @return @p value
 */
extern "C" int func_0030D258(int value) {
    return value;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_setTrickDef);
#ifdef SKIP_ASM
/**
 * Sets the script manager's current trick definition (On Tour TrickDef, +0x29C) to @p trickDef.
 *
 * Out-of-line copy of an inline accessor; cWScriptProcess_dispatchProcessEvent writes the same field directly around a
 * trick event, and cWScriptMan_getCurrentTrick reads the trick's fields through it.
 *
 * @param trickDef  the trick definition (a pointer passed as an int), or 0 to clear it
 */
void cWScriptMan::setTrickDef(tTrickNameDef* trickDef)
{
    TrickDef = trickDef;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isPointsEnabled);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission-points enable flag (On Tour MissionPointsEnable, +0x4).
 *
 * cWScriptMan_update clears the flag every frame.
 *
 * @return the flag word, nonzero when the points display is enabled
 */
int cWScriptMan::isPointsEnabled()
{
    return (MissionPointsEnable);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getNumPointsCurr);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current mission points (On Tour MissionPoints, +0x8).
 *
 * @return the points
 */
int cWScriptMan::getNumPointsCurr()
{
    return (MissionPoints);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getNumPointsGoal);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission points goal (On Tour MissionPointsGoal, +0xC).
 *
 * @return the points goal
 */
int cWScriptMan::getNumPointsGoal()
{
    return (MissionPointsGoal);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isCountEnabled);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission-count enable flag (On Tour MissionCountEnable, +0x10).
 *
 * cWScriptMan_update clears the flag every frame.
 *
 * @return the flag word, nonzero when the count display is enabled
 */
int cWScriptMan::isCountEnabled()
{
    return (MissionCountEnable);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getCountCurr);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current mission count (On Tour MissionCount, +0x14).
 *
 * @return the count
 */
int cWScriptMan::getCountCurr()
{
    return (MissionCount);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getCountMax);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission count maximum (On Tour MissionCountMax, +0x18).
 *
 * @return the maximum count
 */
int cWScriptMan::getCountMax()
{
    return (MissionCountMax);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isClockEnabled);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission-clock enable flag (On Tour MissionTicksEnable, +0x1C).
 *
 * cWScriptMan_update clears the flag every frame.
 *
 * @return the flag word, nonzero when the clock display is enabled
 */
int cWScriptMan::isClockEnabled()
{
    return (MissionTicksEnable);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getClockTicksCurr);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current mission clock in ticks (On Tour MissionTicks, +0x20).
 *
 * @return the tick count
 */
int cWScriptMan::getClockTicksCurr()
{
    return (MissionTicks);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getClockDir);
#ifdef SKIP_ASM
/**
 * Returns the direction of the script manager's mission clock (On Tour MissionTicksDir, +0x24).
 *
 * @return the clock direction word
 */
int cWScriptMan::getClockDir()
{
    return (MissionTicksDir);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isHeightEnabled);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission-height enable flag (On Tour MissionHeightEnable, +0x28).
 *
 * cWScriptMan_update clears the flag every frame.
 *
 * @return the flag word, nonzero when the height display is enabled
 */
int cWScriptMan::isHeightEnabled()
{
    return (MissionHeightEnable);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isTrickEnabled);
#ifdef SKIP_ASM
/**
 * Returns the script manager's mission-trick enable flag (On Tour MissionTrickEnable, +0x34).
 *
 * cWScriptMan_update clears the flag every frame.
 *
 * @return the flag word, nonzero when the trick display is enabled
 */
int cWScriptMan::isTrickEnabled()
{
    return (MissionTrickEnable);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getTrickCurr);
#ifdef SKIP_ASM
/**
 * Returns the address of the script manager's mission trick record (On Tour MissionTrick, +0x38).
 *
 * @param wscriptMan  the script manager
 * @return @p wscriptMan + 0x38
 */
extern "C" int cWScriptMan_getTrickCurr(int wscriptMan) {
    return wscriptMan + 0x38;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_setLocalMissionId);
#ifdef SKIP_ASM
/**
 * Sets the script manager's local mission id (On Tour LocalMissionId, +0x2A0) to @p missionId.
 *
 * @param missionId  the mission id to store
 */
void cWScriptMan::setLocalMissionId(unsigned int missionId)
{
    LocalMissionId = missionId;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getLocalMissionId);
#ifdef SKIP_ASM
/**
 * Returns the script manager's local mission id (On Tour LocalMissionId, +0x2A0).
 *
 * @return the mission id
 */
int cWScriptMan::getLocalMissionId() const
{
    return ((int)LocalMissionId);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getTheWScriptMan);
#ifdef SKIP_ASM
extern int cWScriptMan_TheWScriptMan;

/**
 * Returns the world script manager singleton, cWScriptMan_TheWScriptMan.
 *
 * Out-of-line copy of an inline accessor that other units inline (seg/seg_1FBE38).
 *
 * @return the manager
 */
int cWScriptMan::getTheWScriptMan() {
    return cWScriptMan_TheWScriptMan;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getInst);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current instance record (On Tour Inst, +0x290).
 *
 * cWScriptMan_update sets it to the instance an event refers to while the event is dispatched.
 *
 * @return the instance record, or 0
 */
tInstanceRecord* cWScriptMan::getInst()
{
    return Inst;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getBeing);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current being (On Tour Being, +0x0), the index of the rider scripts act on.
 *
 * @return the being index
 */
int cWScriptMan::getBeing()
{
    return Being;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getCollideInfo);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current collision info (On Tour CollideInfo, +0x294).
 *
 * @return the collision info pointer
 */
tCollideInfo* cWScriptMan::getCollideInfo()
{
    return CollideInfo;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getIntersectInfo);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current intersection info (On Tour IntersectInfo, +0x298).
 *
 * @return the intersection info pointer
 */
tIntersectInfo* cWScriptMan::getIntersectInfo()
{
    return IntersectInfo;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_setInst);
#ifdef SKIP_ASM
/**
 * Sets the script manager's current instance record (On Tour Inst, +0x290) to @p inst.
 *
 * @param inst  the instance record (passed as an int), or 0
 */
void cWScriptMan::setInst(tInstanceRecord* inst)
{
    Inst = inst;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getGlobalTable);
#ifdef SKIP_ASM
/**
 * Returns the global Luno table of world section @p sectionId (GlobalTables).
 *
 * cWScriptMan_allocateGlobalTable allocates these tables; no bounds check.
 *
 * @param sectionId  the world section index
 * @return the section's cLunoTable, or 0 when none was allocated
 */
luno_cLunoTable* cWScriptMan::getGlobalTable(int sectionId)
{
    return GlobalTables[sectionId];
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getCurrentTask);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current task (On Tour CurrentTask, +0x2A8).
 *
 * @return the task, or 0
 */
cWScriptTask* cWScriptMan::getCurrentTask()
{
    return CurrentTask;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_setCurrentTask);
#ifdef SKIP_ASM
/**
 * Sets the script manager's current task (On Tour CurrentTask, +0x2A8) to @p task.
 *
 * @param task  the task (passed as an int), or 0
 */
void cWScriptMan::setCurrentTask(cWScriptTask* task)
{
    CurrentTask = task;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getCurrentProcess);
#ifdef SKIP_ASM
/**
 * Returns the script manager's current process (On Tour CurrentProcess, +0x2A4).
 *
 * cWScriptMan_update sets it to each active process while that process handles an event or updates.
 *
 * @return the process, or 0
 */
cWScriptProcess* cWScriptMan::getCurrentProcess()
{
    return CurrentProcess;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_isMenuQueueReady);
#ifdef SKIP_ASM
/**
 * Returns whether the script manager's mission menu queue (+0x1C4, On Tour MissionMenuQueue) holds an entry.
 *
 * Compares the queue's two indices (+0x1C4 and +0x1C8; On Tour Current and Next), as tMissionMenuQueue's isReady
 * does. ssxappdtor inlines the same test.
 *
 * @return true when they differ
 */
bool cWScriptMan::isMenuQueueReady()
{
    return (MissionMenuQueue.Current) != MissionMenuQueue.Next;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_popMenuQueueEntry);
#ifdef SKIP_ASM
/**
 * Pops the next entry from the script manager's mission menu queue (+0x1C4) with tMissionMenuQueue_getNextEntry.
 *
 * The callee's result (the entry) is left as this function's result, though the C here declares none.
 */
void cWScriptMan::popMenuQueueEntry()
{
    MissionMenuQueue.getNextEntry();
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_getMenuQueueEntry);
#ifdef SKIP_ASM
/**
 * Returns the current entry of the script manager's mission menu queue (+0x1C4) via tMissionMenuQueue_getEntry.
 *
 * The callee's result (the entry) is left as this function's result, though the C here declares none.
 */
void cWScriptMan::getMenuQueueEntry()
{
    MissionMenuQueue.getEntry();
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMan_setBeing);
#ifdef SKIP_ASM
/**
 * Sets the script manager's current being (On Tour Being, +0x0) to @p being.
 *
 * @param being  the being (rider) index
 */
void cWScriptMan::setBeing(int being)
{
    Being = being;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_isProcessEvent);
#ifdef SKIP_ASM
/**
 * Returns whether @p eventId is one of the 10 process event ids (0-9, unsigned compare); @p self is not used.
 *
 * cWScriptProcess_dispatchProcessEvent dispatches exactly these ten ids to a process's event handlers.
 *
 * @param eventId  the event id
 * @return true when @p eventId < 10
 */
bool cWScriptProcess::isProcessEvent(unsigned int eventId)
{
    return eventId < 10;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_clearState);
#ifdef SKIP_ASM
/**
 * Clears a script process's state word (State, +0x0) to 0 (kTaskState_Init).
 */
void cWScriptProcess::clearState()
{
    State = kTaskState_Init;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_getNext);
#ifdef SKIP_ASM
/**
 * Returns the next process in its process list (On Tour Next, +0x18).
 *
 * cWScriptMan_update walks the active list through this link.
 *
 * @return the next process, or 0 at the end of the list
 */
cWScriptProcess* cWScriptProcess::getNext() const
{
    return Next;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_setNext);
#ifdef SKIP_ASM
/**
 * Sets the next process in a process's list link (On Tour Next, +0x18) to @p nextProcess.
 *
 * @param nextProcess  the process to link after it, or 0
 */
void cWScriptProcess::setNext(cWScriptProcess* nextProcess)
{
    Next = nextProcess;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_getSectionId);
#ifdef SKIP_ASM
/**
 * Returns the world section a script process belongs to (On Tour SectionId, +0x24).
 *
 * cWScriptProcess_cWScriptProcess stores it there.
 *
 * @return the section id
 */
int cWScriptProcess::getSectionId()
{
    return ((int)SectionId);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_setTrickDef);
#ifdef SKIP_ASM
/**
 * Sets the trick definition of a script process's manager (+0x10, its TrickDef at +0x29C) to @p trickDef.
 *
 * The same store as cWScriptMan_setTrickDef, made through the process's manager pointer.
 *
 * @param trickDef  the trick definition, or 0
 */
void cWScriptProcess::setTrickDef(tTrickNameDef* trickDef)
{
    Manager->TrickDef = trickDef;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_getLocalTable);
#ifdef SKIP_ASM
/**
 * Returns a script process's local Luno table (On Tour Local, +0x1C).
 *
 * @return the table, or 0 when the process has none
 */
luno_cLunoTable* cWScriptProcess::getLocalTable() const
{
    return Local;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_getProcessId);
#ifdef SKIP_ASM
/**
 * Returns a script process's id (On Tour ProcessId, +0x20), copied from its definition by the constructor.
 *
 * @return the process id
 */
int cWScriptProcess::getProcessId() const
{
    return ((int)ProcessId);
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_isMission__FPv);
#ifdef SKIP_ASM
/**
 * Reports that a world-script process is not a mission.
 *
 * @return always 0 (cWScriptMission returns 1)
 */
int cWScriptProcess::isMission() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_runScriptCode);
#ifdef SKIP_ASM
/**
 * Runs script code for a process through the process's manager (+0x10): cWScriptMan_runScriptCode.
 *
 * @param obj  the process
 * @param data  the compiled code
 */
void cWScriptProcess::runScriptCode(void* obj, int data)
{
    Manager->runScriptCode(obj, data);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptProcess_runScriptCode1);
#ifdef SKIP_ASM
/**
 * Runs script code for a task through the process's manager (+0x10): cWScriptMan_runScriptCode1, the manager's task
 * variant of cWScriptMan_runScriptCode.
 *
 * @param task  the script task
 * @param scriptCode  the script code
 */
void cWScriptProcess::runScriptCode1(cWScriptTask* task, int scriptCode)
{
    Manager->runScriptCode1(task, scriptCode);
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", _$_12cWScriptTask);
#ifdef SKIP_ASM
/**
 * Destroys a world script task; it owns nothing, so there is only the object to free when asked.
 */
cWScriptTask::~cWScriptTask()
{
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptTask_getLocalTable);
#ifdef SKIP_ASM
/**
 * Returns a script task's local Luno table: that of its process (+0x3C, then the process's +0x1C).
 *
 * @return the process's local table, or 0
 */
luno_cLunoTable* cWScriptTask::getLocalTable()
{
    return Process->Local;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptTask_getTaskId);
#ifdef SKIP_ASM
/**
 * Returns a script task's id (On Tour TaskId, +0x4).
 *
 * cWScriptProcess_gotoTask and cWScriptProcess_advanceToTask look tasks up by it.
 *
 * @return the task id
 */
int cWScriptTask::getTaskId() const
{
    return ((int)TaskId);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptTask_abortTask);
#ifdef SKIP_ASM
/**
 * Marks a script task aborted: sets its state word (State, +0x0) to kTaskState_End (3).
 *
 * cWScriptProcess_gotoTask does the same to the task it leaves.
 */
void cWScriptTask::abortTask()
{
    State = kTaskState_End;
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMission_getSortKey);
#ifdef SKIP_ASM
/**
 * Returns a mission's sort key (On Tour SortKey, +0x64).
 *
 * @return the sort key
 */
int cWScriptMission::getSortKey() const
{
    return (SortKey);
}
#endif

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMission_isMission__FPv);
#ifdef SKIP_ASM
/**
 * Reports that this world-script process is a mission.
 *
 * @return always 1
 */
int cWScriptMission::isMission() const
{
    return 0x1;
}
#endif


//100%
INCLUDE_ASM("wscript/all_in_one_wscript", cWScriptMission_isScopeLocal);
#ifdef SKIP_ASM
/**
 * Returns whether a mission's scope (On Tour Scope, +0x60) is kMissionScope_Local.
 *
 * @return true when the mission is local
 */
bool cWScriptMission::isScopeLocal() const
{
    return (Scope) == kMissionScope_Local;
}
#endif

//99.38%
INCLUDE_ASM("wscript/all_in_one_wscript", func_0030D498__FPv);
#ifdef SKIP_ASM
/**
 * Runs this unit's static constructors: calls func_0030C8D8 with (1, DEFAULT_INIT_PRIORITY).
 *
 * Listed in the global constructor table (word at 0x0043CEAC).
 */
void func_0030D498(void* self)
{
    func_0030C8D8(1, DEFAULT_INIT_PRIORITY);
}
#endif
