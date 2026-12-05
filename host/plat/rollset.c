// Host platform layer: the memory online rollback works on (notes/online/ROLLBACK.md, ROLLBACK_HOST.md, RESIDENCY.md
// H1). Host builds only; the PS2 build never compiles this file (configure.py globs only src/ and asm/).
//
// - The game's own .data / .bss: four marker objects that tools/port/host_build.py links around the game units and
//   around hostdata (the ELF's data) bracket them, on both hosts (GameMarkA..D, 4 bytes each in .data and in .bss).
// - The presentation pool (RESIDENCY.md H1): with rollback on (SSX3_ROLLBACK or SSX3_SYNCTEST set, or SSX3_PRES_POOL=1)
//   the top 16 MB of the arena hold the streamed hull pages' images and light pages ("BxStream SHAREDMEM" blocks of
//   type 0x45000000), the cHullPage objects and their entry tables, the stream manager's CD and decompression
//   buffers, and the sound / async-file I/O buffers (IsSoundIo), outside the game heap (EndOfHeap stops below it), so
//   a restore of the game heap never takes back memory the stream manager, the sound thread or the file layer (all
//   kept live) still own. Pool blocks have no stand-in in the game heap: with the pool on, the heap's layout differs
//   from a run without it (every peer of an online race runs with it on).
//   The pool stays below 64 MB: the world cache keeps addresses as (address >> 2) in 24 bits.
//   Round N0A3: also the world sound object ("cWorldSound", allocated by cGame's load outside the sound seam; the
//   seamed cWorldSound_TriggerWorldAudio writes it), which belongs with the sound subsystem outside the set.
// - The point copy on a worker thread (round N0A3, PlatSetCopyStart / PlatSetCopyWait): pc/net/rollback.cpp starts
//   it while main waits for its next tick.
// - Write tracking over several ranges, with a separate reset (Linux soft-dirty; the arena's EE mirrors are read too,
//   since a write through `address | 0x30000000` dirties the mirror's page, not the base's).
#define _GNU_SOURCE

#include "arena.h"
#include "eekernel.h"
#include "hostlog.h"
#include "seam.h"

#include <pthread.h>

#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <fcntl.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#define PAGE 4096u
#define POOL_SIZE (16u * 1024u * 1024u)
#define POOL_UNIT 128u                  // the pool's allocation granule (the game heap's largest alignment is 128)
#define POOL_MAX_BLOCKS 8192

// The markers (host_build.py data_marks): the game units' data lies in [A, B), hostdata's in [C, D).
extern char GameMarkA_data[], GameMarkB_data[], GameMarkC_data[], GameMarkD_data[];
extern char GameMarkA_bss[], GameMarkB_bss[], GameMarkC_bss[], GameMarkD_bss[];

int PlatGameDataRanges(unsigned int (*ranges)[2], int max)
{
    const char* lo[4] = {GameMarkA_data, GameMarkA_bss, GameMarkC_data, GameMarkC_bss};
    const char* hi[4] = {GameMarkB_data, GameMarkB_bss, GameMarkD_data, GameMarkD_bss};
    int i, n = 0;
    for (i = 0; i < 4 && n < max; i++) {
        if (hi[i] < lo[i])
            HostFatal("rollset", "game data markers out of order: %p .. %p (the link order of host_build.py)",
                      (const void*)lo[i], (const void*)hi[i]);
        if (hi[i] > lo[i]) {
            ranges[n][0] = (unsigned int)(unsigned long)lo[i];
            ranges[n][1] = (unsigned int)(unsigned long)hi[i];
            n++;
        }
    }
    return n;
}

// ---- the presentation pool -------------------------------------------------------------------------------------

static int gPoolOn = -1;
static unsigned int gPoolLo, gPoolHi;
static unsigned int gBlockLo[POOL_MAX_BLOCKS], gBlockHi[POOL_MAX_BLOCKS];   // the blocks in use, sorted by address
static int gBlocks;
static unsigned int gPoolUse, gPoolPeak;

int PlatPresPoolOn(void)
{
    if (gPoolOn < 0) {
        const char* e = getenv("SSX3_PRES_POOL");
        unsigned int lo, hi;
        if (e && *e)
            gPoolOn = atoi(e) != 0;
        else
            gPoolOn = (getenv("SSX3_ROLLBACK") && *getenv("SSX3_ROLLBACK") && atoi(getenv("SSX3_ROLLBACK")))
                      || (getenv("SSX3_SYNCTEST") && atoi(getenv("SSX3_SYNCTEST")) > 0);
        PlatArenaRange(&lo, &hi);
        gPoolLo = hi - POOL_SIZE;
        gPoolHi = hi;
        if (gPoolOn)
            HostLog("rollset", "presentation pool on: %#x .. %#x (hull pages outside the game heap)", gPoolLo, gPoolHi);
    }
    return gPoolOn;
}

void PlatPresPoolRange(unsigned int* lo, unsigned int* hi)
{
    PlatPresPoolOn();
    *lo = gPoolLo;
    *hi = gPoolHi;
}

/**
 * True for the sound system's stream and FIFO buffers and the async file buffers: EA's snd library builds its stream
 * channels and their file requests inside them (SNDSTRM_create, STREAM_create), and the sound thread and the file
 * layer's threads fill them, so they belong with the sound and file state a rollback keeps live, not with the game
 * heap it restores (a restore under a running read crashed SNDSTRMI_parsedata in real time). "ASYNCFILE" is the
 * async file layer's request pool (ASYNCFILE_init): its free queue's head and tail are kept live (the file layer's
 * kept range), so its nodes must be too, or a restore loses requests (none left at the second race's load).
 * Round N0A3: also "File Sys", the file device's own memory (FILESYS_initadr: its operations and handles), which the
 * file thread writes between frames (the worker copy's check found it).
 */
static int IsSoundIo(const char* name)
{
    static const char* const kTags[] = {"Stream", "StreamBuffer", "StreamArray", "PathfinderStream",
                                        "PathfinderOverlay", "CircFIFOBuff", "AsyncSysBuffer", "ASYNCFILEBUF",
                                        "ASYNCFILE", "File Sys"};
    unsigned int i;
    for (i = 0; i < sizeof kTags / sizeof kTags[0]; i++)
        if (!strcmp(name, kTags[i]))
            return 1;
    return 0;
}

/**
 * True for the allocations RESIDENCY.md H1 moves: hull page data of the shared bank, cHullPage and its entries, and
 * the stream manager's CD buffer (its STREAM state lives in it) and decompression buffer, which the stream manager
 * (kept live by a rollback) fills.
 */
static int IsPresentation(const char* name, unsigned int type)
{
    if (!name)
        return 0;
    return (type == 0x45000000u && !strcmp(name, "BxStream SHAREDMEM")) || !strcmp(name, "cHullPage")
           || !strcmp(name, "cHullPage Entries") || !strcmp(name, "cStreamMan CDBUFFER")
           || !strcmp(name, "cStreamMan DECOMPRESS") || IsSoundIo(name) || !strcmp(name, "cWorldSound");
}

void* PlatPresAlloc(int size, const char* name, unsigned int type)
{
    unsigned int need, at;
    int i;
    if (!PlatPresPoolOn() || !(IsPresentation(name, type) || PlatSeamDepth() > 0))
        return 0;                           // (inside a seamed call: the sound subsystem's memory, pc/net/sndseam.cpp)
    need = ((unsigned int)(size > 0 ? size : 1) + POOL_UNIT - 1) & ~(POOL_UNIT - 1);
    if (gBlocks == POOL_MAX_BLOCKS)
        HostFatal("rollset", "presentation pool: more than %d blocks", POOL_MAX_BLOCKS);
    at = gPoolLo;
    for (i = 0; i <= gBlocks; i++) {        // first fit between the sorted blocks
        unsigned int end = i < gBlocks ? gBlockLo[i] : gPoolHi;
        if (end - at >= need)
            break;
        at = gBlockHi[i];
    }
    if (i > gBlocks || gPoolHi - at < need)
        HostFatal("rollset", "presentation pool full: %u bytes in use, %u wanted (%s)", gPoolUse, need, name);
    memmove(&gBlockLo[i + 1], &gBlockLo[i], (gBlocks - i) * sizeof gBlockLo[0]);
    memmove(&gBlockHi[i + 1], &gBlockHi[i], (gBlocks - i) * sizeof gBlockHi[0]);
    gBlockLo[i] = at;
    gBlockHi[i] = at + need;
    gBlocks++;
    gPoolUse += need;
    gPoolPeak = gPoolUse > gPoolPeak ? gPoolUse : gPoolPeak;
    if (type & 0x80000000u)                 // the game asked for zeroed memory (cMemMan's bit 31)
        memset((void*)(unsigned long)at, 0, (unsigned int)size);
    return (void*)(unsigned long)at;
}

int PlatPresFree(void* block)
{
    unsigned int a = (unsigned int)(unsigned long)block;
    int lo = 0, hi;
    if (gPoolOn <= 0 || a < gPoolLo || a >= gPoolHi)
        return 0;
    hi = gBlocks - 1;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        if (gBlockLo[mid] == a) {
            gPoolUse -= gBlockHi[mid] - gBlockLo[mid];
            memmove(&gBlockLo[mid], &gBlockLo[mid + 1], (gBlocks - mid - 1) * sizeof gBlockLo[0]);
            memmove(&gBlockHi[mid], &gBlockHi[mid + 1], (gBlocks - mid - 1) * sizeof gBlockHi[0]);
            gBlocks--;
            return 1;
        }
        if (gBlockLo[mid] < a)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    HostFatal("rollset", "presentation pool: free of %#x, not a block", a);
}

void PlatPresPoolStats(unsigned int* inUse, unsigned int* peak, int* blocks)
{
    *inUse = gPoolUse;
    *peak = gPoolPeak;
    *blocks = gBlocks;
}

// ---- write tracking ------------------------------------------------------------------------------------------------

#ifdef _WIN32

int PlatWrittenPagesIn(const unsigned int (*ranges)[2], int n, unsigned int* pages, unsigned int max)
{
    (void)ranges; (void)n; (void)pages; (void)max;
    return -1;                              // the arena is an image section on Windows (ROLLBACK_HOST.md §5)
}

int PlatWrittenPagesReset(void)
{
    return -1;
}

#else

static int sPagemap = -2, sClear = -1;

/** Opens the two proc files once. @return 1 when both are open */
static int TrackingOpen(void)
{
    if (sPagemap == -2) {
        sPagemap = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);
        sClear = open("/proc/self/clear_refs", O_WRONLY | O_CLOEXEC);
        if (sPagemap < 0 || sClear < 0)
            HostLog("rollset", "soft-dirty tracking unavailable (/proc/self/pagemap, clear_refs)");
    }
    return sPagemap >= 0 && sClear >= 0;
}

int PlatWrittenPagesReset(void)
{
    if (!TrackingOpen())
        return -1;
    return pwrite(sClear, "4", 1, 0) == 1 ? 0 : -1;
}

int PlatWrittenPagesIn(const unsigned int (*ranges)[2], int n, unsigned int* pages, unsigned int max)
{
    static unsigned long long* sBits[3];
    static unsigned int sCap;
    static const unsigned int kMirror[3] = {0, 0x20000000u, 0x30000000u};
    unsigned int count = 0;
    int r;
    if (!TrackingOpen())
        return -1;
    for (r = 0; r < n; r++) {
        unsigned int lo = ranges[r][0] & ~(PAGE - 1), hi = (ranges[r][1] + PAGE - 1) & ~(PAGE - 1);
        unsigned int np = (hi - lo) / PAGE, i;
        int m;
        if (np > sCap) {
            for (m = 0; m < 3; m++) {
                free(sBits[m]);
                sBits[m] = malloc(np * sizeof *sBits[m]);
                if (!sBits[m])
                    HostFatal("rollset", "out of host memory");
            }
            sCap = np;
        }
        for (m = 0; m < 3; m++) {           // the base view and the EE's two uncached mirrors
            ssize_t want = (ssize_t)(np * sizeof *sBits[m]);
            if (pread(sPagemap, sBits[m], (size_t)want, (off_t)((lo + kMirror[m]) / PAGE) * 8) != want)
                memset(sBits[m], 0, (size_t)want);
        }
        for (i = 0; i < np; i++) {
            if (((sBits[0][i] | sBits[1][i] | sBits[2][i]) & (1ull << 55)) == 0)    // soft-dirty
                continue;
            if (count == max)
                return -1;
            pages[count++] = lo + i * PAGE;
        }
    }
    return (int)count;
}

#endif /* _WIN32 */

// ---- round N0A2: presentation ranges the render writes in game memory (PlatPresNote) -----------------------------

enum { kNotes = 4096 };                     // a power of two (the hash's mask); a world holds a few hundred halos
static unsigned int gNoteAddr[kNotes];      // the noted addresses in noting order
static unsigned char gNoteBytes[kNotes];
static int gNotes;
static unsigned short gNoteHash[2 * kNotes];    // open addressing over 2 * kNotes slots: entry index + 1, 0 = free

void PlatPresNote(void* addr, int bytes)
{
    unsigned int a = (unsigned int)(unsigned long)addr, h;
    if (gPoolOn <= 0)
        return;
    for (h = (a >> 2) * 2654435761u & (2 * kNotes - 1); gNoteHash[h]; h = (h + 1) & (2 * kNotes - 1))
        if (gNoteAddr[gNoteHash[h] - 1] == a)
            return;
    if (gNotes == kNotes || bytes <= 0 || bytes > 255)
        HostFatal("rollset", "PlatPresNote: %d bytes at %#x (%d ranges noted, at most %d)", bytes, a, gNotes, kNotes);
    gNoteAddr[gNotes] = a;
    gNoteBytes[gNotes++] = (unsigned char)bytes;
    gNoteHash[h] = (unsigned short)gNotes;
}

int PlatPresNotes(const unsigned int** addr, const unsigned char** bytes)
{
    *addr = gNoteAddr;
    *bytes = gNoteBytes;
    return gNotes;
}

void PlatPresNotesClear(void)
{
    gNotes = 0;
    memset(gNoteHash, 0, sizeof gNoteHash);
}

// ---- round N0A3: the point copy on a worker thread (PlatSetCopyStart) -----------------------------------------------

enum { kCopyRanges = 16 };
static pthread_mutex_t gCopyMu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t gCopyCv = PTHREAD_COND_INITIALIZER;
static int gCopyThread;                     // 1 once started
static int gCopyState;                      // 0 idle, 1 requested, 2 copying
static char* gCopyDst;
static unsigned int gCopyRange[kCopyRanges][2];
static int gCopyN;
static unsigned long long gCopyNs;          // the last copy's duration (0: taken by PlatSetCopyWait)

/** The worker: copies each request's ranges, then reports and sleeps. */
static void* CopyMain(void* arg)
{
    (void)arg;
    pthread_mutex_lock(&gCopyMu);
    for (;;) {
        while (gCopyState != 1)
            pthread_cond_wait(&gCopyCv, &gCopyMu);
        gCopyState = 2;
        pthread_mutex_unlock(&gCopyMu);
        unsigned long long t0 = HostMonotonicNs();
        char* dst = gCopyDst;
        for (int i = 0; i < gCopyN; i++) {
            memcpy(dst, (const void*)(unsigned long)gCopyRange[i][0], gCopyRange[i][1] - gCopyRange[i][0]);
            dst += gCopyRange[i][1] - gCopyRange[i][0];
        }
        unsigned long long dt = HostMonotonicNs() - t0;
        pthread_mutex_lock(&gCopyMu);
        gCopyNs = dt ? dt : 1;
        gCopyState = 0;
        pthread_cond_broadcast(&gCopyCv);
    }
    return 0;
}

void PlatSetCopyStart(char* dst, const unsigned int (*ranges)[2], int n)
{
    if (n > kCopyRanges)
        HostFatal("rollset", "PlatSetCopyStart: %d ranges (at most %d)", n, kCopyRanges);
    pthread_mutex_lock(&gCopyMu);
    if (!gCopyThread) {
        pthread_t th;
        if (pthread_create(&th, 0, CopyMain, 0))
            HostFatal("rollset", "PlatSetCopyStart: no worker thread");
        pthread_detach(th);
        gCopyThread = 1;
    }
    while (gCopyState != 0)
        pthread_cond_wait(&gCopyCv, &gCopyMu);
    gCopyDst = dst;
    memcpy(gCopyRange, ranges, (unsigned int)n * sizeof gCopyRange[0]);
    gCopyN = n;
    gCopyState = 1;
    pthread_cond_broadcast(&gCopyCv);
    pthread_mutex_unlock(&gCopyMu);
}

unsigned long long PlatSetCopyWait(void)
{
    unsigned long long ns;
    pthread_mutex_lock(&gCopyMu);
    while (gCopyState != 0)
        pthread_cond_wait(&gCopyCv, &gCopyMu);
    ns = gCopyNs;
    gCopyNs = 0;
    pthread_mutex_unlock(&gCopyMu);
    return ns;
}
