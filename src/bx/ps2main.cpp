#include "common.h"
#include "pc_hook.h"
#include "eeasm.h"
#include "plat/eesystem.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/memblockman.h"
#include "bx/cubicspline.h"
#include "bx/hashname.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "ealib/cdvd.h"
#include "ealib/threads.h"
#include "sce/eekernel.h"
#include "sce/libcdvd.h"
#include "libc.h"
#include "bx/bxutil.h"
#include "bx/memman.h"
#include "ealib/filesys.h"
#include "ealib/timer.h"
#include "main/crowdman2d.h"
#include "sce/libmc.h"
#include "sce/libpad.h"
#include "sce/sifdev.h"
#ifdef HOST
#include "plat/eemem.h"
#endif

//100%
INCLUDE_ASM("bx/ps2main", func_0031A258);
#ifdef SKIP_ASM
/**
 * Returns 0; nothing in the code or data refers to it.
 *
 * An unreferenced stub between cMemBlockMan_validate and vu0_restoreMacFlags, next to the empty func_0031A260.
 *
 * @return 0
 */
extern "C" int func_0031A258(void) {
    return 0;
}
#endif
//100%
INCLUDE_ASM("bx/ps2main", func_0031A260);
#ifdef SKIP_ASM
/**
 * Does nothing; nothing in the code or data refers to it.
 *
 * An empty stub right after func_0031A258.
 */
extern "C" void func_0031A260(void) {

}
#endif

//100%
INCLUDE_ASM("bx/ps2main", vu0_restoreMacFlags);
#ifdef SKIP_ASM
/**
 * Recreates a saved VU0 MAC flag value by running a VU0 multiply whose result raises the same flags.
 *
 * For each of the four components, from the low flag bits upwards (@p flags is shifted left once per component), picks
 * a value: when neither the overflow nor the underflow bit (mask 0x8800) is set, 0.0 if the zero bit (8) is set, else
 * 1.0; otherwise 1e-30 if the zero bit is set (underflow) or 1e30 if not (overflow). The second vector gets the same
 * value, negated when the sign bit (0x80) is set. Then multiplies the two vectors in VF1/VF2 (vmul), keeping the old
 * VF1 and VF2 in $8/$9 and putting them back afterwards. vu0_restoreState calls it with the MAC flags saved at +0x200 of
 * a vu0_saveState buffer.
 *
 * @param flags  the MAC flag word to reproduce
 */
// PORT: PS2-only VU0 FPU-flag probe: builds two float4s from flag bits and multiplies them on VU0.
extern "C" void vu0_restoreMacFlags(int flags)
{
    float lhs[4] __attribute__((aligned(16)));
    float rhs[4] __attribute__((aligned(16)));
    int i;
    for (i = 0; i < 4; i++) {
        float component;
        if ((flags & 0x8800) == 0) {
            component = 0.0f;
            if (!(flags & 8))
                component = 1.0f;
        } else {
            component = 1.0e-30f;
            if (!(flags & 8))
                component = 1.0e30f;
        }
        lhs[i] = component;
        if (flags & 0x80)
            component = -component;
        rhs[i] = component;
        flags <<= 1;
    }
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "qmfc2.ni   $8, $vf1\n"
        "qmfc2.ni   $9, $vf2\n"
        "lqc2       $vf1, %0\n"
        "lqc2       $vf2, %1\n"
        "vmul.xyzw  $vf1, $vf1, $vf2\n"
        "qmtc2.ni   $8, $vf1\n"
        "qmtc2.ni   $9, $vf2\n"
        "vnop\n"
        :
        : "m"(lhs[0]), "m"(rhs[0])
        : "$8", "$9");
#else
    // The host has no VU0 MAC flags: the values above only feed the PS2's flag-setting multiply.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", vu0_saveState);
#ifdef SKIP_ASM
/**
 * Saves the VU0 register state to a 0x210-byte buffer.
 *
 * Stores VF1-VF31 at +0x0..+0x1E0, the accumulator at +0x1F0 (read out through VF1 with vmaddx after VF1 is saved),
 * the MAC flags ($vi17) at +0x200, the status flags ($vi16) at +0x204, Q ($vi22, after vwaitq) at +0x208 and the clip
 * flags ($vi18) at +0x20C. vu0_restoreState restores it. cPS2ExecutionMan_init and cPS2ExecutionMan::postpause save into the PS2 execution
 * manager's buffer at +0x14080.
 *
 * @param buf  the 0x210-byte, 16-byte aligned save buffer
 */
// PORT: PS2-only VU0 state save (VF1-VF31, MAC/status/Q/clip flags, ACC) to a 0x210-byte buffer.
extern "C" void vu0_saveState(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "cfc2.i     $9, $vi17\n"
        "sqc2       $vf1, 0x0($8)\n"
        "sqc2       $vf2, 0x10($8)\n"
        "sw         $9, 0x200($8)\n"
        "sqc2       $vf3, 0x20($8)\n"
        "sqc2       $vf4, 0x30($8)\n"
        "cfc2.ni    $9, $vi16\n"
        "sqc2       $vf5, 0x40($8)\n"
        "sqc2       $vf6, 0x50($8)\n"
        "sw         $9, 0x204($8)\n"
        "vwaitq\n"
        "cfc2.ni    $9, $vi22\n"
        "sw         $9, 0x208($8)\n"
        "cfc2.ni    $9, $vi18\n"
        "sw         $9, 0x20C($8)\n"
        "sqc2       $vf7, 0x60($8)\n"
        "sqc2       $vf8, 0x70($8)\n"
        "vmaddx.xyzw $vf1, $vf0, $vf0x\n"
        "sqc2       $vf9, 0x80($8)\n"
        "sqc2       $vf10, 0x90($8)\n"
        "sqc2       $vf11, 0xA0($8)\n"
        "sqc2       $vf12, 0xB0($8)\n"
        "sqc2       $vf13, 0xC0($8)\n"
        "sqc2       $vf14, 0xD0($8)\n"
        "sqc2       $vf15, 0xE0($8)\n"
        "sqc2       $vf16, 0xF0($8)\n"
        "sqc2       $vf17, 0x100($8)\n"
        "sqc2       $vf18, 0x110($8)\n"
        "sqc2       $vf19, 0x120($8)\n"
        "sqc2       $vf20, 0x130($8)\n"
        "sqc2       $vf21, 0x140($8)\n"
        "sqc2       $vf22, 0x150($8)\n"
        "sqc2       $vf23, 0x160($8)\n"
        "sqc2       $vf24, 0x170($8)\n"
        "sqc2       $vf25, 0x180($8)\n"
        "sqc2       $vf26, 0x190($8)\n"
        "sqc2       $vf27, 0x1A0($8)\n"
        "sqc2       $vf28, 0x1B0($8)\n"
        "sqc2       $vf29, 0x1C0($8)\n"
        "sqc2       $vf30, 0x1D0($8)\n"
        "sqc2       $vf31, 0x1E0($8)\n"
        "sqc2       $vf1, 0x1F0($8)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 register state to save (no interrupt context switches it).
#endif /* EE_INLINE_ASM */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/ps2main", vu0_restoreState);
#ifdef SKIP_ASM
/**
 * Restores the VU0 register state that vu0_saveState saved.
 *
 * Loads Q (+0x208) and the clip flags (+0x20C), the accumulator (+0x1F0, through VF1 and vaddax), VF1-VF6, then
 * recreates the MAC flags from +0x200 with vu0_restoreMacFlags, and finally loads VF7-VF31 and the status flags (+0x204).
 *
 * @param buf  the 0x210-byte save buffer
 */
// PORT: PS2-only VU0 state restore (inverse of vu0_saveState): VF1-VF31, flags, ACC.
extern "C" void vu0_restoreState(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "lw         $9, 0x208($8)\n"
        "ctc2.ni    $9, $vi22\n"
        "lw         $9, 0x20C($8)\n"
        "ctc2.ni    $9, $vi18\n"
        "lqc2       $vf1, 0x1F0($8)\n"
        "vaddax.xyzw ACC, $vf1, $vf0x\n"
        "lqc2       $vf1, 0x0($8)\n"
        "lqc2       $vf2, 0x10($8)\n"
        "lqc2       $vf3, 0x20($8)\n"
        "lqc2       $vf4, 0x30($8)\n"
        "lqc2       $vf5, 0x40($8)\n"
        "lqc2       $vf6, 0x50($8)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 register state to restore (vu0_saveState saves none).
#endif /* EE_INLINE_ASM */
    vu0_restoreMacFlags(*(int*)((char*)buf + 0x200));
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "daddu      $8, %0, $0\n"
        "lqc2       $vf7, 0x60($8)\n"
        "lqc2       $vf8, 0x70($8)\n"
        "lqc2       $vf9, 0x80($8)\n"
        "lqc2       $vf10, 0x90($8)\n"
        "lqc2       $vf11, 0xA0($8)\n"
        "lqc2       $vf12, 0xB0($8)\n"
        "lw         $9, 0x204($8)\n"
        "lqc2       $vf13, 0xC0($8)\n"
        "lqc2       $vf14, 0xD0($8)\n"
        "ctc2.ni    $9, $vi16\n"
        "lqc2       $vf15, 0xE0($8)\n"
        "lqc2       $vf16, 0xF0($8)\n"
        "lqc2       $vf17, 0x100($8)\n"
        "lqc2       $vf18, 0x110($8)\n"
        "lqc2       $vf19, 0x120($8)\n"
        "lqc2       $vf20, 0x130($8)\n"
        "lqc2       $vf21, 0x140($8)\n"
        "lqc2       $vf22, 0x150($8)\n"
        "lqc2       $vf23, 0x160($8)\n"
        "lqc2       $vf24, 0x170($8)\n"
        "lqc2       $vf25, 0x180($8)\n"
        "lqc2       $vf26, 0x190($8)\n"
        "lqc2       $vf27, 0x1A0($8)\n"
        "lqc2       $vf28, 0x1B0($8)\n"
        "lqc2       $vf29, 0x1C0($8)\n"
        "lqc2       $vf30, 0x1D0($8)\n"
        "lqc2       $vf31, 0x1E0($8)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$8", "$9", "memory");
#else
    // The host has no VU0 registers to restore.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", intc_callWithFpuSaved);
#ifdef SKIP_ASM
/**
 * Calls an interrupt callback with all 32 FPU registers preserved, then re-enables interrupts.
 *
 * cPS2ExecutionMan_init installs it as the INTC 3 handler (AddIntcHandler2) with cPS2ExecutionMan::signalTimer as its argument. Saves $f0-$f31
 * on the stack, calls @p handler with @p handlerArg, restores the registers and runs `sync; ei`.
 *
 * @param handlerArg  the value passed to @p handler
 * @param handler  the callback to run
 * @return 1
 */
// PORT: PS2-only handler trampoline: saves/restores all 32 FPU registers around the
// handler call and re-enables interrupts (sync; ei). Needs a native replacement off-PS2.
extern "C" int intc_callWithFpuSaved(int handlerArg, void (*handler)(int))
{
#if EE_INLINE_ASM
    int save[32];
    __asm__ __volatile__(
        "mfc1 $2, $f0\n\tsw $2, %0\n\t"
        "mfc1 $2, $f1\n\tsw $2, %1\n\t"
        "mfc1 $2, $f2\n\tsw $2, %2\n\t"
        "mfc1 $2, $f3\n\tsw $2, %3\n\t"
        "mfc1 $2, $f4\n\tsw $2, %4\n\t"
        "mfc1 $2, $f5\n\tsw $2, %5\n\t"
        "mfc1 $2, $f6\n\tsw $2, %6\n\t"
        "mfc1 $2, $f7\n\tsw $2, %7\n\t"
        : "=m"(save[0]), "=m"(save[1]), "=m"(save[2]), "=m"(save[3]), "=m"(save[4]), "=m"(save[5]), "=m"(save[6]), "=m"(save[7])
        :
        : "$2");
    __asm__ __volatile__(
        "mfc1 $2, $f8\n\tsw $2, %0\n\t"
        "mfc1 $2, $f9\n\tsw $2, %1\n\t"
        "mfc1 $2, $f10\n\tsw $2, %2\n\t"
        "mfc1 $2, $f11\n\tsw $2, %3\n\t"
        "mfc1 $2, $f12\n\tsw $2, %4\n\t"
        "mfc1 $2, $f13\n\tsw $2, %5\n\t"
        "mfc1 $2, $f14\n\tsw $2, %6\n\t"
        "mfc1 $2, $f15\n\tsw $2, %7\n\t"
        : "=m"(save[8]), "=m"(save[9]), "=m"(save[10]), "=m"(save[11]), "=m"(save[12]), "=m"(save[13]), "=m"(save[14]), "=m"(save[15])
        :
        : "$2");
    __asm__ __volatile__(
        "mfc1 $2, $f16\n\tsw $2, %0\n\t"
        "mfc1 $2, $f17\n\tsw $2, %1\n\t"
        "mfc1 $2, $f18\n\tsw $2, %2\n\t"
        "mfc1 $2, $f19\n\tsw $2, %3\n\t"
        "mfc1 $2, $f20\n\tsw $2, %4\n\t"
        "mfc1 $2, $f21\n\tsw $2, %5\n\t"
        "mfc1 $2, $f22\n\tsw $2, %6\n\t"
        "mfc1 $2, $f23\n\tsw $2, %7\n\t"
        : "=m"(save[16]), "=m"(save[17]), "=m"(save[18]), "=m"(save[19]), "=m"(save[20]), "=m"(save[21]), "=m"(save[22]), "=m"(save[23])
        :
        : "$2");
    __asm__ __volatile__(
        "mfc1 $2, $f24\n\tsw $2, %0\n\t"
        "mfc1 $2, $f25\n\tsw $2, %1\n\t"
        "mfc1 $2, $f26\n\tsw $2, %2\n\t"
        "mfc1 $2, $f27\n\tsw $2, %3\n\t"
        "mfc1 $2, $f28\n\tsw $2, %4\n\t"
        "mfc1 $2, $f29\n\tsw $2, %5\n\t"
        "mfc1 $2, $f30\n\tsw $2, %6\n\t"
        "mfc1 $2, $f31\n\tsw $2, %7\n\t"
        : "=m"(save[24]), "=m"(save[25]), "=m"(save[26]), "=m"(save[27]), "=m"(save[28]), "=m"(save[29]), "=m"(save[30]), "=m"(save[31])
        :
        : "$2");
    handler(handlerArg);
    __asm__ __volatile__(
        "lw $2, %0\n\tmtc1 $2, $f0\n\t"
        "lw $2, %1\n\tmtc1 $2, $f1\n\t"
        "lw $2, %2\n\tmtc1 $2, $f2\n\t"
        "lw $2, %3\n\tmtc1 $2, $f3\n\t"
        "lw $2, %4\n\tmtc1 $2, $f4\n\t"
        "lw $2, %5\n\tmtc1 $2, $f5\n\t"
        "lw $2, %6\n\tmtc1 $2, $f6\n\t"
        "lw $2, %7\n\tmtc1 $2, $f7\n\t"
        :
        : "m"(save[0]), "m"(save[1]), "m"(save[2]), "m"(save[3]), "m"(save[4]), "m"(save[5]), "m"(save[6]), "m"(save[7])
        : "$2");
    __asm__ __volatile__(
        "lw $2, %0\n\tmtc1 $2, $f8\n\t"
        "lw $2, %1\n\tmtc1 $2, $f9\n\t"
        "lw $2, %2\n\tmtc1 $2, $f10\n\t"
        "lw $2, %3\n\tmtc1 $2, $f11\n\t"
        "lw $2, %4\n\tmtc1 $2, $f12\n\t"
        "lw $2, %5\n\tmtc1 $2, $f13\n\t"
        "lw $2, %6\n\tmtc1 $2, $f14\n\t"
        "lw $2, %7\n\tmtc1 $2, $f15\n\t"
        :
        : "m"(save[8]), "m"(save[9]), "m"(save[10]), "m"(save[11]), "m"(save[12]), "m"(save[13]), "m"(save[14]), "m"(save[15])
        : "$2");
    __asm__ __volatile__(
        "lw $2, %0\n\tmtc1 $2, $f16\n\t"
        "lw $2, %1\n\tmtc1 $2, $f17\n\t"
        "lw $2, %2\n\tmtc1 $2, $f18\n\t"
        "lw $2, %3\n\tmtc1 $2, $f19\n\t"
        "lw $2, %4\n\tmtc1 $2, $f20\n\t"
        "lw $2, %5\n\tmtc1 $2, $f21\n\t"
        "lw $2, %6\n\tmtc1 $2, $f22\n\t"
        "lw $2, %7\n\tmtc1 $2, $f23\n\t"
        :
        : "m"(save[16]), "m"(save[17]), "m"(save[18]), "m"(save[19]), "m"(save[20]), "m"(save[21]), "m"(save[22]), "m"(save[23])
        : "$2");
    __asm__ __volatile__(
        "lw $2, %0\n\tmtc1 $2, $f24\n\t"
        "lw $2, %1\n\tmtc1 $2, $f25\n\t"
        "lw $2, %2\n\tmtc1 $2, $f26\n\t"
        "lw $2, %3\n\tmtc1 $2, $f27\n\t"
        "lw $2, %4\n\tmtc1 $2, $f28\n\t"
        "lw $2, %5\n\tmtc1 $2, $f29\n\t"
        "lw $2, %6\n\tmtc1 $2, $f30\n\t"
        "lw $2, %7\n\tmtc1 $2, $f31\n\t"
        :
        : "m"(save[24]), "m"(save[25]), "m"(save[26]), "m"(save[27]), "m"(save[28]), "m"(save[29]), "m"(save[30]), "m"(save[31])
        : "$2");
    __asm__ __volatile__("sync\n\tei");
    return 1;
#else
    // The host runs no handler in interrupt context: there are no FPU registers to save around it.
    handler(handlerArg);
    PlatSyncMemory();
    PlatEnableInterrupts();
    return 1;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", setLoaderThreadPriority);
#ifdef SKIP_ASM
/**
 * Sets the PS2 execution manager's loader thread (cPS2ExecutionMan::loaderThreadId) to priority 101 with
 * ChangeThreadPriority.
 *
 * cPS2ExecutionMan_init creates that thread at the main thread's priority + 1 and stores its id in
 * cPS2ExecutionMan::loaderThreadId; cSSXApp::initload calls this afterwards.
 */
extern "C" void setLoaderThreadPriority(void)
{
    ChangeThreadPriority(cPS2ExecutionMan::loaderThreadId, 101);
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", cPS2ExecutionMan_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// 100.00 objdiff; blocked only by the symbol name: needs 0x4A30F0 named _gp (linker symbol in SLUS_207.72.ld) instead of D_004A30F0.
// gas never makes '_gp' gp-relative, gcc treats 'extern int _gp' as small data (one unsplit la insn -> cse'd, hoisted, no tie).
extern "C" void signalTimer__16cPS2ExecutionMan();
extern "C" void runTimerThread__16cPS2ExecutionMan();
extern "C" void runLoaderThread__16cPS2ExecutionMan();
extern "C" int GetThreadId();
int ReferThreadStatus_view(int id, void* st) __asm__("ReferThreadStatus");
int CreateSema_view(void* sema) __asm__("CreateSema");
void StartThread_view(int id, void* arg) __asm__("StartThread");

// cPS2ExecutionMan (bx/execman.h) as cPS2ExecutionMan_init sees it: the same members; mQuit keeps the view's
// qualifier (retail stores it before the vu0_saveState call).
struct sMgr_31A6D8 {
    char pad0[0xC];                 // 0x0 cExecutionMan
    int mHaltSema;                  // 0xC
    int mMainThreadId;              // 0x10
    int mMainThreadPriority;        // 0x14
    int mSyncSema;                  // 0x18
    int mIsWaiting;                 // 0x1C
    volatile int mQuit;             // 0x20
    char pad24[0xC];
    char mTimerThreadStack[0x4000]; // 0x30
    int mTimerThreadId;             // 0x4030
    int mTimerSema;                 // 0x4034
    int mTimerHalted;               // 0x4038
    int pad403C;
    char mLoadThreadStack[0x10000]; // 0x4040
    int mLoadThreadId;              // 0x14040
    int mLoadSema;                  // 0x14044
    int mpLoadModule;               // 0x14048
    int pad1404C;
    char pad14050[0x30];
    char mVU0State[0x210];          // 0x14080
    int mIntcHandlerId;             // 0x14290
};
// Sony EE kernel ThreadParam / SemaParam.
struct sThreadParam_31A6D8 {
    int status;
    void (*entry)();
    void* stack;
    int stackSize;
    void* gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
};
struct sSemaParam_31A6D8 {
    int count;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};

/**
 * Starts the PS2 execution manager: its semaphores, its loader and timer threads and its INTC 3 interrupt handler.
 *
 * Clears the quit flag (+0x20), saves the current VU0 state into the buffer at +0x14080 (vu0_saveState), records the
 * calling (main) thread's id (+0x10) and its current priority (+0x14, from ReferThreadStatus). Creates the halt
 * semaphore (+0xC) and the sync semaphore (+0x18, its waiting flag +0x1C cleared), and a counting semaphore (max
 * 0x400) for loader jobs (+0x14044, pending job +0x14048 cleared). Creates and starts the loader thread
 * (cPS2ExecutionMan::runLoaderThread, 0x10000-byte stack at +0x4040, priority main + 1; id at +0x14040 and in
 * cPS2ExecutionMan::loaderThreadId), clears the halt-request flag (+0x4038), creates the timer counting semaphore
 * (+0x4034, max 0x400) and starts the timer thread (cPS2ExecutionMan::runTimerThread, 0x4000-byte stack at +0x30,
 * priority main - 1; id at +0x4030). Both threads get @p self as their
 * argument and _gp as their $gp. Finally, between DisableIntc(3) and EnableIntc(3), installs intc_callWithFpuSaved as
 * the INTC 3 handler with AddIntcHandler2, passing cPS2ExecutionMan::signalTimer as its argument; the handler id goes to +0x14290.
 */
extern "C" void cPS2ExecutionMan_init(sMgr_31A6D8* self)
{
    sThreadParam_31A6D8 st;
    sSemaParam_31A6D8 haltSemaParam;
    sSemaParam_31A6D8 syncSemaParam;
    sSemaParam_31A6D8 countingSemaParam;
    sThreadParam_31A6D8 tp;
    self->mQuit = 0;
    vu0_saveState(self->mVU0State);
    self->mMainThreadId = GetThreadId();
    memset(&st, 0, 0x30);
    ReferThreadStatus_view(self->mMainThreadId, &st);
    self->mMainThreadPriority = st.currentPriority;
    memset(&haltSemaParam, 0, 0x18);
    self->mHaltSema = CreateSema_view(&haltSemaParam);
    memset(&syncSemaParam, 0, 0x18);
    self->mSyncSema = CreateSema_view(&syncSemaParam);
    self->mIsWaiting = 0;
    memset(&countingSemaParam, 0, 0x18);
    countingSemaParam.maxCount = 0x400;
    self->mLoadSema = CreateSema_view(&countingSemaParam);
    self->mpLoadModule = 0;
    memset(&tp, 0, 0x30);
    tp.status = 0x10;
    tp.entry = runLoaderThread__16cPS2ExecutionMan;
    tp.stack = self->mLoadThreadStack;
    tp.stackSize = 0x10000;
    tp.initPriority = self->mMainThreadPriority + 1;
    tp.gpReg = &_gp;
    tp.currentPriority = self->mMainThreadPriority + 1;
    tp.attr = 0;
    tp.option = 0;
    self->mLoadThreadId = CreateThread(&tp);
    cPS2ExecutionMan::loaderThreadId = self->mLoadThreadId;
    StartThread_view(self->mLoadThreadId, self);
    self->mTimerHalted = 0;
    memset(&countingSemaParam, 0, 0x18);
    countingSemaParam.maxCount = 0x400;
    self->mTimerSema = CreateSema_view(&countingSemaParam);
    memset(&tp, 0, 0x30);
    tp.status = 0x10;
    tp.entry = runTimerThread__16cPS2ExecutionMan;
    tp.stack = self->mTimerThreadStack;
    tp.stackSize = 0x4000;
    tp.gpReg = &_gp;
    tp.initPriority = self->mMainThreadPriority - 1;
    tp.currentPriority = self->mMainThreadPriority - 1;
    tp.attr = 0;
    tp.option = 0;
    self->mTimerThreadId = CreateThread(&tp);
    StartThread_view(self->mTimerThreadId, self);
    DisableIntc(3);
    self->mIntcHandlerId = AddIntcHandler2(3, (void (*)())intc_callWithFpuSaved, 0, signalTimer__16cPS2ExecutionMan);
    EnableIntc(3);
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", purge__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Shuts the PS2 execution manager down, undoing cPS2ExecutionMan_init.
 *
 * Between DisableIntc(3) and EnableIntc(3) removes the INTC 3 handler (id at +0x14290). Sets the quit flag
 * (+0x20) and signals the loader semaphore (+0x14044) and the timer semaphore (+0x4034) so both threads see it, then
 * sleeps twice (each thread wakes this one, the main thread, on its way out). Terminates and deletes the timer
 * thread (+0x4030) and the loader thread (+0x14040), then deletes the timer, loader, sync (+0x18) and halt (+0xC)
 * semaphores.
 */
void cPS2ExecutionMan::purge()
{
    DisableIntc(3);
    RemoveIntcHandler(3, mIntcHandlerId);
    EnableIntc(3);
    mQuit = (int)1;
    SignalSema(mLoadSema);
    SignalSema(mTimerSema);
    SleepThread();
    SleepThread();
    TerminateThread(mTimerThreadId);
    DeleteThread(mTimerThreadId);
    TerminateThread(mLoadThreadId);
    DeleteThread(mLoadThreadId);
    DeleteSema(mTimerSema);
    DeleteSema(mLoadSema);
    DeleteSema(mSyncSema);
    DeleteSema(mHaltSema);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/ps2main", prepause__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Restores the VU0 state saved at +0x14080 (vu0_restoreState) when a loader job is pending (+0x14048).
 *
 * Slot 11 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl (cExecutionMan::prepause in the base vtable); cPS2ExecutionMan::wait
 * calls it before it blocks on the sync semaphore.
 */
void cPS2ExecutionMan::prepause()
{
    if (mpLoadModule != 0) {
        vu0_restoreState((char*)&mVU0State);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/ps2main", postpause__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Saves the VU0 state into the buffer at +0x14080 (vu0_saveState) when a loader job is pending (+0x14048).
 *
 * Slot 12 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl (cExecutionMan::postpause in the base vtable); cPS2ExecutionMan::wait
 * calls it after its wait on the sync semaphore ends.
 */
void cPS2ExecutionMan::postpause()
{
    if (mpLoadModule != 0) {
        vu0_saveState((char*)&mVU0State);
    }
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", wait__16cPS2ExecutionMan);
#ifdef SKIP_ASM
void* WaitSema_view(int) __asm__("WaitSema");

/**
 * Blocks the calling thread until cPS2ExecutionMan::sync signals the sync semaphore, wrapped in the pause hooks.
 *
 * Sets the waiting flag (+0x1C), calls vtable slot 11 (cPS2ExecutionMan::prepause in this class), waits on the sync semaphore
 * (+0x18), clears the waiting flag, drains any extra signals with PollSema (it loops while PollSema returns the
 * semaphore id), and calls vtable slot 12 (cPS2ExecutionMan::postpause).
 */
void cPS2ExecutionMan::wait()
{
    mIsWaiting = 1;
    prepause();
    WaitSema_view(mSyncSema);
    mIsWaiting = 0;
    while (PollSema(mSyncSema) == mSyncSema)
    {
    }
    postpause();
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", sync__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Wakes a thread blocked in cPS2ExecutionMan::wait: signals the sync semaphore (+0x18) when the waiting flag (+0x1C) is set.
 */
void cPS2ExecutionMan::sync()
{
    if (mIsWaiting != 0) {
        SignalSema(mSyncSema);
    }
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", waitHalt__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Waits on the PS2 execution manager's halt semaphore (+0xC), which cPS2ExecutionMan::signalHalt signals.
 *
 * @return WaitSema's result
 */
void* cPS2ExecutionMan::waitHalt()
{
    return WaitSema_view(mHaltSema);
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", signalHalt__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Signals the halt semaphore (+0xC), releasing a thread blocked in cPS2ExecutionMan::waitHalt, then sleeps forever.
 *
 * Slot 14 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl; cExecutionMan::checkHalt calls it after running the halt
 * callback when its flag is set (cAppMan::checkHalt passes 1). Never returns.
 */
// From peak3project's fork (github.com/peak3project/ssx3).
void cPS2ExecutionMan::signalHalt()
{
    SignalSema(mHaltSema);
    for (;;) {
        SleepThread();
    }
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", halt__16cPS2ExecutionMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Halts the PS2 execution manager: stops the timer wake-ups and the loader thread, then runs or waits for the halt.
 *
 * Slot 13 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl, called by cExecutionMan::halt once it has stored the halt
 * callback. Sets the halt-request flag (+0x4038, which stops cPS2ExecutionMan::signalTimer waking the timer thread) and, unless it
 * runs on the loader thread (+0x14040), suspends that thread. On the main thread (+0x10) it runs
 * cExecutionMan::checkHalt(self, 0) directly; on any other thread it calls vtable slot 5 (cPS2ExecutionMan::sync, which wakes
 * the main thread if it is waiting in cPS2ExecutionMan::wait) and then waits on the halt semaphore (cPS2ExecutionMan::waitHalt).
 */
// Halt request: on the execution thread checks the halt directly; otherwise forwards it and wakes the worker.
void cPS2ExecutionMan::halt()
{
    cPS2ExecutionMan* man = (cPS2ExecutionMan*)this;
    *(volatile int*)&man->mTimerHalted = 1;
    int cur = GetThreadId();
    if (cur != man->mLoadThreadId) {
        SuspendThread(man->mLoadThreadId);
    }
    if (cur == man->mMainThreadId) {
        checkHalt(false);
        return;
    }
    man->sync();
    waitHalt();
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", setTimerHz__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Does nothing (slot 7 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl).
 */
void cPS2ExecutionMan::setTimerHz()
{
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", getTimerHz__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Returns 60 (slot 8 of the PS2 execution manager vtable cPS2ExecutionMan_vtbl).
 *
 * @return 60
 */
int cPS2ExecutionMan::getTimerHz()
{
    return 0x3C;
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", signalTimer__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Wakes the timer thread from the INTC 3 interrupt unless a halt has been requested.
 *
 * Runs inside intc_callWithFpuSaved (the handler cPS2ExecutionMan_init installs). Gets the execution manager with getTheExecutionMan and,
 * while its halt-request flag (+0x4038) is clear, signals the timer semaphore (+0x4034) with iSignalSema, releasing
 * one pass of cPS2ExecutionMan::runTimerThread.
 */
void cPS2ExecutionMan::signalTimer()
{
    cPS2ExecutionMan* app = (cPS2ExecutionMan*)((char*)getTheExecutionMan());
    if ((volatile int)app->mTimerHalted == 0) {
        iSignalSema(app->mTimerSema);
    }
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", runTimerThread__16cPS2ExecutionMan);
#ifdef SKIP_ASM
// PORT: cExecutionMan::timerFunction is called with self here; bind the 1-arg form to that symbol.
int cExecutionMan_timerFunction_1(void* self) __asm__("timerFunction__13cExecutionMan");

/**
 * Runs the PS2 execution manager's timer thread (its entry point).
 *
 * Each time the timer semaphore (+0x4034, signalled from the interrupt by cPS2ExecutionMan::signalTimer) is released and the quit flag
 * (+0x20) is still clear, calls cExecutionMan::timerFunction (which runs cAppMan_timerFunction on cAppMan_TheAppMan, the per-tick update).
 * Once the quit flag is set, wakes the main thread (+0x10) and sleeps.
 */
void cPS2ExecutionMan::runTimerThread()
{
    while (WaitSema_view(mTimerSema), (volatile int)mQuit == 0)
    {
        cExecutionMan_timerFunction_1(this);
    }
    WakeupThread(mMainThreadId);
    SleepThread();
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", runLoaderThread__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Runs the PS2 execution manager's loader thread (its entry point).
 *
 * Each time the loader semaphore (+0x14044, signalled by cPS2ExecutionMan::load) is released and the quit flag (+0x20) is
 * still clear, runs the pending module's load() (+0x14048) and then clears the job pointer, which
 * cPS2ExecutionMan::isLoadDone reports as done. Once the quit flag is set, wakes the main thread (+0x10) and sleeps.
 */
void cPS2ExecutionMan::runLoaderThread()
{
    while (WaitSema_view((this)->mLoadSema), *(volatile int*)&(this)->mQuit == 0)
    {
        cAppModule* module = *(cAppModule* volatile*)&(this)->mpLoadModule;
        module->load();
        *(void*volatile*)&(this)->mpLoadModule = 0;
    }
    WakeupThread((this)->mMainThreadId);
    SleepThread();
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", load__16cPS2ExecutionManP10cAppModule);
#ifdef SKIP_ASM
/**
 * Hands an object to the loader thread: stores it as the pending job (+0x14048) and signals the loader semaphore.
 *
 * cPS2ExecutionMan::runLoaderThread then calls the object's virtual slot 2 and clears the job; cPS2ExecutionMan::isLoadDone reports when it has.
 *
 * @param module  the job object
 */
void cPS2ExecutionMan::load(cAppModule* module)
{
    mpLoadModule = module;
    SignalSema(mLoadSema);
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", isLoadDone__16cPS2ExecutionMan);
#ifdef SKIP_ASM
/**
 * Returns whether the loader thread has finished its job (the pending job at +0x14048 is null).
 *
 * @return true when no job is pending
 */
bool cPS2ExecutionMan::isLoadDone()
{
    return mpLoadModule == 0;
}
#endif

//99.5% - single $gp-relative sw; SN's assembler doesn't support %gp_rel(),
// so our object always carries a real relocation here while the target's
// raw disassembly has the offset already baked in as a literal immediate.
INCLUDE_ASM("bx/ps2main", clearDiscTrayOpened);
#ifdef SKIP_ASM
/**
 * Clears the flag cd_discTrayOpenedFlag, which cd_recoverReadError sets when it finds the disc tray has been opened.
 *
 * cGameComm::setState calls it on entering the GameActive state.
 */
extern "C" void clearDiscTrayOpened()
{
    cd_discTrayOpenedFlag = 0;
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", cd_recoverReadError);
#ifdef SKIP_ASM
/**
 * Recovers from a failed disc read and notes whether the disc tray was opened (a sync task).
 *
 * systemInit installs it with SYNCTASK_add in place of the CD file system's CDVD_checkFailedRead, which does the same
 * recovery. When cd_trayCheckPendingFlag is set, clears it and calls sceCdTrayReq(2, ...) (command 2, the result is discarded).
 * When both bits 2 and 4 (mask 6) of the CD file system flags (CDVD_state) are set, calls sceCdTrayReq(2, ...) again
 * and sets cd_discTrayOpenedFlag when it reports a nonzero count, clears the two bits and re-runs the read with CDVD_recoverRead.
 *
 * @return 0
 */
extern "C" int cd_recoverReadError(void)
{
    int flags = CDVD_state[0];
    if (cd_trayCheckPendingFlag != 0) {
        int trayStatus;
        cd_trayCheckPendingFlag = 0;
        trayStatus = 0;
        sceCdTrayReq(2, &trayStatus);
    }
    if ((flags & 6) == 6) {
        int trayChanged = 0;
        sceCdTrayReq(2, &trayChanged);
        if (trayChanged != 0)
            cd_discTrayOpenedFlag = 1;
        CDVD_state[0] &= ~6;
        CDVD_recoverRead();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", systemInit);
#ifdef SKIP_ASM
extern "C" void cMemMan_initialize(char* heap, int size);
extern "C" int FILESYS_getopts(void* cfg);
extern "C" void CDVD_checkFailedRead(void);
extern "C" void cd_recoverReadError_2(void) __asm__("cd_recoverReadError");
void SYNCTASK_del_view(void (*fn)(void)) __asm__("SYNCTASK_del");
void SYNCTASK_add_view(void (*fn)(void), int a, int b) __asm__("SYNCTASK_add");
extern "C" void MEM_alloc(void);
extern "C" void MEM_free(void);

struct sIoCfg_SysInit {
    int size;               // 0x0
    void (*fnA)(void);      // 0x4
    void (*fnB)(void);      // 0x8
    int mode;               // 0xC
    char pad_0x10[0x14];
};

/**
 * Boot-time setup of the PS2 side: IOP modules, random seed, heap, file system and the per-frame sync task.
 *
 * Loads SIO2MAN, PADMAN, LIBSD, SNDDRV, MCMAN and MCSERV.IRX, seeds BXsrand() from a clock reading, hands the
 * memory from just past a 64-byte-aligned scratch block (+0x800) up to EndOfHeap() to
 * cMemMan_initialize(), installs MEM_alloc/MEM_free as the file system's allocator, runs FILESYS_init(48,
 * 500, 32) and ASYNCFILE_init(16, 0), swaps sync task CDVD_checkFailedRead for cd_recoverReadError and finally passes
 * "cd:" to FILESYS_setcurrentpath() (probably selecting the default file device).
 */
// Boot-time setup: IOP modules, timers, random seed, heap, file system and the per-frame sync task.
extern "C" void systemInit(void)
{
    bxIop_initIop(bxIop_instance);
    bxIop_loadModule(bxIop_instance, "SIO2MAN.IRX", 1, 0, 0);
    bxIop_loadModule(bxIop_instance, "PADMAN.IRX", 1, 0, 0);
    bxIop_loadModule(bxIop_instance, "LIBSD.IRX", 1, 0, 0);
    bxIop_loadModule(bxIop_instance, "SNDDRV.IRX", 1, 0, 0);
    bxIop_loadModule(bxIop_instance, "MCMAN.IRX", 1, 0, 0);
    bxIop_loadModule(bxIop_instance, "MCSERV.IRX", 1, 0, 0);
    sceMcInit();
    scePadInit(0);
    int clock[2];
    sceCdReadClock(clock);
    BXsrand(clock[0] ^ (clock[1] << 3));
    THREAD_init();
#ifdef HOST
    // PORT: the host C library owns malloc's heap, so the game's arena (up to EndOfHeap) starts where the platform
    // layer says (plat/mem), not just past a probe allocation.
    char* heap = PlatHeapStart();
#else
    char* heapProbe = (char*)malloc(0x400);
    free(heapProbe);
    char* heap = (char*)(((int)heapProbe + 0x3F) & ~0x3F) + 0x800;
#endif /* HOST */
    cMemMan_initialize(heap, EndOfHeap() - heap);
    TIMER_setHblankRate(1);
    TIMER_init(0x3C);
    sIoCfg_SysInit cfg;
    cfg.size = 36;
    FILESYS_getopts(&cfg);
    cfg.fnA = MEM_alloc;
    cfg.fnB = MEM_free;
    cfg.mode = 2;
    FILESYS_setopts((int*)(&cfg));
    FILESYS_init(0x30, 500, 0x20);
    ASYNCFILE_init(0x10, 0);
    SYNCTASK_del_view(CDVD_checkFailedRead);
    SYNCTASK_add_view(cd_recoverReadError_2, 0, 0);
    FILESYS_setcurrentpath("cd:");
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/ps2main", main);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align).
extern "C" void __main(void); // __main

// PORT: bound to "main" by asm label so gcc doesn't emit its own __main call;
// the target calls __main (__main) explicitly. Off-PS2 this is plain main().
int main_impl(int argc, char** argv) __asm__("main");

/**
 * Program entry point: initialises the system, creates the PS2 execution manager and runs the application.
 *
 * Calls __main (__main) and systemInit(), creates the 0x142C0-byte "PS2ExecutionMan" (a cPS2ExecutionMan), then
 * hands it to cAppMan::run() on the application object (cAppMan_TheAppMan).
 *
 * @param argc  the argument count, passed to cAppMan::run()
 * @param argv  the argument strings, passed to cAppMan::run()
 * @return cAppMan::run()'s result
 */
int main_impl(int argc, char** argv)
{
    __main();
    systemInit();
    cExecutionMan* exec = new ("PS2ExecutionMan", 0, 0) cPS2ExecutionMan;
    return cAppMan_TheAppMan->run(exec, argc, argv);
}
#endif

//100%
INCLUDE_ASM("bx/ps2main", shutdownAndLoadExec);
#ifdef SKIP_ASM
/**
 * Shuts the game's systems down and loads another executable with LoadExecPS2.
 *
 * Calls virtual slot 2 of cAppMan_TheAppMan (cAppMan::loadexecpurge in cAppMan_vtbl, which purges the execution
 * manager), then sceCdMmode(2), sceCdInit(0) and sceCdInit(5) (sceCdInit has the shape of libcdvd's
 * sceCdInit; mode 5 shuts the CD client down), sceSifExitCmd (removes the DMAC 5 handler), and finally passes the
 * arguments to LoadExecPS2, which packs them with execArgs_copyToKernel and calls _LoadExecPS2.
 *
 * @param path  path of the executable to load
 * @param argc  argument count
 * @param argv  argument strings
 */
extern "C" void shutdownAndLoadExec(int path, int argc, int argv)
{
    cAppMan_TheAppMan->loadexecpurge();
    sceCdMmode(2);
    sceCdInit(0);
    sceCdInit(5);
    sceSifExitCmd();
    LoadExecPS2(path, argc, argv);
}
#endif
