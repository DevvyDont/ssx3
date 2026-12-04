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

/** The host's monotonic clock in ns (not scaled by SSX3_SPEED). */
unsigned long long HostMonotonicNs(void);

/** The host time (HostMonotonicNs) the last vblank was delivered at. */
unsigned long long HostLastVblankNs(void);

/** The vblank period in host ns: 1001 / 60000 s, divided by SSX3_SPEED. */
unsigned long long HostVblankPeriodNs(void);

/**
 * Round F1 (notes/port/FRAMERATE.md): a presenter of in-between pictures (gfx/framepace.cpp). The kernel calls it on
 * the main thread (EE thread 1, the one that owns the window) while main waits for the game's next tick, and only
 * then (round F1_05: not in the waits inside a tick's update or render, a synchronous load's for one, which a picture
 * would make longer): when it idles until the next vblank or alarm (nothing else runs then), or while it waits for
 * the baton, the kernel lock released (the other EE threads run on meanwhile). So it must not touch game state: it
 * draws from its own copies, and locks the back end it shares with the other threads (texture uploads).
 */
typedef struct {
    /** The host time (HostMonotonicNs) the next picture is wanted at, or 0: none (nothing to show). */
    unsigned long long (*next)(void);
    /**
     * Presents one picture when it expects to be done by host time @p deadlineNs (the next vblank or alarm: a picture
     * must not hold the game's tick back). @return 1 when it presented, 0 when it did not (no time)
     */
    int (*present)(unsigned long long deadlineNs);
    /**
     * The semaphore main waits on between two ticks (cAppMan_mainLoop's ExecutionMan->wait(): cPS2ExecutionMan's
     * mSyncSema, which the timer thread signals once per tick), or 0 while it is not known: no pictures then.
     */
    int (*tickSema)(void);
} sHostPresenter;

/** Installs @p presenter (0: none; the kernel then waits as before). */
void HostSetPresenter(const sHostPresenter* presenter);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_EEKERNEL_H */
