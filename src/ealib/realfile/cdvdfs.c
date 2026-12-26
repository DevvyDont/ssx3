#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "plat/cdfs.h"
#include "ealib/filesys.h"
#include "ealib/lobbyapi.h"
#include "ealib/netgamelink.h"
#include "ealib/stream.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "ealib/mem.h"
#include "ealib/printstr.h"
#include "sce/eekernel.h"
#include "sce/libcdvd.h"
#include "libc.h"

#ifdef SKIP_ASM
extern int FILESYS_cdSettings[];
struct G_IFS { char pad[0x10]; volatile int busy; char pad2[0x10]; struct FILEOPERATION_def *cur; };

extern void iFILESYS_ExecCommand_IFS(int) __asm__("iFILESYS_ExecCommand");
extern struct G_IFS gFileDevice_IFS __asm__("gFileDevice");
void iFILESYS_CommandCompleteCallback(int ok);
char *strcpy(char *, const char *);
extern void SYNCTASK_add_view(void (*)(void), int, int) __asm__("SYNCTASK_add");
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_signalAlarmSema);
#ifdef SKIP_ASM
/**
 * Alarm handler of CDVD_sleepHsyncs: signals the waiting semaphore and re-enables interrupts.
 *
 * @param alarmId  the alarm id
 * @param alarmTime  the alarm time
 * @param semaId  the semaphore
 */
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
/* The kernel's semaphore parameters (Sony's SemaParam; the field names are CDVD_initFileSystem's SemaParam_4040's). */
typedef struct Cfg_35B0 { int count, max_count, init_count, wait_threads, attr, option; } Cfg_35B0;
extern void cb_35B0(void) __asm__("CDVD_signalAlarmSema");
extern void SetAlarm_35B0(int, void (*)(void), int) __asm__("SetAlarm");
extern int CreateSema_35B0(Cfg_35B0 *) __asm__("CreateSema");

/**
 * Sleeps the calling thread for @p hsyncTicks alarm ticks (H-sync periods): sets an alarm (handler CDVD_signalAlarmSema) that
 * signals a new semaphore, waits on it and deletes it.
 *
 * @param hsyncTicks  the delay in H-sync periods
 */
void CDVD_sleepHsyncs(unsigned short hsyncTicks) {
    Cfg_35B0 semaParam;
    int sema;

    semaParam.max_count = 1;
    semaParam.init_count = 0;
    semaParam.option = 0;
    sema = CreateSema_35B0(&semaParam);
    SetAlarm_35B0(hsyncTicks, cb_35B0, sema);
    WaitSema(sema);
    DeleteSema(sema);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readCurrentSector);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int FILESYS_cdSettings_3618[] __asm__("FILESYS_cdSettings");
extern int sceCdRead_3618(int, int, void *, int *) __asm__("sceCdRead");
extern void sceCdInit_3618(int) __asm__("sceCdInit");
extern void sceCdDiskReady_3618(int) __asm__("sceCdDiskReady");
/**
 * Reads one disc sector, the one at the CD state's sector (CDVD_state +0x2C), into the sector buffer CDVD_sectorBuffer and
 * returns it. Retries until the read reports no error, waiting 480 ticks between polls; every 10 failures the CD is
 * initialised again (sceCdInit(0), media mode from FILESYS_cdSettings +0x8).
 *
 * @return the sector buffer
 */
char *CDVD_readCurrentSector(void) {
    int n = 10;
    int syncBusy;
    int done;
    do {
        if (n == 0) {
            sceCdInit_3618(0);
            n = 10;
            sceCdMmode(FILESYS_cdSettings_3618[2]);
        }
        sceCdDiskReady_3618(0);
        while (sceCdRead_3618(CDVD_state[11], 1, CDVD_sectorBuffer, &CDVD_state[7]) == 0) {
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
/**
 * Hashes a string for the CD file table: from @p seed, hash = hash * 33 + byte for each byte from the last to the
 * first. Quirk: an empty string reads the byte before it.
 *
 * @param str  the string
 * @param seed  the starting value
 * @return the hash
 */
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
/* ISO 9660 directory record (byte-packed; little-endian halves of the both-endian fields) */
struct IsoDirRec_3758 {
    signed char len;
    signed char ext_len;
    unsigned int lba;
    unsigned int lba_be;
    unsigned int size;
    unsigned int size_be;
    char date[7];
    unsigned char flags;            /* bit 1: a directory */
    char unit_size;
    char gap;
    short vol;
    short vol_be;
    signed char name_len;
    char name[1];
} __attribute__((packed));
/* An entry of the CD file table CDVD_scanEntries. */
struct IsoEntry_3758 {
    char path[0x100];
    unsigned int lba;
    unsigned int size;
};
/* The CDVD state's read request, CDVD_state + 0x20. */
struct CdRead_3758 {
    int left;
    int rest;
    int ofs;
    int lba;                        /* the sector CDVD_readCurrentSector reads */
    int count;
    char *buf;
};
struct CdState_3758 {
    int pad0[0x20 / 4];
    struct CdRead_3758 req;
};
extern struct CdState_3758 CDVD_state_3758 __asm__("CDVD_state");
extern char CDVD_scanPath[];           /* the path of the directory being read */
extern char CDVD_sectorBuffer[];
extern struct IsoEntry_3758 *CDVD_scanEntries_3758 __asm__("CDVD_scanEntries");
extern int CDVD_scanCount_3758 __asm__("CDVD_scanCount");
extern struct IsoDirRec_3758 *CDVD_readCurrentSector_3758(void) __asm__("CDVD_readCurrentSector");
extern void *MEM_copy_3758(void *, void *, int) __asm__("MEM_copy");
extern void *memcpy_3758(void *, void *, int) __asm__("func_0041605C");
extern char *strcat_3758(char *, char *) __asm__("strcat");
#define NEXT_RECORD_3758(rec) ((struct IsoDirRec_3758 *)((char *)(rec) + (rec)->len))
/**
 * Adds a directory's files to the CD file table CDVD_scanEntries, and those of the directories in it.
 *
 * Reads the directory sector by sector (CDVD_readCurrentSector) and walks its records behind the first two, itself and
 * its parent. For a directory it appends the name to the current path CDVD_scanPath and calls itself, keeping the sector
 * and the path aside; a file gets an entry with its path (without the version ";1" and a last point), first sector and
 * size.
 *
 * @param lba     the directory's first sector
 * @param nsect   its sectors
 */
void CDVD_readDirectory(unsigned int lba, int nsect) {
    char name[16];
    char path[0x100];
    char sector[0x800];
    int savedLba;
    struct CdRead_3758 *req;
    struct IsoDirRec_3758 *rec;
    struct IsoEntry_3758 *entry;

    req = &CDVD_state_3758.req;
    savedLba = req->lba;
    req->lba = lba;
    rec = CDVD_readCurrentSector_3758();
    rec = NEXT_RECORD_3758(rec);
    rec = NEXT_RECORD_3758(rec);
    nsect--;
    for (;;) {
        if (rec->len == 0) {
            if (nsect != 0) {
                nsect--;
                req->lba++;
                rec = CDVD_readCurrentSector_3758();
            } else {
                break;
            }
        } else {
            if (rec->flags & 2) {
                memcpy_3758(name, rec->name, rec->name_len);
                name[rec->name_len] = '/';
                name[rec->name_len + 1] = 0;
                strcpy(path, CDVD_scanPath);
                strcat_3758(CDVD_scanPath, name);
                MEM_copy_3758(sector, CDVD_sectorBuffer, 0x800);
                CDVD_readDirectory(rec->lba, (rec->size + 0x7FF) >> 11);
                MEM_copy_3758(CDVD_sectorBuffer, sector, 0x800);
                strcpy(CDVD_scanPath, path);
            } else {
                MEM_copy_3758(name, rec->name, rec->name_len - 2);
                name[rec->name_len - 2] = 0;
                if (name[rec->name_len - 3] == '.') {
                    name[rec->name_len - 3] = 0;
                }
                entry = &CDVD_scanEntries_3758[CDVD_scanCount_3758];
                strcpy(entry->path, CDVD_scanPath);
                strcat_3758(entry->path, name);
                entry->lba = rec->lba;
                entry->size = rec->size;
                CDVD_scanCount_3758++;
            }
            rec = NEXT_RECORD_3758(rec);
        }
    }
    req->lba = savedLba;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", fi_cmp);
#ifdef SKIP_ASM
/**
 * Sort comparator of the CD file table: orders entries by their first word (the name hash), unsigned; equal hashes
 * return 0 and count a collision in hashcollision.
 *
 * @param lhs  the first entry
 * @param rhs  the second entry
 * @return -1, 0 or 1
 */
int fi_cmp(unsigned int *lhs, unsigned int *rhs) {
    int64_t diff = (int64_t)*lhs - (int64_t)*rhs;
    if (diff < 0) return -1;
    if (diff > 0) return 1;
    hashcollision[0]++;
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_buildFileTable);
#ifdef SKIP_ASM
extern void qsort_39A8(char *, int, int, void *) __asm__("qsort");
extern char *strcpy_39A8(char *, char *) __asm__("strcpy");
extern int FILESYS_cdSettings_39A8[] __asm__("FILESYS_cdSettings");

/**
 * Builds the sorted CD file table from the raw directory list and returns the hash seed it settled on.
 *
 * Each 0x108-byte source entry (path, sector, size) becomes {hash of the path (CDVD_hashname), sector, size, then the
 * path when FILESYS_cdSettings +0x4, the name length, is above 0} in entries of name length + 0xC bytes, sorted by hash
 * (qsort with fi_cmp). On any equal hashes the seed becomes seed * 101 + 7 and it starts over. Quirks:
 * two identical paths hash alike for every seed, so the loop never ends; the path is copied with no length limit.
 *
 * @param src  the directory list
 * @param dst  the file table
 * @param n  the number of files
 * @param seed  the first hash seed
 * @return the seed used
 */
int CDVD_buildFileTable(char *src, char *dst, int n, int seed) {
    int done = 0;
    char *dstEntry;
    do {
        char *srcEntry;
        dstEntry = dst;
        srcEntry = src;
        if (n > 0) {
            int i = n;
            do {
                int sz;
                *(int *)dstEntry = CDVD_hashname(srcEntry, seed);
                *(int *)(dstEntry + 4) = *(int *)(srcEntry + 0x100);
                *(int *)(dstEntry + 8) = *(int *)(srcEntry + 0x104);
                if (FILESYS_cdSettings_39A8[1] > 0) {
                    strcpy_39A8(dstEntry + 0xC, srcEntry);
                }
                sz = FILESYS_cdSettings_39A8[1];
                i--;
                srcEntry += 0x108;
                dstEntry += sz + 0xC;
            } while (i != 0);
        }
        hashcollision[0] = 0;
        qsort_39A8(dst, n, FILESYS_cdSettings_39A8[1] + 0xC, fi_cmp);
        if (hashcollision[0] != 0) {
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
/**
 * CD callback: wakes the CD reader thread (CDVD_readerThread) by signalling its semaphore (CDVD_state +0xC).
 */
void CDVD_wakeReader(void) {
    iSignalSema(CDVD_state[3]);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_issueStepRead);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
/**
 * Issues the CD read of the current step: sectors +0x30 from sector +0x2C into the sector buffer (+0x3C) when flag bit
 * 0 is set, else straight into the destination (+0x34). Up to three tries, waiting and syncing between them; it sets
 * flag 2 (reading) on success or flags 2 and 4 (failed, for the recovery in CDVD_checkFailedRead) otherwise.
 */
void CDVD_issueStepRead(void) {
    int *readState = &CDVD_state[8];
    int *cdState = CDVD_state;
    int readBuf;
    int ok;
    int i;
    if (cdState[0] & 1) {
        readBuf = cdState[15];
    } else {
        readBuf = readState[5];
    }
    ok = 0;
    for (i = 0; i < 3; i++) {
        if (sceCdRead(readState[3], readState[4], readBuf, &CDVD_state[7]) != 0) {
            CDVD_state[0] |= 2;
            ok = 1;
            break;
        }
        CDVD_sleepHsyncs(i + 1);
        sceCdSync(0);
    }
    if (!ok) {
        CDVD_state[0] |= 6;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readerThread);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* Field names: CDVD_initFileSystem's CdState_4040 view of the same record where they agree (names ours). */
struct sC40Mode {                   /* the CD read mode handed to sceCdRead */
    unsigned char f00;
    unsigned char f01;
    unsigned char f02;
    unsigned char f03;
};
struct sC40Read {                   /* the read in progress */
    int stepBytes;                  /* bytes in this step */
    int restBytes;                  /* bytes left */
    int ofs;                        /* offset of the data in the sector buffer */
    int lba;                        /* sector */
    int nsect;                      /* sectors in this step */
    int buf;                        /* destination */
    char *files;                    /* the file table (also CDVD_fileTable) */
    int *sector;                    /* sector buffer (CDVD_sectorBuffer) */
};
struct sC40 {                       /* 0x40, CDVD_state_view: the CD file system */
    int flags;                      /* flags */
    int count;                      /* number of files */
    int tid;                        /* reader thread */
    int sema;                       /* semaphore (also D_00519C4C) */
    int retries;                    /* read retries left (CDVD_issueStepRead restarts the read) */
    int cached;                     /* the sector in the sector buffer */
    int sorted;
    struct sC40Mode mode;
    struct sC40Read read;
};
extern struct sC40 CDVD_state_view __asm__("CDVD_state");
extern void MEM_copy_2190(int, int, int) __asm__("MEM_copy");

/**
 * CD reader thread: waits on the semaphore for each finished CD command and moves the current disc read on.
 *
 * On a CD error (or flag 8) a read in progress is retried while its retry count (+0x10) lasts, else flagged as failed
 * (4). After a step read into the sector buffer (flag bit 0), the wanted bytes are copied to the destination and that
 * sector is remembered (+0x14). While bytes are left (+0x24) it plans the next step (a part sector or an unaligned
 * destination goes through the sector buffer one sector at a time, otherwise whole sectors go straight in) and issues
 * it (CDVD_issueStepRead); when none are left it clears the reading flag and completes the command
 * (iFILESYS_CommandCompleteCallback(1)). Never returns.
 */
void CDVD_readerThread(void) {
    struct sC40Read *curRead = &CDVD_state_view.read;

    while (1) {
        int fl;
        WaitSema(CDVD_state_view.sema);
        if (sceCdGetError() != 0 || (CDVD_state_view.flags & 8)) {
            fl = CDVD_state_view.flags & ~8;
            CDVD_state_view.flags = fl;
            if (fl & 2) {
                if (--CDVD_state_view.retries > 0) {
                    CDVD_issueStepRead();
                } else {
                    CDVD_state_view.flags = fl | 4;
                }
            }
            continue;
        }
        if (CDVD_state_view.flags & 1) {
            CDVD_state_view.flags &= ~1;
            CDVD_state_view.cached = curRead->lba;
            MEM_copy_2190(curRead->buf, (int)CDVD_state_view.read.sector + curRead->ofs, curRead->stepBytes);
        }
        if (curRead->restBytes > 0) {
            curRead->buf += curRead->stepBytes;
            curRead->ofs = 0;
            curRead->lba += curRead->nsect;
            if (curRead->restBytes < 0x800) {
                curRead->stepBytes = curRead->restBytes;
                CDVD_state_view.flags |= 1;
                curRead->nsect = 1;
            } else if ((curRead->buf & 0x3F) != 0) {
                curRead->stepBytes = 0x800;
                CDVD_state_view.flags |= 1;
                curRead->nsect = 1;
            } else {
                int k = curRead->restBytes & -0x800;
                CDVD_state_view.flags &= ~1;
                curRead->nsect = k >> 11;
                curRead->stepBytes = k;
            }
            curRead->restBytes -= curRead->stepBytes;
            CDVD_issueStepRead();
        } else {
            CDVD_state_view.flags &= ~2;
            iFILESYS_CommandCompleteCallback(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_recoverRead);
#ifdef SKIP_ASM
extern int sceCdCallback_3D78(void *) __asm__("sceCdCallback");
extern int sceCdInit_3D78(int) __asm__("sceCdInit");
extern void sceCdDiskReady_3D78(int) __asm__("sceCdDiskReady");
extern int sceCdRead_3D78(int, int, void *, void *) __asm__("sceCdRead");

struct CdReq_3D78 { int left; int f4; int f8; int lba; int count; char *buf; };
struct CdState_3D78 {
    int flags;
    int f4;
    int f8;
    int fC;
    char pad10[0x1C - 0x10];
    char mode[4];
    struct CdReq_3D78 req;
    char pad38[0x3C - 0x38];
    char *buf;
};

extern struct CdState_3D78 CDVD_state_3D78 __asm__("CDVD_state");

/**
 * Recovers a failed disc read synchronously. Removes the CD callback, then, until no error is left: initialises the CD
 * again (shutting it down when that fails), sets the media mode, waits (480 ticks per attempt so far), test-reads
 * sector 0x10 and reads the current step's sectors one at a time. Then it restarts the CD callback thread, installs
 * CDVD_wakeReader again and signals the reader so the read carries on. Returns 0.
 *
 * @return 0
 */
int CDVD_recoverRead(void) {
    struct CdReq_3D78 req;
    int tries;
    int busy;

    tries = 0;
    sceCdCallback_3D78(0);
    MEM_copy(&req, &CDVD_state_3D78.req, 0x18);
    do {
        tries++;
        while (sceCdInit_3D78(0) == 0) {
            CDVD_sleepHsyncs(7200);
            while (sceCdInit_3D78(5) == 0) {
                CDVD_sleepHsyncs(7200);
            }
        }
        sceCdMmode(FILESYS_cdSettings[2]);
        CDVD_sleepHsyncs(tries * 0x1E0);
        while (sceCdRead_3D78(0x10, 1, CDVD_state_3D78.buf, CDVD_state_3D78.mode) == 0) {
            CDVD_sleepHsyncs(tries * 0x1E0);
        }
        do {
            busy = sceCdSync(1);
            CDVD_sleepHsyncs(tries * 0x1E0);
        } while (busy != 0);
        if (sceCdGetError() == 0 && req.count > 0) {
            do {
                sceCdDiskReady_3D78(0);
                while (sceCdRead_3D78(req.lba, 1, (CDVD_state_3D78.flags & 1) ? CDVD_state_3D78.buf : req.buf, CDVD_state_3D78.mode) == 0) {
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
                req.lba++;
                req.count--;
                req.buf += 0x800;
                req.left -= 0x800;
            } while (req.count > 0);
        }
    } while (sceCdGetError() != 0);
    sceCdInitEeCB(11, CDVD_callbackThreadStack, 0x800);
    sceCdCallback_3D78(CDVD_wakeReader);
    SignalSema(CDVD_state_3D78.fC);
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_checkFailedRead);
#ifdef SKIP_ASM
/**
 * Sync task of the CD file system: when a read has failed (flags 2 and 4 both set) it clears them and recovers the read
 * (CDVD_recoverRead). Returns 0.
 *
 * @return 0
 */
int CDVD_checkFailedRead(void) {
    int cdFlags = CDVD_state[0];
    if ((cdFlags & 6) == 6) {
        CDVD_state[0] = cdFlags & ~6;
        CDVD_recoverRead();
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_initFileSystem);
#ifdef SKIP_ASM
extern void MEM_fill_4040(void *, int, int) __asm__("MEM_fill");
extern int sceCdInit_4040(int) __asm__("sceCdInit");
extern int sceCdDiskReady_4040(int) __asm__("sceCdDiskReady");
extern int sceCdGetToc_4040(void *) __asm__("sceCdGetToc");
extern void MEM_clear_4040(void *, int) __asm__("MEM_clear");
extern char *strcat_4040(char *, char *) __asm__("strcat");
extern int strncmp_4040(char *, char *, int) __asm__("strncmp");
extern int CDVD_buildFileTable_4040(void *, void *, unsigned int, int) __asm__("CDVD_buildFileTable");
extern int CreateSema_4040(void *) __asm__("CreateSema");
extern int StartThread_4040(int, int) __asm__("StartThread");
extern int sceCdCallback_4040(void *) __asm__("sceCdCallback");
extern void CDVD_checkFailedRead_4040(void) __asm__("CDVD_checkFailedRead");

/* ISO 9660 directory record (byte-packed) */
struct IsoDirRec_4040 {
    signed char len;
    signed char ext_len;
    unsigned int lba;
    unsigned int lba_be;
    unsigned int size;
    unsigned int size_be;
    char date[7];
    unsigned char flags;
    char unit_size;
    char gap;
    short vol;
    short vol_be;
    signed char name_len;
    char name[1];
} __attribute__((packed));

struct IsoPvd_4040 {
    char pad[0x9C];
    struct IsoDirRec_4040 root;
} __attribute__((packed));

struct IsoEntry_4040 { char path[0x100]; unsigned int lba; unsigned int size; };
struct EmbFile_4040 { char *name; unsigned int lba; unsigned int size; char *path; };
struct CdCfg_4040 { char *root; int namelen; int mmode; };
struct CdState_4040 {
    int flags;
    unsigned int count;
    int tid;
    int sema;
    int state;
    int cached;
    int sorted;
    unsigned char mode[4];
    int left;
    int rest;
    int ofs;
    int lba;
    int nsect;
    char *buf;
    void *files;
    char *sector;
};
struct ThreadParam_4040 { int status; void (*func)(void); void *stack; int stackSize; void *gpReg; int initPriority; int currentPriority; unsigned int attr; unsigned int option; };
struct SemaParam_4040 { int count; int max_count; int init_count; int wait_threads; unsigned int attr; unsigned int option; };

extern struct CdState_4040 CDVD_state_4040 __asm__("CDVD_state");
extern struct CdCfg_4040 FILESYS_cdSettings_4040 __asm__("FILESYS_cdSettings");
extern struct IsoEntry_4040 *CDVD_scanEntries;
extern unsigned int CDVD_scanCount;
extern int hashseed;
extern char CDVD_threadStack[];
extern char CDVD_scanPath[];
extern int D_004A30F0;
extern struct IsoDirRec_4040 *CDVD_readCurrentSector_4040(void) __asm__("CDVD_readCurrentSector");
extern void CDVD_readDirectory_4040(unsigned int, unsigned int) __asm__("CDVD_readDirectory");

/**
 * Starts the CD file system and builds its file table; returns the number of files, or 0.
 *
 * Fails (0) when the CD does not initialise or the disc is not a PS2 CD or DVD (disc types 18, 20). It reads the disc's
 * TOC (sceCdGetToc), sets the read mode and sector 0x10 and lists every file into a temporary table (n * 264 bytes,
 * gFileSysOpts allocator): from the built-in file list (gFileSysOpts +0x20; the 7-character device prefix and the
 * 2-character version suffix are dropped and backslashes become slashes), or by walking the ISO 9660 directories
 * (CDVD_readDirectory) from the root or from the root directory FILESYS_cdSettings names. More than @p n files fails. Otherwise it
 * builds the sorted hash table into @p files (CDVD_buildFileTable, seed hashseed), creates the semaphore and the reader
 * thread CDVD_readerThread (priority 12), starts the CD callback thread, installs CDVD_wakeReader and adds the sync task
 * CDVD_checkFailedRead.
 *
 * @param n  the table capacity
 * @param files  the file table
 * @return the number of files, or 0
 */
unsigned int CDVD_initFileSystem(unsigned int n, void *files) {
    struct ThreadParam_4040 tp;
    struct SemaParam_4040 sp;
    char toc[0x1000];
    char path[0x100];
    char name[0x10];
    int ok;
    struct EmbFile_4040 *builtinFile;
    struct IsoEntry_4040 *dirEntry;
    char *pathChar;
    struct IsoPvd_4040 *pvd;
    struct IsoDirRec_4040 *rec;

    ok = 0;
    MEM_fill_4040(&CDVD_state_4040, 0, 0x40);
    MEM_fill_4040(files, 0, (FILESYS_cdSettings_4040.namelen + 0xC) * n);
    if (sceCdInit_4040(0) == 0) {
        return 0;
    }
    sceCdMmode(FILESYS_cdSettings_4040.mmode);
    sceCdDiskReady_4040(0);
    if (sceCdGetDiskType() == 18 || sceCdGetDiskType() == 20) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    sceCdDiskReady_4040(0);
    sceCdGetToc_4040(toc);
    CDVD_state_4040.mode[1] = 1;
    CDVD_state_4040.lba = 0x10;
    CDVD_state_4040.mode[0] = 0;
    CDVD_state_4040.mode[2] = 0;
    FlushCache(0);
    CDVD_scanEntries = gFileSysOpts.malloc("Named Dir", n * 264, 0);
    MEM_clear_4040(CDVD_scanEntries, n * 264);
    if ((struct EmbFile_4040*)gFileSysOpts.builtinFiles != 0) {
        builtinFile = (struct EmbFile_4040*)gFileSysOpts.builtinFiles;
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
            strcat_4040(path, name);
            strcpy(dirEntry->path, path);
            dirEntry->lba = builtinFile->lba;
            dirEntry->size = builtinFile->size;
            CDVD_scanCount++;
            dirEntry++;
            builtinFile++;
        }
    } else {
        pvd = (struct IsoPvd_4040 *)CDVD_readCurrentSector_4040();
        CDVD_scanPath[1] = 0;
        CDVD_scanPath[0] = '/';
        if (*FILESYS_cdSettings_4040.root != 0) {
            CDVD_state_4040.lba = pvd->root.lba;
            for (rec = CDVD_readCurrentSector_4040(); (char *)rec <= CDVD_sectorBuffer + 0x800; rec = (struct IsoDirRec_4040 *)((char *)rec + rec->len)) {
                if (strncmp_4040(rec->name, FILESYS_cdSettings_4040.root, rec->name_len) == 0) {
                    strcat_4040(CDVD_scanPath, FILESYS_cdSettings_4040.root);
                    strcat_4040(CDVD_scanPath, "/");
                    CDVD_readDirectory_4040(rec->lba, (rec->size + 0x7FF) >> 11);
                    break;
                }
            }
        } else {
            CDVD_readDirectory_4040(pvd->root.lba, (pvd->root.size + 0x7FF) >> 11);
        }
    }
#ifdef HOST
    // PORT: the host's file overlay adds its mounted files here, as extents past the image's end, within the
    // table's capacity n (include/plat/cdfs.h, host/plat/overlay.c; no mounts: unchanged).
    CDVD_scanCount = PlatOverlayList(CDVD_scanEntries, CDVD_scanCount, n);
#endif /* HOST */
    if (n < CDVD_scanCount) {
        ((void (*)(void*))gFileSysOpts.free)(CDVD_scanEntries);
        CDVD_scanEntries = 0;
        CDVD_scanCount = 0;
        return 0;
    }
    CDVD_state_4040.files = files;
    CDVD_state_4040.count = CDVD_scanCount;
    CDVD_state_4040.sorted = CDVD_buildFileTable_4040(CDVD_scanEntries, files, CDVD_scanCount, hashseed);
    ((void (*)(void*))gFileSysOpts.free)(CDVD_scanEntries);
    CDVD_scanCount = 0;
    sp.init_count = 0;
    sp.max_count = 0x20;
    CDVD_scanEntries = 0;
    CDVD_state_4040.sema = CreateSema_4040(&sp);
    tp.func = CDVD_readerThread;
    tp.stack = CDVD_threadStack;
    tp.gpReg = &D_004A30F0;
    tp.stackSize = 0x4000;
    tp.initPriority = 0xC;
    tp.option = 0;
    CDVD_state_4040.tid = CreateThread(&tp);
    StartThread_4040(CDVD_state_4040.tid, 0);
    sceCdInitEeCB(11, CDVD_callbackThreadStack, 0x800);
    sceCdCallback_4040(CDVD_wakeReader);
    CDVD_state_4040.sector = CDVD_sectorBuffer;
    SYNCTASK_add_view(CDVD_checkFailedRead_4040, 0, 0);
    return CDVD_state_4040.count;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_shutdownFileSystem);
#ifdef SKIP_ASM
extern void SYNCTASK_del_44B0(void (*)(void)) __asm__("SYNCTASK_del");
extern void sceCdCallback(int);
extern void sceCdInit(int);
extern void CDVD_checkFailedRead_4000(void) __asm__("CDVD_checkFailedRead");

/**
 * Shuts the CD file system down: removes its sync task (CDVD_checkFailedRead) and the CD callback, terminates and deletes the
 * reader thread, deletes its semaphore and shuts the CD down (sceCdInit(5)).
 */
void CDVD_shutdownFileSystem(void) {
    SYNCTASK_del_44B0(CDVD_checkFailedRead_4000);
    sceCdCallback(0);
    TerminateThread(CDVD_state[2]);
    DeleteThread(CDVD_state[2]);
    DeleteSema(CDVD_state[3]);
    sceCdInit(5);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_findFileNumber);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
#include "fakematch.h"
extern int CDVD_hashname_4508(char *, int) __asm__("CDVD_hashname");
extern unsigned int bsearch_4508(int *, int, int, int, void *) __asm__("bsearch");
extern void fi_cmp_4508(void) __asm__("fi_cmp");
extern int FILESYS_cdSettings_4508[] __asm__("FILESYS_cdSettings");
extern char D_00499C81_4508[] __asm__("D_00499C81");
extern int CDVD_state_4508[] __asm__("CDVD_state");

int CDVD_findFileNumber_4508(char *path, int unused, int *out) __asm__("CDVD_findFileNumber");
/**
 * Looks a path up in the disc's hashed file table and gives its 1-based entry number.
 *
 * Builds a normalised copy of @p path in a 256-byte buffer: exactly one leading '/', every '\\' turned into '/', and
 * lower-case letters upper-cased (flag 2 of the ctype table D_00499C81). Hashes it with CDVD_hashname (seed word 6 of
 * the file-system state CDVD_state) and binary-searches (bsearch, called bsearch-style) the entry table (word 14,
 * CDVD_fileTable) of word 1 entries, each CDVD_fileEntryExtra + 12 bytes, comparing the hashes with fi_cmp. Used by
 * FILEDEV_open, which tags the number with device 1 in the top byte, and by CDVD_findFileEntry.
 *
 * @param path  the file path ('/' or '\\' separated)
 * @param modeFlags  the open-mode flags FILEDEV_open passes (not used)
 * @param out  receives the 1-based entry number, or 0 when not found
 * @return 1 when found, 0 otherwise
 */
// FAKEMATCH: register pin `register int slash FM_REG("$2") = '/'; buf[0] = slash;` (fakematch.h) breaks the
// local-alloc tie between the '/' constant for buf[0] and the first path char c0 (retail: v0 / v1, ours swapped); plain form 99.62%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int CDVD_findFileNumber_4508(char *path, int modeFlags, int *out) {
    char buf[256];
    int key;
    char *bufCursor;
    char *pathCursor;
    unsigned int foundEntry;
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
            if (!(D_00499C81_4508[pathChar] & 2)) upperChar = pathChar;
            *bufCursor = upperChar;
        }
        pathCursor++;
        bufCursor++;
    }
    *bufCursor = 0;
    key = CDVD_hashname_4508(buf, CDVD_state_4508[6]);
    foundEntry = bsearch_4508(&key, CDVD_state_4508[14], CDVD_state_4508[1], FILESYS_cdSettings_4508[1] + 0xC, fi_cmp_4508);
#ifdef HOST
    PlatFileLogLookup(buf, foundEntry != 0); // PORT: the host's file-access log (include/plat/cdfs.h)
#endif /* HOST */
    if (foundEntry == 0) {
        *out = 0;
        return 0;
    }
    *out = (foundEntry - CDVD_state_4508[14]) / (unsigned)(FILESYS_cdSettings_4508[1] + 0xC) + 1;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_startRead);
#ifdef SKIP_ASM
/* The CD state, CDVD_state, whose +0x20 is the read request; the file table and the one-sector buffer follow it. */
struct CdState_4648 {
    int flags;
    int f4;
    int f8;
    int sema;
    int state;
    int cached;                 /* the sector in the sector buffer */
    int pad18;
    char mode[4];
    struct CdRead_3758 req;
    char *files;
    char *sector;
};
extern struct CdState_4648 CDVD_state_4648 __asm__("CDVD_state");
extern int CDVD_fileEntryExtra;
extern void *MEM_copy_4648(void *, void *, int) __asm__("MEM_copy");
struct CdFile_4648 {
    int name;
    int lba;
    int size;
};

int CDVD_startRead_impl(int fileIndex, char *dst, int ofs, int len) __asm__("CDVD_startRead");

// FAKEMATCH: `else { int whole = len; len = whole; }` where the arm needs nothing; plain form 91.76%. It keeps
// the branch of the minimum until gcse has shared `ofs + 0x7FF`, and changes nothing.
/**
 * Starts the read of a part of a disc file; returns the bytes it will read (at most to the file's end).
 *
 * The CD reads whole 2048-byte sectors to a 64-byte aligned address, so the read is cut in pieces: a piece that starts
 * inside a sector, is shorter than one or has an unaligned target goes sector by sector through the sector buffer
 * (flag 1), the rest straight to @p dst. When the first sector is already in the buffer (CDVD_state +0x14) it is copied
 * at once, and if that was all the command is complete (iFILESYS_CommandCompleteCallback). Otherwise the state's flags
 * 0xA and state 3 are set and the CD thread's semaphore is signalled.
 *
 * @param fileIndex  the 1-based entry of the disc file table
 * @param dst  the target
 * @param ofs  where in the file to start
 * @param len  the bytes wanted
 * @return the bytes that are read
 */
int CDVD_startRead_impl(int fileIndex, char *dst, int ofs, int len) {
    struct CdRead_3758 *req;
    struct CdFile_4648 *file;
    int avail;

    file = (struct CdFile_4648 *)(CDVD_state_4648.files + (fileIndex - 1) * (CDVD_fileEntryExtra + 0xC));
    avail = file->size - ofs;
    req = &CDVD_state_4648.req;
    if (avail < len) {
        len = avail;
    } else {
        int whole = len;
        len = whole;
    }
    req->ofs = ofs % 0x800;
    req->buf = dst;
    if (req->ofs != 0) {
        CDVD_state_4648.flags |= 1;
        req->count = 1;
        req->left = (req->ofs + len > 0x800) ? 0x800 - req->ofs : len;
    } else if (len < 0x800) {
        req->count = 1;
        CDVD_state_4648.flags |= 1;
        req->left = len;
    } else if ((int)dst & 0x3F) {
        req->count = 1;
        CDVD_state_4648.req.left = 0x800;
        CDVD_state_4648.flags |= 1;
    } else {
        CDVD_state_4648.flags &= ~1;
        req->left = len & ~0x7FF;
        req->count = req->left / 0x800;
    }
    req->rest = len - req->left;
    req->lba = file->lba + ofs / 0x800;
    if (req->lba == CDVD_state_4648.cached && req->left <= 0x800) {
        MEM_copy_4648(req->buf, CDVD_state_4648.sector + req->ofs, req->left);
        if (req->rest > 0) {
            req->ofs = 0;
            req->buf += req->left;
            req->lba++;
            if (req->rest < 0x800) {
                req->count = 1;
                CDVD_state_4648.flags |= 1;
                req->left = req->rest;
            } else if ((int)req->buf & 0x3F) {
                CDVD_state_4648.flags |= 1;
                req->count = 1;
                req->left = 0x800;
            } else {
                req->left = req->rest & ~0x7FF;
                CDVD_state_4648.flags &= ~1;
                req->count = req->left / 0x800;
            }
            req->rest -= req->left;
        } else {
            CDVD_state_4648.flags &= ~2;
            iFILESYS_CommandCompleteCallback(1);
            return len;
        }
    }
    CDVD_state_4648.flags |= 0xA;
    CDVD_state_4648.state = 3;
    SignalSema(CDVD_state_4648.sema);
    return len;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_readFileEntry);
#ifdef SKIP_ASM
/**
 * Reads one entry of the disc file table by its 1-based number.
 *
 * Entries sit in the table CDVD_fileTable, each FILESYS_cdSettings[1] + 12 bytes: +4 the start sector, +8 the size,
 * then the stored name (FILESYS_cdSettings[1] bytes, copied with strncpy). Every output pointer may be 0.
 * FILEDEV_getsize calls it for the size of an open disc file (device 1) and FILEDEV_getstartsector for its start
 * sector.
 *
 * @param fileIndex  the 1-based entry number
 * @param nameOut  receives the stored name, or 0
 * @param sizeOut  receives the size (+8), or 0
 * @param sectorOut  receives the start sector (+4), or 0
 * @return the entry's size (+8)
 */
int CDVD_readFileEntry(int fileIndex, char *nameOut, int *sizeOut, int *sectorOut) {
    char *entry;
    entry = CDVD_fileTable[0] + (fileIndex - 1) * (FILESYS_cdSettings[1] + 0xC);
    if (nameOut != 0) {
        strncpy(nameOut, entry + 0xC, FILESYS_cdSettings[1]);
    }
    if (sizeOut != 0) {
        *sizeOut = *(int *)(entry + 8);
    }
    if (sectorOut != 0) {
        *sectorOut = *(int *)(entry + 4);
    }
    return *(int *)(entry + 8);
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/cdvdfs", CDVD_findFileEntry);
#ifdef SKIP_ASM
extern int CDVD_findFileNumber(int, int, int *);
extern int CDVD_fileTable_9C78[] __asm__("CDVD_fileTable");

/**
 * Returns the disc file-table entry for a path, or 0 when the table has none.
 *
 * Finds the entry number with CDVD_findFileNumber and turns it into a pointer into CDVD_fileTable (entries of
 * FILESYS_cdSettings[1] + 12 bytes).
 *
 * @param filePath  the file path
 * @return the entry (start sector at +4, size at +8, name at +0xC), or 0
 */
int CDVD_findFileEntry(int filePath) {
    int entryNumber;
    int entry;

    if (CDVD_findFileNumber(filePath, 0, &entryNumber) == 0) {
        entry = 0;
    } else {
        entry = CDVD_fileTable_9C78[0] + (entryNumber - 1) * (FILESYS_cdSettings[1] + 0xC);
    }
    return entry;
}
#endif
