#ifndef BX_EXECMAN_H
#define BX_EXECMAN_H
#pragma interface

// cExecutionMan / cPS2ExecutionMan: EA's execution manager (the threading layer under cAppMan, bx/appman.h): the main
// thread's sync point (wait / sync), a 60 Hz timer thread woken by an INTC handler, a loader thread that runs a
// module's
// load step (load / isLoadDone), the VU0 state kept across a pause, and halting (halt / signalHalt / waitHalt).
// main() (unit bx/ps2main) builds the one instance:
// cExecutionMan_cExecutionMan__FP13cExecutionMan(cMemMan_alloc(0x142C0,
// "PS2ExecutionMan", 0, 0)), stores the PS2 vtable cPS2ExecutionMan_vtbl at +0x8 and passes it to cAppMan_run;
// cAppMan::ExecutionMan
// (bx/appman.h, 0x008) keeps it and getTheExecutionMan__Fv returns it.
//
// Sizes: cExecutionMan 0xC ([O] On Tour's size; [R] its ctor writes 0x0-0x8, vptr last); cPS2ExecutionMan 0x142C0 ([R]
// the allocation in main(); the last member reached is the INTC handler id at 0x14290, so 0x14294-0x142BF is never
// touched by retail code). EA's source path is not in the preview's strings; retail code: cExecutionMan in units
// bx/execman
// (ctor, halt, checkHalt, timerFunction, getTheExecutionMan) and bx/execman (dtor, prepause, postpause);
// cPS2ExecutionMan
// in unit bx/ps2main 0x0031A6D8-0x0031AD00 (its dtor and getCurrentThreadId in bx/execman).
//
// On Tour has no cPS2ExecutionMan (its cPSPExecutionMan, size 0xC, lists no members), so cPS2ExecutionMan's own
// members are named from retail use only ([U]: the EE kernel call each value goes to or comes from); no [P] accessor
// exists (the preview's getCurrentThreadId__16cPS2ExecutionMan only calls GetThreadId). Bools are words.
//
// PS2 vtable cPS2ExecutionMan_vtbl (14 slots, the cExecutionMan_vtbl order): 1 _$_16cPS2ExecutionMan, 2 init, 3
// purge,
// 4 wait, 5 sync, 6 cPS2ExecutionMan_getCurrentThreadId__FPv (getCurrentThreadId: GetThreadId), 7 setTimerHz__FPv, 8 getTimerHz__FPv (60),
// 9 load, 10 isLoadDone, 11 prepause, 12 postpause, 13 halt, 14 signalHalt. Not in it: cPS2ExecutionMan_waitHalt__FPv.
//
// Real C++ classes (`#pragma interface`; the vtable equates after each class bind g++'s vtable names to the retail
// tables). cExecutionMan's destructor is inline: cPS2ExecutionMan's destructor inlines it (retail stores only
// cExecutionMan_vtbl), and its out-of-line copy cExecutionMan__cExecutionMan__FP13cExecutionMani (bx/all_in_one_bx) is
// written as a C function.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h"              // __builtin_delete (the destructors' delete)

struct cAppModule;

// The base class (On Tour class cExecutionMan, 0xC; vtable cExecutionMan_vtbl: dtor, prepause, postpause, the rest the
// shared empty stub func_00411530).
struct cExecutionMan {
    void (*HaltCallback)(void*);    // 0x0 [O]; [R] the ctor zeroes it; [U] cExecutionMan_halt stores its callback,
                                    //     cExecutionMan_checkHalt calls it with HaltData
    void* HaltData;                 // 0x4 [O]; [R] ctor 0; [U] cExecutionMan_halt stores it, checkHalt passes it
    // vptr at 0x8: [R] the ctor and dtor store cExecutionMan_vtbl; main()'s cPS2ExecutionMan stores
    // cPS2ExecutionMan_vtbl

    cExecutionMan() __asm__("cExecutionMan_cExecutionMan__FP13cExecutionMan");

    // The virtuals, in retail slot order (cExecutionMan_vtbl; the pure ones are __pure_virtual there).
    virtual ~cExecutionMan() {}
    virtual void init(int timerHz) = 0;                // [U] cAppMan_run passes 60
    virtual void purge() = 0;
    virtual void wait() = 0;
    virtual void sync() = 0;
    virtual unsigned int getCurrentThreadId() = 0;
    virtual void setTimerHz() = 0;
    virtual int getTimerHz() = 0;
    virtual void load(cAppModule* module) = 0;
    virtual bool isLoadDone() = 0;
    virtual void prepause() __asm__("cExecutionMan_prepause__Fv");
    virtual void postpause() __asm__("cExecutionMan_postpause__Fv");
    virtual void halt() = 0;
    virtual void signalHalt() = 0;

    // Methods bound to their retail symbols by asm labels.
    int checkHalt(bool flag) __asm__("cExecutionMan_checkHalt__FPvi");
    void halt(void (*callback)(void*), void* data) __asm__("cExecutionMan_halt");
    static int timerFunction() __asm__("cExecutionMan_timerFunction__Fv");
};

CHECK_OFFSET(cExecutionMan, HaltCallback, 0x0);
CHECK_OFFSET(cExecutionMan, HaltData, 0x4);
CHECK_SIZE(cExecutionMan, 0xC);
RETAIL_VTABLE_ALIAS("_vt$13cExecutionMan", "cExecutionMan_vtbl")

struct cPS2ExecutionMan : cExecutionMan {
    // inherited from cExecutionMan (0x00000-0x0000B): HaltCallback, HaltData, the vptr (0x00008: [R] main() stores
    // cPS2ExecutionMan_vtbl; [U] wait / halt call slots 11 / 12 / 5 through it)
    int mHaltSema;                  // 0x0000C [U] init: CreateSema; waitHalt__FPv WaitSema, signalHalt SignalSema,
                                    //         purge DeleteSema
    int mMainThreadId;              // 0x00010 [U] init: GetThreadId; halt compares the caller with it; the timer and
                                    //         loader threads WakeupThread it on exit
    int mMainThreadPriority;        // 0x00014 [U] init: ReferThreadStatus(mMainThreadId).currentPriority; the loader
                                    //         thread runs at +1, the timer thread at -1
    int mSyncSema;                  // 0x00018 [U] init: CreateSema; wait WaitSema / PollSema, sync SignalSema, purge
                                    //         DeleteSema
    int mIsWaiting;                 // 0x0001C [U] bool: init 0; wait sets 1 around WaitSema(mSyncSema); sync signals
                                    //         only while it is set
    int mQuit;                      // 0x00020 [U] bool: init 0, purge 1; the timer and loader threads exit when set
                                    //         (a per-function view declares it volatile)
    char unk_00024[0xC];            // 0x00024 untouched (aligns the stack below to 16 bytes)
    char mTimerThreadStack[0x4000]; // 0x00030 [U] init: CreateThread stack (0x4000 bytes) of the timer thread
                                    //         (cPS2ExecutionMan_runTimerThread)
    int mTimerThreadId;             // 0x04030 [U] init: CreateThread / StartThread(id, self); purge
                                    //       Terminate/DeleteThread
    int mTimerSema;                 // 0x04034 [U] init: CreateSema (max 0x400); the INTC handler cPS2ExecutionMan_signalTimer signals
                                    //       it
                                    //         (iSignalSema), the timer thread waits on it; purge DeleteSema
    int mTimerHalted;               // 0x04038 [U] bool: init 0, halt 1; cPS2ExecutionMan_signalTimer stops signalling mTimerSema
    char unk_0403C[0x4];            // 0x0403C untouched
    char mLoadThreadStack[0x10000]; // 0x04040 [U] init: CreateThread stack (0x10000 bytes) of the loader thread
                                    //         (cPS2ExecutionMan_runLoaderThread)
    int mLoadThreadId;              // 0x14040 [U] init: CreateThread (also kept in cPS2ExecutionMan_loaderThreadId); halt suspends it when
                                    //         called from another thread; purge Terminate/DeleteThread
    int mLoadSema;                  // 0x14044 [U] init: CreateSema (max 0x400); load SignalSema, the loader thread
                                    //       waits;
                                    //         purge DeleteSema
    cAppModule* mpLoadModule;       // 0x14048 [U] init 0; load stores its module argument, the loader thread runs its
                                    //         virtual load step and clears it; isLoadDone tests == 0; prepause /
                                    //         postpause test it
    char unk_1404C[0x34];           // 0x1404C untouched (aligns the VU0 buffer to 16 bytes)
    char mVU0State[0x210];          // 0x14080 [U] VU0 register save area: init and postpause save it (vu0_saveState),
                                    //         prepause restores it (vu0_restoreState); VF1-31, ACC, MAC/status/Q/clip
    int mIntcHandlerId;             // 0x14290 [U] init: the INTC 3 handler id (AddIntcHandler2, handler intc_callWithFpuSaved
                                    //       with
                                    //         cPS2ExecutionMan_signalTimer); purge RemoveIntcHandler
    char unk_14294[0x2C];           // 0x14294 never accessed by retail code

    // [R] main() inlines it: the base constructor (out of line), then cPS2ExecutionMan_vtbl.
    cPS2ExecutionMan() {}

    // The cExecutionMan virtuals it overrides (cPS2ExecutionMan_vtbl slots 1-14).
    virtual ~cPS2ExecutionMan();
    virtual void init(int timerHz) __asm__("cPS2ExecutionMan_init"); // timerHz unused
    virtual void purge() __asm__("cPS2ExecutionMan_purge");
    virtual void wait() __asm__("cPS2ExecutionMan_wait");
    virtual void sync() __asm__("cPS2ExecutionMan_sync");
    virtual unsigned int getCurrentThreadId() __asm__("cPS2ExecutionMan_getCurrentThreadId__FPv");
    virtual void setTimerHz() __asm__("cPS2ExecutionMan_setTimerHz__FPv");
    virtual int getTimerHz() __asm__("cPS2ExecutionMan_getTimerHz__FPv");
    virtual void load(cAppModule* module) __asm__("cPS2ExecutionMan_load");
    virtual bool isLoadDone() __asm__("cPS2ExecutionMan_isLoadDone");
    virtual void prepause() __asm__("cPS2ExecutionMan_prepause");
    virtual void postpause() __asm__("cPS2ExecutionMan_postpause");
    virtual void halt() __asm__("cPS2ExecutionMan_halt");
    virtual void signalHalt() __asm__("cPS2ExecutionMan_signalHalt");

    // Methods bound to their retail symbols by asm labels.
    void* waitHalt() __asm__("cPS2ExecutionMan_waitHalt__FPv");
    void runTimerThread() __asm__("cPS2ExecutionMan_runTimerThread");
    void runLoaderThread() __asm__("cPS2ExecutionMan_runLoaderThread");
    static void signalTimer() __asm__("cPS2ExecutionMan_signalTimer");

    static int loaderThreadId __asm__("cPS2ExecutionMan_loaderThreadId");
};

CHECK_OFFSET(cPS2ExecutionMan, mHaltSema, 0x0000C);
CHECK_OFFSET(cPS2ExecutionMan, mMainThreadId, 0x00010);
CHECK_OFFSET(cPS2ExecutionMan, mMainThreadPriority, 0x00014);
CHECK_OFFSET(cPS2ExecutionMan, mSyncSema, 0x00018);
CHECK_OFFSET(cPS2ExecutionMan, mIsWaiting, 0x0001C);
CHECK_OFFSET(cPS2ExecutionMan, mQuit, 0x00020);
CHECK_OFFSET(cPS2ExecutionMan, unk_00024, 0x00024);
CHECK_OFFSET(cPS2ExecutionMan, mTimerThreadStack, 0x00030);
CHECK_OFFSET(cPS2ExecutionMan, mTimerThreadId, 0x04030);
CHECK_OFFSET(cPS2ExecutionMan, mTimerSema, 0x04034);
CHECK_OFFSET(cPS2ExecutionMan, mTimerHalted, 0x04038);
CHECK_OFFSET(cPS2ExecutionMan, unk_0403C, 0x0403C);
CHECK_OFFSET(cPS2ExecutionMan, mLoadThreadStack, 0x04040);
CHECK_OFFSET(cPS2ExecutionMan, mLoadThreadId, 0x14040);
CHECK_OFFSET(cPS2ExecutionMan, mLoadSema, 0x14044);
CHECK_OFFSET(cPS2ExecutionMan, mpLoadModule, 0x14048);
CHECK_OFFSET(cPS2ExecutionMan, unk_1404C, 0x1404C);
CHECK_OFFSET(cPS2ExecutionMan, mVU0State, 0x14080);
CHECK_OFFSET(cPS2ExecutionMan, mIntcHandlerId, 0x14290);
CHECK_OFFSET(cPS2ExecutionMan, unk_14294, 0x14294);
CHECK_SIZE(cPS2ExecutionMan, 0x142C0);
RETAIL_VTABLE_ALIAS("_vt$16cPS2ExecutionMan", "cPS2ExecutionMan_vtbl")

extern void* cExecutionMan_vtbl[16];

#endif /* BX_EXECMAN_H */
