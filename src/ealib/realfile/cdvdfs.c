#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "plat/cdfs.h"
#include "ealib/file.h"
#include "ealib/filesys.h"
#include "ealib/lobbyapi.h"
#include "ealib/netgamelink.h"
#include "ealib/stream.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "ealib/printstr.h"
#include "ealib/threads.h"
#include "sce/eekernel.h"
#include "sce/libcdvd.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_signalAlarmSema);
#ifdef SKIP_ASM
// Alarm handler of CDVD_sleepHsyncs: signals the waiting semaphore and re-enables interrupts.
void CDVD_signalAlarmSema(int alarmId, int alarmTime, int semaId) {
    iSignalSema(semaId);
    // PORT: MIPS sync + EE ei (no C equivalent)
#if EE_INLINE_ASM
    __asm__ volatile("sync\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_sleepHsyncs);
#ifdef SKIP_ASM
// Sleeps the calling thread for hsyncTicks alarm ticks (H-sync periods): sets an alarm (handler CDVD_signalAlarmSema)
// that signals a new semaphore, waits on it and deletes it.
void CDVD_sleepHsyncs(unsigned short hsyncTicks) {
    struct SemaParam semaParam;
    int sema;

    semaParam.maxCount = 1;
    semaParam.initCount = 0;
    semaParam.option = 0;
    sema = CreateSema(&semaParam);
    SetAlarm(hsyncTicks, CDVD_signalAlarmSema, sema);
    WaitSema(sema);
    DeleteSema(sema);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readCurrentSector);
#ifdef SKIP_ASM
// Reads one disc sector, the one at the CD state's sector, into the sector buffer CDVD_sectorBuffer and returns it.
char *CDVD_readCurrentSector(void) {
    int n = 10;
    int syncBusy;
    int done;
    do {
        if (n == 0) {
            sceCdInit(0);
            n = 10;
            sceCdMmode(FILESYS_cdSettings.mediamode);
        }
        sceCdDiskReady(0);
        while (sceCdRead(CDVD_state.read.sector, 1, CDVD_sectorBuffer, &CDVD_state.mode) == 0) {
            CDVD_sleepHsyncs(0x1E0);
        }
        do {
            syncBusy = sceCdSync(1);
            CDVD_sleepHsyncs(0x1E0);
        } while (syncBusy != 0);
        done = sceCdGetError() == 0;
        if (!done) n--;
    } while (!done);
    return CDVD_sectorBuffer;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_hashname);
#ifdef SKIP_ASM
// Hashes a string for the CD file table: from seed, hash = hash * 33 + byte for each byte from the last to the first.
int CDVD_hashname(const char *str, int seed) {
    int hash = seed;
    const char *cursor = str + strlen(str) - 1;

    do {
        signed char chr = *cursor;
        cursor -= 1;
        hash = hash * 33 + chr;
    } while (cursor >= str);
    return hash;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readDirectory);
#ifdef SKIP_ASM
// A record of an ISO 9660 directory (byte-packed). Of the numbers in both byte orders the first is the EE's.
typedef struct ISODIRRECORD {
    signed char len;
    signed char extlen;
    unsigned int sector;
    unsigned int sectorBE;
    unsigned int size;
    unsigned int sizeBE;
    char date[7];
    unsigned char flags;                // 2: a directory
    char unitsize;
    char gap;
    short volume;
    short volumeBE;
    signed char namelen;
    char name[1];
} __attribute__((packed)) ISODIRRECORD;

typedef struct ISOVOLUME {
    char unk_00[0x9C];
    ISODIRRECORD root;
} __attribute__((packed)) ISOVOLUME;

extern CDSCANENTRY *CDVD_scanEntries;
extern unsigned int CDVD_scanCount;
extern char CDVD_scanPath[];            // of the directory being read
#define NEXTRECORD(rec) ((ISODIRRECORD *)((char *)(rec) + (rec)->len))

// Adds a directory's files to the CD file table CDVD_scanEntries, and those of the directories in it.
void CDVD_readDirectory(unsigned int sector, int numsectors) {
    char name[16];
    char path[0x100];
    char saved[0x800];
    int savedSector;
    CDREAD *read;
    ISODIRRECORD *rec;
    CDSCANENTRY *entry;

    read = &CDVD_state.read;
    savedSector = read->sector;
    read->sector = sector;
    rec = (ISODIRRECORD *)CDVD_readCurrentSector();
    rec = NEXTRECORD(rec);
    rec = NEXTRECORD(rec);
    numsectors--;
    for (;;) {
        if (rec->len == 0) {
            if (numsectors != 0) {
                numsectors--;
                read->sector++;
                rec = (ISODIRRECORD *)CDVD_readCurrentSector();
            } else {
                break;
            }
        } else {
            if (rec->flags & 2) {
                func_0041605C(name, rec->name, rec->namelen);
                name[rec->namelen] = '/';
                name[rec->namelen + 1] = 0;
                strcpy(path, CDVD_scanPath);
                strcat(CDVD_scanPath, name);
                MEM_copy(saved, CDVD_sectorBuffer, 0x800);
                CDVD_readDirectory(rec->sector, (rec->size + 0x7FF) >> 11);
                MEM_copy(CDVD_sectorBuffer, saved, 0x800);
                strcpy(CDVD_scanPath, path);
            } else {
                MEM_copy(name, rec->name, rec->namelen - 2);
                name[rec->namelen - 2] = 0;
                if (name[rec->namelen - 3] == '.') {
                    name[rec->namelen - 3] = 0;
                }
                entry = &CDVD_scanEntries[CDVD_scanCount];
                strcpy(entry->path, CDVD_scanPath);
                strcat(entry->path, name);
                entry->sector = rec->sector;
                entry->size = rec->size;
                CDVD_scanCount++;
            }
            rec = NEXTRECORD(rec);
        }
    }
    read->sector = savedSector;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", fi_cmp);
#ifdef SKIP_ASM
// Sort comparator of the CD file table: orders entries by their first word (the name hash), unsigned; equal hashes
// return 0 and count a collision in hashcollision.
int fi_cmp(const void *lhs, const void *rhs) {
    int64_t diff = (int64_t)((const CDFILE *)lhs)->hash - (int64_t)((const CDFILE *)rhs)->hash;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    hashcollision++;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_buildFileTable);
#ifdef SKIP_ASM
// Builds the sorted CD file table from the raw directory list and returns the hash seed it settled on. Quirks: two
// identical paths hash alike for every seed, so the loop never ends; the path is copied with no length limit.
int CDVD_buildFileTable(CDSCANENTRY *src, char *dst, int n, int seed) {
    int done = 0;
    char *dstEntry;
    do {
        CDSCANENTRY *srcEntry;
        dstEntry = dst;
        srcEntry = src;
        if (n > 0) {
            int i = n;
            do {
                int sz;
                ((CDFILE *)dstEntry)->hash = CDVD_hashname(srcEntry->path, seed);
                ((CDFILE *)dstEntry)->sector = srcEntry->sector;
                ((CDFILE *)dstEntry)->size = srcEntry->size;
                if (FILESYS_cdSettings.namelen > 0) {
                    strcpy(((CDFILE *)dstEntry)->name, srcEntry->path);
                }
                sz = FILESYS_cdSettings.namelen;
                i--;
                srcEntry++;
                dstEntry += sz + 0xC;
            } while (i != 0);
        }
        hashcollision = 0;
        qsort(dst, n, CDFILESIZE(), fi_cmp);
        if (hashcollision != 0) {
            seed = seed * 101 + 7;
        } else {
            done = 1;
        }
    } while (!done);
    return seed;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_wakeReader);
#ifdef SKIP_ASM
// CD callback: wakes the CD reader thread (CDVD_readerThread) by signalling its semaphore.
void CDVD_wakeReader(int reason) {
    iSignalSema(CDVD_state.sema);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_issueStepRead);
#ifdef SKIP_ASM
void CDVD_issueStepRead(void) {
    CDREAD *read = &CDVD_state.read;
    CDSTATE *cdState = &CDVD_state;
    char *readBuf;
    int ok;
    int i;
    if (cdState->flags & kCD_BUFFERED) {
        readBuf = cdState->sectorbuffer;
    } else {
        readBuf = read->buffer;
    }
    ok = 0;
    for (i = 0; i < 3; i++) {
        if (sceCdRead(read->sector, read->numsectors, readBuf, &CDVD_state.mode) != 0) {
            CDVD_state.flags |= kCD_READING;
            ok = 1;
            break;
        }
        CDVD_sleepHsyncs(i + 1);
        sceCdSync(0);
    }
    if (!ok) {
        CDVD_state.flags |= kCD_READING | kCD_FAILED;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readerThread);
#ifdef SKIP_ASM
// CD reader thread: waits on the semaphore for each finished CD command and moves the current disc read on. Never
// returns.
void CDVD_readerThread(void) {
    CDREAD *curRead = &CDVD_state.read;

    while (1) {
        int fl;
        WaitSema(CDVD_state.sema);
        if (sceCdGetError() != 0 || (CDVD_state.flags & kCD_START)) {
            fl = CDVD_state.flags & ~kCD_START;
            CDVD_state.flags = fl;
            if (fl & kCD_READING) {
                if (--CDVD_state.retries > 0) {
                    CDVD_issueStepRead();
                } else {
                    CDVD_state.flags = fl | kCD_FAILED;
                }
            }
            continue;
        }
        if (CDVD_state.flags & kCD_BUFFERED) {
            CDVD_state.flags &= ~kCD_BUFFERED;
            CDVD_state.cachedsector = curRead->sector;
            MEM_copy(curRead->buffer, CDVD_state.sectorbuffer + curRead->offset, curRead->stepbytes);
        }
        if (curRead->restbytes > 0) {
            curRead->buffer += curRead->stepbytes;
            curRead->offset = 0;
            curRead->sector += curRead->numsectors;
            if (curRead->restbytes < 0x800) {
                curRead->stepbytes = curRead->restbytes;
                CDVD_state.flags |= kCD_BUFFERED;
                curRead->numsectors = 1;
            } else if (((int)curRead->buffer & 0x3F) != 0) {
                curRead->stepbytes = 0x800;
                CDVD_state.flags |= kCD_BUFFERED;
                curRead->numsectors = 1;
            } else {
                int k = curRead->restbytes & -0x800;
                CDVD_state.flags &= ~kCD_BUFFERED;
                curRead->numsectors = k >> 11;
                curRead->stepbytes = k;
            }
            curRead->restbytes -= curRead->stepbytes;
            CDVD_issueStepRead();
        } else {
            CDVD_state.flags &= ~kCD_READING;
            iFILESYS_CommandCompleteCallback(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_recoverRead);
#ifdef SKIP_ASM
// Recovers a failed disc read synchronously.
int CDVD_recoverRead(void) {
    CDREAD req;
    int tries;
    int busy;

    tries = 0;
    sceCdCallback(0);
    MEM_copy(&req, &CDVD_state.read, sizeof(req));
    do {
        tries++;
        while (sceCdInit(0) == 0) {
            CDVD_sleepHsyncs(7200);
            while (sceCdInit(5) == 0) {
                CDVD_sleepHsyncs(7200);
            }
        }
        sceCdMmode(FILESYS_cdSettings.mediamode);
        CDVD_sleepHsyncs(tries * 0x1E0);
        while (sceCdRead(0x10, 1, CDVD_state.sectorbuffer, &CDVD_state.mode) == 0) {
            CDVD_sleepHsyncs(tries * 0x1E0);
        }
        do {
            busy = sceCdSync(1);
            CDVD_sleepHsyncs(tries * 0x1E0);
        } while (busy != 0);
        if (sceCdGetError() == 0 && req.numsectors > 0) {
            do {
                sceCdDiskReady(0);
                while (sceCdRead(req.sector, 1,
                        (CDVD_state.flags & kCD_BUFFERED) ? CDVD_state.sectorbuffer : req.buffer,
                                &CDVD_state.mode) == 0) {
                    CDVD_sleepHsyncs(tries * 0x1E0);
                }
                do {
                    busy = sceCdSync(1);
                    CDVD_sleepHsyncs(tries * 0x1E0);
                } while (busy != 0);
                if (sceCdGetError() != 0) {
                    CDVD_sleepHsyncs(7200);
                    break;
                }
                req.sector++;
                req.numsectors--;
                req.buffer += 0x800;
                req.stepbytes -= 0x800;
            } while (req.numsectors > 0);
        }
    } while (sceCdGetError() != 0);
    sceCdInitEeCB(11, CDVD_callbackThreadStack, 0x800);
    sceCdCallback(CDVD_wakeReader);
    SignalSema(CDVD_state.sema);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_checkFailedRead);
#ifdef SKIP_ASM
// Sync task of the CD file system: when a read has failed (flags 2 and 4 both set) it clears them and recovers the
// read (CDVD_recoverRead).
int CDVD_checkFailedRead(int mode, int late) {
    int cdFlags = CDVD_state.flags;
    if ((cdFlags & (kCD_READING | kCD_FAILED)) == (kCD_READING | kCD_FAILED)) {
        CDVD_state.flags = cdFlags & ~(kCD_READING | kCD_FAILED);
        CDVD_recoverRead();
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_initFileSystem);
#ifdef SKIP_ASM
// A file of the list that a game can bring instead of the disc's directories (FILESYSOPTS::builtinFiles).
typedef struct BUILTINFILE {
    char *name;                         // "NAME.EXT;1"; empty at the end of the list
    unsigned int sector;
    unsigned int size;
    char *path;                         // "cdrom0:\\DIR\\"
} BUILTINFILE;

extern int hashseed;
extern char CDVD_threadStack[];
extern int D_004A30F0;                  // _gp

// Starts the CD file system and builds its file table; returns the number of files, or 0.
unsigned int CDVD_initFileSystem(unsigned int n, void *files) {
    struct ThreadParam tp;
    struct SemaParam sp;
    char toc[0x1000];
    char path[0x100];
    char name[0x10];
    int ok;
    BUILTINFILE *builtinFile;
    CDSCANENTRY *dirEntry;
    char *pathChar;
    ISOVOLUME *pvd;
    ISODIRRECORD *rec;

    ok = 0;
    MEM_fill(&CDVD_state, 0, sizeof(CDVD_state));
    MEM_fill(files, 0, CDFILESIZE() * n);
    if (sceCdInit(0) == 0) {
        return 0;
    }
    sceCdMmode(FILESYS_cdSettings.mediamode);
    sceCdDiskReady(0);
    if (sceCdGetDiskType() == 18 || sceCdGetDiskType() == 20) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    sceCdDiskReady(0);
    sceCdGetToc(toc);
    CDVD_state.mode.spindlctrl = 1;
    CDVD_state.read.sector = 0x10;
    CDVD_state.mode.trycount = 0;
    CDVD_state.mode.datapattern = 0;
    FlushCache(0);
    CDVD_scanEntries = gFileSysOpts.malloc("Named Dir", n * sizeof(CDSCANENTRY), 0);
    MEM_clear(CDVD_scanEntries, n * sizeof(CDSCANENTRY));
    if (gFileSysOpts.builtinFiles != 0) {
        builtinFile = gFileSysOpts.builtinFiles;
        dirEntry = CDVD_scanEntries;
        while (*builtinFile->name != 0) {
            strcpy(path, builtinFile->path + 7);
            for (pathChar = path; *pathChar != 0; pathChar++) {
                if (*pathChar == '\\') {
                    *pathChar = '/';
                }
            }
            strcpy(name, builtinFile->name);
            name[strlen(builtinFile->name) - 2] = 0;
            strcat(path, name);
            strcpy(dirEntry->path, path);
            dirEntry->sector = builtinFile->sector;
            dirEntry->size = builtinFile->size;
            CDVD_scanCount++;
            dirEntry++;
            builtinFile++;
        }
    } else {
        pvd = (ISOVOLUME *)CDVD_readCurrentSector();
        CDVD_scanPath[1] = 0;
        CDVD_scanPath[0] = '/';
        if (*FILESYS_cdSettings.root != 0) {
            CDVD_state.read.sector = pvd->root.sector;
            for (rec = (ISODIRRECORD *)CDVD_readCurrentSector(); (char *)rec <= CDVD_sectorBuffer + 0x800;
                 rec = NEXTRECORD(rec)) {
                if (strncmp(rec->name, FILESYS_cdSettings.root, rec->namelen) == 0) {
                    strcat(CDVD_scanPath, FILESYS_cdSettings.root);
                    strcat(CDVD_scanPath, "/");
                    CDVD_readDirectory(rec->sector, (rec->size + 0x7FF) >> 11);
                    break;
                }
            }
        } else {
            CDVD_readDirectory(pvd->root.sector, (pvd->root.size + 0x7FF) >> 11);
        }
    }
#ifdef HOST
    // PORT: the host's file overlay adds its mounted files here, as extents past the image's end, within the
    // table's capacity n (include/plat/cdfs.h, host/plat/overlay.c; no mounts: unchanged).
    CDVD_scanCount = PlatOverlayList(CDVD_scanEntries, CDVD_scanCount, n);
#endif /* HOST */
    if (n < CDVD_scanCount) {
        gFileSysOpts.free(CDVD_scanEntries);
        CDVD_scanEntries = 0;
        CDVD_scanCount = 0;
        return 0;
    }
    CDVD_state.files = files;
    CDVD_state.numfiles = CDVD_scanCount;
    CDVD_state.hashseed = CDVD_buildFileTable(CDVD_scanEntries, files, CDVD_scanCount, hashseed);
    gFileSysOpts.free(CDVD_scanEntries);
    CDVD_scanCount = 0;
    sp.initCount = 0;
    sp.maxCount = 0x20;
    CDVD_scanEntries = 0;
    CDVD_state.sema = CreateSema(&sp);
    tp.entry = CDVD_readerThread;
    tp.stack = CDVD_threadStack;
    tp.gpReg = &D_004A30F0;
    tp.stackSize = 0x4000;
    tp.initPriority = 0xC;
    tp.option = 0;
    CDVD_state.thread = CreateThread(&tp);
    StartThread(CDVD_state.thread, 0);
    sceCdInitEeCB(11, CDVD_callbackThreadStack, 0x800);
    sceCdCallback(CDVD_wakeReader);
    CDVD_state.sectorbuffer = CDVD_sectorBuffer;
    SYNCTASK_add(CDVD_checkFailedRead, 0, 0);
    return CDVD_state.numfiles;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_shutdownFileSystem);
#ifdef SKIP_ASM
// Shuts the CD file system down: removes its sync task (CDVD_checkFailedRead) and the CD callback, terminates and
// deletes the reader thread, deletes its semaphore and shuts the CD down (sceCdInit(5)).
void CDVD_shutdownFileSystem(void) {
    SYNCTASK_del(CDVD_checkFailedRead);
    sceCdCallback(0);
    TerminateThread(CDVD_state.thread);
    DeleteThread(CDVD_state.thread);
    DeleteSema(CDVD_state.sema);
    sceCdInit(5);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_findFileNumber);
#ifdef SKIP_ASM
#include "fakematch.h"
extern char D_00499C81[];

// Looks a path up in the disc's hashed file table and gives its 1-based entry number.
// FAKEMATCH: register pin `register int slash FM_REG("$2") = '/'; buf[0] = slash;` (fakematch.h) breaks the
// local-alloc tie between the '/' constant for buf[0] and the first path char c0 (retail: v0 / v1, ours swapped);
// plain form 99.62%.
int CDVD_findFileNumber(char *path, int modeFlags, int *out) {
    char buf[256];
    int key;
    char *bufCursor;
    char *pathCursor;
    char *foundEntry;
    char pathChar;
    int upperChar;
    pathCursor = path;
    {
        char firstChar = *pathCursor++;
        if (firstChar != '/') pathCursor = path;
    }
    {
        register int slash FM_REG("$2") = '/';
        buf[0] = slash;
    }
    bufCursor = buf + 1;
    while (*pathCursor != 0) {
        pathChar = *pathCursor;
        if (pathChar == '\\') {
            *bufCursor = '/';
        } else {
            upperChar = pathChar - 0x20;
            if (!(D_00499C81[pathChar] & 2)) upperChar = pathChar;
            *bufCursor = upperChar;
        }
        pathCursor++;
        bufCursor++;
    }
    *bufCursor = 0;
    key = CDVD_hashname(buf, CDVD_state.hashseed);
    foundEntry = bsearch(&key, CDVD_state.files, CDVD_state.numfiles, CDFILESIZE(), fi_cmp);
#ifdef HOST
    PlatFileLogLookup(buf, foundEntry != 0); // PORT: the host's file-access log (include/plat/cdfs.h)
#endif /* HOST */
    if (foundEntry == 0) {
        *out = 0;
        return 0;
    }
    *out = (foundEntry - CDVD_state.files) / (unsigned)CDFILESIZE() + 1;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_startRead);
#ifdef SKIP_ASM
extern int CDVD_fileEntryExtra;
// FAKEMATCH: `else { int whole = len; len = whole; }` where the arm needs nothing; plain form 91.76%. It keeps
// the branch of the minimum until gcse has shared `ofs + 0x7FF`, and changes nothing.
// Starts the read of a part of a disc file; returns the bytes it will read (at most to the file's end).
int CDVD_startRead(int fileIndex, char *dst, int offset, int len) {
    CDREAD *read;
    CDFILE *file;
    int avail;

    file = (CDFILE *)(CDVD_state.files + (fileIndex - 1) * (CDVD_fileEntryExtra + 0xC));
    avail = file->size - offset;
    read = &CDVD_state.read;
    if (avail < len) {
        len = avail;
    } else {
        int whole = len;
        len = whole;
    }
    read->offset = offset % 0x800;
    read->buffer = dst;
    if (read->offset != 0) {
        CDVD_state.flags |= kCD_BUFFERED;
        read->numsectors = 1;
        read->stepbytes = (read->offset + len > 0x800) ? 0x800 - read->offset : len;
    } else if (len < 0x800) {
        read->numsectors = 1;
        CDVD_state.flags |= kCD_BUFFERED;
        read->stepbytes = len;
    } else if ((int)dst & 0x3F) {
        read->numsectors = 1;
        CDVD_state.read.stepbytes = 0x800;
        CDVD_state.flags |= kCD_BUFFERED;
    } else {
        CDVD_state.flags &= ~kCD_BUFFERED;
        read->stepbytes = len & ~0x7FF;
        read->numsectors = read->stepbytes / 0x800;
    }
    read->restbytes = len - read->stepbytes;
    read->sector = file->sector + offset / 0x800;
    if (read->sector == CDVD_state.cachedsector && read->stepbytes <= 0x800) {
        MEM_copy(read->buffer, CDVD_state.sectorbuffer + read->offset, read->stepbytes);
        if (read->restbytes > 0) {
            read->offset = 0;
            read->buffer += read->stepbytes;
            read->sector++;
            if (read->restbytes < 0x800) {
                read->numsectors = 1;
                CDVD_state.flags |= kCD_BUFFERED;
                read->stepbytes = read->restbytes;
            } else if ((int)read->buffer & 0x3F) {
                CDVD_state.flags |= kCD_BUFFERED;
                read->numsectors = 1;
                read->stepbytes = 0x800;
            } else {
                read->stepbytes = read->restbytes & ~0x7FF;
                CDVD_state.flags &= ~kCD_BUFFERED;
                read->numsectors = read->stepbytes / 0x800;
            }
            read->restbytes -= read->stepbytes;
        } else {
            CDVD_state.flags &= ~kCD_READING;
            iFILESYS_CommandCompleteCallback(1);
            return len;
        }
    }
    CDVD_state.flags |= kCD_READING | kCD_START;
    CDVD_state.retries = 3;
    SignalSema(CDVD_state.sema);
    return len;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readFileEntry);
#ifdef SKIP_ASM
// Reads one entry of the disc file table by its 1-based number.
int CDVD_readFileEntry(int fileIndex, char *nameOut, int *sizeOut, int *sectorOut) {
    CDFILE *entry;

    entry = (CDFILE *)(CDVD_state.files + (fileIndex - 1) * CDFILESIZE());
    if (nameOut != 0) {
        strncpy(nameOut, entry->name, FILESYS_cdSettings.namelen);
    }
    if (sizeOut != 0) {
        *sizeOut = entry->size;
    }
    if (sectorOut != 0) {
        *sectorOut = entry->sector;
    }
    return entry->size;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_findFileEntry);
#ifdef SKIP_ASM
// Returns the disc file-table entry for a path, or 0 when the table has none.
CDFILE *CDVD_findFileEntry(char *path) {
    int entryNumber;
    CDFILE *entry;

    if (CDVD_findFileNumber(path, 0, &entryNumber) == 0) {
        entry = 0;
    } else {
        entry = (CDFILE *)(CDVD_state.files + (entryNumber - 1) * CDFILESIZE());
    }
    return entry;
}
#endif
