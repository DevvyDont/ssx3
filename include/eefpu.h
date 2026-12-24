#ifndef EEFPU_H
#define EEFPU_H

#include "eeasm.h"

// Scalar float helpers on the EE's floating-point unit (COP1), written once for every unit.
//
// The game takes absolute values, square roots and float -> int -> float truncations with single FPU instructions:
// abs.s, sqrt.s, and cvt.w.s + cvt.s.w (the round trip stays in an FPU register). g++ 2.95 compiles the C spellings
// differently (sqrtf becomes an errno-checked call; a cast goes through a general register), so the units inlined
// one-line asm helpers.
//
// PORT: under g++ 2.95 (the PS2 build) each helper is the unit copies' inline asm (copies that differed only in a space
// after a comma are one helper here); the constraint letters shape the surrounding code, so copies that differ in
// them are separate helpers. Every other compiler (clang: the readability scorer, the host port) gets plain C.
//
// Variant suffixes:
//   EarlyClobber  the result is an early-clobber output ("=&f"): it never shares a register with the input
//   InPlace       updates its argument, passed as one "+f" operand


/** The absolute value of x. */
static inline float AbsF(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("abs.s %0,%1" : "=f"(r) : "f"(x));
    return r;
#else
    return __builtin_fabsf(x);
#endif
}

/** The square root of x (no errno check). */
static inline float SqrtF(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x));
    return r;
#else
    return __builtin_sqrtf(x);
#endif
}

/** x rounded toward zero, as a float. */
static inline float TruncF(float x)
{
#if EE_INLINE_ASM
    float t;
    __asm__("cvt.w.s %0,%1\n\tcvt.s.w %0,%0" : "=f"(t) : "f"(x));
    return t;
#else
    return (float)(int)x;
#endif
}

/** TruncF with an early-clobber result. */
static inline float TruncFEarlyClobber(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("cvt.w.s %0,%1\n\tcvt.s.w %0,%0" : "=&f"(r) : "f"(x));
    return r;
#else
    return (float)(int)x;
#endif
}

/** x = TruncF(x), in place; returns the truncated value as an int as well. */
static inline int TruncFInPlace(float& x)
{
#if EE_INLINE_ASM
    int q;
    __asm__("cvt.w.s %0, %0\n\tmfc1 %1, %0\n\tcvt.s.w %0, %0" : "+f"(x), "=r"(q));
    return q;
#else
    int q = (int)x;
    x = (float)q;
    return q;
#endif
}

/** x rounded toward minus infinity, as a float: TruncF, less one where that rounded a negative x up. */
static inline float FloorF(float x)
{
#if EE_INLINE_ASM
    float t;
    __asm__("cvt.w.s %0,%1\n\tcvt.s.w %0,%0" : "=f"(t) : "f"(x));
    if (x < t) {
        t -= 1.0f;
    }
    return t;
#else
    float t = TruncF(x);
    if (x < t) {
        t -= 1.0f;
    }
    return t;
#endif
}

/** x rounded toward plus infinity, as a float: TruncF, plus one where that rounded a positive x down. */
static inline float CeilF(float x)
{
#if EE_INLINE_ASM
    float t;
    __asm__("cvt.w.s %0,%1\n\tcvt.s.w %0,%0" : "=f"(t) : "f"(x));
    if (t < x) {
        t += 1.0f;
    }
    return t;
#else
    float t = TruncF(x);
    if (t < x) {
        t += 1.0f;
    }
    return t;
#endif
}

/** x rounded toward minus infinity, as an int (the truncated int, less one where that rounded a negative x up). */
static inline int FloorToInt(float x)
{
#if EE_INLINE_ASM
    float t;
    int q;
    __asm__("cvt.w.s %0, %2\n\tmfc1 %1, %0\n\tcvt.s.w %0, %0" : "=&f"(t), "=r"(q) : "f"(x));
    if (x < t) {
        q--;
    }
    return q;
#else
    int q = (int)x;
    if (x < (float)q) {
        q--;
    }
    return q;
#endif
}

/**
 * a / b with the EE FPU's division by zero (div.s): the EE has no Inf / NaN, so a zero divisor gives +-max, negative
 * when exactly one of a and b is negative (0 / 0 included). The PS2 build compiles the plain division; the host,
 * where x / 0 is Inf or NaN, returns what the EE does.
 *
 * @param a  the dividend
 * @param b  the divisor
 * @return a / b, or +-max for a zero b
 */
static inline float DivF(float a, float b)
{
#ifdef HOST
    if (b == 0.0f) {
        return __builtin_signbit(a) != __builtin_signbit(b) ? -__FLT_MAX__ : __FLT_MAX__;
    }
#endif /* HOST */
    return a / b;
}

// The arcsine and the arctangent are hand-written assembly (bx/math3d); the arccosine goes through the arcsine.
extern "C" float func_0031C128(float x);
extern "C" float func_0031C228(float x);

/** The arcsine of x, in radians. */
static inline float ASinF(float x)
{
    return func_0031C128(x);
}

/** The arccosine of x, in radians. */
static inline float ACosF(float x)
{
    return 1.5707964f - func_0031C128(x);
}

/** The arctangent of x, in radians. */
static inline float ATanF(float x)
{
    return func_0031C228(x);
}

/**
 * DivF where the PS2 object must not move: the PS2 build expands to the plain `(a) / (b)` expression, so its code
 * is the original division's; the host calls DivF. An inline call evaluates a macro argument once, which can move
 * the PS2 register allocation (the speed-boost trail in visualfx/boardwakefx.cpp).
 */
#ifdef HOST
#define DIVF_EXPR(a, b) DivF((a), (b))
#else
#define DIVF_EXPR(a, b) ((a) / (b))
#endif /* HOST */

/** The angle of the direction (x, y), in radians: -pi to pi, 0 for (0, 0). */
static inline float ATan2F(float y, float x)
{
    if (x == 0.0f) {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float angle = ATanF(y / x);
    if (x < 0.0f) {
        if (y > 0.0f)
            angle += 3.1415927f;
        else
            angle -= 3.1415927f;
    }
    return angle;
}

#endif /* EEFPU_H */
