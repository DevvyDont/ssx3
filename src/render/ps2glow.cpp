#include "common.h"
#include "bx/bxutil.h"
#include "bx/math3d.h"
#include "bx/memory.h"
#include "render/bxps2tex.h"
#include "render/ps2graphicsman.h"
#include "render/ps2packet.h"
#include "render/ps2scratchpad.h"
#include "visualfx/visualeffectsman.h"
#include "vu0.h"

// Two effects over the whole picture of a view: the fog that goes by depth, and the glow of what is bright. Both draw
// the picture over itself, in strips of 32 pixels, which the GS does faster than one large rectangle.

//100%
INCLUDE_ASM("render/ps2glow", morton_spreadByte);
#ifdef SKIP_ASM
// Bit i of a byte goes to bit 2 * i.
extern "C" int morton_spreadByte(int value)
{
    int byte = value & 0xFF;
    int fours = (byte | (byte * 0x10)) & 0x0F0F;
    int twos = (fours | (fours * 4)) & 0x3333;
    return (twos | (twos * 2)) & 0x5555;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", morton_interleaveBytes);
#ifdef SKIP_ASM
extern "C" int morton_interleaveBytes(unsigned short evenValue, unsigned short oddValue)
{
    return morton_spreadByte(evenValue) | (morton_spreadByte(oddValue) << 1);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", buildDepthFogTable__15cPS2GraphicsManPii);
#ifdef SKIP_ASM
// What each view's table was built from, so that it is only built again when something has changed.
extern int cPS2GraphicsMan_sFogTableBuilt[2];
extern int cPS2GraphicsMan_sFogNearZ[2];
extern int cPS2GraphicsMan_sFogFarZ[2];
extern int cPS2GraphicsMan_sFogColour[2];
extern int cPS2GraphicsMan_sFogExponent[2];
extern float cPS2GraphicsMan_sFogDensity[2];

// e to the power x, for a small x: its Taylor series.
static inline float ExpTaylor(float x)
{
    float sum = x * 0.00019841273f;
    sum = (sum + 0.001388889f) * x;
    sum = (sum + 1.0f / 120.0f) * x;
    sum = (sum + 1.0f / 24.0f) * x;
    sum = (sum + 1.0f / 6.0f) * x;
    sum = (sum + 0.5f) * x;
    sum = (sum + 1.0f) * x;
    return sum + 1.0f;
}

static inline int ClampLow(int v, int lo, int hi)
{
    return v < lo ? lo : MinOf(v, hi);
}

static inline int ClampHigh(int v, int lo, int hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

// The fog for each value that a depth's high byte can have (they grow towards the viewer), as a palette of the fog's
// colour; the alpha is how much of the picture shows through. That is all of it up to the near plane, and from there to
// the far one it goes down evenly, or by e to the power of -d or of -d * d. The GS wants a palette's entries with bits
// 3 and 4 of the number swapped.
// FAKEMATCH: the dead `alpha = 0x80` in the last loop. It makes `alpha` live past the first loop, so that cse keeps the
// quotient's copy there; without it 99.02% (registers and that copy).
void cPS2GraphicsMan::buildDepthFogTable(int* table, int idx)
{
    tDepthFogInfo* fog = &mDepthFogInfo[idx];
    t4Vector nearPos = Mat4MulVec(&mViewScreenMatrix[idx], t4Vector(0.0f, 0.0f, fog->NearPlane, 1.0f));
    t4Vector farPos = Mat4MulVec(&mViewScreenMatrix[idx], t4Vector(0.0f, 0.0f, fog->FarPlane, 1.0f));
    Vec4ScaleInPlaceSplit(nearPos, 1.0f / nearPos.w);
    Vec4ScaleInPlaceSplit(farPos, 1.0f / farPos.w);
    int nearZ = ClampLow((int)nearPos.z >> 8, 0, 0xFF);
    int farZ = ClampLow((int)farPos.z >> 8, 0, 0xFF);
    int range = nearZ - farZ + 1;
    if (range <= 0) {
        range = 1;
    }
    int colour = (int)(fog->Colour.R * 255.0f) | ((int)(fog->Colour.G * 255.0f) << 8)
        | ((int)(fog->Colour.B * 255.0f) << 16);
    float invRange = 1.0f / (float)range;
    if (cPS2GraphicsMan_sFogTableBuilt[idx] != 0 && nearZ == cPS2GraphicsMan_sFogNearZ[idx] &&
        farZ == cPS2GraphicsMan_sFogFarZ[idx] && colour == cPS2GraphicsMan_sFogColour[idx] &&
        fog->Exponent == cPS2GraphicsMan_sFogExponent[idx] && fog->Density == cPS2GraphicsMan_sFogDensity[idx]) {
        return;
    }
    cPS2GraphicsMan_sFogTableBuilt[idx] = 1;
    cPS2GraphicsMan_sFogNearZ[idx] = nearZ;
    cPS2GraphicsMan_sFogFarZ[idx] = farZ;
    cPS2GraphicsMan_sFogColour[idx] = colour;
    cPS2ScratchPad* spr = SPRMan;
    cPS2GraphicsMan_sFogExponent[idx] = fog->Exponent;
    cPS2GraphicsMan_sFogDensity[idx] = fog->Density;
    int* palette = (int*)spr->claimBuffer(table, 256 * sizeof(int), 0);
    int alpha;
    switch (fog->Exponent) {
    case tDepthFogInfo::kFog_Linear:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            alpha = (((z > farZ ? z : farZ) - farZ) << 7) / range;
            palette[entry] = colour | (ClampHigh(alpha, 0, 0x80) << 24);
        }
        break;
    case tDepthFogInfo::kFog_Exp:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            float depth = -(fog->Density * 0.1f * (float)(nearZ - (z > farZ ? z : farZ) + 1) * invRange);
            palette[entry] = colour | ((int)(bracket(0.0f, ExpTaylor(depth), 1.0f) * 128.0f) << 24);
        }
        break;
    case tDepthFogInfo::kFog_Exp2:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            float depth = fog->Density * 0.1f * (float)(nearZ - (z > farZ ? z : farZ) + 1) * invRange;
            palette[entry] = colour | ((int)(bracket(0.0f, ExpTaylor(-(depth * depth)), 1.0f) * 128.0f) << 24);
        }
        break;
    }
    for (int z = nearZ; z < 256; z++) {
        alpha = 0x80;
        int entry = z & ~0x18;
        entry |= (z & 8) << 1;
        entry |= (z & 0x10) >> 1;
        palette[entry] = colour | (0x80 << 24);
    }
    spr->flushBuffer(256 * sizeof(int), 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writePaletteUpload__15cPS2GraphicsManPCviPPUl);
#ifdef SKIP_ASM
// Sends 16 by 16 colours to a block of the GS's memory.
void cPS2GraphicsMan::writePaletteUpload(const void* palette, int block, ulong** pp)
{
    *(quadword*)&(*pp)[0] = DMA_TAG(kDMATag_CNT, 6);
    (*pp)[2] = GIF_TAG(4, 0, 0, 0, kGIF_PACKED, 1);
    (*pp)[3] = kGIF_AD;
    (*pp)[4] = ((ulong)block << 32) | ((ulong)1 << 48);
    (*pp)[5] = kGS_BITBLTBUF;
    (*pp)[6] = 0;
    (*pp)[7] = kGS_TRXPOS;
    (*pp)[8] = ((ulong)16 << 32) | 16;
    (*pp)[9] = kGS_TRXREG;
    (*pp)[10] = 0;
    (*pp)[11] = kGS_TRXDIR;
    *(quadword*)&(*pp)[12] = GIF_TAG(64, 0, 0, 0, kGIF_IMAGE, 0);
    (*pp)[14] = ((ulong)(int)palette << 32) | DMA_TAG(kDMATag_REF, 64);
    (*pp)[15] = 0;
    *(quadword*)&(*pp)[16] = DMA_TAG(kDMATag_CNT, 2);
    (*pp)[18] = GIF_TAG(1, 0, 0, 0, kGIF_PACKED, 1);
    (*pp)[19] = kGIF_AD;
    (*pp)[20] = 0;
    (*pp)[21] = kGS_TEXFLUSH;
    *pp += 22;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", copyDepthFog__15cPS2GraphicsMani);
#ifdef SKIP_ASM
template <class T> static inline void assign(T& to, const T& from) { to = from; }     // a store, then a read

void cPS2GraphicsMan::copyDepthFog(int idx)
{
    tDepthFogInfo* fog = &mDepthFogInfo[idx];
    assign(fog->NearPlane, cDepthFog::m_NearPlane);
    assign(fog->FarPlane, cDepthFog::m_FarPlane);
    assign(fog->Exponent, cDepthFog::m_Exponent);
    assign(fog->Density, cDepthFog::m_Density);
    assign(fog->Colour, cDepthFog::m_Colour);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueDepthFogPass__15cPS2GraphicsManiPPUlT2);
#ifdef SKIP_ASM
// The fog's palette goes to the GS, the depth's high byte into the frame buffer's top bytes, which have no use, and the
// frame buffer is drawn over itself with those bytes looked up in the palette.
void cPS2GraphicsMan::queueDepthFogPass(int idx, ulong** draws, ulong** uploads)
{
    if (cDepthFog::m_Enable == 0) {
        return;
    }
    if (cDepthFog::m_OverrideWP != 0) {
        copyDepthFog(idx);
    }
    tDepthFogInfo* fog = &mDepthFogInfo[idx];
    if (fog->Density == 0.0f && fog->Exponent != tDepthFogInfo::kFog_Linear) {
        return;
    }
    int* table = depthFogTableArray[idx];
    buildDepthFogTable(table, idx);
    cPS2ScratchPad* spr = SPRMan;
    ulong* packet = spr->claimBuffer(*uploads, -1, 0);
    int slot = mTexMan->mMainHeap.allocBlock(0x400, tVRAMBlock::kNoOwner, 0, 0, 1);
    tVRAMBlock* block = &mTexMan->mMainHeap.mBlocks[slot];
    writePaletteUpload(table, block->mBlockAddr >> 8, &packet);
    *uploads = spr->flushBufferTo(packet, 4);
    packet = spr->claimBuffer(*uploads, -1, 0);
    int zBufferPage = mCurrentZBufferPage;
    int frameBufferPage = mCurrentFrameBufferPage;
    int height = GetScreenHeight();
    writeZToFrameCopy(idx, zBufferPage, frameBufferPage, height * 2, &packet);
    *uploads = spr->flushBufferTo(packet, 4);
    packet = spr->claimBuffer(*uploads, -1, 0);
    writeDepthFog(idx, block->mBlockAddr >> 8, &packet);
    *uploads = spr->flushBufferTo(packet, 4);
    mTexMan->mMainHeap.freeBlock(slot);
    mTexMan->appendFixedPacketRef(draws);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeZToFrameCopy__15cPS2GraphicsManiiiiPPUl);
#ifdef SKIP_ASM
// With both buffers taken for 16-bit ones, twice as high, the upper half of each 32 bits is the 8 pixels next to those
// of the lower half. Strips of 8 pixels go from the one to the other, and the mask lets the top byte through.
void cPS2GraphicsMan::writeZToFrameCopy(int idx, int zPage, int framePage, int height, ulong** pp)
{
    unsigned int full = 0x1000;
    int fbWidth = mFBWidth;
    int fbHeight = mFBHeight;
    int offsetX = ((full - GetScreenWidth()) >> 1) << 4;
    int offsetY = ((full - GetScreenHeight()) >> 1) << 4;
    int numStrips = fbWidth / 8;
    int zBufferPage = mCurrentZBufferPage;
    ulong* packet = *pp;
    packet += 2;
    packet[0] = GIF_TAG(numStrips * 2 + 11, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    unsigned int frameWidth = GetScreenWidth() >> 6;
    packet[2] = GS_FRAME(framePage, frameWidth, kGS_PSMCT16, 0x3FFF);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF((unsigned int)zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
    packet[7] = kGS_TEST_1;
    packet[8] = GS_XYOFFSET(offsetX, offsetY);
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = ((ulong)(fbWidth - 1) << 16) | ((ulong)(fbHeight * 2 - 1) << 48);
    packet[11] = kGS_SCISSOR_1;
    packet[12] = 0;
    packet[13] = kGS_TEXFLUSH;
    packet[14] = GS_TEXA(0x80);
    packet[15] = kGS_TEXA;
    packet[16] = 0;
    packet[17] = kGS_TEX1_1;
    unsigned int textureWidth = GetScreenWidth() >> 6;
    packet[18] = GS_TEX0(zPage << 5, textureWidth, kGS_PSMZ16, 10, 10, kGS_DECAL);
    packet[19] = kGS_TEX0_1;
    packet[20] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_TexelCoords;
    packet[21] = kGS_PRIM;
    packet[22] = GS_RGBAQ(0x80, 0x80, 0x80, 0x80, GS_Q_ONE);
    packet[23] = kGS_RGBAQ;
    packet += 24;
    for (int i = 0; i < numStrips; i += 2) {
        int x = i * 8 * 16;
        int left = offsetX + 8 * 16 + x;
        int right = offsetX + 16 * 16 + x;
        int uLeft = 8 + x;
        int uRight = 8 * 16 + 8 + x;
        packet[0] = GS_UV(uLeft, 8);
        packet[1] = kGS_UV;
        packet[2] = GS_XYZ(left, offsetY, 0);
        packet[3] = kGS_XYZ2;
        packet[4] = GS_UV(uRight, height * 16 + 8);
        packet[5] = kGS_UV;
        packet[6] = GS_XYZ(right, offsetY + height * 16, 0);
        packet[7] = kGS_XYZ2;
        packet += 8;
    }
    (*pp)[0] = DMA_TAG(kDMATag_CNT, (packet - *pp) / 2 - 1);
    (*pp)[1] = 0;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeDepthFog__15cPS2GraphicsManiiPPUl);
#ifdef SKIP_ASM
void cPS2GraphicsMan::writeDepthFog(int idx, int paletteBlock, ulong** pp)
{
    int x = mViewScissor[idx].x;
    int y = mViewScissor[idx].y;
    int width = mViewScissor[idx].w;
    int height = mViewScissor[idx].h;
    int offsetX = (((0x1000 - GetScreenWidth()) >> 1) + x) << 4;
    int offsetY = (((0x1000 - GetScreenHeight()) >> 1) + y) << 4;
    int stripX = x;
    int u = x;
    int bottom = y + height;
    int numStrips = width / 32;
    int framePage = mCurrentFrameBufferPage;
    int zBufferPage = mCurrentZBufferPage;
    ulong* packet = *pp;
    packet[0] = DMA_TAG(kDMATag_CNT, numStrips * 4 + 12);
    packet += 2;
    (*pp)[1] = 0;
    packet[0] = GIF_TAG(numStrips * 4 + 11, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_FRAME((unsigned int)framePage, GetScreenWidth() >> 6, kGS_PSMCT32, 0);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF((unsigned int)zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_GREATER);
    packet[7] = kGS_TEST_1;
    packet[8] = GS_XYOFFSET(offsetX, offsetY);
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = GS_ALPHA(kGSBlend_Dest, kGSBlend_Source, kGSBlend_SourceAlpha, kGSBlend_Source);
    packet[11] = kGS_ALPHA_1;
    packet[12] = 0;
    packet[13] = kGS_TEXFLUSH;
    packet[14] = (ulong)x | ((ulong)(x + width - 1) << 16) | ((ulong)y << 32) | ((ulong)(bottom - 1) << 48);
    packet[15] = kGS_SCISSOR_1;
    packet[16] = 0;
    packet[17] = kGS_TEX1_1;
    packet[18] = GS_TEX0((unsigned int)(framePage << 5), GetScreenWidth() >> 6, kGS_PSMT8H, 10, 10, kGS_DECAL)
        | GS_TEX0_PALETTE(paletteBlock) | GS_TEX0_LOAD_PALETTE;
    packet[19] = kGS_TEX0_1;
    packet[20] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_Blended | kGSPrim_TexelCoords;
    packet[21] = kGS_PRIM;
    packet[22] = GS_RGBAQ(0x80, 0x80, 0x80, 0x80, GS_Q_ONE);
    packet[23] = kGS_RGBAQ;
    packet += 24;
    for (int i = 0; i < numStrips; i++) {
        packet[0] = GS_UV(u * 16 + 8, y * 16 + 8);
        packet[1] = kGS_UV;
        packet[2] = GS_XYZ(offsetX + stripX * 16, offsetY + y * 16, 0xFFFF);
        packet[3] = kGS_XYZ2;
        packet[4] = GS_UV(u * 16 + 32 * 16 + 8, bottom * 16 + 8);
        packet[5] = kGS_UV;
        packet[6] = GS_XYZ(offsetX + stripX * 16 + 32 * 16, offsetY + bottom * 16, 0xFFFF);
        packet[7] = kGS_XYZ2;
        packet += 8;
        u += 32;
        stripX += 32;
    }
    writeWholeFrame(packet);
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeFogBlend__15cPS2GraphicsManiPPUl);
#ifdef SKIP_ASM
// The fog's colour alone, over the whole view. Unused.
void cPS2GraphicsMan::writeFogBlend(int idx, ulong** pp)
{
    tDepthFogInfo* fog = &mDepthFogInfo[idx];
    int x = mViewScissor[idx].x;
    int y = mViewScissor[idx].y;
    int width = mViewScissor[idx].w;
    int height = mViewScissor[idx].h;
    int offsetX = (((0x1000 - GetScreenWidth()) >> 1) + x) << 4;
    int offsetY = (((0x1000 - GetScreenHeight()) >> 1) + y) << 4;
    int numStrips = width / 32;
    int framePage = mCurrentFrameBufferPage;
    int zBufferPage = mCurrentZBufferPage;
    ulong* packet = *pp;
    packet += 2;
    packet[0] = GIF_TAG(numStrips * 2 + 7, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    unsigned int frameWidth = GetScreenWidth() >> 6;
    packet[2] = GS_FRAME((unsigned int)framePage, frameWidth, kGS_PSMCT32, 0);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF((unsigned int)zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_GREATER);
    packet[7] = kGS_TEST_1;
    packet[8] = GS_XYOFFSET(offsetX, offsetY);
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = GS_ALPHA(kGSBlend_Dest, kGSBlend_Source, kGSBlend_DestAlpha, kGSBlend_Source);
    packet[11] = kGS_ALPHA_1;
    packet[12] = kGSPrim_Sprite | kGSPrim_Blended;
    packet[13] = kGS_PRIM;
    packet[14] = GS_RGBAQ((int)(fog->Colour.R * 256.0f), (int)(fog->Colour.G * 256.0f), (int)(fog->Colour.B * 256.0f),
                          0x80, GS_Q_ONE);
    packet[15] = kGS_RGBAQ;
    packet += 16;
    int stripX = 0;
    for (int i = 0; i < numStrips; i++) {
        int left = offsetX + stripX * 16;
        packet[0] = GS_XYZ(left, offsetY, 0x7FFF);
        packet[1] = kGS_XYZ2;
        packet[2] = GS_XYZ(left + 32 * 16, offsetY + height * 16, 0x7FFF);
        packet[3] = kGS_XYZ2;
        packet += 4;
        stripX += 32;
    }
    (*pp)[0] = DMA_TAG(kDMATag_CNT, (packet - *pp) / 2 - 1);
    (*pp)[1] = 0;
    writeWholeFrame(packet);
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueOffsetBlur__15cPS2GraphicsManiiiiiiifiiiiPPUl);
#ifdef SKIP_ASM
static inline void writeTextureStrip(ulong*& packet, int uLeft, int vTop, int uRight, int vBottom, int left, int right,
                                     int bottom)
{
    packet[0] = GS_UV(uLeft, vTop);
    packet[1] = kGS_UV;
    packet[2] = GS_XYZ(left, 0, 0);
    packet[3] = kGS_XYZ2;
    packet[4] = GS_UV(uRight, vBottom);
    packet[5] = kGS_UV;
    packet[6] = GS_XYZ(right, bottom, 0);
    packet[7] = kGS_XYZ2;
    packet += 8;
}

// Draws a part of a texture to another place, of another size; up to four times, moved by @p offset (in sixteenths of a
// texel) to each corner, with an even share of the intensity each.
void cPS2GraphicsMan::queueOffsetBlur(int tbp, int texWidth, int srcU, int srcV, int srcWidth, int srcHeight, int fbp,
                                      float intensity, int width, int height, int offset, int passes, ulong** uploads)
{
    int uStart = (srcU << 4) + 8 + offset;
    int du = ((srcU + srcWidth) << 4) + 8 - offset - uStart;
    int vStart = (srcV << 4) + 8 + offset;
    int vEnd = ((srcV + srcHeight) << 4) + 8 - offset;
    int numStrips = width / 32;
    cPS2ScratchPad* spr = SPRMan;
    int zBufferPage = mCurrentZBufferPage;
    int right = width << 4;
    int x0;
    int x1;
    ulong* packet = spr->claimBuffer(*uploads, -1, 0);
    int grey = (int)(intensity / (float)passes);
    int frameWidth = width / 64;
    if (frameWidth <= 0) frameWidth = 1;
    int tbw = texWidth / 64;
    if (tbw <= 0) tbw = 1;
    packet[0] = DMA_TAG(kDMATag_CNT, numStrips * 4 * passes + 14);
    packet[1] = 0;
    packet += 2;
    packet[0] = GIF_TAG(numStrips * 4 * passes + 13, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_FRAME(fbp >> 5, frameWidth, kGS_PSMCT24, 0xFF000000);
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF(zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
    packet[7] = kGS_TEST_1;
    packet[8] = 0;
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = GS_ALPHA_FIX(kGSBlend_Source, kGSBlend_Zero, kGSBlend_Dest, 0x80);
    packet[11] = kGS_ALPHA_1;
    packet[12] = 0;
    packet[13] = kGS_TEXFLUSH;
    packet[14] = ((ulong)(width - 1) << 16) | ((ulong)(height - 1) << 48);
    packet[15] = kGS_SCISSOR_1;
    packet[16] = GS_TEX1_SMOOTH;
    packet[17] = kGS_TEX1_1;
    packet[18] = GS_TEX0(tbp, tbw, kGS_PSMCT24, 10, 10, kGS_MODULATE);
    packet[19] = kGS_TEX0_1;
    packet[20] = GS_CLAMP_REGION(srcU, srcU + srcWidth - 1, srcV, srcV + srcHeight - 1);
    packet[21] = kGS_CLAMP_1;
    packet += 22;
    packet[0] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_TexelCoords;
    packet[1] = kGS_PRIM;
    packet[2] = GS_RGBAQ(grey, grey, grey, 0x80, GS_Q_ONE);
    packet[3] = kGS_RGBAQ;
    packet += 4;
    *uploads = spr->flushBufferTo(packet, 4);

    packet = spr->claimBuffer(*uploads, -1, 0);
    x1 = 32 * 16;
    x0 = 0;
    for (int i = 0; i < numStrips; i++) {
        int uLeft = uStart + x0 * du / right;
        int uRight = uStart + x1 * du / right;
        writeTextureStrip(packet, uLeft - offset, vStart - offset, uRight - offset, vEnd - offset, x0, x1,
                          height << 4);
        x0 += 32 * 16;
        x1 = (x1 + 32 * 16 < right) ? x1 + 32 * 16 : right;
    }
    packet[0] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_Blended | kGSPrim_TexelCoords;  // and more is added
    packet[1] = kGS_PRIM;
    packet += 2;
    *uploads = spr->flushBufferTo(packet, 4);
    if (passes < 2) {
        return;
    }
    packet = spr->claimBuffer(*uploads, -1, 0);
    x1 = 32 * 16;
    x0 = 0;
    for (int i = 0; i < numStrips; i++) {
        int uLeft = uStart + x0 * du / right;
        int uRight = uStart + x1 * du / right;
        writeTextureStrip(packet, uLeft + offset, vStart + offset, uRight + offset, vEnd + offset, x0, x1,
                          height << 4);
        x0 += 32 * 16;
        x1 = (x1 + 32 * 16 < right) ? x1 + 32 * 16 : right;
    }
    *uploads = spr->flushBufferTo(packet, 4);
    if (passes < 3) {
        return;
    }
    packet = spr->claimBuffer(*uploads, -1, 0);
    x1 = 32 * 16;
    x0 = 0;
    for (int i = 0; i < numStrips; i++) {
        int uLeft = uStart + x0 * du / right;
        int uRight = uStart + x1 * du / right;
        writeTextureStrip(packet, uLeft + offset, vStart - offset, uRight + offset, vEnd - offset, x0, x1,
                          height << 4);
        x0 += 32 * 16;
        x1 = (x1 + 32 * 16 < right) ? x1 + 32 * 16 : right;
    }
    *uploads = spr->flushBufferTo(packet, 4);
    if (passes < 4) {
        return;
    }
    packet = spr->claimBuffer(*uploads, -1, 0);
    x0 = 0;
    x1 = 32 * 16;
    for (int i = 0; i < numStrips; i++) {
        int uLeft = uStart + x0 * du / right;
        int uRight = uStart + x1 * du / right;
        writeTextureStrip(packet, uLeft - offset, vStart + offset, uRight - offset, vEnd + offset, x0, x1,
                          height << 4);
        x0 += 32 * 16;
        x1 = (x1 + 32 * 16 < right) ? x1 + 32 * 16 : right;
    }
    *uploads = spr->flushBufferTo(packet, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueGreySubtract__15cPS2GraphicsManiiiiiPPUl);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// What is not brighter than the grey goes black, the rest is multiplied: 128 is as it is.
void cPS2GraphicsMan::queueGreySubtract(int fbp, int width, int height, int grey, int scale, ulong** uploads)
{
    int numStrips = width / 32;
    int step = (width / numStrips) << 4;
    cPS2ScratchPad* spr = SPRMan;
    ulong* packet = spr->claimBuffer(*uploads, -1, 0);
    int frameWidth = width / 64;
    if (frameWidth <= 0) frameWidth = 1;
    packet[0] = DMA_TAG(kDMATag_CNT, numStrips * 2 + 7);
    packet[1] = 0;
    packet += 2;
    packet[0] = GIF_TAG(numStrips * 2 + 6, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    packet[2] = GS_FRAME(fbp >> 5, frameWidth, kGS_PSMCT24, 0xFF000000);
    packet[3] = kGS_FRAME_1;
    packet[4] = 0;
    packet[5] = kGS_XYOFFSET_1;
    packet[6] = GS_ALPHA_FIX(kGSBlend_Dest, kGSBlend_Source, kGSBlend_Zero, scale);
    packet[7] = kGS_ALPHA_1;
    packet[8] = 0;
    packet[9] = kGS_TEXFLUSH;
    packet += 10;
    packet[0] = kGSPrim_Sprite | kGSPrim_Blended | kGSPrim_TexelCoords;
    packet[1] = kGS_PRIM;
    packet[2] = GS_RGBAQ(grey, grey, grey, 0x80, GS_Q_ONE);
    packet[3] = kGS_RGBAQ;
    packet += 4;
    int left = 0;
    int right = step;
    for (int i = 0; i < numStrips; i++) {
        packet[0] = GS_XYZ(left, 0, 0);
        packet[1] = kGS_XYZ2;
        packet[2] = GS_XYZ(right, height << 4, 0);
        packet[3] = kGS_XYZ2;
        left += step;
        right += step;
        packet += 4;
    }
    *uploads = spr->flushBufferTo(packet, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueTextureAdd__15cPS2GraphicsManiiiiiiiiiiPPUl);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Adds a texture to a rectangle of the picture, which is multiplied first: 128 is as it is.
void cPS2GraphicsMan::queueTextureAdd(int tbp, int texWidth, int texHeight, int fbp, int x, int y, int width,
                                      int height, int grey, int scale, ulong** uploads)
{
    int numStrips = width / 32;
    int step = (texWidth / numStrips) << 4;
    cPS2ScratchPad* spr = SPRMan;
    int zBufferPage = mCurrentZBufferPage;
    ulong* packet = spr->claimBuffer(*uploads, -1, 0);
    packet[0] = DMA_TAG(kDMATag_CNT, numStrips * 4 + 13);
    packet[1] = 0;
    packet += 2;
    packet[0] = GIF_TAG(numStrips * 4 + 12, 0, 0, 0, kGIF_PACKED, 1);
    packet[1] = kGIF_AD;
    ulong frame = fbp >> 5;
    ulong* frameWord = packet + 2;
    if (GetScreenWidth() >> 6) {
        frame = frame | ((ulong)(GetScreenWidth() >> 6) << 16) | 0xFF00000001000000;    // as GS_FRAME below, by hand
    } else {
        frame = frame | 0xFF00000001010000;
    }
    *frameWord = frame;
    int tbw = texWidth / 64;
    if (tbw <= 0) tbw = 1;
    packet[3] = kGS_FRAME_1;
    packet[4] = GS_ZBUF(zBufferPage, kGS_PSMCT24, 1);
    packet[5] = kGS_ZBUF_1;
    packet[6] = GS_TEST_DEPTH(kGS_ZTST_ALWAYS);
    packet[7] = kGS_TEST_1;
    packet[8] = 0;
    packet[9] = kGS_XYOFFSET_1;
    packet[10] = GS_ALPHA_FIX(kGSBlend_Dest, kGSBlend_Zero, kGSBlend_Source, scale);
    packet[11] = kGS_ALPHA_1;
    packet[12] = 0;
    packet[13] = kGS_TEXFLUSH;
    packet[14] = GS_SCISSOR_RECT(x, y, width, height);
    packet[15] = kGS_SCISSOR_1;
    packet[16] = GS_TEX1_SMOOTH;
    packet[17] = kGS_TEX1_1;
    packet[18] = GS_TEX0(tbp, tbw, kGS_PSMCT24, 10, 10, kGS_MODULATE);
    packet[19] = kGS_TEX0_1;
    packet[20] = GS_CLAMP_REGION(0, texWidth - 1, 0, texHeight - 1);
    packet[21] = kGS_CLAMP_1;
    packet[22] = kGSPrim_Sprite | kGSPrim_Textured | kGSPrim_Blended | kGSPrim_TexelCoords;
    packet[23] = kGS_PRIM;
    packet[24] = GS_RGBAQ(grey, grey, grey, grey, GS_Q_ONE);
    packet[25] = kGS_RGBAQ;
    packet += 26;
    int uLeft = 8;
    int uRight = step + 8;
    int left = x << 4;
    for (int i = 0; i < numStrips; i++) {
        packet[0] = GS_UV(uLeft, 0);
        packet[1] = kGS_UV;
        packet[2] = GS_XYZ(left, y << 4, 0);
        packet[3] = kGS_XYZ2;
        packet[4] = GS_UV(uRight, texHeight << 4);
        packet[5] = kGS_UV;
        packet[6] = GS_XYZ(left + 32 * 16, (y + height) << 4, 0);
        packet[7] = kGS_XYZ2;
        left += 32 * 16;
        uLeft += step;
        uRight += step;
        packet += 8;
    }
    *uploads = spr->flushBufferTo(packet, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", copyLightGlow__15cPS2GraphicsMani);
#ifdef SKIP_ASM
void cPS2GraphicsMan::copyLightGlow(int idx)
{
    tLightGlowInfo* glow = &mLightGlowInfo[idx];
    assign(glow->MinIntensity, cLightGlow::m_PS2MinIntensity);
    assign(glow->ModIntensity, cLightGlow::m_PS2ModIntensity);
    assign(glow->CopyIntensity, cLightGlow::m_PS2CopyIntensity);
    assign(glow->FrameSrcScale, cLightGlow::m_PS2FrameSrcScale);
    assign(glow->FrameDstScale, cLightGlow::m_PS2FrameDstScale);
    assign(glow->IntensityTex2, cLightGlow::m_PS2IntensityTex2);
    assign(glow->IntensityTex3, cLightGlow::m_PS2IntensityTex3);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueLightGlowPass__15cPS2GraphicsManiPPUlT2);
#ifdef SKIP_ASM
// The view goes, small, into the depth buffer's top bytes; what is not bright is taken off it, and it is added to the
// picture four times, each time half as large and blurred again.
void cPS2GraphicsMan::queueLightGlowPass(int idx, ulong** draws, ulong** uploads)
{
    if (cLightGlow::m_Enable == 0) {
        return;
    }
    if (cLightGlow::m_OverrideWP != 0) {
        copyLightGlow(idx);
    }
    tLightGlowInfo* glow = &mLightGlowInfo[idx];
    int intensities[4] = {
        (int)(cLightGlow::m_PS2IntensityTex0 * 127.5f),
        (int)(cLightGlow::m_PS2IntensityTex1 * 127.5f),
        (int)(glow->IntensityTex2 * 127.5f),
        (int)(glow->IntensityTex3 * 127.5f),
    };
    if (intensities[3] == 0 && intensities[2] == 0 && intensities[1] == 0 && intensities[0] == 0) {
        return;
    }
    int buffer0 = mCurrentZBufferPage << 5;
    int buffers[2];
    buffers[0] = buffer0;
    buffers[1] = buffer0 + 0x400;
    int offset = (int)(cLightGlow::m_PS2JitterTex * 16.0f);
    int buffer = buffer0;
    int height = 1 << cLightGlow::m_PS2CaptureSize;
    int width = height;
    int x = mViewScissor[idx].x;
    int y = mViewScissor[idx].y;
    int viewWidth = mViewScissor[idx].w;
    int framePage = mCurrentFrameBufferPage;
    int viewHeight = mViewScissor[idx].h;
    int screenWidth = GetScreenWidth();
    int frameBlock = framePage << 5;
    queueOffsetBlur(frameBlock, screenWidth, x, y, viewWidth, viewHeight, buffer, glow->FrameSrcScale * 127.5f, width,
                    height, 0, 1, uploads);
    queueGreySubtract(buffer, width, height, (int)(glow->MinIntensity * 127.5f),
                      (int)(cLightGlow::m_PS2ModIntensity * 127.5f), uploads);
    for (int i = 0; i < 3; i++) {
        if (intensities[i] != 0) {
            queueTextureAdd(buffer, width, height, frameBlock, x, y, viewWidth, viewHeight, intensities[i],
                            (int)(glow->FrameDstScale * 127.5f), uploads);
        }
        int lastBuffer = buffer;
        int lastWidth = width;
        int lastHeight = height;
        buffer = buffers[(i + 1) & 1];
        width >>= 1;
        height >>= 1;
        queueOffsetBlur(lastBuffer, lastWidth, 0, 0, lastWidth, lastHeight, buffer, glow->CopyIntensity * 127.5f, width,
                        height, offset, 4, uploads);
    }
    if (intensities[3] != 0) {
        queueTextureAdd(buffer, width, height, frameBlock, x, y, viewWidth, viewHeight, intensities[3],
                        (int)(glow->FrameDstScale * 127.5f), uploads);
    }
    ulong* packet = UNCACHED(*uploads);
    unsigned int full = 0x1000;
    int offsetX = ((full - GetScreenWidth()) >> 1) << 4;
    int offsetY = ((full - GetScreenHeight()) >> 1) << 4;
    packet[0] = DMA_TAG(kDMATag_CNT, 3);
    packet[1] = 0;
    packet[2] = GIF_TAG(2, 1, 0, 0, kGIF_PACKED, 1);
    packet[3] = kGIF_AD;
    packet[4] = GS_FRAME(framePage, GetScreenWidth() >> 6, kGS_PSMCT32, 0);
    packet[5] = kGS_FRAME_1;
    packet[6] = GS_XYOFFSET(offsetX, offsetY);
    packet[7] = kGS_XYOFFSET_1;
    packet += 8;
    *uploads = PHYSICAL(packet);
    mTexMan->appendFixedPacketRef(draws);
}
#endif
