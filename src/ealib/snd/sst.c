#include "common.h"
#include "ealib/sst.h"
#include "ealib/snd.h"
#include "ealib/stream.h"
#include "ealib/ealib.h"
#include "libc.h"
#include "fakematch.h"

// EA SND's streams: each plays a queue of requests, one sound after another, from a STREAM (ealib/stream.h), which
// reads ahead of it. A file of them is chunks: a header ("SCHl"), then data ("SCDl").
// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_startstream);
#ifdef SKIP_ASM
// Starts a stream's voice with its current format and header.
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
// Returns a sample format's data rate in bytes per second. rate * channels * ratio / 256, the ratio depending on the
// codec byte (+3): 5 gives 146, 10 gives 136, 4 gives 51, 22 gives 102, 8 gives 512 (16-bit PCM); codecs 16 and 23
// return channels * 8; others 0.
int SNDSTRMI_calcdatarate(SNDSAMPLEFORMAT *psf) {
    int ratio = 0;
    int w = psf->samplerate;
    int numChannels = psf->channels;
    int sampleRep = psf->samplerep;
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
// Destroys every stream (SNDSTRM_destroy on each).
int SNDSTRMI_destroyall(void) {
    int i;

    i = 0;
    if (sndgs.sso.set.maxstreams != 0) {
        do {
            SNDSTRM_destroy(i);
            i += 1;
        } while (i < (int)sndgs.sso.set.maxstreams);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_getstreamptr);
#ifdef SKIP_ASM
// Returns the stream for a stream slot number.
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
// Retires a stream request: unlinks it from the queue and returns it to the free list.
void SNDSTRMI_removerequest(int requestHandle) {
    SNDSTREAMCHANNEL *stream = sndss[requestHandle & 0xFF];
    SNDSTREAMREQUEST *request = SNDSTRMI_getrequestptr(requestHandle);
    SNDLINKI_remove(&stream->allocatedrequests, &request->node);
    SNDLINKI_push(&stream->freerequests, &request->node);
    if (stream->parsingrequest == request) stream->parsingrequest = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_releasecallback);
#ifdef SKIP_ASM
// Gives a played stream data block back to its stream's file queue.
void SNDSTRMI_releasecallback(void *samples, void *pclientdata) {
    // ORIGINAL-PTR: stream chunk data: the chunk's header pointer is stored in the word just before its samples
    unsigned char *chunkHdr = ((unsigned char **)samples)[-1];
    STREAM_release(sndss[*chunkHdr]->streamhandle, (STREAMCHUNKHDR *)chunkHdr);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_framescallback);
#ifdef SKIP_ASM
// Advances a stream's requests by the amount just played and retires finished ones.
void SNDSTRMI_framescallback(int packetChan, unsigned int n, void *pclientdata) {
    SNDSTREAMCHANNEL *stream = pclientdata;
    unsigned int rem = 0;
    int i = 0;
    while (1) {
        SNDSTREAMREQUEST *request;
        i++;
        request = (SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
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

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_parseheader);
#ifdef SKIP_ASM
// Parses a stream header chunk ("SCHl") for the next queued request and starts or switches the stream.
int SNDSTRMI_parseheader(int streamSlot, STREAMCHUNKHDR *chunk) {
    SNDSTREAMCHANNEL *stream = sndss[streamSlot];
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
    SNDI_patchtohdr(0, (TAGGEDPATCH *)(chunk + 1), &stream->newsf, &stream->newsa, &desc, (char *)&n->isgeneric);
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
    n->avgdatarate = SNDSTRMI_calcdatarate(&stream->newsf);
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
static inline void swapBytes(void *dst, unsigned int x) {
    unsigned char *s = (unsigned char *)&x;
    unsigned char *d = (unsigned char *)dst;

    d[0] = s[3];
    d[1] = s[2];
    d[2] = s[1];
    d[3] = s[0];
}

static inline unsigned int numFrames(SNDPACKET *packet) {
    return packet->numframes;
}

// Submits a data chunk to the stream's packet player. The word before the first channel's samples then points back to
// the chunk, for SNDSTRMI_releasecallback.
// FAKEMATCH: the register pin (FM_REG, fakematch.h): retail loads psamples[0] into a0 in the bnez slot and keeps the
// 0x7FFFFFFF size mask in a2, ours swaps them.
void SNDSTRMI_parsedata(SNDSTREAMCHANNEL *stream, SNDSTREAMDATA *chunk) {
    SNDPACKET packet;
    unsigned int swapped;
    SNDSTREAMREQUEST *request;
    char *base;
    int *offsets;
    int i;

    request = (SNDSTREAMREQUEST *)stream->parsingrequest;
    if (request->isgeneric) {
        swapBytes(&swapped, chunk->numframes);
        packet.numframes = swapped;
    } else {
        packet.numframes = chunk->numframes;
    }
    offsets = chunk->offsets;
    base = (char *)(offsets + stream->cursf.channels);
    for (i = 0; i < stream->cursf.channels; i++) {
        if (request->isgeneric) {
            swapBytes(&swapped, offsets[i]);
            packet.psamples[i] = base + swapped;
        } else {
            packet.psamples[i] = base + offsets[i];
        }
    }
    if (!numFrames(&packet)) {
        STREAM_release(stream->streamhandle, (STREAMCHUNKHDR *)chunk);
    } else {
        {
            register SNDSTREAMDATA **samples FM_REG("$4") = (SNDSTREAMDATA **)packet.psamples[0];
            samples[-1] = chunk;
        }
        chunk->handle = request->sndrequesthandle;
        request->outstandingframes += packet.numframes;
        packet.continuation = request->continuation;
        SNDPKTPLAY_submit(stream->packetinstancehandle, &packet);
        request->continuation = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_parsechunk);
#ifdef SKIP_ASM
// Dispatches one stream chunk by its tag.
int SNDSTRMI_parsechunk(int streamSlot, STREAMCHUNKHDR *chunk) {
    SNDSTREAMCHANNEL *stream = sndss[streamSlot];
    int readMore;
    if (chunk->type == kSNDCHUNK_SCDl) {
        SNDSTRMI_parsedata(stream, (SNDSTREAMDATA *)chunk);
        readMore = 1;
    } else if (chunk->type == kSNDCHUNK_SCHl) {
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
// Tells whether a stream's current request is still held (not yet to be parsed).
int SNDSTRMI_isheld(SNDSTREAMCHANNEL *self) {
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
        unsigned int buffered = STREAM_gettable(self->streamhandle);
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
// Services every stream: completes format switches and parses newly read chunks.
void SNDSTRMI_service(void) {
    int i = 0;
    SNDSTREAMCHANNEL *stream;
    int n;
    int readMore;
    STREAMCHUNKHDR *chunk;
    SNDSYS_entercritical();
    for (; i < sndgs.sso.set.maxstreams; i++) {
        stream = sndss[i];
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
// Counts the streams that exist.
int SNDSTRMI_numcreated(void) {
    int n = 0;
    int i;

    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        if (sndss[i] != 0) {
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_create);
#ifdef SKIP_ASM
// Creates a stream in the caller's memory: the channel, its requests, its packet player and, unless it reads from a
// tap of another STREAM, a STREAM of its own.
int SNDSTRMI_create(SNDPLAYOPTS *playOpts, int maxRequests, int maxChunks, char *mem, int memSize, int tapStream,
                    int fromTap) {
    SNDSTREAMCHANNEL *stream;
    int i;
    int slot;
    int k;
    SNDSTREAMREQUEST *requests;
    char *packetMem;
    int fileStream;
    for (i = 0; i < sndgs.sso.set.maxstreams; i++) {
        if (sndss[i] == 0) goto found;
    }
    return -9;
found:
    slot = i;
    stream = (SNDSTREAMCHANNEL *)mem;
    memset(stream, 0, sizeof(SNDSTREAMCHANNEL));
    mem += sizeof(SNDSTREAMCHANNEL);
    requests = (SNDSTREAMREQUEST *)mem;
    mem += maxRequests * sizeof(SNDSTREAMREQUEST);
    memSize -= sizeof(SNDSTREAMCHANNEL);
    memSize -= maxRequests * sizeof(SNDSTREAMREQUEST);
    k = SNDPKTPLAY_overhead(maxChunks);
    packetMem = mem;
    mem += k;
    memSize -= k;
    SNDLINKI_init(&stream->allocatedrequests);
    SNDLINKI_init(&stream->freerequests);
    for (i = 0; i < maxRequests; i++) {
        SNDLINKI_push(&stream->freerequests, &requests[i].node);
    }
    stream->packetinstancehandle = SNDPKTPLAY_create(SNDSTRMI_releasecallback, SNDSTRMI_framescallback, stream,
                                               packetMem, SNDPKTPLAY_overhead(maxChunks));
    if (stream->packetinstancehandle < 0) return stream->packetinstancehandle;
    if (fromTap) {
        stream->fromtap = 1;
        stream->streamhandle = tapStream;
    } else {
        fileStream = STREAM_create(maxRequests + 2, 1, 1, mem, memSize);
        if (fileStream == 0) {
            SNDPKTPLAY_destroy(stream->packetinstancehandle);
            return -9;
        }
        stream->streamhandle = fileStream;
        stream->fromtap = 0;
    }
    stream->lastsndrequesthandle = 0;
    stream->shandle = -1;
    stream->po = *playOpts;
    if (SNDSTRMI_numcreated() == 0) {
        iSNDserveraddclient(SNDSTRMI_service);
        sndgs.streamrestore = SNDSTRMI_destroyall;
    }
    sndss[slot] = stream;
    if (fromTap == 0) {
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
// Queues a request on a stream: a file, a block in memory, or an existing file-queue request.
int SNDSTRMI_queue(int streamHandle, int holdTime, char *source, int offsetOrRequest, int queueType) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(streamHandle);
    SNDSTREAMREQUEST *request;
    int fileRequest;
    if (stream == 0) return -8;
    if (stream->freerequests.items == 0) return -13;
    if (queueType == 0) {
        fileRequest = STREAM_queuefile(stream->streamhandle, source, offsetOrRequest, kSNDCHUNK_SCEl);
    } else if (queueType == 1) {
        fileRequest = STREAM_queuemem(stream->streamhandle, source, 0, kSNDCHUNK_SCEl);
    } else {
        fileRequest = offsetOrRequest;
    }
    if (fileRequest == 0) return -1;
    SNDSYS_entercritical();
    queueType = (int)SNDLINKI_pop(&stream->freerequests);
    request = (SNDSTREAMREQUEST *)queueType;
    memset(request, 0, 40);
    SNDLINKI_pushtail(&stream->allocatedrequests, &request->node);
    request->streamrequestid = fileRequest;
    stream->lastsndrequesthandle += 0x100;
    if (stream->lastsndrequesthandle < 0) stream->lastsndrequesthandle = 0;
    request->sndrequesthandle = stream->lastsndrequesthandle | streamHandle;
    request->holdtime = holdTime;
    stream = (SNDSTREAMCHANNEL *)request->sndrequesthandle;
    SNDSYS_leavecritical();
    return (int)stream;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_create);
#ifdef SKIP_ASM
// Creates a stream that reads its own file queue (SNDSTRMI_create with no tap stream). pathxSND_openPlayer
// (sound/pathfinderplat) stores the handle.
int SNDSTRM_create(SNDPLAYOPTS *playOpts, int maxRequests, int maxChunks, char *mem, int memSize) {
    return SNDSTRMI_create(playOpts, maxRequests, maxChunks, mem, memSize, 0, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_destroy);
#ifdef SKIP_ASM
// Destroys a stream: purges it, frees its packet player and file queue.
int SNDSTRM_destroy(int streamHandle) {
    SNDSTREAMCHANNEL *stream = SNDSTRMI_getstreamptr(streamHandle);
    int w;
    signed char borrowed;
    if (stream == 0) return -8;
    SNDSTRM_purge(streamHandle);
    if (SNDSTRMI_numcreated() == 1) {
        iSNDserverremoveclient(SNDSTRMI_service);
        sndgs.streamrestore = 0;
    }
    SNDPKTPLAY_destroy(stream->packetinstancehandle);
    w = stream->streamhandle;
    borrowed = (unsigned char)stream->fromtap;
    sndss[streamHandle] = 0;
    if (borrowed == 0)
        STREAM_destroy(w);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queuefile);
#ifdef SKIP_ASM
// Queues a file on a stream (SNDSTRMI_queue with queue type 0).
int SNDSTRM_queuefile(int streamHandle, int holdTime, char *fileName, int offset) {
    return SNDSTRMI_queue(streamHandle, holdTime, fileName, offset, 0);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_purge);
#ifdef SKIP_ASM
// Purges a stream: stops its voice, cancels its reads and drops every queued request.
int SNDSTRM_purge(int streamHandle) {
    SNDSTREAMCHANNEL *stream;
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
                SNDMEMI_free(*chanBuf++);
            } while (i < stream->newsf.channels);
        }
    }
    do {
        request = SNDLINKI_pop(&stream->allocatedrequests);
        if (request == 0) break;
        SNDLINKI_push(&stream->freerequests, request);
    } while (1);
    stream->parsingrequest = 0;
    stream->state = 0;
    memset_call(&stream->cursf, 0, sizeof(stream->cursf));
    memset_call(&stream->newsf, 0, sizeof(stream->newsf));
    memset_call(&stream->cursa, 0, sizeof(stream->cursa));
    memset_call(&stream->newsa, 0, sizeof(stream->newsa));
    SNDSYS_leavecritical();
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRMI_getrequestptr);
#ifdef SKIP_ASM
// Finds a queued stream request by its handle.
SNDSTREAMREQUEST *SNDSTRMI_getrequestptr(int requestHandle) {
    SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *request;
    if (requestHandle < 0) return 0;
    stream = SNDSTRMI_getstreamptr(requestHandle & 0xFF);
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
// Returns the memory a stream needs when it reads from an existing file STREAM. 312 bytes for the stream, 40 per
// request and SNDPKTPLAY_overhead(maxChunks) for the packet player.
int SNDSTRM_overheadtap(int maxRequests, int maxChunks) {
    int overhead = maxRequests * 40 + 312;
    return overhead + SNDPKTPLAY_overhead(maxChunks);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_overhead);
#ifdef SKIP_ASM
// Returns the memory a stream with its own file queue needs.
int SNDSTRM_overhead(int maxRequests, int maxChunks) {
    int overhead;

    overhead = SNDSTRM_overheadtap(maxRequests, maxChunks);
    return overhead + STREAM_overhead(maxRequests + 2, 1, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_status);
#ifdef SKIP_ASM
// Fills a stream's status: queued requests, current request and buffered time. out[0] is the number of queued
// requests, out[1] the first one's handle and out[2] the buffered time in ms: the packet player's outstanding frames
// (SNDPKTPLAY_framesoutstanding) * 1000 / the current sample rate, or when that is 0, the file queue's buffered bytes
// (STREAM_gettable, capped at 4000000) * 1000 / the request's data rate.
int SNDSTRM_status(int streamHandle, SNDSTREAMSTATUS *status) {
    SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *request;
    unsigned int bufferedBytes;
    int requestCount;
    
    status->timebuffered = 0;
    status->currentrequest = 0;
    status->outstandingrequests = 0;
    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) return -8;
    requestCount = stream->allocatedrequests.items;
    status->outstandingrequests = requestCount;
    if (requestCount != 0) {
        request = (SNDSTREAMREQUEST *)stream->allocatedrequests.phead;
        status->currentrequest = request->sndrequesthandle;
        if (stream->cursf.samplerate == 0) return 0;
        do {
            status->timebuffered = (unsigned int)SNDPKTPLAY_framesoutstanding(stream->packetinstancehandle)
                    * 1000 / stream->cursf.samplerate;
            if (status->timebuffered != 0) return 0;
            request = SNDSTRMI_getrequestptr(status->currentrequest);
            if (request->avgdatarate == 0) return 0;
        } while (0);
        bufferedBytes = STREAM_gettable(stream->streamhandle);
        status->timebuffered = (bufferedBytes > 4000000 ? 4000000 : bufferedBytes) * 1000 / request->avgdatarate;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_requeststatus);
#ifdef SKIP_ASM
// Fills a stream request's status: state, play position, time to end and time submitted. out[0] is 3 when the request
// is no longer queued (finished), 0 before its header was parsed (continuation clear), 2 when it is the request at
// the head of the queue and 1 when it waits behind it.
int SNDSTRM_requeststatus(int requestHandle, SNDREQUESTSTATUS *status) {
    SNDSTREAMCHANNEL *stream;
    SNDSTREAMREQUEST *request;
    unsigned int sampleRate;
    status->state = 0;
    status->currenttime = 0;
    status->timetoend = 0;
    status->timebuffered = 0;
    if (requestHandle < 0 || (stream = SNDSTRMI_getstreamptr(requestHandle & 0xFF)) == 0) {
        return -8;
    }
    request = SNDSTRMI_getrequestptr(requestHandle);
    if (request != 0) {
        if (request->continuation == 0) {
            status->state = 0;
        } else {
            if (stream->allocatedrequests.phead == &request->node) {
                status->state = kSNDREQUEST_Playing;
                sampleRate = stream->cursf.samplerate;
            } else {
                status->state = kSNDREQUEST_Queued;
                sampleRate = stream->newsf.samplerate;
            }
            status->currenttime = SNDI_divide64(SNDI_multiply64(request->currentframe, 1000), sampleRate);
            status->timetoend = SNDI_divide64(SNDI_multiply64(request->totalframes - request->currentframe, 1000),
                                              sampleRate);
            status->timebuffered = request->outstandingframes * 1000 / sampleRate;
        }
    } else {
        status->state = kSNDREQUEST_Done;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_modifyhold);
#ifdef SKIP_ASM
// Changes a queued stream request's hold time. Quirk: the value is truncated to 16 bits (sign-extended), so holds
// above 32767 ms wrap.
int SNDSTRM_modifyhold(int requestHandle, int holdTime) {
    int result;
    SNDSTREAMREQUEST* request;

    result = -8;
    SNDSYS_entercritical();
    request = (SNDSTREAMREQUEST*)SNDSTRMI_getrequestptr(requestHandle);
    if (request != 0) {
        result = 0;
        request->holdtime = (short)holdTime;
    }
    SNDSYS_leavecritical();
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queueFileRequest);
#ifdef SKIP_ASM
// Queues an existing file-queue request on a stream (SNDSTRMI_queue with queue type 2).
int SNDSTRM_queueFileRequest(int streamHandle, int holdTime, int fileRequest) {
    return SNDSTRMI_queue(streamHandle, holdTime, 0, fileRequest, 2);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_queueMemory);
#ifdef SKIP_ASM
// Queues a block of memory on a stream (SNDSTRMI_queue with queue type 1).
int SNDSTRM_queueMemory(int streamHandle, int holdTime, char *buffer, int offset) {
    return SNDSTRMI_queue(streamHandle, holdTime, buffer + offset, 0, 1);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_createFromFileStream);
#ifdef SKIP_ASM
// Creates a stream that reads from an existing file STREAM (SNDSTRMI_create with fromtap set).
int SNDSTRM_createFromFileStream(int streamHandle, SNDPLAYOPTS *playOpts, int maxRequests, int maxChunks, char *mem,
                                 int memSize) {
    return SNDSTRMI_create(playOpts, maxRequests, maxChunks, mem, memSize, streamHandle, 1);
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_setVolume);
#ifdef SKIP_ASM
// Sets a stream's volume.
int SNDSTRM_setVolume(int streamHandle, int volume) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
        do { } while (0);
    }
    stream->po.vol = volume;
    SNDvol(stream->shandle, volume);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_fadeVolume);
#ifdef SKIP_ASM
// Fades a stream's volume to a target over a time.
int SNDSTRM_fadeVolume(int streamHandle, int fadeTime, int targetVol) {
    SNDSTREAMCHANNEL* stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) return -8;
    stream->po.vol = targetVol;
    SNDautovol(stream->shandle, fadeTime / 10, targetVol);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/snd/sst", SNDSTRM_getVolume);
#ifdef SKIP_ASM
// Returns a stream's current volume.
int SNDSTRM_getVolume(int streamHandle) {
    SNDSTREAMCHANNEL *stream;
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
// Sets a stream's 3D position (azimuth and elevation).
int SNDSTRM_set3dPos(int streamHandle, int azimuth, int elevation) {
    SNDSTREAMCHANNEL *stream;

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
// Sets a stream's pitch multiplier.
int SNDSTRM_pitchmult(int streamHandle, int pitchMult) {
    SNDSTREAMCHANNEL *stream;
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
// Sets a stream's dry level.
int SNDSTRM_setDryLevel(int streamHandle, int dryLevel) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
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
// Sets a stream's effect send level for an effect bus.
int SNDSTRM_setFxLevel(int streamHandle, int busIndex, int fxLevel) {
    SNDSTREAMCHANNEL *stream;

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
// Sets a stream's low-pass cutoff.
int SNDSTRM_setLowPass(int streamHandle, int lowPassCutoff) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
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
// Sets a stream's time multiplier.
int SNDSTRM_timemult(int streamHandle, int timeMult) {
    SNDSTREAMCHANNEL* stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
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
// Sets how much a stream's file queue reads ahead (forwards to STREAM_setgreedylevel).
int SNDSTRM_setgreedylevel(int streamHandle, int greedyLevel) {
    SNDSTREAMCHANNEL *stream;

    stream = SNDSTRMI_getstreamptr(streamHandle);
    if (stream == 0) {
        return -8;
    }
    STREAM_setgreedylevel(stream->streamhandle, greedyLevel);
    return 0;
}
#endif
