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
/** Round FP2: the vblanks delivered late, after another in the same delivery (EE threads ran a field or more without
 *  a kernel entry: a slow picture); the game's update ticks catch up on them. */
unsigned long long HostVblankCaughtUp(void);

/**
 * The EE clock in ns: the host's monotonic clock, run SSX3_SPEED times faster when that is set (a debug option for
 * soaks and sweeps; see HostClockSpeed), or the virtual clock with SSX3_LOCKSTEP (HostLockstep: each reading by an EE
 * thread then costs a fixed bit of virtual time). Every virtual time source (vblank, alarms, timers, the cycle
 * counter) reads it, so the game sees a consistent clock.
 */
unsigned long long HostEeNowNs(void);

/**
 * Round D1: SSX3_LOCKSTEP=1, a test option for scripted runs (off by default): the EE clock is virtual, moved only by
 * the EE threads' own progress (a fixed cost per kernel entry and per clock reading, and a jump to the next interrupt
 * when they all wait), so a run is the same on any host under any load. @return 1 when it is on
 */
int HostLockstep(void);

/** SSX3_SPEED: the EE clock's speed-up (1 = real time, the default; 2..16 run the game that many times faster). */
unsigned int HostClockSpeed(void);

/** The host's monotonic clock in ns (not scaled by SSX3_SPEED). */
unsigned long long HostMonotonicNs(void);

/**
 * Round SP: the calling EE thread lets every other ready EE thread run until each waits, then runs on; no time passes
 * for the kernel (eekernel.c).
 */
void HostYieldEeThreads(void);

/**
 * Round R2 (plat/hostsleep.c): sleeps @p ns of host time, precisely: on Windows a high-resolution waitable timer and
 * a spin of at most 0.3 ms at the end (Windows' own timed waits end up to a millisecond late); elsewhere nanosleep.
 */
void HostSleepNs(unsigned long long ns);

#ifdef _WIN32
/**
 * Round R2: waits for the Windows handle @p handle (a HANDLE) until host time @p untilNs (HostMonotonicNs), with
 * HostSleepNs's timer. @return 1 when it was signalled (and so taken, for a semaphore), 0 at @p untilNs
 */
int HostWaitHandleNs(void* handle, unsigned long long untilNs);
#endif

/** The host time (HostMonotonicNs) the last vblank was delivered at. */
unsigned long long HostLastVblankNs(void);

/**
 * Round N1B, the online client's time dilation (docs/online/SESSION.md): the vblank, so the game's tick, comes
 * @p rate times as often as on NTSC (1.0: 59.94 Hz; clamped to 0.8 .. 32: above 1.25 only the catch-up's
 * fast-forward, round N1C, where the frames run back to back). From the next vblank on.
 */
void HostSetVblankRate(double rate);

/** The vblank period in host ns: 1001 / 60000 s (or the online pacer's, HostSetVblankRate), divided by SSX3_SPEED. */
unsigned long long HostVblankPeriodNs(void);

/**
 * Round P1 (plat/perf): the host time main (EE thread 1) has spent not running, in ns since the start: waiting for the
 * game's tick, a load, an alarm or the baton while other EE threads ran (the pacer's pictures in those waits included).
 */
unsigned long long HostMainWaitNs(void);

/** The calling host thread's EE thread id (1: the main thread; 0: a host-only thread), lock-free. */
int HostEeThreadSelf(void);

/**
 * Round P1: @p pump (plat/window's event pump, main's thread) runs before each vblank's handlers, so the timer thread's
 * pad sample sees the inputs that came since the last pump. When another EE thread delivers the vblank, main is woken
 * to pump (it must: SDL events belong to the window's thread) and the vblank waits for it (at most 1.5 ms); main
 * busy with a picture or the game's own work is not asked. 0 removes it.
 */
void HostSetInputPump(void (*pump)(void));

/** Round P1: the vblank pumps so far: @p direct (main delivered the vblank), @p woken (main was woken for it),
 *  @p missed (it did not answer in time), @p pumpNs (their total time), @p delayNs (the vblanks' total wait). */
void HostInputPumpStats(unsigned int* direct, unsigned int* woken, unsigned int* missed, unsigned long long* pumpNs,
                        unsigned long long* delayNs);

/**
 * Round F1 (docs/port/FRAMERATE.md): a presenter of in-between pictures (gfx/framepace.cpp). The kernel calls it on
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
     * Presents one picture when it expects to be done by host time @p deadlineNs (the next vblank: a picture must not
     * hold the game's tick back), waiting for the display (vsync) at most until @p untilNs (<= deadlineNs; round R2:
     * the next alarm, which a picture under way may delay, by its cost). Round R2: @p mayRunLate, main waits for the
     * baton (another thread delivers the vblank): with vsync, a picture whose display refresh has come may start
     * until @p deadlineNs and so delay main's tick by its cost. @return 1 when it presented, 0 when not
     */
    int (*present)(unsigned long long untilNs, unsigned long long deadlineNs, int mayRunLate);
    /**
     * The semaphore main waits on between two ticks (cAppMan_mainLoop's ExecutionMan->wait(): cPS2ExecutionMan's
     * mSyncSema, which the timer thread signals once per tick), or 0 while it is not known: no pictures then.
     */
    int (*tickSema)(void);
} sHostPresenter;

/**
 * Round FP3 (docs/port/FRAMERATE.md section 14): main waits for the graphics. Main calls HostGsWaitBegin before it
 * draws or presents a picture (or waits for the render thread to take its tick) and HostGsWaitEnd(token) after: as the
 * PS2's EE waits for the GS, the lower priority EE threads (the loaders, the streaming) run meanwhile, so a PC slower
 * than a tick per picture still loads. Nothing in lockstep, off main or nested (token 0). In between main must not
 * call the kernel or touch game state that another EE thread may change, and must hold no lock an EE thread takes
 * (the back end's) when it calls HostGsWaitEnd.
 */
int HostGsWaitBegin(void);
void HostGsWaitEnd(int token);
/** Round FP3: the pictures main drew without the baton, and its waits to take it back (in all, the longest). */
void HostGsWaitStats(unsigned long long* yields, unsigned long long* reclaimNs, unsigned long long* reclaimMaxNs);

/** Installs @p presenter (0: none; the kernel then waits as before). */
void HostSetPresenter(const sHostPresenter* presenter);

/**
 * Round N0A3: @p hook runs whenever the main EE thread calls WaitSema(@p sema), on that thread and under the kernel
 * lock (it must not call the kernel): online rollback starts its point copy there, in the time main waits for its
 * next tick (pc/net/rollback.cpp, docs/online/ROLLBACK.md §8). A null @p hook removes it.
 */
void HostSetMainWaitHook(void (*hook)(void), int sema);

#ifdef __cplusplus
}
#endif

#endif /* HOST_PLAT_EEKERNEL_H */
