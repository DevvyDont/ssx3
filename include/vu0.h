#ifndef VU0_H
#define VU0_H

#include "bx/math3d.h"
#include "eeasm.h"

// Vector and matrix math on t4Vector / t4Matrix, written once for every unit.
//
// The game does this math on VU0 in macro mode: COP2 instructions issued by the EE (lqc2 / sqc2 move a quadword
// between memory and a VF register, v* operate on the fields a dest mask names, ACC and Q are VU0's accumulator and
// division / square-root register; $vf0 is the constant (0, 0, 0, 1)). The units inlined EA's helpers, so each
// matched function holds the same few instruction sequences; g++ 2.95 can only reproduce them from inline asm.
//
// PORT: under g++ 2.95 (the PS2 build) each helper is the unit copies' inline asm, character for character: the
// register numbers, constraint letters, operand order and the "memory" clobber all shape the surrounding code, so
// copies that differ in any of them are separate helpers here. Every other compiler (clang: the readability scorer,
// the host port) gets plain C doing the same math on the same fields; dest masks leave the other fields as they were.
//
// Names: Vec4 works on all four fields, Vec3 on x, y and z; Mat4 on a t4Matrix (rows 0-3). Variant suffixes say how
// the asm differs from the plain helper (the C is the same):
//   NoClobber    no "memory" clobber (the compiler may keep memory values in registers across the asm)
//   InPlace      updates its first argument, passed as one "+m" operand
//   InPlaceSplit updates its first argument, passed as an "=m" output and again as an "m" input
//   Out          writes its first argument directly (an "=m" operand)
//   OutCopy      the asm writes a local, which is then assigned to the first argument
//   Offsettable  the vector input is an "o" (offsettable memory) operand instead of "m"
//   ByValue      takes a vector by value (the caller passes a copy)
//   NoReorder    the asm sits inside .set push / .set noreorder / .set pop
//   SetReorder   the asm sits inside .set noreorder / .set reorder (it leaves the assembler in reorder mode)
//   Gpr          the float result comes back in a general register (cfc2 straight into it, no mtc1)
//   Clobber      adds a "memory" clobber (to a helper whose plain form has none)
//   First, Second, Both  the vector input(s) that an Offsettable or ByValue next to it applies to
//   Ref          returns a reference to its first argument
//   Swapped      the asm operands come the other way round (%0 is the source)
//   Volatile     the asm is an __asm__ __volatile__ statement: the compiler may not delete it or move it across
//                other volatile statements
// A few helpers are overloaded on a pointer argument, on references, on void* (for units passing their own matrix
// types), or on the factor coming first (Vec4Scale(s, v)): the same math, with the operands the unit copy had.


/** The dot product of a and b over all four components (x, y, z and w). */
static inline float Vec4Dot(const t4Vector& a, const t4Vector& b)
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
static inline float Vec4DotByValue(t4Vector a, const t4Vector& b)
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

/** Vec4Dot with a "memory" clobber. */
static inline float Vec4DotClobber(const t4Vector& a, const t4Vector& b)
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
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    return Vec4Dot(a, b);
#endif
}

/** Vec4Dot with b as an "o" (offsettable memory) operand. */
static inline float Vec4DotOffsettableSecond(const t4Vector& a, const t4Vector& b)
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
static inline float Vec4DotSecondByValue(const t4Vector& a, t4Vector b)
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

/** Vec4Dot taking a and b by value (copies at the call site). */
static inline float Vec4DotBothByValue(t4Vector a, t4Vector b)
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

/** Vec4Dot, as a Volatile asm statement. */
static inline float Vec4DotVolatile(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__ __volatile__(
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

/**
 * Vec4Dot with the sum read straight into the result's general register (no mtc1),
 * as a Volatile asm statement.
 */
static inline float Vec4DotGprVolatile(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    float r;
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf5, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %0, $vf4\n"
        : "=r"(r)
        : "m"(a), "m"(b));
    return r;
#else
    return Vec4Dot(a, b);
#endif
}

/** The length of v over all four components: the square root of Vec4Dot(v, v), through Q. */
static inline float Vec4Length(const t4Vector& v)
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

/** Vec4Length with Q read straight into the result's general register (no mtc1). */
static inline float Vec4LengthGpr(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %0, $vi22\n"
        : "=r"(r)
        : "m"(v));
    return r;
#else
    return Vec4Length(v);
#endif
}

/** Vec4Length with a "memory" clobber. */
static inline float Vec4LengthClobber(const t4Vector& v)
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
        : "m"(v)
        : "memory");
    return r;
#else
    return Vec4Length(v);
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
static inline float Vec3DistanceSquared(const t4Vector& a, const t4Vector& b)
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
static inline t4Vector Vec4Normalize(const t4Vector& v)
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
    t4Vector r = {v.x * inv, v.y * inv, v.z * inv, v.w * inv};
    return r;
#endif
}

/** Vec4Normalize without the "memory" clobber. */
static inline t4Vector Vec4NormalizeNoClobber(const t4Vector& v)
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
        : "m"(v));
    return r;
#else
    return Vec4Normalize(v);
#endif
}

/** v = Vec4Normalize(v). */
static inline void Vec4NormalizeInPlace(t4Vector& v)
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
static inline t4Vector Vec4Add(const t4Vector& a, const t4Vector& b)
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
    t4Vector r = {a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
    return r;
#endif
}

/** Vec4Add without the "memory" clobber. */
static inline t4Vector Vec4AddNoClobber(const t4Vector& a, const t4Vector& b)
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
    return r;
#else
    return Vec4Add(a, b);
#endif
}

/** d = Vec4Add(a, b), the asm writing a local that is then copied to d. */
static inline void Vec4AddOutCopy(t4Vector& d, const t4Vector& a, const t4Vector& b)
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

/** a += b, all four components (a is one "+m" operand). */
static inline void Vec4AddInPlace(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlace without the "memory" clobber. */
static inline void Vec4AddInPlaceNoClobber(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b));
#else
    a = Vec4Add(a, b);
#endif
}

/** Vec4AddInPlace inside .set push / .set noreorder / .set pop. */
static inline void Vec4AddInPlaceNoReorder(t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSetReorder(t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSplit(t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSplitNoReorder(t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSplitNoClobber(t4Vector& a, const t4Vector& b)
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

/** Vec4AddInPlaceSplit without the "memory" clobber, taking b by value (a copy at the call site). */
static inline void Vec4AddInPlaceSplitByValue(t4Vector& a, t4Vector b)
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
static inline void Vec4AddInPlaceSplitByValueNoReorder(t4Vector& a, t4Vector b)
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
static inline void Vec4AddOut(t4Vector& r, const t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddOutCopyNoClobber(t4Vector& d, const t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddOutCopy(t4Vector* d, const t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSplitNoClobberNoReorder(t4Vector& a, const t4Vector& b)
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
static inline void Vec4AddInPlaceSplitNoClobberSetReorder(t4Vector& a, const t4Vector& b)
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

/** Vec4AddInPlaceSplit returning a reference to a. */
static inline t4Vector& Vec4AddInPlaceSplitRef(t4Vector& a, const t4Vector& b)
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
    return a;
#else
    a = Vec4Add(a, b);
    return a;
#endif
}

/** a - b, all four components. */
static inline t4Vector Vec4Sub(const t4Vector& a, const t4Vector& b)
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
    t4Vector r = {a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
    return r;
#endif
}

/** Vec4Sub without the "memory" clobber. */
static inline t4Vector Vec4SubNoClobber(const t4Vector& a, const t4Vector& b)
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
    return r;
#else
    return Vec4Sub(a, b);
#endif
}

/** r = Vec4Sub(a, b), the asm writing r directly. */
static inline void Vec4SubOut(t4Vector& r, const t4Vector& a, const t4Vector& b)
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
static inline void Vec4SubOutCopy(t4Vector& d, const t4Vector& a, const t4Vector& b)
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

/** a -= b, all four components (a is one "+m" operand). */
static inline void Vec4SubInPlace(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlace without the "memory" clobber. */
static inline void Vec4SubInPlaceNoClobber(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b));
#else
    a = Vec4Sub(a, b);
#endif
}

/** a -= b, with a passed as a separate "=m" output and "m" input. */
static inline void Vec4SubInPlaceSplit(t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4Sub with a as an "o" (offsettable memory) operand. */
static inline t4Vector Vec4SubOffsettableFirst(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "o"(a), "m"(b)
        : "memory");
    return r;
#else
    return Vec4Sub(a, b);
#endif
}

/** Vec4SubOutCopy without the "memory" clobber. */
static inline void Vec4SubOutCopyNoClobber(t4Vector& d, const t4Vector& a, const t4Vector& b)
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
static inline void Vec4SubOutCopy(t4Vector* d, const t4Vector& a, const t4Vector& b)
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

/** Vec4SubInPlace taking b by value (a copy at the call site). */
static inline void Vec4SubInPlaceByValue(t4Vector& a, t4Vector b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(a)
        : "m"(b)
        : "memory");
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlace inside .set noreorder / .set reorder. */
static inline void Vec4SubInPlaceSetReorder(t4Vector& a, const t4Vector& b)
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
static inline void Vec4SubInPlaceSplitNoReorder(t4Vector& a, const t4Vector& b)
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

/** Vec4SubInPlaceSplitNoReorder without the "memory" clobber. */
static inline void Vec4SubInPlaceSplitNoClobberNoReorder(t4Vector& a, const t4Vector& b)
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
        : "m"(a), "m"(b));
#else
    a = Vec4Sub(a, b);
#endif
}

/** Vec4SubInPlaceSplit without the "memory" clobber, inside .set noreorder / .set reorder. */
static inline void Vec4SubInPlaceSplitNoClobberSetReorder(t4Vector& a, const t4Vector& b)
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

/** Vec4Sub, as a Volatile asm statement. */
static inline t4Vector Vec4SubVolatile(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    return Vec4Sub(a, b);
#endif
}

/** Vec4SubNoClobber, as a Volatile asm statement. */
static inline t4Vector Vec4SubNoClobberVolatile(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__ __volatile__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b));
    return r;
#else
    return Vec4Sub(a, b);
#endif
}

/** Vec4SubOut without the "memory" clobber, as a Volatile asm statement. */
static inline void Vec4SubOutNoClobberVolatile(t4Vector& r, const t4Vector& a, const t4Vector& b)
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
static inline t4Vector Vec4Scale(const t4Vector& v, float s)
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
    t4Vector r = {v.x * s, v.y * s, v.z * s, v.w * s};
    return r;
#endif
}

/** Vec4Scale without the "memory" clobber. */
static inline t4Vector Vec4ScaleNoClobber(const t4Vector& v, float s)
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

/** Vec4Scale with v as an "o" (offsettable memory) operand instead of "m". */
static inline t4Vector Vec4ScaleOffsettable(const t4Vector& v, float s)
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
    return r;
#else
    return Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOffsettable taking v by pointer. */
static inline t4Vector Vec4ScaleOffsettable(const t4Vector* v, float s)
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
        : "o"(*v), "f"(s)
        : "memory");
    return r;
#else
    return Vec4Scale(*v, s);
#endif
}

/** r = Vec4Scale(v, s), the asm writing r directly. */
static inline void Vec4ScaleOut(t4Vector& r, const t4Vector& v, float s)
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
static inline void Vec4ScaleOutCopy(t4Vector& d, const t4Vector& v, float s)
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
static inline void Vec4ScaleOffsettableOutCopy(t4Vector& d, const t4Vector& v, float s)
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
static inline void Vec4ScaleInPlace(t4Vector& v, float s)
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

/** Vec4ScaleInPlace without the "memory" clobber. */
static inline void Vec4ScaleInPlaceNoClobber(t4Vector& v, float s)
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
        : "f"(s));
#else
    v = Vec4Scale(v, s);
#endif
}

/** v *= s, with v passed as a separate "=m" output and "m" input. */
static inline void Vec4ScaleInPlaceSplit(t4Vector& v, float s)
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

/** Vec4ScaleInPlaceSplit without the "memory" clobber. */
static inline void Vec4ScaleInPlaceSplitNoClobber(t4Vector& v, float s)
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
        : "m"(v), "f"(s));
#else
    v = Vec4Scale(v, s);
#endif
}

/** Vec4Scale with the factor first. */
static inline t4Vector Vec4Scale(float s, const t4Vector& v)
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

/** Vec4ScaleOffsettable with the factor first. */
static inline t4Vector Vec4ScaleOffsettable(float s, const t4Vector& v)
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
    return r;
#else
    return Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOffsettable without the "memory" clobber. */
static inline t4Vector Vec4ScaleOffsettableNoClobber(const t4Vector& v, float s)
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
        : "o"(v), "f"(s));
    return r;
#else
    return Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOffsettableNoClobber taking v by pointer. */
static inline t4Vector Vec4ScaleOffsettableNoClobber(const t4Vector* v, float s)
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
        : "o"(*v), "f"(s));
    return r;
#else
    return Vec4Scale(*v, s);
#endif
}

/** Vec4Scale inside .set push / .set noreorder / .set pop. */
static inline t4Vector Vec4ScaleNoReorder(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    return Vec4Scale(v, s);
#endif
}

/** Vec4ScaleOut without the "memory" clobber. */
static inline void Vec4ScaleOutNoClobber(t4Vector& r, const t4Vector& v, float s)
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

/** Vec4ScaleInPlaceSplitNoClobber taking v by pointer. */
static inline void Vec4ScaleInPlaceSplitNoClobber(t4Vector* v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(*v), "=&r"(t)
        : "m"(*v), "f"(s));
#else
    *v = Vec4Scale(*v, s);
#endif
}

/** Vec4Scale, as a Volatile asm statement. */
static inline t4Vector Vec4ScaleVolatile(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__ __volatile__(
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

/** Vec4ScaleNoClobber, as a Volatile asm statement. */
static inline t4Vector Vec4ScaleNoClobberVolatile(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__ __volatile__(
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

/** Vec4ScaleInPlace, as a Volatile asm statement. */
static inline void Vec4ScaleInPlaceVolatile(t4Vector& v, float s)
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

/** Vec4ScaleInPlaceSplitNoClobber, as a Volatile asm statement. */
static inline void Vec4ScaleInPlaceSplitNoClobberVolatile(t4Vector& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__ __volatile__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(v), "=&r"(t)
        : "m"(v), "f"(s));
#else
    v = Vec4Scale(v, s);
#endif
}

/** v times 1 / s, all four components (the reciprocal through Q). */
static inline t4Vector Vec4Div(const t4Vector& v, float s)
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

/** Vec4Div without the "memory" clobber. */
static inline t4Vector Vec4DivNoClobber(const t4Vector& v, float s)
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
        : "m"(v), "f"(s));
    return r;
#else
    return Vec4Div(v, s);
#endif
}

/** Vec4Div inside .set push / .set noreorder / .set pop. */
static inline t4Vector Vec4DivNoReorder(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        ".set pop\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    return Vec4Div(v, s);
#endif
}

/** v = Vec4Div(v, s) (v is one "+m" operand). */
static inline void Vec4DivInPlace(t4Vector& v, float s)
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

/** Vec4DivInPlace without the "memory" clobber. */
static inline void Vec4DivInPlaceNoClobber(t4Vector& v, float s)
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
        : "f"(s));
#else
    v = Vec4Div(v, s);
#endif
}

/** Vec4DivNoClobber, as a Volatile asm statement. */
static inline t4Vector Vec4DivNoClobberVolatile(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__ __volatile__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s));
    return r;
#else
    return Vec4Div(v, s);
#endif
}

/** The cross product a x b of the x, y, z fields; w = 0 (the asm subtracts the register's own w from itself). */
static inline t4Vector Vec3Cross(const t4Vector& a, const t4Vector& b)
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
    return r;
#else
    t4Vector r = {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x, 0.0f};
    return r;
#endif
}

/** Vec3Cross without the "memory" clobber. */
static inline t4Vector Vec3CrossNoClobber(const t4Vector& a, const t4Vector& b)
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
static inline void Vec3CrossOut(t4Vector& r, const t4Vector& a, const t4Vector& b)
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

/** Vec3Cross with b as an "o" (offsettable memory) operand. */
static inline t4Vector Vec3CrossOffsettableSecond(const t4Vector& a, const t4Vector& b)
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
        : "m"(a), "o"(b)
        : "memory");
    return r;
#else
    return Vec3Cross(a, b);
#endif
}

/** Vec3CrossOut with a as an "o" (offsettable memory) operand. */
static inline void Vec3CrossOutOffsettableFirst(t4Vector& r, const t4Vector& a, const t4Vector& b)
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
static inline void Vec3CrossOutCopy(t4Vector& d, const t4Vector& a, const t4Vector& b)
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
static inline void Vec3CrossOffsettableOutCopy(t4Vector& d, const t4Vector& a, const t4Vector& b)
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
static inline t4Vector QuatMul(const t4Vector& a, const t4Vector& b)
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
    t4Vector r = {a.x * b.w + b.x * a.w + axb.x, a.y * b.w + b.y * a.w + axb.y,
                  a.z * b.w + b.z * a.w + axb.z, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
    return r;
#endif
}

/** v rotated by the unit quaternion q: v + 2 q.w (q x v) + 2 q x (q x v) on x, y, z; w = 0 (as in Vec3Cross). */
static inline t4Vector QuatRotate(const t4Vector& q, const t4Vector& v)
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
    t4Vector qv = Vec3Cross(q, v);
    t4Vector qqv = Vec3Cross(q, qv);
    t4Vector r = {v.x + 2.0f * q.w * qv.x + 2.0f * qqv.x, v.y + 2.0f * q.w * qv.y + 2.0f * qqv.y,
                  v.z + 2.0f * q.w * qv.z + 2.0f * qqv.z, 0.0f};
    return r;
#endif
}

/** r = QuatRotate(q, v), the asm writing r directly. */
static inline void QuatRotateOut(t4Vector& r, const t4Vector& q, const t4Vector& v)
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
    r = QuatRotate(q, v);
#endif
}

/**
 * m = the rotation matrix of the unit quaternion q (rows 0-2, w column 0) and row 3 = (0, 0, 0, 1),
 * as a Volatile asm statement.
 */
static inline void QuatToMat4Volatile(t4Matrix* m, const t4Vector& q)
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
    t4Vector r0 = {1.0f - 2.0f * (y * y + z * z), 2.0f * (x * y + z * w), 2.0f * (x * z - y * w), 0.0f};
    t4Vector r1 = {2.0f * (x * y - z * w), 1.0f - 2.0f * (z * z + x * x), 2.0f * (y * z + x * w), 0.0f};
    t4Vector r2 = {2.0f * (x * z + y * w), 2.0f * (y * z - x * w), 1.0f - 2.0f * (x * x + y * y), 0.0f};
    t4Vector r3 = {0.0f, 0.0f, 0.0f, 1.0f};
    m->row[0] = r0;
    m->row[1] = r1;
    m->row[2] = r2;
    m->row[3] = r3;
#endif
}

/** QuatToMat4Volatile on a matrix reference. */
static inline void QuatToMat4Volatile(t4Matrix& m, const t4Vector& q)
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
static inline void QuatToMat4SetReorderVolatile(void* m, const t4Vector& q)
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
static inline void QuatToMat4SetReorderVolatile(t4Matrix* m, const t4Vector* q)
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
static inline void QuatPosToMat4Volatile(void* m, const t4Vector& q, const t4Vector& p)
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
static inline t4Vector Mat4MulVec(const t4Matrix* m, const t4Vector& v)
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
static inline void Mat4MulVecOut(t4Vector& r, const t4Vector& v, const float* m)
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

/** m = b * m for row vectors: Mat4MulVolatile(m, m, b). */
static inline void Mat4MulInPlaceVolatile(t4Matrix* m, const t4Matrix* b)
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
        : "r"(m), "r"(b)
        : "memory");
#else
    t4Matrix r;
    for (int i = 0; i < 4; i++)
        r.row[i] = Mat4MulVec(m, b->row[i]);
    *m = r;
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

/** Mat4MulVec on a matrix reference, inside .set noreorder / .set reorder, as a Volatile asm statement. */
static inline t4Vector Mat4MulVecSetReorderVolatile(const t4Matrix& m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__ __volatile__(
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
        : "=m"(r)
        : "r"(&m), "m"(v)
        : "memory");
    return r;
#else
    return Mat4MulVec(&m, v);
#endif
}

/**
 * m's position row (row 3) becomes Mat4MulVec(m, v): with v.w = 1, a move by v along m's own axes.
 * Inside .set noreorder / .set reorder, as a Volatile asm statement.
 */
static inline void Mat4TranslateLocalSetReorderVolatile(t4Matrix* m, const t4Vector& v)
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
static inline void Mat4TranslateLocalSetReorderVolatile(void* m, const t4Vector& v)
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
static inline void Mat4TranslateLocalSetReorderVolatile(t4Matrix* m, const t4Vector* v)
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
