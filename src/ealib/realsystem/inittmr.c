#include "common.h"
#include "ealib/real.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "ealib/filesys.h"
#include "ealib/threads.h"
#include "ealib/timer.h"
#include "sce/eekernel.h"

// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_init);
#ifdef SKIP_ASM
// The EE's timers.
#define T0_COUNT (*(volatile int *)0x10000000)
#define T0_MODE (*(volatile int *)0x10000010)
#define T1_COUNT (*(volatile int *)0x10000800)
#define T1_MODE (*(volatile int *)0x10000810)
#define T1_COMP (*(volatile int *)0x10000820)

// Starts the library tick timer at a requested rate and returns the rate it actually runs at. EA's slip: after the
// calibration both saved timer-0 values (the count and the mode) are written back to T0_COUNT, so timer 0's mode
// stays 0x83.
int TIMER_init(int hz) {
    int mode;
    int count;
    int tmode;
    int end;
    int hblankCount;

    if (hTimerId != 0) {
        return TIMERhz;
    }
    if (hz == 0) {
        hz = 100;
    }
    if (hz < 3150) {
        if (hz < 196) {
            TIMER_comparePeriod = (hz / 2 + 0x8CA00) / hz;
            TIMERhz = 0x8CA00 / TIMER_comparePeriod;
            mode = 2;
        } else {
            TIMER_comparePeriod = (hz / 2 + 0x8CA000) / hz;
            TIMERhz = 0x8CA000 / TIMER_comparePeriod;
            mode = 1;
        }
    } else {
        TIMER_comparePeriod = (hz / 2 + 0x8CA0000) / hz;
        TIMERhz = 0x8CA0000 / TIMER_comparePeriod;
        mode = 0;
    }
    T1_COUNT = 0;
    T1_COMP = TIMER_comparePeriod;
    T1_MODE = mode | 0x180;
    hTimerId = AddIntcHandler(INTC_TIM1, tmrint, 0);
    EnableIntc(INTC_TIM1);
    if (TIMER_hblankRate == 0) {
        count = T0_COUNT;
        tmode = T0_MODE;
        T0_MODE = 131;
        end = TIMER_ticks + TIMERhz;
        if (TIMER_ticks < end) {
            do {
            } while (TIMER_ticks < end);
        }
        hblankCount = T0_COUNT - count;
        T0_COUNT = count;
        T0_COUNT = tmode;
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
    REAL_addexit(TIMER_restore);
    return TIMERhz;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_restore);
#ifdef SKIP_ASM
// Stops the library tick timer.
void TIMER_restore(void) {
    volatile int *reg;

    if (hTimerId != 0) {
        reg = &T1_MODE;
        *reg = 0;
        DisableIntc(INTC_TIM1);
        RemoveIntcHandler(INTC_TIM1, hTimerId);
        hTimerId = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", tmrint);
#ifdef SKIP_ASM
// Handles the EE timer 1 compare interrupt: one library tick.
int tmrint(int cause) {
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
// Returns the library tick counter.
int TIMER_gettick(void)
{
    return TIMER_ticks;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_elapsedticks);
#ifdef SKIP_ASM
// Returns the ticks elapsed since the previous call.
int TIMER_elapsedticks(void) {
    int old = TIMER_lastElapsedTick;
    int now = TIMER_gettick();
    TIMER_lastElapsedTick = now;
    return now - old;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_reset);
#ifdef SKIP_ASM
// Resets the tick bookkeeping to zero.
void TIMER_reset(void) {
    int *deadlinePtr = &TIMER_deadline;
    TIMER_lastElapsedTick = 0;
    TIMER_ticks = 0;
    deadlinePtr[0] = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_settimeout);
#ifdef SKIP_ASM
// Sets the tick deadline a number of ticks from now.
void TIMER_settimeout(int delayTicks) {
    int *deadlinePtr = &TIMER_deadline;
    *deadlinePtr = TIMER_gettick() + delayTicks;
}
#endif

//100%
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_waittimeout);
#ifdef SKIP_ASM
// Waits for the tick deadline set by TIMER_settimeout.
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
// Tells whether the tick deadline has been reached.
int TIMER_testtimeout(void) {
    int late = TIMER_gettick() - TIMER_deadline;

    if (late > -1) return 1;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realsystem/inittmr", TIMER_waitticks);
#ifdef SKIP_ASM
// Waits a number of library ticks, running the sync tasks meanwhile.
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
// Returns the library tick rate in ticks per second.
int TIMER_getfrequency(void) {
    return TIMERhz;
}
#endif
