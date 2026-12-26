#include "common.h"
#include "ealib/filesys.h"
#include "ealib/stream.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "libc.h"

#ifdef SKIP_ASM
/* A handle word has OP_def's layout (a union over its int id), so its pool index is read through OP_def::sep. */
static inline int hValid_D1D8(int h) {
    return h != 0
        && ((h & 0xFFFFF) == (((unsigned int)gFileDevice.oplist[((OP_def *)&h)->sep.index].op.id) & 0xFFFFF));
}

int FILESYS_waitop(int ophandle);
extern void freeop_p(void *) __asm__("freeop");
extern void freehandle_p(void *) __asm__("freehandle");
int FILESYS_completeop(int ophandle);
extern void iFILESYS_ExecCommand();
extern void iFILE_perror();
int FILESYS_open(char *name, int modeflags, int priority, void *userdata);
extern void iFILE_perror_D5A0(FILEOPERATION_def *) __asm__("iFILE_perror");
extern void iFILESYS_ExecCommand_D5A0(FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");
int FILESYS_close(int filehandle, int priority, void *userdata);
int FILESYS_closesync(int filehandle, int priority);
extern void FILESYS_callbackop(int, void *);
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", validatehandle);
#ifdef SKIP_ASM
int validatehandle_impl(int **arg0, int **arg1, int ***arg2) __asm__("validatehandle");
/**
 * Checks a stream tap handle and resolves its stream header.
 *
 * @p handle points at the tap, whose first word points at the stream header; the header must start with 'STRM'.
 *
 * @param handle  the tap handle
 * @param strmptr  receives the stream header
 * @param tapptr  receives the tap
 * @return 0 when valid, 1 otherwise
 */
int validatehandle_impl(int **handle, int **strmptr, int ***tapptr) {
    int *temp_7;

    if (handle == 0) {
        return 1;
    }
    temp_7 = *handle;
    if (*temp_7 != STREAM_HEADER_ID) {
        return 1;
    }
    *tapptr = handle;
    *strmptr = temp_7;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", inbetween);
#ifdef SKIP_ASM
/**
 * Returns whether @p addr lies in the ring-buffer range [@p start, @p end); a range with @p end below @p start wraps.
 *
 * @param start  the range start
 * @param end  the range end
 * @param addr  the address to test
 * @return 1 when inside, else 0
 */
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
void FILESYS_priorityop_FC48(int, int) __asm__("FILESYS_priorityop");

/**
 * Lowers a stream's bufferusage by @p size under its mutex; when that takes it below the greedylevel the greedystate
 * is set and, while the stream is reading (state 1), its read operation (fop) gets the high priority again
 * (FILESYS_priorityop with priorityhigh).
 *
 * @param stream  the stream header
 * @param size  the bytes released
 */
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
        if (stream->state == 1) {
            FILESYS_priorityop_FC48(stream->fop, stream->priorityhigh);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", getfreerequest);
#ifdef SKIP_ASM
/**
 * Takes a free request from a stream and gives it a new id; null when none is free.
 *
 * Pops the free list (freereq) under the stream's mutex and ORs a fresh stream_requestidcounter value (step 0x100,
 * never 0) above the request's slot byte.
 *
 * @param strm  the stream header
 * @return the request, or null
 */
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
/**
 * Appends a request to a stream's queue.
 *
 * Marks the request pending (state 1, no next link) and links it after the tail (lastreq), or makes it firstreq,
 * curreq and lastreq of an empty queue, under the stream's mutex.
 *
 * @param strm  the stream header
 * @param req  the request
 */
void queuerequest(STREAMHEADERtag *strm, STREAMREQUESTtag *req) {
    STREAMREQUESTtag *last;

    req->next = 0;
    req->state = 1;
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
/**
 * Returns a stream's request with this id (slot = low byte, into the request array of `requests` entries) when the id
 * matches and the request is in use (state not 0); otherwise 0.
 *
 * @param stream  the stream header
 * @param requestId  the request id
 * @return the request, or 0
 */
STREAMREQUESTtag *locaterequest1(STREAMHEADERtag *stream, int requestId) {
    int slot;
    STREAMREQUESTtag *req;

    slot = requestId & 0xFF;
    if (slot >= stream->requests) {
        return 0;
    }
    req = &stream->request[slot];
    if (requestId == req->id) {
        return (req->state == 0) ? 0 : req;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", freerequest);
#ifdef SKIP_ASM
/**
 * Unlinks a request from a stream's queue (firstreq, lastreq; curreq moves to a neighbour) and pushes it on the free
 * list (freereq), marking it unused.
 *
 * @param stream  the stream header
 * @param n  the request
 */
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
struct E_FE88 { int mask; int value; int result; };
struct T_FE88 { char pad[0x1C]; struct E_FE88 *ents; int count; };

/**
 * Returns the tap for a stream chunk: the first filter (+0x1C, count +0x20) whose mask/value matches the chunk's type,
 * or -2.
 *
 * @param table  the stream header
 * @param key  the chunk header (type first)
 * @return the tap number, or -2
 */
int filterchunk(struct T_FE88 *table, int *key) {
    int i;
    int k = *key;
    for (i = 0; i < table->count; i++) {
        if ((k & table->ents[i].mask) == table->ents[i].value) {
            return table->ents[i].result;
        }
    }
    return -2;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", parsechunks);
#ifdef SKIP_ASM
extern int filterchunk_FED0(STREAMHEADERtag *, STREAMCHUNKHDR *) __asm__("filterchunk");

/* pads n so that p + n ends on a 64-byte boundary */
#define ALIGN64_FED0(n, p) ((((n) + ((int)(p) & 0x3F) + 0x3F) & ~0x3F) - ((int)(p) & 0x3F))

/**
 * Hands the newly read chunks of a stream to its taps; returns 1 when the current request's end chunk was reached.
 *
 * Walks the chunk headers from datatail while a whole header and chunk are in (up to dataend). A size with a top byte
 * set marks a padding chunk. The end chunk (type = the current request's endchunkid) is padded to 64 bytes. Each chunk
 * is tagged with its tap (filterchunk) and added to the tap's gettable, the stream's bufferusage goes up (clearing the
 * greedystate at the greedylevel) and datatail moves on; a chunk with no tap is marked -2. A cancelled request (state
 * 4) stops the walk.
 *
 * @return 1 at the end chunk, else 0
 */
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
            len = ALIGN64_FED0(len, self->datatail);
        }
        tapnum = filterchunk_FED0(self, chunk);
        if (tapnum < 0) {
            mutex = &self->mutex;
            MUTEX_lock(mutex);
            busy = current->state == 4;
            if (!busy) {
                chunk->type = -2;
                self->datatail += len;
            }
            MUTEX_unlock(mutex);
        } else {
            chunk->size = len | (tapnum << 24);
            MUTEX_lock(&self->mutex);
            busy = current->state == 4;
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
                len = ALIGN64_FED0(len, self->datatail);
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
/**
 * Open callback of a stream: completes the open, stores the file handle (fhandle) and, when it opened, restarts the
 * stream (restartstream with priorityhigh).
 *
 * @param request  the open operation's handle
 * @param status  its status
 * @param stream  the stream header
 */
void opencallback(int request, int status, STREAMHEADERtag *stream) {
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
void FILESYS_callbackop_0118(int, void *) __asm__("FILESYS_callbackop");

/**
 * Close callback of a stream: completes the close and opens the next file (fname, priorityhigh) with callback
 * opencallback.
 *
 * @param request  the close operation's handle
 * @param status  its status
 * @param stream  the stream header
 */
void closecallback(int request, int status, STREAMHEADERtag *stream) {
    int opHandle;

    FILESYS_completeop(stream->fop);
    opHandle = FILESYS_open(stream->fname, 1, stream->priorityhigh, stream);
    stream->fop = opHandle;
    if (opHandle != 0) {
        FILESYS_callbackop_0118(opHandle, (void *)opencallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", readcallback);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Read callback of a stream: accounts the bytes read, hands complete chunks to the taps (parsechunks) and starts the
 * next read or the next request.
 *
 * A memory request (type 1) counts its whole readsize; a file request counts what the read returned
 * (FILESYS_completeop). The request is done at its end (parm, the memory length), on a short read, at its end chunk,
 * or when cancelled (state 4); then it is marked done (3, unless cancelled) and startnextrequest runs. Otherwise the
 * stream restarts at one below priorityhigh (restartstream).
 *
 * @param request  the read operation's handle
 * @param status  its status
 * @param stream  the stream header
 */
void readcallback(int request, int status, STREAMHEADERtag *stream) {
    STREAMREQUESTtag *current = stream->curreq;
    int n;
    int flag;
    int finished;
    if (current->type == 1) {
        n = stream->readsize;
        flag = stream->foffset + n >= current->parm;
    } else {
        n = FILESYS_completeop(stream->fop);
        flag = n < stream->readsize;
    }
    stream->foffset += n;
    stream->dataend += n;
    finished = parsechunks(stream);
    if (current->state == 4 || flag || finished != 0) {
        if (current->state != 4) {
            MUTEX_lock(&stream->mutex);
            if (current->state != 4) current->state = 3;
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
// From peak3project's fork (github.com/peak3project/ssx3).
extern char *strcpy_0270(char *, char *) __asm__("strcpy");

/**
 * Moves a stream on to its next queued file request.
 *
 * Picks the next request under the stream mutex; if it names the file already open, reading restarts with
 * restartstream, otherwise the current file is closed (FILESYS_close) and the new one opened (FILESYS_open)
 * with a completion callback.
 *
 * @param priority  queue priority for the file operations
 */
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
        if (cur->state != 1) {
            if (cur->next == 0) {
                none = 1;
            } else {
                self->curreq = cur->next;
            }
        }
    }
    if (none) {
        self->state = 0;
    } else {
        job = self->curreq;
        tail = self->datatail;
        job->state = 2;
        job->datastart = tail;
    }
    MUTEX_unlock(&self->mutex);
    if (!none) {
        self->dataend = self->datatail;
        if (job->type == 1) {
            self->foffset = 0;
        } else {
            char *nm = self->fname;
            int opHandle;
            self->foffset = job->parm;
            if (strcmp(job->fname, nm) != 0) {
                strcpy_0270(nm, job->fname);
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
// From peak3project's fork (github.com/peak3project/ssx3).
extern int FILESYS_read_03D0(int, int, char *, int, int, STREAMHEADERtag *) __asm__("FILESYS_read");
extern void FILESYS_callbackop_03D0(int, void (*)(int, int, STREAMHEADERtag *)) __asm__("FILESYS_callbackop");

/**
 * Restarts a stream's reading: drops consumed chunks, frees finished requests, makes room in the buffer and starts the
 * next read of the current request.
 *
 * Skips the wrap (-1) and released (-2) chunks at datastart. Under the mutex, frees (freerequest) the first requests
 * whose data has been consumed. With less than a read block (readblocksize) free at the end, the unread data is moved
 * to the buffer start (MEM_copy, 64-byte aligned) and a wrap marker left; when even that leaves no room the state
 * becomes 2 (stalled). A memory request (type 1) is copied in and its read callback (readcallback) called directly; a
 * file request reads a block at @p priority priority with that callback.
 *
 * @param strm  the stream header
 * @param priority  the read priority
 */
void restartstream(STREAMHEADERtag *strm, int priority) {
    STREAMCHUNKHDR *chunk;
    char *rd;
    char *wr;
    int avail;
    STREAMREQUESTtag *cur;

    while (strm->datastart != strm->datatail) {
        chunk = (STREAMCHUNKHDR *)strm->datastart;
        if (chunk->type == -1) {
            strm->datastart = strm->bufferstart;
        } else if (chunk->type == -2) {
            strm->datastart += chunk->size;
        } else {
            break;
        }
    }
    MUTEX_lock(&strm->mutex);
    for (;;) {
        STREAMREQUESTtag *first = strm->firstreq;
        STREAMREQUESTtag *nextReq = first->next;
        if (nextReq == 0 || nextReq->state == 1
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
        if (strm->curreq->type == 1) {
            if (rd - strm->bufferstart < used + 1) {
                strm->state = 2;
                return;
            }
        } else if (rd - strm->bufferstart - 0x40 < used + 1) {
            strm->state = 2;
            return;
        }
        if ((used & 0x3F) == 0 || strm->curreq->type == 1) {
            strm->bufferstart = strm->actualbufferstart;
        } else {
            strm->bufferstart = strm->actualbufferstart - (used % 0x40 - 0x40);
        }
        MEM_copy(strm->bufferstart, strm->datatail, used);
        chunk = (STREAMCHUNKHDR *)strm->datatail;
        chunk->type = -1;
        chunk->size = 8;
        strm->datatail = strm->bufferstart;
        strm->dataend = strm->bufferstart + used;
        if (((STREAMCHUNKHDR *)strm->datastart)->type == -1) {
            strm->datastart = strm->bufferstart;
            avail = strm->bufferend - strm->dataend - 0x40;
        } else {
            avail = strm->datastart - strm->dataend - 1;
        }
    }
    if (avail < strm->readblocksize) {
        strm->state = 2;
        return;
    }
fill:
    cur = strm->curreq;
    if (cur->type == 1) {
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
        strm->fop = FILESYS_read_03D0(strm->fhandle, strm->foffset, strm->dataend, strm->readblocksize, priority, strm);
        if (strm->fop != 0) {
            FILESYS_callbackop_03D0(strm->fop, readcallback);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_overhead);
#ifdef SKIP_ASM
/**
 * Returns the bookkeeping memory a stream needs for its request, filter and tap counts.
 *
 * @p requests * 0x124 + @p filters * 0xC + @p taps * 0x10 + 0x1C0 bytes.
 *
 * @param requests  the number of requests
 * @param filters  the number of filters
 * @param taps  the number of taps
 * @return the size in bytes
 */
int STREAM_overhead(int requests, int filters, int taps) {
    int subtotal = filters * 0xC + 0x180;
    return requests * 292 + subtotal + taps * 0x10 + 0x40;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_create);
#ifdef SKIP_ASM
extern void MEM_clear_06D8(void *, int) __asm__("MEM_clear");

/**
 * Creates a stream in a caller-supplied buffer; returns its handle (the first tap; 0 on failure).
 *
 * The space left after STREAM_overhead's bookkeeping must hold at least 0x1800 bytes of data, and the slot count
 * must be 2..0x100. Lays out the header ('STRM'), request slots, filter and tap tables, creates the mutex, clears the
 * file name with MEM_clear and chains the requests into the free list.
 *
 * @param nslots  the number of requests
 * @param nq      the number of filters
 * @param nreq    the number of taps
 * @param mem     the buffer
 * @param size    the buffer size
 * @return the stream handle, or 0
 */
void *STREAM_create(int nslots, int nq, int nreq, char *mem, int size) {
    int avail;
    STREAMHEADERtag *strm;
    STREAMREQUESTtag *slots;
    FILTERSTRUCTtag *qs;
    TAPSTRUCTtag *reqs;
    char *data;
    int i;

    avail = size - STREAM_overhead(nslots, nq, nreq);
    if (avail < 0x1800) {
        return 0;
    }
    if (nslots < 2) {
        return 0;
    }
    if (nslots > 0x100) {
        return 0;
    }
    if (nq < 1 || nq > 0x10) {
        return 0;
    }
    if (nreq <= 0 || nq < nreq) {
        return 0;
    }
    strm = (STREAMHEADERtag *)mem;
    strm->id = STREAM_HEADER_ID;
    MUTEX_create(&strm->mutex);
    /* PORT: pointer arithmetic done in int */
    // ORIGINAL-PTR: carves one caller-supplied block (allocator-style): the request / filter / tap arrays follow the
    // 0x180-byte STREAMHEADERtag and the data area starts at the next 64-byte boundary (STREAM_overhead's sizes).
    slots = (STREAMREQUESTtag *)(mem + 0x180);
    strm->request = slots;
    strm->requests = nslots;
    qs = (FILTERSTRUCTtag *)&slots[nslots];
    strm->filter = qs;
    strm->filters = nq;
    reqs = (TAPSTRUCTtag *)&qs[nq];
    strm->tap = reqs;
    strm->taps = nreq;
    data = (char *)(((int)&reqs[nreq] & ~0x3F) + 0x40);
    strm->actualbufferstart = data;
    strm->bufferstart = data;
    strm->bufferend = mem + size;
    strm->state = 0;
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
    strm->freereq = slots;
    MEM_clear_06D8(strm->fname, 0x100);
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
    for (i = 0; i < nslots; i++) {
        STREAMREQUESTtag *entry;

        entry = &strm->request[i];
        entry->id = i;
        entry->state = 0;
        entry->next = &strm->request[i + 1];
    }
    strm->request[nslots - 1].next = 0;
    for (i = 0; i < nq; i++) {
        FILTERSTRUCTtag *entry;

        entry = &strm->filter[i];
        entry->mask = 0;
        entry->value = 0;
        entry->tapnum = 1;
    }
    for (i = 0; i < nreq; i++) {
        TAPSTRUCTtag *entry;

        entry = &strm->tap[i];
        entry->stream = strm;
        entry->tapnum = i + 1;
        entry->gettable = 0;
    }
    return strm->tap;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_setfilter);
#ifdef SKIP_ASM
extern int fFBD0_0948(int, void *, void *) __asm__("validatehandle");

/**
 * Sets filter @p channel (1-based) of an idle stream: chunks whose type & @p typeMask equals @p typeValue go to tap @p tapNum (-1 and -2
 * are special targets). The last filter may only be the catch-all (mask and value 0). Ignored unless the stream is idle
 * (state 0) and the tap is valid.
 *
 * @param handle  the stream handle
 * @param channel  the filter number
 * @param typeMask  the type mask
 * @param typeValue  the type value
 * @param tapNum  the tap number
 */
void STREAM_setfilter(int handle, int channel, int typeMask, int typeValue, int tapNum) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    if (fFBD0_0948(handle, &stream, &tap) == 0 && channel > 0) {
        int count = stream->filters;
        if (count >= channel && (channel != count || (typeMask | typeValue) == 0)
            && (tapNum > 0 || tapNum == -1 || tapNum == -2) && stream->taps >= tapNum && stream->state == 0) {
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
extern int f_FBD0_0A28(int, void *, void *) __asm__("validatehandle");

/**
 * Destroys a stream: stops it, waits for its I/O, closes its file.
 *
 * For a valid handle (validatehandle), kills the stream with STREAM_kill, pumps SYNCTASK_run while a read is
 * pending (state 1), clears the header's id, destroys the mutex and closes the open file (fhandle) with
 * FILESYS_closesync at priority 0x64.
 *
 * @param handle  the stream handle
 */
void STREAM_destroy(int handle) {
    STREAMHEADERtag *strm;
    TAPSTRUCTtag *tap;
    if (f_FBD0_0A28(handle, &strm, &tap) == 0) {
        STREAM_kill(handle);
        while (strm->state == 1) {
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
/**
 * Sets a stream's two read priorities: low (+0x3C) and high (+0x40).
 *
 * @param handle  the stream handle
 * @param priority  the low priority
 * @param lowBufPriority  the high priority (used while the buffer is below the greedy level)
 */
void STREAM_setpriority(int handle, int priority, int lowBufPriority) {
    int *stream;
    int *entry;

    if (validatehandle(handle, &stream, &entry) == 0) {
        stream[0x3C / 4] = priority;
        stream[0x40 / 4] = lowBufPriority;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_setgreedylevel);
#ifdef SKIP_ASM
extern int validatehandle(int, void *, void *);

/**
 * Sets a stream's greedylevel; when the bufferusage moves across it, the greedy state follows
 * (STREAM_setgreedystate).
 *
 * @param handle  the stream handle
 * @param threshold  the new greedy level in bytes
 */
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
extern void FILESYS_priorityop(int, int);

/**
 * Sets a stream's greedy state; turning it on while the stream reads (state 1) raises its pending read (fop) to the
 * high priority (FILESYS_priorityop with priorityhigh).
 *
 * @param streamHandle  the stream handle
 * @param greedyState  the greedy state
 */
void STREAM_setgreedystate(int streamHandle, int greedyState) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(streamHandle, &stream, &tap) == 0) {
        stream->greedystate = greedyState;
        if (greedyState != 0) {
            if (stream->state == 1) {
                FILESYS_priorityop(stream->fop, stream->priorityhigh);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_taphandle);
#ifdef SKIP_ASM
extern int validatehandle_0BF8(int, void *, void *) __asm__("validatehandle");

/**
 * Returns the handle of a stream's tap @p k (1-based; its entry in the tap array), or 0 for a bad handle or tap.
 *
 * @param handle  the stream handle
 * @param k  the tap number
 * @return the tap handle, or 0
 */
TAPSTRUCTtag *STREAM_taphandle(int handle, int k) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle_0BF8(handle, &stream, &tap) != 0) {
        return 0;
    }
    if (k <= 0 || stream->taps < k) {
        return 0;
    }
    return &stream->tap[k - 1];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_tapnum);
#ifdef SKIP_ASM
/**
 * Returns the tap number (tapnum) of a tap handle, or 0 for a bad handle.
 *
 * @param handle  the tap handle
 * @return the tap number, or 0
 */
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
extern int validatehandle_0C88(int, void *, void *) __asm__("validatehandle");

/**
 * Queues a file (from an offset up to an end chunk id) for streaming; returns the request id (0 on failure).
 *
 * Validates the handle, takes a free request, records the name, offset and end id, appends it to the queue and,
 * when the stream is idle, starts it with startnextrequest.
 *
 * @param handle    the stream handle
 * @param name  the file name
 * @param offset  the offset to start at
 * @param endchunkid  the chunk id to stop at
 * @return the request id, or 0
 */
int STREAM_queuefile(int handle, char *name, int offset, int endchunkid) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *node;
    int old;
    if (validatehandle_0C88(handle, &stream, &tap) != 0) {
        return 0;
    }
    node = getfreerequest(stream);
    if (node == 0) {
        return 0;
    }
    node->type = 0;
    strncpy(node->fname, name, 0xFF);
    node->parm = offset;
    node->endchunkid = endchunkid;
    queuerequest(stream, node);
    MUTEX_lock(&stream->mutex);
    old = stream->state;
    if (old == 0) {
        stream->state = 1;
    }
    MUTEX_unlock(&stream->mutex);
    if (old == 0) {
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
extern int validatehandle_0D80(int, STREAMHEADERtag **, TAPSTRUCTtag **) __asm__("validatehandle");

/**
 * Queues a memory block on a stream; returns the request id, or 0 for a bad handle or no free request.
 *
 * With @p n 0 the length runs up to and including the chunk whose type is @p key. The request (memory type 1) keeps
 * the data (address), length (parm) and end chunk type (endchunkid); an idle stream starts reading (startnextrequest).
 *
 * @param handle  the stream handle
 * @param data  the chunk data
 * @param n  the length in bytes, or 0 to find it from @p key
 * @param key  the end chunk type
 * @return the request id, or 0
 */
int STREAM_queuemem(int handle, char *data, int n, int key) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    STREAMREQUESTtag *request;
    STREAMCHUNKHDR *chunk;
    int chunkLen, prevState;
    if (validatehandle_0D80(handle, &stream, &tap) != 0) return 0;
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
    request->type = 1;
    queuerequest(stream, request);
    MUTEX_lock(&stream->mutex);
    prevState = stream->state;
    if (prevState == 0) stream->state = 1;
    MUTEX_unlock(&stream->mutex);
    if (prevState == 0) startnextrequest(stream, 0);
    return request->id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_cancelrequest);
#ifdef SKIP_ASM
extern STREAMCHUNKHDR *STREAM_get_0E90(TAPSTRUCTtag *) __asm__("STREAM_get");
extern void STREAM_release_0E90(TAPSTRUCTtag *, STREAMCHUNKHDR *) __asm__("STREAM_release");

/**
 * Cancels a stream request and throws away the chunks it already delivered.
 *
 * A request not yet started is just freed; a running one is marked cancelled (4). For each tap with data, chunks of the
 * request's range (from its start, or the stream data start for the first request, up to the next request's start or
 * the data tail) that belong to the tap are released: marked -2 and taken off the tap's count and the buffer usage
 * (decbufferusage). A tap whose read position is inside the range is drained through STREAM_get / STREAM_release.
 *
 * @param hnd  the stream handle
 * @param id  the request id
 */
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
    if (request == 0 || request->state == 4) {
        fail = 1;
    } else if (request->state == 1) {
        freerequest(st, request);
        fail = 1;
    } else {
        request->state = 4;
        head = st->datastart;
        if (request == st->firstreq) {
            from = head;
        } else {
            from = request->datastart;
        }
        nx = request->next;
        if (nx == 0 || nx->state == 1) {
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
                if (chunk->type == -1) {
                    chunk = (STREAMCHUNKHDR *)st->bufferstart;
                } else {
                    len = chunk->size & 0xFFFFFF;
                    if ((chunk->size & 0xFF000000) == tag) {
                        MUTEX_lock(&st->mutex);
                        tap->gettable -= len;
                        MUTEX_unlock(&st->mutex);
                        decbufferusage(st, len);
                        chunk->type = -2;
                        chunk->size = len;
                    }
                    // ORIGINAL-PTR: stream chunks are variable-length records ({type, size} header, size bytes each).
                    chunk = (STREAMCHUNKHDR *)((char *)chunk + len);
                }
            }
        } else if (inbetween((unsigned int)from, (unsigned int)to, (unsigned int)tap->getptr)) {
            do {
                STREAMCHUNKHDR *taken = STREAM_get_0E90(tap);
                STREAM_release_0E90(tap, taken);
            } while (tap->gettable > 0 && inbetween((unsigned int)from, (unsigned int)to, (unsigned int)tap->getptr));
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_kill);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// FAKEMATCH: a per-function volatile view of the heap header (the landed heap functions read it plain). Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
typedef struct { int f0; int f4; } BLK_1110;
typedef struct { int f0; int f4; int f8; int fC; } ENT_1110;
typedef struct { int f0; int f4; } JOB_1110;
typedef struct {
    char pad0[0x24];
    ENT_1110 *f24;
    int f28;
    char *f2C;
    char *f30;
    int pad34;
    int f38;
    char pad3C[0x4C - 0x3C];
    int f4C;
    char *f50;
    char *f54;
    char pad58[4];
    int f5C;
    JOB_1110 *f60;
    JOB_1110 *f64;
} HEAP_1110;
extern int validatehandle_1110(int, volatile HEAP_1110 **, int *) __asm__("validatehandle");
extern void decbufferusage_1110(volatile HEAP_1110 *, int) __asm__("decbufferusage");
extern void freerequest_1110(volatile HEAP_1110 *, int) __asm__("freerequest");
extern void STREAM_cancelrequest_1110(int, int) __asm__("STREAM_cancelrequest");

/**
 * Stops a stream: cancels its started requests (STREAM_cancelrequest), frees the queued ones, marks the current one cancelled,
 * empties every tap, gives back the whole buffer usage and marks every buffered chunk released. A stalled stream (state
 * 2) gets its buffer reset (or the tail padded to 64 bytes) and goes idle.
 *
 * @param streamHandle  the stream handle
 */
void STREAM_kill(int streamHandle) {
    volatile HEAP_1110 *heap;
    int other;
    JOB_1110 *j;
    BLK_1110 *chunk;
    int i, sz, pad;

    sz = 0;
    if (validatehandle_1110(streamHandle, &heap, &other) != 0) {
        return;
    }
    j = heap->f64;
    if (j == 0) {
        return;
    }
    while ((unsigned int)(j->f4 - 1) < 2) {
        STREAM_cancelrequest_1110(streamHandle, j->f0);
        j = heap->f64;
    }
    while (heap->f5C != (int)heap->f60) {
        freerequest_1110(heap, heap->f5C);
    }
    heap->f60->f4 = 4;
    for (i = 0; i < heap->f28; i++) {
        heap->f24[i].f8 = 0;
    }
    decbufferusage_1110(heap, heap->f4C);
    chunk = (BLK_1110 *)heap->f50;
    while ((char *)chunk != heap->f54) {
        if (chunk->f0 == -1) {
            chunk = (BLK_1110 *)heap->f30;
        } else {
            sz = chunk->f4 & 0xFFFFFF;
            chunk->f0 = -2;
            chunk->f4 = sz;
            chunk = (BLK_1110 *)((char *)chunk + sz);
        }
    }
    if (heap->f38 == 2) {
        if ((char *)chunk == heap->f30) {
            heap->f30 = heap->f54 = heap->f2C;
        } else {
            pad = 0x40 - ((int)heap->f54 & 0x3F);
            if (pad == 0x40) {
                pad = 0;
            }
            chunk = (BLK_1110 *)(heap->f54 - sz);
            sz += pad;
            chunk->f4 = sz;
            heap->f54 += pad;
        }
        heap->f38 = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/stream", STREAM_get);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int validatehandle_12E0(int, STREAMHEADERtag **, TAPSTRUCTtag **) __asm__("validatehandle");
/**
 * Returns the next chunk for a tap and moves the tap on: takes the tap's read position (getptr), clears the tap tag in
 * its size, lowers the tap's byte count (gettable) and, while data is left, finds the next chunk tagged for the tap
 * (following wrap markers to bufferstart). Returns 0 for a bad handle or an empty tap.
 *
 * @param tapHandle  the tap handle
 * @return the chunk, or 0
 */
STREAMCHUNKHDR *STREAM_get(int tapHandle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    char *chunkPtr;
    STREAMCHUNKHDR *chunk;
    char *next;
    int n;
    int rem;
    int tag;
    if (validatehandle_12E0(tapHandle, &stream, &tap) != 0) return 0;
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
            if (((STREAMCHUNKHDR *)next)->type == -1) {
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
extern int fFBD0_13E8(int, void *, void *) __asm__("validatehandle");

/**
 * Gives a chunk back to its stream: marks it released (-2), lowers the buffer usage (decbufferusage) and restarts a
 * stalled stream (state 2 to 1; restartstream with priorityhigh when greedy, else prioritylow). Chunks outside the
 * buffer (bufferstart .. bufferend - 8) or already released are ignored.
 *
 * @param handle  the tap handle
 * @param chunk  the chunk
 */
void STREAM_release(int handle, STREAMCHUNKHDR *chunk) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;
    int state;
    if (fFBD0_13E8(handle, &stream, &tap) == 0 && (char *)chunk >= stream->bufferstart
        && stream->bufferend - 8 >= (char *)chunk && chunk->type != -2) {
        chunk->type = -2;
        decbufferusage(stream, chunk->size);
        MUTEX_lock(&stream->mutex);
        state = stream->state;
        if (state == 2) stream->state = 1;
        MUTEX_unlock(&stream->mutex);
        if (state == 2) {
            if (stream->greedystate != 0) restartstream(stream, stream->priorityhigh);
            else restartstream(stream, stream->prioritylow);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_gettable);
#ifdef SKIP_ASM
/**
 * Returns the bytes a tap has ready (gettable), or 0 for a bad handle.
 *
 * @param handle  the tap handle
 * @return the byte count
 */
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
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns a stream's state (0 idle, 1 reading, 2 stalled for room), or 0 for a bad handle.
 *
 * @param handle  the stream or tap handle
 * @return the state
 */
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
/**
 * Returns whether a stream has ended for a tap: the stream is idle and the tap has nothing left (gettable 0).
 *
 * @param handle  the tap handle
 * @return 1 at the end, else 0 (also for a bad handle)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
int STREAM_isendofstream(int handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->state == 0 && tap->gettable == 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_buffersize);
#ifdef SKIP_ASM
int validatehandle_1580(void *, void *, void *) __asm__("validatehandle");

/**
 * Returns a stream's buffer size: bufferend minus actualbufferstart; 0 for a bad handle.
 *
 * @param handle  the stream handle
 * @return the size in bytes
 */
int STREAM_buffersize(void *handle) {
    STREAMHEADERtag *stream;
    TAPSTRUCTtag *tap;

    if (validatehandle_1580(handle, &stream, &tap) != 0) {
        return 0;
    }
    return stream->bufferend - stream->actualbufferstart;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/stream", STREAM_bufferusage);
#ifdef SKIP_ASM
/**
 * Returns a stream's bufferusage, or 0 for a bad handle.
 *
 * @param handle  the stream handle
 * @return the bytes in use
 */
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
/**
 * Returns the id of the request a tap is currently reading: the queued request whose data range holds the tap's read
 * position (getptr), found under the mutex. 0 for a bad handle or an empty tap.
 *
 * @param tapHandle  the tap handle
 * @return the request id, or 0
 */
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
        if (request->state == 1) break;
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
/**
 * Returns the state of a stream request (1 queued, 3 done, 4 cancelled), or 0 for a bad handle or an unknown request.
 *
 * @param handle  the stream handle
 * @param requestId  the request id
 * @return the state, or 0
 */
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
