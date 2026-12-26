#include "common.h"
#include "ealib/hlafile.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realfile/hlafile", queueadd);
#ifdef SKIP_ASM
// Appends an async-file request to the end of a request queue (head, tail), under the async-file mutex.
void queueadd(REQUESTQUEUE *list, REQUESTSTRUCTtag *node) {
    MUTEX_lock(hlafile_mutex);
    if (list->head == 0) {
        list->head = node;
    } else {
        list->tail->nextreq = node;
    }
    list->tail = node;
    node->nextreq = 0;
    MUTEX_unlock(hlafile_mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", queuefetch);
#ifdef SKIP_ASM
// Takes the first request off a request queue, or returns null when it is empty.
REQUESTSTRUCTtag *queuefetch(REQUESTQUEUE *queue) {
    REQUESTSTRUCTtag *head;
    REQUESTSTRUCTtag *req;

    MUTEX_lock(hlafile_mutex);
    head = queue->head;
    req = 0;
    if (head != 0) {
        req = head;
        queue->head = req->nextreq;
    }
    MUTEX_unlock(hlafile_mutex);
    return req;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", newrequestid);
#ifdef SKIP_ASM
// Gives an async-file request a fresh id. hlafile_requestidcounter advances by 0x100 (wrapping to 0x100, never 0) and
// is ORed above the slot index in the request's first byte.
void newrequestid(REQUESTSTRUCTtag *req) {
    int id;

    id = hlafile_requestidcounter + 0x100;
    hlafile_requestidcounter = id;
    if (id == 0) {
        hlafile_requestidcounter = 0x100;
    }
    req->id = (unsigned char)req->id | hlafile_requestidcounter;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", locaterequest);
#ifdef SKIP_ASM
// Finds the async-file request with an id, or null when the id is stale or invalid.
REQUESTSTRUCTtag *locaterequest(int requestId) {
    REQUESTSTRUCTtag *req;
    int slot;

    slot = requestId & 0xFF;
    if ((requestId < 0x100) || (slot >= numrequests)) {
        return 0;
    }
    req = &hlafile_request[slot];
    return ((req->id ^ requestId) != 0) ? 0 : req;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", releaserequest);
#ifdef SKIP_ASM
// Returns an async-file request to the free queue, freeing its buffer through the free hook when it owns one.
void releaserequest(REQUESTSTRUCTtag *request) {
    char *buffer;

    if (request->cancelflag != 0) {
        buffer = request->loadaddr;
        if ((unsigned int)buffer >= 2U) {
            gFileSysOpts.free(buffer);
        }
    }
    request->fop = 0;
    request->id = (unsigned char)request->id;
    queueadd(&freequeue, request);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", finishrequest);
#ifdef SKIP_ASM
// Completes an async-file request: notifies its owner or frees it if it was cancelled.
void finishrequest(REQUESTSTRUCTtag* req) {
    void (*callback)(int);
    int cancelFlag;
    int waitFlag;

    MUTEX_lock(hlafile_mutex);
    req->fop = 0;
    cancelFlag = req->cancelflag;
    callback = req->callback;
    waitFlag = req->releaseflag;
    MUTEX_unlock(hlafile_mutex);
    if (cancelFlag != 0) {
        if (waitFlag == 0) {
            releaserequest(req);
        }
    } else if (callback != 0) {
        callback(req->id);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", loadfileclosecallback);
#ifdef SKIP_ASM
// Close callback of an asynchronous file load: completes the close and finishes the request (finishrequest).
void loadfileclosecallback(int opHandle, int opStatus, void *userdata) {
    REQUESTSTRUCTtag *request = userdata;
    FILESYS_completeop(request->fop);
    finishrequest(request);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", loadfilereadcallback);
#ifdef SKIP_ASM
// Read callback of an asynchronous file load: adds the chunk to the bytes read and the destination, then reads the
// next chunk (at most 0x8000 bytes, priority 99) with this callback, or closes the file (callback
// loadfileclosecallback) once a chunk comes back short or the request was cancelled.
void loadfilereadcallback(int opHandle, int opStatus, void *userdata) {
    REQUESTSTRUCTtag *request = userdata;
    int n = FILESYS_completeop(request->fop);
    request->bytesread += n;
    request->destaddr += n;
    if (n <= 0x7FFF || request->cancelflag != 0) {
        request->fop = FILESYS_close(request->fhandle, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfileclosecallback);
        }
    } else {
        int off = request->foffset + n;
        int rem = request->readsize - n;
        request->foffset = off;
        request->readsize = rem;
        request->fop = FILESYS_read(request->fhandle, off, request->destaddr, rem <= 0x8000 ? rem : 0x8000, 99,
                                    request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfilereadcallback);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", loadfilesizecallback);
#ifdef SKIP_ASM
// Continues an async file load once its size is known: allocates the buffer and starts reading, or closes a cancelled
// load.
void loadfilesizecallback(int opHandle, int opStatus, void *userdata) {
    REQUESTSTRUCTtag *request = userdata;
    int fileSize, readSize, memFlags;
    char *buffer;

    fileSize = FILESYS_completeop(request->fop);
    if (request->cancelflag != 0) {
        request->fop = FILESYS_close(request->fhandle, 99, request);
        if (request->fop != 0) FILESYS_callbackop(request->fop, loadfileclosecallback);
    } else {
        memFlags = request->readsize;
        request->readsize = fileSize;
        buffer = gFileSysOpts.malloc("ASYNCFILEBUF", fileSize, memFlags);
        readSize = request->readsize;
        request->loadaddr = buffer;
        request->destaddr = buffer;
        request->fop = FILESYS_read(request->fhandle, request->foffset, buffer,
                                    readSize <= 0x8000 ? readSize : 0x8000, 99, request);
        if (request->fop != 0) FILESYS_callbackop(request->fop, loadfilereadcallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", loadfileopencallback);
#ifdef SKIP_ASM
// Open callback of an asynchronous file load: stores the file handle and starts the next step; a failed open finishes
// the request.
void loadfileopencallback(int opHandle, int opStatus, void *userdata) {
    REQUESTSTRUCTtag *request = userdata;
    int n = FILESYS_completeop(request->fop);
    request->fhandle = n;
    if (n == 0) {
        finishrequest(request);
        return;
    }
    if (request->cancelflag != 0) {
        request->fop = FILESYS_close(n, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfileclosecallback);
        }
    } else if (request->loadaddr == 0) {
        int remaining = request->readsize;
        request->fop = FILESYS_read(n, request->foffset, request->destaddr, remaining <= 0x8000 ? remaining : 0x8000,
                                    99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfilereadcallback);
        }
    } else {
        request->fop = FILESYS_size(n, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfilesizecallback);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", readfilereadcallback);
#ifdef SKIP_ASM
// Read callback of an asynchronous read (ASYNCFILE_read): adds the chunk to the bytes read and the destination, and
// reads the next chunk (at most 0x8000 bytes, priority 99) with this callback; a short chunk or a cancel finishes the
// request instead.
void readfilereadcallback(int opHandle, int opStatus, void *userdata) {
    REQUESTSTRUCTtag *request = userdata;
    int n = FILESYS_completeop(request->fop);
    int x;
    int chunkSize;
    request->bytesread += n;
    request->destaddr += n;
    if (n <= 0x7FFF || request->cancelflag != 0) {
        finishrequest(request);
        return;
    }
    x = request->readsize - n;
    chunkSize = x > 0x8000 ? 0x8000 : x;
    request->foffset += n;
    request->readsize = x;
    request->fop = FILESYS_read(request->fhandle, request->foffset, request->destaddr, chunkSize, 99, request);
    if (request->fop != 0) {
        FILESYS_callbackop(request->fop, readfilereadcallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_init);
#ifdef SKIP_ASM
// Sets up the async-file system once: a pool of n requests ("ASYNCFILE") on the free queue and its mutex.
void ASYNCFILE_init(int n, int memFlags) {
    REQUESTSTRUCTtag *reqs;
    int i;
    if (hlafile_request == 0 && n < 257) {
        numrequests = n;
        reqs = gFileSysOpts.malloc("ASYNCFILE", n * 0x30, memFlags);
        freequeue.tail = &reqs[n - 1];
        freequeue.head = reqs;
        hlafile_request = reqs;
        MUTEX_create(hlafile_mutex);
        for (i = 0; i < n; i++) {
            hlafile_request[i].id = i;
            hlafile_request[i].nextreq = &hlafile_request[i + 1];
            hlafile_request[i].fop = 0;
        }
        hlafile_request[n - 1].nextreq = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_restore);
#ifdef SKIP_ASM
// Shuts the async-file layer down: cancels all requests, waits for them, frees the request table.
void ASYNCFILE_restore(void) {
    if (hlafile_request != 0) {
        int i;
        for (i = 0; i < numrequests; i++) {
            ASYNCFILE_cancel(hlafile_request[i].id);
        }
        for (;;) {
            int busy = 0;
            for (i = 0; i < numrequests; i++) {
                if (hlafile_request[i].fop != 0) busy = 1;
            }
            if (!busy) break;
            if (THREAD_iscurrent(0) != 0) SYNCTASK_run(0);
            THREAD_yield(0);
        }
        gFileSysOpts.free(hlafile_request);
        MUTEX_destroy(hlafile_mutex);
        hlafile_request = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_load);
#ifdef SKIP_ASM
// Starts loading a whole file into newly allocated memory; returns the request id (0 on failure).
int ASYNCFILE_load(const char *name, int memFlags) {
    REQUESTSTRUCTtag *req = queuefetch(&freequeue);
    if (req != 0) {
        newrequestid(req);
        req->readsize = memFlags;
        req->bytesread = 0;
        req->releaseflag = 0;
        req->cancelflag = 0;
        req->callback = 0;
        req->foffset = 0;
        req->destaddr = 0;
        req->loadaddr = (char *)1;
        req->fop = FILESYS_open(name, 1, 100, req);
        if (req->fop != 0) {
            FILESYS_callbackop(req->fop, loadfileopencallback);
            return req->id;
        }
        return 0;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_loadat);
#ifdef SKIP_ASM
// Starts loading a whole file asynchronously into a caller buffer; returns the request id, or 0 when no request is
// free or the open could not be queued.
int ASYNCFILE_loadat(const char *fileName, void *address, int maxSize) {
    REQUESTSTRUCTtag *request = queuefetch(&freequeue);
    if (request == 0) return 0;
    newrequestid(request);
    request->readsize = maxSize;
    request->destaddr = address;
    request->bytesread = 0;
    request->releaseflag = 0;
    request->cancelflag = 0;
    request->loadaddr = 0;
    request->callback = 0;
    request->foffset = 0;
    request->fop = FILESYS_open(fileName, 1, 100, request);
    if (request->fop == 0) return 0;
    FILESYS_callbackop(request->fop, loadfileopencallback);
    return request->id;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_read);
#ifdef SKIP_ASM
// Starts an asynchronous read from an open file into a buffer; returns the request id, or 0 when no request is free
// or the read could not be queued.
int ASYNCFILE_read(int file, int offset, void *buffer, int size) {
    REQUESTSTRUCTtag *job = queuefetch(&freequeue);
    if (job != 0) {
        newrequestid(job);
        job->bytesread = 0;
        job->releaseflag = 0;
        job->cancelflag = 0;
        job->loadaddr = 0;
        job->callback = 0;
        job->fhandle = file;
        job->foffset = offset;
        job->readsize = size;
        job->destaddr = buffer;
        job->fop = FILESYS_read(file, offset, buffer, size <= 0x8000 ? size : 0x8000, 100, job);
        if (job->fop != 0) {
            FILESYS_callbackop(job->fop, readfilereadcallback);
            return job->id;
        }
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_setcallback);
#ifdef SKIP_ASM
// Sets the done callback of an asynchronous file request; calls it at once when the request has already finished (no
// operation pending).
void ASYNCFILE_setcallback(int reqId, void (*fn)(int)) {
    REQUESTSTRUCTtag *request = locaterequest(reqId);
    int done;
    if (request == 0 || request->callback != 0) {
        return;
    }
    MUTEX_lock(hlafile_mutex);
    done = request->fop == 0;
    request->callback = fn;
    MUTEX_unlock(hlafile_mutex);
    if (done) {
        fn(reqId);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_getstatus);
#ifdef SKIP_ASM
// Reports whether an asynchronous file request has finished.
int ASYNCFILE_getstatus(int handle) {
    REQUESTSTRUCTtag *req;
    int status;
    MUTEX_lock(hlafile_mutex);
    req = locaterequest(handle);
    status = req ? req->fop == 0 : -1;
    MUTEX_unlock(hlafile_mutex);
    return status;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_release);
#ifdef SKIP_ASM
// Waits for an asynchronous file request to finish, reports what it loaded and frees the request.
int ASYNCFILE_release(int handle, void **address, int *size) {
    REQUESTSTRUCTtag *req;
    int busy = 0;
    MUTEX_lock(hlafile_mutex);
    req = locaterequest(handle);
    if (req != 0) {
        busy = req->cancelflag;
        if (busy == 0) {
            req->releaseflag = 1;
        }
    }
    MUTEX_unlock(hlafile_mutex);
    if (req == 0 || busy != 0) {
        return -1;
    }
    while (req->fop != 0) {
        FILESYS_waitop(req->fop);
    }
    if (req->cancelflag != 0) {
        if (address != 0) *address = 0;
        if (size != 0) *size = 0;
        releaserequest(req);
        return -1;
    }
    if (address != 0) *address = req->destaddr - req->bytesread;
    if (size != 0) *size = req->bytesread;
    releaserequest(req);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_cancel);
#ifdef SKIP_ASM
// Cancels an async file request: stops its in-flight operation, or releases it when it has not started.
int ASYNCFILE_cancel(int handle) {
    int releaseFlag, fileOp, cancelFlag, lockState;
    REQUESTSTRUCTtag *req;
    fileOp = 0;
    cancelFlag = 0;
    MUTEX_lock(hlafile_mutex);
    releaseFlag = 0;
    req = locaterequest(handle);
    if (req != 0 && ((fileOp = req->fop, cancelFlag = req->cancelflag, releaseFlag = req->releaseflag, fileOp != 0)
                     || releaseFlag == 0)) {
        req->cancelflag = 1;
    }
    MUTEX_unlock(hlafile_mutex);
    if (req != 0 && cancelFlag == 0) {
        if (req->cancelflag != 0) {
            if (fileOp != 0) {
                FILESYS_cancelop(fileOp);
                return 1;
            }
            if (releaseFlag == 0) {
                releaserequest(req);
            }
            return 1;
        }
    }
    return -1;
}
#endif
