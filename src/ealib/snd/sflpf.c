#include "common.h"
#include "eeasm.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_ft16);
#ifdef SKIP_ASM
// Converts a mixer output from floats to 16-bit samples (a filter node's process function).
// PORT: hand-written VU0 + MMI loop (ppach and trapping addi have no gcc 2.95 pattern; bgtzl with the pointer step in
// its slot; the block keeps its count/source/destination in fixed $4/$5/$6, gcc's own choice is the s-registers:
// 95.40): clamps n floats to [-32768, 32767], converts them to int and packs them to 16-bit samples, 16 per pass.
// A port replaces it with a C clamp-and-convert loop.
int SFILTER_ft16(void *pstate, int n, void *psrc, void *pdst, int requester) {
    struct FT16STATE *self = pstate;
    float *src = psrc;
    short *dst = pdst;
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
// Sets up a float-to-16-bit conversion node: process function SFILTER_ft16, no release.
void SFILTER_ft16init(FT16STATE* node) {
    node->sfn.restorefn = 0;
    node->sfn.filterfn = SFILTER_ft16;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_lpfRC);
#ifdef SKIP_ASM
// Runs a one-pole low-pass filter over frames (a filter node's process function).
int SFILTER_lpfRC(void *pstate, int n, void *psrc, void *pdst, int requester) {
    char *vself = pstate;
    float *in = psrc;
    float *out = pdst;
    LPFRCSTATE* self = (LPFRCSTATE*)vself;
    SFILTERNODE *input = self->sfn.pfnnext;
    LPFRC *lpf;
    int result;
    int i;
    if (input == 0 || (result = input->filterfn(input, n, out, in, self->sfn.requester)) > 0) {
        lpf = &self->lpf;
        for (i = 0; i < n; i++) {
            lpf->accumulator = lpf->accumulator * lpf->leakage + lpf->inverse * in[i];
            out[i] = lpf->accumulator;
        }
        result = n;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_createLPFRC);
#ifdef SKIP_ASM
// Sets up a one-pole low-pass node: process function SFILTER_lpfRC, no links, no release, state cleared.
int SFILTER_createLPFRC(LPFRCSTATE* node) {
    node->sfn.pfnnext = 0;
    node->sfn.filterfn = SFILTER_lpfRC;
    node->sfn.pfnnext2 = 0;
    node->sfn.pfnprev1 = 0;
    node->sfn.pfnprev2 = 0;
    node->sfn.clean = 0;
    node->sfn.restorefn = 0;
    node->lpf.accumulator = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_modifyLPFRC);
#ifdef SKIP_ASM
// Sets a one-pole low-pass node's coefficients from its parameters.
void SFILTER_modifyLPFRC(LPFRCSTATE* node, int *params) {
    float temp_f1;
    float temp_f2;

    temp_f1 = (2.0f * (float) params[0]) / (float) params[1];
    temp_f2 = 1.0f - temp_f1;
    node->lpf.inverse = temp_f1;
    node->lpf.leakage = temp_f2;
    node->lpf.inverse = (float) (temp_f1 * ((float) params[2] * (1.0f / 256.0f)));
    node->lpf.leakage = (float) (temp_f2 * ((float) params[2] * (1.0f / 256.0f)));
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sflpf", SFILTER_hpfFIR8);
#ifdef SKIP_ASM
// Runs the high-pass FIR filter over frames (a filter node's process function).
int SFILTER_hpfFIR8(void *pstate, int count, void *psrc, void *pdst, int requester) {
    HPFSTATE*node = pstate;
    float *src = psrc;
    float *dst = pdst;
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
// Sets up a high-pass FIR node: process function SFILTER_hpfFIR8, no links, no release, FIR state initialised by
// SNDI_fir8init.
int SFILTER_createHPFFIR8(HPFSTATE *self) {
    self->sfn.filterfn = SFILTER_hpfFIR8;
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
// Sets the ratio at 0x114 from two fixed-point values, then calls calcFIRCoeffs with 3.
void SFILTER_modifyHPFFIR8(HPFSTATE* self, int *params) {
    self->fir.cutLow = (float)(params[0] >> 7) / (float)(params[1] >> 8);
    calcFIRCoeffs(&self->fir, 3);
}
#endif
