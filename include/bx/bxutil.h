#ifndef BX_BXUTIL_H
#define BX_BXUTIL_H

// bx/bxutil.cpp: its functions and data outside a class.

#include "common.h"
#include "bx/hashvalue.h"
#include "eefpu.h"
#include "minmax.h"

extern const uint AIrandom[];
extern const uint BXrandom[];
extern void* InitSeed[];

extern "C" uint cBxPseudoRng_NextInt(uint* state);
extern "C" void cBxPseudoRng_Seed(uint* state, uint seed);
float AIrandf(float low, float high);
float AIrangernd(float param_1, float param_2);
unsigned int AIrand();
unsigned int BXrand();
void AIgetseed(void* self);
void AIsetseed(void* self);
void BXsrand(uint seed);
void cRandom_init(void* self);

// The macros, which work an argument out twice; MinOf and MaxOf (minmax.h) do not. The game has both.
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#ifdef __cplusplus
// EA's small float helpers (On Tour's names; its asserts put them in bxutil.h).

/** A random float in [0, 1): the random bits become the mantissa of a float in [1, 2). */
inline float frand()
{
    union {
        int i;
        float f;
    } v;
    v.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return v.f - 1.0f;
}

/** A random float in [lo, hi). */
inline float frand(float lo, float hi)
{
    return lo + (hi - lo) * frand();
}

/** v, held between lo and hi. */
inline float bracket(float lo, float v, float hi)
{
    return lo <= v ? MinOf(v, hi) : lo;
}

/** From a to b as t goes from 0 to 1 (name ours; the cameras have a lerp that rounds otherwise). */
inline float interpolate(const float& a, const float& b, float t)
{
    return a + (b - a) * t;
}

/** val moved toward des by at most step. */
inline float rateslide(float val, float des, float step)
{
    float result;
    if (des + step < val)
        result = val - step;
    else if (val < des - step)
        result = val + step;
    else
        result = des;
    return result;
}

inline int rateslide(int val, int des, int step)
{
    int result;
    if (des + step < val)
        result = val - step;
    else if (val < des - step)
        result = val + step;
    else
        result = des;
    return result;
}

/** 0 up to minX, 1 from maxX on, linear in between. */
inline float rampStep(const float minX, const float maxX, const float x)
{
    return minX <= x ? (x <= maxX ? (x - minX) / (maxX - minX) : 1.0f) : 0.0f;
}

/** The S curve 3x^2 - 2x^3, for x from 0 to 1. */
inline float smoothStep_0_to_1(const float x)
{
    float x2 = x * x;
    float result = x2 * 3.0f - x2 * 2.0f * x;
    if (result > 1.0f)
        result = 1.0f;
    return result;
}

/** 0 up to minX, 1 from maxX on, an S curve in between. */
inline float smoothStep(const float minX, const float maxX, const float x)
{
    if (minX <= x) {
        if (x <= maxX) {
            float t = (x - minX) / (maxX - minX);
            float t2 = t * t;
            float y = t2 * 3.0f - t * 2.0f * t2;
            if (y > 1.0f)
                y = 1.0f;
            return y;
        }
        return 1.0f;
    }
    return 0.0f;
}

/** Moves a value kept from the last tick toward target; smoothness is the share of the old value that stays. */
inline void asymptote(float& newVal, float& lastVal, float target, float smoothness)
{
    lastVal = newVal = smoothness * lastVal + (1.0f - smoothness) * target;
}

/** An angle brought into [-pi, pi). */
inline float minradian(float a)
{
    return a - FloorF(a * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}
#endif /* __cplusplus */

#endif // BX_BXUTIL_H
