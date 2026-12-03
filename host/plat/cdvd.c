// Host platform layer: plat/fs, the CD/DVD drive (libcdvd) over the user's own disc image (notes/port/PLATFORM.md).
//
// The game's RealCore CDVD_ / FILEDEV_ / FILESYS_ code stays as it is: it reads the disc by sector (LSN) and parses
// the ISO 9660 directory itself. So the host drive is the image file: sector n is the 2048 bytes at n * 2048. The
// image is the user's ISO, opened read-only from the path in the SSX3_ISO environment variable; nothing is copied.
// A read completes inside sceCdRead and its callback (sceCdCallback: CDVD_wakeReader) runs as an interrupt at the next
// scheduling point (HostRaiseInterrupt), after the caller has marked the read as in flight.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "eekernel.h"
#include "hostlog.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define SECTOR 2048
#define SCECD_FUNC_READ 1          // the callback's argument for a finished read
#define SCECD_COMPLETE 2           // sceCdDiskReady: ready
#define SCECD_PS2DVD 0x14          // sceCdGetDiskType: a PS2 DVD

static int gIso = -1;
static void (*gCallback)(int);
static int gError;

static int Iso(void)
{
    if (gIso < 0) {
        const char* path = getenv("SSX3_ISO");
        if (!path || !*path)
            HostFatal("cdvd", "set SSX3_ISO to the path of your own SSX 3 (NTSC-U) disc image");
        gIso = open(path, O_RDONLY | O_CLOEXEC);
        if (gIso < 0)
            HostFatal("cdvd", "cannot open %s: %s", path, strerror(errno));
        HostLog("cdvd", "disc image %s", path);
    }
    return gIso;
}

/** sceCdInit(mode): 0 / 1 initialise (the image opens on first use), 5 shuts down. */
int sceCdInit(int mode)
{
    (void)mode;
    return 1;
}

/** sceCdMmode(media): the media type to expect (2: DVD). The image is what it is. */
int sceCdMmode(int media)
{
    (void)media;
    return 1;
}

/** sceCdDiskReady(mode): always ready. */
int sceCdDiskReady(int mode)
{
    (void)mode;
    Iso();
    return SCECD_COMPLETE;
}

/** sceCdGetDiskType: a PS2 DVD. */
int sceCdGetDiskType(void)
{
    return SCECD_PS2DVD;
}

/**
 * sceCdGetToc(toc): the disc's table of contents (1024 bytes for a DVD). CDVD_initFileSystem reads it and never looks
 * at it; a DVD's TOC is not in the image, so it is zeros.
 */
int sceCdGetToc(unsigned char* toc)
{
    memset(toc, 0, 1024);
    return 1;
}

/**
 * sceCdRead(lsn, sectors, buf, mode): reads @p sectors sectors from sector @p lsn into @p buf, at once. Returns 1 (the
 * command was accepted); the error code (sceCdGetError) says whether it read them all. The completion callback runs at
 * the next scheduling point.
 */
int sceCdRead(unsigned int lsn, unsigned int sectors, void* buf, void* mode)
{
    size_t want = (size_t)sectors * SECTOR;
    ssize_t got;
    (void)mode;
    got = pread(Iso(), buf, want, (off_t)lsn * SECTOR);
    if (getenv("SSX3_TRACE_CD"))
        HostLog("cdvd", "read %u at %d -> %p (from %p)", sectors, (int)lsn, buf, __builtin_return_address(0));
    gError = got == (ssize_t)want ? 0 : 0x32;   // SCECdErREAD
    if (gError)
        HostLog("cdvd", "read of %u sectors at LSN %d (called from %p): %s", sectors, (int)lsn,
                __builtin_return_address(0), got < 0 ? strerror(errno) : "short");
    if (gCallback)
        HostRaiseInterrupt(gCallback, SCECD_FUNC_READ);
    return 1;
}

/** sceCdSync(mode): 0, nothing is ever in flight (blocking and non-blocking alike). */
int sceCdSync(int mode)
{
    (void)mode;
    return 0;
}

/** sceCdGetError: the last read's error (0: none). */
int sceCdGetError(void)
{
    return gError;
}

/** sceCdCallback(fn): sets the completion callback and returns the previous one. */
void* sceCdCallback(void (*fn)(int))
{
    void (*old)(int) = gCallback;
    gCallback = fn;
    return (void*)old;
}

/** sceCdInitEeCB(priority, stack, size): the SDK's callback thread. The host runs callbacks as interrupts instead. */
int sceCdInitEeCB(int priority, void* stack, int size)
{
    (void)priority;
    (void)stack;
    (void)size;
    return 1;
}

static unsigned char Bcd(int v)
{
    return (unsigned char)(((v / 10) << 4) | (v % 10));
}

/**
 * sceCdReadClock(clock): the real-time clock as sceCdCLOCK {stat, second, minute, hour, pad, day, month, year}, in
 * BCD. The PS2's RTC keeps Japan time (UTC+9), so this does too; libscf's converters (scf.c) give UTC or local time.
 */
int sceCdReadClock(unsigned char* clock)
{
    time_t now = time(NULL) + 9 * 3600;
    struct tm tm;
    gmtime_r(&now, &tm);
    clock[0] = 0;
    clock[1] = Bcd(tm.tm_sec);
    clock[2] = Bcd(tm.tm_min);
    clock[3] = Bcd(tm.tm_hour);
    clock[4] = 0;
    clock[5] = Bcd(tm.tm_mday);
    clock[6] = Bcd(tm.tm_mon + 1);
    clock[7] = Bcd(tm.tm_year % 100);
    return 1;
}

/** sceCdTrayReq(request, change): the tray never opens. */
int sceCdTrayReq(int request, unsigned int* change)
{
    (void)request;
    if (change)
        *change = 0;
    return 1;
}

/** sceCdPOffCallback(fn, arg): the console's power-off button; the host has none. */
void* sceCdPOffCallback(void (*fn)(void*), void* arg)
{
    (void)fn;
    (void)arg;
    return NULL;
}

/** sceFsReset: resets the IOP file system client. Nothing to reset. */
void sceFsReset(void)
{
}
