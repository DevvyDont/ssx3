#include "common.h"
#include "render/bxps2tex.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/memory.h"
#include "libc.h"
#include "render/lightman.h"
#include "worldpainter/worldpainterman.h"

//100%
INCLUDE_ASM("render/ps2texreorder", cVisualEffectsTest_update__FPv);
#ifdef SKIP_ASM
/**
 * Per-frame update of the debug visual-effects test object: does nothing.
 *
 * Slot 2 of vt_00492FD0 (cVisualEffect's update slot); On Tour's update is empty too.
 */
void cVisualEffectsTest::update()
{
}
#endif


//100%
INCLUDE_ASM("render/ps2texreorder", cVisualEffectsTest_render__FPv);
#ifdef SKIP_ASM
/**
 * Render pass of the debug visual-effects test object: renders the world painter.
 *
 * Only calls cWorldPainterManRender (On Tour cWorldPainterManRender). Slot 3 of vt_00492FD0 (cVisualEffect's render
 * slot).
 */
void cVisualEffectsTest::render()
{
    cWorldPainterManRender();
}
#endif

//100%
INCLUDE_ASM("render/ps2texreorder", tex_reorder4BitBlock);
#ifdef SKIP_ASM
#include "fakematch.h"
#include "render/graphicsman.h"
extern unsigned int tex_reorder4BitTable[];

/**
 * Reorders one 256-byte block of 4-bit texels by the nibble table tex_reorder4BitTable.
 *
 * Four passes of 64 source bytes; each output byte packs two nibbles picked by table entries (bit 0 = which nibble, the
 * rest = byte index), and odd passes use the table's second half. @p self is unused. Caller: tex_rearrange4BitTile.
 *
 * @param src  the source block
 * @param dst  the 256-byte output
 * @return 0
 */
// FAKEMATCH: variable reuse (`a` holds both table entries, `x` both byte indices, so each second value shares its
// first value's register and sched1 keeps the second load after the first value's last use) plus a register pin
// `register unsigned char* d FM_REG("$16") = dst;` (fakematch.h; global-alloc tie between dst and the outer i+1);
// plain form (separate a/b and index locals, no pin) 77.33%, reuse without the pin 96.45%.
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
extern "C" int tex_reorder4BitBlock(void* self, unsigned char* src, unsigned char* dst)
{
    register unsigned char* outBytes FM_REG("$16") = dst;
    unsigned int n = 0;
    unsigned int i;
    for (i = 0; i < 4; i++) {
        unsigned int k = (i & 1) << 7;
        unsigned int j;
        for (j = 0; j < 16; j++) {
            unsigned int* tablePtr = &tex_reorder4BitTable[k];
            unsigned int column;
            for (column = 0; column < 4; column++) {
                unsigned int entry = *tablePtr++;
                int sa = (entry & 1) * 4;
                unsigned int x = entry >> 1;
                unsigned char* pa = &src[x];
                entry = *tablePtr++;
                k += 2;
                int sb = (entry & 1) * 4;
                x = entry >> 1;
                int lo = (*pa & (0xF << sa)) >> sa;
                unsigned char hi = (src[x] & (0xF << sb)) >> sb;
                outBytes[n] = lo | ((hi * 0x10) & ~0xF);
                n++;
            }
        }
        src += 0x40;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2texreorder", tex_reorder8BitBlock);
#ifdef SKIP_ASM
/**
 * Reorders one 256-byte block of 8-bit texels by the index table tex_reorder8BitTable.
 *
 * Four passes of 64 source bytes, odd passes using the table's second half. @p self is unused. Caller: tex_rearrange8BitTile.
 *
 * @param src  the source block
 * @param dst  the 256-byte output
 * @return 0
 */
extern "C" int tex_reorder8BitBlock(void* self, unsigned char* src, unsigned char* dst)
{
    unsigned int n = 0;
    unsigned int i;
    for (i = 0; i < 4; i++) {
        unsigned int k = (i & 1) * 64;
        unsigned int j;
        for (j = 0; j < 16; j++) {
            unsigned int column;
            for (column = 0; column < 4; column++) {
                dst[n] = src[tex_reorder8BitTable[k]];
                k++;
                n++;
            }
        }
        src += 0x40;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/ps2texreorder", tex_rearrange4BitTile);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sRow16_F9C0 {
    unsigned char b[16];
};

struct sRow32_F9C0 {
    unsigned char b[32];
};

/**
 * Rearranges a 4-bit texture block by block: each 32x16 block is reordered with tex_reorder4BitBlock and placed where the
 * tables tex_4BitBlockOrderTable and tex_4BitSlotTable say.
 *
 * Reads @p w / 32 by @p height / 16 blocks from @p src (row pitch 0x40 bytes) and writes 8 rows of 32 bytes per block to @p
 * dst (row pitch 0x100). The pitches are fixed, so it only fits 128-texel-wide images. Caller: tex_rearrange4BitTexture (128x128
 * tiles).
 *
 * @param w  the width in texels
 * @param height  the height in texels
 * @param src  the source texels
 * @param dst  the output
 * @return 0
 */
extern "C" int tex_rearrange4BitTile(void* self, int w, int height, unsigned char* src, unsigned char* dst)
{
    int xmap[32];
    int ymap[32];
    unsigned char block[0x100];
    unsigned char out[0x100];
    int n = 0;
    int i;
    int j;
    int k;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            int slot = tex_4BitSlotTable[n++];
            xmap[slot] = j;
            ymap[slot] = i;
        }
    }
    int bw = w / 32;
    int bh = height / 16;
    int spitch = 0x40;
    int dpitch = 0x100;
    memset(block, 0, 0x100);
    memset(out, 0, 0x100);
    for (i = 0; i < bh; i++) {
        for (j = 0; j < bw; j++) {
            int id = tex_4BitBlockOrderTable[i * bw + j];
            sRow16_F9C0* srcRow = (sRow16_F9C0*)(src + (i * 16) * spitch + j * 16);
            sRow16_F9C0* blockRow = (sRow16_F9C0*)block;
            for (k = 0; k < 16; k++) {
                *blockRow = *srcRow;
                blockRow++;
                srcRow += 4;
            }
            tex_reorder4BitBlock(self, block, out);
            sRow32_F9C0* outRow = (sRow32_F9C0*)out;
            sRow32_F9C0* dstRow = (sRow32_F9C0*)(dst + (ymap[id] * 8) * dpitch + xmap[id] * 32);
            for (k = 0; k < 8; k++) {
                *dstRow = *outRow;
                outRow++;
                dstRow += 8;
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2texreorder", tex_rearrange8BitTile);
#ifdef SKIP_ASM
struct sRow16_FC48 {
    unsigned char b[16];
};

struct sRow32_FC48 {
    unsigned char b[32];
};


/**
 * Rearranges an 8-bit texture block by block: each 16x16 block is reordered with tex_reorder8BitBlock and placed where the
 * tables tex_8BitBlockOrderTable and tex_8BitSlotTable say.
 *
 * Reads @p w / 16 by @p height / 16 blocks from @p src (row pitch 0x80 bytes) and writes 8 rows of 32 bytes per block to @p
 * dst (row pitch 0x100). Caller: tex_rearrange8BitTexture (128x64 tiles).
 *
 * @param w  the width in texels
 * @param height  the height in texels
 * @param src  the source texels
 * @param dst  the output
 * @return 0
 */
extern "C" int tex_rearrange8BitTile(void* self, int w, int height, unsigned char* src, unsigned char* dst)
{
    int xmap[32];
    int ymap[32];
    unsigned char block[0x100];
    unsigned char out[0x100];
    int n = 0;
    int i;
    int j;
    int k;
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            int slot = tex_8BitSlotTable[n++];
            xmap[slot] = j;
            ymap[slot] = i;
        }
    }
    int bw = w / 16;
    int bh = height / 16;
    int spitch = 0x80;
    int dpitch = 0x100;
    memset(block, 0, 0x100);
    memset(out, 0, 0x100);
    for (i = 0; i < bh; i++) {
        for (j = 0; j < bw; j++) {
            int id = tex_8BitBlockOrderTable[i * bw + j];
            sRow16_FC48* srcRow = (sRow16_FC48*)(src + (i * 16) * spitch + j * 16);
            sRow16_FC48* blockRow = (sRow16_FC48*)block;
            for (k = 0; k < 16; k++) {
                *blockRow = *srcRow;
                blockRow++;
                srcRow += 8;
            }
            tex_reorder8BitBlock(self, block, out);
            sRow32_FC48* outRow = (sRow32_FC48*)out;
            sRow32_FC48* dstRow = (sRow32_FC48*)(dst + (ymap[id] * 8) * dpitch + xmap[id] * 32);
            for (k = 0; k < 8; k++) {
                *dstRow = *outRow;
                outRow++;
                dstRow += 8;
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2texreorder", tex_rearrange4BitTexture);
#ifdef SKIP_ASM
extern "C" void* func_0041605C(void* dst, const void* src, int n);

/**
 * Rearranges a 4-bit texture whose sides are powers of two from 1 to 1024, in 128x128 tiles through tex_rearrange4BitTile.
 *
 * Each tile is gathered into a buffer at pitch 0x40, rearranged, and copied out at half the rows and twice the pitch.
 * No caller.
 *
 * @param w  the width in texels
 * @param height  the height in texels
 * @param src  the source texels
 * @param dst  the output
 * @return 0, or -1 when a side is not a power of two up to 1024
 */
extern "C" int tex_rearrange4BitTexture(void* self, int w, int height, unsigned char* src, unsigned char* dst)
{
    unsigned char tile[0x2000];
    unsigned char out[0x2000];
    int i;
    int j;
    int k;

    for (i = 0; i < cTextureMan::kNumTexSides; i++) {
        if (w == (0x400 >> i))
            break;
    }
    if (i == cTextureMan::kNumTexSides)
        return -1;
    memset(tile, 0, 0x2000);
    memset(out, 0, 0x2000);
    for (i = 0; i < cTextureMan::kNumTexSides; i++) {
        if (height == (0x400 >> i))
            break;
    }
    if (i == cTextureMan::kNumTexSides)
        return -1;

    int nx = (w - 1) / 128 + 1;
    int ny = (height - 1) / 128 + 1;
    int srow;
    int nrows;
    int drows;
    int drow;
    if (nx == 1) {
        srow = w / 2;
        drows = w / 4;
    } else {
        srow = 0x40;
        drows = 0x20;
    }
    if (ny == 1) {
        nrows = height;
        drow = height * 2;
    } else {
        drow = 0x100;
        nrows = 0x80;
    }

    for (i = 0; i < ny; i++) {
        for (j = 0; j < nx; j++) {
            unsigned char* tileDst = tile;
            unsigned char* srcRow = src + srow * (nx << 7) * i + srow * j;
            for (k = 0; k < nrows; k++) {
                func_0041605C(tileDst, srcRow, srow);
                srcRow += srow * nx;
                tileDst += 0x40;
            }
            tex_rearrange4BitTile(self, 0x80, 0x80, tile, out);
            unsigned char* outRow = out;
            unsigned char* dstRow = dst + drow * (nx << 5) * i + drow * j;
            for (k = 0; k < drows; k++) {
                func_0041605C(dstRow, outRow, drow);
                dstRow += drow * nx;
                outRow += 0x100;
            }
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/ps2texreorder", tex_rearrange8BitTexture);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 1223)
extern "C" int tex_rearrange8BitTile_0198(void* self, int w, int h, unsigned char* src, unsigned char* dst) __asm__("tex_rearrange8BitTile");

extern "C" void* func_0041605C_0198(void* dst, void* src, int n) __asm__("func_0041605C");

/**
 * Rearranges an 8-bit texture whose sides are powers of two from 1 to 1024, in 128x64 tiles through tex_rearrange8BitTile.
 *
 * Each tile is gathered into a buffer at pitch 0x80, rearranged, and copied out at half the rows and twice the pitch.
 * Caller: cTextureMan::rearrangeMipLevels.
 *
 * @param w  the width in texels
 * @param height  the height in texels
 * @param src  the source texels
 * @param dst  the output
 * @return 0, or -1 when a side is not a power of two up to 1024
 */
extern "C" int tex_rearrange8BitTexture(cTextureMan* self, int w, int height, unsigned char* src, unsigned char* dst)
{
    unsigned char bufA[0x2000];
    unsigned char bufB[0x2000];
    int i;
    int j;
    int k;
    for (i = 0; i < cTextureMan::kNumTexSides; i++) {
        if (w == (0x400 >> i))
            break;
    }
    if (i == cTextureMan::kNumTexSides)
        return -1;
    for (i = 0; i < cTextureMan::kNumTexSides; i++) {
        if (height == (0x400 >> i))
            break;
    }
    if (i == cTextureMan::kNumTexSides)
        return -1;
    memset(bufA, 0, 0x2000);
    memset(bufB, 0, 0x2000);
    int qw = (w - 1) / 128;
    int rows = (height - 1) / 64 + 1;
    int cols = qw + 1;
    int bw;
    int bs;
    int th;
    int th2;
    if (qw == 0) {
        bw = w;
        bs = bw * 2;
    } else {
        bw = 0x80;
        bs = 0x100;
    }
    if (rows == 1) {
        th = height;
        th2 = height / 2;
    } else {
        th = 0x40;
        th2 = 0x20;
    }
    for (i = 0; i < rows; i++) {
        int colsTimes64 = cols << 6;
        int sstep = bw * colsTimes64;
        for (j = 0; j < cols; j++) {
            unsigned char* srcRow = src + sstep * i + bw * j;
            unsigned char* bufARow = bufA;
            for (k = 0; k < th; k++) {
                func_0041605C_0198(bufARow, srcRow, bw);
                srcRow += bw * cols;
                bufARow += 0x80;
            }
            tex_rearrange8BitTile_0198(self, 0x80, 0x40, bufA, bufB);
            int dstep = bs * th2 * cols;
            unsigned char* dstRow = dst + dstep * i + bs * j;
            unsigned char* bufBRow = bufB;
            for (k = 0; k < th2; k++) {
                func_0041605C_0198(dstRow, bufBRow, bs);
                dstRow += bs * cols;
                bufBRow += 0x100;
            }
        }
    }
    return 0;
}
#endif
