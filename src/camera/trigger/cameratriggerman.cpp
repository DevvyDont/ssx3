#include "vtable.h"
#include "common.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/trigger/cameratriggerlist.h"
#include "bx/memory.h"
#include "bx/memnew.h"
#include "world/worldview.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "intersect/bxnash.h"
#include "camera/trigger/cameratriggeractions.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/gameviewman.h"
#include "camera/trigger/cameratriggerfactory.h"

#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void tCameraTrigger__tCameraTrigger(tCameraTrigger* self, int flags) __asm__("_$_14tCameraTrigger");
extern "C" void tCameraTrigger__tCameraTrigger(tCameraTrigger* self, int flags)
{
    self->tCameraTrigger::~tCameraTrigger();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_cActiveTriggerList__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty active camera-trigger list: clears its head pointer.
 *
 * cCameraTriggerMan::cCameraTriggerMan runs it on both of the camera trigger manager's active lists (+0x14, +0x18).
 */
cActiveTriggerList::cActiveTriggerList()
{
    Head = 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", _$_18cActiveTriggerList);
#ifdef SKIP_ASM
struct cActiveTriggerList;

/**
 * Destroys an active camera-trigger list: empties it with cActiveTriggerList_purge() and, if asked, frees it.
 */
cActiveTriggerList::~cActiveTriggerList()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_purge__FP18cActiveTriggerList);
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
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_clearFlags);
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
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_find);
#ifdef SKIP_ASM
/**
 * Finds the node of an active camera-trigger list that holds a given trigger.
 *
 * Walks the list from the head (+0x0) and returns the first node whose trigger (node +0x0) equals @p key.
 *
 * @param key  the camera trigger to look for (On Tour tCameraTrigger*)
 * @return the node, or 0 when the trigger is not listed
 */
cActiveTriggerNode* cActiveTriggerList::find(tCameraTrigger* key)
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
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_find1);
#ifdef SKIP_ASM
/**
 * Finds the trigger with a given id in an active camera-trigger list.
 *
 * Walks the list from the head and returns the first node's trigger whose first word (TriggerID) equals @p key.
 *
 * @param key  the trigger id to look for (On Tour triggerID)
 * @return the trigger, or 0 when none is listed with that id
 */
void* cActiveTriggerList::find1(tCameraTrigger* key)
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
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_add);
#ifdef SKIP_ASM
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
    cActiveTriggerNode* n = (cActiveTriggerNode*)cMemMan_alloc(0x10, "Active Camera Trigger", 0x20000000, 0);
    cActiveTriggerNode* old = Head;
    Head = n;
    n->Trigger = item;
    n->Next = old;
    n->IsActiveFlag = 1;
    n->IsNewFlag = 1;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cActiveTriggerList_remove);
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
INCLUDE_ASM("camera/trigger/cameratriggerman", __17cCameraTriggerMan);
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
INCLUDE_ASM("camera/trigger/cameratriggerman", _$_17cCameraTriggerMan);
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
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_init);
#ifdef SKIP_ASM
struct cCameraTriggerList;
struct cCameraTriggerStack;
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
    ((cCameraTriggerList*)this)->init();
    cActiveTriggerList_purge((cActiveTriggerList*)&ActiveTriggerList);
    ActiveTriggerList[1].purge();
    cCameraTriggerStack_init((cCameraTriggerStack*)&CameraTriggerStack);
    CameraTriggerStack[1].init();
    cCamera_resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_initOnRestart);
#ifdef SKIP_ASM
struct cCameraTriggerStack;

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

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_cleanupOnExit);
#ifdef SKIP_ASM
struct cActiveTriggerList;
struct cCameraTriggerList;
struct cCameraTriggerStack;
void cCameraTriggerStack_init(cCameraTriggerStack* self) __asm__("cCameraTriggerStack_init__FP19cCameraTriggerStack");
void cActiveTriggerList_purge(cActiveTriggerList* self) __asm__("cActiveTriggerList_purge__FP18cActiveTriggerList");
extern "C" void cCameraTriggerMan_purge(cCameraTriggerMan* self);
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
/**
 * Clears all camera trigger state when leaving a track.
 *
 * Purges both active trigger lists (+0x14, +0x18), resets both trigger stacks (+0x1C, +0x3C), purges the
 * manager, re-initialises its trigger list and resets the chase camera controller switches.
 */
void cCameraTriggerMan::cleanupOnExit()
{
    cActiveTriggerList_purge((cActiveTriggerList*)&ActiveTriggerList);
    ActiveTriggerList[1].purge();
    cCameraTriggerStack_init((cCameraTriggerStack*)&CameraTriggerStack);
    CameraTriggerStack[1].init();
    purge();
    ((cCameraTriggerList*)this)->init();
    cCamera::resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", func_0016CA08);
#ifdef SKIP_ASM
/**
 * Does nothing; nothing calls it or stores its address.
 */
extern "C" void func_0016CA08(void) {

}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_loadTriggersIfNotStreaming__FPv);
#ifdef SKIP_ASM
/**
 * Would load the camera triggers from a file when the track is not streamed; empty in this build.
 *
 * cGame_loadTrack calls it on gCamTriggerMan with the track's ".cam" file name as a second argument, which the
 * declaration leaves out. The triggers arrive through the stream instead (cCameraTriggerMan_resolve, cCameraTriggerMan_streamIn).
 */
void cCameraTriggerMan::loadTriggersIfNotStreaming()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_reset);
#ifdef SKIP_ASM
struct sCtCell_CA18 {
    int level;
    int x, y, z;
};
struct sCtNode_CA18 {
    sCtNode_CA18* child[2][2][2];   // 0x00
    void* lists[3];                 // 0x20
    int empty()
    {
        if (child[0][0][0] || child[0][0][1] || child[0][1][0] || child[0][1][1] || child[1][0][0] ||
            child[1][0][1] || child[1][1][0] || child[1][1][1]) {
            return 0;
        }
        for (int i = 0; i < 3; i++) {
            if (lists[i]) return 0;
        }
        return 1;
    }
};
struct sCtRoot_CA18 {
    sCtCell_CA18 cell;              // 0x00
    sCtNode_CA18* node;             // 0x10
};

extern "C" void nash_Nash_findkey_CA18(void* out, const void* box) __asm__("nash_Nash_findkey");

static inline void remove_CA18(char* w, void* item, const tBoundBox* box)
{
    (*(int*)(w + 0xA0))++;
    sCtCell_CA18 c;
    nash_Nash_findkey_CA18(&c, box);
    sCtRoot_CA18* r = (sCtRoot_CA18*)w;
    sCtRoot_CA18* rx = c.x < 0 ? r + 4 : r;
    sCtRoot_CA18* ry = c.y < 0 ? rx + 2 : rx;
    sCtRoot_CA18* rz = c.z < 0 ? ry + 1 : ry;
    sCtRoot_CA18* q = rz;
    ((nash_Cell*)q->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)q);
    if (q->node->empty()) {
        operator_delete((int*)q->node);
        q->node = 0;
    }
}

extern "C" void cCameraTriggerMan_reset_impl(void* vself) __asm__("cCameraTriggerMan_reset");
/**
 * Takes every camera trigger out of the world's space hash and resets the trigger list, both trigger stacks and the
 * chase camera switches.
 *
 * For each trigger in the list (array +0x0, count +0x4) it gets the bounds of the trigger's Volume (+0x8, virtual slot
 * 6), bumps the counter at +0xA0 of SSXApp->Game->BXNash, finds the box's cell key (nash_Nash_findkey), picks the root
 * octant by the signs of its x, y and z, removes the trigger's space node (+0x14) from node list 2 of that root cell
 * (nash_Cell_remnode) and frees the root cell when it is left empty. Then both trigger stacks (+0x1C, +0x3C) are
 * emptied (cCameraTriggerStack_init), the list is reset (cCameraTriggerList_reset; its array is kept) and
 * cCamera_resetChaseControllerSwitches runs.
 *
 * Unlike cCameraTriggerMan_purge it does not check the registration word (+0x20) before removing a trigger and leaves
 * the active lists alone. Its only caller is cCameraTriggerMan_streamOut.
 *
 * @param vvself  the camera trigger manager (this)
 */
extern "C" void cCameraTriggerMan_reset_impl(void* vvself)
{
    cCameraTriggerMan* vself = (cCameraTriggerMan*)vvself;
    for (int i = 0; i < vself->TriggerList.NumTriggers; i++) {
        tCameraTrigger* trigger = vself->TriggerList.Triggers[i];
        char* w = (char*)SSXApp->Game->BXNash;
        tBoundBox box = trigger->Volume->boundBox();
        remove_CA18(w, &trigger->SpaceNode, &box);
    }
    vself->CameraTriggerStack[0].init();
    vself->CameraTriggerStack[1].init();
    ((cCameraTriggerList*)vself)->reset();
    cCamera::resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_purge);
#ifdef SKIP_ASM
struct sCtCell_P {
    int level;
    int x, y, z;
};
struct sCtNode_P {
    sCtNode_P* child[2][2][2];      // 0x00
    void* lists[3];                 // 0x20
    int empty()
    {
        if (child[0][0][0] || child[0][0][1] || child[0][1][0] || child[0][1][1] || child[1][0][0] ||
            child[1][0][1] || child[1][1][0] || child[1][1][1]) {
            return 0;
        }
        for (int i = 0; i < 3; i++) {
            if (lists[i]) return 0;
        }
        return 1;
    }
};
struct sCtRoot_P {
    sCtCell_P cell;                 // 0x00
    sCtNode_P* node;                // 0x10
};

extern "C" void nash_Nash_findkey_P(void* out, const void* box) __asm__("nash_Nash_findkey");

static inline void remove_P(char* w, void* item, const tBoundBox* box)
{
    (*(int*)(w + 0xA0))++;
    sCtCell_P c;
    nash_Nash_findkey_P(&c, box);
    sCtRoot_P* r = (sCtRoot_P*)w;
    sCtRoot_P* rx = c.x < 0 ? r + 4 : r;
    sCtRoot_P* ry = c.y < 0 ? rx + 2 : rx;
    sCtRoot_P* rz = c.z < 0 ? ry + 1 : ry;
    sCtRoot_P* q = rz;
    ((nash_Cell*)q->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)q);
    if (q->node->empty()) {
        operator_delete((int*)q->node);
        q->node = 0;
    }
}

/**
 * Takes every registered camera trigger out of the world's space hash, then frees the trigger list and clears
 * the trigger stacks and active lists.
 *
 * Each trigger whose space node is registered (SpaceNode.Trigger set) is removed, with its volume's bound box, from
 * SSXApp->Game->BXNash; the node is left as it was. Then both trigger stacks (+0x1C, +0x3C) are reset, the trigger
 * list is reset and its array freed (cCameraTriggerList_purge), both active lists (+0x14, +0x18) are purged and the
 * chase controller switches are reset.
 *
 * @param vself  the camera trigger manager (this)
 */
// Takes every registered trigger out of the world's space hash and clears the trigger stacks and active lists.
void cCameraTriggerMan::purge()
{
    cCameraTriggerMan* self = this;
    for (int i = 0; i < self->TriggerList.NumTriggers; i++) {
        tCameraTrigger* trigger = self->TriggerList.Triggers[i];
        if (trigger->SpaceNode.Trigger != 0) {
            char* w = (char*)SSXApp->Game->BXNash;
            tBoundBox box = trigger->Volume->boundBox();
            remove_P(w, &trigger->SpaceNode, &box);
        }
    }
    cCameraTriggerStack_init((cCameraTriggerStack*)&CameraTriggerStack);
    CameraTriggerStack[1].init();
    TriggerList.purge();
    cActiveTriggerList_purge((cActiveTriggerList*)&ActiveTriggerList);
    ActiveTriggerList[1].purge();
    cCamera::resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_loadTriggers);
#ifdef SKIP_ASM
/**
 * Loads the camera triggers from a file and clears the word at +0x20 of each loaded trigger.
 *
 * @param file  the trigger file name
 * @return 0 on success, otherwise cCameraTriggerList_loadFromFile()'s error code
 */
int cCameraTriggerMan::loadTriggers(const char* file)
{
    int err = ((cCameraTriggerList*)this)->loadFromFile(file);
    if (err != 0)
        return err;
    for (int i = 0; i < TriggerList.NumTriggers; i++)
        TriggerList.Triggers[i]->SpaceNode.Trigger = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_streamIn);
#ifdef SKIP_ASM
/**
 * Replaces the camera triggers with the ones in a streamed-in trigger file and activates the in-game set.
 *
 * Clears all trigger state (cCameraTriggerMan_cleanupOnExit), loads the triggers from the buffer
 * (cCameraTriggerList_loadFromBuffer; its result is ignored), clears each trigger's registration word (+0x20)
 * and calls cCameraTriggerMan_setInGameTriggers().
 *
 * @param stream  the trigger file's data in memory (On Tour fileBuffer)
 */
void cCameraTriggerMan::streamIn(char* stream)
{
    cleanupOnExit();
    ((cCameraTriggerList*)this)->loadFromBuffer(stream);
    cCameraTriggerList* manager = &TriggerList;
    for (int i = 0; i < manager->NumTriggers; i++)
        manager->Triggers[i]->SpaceNode.Trigger = 0;
    this->setInGameTriggers();
}
#endif

extern "C" void* cCameraTriggerMan_resolve(void*, void*, int);

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_streamOut);
#ifdef SKIP_ASM
/**
 * Resets the camera trigger manager: a plain call of cCameraTriggerMan_reset.
 *
 * Nothing calls it or stores its address.
 */
void cCameraTriggerMan::streamOut()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", gCamTriggerMan_resolve__FPvi);
#ifdef SKIP_ASM
// PORT: the unit declares cCameraTriggerMan_resolve as returning void*; this caller treats it as void.
void cCameraTriggerMan_resolve_CEC8(void*, void*, int) __asm__("cCameraTriggerMan_resolve");
/**
 * Stream-resolve hook for camera trigger chunks: hands a loaded buffer to the global camera trigger manager.
 *
 * Calls cCameraTriggerMan_resolve(gCamTriggerMan, @p self, @p pFileBuffer). Despite its name, @p self is not an object: it is the
 * chunk's resource id (On Tour rid).
 *
 * @param pFileBuffer  the loaded chunk data
 */
void gCamTriggerMan_resolve(void* self, int pFileBuffer)
{
    cCameraTriggerMan_resolve_CEC8((void*)((void**)&gCamTriggerMan), self, pFileBuffer);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_resolve);
#ifdef SKIP_ASM
/**
 * Resolves a streamed camera trigger chunk: reads the triggers out of the buffer.
 *
 * Calls cCameraTriggerMan_streamIn with @p stream when it is not null; the resource id is ignored.
 *
 * @param rid  the chunk's resource id (On Tour rid), not used
 * @param stream  the loaded chunk data
 */
void cCameraTriggerMan::resolve(void* rid, char* stream)
{
    if (stream != 0) {
        this->streamIn(stream);
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", gCamTriggerMan_unresolve);
#ifdef SKIP_ASM
// PORT: cCameraTriggerMan_unresolve__FPv is mangled as (void*), but this caller passes two args.
void cCameraTriggerMan_unresolve_2(void* mgr, void* self) __asm__("cCameraTriggerMan_unresolve__FPv");

/**
 * Stream-unresolve hook for camera trigger chunks: hands the chunk to the global camera trigger manager.
 *
 * Calls cCameraTriggerMan_unresolve (an empty method) with gCamTriggerMan and @p self. Despite its name, @p self is not an object:
 * cPS2ChunkResolve_unresolve passes the chunk's resource id for stream data type 17, the counterpart of
 * gCamTriggerMan_resolve.
 */
extern "C" void gCamTriggerMan_unresolve(void* self)
{
    cCameraTriggerMan_unresolve_2((void*)((void**)&gCamTriggerMan), self);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_unresolve__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the camera trigger manager's handler for a trigger chunk being unloaded.
 *
 * gCamTriggerMan_unresolve calls it with gCamTriggerMan and the chunk's resource id (a second argument the declaration leaves
 * out); the triggers are only cleared when new ones stream in (cCameraTriggerMan_streamIn).
 */
void cCameraTriggerMan::unresolve()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_setTriggers);
#ifdef SKIP_ASM
struct sCtCell_CF48 {
    int level;
    int x, y, z;
};
struct sCtNode_CF48 {
    sCtNode_CF48* child[2][2][2];   // 0x00
    void* lists[3];                 // 0x20
    int empty()
    {
        if (child[0][0][0] || child[0][0][1] || child[0][1][0] || child[0][1][1] || child[1][0][0] ||
            child[1][0][1] || child[1][1][0] || child[1][1][1]) {
            return 0;
        }
        for (int i = 0; i < 3; i++) {
            if (lists[i]) return 0;
        }
        return 1;
    }
};
struct sCtRoot_CF48 {
    sCtCell_CF48 cell;              // 0x00
    sCtNode_CF48* node;             // 0x10
};

extern "C" void nash_Nash_findkey(void* out, const void* box);

static inline sCtRoot_CF48* findRoot_CF48(char* w, int x, int y, int z)
{
    sCtRoot_CF48* r = (sCtRoot_CF48*)w;
    sCtRoot_CF48* rx = x >= 0 ? r : r + 4;
    sCtRoot_CF48* ry = y >= 0 ? rx : rx + 2;
    sCtRoot_CF48* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_CF48(char* w, void* item, const tBoundBox* box)
{
    (*(int*)(w + 0xA0))++;
    sCtCell_CF48 c;
    nash_Nash_findkey(&c, box);
    sCtRoot_CF48* r = findRoot_CF48(w, c.x, c.y, c.z);
    ((nash_Cell*)r->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)&r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_CF48(char* w, void* item, const tBoundBox* box)
{
    sCtCell_CF48 c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot_CF48(w, c.x, c.y, c.z))->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

/**
 * Activates the camera triggers that belong to a game mode and deactivates the rest.
 *
 * For each trigger whose mode mask shares a bit with @p mask and is not yet registered, registers it and adds its
 * node to SSXApp->Game's BXNash grid using its volume's bounding box; a registered trigger outside the mask is
 * removed from the grid and unregistered.
 *
 * @param mask   the game-mode bits to enable (On Tour eCTGameMode: 1 replay, otherwise in-game)
 */
void cCameraTriggerMan::setTriggers(int mask)
{
    for (int i = 0; i < TriggerList.NumTriggers; i++) {
        tCameraTrigger* trigger = TriggerList.Triggers[i];
        if (trigger->GameMode & mask) {
            if (trigger->SpaceNode.Trigger == 0) {
                trigger->SpaceNode.Trigger = trigger;
                char* w = (char*)SSXApp->Game->BXNash;
                tBoundBox box = trigger->Volume->boundBox();
                insert_CF48(w, &trigger->SpaceNode, &box);
            }
        } else if (trigger->SpaceNode.Trigger != 0) {
            char* w = (char*)SSXApp->Game->BXNash;
            tBoundBox box = trigger->Volume->boundBox();
            remove_CF48(w, &trigger->SpaceNode, &box);
            trigger->SpaceNode.Trigger = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_setInGameTriggers__FPv);
#ifdef SKIP_ASM
/**
 * Activates the in-game camera triggers.
 *
 * Calls cCameraTriggerMan_setTriggers(self, 2): every trigger whose mask has bit 1 set is registered with its bounds in
 * SSXApp->Game->BXNash (if it is not already), and every other registered trigger is removed from it.
 */
void cCameraTriggerMan::setInGameTriggers()
{
    setTriggers(2);
}
#endif

//99.29%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_setReplayTriggers__FPv);
#ifdef SKIP_ASM
/**
 * Switches the camera triggers to the replay set.
 *
 * Calls cCameraTriggerMan_setTriggers(self, 1): every trigger whose mode mask has bit 0 set is registered in
 * SSXApp->Game->BXNash (if it is not already) and every other registered trigger is removed from it.
 */
void cCameraTriggerMan::setReplayTriggers()
{
    setTriggers(1);
}
#endif


//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_getTriggerList);
#ifdef SKIP_ASM
/**
 * Returns its argument: the camera trigger manager's trigger list, which sits at offset 0.
 *
 * Nothing calls it.
 *
 * @param triggerMan  the camera trigger manager (this)
 * @return @p triggerMan, the address of the trigger list
 */
extern "C" int cCameraTriggerMan_getTriggerList(int triggerMan) {
    return triggerMan;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerStack_init__FP19cCameraTriggerStack);
#ifdef SKIP_ASM
/**
 * Empties a camera trigger stack by zeroing its first two words.
 */
void cCameraTriggerStack::init()
{
    NumTriggers = 0;
    LastEnterPlayed = 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerStack_cCameraTriggerStack);
#ifdef SKIP_ASM
/**
 * Constructs an empty camera trigger stack (init).
 */
cCameraTriggerStack::cCameraTriggerStack()
{
    init();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerStack_recordEnter__FPvi);
#ifdef SKIP_ASM
/**
 * Pushes a trigger id onto a camera trigger stack and records it as the last entered trigger.
 *
 * Stores @p triggerId at TriggerIDStack[NumTriggers] and in LastEnterPlayed, then increments NumTriggers. There is
 * no check against the six slots. Called by cCameraTriggerMan_checkCollisions when the rider enters a trigger.
 *
 * @param triggerId  the entered trigger's id (On Tour triggerID)
 */
void cCameraTriggerStack::recordEnter(unsigned int triggerId)
{
    TriggerIDStack[NumTriggers] = triggerId;
    LastEnterPlayed = triggerId;
    NumTriggers = NumTriggers + 1;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerStack_recordExitGetNext);
#ifdef SKIP_ASM
/**
 * Removes an exited trigger from a camera trigger stack and says which trigger, if any, should now take over.
 *
 * Deletes the first entry equal to @p triggerID, closing the gap. If entries remain, the top one is compared with the
 * last entered trigger (LastEnterPlayed): when they differ *@p playEnter = 1 and *@p enterToPlay = the top id,
 * otherwise *@p playEnter = 0; either way it returns false. When the stack is empty *@p playEnter = 0 and it returns
 * true.
 *
 * cCameraTriggerMan_checkCollisions runs the exited trigger's exit action on true, and the new top trigger's enter
 * action when @p playEnter is set.
 *
 * @param triggerID  the exited trigger's id
 * @param playEnter  receives 1 when another trigger's enter action should be played (On Tour playEnter_outArg)
 * @param enterToPlay  receives that trigger's id (On Tour enterToPlay_outArg)
 * @return true when the stack is now empty, else false
 */
bool cCameraTriggerStack::recordExitGetNext(int triggerID, int* playEnter, int* enterToPlay)
{
    unsigned int i;
    for (i = 0; i < NumTriggers; i++) {
        if (TriggerIDStack[i] == triggerID) {
            unsigned int j;
            for (j = i + 1; j < NumTriggers; j++) {
                TriggerIDStack[j - 1] = TriggerIDStack[j];
            }
            NumTriggers--;
            break;
        }
    }
    if (NumTriggers != 0) {
        int newTop = TriggerIDStack[NumTriggers - 1];
        if (newTop == LastEnterPlayed) {
            *playEnter = 0;
        } else {
            *playEnter = 1;
            *enterToPlay = newTop;
        }
        return false;
    }
    *playEnter = 0;
    return true;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_checkCollisions);
#ifdef SKIP_ASM
extern "C" void* cActiveTriggerList_find1(void* list, int key);
extern "C" void nash_privy_QueryHelper_helpX(char* hit, void* ctx, void* ctx2, void* box, void* node, void* root);
// PORT: the unit defines doTriggerAction later with typed params; bind this call by asm label.
extern "C" void doTriggerAction_D320(void* evt, char* rider) __asm__("doTriggerAction");

static inline void walk_D320(void* vvnode, CameraCollisionCallback* ctx)
{
    nash_Cell* node = (nash_Cell*)vvnode;
    cCTNode* e;
    for (e = (cCTNode*)node->nodesinside[2].head; e != 0; e = e->next) {
        if (e->type == kSNT_CameraTrigger) {
            tCameraTrigger* trig = e->Trigger;
            cBeing& rider = *ctx->rider;
            cCTVolume* volume = trig->Volume;
            if (volume->containsPoint(*rider.getPosition())) {
                cActiveTriggerNode* f = ctx->ActiveTriggerList->find(trig);
                if (f) {
                    f->IsActiveFlag = 1;
                } else {
                    ctx->ActiveTriggerList->add(trig);
                }
            }
        }
    }
    if (node->children[0][0][0]) descend(node->children[0][0][0], ctx);
    if (node->children[0][0][1]) descend(node->children[0][0][1], ctx);
    if (node->children[0][1][0]) descend(node->children[0][1][0], ctx);
    if (node->children[0][1][1]) descend(node->children[0][1][1], ctx);
    if (node->children[1][0][0]) descend(node->children[1][0][0], ctx);
    if (node->children[1][0][1]) descend(node->children[1][0][1], ctx);
    if (node->children[1][1][0]) descend(node->children[1][1][0], ctx);
    if (node->children[1][1][1]) descend(node->children[1][1][1], ctx);
}

static inline void collect_D320(nash_Octant* r, char* hits, int k, CameraCollisionCallback* ctx, tBoundBox* box)
{
    void* node = ((void*)r->rootcell);
    char* hit = hits + k;
    int c = ((nash_CellKey*)r)->proximitytest(box);
    if (c == 0) {
        walk_D320(node, ctx);
    } else if (c == 2) {
        nash_privy_QueryHelper_helpX(hit, ctx, ctx, box, node, r);
    }
}

static inline int active_D320(char* vrider)
{
    cRider* rider = (cRider*)vrider;
    return rider->mIsHuman != 0 && rider->mIsLocal != 0;
}

/**
 * Updates which camera triggers a human rider is inside and plays the enter and exit camera actions.
 *
 * Only for riders with mIsHuman (+0x874) and mIsLocal (+0x87C) set. Uses the active trigger list and trigger stack of
 * the rider's view (mViewIndex +0x870: lists at +0x14, stacks at +0x1C, 0x20 bytes each). Clears the list's flags
 * (cActiveTriggerList_clearFlags), then queries the eight root cells of SSXApp->Game->BXNash with a box at the rider's
 * position (rider +0x6C0 slot 5): nash_CellKey_proximitytest decides per root whether the cell lies inside the box (0: walk it all
 * with the collision callback and descend) or crosses it (2: nash_privy_QueryHelper_helpX; because of that test's quirks it
 * practically always answers 2 here); each trigger whose volume contains the position is flagged or added.
 *
 * Then every node not flagged this frame is a trigger the rider left: cCameraTriggerStack_recordExitGetNext updates the stack, and its exit
 * action (+0x10) runs through doTriggerAction when the stack became empty, or the enter action (+0xC) of the new top
 * trigger (found with cActiveTriggerList_find1) when the top changed; the node is removed (cActiveTriggerList_remove). Finally
 * each node still marked new (+0x8) is pushed onto the stack (cCameraTriggerStack_recordEnter) and its enter action runs.
 *
 * Called by cRider_checkObjectCollisions on gCamTriggerMan.
 *
 * @param rider  the rider (On Tour cRider&)
 */
void cCameraTriggerMan::checkCollisions(cRider& rider)
{
    if (active_D320(((char*)&rider))) {
        int idx = rider.mViewIndex;
        ActiveTriggerList[idx].clearFlags();
        CameraCollisionCallback ctx;
        nash_Octant* w = (nash_Octant*)SSXApp->Game->BXNash;
        (*(void**)&ctx.ActiveTriggerList) = (char*)(idx * 4 + (int)this) + 0x14;
        (*(char**)&ctx.rider) = ((char*)&rider);
        cBeing& being = rider;
        t4Vector* riderPosMin = being.getPosition();
        t4Vector* riderPosMax = being.getPosition();
        tBoundBox box;
        box.MinPoint = *riderPosMin;
        box.MaxPoint = *riderPosMax;
        // PORT: eight 1-byte hit flags kept in one 8-byte slot (relies on sizeof(long) == 8).
        int64_t hits;
        CameraCollisionCallback* pc = &ctx;
        nash_Octant* root0 = &w[0];
        if (((void*)w[0].rootcell)) collect_D320(root0, (char*)&hits, 0, pc, &box);
        nash_Octant* root1 = &w[1];
        if (((void*)w[1].rootcell)) collect_D320(root1, (char*)&hits, 1, pc, &box);
        nash_Octant* root2 = &w[2];
        if (((void*)w[2].rootcell)) collect_D320(root2, (char*)&hits, 2, pc, &box);
        nash_Octant* root3 = &w[3];
        if (((void*)w[3].rootcell)) collect_D320(root3, (char*)&hits, 3, pc, &box);
        nash_Octant* root4 = &w[4];
        if (((void*)w[4].rootcell)) collect_D320(root4, (char*)&hits, 4, pc, &box);
        nash_Octant* root5 = &w[5];
        if (((void*)w[5].rootcell)) collect_D320(root5, (char*)&hits, 5, pc, &box);
        nash_Octant* root6 = &w[6];
        if (((void*)w[6].rootcell)) collect_D320(root6, (char*)&hits, 6, pc, &box);
        nash_Octant* root7 = &w[7];
        if (((void*)w[7].rootcell)) collect_D320(root7, (char*)&hits, 7, pc, &box);

        int changed;
        int top;
        cActiveTriggerNode* n = (cActiveTriggerNode*)(*(char**)((char*)(idx * 4 + (int)this) + 0x14));
        while (((char*)n) != 0) {
            if (n->IsActiveFlag == 0) {
                char* trigger = *(char**)n;
                if (CameraTriggerStack[idx].recordExitGetNext(*(int*)trigger, &changed, &top)) {
                    doTriggerAction_D320(*(void**)(trigger + 0x10), ((char*)&rider));
                } else if (changed) {
                    char* topActive = (char*)cActiveTriggerList_find1(&ActiveTriggerList[idx], top);
                    if (topActive) {
                        doTriggerAction_D320(*(void**)(topActive + 0xC), ((char*)&rider));
                    }
                }
                n = (cActiveTriggerNode*)ActiveTriggerList[idx].remove(n);
            } else {
                n = (cActiveTriggerNode*)n->Next;
            }
        }
        for (char* listNode = *(char**)((char*)(idx * 4 + (int)this) + 0x14); listNode != 0; listNode = *(char**)(listNode + 4)) {
            if (*(int*)(listNode + 8)) {
                CameraTriggerStack[idx].recordEnter(**(int**)listNode);
                doTriggerAction_D320(*(void**)(*(char**)listNode + 0xC), ((char*)&rider));
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", doTriggerAction);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Plays a camera trigger action for a rider: switches the rider's chase camera to the camera the action names.
 *
 * The chase controller is the ChaseController of the camera SSXApp->Game->ViewMan lists for the rider's mViewIndex.
 * The blend rate is 1 / (BlendTime x 60) per frame, or 1 (a cut) when BlendTime is 0. By the action's Type (On Tour
 * eCTActionType): eCTActionSwitchCam maps the action's SwitchType (eCTSwitchType) to the eCamAlgoType of
 * the same name (eCTSwitchMid, eCTSwitchCustom and unknown values give CAMERA_ALGORITHM_CHASE_MID; the relative
 * cameras are one lower) and calls cChaseCameraController_switchCamera_Volume(type, 0, rate); eCTActionBoundedCam and
 * eCTActionSpline call it with CAMERA_ALGORITHM_TRIGGER_BOUNDED or CAMERA_ALGORITHM_TRIGGER_SPLINE and the action
 * itself. eCTActionNone does nothing.
 *
 * Called by cCameraTriggerMan_checkCollisions with a trigger's enter or exit action.
 *
 * @param action  the camera trigger action
 * @param rider  the rider whose camera to switch (On Tour cRider&)
 */
extern "C" void doTriggerAction(cCTAction* action, cRider* rider)
{
    cGameViewMan* cams = SSXApp->Game->ViewMan;
    cChaseCameraController* cam = cams->PlayerCamera[rider->mViewIndex]->ChaseController;
    switch (action->Type) {
    case eCTActionSpline: {
        cCTActionSpline* spline = static_cast<cCTActionSpline*>(action);
        float rate;
        if (spline->BlendTime != 0.0f)
            rate = 1.0f / spline->BlendTime * (1.0f / 60.0f);
        else
            rate = 1.0f;
        cam->switchCamera_Volume(CAMERA_ALGORITHM_TRIGGER_SPLINE, action, rate);
        break;
    }
    case eCTActionBoundedCam: {
        cCTActionBoundedCam* bounded = static_cast<cCTActionBoundedCam*>(action);
        float rate;
        if (bounded->BlendTime != 0.0f)
            rate = 1.0f / bounded->BlendTime * (1.0f / 60.0f);
        else
            rate = 1.0f;
        cam->switchCamera_Volume(CAMERA_ALGORITHM_TRIGGER_BOUNDED, action, rate);
        break;
    }
    case eCTActionSwitchCam: {
        cCTActionSwitchCam* switchCam = static_cast<cCTActionSwitchCam*>(action);
        float rate = 0.0f;
        if (switchCam->BlendTime == rate)
            rate = 1.0f;
        else
            rate = 1.0f / switchCam->BlendTime * (1.0f / 60.0f);
        int mode;
        switch (switchCam->SwitchType) {
        case eCTSwitchHalfPipe: mode = CAMERA_ALGORITHM_CHASE_HALFPIPE; break;
        case eCTSwitchFirstPerson: mode = CAMERA_ALGORITHM_CHASE_FIRST_PERSON; break;
        case eCTSwitchNear: mode = CAMERA_ALGORITHM_CHASE_NEAR; break;
        case eCTSwitchFar: mode = CAMERA_ALGORITHM_CHASE_FAR; break;
        case eCTSwitchIdle: mode = CAMERA_ALGORITHM_CHASE_IDLE; break;
        case eCTSwitchTight: mode = CAMERA_ALGORITHM_CHASE_TIGHT; break;
        case eCTSwitchSlopeStyle: mode = CAMERA_ALGORITHM_CHASE_SLOPE_STYLE; break;
        case eCTSwitchTricky: mode = CAMERA_ALGORITHM_CHASE_TRICKY; break;
        case eCTSwitchMidRight: mode = CAMERA_ALGORITHM_CHASE_MID_RIGHT; break;
        case eCTSwitchMidLeft: mode = CAMERA_ALGORITHM_CHASE_MID_LEFT; break;
        case eCTSwitchManual: mode = CAMERA_ALGORITHM_CHASE_MANUAL; break;
        case eCTSwitchMidFOV: mode = CAMERA_ALGORITHM_CHASE_MID_FOV; break;
        case eCTSwitchLazy: mode = CAMERA_ALGORITHM_CHASE_LAZY; break;
        case eCTSwitchStubborn: mode = CAMERA_ALGORITHM_CHASE_STUBBORN; break;
        case eCTSwitchVeryFar: mode = CAMERA_ALGORITHM_CHASE_VERY_FAR; break;
        case eCTSwitchBootLeft: mode = CAMERA_ALGORITHM_CHASE_BOOT_LEFT; break;
        case eCTSwitchBootRight: mode = CAMERA_ALGORITHM_CHASE_BOOT_RIGHT; break;
        case eCTSwitchDirection_N: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_N; break;
        case eCTSwitchDirection_NW: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_NW; break;
        case eCTSwitchDirection_W: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_W; break;
        case eCTSwitchDirection_SW: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_SW; break;
        case eCTSwitchDirection_S: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_S; break;
        case eCTSwitchDirection_SE: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_SE; break;
        case eCTSwitchDirection_E: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_E; break;
        case eCTSwitchDirection_NE: mode = CAMERA_ALGORITHM_CHASE_DIRECTION_NE; break;
        case eCTSwitchPaulStubborn: mode = CAMERA_ALGORITHM_CHASE_PAUL_STUBBORN; break;
        case eCTSwitchLarryStubborn: mode = CAMERA_ALGORITHM_CHASE_LARRY_STUBBORN; break;
        case eCTSwitchDynamicLarryStubborn: mode = CAMERA_ALGORITHM_CHASE_DYNAMIC_LARRY_STUBBORN; break;
        case eCTSwitchDynamicPaulStubborn: mode = CAMERA_ALGORITHM_CHASE_DYNAMIC_PAUL_STUBBORN; break;
        case eCTSwitchDynamicStubborn: mode = CAMERA_ALGORITHM_CHASE_DYNAMIC_STUBBORN; break;
        case eCTSwitchHighStubborn: mode = CAMERA_ALGORITHM_CHASE_HIGH_STUBBORN; break;
        case eCTSwitchLookBack: mode = CAMERA_ALGORITHM_CHASE_LOOKBACK; break;
        case eCTSwitchMatrix: mode = CAMERA_ALGORITHM_CHASE_MATRIX; break;
        case eCTSwitchRelativeFront:
        case eCTSwitchRelativeFrontLeft:
        case eCTSwitchRelativeLeft:
        case eCTSwitchRelativeRearLeft:
        case eCTSwitchRelativeRear:
        case eCTSwitchRelativeRearRight:
        case eCTSwitchRelativeRight:
        case eCTSwitchRelativeFrontRight: mode = switchCam->SwitchType - 1; break;
        case eCTSwitchARA1: mode = CAMERA_ALGORITHM_CHASE_ARA1; break;
        case eCTSwitchASS1: mode = CAMERA_ALGORITHM_CHASE_ASS1; break;
        case eCTSwitchABA1: mode = CAMERA_ALGORITHM_CHASE_ABA1; break;
        case eCTSwitchABC1: mode = CAMERA_ALGORITHM_CHASE_ABC1; break;
        case eCTSwitchBRA2: mode = CAMERA_ALGORITHM_CHASE_BRA2; break;
        case eCTSwitchBHP1: mode = CAMERA_ALGORITHM_CHASE_BHP1; break;
        case eCTSwitchCRA3: mode = CAMERA_ALGORITHM_CHASE_CRA3; break;
        case eCTSwitchCHP2: mode = CAMERA_ALGORITHM_CHASE_CHP2; break;
        case eCTSwitchCBA2: mode = CAMERA_ALGORITHM_CHASE_CBA2; break;
        case eCTSwitchDRA4: mode = CAMERA_ALGORITHM_CHASE_DRA4; break;
        case eCTSwitchDBC2: mode = CAMERA_ALGORITHM_CHASE_DBC2; break;
        case eCTSwitchDSS2: mode = CAMERA_ALGORITHM_CHASE_DSS2; break;
        case eCTSwitchERA5: mode = CAMERA_ALGORITHM_CHASE_ERA5; break;
        case eCTSwitchESS3: mode = CAMERA_ALGORITHM_CHASE_ESS3; break;
        case eCTSwitchEBA3: mode = CAMERA_ALGORITHM_CHASE_EBA3; break;
        case eCTSwitchEHP3: mode = CAMERA_ALGORITHM_CHASE_EHP3; break;
        case eCTSwitchEBC3: mode = CAMERA_ALGORITHM_CHASE_EBC3; break;
        case eCTSwitchDEFAULT_1: mode = CAMERA_ALGORITHM_CHASE_DEFAULT_1; break;
        case eCTSwitchDEFAULT_2: mode = CAMERA_ALGORITHM_CHASE_DEFAULT_2; break;
        case eCTSwitchDEFAULT_3: mode = CAMERA_ALGORITHM_CHASE_DEFAULT_3; break;
        case eCTSwitchDEFAULT_4: mode = CAMERA_ALGORITHM_CHASE_DEFAULT_4; break;
        case eCTSwitchDEFAULT_5: mode = CAMERA_ALGORITHM_CHASE_DEFAULT_5; break;
        case eCTSwitchSAFE_LOW: mode = CAMERA_ALGORITHM_CHASE_SAFE_LOW; break;
        case eCTSwitchSAFE_HIGH: mode = CAMERA_ALGORITHM_CHASE_SAFE_HIGH; break;
        case eCTSwitchSPOKE: mode = CAMERA_ALGORITHM_CHASE_SPOKE; break;
        case eCTSwitchSUPERPIPE: mode = CAMERA_ALGORITHM_CHASE_SUPERPIPE; break;
        case eCTSwitchPOST_RACE_1: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_1; break;
        case eCTSwitchPOST_RACE_2: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_2; break;
        case eCTSwitchPOST_RACE_3: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_3; break;
        case eCTSwitchPOST_RACE_4: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_4; break;
        case eCTSwitchPOST_RACE_5: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_5; break;
        case eCTSwitchPOST_RACE_6: mode = CAMERA_ALGORITHM_CHASE_POST_RACE_6; break;
        case eCTSwitchPreferred: mode = CAMERA_ALGORITHM_CHASE_PREFERRED; break;
        case eCTSwitchMid:
        case eCTSwitchCustom:
        default: mode = CAMERA_ALGORITHM_CHASE_MID; break;
        }
        cam->switchCamera_Volume(mode, 0, rate);
        break;
    }
    }
}
#endif
