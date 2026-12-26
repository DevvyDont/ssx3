#ifndef RENDER_PS2SCRATCHPAD_H
#define RENDER_PS2SCRATCHPAD_H

// cPS2ScratchPad: the scratchpad (SPR, 0x70000000) manager: it splits the 16 KB scratchpad into up to three DMA blocks
// and moves them to and from main memory in turn. EA's source: d:/ssx/code/source/render/ps2scratchpad.cpp (preview
// assert strings). The game's instance is the global SPRMan (SPRMan in EA's asserts), which points at the 0x38-byte
// object D_00504F80 (the next symbol, cSinCosTable_gSinCosTable, is at 0x00504FB8).
//
// Retail code (render/ps2scratchpad unit): cPS2ScratchPad::setLayout (set the block layout for a mode 1..7),
// cPS2ScratchPad::claimBuffer (open the next
// block), cPS2ScratchPad::claimAndLoadBuffer (open and fetch), cPS2ScratchPad::flushCurrentBuffer / cPS2ScratchPad::flushBuffer (flush the current block to main memory),
// cPS2ScratchPad::flushBufferTo (close); callers in render/particle, render/ps2bezierman, object/railmodifier.
// The preview's ps2scratchpad.cpp functions at 0x36FF00 (= cPS2ScratchPad::claimBuffer: asserts "!((int)Addr & 0xf)",
// "Size == -1 || !(Size & 0xf)", "Size <= mBlockSize" against the word at +0x10) and 0x370108 (= cPS2ScratchPad::flushBuffer:
// asserts "!(Size & 0xf)", "Size > 0", "Size <= mBlockSize", "mBlockAddr[mDMABlock] != NULL" on the word at
// +0x14 + 4 * (word +0xC)) place the named members. The class name: [P] "cPS2ScratchPad::GetTempSize() >= MaxSize"
// and the same file's "Size <= GetTempSize()", SPRMan->GetTempSize() / GetMaxBlockSize().
//
// Evidence tags: [P] the July 2003 preview (asserts above, same code shape as retail); [R] retail code and the size of
// the global object; [U] how retail code uses the member. Members without an EA name are marked "name ours" or keep
// unk_ names.

#include "common.h"
#include "layout.h"

struct cPS2ScratchPad {
    // The block layouts cPS2ScratchPad::setLayout sets up (names ours, after what it does: block count x block size in quadwords).
    // [U] cPS2ScratchPad::setLayout; cPS2DeferManager::buildDmaChains (render/bxps2deferman) switches to kLayout_2x256
    // and back.
    enum eLayout {
        kLayout_1x1024 = 1, kLayout_2x512 = 2, kLayout_2x448 = 3, kLayout_2x384 = 4, kLayout_2x256 = 5,
        kLayout_3x320 = 6, kLayout_3x256 = 7
    };
    int mLayout;                    // 0x00 (name ours) [U] cPS2ScratchPad::setLayout: the current layout, eLayout
                                    //      (returns when unchanged)
    int mNumBlocks;                 // 0x04 (name ours) [U] cPS2ScratchPad::setLayout: the number of blocks (1..3);
                                    //      cPS2ScratchPad::claimBuffer / cPS2ScratchPad::flushBuffer wrap the block indices with it
    int mClaimBlock;                // 0x08 (name ours) [U] cPS2ScratchPad::claimBuffer: the next block to open
                                    //      (post-incremented, wrapped); setLayout resets it with mDMABlock
    int mDMABlock;                  // 0x0C [P] "mBlockAddr[mDMABlock] != NULL"; [U] cPS2ScratchPad::flushBuffer: the block being
                                    //      flushed (advanced, wrapped)
    int mBlockSize;                 // 0x10 [P] "Size <= mBlockSize"; [U] cPS2ScratchPad::setLayout: the block size in quadwords
                                    //      (0x400 .. 0x100); cPS2ScratchPad::claimBuffer's default size
    char* mBlockAddr[3];            // 0x14 [P] "mBlockAddr[mDMABlock] != NULL"; [U] cPS2ScratchPad::setLayout: 0x70000000 +
                                    //      i * mBlockSize * 16; cPS2ScratchPad::claimBuffer returns one
    char* mBlockMainAddr[3];        // 0x20 (name ours) [U] claimBuffer: the main-memory address of each open
                                    //      block; cPS2ScratchPad::flushBuffer DMAs the block there
    int mBlockQwc[3];               // 0x2C (name ours) [U] cPS2ScratchPad::claimBuffer: each open block's size in
                                    //      quadwords; cPS2ScratchPad::flushCurrentBuffer flushes with it

    void setLayout(int mode);
    int GetMaxBlockSize() const { return mBlockSize << 4; }     // [P] a block in bytes
    // Opens the next block, to be written and then sent to @p addr. @p size in bytes, -1 the whole block. The flags are
    // the DMA's: 4 waits for the channel before, 2 for the transfer after.
    ulong* claimBuffer(const void* addr, int size, int flags);
    void* claimAndLoadBuffer(const void* addr, int size, int flags);    // and fetches @p addr's data into it
    // Sends the block being filled to its place in memory, and returns where its data ends there.
    ulong* flushCurrentBuffer(int flags);
    ulong* flushBuffer(int size, int flags);
    ulong* flushBufferTo(const void* end, int flags);
    void advanceBuffer();
    ulong* mapToMainAddress(const void* end);

    static char* freeSpace __asm__("cPS2ScratchPad_freeSpace");
};

CHECK_OFFSET(cPS2ScratchPad, mLayout, 0x00);
CHECK_OFFSET(cPS2ScratchPad, mNumBlocks, 0x04);
CHECK_OFFSET(cPS2ScratchPad, mClaimBlock, 0x08);
CHECK_OFFSET(cPS2ScratchPad, mDMABlock, 0x0C);
CHECK_OFFSET(cPS2ScratchPad, mBlockSize, 0x10);
CHECK_OFFSET(cPS2ScratchPad, mBlockAddr, 0x14);
CHECK_OFFSET(cPS2ScratchPad, mBlockMainAddr, 0x20);
CHECK_OFFSET(cPS2ScratchPad, mBlockQwc, 0x2C);
CHECK_SIZE(cPS2ScratchPad, 0x38);

extern cPS2ScratchPad* SPRMan;

// The scratchpad behind the blocks (cPS2ScratchPad::freeSpace), loaded from memory or stored to it.
extern "C" void dma_copyFromScratchpad(const void* sadr, void* madr, int qwc, int flags);
extern "C" void dma_copyToScratchpad(const void* madr, void* sadr, int qwc, int flags);
extern "C" void* scratchpad_loadSpareArea(const void* from, int size, int flags);
extern "C" void scratchpad_storeSpareArea(void* to, int size, int flags);

#endif /* RENDER_PS2SCRATCHPAD_H */
