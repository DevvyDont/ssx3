#include "common.h"
#include "ealib/shape.h"
#include "ealib/mem.h"
#include "libc.h"

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_clonesize);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern int SHAPE_size_4478(unsigned char *) __asm__("SHAPE_size");

/**
 * Computes how many bytes SHAPE_clone() needs to copy a shape and its attached blocks.
 *
 * Adds SHAPE_size() for each block in the chain, starting each block after the first at the next 16-byte
 * boundary relative to @p shp's own alignment. The palette and non-palette branches compute the same rounding.
 *
 * @param shp  the shape header
 * @return total size in bytes, or 0 for a null @p shp
 */
int SHAPE_clonesize(unsigned char *shp) {
    int size = 0;
    int align = (((int)shp + 15) & ~15) - (int)shp;

    if (shp) {
        do {
            int n = SHAPE_size_4478(shp);
            int off;
            if (size) {
                if (SHAPE_isclut(*shp)) {
                    int alignedSize = (size - align + 0x1F) & ~0xF;
                    int clutAlign = align - 0x10;
                    size = alignedSize + clutAlign;
                } else {
                    size = ((size - align + 0xF) & ~0xF) + align;
                }
            }
            off = *(int *)shp >> 8;
            { unsigned char *nextShape = shp + off; shp = off ? nextShape : 0; }
            size += n;
        } while (shp);
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_cloneat);
#ifdef SKIP_ASM
extern int SHAPE_size_neat(char *) __asm__("SHAPE_size");

/**
 * Copies a shape and its whole block chain to new memory, realigning each block and relinking the chain.
 *
 * Palette blocks get the stricter alignment. Metal-bin blocks of 0x15 bytes or more get "EAGL<n>" written at
 * +0x10.
 *
 * @param dst  destination memory, large enough for the realigned chain
 * @param src  the first block of the source chain, or 0
 */
void SHAPE_cloneat(char *dst, char *src) {
    char *curShape = src;
    int off = 0;
    char *prev = 0;
    char *lastClone;
    char *np;
    int align = (((int)curShape + 0xF) & -16) - (int)curShape;
    int clutAlign;
    int mask;
    int size, n;
    if (curShape != 0) {
        mask = -16;
        clutAlign = align - 0x10;
        do {
            size = SHAPE_size_neat(curShape);
            if (off != 0) {
                if (SHAPE_isclut(*(unsigned char *)curShape) != 0) {
                    off = (((off - align) + 0x1F) & mask) + clutAlign;
                } else {
                    off = (((off - align) + 0xF) & mask) + align;
                }
            }
            lastClone = prev;
            prev = dst + off;
            if (lastClone != 0) {
                *(int *)lastClone = *(unsigned char *)lastClone | ((prev - lastClone) << 8);
            }
            *(int *)prev = *(unsigned char *)prev;
            if (size != 0) {
                MEM_move(prev, curShape, size);
                if (*(unsigned char *)prev == kSHAPE_BLOCK_METALBIN && size >= 21) {
                    sprintf(prev + 0x10, "EAGL%d", ((SHAPE *)prev)->width);
                }
            }
            n = *(int *)curShape >> 8;
            np = 0;
            if (n != 0) np = curShape + n;
            curShape = np;
            off += size;
        } while (curShape != 0);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_clone);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern int SHAPE_clonesize_4690(int) __asm__("SHAPE_clonesize");
extern void *SHAPE_longname_4690(int) __asm__("SHAPE_longname");
extern void SHAPE_cloneat_4690(void *, int) __asm__("SHAPE_cloneat");
extern void *(*SHAPE_memallocalign_4690)(void *, int, int, int, int) __asm__("SHAPE_memallocalign");

/**
 * Makes a copy of a shape, with its attached blocks, in newly allocated memory.
 *
 * Allocates SHAPE_clonesize() bytes through the SHAPE_memallocalign hook (16-byte aligned, tagged with the
 * shape's long name) and fills it with SHAPE_cloneat(). The allocation is not checked for failure.
 *
 * @param shp  the shape to copy
 * @return the copy
 */
void *SHAPE_clone(int shp) {
    int sz = SHAPE_clonesize_4690(shp);
    void *newShape = SHAPE_memallocalign_4690(SHAPE_longname_4690(shp), sz, 0, 0x10, 0x400);

    SHAPE_cloneat_4690(newShape, shp);
    return newShape;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_isclut);
#ifdef SKIP_ASM
/**
 * Tells whether a shape block type is a palette (CLUT) block.
 *
 * @param shptype  the block type
 * @return 1 for the palette types (0x20-0x38 set), otherwise 0
 */
int SHAPE_isclut(int shptype) {
    int var_5;

    var_5 = 0;
    switch (shptype) {
    case 0x20:
    case 33:
    case 34:
    case 36:
    case 41:
    case 42:
    case 44:
    case 45:
    case 46:
    case 0x30:
    case 49:
    case 50:
    case 51:
    case 0x38:
        var_5 = 1;
        break;
    }
    return var_5;
}
#endif
