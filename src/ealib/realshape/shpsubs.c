#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/refpack.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_cluttype);
#ifdef SKIP_ASM
/**
 * Maps a palette's bits per pixel to the shape library's CLUT type code.
 *
 * 15 and 16 bpp give 0x20, 32 bpp gives 0x21, and 18, 24 and anything else give 0.
 *
 * @param bpp  the palette's bits per pixel
 * @return the CLUT type code
 */
int SHAPE_cluttype(int bpp) {
    int var_5;

    var_5 = 0;
    switch (bpp) {
    case 15:
    case 16:
        var_5 = kSHAPE_CLUT16;
        break;
    case 18:
    case 24:
        var_5 = 0;
        break;
    case 32:
        var_5 = kSHAPE_CLUT32;
        break;
    }
    return var_5;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_locatez);
#ifdef SKIP_ASM
extern void f_3D00_3900(char *, int, void *) __asm__("SHAPE_name");
extern int f_65A8_3900(void *, int) __asm__("strcmp");

char *SHAPE_locatez_3900(SHAPEFILE *, int) __asm__("SHAPE_locatez");
/**
 * Finds a shape in a shape file (FSH) by name: its long name when it has one, else its directory name.
 *
 * @param shpfile  the shape file (On Tour const void* shpfile)
 * @param name  the name to find (const char*, passed as int)
 * @return the shape, or 0 when not found
 */
char *SHAPE_locatez_3900(SHAPEFILE *shpfile, int name) {
    int i;
    int n = shpfile->num;
    char namebuf[8];
    char *shapeName;
    // ORIGINAL-PTR: a shape file blob: each shape sits at its table entry's byte offset from the file's start
    for (i = 0; i < n; i++) {
        shapeName = SHAPE_longname((char *)shpfile + shpfile->tbl[i].offset);
        if (shapeName == 0) {
            namebuf[4] = 0;
            f_3D00_3900((char *)shpfile, i, namebuf);
            shapeName = namebuf;
        }
        if (f_65A8_3900(shapeName, name) == 0)
            return (char *)shpfile + shpfile->tbl[i].offset;
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_locate);
#ifdef SKIP_ASM
/**
 * Finds a shape in a shape file by name: a thin wrapper that returns SHAPE_locatez().
 *
 * @param shpfile  the shape file
 * @param name  the name to find (const char*, passed as int)
 * @return the shape, or 0 when not found
 */
char *SHAPE_locate(SHAPEFILE *shpfile, int name) {
    return SHAPE_locatez_3900(shpfile, name);
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_depth);
#ifdef SKIP_ASM
/**
 * Returns the bits per pixel of a shape from its type byte.
 *
 * Looks up the low 7 bits of the shape header's first byte in shapetypetobpp.
 *
 * @param shp  the shape header
 * @return bits per pixel, or 0 for types with no entry
 */
unsigned char SHAPE_depth(unsigned char *shp) {
    return shapetypetobpp[*shp & 0x7F];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_depth1);
#ifdef SKIP_ASM
/**
 * Returns the bits per pixel for a shape type code.
 *
 * Same lookup as SHAPE_depth() (shapetypetobpp at the low 7 bits), but takes the type itself.
 *
 * @param shptype  shape type code
 * @return bits per pixel, or 0 for types with no entry
 */
unsigned char SHAPE_depth1(int shptype) {
    return shapetypetobpp[shptype & 0x7F];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_longname);
#ifdef SKIP_ASM
/**
 * Finds a shape's long name in its chain of attached blocks.
 *
 * Follows each block's 24-bit next offset (the upper three bytes of its first word) until it reaches a
 * block of type kSHAPE_BLOCK_LONGNAME (0x70).
 *
 * @param shp  the shape header
 * @return the name text just after that block's 4-byte header, or 0 if the chain has none
 */
unsigned char *SHAPE_longname(unsigned char *shp) {
    while (shp) {
        int off;
        unsigned char *n;
        if (*shp == kSHAPE_BLOCK_LONGNAME) {
            return shp + 4;
        }
        off = *(int *)shp >> 8;
        n = shp + off;
        shp = off ? n : 0;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_size1);
#ifdef SKIP_ASM
// SHAPE_size (On Tour realgraph shpsize.cpp; this build has no swizzlesize helpers): byte size of a
// shape of the given type, dimensions and mip count, plus the 16-byte header (0 if empty).
extern int SHAPE_depth_3A50(SHAPE *) __asm__("SHAPE_depth");

/**
 * Computes the byte size of a shape of a given type, size and mip count, header included.
 *
 * Gets the bits per pixel from SHAPE_depth on a dummy header (15 counts as 16). Palette types 0x20 and 0x21 when
 * swizzled are one row: the width is padded for the PS2 CLUT order (16..23 mod 32 rounds to 24, 8..15 adds 8) and the
 * size is width * bpp / 8. Otherwise it adds each level 0..mipmaps (dimensions halved, at least 1, rounded up to
 * multiples of 4 for the DXT types 0x60..0x62), rows rounded to whole bytes and levels aligned to 16 bytes. Called by
 * SHAPE_size.
 *
 * @param shptype  the shape type code
 * @param width  width in pixels
 * @param height  height in pixels
 * @param mipmaps  number of extra mip levels
 * @param swizzled  nonzero for PS2-swizzled palette data
 * @return the size plus the 16-byte header, or 0 when the image is empty
 */
int SHAPE_size1(int shptype, int width, int height, unsigned int mipmaps, int swizzled) {
    unsigned int i;
    int shpsize;
    SHAPE shp;
    int bpp;
    int mipwidth;
    int mipheight;
    int bitsPerLine;

    shpsize = 0;
    shp.type = shptype;
    bpp = SHAPE_depth_3A50(&shp);
    if (bpp == 15) {
        bpp = 16;
    }
    if ((shptype == kSHAPE_CLUT16 || shptype == kSHAPE_CLUT32) && swizzled) {
        if ((unsigned int)((width & 0x1F) - 0x10) < 8U) {
            width = (width & ~0x1F) + 0x18;
        } else if ((unsigned int)((width & 0x1F) - 8) < 8U) {
            width += 8;
        }
        shpsize = width * bpp / 8;
    } else {
        for (i = 0; i <= mipmaps; i++) {
            mipwidth = width >> i;
            mipheight = height >> i;
            if (mipwidth < 1) {
                mipwidth = 1;
            }
            if (mipheight < 1) {
                mipheight = 1;
            }
            if (shptype == kSHAPE_DXT1 || shptype == kSHAPE_DXT3 || shptype == kSHAPE_DXT5) {
                mipwidth = (mipwidth + 3) & ~3;
                mipheight = (mipheight + 3) & ~3;
            }
            if (shpsize) {
                shpsize = (shpsize + 15) & ~15;
            }
            bitsPerLine = mipwidth * bpp;
            shpsize += (bitsPerLine + 7) / 8 * mipheight;
        }
    }
    return shpsize ? shpsize + 16 : 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_size);
#ifdef SKIP_ASM
extern int SHAPE_size1_3BB0(unsigned char, short, short, unsigned int, int) __asm__("SHAPE_size1");

/**
 * Returns the size in bytes of one block of a shape chain, by block type.
 *
 * Name (0x70), comment (0x6F), 0x7C table and metal-bin (0x69) blocks carry their sizes; packed images read
 * it from
 * the packed header; other images are sized from format, dimensions and mipmap count.
 *
 * @param shp  the block
 * @return the size, or 0 when it cannot be worked out
 */
int SHAPE_size(SHAPEIMAGE* shp) {
    int metalBinSize;
    int shapeSize = 0;
    int w;
    unsigned int payloadSize;
    char *metalData;
    unsigned int shapeType = *(unsigned char *)shp;
    switch (shapeType) {
    case kSHAPE_BLOCK_LONGNAME:
        return strlen((char*)&shp->width) + 5;
    case kSHAPE_BLOCK_COMMENT:
        return *(int*)&shp->width + 8;
    case kSHAPE_BLOCK_ENTRY_TABLE:
        return (*(int*)&shp->width << 3) + 8;
    case kSHAPE_BLOCK_METALBIN:
        if ((unsigned short)shp->height & 0x10) {
            payloadSize = (unsigned short)shp->width;
            if (payloadSize == 0) payloadSize = 0xF0;
            return payloadSize + 0x10;
        }
        return 0x10;
    default:
        if (*(unsigned char *)shp & 0x80) {
            metalBinSize = 0;
            // ORIGINAL-PTR: a packed shape's data sits dataoffset bytes from a referenced header, else right after
            // the 16-byte header (a shape file blob)
            if (shp->flags & 0x1000) {
                metalData = ((char*)shp) + shp->dataoffset;
            } else {
                metalData = ((char*)shp) + 0x10;
            }
            if (sizerefpack(metalData, &metalBinSize) != 0) {
                shapeSize = metalBinSize + 0x10;
            }
        } else {
            w = shp->flags;
            shapeSize = SHAPE_size1_3BB0(*(unsigned char *)shp, shp->width, shp->height, (unsigned int)w >> 28, (w >> 13) & 1);
        }
        return shapeSize;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_count);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: hand-written shape-table accessor returning the entry count at +8 (starts 4 mod 8 where every gcc function in seg_2B4578 is .align 3, unfilled jr delay slot, and it sits in the hand-written run with SHAPE_pointer and SHAPE_name, which landed as PORT asm); a port replaces it with `int SHAPE_count(void *s) { return *(int *)((char *)s + 8); }`.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 2\n.globl SHAPE_count\n.type SHAPE_count, @function\nSHAPE_count:\n"
    "lw $2, 0x8($4)\n"
    "jr $31\n"
    "nop\n"
    ".size SHAPE_count, . - SHAPE_count\n"
    ".set pop\n");
#else
/**
 * Returns the number of entries in a shape file's directory.
 *
 * @param file  the shape file
 * @return the entry count (SHAPEFILE::num)
 */
int SHAPE_count(const SHAPEFILE *file) {
    return file->num;
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_pointer);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: hand-written bounds-checked shape lookup returning base + table[i].off (the assembler bgeu macro sltu $1 + beqz $1, $9/$11 temporaries, li as addiu $2,$0,0 where gcc emits move; same body as the landed PORT SHAPE_name with offset 0x14 for 0x10); a port replaces it with `char *f(char *s, unsigned i) { return i < *(unsigned *)(s + 8) ? s + *(int *)(s + 0x14 + i * 8) : 0; }`.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 3\n.globl SHAPE_pointer\n.type SHAPE_pointer, @function\nSHAPE_pointer:\n"
    "lw $9, 0x8($4)\n"
    "sll $11, $5, 3\n"
    "sltu $1, $5, $9\n"
    "beqz $1, .L003B3CF8\n"
    "addu $11, $4, $11\n"
    "lw $2, 0x14($11)\n"
    "jr $31\n"
    "addu $2, $4, $2\n"
    ".L003B3CF8:\n"
    "jr $31\n"
    "addiu $2, $0, 0x0\n"
    ".size SHAPE_pointer, . - SHAPE_pointer\n"
    ".set pop\n");
#else
/**
 * Returns the shape (image) a shape file's directory entry points to.
 *
 * @p index is compared unsigned with the entry count, so a negative index is out of range too.
 *
 * @param file  the shape file
 * @param index  the directory entry
 * @return the shape at the entry's offset from the start of the file, or 0 when @p index is out of range
 */
SHAPE *SHAPE_pointer(SHAPEFILE *file, unsigned int index) {
    if (index < (unsigned int)file->num) {
        return (SHAPE *)((char *)file + file->tbl[index].offset);
    }
    return 0;
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_name);
#ifdef SKIP_ASM
/**
 * Copies the four-character name of a shape directory entry into a buffer.
 *
 * Hand-written: if @p index is below the entry count at offset 8 of the shape file, the name word of entry
 * @p index (at 0x10 + index * 8) is stored to @p out with an unaligned store; otherwise 0 is stored.
 *
 * @param shape  shape file to read
 * @param index  directory entry index
 * @param out    receives the 4-byte name; need not be aligned
 * @return @p out
 */
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: PS2-only hand-written bounds-checked unaligned store: the assembler bgeu macro (sltu $1 + beqz $1), an explicit load-delay nop, swr/swl; the whole
// body is one asm block so the PS2 build stays byte-exact. A port replaces this function.
#if EE_INLINE_ASM
__asm__(
    ".set push\n.set noreorder\n.set noat\n"
    ".text\n.align 3\n.globl SHAPE_name\n.type SHAPE_name, @function\nSHAPE_name:\n"
    "lw $9, 0x8($4)\n"
    "sll $11, $5, 3\n"
    "sltu $1, $5, $9\n"
    "beqz $1, .L003B3D2C\n"
    "addu $11, $4, $11\n"
    "lw $2, 0x10($11)\n"
    "nop\n"
    "swr $2, 0x0($6)\n"
    "swl $2, 0x3($6)\n"
    "jr $31\n"
    "daddu $2, $6, $0\n"
    ".L003B3D2C:\n"
    "addiu $2, $0, 0x0\n"
    "swr $2, 0x0($6)\n"
    "swl $2, 0x3($6)\n"
    "jr $31\n"
    "daddu $2, $6, $0\n"
    ".size SHAPE_name, . - SHAPE_name\n"
    ".set pop\n");
#else
/**
 * Copies the four-character name of a shape directory entry into a buffer (the host's version).
 *
 * @param file  the shape file
 * @param index  the directory entry; compared unsigned with the entry count
 * @param out  receives the 4-byte name, or 4 zero bytes when @p index is out of range; need not be aligned
 * @return @p out
 */
char *SHAPE_name(const SHAPEFILE *file, unsigned int index, char *out) {
    int k;
    for (k = 0; k < (int)sizeof(file->tbl[0].id); k++) {
        out[k] = index < (unsigned int)file->num ? file->tbl[index].id[k] : '\0';
    }
    return out;
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_getMetalBinData);
#ifdef SKIP_ASM
/**
 * Finds the shape's attached metal-bin block (kSHAPE_BLOCK_METALBIN, 0x69) and returns its data when its flag bit 0x10
 * is set.
 *
 * Starts with the shape itself and follows each block's next offset (the top 24 bits of its first word, 0 ends the
 * chain). The data starts after the 16-byte block header; the flag is the halfword at +6. Called by the movie frame
 * constructor PS2_SONY_FRAME_PS2_SONY_FRAME on a shape made with SHAPE_create.
 *
 * @param shape  the shape
 * @return the block data, or 0 when there is no such block or the flag is clear
 */
void *SHAPE_getMetalBinData(int *shape) {
    int *temp_4;
    int *var_5;
    int temp_2;
    int var_2;
    unsigned short var_2_2;
    void *var_6;

    var_5 = shape;
    var_6 = 0;
    if (var_5 != 0) {
        if (*(unsigned char *)var_5 == kSHAPE_BLOCK_METALBIN) {
            var_6 = (char *)var_5 + 0x10;
            var_2_2 = *(unsigned short *)((char *)var_5 + 6);
            goto block_10;
        } else {
loop_5:
            var_2 = *var_5;
            temp_2 = var_2 >> 8;
            temp_4 = (temp_2 != 0) ? (int *)((char *)var_5 + temp_2) : 0;
            var_5 = temp_4;
            if (temp_4 != 0) {
                if (*(unsigned char *)temp_4 != kSHAPE_BLOCK_METALBIN) {
                    goto loop_5;
                }
                var_2_2 = *(unsigned short *)((char *)temp_4 + 6);
                var_6 = (char *)temp_4 + 0x10;
block_10:
                if (!(var_2_2 & 0x10)) var_6 = 0;
            }
        }
    }
    return var_6;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_type);
#ifdef SKIP_ASM
/**
 * Maps a pixel depth or format code to a SHAPE type class.
 *
 * @param bpp  bits per pixel or format code
 * @return 1 for 4 bpp, 2 for 8 bpp, 3 for 15/16-bit formats, 5 for 32-bit formats, otherwise 0
 */
int SHAPE_type(int bpp) {
    int type = 0;
    switch (bpp) {
    case 4: type = kSHAPE_PAL4; break;
    case 8: type = kSHAPE_PAL8; break;
    case 0xF: case 0x10: case 555: case 1555: type = kSHAPE_RGB15; break;
    case 0x20: case 8888: type = kSHAPE_RGB32; break;
    }
    return type;
}
#endif
