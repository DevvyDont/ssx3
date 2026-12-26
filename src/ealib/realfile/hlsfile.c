#include "common.h"
#include "ealib/filesys.h"
#include "ealib/hlsfile.h"
#include "ealib/threads.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "sce/sifdev.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_exists);
#ifdef SKIP_ASM
// Returns whether a file exists: FILESYS_existssync at the synchronous priority (sync_priority).
int FILE_exists(char *name) {
    return FILESYS_existssync(name, sync_priority);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", filesizeatom);
#ifdef SKIP_ASM
// File-size step for FILESYS_atomic: opens the file named in the argument block, reads its size and closes it.
int filesizeatom(int priority, void *args) {
    FILEREQUEST *req = args;
    int file;
    int size;
    if (FILESYS_opensync(req->name, 1, priority, &file) != 0) {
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
// Returns a file's size through FILESYS_atomic (filesizeatom, sync priority), with 1 in the argument block's fourth
// word.
int FILE_size(const char *name) {
    FILEREQUEST req;

    req.name = name;
    req.abortflag = 1;
    return FILESYS_atomic(filesizeatom, 0, sync_priority, &req);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_sizez);
#ifdef SKIP_ASM
// Returns a file's size through FILESYS_atomic (filesizeatom, sync priority), with 0 in the argument block's fourth
// word.
int FILE_sizez(const char *name) {
    FILEREQUEST req;

    req.name = name;
    req.abortflag = 0;
    return FILESYS_atomic(filesizeatom, 0, sync_priority, &req);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfileatom);
#ifdef SKIP_ASM
// Whole-file load step for FILESYS_atomic: opens the file, allocates its size through the allocate callback, reads it
// and closes it; returns the buffer, or 0.
int loadfileatom(int priority, void *args) {
    FILEREQUEST *req = args;
    int fileHandle;
    int fileSize;
    void *buffer;

    if (FILESYS_opensync(req->name, 1, priority, &fileHandle)) {
        int subPriority = priority - 1;
        fileSize = FILESYS_sizesync(fileHandle, subPriority);
        buffer = gFileSysOpts.malloc(req->name, fileSize, req->flags);
        if (buffer) {
            FILESYS_readsync(fileHandle, 0, buffer, fileSize, subPriority);
            FILESYS_closesync(fileHandle, subPriority);
            return (int)buffer;
        }
        FILESYS_closesync(fileHandle, subPriority);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_load);
#ifdef SKIP_ASM
// Loads a whole file into newly allocated memory, synchronously.
void * FILE_load(const char *name, int memFlags) {
    FILEREQUEST req;

    req.name = name;
    req.abortflag = 1;
    req.flags = memFlags;
    return (void *)FILESYS_atomic(loadfileatom, 0, sync_priority, &req);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadz);
#ifdef SKIP_ASM
// Loads a whole file into newly allocated memory, synchronously; the variant of FILE_load().
void * FILE_loadz(const char *name, int memFlags) {
    FILEREQUEST req;

    req.name = name;
    req.abortflag = 0;
    req.flags = memFlags;
    return (void *)FILESYS_atomic(loadfileatom, 0, sync_priority, &req);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfilesizeatom);
#ifdef SKIP_ASM
// Whole-file load step for FILESYS_atomic that also reports the size: like loadfileatom, storing the size in word 2
// of the argument block.
int loadfilesizeatom(int priority, void *args) {
    FILEREQUEST *req = args;
    int fileHandle;
    int fileSize;
    void *buffer;

    if (FILESYS_opensync(req->name, 1, priority, &fileHandle)) {
        int subPriority = priority - 1;
        fileSize = FILESYS_sizesync(fileHandle, subPriority);
        buffer = gFileSysOpts.malloc(req->name, fileSize, req->flags);
        if (buffer) {
            FILESYS_readsync(fileHandle, 0, buffer, fileSize, subPriority);
            FILESYS_closesync(fileHandle, subPriority);
            req->parm = fileSize;
            return (int)buffer;
        }
        FILESYS_closesync(fileHandle, subPriority);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadsize);
#ifdef SKIP_ASM
// Loads a whole file into allocated memory and reports its size: runs loadfilesizeatom through FILESYS_atomic at the
// sync priority with a FILEREQUEST (abortflag 1, the allocation flags; the size comes back in parm).
void *FILE_loadsize(const char *name, int *sizeOut, int memFlags) {
    FILEREQUEST req;
    void *data;

    req.name = name;
    req.abortflag = 1;
    req.flags = memFlags;
    data = (void *)FILESYS_atomic(loadfilesizeatom, 0, sync_priority, &req);
    if (sizeOut != 0) {
        *sizeOut = req.parm;
    }
    return data;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadsizez);
#ifdef SKIP_ASM
// Loads a whole file into newly allocated memory, synchronously, and reports its size.
void *FILE_loadsizez(const char *name, int *sizeOut, int memFlags) {
    FILEREQUEST req;
    void *data;

    req.name = name;
    req.abortflag = 0;
    req.flags = memFlags;
    data = (void *)FILESYS_atomic(loadfilesizeatom, 0, sync_priority, &req);
    if (sizeOut != 0) {
        *sizeOut = req.parm;
    }
    return data;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadfileatatom);
#ifdef SKIP_ASM
// Load-at step for FILESYS_atomic: opens the file and reads up to the block's maximum (any size when 0 or less) into
// its address; returns the bytes read, 0 when the file does not open.
int loadfileatatom(int priority, void *args) {
    FILEREQUEST *req = args;
    int file;
    int n = req->parm;
    if (n <= 0) n = 0x7FFFFFFF;
    if (FILESYS_opensync(req->name, 1, priority, &file)) {
        n = FILESYS_readsync(file, 0, req->location, n, priority - 1);
        FILESYS_closesync(file, priority - 1);
        return n;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadat);
#ifdef SKIP_ASM
// Loads a file into memory at a given address, synchronously.
int FILE_loadat(const char *name, void *address, int maxsize) {
    FILEREQUEST req;

    req.name = name;
    req.location = address;
    req.parm = maxsize;
    req.abortflag = 1;
    req.flags = 0;
    return FILESYS_atomic(loadfileatatom, 0, sync_priority, &req);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadatz);
#ifdef SKIP_ASM
// Loads a file into memory at a given address, synchronously (the "z" variant).
int FILE_loadatz(const char *name, void *address, int maxsize) {
    FILEREQUEST req;

    req.name = name;
    req.location = address;
    req.parm = maxsize;
    req.abortflag = 0;
    req.flags = 0;
    return FILESYS_atomic(loadfileatatom, 0, sync_priority, &req);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", scatterloadatom);
#ifdef SKIP_ASM
// Batch load step for FILESYS_atomic: loads each name of the batch with FILE_loadz (the batch's flags) into its
// buffer slot; returns 1 when all loaded.
int scatterloadatom(int priority, void *args) {
    SCATTERREQUEST *batch = args;
    int index;
    int allOk;

    index = 0;
    allOk = 1;
    if (batch->num > 0) {
        do {
            batch->buffers[index] = FILE_loadz(batch->names[index], batch->flags);
            allOk = (batch->buffers[index] == 0) ? 0 : allOk;
            index++;
        } while (index < batch->num);
    }
    return allOk;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_scatterload);
#ifdef SKIP_ASM
// Loads several files into allocated memory in one FILESYS_atomic run (scatterloadatom) with a SCATTERREQUEST whose
// abortflag is 1; returns 1 when all loaded, 0 for a count of 0 or less.
int FILE_scatterload(int fileCount, const char **names, void **buffers, int memFlags) {
    SCATTERREQUEST req;

    if (fileCount <= 0) return 0;
    {
        req.num = fileCount;
        req.names = names;
        req.buffers = buffers;
        req.flags = memFlags;
        req.abortflag = 1;
        return FILESYS_atomic(scatterloadatom, 0, sync_priority, &req) == 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_scatterloadz);
#ifdef SKIP_ASM
// Loads several files in one FILESYS_atomic run (scatterloadatom), abortflag 0; otherwise as FILE_scatterload.
int FILE_scatterloadz(int fileCount, const char **names, void **buffers, int memFlags) {
    SCATTERREQUEST req;

    if (fileCount <= 0) return 0;
    {
        req.num = fileCount;
        req.names = names;
        req.buffers = buffers;
        req.flags = memFlags;
        req.abortflag = 0;
        return FILESYS_atomic(scatterloadatom, 0, sync_priority, &req) == 1;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", loadbigheaderatom);
#ifdef SKIP_ASM
// BIG header load step for FILESYS_atomic: reads the first 2704 bytes of an archive into allocated memory and, when
// the header is larger (BIG_sizeofheader), reallocates and reads the rest; returns the header, or 0 when the file
// does not open, the memory runs out or it is not a BIG file (BIG_typeofheader 0).
int loadbigheaderatom(int priority, void *args) {
    FILEREQUEST *req = args;
    int fileHandle;
    if (FILESYS_opensync(req->name, 1, priority, &fileHandle)) {
        char *hdr = gFileSysOpts.malloc(req->name, 2704, req->parm);
        if (hdr) {
            FILESYS_readsync(fileHandle, 0, hdr, 2704, priority - 1);
            if (BIG_typeofheader(hdr) == 0) {
                gFileSysOpts.free(hdr);
                FILESYS_closesync(fileHandle, priority - 1);
                return 0;
            }
            {
                int size = BIG_sizeofheader(hdr);
                if (size > 2704) {
                    char *buf = gFileSysOpts.malloc(req->name, size, req->parm);
                    if (buf == 0) {
                        gFileSysOpts.free(hdr);
                        FILESYS_closesync(fileHandle, priority - 1);
                        return 0;
                    }
                    MEM_copy(buf, hdr, 2704);
                    gFileSysOpts.free(hdr);
                    hdr = buf;
                    FILESYS_readsync(fileHandle, 2704, hdr + 2704, size - 2704, priority - 1);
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
// Loads a BIG archive's header through FILESYS_atomic (loadbigheaderatom, sync priority), fourth word 1.
void * FILE_loadbigheader(const char *name, int memFlags) {
    FILEREQUEST req;

    req.name = name;
    req.parm = memFlags;
    req.abortflag = 1;
    return (void *)FILESYS_atomic(loadbigheaderatom, 0, sync_priority, &req);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_loadbigheaderz);
#ifdef SKIP_ASM
// Loads a BIG archive's header through FILESYS_atomic (loadbigheaderatom, sync priority), fourth word 0.
void * FILE_loadbigheaderz(const char *name, int memFlags) {
    FILEREQUEST req;

    req.name = name;
    req.abortflag = 0;
    req.parm = memFlags;
    return (void *)FILESYS_atomic(loadbigheaderatom, 0, sync_priority, &req);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/hlsfile", FILE_save);
#ifdef SKIP_ASM
// Writes len bytes to a host file (the host root REAL_filedevice is prefixed unless the name has it), in 4 KB writes,
// ignoring write errors; returns 1 when the file opened.
unsigned int FILE_save(char *name, char *data, int len) {
    char buf[256];
    int fd;
    buf[0] = 0;
    if (strncmp(name, REAL_filedevice, strlen(REAL_filedevice)) != 0) {
        strcpy(buf, REAL_filedevice);
    }
    strcat(buf, name);
    fd = sceOpen(buf, 1538);
    if (fd >= 0) {
        do {
            if (len > 0x1000) {
                sceWrite(fd, data, 0x1000);
                len -= 0x1000;
                data += 0x1000;
            } else {
                sceWrite(fd, data, len);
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
// Writes len bytes to a host file like FILE_save, but returns 0 as soon as a write or the close fails.
unsigned int FILE_savez(char *name, char *data, int len) {
    char buf[256];
    int fd;
    buf[0] = 0;
    if (strncmp(name, REAL_filedevice, strlen(REAL_filedevice)) != 0) {
        strcpy(buf, REAL_filedevice);
    }
    strcat(buf, name);
    fd = sceOpen(buf, 1538);
    if (fd >= 0) {
        do {
            if (len > 0x1000) {
                if (sceWrite(fd, data, 0x1000) < 0) {
                    return 0;
                }
                len -= 0x1000;
                data += 0x1000;
            } else {
                if (sceWrite(fd, data, len) < 0) {
                    return 0;
                }
                len = 0;
            }
        } while (len > 0);
        if (sceClose(fd) < 0) {
            return 0;
        }
    }
    return (unsigned int)~fd >> 31;
}
#endif
