#include "common.h"
#include "vtable.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/memory.h"
#include "ealib/threads.h"

//100%
INCLUDE_ASM("bx/appman", func_00316CC8);
#ifdef SKIP_ASM
/**
 * Does nothing.
 *
 * Last function of the blockman unit, after the free routine cBlockMan::free. Nothing calls it.
 */
extern "C" void func_00316CC8(void) {

}
#endif

//100%
INCLUDE_ASM("bx/appman", cAppMan_cAppMan);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Constructs the application manager with its defaults and makes it the global instance (cAppMan_TheAppMan, On Tour
 * TheAppMan).
 *
 * Up to 12 update steps per frame, game rate 1.0, frame-rate damping 0.9, no 30 fps lock, no modules.
 *
 * @return @p self
 */
extern "C" void* cAppMan_cAppMan(cAppMan* self)
{
    VPTR_OF(cAppMan, self) = (void**)cAppMan_vtbl;
    self->MaxUpdateSteps = 0xC;
    self->GameRate = 1.0f;
    self->FrameRateDamp = 0.9f;
    self->mLock30Fps = 0;
    self->ActiveModule = 0;
    self->LoadingModule = 0;
    self->Tick = 0;
    self->TimerTick = 0;
    self->FracTick = 0.0f;
    self->FrameRate = 0.0f;
    self->m_AIUpdatesPerRender = 0;
    cAppMan_TheAppMan = self;
    return ((void*)self);
}
#else
/**
 * Constructs the application manager with its defaults and makes it the global instance (cAppMan_TheAppMan, On Tour
 * TheAppMan).
 *
 * Up to 12 update steps per frame, game rate 1.0, frame-rate damping 0.9, no 30 fps lock, no modules.
 */
cAppMan::cAppMan()
{
    MaxUpdateSteps = 0xC;
    GameRate = 1.0f;
    FrameRateDamp = 0.9f;
    mLock30Fps = 0;
    ActiveModule = 0;
    LoadingModule = 0;
    Tick = 0;
    TimerTick = 0;
    FracTick = 0.0f;
    FrameRate = 0.0f;
    m_AIUpdatesPerRender = 0;
    cAppMan_TheAppMan = this;
}
#endif /* RETAIL_VTABLES */
#endif


//99.92%
INCLUDE_ASM("bx/appman", cAppMan__cAppMan__FPvi);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
/**
 * Destroys the application manager: restores its vtable and clears the global instance, then frees it when
 * asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void cAppMan__cAppMan(void* vself, int flags)
{
    cAppMan* self = (cAppMan*)vself;
    VPTR_OF(cAppMan, self) = (void**)cAppMan_vtbl;
    cAppMan_TheAppMan = 0;
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#else
/**
 * Destroys the application manager: clears the global instance.
 */
cAppMan::~cAppMan()
{
    cAppMan_TheAppMan = 0;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under its C name, for the by-name callers (cSSXApp__cSSXApp, main/streampause's
 * static destructor).
 *
 * @param vself  the application manager
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void cAppMan__cAppMan(void* vself, int flags)
{
    cAppMan* self = (cAppMan*)vself;
    self->cAppMan::~cAppMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("bx/appman", run__7cAppManP13cExecutionManiPPc);
#ifdef SKIP_ASM
struct cAppMan;

/**
 * Runs the application: sets a 60 Hz timer, starts the app, loads the first module and runs the main loop
 * until it quits.
 *
 * Waits for the first module's load (pumping the execution manager and sync tasks), activates it, runs
 * cAppMan_mainLoop(), then shuts the app and the execution manager down.
 *
 * @param exec  the execution manager (On Tour cExecutionMan* ex)
 * @param ac  command-line argument count
 * @param av  command-line arguments
 * @return 0
 */
int cAppMan::run(cExecutionMan* exec, int ac, char** av)
{
    TimerPeriod = 1.0f / 60.0f;
    ExecutionMan = exec;
    TimerHz = 60;
    exec->init(60);
    init(ac, av);
    ExecutionMan->load(LoadingModule);
    while (!ExecutionMan->isLoadDone()) {
        ExecutionMan->prepause();
        SYNCTASK_run(0);
        ExecutionMan->postpause();
        ExecutionMan->wait();
        checkHalt();
    }
    cAppModule* next = LoadingModule;
    LoadingModule = 0;
    ActiveModule = next;
    next->gainFocus();
    LoadState = 0;
    cAppMan_mainLoop(this);
    purge();
    ExecutionMan->purge();
    delete ExecutionMan;
    return 0;
}
#endif


//100%
INCLUDE_ASM("bx/appman", setNextModule__7cAppManP10cAppModule);
#ifdef SKIP_ASM
/**
 * Records which module the application manager should switch to next (mainLoop loads it).
 *
 * @param next  the module, stored in LoadingModule
 */
void cAppMan::setNextModule(cAppModule* next)
{
    LoadingModule = next;
}
#endif

//100%
INCLUDE_ASM("bx/appman", cAppMan_mainLoop);
#ifdef SKIP_ASM
// PORT: cAppMan::checkHalt returns int; the main loop ignores it (void call here).
void cAppMan_checkHalt_v(cAppMan* self) __asm__("checkHalt__7cAppMan");
// PORT: func_00319D10 takes no arguments at this call site.
void func_00319D10_0() __asm__("func_00319D10__FPv");
// PORT: func_00319D18 is called with (1, 1) here.
int func_00319D18_2(int a, int b) __asm__("func_00319D18__FPv");

/**
 * Runs the frame loop: fixed-rate module updates, rendering, frame-rate tracking and module switching.
 *
 * Each frame runs at most MaxUpdateSteps updates while the timer has ticks (counting Tick), renders when
 * updates
 * ran (two needed with the 30 fps lock) and keeps a damped FrameRate. LoadState kLoadActive waits for the next module
 * to
 * load, kLoadFinished swaps it in, kLoadEnd shuts the active module down and returns.
 *
 * @param appMan  the application manager
 */
extern "C" void cAppMan_mainLoop(void* appMan)
{
    cAppMan* self = (cAppMan*)appMan;
    int count = 0;
    self->flush();
    for (;;) {
        self->ExecutionMan->prepause();
        SYNCTASK_run(0);
        self->ExecutionMan->postpause();
        switch (*(volatile int*)&self->LoadState) {
        case cAppMan::kLoadActive:
            if (self->ExecutionMan->isLoadDone()) {
                *(volatile int*)&self->LoadState = cAppMan::kLoadFinished;
                self->LoadTimer.endload();
            } else {
                self->LoadTimer.update();
            }
            break;
        case cAppMan::kLoadFinished:
            if (self->ActiveModule->loseFocus()) {
                self->checkHalt();
                self->ActiveModule->purge();
                self->checkHalt();
                delete self->ActiveModule;
                func_00319D18_2(1, 1);
                func_00319D10_0();
                count = 0;
                cAppModule* next = self->LoadingModule;
                self->LoadingModule = 0;
                self->ActiveModule = next;
                next->gainFocus();
                self->checkHalt();
                self->flush();
                self->FrameRate = 0.0f;
                *(volatile int*)&self->LoadState = cAppMan::kLoadIdle;
            }
            break;
        case cAppMan::kLoadEnd:
            if (self->ActiveModule->loseFocus()) {
                self->checkHalt();
                self->ActiveModule->purge();
                self->checkHalt();
                delete self->ActiveModule;
                self->ActiveModule = 0;
                return;
            }
            break;
        case cAppMan::kLoadIdle:
            if (self->LoadingModule) {
                self->LoadTimer.startload(10.0f);
                self->ExecutionMan->load(self->LoadingModule);
                *(volatile int*)&self->LoadState = cAppMan::kLoadActive;
            }
            break;
        }
        while (self->preUpdate()) {
            cAppMan_checkHalt_v(self);
            count++;
            if (self->MaxUpdateSteps < count) {
                count += self->flush();
                goto updated;
            }
            self->Tick++;
            self->ActiveModule->update();
            self->checkHalt();
        }
    updated:
        if ((self->mLock30Fps == true && count > 1 && self->ActiveModule->render())
            || (self->mLock30Fps == 0 && count != 0 && self->ActiveModule->render())) {
            self->checkHalt();
            if (0.0f < self->FrameRate) {
                float k = self->FrameRateDamp;
                self->FrameRate = (1.0f - k) * self->GameRate * (float)self->TimerHz / (float)count
                                  + k * self->FrameRate;
            } else {
                self->FrameRate = self->GameRate * (float)self->TimerHz / (float)count;
            }
            count = 0;
        } else {
            self->ExecutionMan->wait();
            self->checkHalt();
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/appman", halt__7cAppManPFPv_vPv);
#ifdef SKIP_ASM
/**
 * Halts through the execution manager: passes the halt callback and its data to cExecutionMan::halt() on the app
 * manager's execution manager (+0x8). Nothing in the C calls it.
 *
 * @param callback  the halt callback
 * @param data  the data passed to it
 */
void cAppMan::halt(void (*callback)(void*), void* data)
{
    ExecutionMan->halt(callback, data);
}
#endif

//100%
INCLUDE_ASM("bx/appman", checkHalt__7cAppMan);
#ifdef SKIP_ASM
/**
 * Asks the execution manager whether execution should halt.
 *
 * @return the result of cExecutionMan::checkHalt(ExecutionMan, 1)
 */
int cAppMan::checkHalt()
{
    return ExecutionMan->checkHalt(true);
}
#endif

//100%
INCLUDE_ASM("bx/appman", cAppMan_timerFunction__FPv);
#ifdef SKIP_ASM
/**
 * Advances the app manager's timer by one interrupt: counts it and runs the per-tick virtual for each whole game tick.
 *
 * Increments TimerTick (+0x18), adds GameRate (+0x24) to the fractional tick FracTick (+0x28), calls the app manager's
 * virtual slot 7 once per whole tick crossed and keeps the remainder, then calls the execution manager's (+0x8) virtual
 * slot 5. cExecutionMan::timerFunction calls it on cAppMan_TheAppMan.
 *
 * @param appMan  the application manager
 * @return no meaningful value; the body sets no return value
 */
int cAppMan_timerFunction(void* appMan)
{
    cAppMan* self = (cAppMan*)appMan;
    float fracTick = self->FracTick;
    float gameRate = self->GameRate;
    int wholeTicks = (int)fracTick;
    self->TimerTick++;
    float sum = fracTick + gameRate;
    int n = (int)sum - wholeTicks;
    self->FracTick = sum - (float)n;
    while (n--) {
        self->timerCallback();
    }
    self->ExecutionMan->sync();
#ifdef HOST
    return 0; // retail returns no value here ($v0 holds sync()'s leftover)
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("bx/appman", loadexecpurge__7cAppMan);
#ifdef SKIP_ASM
/**
 * Tells the execution manager to purge (virtual slot 3), then deletes it (slot 1, its destructor, with flags 3).
 */
void cAppMan::loadexecpurge()
{
    ExecutionMan->purge();
    delete ExecutionMan;
}
#endif
