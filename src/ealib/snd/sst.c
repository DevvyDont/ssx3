#include "common.h"
#include "ealib/sst.h"
#include "ealib/snd.h"
#include "ealib/stream.h"
#include "libc.h"
#include "fakematch.h"

#ifdef SKIP_ASM
void SNDSYS_entercritical(void);
void SNDSYS_leavecritical(void);
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_startstream);
#ifdef SKIP_ASM
/**
 * Starts a stream's voice with its current format and header.
 *
 * Gets a voice from SNDPKTPLAY_start (packetinstancehandle, cursf, cursa, po) into shandle, adds the first filter
 * definition with SNDCTRL_filteradd when its filter function is set, and sets the state to 1 (playing). Quirk: the
 * filter loop runs exactly once.
 *
 * @param stream  the stream
 */
void SNDSTRMI_startstream(SNDSTREAMCHANNEL *stream) {
    int i = 0;
    stream->shandle = SNDPKTPLAY_start(stream->packetinstancehandle, &stream->cursf, &stream->cursa, &stream->po);
    do {
        if (stream->filter[i].filter != 0) {
            SNDCTRL_filteradd(stream->shandle, &stream->filter[i]);
        }
        i++;
    } while (i == 0);
    stream->state = 1;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_calcdatarate);
#ifdef SKIP_ASM
/**
 * Returns a sample format's data rate in bytes per second.
 *
 * rate * channels * ratio / 256, the ratio depending on the codec byte (+3): 5 gives 146, 10 gives 136, 4 gives 51, 22
 * gives 102, 8 gives 512 (16-bit PCM); codecs 16 and 23 return channels * 8; others 0.
 *
 * @param sampleFormat  rate (u16), channels, codec
 * @return bytes per second
 */
int SNDSTRMI_calcdatarate(unsigned char *sampleFormat) {
    int ratio = 0;
    int w = *(unsigned short *)sampleFormat;
    int numChannels = sampleFormat[2];
    int sampleRep = sampleFormat[3];
    w = w * numChannels;
    if (sampleRep == 5) ratio = 146;
    else if (sampleRep == 10) ratio = 136;
    else if (sampleRep == 4) ratio = 51;
    else if (sampleRep == 22) ratio = 102;
    else if (sampleRep == 8) ratio = 0x200;
    else if (sampleRep == 16) return numChannels << 3;
    else if (sampleRep == 23) return numChannels << 3;
    return (w * ratio) >> 8;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_destroyall);
#ifdef SKIP_ASM
extern void SNDSTRM_destroy_view(int) __asm__("SNDSTRM_destroy");

/**
 * Destroys every stream (SNDSTRM_destroy on each).
 *
 * The stream count is the byte at +0x46 of the sound driver state sndgs.
 *
 * @return 0
 */
int SNDSTRMI_destroyall(void) {
    int i;

    i = 0;
    if (sndgs.sso.set.maxstreams != 0) {
        do {
            SNDSTRM_destroy_view(i);
            i += 1;
        } while (i < (int)sndgs.sso.set.maxstreams);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_getstreamptr);
#ifdef SKIP_ASM
extern SNDSTREAMCHANNEL *sndss[];

/**
 * Returns the stream for a stream slot number.
 *
 * Looks the slot up in sndss; the count is sndgs.sso.set.maxstreams.
 *
 * @param slotNum  the slot number (low byte of a stream handle)
 * @return the stream, or 0 when out of range
 */
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr(int slotNum) {
    if (slotNum >= sndgs.sso.set.maxstreams || slotNum < 0) {
        return 0;
    }
    return sndss[slotNum];
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_removerequest);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern SNDSTREAMCHANNEL *sndss_6A70[] __asm__("sndss");
extern SNDSTREAMREQUEST *SNDSTRMI_getrequestptr_6A70(int) __asm__("SNDSTRMI_getrequestptr");
extern void SNDLINKI_push_6A70(SNDLINKLIST *, SNDSTREAMREQUEST *) __asm__("SNDLINKI_push");
/**
 * Retires a stream request: unlinks it from the queue and returns it to the free list.
 *
 * The stream is chosen by the handle's low byte; the request comes from SNDSTRMI_getrequestptr. It is removed from the queued
 * list (allocatedrequests, SNDLINKI_remove), added to the free list (freerequests, SNDLINKI_push) and cleared as the
 * current one (parsingrequest).
 *
 * @param requestHandle  the request handle
 */
void SNDSTRMI_removerequest(int requestHandle) {
    SNDSTREAMCHANNEL *stream = sndss_6A70[requestHandle & 0xFF];
    SNDSTREAMREQUEST *request = SNDSTRMI_getrequestptr_6A70(requestHandle);
    SNDLINKI_remove(&stream->allocatedrequests, request);
    SNDLINKI_push_6A70(&stream->freerequests, request);
    if (stream->parsingrequest == request) stream->parsingrequest = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_releasecallback);
#ifdef SKIP_ASM
extern SNDSTREAMCHANNEL *sndss_6AD8[] __asm__("sndss");

/**
 * Gives a played stream data block back to its stream's file queue.
 *
 * The block's header pointer sits just before the samples; its first byte is the stream slot. Calls STREAM_release with
 * that stream's file queue (streamhandle).
 *
 * @param samples  the sample data pointer
 */
void SNDSTRMI_releasecallback(void *samples) {
    // ORIGINAL-PTR: stream chunk data: the chunk's header pointer is stored in the word just before its samples
    unsigned char *chunkHdr = ((unsigned char **)samples)[-1];
    STREAM_release(sndss_6AD8[*chunkHdr]->streamhandle, chunkHdr);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_framescallback);
#ifdef SKIP_ASM
/**
 * Advances a stream's requests by the amount just played and retires finished ones.
 *
 * Adds the amount to the current request's position and takes it off its remainder; a request whose position reaches
 * its end is retired with SNDSTRMI_removerequest, and any overflow carries on to the next request. After 200 passes it retires
 * the current request and stops.
 *
 * @param packetChan  unused
 * @param n  the amount played
 * @param stream  the stream
 */
void SNDSTRMI_framescallback(int packetChan, unsigned int n, struct SNDSTREAMCHANNEL *stream) {
    unsigned int rem = 0;
    int i = 0;
    while (1) {
        struct SNDSTREAMREQUEST *request;
        i++;
        request = (struct SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        if (i >= 201) {
            SNDSTRMI_removerequest(request->sndrequesthandle);
            return;
        }
        if (request->outstandingframes < n) {
            rem = n - request->outstandingframes;
            n -= rem;
        }
        request->currentframe += n;
        request->outstandingframes -= n;
        if (request->currentframe >= ((volatile unsigned int)request->totalframes)) {
            SNDSTRMI_removerequest(request->sndrequesthandle);
        }
        if (rem == 0) return;
        n = rem;
        rem = 0;
    }
}
#endif

#ifdef SKIP_ASM
/* sndss: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. Shared by SNDSTRMI_parseheader .. SNDSTRM_setFxLevel. */
struct sA0A0Node {                  /* 0x28: a queued stream request */
    struct sA0A0Node *f00;          /* next */
    int f04;
    int f08;
    volatile int f0C;               /* handle */
    volatile unsigned int f10;
    volatile unsigned int f14;
    volatile unsigned int f18;
    volatile unsigned int f1C;
    volatile int f20;
    unsigned char f24;
    char f25[0x28 - 0x25];
};
struct sA0A0Fmt {                   /* 4 bytes, copied as a whole: rate (u16), channels, codec (SNDSTRMI_calcdatarate) */
    unsigned char b[4];
};
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_parseheader);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss_6BD0: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */

extern struct SNDSTREAMCHANNEL *sndss_6BD0[32] __asm__("sndss");

// (prototype from their definition at line 2237)

// (prototype from their definition at line 2257)


/**
 * Parses a stream header chunk ("SCHl") for the next queued request and starts or switches the stream.
 *
 * Moves the current request (parsingrequest) to the next queued one, parses the chunk into the next format and header
 * with SNDI_patchtohdr, sends pending user-data markers (type 3, with the request handle) to the user-data clients,
 * gives the chunk back to the file queue (STREAM_release) and stores the request's data rate (SNDSTRMI_calcdatarate).
 * When the new format or header differs (memcmp) and a stream is already running it sets state 2 (switch pending) and
 * returns; otherwise the next format becomes current and, unless it is playing, the stream starts
 * (SNDSTRMI_startstream).
 *
 * Streams live in sndss (SNDSTREAMCHANNEL, 0x138 bytes each). Requests are linked through their first member (node),
 * so a list link is the request itself.
 *
 * @param streamSlot  the stream slot
 * @param chunk  the header chunk
 * @return 0
 */
int SNDSTRMI_parseheader(int streamSlot, int *chunk) {
    struct SNDSTREAMCHANNEL *stream = sndss_6BD0[streamSlot];
    SNDSTREAMREQUEST *n;
    SNDSAMPLEDESC desc;
    SNDUSERDATAMSG ev;
    int i = 0;
    int j;

    if (stream->parsingrequest == 0) {
        stream->parsingrequest = (SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
    } else {
        stream->parsingrequest = (SNDSTREAMREQUEST *)stream->parsingrequest->node.pnext;
    }
    n = (SNDSTREAMREQUEST *)stream->parsingrequest;
    SNDI_patchtohdr(0, chunk + 2, &stream->newsf, &stream->newsa, &desc, (unsigned char *)&n->isgeneric);
    n->totalframes = desc.totalframes;
    n->continuation = 0;
    while (stream->newsa.puserdata[i] != 0) {
        ev.type = 3;
        ev.pdata = stream->newsa.puserdata[i];
        ev.size = stream->newsa.userdatasize[i];
        ev.handle = n->sndrequesthandle;
        stream->newsa.puserdata[i] = 0;
        stream->newsa.userdatasize[i++] = 0;
        for (j = 0; j < sndgs.numuserdataclients; j++) {
            sndgs.userdataclient[j](&ev);
        }
    }
    STREAM_release(stream->streamhandle, chunk);
    n->avgdatarate = SNDSTRMI_calcdatarate((unsigned char *)&stream->newsf);
    if (memcmp(&stream->cursf, &stream->newsf, 4) != 0 || memcmp(&stream->cursa, &stream->newsa, 104) != 0
        || stream->newsa.ptsdata[0] != 0) {
        if (stream->cursf.samplerate != 0) {
            stream->state = 2;
            return 0;
        }
        stream->cursf = stream->newsf;
        __builtin_memcpy(&stream->cursa, &stream->newsa, sizeof(stream->cursa));
        stream->newsa.ptsdata[0] = 0;
    }
    if (stream->state != 1) {
        SNDSTRMI_startstream(stream);
        stream->state = 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_parsedata);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
#include "fakematch.h"
typedef struct { int f0; int pad4; unsigned int f8; int offs[1]; } FILE_6EA8;
typedef struct {
    unsigned int lo;
    unsigned int size : 31;
    unsigned int flag : 1;
    int f8;
    char *ptrs[9];
} REQ_6EA8;
extern void STREAM_release_6EA8(int, FILE_6EA8 *) __asm__("STREAM_release");
extern int SNDPKTPLAY_submit_6EA8(int, REQ_6EA8 *) __asm__("SNDPKTPLAY_submit");

static inline void swap_6EA8(void *dst, unsigned int x) {
    unsigned char *s = (unsigned char *)&x;
    unsigned char *d = (unsigned char *)dst;

    d[0] = s[3];
    d[1] = s[2];
    d[2] = s[1];
    d[3] = s[0];
}

static inline unsigned int reqsize_6EA8(REQ_6EA8 *r) {
    return r->size;
}

/**
 * Submits a stream data chunk ("SCDl") to the stream's packet player.
 *
 * Reads the sample count (+0x8) and per-channel data offsets, byte-swapped when the current request is big-endian (its
 * +0x25 byte). An empty chunk goes straight back to the file queue. Otherwise it stores the chunk pointer just before
 * the first channel's data (SNDSTRMI_releasecallback finds it there), tags the chunk with the request handle, adds the count to
 * the request's total (+0x1C) and submits {count, continuation flag, channel pointers} with SNDPKTPLAY_submit on the packet
 * player (+0x8).
 *
 * @param own  the stream
 * @param dataChunk  the data chunk
 */
// FAKEMATCH: per-function volatile view of the stream's current-request pointer, `hdr = *(struct sA0A0Node *volatile *)&own->f134;`
// (evidence: SNDSTRMI_parseheader stores f134 and immediately reloads it), plus the register pin
// `register FILE_6EA8 **p0 FM_REG("$4") = (FILE_6EA8 **)req.ptrs[0];` (fakematch.h; retail loads ptrs[0] into a0 in the bnez slot
// and keeps the 0x7FFFFFFF size mask in a2, ours swaps them); plain form 97.43% (volatile view alone 99.70%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
void SNDSTRMI_parsedata(struct SNDSTREAMCHANNEL *own, FILE_6EA8 *dataChunk) {
    REQ_6EA8 req;
    unsigned int swapped;
    struct sA0A0Node *hdr;
    char *base;
    int *offs;
    int i;

    hdr = *(struct sA0A0Node *volatile *)&(*(volatile struct sA0A0Node**)&own->parsingrequest);
    if (((unsigned char *)hdr->f25)[0]) {
        swap_6EA8(&swapped, dataChunk->f8);
        req.size = swapped;
    } else {
        req.size = dataChunk->f8;
    }
    offs = dataChunk->offs;
    base = (char *)(offs + (*(struct sA0A0Fmt*)&own->cursf).b[2]);
    for (i = 0; i < (*(struct sA0A0Fmt*)&own->cursf).b[2]; i++) {
        if (((unsigned char *)hdr->f25)[0]) {
            swap_6EA8(&swapped, offs[i]);
            req.ptrs[i] = base + swapped;
        } else {
            req.ptrs[i] = base + offs[i];
        }
    }
    if (!reqsize_6EA8(&req)) {
        STREAM_release_6EA8(own->streamhandle, dataChunk);
    } else {
        {
            register FILE_6EA8 **firstChan FM_REG("$4") = (FILE_6EA8 **)req.ptrs[0];
            firstChan[-1] = dataChunk;
        }
        dataChunk->f0 = hdr->f0C;
        hdr->f1C += req.size;
        req.flag = hdr->f24;
        SNDPKTPLAY_submit_6EA8(own->packetinstancehandle, &req);
        hdr->f24 = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_parsechunk);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss_7080: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */
extern struct SNDSTREAMCHANNEL *sndss_7080[32] __asm__("sndss");
extern void SNDSTRMI_parsedata_7080(struct SNDSTREAMCHANNEL *, int *) __asm__("SNDSTRMI_parsedata");

/**
 * Dispatches one stream chunk by its tag.
 *
 * "SCDl" goes to SNDSTRMI_parsedata, "SCHl" to SNDSTRMI_parseheader; anything else goes back to
 * the file queue. Called by SNDSTRMI_service.
 *
 * @param streamSlot  the stream slot
 * @param chunk  the chunk
 * @return 0 after a header (stop reading this pass), else 1
 */
int SNDSTRMI_parsechunk(int streamSlot, int *chunk) {
    struct SNDSTREAMCHANNEL *stream = sndss_7080[streamSlot];
    int readMore;
    if (*chunk == kSNDCHUNK_SCDl) {
        SNDSTRMI_parsedata_7080(stream, chunk);
        readMore = 1;
    } else if (*chunk == kSNDCHUNK_SCHl) {
        SNDSTRMI_parseheader(streamSlot, chunk);
        readMore = 0;
    } else {
        STREAM_release(stream->streamhandle, chunk);
        readMore = 1;
    }
    return readMore;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_isheld);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern unsigned int f_14C8_70F8(int) __asm__("STREAM_gettable");
/**
 * Tells whether a stream's current request is still held (not yet to be parsed).
 *
 * A hold (the request's holdtime) below 0 holds until changed (SNDSTRM_modifyhold); a positive hold ends once the file
 * queue has that many ms buffered (STREAM_gettable bytes, capped at 4000000, * 1000 / data rate), when STREAM_state
 * reports state 2 or 0, and otherwise holds while free requests remain. An ended hold is cleared.
 *
 * @param self  the stream
 * @return 1 while held, else 0
 */
int SNDSTRMI_isheld(struct SNDSTREAMCHANNEL *self) {
    SNDSTREAMREQUEST *request = (SNDSTREAMREQUEST *)self->parsingrequest;
    if (request == 0) {
        return 0;
    }
    if (request->avgdatarate == 0) {
        return 0;
    }
    if (request->holdtime < 0) {
        return 1;
    }
    if (request->holdtime != 0) {
        unsigned int buffered = f_14C8_70F8(self->streamhandle);
        if (buffered > 4000000) buffered = 4000000;
        if (buffered * 1000 / request->avgdatarate >= request->holdtime) {
            request->holdtime = 0;
            return 0;
        }
        if (STREAM_state(self->streamhandle) == 2) {
            request->holdtime = 0;
            return 0;
        }
        if (self->freerequests.items > 0) return 1;
        if (STREAM_state(self->streamhandle) == 0) {
            request->holdtime = 0;
            return 0;
        }
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_service);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


extern struct SNDSTREAMCHANNEL *sndss_71D8[32] __asm__("sndss");
extern int SNDPKTPLAY_framesoutstanding(int);

/**
 * Services every stream: completes format switches and parses newly read chunks.
 *
 * In the critical section, for each stream with queued requests: a pending switch (state 2) waits until the packet
 * player has no frames left (SNDPKTPLAY_framesoutstanding), then takes the next format and header, stops (SNDPKTPLAY_stop) and restarts
 * the voice (SNDSTRMI_startstream). Unless held (SNDSTRMI_isheld) it reads up to the packet player's free space (SNDPKTPLAY_submitspace;
 * 8 when not playing) of chunks from the file queue (STREAM_get) through SNDSTRMI_parsechunk, stopping after a header.
 * SNDSTRMI_create registers it with iSNDserveraddclient for the first stream.
 */
void SNDSTRMI_service(void) {
    int i = 0;
    struct SNDSTREAMCHANNEL *stream;
    int n;
    int readMore;
    int *chunk;
    SNDSYS_entercritical();
    for (; i < sndgs.sso.set.maxstreams; i++) {
        stream = sndss_71D8[i];
        if (stream == 0 || stream->allocatedrequests.items == 0) continue;
        if (stream->state == 2) {
            if (SNDPKTPLAY_framesoutstanding(stream->packetinstancehandle) > 0) continue;
            stream->cursf = stream->newsf;
            __builtin_memcpy(&stream->cursa, &stream->newsa, sizeof(stream->cursa));
            stream->newsa.ptsdata[0] = 0;
            SNDPKTPLAY_stop(stream->packetinstancehandle);
            SNDSTRMI_startstream(stream);
        }
        if (SNDSTRMI_isheld(stream) == 0) {
            if (stream->state == 1) {
                n = SNDPKTPLAY_submitspace(stream->packetinstancehandle);
                if (n <= 0) continue;
            } else {
                n = 8;
            }
            readMore = 0;
            do {
                n--;
                chunk = STREAM_get(stream->streamhandle);
                if (chunk != 0) readMore = SNDSTRMI_parsechunk(i, chunk);
            } while (readMore != 0 && n > 0);
        }
    }
    SNDSYS_leavecritical();
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_numcreated);
#ifdef SKIP_ASM
extern int sndss_7410[] __asm__("sndss");

/**
 * Counts the streams that exist.
 *
 * Counts the non-null entries of sndss up to the count in D_0050A92E.
 *
 * @return the number of streams
 */
int SNDSTRMI_numcreated(void) {
    int n = 0;
    int i;

    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        if (sndss_7410[i] != 0) {
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_create);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss_7450: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */



extern struct SNDSTREAMCHANNEL *sndss_7450[32] __asm__("sndss");

extern void SNDLINKI_push_7450(void *, void *) __asm__("SNDLINKI_push");

// (prototype from their definition at line 2527)

// (prototype from their definition at line 2333)
void SNDSTRMI_framescallback_7450(struct sA0A0Node *node, unsigned n, struct SNDSTREAMCHANNEL *s) __asm__("SNDSTRMI_framescallback");

// (prototype from their definition at line 2280)

// (prototype from their definition at line 2324)

// (prototype from their definition at line 2487)

extern void f_6210_7450(void *, int, int) __asm__("memset");
extern int f_6620_7450(void (*)(void *), void (*)(struct sA0A0Node *, unsigned, struct SNDSTREAMCHANNEL *), struct SNDSTREAMCHANNEL *, void *, int) __asm__("SNDPKTPLAY_create");
extern int STREAM_create_view(int, int, int, void *, int) __asm__("STREAM_create");
extern int STREAM_buffersize(int);

int f_7450(SNDPLAYOPTS *src, int n, int a2, char *buf, int size, int h, int ext) __asm__("SNDSTRMI_create");
/**
 * Creates a stream in caller memory: request nodes, packet player and file queue.
 *
 * Takes the first free slot (of sndgs's maxstreams; -9 when full), clears the 0x138-byte stream at the start of the
 * memory, puts n 40-byte request nodes on the free list, creates the packet player with SNDPKTPLAY_create (release
 * SNDSTRMI_releasecallback, frames SNDSTRMI_framescallback, the stream as client data, SNDPKTPLAY_overhead bytes) and
 * either uses the given file STREAM (fromtap set) or creates one with STREAM_create in the rest of the memory. It
 * copies the play options to po; the first stream registers the service SNDSTRMI_service (iSNDserveraddclient) and
 * the shutdown hook SNDSTRMI_destroyall (sndgs's streamrestore). A created file queue gets a third of its size as
 * greedy level (SNDSTRM_setgreedylevel). Ends with SNDSTRM_purge.
 *
 * @param src  the play options (0x18 bytes)
 * @param n  maximum queued requests
 * @param maxChunks  maximum chunks for the packet player
 * @param buf  the stream's memory
 * @param size  its size
 * @param tapStream  an existing file STREAM to read from (when ext is set)
 * @param ext  nonzero to read from that STREAM instead of creating one
 * @return the stream handle (slot), or a negative error
 */
int f_7450(SNDPLAYOPTS *src, int n, int maxChunks, char *buf, int size, int tapStream, int ext) {
    struct SNDSTREAMCHANNEL *stream;
    int i;
    int slot;
    int k;
    SNDSTREAMREQUEST *requests;
    char *packetMem;
    int fileStream;
    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        if (sndss_7450[i] == 0) goto found;
    }
    return -9;
found:
    slot = i;
    stream = (struct SNDSTREAMCHANNEL *)buf;
    f_6210_7450(stream, 0, 312);
    buf += 0x138;
    requests = (SNDSTREAMREQUEST *)buf;
    buf += n * 40;
    size -= 312;
    size -= n * 40;
    k = SNDPKTPLAY_overhead(maxChunks);
    packetMem = buf;
    buf += k;
    size -= k;
    SNDLINKI_init(&stream->allocatedrequests);
    SNDLINKI_init(&stream->freerequests);
    for (i = 0; i < n; i++) {
        SNDLINKI_push_7450(&stream->freerequests, &requests[i]);
    }
    stream->packetinstancehandle = f_6620_7450(SNDSTRMI_releasecallback, SNDSTRMI_framescallback_7450, stream,
                                               packetMem, SNDPKTPLAY_overhead(maxChunks));
    if (stream->packetinstancehandle < 0) return stream->packetinstancehandle;
    if (ext) {
        stream->fromtap = 1;
        stream->streamhandle = tapStream;
    } else {
        fileStream = STREAM_create_view(n + 2, 1, 1, buf, size);
        if (fileStream == 0) {
            SNDPKTPLAY_destroy(stream->packetinstancehandle);
            return -9;
        }
        stream->streamhandle = fileStream;
        stream->fromtap = 0;
    }
    stream->lastsndrequesthandle = 0;
    stream->shandle = -1;
    stream->po = *src;
    if (SNDSTRMI_numcreated() == 0) {
        iSNDserveraddclient(SNDSTRMI_service);
        sndgs.streamrestore = (void (*)(void))SNDSTRMI_destroyall;
    }
    sndss_7450[slot] = stream;
    if (ext == 0) {
        SNDSTRM_setgreedylevel(slot, STREAM_buffersize(stream->streamhandle) / 3);
    }
    stream->newsa.ptsdata[0] = 0;
    SNDSTRM_purge(slot);
    return slot;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_queue);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern int f_0C88_76E8(int, int, int, int) __asm__("STREAM_queuefile");
extern int f_0D80_76E8(int, int, int, int) __asm__("STREAM_queuemem");
extern SNDLINKNODE *f_62E8_76E8(SNDLINKLIST *) __asm__("SNDLINKI_pop");
extern void f_6210_76E8(void *, int, int) __asm__("memset");

extern struct SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_76E8(int) __asm__("SNDSTRMI_getstreamptr");
/**
 * Queues a request on a stream: a file, a block in memory, or an existing file-queue request.
 *
 * Fails with -8 for an unknown stream and -13 when no request node is free. Type 0 queues a file with
 * STREAM_queuefile(file STREAM, a2, a3, "SCEl"), type 1 a memory block with STREAM_queuemem(file STREAM, a2, 0, "SCEl"),
 * any other type takes a3 as the file-queue request; a 0 result fails with -1. In the critical section it takes a free
 * node, clears it, appends it to the queued list (allocatedrequests), stores the file-queue request (streamrequestid),
 * bumps the stream's sequence (lastsndrequesthandle, by 0x100, back to 0 on overflow) and gives the node the handle
 * sequence | stream (sndrequesthandle) and the hold time (holdtime). Called by SNDSTRM_queuefile (type 0) and
 * SNDSTRM_queueFileRequest (type 2).
 *
 * @param streamHandle  the stream handle
 * @param holdTime  the hold time (ms; -1 holds until changed)
 * @param source  the file name (type 0) or memory block (type 1)
 * @param offsetOrRequest  the file offset (type 0) or file-queue request (type 2)
 * @param queueType  the queue type
 * @return the request handle, or a negative error
 */
int SNDSTRMI_queue(int streamHandle, int holdTime, int source, int offsetOrRequest, int queueType) {
    struct SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr_76E8(streamHandle);
    SNDSTREAMREQUEST *request;
    int fileRequest;
    if (stream == 0) return -8;
    if (stream->freerequests.items == 0) return -13;
    if (queueType == 0) {
        fileRequest = f_0C88_76E8(stream->streamhandle, source, offsetOrRequest, 0x6C454353);
    } else if (queueType == 1) {
        fileRequest = f_0D80_76E8(stream->streamhandle, source, 0, 0x6C454353);
    } else {
        fileRequest = offsetOrRequest;
    }
    if (fileRequest == 0) return -1;
    SNDSYS_entercritical();
    queueType = (int)f_62E8_76E8(&stream->freerequests);
    request = (SNDSTREAMREQUEST *)queueType;
    f_6210_76E8(request, 0, 40);
    SNDLINKI_pushtail(&stream->allocatedrequests, request);
    request->streamrequestid = fileRequest;
    stream->lastsndrequesthandle += 0x100;
    if (stream->lastsndrequesthandle < 0) stream->lastsndrequesthandle = 0;
    request->sndrequesthandle = stream->lastsndrequesthandle | streamHandle;
    request->holdtime = holdTime;
    stream = (struct SNDSTREAMCHANNEL *)request->sndrequesthandle;
    SNDSYS_leavecritical();
    return (int)stream;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_create);
#ifdef SKIP_ASM
extern int SNDSTRMI_create(int, int, int, int, int, int, int);
/**
 * Creates a stream that reads its own file queue (SNDSTRMI_create with no tap stream).
 *
 * pathxSND_openPlayer (sound/pathfinderplat) stores the handle.
 *
 * @param playOpts  the play options
 * @param maxRequests  maximum queued requests
 * @param maxChunks  maximum packet-player chunks
 * @param mem  the stream's memory
 * @param memSize  its size
 * @return the stream handle
 */
int SNDSTRM_create(int playOpts, int maxRequests, int maxChunks, int mem, int memSize) {
    return SNDSTRMI_create(playOpts, maxRequests, maxChunks, mem, memSize, 0, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_destroy);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


extern struct SNDSTREAMCHANNEL *sndss_7838[32] __asm__("sndss");
extern void iSNDserverremoveclient_7838(void (*)(void)) __asm__("iSNDserverremoveclient");

extern struct SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_7838(int) __asm__("SNDSTRMI_getstreamptr");
int SNDSTRM_destroy_7838(int) __asm__("SNDSTRM_destroy");
/**
 * Destroys a stream: purges it, frees its packet player and file queue.
 *
 * Purges with SNDSTRM_purge; the last stream unregisters the service (iSNDserverremoveclient) and clears the shutdown
 * hook sndgs.streamrestore. Destroys the packet player (SNDPKTPLAY_destroy), frees the slot and destroys the file
 * STREAM unless it was borrowed (+0x11). Used by SNDSTRMI_destroyall and the movie player's audio object
 * (RCMP_AV_AUDIO__AV_AUDIO).
 *
 * @param streamHandle  the stream handle
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_destroy_7838(int streamHandle) {
    struct SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr_7838(streamHandle);
    int w;
    signed char borrowed;
    if (stream == 0) return -8;
    SNDSTRM_purge(streamHandle);
    if (SNDSTRMI_numcreated() == 1) {
        iSNDserverremoveclient_7838(SNDSTRMI_service);
        sndgs.streamrestore = 0;
    }
    SNDPKTPLAY_destroy(stream->packetinstancehandle);
    w = stream->streamhandle;
    borrowed = (unsigned char)stream->fromtap;
    sndss_7838[streamHandle] = 0;
    if (borrowed == 0)
        STREAM_destroy(w);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queuefile);
#ifdef SKIP_ASM
/**
 * Queues a file on a stream (SNDSTRMI_queue with queue type 0).
 *
 * Nothing in the code calls it.
 *
 * @param streamHandle  the stream
 * @param holdTime  hold before playing (ms, -1 until released)
 * @param fileName  the file name
 * @param offset  the start offset in the file
 * @return the request handle
 */
int SNDSTRM_queuefile(int streamHandle, int holdTime, int fileName, int offset) {
    return SNDSTRMI_queue(streamHandle, holdTime, fileName, offset, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_purge);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

extern void f_5E98_78F8(void *) __asm__("SNDMEMI_free");
extern SNDLINKNODE *f_62E8_78F8(SNDLINKLIST *) __asm__("SNDLINKI_pop");
extern void SNDLINKI_push(SNDLINKLIST*, void *);
extern void f_6210_78F8(void *, int, int) __asm__("memset");

/**
 * Purges a stream: stops its voice, cancels its reads and drops every queued request.
 *
 * In the critical section: stops the packet player (SNDPKTPLAY_stop) when a voice is set, clears the voice, cancels the
 * own file queue (STREAM_kill), frees the next header's time-stretch data copies (SNDMEMI_free), moves all queued
 * requests to the free list, clears the current request and state and zeroes both formats and headers. Called by
 * SNDSTRMI_create and SNDSTRM_destroy.
 *
 * @param streamHandle  the stream handle
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_purge(int streamHandle) {
    struct SNDSTREAMCHANNEL *stream;
    SNDLINKNODE *request;
    int i;
    SNDSYS_entercritical();
    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        SNDSYS_leavecritical();
        return -8;
    }
    if (stream->shandle >= 0) {
        SNDPKTPLAY_stop(stream->packetinstancehandle);
    }
    stream->shandle = -1;
    if (stream->fromtap == 0) {
        STREAM_kill(stream->streamhandle);
    }
    if (stream->newsa.ptsdata[0] != 0) {
        i = 0;
        if (stream->newsf.channels != 0) {
            void **chanBuf = &stream->newsa.ptsdata[0];
            do {
                i++;
                f_5E98_78F8(*chanBuf++);
            } while (i < stream->newsf.channels);
        }
    }
    do {
        request = f_62E8_78F8(&stream->allocatedrequests);
        if (request == 0) break;
        SNDLINKI_push(&stream->freerequests, request);
    } while (1);
    stream->parsingrequest = 0;
    stream->state = 0;
    f_6210_78F8(&stream->cursf, 0, 4);
    f_6210_78F8(&stream->newsf, 0, 4);
    f_6210_78F8(&stream->cursa, 0, 104);
    f_6210_78F8(&stream->newsa, 0, 104);
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_getrequestptr);
#ifdef SKIP_ASM
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_7A70(int) __asm__("SNDSTRMI_getstreamptr");

/**
 * Finds a queued stream request by its handle.
 *
 * The stream is the handle's low byte; the request is searched on its queued list (allocatedrequests) by
 * sndrequesthandle.
 *
 * @param requestHandle  the request handle
 * @return the request, or 0
 */
SNDSTREAMREQUEST *SNDSTRMI_getrequestptr(int requestHandle) {
    SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *request;
    if (requestHandle < 0) return 0;
    stream = SNDSTRMI_getstreamptr_7A70(requestHandle & 0xFF);
    if (stream == 0) return 0;
    for (request = (SNDSTREAMREQUEST *)stream->allocatedrequests.phead; request != 0;
         request = (SNDSTREAMREQUEST *)request->node.pnext) {
        if (request->sndrequesthandle == requestHandle) break;
    }
    return request;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_overheadtap);
#ifdef SKIP_ASM
/**
 * Returns the memory a stream needs when it reads from an existing file STREAM.
 *
 * 312 bytes for the stream, 40 per request and SNDPKTPLAY_overhead(maxChunks) for the packet player. The movie player's audio
 * object sizes its buffer with SNDSTRM_overheadtap(1, 0x1E).
 *
 * @param maxRequests  maximum queued requests
 * @param maxChunks  maximum packet-player chunks
 * @return bytes needed
 */
int SNDSTRM_overheadtap(int maxRequests, int maxChunks) {
    int overhead = maxRequests * 40 + 312;
    return overhead + SNDPKTPLAY_overhead(maxChunks);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_overhead);
#ifdef SKIP_ASM
/**
 * Returns the memory a stream with its own file queue needs.
 *
 * SNDSTRM_overheadtap(maxRequests, maxChunks) (retail passes both through in $a0 / $a1) plus
 * STREAM_overhead(maxRequests + 2, 1, 1).
 *
 * @param maxRequests  maximum queued requests
 * @param maxChunks  maximum chunks (the packet player's)
 * @return bytes needed
 */
int SNDSTRM_overhead(int maxRequests, int maxChunks) {
    int overhead;

    overhead = SNDSTRM_overheadtap(maxRequests, maxChunks);
    return overhead + STREAM_overhead(maxRequests + 2, 1, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_status);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */
extern unsigned int f_6C98_7B48(int) __asm__("SNDPKTPLAY_framesoutstanding");
extern int STREAM_gettable(int);

/**
 * Fills a stream's status: queued requests, current request and buffered time.
 *
 * out[0] is the number of queued requests, out[1] the first one's handle and out[2] the buffered time in ms: the packet
 * player's outstanding frames (SNDPKTPLAY_framesoutstanding) * 1000 / the current sample rate, or when that is 0, the file queue's
 * buffered bytes (STREAM_gettable, capped at 4000000) * 1000 / the request's data rate. Returns early with out[2] = 0
 * when the current rate or the data rate is 0. Used by the movie player's audio object and the game's stream system.
 *
 * @param streamHandle  the stream handle
 * @param out  receives the three status words
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_status(int streamHandle, int *out) {
    struct SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *n;
    unsigned int bufferedBytes;
    int requestCount;
    
    out[2] = 0;
    out[1] = 0;
    out[0] = 0;
    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) return -8;
    requestCount = stream->allocatedrequests.items;
    out[0] = requestCount;
    if (requestCount != 0) {
        n = (SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        out[1] = n->sndrequesthandle;
        if (stream->cursf.samplerate == 0) return 0;
        do {
            out[2] = f_6C98_7B48(stream->packetinstancehandle) * 1000 / stream->cursf.samplerate;
            if (out[2] != 0) return 0;
            n = (SNDSTREAMREQUEST *)SNDSTRMI_getrequestptr(out[1]);
            if (n->avgdatarate == 0) return 0;
        } while (0);
        bufferedBytes = STREAM_gettable(stream->streamhandle);
        out[2] = (bufferedBytes > 0x3D0900 ? 0x3D0900 : bufferedBytes) * 1000 / n->avgdatarate;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_requeststatus);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */
typedef struct { unsigned int lo, hi; } L64_7C40;
extern L64_7C40 f6380_7C40(int, int) __asm__("SNDI_multiply64");
extern int f64A8_7C40(L64_7C40, int) __asm__("SNDI_divide64");

/**
 * Fills a stream request's status: state, play position, time to end and time submitted.
 *
 * out[0] is 3 when the request is no longer queued (finished), 0 before its header was parsed (continuation clear), 2
 * when it is the request at the head of the queue and 1 when it waits behind it. For states 1 and 2, out[1] = position
 * (currentframe) * 1000 / sample rate and out[2] = (end (totalframes) - position) * 1000 / rate, both through 64-bit
 * helpers (func_00416380, func_004164A8), and out[3] = submitted samples (outstandingframes) * 1000 / rate; the rate
 * comes from the current format for the head request and from the next format otherwise. Used by the movie player's
 * audio object and the game's stream system.
 *
 * @param requestHandle  the request handle
 * @param out  receives the four status words
 * @return 0, or -8 for an invalid handle
 */
int SNDSTRM_requeststatus(int requestHandle, int *out) {
    struct SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *request;
    unsigned int sampleRate;
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
    if (requestHandle < 0 || (stream = SNDSTRMI_getstreamptr(requestHandle & 0xFF)) == 0) {
        return -8;
    }
    request = (SNDSTREAMREQUEST *)SNDSTRMI_getrequestptr(requestHandle);
    if (request != 0) {
        if (request->continuation == 0) {
            out[0] = 0;
        } else {
            if (stream->allocatedrequests.phead == &request->node) {
                out[0] = 2;
                sampleRate = stream->cursf.samplerate;
            } else {
                out[0] = 1;
                sampleRate = stream->newsf.samplerate;
            }
            out[1] = f64A8_7C40(f6380_7C40(request->currentframe, 1000), sampleRate);
            out[2] = f64A8_7C40(f6380_7C40(request->totalframes - request->currentframe, 1000), sampleRate);
            out[3] = request->outstandingframes * 1000 / sampleRate;
        }
    } else {
        out[0] = 3;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_modifyhold);
#ifdef SKIP_ASM
extern void *SNDSTRMI_getrequestptr_7D80(int) __asm__("SNDSTRMI_getrequestptr");

/**
 * Changes a queued stream request's hold time.
 *
 * Stores the hold (+0x20) in the critical section; 0 releases a held request. Quirk: the value is truncated to 16 bits
 * (sign-extended), so holds above 32767 ms wrap. The movie player and the game's stream system call it with 0 to start
 * playback.
 *
 * @param requestHandle  the request handle
 * @param holdTime  the new hold (ms; -1 holds until changed)
 * @return 0, or -8 for an unknown request
 */
int SNDSTRM_modifyhold(int requestHandle, int holdTime) {
    int result;
    SNDSTREAMREQUEST* temp_2;

    result = -8;
    SNDSYS_entercritical();
    temp_2 = (SNDSTREAMREQUEST*)SNDSTRMI_getrequestptr_7D80(requestHandle);
    if (temp_2 != 0) {
        result = 0;
        temp_2->holdtime = (short)holdTime;
    }
    SNDSYS_leavecritical();
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queueFileRequest);
#ifdef SKIP_ASM
/**
 * Queues an existing file-queue request on a stream (SNDSTRMI_queue with queue type 2).
 *
 * The movie player's audio object uses it with a hold time of -1.
 *
 * @param streamHandle  the stream
 * @param holdTime  hold before playing (ms, -1 until released)
 * @param fileRequest  the file STREAM request to play
 * @return the request handle
 */
int SNDSTRM_queueFileRequest(int streamHandle, int holdTime, int fileRequest) {
    return SNDSTRMI_queue(streamHandle, holdTime, 0, fileRequest, 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queueMemory);
#ifdef SKIP_ASM
/**
 * Queues a block of memory on a stream (SNDSTRMI_queue with queue type 1).
 *
 * Passes buffer + offset as the block. Used by the game's bank monitor.
 *
 * @param streamHandle  the stream
 * @param holdTime  hold before playing (ms, -1 until released)
 * @param buffer  the stream data in memory
 * @param offset  byte offset into it
 * @return the request handle
 */
int SNDSTRM_queueMemory(int streamHandle, int holdTime, int buffer, int offset) {
    return SNDSTRMI_queue(streamHandle, holdTime, buffer + offset, 0, 1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_createFromFileStream);
#ifdef SKIP_ASM
/**
 * Creates a stream that reads from an existing file STREAM (SNDSTRMI_create with fromtap set).
 *
 * The movie player's audio object creates its stream with it (1 request, 0x1E chunks).
 *
 * @param streamHandle  the file STREAM to read from
 * @param playOpts  the play options
 * @param maxRequests  maximum queued requests
 * @param maxChunks  maximum packet-player chunks
 * @param mem  the stream's memory
 * @param memSize  its size
 * @return the stream handle
 */
int SNDSTRM_createFromFileStream(int streamHandle, int playOpts, int maxRequests, int maxChunks, int mem, int memSize) {
    return SNDSTRMI_create(playOpts, maxRequests, maxChunks, mem, memSize, streamHandle, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setVolume);
#ifdef SKIP_ASM
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_SNDSTRM_setVolume(int streamHandle) __asm__("SNDSTRMI_getstreamptr");
void SNDvol_SNDSTRM_setVolume(int, int) __asm__("SNDvol");

/**
 * Sets a stream's volume.
 *
 * Stores it in the stream's play options (+0xEC) and passes it to the voice with SNDvol. Used by the movie
 * player and the game's bank monitor.
 *
 * @param streamHandle  the stream
 * @param volume  the volume (0..127)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_setVolume(int streamHandle, int volume) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr_SNDSTRM_setVolume(streamHandle);
    if (stream == 0) {
        return -8;
        do { } while (0);
    }
    stream->po.vol = volume;
    SNDvol_SNDSTRM_setVolume(stream->shandle, volume);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_fadeVolume);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.



// Looks up a handle and sets its byte option at 0xEC.
extern SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_7E70(int) __asm__("SNDSTRMI_getstreamptr");


// Looks up a handle, stores the byte option at 0xEC and forwards a/10 with it.
/**
 * Fades a stream's volume to a target over a time.
 *
 * Stores the target in the stream's play options (+0xEC) and starts the fade on the voice with SNDautovol,
 * converting the time to 100 Hz ticks (/10). The game's bank monitor uses its result although the unit declares it int.
 *
 * @param streamHandle  the stream
 * @param fadeTime  the fade time in ms
 * @param targetVol  the final volume (0..127)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_fadeVolume(int streamHandle, int fadeTime, int targetVol) {
    SNDSTREAMCHANNEL* stream = SNDSTRMI_getstreamptr_7E70(streamHandle);
    if (stream == 0) return -8;
    stream->po.vol = targetVol;
    SNDautovol(stream->shandle, fadeTime / 10, targetVol);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_getVolume);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Returns a stream's current volume.
 *
 * Asks the voice with SND_getVolume; when the stream has no live voice it returns the volume in the stream's play
 * options (po.vol).
 *
 * @param streamHandle  the stream handle
 * @return the volume, or -8 for an unknown stream
 */
int SNDSTRM_getVolume(int streamHandle) {
    struct SNDSTREAMCHANNEL *stream;
    int volume;

    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
    }
    volume = SND_getVolume(stream->shandle);
    if (volume < 0) {
        volume = stream->po.vol;
    }
    return volume;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_set3dPos);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

int SND3dpos(int, int, int);

/**
 * Sets a stream's 3D position (azimuth and elevation).
 *
 * Stores both in the stream's play options (po.azimuth, po.elevation) and passes them to the voice with SND3dpos. Used
 * by the game's stream system.
 *
 * @param streamHandle  the stream handle
 * @param azimuth  the azimuth
 * @param elevation  the elevation
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_set3dPos(int streamHandle, int azimuth, int elevation) {
    struct SNDSTREAMCHANNEL *stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
    }
    stream->po.azimuth = azimuth;
    stream->po.elevation = elevation;
    SND3dpos(stream->shandle, azimuth, elevation);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_pitchmult);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* sndss: the streams (one per stream slot, SNDSTRMI_getstreamptr looks one up). Layout from every use in this unit;
   field names are their offsets. */

/**
 * Sets a stream's pitch multiplier.
 *
 * Caps it at 0x4000 (4.0 in 4.12 fixed point), stores it in the stream's play options (po.pitchmult) and passes it to
 * the voice with SNDpitchmult. The movie player sets its playback speed with it.
 *
 * @param streamHandle  the stream handle
 * @param pitchMult  the pitch multiplier (0x1000 = 1.0)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_pitchmult(int streamHandle, int pitchMult) {
    struct SNDSTREAMCHANNEL *stream;
    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
    }
    if (pitchMult > 0x4000) {
        pitchMult = 0x4000;
    }
    stream->po.pitchmult = pitchMult;
    SNDpitchmult(stream->shandle, pitchMult);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setDryLevel);
#ifdef SKIP_ASM
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_SNDSTRM_setDryLevel(int streamHandle) __asm__("SNDSTRMI_getstreamptr");

/**
 * Sets a stream's dry level.
 *
 * Stores it in the stream's play options (+0xEC) (+0x04) and passes it to the voice with SND_setDryLevel.
 *
 * @param streamHandle  the stream
 * @param dryLevel  the dry level (0..127)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_setDryLevel(int streamHandle, int dryLevel) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr_SNDSTRM_setDryLevel(streamHandle);
    if (stream == 0) {
        return -8;
        do { } while (0);
    }
    stream->po.drylevel = dryLevel;
    SND_setDryLevel(stream->shandle, dryLevel);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setFxLevel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



/**
 * Sets a stream's effect send level for an effect bus.
 *
 * Stores the level in the stream's play options (po.fxlevel0, whatever the bus) and passes both to the voice with
 * SND_setFxLevel. Used by the game's bank monitor.
 *
 * @param streamHandle  the stream handle
 * @param busIndex  the effect bus
 * @param fxLevel  the send level (0..127)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_setFxLevel(int streamHandle, int busIndex, int fxLevel) {
    struct SNDSTREAMCHANNEL *stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
    }
    stream->po.fxlevel0 = fxLevel;
    SND_setFxLevel(stream->shandle, busIndex, fxLevel);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setLowPass);
#ifdef SKIP_ASM
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_SNDSTRM_setLowPass(int streamHandle) __asm__("SNDSTRMI_getstreamptr");

/**
 * Sets a stream's low-pass cutoff.
 *
 * Stores it in the stream's play options (+0xEC) (+0x14, default 0xFFFF from SNDplaysetdef) and passes it to the voice
 * with SND_setLowPass.
 *
 * @param streamHandle  the stream
 * @param lowPassCutoff  the cutoff
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_setLowPass(int streamHandle, int lowPassCutoff) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr_SNDSTRM_setLowPass(streamHandle);
    if (stream == 0) {
        return -8;
        do { } while (0);
    }
    stream->po.lowpasscutoff = lowPassCutoff;
    SND_setLowPass(stream->shandle, lowPassCutoff);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_timemult);
#ifdef SKIP_ASM
SNDSTREAMCHANNEL *SNDSTRMI_getstreamptr_SNDSTRM_timemult(int streamHandle) __asm__("SNDSTRMI_getstreamptr");

/**
 * Sets a stream's time multiplier.
 *
 * Stores it in the stream's play options (+0xEC) (+0x0E, default 0x1000 from SNDplaysetdef) and passes it to the voice
 * with SNDCTRL_timemult.
 *
 * @param streamHandle  the stream
 * @param timeMult  the time multiplier (0x1000 = 1.0)
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_timemult(int streamHandle, int timeMult) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr_SNDSTRM_timemult(streamHandle);
    if (stream == 0) {
        return -8;
        do { } while (0);
    }
    stream->po.timemult = timeMult;
    SNDCTRL_timemult(stream->shandle, timeMult);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setgreedylevel);
#ifdef SKIP_ASM
int *SNDSTRMI_getstreamptr_8120(int streamHandle) __asm__("SNDSTRMI_getstreamptr");

/**
 * Sets how much a stream's file queue reads ahead (forwards to STREAM_setgreedylevel).
 *
 * SNDSTRMI_create sets it to a third of the file queue's size for every stream it creates its own queue for.
 *
 * @param streamHandle  the stream
 * @param greedyLevel  the read-ahead threshold
 * @return 0, or -8 for an unknown stream
 */
int SNDSTRM_setgreedylevel(int streamHandle, int greedyLevel) {
    int *temp_2;

    temp_2 = SNDSTRMI_getstreamptr_8120(streamHandle);
    if (temp_2 == 0) {
        return -8;
    }
    STREAM_setgreedylevel(*temp_2, greedyLevel);
    return 0;
}
#endif
