#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "intersect/spheretree.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
#include "intersect/riderspheretree_shared.h"
#endif

#ifdef SKIP_ASM
extern "C" bool gIsBoxSphereInt(const void* a, const void* b, const void* center, void* box, void* boxMin,
                                void* boxMax, float radius);
extern "C" bool gIsPointInsideTri_tol(t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d,
        float tol) __asm__("gIsPointInsideTri");
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_cWorldSphere);
#ifdef SKIP_ASM
/**
 * Constructs a world sphere query.
 *
 * Clears the flag words (isTransformed, useRejectNormal), sets the precision to low when @p flag is set, else medium,
 * stores the centre (cen, origCen) and radius (rad, origRad), and builds the bounding box (centre +/- radius, w = 1)
 * with the centre as its centre. Called by tAvalancheNode_calculate.
 *
 * @param sphereCenter  the centre (On Tour acen)
 * @param flag  nonzero for low precision (On Tour isLow)
 * @param sphereRadius  the radius (On Tour arad)
 */
cWorldSphere::cWorldSphere(const t4Vector& sphereCenter, int flag, float sphereRadius)
{
    t4Vector boxCorner;
    useRejectNormal = 0;
    isTransformed = 0;
    if (flag != 0) {
        mPrecision = kIntPrecision_Low;
    } else {
        mPrecision = kIntPrecision_Med;
    }
    origCen = sphereCenter;
    cen = origCen;
    rad = sphereRadius;
    origRad = sphereRadius;
    boxCorner.x = sphereCenter.x + sphereRadius;
    boxCorner.y = sphereCenter.y + sphereRadius;
    boxCorner.z = sphereCenter.z + sphereRadius;
    boxCorner.w = 1.0f;
    boxMax = boxCorner;
    boxCorner.x = sphereCenter.x - sphereRadius;
    boxCorner.y = sphereCenter.y - sphereRadius;
    boxCorner.z = sphereCenter.z - sphereRadius;
    boxMin = boxCorner;
    boxCenter = sphereCenter;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_IsInBoxTransformed);
#ifdef SKIP_ASM
/**
 * Tells whether the transformed sphere (centre +0x60, radius +0x70) can touch an axis-aligned box.
 *
 * @param mn  the box's minimum corner (On Tour bMin)
 * @param mx  the box's maximum corner (On Tour bMax)
 * @return false when the sphere's bounding box lies wholly beyond one face, otherwise true
 */
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float subs).
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
// sphere (pos 0x60, radius 0x70) overlaps the box [mn, mx]?
bool cWorldSphere::IsInBoxTransformed(const t3Vector& mn, const t3Vector& mx) const
{
    t4Vector rv;
    float rad = this->rad;
    rv.x = rad;
    rv.y = rad;
    rv.z = rad;
    rv.w = 0;
    t4Vector hi = sphereCapsuleAdd((t4Vector*)&cen, &rv);
    t4Vector lo = sphereCapsuleSub((t4Vector*)&cen, &rv);
    if ((mn.x > hi.x && lo.x < mn.x) || (mx.x < hi.x && mx.x < lo.x) ||
        (mn.y > hi.y && lo.y < mn.y) || (mx.y < hi.y && mx.y < lo.y) ||
        (mn.z > hi.z && lo.z < mn.z) || (mx.z < hi.z && mx.z < lo.z)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_Transform);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4x4 matrix * vector).
static inline t4Vector sphereMtxMulVec(const t4Matrix& m, t4Vector* v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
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
        ".set pop\n"
        : "=m"(r)
        : "m"(*v), "r"(&m)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m.row[0].x * v->x + m.row[1].x * v->y + m.row[2].x * v->z + m.row[3].x * v->w;
    r.y = m.row[0].y * v->x + m.row[1].y * v->y + m.row[2].y * v->z + m.row[3].y * v->w;
    r.z = m.row[0].z * v->x + m.row[1].z * v->y + m.row[2].z * v->z + m.row[3].z * v->w;
    r.w = m.row[0].w * v->x + m.row[1].w * v->y + m.row[2].w * v->z + m.row[3].w * v->w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Transforms the sphere into a model's space: centre = matrix times the base centre (+0x80), radius = scale times
 * the base radius (+0x90).
 *
 * Sets the transformed flag (+0x4).
 *
 * @param mat  the transform (On Tour const t4Matrix& mat)
 * @param scale  the uniform scale for the radius
 */
void cWorldSphere::Transform(const t4Matrix& mat, float scale)
{
    t4Vector newCenter = sphereMtxMulVec(mat, (t4Vector*)&origCen);
    isTransformed = 1;
    cen = newCenter;
    rad = scale * origRad;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_UnTransform);
#ifdef SKIP_ASM
/**
 * Undoes cWorldSphere_Transform: copies the base centre and radius back (+0x60, +0x70) and clears the transformed
 * flag.
 */
void cWorldSphere::UnTransform()
{
    cen = origCen;
    rad = origRad;
    isTransformed = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_IsSphTreeInt);
#ifdef SKIP_ASM
/**
 * Collides the sphere with a sphere tree and normalises the hit's push-out vector.
 *
 * @param tree  the sphere tree (On Tour bxSphereTree* tree)
 * @param hit  receives the intersection (On Tour tIntersectInfo* ti); direction normalised, length stored
 * @return 1 on a hit (SphereTree_IsSphereCollision with the centre and radius), otherwise 0
 */
int cWorldSphere::IsSphTreeInt(bxSphereTree* tree, tIntersectInfo* hit, int) const
{
    if (((SphereTree*)tree)->IsSphereCollision((t4Vector*)&cen, rad, (hit->Inorm),
            *(t4Vector*)hit) != 0) {
        float len = Vec4Length((hit->Inorm));
        hit->Iparam = len;
        Vec4DivInPlace((hit->Inorm), len);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_IsBoxInt);
#ifdef SKIP_ASM
/**
 * Collides the sphere with an axis-aligned box (gIsBoxSphereInt with the centre and radius).
 *
 * @param bMin  the box's minimum corner (On Tour bMin)
 * @param bMax  the box's maximum corner (On Tour bMax)
 * @param box  receives the intersection (On Tour tIntersectInfo* ti; its +0x10 and +0x40 parts are passed too)
 * @return 1 on a hit, otherwise 0
 */
int cWorldSphere::IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* box, int) const
{
    return gIsBoxSphereInt((void*)&bMin, (void*)&bMax, (char*)&cen, box, &box->Inorm, &box->Iparam,
                         rad) != 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_IsTriInt);
#ifdef SKIP_ASM
extern "C" bool cWorldSphere_isIntersectingPlane(cWorldSphere* self, t4Vector* plane, t4Vector* p, float* out);
extern "C" bool cWorldSphere_edgeSphereCollision(cWorldSphere* self, t4Vector* a, t4Vector* b, t4Vector* c);

/**
 * Collides the sphere with a one-sided triangle: the plane test, then the face or the edges.
 *
 * cWorldSphere_isIntersectingPlane (On Tour isIntersectingPlane) gives the distance t to the plane; the centre projected onto the
 * plane goes to @p outPos. A hit is reported when that point lies inside the triangle (gIsPointInsideTri, tolerance
 * 1e-4) or the sphere touches an edge (cWorldSphere_edgeSphereCollision, On Tour edgeSphereCollision).
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner
 * @param vertC  the third corner
 * @param plane  the triangle's normal (On Tour n)
 * @param outPos  receives the centre projected onto the plane (On Tour ipos)
 * @param outDir  receives the hit normal, @p plane (On Tour inorm)
 * @param outDist  receives the penetration depth, radius - t (On Tour param)
 * @return true on a hit, otherwise false
 */
// Like cWorldSphere_Is2SidedTriInt without the plane-side flip. The success tail is written out twice (jump2 merges the
// copies); the extra self reference keeps the target's register order for self and a.
bool cWorldSphere::IsTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC, const t4Vector& plane,
                            t4Vector& outPos, t4Vector& outDir, float& outDist) const
{
    float dist;
    if (isIntersectingPlane(plane, vertA, dist) == 0) {
        return false;
    }
    t4Vector hitPos = Vec4SubNoClobber(cen, Vec4ScaleNoClobber(plane, dist));
    outPos = hitPos;
    if (gIsPointInsideTri_tol((t4Vector*)&vertA, (t4Vector*)&vertB, (t4Vector*)&vertC, &outPos,
                              0.0001f) != 0) {
        outDir = plane;
        outDist = rad - dist;
        return true;
    }
    if (edgeSphereCollision(vertA, vertB, vertC) == 0)
        return false;
    outDir = plane;
    outDist = rad - dist;
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_Is2SidedTriInt);
#ifdef SKIP_ASM
/**
 * Collides the sphere with a two-sided triangle: as cWorldSphere_IsTriInt, but a centre behind the plane uses the
 * flipped normal.
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner
 * @param vertC  the third corner
 * @param plane  the triangle's normal (On Tour n)
 * @param outPos  receives the centre projected onto the plane (On Tour ipos)
 * @param outDir  receives the normal facing the centre (On Tour inorm)
 * @param outDist  receives the penetration depth, radius - |t| (On Tour param)
 * @return true on a hit, otherwise false
 */
bool cWorldSphere::Is2SidedTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC,
                                  const t4Vector& plane, t4Vector& outPos, t4Vector& outDir, float& outDist) const
{
    t4Vector newNorm = plane;
    float dist;
    if (isIntersectingPlane(plane, vertA, dist) == 0) {
        return false;
    }
    if (dist < 0.0f) {
        dist = -dist;
        Vec4ScaleInPlaceNoClobber(newNorm, -1.0f);
    }
    t4Vector hitPos = Vec4SubNoClobber(cen, Vec4ScaleNoClobber(newNorm, dist));
    outPos = hitPos;
    if (gIsPointInsideTri_tol((t4Vector*)&vertA, (t4Vector*)&vertB, (t4Vector*)&vertC, &outPos,
                              0.0001f) != 0 || edgeSphereCollision(vertA, vertB, vertC) != 0) {
        outDir = newNorm;
        outDist = rad - dist;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", planeDistance);
#ifdef SKIP_ASM
/**
 * Returns the plane constant of the plane through a point: -dot(@p lhs, @p rhs).
 *
 * A 4-component dot product on VU0. cWorldSphere_isIntersectingPlane adds it to the normal's dot with a sphere centre to get the signed
 * distance.
 *
 * @param lhs  the plane normal (On Tour norm)
 * @param rhs  a point on the plane (On Tour point)
 * @return the negated dot product
 */
// Returns -dot(*a, *b) (4-component dot product on VU0, macro mode).
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (-(ax*bx + ay*by + az*bz + aw*bw)).
extern "C" float planeDistance(t4Vector* lhs, t4Vector* rhs)
{
#if EE_INLINE_ASM
    float dot;
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, 0x0(%1)\n"
        "lqc2      $vf5, 0x0(%2)\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %0, $vf4\n"
        ".set pop\n"
        : "=r"(dot)
        : "r"(lhs), "r"(rhs));
    return -dot;
#else
    float dot;
    dot = lhs->x * rhs->x + lhs->y * rhs->y + lhs->z * rhs->z + lhs->w * rhs->w;
    return -dot;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("intersect/worldsphere", closestPointOnLine);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: callers use this as a by-value struct return (hidden out pointer in $4).

/**
 * Returns the point of a line segment closest to a test point.
 *
 * Projects @p testPoint - @p lineStart onto the unit direction of @p lineEnd - @p lineStart: at or before 0 gives @p lineStart, at or beyond the segment's
 * length gives @p lineEnd, otherwise the projected point. Returned by value; called by cWorldSphere_edgeSphereCollision.
 *
 * @param lineStart  the segment's first end (On Tour lPoint1)
 * @param lineEnd  its second end (On Tour lPoint2)
 * @param testPoint  the test point (On Tour testPoint)
 * @return the closest point
 */
t4Vector closestPointOnLine(t4Vector* lineStart, t4Vector* lineEnd, t4Vector* testPoint)
{
    t4Vector toPoint = Vec4Sub(*testPoint, *lineStart);
    t4Vector segment = Vec4Sub(*lineEnd, *lineStart);
    t4Vector n = Vec4Normalize(segment);
    float projLength = Vec4Dot(n, toPoint);
    float len = Vec4Length(segment);
    if (projLength <= 0.0f) {
        return *lineStart;
    } else if (len <= projLength) {
        return *lineEnd;
    } else {
        t4Vector projPoint = Vec4Add(*lineStart, Vec4Scale(n, projLength));
        return projPoint;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_edgeSphereCollision);
#ifdef SKIP_ASM
/**
 * Tells whether a world sphere query touches any edge of a triangle.
 *
 * For each edge, finds the point closest to the sphere's centre (+0x60) with closestPointOnLine and returns 1 when it is
 * nearer than the radius (+0x70). Called by cWorldSphere_IsTriInt and cWorldSphere_Is2SidedTriInt.
 *
 * @param vert0  first corner (On Tour a)
 * @param vert1  second corner (On Tour b)
 * @param vert2  third corner (On Tour c)
 * @return true when an edge is within the radius, else false
 */
// does the sphere at self+0x60 (radius self+0x70) touch any edge of triangle a,b,c?
bool cWorldSphere::edgeSphereCollision(const t4Vector& vert0, const t4Vector& vert1, const t4Vector& vert2) const
{
    t4Vector pt;
    t4Vector tri[3];
    tri[0] = vert0;
    tri[1] = vert1;
    tri[2] = vert2;
    for (int i = 0; i < 3; i++) {
        pt = closestPointOnLine(&tri[i], &tri[(i + 1) % 3], (t4Vector*)&cen);
        float dist = Vec4Length(Vec4SubNoClobberVolatile(cen, pt));
        if (dist < rad) {
            return true;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("intersect/worldsphere", cWorldSphere_isIntersectingPlane);
#ifdef SKIP_ASM
/**
 * Tells whether a world sphere query crosses a plane, and returns its signed distance.
 *
 * *@p out = dot(@p plane, centre +0x60) + planeDistance(@p plane, @p point), the plane constant; it returns whether
 * |distance| < radius (+0x70). Called by cWorldSphere_IsTriInt and cWorldSphere_Is2SidedTriInt.
 *
 * @param plane  the plane normal (On Tour pNorm)
 * @param point  a point on the plane (On Tour pPoint)
 * @param out  out: the centre's signed distance (On Tour dist)
 * @return true when the sphere crosses the plane, else false
 */
bool cWorldSphere::isIntersectingPlane(const t4Vector& plane, const t4Vector& point, float& out) const
{
    float planeConst = planeDistance((t4Vector*)&plane, (t4Vector*)&point);
    float signedDist = Vec4Dot(plane, cen) + planeConst;
    out = signedDist;
    return AbsF(signedDist) < rad;
}
#endif
