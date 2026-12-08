// Host platform layer: plat/fs, the CD/DVD drive (libcdvd) over the user's own disc image (docs/port/PLATFORM.md).
//
// The game's RealCore CDVD_ / FILEDEV_ / FILESYS_ code stays as it is: it reads the disc by sector (LSN) and parses
// the ISO 9660 directory itself. So the host drive is the image file: sector n is the 2048 bytes at n * 2048. The
// image is the user's ISO, opened read-only from the path in the SSX3_ISO environment variable; nothing is copied.
// A read completes inside sceCdRead and its callback (sceCdCallback: CDVD_wakeReader) runs as an interrupt at the next
// scheduling point (HostRaiseInterrupt), after the caller has marked the read as in flight.
// Round T0a: sectors from PlatOverlayBase() on are the file overlay's (plat/overlay.c: mounted host files, which the
// game's file table lists as extents past the image's end); they are read the same way, so they complete alike.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE
#define _FILE_OFFSET_BITS 64    // a DVD image passes 2 GB: i386's default 32-bit off_t made the movies' reads EINVAL

#ifdef _WIN32
#define _POSIX_THREAD_SAFE_FUNCTIONS 200112L   // mingw time.h: gmtime_r / localtime_r
#endif
#include "arena.h"
#include "eekernel.h"
#include "hostlog.h"
#include "logfile.h"
#include "overlay.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#define SECTOR 2048
#define SCECD_FUNC_READ 1          // the callback's argument for a finished read
#define SCECD_COMPLETE 2           // sceCdDiskReady: ready
#define SCECD_PS2DVD 0x14          // sceCdGetDiskType: a PS2 DVD

#ifdef _WIN32
static HANDLE gIso = INVALID_HANDLE_VALUE;
#else
static int gIso = -1;
#endif
static void (*gCallback)(int);
static int gError;

/** Opens the image once (the path in SSX3_ISO; from WSL, WSLENV=SSX3_ISO/p passes it translated). */
static void Iso(void)
{
    const char* path;
#ifdef _WIN32
    if (gIso != INVALID_HANDLE_VALUE)
        return;
#else
    if (gIso >= 0)
        return;
#endif
    path = getenv("SSX3_ISO");
    if (!path || !*path)
        HostFatal("cdvd", "set SSX3_ISO to the path of your own SSX 3 (NTSC-U) disc image");
#ifdef _WIN32
    gIso = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (gIso == INVALID_HANDLE_VALUE)
        HostFatal("cdvd", "cannot open %s: error %lu", path, (unsigned long)GetLastError());
#else
    gIso = open(path, O_RDONLY | O_CLOEXEC);
    if (gIso < 0)
        HostFatal("cdvd", "cannot open %s: %s", path, strerror(errno));
#endif
    PlatLogScrubAdd(path, "<disc>");    // round HD: the log file never names it (logfile.h)
    HostLog("cdvd", "disc image %s", path);
}

/** Reads @p size bytes at byte @p offset of the image (positional: the reader thread and the trace share it). */
static long ReadAt(void* buf, unsigned int size, unsigned long long offset)
{
#ifdef _WIN32
    OVERLAPPED ov;
    DWORD got = 0;
    Iso();
    memset(&ov, 0, sizeof ov);
    ov.Offset = (DWORD)offset;
    ov.OffsetHigh = (DWORD)(offset >> 32);
    if (!ReadFile(gIso, buf, size, &got, &ov))
        return -1;
    return (long)got;
#else
    Iso();
    return (long)pread(gIso, buf, size, (off_t)offset);
#endif
}

/** The image's size in sectors (plat/overlay.c starts its extents past it). */
unsigned int PlatCdImageSectors(void)
{
#ifdef _WIN32
    LARGE_INTEGER size;
    Iso();
    if (!GetFileSizeEx(gIso, &size))
        return 0;
    return (unsigned int)(size.QuadPart / SECTOR);
#else
    struct stat st;
    Iso();
    if (fstat(gIso, &st) != 0)
        return 0;
    return (unsigned int)(st.st_size / SECTOR);
#endif
}

// SSX3_TRACE_CD: a trace of the disc reads, each named by the ISO 9660 file that holds it (1: every read; 2: a read
// whose file differs from the previous read's). The names come from the image's own directory, walked once.
#define MAX_TRACE_FILES 4096

struct TraceFile {
    unsigned int lsn, sectors;
    char path[96];
};

static struct TraceFile* gTraceFiles;      // MAX_TRACE_FILES entries (416 KB) on the heap, not in .bss (round B2)
static int gTraceCount;

static unsigned int Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

static void TraceWalk(unsigned int lsn, unsigned int size, const char* dir, int depth)
{
    unsigned char* buf = malloc(size);
    unsigned int at = 0;

    if (!buf || ReadAt(buf, size, (unsigned long long)lsn * SECTOR) != (long)size || depth > 8) {
        free(buf);
        return;
    }
    while (at < size) {
        unsigned char len = buf[at];
        if (len == 0) {                 // records never cross a sector: skip to the next one
            at = (at / SECTOR + 1) * SECTOR;
            continue;
        }
        unsigned char nameLen = buf[at + 32];
        const char* name = (const char*)&buf[at + 33];
        if (!(nameLen == 1 && (name[0] == 0 || name[0] == 1)) && gTraceCount < MAX_TRACE_FILES) {
            struct TraceFile* f = &gTraceFiles[gTraceCount];
            snprintf(f->path, sizeof f->path, "%s\\%.*s", dir, nameLen, name);
            char* semi = strchr(f->path, ';');
            if (semi)
                *semi = 0;
            f->lsn = Le32(&buf[at + 2]);
            f->sectors = (Le32(&buf[at + 10]) + SECTOR - 1) / SECTOR;
            if (buf[at + 25] & 2) {     // a directory
                char sub[96];
                snprintf(sub, sizeof sub, "%s", f->path);
                TraceWalk(f->lsn, Le32(&buf[at + 10]), sub, depth + 1);
            } else {
                gTraceCount++;
            }
        }
        at += len;
    }
    free(buf);
}

long PlatCdReadPath(const char* path, unsigned int at, void* buf, unsigned int n, unsigned int* size)
{
    unsigned char pvd[SECTOR];
    unsigned int lsn, len;
    const char* p = path;

    if (ReadAt(pvd, SECTOR, 16ull * SECTOR) != SECTOR || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5))
        return -1;
    lsn = Le32(pvd + 156 + 2);
    len = Le32(pvd + 156 + 10);
    while (*p) {                        // one directory level a step: find the component in the directory's records
        const char* end = strchr(p, '/');
        size_t plen = end ? (size_t)(end - p) : strlen(p);
        unsigned char* dir = malloc(len);
        unsigned int off = 0, found = 0;
        if (!dir || ReadAt(dir, len, (unsigned long long)lsn * SECTOR) != (long)len) {
            free(dir);
            return -1;
        }
        while (off < len && !found) {
            unsigned char rl = dir[off], nl;
            if (rl == 0) {              // records never cross a sector
                off = (off / SECTOR + 1) * SECTOR;
                continue;
            }
            nl = dir[off + 32];
            size_t k = 0;
            while (k < plen && k < nl && toupper(dir[off + 33 + k]) == toupper((unsigned char)p[k]))
                k++;
            if (k == plen && (nl == plen || dir[off + 33 + plen] == ';')) {
                lsn = Le32(&dir[off + 2]);
                len = Le32(&dir[off + 10]);
                found = 1;
            }
            off += rl;
        }
        free(dir);
        if (!found)
            return -1;
        p += plen;
        while (*p == '/')
            p++;
    }
    if (size)
        *size = len;
    if (at >= len || n == 0)
        return 0;
    if (n > len - at)
        n = len - at;
    return ReadAt(buf, n, (unsigned long long)lsn * SECTOR + at) == (long)n ? (long)n : -1;
}

static const char* TraceName(unsigned int lsn, unsigned int* offset)
{
    static int walked;
    int mount;
    const char* mounted = PlatOverlayName(lsn, offset, &mount);
    if (mounted)
        return mounted;
    if (!walked) {
        unsigned char pvd[SECTOR];
        walked = 1;
        gTraceFiles = calloc(MAX_TRACE_FILES, sizeof *gTraceFiles);
        if (gTraceFiles && ReadAt(pvd, SECTOR, 16ull * SECTOR) == SECTOR && memcmp(pvd + 1, "CD001", 5) == 0)
            TraceWalk(Le32(pvd + 156 + 2), Le32(pvd + 156 + 10), "", 0);
        HostLog("cdvd", "trace: %d files on the disc", gTraceCount);
    }
    for (int i = 0; i < gTraceCount; i++) {
        if (lsn >= gTraceFiles[i].lsn && lsn < gTraceFiles[i].lsn + gTraceFiles[i].sectors) {
            *offset = lsn - gTraceFiles[i].lsn;
            return gTraceFiles[i].path;
        }
    }
    *offset = lsn;
    return "(no file)";
}

/** The file-access log's read line (overlay.h): the file and the sectors, as the trace names them. */
static void FileLogRead(unsigned int lsn, unsigned int sectors)
{
    char path[96];
    unsigned int offset;
    int mount = 0;
    const char* name;
    if (!PlatFileLogOn())
        return;
    name = PlatOverlayName(lsn, &offset, &mount);
    if (!name)
        name = TraceName(lsn, &offset);
    snprintf(path, sizeof path, "%s", name);
    for (char* p = path; *p; p++)
        if (*p == '\\')
            *p = '/';
    if (mount)
        PlatFileLog("read %s +%u x%u: mount %d", path, offset, sectors, mount);
    else
        PlatFileLog("read %s +%u x%u", path, offset, sectors);
}

static void TraceRead(unsigned int lsn, unsigned int sectors, void* buf, void* from)
{
    static int mode = -1;
    static const char* last;
    unsigned int offset;
    const char* name;

    if (mode < 0)
        mode = getenv("SSX3_TRACE_CD") ? atoi(getenv("SSX3_TRACE_CD")) : 0;
    if (mode <= 0)
        return;
    name = TraceName(lsn, &offset);
    if (mode == 1 || name != last)
        HostLog("cdvd", "read %s +%u: %u sectors at %u -> %p (from %p)", name, offset, sectors, lsn, buf, from);
    last = name;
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
    long got;
    (void)mode;
    PlatSetWillWrite(buf, (unsigned int)want);    // online rollback's read-only static pages (host/plat/rollset.c)
    if (lsn >= PlatOverlayBase())
        got = PlatOverlayRead(lsn, sectors, buf);
    else
        got = ReadAt(buf, want, (unsigned long long)lsn * SECTOR);
    TraceRead(lsn, sectors, buf, __builtin_return_address(0));
    FileLogRead(lsn, sectors);
    gError = got == (long)want ? 0 : 0x32;   // SCECdErREAD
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
 * SSX3_CLOCK=N (round F1, a test option): the clock reads N seconds since 1970 (UTC) instead. The game seeds its
 * random numbers from this clock at boot (ps2main.cpp: BXsrand), so two runs given the same N and the same pad script
 * play the same race.
 */
int sceCdReadClock(unsigned char* clock)
{
    const char* fixed = getenv("SSX3_CLOCK");
    time_t now = (fixed && *fixed ? (time_t)strtoll(fixed, NULL, 10) : time(NULL)) + 9 * 3600;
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
