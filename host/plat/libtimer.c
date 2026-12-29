// Host platform layer: the library tick timer (ealib/realsystem/inittmr.c) and the scratchpad DMA's waits
// (render/ps2scratchpad.cpp's users of render/dmautil.cpp) without a hardware register's address (round NOFAULT).
//
// On the PS2 these functions load and store the EE's timer and DMA registers. The host's versions do the same accesses,
// in the same order, by calls to eedevices.c, which keeps the registers: the EE clock is read as often as before (in
// lockstep each reading costs virtual time, eekernel.c), so the clock and every tick stay as they were. The interrupt
// itself is eekernel.c's: tmrint runs on the thread that delivers it.
//
// The PS2 build never compiles this file (configure.py globs only src/ and asm/); host/replaced_functions.txt lists
// the functions, host/overrides.sha the originals they were checked against.
#include "hwmap.h"

#include "ealib/real.h"
#include "ealib/timer.h"
#include "plat/eesystem.h"
#include "sce/eekernel.h"

#define T0_COUNT 0x10000000u
#define T0_MODE 0x10000010u
#define T1_COUNT 0x10000800u
#define T1_MODE 0x10000810u
#define T1_COMP 0x10000820u

void TIMER_restore(void);

/** TIMER_init(hz): starts the library tick timer near @p hz ticks a second (0: 100). @return the rate it runs at */
int TIMER_init(int hz)
{
    static const struct { int below, clock, mode; } kRates[3] = {     // BUSCLK / 256, / 16, / 1
        { 196, 0x8CA00, 2 }, { 3150, 0x8CA000, 1 }, { 0x7FFFFFFF, 0x8CA0000, 0 },
    };
    int count, tmode, end, hblankCount, i = 0;

    if (hTimerId != 0)
        return TIMERhz;
    if (hz == 0)
        hz = 100;
    while (i < 2 && hz >= kRates[i].below)
        i++;
    TIMER_comparePeriod = (hz / 2 + kRates[i].clock) / hz;
    TIMERhz = kRates[i].clock / TIMER_comparePeriod;
    EeRegWrite32(T1_COUNT, 0);
    EeRegWrite32(T1_COMP, TIMER_comparePeriod);
    EeRegWrite32(T1_MODE, kRates[i].mode | 0x180);
    hTimerId = AddIntcHandler(INTC_TIM1, tmrint, 0);
    EnableIntc(INTC_TIM1);
    if (TIMER_hblankRate == 0) {            // (never on the host: ps2main.cpp sets the rate first)
        count = EeRegRead32(T0_COUNT);
        tmode = EeRegRead32(T0_MODE);
        EeRegWrite32(T0_MODE, 131);
        end = TIMER_ticks + TIMERhz;
        while (TIMER_ticks < end)
            ;
        hblankCount = EeRegRead32(T0_COUNT) - count;
        EeRegWrite32(T0_COUNT, count);
        EeRegWrite32(T0_COUNT, tmode);      // EA's slip: the mode goes to the count
        if (hblankCount < 0)
            hblankCount += 0x10000;
        if ((unsigned int)(hblankCount - 15701) < 99)
            TIMER_setHblankRate(1);
        else if ((unsigned int)(hblankCount - 15576) < 99)
            TIMER_setHblankRate(2);
        else if ((unsigned int)(hblankCount - 28801) < 3199)
            TIMER_setHblankRate(3);
    }
    REAL_addexit(TIMER_restore);
    return TIMERhz;
}

/** TIMER_restore: stops the library tick timer. */
void TIMER_restore(void)
{
    if (hTimerId == 0)
        return;
    EeRegWrite32(T1_MODE, 0);
    DisableIntc(INTC_TIM1);
    RemoveIntcHandler(INTC_TIM1, hTimerId);
    hTimerId = 0;
}

/** tmrint: the timer 1 compare interrupt, one library tick (eekernel.c's Deliver calls it). */
int tmrint(int cause)
{
    unsigned int comp, late;
    int i;

    (void)cause;
    comp = EeRegRead32(T1_COMP);
    late = EeRegRead32(T1_COUNT);           // counted on since the match
    EeRegWrite32(T1_COMP, TIMER_comparePeriod + comp - late);
    EeRegWrite32(T1_COUNT, 0);
    EeRegWrite32(T1_MODE, HwRead32(T1_MODE) | 0x400);   // clears EQUF; one access, as the x86 `or` it was
    TIMER_ticks++;
    libticks++;
    for (i = 0; i < 8; i++) {
        if (tmrsub[i]) {
            bInTimerSubroutine = 1;
            tmrsub[i]();
            bInTimerSubroutine = 0;
        }
    }
    PlatSyncMemory();
    PlatEnableInterrupts();
    return 0;
}

/** dma_waitFromScratchpadIdle / dma_waitToScratchpadIdle: a transfer is complete when it starts (eedevices.c). */
void dma_waitFromScratchpadIdle(void)
{
}

void dma_waitToScratchpadIdle(void)
{
}
