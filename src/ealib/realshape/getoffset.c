#include "common.h"
#include "ealib/shape.h"
#include "ealib/ealib.h"

//100%
INCLUDE_ASM("ealib/realshape/getoffset", SHAPE_getpixeloffset);
#ifdef SKIP_ASM
extern int SHAPE_depth_3E40(SHAPEIMAGE *) __asm__("SHAPE_depth");

/**
 * Returns the bit offset of a pixel in a shape's image data at a mip level.
 *
 * Adds up the earlier levels (DXT type 0x60 counts 4x4 blocks of 64 bits), then: palette types 0x20/0x21 with the
 * swizzle flag (0x2000) swap entries 8..23 of each 32 for the PS2 CLUT order and return without the level offset; other
 * swizzled shapes use GetSwizzledPixelOffset; linear ones use y * (row bits rounded to 16) + x * bpp. Quirk: earlier levels are
 * aligned to 16 bits here but to 16 bytes in SHAPE_size1. Nothing in the code or data calls it.
 *
 * @param shp  the shape
 * @param x  pixel column
 * @param y  pixel row
 * @param level  mip level
 * @return the offset in bits from the start of the image data
 */
int SHAPE_getpixeloffset(SHAPEIMAGE *shp, int x, int y, int level) {
    int w, height, bpp, off, i, bitOffset, px, py;

    px = x;
    py = y;
    off = 0;
    w = shp->width;
    height = shp->height;
    bpp = SHAPE_depth_3E40(shp);
    if (bpp == 15) {
        bpp = 16;
    }
    if (shp->type == kSHAPE_DXT1) {
        bpp = 64;
    }
    if (shp->type == kSHAPE_DXT1) {
        w = (w + 3) >> 2;
        height = (height + 3) >> 2;
    }
    for (i = 0; i < level; i++) {
        off = (off + 15) & ~15;
        off += w * height * bpp;
        if (w >= 2) {
            w >>= 1;
        }
        if (height >= 2) {
            height >>= 1;
        }
    }
    if (shp->type == kSHAPE_DXT1) {
        px = x / 4;
        py = y / 4;
    }
    if ((shp->type == kSHAPE_CLUT16 || shp->type == kSHAPE_CLUT32) && (shp->flags & 0x2000)) {
        bitOffset = px;
        if ((unsigned int)((px & 0x1F) - 8) <= 15) {
            bitOffset = px ^ 0x18;
        }
        if (shp->type == 33) {
            bitOffset <<= 5;
        } else if (shp->type == 0x20) {
            bitOffset <<= 4;
        }
        return bitOffset;
    } else if (shp->flags & 0x2000) {
        bitOffset = GetSwizzledPixelOffset(px, py, w, height, bpp);
    } else {
        bitOffset = py * ((w * bpp + 15) & ~15) + px * bpp;
    }
    return bitOffset + off;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", SHAPE_getpixeladr);
#ifdef SKIP_ASM
extern int SHAPE_depth_4010(SHAPEIMAGE *img) __asm__("SHAPE_depth");

/**
 * Returns the address of a pixel in a shape's image data at a mip level.
 *
 * The image data starts after the 16-byte header, or at the header's offset word (+0x10) when flag 0x1000 is set. The
 * bit offset is worked out as in SHAPE_getpixeloffset (same quirks) and divided by 8. Called by SHAPE_unpack.
 *
 * @param img  the shape
 * @param x  pixel column
 * @param y  pixel row
 * @param mip  mip level
 * @return the address of the byte holding the pixel
 */
char *SHAPE_getpixeladr(SHAPEIMAGE *img, int x, int y, int mip) {
    char *data;
    int w;
    int height;
    int bpp;
    int off;
    int i;
    int px;
    int py;
    int pos;
    int ofs;

    // ORIGINAL-PTR: a shape's pixel data sits dataoffset bytes from a referenced header, else right after the
    // 16-byte header (a shape file blob)
    if (img->flags & 0x1000) {
        data = (char *)img + img->dataoffset;
    } else {
        data = (char *)img + 0x10;
    }
    w = img->width;
    height = img->height;
    px = x;
    py = y;
    bpp = SHAPE_depth_4010(img);
    if (bpp == 15) {
        bpp = 16;
    }
    off = 0;
    if (img->type == kSHAPE_DXT1) {
        bpp = 64;
    }
    if (img->type == kSHAPE_DXT1) {
        w = (w + 3) >> 2;
        height = (height + 3) >> 2;
    }
    for (i = 0; i < mip; i++) {
        off = (off + 15) & ~15;
        off += w * height * bpp;
        if (w >= 2) {
            w >>= 1;
        }
        if (height >= 2) {
            height >>= 1;
        }
    }
    if (img->type == kSHAPE_DXT1) {
        px = x / 4;
        py = y / 4;
    }
    if ((img->type == kSHAPE_CLUT16 || img->type == kSHAPE_CLUT32) && (img->flags & 0x2000)) {
        pos = px;
        if ((unsigned int)((pos & 0x1F) - 8) < 16) {
            pos ^= 0x18;
        }
        if (img->type == kSHAPE_CLUT32) {
            pos <<= 5;
        } else if (img->type == kSHAPE_CLUT16) {
            pos <<= 4;
        }
        ofs = pos;
    } else {
        if (img->flags & 0x2000) {
            pos = GetSwizzledPixelOffset(px, py, w, height, bpp);
        } else {
            pos = py * ((w * bpp + 15) & ~15) + px * bpp;
        }
        ofs = pos + off;
    }
    return data + (ofs >> 3);
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", GetSwizzledPixelOffset);
#ifdef SKIP_ASM
/**
 * Returns the bit offset of a texel in PS2-swizzled image data, by bits per pixel.
 *
 * 4 bpp uses Pixel4Offset, 8 bpp Pixel8Offset, 15/16 bpp Pixel16Offset, 32 bpp Pixel32Offset; other depths give 0.
 * The height is unused. Called by SHAPE_getpixeloffset and SHAPE_getpixeladr.
 *
 * @param texelX  texel column
 * @param texelY  texel row
 * @param width  image width
 * @param height  image height (unused)
 * @param kind  bits per pixel
 * @return the offset in bits
 */
int GetSwizzledPixelOffset(int texelX, int texelY, int width, int height, int kind) {
    int result = 0;
    switch (kind) {
    case 4:
        result = Pixel4Offset(texelX, texelY, width);
        break;
    case 8:
        result = Pixel8Offset(texelX, texelY, width);
        break;
    case 15:
        result = Pixel16Offset(texelX, texelY, width);
        break;
    case 16:
        result = Pixel16Offset(texelX, texelY, width);
        break;
    case 32:
        result = Pixel32Offset(texelX, texelY, width);
        break;
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", Pixel4Offset);
#ifdef SKIP_ASM
/**
 * Returns the bit offset of a 4-bit texel in PS2-swizzled image data.
 *
 * Rearranges x and y into the swizzled column, row and in-block position (rows of 128 x 128 texel blocks) and returns
 * ((row * width / 2 + column) << 5) plus the low position bits. Called by GetSwizzledPixelOffset.
 *
 * @param x  texel column
 * @param y  texel row
 * @param w  image width
 * @return the offset in bits
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
int Pixel4Offset(int x, int y, int w) {
    int blockRow = (y & 0x70) >> 1;
    int pairSwap = (y & 2) << 1;
    int lo = blockRow + ((x & 7) ^ pairSwap ^ (y & 4));
    int lx = (x & 0x18) + pairSwap;
    y = ((y >> 7) << 5) + (((x & 0x60) >> 2) + ((y & 0xC) >> 1) + (y & 1));
    x = ((x >> 7) << 6) + lo;
    w = (y * w / 2 + x) << 5;
    return w + lx;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", Pixel8Offset);
#ifdef SKIP_ASM
#include "fakematch.h"
/**
 * Returns the bit offset of an 8-bit texel in PS2-swizzled image data.
 *
 * Same scheme as Pixel4Offset with 8-bit blocks (128 x 64 texels). Called by GetSwizzledPixelOffset.
 *
 * @param x  texel column
 * @param y  texel row
 * @param w  image width
 * @return the offset in bits
 */
// FAKEMATCH: register pin `register int hx FM_REG("$5") = x >> 7; hx <<= 6;` (fakematch.h) for the swizzle's column term
// (retail shifts x >> 7 in place in a1 and keeps the quotient's sign bit in a3; unpinned, the allocator also swaps y and y & 2
// between a3 and a4); plain form 82.27% (honest best, the one-expression `x = (x >> 7) << 6` form, 91.06%).
// Byte-identical and behaves like the plain form; replace it when an honest spelling matches.
int Pixel8Offset(int x, int y, int w) {
    int lo = ((x & 0x70) >> 1) + ((x & 7) ^ ((y & 2) << 1) ^ (y & 4));
    int lx = ((x & 8) << 1) + ((y & 2) << 2);
    y = ((y >> 6) << 5) + (((y & 0x3C) >> 1) + (y & 1));
    {
        register int hx FM_REG("$5") = x >> 7;
        hx <<= 6;
        x = hx + lo;
    }
    w = (y * w / 2 + x) << 5;
    return w + lx;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", Pixel16Offset);
#ifdef SKIP_ASM
/**
 * Returns the bit offset of a 16-bit texel in PS2-swizzled image data (Pixel16Offset beside its siblings).
 *
 * Same scheme as Pixel4Offset with 16-bit blocks (64 x 64 texels). The columns past w / 128 blocks are the lower half
 * of the rows (0x20 further down). Called by GetSwizzledPixelOffset.
 *
 * @param x  texel column
 * @param y  texel row
 * @param w  image width
 * @return the offset in bits
 */
int Pixel16Offset(int x, int y, int w) {
    int lx = (x & 8) << 1;
    int lo = (y & 0x38) + (x & 7);
    int halfWidth = w >> 7;
    int blockY = y >> 6;
    int blockX = x >> 6;
    int row = ((x & 0x30) >> 1) + (y & 7);
    if (blockX < halfWidth) {
        x = (blockX << 6) + lo;
        y = (blockY << 6) + row;
    } else {
        int blockRow;
        int lowerRow;
        x = ((blockX - halfWidth) << 6) + lo;
        blockRow = blockY << 6;
        lowerRow = row + 0x20;
        y = blockRow + lowerRow;
    }
    return ((y * w / 2 + x) << 5) | lx;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", Pixel32Offset);
#ifdef SKIP_ASM
/**
 * Returns the bit offset of a 32-bit texel: (y * width + x) * 32.
 *
 * 32-bit data is not reordered. Called by GetSwizzledPixelOffset.
 *
 * @param texelX  texel column
 * @param texelY  texel row
 * @param width  image width
 * @return the offset in bits
 */
int Pixel32Offset(int texelX, int texelY, int width) {
    return ((texelY * width) + texelX) << 5;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", SHAPE_setmemcallbacks);
#ifdef SKIP_ASM
extern int SHAPE_memfree_view[] __asm__("SHAPE_memfree");

/**
 * Sets the SHAPE library's memory callbacks: allocate, aligned allocate and free.
 *
 * Stores them in SHAPE_memalloc, SHAPE_memallocalign and SHAPE_memfree; SHAPE_destroy-like SHAPE_destroy frees through the
 * last. Nothing in the code or data calls it.
 *
 * @param memAlloc  the allocate function
 * @param memAllocAlign  the aligned allocate function
 * @param memFree  the free function
 */
void SHAPE_setmemcallbacks(int memAlloc, int memAllocAlign, int memFree) {
    SHAPE_memalloc[0] = memAlloc;
    SHAPE_memallocalign[0] = memAllocAlign;
    SHAPE_memfree_view[0] = memFree;
}
#endif
