#include "common.h"
#include "ealib/shape.h"
#include "ai/player.h"
#include "ealib/rcmpbase.h"
#include "ealib/ps2sonycodec.h"
#include "ealib/filesys.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int value, int size);
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_bpctobpp);
#ifdef SKIP_ASM
struct SHAPE_bpctobpp_sKey {
    char c;
};

extern "C" char SHAPE_type(int key);

/**
 * Converts a bits-per-component format code to its bits per pixel.
 *
 * Maps @p key to a shape type with SHAPE_type() (codes such as 4, 8, 15, 16, 555, 1555, 32 and 8888, decimal)
 * and looks the type up with SHAPE_depth(). A @p key of 0 is treated as 32.
 *
 * @param key  format code, or 0 for 32
 * @return the bits per pixel (SHAPE_depth)
 */
extern "C" int SHAPE_bpctobpp(int key)
{
    SHAPE_bpctobpp_sKey k;
    if (key == 0) {
        key = 0x20;
    }
    k.c = SHAPE_type(key);
    return SHAPE_depth((unsigned char*)(&k));
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_imagesize);
#ifdef SKIP_ASM
/**
 * Computes the bytes needed for a texture's pixels, including its mipmap levels.
 *
 * The bits per pixel come from SHAPE_bpctobpp(fmt) (16 when it returns 15). Each level halves the size
 * (down to 1x1, where it stops), rows round up to whole bytes, and each level after the first starts 16-byte
 * aligned.
 *
 * @param w         width in pixels, 1 to 65536
 * @param height         height in pixels, 1 to 65536
 * @param fmt       pixel format code (On Tour: bpc)
 * @param maxLevel  last mipmap level to include (0 for none)
 * @return the size in bytes, or 0 for an invalid size or a format SHAPE_type() rejects
 */
extern "C" int SHAPE_imagesize(int w, int height, int fmt, int maxLevel)
{
    int total = 0;
    int bppBits = SHAPE_bpctobpp(fmt);
    int bpp = 0x10;
    if (bppBits != 0xF) bpp = bppBits;
    if (w < 1 || w > 0x10000 || height < 1) return 0;
    if (height > 0x10000) return 0;
    if (w * height > 1000000000) return 0;
    if (SHAPE_type(bppBits) == 0) return 0;
    int i;
    for (i = 0; i <= maxLevel; i++) {
        int lw = w >> i;
        int lh = height >> i;
        if (lw <= 0) lw = 1;
        if (lh <= 0) lh = 1;
        if (total != 0) total = (total + 0xF) & ~0xF;
        total += ((lw * bpp + 7) / 8) * lh;
        if (lw == 1 && lh == 1) break;
    }
    return total;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", GetNumberOfColours);
#ifdef SKIP_ASM
/**
 * Returns the palette size for a palettised bit depth.
 *
 * @param bpp  bits per pixel
 * @return 256 for 8, 16 for 4, otherwise 0
 */
extern "C" int GetNumberOfColours(int bpp)
{
    switch (bpp) {
    case 8:
        return 0x100;
    case 4:
        return 0x10;
    default:
        return 0;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_createsize);
#ifdef SKIP_ASM
/**
 * Computes the full size of a SHAPE texture: header, pixels, palette and optional comment and metal-bin blocks.
 *
 * Adds a 16-byte header to SHAPE_imagesize(); a palettised format (8 bits or fewer) with a palette depth gets a
 * 16-byte aligned palette with its own 16-byte header (depth 15 counts as 16). A comment adds 8 bytes plus its
 * size, a metal bin 16 bytes plus its size.
 *
 * @param w         width in pixels
 * @param height         height in pixels
 * @param fmt       pixel format code (On Tour: bpc)
 * @param clut      palette entry depth in bits (On Tour: clutbpp), 0 for none
 * @param maxLevel  last mipmap level to include
 * @param extra1    comment size in bytes (On Tour: commentsize), 0 for none
 * @param extra2    metal bin size in bytes (On Tour: metalbinsize), 0 for none
 * @return the total size in bytes
 */
extern "C" int SHAPE_createsize(int w, int height, int fmt, int clut, int maxLevel, int extra1, int extra2)
{
    int bppBits = SHAPE_bpctobpp(fmt);
    int size = SHAPE_imagesize(w, height, fmt, maxLevel);
    size += 0x10;
    if (bppBits < 9 && clut != 0) {
        if (clut == 0xF) clut = 0x10;
        if (size != 0) size = (size + 0xF) & ~0xF;
        int n = GetNumberOfColours(bppBits) * clut / 8 + 0x10;
        size = ((size + 0xF) & ~0xF) + n;
    }
    if (extra1 != 0) {
        int withHeader = size + 8;
        size = withHeader + extra1;
    }
    if (extra2 != 0) {
        int withHeader = size + 0x10;
        size = withHeader + extra2;
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_createat);
#ifdef SKIP_ASM
// PORT: memset-like fill called with an unsigned all-ones value here
extern "C" void MEM_fill_u(void* dst, unsigned int value, int size) __asm__("MEM_fill");
extern "C" unsigned char SHAPE_cluttype(int clut);

static inline unsigned char* texData_27C8(SHAPEIMAGE* t)
{
    if (t->flags & 0x1000) {
        return (unsigned char*)t + t->dataoffset;
    }
    return (unsigned char*)t + 0x10;
}

/**
 * Lays out a new SHAPE in caller-provided memory: header, then the palette, comment and metal-bin blocks it
 * asks for, linked in a chain.
 *
 * A 32-bit or wider palette starts as a grey ramp; narrower ones are filled with 0xFF.
 *
 * @param tex  memory for the shape, sized by SHAPE_createsize (On Tour SHAPE* shp)
 * @param w  width in pixels
 * @param height  height in pixels
 * @param fmt  pixel format; 0 means 32 bpp (On Tour bpp)
 * @param clut  palette colour depth, 0 for none (On Tour clutbpp)
 * @param levels  number of mipmap levels (On Tour mipmaplevels)
 * @param extra1  comment size, 0 for none (On Tour commentsize)
 * @param extra2  metal-bin size, 0 for none (On Tour metalbinsize)
 */
extern "C" void SHAPE_createat(void* tex, int w, int height, int fmt, int clut, int levels, int extra1, int extra2)
{
    SHAPE* texHeader = (SHAPE*)tex;
    int bpp = 0x20;
    if (fmt != 0) bpp = fmt;
    char shapeType = SHAPE_type(bpp);
    MEM_fill(texHeader, 0, 0x10);
    texHeader->type = shapeType;
    texHeader->width = w;
    texHeader->height = height;
    texHeader->mipmaps = levels;
    SHAPE* hdr = texHeader;
    // ORIGINAL-PTR: the shape's block chain is laid out in raw memory: the palette, comment (0x6F, length at +4) and
    // metal-bin (0x69, flags at +6, data at +0x10) blocks follow the image at byte offsets, linked by next
    unsigned char* cursor = (unsigned char*)hdr + (SHAPE_imagesize(w, height, bpp, levels) + 0x10);
    if (bpp < 9 && clut != 0) {
        int n = GetNumberOfColours(bpp);
        unsigned char cfmt = SHAPE_cluttype(clut);
        int off = ((cursor - (unsigned char*)hdr) + 0xF) & ~0xF;
        cursor = (unsigned char*)hdr + off;
        int cbits = 0x10;
        if (clut != 0xF) cbits = clut;
        hdr->next = off;
        MEM_fill(cursor, 0, 0x10);
        ((SHAPE*)cursor)->type = cfmt;
        ((SHAPE*)cursor)->height = 1;
        ((SHAPE*)cursor)->width = n;
        if (clut >= 0x20) {
            SHAPERGBA* pal = (SHAPERGBA*)texData_27C8((SHAPEIMAGE*)cursor);
            for (int i = 0; i < n; i++) {
                pal[i].b = i;
                pal[i].g = i;
                pal[i].r = i;
                pal[i].a = 0xFF;
            }
        } else {
            MEM_fill_u(texData_27C8((SHAPEIMAGE*)cursor), 0xFFFFFFFF, n * cbits / 8);
        }
        hdr = (SHAPE*)cursor;
        cursor += n * cbits / 8 + 0x10;
    }
    if (extra1 != 0) {
        hdr->next = cursor - (unsigned char*)hdr;
        hdr = (SHAPE*)cursor;
        MEM_fill(cursor, 0, extra1 + 8);
        *(int*)(cursor + 4) = extra1;
        cursor[0] = 111;
        cursor += extra1 + 8;
    }
    if (extra2 != 0) {
        hdr->next = cursor - (unsigned char*)hdr;
        MEM_fill(cursor, 0, extra2 + 0x10);
        cursor[0] = 105;
        *(short*)(cursor + 6) = 0x10;
        *(int*)(cursor + 0x10) = 0x455355;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/creates", SHAPE_create);
#ifdef SKIP_ASM
extern void* (*SHAPE_memallocalign_view[])(char* name, int size, int a2, int align,
                                           int heap) __asm__("SHAPE_memallocalign");

/**
 * Allocates and initialises a SHAPE texture.
 *
 * Sizes it with SHAPE_createsize(), allocates it 16-byte aligned through the SHAPE_memallocalign hook under the
 * name "SHP<w>x<h>x<fmt>", then lays it out with SHAPE_createat().
 *
 * @param w         width in pixels
 * @param height         height in pixels
 * @param fmt       pixel format code (On Tour: bpp)
 * @param clut      palette entry depth in bits, 0 for none
 * @param maxLevel  last mipmap level to include
 * @param heap      memory type passed to the allocator (On Tour: memtype)
 * @param extra1    comment size in bytes, 0 for none
 * @param extra2    metal bin size in bytes, 0 for none
 * @return the new texture, or 0 when the size is invalid or the allocation fails
 */
extern "C" void* SHAPE_create(unsigned int w, int height, int fmt, int clut, int maxLevel, int heap, int extra1, int extra2)
{
    char name[16];
    void* tex = 0;
    int size = SHAPE_createsize(w, height, fmt, clut, maxLevel, extra1, extra2);
    if (size != 0) {
        sprintf(name, "SHP%dx%dx%d", w, height, fmt);
        tex = SHAPE_memallocalign_view[0](name, size, 0, 0x10, heap);
        if (tex != 0) {
            SHAPE_createat(tex, w, height, fmt, clut, maxLevel, extra1, extra2);
        }
    }
    return tex;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_destroy);
#ifdef SKIP_ASM
/**
 * Destroys a SHAPE: clears its type byte and frees it.
 *
 * Frees through the SHAPE library's free callback SHAPE_memfree. Called by the video frame destructor PS2_SONY_FRAME__PS2_SONY_FRAME on the
 * image its constructor made with SHAPE_create.
 *
 * @param shp  the SHAPE (On Tour shp)
 */
extern "C" void SHAPE_destroy(SHAPE* shp)
{
    shp->type = 0;
    SHAPE_memfree[0]((char*)shp);
}
#endif
