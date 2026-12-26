#include "common.h"
#include "eefpu.h"
#include "plat/eesystem.h"
#include "render/ps2scratchpad.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "animation/animdatabase.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "render/lightman.h"

//100%
INCLUDE_ASM("render/ps2scratchpad", setLayout__14cPS2ScratchPadi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Splits the scratchpad into the buffers of the DMA ring for @p mode.
 *
 * Does nothing when the mode is unchanged. Modes kLayout_1x1024 to kLayout_3x256 give 1, 2, 2, 2, 2, 3, 3 buffers of
 * 0x400, 0x200, 0x1C0, 0x180, 0x100, 320, 0x100 qwords at 0x70000000 + i * size * 16; both indices and all addresses
 * and sizes are reset. cPS2ScratchPad_freeSpace gets the scratchpad space after the buffers, or 0 when none is left. Then it waits
 * for both scratchpad DMA channels (dma_waitFromScratchpadIdle, dma_waitToScratchpadIdle). The ring object (SPRMan): mode +0, buffer count
 * +4, next buffer +8, current buffer +0xC, default size in qwords +0x10, scratchpad buffers +0x14[3], main-memory
 * addresses +0x20[3], sizes +0x2C[3].
 *
 * Callers: __sti__all_in_one_render_cpp and cPS2DeferManager::buildDmaChains.
 *
 * @param mode  the layout, cPS2ScratchPad::eLayout
 */
void cPS2ScratchPad::setLayout(int mode)
{
    // ORIGINAL-PTR: the EE scratchpad RAM (SPR) sits at the fixed address 0x70000000 (EE User's Manual); the buffers
    // are carved out of it from that base.
    int i;
    if (mLayout == mode) {
        return;
    }
    mLayout = mode;
    switch (mode) {
    case cPS2ScratchPad::kLayout_1x1024: mNumBlocks = 1; break;
    case cPS2ScratchPad::kLayout_2x512: mNumBlocks = 2; break;
    case cPS2ScratchPad::kLayout_2x448: mNumBlocks = 2; break;
    case cPS2ScratchPad::kLayout_2x384: mNumBlocks = 2; break;
    case cPS2ScratchPad::kLayout_2x256: mNumBlocks = 2; break;
    case cPS2ScratchPad::kLayout_3x320:
    case cPS2ScratchPad::kLayout_3x256:
        mNumBlocks = 3;
        break;
    }
    mClaimBlock = 0;
    mDMABlock = 0;
    switch (mode) {
    case cPS2ScratchPad::kLayout_1x1024: mBlockSize = 0x400; break;
    case cPS2ScratchPad::kLayout_2x512: mBlockSize = 0x200; break;
    case cPS2ScratchPad::kLayout_2x448: mBlockSize = 0x1C0; break;
    case cPS2ScratchPad::kLayout_2x384: mBlockSize = 0x180; break;
    case cPS2ScratchPad::kLayout_3x320: mBlockSize = 320; break;
    case cPS2ScratchPad::kLayout_2x256:
    case cPS2ScratchPad::kLayout_3x256:
        mBlockSize = 0x100;
        break;
    }
    for (i = 0; i < mNumBlocks; i++) {
        mBlockAddr[i] = (char*)0x70000000 + mBlockSize * i * 16;
        mBlockMainAddr[i] = 0;
        mBlockQwc[i] = 0;
    }
    int total = mBlockSize * mNumBlocks;
    if (total < 0x400) {
        freeSpace = (char*)0x70000000 + total * 16;
    } else {
        freeSpace = 0;
    }
    dma_waitFromScratchpadIdle();
    dma_waitToScratchpadIdle();
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", claimBuffer__14cPS2ScratchPadPCvii);
#ifdef SKIP_ASM
/**
 * Claims the ring's next scratchpad buffer for data that will go to main-memory address @p addr.
 *
 * Records @p addr and the size (in qwords; the default size when @p size is negative) for the buffer and advances the
 * next index. With @p flags & 4 it first waits for the fromSPR channel (dma_waitFromScratchpadIdle).
 *
 * @param addr  the main-memory address the buffer will be copied to
 * @param size  the size in bytes, or -1
 * @param flags  4: wait for the fromSPR channel first
 * @return the scratchpad address of the claimed buffer
 */
ulong* cPS2ScratchPad::claimBuffer(const void* addr, int size, int flags)
{
    if (flags & 4) {
        dma_waitFromScratchpadIdle();
    }
    if (size < 0) {
        size = mBlockSize;
    } else {
        size >>= 4;
    }
    int block = mClaimBlock++;
    mClaimBlock %= mNumBlocks;
    mBlockMainAddr[block] = (char*)addr;
    mBlockQwc[block] = size;
    return (ulong*)mBlockAddr[block];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2scratchpad", claimAndLoadBuffer__14cPS2ScratchPadPCvii);
#ifdef SKIP_ASM
/**
 * Claims the ring's next scratchpad buffer (cPS2ScratchPad::claimBuffer) and fills it from @p addr by toSPR DMA.
 *
 * The copy is dma_copyToScratchpad(@p addr, buffer, @p size >> 4, @p flags).
 *
 * @param addr  the main-memory source
 * @param size  the size in bytes
 * @param flags  dma_copyToScratchpad's wait flags
 * @return the scratchpad address of the claimed buffer
 */
void* cPS2ScratchPad::claimAndLoadBuffer(const void* addr, int size, int flags)
{
    void* slot = claimBuffer(addr, size, 0);
    dma_copyToScratchpad(addr, slot, size >> 4, flags);
    return slot;
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", flushCurrentBuffer__14cPS2ScratchPadi);
#ifdef SKIP_ASM
/**
 * Flushes the ring's current buffer with the size recorded for it (cPS2ScratchPad::flushBuffer).
 *
 * @param flags  cPS2ScratchPad::flushBuffer's wait flags
 * @return cPS2ScratchPad::flushBuffer's result: the main-memory address after the copied data
 */
ulong* cPS2ScratchPad::flushCurrentBuffer(int flags)
{
    return flushBuffer(mBlockQwc[mDMABlock] << 4, flags);
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", flushBuffer__14cPS2ScratchPadii);
#ifdef SKIP_ASM
extern "C" void advanceBuffer__14cPS2ScratchPad(cPS2ScratchPad* self);

/**
 * Copies @p size bytes of the ring's current scratchpad buffer to its main-memory address by fromSPR DMA and moves to
 * the next buffer.
 *
 * With @p size 0 it only waits for the fromSPR channel (when @p flags & 6 is non-zero), returns the recorded address
 * and advances (cPS2ScratchPad::advanceBuffer). Otherwise it runs sync, calls dma_copyFromScratchpad(buffer, address, @p size >> 4, @p flags)
 * and advances the current index.
 *
 * @param size  the byte count (a multiple of 16), or 0
 * @param flags  dma_copyFromScratchpad's wait flags
 * @return the main-memory address just past the copied data
 */
ulong* cPS2ScratchPad::flushBuffer(int size, int flags)
{
    if (size == 0) {
        if (flags & 6) {
            dma_waitFromScratchpadIdle();
        }
        ulong* end = (ulong*)mBlockMainAddr[mDMABlock];
        advanceBuffer();
        return end;
    }
    size >>= 4;
    // PORT: EE sync (memory barrier before kicking the DMA)
#if EE_INLINE_ASM
    __asm__ __volatile__("sync");
#else
    PlatSyncMemory();
#endif /* EE_INLINE_ASM */
    dma_copyFromScratchpad(mBlockAddr[mDMABlock], mBlockMainAddr[mDMABlock], size, flags);
    int cur = mDMABlock;
    ulong* end = (ulong*)(mBlockMainAddr[cur] + (size << 4));
    mDMABlock = (cur + 1) % mNumBlocks;
    return end;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2scratchpad", flushBufferTo__14cPS2ScratchPadPCvi);
#ifdef SKIP_ASM
/**
 * Flushes the ring's current buffer up to @p end, rounded up to 16 bytes, through flushBuffer.
 *
 * Returns flushBuffer's result (the main-memory address after the data; a tail call leaves it in v0, which the
 * callers read).
 *
 * @param end  the scratchpad write pointer at the end of the data
 * @param flags  flushBuffer's wait flags
 * @return the main-memory address after the flushed data
 */
ulong* cPS2ScratchPad::flushBufferTo(const void* end, int flags)
{
    char* base = mBlockAddr[mDMABlock];
    int size = (char*)end - base;
    return flushBuffer(size + (-size & 0xF), flags);
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", advanceBuffer__14cPS2ScratchPad);
#ifdef SKIP_ASM
/**
 * Advances the ring's current-buffer index: mDMABlock = (mDMABlock + 1) % mNumBlocks.
 */
void cPS2ScratchPad::advanceBuffer()
{
    mDMABlock = (mDMABlock + 1) % mNumBlocks;
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", mapToMainAddress__14cPS2ScratchPadPCv);
#ifdef SKIP_ASM
/**
 * Maps a scratchpad write pointer in the current buffer to the main-memory address it will be copied to.
 *
 * @param end  a scratchpad address inside the current buffer
 * @return the buffer's main-memory address plus the offset of @p end rounded up to 16 bytes
 */
ulong* cPS2ScratchPad::mapToMainAddress(const void* end)
{
    int cur = mDMABlock;
    int size = (char*)end - mBlockAddr[cur];
    return (ulong*)(mBlockMainAddr[cur] + (((size + (-size & 0xF)) >> 4) << 4));
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", scratchpad_loadSpareArea);
#ifdef SKIP_ASM
/**
 * Copies @p size bytes from main memory into the spare scratchpad area cPS2ScratchPad_freeSpace by toSPR DMA.
 *
 * dma_copyToScratchpad(@p madr, cPS2ScratchPad_freeSpace, @p size >> 4, @p flags).
 *
 * @param madr  the main-memory source
 * @param size  the byte count
 * @param flags  dma_copyToScratchpad's wait flags
 * @return cPS2ScratchPad_freeSpace
 */
extern "C" void* scratchpad_loadSpareArea(const void* madr, int size, int flags)
{
    dma_copyToScratchpad(madr, cPS2ScratchPad::freeSpace, size >> 4, flags);
    return cPS2ScratchPad::freeSpace;
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", scratchpad_storeSpareArea);
#ifdef SKIP_ASM
/**
 * Copies @p size bytes from the spare scratchpad area cPS2ScratchPad_freeSpace to main memory by fromSPR DMA.
 *
 * dma_copyFromScratchpad(cPS2ScratchPad_freeSpace, @p madr, @p size >> 4, @p flags).
 *
 * @param madr  the main-memory destination
 * @param size  the byte count
 * @param flags  dma_copyFromScratchpad's wait flags
 */
extern "C" void scratchpad_storeSpareArea(void* madr, int size, int flags)
{
    dma_copyFromScratchpad(cPS2ScratchPad::freeSpace, madr, size >> 4, flags);
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", dma_waitFromScratchpadIdle);
#ifdef SKIP_ASM
/**
 * Waits until the fromSPR DMA channel (D8, CHCR 0x1000D000) is idle.
 */
// PORT: polls PS2 hardware register 0x1000D000 directly; needs a platform shim.
extern "C" void dma_waitFromScratchpadIdle(void)
{
    while (*(volatile int*)0x1000D000 & 0x100) {
    }
}
#endif

//100%
INCLUDE_ASM("render/ps2scratchpad", dma_waitToScratchpadIdle);
#ifdef SKIP_ASM
/**
 * Waits until the toSPR DMA channel (D9, CHCR 0x1000D400) is idle.
 */
// PORT: polls PS2 hardware register 0x1000D400 directly; needs a platform shim.
extern "C" void dma_waitToScratchpadIdle(void)
{
    while (*(volatile int*)0x1000D400 & 0x100) {
    }
}
#endif
