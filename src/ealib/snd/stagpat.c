#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

#include "ealib/sndftoi.h"

//100%
INCLUDE_ASM("ealib/snd/stagpat", iSNDdetunetolinear);
#ifdef SKIP_ASM
// Converts a detune in cents to a 4.12 pitch multiplier.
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
// Recomputes a channel's pitch from detune, bend, pitch LFO and pitch multiplier.
void iSNDcalcpitch(int idx) {
    CHANPUB *pchan = &sndgs.chan[idx];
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
// Steps through the channels of a sound's patch-key group.
int iSNDpatchkey(int chanIndex, int *pos) {
    CHANPUB *chanEntry = &sndgs.chan[chanIndex];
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
// The index of a platform's tag in a table of them.
#define PLATFORMTAG(tag) ((tag) - kSNDTAG_PLATFORM)

// Parses one timbre of a tagged patch into a patch header.
int SNDI_parsetimbre(void **pptp, SNDIPATCHHEADER *pph) {
    int stc[kSNDTAG_NUMCOMMON];
    void *pstc[kSNDTAG_NUMCOMMON];
    int stp[PLATFORMTAG(kSNDTAG_ENDPLATFORM)];
    void *pstp[PLATFORMTAG(kSNDTAG_ENDPLATFORM)];
    int azoffsets[6];
    SNDTAGINFO sti;
    int moretags;
    int i;

    memset_call(azoffsets, 0, sizeof(azoffsets));
    sti.ptag = (unsigned char *)*pptp;
    pph->ptimbre = *pptp;
    for (i = 0; i < kSNDTAG_NUMCOMMON; i++) {
        pstc[i] = 0;
    }
    for (i = 0; i < PLATFORMTAG(kSNDTAG_ENDPLATFORM); i++) {
        pstp[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        pph->ptimestretchdata[i] = 0;
        pph->timestretchsize[i] = 0;
    }
    stc[kSNDTAG_VELMIN] = 0;
    stc[kSNDTAG_VELMAX] = 0x7F;
    stc[kSNDTAG_KEYMIN] = 0;
    stc[kSNDTAG_KEYMAX] = 0x7F;
    stc[kSNDTAG_PRIORITY] = 0;
    stc[kSNDTAG_BASEKEY] = 0x3C;
    stc[kSNDTAG_RELEASEENVELOPE] = -1;
    stc[kSNDTAG_NUMENVELOPES] = 1;
    stc[kSNDTAG_BENDRANGE] = 0;
    stc[kSNDTAG_PAN] = 0x40;
    stc[kSNDTAG_RANDPAN] = 0;
    stc[kSNDTAG_VOL] = 0x7F;
    stc[kSNDTAG_RANDVOL] = 0;
    stc[kSNDTAG_DETUNE] = 0;
    stc[kSNDTAG_RANDDETUNE] = 0;
    stc[kSNDTAG_VOLTABLE] = 0;
    stc[kSNDTAG_FXLEVEL] = 0;
    pph->numuserdata = 0;
    stc[kSNDTAG_BENDTABLE] = 0;
    stc[kSNDTAG_ENVELOPE] = (int)snddefaultenvelope;
    stc[kSNDTAG_LOOPOFFSET0] = 0;
    stc[kSNDTAG_LOOPOFFSET1] = 0;
    stc[kSNDTAG_LOOPOFFSET2] = 0;
    stc[kSNDTAG_LOOPOFFSET3] = 0;
    stc[kSNDTAG_LOOPOFFSET4] = 0;
    stc[kSNDTAG_LOOPOFFSET5] = 0;
    stc[kSNDTAG_INITIALENVVOL] = 0x7F;
    stc[kSNDTAG_LFOVOL] = 0;
    stc[kSNDTAG_LFOVOLLENGTH] = 0;
    stc[kSNDTAG_LFOVOLRAND] = 0;
    stc[kSNDTAG_LFOPITCH] = 0;
    stc[kSNDTAG_LFOPITCHLENGTH] = 0;
    stc[kSNDTAG_LFOPITCHDEPTH] = 0;
    stc[kSNDTAG_LFOPITCHRAND] = 0;
    stc[kSNDTAG_MASTERRANDDETUNE] = 0;
    stc[kSNDTAG_PANMULT] = 1;
    stp[PLATFORMTAG(kSNDTAG_PLATFORMVER)] = 0;
    stp[PLATFORMTAG(kSNDTAG_CHANNELS)] = 1;
    stp[PLATFORMTAG(kSNDTAG_SAMPLERATE)] = 22050;
    stp[PLATFORMTAG(kSNDTAG_TOTALFRAMES)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SUSTAINSTART)] = -1;
    stp[PLATFORMTAG(kSNDTAG_SUSTAINEND)] = -1;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES0)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH0)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES1)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH1)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES2)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH2)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES3)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH3)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES4)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH4)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLES5)] = 0;
    stp[PLATFORMTAG(kSNDTAG_AZIMUTH5)] = 0;
    stp[PLATFORMTAG(kSNDTAG_SAMPLEREP)] = 5;
    stp[PLATFORMTAG(kSNDTAG_RENDERMODE)] = 8;
    moretags = 0;
    while (SNDI_gettag(&sti)) {
        if (sti.tagtype < kSNDTAG_NUMCOMMON) {
            stc[sti.tagtype] = sti.tagval;
            pstc[sti.tagtype] = sti.tagptr;
            if (sti.tagtype == kSNDTAG_USERDATA) {
                pph->puserdata[pph->numuserdata] = sti.tagptr;
                pph->userdatasize[pph->numuserdata] = sti.tagsize;
                pph->numuserdata++;
            }
        } else if (sti.tagtype >= kSNDTAG_PLATFORM && sti.tagtype < kSNDTAG_ENDPLATFORM) {
            stp[PLATFORMTAG(sti.tagtype)] = sti.tagval;
            pstp[PLATFORMTAG(sti.tagtype)] = sti.tagptr;
            if (sti.tagtype == kSNDTAG_TIMESTRETCH0) {
                pph->ptimestretchdata[0] = sti.tagptr;
                pph->timestretchsize[0] = sti.tagsize;
            } else if (sti.tagtype == kSNDTAG_TIMESTRETCH1) {
                pph->ptimestretchdata[1] = sti.tagptr;
                pph->timestretchsize[1] = sti.tagsize;
            } else if (sti.tagtype == kSNDTAG_TIMESTRETCH2) {
                pph->ptimestretchdata[2] = sti.tagptr;
                pph->timestretchsize[2] = sti.tagsize;
            } else if (sti.tagtype == kSNDTAG_TIMESTRETCH3) {
                pph->ptimestretchdata[3] = sti.tagptr;
                pph->timestretchsize[3] = sti.tagsize;
            } else if (sti.tagtype == kSNDTAG_TIMESTRETCH4) {
                pph->ptimestretchdata[4] = sti.tagptr;
                pph->timestretchsize[4] = sti.tagsize;
            } else if (sti.tagtype == kSNDTAG_TIMESTRETCH5) {
                pph->ptimestretchdata[5] = sti.tagptr;
                pph->timestretchsize[5] = sti.tagsize;
            }
        } else if (sti.tagtype == kSNDTAG_NEXTTIMBRE) {
            moretags = 1;
            break;
        }
    }
    pph->velmin = stc[kSNDTAG_VELMIN];
    pph->velmax = stc[kSNDTAG_VELMAX];
    pph->keymin = stc[kSNDTAG_KEYMIN];
    pph->keymax = stc[kSNDTAG_KEYMAX];
    pph->priority = stc[kSNDTAG_PRIORITY];
    pph->basekey = stc[kSNDTAG_BASEKEY];
    pph->releaseenvelope = stc[kSNDTAG_RELEASEENVELOPE];
    pph->numenvelopes = stc[kSNDTAG_NUMENVELOPES];
    pph->bendrange = stc[kSNDTAG_BENDRANGE];
    pph->pan = stc[kSNDTAG_PAN];
    pph->randpan = stc[kSNDTAG_RANDPAN];
    pph->vol = stc[kSNDTAG_VOL];
    pph->randvol = stc[kSNDTAG_RANDVOL];
    pph->detune = stc[kSNDTAG_DETUNE];
    pph->randdetune = stc[kSNDTAG_RANDDETUNE];
    // ORIGINAL-PTR: patch header tags: a table tag's value is the table's byte offset from the tag's data
    pph->pvoltable = (char *)pstc[kSNDTAG_VOLTABLE] + stc[kSNDTAG_VOLTABLE];
    pph->fxlevel0 = stc[kSNDTAG_FXLEVEL];
    pph->pbendtable = (char *)pstc[kSNDTAG_BENDTABLE] + stc[kSNDTAG_BENDTABLE];
    pph->penvelope = (char *)pstc[kSNDTAG_ENVELOPE] + stc[kSNDTAG_ENVELOPE];
    pph->loopoffset[0] = stc[kSNDTAG_LOOPOFFSET0];
    pph->loopoffset[1] = stc[kSNDTAG_LOOPOFFSET1];
    pph->loopoffset[2] = stc[kSNDTAG_LOOPOFFSET2];
    pph->loopoffset[3] = stc[kSNDTAG_LOOPOFFSET3];
    pph->loopoffset[4] = stc[kSNDTAG_LOOPOFFSET4];
    pph->loopoffset[5] = stc[kSNDTAG_LOOPOFFSET5];
    pph->initialenvvol = stc[kSNDTAG_INITIALENVVOL];
    pph->plfovol = (char *)pstc[kSNDTAG_LFOVOL] + stc[kSNDTAG_LFOVOL];
    pph->lfovollength = stc[kSNDTAG_LFOVOLLENGTH];
    pph->lfovolrand = stc[kSNDTAG_LFOVOLRAND];
    pph->plfopitch = (char *)pstc[kSNDTAG_LFOPITCH] + stc[kSNDTAG_LFOPITCH];
    pph->lfopitchlength = stc[kSNDTAG_LFOPITCHLENGTH];
    pph->lfopitchdepth = stc[kSNDTAG_LFOPITCHDEPTH];
    pph->lfopitchrand = stc[kSNDTAG_LFOPITCHRAND];
    pph->masterranddetune = stc[kSNDTAG_MASTERRANDDETUNE];
    pph->panmult = stc[kSNDTAG_PANMULT];
    pph->platformver = stp[PLATFORMTAG(kSNDTAG_PLATFORMVER)];
    pph->numchan = stp[PLATFORMTAG(kSNDTAG_CHANNELS)];
    pph->samplerep = stp[PLATFORMTAG(kSNDTAG_SAMPLEREP)];
    pph->samplerate = stp[PLATFORMTAG(kSNDTAG_SAMPLERATE)];
    pph->totalframes = stp[PLATFORMTAG(kSNDTAG_TOTALFRAMES)];
    pph->sustainstart = stp[PLATFORMTAG(kSNDTAG_SUSTAINSTART)];
    pph->sustainend = stp[PLATFORMTAG(kSNDTAG_SUSTAINEND)];
    pph->rendermode = stp[PLATFORMTAG(kSNDTAG_RENDERMODE)];
    pph->paudioramaddr = (int *)pstp[PLATFORMTAG(kSNDTAG_SAMPLEADDRESS)];
    pph->sampleoffset[0] = stp[PLATFORMTAG(kSNDTAG_SAMPLES0)];
    azoffsets[0] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH0)];
    pph->sampleoffset[1] = stp[PLATFORMTAG(kSNDTAG_SAMPLES1)];
    azoffsets[1] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH1)];
    pph->sampleoffset[2] = stp[PLATFORMTAG(kSNDTAG_SAMPLES2)];
    azoffsets[2] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH2)];
    pph->sampleoffset[3] = stp[PLATFORMTAG(kSNDTAG_SAMPLES3)];
    azoffsets[3] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH3)];
    pph->sampleoffset[4] = stp[PLATFORMTAG(kSNDTAG_SAMPLES4)];
    azoffsets[4] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH4)];
    pph->sampleoffset[5] = stp[PLATFORMTAG(kSNDTAG_SAMPLES5)];
    azoffsets[5] = stp[PLATFORMTAG(kSNDTAG_AZIMUTH5)];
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
// Returns a new patch key that no busy channel uses.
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
// Starts one timbre of a patch on newly allocated channels.
int SNDBANKI_playtimbre(int bhandle, int patnum, void *psampledata, SNDPLAYOPTS *pspo,
                        SNDIPATCHHEADER *pph, int keynum, int velocity, int masterranddetune) {
    CHANPUB *pv;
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
        pv->builtinazimuth = SNDI_pantoazimuth(pan);
        pv->initialdetune = pph->detune;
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
        pv->numenvelopes = pph->numenvelopes;
        pv->releaseenvelope = pph->releaseenvelope;
        pv->envduration = pv->paenvelope->duration;
        if (pv->envduration < 0) {
            pv->envduration = 0x7FFFFFFF;
        }
        pv->envpertick = ((pv->paenvelope->targetvol << 16) - pv->envvol) / pv->envduration;
        pv->pvollfo = pph->plfovol;
        pv->ppitchlfo = pph->plfopitch;
        pv->vollfolength = pph->lfovollength;
        pv->pitchlfolength = pph->lfopitchlength;
        pv->pitchlfodepth = pph->lfopitchdepth;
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
        pv->elevation = pspo->elevation;
        pv->sustainend = pph->sustainend;
        pv->frames = pph->totalframes;
        pv->samplerate = pph->samplerate;
        pv->samplerep = pph->samplerep;
        pv->numchan = pph->numchan;
        pv->rendermode = rendermode;
        for (i = 0; i < pph->numchan; i++) {
            pv->azimuthOffsets[i] = pph->azimuth[i];
        }
        pv->drylevel = pspo->drylevel;
        pv->progfxlevel[0] = pph->fxlevel0;
        pv->fxsendlevel[0] = fxlevel0;
        SNDI_updateFxSend(0, voice);
        iSNDcalcvol(voice);
        if (SNDPLATFORM_playtimbre(pph, (int)psampledata, voice, pspo->timemult, pspo->filteramount,
                                   pspo->lowpasscutoff,
                       pspo->highpasscutoff) >= 0) {
            return handle;
        }
        for (i = 0; i < pph->numchan; i++) {
            SNDVOICEI_free(sndgs.chan[voice].voices[i]);
        }
        handle = -9;
    }
    return handle;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/stagpat", SNDBANKI_playpatch);
#ifdef SKIP_ASM
// Plays a patch: starts every timbre that matches the note's key and velocity.
int SNDBANKI_playpatch(void *samples, TAGGEDPATCH *patch, int bankHandle, int patchNum, SNDPLAYOPTS *playOpts) {
    SNDIPATCHHEADER rec;
    int ids[12];
    int n;
    int startedCount;
    int i;
    int k;
    CHANPUB *channel;
    int ret;
    int first;
    int masterDetune;
    int velocity;
    int key;
    int tag;
    int more;

    n = 0;
    channel = 0;
    ret = -9;
    first = 0;
    masterDetune = 0;
    if (patch == 0) {
        return -8;
    }
    if (samples == 0) {
        samples = patch;
    }
    patch = (TAGGEDPATCH *)&patch->hdrsize;         // the tags
    key = playOpts->keynum;
    velocity = playOpts->velocity;
    tag = SNDBANKI_findfreekey();
    do {
        more = SNDI_parsetimbre((void **)&patch, &rec);
        if (!first) {
            if (rec.masterranddetune) {
                masterDetune = randrange(rec.masterranddetune);
            }
            first = 1;
        }
        if (velocity >= rec.velmin && velocity <= rec.velmax && key >= rec.keymin && key <= rec.keymax) {
            ret = SNDBANKI_playtimbre(bankHandle, patchNum, samples, playOpts, &rec, key, velocity, masterDetune);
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
        if (SNDover(ids[i]) == 0) {
            ids[n++] = ids[i];
        }
    }
    if (n == 0) {
        goto fail;
    }
    if (n == 1) {
        k = SNDVOICEI_get(ids[0]);
        if (k >= 0) {
            channel = &sndgs.chan[k];
            channel->patchkey = 0;
            channel->ismaster = 0;
        }
    } else {
        for (i = 0; i < n; i++) {
            k = SNDVOICEI_get(ids[i]);
            if (k >= 0) {
                channel = &sndgs.chan[k];
                channel->patchkey = tag;
                channel->ismaster = 0;
            }
        }
        channel->ismaster = 1;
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
// Reads a patch's sample format, attributes and description.
void SNDI_patchtohdr(void *bank, TAGGEDPATCH *patch, SNDSAMPLEFORMAT *hdr, SNDSAMPLEATTR *out,
                     SNDSAMPLEDESC *extra, char *isGstr) {
    unsigned char *src = (unsigned char *)patch;
    SNDTAGINFO rec;
    int vals[6];
    int n;
    int flags;
    char **ref;
    int ch;

    memset_call(vals, 0, sizeof(vals));
    n = 0;
    flags = 8;
    memset_call(hdr, 0, sizeof(*hdr));
    ref = 0;
    memset_call(out, 0, sizeof(*out));
    memset_call(extra, 0, sizeof(*extra));
    if (!(src[0] == 'P' && src[1] == 'T') && src[0] == 'G' && src[1] == 'S' && src[2] == 'T' && src[3] == 'R') {
        SNDI_patchtohdrgen(0, patch, hdr, out, extra);
        if (isGstr) {
            *isGstr = 1;
        }
        return;
    }
    if (isGstr) {
        *isGstr = 0;
    }
    SND_attrsetdef(out);
    rec.ptag = (unsigned char *)patch + 4;
    hdr->samplerate = 22050;
    hdr->channels = 1;
    hdr->samplerep = 5;
    extra->totalframes = 0;
    while (SNDI_gettag(&rec)) {
        if (rec.tagtype == kSNDTAG_SAMPLEREP) {
            hdr->samplerep = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH0) {
            vals[0] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH1) {
            vals[1] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH2) {
            vals[2] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH3) {
            vals[3] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH4) {
            vals[4] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_AZIMUTH5) {
            vals[5] = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH0) {
            out->ptsdata[0] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[0], rec.tagptr, rec.tagsize);
            out->tsdatasize[0] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH1) {
            out->ptsdata[1] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[1], rec.tagptr, rec.tagsize);
            out->tsdatasize[1] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH2) {
            out->ptsdata[2] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[2], rec.tagptr, rec.tagsize);
            out->tsdatasize[2] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH3) {
            out->ptsdata[3] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[3], rec.tagptr, rec.tagsize);
            out->tsdatasize[3] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH4) {
            out->ptsdata[4] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[4], rec.tagptr, rec.tagsize);
            out->tsdatasize[4] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_TIMESTRETCH5) {
            out->ptsdata[5] = SNDMEMI_alloc(rec.tagsize);
            Util_MemCpy(out->ptsdata[5], rec.tagptr, rec.tagsize);
            out->tsdatasize[5] = rec.tagsize;
        } else if (rec.tagtype == kSNDTAG_PLATFORMVER) {
            out->platformver = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_CHANNELS) {
            hdr->channels = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLERATE) {
            hdr->samplerate = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_TOTALFRAMES) {
            extra->totalframes = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLEADDRESS) {
            ref = (char **)rec.tagptr;
        } else if (rec.tagtype == kSNDTAG_FXLEVEL) {
            out->fxlevel0 = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_BENDRANGE) {
            out->bendrange = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_PRIORITY) {
            out->priority = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_RENDERMODE) {
            flags = rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES0) {
            extra->psamples[0] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES1) {
            extra->psamples[1] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES2) {
            extra->psamples[2] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES3) {
            extra->psamples[3] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES4) {
            extra->psamples[4] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_SAMPLES5) {
            extra->psamples[5] = (void *)rec.tagval;
        } else if (rec.tagtype == kSNDTAG_USERDATA) {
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
            extra->psamples[ch] = (char *)bank + (int)extra->psamples[ch];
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
// Reads a generic ("GSTR") patch's sample format, attributes and description. Quirk: the common-tag values and the
// platform-tag pointers are collected but never used.
void SNDI_patchtohdrgen(int unused, TAGGEDPATCH *patch, SNDSAMPLEFORMAT *hdr, SNDSAMPLEATTR *out,
                        SNDSAMPLEDESC *extra) {
    int commonVals[kSNDTAG_NUMCOMMON];
    void *commonPtrs[kSNDTAG_NUMCOMMON];
    int platformVals[PLATFORMTAG(kSNDTAG_ENDPLATFORM)];
    void *platformPtrs[PLATFORMTAG(kSNDTAG_ENDPLATFORM)];
    SNDTAGINFO rec;
    int i;
    int k;

    k = 0;
    memset_call(hdr, 0, sizeof(*hdr));
    memset_call(out, 0, sizeof(*out));
    memset_call(extra, 0, sizeof(*extra));
    SND_attrsetdef(out);
    rec.ptag = (unsigned char *)patch + 8;
    for (i = kSNDTAG_NUMCOMMON - 1; i >= 0; i--) {
        commonPtrs[i] = 0;
    }
    for (i = PLATFORMTAG(kSNDTAG_ENDPLATFORM) - 1; i >= 0; i--) {
        platformPtrs[i] = 0;
    }
    platformVals[PLATFORMTAG(kSNDTAG_CHANNELS)] = 1;
    platformVals[PLATFORMTAG(kSNDTAG_SAMPLERATE)] = 48000;
    platformVals[PLATFORMTAG(kSNDTAG_SAMPLEREP)] = 10;
    platformVals[PLATFORMTAG(kSNDTAG_TOTALFRAMES)] = 0;
    while (SNDI_gettag(&rec) != 0) {
        if (rec.tagtype < kSNDTAG_NUMCOMMON) {
            commonVals[rec.tagtype] = rec.tagval;
            commonPtrs[rec.tagtype] = rec.tagptr;
            if (rec.tagtype == kSNDTAG_USERDATA) {
                out->puserdata[k] = rec.tagptr;
                out->userdatasize[k] = rec.tagsize;
                k++;
            }
        } else if ((unsigned int)PLATFORMTAG(rec.tagtype) >= PLATFORMTAG(kSNDTAG_ENDPLATFORM)) {
            if (rec.tagtype != kSNDTAG_NEXTTIMBRE) {
                continue;
            }
            break;
        } else {
            platformVals[PLATFORMTAG(rec.tagtype)] = rec.tagval;
            platformPtrs[PLATFORMTAG(rec.tagtype)] = rec.tagptr;
        }
    }
    hdr->channels = platformVals[PLATFORMTAG(kSNDTAG_CHANNELS)];
    hdr->samplerep = platformVals[PLATFORMTAG(kSNDTAG_SAMPLEREP)];
    hdr->samplerate = platformVals[PLATFORMTAG(kSNDTAG_SAMPLERATE)];
    extra->totalframes = platformVals[PLATFORMTAG(kSNDTAG_TOTALFRAMES)];
    out->rendermode = 4;
    out->platformver = 3;
    for (i = 0; i < hdr->channels; i++) {
        out->azimuth[i] = sndgs.srcchancfg3d[hdr->channels - 1][i];
    }
}
#endif
