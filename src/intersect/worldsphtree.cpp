#include "common.h"
#include "vu0.h"
#include "object/debouncenode.h"
#include "intersect/worldinttypes.h"
#include "ai/rider.h"
#include "bx/appman.h"
#include "intersect/worldline.h"
#include "object/animteeternode.h"
#include "object/boostnode.h"
#include "object/animobject.h"
#include "intersect/worldsphtree.h"
#include "intersect/worldsphere.h"
#include "object/rollermodifier.h"
#include "object/boostmodifier.h"
#include "placementnew.h"
#include "object/animframe.h"
#include "object/flexrailnode.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("intersect/worldsphtree", __13cWorldSphTreeP12bxSphereTreeb);
#ifdef SKIP_ASM
extern "C" void* __10SphereTree(void* p);


/**
 * Constructs a world-intersection wrapper around a sphere tree, with a bounding box from its root sphere.
 *
 * Starts untransformed with no reject normal, at Low precision for a low-detail wrapper (else Med), and makes
 * @p ast both the current and the original tree. The box is the tree's centre (transCenter) +/- its root radius
 * (SphereTree::GetRadius, w = 1). Also allocates a fresh 0x140-byte "SphereTree" (SphereTree::SphereTree) as the
 * working copy that Transform fills and the destructor frees.
 *
 * @param ast    the bxSphereTree to wrap
 * @param isLow  true for a low-detail wrapper (GetIdealParam then returns -1)
 */
cWorldSphTree::cWorldSphTree(bxSphereTree* ast, bool isLow)
{
    useRejectNormal = 0;
    isTransformed = 0;
    if (isLow) {
        mPrecision = kIntPrecision_Low;
    } else {
        mPrecision = kIntPrecision_Med;
    }
    origSt = ast;
    st = ast;
    t4Vector center = ast->transCenter;
    float radius = ((SphereTree*)ast)->GetRadius();
    t4Vector corner;
    boxCenter = center;
    corner.x = center.x + radius;
    corner.y = center.y + radius;
    corner.z = center.z + radius;
    corner.w = 1.0f;
    boxMax = corner;
    corner.x = center.x - radius;
    corner.y = center.y - radius;
    corner.z = center.z - radius;
    corner.w = 1.0f;
    boxMin = corner;
    void* tree = cMemMan_alloc(320, "SphereTree", 0, 0);
    __10SphereTree(tree);
    localTree = (bxSphereTree*)tree;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", _$_13cWorldSphTree);
#ifdef SKIP_ASM
/**
 * Destroys a world sphere-tree primitive: frees its working tree copy (a plain delete, no destructor runs).
 */
cWorldSphTree::~cWorldSphTree()
{
    delete localTree;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", cWorldSphTree_IsInBoxTransformed);
#ifdef SKIP_ASM
/**
 * Tells whether the current sphere tree's root sphere (centre at tree + 0x80) can touch an axis-aligned box.
 *
 * The radius comes from SphereTree::GetRadius(tree), called once per axis.
 *
 * @param lo  the box's minimum corner (On Tour bMin)
 * @param hi  the box's maximum corner (On Tour bMax)
 * @return false when the sphere's bounding box lies wholly beyond one face, otherwise true
 */
bool cWorldSphTree::IsInBoxTransformed(const t3Vector& lo, const t3Vector& hi) const
{
    t4Vector ext;
    float rx = ((SphereTree*)st)->GetRadius();
    float ry = ((SphereTree*)st)->GetRadius();
    float rz = ((SphereTree*)st)->GetRadius();
    ext.x = rx;
    ext.y = ry;
    ext.z = rz;
    ext.w = 0.0f;
    t4Vector mx = st->transCenter + ext;
    t4Vector mn = st->transCenter - ext;
    float lx = lo.x;
    float tx = mx.x;
    if (tx < lx && mn.x < lx) return false;
    if (hi.x < tx && hi.x < mn.x) return false;
    float ly = lo.y;
    float ty = mx.y;
    if (ty < ly && mn.y < ly) return false;
    if (hi.y < ty && hi.y < mn.y) return false;
    float lz = lo.z;
    float tz = mx.z;
    if (tz < lz && mn.z < lz) return false;
    if (!(hi.z < tz) || !(hi.z < mn.z)) return true;
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", GetIdealParam__C13cWorldSphTree);
#ifdef SKIP_ASM
/**
 * Returns the wrapper's ideal query parameter: twice the wrapped sphere tree's radius, or -1.
 *
 * Uses SphereTree::GetRadius() on the current tree unless the precision is Low (the constructor's isLow was true).
 *
 * @return 2 * radius, or -1.0 for a low-detail wrapper
 */
float cWorldSphTree::GetIdealParam() const
{
    float idealParam;
    if (mPrecision != kIntPrecision_Low) {
        idealParam = ((SphereTree*)st)->GetRadius() * 2.0f;
    } else {
        idealParam = -1.0f;
    }
    return idealParam;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", Transform__13cWorldSphTreeRC8t4Matrixf);
#ifdef SKIP_ASM
extern "C" void* operatorE__12bxSphereTreeP12bxSphereTree(void* self, void* src);

/**
 * Transforms the sphere tree into a model's space using its working copy.
 *
 * Copies the current tree into the working copy localTree (bxSphereTree::operatorE, On Tour bxSphereTree::operator=),
 * makes the copy current, applies @p mat and @p scale (SphereTree_TransformRel) and sets the transformed flag.
 *
 * @param mat  the transform (On Tour const t4Matrix& mat)
 * @param scale  the uniform scale (On Tour scale)
 */
void cWorldSphTree::Transform(const t4Matrix& mat, float scale)
{
    operatorE__12bxSphereTreeP12bxSphereTree(localTree, st);
    st = localTree;
    ((SphereTree*)st)->TransformRel(mat, scale);
    isTransformed = 1;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", UnTransform__13cWorldSphTree);
#ifdef SKIP_ASM
/**
 * Undoes Transform: makes the original tree (origSt) current again and clears the transformed flag.
 */
void cWorldSphTree::UnTransform()
{
    isTransformed = 0;
    st = origSt;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", IsTriInt__C13cWorldSphTreeRC8t4VectorN31R8t4VectorT5Rf);
#ifdef SKIP_ASM
/**
 * Collides the sphere tree with a triangle and returns the push-out direction and depth.
 *
 * Calls SphereTree_IsTriCollision (On Tour SphereTree::IsTriCollision) on the current tree; on a hit the penetration vector is
 * split into its length and unit direction.
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner (On Tour b)
 * @param vertC  the third corner (On Tour c)
 * @param n  the triangle's normal (On Tour n)
 * @param ipos  receives the collision point (On Tour ipos)
 * @param outDir  receives the unit push-out direction (On Tour inorm)
 * @param outLen  receives the penetration depth (On Tour param)
 * @return true on a collision
 */
bool cWorldSphTree::IsTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC, const t4Vector& n,
                             t4Vector& ipos, t4Vector& outDir, float& outLen) const
{
    t4Vector hitDir;
    bool hit = ((SphereTree*)st)->IsTriCollision((t4Vector*)&vertA, (t4Vector*)&vertB, (t4Vector*)&vertC,
                                                 (t4Vector*)&n, hitDir, ipos);
    if (hit) {
        float len = Vec4Length(hitDir);
        outLen = len;
        outDir = hitDir / len;
    }
    return hit;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", Is2SidedTriInt__C13cWorldSphTreeRC8t4VectorN31R8t4VectorT5Rf);
#ifdef SKIP_ASM
extern "C" bool bxSphereTree_Is2SidedTriCollision(void* tree, const t4Vector* point1, const t4Vector* point2,
                                                  const t4Vector* point3, const t4Vector* dir, t4Vector* overlap,
                                                  t4Vector* loc);

/**
 * Collides the sphere tree with a two-sided triangle and returns the push-out direction and depth.
 *
 * As cWorldSphTree::IsTriInt with bxSphereTree_Is2SidedTriCollision (On Tour bxSphereTree::Is2SidedTriCollision).
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner (On Tour b)
 * @param vertC  the third corner (On Tour c)
 * @param n  the triangle's normal (On Tour n)
 * @param ipos  receives the collision point (On Tour ipos)
 * @param outDir  receives the unit push-out direction (On Tour inorm)
 * @param outLen  receives the penetration depth (On Tour param)
 * @return true on a collision
 */
bool cWorldSphTree::Is2SidedTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC,
                                   const t4Vector& n, t4Vector& ipos, t4Vector& outDir, float& outLen) const
{
    t4Vector hitDir;
    bool hit = bxSphereTree_Is2SidedTriCollision(st, &vertA, &vertB, &vertC, &n, &hitDir, &ipos);
    if (hit) {
        float len = Vec4Length(hitDir);
        outLen = len;
        outDir = hitDir / len;
    }
    return hit;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", IsSphTreeInt__C13cWorldSphTreeP12bxSphereTreeP14tIntersectInfoi);
#ifdef SKIP_ASM
/**
 * Collides another sphere tree with this one's current tree and normalises the hit's push-out vector.
 *
 * @param tree  the other sphere tree (On Tour bxSphereTree* tree)
 * @param hit  receives the intersection (On Tour tIntersectInfo* ti); direction normalised, length stored
 * @return 1 on a hit (SphereTree::IsTreeCollision), otherwise 0
 */
int cWorldSphTree::IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* hit, int) const
{
    if (((SphereTree*)st)->IsTreeCollision(*(SphereTree*)tree, hit->Inorm, *(t4Vector*)hit) != 0) {
        float len = Vec4Length(hit->Inorm);
        hit->Iparam = len;
        hit->Inorm /= len;
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphtree", IsBoxInt__C13cWorldSphTreeRC8t3VectorT1P14tIntersectInfoi);
#ifdef SKIP_ASM
/**
 * Collides the current sphere tree with an axis-aligned box and normalises the hit's push-out vector.
 *
 * @param bMin  the box's minimum corner (On Tour bMin)
 * @param bMax  the box's maximum corner (On Tour bMax)
 * @param hit  receives the intersection (On Tour tIntersectInfo* ti); direction normalised, length stored
 * @return 1 on a hit (SphereTree::IsBoxCollision), otherwise 0
 */
int cWorldSphTree::IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* hit, int) const
{
    if (((SphereTree*)st)->IsBoxCollision(bMin, bMax, hit->Inorm, *(t4Vector*)hit) != 0) {
        float len = Vec4Length(hit->Inorm);
        hit->Iparam = len;
        hit->Inorm /= len;
        return 1;
    }
    return 0;
}
#endif
