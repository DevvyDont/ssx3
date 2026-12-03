// Host platform layer: the EE's fixed hardware address windows, mapped as plain memory (plat/core).
//
// The game reads and writes the EE's memory-mapped hardware at fixed addresses: DMA channel / INTC / timer / VIF /
// GIF registers, VU micro and data memory, the GS privileged registers, and the 16 KB scratchpad RAM. On the host
// each window is zeroed read-write memory mapped at its PS2 address before any constructor of the game runs. So a
// poll of a status register reads "idle" (zero), a write goes nowhere, and the scratchpad is ordinary RAM at
// 0x70000000, which the game's own pointers (0x70000000 + offset) reach unchanged.
//
// Where the boot needs a register to behave (a counter that advances, a status that changes, a DMA that copies),
// that one register gets a host behaviour in the module that owns it, and its owner documents it here.
// notes/port/BOOT.md logs which crash needed which window.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/).
#define _GNU_SOURCE

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

/** One fixed EE address window. */
typedef struct HwWindow {
    unsigned int base;      // the PS2 physical address (page aligned)
    unsigned int size;      // bytes (whole pages)
    const char* what;
} HwWindow;

// The windows (EE User's Manual, memory map). Uncached / accelerated mirrors (0x20000000, 0x30000000) are not
// mapped: no crash has shown the game using them on host memory yet.
static const HwWindow kHwWindows[] = {
    { 0x10000000u, 0x10000u, "EE registers (timers, IPU, GIF, VIF, FIFOs, DMAC, INTC, SIF)" },
    { 0x11000000u, 0x10000u, "VU0 / VU1 micro and data memory" },
    { 0x12000000u, 0x2000u, "GS privileged registers" },
    { 0x70000000u, 0x4000u, "scratchpad RAM" },
};

/**
 * Maps every window before anything else runs (constructor priority 101, the first one clang allows for user code;
 * the game's own static constructors run later, from main's __main). A window that cannot be placed at its
 * address (already taken, or refused) stops the process: the game would otherwise fault on its first access.
 */
__attribute__((constructor(101))) static void HwMapWindows(void)
{
    unsigned int i;

    for (i = 0; i < sizeof kHwWindows / sizeof kHwWindows[0]; i++) {
        const HwWindow* w = &kHwWindows[i];
        void* want = (void*)(unsigned long)w->base;
        void* got = mmap(want, w->size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE,
                         -1, 0);
        if (got != want) {
            fprintf(stderr, "hwmap: cannot map %s at 0x%08X (+0x%X): %s\n", w->what, w->base, w->size,
                    got == MAP_FAILED ? strerror(errno) : "placed elsewhere (kernel without MAP_FIXED_NOREPLACE?)");
            fflush(stderr);
            abort();
        }
    }
}
