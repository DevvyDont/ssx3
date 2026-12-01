#ifndef PLAT_EESYSTEM_H
#define PLAT_EESYSTEM_H
// PORT: the EE system instructions the game issues as inline asm, as platform functions. The PS2 build keeps its asm
// (`#if EE_INLINE_ASM`, eeasm.h); every other build calls these instead. Declared here only: the platform layer
// implements them (notes/port/PLATFORM.md: interrupts become virtual INTC events, so ei / di guard those).

#ifdef __cplusplus
extern "C" {
#endif

/** `sync` / `sync.l`: completes every outstanding memory access before the next one (before a DMA kick, or an ei). */
void PlatSyncMemory(void);

/** `ei`: enables interrupts again (the end of an interrupt handler or a critical section). */
void PlatEnableInterrupts(void);

/** `di`: disables interrupts (the start of a critical section). */
void PlatDisableInterrupts(void);

/** `mfc0 $9`: the CPU cycle counter (COP0 Count, the EE clock: 294.912 MHz), wrapping at 32 bits. */
unsigned int PlatCycleCount(void);

/** `break N`: a debugger trap with code N (an assertion or a fatal exit). */
void PlatBreak(int code);

/** The `cache 0x14` loop over every line: writes the whole data cache back to memory and invalidates it. */
void PlatFlushDataCache(void);

#ifdef __cplusplus
}
#endif

#endif /* PLAT_EESYSTEM_H */
