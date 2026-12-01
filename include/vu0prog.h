#ifndef VU0PROG_H
#define VU0PROG_H

#include "eeasm.h"

// The game's VU0 microprograms as C, for every build but the PS2's.
//
// PORT: cPS2GraphicsMan_Init uploads seven small programs to VU0 micro memory (vu0_programChainA) and a cubic basis
// table to VU0 data memory (vu0_programChainB). The PS2 build loads VU0 registers, starts a program with vcallms /
// vcallmsr and reads its result with cfc2; each call site keeps that asm under #if EE_INLINE_ASM. Every other
// compiler (the host port, the readability scorer) calls these functions instead: each takes what the EE hands the
// program (registers and VU0 data memory) and returns what the EE reads back. notes/port/VU0_MICRO.md specifies them.
//
// Float operations follow the program's order (accumulator chains left to right), so with SSE single precision and
// no FP contraction they give the bits a VU0 interpreter gives. A real VU0 rounds toward zero and has no denormals,
// infinities or NaNs, so results at exact boundaries may differ from a PS2.
//
// VU0 data memory: on the PS2 the EE writes it directly (vu0_storeTwoMatrices, vu0_storeVectorAndMatrix) and reads the
// patch program's output back (vu0_readDataMemory). That output overlaps the frustum matrices and the occluder slots
// there; the host keeps each in its own storage (gVu0Frustum, gVu0Occluders, gVu0PatchVertices; defined in
// render/lightman.cpp).

#if !EE_INLINE_ASM

#include "bx/math3d.h"                  // t4Vector, t4Matrix
#include "render/occlusionman.h"        // tVisCurtainRecord
#include "world/instancerecord.h"       // tf3Vector, tf4Vector

enum {
    kVu0OccluderSlots = 16,         // the occluder mask is VU0's 16-bit vi14: occluders 16 and up are never tested
    kVu0PatchGridSize = 10          // the patch program evaluates a 10 x 10 grid
};

/** The two clip matrices FrustumIntersector::FrustumIntersector stores at VU0 data qw 0x40-0x47. */
struct Vu0FrustumMatrices {
    t4Matrix view;                  // qw 0x40: VFIntersect, the view
    t4Matrix guardBand;             // qw 0x44: GFIntersect, the guard band
};

/** One occluder slot (VU0 data qw 0x50 + 5 * slot), stored by cOcclusionMan::updateView for each active curtain. */
struct Vu0OccluderVolume {
    t4Vector planes[5];             // the curtain's own plane (m_fvPlaneCoeffs), then its four view-frustum planes
                                    // (m_fvVisFrustum)
};

/** The patch program's output (VU0 data qw 0x20-0x83): vertex[row * 10 + column], w = 1. */
struct Vu0PatchVertices {
    t4Vector vertex[kVu0PatchGridSize * kVu0PatchGridSize];
};

extern Vu0FrustumMatrices gVu0Frustum;
extern Vu0OccluderVolume gVu0Occluders[kVu0OccluderSlots];
extern Vu0PatchVertices gVu0PatchVertices;

// The chain that uploads the basis table (the user's data on the host, like every other data-only label).
extern char vu0_programChainB[];

enum {
    // The basis table's byte offset in vu0_programChainB: after the DMA tag (a cnt tag; its upper half holds two VIF
    // NOPs) and the STCYCL and UNPACK codes. Ten rows (u^3, u^2, u, 1) for u = k / 9; the words are not exactly
    // that computation, so they are read, not computed (VU0_MICRO.md).
    kVu0PatchBasisOffset = 0x18
};

/** Clip-code bits of one point against a clip matrix (VU0 CLIP: x, y and z against |w|). */
enum Vu0ClipBits {
    kVu0ClipPosX = 1 << 0,          // x > |w|
    kVu0ClipNegX = 1 << 1,          // x < -|w|
    kVu0ClipPosY = 1 << 2,
    kVu0ClipNegY = 1 << 3,
    kVu0ClipPosZ = 1 << 4,
    kVu0ClipNegZ = 1 << 5,
    kVu0ClipAll = (1 << 6) - 1
};

/** Vu0ClipBox's result: the clip codes (Vu0ClipBits) of a box's eight corners, ORed and ANDed. */
struct Vu0BoxClipCodes {
    unsigned int anyCorner;         // vi1: planes some corner is outside (0: the box is wholly inside)
    unsigned int everyCorner;       // vi2: planes every corner is outside (nonzero: the box is wholly outside)
};

/** Vu0ClassifySphereAgainstCurtain's result (program 0x948's vi1). */
enum Vu0CurtainTest {
    kVu0CurtainHidesSphere = 0,     // the sphere is wholly inside the curtain's volume
    kVu0SphereOutsideCurtain = 1,   // wholly outside one of its planes: this curtain hides nothing of it
    kVu0SphereStraddlesCurtain = 2  // partly inside
};

/** Vu0ClassifyObject's result (program 0xDB8's vi1); Vu0SphereHiddenByOccluders gives the first or the third. */
enum Vu0ObjectTest {
    kVu0ObjectVisible = 0,          // no corner of the box outside the view, and no occluder hides it
    kVu0ObjectOutsideView = 1,      // every corner outside one same plane of the view
    kVu0ObjectOccluded = 2,         // a masked occluder wholly contains the bounding sphere
    kVu0ObjectCrossesView = 3,      // crosses the view's edge but not the guard band's
    kVu0ObjectCrossesGuardBand = 4  // crosses the guard band
};

/** The S (sign) flag the programs branch on: set for a negative result, -0 included. */
static inline bool Vu0SignFlag(float value)
{
    return __builtin_signbitf(value) != 0;
}

/** A tf4Vector as a quadword. */
static inline t4Vector Vu0Quad(const tf4Vector& v)
{
    t4Vector quad;
    quad.x = v.m[0];
    quad.y = v.m[1];
    quad.z = v.m[2];
    quad.w = v.m[3];
    return quad;
}

/** The point (x, y, z, 1) through @p m (rows as stored), summed as the programs do: ((r3 + r2 z) + r1 y) + r0 x. */
static inline t4Vector Vu0TransformPoint(const t4Matrix& m, float x, float y, float z)
{
    t4Vector p;
    p.x = ((m.row[3].x + m.row[2].x * z) + m.row[1].x * y) + m.row[0].x * x;
    p.y = ((m.row[3].y + m.row[2].y * z) + m.row[1].y * y) + m.row[0].y * x;
    p.z = ((m.row[3].z + m.row[2].z * z) + m.row[1].z * y) + m.row[0].z * x;
    p.w = ((m.row[3].w + m.row[2].w * z) + m.row[1].w * y) + m.row[0].w * x;
    return p;
}

/** The clip code (Vu0ClipBits) of a transformed point: VU0 CLIP of x, y and z against |w|. */
static inline unsigned int Vu0ClipCode(const t4Vector& p)
{
    float limit = __builtin_fabsf(p.w);
    unsigned int code = 0;
    if (p.x > limit)
        code |= kVu0ClipPosX;
    if (p.x < -limit)
        code |= kVu0ClipNegX;
    if (p.y > limit)
        code |= kVu0ClipPosY;
    if (p.y < -limit)
        code |= kVu0ClipNegY;
    if (p.z > limit)
        code |= kVu0ClipPosZ;
    if (p.z < -limit)
        code |= kVu0ClipNegZ;
    return code;
}

/**
 * Program 0x570 (also the subroutine at 0xAC8): clips a box's eight corners against a clip matrix.
 *
 * In: the matrix in vf10-vf13, the corners in vf15.xyz / vf16.xyz (their w is not read). Out: vi1, vi2. Callers:
 * cPS2GraphicsMan::ClipBoundBox and FrustumCallback_operatorCall (vi2 != 0: GM_CLIPCODE_OUTSIDE, else vi1 != 0:
 * GM_CLIPCODE_CROSSING, else GM_CLIPCODE_INSIDE).
 *
 * @param clip  the clip matrix
 * @param boxMin  the box's minimum corner (x, y, z)
 * @param boxMax  the box's maximum corner (x, y, z)
 * @return the corners' clip codes, ORed and ANDed
 */
static inline Vu0BoxClipCodes Vu0ClipBox(const t4Matrix& clip, const t4Vector& boxMin, const t4Vector& boxMax)
{
    Vu0BoxClipCodes codes;
    int corner;
    codes.anyCorner = 0;
    codes.everyCorner = kVu0ClipAll;
    for (corner = 0; corner < 8; corner++) {
        float x = (corner & 1) ? boxMax.x : boxMin.x;
        float y = (corner & 2) ? boxMax.y : boxMin.y;
        float z = (corner & 4) ? boxMax.z : boxMin.z;
        unsigned int code = Vu0ClipCode(Vu0TransformPoint(clip, x, y, z));
        codes.anyCorner |= code;
        codes.everyCorner &= code;
    }
    return codes;
}

/** a x b as OPMULA a, b then OPMSUB b, a compute it: (a.yzx b.zxy) - (b.yzx a.zxy); w is 0. */
static inline t4Vector Vu0Cross(const t4Vector& a, const t4Vector& b)
{
    t4Vector r;
    float productX = a.y * b.z, productY = a.z * b.x, productZ = a.x * b.y;
    r.x = productX - b.y * a.z;
    r.y = productY - b.z * a.x;
    r.z = productZ - b.x * a.y;
    r.w = 0.0f;
    return r;
}

/** The dot product of a and b over x, y and z, summed as MUL then ADDAy, MADDz: (x + y) + z. */
static inline float Vu0Dot3(const t4Vector& a, const t4Vector& b)
{
    float x = a.x * b.x, y = a.y * b.y, z = a.z * b.z;
    return (x + y) + z;
}

/** b - a over x, y and z (w 0). */
static inline t4Vector Vu0Edge(const t4Vector& a, const t4Vector& b)
{
    t4Vector edge;
    edge.x = b.x - a.x;
    edge.y = b.y - a.y;
    edge.z = b.z - a.z;
    edge.w = 0.0f;
    return edge;
}

/**
 * Program 0x6E0: tells whether a point lies inside a triangle (barycentric coordinates against the triangle's plane).
 *
 * In: vf10-vf13 = the corners and the point (xyz). Out: vi2. With e1 = b - a, e2 = c - a, ap = p - a, n = e1 x e2 and
 * w = n x e2: den = e1.w, u = (ap.w) / den and v = n.(ap x e1) / den, both as a product with Q = 1 / den. Degenerate
 * (outside) when |den| <= 1e-10 (CLIP against the I constant). Inside when u >= 0, v >= 0, u - 1 < 0 and
 * (u - 1) + v < 0, all read from S flags (so -0 counts as negative). Caller: gIsPointInsideTri.
 *
 * @param a  the first corner
 * @param b  the second corner
 * @param c  the third corner
 * @param p  the point
 * @return true when the point is inside
 */
static inline bool Vu0PointInTriangle(const t4Vector& a, const t4Vector& b, const t4Vector& c, const t4Vector& p)
{
    const float degenerate = 1e-10f;
    t4Vector e1 = Vu0Edge(a, b), e2 = Vu0Edge(a, c), ap = Vu0Edge(a, p);
    t4Vector n = Vu0Cross(e1, e2);
    t4Vector apCrossE1 = Vu0Cross(ap, e1);
    t4Vector w = Vu0Cross(n, e2);
    float den = Vu0Dot3(e1, w);
    float uNumerator = Vu0Dot3(ap, w);
    float vNumerator = Vu0Dot3(n, apCrossE1);
    float inverse, u, v;
    if (!(den > degenerate || den < -degenerate))
        return false;
    inverse = 1.0f / den;
    u = uNumerator * inverse;
    v = vNumerator * inverse;
    if (Vu0SignFlag(u) || Vu0SignFlag(v))
        return false;
    if (!Vu0SignFlag(u - 1.0f))
        return false;
    return Vu0SignFlag((u - 1.0f) + v);
}

/** A plane's value at a sphere's centre, summed as programs 0x828 / 0x948 do: ((x + y) + z) + w. */
static inline float Vu0PlaneValue(const t4Vector& plane, const t4Vector& sphere)
{
    float x = plane.x * sphere.x, y = plane.y * sphere.y, z = plane.z * sphere.z;
    return ((x + y) + z) + plane.w;
}

/** A curtain's five planes as an occluder slot holds them. */
static inline Vu0OccluderVolume Vu0CurtainVolume(const tVisCurtainRecord& curtain)
{
    Vu0OccluderVolume volume;
    int k;
    volume.planes[0] = curtain.m_fvPlaneCoeffs;
    for (k = 0; k < 4; k++)
        volume.planes[1 + k] = Vu0Quad(curtain.m_fvVisFrustum[k]);
    return volume;
}

/** Program 0x828's test: true when value - radius >= 0 for all five planes (the sphere is wholly inside). */
static inline bool Vu0SphereInsideVolume(const Vu0OccluderVolume& volume, const t4Vector& sphere)
{
    int k;
    for (k = 0; k < 5; k++) {
        if (Vu0SignFlag(Vu0PlaneValue(volume.planes[k], sphere) - sphere.w))
            return false;
    }
    return true;
}

/**
 * Program 0x828: tells whether an occluder curtain hides a sphere (the sphere is wholly inside its volume).
 *
 * In: vf1 = the curtain's plane, vf2-vf5 = its four view-frustum planes, vf6 = the sphere. Out: vi1 (1 hidden).
 * Callers: cRider::renderClip, cObjectInterface_isSphereOccluded.
 *
 * @param curtain  the occluder curtain (its plane and view-frustum planes)
 * @param sphere  the sphere (centre xyz, radius w)
 * @return true when the curtain hides the sphere
 */
static inline bool Vu0SphereHiddenByCurtain(const tVisCurtainRecord& curtain, const t4Vector& sphere)
{
    return Vu0SphereInsideVolume(Vu0CurtainVolume(curtain), sphere);
}

/**
 * Program 0x948: classifies a sphere against an occluder curtain's volume.
 *
 * In: as program 0x828. Out: vi1. Wholly outside when some plane has value + radius < 0, else hidden when every plane
 * has value - radius >= 0, else straddling. Caller: FrustumCallback_operatorCall (per active occluder of a cell).
 *
 * @param curtain  the occluder curtain
 * @param sphere  the sphere (centre xyz, radius w)
 * @return the sphere's place against the curtain's volume
 */
static inline Vu0CurtainTest Vu0ClassifySphereAgainstCurtain(const tVisCurtainRecord& curtain, const t4Vector& sphere)
{
    Vu0OccluderVolume volume = Vu0CurtainVolume(curtain);
    bool partial = false;
    int k;
    for (k = 0; k < 5; k++) {
        float value = Vu0PlaneValue(volume.planes[k], sphere);
        if (Vu0SignFlag(value + sphere.w))
            return kVu0SphereOutsideCurtain;
        if (Vu0SignFlag(value - sphere.w))
            partial = true;
    }
    return partial ? kVu0SphereStraddlesCurtain : kVu0CurtainHidesSphere;
}

/**
 * The occluder loop at 0xC18: tests the slots whose bits are set in @p occluderMask, from bit 0 up, and stops at the
 * first one that wholly contains the sphere.
 *
 * @param occluderMask  the slots to test
 * @param sphere  the sphere (centre xyz, radius w)
 * @return true when a masked occluder hides the sphere
 */
static inline bool Vu0SphereInsideOccluders(unsigned int occluderMask, const t4Vector& sphere)
{
    int slot;
    occluderMask &= 0xFFFF;         // vi14 is 16 bits wide: occluders 16 and up are never tested on the PS2
    for (slot = 0; slot < kVu0OccluderSlots; slot++) {
        if ((occluderMask & (1u << slot)) && Vu0SphereInsideVolume(gVu0Occluders[slot], sphere))
            return true;
    }
    return false;
}

/**
 * Program 0xEF0: tests a bounding sphere against the stored occluders only.
 *
 * In: the occluder slots, vf22 = the sphere, vi14 = the occluder mask. Out: vi1. Callers: the
 * FrustumIntersector::AddAll*Inside sphere tests.
 *
 * @param occluderMask  the occluder slots to test
 * @param sphere  the bounding sphere (centre xyz, radius w)
 * @return kVu0ObjectOccluded when a masked occluder hides the sphere, else kVu0ObjectVisible
 */
static inline Vu0ObjectTest Vu0SphereHiddenByOccluders(unsigned int occluderMask, const tf4Vector& sphere)
{
    if (Vu0SphereInsideOccluders(occluderMask, Vu0Quad(sphere)))
        return kVu0ObjectOccluded;
    return kVu0ObjectVisible;
}

/**
 * Program 0xDB8: classifies a world object (its box and bounding sphere) against the view, the occluders and the guard
 * band, in that order.
 *
 * In: gVu0Frustum, the occluder slots, vf20 / vf21 = the box's corners (w 1), vf22 = the sphere, vi14 = the occluder
 * mask (no occluder test when 0). Out: vi1. Callers: the FrustumIntersector crossing tests, which read it one call
 * later.
 *
 * @param occluderMask  the occluder slots to test
 * @param boxMin  the box's minimum corner
 * @param boxMax  the box's maximum corner
 * @param sphere  the bounding sphere (centre xyz, radius w)
 * @return where the object is
 */
static inline Vu0ObjectTest Vu0ClassifyObject(unsigned int occluderMask, const tf3Vector& boxMin,
                                              const tf3Vector& boxMax, const tf4Vector& sphere)
{
    t4Vector lo, hi;
    Vu0BoxClipCodes codes;
    lo.x = boxMin.m[0];
    lo.y = boxMin.m[1];
    lo.z = boxMin.m[2];
    lo.w = 1.0f;
    hi.x = boxMax.m[0];
    hi.y = boxMax.m[1];
    hi.z = boxMax.m[2];
    hi.w = 1.0f;
    codes = Vu0ClipBox(gVu0Frustum.view, lo, hi);
    if (codes.everyCorner != 0)
        return kVu0ObjectOutsideView;
    if (Vu0SphereInsideOccluders(occluderMask, Vu0Quad(sphere)))
        return kVu0ObjectOccluded;
    if (codes.anyCorner == 0)
        return kVu0ObjectVisible;
    if (Vu0ClipBox(gVu0Frustum.guardBand, lo, hi).anyCorner != 0)
        return kVu0ObjectCrossesGuardBand;
    return kVu0ObjectCrossesView;
}

/**
 * Program 0x000: evaluates a bicubic patch on a 10 x 10 grid into gVu0PatchVertices.
 *
 * In: vf1-vf16 = the patch's 16 coefficient rows (tPatchRecord m_fBm0..m_fBm3, power basis), data qw 0x10-0x19 = the
 * basis table. Out: data qw 0x20-0x83. For grid row r, curve i is sum_j coefficients[i].row[j] * basis[r][j]; vertex
 * (r, c) is sum_i curve_i * basis[c][i] over x, y and z, with w = 1 (the program copies it from the table, whose w
 * is 1). A direct power-basis evaluation, not forward differencing. Caller: cAIFwdDiffCache::TesselatePatch.
 *
 * @param coefficients  the patch's four coefficient matrices
 */
static inline void Vu0TessellatePatch(const t4Matrix coefficients[4])
{
    // The table's 40 floats are 4-byte aligned in the chain (not 16), so they are read as floats.
    const float (*basis)[4] = (const float (*)[4])(vu0_programChainB + kVu0PatchBasisOffset);
    int row, column, i;
    for (row = 0; row < kVu0PatchGridSize; row++) {
        const float* t = basis[row];
        t4Vector curve[4];
        for (i = 0; i < 4; i++) {
            const t4Vector* k = coefficients[i].row;
            curve[i].x = ((k[0].x * t[0] + k[1].x * t[1]) + k[2].x * t[2]) + k[3].x * t[3];
            curve[i].y = ((k[0].y * t[0] + k[1].y * t[1]) + k[2].y * t[2]) + k[3].y * t[3];
            curve[i].z = ((k[0].z * t[0] + k[1].z * t[1]) + k[2].z * t[2]) + k[3].z * t[3];
        }
        for (column = 0; column < kVu0PatchGridSize; column++) {
            const float* s = basis[column];
            t4Vector& vertex = gVu0PatchVertices.vertex[row * kVu0PatchGridSize + column];
            vertex.x = ((curve[0].x * s[0] + curve[1].x * s[1]) + curve[2].x * s[2]) + curve[3].x * s[3];
            vertex.y = ((curve[0].y * s[0] + curve[1].y * s[1]) + curve[2].y * s[2]) + curve[3].y * s[3];
            vertex.z = ((curve[0].z * s[0] + curve[1].z * s[1]) + curve[2].z * s[2]) + curve[3].z * s[3];
            vertex.w = 1.0f;
        }
    }
}

#endif /* !EE_INLINE_ASM */

#endif /* VU0PROG_H */
