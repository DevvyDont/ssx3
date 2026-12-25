#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "render/bxps2tex.h"
#include "visualfx/transitionman.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/math3d.h"
#include "ui/uithing.h"
#include "render/particle.h"
#include "render/ps2graphicsman.h"
#include "render/ps2gridmesh.h"
#include "render/ps2scratchpad.h"
#include "bx/memory.h"
#include "visualfx/visualeffectsman.h"

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("render/ps2glow", morton_spreadByte);
#ifdef SKIP_ASM
/**
 * Spreads the low 8 bits of @p value to the even bit positions (bit i goes to bit 2i).
 *
 * @param value  the value whose low byte is spread
 * @return the spread value, at most 0x5555
 */
extern "C" int morton_spreadByte(int value) {
    int temp_2;
    int temp_2_2;
    int temp_2_3;

    temp_2_2 = value & 0xFF;
    temp_2_3 = (temp_2_2 | (temp_2_2 * 0x10)) & 0xF0F;
    temp_2 = (temp_2_3 | (temp_2_3 * 4)) & 0x3333;
    return (temp_2 | (temp_2 * 2)) & 0x5555;
}
#endif
//100%
INCLUDE_ASM("render/ps2glow", morton_interleaveBytes);
#ifdef SKIP_ASM
/**
 * Interleaves the low bytes of two values into a 16-bit Morton code.
 *
 * Returns morton_spreadByte(@p evenValue) | (morton_spreadByte(@p oddValue) << 1). No caller.
 *
 * @param evenValue  the value whose bits go to the even positions
 * @param oddValue  the value whose bits go to the odd positions
 * @return the interleaved 16-bit code
 */
extern "C" int morton_interleaveBytes(unsigned short evenValue, unsigned short oddValue)
{
    return morton_spreadByte(evenValue) | (morton_spreadByte(oddValue) << 1);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", func_0036A428);
#ifdef SKIP_ASM
// A view's depth-fog settings, an entry of cPS2GraphicsMan::mDepthFogEntries (copyDepthFog fills it).
struct sDepthFog_A428 {
    float nearPlane;    // 0x0
    float farPlane;     // 0x4
    int exponent;       // 0x8: an eFogCurve_A428
    float density;      // 0xC
    float alpha;        // 0x10
    float r, g, b;      // 0x14
};

enum eFogCurve_A428 { kFogLinear = 0, kFogExp = 1, kFogExp2 = 2 };

// What each view's table was last built from, so that it is only rebuilt when something changed (names ours).
extern int sFogTableBuilt_A428[2] __asm__("D_004A41A8");
extern int sFogNearZ_A428[2] __asm__("D_004A5A28");
extern int sFogFarZ_A428[2] __asm__("D_004A5A30");
extern int sFogColour_A428[2] __asm__("D_004A5A38");
extern int sFogExponent_A428[2] __asm__("D_004A5A40");
extern float sFogDensity_A428[2] __asm__("D_004A5A48");

static inline int ClampLow_A428(int v, int lo, int hi)
{
    return v < lo ? lo : MinOf(v, hi);
}

static inline int ClampHigh_A428(int v, int lo, int hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

static inline float ClampF_A428(float v, float lo, float hi)
{
    return v >= lo ? MinOf(v, hi) : lo;
}

/** e to the power @p x for a small x, by its Taylor series up to x^7. */
static inline float ExpTaylor_A428(float x)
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

/**
 * Fills view @p idx's fog table: for each of the 256 values of a depth's high byte, the fog's colour, and as alpha how
 * much of the picture shows through it (0 to 0x80).
 *
 * The near and the far plane go through the view's matrix to a depth byte each. Depths grow towards the viewer: at the
 * near plane and beyond, nothing is fogged. From there to the far plane the alpha follows the entry's curve: linear,
 * exp(-d) or exp(-d * d). The table is a CLUT, whose entries the GS wants with bits 3 and 4 of the index swapped. Does
 * nothing when the view's table was already built from the same settings.
 *
 * @param vself  the cPS2GraphicsMan
 * @param table  the table, 0x400 bytes, written through the scratchpad's DMA
 * @param idx  the view
 */
// FAKEMATCH: the dead `alpha = 0x80` in the last loop. It makes `alpha` live past the first loop, so that cse keeps the
// quotient's copy there; without it 99.02% (registers and that copy).
extern "C" void func_0036A428(void* vself, void* table, int idx)
{
    cPS2GraphicsMan* self = (cPS2GraphicsMan*)vself;
    sDepthFog_A428* fog = &((sDepthFog_A428*)self->mDepthFogEntries)[idx];
    t4Vector nearPos = Mat4MulVec(&self->mViewScreenMatrix[idx], t4Vector(0.0f, 0.0f, fog->nearPlane, 1.0f));
    t4Vector farPos = Mat4MulVec(&self->mViewScreenMatrix[idx], t4Vector(0.0f, 0.0f, fog->farPlane, 1.0f));
    Vec4ScaleInPlaceSplit(nearPos, 1.0f / nearPos.w);
    Vec4ScaleInPlaceSplit(farPos, 1.0f / farPos.w);
    int nearZ = ClampLow_A428((int)nearPos.z >> 8, 0, 0xFF);
    int farZ = ClampLow_A428((int)farPos.z >> 8, 0, 0xFF);
    int range = nearZ - farZ + 1;
    if (range <= 0) {
        range = 1;
    }
    int colour = (int)(fog->r * 255.0f) | ((int)(fog->g * 255.0f) << 8) | ((int)(fog->b * 255.0f) << 16);
    float invRange = 1.0f / (float)range;
    if (sFogTableBuilt_A428[idx] != 0 && nearZ == sFogNearZ_A428[idx] && farZ == sFogFarZ_A428[idx]
        && colour == sFogColour_A428[idx] && fog->exponent == sFogExponent_A428[idx]
        && fog->density == sFogDensity_A428[idx]) {
        return;
    }
    sFogTableBuilt_A428[idx] = 1;
    sFogNearZ_A428[idx] = nearZ;
    sFogFarZ_A428[idx] = farZ;
    sFogColour_A428[idx] = colour;
    cPS2ScratchPad* spr = (cPS2ScratchPad*)SPRMan;
    sFogExponent_A428[idx] = fog->exponent;
    sFogDensity_A428[idx] = fog->density;
    int* clut = (int*)spr->claimBuffer((unsigned int)table, 0x400, 0);
    int alpha;
    switch (fog->exponent) {
    case kFogLinear:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            alpha = (((z > farZ ? z : farZ) - farZ) << 7) / range;
            clut[entry] = colour | (ClampHigh_A428(alpha, 0, 0x80) << 24);
        }
        break;
    case kFogExp:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            float depth = -(fog->density * 0.1f * (float)(nearZ - (z > farZ ? z : farZ) + 1) * invRange);
            float clear = ExpTaylor_A428(depth);
            clut[entry] = colour | ((int)(ClampF_A428(clear, 0.0f, 1.0f) * 128.0f) << 24);
        }
        break;
    case kFogExp2:
        for (int z = 0; z < nearZ; z++) {
            int entry = z & ~0x18;
            entry |= (z & 8) << 1;
            entry |= (z & 0x10) >> 1;
            float depth = fog->density * 0.1f * (float)(nearZ - (z > farZ ? z : farZ) + 1) * invRange;
            float clear = ExpTaylor_A428(-(depth * depth));
            clut[entry] = colour | ((int)(ClampF_A428(clear, 0.0f, 1.0f) * 128.0f) << 24);
        }
        break;
    }
    for (int z = nearZ; z < 0x100; z++) {
        alpha = 0x80;
        int entry = z & ~0x18;
        entry |= (z & 8) << 1;
        entry |= (z & 0x10) >> 1;
        clut[entry] = colour | (0x80 << 24);
    }
    spr->flushBuffer(0x400, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeImageUpload16x16__15cPS2GraphicsManiiPPc);
#ifdef SKIP_ASM
/**
 * Writes a DMA packet that uploads a 16x16 32-bit image from main memory into GS memory, then flushes the texture
 * cache.
 *
 * The packet (0xB0 bytes at *@p pp) is: a cnt DMA tag with a GIF A+D list setting BITBLTBUF (destination base @p y,
 * width 1 block, PSMCT32), TRXPOS 0, TRXREG 16x16 and TRXDIR 0 (host to local), followed by an IMAGE GIF tag of 64
 * qwords; a ref DMA tag pointing the 64 qwords at @p x; and a cnt tag with an A+D write of TEXFLUSH. Advances *@p pp by
 * 0xB0. @p self is unused. Caller: cPS2GraphicsMan::queueDepthFogPass.
 *
 * @param x  main-memory address of the 1 KB image (the DMA ref address)
 * @param y  GS destination base pointer (BITBLTBUF DBP)
 * @param pp  in/out: the packet write pointer
 */
// PORT: ulong is 64-bit here (GIF/DMA packet words); cQuad128 is a 128-bit GPR quadword.
void cPS2GraphicsMan::writeImageUpload16x16(int x, int y, char** pp)
{
    *(cQuad128*)(*pp + 0x00) = 0x10000006;
    *(ulong*)(*pp + 0x10) = ((ulong)0x10000000 << 32) | 4;
    *(ulong*)(*pp + 0x18) = 0xE;
    *(ulong*)(*pp + 0x20) = ((ulong)y << 32) | ((ulong)0x8000 << 33);
    *(ulong*)(*pp + 0x28) = 80;
    *(ulong*)(*pp + 0x30) = 0;
    *(ulong*)(*pp + 0x38) = 81;
    *(ulong*)(*pp + 0x40) = ((ulong)0x10 << 32) | 0x10;
    *(ulong*)(*pp + 0x48) = 82;
    *(ulong*)(*pp + 0x50) = 0;
    *(ulong*)(*pp + 0x58) = 83;
    *(cQuad128*)(*pp + 0x60) = ((cQuad128)0x08000000 << 32) | 0x40;
    *(ulong*)(*pp + 0x70) = ((ulong)x << 32) | 0x30000040;
    *(ulong*)(*pp + 0x78) = 0;
    *(cQuad128*)(*pp + 0x80) = 0x10000002;
    *(ulong*)(*pp + 0x90) = ((ulong)0x10000000 << 32) | 1;
    *(ulong*)(*pp + 0x98) = 0xE;
    *(ulong*)(*pp + 0xA0) = 0;
    *(ulong*)(*pp + 0xA8) = 0x3F;
    *pp += 0xB0;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", copyDepthFog__15cPS2GraphicsMani);
#ifdef SKIP_ASM
struct sGmQuad_ABA0 {
    int v[4];
};
extern sGmQuad_ABA0 cDepthFog_m_Colour;

struct sGmEntry_ABA0 {
    float x;            // 0x0
    float y;            // 0x4
    int z;              // 0x8
    float w;            // 0xC
    sGmQuad_ABA0 q;     // 0x10
};

struct sGmOwner_ABA0 {
    char pad[0x6C64];
    sGmEntry_ABA0 entries[1];
};

/**
 * Copies the depth-fog tweak values into the graphics manager's fog entry for view @p idx.
 *
 * Writes cDepthFog::m_NearPlane, cDepthFog::m_FarPlane, cDepthFog::m_Exponent, cDepthFog::m_Density and the 16-byte
 * cDepthFog_m_Colour into the 0x20-byte entry at mDepthFogEntries + @p idx * 0x20. Callers:
 * cPS2GraphicsMan::queueDepthFogPass (when cDepthFog::m_OverrideWP is set) and
 * cPS2GraphicsMan::UpdateFullScreenEffects.
 *
 * @param idx  the view index
 */
void cPS2GraphicsMan::copyDepthFog(int idx)
{
    char* entry = (char*)&((sGmOwner_ABA0*)this)->entries[idx];
    *(float*)(entry + 0x0) = cDepthFog::m_NearPlane;
    *(float*)(entry + 0x4) = cDepthFog::m_FarPlane;
    *(int*)(entry + 0x8) = cDepthFog::m_Exponent;
    *(float*)(entry + 0xC) = cDepthFog::m_Density;
    *(sGmQuad_ABA0*)(entry + 0x10) = cDepthFog_m_Colour;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2glow", queueDepthFogPass__15cPS2GraphicsManiPvPi);
#ifdef SKIP_ASM
extern "C" char* claimBuffer__14cPS2ScratchPadUiii(void* self, unsigned int addr, int size, int flags);
extern "C" int vramHeap_allocBlock(void* self, int size, int owner, int skipB, int level, int align);
extern "C" void writeZToFrameCopy__15cPS2GraphicsManiiiiPPc(cPS2GraphicsMan* self, int idx, int a, int b, int n, char** pp);

struct sGmEntry_AC00 {
    float x;            // 0x0
    float y;            // 0x4
    int z;              // 0x8
    float w;            // 0xC
    int q[4];           // 0x10
};

struct sGmOwner_AC00 {
    char pad[0x6C64];
    sGmEntry_AC00 entries[1];
};

/**
 * Queues the depth-fog full-screen pass for view @p idx on the scratchpad DMA ring.
 *
 * Returns at once unless cDepthFog::m_Enable. When cDepthFog::m_OverrideWP is set it first refreshes the view's fog
 * entry (cPS2GraphicsMan::copyDepthFog); it skips the view when the entry's density is 0.0 and its exponent is
 * non-zero. func_0036A428 fills the 1 KB table at cPS2GraphicsMan::depthFogTableArray + @p idx * 0x400;
 * vramHeap_allocBlock on mTexMan + 0x1F60 reserves 0x400 bytes of GS
 * memory, whose address is the record word at *(mTexMan + 0x3F50) + slot * 0x1C, shifted right 8.
 *
 * Three packets then go out through SPRMan (each opened with cPS2ScratchPad::claimBuffer and closed with cPS2ScratchPad::flushBufferTo, which
 * updates *@p handle): cPS2GraphicsMan::writeImageUpload16x16 uploads the table, cPS2GraphicsMan::writeZToFrameCopy runs over mCurrentZBufferPage and
 * mCurrentFrameBufferPage with twice the slot 11 GetScreenHeight value, and writeDepthFog finishes with the uploaded
 * table. Finally vramHeap_freeBlock releases the GS slot and cTextureMan::appendFixedPacketRef(mTexMan, @p pkt2) runs. Caller:
 * cPS2DeferManager_buildDmaChains.
 *
 * @param idx  the view index
 * @param pkt2  passed to cTextureMan::appendFixedPacketRef
 * @param handle  in/out: the DMA ring's current main-memory address
 */
void cPS2GraphicsMan::queueDepthFogPass(int idx, void* pkt2, int* handle)
{
    if (cDepthFog::m_Enable == 0) {
        return;
    }
    if (cDepthFog::m_OverrideWP != 0) {
        copyDepthFog(idx);
    }
    sGmEntry_AC00* fogEntry = &((sGmOwner_AC00*)this)->entries[idx];
    if (fogEntry->w == 0.0f && fogEntry->z != 0) {
        return;
    }
    char* mat = cPS2GraphicsMan::depthFogTableArray + (idx << 10);
    func_0036A428(((char*)this), mat, idx);
    cPS2ScratchPad* dma = (cPS2ScratchPad*)SPRMan;
    char* pkt = claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    int slot = vramHeap_allocBlock(mTexMan->mMainHeap, 0x400, 0x7FFFFFFF, 0, 0, 1);
    int* rec = (int*)(*(char**)((char*)mTexMan + 0x3F50) + slot * 0x1C);
    // PORT: the packet builder takes the matrix block's address as an int.
    writeImageUpload16x16((int)mat, *rec >> 8, &pkt);
    *handle = dma->flushBufferTo(pkt, 4);
    pkt = claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    int zBufPage = mCurrentZBufferPage;
    int frameBufPage = mCurrentFrameBufferPage;
    int n = GetScreenHeight();
    writeZToFrameCopy(idx, zBufPage, frameBufPage, n * 2, &pkt);
    *handle = dma->flushBufferTo(pkt, 4);
    pkt = claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    writeDepthFog(idx, *rec >> 8, &pkt);
    *handle = dma->flushBufferTo(pkt, 4);
    vramHeap_freeBlock(mTexMan->mMainHeap, slot);
    mTexMan->appendFixedPacketRef((ulong**)pkt2);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeZToFrameCopy__15cPS2GraphicsManiiiiPPc);
#ifdef SKIP_ASM
// PORT: ulong is 64-bit here (GIF/DMA packet words).

/**
 * Appends a GS packet that reads the Z buffer as a 16-bit texture and copies it in 8-pixel strips into the frame
 * buffer, every 16 pixels.
 *
 * Sets FRAME_1 to @p frameBase (width = slot 10 GetScreenWidth / 64, PSMCT16, FBMSK 0x3FFF), ZBUF to
 * mCurrentZBufferPage (PSMZ24, no write), TEST to depth test ALWAYS, XYOFFSET to centre the screen in the 4096 space,
 * SCISSOR to mFBWidth x 2 * mFBHeight, then TEXFLUSH, TEXA (TA1 = 0x80) and TEX1 0. TEX0 is @p texBase << 5 as a PSMZ16
 * 1024x1024 texture with TCC and DECAL. With PRIM 0x116 (textured sprite, UV coordinates) and RGBAQ 0x80808080 (Q = 1)
 * it draws one sprite per 16 pixels: texels [16k, 16k + 8) to x [16k + 8, 16k + 16), @p n rows tall. @p idx is unused.
 * Caller: cPS2GraphicsMan::queueDepthFogPass.
 *
 * @param idx  the view index (unused)
 * @param texBase  the Z buffer page read as the texture
 * @param frameBase  the frame buffer page drawn into
 * @param n  the strip height in rows
 * @param pp  in/out: the packet write pointer
 */
void cPS2GraphicsMan::writeZToFrameCopy(int idx, int texBase, int frameBase, int n, char** pp)
{
    unsigned int full = 0x1000;
    int w = mFBWidth;
    int height = mFBHeight;
    int offX = ((full - GetScreenWidth()) >> 1) << 4;
    int offY = ((full - GetScreenHeight()) >> 1) << 4;
    int cols = w / 8;
    int zbp = mCurrentZBufferPage;
    ulong* packet = (ulong*)*pp;
    packet += 2;
    packet[0] = (cols * 2 + 11) | ((ulong)0x8000 << 45);
    packet[1] = 0xE;
    unsigned int fbw = GetScreenWidth() >> 6;
    packet[2] = frameBase | ((ulong)fbw << 16) | ((ulong)0x3FFF0200 << 16);
    packet[3] = 76;
    packet[4] = (ulong)(unsigned int)(zbp | 0x1000000) | ((ulong)0x8000 << 17);
    packet[5] = 78;
    packet[6] = 0x30000;
    packet[7] = 71;
    packet[8] = offX | ((ulong)offY << 32);
    packet[9] = 0x18;
    packet[10] = ((ulong)(w - 1) << 16) | ((ulong)(height * 2 - 1) << 48);
    packet[11] = 0x40;
    packet[12] = 0;
    packet[13] = 0x3F;
    packet[14] = (ulong)0x8000 << 24;
    packet[15] = 59;
    packet[16] = 0;
    packet[17] = 20;
    unsigned int tbw = GetScreenWidth() >> 6;
    packet[18] = (texBase << 5) | ((ulong)tbw << 14) | ((ulong)60082 << 20);
    packet[19] = 6;
    packet[20] = 278;
    packet[21] = 0;
    packet[22] = 0x3F80000080808080;
    packet[23] = 1;
    packet += 24;
    for (int i = 0; i < cols; i += 2) {
        int j = i * 0x80;
        int x0 = offX + 0x80 + j;
        int x1 = offX + 0x100 + j;
        int texU0 = 8 + j;
        int texU1 = 136 + j;
        packet[0] = texU0 | 0x80000;
        packet[1] = 3;
        packet[2] = x0 | ((ulong)offY << 16);
        packet[3] = 5;
        packet[4] = texU1 | ((ulong)(n * 16 + 8) << 16);
        packet[5] = 3;
        packet[6] = x1 | ((ulong)(offY + n * 16) << 16);
        packet[7] = 5;
        packet += 8;
    }
    *(ulong*)*pp = ((packet - (ulong*)*pp) / 2 - 1) | 0x10000000;
    ((ulong*)*pp)[1] = 0;
    *pp = (char*)packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", func_0036B158);
#ifdef SKIP_ASM
/**
 * Appends a GS packet that lays the depth fog over view @p idx, then restores the frame, offset and scissor.
 *
 * writeZToFrameCopy has left the depth's upper bits in the frame buffer; here the frame is read back as an indexed
 * texture (TEX0 at mCurrentFrameBufferPage << 5) through the fog's 16 x 16 colour table at @p texBlock, and drawn over
 * itself: textured sprites 32 pixels wide (PRIM 0x156, UV coordinates half a pixel in) at Z 0xFFFF over the saved view
 * rectangle mViewScissor[@p idx], depth test GREATER, no depth writes, ALPHA_1 1 ((Cd - Cs) * As + Cs). A width
 * remainder below 32 is not drawn. The end restores FRAME, XYOFFSET and SCISSOR from mScissor. Caller:
 * queueDepthFogPass.
 *
 * @param idx  the view index
 * @param texBlock  the colour table's GS block
 * @param pp  in/out: the packet write pointer
 */
void cPS2GraphicsMan::writeDepthFog(int idx, int texBlock, char** pp)
{
    int x = mViewScissor[idx][0];
    int y = mViewScissor[idx][1];
    int w = mViewScissor[idx][2];
    int height = mViewScissor[idx][3];
    int offX = (((0x1000 - GetScreenWidth()) >> 1) + x) << 4;
    int offY = (((0x1000 - GetScreenHeight()) >> 1) + y) << 4;
    int sx = x;                 // a strip's left edge on the screen, and in the texture
    int u = x;
    int bottom = y + height;
    int cols = w / 32;
    int fbp = mCurrentFrameBufferPage;
    int zbp = mCurrentZBufferPage;
    ulong* packet = (ulong*)*pp;
    packet[0] = (cols * 4 + 0xC) | 0x10000000;
    packet += 2;
    ((ulong*)*pp)[1] = 0;
    packet[0] = (cols * 4 + 0xB) | ((ulong)0x8000 << 45);
    packet[1] = 0xE;
    packet[2] = (ulong)(unsigned int)fbp | ((ulong)(GetScreenWidth() >> 6) << 16);
    packet[3] = 76;
    packet[4] = (ulong)(unsigned int)(zbp | 0x1000000) | ((ulong)0x8000 << 17);
    packet[5] = 78;
    packet[6] = 0x70000;
    packet[7] = 71;
    packet[8] = offX | ((ulong)offY << 32);
    packet[9] = 0x18;
    packet[10] = 1;
    packet[11] = 66;
    packet[12] = 0;
    packet[13] = 63;
    packet[14] = x | ((ulong)(x + w - 1) << 16) | ((ulong)y << 32) | ((ulong)(bottom - 1) << 48);
    packet[15] = 0x40;
    packet[16] = 0;
    packet[17] = 0x14;
    packet[18] = (ulong)(unsigned int)(fbp << 5) | ((ulong)(GetScreenWidth() >> 6) << 14)
                 | ((ulong)0xEA9B << 20) | ((ulong)texBlock << 37) | ((ulong)0x8000 << 46);
    packet[19] = 6;
    packet[20] = 0x156;
    packet[21] = 0;
    packet[22] = 0x3F80000080808080;
    packet[23] = 1;
    packet += 24;
    for (int i = 0; i < cols; i++) {
        packet[0] = (u * 16 + 8) | ((ulong)(y * 16 + 8) << 16);
        packet[1] = 3;
        packet[2] = (offX + sx * 16) | ((ulong)(offY + y * 16) << 16) | ((ulong)0xFFFF << 32);
        packet[3] = 5;
        packet[4] = (u * 16 + 0x208) | ((ulong)(bottom * 16 + 8) << 16);
        packet[5] = 3;
        packet[6] = (offX + sx * 16 + 0x200) | ((ulong)(offY + bottom * 16) << 16) | ((ulong)0xFFFF << 32);
        packet[7] = 5;
        packet += 8;
        u += 32;
        sx += 32;
    }
    packet[0] = 0x10000004;
    packet[1] = 0;
    packet[2] = ((ulong)0x10000000 << 32) | 0x8003;
    packet[3] = 0xE;
    unsigned int fbp2 = mCurrentFrameBufferPage;
    unsigned int fbw2 = GetScreenWidth() >> 6;
    packet[4] = (ulong)fbp2 | ((ulong)fbw2 << 16);
    packet[5] = 76;
    int offX2 = ((0x1000 - GetScreenWidth()) >> 1) << 4;
    int offY2 = ((0x1000 - GetScreenHeight()) >> 1) << 4;
    packet[6] = offX2 | ((ulong)offY2 << 32);
    packet[7] = 0x18;
    packet[8] = (ulong)mScissor[0] | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16)
        | ((ulong)mScissor[1] << 32) | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    packet[9] = 0x40;
    packet += 10;
    *pp = (char*)packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", writeFogBlend__15cPS2GraphicsManiPPc);
#ifdef SKIP_ASM
// PORT: ulong is 64-bit here (GIF/DMA packet words).
// Per-view fill colour (self+0x6C64, 0x20 bytes each): r, g, b at +0x14..+0x1C, 0..1.
struct sGmFill_B5E8 {
    char pad0[0x14];
    float r, g, b;          // 0x14
};

/**
 * Appends a GS packet that blends the depth-fog colour over view @p idx's rectangle where the depth test passes, then
 * restores the frame, offset and scissor.
 *
 * Sets FRAME_1 (32-bit), ZBUF without writes, TEST 0x70000 (depth test GREATER), XYOFFSET from the view, ALPHA_1 17
 * ((Cd - Cs) * Ad + Cs) and PRIM 70 (sprite with blending). RGBAQ is the fog entry's floats at +0x14, +0x18 and +0x1C
 * times 256 with alpha 0x80; a value of 1.0 gives 256 and spills into the next byte. It draws 32-pixel-wide strips at Z
 * 0x7FFF over the saved view rectangle mViewScissor[@p idx] (a width remainder below 32 is not drawn), then restores
 * FRAME, XYOFFSET and SCISSOR from mScissor. No caller.
 *
 * @param idx  the view index
 * @param pp  in/out: the packet write pointer
 */
void cPS2GraphicsMan::writeFogBlend(int idx, char** pp)
{
    sGmFill_B5E8* fill = (sGmFill_B5E8*)&mDepthFogEntries[idx * 0x20];
    int x = mViewScissor[idx][0];
    int y = mViewScissor[idx][1];
    int w = mViewScissor[idx][2];
    int height = mViewScissor[idx][3];
    int offX = (((0x1000 - GetScreenWidth()) >> 1) + x) << 4;
    int offY = (((0x1000 - GetScreenHeight()) >> 1) + y) << 4;
    int cols = w / 32;
    int fbp = mCurrentFrameBufferPage;
    int zbp = mCurrentZBufferPage;
    ulong* packet = (ulong*)*pp;
    packet += 2;
    packet[0] = (cols * 2 + 7) | ((ulong)0x8000 << 45);
    packet[1] = 0xE;
    unsigned int fbw = GetScreenWidth() >> 6;
    packet[2] = (ulong)(unsigned int)fbp | ((ulong)fbw << 16);
    packet[3] = 76;
    packet[4] = (ulong)(unsigned int)(zbp | 0x1000000) | ((ulong)0x8000 << 17);
    packet[5] = 78;
    packet[6] = 0x70000;
    packet[7] = 71;
    packet[8] = offX | ((ulong)offY << 32);
    packet[9] = 0x18;
    packet[10] = 17;
    packet[11] = 66;
    packet[12] = 70;
    packet[13] = 0;
    packet[14] = (ulong)(int)(fill->r * 256.0f) | ((ulong)(int)(fill->g * 256.0f) << 8)
          | ((ulong)(int)(fill->b * 256.0f) << 16) | 0x3F80000080000000;
    packet[15] = 1;
    packet += 16;
    int sx = 0;                 // strip's pixel offset from the left edge
    for (int i = 0; i < cols; i++) {
        int x0 = offX + sx * 16;
        packet[0] = x0 | ((ulong)offY << 16) | ((ulong)0x7FFF << 32);
        packet[1] = 5;
        packet[2] = (x0 + 0x200) | ((ulong)(offY + height * 16) << 16) | ((ulong)0x7FFF << 32);
        packet[3] = 5;
        packet += 4;
        sx += 32;
    }
    *(ulong*)*pp = ((packet - (ulong*)*pp) / 2 - 1) | 0x10000000;
    ((ulong*)*pp)[1] = 0;
    packet[0] = 0x10000004;
    packet[1] = 0;
    packet[2] = ((ulong)0x10000000 << 32) | 0x8003;
    packet[3] = 0xE;
    unsigned int fbp2 = mCurrentFrameBufferPage;
    unsigned int fbw2 = GetScreenWidth() >> 6;
    packet[4] = (ulong)fbp2 | ((ulong)fbw2 << 16);
    packet[5] = 76;
    int offX2 = ((0x1000 - GetScreenWidth()) >> 1) << 4;
    int offY2 = ((0x1000 - GetScreenHeight()) >> 1) << 4;
    packet[6] = offX2 | ((ulong)offY2 << 32);
    packet[7] = 0x18;
    packet[8] = (ulong)mScissor[0] | ((ulong)(mScissor[0] + (mScissor[2] - 1)) << 16)
         | ((ulong)mScissor[1] << 32) | ((ulong)(mScissor[1] + (mScissor[3] - 1)) << 48);
    packet[9] = 0x40;
    packet += 10;
    *pp = (char*)packet;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueOffsetBlur__15cPS2GraphicsManiiiiiiifiiiiPi);
#ifdef SKIP_ASM
/**
 * Queues a multi-pass offset blur: draws a texture region into a frame-buffer area once per pass, each pass shifted by
 * @p off and added to the previous ones.
 *
 * FRAME_1 is @p fbp >> 5 with width @p w / 64 (at least 1), PSMCT24, alpha masked; ZBUF without writes; TEST ALWAYS;
 * ALPHA 0x68 with FIX 0x80 (Cs + Cd); SCISSOR @p w x @p height; TEX1 bilinear; TEX0 @p tbp, width @p tw / 64, PSMCT24,
 * MODULATE; CLAMP REGION_CLAMP to [@p srcU, @p srcU + @p uw - 1] x [@p srcV, @p srcV + @p vh - 1]. The colour is @p intensity / @p
 * passes as grey. Pass 1 uses PRIM 0x116 (overwrite) and passes 2 to 4 PRIM 0x156 (blend), offset by (-off, -off),
 * (+off, +off), (+off, -off), (-off, +off) in 1/16 pixels.
 *
 * Likely bug: the GIF tag's NLOOP is cols * 4 * passes + 13, but only four offsets exist, so @p passes above 4 would
 * describe more data than is written. Caller: cPS2GraphicsMan::queueLightGlowPass (1 pass to downsample, 4 to blur).
 *
 * @param vself  the graphics manager (cPS2GraphicsMan)
 * @param tbp  the source texture's GS base pointer
 * @param tw  the source texture width
 * @param srcU  the source region's left texel
 * @param srcV  the source region's top texel
 * @param uw  the source region width
 * @param vh  the source region height
 * @param fbp  the destination frame-buffer address (>> 5 gives FBP)
 * @param intensity  the summed brightness
 * @param w  the destination width
 * @param height  the destination height
 * @param off  the per-pass offset in 1/16 pixels
 * @param passes  the number of passes, 1 to 4
 * @param handle  in/out: the DMA ring's current main-memory address
 */
// PORT: ulong is 64-bit here (GIF/DMA packet words).
// Multi-pass offset blur: draws the source region `passes` times as column sprites, each pass
// shifted diagonally by +-off texels, with the vertex colour scaled by intensity / passes.
void cPS2GraphicsMan::queueOffsetBlur(int tbp, int tw, int srcU, int srcV, int uw, int vh, int fbp, float intensity,
                                      int w, int height, int off, int passes, int* handle)
{
    int uStart = (srcU << 4) + 8 + off;
    int du = ((srcU + uw) << 4) + 8 - off - uStart;
    int vStart = (srcV << 4) + 8 + off;
    int vEnd = ((srcV + vh) << 4) + 8 - off;
    int cols = w / 32;
    cPS2ScratchPad* dma = (cPS2ScratchPad*)SPRMan;
    int zbp = mCurrentZBufferPage;
    int w16 = w << 4;
    int x0;
    int x1;
    ulong* gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    int grey = (int)(intensity / (float)passes);
    int fbw = w / 64;
    if (fbw <= 0) fbw = 1;
    int tbw = tw / 64;
    if (tbw <= 0) tbw = 1;
    gsPacket[0] = (cols * 4 * passes + 14) | 0x10000000;
    gsPacket[1] = 0;
    gsPacket += 2;
    gsPacket[0] = (cols * 4 * passes + 13) | ((ulong)0x8000 << 45);
    gsPacket[1] = 0xE;
    gsPacket[2] = (fbp >> 5) | ((ulong)fbw << 16) | 0xFF00000001000000;
    gsPacket[3] = 76;
    gsPacket[4] = (zbp | 0x1000000) | ((ulong)0x8000 << 17);
    gsPacket[5] = 78;
    gsPacket[6] = 0x30000;
    gsPacket[7] = 71;
    gsPacket[8] = 0;
    gsPacket[9] = 0x18;
    gsPacket[10] = 0x68 | ((ulong)0x80 << 32);
    gsPacket[11] = 66;
    gsPacket[12] = 0;
    gsPacket[13] = 0x3F;
    gsPacket[14] = ((ulong)(w - 1) << 16) | ((ulong)(height - 1) << 48);
    gsPacket[15] = 0x40;
    gsPacket[16] = 0x60;
    gsPacket[17] = 20;
    gsPacket[18] = tbp | ((ulong)tbw << 14) | ((ulong)54530 << 19);
    gsPacket[19] = 6;
    gsPacket[20] = 0xA | ((ulong)srcU << 4) | ((ulong)(srcU + uw - 1) << 14) | ((ulong)srcV << 24) | ((ulong)(srcV + vh - 1) << 34);
    gsPacket[21] = 8;
    gsPacket += 22;
    gsPacket[0] = 278;
    gsPacket[1] = 0;
    gsPacket[2] = grey | ((ulong)grey << 8) | ((ulong)grey << 16) | 0x3F80000080000000;
    gsPacket[3] = 1;
    gsPacket += 4;
    *handle = dma->flushBufferTo((char*)gsPacket, 4);

    gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    x1 = 0x200;
    x0 = 0;
    for (int i = 0; i < cols; i++) {
        int ua = uStart + x0 * du / w16;
        int ub = uStart + x1 * du / w16;
        gsPacket[0] = (ua - off) | ((ulong)(vStart - off) << 16);
        gsPacket[1] = 3;
        gsPacket[2] = x0;
        gsPacket[3] = 5;
        gsPacket[4] = (ub - off) | ((ulong)(vEnd - off) << 16);
        gsPacket[5] = 3;
        gsPacket[6] = x1 | ((ulong)(height << 4) << 16);
        gsPacket[7] = 5;
        x0 += 0x200;
        x1 = (x1 + 0x200 < w16) ? x1 + 0x200 : w16;
        gsPacket += 8;
    }
    gsPacket[0] = 342;
    gsPacket[1] = 0;
    gsPacket += 2;
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
    if (passes < 2) {
        return;
    }

    gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    x1 = 0x200;
    x0 = 0;
    for (int i = 0; i < cols; i++) {
        int ua = uStart + x0 * du / w16;
        int ub = uStart + x1 * du / w16;
        gsPacket[0] = (ua + off) | ((ulong)(vStart + off) << 16);
        gsPacket[1] = 3;
        gsPacket[2] = x0;
        gsPacket[3] = 5;
        gsPacket[4] = (ub + off) | ((ulong)(vEnd + off) << 16);
        gsPacket[5] = 3;
        gsPacket[6] = x1 | ((ulong)(height << 4) << 16);
        gsPacket[7] = 5;
        x0 += 0x200;
        x1 = (x1 + 0x200 < w16) ? x1 + 0x200 : w16;
        gsPacket += 8;
    }
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
    if (passes < 3) {
        return;
    }

    gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    x1 = 0x200;
    x0 = 0;
    for (int i = 0; i < cols; i++) {
        int ua = uStart + x0 * du / w16;
        int ub = uStart + x1 * du / w16;
        gsPacket[0] = (ua + off) | ((ulong)(vStart - off) << 16);
        gsPacket[1] = 3;
        gsPacket[2] = x0;
        gsPacket[3] = 5;
        gsPacket[4] = (ub + off) | ((ulong)(vEnd - off) << 16);
        gsPacket[5] = 3;
        gsPacket[6] = x1 | ((ulong)(height << 4) << 16);
        gsPacket[7] = 5;
        x0 += 0x200;
        x1 = (x1 + 0x200 < w16) ? x1 + 0x200 : w16;
        gsPacket += 8;
    }
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
    if (passes < 4) {
        return;
    }

    gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    x0 = 0;
    x1 = 0x200;
    for (int i = 0; i < cols; i++) {
        int ua = uStart + x0 * du / w16;
        int ub = uStart + x1 * du / w16;
        gsPacket[0] = (ua - off) | ((ulong)(vStart + off) << 16);
        gsPacket[1] = 3;
        gsPacket[2] = x0;
        gsPacket[3] = 5;
        gsPacket[4] = (ub - off) | ((ulong)(vEnd + off) << 16);
        gsPacket[5] = 3;
        gsPacket[6] = x1 | ((ulong)(height << 4) << 16);
        gsPacket[7] = 5;
        x0 += 0x200;
        x1 = (x1 + 0x200 < w16) ? x1 + 0x200 : w16;
        gsPacket += 8;
    }
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueGreySubtract__15cPS2GraphicsManiiiiiPi);
#ifdef SKIP_ASM
/**
 * Queues a GS pass that subtracts a grey level from a frame-buffer area and scales the rest: (Cd - grey) * @p alpha /
 * 128.
 *
 * FRAME_1 is @p x >> 5, width @p w / 64 (at least 1), PSMCT24 with alpha masked; XYOFFSET 0; ALPHA 0xA1 ((Cd - Cs) *
 * FIX) with FIX = @p alpha; PRIM 0x146 (untextured sprites with blending) in colour @p grey. It draws @p w / 32 sprites
 * covering @p w x @p y. Likely bug: a width below 32 makes the strip count 0 and the step computation divides by zero;
 * cPS2GraphicsMan::queueLightGlowPass passes 1 << cLightGlow::m_PS2CaptureSize, which its menu lets drop to 16. Caller:
 * cPS2GraphicsMan::queueLightGlowPass.
 *
 * @param x  the frame-buffer address of the area (>> 5 gives FBP)
 * @param w  the area width
 * @param y  the area height
 * @param grey  the grey level subtracted (0 to 255)
 * @param alpha  the scale, 128 = 1.0
 * @param handle  in/out: the DMA ring's current main-memory address
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// PORT: ulong is 64-bit here (GIF/DMA packet words).
void cPS2GraphicsMan::queueGreySubtract(int x, int w, int y, int grey, int alpha, int* handle)
{
    int cols = w / 32;
    int step = (w / cols) << 4;
    cPS2ScratchPad* dma = (cPS2ScratchPad*)SPRMan;
    ulong* gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    int fbw = w / 64;
    if (fbw <= 0) fbw = 1;
    gsPacket[0] = (cols * 2 + 7) | 0x10000000;
    gsPacket[1] = 0;
    gsPacket += 2;
    gsPacket[0] = (cols * 2 + 6) | ((ulong)0x8000 << 45);
    gsPacket[1] = 0xE;
    gsPacket[2] = (x >> 5) | ((ulong)fbw << 16) | 0xFF00000001000000;
    gsPacket[3] = 76;
    gsPacket[4] = 0;
    gsPacket[5] = 0x18;
    gsPacket[6] = 0xA1 | ((ulong)alpha << 32);
    gsPacket[7] = 66;
    gsPacket[8] = 0;
    gsPacket[9] = 0x3F;
    gsPacket += 10;
    gsPacket[0] = 326;
    gsPacket[1] = 0;
    gsPacket[2] = grey | ((ulong)grey << 8) | ((ulong)grey << 16) | 0x3F80000080000000;
    gsPacket[3] = 1;
    gsPacket += 4;
    int x0 = 0;
    int x1 = step;
    for (int i = 0; i < cols; i++) {
        gsPacket[0] = x0;
        gsPacket[1] = 5;
        gsPacket[2] = x1 | ((ulong)(y << 4) << 16);
        gsPacket[3] = 5;
        x0 += step;
        x1 += step;
        gsPacket += 4;
    }
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueTextureAdd__15cPS2GraphicsManiiiiiiiiiiPi);
#ifdef SKIP_ASM
/**
 * Queues a GS pass that adds a texture, scaled by @p alpha / 128, onto the view rectangle @p x, @p y, @p w, @p height.
 *
 * FRAME_1 is @p fbp >> 5 with the slot 10 screen width / 64 (width 1 when that is 0), PSMCT24, alpha masked; ZBUF
 * mCurrentZBufferPage without writes; TEST ALWAYS; ALPHA 0x29 (Cs + Cd * FIX) with FIX = @p alpha; SCISSOR to the
 * rectangle; TEX0 @p tbp, PSMCT24, with CLAMP REGION_CLAMP to @p tw x @p th; PRIM 0x156; colour @p grey in all four
 * channels. It draws @p w / 32 columns, each mapping a 1/cols slice of the texture. Caller: cPS2GraphicsMan::queueLightGlowPass.
 *
 * @param vself  the graphics manager (cPS2GraphicsMan)
 * @param tbp  the texture's GS base pointer
 * @param tw  the texture width
 * @param th  the texture height
 * @param fbp  the destination frame-buffer address (>> 5 gives FBP)
 * @param x  the rectangle's left edge
 * @param y  the rectangle's top edge
 * @param w  the rectangle width
 * @param height  the rectangle height
 * @param grey  the vertex colour (texture modulation)
 * @param alpha  the destination scale, 128 = 1.0
 * @param handle  in/out: the DMA ring's current main-memory address
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// PORT: ulong is 64-bit here (GIF/DMA packet words).
void cPS2GraphicsMan::queueTextureAdd(int tbp, int tw, int th, int fbp, int x, int y, int w, int height, int grey,
                                      int alpha, int* handle)
{
    int cols = w / 32;
    int step = (tw / cols) << 4;
    cPS2ScratchPad* dma = (cPS2ScratchPad*)SPRMan;
    int zbp = mCurrentZBufferPage;
    ulong* gsPacket = (ulong*)claimBuffer__14cPS2ScratchPadUiii(dma, *handle, -1, 0);
    gsPacket[0] = (cols * 4 + 13) | 0x10000000;
    gsPacket[1] = 0;
    gsPacket += 2;
    gsPacket[0] = (cols * 4 + 12) | ((ulong)0x8000 << 45);
    gsPacket[1] = 0xE;
    ulong fr = fbp >> 5;
    ulong* frameWord = gsPacket + 2;
    if (GetScreenWidth() >> 6) {
        fr = fr | ((ulong)(GetScreenWidth() >> 6) << 16) | 0xFF00000001000000;
    } else {
        fr = fr | 0xFF00000001010000;
    }
    *frameWord = fr;
    int tbw = tw / 64;
    if (tbw <= 0) tbw = 1;
    gsPacket[3] = 76;
    gsPacket[4] = (zbp | 0x1000000) | ((ulong)0x8000 << 17);
    gsPacket[5] = 78;
    gsPacket[6] = 0x30000;
    gsPacket[7] = 71;
    gsPacket[8] = 0;
    gsPacket[9] = 0x18;
    gsPacket[10] = 0x29 | ((ulong)alpha << 32);
    gsPacket[11] = 66;
    gsPacket[12] = 0;
    gsPacket[13] = 0x3F;
    gsPacket[14] = x | ((ulong)(x + w - 1) << 16) | ((ulong)y << 32) | ((ulong)(y + height - 1) << 48);
    gsPacket[15] = 0x40;
    gsPacket[16] = 0x60;
    gsPacket[17] = 20;
    gsPacket[18] = tbp | ((ulong)tbw << 14) | ((ulong)54530 << 19);
    gsPacket[19] = 6;
    gsPacket[20] = 0xA | ((ulong)(tw - 1) << 14) | ((ulong)(th - 1) << 34);
    gsPacket[21] = 8;
    gsPacket[22] = 342;
    gsPacket[23] = 0;
    gsPacket[24] = grey | ((ulong)grey << 8) | ((ulong)grey << 16) | ((ulong)grey << 24) | 0x3F80000000000000;
    gsPacket[25] = 1;
    gsPacket += 26;
    int texU0 = 8;
    int texU1 = step + 8;
    int x0 = x << 4;
    for (int i = 0; i < cols; i++) {
        gsPacket[0] = texU0;
        gsPacket[1] = 3;
        gsPacket[2] = x0 | ((ulong)(y << 4) << 16);
        gsPacket[3] = 5;
        gsPacket[4] = texU1 | ((ulong)(th << 4) << 16);
        gsPacket[5] = 3;
        gsPacket[6] = (x0 + 0x200) | ((ulong)((y + height) << 4) << 16);
        gsPacket[7] = 5;
        x0 += 0x200;
        texU0 += step;
        texU1 += step;
        gsPacket += 8;
    }
    *handle = dma->flushBufferTo((char*)gsPacket, 4);
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", copyLightGlow__15cPS2GraphicsMani);
#ifdef SKIP_ASM
struct sGmEntry_C740 {
    float v[7];
};


/**
 * Copies the seven cLightGlow PS2 tweak values into the graphics manager's glow entry for view @p idx.
 *
 * Writes cLightGlow::m_PS2MinIntensity, _m_PS2ModIntensity, _m_PS2CopyIntensity, _m_PS2FrameSrcScale,
 * _m_PS2FrameDstScale, _m_PS2IntensityTex2 and _m_PS2IntensityTex3 to mLightGlow[@p idx]. Caller:
 * cPS2GraphicsMan::queueLightGlowPass (when cLightGlow::m_OverrideWP is set).
 *
 * @param idx  the view index
 */
void cPS2GraphicsMan::copyLightGlow(int idx)
{
    char* entry = (char*)&((sGmEntry_C740*)&this->mLightGlow[0][0])[idx];
    *(float*)(entry + 0x0) = cLightGlow::m_PS2MinIntensity;
    *(float*)(entry + 0x4) = cLightGlow::m_PS2ModIntensity;
    *(float*)(entry + 0x8) = cLightGlow::m_PS2CopyIntensity;
    *(float*)(entry + 0xC) = cLightGlow::m_PS2FrameSrcScale;
    *(float*)(entry + 0x10) = cLightGlow::m_PS2FrameDstScale;
    *(float*)(entry + 0x14) = cLightGlow::m_PS2IntensityTex2;
    *(float*)(entry + 0x18) = cLightGlow::m_PS2IntensityTex3;
}
#endif

//100%
INCLUDE_ASM("render/ps2glow", queueLightGlowPass__15cPS2GraphicsManiPvPi);
#ifdef SKIP_ASM
// Per-view bloom parameters (7 floats at gm+0x6CD4, see cPS2GraphicsMan::copyLightGlow).
struct sGmBloom_C790 {
    float v[7];
};

// Per-view viewport rectangle at gm+0x59B0.
struct sGmView_C790 {
    unsigned short x;
    unsigned short y;
    unsigned short w;
    unsigned short h;
};

struct sGmViews_C790 {
    char pad[0x59B0];
    sGmView_C790 views[2];
};

/**
 * Queues the light-glow pass for view @p idx: downsamples the view into a buffer in the Z-buffer area, cuts it off,
 * then blurs and composites it back at three levels.
 *
 * Returns at once unless cLightGlow::m_Enable; when cLightGlow::m_OverrideWP is set it first refreshes the view's entry
 * (cPS2GraphicsMan::copyLightGlow). The four composite strengths are cLightGlow::m_PS2IntensityTex0 and
 * cLightGlow::m_PS2IntensityTex1 (menu "PS2 Blend Texture 0" and "1") and
 * the entry's IntensityTex2/IntensityTex3 values, each times 127.5; when all are 0 it does nothing. The buffers are at
 * mCurrentZBufferPage << 5 and 0x400 above it, 1 << cLightGlow::m_PS2CaptureSize ("PS2 Capture Size (2^x)") texels
 * square.
 *
 * cPS2GraphicsMan::queueOffsetBlur downsamples the view (mViewScissor[@p idx]) from mCurrentFrameBufferPage with the FrameSrcScale value;
 * cPS2GraphicsMan::queueGreySubtract subtracts the MinIntensity value and scales by cLightGlow::m_PS2ModIntensity (the
 * global, not the entry). For three levels it composites the current buffer with cPS2GraphicsMan::queueTextureAdd when
 * that level's strength is set (FrameDstScale as the scale), then blurs it into the other buffer at half size with
 * four passes of cPS2GraphicsMan::queueOffsetBlur (CopyIntensity, offset cLightGlow::m_PS2JitterTex "PS2 Texture
 * Jitter" * 16). The fourth strength composites the last level. It then
 * restores FRAME and XYOFFSET for the screen and calls cTextureMan::appendFixedPacketRef(mTexMan, @p pkt2). Caller: cPS2DeferManager_buildDmaChains.
 *
 * @param vself  the graphics manager (cPS2GraphicsMan)
 * @param idx  the view index
 * @param pkt2  passed to cTextureMan::appendFixedPacketRef
 * @param handle  in/out: the DMA ring's current main-memory address
 */
// PORT: ulong is 64-bit here (GIF packet words); the packet is written through the uncached mirror.
void cPS2GraphicsMan::queueLightGlowPass(int idx, void* pkt2, int* handle)
{
    if (cLightGlow::m_Enable == 0) {
        return;
    }
    if (cLightGlow::m_OverrideWP != 0) {
        copyLightGlow(idx);
    }
    sGmBloom_C790* glowParams = (sGmBloom_C790*)(&mLightGlow[0]) + idx;
    int alpha[4] = {
        (int)(cLightGlow::m_PS2IntensityTex0 * 127.5f),
        (int)(cLightGlow::m_PS2IntensityTex1 * 127.5f),
        (int)(glowParams->v[5] * 127.5f),
        (int)(glowParams->v[6] * 127.5f),
    };
    if (alpha[3] == 0 && alpha[2] == 0 && alpha[1] == 0 && alpha[0] == 0) {
        return;
    }
    int buf0 = mCurrentZBufferPage << 5;
    int bufs[2];
    bufs[0] = buf0;
    bufs[1] = buf0 + 0x400;
    int offset = (int)(cLightGlow::m_PS2JitterTex * 16.0f);
    int src = buf0;
    int th = 1 << cLightGlow::m_PS2CaptureSize;
    int tw = th;
    int x0 = ((sGmViews_C790*)this)->views[idx].x;
    int y0 = ((sGmViews_C790*)this)->views[idx].y;
    int w = ((sGmViews_C790*)this)->views[idx].w;
    int drawFbp = mCurrentFrameBufferPage;
    int viewHeight = ((sGmViews_C790*)this)->views[idx].h;
    int width = GetScreenWidth();
    int fbp32 = drawFbp << 5;
    queueOffsetBlur(fbp32, width, x0, y0, w, viewHeight, src, glowParams->v[3] * 127.5f, tw, th, 0, 1, handle);
    queueGreySubtract(
            src, tw, th, (int)(glowParams->v[0] * 127.5f), (int)(cLightGlow::m_PS2ModIntensity * 127.5f), handle);
    for (int i = 0; i < 3; i++) {
        if (alpha[i] != 0) {
            queueTextureAdd(src, tw, th, fbp32, x0, y0, w, viewHeight, alpha[i], (int)(glowParams->v[4] * 127.5f),
                            handle);
        }
        int psrc = src;
        int pw = tw;
        int ph = th;
        src = bufs[(i + 1) & 1];
        tw >>= 1;
        th >>= 1;
        queueOffsetBlur(psrc, pw, 0, 0, pw, ph, src, glowParams->v[2] * 127.5f, tw, th, offset, 4, handle);
    }
    if (alpha[3] != 0) {
        queueTextureAdd(src, tw, th, fbp32, x0, y0, w, viewHeight, alpha[3], (int)(glowParams->v[4] * 127.5f), handle);
    }
    ulong* gsPacket = (ulong*)(*handle | 0x30000000);
    unsigned int full = 0x1000;
    int offX = ((full - GetScreenWidth()) >> 1) << 4;
    int offY = ((full - GetScreenHeight()) >> 1) << 4;
    gsPacket[0] = 0x10000003;
    gsPacket[1] = 0;
    gsPacket[2] = 0x1000000000008002;
    gsPacket[3] = 0xE;
    gsPacket[4] = drawFbp | ((ulong)(GetScreenWidth() >> 6) << 16);
    gsPacket[5] = 76;
    gsPacket[6] = offX | ((ulong)offY << 32);
    gsPacket[7] = 0x18;
    gsPacket += 8;
    *handle = (int)gsPacket & 0x0FFFFFFF;
    mTexMan->appendFixedPacketRef((ulong**)pkt2);
}
#endif
