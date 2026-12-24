#include "common.h"
#include "bx/blockman.h"

//100%
INCLUDE_ASM("bx/blockman", cBlockMan_cBlockMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty block manager: no memory, size or groups, and an alignment (+0x10) of 16.
 *
 * Called on gBlockMan during static initialisation.
 */
cBlockMan::cBlockMan()
{
    Memory = 0;
    Allignment = 0x10;
    MemorySize = 0;
    Groups = 0;
    NumGroups = 0;
}
#endif

//100%
INCLUDE_ASM("bx/blockman", cBlockMan_allignSize);
#ifdef SKIP_ASM
/**
 * Rounds a size up to a multiple of the block manager's alignment (+0x10).
 *
 * cBlockMan_init uses it for the block sizes and the total memory size.
 *
 * @param size  the size in bytes
 * @return @p size rounded up
 */
int cBlockMan::allignSize(int size)
{
    int align = Allignment;
    return align * ((size + align - 1) / align);
}
#endif

INCLUDE_ASM("bx/blockman", cBlockMan_init);


//100%
INCLUDE_ASM("bx/blockman", cBlockMan_isBlock);
#ifdef SKIP_ASM
/**
 * Returns whether an address lies inside the block manager's memory (+0x0, size +0x4).
 *
 * The test is offset > 0, so the very first block, at the start of the memory, is reported as outside; likely bug
 * (cBlockMan_free tests offset >= 0). Nothing in the C calls it.
 *
 * @param addr  the address to test
 * @return 1 when inside, else 0
 */
int cBlockMan::isBlock(int addr)
{
    int temp_5;
    int var_3;

    temp_5 = addr - ((int)Memory);
    var_3 = 0;
    if (temp_5 > 0) {
        var_3 = temp_5 < (MemorySize);
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("bx/blockman", cBlockMan_alloc);
#ifdef SKIP_ASM

/**
 * Takes a free block from the first group whose block size fits @p size.
 *
 * Walks the groups (16 bytes each from +0x8, count +0xC): the first one with a block size (+0x8) of at least @p size
 * and a non-empty free list (+0xC) gives up the head of that list. A full group falls through to the next, larger one.
 *
 * @param size  the size needed in bytes
 * @return the block, or null when no group can serve it
 */
int* cBlockMan::alloc(unsigned int size)
{
    int i;
    tBlockGroup* pool;
    int* head;

    for (i = 0; i < NumGroups; i++) {
        pool = (tBlockGroup*)((i << 4) + (int)Groups);
        if (pool->Size >= size) {
            head = ((int*)pool->FreeBlocks);
            if (head != 0) {
                (*(int**)&pool->FreeBlocks) = (int*)*head;
                return head;
            }
        }
    }
    return 0;
}
#endif
//100%
INCLUDE_ASM("bx/blockman", cBlockMan_free);
#ifdef SKIP_ASM

/**
 * Returns a block to the free list of the group whose memory contains it.
 *
 * Finds the group (16 bytes each from +0x8, count +0xC) whose range (+0x0, size +0x4) holds @p ptr and pushes the block
 * onto its free list (+0xC). A pointer from no group is ignored.
 *
 * @param ptr  the block to free
 */
void cBlockMan::free(int* ptr)
{
    int i;
    int off;
    tBlockGroup* pool;

    for (i = 0; i < NumGroups; i++) {
        pool = (tBlockGroup*)((i << 4) + (int)Groups);
        off = (int)ptr - ((int)pool->MemBlock);
        if (off >= 0 && off < pool->MemBlockSize) {
            *ptr = (int)((int*)pool->FreeBlocks);
            (*(int**)&((tBlockGroup*)((i << 4) + (int)Groups))->FreeBlocks) = ptr;
            return;
        }
    }
}
#endif
