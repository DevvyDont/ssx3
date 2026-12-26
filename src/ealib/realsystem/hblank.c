#include "common.h"
#include "ealib/filesys.h"
#include "ealib/timer.h"

//100%
INCLUDE_ASM("ealib/realsystem/hblank", TIMER_setHblankRate);
#ifdef SKIP_ASM
extern int TIMER_hblankRate_0DA0[] __asm__("TIMER_hblankRate");

/**
 * Sets the H-blank rate used for timing from a video mode.
 *
 * Stores the line rate in TIMER_hblankRate: 15750 for mode 1 (NTSC), 15625 for 2 (PAL), 28800 for 3 (the 31 kHz modes); any
 * other value leaves it. THREAD_yieldticks converts ticks to H-blank counts with it. Called by the timer calibration in
 * TIMER_init, by systemInit with 1 and by cPS2GraphicsMan::applyDisplayMode (3 or 1).
 *
 * @param videoMode  the video mode (1 NTSC, 2 PAL, 3 31 kHz)
 */
void TIMER_setHblankRate(int videoMode) {
    switch (videoMode) {
    case 1:
        TIMER_hblankRate_0DA0[0] = 15750;
        return;
    case 2:
        TIMER_hblankRate_0DA0[0] = 15625;
        return;
    case 3:
        TIMER_hblankRate_0DA0[0] = 28800;
        return;
    }
}
#endif
