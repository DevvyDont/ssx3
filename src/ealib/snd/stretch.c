#include "common.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/threads.h"
#include "seg/libgcc.h"

#ifdef SKIP_ASM
extern void Util_MemCpy(void *, void *, int);
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", crossfade);
#ifdef SKIP_ASM
/**
 * Cross-fades a window of samples with itself shifted by k frames, the splice of the time-stretcher.
 *
 * For a positive k the weight runs from 1 to 0 over the window, blending cur[i] with cur[i - k] and, for the last k
 * frames, the next window with the current one; a negative k fades the other way. Called by applyaction.
 *
 * @param curBuf  the current window
 * @param nextBuf  the following window
 * @param out  the destination
 * @param n  the window size
 * @param k  the shift in frames
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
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
// From peak3project's fork (github.com/peak3project/ssx3).
#define FABS_AB28(x) ((x) < 0.0f ? -(x) : (x))
/**
 * Decides the time-stretcher's next action for one window: keep it, or splice by a shift.
 *
 * The side-band byte at *pp plus half the window gives the shift. Slowing down (ratio below 1) compares the error of
 * keeping the window with that of dropping a shifted window; speeding up compares it with repeating a shifted part. The
 * smaller error wins: the error is carried in *err and the side-band pointer advances (by 2 when a window is dropped).
 *
 * @param n  the window size
 * @param pp  in/out: the side-band data
 * @param err  in/out: the accumulated timing error
 * @param timeRatio  the stretch ratio
 * @return 0 to keep the window, otherwise the shift (negative when slowing down)
 */
int determineaction(int n, unsigned char **pp, float *err, float timeRatio) {
    int delay = **pp + n / 2;
    float error1, error2;
    if (timeRatio < 1.0f) {
        error1 = ((float)n + *err) - timeRatio * n;
        error2 = ((float)(n * 2 - delay) + *err) - (timeRatio + timeRatio) * n;
        if (FABS_AB28(error1) < FABS_AB28(error2)) {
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
        if (FABS_AB28(error1) < FABS_AB28(error2)) {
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
/**
 * Applies the time-stretcher's action to the next window of input.
 *
 * With no shift the window is copied to the output buffer (output[]); a positive shift copies part of it and
 * cross-fades the rest with the next window (crossfade); a negative shift cross-fades and then copies the extra frames.
 * The input left (framesleft), the output frames ready (outputsamples) and the input cursor are updated; the
 * pending-window count inputsamples and the output read index outputstart are reset.
 *
 * @param stretcher  the time-stretch state
 * @param cursor  in/out: the input samples
 * @param shift  the shift from determineaction (0 keeps the window)
 */
void applyaction(TIMESTRETCHSTATE* stretcher, char **cursor, int shift) {
    char *prevBlock;
    char *nextBlock;
    if (stretcher->inputsamples > 0) {
        prevBlock = (char*)&stretcher->input[0];
        nextBlock = *cursor;
    } else {
        prevBlock = *cursor;
        nextBlock = prevBlock + stretcher->windowsize * 4;
    }
    if (shift == 0) {
        Util_MemCpy(&stretcher->output[0], prevBlock, stretcher->windowsize * 4);
        stretcher->framesleft = stretcher->framesleft - stretcher->windowsize;
        stretcher->outputsamples = stretcher->windowsize;
        *cursor = nextBlock;
    } else {
        if (shift > 0) {
            int shiftBytes = shift * 4;
            Util_MemCpy(&stretcher->output[0], prevBlock, shiftBytes);
            crossfade(prevBlock, nextBlock, &stretcher->output[shift], stretcher->windowsize, shift);
            stretcher->framesleft = stretcher->framesleft - stretcher->windowsize;
            stretcher->outputsamples = stretcher->windowsize + shift;
            *cursor = nextBlock;
        } else {
            int blockLen, consumed, n;
            crossfade(prevBlock, nextBlock, &stretcher->output[0], stretcher->windowsize, shift);
            blockLen = stretcher->windowsize;
            Util_MemCpy(&stretcher->output[blockLen], nextBlock - shift * 4, (blockLen + shift) * 4);
            n = stretcher->windowsize;
            consumed = n * 2;
            stretcher->framesleft = stretcher->framesleft - consumed;
            stretcher->outputsamples = consumed + shift;
            *cursor = nextBlock + n * 4;
        }
    }
    stretcher->inputsamples = 0;
    stretcher->outputstart = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", transferframes);
#ifdef SKIP_ASM
extern void Util_MemCpy_ADF0(int, void *, int) __asm__("Util_MemCpy");

/**
 * Copies stretched frames that are ready (+0x38, from read index +0x3C of the buffer at +0x838) to the output.
 *
 * Copies at most *remaining frames, then advances the output cursor and lowers both counts.
 *
 * @param stretcher  the time-stretch state
 * @param remaining  in/out: the frames still wanted
 * @param outCursor  in/out: the output position
 * @return the frames copied
 */
int transferframes(TIMESTRETCHSTATE* stretcher, int *remaining, int *outCursor) {
    int copied;
    int temp_16_2;
    int byteCount;
    int temp_3;

    temp_16_2 = stretcher->outputsamples;
    temp_3 = *remaining;
    copied = temp_16_2;
    if (temp_16_2 >= temp_3) copied = temp_3;
    byteCount = copied * 4;
    Util_MemCpy_ADF0(*outCursor, &stretcher->output[stretcher->outputstart], byteCount);
    stretcher->outputstart = (int) (stretcher->outputstart + copied);
    stretcher->outputsamples = (int) (stretcher->outputsamples - copied);
    *remaining -= copied;
    *outCursor += byteCount;
    return copied;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", stretchframesneeded);
#ifdef SKIP_ASM
/**
 * Returns how many more input frames the time-stretcher needs to produce a number of output frames.
 *
 * Beyond the frames already ready (+0x38), it simulates determineaction's decisions on copies of the side-band position
 * and error, counting the window steps the available input (+0x30) allows, and returns the shortfall over the buffered
 * input (+0x34), if any.
 *
 * @param stretchState  the time-stretch state
 * @param n  the output frames wanted
 * @return the input frames to fetch, or 0
 */
int stretchframesneeded(struct TIMESTRETCHSTATE *stretchState, int n) {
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
            if (shift >= 0) { step = stretchState->windowsize; used = step + shift; } else { step = stretchState->windowsize * 2; used = step + shift; }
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
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Produces time-scaled output frames from input frames, at the ratio +0x24.
 *
 * Hands out ready frames (transferframes), then while input remains for a window decides an action (determineaction, when
 * two windows are available), applies it (applyaction) and hands out again. A positive last shift keeps one window
 * back (+0x40); leftover requests are served straight from the input.
 *
 * @param cnt  the output frames wanted
 * @param buf  the input samples
 * @param dst  the output samples
 * @return the frames produced
 */
int stretch(TIMESTRETCHSTATE* self, int cnt, char *buf, char *dst) {
    int total = transferframes(self, &cnt, (int *)&dst);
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
        applyaction(self, &buf, shift);
        total += transferframes(self, &cnt, (int *)&dst);
    }
    if (shift > 0) {
        Util_MemCpy(&self->input[0], buf, self->windowsize * 4);
        self->inputsamples = self->windowsize;
        buf += self->windowsize * 4;
    }
    if (cnt > 0) {
        int n = self->framesleft;
        if (n >= cnt)
            n = cnt;
        total += n;
        Util_MemCpy(dst, buf, n * 4);
        self->framesleft -= n;
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stretch", SFILTER_timestretchsetratio);
#ifdef SKIP_ASM
/**
 * Sets the time-stretch ratio: timeMult / 4096, clamped to 0.5 .. 2.0 (+0x24). Called by MIX_settimemult.
 *
 * @param stretcher  the time-stretch state
 * @param timeMult  the time multiplier (4096 = 1.0)
 */
void SFILTER_timestretchsetratio(struct TIMESTRETCHSTATE *stretcher, int timeMult) {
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
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct O_B1A8 { int (*fn)(struct O_B1A8 *, int, int *, int, int); };
extern int stretch_B1A8(struct TIMESTRETCHSTATE *, int, int, int *) __asm__("stretch");
extern int SNDPKTPLAY_framesoutstanding_B1A8(int) __asm__("SNDPKTPLAY_framesoutstanding");
extern void memset_B1A8(void *, int, int) __asm__("memset");

/**
 * Time-stretches a voice's audio (a filter node's process function).
 *
 * Works out the input it needs (stretchframesneeded). For packet-fed voices (+0x20 not negative) it waits, returning 0, until
 * the packet player holds that many frames (SNDPKTPLAY_framesoutstanding). It pulls that input from the feeding node, passing on a
 * result of 0 or less, stretches it (stretch) and zero-fills any shortfall.
 *
 * @param n  the output frames wanted
 * @param srcBuffer  the buffer for the input
 * @param buf  the output samples
 * @return n, 0 while waiting for packets, or the feeding node's result when it is 0 or less
 */
int SFILTER_timestretch(struct TIMESTRETCHSTATE *self, int n, int srcBuffer, int *buf) {
    int avail = stretchframesneeded(self, n);
    int framesDone;
    if (self->packetinstancehandle >= 0) {
        if (SNDPKTPLAY_framesoutstanding_B1A8(self->packetinstancehandle) < avail) return 0;
    }
    if (avail > 0) {
        framesDone = ((struct O_B1A8*)self->sfn.pfnnext)->fn(((struct O_B1A8*)self->sfn.pfnnext), avail, buf, srcBuffer, self->sfn.requester);
        if (framesDone <= 0) return framesDone;
    }
    framesDone = stretch_B1A8(self, n, srcBuffer, buf);
    if (framesDone < n) memset_B1A8(buf + framesDone, 0, (n - framesDone) * 4);
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stretch", SFILTER_timestretchinit);
#ifdef SKIP_ASM
extern int SNDI_getb(unsigned char *, int);
extern int SFILTER_timestretch_B280(void* pstate, int frames, void* psrc, void* pdst, int req)
    __asm__("SFILTER_timestretch");

/**
 * Sets up a time-stretch node from its side-band data.
 *
 * Installs the process function SFILTER_timestretch; for a voice (not negative) it binds the voice's packet player
 * (SNDPKTPLAYI_voicetopackethandle of SNDDRV_getmastervoice), otherwise -1. The side-band entries start at +6; the window is twice the header's
 * byte +1 and the input total the 4-byte value at +2 (SNDI_getb). Ratio 1.0, error and counters cleared.
 *
 * @param node  the time-stretch node
 * @param header  the side-band data
 * @param voice  the voice, or -1
 * @return 0
 */
int SFILTER_timestretchinit(TIMESTRETCHSTATE* node, unsigned char *header, int voice) {
    node->sfn.filterfn = SFILTER_timestretch_B280;
    node->sfn.restorefn = 0;
    if (voice >= 0) {
        node->packetinstancehandle = SNDPKTPLAYI_voicetopackethandle(SNDDRV_getmastervoice(voice));
    } else {
        node->packetinstancehandle = -1;
    }
    node->psideband = header + 6;
    node->stretchratio = 1.0f;
    (*(int*)&node->sampleerror) = 0;
    node->windowsize = (int) (header[1] * 2);
    node->framesleft = SNDI_getb(header + 2, 4);
    node->inputsamples = 0;
    node->outputsamples = 0;
    node->outputstart = 0;
    return 0;
}
#endif
