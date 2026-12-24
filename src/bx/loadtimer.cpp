#include "common.h"
#include "bx/appman.h"
#include "bx/loadtimer.h"
#include "bx/execman.h"
#include "libc.h"

//100%
INCLUDE_ASM("bx/loadtimer", cLoadTimer_startload__FPvf);
#ifdef SKIP_ASM
/**
 * Starts a load-progress timer: stores the estimated load time (+0xC) and zeroes the percentage, target, offset, scale
 * and decay.
 *
 * The previous target (+0x4) and target tick (+0x10) are left as they were. cAppMan_mainLoop starts the app manager's
 * timer (+0x38) with 10 when a module begins loading; the game and front-end loaders restart it with their own
 * estimates.
 *
 * @param rateScale  the estimated load time; cLoadTimer_setnextpercent scales the approach rate by it
 */
void cLoadTimer::startload(float rateScale)
{
    loadtime = rateScale;
    loadpercent = 0.0f;
    target = 0.0f;
    offset = 0.0f;
    scale = 0.0f;
    decay = 0.0f;
}
#endif


//99.9%
INCLUDE_ASM("bx/loadtimer", cLoadTimer_setnextpercent__FPvf);
#ifdef SKIP_ASM
/**
 * Sets the next target percentage of a load-progress timer, from which the shown percentage eases towards it.
 *
 * Moves the old target to +0x4, stores the new one as target (+0x8) and offset (+0x14), the gap from the current
 * percentage as scale (+0x18) and the app manager's Tick as the target tick (+0x10). The decay (+0x1C) is -1.5 / (load
 * time * step * 0.01), so a larger step or estimate eases more slowly. The game loader (main/gameload) steps it from
 * 13.2 to 99.
 *
 * @param newValue  the new target percentage
 */
void cLoadTimer::setnextpercent(float newValue)
{
    float old8 = target;
    float raw = loadtime;
    float diff = newValue - old8;
    float x0 = loadpercent;
    float rate = raw * diff;
    int now = cAppMan_TheAppMan->Tick;
    x0 = x0 - newValue;
    rate = rate * 0.01f;
    lasttarget = old8;
    scale = x0;
    targettick = now;
    float result = -1.5f / rate;
    offset = newValue;
    target = newValue;
    decay = result;
}
#endif


//99.96%
INCLUDE_ASM("bx/loadtimer", cLoadTimer_update__FPv);
#ifdef SKIP_ASM
/**
 * Updates a load-progress timer's shown percentage from the time since its last target was set.
 *
 * percentage (+0x0) = offset (+0x14) + scale (+0x18) * expf((Tick - target tick) * TimerPeriod * decay), using
 * the app manager's Tick (+0x1C) and TimerPeriod (+0x14); expf is the exponential. cAppMan_mainLoop calls it
 * each frame while a module is loading.
 */
void cLoadTimer::update()
{
    int delta = cAppMan_TheAppMan->Tick - targettick;
    float ret = expf((float)delta * cAppMan_TheAppMan->TimerPeriod * decay);
    loadpercent = offset + scale * ret;
}
#endif

//100%
INCLUDE_ASM("bx/loadtimer", cLoadTimer_endload__FPv);
#ifdef SKIP_ASM
/**
 * Ends a load-progress timer: sets the offset and the shown percentage to 100 and the scale to 0.
 *
 * cAppMan_mainLoop calls it once the loading module reports it is done.
 */
void cLoadTimer::endload()
{
    offset = 100.0f;
    scale = 0.0f;
    loadpercent = 100.0f;
}
#endif
