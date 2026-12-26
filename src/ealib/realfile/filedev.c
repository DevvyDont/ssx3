#include "common.h"
#include "ealib/filesys.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "sce/sifdev.h"
#include "libc.h"

#ifdef SKIP_ASM
struct G_IFS { char pad[0x10]; volatile int busy; char pad2[0x10]; struct FILEOPERATION_def *cur; };

extern void iFILESYS_ExecCommand_IFS(int) __asm__("iFILESYS_ExecCommand");
extern struct G_IFS gFileDevice_IFS __asm__("gFileDevice");
void iFILESYS_CommandCompleteCallback(int ok);
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_init);
#ifdef SKIP_ASM
extern void SYNCTASK_add_view(void (*)(void), int, int) __asm__("SYNCTASK_add");
extern void FILEDEV_readexec(void);
extern int currentfilesystem_3020[] __asm__("currentfilesystem");

/**
 * Starts the file device layer: clears the device flags (availablefilesystems), adds the host read task FILEDEV_readexec as a sync
 * task and marks the host device available (flag 2); with a disc it also marks the disc (flag 1) and makes it the
 * default device (currentfilesystem = 1), otherwise the host is the default (2). The first argument is not used.
 *
 * @param maxOpenFiles  the maximum open files (unused)
 * @param discAvail  nonzero when the CD file table was built
 */
void FILEDEV_init(int maxOpenFiles, int discAvail) {
    int temp_3;

    availablefilesystems[0] = 0;
    SYNCTASK_add_view(FILEDEV_readexec, 0, 0);
    temp_3 = availablefilesystems[0];
    availablefilesystems[0] = temp_3 | 2;
    if (discAvail != 0) {
        availablefilesystems[0] = temp_3 | 3;
        currentfilesystem_3020[0] = 1;
        return;
    }
    currentfilesystem_3020[0] = 2;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_resolvename);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/* gFileSysOpts: the file system's settings (0x24 bytes: FILESYS_getopts hands out a copy, FILESYS_setopts takes one).
   Field names are their offsets; f04 / f08 are also reached through their own splat symbols. */
/* built-in file table entry (f20) */
extern char *REAL_filedevice;
extern int strncmp_3098(char *, char *, int) __asm__("strncmp");
extern char *strcat_view(char *, char *) __asm__("strcat");
extern int currentfilesystem;

void FILEDEV_resolvename_i(char *path, char *out, int *kind) __asm__("FILEDEV_resolvename");
/**
 * Turns a file name into a device path and says which device it is on (1 disc, 2 host).
 *
 * The default device is currentfilesystem. A name with a ':' must start with "cd:" (disc; the prefix is dropped) or the host
 * root REAL_filedevice ("host0:", host; dropped too); any other prefix is refused (empty @p out) on a disc default, or
 * unless its third character is the ':'. Host paths get the host root back in front; a name not starting with '\\', '/'
 * or '~' gets the current directory (currentdirectory, set by FILESYS_setcurrentpath) in front. Backslashes become slashes. Quirk: a
 * refused name returns before @p kind is written, so the caller's value stays uninitialised.
 *
 * @param path  the file name
 * @param out  receives the device path (256 bytes)
 * @param kind  receives the device, or 0
 */
void FILEDEV_resolvename_i(char *path, char *out, int *kind) {
    int k;
    out[0] = 0;
    k = currentfilesystem;
    if (strchr(path, 58) != 0) {
        int n = strlen(REAL_filedevice);
        if (strncmp_3098(path, CDdevicename, 3) == 0) {
            k = 1;
            path += 3;
        } else if (strncmp_3098(path, REAL_filedevice, n) == 0) {
            path += n;
            k = 2;
        } else {
            if (currentfilesystem == 1) return;
            if (path[2] != 58) return;
        }
    }
    if (k == 2) {
        strcat_view(out, REAL_filedevice);
    }
    if (path[0] != 92 && path[0] != 47 && path[0] != 0x7E) {
        strcat_view(out, currentdirectory);
    }
    strcat_view(out, path);
    for (; *out != 0; out++) {
        if (*out == 92) {
            *out = 47;
        }
    }
    if (kind != 0) {
        *kind = k;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_open);
#ifdef SKIP_ASM
extern void FILEDEV_resolvename(int, char *, int *);
extern int CDVD_findFileNumber_3208(char *, int, int *) __asm__("CDVD_findFileNumber");

/**
 * Opens a file on its device; returns 1 with the device handle (device in the top byte, 1 disc or 2 host) in
 * @p out, or 0.
 *
 * The name is resolved by FILEDEV_resolvename. Disc files are looked up in the CD file table (CDVD_findFileNumber). Host files are
 * opened by open mode (flags & 7): 1 read-only (1), 0 read-write appending (0x103), 2 read-write creating (0x203), 6
 * read-write creating and truncating (0x603); any other mode gives -1.
 *
 * @param path  the file name
 * @param flags  the open flags
 * @param out  receives the device handle
 * @return 1 when it opened, else 0
 */
int FILEDEV_open(int path, unsigned int flags, int *out) {
    char buf[256];
    int kind;
    int mode, fd;

    FILEDEV_resolvename(path, buf, &kind);
    if (kind == 1) {
        if (CDVD_findFileNumber_3208(buf, flags, out) == 0) {
            return 0;
        }
        *out = 0x01000000 | *out;
        return 1;
    }
    if (kind == 2) {
        switch (flags & 7) {
        case 1:
            mode = 1;
            break;
        case 0:
            mode = 259;
            break;
        case 2:
            mode = 515;
            break;
        case 6:
            mode = 1539;
            break;
        default:
            *out = -1;
            return 0;
        }
        fd = sceOpen(buf, mode);
        *out = fd;
        if (fd >= 0) {
            *out = fd | (kind << 24);
            return 1;
        }
        *out = 0;
        return 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_close);
#ifdef SKIP_ASM
/**
 * Closes a device handle: a host file is closed (forgetting it as the last-read file FILEDEV_lasthandle); disc handles need
 * nothing. Returns 0.
 *
 * @param fsHandle  the device handle
 * @return 0
 */
int FILEDEV_close(int fsHandle) {
    int fileDesc;
    int temp_5;

    temp_5 = fsHandle >> 0x18;
    fileDesc = fsHandle & 0xFFFFFF;
    if (temp_5 == 2) {
        sceClose(fileDesc);
        if (FILEDEV_lasthandle[0] == fileDesc) {
            FILEDEV_lasthandle[0] = -1;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_readreq);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct S_3350 { int a, b, c, d, e; };
extern volatile struct S_3350 gHarddriveReadRequest_3350 __asm__("gHarddriveReadRequest");

/**
 * Starts a read on a device handle. A disc read goes to CDVD_startRead with the same buffer, offset and count (retail
 * leaves them in $a1-$a3) and its result is returned. A host read is only recorded (gHarddriveReadRequest) for the
 * sync task FILEDEV_readexec, which does it and completes the command; returns 1.
 *
 * @param fsHandle  the device handle
 * @param buffer  the destination
 * @param fileOffset  the file offset
 * @param byteCount  the byte count
 * @return 1 for a host read, else the disc read's result
 */
int FILEDEV_readreq(int fsHandle, int buffer, int fileOffset, int byteCount) {
    int lo = fsHandle & 0xFFFFFF;
    if ((fsHandle >> 24) == 1) {
        return CDVD_startRead(lo, buffer, fileOffset, byteCount);
    }
    gHarddriveReadRequest_3350.a = 1;
    gHarddriveReadRequest_3350.b = lo;
    gHarddriveReadRequest_3350.c = buffer;
    gHarddriveReadRequest_3350.d = fileOffset;
    gHarddriveReadRequest_3350.e = byteCount;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_readexec);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int FILEDEV_lasthandle_33B0 __asm__("FILEDEV_lasthandle");

int FILEDEV_readexec_i(void) __asm__("FILEDEV_readexec");
/**
 * Sync task of the host device: does the read FILEDEV_readreq recorded. It seeks unless the file and offset are where the
 * last read ended (FILEDEV_lasthandle, FILEDEV_lastReadEnd), reads, remembers the new position and completes the command
 * (iFILESYS_CommandCompleteCallback, success when every byte was read). Returns 0.
 *
 * @return 0
 */
int FILEDEV_readexec_i(void) {
    int bytesRead;
    int ok;
    if (gHarddriveReadRequest_3350.a != 0) {
        if (FILEDEV_lasthandle_33B0 != gHarddriveReadRequest_3350.b
            || FILEDEV_lastReadEnd != gHarddriveReadRequest_3350.d) {
            sceLseek(gHarddriveReadRequest_3350.b, gHarddriveReadRequest_3350.d, 0);
        }
        bytesRead = sceRead(gHarddriveReadRequest_3350.b, gHarddriveReadRequest_3350.c, gHarddriveReadRequest_3350.e);
        ok = bytesRead == gHarddriveReadRequest_3350.e;
        FILEDEV_lasthandle_33B0 = gHarddriveReadRequest_3350.b;
        FILEDEV_lastReadEnd = gHarddriveReadRequest_3350.d + gHarddriveReadRequest_3350.e;
        gHarddriveReadRequest_3350.a = 0;
        iFILESYS_CommandCompleteCallback(ok);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_write);
#ifdef SKIP_ASM
/**
 * Writes to a host file: seeks to @p offset, writes and completes the command as a success
 * (iFILESYS_CommandCompleteCallback(1)) whatever happened. Returns 0. Quirk: the remembered read position (FILEDEV_lasthandle,
 * FILEDEV_lastReadEnd) is not cleared, so a later read of the same file at that position skips its seek and reads after the
 * written data.
 *
 * @param handle  the device handle
 * @param buffer  the data
 * @param offset  the file offset
 * @param size  the byte count
 * @return 0
 */
int FILEDEV_write(int handle, int buffer, int offset, int size) {
    int fileDesc = handle & 0xFFFFFF;
    sceLseek(fileDesc, offset, 0);
    sceWrite(fileDesc, buffer, size);
    iFILESYS_CommandCompleteCallback(1);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_getsize);
#ifdef SKIP_ASM
/**
 * Returns the size of an open file: a disc file's from the CD file table (CDVD_readFileEntry), a host file's by seeking to
 * its end.
 *
 * @param handle  the device handle
 * @return the size in bytes
 */
int FILEDEV_getsize(int handle) {
    int temp_4;
    int size;

    temp_4 = handle & 0xFFFFFF;
    if ((handle >> 0x18) == 1) {
        size = CDVD_readFileEntry(temp_4, 0, 0, 0);
    } else {
        size = sceLseek(temp_4, 0, 2);
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_getstartsector);
#ifdef SKIP_ASM
/**
 * Returns the start sector of an open disc file (from the CD file table, CDVD_readFileEntry), or 0 for a host file.
 *
 * @param handle  the device handle
 * @return the sector, or 0
 */
int FILEDEV_getstartsector(int handle) {
    int startSector;
    int idx = handle & 0xFFFFFF;

    if ((handle >> 24) == 1) {
        CDVD_readFileEntry(idx, 0, 0, &startSector);
    } else {
        startSector = 0;
    }
    return startSector;
}
#endif
