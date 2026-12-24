#include "common.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
struct cAppMan;
int cAppMan_timerFunction(void* appMan);
#endif

//100%
INCLUDE_ASM("bx/execman", cExecutionMan_cExecutionMan__FP13cExecutionMan);
#ifdef SKIP_ASM
/**
 * Constructs the base execution manager with no halt callback.
 *
 * main()'s inline cPS2ExecutionMan constructor calls it before storing the PS2 vtable.
 */
cExecutionMan::cExecutionMan()
{
    HaltCallback = 0;
    HaltData = 0;
}
#endif

//100%
INCLUDE_ASM("bx/execman", cExecutionMan_halt);
#ifdef SKIP_ASM
/**
 * Installs a halt callback and its data, then calls the execution manager's virtual slot 13 (vtable +0x68).
 *
 * The callback (+0x0) and its data (+0x4) are what cExecutionMan_checkHalt() later runs; the constructor clears both.
 *
 * @param callback  the halt callback
 * @param data  the data passed to it
 */
void cExecutionMan::halt(void (*callback)(void*), void* data)
{
    HaltData = data;
    HaltCallback = callback;
    halt();
}
#endif

//100%
INCLUDE_ASM("bx/execman", cExecutionMan_checkHalt__FPvi);
#ifdef SKIP_ASM
/**
 * Runs the execution manager's halt callback, when one is set, and optionally its virtual halt.
 *
 * Calls HaltCallback with HaltData. When @p flag is set it then calls virtual slot 14, which
 * is pure in the base class; the PS2 execution manager's version (cPS2ExecutionMan_signalHalt) wakes a thread and then idles
 * forever.
 *
 * @param flag  nonzero to also call the virtual halt (cAppMan_checkHalt() passes 1, cPS2ExecutionMan_halt() passes 0)
 * @return no meaningful value; the body sets no return value
 */
int cExecutionMan::checkHalt(bool flag)
{
    void (*fn)(void*) = HaltCallback;
    if (fn != 0) {
        fn(HaltData);
        if (flag != 0) {
            signalHalt();
        }
    }
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds the callback's leftover)
#endif /* HOST */
}
#endif

//99.25%
INCLUDE_ASM("bx/execman", cExecutionMan_timerFunction__Fv);
#ifdef SKIP_ASM
/**
 * Runs the app manager's timer step (cAppMan_timerFunction) on cAppMan_TheAppMan.
 *
 * The PS2 execution manager's timer thread (cPS2ExecutionMan_runTimerThread) calls it after each semaphore wait, passing itself, which is
 * ignored.
 *
 * @return no meaningful value (cAppMan_timerFunction sets none)
 */
int cExecutionMan::timerFunction()
{
    return cAppMan_timerFunction(cAppMan_TheAppMan);
}
#endif

//99.67%
INCLUDE_ASM("bx/execman", getTheExecutionMan__Fv);
#ifdef SKIP_ASM
/**
 * Returns the execution manager (+0x8 of cAppMan_TheAppMan).
 *
 * cPS2ExecutionMan_signalTimer uses it to reach the PS2 execution manager's semaphore.
 *
 * @return the execution manager
 */
cExecutionMan* getTheExecutionMan(void)
{
    return cAppMan_TheAppMan->ExecutionMan;
}
#endif
