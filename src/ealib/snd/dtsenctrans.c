#include "common.h"
#include "eeasm.h"
#include "ealib/dtsenc.h"

#ifdef SKIP_ASM
#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (load eight vec4 rows into vf1..vf8).
static inline void vu0LoadRows1to8(const void *p) {
    __asm__ volatile(
        "lqc2       $vf1, 0x0(%0)\n"
        "lqc2       $vf2, 0x10(%0)\n"
        "lqc2       $vf3, 0x20(%0)\n"
        "lqc2       $vf4, 0x30(%0)\n"
        "lqc2       $vf5, 0x40(%0)\n"
        "lqc2       $vf6, 0x50(%0)\n"
        "lqc2       $vf7, 0x60(%0)\n"
        "lqc2       $vf8, 0x70(%0)\n"
        : : "r"(p) : "memory");
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_transformStage8);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only VU0 inline asm (load eight vec4 rows into vf1..vf8).
/* --- used by DTSENC_transformStage7 and later family members --- */
typedef struct { int w[4]; } __attribute__((aligned(16))) V4_FD60;

#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (load two twiddle vectors into vf15 and vf16).
static inline void vu0LoadTwiddles15and16(const V4_FD60 *p) {
    __asm__ volatile(
        "lqc2       $vf15, 0x0(%0)\n"
        "lqc2       $vf16, 0x10(%0)\n"
        : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf9..vf12 to rows 0..3).
static inline void vu0StoreResults4(void *p) {
    __asm__ volatile(
        "sqc2       $vf9, 0x0(%0)\n"
        "sqc2       $vf10, 0x10(%0)\n"
        "sqc2       $vf11, 0x20(%0)\n"
        "sqc2       $vf12, 0x30(%0)\n"
        : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf9 and vf10 to rows 4 and 5).
static inline void vu0StoreResults5and6(void *p) {
    __asm__ volatile(
        "sqc2       $vf9, 0x40(%0)\n"
        "sqc2       $vf10, 0x50(%0)\n"
        : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf11 to row 6).
static inline void vu0StoreV11At60(void *p) {
    __asm__ volatile("sqc2       $vf11, 0x60(%0)\n" : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (store vf12 to row 7).
static inline void vu0StoreV12At70Of(void *p) {
    __asm__ volatile("sqc2       $vf12, 0x70(%0)\n" : : "r"(p) : "memory");
}
#endif /* EE_INLINE_ASM */

/* --- used by DTSENC_transformStage8 and later family members --- */
typedef struct { float lanes[4]; } __attribute__((aligned(16))) V4_FE80;

#if EE_INLINE_ASM
// PORT: PS2-only VU0 inline asm (add the upper four rows to the lower four: vf9..vf12 = vf1..vf4 + vf5..vf8).
static inline void vu0AddRowHalves(void) {
    __asm__ volatile(
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n");
}

// PORT: PS2-only VU0 inline asm (scale vf9..vf12 per lane by vf15).
static inline void vu0ScaleResultsBy15(void) {
    __asm__ volatile(
        "vmulx.xyzw $vf9, $vf9, $vf15x\n"
        "vmuly.xyzw $vf10, $vf10, $vf15y\n"
        "vmulz.xyzw $vf11, $vf11, $vf15z\n"
        "vmulw.xyzw $vf12, $vf12, $vf15w\n");
}

// PORT: PS2-only VU0 inline asm (subtract lower four rows from the upper four, reversed order).
static inline void vu0SubRowHalvesRev(void) {
    __asm__ volatile(
        "vsub.xyzw  $vf9, $vf8, $vf4\n"
        "vsub.xyzw  $vf10, $vf7, $vf3\n"
        "vsub.xyzw  $vf11, $vf6, $vf2\n"
        "vsub.xyzw  $vf12, $vf5, $vf1\n");
}

// PORT: PS2-only VU0 inline asm (scale vf9..vf12 per lane by vf16).
static inline void vu0ScaleResultsBy16(void) {
    __asm__ volatile(
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n");
}

// PORT: PS2-only VU0 inline asm (load the third twiddle vector into vf16).
static inline void vu0LoadTwiddle16At20(const V4_FE80 *p) {
    __asm__ volatile("lqc2       $vf16, 0x20(%0)\n" : : "r"(p) : "memory");
}

// PORT: PS2-only VU0 inline asm (loop: scale rows 5..8 per lane by vf16).
static inline void vu0ScaleRows5to8By16(void) {
    __asm__ volatile(
        "vmulx.xyzw $vf5, $vf5, $vf16x\n"
        "vmuly.xyzw $vf6, $vf6, $vf16y\n"
        "vmulz.xyzw $vf7, $vf7, $vf16z\n"
        "vmulw.xyzw $vf8, $vf8, $vf16w\n");
}

// PORT: PS2-only VU0 inline asm (loop: subtract scaled upper rows from lower rows).
static inline void vu0SubRowHalves(void) {
    __asm__ volatile(
        "vsub.xyzw  $vf9, $vf4, $vf8\n"
        "vsub.xyzw  $vf10, $vf3, $vf7\n"
        "vsub.xyzw  $vf11, $vf2, $vf6\n"
        "vsub.xyzw  $vf12, $vf1, $vf5\n");
}
#endif /* EE_INLINE_ASM */

/**
 * Transform stage of the DTS filterbank: butterflies of upper and lower row halves scaled per lane.
 *
 * Loads twiddles from @p dst (vf15, vf16, then the third vector at +0x20 for the later blocks) and writes four blocks
 * of eight rows to @p output. Called by DTSENC_analyzeChannel with the table +0xA30 of the work area.
 *
 * @param src  the input rows
 * @param dst  the twiddle-factor table (misnamed: it is only read)
 * @param output  the output rows
 */
void DTSENC_transformStage8(V4_FE80 *src, V4_FE80 *dst, V4_FE80 *output) {
#if EE_INLINE_ASM
    int i;
    vu0LoadTwiddles15and16(dst);
    vu0LoadRows1to8(src);
    vu0AddRowHalves();
    vu0ScaleResultsBy15();
    vu0StoreResults4(output);
    vu0SubRowHalvesRev();
    vu0ScaleResultsBy16();
    vu0StoreResults5and6(output);
    i = 3;
    vu0StoreV11At60(output);
    src += 8;
    vu0StoreV12At70Of(output);
    output += 8;
    vu0LoadTwiddle16At20(dst);
top:
    vu0LoadRows1to8(src);
    vu0ScaleRows5to8By16();
    vu0AddRowHalves();
    vu0StoreResults4(output);
    vu0SubRowHalves();
    vu0StoreResults5and6(output);
    i--;
    vu0StoreV11At60(output);
    src += 8;
    vu0StoreV12At70Of(output);
    output += 8;
    if (i != 0) goto top;
#else
    float values[8]; /* one lane of a block, read before output is written */
    int block, k, lane;

    /* first block: halves summed and scaled by dst[0], mirrored differences scaled by dst[1] */
    for (lane = 0; lane < 4; lane++) {
        for (k = 0; k < 8; k++)
            values[k] = src[k].lanes[lane];
        for (k = 0; k < 4; k++) {
            output[k].lanes[lane] = (values[k] + values[4 + k]) * dst[0].lanes[k];
            output[4 + k].lanes[lane] = (values[7 - k] - values[3 - k]) * dst[1].lanes[k];
        }
    }
    /* the other blocks: the second half rotated by dst[2], then a mirrored butterfly */
    for (block = 8; block < 32; block += 8) {
        for (lane = 0; lane < 4; lane++) {
            for (k = 0; k < 8; k++)
                values[k] = src[block + k].lanes[lane];
            for (k = 0; k < 4; k++) {
                float rotated = values[4 + k] * dst[2].lanes[k];
                output[block + k].lanes[lane] = values[k] + rotated;
                output[block + 7 - k].lanes[lane] = values[k] - rotated;
            }
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_transformStage9);
#ifdef SKIP_ASM
/**
 * Transform stage of the DTS filterbank: butterfly add/sub of matrix rows, scaled per lane (VU0 asm).
 *
 * Called by DTSENC_analyzeChannel with the table +0xA34 of the work area.
 *
 * @param in  the input rows
 * @param scale  the per-lane scale table
 * @param out  the output rows
 */
// PORT: PS2-only VU0 inline asm (butterfly add/sub of matrix rows, scaled per lane).
void DTSENC_transformStage9(void *in, void *scale, void *out) {
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n"
        ".set noreorder\n"
        "lqc2       $vf15, 0x0(%1)\n"
        "lqc2       $vf16, 0x30(%1)\n"
        "lqc2       $vf1, 0x0(%0)\n"
        "lqc2       $vf2, 0x10(%0)\n"
        "lqc2       $vf3, 0x20(%0)\n"
        "lqc2       $vf4, 0x30(%0)\n"
        "lqc2       $vf5, 0x80(%0)\n"
        "lqc2       $vf6, 0x90(%0)\n"
        "lqc2       $vf7, 0xA0(%0)\n"
        "lqc2       $vf8, 0xB0(%0)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf15x\n"
        "vmuly.xyzw $vf10, $vf10, $vf15y\n"
        "vmulz.xyzw $vf11, $vf11, $vf15z\n"
        "vmulw.xyzw $vf12, $vf12, $vf15w\n"
        "sqc2       $vf9, 0x0(%2)\n"
        "sqc2       $vf10, 0x10(%2)\n"
        "sqc2       $vf11, 0x20(%2)\n"
        "sqc2       $vf12, 0x30(%2)\n"
        "vsub.xyzw  $vf9, $vf8, $vf4\n"
        "vsub.xyzw  $vf10, $vf7, $vf3\n"
        "vsub.xyzw  $vf11, $vf6, $vf2\n"
        "vsub.xyzw  $vf12, $vf5, $vf1\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0xC0(%2)\n"
        "sqc2       $vf10, 0xD0(%2)\n"
        "sqc2       $vf11, 0xE0(%2)\n"
        "sqc2       $vf12, 0xF0(%2)\n"
        "lqc2       $vf15, 0x10(%1)\n"
        "lqc2       $vf16, 0x20(%1)\n"
        "lqc2       $vf1, 0x40(%0)\n"
        "lqc2       $vf2, 0x50(%0)\n"
        "lqc2       $vf3, 0x60(%0)\n"
        "lqc2       $vf4, 0x70(%0)\n"
        "lqc2       $vf5, 0xC0(%0)\n"
        "lqc2       $vf6, 0xD0(%0)\n"
        "lqc2       $vf7, 0xE0(%0)\n"
        "lqc2       $vf8, 0xF0(%0)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf15x\n"
        "vmuly.xyzw $vf10, $vf10, $vf15y\n"
        "vmulz.xyzw $vf11, $vf11, $vf15z\n"
        "vmulw.xyzw $vf12, $vf12, $vf15w\n"
        "sqc2       $vf9, 0x40(%2)\n"
        "sqc2       $vf10, 0x50(%2)\n"
        "sqc2       $vf11, 0x60(%2)\n"
        "sqc2       $vf12, 0x70(%2)\n"
        "vsub.xyzw  $vf9, $vf8, $vf4\n"
        "vsub.xyzw  $vf10, $vf7, $vf3\n"
        "vsub.xyzw  $vf11, $vf6, $vf2\n"
        "vsub.xyzw  $vf12, $vf5, $vf1\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x80(%2)\n"
        "sqc2       $vf10, 0x90(%2)\n"
        "sqc2       $vf11, 0xA0(%2)\n"
        "sqc2       $vf12, 0xB0(%2)\n"
        "lqc2       $vf1, 0x40(%1)\n"
        "lqc2       $vf2, 0x50(%1)\n"
        "lqc2       $vf9, 0x180(%0)\n"
        "lqc2       $vf10, 0x190(%0)\n"
        "lqc2       $vf11, 0x1A0(%0)\n"
        "lqc2       $vf12, 0x1B0(%0)\n"
        "lqc2       $vf13, 0x1C0(%0)\n"
        "lqc2       $vf14, 0x1D0(%0)\n"
        "lqc2       $vf15, 0x1E0(%0)\n"
        "lqc2       $vf16, 0x1F0(%0)\n"
        "vmulx.xyzw $vf9, $vf9, $vf1x\n"
        "vmuly.xyzw $vf10, $vf10, $vf1y\n"
        "vmulz.xyzw $vf11, $vf11, $vf1z\n"
        "vmulw.xyzw $vf12, $vf12, $vf1w\n"
        "vmulx.xyzw $vf13, $vf13, $vf2x\n"
        "vmuly.xyzw $vf14, $vf14, $vf2y\n"
        "vmulz.xyzw $vf15, $vf15, $vf2z\n"
        "vmulw.xyzw $vf16, $vf16, $vf2w\n"
        "lqc2       $vf4, 0x130(%0)\n"
        "lqc2       $vf3, 0x120(%0)\n"
        "lqc2       $vf2, 0x110(%0)\n"
        "lqc2       $vf1, 0x100(%0)\n"
        "vsub.xyzw  $vf5, $vf4, $vf12\n"
        "vsub.xyzw  $vf6, $vf3, $vf11\n"
        "vsub.xyzw  $vf7, $vf2, $vf10\n"
        "vsub.xyzw  $vf8, $vf1, $vf9\n"
        "vadd.xyzw  $vf1, $vf1, $vf9\n"
        "vadd.xyzw  $vf2, $vf2, $vf10\n"
        "vadd.xyzw  $vf3, $vf3, $vf11\n"
        "vadd.xyzw  $vf4, $vf4, $vf12\n"
        "sqc2       $vf1, 0x100(%2)\n"
        "sqc2       $vf2, 0x110(%2)\n"
        "sqc2       $vf3, 0x120(%2)\n"
        "sqc2       $vf4, 0x130(%2)\n"
        "sqc2       $vf5, 0x1C0(%2)\n"
        "sqc2       $vf6, 0x1D0(%2)\n"
        "sqc2       $vf7, 0x1E0(%2)\n"
        "sqc2       $vf8, 0x1F0(%2)\n"
        "lqc2       $vf4, 0x170(%0)\n"
        "lqc2       $vf3, 0x160(%0)\n"
        "lqc2       $vf2, 0x150(%0)\n"
        "lqc2       $vf1, 0x140(%0)\n"
        "vsub.xyzw  $vf5, $vf4, $vf16\n"
        "vsub.xyzw  $vf6, $vf3, $vf15\n"
        "vsub.xyzw  $vf7, $vf2, $vf14\n"
        "vsub.xyzw  $vf8, $vf1, $vf13\n"
        "vadd.xyzw  $vf1, $vf1, $vf13\n"
        "vadd.xyzw  $vf2, $vf2, $vf14\n"
        "vadd.xyzw  $vf3, $vf3, $vf15\n"
        "vadd.xyzw  $vf4, $vf4, $vf16\n"
        "sqc2       $vf1, 0x140(%2)\n"
        "sqc2       $vf2, 0x150(%2)\n"
        "sqc2       $vf3, 0x160(%2)\n"
        "sqc2       $vf4, 0x170(%2)\n"
        "sqc2       $vf5, 0x180(%2)\n"
        "sqc2       $vf6, 0x190(%2)\n"
        "sqc2       $vf7, 0x1A0(%2)\n"
        "sqc2       $vf8, 0x1B0(%2)\n"
        ".set pop\n"
        :
        : "r"(in), "r"(scale), "r"(out)
        : "memory");
#else
    const float (*rows)[4] = in;
    const float (*scales)[4] = scale;
    float (*result)[4] = out;
    int half, k, lane;

    /* rows 0..15, two halves: sums of rows base + k and base + 8 + k scaled by scale[half], and the mirrored
       differences of rows base + 11 - k and base + 3 - k scaled by scale[3 - half] */
    for (half = 0; half < 2; half++) {
        int base = 4 * half;
        for (k = 0; k < 4; k++) {
            for (lane = 0; lane < 4; lane++) {
                float sum = rows[base + k][lane] + rows[base + 8 + k][lane];
                float difference = rows[base + 11 - k][lane] - rows[base + 3 - k][lane];
                result[base + k][lane] = sum * scales[half][k];
                result[12 - base + k][lane] = difference * scales[3 - half][k];
            }
        }
    }
    /* rows 16..31: rows 24..31 rotated by scale[4] and scale[5], then a mirrored butterfly with rows 16..23 */
    for (k = 0; k < 8; k++) {
        for (lane = 0; lane < 4; lane++) {
            float rotated = rows[24 + k][lane] * scales[4 + k / 4][k % 4];
            result[16 + k][lane] = rows[16 + k][lane] + rotated;
            result[31 - k][lane] = rows[16 + k][lane] - rotated;
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_transformStage10);
#ifdef SKIP_ASM
/**
 * Last stage of the DTS filterbank: scaled sums and differences of 8 vec4 pairs, stored with a stride (VU0 asm).
 *
 * Its strided stores deliver each block's band samples into the per-band array; DTSENC_analyzeChannel passes the table +0xA38
 * of the work area and a stride of 0x40.
 *
 * @param in  the input rows
 * @param scale  the per-lane scale table
 * @param out  where the band samples go
 * @param stride  the output stride
 */
// PORT: PS2-only VU0 inline asm (8 vec4 pairs: sums and differences scaled per lane, strided stores).
void DTSENC_transformStage10(void *in, void *scale, void *out, int stride) {
#if EE_INLINE_ASM
    __asm__ volatile(
        "lqc2       $vf16, 0x0(%2)\n"
        "lqc2       $vf1, 0x0(%1)\n"
        "lqc2       $vf2, 0x10(%1)\n"
        "lqc2       $vf3, 0x20(%1)\n"
        "lqc2       $vf4, 0x30(%1)\n"
        "lqc2       $vf5, 0x100(%1)\n"
        "lqc2       $vf6, 0x110(%1)\n"
        "lqc2       $vf7, 0x120(%1)\n"
        "lqc2       $vf8, 0x130(%1)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "lqc2       $vf16, 0x10(%2)\n"
        "lqc2       $vf1, 0x40(%1)\n"
        "lqc2       $vf2, 0x50(%1)\n"
        "lqc2       $vf3, 0x60(%1)\n"
        "lqc2       $vf4, 0x70(%1)\n"
        "lqc2       $vf5, 0x140(%1)\n"
        "lqc2       $vf6, 0x150(%1)\n"
        "lqc2       $vf7, 0x160(%1)\n"
        "lqc2       $vf8, 0x170(%1)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "lqc2       $vf16, 0x20(%2)\n"
        "lqc2       $vf1, 0x80(%1)\n"
        "lqc2       $vf2, 0x90(%1)\n"
        "lqc2       $vf3, 0xA0(%1)\n"
        "lqc2       $vf4, 0xB0(%1)\n"
        "lqc2       $vf5, 0x180(%1)\n"
        "lqc2       $vf6, 0x190(%1)\n"
        "lqc2       $vf7, 0x1A0(%1)\n"
        "lqc2       $vf8, 0x1B0(%1)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "lqc2       $vf16, 0x30(%2)\n"
        "lqc2       $vf1, 0xC0(%1)\n"
        "lqc2       $vf2, 0xD0(%1)\n"
        "lqc2       $vf3, 0xE0(%1)\n"
        "lqc2       $vf4, 0xF0(%1)\n"
        "lqc2       $vf5, 0x1C0(%1)\n"
        "lqc2       $vf6, 0x1D0(%1)\n"
        "lqc2       $vf7, 0x1E0(%1)\n"
        "lqc2       $vf8, 0x1F0(%1)\n"
        "vadd.xyzw  $vf9, $vf1, $vf5\n"
        "vadd.xyzw  $vf10, $vf2, $vf6\n"
        "vadd.xyzw  $vf11, $vf3, $vf7\n"
        "vadd.xyzw  $vf12, $vf4, $vf8\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "lqc2       $vf16, 0x40(%2)\n"
        "vsub.xyzw  $vf9, $vf8, $vf4\n"
        "vsub.xyzw  $vf10, $vf7, $vf3\n"
        "vsub.xyzw  $vf11, $vf6, $vf2\n"
        "vsub.xyzw  $vf12, $vf5, $vf1\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "lqc2       $vf16, 0x50(%2)\n"
        "lqc2       $vf8, 0x1B0(%1)\n"
        "lqc2       $vf7, 0x1A0(%1)\n"
        "lqc2       $vf6, 0x190(%1)\n"
        "lqc2       $vf5, 0x180(%1)\n"
        "lqc2       $vf4, 0xB0(%1)\n"
        "lqc2       $vf3, 0xA0(%1)\n"
        "lqc2       $vf2, 0x90(%1)\n"
        "lqc2       $vf1, 0x80(%1)\n"
        "vsub.xyzw  $vf9, $vf8, $vf4\n"
        "vsub.xyzw  $vf10, $vf7, $vf3\n"
        "vsub.xyzw  $vf11, $vf6, $vf2\n"
        "vsub.xyzw  $vf12, $vf5, $vf1\n"
        "vmulx.xyzw $vf9, $vf9, $vf16x\n"
        "vmuly.xyzw $vf10, $vf10, $vf16y\n"
        "vmulz.xyzw $vf11, $vf11, $vf16z\n"
        "vmulw.xyzw $vf12, $vf12, $vf16w\n"
        "sqc2       $vf9, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf11, 0x0(%0)\n"
        "addu       %0, %0, %3\n"
        "sqc2       $vf12, 0x0(%0)\n"
        ".set noreorder\n"
        ".set reorder\n"
        : "+r"(out)
        : "r"(in), "r"(scale), "r"(stride)
        : "memory");
#else
    const float (*rows)[4] = in;
    const float (*scales)[4] = scale;
    float (*band)[4] = out;
    int rowStride = stride / (int)sizeof(*band); /* stride is in bytes, a multiple of 16 (sqc2 stores) */
    int group, k, lane;

    /* band samples 0..15: sums of rows 4g + k and 16 + 4g + k, scaled by scale[g] lane k */
    for (group = 0; group < 4; group++) {
        for (k = 0; k < 4; k++) {
            for (lane = 0; lane < 4; lane++) {
                float sum = rows[4 * group + k][lane] + rows[16 + 4 * group + k][lane];
                band[(4 * group + k) * rowStride][lane] = sum * scales[group][k];
            }
        }
    }
    /* band samples 16..23: differences of rows 31 - k and 15 - k, then of 27 - k and 11 - k, scaled by scale[4], [5] */
    for (group = 4; group < 6; group++) {
        for (k = 0; k < 4; k++) {
            int top = 47 - 4 * group - k;
            for (lane = 0; lane < 4; lane++) {
                float difference = rows[top][lane] - rows[top - 16][lane];
                band[(4 * group + k) * rowStride][lane] = difference * scales[group][k];
            }
        }
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_findBandPeaks);
#ifdef SKIP_ASM
/**
 * Finds the peak magnitude of each of the 24 subbands' 16 samples.
 *
 * Hand-written MMI: for 6 blocks of 4 rows x 16 floats it stores the largest |x| of each row to @p dst (as an integer
 * max of the sign-masked bits). The DTS packers DTSENC_quantizeChannel40 and DTSENC_quantizeChannel51 turn the peaks into scale factors.
 *
 * @param src  the per-band samples (24 x 16 floats)
 * @param dst  receives the 24 peaks
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: hand-written MMI routine (no gcc frame; fixed $2/$6-$14; pnor/psrlw sign mask, lq + pand/pmaxw, pextlw/pextuw/
// pcpyld/pcpyud transpose, loop counter and pointer steps hand-interleaved into the MMI schedule: MMI has no gcc 2.95
// pattern): for each of 6 blocks of 4 rows x 16 floats it stores the largest |x| of every row (integer max of the
// sign-masked bits); only the final `jr $31; nop` is the compiler's. A port replaces it with
// `for (b = 0; b < 6; b++) for (r = 0; r < 4; r++) dst[b*4+r] = max over k < 16 of fabsf(src[b*64 + r*16 + k]);`.
void DTSENC_findBandPeaks(void *src, float *dst) {
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n\t"
        "pnor $14, $0, $0\n\t"
        "psrlw $14, $14, 1\n\t"
        "addiu $2, $0, 0x6\n\t"
        "1:\n\t"
        "lq $6, 0x0(%0)\n\t"
        "lq $7, 0x40(%0)\n\t"
        "lq $8, 0x80(%0)\n\t"
        "lq $9, 0xC0(%0)\n\t"
        "pand $6, $6, $14\n\t"
        "pand $7, $7, $14\n\t"
        "pand $8, $8, $14\n\t"
        "pand $9, $9, $14\n\t"
        "lq $10, 0x10(%0)\n\t"
        "lq $11, 0x50(%0)\n\t"
        "lq $12, 0x90(%0)\n\t"
        "lq $13, 0xD0(%0)\n\t"
        "pand $10, $10, $14\n\t"
        "pand $11, $11, $14\n\t"
        "pand $12, $12, $14\n\t"
        "pand $13, $13, $14\n\t"
        "pmaxw $6, $6, $10\n\t"
        "pmaxw $7, $7, $11\n\t"
        "pmaxw $8, $8, $12\n\t"
        "pmaxw $9, $9, $13\n\t"
        "lq $10, 0x20(%0)\n\t"
        "lq $11, 0x60(%0)\n\t"
        "lq $12, 0xA0(%0)\n\t"
        "lq $13, 0xE0(%0)\n\t"
        "pand $10, $10, $14\n\t"
        "pand $11, $11, $14\n\t"
        "pand $12, $12, $14\n\t"
        "pand $13, $13, $14\n\t"
        "pmaxw $6, $6, $10\n\t"
        "pmaxw $7, $7, $11\n\t"
        "pmaxw $8, $8, $12\n\t"
        "pmaxw $9, $9, $13\n\t"
        "lq $10, 0x30(%0)\n\t"
        "lq $11, 0x70(%0)\n\t"
        "lq $12, 0xB0(%0)\n\t"
        "lq $13, 0xF0(%0)\n\t"
        "pand $10, $10, $14\n\t"
        "pand $11, $11, $14\n\t"
        "pand $12, $12, $14\n\t"
        "pand $13, $13, $14\n\t"
        "pmaxw $6, $6, $10\n\t"
        "pmaxw $7, $7, $11\n\t"
        "pmaxw $8, $8, $12\n\t"
        "pmaxw $9, $9, $13\n\t"
        "pextlw $10, $7, $6\n\t"
        "pextuw $7, $7, $6\n\t"
        "pextlw $11, $9, $8\n\t"
        "pextuw $9, $9, $8\n\t"
        "pcpyld $6, $11, $10\n\t"
        "pcpyud $8, $10, $11\n\t"
        "pcpyld $10, $9, $7\n\t"
        "pcpyud $11, $7, $9\n\t"
        "pmaxw $6, $6, $8\n\t"
        "pmaxw $10, $10, $11\n\t"
        "addiu $2, $2, -0x1\n\t"
        "pmaxw $6, $6, $10\n\t"
        "addiu %0, %0, 0x100\n\t"
        "sq $6, 0x0(%1)\n\t"
        "bnez $2, 1b\n\t"
        "addiu %1, %1, 0x10\n\t"
        ".set reorder"
        : "+r"(src), "+r"(dst)
        :
        : "$2", "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "memory");
#else
    const float *samples = src;
    int band, k;

    for (band = 0; band < 24; band++) {
        float peak = 0.0f;
        for (k = 0; k < 16; k++) {
            float magnitude = __builtin_fabsf(samples[16 * band + k]);
            if (magnitude > peak)
                peak = magnitude;
        }
        dst[band] = peak;
    }
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_quantize12Bit);
#ifdef SKIP_ASM
/**
 * Quantizes 16 floats to 12-bit codes: scales them, truncates and packs them as halfwords masked with 0xFFF (VU0 +
 * MMI).
 *
 * Nothing in the decomp calls it; the DTS packers use the 10-, 8- and 5-bit siblings DTSENC_quantize10Bit, DTSENC_quantize8Bit and
 * DTSENC_quantize5Bit.
 *
 * @param in  the 16 samples
 * @param out  receives 16 halfwords
 * @param scale  the factor applied before truncation
 */
// PORT: PS2-only VU0 inline asm (scale 4x4 float matrix, convert to packed halfwords).
void DTSENC_quantize12Bit(void *in, void *out, float scale) {
#if EE_INLINE_ASM
    __asm__ volatile(
        "mfc1      $6, %2\n"
        "qmtc2.ni  $6, $vf5\n"
        "lqc2      $vf1, 0x0(%0)\n"
        "addiu     $10, $0, 0xFFF\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "pcpyh     $10, $10\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "pcpyld    $10, $10, $10\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "vmulx.xyzw $vf1, $vf1, $vf5x\n"
        "vmulx.xyzw $vf2, $vf2, $vf5x\n"
        "vmulx.xyzw $vf3, $vf3, $vf5x\n"
        "vmulx.xyzw $vf4, $vf4, $vf5x\n"
        "vftoi0.xyzw $vf1, $vf1\n"
        "vftoi0.xyzw $vf2, $vf2\n"
        "vftoi0.xyzw $vf3, $vf3\n"
        "vftoi0.xyzw $vf4, $vf4\n"
        "qmfc2.ni  $6, $vf1\n"
        "qmfc2.ni  $7, $vf2\n"
        "qmfc2.ni  $8, $vf3\n"
        "qmfc2.ni  $9, $vf4\n"
        "ppach     $6, $7, $6\n"
        "ppach     $8, $9, $8\n"
        "pand      $6, $6, $10\n"
        "pand      $8, $8, $10\n"
        "sq        $6, 0x0(%1)\n"
        "sq        $8, 0x10(%1)\n"
        :
        : "r"(in), "r"(out), "f"(scale)
        : "$6", "$7", "$8", "$9", "$10", "memory");
#else
    const float *samples = in;
    unsigned short *codes = out;
    int i;

    for (i = 0; i < 16; i++)
        codes[i] = (int)(samples[i] * scale) & 0xFFF;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_quantize10Bit);
#ifdef SKIP_ASM
/**
 * Quantizes 16 floats to 10-bit codes: scales them, truncates and packs them as halfwords masked with 0x3FF (VU0 +
 * MMI).
 *
 * Used by DTSENC_quantizeChannel40 and DTSENC_quantizeChannel51 for the low subbands.
 *
 * @param in  the 16 samples
 * @param out  receives 16 halfwords
 * @param scale  the factor applied before truncation (1 / the band's scale factor)
 */
// PORT: PS2-only VU0 inline asm (scale 4x4 float matrix, convert to packed halfwords).
void DTSENC_quantize10Bit(void *in, void *out, float scale) {
#if EE_INLINE_ASM
    __asm__ volatile(
        "mfc1      $6, %2\n"
        "qmtc2.ni  $6, $vf5\n"
        "lqc2      $vf1, 0x0(%0)\n"
        "addiu     $10, $0, 0x3FF\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "pcpyh     $10, $10\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "pcpyld    $10, $10, $10\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "vmulx.xyzw $vf1, $vf1, $vf5x\n"
        "vmulx.xyzw $vf2, $vf2, $vf5x\n"
        "vmulx.xyzw $vf3, $vf3, $vf5x\n"
        "vmulx.xyzw $vf4, $vf4, $vf5x\n"
        "vftoi0.xyzw $vf1, $vf1\n"
        "vftoi0.xyzw $vf2, $vf2\n"
        "vftoi0.xyzw $vf3, $vf3\n"
        "vftoi0.xyzw $vf4, $vf4\n"
        "qmfc2.ni  $6, $vf1\n"
        "qmfc2.ni  $7, $vf2\n"
        "qmfc2.ni  $8, $vf3\n"
        "qmfc2.ni  $9, $vf4\n"
        "ppach     $6, $7, $6\n"
        "ppach     $8, $9, $8\n"
        "pand      $6, $6, $10\n"
        "pand      $8, $8, $10\n"
        "sq        $6, 0x0(%1)\n"
        "sq        $8, 0x10(%1)\n"
        :
        : "r"(in), "r"(out), "f"(scale)
        : "$6", "$7", "$8", "$9", "$10", "memory");
#else
    const float *samples = in;
    unsigned short *codes = out;
    int i;

    for (i = 0; i < 16; i++)
        codes[i] = (int)(samples[i] * scale) & 0x3FF;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_quantize8Bit);
#ifdef SKIP_ASM
/**
 * Quantizes 16 floats to 8-bit codes: scales them, truncates and packs them as bytes (VU0 + MMI).
 *
 * Used by DTSENC_quantizeChannel40 and DTSENC_quantizeChannel51 for the middle subbands.
 *
 * @param in  the 16 samples
 * @param out  receives 16 bytes
 * @param scale  the factor applied before truncation (1 / the band's scale factor)
 */
// PORT: PS2-only VU0 inline asm (scale 4x4 float matrix, convert to packed bytes).
void DTSENC_quantize8Bit(void *in, void *out, float scale) {
#if EE_INLINE_ASM
    __asm__ volatile(
        "mfc1      $6, %2\n"
        "qmtc2.ni  $6, $vf5\n"
        "lqc2      $vf1, 0x0(%0)\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "vmulx.xyzw $vf1, $vf1, $vf5x\n"
        "vmulx.xyzw $vf2, $vf2, $vf5x\n"
        "vmulx.xyzw $vf3, $vf3, $vf5x\n"
        "vmulx.xyzw $vf4, $vf4, $vf5x\n"
        "vftoi0.xyzw $vf1, $vf1\n"
        "vftoi0.xyzw $vf2, $vf2\n"
        "vftoi0.xyzw $vf3, $vf3\n"
        "vftoi0.xyzw $vf4, $vf4\n"
        "qmfc2.ni  $6, $vf1\n"
        "qmfc2.ni  $7, $vf2\n"
        "qmfc2.ni  $8, $vf3\n"
        "qmfc2.ni  $9, $vf4\n"
        "ppach     $6, $7, $6\n"
        "ppach     $8, $9, $8\n"
        "ppacb     $6, $8, $6\n"
        "sq        $6, 0x0(%1)\n"
        :
        : "r"(in), "r"(out), "f"(scale)
        : "$6", "$7", "$8", "$9", "memory");
#else
    const float *samples = in;
    unsigned char *codes = out;
    int i;

    for (i = 0; i < 16; i++)
        codes[i] = (unsigned char)(int)(samples[i] * scale);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_quantize5Bit);
#ifdef SKIP_ASM
/**
 * Quantizes 16 floats to 5-bit codes: scales them, truncates and packs them as bytes masked with 0x1F (VU0 + MMI).
 *
 * Used by DTSENC_quantizeChannel51 for the high subbands of a DTS 5.1 frame.
 *
 * @param in  the 16 samples
 * @param out  receives 16 bytes
 * @param scale  the factor applied before truncation (1 / the band's scale factor)
 */
// PORT: PS2-only VU0 inline asm (scale 4x4 float matrix, convert to packed bytes).
void DTSENC_quantize5Bit(void *in, void *out, float scale) {
#if EE_INLINE_ASM
    __asm__ volatile(
        "mfc1      $6, %2\n"
        "qmtc2.ni  $6, $vf5\n"
        "lqc2      $vf1, 0x0(%0)\n"
        "addiu     $10, $0, 0x1F1F\n"
        "lqc2      $vf2, 0x10(%0)\n"
        "pcpyh     $10, $10\n"
        "lqc2      $vf3, 0x20(%0)\n"
        "pcpyld    $10, $10, $10\n"
        "lqc2      $vf4, 0x30(%0)\n"
        "vmulx.xyzw $vf1, $vf1, $vf5x\n"
        "vmulx.xyzw $vf2, $vf2, $vf5x\n"
        "vmulx.xyzw $vf3, $vf3, $vf5x\n"
        "vmulx.xyzw $vf4, $vf4, $vf5x\n"
        "vftoi0.xyzw $vf1, $vf1\n"
        "vftoi0.xyzw $vf2, $vf2\n"
        "vftoi0.xyzw $vf3, $vf3\n"
        "vftoi0.xyzw $vf4, $vf4\n"
        "qmfc2.ni  $6, $vf1\n"
        "qmfc2.ni  $7, $vf2\n"
        "qmfc2.ni  $8, $vf3\n"
        "qmfc2.ni  $9, $vf4\n"
        "ppach     $6, $7, $6\n"
        "ppach     $8, $9, $8\n"
        "ppacb     $6, $8, $6\n"
        "pand      $6, $6, $10\n"
        "sq        $6, 0x0(%1)\n"
        :
        : "r"(in), "r"(out), "f"(scale)
        : "$6", "$7", "$8", "$9", "$10", "memory");
#else
    const float *samples = in;
    unsigned char *codes = out;
    int i;

    for (i = 0; i < 16; i++)
        codes[i] = (int)(samples[i] * scale) & 0x1F;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/dtsenctrans", DTSENC_decimateLfe);
#ifdef SKIP_ASM
/**
 * Low-pass filters and decimates the LFE input into 8 samples for a DTS frame.
 *
 * Hand-written FPU code: for each of the 8 outputs it runs 64 input samples through a three-stage filter with the
 * coefficients @p coef, keeping the filter state in @p state[0..5] across calls. Called by DTSENC_encodeLfe.
 *
 * @param in  the LFE input (16-bit samples)
 * @param out  receives the 8 decimated samples
 * @param state  the 6-float filter state (+0x6C of the DTS encoder state)
 * @param coef  the filter coefficients (D_0044DD00)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: hand-written FPU filter (mula.s/madda.s/madd.s accumulator ops and trapping addi have no gcc 2.95 pattern;
// coefficients and filter state live in fixed $f1..$f13/$f20..$f25 across both loops, and the callee-saved
// $f20..$f25/$f31 are used without being saved, which no compiled function does, so they are deliberately left out
// of the clobber list). For each of 8 outputs it runs 64 input samples through a three-stage filter whose state is
// read from and written back to state[0..5]. A port replaces the block with the same filter in C.
void DTSENC_decimateLfe(short *in, float *out, float *state, const float *coef) {
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set noreorder\n"
        "addi       $8, %1, 0x20\n"
        "mtc1       $0, $f0\n"
        "lwc1       $f1, 0x0(%3)\n"
        "lwc1       $f2, 0x4(%3)\n"
        "lwc1       $f3, 0x8(%3)\n"
        "lwc1       $f4, 0xC(%3)\n"
        "lwc1       $f5, 0x10(%3)\n"
        "lwc1       $f6, 0x14(%3)\n"
        "lwc1       $f7, 0x18(%3)\n"
        "lwc1       $f8, 0x1C(%3)\n"
        "lwc1       $f9, 0x20(%3)\n"
        "lwc1       $f10, 0x24(%3)\n"
        "lwc1       $f11, 0x28(%3)\n"
        "lwc1       $f12, 0x2C(%3)\n"
        "lwc1       $f13, 0x30(%3)\n"
        "lwc1       $f20, 0x0(%2)\n"
        "lwc1       $f21, 0x4(%2)\n"
        "lwc1       $f22, 0x8(%2)\n"
        "lwc1       $f23, 0xC(%2)\n"
        "lwc1       $f24, 0x10(%2)\n"
        "lwc1       $f25, 0x14(%2)\n"
        "1:\n"
        "addi       $9, %0, 0x80\n"
        "2:\n"
        "lh         $12, 0x0(%0)\n"
        "mtc1       $12, $f31\n"
        "cvt.s.w    $f31, $f31\n"
        "mula.s     $f1, $f31\n"
        "madda.s    $f20, $f2\n"
        "madda.s    $f21, $f3\n"
        "addi       %0, %0, 0x2\n"
        "madd.s     $f31, $f0, $f0\n"
        "madda.s    $f20, $f4\n"
        "madda.s    $f21, $f5\n"
        "mov.s      $f20, $f21\n"
        "mov.s      $f21, $f31\n"
        "madda.s    $f22, $f6\n"
        "madda.s    $f23, $f7\n"
        "madd.s     $f31, $f0, $f0\n"
        "madda.s    $f22, $f8\n"
        "madda.s    $f23, $f9\n"
        "mov.s      $f22, $f23\n"
        "mov.s      $f23, $f31\n"
        "madda.s    $f24, $f10\n"
        "madda.s    $f25, $f11\n"
        "madd.s     $f31, $f0, $f0\n"
        "madda.s    $f24, $f12\n"
        "madda.s    $f25, $f13\n"
        "mov.s      $f24, $f25\n"
        "bne        $9, %0, 2b\n"
        "mov.s      $f25, $f31\n"
        "addi       %1, %1, 0x4\n"
        "madd.s     $f31, $f0, $f0\n"
        "bne        $8, %1, 1b\n"
        "swc1       $f31, -0x4(%1)\n"
        "swc1       $f20, 0x0(%2)\n"
        "swc1       $f21, 0x4(%2)\n"
        "swc1       $f22, 0x8(%2)\n"
        "swc1       $f23, 0xC(%2)\n"
        "swc1       $f24, 0x10(%2)\n"
        "swc1       $f25, 0x14(%2)\n"
        ".set reorder\n"
        : "+r"(in), "+r"(out)
        : "r"(state), "r"(coef)
        : "$8", "$9", "$12", "$f0", "$f1", "$f2", "$f3", "$f4", "$f5", "$f6", "$f7", "$f8", "$f9", "$f10", "$f11",
          "$f12", "$f13", "memory");
#else
    float history[6]; /* state[2s], state[2s + 1]: the last two outputs of section s */
    int output, sample, section;

    for (section = 0; section < 6; section++)
        history[section] = state[section];
    for (output = 0; output < 8; output++) {
        float total = 0.0f;
        /* each input sample runs through three two-pole sections; one sum carries from section to section */
        for (sample = 0; sample < 64; sample++) {
            total = coef[0] * (float)*in++;
            for (section = 0; section < 3; section++) {
                float older = history[2 * section], newer = history[2 * section + 1];
                total += older * coef[1 + 4 * section];
                total += newer * coef[2 + 4 * section];
                history[2 * section] = newer;
                history[2 * section + 1] = total;
                total += older * coef[3 + 4 * section];
                total += newer * coef[4 + 4 * section];
            }
        }
        out[output] = total;
    }
    for (section = 0; section < 6; section++)
        state[section] = history[section];
#endif /* EE_INLINE_ASM */
}
#endif
