#include "common.h"
#include "eeasm.h"
#include "ealib/eaxadecf.h"
#include "ealib/mtdecf.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/mix.h"
#include "ealib/pathlib.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpack16);
#ifdef SKIP_ASM
// Tells the mixer how to play 16-bit samples: once, in a loop, and from a packet player.
void MIXI_initunpack16(void) {
    sndmix.filterunpackinit[0][0] = SFILTER_unpackfinit;
    sndmix.filterunpacksize[0][0] = sizeof(UNPACKFSTATE);
    sndmix.filterunpackinit[0][1] = SFILTER_unpacklfinit;
    sndmix.filterunpacksize[0][1] = sizeof(UNPACKLFSTATE);
    sndmix.filterunpackinit[0][2] = SFILTER_unpackpfinit;
    sndmix.filterunpacksize[0][2] = sizeof(UNPACKPFSTATE);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpackxa);
#ifdef SKIP_ASM
// The same for EA-XA.
void MIXI_initunpackxa(void) {
    sndmix.filterunpackinit[1][0] = SFILTER_unpackxafinit;
    sndmix.filterunpacksize[1][0] = sizeof(UNPACKXAFSTATE);
    sndmix.filterunpacksize[1][1] = sizeof(UNPACKXALFSTATE);
    sndmix.filterunpackinit[1][1] = SFILTER_unpackxalfinit;
    sndmix.filterunpackinit[1][2] = SFILTER_unpackxapfinit;
    sndmix.filterunpacksize[1][2] = sizeof(UNPACKXAPFSTATE);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_initunpackmt);
#ifdef SKIP_ASM
// The same for the two MicroTalk formats.
void MIXI_initunpackmt(void) {
    sndmix.filterunpackinit[2][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[2][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[2][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[2][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.filterunpackinit[2][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[2][1] = sizeof(UNPACKMTLFSTATE);
    sndmix.filterunpackinit[3][0] = SFILTER_unpackmtfinit;
    sndmix.filterunpacksize[3][0] = sizeof(UNPACKMTFSTATE);
    sndmix.filterunpackinit[3][2] = SFILTER_unpackmtpfinit;
    sndmix.filterunpacksize[3][2] = sizeof(UNPACKMTPFSTATE);
    sndmix.filterunpackinit[3][1] = SFILTER_unpackmtlfinit;
    sndmix.filterunpacksize[3][1] = sizeof(UNPACKMTLFSTATE);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframemtf);
#ifdef SKIP_ASM
int SFILTER_unpackgetframemtf(void *pstate) {
    return ((UNPACKMTFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtf);
#ifdef SKIP_ASM
// Decodes frames of a one-shot MicroTalk sample into a float buffer (a filter node's process function).
int SFILTER_unpackmtf(void *pstate, int count, void *psrc, void *pdst, int requester) {
    UNPACKMTFSTATE *node = pstate;
    float *buffer = pdst;
    float *cursor;
    int decoded;

    cursor = buffer;
    if (node->curframe >= node->totalframes) {
        return -1;
    }
    decoded = CMTBLKDecf_Decode(node->pDecoder, &cursor, count);
    node->curframe = node->curframe + decoded;
    cursor = cursor + decoded;
    if (decoded < count) {
        memset(cursor, 0, (count -= decoded) * 4);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtfrestore);
#ifdef SKIP_ASM
void SFILTER_unpackmtfrestore(void *pstate) {
    CMTBLKDecf *decoder = ((UNPACKMTFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtfinit);
#ifdef SKIP_ASM
// Sets up a one-shot MicroTalk decoder node (a filter factory).
void SFILTER_unpackmtfinit(void *pstate, UNPACKINITPARAMS *cfg) {
    UNPACKMTFSTATE *self = pstate;
    MTFSTATE newState;
    MTFSTATE curState;
    self->sfn.filterfn = SFILTER_unpackmtf;
    self->totalframes = cfg->totalframes;
    self->curframe = 0;
    self->platformver = cfg->platformver;
    cfg->unpackgetframe = SFILTER_unpackgetframemtf;
    self->sfn.restorefn = SFILTER_unpackmtfrestore;
    self->pDecoder = CMTBLKDecf_CMTBLKDecf(CMTBLKDecf_operator_new(sizeof(CMTBLKDecf)));
    curState = CMTBLKDecf_GetState(self->pDecoder);
    newState = curState;
    newState.doWholeInit = 1;
    CMTBLKDecf_SetState(self->pDecoder, &newState, 0);
    if (self->platformver < 3) {
        CMTBLKDecf_SetCodecVersion(self->pDecoder, 0);
    } else {
        CMTBLKDecf_SetCodecVersion(self->pDecoder, 1);
    }
    CMTBLKDecf_Feed(self->pDecoder, cfg->psample, self->totalframes * 4, self->totalframes);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframemtlf);
#ifdef SKIP_ASM
int SFILTER_unpackgetframemtlf(void *pstate) {
    return ((UNPACKMTLFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlf);
#ifdef SKIP_ASM
// Decodes frames of a looped MicroTalk sample into a float buffer (a filter node's process function). Never ends on
// its own.
int SFILTER_unpackmtlf(void *pstate, int count, void *psrc, void *pdst, int requester) {
    UNPACKMTLFSTATE *node = pstate;
    float *buffer = pdst;
    MTFSTATE state;
    float *cursor;
    int n, loopLength;

    cursor = buffer;
    if (count > 0) {
        do {
            n = CMTBLKDecf_Decode(node->pDecoder, &cursor, count);
            count -= n;
            cursor += n;
            node->curframe = node->curframe + n;
            if (n < count) {
                node->curframe = node->loopstart;
                state.bufframes = 0;
                state.shiftreg = 0;
                state.doWholeInit = 1;
                CMTBLKDecf_SetState(node->pDecoder, &state, 0);
                loopLength = (node->loopend - node->loopstart) + 1;
                CMTBLKDecf_Feed(node->pDecoder, node->ploop, loopLength * 4, loopLength);
            }
        } while (count > 0);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlfrestore);
#ifdef SKIP_ASM
void SFILTER_unpackmtlfrestore(void *pstate) {
    CMTBLKDecf *decoder = ((UNPACKMTLFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtlfinit);
#ifdef SKIP_ASM
// Sets up a looped MicroTalk decoder node (a filter factory).
void SFILTER_unpackmtlfinit(void *pstate, UNPACKINITPARAMS *cfg) {
    UNPACKMTLFSTATE *self = pstate;
    MTFSTATE newState;
    MTFSTATE curState;
    self->sfn.filterfn = SFILTER_unpackmtlf;
    self->sfn.restorefn = SFILTER_unpackmtlfrestore;
    self->ploop = cfg->ploopstart;
    self->curframe = 0;
    self->loopstart = cfg->sustainstart;
    self->loopend = cfg->sustainend;
    self->pDecoder = CMTBLKDecf_CMTBLKDecf(CMTBLKDecf_operator_new(sizeof(CMTBLKDecf)));
    curState = CMTBLKDecf_GetState(self->pDecoder);
    newState = curState;
    newState.doWholeInit = 1;
    CMTBLKDecf_SetState(self->pDecoder, &newState, 0);
    CMTBLKDecf_Feed(self->pDecoder, cfg->psample, self->loopstart * 4, self->loopstart);
    cfg->unpackgetframe = SFILTER_unpackgetframemtlf;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpf);
#ifdef SKIP_ASM
// Decodes MicroTalk audio fed from a packet player into a float buffer (a filter node's process function).
int SFILTER_unpackmtpf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    UNPACKMTPFSTATE *self = pstate;
    char *buf = pdst;
    MTFSTATE newState;
    MTFSTATE curState;
    int last;
    int total;
    int got;

    total = 0;
    if (self->prevframesunpacked != 0) {
        SNDPKTPLAYI_freeframes(self->packetinstancehandle, self->samplechan, self->prevframesunpacked);
        self->prevframesunpacked = 0;
    }
    while (n > 0) {
        got = CMTBLKDecf_Decode(self->pDecoder, (float **)&buf, n);
        self->curframe += got;
        total += got;
        buf += got * 4;
        self->prevframesunpacked += got;
        if (got < n) {
            n -= got;
            self->psample = (unsigned char *)SNDPKTPLAYI_get(self->packetinstancehandle, self->samplechan,
                                                            &self->totalframes, &last);
            if (self->psample != 0) {
                self->curframe = 0;
                if (self->platformver < 3) {
                    if (last == 0) {
                        curState = CMTBLKDecf_GetState(self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 1;
                        CMTBLKDecf_SetState(self->pDecoder, &newState, 0);
                    } else {
                        curState = CMTBLKDecf_GetState(self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 0;
                        CMTBLKDecf_SetState(self->pDecoder, &newState, 0);
                    }
                    CMTBLKDecf_SetCodecVersion(self->pDecoder, 0);
                } else {
                    if (last == 0) {
                        curState = CMTBLKDecf_GetState(self->pDecoder);
                        newState = curState;
                        newState.bufframes = 0;
                        newState.doWholeInit = 1;
                    } else {
                        curState = CMTBLKDecf_GetState(self->pDecoder);
                        newState = curState;
                        newState.doWholeInit = 0;
                    }
                    CMTBLKDecf_SetState(self->pDecoder, &newState, 0);
                    CMTBLKDecf_SetCodecVersion(self->pDecoder, 1);
                }
                CMTBLKDecf_Feed(self->pDecoder, self->psample + 1, self->totalframes * 4, self->totalframes);
            } else {
                if (n > 0 && self->prevframesunpacked != 0) {
                    memset(buf, 0, n * 4);
                }
                self->totalframes = 0;
                n = 0;
            }
        } else {
            n -= got;
        }
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpfrestore);
#ifdef SKIP_ASM
void SFILTER_unpackmtpfrestore(void *pstate) {
    CMTBLKDecf *decoder = ((UNPACKMTPFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CMTBLKDecf_operator_delete(decoder);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackmtpfinit);
#ifdef SKIP_ASM
// Sets up a packet-fed MicroTalk decoder node (a filter factory).
void SFILTER_unpackmtpfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKMTPFSTATE *node = pstate;
    node->sfn.filterfn = SFILTER_unpackmtpf;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    node->samplechan = SNDDRV_getsamplechan(source->voice);
    node->psample = 0;
    node->curframe = 0;
    node->platformver = source->platformver;
    node->totalframes = source->totalframes;
    node->sfn.restorefn = SFILTER_unpackmtpfrestore;
    node->pDecoder = CMTBLKDecf_CMTBLKDecf(CMTBLKDecf_operator_new(sizeof(CMTBLKDecf)));
    node->prevframesunpacked = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackfgetframe);
#ifdef SKIP_ASM
int SFILTER_unpackfgetframe(void *pstate) {
    return ((UNPACKFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackf);
#ifdef SKIP_ASM
// Converts frames of a one-shot 16-bit PCM sample to floats (a filter node's process function).
int SFILTER_unpackf(void *pstate, int frames, void *psrc, void *pdst, int requester) {
    unsigned int n = frames;
    UNPACKFSTATE *reader = pstate;
    float *buf = pdst;
    unsigned int pos = reader->curframe;
    unsigned int cap = reader->totalframes;
    if (pos >= cap) return -1;
    reader->curframe = pos + n;
    // ORIGINAL-PTR: sample data: psample is a byte pointer read as 16-bit samples when bits16 is set
    if (pos + n < cap) {
        if (reader->bits16) {
            MIXI_convert16ToFloat(n, (short *)reader->psample + pos, buf);
        }
    } else {
        unsigned int first = cap - pos;
        if (reader->bits16) {
            MIXI_convert16ToFloat(first, (short *)reader->psample + pos, buf);
        }
        memset(buf + first, 0, (n - first) * 4);
    }
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackfinit);
#ifdef SKIP_ASM
// Sets up a one-shot 16-bit PCM decoder node (a filter factory).
void SFILTER_unpackfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKFSTATE *node = pstate;
    char *samples;
    node->sfn.filterfn = SFILTER_unpackf;
    samples = source->psample;
    node->curframe = 0;
    node->psample = samples;
    node->totalframes = source->totalframes;
    node->bits16 = source->bits16;
    source->unpackgetframe = SFILTER_unpackfgetframe;
    node->sfn.restorefn = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklfgetframe);
#ifdef SKIP_ASM
int SFILTER_unpacklfgetframe(void *pstate) {
    return ((UNPACKLFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklf);
#ifdef SKIP_ASM
// Converts frames of a looped 16-bit PCM sample to floats (a filter node's process function). Never ends on its own.
int SFILTER_unpacklf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    UNPACKLFSTATE *self = pstate;
    float *dst = pdst;
    int runLength;
    while (n > 0) {
        runLength = self->sustainend - self->curframe + 1;
        if (n < runLength)
            runLength = n;
        // ORIGINAL-PTR: sample data: psample is a byte pointer read as 16-bit samples when bits16 is set
        if (self->bits16 != 0)
            MIXI_convert16ToFloat(runLength, (short *)self->psample + self->curframe, dst);
        dst += runLength;
        self->curframe = self->curframe + runLength;
        n -= runLength;
        if (self->sustainend < self->curframe)
            self->curframe = self->sustainstart;
    }
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpacklfinit);
#ifdef SKIP_ASM
// Sets up a looped 16-bit PCM decoder node (a filter factory).
void SFILTER_unpacklfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKLFSTATE *node = pstate;
    node->sfn.filterfn = SFILTER_unpacklf;
    node->psample = source->psample;
    node->curframe = 0;
    node->sustainstart = source->sustainstart;
    node->sustainend = source->sustainend;
    node->bits16 = source->bits16;
    source->unpackgetframe = SFILTER_unpacklfgetframe;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackpf);
#ifdef SKIP_ASM
// Converts 16-bit PCM audio fed from a packet player to floats (a filter node's process function).
int SFILTER_unpackpf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    UNPACKPFSTATE *node = pstate;
    float *buf = pdst;
    int blockLen, last;
    int runLength;
    if (node->prevframesunpacked != 0) {
        SNDPKTPLAYI_freeframes(node->packetinstancehandle, node->samplechan, node->prevframesunpacked);
        node->prevframesunpacked = 0;
    }
    while (n > 0) {
        if (node->curframe >= node->totalframes) {
            node->psample = (signed char*)SNDPKTPLAYI_get(
                    node->packetinstancehandle, node->samplechan, &blockLen, &last);
            if (node->psample == 0) {
                if (node->prevframesunpacked != 0) {
                    memset(buf, 0, n * 4);
                }
                return node->prevframesunpacked;
            }
            node->curframe = 0;
            node->totalframes = blockLen;
        }
        runLength = node->totalframes - node->curframe;
        if (n < runLength) runLength = n;
        if (node->bits16 != 0) {
            MIXI_convert16ToFloat(runLength, (short *)node->psample + node->curframe, buf);
        }
        buf += runLength;
        n -= runLength;
        node->curframe += runLength;
        node->prevframesunpacked += runLength;
    }
    return node->prevframesunpacked;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackpfinit);
#ifdef SKIP_ASM
// Sets up a packet-fed 16-bit PCM decoder node (a filter factory).
void SFILTER_unpackpfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKPFSTATE *node = pstate;
    node->sfn.filterfn = SFILTER_unpackpf;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    node->samplechan = SNDDRV_getsamplechan(source->voice);
    node->totalframes = -1;
    node->psample = 0;
    node->curframe = 0;
    node->bits16 = source->bits16;
    node->prevframesunpacked = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_convert16ToFloatUnaligned);
#ifdef SKIP_ASM
// Converts 16-bit samples to floats without alignment requirements (the scalar fallback of MIXI_convert16ToFloat).
void MIXI_convert16ToFloatUnaligned(int n, short *src, float *dst) {
    float *out = dst;
    int remainder = n & 3;
    float *end = out + n;
    short *in = src;
    if (remainder != 0) {
        int count = remainder;
        do {
            *out++ = (float)*in++;
        } while (--count != 0);
    }
    if (n >= 4) {
        // PORT: PS2-only hand-written inner loop (4 int16 -> float per iteration), one inline asm block.
#if EE_INLINE_ASM
        __asm__ volatile(
            ".set noreorder\n\t"
            "move $4, %0\n\t"
            "move $5, %1\n\t"
            "move $6, %2\n"
            "1:\n\t"
            "lh $8, 0x0($4)\n\t"
            "lh $9, 0x2($4)\n\t"
            "lh $10, 0x4($4)\n\t"
            "lh $11, 0x6($4)\n\t"
            "mtc1 $8, $f0\n\t"
            "mtc1 $9, $f1\n\t"
            "mtc1 $10, $f2\n\t"
            "mtc1 $11, $f3\n\t"
            "addi $5, $5, 0x10\n\t"
            "cvt.s.w $f0, $f0\n\t"
            "cvt.s.w $f1, $f1\n\t"
            "cvt.s.w $f2, $f2\n\t"
            "cvt.s.w $f3, $f3\n\t"
            "swc1 $f0, -0x10($5)\n\t"
            "swc1 $f1, -0xC($5)\n\t"
            "swc1 $f2, -0x8($5)\n\t"
            "swc1 $f3, -0x4($5)\n\t"
            "bne $5, $6, 1b\n\t"
            "addi $4, $4, 0x8\n\t"
            ".set reorder\n"
            : : "r"(in), "r"(out), "r"(end)
            : "$4", "$5", "$6", "$8", "$9", "$10", "$11", "$f0", "$f1", "$f2", "$f3", "memory");
#else
        do {
            *out++ = (float)*in++;
        } while (out != end);
#endif /* EE_INLINE_ASM */
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", MIXI_convert16ToFloat);
#ifdef SKIP_ASM
// Converts 16-bit samples to floats.
// PORT: hand-written MMI/VU0 loop converting 16 int16 samples to floats per pass (ld + pextlh/psraw sign extension,
// qmtc2.ni/vitof0, sqc2; fixed $4-$6/$8-$11 with hand-interleaved pointer steps and a bgtzl loop: MMI has no gcc 2.95
// pattern); the C around it (alignment checks, the MIXI_convert16ToFloatUnaligned scalar fallback) is the compiler's.
// A port replaces the asm with `for (i = 0; i < n; i++) dst[i] = (float)src[i];`.
void MIXI_convert16ToFloat(int n, short *src, float *dst) {
    int rem;
    if (((int)src & 7) != 0 || ((int)dst & 0xF) != 0) {
        MIXI_convert16ToFloatUnaligned(n, src, dst);
        return;
    }
    rem = n & 0xF;
    if (rem != 0) {
        n &= 0x7FF0;
        MIXI_convert16ToFloatUnaligned(rem, src + n, dst + n);
        if (n <= 0) return;
    }
    /* PORT: the hand-written conversion loop (see above); n > 0 and a multiple of 16 here. */
#if EE_INLINE_ASM
    __asm__ volatile(
        ".set noreorder\n\t"
        "move $4, %0\n\t"
        "move $5, %1\n\t"
        "move $6, %2\n"
        "1:\n\t"
        "ld $8, 0x0($5)\n\t"
        "ld $9, 0x8($5)\n\t"
        "ld $10, 0x10($5)\n\t"
        "ld $11, 0x18($5)\n\t"
        "pextlh $8, $8, $0\n\t"
        "pextlh $9, $9, $0\n\t"
        "pextlh $10, $10, $0\n\t"
        "pextlh $11, $11, $0\n\t"
        "psraw $8, $8, 16\n\t"
        "psraw $9, $9, 16\n\t"
        "psraw $10, $10, 16\n\t"
        "psraw $11, $11, 16\n\t"
        "qmtc2.ni $8, $vf1\n\t"
        "qmtc2.ni $9, $vf2\n\t"
        "qmtc2.ni $10, $vf3\n\t"
        "qmtc2.ni $11, $vf4\n\t"
        "vitof0.xyzw $vf1, $vf1\n\t"
        "vitof0.xyzw $vf2, $vf2\n\t"
        "vitof0.xyzw $vf3, $vf3\n\t"
        "vitof0.xyzw $vf4, $vf4\n\t"
        "sqc2 $vf1, 0x0($6)\n\t"
        "sqc2 $vf2, 0x10($6)\n\t"
        "addiu $4, $4, -0x10\n\t"
        "sqc2 $vf3, 0x20($6)\n\t"
        "addiu $5, $5, 0x20\n\t"
        "sqc2 $vf4, 0x30($6)\n\t"
        "bgtzl $4, 1b\n\t"
        "addiu $6, $6, 0x40\n\t"
        ".set reorder\n"
        : : "r"(n), "r"(src), "r"(dst)
        : "$4", "$5", "$6", "$8", "$9", "$10", "$11", "memory");
#else
    do {
        *dst++ = (float)*src++;
    } while (--n > 0);
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxaf);
#ifdef SKIP_ASM
// Decodes frames of a one-shot EA-XA ADPCM sample into a float buffer (a filter node's process function).
int SFILTER_unpackxaf(void *pstate, int count, void *psrc, void *pdst, int requester) {
    UNPACKXAFSTATE *node = pstate;
    float *buffer = pdst;
    float *cursor;
    float *zeroFrom;
    int n;
    cursor = buffer;
    if (node->curframe >= node->totalframes) {
        return -1;
    }
    n = CEAXABLKDecf_Decode(node->pDecoder, &cursor, count);
    node->curframe += n;
    cursor += n;
    zeroFrom = cursor;
    if (n < count) {
        count = count - n;
        n += count;
        memset(zeroFrom, 0, count * 4);
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframexaf);
#ifdef SKIP_ASM
int SFILTER_unpackgetframexaf(void *pstate) {
    return ((UNPACKXAFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxafrestore);
#ifdef SKIP_ASM
void SFILTER_unpackxafrestore(void *pstate) {
    CEAXABLKDecf *decoder = ((UNPACKXAFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxafinit);
#ifdef SKIP_ASM
// Sets up a one-shot EA-XA ADPCM decoder node (a filter factory).
void SFILTER_unpackxafinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKXAFSTATE *node = pstate;
    int n;
    node->sfn.filterfn = SFILTER_unpackxaf;
    node->sfn.restorefn = SFILTER_unpackxafrestore;
    node->psample = (unsigned char*)source->psample;
    node->totalframes = source->totalframes;
    node->curframe = 0;
    node->pDecoder = CEAXABLKDecf_CEAXABLKDecf(CEAXABLKDecf_operator_new(sizeof(CEAXABLKDecf)));
    source->unpackgetframe = SFILTER_unpackgetframexaf;
    n = node->totalframes;
    CEAXABLKDecf_Feed(node->pDecoder, node->psample, n * 4, n);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalf);
#ifdef SKIP_ASM
// Decodes frames of a looped EA-XA ADPCM sample into a float buffer (a filter node's process function).
int SFILTER_unpackxalf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    UNPACKXALFSTATE *node = pstate;
    float *buf = pdst;
    int used = 0;
    int got;
    float *dst = buf;
    XAFSTATE history;
    float scratch[32];
    float *scratchCursor;

    if (node->platformver < 3) {
        int k;
        if (node->feddatabeforess == 0) {
            k = node->sustainstart / 0x1C;
            k = k * 0x1C;
            CEAXABLKDecf_Feed(node->pDecoder, node->psample, k * 4, k);
            node->feddatabeforess = 1;
        }
        while (n != 0) {
            got = CEAXABLKDecf_Decode(node->pDecoder, &dst, n);
            dst += got;
            used += got;
            node->curframe += got;
            if (got < n) {
                int rem;
                int cnt;
                n -= got;
                rem = node->sustainstart % 0x1C;
                node->curframe = node->sustainstart - rem;
                cnt = node->sustainend - node->curframe + 1;
                CEAXABLKDecf_Feed(node->pDecoder, node->psample + (node->curframe / 0x1C) * 15, cnt * 4, cnt);
                if (node->startblockmet == 0) {
                    history = CEAXABLKDecf_GetState(node->pDecoder);
                    node->sustainstarts1 = history.sample1;
                    node->sustainstarts2 = history.sample2;
                    got = CEAXABLKDecf_Decode(node->pDecoder, &dst, n);
                    dst += got;
                    node->curframe += got;
                    node->startblockmet = 1;
                    used += got;
                    n -= got;
                } else {
                    history.sample1 = node->sustainstarts1;
                    history.sample2 = node->sustainstarts2;
                    CEAXABLKDecf_SetState(node->pDecoder, &history);
                    scratchCursor = scratch + 2;
                    got = CEAXABLKDecf_Decode(node->pDecoder, &scratchCursor, rem);
                    node->curframe += got;
                }
            } else {
                n -= got;
            }
        }
        return used;
    }
    while (n > 0) {
        got = CEAXABLKDecf_Decode(node->pDecoder, &dst, n);
        dst += got;
        n -= got;
        node->curframe += got;
        used += got;
        if (got < n) {
            int cnt = node->loopend - node->loopstart + 1;
            node->curframe = node->loopstart;
            CEAXABLKDecf_Feed(node->pDecoder, node->ploop, cnt * 4, cnt);
        }
    }
    return used;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackgetframexalf);
#ifdef SKIP_ASM
int SFILTER_unpackgetframexalf(void *pstate) {
    return ((UNPACKXALFSTATE *)pstate)->curframe;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalfrestore);
#ifdef SKIP_ASM
void SFILTER_unpackxalfrestore(void *pstate) {
    CEAXABLKDecf *decoder = ((UNPACKXALFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxalfinit);
#ifdef SKIP_ASM
// Sets up a looped EA-XA ADPCM decoder node (a filter factory).
void SFILTER_unpackxalfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKXALFSTATE *self = pstate;
    int n;

    self->sfn.filterfn = SFILTER_unpackxalf;
    self->sfn.restorefn = SFILTER_unpackxalfrestore;
    self->ploop = source->ploopstart;
    self->curframe = 0;
    self->platformver = source->platformver;
    self->loopstart = source->sustainstart;
    self->loopend = source->sustainend;
    self->pDecoder = CEAXABLKDecf_CEAXABLKDecf(CEAXABLKDecf_operator_new(sizeof(CEAXABLKDecf)));
    source->unpackgetframe = SFILTER_unpackgetframexalf;
    if (self->platformver < 3) {
        self->psample = source->psample;
        self->totalframes = source->totalframes;
        self->startblockmet = 0;
        self->feddatabeforess = 0;
        self->sustainstart = source->sustainstart;
        self->sustainend = source->sustainend;
    } else {
        n = self->loopstart;
        CEAXABLKDecf_Feed(self->pDecoder, source->psample, n * 4, n);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapf);
#ifdef SKIP_ASM
// Decodes EA-XA audio fed from a packet player into a float buffer (a filter node's process function).
int SFILTER_unpackxapf(void *pstate, int n, void *psrc, void *pdst, int requester) {
    UNPACKXAPFSTATE *self = pstate;
    float *buf = pdst;
    int flag = 0;
    int done = 0;
    if (self->prevframesunpacked) {
        SNDPKTPLAYI_freeframes(self->packetinstancehandle, self->samplechan, self->prevframesunpacked);
        self->prevframesunpacked = 0;
    }
    while (n > 0) {
        int k = CEAXABLKDecf_Decode(self->pDecoder, &buf, n);
        self->curframe += k;
        buf += k;
        done += k;
        (*(int*)&self->prevframesunpacked) += k;
        if (k < n) {
            int continued;
            short *packetSamples;
            n -= k;
            packetSamples = (short *)SNDPKTPLAYI_get(self->packetinstancehandle, self->samplechan, &self->totalframes,
                                                     &continued);
            self->psample = (unsigned char *)packetSamples;
            if (packetSamples) {
                if (self->platformver <= 2) flag = 1;
                if (flag) {
                    XAFSTATE history;
                    history.sample1 = packetSamples[0];
                    history.sample2 = packetSamples[1];
                    CEAXABLKDecf_SetState(self->pDecoder, &history);
                    self->psample += 2 * sizeof(short);
                }
                self->curframe = 0;
                CEAXABLKDecf_Feed(
                        self->pDecoder, self->psample, self->totalframes * 4, self->totalframes);
            } else {
                if (n > 0 && self->prevframesunpacked) memset(buf, 0, n * 4);
                n = 0;
            }
        } else {
            n -= k;
        }
    }
    return done;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapfrestore);
#ifdef SKIP_ASM
void SFILTER_unpackxapfrestore(void *pstate) {
    CEAXABLKDecf *decoder = ((UNPACKXAPFSTATE *)pstate)->pDecoder;
    if (decoder != 0) {
        CEAXABLKDecf_operator_delete(decoder);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sunpack", SFILTER_unpackxapfinit);
#ifdef SKIP_ASM
// Sets up a packet-fed EA-XA ADPCM decoder node (a filter factory).
void SFILTER_unpackxapfinit(void *pstate, UNPACKINITPARAMS *source) {
    UNPACKXAPFSTATE *node = pstate;
    node->sfn.filterfn = SFILTER_unpackxapf;
    node->sfn.restorefn = SFILTER_unpackxapfrestore;
    node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(source->voice));
    node->samplechan = SNDDRV_getsamplechan(source->voice);
    node->platformver = source->platformver;
    node->psample = 0;
    node->totalframes = source->totalframes;
    node->curframe = 0;
    node->prevframesunpacked = 0;
    node->pDecoder = CEAXABLKDecf_CEAXABLKDecf(CEAXABLKDecf_operator_new(sizeof(CEAXABLKDecf)));
}
#endif
