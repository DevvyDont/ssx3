#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "pc_hook.h"
#include "ai/riderhandler.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "intersect/bxnash.h"
#include "animation/rideranimbase.h"
#include "world/instancerecord.h"
#include "animation/animsequencer.h"
#include "animation/gameanimmap.h"
#include "fe/ferider.h"
#include "animation/animmodel.h"
#include "ai/focusbox.h"
#include "ai/dangerman.h"
#include "ai/rideranim.h"
#include "camera/trigger/cameratriggerman.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/controlcmd.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#include "replay/bxreplayframe.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "intersect/riderspheretree.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"

//100%
INCLUDE_ASM("ai/focusbox", FocusQuery_addcell);
#ifdef SKIP_ASM



extern int cWScriptMan_TheWScriptMan;
extern "C" int cWScriptMan_isFocusInstance(int, nash_Node*);

/**
 * Adds a world cell's focus instances to a list, and optionally those of every cell below it.
 *
 * Each instance in the cell's instance list (nodesinside[0]) that cWScriptMan_isFocusInstance accepts is appended to
 * @p list (instances[numinstances++]; no bound check). With @p recurse the same is done for each of the eight
 * children, recursively.
 * The cell visitor FocusCallback_operatorCall and cFocusMan_update call it.
 *
 * @param node  the cell (eight child pointers, then the instance list)
 * @param recurse  nonzero to take the instances of all cells below too
 */
void FocusQuery::addcell(nash_Cell* node, int recurse)
{
    nash_Node* item;
    for (item = node->nodesinside[0].head; item; item = item->next) {
        if (cWScriptMan_isFocusInstance(cWScriptMan_TheWScriptMan, item))
            instances[numinstances++] = (tInstanceRecord*)item; // the link is its m_iIntersect (offset 0)
    }
    if (recurse) {
        if (node->children[0][0][0]) addcell(node->children[0][0][0], 1);
        if (node->children[0][0][1]) addcell(node->children[0][0][1], 1);
        if (node->children[0][1][0]) addcell(node->children[0][1][0], 1);
        if (node->children[0][1][1]) addcell(node->children[0][1][1], 1);
        if (node->children[1][0][0]) addcell(node->children[1][0][0], 1);
        if (node->children[1][0][1]) addcell(node->children[1][0][1], 1);
        if (node->children[1][1][0]) addcell(node->children[1][1][0], 1);
        if (node->children[1][1][1]) addcell(node->children[1][1][1], 1);
    }
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_update);
#ifdef SKIP_ASM
extern "C" int AITick();
struct sNashTree;
struct sGame_1B60 {
    char pad_0x0[0xC];
    void* race;                 // 0xC
    char pad_0x10[0x10];
    sNashTree* nash;            // 0x20: the world's nash cell tree
};
// The game singleton (SSXApp).
struct sApp_1B60 {
    char pad_0x0[0x84];
    sGame_1B60* game;           // 0x84
};
extern sApp_1B60* SSXApp_1B60 __asm__("SSXApp");
// ai/focusbox.cpp: the focus box update (prototype asserts: NumFocusInstances, numfocusinstances <
// arraysize(focusinstances), numunfocusinstances < arraysize(unfocusinstances)).
// nash::CellKey: a cell's level (log2 of its size) and integer coordinates.
struct sNashKey {
    int level;
    int x;
    int y;
    int z;
};

// One root of the nash cell tree: its key and its cell (nash::Cell = sNode_1A28: eight children, then the
// instance list).
struct sNashRoot {
    sNashKey key;
    nash_Cell* cell;
};

struct sNashTree {
    sNashRoot roots[8];
};

// An axis-aligned focus box (the empty ctor leaves the dead `li 5; li -1` of g++'s array-ctor loop).
struct sFocusBox {
    t4Vector min;
    t4Vector max;
    sFocusBox() {}
};

// An instance record in a cell's list (tInstanceRecord): 0x100 = in focus, 0x200 = the focus pass parity.
struct tFocusRec {
    tFocusRec* next;
    int f4;
    unsigned int flags;
};

// The instances FocusQuery_addcell collects.
struct sFocusList {
    int n;
    tFocusRec* items[512];
};

// One focus instance: the position it follows and that position at the last update.
struct sFocusInst {
    const t4Vector* pos;
    int pad[3];
    t4Vector last;
};

struct sFocusBoxes {
    int NumFocusInstances;              // 0x0
    int pad4[3];
    sFocusInst inst[cFocusMan::kMaxBoxes]; // 0x10 (6 on the PS2; the host's cFocusMan has room for more)
    int lastTime;                       // 0xD0
    int parity;                         // 0xD4
    int numInstances;                   // 0xD8
    tFocusRec* instances[512];          // 0xDC
};
#ifdef HOST
// The view's members where cFocusMan has them (the host's form, ai/focusbox.h).
typedef char check_sFocusBoxes_lastTime[__builtin_offsetof(sFocusBoxes, lastTime)
                                        == __builtin_offsetof(cFocusMan, LastUpdateTick) ? 1 : -1];
typedef char check_sFocusBoxes_instances[__builtin_offsetof(sFocusBoxes, instances)
                                         == __builtin_offsetof(cFocusMan, FocusInstances) ? 1 : -1];
#endif /* HOST */

struct InstanceCompare {
};

extern t4Vector kRiderBoxOffset;
extern "C" void FocusQuery_addcell_1B60(sFocusList* list, const nash_Cell* node, int recurse) __asm__("FocusQuery_addcell");
extern "C" void MEM_copy(void* dst, void* src, int size);
extern "C" void mergesort(tFocusRec** first, tFocusRec** last, tFocusRec** out, const InstanceCompare& cmp);
extern "C" void cWScriptMan_downFocusScript(int, tFocusRec*);
extern "C" void cWScriptMan_upFocusScript(int, tFocusRec*);

struct FocusCallbackInline;
// Retail's out-of-line copy of FocusCallback::operator() (matched in ai/control/handplantcontrol); the
// recursion inside the inline operator goes to it.
extern "C" void FocusCallback_operatorCall_1B60(const FocusCallbackInline* cb, const nash_Cell* cell, const sNashKey* key) __asm__("FocusCallback_operatorCall");

// FocusCallback (ai/focusbox.h) as cFocusMan_update inlines it: collects the instances of every cell that touches
// one of the focus boxes. A local copy because its inline operator() and members use this unit's views of the
// focus list and cell tree; the header's FocusCallback types the out-of-line copy (ai/control/handplantcontrol).
struct FocusCallbackInline {
    sFocusList* list;
    sFocusBox* boxes;
    int count;

    void operator()(const nash_Cell& cell, const sNashKey& key) const
    {
        int i = 0;
        for (;;) {
            if (i == count) {
                return;
            }
            union { int i; float f; } u;
            u.i = (key.level + 0x7F) << 23;
            float s = u.f;
            int ok = 0;
            if (((float)key.x - 0.2f) * s <= boxes[i].max.x && ((float)key.y - 0.2f) * s <= boxes[i].max.y && ((float)key.z - 0.2f) * s <= boxes[i].max.z
                && boxes[i].min.x <= ((float)(key.x + 1) + 0.2f) * s && boxes[i].min.y <= ((float)(key.y + 1) + 0.2f) * s && boxes[i].min.z <= ((float)(key.z + 1) + 0.2f) * s) {
                ok = 1;
            }
            if (ok) {
                goto found;
            }
            i++;
        }
    found:
        int leaf = key.level < 14;
        FocusQuery_addcell_1B60(list, &cell, leaf);
        if (leaf) {
            return;
        }
        if (key.level == 11) {
            return;
        }
        sNashKey k;
        k.level = key.level - 1;
        k.x = key.x * 2;
        k.y = key.y * 2;
        k.z = key.z * 2;
        if (((nash_Cell**)&cell.children[0][0][0])[0]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[0], &k);
        k.x++;
        if (((nash_Cell**)&cell.children[0][0][0])[4]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[4], &k);
        k.y++;
        if (((nash_Cell**)&cell.children[0][0][0])[6]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[6], &k);
        k.x--;
        if (((nash_Cell**)&cell.children[0][0][0])[2]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[2], &k);
        k.z++;
        if (((nash_Cell**)&cell.children[0][0][0])[3]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[3], &k);
        k.x++;
        if (((nash_Cell**)&cell.children[0][0][0])[7]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[7], &k);
        k.y--;
        if (((nash_Cell**)&cell.children[0][0][0])[5]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[5], &k);
        k.x--;
        if (((nash_Cell**)&cell.children[0][0][0])[1]) FocusCallback_operatorCall_1B60(this, ((nash_Cell**)&cell.children[0][0][0])[1], &k);
    }
};

// Visit root k of the tree (same shape as intersect/worldsphtree's visit helpers: the root's address is
// taken before the test).
static inline void Visit(const FocusCallbackInline& cb, const sNashTree* tree, int k)
{
    const sNashRoot* r = &tree->roots[k];
    if (tree->roots[k].cell) {
        cb(*r->cell, r->key);
    }
}

/**
 * Updates which world instances are in focus around the focus positions, and runs their focus scripts.
 *
 * Builds a box of plus and minus kRiderBoxOffset around each focus position (count +0, entries of 0x20 bytes at +0x10). It
 * returns early unless a position moved 2000 or more since the last pass, 20 AI ticks (AITick) have passed, or there
 * was no pass yet (+0xD0 negative). Then it walks the eight roots of the game's nash cell tree (game +0x20): cells
 * crossing a box add their instances (FocusQuery_addcell), whole subtrees once below level 14. It stores the tick and the
 * positions. Instances newly in focus get flag 0x100; flag 0x200 follows the pass parity (+0xD4), and instances of the
 * previous pass (+0xD8 count, +0xDC list) not seen again lose 0x100. The new list replaces the old one (MEM_copy). The
 * instances that left focus are sorted (mergesort) and get cWScriptMan_downFocusScript, then those that entered get
 * cWScriptMan_upFocusScript. cAI_update calls it.
 */
extern "C" void cFocusMan_update(sFocusBoxes* self)
{
    sFocusList list;
    list.n = 0;
    int moved = 0;
    sFocusBox boxes[cFocusMan::kMaxBoxes];
    for (int i = 0; i < self->NumFocusInstances; i++) {
        t4Vector focusPos = *self->inst[i].pos;
        boxes[i].min = Vec4SubNoClobber(focusPos, kRiderBoxOffset);
        boxes[i].max = Vec4AddNoClobber(focusPos, kRiderBoxOffset);
        if (Vec4Length(Vec4SubNoClobber(self->inst[i].last, focusPos)) >= 2000.0f) {
            moved = 1;
        }
    }
    if (!moved && self->lastTime >= 0 && AITick() - self->lastTime < 20) {
        return;
    }
    if (self->NumFocusInstances != 0) {
        sNashTree* tree = SSXApp_1B60->game->nash;
        FocusCallbackInline cb;
        cb.list = &list;
        cb.boxes = boxes;
        cb.count = self->NumFocusInstances;
        Visit(cb, tree, 0);
        Visit(cb, tree, 1);
        Visit(cb, tree, 2);
        Visit(cb, tree, 3);
        Visit(cb, tree, 4);
        Visit(cb, tree, 5);
        Visit(cb, tree, 6);
        Visit(cb, tree, 7);
    }
    self->lastTime = AITick();
    for (int i = 0; i < self->NumFocusInstances; i++) {
        t4Vector focusPos = *self->inst[i].pos;
        self->inst[i].last = focusPos;
    }
    tFocusRec* focusinstances[256];
    tFocusRec* unfocusinstances[256];
    int numfocusinstances = 0;
    int numunfocusinstances = 0;
    self->parity ^= 1;
    for (int i = 0; i < list.n; i++) {
        tFocusRec* focusRec = list.items[i];
        if (!(focusRec->flags & 0x100)) {
            focusinstances[numfocusinstances++] = focusRec;
            focusRec->flags |= 0x100;
        }
        if (self->parity) {
            focusRec->flags &= ~0x200;
        } else {
            focusRec->flags |= 0x200;
        }
    }
    for (int i = 0; i < self->numInstances; i++) {
        tFocusRec* focusRec = self->instances[i];
        if (((focusRec->flags & 0x200) == 0) != self->parity) {
            unfocusinstances[numunfocusinstances++] = focusRec;
            focusRec->flags &= ~0x100;
        }
    }
    self->numInstances = list.n;
    MEM_copy(self->instances, list.items, list.n << 2);
    tFocusRec* sorted[256];
    if (numunfocusinstances) {
        mergesort(unfocusinstances, unfocusinstances + numunfocusinstances, sorted, InstanceCompare());
        for (int i = 0; i < numunfocusinstances; i++) {
            cWScriptMan_downFocusScript(cWScriptMan_TheWScriptMan, sorted[i]);
        }
    }
    if (numfocusinstances) {
        mergesort(focusinstances, focusinstances + numfocusinstances, sorted, InstanceCompare());
        for (int i = 0; i < numfocusinstances; i++) {
            cWScriptMan_upFocusScript(cWScriptMan_TheWScriptMan, sorted[i]);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_addfocusinstance);
#ifdef SKIP_ASM
/**
 * Puts an instance into the focus manager's in-focus list.
 *
 * Sets the in-focus flag 0x100 in the instance's m_iFlags and sets its parity flag 0x200 to match the manager's pass
 * parity (IsEven: cleared when that is nonzero, set when it is 0), as cFocusMan_update does, then appends it to
 * FocusInstances (NumFocusInstances++; no bound check). cObjectInterface_addToFocusBox uses it.
 *
 * @param instance  the instance record
 */
void cFocusMan::addfocusinstance(tInstanceRecord* instance)
{
    int oldFlags;
    int inFocusFlags;
    int newFlags;
    int n;

    oldFlags = instance->m_iFlags;
    inFocusFlags = oldFlags | 0x100;
    instance->m_iFlags = inFocusFlags;
    if (IsEven != 0) {
        newFlags = inFocusFlags & 0xFFFFFDFF;
    } else {
        newFlags = oldFlags | 0x300;
    }
    instance->m_iFlags = newFlags;
    n = NumFocusInstances;
    FocusInstances[n] = instance;
    NumFocusInstances = n + 1;
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_purgesection);
#ifdef SKIP_ASM
struct S_3308 { char pad[0xD8]; int cnt; void *arr[8]; };
/**
 * Drops every focus instance that belongs to a world section being unloaded.
 *
 * Compacts FocusInstances (the instance-record pointers at +0xDC; NumFocusInstances at +0xD8) in place, keeping only
 * the records whose section byte (+0x78) differs from @p sectionId, and stores the new count. Called by
 * cGame_sectionUnloading.
 *
 * @param sectionId  the id of the section being unloaded, compared with each record's byte at +0x78
 */
void cFocusMan::purgesection(int sectionId)
{
    int n = 0;
    int i;

    for (i = 0; i < NumFocusInstances; i++) {
        tInstanceRecord* instance = FocusInstances[i];
        if (*(unsigned char*)&instance->m_RID != sectionId) {
            FocusInstances[n] = (tInstanceRecord*)instance;
            n++;
        }
    }
    NumFocusInstances = n;
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_reset);
#ifdef SKIP_ASM
struct S_3358 { char pad[0xD0]; int f_d0; int pad2; int cnt; void *arr[8]; };
/**
 * Empties the focus manager's list of up to 8 objects and sets its +0xD0 word to -1.
 *
 * Clears bit 0x100 in each listed object's +0x8 flags, the mark that cFocusMan_addfocusinstance sets when it adds one.
 */
void cFocusMan::reset()
{
    int i;

    for (i = 0; i < NumFocusInstances; i++) {
        FocusInstances[i]->m_iFlags &= 0xFFFFFEFF;
    }
    NumFocusInstances = 0;
    LastUpdateTick = -1;
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_addbox);
#ifdef SKIP_ASM

/**
 * Registers a focus box with the focus manager.
 *
 * Appends a record to Boxes (+0x10, 0x20 bytes each): the box pointer at +0x0 and a copy of the box's first 16 bytes at
 * +0x10, then NumBoxes (+0x0)++. LastUpdateTick (+0xD0) is reset to -1 so the next update recomputes the focus. There
 * is no capacity check here (On Tour asserts NumBoxes < MaxBoxes, 6 records). Callers: cRider_addFocusBox and
 * cScriptObjCameraManager_OnStartObjectUse.
 *
 * @param focusBox  the cFocusBox to add
 */
void cFocusMan::addbox(cFocusBox *focusBox)
{
    t4Vector boxCopy;

    LastUpdateTick = -1;
    Boxes[NumBoxes].Box = focusBox;
    boxCopy = focusBox->Position;
    Boxes[NumBoxes].LastUpdatePos = boxCopy;
    NumBoxes = (int) (NumBoxes + 1);
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_removebox);
#ifdef SKIP_ASM

struct sList1033F8 {
    int count;
    char pad4[0xC];
    FocusRecord entries[6];    // 0x10
    int fD0;                    // 0xD0
};

/**
 * Unregisters a focus box, closing the gap in the box records.
 *
 * Resets LastUpdateTick (+0xD0) to -1, finds the record (Boxes, +0x10, 0x20 bytes each) whose box pointer equals @p id,
 * moves the later records down one and decrements NumBoxes (+0x0); a box that is not registered changes nothing else.
 * Callers: _$_6cRider and cScriptObjCameraManager_OnEndObjectUse.
 *
 * @param id  the cFocusBox to remove, compared with each record's box pointer
 */
// Removes the entry with the given id from the list, shifting the rest down.
void cFocusMan::removebox(cFocusBox* id)
{
    int i;
    LastUpdateTick = -1;
    for (i = 0; i < NumBoxes; i++) {
        if (((&Boxes[0]))[i].Box == id) {
            for (i++; i < NumBoxes; i++) {
                ((&Boxes[0]))[i - 1] = ((&Boxes[0]))[i];
            }
            NumBoxes--;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/focusbox", cFocusMan_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves the focus manager's state into a replay frame.
 *
 * Through the frame's write it stores LastUpdateTick (4 bytes) and the 16-byte LastUpdatePos of each registered
 * record in Boxes, then NumFocusInstances; each of FocusInstances goes through writeReplayInstance. Called by
 * cReplay_saveFrame; cFocusMan_readFromReplayFrame reads it back.
 *
 * @param data  the replay frame (cReplayFramePtr) written to
 */
void cFocusMan::writeToReplayFrame(cBxReplayFrame* data)
{
    data->write((const char*)&LastUpdateTick, 4);
    for (int i = 0; i < NumBoxes; i++)
        data->write((const char*)&Boxes[i].LastUpdatePos, 0x10);
    data->write((const char*)&NumFocusInstances, 4);
    for (int j = 0; j < NumFocusInstances; j++)
        data->writeReplayInstance(FocusInstances[j]);
}
#endif
