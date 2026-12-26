#include "common.h"
#include "eeasm.h"
#include "ealib/mtdecf.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/refpack.h"

#ifdef SKIP_ASM
float SNDI_sin(float x);
float SNDI_cos(float x);
void reftolpc(char *a_, void *out_);
void filter(UTALKSTATE_CODA* utkState, int sampleIndex, int blockCount);
#endif

//100%
INCLUDE_ASM("ealib/snd/sfir", lpcSynthesisFilter);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * MicroTalk 12-tap synthesis (all-pole) filter, run in place over blocks of 12 float samples.
 *
 * Each sample becomes itself plus the sum of coefficient times history (adda.s / madda.s / madd.s), is stored back
 * and rotates into the history; after the last block the history is written back. Quirk: one block runs at least,
 * whatever @p blockCount is. Called by filter (the PS2 asm reads the arguments from $4-$7).
 *
 * @param blockCount  the number of 12-sample blocks
 * @param coefs  the 12 filter coefficients
 * @param history  the 12 previous outputs, newest first; updated
 * @param samples  the samples, filtered in place
 */
// PORT: PS2-only hand-written FPU routine (mula.s/madda.s accumulator ops no compiler emits); the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
void lpcSynthesisFilter(int blockCount, const float *coefs, float *history, float *samples) {
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n.set noreorder\n.set noat\n"
        "lwc1 $f0, 0x0($5)\n"
        "lwc1 $f1, 0x4($5)\n"
        "lwc1 $f2, 0x8($5)\n"
        "lwc1 $f3, 0xC($5)\n"
        "lwc1 $f4, 0x10($5)\n"
        "lwc1 $f5, 0x14($5)\n"
        "lwc1 $f6, 0x18($5)\n"
        "lwc1 $f7, 0x1C($5)\n"
        "lwc1 $f8, 0x20($5)\n"
        "lwc1 $f9, 0x24($5)\n"
        "lwc1 $f10, 0x28($5)\n"
        "lwc1 $f11, 0x2C($5)\n"
        "mtc1 $0, $f31\n"
        "lwc1 $f12, 0x0($6)\n"
        "lwc1 $f13, 0x4($6)\n"
        "lwc1 $f14, 0x8($6)\n"
        "lwc1 $f15, 0xC($6)\n"
        "lwc1 $f16, 0x10($6)\n"
        "lwc1 $f17, 0x14($6)\n"
        "lwc1 $f18, 0x18($6)\n"
        "lwc1 $f19, 0x1C($6)\n"
        "lwc1 $f20, 0x20($6)\n"
        "lwc1 $f21, 0x24($6)\n"
        "lwc1 $f22, 0x28($6)\n"
        "lwc1 $f23, 0x2C($6)\n"
        "1:\n"
        "lwc1 $f30, 0x0($7)\n"
        "adda.s $f30, $f31\n"
        "madda.s $f0, $f12\n"
        "madda.s $f1, $f13\n"
        "madda.s $f2, $f14\n"
        "madda.s $f3, $f15\n"
        "addi $4, $4, -0x1\n"
        "madda.s $f4, $f16\n"
        "madda.s $f5, $f17\n"
        "madda.s $f6, $f18\n"
        "madda.s $f7, $f19\n"
        "lwc1 $f30, 0x4($7)\n"
        "madda.s $f8, $f20\n"
        "madda.s $f9, $f21\n"
        "madda.s $f10, $f22\n"
        "madda.s $f11, $f23\n"
        "madd.s $f23, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f12\n"
        "madda.s $f2, $f13\n"
        "madda.s $f3, $f14\n"
        "madda.s $f4, $f15\n"
        "swc1 $f23, 0x0($7)\n"
        "madda.s $f5, $f16\n"
        "madda.s $f6, $f17\n"
        "madda.s $f7, $f18\n"
        "madda.s $f8, $f19\n"
        "lwc1 $f30, 0x8($7)\n"
        "madda.s $f9, $f20\n"
        "madda.s $f10, $f21\n"
        "madda.s $f11, $f22\n"
        "madda.s $f0, $f23\n"
        "madd.s $f22, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f23\n"
        "madda.s $f2, $f12\n"
        "madda.s $f3, $f13\n"
        "madda.s $f4, $f14\n"
        "swc1 $f22, 0x4($7)\n"
        "madda.s $f5, $f15\n"
        "madda.s $f6, $f16\n"
        "madda.s $f7, $f17\n"
        "madda.s $f8, $f18\n"
        "lwc1 $f30, 0xC($7)\n"
        "madda.s $f9, $f19\n"
        "madda.s $f10, $f20\n"
        "madda.s $f11, $f21\n"
        "madda.s $f0, $f22\n"
        "madd.s $f21, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f22\n"
        "madda.s $f2, $f23\n"
        "madda.s $f3, $f12\n"
        "madda.s $f4, $f13\n"
        "swc1 $f21, 0x8($7)\n"
        "madda.s $f5, $f14\n"
        "madda.s $f6, $f15\n"
        "madda.s $f7, $f16\n"
        "madda.s $f8, $f17\n"
        "lwc1 $f30, 0x10($7)\n"
        "madda.s $f9, $f18\n"
        "madda.s $f10, $f19\n"
        "madda.s $f11, $f20\n"
        "madda.s $f0, $f21\n"
        "madd.s $f20, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f21\n"
        "madda.s $f2, $f22\n"
        "madda.s $f3, $f23\n"
        "swc1 $f20, 0xC($7)\n"
        "madda.s $f4, $f12\n"
        "madda.s $f5, $f13\n"
        "madda.s $f6, $f14\n"
        "madda.s $f7, $f15\n"
        "madda.s $f8, $f16\n"
        "lwc1 $f30, 0x14($7)\n"
        "madda.s $f9, $f17\n"
        "madda.s $f10, $f18\n"
        "madda.s $f11, $f19\n"
        "madda.s $f0, $f20\n"
        "madd.s $f19, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f20\n"
        "madda.s $f2, $f21\n"
        "madda.s $f3, $f22\n"
        "madda.s $f4, $f23\n"
        "swc1 $f19, 0x10($7)\n"
        "madda.s $f5, $f12\n"
        "madda.s $f6, $f13\n"
        "madda.s $f7, $f14\n"
        "madda.s $f8, $f15\n"
        "lwc1 $f30, 0x18($7)\n"
        "madda.s $f9, $f16\n"
        "madda.s $f10, $f17\n"
        "madda.s $f11, $f18\n"
        "madda.s $f0, $f19\n"
        "madd.s $f18, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f19\n"
        "madda.s $f2, $f20\n"
        "madda.s $f3, $f21\n"
        "madda.s $f4, $f22\n"
        "swc1 $f18, 0x14($7)\n"
        "madda.s $f5, $f23\n"
        "madda.s $f6, $f12\n"
        "madda.s $f7, $f13\n"
        "madda.s $f8, $f14\n"
        "lwc1 $f30, 0x1C($7)\n"
        "madda.s $f9, $f15\n"
        "madda.s $f10, $f16\n"
        "madda.s $f11, $f17\n"
        "madda.s $f0, $f18\n"
        "madd.s $f17, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f18\n"
        "madda.s $f2, $f19\n"
        "madda.s $f3, $f20\n"
        "madda.s $f4, $f21\n"
        "swc1 $f17, 0x18($7)\n"
        "madda.s $f5, $f22\n"
        "madda.s $f6, $f23\n"
        "madda.s $f7, $f12\n"
        "madda.s $f8, $f13\n"
        "lwc1 $f30, 0x20($7)\n"
        "madda.s $f9, $f14\n"
        "madda.s $f10, $f15\n"
        "madda.s $f11, $f16\n"
        "madda.s $f0, $f17\n"
        "madd.s $f16, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f17\n"
        "madda.s $f2, $f18\n"
        "madda.s $f3, $f19\n"
        "madda.s $f4, $f20\n"
        "swc1 $f16, 0x1C($7)\n"
        "madda.s $f5, $f21\n"
        "madda.s $f6, $f22\n"
        "madda.s $f7, $f23\n"
        "madda.s $f8, $f12\n"
        "lwc1 $f30, 0x24($7)\n"
        "madda.s $f9, $f13\n"
        "madda.s $f10, $f14\n"
        "madda.s $f11, $f15\n"
        "madda.s $f0, $f16\n"
        "madd.s $f15, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f16\n"
        "madda.s $f2, $f17\n"
        "madda.s $f3, $f18\n"
        "madda.s $f4, $f19\n"
        "swc1 $f15, 0x20($7)\n"
        "madda.s $f5, $f20\n"
        "madda.s $f6, $f21\n"
        "madda.s $f7, $f22\n"
        "madda.s $f8, $f23\n"
        "lwc1 $f30, 0x28($7)\n"
        "madda.s $f9, $f12\n"
        "madda.s $f10, $f13\n"
        "madda.s $f11, $f14\n"
        "madda.s $f0, $f15\n"
        "madd.s $f14, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f15\n"
        "madda.s $f2, $f16\n"
        "madda.s $f3, $f17\n"
        "madda.s $f4, $f18\n"
        "swc1 $f14, 0x24($7)\n"
        "madda.s $f5, $f19\n"
        "madda.s $f6, $f20\n"
        "madda.s $f7, $f21\n"
        "madda.s $f8, $f22\n"
        "lwc1 $f30, 0x2C($7)\n"
        "madda.s $f9, $f23\n"
        "madda.s $f10, $f12\n"
        "madda.s $f11, $f13\n"
        "madda.s $f0, $f14\n"
        "madd.s $f13, $f31, $f31\n"
        "adda.s $f30, $f31\n"
        "madda.s $f1, $f14\n"
        "madda.s $f2, $f15\n"
        "madda.s $f3, $f16\n"
        "madda.s $f4, $f17\n"
        "swc1 $f13, 0x28($7)\n"
        "madda.s $f5, $f18\n"
        "madda.s $f6, $f19\n"
        "madda.s $f7, $f20\n"
        "madda.s $f8, $f21\n"
        "addi $7, $7, 0x30\n"
        "madda.s $f9, $f22\n"
        "madda.s $f10, $f23\n"
        "madda.s $f11, $f12\n"
        "madda.s $f0, $f13\n"
        "madd.s $f12, $f31, $f31\n"
        "swc1 $f12, -0x4($7)\n"
        "bgtzl $4, 1b\n"
        "nop\n"
        "swc1 $f12, 0x0($6)\n"
        "swc1 $f13, 0x4($6)\n"
        "swc1 $f14, 0x8($6)\n"
        "swc1 $f15, 0xC($6)\n"
        "swc1 $f16, 0x10($6)\n"
        "swc1 $f17, 0x14($6)\n"
        "swc1 $f18, 0x18($6)\n"
        "swc1 $f19, 0x1C($6)\n"
        "swc1 $f20, 0x20($6)\n"
        "swc1 $f21, 0x24($6)\n"
        "swc1 $f22, 0x28($6)\n"
        "swc1 $f23, 0x2C($6)\n"
        ".set pop\n"
        : : : "memory");
#else
    float recent[12]; /* recent[k]: the output k + 1 samples back, as the history stores them (newest first) */
    int k;

    for (k = 0; k < 12; k++)
        recent[k] = history[k];
    do {
        int j;
        for (j = 0; j < 12; j++) {
            float total = samples[j];
            /* The PS2 adds the newest output's term last, except for a block's first sample (its pipelining);
               the same order keeps the sums bit-identical. */
            if (j == 0) {
                for (k = 0; k < 12; k++)
                    total += coefs[k] * recent[k];
            } else {
                for (k = 1; k < 12; k++)
                    total += coefs[k] * recent[k];
                total += coefs[0] * recent[0];
            }
            for (k = 11; k > 0; k--)
                recent[k] = recent[k - 1];
            recent[0] = total;
            samples[j] = total;
        }
        samples += 12;
    } while (--blockCount > 0);
    for (k = 0; k < 12; k++)
        history[k] = recent[k];
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfir", calcFIRCoeffs);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Computes the 5 coefficients of a symmetric windowed-sinc FIR filter of the given type and marks the filter dirty.
 *
 * Type 2 is a low-pass with normalised cutoff cutHigh, type 3 a high-pass at cutLow (clamped to 0.8, as for type 4),
 * type 4 a band-pass between them. Each coefficient coef[k] is sin(pi*i*f)/(pi*i) (SNDI_sin, SNDI_cos for the
 * band-pass), shaped by a Hamming window 0.54 - 0.46cos(i*pi/4); the high-pass spectrally inverts the low-pass. The
 * coefficients are then divided by the absolute gain of the 9-tap symmetric kernel (the high-pass by its alternating
 * sum). Sets coefdirty first. Its callers SFILTER_modifyHPFFIR8, SFILTER_modifyLPFFIR8 and SFILTER_modifyBPFFIR8 set
 * the cutoffs from fixed-point ratios and pass 3, 2 or 4 respectively.
 *
 * @param firState  the filter state (coef, cutLow, cutHigh, coefdirty)
 * @param type  2 low-pass, 3 high-pass, 4 band-pass
 */
void calcFIRCoeffs(SNDFIRSTATE *firState, int type) {
    /* order stays in $19: the target tests it with slti/beqz and folds order & 1 only via nonzero_bits */
    int order = 4;
    int i;
    float angle, sum;

    firState->coefdirty = 1;
    if ((unsigned)(type - 3) < 2 && firState->cutLow > 0.8f) {
        firState->cutLow = 0.8f;
    }
    switch (type) {
    case 2:
        firState->coef[order] = firState->cutHigh;
        for (i = 1; i <= order; i++) {
            angle = (float)i * 3.1415927f;
            firState->coef[order - i] = SNDI_sin(firState->cutHigh * angle) / angle;
        }
        break;
    case 3:
        firState->coef[order] = firState->cutLow;
        for (i = 1; i <= order; i++) {
            angle = (float)i * 3.1415927f;
            firState->coef[order - i] = SNDI_sin(firState->cutLow * angle) / angle;
        }
        break;
    case 4:
        firState->coef[order] = firState->cutHigh - firState->cutLow;
        for (i = 1; i <= order; i++) {
            float sinVal;
            angle = (float)i * 3.1415927f;
            sinVal = SNDI_sin((firState->cutHigh - firState->cutLow) * 0.5f * angle);
            firState->coef[order - i] =
                (sinVal + sinVal) * SNDI_cos((firState->cutHigh + firState->cutLow) * 0.5f * angle) / angle;
        }
        break;
    }
    /* window step pi/4 is set at the switch join before the order < 0 loop guard (a literal is hoisted after it) */
    angle = 0.7853982f;
    sum = 0.0f;
    for (i = 0; i <= order; i++) {
        if (type == 2 || type == 4) {
            float windowed = firState->coef[i] * (0.54f - SNDI_cos(angle * (float)i) * 0.46f);
            firState->coef[i] = windowed;
            sum += windowed;
        } else if (type == 3) {
            float windowed = firState->coef[i] * -(0.54f - SNDI_cos(angle * (float)i) * 0.46f);
            firState->coef[i] = windowed;
            if ((i & 1) == 0) {
                sum += windowed;
            } else {
                sum -= windowed;
            }
        }
    }
    if (type == 3) {
        sum += 1.0f;
        firState->coef[order] += 1.0f;
    }
    if (order & 1) {
        sum = sum + sum;
    } else {
        sum = sum + sum - firState->coef[order];
    }
    if (sum < 0.0f) {
        sum = -sum;
    }
    for (i = 0; i <= order; i++) {
        firState->coef[i] /= sum;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfir", SNDI_fir8init);
#ifdef SKIP_ASM
/**
 * Resets an FIR filter state: clears its 8-sample history and the always-zero entries of its coefficient matrix.
 *
 * The state (16-byte aligned, +0x20 inside a filter node) holds a 12x4 float matrix that SNDI_fir8 fills from the 5
 * coefficients, and the last 8 input samples (history). This zeroes the history and the matrix cells outside the band
 * (matrix[1..3], [6], [7], [11], [36], [40], [41], [44..46]). Called by the FIR node
 * constructors SFILTER_createHPFFIR8, SFILTER_createLPFFIR8 and SFILTER_createBPFFIR8.
 *
 * @param firState  the FIR state
 */
void SNDI_fir8init(SNDFIRSTATE* firState) {
    firState->history[0] = 0;
    firState->history[1] = 0;
    firState->history[2] = 0;
    firState->history[3] = 0;
    firState->history[4] = 0;
    firState->history[5] = 0;
    firState->history[6] = 0;
    firState->history[7] = 0;
    firState->matrix[1] = 0;
    firState->matrix[2] = 0;
    firState->matrix[3] = 0;
    firState->matrix[6] = 0;
    firState->matrix[7] = 0;
    firState->matrix[11] = 0;
    firState->matrix[36] = 0;
    firState->matrix[40] = 0;
    firState->matrix[41] = 0;
    firState->matrix[44] = 0;
    firState->matrix[45] = 0;
    firState->matrix[46] = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfir", SNDI_fir8);
#ifdef SKIP_ASM
/**
 * Runs a symmetric 9-tap FIR filter over @p n float samples from @p src to @p dst on VU0, 16 samples per pass.
 *
 * When coefdirty is set it first expands the 5 coefficients (coef, from calcFIRCoeffs) into the banded 12x4 matrix
 * and clears the flag. The VU0 macro-mode loop then turns each quad of new samples, with the 8 previous ones
 * (history), into 4 outputs, and stores the last 8 inputs back into the history. Quirk: @p n
 * must be a positive multiple of 16; the loop only stops when the source pointer lands exactly on the end.
 *
 * @param filter  the FIR state (16-byte aligned)
 * @param n  the number of samples
 * @param src  the input floats (16-byte aligned)
 * @param dst  the output floats (16-byte aligned)
 */
// PORT: PS2-only VU0 inline asm (FIR filter over 4-float blocks: 12x4 banded matrix times sliding window).
void SNDI_fir8(SNDFIRSTATE* filter, int n, float *src, float *dst) {
    if (filter->coefdirty != 0) {
        float *matrix = filter->matrix;
        float coef0 = filter->coef[0];
        float coef1 = filter->coef[1];
        float coef2 = filter->coef[2];
        float coef3 = filter->coef[3];
        float coef4 = filter->coef[4];
        matrix[0] = coef0;
        matrix[5] = coef0;
        matrix[10] = coef0;
        matrix[15] = coef0;
        matrix[4] = coef1;
        matrix[9] = coef1;
        matrix[14] = coef1;
        matrix[19] = coef1;
        matrix[8] = coef2;
        matrix[13] = coef2;
        matrix[18] = coef2;
        matrix[23] = coef2;
        matrix[12] = coef3;
        matrix[17] = coef3;
        matrix[22] = coef3;
        matrix[27] = coef3;
        matrix[16] = coef4;
        matrix[21] = coef4;
        matrix[26] = coef4;
        matrix[31] = coef4;
        matrix[20] = coef3;
        matrix[25] = coef3;
        matrix[30] = coef3;
        matrix[35] = coef3;
        matrix[24] = coef2;
        matrix[29] = coef2;
        matrix[34] = coef2;
        matrix[39] = coef2;
        matrix[28] = coef1;
        matrix[33] = coef1;
        matrix[38] = coef1;
        matrix[43] = coef1;
        matrix[32] = coef0;
        matrix[37] = coef0;
        matrix[42] = coef0;
        matrix[47] = coef0;
        filter->coefdirty = 0;
    }
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n"
        ".set noreorder\n"
        "move         $6, %1\n"
        "move         $4, %0\n"
        "move         $5, %2\n"
        "sll          $6, $6, 2\n"
        "move         $7, %3\n"
        "move         $8, %4\n"
        "add          $6, $6, $7\n"
        "lqc2         $vf1, 0x0($4)\n"
        "lqc2         $vf2, 0x10($4)\n"
        "lqc2         $vf3, 0x20($4)\n"
        "lqc2         $vf4, 0x30($4)\n"
        "lqc2         $vf5, 0x40($4)\n"
        "lqc2         $vf6, 0x50($4)\n"
        "lqc2         $vf7, 0x60($4)\n"
        "lqc2         $vf8, 0x70($4)\n"
        "lqc2         $vf9, 0x80($4)\n"
        "lqc2         $vf10, 0x90($4)\n"
        "lqc2         $vf11, 0xA0($4)\n"
        "lqc2         $vf12, 0xB0($4)\n"
        "lqc2         $vf20, 0x0($5)\n"
        "lqc2         $vf21, 0x10($5)\n"
        "1:\n"
        "lqc2         $vf22, 0x0($7)\n"
        "lqc2         $vf23, 0x10($7)\n"
        "lqc2         $vf24, 0x20($7)\n"
        "lqc2         $vf25, 0x30($7)\n"
        "vmulax.xyzw  ACC, $vf1, $vf20x\n"
        "vmadday.xyzw ACC, $vf2, $vf20y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf20z\n"
        "vmaddaw.xyzw ACC, $vf4, $vf20w\n"
        "vmaddax.xyzw ACC, $vf5, $vf21x\n"
        "vmadday.xyzw ACC, $vf6, $vf21y\n"
        "vmaddaz.xyzw ACC, $vf7, $vf21z\n"
        "vmaddaw.xyzw ACC, $vf8, $vf21w\n"
        "vmaddax.xyzw ACC, $vf9, $vf22x\n"
        "vmadday.xyzw ACC, $vf10, $vf22y\n"
        "vmaddaz.xyzw ACC, $vf11, $vf22z\n"
        "vmaddw.xyzw  $vf28, $vf12, $vf22w\n"
        "vmulax.xyzw  ACC, $vf1, $vf21x\n"
        "vmadday.xyzw ACC, $vf2, $vf21y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf21z\n"
        "vmaddaw.xyzw ACC, $vf4, $vf21w\n"
        "vmaddax.xyzw ACC, $vf5, $vf22x\n"
        "vmadday.xyzw ACC, $vf6, $vf22y\n"
        "vmaddaz.xyzw ACC, $vf7, $vf22z\n"
        "vmaddaw.xyzw ACC, $vf8, $vf22w\n"
        "vmaddax.xyzw ACC, $vf9, $vf23x\n"
        "vmadday.xyzw ACC, $vf10, $vf23y\n"
        "vmaddaz.xyzw ACC, $vf11, $vf23z\n"
        "vmaddw.xyzw  $vf29, $vf12, $vf23w\n"
        "vmulax.xyzw  ACC, $vf1, $vf22x\n"
        "vmadday.xyzw ACC, $vf2, $vf22y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf22z\n"
        "vmaddaw.xyzw ACC, $vf4, $vf22w\n"
        "vmaddax.xyzw ACC, $vf5, $vf23x\n"
        "vmadday.xyzw ACC, $vf6, $vf23y\n"
        "vmaddaz.xyzw ACC, $vf7, $vf23z\n"
        "vmaddaw.xyzw ACC, $vf8, $vf23w\n"
        "vmaddax.xyzw ACC, $vf9, $vf24x\n"
        "vmadday.xyzw ACC, $vf10, $vf24y\n"
        "vmaddaz.xyzw ACC, $vf11, $vf24z\n"
        "vmaddw.xyzw  $vf30, $vf12, $vf24w\n"
        "vmulax.xyzw  ACC, $vf1, $vf23x\n"
        "vmadday.xyzw ACC, $vf2, $vf23y\n"
        "vmaddaz.xyzw ACC, $vf3, $vf23z\n"
        "vmaddaw.xyzw ACC, $vf4, $vf23w\n"
        "vmaddax.xyzw ACC, $vf5, $vf24x\n"
        "vmadday.xyzw ACC, $vf6, $vf24y\n"
        "vmaddaz.xyzw ACC, $vf7, $vf24z\n"
        "vmaddaw.xyzw ACC, $vf8, $vf24w\n"
        "vmaddax.xyzw ACC, $vf9, $vf25x\n"
        "vmadday.xyzw ACC, $vf10, $vf25y\n"
        "vmaddaz.xyzw ACC, $vf11, $vf25z\n"
        "vmaddw.xyzw  $vf31, $vf12, $vf25w\n"
        "addi         $7, $7, 0x40\n"
        "sqc2         $vf28, 0x0($8)\n"
        "sqc2         $vf29, 0x10($8)\n"
        "sqc2         $vf30, 0x20($8)\n"
        "sqc2         $vf31, 0x30($8)\n"
        "vmove.xyzw   $vf20, $vf24\n"
        "vmove.xyzw   $vf21, $vf25\n"
        "bne          $6, $7, 1b\n"
        "addi         $8, $8, 0x40\n"
        "sqc2         $vf20, 0x0($5)\n"
        "sqc2         $vf21, 0x10($5)\n"
        ".set pop\n"
        :
        : "r"(filter->matrix), "r"(n), "r"(filter->history), "r"(src), "r"(dst)
        : "$4", "$5", "$6", "$7", "$8", "memory");
#else
    {
        const float *end = src + n;
        float window[24]; /* the 8 history samples, then the pass's 16 new ones */
        int k;
        for (k = 0; k < 8; k++)
            window[k] = filter->history[k];
        do {
            int row, lane;
            for (k = 0; k < 16; k++)
                window[8 + k] = src[k];
            for (row = 0; row < 4; row++) {
                for (lane = 0; lane < 4; lane++) {
                    float total = filter->matrix[lane] * window[4 * row];
                    for (k = 1; k < 12; k++)
                        total += filter->matrix[4 * k + lane] * window[4 * row + k];
                    dst[4 * row + lane] = total;
                }
            }
            for (k = 0; k < 8; k++)
                window[k] = window[16 + k];
            src += 16;
            dst += 16;
        } while (src != end);
        for (k = 0; k < 8; k++)
            filter->history[k] = window[k];
    }
#endif /* EE_INLINE_ASM */
}
#endif
