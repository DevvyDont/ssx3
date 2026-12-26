#include "common.h"
#include "ealib/shape.h"
#include "ealib/mem.h"
#include "libc.h"

// Copying a shape with the blocks chained to it. Each block's place in its 16 bytes is kept; a palette's data starts
// on a multiple of 16.
// Matched in part in peak3project's (github.com/peak3project/ssx3) and candidtheartist's
// (github.com/candidtheartist/ssx3) forks.

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_clonesize);
#ifdef SKIP_ASM
int SHAPE_clonesize(SHAPE *shp) {
    int size = 0;
    int align = (((int)shp + 15) & ~15) - (int)shp;

    if (shp) {
        do {
            int n = SHAPE_size(shp);
            if (size) {
                if (SHAPE_isclut(shp->type)) {
                    int alignedSize = (size - align + 0x1F) & ~0xF;
                    int clutAlign = align - 0x10;
                    size = alignedSize + clutAlign;
                } else {
                    size = ((size - align + 0xF) & ~0xF) + align;
                }
            }
            shp = SHAPE_next(shp);
            size += n;
        } while (shp);
    }
    return size;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_cloneat);
#ifdef SKIP_ASM
void SHAPE_cloneat(void *dst, SHAPE *src) {
    int off = 0;
    SHAPE *clone = 0;
    SHAPE *lastClone;
    int align = (((int)src + 0xF) & -16) - (int)src;
    int clutAlign;
    int mask;
    int size;
    if (src != 0) {
        mask = -16;
        clutAlign = align - 0x10;
        do {
            size = SHAPE_size(src);
            if (off != 0) {
                if (SHAPE_isclut(src->type) != 0) {
                    off = (((off - align) + 0x1F) & mask) + clutAlign;
                } else {
                    off = (((off - align) + 0xF) & mask) + align;
                }
            }
            lastClone = clone;
            clone = (SHAPE *)((char *)dst + off);
            if (lastClone != 0) {
                lastClone->next = (char *)clone - (char *)lastClone;
            }
            clone->next = 0;
            if (size != 0) {
                MEM_move(clone, src, size);
                if (clone->type == kSHAPE_BLOCK_METALBIN && size >= 21) {
                    sprintf((char *)(clone + 1), "EAGL%d", clone->width);
                }
            }
            src = SHAPE_next(src);
            off += size;
        } while (src != 0);
    }
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_clone);
#ifdef SKIP_ASM
SHAPE *SHAPE_clone(SHAPE *shp) {
    int size = SHAPE_clonesize(shp);
    SHAPE *clone = SHAPE_memallocalign(SHAPE_longname(shp), size, 0, 0x10, 0x400);

    SHAPE_cloneat(clone, shp);
    return clone;
}
#endif

//100%
INCLUDE_ASM("ealib/realshape/shpclone", SHAPE_isclut);
#ifdef SKIP_ASM
int SHAPE_isclut(int type) {
    int isClut;

    isClut = 0;
    switch (type) {
    case kSHAPE_CLUT16:
    case kSHAPE_CLUT32:
    case 0x22:
    case 0x24:
    case 0x29:
    case 0x2A:
    case 0x2C:
    case 0x2D:
    case 0x2E:
    case 0x30:
    case 0x31:
    case 0x32:
    case 0x33:
    case 0x38:
        isClut = 1;
        break;
    }
    return isClut;
}
#endif
