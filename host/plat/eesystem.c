// Host platform layer: the EE system instructions (include/plat/eesystem.h) for the host build.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/). On the PS2 each of these is inline
// asm under `#if EE_INLINE_ASM`; every other build calls the functions below instead. Design: notes/port/PLATFORM.md
// (plat/core, plat/thread).
#define _POSIX_C_SOURCE 200809L

#include "plat/eesystem.h"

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

// TODO(plat/thread): interrupts. PLATFORM.md item 3 (risk 3, "EE threading semantics") replaces the EE's interrupts
// with "virtual INTC" events (vblank at 59.94 Hz, the timer) that the EE-thread scheduler (host fibers, or OS
// threads holding one "EE baton") delivers only at its scheduling points. Then `di` / `ei` become a mask on that
// delivery, nesting as on the EE (a handler runs with interrupts disabled and ends with `ei`). Until that scheduler
// exists nothing delivers interrupts, so both are no-ops.

/** `ei`: enables interrupts again. A no-op until the virtual INTC exists (see the TODO above). */
void PlatEnableInterrupts(void)
{
}

/** `di`: disables interrupts. A no-op until the virtual INTC exists (see the TODO above). */
void PlatDisableInterrupts(void)
{
}

/** The EE clock: COP0 Count runs at the CPU clock, 294.912 MHz. */
#define EE_CLOCK_HZ 294912000u

/**
 * `mfc0 $9`: the EE cycle counter, emulated from the host's monotonic clock scaled to 294.912 MHz. It wraps at
 * 32 bits like COP0 Count (about every 14.6 s), so callers that subtract two readings keep working.
 */
unsigned int PlatCycleCount(void)
{
    struct timespec ts;
    uint64_t cycles;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    // 294,912,000 / 10^9 = 4608 / 15625 exactly; splitting seconds and nanoseconds keeps the product in 64 bits
    cycles = (uint64_t)ts.tv_sec * EE_CLOCK_HZ + (uint64_t)ts.tv_nsec * 4608u / 15625u;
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
    raise(SIGTRAP);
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
