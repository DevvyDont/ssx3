// Host platform layer: the game arena as the rollback code sees it (mem.c; docs/online/ROLLBACK_HOST.md). The arena
// is the EE main memory the game's own allocator manages (cMemMan / TheDynamicMemMan, dlmalloc in one block): a
// fixed 108 MB at 0x01400000 on both hosts (mem.c). Host builds only; the PS2 build never compiles this.
#ifndef HOST_PLAT_ARENA_H
#define HOST_PLAT_ARENA_H

#ifdef __cplusplus
extern "C" {
#endif

/** The arena's fixed range: [*lo, *hi). */
void PlatArenaRange(unsigned int* lo, unsigned int* hi);

/** The arena's live end now: TheDynamicMemMan's core top (dlmalloc's sbrk point). Nothing above it holds data. */
unsigned int PlatArenaTop(void);

/**
 * The arena's high-water mark: the highest core top since boot (the heap's start + dlmalloc's max_sbrked_mem, kept by
 * the game's own allocator). Every snapshot taken so far lies below it: the end of the "simple form" copy.
 */
unsigned int PlatArenaHighWater(void);

/**
 * The pages of [@p lo, @p hi) (inside the arena, page aligned) written since the previous call, their tracking reset:
 * up to @p max page addresses in @p pages. Windows: GetWriteWatch(WRITE_WATCH_FLAG_RESET) on the arena's
 * MEM_WRITE_WATCH allocation. Linux: the soft-dirty bits (/proc/self/pagemap), then clear_refs 4 (which resets them
 * for the whole process). The first call reports everything written since the arena was mapped.
 *
 * @return the number of written pages (at most @p max), or -1 when the tracking is unavailable
 */
int PlatArenaWrittenPages(unsigned int lo, unsigned int hi, unsigned int* pages, unsigned int max);

/**
 * SSX3_WW_TRACE (cheats.cpp, once per race frame end): PlatArenaWrittenPages over [base, high water), timed; logs the
 * pages written per tick and the cost every 600 calls. @p tick is the race tick (for the log).
 */
void PlatArenaTrackTick(int tick);

/**
 * Writes the arena's live part [base, page-rounded core top) to @p dir/arena.bin and its description to
 * @p dir/arena.txt (the heap's numbers, the registered host objects, then the process's memory map), for
 * tools/pc/arena_scan.py: the "nothing host-owned inside the arena" check. SSX3_ARENA_DUMP (cheats.cpp) calls it.
 */
void PlatArenaDump(const char* dir);

/**
 * SSX3_ALLOC_FILL=HH (round N0E2, a test option; off by default): fills each new cMemMan_alloc block the game did not
 * ask zeroed (bit 31 of its flags; src/bx/bxnew.cpp calls this) and each host object's memory before its constructor
 * runs (PlatHostObjectAlloc, instead of zeros) with the byte HH (hex). A run whose frames or race ticks change with HH
 * reads memory that nothing set: on the PS2 that value is the heap's history, which a different layout, back end or
 * machine changes (docs/online/ROLLBACK_HOST.md §8). A null @p block (a failed allocation) is left alone.
 */
void PlatAllocFill(void* block, int size, unsigned int flags);
/**
 * Allocates a host object that stands in for a game allocation of @p ps2Size bytes (the PS2's own object at this
 * point of the boot or race): the object (@p size bytes, zeroed, or SSX3_ALLOC_FILL's byte) comes from the host heap,
 * and the game's heap gets a block of @p ps2Size bytes in its place (cMemMan_alloc with @p tag and @p flags), so the
 * arena's allocations are the PS2's whatever the back end. The object is 64-byte aligned (the game heap's largest
 * alignment for such objects). Both are released by PlatHostObjectFree (a `delete` of the object reaches it). Fatal if
 * either allocation fails.
 *
 * @param size  the host object's size
 * @param ps2Size  the PS2 object's size (0: no stand-in block)
 * @param tag  the cMemMan tag the PS2 used (for the log)
 * @param flags  the cMemMan flags the PS2 used
 * @return the host object's memory
 */
void* PlatHostObjectAlloc(unsigned int size, unsigned int ps2Size, const char* tag, unsigned int flags);

/**
 * Frees a PlatHostObjectAlloc object (after its destructor) and its stand-in block in the game's heap. The global
 * operator delete (runtime/shims_cpp.cpp) calls it for every block outside the arena.
 *
 * @return 1 when @p object was a host object (freed), 0 when it is not one (nothing done)
 */
int PlatHostObjectFree(void* object);
/** Round LODGE1: a live host object: where it is, its size, its stand-in block in the game's heap (0: none), tag. */
struct PlatHostObject {
    unsigned int at, size, standIn;
    const char* tag;
};
/** The live host objects, oldest first, into @p out (at most @p max). @return how many there are */
int PlatHostObjectTable(struct PlatHostObject* out, int max);
/**
 * Round LODGE1: the host object at @p at has its stand-in at @p standIn now: a snapshot put back brought the heap of
 * another load of the same world, whose block that is (pc/net/snapjoin.cpp).
 */
void PlatHostObjectStandIn(unsigned int at, unsigned int standIn);

/* ---- the rollback set (rollset.c; docs/online/ROLLBACK.md) ---------------------------------------------------- */

/**
 * The game's own .data / .bss: the ranges between the link's markers (tools/pc/host_build.py brackets the game units
 * and hostdata with GameMarkA..D). Host and pc/ data lie outside them.
 * @return the number of non-empty ranges written to @p ranges (at most @p max; 4 at most)
 */
int PlatGameDataRanges(unsigned int (*ranges)[2], int max);

/**
 * True when the presentation pool is on (RESIDENCY.md H1): SSX3_PRES_POOL=1, or rollback on (SSX3_ROLLBACK=1 or
 * SSX3_SYNCTEST=K). Decided at the first call (EndOfHeap's, before the game heap exists) and fixed for the run. Then
 * the arena's top 16 MB hold the streamed hull pages and EndOfHeap ends below them.
 */
int PlatPresPoolOn(void);

/** The presentation pool's range [*lo, *hi) (whether on or not). */
void PlatPresPoolRange(unsigned int* lo, unsigned int* hi);

/**
 * cMemMan_alloc's host-only branch: a block from the presentation pool for the allocations H1 moves (hull page images
 * and light pages, "BxStream SHAREDMEM" of type 0x45000000; "cHullPage"; "cHullPage Entries"), zeroed when bit 31 of
 * @p type asks for it. Fatal when the pool is full.
 * @return the block, or 0: not a pool allocation (pool off, or another tag), the game heap serves it
 */
void* PlatPresAlloc(int size, const char* name, unsigned int type);

/** Round LODGE1: with @p on, every cMemMan_alloc of the calling thread is a pool block (a rider's new look, pc/ctm/
 *  gear.cpp: a model the game's own code builds, which the simulation must not know). */
void PlatPresForce(int on);
int PlatPresForced(void);

/** cMemMan_internalFree's host-only branch: @return 1 when @p block was a pool block (freed), else 0. */
int PlatPresFree(void* block);

/** The pool's blocks, by address: a rider's own snapshot finds the blocks of the last load in this one by them. */
#define PLAT_POOL_TAG 20
typedef struct PlatPoolBlock {
    unsigned int lo, hi;
    char tag[PLAT_POOL_TAG];                // the allocation's name, cut
} PlatPoolBlock;
int PlatPresPoolTable(PlatPoolBlock* out, int max);

/** The pool's bytes in use, its peak and its block count (for the log). */
void PlatPresPoolStats(unsigned int* inUse, unsigned int* peak, int* blocks);

/**
 * Round N0A2: notes @p bytes at @p addr, presentation state the render writes inside the game's memory (the light
 * halos' occlusion, tHaloRecord::m_fOcclude, in the world data), so online rollback keeps its live value across a
 * restore (pc/net/rollback.cpp). Once noted, a range stays noted until PlatPresNotesClear. Nothing when the pool is
 * off (rollback off).
 */
void PlatPresNote(void* addr, int bytes);

/** The noted ranges: @p *addr and @p *bytes receive arrays of PlatPresNotes' result entries. @return their number. */
int PlatPresNotes(const unsigned int** addr, const unsigned char** bytes);

/** Forgets the noted ranges (a race's world goes: online rollback's deactivation). */
void PlatPresNotesClear(void);

/**
 * The pages written since the last PlatWrittenPagesReset in each of the @p n ranges [ranges[i][0], ranges[i][1])
 * (page rounded). Linux: soft-dirty bits of the base view and of the EE mirrors (+0x20000000, +0x30000000).
 * Windows: not available yet (ROLLBACK_HOST.md §5).
 * @return the number of pages written to @p pages, or -1 (unavailable, or more than @p max)
 */
int PlatWrittenPagesIn(const unsigned int (*ranges)[2], int n, unsigned int* pages, unsigned int max);

/**
 * Starts a new write-tracking period (Linux: clear_refs 4, which clears the soft-dirty bits of the whole process).
 * A caller copying the pages PlatWrittenPagesIn listed resets before copying, so a write in between is seen next time.
 * @return 0, or -1 when tracking is unavailable
 */
int PlatWrittenPagesReset(void);

/**
 * Round N0A3: starts copying the @p n ranges [ranges[i][0], ranges[i][1]) of game memory into @p dst, packed in order,
 * on a worker thread (started at the first call): online rollback's point copy, off the main thread's critical path
 * (pc/net/rollback.cpp). A copy still running is waited for first. Round N0A4: with @p dyn, range 0 (the arena) is
 * copied as PlatSetCopyDynamic does (its written pages only, listed in @p has).
 */
void PlatSetCopyStart(char* dst, const unsigned int (*ranges)[2], int n, const unsigned int* dyn, unsigned int* has);

/** Waits until the worker's copy (if any) is done. @return its duration on the worker in ns (0: none since the last
 * call) */
unsigned long long PlatSetCopyWait(void);

/**
 * Round N0A4, the set's static part: makes the arena range [@p lo, @p hi) (page-aligned) read-only on every view until
 * each page's first write. That write (any thread) faults once: the page's contents go to @p image (at its offset
 * from @p lo), it turns writable, its bit is set in @p dyn (one bit a page, cleared here) and its index is appended to
 * @p log (room for every page). @return 0, or -1 (nothing protected)
 */
int PlatSetProtectBegin(unsigned int lo, unsigned int hi, unsigned int* dyn, char* image, unsigned int* log);

/**
 * Round ST (fork issue #40): a word hash of the 4 KB page at @p page (four FNV-1a lanes over its words in turn,
 * combined at the end; round SP's PageHash). The values are only ever compared with this function's own.
 */
unsigned int PlatPageHash(const void* page);

/**
 * Round ST: PlatPageHash of each of the @p pages 4 KB pages from @p lo into @p out, on four threads side by side (the
 * caller's and three helpers; the pages only read): the static part's hashes at each ring start, every machine at
 * each section commit of a free ride (7-9 ms on one thread on the user's PCs).
 */
void PlatPageHashes(unsigned int lo, unsigned int pages, unsigned int* out);

/** Ends PlatSetProtectBegin: the whole range writable again. */
void PlatSetProtectEnd(void);

/** The pages written so far since PlatSetProtectBegin (their log's length; a page's bit is set before it counts). */
unsigned int PlatSetConversions(void);

/**
 * The host is about to write [@p p, @p p + @p bytes) from the kernel (a disc read into game memory): pages of it still
 * protected are converted first, as a fault would (a system call meeting a read-only page fails instead of faulting).
 */
void PlatSetWillWrite(const void* p, unsigned int bytes);

/**
 * Copies the pages of [@p lo, @p hi) whose bit is set in @p dyn to @p dst + (page - lo) and sets exactly those bits
 * in @p has. @return the pages copied
 */
unsigned int PlatSetCopyDynamic(char* dst, unsigned int lo, unsigned int hi, const unsigned int* dyn,
                                unsigned int* has);

/**
 * Round N3D, online rollback's lean points (pc/net/rollback.cpp): copies the arena pages @p log[@p from .. @p to) (page
 * indexes from @p lo, as PlatSetProtectBegin's log lists them) to @p dst + i * 4096 for each i, packed in the log's
 * order. @return the pages copied
 */
unsigned int PlatSetCopyPages(char* dst, unsigned int lo, const unsigned int* log, unsigned int from, unsigned int to);

/**
 * Round N3D: PlatSetCopyStart for a lean point: the @p n ranges whole, packed in order, then the arena pages
 * @p log[0 .. @p pages) as PlatSetCopyPages copies them, right after the ranges.
 */
void PlatSetCopyStartPages(char* dst, const unsigned int (*ranges)[2], int n, unsigned int lo, const unsigned int* log,
                           unsigned int pages);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_ARENA_H */
