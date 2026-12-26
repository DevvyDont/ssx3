#ifndef VU0_H
#define VU0_H

#include "bx/math3d.h"
#include "eeasm.h"

// The arithmetic of bx/math3d.h: the named functions (Vec4Dot, Vec4Length, Vec4Normalize, Vec3Cross, QuatMul,
// QuatRotate), the matrix copies and products and, at the end, the bodies of the operators.
//
// The game does this on the PS2's vector unit VU0, driven by single instructions of the CPU: lqc2 / sqc2 move four
// floats between memory and a vector register, v* compute on the fields that the mask names, ACC and Q are VU0's
// accumulator and its division / square root register, $vf0 is the constant (0, 0, 0, 1).
//
// PORT: g++ 2.95 (the PS2 build) can only make these from inline asm; every other compiler gets plain C that computes
// the same (tools/pc/vu0_equiv.py runs the two against each other).
//
// Use the operators. The functions with a suffix serve the few places where the operator does not compile to retail's
// code: the same math, only the asm's operands differ.
//   Out, OutCopy    the result goes to the first argument (OutCopy: through a local)
//   InPlace, Split  the first argument is updated (Split: it is passed as an output and again as an input)
//   Offsettable     the input's address is in a register
//   NoClobber       the compiler may keep memory values in registers across it
//   ByValue         takes a copy
//   Swapped         the operands come the other way round
//   NoReorder, SetReorder, Volatile   how far the assembler and the compiler may move it
// Vec4 works on all four fields, Vec3 on x, y and z.

/** The dot product of a and b over all four components (x, y, z and w). */
static inline float Vec4Dot(const t4vect& a, const t4vect& b)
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
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
#endif
}

/** Vec4Dot taking a by value (a copy at the call site). */
static inline float Vec4DotByValue(t4Vector a, const t4vect& b)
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
    return Vec4Dot(a, b);
#endif
}

/** Vec4Dot with b as an "o" (offsettable memory) operand. */
static inline float Vec4DotOffsettableSecond(const t4vect& a, const t4vect& b)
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
        : "m"(a), "o"(b));
    return r;
#else
    return Vec4Dot(a, b);
#endif
}

/** Vec4Dot taking b by value (a copy at the call site). */
static inline float Vec4DotSecondByValue(const t4vect& a, t4Vector b)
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
    return Vec4Dot(a, b);
#endif
}

/** The length of v over all four components: the square root of Vec4Dot(v, v), through Q. */
static inline float Vec4Length(const t4vect& v)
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
    return __builtin_sqrtf(Vec4Dot(v, v));
#endif
}

/** Vec4Length taking v by value (a copy at the call site). */
static inline float Vec4LengthByValue(t4Vector v)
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
    return Vec4Length(v);
#endif
}

/** The squared distance between a and b over x, y and z (the x, y, z of a - b dotted with itself). */
static inline float Vec3DistanceSquared(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf4, %3\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf7, $vf5, $vf5\n"
        "vadday.x  ACC, $vf7, $vf7y\n"
        "vmaddz.x  $vf7, $vf6, $vf7z\n"
        "qmfc2.ni  %1, $vf7\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
#endif
}

/** v times 1 / Vec4Length(v), all four components (vrsqrt through Q). */
static inline t4Vector Vec4Normalize(const t4vect& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    // VU0 has no Inf / NaN: vrsqrt of 0 gives +max (and sets the D flag), so a zero vector normalises to 0, not NaN
    float lenSq = Vec4Dot(v, v);
    float inv = lenSq > 0.0f ? 1.0f / __builtin_sqrtf(lenSq) : __FLT_MAX__;
    t4Vector r(v.x * inv, v.y * inv, v.z * inv, v.w * inv);
    return r;
#endif
}

/** v = Vec4Normalize(v). */
static inline void Vec4NormalizeInPlace(t4vect& v)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v)
        :
        : "memory");
#else
    v = Vec4Normalize(v);
#endif
}

/** a + b, all four components. */
static inline t4Vector Vec4Add(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
    return r;
#endif
}

/** d = Vec4Add(a, b), the asm writing a local that is then copied to d. */
static inline void Vec4AddOutCopy(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    d = r;
#else
    d = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlace inside .set push / .set noreorder / .set pop. */
static inline void Vec4AddInPlaceNoReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlace inside .set noreorder / .set reorder (the assembler is left in reorder mode). */
static inline void Vec4AddInPlaceSetReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set noreorder\n"
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Add(a, b);
#endif
}

/** a += b, with a passed as a separate "=m" output and "m" input. */
static inline void Vec4AddInPlaceSplit(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlaceSplit inside .set push / .set noreorder / .set pop. */
static inline void Vec4AddInPlaceSplitNoReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlaceSplit without the "memory" clobber. */
static inline void Vec4AddInPlaceSplitNoClobber(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlaceSplitByValue inside .set push / .set noreorder / .set pop. */
static inline void Vec4AddInPlaceSplitByValueNoReorder(t4vect& a, t4Vector b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a = Vec4Add(a, b);
#endif
}

/** r = Vec4Add(a, b), the asm writing r directly. */
static inline void Vec4AddOut(t4vect& r, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
#else
    r = Vec4Add(a, b);
#endif
}

/** Vec4AddOutCopy without the "memory" clobber. */
static inline void Vec4AddOutCopyNoClobber(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    d = r;
#else
    d = Vec4Add(a, b);
#endif
}

/** Vec4AddOutCopy writing through a pointer. */
static inline void Vec4AddOutCopy(t4vect* d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    *d = r;
#else
    *d = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlaceSplitNoReorder without the "memory" clobber. */
static inline void Vec4AddInPlaceSplitNoClobberNoReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlaceSplitNoClobber inside .set noreorder / .set reorder. */
static inline void Vec4AddInPlaceSplitNoClobberSetReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a = Vec4Add(a, b);
#endif
}

/** a - b, all four components. */
static inline t4Vector Vec4Sub(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
    return r;
#endif
}

/** r = Vec4Sub(a, b), the asm writing r directly. */
static inline void Vec4SubOut(t4vect& r, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
#else
    r = Vec4Sub(a, b);
#endif
}

/** d = Vec4Sub(a, b), the asm writing a local that is then copied to d. */
static inline void Vec4SubOutCopy(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    d = r;
#else
    d = Vec4Sub(a, b);
#endif
}

/** Vec4SubOutCopy without the "memory" clobber. */
static inline void Vec4SubOutCopyNoClobber(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    d = r;
#else
    d = Vec4Sub(a, b);
#endif
}

/** Vec4SubOutCopy writing through a pointer. */
static inline void Vec4SubOutCopy(t4vect* d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    *d = r;
#else
    *d = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlace inside .set noreorder / .set reorder. */
static inline void Vec4SubInPlaceSetReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set noreorder\n"
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlaceSplit inside .set push / .set noreorder / .set pop. */
static inline void Vec4SubInPlaceSplitNoReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlaceSplit without the "memory" clobber, inside .set noreorder / .set reorder. */
static inline void Vec4SubInPlaceSplitNoClobberSetReorder(t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubOut without the "memory" clobber, as a Volatile asm statement. */
static inline void Vec4SubOutNoClobberVolatile(t4vect& r, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
#else
    r = Vec4Sub(a, b);
#endif
}

/** v times s, all four components. */
static inline t4Vector Vec4Scale(const t4vect& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r(v.x * s, v.y * s, v.z * s, v.w * s);
    return r;
#endif
}

/** Vec4Scale without the "memory" clobber. */
static inline t4Vector Vec4ScaleNoClobber(const t4vect& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    return Vec4Scale(v, s);
#endif
}

/** r = Vec4Scale(v, s), the asm writing r directly. */
static inline void Vec4ScaleOut(t4vect& r, const t4vect& v, float s)
{
#if EE_INLINE_ASM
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
#else
    r = Vec4Scale(v, s);
#endif
}

/** d = Vec4Scale(v, s), the asm writing a local that is then copied to d. */
static inline void Vec4ScaleOutCopy(t4vect& d, const t4vect& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    d = r;
#else
    d = Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOutCopy with v as an "o" (offsettable memory) operand. */
static inline void Vec4ScaleOffsettableOutCopy(t4vect& d, const t4vect& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(v), "f"(s)
        : "memory");
    d = r;
#else
    d = Vec4Scale(v, s);
#endif
}

/** v *= s, all four components (v is one "+m" operand). */
static inline void Vec4ScaleInPlace(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v = Vec4Scale(v, s);
#endif
}

/** Vec4ScaleInPlace with .set noreorder: the assembler leaves the delay slot after it empty. */
static inline void Vec4ScaleInPlaceNoReorder(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        ".set noreorder\n"
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        ".set reorder\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v = Vec4Scale(v, s);
#endif
}

/** v *= s, with v passed as a separate "=m" output and "m" input. */
static inline void Vec4ScaleInPlaceSplit(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(v), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
#else
    v = Vec4Scale(v, s);
#endif
}

/** Vec4Scale with the factor first. */
static inline t4Vector Vec4Scale(float s, const t4vect& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    return Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOut without the "memory" clobber. */
static inline void Vec4ScaleOutNoClobber(t4vect& r, const t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
#else
    r = Vec4Scale(v, s);
#endif
}

/** Vec4ScaleInPlace, as a Volatile asm statement. */
static inline void Vec4ScaleInPlaceVolatile(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__ __volatile__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v = Vec4Scale(v, s);
#endif
}

/** v times 1 / s, all four components (the reciprocal through Q). */
static inline t4Vector Vec4Div(const t4vect& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    // VU0 has no Inf / NaN: vdiv by 0 gives +-max, so a zero vector over its zero length stays 0, not NaN
    return Vec4Scale(v, s != 0.0f ? 1.0f / s : __builtin_signbit(s) ? -__FLT_MAX__ : __FLT_MAX__);
#endif
}

/** v = Vec4Div(v, s) (v is one "+m" operand). */
static inline void Vec4DivInPlace(t4vect& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %0\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf4, Q\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v = Vec4Div(v, s);
#endif
}

/** The cross product a x b of the x, y, z fields; w = 0 (the asm subtracts the register's own w from itself). */
static inline t4Vector Vec3Cross(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(a), "o"(b)
        : "memory");
    return r;
#else
    t4Vector r(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, 0.0f);
    return r;
#endif
}

/** Vec3Cross without the "memory" clobber. */
static inline t4Vector Vec3CrossNoClobber(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    return Vec3Cross(a, b);
#endif
}

/** r = Vec3Cross(a, b), the asm writing r directly. */
static inline void Vec3CrossOut(t4vect& r, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
#else
    r = Vec3Cross(a, b);
#endif
}

/** Vec3CrossOut with a as an "o" (offsettable memory) operand. */
static inline void Vec3CrossOutOffsettableFirst(t4vect& r, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(a), "m"(b)
        : "memory");
#else
    r = Vec3Cross(a, b);
#endif
}

/** d = Vec3Cross(a, b), the asm writing a local that is then copied to d. */
static inline void Vec3CrossOutCopy(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    d = r;
#else
    d = Vec3Cross(a, b);
#endif
}

/** Vec3CrossOutCopy with a and b as an "o" (offsettable memory) operand. */
static inline void Vec3CrossOffsettableOutCopy(t4vect& d, const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(a), "o"(b)
        : "memory");
    d = r;
#else
    d = Vec3Cross(a, b);
#endif
}

/** The quaternion product a * b (x, y, z the vector part, w the scalar part). */
static inline t4Vector QuatMul(const t4vect& a, const t4vect& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector axb = Vec3Cross(a, b);
    t4Vector r(a.x * b.w + b.x * a.w + axb.x, a.y * b.w + b.y * a.w + axb.y,
                  a.z * b.w + b.z * a.w + axb.z, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
    return r;
#endif
}

/** v rotated by the unit quaternion q: v + 2 q.w (q x v) + 2 q x (q x v) on x, y, z; w = 0 (as in Vec3Cross). */
static inline t4Vector QuatRotate(const t4vect& q, const t4vect& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    // v, then each product twice, in the order the asm's accumulator adds them: 2 * qv * w would round differently
    t4Vector qv = Vec3Cross(q, v);
    t4Vector qqv = Vec3Cross(q, qv);
    float px = qv.x * q.w, py = qv.y * q.w, pz = qv.z * q.w;
    return t4Vector(v.x + px + px + qqv.x + qqv.x, v.y + py + py + qqv.y + qqv.y, v.z + pz + pz + qqv.z + qqv.z, 0.0f);
#endif
}

/**
 * QuatRotate for the callers whose PC form has always been v + 2 w (q x v) + 2 q x (q x v). The PS2 has one order for
 * all (QuatRotate's); this one rounds differently in the last bit, and saved replays and online play depend on it.
 */
#if EE_INLINE_ASM
#define QuatRotateDoubled(q, v) QuatRotate(q, v)
#define QuatXformDoubled(q, v) (q).xform(v)
#else
static inline t4Vector QuatRotateDoubled(const t4vect& q, const t4vect& v)
{
    t4Vector qv = Vec3Cross(q, v);
    t4Vector qqv = Vec3Cross(q, qv);
    return t4Vector(v.x + 2.0f * q.w * qv.x + 2.0f * qqv.x, v.y + 2.0f * q.w * qv.y + 2.0f * qqv.y,
                    v.z + 2.0f * q.w * qv.z + 2.0f * qqv.z, 0.0f);
}
#define QuatXformDoubled(q, v) QuatRotateDoubled(q, v)
#endif

/** r = QuatRotate(q, v), the asm writing r directly; the PC form is QuatRotateDoubled. */
static inline void QuatRotateOut(t4vect& r, const t4vect& q, const t4vect& v)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
#else
    r = QuatRotateDoubled(q, v);
#endif
}

/**
 * m = the rotation matrix of the unit quaternion q (rows 0-2, w column 0) and row 3 = (0, 0, 0, 1),
 * as a Volatile asm statement.
 */
static inline void QuatToMat4Volatile(t4Matrix* m, const t4vect& q)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2       $vf4, %1\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf0, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        :
        : "r"(m), "m"(q)
        : "memory");
#else
    float x = q.x;
    float y = q.y;
    float z = q.z;
    float w = q.w;
    t4Vector r0(1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + z * w), 2.0f * (x * z - y * w), 0.0f);
    t4Vector r1(2.0f * (x * y - z * w), 1.0f - 2.0f * (z * z + x * x), 2.0f * (y * z + x * w), 0.0f);
    t4Vector r2(2.0f * (x * z + y * w), 2.0f * (y * z - x * w), 1.0f - 2.0f * (x * x + y * y), 0.0f);
    t4Vector r3(0.0f, 0.0f, 0.0f, 1.0f);
    m->row[0] = r0;
    m->row[1] = r1;
    m->row[2] = r2;
    m->row[3] = r3;
#endif
}

/** QuatToMat4Volatile on a matrix reference. */
static inline void QuatToMat4Volatile(t4Matrix& m, const t4vect& q)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2       $vf4, %1\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf0, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        :
        : "r"(&m), "m"(q)
        : "memory");
#else
    QuatToMat4Volatile(&m, q);
#endif
}

/** QuatToMat4Volatile inside .set noreorder / .set reorder, on an untyped m. */
static inline void QuatToMat4SetReorderVolatile(void* m, const t4vect& q)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2       $vf4, %1\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf0, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "m"(q)
        : "memory");
#else
    QuatToMat4Volatile((t4Matrix*)m, q);
#endif
}

/** QuatToMat4SetReorderVolatile taking q by pointer. */
static inline void QuatToMat4SetReorderVolatile(t4Matrix* m, const t4vect* q)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf0, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "r"(q)
        : "memory");
#else
    QuatToMat4Volatile(m, *q);
#endif
}

/** QuatToMat4Volatile with row 3 = p (all four fields), on an untyped m. */
static inline void QuatPosToMat4Volatile(void* m, const t4vect& q, const t4vect& p)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf3, %2\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf3, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        :
        : "r"(m), "m"(q), "m"(p)
        : "memory");
#else
    QuatToMat4Volatile((t4Matrix*)m, q);
    ((t4Matrix*)m)->row[3] = p;
#endif
}

/** *dst = *src (four quadword moves through $vf1-$vf4). */
static inline void Mat4Copy(t4Matrix* dst, const t4Matrix* src)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif
}

/** v transformed by m: v.x * row 0 + v.y * row 1 + v.z * row 2 + v.w * row 3. */
static inline t4Vector Mat4MulVec(const t4Matrix* m, const t4vect& v)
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
    r.x = v.x * m->row[0].x + v.y * m->row[1].x + v.z * m->row[2].x + v.w * m->row[3].x;
    r.y = v.x * m->row[0].y + v.y * m->row[1].y + v.z * m->row[2].y + v.w * m->row[3].y;
    r.z = v.x * m->row[0].z + v.y * m->row[1].z + v.z * m->row[2].z + v.w * m->row[3].z;
    r.w = v.x * m->row[0].w + v.y * m->row[1].w + v.z * m->row[2].w + v.w * m->row[3].w;
    return r;
#endif
}

/** dst = Mat4MulVec(m, v) for a matrix given as its 16 floats (rows). */
static inline void Mat4MulVecOut(t4vect& r, const t4vect& v, const float* m)
{
#if EE_INLINE_ASM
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
#else
    r = Mat4MulVec((const t4Matrix*)m, v);
#endif
}

/** Mat4Copy, as a Volatile asm statement. */
static inline void Mat4CopyVolatile(t4Matrix* dst, const t4Matrix* src)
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
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif
}

/** Mat4CopyVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4CopyVolatile(void* dst, const void* src)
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
        : "r"(dst), "r"(src)
        : "memory");
#else
    *(t4Matrix*)dst = *(const t4Matrix*)src;
#endif
}

/** Mat4CopyVolatile on references. */
static inline void Mat4CopyVolatile(t4Matrix& dst, const t4Matrix& src)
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
        : "r"(&dst), "r"(&src)
        : "memory");
#else
    dst = src;
#endif
}

/** Mat4Copy inside .set noreorder / .set reorder, as a Volatile asm statement. */
static inline void Mat4CopySetReorderVolatile(t4Matrix* dst, const t4Matrix* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *dst = *src;
#endif
}

/** Mat4CopySetReorderVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4CopySetReorderVolatile(void* dst, const void* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "sqc2      $vf1, 0x0(%0)\n"
        "sqc2      $vf2, 0x10(%0)\n"
        "sqc2      $vf3, 0x20(%0)\n"
        "sqc2      $vf4, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(dst), "r"(src)
        : "memory");
#else
    *(t4Matrix*)dst = *(const t4Matrix*)src;
#endif
}

/** Mat4CopyVolatile with the asm operands the other way round (%0 = src). */
static inline void Mat4CopySwappedVolatile(t4Matrix* dst, const t4Matrix* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "sqc2      $vf1, 0x0(%1)\n"
        "sqc2      $vf2, 0x10(%1)\n"
        "sqc2      $vf3, 0x20(%1)\n"
        "sqc2      $vf4, 0x30(%1)\n"
        :
        : "r"(src), "r"(dst)
        : "memory");
#else
    *dst = *src;
#endif
}

/**
 * d = b * a for row vectors: each row of b transformed by a (Mat4MulVec), all eight rows loaded first;
 * a Volatile asm statement.
 */
static inline void Mat4MulVolatile(t4Matrix* d, const t4Matrix* a, const t4Matrix* b)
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
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec(a, b->row[i]);
    *d = r;
#endif
}

/** Mat4MulVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4MulVolatile(void* d, const void* a, const void* b)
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
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec((const t4Matrix*)a, ((const t4Matrix*)b)->row[i]);
    *(t4Matrix*)d = r;
#endif
}

/** Mat4MulVolatile inside .set noreorder / .set reorder. */
static inline void Mat4MulSetReorderVolatile(t4Matrix* d, const t4Matrix* a, const t4Matrix* b)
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
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec(a, b->row[i]);
    *d = r;
#endif
}

/** Mat4MulSetReorderVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4MulSetReorderVolatile(void* d, const void* a, const void* b)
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
        : "r"(d), "r"(a), "r"(b)
        : "memory");
#else
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec((const t4Matrix*)a, ((const t4Matrix*)b)->row[i]);
    *(t4Matrix*)d = r;
#endif
}

/** Mat4MulInPlaceVolatile inside .set noreorder / .set reorder. */
static inline void Mat4MulInPlaceSetReorderVolatile(t4Matrix* m, const t4Matrix* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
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
        : "r"(m), "r"(b)
        : "memory");
#else
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec(m, b->row[i]);
    *m = r;
#endif
}

/** Mat4MulInPlaceSetReorderVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4MulInPlaceSetReorderVolatile(void* m, const void* b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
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
        : "r"(m), "r"(b)
        : "memory");
#else
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec((const t4Matrix*)m, ((const t4Matrix*)b)->row[i]);
    *(t4Matrix*)m = r;
#endif
}

/**
 * m's position row (row 3) becomes Mat4MulVec(m, v): with v.w = 1, a move by v along m's own axes.
 * Inside .set noreorder / .set reorder, as a Volatile asm statement.
 */
static inline void Mat4TranslateLocalSetReorderVolatile(t4Matrix* m, const t4vect& v)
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
    m->row[3] = Mat4MulVec(m, v);
#endif
}

/** Mat4TranslateLocalSetReorderVolatile on untyped pointers (the unit passes its own matrix types). */
static inline void Mat4TranslateLocalSetReorderVolatile(void* m, const t4vect& v)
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
    ((t4Matrix*)m)->row[3] = Mat4MulVec((const t4Matrix*)m, v);
#endif
}

/** Mat4TranslateLocalSetReorderVolatile taking v by pointer. */
static inline void Mat4TranslateLocalSetReorderVolatile(t4Matrix* m, const t4vect* v)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2         $vf4, 0x0(%0)\n"
        "lqc2         $vf5, 0x10(%0)\n"
        "lqc2         $vf6, 0x20(%0)\n"
        "lqc2         $vf7, 0x30(%0)\n"
        "lqc2         $vf8, 0x0(%1)\n"
        "vmulax.xyzw  ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw  $vf12, $vf7, $vf8w\n"
        "sqc2         $vf12, 0x30(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "r"(v)
        : "memory");
#else
    m->row[3] = Mat4MulVec(m, *v);
#endif
}

/** dst = src with each row times a component of v (x for row 0, ...), as a Volatile asm statement. */
static inline void Mat4ScaleRowsSetReorderVolatile(t4Matrix* dst, const t4Matrix* src, const t4vect& v)
{
#if EE_INLINE_ASM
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
        : "r"(dst), "r"(src), "m"(v)
        : "memory");
#else
    dst->row[0] = src->row[0] * v.x;
    dst->row[1] = src->row[1] * v.y;
    dst->row[2] = src->row[2] * v.z;
    dst->row[3] = src->row[3] * v.w;
#endif
}

/** dst = src with every row scaled by s (all four fields), as a Volatile asm statement. */
static inline void Mat4ScaleVolatile(t4Matrix* dst, t4Matrix* src, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__ __volatile__(
        "mfc1      %0, %3\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "qmtc2.ni  %0, $vf3\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulx.xyzw $vf8, $vf4, $vf3x\n"
        "vmulx.xyzw $vf9, $vf5, $vf3x\n"
        "vmulx.xyzw $vf10, $vf6, $vf3x\n"
        "vmulx.xyzw $vf11, $vf7, $vf3x\n"
        "sqc2      $vf8, 0x0(%1)\n"
        "sqc2      $vf9, 0x10(%1)\n"
        "sqc2      $vf10, 0x20(%1)\n"
        "sqc2      $vf11, 0x30(%1)\n"
        : "=&r"(t)
        : "r"(dst), "r"(src), "f"(s)
        : "memory");
#else
    for (int i = 0; i < 4; i++)
        dst->row[i] = Vec4Scale(src->row[i], s);
#endif
}

/** Mat4CopySwappedVolatile on untyped pointers. */
static inline void Mat4CopySwappedVolatile(void* dst, const void* src)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "sqc2      $vf1, 0x0(%1)\n"
        "sqc2      $vf2, 0x10(%1)\n"
        "sqc2      $vf3, 0x20(%1)\n"
        "sqc2      $vf4, 0x30(%1)\n"
        :
        : "r"(src), "r"(dst)
        : "memory");
#else
    *(t4Matrix*)dst = *(const t4Matrix*)src;
#endif
}

#if !EE_INLINE_ASM
/** 1 / s as VU0's vdiv gives it: it has no Inf / NaN, so by 0 it is +-max, and a zero vector over 0 stays 0. */
static inline float Vu0Reciprocal(float s)
{
    return s != 0.0f ? 1.0f / s : __builtin_signbit(s) ? -__FLT_MAX__ : __FLT_MAX__;
}
#endif

// ---- the operators and methods of bx/math3d.h ----

inline void t4vect::clear()
{
#if EE_INLINE_ASM
    typedef int tQuadword __attribute__((mode(TI)));
    *(tQuadword*)this = 0;
#else
    x = y = z = w = 0.0f;
#endif /* EE_INLINE_ASM */
}

inline t4Vector t4vect::operator+(const t4vect& b) const
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "o"(*this), "o"(b)
        : "memory");
    return r;
#else
    return t4Vector(x + b.x, y + b.y, z + b.z, w + b.w);
#endif
}

inline t4Vector t4vect::operator-(const t4vect& b) const
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "o"(*this), "o"(b)
        : "memory");
    return r;
#else
    return t4Vector(x - b.x, y - b.y, z - b.z, w - b.w);
#endif
}

inline t4Vector t4vect::operator*(float s) const
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(*this), "f"(s)
        : "memory");
    return r;
#else
    return t4Vector(x * s, y * s, z * s, w * s);
#endif
}

inline t4Vector t4vect::operator-() const
{
    return *this * -1.0f;
}

inline t4Vector t4vect::scale(const t4vect& s) const
{
    return t4Vector(x * s.x, y * s.y, z * s.z, w * s.w);
}

inline t4Vector operator*(float s, const t4vect& v)
{
    return v * s;
}

inline t4Vector t4vect::operator/(float s) const
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(*this), "f"(s)
        : "memory");
    return r;
#else
    return *this * Vu0Reciprocal(s);
#endif
}

inline void t4vect::operator+=(const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "+m"(*this)
        : "m"(b)
        : "memory");
#else
    *this = *this + b;
#endif
}

inline void t4vect::operator-=(const t4vect& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(*this)
        : "m"(b)
        : "memory");
#else
    *this = *this - b;
#endif
}

inline void t4vect::operator*=(float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(*this), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    *this = *this * s;
#endif
}

inline void t4vect::operator/=(float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %0\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf4, Q\n"
        "sqc2      $vf5, %0\n"
        : "+m"(*this), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    *this = *this / s;
#endif
}

inline tQuaternion tQuaternion::operator*(const t4vect& b) const
{
#if EE_INLINE_ASM
    tQuaternion r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(*this), "m"(b)
        : "memory");
    return r;
#else
    return QuatMul(*this, b);
#endif
}

inline t4Vector tQuaternion::xform(const t4vect& v) const
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(*this), "m"(v)
        : "memory");
    return r;
#else
    return QuatRotate(*this, v);
#endif
}

inline t4Vector t4Matrix::operator*(const t4vect& v) const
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
        : "r"(this), "o"(v)
        : "memory");
    return r;
#else
    return Mat4MulVec(this, v);
#endif
}

inline tQuaternion tQuaternion::invert() const
{
    tQuaternion r;
    r.w = w;
    r.x = x;
    r.y = y;
    r.z = z;
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

inline void tQuaternion::operator*=(const t4vect& b)
{
    *this = *this * b;
}

inline void tQuaternion::setAxisAngle(const t4vect& axis, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, s, c);
    *this = tQuaternion(c, s * axis.x, s * axis.y, s * axis.z);
}

inline void tQuaternion::rotate(const t4vect& axis, float angle)
{
    float s, c;
    fSinCos(angle * 0.5f, s, c);
    tQuaternion turn(c, s * axis.x, s * axis.y, s * axis.z);
    *this = *this * turn;
}

inline tPose tPose::invert() const
{
    tPose r;
    r.Q = Q.invert();
    r.P = r.Q.xform(P - t4vect_Origin) * -1.0f + t4vect_Origin;
    return r;
}

inline void tPose::translate(const t4vect& offset)
{
    P += Q.xform(offset);
}

inline void tPose::rotate(const t4vect& axis, float angle)
{
    tQuaternion turn;
    turn.setAxisAngle(axis, angle);
    Q *= turn;
}

inline tPose tPose::operator*(const tPose& b) const
{
    tPose r;
    r.Q = Q * b.Q;
    r.P = Q.xform(b.P - t4vect_Origin) + P;
    return r;
}

inline t4Vector tQuaternion::invxform(const t4vect& v) const
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmsubaw.xyz ACC, $vf6, $vf4w\n"
        "vmsubaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(*this), "m"(v)
        : "memory");
    return r;
#else
    // each product twice, as in QuatRotate
    t4Vector qv = Vec3Cross(*this, v);
    t4Vector qqv = Vec3Cross(*this, qv);
    qv *= w;
    return t4Vector(v.x - qv.x - qv.x + qqv.x + qqv.x, v.y - qv.y - qv.y + qqv.y + qqv.y,
                    v.z - qv.z - qv.z + qqv.z + qqv.z, 0.0f);
#endif
}

inline t4Vector tQuaternion::getXAxis() const
{
    return t4Vector(1.0f - (y * y + z * z) * 2.0f, (x * y + w * z) * 2.0f, (x * z - w * y) * 2.0f, 0.0f);
}

inline t4Vector tQuaternion::getYAxis() const
{
    return t4Vector((y * x - w * z) * 2.0f, 1.0f - (z * z + x * x) * 2.0f, (y * z + w * x) * 2.0f, 0.0f);
}

inline t4Vector tQuaternion::getZAxis() const
{
    return t4Vector((z * x + w * y) * 2.0f, (z * y - w * x) * 2.0f, 1.0f - (x * x + y * y) * 2.0f, 0.0f);
}

inline void tQuaternion::prerotate(const t4vect& axis, float angle)
{
    *this = AxisAngle(axis, angle) * *this;
}

inline void tQuaternion::prerotateto(const t4vect& from, const t4vect& to)
{
    tquat_prerotateto((t4Vector*)this, (const t4Vector*)&from, (const t4Vector*)&to);
}

inline void tQuaternion::getAngleAxis(float& angle, t4Vector& axis) const
{
    if (0.0f < w) {
        angle = 2.0f * (1.5707964f - func_0031C128(MinOf(w, 1.0f)));
        if (0.00001f <= angle) {
            axis = t4Vector(x, y, z, 0.0f) / fSin(angle * 0.5f);
            return;
        }
    } else {
        angle = 2.0f * (1.5707964f - func_0031C128(-MaxOf(w, -1.0f)));
        if (0.00001f <= angle) {
            axis = t4Vector(x, y, z, 0.0f) / fSin(angle * -0.5f);
            return;
        }
    }
    axis = t4vect_XAxis;
}

inline t4Vector tPose::xform(const t4vect& p) const
{
    return Q.xform(p - t4vect_Origin) + P;
}

inline void tPose::matrix(t4Matrix& mat) const
{
    QuatPosToMat4Volatile(&mat, Q, P);
}

inline void t4Matrix::operator*=(const t4Matrix& b)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2      $vf4, 0x0(%0)\n"
        "lqc2      $vf5, 0x10(%0)\n"
        "lqc2      $vf6, 0x20(%0)\n"
        "lqc2      $vf7, 0x30(%0)\n"
        "lqc2      $vf8, 0x0(%1)\n"
        "lqc2      $vf9, 0x10(%1)\n"
        "lqc2      $vf10, 0x20(%1)\n"
        "lqc2      $vf11, 0x30(%1)\n"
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
        : "r"(this), "r"(&b)
        : "memory");
#else
    Mat4MulInPlaceSetReorderVolatile(this, &b);
#endif
}

inline void t4Matrix::translate(const t4vect& offset)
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
        : "r"(this), "m"(offset)
        : "memory");
#else
    row[3] = *this * offset;
#endif
}

inline void t4Matrix::rotate(const t4vect& axis, float angle)
{
    t4Matrix r;
    float s, c;
    float one = 1.0f;
    SinCos(angle, s, c);
    float t = one - c;
    float tx = t * axis.x;
    float ty = t * axis.y;
    float tz = t * axis.z;
    float sx = s * axis.x;
    float sy = s * axis.y;
    float sz = s * axis.z;
    r.row[0].x = tx * axis.x + c;
    r.row[1].x = tx * axis.y + sz;
    r.row[2].x = tx * axis.z - sy;
    r.row[0].y = ty * axis.x - sz;
    r.row[1].y = ty * axis.y + c;
    r.row[2].y = ty * axis.z + sx;
    r.row[0].z = tz * axis.x + sy;
    r.row[1].z = tz * axis.y - sx;
    r.row[2].z = tz * axis.z + c;
    r.row[3].x = 0.0f;
    r.row[3].y = 0.0f;
    r.row[3].z = 0.0f;
    r.row[0].w = 0.0f;
    r.row[1].w = 0.0f;
    r.row[2].w = 0.0f;
    r.row[3].w = one;
    *this *= r;
}

#if !EE_INLINE_ASM
/**
 * The host's model of the VU0 random unit, for the PS2 code that issues `vrinit R` (R = 1.0's exponent with the
 * seed's 23 mantissa bits) and then `vrnext` (one step of R's shift register, fed back from bits 4 and 22) as asm.
 * Returns the new R: a float in [1, 2).
 */
static inline float Vu0RandomNext(float seed)
{
    const unsigned int kOneBits = 0x3F800000;
    const unsigned int kMantissaMask = 0x007FFFFF;
    union {
        float value;
        unsigned int bits;
    } word;
    word.value = seed;
    unsigned int state = kOneBits | (word.bits & kMantissaMask);
    state = ((state << 1) ^ ((state >> 4) & 1) ^ ((state >> 22) & 1)) & kMantissaMask;
    word.bits = kOneBits | state;
    return word.value;
}
#endif /* !EE_INLINE_ASM */

#endif /* VU0_H */
