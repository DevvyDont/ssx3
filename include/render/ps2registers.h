#ifndef RENDER_PS2REGISTERS_H
#define RENDER_PS2REGISTERS_H

#include "common.h"
#include "bx/math3d.h"

// The hardware's registers (EE User's Manual, GS User's Manual).
#define D1_CHCR (*(volatile int*)0x10009000)        // the DMA channel to VIF1
#define D1_MADR (*(volatile unsigned int*)0x10009010)
#define D1_QWC (*(volatile int*)0x10009020)
#define D1_TADR (*(volatile int*)0x10009030)
#define D2_CHCR (*(volatile int*)0x1000A000)        // to the GIF
#define D2_TADR (*(volatile int*)0x1000A030)
#define D8_CHCR (*(volatile int*)0x1000D000)        // out of the scratchpad
#define GIF_MODE (*(volatile int*)0x10003010)
#define VIF1_STAT (*(volatile int*)0x10003C00)
#define VIF1_FIFO (*(t4Vector*)0x10005000)
#define GS_CSR (*(volatile ulong*)0x12001000)
#define GS_PMODE (*(volatile ulong*)0x12000000)
#define GS_SMODE2 (*(volatile ulong*)0x12000020)
#define GS_DISPFB1 (*(volatile ulong*)0x12000070)
#define GS_DISPLAY1 (*(volatile ulong*)0x12000080)
#define GS_BGCOLOR (*(volatile ulong*)0x120000E0)
#define GS_BUSDIR (*(volatile ulong*)0x12001040)

enum {
    kCHCR_Start = 0x100,            // set while the channel is busy; alone, a plain transfer to memory
    kCHCR_ChainToGif = 0x105,       // start, follow the tags
    kCHCR_ChainToVif1 = 0x185,      // the same, and stop where a tag says so
    kGIFMODE_IMT = 4,               // images may be interrupted by the drawing
    kVIF1STAT_Busy = 0x1F000003,    // it has data left, or is at work
    kVIF1STAT_FDR = 0x800000,       // it takes data out of the GS, not for it
    kCSR_FINISH = 2,                // the GS has carried out a FINISH
    kCSR_VSINT = 8                  // a vertical blank has begun
};

// Sends quadwords to the GIF (render/dmautil.cpp).
extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags);

#endif // RENDER_PS2REGISTERS_H
