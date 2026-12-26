#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "wscriptman.h"
#pragma implementation "wscriptprocess.h"
#pragma implementation "wscriptmission.h"
#endif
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
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setTrickDef__11cWScriptManPC13tTrickNameDef);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isPointsEnabled__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getNumPointsCurr__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getNumPointsGoal__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isCountEnabled__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getCountCurr__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getCountMax__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isClockEnabled__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getClockTicksCurr__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getClockDir__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isHeightEnabled__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isTrickEnabled__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getTrickCurr__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setLocalMissionId__11cWScriptManUi);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getLocalMissionId__C11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getTheWScriptMan__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getInst__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getBeing__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getCollideInfo__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getIntersectInfo__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setInst__11cWScriptManP15tInstanceRecord);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getGlobalTable__11cWScriptMani);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getCurrentTask__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setCurrentTask__11cWScriptManP12cWScriptTask);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getCurrentProcess__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isMenuQueueReady__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", popMenuQueueEntry__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getMenuQueueEntry__11cWScriptMan);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setBeing__11cWScriptMani);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isProcessEvent__15cWScriptProcessUi);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", clearState__15cWScriptProcess);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getNext__C15cWScriptProcess);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", setNext__15cWScriptProcessP15cWScriptProcess);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getSectionId__15cWScriptProcess);

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", setTrickDef__15cWScriptProcessPC13tTrickNameDef);
#ifdef SKIP_ASM
/**
 * Sets the trick definition of a script process's manager (+0x10, its TrickDef at +0x29C) to @p trickDef.
 *
 * The same store as cWScriptMan::setTrickDef, made through the process's manager pointer.
 *
 * @param trickDef  the trick definition, or 0
 */
void cWScriptProcess::setTrickDef(const tTrickNameDef* trickdef)
{
    Manager->TrickDef = trickdef;
}
#endif
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getLocalTable__C15cWScriptProcess);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getProcessId__C15cWScriptProcess);

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", isMission__C15cWScriptProcess);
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
INCLUDE_ASM("wscript/all_in_one_wscript", runScriptCode__15cWScriptProcessP15cWScriptProcessPCc);
#ifdef SKIP_ASM
/**
 * Runs script code for a process through the process's manager (+0x10): cWScriptMan::runScriptCode.
 *
 * @param obj  the process
 * @param data  the compiled code
 */
void cWScriptProcess::runScriptCode(cWScriptProcess* process, const char* data)
{
    Manager->runScriptCode(process, data);
}
#endif
//100%
INCLUDE_ASM("wscript/all_in_one_wscript", runScriptCode__15cWScriptProcessP12cWScriptTaskPCc);
#ifdef SKIP_ASM
/**
 * Runs script code for a task through the process's manager (+0x10): cWScriptMan::runScriptCode1, the manager's task
 * variant of cWScriptMan::runScriptCode.
 *
 * @param task  the script task
 * @param scriptCode  the script code
 */
void cWScriptProcess::runScriptCode(cWScriptTask* task, const char* data)
{
    Manager->runScriptCode(task, data);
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
INCLUDE_ASM("wscript/all_in_one_wscript", getLocalTable__12cWScriptTask);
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
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getTaskId__C12cWScriptTask);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", abortTask__12cWScriptTask);
HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", getSortKey__C15cWScriptMission);

//100%
INCLUDE_ASM("wscript/all_in_one_wscript", isMission__C15cWScriptMission);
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


HEADER_INCLUDE_ASM("wscript/all_in_one_wscript", isScopeLocal__C15cWScriptMission);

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
