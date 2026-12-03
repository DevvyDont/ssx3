// Host platform layer: what the EE kernel shim (eekernel.c) offers the other platform modules. Host builds only.
#ifndef HOST_PLAT_EEKERNEL_H
#define HOST_PLAT_EEKERNEL_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Queues a device completion: fn(arg) runs as an interrupt handler (its i* kernel calls allowed) at the next
 * scheduling point, so the caller that started the device returns first, as on the PS2.
 */
void HostRaiseInterrupt(void (*fn)(int), int arg);

/** Runs DMAC channel @p channel's handlers and acknowledges it (eedevices.c queues it on a completion). */
void HostDmacInterrupt(int channel);

/** The number of vblanks delivered so far. */
unsigned long long HostVblankCount(void);

/**
 * The EE clock in ns: the host's monotonic clock, run SSX3_SPEED times faster when that is set (a debug option for
 * soaks and sweeps; see HostClockSpeed). Every virtual time source (vblank, alarms, timers, the cycle counter) reads
 * it, so the game sees a consistent clock.
 */
unsigned long long HostEeNowNs(void);

/** SSX3_SPEED: the EE clock's speed-up (1 = real time, the default; 2..16 run the game that many times faster). */
unsigned int HostClockSpeed(void);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_EEKERNEL_H */
