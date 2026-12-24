#include "common.h"
#include "bx/dynamicmemman.h"
#include "bx/memory.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "pc_hook.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/memblockman.h"
#include "bx/memnew.h"

//100%
INCLUDE_ASM("bx/memman", cMemMan_totalUnused);
#ifdef SKIP_ASM
/**
 * Returns the free bytes in the dynamic heap.
 *
 * Locks cMemMan_m_mutex, takes cDynamicMemMan_dlmallinfo's mallinfo of TheDynamicMemMan and returns cMemMan_m_heapSize minus its
 * uordblks (the bytes handed out), then unlocks. On Tour calls cDynamicMemMan::totalUsed, which retail inlines.
 *
 * @return the unused heap bytes
 */
// Free heap bytes: heap size minus the bytes dlmalloc has handed out.
extern "C" int cMemMan_totalUnused(void)
{
    MUTEX_lock(cMemMan_m_mutex);
    mallinfo mi = ((cDynamicMemMan*)TheDynamicMemMan)->dlmallinfo();
    int freeBytes = cMemMan_m_heapSize - mi.uordblks;
    MUTEX_unlock(cMemMan_m_mutex);
    return freeBytes;
}
#endif

//100%
INCLUDE_ASM("bx/memman", cMemMan_initialize);
#ifdef SKIP_ASM
extern void* cMemMan_m_mutex[16];

/**
 * Sets up the memory manager on a heap region.
 *
 * Creates the manager mutex, records the heap base and size, initialises TheDynamicMemMan over the region
 * (cDynamicMemMan_init, which 16-byte aligns it and reserves a 0x380-byte header), marks the manager initialised and
 * then initialises the block manager.
 *
 * @param base  start address of the heap
 * @param size  heap size in bytes
 */
extern "C" void cMemMan_initialize(unsigned int base, unsigned int size)
{
    MUTEX_create(cMemMan_m_mutex);
    cMemMan_m_heap = base;
    cMemMan_m_heapSize = size;
    ((cDynamicMemMan*)TheDynamicMemMan)->init(base, size);
    cMemMan_m_initialized = 1;
    cMemBlockMan_initialize();
}
#endif

//100%
INCLUDE_ASM("bx/memman", cMemMan_internalAlloc);
#ifdef SKIP_ASM
extern "C" void MEM_clear(void* p, unsigned int n);

/**
 * Allocates memory from the fixed-size block pools or the dynamic heap.
 *
 * A request of 1-0x200 bytes with @p top clear uses cMemBlockMan_alloc (cMemBlockMan::alloc). Otherwise the alignment is
 * raised to at least 16 and TheDynamicMemMan allocates from the top (cDynamicMemMan_allocAlignHdr) or bottom (cDynamicMemMan_allocAlign) of the
 * heap. A negative @p flags fills the new block with MEM_clear.
 *
 * @param size  bytes wanted
 * @param align  the alignment; at least 16 is used for heap blocks
 * @param flags  allocation flags; negative asks for the block to be filled
 * @param top  nonzero to allocate from the top of the heap
 * @return the block, or null
 */
extern "C" void* cMemMan_internalAlloc(unsigned int size, unsigned int align, int flags, int top)
{
    void* block;
    if (top == 0 && size != 0 && size <= 0x200) {
        block = cMemBlockMan_alloc(size, align);
    } else {
        if (align <= 15)
            align = 16;
        if (top != 0)
            block = ((cDynamicMemMan*)TheDynamicMemMan)->allocAlignHdr(align, size, top);   // retail: top stays in $a3
        else
            block = ((cDynamicMemMan*)TheDynamicMemMan)->allocAlign(align, size);
    }
    if (block != 0 && flags < 0)
        MEM_clear(block, size);
    return block;
}
#endif

//100%
INCLUDE_ASM("bx/memman", cMemMan_internalFree);
#ifdef SKIP_ASM
#ifdef HOST
extern "C" int PlatPresFree(void* block);
#endif /* HOST */

/**
 * Frees memory from either the block pools or the dynamic heap.
 *
 * Null is ignored. A block-pool address (cMemBlockMan_isMemBlock) goes to cMemBlockMan_free, anything else to cDynamicMemMan_free__FPv on
 * TheDynamicMemMan.
 *
 * @param block  the block to free, or null
 */
extern "C" void cMemMan_internalFree(void* block)
{
#ifdef HOST
    if (PlatPresFree(block)) {  // online rollback: a presentation pool block (host/plat/arena.h)
        return;
    }
#endif /* HOST */
    if (block != 0)
    {
        PC_HOOK(heap_guard_free, block); // PC: SSX3_HEAP_GUARD checks the block's canary (pc/heapguard.cpp)
        if (cMemBlockMan_isMemBlock(block) != 0)
        {
            cMemBlockMan_free(block);
        }
        else
        {
            ((cDynamicMemMan*)TheDynamicMemMan)->free(block);
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/memman", cMemMan_internalBlockSize);
#ifdef SKIP_ASM
/**
 * Returns the usable size of a block: its pool's block size, or for a heap block its usable size in the dynamic heap.
 *
 * cMemBlockMan_blockSize gives 8 to 512 for an address inside one of the cMemBlockMan pools; otherwise cDynamicMemMan_dlmalloc_usable_size measures
 * the chunk in TheDynamicMemMan. blockSize returns it under the cMemMan mutex and cMemMan_internalResizeBlock uses it
 * for the old block.
 *
 * @return the block size
 */
extern "C" unsigned int cMemMan_internalBlockSize(void* self)
{
    unsigned int size = cMemBlockMan_blockSize(self);
    if (size == 0) {
        size = ((cDynamicMemMan*)TheDynamicMemMan)->dlmalloc_usable_size(self);
    }
    PC_HOOK(heap_guard_block_size, self, &size); // PC: a guarded block's size asked for (pc/heapguard.cpp)
    return size;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("bx/memman", cMemMan_internalResizeBlock);
#ifdef SKIP_ASM
extern "C" void MUTEX_lock(void* mutex);
extern "C" void MUTEX_unlock(void* mutex);
extern "C" void* func_0041605C(void* dst, const void* src, int n);
// PORT: operator_new__FUi takes (size, tag, flags, align) here.
void* operator_new_K2(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

static inline unsigned int cMemMan_blockSizeK2(void* p)
{
    MUTEX_lock(cMemMan_m_mutex);
    unsigned int n = cMemMan_internalBlockSize(p);
    MUTEX_unlock(cMemMan_m_mutex);
    return n;
}

static inline void cMemMan_freeBlockK2(void* p)
{
    MUTEX_lock(cMemMan_m_mutex);
    cMemMan_internalFree(p);
    MUTEX_unlock(cMemMan_m_mutex);
}

/**
 * Resizes a heap block by allocating a new one, copying the contents across and freeing the old block.
 *
 * The new block comes from operator new with the tag "resizeBlock" and flags 0x100. It copies the smaller of
 * @p size and the old block's size (func_0041605C, probably memcpy); the size query and the free each take the
 * memory manager's mutex.
 *
 * @param old   block to resize; freed on return
 * @param size  new size in bytes
 * @return the new block, which callers must use in place of @p old
 */
extern "C" void* cMemMan_internalResizeBlock(void* old, unsigned int size)
{
    void* newBlock = operator_new_K2(size, "resizeBlock", 0x100, 0);
    func_0041605C(newBlock, old, size < cMemMan_blockSizeK2(old) ? size : cMemMan_blockSizeK2(old));
    cMemMan_freeBlockK2(old);
    return newBlock;
}
#endif

//100%
INCLUDE_ASM("bx/memman", cMemMan_validate);
#ifdef SKIP_ASM
/**
 * Checks the memory manager's pools for corruption.
 *
 * Locks cMemMan_m_mutex around cMemBlockMan_validate (cMemBlockMan::validate), whose per-pool checks are empty in this build.
 */
extern "C" void cMemMan_validate(void)
{
    MUTEX_lock(cMemMan_m_mutex);
    cMemBlockMan_validate();
    MUTEX_unlock(cMemMan_m_mutex);
}
#endif
