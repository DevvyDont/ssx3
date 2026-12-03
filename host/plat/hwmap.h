// Host platform layer: the EE hardware windows (hwmap.c) and the register behaviours on them (eedevices.c).
// Host builds only.
#ifndef HOST_PLAT_HWMAP_H
#define HOST_PLAT_HWMAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Called before a trapped access to @p page executes: refresh the registers that read live values (a counter). */
typedef void (*HwPrepare)(unsigned int page);
/**
 * Called after a write at @p addr (the faulting address) executed; @p before holds its 4 KB page as it was, so the
 * hook sees the written value in memory and the old one in @p before: it applies the register's behaviour.
 */
typedef void (*HwWritten)(unsigned int addr, const unsigned char* before);

/**
 * Traps every write to the 4 KB register @p page (and every read too when @p reads): the access runs on the real
 * memory, single-stepped, with @p prepare before it and @p written after a write. Either hook may be NULL.
 */
void HwTrapPage(unsigned int page, int reads, HwPrepare prepare, HwWritten written);

/** Names a register for the access counts (HwDumpCounts). */
void HwNameRegister(unsigned int addr, const char* name);

/** Platform-side register access: no trap, not counted. */
uint32_t HwRead32(unsigned int addr);
void HwWrite32(unsigned int addr, uint32_t value);

/** Prints the trapped reads and writes per register to stderr (also at exit and on SIGUSR1 / SIGTERM / SIGINT). */
void HwDumpCounts(void);

#ifdef _WIN32
/** Windows: [lo, hi) is reserved EE-mirror space over memory Windows cannot alias; accesses there are emulated. */
void HwMirrorRange(unsigned int lo, unsigned int hi);
#endif

// ---- eedevices.c: what the EE kernel (eekernel.c) asks of the devices ----

/** Installs the register behaviours (called once by hwmap.c after mapping the windows). */
void EeDevicesInstall(void);

/** Timer compare events due by @p nowNs: a bit mask of timers 0-3 (INTC 9-12); EQUF is set on each. */
unsigned int HwTimersDue(uint64_t nowNs);

/** The host time of the next timer compare event, or UINT64_MAX. */
uint64_t HwTimersNextDue(void);

/** DMAC channel @p channel's interrupt mask bit (D_STAT CIM): set or clear it; returns its previous state. */
int HwDmacEnable(int channel, int enable);

/** Clears DMAC channel @p channel's completion bit (D_STAT CIS) once its handlers ran. */
void HwDmacAcknowledge(int channel);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_HWMAP_H */
