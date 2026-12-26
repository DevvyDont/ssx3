#include "common.h"
#include "eeasm.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

#include "ealib/sndftoi.h"
// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/snd/salloc", SNDplaysetdef);
#ifdef SKIP_ASM
// Fills play options with their defaults. Volume, velocity, dry and effect levels 0x7F, bend 0x40, key 0x3C, azimuth
// and elevation 0, pitch, time and tempo multipliers 0x1000 (1.0), low-pass 0xFFFF and high-pass 0.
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
// Tells whether a channel is already in the allocator's pick list.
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
// Allocates channels for a sound, stealing lower-priority ones when needed, and makes its handle.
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
// Frees a channel, keeping a patch-key group's master until its last member goes. EA's slip: a group without a master
// leaves the master index at -1, so the state check reads the entry before the channel table.
void SNDVOICEI_free(int i) {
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
// Resolves a sound handle to its channel.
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
// Recomputes a sound channel's send level to one effect bus.
void SNDI_updateFxSend(int busIndex, int i) {
    struct CHANPUB *channel = &sndgs.chan[i];
    SNDFXBUS *bus = SNDFX_getBus(busIndex, channel->rendermode);
    channel->fxsend[busIndex] = (channel->progfxlevel[busIndex] * channel->fxsendlevel[busIndex] * bus->level) >> 6;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/salloc", iSNDcalcvol);
#ifdef SKIP_ASM
// Recomputes a sound channel's final volume (EA's iSNDcalcvol).
void iSNDcalcvol(int chanIndex) {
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
