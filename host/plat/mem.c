// Host platform layer: plat/mem, the EE's main memory as the game manages it (docs/port/PLATFORM.md).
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
// Windows (docs/port/WIN32.md, "Memory layout"): the image's .data / .bss cannot be remapped (they belong to the
// image's own section view), and the host thread stacks sit low too, so 0x20000000-0x3FFFFFFF is reserved without
// access: the game's code on the host makes none there (round NOFAULT). A development build's hwmap.c watches it,
// counts an access and makes it on the real page (HwMirrorRange); in a release it ends in the crash report. The loader
// fills the low 64 MB before the image's first instruction, so the arena is a section of the image
// itself, its mirrors like the others (MemMapRam below).
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include "arena.h"
#include "hostlog.h"
#include "hwmap.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <link.h>
#include <sys/mman.h>
#include <sys/personality.h>
#include <time.h>
#include <unistd.h>
#endif

// Where it goes: low, as the PS2's main memory is (0x00000000-0x01FFFFFF).
// - The game's code treats addresses as ints in places (dlmalloc's sizes and comparisons), so an arena above
//   0x80000000, where Linux puts mmap by default for a 32-bit process, would be negative.
// - The world cache keeps a stream block's address as (address >> 2) in 24 bits (tWorldCacheDataTag), which reaches
//   64 MB (RACE.md, crash 3: at 0x08000000 the first resolved instance lost bit 27 of its model's address). Since round
//   MEM1 an address at or above 64 MB is stored "far" (include/world/wctag.h): the field holds a marker and the whole
//   address sits in the tag word's shadow (PlatWcTagSet below), so the arena reaches past 64 MB.
// - MEMSYS_validaddress (memstd's free-list check) wants game addresses in 0x00100000-0x07FFFFFF, and the EE mirrors
//   (`(pointer & 0x0FFFFFFF) | 0x20000000`) want them below 256 MB: so the arena and the executable's .data / .bss
//   lie below 128 MB (GAME_LIMIT). LayoutCheck stops at startup if either range moves above (both hosts).
// The PS2 has 32 MB, of which the game's arena gets about 26; the host's polymorphic objects are a little larger than
// the EE's (clang's vptr placement). The arena takes what lies between 20 MB and 128 MB: 108 MB (round MEM1; it was
// 44 MB below 64 MB from round B1, 48 MB from 16 MB before). A race uses about 25 MB of it (the dedicated server of a
// six-human race); a free ride's section pool for six riders on six locations takes most of the rest
// (pc/net/freeride.cpp kPoolBlocks; docs/port/LIMITS.md). Nothing above the heap's high-water mark is touched, so the
// size costs address space, not memory.
// The executable sits below it on both hosts, and its code and static data grow with the PC features: at fork
// b4a5bd9a the -O0 images ended near 16 MB. Linux's C library brk heap starts right after the image and stops at the
// arena (NoRandomize, ReserveArena below); the Windows image's .bss (gArenaImage) holds the arena's range (MemMapRam
// below). tools/pc/layout_check.py (tools/full_check.sh) fails a build whose image ends less than 2 MB below it.
// The executable starts at IMAGE_BASE on both hosts, the PS2 executable's own address (round B2: 3 MB more room than
// the linkers' default 0x400000; tools/pc/host_build.py's Linux link, host_win32.IMAGE_BASE).
#define ARENA_SIZE (108u * 1024u * 1024u)
#define ARENA_BASE 0x01400000u
#define IMAGE_BASE 0x00100000u
#define GAME_LIMIT 0x08000000u      // MEMSYS_validaddress's main memory: every game object below 128 MB
#define WC_TAG_REACH 0x04000000u    // what a world cache tag's 24-bit (address >> 2) reaches; far above (wctag.h)
#define WC_TAG_FAR 1u               // include/world/wctag.h kWcTagFar (the game's headers are not host/'s)
#define PAGE 4096u

static const unsigned int kMirrors[2] = { 0x20000000u, 0x30000000u };

static char* gArena;
#ifdef _WIN32
static int gArenaWatched;            // the arena is a MEM_WRITE_WATCH allocation (MemMapRam)
#endif

static void HeapShift(void);
static void MapLog(void);
static void WcShadowMap(void);
#ifdef _WIN32
static void AddressSoak(void);
#endif

/** hostobj.cpp: the live PlatHostObjectAlloc objects, one "hostobj ADDRESS SIZE TAG" line each. */
void PlatHostObjectList(FILE* f);

/**
 * Stops the process when the game's memory lies where the game cannot use it (both hosts, after mapping): the arena
 * and the executable's .data / .bss must lie below GAME_LIMIT and apart, and on Windows the main stack below
 * 0x10000000 (hwmap.c finds the real page of a watched mirror access by clearing the mirror bits). A change that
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
                  "(MEMSYS_validaddress's main memory)", ARENA_BASE,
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
// thing mapped before all of them, so it holds the arena's range itself: a zero-filled array, gArenaImage (no bytes
// in the file), the last of the image's uninitialised data. It starts below ARENA_BASE (after code and data) and is
// long enough to cover the arena's range up to 128 MB from any start above the image base (IMAGE_BASE,
// host_win32.IMAGE_BASE); the arena is that range of it (round MEM1: 127 MB; the image now ends past 128 MB, and the
// loader's later allocations, the main stack first, follow it, all below the hardware windows at 0x10000000). Image
// pages cannot be aliased, so the arena has no mirrors, as .data / .bss have none: the game made no arena mirror
// access at the title, in the FE or loading a race (a development build's hwmap.c counts them).
//
// Round AV3 (docs/port/ANTIVIRUS.md 8): the array is ordinary .bss, as compilers give big zero-filled data: lld
// merges .bss into .data (its default rule, as link.exe's), so the image has no section of its own for it (it was a
// custom-named `.arena` section with no file bytes, UPX's first section's shape). Its place is still fixed: COFF's
// grouped sections sort by the name after '$', so `.bss$~arena` ('~' after every letter, digit and '_') comes after
// every other .bss contribution, the last thing in .data; MemMapRam checks that nothing follows it in its section
// (game data past it would lie above 128 MB) and host_win32.check_layout checks the linked image.
#define ARENA_SPAN 0x07F00000u      // ARENA_BASE + ARENA_SIZE - the image base
__asm__(".section \".bss$~arena\",\"bw\"\n.p2align 12\n.globl _gArenaImage\n_gArenaImage:\n.zero 0x7F00000\n.text");
typedef char ArenaSpanCheck[ARENA_SPAN == ARENA_BASE + ARENA_SIZE - IMAGE_BASE ? 1 : -1];
extern char gArenaImage[];

/** Reserves the free parts of [lo, hi) as mirror space without access (watched in a development build: hwmap.c). */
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
            HostLog("mem", "mirror space %#x..%#x is in use (state %#lx): not reserved", at, end,
                    (unsigned long)mi.State);
        }
        at = end;
    }
}

/**
 * The image's writable data below @p below (.data with .bss up to the arena, which @p below starts: the game's data;
 * not the arena, nor the unwind tables and .tls after it) -> [lo, hi), and the whole image -> [imgLo, imgHi). Round
 * AV3: @p end gets the end of the section holding @p below (the arena's: nothing may follow it there).
 */
static void ImageData(unsigned int below, unsigned int* lo, unsigned int* hi, unsigned int* imgLo,
                      unsigned int* imgHi, unsigned int* end)
{
    unsigned char* base = (unsigned char*)GetModuleHandleA(NULL);
    IMAGE_NT_HEADERS* nt = (IMAGE_NT_HEADERS*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    IMAGE_SECTION_HEADER* sec = IMAGE_FIRST_SECTION(nt);
    unsigned int i;
    *lo = ~0u;
    *hi = 0;
    *imgLo = (unsigned int)(unsigned long)base;
    *imgHi = *imgLo + nt->OptionalHeader.SizeOfImage;
    *end = 0;
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++, sec++) {
        unsigned int a = (unsigned int)(unsigned long)base + sec->VirtualAddress, b = a + sec->Misc.VirtualSize;
        if (!(sec->Characteristics & IMAGE_SCN_MEM_WRITE) || a >= below)
            continue;
        if (b > below) {            // round AV3: the arena's section (.data, .bss merged in): its data stops there
            *end = b;
            b = below;
        }
        if (a < *lo)
            *lo = a;
        if (b > *hi)
            *hi = b;
    }
}

/**
 * Before the game's constructors (priority 102, after hwmap.c's windows): the arena is the image's gArenaImage
 * (checked: it must cover the arena's range and end the image's data), the mirror space is reserved for emulation,
 * and the layout is checked.
 */
__attribute__((constructor(102))) static void MemMapRam(void)
{
    unsigned int sec = (unsigned int)(unsigned long)gArenaImage, lo, hi, imgLo, imgHi, end;
    NT_TIB* tib = (NT_TIB*)NtCurrentTeb();
    MEMORY_BASIC_INFORMATION stack;
    int i;
    if (sec > ARENA_BASE || sec + ARENA_SPAN < ARENA_BASE + ARENA_SIZE)
        HostFatal("mem", "layout: the image's arena %#x..%#x does not cover the game arena %#x..%#x (image "
                  "base moved, or the code and data before it grew past the arena: WIN32.md, Memory layout)", sec,
                  sec + ARENA_SPAN, ARENA_BASE, ARENA_BASE + ARENA_SIZE);
    gArena = (char*)(unsigned long)ARENA_BASE;
    for (i = 0; i < 2; i++)
        ReserveMirrors(kMirrors[i], kMirrors[i] + 0x10000000u);
    ImageData(sec, &lo, &hi, &imgLo, &imgHi, &end);
    if (end > sec + ARENA_SPAN)     // round AV3: the arena must be the last of .data / .bss (see gArenaImage)
        HostFatal("mem", "layout: the image's data goes on past the arena's end %#x (to %#x): the arena must be the "
                  "last .bss (the section .bss$~arena: WIN32.md, Memory layout)", sec + ARENA_SPAN, end);
    LayoutCheck(lo, hi, (unsigned int)(unsigned long)tib->StackBase);
    if (!VirtualQuery(tib->StackLimit, &stack, sizeof stack))
        stack.AllocationBase = tib->StackLimit;
    HostLog("mem", "game arena %p (%u MB) in the image's .bss; image %#x..%#x (.data / .bss %#x..%#x, %u KB "
            "below the arena), main stack %#x..%#x: mirrors at +0x20000000 and +0x30000000 emulated", gArena,
            ARENA_SIZE >> 20, imgLo, imgHi, lo, hi, (ARENA_BASE - hi) >> 10,
            (unsigned int)(unsigned long)stack.AllocationBase, (unsigned int)(unsigned long)tib->StackBase);
    WcShadowMap();
    MapLog();
    HeapShift();
    AddressSoak();
}

/**
 * SSX3_ADDR_SOAK=MB (round N3D, a test of the large-address-aware exe; docs/online/ROLLBACK.md section 14): the free
 * address space below MB megabytes (default 2048) is reserved before the game starts, so the host's later memory (its
 * heap's new segments, the large blocks, the rollback's points, the graphics driver's, the threads' stacks) lies above
 * it: pointers past 2 GB, negative as an int, everywhere the host hands one to the game.
 */
static void AddressSoak(void)
{
    const char* e = getenv("SSX3_ADDR_SOAK");
    unsigned long long below, a = 0x10000, kept = 0;
    MEMORY_BASIC_INFORMATION mi;
    if (!e || !*e)
        return;
    below = (unsigned long long)(atoi(e) > 0 ? atoi(e) : 2048) << 20;
    while (a < below && VirtualQuery((void*)(unsigned long)a, &mi, sizeof mi)) {
        unsigned long long base = (unsigned long long)(unsigned long)mi.BaseAddress;
        unsigned long long end = base + mi.RegionSize, lo = (base + 0xFFFF) & ~0xFFFFull;
        if (end > below)
            end = below;
        if (mi.State == MEM_FREE && end > lo
            && VirtualAlloc((void*)(unsigned long)lo, (SIZE_T)(end - lo), MEM_RESERVE, PAGE_NOACCESS))
            kept += end - lo;
        if (base + mi.RegionSize <= a)
            break;
        a = base + mi.RegionSize;
    }
    HostLog("mem", "SSX3_ADDR_SOAK: %llu MB of free address space below %#llx reserved: the host's later memory lies "
            "above it", kept >> 20, below);
}

#else

/**
 * Runs the program again with address-space randomisation off, once, before any constructor (.preinit_array).
 * Randomised, the kernel starts the brk heap up to 32 MB past the executable, inside the arena's place below 64 MB;
 * without it the heap starts right after .bss. Every run then also gets the same addresses (stacks, libraries), as
 * under gdb. SSX3_ASLR=1 keeps randomisation; if the heap then lies in the arena's place, MemMapRam stops with "cannot
 * map the game arena".
 *
 * @param argv  the program's arguments, passed on
 * @param envp  its environment, passed on
 */
static void NoRandomize(char** argv, char** envp)
{
    int p = personality(0xFFFFFFFFu);
    if (p == -1 || (p & ADDR_NO_RANDOMIZE) || getenv("SSX3_ASLR"))
        return;
    if (personality((unsigned int)p | ADDR_NO_RANDOMIZE) == -1)
        return;
    execve("/proc/self/exe", argv, envp);
    HostLog("mem", "re-exec without address randomisation failed; continuing randomised");
}

static int gArenaReserved;          // ReserveArena holds the arena's place (MemMapRam maps over it)
static unsigned int gStartBrk;      // the C library's brk heap's end then

/**
 * Holds the arena's place (address space only, no memory) before the libraries' and the game's constructors run, so
 * the C library's brk heap, which starts right after .bss, can never grow into it: the kernel refuses a brk that
 * reaches a mapping, and the C library's malloc then continues in mmap, far above 64 MB. Without it every constructor
 * before MemMapRam allocated from the brk heap (about 400 KB), and once the image's end came within 390 KB of the
 * arena (round R2E's -O0 build) that heap had reached it before MemMapRam could map the arena ("cannot map the game
 * arena"; docs/port/BOOT.md, Memory layout).
 */
static void ReserveArena(void)
{
    void* want = (void*)(unsigned long)ARENA_BASE;
    void* got;
    gStartBrk = (unsigned int)(unsigned long)sbrk(0);
    got = mmap(want, ARENA_SIZE, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0);
    if (got == want)
        gArenaReserved = 1;
    else if (got != MAP_FAILED)
        munmap(got, ARENA_SIZE);        // a kernel without MAP_FIXED_NOREPLACE placed it elsewhere
}

/**
 * .preinit_array: runs before every constructor, the libraries' included. Address randomisation off (a re-exec), then
 * the arena's place held.
 *
 * @param argc  unused
 * @param argv  the program's arguments
 * @param envp  its environment
 */
static void PreInit(int argc, char** argv, char** envp)
{
    (void)argc;
    NoRandomize(argv, envp);
    ReserveArena();
}

__attribute__((section(".preinit_array"), used)) static void (*const kPreInit)(int, char**, char**) = PreInit;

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
    if (!gArenaReserved)
        HostLog("mem", "the arena's place %#x..%#x was not free before the constructors (the brk heap ended at %#x)",
                ARENA_BASE, ARENA_BASE + ARENA_SIZE, gStartBrk);
    MapWithMirrors(fd, ARENA_BASE, ARENA_SIZE, gArenaReserved, "the game arena");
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
    HostLog("mem", "game arena %p (%u MB) and .data / .bss %#x..%#x, mirrored at +0x20000000 and +0x30000000; "
            "the image ends %u KB below the arena; brk heap end %#x at start-up, %#x now (then mmap)",
            gArena, ARENA_SIZE >> 20, data[0], data[1], (ARENA_BASE - data[1]) >> 10, gStartBrk,
            (unsigned int)(unsigned long)sbrk(0));
    WcShadowMap();
    MapLog();
    HeapShift();
}

#endif /* _WIN32 */

/**
 * SSX3_MEM_MAP=1 (round B2): what occupies the address space below 0x10000000 when the arena is mapped, one "[mem]
 * map" line per allocation (Windows: VirtualQuery's, among them the loader's early stacks, heaps and section views;
 * Linux: /proc/self/maps), so a change of the image base or of the arena can be checked against everything else that
 * lives low (docs/port/WIN32.md and BOOT.md, "Memory layout").
 */
static void MapLog(void)
{
#ifdef _WIN32
    unsigned int at = 0x10000;
    MEMORY_BASIC_INFORMATION mi;
    if (!getenv("SSX3_MEM_MAP"))
        return;
    while (at < 0x10000000u && VirtualQuery((void*)(unsigned long)at, &mi, sizeof mi)) {
        unsigned int base = (unsigned int)(unsigned long)mi.AllocationBase, end = at, committed = 0;
        unsigned long type = mi.Type;
        if (mi.State == MEM_FREE) {
            at = (unsigned int)(unsigned long)mi.BaseAddress + (unsigned int)mi.RegionSize;
            continue;
        }
        do {                            // the allocation's regions, merged
            if (mi.State == MEM_COMMIT)
                committed += (unsigned int)mi.RegionSize;
            end = (unsigned int)(unsigned long)mi.BaseAddress + (unsigned int)mi.RegionSize;
        } while (end < 0x10000000u && VirtualQuery((void*)(unsigned long)end, &mi, sizeof mi)
                 && mi.State != MEM_FREE && (unsigned int)(unsigned long)mi.AllocationBase == base);
        HostLog("mem", "map %08x..%08x %6u KB %-7s (%u KB committed)", base, end, (end - base) >> 10,
                type == MEM_IMAGE ? "image" : type == MEM_MAPPED ? "mapped" : "private", committed >> 10);
        if (end <= at)
            break;
        at = end;
    }
#else
    FILE* maps;
    char line[512];
    if (!getenv("SSX3_MEM_MAP") || !(maps = fopen("/proc/self/maps", "r")))
        return;
    while (fgets(line, sizeof line, maps)) {
        unsigned long lo;
        if (sscanf(line, "%lx", &lo) == 1 && lo < 0x10000000ul)
            HostLog("mem", "map %.*s", (int)strcspn(line, "\n"), line);
    }
    fclose(maps);
#endif
}

/**
 * SSX3_HEAPSHIFT=KB (tools/pc/arena_scan.py's differential scan, round N0E): moves the host's own memory before the
 * game starts: KB kilobytes of the C library's heap taken (16 blocks, kept) and as much address space reserved, so
 * every host-heap, mmap and DLL-allocated address of the run differs from a run without it while the game, in
 * lockstep, does the same. An arena word that differs between the two runs' dumps depends on host memory.
 */
static void HeapShift(void)
{
    const char* e = getenv("SSX3_HEAPSHIFT");
    unsigned int kb = e ? (unsigned int)atoi(e) : 0, i;
    if (!kb)
        return;
    for (i = 0; i < 16; i++)
        if (!malloc(kb * 64u))
            break;
#ifdef _WIN32
    VirtualAlloc(NULL, kb * 1024u, MEM_RESERVE, PAGE_NOACCESS);
#else
    mmap(NULL, kb * 1024u, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
#endif
    HostLog("mem", "SSX3_HEAPSHIFT: the host heap and address space moved by %u KB", kb);
}

// ---- the world cache tags' shadow (round MEM1; include/world/wctag.h, docs/port/LIMITS.md) -----------------------
//
// A tag word holds (address >> 2) in 24 bits: 64 MB. A tag whose address lies at or above that is "far": its field
// holds kWcTagFar and the address sits in the word's shadow, a host mapping with one word per arena word, at the tag
// word's offset in the arena (tag tables are game-heap allocations, so every tag word lies in the arena). Only the
// pages of the tag tables are ever touched. The shadow is outside the rollback set (wctag.h says why).

static unsigned int* gWcShadow;      // the shadow: gWcShadow[(word - ARENA_BASE) / 4]
static int gWcAllFar;                // SSX3_WC_TAG_FAR=1: every tag far (a test: each decoder reads the shadow)
static int gWcFarSeen;               // a tag at or above 64 MB stored far (logged once: the form in use)

/** Maps the shadow (address space for the whole arena; untouched pages cost nothing). */
static void WcShadowMap(void)
{
    const char* e = getenv("SSX3_WC_TAG_FAR");
#ifdef _WIN32
    gWcShadow = VirtualAlloc(NULL, ARENA_SIZE, MEM_RESERVE | MEM_COMMIT | MEM_TOP_DOWN, PAGE_READWRITE);
#else
    void* p = mmap(NULL, ARENA_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    gWcShadow = p == MAP_FAILED ? NULL : p;
#endif
    if (!gWcShadow)
        HostFatal("mem", "cannot map the world cache tags' shadow (%u MB of address space)", ARENA_SIZE >> 20);
    gWcAllFar = e && atoi(e) != 0;
    if (gWcAllFar)
        HostLog("mem", "SSX3_WC_TAG_FAR: every world cache tag is stored far (its address in the shadow)");
}

/** The shadow word of tag word @p at (fatal outside the arena: no tag lives there). */
static unsigned int* WcShadowOf(unsigned int at, const char* what)
{
    if (at < ARENA_BASE || at > ARENA_BASE + ARENA_SIZE - 4 || (at & 3))
        HostFatal("mem", "a far world cache tag %s at %#x, outside the arena: a decoder holds a copy of the tag word, "
                  "not the word itself (include/world/wctag.h)", what, at);
    return &gWcShadow[(at - ARENA_BASE) >> 2];
}

void PlatWcTagSet(unsigned int* word, unsigned int address)
{
    unsigned int field;
    address &= ~3u;                 // retail keeps (address >> 2)
    if (address >= WC_TAG_REACH || (gWcAllFar && address)) {
        *WcShadowOf((unsigned int)(unsigned long)word, "set") = address;
        field = WC_TAG_FAR;
        if (address >= WC_TAG_REACH && !gWcFarSeen) {
            gWcFarSeen = 1;
            HostLog("mem", "the first world cache tag past 64 MB: %#x, stored far (its address in the shadow)",
                    address);
        }
    } else {
        field = address >> 2;
    }
    *word = (*word & 0xFFu) | field << 8;
}

unsigned int PlatWcTagFar(const unsigned int* word)
{
    return *WcShadowOf((unsigned int)(unsigned long)word, "read");
}

static char* Arena(void)
{
    return gArena;
}

/** The start of the game's arena (page aligned, so 64-byte aligned as systemInit's own start is). */
char* PlatHeapStart(void)
{
    return Arena();
}

/**
 * EndOfHeap: the end of the game's arena (the kernel's end of user memory on the PS2). With the presentation pool on
 * (online rollback, rollset.c) the heap ends where the pool begins.
 */
void* EndOfHeap(void)
{
    unsigned int lo, hi;
    if (PlatPresPoolOn()) {
        PlatPresPoolRange(&lo, &hi);
        return (char*)(unsigned long)lo;
    }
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

// ---- the arena for the rollback code (arena.h; docs/online/ROLLBACK_HOST.md) ------------------------------------

// TheDynamicMemMan (include/bx/dynamicmemman.h, cDynamicMemMan): the dlmalloc heap that is the whole arena (systemInit
// hands it PlatHeapStart() .. EndOfHeap()): MallocState, Heap (the free area's start), CoreTop (its sbrk point),
// HeapSize. malloc_state's max_sbrked_mem (+0x36C) is the most dlmorecore has handed out at once.
extern unsigned int TheDynamicMemMan[4];
#define DMM_STATE 0
#define DMM_HEAP 1
#define DMM_CORETOP 2
#define MSTATE_SBRKED 0x368u
#define MSTATE_MAX_SBRKED 0x36Cu

void PlatArenaRange(unsigned int* lo, unsigned int* hi)
{
    *lo = ARENA_BASE;
    *hi = ARENA_BASE + ARENA_SIZE;
}

unsigned int PlatArenaTop(void)
{
    unsigned int top = TheDynamicMemMan[DMM_CORETOP];
    return top ? top : ARENA_BASE;
}

unsigned int PlatArenaHighWater(void)
{
    unsigned int state = TheDynamicMemMan[DMM_STATE], top = PlatArenaTop(), peak;
    if (!state)
        return top;
    // contiguous sbrk from Heap: the core top is Heap + sbrked_mem, so its highest is Heap + max_sbrked_mem
    peak = TheDynamicMemMan[DMM_HEAP] + *(unsigned int*)(unsigned long)(state + MSTATE_MAX_SBRKED);
    return peak > top ? peak : top;
}

void PlatAllocFill(void* block, int size, unsigned int flags)
{
    static int fill = -2;               // SSX3_ALLOC_FILL's byte, -1 off, -2 not read yet
    if (fill == -2) {
        const char* e = getenv("SSX3_ALLOC_FILL");
        fill = e && *e ? (int)(strtoul(e, NULL, 16) & 0xFF) : -1;
        if (fill >= 0)
            HostLog("mem", "SSX3_ALLOC_FILL: new game-heap blocks and host objects filled with 0x%02x", fill);
    }
    if (fill >= 0 && block && size > 0 && !(flags & 0x80000000u))
        memset(block, fill, (size_t)size);
}

#ifdef _WIN32

int PlatArenaWrittenPages(unsigned int lo, unsigned int hi, unsigned int* pages, unsigned int max)
{
    ULONG_PTR count = max;
    ULONG granularity;
    if (!gArenaWatched || lo < ARENA_BASE || hi > ARENA_BASE + ARENA_SIZE || lo >= hi)
        return -1;
    if (GetWriteWatch(WRITE_WATCH_FLAG_RESET, (void*)(unsigned long)lo, hi - lo, (PVOID*)pages, &count,
                      &granularity) != 0)
        return -1;
    return (int)count;
}

#else

int PlatArenaWrittenPages(unsigned int lo, unsigned int hi, unsigned int* pages, unsigned int max)
{
    static int sPagemap = -2, sClear = -1;
    static unsigned long long* sBits;
    static unsigned int sBitsCap;
    unsigned int n = 0, i, np;
    if (lo < ARENA_BASE || hi > ARENA_BASE + ARENA_SIZE || lo >= hi)
        return -1;
    if (sPagemap == -2) {
        sPagemap = open("/proc/self/pagemap", O_RDONLY | O_CLOEXEC);
        sClear = open("/proc/self/clear_refs", O_WRONLY | O_CLOEXEC);
        if (sPagemap < 0 || sClear < 0)
            HostLog("mem", "soft-dirty tracking unavailable (/proc/self/pagemap, clear_refs)");
    }
    if (sPagemap < 0 || sClear < 0)
        return -1;
    np = (hi - lo) / PAGE;
    if (np > sBitsCap) {
        free(sBits);
        sBits = malloc(np * sizeof *sBits);
        sBitsCap = sBits ? np : 0;
        if (!sBits)
            return -1;
    }
    if (pread(sPagemap, sBits, np * sizeof *sBits, (off_t)(lo / PAGE) * 8) != (ssize_t)(np * sizeof *sBits))
        return -1;
    for (i = 0; i < np && n < max; i++)
        if (sBits[i] & (1ull << 55))            // soft-dirty
            pages[n++] = lo + i * PAGE;
    if (pwrite(sClear, "4", 1, 0) != 1)
        return -1;
    return (int)n;
}

#endif /* _WIN32 */

/** Writes @p n bytes at @p p to @p path (fatal-free: logs and gives up). */
static void DumpBytes(const char* path, const void* p, size_t n)
{
    FILE* f = fopen(path, "wb");
    if (!f || fwrite(p, 1, n, f) != n)
        HostLog("mem", "arena dump: cannot write %s", path);
    if (f)
        fclose(f);
}

void PlatArenaDump(const char* dir)
{
    char path[512];
    unsigned int top = (PlatArenaTop() + PAGE - 1) & ~(PAGE - 1), state = TheDynamicMemMan[DMM_STATE];
    FILE* f;
    snprintf(path, sizeof path, "%s/arena.bin", dir);
    DumpBytes(path, (const void*)(unsigned long)ARENA_BASE, top - ARENA_BASE);
    snprintf(path, sizeof path, "%s/arena.txt", dir);
    f = fopen(path, "w");
    if (!f) {
        HostLog("mem", "arena dump: cannot write %s", path);
        return;
    }
    fprintf(f, "base %#x\nend %#x\ndumped %#x\nstate %#x\nheap %#x\ncoretop %#x\nhighwater %#x\n", ARENA_BASE,
            ARENA_BASE + ARENA_SIZE, top, state, TheDynamicMemMan[DMM_HEAP], TheDynamicMemMan[DMM_CORETOP],
            PlatArenaHighWater());
    if (state)
        fprintf(f, "sbrked %#x\nmaxsbrked %#x\n", *(unsigned int*)(unsigned long)(state + MSTATE_SBRKED),
                *(unsigned int*)(unsigned long)(state + MSTATE_MAX_SBRKED));
    PlatHostObjectList(f);
#ifdef _WIN32
    {
        unsigned int at = 0x10000;
        MEMORY_BASIC_INFORMATION mi;
        while (at < 0xFFFF0000u && VirtualQuery((void*)(unsigned long)at, &mi, sizeof mi)) {
            unsigned int size = (unsigned int)mi.RegionSize;
            char name[260] = "";
            if (mi.State != MEM_FREE) {
                if (mi.Type == MEM_IMAGE)
                    GetModuleFileNameA((HMODULE)mi.AllocationBase, name, sizeof name);
                fprintf(f, "vq %08x %08x %08x state %lx type %lx protect %lx %s\n", at, at + size,
                        (unsigned int)(unsigned long)mi.AllocationBase, (unsigned long)mi.State,
                        (unsigned long)mi.Type, (unsigned long)mi.Protect, name);
            }
            if (at + size <= at)
                break;
            at += size;
        }
    }
#else
    {
        FILE* maps = fopen("/proc/self/maps", "r");
        char line[512];
        while (maps && fgets(line, sizeof line, maps))
            fprintf(f, "map %s", line);
        if (maps)
            fclose(maps);
    }
#endif
    fclose(f);
    HostLog("mem", "arena dump: %#x..%#x (core top %#x, high water %#x) to %s", ARENA_BASE, top,
            TheDynamicMemMan[DMM_CORETOP], PlatArenaHighWater(), dir);
}

/** A monotonic clock in nanoseconds (the write-tracking measurement). */
static unsigned long long TrackNs(void)
{
#ifdef _WIN32
    static LARGE_INTEGER sFreq;
    LARGE_INTEGER now;
    if (!sFreq.QuadPart)
        QueryPerformanceFrequency(&sFreq);
    QueryPerformanceCounter(&now);
    return (unsigned long long)now.QuadPart * 1000000000ull / (unsigned long long)sFreq.QuadPart;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (unsigned long long)ts.tv_sec * 1000000000ull + (unsigned long long)ts.tv_nsec;
#endif
}

void PlatArenaTrackTick(int tick)
{
    static unsigned int* sPages;
    static unsigned int sCalls, sPagesSum, sPagesMax, sFailed;
    static unsigned long long sNsSum, sNsMax;
    unsigned int hi = (PlatArenaHighWater() + PAGE - 1) & ~(PAGE - 1);
    unsigned long long t0;
    int n;
    if (!sPages && !(sPages = malloc((ARENA_SIZE / PAGE) * sizeof *sPages)))
        return;
    t0 = TrackNs();
    n = PlatArenaWrittenPages(ARENA_BASE, hi, sPages, ARENA_SIZE / PAGE);
    t0 = TrackNs() - t0;
    if (n < 0) {
        if (!sFailed++)
            HostLog("mem", "write tracking: unavailable on this arena");
        return;
    }
    if (sCalls++ == 0)
        return;                             // the first call only resets
    sPagesSum += (unsigned int)n;
    sPagesMax = (unsigned int)n > sPagesMax ? (unsigned int)n : sPagesMax;
    sNsSum += t0;
    sNsMax = t0 > sNsMax ? t0 : sNsMax;
    if ((sCalls - 1) % 600 == 0)
        HostLog("mem", "write tracking at race tick %d: %u ticks, %.1f pages a tick (max %u) of %u, %.3f ms a tick "
                "(max %.3f) incl. the reset", tick, sCalls - 1, (double)sPagesSum / (sCalls - 1), sPagesMax,
                (hi - ARENA_BASE) / PAGE, (double)sNsSum / (sCalls - 1) / 1e6, (double)sNsMax / 1e6);
}
