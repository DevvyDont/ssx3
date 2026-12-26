#include "common.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "sce/eekernel.h"

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_init);
#ifdef SKIP_ASM
extern int AddIntcHandler_4AF0(int, void (*)(void), int) __asm__("AddIntcHandler");
extern void REAL_addexit_4AF0(void (*)(void)) __asm__("REAL_addexit");
extern void tmrint_4AF0(void) __asm__("tmrint");

extern int TIMER_hblankRate;
extern int TIMERhz_view __asm__("TIMERhz");
/* tick counter, incremented by the timer interrupt handler (tmrint) */
extern volatile int TIMER_ticks;
extern int hTimerId;

#define T0_COUNT_4AF0 (*(volatile int *)0x10000000)
#define T0_MODE_4AF0 (*(volatile int *)0x10000010)
#define T1_COUNT_4AF0 (*(volatile int *)0x10000800)
#define T1_MODE_4AF0 (*(volatile int *)0x10000810)
#define T1_COMP_4AF0 (*(volatile int *)0x10000820)

/**
 * Starts the library tick timer at a requested rate and returns the rate it actually runs at.
 *
 * When the interrupt handler is already installed (hTimerId) it only returns TIMERhz. A @p hz of 0 means 100. It
 * picks EE timer 1's clock for the rate (bus clock / 256 below 196 Hz, / 16 below 3150 Hz, / 1 above: 0x8CA00, 0x8CA000
 * or 0x8CA0000 counts a second), stores the compare period in TIMER_comparePeriod and the resulting rate in TIMERhz, programs
 * T1 (count 0, the compare value, the clock mode | 0x180: compare interrupt and count enable), installs tmrint
 * as the INTC 10 (timer 1) handler (AddIntcHandler) and enables it (EnableIntc). While the H-blank rate TIMER_hblankRate is
 * still 0 it calibrates the video mode: it counts H-blanks on timer 0 (mode 0x83) over one second of ticks and passes 1
 * (15701-15799, NTSC), 2 (15576-15674, PAL) or 3 (28801-31999) to TIMER_setHblankRate. Finally it registers the teardown
 * TIMER_restore with REAL_addexit. systemInit calls it with 60.
 *
 * Likely bug: after the calibration both saved timer-0 values (the count and the mode) are written back to T0_COUNT
 * (0x10000000), so timer 0's mode stays 0x83.
 *
 * @param hz  the wanted tick rate in Hz (0 means 100)
 * @return the tick rate in effect (TIMERhz)
 */
int TIMER_init(int hz) {
    int mode;
    int count;
    int tmode;
    int end;
    int hblankCount;

    if (hTimerId != 0) {
        return TIMERhz_view;
    }
    if (hz == 0) {
        hz = 100;
    }
    if (hz < 3150) {
        if (hz < 196) {
            TIMER_comparePeriod = (hz / 2 + 0x8CA00) / hz;
            TIMERhz_view = 0x8CA00 / TIMER_comparePeriod;
            mode = 2;
        } else {
            TIMER_comparePeriod = (hz / 2 + 0x8CA000) / hz;
            TIMERhz_view = 0x8CA000 / TIMER_comparePeriod;
            mode = 1;
        }
    } else {
        TIMER_comparePeriod = (hz / 2 + 0x8CA0000) / hz;
        TIMERhz_view = 0x8CA0000 / TIMER_comparePeriod;
        mode = 0;
    }
    T1_COUNT_4AF0 = 0;
    T1_COMP_4AF0 = TIMER_comparePeriod;
    T1_MODE_4AF0 = mode | 0x180;
    hTimerId = AddIntcHandler_4AF0(10, tmrint_4AF0, 0);
    EnableIntc(10);
    if (TIMER_hblankRate == 0) {
        count = T0_COUNT_4AF0;
        tmode = T0_MODE_4AF0;
        T0_MODE_4AF0 = 131;
        end = TIMER_ticks + TIMERhz_view;
        if (TIMER_ticks < end) {
            do {
            } while (TIMER_ticks < end);
        }
        hblankCount = T0_COUNT_4AF0 - count;
        T0_COUNT_4AF0 = count;
        T0_COUNT_4AF0 = tmode;
        if (hblankCount < 0) {
            hblankCount += 0x10000;
        }
        if ((unsigned int)(hblankCount - 15701) < 99) {
            TIMER_setHblankRate(1);
        } else if ((unsigned int)(hblankCount - 15576) < 99) {
            TIMER_setHblankRate(2);
        } else if ((unsigned int)(hblankCount - 28801) < 3199) {
            TIMER_setHblankRate(3);
        }
    }
    REAL_addexit_4AF0(TIMER_restore);
    return TIMERhz_view;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_restore);
#ifdef SKIP_ASM
extern int hTimerId_0DDC[] __asm__("hTimerId");

/**
 * Stops the library tick timer.
 *
 * When a handler is installed (hTimerId) it clears T1_MODE (0x10000810), disables INTC 10 with DisableIntc, removes
 * the handler with RemoveIntcHandler and clears hTimerId. TIMER_init registers it as an exit routine.
 */
void TIMER_restore(void) {
    volatile int *reg;

    if (hTimerId_0DDC[0] != 0) {
        reg = (volatile int *)0x10000810;
        *reg = 0;
        DisableIntc(10);
        RemoveIntcHandler(10, hTimerId_0DDC[0]);
        hTimerId_0DDC[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", tmrint);
#ifdef SKIP_ASM
// PORT: PS2-only (EE timer 1 registers, inline asm).
/* tmrint: the EE timer 1 compare interrupt (inittmr.c; On Tour's PSP tmrint has the same tick/callback body). */
extern volatile int libticks;                 /* libticks */
extern int bInTimerSubroutine;                          /* bInTimerSubroutine */

#define T1_COUNT (*(volatile int *)0x10000800)
#define T1_MODE (*(volatile int *)0x10000810)
#define T1_COMP (*(volatile int *)0x10000820)

/**
 * Handles the EE timer 1 compare interrupt: one library tick.
 *
 * Moves the compare value on by one period (TIMER_comparePeriod) from where the count stands, resets T1_COUNT and acknowledges
 * the interrupt (T1_MODE | 0x400), increments the tick counters TIMER_ticks and libticks, then calls each of the 8
 * timer routines in tmrsub that is set, with bInTimerSubroutine set to 1 around the call (the thread and mutex code checks
 * it to pick the interrupt-safe kernel calls). Re-enables interrupts (sync.l, ei) before returning. Installed by
 * TIMER_init.
 *
 * @return 0
 */
int tmrint(void) {
    int i;

    T1_COMP = TIMER_comparePeriod + T1_COMP - T1_COUNT;
    T1_COUNT = 0;
    T1_MODE |= 0x400;
    TIMER_ticks++;
    libticks++;
    for (i = 0; i < 8; i++) {
        if (tmrsub[i]) {
            bInTimerSubroutine = 1;
            tmrsub[i]();
            bInTimerSubroutine = 0;
        }
    }
#if EE_INLINE_ASM
    __asm__ volatile("sync.l\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_gettick);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns the library tick counter.
 *
 * TIMER_ticks, incremented by the timer interrupt tmrint at the rate TIMER_init set (TIMER_getfrequency returns
 * it). Used for timeouts throughout the library, the sound code and the quadtree loader.
 *
 * @return the current tick count
 */
int TIMER_gettick(void)
{
    return TIMER_ticks;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_elapsedticks);
#ifdef SKIP_ASM
/**
 * Returns the ticks elapsed since the previous call.
 *
 * Stores the current tick count (TIMER_gettick) in TIMER_lastElapsedTick and returns it minus the value stored last time.
 *
 * @return ticks since the last call (since the reset in TIMER_reset on the first call)
 */
int TIMER_elapsedticks(void) {
    int old = TIMER_lastElapsedTick[0];
    int now = TIMER_gettick();
    TIMER_lastElapsedTick[0] = now;
    return now - old;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_reset);
#ifdef SKIP_ASM
extern volatile int TIMER_ticks_4EE8[] __asm__("TIMER_ticks");

/**
 * Resets the tick bookkeeping to zero.
 *
 * Clears the last-call mark TIMER_lastElapsedTick (TIMER_elapsedticks), the tick counter TIMER_ticks and the deadline TIMER_deadline
 * (TIMER_settimeout / TIMER_testtimeout).
 */
// Resets the timer state.
void TIMER_reset(void) {
    int *deadlinePtr = TIMER_deadline;
    TIMER_lastElapsedTick[0] = 0;
    TIMER_ticks_4EE8[0] = 0;
    deadlinePtr[0] = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_settimeout);
#ifdef SKIP_ASM
/**
 * Sets the tick deadline a number of ticks from now.
 *
 * Stores the current tick count (TIMER_gettick) plus @p delayTicks in TIMER_deadline; TIMER_testtimeout tests it and TIMER_waittimeout
 * waits for it.
 *
 * @param delayTicks  ticks from now
 */
void TIMER_settimeout(int delayTicks) {
    int *deadlinePtr = TIMER_deadline;
    *deadlinePtr = TIMER_gettick() + delayTicks;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_waittimeout);
#ifdef SKIP_ASM
/**
 * Waits for the tick deadline set by TIMER_settimeout.
 *
 * Until TIMER_testtimeout reports it reached, runs the sync tasks (SYNCTASK_run(0)) and yields the thread
 * (THREAD_yield(0)) on each pass.
 */
void TIMER_waittimeout(void) {
    while (TIMER_testtimeout() == 0) {
        SYNCTASK_run(0);
        THREAD_yield(0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_testtimeout);
#ifdef SKIP_ASM
/**
 * Tells whether the tick deadline has been reached.
 *
 * Compares the current tick count (TIMER_gettick) with the deadline TIMER_deadline set by TIMER_settimeout.
 *
 * @return 1 when the deadline is now or past, 0 before it
 */
int TIMER_testtimeout(void) {
    int sinceDeadline = TIMER_gettick() - TIMER_deadline[0]; if (sinceDeadline > -1) return 1; return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_waitticks);
#ifdef SKIP_ASM
/**
 * Waits a number of library ticks, running the sync tasks meanwhile.
 *
 * Until the tick counter (TIMER_gettick) reaches the start plus @p ticks it calls SYNCTASK_run(0) and yields the thread
 * with THREAD_yield(0). cAsyncSys::ASYNCSYS_DeInit waits 2 ticks this way.
 *
 * @param ticks  the number of ticks to wait
 */
void TIMER_waitticks(int ticks) {
    int end = TIMER_gettick() + ticks;
    while (TIMER_gettick() - end < 0) {
        SYNCTASK_run(0);
        THREAD_yield(0);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_getfrequency);
#ifdef SKIP_ASM
/**
 * Returns the library tick rate in ticks per second.
 *
 * TIMERhz, as set by TIMER_init. THREAD_yieldticks and the millisecond timers of the movie player divide by it to
 * convert ticks.
 *
 * @return ticks per second
 */
int TIMER_getfrequency(void) {
    return TIMERhz[0];
}
#endif
