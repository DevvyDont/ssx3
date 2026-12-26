#include "common.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "sce/eekernel.h"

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

int FILESYS_opstatus(int ophandle);
/* A handle word has OP_def's layout (a union over its int id), so its pool index is read through OP_def::sep. */
static inline int hValid_D1D8(int h) {
    return h != 0
        && ((h & 0xFFFFF) == (((unsigned int)gFileDevice.oplist[((OP_def *)&h)->sep.index].op.id) & 0xFFFFF));
}

int FILESYS_waitop(int ophandle);
extern void freeop_p(void *) __asm__("freeop");
extern void freehandle_p(void *) __asm__("freehandle");
int FILESYS_completeop(int ophandle);
extern void iFILE_perror_D5A0(FILEOPERATION_def *) __asm__("iFILE_perror");
extern void iFILESYS_ExecCommand_D5A0(FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");
int FILESYS_close(int filehandle, int priority, void *userdata);
extern void FILESYS_callbackop();
#endif

//100%
INCLUDE_ASM("ealib/realfile/syncfile", synccallback);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct S_EA48 { volatile int e, a, b, d, r, n; int c; int (*fn)(int, int, int, int, int, void *); int h; };
extern char synccallback_EA48[] __asm__("synccallback");

/**
 * Chunk callback of a blocking transfer: completes the chunk, advances buffer, offset and total by its size, and starts
 * the next chunk (at most 0x8000 bytes) through the job's transfer function with this callback, until the bytes run out
 * or a chunk comes back short. Clears the remaining count when it stops.
 *
 * @param request  the chunk operation's handle
 * @param mode  its status (1 = done)
 * @param job  the transfer job
 */
void synccallback(int request, int mode, struct S_EA48 *job) {
    int n = FILESYS_completeop(request);
    job->h = 0;
    if (mode == 1) {
        job->b += n;
        job->c += n;
        job->r += n;
        if (n < job->n) {
            job->d = 0;
        } else {
            job->d -= n;
        }
        if (job->d <= 0) {
            return;
        }
        if (job->d > 0x8000) {
            job->n = 0x8000;
        } else {
            job->n = job->d;
        }
        job->h = job->fn(job->a, job->b, job->c, job->n, job->e, job);
        if (job->h != 0) {
            FILESYS_callbackop(job->h, synccallback_EA48);
            return;
        }
    }
    job->d = 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/syncfile", syncblockio);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void FILESYS_callbackop_EB50(int, void (*)(void)) __asm__("FILESYS_callbackop");
extern void synccallback_EB50(void) __asm__("synccallback");

/**
 * Performs a synchronous read or write in blocks of at most 0x8000 bytes.
 *
 * Starts each block with @p fn (FILESYS_read or a write), chains the next block from the completion callback
 * synccallback and waits for the operation with FILESYS_waitop.
 *
 * @param filehandle   the file handle
 * @param offset   the file offset
 * @param buffer   the buffer
 * @param bytes   the total number of bytes
 * @param priority   queue priority
 * @param fn  the asynchronous transfer function to use
 * @return the number of bytes transferred
 */
int syncblockio(int filehandle, int offset, int buffer, int bytes, int priority, int (*fn)(int, int, int, int, int, void *)) {
    struct S_EA48 desc;
    desc.e = priority;
    desc.a = filehandle;
    desc.b = offset;
    desc.d = bytes;
    desc.r = 0;
    desc.n = bytes;
    desc.c = buffer;
    desc.fn = fn;
    if (desc.n > 0x8000) {
        desc.n = 0x8000;
    }
    desc.h = fn(filehandle, offset, desc.c, desc.n, priority, &desc);
    if (desc.h) {
        FILESYS_callbackop_EB50(desc.h, synccallback_EB50);
        do {
            FILESYS_waitop(desc.h);
        } while (desc.d || desc.h);
    }
    return desc.r;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_opensync);
#ifdef SKIP_ASM
extern int FILESYS_open_EBF0(int, int, int, int) __asm__("FILESYS_open");

/**
 * Opens a file and waits: returns 1 when the open succeeded (status 1) and stores the file handle (0 when the operation
 * could not be queued).
 *
 * @param name  the path
 * @param mode  the open mode flags
 * @param priority  the priority
 * @param outHandle  receives the file handle
 * @return 1 on success, else 0
 */
int FILESYS_opensync(int name, int mode, int priority, int *outHandle) {
    int ok = 0;
    int request = FILESYS_open_EBF0(name, mode, priority, 0);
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
extern void FILESYS_read_EC60(void) __asm__("FILESYS_read");
extern int syncblockio_EC60(int, int, int, int, int, void (*)(void)) __asm__("syncblockio");

/**
 * Reads from a file synchronously.
 *
 * Calls syncblockio with FILESYS_read as the transfer function.
 *
 * @param filehandle  the file handle
 * @param offset  the file offset
 * @param buffer  the destination buffer
 * @param bytes  the number of bytes
 * @param priority  queue priority
 * @return the number of bytes transferred (syncblockio)
 */
int FILESYS_readsync(int filehandle, int offset, int buffer, int bytes, int priority) {
    return syncblockio_EC60(filehandle, offset, buffer, bytes, priority, FILESYS_read_EC60);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_writesync);
#ifdef SKIP_ASM
extern void FILESYS_write_EC80(void) __asm__("FILESYS_write");

/**
 * Writes to a file synchronously.
 *
 * Calls syncblockio with FILESYS_write as the transfer function.
 *
 * @param filehandle  the file handle
 * @param offset  the file offset
 * @param buffer  the source buffer
 * @param bytes  the number of bytes
 * @param priority  queue priority
 * @return the number of bytes transferred (syncblockio)
 */
int FILESYS_writesync(int filehandle, int offset, int buffer, int bytes, int priority) {
    return syncblockio_EC60(filehandle, offset, buffer, bytes, priority, FILESYS_write_EC80);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_closesync);
#ifdef SKIP_ASM
/**
 * Closes a file synchronously.
 *
 * Queues the close with FILESYS_close, waits for it with FILESYS_waitop and collects the result with
 * FILESYS_completeop.
 *
 * @param filehandle  the file handle
 * @param priority  queue priority
 * @return 1 when the close succeeded, otherwise 0
 */
int FILESYS_closesync(int filehandle, int priority) {
    int temp_2;
    int var_2 = 0;

    temp_2 = FILESYS_close(filehandle, priority, 0);
    if (temp_2 != 0) {
        FILESYS_waitop(temp_2);
        var_2 = FILESYS_completeop(temp_2) != 0;
    }
    return var_2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_sizesync);
#ifdef SKIP_ASM
int FILESYS_size_ECF8(int, int, int) __asm__("FILESYS_size");

/**
 * Returns a file's size, waiting for the size operation (FILESYS_size); 0 when it could not be queued.
 *
 * @param file  the file handle
 * @param priority  the priority
 * @return the size in bytes
 */
int FILESYS_sizesync(int file, int priority) {
    int temp_2;
    int var_2 = 0;

    temp_2 = FILESYS_size_ECF8(file, priority, 0);
    if (temp_2 != 0) {
        FILESYS_waitop(temp_2);
        var_2 = FILESYS_completeop(temp_2);
    }
    return var_2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_addbigsync);
#ifdef SKIP_ASM
extern int FILESYS_addbig_ED50(const char *, int, int, int) __asm__("FILESYS_addbig");

/**
 * Adds a BIG archive and waits: returns 1 when it was added (status 1) and stores the archive handle (0 when the
 * operation could not be queued). The game mounts its .big files with it.
 *
 * @param name  the archive path
 * @param allocFlags  the memory flags
 * @param priority  the priority
 * @param outResult  receives the archive handle
 * @return 1 on success, else 0
 */
int FILESYS_addbigsync(const char *name, int allocFlags, int priority, int *outResult) {
    int ok = 0;
    int request = FILESYS_addbig_ED50(name, allocFlags, priority, 0);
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
int FILESYS_delbig_EDC0(int, int, int) __asm__("FILESYS_delbig");

/**
 * Removes a BIG archive and waits; returns nonzero when the operation completed with a nonzero result.
 *
 * @param file  the archive handle
 * @param priority  the priority
 * @return nonzero on success, 0 when it failed or could not be queued
 */
int FILESYS_delbigsync(int file, int priority) {
    int temp_2;
    int var_2 = 0;

    temp_2 = FILESYS_delbig_EDC0(file, priority, 0);
    if (temp_2 != 0) {
        FILESYS_waitop(temp_2);
        var_2 = FILESYS_completeop(temp_2) != 0;
    }
    return var_2;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/syncfile", FILESYS_existssync);
#ifdef SKIP_ASM
int FILESYS_exists_EE18(int, int, int) __asm__("FILESYS_exists");

/**
 * Returns whether a file exists, waiting for the exists operation (FILESYS_exists).
 *
 * @param name  the path
 * @param priority  the priority
 * @return nonzero when it exists
 */
int FILESYS_existssync(int name, int priority) {
    int temp_2;
    int var_2 = 0;

    temp_2 = FILESYS_exists_EE18(name, priority, 0);
    if (temp_2 != 0) {
        FILESYS_waitop(temp_2);
        var_2 = FILESYS_completeop(temp_2) != 0;
    }
    return var_2;
}
#endif
