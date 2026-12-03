// Host platform layer: plat/gfx, the texture decoder (see texdecode.h).
//
// The GS swizzles every pixel storage mode into 8 KB pages of 32 blocks of 256 bytes. The layouts below are the GS
// User's Manual ones written as formulas (page = 64 x 32 PSMCT32, 128 x 64 PSMT8, 128 x 128 PSMT4 pixels), exactly as
// tools/port/tex_convert.py has them; its --selftest checks them against the retail GetTexel arithmetic.

#include <stdlib.h>
#include <string.h>

#include "texdecode.h"

// ---- GS local memory --------------------------------------------------------------------------------------------

/** Block number in a page for block column @p bx (0..7) and row @p by (0..3): PSMCT32 and PSMT8. */
static int Blk32(int bx, int by)
{
    return (bx & 1) | ((by & 1) << 1) | (((bx >> 1) & 1) << 2) | (((by >> 1) & 1) << 3) | ((bx >> 2) << 4);
}

/** Word (0..63) of pixel (@p x, @p y) in an 8 x 8 PSMCT32 block: 4 columns of 8 x 2. */
static int Word32(int x, int y)
{
    return ((y >> 1) << 4) | (x & 1) | ((x >> 1) << 2) | ((y & 1) << 1);
}

/** PSMT8 / PSMT4: in a column, rows 2-3 of even columns and rows 0-1 of odd ones are rotated by 4 words. */
static int Rot(int x, int y)
{
    return (x & 7) ^ ((((y >> 1) & 1) ^ ((y >> 2) & 1)) ? 4 : 0);
}

/** Byte (0..255) of pixel (@p x, @p y) in a 16 x 16 PSMT8 block. */
static int Byte8(int x, int y)
{
    return ((y >> 2) * 16 + Word32(Rot(x, y), y & 1)) * 4 + ((y >> 1) & 1) + ((x >> 3) << 1);
}

/** Nibble (0..511) of pixel (@p x, @p y) in a 32 x 16 PSMT4 block. */
static int Nib4(int x, int y)
{
    return ((y >> 2) * 16 + Word32(Rot(x, y), y & 1)) * 8 + ((y >> 1) & 1) + ((x >> 3) << 1);
}

static int sCol32[8][8], sCol8[16][16], sCol4[16][32], sBlk32[4][8], sBlk4[8][4];
static int sTablesReady;

static void InitTables()
{
    if (sTablesReady)
        return;
    for (int y = 0; y < 8; y++)
        for (int x = 0; x < 8; x++)
            sCol32[y][x] = Word32(x, y);
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++)
            sCol8[y][x] = Byte8(x, y);
        for (int x = 0; x < 32; x++)
            sCol4[y][x] = Nib4(x, y);
    }
    for (int by = 0; by < 4; by++)
        for (int bx = 0; bx < 8; bx++)
            sBlk32[by][bx] = Blk32(bx, by);
    for (int by = 0; by < 8; by++)
        for (int bx = 0; bx < 4; bx++)
            sBlk4[by][bx] = Blk32(by, bx);      // the PSMCT32 table transposed
    sTablesReady = 1;
}

/** Word address of a PSMCT32 pixel (base 0, @p bw in 64-pixel units). */
static int Addr32(int x, int y, int bw)
{
    int page = (x >> 6) + (y >> 5) * bw;
    return (page * 32 + sBlk32[(y >> 3) & 3][(x >> 3) & 7]) * 64 + sCol32[y & 7][x & 7];
}

/** Byte address of a PSMT8 pixel. Pages per row = bw >> 1, as the GS (and PCSX2) compute it. */
static int Addr8(int x, int y, int bw)
{
    int page = (x >> 7) + (y >> 6) * (bw >> 1);
    return (page * 32 + sBlk32[(y >> 4) & 3][(x >> 4) & 7]) * 256 + sCol8[y & 15][x & 15];
}

/** Nibble address of a PSMT4 pixel. */
static int Addr4(int x, int y, int bw)
{
    int page = (x >> 7) + (y >> 7) * (bw >> 1);
    return (page * 32 + sBlk4[(y >> 4) & 7][(x >> 5) & 3]) * 512 + sCol4[y & 15][x & 31];
}

static unsigned int Read32(const unsigned char* p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) | ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

/**
 * The indices of a @p w x @p h PSMT8 / PSMT4 level whose bytes were uploaded as an @p upw x @p uph PSMCT32 image
 * (cTextureMan_buildPixelUpload: BITBLTBUF DBW = (upw + 63) >> 6 at DBP 0; the texture is read with
 * TBW = (w + 63) >> 6).
 * @return 0 when two texels alias one address (a layout the GS cannot hold), else 1 with @p idx filled row-major
 */
static int Unswizzle(const unsigned char* data, int w, int h, int bpp, int upw, int uph, unsigned char* idx)
{
    int dbw = (upw + 63) >> 6;
    if (dbw < 1)
        dbw = 1;
    int tbw = (w + 63) >> 6;
    int maxWord = 0;
    for (int y = 0; y < uph; y++)
        for (int x = 0; x < upw; x++) {
            int a = Addr32(x, y, dbw);
            if (a > maxWord)
                maxWord = a;
        }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            int a = bpp == 8 ? Addr8(x, y, tbw) >> 2 : Addr4(x, y, tbw) >> 3;
            if (a > maxWord)
                maxWord = a;
        }
    unsigned int* mem = (unsigned int*)calloc((size_t)maxWord + 1, sizeof(unsigned int));
    unsigned char* seen = (unsigned char*)calloc((size_t)(maxWord + 1) * 8, 1);
    if (!mem || !seen) {
        free(mem);
        free(seen);
        return 0;
    }
    for (int y = 0; y < uph; y++)
        for (int x = 0; x < upw; x++)
            mem[Addr32(x, y, dbw)] = Read32(data + 4 * (y * upw + x));
    int ok = 1;
    for (int y = 0; y < h && ok; y++)
        for (int x = 0; x < w; x++) {
            int a = bpp == 8 ? Addr8(x, y, tbw) : Addr4(x, y, tbw);
            if (seen[a]) {
                ok = 0;
                break;
            }
            seen[a] = 1;
            if (bpp == 8)
                idx[y * w + x] = (unsigned char)(mem[a >> 2] >> ((a & 3) * 8));
            else
                idx[y * w + x] = (unsigned char)((mem[a >> 3] >> ((a & 7) * 4)) & 0xF);
        }
    free(mem);
    free(seen);
    return ok;
}

// ---- decoding ---------------------------------------------------------------------------------------------------

int GfxPowerOfTwo(int n)
{
    int p = 1;
    while (p < n)
        p <<= 1;
    return p;
}

int GfxShapeTexture(const void* shape, sGfxTexSource* out)
{
    const unsigned char* s = (const unsigned char*)shape;
    if (!s)
        return 0;
    unsigned int head = Read32(s);
    int type = (int)(head & 0xFF);
    unsigned int next = head >> 8;
    unsigned int flags = Read32(s + 12);
    out->mWidth = (short)(s[4] | (s[5] << 8));
    out->mHeight = (short)(s[6] | (s[7] << 8));
    out->mMipmaps = (int)(flags >> 28);
    out->mTexels = (flags & 0x1000) ? s + Read32(s + 16) : s + 16;
    out->mClut = 0;
    bool swizzled = (flags & 0x2000) != 0;
    if (type == 1 || type == 2) {
        out->mFormat = type == 1 ? (swizzled ? kGfxTexIndex4S : kGfxTexIndex4)
                                 : (swizzled ? kGfxTexIndex8S : kGfxTexIndex8);
        if (next) {
            const unsigned char* pal = s + next;
            out->mClut = (Read32(pal + 12) & 0x1000) ? pal + Read32(pal + 16) : pal + 16;
        }
    } else if (type == 3) {
        out->mFormat = kGfxTexARGB1555;
    } else {
        out->mFormat = kGfxTexARGB8888;     // the game's default: RGB24 / RGB16 shapes would be misread, as on the PS2
    }
    return 1;
}

/** Bits per texel of a format; 0 when unsupported. */
static int Bpp(int format)
{
    switch (format) {
    case kGfxTexARGB8888:
        return 32;
    case kGfxTexRGB888:
        return 24;
    case kGfxTexARGB1555:
        return 16;
    case kGfxTexIndex8:
    case kGfxTexIndex8S:
        return 8;
    case kGfxTexIndex4:
    case kGfxTexIndex4S:
        return 4;
    }
    return 0;
}

/** Logical index -> position in a 256-entry CSM1 CLUT as uploaded (bits 3 and 4 swapped). */
static int ClutIndex8(int i)
{
    return (i & 0xE7) | ((i & 0x08) << 1) | ((i & 0x10) >> 1);
}

int GfxGsAddress(int bpp, int x, int y, int bw)
{
    InitTables();
    return bpp == 32 ? Addr32(x, y, bw) : (bpp == 8 ? Addr8(x, y, bw) : Addr4(x, y, bw));
}

const unsigned char* GfxLevelData(const sGfxTexSource* src, int level)
{
    int bpp = Bpp(src->mFormat), w = src->mWidth, h = src->mHeight;
    const unsigned char* data = src->mTexels;
    for (int lv = 0; lv < level; lv++) {        // cTextureMan_buildPixelUpload: each level at least 0x100 bytes
        int size = (w >> lv) * (h >> lv) * bpp / 8;
        data += size < 256 ? 256 : size;
    }
    return data;
}

int GfxTexelBits(int format)
{
    return Bpp(format);
}

void GfxSwizzledUploadSize(const sGfxTexSource* src, int level, int* upw, int* uph)
{
    int w = src->mWidth, h = src->mHeight;
    if (Bpp(src->mFormat) == 8)
        *upw = (w >> 1) >> level, *uph = (h >> 1) >> level;
    else if (w == h)
        *upw = (w >> 1) >> level, *uph = (h >> 2) >> level;
    else
        *upw = (w >> 2) >> level, *uph = (h >> 1) >> level;
    *upw = *upw < 1 ? 1 : *upw;
    *uph = *uph < 1 ? 1 : *uph;
}

unsigned char* GfxLevelIndices(const sGfxTexSource* src, int level)
{
    InitTables();
    int bpp = Bpp(src->mFormat);
    int lw = src->mWidth >> level, lh = src->mHeight >> level;
    if ((bpp != 8 && bpp != 4) || !src->mTexels || lw < 1 || lh < 1)
        return 0;
    const unsigned char* data = GfxLevelData(src, level);
    unsigned char* idx = (unsigned char*)malloc((size_t)lw * lh);
    if (!idx)
        return 0;
    int ok = 1;
    if (src->mFormat == kGfxTexIndex8S || src->mFormat == kGfxTexIndex4S) {
        int upw, uph;
        GfxSwizzledUploadSize(src, level, &upw, &uph);
        ok = Unswizzle(data, lw, lh, bpp, upw, uph, idx);
    } else if (bpp == 8) {
        memcpy(idx, data, (size_t)lw * lh);
    } else {
        for (int i = 0; i < lw * lh; i++)
            idx[i] = (unsigned char)((data[i >> 1] >> ((i & 1) * 4)) & 0xF);
    }
    if (!ok) {
        free(idx);
        return 0;
    }
    return idx;
}

int GfxDecodeTexels(const sGfxTexSource* src, int level, unsigned char* out, int outStride)
{
    InitTables();
    int bpp = Bpp(src->mFormat);
    int w = src->mWidth, h = src->mHeight;
    if (!bpp || !src->mTexels || w <= 0 || h <= 0 || level < 0)
        return 0;
    const unsigned char* data = GfxLevelData(src, level);
    int lw = w >> level, lh = h >> level;
    if (lw < 1 || lh < 1)
        return 0;

    if (bpp >= 16) {
        for (int y = 0; y < lh; y++) {
            unsigned char* o = out + y * outStride;
            for (int x = 0; x < lw; x++, o += 4) {
                const unsigned char* t = data + (y * lw + x) * (bpp / 8);
                if (bpp == 32) {
                    o[0] = t[0], o[1] = t[1], o[2] = t[2], o[3] = t[3];
                } else if (bpp == 24) {
                    o[0] = t[0], o[1] = t[1], o[2] = t[2], o[3] = 0x80;     // TEXA.TA0
                } else {
                    unsigned int v = t[0] | (t[1] << 8);
                    o[0] = (unsigned char)((v & 31) << 3);
                    o[1] = (unsigned char)(((v >> 5) & 31) << 3);
                    o[2] = (unsigned char)(((v >> 10) & 31) << 3);
                    o[3] = 0x80;                // TEXA TA0 = TA1 = 0x80, AEM 0: opaque whatever the A bit
                }
            }
        }
        return 1;
    }

    // Paletted: the indices (linear, or through the GS model), then the CLUT.
    unsigned char* idx = GfxLevelIndices(src, level);
    int ok = idx != 0;
    if (ok) {
        static const unsigned char kNoClut[4] = {0, 0, 0, 0};
        for (int y = 0; y < lh; y++) {
            unsigned char* o = out + y * outStride;
            for (int x = 0; x < lw; x++, o += 4) {
                int i = idx[y * lw + x];
                const unsigned char* c = src->mClut ? src->mClut + 4 * (bpp == 8 ? ClutIndex8(i) : i) : kNoClut;
                o[0] = c[0], o[1] = c[1], o[2] = c[2], o[3] = c[3];
            }
        }
    }
    free(idx);
    return ok;
}

unsigned char* GfxDecodeTexture(const sGfxTexSource* src, int* pow2Width, int* pow2Height)
{
    if (src->mWidth <= 0 || src->mHeight <= 0)
        return 0;
    int pw = GfxPowerOfTwo(src->mWidth), ph = GfxPowerOfTwo(src->mHeight);
    unsigned char* out = (unsigned char*)calloc((size_t)pw * ph, 4);
    if (!out)
        return 0;
    if (!GfxDecodeTexels(src, 0, out, pw * 4)) {
        free(out);
        return 0;
    }
    *pow2Width = pw;
    *pow2Height = ph;
    return out;
}

unsigned char* GfxDecodeMipChain(const sGfxTexSource* src, const unsigned char* level0, int* levels)
{
    int w = src->mWidth, h = src->mHeight;
    size_t bytes = (size_t)w * h * 4;
    int n = 1;
    for (; n <= src->mMipmaps && (w >> n) > 0 && (h >> n) > 0; n++)
        bytes += (size_t)(w >> n) * (size_t)(h >> n) * 4;
    unsigned char* chain = (unsigned char*)malloc(bytes);
    *levels = 1;
    if (!chain)
        return 0;
    memcpy(chain, level0, (size_t)w * h * 4);
    unsigned char* out = chain + (size_t)w * h * 4;
    for (int k = 1; k < n; k++) {
        int lw = w >> k, lh = h >> k;
        if (!GfxDecodeTexels(src, k, out, lw * 4))
            break;
        out += (size_t)lw * lh * 4;
        *levels = k + 1;
    }
    return chain;
}

void GfxFreeTexture(unsigned char* texels)
{
    free(texels);
}
