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

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_ARENA_H */
