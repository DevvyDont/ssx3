// Host platform layer: the EE system instructions (include/plat/eesystem.h) for the host build.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/). On the PS2 each of these is inline
// asm under `#if EE_INLINE_ASM`; every other build calls the functions below instead. Design: notes/port/PLATFORM.md
// (plat/core, plat/thread).
#define _POSIX_C_SOURCE 200809L

#include "plat/eesystem.h"
#include "eekernel.h"

#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/** `sync` / `sync.l`: a full fence, for the compiler and the CPU. */
void PlatSyncMemory(void)
{
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
}

// `ei` / `di` (PlatEnableInterrupts / PlatDisableInterrupts) are in eekernel.c: they mask the virtual INTC's delivery.

/** The EE clock: COP0 Count runs at the CPU clock, 294.912 MHz. */
#define EE_CLOCK_HZ 294912000u

/**
 * `mfc0 $9`: the EE cycle counter, emulated from the EE clock (HostEeNowNs) scaled to 294.912 MHz. It wraps at
 * 32 bits like COP0 Count (about every 14.6 s), so callers that subtract two readings keep working.
 */
unsigned int PlatCycleCount(void)
{
    uint64_t ns = HostEeNowNs();            // the EE clock (SSX3_SPEED scales it with the vblank)
    uint64_t cycles;

    // 294,912,000 / 10^9 = 4608 / 15625 exactly; splitting seconds and nanoseconds keeps the product in 64 bits
    cycles = ns / 1000000000ull * EE_CLOCK_HZ + ns % 1000000000ull * 4608u / 15625u;
    return (unsigned int)cycles;
}

/**
 * `break N`: a debugger trap. On the PS2 the game's callers never expect to continue (REAL_exit's break 0xFFFF, the
 * debug-break switch, a vblank handler's assert), so the host reports the code, raises SIGTRAP for a debugger, and
 * aborts if that returns.
 */
void PlatBreak(int code)
{
    fprintf(stderr, "PlatBreak(0x%X): EE break trap\n", (unsigned int)code);
    fflush(stderr);
#ifdef SIGTRAP
    raise(SIGTRAP);
#else
    __builtin_debugtrap();          // Windows: a breakpoint exception (a debugger stops; otherwise the crash report)
#endif
    abort();
}

/**
 * The `cache 0x14` loop: writes the data cache back and invalidates it, before DMA reads memory. Host caches are
 * coherent and the host has no DMA, so only the compiler ordering is kept.
 */
void PlatFlushDataCache(void)
{
    __atomic_signal_fence(__ATOMIC_SEQ_CST);
}
