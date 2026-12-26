#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/threads.h"
#include "seg/libgcc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/stretch", crossfade);
#ifdef SKIP_ASM
// Cross-fades a window of samples with itself shifted by k frames, the splice of the time-stretcher.
void crossfade(float *curBuf, float *nextBuf, float *out, int n, int k) {
    float weight, step;
    int i;
    if (k > 0) {
        step = -1.0f / n;
        weight = 1.0f;
    } else {
        k = -k;
        step = 1.0f / n;
        weight = 0.0f;
    }
    for (i = k; i < n; i++) {
        out[i - k] = weight * curBuf[i] + (1.0f - weight) * curBuf[i - k];
        weight += step;
    }
    for (i = 0; i < k; i++) {
        out[n - k + i] = weight * nextBuf[i] + (1.0f - weight) * curBuf[n - k + i];
        weight += step;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", determineaction);
#ifdef SKIP_ASM
#define FABS(x) ((x) < 0.0f ? -(x) : (x))
// Decides the time-stretcher's next action for one window: keep it, or splice by a shift.
int determineaction(int n, unsigned char **pp, float *err, float timeRatio) {
    int delay = **pp + n / 2;
    float error1, error2;
    if (timeRatio < 1.0f) {
        error1 = ((float)n + *err) - timeRatio * n;
        error2 = ((float)(n * 2 - delay) + *err) - (timeRatio + timeRatio) * n;
        if (FABS(error1) < FABS(error2)) {
            *pp += 1;
            *err = error1;
            return 0;
        }
        *pp += 2;
        *err = error2;
        return -delay;
    } else {
        float tn = timeRatio * n;
        error1 = ((float)n + *err) - tn;
        error2 = ((float)(n + delay) + *err) - tn;
        if (FABS(error1) < FABS(error2)) {
            *pp += 1;
            *err = error1;
            return 0;
        }
        *pp += 1;
        *err = error2;
        return delay;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", applyaction);
#ifdef SKIP_ASM
// Applies the time-stretcher's action to the next window of input.
void applyaction(TIMESTRETCHSTATE* stretcher, float **cursor, int shift) {
    float *prevBlock;
    float *nextBlock;
    if (stretcher->inputsamples > 0) {
        prevBlock = stretcher->input;
        nextBlock = *cursor;
    } else {
        prevBlock = *cursor;
        nextBlock = prevBlock + stretcher->windowsize;
    }
    if (shift == 0) {
        Util_MemCpy(stretcher->output, prevBlock, stretcher->windowsize * 4);
        stretcher->framesleft = stretcher->framesleft - stretcher->windowsize;
        stretcher->outputsamples = stretcher->windowsize;
        *cursor = nextBlock;
    } else {
        if (shift > 0) {
            int shiftBytes = shift * 4;
            Util_MemCpy(stretcher->output, prevBlock, shiftBytes);
            crossfade(prevBlock, nextBlock, &stretcher->output[shift], stretcher->windowsize, shift);
            stretcher->framesleft = stretcher->framesleft - stretcher->windowsize;
            stretcher->outputsamples = stretcher->windowsize + shift;
            *cursor = nextBlock;
        } else {
            int blockLen, consumed, n;
            crossfade(prevBlock, nextBlock, stretcher->output, stretcher->windowsize, shift);
            blockLen = stretcher->windowsize;
            Util_MemCpy(&stretcher->output[blockLen], nextBlock - shift, (blockLen + shift) * 4);
            n = stretcher->windowsize;
            consumed = n * 2;
            stretcher->framesleft = stretcher->framesleft - consumed;
            stretcher->outputsamples = consumed + shift;
            *cursor = nextBlock + n;
        }
    }
    stretcher->inputsamples = 0;
    stretcher->outputstart = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", transferframes);
#ifdef SKIP_ASM
// Copies stretched frames that are ready to the output.
int transferframes(TIMESTRETCHSTATE *stretcher, int *remaining, float **outCursor) {
    int copied;
    int ready;
    int wanted;

    ready = stretcher->outputsamples;
    wanted = *remaining;
    copied = ready;
    if (ready >= wanted) copied = wanted;
    Util_MemCpy(*outCursor, &stretcher->output[stretcher->outputstart], copied * 4);
    stretcher->outputstart += copied;
    stretcher->outputsamples -= copied;
    *remaining -= copied;
    *outCursor += copied;
    return copied;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", stretchframesneeded);
#ifdef SKIP_ASM
// Returns how many more input frames the time-stretcher needs to produce a number of output frames.
int stretchframesneeded(TIMESTRETCHSTATE *stretchState, int n) {
    unsigned char *pos;
    float err;
    int tot;
    int shift;
    int avail;
    int step;
    int used;
    if (stretchState->outputsamples < n) {
        n -= stretchState->outputsamples;
        pos = stretchState->psideband;
        err = stretchState->sampleerror;
        tot = 0;
        shift = 0;
        avail = stretchState->framesleft;
        while (n > 0) {
            int lo = stretchState->windowsize;
            if (avail < lo) break;
            shift = 0;
            if (avail >= stretchState->windowsize * 2)
                shift = determineaction(stretchState->windowsize, &pos, &err, stretchState->stretchratio);
            if (shift >= 0) {
                step = stretchState->windowsize;
                used = step + shift;
            } else {
                step = stretchState->windowsize * 2;
                used = step + shift;
            }
            tot += step;
            avail -= step;
            if (used >= n) n = 0; else n -= used;
        }
        if (shift > 0) tot += stretchState->windowsize;
        if (n > 0) {
            if (avail < n) tot += avail; else tot += n;
        }
        if (stretchState->inputsamples < tot) return tot - stretchState->inputsamples;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", stretch);
#ifdef SKIP_ASM
// Stretches cnt frames from src to dst, and returns how many it made.
int stretch(TIMESTRETCHSTATE* self, int cnt, float *src, float *dst) {
    int total = transferframes(self, &cnt, &dst);
    int shift;
    if (cnt == 0) return total;
    shift = 0;
    while (cnt > 0) {
        int hi = self->framesleft;
        int lo = self->windowsize;
        if (hi < lo)
            break;
        shift = 0;
        if (self->framesleft >= self->windowsize * 2)
            shift = determineaction(self->windowsize, &self->psideband, &self->sampleerror, self->stretchratio);
        applyaction(self, &src, shift);
        total += transferframes(self, &cnt, &dst);
    }
    if (shift > 0) {
        Util_MemCpy(self->input, src, self->windowsize * 4);
        self->inputsamples = self->windowsize;
        src += self->windowsize;
    }
    if (cnt > 0) {
        int n = self->framesleft;
        if (n >= cnt)
            n = cnt;
        total += n;
        Util_MemCpy(dst, src, n * 4);
        self->framesleft -= n;
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", SFILTER_timestretchsetratio);
#ifdef SKIP_ASM
// Sets the time-stretch ratio: timeMult / 4096, clamped to 0.5 .. 2.0.
void SFILTER_timestretchsetratio(TIMESTRETCHSTATE *stretcher, int timeMult) {
    stretcher->stretchratio = timeMult * (1.0f / 4096.0f);
    if (dpcmp(fptodp(stretcher->stretchratio), 0.5) < 0) {
        stretcher->stretchratio = 0.5f;
    } else if (dpcmp(fptodp(stretcher->stretchratio), 2.0) > 0) {
        stretcher->stretchratio = 2.0f;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", SFILTER_timestretch);
#ifdef SKIP_ASM
// Time-stretches a voice's audio (a filter node's process function).
int SFILTER_timestretch(void *pstate, int n, void *psrc, void *pdst, int requester) {
    TIMESTRETCHSTATE *self = pstate;
    int avail = stretchframesneeded(self, n);
    int framesDone;
    if (self->packetinstancehandle >= 0) {
        if (SNDPKTPLAY_framesoutstanding(self->packetinstancehandle) < avail) return 0;
    }
    if (avail > 0) {
        framesDone = self->sfn.pfnnext->filterfn(self->sfn.pfnnext, avail, pdst, psrc, self->sfn.requester);
        if (framesDone <= 0) return framesDone;
    }
    framesDone = stretch(self, n, psrc, pdst);
    if (framesDone < n) memset_call((float *)pdst + framesDone, 0, (n - framesDone) * 4);
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", SFILTER_timestretchinit);
#ifdef SKIP_ASM
// Sets up a time-stretch node from its side-band data. Ratio 1.0, error and counters cleared.
int SFILTER_timestretchinit(TIMESTRETCHSTATE* node, unsigned char *header, int voice) {
    node->sfn.filterfn = SFILTER_timestretch;
    node->sfn.restorefn = 0;
    if (voice >= 0) {
        node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(voice));
    } else {
        node->packetinstancehandle = -1;
    }
    node->psideband = header + 6;
    node->stretchratio = 1.0f;
    node->sampleerror = 0;
    node->windowsize = header[1] * 2;
    node->framesleft = SNDI_getb(header + 2, 4);
    node->inputsamples = 0;
    node->outputsamples = 0;
    node->outputstart = 0;
    return 0;
}
#endif
