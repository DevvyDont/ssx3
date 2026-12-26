#include "common.h"
#include "ealib/filesys.h"
#include "ealib/stream.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realfile/stream", validatehandle);
#ifdef SKIP_ASM
// A stream's handle is a tap of it, the first one unless it comes from STREAM_taphandle. Returns 0 for a good one.
int validatehandle(int handle, STREAMHEADERtag **pstream, TAPSTRUCTtag **ptap) {
    TAPSTRUCTtag *tap = (TAPSTRUCTtag *)handle;
    STREAMHEADERtag *stream;

    if (tap == 0) {
        return 1;
    }
    stream = tap->stream;
    if (stream->id != STREAM_HEADER_ID) {
        return 1;
    }
    *ptap = tap;
    *pstream = stream;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", inbetween);
#ifdef SKIP_ASM
// Returns whether addr lies in the ring-buffer range [start, end); a range with end below start wraps.
int inbetween(unsigned int start, unsigned int end, unsigned int addr) {
    int inside;
    if (end >= start) {
        inside = 0;
        if (addr >= start) {
            if (addr < end) inside = 1;
        }
        return inside;
    }
    inside = 0;
    if (!(addr < start) || addr < end) {
        inside = 1;
    }
    return inside;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", decbufferusage);
#ifdef SKIP_ASM
// Lowers a stream's bufferusage by size under its mutex; when that takes it below the greedylevel the greedystate is
// set and, while the stream is reading (state 1), its read operation (fop) gets the high priority again
// (FILESYS_priorityop with priorityhigh).
void decbufferusage(STREAMHEADERtag *stream, int size) {
    MUTEX *mutex;
    int old, nw, lim;

    mutex = &stream->mutex;
    MUTEX_lock(mutex);
    old = stream->bufferusage;
    nw = old - size;
    stream->bufferusage = nw;
    MUTEX_unlock(mutex);
    lim = stream->greedylevel;
    if (old >= lim && nw < lim) {
        stream->greedystate = 1;
        if (stream->state == kSTREAM_RUNNING) {
            FILESYS_priorityop(stream->fop, stream->priorityhigh);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", getfreerequest);
#ifdef SKIP_ASM
// Takes a free request from a stream and gives it a new id; null when none is free. Pops the free list (freereq)
// under the stream's mutex and ORs a fresh stream_requestidcounter value (step 0x100, never 0) above the request's
// slot byte.
STREAMREQUESTtag *getfreerequest(STREAMHEADERtag *strm) {
    STREAMREQUESTtag *req;
    int nextId;
    MUTEX_lock(&strm->mutex);
    req = 0;
    if (strm->freereq != 0) {
        req = strm->freereq;
        nextId = stream_requestidcounter[0] + 0x100;
        strm->freereq = req->next;
        stream_requestidcounter[0] = nextId;
        if (nextId == 0) {
            stream_requestidcounter[0] = 0x100;
        }
        req->id = (unsigned char)req->id | stream_requestidcounter[0];
    }
    MUTEX_unlock(&strm->mutex);
    return req;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", queuerequest);
#ifdef SKIP_ASM
// Appends a request to a stream's queue.
void queuerequest(STREAMHEADERtag *strm, STREAMREQUESTtag *req) {
    STREAMREQUESTtag *last;

    req->next = 0;
    req->state = kREQUEST_PENDING;
    MUTEX_lock(&strm->mutex);
    last = strm->lastreq;
    if (last == 0) {
        req->prev = 0;
        strm->firstreq = req;
        strm->curreq = req;
        strm->lastreq = req;
    } else {
        req->prev = last;
        strm->lastreq->next = req;
        strm->lastreq = req;
    }
    MUTEX_unlock(&strm->mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", locaterequest1);
#ifdef SKIP_ASM
// Returns a stream's request with this id (slot = low byte, into the request array of `requests` entries) when the id
// matches and the request is in use (state not 0); otherwise 0.
STREAMREQUESTtag *locaterequest1(STREAMHEADERtag *stream, int requestId) {
    int slot;
    STREAMREQUESTtag *req;

    slot = requestId & 0xFF;
    if (slot >= stream->requests) {
        return 0;
    }
    req = &stream->request[slot];
    if (requestId == req->id) {
        return (req->state == kREQUEST_FREE) ? 0 : req;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", freerequest);
#ifdef SKIP_ASM
// Unlinks a request from a stream's queue (firstreq, lastreq; curreq moves to a neighbour) and pushes it on the free
// list (freereq), marking it unused.
void freerequest(STREAMHEADERtag *stream, STREAMREQUESTtag *n) {
    if (n == stream->firstreq) {
        stream->firstreq = n->next;
    } else {
        n->prev->next = n->next;
    }
    if (n == stream->lastreq) {
        stream->lastreq = n->prev;
    } else {
        n->next->prev = n->prev;
    }
    if (n == stream->curreq) {
        STREAMREQUESTtag *neighbor = n->next;
        if (neighbor == 0) neighbor = n->prev;
        stream->curreq = neighbor;
    }
    n->state = 0;
    n->next = stream->freereq;
    stream->freereq = n;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", filterchunk);
#ifdef SKIP_ASM
// Returns the tap for a stream chunk: the first filter whose mask/value matches the chunk's type, or -2.
int filterchunk(STREAMHEADERtag *stream, STREAMCHUNKHDR *chunk) {
    int i;
    int type = chunk->type;

    for (i = 0; i < stream->filters; i++) {
        if ((type & stream->filter[i].mask) == stream->filter[i].value) {
            return stream->filter[i].tapnum;
        }
    }
    return -2;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", parsechunks);
#ifdef SKIP_ASM
// n, padded so that p + n is on a 64-byte boundary
#define ALIGN64(n, p) ((((n) + ((int)(p) & 0x3F) + 0x3F) & ~0x3F) - ((int)(p) & 0x3F))

// Hands the newly read chunks of a stream to its taps; returns 1 when the current request's end chunk was reached.
int parsechunks(STREAMHEADERtag *self) {
    STREAMREQUESTtag *current;
    STREAMCHUNKHDR *chunk;
    MUTEX *mutex;
    int len;
    int tapnum;
    int busy;
    int old;
    int nw;
    int lim;
    TAPSTRUCTtag *tap;

    current = self->curreq;
    while (self->dataend - self->datatail >= 8) {
        chunk = (STREAMCHUNKHDR *)self->datatail;
        len = chunk->size;
        if (len & 0xFF000000) {
            chunk->type = current->endchunkid;
            len = 8;
            chunk->size = 8;
        }
        if (self->dataend < self->datatail + len) {
            break;
        }
        if (chunk->type == current->endchunkid) {
            len = ALIGN64(len, self->datatail);
        }
        tapnum = filterchunk(self, chunk);
        if (tapnum < 0) {
            mutex = &self->mutex;
            MUTEX_lock(mutex);
            busy = current->state == kREQUEST_CANCELED;
            if (!busy) {
                chunk->type = kSTREAMCHUNK_RELEASED;
                self->datatail += len;
            }
            MUTEX_unlock(mutex);
        } else {
            chunk->size = len | (tapnum << 24);
            MUTEX_lock(&self->mutex);
            busy = current->state == kREQUEST_CANCELED;
            if (!busy) {
                tap = &self->tap[tapnum - 1];
                tap->gettable += len;
                if (tap->gettable == len) {
                    tap->getptr = (char *)chunk;
                }
                old = self->bufferusage;
                nw = old + len;
                self->bufferusage = nw;
                self->datatail += len;
                lim = self->greedylevel;
                if (old < lim && nw >= lim) {
                    self->greedystate = 0;
                }
            }
            MUTEX_unlock(&self->mutex);
        }
        if (busy) {
            if (chunk->type != current->endchunkid) {
                len = ALIGN64(len, self->datatail);
                chunk->size = len | (tapnum << 24);
            }
            return 0;
        }
        if (chunk->type == current->endchunkid) {
            return 1;
        }
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", opencallback);
#ifdef SKIP_ASM
// Open callback of a stream: completes the open, stores the file handle (fhandle) and, when it opened, restarts the
// stream (restartstream with priorityhigh).
void opencallback(int request, int status, void *userdata) {
    STREAMHEADERtag *stream = userdata;
    int fileHandle;

    fileHandle = FILESYS_completeop(stream->fop);
    stream->fhandle = fileHandle;
    if (fileHandle != 0) {
        restartstream(stream, stream->priorityhigh);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", closecallback);
#ifdef SKIP_ASM
// Close callback of a stream: completes the close and opens the next file (fname, priorityhigh) with callback
// opencallback.
void closecallback(int request, int status, void *userdata) {
    STREAMHEADERtag *stream = userdata;
    int opHandle;

    FILESYS_completeop(stream->fop);
    opHandle = FILESYS_open(stream->fname, 1, stream->priorityhigh, stream);
    stream->fop = opHandle;
    if (opHandle != 0) {
        FILESYS_callbackop(opHandle, opencallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", readcallback);
#ifdef SKIP_ASM
// Read callback of a stream: accounts the bytes read, hands complete chunks to the taps (parsechunks) and starts the
// next read or the next request.
void readcallback(int request, int status, void *userdata) {
    STREAMHEADERtag *stream = userdata;
    STREAMREQUESTtag *current = stream->curreq;
    int n;
    int flag;
    int finished;
    if (current->type == kREAD_MEMORY) {
        n = stream->readsize;
        flag = stream->foffset + n >= current->parm;
    } else {
        n = FILESYS_completeop(stream->fop);
        flag = n < stream->readsize;
    }
    stream->foffset += n;
    stream->dataend += n;
    finished = parsechunks(stream);
    if (current->state == kREQUEST_CANCELED || flag || finished != 0) {
        if (current->state != kREQUEST_CANCELED) {
            MUTEX_lock(&stream->mutex);
            if (current->state != kREQUEST_CANCELED) current->state = kREQUEST_COMPLETED;
            MUTEX_unlock(&stream->mutex);
        }
        startnextrequest(stream, stream->priorityhigh);
    } else {
        restartstream(stream, stream->priorityhigh - 1);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", startnextrequest);
#ifdef SKIP_ASM
// Moves a stream on to its next queued file request.
void startnextrequest(STREAMHEADERtag *self, int priority) {
    STREAMREQUESTtag *job;
    int none;
    char *tail;
    job = 0;
    MUTEX_lock(&self->mutex);
    if (self->curreq == 0) {
        none = 1;
    } else {
        STREAMREQUESTtag *cur = self->curreq;
        none = 0;
        if (cur->state != kREQUEST_PENDING) {
            if (cur->next == 0) {
                none = 1;
            } else {
                self->curreq = cur->next;
            }
        }
    }
    if (none) {
        self->state = kSTREAM_IDLE;
    } else {
        job = self->curreq;
        tail = self->datatail;
        job->state = kREQUEST_EXECUTING;
        job->datastart = tail;
    }
    MUTEX_unlock(&self->mutex);
    if (!none) {
        self->dataend = self->datatail;
        if (job->type == kREAD_MEMORY) {
            self->foffset = 0;
        } else {
            char *nm = self->fname;
            int opHandle;
            self->foffset = job->parm;
            if (strcmp(job->fname, nm) != 0) {
                strcpy(nm, job->fname);
                if (self->fhandle == 0) {
                    opHandle = FILESYS_open(nm, 1, priority, self);
                    self->fop = opHandle;
                    if (opHandle != 0) {
                        FILESYS_callbackop(opHandle, opencallback);
                    }
                } else {
                    opHandle = FILESYS_close(self->fhandle, priority, self);
                    self->fop = opHandle;
                    if (opHandle != 0) {
                        FILESYS_callbackop(opHandle, closecallback);
                    }
                }
                return;
            }
        }
        restartstream(self, priority);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", restartstream);
#ifdef SKIP_ASM
// Restarts a stream's reading: drops consumed chunks, frees finished requests, makes room in the buffer and starts
// the next read of the current request.
void restartstream(STREAMHEADERtag *strm, int priority) {
    STREAMCHUNKHDR *chunk;
    char *rd;
    char *wr;
    int avail;
    STREAMREQUESTtag *cur;

    while (strm->datastart != strm->datatail) {
        chunk = (STREAMCHUNKHDR *)strm->datastart;
        if (chunk->type == kSTREAMCHUNK_WRAP) {
            strm->datastart = strm->bufferstart;
        } else if (chunk->type == kSTREAMCHUNK_RELEASED) {
            strm->datastart += chunk->size;
        } else {
            break;
        }
    }
    MUTEX_lock(&strm->mutex);
    for (;;) {
        STREAMREQUESTtag *first = strm->firstreq;
        STREAMREQUESTtag *nextReq = first->next;
        if (nextReq == 0 || nextReq->state == kREQUEST_PENDING
            || inbetween((unsigned int)strm->datastart, (unsigned int)strm->dataend,
                         (unsigned int)(nextReq->datastart - 1))) {
            break;
        }
        freerequest(strm, first);
    }
    MUTEX_unlock(&strm->mutex);
    rd = strm->datastart;
    wr = strm->dataend;
    if (wr < rd) {
        avail = rd - wr - 65;
    } else {
        int used;
        avail = strm->bufferend - wr - 0x40;
        if (avail >= strm->readblocksize) {
            goto fill;
        }
        used = wr - strm->datatail;
        if (strm->curreq->type == kREAD_MEMORY) {
            if (rd - strm->bufferstart < used + 1) {
                strm->state = kSTREAM_STOPPED;
                return;
            }
        } else if (rd - strm->bufferstart - 0x40 < used + 1) {
            strm->state = kSTREAM_STOPPED;
            return;
        }
        if ((used & 0x3F) == 0 || strm->curreq->type == kREAD_MEMORY) {
            strm->bufferstart = strm->actualbufferstart;
        } else {
            strm->bufferstart = strm->actualbufferstart - (used % 0x40 - 0x40);
        }
        MEM_copy(strm->bufferstart, strm->datatail, used);
        chunk = (STREAMCHUNKHDR *)strm->datatail;
        chunk->type = kSTREAMCHUNK_WRAP;
        chunk->size = 8;
        strm->datatail = strm->bufferstart;
        strm->dataend = strm->bufferstart + used;
        if (((STREAMCHUNKHDR *)strm->datastart)->type == kSTREAMCHUNK_WRAP) {
            strm->datastart = strm->bufferstart;
            avail = strm->bufferend - strm->dataend - 0x40;
        } else {
            avail = strm->datastart - strm->dataend - 1;
        }
    }
    if (avail < strm->readblocksize) {
        strm->state = kSTREAM_STOPPED;
        return;
    }
fill:
    cur = strm->curreq;
    if (cur->type == kREAD_MEMORY) {
        if (cur->parm < strm->foffset + avail) {
            strm->readsize = cur->parm - strm->foffset;
        } else {
            strm->readsize = avail;
        }
        MEM_copy(strm->dataend, cur->address, strm->readsize);
        cur->address += strm->readsize;
        readcallback(0, 0, strm);
    } else {
        strm->readsize = strm->readblocksize;
        strm->fop = FILESYS_read(strm->fhandle, strm->foffset, strm->dataend, strm->readblocksize, priority, strm);
        if (strm->fop != 0) {
            FILESYS_callbackop(strm->fop, readcallback);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_overhead);
#ifdef SKIP_ASM
// Returns the bookkeeping memory a stream needs for its request, filter and tap counts. requests * 0x124 + filters *
// 0xC + taps * 0x10 + 0x1C0 bytes.
int STREAM_overhead(int requests, int filters, int taps) {
    int subtotal = filters * 0xC + 0x180;
    return requests * 292 + subtotal + taps * 0x10 + 0x40;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_create);
#ifdef SKIP_ASM
// Creates a stream in a caller-supplied buffer; returns its handle (the first tap; 0 on failure).
int STREAM_create(int requests, int filters, int taps, char *mem, int size) {
    int avail;
    STREAMHEADERtag *strm;
    STREAMREQUESTtag *request;
    FILTERSTRUCTtag *filter;
    TAPSTRUCTtag *tap;
    char *data;
    int i;

    avail = size - STREAM_overhead(requests, filters, taps);
    if (avail < 0x1800) {
        return 0;
    }
    if (requests < 2) {
        return 0;
    }
    if (requests > 0x100) {
        return 0;
    }
    if (filters < 1 || filters > 0x10) {
        return 0;
    }
    if (taps <= 0 || filters < taps) {
        return 0;
    }
    strm = (STREAMHEADERtag *)mem;
    strm->id = STREAM_HEADER_ID;
    MUTEX_create(&strm->mutex);
    // ORIGINAL-PTR: carves one caller-supplied block (allocator-style): the request / filter / tap arrays follow the
    // 0x180-byte STREAMHEADERtag and the data area starts at the next 64-byte boundary (STREAM_overhead's sizes).
    request = (STREAMREQUESTtag *)(mem + 0x180);
    strm->request = request;
    strm->requests = requests;
    filter = (FILTERSTRUCTtag *)&request[requests];
    strm->filter = filter;
    strm->filters = filters;
    tap = (TAPSTRUCTtag *)&filter[filters];
    strm->tap = tap;
    strm->taps = taps;
    data = (char *)(((int)&tap[taps] & ~0x3F) + 0x40);
    strm->actualbufferstart = data;
    strm->bufferstart = data;
    strm->bufferend = mem + size;
    strm->state = kSTREAM_IDLE;
    strm->prioritylow = 150;
    strm->priorityhigh = 50;
    strm->greedylevel = 0;
    strm->greedystate = 0;
    strm->bufferusage = 0;
    strm->datastart = data;
    strm->datatail = data;
    strm->dataend = data;
    strm->firstreq = 0;
    strm->curreq = 0;
    strm->lastreq = 0;
    strm->freereq = request;
    MEM_clear(strm->fname, 0x100);
    strm->fhandle = 0;
    if (avail < 0x4000) {
        strm->readblocksize = 0x800;
    } else if (avail < 0x8000) {
        strm->readblocksize = 0x1000;
    } else if (avail < 0x10000) {
        strm->readblocksize = 0x2000;
    } else if (avail < 0x20000) {
        strm->readblocksize = 0x4000;
    } else {
        strm->readblocksize = 0x8000;
    }
    for (i = 0; i < requests; i++) {
        STREAMREQUESTtag *entry;

        entry = &strm->request[i];
        entry->id = i;
        entry->state = 0;
        entry->next = &strm->request[i + 1];
    }
    strm->request[requests - 1].next = 0;
    for (i = 0; i < filters; i++) {
        FILTERSTRUCTtag *entry;

        entry = &strm->filter[i];
        entry->mask = 0;
        entry->value = 0;
        entry->tapnum = 1;
    }
    for (i = 0; i < taps; i++) {
        TAPSTRUCTtag *entry;

        entry = &strm->tap[i];
        entry->stream = strm;
        entry->tapnum = i + 1;
        entry->gettable = 0;
    }
    return (int)strm->tap;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_setfilter);
#ifdef SKIP_ASM
// Sets filter channel (1-based) of an idle stream: chunks whose type & typeMask equals typeValue go to tap tapNum (-1
// and -2 are special targets).
void STREAM_setfilter(int handle, int channel, int typeMask, int typeValue, int tapNum) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    if (validatehandle(handle, &stream, &tap) == 0 && channel > 0) {
        int count = stream->filters;
        if (count >= channel && (channel != count || (typeMask | typeValue) == 0)
            && (tapNum > 0 || tapNum == -1 || tapNum == -2) && stream->taps >= tapNum
                    && stream->state == kSTREAM_IDLE) {
            FILTERSTRUCTtag *filter = &stream->filter[channel - 1];
            filter->mask = typeMask;
            filter->value = typeValue;
            filter->tapnum = tapNum;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_destroy);
#ifdef SKIP_ASM
// Destroys a stream: stops it, waits for its I/O, closes its file.
void STREAM_destroy(int handle) {
    STREAMHEADERtag *strm;
    TAPSTRUCTtag *tap;
    if (validatehandle(handle, &strm, &tap) == 0) {
        STREAM_kill(handle);
        while (strm->state == kSTREAM_RUNNING) {
            if (THREAD_iscurrent(0) != 0)
                SYNCTASK_run(0);
            THREAD_yield(0);
        }
        strm->id = 0;
        MUTEX_destroy(&strm->mutex);
        if (strm->fhandle != 0)
            FILESYS_closesync(strm->fhandle, 100);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_setpriority);
#ifdef SKIP_ASM
// Sets a stream's two read priorities: low and high.
void STREAM_setpriority(int handle, int low, int high) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) == 0) {
        stream->prioritylow = low;
        stream->priorityhigh = high;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_setgreedylevel);
#ifdef SKIP_ASM
// Sets a stream's greedylevel; when the bufferusage moves across it, the greedy state follows
// (STREAM_setgreedystate).
void STREAM_setgreedylevel(int handle, int threshold) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    if (validatehandle(handle, &stream, &tap) == 0) {
        int old = stream->greedylevel;
        stream->greedylevel = threshold;
        {
            int lim = stream->bufferusage;
            if ((lim < old) != (lim < threshold)) {
                STREAM_setgreedystate(handle, lim < threshold);
            }
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_setgreedystate);
#ifdef SKIP_ASM
// Sets a stream's greedy state; turning it on while the stream reads (state 1) raises its pending read (fop) to the
// high priority (FILESYS_priorityop with priorityhigh).
void STREAM_setgreedystate(int streamHandle, int greedyState) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(streamHandle, &stream, &tap) == 0) {
        stream->greedystate = greedyState;
        if (greedyState != 0) {
            if (stream->state == kSTREAM_RUNNING) {
                FILESYS_priorityop(stream->fop, stream->priorityhigh);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_taphandle);
#ifdef SKIP_ASM
// Returns the handle of a stream's tap k (1-based; its entry in the tap array), or 0 for a bad handle or tap.
int STREAM_taphandle(int handle, int k) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    if (k <= 0 || stream->taps < k) {
        return 0;
    }
    return (int)&stream->tap[k - 1];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_tapnum);
#ifdef SKIP_ASM
// Returns the tap number (tapnum) of a tap handle, or 0 for a bad handle.
int STREAM_tapnum(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return tap->tapnum;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_queuefile);
#ifdef SKIP_ASM
// Queues a file (from an offset up to an end chunk id) for streaming; returns the request id (0 on failure).
int STREAM_queuefile(int handle, char *name, int offset, int endchunkid) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *node;
    int old;
    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    node = getfreerequest(stream);
    if (node == 0) {
        return 0;
    }
    node->type = kREAD_FILE;
    strncpy(node->fname, name, 0xFF);
    node->parm = offset;
    node->endchunkid = endchunkid;
    queuerequest(stream, node);
    MUTEX_lock(&stream->mutex);
    old = stream->state;
    if (old == kSTREAM_IDLE) {
        stream->state = kSTREAM_RUNNING;
    }
    MUTEX_unlock(&stream->mutex);
    if (old == kSTREAM_IDLE) {
        if (stream->greedystate != 0) {
            startnextrequest(stream, stream->priorityhigh);
        } else {
            startnextrequest(stream, stream->prioritylow);
        }
    }
    return node->id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_queuemem);
#ifdef SKIP_ASM
// Queues a memory block on a stream; returns the request id, or 0 for a bad handle or no free request.
int STREAM_queuemem(int handle, char *data, int n, int key) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *request;
    STREAMCHUNKHDR *chunk;
    int chunkLen, prevState;
    if (validatehandle(handle, &stream, &tap) != 0) return 0;
    request = getfreerequest(stream);
    if (request == 0) return 0;
    if (n == 0) {
        chunk = (STREAMCHUNKHDR *)data;
        if (chunk->type != key) {
            do {
                chunkLen = chunk->size;
                // ORIGINAL-PTR: stream chunks are variable-length records ({type, size} header, size bytes each).
                chunk = (STREAMCHUNKHDR *)((char *)chunk + chunkLen);
                n += chunkLen;
            } while (chunk->type != key);
        }
        n += chunk->size;
    }
    request->parm = n;
    request->address = data;
    request->endchunkid = key;
    request->type = kREAD_MEMORY;
    queuerequest(stream, request);
    MUTEX_lock(&stream->mutex);
    prevState = stream->state;
    if (prevState == kSTREAM_IDLE) stream->state = kSTREAM_RUNNING;
    MUTEX_unlock(&stream->mutex);
    if (prevState == kSTREAM_IDLE) startnextrequest(stream, 0);
    return request->id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_cancelrequest);
#ifdef SKIP_ASM
// Cancels a stream request and throws away the chunks it already delivered.
void STREAM_cancelrequest(int hnd, int id) {
    STREAMHEADERtag *st;
    TAPSTRUCTtag *tap;
    char *head;
    char *from;
    char *to;
    STREAMREQUESTtag *request;
    STREAMREQUESTtag *nx;
    int fail;
    int i;

    from = 0;
    to = 0;
    head = 0;
    if (validatehandle(hnd, &st, &tap) != 0) {
        return;
    }
    MUTEX_lock(&st->mutex);
    request = locaterequest1(st, id);
    if (request == 0 || request->state == kREQUEST_CANCELED) {
        fail = 1;
    } else if (request->state == kREQUEST_PENDING) {
        freerequest(st, request);
        fail = 1;
    } else {
        request->state = kREQUEST_CANCELED;
        head = st->datastart;
        if (request == st->firstreq) {
            from = head;
        } else {
            from = request->datastart;
        }
        nx = request->next;
        if (nx == 0 || nx->state == kREQUEST_PENDING) {
            to = st->datatail;
        } else {
            to = nx->datastart;
        }
        fail = 0;
    }
    MUTEX_unlock(&st->mutex);
    if (fail) {
        return;
    }
    for (i = 0; i < st->taps; i++) {
        tap = &st->tap[i];
        if (tap->gettable <= 0) {
            continue;
        }
        if (inbetween((unsigned int)head, (unsigned int)from, (unsigned int)tap->getptr)) {
            STREAMCHUNKHDR *chunk = (STREAMCHUNKHDR *)from;
            int tag = tap->tapnum << 24;
            int len;

            while ((char *)chunk != to) {
                if (chunk->type == kSTREAMCHUNK_WRAP) {
                    chunk = (STREAMCHUNKHDR *)st->bufferstart;
                } else {
                    len = chunk->size & 0xFFFFFF;
                    if ((chunk->size & 0xFF000000) == tag) {
                        MUTEX_lock(&st->mutex);
                        tap->gettable -= len;
                        MUTEX_unlock(&st->mutex);
                        decbufferusage(st, len);
                        chunk->type = kSTREAMCHUNK_RELEASED;
                        chunk->size = len;
                    }
                    // ORIGINAL-PTR: stream chunks are variable-length records ({type, size} header, size bytes each).
                    chunk = (STREAMCHUNKHDR *)((char *)chunk + len);
                }
            }
        } else if (inbetween((unsigned int)from, (unsigned int)to, (unsigned int)tap->getptr)) {
            do {
                STREAMCHUNKHDR *taken = STREAM_get((int)tap);
                STREAM_release((int)tap, taken);
            } while (tap->gettable > 0 && inbetween((unsigned int)from, (unsigned int)to, (unsigned int)tap->getptr));
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_kill);
#ifdef SKIP_ASM
// Stops a stream and empties it.
// FAKEMATCH: the volatile view of the stream; every other function reads it plain.
void STREAM_kill(int streamHandle) {
    volatile STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *last;
    STREAMCHUNKHDR *chunk;
    int i, size, pad;

    size = 0;
    if (validatehandle(streamHandle, (STREAMHEADERtag **)&stream, &tap) != 0) {
        return;
    }
    last = stream->lastreq;
    if (last == 0) {
        return;
    }
    while ((unsigned int)(last->state - kREQUEST_PENDING) < 2) {        // pending or executing
        STREAM_cancelrequest(streamHandle, last->id);
        last = stream->lastreq;
    }
    while (stream->firstreq != stream->curreq) {
        freerequest((STREAMHEADERtag *)stream, stream->firstreq);
    }
    stream->curreq->state = kREQUEST_CANCELED;
    for (i = 0; i < stream->taps; i++) {
        stream->tap[i].gettable = 0;
    }
    decbufferusage((STREAMHEADERtag *)stream, stream->bufferusage);
    chunk = (STREAMCHUNKHDR *)stream->datastart;
    while ((char *)chunk != stream->datatail) {
        if (chunk->type == kSTREAMCHUNK_WRAP) {
            chunk = (STREAMCHUNKHDR *)stream->bufferstart;
        } else {
            size = chunk->size & 0xFFFFFF;
            chunk->type = kSTREAMCHUNK_RELEASED;
            chunk->size = size;
            chunk = (STREAMCHUNKHDR *)((char *)chunk + size);
        }
    }
    if (stream->state == kSTREAM_STOPPED) {
        if ((char *)chunk == stream->bufferstart) {
            stream->bufferstart = stream->datatail = stream->actualbufferstart;
        } else {
            // the last chunk grows to a multiple of 64 bytes
            pad = 0x40 - ((int)stream->datatail & 0x3F);
            if (pad == 0x40) {
                pad = 0;
            }
            chunk = (STREAMCHUNKHDR *)(stream->datatail - size);
            size += pad;
            chunk->size = size;
            stream->datatail += pad;
        }
        stream->state = kSTREAM_IDLE;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_get);
#ifdef SKIP_ASM
// Returns the next chunk for a tap and moves the tap on: takes the tap's read position (getptr), clears the tap tag
// in its size, lowers the tap's byte count (gettable) and, while data is left, finds the next chunk tagged for the
// tap (following wrap markers to bufferstart).
STREAMCHUNKHDR *STREAM_get(int tapHandle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    char *chunkPtr;
    STREAMCHUNKHDR *chunk;
    char *next;
    int n;
    int rem;
    int tag;
    if (validatehandle(tapHandle, &stream, &tap) != 0) return 0;
    if (tap->gettable == 0) return 0;
    chunkPtr = tap->getptr;
    chunk = (STREAMCHUNKHDR *)chunkPtr;
    n = chunk->size & 0xFFFFFF;
    chunk->size = n;
    MUTEX_lock(&stream->mutex);
    rem = tap->gettable - n;
    tap->gettable = rem;
    MUTEX_unlock(&stream->mutex);
    if (rem > 0) {
        next = chunkPtr + n;
        tag = tap->tapnum << 24;
        while ((((STREAMCHUNKHDR *)next)->size & 0xFF000000) != tag) {
            if (((STREAMCHUNKHDR *)next)->type == kSTREAMCHUNK_WRAP) {
                next = stream->bufferstart;
            } else {
                n = ((STREAMCHUNKHDR *)next)->size & 0xFFFFFF;
                next += n;
            }
        }
        tap->getptr = next;
    }
    return chunk;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_release);
#ifdef SKIP_ASM
// Gives a chunk back to its stream: marks it released (-2), lowers the buffer usage (decbufferusage) and restarts a
// stalled stream (state 2 to 1; restartstream with priorityhigh when greedy, else prioritylow).
void STREAM_release(int handle, STREAMCHUNKHDR *chunk) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    int state;
    if (validatehandle(handle, &stream, &tap) == 0 && (char *)chunk >= stream->bufferstart
        && stream->bufferend - 8 >= (char *)chunk && chunk->type != kSTREAMCHUNK_RELEASED) {
        chunk->type = kSTREAMCHUNK_RELEASED;
        decbufferusage(stream, chunk->size);
        MUTEX_lock(&stream->mutex);
        state = stream->state;
        if (state == kSTREAM_STOPPED) stream->state = kSTREAM_RUNNING;
        MUTEX_unlock(&stream->mutex);
        if (state == kSTREAM_STOPPED) {
            if (stream->greedystate != 0) restartstream(stream, stream->priorityhigh);
            else restartstream(stream, stream->prioritylow);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_gettable);
#ifdef SKIP_ASM
// Returns the bytes a tap has ready (gettable), or 0 for a bad handle.
int STREAM_gettable(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return tap->gettable;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_state);
#ifdef SKIP_ASM
// Returns a stream's state (0 idle, 1 reading, 2 stalled for room), or 0 for a bad handle.
int STREAM_state(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->state;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_isendofstream);
#ifdef SKIP_ASM
// Returns whether a stream has ended for a tap: the stream is idle and the tap has nothing left (gettable 0).
int STREAM_isendofstream(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->state == kSTREAM_IDLE && tap->gettable == 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_buffersize);
#ifdef SKIP_ASM
// Returns a stream's buffer size: bufferend minus actualbufferstart; 0 for a bad handle.
int STREAM_buffersize(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->bufferend - stream->actualbufferstart;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_bufferusage);
#ifdef SKIP_ASM
// Returns a stream's bufferusage, or 0 for a bad handle.
int STREAM_bufferusage(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->bufferusage;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_taprequestid);
#ifdef SKIP_ASM
// Returns the id of the request a tap is currently reading: the queued request whose data range holds the tap's read
// position (getptr), found under the mutex. 0 for a bad handle or an empty tap.
int STREAM_taprequestid(int tapHandle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *cur;
    STREAMREQUESTtag *request;
    char *start;
    char *reqStart;
    char *readPos;
    if (validatehandle(tapHandle, &stream, &tap)) return 0;
    if (tap->gettable == 0) return 0;
    MUTEX_lock(&stream->mutex);
    cur = stream->firstreq;
    start = stream->datastart;
    readPos = tap->getptr;
    while ((request = cur->next) != 0) {
        if (request->state == kREQUEST_PENDING) break;
        reqStart = request->datastart;
        if (inbetween((unsigned int)start, (unsigned int)reqStart, (unsigned int)readPos)) break;
        cur = cur->next;
        start = reqStart;
    }
    MUTEX_unlock(&stream->mutex);
    return cur->id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_requeststate);
#ifdef SKIP_ASM
// Returns the state of a stream request (1 queued, 3 done, 4 cancelled), or 0 for a bad handle or an unknown request.
int STREAM_requeststate(int handle, int requestId) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *request;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    request = locaterequest1(stream, requestId);
    if (request == 0) {
        return 0;
    }
    return request->state;
}
#endif
