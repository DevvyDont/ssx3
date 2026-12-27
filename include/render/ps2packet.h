#ifndef RENDER_PS2PACKET_H
#define RENDER_PS2PACKET_H

// The packets the renderer builds. A packet is a chain of DMA tags, each followed by the data it sends to VIF1, the
// unit in front of the vector unit VU1. VIF1 carries out VIF codes: unpack data into VU1's memory, start a VU1 program,
// or pass data on to the GIF. The GIF feeds the GS, which draws: a GIF tag says how the data after it is laid out, most
// often as A+D, a register's value and its number. Every tag takes a quadword or half of one; names and layouts are the
// hardware manuals' (EE User's Manual, GS User's Manual).

#include "common.h"

typedef int quadword __attribute__((mode(TI)));     // moved whole, by a 128-bit register

// The same where gcc is to know what it holds: its copies are not moved past others.
struct sQuadword {
    unsigned int word[4];
} __attribute__((aligned(16)));

// What a DMA tag asks for. CNT and RET are followed by their data, REF points to it; NEXT and CALL go on elsewhere,
// RET comes back after a CALL, END ends the chain.
enum eDMATagID {
    kDMATag_REFE = 0, kDMATag_CNT = 1, kDMATag_NEXT = 2, kDMATag_REF = 3, kDMATag_REFS = 4, kDMATag_CALL = 5,
    kDMATag_RET = 6, kDMATag_END = 7
};

// The first doubleword of a DMA tag; the second, for VIF1, may hold two VIF codes.
#define DMA_TAG(id, quadwords) (((id) << 28) | (quadwords))
#define DMA_REF(quadwords, address) ((ulong)DMA_TAG(kDMATag_REF, quadwords) | ((ulong)(int)(address) << 32))
#define DMA_NEXT(address) (((ulong)(unsigned int)(address) << 32) | DMA_TAG(kDMATag_NEXT, 0))
#define DMA_CALL(address) (((ulong)(unsigned int)(address) << 32) | DMA_TAG(kDMATag_CALL, 0))

// Memory seen past the data cache: the DMA reads what was written there without a flush.
#define UNCACHED(address) ((ulong*)((unsigned int)(address) | 0x30000000))
#define PHYSICAL(address) ((ulong*)((unsigned int)(address) & 0x0FFFFFFF))

enum eVIFCommand {
    kVIF_NOP = 0x00, kVIF_STCYCL = 0x01, kVIF_ITOP = 0x04, kVIF_STMOD = 0x05, kVIF_FLUSHE = 0x10, kVIF_FLUSH = 0x11,
    kVIF_MSCAL = 0x14, kVIF_STMASK = 0x20, kVIF_STROW = 0x30, kVIF_DIRECT = 0x50, kVIF_UNPACK = 0x60
};

// The data format of an UNPACK code.
enum eVIFUnpackFormat {
    kVIF_UNPACK_S_32 = 0, kVIF_UNPACK_S_16 = 1, kVIF_UNPACK_S_8 = 2, kVIF_UNPACK_V2_32 = 4, kVIF_UNPACK_V2_16 = 5,
    kVIF_UNPACK_V2_8 = 6, kVIF_UNPACK_V3_32 = 8, kVIF_UNPACK_V3_16 = 9, kVIF_UNPACK_V3_8 = 10, kVIF_UNPACK_V4_32 = 12,
    kVIF_UNPACK_V4_16 = 13, kVIF_UNPACK_V4_8 = 14, kVIF_UNPACK_V4_5 = 15
};

#define VIF_CODE(command, count, immediate) \
    (((unsigned int)(command) << 24) | ((count) << 16) | (immediate))
#define VIF_PAIR(first, second) ((ulong)(unsigned int)(first) | ((ulong)(unsigned int)(second) << 32))
#define VIF_PACK_EVENLY VIF_CODE(kVIF_STCYCL, 0, 0x0101)    // the UNPACKs that follow skip nothing
// Quadwords to VU1's memory at @p address, or with VIF_DOUBLE_BUFFER to that place in the half being filled.
#define VIF_UNPACK_QUADS(count, address) VIF_CODE(kVIF_UNPACK | kVIF_UNPACK_V4_32, count, address)
#define VIF_DOUBLE_BUFFER 0x8000
// The same for other formats, through the mask that STMASK sets: two bits for each word of four quadwords, 01 to take
// it from the row registers (STROW) instead.
#define VIF_UNPACK_MASKED(format, count, address) VIF_CODE(kVIF_UNPACK | 0x10 | (format), count, address)
#define VIF_MASK_W_FROM_ROW 0x40404040
#define VIF_MASK_ZW_FROM_ROW 0x50505050
// Starts a VU1 program: by its number of instructions from the start, or by its symbol (an instruction takes 8 bytes).
#define VIF_START(instruction) ((instruction) | ((unsigned int)kVIF_MSCAL << 24))
#define VIF_MSCAL(program) VIF_START((unsigned int)(program) >> 3)
#define VIF_DIRECT(quadwords) VIF_CODE(kVIF_DIRECT, 0, quadwords)

// The registers a GIF tag lists, four bits each, the first lowest.
enum eGIFRegister {
    kGIF_PRIM = 0, kGIF_RGBAQ = 1, kGIF_ST = 2, kGIF_UV = 3, kGIF_XYZF2 = 4, kGIF_XYZ2 = 5, kGIF_AD = 14, kGIF_NOP = 15
};
// The two lists that the strips' vertices use.
enum eGIFRegisterList { kGIFList_ST_RGBAQ_XYZF2 = 0x412, kGIFList_NOP_RGBAQ_XYZF2 = 0x41F };
enum eGIFFormat { kGIF_PACKED = 0, kGIF_REGLIST = 1, kGIF_IMAGE = 2 };

#define GIF_TAG(loops, end, hasPrim, prim, format, numRegisters)                                            \
    ((ulong)(loops) | ((ulong)(end) << 15) | ((ulong)(hasPrim) << 46) | ((ulong)(prim) << 47) |             \
     ((ulong)(format) << 58) | ((ulong)(numRegisters) << 60))

enum eGSRegister {
    kGS_PRIM = 0x00, kGS_RGBAQ = 0x01, kGS_ST = 0x02, kGS_UV = 0x03, kGS_XYZF2 = 0x04, kGS_XYZ2 = 0x05,
    kGS_TEX0_1 = 0x06, kGS_TEX0_2 = 0x07, kGS_CLAMP_1 = 0x08, kGS_CLAMP_2 = 0x09, kGS_TEX1_1 = 0x14, kGS_TEX1_2 = 0x15,
    kGS_XYOFFSET_1 = 0x18, kGS_XYOFFSET_2 = 0x19, kGS_PRMODECONT = 0x1A, kGS_TEX2_1 = 0x16, kGS_TEX2_2 = 0x17,
    kGS_MIPTBP1_1 = 0x34, kGS_MIPTBP1_2 = 0x35, kGS_MIPTBP2_1 = 0x36, kGS_MIPTBP2_2 = 0x37,
    kGS_SCANMSK = 0x22, kGS_TEXA = 0x3B,
    kGS_FOGCOL = 0x3D, kGS_TEXFLUSH = 0x3F, kGS_SCISSOR_1 = 0x40, kGS_SCISSOR_2 = 0x41,
    kGS_ALPHA_1 = 0x42, kGS_ALPHA_2 = 0x43, kGS_DIMX = 0x44, kGS_DTHE = 0x45, kGS_COLCLAMP = 0x46, kGS_TEST_1 = 0x47,
    kGS_TEST_2 = 0x48, kGS_PABE = 0x49, kGS_FBA_1 = 0x4A, kGS_FBA_2 = 0x4B, kGS_FRAME_1 = 0x4C, kGS_FRAME_2 = 0x4D,
    kGS_ZBUF_1 = 0x4E, kGS_ZBUF_2 = 0x4F,
    kGS_BITBLTBUF = 0x50, kGS_TRXPOS = 0x51, kGS_TRXREG = 0x52, kGS_TRXDIR = 0x53,
    kGS_FINISH = 0x61
};

// PRIM: what the vertices make, and how it is drawn.
enum eGSPrim {
    kPRIM_Triangle = 3, kPRIM_Strip = 4, kPRIM_Fan = 5, kPRIM_Sprite = 6, kPRIM_Smooth = 0x8,
    kPRIM_Textured = 0x10, kPRIM_Blended = 0x40, kPRIM_ByUV = 0x100,
    kPRIM_Context2 = 0x200,         // with the second set of the GS's registers
    kPRIM_TexturedStrip = kPRIM_Strip | kPRIM_Smooth | kPRIM_Textured | kPRIM_Blended,
    kPRIM_TexturedFan = kPRIM_Fan | kPRIM_Smooth | kPRIM_Textured | kPRIM_Blended
};

// The registers' values.
#define GS_RGBAQ(r, g, b, a, q) \
    ((ulong)(r) | ((ulong)(g) << 8) | ((ulong)(b) << 16) | ((ulong)(a) << 24) | ((ulong)(q) << 32))
#define GS_ST(s, t) ((ulong)(s) | ((ulong)(t) << 32))
#define GS_UV(u, v) ((ulong)(u) | ((ulong)(v) << 16))                               // in sixteenths of a texel
#define GS_XYOFFSET(x, y) ((ulong)(x) | ((ulong)(y) << 32))                         // the same
#define GS_XYZ(x, y, z) ((ulong)(x) | ((ulong)(y) << 16) | ((ulong)(z) << 32))     // x and y in sixteenths of a pixel
#define GS_FRAME(page, width64, format, keepMask) \
    ((ulong)(page) | ((ulong)(width64) << 16) | ((ulong)(format) << 24) | ((ulong)(keepMask) << 32))
#define GS_ZBUF(page, format, noWrite) ((ulong)((page) | (((format) & 0xF) << 24)) | ((ulong)(noWrite) << 32))
enum eGSDepthTest { kGS_ZTST_NEVER = 0, kGS_ZTST_ALWAYS = 1, kGS_ZTST_GEQUAL = 2, kGS_ZTST_GREATER = 3 };
#define GS_TEST_DEPTH(depthTest) ((1 << 16) | ((depthTest) << 17))
// and only where the frame buffer's alpha bit is set, or clear
#define GS_TEST_MARKED(depthTest) (GS_TEST_DEPTH(depthTest) | (1 << 14) | (1 << 15))
#define GS_TEST_UNMARKED(depthTest) (GS_TEST_DEPTH(depthTest) | (1 << 14))

// What is drawn: triangles in pairs that make a rectangle, with a texture, blended, the texture's place in texels (UV).
enum eGSPrim {
    kGSPrim_Sprite = 6, kGSPrim_Textured = 1 << 4, kGSPrim_Blended = 1 << 6, kGSPrim_TexelCoords = 1 << 8
};
enum eGSTextureFunction { kGS_MODULATE = 0, kGS_DECAL = 1 };     // times the vertex's colour, or as it is
// A texture without a palette: 1 << widthLog by 1 << heightLog texels, with its own alpha.
#define GS_TEX0(block, width64, format, widthLog, heightLog, function)                                     \
    ((ulong)(block) | ((ulong)(width64) << 14) |                                                           \
     (((ulong)(format) << 20) | ((ulong)(widthLog) << 26) | ((ulong)(heightLog) << 30) | ((ulong)1 << 34) | \
      ((ulong)(function) << 35)))
// and a palette of 32-bit colours, loaded when this is set
#define GS_TEX0_PALETTE(block) ((ulong)(block) << 37)
#define GS_TEX0_LOAD_PALETTE ((ulong)1 << 61)
// Every field, by the manual's names.
#define GS_SET_TEX0(tbp, tbw, psm, tw, th, tcc, tfx, cbp, cpsm, csm, csa, cld)                             \
    ((ulong)(tbp) | ((ulong)(tbw) << 14) | ((ulong)(psm) << 20) | ((ulong)(tw) << 26) |                    \
     ((ulong)(th) << 30) | ((ulong)(tcc) << 34) | ((ulong)(tfx) << 35) | ((ulong)(cbp) << 37) |            \
     ((ulong)(cpsm) << 51) | ((ulong)(csm) << 55) | ((ulong)(csa) << 56) | ((ulong)(cld) << 61))
#define GS_SET_TEX1(lcm, mxl, mmag, mmin, l, k)                                                            \
    ((ulong)(lcm) | ((ulong)(mxl) << 2) | ((ulong)(mmag) << 5) | ((ulong)(mmin) << 6) |                    \
     ((ulong)(l) << 19) | ((ulong)(k) << 32))
#define GS_TEX1_SMOOTH ((1 << 5) | (1 << 6))
#define GS_CLAMP_BOTH 5
#define GS_CLAMP_REGION(left, right, top, bottom)                                                          \
    ((ulong)((2 << 0) | (2 << 2)) | ((ulong)(left) << 4) | ((ulong)(right) << 14) | ((ulong)(top) << 24) | \
     ((ulong)(bottom) << 34))
#define GS_TEXA(alpha) ((ulong)(alpha) << 32)
// Blending: (a - b) * c + d, with 128 as 1 for c.
enum eGSBlendColour { kGSBlend_Source = 0, kGSBlend_Dest = 1, kGSBlend_Zero = 2 };
enum eGSBlendAlpha { kGSBlend_SourceAlpha = 0, kGSBlend_DestAlpha = 1, kGSBlend_Fix = 2 };
#define GS_ALPHA(a, b, c, d) ((a) | ((b) << 2) | ((c) << 4) | ((d) << 6))
#define GS_ALPHA_FIX(a, b, d, fix) (GS_ALPHA(a, b, kGSBlend_Fix, d) | ((ulong)(fix) << 32))
#define GS_Q_ONE 0x3F800000     // 1.0f

// The drawing's bounds: first and last pixel. Of a rectangle, and of a tDeferViewPort.
#define GS_SCISSOR_RECT(x, y, w, h)                                                                        \
    ((ulong)(x) | ((ulong)((x) + (w) - 1) << 16) | ((ulong)(y) << 32) | ((ulong)((y) + (h) - 1) << 48))
#define GS_SCISSOR(port)                                                                                   \
    ((ulong)(port).x | ((ulong)((port).x + ((port).w - 1)) << 16) | ((ulong)(port).y << 32) |              \
     ((ulong)((port).y + ((port).h - 1)) << 48))
// Puts the middle of a buffer at 2048, 2048, the middle of the GS's space.
#define GS_XYOFFSET_CENTRED(width, height)                                                                 \
    ((ulong)((0x800 - ((width) >> 1)) << 4) | ((ulong)((0x800 - ((height) >> 1)) << 4) << 32))

// Copies quadwords into a packet and moves on past them.
static inline void copyQuads(ulong*& packet, const void* data, int count)
{
    const sQuadword* from = (const sQuadword*)data;
    sQuadword* to = (sQuadword*)packet;
    sQuadword* end = to + count;
    while (to != end) {
        *to++ = *from++;
    }
    packet = (ulong*)to;
}

// A block of register writes (A+D) being filled in: @p begin leaves room for the header, end() writes it.
struct sGifPacket {
    int count;      // 0x0  the writes so far, a quadword each
    ulong* cur;     // 0x4
    ulong* base;    // 0x8

    void addScissor(int x, int w, int y, int height);
    void addTexFlush();
    void addAlpha(int mode, int fix, int ctx);
    void addClamp(int mode, int ctx);
    void addZBuf(unsigned int zbp, unsigned int psm, int zmsk, int ctx);
    void addTest(int ztest, int atest, unsigned int aref, int ctx);
    void writeHeader(ulong** pp, int mode);
};


extern ulong gsPacket_headerBuffer[];

#endif // RENDER_PS2PACKET_H
