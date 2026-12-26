#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/sst.h"
#include "ealib/snd.h"
#include "ealib/ealib.h"
#include "ealib/pathlib.h"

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

void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
extern void SNDMEMI_free();
extern int SNDPKTPLAY_framesoutstanding(int);
extern char D_0050AAE0_8218[] __asm__("D_0050AAE0");
void *SNDFX_getBus(int busIndex, int renderMode);
int SNDstop(int soundHandle);
int SNDVOICEI_isreserved(int voice, int voicesAllocated);
extern int SNDVOICEI_alloc_lasthandle;
short SNDVOICEI_alloc(int n, int tag, unsigned int *out, int lo, int hi);
void SNDI_updateFxSend(int busIndex, int i);
void func_003BA7B0(int chanIndex);
int iSNDdetunetolinear(int x);
void iSNDcalcpitch(int idx);
void SNDPLATFORM_getvoicerange(int renderMode, int *minVoice, int *maxVoice);
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Scans the mask table at 0x4E from *idx for an entry whose 0x71C/0xE0 bits
// match the element's flags at 0x18; returns the matching bits (0 if none).
struct G_6158 { char p[0x4C]; unsigned char n; char p1; unsigned short tbl[1]; };

extern struct G_6158 sndgs_6158 __asm__("sndgs");
int SNDI_validrendermode(int *idx, struct SNDIPATCHHEADER *patchHeader);
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_gethighchannel);
#ifdef SKIP_ASM
/**
 * Returns which of a voice's channels runs on the highest hardware voice.
 *
 * Scans the first n entries of the voice's 16-bit hardware voice list (+0x04 of its record in the D_0050AAD8 table).
 * SNDPKTPLAY_start stores the result in the packet instance (+0x42); SNDPKTPLAYI_freeframes only counts frames played on that one.
 *
 * @param voice  the voice
 * @param n  the number of channels
 * @return the channel index, or -1 when n is 0
 */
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
/**
 * Returns the bytes a packet player instance needs for its own bookkeeping: maxPackets * 32 + 156.
 *
 * That is the instance header plus one 32-byte record per packet (SNDPKTPLAY_create sizes the ring the same way). Called by
 * SNDPKTPLAY_overhead.
 *
 * @param maxPackets  the number of packets the instance can hold
 * @return the size in bytes
 */
int SNDPKTPLAYI_overhead(int maxPackets) {
    return (maxPackets << 5) + 156;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_overhead);
#ifdef SKIP_ASM
/**
 * Returns the memory a packet player instance needs: SNDPKTPLAYI_overhead's size plus the platform's (SNDPLATFORM_packetoverhead).
 *
 * Called by SNDSTRMI_create and SNDSTRM_overheadtap.
 *
 * @param maxPackets  the number of packets the instance can hold
 * @return the size in bytes
 */
int SNDPKTPLAY_overhead(int maxPackets) {
    int overhead = SNDPKTPLAYI_overhead(maxPackets);
    return overhead + SNDPLATFORM_packetoverhead();
}
#endif

#ifdef SKIP_ASM
/* sndpps: the packet player's state (SNDPACKETSTATE, ealib/snd.h): queued callbacks, then one channel per stream. */
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_create);
#ifdef SKIP_ASM
int SNDPLATFORM_packetplaycreate_6620(int, char *) __asm__("SNDPLATFORM_packetplaycreate");

/**
 * Creates a packet player instance in caller-supplied memory and returns its handle.
 *
 * Takes the first free slot of sndpps (ppc, as many as the stream limit maxstreams), lets the platform set up its
 * part at the start of the memory (SNDPLATFORM_packetplaycreate, SNDPLATFORM_packetoverhead bytes), then places the
 * instance after it: capacity (memsize - 156) / 32 packets, the callbacks and client data, no voice yet (-1). All
 * inside a critical section. Called by SNDSTRMI_create.
 *
 * @param preleasefunc  called when a packet's samples are no longer needed
 * @param pframesfunc  called as frames finish playing
 * @param pclientdata  passed back to the callbacks
 * @param pmem  the memory for the platform and the instance
 * @param memsize  its size in bytes
 * @return the handle, -9 when no slot is free, -6 when the platform part fails
 */
int SNDPKTPLAY_create(void (*preleasefunc)(int, int), void (*pframesfunc)(int, int, int), int pclientdata, char *pmem, unsigned int memsize) {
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
    if (SNDPLATFORM_packetplaycreate_6620(packetinstancehandle, pmem) < 0) {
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
extern void f_A550_6760(int) __asm__("SNDVOICEI_free");

/**
 * Starts a packet player instance playing: allocates voices and sets them up for the sample format and options.
 *
 * Resets the instance's queue from the format (one reader per channel; the attribute memory blocks become the
 * per-channel buffers freed at stop). For each render mode SNDI_validrendermode offers, it asks for the mode's voice range
 * (SNDPLATFORM_getvoicerange) and SNDVOICEI_alloc (priority 101); on success it records the voice handle and the highest channel
 * (SNDPKTPLAYI_gethighchannel), fills the channel record (levels, pitch, rate, channel count, render mode), updates pitch and volume
 * (iSNDcalcpitch, func_003BA7B0, SNDI_updateFxSend) and starts the platform player (SNDPLATFORM_packetplay). If that fails the
 * voices are freed and the next mode is tried. Called through SNDSTRMI_startstream.
 *
 * @param packetinstancehandle  the instance
 * @param pssf  the sample format (rate, channel count)
 * @param pssa  the sample attributes (levels, per-channel memory)
 * @param pspo  the play options
 * @return the sound handle, -9 when no voice could be had, or the platform's error
 */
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
            func_003BA7B0(voice);
            SNDI_updateFxSend(0, voice);
            ret = SNDPLATFORM_packetplay(packetinstancehandle, voice, pspo->timemult, pspo->filteramount,
                                         pspo->lowpasscutoff,
                              pspo->highpasscutoff, pssf, pssa);
            if (ret >= 0) {
                break;
            }
            for (i = 0; i < voicesneeded; i++) {
                f_A550_6760(sndgs.chan[voice].voices[i]);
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
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Queues a packet on a packet player instance and returns its sequence number.
 *
 * Fails when any channel already has capacity - 1 packets pending. Otherwise it writes the next ring record: the
 * sequence number, the frame count (31 bits) and its continuation flag, and one sample pointer per channel; each
 * channel's pending count, the queued frames (totalframes) and the write index (submitpacket, wrapping) advance.
 * Called by SNDSTRMI_parsedata.
 *
 * @param instanceHandle  the instance
 * @param packet  the packet
 * @return the packet's sequence number, or -13 when the ring is full
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns how many more packets a packet player instance can take: capacity - 1 - the most any channel has pending.
 *
 * Called by SNDSTRMI_service.
 *
 * @param instanceHandle  the instance
 * @return the free packet count
 */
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
/**
 * Returns the frames a packet player instance still has to play: those queued (totalframes) plus those on the voices
 * (outstandingframes).
 *
 * Called by SNDSTRMI_service, SNDSTRM_status and SFILTER_timestretch.
 *
 * @param i  the instance
 * @return the frame count
 */
int SNDPKTPLAY_framesoutstanding(int i) {
    SNDPACKETCHAN *instance = sndpps.ppc[i];
    return instance->totalframes + instance->outstandingframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_hardwareframesoutstanding);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the frames a packet player instance has handed to its voices but not yet played (outstandingframes).
 *
 * No callers.
 *
 * @param i  the instance
 * @return the frame count
 */
int SNDPKTPLAY_hardwareframesoutstanding(int i) {
    return sndpps.ppc[i]->outstandingframes;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_purge);
#ifdef SKIP_ASM
/**
 * Unsupported packet purge: always returns -15. SNDPKTPLAY_stop calls it with the full range.
 *
 * @return -15
 */
int SNDPKTPLAY_purge(void) {
    return -0xF;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAY_stop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


extern int f_6CE0_6CE8(int, int, int) __asm__("SNDPKTPLAY_purge");

/**
 * Stops a packet player instance.
 *
 * Stops its sound (SNDstop), runs the pending callbacks (SNDPKTPLAYI_flushcallbackdata), calls SNDPKTPLAY_purge over the whole range,
 * forgets the voice (-1) and frees each channel's buffer (SNDMEMI_free). Called by SNDSTRMI_service and SNDSTRM_purge.
 *
 * @param instanceHandle  the instance
 * @return 0
 */
int SNDPKTPLAY_stop(int instanceHandle) {
    SNDPACKETCHAN *instance = sndpps.ppc[instanceHandle];
    int i = 0;

    SNDstop(instance->shandle);
    SNDPKTPLAYI_flushcallbackdata();
    f_6CE0_6CE8(instanceHandle, 0, 0x7FFFFFFF);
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
typedef struct { char pad[0x304]; int arr[100]; } W_6DA0;
extern W_6DA0 sndpps_6DA0 __asm__("sndpps");

/**
 * Destroys a packet player instance: releases the platform part (SNDPLATFORM_packetplaydestroy) and frees its slot in sndpps.
 *
 * Called by SNDSTRMI_create (on failure) and SNDSTRM_destroy.
 *
 * @param instanceHandle  the instance
 * @return 0
 */
int SNDPKTPLAY_destroy(int instanceHandle) {
    SNDPLATFORM_packetplaydestroy();
    sndpps_6DA0.arr[instanceHandle] = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_get);
#ifdef SKIP_ASM
struct E_6DE0 { int pad; int len:31; int flag:1; unsigned int val[6]; };
struct Q_6DE0 {
    int pad0[2];
    volatile unsigned int wr;
    volatile unsigned int rd;
    volatile unsigned int pos[6];
    volatile short ridx[6];
    volatile short cnt[6];
    volatile short size;
    short pad42;
    volatile short widx;
    short pad46;
    volatile int a;
    volatile int b;
    int pad50;
    int flag;
    char pad58[10];
    unsigned char n;
    char pad63[0x19];
    struct E_6DE0 e[1];
};
struct Ev_6DE0 { short type; short id; int val; };
struct G_6DE0 { int count; struct Ev_6DE0 ev[0x60]; struct Q_6DE0 *q[1]; };
extern struct G_6DE0 sndpps_6DE0 __asm__("sndpps");

/**
 * Hands a channel the next packet of a packet player instance: returns its sample pointer, frame count and flag.
 *
 * First releases the oldest packet once every channel has read past it: when a release callback is set (+0x54), an
 * event (type 1, with the packet's first sample pointer) is queued in sndpps and the release index advances. Then,
 * if the channel has a packet pending, it is taken from the channel's read index; once all channels have read it, its
 * frames move from queued (+0x48) to playing (+0x4C). Called by the platform's packet players (SFILTER_unpackmtpf,
 * SFILTER_unpackpf, SFILTER_unpackxapf).
 *
 * @param id  the instance
 * @param channel  the channel
 * @param len  receives the packet's frame count
 * @param flag  receives the packet's flag bit
 * @return the samples (0xFFFFFFFF for a null pointer), or 0 when the channel has nothing pending
 */
unsigned int SNDPKTPLAYI_get(int id, int channel, int *len, int *flag) {
    struct Q_6DE0 *instance;
    struct E_6DE0 *packet;
    struct Ev_6DE0 *ev;
    int ok, ok2, i;
    unsigned int samples;

    ok = 1;
    instance = sndpps_6DE0.q[id];
    ok2 = 1;
    for (i = 0; i < instance->n; i++) {
        if (instance->pos[i] <= instance->wr) {
            ok = 0;
        }
    }
    if (ok) {
        struct E_6DE0 *w = &instance->e[instance->widx];
        if (instance->flag) {
            ev = &sndpps_6DE0.ev[sndpps_6DE0.count];
            ev->type = 1;
            ev->id = id;
            ev->val = w->val[0];
            sndpps_6DE0.count++;
        }
        instance->widx++;
        instance->wr++;
        if (instance->widx >= instance->size) {
            instance->widx = 0;
        }
    }
    if (instance->cnt[channel] == 0) {
        return 0;
    }
    packet = &instance->e[instance->ridx[channel]];
    *len = packet->len;
    *flag = packet->flag;
    instance->ridx[channel]++;
    instance->pos[channel]++;
    i = 0;
    do {
        if (instance->pos[i] <= instance->rd) {
            ok2 = 0;
        }
        i++;
    } while (ok2 == 1 && i < instance->n);
    if (ok2) {
        instance->rd++;
        instance->a -= packet->len;
        instance->b += packet->len;
    }
    if (instance->ridx[channel] >= instance->size) {
        instance->ridx[channel] = 0;
    }
    instance->cnt[channel]--;
    samples = packet->val[channel];
    return samples ? samples : 0xFFFFFFFF;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/spktplay", SNDPKTPLAYI_freeframes);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Reports frames a packet player has finished playing.
 *
 * Only the instance's highest channel (masterpacketchan, from SNDPKTPLAYI_gethighchannel) counts: the frames come off
 * the playing count (outstandingframes) and, when a frames callback is set (pframesfunc), an event (type 0, with the
 * count) is queued in sndpps. Called by SFILTER_unpackmtpf and SFILTER_unpackpf.
 *
 * @param id  the instance
 * @param channel  the channel
 * @param frames  the number of frames
 */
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
struct G_7080 { int count; struct SNDIPACKETCALLBACK ev[0x60]; struct SNDPACKETCHAN *q[1]; };
extern struct G_7080 sndpps_7080 __asm__("sndpps");

/**
 * Runs the packet player callbacks queued since the last call, then empties the queue.
 *
 * Each 8-byte event of sndpps names its instance: type 0 calls the frames callback (+0x58) with the instance, the
 * frame count and the client data; other types call the release callback (+0x54) with the samples and the client data.
 * Called by SNDDRV_thread (the sound thread) and SNDPKTPLAY_stop.
 */
void SNDPKTPLAYI_flushcallbackdata(void) {
    int i;
    for (i = 0; i < sndpps_7080.count; i++) {
        struct SNDIPACKETCALLBACK *ev = &sndpps_7080.ev[i];
        struct SNDPACKETCHAN *instance = sndpps_7080.q[ev->chan];
        if (ev->type == 0) {
            instance->pframesfunc(ev->chan, ev->u, instance->pclientdata);
        } else {
            instance->preleasefunc(ev->u, instance->pclientdata);
        }
    }
    sndpps_7080.count = 0;
}
#endif
