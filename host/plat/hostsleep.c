// Host platform layer: precise sleeps (round R2; notes/port/FRAMERATE.md 8). Never compiled by the PS2 build.
//
// Windows' timed waits (Sleep, winpthreads' nanosleep and timed condition waits) count whole milliseconds, and a wait
// ends up to a millisecond after its time even with timeBeginPeriod(1): a 0.3 ms sleep lasts 1-2 ms. That held the
// pacer's pictures (fps not native) to about 180 a second at 240 Hz and the vblank to p95 18 ms. HostSleepNs uses a
// high-resolution waitable timer instead (Windows 10 1803 and later), set kSpinNs before the end, and spins the rest
// with a pause instruction. Elsewhere nanosleep, which is precise.
#include "eekernel.h"

#ifdef _WIN32
#include <windows.h>

enum {
    kSpinNs = 300000                ///< at most this long spun at the end of a sleep (the timer's lateness, measured)
};

/** This thread's waitable timer: high resolution when the system has them. 0 when none can be made. */
static HANDLE Timer(void)
{
    static __thread HANDLE sTimer;
    static __thread int sTried;
    if (!sTried) {
        sTried = 1;
        sTimer = CreateWaitableTimerExW(NULL, NULL, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
        if (!sTimer)                // before Windows 10 1803: a classic timer (whole ms, like Sleep)
            sTimer = CreateWaitableTimerExW(NULL, NULL, 0, TIMER_ALL_ACCESS);
    }
    return sTimer;
}

/** Arms this thread's timer @p ns from now. @return the timer, or 0 when there is none */
static HANDLE Arm(unsigned long long ns)
{
    HANDLE t = Timer();
    LARGE_INTEGER due;
    due.QuadPart = -(LONGLONG)(ns / 100u);             // relative, in 100 ns units
    if (!t || !SetWaitableTimer(t, &due, 0, NULL, NULL, FALSE))
        return 0;
    return t;
}

void HostSleepNs(unsigned long long ns)
{
    unsigned long long end = HostMonotonicNs() + ns, now;
    while ((now = HostMonotonicNs()) + kSpinNs < end) {
        HANDLE t = Arm(end - now - kSpinNs);
        if (!t) {
            Sleep((DWORD)((end - now) / 1000000u));     // no timer at all: whole milliseconds, as before
            return;
        }
        WaitForSingleObject(t, INFINITE);
    }
    while (HostMonotonicNs() < end)
        YieldProcessor();
}

int HostWaitHandleNs(void* handle, unsigned long long untilNs)
{
    unsigned long long now = HostMonotonicNs();
    HANDLE h[2];
    DWORD r;
    if (now >= untilNs || !(h[1] = Arm(untilNs - now)))
        return WaitForSingleObject((HANDLE)handle, 0) == WAIT_OBJECT_0;
    h[0] = (HANDLE)handle;
    r = WaitForMultipleObjects(2, h, FALSE, INFINITE);
    if (r == WAIT_OBJECT_0) {
        CancelWaitableTimer(h[1]);
        return 1;
    }
    return WaitForSingleObject((HANDLE)handle, 0) == WAIT_OBJECT_0;   // signalled at the same time: still taken
}

#else

#include <time.h>

void HostSleepNs(unsigned long long ns)
{
    struct timespec ts = { (time_t)(ns / 1000000000ull), (long)(ns % 1000000000ull) };
    nanosleep(&ts, NULL);
}

#endif
