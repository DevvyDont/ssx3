#include "common.h"
#include "main/debugmenu.h"
#include "visualfx/avalanche.h"

//100%
INCLUDE_ASM("main/debugmenu", MEM_initblock);
#ifdef SKIP_ASM
/**
 * Writes a memory-manager block header: the "MB" magic (0x424D), flags, size and the next and previous
 * blocks.
 *
 * Belongs to the memory manager (its only callers are in mem/memstd); the name and header-size arguments are
 * not
 * stored.
 *
 * @param name  the heap name (unused)
 * @param size  block size in bytes, excluding the 16-byte header
 * @param infoSize  the heap's extra header size (unused)
 * @param flags  block flags
 * @param prev  the previous block
 * @param next  the next block
 * @return @p size + 16, the block's size with its header (declared as a pointer)
 */
extern "C" void* MEM_initblock(void* self, int name, void* size, int infoSize, short flags, int prev, int next)
{
    *(short*)self = 16973;
    *(short*)((char*)self + 0x2) = flags;
    *(int*)((char*)self + 0x4) = (int)size;
    *(int*)((char*)self + 0x8) = next;
    *(int*)((char*)self + 0xc) = prev;
    return (char*)size + 0x10;
}
#endif


//100%
INCLUDE_ASM("main/debugmenu", clearMemClassBuffer);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int val, int n);
extern char memclass[];

/**
 * Clears the 256-byte buffer memclass with MEM_fill.
 */
extern "C" void clearMemClassBuffer(void)
{
    MEM_fill(memclass, 0, 0x100);
}
#endif
