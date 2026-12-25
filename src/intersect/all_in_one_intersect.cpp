#include "vtable.h"
#include "common.h"
#include "object/debouncenode.h"
#include "world/patchrecord.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "intersect/worldinttypes.h"
#include "ai/rider.h"
#include "world/worldview.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "intersect/bxnash.h"
#include "intersect/overlaplist.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "object/railspacenode.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "object/railmodifier.h"
#include "bx/memnew.h"
#if !RETAIL_VTABLES
#include "intersect/aifwddiff.h"
#endif
#include "bx/math3d.h"

#ifdef SKIP_ASM
extern "C" void descend__9nash_CellP24OverlapInstancesCallback(nash_Cell* node, OverlapInstancesCallback* ctx);
extern "C" void descend2__9nash_CellP24OverlapInstancesCallback(nash_Cell* tree, OverlapInstancesCallback* ctx);
extern "C" void descend3__9nash_CellP25OverlapEverythingCallback(nash_Cell* self, OverlapEverythingCallback* ctx);
extern "C" void intersect_staticSplineSegmentIntersect(void* obj, tBoundBox* box, const t4Vector* pos, int* cnt,
                                                       float* dist, tIntersectInfo* intInfo);
struct t4Vector;

extern "C" void TerrainCallback_intersectpatch(void* vctx, void* vobj);

extern "C" void TerrainCallback_intersectinstance(void* vctx, void* vnode);
extern "C" void descend4__9nash_CellPv(nash_Cell* self, void* ctx);

extern "C" void StaticObjectCallback_intersectinstance(void* vctx, void* vnode);
extern "C" void descend5__9nash_CellPv(nash_Cell* self, void* ctx);
extern "C" void descend6__9nash_CellP14SplineCallback(nash_Cell* tree, SplineCallback* q);
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", func_003400D8);
#ifdef SKIP_ASM
CFM_SAV_DECLARE(intersect)

// gSphTreeAlignAxis: the eight corners (+-1, +-1, +-1, 0), written as one 32-float block.
struct sCorners_3400D8 {
    float v[32];
    void init()
    {
        v[0] = -1.0f;
        v[1] = -1.0f;
        v[2] = -1.0f;
        v[3] = 0.0f;
        v[4] = -1.0f;
        v[5] = -1.0f;
        v[6] = 1.0f;
        v[7] = 0.0f;
        v[8] = -1.0f;
        v[9] = 1.0f;
        v[10] = -1.0f;
        v[11] = 0.0f;
        v[12] = -1.0f;
        v[13] = 1.0f;
        v[14] = 1.0f;
        v[15] = 0.0f;
        v[16] = 1.0f;
        v[17] = -1.0f;
        v[18] = -1.0f;
        v[19] = 0.0f;
        v[20] = 1.0f;
        v[21] = -1.0f;
        v[22] = 1.0f;
        v[23] = 0.0f;
        v[24] = 1.0f;
        v[25] = 1.0f;
        v[26] = -1.0f;
        v[27] = 0.0f;
        v[28] = 1.0f;
        v[29] = 1.0f;
        v[30] = 1.0f;
        v[31] = 0.0f;
    }
};
extern sCorners_3400D8 gSphTreeAlignAxis_c __asm__("gSphTreeAlignAxis");


// Static initialisation of the unit's vector globals cfm_sav_* and the corner table gSphTreeAlignAxis
// (g++ __static_initialization_and_destruction_0).
/**
 * Constructs the unit's static constants: 56 colours and the eight unit-cube corners.
 *
 * Runs only for @p initialize non-zero and @p priority 0xFFFF (func_00341368 passes 1, 0xFFFF). The colours
 * (cfm_sav_*, four floats each) are the table also built in pathsys, memstd and all_in_one_scripter;
 * gSphTreeAlignAxis gets the corners (+-1, +-1, +-1, 0) in x-major order, the default axes riderspheretree's sphere-tree code
 * copies (g++ __static_initialization_and_destruction_0).
 *
 * @param initialize  non-zero to construct
 * @param priority  the init priority; only 0xFFFF does anything
 */
extern "C" void func_003400D8(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(intersect);
        gSphTreeAlignAxis_c.init();
    }
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", __10tAIFwdDiff);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The July 2003 prototype names this function tAIFwdDiff::tAIFwdDiff() (an out-of-line copy of the inline ctor).
#if RETAIL_VTABLES
struct tAIFwdDiffElem {
    float v;
    tAIFwdDiffElem() {}
};
class tAIFwdDiff {
public:
    tAIFwdDiffElem a[10][10];
    tAIFwdDiffElem b[9][9];
    tAIFwdDiffElem c[3][3];
    tAIFwdDiff();
};

/**
 * Constructs a tAIFwdDiff (an AI forward-difference table): there is nothing to initialise.
 *
 * The element constructors are empty, so all that is left are three empty counting loops over the rows of the 10x10,
 * 9x9 and 3x3 tables (a, b, c). cAIFwdDiffCache::Init calls it on each entry of a newly allocated cache.
 */
tAIFwdDiff::tAIFwdDiff()
{
}
#else
/**
 * Constructs a tAIFwdDiff (an AI forward-difference cache entry, intersect/aifwddiff.h): there is nothing to
 * initialise. cAIFwdDiffCache::Init calls it on each entry of a newly allocated cache.
 */
tAIFwdDiff::tAIFwdDiff()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", IntersectSubPatch__C19cWorldIntersectTypePC12tPatchRecordRfT2R8t4VectorT4T2);
#ifdef SKIP_ASM
/**
 * Does nothing: the base cWorldIntersectType default for the virtual slot cWorldLine fills with
 * cWorldLine::IntersectSubPatch.
 *
 * Slot 8 of cWorldRider_vtbl, cWorldSphTree_vtbl and cWorldSphere_vtbl (between IsBoxInt and IsInBoxTransformed), which
 * inherit it.
 */
void cWorldIntersectType::IntersectSubPatch(const tPatchRecord*, float&, float&, t4Vector&, t4Vector&, float&) const
{
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", GetIdealParam__C10cWorldLine);
#ifdef SKIP_ASM
/**
 * Returns the world line's capsule radius.
 *
 * Unlike the sphere and rider versions it neither doubles the value nor checks the active word.
 *
 * @return the radius stored at offset 0xA0 by the line's constructor
 */
float cWorldLine::GetIdealParam() const
{
    return idealParam;
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", GetIdealParam__C12cWorldSphere);
#ifdef SKIP_ASM
/**
 * Returns the world sphere's diameter, or -1 when the sphere is inactive.
 *
 * The sphere's constructor sets the first word to 1 unless it is told otherwise.
 *
 * @return 2 * the radius at offset 0x70, or -1.0 if the first word is 0
 */
float cWorldSphere::GetIdealParam() const
{
    if (mPrecision == kIntPrecision_Low) {
        return -1.0f;
    }
    return rad * 2.0f;
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", descend__9nash_CellP24OverlapInstancesCallback);
#ifdef SKIP_ASM
/**
 * Collects the overlapping instances of an octree cell and of every cell below it.
 *
 * Runs OverlapInstancesCallback::operatorCall(@p ctx, @p node) on the cell, then calls itself on each non-null child
 * (+0x0..+0x1C). Used for cells that lie wholly inside the query box (cOverlapList::getinstances).
 *
 * @param ctx  the instance callback: list, count pointer, maximum, query box (On Tour OverlapInstancesCallback)
 */
void nash_Cell::descend(OverlapInstancesCallback* ctx)
{
    ctx->operatorCall(this);
    if (children[0][0][0] != 0) children[0][0][0]->descend(ctx);
    if (children[0][0][1] != 0) children[0][0][1]->descend(ctx);
    if (children[0][1][0] != 0) children[0][1][0]->descend(ctx);
    if (children[0][1][1] != 0) children[0][1][1]->descend(ctx);
    if (children[1][0][0] != 0) children[1][0][0]->descend(ctx);
    if (children[1][0][1] != 0) children[1][0][1]->descend(ctx);
    if (children[1][1][0] != 0) children[1][1][0]->descend(ctx);
    if (children[1][1][1] != 0) children[1][1][1]->descend(ctx);
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", nash_Cell_descend1);
#ifdef SKIP_ASM
struct sOctCollect {
    void** arr;
    int* count;
};

/**
 * Appends every typed node of an octree cell and of every cell below it to a list.
 *
 * Walks the cell's typed-node list (+0x28) appending each node at @p out arr[*count] and incrementing the count (no
 * limit check), then calls itself on each non-null child (+0x0..+0x1C). cOverlapList::gettyped uses it for cells wholly inside
 * the query box; the list it fills (+0x210 count, +0x214 array) is the one cOverlapList_splineIntersect reads.
 *
 * @param out  the output list: node array and count pointer
 */
extern "C" void nash_Cell_descend1(nash_Cell* self, sOctCollect* out)
{
    nash_Node* objNode;
    for (objNode = self->nodesinside[2].head; objNode != 0; objNode = objNode->next) {
        out->arr[(*out->count)++] = objNode;
    }
    if (self->children[0][0][0]) nash_Cell_descend1(self->children[0][0][0], out);
    if (self->children[0][0][1]) nash_Cell_descend1(self->children[0][0][1], out);
    if (self->children[0][1][0]) nash_Cell_descend1(self->children[0][1][0], out);
    if (self->children[0][1][1]) nash_Cell_descend1(self->children[0][1][1], out);
    if (self->children[1][0][0]) nash_Cell_descend1(self->children[1][0][0], out);
    if (self->children[1][0][1]) nash_Cell_descend1(self->children[1][0][1], out);
    if (self->children[1][1][0]) nash_Cell_descend1(self->children[1][1][0], out);
    if (self->children[1][1][1]) nash_Cell_descend1(self->children[1][1][1], out);
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", descend2__9nash_CellP24OverlapInstancesCallback);
#ifdef SKIP_ASM
static inline int overlapObj_340C20(const tBoundBox* b, const tPatchRecord* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->m_fvMax.m[0] && b->MaxPoint.x >= n->m_fvMin.m[0] &&
        b->MinPoint.y <= n->m_fvMax.m[1] && b->MaxPoint.y >= n->m_fvMin.m[1] &&
        b->MinPoint.z <= n->m_fvMax.m[2] && b->MaxPoint.z >= n->m_fvMin.m[2]) {
        r = 1;
    }
    return r;
}

/**
 * Collects the overlapping instances and patches of an octree cell and of every cell below it.
 *
 * Runs OverlapInstancesCallback::operatorCall on the cell with the instance part of @p ctx, then appends each patch on
 * the cell's patch list (nodesinside[1]) whose box (m_fvMin, m_fvMax) overlaps the query box to the patch part (the
 * OverlapPatchesAndInstancesCallback's patchescallback: list, count pointer, box), and calls itself on each non-null
 * child. Used by cOverlapList::getpatchesandinstances and nash_privy_QueryHelper_helpX3 for cells wholly inside the
 * query box.
 *
 * @param ctx  the callback: instance part (instancecallback) and patch part (patchescallback)
 */
void nash_Cell::descend2(OverlapInstancesCallback* ctx)
{
    ctx->operatorCall(this);
    // ctx is the instance part of an OverlapPatchesAndInstancesCallback; its patch part follows
    OverlapPatchesCallback* objCtx = &((OverlapPatchesAndInstancesCallback*)ctx)->patchescallback;
    for (nash_Node* node = nodesinside[1].head; node != 0; node = node->next) {
        tPatchRecord* obj = (tPatchRecord*)node;  // a patch record starts with its list link
        if (overlapObj_340C20(objCtx->box, obj)) {
            unsigned int* cnt = objCtx->number;
            int n = *cnt;
            objCtx->patches[n] = obj;
            *cnt = n + 1;
        }
    }
    if (children[0][0][0] != 0) children[0][0][0]->descend2(ctx);
    if (children[0][0][1] != 0) children[0][0][1]->descend2(ctx);
    if (children[0][1][0] != 0) children[0][1][0]->descend2(ctx);
    if (children[0][1][1] != 0) children[0][1][1]->descend2(ctx);
    if (children[1][0][0] != 0) children[1][0][0]->descend2(ctx);
    if (children[1][0][1] != 0) children[1][0][1]->descend2(ctx);
    if (children[1][1][0] != 0) children[1][1][0]->descend2(ctx);
    if (children[1][1][1] != 0) children[1][1][1]->descend2(ctx);
}
#endif

//100%
INCLUDE_ASM("intersect/all_in_one_intersect", descend3__9nash_CellP25OverlapEverythingCallback);
#ifdef SKIP_ASM
static inline void addPatch_340DC0(OverlapPatchesCallback* s, tPatchRecord* p)
{
    unsigned int* cnt = s->number;
    int n = *cnt;
    s->patches[n] = p;
    *cnt = n + 1;
}

static inline void addTyped_340DC0(OverlapTypedCallback* s, cTypedSpaceNode* p)
{
    unsigned int* cnt = s->number;
    int n = *cnt;
    s->typed[n] = p;
    *cnt = n + 1;
}

static inline int overlap_340DC0(const tBoundBox* b, const tPatchRecord* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->m_fvMax.m[0] && b->MaxPoint.x >= n->m_fvMin.m[0] &&
        b->MinPoint.y <= n->m_fvMax.m[1] && b->MaxPoint.y >= n->m_fvMin.m[1] &&
        b->MinPoint.z <= n->m_fvMax.m[2] && b->MaxPoint.z >= n->m_fvMin.m[2]) {
        r = 1;
    }
    return r;
}

/**
 * Collects every instance, patch and typed node of an octree cell and of every cell below it.
 *
 * Runs OverlapInstancesCallback::operatorCall with the instance part of @p ctx (instancecallback), appends the patches
 * on the nodesinside[1] list whose box (m_fvMin / m_fvMax) overlaps the patch part's box to that part
 * (patchescallback), appends every typed node (nodesinside[2]) to the third part (typedcallback) unconditionally, then
 * calls itself on each non-null child. Used by cOverlapList_geteverything for cells wholly inside the query box.
 *
 * @param ctx  the callback: instance, patch and typed-node parts, each list, count pointer, box
 */
void nash_Cell::descend3(OverlapEverythingCallback* ctx)
{
    ((OverlapInstancesCallback*)ctx)->operatorCall(this);
    OverlapPatchesCallback* patchCtx = &ctx->patchescallback;
    nash_Node* node;
    for (node = nodesinside[1].head; node != 0; node = node->next) {
        tPatchRecord* patch = (tPatchRecord*)node;  // a patch record starts with its list link
        if (overlap_340DC0(patchCtx->box, patch)) {
            addPatch_340DC0(patchCtx, patch);
        }
    }
    OverlapTypedCallback* typedCtx = &ctx->typedcallback;
    for (node = nodesinside[2].head; node != 0; node = node->next) {
        addTyped_340DC0(typedCtx, (cTypedSpaceNode*)node);
    }
    if (children[0][0][0]) children[0][0][0]->descend3(ctx);
    if (children[0][0][1]) children[0][0][1]->descend3(ctx);
    if (children[0][1][0]) children[0][1][0]->descend3(ctx);
    if (children[0][1][1]) children[0][1][1]->descend3(ctx);
    if (children[1][0][0]) children[1][0][0]->descend3(ctx);
    if (children[1][0][1]) children[1][0][1]->descend3(ctx);
    if (children[1][1][0]) children[1][1][0]->descend3(ctx);
    if (children[1][1][1]) children[1][1][1]->descend3(ctx);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/all_in_one_intersect", descend4__9nash_CellPv);
#ifdef SKIP_ASM
/**
 * Intersects a world query with the terrain of an octree cell and of every cell below it.
 *
 * Calls TerrainCallback_intersectpatch(@p ctx, patch) for each patch on the cell's patch list (+0x24) and TerrainCallback_intersectinstance(@p ctx,
 * instance) for each instance on its instance list (+0x20), then calls itself on each non-null child (+0x0..+0x1C).
 * Used by cBXNash::terrainIntersect and nash_privy_QueryHelper::help for cells wholly inside the query.
 *
 * @param ctx  the terrain callback (query, hit buffer and count) passed to both tests
 */
void nash_Cell::descend4(void* ctx)
{
    nash_Node* objNode;
    for (objNode = nodesinside[1].head; objNode != 0; objNode = objNode->next) {
        TerrainCallback_intersectpatch(ctx, objNode);
    }
    for (objNode = nodesinside[0].head; objNode != 0; objNode = objNode->next) {
        TerrainCallback_intersectinstance(ctx, objNode);
    }
    if (children[0][0][0]) children[0][0][0]->descend4(ctx);
    if (children[0][0][1]) children[0][0][1]->descend4(ctx);
    if (children[0][1][0]) children[0][1][0]->descend4(ctx);
    if (children[0][1][1]) children[0][1][1]->descend4(ctx);
    if (children[1][0][0]) children[1][0][0]->descend4(ctx);
    if (children[1][0][1]) children[1][0][1]->descend4(ctx);
    if (children[1][1][0]) children[1][1][0]->descend4(ctx);
    if (children[1][1][1]) children[1][1][1]->descend4(ctx);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/all_in_one_intersect", descend5__9nash_CellPv);
#ifdef SKIP_ASM
/**
 * Intersects a world query with the static objects of an octree cell and of every cell below it.
 *
 * Calls StaticObjectCallback_intersectinstance(@p ctx, instance) for each instance on the cell's instance list (+0x20), then itself on each
 * non-null child (+0x0..+0x1C). Used by cBXNash::staticObjectIntersect and nash_privy_QueryHelper_helpX6 for cells wholly inside the query box.
 *
 * @param ctx  the static-object callback passed to StaticObjectCallback_intersectinstance
 */
void nash_Cell::descend5(void* ctx)
{
    nash_Node* objNode;
    for (objNode = nodesinside[0].head; objNode != 0; objNode = objNode->next) {
        StaticObjectCallback_intersectinstance(ctx, objNode);
    }
    if (children[0][0][0]) children[0][0][0]->descend5(ctx);
    if (children[0][0][1]) children[0][0][1]->descend5(ctx);
    if (children[0][1][0]) children[0][1][0]->descend5(ctx);
    if (children[0][1][1]) children[0][1][1]->descend5(ctx);
    if (children[1][0][0]) children[1][0][0]->descend5(ctx);
    if (children[1][0][1]) children[1][0][1]->descend5(ctx);
    if (children[1][1][0]) children[1][1][0]->descend5(ctx);
    if (children[1][1][1]) children[1][1][1]->descend5(ctx);
}
#endif


//100%
INCLUDE_ASM("intersect/all_in_one_intersect", descend6__9nash_CellP14SplineCallback);
#ifdef SKIP_ASM
/**
 * Runs the spline query on every typed node of an octree cell and of every cell below it.
 *
 * For each node on the typed list (nodesinside[2]): rails (type 2) go to cRailModifier_splineIntersect, flex rails
 * (type 3) to cFlexRailNode_splineIntersect, and instances (type 1) whose filter word (the segment's
 * m_Parent->m_iFlags) shares a bit with the query mask to intersect_staticSplineSegmentIntersect, all with the query
 * box, position, mask, hit-count and distance pointers and intInfo. It then calls itself on each non-null child. Used
 * by cBXNash::splineIntersect and nash_privy_QueryHelper_helpX7 for cells wholly inside the query box.
 *
 * @param splineQuery  the spline query (On Tour SplineCallback)
 */
void nash_Cell::descend6(SplineCallback* splineQuery)
{
    for (cTypedSpaceNode* typedNode = (cTypedSpaceNode*)nodesinside[2].head; typedNode != 0;
         typedNode = (cTypedSpaceNode*)typedNode->next) {
        int type = typedNode->type;
        if (type == kSNT_Rail) {
            ((cRailSpaceNode*)typedNode)->Rail->splineIntersect((t4Vector*)splineQuery->box,
                                                                (t4Vector*)splineQuery->box,
                                                                splineQuery->intersectpos,
                                                                ((int)splineQuery->splinefiltermask),
                                                                splineQuery->hit, splineQuery->intersectdist,
                                                                splineQuery->intersectinfo);
        } else if (type == kSNT_FlexRail) {
            ((cFlexRailSpaceNode*)typedNode)->FlexNode->splineIntersect((const t4Vector*)splineQuery->box,
                                                                        (const t4Vector*)splineQuery->box,
                                                                        splineQuery->intersectpos,
                                                                        ((int)splineQuery->splinefiltermask),
                                                                        splineQuery->hit, splineQuery->intersectdist,
                                                                        splineQuery->intersectinfo);
        } else if (type == kSNT_SplineSegment) {
            if (((tSplineSegmentRecord*)typedNode)->m_Parent->m_iFlags & ((int)splineQuery->splinefiltermask)) {
                intersect_staticSplineSegmentIntersect(typedNode, ((tBoundBox*)splineQuery->box),
                                                       ((t4Vector*)splineQuery->intersectpos), splineQuery->hit,
                                                       splineQuery->intersectdist, splineQuery->intersectinfo);
            }
        }
    }
    if (children[0][0][0] != 0) children[0][0][0]->descend6(splineQuery);
    if (children[0][0][1] != 0) children[0][0][1]->descend6(splineQuery);
    if (children[0][1][0] != 0) children[0][1][0]->descend6(splineQuery);
    if (children[0][1][1] != 0) children[0][1][1]->descend6(splineQuery);
    if (children[1][0][0] != 0) children[1][0][0]->descend6(splineQuery);
    if (children[1][0][1] != 0) children[1][0][1]->descend6(splineQuery);
    if (children[1][1][0] != 0) children[1][1][0]->descend6(splineQuery);
    if (children[1][1][1] != 0) children[1][1][1]->descend6(splineQuery);
}
#endif

//99.38%
INCLUDE_ASM("intersect/all_in_one_intersect", func_00341368__FPv);
#ifdef SKIP_ASM
/**
 * Runs the unit's static initialiser: func_003400D8(1, 0xFFFF).
 */
void func_00341368(void* self)
{
    func_003400D8(1, 0xffff);
}
#endif
