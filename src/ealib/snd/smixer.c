#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/sfilter.h"
#include "ealib/snd.h"
#include "pc_hook.h"
#include "ealib/ealib.h"
#include "ealib/mix.h"
#include "ealib/smixfx.h"
#include "ealib/system.h"
#include "ealib/pathlib.h"
#include "ealib/threads.h"
#include "libc.h"
#include "sce/eekernel.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

#include "ealib/sndftoi.h"

//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_interpolateto0);
#ifdef SKIP_ASM
// Fades a leftover level out over the first 16 samples of a buffer, then clears it.
void MIXI_interpolateto0(float *amount, float *buckets) {
    buckets[0] += *amount * (16.0f / 17.0f);
    buckets[1] += *amount * (15.0f / 17.0f);
    buckets[2] += *amount * (14.0f / 17.0f);
    buckets[3] += *amount * (13.0f / 17.0f);
    buckets[4] += *amount * (12.0f / 17.0f);
    buckets[5] += *amount * (11.0f / 17.0f);
    buckets[6] += *amount * (10.0f / 17.0f);
    buckets[7] += *amount * (9.0f / 17.0f);
    buckets[8] += *amount * (8.0f / 17.0f);
    buckets[9] += *amount * (7.0f / 17.0f);
    buckets[10] += *amount * (6.0f / 17.0f);
    buckets[11] += *amount * (5.0f / 17.0f);
    buckets[12] += *amount * (4.0f / 17.0f);
    buckets[13] += *amount * (3.0f / 17.0f);
    buckets[14] += *amount * (2.0f / 17.0f);
    buckets[15] += *amount * (1.0f / 17.0f);
    *amount = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_interpolatemix);
#ifdef SKIP_ASM
// Mixes 16 samples into a buffer while ramping the gain from one value to another.
void MIXI_interpolatemix(float *input, float *accum, float gainFrom, float gainTo) {
    float step;

    step = (gainTo - gainFrom) * (1.0f / 17.0f);
    accum[0] += input[0] * (gainFrom + step);
    accum[1] += input[1] * (gainFrom + (2.0f * step));
    accum[2] += input[2] * (gainFrom + (step * 3.0f));
    accum[3] += input[3] * (gainFrom + (step * 4.0f));
    accum[4] += input[4] * (gainFrom + (step * 5.0f));
    accum[5] += input[5] * (gainFrom + (step * 6.0f));
    accum[6] += input[6] * (gainFrom + (step * 7.0f));
    accum[7] += input[7] * (gainFrom + (step * 8.0f));
    accum[8] += input[8] * (gainFrom + (step * 9.0f));
    accum[9] += input[9] * (gainFrom + (step * 10.0f));
    accum[10] += input[10] * (gainFrom + (step * 11.0f));
    accum[11] += input[11] * (gainFrom + (step * 12.0f));
    accum[12] += input[12] * (gainFrom + (step * 13.0f));
    accum[13] += input[13] * (gainFrom + (step * 14.0f));
    accum[14] += input[14] * (gainFrom + (step * 15.0f));
    accum[15] += input[15] * (gainFrom + (step * 16.0f));
}
#endif

// Compiled out.
void SNDMIX_setmasterlowpass(float cutoff) {
}

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIXI_volramp);
#ifdef SKIP_ASM
// Plays the first 16 frames of a mixer voice while ramping its gains to their new values.
int SNDMIXI_volramp(SNDMIXVOICE *mixVoice) {
    int i;

    if (mixVoice->filterhead->filterfn(mixVoice->filterhead, 0x10, sndmix.ptempbuf[0], sndmix.ptempbuf[1], 0) <= 0) {
        for (i = 0; i < 1; i++) {
            mixVoice->wetbusgainprev[i] = mixVoice->wetbusgain[i];
        }
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            mixVoice->drybusgainprev[i] = mixVoice->drybusgain[i];
        }
        return 0;
    }
    mixVoice->lastmixed = sndmix.ptempbuf[1][15];
    // PC: an online catch-up out of sight leaves the effects' voices out of the gain ramp too (host/plat/audio.c)
    if (PC_HOOK_HANDLED(mix_voice_ramp, mixVoice)) {
        return 0x10;
    }
    for (i = 0; i < 1; i++) {
        if (sndmix.wetbuson[i] != 0) {
            if (mixVoice->wetbusgainprev[i] != mixVoice->wetbusgain[i]) {
                MIXI_interpolatemix(
                    sndmix.ptempbuf[1], MIX_fxSendBuffer.samples, mixVoice->wetbusgainprev[i], mixVoice->wetbusgain[i]);
                mixVoice->wetbusgainprev[i] = mixVoice->wetbusgain[i];
            } else if (mixVoice->wetbusgain[i] != 0.0f) {
                sndmix.mix(0x10, sndmix.ptempbuf[1], MIX_fxSendBuffer.samples, mixVoice->wetbusgain[i]);
            }
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (mixVoice->drybusgainprev[i] != mixVoice->drybusgain[i]) {
            MIXI_interpolatemix(
                    sndmix.ptempbuf[1], sndmix.pmixbuf[i], mixVoice->drybusgainprev[i], mixVoice->drybusgain[i]);
            mixVoice->drybusgainprev[i] = mixVoice->drybusgain[i];
        } else if (mixVoice->drybusgain[i] != 0.0f) {
            sndmix.mix(0x10, sndmix.ptempbuf[1], sndmix.pmixbuf[i], mixVoice->drybusgain[i]);
        }
    }
    return 0x10;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDI_New);
#ifdef SKIP_ASM
// Allocates memory for the decoder library from the sound heap (SNDMEMI_alloc).
void *SNDI_New(int size) {
    return SNDMEMI_alloc(size);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDI_Delete);
#ifdef SKIP_ASM
// Frees decoder library memory (SNDMEMI_free).
void SNDI_Delete(void *address) {
    SNDMEMI_free(address);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_create);
#ifdef SKIP_ASM
// Creates the software mixer (sndmix) from a mixer configuration.
void MIX_create(MIXCONFIG *cfg) {
    int i;
    char *pool;

    CODASetNew(SNDI_New);
    CODASetDelete(SNDI_Delete);
    for (i = 0; i < 1; i++) {
        sndmix.wetbuson[i] = 0;
    }
    sndmix.mc = *cfg;
    SNDSYS_entercritical();
    sndmixfastramleft = (unsigned int)sndgs.sso.set.fastramsize;
    pool = (char*)sndgs.sso.set.fastramaddr;
    for (i = 0; i < 2; i++) {
        if (sndmixfastramleft >= 8280) {
            sndmixfastramleft -= 8280;
            sndmix.punalignedtempbuf[i] = (float *)pool;
            sndmix.ptempbuf[i] = (float *)pool;
            pool += 0x2058;
        } else {
            sndmix.punalignedtempbuf[i] = SNDMEMI_alloc(8280);
            sndmix.ptempbuf[i] = sndmix.punalignedtempbuf[i];
        }
        while ((int)sndmix.ptempbuf[i] & 0x3F) {
            sndmix.ptempbuf[i]++;
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (sndmixfastramleft >= 2112) {
            sndmixfastramleft -= 2112;
            sndmix.punalignedmixbuf[i] = (float *)pool;
            sndmix.pmixbuf[i] = (float *)pool;
            pool += 0x840;
        } else {
            sndmix.punalignedmixbuf[i] = SNDMEMI_alloc(2112);
            sndmix.pmixbuf[i] = sndmix.punalignedmixbuf[i];
        }
        while ((int)sndmix.pmixbuf[i] & 0x3F) {
            sndmix.pmixbuf[i]++;
        }
    }
    if (sndmix.mc.inputchannels != 0) {
        sndmix.smv = SNDMEMI_alloc(sndmix.mc.inputchannels * sizeof(SNDMIXVOICE));
        memset(sndmix.smv, 0, sndmix.mc.inputchannels * sizeof(SNDMIXVOICE));
    }
    SNDSYS_leavecritical();
    MIXI_initunpack16();
    MIXI_initunpackxa();
    MIXI_initunpackmt();
    MIX_reset();
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        sndmix.outputfilterhead[i] = 0;
        SFILTER_ft16init(&sndmix.ft16s[i]);
        sndmix.ft16s[i].sfn.priority = 0;
        sndmix.ft16s[i].sfn.requester = 0;
        SFILTER_add(&sndmix.outputfilterhead[i], &sndmix.ft16s[i].sfn);
        memset(sndmix.pmixbuf[i], 0, 0x800);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_destroy);
#ifdef SKIP_ASM
// Destroys the software mixer: frees its buffers.
void MIX_destroy(void) {
    int i;
    float *buffer;
    SNDSYS_entercritical();
    if (sndmix.smv != 0) {
        SNDMEMI_free(sndmix.smv);
        sndmix.smv = 0;
    }
    for (i = 0; i < 2; i++) {
        buffer = sndmix.punalignedtempbuf[i];
        if (((unsigned int)buffer & 0x70000000) == 0x70000000) {
            sndmix.punalignedtempbuf[i] = 0;
        } else if (buffer != 0) {
            SNDMEMI_free(buffer);
            sndmix.punalignedtempbuf[i] = 0;
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        buffer = sndmix.punalignedmixbuf[i];
        if (((unsigned int)buffer & 0x70000000) == 0x70000000) {
            sndmix.punalignedmixbuf[i] = 0;
        } else if (buffer != 0) {
            SNDMEMI_free(buffer);
            sndmix.punalignedmixbuf[i] = 0;
        }
    }
    SNDMIX_setmasterlowpass(2.0f);
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_reset);
#ifdef SKIP_ASM
// Resets the mixer's output settings: the mix function to MIXI_mixScaled and the per-slice output step to 0x400
// bytes.
void MIX_reset(void) {
    sndmix.mix = MIXI_mixScaled;
    sndmix.outputframeincr = 0x400;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setresamplequality);
#ifdef SKIP_ASM
// Sets the mixer's resampling quality.
void MIX_setresamplequality(int quality) {
    sndmix.resamplequality = quality;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_playinit);
#ifdef SKIP_ASM
// Sets up a mixer voice for playback: builds its decoder and, for time-stretched sounds, a stretch filter.
void MIX_playinit(int id, int fmt, int ch, int sampleData, unsigned int loopStart, int strm, int channelCount,
                  int totalFrames,
                   int sustainStart, int sustainEnd, int u10, int u11, int platformVersion, int prio) {
    UNPACKINITPARAMS initParams;
    SNDMIXVOICE *ent;
    int n, k;

    ent = &sndmix.smv[id];
    ent->filterhead = 0;
    ent->pups = 0;
    ent->prss = 0;
    ent->plps = 0;
    ent->phps = 0;
    ent->ptss = 0;
    initParams.bits16 = 1;
    initParams.unpackgetframe = 0;
    n = -1;
    if (fmt == 8) {
        n = 0;
    } else if (fmt == 10) {
        n = 1;
    } else if (fmt == 4) {
        n = 2;
    } else if (fmt == 22) {
        n = 3;
    } else if (fmt == 16) {
        n = 4;
    } else if (fmt == 23) {
        n = 5;
    }
    if (ch == 1) {
        k = 0;
        if (sustainEnd >= 1) {
            k = 1;
        }
    } else {
        k = 2;
        if (ch != 0) {
            k = 0;
        }
    }
    if (sndmix.filterunpackinit[n][k] != 0) {
        ent->pups = SNDMEMI_alloc(sndmix.filterunpacksize[n][k]);
        initParams.psample = (void *)sampleData;
        initParams.ploopstart = (void *)loopStart;
        initParams.numchan = channelCount;
        initParams.platformver = platformVersion;
        initParams.totalframes = totalFrames;
        initParams.sustainstart = sustainStart;
        initParams.sustainend = sustainEnd;
        initParams.cpu = sndgs.cputypes;
        initParams.voice = id;
        ((SFILTERNODE *)ent->pups)->restorefn = 0;
        ((SFILTERNODE *)ent->pups)->priority = 0xF0;
        ((SFILTERNODE *)ent->pups)->requester = prio;
        sndmix.filterunpackinit[n][k](ent->pups, &initParams);
        ent->unpackgetframe = initParams.unpackgetframe;
        SFILTER_add(&ent->filterhead, ent->pups);
    }
    if (strm != 0) {
        if (ch != 0) {
            id = -1;
        }
        ent->ptss = SNDMEMI_alloc(sizeof(TIMESTRETCHSTATE));
        ent->ptss->sfn.restorefn = 0;
        ent->ptss->sfn.priority = 200;
        ent->ptss->sfn.requester = prio;
        SFILTER_timestretchinit(ent->ptss, (unsigned char *)strm, id);
        SFILTER_add(&ent->filterhead, &ent->ptss->sfn);
    }
    ent->status = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_play);
#ifdef SKIP_ASM
// Starts a mixer voice set up by MIX_playinit.
void MIX_play(int voice) {
    int i;
    int j;
    SNDMIXVOICE* voiceState;
    float *sendGain;
    float *channelGain;
    i = 0;
    voiceState = &sndmix.smv[voice];
    voiceState->lastmixed = 0.0f;
    sendGain = voiceState->wetbusgainprev;
    voiceState->gainchanged = 0;
    do {
        i -= 1;
        sendGain[0] = sendGain[1];
        sendGain++;
    } while (i >= 0);
    j = 0;
    if (sndmix.mc.outputchannels != 0) {
        channelGain = voiceState->drybusgainprev;
        do {
            j += 1;
            channelGain[0] = channelGain[6];
            channelGain++;
        } while (j < sndmix.mc.outputchannels);
    }
    voiceState->status = 2;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIXI_stop);
#ifdef SKIP_ASM
void MIXI_stop(int voice) {
    MIX_stop(voice);
    sndmix.mc.chanovercallback(voice);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_stop);
#ifdef SKIP_ASM
// Stops a mixer voice.
void MIX_stop(int idx) {
    SNDMIXVOICE *voiceState = &sndmix.smv[idx];
    int i;
    SFILTERNODE *nd;
    SFILTERNODE *next;
    for (i = 0; i < 1; i++) {
        sndmix.stoppedvoiceaccwet[i] += voiceState->wetbusgainprev[i] * voiceState->lastmixed;
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        sndmix.stoppedvoiceaccdry[i] += voiceState->drybusgainprev[i] * voiceState->lastmixed;
    }
    do {
        if (voiceState->filterhead->restorefn != 0) {
            voiceState->filterhead->restorefn(voiceState->filterhead);
        }
        nd = voiceState->filterhead;
        next = nd->pfnnext;
        SNDMEMI_free(nd);
        voiceState->filterhead = next;
    } while (next != 0);
    voiceState->status = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIX_setdrygain);
#ifdef SKIP_ASM
// Sets a mixer voice's gain for one output channel and flags the change.
void SNDMIX_setdrygain(int idx, int k, float gain) {
    sndmix.smv[idx].drybusgain[k] = gain;
    sndmix.smv[idx].gainchanged = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", SNDMIX_setwetgain);
#ifdef SKIP_ASM
// Sets a mixer voice's effect-send gain and flags the change.
void SNDMIX_setwetgain(int idx, int k, float gain) {
    sndmix.smv[idx].wetbusgain[k] = gain;
    sndmix.smv[idx].gainchanged = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_audioslice);
#ifdef SKIP_ASM
// Mixes one slice of the software mixer into the output buffers.
void MIX_audioslice(short **outs, int n) {
    SNDMIXVOICE *voiceState;
    int i;
    int j;
    int k;
    int framesLeft;
    int framesMixed;

    for (i = 0; i < 1; i++) {
        if (sndmix.wetbuson[i] != 0 && sndmix.stoppedvoiceaccwet[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix.stoppedvoiceaccwet[i], MIX_fxSendBuffer.samples);
        }
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        memset(sndmix.pmixbuf[i], 0, n * 4);
        if (sndmix.stoppedvoiceaccdry[i] != 0.0f) {
            MIXI_interpolateto0(&sndmix.stoppedvoiceaccdry[i], sndmix.pmixbuf[i]);
        }
    }
    for (j = 0; j < sndmix.mc.inputchannels; j++) {
        voiceState = &sndmix.smv[j];
        if (voiceState->status == 2) {
            if (voiceState->gainchanged != 0) {
                k = SNDMIXI_volramp(voiceState);
                voiceState->gainchanged = 0;
                framesLeft = n - k;
            } else {
                k = 0;
                framesLeft = n;
            }
            if (framesLeft != 0) {
                framesMixed = voiceState->filterhead->filterfn(voiceState->filterhead, framesLeft, sndmix.ptempbuf[0],
                                                              sndmix.ptempbuf[1], 0);
                if (framesMixed < 0) {
                    MIXI_stop(j);
                } else if (framesMixed != 0) {
                    voiceState->lastmixed = sndmix.ptempbuf[1][framesMixed - 1];
                    // PC: an online catch-up out of sight leaves the effects' voices out (host/plat/audio.c)
                    if (PC_HOOK_HANDLED(mix_voice_out, j, framesMixed, k)) {
                        continue;
                    }
                    for (i = 0; i < sndmix.mc.outputchannels; i++) {
                        if (voiceState->drybusgain[i] != 0.0f) {
                            sndmix.mix(framesMixed, sndmix.ptempbuf[1], sndmix.pmixbuf[i] + k,
                                       voiceState->drybusgain[i]);
                        }
                    }
                    for (i = 0; i < 1; i++) {
                        if (sndmix.wetbuson[i] != 0 && voiceState->wetbusgain[i] != 0.0f) {
                            sndmix.mix(framesMixed, sndmix.ptempbuf[1], MIX_fxSendBuffer.samples + k,
                                       voiceState->wetbusgain[i]);
                            MIX_fxSendBuffer.idle = 0;
                        }
                    }
                }
            }
        }
    }
    if (sndmix.fxadd != 0) {
        sndmix.fxadd(n);
    }
    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        if (sndmix.plps[i] != 0) {
            sndmix.plps[i]->sfn.filterfn(sndmix.plps[i], n, sndmix.pmixbuf[i], sndmix.ptempbuf[0], 0);
            sndmix.outputfilterhead[i]->filterfn(sndmix.outputfilterhead[i], n, sndmix.ptempbuf[0], outs[i], 0);
        } else {
            sndmix.outputfilterhead[i]->filterfn(sndmix.outputfilterhead[i], n, sndmix.pmixbuf[i], outs[i], 0);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/smixer", MIX_audio);
#ifdef SKIP_ASM
// Mixes a block of frames into the output buffers, 512 frames at a time.
void MIX_audio(short **src, int len) {
    short *buf[8];
    int i, n;

    for (i = 0; i < sndmix.mc.outputchannels; i++) {
        buf[i] = src[i];
    }
    while (len > 0) {
        MIX_audioslice(buf, len < 513 ? len : 0x200);
        for (i = 0; i < sndmix.mc.outputchannels; i++) {
            buf[i] = (short *)((char *)buf[i] + sndmix.outputframeincr);
        }
        len -= 0x200;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_getframe);
#ifdef SKIP_ASM
// Returns a mixer voice's play position in frames.
int MIX_getframe(int idx) {
    SNDMIXVOICE* voiceState = &sndmix.smv[idx];
    int (*fn)(void *) = (int (*)(void *))voiceState->unpackgetframe;
    if (fn != 0) {
        return fn(voiceState->pups);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setpitch);
#ifdef SKIP_ASM
// Sets a mixer voice's pitch, adding its resampling filter on first use.
void MIX_setpitch(int idx, int n) {
    SNDMIXVOICE *voiceState;
    if (n > 0x20000) n = 0x20000;
    voiceState = &sndmix.smv[idx];
    if (voiceState->prss == 0) {
        int big;
        voiceState->prss = SNDMEMI_alloc(sizeof(RSFSTATE));
        big = sndmix.resamplequality >= 50;
        voiceState->prss->sfn.restorefn = 0;
        voiceState->prss->sfn.priority = 160;
        voiceState->prss->sfn.requester = 0;
        SFILTER_rsfinit(voiceState->prss, sndgs.cputypes, big);
        SFILTER_add(&voiceState->filterhead, &voiceState->prss->sfn);
    }
    SFILTER_rsfsetpitch(voiceState->prss, n);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_settimemult);
#ifdef SKIP_ASM
// Sets a mixer voice's time multiplier: passes it to the voice's time-stretch node (ptss), if it has one, through
// SFILTER_timestretchsetratio.
void MIX_settimemult(int voice, int timeMult) {
    TIMESTRETCHSTATE *stretcher;
    SNDMIXVOICE *mixVoice = &sndmix.smv[voice];

    stretcher = mixVoice->ptss;
    if (stretcher != 0) {
        SFILTER_timestretchsetratio(stretcher, timeMult);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setClipFilter);
#ifdef SKIP_ASM
// Adds, updates or removes a mixer voice's clipping filter.
void MIX_setClipFilter(int voice, int level) {
    SNDMIXVOICE *voiceState = sndmix.smv + voice;
    if (level > 0) {
        if (voiceState->pclip == 0) {
            CLIPSTATE *n = SNDMEMI_alloc(sizeof(CLIPSTATE));
            voiceState->pclip = n;
            n->sfn.restorefn = 0;
            voiceState->pclip->sfn.priority = 0x78;
            SFILTER_initClip(voiceState->pclip);
            SFILTER_add(&voiceState->filterhead, &voiceState->pclip->sfn);
        }
        SFILTER_setClipLevel(voiceState->pclip, level);
        return;
    }
    if (voiceState->pclip != 0) {
        SFILTER_remove(&voiceState->filterhead, &voiceState->pclip->sfn);
        SNDMEMI_free(voiceState->pclip);
        voiceState->pclip = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_sethighpass);
#ifdef SKIP_ASM
// Sets a mixer voice's high-pass cutoff, adding or removing its high-pass filter.
void MIX_sethighpass(int voice, int cutoff) {
    int params[2];
    SNDMIXVOICE* voiceState;
    HPFSTATE *hpf;

    voiceState = &sndmix.smv[voice];
    if (cutoff > 0) {
        if (voiceState->phps == 0) {
            HPFSTATE *hpfState = SNDMEMI_alloc(sizeof(HPFSTATE));
            voiceState->phps = hpfState;
            hpfState->sfn.restorefn = 0;
            voiceState->phps->sfn.priority = 80;
            voiceState->phps->sfn.requester = 0;
            SFILTER_createHPFFIR8(voiceState->phps);
            SFILTER_add(&voiceState->filterhead, &voiceState->phps->sfn);
        }
        params[0] = cutoff << 8;
        params[1] = sndgs.sso.set.outputrate << 8;
        SFILTER_modifyHPFFIR8(voiceState->phps, params);
        return;
    }
    hpf = voiceState->phps;
    if (hpf != 0) {
        SFILTER_remove(&voiceState->filterhead, &hpf->sfn);
        SNDMEMI_free(voiceState->phps);
        voiceState->phps = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_setlowpass);
#ifdef SKIP_ASM
// Sets a mixer voice's low-pass cutoff, adding or removing its low-pass filter (EA's MIX_setlowpass).
void MIX_setlowpass(int voice, float leakage) {
    int params[3];
    SNDMIXVOICE *voiceState = &sndmix.smv[voice];

    if (leakage < 1.0f) {
        if (voiceState->plps == 0) {
            voiceState->plps = SNDMEMI_alloc(sizeof(LPFRCSTATE));
            voiceState->plps->sfn.restorefn = 0;
            voiceState->plps->sfn.priority = 40;
            voiceState->plps->sfn.requester = 0;
            SFILTER_createLPFRC(voiceState->plps);
            SFILTER_add(&voiceState->filterhead, &voiceState->plps->sfn);
        }
        params[1] = sndgs.sso.set.outputrate << 8;
        params[0] = SNDI_ftoiround(leakage * (float)sndgs.sso.set.outputrate) << 7;
        params[2] = 0x100;
        SFILTER_modifyLPFRC(voiceState->plps, params);
    } else if (voiceState->plps != 0) {
        SFILTER_remove(&voiceState->filterhead, &voiceState->plps->sfn);
        SNDMEMI_free(voiceState->plps);
        voiceState->plps = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_filteradd);
#ifdef SKIP_ASM
// Builds a custom filter for a mixer voice from a descriptor and links it into the voice's chain.
void MIX_filteradd(int voice, int channelIndex, SNDFILTERDEF *filterDesc) {
    SNDMIXVOICE *voiceState = &sndmix.smv[voice];
    SFILTERNODE *node = SNDMEMI_alloc(filterDesc->statesize);

    filterDesc->filterinit(node, filterDesc->id, channelIndex);
    node->priority = filterDesc->priority;
    node->filterfn = filterDesc->filter;
    node->restorefn = filterDesc->filterrestore;
    node->requester = 0;
    SFILTER_add(&voiceState->filterhead, node);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/smixer", MIX_filterremove);
#ifdef SKIP_ASM
// Removes the filter with a given order from a mixer voice's chain: runs its release function, unlinks it
// (SFILTER_remove) and frees it.
void MIX_filterremove(int voice, int filterOrder) {
    SNDMIXVOICE* rec = &sndmix.smv[voice];
    SFILTERNODE* node = rec->filterhead;
    void (*restore)(void *);
    do {
        if (node->priority == filterOrder) {
            restore = node->restorefn;
            if (restore != 0) {
                restore(node);
            }
            SFILTER_remove(&rec->filterhead, node);
            SNDMEMI_free(node);
            return;
        }
        node = node->pfnnext;
    } while (node != 0);
}
#endif
