#include "common.h"
#include "ealib/shape.h"

// Where a pixel of a shape is.
// Matched in part in candidtheartist's (github.com/candidtheartist/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realshape/getoffset", SHAPE_getpixeloffset);
#ifdef SKIP_ASM
// A palette's entries 8..15 and 16..23 are swapped when it is swizzled. Only DXT1 is counted by its 4x4 blocks.
int SHAPE_getpixeloffset(SHAPEIMAGE *shp, int x, int y, int mipmap) {
    int w, height, bpp, off, i, bitOffset, px, py;

    px = x;
    py = y;
    off = 0;
    w = shp->width;
    height = shp->height;
    bpp = SHAPE_depth((SHAPE *)shp);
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
    for (i = 0; i < mipmap; i++) {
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
    if ((shp->type == kSHAPE_CLUT16 || shp->type == kSHAPE_CLUT32) && (shp->flags & kSHAPE_SWIZZLED)) {
        bitOffset = px;
        if ((unsigned int)((px & 0x1F) - 8) <= 15) {
            bitOffset = px ^ 0x18;
        }
        if (shp->type == kSHAPE_CLUT32) {
            bitOffset <<= 5;
        } else if (shp->type == kSHAPE_CLUT16) {
            bitOffset <<= 4;
        }
        return bitOffset;
    } else if (shp->flags & kSHAPE_SWIZZLED) {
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
// The same as SHAPE_getpixeloffset, which retail did not call.
char *SHAPE_getpixeladr(SHAPEIMAGE *img, int x, int y, int mipmap) {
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

    if (img->flags & kSHAPE_REFERENCED) {
        data = (char *)img + img->dataoffset;
    } else {
        data = (char *)img + 0x10;
    }
    w = img->width;
    height = img->height;
    px = x;
    py = y;
    bpp = SHAPE_depth((SHAPE *)img);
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
    for (i = 0; i < mipmap; i++) {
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
    if ((img->type == kSHAPE_CLUT16 || img->type == kSHAPE_CLUT32) && (img->flags & kSHAPE_SWIZZLED)) {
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
        if (img->flags & kSHAPE_SWIZZLED) {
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
int GetSwizzledPixelOffset(int texelX, int texelY, int width, int height, int bpp) {
    int result = 0;
    switch (bpp) {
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
// FAKEMATCH: register pin `register int hx FM_REG("$5") = x >> 7; hx <<= 6;` (fakematch.h) for the swizzle's column
// term (retail shifts x >> 7 in place in a1 and keeps the quotient's sign bit in a3; unpinned, the allocator also
// swaps y and y & 2 between a3 and a4); plain form 82.27% (honest best, the one-expression `x = (x >> 7) << 6` form,
// 91.06%).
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
// 32-bit data is not reordered.
int Pixel32Offset(int texelX, int texelY, int width) {
    return ((texelY * width) + texelX) << 5;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/getoffset", SHAPE_setmemcallbacks);
#ifdef SKIP_ASM
void SHAPE_setmemcallbacks(void *(*memAlloc)(const char *, int, int),
                           void *(*memAllocAlign)(const char *, int, int, int, int), void (*memFree)(void *)) {
    SHAPE_memalloc = memAlloc;
    SHAPE_memallocalign = memAllocAlign;
    SHAPE_memfree = memFree;
}
#endif
