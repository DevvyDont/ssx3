#include "common.h"
#include "vu0.h"
#include "vtable.h"
#include "ai/rider.h"
#include "intersect/worldline.h"
#include "intersect/worldrider.h"
#include "intersect/worldsphere.h"
#include "ui/uithing.h"
#include "bx/math3d.h"
#include "intersect/worldinttypes.h"
#include "world/patchrecord.h"

#ifdef SKIP_ASM
#include "intersect/riderspheretree_shared.h"
#endif



//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_cWorldLine);
#ifdef SKIP_ASM
struct sSphereV4_E100 : t4Vector {
    sSphereV4_E100(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};


/**
 * Constructs a world line query from two end points.
 *
 * Stores @p precision, clears the transformed and reject-normal flags, sets the start (p0 and origP0) to @p ap0 and
 * the direction (dp and origDp) to @p ap1 - @p ap0, keeps @p aIdealParam and builds the bounding box (boxMax /
 * boxMin, w = 1) and its centre. Called by the rider ground and air code (cGroundMotion_setupGroundVectors,
 * cAirPredictor_simStep, cRider_putAt and others), the camera and cBXNash_getGroundHeight.
 *
 * @param ap0  the start point
 * @param ap1  the end point
 * @param aIdealParam  the preferred hit parameter
 * @param precision  the intersection precision
 */
cWorldLine::cWorldLine(const t4Vector& ap0, const t4Vector& ap1, float aIdealParam, tIntPrecision precision)
{
    mPrecision = precision;
    useRejectNormal = 0;
    isTransformed = 0;
    origP0 = ap0;
    p0 = origP0;
    origDp = sphereCapsuleSub(&ap1, &ap0);
    dp = origDp;
    idealParam = aIdealParam;
    boxMax = sSphereV4_E100(ap0.x > ap1.x ? ap0.x : ap1.x, ap0.y > ap1.y ? ap0.y : ap1.y,
                            ap0.z > ap1.z ? ap0.z : ap1.z, 1.0f);
    boxMin = sSphereV4_E100(ap0.x < ap1.x ? ap0.x : ap1.x, ap0.y < ap1.y ? ap0.y : ap1.y,
                            ap0.z < ap1.z ? ap0.z : ap1.z, 1.0f);
    boxCenter = Vec4DivNoReorder(sphereCapsuleAdd(&boxMin, &boxMax), 2.0f);
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_IsInBoxTransformed);
#ifdef SKIP_ASM
/**
 * Tells whether the line's transformed segment (p0 .. p0 + dir) can touch an axis-aligned box.
 *
 * A quick reject only: the segment is outside when both of its end points lie beyond the same face of the box.
 *
 * @param mn  the box's minimum corner (On Tour bMin)
 * @param mx  the box's maximum corner (On Tour bMax)
 * @return false when both end points are past one face, otherwise true
 */
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float adds).
// segment self->p0 .. p0+dir overlaps the box [mn, mx]?
bool cWorldLine::IsInBoxTransformed(const t3Vector& mn, const t3Vector& mx) const
{
    t4Vector endPoint = sphereCapsuleAdd(&p0, &dp);
    if ((p0.x < mn.x && endPoint.x < mn.x) || (mx.x < p0.x && mx.x < endPoint.x) ||
        (p0.y < mn.y && endPoint.y < mn.y) || (mx.y < p0.y && mx.y < endPoint.y) ||
        (p0.z < mn.z && endPoint.z < mn.z) || (mx.z < p0.z && mx.z < endPoint.z)) {
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_Transform);
#ifdef SKIP_ASM
// Componentwise product a * b; the base ctor takes the four products as arguments.
struct sSphereProd_E398 : sSphereV4_E100 {
    sSphereProd_E398(const t4Vector& a, const t4Vector& b)
        : sSphereV4_E100(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w)
    {
    }
};

/**
 * Transforms the line's base segment into a model's space: matrix times base point and direction, then a uniform
 * scale.
 *
 * Stores the results in p0 / dir (+0x60 / +0x70; w kept at 1 by the scale vector) and sets the transformed flag
 * (+0x4).
 *
 * @param mat  the transform (On Tour const t4Matrix& mat)
 * @param scale  the uniform scale applied after the matrix
 */
// Transforms the capsule's base segment (p0b, dirb) by a matrix and a uniform scale (w kept at 1).
void cWorldLine::Transform(const t4Matrix& mat, float scale)
{
    sSphereV4_E100 sc(scale, scale, scale, 1.0f);
    p0 = sSphereProd_E398(mtxMulVec_9B90(mat.row, &origP0), sc);
    dp = sSphereProd_E398(mtxMulVec_9B90(mat.row, &origDp), sc);
    isTransformed = 1;
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_UnTransform);
#ifdef SKIP_ASM
/**
 * Undoes cWorldLine_Transform: copies the base point and direction (+0x80, +0x90) back to +0x60 / +0x70 and clears
 * the transformed flag.
 */
void cWorldLine::UnTransform()
{
    p0 = origP0;
    dp = origDp;
    isTransformed = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_IsTriInt);
#ifdef SKIP_ASM
// PORT: this caller passes a tolerance in $f12 that the unit's 4-arg gIsPointInsideTri never reads;
// bind the 5-arg form to the same symbol.
extern "C" bool gIsPointInsideTri_tol(t4Vector* a, t4Vector* b, t4Vector* c, t4Vector* d,
        float tol) __asm__("gIsPointInsideTri");

/**
 * Intersects the line's segment with a triangle's plane and tests whether the hit lies inside the triangle.
 *
 * Solves origin + t * dir on the plane through @p vertA with normal @p n (no hit when |dir . n| < 1e-10); stores t in
 * @p outT, and for 0 <= t <= 1 the hit point and the normal, then runs the point-in-triangle test (gIsPointInsideTri,
 * tolerance 1e-4).
 *
 * @param vertA  the triangle's first corner, also the point on the plane (On Tour a)
 * @param vertB  the second corner
 * @param vertC  the third corner
 * @param n  the triangle's normal
 * @param hit  receives the intersection point (On Tour ipos)
 * @param outN  receives the hit normal, @p n (On Tour inorm)
 * @param outT  receives the line parameter t (On Tour param); written even when out of range
 * @return true when the segment hits inside the triangle
 */
// segment origin(0x60)+t*dir(0x70) against the plane through *p with normal *n
bool cWorldLine::IsTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC, const t4Vector& n,
                          t4Vector& hit, t4Vector& outN, float& outT) const
{
    const t4Vector* origin = &p0;
    const t4Vector* dir = &dp;
    float denom = Vec4Dot(*dir, n);
    if (__builtin_fabsf(denom) < 1.0e-10f) {
        return false;
    }
    float lineT;
    {
        t4Vector toVertA = Vec4SubNoClobber(vertA, *origin);
        lineT = Vec4Dot(toVertA, n) / denom;
    }
    outT = lineT;
    if (lineT < 0.0f || 1.0f < lineT) {
        return false;
    }
    hit = Vec4AddNoClobber(*origin, Vec4ScaleNoClobber(*dir, lineT));
    outN = n;
    return gIsPointInsideTri_tol((t4Vector*)&vertA, (t4Vector*)&vertB, (t4Vector*)&vertC, &hit,
                                 0.0001f);
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_Is2SidedTriInt);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// cWorldIntersectType's slot 4 (IsTriInt), for the call Is2SidedTriInt keeps written out.
typedef sVEntry<bool(const void*, const t4Vector&, const t4Vector&, const t4Vector&, const t4Vector&, t4Vector&,
                     t4Vector&, float&)>
    tIsTriIntSlot;

/**
 * Intersects the line with a two-sided triangle: the one-sided test with the normal flipped to face the line.
 *
 * When dir . @p normal < 0 it calls the IsTriInt virtual (slot 4) with -@p normal, otherwise with @p normal.
 *
 * @param vertA  the triangle's first corner (On Tour a)
 * @param vertB  the second corner
 * @param vertC  the third corner
 * @param normal  the triangle's normal (On Tour n)
 * @param ipos  receives the intersection point (On Tour ipos)
 * @param inorm  receives the hit normal (On Tour inorm)
 * @param hitParam  receives the line parameter (On Tour param)
 * @return the IsTriInt result
 */
bool cWorldLine::Is2SidedTriInt(const t4Vector& vertA, const t4Vector& vertB, const t4Vector& vertC,
                                const t4Vector& normal, t4Vector& ipos, t4Vector& inorm, float& hitParam) const
{
    float dp = Vec4Dot(this->dp, normal);
    if (dp < 0.0f) {
        // Written out: retail loads the IsTriInt slot before it negates the normal; g++'s real call negates first.
#if RETAIL_VTABLES
        tIsTriIntSlot* vt = (tIsTriIntSlot*)VPTR_AT(this, WORLDINTERSECTTYPE_VPTR);
        const void* target = vthis(const_cast<cWorldLine*>(this), vt[4]);
        t4Vector n = Vec4ScaleNoClobber(normal, -1.0f);
        return vt[4].fn(target, vertA, vertB, vertC, n, ipos, inorm, hitParam);
#else
        t4Vector n = Vec4ScaleNoClobber(normal, -1.0f);
        return IsTriInt(vertA, vertB, vertC, n, ipos, inorm, hitParam);
#endif /* RETAIL_VTABLES */
    }
    return IsTriInt(vertA, vertB, vertC, normal, ipos, inorm, hitParam);
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_IsSphTreeInt__FPv);
#ifdef SKIP_ASM
/**
 * Intersects the line with a sphere tree: not supported for lines, always 0 (no hits).
 *
 * @return always 0
 */
int cWorldLine::IsSphTreeInt(bxSphereTree*, tIntersectInfo*, int) const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_IsBoxInt);
#ifdef SKIP_ASM
extern int cWorldLine_IsBoxInt_initFlag;
extern t4Vector cWorldLine_IsBoxInt_norms[];
extern t4Vector t4vect_Zero_E690[] __asm__("t4vect_Zero");


static inline void reset_E690(tIntersectInfo* h)
{
    h->HitType = 2;
    h->Patch = 0;
    h->Inst = 0;
    h->Spline = 0;
    h->Mesh = -1;
    h->Face = -1;
    h->Seg = -1;
    h->Stype = -1;
    (h->Ivel) = *t4vect_Zero_E690;
    (h->Iangvel) = *t4vect_Zero_E690;
    h->T = 0;
    h->u = 0;
    h->v = 0;
}

/**
 * Intersects the line's segment with an axis-aligned box and records the entry and exit points.
 *
 * A slab test over t in [0, 1] (tmin starts at -1, tmax at 2); an axis whose direction is under 1e-10 is skipped
 * entirely, so a segment parallel to a face but outside that slab is not rejected. The face normals come from a
 * table cWorldLine_IsBoxInt_norms built on first use (flag cWorldLine_IsBoxInt_initFlag). A hit is written for the entry (tmin >= 0) and for the
 * exit (tmax < 1): normal, point and t.
 *
 * @param bMin  the box's minimum corner
 * @param bMax  the box's maximum corner
 * @param hits  receives up to 2 intersections (On Tour tIntersectInfo* ti); the max count (On Tour num) is ignored
 * @return the number of hits written (0-2)
 */
int cWorldLine::IsBoxInt(const t3Vector& bMin, const t3Vector& bMax, tIntersectInfo* hits, int) const
{
    const float* bmin = &bMin.x;
    const float* bmax = &bMax.x;
    float tmin = -1.0f;
    float tmax = 2.0f;
    const float* pd = &dp.x;
    const float* po = &p0.x;
    int fmin = -1;
    int fmax = -1;
    for (int i = 0; i < 3; i++, bmin++, bmax++, pd++, po++) {
        float dirComp = *pd;
        if (__builtin_fabsf(dirComp) > 1.0e-10f) {
            float originComp = *po;
            float tNear = (*bmin - originComp) / dirComp;
            float tFar = (*bmax - originComp) / dirComp;
            int face = i * 2;
            if (tFar < tNear) {
                float tt = tNear;
                face++;
                tNear = tFar;
                tFar = tt;
            }
            if (tmin < tNear) {
                tmin = tNear;
                fmin = face;
            }
            if (tFar < tmax) {
                tmax = tFar;
                fmax = face ^ 1;
            }
            if (tmax < tmin)
                return 0;
            if (tmax < 0.0f)
                return 0;
            if (1.0f < tmin)
                return 0;
        }
    }
    if (cWorldLine_IsBoxInt_initFlag == 0) {
        cWorldLine_IsBoxInt_norms[0].x = -1.0f;
        cWorldLine_IsBoxInt_norms[0].y = 0.0f;
        cWorldLine_IsBoxInt_norms[0].z = 0.0f;
        cWorldLine_IsBoxInt_norms[0].w = 0.0f;
        cWorldLine_IsBoxInt_norms[1].x = 1.0f;
        cWorldLine_IsBoxInt_norms[1].y = 0.0f;
        cWorldLine_IsBoxInt_norms[1].z = 0.0f;
        cWorldLine_IsBoxInt_norms[1].w = 0.0f;
        cWorldLine_IsBoxInt_norms[2].x = 0.0f;
        cWorldLine_IsBoxInt_norms[2].y = -1.0f;
        cWorldLine_IsBoxInt_norms[2].z = 0.0f;
        cWorldLine_IsBoxInt_norms[2].w = 0.0f;
        cWorldLine_IsBoxInt_norms[3].x = 0.0f;
        cWorldLine_IsBoxInt_norms[3].y = 1.0f;
        cWorldLine_IsBoxInt_norms[3].z = 0.0f;
        cWorldLine_IsBoxInt_norms[3].w = 0.0f;
        cWorldLine_IsBoxInt_norms[4].x = 0.0f;
        cWorldLine_IsBoxInt_norms[4].y = 0.0f;
        cWorldLine_IsBoxInt_norms[4].z = -1.0f;
        cWorldLine_IsBoxInt_norms[4].w = 0.0f;
        cWorldLine_IsBoxInt_norms[5].x = 0.0f;
        cWorldLine_IsBoxInt_norms[5].y = 0.0f;
        cWorldLine_IsBoxInt_norms[5].z = 1.0f;
        cWorldLine_IsBoxInt_norms[5].w = 0.0f;
        cWorldLine_IsBoxInt_initFlag = 1;
    }
    int n = 0;
    if (0.0f <= tmin) {
        tIntersectInfo* entryHit = &hits[0];
        reset_E690(entryHit);
        (entryHit->Inorm) = cWorldLine_IsBoxInt_norms[fmin];
        (entryHit->Ipos) = Vec4AddNoClobber(p0, Vec4ScaleNoClobber(dp, tmin));
        entryHit->Iparam = tmin;
        n = 1;
    }
    if (tmax < 1.0f) {
        reset_E690(&hits[n]);
        (hits[n].Inorm) = cWorldLine_IsBoxInt_norms[fmax];
        (hits[n].Ipos) = Vec4AddNoClobber(p0, Vec4ScaleNoClobber(dp, tmax));
        hits[n].Iparam = tmax;
        n++;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("intersect/worldline", cWorldLine_IntersectSubPatch);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sVec4_E9A0 : t4Vector {
    sVec4_E9A0(const float& a, const float& b, const float& c, const float& d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    // direction: w = 0
    sVec4_E9A0(const float& a, const float& b, const float& c)
    {
        x = a;
        y = b;
        z = c;
        w = 0.0f;
    }
};

static inline float Elem_E9A0(const t4Vector& v, int i)
{
    return (&v.x)[i];
}

// component k of the four coefficient vectors
static inline sVec4_E9A0 Column_E9A0(const t4Vector* c, int k)
{
    return sVec4_E9A0(Elem_E9A0(c[0], k), Elem_E9A0(c[1], k), Elem_E9A0(c[2], k), Elem_E9A0(c[3], k));
}

struct sVec3_E9A0 {
    float x, y, z;
    sVec3_E9A0() {}
    sVec3_E9A0(const t4Vector& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
    }
};

// 3x3 matrix, column-major
struct sMat3_E9A0 {
    float m[9];
    sMat3_E9A0 operator*(float s) const
    {
        sMat3_E9A0 r;
        r.m[0] = m[0] * s;
        r.m[1] = m[1] * s;
        r.m[2] = m[2] * s;
        r.m[3] = m[3] * s;
        r.m[4] = m[4] * s;
        r.m[5] = m[5] * s;
        r.m[6] = m[6] * s;
        r.m[7] = m[7] * s;
        r.m[8] = m[8] * s;
        return r;
    }
};

static inline sVec3_E9A0 operator*(const sMat3_E9A0& a, const sVec3_E9A0& v)
{
    sVec3_E9A0 r;
    r.x = a.m[0] * v.x + a.m[3] * v.y + a.m[6] * v.z;
    r.y = a.m[1] * v.x + a.m[4] * v.y + a.m[7] * v.z;
    r.z = a.m[2] * v.x + a.m[5] * v.y + a.m[8] * v.z;
    return r;
}

/**
 * Intersects the line with one bicubic patch by four Newton steps from a starting (u, v).
 *
 * Each step solves the 3x3 system [dP/du dP/dv -dir] * delta = origin - P(u, v) (inverse by adjugate) and moves u
 * and v; if either leaves [0, 1] it returns without writing a hit. After four steps it writes P(u, v) and the
 * normalised cross(dP/dv, dP/du). The line parameter (delta.z) is not kept (On Tour returns it in param).
 *
 * @param patch  the patch, whose four basis-multiplied control matrices (m_fBm0..3) are evaluated (On Tour pPatch)
 * @param patchU  in: the starting patch coordinate, out: the refined one (On Tour s)
 * @param patchV  in: the starting patch coordinate, out: the refined one (On Tour t)
 * @param outPos  receives the hit point (On Tour ipos)
 * @param outNrm  receives the surface normal (On Tour inorm)
 */
// Intersect the line with a bicubic patch: four Newton steps from (u, v). Writes the hit point and the
// surface normal only if (u, v) stays inside the unit square.
void cWorldLine::IntersectSubPatch(const tPatchRecord* patch, float& patchU, float& patchV, t4Vector& outPos,
                                   t4Vector& outNrm, float&) const
{
    const t4Vector* mat0 = (const t4Vector*)patch->m_fBm0;
    const t4Vector* mat1 = (const t4Vector*)patch->m_fBm1;
    const t4Vector* mat2 = (const t4Vector*)patch->m_fBm2;
    const t4Vector* mat3 = (const t4Vector*)patch->m_fBm3;
    t4Vector surfPos;
    t4Vector rowVecs[4];
    float vSquared = patchV * patchV;
    float vCubed = patchV * vSquared;
    float uSquared = patchU * patchU;
    float uCubed = patchU * uSquared;
    sVec4_E9A0 vPowers(vCubed, vSquared, patchV, 1.0f);
    sVec4_E9A0 uPowers(uCubed, uSquared, patchU, 1.0f);
    rowVecs[0] = mtxMulVec_9B90(mat0, &uPowers);
    rowVecs[1] = mtxMulVec_9B90(mat1, &uPowers);
    rowVecs[2] = mtxMulVec_9B90(mat2, &uPowers);
    rowVecs[3] = mtxMulVec_9B90(mat3, &uPowers);
    surfPos = sVec4_E9A0(Vec4Dot(Column_E9A0(rowVecs, 0), vPowers), Vec4Dot(Column_E9A0(rowVecs, 1), vPowers),
                   Vec4Dot(Column_E9A0(rowVecs, 2), vPowers), 1.0f);
    sVec4_E9A0 dV(3.0f * vSquared, 2.0f * patchV, 1.0f);
    sVec4_E9A0 dU(3.0f * uSquared, 2.0f * patchU, 1.0f);
    float dvx = Vec4Dot(dV, Column_E9A0(rowVecs, 0));
    float dvy = Vec4Dot(dV, Column_E9A0(rowVecs, 1));
    float dvz = Vec4Dot(dV, Column_E9A0(rowVecs, 2));
    rowVecs[0] = mtxMulVec_9B90(mat0, &dU);
    rowVecs[1] = mtxMulVec_9B90(mat1, &dU);
    rowVecs[2] = mtxMulVec_9B90(mat2, &dU);
    rowVecs[3] = mtxMulVec_9B90(mat3, &dU);
    float dux = Vec4Dot(vPowers, Column_E9A0(rowVecs, 0));
    float duy = Vec4Dot(vPowers, Column_E9A0(rowVecs, 1));
    float duz = Vec4Dot(vPowers, Column_E9A0(rowVecs, 2));
    for (int i = 0; i < 4; i++) {
        sVec3_E9A0 originDelta(Vec4Sub(p0, surfPos));
        // Jacobian [dP/du dP/dv -dir], filled row by row
        sMat3_E9A0 jacobian;
        jacobian.m[0] = dux;
        jacobian.m[3] = dvx;
        jacobian.m[6] = -dp.x;
        jacobian.m[1] = duy;
        jacobian.m[4] = dvy;
        jacobian.m[7] = -dp.y;
        jacobian.m[2] = duz;
        jacobian.m[5] = dvz;
        jacobian.m[8] = -dp.z;
        {
            sMat3_E9A0 adj;
            adj.m[0] = jacobian.m[4] * jacobian.m[8] - jacobian.m[5] * jacobian.m[7];
            adj.m[1] = jacobian.m[7] * jacobian.m[2] - jacobian.m[8] * jacobian.m[1];
            adj.m[2] = jacobian.m[1] * jacobian.m[5] - jacobian.m[2] * jacobian.m[4];
            adj.m[3] = jacobian.m[6] * jacobian.m[5] - jacobian.m[8] * jacobian.m[3];
            adj.m[4] = jacobian.m[0] * jacobian.m[8] - jacobian.m[2] * jacobian.m[6];
            adj.m[5] = jacobian.m[3] * jacobian.m[2] - jacobian.m[5] * jacobian.m[0];
            adj.m[6] = jacobian.m[3] * jacobian.m[7] - jacobian.m[4] * jacobian.m[6];
            adj.m[7] = jacobian.m[6] * jacobian.m[1] - jacobian.m[7] * jacobian.m[0];
            adj.m[8] = jacobian.m[0] * jacobian.m[4] - jacobian.m[1] * jacobian.m[3];
            float det = jacobian.m[0] * adj.m[0] + jacobian.m[3] * adj.m[1] + jacobian.m[6] * adj.m[2];
            jacobian = adj * (1.0f / det);
        }
        sVec3_E9A0 delta = jacobian * originDelta;
        patchU += delta.x;
        patchV += delta.y;
        if (patchU < 0.0f || 1.0f < patchU || patchV < 0.0f || 1.0f < patchV) {
            return;
        }
        vSquared = patchV * patchV;
        vCubed = patchV * vSquared;
        uSquared = patchU * patchU;
        uCubed = patchU * uSquared;
        vPowers = sVec4_E9A0(vCubed, vSquared, patchV, 1.0f);
        uPowers = sVec4_E9A0(uCubed, uSquared, patchU, 1.0f);
        rowVecs[0] = mtxMulVec_9B90(mat0, &uPowers);
        rowVecs[1] = mtxMulVec_9B90(mat1, &uPowers);
        rowVecs[2] = mtxMulVec_9B90(mat2, &uPowers);
        rowVecs[3] = mtxMulVec_9B90(mat3, &uPowers);
        surfPos = sVec4_E9A0(Vec4Dot(Column_E9A0(rowVecs, 0), vPowers), Vec4Dot(Column_E9A0(rowVecs, 1), vPowers),
                       Vec4Dot(Column_E9A0(rowVecs, 2), vPowers), 1.0f);
        dV = sVec4_E9A0(3.0f * vSquared, 2.0f * patchV, 1.0f);
        dU = sVec4_E9A0(3.0f * uSquared, 2.0f * patchU, 1.0f);
        dvx = Vec4Dot(dV, Column_E9A0(rowVecs, 0));
        dvy = Vec4Dot(dV, Column_E9A0(rowVecs, 1));
        dvz = Vec4Dot(dV, Column_E9A0(rowVecs, 2));
        rowVecs[0] = mtxMulVec_9B90(mat0, &dU);
        rowVecs[1] = mtxMulVec_9B90(mat1, &dU);
        rowVecs[2] = mtxMulVec_9B90(mat2, &dU);
        rowVecs[3] = mtxMulVec_9B90(mat3, &dU);
        dux = Vec4Dot(vPowers, Column_E9A0(rowVecs, 0));
        duy = Vec4Dot(vPowers, Column_E9A0(rowVecs, 1));
        duz = Vec4Dot(vPowers, Column_E9A0(rowVecs, 2));
    }
    sVec4_E9A0 du(dux, duy, duz);
    sVec4_E9A0 dv(dvx, dvy, dvz);
    t4Vector n = Vec4NormalizeNoClobber(Vec3CrossNoClobber(dv, du));
    outPos = surfPos;
    outNrm = n;
}
#endif
