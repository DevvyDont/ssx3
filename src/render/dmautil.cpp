#include "common.h"
#include "render/bezierman.h"
#include "visualfx/snowbox.h"
#include "visualfx/transitionman.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "render/ps2graphicsman.h"
#include "render/ps2scratchpad.h"
#include "animation/animdatabase.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("render/dmautil", dma_waitGifSetIntermittent);
#ifdef SKIP_ASM
/**
 * Waits until the GIF DMA channel (D2, CHCR 0x1000A000) is idle, then writes 4 to 0x10003010.
 *
 * 0x10003010 is GIF_MODE (4 sets IMT, intermittent mode). No caller.
 */
// PORT: PS2 hardware registers (D2 = GIF DMA channel CHCR, 0x10003010 = GIF_MODE).
extern "C" void dma_waitGifSetIntermittent(void)
{
    while (*(volatile int*)0x1000A000 & 0x100) {
    }
    *(volatile int*)0x10003010 = 4;
}
#endif

//100%
INCLUDE_ASM("render/dmautil", dma_sendGifNormal);
#ifdef SKIP_ASM
struct sGifQuad {
    unsigned int w[4];
} __attribute__((aligned(16)));

extern sGifQuad dma_vifUnmaskPath3Quad;

/**
 * Starts a normal-mode GIF DMA (D2) of @p qwc quadwords from @p madr.
 *
 * Writes the quadword dma_vifUnmaskPath3Quad to the VIF1 FIFO (0x10005000) and 4 (intermittent mode) to GIF_MODE first. An address
 * above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad form. CHCR
 * 0x101 (start, from memory). @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the
 * transfer to finish. Callers: cPS2GraphicsMan::flipDisplayBuffers and cPS2LensFxMan::sampleZBuffer.
 *
 * @param madr  the source address
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D2 = GIF DMA channel, VIF1 FIFO, GIF_MODE).
extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x1000A000 & 0x100) {
        }
    }
    *(sGifQuad*)0x10005000 = dma_vifUnmaskPath3Quad;
    *(volatile int*)0x10003010 = 4;
    if (madr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x1000A010 = (madr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x1000A010 = madr;
    }
    *(volatile int*)0x1000A020 = qwc;
    *(volatile int*)0x1000A000 = 257;
    if (flags & 2) {
        while (*(volatile int*)0x1000A000 & 0x100) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/dmautil", dma_sendVif0Normal);
#ifdef SKIP_ASM
/**
 * Starts a normal-mode VIF0 DMA (D0, 0x10008000) of @p qwc quadwords at @p madr with CHCR 0x100.
 *
 * An address above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad
 * form. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer to finish. No
 * caller.
 *
 * @param madr  the memory address
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D0 = VIF0 DMA channel).
extern "C" void dma_sendVif0Normal(unsigned int madr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x10008000 & 0x100) {
        }
    }
    if (madr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x10008010 = (madr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x10008010 = madr;
    }
    *(volatile int*)0x10008020 = qwc;
    *(volatile int*)0x10008000 = 0x100;
    if (flags & 2) {
        while (*(volatile int*)0x10008000 & 0x100) {
        }
    }
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_sendVif1Normal);
#ifdef SKIP_ASM
/**
 * Starts a normal-mode VIF1 DMA (D1, 0x10009000) of @p qwc quadwords from @p madr (CHCR 0x101, from memory).
 *
 * An address above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad
 * form. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer to finish. No
 * caller.
 *
 * @param madr  the source address
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D1 = VIF1 DMA channel).
extern "C" void dma_sendVif1Normal(unsigned int madr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
    if (madr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x10009010 = (madr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x10009010 = madr;
    }
    *(volatile int*)0x10009020 = qwc;
    *(volatile int*)0x10009000 = 257;
    if (flags & 2) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_receiveVif1Normal);
#ifdef SKIP_ASM
/**
 * Starts a normal-mode VIF1 DMA (D1, 0x10009000) of @p qwc quadwords to @p madr (CHCR 0x100, direction bit clear: to
 * memory).
 *
 * An address above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad
 * form. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer to finish. No
 * caller.
 *
 * @param madr  the memory address
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D1 = VIF1 DMA channel).
extern "C" void dma_receiveVif1Normal(unsigned int madr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
    if (madr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x10009010 = (madr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x10009010 = madr;
    }
    *(volatile int*)0x10009020 = qwc;
    *(volatile int*)0x10009000 = 0x100;
    if (flags & 2) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/dmautil", dma_copyToScratchpad);
#ifdef SKIP_ASM
/**
 * Copies @p qwc quadwords from main memory @p madr to scratchpad offset @p sadr by toSPR DMA (D9, 0x1000D400).
 *
 * SADR is @p sadr & 0x3FFF. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer
 * to finish. Callers: cPS2ScratchPad::claimAndLoadBuffer and scratchpad_loadSpareArea.
 *
 * @param madr  the main-memory source
 * @param sadr  the scratchpad destination
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
extern "C" void dma_copyToScratchpad(const void* madr, void* sadr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x1000D400 & 0x100) {
        }
    }
    *(volatile int*)0x1000D410 = (int)madr;
    *(volatile int*)0x1000D480 = (int)sadr & 0x3FFF;
    *(volatile int*)0x1000D420 = qwc;
    *(volatile int*)0x1000D400 = 0x100;
    if (flags & 2) {
        while (*(volatile int*)0x1000D400 & 0x100) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/dmautil", dma_copyFromScratchpad);
#ifdef SKIP_ASM
/**
 * Copies @p qwc quadwords from scratchpad offset @p sadr to main memory @p madr by fromSPR DMA (D8, 0x1000D000).
 *
 * SADR is @p sadr & 0x3FFF. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer
 * to finish. Callers: cPS2ScratchPad::flushBuffer and scratchpad_storeSpareArea.
 *
 * @param sadr  the scratchpad source
 * @param madr  the main-memory destination
 * @param qwc  the quadword count
 * @param flags  4: wait before; 2: wait after
 */
extern "C" void dma_copyFromScratchpad(const void* sadr, void* madr, int qwc, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x1000D000 & 0x100) {
        }
    }
    *(volatile int*)0x1000D010 = (int)madr;
    *(volatile int*)0x1000D080 = (int)sadr & 0x3FFF;
    *(volatile int*)0x1000D020 = qwc;
    *(volatile int*)0x1000D000 = 0x100;
    if (flags & 2) {
        while (*(volatile int*)0x1000D000 & 0x100) {
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/dmautil", dma_sendVif1Chain);
#ifdef SKIP_ASM
/**
 * Starts a chain-mode VIF1 DMA (D1) from the tag at @p tadr.
 *
 * An address above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad
 * form. QWC is zeroed; CHCR is 0x145 (chain, tag transfer) when @p flags & 1 is set, else 0x105. @p flags & 4 waits for
 * the channel to be idle first and @p flags & 2 waits for the transfer to finish. No caller.
 *
 * @param tadr  the first DMA tag
 * @param flags  1: transfer tags; 4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D1 = VIF1 DMA channel, chain mode via TADR).
extern "C" void dma_sendVif1Chain(unsigned int tadr, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
    if (tadr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x10009030 = (tadr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x10009030 = tadr;
    }
    *(volatile int*)0x10009020 = 0;
    if (flags & 1) {
        *(volatile int*)0x10009000 = 325;
    } else {
        *(volatile int*)0x10009000 = 261;
    }
    if (flags & 2) {
        while (*(volatile int*)0x10009000 & 0x100) {
        }
    }
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_sendGifChain);
#ifdef SKIP_ASM
/**
 * Starts a chain-mode GIF DMA (D2) from the tag at @p tadr after setting GIF_MODE to 4.
 *
 * An address above 0x6FFFFFFF (the scratchpad) is turned into (address & 0x3FF0) | 0x80000000, the DMA's scratchpad
 * form. CHCR is 0x144 (chain, tag transfer) when @p flags & 1 is set, else 0x104; unlike dma_sendVif1Chain it leaves QWC
 * alone. @p flags & 4 waits for the channel to be idle first and @p flags & 2 waits for the transfer to finish. Caller:
 * cPS2GraphicsMan::uploadImage.
 *
 * @param tadr  the first DMA tag
 * @param flags  1: transfer tags; 4: wait before; 2: wait after
 */
// PORT: PS2 hardware registers (D2 = GIF DMA channel, chain mode via TADR; GIF_MODE).
extern "C" void dma_sendGifChain(unsigned int tadr, int flags)
{
    if (flags & 4) {
        while (*(volatile int*)0x1000A000 & 0x100) {
        }
    }
    *(volatile int*)0x10003010 = 4;
    if (tadr > 0x6FFFFFFF) {
        *(volatile unsigned int*)0x1000A030 = (tadr & 0x3FF0) | 0x80000000;
    } else {
        *(volatile unsigned int*)0x1000A030 = tadr;
    }
    if (flags & 1) {
        *(volatile int*)0x1000A000 = 324;
    } else {
        *(volatile int*)0x1000A000 = 260;
    }
    if (flags & 2) {
        while (*(volatile int*)0x1000A000 & 0x100) {
        }
    }
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_setControllerEnable);
#ifdef SKIP_ASM
/**
 * Turns DMA on or off: sets or clears bit 0 of D_CTRL (0x1000E000).
 *
 * When enabling it also reads D_PCR (0x1000E020) and writes 1 to it. No caller.
 *
 * @param enable  non-zero to enable
 */
// PORT: PS2 hardware registers (0x1000E000 = D_CTRL, 0x1000E020 = D_PCR).
extern "C" void dma_setControllerEnable(int enable)
{
    if (enable != 0) {
        *(volatile unsigned int*)0x1000E000 |= 1;
        *(volatile int*)0x1000E020;
        *(volatile int*)0x1000E020 = 1;
        return;
    }
    *(volatile unsigned int*)0x1000E000 &= 0xFFFFFFFE;
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_rebaseChainRefs);
#ifdef SKIP_ASM
/**
 * Walks a DMA chain and rebases every ref tag's address onto @p chain, stopping after the ret tag.
 *
 * Tag ids: kDMATag_CNT (1) and kDMATag_RET (6) carry QWC quadwords of data, kDMATag_REF (3) points elsewhere. Likely
 * bug: ids 0, 2, 4, 5 and 7 (eDMATagID) do not advance the walk, so a chain containing one never ends. No caller.
 *
 * @param chain  the first tag of the chain
 * @return the address just past the ret tag's data
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Walks a DMA chain, rebasing REF tag addresses onto the chain start; returns the address past the RET tag.
extern "C" ulong* dma_rebaseChainRefs(ulong* chain)
{
    ulong* tagPtr = chain;
    int done = 0;

    do {
        ulong tag = *tagPtr;
        int id = (int)(tag >> 28) & 7;
        int addr = (int64_t)tag >> 32;
        int qwc = (int)tag & 0xFFFF;

        switch (id) {
        case kDMATag_REFE:
        case kDMATag_NEXT:
        case kDMATag_REFS:
        case kDMATag_CALL:
        case kDMATag_END:
            break;
        case kDMATag_CNT:
            tagPtr += 2;
            tagPtr += qwc * 2;
            break;
        case kDMATag_REF:
            *tagPtr = ((ulong)(unsigned int)((char*)chain + addr) << 32) | (*tagPtr & 0xFFFFFFFF);
            tagPtr += 2;
            break;
        case kDMATag_RET:
            tagPtr += 2;
            tagPtr += qwc * 2;
            done = 1;
            break;
        }
    } while (done == 0);
    return tagPtr;
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_flattenChain);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.


/**
 * Flattens a DMA chain in place into one block: copies the cnt payloads after the first quadword, replaces selected ref
 * tags, and writes the total size into the first tag.
 *
 * Ref tags pointing at @p addrA or @p addrB become a zero quadword; one pointing at @p addrC becomes the quadword
 * 0x3000000005000001 (low dword first). The ret tag and its data are copied last. The first tag keeps bits 16-31 of its
 * low word, gets the copied quadword count as QWC, and loses its address word. Tag ids: kDMATag_CNT (1) and kDMATag_RET
 * (6) carry QWC quadwords of data, kDMATag_REF (3) points elsewhere. Likely bug: ids 0, 2, 4, 5 and 7 (eDMATagID) do
 * not advance the walk, so a chain containing one never ends. A ref tag whose address matches none of the three leaves
 * the walk stuck the same way. No caller.
 *
 * @param buf  the chain, rewritten in place
 * @param addrA  a ref address to blank
 * @param addrB  a ref address to blank
 * @param addrC  the ref address to replace with the fixed quadword
 */
extern "C" void dma_flattenChain(char* buf, int addrA, int addrB, int addrC)
{
    char* dst = buf + 0x10;
    char* src = buf;
    int count = 0;
    int done = 0;
    ulong tag;

    while (done == 0) {
        tag = *(ulong*)src;
        int id = (int)(tag >> 28) & 7;
        int addr = (int64_t)tag >> 32;
        int qwc = (int)tag & 0xFFFF;

        switch (id) {
        case kDMATag_REFE:
        case kDMATag_NEXT:
        case kDMATag_REFS:
        case kDMATag_CALL:
        case kDMATag_END:
            break;
        case kDMATag_CNT: {
            int size = qwc << 4;
            src += 0x10;
            MEM_copy(dst, src, size);
            src += size;
            dst += size;
            count += qwc;
            break;
        }
        case kDMATag_REF:
            if (addr == addrA) {
                *(ulong*)dst = 0;
                count++;
                dst += 8;
                src += 0x10;
                *(ulong*)dst = 0;
                dst += 8;
            } else if (addr == addrB) {
                *(ulong*)dst = 0;
                count++;
                dst += 8;
                src += 0x10;
                *(ulong*)dst = 0;
                dst += 8;
            } else if (addr == addrC) {
                *(ulong*)dst = 0x3000000005000001;
                count++;
                src += 0x10;
                dst += 8;
                *(ulong*)dst = 0;
                dst += 8;
            }
            break;
        case kDMATag_RET:
            MEM_copy(dst, src, (qwc + 1) * 0x10);
            src += 0x10;
            dst += 0x10;
            src += qwc * 0x10;
            dst += qwc * 0x10;
            done = 1;
            break;
        }
    }

    tag = *(ulong*)buf;
    *(ulong*)buf = (tag & 0xFFFF0000) | (count & 0xFFFF);
}
#endif
//100%
INCLUDE_ASM("render/dmautil", dma_packChainCntBlocks);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Repacks a DMA chain in place: copies CNT payloads, blanks REF tags to addrA/addrB, rebases a REF to addrC, stops after RET.

/**
 * Rewrites a DMA chain in place as cnt blocks: copies the cnt payloads, blanks some ref tags and keeps the ref to @p
 * addrC as a rebased ref between blocks.
 *
 * Ref tags pointing at @p addrA or @p addrB become a zero quadword inside the current block. A ref to @p addrC closes
 * the block (its header becomes a cnt tag with the block's quadword count), is written as a ref with address @p buf +
 * @p addrC and the source tag's low word, and opens a new block header after it. At the ret tag the open block is
 * closed if non-empty and the ret tag with its data is copied. Tag ids: kDMATag_CNT (1) and kDMATag_RET (6) carry QWC
 * quadwords of data, kDMATag_REF (3) points elsewhere. Likely bug: ids 0, 2, 4, 5 and 7 (eDMATagID) do not advance the
 * walk, so a chain containing one never ends. A ref tag whose address matches none of the three leaves the walk stuck
 * the same way. No caller.
 *
 * @param buf  the chain, rewritten in place
 * @param addrA  a ref address to blank
 * @param addrB  a ref address to blank
 * @param addrC  the ref address kept as a block boundary
 */
extern "C" void dma_packChainCntBlocks(char* buf, int addrA, int addrB, int addrC)
{
    char* src = buf;
    char* dst = buf + 0x10;
    int count = 0;
    ulong* hdr = (ulong*)buf;
    int done = 0;

    while (done == 0) {
        ulong tag = *(ulong*)src;
        int id = (int)(tag >> 28) & 7;
        int addr = (int64_t)tag >> 32;
        int qwc = (int)tag & 0xFFFF;

        switch (id) {
        case kDMATag_REFE:
        case kDMATag_NEXT:
        case kDMATag_REFS:
        case kDMATag_CALL:
        case kDMATag_END:
            break;
        case kDMATag_CNT: {
            int size = qwc << 4;
            src += 0x10;
            MEM_copy(dst, src, size);
            src += size;
            dst += size;
            count += qwc;
            break;
        }
        case kDMATag_REF:
            if (addr == addrA || addr == addrB) {
                *(ulong*)dst = 0;
                count++;
                dst += 8;
                src += 0x10;
                *(ulong*)dst = 0;
                dst += 8;
            } else if (addr == addrC) {
                hdr[0] = count | 0x10000000;
                hdr[1] = 0;
                count = 0;
                *(ulong*)dst = ((ulong)(int)(buf + addr) << 32) | *(unsigned int*)src;
                src += 0x10;
                dst += 8;
                *(ulong*)dst = 0;
                dst += 8;
                hdr = (ulong*)dst;
                dst += 0x10;
            }
            break;
        case kDMATag_RET:
            if (count > 0) {
                hdr[0] = count | 0x10000000;
                hdr[1] = 0;
                count = 0;
            }
            MEM_copy(dst, src, (qwc + 1) * 0x10);
            src += 0x10;
            dst += 0x10;
            src += qwc * 0x10;
            dst += qwc * 0x10;
            done = 1;
            break;
        }
    }
}
#endif
