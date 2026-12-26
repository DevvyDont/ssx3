#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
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

void SNDBANKI_userdatacallback(SNDIPATCHHEADER *source, int eventArg);
extern char D_0050AAE0_8218[] __asm__("D_0050AAE0");
void *SNDFX_getBus(int busIndex, int renderMode);
int SNDstop(int soundHandle);
int SNDVOICEI_isreserved(int voice, int voicesAllocated);
extern int SNDVOICEI_alloc_lasthandle;
short SNDVOICEI_alloc(int n, int tag, unsigned int *out, int lo, int hi);
int SNDVOICEI_get(int soundHandle);
void SNDI_updateFxSend(int busIndex, int i);
void func_003BA7B0(int chanIndex);
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", iSNDdetunetolinear);
#ifdef SKIP_ASM
/**
 * Converts a detune in cents to a 4.12 pitch multiplier.
 *
 * Whole octaves (1200 cents) double or halve 0x1000; the rest goes through the 256-entry table sndcents.
 *
 * @param x  the detune in cents
 * @return the multiplier (0x1000 = 1.0)
 */
int iSNDdetunetolinear(int x) {
    int scale = 0x1000;
    int tableIndex;
    while (x >= 1200) {
        x -= 1200;
        scale <<= 1;
    }
    while (x < -1199) {
        x += 1200;
        scale >>= 1;
    }
    tableIndex = (x * 13981) >> 16;
    if (tableIndex <= -0x100)
        tableIndex = -0xFF;
    if (tableIndex < 0)
        scale = (scale * (sndcents[tableIndex + 0x100] + 0x100)) >> 9;
    else
        scale = (scale * (sndcents[tableIndex] + 0x100)) >> 8;
    return scale;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", iSNDcalcpitch);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndgs: the sound driver's state block (layout worked out from every use in this unit; field names are
   their offsets). Some fields are also reached through their own splat symbols (declared below), which the
   functions that address them directly must keep using. */

/**
 * Recomputes a channel's pitch from detune, bend, pitch LFO and pitch multiplier.
 *
 * When the cached linear pitch (+0x86) is 0 it rebuilds it from the detune (+0x84), the bend (+0x64, through the bend
 * table +0x74 when set) times the bend range (+0x82) and the pitch LFO (+0x7C table, depth +0x80) with iSNDdetunetolinear;
 * the final pitch (+0x8A) is that times the pitch multiplier (+0x88) >> 12.
 *
 * @param idx  the channel
 */
void iSNDcalcpitch(int idx) {
    struct CHANPUB *pchan = &sndgs.chan[idx];
    int pitch;
    if (pchan->detunepitch == 0) {
        int detune = pchan->initialdetune;
        if (pchan->bendrange != 0) {
            int bend = pchan->pbendtable != 0 ? pchan->pbendtable[pchan->pitchbend] : pchan->pitchbend;
            detune += ((bend - 0x40) * pchan->bendrange) >> 6;
        }
        if (pchan->ppitchlfo != 0) {
            detune += ((pchan->ppitchlfo[pchan->curpitchlfoentry] - 0x40) * pchan->pitchlfodepth) >> 6;
        }
        pchan->detunepitch = iSNDdetunetolinear(detune);
    }
    pitch = pchan->detunepitch;
    pchan->finalpitch = (pitch * pchan->progpitch) >> 12;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", iSNDpatchkey);
#ifdef SKIP_ASM
/**
 * Steps through the channels of a sound's patch-key group.
 *
 * Start with *pos = -1. A channel without a patch key (+0x26) yields only itself; otherwise every later channel with
 * the same key, busy (state 1) and holding a handle is returned in turn.
 *
 * @param chanIndex  the sound's channel
 * @param pos  in/out: the last channel returned
 * @return 1 while there is another channel, else 0
 */
int iSNDpatchkey(int chanIndex, int *pos) {
    struct CHANPUB *chanEntry = &sndgs.chan[chanIndex];
    unsigned char patchKey = chanEntry->patchkey;
    if (patchKey != 0) {
        (*pos)++;
        while (*pos < sndgs.voicestotal) {
            chanEntry = &sndgs.chan[*pos];
            if (chanEntry->patchkey == patchKey && chanEntry->status == 1 && chanEntry->handle >= 0) return 1;
            (*pos)++;
        }
    } else if (*pos < 0) {
        *pos = chanIndex;
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", SNDI_parsetimbre);
#ifdef SKIP_ASM
/* SNDI_parsetimbre (EA snd library, stpparse.c): PATS tag stream into stc/pstc (0x00-0x2A) and stp/pstp (0x80-0xAD) */
extern char snddefaultenvelope_AAC0[] __asm__("D_0044C580");
extern void memset_AAC0(void *, int, int) __asm__("memset");

/**
 * Parses one timbre of a tagged patch into a patch header.
 *
 * Sets defaults for every common tag (0..42) and platform tag (128..173), then reads tags with SNDI_gettag until they
 * end or a 0xFE tag says another timbre follows. Tag 20 adds a user-data block, tags 152-155, 164 and 165 give
 * per-channel time-stretch data. The header gets key and velocity ranges, priority, base key, envelopes (default
 * D_0044C580), pan, volume, detune, LFOs, sample rate (default 22050), frames, sustain points, codec, render mode,
 * sample offsets, and per-channel azimuths from the angle table (sndgs.srcchancfg3d) plus the patch's offsets (offsets
 * ignored for stereo when the speaker count option is 2). Advances *pptp past the parsed tags. Quirk: user-data blocks
 * are not bounded by the 4 header slots.
 *
 * @param pptp  in/out: the read position in the patch
 * @param pph  receives the patch header
 * @return 1 when another timbre follows, else 0
 */
int SNDI_parsetimbre(void **pptp, SNDIPATCHHEADER *pph) {
    int stc[43];
    void *pstc[43];
    int stp[46];
    void *pstp[46];
    int azoffsets[6];
    SNDTAGINFO sti;
    int moretags;
    int i;

    memset_AAC0(azoffsets, 0, sizeof(azoffsets));
    sti.ptag = (unsigned char *)*pptp;
    pph->ptimbre = *pptp;
    for (i = 0; i < 43; i++) {
        pstc[i] = 0;
    }
    for (i = 0; i < 46; i++) {
        pstp[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        pph->ptimestretchdata[i] = 0;
        pph->timestretchsize[i] = 0;
    }
    stc[1] = 0;
    stc[2] = 0x7F;
    stc[3] = 0;
    stc[4] = 0x7F;
    stc[6] = 0;
    stc[7] = 0x3C;
    stc[8] = -1;
    stc[9] = 1;
    stc[10] = 0;
    stc[12] = 0x40;
    stc[13] = 0;
    stc[14] = 0x7F;
    stc[15] = 0;
    stc[16] = 0;
    stc[17] = 0;
    stc[18] = 0;
    stc[19] = 0;
    pph->numuserdata = 0;
    stc[23] = 0;
    stc[25] = (int)snddefaultenvelope_AAC0;
    stc[26] = 0;
    stc[38] = 0;
    stc[39] = 0;
    stc[40] = 0;
    stc[41] = 0;
    stc[42] = 0;
    stc[28] = 0x7F;
    stc[29] = 0;
    stc[30] = 0;
    stc[31] = 0;
    stc[32] = 0;
    stc[33] = 0;
    stc[34] = 0;
    stc[35] = 0;
    stc[36] = 0;
    stc[37] = 1;
    stp[0] = 0;
    stp[2] = 1;
    stp[4] = 22050;
    stp[5] = 0;
    stp[6] = -1;
    stp[7] = -1;
    stp[8] = 0;
    stp[0x1C] = 0;
    stp[9] = 0;
    stp[29] = 0;
    stp[20] = 0;
    stp[0x1E] = 0;
    stp[21] = 0;
    stp[0x1F] = 0;
    stp[34] = 0;
    stp[38] = 0;
    stp[35] = 0;
    stp[39] = 0;
    stp[0x20] = 5;
    stp[0xC] = 8;
    moretags = 0;
    while (SNDI_gettag(&sti)) {
        if (sti.tagtype < 43) {
            stc[sti.tagtype] = sti.tagval;
            pstc[sti.tagtype] = sti.tagptr;
            if (sti.tagtype == 20) {
                pph->puserdata[pph->numuserdata] = sti.tagptr;
                pph->userdatasize[pph->numuserdata] = sti.tagsize;
                pph->numuserdata++;
            }
        } else if (sti.tagtype >= 128 && sti.tagtype < 174) {
            stp[sti.tagtype - 128] = sti.tagval;
            pstp[sti.tagtype - 128] = sti.tagptr;
            if (sti.tagtype == 152) {
                pph->ptimestretchdata[0] = sti.tagptr;
                pph->timestretchsize[0] = sti.tagsize;
            } else if (sti.tagtype == 153) {
                pph->ptimestretchdata[1] = sti.tagptr;
                pph->timestretchsize[1] = sti.tagsize;
            } else if (sti.tagtype == 154) {
                pph->ptimestretchdata[2] = sti.tagptr;
                pph->timestretchsize[2] = sti.tagsize;
            } else if (sti.tagtype == 155) {
                pph->ptimestretchdata[3] = sti.tagptr;
                pph->timestretchsize[3] = sti.tagsize;
            } else if (sti.tagtype == 164) {
                pph->ptimestretchdata[4] = sti.tagptr;
                pph->timestretchsize[4] = sti.tagsize;
            } else if (sti.tagtype == 165) {
                pph->ptimestretchdata[5] = sti.tagptr;
                pph->timestretchsize[5] = sti.tagsize;
            }
        } else if (sti.tagtype == 0xFE) {
            moretags = 1;
            break;
        }
    }
    pph->velmin = stc[1];
    pph->velmax = stc[2];
    pph->keymin = stc[3];
    pph->keymax = stc[4];
    pph->priority = stc[6];
    pph->basekey = stc[7];
    pph->releaseenvelope = stc[8];
    pph->numenvelopes = stc[9];
    pph->bendrange = stc[10];
    pph->pan = stc[12];
    pph->randpan = stc[13];
    pph->vol = stc[14];
    pph->randvol = stc[15];
    pph->detune = stc[16];
    pph->randdetune = stc[17];
    // ORIGINAL-PTR: patch header tags: a table tag's value is the table's byte offset from the tag's data
    pph->pvoltable = (char *)pstc[18] + stc[18];
    pph->fxlevel0 = stc[19];
    pph->pbendtable = (char *)pstc[23] + stc[23];
    pph->penvelope = (char *)pstc[25] + stc[25];
    pph->loopoffset[0] = stc[26];
    pph->loopoffset[1] = stc[38];
    pph->loopoffset[2] = stc[39];
    pph->loopoffset[3] = stc[40];
    pph->loopoffset[4] = stc[41];
    pph->loopoffset[5] = stc[42];
    pph->initialenvvol = stc[28];
    pph->plfovol = (char *)pstc[29] + stc[29];
    pph->lfovollength = stc[30];
    pph->lfovolrand = stc[31];
    pph->plfopitch = (char *)pstc[32] + stc[32];
    pph->lfopitchlength = stc[33];
    pph->lfopitchdepth = stc[34];
    pph->lfopitchrand = stc[35];
    pph->masterranddetune = stc[36];
    pph->panmult = stc[37];
    pph->platformver = stp[0];
    pph->numchan = stp[2];
    pph->samplerep = stp[0x20];
    pph->samplerate = stp[4];
    pph->totalframes = stp[5];
    pph->sustainstart = stp[6];
    pph->sustainend = stp[7];
    pph->rendermode = stp[0xC];
    pph->paudioramaddr = (int *)pstp[10];
    pph->sampleoffset[0] = stp[8];
    azoffsets[0] = stp[0x1C];
    pph->sampleoffset[1] = stp[9];
    azoffsets[1] = stp[29];
    pph->sampleoffset[2] = stp[20];
    azoffsets[2] = stp[0x1E];
    pph->sampleoffset[3] = stp[21];
    azoffsets[3] = stp[0x1F];
    pph->sampleoffset[4] = stp[34];
    azoffsets[4] = stp[38];
    pph->sampleoffset[5] = stp[35];
    azoffsets[5] = stp[39];
    for (i = 0; i < pph->numchan; i++) {
        if (sndgs.sso.set.outputchannels == 2 && pph->numchan == 2) {
            azoffsets[i] = 0;
        }
        pph->azimuth[i] = sndgs.srcchancfg3d[pph->numchan - 1][i] + azoffsets[i];
    }
    *pptp = sti.ptag;
    return moretags;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", SNDBANKI_findfreekey);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Returns a new patch key that no busy channel uses.
 *
 * Advances the 8-bit counter freekey (skipping 0) until no busy channel (+0x69) has that key (+0x26).
 *
 * @return the key (1..255)
 */
unsigned char SNDBANKI_findfreekey(void) {
    int i;
again:
    freekey++;
    if (freekey == 0) freekey++;
    for (i = 0; i < sndgs.voicestotal; i++) {
        if (sndgs.chan[i].status && sndgs.chan[i].patchkey == freekey) goto again;
    }
    return freekey;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", SNDBANKI_playtimbre);
#ifdef SKIP_ASM
extern int fC570_B140(int) __asm__("SNDI_pantoazimuth");
extern void fA550_B140(int) __asm__("SNDVOICEI_free");

// Locals and statement order from On Tour's PSP debug build (SNDBANKI_playtimbre, stagpat.c).
/**
 * Starts one timbre of a patch on newly allocated channels.
 *
 * For each render mode the header allows (SNDI_validrendermode) it gets a channel range (SNDPLATFORM_getvoicerange) and allocates channels
 * (SNDVOICEI_alloc). The master channel gets: built-in azimuth from the pan (random pan added, SNDI_pantoazimuth), detune
 * from base key vs key (100 cents a key) plus master and random detune, volume and bend tables, the options' volume
 * (16.16, no fade), built-in volume (patch volume + random) * velocity / 127, bend range, envelope start and first
 * step, LFO tables with random start, time and pitch multipliers, bank and patch numbers, azimuth (built-in + options)
 * and elevation, frames, sustain, sample rate, codec, channel count, render mode, per-channel azimuth offsets, dry and
 * effect levels. It then computes pitch (iSNDcalcpitch), send (SNDI_updateFxSend) and volume (func_003BA7B0) and starts the
 * voices with SNDPLATFORM_playtimbre; when that fails it frees the channels (SNDVOICEI_free) and tries the next render mode.
 *
 * @param bhandle  the bank handle
 * @param patnum  the patch number
 * @param psampledata  the bank's sample data
 * @param pspo  the play options
 * @param pph  the timbre's patch header
 * @param keynum  the key
 * @param velocity  the velocity
 * @param masterranddetune  a detune shared by all timbres of the note (cents)
 * @return the sound handle, or -9
 */
int SNDBANKI_playtimbre(int bhandle, int patnum, void *psampledata, struct SNDPLAYOPTS *pspo,
                        struct SNDIPATCHHEADER *pph, int keynum, int velocity, int masterranddetune) {
    struct CHANPUB *pv;
    int rendermodeindex;
    int rendermode;
    int minvoicerange;
    int maxvoicerange;
    int voice;
    int vol;
    int bend;
    int builtinvol;
    int fxlevel0;
    int pan;
    int handle;
    int i;
    int done;

    handle = -9;
    done = 0;
    vol = pspo->vol;
    bend = pspo->bend;
    fxlevel0 = pspo->fxlevel0;
    rendermodeindex = 0;
    while (!done) {
        rendermode = SNDI_validrendermode(&rendermodeindex, pph);
        if (!rendermode) {
            break;
        }
        SNDPLATFORM_getvoicerange(rendermode, &minvoicerange, &maxvoicerange);
        voice = SNDVOICEI_alloc(pph->numchan, pph->priority, &handle, minvoicerange, maxvoicerange);
        if (voice < 0) {
            continue;
        }
        pv = &sndgs.chan[voice];
        pan = pph->pan;
        if (pph->randpan) {
            pan += randrange(pph->randpan);
            if (pan < 0) {
                pan = 0;
            } else if (pan > 127) {
                pan = 127;
            }
        }
        pv->builtinazimuth = fC570_B140(pan);
        pv->initialdetune = ((unsigned short)pph->detune);
        pv->initialdetune = pv->initialdetune - (pph->basekey - keynum) * 100;
        if (masterranddetune) {
            pv->initialdetune = pv->initialdetune + masterranddetune;
        }
        if (pph->randdetune) {
            pv->initialdetune = pv->initialdetune + randrange(pph->randdetune);
        }
        pv->pvoltable = pph->pvoltable;
        pv->pbendtable = pph->pbendtable;
        pv->programmedVol = vol << 16;
        pv->fadePer100Hz = 0;
        builtinvol = pph->vol;
        if (pph->randvol) {
            builtinvol += randrange(pph->randvol);
        }
        if (builtinvol > 127) {
            builtinvol = 127;
        }
        if (builtinvol < 0) {
            builtinvol = 0;
        }
        builtinvol = builtinvol * velocity / 127;
        pv->builtinvol = builtinvol;
        pv->bendrange = pph->bendrange * 100;
        pv->pitchbend = bend;
        pv->paenvelope = pph->penvelope;
        pv->envvol = pph->initialenvvol << 16;
        pv->curenvelope = 0;
        pv->numenvelopes = ((unsigned char)pph->numenvelopes);
        pv->releaseenvelope = ((unsigned char)pph->releaseenvelope);
        pv->envduration = pv->paenvelope->duration;
        if (pv->envduration < 0) {
            pv->envduration = 0x7FFFFFFF;
        }
        pv->envpertick = ((pv->paenvelope->targetvol << 16) - pv->envvol) / pv->envduration;
        pv->pvollfo = pph->plfovol;
        pv->ppitchlfo = pph->plfopitch;
        pv->vollfolength = pph->lfovollength;
        pv->pitchlfolength = pph->lfopitchlength;
        pv->pitchlfodepth = ((unsigned short)pph->lfopitchdepth);
        if (pph->lfovolrand) {
            pv->curvollfoentry = iSNDrandom() % pph->lfovolrand;
        } else {
            pv->curvollfoentry = 0;
        }
        if (pph->lfopitchrand) {
            pv->curpitchlfoentry = iSNDrandom() % pph->lfopitchlength;
        } else {
            pv->curpitchlfoentry = 0;
        }
        pv->timemult = pspo->timemult;
        pv->progpitch = pspo->pitchmult;
        pv->detunepitch = 0;
        iSNDcalcpitch(voice);
        pv->bhandle = bhandle;
        pv->patnum = patnum;
        pv->azimuth = pv->builtinazimuth + pspo->azimuth;
        pv->elevation = ((unsigned short)pspo->elevation);
        pv->sustainend = pph->sustainend;
        pv->frames = pph->totalframes;
        pv->samplerate = pph->samplerate;
        pv->samplerep = pph->samplerep;
        pv->numchan = pph->numchan;
        pv->rendermode = rendermode;
        for (i = 0; i < pph->numchan; i++) {
            pv->azimuthOffsets[i] = pph->azimuth[i];
        }
        pv->drylevel = ((unsigned char)pspo->drylevel);
        pv->progfxlevel[0] = ((unsigned char)pph->fxlevel0);
        pv->fxsendlevel[0] = fxlevel0;
        SNDI_updateFxSend(0, voice);
        func_003BA7B0(voice);
        if (SNDPLATFORM_playtimbre(pph, (int)psampledata, voice, pspo->timemult, pspo->filteramount,
                                   pspo->lowpasscutoff,
                       pspo->highpasscutoff) >= 0) {
            return handle;
        }
        for (i = 0; i < pph->numchan; i++) {
            fA550_B140(sndgs.chan[voice].voices[i]);
        }
        handle = -9;
    }
    return handle;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stagpat", SNDBANKI_playpatch);
#ifdef SKIP_ASM
extern int f_8AB8_B588(int) __asm__("SNDover");

/**
 * Plays a patch: starts every timbre that matches the note's key and velocity.
 *
 * Fails with -8 for a null patch; null sample data (self) defaults to the patch. Takes the key (options +2) and
 * velocity (+3) and a fresh patch key (SNDBANKI_findfreekey), then parses the timbres (SNDI_parsetimbre); the first one's master
 * random detune is rolled once (randrange). Each timbre whose velocity and key ranges contain the note is started
 * with SNDBANKI_playtimbre and its user data sent with type 1 (SNDBANKI_userdatacallback); a failure stops the voices already started
 * (SNDstop). Voices that already ended (SNDover) are dropped; one remaining voice gets no patch key,
 * several share the new key with the last as master (+0x27).
 *
 * @param cur  the patch
 * @param bankHandle  the bank handle
 * @param patchNum  the patch number
 * @param pos  the play options
 * @return the last sound handle, -9 when nothing played, or -8
 */
int SNDBANKI_playpatch(int *self, int *cur, int bankHandle, int patchNum, signed char *pos) {
    struct SNDIPATCHHEADER rec;
    int ids[12];
    int n;
    int startedCount;
    int i;
    int k;
    char *chanEntry;
    int ret;
    int first;
    int masterDetune;
    int x;
    int y;
    int tag;
    int more;

    n = 0;
    chanEntry = 0;
    ret = -9;
    first = 0;
    masterDetune = 0;
    if (cur == 0) {
        return -8;
    }
    if (self == 0) {
        self = cur;
    }
    cur++;
    y = pos[2];
    x = pos[3];
    tag = SNDBANKI_findfreekey();
    do {
        more = SNDI_parsetimbre(&cur, &rec);
        if (!first) {
            if (rec.masterranddetune) {
                masterDetune = randrange(rec.masterranddetune);
            }
            first = 1;
        }
        if (x >= rec.velmin && x <= rec.velmax && y >= rec.keymin && y <= rec.keymax) {
            ret = SNDBANKI_playtimbre(bankHandle, patchNum, self, pos, &rec, y, x, masterDetune);
            if (ret < 0) {
                goto fail;
            }
            ids[n++] = ret;
            SNDBANKI_userdatacallback(&rec, 1);
        }
    } while (more);

    startedCount = n;
    n = 0;
    for (i = 0; i < startedCount; i++) {
        if (f_8AB8_B588(ids[i]) == 0) {
            ids[n++] = ids[i];
        }
    }
    if (n == 0) {
        goto fail;
    }
    if (n == 1) {
        k = SNDVOICEI_get(ids[0]);
        if (k >= 0) {
            chanEntry = (char*)&sndgs.chan[k];
            chanEntry[0x26] = 0;
            chanEntry[0x27] = 0;
        }
    } else {
        for (i = 0; i < n; i++) {
            k = SNDVOICEI_get(ids[i]);
            if (k >= 0) {
                chanEntry = (char*)&sndgs.chan[k];
                chanEntry[0x26] = tag;
                chanEntry[0x27] = 0;
            }
        }
        chanEntry[0x27] = 1;
    }
    return ret;
fail:
    for (i = 0; i < n; i++) {
        SNDstop(ids[i]);
    }
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", SNDI_patchtohdr);
#ifdef SKIP_ASM
/* PT / GSTR sound header parser */
extern void f_6210_B820(void *, int, int) __asm__("memset");
extern void *f_5C60_B820(int) __asm__("SNDMEMI_alloc");
extern void f_BDA0_B820(int, unsigned char *, struct SNDSAMPLEFORMAT *, struct SNDSAMPLEATTR *, struct SNDSAMPLEDESC *)
    __asm__("SNDI_patchtohdrgen");

/**
 * Reads a patch's sample format, attributes and description.
 *
 * A "GSTR" patch goes to SNDI_patchtohdrgen and sets *isGstr. Otherwise it clears the outputs, sets attribute defaults
 * (SND_attrsetdef) and format defaults (22050 Hz, 1 channel, codec 5) and reads the tags (SNDI_gettag): codec (160),
 * channels (130), rate (132), frames (133), azimuth offsets (156-159, 166, 167), time-stretch data copied into new
 * sound memory (152-155, 164, 165; SNDMEMI_alloc, Util_MemCpy), sample-data reference (138), render mode (140,
 * default 8), per-channel sample offsets (136, 137, 148, 149, 162, 163), user data (20), platform version (0x80),
 * effect level (19), bend range (10) and priority (6). Each channel gets azimuth = angle table + offset (offsets
 * ignored for stereo with 2 speakers; the angle table is sndgs.srcchancfg3d); sample offsets become bank-relative for
 * render modes 0x14 / 0 and relative to the referenced sample address for 0x308. Used by SNDBANK_readPatchHeader and the stream
 * header parser SNDSTRMI_parseheader.
 *
 * @param bank  the bank (0 for streams)
 * @param src  the patch tags
 * @param hdr  receives the sample format
 * @param out  receives the sample attributes (0x68 bytes)
 * @param extra  receives the sample description (frames, offsets)
 * @param isGstr  if not null, receives 1 for a GSTR patch, else 0
 */
void SNDI_patchtohdr(char *bank, unsigned char *src, struct SNDSAMPLEFORMAT *hdr, struct SNDSAMPLEATTR *out,
                     struct SNDSAMPLEDESC *extra, char *isGstr) {
    struct SNDTAGINFO rec;
    int vals[6];
    int n;
    int flags;
    char **ref;
    int ch;

    f_6210_B820(vals, 0, 0x18);
    n = 0;
    flags = 8;
    f_6210_B820(hdr, 0, 4);
    ref = 0;
    f_6210_B820(out, 0, 104);
    f_6210_B820(extra, 0, 0x1C);
    if (!(src[0] == 'P' && src[1] == 'T') && src[0] == 'G' && src[1] == 'S' && src[2] == 'T' && src[3] == 'R') {
        f_BDA0_B820(0, src, hdr, out, extra);
        if (isGstr) {
            *isGstr = 1;
        }
        return;
    }
    if (isGstr) {
        *isGstr = 0;
    }
    SND_attrsetdef(out);
    rec.ptag = src + 4;
    hdr->samplerate = 22050;
    hdr->channels = 1;
    hdr->samplerep = 5;
    extra->totalframes = 0;
    while (SNDI_gettag(&rec)) {
        if (rec.tagtype == 160) {
            hdr->samplerep = rec.tagval;
        } else if (rec.tagtype == 156) {
            vals[0] = rec.tagval;
        } else if (rec.tagtype == 157) {
            vals[1] = rec.tagval;
        } else if (rec.tagtype == 158) {
            vals[2] = rec.tagval;
        } else if (rec.tagtype == 159) {
            vals[3] = rec.tagval;
        } else if (rec.tagtype == 166) {
            vals[4] = rec.tagval;
        } else if (rec.tagtype == 167) {
            vals[5] = rec.tagval;
        } else if (rec.tagtype == 152) {
            out->ptsdata[0] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[0], rec.tagptr, rec.tagsize);
            out->tsdatasize[0] = rec.tagsize;
        } else if (rec.tagtype == 153) {
            out->ptsdata[1] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[1], rec.tagptr, rec.tagsize);
            out->tsdatasize[1] = rec.tagsize;
        } else if (rec.tagtype == 154) {
            out->ptsdata[2] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[2], rec.tagptr, rec.tagsize);
            out->tsdatasize[2] = rec.tagsize;
        } else if (rec.tagtype == 155) {
            out->ptsdata[3] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[3], rec.tagptr, rec.tagsize);
            out->tsdatasize[3] = rec.tagsize;
        } else if (rec.tagtype == 164) {
            out->ptsdata[4] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[4], rec.tagptr, rec.tagsize);
            out->tsdatasize[4] = rec.tagsize;
        } else if (rec.tagtype == 165) {
            out->ptsdata[5] = f_5C60_B820(rec.tagsize);
            Util_MemCpy(out->ptsdata[5], rec.tagptr, rec.tagsize);
            out->tsdatasize[5] = rec.tagsize;
        } else if (rec.tagtype == 0x80) {
            out->platformver = rec.tagval;
        } else if (rec.tagtype == 130) {
            hdr->channels = rec.tagval;
        } else if (rec.tagtype == 132) {
            hdr->samplerate = rec.tagval;
        } else if (rec.tagtype == 133) {
            extra->totalframes = rec.tagval;
        } else if (rec.tagtype == 138) {
            ref = (char **)rec.tagptr;
        } else if (rec.tagtype == 19) {
            out->fxlevel0 = rec.tagval;
        } else if (rec.tagtype == 10) {
            out->bendrange = rec.tagval;
        } else if (rec.tagtype == 0x06) {
            out->priority = rec.tagval;
        } else if (rec.tagtype == 140) {
            flags = rec.tagval;
        } else if (rec.tagtype == 136) {
            extra->psamples[0] = (void *)rec.tagval;
        } else if (rec.tagtype == 137) {
            extra->psamples[1] = (void *)rec.tagval;
        } else if (rec.tagtype == 148) {
            extra->psamples[2] = (void *)rec.tagval;
        } else if (rec.tagtype == 149) {
            extra->psamples[3] = (void *)rec.tagval;
        } else if (rec.tagtype == 162) {
            extra->psamples[4] = (void *)rec.tagval;
        } else if (rec.tagtype == 163) {
            extra->psamples[5] = (void *)rec.tagval;
        } else if (rec.tagtype == 20) {
            out->puserdata[n] = rec.tagptr;
            out->userdatasize[n] = rec.tagsize;
            n++;
        }
    }
    out->rendermode = flags;
    for (ch = hdr->channels - 1; ch >= 0; ch--) {
        if (sndgs.sso.set.outputchannels == 2 && hdr->channels == sndgs.sso.set.outputchannels) {
            vals[ch] = 0;
        }
        out->azimuth[ch] = sndgs.srcchancfg3d[hdr->channels - 1][ch] + (unsigned short)vals[ch];
        if ((out->rendermode & 0x14) || out->rendermode == 0) {
            extra->psamples[ch] = bank + (int)extra->psamples[ch];
        }
        if ((out->rendermode & 0x308) && ref) {
            if (ch == 0) {
                extra->psamples[0] = *ref;
            } else {
                extra->psamples[ch] = *ref + ((int)extra->psamples[ch] - (int)extra->psamples[0]);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/stagpat", SNDI_patchtohdrgen);
#ifdef SKIP_ASM
struct O_BDA0 { char pad[0x48]; int a[4]; int b[4]; };
extern void f_6210_BDA0(void *, int, int) __asm__("memset");
extern unsigned short D_0050ABC8_BDA0[][6] __asm__("D_0050ABC8");

/**
 * Reads a generic ("GSTR") patch's sample format, attributes and description.
 *
 * Clears the outputs, sets attribute defaults (SND_attrsetdef) and reads the tags after the 8-byte header: user data
 * (tag 20) into the attributes; platform tags (128..173) give channels (default 1), codec (default 10), rate (default
 * 48000) and frames. Render mode is 4, platform version 3, and the azimuths come from the angle table D_0050ABC8.
 * Quirk: the common-tag values and the platform-tag pointers are collected but never used.
 *
 * @param unused  unused (SNDI_patchtohdr passes 0)
 * @param src  the patch
 * @param hdr  receives the sample format
 * @param out  receives the sample attributes
 * @param extra  receives the sample description (frames first)
 */
void SNDI_patchtohdrgen(int unused, int src, unsigned char *hdr, char *out, int *extra) {
    int commonVals[43];
    int commonPtrs[43];
    int platformVals[46];
    int platformPtrs[46];
    struct SNDTAGINFO rec;
    int i;
    int k;

    k = 0;
    f_6210_BDA0(hdr, 0, 4);
    f_6210_BDA0(out, 0, 104);
    f_6210_BDA0(extra, 0, 0x1C);
    SND_attrsetdef(out);
    (*(int*)&rec.ptag) = src + 8;
    for (i = 42; i >= 0; i--) {
        commonPtrs[i] = 0;
    }
    for (i = 45; i >= 0; i--) {
        platformPtrs[i] = 0;
    }
    platformVals[2] = 1;
    platformVals[4] = 48000;
    platformVals[0x20] = 10;
    platformVals[5] = 0;
    while (SNDI_gettag(&rec) != 0) {
        if (rec.tagtype < 43) {
            commonVals[rec.tagtype] = rec.tagval;
            commonPtrs[rec.tagtype] = ((int)rec.tagptr);
            if (rec.tagtype == 20) {
                ((struct O_BDA0 *)out)->a[k] = ((int)rec.tagptr);
                ((struct O_BDA0 *)out)->b[k] = ((int)rec.tagsize);
                k++;
            }
        } else if ((unsigned int)(rec.tagtype - 0x80) >= 46) {
            if (rec.tagtype != 0xFE) {
                continue;
            }
            break;
        } else {
            platformVals[rec.tagtype - 0x80] = rec.tagval;
            platformPtrs[rec.tagtype - 0x80] = ((int)rec.tagptr);
        }
    }
    hdr[2] = platformVals[2];
    hdr[3] = platformVals[0x20];
    *(unsigned short *)hdr = platformVals[4];
    *extra = platformVals[5];
    *(short *)(out + 8) = 4;
    out[7] = 3;
    for (i = 0; i < hdr[2]; i++) {
        ((unsigned short *)(out + 0xC))[i] = D_0050ABC8_BDA0[hdr[2] - 1][i];
    }
}
#endif
