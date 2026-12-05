// Host platform layer: SSX3_FPTRAP, an opt-in floating-point trap on the game's threads. Never compiled by the PS2
// build. notes/port/RIDER.md, "The FP trap switch".
#ifndef HOST_PLAT_FPTRAP_H
#define HOST_PLAT_FPTRAP_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Unmasks the SSE exceptions SSX3_FPTRAP asks for in the calling thread's MXCSR (MXCSR is per thread). The EE thread
 * entry (eekernel.c) calls it; the main thread is armed by the module's constructor. Does nothing when the switch is
 * off.
 */
void FpTrapThreadInit(void);

/** The MXCSR mask bits SSX3_FPTRAP clears (its unmasked exceptions; 0 when the switch is off): fpguard.c's expected. */
unsigned int FpTrapUnmasked(void);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_FPTRAP_H */
