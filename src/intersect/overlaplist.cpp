#include "common.h"
#include "eefpu.h"
#include "vu0.h"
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
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "object/railmodifier.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("intersect/overlaplist", OverlapInstancesCallback_operatorCall);
#ifdef SKIP_ASM
static inline int overlapNode_3309D8(const tBoundBox* b, const tInstanceRecord* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->m_fvMax.m[0] && b->MaxPoint.x >= n->m_fvMin.m[0] &&
        b->MinPoint.y <= n->m_fvMax.m[1] && b->MaxPoint.y >= n->m_fvMin.m[1] &&
        b->MinPoint.z <= n->m_fvMax.m[2] && b->MaxPoint.z >= n->m_fvMin.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapBox_3309D8(const tBoundBox* b, const tBoundBox* o)
{
    int r = 0;
    if (b->MinPoint.x <= o->MaxPoint.x && b->MaxPoint.x >= o->MinPoint.x &&
        b->MinPoint.y <= o->MaxPoint.y && b->MaxPoint.y >= o->MinPoint.y &&
        b->MinPoint.z <= o->MaxPoint.z && b->MaxPoint.z >= o->MinPoint.z) {
        r = 1;
    }
    return r;
}

/**
 * Collects the instances of an octree cell whose bounds overlap a query box.
 *
 * Walks the cell's instance list (@p tree nodesinside[0]). An instance flagged 0x20 is tested with its stored box
 * (m_fvMin / m_fvMax); one flagged 0x40 asks its object (m_pActiveNode) through virtual slot 44 whether it takes part
 * and through slot 45 for its box. Each overlapping instance is appended at @p ctx instances[*number] and the count
 * incremented. The maximum is never checked, so a full list overflows. The octree walkers take it as their cell
 * callback: cOverlapList_getinstances, cOverlapList_getpatchesandinstances, cOverlapList_geteverything, the helpX
 * walkers nash_privy_QueryHelper_helpX1, nash_privy_QueryHelper_helpX3 and nash_privy_QueryHelper_helpX4, and
 * nash_Cell_descend, nash_Cell_descend2 and nash_Cell_descend3.
 *
 * @param tree  the octree cell (On Tour const Cell& cell)
 */
void OverlapInstancesCallback::operatorCall(nash_Cell* tree)
{
    for (tInstanceRecord* node = (tInstanceRecord*)tree->nodesinside[0].head; node != 0;
         node = (tInstanceRecord*)node->m_iIntersect.next) {
        int flags = node->m_iFlags;
        if (flags & 0x20) {
            if (overlapNode_3309D8(box, node)) {
                unsigned int* cnt = number;
                int n = *cnt;
                instances[n] = node;
                *cnt = n + 1;
            }
        } else if (flags & 0x40) {
            if (node->m_pActiveNode->hasBoundBox()) {
                tBoundBox* objBox = (tBoundBox*)node->m_pActiveNode->getBoundBox();
                if (overlapBox_3309D8(box, objBox)) {
                    unsigned int* cnt = number;
                    int n = *cnt;
                    instances[n] = node;
                    *cnt = n + 1;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_getinstances);
#ifdef SKIP_ASM
extern "C" void nash_Cell_descend(nash_Cell* node, OverlapInstancesCallback* ctx);


static inline void collect_330BA8(nash_Cell* node, OverlapInstancesCallback* ctx)
{
    ctx->operatorCall((nash_Cell*)node);
    if (node->children[0][0][0] != 0) node->children[0][0][0]->descend(ctx);
    if (node->children[0][0][1] != 0) node->children[0][0][1]->descend(ctx);
    if (node->children[0][1][0] != 0) node->children[0][1][0]->descend(ctx);
    if (node->children[0][1][1] != 0) node->children[0][1][1]->descend(ctx);
    if (node->children[1][0][0] != 0) node->children[1][0][0]->descend(ctx);
    if (node->children[1][0][1] != 0) node->children[1][0][1]->descend(ctx);
    if (node->children[1][1][0] != 0) node->children[1][1][0]->descend(ctx);
    if (node->children[1][1][1] != 0) node->children[1][1][1]->descend(ctx);
}

// One top-level cell: test it, then either take the whole subtree or recurse into it.
static inline void queryCell_330BA8(cBXNash* nash, int i, void* box, OverlapInstancesCallback* ctx, char* flags)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        nash_Cell* tree = cell->rootcell;
        char* flag = &flags[i];
        int r = ((nash_CellKey*)cell)->proximitytest((tBoundBox*)box);
        if (r == 0) {
            collect_330BA8(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX1(flag, ctx, ctx, box, tree, cell);
        }
    }
}

/**
 * Collects the instances whose bounds overlap @p box into the overlap list, walking the Nash's eight octants.
 *
 * Copies the Nash's deletecount to the list's deletecount and clears the instance count (+0x8), then runs an instance
 * collector (array +0xC, count +0x8, maximum 0x40, @p box) over every octant that has a root cell. When
 * nash_CellKey_proximitytest answers 0 (inside), the root goes to OverlapInstancesCallback_operatorCall and its
 * children to nash_Cell_descend (whole subtrees); when it answers 2 (crossing), the cell goes to nash_privy_QueryHelper_helpX1. Finally
 * sets the patch count (+0x10C) and the typed count (+0x210) to -1, marking those lists as not collected. Nothing in
 * the code calls it directly.
 *
 * @param box  the query box: min at +0x0, max at +0x10
 */
void cOverlapList::getinstances(tBoundBox* box)
{
    OverlapInstancesCallback ctx;
    char flags[8];
    cBXNash* nash = this->nash;
    OverlapInstancesCallback* pctx = &ctx;
    deletecount = nash->deletecount;
    ctx.instances = &instances[0];
    ctx.number = &numinstances;
    ctx.maximum = 0x40;
    ctx.box = box;
    numinstances = (unsigned int)0;
    queryCell_330BA8(nash, 0, box, pctx, flags);
    queryCell_330BA8(nash, 1, box, pctx, flags);
    queryCell_330BA8(nash, 2, box, pctx, flags);
    queryCell_330BA8(nash, 3, box, pctx, flags);
    queryCell_330BA8(nash, 4, box, pctx, flags);
    queryCell_330BA8(nash, 5, box, pctx, flags);
    queryCell_330BA8(nash, 6, box, pctx, flags);
    queryCell_330BA8(nash, 7, box, pctx, flags);
    numpatches = 0xFFFFFFFF;
    numtyped = 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_gettyped);
#ifdef SKIP_ASM
struct sOctCollect;

struct sTag_331450 {
};


static inline void collect_331450(nash_Cell* node, OverlapInstancesCallback* ctx)
{
    nash_Node* p;
    for (p = node->nodesinside[2].head; p != 0; p = p->next) {
        ((tInstanceRecord**)ctx->instances)[(*((int*)ctx->number))++] = (tInstanceRecord*)p;
    }
    if (node->children[0][0][0] != 0) nash_Cell_descend1(node->children[0][0][0], (sOctCollect*)ctx);
    if (node->children[0][0][1] != 0) nash_Cell_descend1(node->children[0][0][1], (sOctCollect*)ctx);
    if (node->children[0][1][0] != 0) nash_Cell_descend1(node->children[0][1][0], (sOctCollect*)ctx);
    if (node->children[0][1][1] != 0) nash_Cell_descend1(node->children[0][1][1], (sOctCollect*)ctx);
    if (node->children[1][0][0] != 0) nash_Cell_descend1(node->children[1][0][0], (sOctCollect*)ctx);
    if (node->children[1][0][1] != 0) nash_Cell_descend1(node->children[1][0][1], (sOctCollect*)ctx);
    if (node->children[1][1][0] != 0) nash_Cell_descend1(node->children[1][1][0], (sOctCollect*)ctx);
    if (node->children[1][1][1] != 0) nash_Cell_descend1(node->children[1][1][1], (sOctCollect*)ctx);
}

static inline int queryCell_331450(cBXNash* nash, int i, void* box, OverlapInstancesCallback* ctx)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    nash_Cell* tree;
    sTag_331450 tag;
    char* flag;
    int r = 1;
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        tree = cell->rootcell;
        flag = (char*)&tag;
        r = ((nash_CellKey*)cell)->proximitytest((tBoundBox*)box);
        if (r == 0) {
            collect_331450(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX2(flag, ctx, ctx, box, tree, cell);
        }
    }
    return r;
}

/**
 * Collects every typed node of the octree cells that overlap @p box into the overlap list's typed list.
 *
 * Copies the Nash's deletecount to the list's deletecount, clears the typed count (+0x210) and walks the eight octants
 * with a typed collector (array +0x214, count +0x210, maximum 0x200, @p box). An inside cell
 * (nash_CellKey_proximitytest 0) has its typed list (cell +0x28) appended and its children walked whole by
 * nash_Cell_descend1; a crossing cell (2) goes to nash_privy_QueryHelper_helpX2. The nodes themselves are not box-tested and the maximum is
 * never checked (likely bug: more than 0x200 typed nodes in the visited cells overrun the array). Sets the instance
 * count (+0x8) and the patch count (+0x10C) to -1. Called by cWorldLightMan_getRealTimeLights.
 *
 * @param box  the query box: min at +0x0, max at +0x10
 */
void cOverlapList::gettyped(tBoundBox* box)
{
    OverlapInstancesCallback ctx;
    cBXNash* nash = this->nash;
    OverlapInstancesCallback* pctx = &ctx;
    deletecount = nash->deletecount;
    ctx.instances = (tInstanceRecord**)((void**)&typed[0]);
    ctx.number = &numtyped;
    ctx.maximum = 0x200;
    ctx.box = box;
    numtyped = 0;
    queryCell_331450(nash, 0, box, pctx);
    queryCell_331450(nash, 1, box, pctx);
    queryCell_331450(nash, 2, box, pctx);
    queryCell_331450(nash, 3, box, pctx);
    queryCell_331450(nash, 4, box, pctx);
    queryCell_331450(nash, 5, box, pctx);
    queryCell_331450(nash, 6, box, pctx);
    queryCell_331450(nash, 7, box, pctx);
    numpatches = 0xFFFFFFFF;
    numinstances = 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_getpatchesandinstances);
#ifdef SKIP_ASM
struct sTree_340C20;
extern "C" void nash_Cell_descend2(nash_Cell* tree, OverlapInstancesCallback* ctx);

struct sObj_331E90 {
    sObj_331E90* next;
    char pad04[0x154];
    float bmin[3];              // 0x158
    float bmax[3];              // 0x164
};

struct sTree_331E90 {
    sTree_331E90* child[8];
    int pad20;
    sObj_331E90* objs;          // 0x24
};



static inline int overlapObj_331E90(const tBoundBox* b, const sObj_331E90* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->bmax[0] && b->MaxPoint.x >= n->bmin[0] &&
        b->MinPoint.y <= n->bmax[1] && b->MaxPoint.y >= n->bmin[1] &&
        b->MinPoint.z <= n->bmax[2] && b->MaxPoint.z >= n->bmin[2]) {
        r = 1;
    }
    return r;
}

static inline void collect_331E90(sTree_331E90* tree, OverlapInstancesCallback* ctx)
{
    ctx->operatorCall((nash_Cell*)tree);
    OverlapInstancesCallback* q = (OverlapInstancesCallback*)((char*)ctx + 0x10);
    for (sObj_331E90* p = tree->objs; p != 0; p = p->next) {
        if (overlapObj_331E90(((tBoundBox*)q->box), p)) {
            int* cnt = ((int*)q->number);
            int n = *cnt;
            ((tInstanceRecord**)q->instances)[n] = (tInstanceRecord*)p;
            *cnt = n + 1;
        }
    }
    if (tree->child[0] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[0]))->descend2(ctx);
    if (tree->child[1] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[1]))->descend2(ctx);
    if (tree->child[2] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[2]))->descend2(ctx);
    if (tree->child[3] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[3]))->descend2(ctx);
    if (tree->child[4] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[4]))->descend2(ctx);
    if (tree->child[5] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[5]))->descend2(ctx);
    if (tree->child[6] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[6]))->descend2(ctx);
    if (tree->child[7] != 0) ((nash_Cell*)((sTree_340C20*)tree->child[7]))->descend2(ctx);
}

struct sTag_331E90 {
};

static inline void queryCell_331E90(cBXNash* nash, int i, tBoundBox* box, OverlapInstancesCallback* ctx)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        sTree_331E90* tree = (sTree_331E90*)cell->rootcell;
        sTag_331E90 tag;
        char* flag = (char*)&tag;
        int r = ((nash_CellKey*)cell)->proximitytest(box);
        if (r == 0) {
            collect_331E90(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX3(flag, ctx, ctx, box, tree, cell);
        }
    }
}

/**
 * Collects the instances and the patches whose bounds overlap @p box into the overlap list.
 *
 * Copies the Nash's deletecount to the list's deletecount and clears the instance count (+0x8) and the patch count
 * (+0x10C). For each of the eight octants with a root cell, nash_CellKey_proximitytest 0 (inside) runs
 * OverlapInstancesCallback_operatorCall on the cell, appends each patch of its patch list (+0x24) whose box (+0x158
 * min, +0x164 max) overlaps @p box to the patch array (+0x110), and walks the children whole through nash_Cell_descend2; 2
 * (crossing) hands the cell to nash_privy_QueryHelper_helpX3. The patch maximum (0x40) is stored but never checked. Sets the typed
 * count (+0x210) to -1. Nothing in the code calls it directly.
 *
 * @param box  the query box: min at +0x0, max at +0x10
 */
void cOverlapList::getpatchesandinstances(tBoundBox* box)
{
    OverlapPatchesAndInstancesCallback ctx;
    deletecount = this->nash->deletecount;
    ctx.instancecallback.instances = &instances[0];
    ctx.instancecallback.number = &numinstances;
    ctx.instancecallback.maximum = 0x40;
    ctx.instancecallback.box = box;
    ctx.patchescallback.patches = &patches[0];
    ctx.patchescallback.number = &numpatches;
    ctx.patchescallback.maximum = 0x40;
    ctx.patchescallback.box = box;
    OverlapPatchesCallback* objs = &ctx.patchescallback;
    numinstances = 0;
    *objs->number = 0;
    cBXNash* nash = this->nash;
    OverlapInstancesCallback* pctx = &ctx.instancecallback;
    queryCell_331E90(nash, 0, box, pctx);
    queryCell_331E90(nash, 1, box, pctx);
    queryCell_331E90(nash, 2, box, pctx);
    queryCell_331E90(nash, 3, box, pctx);
    queryCell_331E90(nash, 4, box, pctx);
    queryCell_331E90(nash, 5, box, pctx);
    queryCell_331E90(nash, 6, box, pctx);
    queryCell_331E90(nash, 7, box, pctx);
    numtyped = 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_geteverything);
#ifdef SKIP_ASM
extern "C" void nash_Cell_descend3(nash_Cell* self, OverlapEverythingCallback* ctx);

struct sObj_332DB8 {
    sObj_332DB8* next;
    char pad04[0x154];
    float bmin[3];              // 0x158
    float bmax[3];              // 0x164
};

struct sTree_332DB8 {
    sTree_332DB8* child[8];
    void* nodes;                // 0x20
    sObj_332DB8* objs;          // 0x24
    void** all;                 // 0x28
};



struct sTag_332DB8 {
};

static inline int overlapObj_332DB8(const tBoundBox* b, const sObj_332DB8* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->bmax[0] && b->MaxPoint.x >= n->bmin[0] &&
        b->MinPoint.y <= n->bmax[1] && b->MaxPoint.y >= n->bmin[1] &&
        b->MinPoint.z <= n->bmax[2] && b->MaxPoint.z >= n->bmin[2]) {
        r = 1;
    }
    return r;
}

static inline void add_332DB8(OverlapInstancesCallback* s, void* p)
{
    int* cnt = ((int*)s->number);
    int n = *cnt;
    ((tInstanceRecord**)s->instances)[n] = (tInstanceRecord*)p;
    *cnt = n + 1;
}

static inline void collect_332DB8(sTree_332DB8* tree, OverlapEverythingCallback* ctx)
{
    ctx->instancecallback.operatorCall((nash_Cell*)tree);
    OverlapInstancesCallback* s = &(*(OverlapInstancesCallback*)&ctx->patchescallback);
    for (sObj_332DB8* p = tree->objs; p != 0; p = p->next) {
        if (overlapObj_332DB8(((tBoundBox*)s->box), p)) {
            add_332DB8(s, p);
        }
    }
    s = &(*(OverlapInstancesCallback*)&ctx->typedcallback);
    for (void** q = tree->all; q != 0; q = (void**)*q) {
        add_332DB8(s, q);
    }
    if (tree->child[0]) ((nash_Cell*)tree->child[0])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[1]) ((nash_Cell*)tree->child[1])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[2]) ((nash_Cell*)tree->child[2])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[3]) ((nash_Cell*)tree->child[3])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[4]) ((nash_Cell*)tree->child[4])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[5]) ((nash_Cell*)tree->child[5])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[6]) ((nash_Cell*)tree->child[6])->descend3((OverlapEverythingCallback*)ctx);
    if (tree->child[7]) ((nash_Cell*)tree->child[7])->descend3((OverlapEverythingCallback*)ctx);
}

static inline void queryCell_332DB8(cBXNash* nash, int i, tBoundBox* box, OverlapEverythingCallback* ctx)
{
    // octant[2][2][2] walked flat (i = 0-7) through the last index: the [i >> 2][(i >> 1) & 1][i & 1] form of the
    // other queries reorders geteverything's stack slots for the octant addresses
    nash_Octant* cell = &nash->octant[0][0][i];
    if (nash->octant[0][0][i].rootcell != 0) {
        sTree_332DB8* tree = (sTree_332DB8*)cell->rootcell;
        sTag_332DB8 tag;
        char* flag = (char*)&tag;
        int r = ((nash_CellKey*)cell)->proximitytest(box);
        if (r == 0) {
            collect_332DB8(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX4(flag, (OverlapEverythingCallback*)ctx, (OverlapEverythingCallback*)ctx, box, tree, cell);
        }
    }
}

/**
 * Collects the instances, the patches and the typed nodes of the octree cells that overlap @p box into the overlap
 * list.
 *
 * Copies the Nash's deletecount to the list's deletecount and clears all three counts. Instances go through
 * OverlapInstancesCallback_operatorCall into +0xC (count +0x8), patches whose box (+0x158 min, +0x164 max) overlaps
 * @p box into +0x110 (count +0x10C), and every typed node of a visited cell (cell +0x28) into +0x214 (count +0x210)
 * with no box test and no maximum check. Inside octants (nash_CellKey_proximitytest 0) are walked whole, the children
 * through nash_Cell_descend3; crossing ones (2) go to nash_privy_QueryHelper_helpX4. Called by cRider_loadRider, cRider_putAt,
 * cRider_updateOverlapList and cRider_updateSplit1.
 *
 * @param box  the query box: min at +0x0, max at +0x10
 */
void cOverlapList::geteverything(tBoundBox* box)
{
    OverlapEverythingCallback ctx;
    deletecount = this->nash->deletecount;
    ctx.instancecallback.instances = &instances[0];
    ctx.instancecallback.number = &numinstances;
    ctx.instancecallback.maximum = 0x40;
    ctx.instancecallback.box = box;
    ctx.patchescallback.patches = &patches[0];
    ctx.patchescallback.number = &numpatches;
    ctx.patchescallback.maximum = 0x40;
    ctx.patchescallback.box = box;
    OverlapPatchesCallback* objs = &ctx.patchescallback;
    numinstances = 0;
    *objs->number = 0;
    ctx.typedcallback.typed = &typed[0];
    ctx.typedcallback.number = &numtyped;
    ctx.typedcallback.maximum = 0x200;
    ctx.typedcallback.box = box;
    OverlapTypedCallback* all = &ctx.typedcallback;
    *all->number = 0;
    cBXNash* nash = this->nash;
    OverlapEverythingCallback* pctx = &ctx;
    queryCell_332DB8(nash, 0, box, pctx);
    queryCell_332DB8(nash, 1, box, pctx);
    queryCell_332DB8(nash, 2, box, pctx);
    queryCell_332DB8(nash, 3, box, pctx);
    queryCell_332DB8(nash, 4, box, pctx);
    queryCell_332DB8(nash, 5, box, pctx);
    queryCell_332DB8(nash, 6, box, pctx);
    queryCell_332DB8(nash, 7, box, pctx);
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_terrainIntersect);
#ifdef SKIP_ASM
extern t4Vector t4vect_Zero_333EF8[] __asm__("t4vect_Zero");




extern "C" void cAIFwdDiffCache_GetFwdDiff(void* cache, void* src, void** out);
extern "C" int cWorldIntersectType_IsPatchInt(void* q, void* obj, void* node, t4Vector* pos, t4Vector* nrm, float* dist,
                                              t4Vector* uv, tIntHint* hint);
extern "C" int intersect_instanceIntersect(void* q, void* node, void* buf, int cap, int mode);

static inline int overlapTri_333EF8(const cWorldIntersectType* q, const tPatchRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapNode_333EF8(const cWorldIntersectType* q, const tInstanceRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapBox_333EF8(const cWorldIntersectType* q, const tBoundBox* o)
{
    int r = 0;
    if (q->boxMax.x > o->MinPoint.x && q->boxMin.x < o->MaxPoint.x &&
        q->boxMax.y > o->MinPoint.y && q->boxMin.y < o->MaxPoint.y &&
        q->boxMax.z > o->MinPoint.z && o->MaxPoint.z > q->boxMin.z) {
        r = 1;
    }
    return r;
}

static inline void reset_333EF8(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    (*(&h->Ivel)) = *t4vect_Zero_333EF8;
    (*(&h->Iangvel)) = *t4vect_Zero_333EF8;
    (*(int*)&h->T) = 0;
    h->u = 0;
    h->v = 0;
}

/**
 * Intersects a query with the patches and instances already in the overlap list, storing the hits; returns their count.
 *
 * Patches (patches, count numpatches) with both bits of 0x41 set in their flags (m_sSurfaceFlags) and a box (m_fvMin,
 * m_fvMax) overlapping the query's box (boxMax, boxMin) get their forward differences from the Nash's AI cache
 * (nash->TheAIFwdDiffCache) through cAIFwdDiffCache_GetFwdDiff and are tested with cWorldIntersectType_IsPatchInt. Each
 * hit resets its 0x80-byte record (On Tour tIntersectInfo::Init) and stores position, normal, the patch's surface id
 * (m_sSurfaceType), the patch, the parameter, and u and v. Then instances (instances, count numinstances) whose
 * m_pCollideRecord is set: a flag 0x20 one is box-tested against its stored box (m_fvMin, m_fvMax), a flag 0x40 one
 * needs a non-null object (m_pActiveNode) that
 * answers true through virtual slot 44 and whose slot 45 box overlaps; each passes to intersect_instanceIntersect (mode
 * 2) with the room left. Patch hits are not checked against @p cap. Called by cOverlapList_terrainIntersect1 and
 * cGroundMotion_setupGroundVectors.
 *
 * @param query  the query (On Tour cWorldIntersectType)
 * @param hits  out: the hit records
 * @param cap  the number of records @p hits holds
 * @param hitCache  passed to cWorldIntersectType_IsPatchInt as its last argument (On Tour tIntHint *hint)
 * @return the number of hits stored
 */
int cOverlapList::terrainIntersect(cWorldIntersectType& query, tIntersectInfo* hits, int cap, tIntHint* hitCache)
{
    cOverlapList* self = this;
    int n = 0;
    for (unsigned int i = 0; i < self->numpatches; i++) {
        tPatchRecord* obj = self->patches[i];
        if ((obj->m_sSurfaceFlags & tPatchRecord::kCollideFlags) != tPatchRecord::kCollideFlags) {
            continue;
        }
        if (!overlapTri_333EF8(&query, obj)) {
            continue;
        }
        t4Vector uv;
        t4Vector pos;
        t4Vector nrm;
        void* node;
        float dist;
        cAIFwdDiffCache_GetFwdDiff(self->nash->TheAIFwdDiffCache, obj, &node);
        if (!cWorldIntersectType_IsPatchInt(&query, obj, node, (t4Vector*)&pos, (t4Vector*)&nrm, &dist,
                                            (t4Vector*)&uv, hitCache)) {
            continue;
        }
#ifdef HOST
        if (n >= cap) {                 // the hit-array guard (worldinttypes.h)
            HostHitArrayFull("cOverlapList_terrainIntersect", cap);
            break;
        }
#endif /* HOST */
        reset_333EF8(&hits[n]);
        (*(&hits[n].Ipos)) = pos;
        (*(&hits[n].Inorm)) = nrm;
        hits[n].Stype = obj->m_sSurfaceType;
        hits[n].Patch = obj;
        hits[n].Iparam = dist;
        hits[n].u = uv.x;
        hits[n].v = uv.y;
        n++;
    }
    for (unsigned int j = 0; j < self->numinstances; j++) {
        tInstanceRecord* node = self->instances[j];
        if (node->m_pCollideRecord == 0) {
            continue;
        }
        int flags = node->m_iFlags;
        if (flags & 0x20) {
            if (overlapNode_333EF8(&query, node)) {
                n += intersect_instanceIntersect(&query, node, &hits[n], cap - n, 2);
            }
        } else if (flags & 0x40) {
            if (node->m_pActiveNode == 0) {
                continue;
            }
            if (node->m_pActiveNode->hasBoundBox()) {
                tBoundBox* objBox = (tBoundBox*)node->m_pActiveNode->getBoundBox();
                if (overlapBox_333EF8(&query, objBox)) {
                    n += intersect_instanceIntersect(&query, node, &hits[n], cap - n, 2);
                }
            }
        }
    }
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/overlaplist", cOverlapList_terrainIntersect1);
#ifdef SKIP_ASM
// A tIntersectInfo as a stack-array element. EA's t4Vector has a (empty) default constructor, so retail runs an empty
// constructor loop over a tIntersectInfo array; ours has none, and this wrapper gives the array that constructor back.
struct tIntersectInfoElem : tIntersectInfo {
    tIntersectInfoElem() {}
};

static inline int isBetter_003342D0(tIntersectInfo* a, tIntersectInfo* b)
{
    if (a->Inst != 0) {
        if (b->Inst == 0) {
            return 1;
        }
        return a->Inst->m_RID < b->Inst->m_RID;
    }
    if (b->Inst != 0) {
        return 0;
    }
    return a->Patch->m_RID < b->Patch->m_RID;
}

/**
 * Returns the parameter of the overlap-list terrain hit nearest the query's ideal parameter, copying the hit to
 * @p out.
 *
 * Collects up to 64 hits with cOverlapList_terrainIntersect into a stack array and returns -1.0 when there are none. Otherwise picks
 * the hit whose parameter (Iparam) is closest to the query's virtual slot 3 (On Tour GetIdealParam). On a tie an
 * instance hit (Inst) beats a patch hit (Patch), two instances compare their m_RID and two patches theirs, the
 * smaller winning (On Tour orderIntersectInfo). Called by the rider motion code (cAirMotion_intersectBoard,
 * cGroundMotion_checkWallCollisions, cWipeoutMotion_intersectGround and others).
 *
 * @param query  the query (On Tour cWorldIntersectType)
 * @param out  out: the chosen hit
 * @param hitCache  passed through to cOverlapList_terrainIntersect (On Tour tIntHint *hint)
 * @return the chosen hit's parameter, or -1.0
 */
float cOverlapList::terrainIntersect1(cWorldIntersectType& query, tIntersectInfo& out, tIntHint* hitCache)
{
    tIntersectInfoElem hits[64];
    int n = terrainIntersect(query, hits, 0x40, hitCache);
    if (n == 0) {
        return -1.0f;
    }
    int best = 0;
    float ref = query.GetIdealParam();
    float bestDiff = AbsF(hits[0].Iparam - ref);
    for (int i = 1; i < n; i++) {
        float diff = AbsF(hits[i].Iparam - ref);
        if (diff < bestDiff) {
            bestDiff = diff;
            best = i;
        } else if (diff == bestDiff) {
            if (isBetter_003342D0(&hits[i], &hits[best])) {
                best = i;
            }
        }
    }
    out = hits[best];
    return out.Iparam;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_staticObjectIntersect);
#ifdef SKIP_ASM
static inline int overlapNode_334458(const cWorldIntersectType* q, const tInstanceRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapBox_334458(const cWorldIntersectType* q, const tBoundBox* o)
{
    int r = 0;
    if (q->boxMax.x > o->MinPoint.x && q->boxMin.x < o->MaxPoint.x &&
        q->boxMax.y > o->MinPoint.y && q->boxMin.y < o->MaxPoint.y &&
        q->boxMax.z > o->MinPoint.z && o->MaxPoint.z > q->boxMin.z) {
        r = 1;
    }
    return r;
}

/**
 * Intersects a query with the instances in the overlap list, storing the hits; returns their count.
 *
 * Walks the instance array (instances, count numinstances): a flag 0x20 instance is box-tested against its stored
 * box (m_fvMin, m_fvMax), a flag 0x40 one asks its object (m_pActiveNode) through virtual slots 44 (hasBoundBox) and
 * 45 (getBoundBox). Each one that overlaps the query's box (boxMax, boxMin) goes to intersect_instanceIntersect with
 * the room left, in mode 2 when @p full is set and 1 otherwise. Unlike cOverlapList_terrainIntersect it neither skips
 * instances without a m_pCollideRecord nor checks the object for null. Called by cRider_objectIntersect.
 *
 * @param query  the query (On Tour cWorldIntersectType)
 * @param buf  out: the hit records, 0x80 bytes each
 * @param cap  the number of records @p buf holds
 * @param full  nonzero selects mode 2 instead of 1 (On Tour includeridable)
 * @return the number of hits stored
 */
int cOverlapList::staticObjectIntersect(cWorldIntersectType& query, tIntersectInfo* buf, int cap, bool full)
{
    int mode = 1;
    if (full) mode = 2;
    int n = 0;
    for (unsigned int i = 0; i < numinstances; i++) {
        tInstanceRecord* node = instances[i];
        int flags = node->m_iFlags;
        if (flags & 0x20) {
            if (overlapNode_334458(&query, node)) {
                n += intersect_instanceIntersect(&query, node, &buf[n], cap - n, mode);
            }
        } else if (flags & 0x40) {
            if (node->m_pActiveNode->hasBoundBox()) {
                tBoundBox* objBox = (tBoundBox*)node->m_pActiveNode->getBoundBox();
                if (overlapBox_334458(&query, objBox)) {
                    n += intersect_instanceIntersect(&query, node, &buf[n], cap - n, mode);
                }
            }
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("intersect/overlaplist", cOverlapList_splineIntersect);
#ifdef SKIP_ASM
extern "C" void intersect_staticSplineSegmentIntersect(void* obj, tBoundBox* box, const t4Vector* pos, int* cnt,
                                                       float* dist, tIntersectInfo* intInfo);

/**
 * Finds the rails (splines) near a point among the objects in this overlap list.
 *
 * Builds a box of half-size @p testRadius around @p pos and, for each listed object (typed, count numtyped), tests
 * rails with cRailModifier_splineIntersect, flex rails with cFlexRailNode_splineIntersect and instances whose filter flags match
 * @p mask (the segment's m_Parent->m_iFlags) with intersect_staticSplineSegmentIntersect, collecting hits into @p
 * intInfo.
 *
 * @param pos   the point to test
 * @param intInfo    out: the hit list (On Tour intInfo)
 * @param mask  which spline types to accept
 * @param testRadius     the test radius
 * @return the number of hits
 */
int cOverlapList::splineIntersect(t4Vector* pos, tIntersectInfo* intInfo, int mask, float testRadius)
{
    tBoundBox box;
    t4Vector ext;
    int cnt;
    float dist;
    float zero = 0.0f;
    cnt = 0;
    dist = zero;
    box.MinPoint = *pos;
    box.MaxPoint = *pos;
    ext.x = testRadius;
    ext.y = testRadius;
    ext.z = testRadius;
    ext.w = zero;
    Vec4SubInPlace(box.MinPoint, ext);
    Vec4AddInPlace(box.MaxPoint, ext);
    for (unsigned int i = 0; i < numtyped; i++) {
        cTypedSpaceNode* spaceNode = (cTypedSpaceNode*)typed[i];
        int type = spaceNode->type;
        if (type == kSNT_Rail) {
            ((cRailSpaceNode*)spaceNode)->Rail->splineIntersect(
                    (t4Vector*)&box, (t4Vector*)&box, pos, mask, &cnt, &dist, intInfo);
        } else if (type == kSNT_FlexRail) {
            ((cFlexRailSpaceNode*)spaceNode)->FlexNode->splineIntersect((const t4Vector*)&box, (const t4Vector*)&box,
                                                                        pos, mask, &cnt, &dist, intInfo);
        } else if (type == kSNT_SplineSegment) {
            if (((tSplineSegmentRecord*)spaceNode)->m_Parent->m_iFlags & mask) {
                intersect_staticSplineSegmentIntersect(spaceNode, &box, pos, &cnt, &dist, intInfo);
            }
        }
    }
    return cnt;
}
#endif
