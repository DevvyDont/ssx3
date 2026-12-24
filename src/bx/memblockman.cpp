#include "common.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/memblockman.h"
#include "bx/dynamicmemman.h"
#include "bx/memnew.h"
#include "bx/memory.h"

#ifdef SKIP_ASM
extern "C" void MEM_clear(void* p, unsigned int n);
extern "C" void* cMemMan_internalAlloc(unsigned int size, unsigned int align, int flags, int top);
#endif

//100%
INCLUDE_ASM("bx/memblockman", func_00319D08);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * Follows cMemMan_validate in the unit. Nothing calls it.
 */
extern "C" void func_00319D08(void) {

}
#endif

//100%
INCLUDE_ASM("bx/memblockman", func_00319D10__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * cAppMan_mainLoop calls it with no arguments right after func_00319D18(1, 1) when it swaps in a new module.
 */
void func_00319D10(void* self)
{
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", func_00319D18__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0 (stub).
 *
 * cAppMan_mainLoop calls it with (1, 1) when it swaps in a new module, then calls func_00319D10.
 *
 * @return 0
 */
int func_00319D18(void* self)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_initialize);
#ifdef SKIP_ASM
/**
 * Creates the seven fixed-size block pools ("m_container8" to "m_container512") and marks the block manager
 * ready.
 */
extern "C" void cMemBlockMan_initialize(void)
{
    cMemBlockMan_m_container8 = new ("m_container8", 0x1000000, 0) TMemContainer8;
    cMemBlockMan_m_container16 = new ("m_container16", 0x2000000, 0) TMemContainer16;
    cMemBlockMan_m_container32 = new ("m_container32", 0x3000000, 0) TMemContainer32;
    cMemBlockMan_m_container64 = new ("m_container64", 0x4000000, 0) TMemContainer64;
    cMemBlockMan_m_container128 = new ("m_container128", 0x5000000, 0) TMemContainer128;
    cMemBlockMan_m_container256 = new ("m_container256", 0x6000000, 0) TMemContainer256;
    cMemBlockMan_m_container512 = new ("m_container512", 0x7000000, 0) TMemContainer512;
    cMemBlockMan_m_initialized = 1;
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_alloc);
#ifdef SKIP_ASM
// PORT: the pool allocators are bound with their real (pool, align) arity; the
// symbols are named __FPv upstream.

/**
 * Allocates a small block from the fixed-size block pools, or from the heap when they cannot serve it.
 *
 * The size becomes max(@p size, @p align) rounded up to 4; once the pools exist (cMemBlockMan_m_initialized) the first
 * pool of 8, 16, 32, 64, 128, 256 or 512 bytes that fits serves it (cMemBlockMan_m_container8 ...). Larger requests, or
 * any before initialisation (as size 0x201), go to cMemMan_internalAlloc (cMemMan::internalAlloc) with at least 8-byte
 * alignment.
 *
 * @param size  bytes wanted
 * @param align  the alignment
 * @return the block
 */
extern "C" void* cMemBlockMan_alloc(unsigned int size, unsigned int align)
{
    size = size > align ? size : align;
    if (cMemBlockMan_m_initialized) {
        size = size + (-(size & 3) & 3);
        if (size <= 8)
            return ((TMemContainer8*)cMemBlockMan_m_container8)->alloc(align);
        if (size <= 0x10)
            return ((TMemContainer16*)cMemBlockMan_m_container16)->alloc(align);
        if (size <= 0x20)
            return ((TMemContainer32*)cMemBlockMan_m_container32)->alloc(align);
        if (size <= 0x40)
            return ((TMemContainer64*)cMemBlockMan_m_container64)->alloc(align);
        if (size <= 0x80)
            return ((TMemContainer128*)cMemBlockMan_m_container128)->alloc(align);
        if (size <= 0x100)
            return ((TMemContainer256*)cMemBlockMan_m_container256)->alloc(align);
        if (size <= 0x200)
            return ((TMemContainer512*)cMemBlockMan_m_container512)->alloc(align);
    } else
        size = 513;
    return cMemMan_internalAlloc(size, align > 7 ? align : 8, 0, 0);
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_free);
#ifdef SKIP_ASM
template <unsigned int N>
inline bool inPool_319F68(void* pool, void* p)
{
    return (unsigned int)((char*)p - (char*)pool) < N;
}

/**
 * Returns a block to the fixed-size pool it came from.
 *
 * Tests the address against each pool's range (8-byte pool 0x800 bytes, 16: 0x2000, 32: 0x6000, 64: 0x32000, 128:
 * 0x25800, 256 and 512: 0x20000) and calls that pool's free; an address in no pool is ignored.
 *
 * @param block  the block
 */
extern "C" void cMemBlockMan_free(void* block)
{
    if (inPool_319F68<0x800>(cMemBlockMan_m_container8, block))
        ((TMemContainer8*)cMemBlockMan_m_container8)->free((void**)block);
    else if (inPool_319F68<0x2000>(cMemBlockMan_m_container16, block))
        ((TMemContainer16*)cMemBlockMan_m_container16)->free((void**)block);
    else if (inPool_319F68<0x6000>(cMemBlockMan_m_container32, block))
        ((TMemContainer32*)cMemBlockMan_m_container32)->free((void**)block);
    else if (inPool_319F68<0x32000>(cMemBlockMan_m_container64, block))
        ((TMemContainer64*)cMemBlockMan_m_container64)->free((void**)block);
    else if (inPool_319F68<0x25800>(cMemBlockMan_m_container128, block))
        ((TMemContainer128*)cMemBlockMan_m_container128)->free((void**)block);
    else if (inPool_319F68<0x20000>(cMemBlockMan_m_container256, block))
        ((TMemContainer256*)cMemBlockMan_m_container256)->free((void**)block);
    else if (inPool_319F68<0x20000>(cMemBlockMan_m_container512, block))
        ((TMemContainer512*)cMemBlockMan_m_container512)->free((void**)block);
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_isMemBlock);
#ifdef SKIP_ASM
static inline int cMemBlockMan_isMemBlock_in(void* p, void* base, unsigned int size)
{
    return (unsigned int)((char*)p - (char*)base) <= size - 1;
}

/**
 * Tells whether an address belongs to one of the fixed-size block pools.
 *
 * Same ranges as cMemBlockMan_free: 8-byte pool 0x800 bytes, 16: 0x2000, 32: 0x6000, 64: 0x32000, 128: 0x25800, 256 and
 * 512: 0x20000.
 *
 * @param block  the address
 * @return 1 when it is inside a pool
 */
extern "C" int cMemBlockMan_isMemBlock(void* block)
{
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container8, 0x800))
        return 1;
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container16, 0x2000))
        return 1;
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container32, 0x6000))
        return 1;
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container64, 0x32000))
        return 1;
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container128, 0x25800))
        return 1;
    if (cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container256, 0x20000))
        return 1;
    return cMemBlockMan_isMemBlock_in(block, cMemBlockMan_m_container512, 0x20000);
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_blockSize);
#ifdef SKIP_ASM
static inline int cMemBlockMan_blockSize_in(void* p, void* base, unsigned int size)
{
    return (unsigned int)((char*)p - (char*)base) <= size - 1;
}

/**
 * Returns the block size of the cMemBlockMan pool that holds an address, or 0 when no pool does.
 *
 * Checks the pools in turn: cMemBlockMan_m_container8 (0x800 bytes, 8-byte blocks), cMemBlockMan_m_container16
 * (0x2000, 16), cMemBlockMan_m_container32 (0x6000, 32), cMemBlockMan_m_container64 (0x32000, 64),
 * cMemBlockMan_m_container128 (0x25800, 128), cMemBlockMan_m_container256 (0x20000, 256) and
 * cMemBlockMan_m_container512 (0x20000, 512). The same range test as cMemBlockMan_isMemBlock, but it returns the size.
 * cMemMan_internalBlockSize uses it to tell pool blocks from heap blocks.
 *
 * @param addr  the address to look up
 * @return 8, 16, 32, 64, 128, 256 or 512 for a pool address, else 0
 */
extern "C" int cMemBlockMan_blockSize(void* addr)
{
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container8, 0x800))
        return 0x8;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container16, 0x2000))
        return 0x10;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container32, 0x6000))
        return 0x20;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container64, 0x32000))
        return 0x40;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container128, 0x25800))
        return 0x80;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container256, 0x20000))
        return 0x100;
    if (cMemBlockMan_blockSize_in(addr, cMemBlockMan_m_container512, 0x20000))
        return 0x200;
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/memblockman", cMemBlockMan_validate);
#ifdef SKIP_ASM
// PORT: these empty stubs are defined as f(void), but this caller passes one argument.
void TMemContainer8_validate_1(void*) __asm__("TMemContainer8_validate__Fv");
void TMemContainer16_validate_1(void*) __asm__("TMemContainer16_validate__Fv");
void TMemContainer32_validate_1(void*) __asm__("TMemContainer32_validate__Fv");
void TMemContainer64_validate_1(void*) __asm__("TMemContainer64_validate__Fv");
void TMemContainer128_validate_1(void*) __asm__("TMemContainer128_validate__Fv");
void TMemContainer256_validate_1(void*) __asm__("TMemContainer256_validate__Fv");
void TMemContainer512_validate_1(void*) __asm__("TMemContainer512_validate__Fv");

/**
 * Checks all fixed-size block pools for corruption.
 *
 * When cMemBlockMan_m_initialized is set, calls the per-pool validate functions TMemContainer8_validate ... TMemContainer512_validate on the
 * 8- to 512-byte pools; they are empty in this build.
 */
extern "C" void cMemBlockMan_validate(void)
{
    if (cMemBlockMan_m_initialized != 0) {
        TMemContainer8_validate_1(cMemBlockMan_m_container8);
        TMemContainer16_validate_1(cMemBlockMan_m_container16);
        TMemContainer32_validate_1(cMemBlockMan_m_container32);
        TMemContainer64_validate_1(cMemBlockMan_m_container64);
        TMemContainer128_validate_1(cMemBlockMan_m_container128);
        TMemContainer256_validate_1(cMemBlockMan_m_container256);
        TMemContainer512_validate_1(cMemBlockMan_m_container512);
    }
}
#endif
