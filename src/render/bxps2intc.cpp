#include "common.h"
#include "vu0.h"
#include "plat/eesystem.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/transformmodifier.h"
#include "object/splinemodifier.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "placementnew.h"
#include "bx/memory.h"
#include "render/bxps2ds.h"
#include "render/bxps2intc.h"
#include "render/lightman.h"
#include "sce/eekernel.h"

// One of the table's three interrupt counters (names ours).
struct tIntcCounter {
    int count;                      // 0x0 [U] the VIF1 handler (intc_handleVif1) increments the first one's
    int reserved;                   // 0x4 [R] tIntcHandlerTable_clearCounters zeroes it; nothing else reads or writes it
};

// The renderer's interrupt handler table (cPS2GraphicsMan_intcHandlerTable; struct name ours, the id tables' names are the preview build's
// bxps2intc.cpp asserts): the INTC handler ids by cause and the DMAC handler ids by channel, -1 when none, and three
// interrupt counters.
struct tIntcHandlerTable {
    int mIntCID[16];                // 0x00 [P] mIntCID; [R] tIntcHandlerTable_init fills -1; [U] tIntcHandlerTable_addIntcHandler / tIntcHandlerTable_removeIntcHandler
    int mDMACID[16];                // 0x40 [P] mDMACID; [R] tIntcHandlerTable_init fills -1; [U] tIntcHandlerTable_addDmacHandler / tIntcHandlerTable_removeDmacHandler
    tIntcCounter mCounters[3];      // 0x80 [R] tIntcHandlerTable_clearCounters zeroes them; [U] intc_handleVif1 counts into the first
};

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_installRenderHandlers);
#ifdef SKIP_ASM
extern "C" void tIntcHandlerTable_addIntcHandler(tIntcHandlerTable* self, int cause, int (*handler)(void), int arg);

/**
 * Installs the renderer's two INTC handlers: intc_handleVif1 for cause 5 (VIF1) and intc_handleVu1 for cause 7 (VU1).
 *
 * Both go through tIntcHandlerTable_addIntcHandler with a 0 argument, which records each handler id in the per-cause table at +0x0.
 */
extern "C" void tIntcHandlerTable_installRenderHandlers(tIntcHandlerTable* self)
{
    tIntcHandlerTable_addIntcHandler(self, 5, intc_handleVif1, 0);
    tIntcHandlerTable_addIntcHandler(self, 7, intc_handleVu1, 0);
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_removeRenderHandlers);
#ifdef SKIP_ASM
/**
 * Removes the renderer's INTC handlers for causes 5 (VIF1) and 7 (VU1) with tIntcHandlerTable_removeIntcHandler.
 *
 * @return tIntcHandlerTable_removeIntcHandler's result for cause 7
 */
extern "C" void* tIntcHandlerTable_removeRenderHandlers(tIntcHandlerTable* self)
{
    tIntcHandlerTable_removeIntcHandler(self, 5);
    return tIntcHandlerTable_removeIntcHandler(self, 7);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_init);
#ifdef SKIP_ASM
static inline void tIntcHandlerTable_init_fill(int* p, int v)
{
    int i;
    for (i = 15; i >= 0; i--) {
        p[i] = v;
    }
}

/**
 * Sets up the renderer's interrupt handler table (cPS2GraphicsMan_intcHandlerTable in cPS2GraphicsMan_Init).
 *
 * Fills the 16 INTC handler ids (+0x0) and the 16 DMAC handler ids (+0x40) with -1 (the preview build's bxps2intc.cpp
 * asserts call these mIntCID and mDMACID), clears the counters at +0x80 (tIntcHandlerTable_clearCounters) and installs the VIF1/VU1
 * handlers (tIntcHandlerTable_installRenderHandlers).
 */
extern "C" void tIntcHandlerTable_init(tIntcHandlerTable* self)
{
    tIntcHandlerTable_init_fill(self->mIntCID, -1);
    tIntcHandlerTable_init_fill(self->mDMACID, -1);
    tIntcHandlerTable_clearCounters(self);
    tIntcHandlerTable_installRenderHandlers(self);
}
#endif


//99.29%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_shutdown__FPv);
#ifdef SKIP_ASM
/**
 * Tears down the renderer's interrupt handlers by removing the VIF1/VU1 ones (tIntcHandlerTable_removeRenderHandlers).
 *
 * cPS2GraphicsMan_Purge calls it on cPS2GraphicsMan_intcHandlerTable.
 *
 * @return tIntcHandlerTable_removeRenderHandlers's result
 */
void* tIntcHandlerTable_shutdown(void* self)
{
    return tIntcHandlerTable_removeRenderHandlers((tIntcHandlerTable*)self);
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_clearCounters);
#ifdef SKIP_ASM
struct sRailPair {
    int a;
    int b;
};

/**
 * Zeroes the three counter pairs at +0x80 of the interrupt handler table (the VIF1 handler counts into the first).
 */
extern "C" void tIntcHandlerTable_clearCounters(tIntcHandlerTable* self)
{
    int i;
    for (i = 0; i < 3; i++) {
        self->mCounters[i].count = 0;
        self->mCounters[i].reserved = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", func_00361F90__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing; cPS2GraphicsMan_DrawFrame calls it on the interrupt handler table (cPS2GraphicsMan_intcHandlerTable) at the end of a frame.
 */
void func_00361F90(void* self)
{
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_addIntcHandler);
#ifdef SKIP_ASM
int DisableIntc_view(int ch) __asm__("DisableIntc");

/**
 * Registers an INTC handler for an interrupt cause and records its id.
 *
 * Calls DisableIntc(cause), stores the id AddIntcHandler(cause, handler, next) returns at +cause*4, then calls
 * EnableIntc(cause).
 *
 * @param cause  INTC cause number (5 = VIF1, 7 = VU1)
 * @param handler  handler function
 * @param next  argument passed through to AddIntcHandler
 */
extern "C" void tIntcHandlerTable_addIntcHandler(tIntcHandlerTable* self, int cause, int (*handler)(void), int next)
{
    DisableIntc_view(cause);
    self->mIntCID[cause] = AddIntcHandler(cause, (void (*)(void))handler, next);
    EnableIntc(cause);
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_removeIntcHandler);
#ifdef SKIP_ASM
void* RemoveIntcHandler_view(int ch, int id) __asm__("RemoveIntcHandler");

/**
 * Removes the INTC handler recorded for a cause.
 *
 * Calls DisableIntc(ch), sets the cause's slot (+ch*4) to -1 and calls RemoveIntcHandler with the old id.
 *
 * @param ch  INTC cause number
 * @return RemoveIntcHandler's result
 */
extern "C" void* tIntcHandlerTable_removeIntcHandler(tIntcHandlerTable* self, int ch)
{
    DisableIntc_view(ch);
    int* handlerSlot = &self->mIntCID[ch];
    int id = *handlerSlot;
    *handlerSlot = -1;
    return RemoveIntcHandler_view(ch, id);
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_addDmacHandler);
#ifdef SKIP_ASM
/**
 * Registers a DMAC handler for a channel and records its id.
 *
 * Calls DisableDmac(channel), stores the id AddDmacHandler(channel, handler, next) returns at +0x40 + channel*4, then
 * calls EnableDmac(channel).
 *
 * @param owner  the interrupt handler table
 * @param channel  DMA channel number
 * @param handler  handler function
 * @param next  argument passed through to AddDmacHandler
 */
extern "C" void tIntcHandlerTable_addDmacHandler(tIntcHandlerTable* owner, int channel, int handler, int next)
{
    DisableDmac(channel);
    owner->mDMACID[channel] = AddDmacHandler(channel, handler, next);
    EnableDmac(channel);
}
#endif
//100%
INCLUDE_ASM("render/bxps2intc", tIntcHandlerTable_removeDmacHandler);
#ifdef SKIP_ASM
/**
 * Removes the DMAC handler recorded for a channel.
 *
 * Calls DisableDmac(idx), sets the channel's slot (+0x40 + idx*4) to -1 and calls RemoveDmacHandler with the old id.
 *
 * @param idx  DMA channel number
 */
extern "C" void tIntcHandlerTable_removeDmacHandler(tIntcHandlerTable* self, int idx)
{
    DisableDmac(idx);
    int* ids = self->mDMACID;
    int* slot = ids + idx;
    int old = *slot;
    *slot = -1;
    RemoveDmacHandler(idx, old);
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", saveFpuRegisters);
#ifdef SKIP_ASM
/**
 * Stores all 32 FPU registers into buf as 64-bit words (the interrupt handlers' save half; restoreFpuRegisters restores).
 *
 * @param buf  0x100-byte save area
 */
// PORT: PS2-only inline asm (dump all 32 FPU registers as 64-bit words into buf).
extern "C" void saveFpuRegisters(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "por       $2, $0, $0\n"
        "mfc1      $2, $f0\n"
        "sd        $2, 0x0(%0)\n"
        "mfc1      $2, $f1\n"
        "sd        $2, 0x8(%0)\n"
        "mfc1      $2, $f2\n"
        "sd        $2, 0x10(%0)\n"
        "mfc1      $2, $f3\n"
        "sd        $2, 0x18(%0)\n"
        "mfc1      $2, $f4\n"
        "sd        $2, 0x20(%0)\n"
        "mfc1      $2, $f5\n"
        "sd        $2, 0x28(%0)\n"
        "mfc1      $2, $f6\n"
        "sd        $2, 0x30(%0)\n"
        "mfc1      $2, $f7\n"
        "sd        $2, 0x38(%0)\n"
        "mfc1      $2, $f8\n"
        "sd        $2, 0x40(%0)\n"
        "mfc1      $2, $f9\n"
        "sd        $2, 0x48(%0)\n"
        "mfc1      $2, $f10\n"
        "sd        $2, 0x50(%0)\n"
        "mfc1      $2, $f11\n"
        "sd        $2, 0x58(%0)\n"
        "mfc1      $2, $f12\n"
        "sd        $2, 0x60(%0)\n"
        "mfc1      $2, $f13\n"
        "sd        $2, 0x68(%0)\n"
        "mfc1      $2, $f14\n"
        "sd        $2, 0x70(%0)\n"
        "mfc1      $2, $f15\n"
        "sd        $2, 0x78(%0)\n"
        "mfc1      $2, $f16\n"
        "sd        $2, 0x80(%0)\n"
        "mfc1      $2, $f17\n"
        "sd        $2, 0x88(%0)\n"
        "mfc1      $2, $f18\n"
        "sd        $2, 0x90(%0)\n"
        "mfc1      $2, $f19\n"
        "sd        $2, 0x98(%0)\n"
        "mfc1      $2, $f20\n"
        "sd        $2, 0xA0(%0)\n"
        "mfc1      $2, $f21\n"
        "sd        $2, 0xA8(%0)\n"
        "mfc1      $2, $f22\n"
        "sd        $2, 0xB0(%0)\n"
        "mfc1      $2, $f23\n"
        "sd        $2, 0xB8(%0)\n"
        "mfc1      $2, $f24\n"
        "sd        $2, 0xC0(%0)\n"
        "mfc1      $2, $f25\n"
        "sd        $2, 0xC8(%0)\n"
        "mfc1      $2, $f26\n"
        "sd        $2, 0xD0(%0)\n"
        "mfc1      $2, $f27\n"
        "sd        $2, 0xD8(%0)\n"
        "mfc1      $2, $f28\n"
        "sd        $2, 0xE0(%0)\n"
        "mfc1      $2, $f29\n"
        "sd        $2, 0xE8(%0)\n"
        "mfc1      $2, $f30\n"
        "sd        $2, 0xF0(%0)\n"
        "mfc1      $2, $f31\n"
        "sd        $2, 0xF8(%0)\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$2", "memory");
#else
    // The host's handlers run in no interrupt context: the FPU registers need no saving.
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("render/bxps2intc", restoreFpuRegisters);
#ifdef SKIP_ASM
/**
 * Reloads all 32 FPU registers from buf, as saved by saveFpuRegisters.
 *
 * @param buf  0x100-byte save area
 */
// PORT: PS2-only inline asm (reload all 32 FPU registers from buf; deliberately
// no FPU clobbers so the compiler doesn't save/restore $f20-$f31 around it).
extern "C" void restoreFpuRegisters(void* buf)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set push\n"
        ".set noreorder\n"
        "por       $2, $0, $0\n"
        "ld        $2, 0x0(%0)\n"
        "mtc1      $2, $f0\n"
        "ld        $2, 0x8(%0)\n"
        "mtc1      $2, $f1\n"
        "ld        $2, 0x10(%0)\n"
        "mtc1      $2, $f2\n"
        "ld        $2, 0x18(%0)\n"
        "mtc1      $2, $f3\n"
        "ld        $2, 0x20(%0)\n"
        "mtc1      $2, $f4\n"
        "ld        $2, 0x28(%0)\n"
        "mtc1      $2, $f5\n"
        "ld        $2, 0x30(%0)\n"
        "mtc1      $2, $f6\n"
        "ld        $2, 0x38(%0)\n"
        "mtc1      $2, $f7\n"
        "ld        $2, 0x40(%0)\n"
        "mtc1      $2, $f8\n"
        "ld        $2, 0x48(%0)\n"
        "mtc1      $2, $f9\n"
        "ld        $2, 0x50(%0)\n"
        "mtc1      $2, $f10\n"
        "ld        $2, 0x58(%0)\n"
        "mtc1      $2, $f11\n"
        "ld        $2, 0x60(%0)\n"
        "mtc1      $2, $f12\n"
        "ld        $2, 0x68(%0)\n"
        "mtc1      $2, $f13\n"
        "ld        $2, 0x70(%0)\n"
        "mtc1      $2, $f14\n"
        "ld        $2, 0x78(%0)\n"
        "mtc1      $2, $f15\n"
        "ld        $2, 0x80(%0)\n"
        "mtc1      $2, $f16\n"
        "ld        $2, 0x88(%0)\n"
        "mtc1      $2, $f17\n"
        "ld        $2, 0x90(%0)\n"
        "mtc1      $2, $f18\n"
        "ld        $2, 0x98(%0)\n"
        "mtc1      $2, $f19\n"
        "ld        $2, 0xA0(%0)\n"
        "mtc1      $2, $f20\n"
        "ld        $2, 0xA8(%0)\n"
        "mtc1      $2, $f21\n"
        "ld        $2, 0xB0(%0)\n"
        "mtc1      $2, $f22\n"
        "ld        $2, 0xB8(%0)\n"
        "mtc1      $2, $f23\n"
        "ld        $2, 0xC0(%0)\n"
        "mtc1      $2, $f24\n"
        "ld        $2, 0xC8(%0)\n"
        "mtc1      $2, $f25\n"
        "ld        $2, 0xD0(%0)\n"
        "mtc1      $2, $f26\n"
        "ld        $2, 0xD8(%0)\n"
        "mtc1      $2, $f27\n"
        "ld        $2, 0xE0(%0)\n"
        "mtc1      $2, $f28\n"
        "ld        $2, 0xE8(%0)\n"
        "mtc1      $2, $f29\n"
        "ld        $2, 0xF0(%0)\n"
        "mtc1      $2, $f30\n"
        "ld        $2, 0xF8(%0)\n"
        "mtc1      $2, $f31\n"
        ".set pop\n"
        :
        : "r"(buf)
        : "$2", "memory");
#else
    // The host's handlers run in no interrupt context: saveFpuRegisters saved nothing.
#endif /* EE_INLINE_ASM */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2intc", intc_handleVif1);
#ifdef SKIP_ASM
extern tIntcHandlerTable cPS2GraphicsMan_intcHandlerTable;

/**
 * Handles the VIF1 interrupt: cancels a VIF1 interrupt stall and counts it.
 *
 * Saves the FPU registers (saveFpuRegisters). When VIF1_STAT (0x10003C00) has bit 10 set (stalled on an interrupt) it
 * writes 8 (STC, stall cancel) to VIF1_FBRST (0x10003C10). It counts the interrupt at cPS2GraphicsMan_intcHandlerTable +0x80, restores the
 * FPU registers (restoreFpuRegisters) and re-enables interrupts.
 *
 * @return 1 (handled)
 */
extern "C" int intc_handleVif1(void)
{
    char buf[0x100];
    saveFpuRegisters(buf);
    tIntcHandlerTable* table = &cPS2GraphicsMan_intcHandlerTable;
    if (*(int*)0x10003C00 & 0x400) {
        *(volatile int*)0x10003C10 = 8;
    }
    table->mCounters[0].count++;
    restoreFpuRegisters(buf);
    // PORT: PS2-only: re-enable interrupts (EI).
#if EE_INLINE_ASM
    __asm__ __volatile__("sync.l\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2intc", intc_handleVu1);
#ifdef SKIP_ASM
/**
 * Handles the VU1 interrupt: only saves and restores the FPU registers and re-enables interrupts.
 *
 * @return 1 (handled)
 */
extern "C" int intc_handleVu1(void)
{
    char buf[0x100];
    saveFpuRegisters(buf);
    restoreFpuRegisters(buf);
    // PORT: PS2-only: re-enable interrupts (EI).
#if EE_INLINE_ASM
    __asm__ __volatile__("sync.l\n\tei");
#else
    PlatSyncMemory();
    PlatEnableInterrupts();
#endif /* EE_INLINE_ASM */
    return 1;
}
#endif
