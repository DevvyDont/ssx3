#ifndef VISUALFX_POWERUPFX_SHARED_H
#define VISUALFX_POWERUPFX_SHARED_H

// Private types and helpers used by several of the files that were seg/seg_1F1548.cpp.

#include "common.h"
#include "bx/math3d.h"

// PORT: PS2-only VU0 inline asm (4x4 matrix copy).
static inline void CopyMat_1150(t4Matrix* dst, const t4Matrix* src)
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
#endif /* EE_INLINE_ASM */
}

#endif // VISUALFX_POWERUPFX_SHARED_H
