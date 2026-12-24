#include "common.h"
#include "bx/memblockman.h"
#include "bx/dynamicmemman.h"
#include "bx/memory.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void* cDynamicMemMan_dlmorecore(cDynamicMemMan* self, int64_t incr);
extern "C" void* cDynamicMemMan_dlmemalign(void* ms, unsigned int alignment, unsigned int bytes);
extern "C" void* cDynamicMemMan_dlmemalignhdr(void* ms, unsigned int alignment, unsigned int bytes,
    unsigned int offset);
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_cDynamicMemMan__FPv);
#ifdef SKIP_ASM
/**
 * Constructs an empty dynamic heap manager: zeroes its four words (malloc state, heap, core top, heap size).
 */
cDynamicMemMan::cDynamicMemMan()
{
    Heap = 0;
    CoreTop = 0;
    HeapSize = 0;
    MallocState = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", _$_14cDynamicMemMan);
#ifdef SKIP_ASM
/**
 * Destroys a dynamic heap manager: there is nothing to release.
 */
cDynamicMemMan::~cDynamicMemMan()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_init);
#ifdef SKIP_ASM
/**
 * Sets up a dynamic heap in a block of memory.
 *
 * The start is @p base rounded up to 16 (stored at +0x0); the first 0x380 bytes hold the zeroed malloc state, so the
 * free area starts at +0x4 = start + 0x380 (also +0x8) with size +0xC = the aligned remaining size minus 0x380.
 *
 * @param base  the memory to manage (On Tour heap)
 * @param size  its size in bytes
 */
void cDynamicMemMan::init(unsigned int base, unsigned int size)
{
    unsigned int start = (base + 0xF) & 0xFFFFFFF0;
    Heap = (char*)start;
    MallocState = (malloc_state*)start;
    HeapSize = (size - (start - base)) & 0xFFFFFFF0;
    MEM_fill((void*)start, 0, 888);
    Heap += 0x380;
    HeapSize -= 0x380;
    CoreTop = Heap;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_dlmorecore);
#ifdef SKIP_ASM
/**
 * Moves the heap's core top (+0x8) by @p incr bytes, like sbrk, within the heap (+0x4, size +0xC).
 *
 * A non-negative @p incr that still fits returns the old top; one that does not fit returns -1. A negative @p incr
 * moves the top down without a lower-bound check and returns the new top. cDynamicMemMan_sYSMALLOc and cDynamicMemMan_sYSTRIm use it as
 * their core.
 *
 * @param incr  the number of bytes to add (negative to give back)
 * @return the old top (new top when shrinking), or -1 (0xFFFFFFFF)
 */
void* cDynamicMemMan::dlmorecore(int64_t incr)
{
    if (incr >= 0) {
        char* old = CoreTop;
        char* top = old + incr;
        if (top <= Heap + HeapSize) {
            CoreTop = top;
            return old;
        }
    } else {
        return CoreTop += incr;
    }
    return (void*)0xFFFFFFFF;
}
#endif


//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_alloc);
#ifdef SKIP_ASM
/**
 * Allocates @p bytes from the dynamic heap (cDynamicMemMan_dlmalloc).
 *
 * @param bytes  the size requested
 * @return the memory, or null
 */
void* cDynamicMemMan::alloc(unsigned int bytes)
{
    return dlmalloc(bytes);
}
#endif

//99.29%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_allocAlign__FPv);
#ifdef SKIP_ASM
/**
 * Allocates aligned memory from the dynamic heap: forwards to cDynamicMemMan_dlmemalign.
 *
 * @param alignment the block's alignment in bytes
 * @param bytes the size requested
 * @return the block, or 0 when the heap is exhausted
 */
void* cDynamicMemMan::allocAlign(unsigned int alignment, unsigned int bytes)
{
    return cDynamicMemMan_dlmemalign(this, alignment, bytes);
}
#endif


//99.29%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_allocAlignHdr__FPv);
#ifdef SKIP_ASM
/**
 * Allocates memory from the dynamic heap whose payload, past a header, is aligned: forwards to
 * cDynamicMemMan_dlmemalignhdr.
 *
 * @param alignment the payload's alignment in bytes
 * @param bytes the size requested
 * @param offset the header size before the aligned payload
 * @return the block, or 0 when the heap is exhausted
 */
void* cDynamicMemMan::allocAlignHdr(unsigned int alignment, unsigned int bytes, unsigned int offset)
{
    return cDynamicMemMan_dlmemalignhdr(this, alignment, bytes, offset);
}
#endif


//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_isBlock);
#ifdef SKIP_ASM
/**
 * Returns whether an address lies strictly inside the dynamic heap (between +0x4 and +0x4 plus the size at +0xC).
 *
 * @param addr  the address to test
 * @return true when inside
 */
bool cDynamicMemMan::isBlock(const void* addr)
{
    const char* base = Heap;
    const char* end = base + HeapSize;
    return base < addr && addr < end;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", cDynamicMemMan_free__FPv);
#ifdef SKIP_ASM
/**
 * Frees a block of the dynamic heap (tail-calls dlfree).
 *
 * @param mem the block
 */
void cDynamicMemMan::free(void* mem)
{
    dlfree(mem);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", func_003200E0);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * Sits right after cDynamicMemMan_free. Nothing calls it.
 */
extern "C" void func_003200E0(void) {

}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer8_TMemContainer8__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 8-byte block pool's free list: 256 blocks of 8 bytes, each linked to the next.
 *
 * The list head at +0x800 points to the first block and the last block's link (+0x7F8) is 0. cMemBlockMan_initialize
 * runs it on the "m_container8" allocation (cMemBlockMan_m_container8).
 */
TMemContainer8::TMemContainer8()
{
    m_freeList = (TMemBlock8*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (unsigned int i = 0; i < 0xFF; i++) {
        *(void**)cursor = next;
        cursor += 8;
        next += 8;
    }
    m_blockList[255].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer16_TMemContainer16__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 16-byte block pool's free list: 512 blocks of 16 bytes, each linked to the next.
 *
 * The list head at +0x2000 points to the first block and the last block's link (+0x1FF0) is 0. cMemBlockMan_initialize
 * runs it on the "m_container16" allocation (cMemBlockMan_m_container16).
 */
TMemContainer16::TMemContainer16()
{
    m_freeList = (TMemBlock16*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (unsigned int i = 0; i < 0x1FF; i++) {
        *(void**)cursor = next;
        cursor += 0x10;
        next += 0x10;
    }
    m_blockList[511].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer32_TMemContainer32__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 32-byte block pool's free list: 768 blocks of 32 bytes, each linked to the next.
 *
 * The list head at +0x6000 points to the first block and the last block's link (+0x5FE0) is 0. cMemBlockMan_initialize
 * runs it on the "m_container32" allocation (cMemBlockMan_m_container32).
 */
TMemContainer32::TMemContainer32()
{
    m_freeList = (TMemBlock32*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (unsigned int i = 0; i < 767; i++) {
        *(void**)cursor = next;
        cursor += 0x20;
        next += 0x20;
    }
    m_blockList[767].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer64_TMemContainer64__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 64-byte block pool's free list: 3200 blocks of 64 bytes, each linked to the next.
 *
 * The list head at +0x32000 points to the first block and the last block's link (+0x31FC0) is 0.
 * cMemBlockMan_initialize runs it on the "m_container64" allocation (cMemBlockMan_m_container64).
 */
TMemContainer64::TMemContainer64()
{
    unsigned int i = 0;
    m_freeList = (TMemBlock64*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (; i < 3199; i++) {
        *(void**)cursor = next;
        cursor += 0x40;
        next += 0x40;
    }
    m_blockList[3199].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer128_TMemContainer128__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 128-byte block pool's free list: 1200 blocks of 128 bytes, each linked to the next.
 *
 * The list head at +0x25800 points to the first block and the last block's link (+0x25780) is 0.
 * cMemBlockMan_initialize runs it on the "m_container128" allocation (cMemBlockMan_m_container128).
 */
TMemContainer128::TMemContainer128()
{
    unsigned int i = 0;
    m_freeList = (TMemBlock128*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (; i < 1199; i++) {
        *(void**)cursor = next;
        cursor += 0x80;
        next += 0x80;
    }
    m_blockList[1199].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer256_TMemContainer256__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 256-byte block pool's free list: 512 blocks of 256 bytes, each linked to the next.
 *
 * The list head at +0x20000 points to the first block and the last block's link (+0x1FF00) is 0.
 * cMemBlockMan_initialize runs it on the "m_container256" allocation (cMemBlockMan_m_container256).
 */
TMemContainer256::TMemContainer256()
{
    unsigned int i = 0;
    m_freeList = (TMemBlock256*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (; i < 0x1FF; i++) {
        *(void**)cursor = next;
        cursor += 0x100;
        next += 0x100;
    }
    m_blockList[511].m_pNext = 0;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer512_TMemContainer512__FPv);
#ifdef SKIP_ASM
/**
 * Builds the 512-byte block pool's free list: 256 blocks of 512 bytes, each linked to the next.
 *
 * The list head at +0x20000 points to the first block and the last block's link (+0x1FE00) is 0.
 * cMemBlockMan_initialize runs it on the "m_container512" allocation (cMemBlockMan_m_container512).
 */
TMemContainer512::TMemContainer512()
{
    unsigned int i = 0;
    m_freeList = (TMemBlock512*)this;
    char* cursor = (char*)this;
    char* next = (char*)&m_blockList[1];
    for (; i < 0xFF; i++) {
        *(void**)cursor = next;
        cursor += 0x200;
        next += 0x200;
    }
    m_blockList[255].m_pNext = 0;
}
#endif


//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer8_alloc__FPv);
#ifdef SKIP_ASM
/**
 * Takes a block from the 8-byte pool.
 *
 * Pops the head of the free list at +0x800; when the pool is empty it falls back to cMemBlockMan_alloc(12). Nothing in
 * the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer8::alloc(unsigned int align)
{
    void* node = m_freeList;
    if (node != 0) {
        void* next = *(void**)node;
        m_freeList = (TMemBlock8*)next;
        return node;
    }
    return cMemBlockMan_alloc(0xC, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer16_alloc__FPv);
#ifdef SKIP_ASM
/**
 * Takes a block from the 16-byte pool.
 *
 * Pops the head of the free list at +0x2000; when the pool is empty it falls back to cMemBlockMan_alloc(20). Nothing in
 * the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer16::alloc(unsigned int align)
{
    void* node = m_freeList;
    if (node != 0) {
        void* next = *(void**)node;
        m_freeList = (TMemBlock16*)next;
        return node;
    }
    return cMemBlockMan_alloc(20, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer32_alloc__FPv);
#ifdef SKIP_ASM
/**
 * Takes a block from the 32-byte pool.
 *
 * Pops the head of the free list at +0x6000; when the pool is empty it falls back to cMemBlockMan_alloc(36). Nothing in
 * the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer32::alloc(unsigned int align)
{
    void* node = m_freeList;
    if (node != 0) {
        void* next = *(void**)node;
        m_freeList = (TMemBlock32*)next;
        return node;
    }
    return cMemBlockMan_alloc(36, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer64_alloc__FPv);
#ifdef SKIP_ASM
static inline void* popFreeNode(void** head)
{
    void* node = *head;
    *head = *(void**)node;
    return node;
}

/**
 * Takes a block from the 64-byte pool.
 *
 * Pops the head of the free list at +0x32000; when the pool is empty it falls back to cMemBlockMan_alloc(68). Nothing
 * in the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer64::alloc(unsigned int align)
{
    if (m_freeList != 0) {
        return popFreeNode((void**)(&m_freeList));
    }
    return cMemBlockMan_alloc(68, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer128_alloc__FPv);
#ifdef SKIP_ASM
/**
 * Takes a block from the 128-byte pool.
 *
 * Pops the head of the free list at +0x25800; when the pool is empty it falls back to cMemBlockMan_alloc(132). Nothing
 * in the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer128::alloc(unsigned int align)
{
    if (m_freeList != 0) {
        return popFreeNode((void**)(&m_freeList));
    }
    return cMemBlockMan_alloc(132, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer256_alloc__FPv);
#ifdef SKIP_ASM
static inline void* reserveBlock_0408(TMemBlock256** blockptr)
{
    TMemBlock256* block = *blockptr;
    *blockptr = block->m_pNext;
    return block;
}

/**
 * Takes a block from the 256-byte pool.
 *
 * Pops the head of the free list at +0x20000; when the pool is empty it falls back to cMemBlockMan_alloc(260), passing
 * @p align on. Nothing in the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer256::alloc(unsigned int align)
{
    if (m_freeList != 0) {
        return reserveBlock_0408(&m_freeList);
    }
    return cMemBlockMan_alloc(260, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer512_alloc__FPv);
#ifdef SKIP_ASM
static inline void* reserveBlock_0448(TMemBlock512** blockptr)
{
    TMemBlock512* block = *blockptr;
    *blockptr = block->m_pNext;
    return block;
}

/**
 * Takes a block from the 512-byte pool.
 *
 * Pops the head of the free list at +0x20000; when the pool is empty it falls back to cMemBlockMan_alloc(516), passing
 * @p align on. Nothing in the C calls it.
 *
 * @param align  the alignment, passed to the fallback
 * @return the block
 */
void* TMemContainer512::alloc(unsigned int align)
{
    if (m_freeList != 0) {
        return reserveBlock_0448(&m_freeList);
    }
    return cMemBlockMan_alloc(516, align);
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer8_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 8-byte pool by pushing it onto the free list at +0x800.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container8.
 *
 * @param node  the block to free
 */
void TMemContainer8::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock8*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer16_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 16-byte pool by pushing it onto the free list at +0x2000.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container16.
 *
 * @param node  the block to free
 */
void TMemContainer16::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock16*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer32_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 32-byte pool by pushing it onto the free list at +0x6000.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container32.
 *
 * @param node  the block to free
 */
void TMemContainer32::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock32*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer64_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 64-byte pool by pushing it onto the free list at +0x32000.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container64.
 *
 * @param node  the block to free
 */
void TMemContainer64::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock64*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer128_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 128-byte pool by pushing it onto the free list at +0x25800.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container128.
 *
 * @param node  the block to free
 */
void TMemContainer128::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock128*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer256_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 256-byte pool by pushing it onto the free list at +0x20000.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container256.
 *
 * @param node  the block to free
 */
void TMemContainer256::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock256*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer512_free__FPvPPv);
#ifdef SKIP_ASM
/**
 * Returns a block to the 512-byte pool by pushing it onto the free list at +0x20000.
 *
 * The block's first word becomes the link. cMemBlockMan_free calls it for addresses inside cMemBlockMan_m_container512.
 *
 * @param node  the block to free
 */
void TMemContainer512::free(void** node)
{
    *node = (void*)m_freeList;
    m_freeList = (TMemBlock512*)node;
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer8_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 8-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container8.
 */
void TMemContainer8::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer16_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 16-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container16.
 */
void TMemContainer16::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer32_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 32-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container32.
 */
void TMemContainer32::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer64_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 64-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container64.
 */
void TMemContainer64::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer128_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 128-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container128.
 */
void TMemContainer128::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer256_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 256-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container256.
 */
void TMemContainer256::validate()
{
}
#endif

//100%
INCLUDE_ASM("bx/dynamicmem", TMemContainer512_validate__Fv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body): the 512-byte pool's check.
 *
 * cMemBlockMan_validate calls it on cMemBlockMan_m_container512.
 */
void TMemContainer512::validate()
{
}
#endif
