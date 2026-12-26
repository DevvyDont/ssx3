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
extern void Util_MemCpy(void *, void *, int);
extern void SNDMEMI_free(void *address);
void reftolpc(char *a_, void *out_);
void filter(UTALKSTATE_CODA* utkState, int sampleIndex, int blockCount);
void calcFIRCoeffs(SNDFIRSTATE *firState, int type);
void SNDI_fir8init(SNDFIRSTATE* firState);
void SNDI_fir8(SNDFIRSTATE* filter, int n, float *src, float *dst);
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_lpfFIR8);
#ifdef SKIP_ASM
/**
 * Filter-graph callback of the low-pass FIR node: pulls @p count frames from its input node and low-passes them.
 *
 * The input node (+0x8) is called through its first word as (node, count, dst, src, requester +0x1A), which writes into
 * @p src; when there is no input node, or it returned more than 0, SNDI_fir8 filters @p count frames from
 * @p src to @p dst with the node's FIR state (+0x20). Quirk: unlike SFILTER_bpfFIR8 and SFILTER_hpfFIR8 it filters and
 * returns the full @p count even when the input produced fewer frames (but more than 0). Installed by SFILTER_createLPFFIR8.
 *
 * @param node  the low-pass filter node
 * @param count  the number of frames wanted
 * @param src  the buffer the input fills
 * @param dst  the output buffer
 * @return @p count, or the input's result when it is 0 or less
 */
int SFILTER_lpfFIR8(LPFSTATE* node, int count, float *src, float *dst) {
    SFILTERNODE *input = node->sfn.pfnnext;
    int result;
    if (input == 0 || (result = input->filterfn(input, count, dst, src, node->sfn.requester), result > 0)) {
        SNDI_fir8((SNDFIRSTATE*)(&node->fir), count, src, dst);
        result = count;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createLPFFIR8);
#ifdef SKIP_ASM
extern int SFILTER_lpfFIR8_x(void *, int, void *, void *, int) __asm__("SFILTER_lpfFIR8");

/**
 * Initialises a low-pass FIR filter node: installs SFILTER_lpfFIR8 as its filter function and resets it.
 *
 * Clears the restore function, the four links and the clean flag, then resets the FIR state with SNDI_fir8init.
 * SNDMIXI_buildFxGraph calls it for effect type 2, followed by SFILTER_modifyLPFFIR8.
 *
 * @param self  the node
 * @return 0
 */
int SFILTER_createLPFFIR8(LPFSTATE *self) {
    self->sfn.filterfn = SFILTER_lpfFIR8_x;
    self->sfn.pfnnext = 0;
    self->sfn.pfnnext2 = 0;
    self->sfn.pfnprev1 = 0;
    self->sfn.pfnprev2 = 0;
    self->sfn.clean = 0;
    self->sfn.restorefn = 0;
    SNDI_fir8init(&self->fir);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyLPFFIR8);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Sets a low-pass FIR node's cutoff from fixed-point parameters and recomputes its coefficients.
 *
 * The cutoff (+0x118, the FIR state's high cutoff) becomes 2 * (params[0] >> 8) / (params[1] >> 8), the cutoff
 * frequency over the sample rate (SNDMIXI_buildFxGraph passes freq << 8 and rate << 8); then calcFIRCoeffs recomputes the
 * state at +0x20 as a low-pass (type 2).
 *
 * @param params  [0] cutoff frequency << 8, [1] sample rate << 8
 */
void SFILTER_modifyLPFFIR8(LPFSTATE* self, int *params) {
    self->fir.cutHigh = ((float)(params[0] >> 8) * 2.0f) / (float)(params[1] >> 8);
    calcFIRCoeffs(&self->fir, 2);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_bpfFIR8);
#ifdef SKIP_ASM
// Identical copy of SFILTER_hpfFIR8.

/**
 * Filter-graph callback of the band-pass FIR node: pulls up to @p count frames from its input node and filters them.
 *
 * The input node (+0x8) is called as (node, count, dst, src, requester +0x1A) and fills @p src; its result (or
 * @p count without an input) is how many frames SNDI_fir8 filters into @p dst. A byte-for-byte copy of
 * SFILTER_hpfFIR8. Installed by SFILTER_createBPFFIR8.
 *
 * @param node  the band-pass filter node
 * @param count  the number of frames wanted
 * @param src  the buffer the input fills
 * @param dst  the output buffer
 * @return the frames produced, or the input's result when it is 0 or less
 */
int SFILTER_bpfFIR8(BPFSTATE* node, int count, float *src, float *dst) {
    SFILTERNODE *input;
    int n;
    input = node->sfn.pfnnext;
    if (input != 0) {
        n = input->filterfn(input, count, dst, src, node->sfn.requester);
        if (n <= 0) {
            return n;
        }
    } else {
        n = count;
    }
    SNDI_fir8(&node->fir, n, src, dst);
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createBPFFIR8);
#ifdef SKIP_ASM
extern int SFILTER_bpfFIR8_x(void *, int, void *, void *, int) __asm__("SFILTER_bpfFIR8");

/**
 * Initialises a band-pass FIR filter node: installs SFILTER_bpfFIR8 as its filter function and resets it.
 *
 * Clears the restore function, the links and the clean flag, then resets the FIR state with SNDI_fir8init.
 * SNDMIXI_buildFxGraph calls it for effect type 4, followed by SFILTER_modifyBPFFIR8.
 *
 * @param self  the node
 * @return 0
 */
int SFILTER_createBPFFIR8(BPFSTATE *self) {
    self->sfn.filterfn = SFILTER_bpfFIR8_x;
    self->sfn.pfnnext = 0;
    self->sfn.pfnnext2 = 0;
    self->sfn.pfnprev1 = 0;
    self->sfn.pfnprev2 = 0;
    self->sfn.clean = 0;
    self->sfn.restorefn = 0;
    SNDI_fir8init(&self->fir);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyBPFFIR8);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Sets a band-pass FIR node's two cutoffs from fixed-point parameters and recomputes its coefficients.
 *
 * Low cutoff (+0x114) = (params[0] >> 7) / (params[2] >> 8) and high cutoff (+0x118) = (params[1] >> 7) / (params[2] >>
 * 8), i.e. twice each frequency over the sample rate; then calcFIRCoeffs recomputes the state at +0x20 as a band-pass
 * (type 4).
 *
 * @param params  [0] low frequency << 8, [1] high frequency << 8, [2] sample rate << 8
 */
void SFILTER_modifyBPFFIR8(BPFSTATE* self, int *params) {
    float x = (float)(params[0] >> 7), y = (float)(params[1] >> 7), divisor = (float)(params[2] >> 8);
    self->fir.cutLow = x / divisor;
    self->fir.cutHigh = y / divisor;
    calcFIRCoeffs(&self->fir, 4);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_amplf);
#ifdef SKIP_ASM
int SFILTER_amplf_C(struct AMPLFSTATE *self, int n, float *src, float *dst) __asm__("SFILTER_amplf");
/**
 * Filter-graph callback of the gain node: pulls @p n frames from its input node and scales them by the node's gain.
 *
 * The input node (+0x8) is called as (node, n, dst, src, requester +0x1A) and fills @p src; a result of 0 or less is
 * returned as is. Then a VU0 loop writes dst[k] = src[k] * gain (+0x1C), 16 floats per pass. Quirk: it scales the full
 * @p n even when the input produced fewer frames, and @p n must be a multiple of 16. Installed by SFILTER_createAMPLF.
 *
 * @param n  the number of frames
 * @param src  the buffer the input fills
 * @param dst  the output buffer
 * @return @p n, or the input's result when it is 0 or less
 */
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4/$6/$7 and the scale through $2 itself): dst[k] = src[k] * self->f1C over n floats, 16 per pass. A port replaces it
// with the C loop.
int SFILTER_amplf_C(struct AMPLFSTATE *self, int n, float *src, float *dst) {
    if (self->sfn.pfnnext) {
        int inputResult = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, n, dst, src, self->sfn.requester);
        if (inputResult <= 0) return inputResult;
    }
    // PORT: PS2-only VU0 hand-written loop (scale 4x4 blocks by a factor); one inline asm block.
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        ".set noat\n\t"
        "mfc1 $2, %3\n\t"
        "move $4, %0\n\t"
        "qmtc2.ni $2, $vf1\n\t"
        "sll $4, $4, 2\n\t"
        "move $6, %1\n\t"
        "move $7, %2\n\t"
        "add $4, $4, $6\n"
        "1:\n\t"
        "lqc2 $vf2, 0x0($6)\n\t"
        "lqc2 $vf3, 0x10($6)\n\t"
        "lqc2 $vf4, 0x20($6)\n\t"
        "lqc2 $vf5, 0x30($6)\n\t"
        "addi $6, $6, 0x40\n\t"
        "vmulx.xyzw $vf2, $vf2, $vf1x\n\t"
        "vmulx.xyzw $vf3, $vf3, $vf1x\n\t"
        "vmulx.xyzw $vf4, $vf4, $vf1x\n\t"
        "vmulx.xyzw $vf5, $vf5, $vf1x\n\t"
        "sqc2 $vf2, 0x0($7)\n\t"
        "sqc2 $vf3, 0x10($7)\n\t"
        "sqc2 $vf4, 0x20($7)\n\t"
        "sqc2 $vf5, 0x30($7)\n\t"
        "bne $4, $6, 1b\n\t"
        "addi $7, $7, 0x40\n\t"
        ".set pop\n"
        : : "r"(n), "r"(src), "r"(dst), "f"(self->gain)
        : "$2", "$4", "$6", "$7", "memory");
#else
    {
        const float *end = src + n;
        do {
            int k;
            for (k = 0; k < 16; k++)
                dst[k] = src[k] * self->gain;
            src += 16;
            dst += 16;
        } while (src != end);
    }
#endif /* EE_INLINE_ASM */
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createAMPLF);
#ifdef SKIP_ASM
extern void SFILTER_amplf();

/**
 * Initialises a gain filter node: installs SFILTER_amplf as its filter function, clears the links and the gain.
 *
 * Clears the restore function (+0x4), the links (+0x8..+0x14), the clean flag (+0x1B) and the gain (+0x1C).
 * SNDMIXI_buildFxGraph calls it for effect type 6, followed by SFILTER_modifyAMPLF.
 *
 * @param node  the node
 * @return 0
 */
int SFILTER_createAMPLF(AMPLFSTATE* node) {
    node->sfn.pfnnext = 0;
    (*(void (**)())&node->sfn) = SFILTER_amplf;
    node->sfn.pfnnext2 = 0;
    node->sfn.pfnprev1 = 0;
    node->sfn.pfnprev2 = 0;
    (node->sfn.clean) = 0;
    node->sfn.restorefn = 0;
    (*(int*)&node->gain) = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyAMPLF);
#ifdef SKIP_ASM
/**
 * Sets a gain filter node's gain (+0x1C) to params[0] / 256.
 *
 * @param node  the gain node
 * @param params  [0] the gain in 24.8 fixed point
 */
void SFILTER_modifyAMPLF(AMPLFSTATE* node, int *params) {
    node->gain = (float) ((float) *params * 0.00390625f);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_mixer);
#ifdef SKIP_ASM
extern void ff_F178(void *) __asm__("SNDMEMI_free");
extern void *fa_F178(int) __asm__("SNDMEMI_alloc");
int SFILTER_mixer_C(struct MIXERSTATE *self, int n, void *srcBuf, float *dstBuf) __asm__("SFILTER_mixer");
/**
 * Filter-graph callback of the mixer node: sums its two input nodes into @p dstBuf.
 *
 * First grows the scratch buffer (+0x1C, capacity +0x20 frames) to @p n floats (SNDMEMI_free, SNDMEMI_alloc). The first
 * input (+0x8) is called with requester 1 and writes @p n frames into @p dstBuf; the second (+0xC) with requester 2 into
 * the scratch buffer; a result of 0 or less from either is returned at once. A VU0 loop then adds the scratch buffer
 * into @p dstBuf, 16 floats per pass. Installed by SFILTER_createMIX; SFILTER_mixerrestore frees the buffer.
 *
 * @param n  the number of frames
 * @param srcBuf  the source buffer, passed through to both inputs
 * @param dstBuf  the output buffer
 * @return @p n, or an input's result when it is 0 or less
 */
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4/$5/$6 itself): a3[k] += self->f1C[k] over n floats, 16 per pass. A port replaces it with the C loop.
int SFILTER_mixer_C(struct MIXERSTATE *self, int n, void *srcBuf, float *dstBuf) {
    int inputResult;
    if (self->tempbufframes < n) {
        if (((void*)self->ptempbuf)) ff_F178(((void*)self->ptempbuf));
        self->tempbufframes = n;
        (self->ptempbuf) = fa_F178(n << 2);
    }
    inputResult = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, n, srcBuf, dstBuf, 1);
    if (inputResult <= 0) return inputResult;
    inputResult = self->sfn.pfnnext2->filterfn(self->sfn.pfnnext2, n, srcBuf, self->ptempbuf, 2);
    if (inputResult <= 0) return inputResult;
    {
            // PORT: PS2-only VU0 hand-written loop (add a scratch buffer into the destination, 4x4 floats per step).
#if EE_INLINE_ASM
            __asm__ volatile(
                ".set push\n\t"
                ".set noreorder\n\t"
                ".set noat\n\t"
                "move $4, %0\n\t"
                "sll $4, $4, 2\n\t"
                "move $5, %1\n\t"
                "move $6, %2\n\t"
                "add $4, $4, $5\n"
                "1:\n\t"
                "lqc2 $vf2, 0x0($5)\n\t"
                "lqc2 $vf3, 0x10($5)\n\t"
                "lqc2 $vf4, 0x20($5)\n\t"
                "lqc2 $vf5, 0x30($5)\n\t"
                "lqc2 $vf6, 0x0($6)\n\t"
                "lqc2 $vf7, 0x10($6)\n\t"
                "lqc2 $vf8, 0x20($6)\n\t"
                "lqc2 $vf9, 0x30($6)\n\t"
                "addi $5, $5, 0x40\n\t"
                "vadd.xyzw $vf6, $vf6, $vf2\n\t"
                "vadd.xyzw $vf7, $vf7, $vf3\n\t"
                "vadd.xyzw $vf8, $vf8, $vf4\n\t"
                "vadd.xyzw $vf9, $vf9, $vf5\n\t"
                "sqc2 $vf6, 0x0($6)\n\t"
                "sqc2 $vf7, 0x10($6)\n\t"
                "sqc2 $vf8, 0x20($6)\n\t"
                "sqc2 $vf9, 0x30($6)\n\t"
                "bne $4, $5, 1b\n\t"
                "addi $6, $6, 0x40\n\t"
                ".set pop\n"
                : : "r"(n), "r"(((void*)self->ptempbuf)), "r"(dstBuf)
                : "$4", "$5", "$6", "memory");
#else
            const float *scratch = self->ptempbuf;
            const float *end = scratch + n;
            float *out = dstBuf;

            do {
                int k;
                for (k = 0; k < 16; k++)
                    out[k] = out[k] + scratch[k];
                scratch += 16;
                out += 16;
            } while (scratch != end);
#endif /* EE_INLINE_ASM */
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_mixerrestore);
#ifdef SKIP_ASM
/**
 * Frees a mixer node's scratch buffer (+0x1C) with SNDMEMI_free, if it has one. The node's restore function.
 *
 * Quirk: the pointer and its capacity (+0x20) are not cleared.
 *
 * @param node  the mixer node
 */
void SFILTER_mixerrestore(MIXERSTATE* node) {
    float *buffer;

    buffer = ((MIXERSTATE *)node)->ptempbuf;
    if (buffer != 0) {
        SNDMEMI_free(buffer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createMIX);
#ifdef SKIP_ASM
void SFILTER_mixer_F2C0(void) __asm__("SFILTER_mixer");

/**
 * Initialises a mixer filter node: installs SFILTER_mixer as its filter and SFILTER_mixerrestore as its restore function.
 *
 * Clears the links (+0x8..+0x14), the clean flag (+0x1B), the scratch buffer (+0x1C) and its capacity (+0x20).
 * SNDMIXI_buildFxGraph calls it for effect type 8.
 *
 * @param node  the node
 * @return 0
 */
int SFILTER_createMIX(MIXERSTATE* node) {
    node->sfn.restorefn = (void (*)(void*))SFILTER_mixerrestore;
    *(void (**)(void))&node->sfn = SFILTER_mixer_F2C0;
    node->sfn.pfnnext = 0;
    node->sfn.pfnnext2 = 0;
    node->sfn.pfnprev1 = 0;
    node->sfn.pfnprev2 = 0;
    node->sfn.clean = 0;
    node->ptempbuf = 0;
    node->tempbufframes = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_runResonator);
#ifdef SKIP_ASM
/**
 * Runs a two-pole resonator over @p n float samples, or copies them through when its parameters are out of range.
 *
 * Active when the bandwidth (+0x24) is below 2 * rate / pi and the centre frequency (+0x20) is above 0 and below rate /
 * 2 (rate: +0x1C). Then y = a0 * (x + 1e-20) + 2 * r * cos(theta) * y1 - r * r * y2 with gain a0 (+0x30), pole radius r
 * (+0x28), cos(theta) (+0x2C) and the last two outputs y1 (+0x38) and y2 (+0x3C), which it updates; the 1e-20 keeps
 * denormals away. Called by SFILTER_reson.
 *
 * @param sv  the resonator state
 * @param n  the number of samples
 * @param in  the input floats
 * @param out  the output floats
 */
void SFILTER_runResonator(void *sv, int n, float *in, float *out) {
    struct RESONSTATE *resonState = (struct RESONSTATE *)sv;
    int sampleRate = resonState->samplerate;
    float t, radius, scaledIn, sample;
    if (resonState->bw < (2.0f * (float)sampleRate) / 3.1415927f && (t = resonState->resonfreq, t > 0.0f) && t < (float)(sampleRate >> 1)) {
        if (n > 0) {
            do {
                radius = resonState->r;
                n -= 1;
                scaledIn = resonState->a0 * (*in + 1e-20f);
                in += 1;
                *out = (scaledIn + (2.0f * radius * resonState->costheta * resonState->ynminus1)) - (radius * radius * resonState->ynminus2);
                resonState->ynminus2 = resonState->ynminus1;
                t = *out;
                out += 1;
                resonState->ynminus1 = t;
            } while (n != 0);
        }
    } else if (n > 0) {
        do {
            sample = *in;
            n -= 1;
            in += 1;
            *out = sample;
            out += 1;
        } while (n != 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_reson);
#ifdef SKIP_ASM
/**
 * Filter-graph callback of the resonator node: pulls up to @p count frames from its input node and resonates them.
 *
 * The input node (+0x8) is called as (node, count, arg3, arg2, requester +0x1A) and fills @p srcBuf; its result (or
 * @p count without an input) is how many frames SFILTER_runResonator processes into @p dstBuf. Installed by SFILTER_createRESON.
 *
 * @param node  the resonator node
 * @param count  the number of frames wanted
 * @param srcBuf  the buffer the input fills
 * @param dstBuf  the output buffer
 * @return the frames produced, or the input's result when it is 0 or less
 */
int SFILTER_reson(RESONSTATE* node, int count, float *srcBuf, float *dstBuf) {
    int (**obj)(void *, int, float *, float *, int);
    int n;
    obj = (int (**)(void *, int, float *, float *, int))((RESONSTATE *)node)->sfn.pfnnext;
    if (obj != 0) {
        n = (*obj)(obj, count, dstBuf, srcBuf, ((RESONSTATE *)node)->sfn.requester);
        if (n <= 0) {
            return n;
        }
    } else {
        n = count;
    }
    SFILTER_runResonator(node, n, srcBuf, dstBuf);
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createRESON);
#ifdef SKIP_ASM
void SFILTER_reson_F498(void) __asm__("SFILTER_reson");

/**
 * Initialises a resonator filter node: installs SFILTER_reson as its filter function and clears its history.
 *
 * Clears the restore function (+0x4), the links (+0x8..+0x14), the clean flag (+0x1B), the input sample (+0x34) and the
 * two previous outputs (+0x38, +0x3C). SNDMIXI_buildFxGraph calls it for effect type 5, followed by SFILTER_modifyRESON.
 *
 * @param effect  the node
 * @return 0
 */
int SFILTER_createRESON(RESONSTATE* effect) {
    effect->sfn.pfnnext = 0;
    *(void (**)(void))&effect->sfn = SFILTER_reson_F498;
    effect->sfn.pfnnext2 = 0;
    effect->sfn.pfnprev1 = 0;
    effect->sfn.pfnprev2 = 0;
    effect->sfn.clean = 0;
    effect->sfn.restorefn = 0;
    effect->xn = 0.0f;
    effect->ynminus1 = 0.0f;
    effect->ynminus2 = 0.0f;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyRESON);
#ifdef SKIP_ASM
/**
 * Configures a resonator filter node from fixed-point parameters: centre frequency, sample rate, bandwidth and gain.
 *
 * Stores the rate (params[1] >> 8) in samplerate, the centre frequency (params[0] >> 8) in resonfreq and the
 * bandwidth (params[2] >> 8) in bw. The pole radius r = 1 - bw * pi / rate goes to r, the cosine term 2r / (1 + r^2) *
 * cos(2 * pi * freq / rate) (SNDI_cos) to costheta, and the gain (1 - r^2) * (params[3] / 256) *
 * SNDI_rootof1plusx(-c^2) (about sqrt(1 - c^2)) to a0. SNDMIXI_buildFxGraph calls it after SFILTER_createRESON for effect
 * type 5.
 *
 * @param effect  the resonator node
 * @param params  [0] centre frequency << 8, [1] sample rate << 8, [2] bandwidth << 8, [3] gain in 24.8
 */
void SFILTER_modifyRESON(RESONSTATE* effect, int *params) {
    float fa, fb, fc, fd, radiusSq, radius, cosCoef;
    int ia = params[0] >> 8;
    int ib = params[1] >> 8;
    int ic = params[2] >> 8;
    fa = (float)ia;
    fd = (float)params[3];
    fc = (float)ic;
    fb = (float)ib;
    effect->samplerate = ib;
    effect->resonfreq = fa;
    fd = fd * 0.00390625f;
    effect->bw = fc;
    radius = 1.0f - (fc * 3.1415927f) / fb;
    effect->r = radius;
    radiusSq = radius * radius;
    cosCoef = (2.0f * effect->r) / (radiusSq + 1.0f) * SNDI_cos((fa * 6.2831855f) / fb);
    effect->costheta = cosCoef;
    effect->a0 = (1.0f - radiusSq) * fd * SNDI_rootof1plusx(-cosCoef * cosCoef);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_splitter);
#ifdef SKIP_ASM
extern void *SNDMEMI_alloc_F5D0(int) __asm__("SNDMEMI_alloc");
extern void SNDMEMI_free_F5D0(void *) __asm__("SNDMEMI_free");

/**
 * Filter-graph callback of the splitter node: feeds one input to two consumers, pulling it once and replaying a copy.
 *
 * If the "must empty" flag (+0x24) is set it is cleared and "is empty" (+0x26) is set. The copy buffer (+0x1C) grows to
 * @p n floats when its capacity (+0x20) is smaller (SNDMEMI_free, SNDMEMI_alloc). When empty, the input node (+0x8) is
 * called as (node, n, dst, workBuf, 1) and fills @p workBuf, which Util_MemCpy copies to @p dst and into the copy
 * buffer, and the flag is cleared; otherwise the copy buffer goes to @p dst and "must empty" is set, so the next call
 * pulls fresh input. Installed by SFILTER_createSPLIT.
 *
 * @param n  the number of frames
 * @param workBuf  the buffer the input fills
 * @param dst  the output buffer
 * @return @p n, or the input's result when it is 0 or less
 */
int SFILTER_splitter(SPLITSTATE* self, int n, char *workBuf, char *dst) {
    int bytes, result;
    void *oldBuf;
    int *obj;
    if (self->mustempty != 0) {
        self->mustempty = 0;
        self->isempty = 1;
    }
    bytes = n * 4;
    if (self->sizebuf < n) {
        oldBuf = self->pdatabuf;
        if (oldBuf != 0) {
            SNDMEMI_free_F5D0(oldBuf);
        }
        self->pdatabuf = SNDMEMI_alloc_F5D0(bytes);
        self->sizebuf = n;
    }
    if (self->isempty != 0) {
        int (**vt)(void *, int, char *, char *, int) = (int (**)(void*, int, char*, char*, int))self->sfn.pfnnext;
        result = (*vt)(vt, n, dst, workBuf, 1);
        if (result <= 0) {
            return result;
        }
        Util_MemCpy(dst, workBuf, bytes);
        Util_MemCpy((char*)self->pdatabuf, workBuf, bytes);
        self->isempty = 0;
    } else {
        Util_MemCpy(dst, (char*)self->pdatabuf, bytes);
        self->mustempty = 1;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_splitrestore);
#ifdef SKIP_ASM
/**
 * Frees a splitter node's copy buffer (+0x1C) with SNDMEMI_free, if it has one. The node's restore function.
 *
 * Quirk: the pointer and its capacity (+0x20) are not cleared.
 *
 * @param effect  the splitter node
 */
void SFILTER_splitrestore(SPLITSTATE* effect) {
    void *buffer;

    buffer = ((SPLITSTATE *)effect)->pdatabuf;
    if (buffer != 0) {
        SNDMEMI_free(buffer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createSPLIT);
#ifdef SKIP_ASM
extern int SFILTER_splitter_F6F8(void *, int, void *, void *, int) __asm__("SFILTER_splitter");
extern void SFILTER_splitrestore_F6F8(void *) __asm__("SFILTER_splitrestore");

/**
 * Initialises a splitter filter node: installs SFILTER_splitter as its filter and SFILTER_splitrestore as its restore
 * function.
 *
 * Sets isempty to 1 and clears the links, the clean flag, the copy buffer (pdatabuf), its capacity (sizebuf) and
 * mustempty. SNDMIXI_buildFxGraph calls it for effect type 9.
 *
 * @param self  the node
 * @return 0
 */
int SFILTER_createSPLIT(SPLITSTATE *self) {
    self->isempty = 1;
    self->sfn.restorefn = SFILTER_splitrestore_F6F8;
    self->sfn.filterfn = SFILTER_splitter_F6F8;
    self->sfn.pfnnext2 = 0;
    self->sfn.pfnprev1 = 0;
    self->sfn.pfnprev2 = 0;
    self->sfn.clean = 0;
    self->sizebuf = 0;
    self->pdatabuf = 0;
    self->mustempty = 0;
    self->sfn.pfnnext = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_src);
#ifdef SKIP_ASM
/**
 * Filter-graph callback of the source node: copies @p n floats from its data pointer (+0x1C) to @p dst and advances it.
 *
 * The copy is Util_MemCpy of n * 4 bytes; nothing checks the end of the data. Installed by SFILTER_initSOURCE.
 *
 * @param n  the number of frames
 * @param workBuf  unused
 * @param dst  the output buffer
 * @return @p n
 */
int SFILTER_src(SRCSTATE* self, int n, int workBuf, void *dst) {
    Util_MemCpy(dst, ((SRCSTATE *)self)->pdata, n * 4);
    ((SRCSTATE *)self)->pdata += n;
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_initSOURCE);
#ifdef SKIP_ASM
int SFILTER_src_F798(void *, int, void *, void *, int) __asm__("SFILTER_src");

/**
 * Points a source filter node at its sample data and installs SFILTER_src as its filter function.
 *
 * Stores @p buffer as the node's data (pdata) and clears the restore function. Called by SNDMIXI_runFx.
 *
 * @param effect  the source node
 * @param buffer  the float samples it will hand out
 */
void SFILTER_initSOURCE(SRCSTATE* effect, float *buffer) {
    effect->pdata = buffer;
    effect->sfn.restorefn = 0;
    effect->sfn.filterfn = SFILTER_src_F798;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createSOURCE);
#ifdef SKIP_ASM
/**
 * Resets a source filter node: clears its links (sfn.pfnnext .. pfnprev2), the clean flag (sfn.clean) and the data
 * pointer (pdata).
 *
 * Quirk: it installs no filter function; SFILTER_initSOURCE does that when the data is attached. SNDMIXI_buildFxGraph calls it for
 * effect type 0.
 *
 * @param effect  the source node
 * @return 0
 */
int SFILTER_createSOURCE(SRCSTATE* effect) {
    effect->sfn.pfnnext = 0;
    effect->sfn.pfnnext2 = 0;
    effect->sfn.pfnprev1 = 0;
    effect->sfn.pfnprev2 = 0;
    effect->sfn.clean = 0;
    effect->pdata = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_echo);
#ifdef SKIP_ASM
int SFILTER_echo_C(struct ECHOSTATE *self, int n, float *a2, float *a3) __asm__("SFILTER_echo");
/**
 * Filter-graph callback of the echo node: pulls frames from its input and runs them through a feedback delay line.
 *
 * The input node (+0x8) is called as (node, n, a3, a2, requester +0x1A) and fills @p srcBuf (a result of 0 or less is
 * returned). Then, in chunks that stop at the end of the circular delay line (+0x1C, length +0x28, position +0x24), a
 * VU0 loop computes per sample d' = d * k.x + in, out = d' * k.y + d with k the quad at +0x30 (feedback, negative
 * feedback from SFILTER_modifyECHO, so an all-pass), writing d' back into the line and out to @p dstBuf. Quirk: it processes the
 * full @p n even when the input produced fewer frames; chunks must be multiples of 16. Installed by SFILTER_createECHO.
 *
 * @param n  the number of frames
 * @param srcBuf  the buffer the input fills
 * @param dstBuf  the output buffer
 * @return @p n, or the input's result when it is 0 or less
 */
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4..$8 itself): per chunk, a delay-line step d' = d * f.x + in, out = d' * f.y + d with f = self->f30, d' written back
// to the delay line at self->f1C + pos and out to dst, 16 floats per pass. A port replaces it with the C loop.
int SFILTER_echo_C(struct ECHOSTATE *self, int n, float *srcBuf, float *dstBuf) {
    float *src;
    float *dst;
    int rem;
    int chunk;
    if (self->sfn.pfnnext) {
        chunk = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, n, dstBuf, srcBuf, self->sfn.requester);
        if (chunk <= 0) return chunk;
    }
    src = srcBuf;
    dst = dstBuf;
    rem = n;
    if (rem > 0) {
        int size = self->bufsamples;
        do {
            int pos;
            if (!(self->sampleindex < size)) self->sampleindex = 0;
            pos = self->sampleindex;
            chunk = self->bufsamples - pos;
            if (rem < chunk) chunk = rem;
            // PORT: PS2-only VU0 hand-written loop (blend two 4x4 float blocks with a 2-term factor); one inline asm block.
#if EE_INLINE_ASM
            __asm__ volatile(
                ".set push\n\t"
                ".set noreorder\n\t"
                ".set noat\n\t"
                "move $6, %0\n\t"
                "move $4, %1\n\t"
                "move $5, %2\n\t"
                "sll $6, $6, 2\n\t"
                "move $7, %3\n\t"
                "move $8, %4\n\t"
                "add $6, $6, $7\n\t"
                "lqc2 $vf1, 0x0($4)\n"
                "1:\n\t"
                "lqc2 $vf4, 0x0($5)\n\t"
                "lqc2 $vf5, 0x10($5)\n\t"
                "lqc2 $vf6, 0x20($5)\n\t"
                "lqc2 $vf7, 0x30($5)\n\t"
                "lqc2 $vf8, 0x0($7)\n\t"
                "lqc2 $vf9, 0x10($7)\n\t"
                "lqc2 $vf10, 0x20($7)\n\t"
                "lqc2 $vf11, 0x30($7)\n\t"
                "vmulx.xyzw $vf12, $vf4, $vf1x\n\t"
                "vmulx.xyzw $vf13, $vf5, $vf1x\n\t"
                "vmulx.xyzw $vf14, $vf6, $vf1x\n\t"
                "vmulx.xyzw $vf15, $vf7, $vf1x\n\t"
                "vadd.xyzw $vf12, $vf12, $vf8\n\t"
                "vadd.xyzw $vf13, $vf13, $vf9\n\t"
                "vadd.xyzw $vf14, $vf14, $vf10\n\t"
                "vadd.xyzw $vf15, $vf15, $vf11\n\t"
                "vmuly.xyzw $vf8, $vf12, $vf1y\n\t"
                "vmuly.xyzw $vf9, $vf13, $vf1y\n\t"
                "vmuly.xyzw $vf10, $vf14, $vf1y\n\t"
                "vmuly.xyzw $vf11, $vf15, $vf1y\n\t"
                "vadd.xyzw $vf8, $vf8, $vf4\n\t"
                "vadd.xyzw $vf9, $vf9, $vf5\n\t"
                "vadd.xyzw $vf10, $vf10, $vf6\n\t"
                "vadd.xyzw $vf11, $vf11, $vf7\n\t"
                "addi $7, $7, 0x40\n\t"
                "addi $8, $8, 0x40\n\t"
                "sqc2 $vf12, 0x0($5)\n\t"
                "sqc2 $vf13, 0x10($5)\n\t"
                "sqc2 $vf14, 0x20($5)\n\t"
                "sqc2 $vf15, 0x30($5)\n\t"
                "sqc2 $vf8, -0x40($8)\n\t"
                "sqc2 $vf9, -0x30($8)\n\t"
                "sqc2 $vf10, -0x20($8)\n\t"
                "sqc2 $vf11, -0x10($8)\n\t"
                "bne $6, $7, 1b\n\t"
                "addi $5, $5, 0x40\n\t"
                ".set pop\n"
                : : "r"(chunk), "r"(((float*)&self->fblevels)), "r"(self->pdelaybuf + pos), "r"(src), "r"(dst)
                : "$4", "$5", "$6", "$7", "$8", "memory");
#else
            {
                float *delay = self->pdelaybuf + pos;
                const float *in = src, *end = src + chunk;
                float *out = dst;
                do {
                    int k;
                    for (k = 0; k < 16; k++) {
                        float echo = delay[k] * self->fblevels + in[k];
                        out[k] = echo * self->fbneglevels + delay[k];
                        delay[k] = echo;
                    }
                    delay += 16;
                    in += 16;
                    out += 16;
                } while (in != end);
            }
#endif /* EE_INLINE_ASM */
            self->sampleindex = pos + chunk;
            rem -= chunk;
            src += chunk;
            dst += chunk;
        } while (rem > 0);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_echorestore);
#ifdef SKIP_ASM
/**
 * Frees an echo node's delay line: SNDMEMI_free on the allocation (+0x20), then clears it and the aligned pointer
 * (+0x1C). The node's restore function; SFILTER_modifyECHO also calls it before reallocating.
 *
 * @param effect  the echo node
 */
void SFILTER_echorestore(ECHOSTATE* effect) {
    float *buffer;

    buffer = effect->punaligneddelaybuf;
    if (buffer != 0) {
        SNDMEMI_free(buffer);
        effect->punaligneddelaybuf = 0;
        effect->pdelaybuf = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createECHO);
#ifdef SKIP_ASM
void SFILTER_echo_F998(void) __asm__("SFILTER_echo");

/**
 * Initialises an echo filter node: installs SFILTER_echo as its filter and SFILTER_echorestore as its restore function.
 *
 * Clears the links (+0x8..+0x14), the clean flag (+0x1B) and both delay-line pointers (+0x1C, +0x20). SNDMIXI_buildFxGraph
 * calls it for effect type 7, followed by SFILTER_modifyECHO.
 *
 * @param effect  the node
 * @return 0
 */
int SFILTER_createECHO(ECHOSTATE* effect) {
    effect->sfn.restorefn = (void (*)(void*))SFILTER_echorestore;
    *(void (**)(void))&effect->sfn = SFILTER_echo_F998;
    effect->sfn.pfnnext = 0;
    effect->sfn.pfnnext2 = 0;
    effect->sfn.pfnprev1 = 0;
    effect->sfn.pfnprev2 = 0;
    effect->sfn.clean = 0;
    effect->punaligneddelaybuf = 0;
    effect->pdelaybuf = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyECHO);
#ifdef SKIP_ASM
extern char *f_5C60_F9D8(int) __asm__("SNDMEMI_alloc");
extern void f_6210_F9D8(char *, int, int) __asm__("memset");
/**
 * Configures an echo node: sets its feedback and allocates a zeroed delay line of a prime multiple of 16 samples.
 *
 * Frees any old line (SFILTER_echorestore). The feedback (params[0] >> 1) / 127 goes to fblevels and its negation to
 * fbneglevels. The length SNDI_findmult16(rate, delay ms) is stored in bufsamples; SNDMEMI_alloc allocates length * 4 +
 * 16 bytes (punaligneddelaybuf), the 16-byte aligned start goes to pdelaybuf and is cleared (memset); the position
 * (sampleindex) restarts at 0.
 *
 * @param effect  the echo node
 * @param params  [0] feedback level (0..254), [1] sample rate << 8, [2] delay in ms << 8
 */
void SFILTER_modifyECHO(ECHOSTATE* effect, int *params) {
    float temp_f0;
    int gain;
    int temp_16_2;
    int rate;
    int delayMs;
    int temp_2;
    char *temp_2_2;
    int temp_3;

    gain = params[0] >> 1;
    rate = params[1] >> 8;
    delayMs = params[2] >> 8;
    SFILTER_echorestore(effect);
    temp_f0 = (float) gain * (1.0f / 127.0f);
    effect->fblevels = temp_f0;
    effect->fbneglevels = -temp_f0;
    temp_2 = SNDI_findmult16(rate, delayMs);
    temp_16_2 = temp_2 * 4;
    effect->bufsamples = temp_2;
    temp_2_2 = f_5C60_F9D8(temp_16_2 + 0x10);
    effect->punaligneddelaybuf = (float*)temp_2_2;
    temp_3 = ((unsigned int) ((int)temp_2_2 + 0xF) >> 4) * 0x10;
    effect->pdelaybuf = (float*)temp_3;
    f_6210_F9D8((char*)temp_3, 0, temp_16_2);
    effect->sampleindex = 0;
}
#endif
