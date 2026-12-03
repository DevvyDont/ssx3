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

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_EEKERNEL_H */
