#include "common.h"
#include "vu0.h"
#include "world/worldview.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "vtable.h"
#include "intersect/bxnash.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/trigger/cameratriggeractions.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/gameviewman.h"
//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_cleanupOnExit);
#ifdef SKIP_ASM
struct cActiveTriggerList;
struct cCameraTriggerList;
struct cCameraTriggerStack;
void cCameraTriggerStack_init(cCameraTriggerStack* self) __asm__("cCameraTriggerStack_init__FP19cCameraTriggerStack");
void cActiveTriggerList_purge(cActiveTriggerList* self) __asm__("cActiveTriggerList_purge__FP18cActiveTriggerList");
void cCameraTriggerList_init(cCameraTriggerList* self) __asm__("cCameraTriggerList_init__FP18cCameraTriggerList");
extern "C" void cCameraTriggerMan_purge(cCameraTriggerMan* self);
extern "C" void cCamera_resetChaseControllerSwitches();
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
    cCameraTriggerList_init((cCameraTriggerList*)this);
    cCamera_resetChaseControllerSwitches();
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
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void operator_delete(int*);
extern "C" void cCameraTriggerList_reset(void* self);

struct sCtBox_CA18 {
    t4Vector min;
    t4Vector max;
};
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
extern "C" void nash_Cell_remnode_CA18(void* node, int idx, void* item, const void* target, const void* cur) __asm__("nash_Cell_remnode");

class cCtShape_CA18 {
public:
    char pad[0x24];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual sCtBox_CA18 bounds();
};

struct sCtTrig_CA18 {
    int f0;
    unsigned int mask;              // 0x4
    cCtShape_CA18* shape;           // 0x8
    char padC[0x8];
    char item[0xC];                 // 0x14
    sCtTrig_CA18* reg;              // 0x20
};

struct sCtMan_CA18 {
    sCtTrig_CA18** trigs;           // 0x0
    int count;                      // 0x4
};

static inline void remove_CA18(char* w, void* item, const sCtBox_CA18* box)
{
    (*(int*)(w + 0xA0))++;
    sCtCell_CA18 c;
    nash_Nash_findkey_CA18(&c, box);
    sCtRoot_CA18* r = (sCtRoot_CA18*)w;
    sCtRoot_CA18* rx = c.x < 0 ? r + 4 : r;
    sCtRoot_CA18* ry = c.y < 0 ? rx + 2 : rx;
    sCtRoot_CA18* rz = c.z < 0 ? ry + 1 : ry;
    sCtRoot_CA18* q = rz;
    nash_Cell_remnode_CA18(q->node, 2, item, &c, q);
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
    sCtMan_CA18* self = (sCtMan_CA18*)vself;
    for (int i = 0; i < self->count; i++) {
        sCtTrig_CA18* trigger = self->trigs[i];
        char* w = (char*)SSXApp->Game->BXNash;
        sCtBox_CA18 box = trigger->shape->bounds();
        remove_CA18(w, trigger->item, &box);
    }
    vself->CameraTriggerStack[0].init();
    vself->CameraTriggerStack[1].init();
    cCameraTriggerList_reset(vself);
    cCamera_resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_purge);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
void operator_delete(int*);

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
extern "C" void nash_Cell_remnode_P(void* node, int idx, void* item, const void* target, const void* cur) __asm__("nash_Cell_remnode");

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
    nash_Cell_remnode_P(q->node, 2, item, &c, q);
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
    cCamera_resetChaseControllerSwitches();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCameraTriggerMan_loadTriggers);
#ifdef SKIP_ASM
struct sCamTrigMan {
    char** triggers; // 0x0
    int count;       // 0x4
};

extern "C" int cCameraTriggerList_loadFromFile(void* self, const char* file);

/**
 * Loads the camera triggers from a file and clears the word at +0x20 of each loaded trigger.
 *
 * @param file  the trigger file name
 * @return 0 on success, otherwise cCameraTriggerList_loadFromFile()'s error code
 */
int cCameraTriggerMan::loadTriggers(const char* file)
{
    int err = cCameraTriggerList_loadFromFile(this, file);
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
struct sCamTrigManB {
    char** triggers; // 0x0
    int count;       // 0x4
};

extern "C" int cCameraTriggerList_loadFromBuffer(void* self, void* buf);
void cCameraTriggerMan_setInGameTriggers(void* self);

/**
 * Replaces the camera triggers with the ones in a streamed-in trigger file and activates the in-game set.
 *
 * Clears all trigger state (cCameraTriggerMan_cleanupOnExit), loads the triggers from the buffer
 * (cCameraTriggerList_loadFromBuffer; its result is ignored), clears each trigger's registration word (+0x20)
 * and calls cCameraTriggerMan_setInGameTriggers().
 *
 * @param stream  the trigger file's data in memory (On Tour fileBuffer)
 */
void cCameraTriggerMan::streamIn(void* stream)
{
    cleanupOnExit();
    cCameraTriggerList_loadFromBuffer(this, stream);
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
extern "C" void cCameraTriggerMan_reset();

/**
 * Resets the camera trigger manager in its argument register: a plain call of cCameraTriggerMan_reset.
 *
 * The manager pointer passes through untouched in $a0 (the declaration leaves it out). Nothing calls it or stores its
 * address.
 */
extern "C" void cCameraTriggerMan_streamOut(void) {
    cCameraTriggerMan_reset();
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
extern "C" void cCameraTriggerMan_streamIn(cCameraTriggerMan* self, void* stream);

/**
 * Resolves a streamed camera trigger chunk: reads the triggers out of the buffer.
 *
 * Calls cCameraTriggerMan_streamIn with @p stream when it is not null; the resource id is ignored.
 *
 * @param rid  the chunk's resource id (On Tour rid), not used
 * @param stream  the loaded chunk data
 */
void cCameraTriggerMan::resolve(void* rid, void* stream)
{
    if (stream != 0) {
        ((cCameraTriggerMan*)this)->streamIn(stream);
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
void operator_delete(int*);

struct sCtBox_CF48 {
    t4Vector min;
    t4Vector max;
};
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
extern "C" void nash_Cell_remnode(void* node, int idx, void* item, const void* target, const void* cur);
extern "C" void nash_Octant_addnode(void* root, int idx, void* item, const void* target);

class cCtShape_CF48 {
public:
    char pad[0x24];
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual sCtBox_CF48 bounds();
};

struct sCtTrig_CF48 {
    int f0;
    unsigned int mask;              // 0x4
    cCtShape_CF48* shape;           // 0x8
    char padC[0x8];
    char item[0xC];                 // 0x14
    sCtTrig_CF48* reg;              // 0x20
};

struct sCtMan_CF48 {
    sCtTrig_CF48** trigs;           // 0x0
    int count;                      // 0x4
};

static inline sCtRoot_CF48* findRoot_CF48(char* w, int x, int y, int z)
{
    sCtRoot_CF48* r = (sCtRoot_CF48*)w;
    sCtRoot_CF48* rx = x >= 0 ? r : r + 4;
    sCtRoot_CF48* ry = y >= 0 ? rx : rx + 2;
    sCtRoot_CF48* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_CF48(char* w, void* item, const sCtBox_CF48* box)
{
    (*(int*)(w + 0xA0))++;
    sCtCell_CF48 c;
    nash_Nash_findkey(&c, box);
    sCtRoot_CF48* r = findRoot_CF48(w, c.x, c.y, c.z);
    nash_Cell_remnode(r->node, 2, item, &c, &r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_CF48(char* w, void* item, const sCtBox_CF48* box)
{
    sCtCell_CF48 c;
    nash_Nash_findkey(&c, box);
    nash_Octant_addnode(findRoot_CF48(w, c.x, c.y, c.z), 2, item, &c);
}

// PORT: the unit declares cCameraTriggerMan_setTriggers as returning void*; it returns nothing.
extern "C" void cCameraTriggerMan_setTriggers_impl(void* vself, int mask) __asm__("cCameraTriggerMan_setTriggers");

/**
 * Activates the camera triggers that belong to a game mode and deactivates the rest.
 *
 * For each trigger whose mode mask shares a bit with @p mask and is not yet registered, registers it and adds its
 * node to SSXApp->Game's BXNash grid using its volume's bounding box; a registered trigger outside the mask is
 * removed from the grid and unregistered.
 *
 * @param vself  the trigger manager (this)
 * @param mask   the game-mode bits to enable (On Tour eCTGameMode: 1 replay, otherwise in-game)
 */
extern "C" void cCameraTriggerMan_setTriggers_impl(void* vself, int mask)
{
    sCtMan_CF48* self = (sCtMan_CF48*)vself;
    for (int i = 0; i < self->count; i++) {
        sCtTrig_CF48* trigger = self->trigs[i];
        if (trigger->mask & mask) {
            if (trigger->reg == 0) {
                trigger->reg = trigger;
                char* w = (char*)SSXApp->Game->BXNash;
                sCtBox_CF48 box = trigger->shape->bounds();
                insert_CF48(w, trigger->item, &box);
            }
        } else if (trigger->reg != 0) {
            char* w = (char*)SSXApp->Game->BXNash;
            sCtBox_CF48 box = trigger->shape->bounds();
            remove_CF48(w, trigger->item, &box);
            trigger->reg = 0;
        }
    }
}
#endif

extern "C" void* cCameraTriggerMan_setTriggers(void* self, int type);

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
    cCameraTriggerMan_setTriggers(this, 2);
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
 *
 * @return no meaningful value (cCameraTriggerMan_setTriggers returns nothing)
 */
void* cCameraTriggerMan::setReplayTriggers()
{
    return cCameraTriggerMan_setTriggers(this, 1);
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
void cCameraTriggerStack_init(cCameraTriggerStack* self) __asm__("cCameraTriggerStack_init__FP19cCameraTriggerStack");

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
void cCameraTriggerStack::recordEnter(int triggerId)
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
extern "C" void cActiveTriggerList_clearFlags(void* list);
extern "C" void* cActiveTriggerList_find(void* list, void* key);
extern "C" void* cActiveTriggerList_find1(void* list, int key);
extern "C" void cActiveTriggerList_add(void* list, void* item);
extern "C" void* cActiveTriggerList_remove(void* list, void* node);
extern "C" void descend(void* node, void* ctx);
extern "C" void nash_privy_QueryHelper_helpX(char* hit, void* ctx, void* ctx2, void* box, void* node, void* root);
extern "C" int nash_CellKey_proximitytest(void* root, void* box);
// PORT: the unit defines doTriggerAction later with typed params; bind this call by asm label.
extern "C" void doTriggerAction_D320(void* evt, char* rider) __asm__("doTriggerAction");

struct sVEnt_D320 {
    short delta;
    short index;
    int (*fn)(void*, ...);
};





static inline void walk_D320(void* vvnode, CameraCollisionCallback* ctx)
{
    nash_Cell* vnode = (nash_Cell*)vvnode;
    nash_Cell* node = (nash_Cell*)vnode;
    char* e;
    for (e = *(char**)&node->nodesinside[2]; e != 0; e = *(char**)e) {
        if (*(int*)(e + 8) == 4) {
            char* trig = *(char**)(e + 0xC);
            char* sub = (char*)&VPTR_AT(ctx->rider, sizeof(cRiderState));
            char* bound = *(char**)(trig + 8);
            sVEnt_D320* cvt = *(sVEnt_D320**)sub;
            sVEnt_D320* bvt = *(sVEnt_D320**)(bound + 0x24);
            char* bthis = bound + bvt[7].delta;
            int r = cvt[5].fn(sub + cvt[5].delta);
            if (bvt[7].fn(bthis, r)) {
                void* f = cActiveTriggerList_find(((void*)ctx->ActiveTriggerList), trig);
                if (f) {
                    *(int*)((char*)f + 0xC) = 1;
                } else {
                    cActiveTriggerList_add(((void*)ctx->ActiveTriggerList), trig);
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
    int c = nash_CellKey_proximitytest(r, box);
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
void cCameraTriggerMan::checkCollisions(cRider* rider)
{
    if (active_D320(((char*)rider))) {
        int idx = rider->mViewIndex;
        cActiveTriggerList_clearFlags(&ActiveTriggerList[idx]);
        CameraCollisionCallback ctx;
        nash_Octant* w = (nash_Octant*)SSXApp->Game->BXNash;
        (*(void**)&ctx.ActiveTriggerList) = (char*)(idx * 4 + (int)this) + 0x14;
        (*(char**)&ctx.rider) = ((char*)rider);
        cBeing& being = *rider;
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
                    doTriggerAction_D320(*(void**)(trigger + 0x10), ((char*)rider));
                } else if (changed) {
                    char* topActive = (char*)cActiveTriggerList_find1(&ActiveTriggerList[idx], top);
                    if (topActive) {
                        doTriggerAction_D320(*(void**)(topActive + 0xC), ((char*)rider));
                    }
                }
                n = (cActiveTriggerNode*)cActiveTriggerList_remove(&ActiveTriggerList[idx], n);
            } else {
                n = (cActiveTriggerNode*)n->Next;
            }
        }
        for (char* listNode = *(char**)((char*)(idx * 4 + (int)this) + 0x14); listNode != 0; listNode = *(char**)(listNode + 4)) {
            if (*(int*)(listNode + 8)) {
                CameraTriggerStack[idx].recordEnter(**(int**)listNode);
                doTriggerAction_D320(*(void**)(*(char**)listNode + 0xC), ((char*)rider));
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
            rate = 1.0f / spline->BlendTime * 0.016666668f;
        else
            rate = 1.0f;
        cam->switchCamera_Volume(CAMERA_ALGORITHM_TRIGGER_SPLINE, action, rate);
        break;
    }
    case eCTActionBoundedCam: {
        cCTActionBoundedCam* bounded = static_cast<cCTActionBoundedCam*>(action);
        float rate;
        if (bounded->BlendTime != 0.0f)
            rate = 1.0f / bounded->BlendTime * 0.016666668f;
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
            rate = 1.0f / switchCam->BlendTime * 0.016666668f;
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

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTBoundObjEllipse_limitPoint);
#ifdef SKIP_ASM
// The original's vector and matrix classes: the real types plus their constructors, unary minus and a matrix copy
// that goes through VU0 (lqc2 / sqc2). cCTSpline_worldPoint uses them too.
struct t3VectorCtor : public t3Vector {
    t3VectorCtor() {}
    t3VectorCtor(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};

inline t3VectorCtor operator-(const t3Vector& a)
{
    return t3VectorCtor(-a.x, -a.y, -a.z);
}

struct t4VectorCtor : public t4Vector {
    t4VectorCtor() {}
    t4VectorCtor(const t3Vector& v, float aw)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

struct t4MatrixVU : public t4Matrix {
    t4MatrixVU() {}
    t4MatrixVU(const t4Matrix& s) { Mat4CopySetReorderVolatile(this, &s); }
    t4MatrixVU(const t4MatrixVU& s) { Mat4CopySetReorderVolatile(this, &s); }
    t4MatrixVU& operator=(const t4Matrix& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
    t4MatrixVU& operator=(const t4MatrixVU& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern t4Matrix t4mat_Identity_E560 __asm__("t4mat_Identity");
extern t4Vector t4vect_XAxis_E560 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_E560 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_E560 __asm__("t4vect_ZAxis");
extern "C" void fSinCos(float* s, float* c, float angle);

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_E560(t4MatrixVU* dst, const t4Matrix* a, const t4Matrix* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    t4MatrixVU result;
    for (int i = 0; i < 4; i++) {
        result.row[i].x = a->row[0].x * b->row[i].x + a->row[1].x * b->row[i].y + a->row[2].x * b->row[i].z
            + a->row[3].x * b->row[i].w;
        result.row[i].y = a->row[0].y * b->row[i].x + a->row[1].y * b->row[i].y + a->row[2].y * b->row[i].z
            + a->row[3].y * b->row[i].w;
        result.row[i].z = a->row[0].z * b->row[i].x + a->row[1].z * b->row[i].y + a->row[2].z * b->row[i].z
            + a->row[3].z * b->row[i].w;
        result.row[i].w = a->row[0].w * b->row[i].x + a->row[1].w * b->row[i].y + a->row[2].w * b->row[i].z
            + a->row[3].w * b->row[i].w;
    }
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_E560(t4MatrixVU* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->row[3].x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    m->row[3].y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    m->row[3].z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    m->row[3].w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline t4MatrixVU ctmScaleMtx_E560(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    t4MatrixVU result;
    result.row[0].x = m->row[0].x * v.x;
    result.row[0].y = m->row[0].y * v.x;
    result.row[0].z = m->row[0].z * v.x;
    result.row[0].w = m->row[0].w * v.x;
    result.row[1].x = m->row[1].x * v.y;
    result.row[1].y = m->row[1].y * v.y;
    result.row[1].z = m->row[1].z * v.y;
    result.row[1].w = m->row[1].w * v.y;
    result.row[2].x = m->row[2].x * v.z;
    result.row[2].y = m->row[2].y * v.z;
    result.row[2].z = m->row[2].z * v.z;
    result.row[2].w = m->row[2].w * v.z;
    result.row[3].x = m->row[3].x * v.w;
    result.row[3].y = m->row[3].y * v.w;
    result.row[3].z = m->row[3].z * v.w;
    result.row[3].w = m->row[3].w * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline t4VectorCtor ctmApplyMtx_E560(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    t4VectorCtor out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_E560(t4MatrixVU* m, const t4Vector& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    t4MatrixVU r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.row[0].x = tx * x + c;
    r.row[1].x = tx * y + sz;
    r.row[2].x = tx * z - sy;
    r.row[0].y = ty * x - sz;
    r.row[1].y = ty * y + c;
    r.row[2].y = ty * z + sx;
    r.row[0].z = tz * x + sy;
    r.row[1].z = tz * y - sx;
    r.row[2].z = tz * z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    ctmMulMtx_E560(m, m, &r);
}


// PORT: PS2-only VU0 inline asm (normalize xyzw with vrsqrt).
static inline t4VectorCtor ctmNormalize_E560(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Keeps a point inside an ellipse camera bound object: a point outside is pulled onto the ellipsoid's surface along the
 * line to its centre.
 *
 * Maps the point into unit-sphere space with the inverse transform (scale by 1 / Scale, rotate by -heading
 * about Z, -roll about Y, -pitch about X, translate by -position). If its length is below 1 the point is left alone;
 * otherwise it is normalised, mapped back with the forward transform (translate, pitch, roll, heading, scale) and
 * written back with w = 1. This is a radial projection, not the closest surface point. Slot 6 (limitPoint) of the
 * ellipse bound-object vtable cCTBoundObjEllipse_vtbl.
 *
 * @param src  the ellipse bound object (this)
 * @param point  the world point to limit; overwritten when outside
 */
// Pushes *p out to the surface of the trigger's ellipsoid when it lies inside: into trigger space
// (inverse of cCTBoundObjLine_worldPoint1's transform), normalize, and back to world space.
void cCTBoundObjEllipse::limitPoint(t4Vector* point)
{
    t4MatrixVU xform(t4mat_Identity_E560);
    float one = 1.0f;
    xform = ctmScaleMtx_E560(&xform, t4VectorCtor(one / Scale.x, one / Scale.y, one / Scale.z, one));
    ctmRotAxis_E560(&xform, t4vect_ZAxis_E560, -Heading);
    ctmRotAxis_E560(&xform, t4vect_YAxis_E560, -Roll);
    ctmRotAxis_E560(&xform, t4vect_XAxis_E560, -Pitch);
    ctmTransMtx_E560(&xform, t4VectorCtor(-Pos, one));
    t4VectorCtor localPt = ctmApplyMtx_E560(&xform, *point);
    localPt.w = 0.0f;
    if (localPt.x * localPt.x + localPt.y * localPt.y + localPt.z * localPt.z < one) {
        return;
    }
    localPt = ctmNormalize_E560(localPt);
    localPt.w = one;
    xform = t4mat_Identity_E560;
    ctmTransMtx_E560(&xform, t4VectorCtor(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_E560(&xform, t4vect_XAxis_E560, Pitch);
    ctmRotAxis_E560(&xform, t4vect_YAxis_E560, Roll);
    ctmRotAxis_E560(&xform, t4vect_ZAxis_E560, Heading);
    xform = ctmScaleMtx_E560(&xform, t4VectorCtor(Scale.x, Scale.y, Scale.z, one));
    *point = ctmApplyMtx_E560(&xform, localPt);
    point->w = one;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTBoundObjBox_limitPoint);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
extern "C" void fSinCos(float* sout, float* cout, float x);

extern t4Vector t4vect_XAxis_F068 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_F068 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_F068 __asm__("t4vect_ZAxis");
extern t4Matrix t4mat_Identity_F068 __asm__("t4mat_Identity");

struct sVec3_F068 {
    float x, y, z;
    sVec3_F068() {}
    sVec3_F068(float a, float b, float c) : x(a), y(b), z(c) {}
};

struct sVec4_F068 : t4Vector
{
    sVec4_F068() {}
    sVec4_F068(const float& ax, const float& ay, const float& az, const float& aw) { x = ax; y = ay; z = az; w = aw; }
    sVec4_F068(const sVec3_F068& v, const float& aw) { x = v.x; y = v.y; z = v.z; w = aw; }
} __attribute__((aligned(16)));

struct sMtx_F068;

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply in place, d = b * d).
static inline void vu0MulMatEq_F068(sMtx_F068* d, const sMtx_F068* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        :
        : "r"(d), "r"(b)
        : "memory");
#else
    Mat4MulVolatile(d, d, b); // d = b * d; sMtx_F068 is still incomplete here
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0Copy_F068(sMtx_F068* d, const sMtx_F068* s)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(d), "r"(s)
        : "memory");
#else
    __builtin_memcpy(d, s, sizeof(t4Matrix)); // the asm copies four quadwords
#endif /* EE_INLINE_ASM */
}

struct sMtx_F068 {
    float m[4][4];
    sMtx_F068() {}
    sMtx_F068(const sMtx_F068& o) { vu0Copy_F068(this, &o); }
    sMtx_F068& operator=(const sMtx_F068& o)
    {
        vu0Copy_F068(this, &o);
        return *this;
    }
    sMtx_F068& operator*=(const sMtx_F068& b)
    {
        vu0MulMatEq_F068(this, &b);
        return *this;
    }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector into the last matrix row).
static inline void vu0MulVecRow3_F068(sMtx_F068* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, %1\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, 0x30(%0)\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector, vector loaded first).
static inline t4Vector vu0MulVec2_F068(const sMtx_F068* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    r.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    r.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    r.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

struct sXform_F068 {
    sVec3_F068 pos;     // 0x0
    float rot[3];       // 0xC
    sVec3_F068 size;    // 0x18
};

// Multiply by a rotation of `angle` about the unit axis `a` (Rodrigues).
#define ROT_F068(R, a, angle) \
    { \
        const float* ax = a; \
        float s, c; \
        fSinCos(&s, &c, angle); \
        float t = 1.0f - c; \
        float x = ax[0]; \
        float y = ax[1]; \
        float z = ax[2]; \
        float tx = t * x; \
        float ty = t * y; \
        float tz = t * z; \
        float sx = s * x; \
        float sy = s * y; \
        float sz = s * z; \
        R.m[0][0] = tx * x + c; \
        R.m[1][0] = tx * y + sz; \
        R.m[2][0] = tx * z - sy; \
        R.m[0][1] = ty * x - sz; \
        R.m[1][1] = ty * y + c; \
        R.m[2][1] = ty * z + sx; \
        R.m[0][2] = tz * x + sy; \
        R.m[1][2] = tz * y - sx; \
        R.m[2][2] = tz * z + c; \
        R.m[3][0] = 0.0f; \
        R.m[3][1] = 0.0f; \
        R.m[3][2] = 0.0f; \
        R.m[0][3] = 0.0f; \
        R.m[1][3] = 0.0f; \
        R.m[2][3] = 0.0f; \
        R.m[3][3] = 1.0f; \
    }

extern int cCTBoundObjBox_limitPoint_initFlag;              // guard of the static axis table below
extern t4Vector D_004C5450[3];      // static local: the three box axes

/**
 * Keeps a point inside a box camera bound object: a point outside is moved to the nearest point of the box.
 *
 * Starts from t4mat_Identity, multiplies in rotations about Z by -heading (rot[0]), about Y by -roll (rot[2]) and about
 * X by -pitch (rot[1]) and a translation by -position, and maps @p point into box space (w = 1). On each axis of the static
 * table D_004C5450 (X, Y and Z axes, filled once under the guard cCTBoundObjBox_limitPoint_initFlag) the coordinate is clamped to [-size,
 * +size] (the scale at +0x18 is a half-extent). The result is mapped back (translate, pitch, roll, heading) and stored
 * in @p point with w = 1. Slot 6 (limitPoint) of the box bound-object vtable cCTBoundObjBox_vtbl.
 *
 * @param t  the box bound object (this): position, heading/pitch/roll and half-extents
 * @param point  the world point to limit; overwritten
 */
// cCTBoundObjBox: move p to the closest point of the (rotated) box.
#if RETAIL_VTABLES
extern "C" void cCTBoundObjBox_limitPoint(const sXform_F068* t, t4Vector* point)
{
    sMtx_F068 xform = (const sMtx_F068&)t4mat_Identity_F068;
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, -t->rot[0]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, -t->rot[2]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, -t->rot[1]);
        *xformPtr *= R;
    }
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(-t->pos.x, -t->pos.y, -t->pos.z), 1.0f));
    t4Vector localPt = vu0MulVec2_F068(&xform, *point);
    localPt.w = 1.0f;
    t4Vector dmin = Vec4Sub(localPt, sVec4_F068(sVec3_F068(-t->size.x, -t->size.y, -t->size.z), 1.0f));
    t4Vector dmax = Vec4Sub(localPt, sVec4_F068(t->size.x, t->size.y, t->size.z, 1.0f));
    if (cCTBoundObjBox_limitPoint_initFlag == 0) {
        D_004C5450[0] = t4vect_XAxis_F068;
        D_004C5450[1] = t4vect_YAxis_F068;
        D_004C5450[2] = t4vect_ZAxis_F068;
        cCTBoundObjBox_limitPoint_initFlag = 1;
    }
    for (int i = 0; i < 3; i++) {
        t4Vector n = Vec4ScaleOffsettable(D_004C5450[i], -1.0f);
        float planeDist = Vec4Dot(n, dmin);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(n, planeDist));
        }
        planeDist = Vec4Dot(D_004C5450[i], dmax);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(D_004C5450[i], planeDist));
        }
    }
    xform = (const sMtx_F068&)t4mat_Identity_F068;
    vu0MulVecRow3_F068(&xform, sVec4_F068(t->pos, 1.0f));
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, t->rot[1]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, t->rot[2]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, t->rot[0]);
        *xformPtr *= R;
    }
    *point = vu0MulVec2_F068(&xform, localPt);
    point->w = 1.0f;
}
#else
/**
 * Keeps a point inside a box camera bound object: a point outside is moved to the nearest point of the box.
 *
 * Maps @p point into box space (rotations about Z by -Heading, Y by -Roll and X by -Pitch, then a translation by -Pos),
 * clamps each coordinate to [-Scale, +Scale] (the scale is a half-extent) along the axes of the static table
 * D_004C5450 (filled once under cCTBoundObjBox_limitPoint_initFlag), maps the result back and stores it with w = 1.
 *
 * @param point  the world point to limit; overwritten
 */
void cCTBoundObjBox::limitPoint(t4Vector* point)
{
    sMtx_F068 xform = (const sMtx_F068&)t4mat_Identity_F068;
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, -Heading);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, -Roll);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, -Pitch);
        *xformPtr *= R;
    }
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(-Pos.x, -Pos.y, -Pos.z), 1.0f));
    t4Vector localPt = vu0MulVec2_F068(&xform, *point);
    localPt.w = 1.0f;
    t4Vector dmin = Vec4Sub(localPt, sVec4_F068(sVec3_F068(-Scale.x, -Scale.y, -Scale.z), 1.0f));
    t4Vector dmax = Vec4Sub(localPt, sVec4_F068(Scale.x, Scale.y, Scale.z, 1.0f));
    if (cCTBoundObjBox_limitPoint_initFlag == 0) {
        D_004C5450[0] = t4vect_XAxis_F068;
        D_004C5450[1] = t4vect_YAxis_F068;
        D_004C5450[2] = t4vect_ZAxis_F068;
        cCTBoundObjBox_limitPoint_initFlag = 1;
    }
    for (int i = 0; i < 3; i++) {
        t4Vector n = Vec4ScaleOffsettable(D_004C5450[i], -1.0f);
        float planeDist = Vec4Dot(n, dmin);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(n, planeDist));
        }
        planeDist = Vec4Dot(D_004C5450[i], dmax);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(D_004C5450[i], planeDist));
        }
    }
    xform = (const sMtx_F068&)t4mat_Identity_F068;
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(Pos.x, Pos.y, Pos.z), 1.0f));
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, Pitch);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, Roll);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, Heading);
        *xformPtr *= R;
    }
    *point = vu0MulVec2_F068(&xform, localPt);
    point->w = 1.0f;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTBoundObjLine_limitPoint);
#ifdef SKIP_ASM
struct sCtmV_FBB8 : t4Vector {
    sCtmV_FBB8() {}
    sCtmV_FBB8(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

struct sCtmM_FBB8 {
    float m[4][4];
    sCtmM_FBB8() {}
    sCtmM_FBB8(const sCtmM_FBB8& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
    }
    sCtmM_FBB8& operator=(const sCtmM_FBB8& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern sCtmM_FBB8 t4mat_Identity_FBB8 __asm__("t4mat_Identity");
extern sCtmV_FBB8 t4vect_XAxis_FBB8 __asm__("t4vect_XAxis");
extern sCtmV_FBB8 t4vect_YAxis_FBB8 __asm__("t4vect_YAxis");
extern sCtmV_FBB8 t4vect_ZAxis_FBB8 __asm__("t4vect_ZAxis");
extern "C" void fSinCos(float* s, float* c, float angle);

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_FBB8(sCtmM_FBB8* dst, const sCtmM_FBB8* a, const sCtmM_FBB8* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    sCtmM_FBB8 result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = a->m[0][0] * b->m[i][0] + a->m[1][0] * b->m[i][1] + a->m[2][0] * b->m[i][2]
            + a->m[3][0] * b->m[i][3];
        result.m[i][1] = a->m[0][1] * b->m[i][0] + a->m[1][1] * b->m[i][1] + a->m[2][1] * b->m[i][2]
            + a->m[3][1] * b->m[i][3];
        result.m[i][2] = a->m[0][2] * b->m[i][0] + a->m[1][2] * b->m[i][1] + a->m[2][2] * b->m[i][2]
            + a->m[3][2] * b->m[i][3];
        result.m[i][3] = a->m[0][3] * b->m[i][0] + a->m[1][3] * b->m[i][1] + a->m[2][3] * b->m[i][2]
            + a->m[3][3] * b->m[i][3];
    }
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_FBB8(sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline sCtmM_FBB8 ctmScaleMtx_FBB8(const sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    sCtmM_FBB8 d;
    sCtmM_FBB8* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    sCtmM_FBB8 d;
    sCtmM_FBB8* dst = &d;
    sCtmM_FBB8 result;
    result.m[0][0] = m->m[0][0] * v.x;
    result.m[0][1] = m->m[0][1] * v.x;
    result.m[0][2] = m->m[0][2] * v.x;
    result.m[0][3] = m->m[0][3] * v.x;
    result.m[1][0] = m->m[1][0] * v.y;
    result.m[1][1] = m->m[1][1] * v.y;
    result.m[1][2] = m->m[1][2] * v.y;
    result.m[1][3] = m->m[1][3] * v.y;
    result.m[2][0] = m->m[2][0] * v.z;
    result.m[2][1] = m->m[2][1] * v.z;
    result.m[2][2] = m->m[2][2] * v.z;
    result.m[2][3] = m->m[2][3] * v.z;
    result.m[3][0] = m->m[3][0] * v.w;
    result.m[3][1] = m->m[3][1] * v.w;
    result.m[3][2] = m->m[3][2] * v.w;
    result.m[3][3] = m->m[3][3] * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline sCtmV_FBB8 ctmApplyMtx_FBB8(const sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    sCtmV_FBB8 out;
    out.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    out.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    out.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    out.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_FBB8(sCtmM_FBB8* m, const sCtmV_FBB8& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    sCtmM_FBB8 r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    r.m[3][0] = 0.0f;
    r.m[3][1] = 0.0f;
    r.m[3][2] = 0.0f;
    r.m[0][3] = 0.0f;
    r.m[1][3] = 0.0f;
    r.m[2][3] = 0.0f;
    r.m[3][3] = one;
    ctmMulMtx_FBB8(m, m, &r);
}


// PORT: PS2-only VU0 inline asm (a - b).
static inline sCtmV_FBB8 ctmSub_FBB8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sCtmV_FBB8 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sCtmV_FBB8 ctmAdd_FBB8(const sCtmV_FBB8& a, const sCtmV_FBB8& b)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sCtmV_FBB8 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sCtmV_FBB8 ctmScale_FBB8(const sCtmV_FBB8& v, float s)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sCtmV_FBB8 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Keeps a point on a line camera bound object: moves it to its perpendicular projection onto the line.
 *
 * Transforms both end points (+0x2C, +0x38) to world space (translate by position, rotate by pitch about X, roll about
 * Y and heading about Z, scale), then sets @p point = end1 + d x t with d = end2 - end1 and t = dot(@p point - end1, d) /
 * dot(d, d). t is not clamped, so the point can land beyond either end (and a zero-length line divides by zero). Slot 6
 * (limitPoint) of the line bound-object vtable cCTBoundObjLine_vtbl.
 *
 * @param point  the world point to limit; overwritten
 */
// Projects *point onto the line through the transformed points Point[0] and Point[1]
// (transform as in cCTBoundObjLine_worldPoint1).
void cCTBoundObjLine::limitPoint(t4Vector* point)
{
    sCtmM_FBB8 xform(t4mat_Identity_FBB8);
    float one = 1.0f;
    ctmTransMtx_FBB8(&xform, sCtmV_FBB8(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_FBB8(&xform, t4vect_XAxis_FBB8, Pitch);
    ctmRotAxis_FBB8(&xform, t4vect_YAxis_FBB8, Roll);
    ctmRotAxis_FBB8(&xform, t4vect_ZAxis_FBB8, Heading);
    xform = ctmScaleMtx_FBB8(&xform, sCtmV_FBB8(Scale.x, Scale.y, Scale.z, one));
    sCtmV_FBB8 pts[2];
    float w1 = 1.0f;
    pts[0] = ctmApplyMtx_FBB8(&xform, sCtmV_FBB8(Point[0].x, Point[0].y, Point[0].z, w1));
    pts[1] = ctmApplyMtx_FBB8(&xform, sCtmV_FBB8(Point[1].x, Point[1].y, Point[1].z, w1));
    sCtmV_FBB8 lineDir = ctmSub_FBB8(pts[1], pts[0]);
    float lineParam = Vec4Dot(ctmSub_FBB8(*point, pts[0]), lineDir) / Vec4Dot(lineDir, lineDir);
    *point = ctmAdd_FBB8(pts[0], ctmScale_FBB8(lineDir, lineParam));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTBoundObjLine_worldPoint1);
#ifdef SKIP_ASM
struct sCtmV {
    float x, y, z, w;
    sCtmV() {}
    sCtmV(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sCtmM {
    float m[4][4];
    sCtmM() {}
    sCtmM(const sCtmM& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
    }
    sCtmM& operator=(const sCtmM& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern sCtmM t4mat_Identity;
extern sCtmV t4vect_XAxis;
extern sCtmV t4vect_YAxis;
extern sCtmV t4vect_ZAxis;
extern "C" void fSinCos(float* s, float* c, float angle);

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx(sCtmM* dst, const sCtmM* a, const sCtmM* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    sCtmM result;
    for (int i = 0; i < 4; i++) {
        result.m[i][0] = a->m[0][0] * b->m[i][0] + a->m[1][0] * b->m[i][1] + a->m[2][0] * b->m[i][2]
            + a->m[3][0] * b->m[i][3];
        result.m[i][1] = a->m[0][1] * b->m[i][0] + a->m[1][1] * b->m[i][1] + a->m[2][1] * b->m[i][2]
            + a->m[3][1] * b->m[i][3];
        result.m[i][2] = a->m[0][2] * b->m[i][0] + a->m[1][2] * b->m[i][1] + a->m[2][2] * b->m[i][2]
            + a->m[3][2] * b->m[i][3];
        result.m[i][3] = a->m[0][3] * b->m[i][0] + a->m[1][3] * b->m[i][1] + a->m[2][3] * b->m[i][2]
            + a->m[3][3] * b->m[i][3];
    }
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx(sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline sCtmM ctmScaleMtx(const sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    sCtmM d;
    sCtmM* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    sCtmM d;
    sCtmM* dst = &d;
    sCtmM result;
    result.m[0][0] = m->m[0][0] * v.x;
    result.m[0][1] = m->m[0][1] * v.x;
    result.m[0][2] = m->m[0][2] * v.x;
    result.m[0][3] = m->m[0][3] * v.x;
    result.m[1][0] = m->m[1][0] * v.y;
    result.m[1][1] = m->m[1][1] * v.y;
    result.m[1][2] = m->m[1][2] * v.y;
    result.m[1][3] = m->m[1][3] * v.y;
    result.m[2][0] = m->m[2][0] * v.z;
    result.m[2][1] = m->m[2][1] * v.z;
    result.m[2][2] = m->m[2][2] * v.z;
    result.m[2][3] = m->m[2][3] * v.z;
    result.m[3][0] = m->m[3][0] * v.w;
    result.m[3][1] = m->m[3][1] * v.w;
    result.m[3][2] = m->m[3][2] * v.w;
    result.m[3][3] = m->m[3][3] * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline sCtmV ctmApplyMtx(const sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    sCtmV out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    sCtmV out;
    out.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    out.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    out.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    out.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis(sCtmM* m, const sCtmV& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    sCtmM r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    r.m[3][0] = 0.0f;
    r.m[3][1] = 0.0f;
    r.m[3][2] = 0.0f;
    r.m[0][3] = 0.0f;
    r.m[1][3] = 0.0f;
    r.m[2][3] = 0.0f;
    r.m[3][3] = one;
    ctmMulMtx(m, m, &r);
}

/**
 * Returns a line bound object's first end point in world space.
 *
 * Transforms Point[0] (w = 1) by translate(Pos), rotations by Pitch about X, Roll about Y and Heading about Z, and
 * scale(Scale). cChaseCameraController_createChaseAlgorithmBlend uses it with
 * cCTBoundObjLine_worldPoint2 to build the superpipe camera from a line bound object.
 *
 * @return the world-space point, returned by value
 */
// World position of Point[0]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
sCtmV cCTBoundObjLine::worldPoint1()
{
    sCtmM transform(t4mat_Identity);
    float one = 1.0f;
    ctmTransMtx(&transform, sCtmV(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis(&transform, t4vect_XAxis, Pitch);
    ctmRotAxis(&transform, t4vect_YAxis, Roll);
    ctmRotAxis(&transform, t4vect_ZAxis, Heading);
    transform = ctmScaleMtx(&transform, sCtmV(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx(&transform, sCtmV(Point[0].x, Point[0].y, Point[0].z, one));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTBoundObjLine_worldPoint2);
#ifdef SKIP_ASM
extern sCtmM t4mat_Identity;
extern sCtmV t4vect_XAxis;
extern sCtmV t4vect_YAxis;
extern sCtmV t4vect_ZAxis;
extern "C" void fSinCos(float* s, float* c, float angle);

/**
 * Returns a line bound object's second end point in world space.
 *
 * Same transform as cCTBoundObjLine_worldPoint1, applied to Point[1]. Used by
 * cChaseCameraController_createChaseAlgorithmBlend for the superpipe camera.
 *
 * @return the world-space point, returned by value
 */
// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
// PORT: PS2-only VU0 inline asm (out = m * v).
// World position of Point[1]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
sCtmV cCTBoundObjLine::worldPoint2()
{
    sCtmM transform(t4mat_Identity);
    float one = 1.0f;
    ctmTransMtx(&transform, sCtmV(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis(&transform, t4vect_XAxis, Pitch);
    ctmRotAxis(&transform, t4vect_YAxis, Roll);
    ctmRotAxis(&transform, t4vect_ZAxis, Heading);
    transform = ctmScaleMtx(&transform, sCtmV(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx(&transform, sCtmV(Point[1].x, Point[1].y, Point[1].z, one));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggerman", cCTSpline_worldPoint);
#ifdef SKIP_ASM


extern t4Matrix t4mat_Identity_0D20 __asm__("t4mat_Identity");
extern t4Vector t4vect_XAxis_0D20 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_0D20 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_0D20 __asm__("t4vect_ZAxis");
extern "C" void fSinCos(float* s, float* c, float angle);

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_0D20(t4MatrixVU* dst, const t4Matrix* a, const t4Matrix* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    t4MatrixVU result;
    for (int i = 0; i < 4; i++) {
        result.row[i].x = a->row[0].x * b->row[i].x + a->row[1].x * b->row[i].y + a->row[2].x * b->row[i].z
            + a->row[3].x * b->row[i].w;
        result.row[i].y = a->row[0].y * b->row[i].x + a->row[1].y * b->row[i].y + a->row[2].y * b->row[i].z
            + a->row[3].y * b->row[i].w;
        result.row[i].z = a->row[0].z * b->row[i].x + a->row[1].z * b->row[i].y + a->row[2].z * b->row[i].z
            + a->row[3].z * b->row[i].w;
        result.row[i].w = a->row[0].w * b->row[i].x + a->row[1].w * b->row[i].y + a->row[2].w * b->row[i].z
            + a->row[3].w * b->row[i].w;
    }
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_0D20(t4MatrixVU* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->row[3].x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    m->row[3].y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    m->row[3].z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    m->row[3].w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline t4MatrixVU ctmScaleMtx_0D20(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    t4MatrixVU result;
    result.row[0].x = m->row[0].x * v.x;
    result.row[0].y = m->row[0].y * v.x;
    result.row[0].z = m->row[0].z * v.x;
    result.row[0].w = m->row[0].w * v.x;
    result.row[1].x = m->row[1].x * v.y;
    result.row[1].y = m->row[1].y * v.y;
    result.row[1].z = m->row[1].z * v.y;
    result.row[1].w = m->row[1].w * v.y;
    result.row[2].x = m->row[2].x * v.z;
    result.row[2].y = m->row[2].y * v.z;
    result.row[2].z = m->row[2].z * v.z;
    result.row[2].w = m->row[2].w * v.z;
    result.row[3].x = m->row[3].x * v.w;
    result.row[3].y = m->row[3].y * v.w;
    result.row[3].z = m->row[3].z * v.w;
    result.row[3].w = m->row[3].w * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline t4VectorCtor ctmApplyMtx_0D20(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    t4VectorCtor out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_0D20(t4MatrixVU* m, const t4Vector& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    t4MatrixVU r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.row[0].x = tx * x + c;
    r.row[1].x = tx * y + sz;
    r.row[2].x = tx * z - sy;
    r.row[0].y = ty * x - sz;
    r.row[1].y = ty * y + c;
    r.row[2].y = ty * z + sx;
    r.row[0].z = tz * x + sy;
    r.row[1].z = tz * y - sx;
    r.row[2].z = tz * z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    ctmMulMtx_0D20(m, m, &r);
}


/**
 * Returns one of a camera spline's four control points in world space.
 *
 * Transforms Point[@p corner] (w = 1) by translate(Pos), rotations by Pitch about X, Roll about Y and Heading about
 * Z, and scale(Scale). cChaseCameraController_createChaseAlgorithmBlend calls it for points 0..3 of a spline action's
 * spline to build a cSplineCamAlgorithm.
 *
 * @param corner  which control point, 0..3 (On Tour i)
 * @return the world-space point, returned by value
 */
// World position of Point[corner]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
t4VectorCtor cCTSpline::worldPoint(int corner)
{
    t4MatrixVU xform(t4mat_Identity_0D20);
    float one = 1.0f;
    ctmTransMtx_0D20(&xform, t4VectorCtor(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_0D20(&xform, t4vect_XAxis_0D20, Pitch);
    ctmRotAxis_0D20(&xform, t4vect_YAxis_0D20, Roll);
    ctmRotAxis_0D20(&xform, t4vect_ZAxis_0D20, Heading);
    xform = ctmScaleMtx_0D20(&xform, t4VectorCtor(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx_0D20(&xform, t4VectorCtor(Point[corner], one));
}
#endif

