#include "common.h"
#include "bx/blockman.h"
#include "bx/cubicspline.h"
#include "bx/dynamicmemman.h"
#include "placementnew.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "main/crowdman2d.h"
#include "render/playerlights.h"
#include "bx/execman.h"
#include "bx/appman.h"

//100%
INCLUDE_ASM("bx/all_in_one_bx", __sti__all_in_one_bx_cpp);
#ifdef SKIP_ASM
struct sV2_0550 {
    float x, y;
    sV2_0550(const float& ax, const float& ay) : x(ax), y(ay) {}
};
struct sV3_0550 {
    float x, y, z;
    sV3_0550(const float& ax, const float& ay, const float& az) : x(ax), y(ay), z(az) {}
};
struct sV4_0550 {
    float x, y, z, w;
    sV4_0550(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));
struct sQ_0550 {
    float x, y, z, w;
    sQ_0550(const float& ax, const float& ay, const float& az, const float& aw)
    {
        w = aw;
        x = ax;
        y = ay;
        z = az;
    }
} __attribute__((aligned(16)));
struct sM33_0550 {
    float m[3][3];
    sM33_0550()
    {
        m[0][0] = 1.0f; m[1][0] = 0.0f; m[2][0] = 0.0f;
        m[0][1] = 0.0f; m[1][1] = 1.0f; m[2][1] = 0.0f;
        m[0][2] = 0.0f; m[1][2] = 0.0f; m[2][2] = 1.0f;
    }
};
struct sM44_0550 {
    float m[4][4];
    sM44_0550(float d)
    {
        m[0][0] = d;    m[1][0] = 0.0f; m[2][0] = 0.0f; m[3][0] = 0.0f;
        m[0][1] = 0.0f; m[1][1] = d;    m[2][1] = 0.0f; m[3][1] = 0.0f;
        m[0][2] = 0.0f; m[1][2] = 0.0f; m[2][2] = d;    m[3][2] = 0.0f;
        m[0][3] = 0.0f; m[1][3] = 0.0f; m[2][3] = 0.0f; m[3][3] = d;
    }
};
struct sXf_0550 {
    sV4_0550 a;
    sQ_0550 b;
    sXf_0550(const sV4_0550& aa, const sQ_0550& ab) : a(aa), b(ab) {}
};

extern char BXrandom_view[] __asm__("BXrandom");
extern char AIrandom_view[] __asm__("AIrandom");
extern char t2vect_Zero[], t2vect_XAxis[], t2vect_YAxis[];
extern char t3vect_Zero[], t3vect_XAxis[], t3vect_YAxis[], t3vect_ZAxis[];
extern char t4vect_Zero[], t4vect_Origin[], t4vect_XAxis[], t4vect_YAxis[], t4vect_ZAxis[];
extern char t3mat_Identity[], t4mat_Identity[], t4mat_Zero[], tquat_Identity[], tPose_Identity[], TheDynamicMemMan[];

/**
 * Static initialisation and destruction of the bx library's globals.
 *
 * Only for priority DEFAULT_INIT_PRIORITY. With @p init: constructs the cBlockMan gBlockMan, runs cRandom_init
 * (cRandom constructor) on BXrandom and AIrandom, then the colour/vector/matrix constants and tPose_Identity, and
 * constructs the cDynamicMemMan TheDynamicMemMan. Without: destroys TheDynamicMemMan.
 *
 * @param init  nonzero to construct, zero to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY does anything
 */
extern "C" void __sti__all_in_one_bx_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            new (gBlockMan) cBlockMan;
            cRandom_init(BXrandom_view);
            cRandom_init(AIrandom_view);
            new (tRGB::kRed) sV3_0550(1.0f, 0.0f, 0.0f);
            new (tRGB::kBlue) sV3_0550(0.0f, 0.0f, 1.0f);
            new (tRGB::kYellow) sV3_0550(1.0f, 1.0f, 0.0f);
            new (tRGB::kPurple) sV3_0550(1.0f, 0.0f, 1.0f);
            new (tRGB::kGreen) sV3_0550(0.0f, 1.0f, 0.0f);
            new (tRGB::kOrange) sV3_0550(1.0f, 0.5f, 0.0f);
            new (tRGB::kBlack) sV3_0550(0.0f, 0.0f, 0.0f);
            new (tRGB::kWhite) sV3_0550(1.0f, 1.0f, 1.0f);
            new (tRGB::kGray) sV3_0550(0.25f, 0.25f, 0.25f);
            bxIop_instance = &bxIop_object;
            new (t2vect_Zero) sV2_0550(0.0f, 0.0f);
            new (t2vect_XAxis) sV2_0550(1.0f, 0.0f);
            new (t2vect_YAxis) sV2_0550(0.0f, 1.0f);
            new (t3vect_Zero) sV3_0550(0.0f, 0.0f, 0.0f);
            new (t3vect_XAxis) sV3_0550(1.0f, 0.0f, 0.0f);
            new (t3vect_YAxis) sV3_0550(0.0f, 1.0f, 0.0f);
            new (t3vect_ZAxis) sV3_0550(0.0f, 0.0f, 1.0f);
            new (t4vect_Zero) sV4_0550(0.0f, 0.0f, 0.0f, 0.0f);
            new (t4vect_Origin) sV4_0550(0.0f, 0.0f, 0.0f, 1.0f);
            new (t4vect_XAxis) sV4_0550(1.0f, 0.0f, 0.0f, 0.0f);
            new (t4vect_YAxis) sV4_0550(0.0f, 1.0f, 0.0f, 0.0f);
            new (t4vect_ZAxis) sV4_0550(0.0f, 0.0f, 1.0f, 0.0f);
            new (t3mat_Identity) sM33_0550();
            new (t4mat_Identity) sM44_0550(1.0f);
            new (t4mat_Zero) sM44_0550(0.0f);
            new (tquat_Identity) sQ_0550(0.0f, 0.0f, 0.0f, 1.0f);
            new (tPose_Identity) sXf_0550(*(sV4_0550*)t4vect_Origin, *(sQ_0550*)tquat_Identity);
            new (TheDynamicMemMan) cDynamicMemMan;
        } else {
            ((cDynamicMemMan*)TheDynamicMemMan)->~cDynamicMemMan();
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", cExecutionMan__cExecutionMan__FP13cExecutionMani);
#ifdef SKIP_ASM
/**
 * Destroys an execution manager: restores the base vtable at +0x8, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
void cExecutionMan__cExecutionMan(cExecutionMan* self, int flags)
{
    self->cExecutionMan::~cExecutionMan();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", cExecutionMan_prepause__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing before a pause: the execution manager's prepause hook has an empty body.
 */
void cExecutionMan::prepause()
{
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", cExecutionMan_postpause__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing after a pause: the execution manager's postpause hook has an empty body.
 */
void cExecutionMan::postpause()
{
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_isLoading);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_setGameRate);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getTimerHz);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getTimerPeriod);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getGameRate);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getFrameRate);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getTick);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getTimerTick);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getAIUpdatesPerRender);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_setAIUpdatesPerRender);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getActiveModule);
#ifdef SKIP_ASM
/**
 * Returns the active module (ActiveModule).
 *
 * Nothing in the C calls it.
 *
 * @return the active module
 */
cAppModule* cAppMan::getActiveModule()
{
    return ActiveModule;
}
#endif
//100%
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_wakeup);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_wait);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getCurrentThreadId);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_prepause);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_postpause);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_getLoadTimer);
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
INCLUDE_ASM("bx/all_in_one_bx", getAppMan);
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
INCLUDE_ASM("bx/all_in_one_bx", cAppMan_lockThirtyFps);
#ifdef SKIP_ASM
/**
 * Sets the 30 fps lock flag (+0x34) that cAppMan_mainLoop reads when deciding to render.
 *
 * Nothing in the C calls it.
 *
 * @param value  non-zero to lock to 30 fps
 */
void cAppMan::lockThirtyFps(bool value)
{
    mLock30Fps = value;
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", _$_16cPS2ExecutionMan);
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
INCLUDE_ASM("bx/all_in_one_bx", cPS2ExecutionMan_getCurrentThreadId__FPv);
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

extern "C" void __sti__all_in_one_bx_cpp(int, int);

//100%
INCLUDE_ASM("bx/all_in_one_bx", func_00320B28__FPv);
#ifdef SKIP_ASM
/**
 * Runs the bx unit's static constructors: __sti__all_in_one_bx_cpp(1, 0xFFFF).
 *
 * Entry +0x80 of the global constructor table __CTOR_LIST__. The argument is not read.
 */
void func_00320B28(void* self)
{
    __sti__all_in_one_bx_cpp(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("bx/all_in_one_bx", func_00320B48__FPv);
#ifdef SKIP_ASM
/**
 * Runs the bx unit's static destructors: __sti__all_in_one_bx_cpp(0, 0xFFFF).
 *
 * Entry +0x20 of the global destructor table D_0043CEE4. The argument is not read.
 */
void func_00320B48(void* self)
{
    __sti__all_in_one_bx_cpp(0, 0xffff);
}
#endif
