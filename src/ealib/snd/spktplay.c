#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/pathlib.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

#include "ealib/sndftoi.h"

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_gethighchannel);
#ifdef SKIP_ASM
// Returns which of a voice's channels runs on the highest hardware voice.
int SNDPKTPLAYI_gethighchannel(int voice, int n) {
    int best = -1;
    int idx = -1;
    int i;
    for (i = 0; i < n; i++) {
        if (best < sndgs.chan[voice].voices[i]) {
            best = sndgs.chan[voice].voices[i];
            idx = i;
        }
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_overhead);
#ifdef SKIP_ASM
// Returns the bytes a packet player instance needs for its own bookkeeping: maxPackets * 32 + 156.
int SNDPKTPLAYI_overhead(int maxPackets) {
    return (maxPackets << 5) + 156;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_overhead);
#ifdef SKIP_ASM
// Returns the memory a packet player instance needs: SNDPKTPLAYI_overhead's size plus the platform's
// (SNDPLATFORM_packetoverhead).
int SNDPKTPLAY_overhead(int maxPackets) {
    int overhead = SNDPKTPLAYI_overhead(maxPackets);
    return overhead + SNDPLATFORM_packetoverhead();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_create);
#ifdef SKIP_ASM
// Creates a packet player instance in caller-supplied memory and returns its handle.
int SNDPKTPLAY_create(void (*preleasefunc)(void *, void *), void (*pframesfunc)(int, unsigned int, void *),
                      void *pclientdata,
                      char *pmem, unsigned int memsize) {
    SNDPACKETCHAN *ppchan;
    int packetinstancehandle;
    char *pplatformmem;
    int i;

    SNDSYS_entercritical();
    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        if (sndpps.ppc[i] == 0) {
            packetinstancehandle = i;
            goto found;
        }
    }
    SNDSYS_leavecritical();
    return -9;
found:
    if (SNDPLATFORM_packetplaycreate(packetinstancehandle, pmem) < 0) {
        SNDSYS_leavecritical();
        return -6;
    }
    pplatformmem = pmem;
    pmem += SNDPLATFORM_packetoverhead();
    memsize -= SNDPLATFORM_packetoverhead();
    ppchan = (SNDPACKETCHAN *)pmem;
    ppchan->maxpackets = (memsize - 156) >> 5;
    ppchan->pplatformmem = pplatformmem;
    ppchan->preleasefunc = preleasefunc;
    ppchan->pframesfunc = pframesfunc;
    ppchan->pclientdata = pclientdata;
    ppchan->shandle = -1;
    sndpps.ppc[packetinstancehandle] = (SNDPACKETCHAN *)pmem;
    SNDSYS_leavecritical();
    return packetinstancehandle;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_start);
#ifdef SKIP_ASM
// Starts a packet player instance playing: allocates voices and sets them up for the sample format and options.
int SNDPKTPLAY_start(int packetinstancehandle, SNDSAMPLEFORMAT *pssf, SNDSAMPLEATTR *pssa, SNDPLAYOPTS *pspo) {
    SNDIPATCHHEADER ph;
    SNDPACKETCHAN *ppchan;
    int minvoicerange;
    int maxvoicerange;
    int shandle;
    int rendermodeindex = 0;
    int rendermode;
    int voice;
    int ret;
    int voicesneeded = 1;
    int i;
    int done = 0;
    struct CHANPUB *pVoice;

    voicesneeded = pssf->channels;
    ppchan = sndpps.ppc[packetinstancehandle];
    rendermodeindex = 0;
    ph.numchan = pssf->channels;
    ph.rendermode = pssa->rendermode;
    ppchan->sampleformat = *pssf;
    ppchan->lastpackethandle = 0;
    ppchan->totalframes = 0;
    ppchan->outstandingframes = 0;
    ppchan->masterCurrentPacket = 0;
    ppchan->masterReleasePacket = 0;
    ppchan->submitpacket = 0;
    ppchan->releasepacket = 0;
    for (i = 0; i < ppchan->sampleformat.channels; i++) {
        ppchan->numPacketsProcessed[i] = 0;
        ppchan->outstandingpackets[i] = 0;
        ppchan->playpacket[i] = 0;
        ppchan->ptsdata[i] = pssa->ptsdata[i];
    }
    while (!done) {
        rendermode = SNDI_validrendermode(&rendermodeindex, &ph);
        if (rendermode == 0) {
            break;
        }
        SNDPLATFORM_getvoicerange(rendermode, &minvoicerange, &maxvoicerange);
        voice = SNDVOICEI_alloc(voicesneeded, 101, &shandle, minvoicerange, maxvoicerange);
        if (voice < 0) {
            ppchan->shandle = -9;
        } else {
            ppchan->shandle = shandle;
            ppchan->masterpacketchan = SNDPKTPLAYI_gethighchannel(voice, pssf->channels);
            pVoice = &sndgs.chan[voice];
            pVoice->builtinazimuth = 0;
            pVoice->azimuth = pspo->azimuth;
            pVoice->bhandle = -1;
            pVoice->initialdetune = ((unsigned short)pssa->detune);
            pVoice->progpitch = pspo->pitchmult;
            pVoice->fadePer100Hz = 0;
            pVoice->programmedVol = pspo->vol << 16;
            pVoice->envduration = 0x7FFFFFFF;
            pVoice->envvol = 0x7F0000;
            pVoice->envpertick = 0;
            pVoice->builtinvol = ((unsigned char)pssa->vol);
            pVoice->pitchbend = ((unsigned char)pspo->bend);
            pVoice->numenvelopes = 1;
            pVoice->curenvelope = 0;
            pVoice->releaseenvelope = 0;
            pVoice->progfxlevel[0] = ((unsigned char)pssa->fxlevel0);
            pVoice->drylevel = ((unsigned char)pspo->drylevel);
            pVoice->fxsendlevel[0] = ((unsigned char)pspo->fxlevel0);
            pVoice->bendrange = pssa->bendrange * 100;
            pVoice->patchkey = 0;
            pVoice->ismaster = 0;
            (pVoice->paenvelope) = 0;
            pVoice->pvoltable = 0;
            pVoice->pbendtable = 0;
            pVoice->pvollfo = 0;
            pVoice->ppitchlfo = 0;
            for (i = 0; i < pssf->channels; i++) {
                pVoice->azimuthOffsets[i] = pssa->azimuth[i];
            }
            pVoice->frames = 0;
            pVoice->sustainend = -1;
            pVoice->samplerate = pssf->samplerate;
            pVoice->samplerep = pssf->samplerep;
            pVoice->numchan = pssf->channels;
            pVoice->rendermode = rendermode;
            pVoice->detunepitch = 0;
            iSNDcalcpitch(voice);
            iSNDcalcvol(voice);
            SNDI_updateFxSend(0, voice);
            ret = SNDPLATFORM_packetplay(packetinstancehandle, voice, pspo->timemult, pspo->filteramount,
                                         pspo->lowpasscutoff,
                              pspo->highpasscutoff, pssf, pssa);
            if (ret >= 0) {
                break;
            }
            for (i = 0; i < voicesneeded; i++) {
                SNDVOICEI_free(sndgs.chan[voice].voices[i]);
            }
            ppchan->shandle = ret;
        }
    }
    return ppchan->shandle;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_submit);
#ifdef SKIP_ASM
// Queues a packet on a packet player instance and returns its sequence number.
int SNDPKTPLAY_submit(int instanceHandle, SNDPACKET *packet)
{
  SNDPACKETCHAN *instance = sndpps.ppc[instanceHandle];
  SNDPACKETENTRY *record;
  int i;
  int packetHandle;
  for (i = 0; i < instance->sampleformat.channels; i++)
  {
    if (instance->outstandingpackets[i] >= instance->maxpackets - 1)
    {
      packetHandle = -13;
      goto done;
    }
  }

  record = &instance->pe[instance->submitpacket];
  record->numframes = packet->numframes;
  record->continuation = packet->continuation;
  record->handle = instance->lastpackethandle;
  for (i = 0; i < instance->sampleformat.channels; i++)
  {
    record->psamples[i] = packet->psamples[i];
    instance->outstandingpackets[i] += 1;
  }

  instance->totalframes += packet->numframes;
  packetHandle = instance->lastpackethandle;
  instance->lastpackethandle = instance->lastpackethandle + 1;
  instance->submitpacket = instance->submitpacket + 1;
  if (instance->submitpacket >= instance->maxpackets)
  {
    instance->submitpacket = 0;
  }
  done:
  return packetHandle;

}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_submitspace);
#ifdef SKIP_ASM
// Returns how many more packets a packet player instance can take: capacity - 1 - the most any channel has pending.
int SNDPKTPLAY_submitspace(int instanceHandle) {
    SNDPACKETCHAN *instance = sndpps.ppc[instanceHandle];
    int mostPending = 0;
    int i;
    for (i = 0; i < instance->sampleformat.channels; i++) {
        if (!(instance->outstandingpackets[i] < mostPending))
            mostPending = instance->outstandingpackets[i];
    }
    return instance->maxpackets - mostPending - 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_framesoutstanding);
#ifdef SKIP_ASM
// Returns the frames a packet player instance still has to play: those queued (totalframes) plus those on the voices
// (outstandingframes).
int SNDPKTPLAY_framesoutstanding(int i) {
    SNDPACKETCHAN *instance = sndpps.ppc[i];
    return instance->totalframes + instance->outstandingframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_hardwareframesoutstanding);
#ifdef SKIP_ASM
// Returns the frames a packet player instance has handed to its voices but not yet played (outstandingframes). No
// callers.
int SNDPKTPLAY_hardwareframesoutstanding(int i) {
    return sndpps.ppc[i]->outstandingframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_purge);
#ifdef SKIP_ASM
// Unsupported packet purge: always returns -15.
int SNDPKTPLAY_purge(int instanceHandle, int first, int last) {
    return -0xF;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_stop);
#ifdef SKIP_ASM
// Stops a packet player instance.
int SNDPKTPLAY_stop(int instanceHandle) {
    SNDPACKETCHAN *instance = sndpps.ppc[instanceHandle];
    int i = 0;

    SNDstop(instance->shandle);
    SNDPKTPLAYI_flushcallbackdata();
    SNDPKTPLAY_purge(instanceHandle, 0, 0x7FFFFFFF);
    instance->shandle = -1;

    for (; i < instance->sampleformat.channels; i++) {
        if (instance->ptsdata[i]) SNDMEMI_free(instance->ptsdata[i]);

    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_destroy);
#ifdef SKIP_ASM
// Destroys a packet player instance: releases the platform part (SNDPLATFORM_packetplaydestroy) and frees its slot in
// sndpps.
int SNDPKTPLAY_destroy(int instanceHandle) {
    SNDPLATFORM_packetplaydestroy();
    sndpps.ppc[instanceHandle] = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_get);
#ifdef SKIP_ASM
// Hands a channel the next packet of a packet player instance: returns its sample pointer, frame count and flag.
unsigned int SNDPKTPLAYI_get(int id, int channel, int *len, int *flag) {
    SNDPACKETCHAN *instance;
    SNDPACKETENTRY *packet;
    struct SNDIPACKETCALLBACK *ev;
    int ok, ok2, i;
    unsigned int samples;

    ok = 1;
    instance = sndpps.ppc[id];
    ok2 = 1;
    for (i = 0; i < instance->sampleformat.channels; i++) {
        if (instance->numPacketsProcessed[i] <= instance->masterReleasePacket) {
            ok = 0;
        }
    }
    if (ok) {
        SNDPACKETENTRY *w = &instance->pe[instance->releasepacket];
        if (instance->preleasefunc) {
            ev = &sndpps.spcb[sndpps.callbackindex];
            ev->type = 1;
            ev->chan = id;
            ev->u = (int)w->psamples[0];
            sndpps.callbackindex++;
        }
        instance->releasepacket++;
        instance->masterReleasePacket++;
        if (instance->releasepacket >= instance->maxpackets) {
            instance->releasepacket = 0;
        }
    }
    if (instance->outstandingpackets[channel] == 0) {
        return 0;
    }
    packet = &instance->pe[instance->playpacket[channel]];
    *len = packet->numframes;
    *flag = packet->continuation;
    instance->playpacket[channel]++;
    instance->numPacketsProcessed[channel]++;
    i = 0;
    do {
        if (instance->numPacketsProcessed[i] <= instance->masterCurrentPacket) {
            ok2 = 0;
        }
        i++;
    } while (ok2 == 1 && i < instance->sampleformat.channels);
    if (ok2) {
        instance->masterCurrentPacket++;
        instance->totalframes -= packet->numframes;
        instance->outstandingframes += packet->numframes;
    }
    if (instance->playpacket[channel] >= instance->maxpackets) {
        instance->playpacket[channel] = 0;
    }
    instance->outstandingpackets[channel]--;
    samples = (unsigned int)packet->psamples[channel];
    return samples ? samples : 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_freeframes);
#ifdef SKIP_ASM
// Reports frames a packet player has finished playing.
void SNDPKTPLAYI_freeframes(int id, int channel, int frames)
{
    SNDPACKETCHAN* instance = sndpps.ppc[id];
    if (channel == instance->masterpacketchan) {

        instance->outstandingframes -= frames;
        if (instance->pframesfunc) {
            SNDIPACKETCALLBACK* event = &sndpps.spcb[sndpps.callbackindex];
            event->u = frames;
            event->chan = id;
            event->type = 0;
            sndpps.callbackindex++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_flushcallbackdata);
#ifdef SKIP_ASM
// Runs the packet player callbacks queued since the last call, then empties the queue.
void SNDPKTPLAYI_flushcallbackdata(void) {
    int i;
    for (i = 0; i < sndpps.callbackindex; i++) {
        struct SNDIPACKETCALLBACK *ev = &sndpps.spcb[i];
        struct SNDPACKETCHAN *instance = sndpps.ppc[ev->chan];
        if (ev->type == 0) {
            instance->pframesfunc(ev->chan, ev->u, instance->pclientdata);
        } else {
            instance->preleasefunc((void *)ev->u, instance->pclientdata);
        }
    }
    sndpps.callbackindex = 0;
}
#endif
