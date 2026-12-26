#ifndef EALIB_REALSHAPE_SHPSUBS_SHARED_H
#define EALIB_REALSHAPE_SHPSUBS_SHARED_H

// Private types and helpers used by several of the files that were ealib/seg_2B4578.c.

#include "common.h"
#include "eeasm.h"

/**
 * x truncated to an int.
 *
 * PORT: EA's own cvt.w.s / mfc1 asm, with $f4 as its fixed scratch register: retail converts through $f4 here and in
 * func_003BC0B0 and func_003C8D00 (the same sound library) although $f1-$f3 are free, which gcc's own float to int
 * conversion never does.
 */
static __inline__ int SNDI_ftoi(float x) {
#if EE_INLINE_ASM
    int i;
    __asm__("cvt.w.s $f4, %1\n\tmfc1 %0, $f4" : "=r"(i) : "f"(x) : "$f4");
    return i;
#else
    return (int)x;
#endif /* EE_INLINE_ASM */
}

/**
 * x rounded to the nearest int, halves away from zero (EA's SNDI_ftoiround).
 *
 * PORT: EA's own asm, with $f4 as its fixed scratch register (see SNDI_ftoi above). The add belongs to it: retail
 * never fills the branch before it from the join, as gcc does with an add of its own.
 */
static __inline__ int SNDI_ftoiround(float x) {
#if EE_INLINE_ASM
    int i;
    float round = 0.5f;
    if (x < 0.0f) {
        round = -0.5f;
    }
    __asm__ __volatile__("add.s %1, %1, %2\n\tcvt.w.s $f4, %1\n\tmfc1 %0, $f4" : "=r"(i), "+f"(round) : "f"(x) : "$f4");
    return i;
#else
    return (int)(x + (x < 0.0f ? -0.5f : 0.5f));
#endif /* EE_INLINE_ASM */
}

#endif // EALIB_REALSHAPE_SHPSUBS_SHARED_H
