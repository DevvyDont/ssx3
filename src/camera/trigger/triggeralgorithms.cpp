#include "common.h"
#include "camera/trigger/cameratriggerman.h"

void operator_delete(int* ptr);


//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_purge__FP18cActiveTriggerList);
#ifdef SKIP_ASM
void cActiveTriggerList_purge(cActiveTriggerList* self) __asm__("cActiveTriggerList_purge__FP18cActiveTriggerList");

/**
 * Frees every node of the active trigger list and leaves the list empty.
 */
void cActiveTriggerList::purge()
{
    cActiveTriggerNode* node = Head;
    if (node != 0) {
        do {
            cActiveTriggerNode* next = node->Next;
            operator_delete((int*)node);
            node = next;
        } while (node != 0);
    }
    Head = 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_clearFlags);
#ifdef SKIP_ASM
/**
 * Clears the two flags (IsNewFlag and IsActiveFlag) of every node in the active trigger list.
 */
void cActiveTriggerList::clearFlags()
{
    cActiveTriggerNode* node = Head;
    if (node != 0) {
        do {
            node->IsActiveFlag = 0;
            node->IsNewFlag = 0;
            node = node->Next;
        } while (node != 0);
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_find);
#ifdef SKIP_ASM
/**
 * Finds the node of an active camera-trigger list that holds a given trigger.
 *
 * Walks the list from the head (+0x0) and returns the first node whose trigger (node +0x0) equals @p key.
 *
 * @param key  the camera trigger to look for (On Tour tCameraTrigger*)
 * @return the node, or 0 when the trigger is not listed
 */
cActiveTriggerNode* cActiveTriggerList::find(void* key)
{
    cActiveTriggerNode* node = Head;
    if (node != 0) {
        do {
            if (node->Trigger == key) {
                return node;
            }
            node = node->Next;
        } while (node != 0);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_find1);
#ifdef SKIP_ASM
/**
 * Finds the trigger with a given id in an active camera-trigger list.
 *
 * Walks the list from the head and returns the first node's trigger whose first word (TriggerID) equals @p key.
 *
 * @param key  the trigger id to look for (On Tour triggerID)
 * @return the trigger, or 0 when none is listed with that id
 */
void* cActiveTriggerList::find1(void* key)
{
    cActiveTriggerNode* node = Head;
    if (node != 0) {
        do {
            void* item = node->Trigger;
            if (*(void**)item == key) {
                return item;
            }
            node = node->Next;
        } while (node != 0);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_add);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern char str_Active_Camera_Trigger[];

/**
 * Adds a camera trigger to the front of the active trigger list.
 *
 * Allocates a 16-byte "Active Camera Trigger" node, stores @p item as its Trigger and sets both node flags
 * (IsNewFlag, IsActiveFlag; cActiveTriggerList_clearFlags clears them on every node) to 1.
 *
 * @param item  the trigger to add (On Tour tCameraTrigger*)
 */
void cActiveTriggerList::add(tCameraTrigger* item)
{
    cActiveTriggerNode* n = (cActiveTriggerNode*)cMemMan_alloc(0x10, str_Active_Camera_Trigger, 0x20000000, 0);
    cActiveTriggerNode* old = Head;
    Head = n;
    n->Trigger = item;
    n->Next = old;
    n->IsActiveFlag = 1;
    n->IsNewFlag = 1;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cActiveTriggerList_remove);
#ifdef SKIP_ASM
/**
 * Unlinks a node from the active trigger list and frees it.
 *
 * @param target  the node to remove
 * @return the node that followed it (the new head when it was the head), or 0 when it was last or not in the list
 */
cActiveTriggerNode* cActiveTriggerList::remove(cActiveTriggerNode* target)
{
    cActiveTriggerNode* head = Head;
    if (target == head) {
        cActiveTriggerNode* next = target->Next;
        operator_delete((int*)target);
        Head = next;
        return next;
    }
    cActiveTriggerNode* prev = head;
    for (cActiveTriggerNode* node = prev->Next; node != 0; node = node->Next) {
        if (node == target) {
            prev->Next = node->Next;
            operator_delete((int*)node);
            return prev->Next;
        }
        prev = node;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", __17cCameraTriggerMan);
#ifdef SKIP_ASM
/**
 * Constructs the camera trigger manager: its trigger list, two active trigger lists and two trigger stacks.
 *
 * Everything is in the members' constructors (TriggerList, then ActiveTriggerList[2] and CameraTriggerStack[2]). The
 * unit's static initializer func_00175A20 calls it on gCamTriggerMan.
 */
cCameraTriggerMan::cCameraTriggerMan()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", _$_17cCameraTriggerMan);
#ifdef SKIP_ASM
/**
 * Destroys the camera trigger manager: purges it; its member lists' destructors then run (ActiveTriggerList from last
 * to first, then TriggerList).
 */
cCameraTriggerMan::~cCameraTriggerMan()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cCameraTriggerMan_init);
#ifdef SKIP_ASM
struct cCameraTriggerList;
struct cCameraTriggerStack;
void cCameraTriggerList_init(cCameraTriggerList* self) __asm__("cCameraTriggerList_init__FP18cCameraTriggerList");
void cCameraTriggerStack_init(cCameraTriggerStack* self) __asm__("cCameraTriggerStack_init__FP19cCameraTriggerStack");
extern "C" void cCamera_resetChaseControllerSwitches(void);

/**
 * Initialises the camera trigger manager for a new track.
 *
 * Initialises the trigger list (cCameraTriggerList_init), purges both active trigger lists (+0x14, +0x18), resets
 * both trigger stacks (+0x1C, +0x3C) with cCameraTriggerStack_init and calls cCamera_resetChaseControllerSwitches.
 */
void cCameraTriggerMan::init()
{
    cCameraTriggerList_init((cCameraTriggerList*)this);
    cActiveTriggerList_purge((cActiveTriggerList*)&ActiveTriggerList);
    ActiveTriggerList[1].purge();
    cCameraTriggerStack_init((cCameraTriggerStack*)&CameraTriggerStack);
    CameraTriggerStack[1].init();
    cCamera_resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", cCameraTriggerMan_initOnRestart);
#ifdef SKIP_ASM
struct cCameraTriggerStack;
void cCameraTriggerStack_init(cCameraTriggerStack* self) __asm__("cCameraTriggerStack_init__FP19cCameraTriggerStack");
extern "C" void cCamera_resetChaseControllerSwitches(void);

/**
 * Resets the camera trigger state for a restart, keeping the loaded triggers.
 *
 * Purges both active trigger lists (+0x14, +0x18), resets both trigger stacks (+0x1C, +0x3C) and calls
 * cCamera_resetChaseControllerSwitches.
 */
void cCameraTriggerMan::initOnRestart()
{
    cActiveTriggerList_purge((cActiveTriggerList*)&ActiveTriggerList);
    ActiveTriggerList[1].purge();
    cCameraTriggerStack_init((cCameraTriggerStack*)&CameraTriggerStack);
    CameraTriggerStack[1].init();
    cCamera_resetChaseControllerSwitches();
}
#endif

