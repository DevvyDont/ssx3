#include "vtable.h"
#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rider.h"
#include "object/movenode.h"
#include "world/worldrecords.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "intersect/bxnash.h"
#include "ui/uithing.h"
#include "world/worldview.h"
#include "object/splinemodifier.h"
#include "object/raillink.h"
#include "object/multisplinemodifier.h"
#include "object/railmodifier.h"
#include "render/ps2graphicsman.h"
#include "replay/bxreplayframe.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "placementnew.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "util/objectinterface.h"
#include "bx/math3d.h"
#include "world/wctag.h"
#include "minmax.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/railspacenode.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "bx/memnew.h"
#include "render/lightman.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void nash_Nash_findkey(void* out, const void* box);
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailLink_add);
#ifdef SKIP_ASM
/**
 * Links a rail link into the list right after this one.
 *
 * Sets node->Prev to this and node->Next to this->Next (whose Prev becomes @p node), then this->Next to @p
 * node; called on a list head, it adds at the front.
 *
 * @param node  the link to insert (On Tour cRailLink* effect)
 */
void cRailLink::add(cRailLink* node)
{
    cRailLink* head = Next;
    if (head != 0) {
        head->Prev = node;
    }
    node->Prev = this;
    node->Next = Next;
    Next = node;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailLink_append);
#ifdef SKIP_ASM
/**
 * Appends a rail link to the end of the chain this link belongs to.
 *
 * Follows the Next links from this link to the last node and attaches @p other after it, clearing other->Next.
 *
 * @param other  link to append
 */
void cRailLink::append(cRailLink* other)
{
    cRailLink* link = this;
    while (link->Next != 0) {
        link = link->Next;
    }
    other->Next = 0;
    other->Prev = link;
    link->Next = other;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailLink_unlink);
#ifdef SKIP_ASM
/**
 * Removes this link from its rail list.
 *
 * Points the next link's Prev at this link's Prev and the previous link's Next at this link's Next (each only when
 * present), then clears both of this link's pointers. The twin of cEffectLink_unlink for effect links.
 */
void cRailLink::unlink()
{
    if (Next != 0) {
        Next->Prev = Prev;
    }
    if (Prev != 0) {
        Prev->Next = Next;
    }
    Next = 0;
    Prev = 0;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_cRailModifier);
#ifdef SKIP_ASM
extern "C" void cRailModifier_updateBoundBox(cRailModifier* self);

struct sSmCell_B708 {
    int level;
    int x, y, z;
};
struct sSmNode_B708 {
    sSmNode_B708* child[2][2][2];   // 0x00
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
struct sSmRoot_B708 {
    sSmCell_B708 cell;              // 0x00
    sSmNode_B708* node;             // 0x10
};
static inline sSmRoot_B708* findRoot_B708(char* w, int x, int y, int z)
{
    sSmRoot_B708* r = (sSmRoot_B708*)w;
    sSmRoot_B708* rx = x >= 0 ? r : r + 4;
    sSmRoot_B708* ry = y >= 0 ? rx : rx + 2;
    sSmRoot_B708* rz = z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_B708(char* w, void* item, const tBoundBox* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_B708 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_B708* r = findRoot_B708(w, c.x, c.y, c.z);
    ((nash_Cell*)r->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)&r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_B708(char* w, void* item, const tBoundBox* box)
{
    sSmCell_B708 c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot_B708(w, c.x, c.y, c.z))->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

static inline tSplineRecord* toTrack_B708(unsigned int p)
{
    return (tSplineRecord*)(p << 2);
}

static inline tSplineRecord* refToTrack_B708(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_B708(p);
}

// The spline record a resource id names (world cache type 8), or 0 when its section is not loaded.
static inline tSplineRecord* splineRecord_B708(const unsigned int& id)
{
    cWorld* world = (cWorld*)cObjectInterface_getWorld();
    cWorldCacheTable* table = world->m_pWorldCache->m_pSectionCacheTable[id & 0xFF];
    if (table == 0) {
        return 0;
    }
    return refToTrack_B708(*(unsigned int*)&table->m_pCacheTable[8].m_pDataTag[id >> 8]);
}

static inline tBoundBox getBox_B708(const tInstanceRecord* m)
{
    tBoundBox b;
    (*(&b.MinPoint)).x = m->m_fvMin.m[0];
    (*(&b.MinPoint)).y = m->m_fvMin.m[1];
    (*(&b.MinPoint)).z = m->m_fvMin.m[2];
    (*(&b.MinPoint)).w = 1.0f;
    (*(&b.MaxPoint)).x = m->m_fvMax.m[0];
    (*(&b.MaxPoint)).y = m->m_fvMax.m[1];
    (*(&b.MaxPoint)).z = m->m_fvMax.m[2];
    (*(&b.MaxPoint)).w = 1.0f;
    return b;
}

static inline void setBox_B708(char* self, tBoundBox b)
{
    *(tBoundBox*)(self + 0x10) = b;
}

#if RETAIL_VTABLES
/**
 * Builds a rail modifier for an instance's rail spline and puts it in the Nash rail-space octree in place of
 * the spline's segments.
 *
 * Takes SplineId and Mesh from @p desc. When the instance's node has no bound box (slot 44, hasBoundBox),
 * BoundBox is the record's box (+0x60 to +0x74) grown by 100. cRailModifier_buildXform() makes the transform
 * and space node, cRailModifier_updateBoundBox() refreshes the box and Node is inserted into octree list 2,
 * from which every segment of the spline is then removed.
 *
 * @param desc   the rail data (On Tour const tAddRailData&: SplineId +0x4, Mesh +0x8)
 * @param model  the instance the rail belongs to (On Tour tInstanceRecord* inst)
 * @return @p self
 */
extern "C" char* cRailModifier_cRailModifier(cRailModifier* self, tAddRailData* desc, tInstanceRecord* model)
{
    tBoundBox* box = ((&self->BoundBox));
    self->SplineId = 0xFFFFFFFF;
    VPTR_OF(cRailLink, self) = (void**)cRailModifier_vtbl;
    self->Next = 0;
    self->Prev = 0;
    self->Instance = (tInstanceRecord*)model;
    self->SplineId = desc->SplineId;
    self->Mesh = desc->Mesh;
    cInstanceNode* modelObj = model->m_pActiveNode;
    if (modelObj->hasBoundBox() == 0) {
        tInstanceRecord* instModel = self->Instance;
        tBoundBox bounds;
        (*(&bounds.MinPoint)).x = instModel->m_fvMin.m[0];
        (*(&bounds.MinPoint)).y = instModel->m_fvMin.m[1];
        (*(&bounds.MinPoint)).z = instModel->m_fvMin.m[2];
        (*(&bounds.MinPoint)).w = 1.0f;
        (*(&bounds.MaxPoint)).x = instModel->m_fvMax.m[0];
        (*(&bounds.MaxPoint)).y = instModel->m_fvMax.m[1];
        (*(&bounds.MaxPoint)).z = instModel->m_fvMax.m[2];
        (*(&bounds.MaxPoint)).w = 1.0f;
        setBox_B708(((char*)self), bounds);
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceNoClobber((*(&(((&self->BoundBox)))->MinPoint)), margin);
        Vec4AddInPlaceNoClobber((*(&(((&self->BoundBox)))->MaxPoint)), margin);
    }
    self->buildXform();
    self->updateBoundBox();
    insert_B708((char*)cObjectInterface_getNash(), self->Node, box);
    tSplineRecord* track = splineRecord_B708(self->SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        (*(&bounds.MinPoint)).x = seg->m_fvMin.m[0];
        (*(&bounds.MinPoint)).y = seg->m_fvMin.m[1];
        (*(&bounds.MinPoint)).z = seg->m_fvMin.m[2];
        (*(&bounds.MinPoint)).w = 1.0f;
        (*(&bounds.MaxPoint)).x = seg->m_fvMax.m[0];
        (*(&bounds.MaxPoint)).y = seg->m_fvMax.m[1];
        (*(&bounds.MaxPoint)).z = seg->m_fvMax.m[2];
        (*(&bounds.MaxPoint)).w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
    return ((char*)self);
}
#else
/**
 * Builds a rail modifier for an instance's rail spline and puts it in the Nash rail-space octree in place of
 * the spline's segments.
 *
 * Takes SplineId and Mesh from @p desc. When the instance's node has no bound box (hasBoundBox), BoundBox is the
 * record's box grown by 100. buildXform() makes the transform and space node, updateBoundBox() refreshes the box and
 * Node is inserted into octree list 2, from which every segment of the spline is then removed.
 *
 * @param desc   the rail data (On Tour const tAddRailData&)
 * @param model  the instance the rail belongs to (On Tour tInstanceRecord* inst)
 */
cRailModifier::cRailModifier(tAddRailData* desc, tInstanceRecord* model)
{
    SplineId = 0xFFFFFFFF;
    Next = 0;
    Prev = 0;
    Instance = model;
    SplineId = desc->SplineId;
    Mesh = desc->Mesh;
    cInstanceNode* modelObj = model->m_pActiveNode;
    if (modelObj->hasBoundBox() == 0) {
        BoundBox = getBox_B708(Instance);
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceNoClobber(BoundBox.MinPoint, margin);
        Vec4AddInPlaceNoClobber(BoundBox.MaxPoint, margin);
    }
    buildXform();
    updateBoundBox();
    insert_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    tSplineRecord* track = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (cMoveNode's add-rail path).
 *
 * @param self  memory for the modifier
 * @param desc  the rail data
 * @param model  the instance the rail belongs to
 * @return the rail modifier (@p self)
 */
extern "C" char* cRailModifier_cRailModifier(cRailModifier* self, tAddRailData* desc, tInstanceRecord* model)
{
    return (char*)new (self) cRailModifier(desc, model);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_cRailModifier1);
#ifdef SKIP_ASM
struct sSmBox_BA88 {
    t4Vector min;
    t4Vector max;
};
struct sSmCell_BA88 {
    int level;
    int x, y, z;
};
struct sSmNode_BA88 {
    sSmNode_BA88* child[2][2][2];   // 0x00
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
struct sSmRoot_BA88 {
    sSmCell_BA88 cell;              // 0x00
    sSmNode_BA88* node;             // 0x10
};
struct sSmSeg_BA88 {
    char pad0[0x64];
    sSmSeg_BA88* next;              // 0x64
    char pad68[4];
    float minx, miny, minz;         // 0x6C
    float maxx, maxy, maxz;         // 0x78
};
struct sSmTrack_BA88 {
    char pad0[0x20];
    int count;                      // 0x20
    sSmSeg_BA88* first;             // 0x24
};
struct sSmSet_BA88 {
    char pad0[0x44];
    unsigned int* refs;             // 0x44
};
struct sSmWorld_BA88 {
    char pad0[0x8];
    sSmSet_BA88** sets;             // 0x8
};


static inline sSmRoot_BA88* findRoot_BA88(char* w, const sSmCell_BA88& c)
{
    sSmRoot_BA88* r = (sSmRoot_BA88*)w;
    sSmRoot_BA88* rx = c.x >= 0 ? r : r + 4;
    sSmRoot_BA88* ry = c.y >= 0 ? rx : rx + 2;
    sSmRoot_BA88* rz = c.z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_BA88(char* w, void* item, const sSmBox_BA88* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_BA88 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_BA88* r = findRoot_BA88(w, c);
    ((nash_Cell*)r->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)&r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_BA88(char* w, void* item, const sSmBox_BA88* box)
{
    sSmCell_BA88 c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot_BA88(w, c))->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

static inline sSmTrack_BA88* toTrack_BA88(unsigned int p)
{
    return (sSmTrack_BA88*)(p << 2);
}

static inline sSmTrack_BA88* refToTrack_BA88(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_BA88(p);
}

struct sSmRef_BA88 {
    unsigned int id;

    sSmTrack_BA88* get()
    {
        sSmSet_BA88* set = (*(sSmWorld_BA88**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return refToTrack_BA88(set->refs[id >> 8]);
    }
};

/**
 * Rebuilds a rail modifier from a replay frame and puts it back in the Nash rail-space octree in place of its
 * spline's segments.
 *
 * Reads the 0x30-byte state (BoundBox, SplineId, Mesh at +0x10) and the instance (readReplayInstance),
 * rebuilds the transform and space node with cRailModifier_buildXform(), inserts Node under the stored
 * BoundBox (octree list 2) and removes the spline's segments from that list. The box is not recomputed.
 *
 * @param src  replay frame to read from (On Tour cBxReplayFrame*)
 * @return @p self
 */
char* cRailModifier::cRailModifier1(cBxReplayFrame* src)
{
#if RETAIL_VTABLES
    SplineId = 0xFFFFFFFF;
    VPTR_OF(cRailLink, this) = (void**)cRailModifier_vtbl;
    Next = 0;
    Prev = 0;
    src->read((char*)&BoundBox, 0x30);
    Instance = src->readReplayInstance();
    buildXform();
    insert_BA88((char*)cObjectInterface_getNash(), Node, (sSmBox_BA88*)(&BoundBox));
    sSmTrack_BA88* track = ((sSmRef_BA88*)(&SplineId))->get();
    sSmSeg_BA88* seg = track->first;
    for (int i = 0; i < track->count; i++) {
        sSmBox_BA88 segBox;
        segBox.min.x = seg->minx;
        segBox.min.y = seg->miny;
        segBox.min.z = seg->minz;
        segBox.min.w = 1.0f;
        segBox.max.x = seg->maxx;
        segBox.max.y = seg->maxy;
        segBox.max.z = seg->maxz;
        segBox.max.w = 1.0f;
        remove_BA88((char*)cObjectInterface_getNash(), seg, &segBox);
        seg = seg->next;
    }
    return ((char*)this);
#else
    return (char*)new (this) cRailModifier(src);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: the constructor retail's cRailModifier1 is the out-of-line form of. Reads the 48-byte state (BoundBox,
 * SplineId, Mesh) and the instance from the replay frame, rebuilds the transform and space node with buildXform(),
 * inserts Node under the stored BoundBox (octree list 2) and removes the spline's segments from that list. The box
 * is not recomputed.
 *
 * @param src  replay frame to read from (On Tour cBxReplayFrame*)
 */
cRailModifier::cRailModifier(cBxReplayFrame* src)
{
    SplineId = 0xFFFFFFFF;
    Next = 0;
    Prev = 0;
    src->read((char*)&BoundBox, 48);
    Instance = src->readReplayInstance();
    buildXform();
    insert_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    tSplineRecord* track = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = track->m_HeaderSeg;
    for (int i = 0; i < track->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        remove_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier__cRailModifier);
#ifdef SKIP_ASM
struct sSmBox_BD70 {
    t4Vector min;
    t4Vector max;
};
struct sSmCell_BD70 {
    int level;
    int x, y, z;
};
struct sSmNode_BD70 {
    sSmNode_BD70* child[2][2][2];   // 0x00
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
struct sSmRoot_BD70 {
    sSmCell_BD70 cell;              // 0x00
    sSmNode_BD70* node;             // 0x10
};
struct sSmSeg_BD70 {
    char pad0[0x64];
    sSmSeg_BD70* next;              // 0x64
    char pad68[4];
    float minx, miny, minz;         // 0x6C
    float maxx, maxy, maxz;         // 0x78
};
struct sSmTrack_BD70 {
    char pad0[0x20];
    int count;                      // 0x20
    sSmSeg_BD70* first;             // 0x24
};
struct sSmSet_BD70 {
    char pad0[0x44];
    unsigned int* refs;             // 0x44
};
struct sSmWorld_BD70 {
    char pad0[0x8];
    sSmSet_BD70** sets;             // 0x8
};


static inline sSmRoot_BD70* findRoot_BD70(char* w, const sSmCell_BD70& c)
{
    sSmRoot_BD70* r = (sSmRoot_BD70*)w;
    sSmRoot_BD70* rx = c.x >= 0 ? r : r + 4;
    sSmRoot_BD70* ry = c.y >= 0 ? rx : rx + 2;
    sSmRoot_BD70* rz = c.z >= 0 ? ry : ry + 1;
    return rz;
}

static inline void remove_BD70(char* w, void* item, const sSmBox_BD70* box)
{
    (*(int*)(w + 0xA0))++;
    sSmCell_BD70 c;
    nash_Nash_findkey(&c, box);
    sSmRoot_BD70* r = findRoot_BD70(w, c);
    ((nash_Cell*)r->node)->remnode(2, (nash_Node*)item, (const nash_CellKey*)&c, (const nash_CellKey*)&r->cell);
    if (r->node->empty()) {
        operator_delete((int*)r->node);
        r->node = 0;
    }
}

static inline void insert_BD70(char* w, void* item, const sSmBox_BD70* box)
{
    sSmCell_BD70 c;
    nash_Nash_findkey(&c, box);
    ((nash_Octant*)findRoot_BD70(w, c))->addnode(2, (nash_Node*)item, (nash_CellKey*)&c);
}

static inline sSmTrack_BD70* toTrack_BD70(unsigned int p)
{
    return (sSmTrack_BD70*)(p << 2);
}

static inline sSmTrack_BD70* refToTrack_BD70(WC_TAG_ARG v)
{
    unsigned int p = WC_TAG_LOC(v);
    if (p == 0) {
        return 0;
    }
    return toTrack_BD70(p);
}

struct sSmRef_BD70 {
    unsigned int id;

    sSmTrack_BD70* get()
    {
        sSmSet_BD70* set = (*(sSmWorld_BD70**)cObjectInterface_getWorld())->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return refToTrack_BD70(set->refs[id >> 8]);
    }
};

#if RETAIL_VTABLES
// cRailLink::unlink under its C name, for the hand-written destructor below.

/**
 * Destroys a rail modifier: takes its rail-space node out of the Nash octree, re-inserts the spline's segments and
 * unlinks the rail.
 *
 * Removes Node from Nash with the rail's bound box (+0x10) and frees it, then inserts every segment of the rail's
 * spline (the reference at +0x30) back into Nash with its own segment box (w = 1.0). Restores the cRailLink_vtbl
 * base, unlinks the rail from its list (cRailLink_unlink, On Tour cRailLink::unlink) and frees the object when bit 0
 * of @p flags is set.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cRailModifier__cRailModifier(cRailModifier* self, int flags)
{
    VPTR_OF(cRailLink, self) = (void**)cRailModifier_vtbl;
    remove_BD70((char*)cObjectInterface_getNash(), self->Node, (sSmBox_BD70*)(&self->BoundBox));
    operator_delete((int*)self->Node);
    sSmTrack_BD70* spline = ((sSmRef_BD70*)(&self->SplineId))->get();
    sSmSeg_BD70* seg = spline->first;
    for (int i = 0; i < spline->count; i++) {
        sSmBox_BD70 segBox;
        segBox.min.x = seg->minx;
        segBox.min.y = seg->miny;
        segBox.min.z = seg->minz;
        segBox.min.w = 1.0f;
        segBox.max.x = seg->maxx;
        segBox.max.y = seg->maxy;
        segBox.max.z = seg->maxz;
        segBox.max.w = 1.0f;
        insert_BD70((char*)cObjectInterface_getNash(), seg, &segBox);
        seg = seg->next;
    }
    VPTR_OF(cRailLink, self) = (void**)cRailLink_vtbl;
    self->unlink();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys a rail modifier: takes its rail-space node out of the Nash octree, re-inserts the spline's segments and
 * unlinks the rail.
 *
 * Removes Node from Nash with the rail's bound box and frees it, then inserts every segment of the rail's spline back
 * into Nash with its own segment box (w = 1.0). The cRailLink destructor then unlinks the rail from its list.
 */
cRailModifier::~cRailModifier()
{
    remove_B708((char*)cObjectInterface_getNash(), Node, &BoundBox);
    operator_delete((int*)Node);
    tSplineRecord* spline = splineRecord_B708(SplineId);
    tSplineSegmentRecord* seg = spline->m_HeaderSeg;
    for (int i = 0; i < spline->m_iNumSegments; i++) {
        tBoundBox bounds;
        bounds.MinPoint.x = seg->m_fvMin.m[0];
        bounds.MinPoint.y = seg->m_fvMin.m[1];
        bounds.MinPoint.z = seg->m_fvMin.m[2];
        bounds.MinPoint.w = 1.0f;
        bounds.MaxPoint.x = seg->m_fvMax.m[0];
        bounds.MaxPoint.y = seg->m_fvMax.m[1];
        bounds.MaxPoint.z = seg->m_fvMax.m[2];
        bounds.MaxPoint.w = 1.0f;
        insert_B708((char*)cObjectInterface_getNash(), seg, &bounds);
        seg = seg->m_NextSeg;
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_updateBoundBox);
#ifdef SKIP_ASM
/**
 * Refreshes a rail modifier's bound box from its instance node's box, grown by 100 on each side.
 *
 * Only when the instance's node (record +0xC) has a bound box (slot 44, hasBoundBox): BoundBox (+0x10)
 * becomes the node's getBoundBox (slot 45) result minus 100 at min and plus 100 at max. Otherwise the box is
 * left as it is.
 */
void cRailModifier::updateBoundBox()
{
    cInstanceNode* ownerObj = Instance->m_pActiveNode;
    if (ownerObj->hasBoundBox()) {
        ownerObj = Instance->m_pActiveNode;
        const tBoundBox* bounds = ownerObj->getBoundBox();
        (*(&BoundBox)) = *bounds;
        t4Vector margin;
        margin.x = 100.0f;
        margin.y = 100.0f;
        margin.z = 100.0f;
        margin.w = 0.0f;
        Vec4SubInPlaceSplitNoReorder((*(&(*(&BoundBox)).MinPoint)), margin);
        Vec4AddInPlaceSplitNoReorder((*(&(*(&BoundBox)).MaxPoint)), margin);
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_buildXform);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// PORT: PS2-only VU0 inline asm (vector * matrix, row-vector convention).
static inline t4Vector vu0MtxMul_C0E8(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2         $vf8, %1\n"
        "lqc2         $vf4, 0x0(%2)\n"
        "lqc2         $vf5, 0x10(%2)\n"
        "lqc2         $vf6, 0x20(%2)\n"
        "lqc2         $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "r"(m)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}


struct sLink_C0E8 {
    int next;               // 0x0
    char pad_0x4[0x8];
    t4Matrix* mat;         // 0xC

    // next at the end of a mesh's link chain (name ours): [U] buildXform multiplies link matrices until it reads -1.
    enum { kNoNext = -1 };
};

struct sLinkTbl_C0E8 {
    char pad_0x0[0x8];
    sLink_C0E8* links;      // 0x8
};

struct sModel_C0E8 {
    char pad_0x0[0x10];
    t4Matrix mat;          // 0x10
    char pad_0x50[0x30];
    sLinkTbl_C0E8* tbl;     // 0x80
    float scale;            // 0x84
};



static inline t4Vector row_C0E8(const t4Matrix* m, int i)
{
    return m->row[i];
}

/**
 * Builds a rail modifier's world-to-rail transform and creates its rail node.
 *
 * The rail's frame is the instance's world matrix or, for a mesh index (Mesh) of 0 or more, that mesh's
 * chain of link matrices (translations scaled by the instance scale) times the world matrix. The inverse
 * (transposed rotation, rotated negative translation) is stored in XForm. Then allocates a 0x10-byte
 * "RailNode" (cRailSpaceNode: type 2, Rail pointing back here) as Node.
 */
void cRailModifier::buildXform()
{
    sModel_C0E8* model = ((sModel_C0E8*)Instance);
    sLink_C0E8* links = model->tbl->links;
    t4Matrix* xform;
    if (Mesh < 0) {
        t4Matrix* selfMat = &XForm;
        Mat4CopyVolatile(selfMat, &model->mat);
        xform = selfMat;
    } else {
        float modelScale = model->scale;
        t4Vector scl;
        scl.x = modelScale;
        scl.y = modelScale;
        scl.z = modelScale;
        scl.w = 1.0f;
        t4Matrix* selfMat = &XForm;
        // links[k].mat / .next read straight off the subscript, k in a local: retail's index-first add, formed once
        int mesh = Mesh;
        Mat4CopyVolatile(selfMat, links[mesh].mat);
        xform = selfMat;
        {
        t4Vector rr;
        t4Vector origin = XForm.row[3];
        rr.x = origin.x * scl.x;
        rr.y = origin.y * scl.y;
        rr.z = origin.z * scl.z;
        rr.w = origin.w * scl.w;
        XForm.row[3] = rr;
        int i = links[mesh].next;
        while (i != sLink_C0E8::kNoNext) {
            t4Matrix* mm = xform;
            t4Matrix productCopy;
            t4Matrix linkMat;
            t4Vector res;
            t4Vector r3b;
            t4Matrix* lm = links[i].mat;
            res = lm->row[0];
            linkMat.row[0] = res;
            res = lm->row[1];
            linkMat.row[1] = res;
            res = lm->row[2];
            linkMat.row[2] = res;
            r3b = lm->row[3];
            res.x = r3b.x * scl.x;
            res.y = r3b.y * scl.y;
            res.z = r3b.z * scl.z;
            res.w = r3b.w * scl.w;
            linkMat.row[3] = res;
            t4Matrix product;
            t4Matrix* pt2 = &productCopy;
            t4Matrix* pt = &product;
            Mat4MulVolatile(pt, &linkMat, mm);
            Mat4CopyVolatile(pt2, pt);
            Mat4CopyVolatile(mm, pt2);
            i = links[i].next;
        }
        }
        t4Matrix worldCopy;
        t4Matrix worldProduct;
        t4Matrix* pt3 = &worldProduct;
        t4Matrix* pt4 = &worldCopy;
        Mat4MulVolatile(pt3, &((sModel_C0E8*)Instance)->mat, xform);
        Mat4CopyVolatile(pt4, &worldProduct);
        Mat4CopyVolatile(xform, pt4);
    }
    float swapValue;
    swapValue = XForm.row[0].y;
    XForm.row[0].y = XForm.row[1].x;
    XForm.row[1].x = swapValue;
    swapValue = XForm.row[0].z;
    XForm.row[0].z = XForm.row[2].x;
    XForm.row[2].x = swapValue;
    swapValue = XForm.row[1].z;
    XForm.row[1].z = XForm.row[2].y;
    XForm.row[2].y = swapValue;
    t4Vector invTranslation = Vec4Scale(row_C0E8(&XForm, 3), -1.0f);
    invTranslation.w = 0.0f;
    invTranslation = vu0MtxMul_C0E8(xform, invTranslation);
    invTranslation.w = 1.0f;
    XForm.row[3] = invTranslation;
    cRailSpaceNode* n = (cRailSpaceNode*)cMemMan_alloc(0x10, "RailNode", 0x20000000, 0);
    n->Rail = this;
    n->type = 2;
    Node = n;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_update);
#ifdef SKIP_ASM
extern "C" void nash_Nash_movenode(void* world, int type, void* node, tBoundBox* box, tBoundBox* old);

/**
 * Recomputes the rail's world bound box and moves its rail-space node in the Nash octree from the old box to the
 * new one.
 *
 * Calls cRailModifier_updateBoundBox, then nash_Nash_movenode(Nash, 2 (the rail space), Node, new box, old box).
 */
void cRailModifier::update()
{
    tBoundBox* box = (&BoundBox);
    tBoundBox old = *(&BoundBox);
    updateBoundBox();
    nash_Nash_movenode(cObjectInterface_getNash(), 2, Node, box, &old);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the rail modifier to a replay frame: the 0x30-byte cRailModifierState (+0x10: BoundBox, SplineId, Mesh)
 * with slot 1, then Instance with slot 5.
 *
 * @param stream  the replay frame to write to (On Tour cBxReplayFrame* data)
 */
void cRailModifier::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((char*)&BoundBox, 0x30);
    stream->writeReplayInstance(Instance);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_getInvMat);
#ifdef SKIP_ASM
extern "C" void cInstanceNode_buildMeshMat(void* model, int bone, t4Matrix* out);

/**
 * Builds the rail's inverse transform: the instance's mesh matrix (cInstanceNode_buildMeshMat, cInstanceNode::buildMeshMat with
 * Instance and Mesh) multiplied with XForm (+0x50), into @p mat.
 *
 * @param mat  receives the matrix (On Tour t4Matrix& mat)
 */
void cRailModifier::getInvMat(t4Matrix& mat)
{
    cInstanceNode_buildMeshMat(Instance, Mesh, &mat);
    t4Matrix* src = (&XForm);
    t4Matrix copy;
    t4Matrix product;
    Mat4MulVolatile(&product, &mat, src);
    Mat4CopyVolatile(&copy, &product);
    Mat4CopyVolatile(&mat, &copy);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_splineIntersect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// 4x4 float matrix indexed as m[row][col] (16-byte aligned; same bytes as t4Matrix).
struct sRmMat44 {
    float m[4][4];
} __attribute__((aligned(16)));



struct sRmSet_C698 {
    char pad_0x00[0x44];
    unsigned int* refs;     // 0x44
};

struct sRmWorld_C698 {
    char pad_0x00[0x8];
    sRmSet_C698** sets;     // 0x8
};

static inline void* refToPtr_C698(unsigned int p)
{
    return (void*)(p << 2);
}

static inline void* lookup_C698(sRmSet_C698* set, unsigned int idx)
{
    unsigned int p = WC_TAG_LOC(set->refs[idx]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_C698(p);
}

struct sRmRef_C698 {
    unsigned int id;

    void* get(sRmWorld_C698* w)
    {
        sRmSet_C698* set = w->sets[id & 0xFF];
        if (set == 0) {
            return 0;
        }
        return lookup_C698(set, id >> 8);
    }
};



// A direction (w = 0); stores w first, like sVec4W in ai/rider.cpp.
struct sRmDir_C698 : t4Vector {
    sRmDir_C698(const float& ax, const float& ay, const float& az)
    {
        w = 0.0f;
        x = ax;
        y = ay;
        z = az;
    }
};

// Power basis (u^3, u^2, u, w) of a cubic parameter u, built up from u.
struct sRmPow_C698 : t4Vector {
    sRmPow_C698(const float& param, const float& aw)
    {
        w = aw;
        z = param;
        y = param * param;
        x = param * y;
    }
};

// Five floats (the golden-section start brackets for the five sample points).
struct sRmF5_C698 {
    float v[5];
};

extern const sRmF5_C698 D_0048E7D8;
extern const sRmF5_C698 D_0048E7F0;


// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_C698(sRmMat44* d, const sRmMat44* a, const sRmMat44* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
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
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    sRmMat44 result;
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
    *d = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMat_C698(sRmMat44* d, const sRmMat44* s)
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
    *d = *s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector * matrix, row-vector convention).
static inline t4Vector vu0MtxMul_C698(const sRmMat44* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2         $vf8, %1\n"
        "lqc2         $vf4, 0x0(%2)\n"
        "lqc2         $vf5, 0x10(%2)\n"
        "lqc2         $vf6, 0x20(%2)\n"
        "lqc2         $vf7, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "r"(m)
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

// Point on a cubic segment at parameter param.
static inline t4Vector evalSeg_C698(const sRmMat44* c, float param)
{
    sRmPow_C698 v(param, 1.0f);
    return vu0MtxMul_C698(c, v);
}

// Tangent of a cubic segment at parameter param.
static inline t4Vector evalTan_C698(const sRmMat44* c, float param)
{
    sRmDir_C698 v(param * (3.0f * param), 2.0f * param, 1.0f);
    return vu0MtxMul_C698(c, v);
}

static inline float clamp_C698(float x, float lo, float hi)
{
    return x >= lo ? MinOf(x, hi) : lo;
}

static inline void resetHit_C698(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    h->Ivel = t4vect_Zero;
    h->Iangvel = t4vect_Zero;
    h->T = 0;
    h->u = 0;
    h->v = 0;
}

/**
 * Finds the point of the rail's spline nearest to a position and records it as a hit when it beats the best so far.
 *
 * Skipped when the spline (SplineId, looked up in the world) shares no bit with @p mask. Each segment's cubic is
 * taken into world space with cRailModifier_getInvMat, sampled at t = 0, 0.25 .. 1 (distance to the nearest point on
 * each chord), and the bracket round the best sample (D_0048E7D8 / D_0048E7F0) is narrowed by up to 24 golden-section
 * steps (until it is within 0.0005). When nothing was found yet or the distance is below
 * @p bestDist, sets @p found and @p bestDist and fills @p out: position, tangent direction (normalised), spline id,
 * Instance, Mesh, t, the spline record and no object. @p box and @p box2 are never read.
 *
 * @param box  the probe's minimum corner (On Tour minBpos); unused
 * @param box2  the probe's maximum corner (On Tour maxBpos); unused
 * @param point  the position to match (On Tour bpos)
 * @param mask  the spline filter mask (On Tour splineFilterMask)
 * @param found  in/out: set to 1 when a hit is recorded (On Tour bool& hit)
 * @param bestDist  in/out: the best distance so far (On Tour float& dist)
 * @param out  receives the hit (On Tour tIntersectInfo* intInfo)
 */
void cRailModifier::splineIntersect(t4Vector* box, t4Vector* box2, const t4Vector* point, unsigned int mask,
                                    int* found, float* bestDist, tIntersectInfo* out)
{
    tSplineRecord* spline = (tSplineRecord*)(*(sRmRef_C698*)&SplineId).get(
            *(sRmWorld_C698**)cObjectInterface_getWorld());
    if ((((unsigned int)spline->m_iFlags) & mask) == 0) {
        return;
    }
    sRmMat44 mat;
    getInvMat(*(t4Matrix*)&mat);
    tSplineSegmentRecord* seg = spline->m_HeaderSeg;
    for (int i = 0; i < spline->m_iNumSegments; i++, seg = seg->m_NextSeg) {
        float tLo = 0.0f;
        float tHi = 1.0f;
        t4Vector pos;
        t4Vector next;
        t4Vector dir;
        sRmMat44 segMat;
        {
            sRmMat44 product;
            vu0MulMat_C698(&product, &mat, &(*(sRmMat44*)&seg->m_fmBasisMat));
            vu0CopyMat_C698(&segMat, &product);
        }
        pos = evalSeg_C698(&segMat, tLo);
        float best = Vec4Length(Vec4Sub(*point, pos));
        int bestIdx = 0;
        int k;
        for (k = 1; k < 5; k++) {
            next = evalSeg_C698(&segMat, k * 0.25f);
            dir = Vec4Sub(next, pos);
            float proj = Vec4Dot(Vec4Sub(*point, pos), dir) / Vec4Dot(dir, dir);
            dir = Vec4Add(pos, Vec4Scale(dir, clamp_C698(proj, 0.0f, 1.0f)));
            float pointDist = Vec4Length(Vec4Sub(*point, dir));
            if (pointDist < best) {
                best = pointDist;
                bestIdx = k;
            }
            pos = next;
        }
        sRmF5_C698 lo = D_0048E7D8;
        sRmF5_C698 hi = D_0048E7F0;
        tLo = lo.v[bestIdx];
        tHi = hi.v[bestIdx];
        float tc = tLo + (tHi - tLo) * 0.381966f;
        float td = tLo + (tHi - tLo) * 0.618034f;
        // Golden-section search on [a, b]. f(a) and f(b) are evaluated but never read (the binary keeps both
        // evaluations; their lengths drop out).
        float fa, fb, fc, fd;
        pos = evalSeg_C698(&segMat, tLo);
        fa = Vec4Length(Vec4Sub(pos, *point));
        pos = evalSeg_C698(&segMat, tc);
        fc = Vec4Length(Vec4Sub(pos, *point));
        pos = evalSeg_C698(&segMat, td);
        fd = Vec4Length(Vec4Sub(pos, *point));
        float hitT = td;
        float dist = fd;
        pos = evalSeg_C698(&segMat, tHi);
        fb = Vec4Length(Vec4Sub(pos, *point));
        for (k = 0; k < 24; k++) {
            if (AbsF(tHi - tLo) <= 0.0005f) {
                break;
            }
            if (fd < fc) {
                tLo = tc;
                tc = td;
                td = tc * 0.618034f + tHi * 0.381966f;
                pos = evalSeg_C698(&segMat, td);
                float probeDist = Vec4Length(Vec4Sub(pos, *point));
                fc = fd;
                fd = probeDist;
                hitT = td;
                dist = fd;
            } else {
                tHi = td;
                td = tc;
                tc = td * 0.618034f + tLo * 0.381966f;
                pos = evalSeg_C698(&segMat, tc);
                float probeDist = Vec4Length(Vec4Sub(pos, *point));
                fd = fc;
                fc = probeDist;
                hitT = tc;
                dist = fc;
            }
        }
        if (*found == 0 || dist < *bestDist) {
            *found = 1;
            *bestDist = dist;
            resetHit_C698(out);
            out->Ipos = pos;
            out->Inorm = Vec4Normalize(evalTan_C698(&segMat, hitT));
            out->Stype = spline->m_eSurfaceType;
            (*(void**)&out->Inst) = (void*)Instance;
            out->Mesh = Mesh;
            out->T = hitT;
            (*(void**)&out->Spline) = spline;
            out->Patch = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier", cRailModifier_render__FPv);
#ifdef SKIP_ASM
/**
 * The rail modifier's render virtual (cRailModifier_vtbl slot 3): an empty stub; rails draw nothing themselves.
 */
void cRailModifier::render()
{
}
#endif
