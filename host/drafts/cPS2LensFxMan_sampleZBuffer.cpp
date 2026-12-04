#include "minmax.h"   /* host: MinOf / MaxOf for g++'s <? / >? */
extern "C" unsigned int fptoui(float f);
extern "C" void FlushCache(int);
extern "C" int sceGsSyncPath(int mode, unsigned short timeout);
extern "C" void dma_sendGifNormal(unsigned int madr, int qwc, int flags);

/**
 * Measures how much of a lens-flare halo is visible by reading the depth buffer back from the GS.
 *
 * Converts the halo's rectangles to ints and its depth (mZDist) to the unsigned z threshold, builds a GS-to-host
 * transfer of the halo's sample rectangle (mZSRect) of the current z buffer in mTransferPacket, flushes the cache,
 * sends mFinishPacket and mTransferPacket over the GIF and reads the 24-bit samples back into mZBuffer through VIF1.
 * Then counts the samples inside mZRect and those at or below the threshold (unoccluded). When the count equals the
 * rectangle's area the visible fraction is stored through visibility; otherwise (a clipped rectangle) it stores
 * max((visible - area / 2) / (area / 2), 0).
 *
 * @param halo  the halo to test (On Tour cHalo& halo)
 * @param visibility  receives the visible fraction (On Tour float& value)
 * @return always 1
 */
// PORT: PS2 hardware registers (D1 = VIF1 DMA, D2 = GIF DMA, VIF1_STAT, GS CSR / BUSDIR).
int cPS2LensFxMan::sampleZBuffer(cHalo* halo, float* visibility)
{
    tRect* sampleRect = &halo->mZSRect;
    int sampleX = (int)halo->mZSRect.X;
    int sampleY = (int)halo->mZSRect.Y;
    int sampleW = (int)halo->mZSRect.W;
    int sampleH = (int)halo->mZSRect.H;
    int top = (int)halo->mZRect.Y;
    int left = (int)halo->mZRect.X;
    int width = (int)halo->mZRect.W;
    int height = (int)halo->mZRect.H;
    unsigned int zDist = fptoui(halo->mZDist);
    cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
    tDisplayMode* mode = &gm->DisplayModes[gm->CurrentDisplayMode];

    mFinishPacket[0] = 0x1000000000008001;  // GIFtag: NLOOP 1, EOP, NREG 1
    mFinishPacket[1] = 0xE;                 // A+D
    mFinishPacket[2] = 0;
    mFinishPacket[3] = 0x61;                // FINISH
    mTransferPacket[0] = 0x1000000000008004;  // GIFtag: NLOOP 4, EOP, NREG 1
    mTransferPacket[1] = 0xE;                 // A+D
    mTransferPacket[2] = (ulong)(unsigned int)(gm->mCurrentZBufferPage << 5) | ((ulong)(mode->mFrameWidth >> 6) << 16)
                       | ((ulong)(unsigned int)mode->mZBufferPSM << 24) | ((ulong)(unsigned int)mode->mZBufferPSM << 56);
    mTransferPacket[3] = 0x50;                // BITBLTBUF
    mTransferPacket[4] = (ulong)sampleX | ((ulong)sampleY << 16);
    mTransferPacket[5] = 0x51;                // TRXPOS
    mTransferPacket[6] = (ulong)sampleW | ((ulong)sampleH << 32);
    mTransferPacket[7] = 0x52;                // TRXREG
    mTransferPacket[8] = 1;                   // local -> host
    mTransferPacket[9] = 0x53;                // TRXDIR
    FlushCache(0);

    while (*(volatile int*)0x10009000 & 0x100) { // D1_CHCR.STR (VIF1)
    }
    while (*(volatile int*)0x1000A000 & 0x100) { // D2_CHCR.STR (GIF)
    }
    while (*(volatile int*)0x10003C00 & 0x1F000003) { // VIF1_STAT
    }
    while ((*(volatile ulong*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) { // GS CSR.FIFO empty
    }
    *(volatile ulong*)0x12001000 = 2; // CSR.FINISH
    sceGsSyncPath(0, 0);
    dma_sendGifNormal((unsigned int)mFinishPacket, 2, 6);
    while (!(*(volatile ulong*)0x12001000 & 2)) {
    }
    *(volatile ulong*)0x12001000 = 2;
    dma_sendGifNormal((unsigned int)mTransferPacket, 5, 6);
    *(volatile int*)0x10003C00 = 0x800000;   // VIF1_STAT.FDR: VIF1 -> memory
    *(volatile ulong*)0x12001040 = 1;        // BUSDIR: GS -> host
    *(volatile unsigned int*)0x10009010 = (unsigned int)mZBuffer;                       // D1_MADR
    *(volatile int*)0x10009020 = ((int)(sampleRect->W * sampleRect->H) * 3) >> 4;     // D1_QWC
    *(volatile int*)0x10009000 = 0x100;                                                 // D1_CHCR: start, to memory
    while (*(volatile int*)0x10009000 & 0x100) {
    }
    while (*(volatile int*)0x1000A000 & 0x100) {
    }
    while (*(volatile int*)0x10003C00 & 0x1F000003) {
    }
    while ((*(volatile ulong*)0x12001000 & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
    }
    *(volatile int*)0x10003C00 = 0;
    *(volatile ulong*)0x12001040 = 0;
    sceGsSyncPath(0, 0);

    float visible = 0.0f;
    float total = 0.0f;
    for (int y = 0; y < sampleH; y++) {
        for (int x = 0; x < sampleW; x++) {
            int sx = sampleX + x;
            int sy = sampleY + y;
            if (sx >= left && sx < left + width && sy >= top && sy < top + height) {
                unsigned char* sample = &mZBuffer[(y * sampleW + x) * 3];
                unsigned int z = sample[0] | (sample[1] << 8) | (sample[2] << 16);
                total += 1.0f;
                if (z <= zDist) {
                    visible += 1.0f;
                }
            }
        }
    }
    float area = halo->mZRect.W * halo->mZRect.H;
    float fraction;
    if (total == area) {
        fraction = visible / total;
    } else {
        // The denominator becomes half the zone (total is not needed past the test).
        total = area * 0.5f;
        fraction = (visible - total) / total;
        // PORT: g++'s >? (max.s); a max() on other compilers.
        fraction = MaxOf(fraction, 0.0f);
    }
    *visibility = fraction;
    return 1;
}
