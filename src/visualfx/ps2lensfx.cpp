#include "common.h"
#include "bx/memnew.h"
#include "minmax.h"
#include "render/ps2graphicsman.h"
#include "render/ps2packet.h"
#include "render/ps2registers.h"
#include "sce/eekernel.h"
#include "sce/libgraph.h"
#include "visualfx/ps2lensfx.h"

//99.23%
INCLUDE_ASM("visualfx/ps2lensfx", cLensFxMan_construct__Fv);
#ifdef SKIP_ASM
cLensFxMan* cLensFxMan_construct()
{
    return new ("LensFX", 0, 0) cPS2LensFxMan;
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2lensfx", __13cPS2LensFxMan);
#ifdef SKIP_ASM
cPS2LensFxMan::cPS2LensFxMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2lensfx", _$_13cPS2LensFxMan);
#ifdef SKIP_ASM
cPS2LensFxMan::~cPS2LensFxMan()
{
}
#endif

//100%
INCLUDE_ASM("visualfx/ps2lensfx", sampleZBuffer__13cPS2LensFxManP5cHaloPf);
#ifdef SKIP_ASM
// Waits until the GS has nothing left to do.
static inline void waitForGS()
{
    while (D1_CHCR & kCHCR_Start) {
    }
    while (D2_CHCR & kCHCR_Start) {
    }
    while (VIF1_STAT & kVIF1STAT_Busy) {
    }
    while ((GS_CSR & kGS_CSR_FIFO_MASK) != kGS_CSR_FIFO_EMPTY) {
    }
}

// Reads back the depth around the halo, as far as it is drawn, and counts how many of the points in the halo's
// rectangle are behind it (nearer is larger). When a part of it is off the screen, half of it must be to be seen before
// any of it counts.
int cPS2LensFxMan::sampleZBuffer(cHalo* halo, float* visibility)
{
    tRect* sampleRect = &halo->mZSRect;
    int sampleX = (int)halo->mZSRect.X;
    int sampleY = (int)halo->mZSRect.Y;
    int sampleW = (int)halo->mZSRect.W;
    int sampleH = (int)halo->mZSRect.H;
    int left = (int)halo->mZRect.X;
    int top = (int)halo->mZRect.Y;
    int width = (int)halo->mZRect.W;
    int height = (int)halo->mZRect.H;
    unsigned int zDist = (unsigned int)halo->mZDist;
    cPS2GraphicsMan* gm = cGraphicsMan_TheGraphicsMan;
    tDisplayMode* mode = &gm->DisplayModes[gm->CurrentDisplayMode];

    mFinishPacket[0] = GIF_TAG(1, 1, 0, 0, kGIF_PACKED, 1);
    mFinishPacket[1] = kGIF_AD;
    mFinishPacket[2] = 0;
    mFinishPacket[3] = kGS_FINISH;
    mTransferPacket[0] = GIF_TAG(4, 1, 0, 0, kGIF_PACKED, 1);
    mTransferPacket[1] = kGIF_AD;
    mTransferPacket[2] = (ulong)(unsigned int)(gm->mCurrentZBufferPage << 5) | ((ulong)(mode->mFrameWidth >> 6) << 16)
                       | ((ulong)(unsigned int)mode->mZBufferPSM << 24)
                       | ((ulong)(unsigned int)mode->mZBufferPSM << 56);
    mTransferPacket[3] = kGS_BITBLTBUF;
    mTransferPacket[4] = (ulong)sampleX | ((ulong)sampleY << 16);
    mTransferPacket[5] = kGS_TRXPOS;
    mTransferPacket[6] = (ulong)sampleW | ((ulong)sampleH << 32);
    mTransferPacket[7] = kGS_TRXREG;
    mTransferPacket[8] = 1;                   // out of the GS
    mTransferPacket[9] = kGS_TRXDIR;
    FlushCache(0);

    waitForGS();
    GS_CSR = kCSR_FINISH;
    sceGsSyncPath(0, 0);
    dma_sendGifNormal((unsigned int)mFinishPacket, 2, 6);
    while (!(GS_CSR & kCSR_FINISH)) {
    }
    GS_CSR = kCSR_FINISH;
    dma_sendGifNormal((unsigned int)mTransferPacket, 5, 6);
    VIF1_STAT = kVIF1STAT_FDR;
    GS_BUSDIR = 1;
    D1_MADR = (unsigned int)mZBuffer;
    D1_QWC = ((int)(sampleRect->W * sampleRect->H) * 3) >> 4;     // three bytes a point
    D1_CHCR = kCHCR_Start;
    waitForGS();
    VIF1_STAT = 0;
    GS_BUSDIR = 0;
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
        total = area * 0.5f;
        fraction = (visible - total) / total;
        fraction = MaxOf(fraction, 0.0f);
    }
    *visibility = fraction;
    return 1;
}
#endif
