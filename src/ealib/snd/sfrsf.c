#include "common.h"
#include "eeasm.h"
#include "ealib/sfilter.h"
#include "ealib/ealib.h"

//100%
INCLUDE_ASM("ealib/snd/sfrsf", SFILTER_clip);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct O_B328 {
    char pad0[8]; int (**f8)(); char padC[0x1A - 0xC]; unsigned char b1A; char pad1B[0x20 - 0x1B];
    short s20; char pad22[0x30 - 0x22]; short s30; char pad32[0x40 - 0x32]; short s40;
};

/**
 * Clips samples and scales them back up (a filter node's process function, set up by SFILTER_initClip).
 *
 * Pulls the input from the node feeding it (+0x08), if any, passing on a result of 0 or less. Each 16-bit sample is
 * clamped to the node's range (+0x20 .. +0x30) and multiplied by +0x40 >> 7, four at a time.
 *
 * @param clipper  the filter node
 * @param n  the number of samples (a multiple of 4)
 * @param src  the input samples
 * @param dst  the output samples
 * @return n, or the feeding node's result when it is 0 or less
 */
int SFILTER_clip(struct O_B328 *clipper, int n, short *src, short *dst) {
    int i;
    short *sp;
    short *dp;
    int framesIn;
    if (clipper->f8) {
        framesIn = (*clipper->f8)(clipper->f8, n, dst, src, clipper->b1A);
        if (framesIn <= 0) {
            return framesIn;
        }
    }
    sp = src;
    dp = dst;
    for (i = 0; i < n; i += 4) {
        int sample0, sample1, sample2, sample3; short clipped0, clipped1, clipped2, clipped3;
        sample0 = sp[0];
        if (sample0 > clipper->s30) clipped0 = clipper->s30; else if (sample0 < clipper->s20) clipped0 = clipper->s20; else clipped0 = sample0;
        sample1 = sp[1];
        if (sample1 > clipper->s30) clipped1 = clipper->s30; else if (sample1 < clipper->s20) clipped1 = clipper->s20; else clipped1 = sample1;
        sample2 = sp[2];
        if (sample2 > clipper->s30) clipped2 = clipper->s30; else if (sample2 < clipper->s20) clipped2 = clipper->s20; else clipped2 = sample2;
        sample3 = sp[3];
        if (sample3 > clipper->s30) clipped3 = clipper->s30; else if (sample3 < clipper->s20) clipped3 = clipper->s20; else clipped3 = sample3;
        dp[0] = (clipped0 * clipper->s40) >> 7;
        dp[1] = (clipped1 * clipper->s40) >> 7;
        dp[2] = (clipped2 * clipper->s40) >> 7;
        dp[3] = (clipped3 * clipper->s40) >> 7;
        sp += 4;
        dp += 4;
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfrsf", SFILTER_setClipLevel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct P { char pad[0x20]; short A[8]; short B[8]; short C[8]; };
/**
 * Sets the clipping filter's range from a level: the bounds become -(32768 - t) and 32767 - t with t = x * 32000 >> 15,
 * and the gain 0x3FDE00 / (32767 - t), so the clipped signal is brought back to full scale.
 *
 * Each value is stored eight times (+0x20, +0x30, +0x40). Called by MIX_setClipFilter.
 *
 * @param filter  the filter node
 * @param x  the level (0 to 0x8000)
 */
void SFILTER_setClipLevel(struct P* filter, int x)
{
    int clipLevel = (x * 32000) >> 15;
    int ceiling = 0x7FFF - clipLevel;
    int i;
    filter->A[0] = clipLevel - 0x8000;
    filter->B[0] = ceiling;
    filter->C[0] = 0x3FDE00 / (short)ceiling;
    for (i = 1; i < 8; i++) {
        filter->A[i] = filter->A[0];
        filter->B[i] = filter->B[0];
        filter->C[i] = filter->C[0];
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfrsf", SFILTER_initClip);
#ifdef SKIP_ASM
void SFILTER_clip_B528(void) __asm__("SFILTER_clip");

/**
 * Sets up a mixer voice's clipping filter node: its process function becomes SFILTER_clip.
 *
 * Stores SFILTER_clip in the node's first word, the slot SFILTER nodes call to process samples. MIX_setClipFilter calls it
 * on a newly allocated 80-byte node before linking it with SFILTER_add.
 *
 * @param node  the filter node
 */
void SFILTER_initClip(void (**node)(void)) {
    *node = SFILTER_clip_B528;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfrsf", SFILTER_rsfsetpitch);
#ifdef SKIP_ASM
/**
 * Sets a resampling filter's increment (+0x1C), the pitch in 16.16. Called by MIX_setpitch.
 *
 * @param node  the resampling node
 * @param value  the increment
 */
void SFILTER_rsfsetpitch(RSFSTATE* node, int value) {
    node->incr16_16 = value;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sfrsf", func_003CB540);
#ifdef SKIP_ASM
/**
 * Process function of a resampling node (EA's rsf filter): pulls input from the next node and writes @p frames samples
 * to @p pdst at the node's pitch.
 *
 * history[] holds the 4 input samples the next call starts from; centersample offsets them. At pitch 1.0
 * (incr16_16 == 0x10000) the input goes straight to pdst, after history[centersample..3] (from the second call on).
 * At other pitches it goes to psrc after history[] (or centersample zeros on the first call), and
 * pdst[k] = lerp(input) at the 16.16 position acc16_16 + k * incr16_16, 16 samples per pass; acc16_16 keeps the
 * fraction. When the input node returns 0 or less, that is the result and history[] is cleared.
 *
 * @param pstate  the node (RSFSTATE); SFILTER_rsfinit sets it up
 * @param frames  samples to write, a multiple of 16
 * @param psrc  scratch buffer
 * @param pdst  the output samples
 * @param req  the requester (unused: the node passes its own on)
 * @return frames, or the input node's result when it is 0 or less
 */
int func_003CB540(void *pstate, int frames, void *psrc, void *pdst, int req) {
    RSFSTATE *state = (RSFSTATE *)pstate;
    float *src = (float *)psrc;
    float *dst = (float *)pdst;
    float *tail;
    int got;
    int count;
    int i;

    got = frames;
    if (state->incr16_16 == 0x10000) {
        count = frames;
        if (state->firstdone == 0) {
            count += 4 - state->centersample;
        } else {
            for (i = 0; i < 4 - state->centersample; i++) {
                *dst++ = state->history[i + state->centersample];
            }
        }
        if (state->sfn.pfnnext != 0) {
            got = state->sfn.pfnnext->filterfn(state->sfn.pfnnext, count, psrc, dst, state->sfn.requester);
        }
        if (got <= 0) {
            if (state->firstdone == 0) {
                state->firstdone = 1;
            }
            state->history[0] = 0;
            state->history[1] = 0;
            state->history[2] = 0;
            state->history[3] = 0;
            return got;
        }
        if (state->firstdone == 0) {
            state->firstdone = 1;
            tail = dst + (frames - state->centersample);
        } else {
            tail = dst + (frames - 4);
        }
        state->history[0] = tail[0];
        state->history[1] = tail[1];
        state->history[2] = tail[2];
        state->history[3] = tail[3];
        return frames;
    }
    count = (state->incr16_16 * frames + state->acc16_16) >> 16;
    if (state->firstdone == 0) {
        count += 4 - state->centersample;
        for (i = 0; i < state->centersample; i++) {
            *src++ = 0;
        }
    } else {
        src[0] = state->history[0];
        src[1] = state->history[1];
        src[2] = state->history[2];
        src[3] = state->history[3];
        src += 4;
    }
    if (count > 0 && state->sfn.pfnnext != 0) {
        got = state->sfn.pfnnext->filterfn(state->sfn.pfnnext, count, pdst, src, state->sfn.requester);
        if (got <= 0) {
            if (state->firstdone == 0) {
                state->firstdone = 1;
            }
            state->history[0] = 0;
            state->history[1] = 0;
            state->history[2] = 0;
            state->history[3] = 0;
            return got;
        }
    }
    if (state->firstdone != 0) {
        src -= 4 - state->centersample;
    } else {
        state->firstdone = 1;
    }
#if EE_INLINE_ASM
    // PORT: EA's hand-written MMI / VU0 loop, 16 samples per pass. It moves its operands into $4-$7 itself, stores the
    // end position in acc16_16, and declares no "memory" clobber (gcc then reuses `frames` from its register after it).
    __asm__(
        ".set noreorder\n\t"
        "move $4, %0\n\t"
        "move $5, %1\n\t"
        "move $6, %2\n\t"
        "move $7, %3\n\t"
        "lw $10, 0x1C($4)\n\t"
        "sll $8, $10, 2\n\t"
        "pextlw $8, $8, $8\n\t"
        "pextlw $8, $8, $8\n\t"
        "sll $11, $10, 1\n\t"
        "add $12, $11, $10\n\t"
        "pextlw $9, $11, $0\n\t"
        "pextlw $14, $12, $10\n\t"
        "pextlw $9, $14, $9\n\t"
        "paddw $10, $9, $8\n\t"
        "paddw $11, $10, $8\n\t"
        "paddw $12, $11, $8\n\t"
        "psllw $8, $8, 2\n\t"
        "lw $13, 0x20($4)\n\t"
        "pextlw $13, $13, $13\n\t"
        "pextlw $13, $13, $13\n\t"
        "lui $14, 0x3780\n\t"
        "qmtc2.ni $14, $vf1\n\t"
        "sll $5, $5, 2\n\t"
        "add $5, $5, $7\n\t"
        "mtsab $0, 0x4\n\t"
        "1:\n\t"
        "paddw $14, $13, $9\n\t"
        "paddw $15, $13, $10\n\t"
        "paddw $16, $13, $11\n\t"
        "paddw $17, $13, $12\n\t"
        "paddw $13, $13, $8\n\t"
        "pinteh $18, $0, $14\n\t"
        "pinteh $19, $0, $15\n\t"
        "pinteh $20, $0, $16\n\t"
        "pinteh $21, $0, $17\n\t"
        "qmtc2.ni $18, $vf2\n\t"
        "qmtc2.ni $19, $vf3\n\t"
        "qmtc2.ni $20, $vf4\n\t"
        "qmtc2.ni $21, $vf5\n\t"
        "vitof0.xyzw $vf2, $vf2\n\t"
        "vitof0.xyzw $vf3, $vf3\n\t"
        "pextlw $18, $6, $6\n\t"
        "vitof0.xyzw $vf4, $vf4\n\t"
        "vitof0.xyzw $vf5, $vf5\n\t"
        "vmulx.xyzw $vf2, $vf2, $vf1x\n\t"
        "vmulx.xyzw $vf3, $vf3, $vf1x\n\t"
        "pextlw $18, $18, $18\n\t"
        "vmulx.xyzw $vf4, $vf4, $vf1x\n\t"
        "vmulx.xyzw $vf5, $vf5, $vf1x\n\t"
        "psrlw $14, $14, 16\n\t"
        "psrlw $15, $15, 16\n\t"
        "psrlw $16, $16, 16\n\t"
        "psrlw $17, $17, 16\n\t"
        "psllw $14, $14, 2\n\t"
        "psllw $15, $15, 2\n\t"
        "psllw $16, $16, 2\n\t"
        "psllw $17, $17, 2\n\t"
        "paddw $14, $14, $18\n\t"
        "paddw $15, $15, $18\n\t"
        "paddw $16, $16, $18\n\t"
        "paddw $17, $17, $18\n\t"
        "qfsrv $18, $0, $14\n\t"
        "lw $19, 0x0($14)\n\t"
        "lw $20, 0x4($14)\n\t"
        "qfsrv $14, $0, $18\n\t"
        "lw $21, 0x0($18)\n\t"
        "lw $22, 0x4($18)\n\t"
        "dsrl32 $18, $14, 0\n\t"
        "lw $23, 0x0($14)\n\t"
        "lw $24, 0x4($14)\n\t"
        "pextlw $19, $23, $19\n\t"
        "lw $23, 0x0($18)\n\t"
        "lw $14, 0x4($18)\n\t"
        "pextlw $20, $24, $20\n\t"
        "pextlw $21, $23, $21\n\t"
        "pextlw $22, $14, $22\n\t"
        "pextlw $19, $21, $19\n\t"
        "pextlw $20, $22, $20\n\t"
        "qmtc2.ni $19, $vf6\n\t"
        "qmtc2.ni $20, $vf10\n\t"
        "qfsrv $18, $0, $15\n\t"
        "lw $19, 0x0($15)\n\t"
        "lw $20, 0x4($15)\n\t"
        "qfsrv $15, $0, $18\n\t"
        "lw $21, 0x0($18)\n\t"
        "lw $22, 0x4($18)\n\t"
        "dsrl32 $18, $15, 0\n\t"
        "lw $23, 0x0($15)\n\t"
        "lw $24, 0x4($15)\n\t"
        "pextlw $19, $23, $19\n\t"
        "lw $23, 0x0($18)\n\t"
        "lw $14, 0x4($18)\n\t"
        "pextlw $20, $24, $20\n\t"
        "pextlw $21, $23, $21\n\t"
        "pextlw $22, $14, $22\n\t"
        "pextlw $19, $21, $19\n\t"
        "pextlw $20, $22, $20\n\t"
        "qmtc2.ni $19, $vf7\n\t"
        "qmtc2.ni $20, $vf11\n\t"
        "qfsrv $18, $0, $16\n\t"
        "lw $19, 0x0($16)\n\t"
        "lw $20, 0x4($16)\n\t"
        "qfsrv $16, $0, $18\n\t"
        "lw $21, 0x0($18)\n\t"
        "lw $22, 0x4($18)\n\t"
        "dsrl32 $18, $16, 0\n\t"
        "lw $23, 0x0($16)\n\t"
        "lw $24, 0x4($16)\n\t"
        "pextlw $19, $23, $19\n\t"
        "lw $23, 0x0($18)\n\t"
        "lw $14, 0x4($18)\n\t"
        "pextlw $20, $24, $20\n\t"
        "pextlw $21, $23, $21\n\t"
        "pextlw $22, $14, $22\n\t"
        "pextlw $19, $21, $19\n\t"
        "pextlw $20, $22, $20\n\t"
        "qmtc2.ni $19, $vf8\n\t"
        "qmtc2.ni $20, $vf12\n\t"
        "qfsrv $18, $0, $17\n\t"
        "lw $19, 0x0($17)\n\t"
        "lw $20, 0x4($17)\n\t"
        "qfsrv $17, $0, $18\n\t"
        "lw $21, 0x0($18)\n\t"
        "lw $22, 0x4($18)\n\t"
        "dsrl32 $18, $17, 0\n\t"
        "lw $23, 0x0($17)\n\t"
        "lw $24, 0x4($17)\n\t"
        "pextlw $19, $23, $19\n\t"
        "lw $23, 0x0($18)\n\t"
        "lw $14, 0x4($18)\n\t"
        "pextlw $20, $24, $20\n\t"
        "pextlw $21, $23, $21\n\t"
        "pextlw $22, $14, $22\n\t"
        "pextlw $19, $21, $19\n\t"
        "pextlw $20, $22, $20\n\t"
        "qmtc2.ni $19, $vf9\n\t"
        "qmtc2.ni $20, $vf13\n\t"
        "addi $7, $7, 0x40\n\t"
        "vsub.xyzw $vf10, $vf10, $vf6\n\t"
        "vsub.xyzw $vf11, $vf11, $vf7\n\t"
        "vsub.xyzw $vf12, $vf12, $vf8\n\t"
        "vsub.xyzw $vf13, $vf13, $vf9\n\t"
        "vmul.xyzw $vf10, $vf10, $vf2\n\t"
        "vmul.xyzw $vf11, $vf11, $vf3\n\t"
        "vmul.xyzw $vf12, $vf12, $vf4\n\t"
        "vmul.xyzw $vf13, $vf13, $vf5\n\t"
        "vadd.xyzw $vf10, $vf10, $vf6\n\t"
        "vadd.xyzw $vf11, $vf11, $vf7\n\t"
        "vadd.xyzw $vf12, $vf12, $vf8\n\t"
        "vadd.xyzw $vf13, $vf13, $vf9\n\t"
        "sqc2 $vf10, -0x40($7)\n\t"
        "sqc2 $vf11, -0x30($7)\n\t"
        "sqc2 $vf12, -0x20($7)\n\t"
        "bne $5, $7, 1b\n\t"
        "sqc2 $vf13, -0x10($7)\n\t"
        "sw $13, 0x20($4)\n\t"
        ".set reorder\n"
        :
        : "r"(state), "r"(frames), "r"(src), "r"(dst)
        : "$4", "$5", "$6", "$7", "$8", "$9", "$10", "$11", "$12", "$13", "$14",
          "$15", "$16", "$17", "$18", "$19", "$20", "$21", "$22", "$23", "$24");
#else
    {
        unsigned int incr = state->incr16_16;
        unsigned int acc = state->acc16_16;
        float *end = dst + frames;
        do {
            for (i = 0; i < 16; i++) {
                unsigned int pos = acc + (unsigned int)i * incr;
                const float *sample = src + (pos >> 16);
                float frac = (float)(int)(pos & 0xFFFFu) * (1.0f / 65536.0f);
                float diff = sample[1] - sample[0];
                float step = diff * frac;
                dst[i] = step + sample[0];
            }
            acc += 16u * incr;
            dst += 16;
        } while (dst != end);
        state->acc16_16 = acc;
    }
#endif /* EE_INLINE_ASM */
    tail = src + ((int)(state->acc16_16 >> 16) - state->centersample);
    state->history[0] = tail[0];
    state->history[1] = tail[1];
    state->history[2] = tail[2];
    state->history[3] = tail[3];
    state->acc16_16 &= 0xFFFF;
    return frames;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sfrsf", SFILTER_rsfinit);
#ifdef SKIP_ASM
extern int f_BB28_vt(void *, int, void *, void *, int) __asm__("func_003CB540");

/**
 * Sets up a resampling filter node: process function func_003CB540, no release, position (acc16_16), firstdone,
 * centersample and history cleared.
 *
 * Called by MIX_setpitch (which passes byte D_0050AA62 and the quality flag; neither is stored here).
 */
void SFILTER_rsfinit(RSFSTATE *self) {
    int i;
    self->sfn.restorefn = 0;
    self->acc16_16 = 0;
    self->sfn.filterfn = f_BB28_vt;
    self->firstdone = 0;
    self->centersample = 0;
    for (i = 3; i >= 0; i--)
        self->history[i] = 0;
}
#endif
