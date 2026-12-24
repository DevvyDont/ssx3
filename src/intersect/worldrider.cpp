#include "common.h"
#include "vu0.h"
#include "vtable.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "intersect/riderspheretree.h"
#include "intersect/worldinttypes.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

// tSphereList with On Tour's (implicit) default constructor, which ours lacks: [O] On Tour's tSphereList lists one (its
// t4Vector has an empty constructor); [R] the constructors keep the dead array-constructor loop over sphList (li 0x13,
// li -1), which only a non-POD element type produces. Not in the header: cWorldRider embeds a cRiderSphereTree and
// calls its constructor by hand, which an implicit member constructor would duplicate.
struct tSphereListInit : tSphereList {
    tSphereListInit() {}
};

cRiderSphereTree* cRiderSphereTree_cRiderSphereTree(cRiderSphereTree* self);
extern "C" void cRiderSphereTree__cRiderSphereTree(cRiderSphereTree* self, int flags);
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", cWorldRider_cWorldRider);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
static inline t4Vector vecAdd_2F650(t4Vector* a, t4Vector* b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(*a), "m"(*b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a->x + b->x;
    r.y = a->y + b->y;
    r.z = a->z + b->z;
    r.w = a->w + b->w;
    return r;
#endif /* EE_INLINE_ASM */
}



/**
 * Wraps a rider's collision spheres as a world intersection object.
 *
 * Constructs the embedded sphere tree (cRiderSphereTree's constructor, called by hand: the fork declares none on the
 * class), makes @p ast both the current and the original tree, starts at Low precision for a low-detail query (else
 * Med) and caches the masked bounding box (cRiderSphereTree_GetMaskBoundBox) and its centre.
 *
 * @param ast    the rider's sphere tree
 * @param isLow  true for a low-detail query (GetIdealParam then returns -1)
 */
cWorldRider::cWorldRider(cRiderSphereTree* ast, bool isLow)
{
    useRejectNormal = 0;
    isTransformed = 0;
    cRiderSphereTree_cRiderSphereTree(&localTree);
    origSt = ast;
    st = ast;
    mPrecision = isLow ? kIntPrecision_Low : kIntPrecision_Med;
    ast->GetMaskBoundBox(boxMin, boxMax);
    boxCenter = Vec4ScaleNoReorder(vecAdd_2F650(&boxMin, &boxMax), 0.5f);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", _$_11cWorldRider);
#ifdef SKIP_ASM
/**
 * Destroys a rider collision primitive: destroys its sphere-tree copy (cRiderSphereTree's destructor with g++'s
 * member flag 2, called by hand: the fork declares none on the class).
 */
cWorldRider::~cWorldRider()
{
    cRiderSphereTree__cRiderSphereTree(&localTree, 2);
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cWorldRider__cWorldRider(cWorldRider* self, int flags) __asm__("_$_11cWorldRider");
extern "C" void cWorldRider__cWorldRider(cWorldRider* self, int flags)
{
    self->cWorldRider::~cWorldRider();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("intersect/worldrider", cWorldRider_IsInBoxTransformed);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float subs).
static inline t4Vector sphereVecSub(t4Vector* a, t4Vector* b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(*a), "m"(*b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a->x - b->x;
    r.y = a->y - b->y;
    r.z = a->z - b->z;
    r.w = a->w - b->w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
static inline t4Vector sphereVecAddR(t4Vector* a, t4Vector* b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r)
        : "m"(*a), "m"(*b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a->x + b->x;
    r.y = a->y + b->y;
    r.z = a->z + b->z;
    r.w = a->w + b->w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Tells whether the rider's current sphere tree's root sphere overlaps an axis-aligned box.
 *
 * Uses the root sphere's centre +/- its radius as the sphere's bounding box.
 *
 * @param mn  the box's minimum corner (On Tour bMin)
 * @param mx  the box's maximum corner (On Tour bMax)
 * @return true when the boxes overlap
 */
bool cWorldRider::IsInBoxTransformed(const t3Vector& mn, const t3Vector& mx) const
{
    t4Vector rv;
    bool inside = false;
    float rad = st->boundRad;
    rv.x = rad;
    rv.y = rad;
    rv.z = rad;
    rv.w = 0;
    t4Vector lo = sphereVecSub(&st->boundCen, &rv);
    t4Vector hi = sphereVecAddR(&st->boundCen, &rv);
    if (mx.x >= lo.x && mn.x <= hi.x && mx.y >= lo.y && mn.y <= hi.y &&
        lo.z <= mx.z && mn.z <= hi.z) {
        inside = true;
    }
    return inside;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", cWorldRider_Transform);
#ifdef SKIP_ASM
/**
 * Transforms the rider's sphere tree into a model's space using its own copy.
 *
 * Copies the current tree (+0x60) into the embedded copy at +0x70 (cRiderSphereTree_operatorE, On Tour
 * cRiderSphereTree::operator=), makes the copy current, applies @p mat and @p scale (cRiderSphereTree_ApplyTransform)
 * and sets the transformed flag (+0x4).
 *
 * @param mat  the transform (On Tour const t4Matrix& mat)
 * @param scale  the uniform scale
 */
void cWorldRider::Transform(const t4Matrix& mat, float scale)
{
    cRiderSphereTree* node = &localTree;
    node->operatorE(st);
    st = node;
    node->ApplyTransform(mat, scale);
    isTransformed = 1;
}
#endif

//100%
INCLUDE_ASM("intersect/worldrider", cWorldRider_UnTransform__FPv);
#ifdef SKIP_ASM
/**
 * Undoes Transform: makes the original tree (origSt) current again and clears the transformed flag.
 */
void cWorldRider::UnTransform()
{
    isTransformed = 0;
    st = origSt;
}
#endif

//100%
INCLUDE_ASM("intersect/worldrider", cWorldRider_GetIdealParam);
#ifdef SKIP_ASM
/**
 * Returns the diameter of the rider's collision sphere tree, or -1 when the object is inactive.
 *
 * The diameter is twice the radius of the current tree's root sphere; a low-detail query (Low precision) has none.
 *
 * @return 2 * the root sphere's radius, or -1.0 at Low precision
 */
float cWorldRider::GetIdealParam() const
{
    if (mPrecision == kIntPrecision_Low) {
        return -1.0f;
    }
    cRiderSphereTree* sphere = st;
    return sphere->boundRad * 2.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", cWorldRider_IsTriInt);
#ifdef SKIP_ASM
extern "C" bool cRiderSphereTree_IsTriCollision(cRiderSphereTree* tree, const t4Vector* p1, const t4Vector* p2,
                                                const t4Vector* p3, const t4Vector* uNorm, t4Vector* overlap,
                                                t4Vector* loc);

/**
 * Collides the rider's sphere tree with a triangle and returns the push-out direction and depth.
 *
 * Calls cRiderSphereTree_IsTriCollision (On Tour cRiderSphereTree::IsTriCollision) on the current tree; on a hit the penetration
 * vector is split into its length and unit direction.
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner (On Tour b)
 * @param vertC  the third corner (On Tour c)
 * @param n  the triangle's normal (On Tour n)
 * @param ipos  receives the collision point (On Tour ipos)
 * @param outDir  receives the unit push-out direction (On Tour inorm)
 * @param outLen  receives the penetration depth (On Tour param)
 * @return nonzero on a collision, otherwise 0
 */
bool cWorldRider::IsTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC, const t4Vector& n,
                           t4Vector& ipos, t4Vector& outDir, float& outLen) const
{
    t4Vector overlap;
    bool result = cRiderSphereTree_IsTriCollision(st, &vertA, &vertB, &vertC, &n, &overlap, &ipos);
    if (result) {
        float len = Vec4LengthGpr(overlap);
        outLen = len;
        outDir = Vec4DivNoReorder(overlap, len);
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", cWorldRider_Is2SidedTriInt);
#ifdef SKIP_ASM
extern "C" bool cRiderSphereTree_Is2SidedTriCollision(cRiderSphereTree* tree, const t4Vector* p1, const t4Vector* p2,
                                                      const t4Vector* p3, const t4Vector* normal, t4Vector* overlap,
                                                      t4Vector* loc);

/**
 * Collides the rider's sphere tree with a two-sided triangle and returns the push-out direction and depth.
 *
 * As cWorldRider_IsTriInt with cRiderSphereTree_Is2SidedTriCollision (On Tour cRiderSphereTree::Is2SidedTriCollision).
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner (On Tour b)
 * @param vertC  the third corner (On Tour c)
 * @param n  the triangle's normal (On Tour n)
 * @param ipos  receives the collision point (On Tour ipos)
 * @param outDir  receives the unit push-out direction (On Tour inorm)
 * @param outLen  receives the penetration depth (On Tour param)
 * @return nonzero on a collision, otherwise 0
 */
bool cWorldRider::Is2SidedTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC,
                                 const t4Vector& n, t4Vector& ipos, t4Vector& outDir, float& outLen) const
{
    t4Vector overlap;
    bool result = cRiderSphereTree_Is2SidedTriCollision(st, &vertA, &vertB, &vertC, &n, &overlap, &ipos);
    if (result) {
        float len = Vec4LengthGpr(overlap);
        outLen = len;
        outDir = Vec4DivNoReorder(overlap, len);
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("intersect/worldrider", cWorldRider_IsSphTreeInt);
#ifdef SKIP_ASM
extern "C" bool bxSphereTree_IsRiderTreeCollision(bxSphereTree* self, cRiderSphereTree* tree, t4Vector* dir,
                                                  tIntersectInfo* hit);

/**
 * Collides another sphere tree with the rider's current tree and normalises the hit's push-out vector.
 *
 * On a hit (bxSphereTree_IsRiderTreeCollision) the hit's direction is divided by its length, which goes to the hit's length field.
 *
 * @param tree  the other sphere tree (On Tour bxSphereTree* tree)
 * @param hit  receives the intersection (On Tour tIntersectInfo* ti)
 * @return 1 on a hit, otherwise 0
 */
int cWorldRider::IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* hit, int) const
{
    if (bxSphereTree_IsRiderTreeCollision(tree, st, &(hit->Inorm), hit) != 0) {
        float len = Vec4Length((hit->Inorm));
        hit->Iparam = len;
        Vec4DivInPlace((hit->Inorm), len);
        return 1;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldrider", cWorldRider_IsBoxInt);
#ifdef SKIP_ASM
/**
 * Collides the rider's current sphere tree with an axis-aligned box and normalises the hit's push-out vector.
 *
 * @param bMin  the box's minimum corner (On Tour bMin)
 * @param bMax  the box's maximum corner (On Tour bMax)
 * @param hit  receives the intersection (On Tour tIntersectInfo* ti); direction normalised, length stored
 * @return 1 on a hit (cRiderSphereTree_IsBoxCollision), otherwise 0
 */
int cWorldRider::IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* hit, int) const
{
    if (st->IsBoxCollision(bMin, bMax, &(hit->Inorm), hit) != 0) {
        float len = Vec4Length((hit->Inorm));
        hit->Iparam = len;
        Vec4DivInPlace((hit->Inorm), len);
        return 1;
    }
    return 0;
}
#endif
