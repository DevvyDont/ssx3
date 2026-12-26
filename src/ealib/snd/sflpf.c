#include "common.h"
#include "eeasm.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_ft16);
#ifdef SKIP_ASM
/**
 * Converts a mixer output from floats to 16-bit samples (a filter node's process function).
 *
 * If the node has an input (+0x08) it first pulls the frames from it into @p src, passing on a result of 0 or less.
 * Then an MMI / VU0 loop clamps the floats to -32768..32767 and packs them, 16 at a time.
 *
 * @param n  the number of frames
 * @param src  the float samples
 * @param dst  the 16-bit destination
 * @return n, or the input's result when it is 0 or less
 */
// PORT: hand-written VU0 + MMI loop (ppach and trapping addi have no gcc 2.95 pattern; bgtzl with the pointer step in
// its slot; the block keeps its count/source/destination in fixed $4/$5/$6, gcc's own choice is the s-registers:
// 95.40): clamps n floats to [-32768, 32767], converts them to int and packs them to 16-bit samples, 16 per pass.
// A port replaces it with a C clamp-and-convert loop.
int SFILTER_ft16(struct FT16STATE *self, int n, float *src, short *dst) {
    if (self->sfn.pfnnext) {
        int framesIn = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, n, dst, src, self->sfn.requester);
        if (framesIn <= 0) return framesIn;
    }
    // PORT: PS2-only VU0 hand-written loop (clamp floats to the 16-bit range and pack); one inline asm block.
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        ".set noat\n\t"
        "move $4, %0\n\t"
        "move $5, %1\n\t"
        "move $6, %2\n\t"
        "addiu $8, $0, -0x8000\n\t"
        "addiu $9, $0, 0x7FFF\n\t"
        "qmtc2.ni $8, $vf1\n\t"
        "qmtc2.ni $9, $vf2\n\t"
        "vitof0.xyzw $vf1, $vf1\n\t"
        "vitof0.xyzw $vf2, $vf2\n"
        "1:\n\t"
        "lqc2 $vf3, 0x0($5)\n\t"
        "lqc2 $vf4, 0x10($5)\n\t"
        "lqc2 $vf5, 0x20($5)\n\t"
        "lqc2 $vf6, 0x30($5)\n\t"
        "vmaxx.xyzw $vf3, $vf3, $vf1x\n\t"
        "vmaxx.xyzw $vf4, $vf4, $vf1x\n\t"
        "vmaxx.xyzw $vf5, $vf5, $vf1x\n\t"
        "vmaxx.xyzw $vf6, $vf6, $vf1x\n\t"
        "vminix.xyzw $vf3, $vf3, $vf2x\n\t"
        "vminix.xyzw $vf4, $vf4, $vf2x\n\t"
        "vminix.xyzw $vf5, $vf5, $vf2x\n\t"
        "vminix.xyzw $vf6, $vf6, $vf2x\n\t"
        "vftoi0.xyzw $vf3, $vf3\n\t"
        "vftoi0.xyzw $vf4, $vf4\n\t"
        "vftoi0.xyzw $vf5, $vf5\n\t"
        "vftoi0.xyzw $vf6, $vf6\n\t"
        "addi $4, $4, -0x10\n\t"
        "addi $5, $5, 0x40\n\t"
        "qmfc2.ni $7, $vf3\n\t"
        "qmfc2.ni $8, $vf4\n\t"
        "qmfc2.ni $9, $vf5\n\t"
        "qmfc2.ni $10, $vf6\n\t"
        "ppach $7, $8, $7\n\t"
        "ppach $9, $10, $9\n\t"
        "sq $7, 0x0($6)\n\t"
        "sq $9, 0x10($6)\n\t"
        "bgtzl $4, 1b\n\t"
        "addi $6, $6, 0x20\n\t"
        ".set pop\n"
        : : "r"(n), "r"(src), "r"(dst)
        : "$4", "$5", "$6", "$7", "$8", "$9", "$10", "memory");
#else
    {
        int remaining = n; /* 16 samples per pass, one pass at least */
        do {
            int k;
            for (k = 0; k < 16; k++) {
                float sample = src[k];
                if (sample < -32768.0f)
                    sample = -32768.0f;
                if (sample > 32767.0f)
                    sample = 32767.0f;
                dst[k] = (short)(int)sample;
            }
            src += 16;
            dst += 16;
            remaining -= 16;
        } while (remaining > 0);
    }
#endif /* EE_INLINE_ASM */
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_ft16init);
#ifdef SKIP_ASM
/**
 * Sets up a float-to-16-bit conversion node: process function SFILTER_ft16, no release.
 *
 * MIX_create gives every mixer output one.
 *
 * @param node  the node
 */
void SFILTER_ft16init(FT16STATE* node) {
    node->sfn.restorefn = 0;
    node->sfn.filterfn = (int (*)(void *, int, void *, void *, int))SFILTER_ft16;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_lpfRC);
#ifdef SKIP_ASM
typedef int (*vfn_A7B8)(void *, int, float *, float *, unsigned char);
int SFILTER_lpfRC_A7B8(char *, int, float *, float *) __asm__("SFILTER_lpfRC");
/**
 * Runs a one-pole low-pass filter over frames (a filter node's process function).
 *
 * Pulls the input from the node feeding it (+0x08), if any, stopping on a result of 0 or less; then each output is
 * state = state * +0x20 + +0x24 * input (state at +0x1C).
 *
 * @param n  the number of frames
 * @param in  the input samples (filled by the feeding node)
 * @param out  the output samples
 * @return n, or the feeding node's result when it is 0 or less
 */
int SFILTER_lpfRC_A7B8(char *vself, int n, float *in, float *out) {
    LPFRCSTATE* self = (LPFRCSTATE*)vself;
    void **upstream = (void**)self->sfn.pfnnext;
    int result;
    float *st;
    int i;
    if (upstream == 0 || (result = ((vfn_A7B8)(*(void **)upstream))(upstream, n, out, in, self->sfn.requester)) > 0) {
        st = (float *)(&self->lpf);
        for (i = 0; i < n; i++) {
            st[0] = st[0] * st[1] + st[2] * in[i];
            out[i] = st[0];
        }
        result = n;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_createLPFRC);
#ifdef SKIP_ASM
extern void SFILTER_lpfRC();

/**
 * Sets up a one-pole low-pass node: process function SFILTER_lpfRC, no links, no release, state cleared.
 *
 * Used by SNDMIXI_buildFxGraph for effect node type 1 and by MIX_setlowpass.
 *
 * @param node  the node
 * @return 0
 */
int SFILTER_createLPFRC(LPFRCSTATE* node) {
    node->sfn.pfnnext = 0;
    (*(void (**)())&node->sfn) = SFILTER_lpfRC;
    node->sfn.pfnnext2 = 0;
    node->sfn.pfnprev1 = 0;
    node->sfn.pfnprev2 = 0;
    (node->sfn.clean) = 0;
    node->sfn.restorefn = 0;
    (*(int*)&node->lpf) = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_modifyLPFRC);
#ifdef SKIP_ASM
/**
 * Sets a one-pole low-pass node's coefficients from its parameters.
 *
 * With k = 2 * cutoff / rate: input gain lpf.inverse = k * gain / 256 and feedback lpf.leakage = (1 - k) * gain / 256.
 *
 * @param node  the node
 * @param params  [0] cutoff, [1] rate (both in the same fixed point), [2] gain (256 = 1.0)
 */
void SFILTER_modifyLPFRC(LPFRCSTATE* node, int *params) {
    float temp_f1;
    float temp_f2;

    temp_f1 = (2.0f * (float) params[0]) / (float) params[1];
    temp_f2 = 1.0f - temp_f1;
    node->lpf.inverse = temp_f1;
    node->lpf.leakage = temp_f2;
    node->lpf.inverse = (float) (temp_f1 * ((float) params[2] * 0.00390625f));
    node->lpf.leakage = (float) (temp_f2 * ((float) params[2] * 0.00390625f));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_hpfFIR8);
#ifdef SKIP_ASM
/**
 * Runs the high-pass FIR filter over frames (a filter node's process function).
 *
 * Pulls the input from the node feeding it (+0x08), if any, stopping on a result of 0 or less, then filters with the
 * FIR state at +0x20 (SNDI_fir8).
 *
 * @param node  the filter node
 * @param count  the number of frames
 * @param src  the input samples (filled by the feeding node)
 * @param dst  the output samples
 * @return the frames filtered, or the feeding node's result when it is 0 or less
 */
int SFILTER_hpfFIR8(HPFSTATE* node, int count, float *src, float *dst) {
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
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_createHPFFIR8);
#ifdef SKIP_ASM
extern int SFILTER_hpfFIR8_x(void *, int, void *, void *, int) __asm__("SFILTER_hpfFIR8");

/**
 * Sets up a high-pass FIR node: process function SFILTER_hpfFIR8, no links, no release, FIR state initialised by
 * SNDI_fir8init.
 *
 * Used by MIX_sethighpass and by SNDMIXI_buildFxGraph for effect node type 3.
 *
 * @param self  the node
 * @return 0
 */
int SFILTER_createHPFFIR8(HPFSTATE *self) {
    self->sfn.filterfn = SFILTER_hpfFIR8_x;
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
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_modifyHPFFIR8);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Sets the ratio at 0x114 from two fixed-point values, then calls calcFIRCoeffs with 3.
/**
 * Sets a high-pass FIR node's cutoff: stores the ratio (params[0] >> 7) / (params[1] >> 8), twice cutoff over rate, at
 * +0x114 and recomputes the coefficients of the FIR state (calcFIRCoeffs, filter type 3).
 *
 * @param params  {cutoff << 8, rate << 8}
 */
void SFILTER_modifyHPFFIR8(HPFSTATE* self, int *params) {
    self->fir.cutLow = (float)(params[0] >> 7) / (float)(params[1] >> 8);
    calcFIRCoeffs(&self->fir, 3);
}
#endif
