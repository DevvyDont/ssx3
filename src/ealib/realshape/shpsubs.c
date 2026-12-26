#include "common.h"
#include "eeasm.h"
#include "ealib/shape.h"
#include "ealib/refpack.h"
#include "libc.h"

// Shape files (.ssh) and what a shape's header says.
// Matched in part in peak3project's (github.com/peak3project/ssx3) fork.

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_cluttype);
#ifdef SKIP_ASM
// The type of a palette's block, by the bits of an entry; 0 for a depth that has none.
int SHAPE_cluttype(int bpp) {
    int type;

    type = 0;
    switch (bpp) {
    case 15:
    case 16:
        type = kSHAPE_CLUT16;
        break;
    case 18:
    case 24:
        type = 0;
        break;
    case 32:
        type = kSHAPE_CLUT32;
        break;
    }
    return type;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_locatez);
#ifdef SKIP_ASM
// By the long name if the shape has one, else by the 4 characters of the file's table.
SHAPE *SHAPE_locatez(SHAPEFILE *file, const char *name) {
    int i;
    int n = file->num;
    char namebuf[8];
    char *shapeName;
    for (i = 0; i < n; i++) {
        shapeName = SHAPE_longname((SHAPE *)((char *)file + file->tbl[i].offset));
        if (shapeName == 0) {
            namebuf[4] = 0;
            SHAPE_name(file, i, namebuf);
            shapeName = namebuf;
        }
        if (strcmp(shapeName, name) == 0)
            return (SHAPE *)((char *)file + file->tbl[i].offset);
    }
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_locate);
#ifdef SKIP_ASM
SHAPE *SHAPE_locate(SHAPEFILE *file, const char *name) {
    return SHAPE_locatez(file, name);
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_depth);
#ifdef SKIP_ASM
int SHAPE_depth(const SHAPE *shp) {
    return shapetypetobpp[shp->type & 0x7F];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_depth1);
#ifdef SKIP_ASM
int SHAPE_depth1(int type) {
    return shapetypetobpp[type & 0x7F];
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_longname);
#ifdef SKIP_ASM
char *SHAPE_longname(SHAPE *shp) {
    while (shp) {
        if (shp->type == kSHAPE_BLOCK_LONGNAME) {
            return (char *)&shp->width;
        }
        shp = SHAPE_next(shp);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_size1);
#ifdef SKIP_ASM
// The size of an image with its header and mipmaps; 0 if it is empty. A mipmap starts on a multiple of 16.
int SHAPE_size1(int type, int width, int height, unsigned int mipmaps, int swizzled) {
    unsigned int i;
    int shpsize;
    SHAPE shp;
    int bpp;
    int mipwidth;
    int mipheight;
    int bitsPerLine;

    shpsize = 0;
    shp.type = type;
    bpp = SHAPE_depth(&shp);
    if (bpp == 15) {
        bpp = 16;
    }
    if ((type == kSHAPE_CLUT16 || type == kSHAPE_CLUT32) && swizzled) {
        // the hardware swaps the palette's entries 8..15 with 16..23: a palette that ends among them needs room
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
            if (type == kSHAPE_DXT1 || type == kSHAPE_DXT3 || type == kSHAPE_DXT5) {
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
int SHAPE_size(SHAPE *shp) {
    SHAPEIMAGE *image = (SHAPEIMAGE *)shp;
    int metalBinSize;
    int shapeSize = 0;
    int flags;
    unsigned int payloadSize;
    char *packed;
    unsigned int type = image->type;
    switch (type) {
    // a long name, a comment and an entry table have a word, or their text, where an image has its size
    case kSHAPE_BLOCK_LONGNAME:
        return strlen((char *)&image->width) + 5;
    case kSHAPE_BLOCK_COMMENT:
        return *(int *)&image->width + 8;
    case kSHAPE_BLOCK_ENTRY_TABLE:
        return (*(int *)&image->width << 3) + 8;
    case kSHAPE_BLOCK_METALBIN:
        if ((unsigned short)image->height & kSHAPEMETALBIN_USED) {
            payloadSize = (unsigned short)image->width;
            if (payloadSize == 0) payloadSize = 0xF0;
            return payloadSize + 0x10;
        }
        return 0x10;
    default:
        if (image->type & kSHAPE_PACKED) {
            metalBinSize = 0;
            if (image->flags & kSHAPE_REFERENCED) {
                packed = (char *)image + image->dataoffset;
            } else {
                packed = (char *)image + 0x10;
            }
            if (sizerefpack((unsigned char *)packed, &metalBinSize) != 0) {
                shapeSize = metalBinSize + 0x10;
            }
        } else {
            flags = image->flags;
            shapeSize = SHAPE_size1(image->type, image->width, image->height, (unsigned int)flags >> 28,
                                    (flags >> 13) & 1);
        }
        return shapeSize;
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_count);
#ifdef SKIP_ASM
// PORT: hand-written, as SHAPE_pointer and SHAPE_name: it starts 4 mod 8, where gcc aligns every function to 8, and
// leaves the jr's delay slot empty. A port replaces it with `return *(int *)((char *)s + 8);`.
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
// Returns the number of entries in a shape file's directory.
int SHAPE_count(const SHAPEFILE *file) {
    return file->num;
}
#endif /* EE_INLINE_ASM */
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_pointer);
#ifdef SKIP_ASM
// PORT: hand-written bounds-checked shape lookup returning base + table[i].off (the assembler bgeu macro sltu $1 +
// beqz $1, $9/$11 temporaries, li as addiu $2,$0,0 where gcc emits move; same body as the landed PORT SHAPE_name with
// offset 0x14 for 0x10); a port replaces it with `char *f(char *s, unsigned i) { return i < *(unsigned *)(s + 8) ? s +
// *(int *)(s + 0x14 + i * 8) : 0; }`.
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
// Returns the shape (image) a shape file's directory entry points to. index is compared unsigned with the entry
// count, so a negative index is out of range too.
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
// Copies the four-character name of a shape directory entry into a buffer.
// PORT: PS2-only hand-written bounds-checked unaligned store: the assembler bgeu macro (sltu $1 + beqz $1), an
// explicit load-delay nop, swr/swl; the whole body is one asm block so the PS2 build stays byte-exact. A port replaces
// this function.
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
// Copies the four-character name of a shape directory entry into a buffer (the host's version).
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
void *SHAPE_getMetalBinData(SHAPE *shp) {
    void *data = 0;

    while (shp != 0) {
        if (shp->type == kSHAPE_BLOCK_METALBIN) {
            data = shp + 1;
            if (!((unsigned short)shp->height & kSHAPEMETALBIN_USED)) data = 0;
            break;
        }
        shp = SHAPE_next(shp);
    }
    return data;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpsubs", SHAPE_type);
#ifdef SKIP_ASM
// A pixel format's type, by its bits a pixel or a component; 0: not one of the shape library's.
int SHAPE_type(int bpc) {
    int type = 0;
    switch (bpc) {
    case 4: type = kSHAPE_PAL4; break;
    case 8: type = kSHAPE_PAL8; break;
    case 15: case 16: case 555: case 1555: type = kSHAPE_RGB15; break;
    case 32: case 8888: type = kSHAPE_RGB32; break;
    }
    return type;
}
#endif
