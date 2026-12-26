#include "common.h"
#include "ealib/hlafile.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "libc.h"

#ifdef SKIP_ASM
/* A handle word has OP_def's layout (a union over its int id): it is valid while it is not 0 and its serial (bits
   0..19) still matches the id of the pool slot its index byte names. */
static __inline__ int FILESYS_validop(int ophandle) {
    int ok = 0;
    if (ophandle != 0) {
        ok = ((gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].op.id ^ ophandle) & 0xFFFFF) == 0;
    }
    return ok;
}

void FILESYS_cancelop(int ophandle);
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
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", queueadd);
#ifdef SKIP_ASM
/**
 * Appends an async-file request to the end of a request queue (head, tail), under the async-file mutex.
 *
 * @param list  the queue
 * @param node  the request to append; its link (nextreq) is cleared
 */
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
/**
 * Takes the first request off a request queue, or returns null when it is empty.
 *
 * The head (+0x0) advances to the request's next link (+0x4) under hlafile_mutex.
 *
 * @param queue  the queue
 * @return the request, or null
 */
void *queuefetch(void **queue) {
    REQUESTSTRUCTtag *temp_2;
    REQUESTSTRUCTtag* req;

    MUTEX_lock(hlafile_mutex);
    temp_2 = *queue;
    req = 0;
    if (temp_2 != 0) {
        req = temp_2;
        *queue = req->nextreq;
    }
    MUTEX_unlock(hlafile_mutex);
    return req;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", newrequestid);
#ifdef SKIP_ASM
/**
 * Gives an async-file request a fresh id.
 *
 * hlafile_requestidcounter advances by 0x100 (wrapping to 0x100, never 0) and is ORed above the slot index in
 * the request's first byte.
 *
 * @param req  the request
 */
void newrequestid(unsigned char *req) {
    int temp_2;

    temp_2 = hlafile_requestidcounter[0] + 0x100;
    hlafile_requestidcounter[0] = temp_2;
    if (temp_2 == 0) {
        hlafile_requestidcounter[0] = 0x100;
    }
    *(int *)req = (int) (*req | hlafile_requestidcounter[0]);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", locaterequest);
#ifdef SKIP_ASM
extern REQUESTSTRUCTtag *hlafile_request_0C34 __asm__("hlafile_request");
extern int numrequests_9BF0[] __asm__("numrequests");

/**
 * Finds the async-file request with an id, or null when the id is stale or invalid.
 *
 * Ids below 0x100 or with a slot (low byte) at or past numrequests are rejected; otherwise the slot in
 * hlafile_request (0x30 bytes each) is returned when its id word equals @p requestId.
 *
 * @param requestId  the request id
 * @return the request, or null
 */
REQUESTSTRUCTtag *locaterequest(int requestId) {
    REQUESTSTRUCTtag *temp_2;
    int temp_6;

    temp_6 = requestId & 0xFF;
    if ((requestId < 0x100) || (temp_6 >= numrequests_9BF0[0])) {
        return 0;
    }
    temp_2 = &hlafile_request_0C34[temp_6];
    return ((temp_2->id ^ requestId) != 0) ? 0 : temp_2;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", releaserequest);
#ifdef SKIP_ASM
/**
 * Returns an async-file request to the free queue, freeing its buffer through the free hook when it owns one.
 *
 * The request's in-flight operation is cleared and its flags reduced to the low byte.
 *
 * @param request  the request
 */
void releaserequest(REQUESTSTRUCTtag* request) {
    unsigned int temp_4;

    if (request->cancelflag != 0) {
        temp_4 = (unsigned int)request->loadaddr;
        if (temp_4 >= 2U) {
            ((void (*)(unsigned int))gFileSysOpts.free)(temp_4);
        }
    }
    request->fop = 0;
    *(int *)request = *(unsigned char *)request;
    queueadd(freequeue, ((char*)request));
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", finishrequest);
#ifdef SKIP_ASM
/**
 * Completes an async-file request: notifies its owner or frees it if it was cancelled.
 *
 * Clears the busy flag (+0x1C) under hlafile_mutex. A cancelled request (+0x10) that is not being waited on
 * (+0xC) is freed with releaserequest; otherwise the callback (+0x18) is called with the request id.
 *
 * @param req  the request
 */
void finishrequest(REQUESTSTRUCTtag* req) {
    int (*callback)(int);
    int cancelFlag;
    int waitFlag;

    MUTEX_lock(hlafile_mutex);
    req->fop = 0;
    cancelFlag = (req->cancelflag);
    callback = ((int (*)(int))req->callback);
    waitFlag = (req->releaseflag);
    MUTEX_unlock(hlafile_mutex);
    if (cancelFlag != 0) {
        if (waitFlag == 0) {
            releaserequest(req);
        }
    } else if (callback != 0) {
        callback((req->id));
    }
}
#endif

#ifdef SKIP_ASM
extern struct REQUESTSTRUCTtag *hlafile_request;
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", loadfileclosecallback);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* Callback (third argument is the stream); later code takes its address as void (*)(void *). */
/**
 * Close callback of an asynchronous file load: completes the close and finishes the request (finishrequest).
 *
 * @param opHandle  the close operation's handle
 * @param opStatus  its status
 * @param request  the load request
 */
void loadfileclosecallback(int opHandle, int opStatus, struct REQUESTSTRUCTtag *request) {
    FILESYS_completeop(request->fop);
    finishrequest((REQUESTSTRUCTtag*)request);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", loadfilereadcallback);
#ifdef SKIP_ASM
extern void FILESYS_callbackop(int, void *);
extern int FILESYS_read(int, int, int, int, int, void *);

/**
 * Read callback of an asynchronous file load: adds the chunk to the bytes read and the destination, then reads the next
 * chunk (at most 0x8000 bytes, priority 99) with this callback, or closes the file (callback loadfileclosecallback) once a
 * chunk comes back short or the request was cancelled (+0x10).
 *
 * @param request  the read operation's handle
 * @param status  its status
 * @param job  the load request
 */
void loadfilereadcallback(int request, int status, int *job) {
    int n = FILESYS_completeop(*(volatile int *)&job[7]);
    job[2] += n;
    job[11] += n;
    if (n <= 0x7FFF || job[4] != 0) {
        *(volatile int *)&job[7] = FILESYS_close(job[8], 99, job);
        if (*(volatile int *)&job[7] != 0) {
            FILESYS_callbackop(*(volatile int *)&job[7], loadfileclosecallback);
        }
    } else {
        int off = job[9] + n;
        int rem = job[10] - n;
        job[9] = off;
        job[10] = rem;
        *(volatile int *)&job[7] = FILESYS_read(job[8], off, job[11], rem <= 0x8000 ? rem : 0x8000, 99, job);
        if (*(volatile int *)&job[7] != 0) {
            FILESYS_callbackop(*(volatile int *)&job[7], loadfilereadcallback);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", loadfilesizecallback);
#ifdef SKIP_ASM
extern void fCF70_F1E0(int, char *) __asm__("FILESYS_callbackop");
extern int fD648_F1E0(int, int, int, int, int, void *) __asm__("FILESYS_read");
extern char fF0B8_F1E0[] __asm__("loadfileclosecallback");
extern char fF0F0_F1E0[] __asm__("loadfilereadcallback");

/**
 * Continues an async file load once its size is known: allocates the buffer and starts reading, or closes a
 * cancelled load.
 *
 * The buffer comes from the allocator hook ("ASYNCFILEBUF", D_00450C14); reads go in chunks of at most 32 KB.
 *
 * @param opHandle  unused (callback argument)
 * @param opStatus  unused (callback argument)
 * @param userdata  the load request (On Tour void* userdata)
 */
void loadfilesizecallback(int opHandle, int opStatus, REQUESTSTRUCTtag* userdata) {
    int fileSize, buffer, readSize, old;
    fileSize = FILESYS_completeop(userdata->fop);
    if (userdata->cancelflag != 0) {
        userdata->fop = FILESYS_close(userdata->fhandle, 99, userdata);
        if (userdata->fop != 0) fCF70_F1E0(userdata->fop, fF0B8_F1E0);
    } else {
        old = userdata->readsize;
        userdata->readsize = fileSize;
        buffer = ((int (*)(char*, int, int))gFileSysOpts.malloc)("ASYNCFILEBUF", fileSize, old);
        readSize = userdata->readsize;
        userdata->loadaddr = (char*)buffer;
        userdata->destaddr = (char*)buffer;
        userdata->fop = fD648_F1E0(userdata->fhandle, userdata->foffset, buffer, readSize <= 0x8000 ? readSize : 0x8000, 99, userdata);
        if (userdata->fop != 0) fCF70_F1E0(userdata->fop, fF0F0_F1E0);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", loadfileopencallback);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int FILESYS_size_F2C0(int, int, void *) __asm__("FILESYS_size");
extern char loadfileclosecallback_F2C0[] __asm__("loadfileclosecallback");
extern char loadfilereadcallback_F2C0[] __asm__("loadfilereadcallback");
extern char loadfilesizecallback_F2C0[] __asm__("loadfilesizecallback");

/**
 * Open callback of an asynchronous file load: stores the file handle (+0x20) and starts the next step; a failed open
 * finishes the request.
 *
 * A cancelled request (+0x10) closes the file (loadfileclosecallback); a load into a given address (+0x14 clear) reads the
 * first chunk (loadfilereadcallback); otherwise it asks for the file size first (FILESYS_size, then loadfilesizecallback).
 *
 * @param opHandle  the open operation's handle
 * @param opStatus  its status
 * @param request  the load request
 */
void loadfileopencallback(int opHandle, int opStatus, struct REQUESTSTRUCTtag *request) {
    int n = FILESYS_completeop(request->fop);
    request->fhandle = n;
    if (n == 0) {
        finishrequest((REQUESTSTRUCTtag*)request);
        return;
    }
    if (request->cancelflag != 0) {
        request->fop = FILESYS_close(n, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfileclosecallback_F2C0);
        }
    } else if ((request->loadaddr) == 0) {
        int remaining = request->readsize;
        request->fop = FILESYS_read(n, request->foffset, ((int)request->destaddr), remaining <= 0x8000 ? remaining : 0x8000, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfilereadcallback_F2C0);
        }
    } else {
        request->fop = FILESYS_size_F2C0(n, 99, request);
        if (request->fop != 0) {
            FILESYS_callbackop(request->fop, loadfilesizecallback_F2C0);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlafile", readfilereadcallback);
#ifdef SKIP_ASM
/**
 * Read callback of an asynchronous read (ASYNCFILE_read): adds the chunk to the bytes read and the destination, and
 * reads the next chunk (at most 0x8000 bytes, priority 99) with this callback; a short chunk or a cancel (+0x10)
 * finishes the request instead. The file stays open.
 *
 * @param opHandle  the read operation's handle
 * @param opStatus  its status
 * @param request  the read request
 */
void readfilereadcallback(int opHandle, int opStatus, struct REQUESTSTRUCTtag *request) {
    int n = FILESYS_completeop(request->fop);
    int x;
    int chunkSize;
    request->bytesread += n;
    (*(int*)&request->destaddr) += n;
    if (n <= 0x7FFF || request->cancelflag != 0) {
        finishrequest((REQUESTSTRUCTtag*)request);
        return;
    }
    x = request->readsize - n;
    chunkSize = x > 0x8000 ? 0x8000 : x;
    request->foffset += n;
    request->readsize = x;
    request->fop = FILESYS_read(request->fhandle, request->foffset, ((int)request->destaddr), chunkSize, 99, request);
    if (request->fop != 0) {
        FILESYS_callbackop(request->fop, readfilereadcallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_init);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/* hlafile.cpp's REQUESTSTRUCTtag (0x30, ealib/hlafile.h): [O] member names at these offsets. */
typedef struct E_F488 { int id; struct E_F488 *next; int pad[5]; volatile int fop; int pad2[4]; } E_F488;
extern E_F488 *hlafile_request_F488 __asm__("hlafile_request");
extern int numrequests_F488 __asm__("numrequests");
extern E_F488 *freequeue_F488[2] __asm__("freequeue");

/**
 * Sets up the async-file system once: a pool of @p n requests ("ASYNCFILE") on the free queue and its mutex.
 *
 * Does nothing when already set up or when @p n is above 256.
 *
 * @param n  number of requests (On Tour requests)
 * @param x  memory type for the pool (On Tour memtype)
 */
void ASYNCFILE_init(int n, int x) {
    E_F488 *reqs;
    int i;
    if (hlafile_request_F488 == 0 && n < 257) {
        numrequests_F488 = n;
        reqs = ((E_F488*(*)(char*, int, int))gFileSysOpts.malloc)("ASYNCFILE", n * 0x30, x);
        freequeue_F488[1] = &reqs[n - 1];
        freequeue_F488[0] = reqs;
        hlafile_request_F488 = reqs;
        MUTEX_create(hlafile_mutex);
        for (i = 0; i < n; i++) {
            hlafile_request_F488[i].id = i;
            hlafile_request_F488[i].next = &hlafile_request_F488[i + 1];
            hlafile_request_F488[i].fop = 0;
        }
        hlafile_request_F488[n - 1].next = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_restore);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int numrequests;

/**
 * Shuts the async-file layer down: cancels all requests, waits for them, frees the request table.
 *
 * Does nothing when hlafile_request is null. Otherwise cancels each of numrequests requests, pumps SYNCTASK_run
 * until none is busy, frees the table with gFileSysOpts' free function and destroys hlafile_mutex.
 */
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
extern int f_D4E8_F690(int, int, int, void *) __asm__("FILESYS_open");
extern void f_CF70_F690(int, void *) __asm__("FILESYS_callbackop");
extern char f_F2C0_F690[] __asm__("loadfileopencallback");

/**
 * Starts loading a whole file into newly allocated memory; returns the request id (0 on failure).
 *
 * Takes a request from freequeue, gives it an id, records the memory type, opens the file with FILESYS_open and
 * chains the size/read/close steps from the callback loadfileopencallback. A failed open puts the request back.
 *
 * @param name  the file name
 * @param memtype  allocation flags for the buffer (On Tour memtype)
 * @return the request id, or 0
 */
int ASYNCFILE_load(int name, int memtype) {
    struct REQUESTSTRUCTtag *req = (struct REQUESTSTRUCTtag *)queuefetch(freequeue);
    if (req != 0) {
        newrequestid(req);
        req->readsize = memtype;
        req->bytesread = 0;
        req->releaseflag = 0;
        req->cancelflag = 0;
        req->callback = 0;
        req->foffset = 0;
        req->destaddr = 0;
        (*(int*)&req->loadaddr) = 1;
        req->fop = f_D4E8_F690(name, 1, 100, req);
        if (req->fop != 0) {
            f_CF70_F690(req->fop, f_F2C0_F690);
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
/**
 * Starts loading a whole file asynchronously into a caller buffer; returns the request id, or 0 when no request is free
 * or the open could not be queued.
 *
 * Takes a free request (queuefetch, newrequestid), clears its state, sets the destination and size limit and opens the
 * file (priority 100) with callback loadfileopencallback.
 *
 * @param fileName  the path
 * @param address  the destination
 * @param maxSize  the destination size
 * @return the request id, or 0
 */
int ASYNCFILE_loadat(char *fileName, int address, int maxSize) {
    struct REQUESTSTRUCTtag *request = (struct REQUESTSTRUCTtag *)queuefetch((void **)freequeue);
    if (request == 0) return 0;
    newrequestid(request);
    request->readsize = maxSize;
    (*(int*)&request->destaddr) = address;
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
extern void fCF70_F808(int, char *) __asm__("FILESYS_callbackop");
extern int fD648_F808(int, int, int, int, int, void *) __asm__("FILESYS_read");
extern char fF3C0_F808[] __asm__("readfilereadcallback");

/**
 * Starts an asynchronous read from an open file into a buffer; returns the request id, or 0 when no request is free or
 * the read could not be queued. Reads in chunks of at most 0x8000 bytes through readfilereadcallback.
 *
 * @param file  the file handle
 * @param offset  the file offset
 * @param buffer  the destination
 * @param size  the byte count
 * @return the request id, or 0
 */
int ASYNCFILE_read(int file, int offset, int buffer, int size) {
    REQUESTSTRUCTtag* job = (REQUESTSTRUCTtag*)queuefetch(freequeue);
    if (((char*)job) != 0) {
        newrequestid(((char*)job));
        job->bytesread = 0;
        job->releaseflag = 0;
        job->cancelflag = 0;
        job->loadaddr = 0;
        job->callback = 0;
        job->fhandle = file;
        job->foffset = offset;
        job->readsize = size;
        job->destaddr = (char*)buffer;
        job->fop = fD648_F808(file, offset, buffer, size <= 0x8000 ? size : 0x8000, 100, job);
        if (job->fop != 0) {
            fCF70_F808(job->fop, fF3C0_F808);
            return *(int *)job;
        }
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_setcallback);
#ifdef SKIP_ASM
/**
 * Sets the done callback (+0x18) of an asynchronous file request; calls it at once when the request has already
 * finished (no operation pending). Does nothing for an unknown request or one that already has a callback.
 *
 * @param reqId  the request id
 * @param fn  the callback, given the request id
 */
void ASYNCFILE_setcallback(int reqId, void (*fn)(int)) {
    REQUESTSTRUCTtag* request = (REQUESTSTRUCTtag*)locaterequest(reqId);
    int done;
    if (((char*)request) == 0 || request->callback != 0) {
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
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Reports whether an asynchronous file request has finished.
 *
 * Looks the request up under the request-list mutex (locaterequest checks the handle's sequence number).
 *
 * @param handle  request handle
 * @return 1 when the request has no file-system command pending, 0 while one is, -1 for an invalid handle
 */
int ASYNCFILE_getstatus(int handle) {
    struct REQUESTSTRUCTtag *req;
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
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Waits for an asynchronous file request to finish, reports what it loaded and frees the request.
 *
 * Fails at once for an invalid or already-cancelled request; otherwise sets its release flag and waits on its
 * pending command with FILESYS_waitop(). If it was cancelled meanwhile, both outputs are zeroed. Either way
 * releaserequest() returns it to the free list.
 *
 * @param handle  request handle
 * @param address  if not 0, receives the start of the loaded data
 * @param size  if not 0, receives the number of bytes loaded
 * @return 1 on success, -1 for an invalid or cancelled request
 */
int ASYNCFILE_release(int handle, int *address, int *size) {
    struct REQUESTSTRUCTtag *req;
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
        releaserequest((REQUESTSTRUCTtag*)req);
        return -1;
    }
    if (address != 0) *address = ((int)req->destaddr) - req->bytesread;
    if (size != 0) *size = req->bytesread;
    releaserequest((REQUESTSTRUCTtag*)req);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlafile", ASYNCFILE_cancel);
#ifdef SKIP_ASM
/**
 * Cancels an async file request: stops its in-flight operation, or releases it when it has not started.
 *
 * @param handle  the request handle
 * @return 1 when cancelled; -1 for a bad handle, an already-cancelled request or one that has completed
 */
int ASYNCFILE_cancel(int handle) {
    int releaseFlag, fileOp, cancelFlag, lockState;
    REQUESTSTRUCTtag* req;
    fileOp = 0;
    cancelFlag = 0;
    MUTEX_lock(hlafile_mutex);
    releaseFlag = 0;
    req = (REQUESTSTRUCTtag*)locaterequest(handle);
    if (((char*)req) != 0 && ((fileOp = req->fop, cancelFlag = req->cancelflag, releaseFlag = req->releaseflag, fileOp != 0) || releaseFlag == 0)) {
        req->cancelflag = 1;
    }
    MUTEX_unlock(hlafile_mutex);
    if (((char*)req) != 0 && cancelFlag == 0) {
        if (req->cancelflag != 0) {
            if (fileOp != 0) {
                FILESYS_cancelop(fileOp);
                return 1;
            }
            if (releaseFlag == 0) {
                releaserequest(((char*)req));
            }
            return 1;
        }
    }
    return -1;
}
#endif
