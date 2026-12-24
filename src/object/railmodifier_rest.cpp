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
#include "render/bxps2deferman.h"
#include "render/bxps2tex.h"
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
#include "object/railmodifier.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "render/ps2scratchpad.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "libc.h"
#include "render/bxps2ds.h"
#include "render/bxps2intc.h"
#include "render/graphicsman.h"
#include "render/lightman.h"
#include "sce/eekernel.h"
#include "bx/math3d.h"

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_installRenderHandlers);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_removeRenderHandlers);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_init);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_shutdown__FPv);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_clearCounters);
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
INCLUDE_ASM("object/railmodifier_rest", func_00361F90__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing; cPS2GraphicsMan_DrawFrame calls it on the interrupt handler table (cPS2GraphicsMan_intcHandlerTable) at the end of a frame.
 */
void func_00361F90(void* self)
{
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_addIntcHandler);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_removeIntcHandler);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_addDmacHandler);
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
INCLUDE_ASM("object/railmodifier_rest", tIntcHandlerTable_removeDmacHandler);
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
INCLUDE_ASM("object/railmodifier_rest", saveFpuRegisters);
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
INCLUDE_ASM("object/railmodifier_rest", restoreFpuRegisters);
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
INCLUDE_ASM("object/railmodifier_rest", intc_handleVif1);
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
INCLUDE_ASM("object/railmodifier_rest", intc_handleVu1);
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

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addScissor);
#ifdef SKIP_ASM
struct sGifPacket {
    int qwc;        // 0x0
    ulong* cur;     // 0x4
};

/**
 * Appends SCISSOR_1 and SCISSOR_2 GS register writes (A+D pairs) for the same rectangle to a packet.
 *
 * Both get x .. x + w - 1 and y .. y + height - 1; the packet advances by four 64-bit words and its count by 2.
 *
 * @param pkt  packet being built
 * @param x  left edge
 * @param w  width
 * @param y  top edge
 * @param height  height
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addScissor(sGifPacket* pkt, int x, int w, int y, int height)
{
    ulong scissor = (ulong)x | ((ulong)(x + (w - 1)) << 16) | ((ulong)y << 32) | ((ulong)(y + (height - 1)) << 48);
    pkt->cur[0] = scissor;
    pkt->cur[1] = 0x40;
    pkt->cur[2] = scissor;
    pkt->cur[3] = 65;
    pkt->cur += 4;
    pkt->qwc += 2;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addTexFlush);
#ifdef SKIP_ASM
struct sPair64 {
    int64_t a;
    int64_t b;
};

/**
 * Appends a TEXFLUSH GS register write (A+D pair, register 0x3F, data 0) to a packet and counts it.
 */
extern "C" void gsPacket_addTexFlush(void* self)
{
    sPair64*& cur = *(sPair64**)((char*)self + 0x4);
    cur->a = 0;
    cur->b = 0x3F;
    cur = cur + 1;
    *(int*)((char*)self + 0x0) += 1;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addAlpha);
#ifdef SKIP_ASM
/**
 * Appends an ALPHA blend register write (A+D pair) for a blend mode to a packet.
 *
 * Context 1 selects ALPHA_2 (0x43), anything else ALPHA_1 (0x42). Each mode has a fixed register value; modes 11-14 put
 * fix in the FIX field and mode 2 uses FIX 0x80.
 *
 * Quirk: modes 15 and 18-20 (and any value not listed) leave the data word as it was, but the entry is still added and
 * counted.
 *
 * @param pkt  packet being built
 * @param mode  blend mode
 * @param fix  fixed alpha for modes 11-14
 * @param ctx  GS context (0 or 1)
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: 64-bit GS register writes (ulong).
// Emits one GS ALPHA register write (0x42 for context 1, 0x43 for context 2) for the given blend mode.
extern "C" void gsPacket_addAlpha(sGifPacket* pkt, int mode, int fix, int ctx)
{
    switch (ctx) {
    case 0:
        pkt->cur[1] = 66;
        break;
    case 1:
        pkt->cur[1] = 67;
        break;
    default:
        pkt->cur[1] = 66;
        break;
    }
    switch (mode) {
    case 0: pkt->cur[0] = 170; break;
    case 1: pkt->cur[0] = 42; break;
    case 5: pkt->cur[0] = 68; break;
    case 6: pkt->cur[0] = 70; break;
    case 7: pkt->cur[0] = 72; break;
    case 8: pkt->cur[0] = 129; break;
    case 9: pkt->cur[0] = 66; break;
    case 4: pkt->cur[0] = 137; break;
    case 3: pkt->cur[0] = 106; break;
    case 11: pkt->cur[0] = ((ulong)fix << 32) | 0x64; break;
    case 12: pkt->cur[0] = ((ulong)fix << 32) | 0x68; break;
    case 13:
    case 14: pkt->cur[0] = ((ulong)fix << 32) | 0x88; break;
    case 2: pkt->cur[0] = ((ulong)0x80 << 32) | 0x68; break;
    case 16: pkt->cur[0] = 152; break;
    case 17: pkt->cur[0] = 88; break;
    case 10:
    case 21: pkt->cur[0] = 73; break;
    case 15:
    case 18:
    case 19:
    case 20:
        break;
    }
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addClamp);
#ifdef SKIP_ASM
/**
 * Appends a CLAMP register write (A+D pair) for a texture wrap mode to a packet.
 *
 * Context 1 selects CLAMP_2 (9), anything else CLAMP_1 (8). Mode 3 clamps both axes (5), mode 1 clamps T only (4), mode
 * 2 clamps S only (1), anything else repeats both (0).
 *
 * @param pkt  packet being built
 * @param mode  wrap mode
 * @param ctx  GS context (0 or 1)
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addClamp(sGifPacket* pkt, int mode, int ctx)
{
    ulong reg;
    switch (ctx) {
    case 0:
        reg = 8;
        break;
    case 1:
        reg = 9;
        break;
    default:
        reg = 8;
        break;
    }
    switch (mode) {
    case 3:
        pkt->cur[0] = 5;
        break;
    case 1:
        pkt->cur[0] = 4;
        break;
    case 2:
        pkt->cur[0] = 1;
        break;
    default:
        pkt->cur[0] = 0;
        break;
    }
    pkt->cur[1] = reg;
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addZBuf);
#ifdef SKIP_ASM
/**
 * Appends a ZBUF register write (A+D pair) to a packet.
 *
 * Context 1 selects ZBUF_2 (0x4F), anything else ZBUF_1 (0x4E). The value holds zbp, the Z format (psm - 0x30) at bit
 * 24 and ZMSK (bit 32) when zmsk is 1.
 *
 * @param pkt  packet being built
 * @param zbp  Z buffer base pointer
 * @param psm  Z pixel format (0x30-0x3A)
 * @param zmsk  1 to mask Z writes
 * @param ctx  GS context (0 or 1)
 */
// PORT: 64-bit GS register writes (ulong).
extern "C" void gsPacket_addZBuf(sGifPacket* pkt, unsigned int zbp, unsigned int psm, int zmsk, int ctx)
{
    ulong reg;
    switch (ctx) {
    case 0:
        reg = 78;
        break;
    case 1:
        reg = 79;
        break;
    default:
        reg = 78;
        break;
    }
    pkt->cur[0] = (ulong)zbp | ((ulong)(psm - 0x30) << 24) | ((zmsk == 1) ? ((ulong)1 << 32) : 0);
    pkt->cur[1] = reg;
    pkt->cur += 2;
    pkt->qwc++;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_addTest);
#ifdef SKIP_ASM
struct sRmGsPacket {
    int count;      // 0x0
    ulong* ptr;     // 0x4
};

/**
 * Appends a TEST register write (A+D pair) for an alpha and depth test to a packet.
 *
 * Context 1 selects TEST_2 (0x48), anything else TEST_1 (0x47). Alpha test is on with ATST ALWAYS for atest 0/1 (and
 * unknown values), LESS for 2 and GREATER for 3, reference aref, AFAIL 1 (keep frame buffer only); depth test is on
 * with ZTST GEQUAL for ztest 1, GREATER for 0 and ALWAYS otherwise.
 *
 * @param pkt  packet being built
 * @param ztest  depth test mode
 * @param atest  alpha test mode
 * @param aref  alpha reference
 * @param ctx  GS context (0 or 1)
 */
extern "C" void gsPacket_addTest(sRmGsPacket* pkt, int ztest, int atest, unsigned int aref, int ctx)
{
    ulong reg;
    int atst;
    int ztst;

    switch (ctx) {
    case 0:
        reg = 71;
        break;
    case 1:
        reg = 72;
        break;
    default:
        reg = 71;
        break;
    }

    switch (atest) {
    case 0:
    case 1:
        atst = 1;
        break;
    case 2:
        atst = 2;
        break;
    case 3:
        atst = 6;
        break;
    default:
        atst = 1;
        break;
    }

    ztst = 1;
    switch (ztest) {
    case 1:
        ztst = 2;
        break;
    case 0:
        ztst = 3;
        break;
    case 2:
        break;
    }

    pkt->ptr[0] = (ulong)1 | ((ulong)atst << 1) | ((ulong)aref << 4) | ((ulong)1 << 12)
                | ((ulong)0 << 14) | ((ulong)0 << 15) | ((ulong)1 << 16) | ((ulong)ztst << 17);
    pkt->ptr[1] = reg;
    pkt->ptr += 2;
    pkt->count++;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", gsPacket_writeHeader);
#ifdef SKIP_ASM
struct sRmPkt27A8 {
    int count;      // 0x0
    ulong* cur;     // 0x4
    ulong* base;    // 0x8
};

/**
 * Writes the DMA/VIF/GIF header in front of a block of count A+D register writes; does nothing when count is 0.
 *
 * The header is six 64-bit words: a DMA tag for count + 2 quadwords, a VIF NOP, a VIF DIRECT of count + 1 quadwords
 * (mode 2: an UNPACK V4-32 to VU1 address 0x3F2 instead) and a GIF tag (NLOOP count, EOP, one A+D register). Mode 0
 * builds it at gsPacket_headerBuffer with a RET tag and appends a CALL to gsPacket_headerBuffer at *pp; modes 1 and 2 write it at the packet
 * base with a CNT tag after handing the packet's current end back through *pp.
 *
 * @param pp  the caller's DMA chain cursor
 * @param mode  0, 1 or 2 as above
 */
// PORT: 64-bit DMA/VIF/GIF tag writes (ulong) and addresses held in int.
extern "C" void gsPacket_writeHeader(sRmPkt27A8* self, ulong** pp, int mode)
{
    if (self->count == 0) {
        return;
    }
    switch (mode) {
    case 0:
        self->cur = gsPacket_headerBuffer;
        self->cur[0] = (self->count + 2) | 0x60000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)((self->count + 1) | 0x50000000) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        (*pp)[0] = ((ulong)(unsigned int)gsPacket_headerBuffer << 32) | 0x50000000;
        (*pp)[1] = 0;
        *pp += 2;
        break;
    case 1:
        *pp = self->cur;
        self->cur = self->base;
        self->cur[0] = (self->count + 2) | 0x10000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)((self->count + 1) | 0x50000000) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        break;
    case 2:
        *pp = self->cur;
        self->cur = self->base;
        self->cur[0] = (self->count + 2) | 0x10000000;
        self->cur[1] = 0;
        self->cur[2] = 0;
        self->cur[3] = (ulong)(unsigned int)(((self->count + 1) << 16) | 0x6C0003F2) << 32;
        self->cur[4] = (ulong)(self->count | 0x8000) | ((ulong)1 << 60);
        self->cur[5] = 0xE;
        self->cur += 6;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", tDeferBucket_appendPacket);
#ifdef SKIP_ASM
/**
 * Appends a DMA packet to a draw bucket's chain.
 *
 * The first packet becomes the head (+0xC); later ones are linked by turning the previous tail's tag (through the
 * uncached-accelerated mirror, | 0x30000000) into a NEXT tag to the new packet. The tail (+0x10) becomes tail.
 *
 * @param packet  start of the packet
 * @param tail  address of its closing tag
 */
// PORT: 64-bit DMA tag writes (ulong) and addresses held in int.
void tDeferBucket::appendPacket(int packet, int tail)
{
    if (mPacket != 0) {
        ulong* tag = (ulong*)(mTail | 0x30000000);
        tag[0] = ((ulong)packet << 32) | 0x20000000;
        tag[1] = 0;
        mTail = tail;
    } else {
        mPacket = packet;
        mTail = tail;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_buildPresetStates);
#ifdef SKIP_ASM
extern "C" void cPS2DeferManager_resetFrame(cPS2DeferManager* self);





extern sDrawState sDrawState_s_defaultDrawState_29B8 __asm__("sDrawState_s_defaultDrawState");

static inline void set0_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[0] = (ctx->m_pCurrentDrawState->m_bitGroups[0] & ~mask) | ((v << shift) & mask);
}

static inline void set1_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[1] = (ctx->m_pCurrentDrawState->m_bitGroups[1] & ~mask) | ((v << shift) & mask);
}

static inline void set2_29B8(cPS2GraphicsMan* ctx, unsigned int mask, int shift, unsigned int v)
{
    ctx->m_pCurrentDrawState->m_bitGroups[2] = (ctx->m_pCurrentDrawState->m_bitGroups[2] & ~mask) | ((v << shift) & mask);
}

static inline cDrawStateList* save_29B8(cPS2DeferManager* self, cPS2GraphicsMan* ctx)
{
    sDrawState* src = ctx->m_pCurrentDrawState;
    cDrawStateList* d = &((&self->mDrawStates[0]))[self->mUsedDrawStates++];
    (*(&d->mDrawState)) = *src;
    return d;
}

/**
 * Builds the defer manager's three preset draw states.
 *
 * Clears the static base (+0x57484) and resets the manager (cPS2DeferManager_resetFrame). Starting from sDrawState_s_defaultDrawState
 * in the current draw-state slot of cGraphicsMan_TheGraphicsMan, it edits the state bit fields three times and saves
 * each copy into the draw-state array (+0x51484, count +0x51480): the presets at +0x57488, +0x5748C and +0x57490
 * (mpPresetStates). The base is then set to the count so later resets keep them.
 */
void cPS2DeferManager::buildPresetStates()
{
    mNumStaticStates = 0;
    resetFrame();
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    *ctx->m_pCurrentDrawState = sDrawState_s_defaultDrawState_29B8;
    set1_29B8(ctx, 0x3, 0, 0);
    set2_29B8(ctx, 0x1FFFFC00, 10, 0);
    set1_29B8(ctx, 0x1800000, 23, 1);
    set1_29B8(ctx, 0x300000, 20, 0);
    set1_29B8(ctx, 0xFF000, 12, 20);
    set0_29B8(ctx, 0x30, 4, 3);
    set0_29B8(ctx, 0x3C0, 6, 3);
    set1_29B8(ctx, 0x7C, 2, 1);
    set1_29B8(ctx, 0xF80, 7, 17);
    mpPresetStates[0] = (cDrawStateList*)save_29B8((this), ctx);
    set1_29B8(ctx, 0xF80, 7, 2);
    mpPresetStates[1] = (cDrawStateList*)save_29B8((this), ctx);
    set1_29B8(ctx, 0x7C, 2, 5);
    set1_29B8(ctx, 0xF80, 7, 3);
    set1_29B8(ctx, 0x3, 0, 1);
    set2_29B8(ctx, 0x1FFFFC00, 10, 0);
    set1_29B8(ctx, 0x1800000, 23, 1);
    set1_29B8(ctx, 0x300000, 20, 3);
    set1_29B8(ctx, 0xFF000, 12, 92);
    mpPresetStates[2] = (cDrawStateList*)save_29B8((this), ctx);
    mNumStaticStates = mUsedDrawStates;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_resetFrame);
#ifdef SKIP_ASM
extern "C" void InvalidDCache(void* begin, void* end);
extern "C" void scratchpad_storeSpareArea(void* base, int size, int mode);
extern "C" void MEM_fill(void* dst, int c, int n);

struct sRail20_2CC8 {
    int v[5];
};

extern sRail20_2CC8 sDrawState_s_defaultDrawState;

/**
 * Resets the defer manager for a new frame.
 *
 * Zeroes the record count (+0x0) and the bucket count (+0x57494), drops the draw states saved after the presets
 * (+0x51480 = +0x57484), clears the two 0x400-byte hash tables at +0x674A0 and +0x678A0 by DMA from the zero-filled
 * scratchpad (cPS2ScratchPad::freeSpace), zeroes the sort-item count (+0x67CA4) and the scissor count (+0x6AED0), sets
 * the current draw state (+0x69CA8) to sDrawState_s_defaultDrawState, and the current matrix (+0x69CC0) and scissor
 * (+0x69CC4) to
 * -1 with no cached matrices (+0x69CC8).
 */
void cPS2DeferManager::resetFrame()
{
    mNumSubmitDMA = 0;
    mUsedStates = 0;
    mUsedDrawStates = mNumStaticStates;
    char* stateHashTable = (char*)&mStateHash[0];
    InvalidDCache(stateHashTable, ((char*)this) + 0x6789F);
    char* nodeHashTable = (char*)&mBucketHash[0];
    InvalidDCache(nodeHashTable, ((char*)this) + 0x67C9F);
    MEM_fill(cPS2ScratchPad::freeSpace, 0, 0x400);
    scratchpad_storeSpareArea(stateHashTable, 0x400, 2);
    scratchpad_storeSpareArea(nodeHashTable, 0x400, 2);
    mNumSortItems = 0;
    sRail20_2CC8* currentState = (sRail20_2CC8*)(&mCurrentState);
    *currentState = sDrawState_s_defaultDrawState;
    mIndexPort = 0;
    mActiveViewIndex = -1;
    mIndexView = 0;
    mActivePortIndex = -1;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_bucketRecords);
#ifdef SKIP_ASM
extern "C" void* cPS2ScratchPad_claimAndLoadBuffer(void* ring, void* src, int size, int flags);


// A bucket: one (state, textures, matrix) combination with its DMA chain (0x20; REF structs/render.md "Bucket").
struct sRmNode_2DE8 {
    unsigned int* state;    // 0x0
    int key;                // 0x4  textures (short[2])
    int mtxIndex;           // 0x8
    int packet;             // 0xC  first packet start (CALL target)
    int tail;               // 0x10 last packet end
    int linked;             // 0x14 chained flag
    sRmNode_2DE8* link;     // 0x18 next in chain
    sRmNode_2DE8* next;     // 0x1C hash next
};

struct sRmSortItem_2DE8 {
    unsigned int key;
    sRmNode_2DE8* node;
};

struct sRmBatch_2DE8 {
    int count;                          // 0x0
    char pad_0x4[0x7C];
    tDeferSubmit entries[0xA29];       // 0x80
    char pad_0x51500[0x57494 - 0x51500];
    int nNodes;                         // 0x57494
    sRmNode_2DE8 nodes[0x800];          // 0x57498
    sRmNode_2DE8* stateHash[0x100];     // 0x67498 (unused here)
    char pad_0x67898[0x678A0 - 0x67898];
    sRmNode_2DE8* nodeHash[0x100];      // 0x678A0
    sRmNode_2DE8* last;                 // 0x67CA0
    int nItems;                         // 0x67CA4
    sRmSortItem_2DE8 items[1];          // 0x67CA8
};

// REF n2-render-layer.md: InternState, FindBucket, AppendPacket (0x362978).
extern "C" unsigned int* cPS2DeferManager_Find(sRmBatch_2DE8* self, tDeferSubmit* e, int hash);
extern "C" sRmNode_2DE8* cPS2DeferManager_Find1(sRmBatch_2DE8* self, unsigned int* state, int key, int hash, int mtxIndex);

union sRmTexKey_2DE8 {
    int i;
    struct { short u; short v; } s;
    void set(short u_, short v_) { s.u = u_; s.v = v_; }
};

static inline int hashPart_2DE8(int x, int s)
{
    return (((x >> s) << 5) + x) >> s;
}

static inline int hash8_2DE8(int x)
{
    return (hashPart_2DE8(x, 0) ^ hashPart_2DE8(x, 8) ^ hashPart_2DE8(x, 16) ^ hashPart_2DE8(x, 24)) & 0xFF;
}

static inline int nodeHash_2DE8(unsigned int* state, int key)
{
    int lo = (short)key;
    int hi = key >> 16;
    return hash8_2DE8((int)state ^ (lo | ((hi + 2) << 16)));
}

static inline sRmNode_2DE8* newNode_2DE8(sRmBatch_2DE8* self, unsigned int* state, int key, int mtxIndex)
{
    sRmNode_2DE8* n = &self->nodes[self->nNodes++];
    n->state = state;
    n->key = key;
    n->mtxIndex = mtxIndex;
    n->packet = 0;
    n->linked = 0;
    n->link = 0;
    return n;
}

static inline unsigned int* findState_2DE8(sRmBatch_2DE8* self, tDeferSubmit* e)
{
    int x = e->mDrawState.m_bitGroups[0] ^ e->mDrawState.m_bitGroups[1] ^ e->mDrawState.m_bitGroups[2] ^ e->mDrawState.m_bitGroups[3];
    return cPS2DeferManager_Find(self, e, hash8_2DE8(x));
}

static inline void addEntry_2DE8(sRmBatch_2DE8* self, tDeferSubmit* e, unsigned int* state, int key)
{
    sRmNode_2DE8* node;
    if (e->mContinuation != 0)
        node = 0;
    else
        node = cPS2DeferManager_Find1(self, state, key, nodeHash_2DE8(state, key), e->mViewIndex);
    if (node == 0) {
        sRmNode_2DE8* n = newNode_2DE8(self, state, key, e->mViewIndex);
        node = n;
        if (e->mContinuation != 0 && self->last != 0) {
            node->linked = 1;
        } else {
            unsigned int sortKey = sDrawState_makeSortKey(state, key);
            int h = nodeHash_2DE8(state, key);
            n->next = self->nodeHash[h];
            self->nodeHash[h] = n;
            self->items[self->nItems].key = sortKey;
            self->items[self->nItems++].node = n;
        }
    }
    ((tDeferBucket*)node)->appendPacket(e->mPacket, e->mTail);
    if (e->mContinuation != 0) {
        sRmNode_2DE8* prev = self->last;
        if (prev != 0) {
            prev->link = node;
            prev->linked = 1;
        }
    }
    self->last = node;
}

/**
 * Files the frame's deferred draw records into buckets by draw state, textures and matrix.
 *
 * Streams the 0x80-byte records (+0x80, count +0x0) through the scratchpad ring SPRMan in chunks. For each it finds
 * the shared state (cPS2DeferManager_Find) and, unless it continues the previous record, the bucket with the same state,
 * texture pair and matrix index (cPS2DeferManager_Find1). A new bucket is added to the hash and gets a sort item with the key
 * from sDrawState_makeSortKey; continuation records are chained to the previous bucket. The record's packet is appended to the
 * bucket with tDeferBucket_appendPacket.
 *
 * @param vself  the defer manager
 */
// PORT: (int) of a pointer for hashing.
void cPS2DeferManager::bucketRecords()
{
    sRmBatch_2DE8* self = (sRmBatch_2DE8*)this;
    self->last = 0;
    SyncDCache(self->entries, (char*)&self->entries[self->count] - 1);
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    int bytes = *(int*)((char*)ring + 0x10) << 4;
    int chunk = bytes / sizeof(tDeferSubmit);
    int nChunks = self->count / chunk;
    int chunkBytes = chunk * sizeof(tDeferSubmit);
    tDeferSubmit* buf = (tDeferSubmit*)cPS2ScratchPad_claimAndLoadBuffer(ring, self->entries, chunkBytes, 4);
    for (int i = 0; i < nChunks; i++) {
        tDeferSubmit* next = (tDeferSubmit*)cPS2ScratchPad_claimAndLoadBuffer(ring, &self->entries[(i + 1) * chunk], chunkBytes, 4);
        for (int j = 0; j < chunk; j++) {
            tDeferSubmit* drawRecord = &buf[j];
            unsigned int* state = findState_2DE8(self, drawRecord);
            sRmTexKey_2DE8 key;
            key.set(drawRecord->mDrawState.m_textureState.m_texid[0], drawRecord->mDrawState.m_textureState.m_texid[1]);
            addEntry_2DE8(self, drawRecord, state, key.i);
        }
        buf = next;
        ring->advanceBuffer();
        dma_waitToScratchpadIdle();
    }
    dma_waitToScratchpadIdle();
    for (int j = 0; j < self->count - chunk * nChunks; j++) {
        tDeferSubmit* drawRecord = &buf[j];
        unsigned int* state = findState_2DE8(self, drawRecord);
        sRmTexKey_2DE8 key;
        key.set(drawRecord->mDrawState.m_textureState.m_texid[0], drawRecord->mDrawState.m_textureState.m_texid[1]);
        addEntry_2DE8(self, drawRecord, state, key.i);
    }
    ring->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_buildDmaChains);
#ifdef SKIP_ASM
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");
extern "C" void cPS2DeferManager_writeDefaultState(cPS2DeferManager* self, ulong** pp);
extern "C" void cPS2DeferManager_sortItems(cPS2DeferManager* self);
extern "C" void cPS2DeferManager_writeStateChange(void* self, unsigned int* state, int layer, ulong** pp);


struct sRmSortItem_3490 {
    unsigned int key;
    tDeferBucket* node;
};

struct sRmBatch_3490 {
    char pad_0x0[0x67CA4];
    int nItems;                         // 0x67CA4
    sRmSortItem_3490 items[0x400];      // 0x67CA8
    sRail20_2CC8 state;                 // 0x69CA8
    char pad_0x69CBC[0x69CC4 - 0x69CBC];
    int lastTex;                        // 0x69CC4
};

struct sRmTexUse_3490 {
    int first;
    int count;
};

struct sRmPassTypes_3490 {
    int v[2];
};

extern sRmTexUse_3490 cPS2DeferManager_textureUseTable_3490[] __asm__("cPS2DeferManager_textureUseTable");

static inline void resetState_3490(sRail20_2CC8* d)
{
    *d = sDrawState_s_defaultDrawState;
}

/**
 * Builds the frame's DMA chains from the deferred draw records.
 *
 * Buckets the records (cPS2DeferManager_bucketRecords), writes the default state (cPS2DeferManager_writeDefaultState), sorts the buckets (cPS2DeferManager_sortItems),
 * resets the texture use table (resetTextureUseTable) and prepares the texture manager (cGraphicsMan_TheGraphicsMan +0x18F4:
 * cTextureMan_resetBoundTextures and vramHeap_moveLinksToScratchpad on +0x1F60). It records each texture's last use
 * and use count in cPS2DeferManager::textureUseTable, then splits the sorted list into three passes at the pass types
 * in cPS2DeferManager::passSplitTypes (state word 2 bits 5-9). For every bucket it
 * writes the state change (cPS2DeferManager_writeStateChange) when the state differs, the texture setup (cTextureMan_ensureContextTextures) and a CALL to the
 * bucket's chain, whose tail becomes a RET. After a type-6 pass it runs cPS2GraphicsMan_queueDepthFogPass per entry and resets the state;
 * after a type-9 pass it ends both chains with END tags, reports their positions in out1/out2 and runs
 * cPS2GraphicsMan_queueLightGlowPass/cPS2GraphicsMan_queueScreenTintPass per entry. Finally it ends both chains, stores the main chain's end in *pktAddr and
 * closes the texture manager (vramHeap_moveLinksFromScratchpad).
 *
 * Likely bug: the copy of cPS2DeferManager::passSplitTypes holds two pass types, so the third pass switches on an
 * unwritten stack word.
 *
 * @param pktAddr  main chain cursor (in: start, out: end)
 * @param out1  receives the main chain position after the type-9 pass
 * @param path  second chain cursor
 * @param out2  receives the second chain position after the type-9 pass
 */
// PORT: DMA tags written as 64-bit words through uncached (| 0x30000000 / | 0x20000000) addresses held in int.
extern "C" void cPS2DeferManager_buildDmaChains(sRmBatch_3490* self, int* pktAddr, int* out1, int* path, int* out2)
{
    sRmPassTypes_3490 split;
    int bounds[3];
    ulong* pkt;
    ((cPS2DeferManager*)self)->bucketRecords();
    *out1 = 0;
    *out2 = 0;
    pkt = (ulong*)(*pktAddr | 0x30000000);
    resetState_3490(&self->state);
    ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
    ((cPS2DeferManager*)self)->sortItems();
    resetTextureUseTable();
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    int saved = *(int*)ring;
    ring->setLayout(5);
    cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
    cTextureMan* obj = gs->mTexMan;
    obj->resetBoundTextures();
    vramHeap_moveLinksToScratchpad(obj->mMainHeap);
    if (self->nItems != 0) {
        int idx = 0;
        int pass;
        for (int i = 0; i < self->nItems; i++) {
            for (tDeferBucket* n = self->items[i].node; n != 0; n = n->mpLink) {
                short primaryTex = ((short*)&n->mTexKey)[0];
                if (primaryTex >= 0) {
                    cPS2DeferManager_textureUseTable_3490[primaryTex].first = idx;
                    cPS2DeferManager_textureUseTable_3490[primaryTex].count++;
                }
                short secondaryTex = ((short*)&n->mTexKey)[1];
                if (secondaryTex >= 0) {
                    cPS2DeferManager_textureUseTable_3490[secondaryTex].first = idx;
                    cPS2DeferManager_textureUseTable_3490[secondaryTex].count++;
                }
                idx++;
            }
        }
        split = *(const sRmPassTypes_3490*)cPS2DeferManager::passSplitTypes;
        for (int j = 0; j < 2; j++) {
            int lo = (j == 0) ? 0 : bounds[j - 1];
            int hi = self->nItems;
            bounds[j] = 0;
            while (hi - lo >= 2) {
                int mid = (lo + hi) >> 1;
                bounds[j] = mid;
                if ((int)((self->items[mid].node->mpState->mDrawState.m_bitGroups[2] & 0x3E0) >> 5) >= split.v[j])
                    hi = mid;
                else
                    lo = mid;
            }
            bounds[j] = hi;
        }
        bounds[2] = self->nItems;
        self->lastTex = -1;
        unsigned int* prev = 0;
        idx = 0;
        for (pass = 0; pass < 3; pass++) {
            int start = (pass == 0) ? 0 : bounds[pass - 1];
            int end = bounds[pass];
            for (int i = start; i < end; i++) {
                tDeferBucket* n = self->items[i].node;
                if (n != 0) {
                    do {
                        unsigned int* st = ((unsigned int*)n->mpState);
                        if (st != prev) {
                            cPS2DeferManager_writeStateChange(self, st, n->mViewIndex, &pkt);
                            prev = st;
                        }
                        int key = n->mTexKey;
                        obj->ensureContextTextures(((short*)&key)[0], ((short*)&key)[1], idx++, &pkt, (void**)path);
                        if (n->mPacket != 0) {
                            pkt[0] = ((ulong)(unsigned int)n->mPacket << 32) | 0x50000000;
                            pkt[1] = 0;
                            pkt += 2;
                            ulong* tailTag = (ulong*)(n->mTail | 0x30000000);
                            tailTag[0] = 0x60000000;
                            tailTag[1] = 0;
                        }
                        n = n->mpLink;
                    } while (n != 0);
                }
            }
            switch (split.v[pass]) {
            case 6: {
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueDepthFogPass(k, &pkt, path);
                self->lastTex = -1;
                prev = 0;
                resetState_3490(&self->state);
                ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
                int* tc = (int*)(&obj->mBoundTex[0]);
                for (int k = 0; k < 2; k++)
                    tc[k] = -1;
                obj->mCLUTTex = -1;
                break;
            }
            case 9: {
                pkt[0] = 0x70000000;
                pkt[1] = 0;
                pkt += 2;
                ulong* pathTag = (ulong*)(*path | 0x20000000);
                pathTag[0] = 0x70000000;
                pathTag[1] = 0;
                *path += 0x10;
                *out1 = (int)pkt & 0x0FFFFFFF;
                *out2 = *path;
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueLightGlowPass(k, &pkt, path);
                for (int k = 0; k < gs->mNumViews; k++)
                    gs->queueScreenTintPass(k, &pkt, path);
                self->lastTex = -1;
                prev = 0;
                resetState_3490(&self->state);
                ((cPS2DeferManager*)self)->writeDefaultState(&pkt);
                int* tc = (int*)(&obj->mBoundTex[0]);
                for (int k = 0; k < 2; k++)
                    tc[k] = -1;
                obj->mCLUTTex = -1;
                break;
            }
            }
        }
    }
    if (*out1 == 0) {
        pkt[0] = 0x70000000;
        pkt[1] = 0;
        pkt += 2;
        *out1 = (int)pkt & 0x0FFFFFFF;
    }
    if (*out2 == 0) {
        ulong* pathTag = (ulong*)(*path | 0x20000000);
        pathTag[0] = 0x70000000;
        pathTag[1] = 0;
        *path += 0x10;
        *out2 = *path;
    }
    ulong* pathTag = (ulong*)(*path | 0x20000000);
    pathTag[0] = 0x70000000;
    pathTag[1] = 0;
    *path += 0x10;
    pkt[0] = 0x70000000;
    pkt[1] = 0;
    pkt += 2;
    *pktAddr = (int)pkt & 0x0FFFFFFF;
    // PORT: EE `sync` (orders the uncached DMA-tag writes); no C equivalent.
#if EE_INLINE_ASM
    __asm__ __volatile__("sync");
#else
    PlatSyncMemory();
#endif /* EE_INLINE_ASM */
    vramHeap_moveLinksFromScratchpad(obj->mMainHeap);
    ring->setLayout(saved);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_writeStateChange);
#ifdef SKIP_ASM
// FAKEMATCH: `self` is taken as an integer (`__SIZE_TYPE__ selfi`, cast to sRmRend3C20* in the body), so its pseudo is not
// pointer-flagged and sched1's find_base_term cannot tell `self+0x68000` from the stack: the scissor load then stays after
// the packet-header stores, as in retail (integer-typed base steering); plain form 96.29%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void gsPacket_addAlpha(sGifPacket* pkt, int a, int b, int ctx);
extern "C" void cPS2DeferManager_writeVu1ProgramSetup(cPS2DeferManager* self, int a, int b, unsigned int c, ulong** pp);
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");


struct sRmKey3C20 {
    unsigned short a, b, c, d;
};

struct sRmRend3C20 {
    char pad_0x0[0x69CA8];
    sDrawState state;            // 0x69CA8
    unsigned int frame;         // 0x69CBC
    int buf;                    // 0x69CC0
    int scissor;                // 0x69CC4
    char pad_0x69CC8[0x6AED4 - 0x69CC8];
    sRmKey3C20 keys[1];         // 0x6AED4
};

static inline sDrawState* State3C20(sRmRend3C20* self)
{
    return &self->state;
}

static inline unsigned int Mask3C20(unsigned int m, unsigned int w)
{
    return w & m;
}

static inline unsigned int Bits3C20(unsigned int w, unsigned int m)
{
    return w & m;
}

// PORT: 64-bit DMA/GIF tag writes (ulong); self arrives as a pointer-sized integer (__SIZE_TYPE__).
extern "C" void cPS2DeferManager_writeStateChange_impl(__SIZE_TYPE__ selfi, sDrawState* st, int a2, ulong** pp) __asm__("cPS2DeferManager_writeStateChange");
/**
 * Writes the GS register changes needed to go from the defer manager's current draw state (+0x69CA8) to st.
 *
 * Starts with a one-quadword CNT tag. When st's VU1 program type (word 0 bits 6-9) is nonzero it emits the program
 * setup (cPS2DeferManager_writeVu1ProgramSetup): mode 0 when the type changes, mode 1 when only the matrix/layer index changes, mode 2 when the
 * frame word (word 3 bits 0-29) changes. It then collects A+D writes only for fields that differ: SCISSOR from the
 * rectangle table (+0x6AED4) indexed by word 2 bits 0-4, ZBUF for both contexts on the Z-mask bit, TEST for both
 * contexts, CLAMP_1/2 (word 0 bits 2-3 / 4-5) and ALPHA_1/2 (word 1 bits 2-6 / 7-11 with FIX from word 0). It copies st
 * into the current state and closes the block with gsPacket_writeHeader mode 1.
 *
 * @param selfi  the defer manager (passed as an integer)
 * @param st  draw state to switch to
 * @param nodeLayer  the bucket's matrix/layer index
 * @param pp  DMA chain cursor
 */
extern "C" void cPS2DeferManager_writeStateChange_impl(__SIZE_TYPE__ selfi, sDrawState* st, int nodeLayer, ulong** pp)
{
    sRmRend3C20* self = (sRmRend3C20*)selfi;
    sRmPkt27A8 pkt;
    (*pp)[0] = 0x10000001;
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = (ulong)1 << 60;
    *pp += 4;
    int ctx = (st->m_bitGroups[0] & 0x3C0) >> 6;
    if (ctx != 0) {
        unsigned int frameWord = Mask3C20(0x3FFFFFFF, st->m_bitGroups[3]);
        if (((State3C20(self)->m_bitGroups[0] & 0x3C0) >> 6) != ctx) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            cPS2DeferManager_writeVu1ProgramSetup((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 0, frameWord, pp);
        } else if (nodeLayer != self->buf) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            cPS2DeferManager_writeVu1ProgramSetup((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 1, frameWord, pp);
        }
        if (self->frame != frameWord) {
            self->buf = nodeLayer;
            self->frame = frameWord;
            cPS2DeferManager_writeVu1ProgramSetup((cPS2DeferManager*)self, (st->m_bitGroups[0] & 0x3C0) >> 6, 2, frameWord, pp);
        }
    }
    pkt.count = 0;
    pkt.base = *pp;
    pkt.cur = *pp + 6;
    int k = st->m_bitGroups[2] & 0x1F;
    if (k != self->scissor) {
        self->scissor = k;
        if (k >= 0) {
            gsPacket_addScissor((sGifPacket*)&pkt, self->keys[k].a, self->keys[k].c, self->keys[k].b, self->keys[k].d);
        }
    }
    if (((State3C20(self)->m_bitGroups[1] & 0x400000) >> 22) != ((st->m_bitGroups[1] & 0x400000) >> 22)) {
        cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
        gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
                      (st->m_bitGroups[1] & 0x400000) >> 22, 0);
        gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
                      (st->m_bitGroups[1] & 0x400000) >> 22, 1);
    }
    if (Bits3C20(State3C20(self)->m_bitGroups[1], 0x1800000) != Bits3C20(st->m_bitGroups[1], 0x1800000) ||
        Bits3C20(State3C20(self)->m_bitGroups[1], 0x300000) != Bits3C20(st->m_bitGroups[1], 0x300000) ||
        Bits3C20(State3C20(self)->m_bitGroups[1], 0xFF000) != Bits3C20(st->m_bitGroups[1], 0xFF000)) {
        gsPacket_addTest((sRmGsPacket*)&pkt, (st->m_bitGroups[1] & 0x1800000) >> 23, (st->m_bitGroups[1] & 0x300000) >> 20,
                      (st->m_bitGroups[1] & 0xFF000) >> 12, 0);
        gsPacket_addTest((sRmGsPacket*)&pkt, (st->m_bitGroups[1] & 0x1800000) >> 23, (st->m_bitGroups[1] & 0x300000) >> 20,
                      (st->m_bitGroups[1] & 0xFF000) >> 12, 1);
    }
    if ((State3C20(self)->m_bitGroups[0] & 0xC) != (st->m_bitGroups[0] & 0xC)) {
        gsPacket_addClamp((sGifPacket*)&pkt, (st->m_bitGroups[0] & 0xC) >> 2, 0);
    }
    if (((State3C20(self)->m_bitGroups[1] & 0x7C) >> 2) != ((st->m_bitGroups[1] & 0x7C) >> 2) || ((State3C20(self)->m_bitGroups[0] >> 12) & 0xFF) != ((st->m_bitGroups[0] >> 12) & 0xFF)) {
        gsPacket_addAlpha((sGifPacket*)&pkt, (st->m_bitGroups[1] & 0x7C) >> 2, (st->m_bitGroups[0] >> 12) & 0xFF, 0);
    }
    if ((State3C20(self)->m_bitGroups[0] & 0x30) != (st->m_bitGroups[0] & 0x30)) {
        gsPacket_addClamp((sGifPacket*)&pkt, (st->m_bitGroups[0] & 0x30) >> 4, 1);
    }
    if (((State3C20(self)->m_bitGroups[1] & 0xF80) >> 7) != ((st->m_bitGroups[1] & 0xF80) >> 7) || ((State3C20(self)->m_bitGroups[0] >> 20) & 0xFF) != ((st->m_bitGroups[0] >> 20) & 0xFF)) {
        gsPacket_addAlpha((sGifPacket*)&pkt, (st->m_bitGroups[1] & 0xF80) >> 7, (st->m_bitGroups[0] >> 20) & 0xFF, 1);
    }
    self->state = *st;
    gsPacket_writeHeader(&pkt, pp, 1);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_sortItems);
#ifdef SKIP_ASM
extern "C" void* cPS2ScratchPad_claimBuffer(void* ring, unsigned int addr, int size, int flags);

/**
 * Sorts the defer manager's sort items (+0x67CA8, count +0x67CA4) by key with a four-pass 8-bit radix sort.
 *
 * The 4 x 257 histogram lives in the scratchpad ring (cPS2ScratchPad_claimBuffer) and cPS2DeferManager::sortSwapBuffer
 * is the swap buffer; after the fourth pass the sorted items are back in place.
 */
void cPS2DeferManager::sortItems()
{
    cPS2ScratchPad* ring = (cPS2ScratchPad*)SPRMan;
    tDeferSortItem* dst = cPS2DeferManager::sortSwapBuffer;
    int n = mNumSortItems;
    tDeferSortItem* src = ((&mSortItems[0]));
    int (*hist)[257] = (int (*)[257])cPS2ScratchPad_claimBuffer(ring, 0, -1, 0);
    MEM_fill(hist, 0, 4112);
    for (int i = 0; i < n; i++) {
        unsigned int key = src[i].mKey;
        hist[0][(key & 0xFF) + 1]++;
        hist[1][((key >> 8) & 0xFF) + 1]++;
        hist[2][((key >> 16) & 0xFF) + 1]++;
        hist[3][(key >> 24) + 1]++;
    }
    for (int i = 1; i < 256; i++) {
        hist[0][i] += hist[0][i - 1];
        hist[1][i] += hist[1][i - 1];
        hist[2][i] += hist[2][i - 1];
        hist[3][i] += hist[3][i - 1];
    }
    int shift;
    for (shift = 0; shift < 32; shift += 8) {
        int* digitCounts = (int*)hist + ((shift << 5) + (shift >> 3));
        for (int i = 0; i < n; i++) {
            int idx = digitCounts[(src[i].mKey >> shift) & 0xFF]++;
            dst[idx] = src[i];
        }
        tDeferSortItem* sortedBuf = dst;
        dst = src;
        src = sortedBuf;
    }
    ring->advanceBuffer();
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", sDrawState_makeSortKey);
#ifdef SKIP_ASM
/**
 * Builds the sort key for a draw state and texture pair.
 *
 * Packs 31 minus the pass type (word 2 bits 5-9) into bits 26-31, a field chosen by word 1 bits 0-1 (0x3FF, 0x3FE or
 * word 2 bits 10-28) into bits 16-25, a rank of the VU1 program type (word 0 bits 6-9) into bits 13-15 and the texture
 * ids into bits 3-12, then returns the complement so the radix sort orders them high to low.
 *
 * Quirk: the word-2 field is up to 19 bits wide and is not masked, so a value above 0x3FF spills into the pass bits.
 *
 * @param key  texture pair (low and high 16 bits; negative halves are skipped)
 * @return the sort key
 */
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" unsigned int sDrawState_makeSortKey(unsigned int* self, int key)
{
    int layerRank = 31 - ((self[2] & 0x3E0) >> 5);
    int modeRank;
    int sel = self[1] & 3;
    switch (sel) {
    case 0:
        modeRank = 0x3FF;
        break;
    case 1:
        modeRank = 0x3FE;
        break;
    case 2:
        modeRank = (self[2] & 0x1FFFFC00) >> 10;
        break;
    default:
        modeRank = 0;
        break;
    }
    int programRank;
    switch ((self[0] & 0x3C0) >> 6) {
    case 5: programRank = 6; break;
    case 2: programRank = 5; break;
    case 1: programRank = 4; break;
    case 3: programRank = 3; break;
    case 6:
    case 7: programRank = 2; break;
    case 4:
    case 8: programRank = 1; break;
    case 0:
    default: programRank = 0; break;
    }
    int lo = (short)key;
    int hi = key >> 16;
    int texBits = 0;
    if (lo >= 0) {
        texBits = lo;
    }
    if (hi >= 0) {
        texBits |= (hi & 0xF) << 6;
    }
    texBits &= 0x3FF;
    return ~((layerRank << 26) | (modeRank << 16) | (programRank << 13) | (texBits << 3));
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_writeDefaultState);
#ifdef SKIP_ASM
// PORT: bound by asm label so this caller's packet type doesn't conflict with the definition.
extern char* cGraphicsMan_TheGraphicsMan_railmodifier __asm__("cGraphicsMan_TheGraphicsMan");

// A copy of sDrawState (its member names).
struct sRmGsState4360 {
    unsigned int m_bitGroups[4];
    short m_texid[2];
    sRmGsState4360()
    {
        unsigned int i;
        for (i = 0; i < 2; i++) {
            m_texid[i] = -1;
        }
        memset(this, 0, 0x10);
    }
};

struct sRmPkt4360 {
    int count;      // 0x0
    ulong* cur;     // 0x4
    ulong* base;    // 0x8
};

/**
 * Writes the complete default draw state (sDrawState_s_defaultDrawState) to the DMA chain.
 *
 * After a one-quadword CNT tag it emits the VU1 program setup (cPS2DeferManager_writeVu1ProgramSetup mode 0) and CLAMP, ALPHA, ZBUF and TEST
 * for context 1 and then context 2, closing the block with gsPacket_writeHeader mode 1.
 *
 * Likely bug: the context-2 ZBUF and TEST writes take their fields from word 1 one or two bits higher than the
 * context-1 writes and cPS2DeferManager_writeStateChange do.
 *
 * @param pp  DMA chain cursor
 */
// PORT: 64-bit DMA/GIF tag writes (ulong).
void cPS2DeferManager::writeDefaultState(ulong** pp)
{
    cPS2GraphicsMan* gs = (cPS2GraphicsMan*)cGraphicsMan_TheGraphicsMan_railmodifier;
    sRmGsState4360 st;
    sRmPkt4360 pkt;
    st = *(sRmGsState4360*)&sDrawState_s_defaultDrawState;
    (*pp)[0] = 0x10000001;
    (*pp)[1] = 0;
    (*pp)[2] = 0;
    (*pp)[3] = (ulong)1 << 60;
    *pp += 4;
    writeVu1ProgramSetup((st.m_bitGroups[0] & 0x3C0) >> 6, 0, st.m_bitGroups[3] & 0x3FFFFFFF, pp);
    pkt.count = 0;
    pkt.base = *pp;
    pkt.cur = *pp + 6;
    gsPacket_addClamp((sGifPacket*)&pkt, (st.m_bitGroups[0] & 0xC) >> 2, 0);
    gsPacket_addAlpha((sGifPacket*)&pkt, (st.m_bitGroups[1] & 0x7C) >> 2, (st.m_bitGroups[0] >> 12) & 0xFF, 0);
    gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
            (st.m_bitGroups[1] >> 22) & 1, 0);
    gsPacket_addTest((sRmGsPacket*)&pkt, (st.m_bitGroups[1] >> 23) & 3, (st.m_bitGroups[1] >> 20) & 3,
            (st.m_bitGroups[1] & 0xFF000) >> 12, 0);
    gsPacket_addClamp((sGifPacket*)&pkt, (st.m_bitGroups[0] & 0x30) >> 4, 1);
    gsPacket_addAlpha((sGifPacket*)&pkt, (st.m_bitGroups[1] & 0xF80) >> 7, (st.m_bitGroups[0] >> 20) & 0xFF, 1);
    gsPacket_addZBuf((sGifPacket*)&pkt, (unsigned int)gs->mCurrentZBufferPage, (unsigned int)gs->mCurrentZBFormat,
            (st.m_bitGroups[1] >> 23) & 1, 1);
    gsPacket_addTest((sRmGsPacket*)&pkt, (st.m_bitGroups[1] >> 25) & 3, (st.m_bitGroups[1] >> 22) & 3,
            (st.m_bitGroups[1] & 0xFF000) >> 12, 1);
    gsPacket_writeHeader((sRmPkt27A8*)(&pkt), pp, 1);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_findOrAddViewState);
#ifdef SKIP_ASM
struct sM44_45B8 {
    float m[16];
    sM44_45B8& operator=(const sM44_45B8& o) { Mat4CopyVolatile(this, &o); return *this; }
} __attribute__((aligned(16)));

struct sV4_45B8 {
    float v[4];
} __attribute__((aligned(16)));

#define MTX_EQ_45B8(a, b) \
    ((a).m[0] == (b).m[0] && (a).m[1] == (b).m[1] && (a).m[2] == (b).m[2] && (a).m[3] == (b).m[3] && \
     (a).m[4] == (b).m[4] && (a).m[5] == (b).m[5] && (a).m[6] == (b).m[6] && (a).m[7] == (b).m[7] && \
     (a).m[8] == (b).m[8] && (a).m[9] == (b).m[9] && (a).m[10] == (b).m[10] && (a).m[11] == (b).m[11] && \
     (a).m[12] == (b).m[12] && (a).m[13] == (b).m[13] && (a).m[14] == (b).m[14] && (a).m[15] == (b).m[15])
#define VEC_EQ_45B8(a, b) \
    ((a).v[0] == (b).v[0] && (a).v[1] == (b).v[1] && (a).v[2] == (b).v[2] && (a).v[3] == (b).v[3])

// One cached transform set (0x180 bytes; tDeferViewState's member names).
struct sRailXf_45B8 {
    sM44_45B8 mWorld;           // 0x000
    sM44_45B8 mView;            // 0x040
    sM44_45B8 mWorldView;       // 0x080
    sV4_45B8 mGuardScale;       // 0x0C0
    sV4_45B8 mGuardOffset;      // 0x0D0
    sM44_45B8 mViewProj;        // 0x0E0 (key)
    sM44_45B8 mWorldClip;       // 0x120 (key)
    sV4_45B8 mScreenScale;      // 0x160 (key)
    sV4_45B8 mScreenOffset;     // 0x170 (key)

    // Each compares one key of a cached entry against this probe; entry first.
    int ViewProjEq(const sM44_45B8& e) const { return MTX_EQ_45B8(e, mViewProj); }
    int WorldClipEq(const sM44_45B8& e) const { return MTX_EQ_45B8(e, mWorldClip); }
    int ScreenScaleEq(const sV4_45B8& e) const { return VEC_EQ_45B8(e, mScreenScale); }
    int ScreenOffsetEq(const sV4_45B8& e) const { return VEC_EQ_45B8(e, mScreenOffset); }
};


/**
 * Finds or adds a 0x180-byte matrix record in the defer manager's matrix cache.
 *
 * Compares in's four keys (the matrices at +0xE0/+0x120 and vectors at +0x160/+0x170) with each cached record
 * (+0x69CD0, count +0x69CC8); on no match appends a copy. The index ends up in the current matrix (+0x69CC0). There is
 * no capacity check.
 *
 * @param in  matrix record to look up
 */
extern "C" void cPS2DeferManager_findOrAddViewState(cPS2DeferManager* self, sRailXf_45B8* in)
{
    int i;
    self->mActiveViewIndex = -1;
    for (i = 0; i < self->mIndexView; i++) {
        if (in->ViewProjEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mViewProj) &&
            in->WorldClipEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mWorldClip) &&
            in->ScreenScaleEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mScreenScale) &&
            in->ScreenOffsetEq(((sRailXf_45B8*)&self->mViewStates[0])[i].mScreenOffset)) {
            self->mActiveViewIndex = i;
            break;
        }
    }
    if (self->mActiveViewIndex < 0) {
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorld = in->mWorld;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mView = in->mView;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorldView = in->mWorldView;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mGuardScale = in->mGuardScale;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mGuardOffset = in->mGuardOffset;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mViewProj = in->mViewProj;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mWorldClip = in->mWorldClip;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mScreenScale = in->mScreenScale;
        ((sRailXf_45B8*)&self->mViewStates[0])[self->mIndexView].mScreenOffset = in->mScreenOffset;
        self->mActiveViewIndex = self->mIndexView;
        self->mIndexView++;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_findOrAddScissor);
#ifdef SKIP_ASM
struct sRailKey4 {
    unsigned short a, b, c, d;
};

struct sRailKeyTable {
    char pad_0x00[0x69CC4];
    int found;                  // 0x69CC4
    char pad_0x69CC8[0x6AED0 - 0x69CC8];
    int count;                  // 0x6AED0
    sRailKey4 keys[1];          // 0x6AED4
};

/**
 * Finds or adds a scissor rectangle (four u16 values) in the defer manager's table and makes it current.
 *
 * Searches the table at +0x6AED4 (count +0x6AED0); on no match appends k. The index is stored at +0x69CC4. There is no
 * capacity check.
 *
 * @param k  rectangle to look up
 */
extern "C" void cPS2DeferManager_findOrAddScissor(sRailKeyTable* self, sRailKey4* k)
{
    int i;
    self->found = -1;
    for (i = 0; i < self->count; i++) {
        if (self->keys[i].a == k->a && self->keys[i].b == k->b &&
            self->keys[i].c == k->c && self->keys[i].d == k->d) {
            self->found = i;
            break;
        }
    }
    if (self->found < 0) {
        self->keys[self->count].a = k->a;
        self->keys[self->count].b = k->b;
        self->keys[self->count].c = k->c;
        self->keys[self->count].d = k->d;
        self->found = self->count;
        self->count++;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_setCurrentState);
#ifdef SKIP_ASM
/**
 * Sets the defer manager's current draw state (+0x69CA8) to a copy of the 20-byte state src.
 *
 * @param src  draw state to copy
 */
void cPS2DeferManager::setCurrentState(const sDrawState* src)
{
    mCurrentState = *src;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cPS2DeferManager_writeVu1ProgramSetup);
#ifdef SKIP_ASM
// VU1 microprogram chains (static .vutext DMA chains) and their constant blocks.
extern char vu1_deferProgramChain1[];
extern char vu1_deferProgramChain2[];
extern char vu1_deferProgramChain6[];
extern char vu1_deferProgramChain3[];
extern char vu1_deferProgramChain4[];
extern char vu1_deferProgramChain5[];
extern int cPS2DeferManager_writeVu1ProgramSetup_initFlag;

// 4x4 matrix whose copies go through VU0.
struct sMtx_4CD0 {
    float m[16];
    sMtx_4CD0() {}
    sMtx_4CD0(const sMtx_4CD0& o) { Mat4CopyVolatile(this, &o); }
    sMtx_4CD0& operator=(const sMtx_4CD0& o) { Mat4CopyVolatile(this, &o); return *this; }
    void set(float a0, float a1, float a2, float a3, float b0, float b1, float b2, float b3,
             float c0, float c1, float c2, float c3, float d0, float d1, float d2, float d3)
    {
        m[0] = a0; m[4] = a1; m[8] = a2; m[12] = a3;
        m[1] = b0; m[5] = b1; m[9] = b2; m[13] = b3;
        m[2] = c0; m[6] = c1; m[10] = c2; m[14] = c3;
        m[3] = d0; m[7] = d1; m[11] = d2; m[15] = d3;
    }
} __attribute__((aligned(16)));

static inline sMtx_4CD0 operator*(const sMtx_4CD0& a, const sMtx_4CD0& b)
{
    sMtx_4CD0 r;
    Mat4MulVolatile(&r, &a, &b);
    return r;
}


// One DMA quadword.
struct sQw_4CD0 {
    int w[4];
} __attribute__((aligned(16)));

// One matrix record of the defer manager (0x180 bytes; REF structs/render.md "MatrixRecord").
struct sMtxRec_4CD0 {
    sMtx_4CD0 world;        // 0x000
    float view[16];         // 0x040
    sQw_4CD0 worldView[4];  // 0x080
    t4Vector guardScale;   // 0x0C0
    t4Vector guardOffset;  // 0x0D0
    float viewProj[16];     // 0x0E0
    sQw_4CD0 worldClip[4];  // 0x120
    t4Vector screenScale;  // 0x160
    t4Vector screenOffset; // 0x170
};


// Bias matrix for the context-2 texture projection (a guarded function-local static in the original).
extern sMtx_4CD0 D_004FFB80_4CD0 __asm__("cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix");

// The packet cursor being written.
struct sPkt_4CD0 {
    ulong* p;
    sPkt_4CD0(ulong* q) : p(q) {}
};

// Copies n quadwords to the packet and advances it.
static inline void putQw_4CD0(ulong*& p, const void* src, int n)
{
    cQuad128* d = (cQuad128*)p;
    cQuad128* e = d + n;
    const cQuad128* s = (const cQuad128*)src;
    while (d != e)
        *d++ = *s++;
    p = (ulong*)d;
}

// DMA CALL tag to a static chain.
#define DMA_CALL_4CD0(addr) (((ulong)(unsigned int)(addr) << 32) | 0x50000000)

/**
 * Writes the VU1 microprogram setup for a draw-state program type to the DMA chain.
 *
 * Uses the current matrix record (+0x69CC0 into the 0x180-byte records at +0x69CD0). Mode 0 writes the program's CALL
 * and its constants, mode 1 only the per-matrix constants, mode 2 only the per-draw CALL to w3 (types 6, 7). Types 1,
 * 2, 3 and 6 unpack record quadwords 8-13; type 1 CALLs vu1_deferProgramChain1, type 2 vu1_deferProgramChain2 (with fixed GS data, two
 * cBezierMan_TheBezierMan buffers and 1/3, 1/5, 1/7 constants), type 3 vu1_deferProgramChain3; type 4 CALLs vu1_deferProgramChain4 with the
 * world-view set (mode 0) or the world-clip set (mode 1); type 5 CALLs vu1_deferProgramChain5 with the screen set; type 6 CALLs
 * vu1_deferProgramChain6 and adds the world matrix times a texture bias matrix built once into cPS2DeferManager_writeVu1ProgramSetup_texBiasMatrix (flag cPS2DeferManager_writeVu1ProgramSetup_initFlag); types
 * 6 and 7 add a CALL to w3 when it is nonzero. Types 0 and 8 write nothing.
 *
 * @param vself  the defer manager
 * @param type  VU1 program type (state word 0 bits 6-9)
 * @param mode  0, 1 or 2 as above
 * @param w3  per-draw chain address (state word 3 bits 0-29)
 * @param pp  DMA chain cursor
 */
// PORT: 64-bit DMA/VIF/GIF words (ulong), 128-bit copies (cQuad128), addresses held in int.
void cPS2DeferManager::writeVu1ProgramSetup(int type, int mode, unsigned int w3, ulong** pp)
{
    cPS2DeferManager* self = this;
    sPkt_4CD0 pk(*pp);
    sMtxRec_4CD0* mtxRec = &((sMtxRec_4CD0*)&self->mViewStates[0])[self->mActiveViewIndex];
    switch (type) {
    case 0:
        break;
    case 1:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain1);
            pk.p[1] = 0;
            pk.p[2] = ((ulong)(int)vu1_deferProgram1Constants << 32) | 0x3000000C;
            pk.p[3] = 0;
            pk.p += 4;
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 2:
        switch (mode) {
        case 0: {
            float k[4];
            int* ki = (int*)k;
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain2);
            pk.p[1] = 0;
            pk.p[2] = 0x1000000D;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C0B000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x0000008000000080;
            pk.p[19] = 0x0000008000000080;
            pk.p[20] = 0x302E400000008000;
            pk.p[21] = 1042;
            pk.p[22] = 0x312E400000008000;
            pk.p[23] = 1042;
            pk.p[0x18] = 0x302EC00000008000;
            pk.p[25] = 1042;
            pk.p[26] = 0x312EC00000008000;
            pk.p[27] = 1042;
            pk.p[0x1C] = 0;
            pk.p[29] = 0x6C2A020000000000;
            cPS2BezierMan* bezierMan = (cPS2BezierMan*)cBezierMan_TheBezierMan;
            pk.p[0x1E] = ((ulong)(int)bezierMan->mPatchCache.mBasis[0] << 32) | 0x30000012;
            pk.p[0x1F] = 0;
            ulong ref2 = ((ulong)(int)bezierMan->mPatchCache.mDBasis[0] << 32) | 0x30000012;
            pk.p += 0x20;
            pk.p[0] = ref2;
            pk.p[1] = 0;
            pk.p += 2;
            pk.p[0] = 0x10000006;
            pk.p[1] = 0;
            k[0] = 1.0f / 3.0f;
            k[1] = 0.2f;
            k[2] = 1.0f / 7.0f;
            k[3] = 0;
            pk.p[2] = 0x0000021200000200;
            pk.p[3] = 0;
            pk.p[4] = (ulong)ki[0] | ((ulong)ki[0] << 32);
            pk.p[5] = (ulong)ki[0] | ((ulong)ki[0] << 32);
            pk.p[6] = 0x0000021600000204;
            pk.p[7] = 0;
            pk.p[8] = (ulong)ki[1] | ((ulong)ki[1] << 32);
            pk.p[9] = (ulong)ki[1] | ((ulong)ki[1] << 32);
            pk.p[10] = 0x0000021C0000020A;
            pk.p[11] = 0;
            pk.p[12] = (ulong)ki[2] | ((ulong)ki[2] << 32);
            pk.p[13] = (ulong)ki[2] | ((ulong)ki[2] << 32);
            pk.p += 14;
            break;
        }
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 3:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain3);
            pk.p[1] = 0;
            pk.p[2] = 0x10000008;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C07000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x000002C20000010C;
            pk.p[19] = 0;
            pk.p += 0x14;
            pk.p[0] = ((ulong)(int)vu1_deferProgram3Constants << 32) | 0x30000007;
            pk.p[1] = 0;
            pk.p += 2;
            break;
        case 1:
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p += 16;
            break;
        case 2:
            break;
        }
        break;
    case 4:
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain4);
            pk.p[1] = 0;
            pk.p[2] = 0x10000008;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C07000000000000;
            pk.p += 6;
            putQw_4CD0(pk.p, mtxRec->worldView, 4);
            t4Vector scaleVec = mtxRec->guardScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->guardOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->view[0];
            projScale.y = mtxRec->view[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 1: {
            pk.p[0] = 0x10000008;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C07000000000000;
            pk.p += 4;
            putQw_4CD0(pk.p, mtxRec->worldClip, 4);
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 2:
            break;
        }
        break;
    case 5:
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain5);
            pk.p[1] = 0;
            pk.p[2] = 0x10000004;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C03000000000000;
            pk.p += 6;
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 1: {
            pk.p[0] = 0x10000004;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C03000000000000;
            pk.p += 4;
            t4Vector scaleVec = mtxRec->screenScale;
            scaleVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &scaleVec, 1);
            t4Vector offsetVec = mtxRec->screenOffset;
            offsetVec.z *= 0.0625f;
            putQw_4CD0(pk.p, &offsetVec, 1);
            t4Vector projScale;
            projScale.x = mtxRec->viewProj[0];
            projScale.y = mtxRec->viewProj[5];
            projScale.z = 0;
            projScale.w = 0;
            putQw_4CD0(pk.p, &projScale, 1);
            break;
        }
        case 2:
            break;
        }
        break;
    case 6:
        if (cPS2DeferManager_writeVu1ProgramSetup_initFlag == 0) {
            D_004FFB80_4CD0.set(0.5f, 0, 0, 0.5f, 0, -0.5f, 0, 0.5f, 0, 0, 0, 1.0f, 0, 0, 0, 1.0f);
            cPS2DeferManager_writeVu1ProgramSetup_initFlag = 1;
        }
        switch (mode) {
        case 0: {
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain6);
            pk.p[1] = 0;
            pk.p[2] = 0x10000007;
            pk.p[3] = 0;
            pk.p[4] = 0;
            pk.p[5] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[8] = ((cQuad128*)mtxRec)[13];
            pk.p[18] = 0x10000005;
            pk.p[19] = 0;
            pk.p[20] = 0;
            pk.p[21] = 0x6C04039200000000;
            pk.p[22] = 0x312E400000008000;
            pk.p[23] = 1042;
            sMtx_4CD0 biasedWorld = mtxRec->world;
            biasedWorld = D_004FFB80_4CD0 * biasedWorld;
            ((cQuad128*)pk.p)[0xC] = *(cQuad128*)&biasedWorld.m[0];
            ((cQuad128*)pk.p)[13] = *(cQuad128*)&biasedWorld.m[4];
            ((cQuad128*)pk.p)[0xE] = *(cQuad128*)&biasedWorld.m[8];
            pk.p += 0x1E;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        case 1: {
            pk.p[0] = 0x10000007;
            pk.p[1] = 0;
            pk.p[2] = 0;
            pk.p[3] = 0x6C06000000000000;
            ((cQuad128*)pk.p)[2] = ((cQuad128*)mtxRec)[8];
            ((cQuad128*)pk.p)[3] = ((cQuad128*)mtxRec)[9];
            ((cQuad128*)pk.p)[4] = ((cQuad128*)mtxRec)[10];
            ((cQuad128*)pk.p)[5] = ((cQuad128*)mtxRec)[11];
            ((cQuad128*)pk.p)[6] = ((cQuad128*)mtxRec)[12];
            ((cQuad128*)pk.p)[7] = ((cQuad128*)mtxRec)[13];
            pk.p[0x10] = 0x10000005;
            pk.p[17] = 0;
            pk.p[18] = 0;
            pk.p[19] = 0x6C04039200000000;
            pk.p[20] = 0x312E400000008000;
            pk.p[21] = 1042;
            sMtx_4CD0 biasedWorld = mtxRec->world;
            biasedWorld = D_004FFB80_4CD0 * biasedWorld;
            ((cQuad128*)pk.p)[11] = *(cQuad128*)&biasedWorld.m[0];
            ((cQuad128*)pk.p)[0xC] = *(cQuad128*)&biasedWorld.m[4];
            ((cQuad128*)pk.p)[13] = *(cQuad128*)&biasedWorld.m[8];
            pk.p += 0x1C;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        case 2:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        break;
    case 7:
        switch (mode) {
        case 0:
            pk.p[0] = DMA_CALL_4CD0(vu1_deferProgramChain6);
            pk.p[1] = 0;
            pk.p += 2;
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        case 1:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        case 2:
            if (w3 != 0) {
                pk.p[0] = DMA_CALL_4CD0(w3);
                pk.p[1] = 0;
                pk.p += 2;
            }
            break;
        }
        break;
    case 8:
        break;
    }
    *pp = pk.p;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_init);
#ifdef SKIP_ASM
// A block node (sRailNode's names, below).
struct sRailLinkE40 {
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

// A size-class head (a node; only its size-list links are used).
struct sRailSlotE40 {
    char pad_0x0[0x14];
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

struct sRailModE40 {
    sRailLinkE40 store[0x124];  // 0x0
    sRailLinkE40* links;        // 0x1FF0
    int heapSize;               // 0x1FF4
    sRailSlotE40 slotsA[17];    // 0x1FF8
    sRailSlotE40 slotsB[17];    // 0x21D4
    // Two more head nodes (names ours, from use): the address list's (0x23B0; its next is the first block,
    // vramHeap_freeUnlockedBlocks / vramHeap_evictCheapestRun walk from it) and the spare-link stack's (0x23CC; its next is the top,
    // vramHeap_popSpareLink pops it).
    char pad_0x23B0[0xC];
    int addrHeadPrev;           // 0x23BC
    int addrHead;               // 0x23C0
    int addrHeadSPrev;          // 0x23C4
    int addrHeadSNext;          // 0x23C8
    char pad_0x23CC[0xC];
    int spareHeadPrev;          // 0x23D8
    int spareHead;              // 0x23DC
    int spareHeadSPrev;         // 0x23E0
    int spareHeadSNext;         // 0x23E4
    void* pool;                 // 0x23E8
};

/**
 * Sets up a texture-memory block allocator with one free block and an empty link pool.
 *
 * Block 0 covers the whole size from the start address (+0x1FF4 = size), links 1-291 form the spare-link stack (head
 * +0x23DC = 1), the 17 size-class heads of both lists are emptied, the address list starts at block 0 (+0x23C0) and
 * block 0 is filed into its size class (vramHeap_fileBlock). pool (+0x23E8) is the owner table freed blocks report to.
 *
 * @param list  the allocator
 * @param startAddr  start address
 * @param heapSize  size
 * @param pool  owner table
 */
extern "C" void vramHeap_init(void* list, int startAddr, int heapSize, void* pool)
{
    sRailModE40* self = (sRailModE40*)list;
    int i;
    self->heapSize = heapSize;
    self->links[0].flags = startAddr;
    self->links[0].size = heapSize;
    self->links[0].prev = -1;
    self->links[0].next = -1;
    self->links[0].owner = -1;
    for (i = 1; i < 291; i++) {
        self->links[i].flags &= ~1;
        self->links[i].next = i + 1;
    }
    self->links[291].next = -1;
    for (i = 0; i < 17; i++) {
        self->slotsA[i].sNext = -1;
        self->slotsA[i].sPrev = -1;
        self->slotsB[i].sNext = -1;
        self->slotsB[i].sPrev = -1;
    }
    self->addrHead = 0;
    self->addrHeadPrev = -1;
    self->addrHeadSPrev = -1;
    self->addrHeadSNext = -1;
    vramHeap_fileBlock(self, 0);
    self->pool = pool;
    self->spareHeadPrev = -1;
    self->spareHeadSPrev = -1;
    self->spareHeadSNext = -1;
    self->spareHead = 1;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_moveLinksToScratchpad);
#ifdef SKIP_ASM
extern "C" int scratchpad_loadSpareArea(void* base, int size, int mode);

/**
 * Moves a block allocator's link array into the scratchpad ring for fast access.
 *
 * Writes the 0x1FF0-byte array back from the data cache (SyncDCache), copies it with scratchpad_loadSpareArea and points the
 * links pointer (+0x1FF0) at the copy. vramHeap_moveLinksFromScratchpad undoes it.
 */
extern "C" void vramHeap_moveLinksToScratchpad(void* self)
{
    SyncDCache(self, (char*)self + 0x1FEF);
    *(int*)((char*)self + 0x1FF0) = scratchpad_loadSpareArea(self, 0x1FF0, 2);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_moveLinksFromScratchpad);
#ifdef SKIP_ASM
/**
 * Moves a block allocator's link array back from the scratchpad ring (InvalidDCache, scratchpad_storeSpareArea) and points the
 * links pointer (+0x1FF0) at it again.
 */
extern "C" void vramHeap_moveLinksFromScratchpad(void* self)
{
    InvalidDCache(self, (char*)self + 0x1FEF);
    scratchpad_storeSpareArea(self, 0x1FF0, 2);
    *(void**)((char*)self + 0x1FF0) = self;
}
#endif

//95.0% - logic verified correct; the target puts the mult result in v1 and
// ours lands in v0. Reordering the locals does not shift the allocation.
//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_popSpareLink);
#ifdef SKIP_ASM
/**
 * Pops a spare link off the allocator's stack (head +0x23DC).
 *
 * @return the link index
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Pop a link index off the free list headed at spareHead.
extern "C" int vramHeap_popSpareLink(sRailModE40* self)
{
    int i = self->spareHead;
    self->spareHead = self->links[i].next;
    return i;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_removeFromAddressList);
#ifdef SKIP_ASM
struct sRailNode {
    int mBlockAddr;
    int mBlockSize;               // 0x04
    int mOwner;                   // 0x08 (name ours) [U] the owning texture's index: vramHeap_allocBlock stores it,
                                  //      vramHeap_freeBlock clears that texture's block fields
    int mPrev;               // 0x0c
    int mNext;               // 0x10
    int mSPrev;              // 0x14
    int mSNext;              // 0x18

    // A list link (mPrev, mNext, mSPrev, mSNext; names ours): a node index, kLinkEnd at the end of a list, or a
    // size-class head, a negative word with kHeadListA or kHeadListB in kHeadListMask and the class in the low bits.
    // [U] vramHeap_fileBlock files used blocks under heads 0x90000000 | class (list A) and free ones under 0xA0000000 |
    // class (list B); vramHeap_removeFromAddressList, vramHeap_fileBlock and vramHeap_unfileBlock resolve a negative link through these bits.
    enum { kLinkEnd = -1, kHeadListMask = 0x70000000, kHeadListA = 0x10000000, kHeadListB = 0x20000000 };
    // The mOwner value vramHeap_freeBlock treats as "no owner texture" (name ours): it clears the owner's block fields
    // for any other value (vramHeap_allocFromBlock gives a split-off block -1 instead).
    enum { kNoOwner = 0x7FFFFFFF };
};

struct sRailNodeMan {
    char pad_0x0[0x1ff0];
    sRailNode* nodes;       // 0x1ff0
    int mHeapSize;          // 0x1ff4 (name ours) [U] vramHeap_init stores the heap size
    sRailNode headsA[17];   // 0x1ff8
    sRailNode headsB[18];   // 0x21d4
    char pad_0x23cc[0x10];
    int freeHead;           // 0x23dc
};

/**
 * Removes a block from the allocator's address list and returns its link to the spare stack (+0x23DC).
 *
 * @param idx  block index
 */
extern "C" void vramHeap_removeFromAddressList(sRailNodeMan* self, int idx)
{
    sRailNode* node = &self->nodes[idx];
    sRailNode* prev;
    int link = node->mPrev;
    if (link < 0) {
        if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
            prev = &self->headsA[link & 0x0FFFFFFF];
        } else {
            prev = &self->headsB[link & 0x0FFFFFFF];
        }
    } else {
        prev = &self->nodes[link];
    }
    prev->mNext = node->mNext;
    if (node->mNext >= 0) {
        self->nodes[node->mNext].mPrev = node->mPrev;
    }
    node->mNext = self->freeHead;
    self->freeHead = idx;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_fileBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin. Volatile so it stays before
// the size-class multiply, as in the target schedule.
static inline int railFloorLog2_60A8(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "r"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Files a block into its size-class list.
 *
 * The class is floor(log2(size)) - 6. Used blocks (address word bit 0) go into list A, ordered by address; free blocks
 * into list B, ordered by size.
 *
 * Quirk: an entry is compared only with members that have a successor, so one that belongs before the last member is
 * appended after it.
 *
 * @param selfp  the allocator
 * @param idx  block index
 */
extern "C" void vramHeap_fileBlock(void* selfp, int idx)
{
    sRailNodeMan* self = (sRailNodeMan*)selfp;
    sRailNode* node = &self->nodes[idx];
    sRailNode* heads;
    int tag;
    if (node->mBlockAddr & 1) {
        heads = self->headsA;
        tag = 0x90000000;
    } else {
        heads = self->headsB;
        tag = 0xA0000000;
    }
    int sizeClass = railFloorLog2_60A8(node->mBlockSize) - 6;
    sRailNode* head = &heads[sizeClass];
    int first = head->mSNext;
    if (first == sRailNode::kLinkEnd) {
        head->mSNext = idx;
        node->mSPrev = sizeClass | tag;
        node->mSNext = first;
        return;
    }
    for (int i = first; i >= 0; i = self->nodes[i].mSNext) {
        sRailNode* n = &self->nodes[i];
        if (n->mSNext == sRailNode::kLinkEnd) {
            n->mSNext = idx;
            node->mSPrev = i;
            node->mSNext = sRailNode::kLinkEnd;
            return;
        }
        if ((heads == self->headsA && n->mBlockAddr > node->mBlockAddr) ||
            (heads == self->headsB && n->mBlockSize >= node->mBlockSize)) {
            int link = n->mSPrev;
            node->mSNext = i;
            node->mSPrev = link;
            sRailNode* prev;
            if (link < 0) {
                if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
                    prev = &self->headsA[link & 0x0FFFFFFF];
                } else {
                    prev = &self->headsB[link & 0x0FFFFFFF];
                }
            } else {
                prev = &self->nodes[link];
            }
            prev->mSNext = idx;
            self->nodes[node->mSNext].mSPrev = idx;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_unfileBlock);
#ifdef SKIP_ASM
/**
 * Removes a block from its size-class list.
 *
 * @param idx  block index
 */
extern "C" void vramHeap_unfileBlock(sRailNodeMan* self, int idx)
{
    sRailNode* node = &self->nodes[idx];
    sRailNode* prev;
    int link = node->mSPrev;
    if (link < 0) {
        if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
            prev = &self->headsA[link & 0x0FFFFFFF];
        } else {
            prev = &self->headsB[link & 0x0FFFFFFF];
        }
    } else {
        prev = &self->nodes[link];
    }
    prev->mSNext = node->mSNext;
    if (node->mSNext >= 0) {
        self->nodes[node->mSNext].mSPrev = node->mSPrev;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_allocFromBlock);
#ifdef SKIP_ASM
// PORT: the unit declares vramHeap_popSpareLink as void; it returns the popped free index.

/**
 * Allocates size units from a free block, splitting off the rest as a new free block when a spare link is left.
 *
 * The block leaves its size list; on an exact fit (or no spare link) the whole block is marked used. Otherwise a new
 * block (vramHeap_popSpareLink) takes the remainder, with no owner, after it in the address list and in its size class. The
 * block is marked used (bit 0) and refiled (vramHeap_fileBlock).
 *
 * @param idx  free block to allocate from
 * @param size  units needed
 */
extern "C" void vramHeap_allocFromBlock(sRailNodeMan* self, int idx, int size)
{
    sRailNode* node = &self->nodes[idx];
    vramHeap_unfileBlock(self, idx);
    if (size == node->mBlockSize || self->freeHead == sRailNode::kLinkEnd) {
        node->mBlockAddr |= 1;
    } else {
        int n = vramHeap_popSpareLink((sRailModE40*)self);
        sRailNode* nn = &self->nodes[n];
        nn->mBlockAddr = node->mBlockAddr + size;
        nn->mBlockSize = node->mBlockSize - size;
        nn->mOwner = -1;
        nn->mPrev = idx;
        int next = node->mNext;
        nn->mNext = next;
        if (next >= 0) {
            self->nodes[next].mPrev = n;
        }
        node->mNext = n;
        vramHeap_fileBlock(self, n);
        node->mBlockSize = size;
        node->mBlockAddr |= 1;
    }
    vramHeap_fileBlock(self, idx);
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_freeBlock);
#ifdef SKIP_ASM
/**
 * Frees a used block, detaches it from its owner and merges it with free neighbours.
 *
 * Unless the owner (+0x8) is kNoOwner (0x7FFFFFFF), sets the owner texture's block fields (pool +0x23E8 entry:
 * +0x28/+0x30, or +0x2C/+0x34 when flag bit 2 is set) to -1. Clears the low six flag bits, refiles the block and
 * repeatedly joins it with a free block before or after it in the address list.
 *
 * @param selfp  the allocator
 * @param idx  block index
 */
extern "C" void vramHeap_freeBlock(void* selfp, int idx)
{
    sRailNodeMan* self = (sRailNodeMan*)selfp;
    sRailNode* n = &self->nodes[idx];
    if (n->mOwner != sRailNode::kNoOwner) {
        tTexInfo* owner = (tTexInfo*)(*(char***)((char*)self + 0x23E8))[n->mOwner];
        if ((n->mBlockAddr >> 2) & 1) {
            owner->mCLUTAddr = -1;
            owner->mCLUTBlock = -1;
        } else {
            owner->mTexAddr = -1;
            owner->mTexBlock = -1;
        }
    }
    n->mBlockAddr &= ~0x3F;
    vramHeap_unfileBlock(self, idx);
    vramHeap_fileBlock(self, idx);
    for (;;) {
        int prevIdx = n->mPrev;
        if (prevIdx >= 0 && (self->nodes[prevIdx].mBlockAddr & 1) == 0) {
            idx = prevIdx;
            n = &self->nodes[prevIdx];
        } else {
            int nextIdx = n->mNext;
            if (nextIdx < 0 || (self->nodes[nextIdx].mBlockAddr & 1)) {
                return;
            }
        }
        vramHeap_unfileBlock(self, idx);
        vramHeap_unfileBlock(self, n->mNext);
        n->mBlockSize += self->nodes[n->mNext].mBlockSize;
        vramHeap_removeFromAddressList(self, n->mNext);
        vramHeap_fileBlock(self, idx);
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_freeUnlockedBlocks);
#ifdef SKIP_ASM
struct sRailLink6548 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Frees every used block of an allocator that is not locked (flag bit 1), walking the address list (+0x23C0).
 *
 * The next used block is found before each free, as freeing merges neighbours. cTextureMan_purgeAll (the texture manager's
 * purge) runs it on both of its allocators.
 */
extern "C" void vramHeap_freeUnlockedBlocks(void* self)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLink6548* links = *(sRailLink6548**)(heap + 0x1FF0);
        sRailLink6548* cur = &links[i];
        int next = cur->next;
        while (next >= 0) {
            if ((*(sRailLink6548**)(heap + 0x1FF0))[next].flags & 1) {
                break;
            }
            next = (*(sRailLink6548**)(heap + 0x1FF0))[next].next;
        }
        if (cur->flags & 1) {
            if (((cur->flags >> 1) & 1) == 0) {
                vramHeap_freeBlock(self, i);
            }
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_freeAllBlocks);
#ifdef SKIP_ASM
struct sRailLink6618 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Frees every used block of an allocator, clearing its lock bit (flag bit 1) first.
 */
extern "C" void vramHeap_freeAllBlocks(void* self)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLink6618* links = *(sRailLink6618**)(heap + 0x1FF0);
        sRailLink6618* cur = &links[i];
        int next = cur->next;
        while (next >= 0) {
            if ((*(sRailLink6618**)(heap + 0x1FF0))[next].flags & 1) {
                break;
            }
            next = (*(sRailLink6618**)(heap + 0x1FF0))[next].next;
        }
        if (cur->flags & 1) {
            if ((cur->flags >> 1) & 1) {
                cur->flags &= ~2;
            }
            vramHeap_freeBlock(self, i);
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", resetTextureUseTable);
#ifdef SKIP_ASM
struct sRailPair66F8 {
    int a;
    int b;
};

// PORT: 128-bit fill pattern built through a union of two 64-bit halves.
static inline cQuad128 makeFill66F8(ulong lo, ulong hi)
{
    union {
        ulong l[2];
        cQuad128 q;
    } u;
    u.l[0] = lo;
    u.l[1] = hi;
    return u.q;
}

// PORT: scratchpad (0x70000000..0x70004000) free space, pointer held in int.
static inline unsigned int spadFree66F8()
{
    char* p = (char*)cPS2ScratchPad::freeSpace;
    return p ? 0x70004000 - (int)p : 0;
}

/**
 * Resets the 2000-entry texture use table cPS2DeferManager::textureUseTable to all-ones (-1).
 *
 * Invalidates the table's cache lines (InvalidDCache), fills the free scratchpad above cPS2ScratchPad::freeSpace with
 * 0xFF bytes and copies that into the table in chunks with scratchpad_storeSpareArea.
 */
extern "C" void resetTextureUseTable()
{
    cQuad128 fill = makeFill66F8(0xFFFFFFFF, 0xFFFFFFFF);
    InvalidDCache(cPS2DeferManager::textureUseTable,
                  cPS2DeferManager::textureUseTable + sizeof(cPS2DeferManager::textureUseTable) - 1);
    cQuad128* spadCursor = (cQuad128*)cPS2ScratchPad::freeSpace;
    unsigned int n = spadFree66F8() >> 4;
    for (; n != 0; n--) {
        *spadCursor++ = fill;
    }
    int chunk = spadFree66F8() >> 3;
    for (int i = 0; i < 2000; i += chunk) {
        int left = 2000 - i;
        if (left < chunk) {
            chunk = left;
        }
        scratchpad_storeSpareArea(&((sRailPair66F8*)cPS2DeferManager::textureUseTable)[i], chunk * 8, 2);
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_findFreeBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin.
static inline int railFloorLog2(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "0"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Finds the first free block of at least size units, searching the free lists from its size class upwards.
 *
 * @param size  units needed
 * @return the block index, or -1
 */
extern "C" int vramHeap_findFreeBlock(sRailNodeMan* self, int size)
{
    int bucket;
    for (bucket = railFloorLog2(size) - 6; bucket < 17; bucket++) {
        int i = self->headsB[bucket].mSNext;
        while (i >= 0) {
            if (self->nodes[i].mBlockSize >= size) {
                return i;
            }
            i = self->nodes[i].mSNext;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_findLargestFreeBlock);
#ifdef SKIP_ASM
struct sRailLink6888 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Returns the largest free block in the address list (ties go to the later one).
 *
 * @return the block index, or -1 when no block is free
 */
extern "C" int vramHeap_findLargestFreeBlock(void* self)
{
    char* heapBase = (char*)self;
    int i = *(int*)(heapBase + 0x23C0);
    int best = 0;
    int idx = -1;
    while (i >= 0) {
        sRailLink6888* links = *(sRailLink6888**)(heapBase + 0x1FF0);
        if (!(links[i].flags & 1)) {
            int blockSize = links[i].size;
            if (blockSize >= best) {
                best = blockSize;
                idx = i;
            }
        }
        i = links[i].next;
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_evictCheapestBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin. Volatile here: this caller's
// schedule keeps the prologue and the loop constants on either side of it.
static inline int railFloorLog2v(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "0"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Evicts the cheapest used block of size's size class that is large enough.
 *
 * Walks list A of that class, skipping blocks smaller than size, locked ones (flag bit 1) and those owned by skipA or
 * skipB. A block whose owner texture is used again later this frame (its last use in cPS2DeferManager::textureUseTable
 * is after age) costs size times its use count, any other costs 0; the cheapest is freed with vramHeap_freeBlock.
 *
 * @param size  units needed
 * @param skipA  owner to keep
 * @param skipB  another owner to keep
 * @param age  current position in the frame's draw order
 * @return true if a block was freed
 */
extern "C" bool vramHeap_evictCheapestBlock(sRailNodeMan* self, int size, int skipA, int skipB, int age)
{
    int i = self->headsA[railFloorLog2v(size) - 6].mSNext;
    int bestIdx = -1;
    int best = 0x7FFFFFFF;
    for (; i >= 0; i = self->nodes[i].mSNext) {
        sRailNode* n = &self->nodes[i];
        int sz = n->mBlockSize;
        if (sz < size) {
            continue;
        }
        if ((n->mBlockAddr >> 1) & 1) {
            continue;
        }
        int owner = n->mOwner;
        if (owner == skipA || owner == skipB) {
            continue;
        }
        sRailPair66F8* pr = &((sRailPair66F8*)cPS2DeferManager::textureUseTable)[owner];
        int cost = age < pr->a ? sz * pr->b : 0;
        if (cost < best) {
            best = cost;
            bestIdx = i;
        }
    }
    if (bestIdx < 0) {
        return false;
    }
    vramHeap_freeBlock(self, bestIdx);
    return true;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_evictCheapestRun);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Frees the cheapest run of neighbouring blocks (in address order) that together hold at least @p size bytes.
 *
 * Despite the unit, this is part of the GS memory block heap that cTextureMan keeps at +0x1F60 and +0x4350. It slides a
 * window along the address-ordered block list (headed at headsB[17].next): a used block that is locked (flag bit 1) or
 * owned by @p skipA or @p skipB breaks the window. A used block whose owner's entry in the 2000-pair table
 * cPS2DeferManager::textureUseTable has a > @p level adds size * b to the window's cost; free blocks cost nothing. The
 * search stops early at cost 0. Every used block in the winning window is then freed with vramHeap_freeBlock (which
 * also merges free neighbours). vramHeap_allocBlock calls it when freeing a single block (vramHeap_evictCheapestBlock)
 * was not enough.
 *
 * Likely bug: when no window qualifies, bestIdx stays -1 and the freeing loop still reads nodes[-1].
 *
 * @param size  the number of bytes the freed run must hold
 * @param skipA  an owner (texture index) whose blocks must be kept
 * @param skipB  a second owner whose blocks must be kept
 * @param level  the threshold compared with each owner's cPS2DeferManager::textureUseTable a value to decide whether
 * its block costs anything
 */
// Frees the cheapest run of neighbouring blocks (in address order) that together hold at least 'size' bytes;
// locked blocks and blocks of the two given owners break a run, owners above 'level' cost size*weight.
// The two 'skip kept blocks' loops are test-first (if + do/while): the plain while form compiles to an
// unrotated loop (92.15%).
extern "C" void vramHeap_evictCheapestRun(sRailNodeMan* self, int size, int skipA, int skipB, int level)
{
    int freeList[292];
    int bestIdx = -1;
    int best = 0x7FFFFFFF;
    int fl;
    int Start = self->headsB[17].mNext;
    sRailNode* StartPtr = &self->nodes[Start];
    if (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1)) {
        do {
            if (((fl >> 1) & 1) == 0 && StartPtr->mOwner != skipA && StartPtr->mOwner != skipB) {
                break;
            }
            Start = StartPtr->mNext;
            StartPtr = &self->nodes[Start];
        } while (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1));
    }
    int End = Start;
    sRailNode* EndPtr = StartPtr;
    int sum = 0;
    int cost = 0;
    while (End >= 0 && best > 0) {
        if (sum >= size) {
            if (cost < best) {
                best = cost;
                bestIdx = Start;
            }
            sRailPair* pr = &((sRailPair*)cPS2DeferManager::textureUseTable)[StartPtr->mOwner];
            sum -= StartPtr->mBlockSize;
            if ((StartPtr->mBlockAddr & 1) && level < pr->a) {
                cost -= StartPtr->mBlockSize * pr->b;
            }
            Start = StartPtr->mNext;
            StartPtr = &self->nodes[Start];
        } else {
            if ((EndPtr->mBlockAddr & 1) &&
                (((EndPtr->mBlockAddr >> 1) & 1) || EndPtr->mOwner == skipA || EndPtr->mOwner == skipB)) {
                Start = EndPtr->mNext;
                StartPtr = &self->nodes[Start];
                if (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1)) {
                    do {
                        if (((fl >> 1) & 1) == 0 && StartPtr->mOwner != skipA && StartPtr->mOwner != skipB) {
                            break;
                        }
                        Start = StartPtr->mNext;
                        StartPtr = &self->nodes[Start];
                    } while (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1));
                }
                End = Start;
                EndPtr = StartPtr;
                sum = 0;
                cost = 0;
            } else {
                sRailPair* pr = &((sRailPair*)cPS2DeferManager::textureUseTable)[EndPtr->mOwner];
                sum += EndPtr->mBlockSize;
                if ((EndPtr->mBlockAddr & 1) && level < pr->a) {
                    cost += EndPtr->mBlockSize * pr->b;
                }
                End = EndPtr->mNext;
                EndPtr = &self->nodes[End];
            }
        }
    }
    if (sum >= size && cost < best) {
        best = cost;
        bestIdx = Start;
    }
    int n = 0;
    int i = bestIdx;
    for (int got = 0; got < size; ) {
        if (self->nodes[i].mBlockAddr & 1) {
            freeList[n++] = i;
        }
        got += self->nodes[i].mBlockSize;
        i = self->nodes[i].mNext;
    }
    for (int k = 0; k < n; k++) {
        vramHeap_freeBlock(self, freeList[k]);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/railmodifier_rest", vramHeap_allocBlock);
#ifdef SKIP_ASM
/**
 * Allocates a block of at least @p size bytes from a GS memory block heap for @p owner and returns its node index.
 *
 * When @p align is set the size is rounded up to a multiple of 0x2000 (one GS page); sizes below 0x100 become 0x100. It
 * loops until a block is found: vramHeap_findFreeBlock looks for a free block of that size in the size-class lists, and on
 * success vramHeap_allocFromBlock splits it and marks it used and the node's owner field (+0x8) is set to @p owner. Otherwise it
 * evicts other textures' blocks, first the cheapest single block (vramHeap_evictCheapestBlock), then, if that freed nothing, the
 * cheapest run of neighbours (vramHeap_evictCheapestRun); blocks of @p owner and @p skipB are never evicted. There is no failure
 * path: if nothing can be evicted the loop never ends.
 *
 * The callers in render/ps2graphicsman pass the cTextureMan heap at +0x1F60 (or +0x4350) and read the node's VRAM
 * address from its flags word (bits 8 up).
 *
 * @param size  the number of bytes wanted
 * @param owner  the texture index that will own the block (stored at node +0x8); its blocks are not evicted
 * @param skipB  a second texture index whose blocks are not evicted (-1 for none)
 * @param level  passed to the eviction helpers as their cost threshold
 * @param align  non-zero to round @p size up to a 0x2000-byte page
 * @return the index of the allocated node
 */
extern "C" int vramHeap_allocBlock(sRailNodeMan* self, int size, int owner, int skipB, int level, int align)
{
    int idx;
    if (align) {
        size += -size & 0x1FFF;
    }
    if (size < 0x100) {
        size = 0x100;
    }
    for (;;) {
        idx = vramHeap_findFreeBlock(self, size);
        if (idx >= 0) {
            vramHeap_allocFromBlock(self, idx, size);
            self->nodes[idx].mOwner = owner;
            return idx;
        }
        if (!vramHeap_evictCheapestBlock(self, size, owner, skipB, level)) {
            vramHeap_evictCheapestRun(self, size, owner, skipB, level);
        }
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", vramHeap_findOwnerBlock);
#ifdef SKIP_ASM
struct sRailLinkDD8 {
    int flags;      // 0x0
    int f4;
    int owner;      // 0x8 (the owning texture index, vramHeap_allocBlock stores it)
    int fC;
    int next;       // 0x10
    int f14;
    int f18;
};

/**
 * Returns the index of the first used block owned by @p key in a GS memory block heap, or -1 if there is none.
 *
 * Walks the address-ordered block list (head at +0x23C0, nodes at +0x1FF0, link at +0x10) and matches a block whose
 * flags (bit 0, used) are set and whose owner word (+0x8, where vramHeap_allocBlock stores the owning texture index)
 * equals @p key.
 *
 * @param key  the owner (texture index) to look for
 * @return the node index of that owner's first block in address order, or -1
 */
extern "C" int vramHeap_findOwnerBlock(void* self, int key)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLinkDD8* links = *(sRailLinkDD8**)(heap + 0x1FF0);
        if ((links[i].flags & 1) && links[i].owner == key) {
            return i;
        }
        i = links[i].next;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/railmodifier_rest", vramHeap_freeTextureBlocks);
#ifdef SKIP_ASM
/**
 * Frees the GS memory blocks of texture @p i: its data block (node index at record +0x30) and its CLUT block (+0x34).
 *
 * The texture record is entry @p i of the record table whose pointer the heap keeps at +0x23E8. Each index that is not
 * negative is passed to vramHeap_freeBlock, which releases the block and resets the record's address and node fields to -1.
 * cTextureMan_dropVramCopy calls it on the cTextureMan heap at +0x1F60 or, for format 9, the one at +0x4350.
 *
 * @param i  the texture index (slot in the texture record table)
 */
extern "C" void vramHeap_freeTextureBlocks(void* self, int i)
{
    tTexInfo* entry = (tTexInfo*)(*(char***)((char*)self + 0x23E8))[i];
    if (entry->mTexBlock >= 0) {
        vramHeap_freeBlock(self, entry->mTexBlock);
    }
    if (entry->mCLUTBlock >= 0) {
        vramHeap_freeBlock(self, entry->mCLUTBlock);
    }
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cTextureMan_rearrangeMipLevels);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void tex_rearrange8BitTexture(void* self, int w, int h, void* buf, char* src);


/**
 * Converts the pixel data of every mip level of @p tex in place with tex_rearrange8BitTexture, then sets its format code to 10.
 *
 * Allocates a temporary buffer of the texture's size (+0x10) with tag "TempTex" and the manager's memory type (+0x1F58)
 * XOR 0x100. For each level 0 to mipCount (+0x24) it takes the width and height from the TEX0 register value at +0x38
 * (TW, TH), copies w * h * bpp / 8 bytes (at least 0x100) of the level to the buffer and lets tex_rearrange8BitTexture write the
 * re-laid-out level back over the source, then halves both sizes. Frees the buffer and stores 10 in the format code at
 * +0xC (the caller only converts format 9 textures).
 *
 * @param tex  the texture record to convert
 */
void cTextureMan::rearrangeMipLevels(tTexInfo* tex)
{
    int n = 0;
    char* buf = new ("TempTex", TexMemType ^ 0x100, 0) char[tex->mSize];
    int tw = (tex->mTEX0 >> 26) & 0xF;
    int th = (tex->mTEX0 >> 30) & 0xF;
    int bpp = tex->mBPP;
    int w = 1 << tw;
    int height = 1 << th;
    char* src = ((char*)tex->mpTexels);
    if (tex->mNumMips >= 0) {
        do {
            n++;
            int bytes = w * height * bpp / 8;
            if (bytes <= 0xFF) {
                bytes = 0x100;
            }
            MEM_copy(buf, src, bytes);
            tex_rearrange8BitTexture(this, w, height, buf, src);
            src += bytes;
            w >>= 1;
            height >>= 1;
        } while (n <= tex->mNumMips);
    }
    if (buf != 0) {
        cMemMan_free(buf);
    }
    tex->mFormat = 10;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cTextureMan_SetTextureMemType__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the memory type (+0x1F58) the texture manager uses for its temporary allocations.
 *
 * @param val  the new memory type (cPS2GraphicsMan_InitTextures passes its memtype)
 */
void cTextureMan::SetTextureMemType(int val)
{
    TexMemType = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/railmodifier_rest", cTextureMan_init);
#ifdef SKIP_ASM
extern "C" void cTextureMan_InitTexInfo(cTextureMan* self);

/**
 * Initialises the texture manager: clears its tables and sets up both GS memory block heaps.
 *
 * Zeroes the memory type (+0x1F58), resets the texture record table and free id list with cTextureMan_InitTexInfo, marks no
 * texture bound to either context (+0x1F4C, +0x1F50) and no CLUT loaded (+0x1F54) with -1, then vramHeap_init sets up
 * the heap at +0x1F60 over 0x400000 bytes (the 4 MB of GS memory) and the one at +0x4350 over 0x1000 bytes, both
 * pointing at the record table at +0x8. cPS2GraphicsMan_Init calls it right after allocating the manager.
 */
void cTextureMan::init()
{
    TexMemType = 0;
    InitTexInfo();
    int* bound = (int*)(&mBoundTex[0]);
    for (int i = 1; i >= 0; i--) {
        bound[i] = -1;
    }
    mCLUTTex = -1;
    vramHeap_init(mMainHeap, 0, 0x400000, &m_pTexInfo[0]);
    vramHeap_init(mTempHeap, 0, 0x1000, &m_pTexInfo[0]);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("object/railmodifier_rest", cTextureMan_freeAllHeapBlocks);
#ifdef SKIP_ASM
/**
 * Frees every block in both GS memory block heaps of the texture manager and forgets the bound textures.
 *
 * Calls vramHeap_freeAllBlocks (which clears each block's locked bit and frees it) on the heap at +0x4350 and then on the one at
 * +0x1F60, then sets the bound texture of both contexts (+0x1F4C, +0x1F50) and the loaded CLUT texture (+0x1F54) to -1.
 * cPS2GraphicsMan_applyDisplayMode calls it before reserving the frame and depth buffers.
 */
void cTextureMan::freeAllHeapBlocks()
{
    vramHeap_freeAllBlocks(mTempHeap);
    vramHeap_freeAllBlocks(mMainHeap);
    int* bound = (int*)(&mBoundTex[0]);
    for (int i = 1; i >= 0; i--) {
        bound[i] = -1;
    }
    mCLUTTex = -1;
}
#endif

//100%
INCLUDE_ASM("object/railmodifier_rest", cTextureMan_InitTexInfo);
#ifdef SKIP_ASM
/**
 * Resets the texture manager's record table and its free list of non-bound texture ids.
 *
 * Zeroes the two words at +0x0 and +0x4 (the latter counts allocated ids) and the 2000-entry record table at +0x8 (8000
 * bytes), then points the free list head (+0x1F48) at slot 1500 (+0x1778) and makes each of slots 1500 to 1998 point at
 * the next one; slot 1999 stays 0 and ends the list. cTextureMan_NewNonBindTexID pops ids from this list.
 */
void cTextureMan::InitTexInfo()
{
    int i;
    m_iNumBindTextures = 0;
    m_iNumNonBindTextures = 0;
    MEM_fill(&m_pTexInfo[0], 0, 8000);
    m_pNonBindFreeTexInfo = (cLinkTexInfo*)((void**)(&m_pTexInfo[1500]));
    for (i = 0; i < 499; i++) {
        void** list = (void**)m_pNonBindFreeTexInfo;
        list[i] = &list[i + 1];
    }
}
#endif
