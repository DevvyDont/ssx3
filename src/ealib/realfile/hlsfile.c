#include "common.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "sce/sifdev.h"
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
extern int FILESYS_open_EBF0(int, int, int, int) __asm__("FILESYS_open");
int FILESYS_opensync(int name, int mode, int priority, int *outHandle);
extern void FILESYS_read_EC60(void) __asm__("FILESYS_read");
extern int syncblockio_EC60(int, int, int, int, int, void (*)(void)) __asm__("syncblockio");
int FILESYS_readsync(int filehandle, int offset, int buffer, int bytes, int priority);
int FILESYS_closesync(int filehandle, int priority);
int FILESYS_size_ECF8(int, int, int) __asm__("FILESYS_size");
int FILESYS_sizesync(int file, int priority);
int FILESYS_exists_EE18(int, int, int) __asm__("FILESYS_exists");
int FILESYS_existssync(int name, int priority);
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_exists);
#ifdef SKIP_ASM
/**
 * Returns whether a file exists: FILESYS_existssync at the synchronous priority (sync_priority). Declared void; the result is
 * left in the return register.
 *
 * @param fileName  the path
 */
void FILE_exists(int fileName) {
    FILESYS_existssync(fileName, sync_priority[0]);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", filesizeatom);
#ifdef SKIP_ASM
/**
 * File-size step for FILESYS_atomic: opens the file named in the argument block, reads its size and closes it.
 *
 * @param priority  the priority (the size and close run one below it)
 * @param namePtr  the argument block; word 0 is the path
 * @return the size, 0 when the file does not open
 */
int filesizeatom(int priority, int *namePtr) {
    int file;
    int size;
    if (FILESYS_opensync(*namePtr, 1, priority, &file) != 0) {
        priority = priority - 1;
        size = FILESYS_sizesync(file, priority);
        FILESYS_closesync(file, priority);
        return size;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_size);
#ifdef SKIP_ASM
void FILESYS_atomic_1798(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void filesizeatom_1798(void) __asm__("filesizeatom");

/**
 * Returns a file's size through FILESYS_atomic (filesizeatom, sync priority), with 1 in the argument block's fourth
 * word. Declared void; the result is left in the return register.
 *
 * @param fileName  the path
 */
void FILE_size(int fileName) {
    int buf[8];

    buf[0] = fileName;
    buf[3] = 1;
    FILESYS_atomic_1798(filesizeatom_1798, 0, sync_priority[0], buf);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_sizez);
#ifdef SKIP_ASM
void FILESYS_atomic_17D8(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void filesizeatom_17D8(void) __asm__("filesizeatom");

/**
 * Returns a file's size through FILESYS_atomic (filesizeatom, sync priority), with 0 in the argument block's fourth
 * word. Declared void; the result is left in the return register.
 *
 * @param fileName  the path
 */
void FILE_sizez(int fileName) {
    int buf[8];

    buf[0] = fileName;
    buf[3] = 0;
    FILESYS_atomic_17D8(filesizeatom_17D8, 0, sync_priority[0], buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfileatom);
#ifdef SKIP_ASM
/**
 * Whole-file load step for FILESYS_atomic: opens the file, allocates its size through the allocate callback
 * (D_00450C14, with the flags in word 4), reads it and closes it; returns the buffer, or 0.
 *
 * @param priority  the priority (the rest runs one below it)
 * @param loadArgs  the argument block: path, then flags at word 4
 * @return the loaded data, or 0
 */
int loadfileatom(int priority, int *loadArgs) {
    int fileHandle;
    int fileSize, buffer;
    if (FILESYS_opensync(loadArgs[0], 1, priority, &fileHandle)) {
        int subPriority = priority - 1;
        fileSize = FILESYS_sizesync(fileHandle, subPriority);
        buffer = ((int (*)(int, int, int))gFileSysOpts.malloc)(loadArgs[0], fileSize, loadArgs[4]);
        if (buffer) {
            FILESYS_readsync(fileHandle, 0, buffer, fileSize, subPriority);
            FILESYS_closesync(fileHandle, subPriority);
            return buffer;
        }
        FILESYS_closesync(fileHandle, subPriority);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_load);
#ifdef SKIP_ASM
void *FILESYS_atomic_1900(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void loadfileatom_18C8(void) __asm__("loadfileatom");

/**
 * Loads a whole file into newly allocated memory, synchronously.
 *
 * Runs loadfileatom through FILESYS_atomic() at sync_priority: it opens the file, allocates its size through
 * the file-system allocator hook (with @p flags as the allocation flags) and reads it. FILE_loadz() differs only
 * in the 0 it stores in the argument block's fourth word, which loadfileatom does not read.
 *
 * @param name  file name
 * @param flags  allocation flags for the buffer
 * @return FILESYS_atomic's result: the buffer, or 0
 */
void *FILE_load(int name, int flags) {
    int buf[8];

    buf[0] = name;
    buf[3] = 1;
    buf[4] = flags;
    return FILESYS_atomic_1900(loadfileatom_18C8, 0, sync_priority[0], buf);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadz);
#ifdef SKIP_ASM
void *FILESYS_atomic_1908(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void loadfileatom_1908(void) __asm__("loadfileatom");

/**
 * Loads a whole file into newly allocated memory, synchronously; the variant of FILE_load().
 *
 * Same call as FILE_load() (loadfileatom through FILESYS_atomic() at sync_priority) except that the argument
 * block's fourth word is 0 instead of 1.
 *
 * @param name  file name
 * @param flags  allocation flags for the buffer
 * @return FILESYS_atomic's result: the buffer, or 0
 */
void *FILE_loadz(int name, int flags) {
    int buf[8];

    buf[0] = name;
    buf[3] = 0;
    buf[4] = flags;
    return FILESYS_atomic_1908(loadfileatom_1908, 0, sync_priority[0], buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfilesizeatom);
#ifdef SKIP_ASM
/**
 * Whole-file load step for FILESYS_atomic that also reports the size: like loadfileatom, storing the size in word 2 of
 * the argument block.
 *
 * @param priority  the priority
 * @param loadArgs  the argument block: path, size out at word 2, flags at word 4
 * @return the loaded data, or 0
 */
int loadfilesizeatom(int priority, int *loadArgs) {
    int fileHandle;
    int fileSize, buffer;
    if (FILESYS_opensync(loadArgs[0], 1, priority, &fileHandle)) {
        int subPriority = priority - 1;
        fileSize = FILESYS_sizesync(fileHandle, subPriority);
        buffer = ((int (*)(int, int, int))gFileSysOpts.malloc)(loadArgs[0], fileSize, loadArgs[4]);
        if (buffer) {
            FILESYS_readsync(fileHandle, 0, buffer, fileSize, subPriority);
            FILESYS_closesync(fileHandle, subPriority);
            loadArgs[2] = fileSize;
            return buffer;
        }
        FILESYS_closesync(fileHandle, subPriority);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadsize);
#ifdef SKIP_ASM
extern int FILESYS_atomic_1A10(void (*)(void), int, int, void*) __asm__("FILESYS_atomic");
extern void loadfilesizeatom_1948(void) __asm__("loadfilesizeatom");

/**
 * Loads a whole file into allocated memory and reports its size: runs loadfilesizeatom through FILESYS_atomic at the sync
 * priority with a FILEREQUEST (abortflag 1, the allocation flags; the size comes back in parm).
 *
 * @param fileName  the path
 * @param sizeOut  receives the size, or 0
 * @param memFlags  the allocation flags
 * @return the data, or 0
 */
int FILE_loadsize(const char *fileName, int *sizeOut, int memFlags) {
    FILEREQUEST loadArgs;
    int data;

    loadArgs.name = fileName;
    loadArgs.abortflag = 1;
    loadArgs.flags = memFlags;
    data = FILESYS_atomic_1A10(loadfilesizeatom_1948, 0, sync_priority[0], &loadArgs);
    if (sizeOut != 0) {
        *sizeOut = loadArgs.parm;
    }
    return data;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadsizez);
#ifdef SKIP_ASM
extern int FILESYS_atomic_1ACC(void (*)(void), int, int, void*) __asm__("FILESYS_atomic");

/**
 * Loads a whole file into newly allocated memory, synchronously, and reports its size.
 *
 * Runs loadfilesizeatom through FILESYS_atomic() at sync_priority with a FILEREQUEST (abortflag 0); it works like
 * FILE_load's loader but also stores the file size in the request's parm.
 *
 * @param name  file name
 * @param size  if not 0, receives the file size
 * @param flags  allocation flags for the buffer
 * @return the loaded buffer, or 0 on failure
 */
int FILE_loadsizez(int name, int *size, int flags) {
    FILEREQUEST req;
    int buffer;

    req.name = (const char *)name;
    req.abortflag = 0;
    req.flags = flags;
    buffer = FILESYS_atomic_1ACC(loadfilesizeatom_1948, 0, sync_priority[0], &req);
    if (size != 0) {
        *size = req.parm;
    }
    return buffer;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfileatatom);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
typedef struct { int h; int s; int n; } B_1AD0;

// The unit later declares loadfileatatom as a data array; define this one under a local name.
int loadfileatatom_impl(int a, B_1AD0 *b) __asm__("loadfileatatom");
/**
 * Load-at step for FILESYS_atomic: opens the file and reads up to the block's maximum (any size when 0 or less) into
 * its address; returns the bytes read, 0 when the file does not open.
 *
 * @param priority  the priority
 * @param loadReq  the argument block {path, address, maximum}
 * @return the bytes read
 */
int loadfileatatom_impl(int priority, B_1AD0 *loadReq) {
    int file;
    int n = loadReq->n;
    if (n <= 0) n = 0x7FFFFFFF;
    if (FILESYS_opensync(loadReq->h, 1, priority, &file)) {
        n = FILESYS_readsync(file, 0, loadReq->s, n, priority - 1);
        FILESYS_closesync(file, priority - 1);
        return n;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadat);
#ifdef SKIP_ASM
extern void FILESYS_atomic(int *, int, int, void *);
extern int loadfileatatom[];

/**
 * Loads a file into memory at a given address, synchronously.
 *
 * Runs loadfileatatom through FILESYS_atomic at sync_priority with the block {name, address, maxsize, 1, 0}; the
 * 1 is what distinguishes it from FILE_loadatz.
 *
 * @param name  the file name
 * @param address  where to load it
 * @param maxsize  the maximum number of bytes
 */
void FILE_loadat(int name, int address, int maxsize) {
    int req[5];
    req[0] = name;
    req[1] = address;
    req[2] = maxsize;
    req[3] = 1;
    req[4] = 0;
    FILESYS_atomic(loadfileatatom, 0, sync_priority[0], req);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadatz);
#ifdef SKIP_ASM
typedef struct { int a; int b; int c; int d; int e; int pad[3]; } S_1BB8;
extern void f_1BB8_cb(void) __asm__("loadfileatatom");
extern int FILESYS_atomic_1BB8(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");

/**
 * Loads a file into memory at a given address, synchronously (the "z" variant).
 *
 * Runs loadfileatatom through FILESYS_atomic at sync_priority with the block {name, address, maxsize, 0, 0}.
 *
 * @param name  the file name
 * @param address  where to load it
 * @param maxsize  the maximum number of bytes
 * @return FILESYS_atomic's result (loadfileatatom's)
 */
int FILE_loadatz(int name, int address, int maxsize) {
    S_1BB8 req;
    req.a = name;
    req.b = address;
    req.c = maxsize;
    req.d = 0;
    req.e = 0;
    return FILESYS_atomic_1BB8(f_1BB8_cb, 0, sync_priority[0], &req);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", scatterloadatom);
#ifdef SKIP_ASM
extern void *FILE_loadz_1C00(const char *, int) __asm__("FILE_loadz");

/**
 * Batch load step for FILESYS_atomic: loads each name of the batch with FILE_loadz (the batch's flags) into its
 * buffer slot; returns 1 when all loaded. The first argument (the priority) is not used.
 *
 * @param priority  the priority (unused)
 * @param batch  {count, names, buffers, flags}
 * @return 1 when every file loaded, else 0
 */
int scatterloadatom(void *priority, SCATTERREQUEST* batch) {
    int index;
    int allOk;

    index = 0;
    allOk = 1;
    if ((batch->num) > 0) {
        do {
            batch->buffers[index] = FILE_loadz_1C00(batch->names[index], batch->flags);
            allOk = (batch->buffers[index] == 0) ? 0 : allOk;
            index++;
        } while (index < (batch->num));
    }
    return allOk;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_scatterload);
#ifdef SKIP_ASM
extern void cb_1C98(void) __asm__("scatterloadatom");
extern int FILESYS_atomic_1C98(void (*)(void), int, int, SCATTERREQUEST *) __asm__("FILESYS_atomic");

/**
 * Loads several files into allocated memory in one FILESYS_atomic run (scatterloadatom) with a SCATTERREQUEST whose
 * abortflag is 1; returns 1 when all loaded, 0 for a count of 0 or less.
 *
 * @param fileCount  the number of files
 * @param names  the names
 * @param buffers  receives the buffers
 * @param memFlags  the allocation flags
 * @return 1 on success, else 0
 */
int FILE_scatterload(int fileCount, const char **names, void **buffers, int memFlags) {
    SCATTERREQUEST req;

    if (fileCount <= 0) return 0;
    {
        req.num = fileCount;
        req.names = names;
        req.buffers = buffers;
        req.flags = memFlags;
        req.abortflag = 1;
        return FILESYS_atomic_1C98(cb_1C98, 0, sync_priority[0], &req) == 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_scatterloadz);
#ifdef SKIP_ASM
extern void cb_1D00(void) __asm__("scatterloadatom");
extern int FILESYS_atomic_1D00(void (*)(void), int, int, SCATTERREQUEST *) __asm__("FILESYS_atomic");

/**
 * Loads several files in one FILESYS_atomic run (scatterloadatom), abortflag 0; otherwise as FILE_scatterload. The
 * batch step ignores abortflag, so both behave the same.
 *
 * @param fileCount  the number of files
 * @param names  the names
 * @param buffers  receives the buffers
 * @param memFlags  the allocation flags
 * @return 1 on success, else 0
 */
int FILE_scatterloadz(int fileCount, const char **names, void **buffers, int memFlags) {
    SCATTERREQUEST req;

    if (fileCount <= 0) return 0;
    {
        req.num = fileCount;
        req.names = names;
        req.buffers = buffers;
        req.flags = memFlags;
        req.abortflag = 0;
        return FILESYS_atomic_1D00(cb_1D00, 0, sync_priority[0], &req) == 1;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadbigheaderatom);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* gFileSysOpts: the file system's settings (0x24 bytes: FILESYS_getopts hands out a copy, FILESYS_setopts takes one).
   Field names are their offsets; f04 / f08 are also reached through their own splat symbols. */
/* built-in file table entry (f20) */



/**
 * BIG header load step for FILESYS_atomic: reads the first 2704 bytes of an archive into allocated memory and, when the
 * header is larger (BIG_sizeofheader), reallocates and reads the rest; returns the header, or 0 when the file does not
 * open, the memory runs out or it is not a BIG file (BIG_typeofheader 0).
 *
 * @param priority  the priority
 * @param loadArgs  the argument block: path, flags at word 2
 * @return the header, or 0
 */
int loadbigheaderatom(int priority, int *loadArgs) {
    int fileHandle;
    if (FILESYS_opensync(loadArgs[0], 1, priority, &fileHandle)) {
        char *hdr = gFileSysOpts.malloc((char *)loadArgs[0], 2704, loadArgs[2]);
        if (hdr) {
            FILESYS_readsync(fileHandle, 0, (int)hdr, 2704, priority - 1);
            if (BIG_typeofheader(hdr) == 0) {
                gFileSysOpts.free(hdr);
                FILESYS_closesync(fileHandle, priority - 1);
                return 0;
            }
            {
                int size = BIG_sizeofheader(hdr);
                if (size > 2704) {
                    char *buf = gFileSysOpts.malloc((char *)loadArgs[0], size, loadArgs[2]);
                    if (buf == 0) {
                        gFileSysOpts.free(hdr);
                        FILESYS_closesync(fileHandle, priority - 1);
                        return 0;
                    }
                    MEM_copy(buf, hdr, 2704);
                    gFileSysOpts.free(hdr);
                    hdr = buf;
                    FILESYS_readsync(fileHandle, 2704, (int)(hdr + 0xA90), size - 2704, priority - 1);
                }
            }
            FILESYS_closesync(fileHandle, priority - 1);
            return (int)hdr;
        }
        FILESYS_closesync(fileHandle, priority - 1);
        return 0;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadbigheader);
#ifdef SKIP_ASM
void *FILESYS_atomic_1EC8(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void loadbigheaderatom_1EC8(void) __asm__("loadbigheaderatom");

/**
 * Loads a BIG archive's header through FILESYS_atomic (loadbigheaderatom, sync priority), fourth word 1.
 *
 * @param fileName  the archive path
 * @param memFlags  the allocation flags
 * @return FILESYS_atomic's result: the header, or 0
 */
void *FILE_loadbigheader(int fileName, int memFlags) {
    int buf[8];

    buf[0] = fileName;
    buf[2] = memFlags;
    buf[3] = 1;
    return FILESYS_atomic_1EC8(loadbigheaderatom_1EC8, 0, sync_priority[0], buf);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadbigheaderz);
#ifdef SKIP_ASM
void FILESYS_atomic_1F08(void (*)(void), int, int, void *) __asm__("FILESYS_atomic");
void loadbigheaderatom_1F08(void) __asm__("loadbigheaderatom");

/**
 * Loads a BIG archive's header through FILESYS_atomic (loadbigheaderatom, sync priority), fourth word 0. Declared void.
 *
 * @param fileName  the archive path
 * @param memFlags  the allocation flags
 */
void FILE_loadbigheaderz(int fileName, int memFlags) {
    int buf[8];

    buf[0] = fileName;
    buf[3] = 0;
    buf[2] = memFlags;
    FILESYS_atomic_1F08(loadbigheaderatom_1F08, 0, sync_priority[0], buf);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_save);
#ifdef SKIP_ASM
extern char *REAL_filedevice_1F48[] __asm__("REAL_filedevice");
extern int strncmp_1F48(char *, char *, int) __asm__("strncmp");
extern void strcat_1F48(char *, char *) __asm__("strcat");
extern void sceWrite_1F48(int, char *, int) __asm__("sceWrite");

/**
 * Writes @p len bytes to a host file (the host root REAL_filedevice is prefixed unless the name has it), in 4 KB writes,
 * ignoring write errors; returns 1 when the file opened.
 *
 * @param name  the file name
 * @param data  the data
 * @param len  the byte count
 * @return 1 when the file opened, else 0
 */
unsigned int FILE_save(char *name, char *data, int len) {
    char buf[256];
    int fd;
    buf[0] = 0;
    if (strncmp_1F48(name, REAL_filedevice_1F48[0], strlen(REAL_filedevice_1F48[0])) != 0) {
        strcpy(buf, REAL_filedevice_1F48[0]);
    }
    strcat_1F48(buf, name);
    fd = sceOpen(buf, 1538);
    if (fd >= 0) {
        do {
            if (len > 0x1000) {
                sceWrite_1F48(fd, data, 0x1000);
                len -= 0x1000;
                data += 0x1000;
            } else {
                sceWrite_1F48(fd, data, len);
                len = 0;
            }
        } while (len > 0);
        sceClose(fd);
    }
    return (unsigned int)~fd >> 31;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_savez);
#ifdef SKIP_ASM
extern char *REAL_filedevice_2030[] __asm__("REAL_filedevice");
extern int strncmp_2030(char *, char *, int) __asm__("strncmp");
extern void strcat_2030(char *, char *) __asm__("strcat");
extern int sceClose_2030(int) __asm__("sceClose");
extern int sceWrite_2030(int, char *, int) __asm__("sceWrite");

/**
 * Writes @p len bytes to a host file like FILE_save, but returns 0 as soon as a write or the close fails.
 *
 * @param name  the file name
 * @param data  the data
 * @param len  the byte count
 * @return 1 on success, else 0
 */
unsigned int FILE_savez(char *name, char *data, int len) {
    char buf[256];
    int fd;
    buf[0] = 0;
    if (strncmp_2030(name, REAL_filedevice_2030[0], strlen(REAL_filedevice_2030[0])) != 0) {
        strcpy(buf, REAL_filedevice_2030[0]);
    }
    strcat_2030(buf, name);
    fd = sceOpen(buf, 1538);
    if (fd >= 0) {
        do {
            if (len > 0x1000) {
                if (sceWrite_2030(fd, data, 0x1000) < 0) {
                    return 0;
                }
                len -= 0x1000;
                data += 0x1000;
            } else {
                if (sceWrite_2030(fd, data, len) < 0) {
                    return 0;
                }
                len = 0;
            }
        } while (len > 0);
        if (sceClose_2030(fd) < 0) {
            return 0;
        }
    }
    return (unsigned int)~fd >> 31;
}
#endif
