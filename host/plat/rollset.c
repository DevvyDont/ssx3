// Host platform layer: the memory online rollback works on (docs/online/ROLLBACK.md, ROLLBACK_HOST.md, RESIDENCY.md
// H1). Host builds only; the PS2 build never compiles this file (configure.py globs only src/ and asm/).
//
// - The game's own .data / .bss: four marker objects that tools/pc/host_build.py links around the game units and
//   around hostdata (the ELF's data) bracket them, on both hosts (GameMarkA..D, 4 bytes each in .data and in .bss).
// - The presentation pool (RESIDENCY.md H1): with rollback on (SSX3_ROLLBACK or SSX3_SYNCTEST set, or SSX3_PRES_POOL=1)
//   the top 16 MB of the arena hold the streamed hull pages' images and light pages ("BxStream SHAREDMEM" blocks of
//   type 0x45000000), the cHullPage objects and their entry tables, the stream manager's CD and decompression
//   buffers, and the sound / async-file I/O buffers (IsSoundIo), outside the game heap (EndOfHeap stops below it), so
//   a restore of the game heap never takes back memory the stream manager, the sound thread or the file layer (all
//   kept live) still own. Pool blocks have no stand-in in the game heap: with the pool on, the heap's layout differs
//   from a run without it (every peer of an online race runs with it on).
//   Round MEM1: the arena's top 16 MB are 0x07000000-0x08000000, above the 64 MB a world cache tag's 24 bits reach:
//   the pool's images and light pages are far tags (include/world/wctag.h).
//   Round N0A3: also the world sound object ("cWorldSound", allocated by cGame's load outside the sound seam; the
//   seamed cWorldSound::TriggerWorldAudio writes it), which belongs with the sound subsystem outside the set.
// - The point copy on a worker thread (round N0A3, PlatSetCopyStart / PlatSetCopyWait): pc/net/rollback.cpp starts
//   it while main waits for its next tick.
// - Write tracking over several ranges, with a separate reset (Linux soft-dirty; the arena's EE mirrors are read too,
//   since a write through `address | 0x30000000` dirties the mirror's page, not the base's).
// - The set's static part (round N0A4, PlatSetProtectBegin): the arena's pages stay read-only (every view) from a
//   race's first point until their first write, which keeps the page's contents and makes it writable for the rest
//   of the race (one fault a page, not one a tick). Points copy and restores put back only the written pages.
#define _GNU_SOURCE

#include "arena.h"
#include "eekernel.h"
#include "hostlog.h"
#include "seam.h"

#include <pthread.h>

#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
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
static char gBlockTag[POOL_MAX_BLOCKS][PLAT_POOL_TAG];   // (their names, cut: PlatPresPoolTable)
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
 * Round LODGE1: true for the file layer's list of mounted archives (FILESYS_addbig: a node with the archive's name as
 * its tag, and its directory, "bigfile buf"). The list's head is the file layer's, kept live, so its nodes are too: a
 * co-op rider's own snapshot put back after another load of its world (pc/net/snapjoin.cpp) left the live list on
 * nodes the restored heap has elsewhere.
 */
static int IsArchive(const char* name, int size)
{
    const size_t n = strlen(name);
    return !strcmp(name, "bigfile buf") || (size == 24 && n > 4     // (sizeof(FILEBIG_def))
                                            && !strcmp(name + n - 4, ".big"));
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

static __thread int sForce;                 // PlatPresForce

void PlatPresForce(int on)
{
    sForce = on;
}

int PlatPresForced(void)
{
    return sForce;
}

void* PlatPresAlloc(int size, const char* name, unsigned int type)
{
    unsigned int need, at;
    int i;
    if (!PlatPresPoolOn() || !(sForce || IsPresentation(name, type) || (name && IsArchive(name, size))
                               || PlatSeamDepth() > 0))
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
        HostFatal("rollset", "presentation pool full: %u bytes in use, %u wanted (%s)", gPoolUse, need,
                  name ? name : "no name");
    memmove(&gBlockLo[i + 1], &gBlockLo[i], (gBlocks - i) * sizeof gBlockLo[0]);
    memmove(&gBlockHi[i + 1], &gBlockHi[i], (gBlocks - i) * sizeof gBlockHi[0]);
    memmove(&gBlockTag[i + 1], &gBlockTag[i], (gBlocks - i) * sizeof gBlockTag[0]);
    memset(gBlockTag[i], 0, sizeof gBlockTag[i]);
    strncpy(gBlockTag[i], name ? name : "", PLAT_POOL_TAG - 1);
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
            memmove(&gBlockTag[mid], &gBlockTag[mid + 1], (gBlocks - mid - 1) * sizeof gBlockTag[0]);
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

int PlatPresPoolTable(PlatPoolBlock* out, int max)
{
    int i;
    for (i = 0; i < gBlocks && i < max; i++) {
        out[i].lo = gBlockLo[i];
        out[i].hi = gBlockHi[i];
        memcpy(out[i].tag, gBlockTag[i], sizeof out[i].tag);
    }
    return i;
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
static const unsigned int* gCopyDyn;        // round N0A4: range 0's written pages (null: copy it whole)
static unsigned int* gCopyHas;              // and the bitmap of the pages copied
static const unsigned int* gCopyLog;        // round N3D: a lean point's arena pages (PlatSetCopyStartPages; null: none)
static unsigned int gCopyLo, gCopyPages;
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
            if (i == 0 && gCopyDyn)
                PlatSetCopyDynamic(dst, gCopyRange[0][0], gCopyRange[0][1], gCopyDyn, gCopyHas);
            else
                memcpy(dst, (const void*)(unsigned long)gCopyRange[i][0], gCopyRange[i][1] - gCopyRange[i][0]);
            dst += gCopyRange[i][1] - gCopyRange[i][0];
        }
        if (gCopyLog)
            PlatSetCopyPages(dst, gCopyLo, gCopyLog, 0, gCopyPages);
        unsigned long long dt = HostMonotonicNs() - t0;
        pthread_mutex_lock(&gCopyMu);
        gCopyNs = dt ? dt : 1;
        gCopyState = 0;
        pthread_cond_broadcast(&gCopyCv);
    }
    return 0;
}

/** Hands a copy to the worker (started at the first call), once the one before is done. */
static void CopyRequest(char* dst, const unsigned int (*ranges)[2], int n, const unsigned int* dyn, unsigned int* has,
                        const unsigned int* log, unsigned int lo, unsigned int pages)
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
    gCopyDyn = dyn;
    gCopyHas = has;
    gCopyLog = log;
    gCopyLo = lo;
    gCopyPages = pages;
    memcpy(gCopyRange, ranges, (unsigned int)n * sizeof gCopyRange[0]);
    gCopyN = n;
    gCopyState = 1;
    pthread_cond_broadcast(&gCopyCv);
    pthread_mutex_unlock(&gCopyMu);
}

void PlatSetCopyStart(char* dst, const unsigned int (*ranges)[2], int n, const unsigned int* dyn, unsigned int* has)
{
    CopyRequest(dst, ranges, n, dyn, has, 0, 0, 0);
}

void PlatSetCopyStartPages(char* dst, const unsigned int (*ranges)[2], int n, unsigned int lo, const unsigned int* log,
                           unsigned int pages)
{
    CopyRequest(dst, ranges, n, 0, 0, log, lo, pages);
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

// ---- round N0A4: the set's static part (PlatSetProtectBegin) -------------------------------------------------------

static volatile unsigned int gProtLo, gProtHi;  // the protected range [lo, hi) of the arena (hi 0: off)
static unsigned int* gProtDyn;              // per page, 1: written since PlatSetProtectBegin (writable again)
static char* gProtImage;                    // per page: its contents before its first write
static unsigned int* gProtLog;              // the pages written, in the order of their first writes
static volatile unsigned int gProtCount;    // their number
static volatile int gProtLock;
static int gProtHandler;                    // 1 once the fault handler is installed

/** Makes [@p a, @p a + @p bytes) of the arena read-only or writable again, on every view. @return 0 on success */
static int ProtectPages(unsigned int a, unsigned int bytes, int writable)
{
#ifdef _WIN32
    DWORD old;                              // (the mirrors are emulated by hwmap.c on the real page: nothing to do)
    return VirtualProtect((void*)(unsigned long)a, bytes, writable ? PAGE_READWRITE : PAGE_READONLY, &old) ? 0 : -1;
#else
    static const unsigned int kViews[3] = {0, 0x20000000u, 0x30000000u};   // the base view and the EE's mirrors
    int prot = PROT_READ | (writable ? PROT_WRITE : 0), m;
    for (m = 0; m < 3; m++)
        if (mprotect((void*)(unsigned long)(a + kViews[m]), bytes, prot))
            return -1;
    return 0;
#endif
}

/**
 * The first write to the protected page at @p a (any thread, from the fault handler or PlatSetWillWrite; Linux: with
 * the other signals blocked): keeps its contents, makes it writable and lists it. @return 1 when the write may go on
 */
static int Convert(unsigned int a)
{
    unsigned int p = (a - gProtLo) / PAGE, bit = 1u << (p % 32);
    int ok = 1;
    while (__atomic_exchange_n(&gProtLock, 1, __ATOMIC_ACQUIRE))
        ;
    if (!(__atomic_load_n(&gProtDyn[p / 32], __ATOMIC_RELAXED) & bit)) {
        memcpy(gProtImage + (unsigned long)p * PAGE, (const void*)(unsigned long)a, PAGE);
        ok = ProtectPages(a, PAGE, 1) == 0;
        if (ok) {                           // (the bit before the count: PlatSetConversions' readers rely on it)
            __atomic_or_fetch(&gProtDyn[p / 32], bit, __ATOMIC_RELEASE);
            gProtLog[gProtCount] = p;
            __atomic_store_n(&gProtCount, gProtCount + 1, __ATOMIC_RELEASE);
        }
    }
    __atomic_store_n(&gProtLock, 0, __ATOMIC_RELEASE);
    return ok;
}

/** The arena's base-view page of a faulting address @p a (a mirror's too), or 0 when outside the protected range. */
static unsigned int ProtPage(unsigned int a)
{
    unsigned int base = a >= 0x30000000u && a < 0x40000000u ? a - 0x30000000u
                        : a >= 0x20000000u && a < 0x30000000u ? a - 0x20000000u : a;
    base &= ~(PAGE - 1);
    return gProtHi && base >= gProtLo && base < gProtHi ? base : 0;
}

#ifdef _WIN32

/** The vectored handler (first in the chain): a write to a protected page converts it and runs again. */
static LONG CALLBACK OnProtFault(EXCEPTION_POINTERS* ep)
{
    const EXCEPTION_RECORD* er = ep->ExceptionRecord;
    unsigned int a;
    if (er->ExceptionCode != EXCEPTION_ACCESS_VIOLATION || er->NumberParameters < 2 || er->ExceptionInformation[0] != 1)
        return EXCEPTION_CONTINUE_SEARCH;
    a = ProtPage((unsigned int)er->ExceptionInformation[1]);
    return a && Convert(a) ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

static void InstallProtHandler(void)
{
    if (!AddVectoredExceptionHandler(1, OnProtFault))
        HostFatal("rollset", "AddVectoredExceptionHandler failed");
}

#else

static struct sigaction gProtOld;

/** SIGSEGV: a write to a protected page converts it and runs again; anything else goes to the previous handler. */
static void OnProtSegv(int sig, siginfo_t* si, void* uc)
{
    unsigned int a = ProtPage((unsigned int)(unsigned long)si->si_addr);
    if (a && si->si_code == SEGV_ACCERR && Convert(a))
        return;
    if ((gProtOld.sa_flags & SA_SIGINFO) && gProtOld.sa_sigaction) {
        gProtOld.sa_sigaction(sig, si, uc);
        return;
    }
    if (gProtOld.sa_handler != SIG_DFL && gProtOld.sa_handler != SIG_IGN) {
        gProtOld.sa_handler(sig);
        return;
    }
    signal(sig, SIG_DFL);                   // the default action: the fault re-executes and the process dies
}

static void InstallProtHandler(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sa.sa_sigaction = OnProtSegv;
    sigfillset(&sa.sa_mask);                // no other handler on this thread while the page lock is held
    sigdelset(&sa.sa_mask, SIGSEGV);
    if (sigaction(SIGSEGV, &sa, &gProtOld))
        HostFatal("rollset", "sigaction(SIGSEGV) failed");
}

#endif /* _WIN32 */

int PlatSetProtectBegin(unsigned int lo, unsigned int hi, unsigned int* dyn, char* image, unsigned int* log)
{
    if ((lo | hi) & (PAGE - 1) || hi <= lo || gProtHi)
        return -1;
    if (!gProtHandler) {
        InstallProtHandler();
        gProtHandler = 1;
    }
    memset(dyn, 0, ((hi - lo) / PAGE + 31) / 32 * 4);
    gProtDyn = dyn;
    gProtImage = image;
    gProtLog = log;
    gProtCount = 0;
    gProtLo = lo;
    __atomic_store_n(&gProtHi, hi, __ATOMIC_RELEASE);
    if (ProtectPages(lo, hi - lo, 0) == 0)
        return 0;
    ProtectPages(lo, hi - lo, 1);
    gProtHi = 0;
    return -1;
}

void PlatSetProtectEnd(void)
{
    unsigned int lo = gProtLo, hi = gProtHi;
    if (!hi)
        return;
    if (ProtectPages(lo, hi - lo, 1))
        HostFatal("rollset", "cannot make the arena %#x..%#x writable again", lo, hi);
    __atomic_store_n(&gProtHi, 0, __ATOMIC_RELEASE);
}

unsigned int PlatSetConversions(void)
{
    return __atomic_load_n(&gProtCount, __ATOMIC_ACQUIRE);
}

void PlatSetWillWrite(const void* p, unsigned int bytes)
{
    unsigned int a = (unsigned int)(unsigned long)p, end = a + bytes;
    if (!__atomic_load_n(&gProtHi, __ATOMIC_ACQUIRE) || !bytes)
        return;
#ifndef _WIN32
    sigset_t all, old;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &old);
#endif
    for (a &= ~(PAGE - 1); a < end; a += PAGE)
        if (ProtPage(a))
            Convert(ProtPage(a));
#ifndef _WIN32
    pthread_sigmask(SIG_SETMASK, &old, 0);
#endif
}

unsigned int PlatSetCopyDynamic(char* dst, unsigned int lo, unsigned int hi, const unsigned int* dyn,
                                unsigned int* has)
{
    unsigned int np = (hi - lo) / PAGE, n = 0, w;
    for (w = 0; w < (np + 31) / 32; w++) {
        unsigned int bits = __atomic_load_n(&dyn[w], __ATOMIC_ACQUIRE), rest = bits;
        has[w] = bits;
        while (rest) {
            unsigned int b = (unsigned int)__builtin_ctz(rest), e = b;
            while (e < 32 && (rest >> e) & 1)
                e++;
            memcpy(dst + (unsigned long)(w * 32 + b) * PAGE, (const void*)(unsigned long)(lo + (w * 32 + b) * PAGE),
                   (unsigned long)(e - b) * PAGE);
            n += e - b;
            rest = e < 32 ? rest & ~((1u << e) - 1) : 0;
        }
    }
    return n;
}

unsigned int PlatSetCopyPages(char* dst, unsigned int lo, const unsigned int* log, unsigned int from, unsigned int to)
{
    unsigned int i;
    for (i = from; i < to; i++)
        memcpy(dst + (unsigned long)i * PAGE, (const void*)(unsigned long)(lo + log[i] * PAGE), PAGE);
    return to > from ? to - from : 0;
}

// ---- round ST (fork issue #40): the static part's page hashes, side by side --------------------------------------

unsigned int PlatPageHash(const void* page)
{
    const unsigned int* w = (const unsigned int*)page;
    unsigned int a = 2166136261u, b = a ^ 1u, c = a ^ 2u, d = a ^ 3u;
    unsigned int i;
    for (i = 0; i < PAGE / 4; i += 4) {
        a = (a ^ w[i]) * 16777619u;
        b = (b ^ w[i + 1]) * 16777619u;
        c = (c ^ w[i + 2]) * 16777619u;
        d = (d ^ w[i + 3]) * 16777619u;
    }
    return ((a * 16777619u ^ b) * 16777619u ^ c) * 16777619u ^ d;
}

/** A share of PlatPageHashes: pages [from, to) of the range at lo. */
typedef struct {
    unsigned int lo, from, to;
    unsigned int* out;
} sHashShare;

static void* HashShare(void* arg)
{
    const sHashShare* j = (const sHashShare*)arg;
    unsigned int i;
    for (i = j->from; i < j->to; i++)
        j->out[i] = PlatPageHash((const void*)(unsigned long)(j->lo + i * PAGE));
    return 0;
}

void PlatPageHashes(unsigned int lo, unsigned int pages, unsigned int* out)
{
    enum { kLanes = 4 };
    sHashShare share[kLanes];
    pthread_t th[kLanes];
    int started[kLanes];
    unsigned int per = (pages + kLanes - 1) / kLanes;
    int k;
    for (k = 0; k < kLanes; k++) {
        share[k].lo = lo;
        share[k].from = (unsigned int)k * per < pages ? (unsigned int)k * per : pages;
        share[k].to = (unsigned int)(k + 1) * per < pages ? (unsigned int)(k + 1) * per : pages;
        share[k].out = out;
        started[k] = k > 0 && share[k].from < share[k].to && !pthread_create(&th[k], 0, HashShare, &share[k]);
    }
    for (k = 0; k < kLanes; k++)
        if (!started[k])
            HashShare(&share[k]);       // the caller's share, and any a helper could not take
    for (k = 1; k < kLanes; k++)
        if (started[k])
            pthread_join(th[k], 0);
}
