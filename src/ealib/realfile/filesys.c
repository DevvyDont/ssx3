#include "common.h"
#include "ealib/hlafile.h"
#include "ealib/filesys.h"
#include "ealib/lobbyapi.h"
#include "ealib/locale.h"
#include "ealib/threads.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_init);
#ifdef SKIP_ASM
extern char str_File_Sys_CBD8[] __asm__("str_File_Sys");

/**
 * Sets up the EA file system once: allocates its work memory and builds the command manager.
 *
 * Only acts while the command manager (gFileDevice) is unset. It allocates FILESYS_overhead()'s size through the
 * file-system allocator hook (tag "File Sys"), keeps the block in pFileDeviceMem and hands it to FILESYS_initadr().
 * Zero arguments take FILESYS_initadr's defaults: 16 file handles of 0x110 bytes, 1000 disc-directory entries
 * and 32 command slots of 0x30 bytes.
 *
 * @param maxopenfiles  number of file handles (0 for 16)
 * @param maxdirfiles  size of the disc directory table, probably in entries (0 for 1000)
 * @param maxfileops  number of queued-command slots (0 for 32)
 * @return 1 when the file system was set up by this call, 0 if it already was
 */
int FILESYS_init(int maxopenfiles, int maxdirfiles, int maxfileops) {
    int workBuffer;
    if (gFileDevice.maxfileops == 0) {
        workBuffer = ((int (*)(char*, int, int))gFileSysOpts.malloc)(str_File_Sys_CBD8, FILESYS_overhead(
                maxopenfiles, maxdirfiles, maxfileops), 0x100);
        pFileDeviceMem[0] = workBuffer;
        return FILESYS_initadr(maxopenfiles, maxdirfiles, maxfileops, workBuffer);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_initadr);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int FILESYS_cdSettings[];
extern void MEM_fill_CC88(int, int, int) __asm__("MEM_fill");
extern int CDVD_initFileSystem_CC88(int, int) __asm__("CDVD_initFileSystem");
/**
 * Initialises the file system in caller-supplied memory; returns 0 when it was already initialised.
 *
 * Zero arguments take the defaults (16 open files, 1000 directory entries, 32 file operations). Creates the mutex,
 * clears FILESYS_overhead's worth of @p mem, places the 0x30-byte operation table and the 0x110-byte handle table in
 * it, then calls FILEDEV_init(@p maxopenfiles, v), v being CDVD_initFileSystem's result for the directory entries when
 * FILESYS_cdSettings[2] is set and 0 otherwise.
 *
 * @param maxopenfiles  maximum open files (0: 16)
 * @param maxdirfiles  maximum directory entries (0: 1000)
 * @param maxfileops  maximum pending file operations (0: 32)
 * @param mem  the memory to use, at least FILESYS_overhead(a, b, c) bytes
 * @return 1 when initialised now, 0 when already initialised
 */
int FILESYS_initadr(int maxopenfiles, int maxdirfiles, int maxfileops, int mem) {
    int alignedDir;
    if (maxopenfiles == 0) maxopenfiles = 0x10;
    if (maxdirfiles == 0) maxdirfiles = 1000;
    if (maxfileops == 0) maxfileops = 0x20;
    if (gFileDevice.maxfileops == 0) {
        gFileDevice.minpriority = 0xFF;
        gFileDevice.maxfileops = maxfileops;
        gFileDevice.maxopen = maxopenfiles;
        MUTEX_create(&gFileDevice.mutex[0]);
        *(int*)&gFileDevice.oplist = mem;
        MEM_fill_CC88(((int)gFileDevice.oplist), 0, FILESYS_overhead(maxopenfiles, maxdirfiles, maxfileops));
        *(int*)&gFileDevice.handlelist = (int)gFileDevice.oplist + gFileDevice.maxfileops * 0x30;
        if (FILESYS_cdSettings[2] != 0) {
            alignedDir = CDVD_initFileSystem_CC88(maxdirfiles, gFileDevice.maxopen * 272 + (int)gFileDevice.handlelist);
        } else {
            alignedDir = 0;
        }
        FILEDEV_init(maxopenfiles, alignedDir);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_overhead);
#ifdef SKIP_ASM
/**
 * Returns how many bytes of memory the file system needs for the given limits.
 *
 * Zero arguments take the defaults (16, 1000, 32). The size is @p maxfileops * 0x30 (operations) + @p maxopenfiles * 0x110 (handles)
 * + @p maxdirfiles * (FILESYS_cdSettings[1] + 0xC) (directory entries) + 0x40.
 *
 * @param maxopenfiles  maximum open files
 * @param maxdirfiles  maximum directory entries
 * @param maxfileops  maximum pending file operations
 * @return the size in bytes
 */
int FILESYS_overhead(int maxopenfiles, int maxdirfiles, int maxfileops) {
    int x = maxopenfiles ? maxopenfiles : 0x10;
    int y = maxdirfiles ? maxdirfiles : 1000;
    int z = maxfileops ? maxfileops : 0x20;
    int sz = FILESYS_cdSettings[1] + 0xC;
    return z * 0x30 + x * 272 + y * sz + 0x40;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_restore);
#ifdef SKIP_ASM
extern void MEM_clear_CDE0(char *, int) __asm__("MEM_clear");

/**
 * Shuts the file system down: calls CDVD_shutdownFileSystem, frees and closes every added archive (FILESYS_closesync on its
 * file), releases the mutex (MUTEX_destroy), clears the command manager's state and frees its memory block (pFileDeviceMem)
 * through the free callback.
 */
void FILESYS_restore(void) {
    int *n;
    CDVD_shutdownFileSystem();
    for (n = (int*)gFileDevice.bigfilelist; n != 0; n = (int *)n[5]) {
        ((void (*)(int))gFileSysOpts.free)(n[0]);
        FILESYS_closesync(*(int *)n[3], 0);
    }
    MUTEX_destroy(((char*)&gFileDevice.mutex[0]));
    MEM_clear_CDE0((char*)&gFileDevice, 0x38);
    if (pFileDeviceMem[0] != 0) {
        ((void (*)(int))gFileSysOpts.free)(pFileDeviceMem[0]);
        pFileDeviceMem[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_opstatus);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/* A handle word has OP_def's layout (a union over its int id): it is valid while it is not 0 and its serial (bits
   0..19) still matches the id of the pool slot its index byte names. */
static __inline__ int FILESYS_validop(int ophandle) {
    int ok = 0;
    if (ophandle != 0) {
        ok = ((gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].op.id ^ ophandle) & 0xFFFFF) == 0;
    }
    return ok;
}

/**
 * Returns the status of a file operation, or -3 when the handle is stale (its serial no longer matches the slot named
 * by its index byte).
 *
 * @param ophandle  the operation handle
 * @return the status, or -3
 */
int FILESYS_opstatus(int ophandle) {
    // ORIGINAL-PTR: [O] the handle is an int (On Tour: FILESYS_opstatus(int ophandle)) and OP_def the union that
    //     splits it; [R] retail stores the argument and reads its index byte through its address (lbu 0x3 off
    //     the spilled word), so EA read the bit-fields in place.
    if (FILESYS_validop(ophandle) == 0) return -3;
    // status is volatile (FILEOPERATION_def): retail keeps this load out of the b delay slot
    return gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].status;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_operror);
#ifdef SKIP_ASM
typedef struct { unsigned char a, b, c, d; } T_CF10;

/**
 * Returns the error code (+0xC) of a file operation (no handle check).
 *
 * @param opHandle  the operation handle
 * @return the error code
 */
int FILESYS_operror(T_CF10 opHandle) {
    return gFileDevice.oplist[opHandle.d].error;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_opuserdata);
#ifdef SKIP_ASM
typedef struct { unsigned char a, b, c, d; } T_CF40;

/**
 * Returns the user data (+0x14) of a file operation (no handle check).
 *
 * @param opHandle  the operation handle
 * @return the user data
 */
void *FILESYS_opuserdata(T_CF40 opHandle) {
    return gFileDevice.oplist[opHandle.d].userdata;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_callbackop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef void (*Fn_CF70)(int, int, int);

void FILESYS_callbackop_impl(int h, Fn_CF70 fn) __asm__("FILESYS_callbackop");
/**
 * Sets the completion callback of a pending file operation.
 *
 * The operation slot is the handle's index byte (OP_def). When the operation has already finished (its status is
 * set), @p fn is called immediately with the handle, the status and the user data.
 *
 * @param ophandle   the operation handle
 * @param fn  the completion callback
 */
void FILESYS_callbackop_impl(int ophandle, Fn_CF70 fn) {
    struct FILEOPERATION_def *fop = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    fop->callback = fn;
    if (fop->status != 0) {
        fn(ophandle, fop->status, ((int)fop->userdata));
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_priorityop);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct H_CFC0 { unsigned int v; };
typedef struct Ent_CFC0 {
    int f0, f4;
    volatile int busy;
    int fC;
    int prio;
    char pad[0x18];
    struct Ent_CFC0 *next;
} Ent_CFC0;
typedef struct Sys_CFC0 {
    int f0, f4, f8, count, f10;
    char mutex[0x10];
    Ent_CFC0 *cur;
    char *table;
    int f2C;
    Ent_CFC0 *head;
} Sys_CFC0;

void FILESYS_priorityop_impl(struct H_CFC0 h, int prio) __asm__("FILESYS_priorityop");
extern Sys_CFC0 gFileDevice_CFC0 __asm__("gFileDevice");
/**
 * Changes a pending file operation's priority (+0x10) and moves it to its place in the priority-ordered queue.
 *
 * Does nothing for a stale handle. The queue is re-sorted only when two or more operations are queued, the operation is
 * not the running one, it is not busy (+0x8) and the priority changed. Runs under the file system's mutex.
 *
 * @param opHandle  the operation handle
 * @param prio  the new priority
 */
void FILESYS_priorityop_impl(struct H_CFC0 opHandle, int prio) {
    struct H_CFC0 handleCopy;
    Ent_CFC0 *fileOp;
    Ent_CFC0 *listOp;
    Ent_CFC0 *prev;
    int old;
    unsigned int handleBits = opHandle.v;
    int ok = 0;

    fileOp = (Ent_CFC0 *)(gFileDevice_CFC0.table + ((unsigned char *)&opHandle)[3] * 0x30);
    handleCopy.v = handleBits;
    if (handleBits != 0) {
        unsigned int x = (*(unsigned int *)(((unsigned char *)&handleCopy)[3] * 0x30 + gFileDevice_CFC0.table) ^ handleBits) & 0xFFFFF;
        ok = x == 0;
    }
    if (ok == 0) return;
    MUTEX_lock(gFileDevice_CFC0.mutex);
    old = fileOp->prio;
    fileOp->prio = prio;
    if (gFileDevice_CFC0.count >= 2 && fileOp != gFileDevice_CFC0.cur && fileOp->busy == 0 && old != prio) {
        prev = 0;
        for (listOp = gFileDevice_CFC0.head; listOp != 0 && listOp != fileOp; listOp = listOp->next) prev = listOp;
        if (prev != 0) prev->next = fileOp->next;
        else gFileDevice_CFC0.head = fileOp->next;
        prev = 0;
        for (fileOp->next = gFileDevice_CFC0.head; fileOp->next != 0 && !(fileOp->prio < fileOp->next->prio); fileOp->next = prev->next) prev = fileOp->next;
        if (prev != 0) prev->next = fileOp;
        else gFileDevice_CFC0.head = fileOp;
    }
    MUTEX_unlock(gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_cancelop);
#ifdef SKIP_ASM
/**
 * Asks the file system to cancel a pending operation.
 *
 * The handle must still be valid (FILESYS_validop); operations of type 3 and 0xA (OP_def's type bits) cannot be
 * cancelled, the others get their cancelled flag set.
 *
 * @param ophandle  the operation handle
 */
void FILESYS_cancelop(int ophandle) {
    // ORIGINAL-PTR: [O] the handle is an int (On Tour: FILESYS_cancelop(int ophandle)) and OP_def the union that
    //     splits it; [R] retail stores the argument and reads its index byte through its address (lbu 0x3 off
    //     the spilled word), so EA read the bit-fields in place.
    int opType;
    if (FILESYS_validop(ophandle) != 0) {
        opType = ((unsigned int)ophandle >> 20) & 0xF;
        if (opType != FOPTYPE_close && opType != FOPTYPE_delbig) {
            gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].cancelled = 1;
        }
    }
}
#endif

#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* gFileDevice: the file system's command manager (FILESYS_initadr sets it up). Layout from every use in this unit;
   field names are FILE_FILEDEVICE's. Several fields are also reached through their own splat symbols (declared
   below), which the functions that address them directly must keep using. */
struct sFsCmdId {
    unsigned int id : 20;
    unsigned int type : 4;
    unsigned int idx : 8;           /* index in gFileDevice.oplist */
};
/* Member names: FILE_FILEDEVICE's ([O], ealib/filesys.h) at the same offsets. */
struct sAB0 {
    int maxfileops;                 /* number of commands */
    int maxopen;                    /* number of open files */
    int minpriority;                /* highest priority run (also D_00519AB8) */
    int numopsqueued;               /* commands queued */
    int waitlevel;                  /* callback depth */
    int mutex[4];                   /* mutex (also D_00519AC4) */
    struct FILEOPERATION_def *exec;             /* running */
    struct FILEOPERATION_def *oplist;           /* commands (also D_00519AD8) */
    struct HANDLE_def *handlelist;              /* open files */
    struct FILEOPERATION_def *opqhead;          /* queue */
    struct FILEBIG_def *bigfilelist;            /* archives (also D_00519AE4) */
    int pFileDeviceMem;             /* (also pFileDeviceMem) */
};
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_waitop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/* A handle word has OP_def's layout (a union over its int id), so its pool index is read through OP_def::sep. */
static inline int hValid_D1D8(int h) {
    return h != 0
        && ((h & 0xFFFFF) == (((unsigned int)gFileDevice.oplist[((OP_def *)&h)->sep.index].op.id) & 0xFFFFF));
}

/**
 * Blocks until a file operation completes and returns its result.
 *
 * While the operation's status is 0, runs SYNCTASK_run when THREAD_iscurrent allows it, else sleeps with
 * THREAD_yield(1). Returns -3 as soon as the handle stops being valid.
 *
 * @param ophandle  the operation handle
 * @return the operation's result, or -3 for an invalid handle
 */
int FILESYS_waitop(int ophandle) {
    // ORIGINAL-PTR: [O] the handle is an int (On Tour: FILESYS_waitop(int ophandle)) and OP_def the union that
    //     splits it; [R] retail stores the argument and reads its index byte through its address (lbu 0x3 off
    //     the spilled word), so EA read the bit-fields in place.
    FILEOPERATION_def *fop = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    if (!hValid_D1D8(ophandle)) {
        return -3;
    }
    while (fop->status == 0) {
        if (THREAD_iscurrent(0) != 0) {
            SYNCTASK_run(0);
        } else {
            THREAD_yield(1);
        }
        if (!hValid_D1D8(ophandle)) {
            return -3;
        }
    }
    return fop->status;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_completeop);
#ifdef SKIP_ASM
extern void freeop_p(void *) __asm__("freeop");
extern void freehandle_p(void *) __asm__("freehandle");

/**
 * Finishes a completed file operation: returns its result and releases its resources.
 *
 * Picks the result by operation type (a size, a handle, a byte count...), frees a handle the operation owned with
 * freehandle and the operation slot with freeop.
 *
 * @param ophandle  the operation handle
 * @return the operation's result
 */
int FILESYS_completeop(int ophandle) {
    int ret = 0;
    struct FILEOPERATION_def *slot = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    int sum;
    struct HANDLE_def *fileHandle;

    switch (slot->status) {
    case 0:
        break;
    case 1:
        switch (slot->op.sep.type) {
        case FOPTYPE_open:
        case FOPTYPE_addbig:
            ret = (int)slot->handle;
            break;
        case FOPTYPE_close:
        case FOPTYPE_null:
        case FOPTYPE_delbig:
            ret = slot->status;
            break;
        case FOPTYPE_size:
        case FOPTYPE_exist:
            ret = slot->value;
            break;
        case FOPTYPE_read:
            ret = slot->amount;
            break;
        case FOPTYPE_write:
            fileHandle = slot->handle;
            ret = slot->amount;
            sum = ret + slot->value;
            if (fileHandle->length < sum) {
                fileHandle->length = sum;
            }
            break;
        }
        break;
    case -2:
    case -1: {
        int type = ((unsigned int)slot->op.id >> 20) & 0xF;
        if (type == FOPTYPE_open || type == FOPTYPE_addbig) {
            freehandle_p(slot->handle);
        }
        break;
    }
    }
    freeop_p(slot);
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_exists);
#ifdef SKIP_ASM
extern void f_E668_D438(int *) __asm__("iFILE_perror");
extern void f_Exec_D438(int *) __asm__("iFILESYS_ExecCommand");

/**
 * Queues a file-exists operation (type 8) for a path; returns its handle.
 *
 * Takes an operation (reserveop) and a handle slot (reservehandle) for the name; without a free slot the error is
 * set to 2 (iFILE_perror). The name is copied into the slot and the operation is run (iFILESYS_ExecCommand).
 *
 * @param fileName  the path
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_exists(char *fileName, int priority, void *userData) {
    struct FILEOPERATION_def *fileOp = (struct FILEOPERATION_def *)reserveop();
    fileOp->userdata = userData;
    fileOp->priority = priority;
    fileOp->op.id = (fileOp->op.id & 0xFF0FFFFF) | 0x800000;
    fileOp->value = 1;
    fileOp->handle = reservehandle();
    if (fileOp->handle == 0) {
        fileOp->error = FERR_NoHandles;
        f_E668_D438((int *)fileOp);
    }
    strncpy(fileOp->handle->name, fileName, 0x100);
    f_Exec_D438((int *)fileOp);
    return fileOp->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_open);
#ifdef SKIP_ASM
extern void iFILESYS_ExecCommand();
extern void iFILE_perror();

/**
 * Queues an asynchronous file open and returns the operation handle.
 *
 * Reserves an operation slot and a file handle (failing the operation with error 2 when none is free), records
 * the open flags, priority and user data, copies the name into the handle and hands the command to
 * iFILESYS_ExecCommand.
 *
 * @param name  the file name
 * @param modeflags  open mode flags
 * @param priority  queue priority
 * @param userdata  user data passed to the completion callback
 * @return the operation handle
 */
int FILESYS_open(char *name, int modeflags, int priority, void *userdata) {
    FILEOPERATION_def* fop = (FILEOPERATION_def*)reserveop();
    struct HANDLE_def *fileHandle;
    fop->userdata = userdata;
    fop->value = modeflags;
    fop->priority = priority;
    *(int *)fop = (*(int *)fop & 0xFF0FFFFF) | 0x200000;
    fileHandle = reservehandle();
    fop->handle = fileHandle;
    if (fileHandle == 0) {
        fop->error = FERR_NoHandles;
        iFILE_perror(((char*)fop));
    }
    strncpy(fop->handle->name, name, 0x100);
    iFILESYS_ExecCommand(((char*)fop));
    return *(int *)fop;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_close);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void iFILE_perror_D5A0(FILEOPERATION_def *) __asm__("iFILE_perror");
extern void iFILESYS_ExecCommand_D5A0(FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");

/**
 * Queues an asynchronous file close and returns the operation handle.
 *
 * Reserves an operation slot (type 3), records @p filehandle, the priority and the user data; when the handle is a
 * mounted BIG archive's (gFileDevice.bigfilelist) the operation is failed with error 3 instead. The command goes to
 * iFILESYS_ExecCommand.
 *
 * @param filehandle  the file handle
 * @param priority  queue priority
 * @param userdata  user data passed to the completion callback
 * @return the operation handle
 */
int FILESYS_close(int filehandle, int priority, void *userdata) {
    // ORIGINAL-PTR: [O] EA's API hands file handles out as ints (On Tour: FILESYS_close(int filehandle, ...),
    //     FILESYS_open returns int) while FILEOPERATION_def::handle is the HANDLE_def* the int carries.
    FILEOPERATION_def *fop;
    struct FILEBIG_def *n;

    fop = reserveop();
    n = gFileDevice.bigfilelist;
    fop->op.sep.type = FOPTYPE_close;
    fop->priority = priority;
    fop->userdata = userdata;
    fop->handle = (struct HANDLE_def *)filehandle;
    for (; n != 0; n = n->next) {
        if ((int)n->handle == filehandle) {
            fop->error = FERR_BigClose;
            iFILE_perror_D5A0(fop);
            break;
        }
    }
    iFILESYS_ExecCommand_D5A0(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_read);
#ifdef SKIP_ASM
extern void iFILE_perror_D648(FILEOPERATION_def *) __asm__("iFILE_perror");
extern void iFILESYS_ExecCommand_D648(FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");

int FILESYS_read_impl(HANDLE_def *filehandle, int offset, void *buffer, int bytes, int priority, void *userdata)
    __asm__("FILESYS_read");
/**
 * Queues an asynchronous read and returns the operation handle.
 *
 * Reserves an operation slot (type 4), records the handle, offset, buffer, priority and user data, clamps the
 * byte count so the read stops at the end of the file (the handle's length) and hands the command to
 * iFILESYS_ExecCommand. A null handle fails the operation with error 6.
 *
 * @param filehandle  the file handle
 * @param offset  the file offset
 * @param buffer  the destination buffer
 * @param bytes  the number of bytes to read
 * @param priority  queue priority
 * @param userdata  user data passed to the completion callback
 * @return the operation handle
 */
int FILESYS_read_impl(HANDLE_def *filehandle, int offset, void *buffer, int bytes, int priority, void *userdata) {
    FILEOPERATION_def *fop;
    int n;

    fop = reserveop();
    fop->userdata = userdata;
    fop->priority = priority;
    fop->op.sep.type = FOPTYPE_read;
    if (filehandle == 0) {
        fop->error = FERR_InvalidHandle;
        iFILE_perror_D648(fop);
    }
    fop->handle = filehandle;
    n = filehandle->length;
    fop->data = buffer;
    if (n < offset + bytes) bytes = n - offset;
    fop->value = offset;
    fop->amount = bytes;
    iFILESYS_ExecCommand_D648(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_write);
#ifdef SKIP_ASM
/**
 * Queues a write operation (type 5) on an open file; returns its handle. A null file sets error 6 (iFILE_perror).
 *
 * @param file  the file handle
 * @param offset  the file offset
 * @param buffer  the data
 * @param size  the byte count
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_write(int file, int offset, void *buffer, int size, int priority, void *userData) {
    // ORIGINAL-PTR: [O] EA's API hands file handles out as ints (On Tour: FILESYS_write(int filehandle, ...),
    //     FILESYS_open returns int) while FILEOPERATION_def::handle is the HANDLE_def* the int carries.
    FILEOPERATION_def* cmd = (FILEOPERATION_def*)reserveop();
    cmd->userdata = userData;
    *(int *)cmd = (*(int *)cmd & 0xFF0FFFFF) | 0x500000;
    if (file == 0) {
        cmd->error = FERR_InvalidHandle;
        iFILE_perror(((char*)cmd));
    }
    cmd->handle = (struct HANDLE_def*)file;
    cmd->priority = priority;
    cmd->amount = size;
    cmd->value = offset;
    cmd->data = buffer;
    iFILESYS_ExecCommand(((char*)cmd));
    return *(int *)cmd;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_size);
#ifdef SKIP_ASM
extern void iFILE_perror_D7E0(struct FILEOPERATION_def *) __asm__("iFILE_perror");

/**
 * Creates a size operation (type 6) for an open file; returns its handle. The size (the handle's length) is stored as
 * the result (value) and the operation completes at once; a null file sets error 6 instead.
 *
 * @param file  the file handle
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_size(struct HANDLE_def *file, int priority, void *userData) {
    struct FILEOPERATION_def *fop;

    fop = reserveop();
    fop->userdata = userData;
    fop->priority = priority;
    fop->op.id = (fop->op.id & 0xFF0FFFFF) | 0x600000;
    if (file != 0) {
        fop->value = file->length;
        fop->status = 1;
    } else {
        fop->error = FERR_InvalidHandle;
        iFILE_perror_D7E0(fop);
    }
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_null);
#ifdef SKIP_ASM
extern void iFILESYS_ExecCommand_D878(struct FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");

/**
 * Queues an operation of type 7 that carries no file and no data (a no-op that completes in queue order); returns its
 * handle. The first argument is not used.
 *
 * @param fileDevice  unused (a file device)
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_null(int fileDevice, int priority, void *userData) {
    struct FILEOPERATION_def *fop = reserveop();
    fop->userdata = userData;
    fop->priority = priority;
    fop->op.id = (fop->op.id & 0xFF0FFFFF) | 0x700000;
    iFILESYS_ExecCommand_D878(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", iFILE_addbigreadcallback);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern void FILESYS_callbackop();
/* gFileDevice: the file system's command manager (FILESYS_initadr sets it up). Layout from every use in this unit;
   field names are FILE_FILEDEVICE's. Several fields are also reached through their own splat symbols (declared
   below), which the functions that address them directly must keep using. */
extern int BIG_typeofheader_D8E8(int) __asm__("BIG_typeofheader");
extern int BIG_sizeofheader_D8E8(int) __asm__("BIG_sizeofheader");
extern void iFILESYS_ExecCommand_D8E8(void *) __asm__("iFILESYS_ExecCommand");
extern char iFILE_addbigreadcallback_D8E8[] __asm__("iFILE_addbigreadcallback");

/**
 * Read callback of adding an archive: completes the read and checks the BIG header; reads the whole header when it is
 * larger than the buffer, else links the archive (gFileDevice.bigfilelist) and runs the add operation.
 *
 * A buffer that does not hold a BIG header (BIG_typeofheader 0) is freed. A larger header gets a new buffer of
 * BIG_sizeofheader bytes and another FILESYS_read with this callback.
 *
 * @param opHandle  the read operation's handle
 * @param opStatus  its status
 * @param bigNode  the archive record
 */
void iFILE_addbigreadcallback(int opHandle, int opStatus, struct FILEBIG_def *bigNode) {
    int n, k;
    struct HANDLE_def *fileHd;
    struct FILESYSOPTS *fs;
    struct FILEOPERATION_def *fileCmd = &gFileDevice.oplist[((OP_def *)&opHandle)->sep.index];
    fileHd = fileCmd->handle;
    k = fileCmd->priority;
    bigNode->handle = fileHd;
    ((struct FILEOPERATION_def*)bigNode->fop)->handle = fileHd;
    FILESYS_completeop(opHandle);
    if (BIG_typeofheader_D8E8(((int)bigNode->header)) == 0) {
        gFileSysOpts.free((void *)((int)bigNode->header));
    }
    n = BIG_sizeofheader_D8E8(((int)bigNode->header));
    if (bigNode->headersize < n) {
        fs = &gFileSysOpts;
        fs->free((void *)((int)bigNode->header));
        bigNode->headersize = n;
        (*(int*)&bigNode->header) = (int)fs->malloc("bigfile buf", n, bigNode->memflags);
        opHandle = FILESYS_read(bigNode->handle, 0, ((int)bigNode->header), n, k, bigNode);
        FILESYS_callbackop(opHandle, iFILE_addbigreadcallback_D8E8);
    } else {
        bigNode->next = (struct FILEBIG_def*)gFileDevice.bigfilelist;
        gFileDevice.bigfilelist = bigNode;
        iFILESYS_ExecCommand_D8E8(((struct FILEOPERATION_def*)bigNode->fop));
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", iFILE_addbigopencallback);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int FILESYS_read_DA10(int, int, void *, int, int, struct FILEBIG_def *) __asm__("FILESYS_read");
extern void FILESYS_callbackop_DA10(int, void *) __asm__("FILESYS_callbackop");
extern void iFILESYS_ExecCommand_DA10(struct FILEOPERATION_def *) __asm__("iFILESYS_ExecCommand");
extern char iFILE_addbigreadcallback_DA10[] __asm__("iFILE_addbigreadcallback");

/**
 * Open callback of adding an archive: on success reads the first 0x800 bytes into the record's header buffer (at the
 * open operation's priority) with callback iFILE_addbigreadcallback; on failure sets error 4 on the add operation (fop)
 * and runs it.
 *
 * @param opHandle  the open operation's handle
 * @param opStatus  its status (1 = opened)
 * @param bigRec  the archive record
 */
void iFILE_addbigopencallback(int opHandle, int opStatus, struct FILEBIG_def *bigRec) {
    // ORIGINAL-PTR: [O] the handle is an int (On Tour: iFILE_addbigopencallback(int ophandle, ...)) and
    //     OP_def the union that splits it; [R] retail stores the argument and reads its index byte through its
    //     address (lbu 0x3 off the spilled word), so EA read the bit-fields in place.
    int priority = gFileDevice.oplist[((OP_def *)&opHandle)->sep.index].priority;
    int fileHandle = FILESYS_completeop(opHandle);
    if (opStatus != 1) {
        bigRec->fop->error = FERR_BigOpen;
        iFILESYS_ExecCommand_DA10(bigRec->fop);
    } else {
        opHandle = FILESYS_read_DA10(fileHandle, 0, bigRec->header, 0x800, priority, bigRec);
        FILESYS_callbackop_DA10(opHandle, iFILE_addbigreadcallback_DA10);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_addbig);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { unsigned int pad0 : 20; unsigned int f : 4; unsigned int pad1 : 8; int a; int b; int c; int d; int e; int f1; int g; int h; int i; } C_DAC0;
typedef struct Q_DAC0 { int pad[3]; char *name; int p10; struct Q_DAC0 *next; } Q_DAC0;
typedef struct { int buf; int size; int b; int pad; C_DAC0 *cmd; } R_DAC0;
extern void iFILESYS_ExecCommand_DAC0(C_DAC0 *) __asm__("iFILESYS_ExecCommand");
extern int strncmp_DAC0(char *, char *, int) __asm__("strncmp");
extern void fCF70_DAC0(int, void *) __asm__("FILESYS_callbackop");
extern char iFILE_addbigopencallback_DAC0[] __asm__("iFILE_addbigopencallback");

/**
 * Queues adding a BIG archive (type 9); returns the operation handle.
 *
 * An archive already added under that name is linked to the operation, which runs at once. Quirk: that path returns the
 * operation's address, not its handle (On Tour's returns the handle). Otherwise an 0x18-byte record and an 0x800 buffer
 * are allocated (gFileSysOpts alloc) and the file is opened with callback iFILE_addbigopencallback.
 *
 * @param name  the archive path
 * @param memFlags  the memory flags
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_addbig(char *name, int memFlags, int priority, int userData) {
    Q_DAC0 *bigNode = (Q_DAC0*)gFileDevice.bigfilelist;
    C_DAC0 *fileOp = reserveop();
    R_DAC0 *bigRec;
    fileOp->f = 9;
    fileOp->e = userData;
    fileOp->d = priority;
    for (; bigNode != 0; bigNode = bigNode->next) {
        if (strncmp_DAC0(name, bigNode->name + 0x10, 0x100) == 0) {
            fileOp->i = (int)bigNode->name;
            iFILESYS_ExecCommand_DAC0(fileOp);
            return (int)fileOp;
        }
    }
    bigNode = gFileSysOpts.malloc(name, 0x18, memFlags);
    ((R_DAC0 *)bigNode)->cmd = fileOp;
    ((R_DAC0 *)bigNode)->size = 0x800;
    ((R_DAC0 *)bigNode)->b = memFlags;
    ((R_DAC0 *)bigNode)->buf = (int)gFileSysOpts.malloc("bigfile buf", 0x800, memFlags);
    fCF70_DAC0(FILESYS_open(name, 1, priority, (R_DAC0 *)bigNode), iFILE_addbigopencallback_DAC0);
    return *(int *)fileOp;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", iFILE_delbigclosecallback);
#ifdef SKIP_ASM
extern void iFILESYS_ExecCommand(int);

/**
 * Close callback of removing an archive: completes the close and runs the remove operation (@p userData).
 *
 * @param request  the close operation's handle
 * @param status  its status
 * @param userData  the remove operation
 */
void iFILE_delbigclosecallback(int request, int status, int userData) {
    FILESYS_completeop(request);
    iFILESYS_ExecCommand(userData);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_delbig);
#ifdef SKIP_ASM
extern int FILESYS_close_DC30(HANDLE_def *, int, FILEOPERATION_def *) __asm__("FILESYS_close");
extern void FILESYS_callbackop_DC30(int, void *) __asm__("FILESYS_callbackop");

/**
 * Queues removing a BIG archive (operation type 10); returns the operation handle.
 *
 * Error 7 (FERR_DelBig) when the archive file itself lies inside another archive (its bigoffset is set), 8
 * (FERR_RemoveBig, and status -2) when a file opened from it is still open, 5 (FERR_NoExist) when it is not in the
 * archive list. The record and its header buffer are freed and the file closed with callback
 * iFILE_delbigclosecallback. Quirk: an archive missing from the list still has its (null) node unlinked and freed.
 *
 * @param bigHandle  the archive's open file
 * @param priority  the priority
 * @param userData  the user data
 * @return the operation handle
 */
int FILESYS_delbig(HANDLE_def *bigHandle, int priority, void *userData) {
    FILEBIG_def *prev;
    FILEBIG_def *big;
    FILEOPERATION_def *fileOp;
    HANDLE_def *openFile;
    int i;

    prev = 0;
    big = gFileDevice.bigfilelist;
    fileOp = reserveop();
    openFile = gFileDevice.handlelist;
    fileOp->userdata = userData;
    fileOp->priority = priority;
    fileOp->op.sep.type = FOPTYPE_delbig;
    if (bigHandle->bigoffset != 0) {
        fileOp->error = FERR_DelBig;
    }
    for (i = 0; i < gFileDevice.maxopen; i++, openFile++) {
        /* a file inside an archive (bigoffset set) keeps the archive's node in info */
        if (openFile != 0 && openFile->bigoffset != 0 && ((FILEBIG_def *)openFile->info)->handle == bigHandle) {
            fileOp->status = -2;
            fileOp->error = FERR_RemoveBig;
            break;
        }
    }
    while (big != 0 && big->handle != bigHandle) {
        prev = big;
        big = big->next;
    }
    if (big == 0) {
        fileOp->error = FERR_NoExist;
    }
    if (prev != 0) {
        prev->next = big->next;
    } else {
        gFileDevice.bigfilelist = gFileDevice.bigfilelist->next;
    }
    gFileSysOpts.free(big->header);
    gFileSysOpts.free(big);
    FILESYS_callbackop_DC30(FILESYS_close_DC30(bigHandle, priority, fileOp), iFILE_delbigclosecallback);
    return fileOp->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_atomic);
#ifdef SKIP_ASM
int FILESYS_atomic_DDF0(int (*arg0)(int, int), int arg1, int arg2, int arg3) __asm__("FILESYS_atomic");
/**
 * Runs a file-system callback with the command queue's priority limit set to a given priority.
 *
 * Saves the limit (gFileDevice word 2; only queued commands at or below it may start), sets it to @p priority, calls
 * arg0(arg2, arg3), restores the old limit and then restarts the queue with iFILESYS_ExecCommand(0). The
 * FILE_load family uses it to load synchronously at sync_priority.
 *
 * @param func  callback to run, called with (priority, @p userData)
 * @param fileDevice  unused
 * @param priority  priority limit to use while the callback runs
 * @param userData  argument passed through to the callback
 * @return the callback's result
 */
int FILESYS_atomic_DDF0(int (*func)(int, int), int fileDevice, int priority, int userData) {
    int prevMinPriority;
    int temp_2;

    prevMinPriority = gFileDevice.minpriority;
    gFileDevice.minpriority = priority;
    temp_2 = func(priority, userData);
    gFileDevice.minpriority = prevMinPriority;
    iFILESYS_ExecCommand(0);
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setminpriority);
#ifdef SKIP_ASM
void iFILESYS_ExecCommand_DE50(int) __asm__("iFILESYS_ExecCommand");
/**
 * Sets the file system's run limit (gFileDevice +0x8: queued operations run only while their priority is at most this)
 * and restarts the queue (iFILESYS_ExecCommand(0)).
 *
 * @param priorityLimit  the priority limit
 */
void FILESYS_setminpriority(int priorityLimit) {
    gFileDevice.minpriority = priorityLimit;
    iFILESYS_ExecCommand_DE50(0);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setcurrentpath);
#ifdef SKIP_ASM
extern char *strcpy_DE78(char *, char *) __asm__("strcpy");
extern int strncmp_DE78(char *, char *, int) __asm__("strncmp");
extern void strcat_DE78(char *, char *) __asm__("strcat");
extern char *REAL_filedevice_DE78[] __asm__("REAL_filedevice");
extern char *str_I_DE78[] __asm__("str_I");
extern int currentfilesystem_DE78[] __asm__("currentfilesystem");

/**
 * Sets the file system's current path (currentdirectory) from @p path.
 *
 * With the 3-character device prefix (str_I) the call is ignored when the device mode (availablefilesystems & 3) is 2, else
 * device 1 is selected (currentfilesystem) and the prefix skipped; with the host root prefix (REAL_filedevice) it is ignored unless
 * mode bit 2 is set, else device 2 is selected. The rest is copied and, when it fits, ends with '/'. ps2main passes
 * "cd:".
 *
 * @param path  the path
 */
void FILESYS_setcurrentpath(char *path) {
    int n, len;
    n = strlen(REAL_filedevice_DE78[0]);
    if (strncmp_DE78(path, str_I_DE78[0], 3) == 0) {
        if ((availablefilesystems[0] & 3) == 2) return;
        currentfilesystem_DE78[0] = 1;
        path += 3;
    } else if (strncmp_DE78(path, REAL_filedevice_DE78[0], n) == 0) {
        if (!(availablefilesystems[0] & 2)) return;
        currentfilesystem_DE78[0] = 2;
        path += n;
    }
    strcpy_DE78(currentdirectory, path);
    if (currentdirectory[0xFF] == 0) {
        len = strlen(currentdirectory);
        if (len > 0 && currentdirectory[len - 1] != 47) {
            strcat_DE78(currentdirectory, "/");
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_getcurrentpath);
#ifdef SKIP_ASM
/**
 * Copies the file system's current path (currentdirectory, up to 0x100 bytes) to @p dst.
 *
 * @param dst  the output buffer
 */
void FILESYS_getcurrentpath(char *dst) {
    strncpy(dst, currentdirectory, 0x100);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", iFILESYS_ExecCommand);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* gFileDevice: the file system's command manager (FILESYS_initadr sets it up). Layout from every use in this unit;
   field names are FILE_FILEDEVICE's. Several fields are also reached through their own splat symbols (declared
   below), which the functions that address them directly must keep using. */
extern int FILEDEV_open_FX(char *, int, void *) __asm__("FILEDEV_open");
extern int BIG_locateentryz_FX(int, char *, int, int *, int *) __asm__("BIG_locateentryz");
extern void freehandle_FX(void *) __asm__("freehandle");

void iFILESYS_ExecCommand_impl(struct FILEOPERATION_def *c) __asm__("iFILESYS_ExecCommand");
extern struct sAB0 gFileDevice_DFA8 __asm__("gFileDevice");
/**
 * Queues a file-system command and, when the device is idle, starts the next queued command.
 *
 * A non-null @p fileOp is inserted into the pending list ordered by priority (after any of equal priority). Nothing
 * starts while a command is current or a completion callback is running, or when the head's priority is above
 * the limit. The started command runs by type (bits 20-23 of its first word): 2 opens and 8 checks a file
 * (a plain name opens a device file, "|name" or "archive|name" looks inside the mounted BIG archives), 3
 * closes, 4 reads, 5 writes, 6 reports the file size, and 7, 9 and 10 complete at once. An aborted command
 * completes at once with status -1.
 *
 * @param fileOp  command to queue, or 0 just to try starting the next one
 */
void iFILESYS_ExecCommand_impl(struct FILEOPERATION_def *fileOp) {
    char path[256];
    char file[256];
    int off;
    int x;
    struct FILEBIG_def *n;
    struct HANDLE_def *hd;
    int mode;
    int found;
    MUTEX_lock(gFileDevice.mutex);
    if (fileOp != 0) {
        struct FILEOPERATION_def *prev = 0;
        fileOp->next = gFileDevice.opqhead;
        while (fileOp->next != 0 && !(fileOp->priority < fileOp->next->priority)) {
            prev = fileOp->next;
            fileOp->next = prev->next;
        }
        if (prev != 0) {
            prev->next = fileOp;
        } else {
            gFileDevice_DFA8.opqhead = fileOp;
        }
        gFileDevice_DFA8.numopsqueued++;
    }
    if (gFileDevice_DFA8.exec != 0 || gFileDevice_DFA8.waitlevel != 0) {
        MUTEX_unlock(gFileDevice_DFA8.mutex);
        return;
    }
    fileOp = gFileDevice_DFA8.opqhead;
    if (fileOp != 0 && fileOp->priority <= gFileDevice_DFA8.minpriority) {
        gFileDevice_DFA8.opqhead = fileOp->next;
        gFileDevice_DFA8.numopsqueued--;
    } else {
        fileOp = 0;
    }
    gFileDevice_DFA8.exec = fileOp;
    MUTEX_unlock(gFileDevice_DFA8.mutex);
    if (fileOp == 0) return;
    if (fileOp->cancelled != 0) {
        iFILESYS_CommandCompleteCallback(0);
        return;
    }
    switch ((((unsigned int)fileOp->op.id) >> 20) & 0xF) {
    case FOPTYPE_open:
    case FOPTYPE_exist:
        file[0] = 0;
        if (strchr(fileOp->handle->name, '|')) {
            if (*fileOp->handle->name == '|') {
                mode = 2;
            } else {
                int len;
                char *bar = strchr(fileOp->handle->name, '|');
                mode = 4;
                len = bar - fileOp->handle->name;
                path[0] = 0;
                strncpy(path, fileOp->handle->name, len);
                path[len] = 0;
            }
            strcpy(file, strchr(fileOp->handle->name, '|') + 1);
        } else {
            mode = 1;
            if (fileOp->value & 1) {
                mode = 3;
                strcpy(file, fileOp->handle->name);
            }
        }
        found = 0;
        if ((mode & 1) && FILEDEV_open_FX(fileOp->handle->name, fileOp->value, fileOp->handle)) {
            found = 1;
            if (((((unsigned int)fileOp->op.id) >> 20) & 0xF) == FOPTYPE_exist) {
                FILEDEV_close(fileOp->handle->info);
            } else {
                fileOp->handle->length = FILEDEV_getsize(fileOp->handle->info);
                fileOp->handle->DVDstartsector = FILEDEV_getstartsector(fileOp->handle->info);
            }
        }
        if (!found && (mode & 6)) {
            for (n = gFileDevice_DFA8.bigfilelist; n != 0 && !found; n = n->next) {
                if ((mode & 4) && strcmp(n->handle->name, path)) continue;
                if (BIG_locateentryz_FX(((int)n->header), file, 0, &x, &off)) {
                    found = 1;
                    fileOp->handle->info = (int)n;
                    fileOp->handle->length = off;
                    fileOp->handle->bigoffset = x;
                }
            }
        }
        if (((((unsigned int)fileOp->op.id) >> 20) & 0xF) == FOPTYPE_exist) {
            freehandle_FX(fileOp->handle);
            fileOp->value = found;
        }
        iFILESYS_CommandCompleteCallback(found);
        break;
    case FOPTYPE_close:
        fileOp->error = 1;
        hd = fileOp->handle;
        if (hd != 0) {
            if (hd->bigoffset == 0) {
                fileOp->error = FILEDEV_close(hd->info);
            } else {
                fileOp->error = 0;
            }
            freehandle_FX(fileOp->handle);
            fileOp->handle = 0;
        }
        iFILESYS_CommandCompleteCallback(fileOp->error == 0);
        break;
    case FOPTYPE_read:
        if (fileOp->amount > 0) {
            if (fileOp->handle->bigoffset != 0) {
                FILEDEV_readreq(((struct HANDLE_def*)((struct FILEBIG_def *)fileOp->handle->info)->handle)->info,
                                ((int)fileOp->data), fileOp->handle->bigoffset + fileOp->value, fileOp->amount);
            } else {
                FILEDEV_readreq(fileOp->handle->info, ((int)fileOp->data), fileOp->value, fileOp->amount);
            }
        } else {
            iFILESYS_CommandCompleteCallback(1);
        }
        break;
    case FOPTYPE_write:
        FILEDEV_write(fileOp->handle->info, ((int)fileOp->data), fileOp->value, fileOp->amount);
        break;
    case FOPTYPE_size:
        fileOp->value = fileOp->handle->length;
        iFILESYS_CommandCompleteCallback(1);
        break;
    case FOPTYPE_null:
    case FOPTYPE_addbig:
    case FOPTYPE_delbig:
        iFILESYS_CommandCompleteCallback(fileOp->error == 0);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", iFILESYS_CommandCompleteCallback);
#ifdef SKIP_ASM
struct G_IFS { char pad[0x10]; volatile int busy; char pad2[0x10]; struct FILEOPERATION_def *cur; };
extern void iFILESYS_ExecCommand_IFS(int) __asm__("iFILESYS_ExecCommand");

extern struct G_IFS gFileDevice_IFS __asm__("gFileDevice");
/**
 * Finishes the current file-system command: sets its status, runs its callback and starts the next one.
 *
 * The status is -1 for an aborted command, otherwise 1 on success and -2 on failure; the command's callback gets
 * (handle, status, user data). The nesting count is raised around the callback, and the queue is restarted
 * with iFILESYS_ExecCommand(0) once it drops back to 0. With no current command it returns early and leaves
 * the count raised.
 *
 * @param ok  nonzero if the command succeeded
 */
void iFILESYS_CommandCompleteCallback(int ok) {
    struct FILEOPERATION_def *fileOp;
    gFileDevice_IFS.busy++;
    fileOp = gFileDevice_IFS.cur;
    if (fileOp == 0) {
        return;
    }
    if (fileOp->cancelled != 0) {
        fileOp->status = -1;
    } else {
        fileOp->status = ok ? 1 : -2;
    }
    gFileDevice_IFS.cur = 0;
    if (fileOp->callback != 0) {
        fileOp->callback(fileOp->op.id, fileOp->status, ((int)fileOp->userdata));
    }
    gFileDevice_IFS.busy--;
    if (gFileDevice_IFS.busy == 0) {
        iFILESYS_ExecCommand_IFS(0);
    }
}
#endif

/**
 * Does nothing. No callers.
 */
void func_003DE4C8(void) {
}

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_bypassqueuefileinfo);
#ifdef SKIP_ASM
extern int FILEDEV_open_E4D0(char *, int, int *) __asm__("FILEDEV_open");
extern int BIG_locateentryz_E4D0(int, char *, int, int *, int *) __asm__("BIG_locateentryz");
/**
 * Looks a file up immediately, without going through the command queue, and reports its size.
 *
 * Uses the same name rules as the queued open: a plain name tries a device file only (and also the BIG
 * archives when bit 0 of @p flags is set), "|name" searches every mounted archive, and "archive|name" only
 * the archive with that name. A device file is opened, sized and closed again.
 *
 * @param name   file name, optionally with an archive prefix
 * @param flags  open flags; bit 0 also searches the archives for a plain name
 * @param out    receives the file's size, or 0 when it is not found
 * @return 1 if the file was found, otherwise 0
 */
int FILESYS_bypassqueuefileinfo(char *name, int flags, int *out) {
    char path[256];
    char file[256];
    int handle;
    int x;
    int off;
    int found = 0;
    int mode;
    struct FILEBIG_def *n;

    *out = 0;
    file[0] = 0;
    if (strchr(name, '|')) {
        if (*name == '|') {
            mode = 2;
        } else {
            int len = strchr(name, '|') - name;
            mode = 4;
            strncpy(path, name, len);
            path[len] = 0;
        }
        strcpy(file, strchr(name, '|') + 1);
    } else {
        mode = 1;
        if (flags & 1) {
            mode = 3;
            strcpy(file, name);
        }
    }
    if ((mode & 1) && FILEDEV_open_E4D0(name, flags, &handle)) {
        found = 1;
        *out = FILEDEV_getsize(handle);
        FILEDEV_close(handle);
    }
    if (!found && (mode & 6)) {
        for (n = (struct FILEBIG_def*)gFileDevice.bigfilelist; n != 0 && !found; n = n->next) {
            if ((mode & 4) && strcmp(n->handle->name, path)) continue;
            if (BIG_locateentryz_E4D0(((int)n->header), file, 0, &x, &off)) {
                found = 1;
                *out = off;
            }
        }
    }
    return found;
}
#endif

/**
 * Does nothing: the file operation error report, empty in this build. The op creators call it after setting an error.
 */
void iFILE_perror(void) {
}

//100%
INCLUDE_ASM("ealib/realfile/filesys", reserveop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Takes a free file operation (gFileDevice +0x28, 0x30 bytes each) under the mutex: marks it in use and stamps its index
 * and a new 20-bit id (opcount, wrapping to 1). Spins forever when none is free.
 *
 * @return the operation
 */
struct FILEOPERATION_def *reserveop(void) {
    int i = 0;
    int nextId;
    MUTEX_lock(gFileDevice.mutex);
    for (; i < gFileDevice.maxfileops; i++) {
        if (((struct sFsCmdId*)&gFileDevice.oplist[i].op)->type == 0) {
            ((struct sFsCmdId*)&gFileDevice.oplist[i].op)->type = 1;
            ((struct sFsCmdId*)&gFileDevice.oplist[i].op)->idx = i;
            nextId = opcount;
            ((struct sFsCmdId*)&gFileDevice.oplist[i].op)->id = nextId;
            opcount = nextId + 1;
            if (nextId + 1 > 0xFFFFF) {
                opcount = 1;
            }
            break;
        }
    }
    MUTEX_unlock(gFileDevice.mutex);
    if (i == gFileDevice.maxfileops) {
        while (1) {
        }
    }
    return &gFileDevice.oplist[i];
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", freeop);
#ifdef SKIP_ASM
extern void MEM_fill(int, int, int);

/**
 * Releases a file operation slot.
 *
 * Clears its 0x30 bytes with MEM_fill while holding the file-system mutex.
 *
 * @param fop  the operation
 */
void freeop(int fop) {
    MUTEX_lock(gFileDevice.mutex);
    MEM_fill(fop, 0, 0x30);
    MUTEX_unlock(gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", reservehandle);
#ifdef SKIP_ASM
/**
 * Takes a free file handle slot (gFileDevice.handlelist, maxopen entries) under the mutex: a free slot has info 0, a
 * taken one gets 1 until the open fills it. Spins forever when none is free.
 *
 * @return the handle slot
 */
struct HANDLE_def *reservehandle(void) {
    int i;
    MUTEX_lock(((char*)&gFileDevice.mutex[0]));
    for (i = 0; i < gFileDevice.maxopen; i++) {
        if (gFileDevice.handlelist[i].info == 0) {
            gFileDevice.handlelist[i].info = 1;
            break;
        }
    }
    MUTEX_unlock(((char*)&gFileDevice.mutex[0]));
    if (i == gFileDevice.maxopen) {
        for (;;) {
        }
    }
    return &gFileDevice.handlelist[i];
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", freehandle);
#ifdef SKIP_ASM
/**
 * Releases a file handle slot.
 *
 * Clears its 0x110 bytes with MEM_fill while holding the file-system mutex.
 *
 * @param handle  the handle
 */
void freehandle(int handle) {
    MUTEX_lock(gFileDevice.mutex);
    MEM_fill(handle, 0, 272);
    MUTEX_unlock(gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setmemcallbacks);
#ifdef SKIP_ASM
extern int gFileSysOpts_E910[4] __asm__("gFileSysOpts");
/**
 * Sets the file system's allocate and free callbacks (gFileSysOpts +0x4 and +0x8).
 *
 * @param mallocFn  the allocate function
 * @param freeFn  the free function
 */
void FILESYS_setmemcallbacks(int mallocFn, int freeFn) {
    gFileSysOpts_E910[1] = mallocFn;
    gFileSysOpts_E910[2] = freeFn;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_getopts);
#ifdef SKIP_ASM
/* gFileSysOpts (FILESYSOPTS's names at these offsets) and the live CD settings FILESYS_cdSettings (CDVD_initFileSystem's
   CdCfg_4040 names, names ours). */
struct A_E928 { int size, malloc, free, cdMediaMode, cdNameLen, useDisc, cdRoot, REAL_filedevice; };
struct B_E928 { int root, namelen, mmode, useDisc; };
extern struct B_E928 FILESYS_cdSettings_E928 __asm__("FILESYS_cdSettings");
extern int REAL_filedevice_E928[] __asm__("REAL_filedevice");
extern void MEM_clear_E928(void *, int) __asm__("MEM_clear");

extern struct A_E928 gFileSysOpts_E928 __asm__("gFileSysOpts");
/**
 * Copies the file system's options (gFileSysOpts) to the caller's record, whose first word is its size; a record of 37
 * bytes or more is cleared first. Refreshes the copied fields from the live settings first.
 *
 * @param opts  the options record (size first)
 * @return 1
 */
int FILESYS_getopts(int *opts) {
    int n = *opts;
    if (n >= 37) {
        MEM_clear_E928(opts, n);
    }
    gFileSysOpts_E928.cdRoot = FILESYS_cdSettings_E928.root;
    gFileSysOpts_E928.cdNameLen = FILESYS_cdSettings_E928.namelen;
    gFileSysOpts_E928.useDisc = FILESYS_cdSettings_E928.useDisc != 0;
    gFileSysOpts_E928.REAL_filedevice = REAL_filedevice_E928[0];
    MEM_copy(opts, &gFileSysOpts_E928, n);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setopts);
#ifdef SKIP_ASM
/* The live CD settings (CDVD_initFileSystem's CdCfg_4040 names, names ours). */
struct B_E9B8 { int root, namelen, mmode, useDisc; };
extern struct B_E9B8 FILESYS_cdSettings_E9B8 __asm__("FILESYS_cdSettings");
extern int REAL_filedevice_E9B8[] __asm__("REAL_filedevice");
extern void MEM_clear_E9B8(void *, int) __asm__("MEM_clear");

/**
 * Takes the file system's options from the caller's record (size first; a short record clears the 36-byte options
 * first) and applies them to the live settings (FILESYS_cdSettings, REAL_filedevice).
 *
 * @param opts  the options record (size first)
 * @return 1
 */
int FILESYS_setopts(int *opts) {
    if (*opts < 36) {
        MEM_clear_E9B8(&gFileSysOpts, 36);
    }
    MEM_copy(&gFileSysOpts, opts, *opts);
    FILESYS_cdSettings_E9B8.root = ((int)gFileSysOpts.cdRoot);
    FILESYS_cdSettings_E9B8.namelen = gFileSysOpts.cdNameLen;
    FILESYS_cdSettings_E9B8.mmode = gFileSysOpts.cdMediaMode;
    FILESYS_cdSettings_E9B8.useDisc = gFileSysOpts.useDisc;
    REAL_filedevice_E9B8[0] = ((int)gFileSysOpts.REAL_filedevice);
    return 1;
}
#endif
