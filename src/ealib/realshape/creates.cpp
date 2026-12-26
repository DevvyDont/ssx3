#include "common.h"
#include "ealib/file.h"
#include "ealib/shape.h"
#include "ealib/mem.h"
#include "libc.h"

// Making shapes: an empty image, the blocks it asks for chained to it.

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_bpctobpp);
#ifdef SKIP_ASM
// Bits a pixel; 0 stands for 32.
extern "C" int SHAPE_bpctobpp(int bpc)
{
    SHAPE shp;
    if (bpc == 0) {
        bpc = 0x20;
    }
    shp.type = SHAPE_type(bpc);
    return SHAPE_depth(&shp);
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_imagesize);
#ifdef SKIP_ASM
// 0 for a size or a format that is not valid. A mipmap starts on a multiple of 16.
extern "C" int SHAPE_imagesize(int w, int height, int bpc, int mipmaplevels)
{
    int total = 0;
    int bppBits = SHAPE_bpctobpp(bpc);
    int bpp = 0x10;
    if (bppBits != 0xF) bpp = bppBits;
    if (w < 1 || w > 0x10000 || height < 1) return 0;
    if (height > 0x10000) return 0;
    if (w * height > 1000000000) return 0;
    if (SHAPE_type(bppBits) == 0) return 0;
    int i;
    for (i = 0; i <= mipmaplevels; i++) {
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
extern "C" int SHAPE_createsize(int w, int height, int bpc, int clutbpp, int mipmaplevels, int commentsize,
                                int metalbinsize)
{
    int bppBits = SHAPE_bpctobpp(bpc);
    int size = SHAPE_imagesize(w, height, bpc, mipmaplevels);
    size += 0x10;
    if (bppBits < 9 && clutbpp != 0) {
        if (clutbpp == 0xF) clutbpp = 0x10;
        if (size != 0) size = (size + 0xF) & ~0xF;
        int n = GetNumberOfColours(bppBits) * clutbpp / 8 + 0x10;
        size = ((size + 0xF) & ~0xF) + n;
    }
    if (commentsize != 0) {
        int withHeader = size + 8;
        size = withHeader + commentsize;
    }
    if (metalbinsize != 0) {
        int withHeader = size + 0x10;
        size = withHeader + metalbinsize;
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_createat);
#ifdef SKIP_ASM
// Retail's constant is unsigned here.
extern "C" void MEM_fill_unsigned(void* dst, unsigned int value, int size) __asm__("MEM_fill");

static inline unsigned char* shapeData(SHAPEIMAGE* shp)
{
    if (shp->flags & kSHAPE_REFERENCED) {
        return (unsigned char*)shp + shp->dataoffset;
    }
    return (unsigned char*)shp + 0x10;
}

// bpp 0 stands for 32. A 32-bit palette starts as a ramp of greys, another one as white.
extern "C" void SHAPE_createat(SHAPE* shp, int w, int height, int bpp, int clutbpp, int mipmaplevels, int commentsize,
                               int metalbinsize)
{
    SHAPE* image = shp;
    int bits = 0x20;
    if (bpp != 0) bits = bpp;
    int shapeType = SHAPE_type(bits);
    MEM_fill(image, 0, sizeof(SHAPE));
    image->type = shapeType;
    image->width = w;
    image->height = height;
    image->mipmaps = mipmaplevels;
    SHAPE* last = image;
    unsigned char* cursor = (unsigned char*)last + (SHAPE_imagesize(w, height, bits, mipmaplevels) + 0x10);
    if (bits < 9 && clutbpp != 0) {
        int n = GetNumberOfColours(bits);
        int clutType = SHAPE_cluttype(clutbpp);
        int off = ((cursor - (unsigned char*)last) + 0xF) & ~0xF;
        cursor = (unsigned char*)last + off;
        int entryBits = 0x10;
        if (clutbpp != 0xF) entryBits = clutbpp;
        last->next = off;
        MEM_fill(cursor, 0, sizeof(SHAPE));
        ((SHAPE*)cursor)->type = clutType;
        ((SHAPE*)cursor)->height = 1;
        ((SHAPE*)cursor)->width = n;
        if (clutbpp >= 0x20) {
            SHAPERGBA* pal = (SHAPERGBA*)shapeData((SHAPEIMAGE*)cursor);
            for (int i = 0; i < n; i++) {
                pal[i].b = i;
                pal[i].g = i;
                pal[i].r = i;
                pal[i].a = 0xFF;
            }
        } else {
            MEM_fill_unsigned(shapeData((SHAPEIMAGE*)cursor), 0xFFFFFFFF, n * entryBits / 8);
        }
        last = (SHAPE*)cursor;
        cursor += n * entryBits / 8 + 0x10;
    }
    if (commentsize != 0) {
        last->next = cursor - (unsigned char*)last;
        last = (SHAPE*)cursor;
        MEM_fill(cursor, 0, commentsize + 8);
        *(int*)(cursor + 4) = commentsize;
        cursor[0] = kSHAPE_BLOCK_COMMENT;
        cursor += commentsize + 8;
    }
    if (metalbinsize != 0) {
        last->next = cursor - (unsigned char*)last;
        MEM_fill(cursor, 0, metalbinsize + 0x10);
        cursor[0] = kSHAPE_BLOCK_METALBIN;
        *(short*)(cursor + 6) = kSHAPEMETALBIN_USED;
        *(int*)(cursor + 0x10) = 0x455355; // "USE"
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/creates", SHAPE_create);
#ifdef SKIP_ASM
// 0 for a size that is not valid, or without memory. The block's name is the image's size.
extern "C" SHAPE* SHAPE_create(unsigned int w, int height, int bpp, int clutbpp, int mipmaplevels, int memtype,
                               int commentsize, int metalbinsize)
{
    char name[16];
    SHAPE* shp = 0;
    int size = SHAPE_createsize(w, height, bpp, clutbpp, mipmaplevels, commentsize, metalbinsize);
    if (size != 0) {
        sprintf(name, "SHP%dx%dx%d", w, height, bpp);
        shp = (SHAPE*)SHAPE_memallocalign(name, size, 0, 0x10, memtype);
        if (shp != 0) {
            SHAPE_createat(shp, w, height, bpp, clutbpp, mipmaplevels, commentsize, metalbinsize);
        }
    }
    return shp;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/creates", SHAPE_destroy);
#ifdef SKIP_ASM
extern "C" void SHAPE_destroy(SHAPE* shp)
{
    shp->type = 0;
    SHAPE_memfree(shp);
}
#endif
