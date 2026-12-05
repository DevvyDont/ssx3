// Host platform layer: the game arena as the rollback code sees it (mem.c; notes/online/ROLLBACK_HOST.md). The arena
// is the EE main memory the game's own allocator manages (cMemMan / TheDynamicMemMan, dlmalloc in one block): a
// fixed 48 MB at 0x01000000 on both hosts. Host builds only; the PS2 build never compiles this.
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
 * tools/port/arena_scan.py: the "nothing host-owned inside the arena" check. SSX3_ARENA_DUMP (cheats.cpp) calls it.
 */
void PlatArenaDump(const char* dir);

/**
 * SSX3_ALLOC_FILL=HH (round N0E2, a test option; off by default): fills each new cMemMan_alloc block the game did not
 * ask zeroed (bit 31 of its flags; src/bx/memman.cpp calls this) and each host object's memory before its constructor
 * runs (PlatHostObjectAlloc, instead of zeros) with the byte HH (hex). A run whose frames or race ticks change with HH
 * reads memory that nothing set: on the PS2 that value is the heap's history, which a different layout, back end or
 * machine changes (notes/online/ROLLBACK_HOST.md §8). A null @p block (a failed allocation) is left alone.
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

/* ---- the rollback set (rollset.c; notes/online/ROLLBACK.md) ---------------------------------------------------- */

/**
 * The game's own .data / .bss: the ranges between the link's markers (tools/port/host_build.py brackets the game units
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

/** cMemMan_internalFree's host-only branch: @return 1 when @p block was a pool block (freed), else 0. */
int PlatPresFree(void* block);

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
 * (pc/net/rollback.cpp). A copy still running is waited for first.
 */
void PlatSetCopyStart(char* dst, const unsigned int (*ranges)[2], int n);

/** Waits until the worker's copy (if any) is done. @return its duration on the worker in ns (0: none since the last
 * call) */
unsigned long long PlatSetCopyWait(void);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_ARENA_H */
