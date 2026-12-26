#include "common.h"
#include "ealib/shape.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("ealib/realshape/unpackf", decodeAlpha);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Decodes one 4x4 alpha block into the alpha bytes of dst: mode 3 is DXT3 (explicit 4-bit alpha),
// anything else is DXT5 (two endpoints + 3-bit indices).
// NOTE: the DXT3 path steps through dst as `unsigned long` (64-bit on the EE), not as 32-bit pixels.
// PORT: callers declare decodeAlpha with char* parameters; defined under an asm label.
extern "C" void decodeAlpha_impl(ulong* dst, int stride, unsigned char* src, int mode) __asm__("decodeAlpha");
/**
 * Decodes the alpha of one DXT block into the alpha bytes of its 4x4 texels.
 *
 * Mode 3 (DXT3) has explicit 4-bit alpha; otherwise (DXT5) two endpoints with 6 interpolated levels, or 4
 * plus 0
 * and 255.
 *
 * @param dst  the block's first output texel (On Tour d)
 * @param stride  bytes per output row (On Tour rowbytes)
 * @param src  the compressed alpha block (On Tour blockbuf)
 * @param mode  the DXT type (On Tour dxttype)
 */
extern "C" void decodeAlpha_impl(ulong* dst, int stride, unsigned char* src, int mode)
{
    if (mode == 3) {
        for (unsigned int y = 0; y < 4; y++) {
            for (unsigned int x = 0; x < 2; x++) {
                unsigned char alphas = *src++;
                unsigned int lo = alphas & 0xF;
                *dst = (*dst & 0xFFFFFF) | (int)((lo | (lo << 4)) << 24);
                dst++;
                unsigned int hi = alphas & 0xF0;
                *dst = (*dst & 0xFFFFFF) | (int)((hi | (hi >> 4)) << 24);
                dst++;
            }
            // ORIGINAL-PTR: the output is a bitmap whose rows lie stride bytes apart
            dst = (ulong*)((char*)dst + stride - 0x20);
        }
        return;
    }
    unsigned char* curPtr = src;
    // DXT5 writes the alpha byte of each 32-bit RGBA texel
    unsigned char* dstAlpha = &((SHAPERGBA*)dst)->a;
    unsigned char alpha0 = *curPtr++;
    unsigned char alpha1 = *curPtr++;
    unsigned char alpha2, alpha3, alpha4, alpha5, alpha6, alpha7;
    if (alpha0 > alpha1) {
        alpha2 = (6 * alpha0 + alpha1 + 3) / 7;
        alpha3 = (5 * alpha0 + 2 * alpha1 + 3) / 7;
        alpha4 = (4 * alpha0 + 3 * alpha1 + 3) / 7;
        alpha5 = (3 * alpha0 + 4 * alpha1 + 3) / 7;
        alpha6 = (2 * alpha0 + 5 * alpha1 + 3) / 7;
        alpha7 = (alpha0 + 6 * alpha1 + 3) / 7;
    } else {
        alpha2 = (4 * alpha0 + alpha1 + 2) / 5;
        alpha3 = (3 * alpha0 + 2 * alpha1 + 2) / 5;
        alpha4 = (2 * alpha0 + 3 * alpha1 + 2) / 5;
        alpha5 = (alpha0 + 4 * alpha1 + 2) / 5;
        alpha6 = 0;
        alpha7 = 0xFF;
    }
    for (int i = 0; i < 2; i++) {
        ulong bits = *(ulong*)curPtr;
        curPtr += 3;
        for (int y = 0; y < 2; y++) {
            for (int x = 0; x < 4; x++) {
                unsigned char idx = bits & 7;
                bits >>= 3;
                switch (idx) {
                case 0: *dstAlpha = alpha0; break;
                case 1: *dstAlpha = alpha1; break;
                case 2: *dstAlpha = alpha2; break;
                case 3: *dstAlpha = alpha3; break;
                case 4: *dstAlpha = alpha4; break;
                case 5: *dstAlpha = alpha5; break;
                case 6: *dstAlpha = alpha6; break;
                case 7: *dstAlpha = alpha7; break;
                }
                dstAlpha += 4;
            }
            dstAlpha += stride - 0x10;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", decodeRGB);
#ifdef SKIP_ASM
// PORT: 64-bit `ulong` palette entries (`long` is 8 bytes on this compiler).
static inline unsigned short dxtTo1555_2E78(unsigned short c)
{
    if (c != 0) {
        // the alpha bit is a sign-extended short constant (forces the final 16-bit mask)
        int g = ((c >> 1) & 0x3E0) | (short)0x8000;
        c = ((c & 0x1F) << 10) | g | (c >> 11);
    }
    return c;
}

/**
 * Decodes the colour part of one DXT block into 4 rows of 4 texels.
 *
 * Builds the four-colour palette from the two 565 endpoints (5:3 and 3:5 blends, or their average and
 * transparent
 * black when the first is not larger) and converts it with dxtTo1555. Despite the names, @p src is the output
 * and
 * @p dst the compressed block.
 *
 * @param src  the block's first output texel (On Tour d)
 * @param pitch  bytes per output row (On Tour rowbytes)
 * @param dst  the compressed colour block (On Tour blockbuf)
 */
// Decode one DXT1 block into 4 rows of 4 64-bit texels.
extern "C" void decodeRGB(char* src, int pitch, char* dst)
{
    ulong pal[4];
    ulong endpoints = *(ulong*)dst;
    ulong color0 = ((endpoints & 0x1F) << 3) | ((endpoints & 0x7E0) << 5) | ((endpoints & 0xF800) << 8);
    ulong color1 = ((endpoints >> 13) & 0xF8) | ((endpoints >> 11) & 0xFC00) | ((endpoints & 0xF8000000) >> 8);
    pal[0] = color0 | 0x40204;
    pal[1] = color1 | 0x40204;
    if (color0 >= color1) {
        int blue0 = color0 & 0xFF0000;
        int blue1 = color1 & 0xFF0000;
        int green0 = color0 & 0xFF00;
        int green1 = color1 & 0xFF00;
        int red0 = color0 & 0xFF;
        int red1 = color1 & 0xFF;
        pal[2] = ((((blue0 * 5 + blue1 * 3) >> 3) & 0xFF0000) | (((green0 * 5 + green1 * 3) >> 3) & 0xFF00)) | (((red0 * 5 + red1 * 3) >> 3) & 0xFF);
        pal[3] = (((((blue0 * 3 + blue1 * 5) >> 3) & 0xFF0000) | (((green0 * 3 + green1 * 5) >> 3) & 0xFF00)) | (((red0 * 3 + red1 * 5) >> 3) & 0xFF)) | 0xFF000000UL;
    } else {
        int blue0 = color0 & 0xFF0000;
        int blue1 = color1 & 0xFF0000;
        int green0 = color0 & 0xFF00;
        int green1 = color1 & 0xFF00;
        int red0 = color0 & 0xFF;
        int red1 = color1 & 0xFF;
        pal[2] = ((ulong)((red0 + red1) | ((green0 + green1) | (blue0 + blue1))) >> 1) | 0xFF000000UL;
        pal[3] = 0;
    }
    pal[0] |= 0xFF000000;
    pal[1] |= 0xFF000000;
    pal[2] |= 0xFF000000;
    pal[0] = dxtTo1555_2E78(pal[0]);
    pal[1] = dxtTo1555_2E78(pal[1]);
    pal[2] = dxtTo1555_2E78(pal[2]);
    pal[3] = dxtTo1555_2E78(pal[3]);
    unsigned char* block = (unsigned char*)dst;  // the compressed block: endpoints, then one index byte per row
    unsigned int rowIndices;
    ulong* texel = (ulong*)src;                  // the current output row's texels
    rowIndices = block[4];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[5];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[6];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    src += pitch;
    texel = (ulong*)src;
    rowIndices = block[7];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", hasAlpha);
#ifdef SKIP_ASM
/**
 * Tells whether DXT-compressed data has any alpha that is not fully opaque.
 *
 * Checks @p size / 16 blocks. Type 3 steps 16 bytes and needs both 64-bit words of each block to equal
 * 0xFFFFFFFF; any other type steps 32 bytes and needs the first 16-bit word to be 0xFFFF.
 *
 * @param buf   the compressed data
 * @param size  number of pixels (blocks are counted as size / 16)
 * @param type  DXT type (On Tour: dxttype)
 * @return true at the first block that fails the test, false when all pass
 */
extern "C" bool hasAlpha(void* buf, int size, int type)
{
    if (type == 3) {
        ulong* pixel32 = (ulong*)buf;
        int n = size / 16;
        int i;
        for (i = 0; i < n; i++) {
            ulong first = *pixel32++;
            if (first != 0xFFFFFFFF) {
                return true;
            }
            if (*pixel32 != first) {
                return true;
            }
            pixel32 += 3;
        }
    } else {
        unsigned short* pixel16 = (unsigned short*)buf;
        int n = size / 16;
        int i;
        for (i = 0; i < n; i++) {
            if (*pixel16 != 0xFFFF) {
                return true;
            }
            pixel16 += 16;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/unpackf", undxtpack);
#ifdef SKIP_ASM
extern "C" void decodeAlpha(char* src, int pitch, char* dst, int fmt);

/**
 * Decompresses a DXT-compressed image into pixels, one 4x4 block at a time.
 *
 * Types 3 and 5 use 16-byte blocks: decodeRGB() decodes the colour half (+8), and decodeAlpha() the alpha half
 * only when hasAlpha() finds non-opaque alpha. Other types use 8-byte colour-only blocks.
 *
 * @param out  the compressed data (On Tour: compressed); despite the name it is the input
 * @param src  the destination pixels (On Tour: uncompressed); despite the name it is the output
 * @param w    width in pixels
 * @param height    height in pixels
 * @param fmt  DXT type (On Tour: dxttype)
 */
// Compress a w x h image into 4x4 blocks.
extern "C" void undxtpack(void* out, char* src, int w, int height, int fmt)
{
    char* dst = (char*)out;
    int x, y;
    int n = w * height;
    if (fmt == 3 || fmt == 5) {
        if (hasAlpha(dst, n, fmt)) {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(src, w * 8, dst + 8);
                    decodeAlpha(src, w * 8, dst, fmt);
                    src += 0x20;
                    dst += 0x10;
                }
                src += w * 0x18;
            }
        } else {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(src, w * 8, dst + 8);
                    src += 0x20;
                    dst += 0x10;
                }
                src += w * 0x18;
            }
        }
    } else {
        for (y = 0; y < height; y += 4) {
            for (x = 0; x < w; x += 4) {
                decodeRGB(src, w * 4, dst);
                src += 0x20;
                dst += 8;
            }
            src += w * 0x18;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", SHAPE_unpack);
#ifdef SKIP_ASM
typedef struct SHAPE_3578 {
    int w0;
    short w;
    short h;
    int x8;
    unsigned int wC;
} SHAPE_3578;
#define TYPE_3578(s) (*(unsigned char *)(s))
#define NEXT_3578(s) (((s)->w0 >> 8) ? (SHAPE_3578 *)((char *)(s) + ((s)->w0 >> 8)) : 0)
extern "C" void *(*SHAPE_memalloc_3578)(char *, int, int) __asm__("SHAPE_memalloc");
extern "C" int f_3BB0_3578(SHAPE_3578 *) __asm__("SHAPE_size");
// unpack returns unpackz's decoded length (int).
extern "C" int f_47F8_3578(void *, void *) __asm__("unpack");
extern "C" SHAPE_3578 *f_4690_3578(SHAPE_3578 *) __asm__("SHAPE_clone");
extern "C" char *f_4010_3578(SHAPE_3578 *, int, int, int) __asm__("SHAPE_getpixeladr");

extern "C" int SHAPE_clonesize_3578(SHAPE_3578 *) __asm__("SHAPE_clonesize");
extern "C" void SHAPE_cloneat_3578(char *, SHAPE_3578 *) __asm__("SHAPE_cloneat");

/**
 * Returns a usable copy of a SHAPE image: decompressed when packed, decoded to 32 bpp when DXT, otherwise a
 * plain clone.
 *
 * Packed shapes (type bit 0x80) unpack into an "unShp" allocation; DXT1/3/5 (types 0x60-0x62) decode every
 * mipmap into an "undxt" allocation with the size rounded up to a multiple of 4. Attached blocks (palette,
 * name...)
 * are copied after the image. The original is left alone.
 *
 * @param shape  the shape, or 0
 * @return the new shape, or 0 for a null input
 */
extern "C" SHAPE_3578 *SHAPE_unpack(SHAPE_3578 *shape) {
    SHAPE_3578 hdr;
    SHAPE_3578 *old;
    int clonelen;
    int size;
    int fmt;
    int w;
    int alignedHeight;
    int w2;
    int mipHeight;
    short rw;
    short rh;
    int i;
    char *srcPixels;

    old = shape;
    clonelen = 0;
    size = 0;
    if (shape == 0) {
        return 0;
    }
    if (NEXT_3578(shape)) {
        clonelen = SHAPE_clonesize_3578(NEXT_3578(shape));
    }
    if (TYPE_3578(shape) & 0x80) {
        hdr = *old;
        TYPE_3578(&hdr) &= 0x7F;
        size = f_3BB0_3578(&hdr);
        shape = (SHAPE_3578 *)SHAPE_memalloc_3578("unShp", size + clonelen, 0);
        MEM_copy(shape, old, 16);
        f_47F8_3578(old + 1, shape + 1);
        TYPE_3578(shape) &= 0x7F;
    } else {
        fmt = 0;
        if (TYPE_3578(shape) == kSHAPE_DXT1) {
            fmt = 1;
        } else if (TYPE_3578(shape) == kSHAPE_DXT3) {
            fmt = 3;
        } else if (TYPE_3578(shape) == kSHAPE_DXT5) {
            fmt = 5;
        }
        if (fmt) {
            hdr = *old;
            rw = hdr.w % 4;
            rh = hdr.h % 4;
            w = hdr.w;
            alignedHeight = hdr.h;
            if (rw) {
                w += 4 - rw;
            }
            if (rh) {
                alignedHeight += 4 - rh;
            }
            hdr.w = w;
            hdr.h = alignedHeight;
            TYPE_3578(&hdr) = kSHAPE_RGB32;
            size = f_3BB0_3578(&hdr);
            shape = (SHAPE_3578 *)SHAPE_memalloc_3578("undxt", size + clonelen, 0);
            MEM_copy(shape, old, 16);
            TYPE_3578(shape) = kSHAPE_RGB32;
            shape->w = w;
            shape->h = alignedHeight;
            for (i = 0, w2 = w, mipHeight = alignedHeight; i < (int)(shape->wC >> 28) + 1; i++) {
                srcPixels = f_4010_3578(old, 0, 0, i);
                undxtpack(srcPixels, f_4010_3578(shape, 0, 0, i), w2, mipHeight, fmt);
                if (w2 >= 2) {
                    w2 >>= 1;
                }
                if (mipHeight >= 2) {
                    mipHeight >>= 1;
                }
            }
        } else {
            clonelen = 0;
            shape = f_4690_3578(shape);
        }
    }
    if (clonelen) {
        shape->w0 = TYPE_3578(shape) | (size << 8);
        SHAPE_cloneat_3578((char *)shape + size, NEXT_3578(old));
    }
    return shape;
}
#endif
