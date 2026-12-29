// Host platform layer: the EE hardware windows (hwmap.c) and the register behaviours on them (eedevices.c).
// Host builds only.
#ifndef HOST_PLAT_HWMAP_H
#define HOST_PLAT_HWMAP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define HW_REGS_BASE 0x10000000u    // timers, IPU, GIF, VIF, FIFOs, DMAC, INTC, SIF
#define HW_REGS_SIZE 0x10000u
#define HW_GS_BASE 0x12000000u      // the GS privileged registers
#define HW_GS_SIZE 0x2000u

// ---- a register, with its behaviour (eedevices.c): the host's versions of the game's functions that use one ----

/**
 * What a 32-bit load of the register at PS2 address @p addr gives (a timer's count from the EE clock, the GS's field).
 */
uint32_t EeRegRead32(unsigned int addr);
/** What a 32-bit store there does (a flag written 1 to clear, a timer or a DMA channel started). */
void EeRegWrite32(unsigned int addr, uint32_t value);

/** EeRegRead32's first half: refreshes the registers that hold live values on @p addr's page. */
void EeRegPrepare(unsigned int addr);
/** EeRegWrite32's second half: the behaviour of a write at @p addr whose value is in the register; @p before: the
 *  four words from (addr & ~15) on as they were. */
void EeRegWritten(unsigned int addr, const uint32_t before[4]);

/** Platform-side register access: the register's value alone, no behaviour. */
uint32_t HwRead32(unsigned int addr);
void HwWrite32(unsigned int addr, uint32_t value);
/** The host memory of the register at @p addr (fatal when it is none). */
uint32_t* HwRegister(unsigned int addr);

/** The register's name in the EE's manual, or NULL; @p buf holds a built one. */
const char* EeRegName(unsigned int addr, char buf[16]);

/**
 * For a crash report: when @p addr is an address only the PS2 has (a hardware register, an uncached view of memory),
 * says so in @p out. @return 1 then, else 0
 */
int HwDescribe(unsigned int addr, char* out, int size);

/** Development builds: prints the accesses the watch caught to stderr (also at exit and on SIGUSR1 / SIGTERM /
 *  SIGINT). Nothing in a release. */
void HwDumpCounts(void);

#ifdef _WIN32
/** Windows: [lo, hi) is reserved EE-mirror space over memory Windows cannot alias (no access; the watch covers it). */
void HwMirrorRange(unsigned int lo, unsigned int hi);
#endif

// ---- eedevices.c: what the EE kernel (eekernel.c) asks of the devices ----

/** The registers' first values (called once by hwmap.c). */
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
