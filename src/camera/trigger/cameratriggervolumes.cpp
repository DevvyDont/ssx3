#include "common.h"
#include "vu0.h"
#include "world/worldview.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "vtable.h"
#include "camera/trigger/cameratriggeractions.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "worldpainter/worldpainterquery.h"
#include "bx/bxstring.h"
#include "camera/script/scriptcontroller.h"
#include "camera/script/scriptalgorithms.h"
#include "fe/debugfe.h"
#include "camera/trigger/triggeralgorithms.h"
#include "camera/race/allspinchasealgo.h"
#include "render/ps2graphicsman.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "placementnew.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/objectinterface.h"

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTBoundObjEllipse_limitPoint);
#ifdef SKIP_ASM
// The original's vector and matrix classes: the real types plus their constructors, unary minus and a matrix copy
// that goes through VU0 (lqc2 / sqc2). cCTSpline_worldPoint uses them too.
struct t3VectorCtor : public t3Vector {
    t3VectorCtor() {}
    t3VectorCtor(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
    }
};

inline t3VectorCtor operator-(const t3Vector& a)
{
    return t3VectorCtor(-a.x, -a.y, -a.z);
}

struct t4VectorCtor : public t4Vector {
    t4VectorCtor() {}
    t4VectorCtor(const t3Vector& v, float aw)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = aw;
    }
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

struct t4MatrixVU : public t4Matrix {
    t4MatrixVU() {}
    t4MatrixVU(const t4Matrix& s) { Mat4CopySetReorderVolatile(this, &s); }
    t4MatrixVU(const t4MatrixVU& s) { Mat4CopySetReorderVolatile(this, &s); }
    t4MatrixVU& operator=(const t4Matrix& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
    t4MatrixVU& operator=(const t4MatrixVU& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern t4Matrix t4mat_Identity_E560 __asm__("t4mat_Identity");
extern t4Vector t4vect_XAxis_E560 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_E560 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_E560 __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_E560(t4MatrixVU* dst, const t4Matrix* a, const t4Matrix* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    t4MatrixVU result;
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
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_E560(t4MatrixVU* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->row[3].x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    m->row[3].y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    m->row[3].z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    m->row[3].w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline t4MatrixVU ctmScaleMtx_E560(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    t4MatrixVU result;
    result.row[0].x = m->row[0].x * v.x;
    result.row[0].y = m->row[0].y * v.x;
    result.row[0].z = m->row[0].z * v.x;
    result.row[0].w = m->row[0].w * v.x;
    result.row[1].x = m->row[1].x * v.y;
    result.row[1].y = m->row[1].y * v.y;
    result.row[1].z = m->row[1].z * v.y;
    result.row[1].w = m->row[1].w * v.y;
    result.row[2].x = m->row[2].x * v.z;
    result.row[2].y = m->row[2].y * v.z;
    result.row[2].z = m->row[2].z * v.z;
    result.row[2].w = m->row[2].w * v.z;
    result.row[3].x = m->row[3].x * v.w;
    result.row[3].y = m->row[3].y * v.w;
    result.row[3].z = m->row[3].z * v.w;
    result.row[3].w = m->row[3].w * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline t4VectorCtor ctmApplyMtx_E560(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    t4VectorCtor out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_E560(t4MatrixVU* m, const t4Vector& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    t4MatrixVU r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.row[0].x = tx * x + c;
    r.row[1].x = tx * y + sz;
    r.row[2].x = tx * z - sy;
    r.row[0].y = ty * x - sz;
    r.row[1].y = ty * y + c;
    r.row[2].y = ty * z + sx;
    r.row[0].z = tz * x + sy;
    r.row[1].z = tz * y - sx;
    r.row[2].z = tz * z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    ctmMulMtx_E560(m, m, &r);
}


// PORT: PS2-only VU0 inline asm (normalize xyzw with vrsqrt).
static inline t4VectorCtor ctmNormalize_E560(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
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
    t4VectorCtor r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Keeps a point inside an ellipse camera bound object: a point outside is pulled onto the ellipsoid's surface along the
 * line to its centre.
 *
 * Maps the point into unit-sphere space with the inverse transform (scale by 1 / Scale, rotate by -heading
 * about Z, -roll about Y, -pitch about X, translate by -position). If its length is below 1 the point is left alone;
 * otherwise it is normalised, mapped back with the forward transform (translate, pitch, roll, heading, scale) and
 * written back with w = 1. This is a radial projection, not the closest surface point. Slot 6 (limitPoint) of the
 * ellipse bound-object vtable cCTBoundObjEllipse_vtbl.
 *
 * @param src  the ellipse bound object (this)
 * @param point  the world point to limit; overwritten when outside
 */
// Pushes *p out to the surface of the trigger's ellipsoid when it lies inside: into trigger space
// (inverse of cCTBoundObjLine_worldPoint1's transform), normalize, and back to world space.
void cCTBoundObjEllipse::limitPoint(t4Vector& point)
{
    t4MatrixVU xform(t4mat_Identity_E560);
    float one = 1.0f;
    xform = ctmScaleMtx_E560(&xform, t4VectorCtor(one / Scale.x, one / Scale.y, one / Scale.z, one));
    ctmRotAxis_E560(&xform, t4vect_ZAxis_E560, -Heading);
    ctmRotAxis_E560(&xform, t4vect_YAxis_E560, -Roll);
    ctmRotAxis_E560(&xform, t4vect_XAxis_E560, -Pitch);
    ctmTransMtx_E560(&xform, t4VectorCtor(-Pos, one));
    t4VectorCtor localPt = ctmApplyMtx_E560(&xform, point);
    localPt.w = 0.0f;
    if (localPt.x * localPt.x + localPt.y * localPt.y + localPt.z * localPt.z < one) {
        return;
    }
    localPt = ctmNormalize_E560(localPt);
    localPt.w = one;
    xform = t4mat_Identity_E560;
    ctmTransMtx_E560(&xform, t4VectorCtor(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_E560(&xform, t4vect_XAxis_E560, Pitch);
    ctmRotAxis_E560(&xform, t4vect_YAxis_E560, Roll);
    ctmRotAxis_E560(&xform, t4vect_ZAxis_E560, Heading);
    xform = ctmScaleMtx_E560(&xform, t4VectorCtor(Scale.x, Scale.y, Scale.z, one));
    point = ctmApplyMtx_E560(&xform, localPt);
    point.w = one;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTBoundObjBox_limitPoint);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

extern t4Vector t4vect_XAxis_F068 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_F068 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_F068 __asm__("t4vect_ZAxis");
extern t4Matrix t4mat_Identity_F068 __asm__("t4mat_Identity");

struct sVec3_F068 {
    float x, y, z;
    sVec3_F068() {}
    sVec3_F068(float a, float b, float c) : x(a), y(b), z(c) {}
};

struct sVec4_F068 : t4Vector
{
    sVec4_F068() {}
    sVec4_F068(const float& ax, const float& ay, const float& az, const float& aw) { x = ax; y = ay; z = az; w = aw; }
    sVec4_F068(const sVec3_F068& v, const float& aw) { x = v.x; y = v.y; z = v.z; w = aw; }
} __attribute__((aligned(16)));

struct sMtx_F068;

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply in place, d = b * d).
static inline void vu0MulMatEq_F068(sMtx_F068* d, const sMtx_F068* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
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
        : "r"(d), "r"(b)
        : "memory");
#else
    Mat4MulVolatile(d, d, b); // d = b * d; sMtx_F068 is still incomplete here
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0Copy_F068(sMtx_F068* d, const sMtx_F068* s)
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
    __builtin_memcpy(d, s, sizeof(t4Matrix)); // the asm copies four quadwords
#endif /* EE_INLINE_ASM */
}

struct sMtx_F068 {
    float m[4][4];
    sMtx_F068() {}
    sMtx_F068(const sMtx_F068& o) { vu0Copy_F068(this, &o); }
    sMtx_F068& operator=(const sMtx_F068& o)
    {
        vu0Copy_F068(this, &o);
        return *this;
    }
    sMtx_F068& operator*=(const sMtx_F068& b)
    {
        vu0MulMatEq_F068(this, &b);
        return *this;
    }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector into the last matrix row).
static inline void vu0MulVecRow3_F068(sMtx_F068* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, %1\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, 0x30(%0)\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector, vector loaded first).
static inline t4Vector vu0MulVec2_F068(const sMtx_F068* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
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

struct sXform_F068 {
    sVec3_F068 pos;     // 0x0
    float rot[3];       // 0xC
    sVec3_F068 size;    // 0x18
};

// Multiply by a rotation of `angle` about the unit axis `a` (Rodrigues).
#define ROT_F068(R, a, angle) \
    { \
        const float* ax = a; \
        float s, c; \
        fSinCos(&s, &c, angle); \
        float t = 1.0f - c; \
        float x = ax[0]; \
        float y = ax[1]; \
        float z = ax[2]; \
        float tx = t * x; \
        float ty = t * y; \
        float tz = t * z; \
        float sx = s * x; \
        float sy = s * y; \
        float sz = s * z; \
        R.m[0][0] = tx * x + c; \
        R.m[1][0] = tx * y + sz; \
        R.m[2][0] = tx * z - sy; \
        R.m[0][1] = ty * x - sz; \
        R.m[1][1] = ty * y + c; \
        R.m[2][1] = ty * z + sx; \
        R.m[0][2] = tz * x + sy; \
        R.m[1][2] = tz * y - sx; \
        R.m[2][2] = tz * z + c; \
        R.m[3][0] = 0.0f; \
        R.m[3][1] = 0.0f; \
        R.m[3][2] = 0.0f; \
        R.m[0][3] = 0.0f; \
        R.m[1][3] = 0.0f; \
        R.m[2][3] = 0.0f; \
        R.m[3][3] = 1.0f; \
    }

extern int cCTBoundObjBox_limitPoint_initFlag;              // guard of the static axis table below
extern t4Vector D_004C5450[3];      // static local: the three box axes

/**
 * Keeps a point inside a box camera bound object: a point outside is moved to the nearest point of the box.
 *
 * Starts from t4mat_Identity, multiplies in rotations about Z by -heading (rot[0]), about Y by -roll (rot[2]) and about
 * X by -pitch (rot[1]) and a translation by -position, and maps @p point into box space (w = 1). On each axis of the static
 * table D_004C5450 (X, Y and Z axes, filled once under the guard cCTBoundObjBox_limitPoint_initFlag) the coordinate is clamped to [-size,
 * +size] (the scale at +0x18 is a half-extent). The result is mapped back (translate, pitch, roll, heading) and stored
 * in @p point with w = 1. Slot 6 (limitPoint) of the box bound-object vtable cCTBoundObjBox_vtbl.
 *
 * @param t  the box bound object (this): position, heading/pitch/roll and half-extents
 * @param point  the world point to limit; overwritten
 */
// cCTBoundObjBox: move p to the closest point of the (rotated) box.
#if RETAIL_VTABLES
extern "C" void cCTBoundObjBox_limitPoint(const sXform_F068* t, t4Vector* point)
{
    sMtx_F068 xform = (const sMtx_F068&)t4mat_Identity_F068;
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, -t->rot[0]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, -t->rot[2]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, -t->rot[1]);
        *xformPtr *= R;
    }
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(-t->pos.x, -t->pos.y, -t->pos.z), 1.0f));
    t4Vector localPt = vu0MulVec2_F068(&xform, *point);
    localPt.w = 1.0f;
    t4Vector dmin = Vec4Sub(localPt, sVec4_F068(sVec3_F068(-t->size.x, -t->size.y, -t->size.z), 1.0f));
    t4Vector dmax = Vec4Sub(localPt, sVec4_F068(t->size.x, t->size.y, t->size.z, 1.0f));
    if (cCTBoundObjBox_limitPoint_initFlag == 0) {
        D_004C5450[0] = t4vect_XAxis_F068;
        D_004C5450[1] = t4vect_YAxis_F068;
        D_004C5450[2] = t4vect_ZAxis_F068;
        cCTBoundObjBox_limitPoint_initFlag = 1;
    }
    for (int i = 0; i < 3; i++) {
        t4Vector n = Vec4ScaleOffsettable(D_004C5450[i], -1.0f);
        float planeDist = Vec4Dot(n, dmin);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(n, planeDist));
        }
        planeDist = Vec4Dot(D_004C5450[i], dmax);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(D_004C5450[i], planeDist));
        }
    }
    xform = (const sMtx_F068&)t4mat_Identity_F068;
    vu0MulVecRow3_F068(&xform, sVec4_F068(t->pos, 1.0f));
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, t->rot[1]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, t->rot[2]);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, t->rot[0]);
        *xformPtr *= R;
    }
    *point = vu0MulVec2_F068(&xform, localPt);
    point->w = 1.0f;
}
#else
/**
 * Keeps a point inside a box camera bound object: a point outside is moved to the nearest point of the box.
 *
 * Maps @p point into box space (rotations about Z by -Heading, Y by -Roll and X by -Pitch, then a translation by -Pos),
 * clamps each coordinate to [-Scale, +Scale] (the scale is a half-extent) along the axes of the static table
 * D_004C5450 (filled once under cCTBoundObjBox_limitPoint_initFlag), maps the result back and stores it with w = 1.
 *
 * @param point  the world point to limit; overwritten
 */
void cCTBoundObjBox::limitPoint(t4Vector& point)
{
    sMtx_F068 xform = (const sMtx_F068&)t4mat_Identity_F068;
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, -Heading);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, -Roll);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, -Pitch);
        *xformPtr *= R;
    }
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(-Pos.x, -Pos.y, -Pos.z), 1.0f));
    t4Vector localPt = vu0MulVec2_F068(&xform, point);
    localPt.w = 1.0f;
    t4Vector dmin = Vec4Sub(localPt, sVec4_F068(sVec3_F068(-Scale.x, -Scale.y, -Scale.z), 1.0f));
    t4Vector dmax = Vec4Sub(localPt, sVec4_F068(Scale.x, Scale.y, Scale.z, 1.0f));
    if (cCTBoundObjBox_limitPoint_initFlag == 0) {
        D_004C5450[0] = t4vect_XAxis_F068;
        D_004C5450[1] = t4vect_YAxis_F068;
        D_004C5450[2] = t4vect_ZAxis_F068;
        cCTBoundObjBox_limitPoint_initFlag = 1;
    }
    for (int i = 0; i < 3; i++) {
        t4Vector n = Vec4ScaleOffsettable(D_004C5450[i], -1.0f);
        float planeDist = Vec4Dot(n, dmin);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(n, planeDist));
        }
        planeDist = Vec4Dot(D_004C5450[i], dmax);
        if (planeDist > 0.0f) {
            Vec4SubInPlace(localPt, Vec4ScaleOffsettable(D_004C5450[i], planeDist));
        }
    }
    xform = (const sMtx_F068&)t4mat_Identity_F068;
    vu0MulVecRow3_F068(&xform, sVec4_F068(sVec3_F068(Pos.x, Pos.y, Pos.z), 1.0f));
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_XAxis_F068.x, Pitch);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_YAxis_F068.x, Roll);
        *xformPtr *= R;
    }
    {
        sMtx_F068* xformPtr = &xform;
        sMtx_F068 R;
        ROT_F068(R, &t4vect_ZAxis_F068.x, Heading);
        *xformPtr *= R;
    }
    point = vu0MulVec2_F068(&xform, localPt);
    point.w = 1.0f;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTBoundObjLine_limitPoint);
#ifdef SKIP_ASM
struct sCtmV_FBB8 : t4Vector {
    sCtmV_FBB8() {}
    sCtmV_FBB8(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
};

struct sCtmM_FBB8 {
    float m[4][4];
    sCtmM_FBB8() {}
    sCtmM_FBB8(const sCtmM_FBB8& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
    }
    sCtmM_FBB8& operator=(const sCtmM_FBB8& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern sCtmM_FBB8 t4mat_Identity_FBB8 __asm__("t4mat_Identity");
extern sCtmV_FBB8 t4vect_XAxis_FBB8 __asm__("t4vect_XAxis");
extern sCtmV_FBB8 t4vect_YAxis_FBB8 __asm__("t4vect_YAxis");
extern sCtmV_FBB8 t4vect_ZAxis_FBB8 __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_FBB8(sCtmM_FBB8* dst, const sCtmM_FBB8* a, const sCtmM_FBB8* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    sCtmM_FBB8 result;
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
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_FBB8(sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline sCtmM_FBB8 ctmScaleMtx_FBB8(const sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    sCtmM_FBB8 d;
    sCtmM_FBB8* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    sCtmM_FBB8 d;
    sCtmM_FBB8* dst = &d;
    sCtmM_FBB8 result;
    result.m[0][0] = m->m[0][0] * v.x;
    result.m[0][1] = m->m[0][1] * v.x;
    result.m[0][2] = m->m[0][2] * v.x;
    result.m[0][3] = m->m[0][3] * v.x;
    result.m[1][0] = m->m[1][0] * v.y;
    result.m[1][1] = m->m[1][1] * v.y;
    result.m[1][2] = m->m[1][2] * v.y;
    result.m[1][3] = m->m[1][3] * v.y;
    result.m[2][0] = m->m[2][0] * v.z;
    result.m[2][1] = m->m[2][1] * v.z;
    result.m[2][2] = m->m[2][2] * v.z;
    result.m[2][3] = m->m[2][3] * v.z;
    result.m[3][0] = m->m[3][0] * v.w;
    result.m[3][1] = m->m[3][1] * v.w;
    result.m[3][2] = m->m[3][2] * v.w;
    result.m[3][3] = m->m[3][3] * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline sCtmV_FBB8 ctmApplyMtx_FBB8(const sCtmM_FBB8* m, const sCtmV_FBB8& v)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    sCtmV_FBB8 out;
    out.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    out.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    out.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    out.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_FBB8(sCtmM_FBB8* m, const sCtmV_FBB8& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    sCtmM_FBB8 r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    r.m[3][0] = 0.0f;
    r.m[3][1] = 0.0f;
    r.m[3][2] = 0.0f;
    r.m[0][3] = 0.0f;
    r.m[1][3] = 0.0f;
    r.m[2][3] = 0.0f;
    r.m[3][3] = one;
    ctmMulMtx_FBB8(m, m, &r);
}


// PORT: PS2-only VU0 inline asm (a - b).
static inline sCtmV_FBB8 ctmSub_FBB8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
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
    sCtmV_FBB8 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sCtmV_FBB8 ctmAdd_FBB8(const sCtmV_FBB8& a, const sCtmV_FBB8& b)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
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
    sCtmV_FBB8 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sCtmV_FBB8 ctmScale_FBB8(const sCtmV_FBB8& v, float s)
{
#if EE_INLINE_ASM
    sCtmV_FBB8 r;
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
    sCtmV_FBB8 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Keeps a point on a line camera bound object: moves it to its perpendicular projection onto the line.
 *
 * Transforms both end points (+0x2C, +0x38) to world space (translate by position, rotate by pitch about X, roll about
 * Y and heading about Z, scale), then sets @p point = end1 + d x t with d = end2 - end1 and t = dot(@p point - end1, d) /
 * dot(d, d). t is not clamped, so the point can land beyond either end (and a zero-length line divides by zero). Slot 6
 * (limitPoint) of the line bound-object vtable cCTBoundObjLine_vtbl.
 *
 * @param point  the world point to limit; overwritten
 */
// Projects *point onto the line through the transformed points Point[0] and Point[1]
// (transform as in cCTBoundObjLine_worldPoint1).
void cCTBoundObjLine::limitPoint(t4Vector& point)
{
    sCtmM_FBB8 xform(t4mat_Identity_FBB8);
    float one = 1.0f;
    ctmTransMtx_FBB8(&xform, sCtmV_FBB8(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_FBB8(&xform, t4vect_XAxis_FBB8, Pitch);
    ctmRotAxis_FBB8(&xform, t4vect_YAxis_FBB8, Roll);
    ctmRotAxis_FBB8(&xform, t4vect_ZAxis_FBB8, Heading);
    xform = ctmScaleMtx_FBB8(&xform, sCtmV_FBB8(Scale.x, Scale.y, Scale.z, one));
    sCtmV_FBB8 pts[2];
    float w1 = 1.0f;
    pts[0] = ctmApplyMtx_FBB8(&xform, sCtmV_FBB8(Point[0].x, Point[0].y, Point[0].z, w1));
    pts[1] = ctmApplyMtx_FBB8(&xform, sCtmV_FBB8(Point[1].x, Point[1].y, Point[1].z, w1));
    sCtmV_FBB8 lineDir = ctmSub_FBB8(pts[1], pts[0]);
    float lineParam = Vec4Dot(ctmSub_FBB8(point, pts[0]), lineDir) / Vec4Dot(lineDir, lineDir);
    point = ctmAdd_FBB8(pts[0], ctmScale_FBB8(lineDir, lineParam));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTBoundObjLine_worldPoint1);
#ifdef SKIP_ASM
struct sCtmV {
    float x, y, z, w;
    sCtmV() {}
    sCtmV(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

struct sCtmM {
    float m[4][4];
    sCtmM() {}
    sCtmM(const sCtmM& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
    }
    sCtmM& operator=(const sCtmM& s)
    {
        Mat4CopySetReorderVolatile(this, &s);
        return *this;
    }
} __attribute__((aligned(16)));

extern sCtmM t4mat_Identity_2 __asm__("t4mat_Identity");
extern sCtmV t4vect_XAxis_2 __asm__("t4vect_XAxis");
extern sCtmV t4vect_YAxis_2 __asm__("t4vect_YAxis");
extern sCtmV t4vect_ZAxis_2 __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx(sCtmM* dst, const sCtmM* a, const sCtmM* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    sCtmM result;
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
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx(sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline sCtmM ctmScaleMtx(const sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    sCtmM d;
    sCtmM* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    sCtmM d;
    sCtmM* dst = &d;
    sCtmM result;
    result.m[0][0] = m->m[0][0] * v.x;
    result.m[0][1] = m->m[0][1] * v.x;
    result.m[0][2] = m->m[0][2] * v.x;
    result.m[0][3] = m->m[0][3] * v.x;
    result.m[1][0] = m->m[1][0] * v.y;
    result.m[1][1] = m->m[1][1] * v.y;
    result.m[1][2] = m->m[1][2] * v.y;
    result.m[1][3] = m->m[1][3] * v.y;
    result.m[2][0] = m->m[2][0] * v.z;
    result.m[2][1] = m->m[2][1] * v.z;
    result.m[2][2] = m->m[2][2] * v.z;
    result.m[2][3] = m->m[2][3] * v.z;
    result.m[3][0] = m->m[3][0] * v.w;
    result.m[3][1] = m->m[3][1] * v.w;
    result.m[3][2] = m->m[3][2] * v.w;
    result.m[3][3] = m->m[3][3] * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline sCtmV ctmApplyMtx(const sCtmM* m, const sCtmV& v)
{
#if EE_INLINE_ASM
    sCtmV out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    sCtmV out;
    out.x = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    out.y = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    out.z = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    out.w = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis(sCtmM* m, const sCtmV& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    sCtmM r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.m[0][0] = tx * x + c;
    r.m[1][0] = tx * y + sz;
    r.m[2][0] = tx * z - sy;
    r.m[0][1] = ty * x - sz;
    r.m[1][1] = ty * y + c;
    r.m[2][1] = ty * z + sx;
    r.m[0][2] = tz * x + sy;
    r.m[1][2] = tz * y - sx;
    r.m[2][2] = tz * z + c;
    r.m[3][0] = 0.0f;
    r.m[3][1] = 0.0f;
    r.m[3][2] = 0.0f;
    r.m[0][3] = 0.0f;
    r.m[1][3] = 0.0f;
    r.m[2][3] = 0.0f;
    r.m[3][3] = one;
    ctmMulMtx(m, m, &r);
}

/**
 * Returns a line bound object's first end point in world space.
 *
 * Transforms Point[0] (w = 1) by translate(Pos), rotations by Pitch about X, Roll about Y and Heading about Z, and
 * scale(Scale). cChaseCameraController_createChaseAlgorithmBlend uses it with
 * cCTBoundObjLine_worldPoint2 to build the superpipe camera from a line bound object.
 *
 * @return the world-space point, returned by value
 */
// World position of Point[0]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
sCtmV cCTBoundObjLine::worldPoint1()
{
    sCtmM transform(t4mat_Identity_2);
    float one = 1.0f;
    ctmTransMtx(&transform, sCtmV(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis(&transform, t4vect_XAxis_2, Pitch);
    ctmRotAxis(&transform, t4vect_YAxis_2, Roll);
    ctmRotAxis(&transform, t4vect_ZAxis_2, Heading);
    transform = ctmScaleMtx(&transform, sCtmV(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx(&transform, sCtmV(Point[0].x, Point[0].y, Point[0].z, one));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTBoundObjLine_worldPoint2);
#ifdef SKIP_ASM
/**
 * Returns a line bound object's second end point in world space.
 *
 * Same transform as cCTBoundObjLine_worldPoint1, applied to Point[1]. Used by
 * cChaseCameraController_createChaseAlgorithmBlend for the superpipe camera.
 *
 * @return the world-space point, returned by value
 */
// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
// PORT: PS2-only VU0 inline asm (out = m * v).
// World position of Point[1]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
sCtmV cCTBoundObjLine::worldPoint2()
{
    sCtmM transform(t4mat_Identity_2);
    float one = 1.0f;
    ctmTransMtx(&transform, sCtmV(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis(&transform, t4vect_XAxis_2, Pitch);
    ctmRotAxis(&transform, t4vect_YAxis_2, Roll);
    ctmRotAxis(&transform, t4vect_ZAxis_2, Heading);
    transform = ctmScaleMtx(&transform, sCtmV(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx(&transform, sCtmV(Point[1].x, Point[1].y, Point[1].z, one));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTSpline_worldPoint);
#ifdef SKIP_ASM
extern t4Matrix t4mat_Identity_0D20 __asm__("t4mat_Identity");
extern t4Vector t4vect_XAxis_0D20 __asm__("t4vect_XAxis");
extern t4Vector t4vect_YAxis_0D20 __asm__("t4vect_YAxis");
extern t4Vector t4vect_ZAxis_0D20 __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply, dst = a * b).
static inline void ctmMulMtx_0D20(t4MatrixVU* dst, const t4Matrix* a, const t4Matrix* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "lqc2      $vf8, 0x0(%2)\n"
        "lqc2      $vf9, 0x10(%2)\n"
        "lqc2      $vf10, 0x20(%2)\n"
        "lqc2      $vf11, 0x30(%2)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "vmulax.xyzw  ACC, $vf4, $vf9x\n"
        "vmadday.xyzw ACC, $vf5, $vf9y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf9z\n"
        "vmaddw.xyzw  $vf13, $vf7, $vf9w\n"
        "vmulax.xyzw  ACC, $vf4, $vf10x\n"
        "vmadday.xyzw ACC, $vf5, $vf10y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf10z\n"
        "vmaddw.xyzw  $vf14, $vf7, $vf10w\n"
        "vmulax.xyzw  ACC, $vf4, $vf11x\n"
        "vmadday.xyzw ACC, $vf5, $vf11y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf11z\n"
        "vmaddw.xyzw  $vf15, $vf7, $vf11w\n"
        "sqc2      $vf12, 0x0(%0)\n"
        "sqc2      $vf13, 0x10(%0)\n"
        "sqc2      $vf14, 0x20(%0)\n"
        "sqc2      $vf15, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(a), "r"(b)
        : "memory");
#else
    t4MatrixVU result;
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
    *dst = result;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (row 3 of m = m * v).
static inline void ctmTransMtx_0D20(t4MatrixVU* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, %1\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->row[3].x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    m->row[3].y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    m->row[3].z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    m->row[3].w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (scale the rows of m by v: dst.row[i] = m.row[i] * v[i]).
static inline t4MatrixVU ctmScaleMtx_0D20(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf1, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulx.xyzw   $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw   $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw   $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw   $vf11, $vf7, $vf1w\n"
        "sqc2         $vf8, 0x0(%0)\n"
        "sqc2         $vf9, 0x10(%0)\n"
        "sqc2         $vf10, 0x20(%0)\n"
        "sqc2         $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(m), "m"(v)
        : "memory");
    return d;
#else
    t4MatrixVU d;
    t4MatrixVU* dst = &d;
    t4MatrixVU result;
    result.row[0].x = m->row[0].x * v.x;
    result.row[0].y = m->row[0].y * v.x;
    result.row[0].z = m->row[0].z * v.x;
    result.row[0].w = m->row[0].w * v.x;
    result.row[1].x = m->row[1].x * v.y;
    result.row[1].y = m->row[1].y * v.y;
    result.row[1].z = m->row[1].z * v.y;
    result.row[1].w = m->row[1].w * v.y;
    result.row[2].x = m->row[2].x * v.z;
    result.row[2].y = m->row[2].y * v.z;
    result.row[2].z = m->row[2].z * v.z;
    result.row[2].w = m->row[2].w * v.z;
    result.row[3].x = m->row[3].x * v.w;
    result.row[3].y = m->row[3].y * v.w;
    result.row[3].z = m->row[3].z * v.w;
    result.row[3].w = m->row[3].w * v.w;
    *dst = result;
    return d;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (out = m * v).
static inline t4VectorCtor ctmApplyMtx_0D20(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor out;
    __asm__(
        ".set noreorder\n"
        "lqc2         $vf8, %2\n"
        "lqc2         $vf4, 0x0(%1)\n"
        "lqc2         $vf5, 0x10(%1)\n"
        "lqc2         $vf6, 0x20(%1)\n"
        "lqc2         $vf7, 0x30(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, %0\n"
        ".set reorder\n"
        : "=m"(out)
        : "r"(m), "m"(v)
        : "memory");
    return out;
#else
    t4VectorCtor out;
    out.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    out.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    out.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    out.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return out;
#endif /* EE_INLINE_ASM */
}

static inline void ctmRotAxis_0D20(t4MatrixVU* m, const t4Vector& axis, float angle)
{
    float s;
    float c;
    float one = 1.0f;
    fSinCos(&s, &c, angle);
    t4MatrixVU r;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.row[0].x = tx * x + c;
    r.row[1].x = tx * y + sz;
    r.row[2].x = tx * z - sy;
    r.row[0].y = ty * x - sz;
    r.row[1].y = ty * y + c;
    r.row[2].y = ty * z + sx;
    r.row[0].z = tz * x + sy;
    r.row[1].z = tz * y - sx;
    r.row[2].z = tz * z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    ctmMulMtx_0D20(m, m, &r);
}


/**
 * Returns one of a camera spline's four control points in world space.
 *
 * Transforms Point[@p corner] (w = 1) by translate(Pos), rotations by Pitch about X, Roll about Y and Heading about
 * Z, and scale(Scale). cChaseCameraController_createChaseAlgorithmBlend calls it for points 0..3 of a spline action's
 * spline to build a cSplineCamAlgorithm.
 *
 * @param corner  which control point, 0..3 (On Tour i)
 * @return the world-space point, returned by value
 */
// World position of Point[corner]: translate(Pos) * rotations(Pitch, Roll, Heading) * scale(Scale).
t4VectorCtor cCTSpline::worldPoint(int corner)
{
    t4MatrixVU xform(t4mat_Identity_0D20);
    float one = 1.0f;
    ctmTransMtx_0D20(&xform, t4VectorCtor(Pos.x, Pos.y, Pos.z, one));
    ctmRotAxis_0D20(&xform, t4vect_XAxis_0D20, Pitch);
    ctmRotAxis_0D20(&xform, t4vect_YAxis_0D20, Roll);
    ctmRotAxis_0D20(&xform, t4vect_ZAxis_0D20, Heading);
    xform = ctmScaleMtx_0D20(&xform, t4VectorCtor(Scale.x, Scale.y, Scale.z, one));
    return ctmApplyMtx_0D20(&xform, t4VectorCtor(Point[corner], one));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camaction);
#ifdef SKIP_ASM
extern "C" int get_uint(void* reader, void* dst);
// PORT: the game's tagged allocator, bound as a placement operator new.



// PORT: raw vtable stores stand in for the real virtual classes (vptr at 0x4, after `type`).
// Classes with their own vtable set `type` in their own ctor, after the derived vptr store.
struct sCTActA {
    int type;           // 0x00
    void** vtable;      // 0x04
    sCTActA()
    {
        vtable = cCTAction_vtbl;
    }
    sCTActA(int t)
    {
        vtable = cCTAction_vtbl;
        type = t;
    }
};

struct sCTActSwitchA : sCTActA {
    int target;         // 0x08
    float blend;        // 0x0C
    sCTActSwitchA() : sCTActA(0)
    {
        target = 0;
        blend = 1.0f;
    }
};

struct sCTActBoundedA : sCTActA {
    int f08;            // 0x08
    float blend;        // 0x0C
    float f10;          // 0x10
    float f14;          // 0x14
    float f18;          // 0x18
    float f1C;          // 0x1C
    int f20;            // 0x20
    int f24;            // 0x24
    t3Vector f28;    // 0x28
    sCTActBoundedA() : sCTActA()
    {
        vtable = cCTActionBoundedCam_vtbl;
        type = 1;
        f08 = 0;
        blend = 1.0f;
        f14 = 0.5235988f;
        f10 = 400.0f;
        f1C = 25.0f;
        f18 = 70.0f;
        f24 = 0;
        f28 = t3vect_Zero;
        f20 = 0;
    }
};

struct sCTActSplineA : sCTActA {
    int f08;            // 0x08
    float blend;        // 0x0C
    float f10;          // 0x10
    int f14;            // 0x14
    float f18;          // 0x18
    int f1C;            // 0x1C
    sCTActSplineA() : sCTActA()
    {
        vtable = cCTActionSpline_vtbl;
        type = 2;
        f08 = 0;
        blend = 1.0f;
        f10 = 0.5235988f;
        f14 = 0;
        f18 = 4.0f;
        f1C = 0;
    }
};

struct sCTActNoneA : sCTActA {
    sCTActNoneA() : sCTActA(3) {}
};

#if !RETAIL_VTABLES
// The host constructors of the actions, with the defaults get_camaction's inline construction (the views above)
// stores, in the same order. "Camera Action None" is a bare cCTAction of Type eCTActionNone.
cCTAction::cCTAction()
{
}

cCTAction::cCTAction(eCTActionType type) : Type(type)
{
}

// cCTActionSwitchCam overrides nothing: retail keeps cCTAction_vtbl, and the host's vtable holds the same function.
cCTActionSwitchCam::cCTActionSwitchCam() : cCTAction(eCTActionSwitchCam)
{
    SwitchType = eCTSwitchMid;
    BlendTime = 1.0f;
}

cCTActionBoundedCam::cCTActionBoundedCam()
{
    Type = eCTActionBoundedCam;
    BoundObj = 0;
    BlendTime = 1.0f;
    FieldOfView = 0.5235988f;
    IdealDist = 400.0f;
    PitchOffset = 25.0f;
    HeightOffset = 70.0f;
    TargetType = eCTTargetRider;
    TargetPoint = t3vect_Zero;
    LeadDistance = 0.0f;
}

cCTActionSpline::cCTActionSpline()
{
    Type = eCTActionSpline;
    Spline = 0;
    BlendTime = 1.0f;
    FieldOfView = 0.5235988f;
    LeadDistance = 0.0f;
    Time = 4.0f;
    HeightOffset = 0.0f;
}
#endif /* !RETAIL_VTABLES */

/**
 * Reads a camera trigger action of any type from a trigger stream and allocates it.
 *
 * Reads the type word, constructs the matching action and reads its data: 0 "Camera Switch Action",
 * 1 "Camera Bound Action", 2 "Camera Spline Action", 3 "Camera Action None". An unknown type leaves
 * @p out unwritten.
 *
 * @param reader  pointer to the stream's read cursor, advanced past what is read
 * @param out     receives the new action
 * @return the number of bytes read
 */
extern "C" int get_camaction(void* reader, void** out)
{
    int type;
    int n = get_uint(reader, &type);
#if RETAIL_VTABLES
    switch (type) {
    case eCTActionSwitchCam: {
        sCTActSwitchA* action = new ("Camera Switch Action", 0, 0) sCTActSwitchA;
        int bytesRead = get_cCTActionSwitchCam(reader, (cCTActionSwitchCam*)action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionBoundedCam: {
        sCTActBoundedA* action = new ("Camera Bound Action", 0, 0) sCTActBoundedA;
        int bytesRead = get_cCTActionBoundedCam(reader, (cCTActionBoundedCam*)action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionSpline: {
        sCTActSplineA* action = new ("Camera Spline Action", 0, 0) sCTActSplineA;
        int bytesRead = get_cCTActionSpline(reader, (cCTActionSpline*)action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionNone: {
        sCTActNoneA* action = new ("Camera Action None", 0, 0) sCTActNoneA;
        int bytesRead = get_cCTActionNone(reader, (int*)action);
        *out = action;
        n += bytesRead;
        break;
    }
    }
#else
    switch (type) {
    case eCTActionSwitchCam: {
        cCTActionSwitchCam* action = new ("Camera Switch Action", 0, 0) cCTActionSwitchCam;
        int bytesRead = get_cCTActionSwitchCam(reader, action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionBoundedCam: {
        cCTActionBoundedCam* action = new ("Camera Bound Action", 0, 0) cCTActionBoundedCam;
        int bytesRead = get_cCTActionBoundedCam(reader, action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionSpline: {
        cCTActionSpline* action = new ("Camera Spline Action", 0, 0) cCTActionSpline;
        int bytesRead = get_cCTActionSpline(reader, action);
        *out = action;
        n += bytesRead;
        break;
    }
    case eCTActionNone: {
        cCTAction* action = new ("Camera Action None", 0, 0) cCTAction(eCTActionNone);
        int bytesRead = get_cCTActionNone(reader, &action->Type);
        *out = action;
        n += bytesRead;
        break;
    }
    }
#endif /* RETAIL_VTABLES */
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionBoundedCam);
#ifdef SKIP_ASM
extern "C" int get_float(void* reader, void* dst);

/**
 * Reads a bounded-camera action's data from a trigger stream.
 *
 * Sets the action type to 1, then reads six floats into +0x0C to +0x20, a uint into +0x24 and a vector
 * into +0x28.
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the bounded-camera action to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTActionBoundedCam(void* reader, cCTActionBoundedCam* obj)
{
    int n;
    obj->Type = 1;
    n = get_float(reader, &obj->BlendTime);
    n += get_float(reader, &obj->IdealDist);
    n += get_float(reader, &obj->FieldOfView);
    n += get_float(reader, &obj->HeightOffset);
    n += get_float(reader, &obj->PitchOffset);
    n += get_float(reader, &obj->LeadDistance);
    n += get_uint(reader, &obj->TargetType);
    n += get_t3Vector(reader, &obj->TargetPoint);
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionSwitchCam);
#ifdef SKIP_ASM
/**
 * Reads a switch-camera action's data from a trigger stream.
 *
 * Sets the action type to 0, then reads a float into +0x0C and a uint into +0x08 (the fields the factory
 * constructor sets to 1.0 and 0).
 *
 * @param reader  pointer to the stream's read cursor
 * @param dst     the switch-camera action to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTActionSwitchCam(void* reader, cCTActionSwitchCam* dst)
{
    dst->Type = 0;
    int n = get_float(reader, &dst->BlendTime);
    return n + get_uint(reader, &dst->SwitchType);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionSpline);
#ifdef SKIP_ASM
/**
 * Reads a spline-camera action's data from a trigger stream.
 *
 * Sets the action type to 2, then reads five floats into +0x0C to +0x1C.
 *
 * @param reader  pointer to the stream's read cursor
 * @param dst     the spline action to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTActionSpline(void* reader, cCTActionSpline* dst)
{
    dst->Type = 2;
    int n = get_float(reader, &dst->BlendTime);
    n += get_float(reader, &dst->FieldOfView);
    n += get_float(reader, &dst->LeadDistance);
    n += get_float(reader, &dst->Time);
    return n + get_float(reader, &dst->HeightOffset);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTActionNone__FPvPi);
#ifdef SKIP_ASM
/**
 * Fills in a no-op camera action, which has no stream data.
 *
 * Sets the action type to 3 and reads nothing.
 *
 * @param reader   the stream's read cursor, not touched
 * @param outType  the action's type field, set to 3
 * @return 0, the number of bytes read
 */
int get_cCTActionNone(void* reader, int* outType)
{
    *outType = 3;
    return 0;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camboundobj);
#ifdef SKIP_ASM
// PORT: the game's tagged allocator, bound as a placement operator new.

struct sCTVec3G {
    float x, y, z;
    sCTVec3G() {}
    sCTVec3G(float a, float b, float c) : x(a), y(b), z(c) {}
};

extern sCTVec3G t3vect_Zero_view __asm__("t3vect_Zero");     // zero vector

// PORT: raw vtable stores stand in for the real virtual classes: the base ctor stores the
// cCTObject vtable first and the derived class's vtable last, where g++ 2.95 sets the
// derived vptr (after the base ctor, before the derived class's members are constructed).
struct sCTBoundObjG {
    sCTVec3G center;    // 0x00
    int f0C;            // 0x0C
    int f10;            // 0x10
    int f14;            // 0x14
    sCTVec3G size;      // 0x18
    void** vtable;      // 0x24
    sCTBoundObjG(const sCTVec3G& s, void** vt)
    {
        vtable = cCTObject_vtbl;
        center = t3vect_Zero_view;
        f0C = 0;
        f10 = 0;
        f14 = 0;
        size = s;
        vtable = vt;
    }
};

struct sCTBoundEllG : sCTBoundObjG {
    int type;           // 0x28
    sCTBoundEllG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjEllipse_vtbl) { type = 0; }
};

struct sCTBoundBoxG : sCTBoundObjG {
    int type;           // 0x28
    sCTBoundBoxG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjBox_vtbl) { type = 1; }
};

struct sCTBoundLineG : sCTBoundObjG {
    int type;           // 0x28
    sCTVec3G pts[2];    // 0x2C
    sCTBoundLineG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjLine_vtbl)
    {
        type = 2;
        pts[0] = t3vect_Zero_view;
        pts[1] = t3vect_Zero_view;
    }
};

struct sCTBoundPointG : sCTBoundObjG {
    int type;           // 0x28
    sCTBoundPointG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTBoundObjPoint_vtbl) { type = 3; }
};


// The point bound object: a cCTBoundObj with no members of its own (named as the reader's symbol spells it,
// get_cCTBoundObjPoint__FPvP14sBoundObjPoint).
struct sBoundObjPoint : cCTBoundObjPoint {
};

#if !RETAIL_VTABLES
// The host constructors of the bound objects, with the defaults the views above store, in the same order: the
// cCTObject part (position and angles 0, scale 1), then the kind.
cCTObject::cCTObject()
{
    Pos = t3vect_Zero;
    Heading = 0.0f;
    Pitch = 0.0f;
    Roll = 0.0f;
    Scale.x = 1.0f;
    Scale.y = 1.0f;
    Scale.z = 1.0f;
}

cCTBoundObjEllipse::cCTBoundObjEllipse()
{
    Type = eCTBoundObjEllipse;
}

cCTBoundObjBox::cCTBoundObjBox()
{
    Type = eCTBoundObjBox;
}

cCTBoundObjPoint::cCTBoundObjPoint()
{
    Type = eCTBoundObjPoint;
}
#endif /* !RETAIL_VTABLES */


/**
 * Reads a camera bounding object of any type from a trigger stream and allocates it.
 *
 * Reads the type word, constructs the matching shape (scale 1, position zero) and reads its data:
 * 0 "Camera Ellipse BoundObj", 1 "Camera Box BoundObj", 2 "Camera Line BoundObj", 3 "Camera Point
 * BoundObj". An unknown type leaves @p out unwritten.
 *
 * @param reader  pointer to the stream's read cursor, advanced past what is read
 * @param out     receives the new bounding object
 * @return the number of bytes read
 */
extern "C" int get_camboundobj(void* reader, void** out)
{
    int type;
    int n = get_uint(reader, &type);
    switch (type) {
    case eCTBoundObjEllipse: {
#if RETAIL_VTABLES
        sCTBoundEllG* boundObj = new ("Camera Ellipse BoundObj", 0, 0) sCTBoundEllG;
        int bytesRead = get_cCTBoundObjEllipse(reader, (cCTBoundObjEllipse*)boundObj);
#else
        cCTBoundObjEllipse* boundObj = new ("Camera Ellipse BoundObj", 0, 0) cCTBoundObjEllipse;
        int bytesRead = get_cCTBoundObjEllipse(reader, boundObj);
#endif /* RETAIL_VTABLES */
        *out = boundObj;
        n += bytesRead;
        break;
    }
    case eCTBoundObjBox: {
#if RETAIL_VTABLES
        sCTBoundBoxG* boundObj = new ("Camera Box BoundObj", 0, 0) sCTBoundBoxG;
        int bytesRead = get_cCTBoundObjBox(reader, (cCTBoundObj*)boundObj);
#else
        cCTBoundObjBox* boundObj = new ("Camera Box BoundObj", 0, 0) cCTBoundObjBox;
        int bytesRead = get_cCTBoundObjBox(reader, boundObj);
#endif /* RETAIL_VTABLES */
        *out = boundObj;
        n += bytesRead;
        break;
    }
    case eCTBoundObjLine: {
#if RETAIL_VTABLES
        sCTBoundLineG* boundObj = new ("Camera Line BoundObj", 0, 0) sCTBoundLineG;
        int bytesRead = get_cCTBoundObjLine(reader, (cCTBoundObjLine*)boundObj);
#else
        cCTBoundObjLine* boundObj = new ("Camera Line BoundObj", 0, 0) cCTBoundObjLine;
        int bytesRead = get_cCTBoundObjLine(reader, boundObj);
#endif /* RETAIL_VTABLES */
        *out = boundObj;
        n += bytesRead;
        break;
    }
    case eCTBoundObjPoint: {
#if RETAIL_VTABLES
        sCTBoundPointG* boundObj = new ("Camera Point BoundObj", 0, 0) sCTBoundPointG;
        int bytesRead = get_cCTBoundObjPoint(reader, (sBoundObjPoint*)boundObj);
#else
        sBoundObjPoint* boundObj = new ("Camera Point BoundObj", 0, 0) sBoundObjPoint;
        int bytesRead = get_cCTBoundObjPoint(reader, boundObj);
#endif /* RETAIL_VTABLES */
        *out = boundObj;
        n += bytesRead;
        break;
    }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjEllipse);
#ifdef SKIP_ASM
/**
 * Reads an ellipse bounding object's data from a trigger stream.
 *
 * Sets the shape type to 0, then reads through the object's cCTObject accessors: position and scale
 * vectors, then heading, pitch and roll.
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the ellipse to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTBoundObjEllipse(void* reader, cCTBoundObjEllipse* obj)
{
    int n;
    obj->Type = 0;
    n = get_t3Vector(reader, obj->pos());
    n += get_t3Vector(reader, obj->scale());
    n += get_float(reader, obj->heading());
    n += get_float(reader, obj->pitch());
    n += get_float(reader, obj->roll());
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjBox);
#ifdef SKIP_ASM
/**
 * Reads a box bounding object's data from a trigger stream.
 *
 * Sets the shape type to 1, then reads through the object's cCTObject accessors: position and scale vectors,
 * then heading, pitch and roll.
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the box to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTBoundObjBox(void* reader, cCTBoundObj* obj)
{
    int n;
    obj->Type = 1;
    n = get_t3Vector(reader, obj->pos());
    n += get_t3Vector(reader, obj->scale());
    n += get_float(reader, obj->heading());
    n += get_float(reader, obj->pitch());
    n += get_float(reader, obj->roll());
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjLine);
#ifdef SKIP_ASM
/**
 * Reads a line bounding object's data from a trigger stream.
 *
 * Sets the shape type to 2, reads position, scale, heading, pitch and roll like the other shapes, then the
 * line's two end points (Point[0] and Point[1]).
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the line to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTBoundObjLine(void* reader, cCTBoundObjLine* obj)
{
    int n;
    obj->Type = 2;
    n = get_t3Vector(reader, obj->pos());
    n += get_t3Vector(reader, obj->scale());
    n += get_float(reader, obj->heading());
    n += get_float(reader, obj->pitch());
    n += get_float(reader, obj->roll());
    n += get_t3Vector(reader, &obj->Point[0]);
    n += get_t3Vector(reader, &obj->Point[1]);
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTBoundObjPoint__FPvP14sBoundObjPoint);
#ifdef SKIP_ASM
/**
 * Reads a point bounding object's data from a trigger stream: sets its shape type to 3 and reads its
 * position.
 *
 * The position vector is read through the object's first virtual accessor (cCTObject pos), the one the
 * other shapes read their position through. The first parameter is the stream cursor, not a this pointer.
 *
 * @param self  pointer to the stream's read cursor (On Tour char** src)
 * @param obj  the point to fill
 * @return the number of bytes read (get_t3Vector's count)
 */
int get_cCTBoundObjPoint(void* self, sBoundObjPoint* obj)
{
    obj->Type = 3;
    t3Vector* result = obj->pos();
    return get_t3Vector(self, result);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camspline);
#ifdef SKIP_ASM
struct sCTSplineG : sCTBoundObjG {
    sCTVec3G pts[4];    // 0x28
    sCTSplineG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTObject_vtbl)
    {
        pts[0] = t3vect_Zero_view;
        pts[1] = t3vect_Zero_view;
        pts[2] = t3vect_Zero_view;
        pts[3] = t3vect_Zero_view;
    }
};

#if !RETAIL_VTABLES
// The host constructor (sCTSplineG's defaults). cCTSpline overrides nothing: retail keeps cCTObject_vtbl, and the
// host's vtable holds the same functions.
cCTSpline::cCTSpline()
{
    Point[0] = t3vect_Zero;
    Point[1] = t3vect_Zero;
    Point[2] = t3vect_Zero;
    Point[3] = t3vect_Zero;
}
#endif /* !RETAIL_VTABLES */

/**
 * Allocates a camera trigger spline and reads its data from a trigger stream.
 *
 * Constructs a "Camera Trigger Spline" (scale 1, position and control points zero; it keeps the cCTBoundObj
 * vtable cCTObject_vtbl), reads position, scale, heading, pitch and roll like the bounding shapes, then the four
 * control-point vectors Point[0..3]. readAction calls it for a spline action.
 *
 * @param reader  pointer to the stream's read cursor, advanced past what is read
 * @param out  receives the new spline (On Tour cCTSpline*&)
 * @return the number of bytes read
 */
extern "C" int get_camspline(void* reader, cCTSpline** out)
{
    int n;
#if RETAIL_VTABLES
    *out = (cCTSpline*)new ("Camera Trigger Spline", 0, 0) sCTSplineG;
#else
    *out = new ("Camera Trigger Spline", 0, 0) cCTSpline;     // overrides nothing (see cCTSpline::cCTSpline)
#endif /* RETAIL_VTABLES */
    n = get_t3Vector(reader, (*out)->pos());
    n += get_t3Vector(reader, (*out)->scale());
    n += get_float(reader, (*out)->heading());
    n += get_float(reader, (*out)->pitch());
    n += get_float(reader, (*out)->roll());
    n += get_t3Vector(reader, &(*out)->Point[0]);
    n += get_t3Vector(reader, &(*out)->Point[1]);
    n += get_t3Vector(reader, &(*out)->Point[2]);
    n += get_t3Vector(reader, &(*out)->Point[3]);
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTVolume_getBoundaryPointClosestTo);
#ifdef SKIP_ASM
static inline t4Vector Center_171FA8(const tBoundBox& b)
{
    return Vec4Scale(Vec4Add(b.MinPoint, b.MaxPoint), 0.5f);
}

/**
 * Returns the point where the ray from a trigger volume's centre through @p pos leaves the volume, found by bisection.
 *
 * Gets the volume's bounding box (boundBox, virtual slot 6) and starts from the box centre. While the volume still
 * contains the test point (containsPoint, slot 7) it moves the
 * test point out along centre-to-@p pos at 2, 4, 8, ... times that offset, remembering the last point that was inside.
 * It then halves the inside/outside bracket (int)logf(length / @p step) + 1 times and returns the outside end.
 * When @p pos is already outside, the bracket is simply the centre and @p pos.
 *
 * It fills slot 8 of the cCTVolume vtable cCTVolume_vtbl and of both concrete volume vtables (ellipse cCTVolumeEllipse_vtbl, box
 * cCTVolumeBox_vtbl). Likely bug: logf is the natural logarithm, so the step count is ln(length / step) + 1 rather
 * than log2, and the final bracket can stay wider than @p step.
 *
 * @param pos  the world point to project onto the boundary
 * @param step  the wanted accuracy in cm (On Tour tolerance_cm)
 * @return the boundary point (the last tested point outside the volume), returned by value
 */
t4Vector cCTVolume::getBoundaryPointClosestTo(const t4Vector& pos, float step)
{
    t4Vector center = Center_171FA8(boundBox());
    t4Vector dir = Vec4Sub(pos, center);
    t4Vector outsidePos = pos;
    t4Vector lastInsidePos = center;
    float k = 2.0f;
    while (containsPoint(outsidePos)) {
        lastInsidePos = outsidePos;
        t4Vector off = Vec4Scale(dir, k);
        outsidePos = Vec4Add(center, off);
        k += k;
    }
    float len = Vec4Length(Vec4Sub(outsidePos, lastInsidePos));
    int n = (int)logf(len / step) + 1;
    for (int i = 0; i < n; i++) {
        t4Vector testPos = Vec4Scale(Vec4Add(outsidePos, lastInsidePos), 0.5f);
        if (containsPoint(testPos)) {
            lastInsidePos = testPos;
        } else {
            outsidePos = testPos;
        }
    }
    return outsidePos;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTVolumeEllipse_boundBox);
#ifdef SKIP_ASM
struct sCTVec3K2 {
    float x, y, z;
    sCTVec3K2() {}
    sCTVec3K2(float a, float b, float c) : x(a), y(b), z(c) {}
};

static inline sCTVec3K2 operator-(const sCTVec3K2& a, float s)
{
    return sCTVec3K2(a.x - s, a.y - s, a.z - s);
}

static inline sCTVec3K2 operator+(const sCTVec3K2& a, float s)
{
    return sCTVec3K2(a.x + s, a.y + s, a.z + s);
}

struct sCTVec4K2 {
    float x, y, z, w;
    sCTVec4K2() {}
    sCTVec4K2(const sCTVec3K2& v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
} __attribute__((aligned(16)));

struct sCTBoxK2 {
    sCTVec4K2 min;
    sCTVec4K2 max;
    sCTBoxK2(const sCTVec4K2& a, const sCTVec4K2& b) : min(a), max(b) {}
};

/**
 * Returns the bounding box of an ellipse trigger volume: its position plus or minus its largest scale component.
 *
 * The box is Pos (+0x0) - m and Pos + m, both with w = 1, where m = GetMaxElement (the largest of the three scale
 * components at +0x18). This encloses the ellipsoid whatever its rotation. Slot 6 of the ellipse volume vtable
 * cCTVolumeEllipse_vtbl.
 *
 * @param obj  the ellipse volume (this)
 * @return the bounding box (min, max), returned by value
 */
#if RETAIL_VTABLES
// Bounding box of a trigger volume: centre +- the largest half-extent.
extern "C" sCTBoxK2 cCTVolumeEllipse_boundBox(cCTVolumeEllipse* obj)
{
    float maxDist = GetMaxElement((float*)(&obj->Scale));
    sCTVec3K2 rv(maxDist, maxDist, maxDist);
    const sCTVec3K2& center = *(sCTVec3K2*)obj;
    return sCTBoxK2(sCTVec4K2(center - maxDist, 1.0f), sCTVec4K2(center + maxDist, 1.0f));
}
#else
/**
 * Returns the volume's bounding box: the centre (Pos) -/+ the largest element of the scale on each axis, w = 1.
 *
 * @return the bounding box (min, max)
 */
tBoundBox cCTVolumeEllipse::boundBox()
{
    float maxDist = GetMaxElement(&Scale.x);
    tBoundBox box;
    box.MinPoint.x = Pos.x - maxDist;
    box.MinPoint.y = Pos.y - maxDist;
    box.MinPoint.z = Pos.z - maxDist;
    box.MinPoint.w = 1.0f;
    box.MaxPoint.x = Pos.x + maxDist;
    box.MaxPoint.y = Pos.y + maxDist;
    box.MaxPoint.z = Pos.z + maxDist;
    box.MaxPoint.w = 1.0f;
    return box;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTVolumeEllipse_containsPoint);
#ifdef SKIP_ASM
// EA's vector and matrix classes have constructors, and t4Matrix copies through VU0; ours are plain structs. These
// local stand-ins add them back (the code below builds, negates and copies them by value).
struct t3VectorXYZ : t3Vector {
    t3VectorXYZ() {}
    t3VectorXYZ(float ax, float ay, float az) { x = ax; y = ay; z = az; }
};

struct t4VectorXYZW : t4Vector {
    t4VectorXYZW() {}
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    t4VectorXYZW(const t3Vector& v, float aw) { x = v.x; y = v.y; z = v.z; w = aw; }
};

struct t4MatrixVU0 : t4Matrix {
    t4MatrixVU0() {}
    t4MatrixVU0(const t4Matrix& o) { Mat4CopySetReorderVolatile(this, &o); }
    t4MatrixVU0(const t4MatrixVU0& o) { Mat4CopySetReorderVolatile(this, &o); }
    t4MatrixVU0& operator=(const t4MatrixVU0& o) { Mat4CopySetReorderVolatile(this, &o); return *this; }
};


// PORT: PS2-only VU0 inline asm (scale the rows of m by s.x, s.y, s.z, s.w).
static inline t4MatrixVU0 vu0ScaleMtx_172278(const t4Matrix& m, const t4Vector& s)
{
#if EE_INLINE_ASM
    t4MatrixVU0 r;
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf1, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulx.xyzw $vf8, $vf4, $vf1x\n"
        "vmuly.xyzw $vf9, $vf5, $vf1y\n"
        "vmulz.xyzw $vf10, $vf6, $vf1z\n"
        "vmulw.xyzw $vf11, $vf7, $vf1w\n"
        "sqc2      $vf8, 0x0(%0)\n"
        "sqc2      $vf9, 0x10(%0)\n"
        "sqc2      $vf10, 0x20(%0)\n"
        "sqc2      $vf11, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(&r), "r"(&m), "m"(s)
        : "memory");
    return r;
#else
    t4MatrixVU0 r;
    t4MatrixVU0 result;
    result.row[0].x = m.row[0].x * s.x;
    result.row[0].y = m.row[0].y * s.x;
    result.row[0].z = m.row[0].z * s.x;
    result.row[0].w = m.row[0].w * s.x;
    result.row[1].x = m.row[1].x * s.y;
    result.row[1].y = m.row[1].y * s.y;
    result.row[1].z = m.row[1].z * s.y;
    result.row[1].w = m.row[1].w * s.y;
    result.row[2].x = m.row[2].x * s.z;
    result.row[2].y = m.row[2].y * s.z;
    result.row[2].z = m.row[2].z * s.z;
    result.row[2].w = m.row[2].w * s.z;
    result.row[3].x = m.row[3].x * s.w;
    result.row[3].y = m.row[3].y * s.w;
    result.row[3].z = m.row[3].z * s.w;
    result.row[3].w = m.row[3].w * s.w;
    r = result;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline void SinCos_172278(float* s, float* c, float angle)
{
    fSinCos(s, c, angle);
}

static inline void RotAxis_172278(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4MatrixVU0 r;
    float s;
    float c;
    float one = 1.0f;
    SinCos_172278(&s, &c, angle);
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    r.row[0].x = tx * x + c;
    r.row[1].x = tx * y + sz;
    r.row[2].x = tx * z - sy;
    r.row[0].y = ty * x - sz;
    r.row[1].y = ty * y + c;
    r.row[2].y = ty * z + sx;
    r.row[0].z = tz * x + sy;
    r.row[1].z = tz * y - sx;
    r.row[2].z = tz * z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    Mat4MulSetReorderVolatile(m, m, &r);
}

/**
 * Tells whether a world point lies inside an ellipse (ellipsoid) trigger volume.
 *
 * Builds the inverse of the volume's transform: t4mat_Identity scaled by 1 / Scale, rotated about t4vect_ZAxis by
 * -Heading, about t4vect_YAxis by -Roll and about t4vect_XAxis by -Pitch, then translated by -Pos. The point mapped
 * into that unit-sphere space is inside when x*x + y*y + z*z <= 1. Slot 7 of the ellipse volume vtable
 * cCTVolumeEllipse_vtbl.
 *
 * @param point  the world point to test
 * @return true when the point is inside (or on) the ellipsoid, else false
 */
// Ellipsoid volume test: is p inside the unit sphere after the inverse transform?
bool cCTVolumeEllipse::containsPoint(const t4Vector& point)
{
    t4MatrixVU0 toLocal(t4mat_Identity);
    float one = 1.0f;
    toLocal = vu0ScaleMtx_172278(toLocal,
                                 t4VectorXYZW(one / Scale.x, one / Scale.y, one / Scale.z, one));
    RotAxis_172278(&toLocal, t4vect_ZAxis, -Heading);
    RotAxis_172278(&toLocal, t4vect_YAxis, -Roll);
    RotAxis_172278(&toLocal, t4vect_XAxis, -Pitch);
    Mat4TranslateLocalSetReorderVolatile(&toLocal, t4VectorXYZW(-Pos, one));
    t4Vector localPt = Mat4MulVecSetReorderVolatile(toLocal, point);
    return localPt.x * localPt.x + localPt.y * localPt.y + localPt.z * localPt.z <= one;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTVolumeBox_boundBox);
#ifdef SKIP_ASM
struct sCTVec3K2b {
    float x, y, z;
    sCTVec3K2b() {}
    sCTVec3K2b(float a, float b, float c) : x(a), y(b), z(c) {}
};

static inline sCTVec3K2b operator-(const sCTVec3K2b& a, float s)
{
    return sCTVec3K2b(a.x - s, a.y - s, a.z - s);
}

static inline sCTVec3K2b operator+(const sCTVec3K2b& a, float s)
{
    return sCTVec3K2b(a.x + s, a.y + s, a.z + s);
}

struct sCTVec4K2b {
    float x, y, z, w;
    sCTVec4K2b() {}
    sCTVec4K2b(const sCTVec3K2b& v, float w_) : x(v.x), y(v.y), z(v.z), w(w_) {}
} __attribute__((aligned(16)));

struct sCTBoxK2b {
    sCTVec4K2b min;
    sCTVec4K2b max;
    sCTBoxK2b(const sCTVec4K2b& a, const sCTVec4K2b& b) : min(a), max(b) {}
};

/**
 * Returns the bounding box of a box trigger volume: its position plus or minus its largest scale component.
 *
 * The same body as the ellipse version (cCTVolumeEllipse_boundBox): Pos (+0x0) -/+ GetMaxElement of the scale (+0x18), w = 1. Slot
 * 6 of the box volume vtable cCTVolumeBox_vtbl. For a box turned by its heading or pitch the corners reach up to sqrt(3) times
 * further than the largest half-extent, so such a box is not fully enclosed (likely bug).
 *
 * @param obj  the box volume (this)
 * @return the bounding box (min, max), returned by value
 */
#if RETAIL_VTABLES
// Bounding box of a trigger volume: centre +- the largest half-extent.
extern "C" sCTBoxK2b cCTVolumeBox_boundBox(cCTVolume* obj)
{
    float maxDist = GetMaxElement((float*)(&obj->Scale));
    sCTVec3K2b rv(maxDist, maxDist, maxDist);
    const sCTVec3K2b& center = *(sCTVec3K2b*)obj;
    return sCTBoxK2b(sCTVec4K2b(center - maxDist, 1.0f), sCTVec4K2b(center + maxDist, 1.0f));
}
#else
/**
 * Returns the volume's bounding box: the centre (Pos) -/+ the largest element of the scale on each axis, w = 1.
 *
 * @return the bounding box (min, max)
 */
tBoundBox cCTVolumeBox::boundBox()
{
    float maxDist = GetMaxElement(&Scale.x);
    tBoundBox box;
    box.MinPoint.x = Pos.x - maxDist;
    box.MinPoint.y = Pos.y - maxDist;
    box.MinPoint.z = Pos.z - maxDist;
    box.MinPoint.w = 1.0f;
    box.MaxPoint.x = Pos.x + maxDist;
    box.MaxPoint.y = Pos.y + maxDist;
    box.MaxPoint.z = Pos.z + maxDist;
    box.MaxPoint.w = 1.0f;
    return box;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", cCTVolumeBox_containsPoint);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"







struct sVec3_28F8 {
    float x, y, z;
    sVec3_28F8() {}
    sVec3_28F8(float a, float b, float c) : x(a), y(b), z(c) {}
};

struct sVec4_28F8 : t4Vector
{
    sVec4_28F8() {}
    sVec4_28F8(const float& ax, const float& ay, const float& az, const float& aw) { x = ax; y = ay; z = az; w = aw; }
    sVec4_28F8(const sVec3_28F8& v, const float& aw) { x = v.x; y = v.y; z = v.z; w = aw; }
} __attribute__((aligned(16)));

struct sMtx_28F8;

// PORT: PS2-only VU0 inline asm (4x4 matrix multiply in place, d = b * d).
static inline void vu0MulMatEq_28F8(sMtx_28F8* d, const sMtx_28F8* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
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
        : "r"(d), "r"(b)
        : "memory");
#else
    Mat4MulVolatile(d, d, b); // d = b * d; sMtx_28F8 is still incomplete here
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix copy through VU0 registers).
static inline void vu0Copy_28F8(sMtx_28F8* d, const sMtx_28F8* s)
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
    __builtin_memcpy(d, s, sizeof(t4Matrix)); // the asm copies four quadwords
#endif /* EE_INLINE_ASM */
}

struct sMtx_28F8 {
    float m[4][4];
    sMtx_28F8() {}
    sMtx_28F8(const sMtx_28F8& o) { vu0Copy_28F8(this, &o); }
    sMtx_28F8& operator=(const sMtx_28F8& o)
    {
        vu0Copy_28F8(this, &o);
        return *this;
    }
    sMtx_28F8& operator*=(const sMtx_28F8& b)
    {
        vu0MulMatEq_28F8(this, &b);
        return *this;
    }
} __attribute__((aligned(16)));

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector into the last matrix row).
static inline void vu0MulVecRow3_28F8(sMtx_28F8* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, %1\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, 0x30(%0)\n"
        :
        : "r"(m), "m"(v)
        : "memory");
#else
    m->m[3][0] = m->m[0][0] * v.x + m->m[1][0] * v.y + m->m[2][0] * v.z + m->m[3][0] * v.w;
    m->m[3][1] = m->m[0][1] * v.x + m->m[1][1] * v.y + m->m[2][1] * v.z + m->m[3][1] * v.w;
    m->m[3][2] = m->m[0][2] * v.x + m->m[1][2] * v.y + m->m[2][2] * v.z + m->m[3][2] * v.w;
    m->m[3][3] = m->m[0][3] * v.x + m->m[1][3] * v.y + m->m[2][3] * v.z + m->m[3][3] * v.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4x4 matrix times vector, vector loaded first).
static inline t4Vector vu0MulVec2_28F8(const sMtx_28F8* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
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

// Multiply by a rotation of `angle` about the unit axis `a` (Rodrigues).
#define ROT_28F8(R, a, angle) \
    { \
        const float* ax = a; \
        float s, c; \
        fSinCos(&s, &c, angle); \
        float t = 1.0f - c; \
        float x = ax[0]; \
        float y = ax[1]; \
        float z = ax[2]; \
        float tx = t * x; \
        float ty = t * y; \
        float tz = t * z; \
        float sx = s * x; \
        float sy = s * y; \
        float sz = s * z; \
        R.m[0][0] = tx * x + c; \
        R.m[1][0] = tx * y + sz; \
        R.m[2][0] = tx * z - sy; \
        R.m[0][1] = ty * x - sz; \
        R.m[1][1] = ty * y + c; \
        R.m[2][1] = ty * z + sx; \
        R.m[0][2] = tz * x + sy; \
        R.m[1][2] = tz * y - sx; \
        R.m[2][2] = tz * z + c; \
        R.m[3][0] = 0.0f; \
        R.m[3][1] = 0.0f; \
        R.m[3][2] = 0.0f; \
        R.m[0][3] = 0.0f; \
        R.m[1][3] = 0.0f; \
        R.m[2][3] = 0.0f; \
        R.m[3][3] = 1.0f; \
    }

extern int cCTVolumeBox_containsPoint_initFlag;              // guard of the static axis table below
extern t4Vector D_004C5480[3];      // static local: the three box axes

/**
 * Tells whether a world point lies inside a box trigger volume.
 *
 * Starts from t4mat_Identity, multiplies in a rotation about t4vect_XAxis by -Pitch and one about t4vect_ZAxis by
 * -Heading, then a translation by -Pos, and maps @p pt into the box's space (w forced to 1). The point is inside when,
 * on each of the three axes (a static table D_004C5480 filled once with the X, Y and Z axes, guarded by
 * cCTVolumeBox_containsPoint_initFlag), it lies between -Scale and +Scale (Scale is a half-extent).
 *
 * Unlike the ellipse test (cCTVolumeEllipse_containsPoint) and the box bound object's limiter
 * (cCTBoundObjBox_limitPoint), Roll is ignored. Slot 7 of the box volume vtable cCTVolumeBox_vtbl.
 *
 * @param pt  the world point to test
 * @return true when the point is inside the box, else false
 */
// cCTVolumeBox: is pt inside the (rotated) box?
bool cCTVolumeBox::containsPoint(const t4Vector& pt)
{
    sMtx_28F8 toLocal = (const sMtx_28F8&)t4mat_Identity;
    {
        sMtx_28F8* toLocalPtr = &toLocal;
        sMtx_28F8 R;
        ROT_28F8(R, &t4vect_XAxis.x, -Pitch);
        *toLocalPtr *= R;
    }
    {
        sMtx_28F8* toLocalPtr = &toLocal;
        sMtx_28F8 R;
        ROT_28F8(R, &t4vect_ZAxis.x, -Heading);
        *toLocalPtr *= R;
    }
    vu0MulVecRow3_28F8(&toLocal, sVec4_28F8(sVec3_28F8(-Pos.x, -Pos.y, -Pos.z), 1.0f));
    t4Vector localPt = vu0MulVec2_28F8(&toLocal, pt);
    localPt.w = 1.0f;
    t4Vector dmin = Vec4Sub(localPt, sVec4_28F8(sVec3_28F8(-Scale.x, -Scale.y, -Scale.z), 1.0f));
    t4Vector dmax = Vec4Sub(localPt, sVec4_28F8(Scale.x, Scale.y, Scale.z, 1.0f));
    if (cCTVolumeBox_containsPoint_initFlag == 0) {
        D_004C5480[0] = t4vect_XAxis;
        D_004C5480[1] = t4vect_YAxis;
        D_004C5480[2] = t4vect_ZAxis;
        cCTVolumeBox_containsPoint_initFlag = 1;
    }
    for (int i = 0; i < 3; i++) {
        t4Vector n = Vec4ScaleOffsettable(D_004C5480[i], -1.0f);
        float planeDist = Vec4Dot(n, dmin);
        if (planeDist > 0.0f) {
            return false;
        }
        planeDist = Vec4Dot(D_004C5480[i], dmax);
        if (planeDist > 0.0f) {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_camvolume);
#ifdef SKIP_ASM
struct sCTVolEllG : sCTBoundObjG {
    int type;           // 0x28
    sCTVolEllG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTVolumeEllipse_vtbl) { type = 0; }
};

struct sCTVolBoxG : sCTBoundObjG {
    int type;           // 0x28
    sCTVolBoxG() : sCTBoundObjG(sCTVec3G(1.0f, 1.0f, 1.0f), cCTVolumeBox_vtbl) { type = 1; }
};

#if !RETAIL_VTABLES
// The host constructors of the volumes (the views' defaults: the cCTObject part, then the kind).
cCTVolumeEllipse::cCTVolumeEllipse()
{
    Type = eCTVolumeEllipse;
}

cCTVolumeBox::cCTVolumeBox()
{
    Type = eCTVolumeBox;
}
#endif /* !RETAIL_VTABLES */

/**
 * Reads a camera trigger volume from a trigger stream and allocates it.
 *
 * Reads the type word and constructs the matching volume: 0 "Camera Sphere Trigger" (an ellipse) or
 * 1 "Camera Box Trigger". For any other type it moves the cursor back over the type word and returns 0.
 *
 * @param reader  pointer to the stream's read cursor, advanced past what is read
 * @param out     receives the new volume
 * @return the number of bytes read, or 0 for an unknown type
 */
extern "C" int get_camvolume(void* reader, void** out)
{
    int type;
    int n = get_uint(reader, &type);
#if RETAIL_VTABLES
    switch (type) {
    case eCTVolumeEllipse: {
        sCTVolEllG* volume = new ("Camera Sphere Trigger", 0, 0) sCTVolEllG;
        int bytesRead = get_cCTVolumeEllipse(reader, (cCTVolumeEllipse*)volume);
        *out = volume;
        n += bytesRead;
        break;
    }
    case eCTVolumeBox: {
        sCTVolBoxG* volume = new ("Camera Box Trigger", 0, 0) sCTVolBoxG;
        int bytesRead = get_cCTVolumeBox(reader, (cCTVolume*)volume);
        *out = volume;
        n += bytesRead;
        break;
    }
    default:
        *(int*)reader -= n;
        return 0;
    }
#else
    switch (type) {
    case eCTVolumeEllipse: {
        cCTVolumeEllipse* volume = new ("Camera Sphere Trigger", 0, 0) cCTVolumeEllipse;
        int bytesRead = get_cCTVolumeEllipse(reader, volume);
        *out = volume;
        n += bytesRead;
        break;
    }
    case eCTVolumeBox: {
        cCTVolumeBox* volume = new ("Camera Box Trigger", 0, 0) cCTVolumeBox;
        int bytesRead = get_cCTVolumeBox(reader, volume);
        *out = volume;
        n += bytesRead;
        break;
    }
    default:
        *(int*)reader -= n;
        return 0;
    }
#endif /* RETAIL_VTABLES */
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTVolumeEllipse);
#ifdef SKIP_ASM
/**
 * Reads an ellipse (sphere) trigger volume's data from a trigger stream.
 *
 * Sets the shape type to 0, then reads through the object's cCTObject accessors: position and scale vectors,
 * then heading, pitch and roll.
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the volume to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTVolumeEllipse(void* reader, cCTVolumeEllipse* obj)
{
    int n;
    obj->Type = 0;
    n = get_t3Vector(reader, obj->pos());
    n += get_t3Vector(reader, obj->scale());
    n += get_float(reader, obj->heading());
    n += get_float(reader, obj->pitch());
    n += get_float(reader, obj->roll());
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", get_cCTVolumeBox);
#ifdef SKIP_ASM
/**
 * Reads a box trigger volume's data from a trigger stream.
 *
 * Sets the shape type to 1, then reads through the object's cCTObject accessors: position and scale vectors,
 * then heading, pitch and roll.
 *
 * @param reader  pointer to the stream's read cursor
 * @param obj     the volume to fill
 * @return the number of bytes read
 */
extern "C" int get_cCTVolumeBox(void* reader, cCTVolume* obj)
{
    int n;
    obj->Type = 1;
    n = get_t3Vector(reader, obj->pos());
    n += get_t3Vector(reader, obj->scale());
    n += get_float(reader, obj->heading());
    n += get_float(reader, obj->pitch());
    n += get_float(reader, obj->roll());
    return n;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/cameratriggervolumes", GetMaxElement);
#ifdef SKIP_ASM
/**
 * Returns the largest of three floats.
 *
 * Used on a trigger shape's scale (+0x18) by the volume bounding boxes cCTVolumeEllipse_boundBox and cCTVolumeBox_boundBox.
 *
 * @param halfExtents  the three components (x, y, z)
 * @return the largest component
 */
extern "C" float GetMaxElement(float* halfExtents)
{
    float x = halfExtents[0];
    float y = halfExtents[1];
    float largest = halfExtents[2];
    if (y < x) {
        if (largest < x) {
            return x;
        }
    } else if (largest < y) {
        largest = y;
    }
    return largest;
}
#endif
