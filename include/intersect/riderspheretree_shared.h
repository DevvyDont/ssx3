#ifndef INTERSECT_RIDERSPHERETREE_SHARED_H
#define INTERSECT_RIDERSPHERETREE_SHARED_H

// Private types and helpers used by several of the files that were intersect/riderspheretree.cpp.

#include "common.h"
#include "bx/math3d.h"

// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4x4 matrix * vector).
static inline t4Vector mtxMulVec_9B90(const t4Vector* m, const t4Vector* v)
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
        : "m"(*v), "r"(m)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = m->x * v->x + m[1].x * v->y + m[2].x * v->z + m[3].x * v->w;
    r.y = m->y * v->x + m[1].y * v->y + m[2].y * v->z + m[3].y * v->w;
    r.z = m->z * v->x + m[1].z * v->y + m[2].z * v->z + m[3].z * v->w;
    r.w = m->w * v->x + m[1].w * v->y + m[2].w * v->z + m[3].w * v->w;
    return r;
#endif /* EE_INLINE_ASM */
}

typedef t4Vector sV_A1C0;

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float Dot_A1C0(const sV_A1C0& a, const sV_A1C0& b)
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

// PORT: PS2-only VU0 inline asm; the PC port needs a C fallback (4 float subs).
static inline t4Vector sphereCapsuleSub(const t4Vector* a, const t4Vector* b)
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
static inline t4Vector sphereCapsuleAdd(const t4Vector* a, const t4Vector* b)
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

#endif // INTERSECT_RIDERSPHERETREE_SHARED_H
