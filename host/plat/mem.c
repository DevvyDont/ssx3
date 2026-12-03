// Host platform layer: plat/mem, the EE's main memory as the game manages it (notes/port/PLATFORM.md).
//
// The game keeps its own allocator (cMemMan, cMemBlockMan, RealCore MEM_*): it is handed one arena at boot and never
// calls the C library's malloc again. On the PS2 the arena runs from just past newlib's first malloc block to
// EndOfHeap(); here it is one host mapping of ARENA_SIZE bytes, and systemInit takes its start from PlatHeapStart()
// (include/plat/eemem.h, under HOST). The data cache calls are no-ops: host caches are coherent and nothing does DMA.
//
// The EE's uncached (0x20000000 + address) and uncached-accelerated (0x30000000 + address) views of main memory: the
// renderer writes packets through `pointer | 0x30000000` (font.cpp, graphicsman.cpp) and some code reads through
// `(pointer & 0x0FFFFFFF) | 0x20000000`. So the game's memory, the arena and the executable's writable data (.data /
// .bss), is a shared mapping that also appears at +0x20000000 and +0x30000000 (BOOT.md, crash 15). Host thread stacks
// and libraries sit at 0xF0000000 and above, where OR-ing those bits changes nothing. The C library's brk heap and
// the executable's read-only data have no mirror (none needed yet).
//
// Windows (notes/port/WIN32.md, "Memory layout"): the image's .data / .bss cannot be remapped (they belong to the
// image's own section view), and the host thread stacks sit low too, so 0x20000000-0x3FFFFFFF is reserved and hwmap.c
// emulates an access there on the real page (HwMirrorRange). The loader fills the low 64 MB before the image's first
// instruction, so the arena is a section of the image itself, and its mirrors are emulated too (MemMapRam below).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "hostlog.h"
#include "hwmap.h"

#include <stddef.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <link.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/personality.h>
#include <unistd.h>
#endif

// Where it goes: low, as the PS2's main memory is (0x00000000-0x01FFFFFF).
// - The game's code treats addresses as ints in places (dlmalloc's sizes and comparisons), so an arena above
//   0x80000000, where Linux puts mmap by default for a 32-bit process, would be negative.
// - The world cache keeps a stream block's address as (address >> 2) in 24 bits (tWorldCacheDataTag: worldcache.cpp
//   release_8E20; the `(v >> 8) << 2` decoders in worldview.cpp, world.cpp, wscriptcache.cpp), so the stream data,
//   which the arena holds, must lie below 64 MB (RACE.md, crash 3: at 0x08000000 the first resolved instance lost
//   bit 27 of its model's address).
// - The world cache stores the static cStreamMan_NULLCHUNK (.bss) the same way (addBxStreamDataSubmit, compared on
//   removal), so the executable's .data / .bss must lie below 64 MB too; MEMSYS_validaddress also wants game
//   addresses below 0x08000000. LayoutCheck stops at startup if either range moves above (both hosts).
// The PS2 has 32 MB, of which the game's arena gets about 26. The host's polymorphic objects are a little larger than
// the EE's (clang's vptr placement), and a margin costs nothing, so the arena takes what lies between 16 MB and 64 MB.
// The executable sits below it on both hosts: Linux's ends near 11 MB and the C library's brk heap starts right after
// it (NoRandomize below); the Windows image's code and data (base 0x400000) end near 12 MB, and its .arena section
// holds the arena's range (MemMapRam below).
#define ARENA_SIZE (48u * 1024u * 1024u)
#define ARENA_BASE 0x01000000u
#define GAME_LIMIT 0x04000000u      // the world cache's 24-bit (address >> 2): every game object below 64 MB
#define PAGE 4096u

static const unsigned int kMirrors[2] = { 0x20000000u, 0x30000000u };

static char* gArena;

/**
 * Stops the process when the game's memory lies where the game cannot use it (both hosts, after mapping): the arena
 * and the executable's .data / .bss must lie below GAME_LIMIT and apart, and on Windows the main stack below
 * 0x10000000 (hwmap.c finds the real page of an emulated mirror access by clearing the mirror bits). A change that
 * moves the arena or the image (RACE.md crash 3, WIN32.md "Memory layout") fails here, not in a race.
 *
 * @param dataLo  the start of the executable's writable data
 * @param dataHi  its end
 * @param stackHi  the main stack's top (0: not checked)
 */
static void LayoutCheck(unsigned int dataLo, unsigned int dataHi, unsigned int stackHi)
{
    if (ARENA_BASE + ARENA_SIZE > GAME_LIMIT || dataHi > GAME_LIMIT ||
        (dataLo < ARENA_BASE + ARENA_SIZE && dataHi > ARENA_BASE))
        HostFatal("mem", "layout: the game arena %#x..%#x and .data / .bss %#x..%#x must lie apart and below %#x "
                  "(the world cache stores addresses as (address >> 2) in 24 bits)", ARENA_BASE,
                  ARENA_BASE + ARENA_SIZE, dataLo, dataHi, GAME_LIMIT);
    if (stackHi > 0x10000000u)
        HostFatal("mem", "layout: the main stack ends at %#x, above 0x10000000: its EE mirrors cannot be emulated",
                  stackHi);
}

#ifdef _WIN32

// ---- Windows: the arena as a section of the image ------------------------------------------------------------------
//
// Windows hands out free address space bottom-up, and before the image's first instruction runs the loader has placed
// the initial thread's stack, the process heap, the NLS tables, its worker threads' stacks and some section mappings
// in the lowest free ranges, across 16-64 MB (WIN32.md, "Memory layout": in every measured run). The image is the one
// thing mapped before all of them, so it holds the arena's range itself: an uninitialised section `.arena` (no bytes
// in the file), which lld places right after .data. It starts below 16 MB (after code and data) and is long enough
// to cover 0x01000000-0x04000000 from any start above the image base (0x400000, host_win32.IMAGE_BASE); the arena is
// that range of it. Image pages cannot be aliased, so the arena's mirrors are emulated as .data / .bss's are: the game
// made no arena mirror access at the title, in the FE or loading a race (hwmap.c counts them).
#define ARENA_SPAN 0x03C00000u      // ARENA_BASE + ARENA_SIZE - the image base
__asm__(".section .arena,\"bw\"\n.p2align 12\n.globl _gArenaImage\n_gArenaImage:\n.zero 0x3C00000\n.text");
typedef char ArenaSpanCheck[ARENA_SPAN == ARENA_BASE + ARENA_SIZE - 0x00400000u ? 1 : -1];
extern char gArenaImage[];

/** Reserves the free parts of [lo, hi) as emulated mirror space (hwmap.c). */
static void ReserveMirrors(unsigned int lo, unsigned int hi)
{
    unsigned int at = lo;
    while (at < hi) {
        MEMORY_BASIC_INFORMATION mi;
        unsigned int end;
        if (!VirtualQuery((void*)(unsigned long)at, &mi, sizeof mi))
            break;
        end = (unsigned int)(unsigned long)mi.BaseAddress + (unsigned int)mi.RegionSize;
        if (end > hi || end <= at)
            end = hi;
        if (mi.State == MEM_FREE) {
            if (VirtualAlloc((void*)(unsigned long)at, end - at, MEM_RESERVE, PAGE_NOACCESS))
                HwMirrorRange(at, end);
            else
                HostLog("mem", "cannot reserve mirror space %#x..%#x", at, end);
        } else {
            HostLog("mem", "mirror space %#x..%#x is in use (state %#lx): not emulated", at, end,
                    (unsigned long)mi.State);
        }
        at = end;
    }
}

/**
 * The image's writable sections below @p below (.data with .bss: the game's data; not .arena, nor the unwind tables
 * and .tls after it) -> [lo, hi), and the whole image -> [imgLo, imgHi).
 */
static void ImageData(unsigned int below, unsigned int* lo, unsigned int* hi, unsigned int* imgLo,
                      unsigned int* imgHi)
{
    unsigned char* base = (unsigned char*)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    unsigned int i;
    *lo = ~0u;
    *hi = 0;
    *imgLo = (unsigned int)(unsigned long)base;
    *imgHi = *imgLo + nt->OptionalHeader.SizeOfImage;
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        unsigned int a = (unsigned int)(unsigned long)base + sec->VirtualAddress, b = a + sec->Misc.VirtualSize;
        if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE) || a >= below)
            continue;
        if (a < *lo)
            *lo = a;
        if (b > *hi)
            *hi = b;
    }
}

/**
 * Before the game's constructors (priority 102, after hwmap.c's windows): the arena is the image's .arena section
 * (checked: it must cover the arena's range), the mirror space is reserved for emulation, and the layout is checked.
 */
__attribute__((constructor(102))) static void MemMapRam(void)
{
    unsigned int sec = (unsigned int)(unsigned long)gArenaImage, lo, hi, imgLo, imgHi;
    NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
    MEMORY_BASIC_INFORMATION stack;
    int i;
    if (sec > ARENA_BASE || sec + ARENA_SPAN < ARENA_BASE + ARENA_SIZE)
        HostFatal("mem", "layout: the image's .arena section %#x..%#x does not cover the game arena %#x..%#x (image "
                  "base moved, or the code and data before it grew past 16 MB: WIN32.md, Memory layout)", sec,
                  sec + ARENA_SPAN, ARENA_BASE, ARENA_BASE + ARENA_SIZE);
    gArena = (char*)(unsigned long)ARENA_BASE;
    for (i = 0; i < 2; i++)
        ReserveMirrors(kMirrors[i], kMirrors[i] + 0x10000000u);
    ImageData(sec, &lo, &hi, &imgLo, &imgHi);
    LayoutCheck(lo, hi, (unsigned int)(unsigned long)tib->StackBase);
    if (!VirtualQuery(tib->StackLimit, &stack, sizeof stack))
        stack.AllocationBase = tib->StackLimit;
    HostLog("mem", "game arena %p (%u MB) in the image's .arena section; image %#x..%#x (.data / .bss %#x..%#x), main "
            "stack %#x..%#x: mirrors at +0x20000000 and +0x30000000 emulated", gArena, ARENA_SIZE >> 20, imgLo, imgHi,
            lo, hi, (unsigned int)(unsigned long)stack.AllocationBase, (unsigned int)(unsigned long)tib->StackBase);
}

#else

/**
 * Runs the program again with address-space randomisation off, once, before any constructor (.preinit_array).
 * Randomised, the kernel starts the brk heap up to 32 MB past the executable, inside the arena's place below 64 MB;
 * without it the heap starts right after .bss, and when its growth reaches the arena the C library continues in mmap.
 * Every run then also gets the same addresses (stacks, libraries), as under gdb. SSX3_ASLR=1 keeps randomisation; if
 * the heap then lies in the arena's place, MemMapRam stops with "cannot map the game arena".
 *
 * @param argc  unused
 * @param argv  the program's arguments, passed on
 * @param envp  its environment, passed on
 */
static void NoRandomize(int argc, char** argv, char** envp)
{
    int p = personality(0xFFFFFFFFu);
    (void)argc;
    if (p == -1 || (p & ADDR_NO_RANDOMIZE) || getenv("SSX3_ASLR"))
        return;
    if (personality((unsigned int)p | ADDR_NO_RANDOMIZE) == -1)
        return;
    execve("/proc/self/exe", argv, envp);
    HostLog("mem", "re-exec without address randomisation failed; continuing randomised");
}

__attribute__((section(".preinit_array"), used)) static void (*const kNoRandomize)(int, char**, char**) = NoRandomize;

/** Maps @p fd's first @p size bytes at @p addr and at both mirrors (all fixed; fatal if a place is taken). */
static void MapWithMirrors(int fd, unsigned int addr, unsigned int size, int replace, const char* what)
{
    int i;
    for (i = -1; i < 2; i++) {
        unsigned int at = i < 0 ? addr : addr + kMirrors[i];
        void* want = (void*)(unsigned long)at;
        int fixed = i < 0 && replace ? MAP_FIXED : MAP_FIXED_NOREPLACE;
        if (mmap(want, size, PROT_READ | PROT_WRITE, MAP_SHARED | fixed, fd, 0) != want)
            HostFatal("mem", "cannot map %s (%u KB) at %p", what, size >> 10, want);
    }
}

static int NewRam(const char* name, unsigned int size)
{
    int fd = memfd_create(name, MFD_CLOEXEC);
    if (fd < 0 || ftruncate(fd, size) != 0)
        HostFatal("mem", "memfd_create / ftruncate %s (%u KB) failed", name, size >> 10);
    return fd;
}

/** The executable's writable LOAD segments past its RELRO part: .data and .bss (the first object is the program). */
static int FindData(struct dl_phdr_info* info, size_t size, void* out)
{
    unsigned int* range = out;
    unsigned int relroEnd = 0, lo = ~0u, hi = 0;
    int i;
    (void)size;
    for (i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr)* ph = &info->dlpi_phdr[i];
        if (ph->p_type == PT_GNU_RELRO)
            relroEnd = (unsigned int)(info->dlpi_addr + ph->p_vaddr + ph->p_memsz);
    }
    for (i = 0; i < info->dlpi_phnum; i++) {
        const ElfW(Phdr)* ph = &info->dlpi_phdr[i];
        unsigned int a = (unsigned int)(info->dlpi_addr + ph->p_vaddr), b = a + (unsigned int)ph->p_memsz;
        if (ph->p_type != PT_LOAD || !(ph->p_flags & PF_W) || b <= relroEnd)
            continue;
        if (a < relroEnd)
            a = relroEnd;
        if (a < lo)
            lo = a;
        if (b > hi)
            hi = b;
    }
    range[0] = lo & ~(PAGE - 1);
    range[1] = (hi + PAGE - 1) & ~(PAGE - 1);
    return 1;
}

/**
 * Before the game's constructors (priority 102, after hwmap.c's windows): the arena, and the executable's .data /
 * .bss moved onto a shared mapping (contents copied, then mapped over themselves) so both can have mirrors.
 */
__attribute__((constructor(102))) static void MemMapRam(void)
{
    unsigned int data[2] = { 0, 0 };
    int fd = NewRam("ee-arena", ARENA_SIZE);
    MapWithMirrors(fd, ARENA_BASE, ARENA_SIZE, 0, "the game arena");
    close(fd);
    gArena = (char*)(unsigned long)ARENA_BASE;

    dl_iterate_phdr(FindData, data);
    if (data[1] <= data[0] || data[1] >= kMirrors[0])
        HostFatal("mem", "unexpected writable segments %#x..%#x", data[0], data[1]);
    fd = NewRam("ee-data", data[1] - data[0]);
    if (pwrite(fd, (void*)(unsigned long)data[0], data[1] - data[0], 0) != (ssize_t)(data[1] - data[0]))
        HostFatal("mem", "copying .data / .bss failed");
    MapWithMirrors(fd, data[0], data[1] - data[0], 1, ".data / .bss");
    close(fd);
    LayoutCheck(data[0], data[1], 0);
    HostLog("mem", "game arena %p (%u MB) and .data / .bss %#x..%#x, mirrored at +0x20000000 and +0x30000000",
            gArena, ARENA_SIZE >> 20, data[0], data[1]);
}

#endif /* _WIN32 */

static char* Arena(void)
{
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
