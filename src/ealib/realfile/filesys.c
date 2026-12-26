#include "common.h"
#include "ealib/hlafile.h"
#include "ealib/hlsfile.h"
#include "ealib/file.h"
#include "ealib/filesys.h"
#include "ealib/lobbyapi.h"
#include "ealib/locale.h"
#include "ealib/threads.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_init);
#ifdef SKIP_ASM
extern char str_File_Sys[];

// Sets up the EA file system once: allocates its work memory and builds the command manager.
int FILESYS_init(int maxopenfiles, int maxdirfiles, int maxfileops) {
    void *workBuffer;
    if (gFileDevice.maxfileops == 0) {
        workBuffer = gFileSysOpts.malloc(str_File_Sys, FILESYS_overhead(maxopenfiles, maxdirfiles, maxfileops), 0x100);
        pFileDeviceMem = workBuffer;
        return FILESYS_initadr(maxopenfiles, maxdirfiles, maxfileops, workBuffer);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_initadr);
#ifdef SKIP_ASM
// Initialises the file system in caller-supplied memory; returns 0 when it was already initialised.
int FILESYS_initadr(int maxopenfiles, int maxdirfiles, int maxfileops, void *mem) {
    int discAvail;
    if (maxopenfiles == 0) maxopenfiles = 0x10;
    if (maxdirfiles == 0) maxdirfiles = 1000;
    if (maxfileops == 0) maxfileops = 0x20;
    if (gFileDevice.maxfileops == 0) {
        gFileDevice.minpriority = 0xFF;
        gFileDevice.maxfileops = maxfileops;
        gFileDevice.maxopen = maxopenfiles;
        MUTEX_create(&gFileDevice.mutex);
        gFileDevice.oplist = mem;
        MEM_fill(gFileDevice.oplist, 0, FILESYS_overhead(maxopenfiles, maxdirfiles, maxfileops));
        gFileDevice.handlelist = (HANDLE_def *)(gFileDevice.oplist + gFileDevice.maxfileops);
        if (FILESYS_cdSettings.mediamode != 0) {
            discAvail = CDVD_initFileSystem(maxdirfiles, gFileDevice.handlelist + gFileDevice.maxopen);
        } else {
            discAvail = 0;
        }
        FILEDEV_init(maxopenfiles, discAvail);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_overhead);
#ifdef SKIP_ASM
// Returns how many bytes of memory the file system needs for the given limits.
int FILESYS_overhead(int maxopenfiles, int maxdirfiles, int maxfileops) {
    int x = maxopenfiles ? maxopenfiles : 0x10;
    int y = maxdirfiles ? maxdirfiles : 1000;
    int z = maxfileops ? maxfileops : 0x20;
    int sz = FILESYS_cdSettings.namelen + 0xC;
    return z * sizeof(FILEOPERATION_def) + x * sizeof(HANDLE_def) + y * sz + 0x40;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_restore);
#ifdef SKIP_ASM
// Shuts the file system down: calls CDVD_shutdownFileSystem, frees and closes every added archive (FILESYS_closesync
// on its file), releases the mutex (MUTEX_destroy), clears the command manager's state and frees its memory block
// (pFileDeviceMem) through the free callback.
void FILESYS_restore(void) {
    FILEBIG_def *big;

    CDVD_shutdownFileSystem();
    for (big = gFileDevice.bigfilelist; big != 0; big = big->next) {
        gFileSysOpts.free(big->header);
        FILESYS_closesync(big->handle->info, 0);
    }
    MUTEX_destroy(&gFileDevice.mutex);
    MEM_clear(&gFileDevice, sizeof(gFileDevice));
    if (pFileDeviceMem != 0) {
        gFileSysOpts.free(pFileDeviceMem);
        pFileDeviceMem = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_opstatus);
#ifdef SKIP_ASM
/* A handle word has OP_def's layout (a union over its int id): it is valid while it is not 0 and its serial (bits
   0..19) still matches the id of the pool slot its index byte names. */
static __inline__ int FILESYS_validop(int ophandle) {
    int ok = 0;
    if (ophandle != 0) {
        unsigned int differ = (gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].op.id ^ ophandle) & 0xFFFFF;
        ok = differ == 0;
    }
    return ok;
}

// Returns the status of a file operation, or -3 when the handle is stale (its serial no longer matches the slot named
// by its index byte).
int FILESYS_opstatus(int ophandle) {
    if (FILESYS_validop(ophandle) == 0) return -3;
    // status is volatile (FILEOPERATION_def): retail keeps this load out of the b delay slot
    return gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].status;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_operror);
#ifdef SKIP_ASM
// Returns the error code of a file operation (no handle check).
int FILESYS_operror(int ophandle) {
    return gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].error;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_opuserdata);
#ifdef SKIP_ASM
// Returns the user data of a file operation (no handle check).
void *FILESYS_opuserdata(int ophandle) {
    return gFileDevice.oplist[((OP_def *)&ophandle)->sep.index].userdata;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_callbackop);
#ifdef SKIP_ASM
// Sets the completion callback of a pending file operation.
void FILESYS_callbackop(int ophandle, FILEOPCALLBACK callback) {
    FILEOPERATION_def *fop = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    fop->callback = callback;
    if (fop->status != 0) {
        callback(ophandle, fop->status, fop->userdata);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_priorityop);
#ifdef SKIP_ASM
// Changes a pending file operation's priority and moves it to its place in the priority-ordered queue.
void FILESYS_priorityop(int ophandle, int priority) {
    FILEOPERATION_def *fop;
    FILEOPERATION_def *listOp;
    FILEOPERATION_def *prev;
    int old;

    fop = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    if (FILESYS_validop(ophandle) == 0) return;
    MUTEX_lock(&gFileDevice.mutex);
    old = fop->priority;
    fop->priority = priority;
    if (gFileDevice.numopsqueued >= 2 && fop != gFileDevice.exec && fop->status == 0 && old != priority) {
        prev = 0;
        for (listOp = gFileDevice.opqhead; listOp != 0 && listOp != fop; listOp = listOp->next) prev = listOp;
        if (prev != 0) prev->next = fop->next;
        else gFileDevice.opqhead = fop->next;
        prev = 0;
        for (fop->next = gFileDevice.opqhead; fop->next != 0 && !(fop->priority < fop->next->priority);
             fop->next = prev->next) {
            prev = fop->next;
        }
        if (prev != 0) prev->next = fop;
        else gFileDevice.opqhead = fop;
    }
    MUTEX_unlock(&gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_cancelop);
#ifdef SKIP_ASM
// Asks the file system to cancel a pending operation.
void FILESYS_cancelop(int ophandle) {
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
struct sFsCmdId {
    unsigned int id : 20;
    unsigned int type : 4;
    unsigned int idx : 8;           /* index in gFileDevice.oplist */
};
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_waitop);
#ifdef SKIP_ASM
/* A handle word has OP_def's layout (a union over its int id), so its pool index is read through OP_def::sep. */
static inline int hValid_D1D8(int h) {
    return h != 0
        && ((h & 0xFFFFF) == (((unsigned int)gFileDevice.oplist[((OP_def *)&h)->sep.index].op.id) & 0xFFFFF));
}

// Blocks until a file operation completes and returns its result.
int FILESYS_waitop(int ophandle) {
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
// Finishes a completed file operation: returns its result and releases its resources.
int FILESYS_completeop(int ophandle) {
    int ret = 0;
    FILEOPERATION_def *slot = &gFileDevice.oplist[((OP_def *)&ophandle)->sep.index];
    int sum;
    HANDLE_def *fileHandle;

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
            freehandle(slot->handle);
        }
        break;
    }
    }
    freeop(slot);
    return ret;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_exists);
#ifdef SKIP_ASM
// Queues a file-exists operation (type 8) for a path; returns its handle.
int FILESYS_exists(char *fileName, int priority, void *userData) {
    FILEOPERATION_def *fileOp = reserveop();
    fileOp->userdata = userData;
    fileOp->priority = priority;
    fileOp->op.sep.type = FOPTYPE_exist;
    fileOp->value = 1;
    fileOp->handle = reservehandle();
    if (fileOp->handle == 0) {
        fileOp->error = FERR_NoHandles;
        iFILE_perror(fileOp);
    }
    strncpy(fileOp->handle->name, fileName, 0x100);
    iFILESYS_ExecCommand(fileOp);
    return fileOp->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_open);
#ifdef SKIP_ASM

// Queues an asynchronous file open and returns the operation handle.
int FILESYS_open(const char *name, int modeflags, int priority, void *userdata) {
    FILEOPERATION_def* fop = reserveop();
    HANDLE_def *fileHandle;
    fop->userdata = userdata;
    fop->value = modeflags;
    fop->priority = priority;
    fop->op.sep.type = FOPTYPE_open;
    fileHandle = reservehandle();
    fop->handle = fileHandle;
    if (fileHandle == 0) {
        fop->error = FERR_NoHandles;
        iFILE_perror(fop);
    }
    strncpy(fop->handle->name, name, 0x100);
    iFILESYS_ExecCommand(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_close);
#ifdef SKIP_ASM
// Queues an asynchronous file close and returns the operation handle.
int FILESYS_close(int filehandle, int priority, void *userdata) {
    FILEOPERATION_def *fop;
    FILEBIG_def *n;

    fop = reserveop();
    n = gFileDevice.bigfilelist;
    fop->op.sep.type = FOPTYPE_close;
    fop->priority = priority;
    fop->userdata = userdata;
    fop->handle = (HANDLE_def *)filehandle;
    for (; n != 0; n = n->next) {
        if ((int)n->handle == filehandle) {
            fop->error = FERR_BigClose;
            iFILE_perror(fop);
            break;
        }
    }
    iFILESYS_ExecCommand(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_read);
#ifdef SKIP_ASM
// Queues an asynchronous read and returns the operation handle.
int FILESYS_read(int filehandle, int offset, void *buffer, int bytes, int priority, void *userdata) {
    FILEOPERATION_def *fop;
    int n;

    fop = reserveop();
    fop->userdata = userdata;
    fop->priority = priority;
    fop->op.sep.type = FOPTYPE_read;
    if (filehandle == 0) {
        fop->error = FERR_InvalidHandle;
        iFILE_perror(fop);
    }
    fop->handle = (HANDLE_def *)filehandle;
    n = fop->handle->length;
    fop->data = buffer;
    if (n < offset + bytes) bytes = n - offset;
    fop->value = offset;
    fop->amount = bytes;
    iFILESYS_ExecCommand(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_write);
#ifdef SKIP_ASM
// Queues a write operation (type 5) on an open file; returns its handle.
int FILESYS_write(int filehandle, int offset, void *buffer, int size, int priority, void *userData) {
    FILEOPERATION_def *cmd = reserveop();
    cmd->userdata = userData;
    cmd->op.sep.type = FOPTYPE_write;
    if (filehandle == 0) {
        cmd->error = FERR_InvalidHandle;
        iFILE_perror(cmd);
    }
    cmd->handle = (HANDLE_def *)filehandle;
    cmd->priority = priority;
    cmd->amount = size;
    cmd->value = offset;
    cmd->data = buffer;
    iFILESYS_ExecCommand(cmd);
    return cmd->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_size);
#ifdef SKIP_ASM
// Creates a size operation (type 6) for an open file; returns its handle.
int FILESYS_size(int filehandle, int priority, void *userData) {
    FILEOPERATION_def *fop;

    fop = reserveop();
    fop->userdata = userData;
    fop->priority = priority;
    fop->op.sep.type = FOPTYPE_size;
    if (filehandle != 0) {
        fop->value = ((HANDLE_def *)filehandle)->length;
        fop->status = 1;
    } else {
        fop->error = FERR_InvalidHandle;
        iFILE_perror(fop);
    }
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_null);
#ifdef SKIP_ASM
// Queues an operation of type 7 that carries no file and no data (a no-op that completes in queue order); returns its
// handle.
int FILESYS_null(int fileDevice, int priority, void *userData) {
    FILEOPERATION_def *fop = reserveop();
    fop->userdata = userData;
    fop->priority = priority;
    fop->op.sep.type = FOPTYPE_null;
    iFILESYS_ExecCommand(fop);
    return fop->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", iFILE_addbigreadcallback);
#ifdef SKIP_ASM

// Read callback of adding an archive: completes the read and checks the BIG header; reads the whole header when it is
// larger than the buffer, else links the archive (gFileDevice.bigfilelist) and runs the add operation.
void iFILE_addbigreadcallback(int opHandle, int opStatus, void *userdata) {
    FILEBIG_def *bigNode = userdata;
    int n, k;
    HANDLE_def *fileHd;
    FILESYSOPTS *fs;
    FILEOPERATION_def *fileCmd = &gFileDevice.oplist[((OP_def *)&opHandle)->sep.index];
    fileHd = fileCmd->handle;
    k = fileCmd->priority;
    bigNode->handle = fileHd;
    bigNode->fop->handle = fileHd;
    FILESYS_completeop(opHandle);
    if (BIG_typeofheader(bigNode->header) == 0) {
        gFileSysOpts.free(bigNode->header);
    }
    n = BIG_sizeofheader(bigNode->header);
    if (bigNode->headersize < n) {
        fs = &gFileSysOpts;
        fs->free(bigNode->header);
        bigNode->headersize = n;
        bigNode->header = fs->malloc("bigfile buf", n, bigNode->memflags);
        opHandle = FILESYS_read((int)bigNode->handle, 0, bigNode->header, n, k, bigNode);
        FILESYS_callbackop(opHandle, iFILE_addbigreadcallback);
    } else {
        bigNode->next = gFileDevice.bigfilelist;
        gFileDevice.bigfilelist = bigNode;
        iFILESYS_ExecCommand(bigNode->fop);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", iFILE_addbigopencallback);
#ifdef SKIP_ASM
// Open callback of adding an archive: on success reads the first 0x800 bytes into the record's header buffer (at the
// open operation's priority) with callback iFILE_addbigreadcallback; on failure sets error 4 on the add operation
// (fop) and runs it.
void iFILE_addbigopencallback(int opHandle, int opStatus, void *userdata) {
    FILEBIG_def *bigRec = userdata;
    int priority = gFileDevice.oplist[((OP_def *)&opHandle)->sep.index].priority;
    int fileHandle = FILESYS_completeop(opHandle);
    if (opStatus != 1) {
        bigRec->fop->error = FERR_BigOpen;
        iFILESYS_ExecCommand(bigRec->fop);
    } else {
        opHandle = FILESYS_read(fileHandle, 0, bigRec->header, 0x800, priority, bigRec);
        FILESYS_callbackop(opHandle, iFILE_addbigreadcallback);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_addbig);
#ifdef SKIP_ASM
// Queues adding a BIG archive (type 9); returns the operation handle.
int FILESYS_addbig(const char *name, int memFlags, int priority, void *userData) {
    FILEBIG_def *big = gFileDevice.bigfilelist;
    FILEOPERATION_def *fop = reserveop();

    fop->op.sep.type = FOPTYPE_addbig;
    fop->userdata = userData;
    fop->priority = priority;
    for (; big != 0; big = big->next) {
        if (strncmp(name, big->handle->name, 0x100) == 0) {
            fop->handle = big->handle;
            iFILESYS_ExecCommand(fop);
            return (int)fop;            // EA's slip: not its handle
        }
    }
    big = gFileSysOpts.malloc(name, sizeof(FILEBIG_def), memFlags);
    big->fop = fop;
    big->headersize = 0x800;
    big->memflags = memFlags;
    big->header = gFileSysOpts.malloc("bigfile buf", 0x800, memFlags);
    FILESYS_callbackop(FILESYS_open(name, 1, priority, big), iFILE_addbigopencallback);
    return fop->op.id;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", iFILE_delbigclosecallback);
#ifdef SKIP_ASM

// Close callback of removing an archive: completes the close and runs the remove operation (userData).
void iFILE_delbigclosecallback(int request, int status, void *userData) {
    FILESYS_completeop(request);
    iFILESYS_ExecCommand(userData);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_delbig);
#ifdef SKIP_ASM
// Queues removing a BIG archive (operation type 10); returns the operation handle.
int FILESYS_delbig(int bigHandle, int priority, void *userData) {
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
    if (((HANDLE_def *)bigHandle)->bigoffset != 0) {
        fileOp->error = FERR_DelBig;
    }
    for (i = 0; i < gFileDevice.maxopen; i++, openFile++) {
        // a file in an archive has the archive for its info
        if (openFile != 0 && openFile->bigoffset != 0
            && ((FILEBIG_def *)openFile->info)->handle == (HANDLE_def *)bigHandle) {
            fileOp->status = -2;
            fileOp->error = FERR_RemoveBig;
            break;
        }
    }
    while (big != 0 && big->handle != (HANDLE_def *)bigHandle) {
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
    FILESYS_callbackop(FILESYS_close(bigHandle, priority, fileOp), iFILE_delbigclosecallback);
    return fileOp->op.id;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_atomic);
#ifdef SKIP_ASM
// Runs a file-system callback with the command queue's priority limit set to a given priority.
int FILESYS_atomic(int (*func)(int, void *), int fileDevice, int priority, void *args) {
    int prevMinPriority;
    int result;

    prevMinPriority = gFileDevice.minpriority;
    gFileDevice.minpriority = priority;
    result = func(priority, args);
    gFileDevice.minpriority = prevMinPriority;
    iFILESYS_ExecCommand(0);
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setminpriority);
#ifdef SKIP_ASM
// Sets the file system's run limit and restarts the queue (iFILESYS_ExecCommand(0)).
void FILESYS_setminpriority(int priorityLimit) {
    gFileDevice.minpriority = priorityLimit;
    iFILESYS_ExecCommand(0);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setcurrentpath);
#ifdef SKIP_ASM
// Sets the file system's current path (currentdirectory) from path.
void FILESYS_setcurrentpath(char *path) {
    int n, len;
    n = strlen(REAL_filedevice);
    if (strncmp(path, str_I, 3) == 0) {
        if ((availablefilesystems & (kFILEDEV_DISC | kFILEDEV_HOST)) == kFILEDEV_HOST) return;
        currentfilesystem = kFILEDEV_DISC;
        path += 3;
    } else if (strncmp(path, REAL_filedevice, n) == 0) {
        if (!(availablefilesystems & kFILEDEV_HOST)) return;
        currentfilesystem = kFILEDEV_HOST;
        path += n;
    }
    strcpy(currentdirectory, path);
    if (currentdirectory[0xFF] == 0) {
        len = strlen(currentdirectory);
        if (len > 0 && currentdirectory[len - 1] != '/') {
            strcat(currentdirectory, "/");
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_getcurrentpath);
#ifdef SKIP_ASM
// Copies the file system's current path (currentdirectory, up to 0x100 bytes) to dst.
void FILESYS_getcurrentpath(char *dst) {
    strncpy(dst, currentdirectory, 0x100);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", iFILESYS_ExecCommand);
#ifdef SKIP_ASM
// Queues a file-system command and, when the device is idle, starts the next queued command.
void iFILESYS_ExecCommand(FILEOPERATION_def *fileOp) {
    char path[256];
    char file[256];
    int off;
    int x;
    FILEBIG_def *n;
    HANDLE_def *hd;
    int mode;
    int found;
    MUTEX_lock(&gFileDevice.mutex);
    if (fileOp != 0) {
        FILEOPERATION_def *prev = 0;
        fileOp->next = gFileDevice.opqhead;
        while (fileOp->next != 0 && !(fileOp->priority < fileOp->next->priority)) {
            prev = fileOp->next;
            fileOp->next = prev->next;
        }
        if (prev != 0) {
            prev->next = fileOp;
        } else {
            gFileDevice.opqhead = fileOp;
        }
        gFileDevice.numopsqueued++;
    }
    if (gFileDevice.exec != 0 || gFileDevice.waitlevel != 0) {
        MUTEX_unlock(&gFileDevice.mutex);
        return;
    }
    fileOp = gFileDevice.opqhead;
    if (fileOp != 0 && fileOp->priority <= gFileDevice.minpriority) {
        gFileDevice.opqhead = fileOp->next;
        gFileDevice.numopsqueued--;
    } else {
        fileOp = 0;
    }
    gFileDevice.exec = fileOp;
    MUTEX_unlock(&gFileDevice.mutex);
    if (fileOp == 0) return;
    if (fileOp->cancelled != 0) {
        iFILESYS_CommandCompleteCallback(0);
        return;
    }
    switch (((unsigned int)fileOp->op.id >> 20) & 0xF) {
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
        if ((mode & 1) && FILEDEV_open(fileOp->handle->name, fileOp->value, &fileOp->handle->info)) {
            found = 1;
            if ((((unsigned int)fileOp->op.id >> 20) & 0xF) == FOPTYPE_exist) {
                FILEDEV_close(fileOp->handle->info);
            } else {
                fileOp->handle->length = FILEDEV_getsize(fileOp->handle->info);
                fileOp->handle->DVDstartsector = FILEDEV_getstartsector(fileOp->handle->info);
            }
        }
        if (!found && (mode & 6)) {
            for (n = gFileDevice.bigfilelist; n != 0 && !found; n = n->next) {
                if ((mode & 4) && strcmp(n->handle->name, path)) continue;
                if (BIG_locateentryz(n->header, file, 0, &x, &off)) {
                    found = 1;
                    fileOp->handle->info = (int)n;
                    fileOp->handle->length = off;
                    fileOp->handle->bigoffset = x;
                }
            }
        }
        if ((((unsigned int)fileOp->op.id >> 20) & 0xF) == FOPTYPE_exist) {
            freehandle(fileOp->handle);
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
            freehandle(fileOp->handle);
            fileOp->handle = 0;
        }
        iFILESYS_CommandCompleteCallback(fileOp->error == 0);
        break;
    case FOPTYPE_read:
        if (fileOp->amount > 0) {
            if (fileOp->handle->bigoffset != 0) {
                FILEDEV_readreq(((FILEBIG_def *)fileOp->handle->info)->handle->info,
                                fileOp->data, fileOp->handle->bigoffset + fileOp->value, fileOp->amount);
            } else {
                FILEDEV_readreq(fileOp->handle->info, fileOp->data, fileOp->value, fileOp->amount);
            }
        } else {
            iFILESYS_CommandCompleteCallback(1);
        }
        break;
    case FOPTYPE_write:
        FILEDEV_write(fileOp->handle->info, fileOp->data, fileOp->value, fileOp->amount);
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
// Finishes the current file-system command: sets its status, runs its callback and starts the next one.
void iFILESYS_CommandCompleteCallback(int ok) {
    FILEOPERATION_def *fileOp;
    gFileDevice.waitlevel++;
    fileOp = gFileDevice.exec;
    if (fileOp == 0) {
        return;
    }
    if (fileOp->cancelled != 0) {
        fileOp->status = -1;
    } else {
        fileOp->status = ok ? 1 : -2;
    }
    gFileDevice.exec = 0;
    if (fileOp->callback != 0) {
        fileOp->callback(fileOp->op.id, fileOp->status, fileOp->userdata);
    }
    gFileDevice.waitlevel--;
    if (gFileDevice.waitlevel == 0) {
        iFILESYS_ExecCommand(0);
    }
}
#endif

// Does nothing. No callers.
void func_003DE4C8(void) {
}

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_bypassqueuefileinfo);
#ifdef SKIP_ASM
// Looks a file up immediately, without going through the command queue, and reports its size.
int FILESYS_bypassqueuefileinfo(char *name, int flags, int *out) {
    char path[256];
    char file[256];
    int handle;
    int x;
    int off;
    int found = 0;
    int mode;
    FILEBIG_def *n;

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
    if ((mode & 1) && FILEDEV_open(name, flags, &handle)) {
        found = 1;
        *out = FILEDEV_getsize(handle);
        FILEDEV_close(handle);
    }
    if (!found && (mode & 6)) {
        for (n = gFileDevice.bigfilelist; n != 0 && !found; n = n->next) {
            if ((mode & 4) && strcmp(n->handle->name, path)) continue;
            if (BIG_locateentryz(n->header, file, 0, &x, &off)) {
                found = 1;
                *out = off;
            }
        }
    }
    return found;
}
#endif

// Does nothing: the file operation error report, empty in this build.
void iFILE_perror(FILEOPERATION_def *fop) {
}

//100%
INCLUDE_ASM("ealib/realfile/filesys", reserveop);
#ifdef SKIP_ASM
// Takes a free file operation under the mutex: marks it in use and stamps its index and a new 20-bit id (opcount,
// wrapping to 1).
FILEOPERATION_def *reserveop(void) {
    int i = 0;
    int nextId;
    MUTEX_lock(&gFileDevice.mutex);
    for (; i < gFileDevice.maxfileops; i++) {
        if (gFileDevice.oplist[i].op.sep.type == 0) {
            gFileDevice.oplist[i].op.sep.type = 1;
            gFileDevice.oplist[i].op.sep.index = i;
            nextId = opcount;
            gFileDevice.oplist[i].op.sep.serial = nextId;
            opcount = nextId + 1;
            if (nextId + 1 > 0xFFFFF) {
                opcount = 1;
            }
            break;
        }
    }
    MUTEX_unlock(&gFileDevice.mutex);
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

// Releases a file operation slot.
void freeop(FILEOPERATION_def *fop) {
    MUTEX_lock(&gFileDevice.mutex);
    MEM_fill(fop, 0, sizeof(FILEOPERATION_def));
    MUTEX_unlock(&gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", reservehandle);
#ifdef SKIP_ASM
// Takes a free file handle slot (gFileDevice.handlelist, maxopen entries) under the mutex: a free slot has info 0, a
// taken one gets 1 until the open fills it.
HANDLE_def *reservehandle(void) {
    int i;
    MUTEX_lock(&gFileDevice.mutex);
    for (i = 0; i < gFileDevice.maxopen; i++) {
        if (gFileDevice.handlelist[i].info == 0) {
            gFileDevice.handlelist[i].info = 1;
            break;
        }
    }
    MUTEX_unlock(&gFileDevice.mutex);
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
// Releases a file handle slot.
void freehandle(HANDLE_def *handle) {
    MUTEX_lock(&gFileDevice.mutex);
    MEM_fill(handle, 0, sizeof(HANDLE_def));
    MUTEX_unlock(&gFileDevice.mutex);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setmemcallbacks);
#ifdef SKIP_ASM
// Sets the file system's allocate and free callbacks.
void FILESYS_setmemcallbacks(void *(*mallocFn)(const char *, int, int), int (*freeFn)(void *)) {
    gFileSysOpts.malloc = mallocFn;
    gFileSysOpts.free = freeFn;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_getopts);
#ifdef SKIP_ASM
// Copies the file system's options (gFileSysOpts) to the caller's record, whose first word is its size; a record of
// 37 bytes or more is cleared first.
int FILESYS_getopts(FILESYSOPTS *opts) {
    int n = opts->size;
    if (n >= 37) {
        MEM_clear(opts, n);
    }
    gFileSysOpts.cdRoot = FILESYS_cdSettings.root;
    gFileSysOpts.cdNameLen = FILESYS_cdSettings.namelen;
    gFileSysOpts.useDisc = FILESYS_cdSettings.usedisc != 0;
    gFileSysOpts.REAL_filedevice = REAL_filedevice;
    MEM_copy(opts, &gFileSysOpts, n);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filesys", FILESYS_setopts);
#ifdef SKIP_ASM
// Takes the file system's options from the caller's record (size first; a short record clears the 36-byte options
// first) and applies them to the live settings (FILESYS_cdSettings, REAL_filedevice).
int FILESYS_setopts(FILESYSOPTS *opts) {
    if (opts->size < (int)sizeof(gFileSysOpts)) {
        MEM_clear(&gFileSysOpts, sizeof(gFileSysOpts));
    }
    MEM_copy(&gFileSysOpts, opts, opts->size);
    FILESYS_cdSettings.root = gFileSysOpts.cdRoot;
    FILESYS_cdSettings.namelen = gFileSysOpts.cdNameLen;
    FILESYS_cdSettings.mediamode = gFileSysOpts.cdMediaMode;
    FILESYS_cdSettings.usedisc = gFileSysOpts.useDisc;
    REAL_filedevice = gFileSysOpts.REAL_filedevice;
    return 1;
}
#endif
