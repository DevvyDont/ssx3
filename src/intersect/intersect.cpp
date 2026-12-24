#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "object/debouncenode.h"
#include "object/instancenode.h"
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
#include "world/world.h"
#include "object/railspacenode.h"
#include "placementnew.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "object/railmodifier.h"
#include "bx/memnew.h"
#if !RETAIL_VTABLES
#include "intersect/aifwddiff.h"
#endif

#ifdef SKIP_ASM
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

struct sOctCollect;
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

extern "C" void cAIFwdDiffCache_GetFwdDiff(void* cache, void* src, void** out);
extern "C" int cWorldIntersectType_IsPatchInt(void* q, void* obj, void* node, t4Vector* pos, t4Vector* nrm, float* dist,
                                              t4Vector* uv, tIntHint* hint);
extern "C" int intersect_instanceIntersect(void* q, void* node, void* buf, int cap, int mode);
// A tIntersectInfo as a stack-array element. EA's t4Vector has a (empty) default constructor, so retail runs an empty
// constructor loop over a tIntersectInfo array; ours has none, and this wrapper gives the array that constructor back.
struct tIntersectInfoElem : tIntersectInfo {
    tIntersectInfoElem() {}
};

extern "C" void intersect_staticSplineSegmentIntersect(void* obj, tBoundBox* box, const t4Vector* pos, int* cnt,
                                                       float* dist, tIntersectInfo* intInfo);
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_initTheAIFwdDiffCache);
#ifdef SKIP_ASM
void* cAIFwdDiffCache_cAIFwdDiffCache(void* self) __asm__("cAIFwdDiffCache_cAIFwdDiffCache__FPv");
extern "C" void cAIFwdDiffCache_Init(void* cache, int n);

/**
 * Creates the nash's AI forward-difference cache: a 40-entry cAIFwdDiffCache stored at +0xA4.
 *
 * Allocates 0x10 bytes tagged "AIFwdDiffCache", runs the constructor, stores the cache at +0xA4 and calls
 * cAIFwdDiffCache_Init(cache, 40), which allocates the entries and their hash buckets.
 */
void cBXNash::initTheAIFwdDiffCache()
{
#if RETAIL_VTABLES
    void* cache = cAIFwdDiffCache_cAIFwdDiffCache(cMemMan_alloc(0x10, "AIFwdDiffCache", 0, 0));
    TheAIFwdDiffCache = (cAIFwdDiffCache*)cache;
    cAIFwdDiffCache_Init(cache, 40);
#else
    TheAIFwdDiffCache = new (cMemMan_alloc(sizeof(cAIFwdDiffCache), "AIFwdDiffCache", 0, 0)) cAIFwdDiffCache;
    TheAIFwdDiffCache->Init(40);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_purgeTheAIFwdDiffCache);
#ifdef SKIP_ASM
extern "C" void _$_15cAIFwdDiffCache(void* p, int flags);

/**
 * Deletes the AI forward-difference cache (+0xA4) built by cBXNash_initTheAIFwdDiffCache, then clears the pointer.
 */
void cBXNash::purgeTheAIFwdDiffCache()
{
    void* fwdDiffCache = TheAIFwdDiffCache;
    if (fwdDiffCache != 0) {
        _$_15cAIFwdDiffCache(fwdDiffCache, 3);
    }
    TheAIFwdDiffCache = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", intersect_instanceIntersect);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// ---- Shared declarations: one type per real thing, used by the functions below ----

// g++ 2.95 vtable entry with an untyped function slot (cast at the call).
struct sWsVtSlot { short delta; short index; void* fn; };


// Constant vector table (0x004FF120; 00341388 also reads it through its ctor vector type).
extern t4Vector t4vect_Zero_4888[] __asm__("t4vect_Zero");

struct t4Vector;

// 4x4 matrix with an empty ctor and a VU0 copy (through vf1..vf4).
struct sWsMat_4888 : t4Matrix {
    sWsMat_4888() {}
    sWsMat_4888(const sWsMat_4888& s)
    {
        Mat4CopyVolatile(this, &s);
    }
    sWsMat_4888(const t4Matrix& s)
    {
        Mat4CopyVolatile(this, &s);
    }
};



// Per-bone part record of an instance definition (12 bytes).
struct sWsPart_4888 {
    char pad00[0xA];
    short id;           // 0xA
};

struct sWsInstDef_4888 {
    int type;                   // 0x0
    int pad04[3];
    sWsPart_4888 parts[1];      // 0x10
};


// A triangle hit record (0x80 bytes; empty ctor).
struct sWsHit_4888 : tIntersectInfo {
    sWsHit_4888() {}
} __attribute__((aligned(16)));

// A mesh record's box corner (tf3Vector) as the t3Vector the intersection virtuals take.
static inline t3Vector AsT3Vector_4888(const tf3Vector& v)
{
    t3Vector r;
    r.x = v.m[0];
    r.y = v.m[1];
    r.z = v.m[2];
    return r;
}


typedef int (*Tris_4888)(void*, void*, void*, sWsHit_4888*, int);
typedef int (*Hit_4888)(void*, void*, void*);

void* cWorld_getSphereTreeInfo_4888(void* self, void* a1) __asm__("cWorld_getSphereTreeInfo__FPvT0");
void* cWorld_getPolyModelInfo_4888(void* self, void* a1) __asm__("cWorld_getPolyModelInfo__FPvT0");
void* tPolyModelList_getMeshPolyModel_4888(void* self, int a1) __asm__("tPolyModelList_getMeshPolyModel__FPvi");
// PORT: callers pass the hit capacity as a fifth argument the function never reads.
extern "C" int cWorldIntersectType_IsMeshInt_cap(void* self, void* mesh, int flag, sWsHit_4888* out, int cap) __asm__("cWorldIntersectType_IsMeshInt");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, d = b * a).
static inline void vu0MulMat_4888(sWsMat_4888* d, const t4Matrix* a, const sWsMat_4888* b)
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
    sWsMat_4888 result;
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
    *d = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0CopyMat_4888(sWsMat_4888* d, const sWsMat_4888* s)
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
static inline t4Vector vu0MtxMul_4888(const t4Matrix* m, const t4Vector& v)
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

// d = v * s
static inline void ScaleTo_4888(t4Vector& d, const t4Vector& v, float s)
{
    Vec4ScaleOut(d, v, s);
}

// v * s
static inline t4Vector Scale_4888(const t4Vector& v, float s)
{
    t4Vector r;
    ScaleTo_4888(r, v, s);
    return r;
}

// A vector built from four floats.
struct sVecK_4888 : public t4Vector {
    sVecK_4888(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

// Component-wise product.
static inline sVecK_4888 MulVec_4888(const t4Vector& a, const t4Vector& b)
{
    return sVecK_4888(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
}

static inline t4Vector Row_4888(const sWsMat_4888& m, int i)
{
    return m.row[i];
}

// In-place inverse of a rigid transform: transpose the rotation, rotate the negated translation back.
static inline void InvertOrtho_4888(sWsMat_4888& m)
{
    float f;
    f = m.row[0].y;
    m.row[0].y = m.row[1].x;
    m.row[1].x = f;
    f = m.row[0].z;
    m.row[0].z = m.row[2].x;
    m.row[2].x = f;
    f = m.row[1].z;
    m.row[1].z = m.row[2].y;
    m.row[2].y = f;
    t4Vector v = Scale_4888(Row_4888(m, 3), -1.0f);
    v.w = 0.0f;
    v = vu0MtxMul_4888(&m, v);
    v.w = 1.0f;
    m.row[3] = v;
}

// Part record i of an instance definition.
static inline sWsPart_4888* GetPart_4888(sWsInstDef_4888* def, int i)
{
    return &def->parts[i];
}

// intersect_instanceIntersect's mode (names ours; On Tour's parameter is int flags): [U] kInstIntersect_PlainParts
// tests only the meshes without a surface type (part id eST_Undefined), kInstIntersect_SurfaceParts only those with
// one, any other mode every mesh. cOverlapList_terrainIntersect passes kInstIntersect_SurfaceParts,
// staticObjectIntersect one or the other.
enum { kInstIntersect_PlainParts = 1, kInstIntersect_SurfaceParts = 2 };

// Collects the triangle hits of instance `node` against query q into buf (mode 1: unnamed parts only, mode 2: named
// parts only); bone matrices come from the instance's animated object or are built here from the skeleton.
extern "C" int func_4888(cWorldIntersectType* q, tInstanceRecord* node, sWsHit_4888* buf, int cap, int mode) __asm__("intersect_instanceIntersect");
/**
 * Intersects a world query with one instance, writing up to @p cap hits.
 *
 * If the instance has a node object whose virtual slot 38 says it handles intersection, its slot 39 does the
 * work. Otherwise, for model types 1-3, transforms the query into the instance's space and tests its sphere tree
 * or polygon meshes (cWorldIntersectType_IsMeshInt), filling the hits with this instance's data.
 *
 * @param intersectType     the world intersection query (On Tour cWorldIntersectType)
 * @param node  the instance record
 * @param buf   out: the hit array
 * @param cap   room left in @p buf
 * @param mode  intersection flags
 * @return the number of hits written
 */
extern "C" int func_4888(cWorldIntersectType* intersectType, tInstanceRecord* node, sWsHit_4888* buf, int cap, int mode)
{
    if (node->m_pActiveNode != 0) {
        if (node->m_pActiveNode->hasIntersect()) {
            return node->m_pActiveNode->intersect(*intersectType, buf, cap, mode);
        }
    }
    int type = ((sWsInstDef_4888*)node->m_pCollideRecord)->type;
    if (type != CR_SphereTree && type != CR_Polygon && type != CR_Box)
        return 0;
    cInstanceNode* obj = node->m_pActiveNode;
    sWsMat_4888 mats[24];
    const t4Matrix* pMat = &(*(sWsMat_4888*)&node->m_fmTransform);
    int useLocal = 1;
    const t4Matrix* boneMats = mats;
    if (obj != 0) {
        if (obj->hasAnimMats()) {
            useLocal = 0;
            boneMats = obj->getInstAnimMats(node);
        } else {
            pMat = obj->getRootTransform1(node);
        }
    }
    tModelRecord* tbl = node->m_Model;
    tMeshHeirarchyRecord* bone = tbl->m_MeshHeirarchy;
    float instScale = node->m_fScale;
    t4Vector scl;
    scl.x = instScale;
    scl.y = instScale;
    scl.z = instScale;
    scl.w = 1.0f;
    int n = 0;
    const t4Matrix* boneMat = boneMats;
    for (int i = 0, k = 0; i < tbl->m_iNumMeshes; i++, bone++, boneMat++) {
        if (useLocal) {
            int parent = bone->m_iParentID;
            if (parent != tMeshHeirarchyRecord::kNoParent) {
                sWsMat_4888 productCopy;
                sWsMat_4888 scaledLocal;
                t4Vector res;
                t4Vector translation;
                sWsMat_4888* lm = ((sWsMat_4888*)bone->m_pMeshMatrix);
                res = lm->row[0];
                scaledLocal.row[0] = res;
                res = lm->row[1];
                scaledLocal.row[1] = res;
                res = lm->row[2];
                scaledLocal.row[2] = res;
                translation = lm->row[3];
                res.x = translation.x * scl.x;
                res.y = translation.y * scl.y;
                res.z = translation.z * scl.z;
                res.w = translation.w * scl.w;
                scaledLocal.row[3] = res;
                sWsMat_4888 product;
                sWsMat_4888* pt2 = &productCopy;
                sWsMat_4888* pt = &product;
                vu0MulMat_4888(pt, &mats[parent], &scaledLocal);
                vu0CopyMat_4888(pt2, pt);
                vu0CopyMat_4888(&mats[i], pt2);
            } else {
                sWsMat_4888 productCopy;
                sWsMat_4888 scaledLocal;
                t4Vector res;
                t4Vector translation;
                sWsMat_4888* lm = ((sWsMat_4888*)bone->m_pMeshMatrix);
                res = lm->row[0];
                scaledLocal.row[0] = res;
                res = lm->row[1];
                scaledLocal.row[1] = res;
                res = lm->row[2];
                scaledLocal.row[2] = res;
                translation = lm->row[3];
                res.x = translation.x * scl.x;
                res.y = translation.y * scl.y;
                res.z = translation.z * scl.z;
                res.w = translation.w * scl.w;
                scaledLocal.row[3] = res;
                sWsMat_4888 product;
                sWsMat_4888* pt2 = &productCopy;
                sWsMat_4888* pt = &product;
                vu0MulMat_4888(pt, pMat, &scaledLocal);
                vu0CopyMat_4888(pt2, pt);
                vu0CopyMat_4888(&mats[i], pt2);
            }
        }
        if (bone->m_Mesh == 0)
            continue;
        if (mode == kInstIntersect_SurfaceParts) {
            if (GetPart_4888(((sWsInstDef_4888*)node->m_pCollideRecord), i)->id == eST_Undefined) {
                if (type != CR_Box)
                    k++;
                continue;
            }
        } else if (mode == kInstIntersect_PlainParts) {
            if (GetPart_4888(((sWsInstDef_4888*)node->m_pCollideRecord), i)->id != eST_Undefined) {
                if (type != CR_Box)
                    k++;
                continue;
            }
        }
        sWsHit_4888 ii[64];
#ifdef HOST
        // online determinism (docs/online/ROLLBACK.md section 7): the triangle tests leave the spline / face / segment /
        // T / u / v fields unset, and buf[n] = ii[j] passes them on (to the riders' contact cache,
        // cRider::CollideIntersectInfo): host stack words otherwise
        __builtin_memset(ii, 0, sizeof ii);
#endif /* HOST */
        sWsMat_4888 inv = *boneMat;
        InvertOrtho_4888(inv);
        int inum = 0;
        bxSphereTree* tri = 0;
        intersectType->Transform(inv, 1.0f / node->m_fScale);
        if (type == CR_Box) {
#if RETAIL_VTABLES
            inum = ((Tris_4888)((sWsVtSlot*)VPTR_AT(intersectType, 80))[7].fn)(vthis(intersectType, ((sWsVtSlot*)VPTR_AT(intersectType, 80))[7]), ((char*)bone->m_Mesh), (char*)&bone->m_Mesh->m_fvMax, ii, 64);
#else
            inum = intersectType->IsBoxInt(AsT3Vector_4888(bone->m_Mesh->m_fvMin),
                                           AsT3Vector_4888(bone->m_Mesh->m_fvMax), ii, 64);
#endif /* RETAIL_VTABLES */
        } else {
#if RETAIL_VTABLES
            if (((Hit_4888)((sWsVtSlot*)VPTR_AT(intersectType, 80))[9].fn)(vthis(intersectType, ((sWsVtSlot*)VPTR_AT(intersectType, 80))[9]), ((char*)bone->m_Mesh), (char*)&bone->m_Mesh->m_fvMax)) {
#else
            if (intersectType->IsInBoxTransformed(AsT3Vector_4888(bone->m_Mesh->m_fvMin),
                                                  AsT3Vector_4888(bone->m_Mesh->m_fvMax))) {
#endif /* RETAIL_VTABLES */
                if (type == CR_SphereTree) {
                    tri = (bxSphereTree*)((tSphTreeList*)cWorld_getPolyModelInfo_4888(cWorld_m_pTheWorld,
                            node))->getMeshTree(k);
                    inum = intersectType->IsSphTreeInt(tri, ii, 64);
                } else {
                    inum = cWorldIntersectType_IsMeshInt_cap(intersectType, tPolyModelList_getMeshPolyModel_4888(cWorld_getSphereTreeInfo_4888(cWorld_m_pTheWorld, node), k),
                                             bone->m_Mesh->m_iFlags & 1, ii, 64);
                }
            }
            k++;
        }
        intersectType->UnTransform();
        for (int j = 0; j < inum; j++) {
#ifdef HOST
            if (n >= cap) {             // the hit-array guard: retail writes past the caller's array (worldinttypes.h)
                HostHitArrayFull("intersect_instanceIntersect", cap);
                return n;
            }
#endif /* HOST */
            ii[j].Inorm = vu0MtxMul_4888(boneMat, ii[j].Inorm);
            buf[n] = ii[j];
            buf[n].Ipos = vu0MtxMul_4888(boneMat, MulVec_4888(buf[n].Ipos, scl));
            buf[n].HitType = 1;
            buf[n].Inst = node;
            buf[n].Mesh = i;
            buf[n].Stype = -1;
            buf[n].SphTree = tri;
            buf[n].Ivel = *t4vect_Zero_4888;
            buf[n].Iangvel = *t4vect_Zero_4888;
            buf[n].Patch = 0;
            if (GetPart_4888(((sWsInstDef_4888*)node->m_pCollideRecord), i)->id != eST_Undefined)
                buf[n].Stype = GetPart_4888(((sWsInstDef_4888*)node->m_pCollideRecord), i)->id;
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", intersect_staticSplineSegmentIntersect);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm throughout; needs C fallbacks off-PS2.
struct sV_335128
{
    float x, y, z, w;
    sV_335128() {}
    // t4vect::x()/y()/z()/w() in On Tour (component accessors returning a reference).
    float& X() { return x; }
    float& Y() { return y; }
    float& Z() { return z; }
    float& W() { return w; }
} __attribute__((aligned(16)));

extern sV_335128 t4vect_Zero_335128 __asm__("t4vect_Zero");

struct sF5_335128 {
    float v[5];
};
// Segment brackets for the golden-section refinement, by nearest sample.
extern const sF5_335128 D_0048E560_335128 __asm__("D_0048E560");
extern const sF5_335128 D_0048E578_335128 __asm__("D_0048E578");



// PORT: PS2-only VU0 macro-mode asm (4x4 matrix times vector).
static inline sV_335128 MatMulV_335128(const sV_335128* m, const sV_335128& v)
{
#if EE_INLINE_ASM
    sV_335128 r;
    __asm__(
        "lqc2       $vf8, %2\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "lqc2       $vf5, 0x10(%1)\n"
        "lqc2       $vf6, 0x20(%1)\n"
        "lqc2       $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2       $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    sV_335128 r;
    r.x = m->x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x * v.w;
    r.y = m->y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y * v.w;
    r.z = m->z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z * v.w;
    r.w = m->w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV_335128 Sub_335128(const sV_335128& a, const sV_335128& b)
{
#if EE_INLINE_ASM
    sV_335128 r;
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
    sV_335128 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV_335128 Add_335128(const sV_335128& a, const sV_335128& b)
{
#if EE_INLINE_ASM
    sV_335128 r;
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
    sV_335128 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sV_335128 Scale_335128(const sV_335128& v, float s)
{
#if EE_INLINE_ASM
    sV_335128 r;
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
    sV_335128 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector length).
static inline float Length_335128(const sV_335128& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float Dot_335128(const sV_335128& a, const sV_335128& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline sV_335128 Normalize_335128(const sV_335128& v)
{
#if EE_INLINE_ASM
    sV_335128 r;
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
    sV_335128 r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Clamp_335128(float x, float hi)
{
    return x >= 0.0f ? MinOf(x, hi) : 0.0f;
}

// On Tour: splineEval(const t4Matrix& emat, float w): the point at w, (w^3, w^2, w, 1) through the coefficient rows.
// The components are set through the reference accessors, w first, as On Tour does.
static inline sV_335128 splineEval_335128(const sV_335128* emat, float w)
{
    sV_335128 v;
    v.W() = 1.0f;
    v.Z() = w;
    v.Y() = w * v.Z();
    v.X() = w * v.Y();
    return MatMulV_335128(emat, v);
}

// On Tour: splineSlope(const t4Matrix& emat, float w): the tangent at w, (3w^2, 2w, 1, 0).
static inline sV_335128 splineSlope_335128(const sV_335128* emat, float w)
{
    sV_335128 v;
    v.W() = 0.0f;
    v.Z() = 1.0f;
    v.Y() = w * 2.0f;
    v.X() = w * (w * 3.0f);
    return MatMulV_335128(emat, v);
}

static inline void reset_335128(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    (*(sV_335128*)&h->Ivel) = t4vect_Zero_335128;
    (*(sV_335128*)&h->Iangvel) = t4vect_Zero_335128;
    h->T = 0;
    h->u = 0;
    h->v = 0;
}

// intersect::staticSplineSegmentIntersect (On Tour name): closest point on a spline segment to intersectpos,
// a coarse 4-segment scan, then a golden-section search.
// The unit declares intersect_staticSplineSegmentIntersect with an int last parameter; bind the typed definition by asm label.
extern "C" void intersect_staticSplineSegmentIntersect_typed(tSplineSegmentRecord* pSplineSeg, tBoundBox* box,
                                                             const sV_335128* intersectpos, bool* hit,
                                                             float* intersectdist, tIntersectInfo* intersectinfo)
    __asm__("intersect_staticSplineSegmentIntersect");
/**
 * Finds the point of a spline segment nearest @p intersectpos and records it when it beats the best hit so far.
 *
 * Returns at once when the segment's box (+0x6C min, +0x78 max) misses @p box. Otherwise samples the cubic (coefficient
 * rows at +0x10: point = rows times (w^3, w^2, w, 1)) at w = 0, 0.25 .. 1, takes the chord nearest @p intersectpos, and
 * runs a golden-section search (ratio 0.618034, at most 24 steps, until the bracket is under 0.0005) inside the bracket
 * D_0048E560/D_0048E578 give for that chord. When no hit is recorded yet or the result is nearer than
 * @p intersectdist, sets @p hit and @p intersectdist and resets @p intersectinfo, storing the point, the normalised
 * tangent there as the normal, the owner's (+0x68) +0x28 word as the surface id, the owner as the spline record and the
 * parameter as T. Called by cOverlapList_splineIntersect, cBXNash_splineIntersect and the spline octree walkers (nash_privy_QueryHelper_helpX7,
 * nash_Cell_descend6).
 *
 * @param pSplineSeg  the spline segment
 * @param box  the query box
 * @param intersectpos  the point to test
 * @param hit  in/out: whether a hit is recorded
 * @param intersectdist  in/out: the distance of the recorded hit
 * @param intersectinfo  out: the hit record (0x80 bytes)
 */
extern "C" void intersect_staticSplineSegmentIntersect_typed(tSplineSegmentRecord* pSplineSeg, tBoundBox* box,
                                                             const sV_335128* intersectpos, bool* hit,
                                                             float* intersectdist, tIntersectInfo* intersectinfo)
{
    if (box->MaxPoint.x < pSplineSeg->m_fvMin.m[0] || box->MinPoint.x > pSplineSeg->m_fvMax.m[0] ||
        box->MaxPoint.y < pSplineSeg->m_fvMin.m[1] || box->MinPoint.y > pSplineSeg->m_fvMax.m[1] ||
        box->MaxPoint.z < pSplineSeg->m_fvMin.m[2] || box->MinPoint.z > pSplineSeg->m_fvMax.m[2]) {
        return;
    }

    int i;
    sV_335128 lastp;
    const float kTopSplit = 0.618034f;
    const float kBottomSplit = 1.0f - kTopSplit;
    float dist0, dist1, dist2, dist3;
    float x0 = 0.0f;
    float x3 = 1.0f;
    sV_335128 nextp;
    sV_335128 tmp;
    lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x0);
    float cd = Length_335128(Sub_335128(*intersectpos, lastp));
    int ci = 0;
    for (i = 1; i < 5; i++) {
        nextp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), i * 0.25f);
        tmp = Sub_335128(nextp, lastp);
        float chordFraction = Dot_335128(Sub_335128(*intersectpos, lastp), tmp) / Dot_335128(tmp, tmp);
        chordFraction = Clamp_335128(chordFraction, 1.0f);
        tmp = Add_335128(lastp, Scale_335128(tmp, chordFraction));
        float chordDist = Length_335128(Sub_335128(*intersectpos, tmp));
        if (chordDist < cd) {
            ci = i;
            cd = chordDist;
        }
        lastp = nextp;
    }
    const sF5_335128 minx = D_0048E560_335128;
    const sF5_335128 maxx = D_0048E578_335128;
    x0 = minx.v[ci];
    x3 = maxx.v[ci];
    float x1 = x0 + (x3 - x0) * kBottomSplit;
    float x2 = x0 + (x3 - x0) * kTopSplit;
    lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x0);
    dist0 = Length_335128(Sub_335128(lastp, *intersectpos));
    lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x1);
    dist1 = Length_335128(Sub_335128(lastp, *intersectpos));
    lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x2);
    dist2 = Length_335128(Sub_335128(lastp, *intersectpos));
    lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x3);
    dist3 = Length_335128(Sub_335128(lastp, *intersectpos));
    float lastd = dist2;
    float lastt = x2;
    for (i = 0; i < 24 && !(AbsF(x3 - x0) <= 0.0005f); i++) {
        if (dist2 < dist1) {
            x0 = x1;
            x1 = x2;
            x2 = x1 * kTopSplit + x3 * kBottomSplit;
            lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x2);
            float tmp = Length_335128(Sub_335128(lastp, *intersectpos));
            dist0 = dist1;
            dist1 = dist2;
            dist2 = tmp;
            lastt = x2;
            lastd = tmp;
        } else {
            x3 = x2;
            x2 = x1;
            x1 = x2 * kTopSplit + x0 * kBottomSplit;
            lastp = splineEval_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), x1);
            float tmp = Length_335128(Sub_335128(lastp, *intersectpos));
            dist3 = dist2;
            dist2 = dist1;
            dist1 = tmp;
            lastt = x1;
            lastd = tmp;
        }
    }
    if (!*hit || lastd < *intersectdist) {
        *hit = true;
        *intersectdist = lastd;
        reset_335128(intersectinfo);
        (*(sV_335128*)&intersectinfo->Ipos) = lastp;
        (*(sV_335128*)&intersectinfo->Inorm) = Normalize_335128(splineSlope_335128(((sV_335128*)&pSplineSeg->m_fmBasisMat), lastt));
        intersectinfo->Stype = pSplineSeg->m_Parent->m_eSurfaceType;
        intersectinfo->Inst = 0;
        intersectinfo->Mesh = -1;
        (*(void**)&intersectinfo->Spline) = ((char*)pSplineSeg->m_Parent);
        intersectinfo->T = lastt;
        intersectinfo->Seg = -1;
        intersectinfo->Patch = 0;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", TerrainCallback_intersectpatch);
#ifdef SKIP_ASM
extern t4Vector t4vect_Zero[];



static inline int overlap_335960(const cWorldIntersectType* q, const tPatchRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline void reset_335960(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    h->Ivel = *t4vect_Zero;
    h->Iangvel = *t4vect_Zero;
    (*(int*)&h->T) = 0;
    h->u = 0;
    h->v = 0;
}

/**
 * Intersects one patch with a terrain query and appends the hit to the query's hit list.
 *
 * Skips the patch unless both bits of 0x41 are set in its flags (m_sSurfaceFlags) and its box (m_fvMin, m_fvMax)
 * overlaps the query's box (boxMax, boxMin). Gets its forward differences from the context's cache
 * (cAIFwdDiffCache_GetFwdDiff), tests it with cWorldIntersectType_IsPatchInt and, on a hit, resets record *count of the
 * hit array (On Tour tIntersectInfo::Init), stores position, normal, the patch's surface id (m_sSurfaceType), the
 * patch, the parameter, and u and v, and increments the count. The count is not checked against the maximum. Called per
 * patch by the Nash terrain walk (cBXNash_terrainIntersect, nash_privy_QueryHelper_helpX5, nash_privy_QueryHelper_help,
 * nash_Cell_descend4).
 *
 * @param vctx  the terrain query: query, hit array, maximum, count pointer, hint, AI forward-difference cache
 * @param vobj  the patch
 */
extern "C" void TerrainCallback_intersectpatch(void* vctx, void* vobj)
{
    TerrainCallback* ctx = (TerrainCallback*)vctx;
    tPatchRecord* obj = (tPatchRecord*)vobj;
    t4Vector pos;
    t4Vector nrm;
    t4Vector uv;
    void* node;
    float dist;
    if ((obj->m_sSurfaceFlags & tPatchRecord::kCollideFlags) != tPatchRecord::kCollideFlags) return;
    if (!overlap_335960(ctx->intersecttype, obj)) return;
    cAIFwdDiffCache_GetFwdDiff(((void*)ctx->fwddiffcache), obj, &node);
    if (!cWorldIntersectType_IsPatchInt(ctx->intersecttype, obj, node, &pos, &nrm, &dist, &uv, ctx->hint)) return;
#ifdef HOST
    if (*ctx->numintersectinfo >= ctx->maxintersectinfo) {  // the hit-array guard (worldinttypes.h)
        HostHitArrayFull("TerrainCallback_intersectpatch", ctx->maxintersectinfo);
        return;
    }
#endif /* HOST */
    reset_335960(&(ctx->intersectinfo)[*ctx->numintersectinfo]);
    (ctx->intersectinfo)[*ctx->numintersectinfo].Ipos = pos;
    (ctx->intersectinfo)[*ctx->numintersectinfo].Inorm = nrm;
    (ctx->intersectinfo)[*ctx->numintersectinfo].Stype = obj->m_sSurfaceType;
    (ctx->intersectinfo)[*ctx->numintersectinfo].Patch = obj;
    (ctx->intersectinfo)[*ctx->numintersectinfo].Iparam = dist;
    (ctx->intersectinfo)[*ctx->numintersectinfo].u = uv.x;
    (ctx->intersectinfo)[*ctx->numintersectinfo].v = uv.y;
    (*ctx->numintersectinfo)++;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", TerrainCallback_intersectinstance);
#ifdef SKIP_ASM
static inline int overlapNode_335B90(const cWorldIntersectType* q, const tInstanceRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapBox_335B90(const cWorldIntersectType* q, const tBoundBox* o)
{
    int r = 0;
    if (q->boxMax.x > o->MinPoint.x && q->boxMin.x < o->MaxPoint.x &&
        q->boxMax.y > o->MinPoint.y && q->boxMin.y < o->MaxPoint.y &&
        q->boxMax.z > o->MinPoint.z && q->boxMin.z < o->MaxPoint.z) {
        r = 1;
    }
    return r;
}

static inline void collect_335B90(TerrainCallback* ctx, tInstanceRecord* node)
{
    int n = *ctx->numintersectinfo;
    *ctx->numintersectinfo += intersect_instanceIntersect(ctx->intersecttype, node, &ctx->intersectinfo[n], ctx->maxintersectinfo - n, 2);
}

/**
 * Intersects one instance with a terrain query and adds its hits to the query's hit list.
 *
 * Skips instances without a m_pCollideRecord. A flag 0x20 instance is box-tested against its stored box (m_fvMin,
 * m_fvMax); a flag 0x40 one needs a non-null object (m_pActiveNode) that answers true through virtual slot 44
 * (hasBoundBox) and whose slot 45 box (getBoundBox) overlaps. Each overlapping instance goes to
 * intersect_instanceIntersect (mode 2) at record *count with the room left, and the count grows by its result. Called
 * per instance by the Nash terrain walk (cBXNash_terrainIntersect, nash_privy_QueryHelper_helpX5,
 * nash_privy_QueryHelper_help, nash_Cell_descend4).
 *
 * @param vctx  the terrain query: query, hit array, maximum, count pointer
 * @param vnode  the instance
 */
extern "C" void TerrainCallback_intersectinstance(void* vctx, void* vnode)
{
    TerrainCallback* ctx = (TerrainCallback*)vctx;
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    if (node->m_pCollideRecord == 0) return;
    int flags = node->m_iFlags;
    if (flags & 0x20) {
        if (overlapNode_335B90(ctx->intersecttype, node)) {
            collect_335B90(ctx, node);
        }
    } else if (flags & 0x40) {
        if (node->m_pActiveNode == 0) return;
        if (node->m_pActiveNode->hasBoundBox()) {
            tBoundBox* objBox = (tBoundBox*)node->m_pActiveNode->getBoundBox();
            if (overlapBox_335B90(ctx->intersecttype, objBox)) {
                collect_335B90(ctx, node);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_terrainIntersect);
#ifdef SKIP_ASM
extern "C" void nash_Cell_descend4(nash_Cell* self, void* ctx);

static inline void collect_335D78(nash_Cell* node, TerrainCallback* ctx)
{
    nash_Node* p;
    for (p = node->nodesinside[1].head; p != 0; p = p->next) {
        TerrainCallback_intersectpatch(ctx, p);
    }
    for (p = node->nodesinside[0].head; p != 0; p = p->next) {
        TerrainCallback_intersectinstance(ctx, p);
    }
    if (node->children[0][0][0] != 0) node->children[0][0][0]->descend4(ctx);
    if (node->children[0][0][1] != 0) node->children[0][0][1]->descend4(ctx);
    if (node->children[0][1][0] != 0) node->children[0][1][0]->descend4(ctx);
    if (node->children[0][1][1] != 0) node->children[0][1][1]->descend4(ctx);
    if (node->children[1][0][0] != 0) node->children[1][0][0]->descend4(ctx);
    if (node->children[1][0][1] != 0) node->children[1][0][1]->descend4(ctx);
    if (node->children[1][1][0] != 0) node->children[1][1][0]->descend4(ctx);
    if (node->children[1][1][1] != 0) node->children[1][1][1]->descend4(ctx);
}

// Queries octant i of the Nash (retail walks octant[2][2][2] in flat order, 0-7).
static inline void queryCell_335D78(cBXNash* nash, int i, tBoundBox* box, TerrainCallback* ctx)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        nash_Cell* tree = cell->rootcell;
        nash_privy_QueryHelper helper;
        char* flag = (char*)&helper;
        int r = ((nash_CellKey*)cell)->proximitytest(box);
        if (r == 0) {
            collect_335D78(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX5(flag, ctx, ctx, box, tree, cell);
        }
    }
}


/**
 * Intersects a query with the terrain of the Nash's octree, storing the hits; returns their count.
 *
 * Builds a terrain query context (the query, @p hits, @p cap, a local count, @p hitCache and the AI forward-difference
 * cache TheAIFwdDiffCache) and the query's box (boxMin, boxMax). For each of the eight octants with a root cell,
 * nash_CellKey_proximitytest 0 (inside) feeds the cell's patch list (nodesinside[1]) to TerrainCallback_intersectpatch,
 * its instance list (nodesinside[0]) to TerrainCallback_intersectinstance and its children to nash_Cell_descend4; 2
 * (crossing) goes to nash_privy_QueryHelper_helpX5. Called by cBXNash_terrainIntersect1.
 *
 * @param vq  the query (On Tour cWorldIntersectType)
 * @param hits  out: the hit records
 * @param cap  the number of records @p hits holds
 * @param hitCache  passed to cWorldIntersectType_IsPatchInt for each patch (On Tour tIntHint *hint)
 * @return the number of hits stored
 */
int cBXNash::terrainIntersect(cWorldIntersectType& vq, tIntersectInfo* hits, int cap, tIntHint* hitCache)
{
    cBXNash* nash = this;
    cWorldIntersectType* query = (cWorldIntersectType*)&vq;
    TerrainCallback ctx;
    tBoundBox box;
    int count;
    ctx.intersecttype = query;
    ctx.intersectinfo = hits;
    ctx.maxintersectinfo = cap;
    ctx.numintersectinfo = &count;
    ctx.hint = hitCache;
    ctx.fwddiffcache = nash->TheAIFwdDiffCache;
    box.MinPoint = (*(&query->boxMin));
    box.MaxPoint = (*(&query->boxMax));
    TerrainCallback* pctx = &ctx;
    count = 0;
    queryCell_335D78(nash, 0, &box, pctx);
    queryCell_335D78(nash, 1, &box, pctx);
    queryCell_335D78(nash, 2, &box, pctx);
    queryCell_335D78(nash, 3, &box, pctx);
    queryCell_335D78(nash, 4, &box, pctx);
    queryCell_335D78(nash, 5, &box, pctx);
    queryCell_335D78(nash, 6, &box, pctx);
    queryCell_335D78(nash, 7, &box, pctx);
    return count;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/intersect", cBXNash_terrainIntersect1);
#ifdef SKIP_ASM
static inline int isBetter_00336850(tIntersectInfo* a, tIntersectInfo* b)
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
 * Returns the parameter of the Nash terrain hit nearest the query's ideal parameter, copying that hit to @p out.
 *
 * Collects up to 64 hits with cBXNash_terrainIntersect and returns -1.0 when there are none. Otherwise picks the hit whose
 * parameter (Iparam) is closest to the query's virtual slot 3 (On Tour GetIdealParam); ties go to an instance hit over
 * a patch hit, then to the smaller m_RID (of the instances, or of the patches) (On Tour orderIntersectInfo). Called on
 * SSXApp->Game->BXNash by the camera (cCamera_avoidGround), the rider (cRider_putAt, cRider_GetNISEndPosition), the air
 * predictor and others.
 *
 * @param intersectType  the query (On Tour cWorldIntersectType)
 * @param out  out: the chosen hit
 * @param hint  passed through to cBXNash_terrainIntersect (On Tour tIntHint *hint; cCamera_avoidGround passes its intersection hint)
 * @return the chosen hit's parameter, or -1.0
 */
float cBXNash::terrainIntersect1(cWorldIntersectType& intersectType, tIntersectInfo& out, tIntHint* hint)
{
    tIntersectInfoElem hits[64];
    int n = terrainIntersect(intersectType, hits, 0x40, hint);
    if (n == 0) {
        return -1.0f;
    }
    int best = 0;
    float ref = intersectType.GetIdealParam();
    float bestDiff = AbsF(hits[0].Iparam - ref);
    for (int i = 1; i < n; i++) {
        float paramDiff = AbsF(hits[i].Iparam - ref);
        if (paramDiff < bestDiff) {
            bestDiff = paramDiff;
            best = i;
        } else if (paramDiff == bestDiff) {
            if (isBetter_00336850(&hits[i], &hits[best])) {
                best = i;
            }
        }
    }
    out = hits[best];
    return out.Iparam;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_getGroundHeight);
#ifdef SKIP_ASM
extern "C" void nash_privy_QueryHelper_help(nash_privy_QueryHelper* helper, TerrainCallback* q, TerrainCallback* q2,
                                            VerticalLineProximityTest* test, nash_Cell* node, nash_CellKey* cell);

static inline float clamp_003369D8(float v, float lo, float hi)
{
    if (v >= lo) return MinOf(v, hi);
    return lo;
}

static inline int isBetter_003369D8(tIntersectInfo* a, tIntersectInfo* b)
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

static inline void visit_003369D8(nash_Octant* c, nash_privy_QueryHelper* helper, TerrainCallback* q,
                                  VerticalLineProximityTest* p)
{
    helper->help(q, q, p, c->rootcell, &c->rootkey);
}

/**
 * Finds the terrain straight above or below @p pos; on a hit stores its position and normal and returns true.
 *
 * Builds a vertical cWorldLine from 100000 below to 100000 above @p pos (precision 2, ideal parameter at 20 units above
 * @p pos, clamped to 0..1) and a terrain query on it (64 hit records, no hint, the AI forward-difference cache
 * TheAIFwdDiffCache), then walks each of the eight octants that has a root cell with nash_privy_QueryHelper_help.
 * Returns false without hits; otherwise picks the hit whose height (z) is closest to @p pos's, ties going to an
 * instance hit and then to the smaller m_RID, and copies that hit's position and normal out. Called by
 * cSSXScriptEngine_GetAnchorOrientation.
 *
 * @param pos  the point (x, y, z)
 * @param outP  out: the hit position
 * @param outN  out: the hit normal
 * @return true on a hit, otherwise false
 */
bool cBXNash::getGroundHeight(float* pos, t4Vector& outP, t4Vector& outN)
{
    char seg[176];
    float lo = pos[2] - 100000.0f;
    float hi = pos[2] + 100000.0f;
    float idealParam = clamp_003369D8((pos[2] + 20.0f - lo) / (hi - lo), 0.0f, 1.0f);
    {
        t4Vector lineStart;
        lineStart.x = pos[0];
        lineStart.y = pos[1];
        lineStart.z = lo;
        lineStart.w = 1.0f;
        t4Vector lineEnd;
        lineEnd.x = pos[0];
        lineEnd.y = pos[1];
        lineEnd.z = hi;
        lineEnd.w = 1.0f;
        new (seg) cWorldLine(lineStart, lineEnd, idealParam, kIntPrecision_High);
    }
    tIntersectInfoElem hits[64];
    TerrainCallback terrainQuery;
    terrainQuery.intersecttype = (cWorldLine*)seg;
    terrainQuery.intersectinfo = hits;
    terrainQuery.maxintersectinfo = 0x40;
    // The walk's state, kept together as in retail: the hit count, the line test, then one empty helper per octant.
    struct {
        int count;
        VerticalLineProximityTest lineTest;
        nash_privy_QueryHelper helpers[8];
    } walk;
    terrainQuery.numintersectinfo = &walk.count;
    terrainQuery.hint = 0;
    terrainQuery.fwddiffcache = TheAIFwdDiffCache;
    walk.count = 0;
    walk.lineTest.position = (t4Vector*)pos;
    VerticalLineProximityTest* ctx = &walk.lineTest;
    nash_Octant* octant0 = &octant[0][0][0];
    nash_Octant* octant1 = &octant[0][0][1];
    nash_Octant* octant2 = &octant[0][1][0];
    nash_Octant* octant3 = &octant[0][1][1];
    nash_Octant* octant4 = &octant[1][0][0];
    nash_Octant* octant5 = &octant[1][0][1];
    nash_Octant* octant6 = &octant[1][1][0];
    nash_Octant* octant7 = &octant[1][1][1];
    if (((void*)octant[0][0][0].rootcell)) visit_003369D8(octant0, &walk.helpers[0], &terrainQuery, ctx);
    if (((void*)octant[0][0][1].rootcell)) visit_003369D8(octant1, &walk.helpers[1], &terrainQuery, ctx);
    if (((void*)octant[0][1][0].rootcell)) visit_003369D8(octant2, &walk.helpers[2], &terrainQuery, ctx);
    if (((void*)octant[0][1][1].rootcell)) visit_003369D8(octant3, &walk.helpers[3], &terrainQuery, ctx);
    if (((void*)octant[1][0][0].rootcell)) visit_003369D8(octant4, &walk.helpers[4], &terrainQuery, ctx);
    if (((void*)octant[1][0][1].rootcell)) visit_003369D8(octant5, &walk.helpers[5], &terrainQuery, ctx);
    if (((void*)octant[1][1][0].rootcell)) visit_003369D8(octant6, &walk.helpers[6], &terrainQuery, ctx);
    if (((void*)octant[1][1][1].rootcell)) visit_003369D8(octant7, &walk.helpers[7], &terrainQuery, ctx);
    if (walk.count == 0) {
        return false;
    }
    float ref = pos[2];
    int best = 0;
    float bestDiff = AbsF(hits[0].Ipos.z - ref);
    for (int i = 1; i < walk.count; i++) {
        float heightDiff = AbsF((hits + i)->Ipos.z - ref);
        if (heightDiff < bestDiff) {
            bestDiff = heightDiff;
            best = i;
        } else if (heightDiff == bestDiff) {
            if (isBetter_003369D8(hits + i, hits + best)) {
                best = i;
            }
        }
    }
    outP = (hits + best)->Ipos;
    outN = (hits + best)->Inorm;
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", StaticObjectCallback_intersectinstance);
#ifdef SKIP_ASM
static inline int overlapNode_336D40(const cWorldIntersectType* q, const tInstanceRecord* n)
{
    int r = 0;
    if (q->boxMax.x > n->m_fvMin.m[0] && q->boxMin.x < n->m_fvMax.m[0] &&
        q->boxMax.y > n->m_fvMin.m[1] && q->boxMin.y < n->m_fvMax.m[1] &&
        q->boxMax.z > n->m_fvMin.m[2] && q->boxMin.z < n->m_fvMax.m[2]) {
        r = 1;
    }
    return r;
}

static inline int overlapBox_336D40(const cWorldIntersectType* q, const tBoundBox* o)
{
    int r = 0;
    if (q->boxMax.x > o->MinPoint.x && q->boxMin.x < o->MaxPoint.x &&
        q->boxMax.y > o->MinPoint.y && q->boxMin.y < o->MaxPoint.y &&
        q->boxMax.z > o->MinPoint.z && q->boxMin.z < o->MaxPoint.z) {
        r = 1;
    }
    return r;
}

static inline void collect_336D40(StaticObjectCallback* ctx, tInstanceRecord* node, int mode)
{
    int n = *ctx->numintersectinfo;
    *ctx->numintersectinfo += intersect_instanceIntersect(ctx->intersecttype, node, &ctx->intersectinfo[n], ctx->maxintersectinfo - n, mode);
}

/**
 * Intersects one instance with a static-object query and adds its hits to the query's hit list.
 *
 * A flag 0x20 instance is box-tested against its stored box (m_fvMin, m_fvMax); a flag 0x40 one asks its object
 * (m_pActiveNode) through virtual slots 44 (hasBoundBox) and 45 (getBoundBox). Each overlapping instance goes to
 * intersect_instanceIntersect at record *count with the room left, in mode 3 when the context's includeridable is set
 * and 1 otherwise, and the count grows by its result. Unlike TerrainCallback_intersectinstance it checks neither
 * m_pCollideRecord nor a null object. Called per instance by the Nash static-object walk
 * (cBXNash_staticObjectIntersect, nash_privy_QueryHelper_helpX6, nash_Cell_descend5).
 *
 * @param vctx  the static-object query: query, hit array, maximum, count pointer, include flag
 * @param vnode  the instance
 */
extern "C" void StaticObjectCallback_intersectinstance(void* vctx, void* vnode)
{
    StaticObjectCallback* ctx = (StaticObjectCallback*)vctx;
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    int mode = ctx->includeridable ? 3 : 1;
    int flags = node->m_iFlags;
    if (flags & 0x20) {
        if (overlapNode_336D40(ctx->intersecttype, node)) {
            collect_336D40(ctx, node, mode);
        }
    } else if (flags & 0x40) {
        if (node->m_pActiveNode->hasBoundBox()) {
            tBoundBox* objBox = (tBoundBox*)node->m_pActiveNode->getBoundBox();
            if (overlapBox_336D40(ctx->intersecttype, objBox)) {
                collect_336D40(ctx, node, mode);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_staticObjectIntersect);
#ifdef SKIP_ASM
extern "C" void nash_Cell_descend5(nash_Cell* self, void* ctx);

static inline void collect_336F30(nash_Cell* node, StaticObjectCallback* ctx)
{
    nash_Node* p;
    for (p = node->nodesinside[0].head; p != 0; p = p->next) {
        StaticObjectCallback_intersectinstance(ctx, p);
    }
    if (node->children[0][0][0] != 0) node->children[0][0][0]->descend5(ctx);
    if (node->children[0][0][1] != 0) node->children[0][0][1]->descend5(ctx);
    if (node->children[0][1][0] != 0) node->children[0][1][0]->descend5(ctx);
    if (node->children[0][1][1] != 0) node->children[0][1][1]->descend5(ctx);
    if (node->children[1][0][0] != 0) node->children[1][0][0]->descend5(ctx);
    if (node->children[1][0][1] != 0) node->children[1][0][1]->descend5(ctx);
    if (node->children[1][1][0] != 0) node->children[1][1][0]->descend5(ctx);
    if (node->children[1][1][1] != 0) node->children[1][1][1]->descend5(ctx);
}

// Queries octant i of the Nash (retail walks octant[2][2][2] in flat order, 0-7).
static inline void queryCell_336F30(cBXNash* nash, int i, tBoundBox* box, StaticObjectCallback* ctx)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        nash_Cell* tree = cell->rootcell;
        nash_privy_QueryHelper helper;
        char* flag = (char*)&helper;
        int r = ((nash_CellKey*)cell)->proximitytest(box);
        if (r == 0) {
            collect_336F30(tree, ctx);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX6(flag, ctx, ctx, box, tree, cell);
        }
    }
}


/**
 * Intersects a query with the instances of the Nash's octree, storing the hits; returns their count.
 *
 * Builds a static-object query context (the query, @p hits, @p cap, a local count, @p full) and the query's box
 * (boxMin, boxMax). For each of the eight octants with a root cell, nash_CellKey_proximitytest 0 (inside) feeds the
 * cell's instance list (nodesinside[0]) to StaticObjectCallback_intersectinstance and its children to
 * nash_Cell_descend5; 2 (crossing) goes to nash_privy_QueryHelper_helpX6. Called by cBXNash_staticObjectIntersect1.
 *
 * @param vq  the query (On Tour cWorldIntersectType)
 * @param hits  out: the hit records
 * @param cap  the number of records @p hits holds
 * @param full  nonzero makes StaticObjectCallback_intersectinstance pass mode 3 instead of 1 (On Tour includeRidable)
 * @return the number of hits stored
 */
int cBXNash::staticObjectIntersect(cWorldIntersectType& vq, tIntersectInfo* hits, int cap, int full)
{
    cBXNash* nash = this;
    cWorldIntersectType* query = (cWorldIntersectType*)&vq;
    StaticObjectCallback ctx;
    tBoundBox box;
    int count;
    ctx.intersecttype = query;
    ctx.intersectinfo = hits;
    ctx.maxintersectinfo = cap;
    ctx.numintersectinfo = &count;
    ctx.includeridable = full;
    box.MinPoint = (*(&query->boxMin));
    box.MaxPoint = (*(&query->boxMax));
    StaticObjectCallback* pctx = &ctx;
    count = 0;
    queryCell_336F30(nash, 0, &box, pctx);
    queryCell_336F30(nash, 1, &box, pctx);
    queryCell_336F30(nash, 2, &box, pctx);
    queryCell_336F30(nash, 3, &box, pctx);
    queryCell_336F30(nash, 4, &box, pctx);
    queryCell_336F30(nash, 5, &box, pctx);
    queryCell_336F30(nash, 6, &box, pctx);
    queryCell_336F30(nash, 7, &box, pctx);
    return count;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/intersect", cBXNash_staticObjectIntersect1);
#ifdef SKIP_ASM
static inline int isBetter_003378C0(tIntersectInfo* a, tIntersectInfo* b)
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
 * Returns the parameter of the Nash static-object hit nearest the query's ideal parameter, copying that hit to @p out.
 *
 * Collects up to 128 hits with cBXNash_staticObjectIntersect and returns -1.0 when there are none. Otherwise picks the hit whose
 * parameter (Iparam) is closest to the query's virtual slot 3 (On Tour GetIdealParam); ties go to an instance hit over
 * a patch hit, then to the smaller m_RID (of the instances, or of the patches). Called by tAvalancheNode_calculate and
 * cAirPredictor_simStep.
 *
 * @param query  the query (On Tour cWorldIntersectType)
 * @param out  out: the chosen hit
 * @param full  passed through to cBXNash_staticObjectIntersect (On Tour includeRidable)
 * @return the chosen hit's parameter, or -1.0
 */
float cBXNash::staticObjectIntersect1(cWorldIntersectType& query, tIntersectInfo& out, int full)
{
    tIntersectInfoElem hits[128];
    int n = this->staticObjectIntersect(query, hits, 0x80, full);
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
            if (isBetter_003378C0(&hits[i], &hits[best])) {
                best = i;
            }
        }
    }
    out = hits[best];
    return out.Iparam;
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", cBXNash_splineIntersect);
#ifdef SKIP_ASM
extern "C" void nash_Cell_descend6(nash_Cell* tree, SplineCallback* q);



static inline void collect_337A48(nash_Cell* tree, SplineCallback* q)
{
    for (cTypedSpaceNode* o = (cTypedSpaceNode*)tree->nodesinside[2].head; o != 0; o = (cTypedSpaceNode*)o->next) {
        int type = o->type;
        if (type == 2) {
            ((cRailSpaceNode*)o)->Rail->splineIntersect((t4Vector*)q->box, (t4Vector*)q->box, q->intersectpos,
                                                        ((int)q->splinefiltermask), q->hit, q->intersectdist,
                                                        q->intersectinfo);
        } else if (type == 3) {
            ((cFlexRailSpaceNode*)o)->FlexNode->splineIntersect((const t4Vector*)q->box, (const t4Vector*)q->box,
                                                                q->intersectpos, ((int)q->splinefiltermask), q->hit,
                                                                q->intersectdist, q->intersectinfo);
        } else if (type == 1) {
            if (((tSplineSegmentRecord*)o)->m_Parent->m_iFlags & ((int)q->splinefiltermask)) {
                intersect_staticSplineSegmentIntersect(o, ((tBoundBox*)q->box), ((t4Vector*)q->intersectpos), q->hit,
                                                       q->intersectdist, q->intersectinfo);
            }
        }
    }
    if (tree->children[0][0][0] != 0) tree->children[0][0][0]->descend6(q);
    if (tree->children[0][0][1] != 0) tree->children[0][0][1]->descend6(q);
    if (tree->children[0][1][0] != 0) tree->children[0][1][0]->descend6(q);
    if (tree->children[0][1][1] != 0) tree->children[0][1][1]->descend6(q);
    if (tree->children[1][0][0] != 0) tree->children[1][0][0]->descend6(q);
    if (tree->children[1][0][1] != 0) tree->children[1][0][1]->descend6(q);
    if (tree->children[1][1][0] != 0) tree->children[1][1][0]->descend6(q);
    if (tree->children[1][1][1] != 0) tree->children[1][1][1]->descend6(q);
}

// Queries octant i of the Nash (retail walks octant[2][2][2] in flat order, 0-7).
static inline void queryCell_337A48(cBXNash* nash, int i, tBoundBox* box, SplineCallback* q)
{
    nash_Octant* cell = &nash->octant[i >> 2][(i >> 1) & 1][i & 1];
    if (nash->octant[i >> 2][(i >> 1) & 1][i & 1].rootcell != 0) {
        nash_Cell* tree = cell->rootcell;
        nash_privy_QueryHelper helper;
        char* flag = (char*)&helper;
        int r = ((nash_CellKey*)cell)->proximitytest(box);
        if (r == 0) {
            collect_337A48(tree, q);
        } else if (r == 2) {
            nash_privy_QueryHelper_helpX7(flag, q, q, box, tree, cell);
        }
    }
}

/**
 * Finds the rails and spline segments of the Nash's octree near @p pos and records the nearest in @p intInfo.
 *
 * Builds a box of half-size @p testRadius around @p pos and a spline query (the point, @p intInfo, @p mask, a hit flag, a distance,
 * the box). For each of the eight octants with a root cell, nash_CellKey_proximitytest 0 (inside) walks the cell's
 * typed list (nodesinside[2]) and its children (nash_Cell_descend6); 2 (crossing) goes to
 * nash_privy_QueryHelper_helpX7. Typed nodes of type 2 are tested with cRailModifier_splineIntersect, type 3 with
 * cFlexRailNode_splineIntersect, and type 1 (a spline segment whose owner's m_iFlags match @p mask) with
 * intersect_staticSplineSegmentIntersect. Nothing in the code calls it; cOverlapList_splineIntersect does the same over
 * an overlap list.
 *
 * @param pos  the point to test
 * @param intInfo  out: the nearest hit (On Tour intInfo)
 * @param mask  which spline types to accept (On Tour splineFilterMask)
 * @param testRadius  the test radius
 * @return nonzero when a hit was recorded
 */
int cBXNash::splineIntersect(t4Vector* pos, tIntersectInfo* intInfo, int mask, float testRadius)
{
    tBoundBox box;
    t4Vector ext;
    SplineCallback splineQuery;
    int cnt;
    float dist;
    box.MinPoint = *pos;
    box.MaxPoint = *pos;
    ext.x = testRadius;
    ext.y = testRadius;
    ext.z = testRadius;
    ext.w = 0.0f;
    Vec4SubInPlace(box.MinPoint, ext);
    Vec4AddInPlace(box.MaxPoint, ext);
    tBoundBox* pbox = &box;
    splineQuery.intersectpos = pos;
    splineQuery.intersectinfo = intInfo;
    splineQuery.splinefiltermask = mask;
    splineQuery.hit = &cnt;
    splineQuery.intersectdist = &dist;
    splineQuery.box = pbox;
    dist = 0.0f;
    cnt = 0;
    queryCell_337A48(this, 0, pbox, &splineQuery);
    queryCell_337A48(this, 1, pbox, &splineQuery);
    queryCell_337A48(this, 2, pbox, &splineQuery);
    queryCell_337A48(this, 3, pbox, &splineQuery);
    queryCell_337A48(this, 4, pbox, &splineQuery);
    queryCell_337A48(this, 5, pbox, &splineQuery);
    queryCell_337A48(this, 6, pbox, &splineQuery);
    queryCell_337A48(this, 7, pbox, &splineQuery);
    return cnt;
}
#endif
//100%
INCLUDE_ASM("intersect/intersect", func_003388E0);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest.
 *
 * A variadic do-nothing: it only spills the remaining argument registers (a1-a7, f12-f18) into its frame. Nothing in
 * the code calls it.
 *
 * @return @p self
 */
extern "C" void* func_003388E0(void* self, ...)
{
    return self;
}
#endif
//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX1);
#ifdef SKIP_ASM
/**
 * Walks a crossing octree cell for the overlap-list instance query: collects its instances, then visits its children.
 *
 * Runs OverlapInstancesCallback_operatorCall(@p ctx) on @p vnode and stops when the cell's level is 11. Otherwise
 * splits the cell (level, x, y, z at @p vcell; size 2^level, built from the float exponent bits) into its eight
 * children one level down, each widened by 0.2 child cell on every side. Each existing child (@p vnode +0x0..+0x1C)
 * that overlaps @p vbox on all three axes is collected whole with @p ctx2 (the callback, then nash_Cell_descend for its
 * children) when the box contains it, and recursed into otherwise. Children are visited in the key order 000, 001, 011,
 * 010, 110, 111, 101, 100 (x, y, z). Called by cOverlapList_getinstances for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param ctx  the callback for crossing cells (On Tour oncross)
 * @param ctx2  the callback for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
extern "C" void nash_privy_QueryHelper_helpX1(char* flag, OverlapInstancesCallback* ctx, OverlapInstancesCallback* ctx2, void* vbox, nash_Cell* vnode, void* vcell)
{
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    ctx->operatorCall((nash_Cell*)node);
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_330BA8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX1(flag, ctx, ctx2, box, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX2);
#ifdef SKIP_ASM
/**
 * Walks a crossing octree cell for the overlap-list typed query: collects its typed nodes, then visits its children.
 *
 * Appends every node of the cell's typed list (@p vnode nodesinside[2]) to @p ctx's list (count pointer number), with
 * no box test and no maximum check, and stops when the cell's level is 11. Otherwise splits the cell (level, x, y, z at
 * @p vcell; size 2^level) into its eight children one level down, each widened by 0.2 child cell on every side. Each
 * existing child that overlaps @p vbox on all three axes is collected whole with @p ctx2 (its typed list, then
 * nash_Cell_descend1 for its children) when the box contains it, and recursed into otherwise, in the key order 000,
 * 001, 011, 010, 110, 111, 101, 100. Called by cOverlapList_gettyped for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param ctx  the collector for crossing cells (On Tour oncross)
 * @param ctx2  the collector for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
extern "C" void nash_privy_QueryHelper_helpX2(char* flag, OverlapInstancesCallback* ctx, OverlapInstancesCallback* ctx2, void* vbox, nash_Cell* vnode, void* vcell)
{
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    nash_Node* objNode;
    for (objNode = node->nodesinside[2].head; objNode != 0; objNode = objNode->next) {
        ctx->instances[(*ctx->number)++] = (tInstanceRecord*)objNode;
    }
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_331450(subNode, ctx2);
        else nash_privy_QueryHelper_helpX2(flag, ctx, ctx2, box, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX3);
#ifdef SKIP_ASM
struct sObj_33A3D8 {
    sObj_33A3D8* next;
    char pad04[0x154];
    float bmin[3];              // 0x158
    float bmax[3];              // 0x164
};


static inline int overlapObj_33A3D8(const tBoundBox* b, const sObj_33A3D8* n)
{
    int r = 0;
    if (b->MinPoint.x <= n->bmax[0] && b->MaxPoint.x >= n->bmin[0] &&
        b->MinPoint.y <= n->bmax[1] && b->MaxPoint.y >= n->bmin[1] &&
        b->MinPoint.z <= n->bmax[2] && b->MaxPoint.z >= n->bmin[2]) {
        r = 1;
    }
    return r;
}

static inline void collectObjs_33A3D8(nash_Cell* tree, OverlapInstancesCallback* ctx)
{
    ctx->operatorCall((nash_Cell*)tree);
    OverlapInstancesCallback* q = (OverlapInstancesCallback*)((char*)ctx + 0x10);
    for (sObj_33A3D8* p = (*(sObj_33A3D8**)&tree->nodesinside[1]); p != 0; p = p->next) {
        if (overlapObj_33A3D8(((tBoundBox*)q->box), p)) {
            int* cnt = ((int*)q->number);
            int n = *cnt;
            ((tInstanceRecord**)q->instances)[n] = (tInstanceRecord*)p;
            *cnt = n + 1;
        }
    }
}

static inline void collect_33A3D8(nash_Cell* tree, OverlapInstancesCallback* ctx)
{
    collectObjs_33A3D8(tree, ctx);
    if (tree->children[0][0][0] != 0) tree->children[0][0][0]->descend2(ctx);
    if (tree->children[0][0][1] != 0) tree->children[0][0][1]->descend2(ctx);
    if (tree->children[0][1][0] != 0) tree->children[0][1][0]->descend2(ctx);
    if (tree->children[0][1][1] != 0) tree->children[0][1][1]->descend2(ctx);
    if (tree->children[1][0][0] != 0) tree->children[1][0][0]->descend2(ctx);
    if (tree->children[1][0][1] != 0) tree->children[1][0][1]->descend2(ctx);
    if (tree->children[1][1][0] != 0) tree->children[1][1][0]->descend2(ctx);
    if (tree->children[1][1][1] != 0) tree->children[1][1][1]->descend2(ctx);
}


/**
 * Walks a crossing octree cell for the overlap-list patch and instance query: collects both, then visits its children.
 *
 * Runs OverlapInstancesCallback_operatorCall(@p ctx) on @p vnode, then appends each patch of the cell's patch list
 * (+0x24) whose box (+0x158 min, +0x164 max) overlaps the patch collector's box (@p ctx +0x10) to that collector's
 * list, with no maximum check. Stops when the cell's level is 11; otherwise splits the cell (level, x, y, z at
 * @p vcell; size 2^level) into its eight children one level down, each widened by 0.2 child cell on every side. Each
 * existing child that overlaps @p vbox on all three axes is collected whole with @p ctx2 (then nash_Cell_descend2 for its
 * children) when the box contains it, and recursed into otherwise, in the key order 000, 001, 011, 010, 110, 111, 101,
 * 100. Called by cOverlapList_getpatchesandinstances for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param ctx  the instance and patch collectors for crossing cells (On Tour oncross)
 * @param ctx2  the collectors for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
extern "C" void nash_privy_QueryHelper_helpX3(char* flag, OverlapInstancesCallback* ctx, OverlapInstancesCallback* ctx2, tBoundBox* vbox, void* vnode, void* vcell)
{
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    collectObjs_33A3D8(node, ctx);
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_33A3D8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX3(flag, ctx, ctx2, box, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX4);
#ifdef SKIP_ASM
struct sBox_33B748 {
    float min[4];
    float max[4];
};

struct sSub_33B748 {
    void** list;
    int* count;
    int pad08;
    sBox_33B748* box;
};


struct sObjNode_33B748 {
    sObjNode_33B748* next;
    int pad04[85];
    float bmin[3];
    float bmax[3];
};




static inline void add_33B748(sSub_33B748* s, void* p)
{
    int* cnt = s->count;
    int n = *cnt;
    s->list[n] = p;
    *cnt = n + 1;
}

static inline int overlap_33B748(const sBox_33B748* b, const sObjNode_33B748* n)
{
    int r = 0;
    if (b->min[0] <= n->bmax[0] && b->max[0] >= n->bmin[0] &&
        b->min[1] <= n->bmax[1] && b->max[1] >= n->bmin[1] &&
        b->min[2] <= n->bmax[2] && b->max[2] >= n->bmin[2]) {
        r = 1;
    }
    return r;
}

static inline void visit_33B748(nash_Cell* self, OverlapEverythingCallback* ctx)
{
    ((OverlapInstancesCallback*)ctx)->operatorCall((nash_Cell*)self);
    sSub_33B748* s = &(*(sSub_33B748*)&ctx->patchescallback);
    for (sObjNode_33B748* p = (*(sObjNode_33B748**)&self->nodesinside[1]); p != 0; p = p->next) {
        if (overlap_33B748(s->box, p)) {
            add_33B748(s, p);
        }
    }
    s = &(*(sSub_33B748*)&ctx->typedcallback);
    for (void** q = (*(void***)&self->nodesinside[2]); q != 0; q = (void**)*q) {
        add_33B748(s, q);
    }
}

static inline void collect_33B748(nash_Cell* self, OverlapEverythingCallback* ctx)
{
    visit_33B748(self, ctx);
    if (self->children[0][0][0]) self->children[0][0][0]->descend3(ctx);
    if (self->children[0][0][1]) self->children[0][0][1]->descend3(ctx);
    if (self->children[0][1][0]) self->children[0][1][0]->descend3(ctx);
    if (self->children[0][1][1]) self->children[0][1][1]->descend3(ctx);
    if (self->children[1][0][0]) self->children[1][0][0]->descend3(ctx);
    if (self->children[1][0][1]) self->children[1][0][1]->descend3(ctx);
    if (self->children[1][1][0]) self->children[1][1][0]->descend3(ctx);
    if (self->children[1][1][1]) self->children[1][1][1]->descend3(ctx);
}

/**
 * Walks a crossing octree cell for the overlap-list everything query: collects all three lists, then its children.
 *
 * Runs OverlapInstancesCallback_operatorCall on @p vnode, appends each patch of the cell's patch list (+0x24) whose box
 * (+0x158 min, +0x164 max) overlaps the query box to the patch collector, and appends every typed node of the cell
 * (+0x28) to the typed collector with no box test; no list's maximum is checked. Stops when the cell's level is 11;
 * otherwise splits the cell (level, x, y, z at @p vcell; size 2^level) into its eight children one level down, each
 * widened by 0.2 child cell on every side. Each existing child that overlaps @p vbox on all three axes is collected
 * whole with @p vctx2 (then nash_Cell_descend3 for its children) when the box contains it, and recursed into otherwise, in
 * the key order 000, 001, 011, 010, 110, 111, 101, 100. Called by cOverlapList_geteverything for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param vctx  the instance, patch and typed collectors for crossing cells (On Tour oncross)
 * @param vctx2  the collectors for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
// Declared as cOverlapList_geteverything (its caller) declares it; sCtx_340DC0 has sCtx_33B748's layout.
extern "C" void nash_privy_QueryHelper_helpX4(char* flag, OverlapEverythingCallback* vctx,
                                              OverlapEverythingCallback* vctx2, const void* vbox, void* vnode,
                                              void* vcell)
{
    OverlapEverythingCallback* ctx = vctx;
    OverlapEverythingCallback* ctx2 = vctx2;
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    visit_33B748(node, ctx);
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_33B748(subNode, ctx2);
        else nash_privy_QueryHelper_helpX4(flag, vctx, vctx2, vbox, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX5);
#ifdef SKIP_ASM
/**
 * Walks a crossing octree cell for the Nash terrain query: intersects its patches and instances, then its children.
 *
 * Feeds the cell's patch list (@p vnode +0x24) to TerrainCallback_intersectpatch and its instance list (+0x20) to TerrainCallback_intersectinstance with
 * @p ctx, and stops when the cell's level is 11. Otherwise splits the cell (level, x, y, z at @p vcell; size 2^level)
 * into its eight children one level down, each widened by 0.2 child cell on every side. Each existing child that
 * overlaps @p vbox on all three axes is walked whole with @p ctx2 (its lists, then nash_Cell_descend4 for its children) when
 * the box contains it, and recursed into otherwise, in the key order 000, 001, 011, 010, 110, 111, 101, 100. Called by
 * cBXNash_terrainIntersect for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param ctx  the terrain query for crossing cells (On Tour oncross)
 * @param ctx2  the terrain query for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
extern "C" void nash_privy_QueryHelper_helpX5(char* flag, TerrainCallback* ctx, TerrainCallback* ctx2, tBoundBox* vbox, nash_Cell* vnode, void* vcell)
{
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    nash_Node* objNode;
    for (objNode = node->nodesinside[1].head; objNode != 0; objNode = objNode->next) {
        TerrainCallback_intersectpatch(ctx, objNode);
    }
    for (objNode = node->nodesinside[0].head; objNode != 0; objNode = objNode->next) {
        TerrainCallback_intersectinstance(ctx, objNode);
    }
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_335D78(subNode, ctx2);
        else nash_privy_QueryHelper_helpX5(flag, ctx, ctx2, box, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_help);
#ifdef SKIP_ASM
static inline int Classify_DBE8(VerticalLineProximityTest* test, nash_CellKey* c)
{
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (c->level + 0x7F) << 23;
    float s = bits.f;
    const t4Vector* p = test->position;
    if (p->x < ((float)c->x - 0.2f) * s) {
        return 1;
    }
    if (((float)(c->x + 1) + 0.2f) * s < p->x) {
        return 1;
    }
    if (p->y < ((float)c->y - 0.2f) * s) {
        return 1;
    }
    if (((float)(c->y + 1) + 0.2f) * s < p->y) {
        return 1;
    }
    return 2;
}

/**
 * Walks an octree cell for the vertical-line terrain query: tests the cell against the line, then its children.
 *
 * Classifies the cell (level, x, y, z at @p cell; size 2^level, widened by 0.2 cell) against the vertical line through
 * the point @p test holds (position): outside when the point's x or y lies outside the cell's span, crossing otherwise.
 * The test never answers inside (0), so the branch that walks the cell whole with @p insideQuery
 * (TerrainCallback_intersectpatch, TerrainCallback_intersectinstance, nash_Cell_descend4) is dead. A crossing cell
 * feeds its patch list (nodesinside[1]) to TerrainCallback_intersectpatch and its instance list (nodesinside[0]) to
 * TerrainCallback_intersectinstance with @p query, stops when the level is 11, and otherwise recurses into each
 * existing child with its key, in the order 000, 100, 110, 010, 011, 111, 101, 001 (x, y, z). Called by
 * cBXNash_getGroundHeight for each root cell.
 *
 * @param query  the terrain query for crossing cells (On Tour oncross)
 * @param insideQuery  the terrain query for contained cells (On Tour oninside)
 * @param test  the line test: a pointer to the point (On Tour VerticalLineProximityTest)
 * @param node  the cell (On Tour const Cell *)
 * @param cell  the cell's key: level, x, y, z (On Tour CellKey)
 */
void nash_privy_QueryHelper::help(TerrainCallback* query, TerrainCallback* insideQuery,
                                  VerticalLineProximityTest* test, nash_Cell* node, nash_CellKey* cell)
{
    int overlap = Classify_DBE8(test, cell);
    if (overlap == 0) {
        nash_Node* objNode;
        for (objNode = node->nodesinside[1].head; objNode != 0; objNode = objNode->next) {
            TerrainCallback_intersectpatch(insideQuery, objNode);
        }
        for (objNode = node->nodesinside[0].head; objNode != 0; objNode = objNode->next) {
            TerrainCallback_intersectinstance(insideQuery, objNode);
        }
        if (node->children[0][0][0]) {
            node->children[0][0][0]->descend4(insideQuery);
        }
        if (node->children[0][0][1]) {
            node->children[0][0][1]->descend4(insideQuery);
        }
        if (node->children[0][1][0]) {
            node->children[0][1][0]->descend4(insideQuery);
        }
        if (node->children[0][1][1]) {
            node->children[0][1][1]->descend4(insideQuery);
        }
        if (node->children[1][0][0]) {
            node->children[1][0][0]->descend4(insideQuery);
        }
        if (node->children[1][0][1]) {
            node->children[1][0][1]->descend4(insideQuery);
        }
        if (node->children[1][1][0]) {
            node->children[1][1][0]->descend4(insideQuery);
        }
        if (node->children[1][1][1]) {
            node->children[1][1][1]->descend4(insideQuery);
        }
    } else if (overlap == kNash_Crossing) {
        nash_Node* objNode;
        for (objNode = node->nodesinside[1].head; objNode != 0; objNode = objNode->next) {
            TerrainCallback_intersectpatch(query, objNode);
        }
        for (objNode = node->nodesinside[0].head; objNode != 0; objNode = objNode->next) {
            TerrainCallback_intersectinstance(query, objNode);
        }
        if (cell->level == nash_CellKey::kLeafLevel) {
            return;
        }
        nash_CellKey sub;
        sub.level = cell->level - 1;
        sub.x = cell->x * 2;
        sub.y = cell->y * 2;
        sub.z = cell->z * 2;
        if (node->children[0][0][0]) {
            help(query, insideQuery, test, node->children[0][0][0], &sub);
        }
        sub.x++;
        if (node->children[1][0][0]) {
            help(query, insideQuery, test, node->children[1][0][0], &sub);
        }
        sub.y++;
        if (node->children[1][1][0]) {
            help(query, insideQuery, test, node->children[1][1][0], &sub);
        }
        sub.x--;
        if (node->children[0][1][0]) {
            help(query, insideQuery, test, node->children[0][1][0], &sub);
        }
        sub.z++;
        if (node->children[0][1][1]) {
            help(query, insideQuery, test, node->children[0][1][1], &sub);
        }
        sub.x++;
        if (node->children[1][1][1]) {
            help(query, insideQuery, test, node->children[1][1][1], &sub);
        }
        sub.y--;
        if (node->children[1][0][1]) {
            help(query, insideQuery, test, node->children[1][0][1], &sub);
        }
        sub.x--;
        if (node->children[0][0][1]) {
            help(query, insideQuery, test, node->children[0][0][1], &sub);
        }
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX6);
#ifdef SKIP_ASM
static inline void collect_33DFD8(nash_Cell* node, StaticObjectCallback* ctx)
{
    nash_Node* p;
    for (p = node->nodesinside[0].head; p != 0; p = p->next) {
        StaticObjectCallback_intersectinstance(ctx, p);
    }
    if (node->children[0][0][0] != 0) node->children[0][0][0]->descend5(ctx);
    if (node->children[0][0][1] != 0) node->children[0][0][1]->descend5(ctx);
    if (node->children[0][1][0] != 0) node->children[0][1][0]->descend5(ctx);
    if (node->children[0][1][1] != 0) node->children[0][1][1]->descend5(ctx);
    if (node->children[1][0][0] != 0) node->children[1][0][0]->descend5(ctx);
    if (node->children[1][0][1] != 0) node->children[1][0][1]->descend5(ctx);
    if (node->children[1][1][0] != 0) node->children[1][1][0]->descend5(ctx);
    if (node->children[1][1][1] != 0) node->children[1][1][1]->descend5(ctx);
}

/**
 * Walks a crossing octree cell for the Nash static-object query: intersects its instances, then visits its children.
 *
 * Feeds the cell's instance list (@p vnode +0x20) to StaticObjectCallback_intersectinstance with @p ctx and stops when the cell's level is 11.
 * Otherwise splits the cell (level, x, y, z at @p vcell; size 2^level) into its eight children one level down, each
 * widened by 0.2 child cell on every side. Each existing child that overlaps @p vbox on all three axes is walked whole
 * with @p ctx2 (its instances, then nash_Cell_descend5 for its children) when the box contains it, and recursed into
 * otherwise, in the key order 000, 001, 011, 010, 110, 111, 101, 100. Called by cBXNash_staticObjectIntersect for crossing root cells.
 *
 * @param flag  the empty helper object, only passed on to the recursion (On Tour In *this)
 * @param ctx  the static-object query for crossing cells (On Tour oncross)
 * @param ctx2  the static-object query for contained cells (On Tour oninside)
 * @param vbox  the query box: min at +0x0, max at +0x10
 * @param vnode  the cell (On Tour const Cell *)
 * @param vcell  the cell's key: level, x, y, z (On Tour CellKey)
 */
extern "C" void nash_privy_QueryHelper_helpX6(char* flag, StaticObjectCallback* ctx, StaticObjectCallback* ctx2, tBoundBox* vbox, void* vnode, void* vcell)
{
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    nash_Node* objNode;
    for (objNode = node->nodesinside[0].head; objNode != 0; objNode = objNode->next) {
        StaticObjectCallback_intersectinstance(ctx, objNode);
    }
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_33DFD8(subNode, ctx2);
        else nash_privy_QueryHelper_helpX6(flag, ctx, ctx2, box, subNode, &sub);
    }
}
#endif

//100%
INCLUDE_ASM("intersect/intersect", nash_privy_QueryHelper_helpX7);
#ifdef SKIP_ASM
static inline void objs_33ED60(cTypedSpaceNode* o, SplineCallback* q)
{
    for (; o != 0; o = (cTypedSpaceNode*)o->next) {
        int type = o->type;
        if (type == kSNT_Rail) {
            ((cRailSpaceNode*)o)->Rail->splineIntersect((t4Vector*)q->box, (t4Vector*)q->box, q->intersectpos,
                                                        ((int)q->splinefiltermask), q->hit, q->intersectdist,
                                                        q->intersectinfo);
        } else if (type == kSNT_FlexRail) {
            ((cFlexRailSpaceNode*)o)->FlexNode->splineIntersect((const t4Vector*)q->box, (const t4Vector*)q->box,
                                                                q->intersectpos, ((int)q->splinefiltermask), q->hit,
                                                                q->intersectdist, q->intersectinfo);
        } else if (type == kSNT_SplineSegment) {
            if (((tSplineSegmentRecord*)o)->m_Parent->m_iFlags & ((int)q->splinefiltermask)) {
                intersect_staticSplineSegmentIntersect(o, ((tBoundBox*)q->box), ((t4Vector*)q->intersectpos), q->hit,
                                                       q->intersectdist, q->intersectinfo);
            }
        }
    }
}

static inline void collect_33ED60(nash_Cell* node, SplineCallback* q)
{
    objs_33ED60((cTypedSpaceNode*)node->nodesinside[2].head, q);
    if (node->children[0][0][0] != 0) node->children[0][0][0]->descend6(q);
    if (node->children[0][0][1] != 0) node->children[0][0][1]->descend6(q);
    if (node->children[0][1][0] != 0) node->children[0][1][0]->descend6(q);
    if (node->children[0][1][1] != 0) node->children[0][1][1]->descend6(q);
    if (node->children[1][0][0] != 0) node->children[1][0][0]->descend6(q);
    if (node->children[1][0][1] != 0) node->children[1][0][1]->descend6(q);
    if (node->children[1][1][0] != 0) node->children[1][1][0]->descend6(q);
    if (node->children[1][1][1] != 0) node->children[1][1][1]->descend6(q);
}

/**
 * Runs the spline query on an octree cell that crosses the query box, recursing into its children.
 *
 * First applies the crossing callback (@p vctx) to the cell's typed-node list (+0x28): rails (type 2) go to
 * cRailModifier_splineIntersect, flex rails (type 3) to cFlexRailNode_splineIntersect, and instances (type 1) whose filter word (node
 * +0x68, then +0x1C) shares a bit with the query mask to intersect_staticSplineSegmentIntersect; hits go to the query's count and distance.
 * Cells at level 11 stop there.
 *
 * Otherwise the children are 2^(level - 1) units wide; for each axis it checks which of the two child spans, widened by
 * 0.2 cell on both sides, overlap @p vbox (returning when neither does) and which lie wholly inside it. It then visits
 * the eight children in the order 0, 1, 3, 2, 6, 7, 5, 4, keeping the child key up to date: an overlapping child wholly
 * inside the box gets the inside callback (@p vctx2) on its own list and nash_Cell_descend6 on each of its children; any
 * other overlapping child is handled by a recursive call. The same walk as nash_privy_QueryHelper_helpX with the spline
 * callback inlined.
 *
 * Called by cBXNash_splineIntersect for the root cells that cross the box.
 *
 * @param flag  the query helper object (this); unused, the caller passes the address of an empty local
 * @param vctx  the crossing callback (On Tour SplineCallback): position, intInfo, mask, hit-count and distance
 *   pointers, box
 * @param vctx2  the callback for children wholly inside the box (the caller passes the same object)
 * @param vbox  the query box (min, max)
 * @param vnode  the octree cell (On Tour nash::Cell: children at +0x0, node lists from +0x20)
 * @param vcell  the cell's key: level and x, y, z cell coordinates (On Tour CellKey)
 */
// Declared as cBXNash_splineIntersect (its caller) declares it; sQry_337A48 has sQuery_33ED60's layout.
extern "C" void nash_privy_QueryHelper_helpX7(char* flag, SplineCallback* vctx, SplineCallback* vctx2, tBoundBox* vbox, void* vnode, void* vcell)
{
    SplineCallback* ctx = (SplineCallback*)vctx;
    SplineCallback* ctx2 = (SplineCallback*)vctx2;
    tBoundBox* box = (tBoundBox*)vbox;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cell = (nash_CellKey*)vcell;
    objs_33ED60((cTypedSpaceNode*)node->nodesinside[2].head, ctx);
    if (cell->level == nash_CellKey::kLeafLevel) {
        return;
    }
    nash_CellKey sub;
    sub.level = cell->level - 1;
    sub.x = cell->x * 2;
    sub.y = cell->y * 2;
    sub.z = cell->z * 2;
    union { int i; float f; } bits;  // 2^level built from the float exponent field
    bits.i = (sub.level + 0x7F) << 23;
    float cellSize = bits.f;

    float x0lo = ((float)sub.x - 0.2f) * cellSize;
    float x0hi = ((float)(sub.x + 1) + 0.2f) * cellSize;
    int ox0 = 0;
    if (box->MinPoint.x < x0hi && x0lo < box->MaxPoint.x) ox0 = 1;
    float x1lo = ((float)(sub.x + 1) - 0.2f) * cellSize;
    float x1hi = ((float)(sub.x + 2) + 0.2f) * cellSize;
    int ox1 = 0;
    if (box->MinPoint.x < x1hi && x1lo < box->MaxPoint.x) ox1 = 1;
    if (!ox0 && !ox1) {
        return;
    }
    float y0lo = ((float)sub.y - 0.2f) * cellSize;
    float y0hi = ((float)(sub.y + 1) + 0.2f) * cellSize;
    int oy0 = 0;
    if (box->MinPoint.y < y0hi && y0lo < box->MaxPoint.y) oy0 = 1;
    float y1lo = ((float)(sub.y + 1) - 0.2f) * cellSize;
    float y1hi = ((float)(sub.y + 2) + 0.2f) * cellSize;
    int oy1 = 0;
    if (box->MinPoint.y < y1hi && y1lo < box->MaxPoint.y) oy1 = 1;
    if (!oy0 && !oy1) {
        return;
    }
    float z0lo = ((float)sub.z - 0.2f) * cellSize;
    float z0hi = ((float)(sub.z + 1) + 0.2f) * cellSize;
    int oz0 = 0;
    if (box->MinPoint.z < z0hi && z0lo < box->MaxPoint.z) oz0 = 1;
    float z1lo = ((float)(sub.z + 1) - 0.2f) * cellSize;
    float z1hi = ((float)(sub.z + 2) + 0.2f) * cellSize;
    int oz1 = 0;
    if (box->MinPoint.z < z1hi && z1lo < box->MaxPoint.z) oz1 = 1;
    if (!oz0 && !oz1) {
        return;
    }
    int cx0 = 0;
    if (box->MinPoint.x < x0lo && x0hi < box->MaxPoint.x) cx0 = 1;
    int cx1 = 0;
    if (box->MinPoint.x < x1lo && x1hi < box->MaxPoint.x) cx1 = 1;
    int cy0 = 0;
    if (box->MinPoint.y < y0lo && y0hi < box->MaxPoint.y) cy0 = 1;
    int cy1 = 0;
    if (box->MinPoint.y < y1lo && y1hi < box->MaxPoint.y) cy1 = 1;
    int cz0 = 0;
    if (box->MinPoint.z < z0lo && z0hi < box->MaxPoint.z) cz0 = 1;
    int cz1 = 0;
    if (box->MinPoint.z < z1lo && z1hi < box->MaxPoint.z) cz1 = 1;

    nash_Cell* subNode;
    subNode = node->children[0][0][0];
    if (subNode && ox0 && oy0 && oz0) {
        if (cx0 && cy0 && cz0) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[0][0][1];
    if (subNode && ox0 && oy0 && oz1) {
        if (cx0 && cy0 && cz1) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.y++;
    subNode = node->children[0][1][1];
    if (subNode && ox0 && oy1 && oz1) {
        if (cx0 && cy1 && cz1) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[0][1][0];
    if (subNode && ox0 && oy1 && oz0) {
        if (cx0 && cy1 && cz0) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.x++;
    subNode = node->children[1][1][0];
    if (subNode && ox1 && oy1 && oz0) {
        if (cx1 && cy1 && cz0) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z++;
    subNode = node->children[1][1][1];
    if (subNode && ox1 && oy1 && oz1) {
        if (cx1 && cy1 && cz1) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.y--;
    subNode = node->children[1][0][1];
    if (subNode && ox1 && oy0 && oz1) {
        if (cx1 && cy0 && cz1) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
    sub.z--;
    subNode = node->children[1][0][0];
    if (subNode && ox1 && oy0 && oz0) {
        if (cx1 && cy0 && cz0) collect_33ED60(subNode, ctx2);
        else nash_privy_QueryHelper_helpX7(flag, vctx, vctx2, vbox, subNode, &sub);
    }
}
#endif
