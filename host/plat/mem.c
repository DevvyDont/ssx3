// Host platform layer: plat/mem, the EE's main memory as the game manages it (notes/port/PLATFORM.md).
//
// The game keeps its own allocator (cMemMan, cMemBlockMan, RealCore MEM_*): it is handed one arena at boot and never
// calls the C library's malloc again. On the PS2 the arena runs from just past newlib's first malloc block to
// EndOfHeap(); here it is one host mapping of ARENA_SIZE bytes, and systemInit takes its start from PlatHeapStart()
// (include/plat/eemem.h, under HOST). The data cache calls are no-ops: host caches are coherent and nothing does DMA.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "hostlog.h"

#include <stddef.h>
#include <sys/mman.h>

// The PS2 has 32 MB, of which the game's arena gets about 24. The host's polymorphic objects are a little larger
// than the EE's (clang's vptr placement), and a debugging margin costs nothing, so the arena is 64 MB.
#define ARENA_SIZE (64u * 1024u * 1024u)
// Where it goes: low, as the PS2's main memory is (0x00000000-0x01FFFFFF). The game's code treats addresses as ints
// in places (dlmalloc's sizes and comparisons), so an arena above 0x80000000, where Linux puts mmap by default for a
// 32-bit process, would be negative. 128 MB is above the executable and the C library's brk heap, and far below the
// shared libraries.
#define ARENA_BASE 0x08000000u

static char* gArena;

static char* Arena(void)
{
    if (!gArena) {
        void* want = (void*)(unsigned long)ARENA_BASE;
        void* p = mmap(want, ARENA_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                       -1, 0);
        if (p != want)
            HostFatal("mem", "cannot map the %u MB game arena at %p", ARENA_SIZE >> 20, want);
        gArena = p;
        HostLog("mem", "game arena %p..%p (%u MB)", p, (void*)(gArena + ARENA_SIZE), ARENA_SIZE >> 20);
    }
    return gArena;
}

/** The start of the game's arena (page aligned, so 64-byte aligned as systemInit's own start is). */
char* PlatHeapStart(void)
{
    return Arena();
}

/** EndOfHeap: the end of the game's arena (the kernel's end of user memory on the PS2). */
void* EndOfHeap(void)
{
    return Arena() + ARENA_SIZE;
}

/** FlushCache(mode): writes back / invalidates the EE caches. Coherent on the host. */
void FlushCache(int mode)
{
    (void)mode;
}

/** iFlushCache(mode): FlushCache from an interrupt handler. */
void iFlushCache(int mode)
{
    (void)mode;
}

/** SyncDCache(start, end): writes a range of the data cache back. Coherent on the host. */
void SyncDCache(void* start, void* end)
{
    (void)start;
    (void)end;
}

/** InvalidDCache(start, end): drops a range from the data cache. Coherent on the host. */
void InvalidDCache(void* start, void* end)
{
    (void)start;
    (void)end;
}
