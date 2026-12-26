#include "common.h"
#include "eeasm.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

#ifdef SKIP_ASM
#include "ealib/realshape/shpsubs_shared.h"
#endif

#ifdef SKIP_ASM
struct sA8E8Pan { float l; float r; };

struct sA8E8Bus {                   /* 0x14, at +0x1F8 / +0x20C / +0x220, indexed by id */
    short f00;
    char f02;
    char pad03;
    int f04;
    int f08;
    struct sA8E8Pan f0C;
};

extern char D_0050AAE0_8218[] __asm__("D_0050AAE0");
void *SNDFX_getBus(int busIndex, int renderMode);
int SNDstop(int soundHandle);
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDplaysetdef);
#ifdef SKIP_ASM
/**
 * Fills play options with their defaults.
 *
 * Volume, velocity, dry and effect levels 0x7F, bend 0x40, key 0x3C, azimuth and elevation 0, pitch, time and tempo
 * multipliers 0x1000 (1.0), low-pass 0xFFFF and high-pass 0.
 *
 * @param playOpts  the play options (0x18 bytes)
 * @return 0
 */
int SNDplaysetdef(struct SNDPLAYOPTS *playOpts) {
    playOpts->pitchmult = 0x1000;
    playOpts->keynum = 0x3C;
    playOpts->timemult = 0x1000;
    playOpts->tempomult = 0x1000;
    playOpts->filteramount = 0;
    playOpts->lowpasscutoff = 0xFFFF;
    playOpts->highpasscutoff = 0;
    playOpts->bend = 0x40;
    playOpts->velocity = 0x7F;
    playOpts->vol = 0x7F;
    playOpts->drylevel = 0x7F;
    playOpts->fxlevel0 = 0x7F;
    playOpts->azimuth = 0;
    playOpts->elevation = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDVOICEI_isreserved);
#ifdef SKIP_ASM
/**
 * Tells whether a channel is already in the allocator's pick list.
 *
 * Searches the first entries of sndvoicereserved.
 *
 * @param voice  the channel
 * @param voicesAllocated  how many entries are filled
 * @return 1 when listed, else 0
 */
int SNDVOICEI_isreserved(int voice, int voicesAllocated) {
    int i;
    for (i = 0; i < voicesAllocated; i++) {
        if (sndvoicereserved[i] == voice) {
            return 1;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDVOICEI_alloc);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
extern int SNDVOICEI_alloc_lasthandle;

/**
 * Allocates channels for a sound, stealing lower-priority ones when needed, and makes its handle.
 *
 * Within the channel range, takes free channels oldest first (timestamp +0x2C); the rest are stolen from busy channels
 * with a lower priority (+0x2A, at most 100), equal priority only when the steal option (options +0x1C) is set. With
 * enough channels it sorts them, builds the handle from a counter (SNDVOICEI_alloc_lasthandle, steps of 0x100) and the first channel,
 * stops stolen sounds (SNDstop), marks each busy (state 1, tick, priority) and makes the first the master (voice
 * list, handle) with the others pointing to it.
 *
 * @param n  channels needed
 * @param tag  the priority
 * @param out  receives the handle
 * @param lo  first channel to use
 * @param hi  end of the range
 * @return the master channel, or -9 when not enough could be had
 */
short SNDVOICEI_alloc(int n, int tag, unsigned int *out, int lo, int hi) {
    int result = -9;
    int sel = 0;
    int i;
    int k;
    int best;
    unsigned int key;
    int lim;
    struct CHANPUB *channel;

    for (i = 0; i < n; i++) {
        sndvoicereserved[i] = -1;
    }
    SNDVOICEI_alloc_lasthandle += 0x100;
    if (SNDVOICEI_alloc_lasthandle < 0) {
        SNDVOICEI_alloc_lasthandle = 0;
    }
    for (i = 0; i < n; i++) {
        best = -1;
        key = 0xFFFFFFFF;
        for (k = lo; k < hi; k++) {
            channel = &sndgs.chan[k];
            if (channel->status == 0 && SNDVOICEI_isreserved(k, sel) == 0 && channel->timestamp < key) {
                key = channel->timestamp;
                best = k;
            }
        }
        if (best >= 0) {
            sndvoicereserved[sel] = best;
            sel++;
        }
    }
    for (i = sel; i < n; i++) {
        best = -1;
        lim = tag;
        if (sndgs.sso.set.stealequalpriorityvoices == 0) lim = tag - 1;
        key = 0xFFFFFFFF;
        for (k = lo; k < hi; k++) {
            if (SNDVOICEI_isreserved(k, sel) == 0) {
                channel = &sndgs.chan[k];
                if (channel->priority < 101) {
                    if (channel->priority < lim) {
                        lim = channel->priority;
                        key = channel->timestamp;
                        best = k;
                    } else if (channel->priority == lim && channel->timestamp < key) {
                        key = channel->timestamp;
                        best = k;
                    }
                }
            }
        }
        if (best >= 0) {
            sndvoicereserved[sel] = best;
            sel++;
            if (sel >= n) break;
        }
    }
    if (sel == n) {
        int sorted;
        do {
            sorted = 1;
            for (i = 0; i < sel - 1; i++) {
                short earlierChan = sndvoicereserved[i];
                if (sndvoicereserved[i + 1] < earlierChan) {
                    sndvoicereserved[i] = sndvoicereserved[i + 1];
                    sorted = 0;
                    sndvoicereserved[i + 1] = earlierChan;
                }
            }
        } while (!sorted);
        *out = SNDVOICEI_alloc_lasthandle | sndvoicereserved[0];
        result = sndvoicereserved[0];
        for (i = 0; i < sel; i++) {
            int w;
            channel = &sndgs.chan[sndvoicereserved[i]];
            w = channel->handle;
            if (channel->status != 0) {
                if (w < 0) {
                    w = sndgs.chan[channel->masterchan].handle;
                }
                SNDstop(w);
            }
            channel->status = 1;
            channel->timestamp = sndgs.audiotick;
            channel->priority = tag;
        }
        sndgs.chan[sndvoicereserved[0]].handle = *out;
        sndgs.chan[sndvoicereserved[0]].voices[0] = sndvoicereserved[0];
        sndgs.chan[sndvoicereserved[0]].masterchan = -1;
        for (i = 1; i < sel; i++) {
            sndgs.chan[sndvoicereserved[0]].voices[i] = sndvoicereserved[i];
            sndgs.chan[sndvoicereserved[i]].handle = -1;
            sndgs.chan[sndvoicereserved[i]].masterchan = sndvoicereserved[0];
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDVOICEI_free);
#ifdef SKIP_ASM
/**
 * Frees a channel, keeping a patch-key group's master until its last member goes.
 *
 * Clears the state, patch key and master flag and stamps the tick, except: when the channel is the group's master
 * (+0x27) and still playing (state 1) it only moves to state 2; when the other remaining member is a master in state 2,
 * both are freed. Likely bug: a group without a master leaves the master index at -1, so the state check reads the
 * entry before the channel table. Called by SNDBANKI_playtimbre and SNDDRV_mixvoicefree.
 *
 * @param i  the channel
 * @param iopCpuVoices  unused (SNDDRV_mixvoicefree passes the IOP CPU voice count; the other callers pass nothing)
 */
void SNDVOICEI_free(int i, unsigned char iopCpuVoices) {
    struct CHANPUB *channel = &sndgs.chan[i];
    unsigned char k = channel->patchkey;
    int n = 0;
    int sel = -1;
    int j;
    if (k != 0) {
        for (j = 0; j < sndgs.voicestotal; j++) {
            struct CHANPUB *otherChan = &sndgs.chan[j];
            if (otherChan->patchkey == k && otherChan->handle >= 0 && otherChan->status != 0) {
                n++;
                if (otherChan->ismaster) sel = j;
            }
        }
        channel = &sndgs.chan[i];
        if (n == 1) {
            channel->status = 0;
            channel->patchkey = 0;
            channel->ismaster = 0;
            channel->timestamp = (volatile int)sndgs.audiotick;
            return;
        }
        if (sndgs.chan[sel].status == 2 && i != sel && n == 2) {
            channel->status = 0;
            channel->patchkey = 0;
            channel->ismaster = 0;
            channel->timestamp = (volatile int)sndgs.audiotick;
            sndgs.chan[sel].status = 0;
            sndgs.chan[sel].patchkey = 0;
            sndgs.chan[sel].ismaster = 0;
            sndgs.chan[sel].timestamp = (volatile int)sndgs.audiotick;
            return;
        }
        if (sndgs.chan[sel].status == 1 && i == sel) {
            sndgs.chan[sel].status = 2;
            return;
        }
        channel->status = 0;
        channel->patchkey = 0;
        channel->ismaster = 0;
        channel->timestamp = (volatile int)sndgs.audiotick;
        return;
    }
    channel->status = 0;
    channel->patchkey = 0;
    channel->ismaster = 0;
    channel->timestamp = (volatile int)sndgs.audiotick;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDVOICEI_get);
#ifdef SKIP_ASM
/**
 * Resolves a sound handle to its channel.
 *
 * The channel is the handle's low byte; it must be in range (voicestotal), busy (status) and hold the same handle.
 *
 * @param soundHandle  the sound handle
 * @return the channel index, or -8
 */
int SNDVOICEI_get(int soundHandle) {
    int chanIndex;
    CHANPUB *channel;
    SNDGLOBALSTATE *sndState;

    if ((soundHandle < 0)
        || (sndState = &sndgs, chanIndex = soundHandle & 0xFF, (chanIndex < sndState->voicestotal) == 0)) {
        return -8;
    }
    channel = &sndState->chan[chanIndex];
    if ((channel->status == 0) || (channel->handle != soundHandle)) {
        chanIndex = -8;
    }
    return chanIndex;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDI_updateFxSend);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */
/**
 * Recomputes a sound channel's send level to one effect bus.
 *
 * Takes channel @p i of D_0050AAD8 (0x8C-byte channel records), looks up its bus record with SNDFX_getBus (the bus
 * number and the channel's render mode, f24), and stores f60[bus] * f61[bus] * the bus record's level byte (f02) >> 6
 * in the channel's per-bus short f62[bus]. f61[bus] is the send level SND_setFxLevel stores (0..127). The per-bus byte
 * arrays f60/f61 are both indexed by the bus number from adjacent bases, so f60[bus + 1] is the same byte as f61[bus].
 * Callers apply the result with SNDPLATFORM_setfxlevel; SND_setFxLevel, SNDBANKI_playtimbre and SNDPKTPLAY_start call
 * it.
 *
 * @param busIndex  the effect bus number
 * @param i  the channel index
 */
void SNDI_updateFxSend(int busIndex, int i) {
    struct CHANPUB *channel = &sndgs.chan[i];
    struct sA8E8Bus *busRec = SNDFX_getBus(busIndex, channel->rendermode);
    channel->fxsend[busIndex] = (channel->progfxlevel[busIndex] * channel->fxsendlevel[busIndex] * busRec->f02) >> 6;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", func_003BA7B0);
#ifdef SKIP_ASM
/**
 * Recomputes a sound channel's final volume (EA's iSNDcalcvol).
 *
 * The product of the sample's own volume, the programmed volume and the envelope volume (each 0..127; the last two are
 * the high halves of 16.16 values), scaled to 0..1, then by the volume LFO's current step, through the volume table and
 * by the master volume, where the channel has them. The volume table's entry replaces the 0..1 value unscaled.
 *
 * @param chanIndex  the channel index
 */
void func_003BA7B0(int chanIndex) {
    struct CHANPUB *channel = &sndgs.chan[chanIndex];

    channel->finalvol = (float)(channel->builtinvol * (short)(channel->programmedVol >> 16)
                                * (short)(channel->envvol >> 16)) / 2048383.0f;
    if (channel->pvollfo != 0) {
        channel->finalvol = channel->finalvol * (float)channel->pvollfo[channel->curvollfoentry] / 127.0f;
    }
    if (channel->pvoltable != 0) {
        channel->finalvol = (float)channel->pvoltable[SNDI_ftoi(channel->finalvol * 127.0f)];
    }
    channel->finalvol = channel->finalvol * (float)sndgs.mastervol / 127.0f;
}
#endif
