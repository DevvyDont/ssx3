#include "vtable.h"
#include "common.h"
#include "world/worldrecords.h"
#include "ai/rider.h"
#include "intersect/bxnash.h"
#include "world/worldview.h"
#include "object/animframe.h"
#include "bx/appman.h"
#include "object/animdeltanode.h"
#include "object/railmannode.h"
#include "object/animcombonode.h"
#include "object/splinemodifier.h"
#include "object/physicsmodifier.h"
#include "replay/bxreplayframe.h"
#include "world/worldcache.h"
#include "world/world.h"
#include "render/particle.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "util/objectinterface.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_cRailManNode1);
#ifdef SKIP_ASM
extern void* cRailManNode_ActiveNode;

/**
 * Constructs the rail manager node (node type 18) and makes it the active one.
 *
 * Runs the sort-node constructor cSortObjNode_cSortObjNode1, installs cRailManNode_vtbl, sets all 128 rail slots (+0x18) to -1,
 * stores itself in cRailManNode_ActiveNode (the active rail manager) and clears the slots again.
 *
 * @param bucket  update bucket
 */
cRailManNode::cRailManNode(int bucket) : cSortObjNode(bucket, ATYPE_RAILMAN)
{
    int i;
    cRailManNode_ActiveNode = ((void*)this);
    for (i = 0; i < 0x80; i++) {
        RailInfo[i].RailRID = tResourceID::Invalid();
    }
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_cRailManNode);
#ifdef SKIP_ASM
/**
 * Rebuilds the rail manager node from a replay frame and disables again every rail it had disabled.
 *
 * After the cSortObjNode replay constructor and its vtable, the 128 rail slots (+0x18, On Tour RailInfo) are
 * set to -1, the node becomes the active one (cRailManNode_ActiveNode, On Tour ActiveNode) and the 0x200 bytes of slots
 * are read from the frame. cRailManNode_disableRail (On Tour disableRail) takes each used slot's spline segments out of
 * the Nash rail-space octree.
 *
 * @param bucket  bucket index, passed on to the cSortObjNode constructor
 * @param stream  replay frame to read from (On Tour cBxReplayFrame*)
 */
cRailManNode::cRailManNode(int bucket, cBxReplayFrame* stream) : cSortObjNode(bucket, stream)
{
    int i;
    cRailManNode_ActiveNode = (this);
    stream->read((char*)&RailInfo[0], 0x200);
    for (i = 0; i < 0x80; i++) {
        if (RailInfo[i].RailRID != tResourceID::Invalid()) {
            disableRail(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmannode", _$_12cRailManNode);
#ifdef SKIP_ASM
extern "C" void cRailManNode_enableRail(cRailManNode* self, int idx);

/**
 * Destroys the rail manager node: re-enables every rail it disabled and clears the active-node pointer; the
 * cSortObjNode part does the rest and frees it when asked.
 *
 * enableRail (On Tour enableRail) puts each used slot's spline segments back into the Nash rail-space octree and frees
 * the slot; then cRailManNode_ActiveNode (On Tour ActiveNode) is cleared.
 */
cRailManNode::~cRailManNode()
{
    int i;
    for (i = 0; i < 0x80; i++) {
        if (RailInfo[i].RailRID != tResourceID::Invalid()) {
            enableRail(i);
        }
    }
    cRailManNode_ActiveNode = 0;
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_unloadSection);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// The manager by its RailInfo words: the word test adds the index first (i * 4 + manager), as retail does, and the
// section byte is read apart from it (RailInfo[i] for both shares one address).
struct sMpSlot_8700 {
    unsigned char kind;
    unsigned char pad[3];
};

struct sMpMgr_8700 {
    char pad[0x18];
    sMpSlot_8700 slots[128];
};
#else
extern cRailManNode* cRailManNode_ActiveNode_8700 __asm__("cRailManNode_ActiveNode");   // typed
#endif /* RETAIL_VTABLES */

/**
 * Re-enables every disabled rail of a world section and frees its slot.
 *
 * With an active rail manager (cRailManNode_ActiveNode), each used slot whose id has this section calls cRailManNode_enableRail.
 * cGame_sectionUnloading calls it with the unloading section.
 *
 * @param kind  world section id
 */
extern "C" void cRailManNode_unloadSection(int kind)
{
    int i;
    if (cRailManNode_ActiveNode != 0) {
        for (i = 0; i < 0x80; i++) {
#if RETAIL_VTABLES
            sMpMgr_8700* railMan = (sMpMgr_8700*)cRailManNode_ActiveNode;
            if (((unsigned int*)((char*)railMan + 0x18))[i] != tResourceID::kInvalidRID
                && railMan->slots[i].kind == kind) {
                ((cRailManNode*)railMan)->enableRail(i);
            }
#else
            cRailManNode* railMan = cRailManNode_ActiveNode_8700;
            if (railMan->RailInfo[i].RailRID != tResourceID::Invalid()
                && railMan->RailInfo[i].RailRID.m_bfRID.m_uiSectionID == kind) {
                railMan->enableRail(i);
            }
#endif /* RETAIL_VTABLES */
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_disableRail);
#ifdef SKIP_ASM
struct sMpCell_8780 {
    int level;
    int x, y, z;
};
struct sMpNode_8780 {
    sMpNode_8780* child[2][2][2];   // 0x00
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
struct sMpRoot_8780 {
    sMpCell_8780 cell;
    sMpNode_8780* node;
};
extern "C" void nash_Nash_findkey(void* out, const void* box);

static inline void* refToPtr_8780(unsigned int p)
{
    return (void*)(p << 2);
}

// The record in slot uid of a section table's type list: the tag keeps its address >> 2 (0 = not loaded).
static inline void* lookup_8780(cWorldCacheTable* table, int type, unsigned int uid)
{
    unsigned int p = table->m_pCacheTable[type].m_pDataTag[uid].m_bfuiMemLoc;
    if (p == 0) {
        return 0;
    }
    return refToPtr_8780(p);
}

// The spline record @p rid names (cache type 8), or 0 when its section or record is not loaded.
static inline tSplineRecord* splineRecord_8780(const tResourceID& rid, cWorld* world)
{
    unsigned int id = rid.m_uiRID;
    cWorldCacheTable* table = world->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    return (tSplineRecord*)lookup_8780(table, 8, id >> 8);
}

static inline sMpRoot_8780* findRoot_8780(char* w, int x, int y, int z)
{
    sMpRoot_8780* r = (sMpRoot_8780*)w;
    sMpRoot_8780* rx = x >= 0 ? r : r + 4;
    sMpRoot_8780* ry = y >= 0 ? rx : rx + 2;
    sMpRoot_8780* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_8780(char* vw, void* item, const tBoundBox* box)
{
    cBXNash* w = (cBXNash*)vw;
    (*(int*)&w->deletecount)++;
    sMpCell_8780 c;
    nash_Nash_findkey(&c, box);
    sMpRoot_8780* r = findRoot_8780(((char*)w), c.x, c.y, c.z);
    ((nash_Cell*)r->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)&r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

/**
 * Takes a rail out of collision by removing its segments from the world space hash.
 *
 * Looks up the spline of rail slot idx (+0x18) and, for each of its segments (next +0x64), removes the segment from the
 * space hash using its box (+0x6C..+0x80): nash_Nash_findkey, nash_Cell_remnode on list 2, and deletes an octant that
 * becomes empty.
 *
 * @param idx  rail slot index
 */
// Removes every particle node of slot 'idx' from the world's spatial tree.
void cRailManNode::disableRail(int idx)
{
    tResourceID ref = RailInfo[idx].RailRID;
    tSplineRecord* spline = splineRecord_8780(ref, (cWorld*)cObjectInterface_getWorld());
    tSplineSegmentRecord* node = spline->m_HeaderSeg;
    for (int i = 0; i < spline->m_iNumSegments; i++) {
        tBoundBox box;
        (*(&box.MinPoint)).x = node->m_fvMin.m[0];
        (*(&box.MinPoint)).y = node->m_fvMin.m[1];
        (*(&box.MinPoint)).z = node->m_fvMin.m[2];
        (*(&box.MinPoint)).w = 1.0f;
        (*(&box.MaxPoint)).x = node->m_fvMax.m[0];
        (*(&box.MaxPoint)).y = node->m_fvMax.m[1];
        (*(&box.MaxPoint)).z = node->m_fvMax.m[2];
        (*(&box.MaxPoint)).w = 1.0f;
        remove_8780((char*)cObjectInterface_getNash(), node, &box);
        node = (tSplineSegmentRecord*)node->m_NextSeg;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_enableRail);
#ifdef SKIP_ASM
struct sMpCell_8998 {
    int level;
    int x, y, z;
};
struct sMpRoot_8998 {
    sMpCell_8998 cell;
    void* node;
};

static inline void* refToPtr_8998(unsigned int p)
{
    return (void*)(p << 2);
}

// The record in slot uid of a section table's type list: the tag keeps its address >> 2 (0 = not loaded).
static inline void* lookup_8998(cWorldCacheTable* table, int type, unsigned int uid)
{
    unsigned int p = table->m_pCacheTable[type].m_pDataTag[uid].m_bfuiMemLoc;
    if (p == 0) {
        return 0;
    }
    return refToPtr_8998(p);
}

// The spline record @p rid names (cache type 8), or 0 when its section or record is not loaded.
static inline tSplineRecord* splineRecord_8998(const tResourceID& rid, cWorld* world)
{
    unsigned int id = rid.m_uiRID;
    cWorldCacheTable* table = world->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    return (tSplineRecord*)lookup_8998(table, 8, id >> 8);
}

static inline sMpRoot_8998* findRoot_8998(char* w, int x, int y, int z)
{
    sMpRoot_8998* r = (sMpRoot_8998*)w;
    sMpRoot_8998* rx = x >= 0 ? r : r + 4;
    sMpRoot_8998* ry = y >= 0 ? rx : rx + 2;
    sMpRoot_8998* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void insert_8998(char* w, void* item, const tBoundBox* box)
{
    sMpCell_8998 c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot_8998(w, c.x, c.y, c.z))->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

/**
 * Puts a rail back into collision by reinserting its segments into the world space hash, then frees its slot.
 *
 * For each segment of the spline in slot idx it adds the segment to the space hash by its box (nash_Octant_addnode,
 * list 2), then sets the slot to -1.
 *
 * @param idx  rail slot index
 */
// Re-inserts every particle node of slot 'idx' into the world's spatial tree, then frees the slot.
void cRailManNode::enableRail(int idx)
{
    tResourceID ref = RailInfo[idx].RailRID;
    tSplineRecord* spline = splineRecord_8998(ref, (cWorld*)cObjectInterface_getWorld());
    tSplineSegmentRecord* node = spline->m_HeaderSeg;
    for (int i = 0; i < spline->m_iNumSegments; i++) {
        tBoundBox box;
        (*(&box.MinPoint)).x = node->m_fvMin.m[0];
        (*(&box.MinPoint)).y = node->m_fvMin.m[1];
        (*(&box.MinPoint)).z = node->m_fvMin.m[2];
        (*(&box.MinPoint)).w = 1.0f;
        (*(&box.MaxPoint)).x = node->m_fvMax.m[0];
        (*(&box.MaxPoint)).y = node->m_fvMax.m[1];
        (*(&box.MaxPoint)).z = node->m_fvMax.m[2];
        (*(&box.MaxPoint)).w = 1.0f;
        insert_8998((char*)cObjectInterface_getNash(), node, &box);
        node = (tSplineSegmentRecord*)node->m_NextSeg;
    }
    RailInfo[idx].RailRID = tResourceID::Invalid();
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_addRail);
#ifdef SKIP_ASM
extern cRailManNode* cRailManNode_ActiveNode_mgr8B28 __asm__("cRailManNode_ActiveNode");

/**
 * Switches a rail (spline) off or back on, creating the rail manager on first use.
 *
 * Creates the manager if cRailManNode_ActiveNode is 0 (536 bytes "RailMan", bucket 1). Finds the slot holding key, or else the first
 * free one. Switching off a rail that is already off, or on a rail that is not off, does nothing; otherwise the slot
 * takes key and cRailManNode_enableRail (on) or cRailManNode_disableRail (off) runs. Nothing happens when all 128 slots are used.
 *
 * @param key  spline id of the rail
 * @param add  nonzero to switch the rail back on, 0 to switch it off
 */
extern "C" void cRailManNode_addRail(tResourceID key, int add)
{
    if (cRailManNode_ActiveNode == 0) {
        new ("RailMan", 0x20000000, 0) cRailManNode(1);
    }
    tRailInfo kFree;
    int idx = cRailManNode::kNoSlot;
    for (int i = 0; i < 128; i++) {
        if (idx == cRailManNode::kNoSlot && cRailManNode_ActiveNode_mgr8B28->RailInfo[i].RailRID == kFree.RailRID) {
            idx = i;
        }
        if (cRailManNode_ActiveNode_mgr8B28->RailInfo[i].RailRID == key) {
            idx = i;
            goto found;
        }
    }
found:
    cRailManNode* mgr = cRailManNode_ActiveNode_mgr8B28;
    if (idx != cRailManNode::kNoSlot) {
        tRailInfo& railSlot = mgr->RailInfo[idx];
        if (railSlot.RailRID == key) {
            if (add == 0) {
                return;
            }
        } else if (add != 0) {
            return;
        }
        mgr->RailInfo[idx].RailRID = key;
        if (add != 0) {
            mgr->enableRail(idx);
        } else {
            mgr->disableRail(idx);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmannode", cRailManNode_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes a rail-manager node's state to a replay frame.
 *
 * Writes the sort-object part with cSortObjNode_writeToReplayFrame(), then the 0x200 bytes at offset 0x18
 * through the stream's write virtual (slot 1).
 *
 * @param stream  replay stream to write to
 */
void cRailManNode::writeToReplayFrame(cBxReplayFrame* stream)
{
    cSortObjNode::writeToReplayFrame(stream);
    stream->write((const char*)&RailInfo, 0x200);
}
#endif
