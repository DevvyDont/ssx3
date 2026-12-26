#include "common.h"
#include "ealib/filesys.h"
#include "ealib/timer.h"

//100%
INCLUDE_ASM("ealib/realsystem/hblank", TIMER_setHblankRate);
#ifdef SKIP_ASM
// Sets the H-blank rate used for timing from a video mode.
void TIMER_setHblankRate(int videoMode) {
    switch (videoMode) {
    case 1:
        TIMER_hblankRate = 15750;
        return;
    case 2:
        TIMER_hblankRate = 15625;
        return;
    case 3:
        TIMER_hblankRate = 28800;
        return;
    }
}
#endif
