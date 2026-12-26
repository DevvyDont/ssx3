#include "common.h"
#include "ealib/shape.h"
#include "ealib/refpack.h"
#include "ealib/mem.h"

// Unpacking a shape: RefPack, DXT.

//100%
INCLUDE_ASM("ealib/realshape/unpackf", decodeAlpha);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The alpha of a block of 4x4 texels: DXT3 has 4 bits a texel, DXT5 two ends and 3 bits a texel. (The DXT3 half steps
// by
// 64-bit texels, as the colours do; the DXT5 half by 32-bit ones. The game has no such shapes.)
extern "C" void decodeAlpha(ulong* out, int rowbytes, unsigned char* block, int dxttype)
{
    if (dxttype == 3) {
        for (unsigned int y = 0; y < 4; y++) {
            for (unsigned int x = 0; x < 2; x++) {
                unsigned char alphas = *block++;
                unsigned int lo = alphas & 0xF;
                *out = (*out & 0xFFFFFF) | (int)((lo | (lo << 4)) << 24);
                out++;
                unsigned int hi = alphas & 0xF0;
                *out = (*out & 0xFFFFFF) | (int)((hi | (hi >> 4)) << 24);
                out++;
            }
            out = (ulong*)((char*)out + rowbytes - 0x20);
        }
        return;
    }
    unsigned char* curPtr = block;
    // DXT5 writes the alpha byte of each 32-bit RGBA texel
    unsigned char* dstAlpha = &((SHAPERGBA*)out)->a;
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
            dstAlpha += rowbytes - 0x10;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", decodeRGB);
#ifdef SKIP_ASM
static inline unsigned short dxtTo1555(unsigned short c)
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
// The colours of a block of 4x4 texels: two ends, 2 bits a texel. The texels are 16-bit ones, 8 bytes apart.
extern "C" void decodeRGB(char* out, int rowbytes, char* block)
{
    ulong pal[4];
    ulong endpoints = *(ulong*)block;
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
        pal[2] = ((((blue0 * 5 + blue1 * 3) >> 3) & 0xFF0000) | (((green0 * 5 + green1 * 3) >> 3) & 0xFF00))
                | (((red0 * 5 + red1 * 3) >> 3) & 0xFF);
        pal[3] = (((((blue0 * 3 + blue1 * 5) >> 3) & 0xFF0000) | (((green0 * 3 + green1 * 5) >> 3) & 0xFF00))
                  | (((red0 * 3 + red1 * 5) >> 3) & 0xFF)) | 0xFF000000UL;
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
    pal[0] = dxtTo1555(pal[0]);
    pal[1] = dxtTo1555(pal[1]);
    pal[2] = dxtTo1555(pal[2]);
    pal[3] = dxtTo1555(pal[3]);
    unsigned char* bytes = (unsigned char*)block; // the ends, then a byte a row
    unsigned int rowIndices;
    ulong* texel = (ulong*)out;                  // the current output row's texels
    rowIndices = bytes[4];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    out += rowbytes;
    texel = (ulong*)out;
    rowIndices = bytes[5];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    out += rowbytes;
    texel = (ulong*)out;
    rowIndices = bytes[6];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
    out += rowbytes;
    texel = (ulong*)out;
    rowIndices = bytes[7];
    texel[0] = pal[rowIndices & 3];
    texel[1] = pal[(rowIndices >> 2) & 3];
    texel[2] = pal[(rowIndices >> 4) & 3];
    texel[3] = pal[rowIndices >> 6];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", hasAlpha);
#ifdef SKIP_ASM
// Whether a texel is not opaque; size in texels.
extern "C" bool hasAlpha(void* buf, int size, int dxttype)
{
    if (dxttype == 3) {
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
extern "C" void undxtpack(void* packed, char* out, int w, int height, int dxttype)
{
    char* block = (char*)packed;
    int x, y;
    int n = w * height;
    if (dxttype == 3 || dxttype == 5) {
        if (hasAlpha(block, n, dxttype)) {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(out, w * 8, block + 8);
                    decodeAlpha((ulong*)out, w * 8, (unsigned char*)block, dxttype);
                    out += 0x20;
                    block += 0x10;
                }
                out += w * 0x18;
            }
        } else {
            for (y = 0; y < height; y += 4) {
                for (x = 0; x < w; x += 4) {
                    decodeRGB(out, w * 8, block + 8);
                    out += 0x20;
                    block += 0x10;
                }
                out += w * 0x18;
            }
        }
    } else {
        for (y = 0; y < height; y += 4) {
            for (x = 0; x < w; x += 4) {
                decodeRGB(out, w * 4, block);
                out += 0x20;
                block += 8;
            }
            out += w * 0x18;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/unpackf", SHAPE_unpack);
#ifdef SKIP_ASM
// SHAPE_next; retail reads the word at each use here, not the bit field once.
#define NEXT_BLOCK(shp) ((*(int*)(shp) >> 8) ? (SHAPE*)((char*)(shp) + (*(int*)(shp) >> 8)) : 0)

// A copy of a shape and its chain, unpacked: RefPack's as it was packed, DXT as 32-bit texels in a size rounded up to
// 4.
extern "C" SHAPE* SHAPE_unpack(SHAPE* shape)
{
    SHAPE hdr;
    SHAPE* old;
    int clonelen;
    int size;
    int dxttype;
    int w;
    int alignedHeight;
    int mipWidth;
    int mipHeight;
    short overWidth;
    short overHeight;
    int i;
    char* packed;

    old = shape;
    clonelen = 0;
    size = 0;
    if (shape == 0) {
        return 0;
    }
    if (NEXT_BLOCK(shape)) {
        clonelen = SHAPE_clonesize(NEXT_BLOCK(shape));
    }
    if (shape->type & kSHAPE_PACKED) {
        hdr = *old;
        hdr.type &= 0x7F;
        size = SHAPE_size(&hdr);
        shape = (SHAPE*)SHAPE_memalloc("unShp", size + clonelen, 0);
        MEM_copy(shape, old, sizeof(SHAPE));
        unpack(old + 1, shape + 1);
        shape->type &= 0x7F;
    } else {
        dxttype = 0;
        if (shape->type == kSHAPE_DXT1) {
            dxttype = 1;
        } else if (shape->type == kSHAPE_DXT3) {
            dxttype = 3;
        } else if (shape->type == kSHAPE_DXT5) {
            dxttype = 5;
        }
        if (dxttype) {
            hdr = *old;
            overWidth = hdr.width % 4;
            overHeight = hdr.height % 4;
            w = hdr.width;
            alignedHeight = hdr.height;
            if (overWidth) {
                w += 4 - overWidth;
            }
            if (overHeight) {
                alignedHeight += 4 - overHeight;
            }
            hdr.width = w;
            hdr.height = alignedHeight;
            hdr.type = kSHAPE_RGB32;
            size = SHAPE_size(&hdr);
            shape = (SHAPE*)SHAPE_memalloc("undxt", size + clonelen, 0);
            MEM_copy(shape, old, sizeof(SHAPE));
            shape->type = kSHAPE_RGB32;
            shape->width = w;
            shape->height = alignedHeight;
            for (i = 0, mipWidth = w, mipHeight = alignedHeight; i < (int)shape->mipmaps + 1; i++) {
                packed = SHAPE_getpixeladr((SHAPEIMAGE*)old, 0, 0, i);
                undxtpack(packed, SHAPE_getpixeladr((SHAPEIMAGE*)shape, 0, 0, i), mipWidth, mipHeight, dxttype);
                if (mipWidth >= 2) {
                    mipWidth >>= 1;
                }
                if (mipHeight >= 2) {
                    mipHeight >>= 1;
                }
            }
        } else {
            clonelen = 0;
            shape = SHAPE_clone(shape);
        }
    }
    if (clonelen) {
        shape->next = size;
        SHAPE_cloneat((char*)shape + size, NEXT_BLOCK(old));
    }
    return shape;
}
#endif
