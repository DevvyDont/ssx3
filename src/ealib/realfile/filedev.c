#include "common.h"
#include "ealib/threads.h"
#include "ealib/filesys.h"
#include "ealib/cdvd.h"
#include "ealib/ealib.h"
#include "sce/sifdev.h"
#include "libc.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_init);
#ifdef SKIP_ASM
// Starts the file device layer: clears the device flags (availablefilesystems), adds the host read task
// FILEDEV_readexec as a sync task and marks the host device available (flag 2); with a disc it also marks the disc
// (flag 1) and makes it the default device (currentfilesystem = kFILEDEV_DISC), otherwise the host is the default (2).
void FILEDEV_init(int maxOpenFiles, int discAvail) {
    int systems;

    availablefilesystems = 0;
    SYNCTASK_add(FILEDEV_readexec, 0, 0);
    systems = availablefilesystems;
    availablefilesystems = systems | kFILEDEV_HOST;
    if (discAvail != 0) {
        availablefilesystems = systems | (kFILEDEV_DISC | kFILEDEV_HOST);
        currentfilesystem = kFILEDEV_DISC;
        return;
    }
    currentfilesystem = kFILEDEV_HOST;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_resolvename);
#ifdef SKIP_ASM
// Turns a file name into a device path and says which device it is on (1 disc, 2 host).
void FILEDEV_resolvename(char *path, char *out, int *kind) {
    int k;
    out[0] = 0;
    k = currentfilesystem;
    if (strchr(path, ':') != 0) {
        int n = strlen(REAL_filedevice);
        if (strncmp(path, CDdevicename, 3) == 0) {
            k = kFILEDEV_DISC;
            path += 3;
        } else if (strncmp(path, REAL_filedevice, n) == 0) {
            path += n;
            k = kFILEDEV_HOST;
        } else {
            if (currentfilesystem == kFILEDEV_DISC) return;
            if (path[2] != ':') return;
        }
    }
    if (k == kFILEDEV_HOST) {
        strcat(out, REAL_filedevice);
    }
    if (path[0] != '\\' && path[0] != '/' && path[0] != '~') {
        strcat(out, currentdirectory);
    }
    strcat(out, path);
    for (; *out != 0; out++) {
        if (*out == '\\') {
            *out = '/';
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
// Opens a file on its device; returns 1 with the device handle (device in the top byte, 1 disc or 2 host) in out, or
// 0.
int FILEDEV_open(char *path, unsigned int flags, int *out) {
    char buf[256];
    int kind;
    int mode, fd;

    FILEDEV_resolvename(path, buf, &kind);
    if (kind == kFILEDEV_DISC) {
        if (CDVD_findFileNumber(buf, flags, out) == 0) {
            return 0;
        }
        *out = (kFILEDEV_DISC << 24) | *out;
        return 1;
    }
    if (kind == kFILEDEV_HOST) {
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
// Closes a device handle: a host file is closed (forgetting it as the last-read file FILEDEV_lasthandle); disc
// handles need nothing.
int FILEDEV_close(int fsHandle) {
    int fileDesc;
    int device;

    device = fsHandle >> 24;
    fileDesc = fsHandle & 0xFFFFFF;
    if (device == kFILEDEV_HOST) {
        sceClose(fileDesc);
        if (FILEDEV_lasthandle == fileDesc) {
            FILEDEV_lasthandle = -1;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_readreq);
#ifdef SKIP_ASM
// The host's one read, which FILEDEV_readexec does (name of the type and its members ours).
extern volatile struct HARDDRIVEREAD {
    int pending;
    int fd;
    void *buffer;
    int offset;
    int bytes;
} gHarddriveReadRequest;

// Starts a read on a device handle.
int FILEDEV_readreq(int fsHandle, void *buffer, int fileOffset, int byteCount) {
    int lo = fsHandle & 0xFFFFFF;
    if ((fsHandle >> 24) == kFILEDEV_DISC) {
        return CDVD_startRead(lo, buffer, fileOffset, byteCount);
    }
    gHarddriveReadRequest.pending = 1;
    gHarddriveReadRequest.fd = lo;
    gHarddriveReadRequest.buffer = buffer;
    gHarddriveReadRequest.offset = fileOffset;
    gHarddriveReadRequest.bytes = byteCount;
    return 1;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_readexec);
#ifdef SKIP_ASM
// Sync task of the host device: does the read FILEDEV_readreq recorded.
int FILEDEV_readexec(int mode, int late) {
    int bytesRead;
    int ok;
    if (gHarddriveReadRequest.pending != 0) {
        if (FILEDEV_lasthandle != gHarddriveReadRequest.fd
            || FILEDEV_lastReadEnd != gHarddriveReadRequest.offset) {
            sceLseek(gHarddriveReadRequest.fd, gHarddriveReadRequest.offset, 0);
        }
        bytesRead = sceRead(gHarddriveReadRequest.fd, (int)gHarddriveReadRequest.buffer, gHarddriveReadRequest.bytes);
        ok = bytesRead == gHarddriveReadRequest.bytes;
        FILEDEV_lasthandle = gHarddriveReadRequest.fd;
        FILEDEV_lastReadEnd = gHarddriveReadRequest.offset + gHarddriveReadRequest.bytes;
        gHarddriveReadRequest.pending = 0;
        iFILESYS_CommandCompleteCallback(ok);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_write);
#ifdef SKIP_ASM
// Writes to a host file: seeks to offset, writes and completes the command as a success
// (iFILESYS_CommandCompleteCallback(1)) whatever happened.
int FILEDEV_write(int handle, void *buffer, int offset, int size) {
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
// Returns the size of an open file: a disc file's from the CD file table (CDVD_readFileEntry), a host file's by
// seeking to its end.
int FILEDEV_getsize(int handle) {
    int file;
    int size;

    file = handle & 0xFFFFFF;
    if ((handle >> 24) == kFILEDEV_DISC) {
        size = CDVD_readFileEntry(file, 0, 0, 0);
    } else {
        size = sceLseek(file, 0, 2);
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realfile/filedev", FILEDEV_getstartsector);
#ifdef SKIP_ASM
// Returns the start sector of an open disc file (from the CD file table, CDVD_readFileEntry), or 0 for a host file.
int FILEDEV_getstartsector(int handle) {
    int startSector;
    int idx = handle & 0xFFFFFF;

    if ((handle >> 24) == kFILEDEV_DISC) {
        CDVD_readFileEntry(idx, 0, 0, &startSector);
    } else {
        startSector = 0;
    }
    return startSector;
}
#endif
