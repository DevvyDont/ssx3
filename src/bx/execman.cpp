#include "vtable.h"
#include "common.h"
#include "bx/execman.h"
#include "input/input.h"
#include "input/inputmap.h"
#include "bx/appman.h"


extern void* cExecutionMan_vtbl[16];
void operator_delete(int* ptr);

//100%
INCLUDE_ASM("bx/execman", cExecutionMan__cExecutionMan__FP13cExecutionMani);
#ifdef SKIP_ASM
/**
 * Destroys an execution manager: restores the base vtable at +0x8, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void cExecutionMan__cExecutionMan(cExecutionMan* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cExecutionMan, self) = cExecutionMan_vtbl;
#else
    self->cExecutionMan::~cExecutionMan();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("bx/execman", cExecutionMan_prepause__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing before a pause: the execution manager's prepause hook has an empty body.
 */
void cExecutionMan::prepause()
{
}
#endif

//100%
INCLUDE_ASM("bx/execman", cExecutionMan_postpause__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing after a pause: the execution manager's postpause hook has an empty body.
 */
void cExecutionMan::postpause()
{
}
#endif

//100%
INCLUDE_ASM("bx/execman", cAppMan_isLoading);
#ifdef SKIP_ASM
/**
 * Returns whether a module is loading: the loading module (+0x4) is not null.
 *
 * Nothing in the C calls it.
 *
 * @return true while a module is loading
 */
bool cAppMan::isLoading()
{
    return ((int)LoadingModule) != 0;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_setGameRate);
#ifdef SKIP_ASM
/**
 * Sets the game rate (+0x24), the ticks per timer interrupt that cAppMan_timerFunction accumulates.
 *
 * Nothing in the C calls it.
 *
 * @param fparg0  the new game rate
 */
void cAppMan::setGameRate(float fparg0)
{
    GameRate = fparg0;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getTimerHz);
#ifdef SKIP_ASM
/**
 * Returns the timer frequency (+0x10).
 *
 * Nothing in the C calls it.
 *
 * @return the timer rate in Hz
 */
int cAppMan::getTimerHz()
{
    return (TimerHz);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getTimerPeriod);
#ifdef SKIP_ASM
/**
 * Returns the timer period (+0x14).
 *
 * Nothing in the C calls it.
 *
 * @return the timer period
 */
float cAppMan::getTimerPeriod()
{
    return (TimerPeriod);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getGameRate);
#ifdef SKIP_ASM
/**
 * Returns the game rate (+0x24).
 *
 * Nothing in the C calls it.
 *
 * @return the game rate
 */
float cAppMan::getGameRate()
{
    return (GameRate);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getFrameRate);
#ifdef SKIP_ASM
/**
 * Returns the damped frame rate (+0x2C) that cAppMan_mainLoop keeps.
 *
 * Nothing in the C calls it.
 *
 * @return the frame rate
 */
float cAppMan::getFrameRate()
{
    return (FrameRate);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getTick);
#ifdef SKIP_ASM
/**
 * Returns the update tick count (+0x1C).
 *
 * Nothing in the C calls it.
 *
 * @return the tick count
 */
int cAppMan::getTick()
{
    return (Tick);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getTimerTick);
#ifdef SKIP_ASM
/**
 * Returns the timer interrupt count (+0x18).
 *
 * Nothing in the C calls it.
 *
 * @return the timer tick count
 */
int cAppMan::getTimerTick()
{
    return (TimerTick);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getAIUpdatesPerRender);
#ifdef SKIP_ASM
/**
 * Returns the AI updates per render (+0xC).
 *
 * Nothing in the C calls it.
 *
 * @return the AI updates per render
 */
int cAppMan::getAIUpdatesPerRender()
{
    return (m_AIUpdatesPerRender);
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_setAIUpdatesPerRender);
#ifdef SKIP_ASM
/**
 * Sets the AI updates per render (+0xC).
 *
 * Nothing in the C calls it.
 *
 * @param value  the new count
 */
void cAppMan::setAIUpdatesPerRender(int value)
{
    m_AIUpdatesPerRender = value;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getActiveModule);
#ifdef SKIP_ASM
/**
 * Returns the active module (+0x0).
 *
 * Nothing in the C calls it.
 *
 * @param appMan  the application manager
 * @return the active module
 */
extern "C" int cAppMan_getActiveModule(int *appMan) {
    return *appMan;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_wakeup);
#ifdef SKIP_ASM
/**
 * Wakes the execution manager: calls virtual entry 5 of the app manager's execution manager (+0x8).
 *
 * Nothing in the C calls it.
 */
void cAppMan::wakeup()
{
    ExecutionMan->sync();
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_wait);
#ifdef SKIP_ASM
/**
 * Waits on the execution manager: calls virtual entry 4 of the app manager's execution manager (+0x8).
 *
 * cAppMan_mainLoop calls the same entry when a frame has nothing to render. Nothing in the C calls this copy.
 */
void cAppMan::wait()
{
    ExecutionMan->wait();
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getCurrentThreadId);
#ifdef SKIP_ASM
/**
 * Returns the current thread id from the execution manager (+0x8, virtual entry 6), or -1 without one.
 *
 * Entry 6 of the PS2 execution manager's vtable cPS2ExecutionMan_vtbl is cPS2ExecutionMan_getCurrentThreadId, which returns GetThreadId(). Nothing in
 * the C calls it.
 *
 * @return the thread id, or 0xFFFFFFFF
 */
unsigned int cAppMan::getCurrentThreadId()
{
    cExecutionMan* obj = ExecutionMan;
    if (obj != 0) {
        return obj->getCurrentThreadId();
    }
    return 0xFFFFFFFF;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_prepause);
#ifdef SKIP_ASM
/**
 * Calls the execution manager's (+0x8) virtual entry 11, which is cExecutionMan_prepause in cExecutionMan_vtbl.
 *
 * Nothing in the C calls it.
 */
void cAppMan::prepause()
{
    ExecutionMan->prepause();
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_postpause);
#ifdef SKIP_ASM
/**
 * Calls the execution manager's (+0x8) virtual entry 12, which is cExecutionMan_postpause in cExecutionMan_vtbl.
 *
 * Nothing in the C calls it.
 */
void cAppMan::postpause()
{
    ExecutionMan->postpause();
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_getLoadTimer);
#ifdef SKIP_ASM
/**
 * Returns the address of the app manager's load-progress timer (+0x38).
 *
 * The timer functions are cLoadTimer_startload, cLoadTimer_setnextpercent, cLoadTimer_update and cLoadTimer_endload. Nothing in the C calls it.
 *
 * @param appMan  the application manager
 * @return @p appMan + 0x38
 */
extern "C" int cAppMan_getLoadTimer(int appMan) {
    return appMan + 0x38;
}
#endif
//100%
INCLUDE_ASM("bx/execman", getAppMan);
#ifdef SKIP_ASM
/**
 * Returns the application manager, cAppMan_TheAppMan.
 *
 * Nothing in the C calls it.
 *
 * @return the application manager
 */
extern "C" cAppMan* getAppMan(void) {
    return cAppMan_TheAppMan;
}
#endif
//100%
INCLUDE_ASM("bx/execman", cAppMan_lockThirtyFps);
#ifdef SKIP_ASM
/**
 * Sets the 30 fps lock flag (+0x34) that cAppMan_mainLoop reads when deciding to render.
 *
 * Nothing in the C calls it.
 *
 * @param value  non-zero to lock to 30 fps
 */
void cAppMan::lockThirtyFps(int value)
{
    mLock30Fps = value;
}
#endif

//100%
INCLUDE_ASM("bx/execman", _$_16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 execution manager: nothing of its own to release (purge has closed its threads and semaphores), so
 * only the base destructor runs (entry 1 of cPS2ExecutionMan_vtbl).
 */
cPS2ExecutionMan::~cPS2ExecutionMan()
{
}
#endif

extern "C" unsigned int GetThreadId(void* self);

//100%
INCLUDE_ASM("bx/execman", cPS2ExecutionMan_getCurrentThreadId__FPv);
#ifdef SKIP_ASM
/**
 * Returns the current thread's id (GetThreadId).
 *
 * Entry 6 of the PS2 execution manager's vtable cPS2ExecutionMan_vtbl, the entry cAppMan_getCurrentThreadId calls.
 *
 * @return GetThreadId's result
 */
unsigned int cPS2ExecutionMan::getCurrentThreadId()
{
    return GetThreadId(this);
}
#endif

extern "C" void* __sti__all_in_one_bx_cpp(int, int);

//100%
INCLUDE_ASM("bx/execman", func_00320B28__FPv);
#ifdef SKIP_ASM
/**
 * Runs the bx unit's static constructors: __sti__all_in_one_bx_cpp(1, 0xFFFF).
 *
 * Entry +0x80 of the global constructor table __CTOR_LIST__. The argument is not read.
 *
 * @return no meaningful value (declared void*)
 */
void* func_00320B28(void* self)
{
    return __sti__all_in_one_bx_cpp(1, 0xffff);
}
#endif

extern "C" void* __sti__all_in_one_bx_cpp(int, int);

//100%
INCLUDE_ASM("bx/execman", func_00320B48__FPv);
#ifdef SKIP_ASM
/**
 * Runs the bx unit's static destructors: __sti__all_in_one_bx_cpp(0, 0xFFFF).
 *
 * Entry +0x20 of the global destructor table D_0043CEE4. The argument is not read.
 *
 * @return no meaningful value (declared void*)
 */
void* func_00320B48(void* self)
{
    return __sti__all_in_one_bx_cpp(0, 0xffff);
}
#endif

//100%
INCLUDE_ASM("bx/execman", memlog2);
#ifdef SKIP_ASM
/**
 * Returns the base-2 logarithm of a number, rounded up.
 *
 * Counts leading zeros by halving the search window (16, 8, 4, 2 bits) and adds one when @p x is not a power of two;
 * the result is ceil(log2(@p x)) for positive @p x.
 *
 * @param x  the value, > 0 (On Tour val)
 * @return ceil(log2(x))
 */
// Branchless ceil(log2(x)): count leading zeros by halving the search
// window (16/8/4/2 bits), then subtract one more if x isn't a power of two.
extern "C" int memlog2(int x)
{
    int n, shift, y;
    n = ((x - 0x10000) >> 31) & 16;
    y = x << n;
    shift = ((y - 0x1000000) >> 31) & 8;
    y <<= shift;
    n += shift;
    shift = ((y - 0x10000000) >> 31) & 4;
    y <<= shift;
    n += shift;
    shift = ((y - 0x40000000) >> 31) & 2;
    y <<= shift;
    n += shift;
    n += 1 + (y >> 31);
    n += -(x & (x - 1)) >> 31;
    return n ^ 31;
}
#endif

//100%
INCLUDE_ASM("bx/execman", cInput_getValue);
#ifdef SKIP_ASM
extern "C" float cInputMap_getValue(cInputMap* map, cInputPad* pad, int state);

/**
 * Reads the analogue value of one input state from the input's map and pad.
 *
 * Calls cInputMap_getValue(Map, Pad, state).
 *
 * @param state  input state id (On Tour eInputStates), the index of the compiled map statement to evaluate
 * @return the state's value
 */
float cInput::getValue(int state)
{
    return cInputMap_getValue(Map, Pad, state);
}
#endif

extern "C" void* cInputMap_getState(cInputMap* map, cInputPad* pad, int state);

//100%
INCLUDE_ASM("bx/execman", cInput_getValue1);
#ifdef SKIP_ASM
/**
 * Reads an input state's analogue value with a button modifier and eight config values, through the input's map and
 * pad: cInputMap::getValue1(Pad, @p state, @p modifier, the configs). Nothing in the C calls it.
 *
 * @param state  the input state id
 * @param modifier  the button modifier
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return the statement's value
 */
float cInput::getValue1(int state, int modifier, float config0, float config1, float config2, float config3,
                        float config4, float config5, float config6, float config7)
{
    return Map->getValue1(Pad, state, modifier, config0, config1, config2, config3, config4, config5, config6, config7);
}
#endif

//100%
INCLUDE_ASM("bx/execman", cInput_getState__FPvi);
#ifdef SKIP_ASM
/**
 * Tells whether one input state is active, using the input's map and pad.
 *
 * Calls cInputMap_getState(Map, Pad, state), which is true when the state's value is nonzero.
 *
 * @param state  input state id (On Tour eInputStates)
 * @return nonzero when the state is active (On Tour returns bool)
 */
void* cInput::getState(int state)
{
    cInput* input = (cInput*)this;
    return cInputMap_getState(input->Map, input->Pad, state);
}
#endif


//100%
INCLUDE_ASM("bx/execman", cInput_getState1);
#ifdef SKIP_ASM
/**
 * Tells whether an input state is active with a button modifier and eight config values, through the input's map and
 * pad: cInputMap::getState1(Pad, @p state, @p modifier, the configs). Nothing in the C calls it.
 *
 * @param state  the input state id
 * @param modifier  the button modifier
 * @param config0  config value 1 (On Tour c0)
 * @param config1  config value 2
 * @param config2  config value 3
 * @param config3  config value 4
 * @param config4  config value 5
 * @param config5  config value 6
 * @param config6  config value 7
 * @param config7  config value 8 (On Tour c7)
 * @return true when the state is active
 */
bool cInput::getState1(int state, int modifier, float config0, float config1, float config2, float config3,
                       float config4, float config5, float config6, float config7)
{
    return Map->getState1(Pad, state, modifier, config0, config1, config2, config3, config4, config5, config6, config7);
}
#endif
