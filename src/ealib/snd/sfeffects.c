#include "common.h"
#include "eeasm.h"
#include "ealib/mtdecf.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/refpack.h"

#define PI 3.1415927f

// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_lpfFIR8);
#ifdef SKIP_ASM
// Filter-graph callback of the low-pass FIR node: pulls count frames from its input node and low-passes them. Quirk:
// unlike SFILTER_bpfFIR8 and SFILTER_hpfFIR8 it filters and returns the full count even when the input produced fewer
// frames (but more than 0).
int SFILTER_lpfFIR8(void *pstate, int count, void *psrc, void *pdst, int requester) {
    LPFSTATE*node = pstate;
    float *src = psrc;
    float *dst = pdst;
    SFILTERNODE *input = node->sfn.pfnnext;
    int result;
    if (input == 0 || (result = input->filterfn(input, count, dst, src, node->sfn.requester), result > 0)) {
        SNDI_fir8(&node->fir, count, src, dst);
        result = count;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createLPFFIR8);
#ifdef SKIP_ASM
// Initialises a low-pass FIR filter node: installs SFILTER_lpfFIR8 as its filter function and resets it.
int SFILTER_createLPFFIR8(LPFSTATE *self) {
    self->sfn.filterfn = SFILTER_lpfFIR8;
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
// Sets a low-pass FIR node's cutoff from fixed-point parameters and recomputes its coefficients.
void SFILTER_modifyLPFFIR8(LPFSTATE* self, int *params) {
    self->fir.cutHigh = ((float)(params[0] >> 8) * 2.0f) / (float)(params[1] >> 8);
    calcFIRCoeffs(&self->fir, 2);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_bpfFIR8);
#ifdef SKIP_ASM
// Identical copy of SFILTER_hpfFIR8.

// Filter-graph callback of the band-pass FIR node: pulls up to count frames from its input node and filters them.
int SFILTER_bpfFIR8(void *pstate, int count, void *psrc, void *pdst, int requester) {
    BPFSTATE*node = pstate;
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
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createBPFFIR8);
#ifdef SKIP_ASM
// Initialises a band-pass FIR filter node: installs SFILTER_bpfFIR8 as its filter function and resets it.
int SFILTER_createBPFFIR8(BPFSTATE *self) {
    self->sfn.filterfn = SFILTER_bpfFIR8;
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
// Sets a band-pass FIR node's two cutoffs from fixed-point parameters and recomputes its coefficients.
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
// Filter-graph callback of the gain node: pulls n frames from its input node and scales them by the node's gain.
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4/$6/$7 and the scale through $2 itself): dst[k] = src[k] * self->f1C over n floats, 16 per pass. A port replaces it
// with the C loop.
int SFILTER_amplf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    struct AMPLFSTATE *self = pstate;
    float *src = psrc;
    float *dst = pdst;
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
// Initialises a gain filter node: installs SFILTER_amplf as its filter function, clears the links and the gain.
int SFILTER_createAMPLF(AMPLFSTATE* node) {
    node->sfn.pfnnext = 0;
    node->sfn.filterfn = SFILTER_amplf;
    node->sfn.pfnnext2 = 0;
    node->sfn.pfnprev1 = 0;
    node->sfn.pfnprev2 = 0;
    node->sfn.clean = 0;
    node->sfn.restorefn = 0;
    node->gain = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_modifyAMPLF);
#ifdef SKIP_ASM
// Sets a gain filter node's gain to params[0] / 256.
void SFILTER_modifyAMPLF(AMPLFSTATE* node, int *params) {
    node->gain = (float)*params * (1.0f / 256.0f);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_mixer);
#ifdef SKIP_ASM
// Filter-graph callback of the mixer node: sums its two input nodes into dstBuf.
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4/$5/$6 itself): a3[k] += self->f1C[k] over n floats, 16 per pass. A port replaces it with the C loop.
int SFILTER_mixer(void *pstate, int n, void *psrc, void *pdst, int requester) {
    struct MIXERSTATE *self = pstate;
    int inputResult;
    if (self->tempbufframes < n) {
        if (self->ptempbuf) SNDMEMI_free(self->ptempbuf);
        self->tempbufframes = n;
        self->ptempbuf = SNDMEMI_alloc(n << 2);
    }
    inputResult = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, n, psrc, pdst, 1);
    if (inputResult <= 0) return inputResult;
    inputResult = self->sfn.pfnnext2->filterfn(self->sfn.pfnnext2, n, psrc, self->ptempbuf, 2);
    if (inputResult <= 0) return inputResult;
    {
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
                : : "r"(n), "r"(self->ptempbuf), "r"(pdst)
                : "$4", "$5", "$6", "memory");
#else
            const float *scratch = self->ptempbuf;
            const float *end = scratch + n;
            float *out = pdst;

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
// Frees a mixer node's scratch buffer with SNDMEMI_free, if it has one.
void SFILTER_mixerrestore(void *pstate) {
    MIXERSTATE *node = pstate;
    float *buffer;

    buffer = node->ptempbuf;
    if (buffer != 0) {
        SNDMEMI_free(buffer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createMIX);
#ifdef SKIP_ASM
// Initialises a mixer filter node: installs SFILTER_mixer as its filter and SFILTER_mixerrestore as its restore
// function.
int SFILTER_createMIX(MIXERSTATE* node) {
    node->sfn.restorefn = SFILTER_mixerrestore;
    node->sfn.filterfn = SFILTER_mixer;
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
// Runs a two-pole resonator over n float samples, or copies them through when its parameters are out of range.
void SFILTER_runResonator(void *sv, int n, float *in, float *out) {
    struct RESONSTATE *resonState = (struct RESONSTATE *)sv;
    int sampleRate = resonState->samplerate;
    float t, radius, scaledIn, sample;
    if (resonState->bw < (2.0f * (float)sampleRate) / PI && (t = resonState->resonfreq, t > 0.0f)
        && t < (float)(sampleRate >> 1)) {
        if (n > 0) {
            do {
                radius = resonState->r;
                n -= 1;
                scaledIn = resonState->a0 * (*in + 1e-20f);
                in += 1;
                *out = (scaledIn + (2.0f * radius * resonState->costheta * resonState->ynminus1))
                       - (radius * radius * resonState->ynminus2);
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
// Filter-graph callback of the resonator node: pulls up to count frames from its input node and resonates them.
int SFILTER_reson(void *pstate, int count, void *psrc, void *pdst, int requester) {
    RESONSTATE*node = pstate;
    float *srcBuf = psrc;
    float *dstBuf = pdst;
    SFILTERNODE *input;
    int n;
    input = node->sfn.pfnnext;
    if (input != 0) {
        n = input->filterfn(input, count, dstBuf, srcBuf, node->sfn.requester);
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
// Initialises a resonator filter node: installs SFILTER_reson as its filter function and clears its history.
int SFILTER_createRESON(RESONSTATE* effect) {
    effect->sfn.pfnnext = 0;
    effect->sfn.filterfn = SFILTER_reson;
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
// Configures a resonator filter node from fixed-point parameters: centre frequency, sample rate, bandwidth and gain.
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
    fd = fd * (1.0f / 256.0f);
    effect->bw = fc;
    radius = 1.0f - (fc * PI) / fb;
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
// Filter-graph callback of the splitter node: feeds one input to two consumers, pulling it once and replaying a copy.
int SFILTER_splitter(void *pstate, int n, void *psrc, void *pdst, int requester) {
    SPLITSTATE *self = pstate;
    int bytes, result;
    void *oldBuf;

    if (self->mustempty != 0) {
        self->mustempty = 0;
        self->isempty = 1;
    }
    bytes = n * 4;
    if (self->sizebuf < n) {
        oldBuf = self->pdatabuf;
        if (oldBuf != 0) {
            SNDMEMI_free(oldBuf);
        }
        self->pdatabuf = SNDMEMI_alloc(bytes);
        self->sizebuf = n;
    }
    if (self->isempty != 0) {
        SFILTERNODE *input = self->sfn.pfnnext;
        result = input->filterfn(input, n, pdst, psrc, 1);
        if (result <= 0) {
            return result;
        }
        Util_MemCpy(pdst, psrc, bytes);
        Util_MemCpy(self->pdatabuf, psrc, bytes);
        self->isempty = 0;
    } else {
        Util_MemCpy(pdst, self->pdatabuf, bytes);
        self->mustempty = 1;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_splitrestore);
#ifdef SKIP_ASM
// Frees a splitter node's copy buffer with SNDMEMI_free, if it has one.
void SFILTER_splitrestore(void *pstate) {
    SPLITSTATE *effect = pstate;
    void *buffer;

    buffer = effect->pdatabuf;
    if (buffer != 0) {
        SNDMEMI_free(buffer);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createSPLIT);
#ifdef SKIP_ASM
// Initialises a splitter filter node: installs SFILTER_splitter as its filter and SFILTER_splitrestore as its restore
// function.
int SFILTER_createSPLIT(SPLITSTATE *self) {
    self->isempty = 1;
    self->sfn.restorefn = SFILTER_splitrestore;
    self->sfn.filterfn = SFILTER_splitter;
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
// Filter-graph callback of the source node: copies n floats from its data pointer to dst and advances it.
int SFILTER_src(void *pstate, int n, void *psrc, void *dst, int requester) {
    SRCSTATE *self = pstate;
    Util_MemCpy(dst, self->pdata, n * 4);
    self->pdata += n;
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_initSOURCE);
#ifdef SKIP_ASM
// Points a source filter node at its sample data and installs SFILTER_src as its filter function.
void SFILTER_initSOURCE(SRCSTATE* effect, float *buffer) {
    effect->pdata = buffer;
    effect->sfn.restorefn = 0;
    effect->sfn.filterfn = SFILTER_src;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfeffects", SFILTER_createSOURCE);
#ifdef SKIP_ASM
// Resets a source filter node: clears its links (sfn.pfnnext .. pfnprev2), the clean flag (sfn.clean) and the data
// pointer (pdata).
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
// Filter-graph callback of the echo node: pulls frames from its input and runs them through a feedback delay line.
// PORT: hand-written VU0 loop (trapping add/addi have no gcc 2.95 pattern; the block moves its operands into fixed
// $4..$8 itself): per chunk, a delay-line step d' = d * f.x + in, out = d' * f.y + d with f = self->f30, d' written
// back to the delay line at self->f1C + pos and out to dst, 16 floats per pass. A port replaces it with the C loop.
int SFILTER_echo(void *pstate, int n, void *psrc, void *pdst, int requester) {
    struct ECHOSTATE *self = pstate;
    float *srcBuf = psrc;
    float *dstBuf = pdst;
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
            // PORT: PS2-only VU0 hand-written loop (blend two 4x4 float blocks with a 2-term factor); one inline asm
            // block.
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
                : : "r"(chunk), "r"(&self->fblevels), "r"(self->pdelaybuf + pos), "r"(src), "r"(dst)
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
// Frees an echo node's delay line: SNDMEMI_free on the allocation, then clears it and the aligned pointer.
void SFILTER_echorestore(void *pstate) {
    ECHOSTATE *effect = pstate;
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
// Initialises an echo filter node: installs SFILTER_echo as its filter and SFILTER_echorestore as its restore
// function.
int SFILTER_createECHO(ECHOSTATE* effect) {
    effect->sfn.restorefn = SFILTER_echorestore;
    effect->sfn.filterfn = SFILTER_echo;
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
// Gives the echo its delay and feedback, and a cleared delay line.
void SFILTER_modifyECHO(ECHOSTATE* effect, int *params) {
    float feedback;
    int gain;
    int bytes;
    int rate;
    int delayMs;
    int samples;
    char *buffer;
    float *aligned;

    gain = params[0] >> 1;
    rate = params[1] >> 8;
    delayMs = params[2] >> 8;
    SFILTER_echorestore(effect);
    feedback = (float)gain * (1.0f / 127.0f);
    effect->fblevels = feedback;
    effect->fbneglevels = -feedback;
    samples = SNDI_findmult16(rate, delayMs);
    bytes = samples * 4;
    effect->bufsamples = samples;
    buffer = SNDMEMI_alloc(bytes + 0x10);
    effect->punaligneddelaybuf = (float *)buffer;
    aligned = (float *)(((unsigned int)(buffer + 0xF) >> 4) * 0x10);
    effect->pdelaybuf = aligned;
    memset(aligned, 0, bytes);
    effect->sampleindex = 0;
}
#endif
