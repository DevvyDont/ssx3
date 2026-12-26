#ifndef RENDER_PS2DMABUFFER_H
#define RENDER_PS2DMABUFFER_H

#include "bx/math3d.h"
#include "render/ps2packet.h"

// Writes a packet whose sizes are not known in advance: a begin leaves room for its tag, and the end counts what was
// written since and fills the tag in. A direct block holds GS registers, an unpack data for VU1. (The class is named
// after EA's file; it is built in the scratchpad.)
struct cPS2DMABuffer {
    enum { kOpen_Unpack = 1, kOpen_Direct = 2, kOpen_GifTag = 4 };

    ulong* mCursor;                 // 0x00
    ulong* mDmaTag;                 // 0x04  what is open, by its tag
    ulong* mVifCode;                // 0x08
    ulong* mGifTag;                 // 0x0C
    int unk_10[2];                  // 0x10
    int mCycleLength;               // 0x18  how UNPACK spreads the data: of so many quadwords
    int mWriteLength;               // 0x1C  so many are written
    int mFormat;                    // 0x20  an eVIFUnpackFormat
    int mVUAddress;                 // 0x24
    int mDoubleBuffer;              // 0x28  nonzero: the address is in the half of VU1's memory being filled
    unsigned int mOpen;             // 0x2C

    void beginPacket(ulong* memory)
    {
        ulong* tag = UNCACHED(memory);
        mOpen = 0;
        mDmaTag = tag;
        mCursor = tag + 2;
        mCycleLength = 1;
        mWriteLength = 1;
        mFormat = kVIF_UNPACK_V4_32;
        mVUAddress = 0;
    }

    // Closes the packet and returns where it ends.
    ulong* endPacket()
    {
        mDmaTag[0] = DMA_TAG(kDMATag_CNT, (mCursor - mDmaTag) / 2 - 1);
        mDmaTag[1] = 0;
        ulong* end = mCursor;
        mCursor = 0;
        return PHYSICAL(end);
    }

    // Lets VU1 and what it draws finish first.
    void addFlush()
    {
        mCursor[0] = 0;
        mCursor[1] = VIF_PAIR(0, VIF_CODE(kVIF_FLUSH, 0, 0));
        mCursor += 2;
    }

    void beginRegisters()
    {
        mOpen = kOpen_Direct | kOpen_GifTag;
        ulong* cursor = mCursor;
        mVifCode = cursor;
        mGifTag = cursor + 2;
        mCursor = cursor + 4;
    }

    void addRegister(ulong value, ulong reg)
    {
        mCursor[0] = value;
        mCursor[1] = reg;
        mCursor += 2;
    }

    void endRegisters()
    {
        mOpen &= ~kOpen_GifTag;
        mGifTag[0] = (ulong)(((int)mCursor - (int)mGifTag - 16) / 16 | 0x8000) | ((ulong)1 << 60);
        mGifTag[1] = kGIF_AD;
        int size = (int)mCursor - (int)mVifCode;
        mVifCode[0] = 0;
        mVifCode[1] = VIF_PAIR(0, VIF_DIRECT((size - 16) / 16 & 0xFF));
        mOpen = 0;
    }

    void beginUnpack(int vuAddress)
    {
        mOpen = kOpen_Unpack;
        ulong* cursor = mCursor;
        mVUAddress = vuAddress;
        mVifCode = cursor;
        mCursor = cursor + 2;
        mDoubleBuffer = 0;
    }

    void addQuad(const t4Vector& quad)
    {
        *(t4Vector*)mCursor = quad;
        mCursor += 2;
    }

    void endUnpack()
    {
        mOpen = 0;
        int size = (int)mCursor - (int)mVifCode;
        mVifCode[0] = VIF_PAIR(0, VIF_PACK_EVENLY);
        int count = (size - 16) / 16 & 0xFF;
        ulong* unpack = mVifCode + 1;
        *unpack = (ulong)(mVUAddress | (mDoubleBuffer ? VIF_DOUBLE_BUFFER : 0) | count << 16 | 0x6C000000) << 32;
    }
};

#endif // RENDER_PS2DMABUFFER_H
