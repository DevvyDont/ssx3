#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "sce/eekernel.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realfile/syncfile", synccallback);
#ifdef SKIP_ASM
// FILESYS_read or FILESYS_write.
typedef int (*BLOCKIOFUNC)(int filehandle, int offset, void *buffer, int bytes, int priority, void *userdata);

typedef struct BLOCKIO {
    volatile int priority;
    volatile int filehandle;
    volatile int offset;
    volatile int bytesleft;
    volatile int bytesdone;
    volatile int blocksize;             // 0x8000 at most
    char *buffer;
    BLOCKIOFUNC func;
    int fop;
} BLOCKIO;

// Chunk callback of a blocking transfer: completes the chunk, advances buffer, offset and total by its size, and
// starts the next chunk (at most 0x8000 bytes) through the job's transfer function with this callback, until the
// bytes run out or a chunk comes back short.
void synccallback(int request, int status, void *userdata) {
    BLOCKIO *job = userdata;
    int n = FILESYS_completeop(request);
    job->fop = 0;
    if (status == 1) {
        job->offset += n;
        job->buffer += n;
        job->bytesdone += n;
        if (n < job->blocksize) {
            job->bytesleft = 0;
        } else {
            job->bytesleft -= n;
        }
        if (job->bytesleft <= 0) {
            return;
        }
        if (job->bytesleft > 0x8000) {
            job->blocksize = 0x8000;
        } else {
            job->blocksize = job->bytesleft;
        }
        job->fop = job->func(job->filehandle, job->offset, job->buffer, job->blocksize, job->priority, job);
        if (job->fop != 0) {
            FILESYS_callbackop(job->fop, synccallback);
            return;
        }
    }
    job->bytesleft = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/syncfile", syncblockio);
#ifdef SKIP_ASM
// Performs a synchronous read or write in blocks of at most 0x8000 bytes.
int syncblockio(int filehandle, int offset, void *buffer, int bytes, int priority,
                BLOCKIOFUNC func) {
    BLOCKIO desc;
    desc.priority = priority;
    desc.filehandle = filehandle;
    desc.offset = offset;
    desc.bytesleft = bytes;
    desc.bytesdone = 0;
    desc.blocksize = bytes;
    desc.buffer = buffer;
    desc.func = func;
    if (desc.blocksize > 0x8000) {
        desc.blocksize = 0x8000;
    }
    desc.fop = func(filehandle, offset, desc.buffer, desc.blocksize, priority, &desc);
    if (desc.fop) {
        FILESYS_callbackop(desc.fop, synccallback);
        do {
            FILESYS_waitop(desc.fop);
        } while (desc.bytesleft || desc.fop);
    }
    return desc.bytesdone;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_opensync);
#ifdef SKIP_ASM
// Opens a file and waits: returns 1 when the open succeeded (status 1) and stores the file handle (0 when the
// operation could not be queued).
int FILESYS_opensync(const char *name, int mode, int priority, int *outHandle) {
    int ok = 0;
    int request = FILESYS_open(name, mode, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        ok = FILESYS_opstatus(request) == 1;
        *outHandle = FILESYS_completeop(request);
    } else {
        *outHandle = 0;
    }
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_readsync);
#ifdef SKIP_ASM
// Reads from a file synchronously.
int FILESYS_readsync(int filehandle, int offset, void *buffer, int bytes, int priority) {
    return syncblockio(filehandle, offset, buffer, bytes, priority, FILESYS_read);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_writesync);
#ifdef SKIP_ASM
// Writes to a file synchronously.
int FILESYS_writesync(int filehandle, int offset, void *buffer, int bytes, int priority) {
    return syncblockio(filehandle, offset, buffer, bytes, priority, FILESYS_write);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_closesync);
#ifdef SKIP_ASM
// Closes a file synchronously.
int FILESYS_closesync(int filehandle, int priority) {
    int request;
    int result = 0;

    request = FILESYS_close(filehandle, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        result = FILESYS_completeop(request) != 0;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_sizesync);
#ifdef SKIP_ASM
// Returns a file's size, waiting for the size operation (FILESYS_size); 0 when it could not be queued.
int FILESYS_sizesync(int file, int priority) {
    int request;
    int result = 0;

    request = FILESYS_size(file, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        result = FILESYS_completeop(request);
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_addbigsync);
#ifdef SKIP_ASM
// Adds a BIG archive and waits: returns 1 when it was added (status 1) and stores the archive handle (0 when the
// operation could not be queued).
int FILESYS_addbigsync(const char *name, int allocFlags, int priority, int *outResult) {
    int ok = 0;
    int request = FILESYS_addbig(name, allocFlags, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        ok = FILESYS_opstatus(request) == 1;
        *outResult = FILESYS_completeop(request);
    } else {
        *outResult = 0;
    }
    return ok;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_delbigsync);
#ifdef SKIP_ASM
// Removes a BIG archive and waits; returns nonzero when the operation completed with a nonzero result.
int FILESYS_delbigsync(int file, int priority) {
    int request;
    int result = 0;

    request = FILESYS_delbig(file, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        result = FILESYS_completeop(request) != 0;
    }
    return result;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_existssync);
#ifdef SKIP_ASM
// Returns whether a file exists, waiting for the exists operation (FILESYS_exists).
int FILESYS_existssync(char *name, int priority) {
    int request;
    int result = 0;

    request = FILESYS_exists(name, priority, 0);
    if (request != 0) {
        FILESYS_waitop(request);
        result = FILESYS_completeop(request) != 0;
    }
    return result;
}
#endif
