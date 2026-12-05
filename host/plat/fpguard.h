// Host platform layer: the FP control-state guard (round N0E, notes/online/ROLLBACK_HOST.md). Never compiled by the
// PS2 build.
#ifndef HOST_PLAT_FPGUARD_H
#define HOST_PLAT_FPGUARD_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Checks the calling thread's FP control state against the one the simulation must run with: MXCSR's control bits
 * (exception masks, rounding, flush-to-zero, denormals-are-zero; the sticky flags are ignored) and the x87 control
 * word (masks, precision, rounding). A difference (a driver, overlay or audio DLL that changed it on this thread) is
 * restored at once and logged, once per thread and value. EE threads call it whenever they take the baton
 * (eekernel.c), so every simulation tick starts with it; it costs two stores and a compare.
 */
void FpGuardCheck(void);

/** How many checks found and restored a changed state (for tests and the log). */
unsigned int FpGuardRestores(void);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_FPGUARD_H */
