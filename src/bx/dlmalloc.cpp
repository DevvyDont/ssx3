#include "common.h"
#include "bx/dynamicmemman.h"
#include "bx/dynamicmem.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "libc.h"

//100%
INCLUDE_ASM("bx/dlmalloc", largebin_index);
#ifdef SKIP_ASM
/**
 * Returns the large-bin index (32 to 95) for a chunk size, from its highest set bit and the next two bits.
 *
 * Sizes of 0x1000000 or more give 95. cDynamicMemMan::dlmalloc uses it to find the bin to search and to file chunks.
 *
 * @param sz  the chunk size in bytes
 * @return the bin index
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// dlmalloc 2.7 largebin_index() (portable highest-bit version).
extern "C" int largebin_index(unsigned int sz)
{
    unsigned int x = sz >> 8;
    unsigned int shift;
    if (x >= 0x10000)
        return 95;
    {
        unsigned int n = ((x - 0x100) >> 16) & 8;
        x <<= n;
        shift = ((x - 0x1000) >> 16) & 4;
        n += shift;
        x <<= shift;
        shift = ((x - 0x4000) >> 16) & 2;
        n += shift;
        x = (x << shift) >> 14;
        shift = 13 - n + (x & ~(x >> 1));
    }
    return 32 + (shift << 2) + ((sz >> (shift + 6)) & 3);
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", malloc_init_state__FPv);
#ifdef SKIP_ASM
/**
 * Initialises a malloc state: empty circular bins, default limits, and the top chunk at the first bin.
 *
 * Points both links of the 95 bins (from +0x38) at themselves, sets the fastbin limit (+0x0) to 0x50 keeping its low
 * two flag bits, trim threshold 0x8000 (+0x344), mmap threshold 0x40000 (+0x34C), top pad and mmap count 0 (+0x348,
 * +0x354), page size 0x1000 (+0x35C), the contiguous flag (bit 0 of +0x360) and the top (+0x30) to the first bin.
 * cDynamicMemMan::malloc_consolidate calls it on a state whose fastbin limit is still 0.
 */
void malloc_init_state(void* vself)
{
    // ORIGINAL-PTR: dlmalloc 2.7's bin_at: each bin is a fake chunk 8 bytes before its bins[] pair, so its fd / bk
    // land on the pair; the bins are walked in 8-byte steps (a byte heap)
    malloc_state* self = (malloc_state*)vself;
    char* bin = (char*)&self->bins[0];
    for (int i = 94; i >= 0; i--) {
        *(void**)(bin + 0xC) = bin;
        *(void**)(bin + 0x8) = bin;
        bin += 8;
    }
    self->mmap_threshold = 0x40000;
    self->trim_threshold = 0x8000;
    self->morecore_properties |= 1;
    self->max_fast = (self->max_fast & 3) | 0x50;
    self->top = (malloc_chunk*)(&self->bins[0]);
    self->top_pad = 0;
    self->n_mmaps_max = 0;
    self->pagesize = 0x1000;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", sYSMALLOc__14cDynamicMemManUiP12malloc_state);
#ifdef SKIP_ASM
// dlmalloc 2.7 sYSMALLOc()
extern "C" void* dlmalloc__14cDynamicMemManUi(cDynamicMemMan* ms, unsigned int bytes);
extern "C" void malloc_consolidate__14cDynamicMemManP12malloc_state(cDynamicMemMan* ms, malloc_state* av);



/**
 * Gets more memory for the heap from its core (cDynamicMemMan::dlmorecore) and allocates a chunk of @p nb bytes from the grown top.
 *
 * When fast chunks exist (bit 1 of +0x0) it consolidates them (cDynamicMemMan::malloc_consolidate) and retries cDynamicMemMan::dlmalloc instead.
 * Otherwise it asks cDynamicMemMan::dlmorecore for nb + top pad + 16 bytes rounded to the page (less the old top when the core is
 * contiguous), fixes up a foreign or misaligned break with a second request, frees the old top when the new memory is
 * not adjacent, and updates sbrked_mem and its maxima.
 *
 * Returns the chunk carved from the new top, or sets *__errno() to 12 (ENOMEM) and returns null. cDynamicMemMan::dlmalloc
 * ends with it.
 *
 * @param nb  the padded chunk size needed
 * @param av  the malloc state
 * @return the new memory, or null
 */
void* cDynamicMemMan::sYSMALLOc(unsigned int nb, malloc_state* av)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    malloc_chunk* old_top;
    unsigned int old_size;
    char* old_end;
    int64_t size;
    char* brk;
    int64_t correction;
    char* snd_brk;
    unsigned int front_misalign;
    unsigned int end_misalign;
    char* aligned_brk;
    malloc_chunk* chunk;
    malloc_chunk* remainder;
    unsigned int remainder_size;
    unsigned int sum;
    unsigned int pagemask = av->pagesize - 1;

    if (av->max_fast & 2) {
        malloc_consolidate((malloc_state*)av);
        return dlmalloc(nb - 15);
    }

    old_top = av->top;
    old_size = old_top->size & ~3U;
    old_end = (char*)old_top + old_size;

    brk = snd_brk = (char*)0xFFFFFFFF;

    size = nb + av->top_pad + 16;
    if (av->morecore_properties & 1)
        size -= old_size;
    size = (size + pagemask) & ~pagemask;
    if (size > 0)
        brk = (char*)this->dlmorecore(size);

    if (brk != (char*)0xFFFFFFFF) {
        av->sbrked_mem += size;

        if (brk == old_end && snd_brk == (char*)0xFFFFFFFF) {
            old_top->size = (size + old_size) | 1;
        } else {
            front_misalign = 0;
            end_misalign = 0;
            correction = 0;
            aligned_brk = brk;

            if ((av->morecore_properties & 1) && old_size != 0 && brk < old_end) {
                av->morecore_properties &= ~1U;
            }

            if (av->morecore_properties & 1) {
                if (old_size != 0)
                    av->sbrked_mem += brk - old_end;

                front_misalign = (unsigned int)(brk + 8) & 15;
                if (front_misalign > 0) {
                    correction = 16 - front_misalign;
                    aligned_brk += correction;
                }

                correction += old_size;

                end_misalign = (unsigned int)(brk + size + correction);
                correction += ((end_misalign + pagemask) & ~pagemask) - end_misalign;

                snd_brk = (char*)this->dlmorecore(correction);

                if (snd_brk == (char*)0xFFFFFFFF) {
                    correction = 0;
                    snd_brk = (char*)this->dlmorecore(0);
                } else if (snd_brk < brk) {
                    snd_brk = brk + size;
                    correction = 0;
                    av->morecore_properties &= ~1U;
                }
            } else {
                if (snd_brk == (char*)0xFFFFFFFF) {
                    snd_brk = (char*)this->dlmorecore(0);
                    av->sbrked_mem += snd_brk - brk - size;
                }
            }

            if (snd_brk != (char*)0xFFFFFFFF) {
                (*(malloc_chunk**)&av->top) = (malloc_chunk*)aligned_brk;
                av->top->size = (snd_brk - aligned_brk + correction) | 1;
                av->sbrked_mem += correction;

                if (old_size != 0) {
                    old_size = (old_size - 12) & ~15U;
                    old_top->size = old_size | 1;
                    ((malloc_chunk*)((char*)old_top + old_size))->size = 5;
                    ((malloc_chunk*)((char*)old_top + old_size + 4))->size = 5;
                    if (old_size >= 16) {
                        unsigned int tt = av->trim_threshold;
                        av->trim_threshold = 0xFFFFFFFF;
                        dlfree(&old_top->fd);
                        av->trim_threshold = tt;
                    }
                }
            }
        }

        sum = av->sbrked_mem;
        if (sum > av->max_sbrked_mem)
            av->max_sbrked_mem = sum;
        sum += av->mmapped_mem;
        if (sum > av->max_total_mem)
            av->max_total_mem = sum;

        chunk = av->top;
        size = chunk->size & ~3U;
        if ((unsigned int)size >= (unsigned int)(nb + 16)) {
            remainder_size = size - nb;
            remainder = (malloc_chunk*)((char*)chunk + nb);
            (*(malloc_chunk**)&av->top) = remainder;
            chunk->size = nb | 1;
            remainder->size = remainder_size | 1;
            return (char*)&chunk->fd;
        }
    }

    *__errno() = 12;
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", sYSTRIm__14cDynamicMemManUiP12malloc_state);
#ifdef SKIP_ASM
// PORT: libgcc 64-bit helpers called by name so the relocations match
// (__divdi3 / __muldi3 in the retail ELF's unnamed libgcc copy).
extern "C" int64_t __divdi3(int64_t a, int64_t b);
extern "C" int64_t __muldi3(int64_t a, int64_t b);



/**
 * Gives unused memory at the top of the heap back to its core (cDynamicMemMan::dlmorecore with a negative size), keeping @p topPad
 * bytes.
 *
 * Releases whole pages only, and only when the core's current end is still the top chunk's end; updates the top size
 * and sbrked_mem.
 *
 * @param topPad  bytes to keep above what is in use
 * @param av  the malloc state
 * @return true when memory was released
 */
bool cDynamicMemMan::sYSTRIm(unsigned int topPad, malloc_state* av)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    int64_t top_size;
    int64_t extra;
    int64_t released;
    char* current_brk;
    char* new_brk;
    unsigned int pagesz;

    pagesz = av->pagesize;
    top_size = av->top->size & ~3;
    extra = __muldi3(__divdi3(top_size - topPad - 16 + (pagesz - 1), pagesz) - 1, pagesz);
    if (extra > 0) {
        current_brk = (char*)this->dlmorecore(0);
        if (current_brk == (char*)(av->top) + top_size) {
            this->dlmorecore(-extra);
            new_brk = (char*)this->dlmorecore(0);
            if (new_brk != (char*)0xFFFFFFFF) {
                released = current_brk - new_brk;
                if (released != 0) {
                    av->sbrked_mem -= released;
                    av->top->size = (top_size - released) | 1;
                    return true;
                }
            }
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlmalloc__14cDynamicMemManUi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// dlmalloc 2.7.0 malloc()

#define bin_at_E818(av, i) ((malloc_chunk*)((char*)&(av)->bins[(i) << 1] - 8))

/**
 * Allocates @p bytes from the heap (dlmalloc 2.7's malloc on 16-byte aligned chunks).
 *
 * Sizes of 0xFFFFFFE0 or more set *__errno() to 12 (ENOMEM) and return null. Otherwise it tries the fast bins,
 * the small bins, the unsorted chunks (filing them into their bins, largebin_index for large ones), the best-fitting
 * larger bin through the bin map, then the top chunk, and finally grows the heap with cDynamicMemMan::sYSMALLOc. Every other
 * allocator here (cDynamicMemMan::alloc, calloc, realloc, memalign, cDynamicMemMan::iALLOc) goes through it.
 *
 * @param bytes  the size requested
 * @return the memory, or null
 */
void* cDynamicMemMan::dlmalloc(unsigned int bytes)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, chunk2mem, and bin_at's
    // fake chunk 8 bytes before each bins[] pair): a byte heap
    malloc_state* av = MallocState;
    unsigned int nb;
    unsigned int idx;
    malloc_chunk* bin;
    malloc_chunk** fb;
    malloc_chunk* victim;
    unsigned int size;
    int victim_index;
    malloc_chunk* remainder;
    unsigned int remainder_size;
    unsigned int block;
    unsigned int bit;
    unsigned int map;
    malloc_chunk* fwd;
    malloc_chunk* bck;

    if (bytes >= (unsigned int)-32) {
        *__errno() = 12;
        return 0;
    }
    nb = (bytes + 4 + 15 < 16) ? 16 : (bytes + 4 + 15) & ~15U;

    if (!(av->max_fast & 1)) {
        if (av->max_fast == 0)
            malloc_consolidate(av);
        goto use_top;
    }

    if (nb <= av->max_fast) {
        fb = &av->fastbins[(nb >> 3) - 2];
        if ((victim = *fb) != 0) {
            *fb = victim->fd;
            return (char*)&victim->fd;
        }
    }

    if (nb < 256) {
        idx = nb >> 3;
        malloc_chunk** base = &av->bins[idx << 1];
        bin = (malloc_chunk*)((char*)base - 8);
        if ((victim = base[1]) != bin) {
            bck = victim->bk;
            ((malloc_chunk*)((char*)victim + nb))->size |= 1;
            base[1] = bck;
            bck->fd = bin;
            return (char*)&victim->fd;
        }
    } else {
        idx = largebin_index(nb);
        if (av->max_fast & 2)
            malloc_consolidate(av);
    }

    while ((victim = bin_at_E818(av, 1)->bk) != bin_at_E818(av, 1)) {
        bck = victim->bk;
        size = victim->size & ~3U;

        if (nb < 256 && bck == bin_at_E818(av, 1) && victim == av->last_remainder && size > nb + 16) {
            remainder_size = size - nb;
            remainder = (malloc_chunk*)((char*)victim + nb);
            av->bins[3] = av->bins[2] = remainder;
            av->last_remainder = remainder;
            remainder->bk = remainder->fd = bin_at_E818(av, 1);
            victim->size = nb | 1;
            remainder->size = remainder_size | 1;
            ((malloc_chunk*)((char*)remainder + remainder_size))->prev_size = remainder_size;
            return (char*)&victim->fd;
        }

        bin_at_E818(av, 1)->bk = bck;
        bck->fd = bin_at_E818(av, 1);

        if (size == nb) {
            ((malloc_chunk*)((char*)victim + size))->size |= 1;
            return (char*)&victim->fd;
        }

        if (size < 256) {
            victim_index = size >> 3;
            malloc_chunk** base = &av->bins[victim_index << 1];
            bck = (malloc_chunk*)((char*)base - 8);
            fwd = base[0];
        } else {
            victim_index = largebin_index(size);
            malloc_chunk** base = &av->bins[victim_index << 1];
            bck = (malloc_chunk*)((char*)base - 8);
            fwd = base[0];
            if (fwd != bck) {
                if (size < bck->bk->size) {
                    fwd = bck;
                    bck = base[1];
                } else if (size >= 256) {
                    size |= 1;
                    while (size < fwd->size)
                        fwd = fwd->fd;
                    bck = fwd->bk;
                }
            }
        }

        av->binmap[victim_index >> 5] |= 1U << (victim_index & 31);
        victim->bk = bck;
        victim->fd = fwd;
        fwd->bk = victim;
        bck->fd = victim;
    }

    if (!(nb < 256)) {
        malloc_chunk** base = &av->bins[idx << 1];
        bin = (malloc_chunk*)((char*)base - 8);
        for (victim = base[1]; victim != bin; victim = victim->bk) {
            size = victim->size & ~3U;
            if (size >= nb) {
                remainder_size = size - nb;
                fwd = victim->fd;
                bck = victim->bk;
                fwd->bk = bck;
                bck->fd = fwd;
                void* mem = (char*)&victim->fd;
                if (remainder_size < 16) {
                    ((malloc_chunk*)((char*)victim + size))->size |= 1;
                    return mem;
                } else {
                    remainder = (malloc_chunk*)((char*)victim + nb);
                    av->bins[3] = av->bins[2] = remainder;
                    remainder->bk = remainder->fd = bin_at_E818(av, 1);
                    victim->size = nb | 1;
                    remainder->size = remainder_size | 1;
                    ((malloc_chunk*)((char*)remainder + remainder_size))->prev_size = remainder_size;
                    return mem;
                }
            }
        }
    }

    ++idx;
    bin = bin_at_E818(av, idx);
    block = idx >> 5;
    map = av->binmap[block];
    bit = 1U << (idx & 31);

    for (;;) {
        if (bit > map || bit == 0) {
            do {
                if (++block >= 3)
                    goto use_top;
            } while ((map = av->binmap[block]) == 0);
            bin = bin_at_E818(av, block << 5);
            bit = 1;
        }

        while ((bit & map) == 0) {
            bin = (malloc_chunk*)(&bin->fd);
            bit <<= 1;
        }

        victim = bin->bk;
        if (victim == bin) {
            av->binmap[block] = map &= ~bit;
            bin = (malloc_chunk*)(&bin->fd);
            bit <<= 1;
        } else {
            size = victim->size & ~3U;
            remainder_size = size - nb;
            bck = victim->bk;
            bin->bk = bck;
            bck->fd = bin;
            if (remainder_size < 16) {
                ((malloc_chunk*)((char*)victim + size))->size |= 1;
                return (char*)&victim->fd;
            } else {
                remainder = (malloc_chunk*)((char*)victim + nb);
                av->bins[3] = av->bins[2] = remainder;
                remainder->bk = remainder->fd = bin_at_E818(av, 1);
                if (nb < 256)
                    av->last_remainder = remainder;
                victim->size = nb | 1;
                remainder->size = remainder_size | 1;
                ((malloc_chunk*)((char*)remainder + remainder_size))->prev_size = remainder_size;
                return (char*)&victim->fd;
            }
        }
    }

use_top:
    victim = av->top;
    size = victim->size & ~3U;
    if (size >= nb + 16) {
        remainder_size = size - nb;
        remainder = (malloc_chunk*)((char*)victim + nb);
        av->top = remainder;
        victim->size = nb | 1;
        remainder->size = remainder_size | 1;
        return (char*)&victim->fd;
    }
    return sYSMALLOc(nb, av);
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlfree__14cDynamicMemManPv);
#ifdef SKIP_ASM
// PORT: the unit declares cDynamicMemMan::dlfree(void*); the body really takes (ms, mem).

/**
 * Releases a heap block back to the dynamic memory manager (dlmalloc's free).
 *
 * Small chunks go to their fast bin; others are merged with free neighbours and put in the unsorted bin, or merged into
 * the top chunk, which may then be trimmed (cDynamicMemMan::sYSTRIm) after consolidating the fast bins (cDynamicMemMan::malloc_consolidate). The C
 * definition is cDynamicMemMan::dlfree, bound by asm label because the unit declares cDynamicMemMan::dlfree with one argument.
 *
 * @param mem  the block to free, or null
 */
void cDynamicMemMan::dlfree(void* mem)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    malloc_state* av = MallocState;
    malloc_chunk* freedChunk;
    malloc_chunk* nextchunk;
    unsigned int size;
    unsigned int nextsize;
    unsigned int prevsize;
    int nextinuse;
    malloc_chunk* bck;
    malloc_chunk* fwd;
    malloc_chunk** fb;

    // PORT: chunk header reads go through (int)mem - 8 (pointer in int) to match gcc 2.95 offset folding
    if (mem != 0)
    {
        size = ((malloc_chunk*)((int)mem - 8))->size & ~3U;
        freedChunk = (malloc_chunk*)((char*)mem - 8);
        if (size <= av->max_fast)
        {
            av->max_fast |= 3;
            fb = &av->fastbins[(size >> 3) - 2];
            *(malloc_chunk**)mem = *fb;
            *fb = freedChunk;
        }
        else if (!(((malloc_chunk*)((int)mem - 8))->size & 2))
        {
            av->max_fast |= 1;
            nextchunk = (malloc_chunk*)((char*)freedChunk + size);
            nextsize = nextchunk->size & ~3U;
            if (!(((malloc_chunk*)((int)mem - 8))->size & 1))
            {
                prevsize = freedChunk->prev_size;
                size += prevsize;
                freedChunk = (malloc_chunk*)((char*)freedChunk - (int64_t)prevsize);
                fwd = freedChunk->fd;
                bck = freedChunk->bk;
                fwd->bk = bck;
                bck->fd = fwd;
            }
            if (nextchunk != av->top)
            {
                nextinuse = ((malloc_chunk*)((char*)nextchunk + nextsize))->size & 1;
                nextchunk->size = nextsize;
                if (!nextinuse)
                {
                    fwd = nextchunk->fd;
                    bck = nextchunk->bk;
                    fwd->bk = bck;
                    bck->fd = fwd;
                    size += nextsize;
                }
                fwd = ((malloc_chunk*)((char*)&((malloc_chunk**)&av->bins[0])[1 << 1] - 8))->fd;
                freedChunk->bk = (malloc_chunk*)((char*)&((malloc_chunk**)&av->bins[0])[1 << 1] - 8);
                freedChunk->fd = fwd;
                ((malloc_chunk*)((char*)&((malloc_chunk**)&av->bins[0])[1 << 1] - 8))->fd = freedChunk;
                fwd->bk = freedChunk;
                freedChunk->size = size | 1;
                ((malloc_chunk*)((char*)freedChunk + size))->prev_size = size;
            }
            else
            {
                size += nextsize;
                freedChunk->size = size | 1;
                (*(malloc_chunk**)&av->top) = freedChunk;
            }
            if (size >= 0x4000)
            {
                if (av->max_fast & 2)
                    malloc_consolidate((malloc_state*)av);
                if ((av->top->size & ~3U) >= av->trim_threshold)
                    sYSTRIm(av->top_pad, (malloc_state*)av);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", malloc_consolidate__14cDynamicMemManP12malloc_state);
#ifdef SKIP_ASM
/**
 * Merges every chunk in the fast bins with its free neighbours and moves the results to the unsorted bin or the top.
 *
 * Clears the fast-chunks flag (bit 1 of +0x0) first. A state whose fastbin limit (+0x0) is 0 has never been set up and
 * gets malloc_init_state instead.
 *
 * @param av  the malloc state
 */
void cDynamicMemMan::malloc_consolidate(malloc_state* av)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    malloc_chunk** fb;
    malloc_chunk** maxfb;
    malloc_chunk* chunk;
    malloc_chunk* nextp;
    malloc_chunk* unsorted_bin;
    malloc_chunk* first_unsorted;
    malloc_chunk* nextchunk;
    unsigned int size;
    unsigned int nextsize;
    unsigned int prevsize;
    int nextinuse;
    malloc_chunk* bck;
    malloc_chunk* fwd;

    if (av->max_fast != 0) {
        av->max_fast &= ~2U;
        unsorted_bin = (malloc_chunk*)((char*)&((malloc_chunk**)&av->bins[0])[1 << 1] - 8);
        maxfb = &av->fastbins[(av->max_fast >> 3) - 2];
        fb = &av->fastbins[0];
        do {
            if ((chunk = *fb) != 0) {
                *fb = 0;
                do {
                    nextp = chunk->fd;
                    size = chunk->size & ~1U;
                    nextchunk = (malloc_chunk*)((char*)chunk + size);
                    nextsize = nextchunk->size & ~3U;
                    if (!(chunk->size & 1)) {
                        prevsize = chunk->prev_size;
                        size += prevsize;
                        chunk = (malloc_chunk*)((char*)chunk - (int64_t)prevsize);
                        fwd = chunk->fd;
                        bck = chunk->bk;
                        fwd->bk = bck;
                        bck->fd = fwd;
                    }
                    if (nextchunk != av->top) {
                        nextinuse = ((malloc_chunk*)((char*)nextchunk + nextsize))->size & 1;
                        nextchunk->size = nextsize;
                        if (!nextinuse) {
                            size += nextsize;
                            fwd = nextchunk->fd;
                            bck = nextchunk->bk;
                            fwd->bk = bck;
                            bck->fd = fwd;
                        }
                        first_unsorted = unsorted_bin->fd;
                        unsorted_bin->fd = chunk;
                        first_unsorted->bk = chunk;
                        chunk->size = size | 1;
                        chunk->bk = unsorted_bin;
                        chunk->fd = first_unsorted;
                        ((malloc_chunk*)((char*)chunk + size))->prev_size = size;
                    } else {
                        size += nextsize;
                        chunk->size = size | 1;
                        (*(malloc_chunk**)&av->top) = chunk;
                    }
                } while ((chunk = nextp) != 0);
            }
        } while (fb++ != maxfb);
    } else {
        malloc_init_state(av);
    }
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlrealloc__14cDynamicMemManPvUi);
#ifdef SKIP_ASM
/**
 * Resizes an allocation (dlmalloc 2.7's realloc), in place when it can.
 *
 * A null @p oldmem allocates with cDynamicMemMan::dlmalloc. Otherwise it grows into the top or a free next chunk, or allocates a
 * new block, copies the contents (MEM_copy) and frees the old one with cDynamicMemMan::dlfree; any surplus is split off
 * and freed. Sizes of 0xFFFFFFE0 or more set *__errno() to 12 (ENOMEM) and return null.
 *
 * @param oldmem  the allocation to resize, or null
 * @param bytes  the new size
 * @return the resized allocation, or null
 */
void* cDynamicMemMan::dlrealloc(void* oldmem, unsigned int bytes)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    char* av = *(char**)this;
    unsigned int nb;
    malloc_chunk* oldp;
    unsigned int oldsize;
    malloc_chunk* newp;
    unsigned int newsize;
    char* newmem;
    malloc_chunk* next;
    malloc_chunk* remainder;
    unsigned int remainder_size;
    unsigned int head;

    if (oldmem == 0)
        return dlmalloc(bytes);

    if (bytes >= (unsigned int)-32)
        goto nomem;
    nb = (bytes + 4 + 15 < 16) ? 16 : (bytes + 4 + 15) & ~15;

    head = *(unsigned int*)((char*)oldmem - 4);
    oldp = (malloc_chunk*)((char*)oldmem - 8);
    oldsize = head & ~3;
    if (head & 2)
        goto nomem;

    if (oldsize >= nb) {
        newp = oldp;
        newsize = oldsize;
    } else {
        next = (malloc_chunk*)((char*)oldp + oldsize);
        if (next == *(malloc_chunk**)(av + 0x30)) {
            if ((newsize = oldsize + (next->size & ~3)) >= nb + 16) {
                *(unsigned int*)((int)oldmem - 4) = (head & 1) | nb;
                *(malloc_chunk**)(av + 0x30) = (malloc_chunk*)((char*)oldp + nb);
                ((malloc_chunk*)((char*)oldp + nb))->size = (newsize - nb) | 1;
                return oldmem;
            }
        } else if (!(((malloc_chunk*)((char*)next + (next->size & ~1)))->size & 1) &&
                   (newsize = oldsize + (next->size & ~3)) >= nb) {
            malloc_chunk* bck;
            malloc_chunk* fwd;
            newp = oldp;
            fwd = next->fd;
            bck = next->bk;
            fwd->bk = bck;
            bck->fd = fwd;
            goto split;
        }

        newmem = (char*)dlmalloc(nb - 15);
        if (newmem == 0)
            return 0;
        newp = (malloc_chunk*)(newmem - 8);
        newsize = *(unsigned int*)(newmem - 4) & ~3;
        if (newp == next) {
            newsize += oldsize;
            newp = oldp;
        } else {
            unsigned int copysize = oldsize - 4;
            unsigned int* sp = (unsigned int*)oldmem;
            unsigned int* dp = (unsigned int*)newmem;
            unsigned int ncopies = copysize / 4;
            if (ncopies > 9) {
                MEM_copy(dp, sp, copysize);
            } else {
                dp[0] = sp[0];
                dp[1] = sp[1];
                dp[2] = sp[2];
                if (ncopies > 4) {
                    dp[3] = sp[3];
                    dp[4] = sp[4];
                    if (ncopies > 6) {
                        dp[5] = sp[5];
                        dp[6] = sp[6];
                        if (ncopies > 8) {
                            dp[7] = sp[7];
                            dp[8] = sp[8];
                        }
                    }
                }
            }
            dlfree(oldmem);
            return (char*)&newp->fd;
        }
    }

split:
    remainder_size = newsize - nb;
    if (remainder_size < 16) {
        newp->size = (newp->size & 1) | newsize;
        ((malloc_chunk*)((char*)newp + newsize))->size |= 1;
    } else {
        remainder = (malloc_chunk*)((char*)newp + nb);
        newp->size = (newp->size & 1) | nb;
        remainder->size = remainder_size | 1;
        ((malloc_chunk*)((char*)remainder + remainder_size))->size |= 1;
        dlfree(&remainder->fd);
    }
    return (char*)&newp->fd;

nomem:
    *__errno() = 12;
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", cDynamicMemMan_dlmemalign);
#ifdef SKIP_ASM
// dlmalloc 2.7 mEMALIGn()


// PORT: the unit declares cDynamicMemMan_dlmemalign(void*); the body really takes (ms, alignment, bytes).

/**
 * Allocates @p bytes aligned to a power of two of at least @p alignment (dlmalloc 2.7's memalign).
 *
 * An alignment of 16 or less is a plain cDynamicMemMan::dlmalloc. Otherwise it over-allocates by the alignment, frees the leading
 * part and any surplus tail (cDynamicMemMan::dlfree) and returns the aligned chunk. cDynamicMemMan_dlvalloc and cDynamicMemMan_dlpvalloc call
 * it with the page size.
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param alignment  the alignment wanted
 * @param bytes  the size requested
 * @return the aligned memory, or null
 */
extern "C" void* cDynamicMemMan_dlmemalign(void* ms, unsigned int alignment, unsigned int bytes)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    unsigned int nb;
    char* rawMem;
    malloc_chunk* memChunk;
    char* brk;
    malloc_chunk* newp;
    unsigned int newsize;
    unsigned int leadsize;
    malloc_chunk* remainder;
    unsigned int remainder_size;
    unsigned int size;

    if (alignment <= 16)
        return ((cDynamicMemMan*)ms)->dlmalloc(bytes);
    if (alignment < 16)
        alignment = 16;
    if ((alignment & (alignment - 1)) != 0) {
        unsigned int alignPow2 = 16 * 2;
        while (alignPow2 < alignment)
            alignPow2 <<= 1;
        alignment = alignPow2;
    }
    if (bytes >= (unsigned int)-32) {
        *__errno() = 12;
        return 0;
    }
    nb = (bytes + 4 + 15 < 16) ? 16 : (bytes + 4 + 15) & ~15;
    rawMem = (char*)((cDynamicMemMan*)ms)->dlmalloc(nb + alignment + 16);
    if (rawMem == 0)
        return 0;
    memChunk = (malloc_chunk*)(rawMem - 8);
    // PORT: chunk header reads go through (int)m - 8 (pointer in int) to match gcc 2.95 offset folding
    if ((unsigned int)rawMem % alignment != 0) {
        brk = (char*)(((unsigned int)(rawMem + alignment - 1) & -(int)alignment) - 8);
        if ((unsigned int)(brk - (char*)memChunk) < 16)
            brk += alignment;
        newp = (malloc_chunk*)brk;
        leadsize = brk - (char*)memChunk;
        newsize = (((malloc_chunk*)((int)rawMem - 8))->size & ~3) - leadsize;
        if (((malloc_chunk*)((int)rawMem - 8))->size & 2) {
            newp->prev_size = ((malloc_chunk*)((int)rawMem - 8))->prev_size + leadsize;
            newp->size = newsize | 2;
            return (char*)&newp->fd;
        }
        newp->size = newsize | 1;
        ((malloc_chunk*)((char*)newp + newsize))->size |= 1;
        ((malloc_chunk*)((int)rawMem - 8))->size = (((malloc_chunk*)((int)rawMem - 8))->size & 1) | leadsize;
        ((cDynamicMemMan*)ms)->dlfree(&memChunk->fd);
        memChunk = newp;
    }
    if (!(memChunk->size & 2)) {
        size = memChunk->size & ~3;
        if (size > nb + 16) {
            remainder_size = size - nb;
            remainder = (malloc_chunk*)((char*)memChunk + nb);
            remainder->size = remainder_size | 1;
            memChunk->size = (memChunk->size & 1) | nb;
            ((cDynamicMemMan*)ms)->dlfree(&remainder->fd);
        }
    }
    return (char*)&memChunk->fd;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", cDynamicMemMan_dlmemalignhdr);
#ifdef SKIP_ASM
// dlmalloc 2.7 mEMALIGn() variant: aligns the address mem + offset instead of mem


// PORT: the unit declares cDynamicMemMan_dlmemalignhdr(void*); the body really takes (ms, alignment, bytes, offset).

/**
 * Allocates memory so that the address @p offset bytes into it is aligned to @p alignment (memalign with a header).
 *
 * Works like cDynamicMemMan_dlmemalign on bytes + offset. Likely bug: for an alignment of 16 or less it returns
 * cDynamicMemMan::dlmalloc(bytes) without adding the offset, so the block lacks the header's room.
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param alignment  the alignment wanted
 * @param bytes  the size requested
 * @param offset  the header size: the address this far into the block is aligned
 * @return the memory, or null
 */
extern "C" void* cDynamicMemMan_dlmemalignhdr(void* ms, unsigned int alignment, unsigned int bytes, unsigned int offset)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    unsigned int nb;
    char* rawMem;
    malloc_chunk* memChunk;
    char* brk;
    malloc_chunk* newp;
    unsigned int newsize;
    unsigned int leadsize;
    malloc_chunk* remainder;
    unsigned int remainder_size;
    unsigned int size;

    if (alignment <= 16)
        return ((cDynamicMemMan*)ms)->dlmalloc(bytes);
    if (alignment < 16)
        alignment = 16;
    if ((alignment & (alignment - 1)) != 0) {
        unsigned int alignPow2 = 16 * 2;
        while (alignPow2 < alignment)
            alignPow2 <<= 1;
        alignment = alignPow2;
    }
    bytes += offset;
    if (bytes >= (unsigned int)-32) {
        *__errno() = 12;
        return 0;
    }
    nb = (bytes + 4 + 15 < 16) ? 16 : (bytes + 4 + 15) & ~15;
    rawMem = (char*)((cDynamicMemMan*)ms)->dlmalloc(nb + alignment + 16);
    if (rawMem == 0)
        return 0;
    memChunk = (malloc_chunk*)(rawMem - 8);
    // PORT: chunk header reads go through (int)m - 8 (pointer in int) to match gcc 2.95 offset folding
    if ((unsigned int)(rawMem + offset) % alignment != 0) {
        brk = (char*)(((unsigned int)(rawMem + offset + alignment - 1) & -(int)alignment) - offset - 8);
        if ((unsigned int)(brk - (char*)memChunk) < 16)
            brk += alignment;
        newp = (malloc_chunk*)brk;
        leadsize = brk - (char*)memChunk;
        newsize = (((malloc_chunk*)((int)rawMem - 8))->size & ~3) - leadsize;
        if (((malloc_chunk*)((int)rawMem - 8))->size & 2) {
            newp->prev_size = ((malloc_chunk*)((int)rawMem - 8))->prev_size + leadsize;
            newp->size = newsize | 2;
            return (char*)&newp->fd;
        }
        newp->size = newsize | 1;
        ((malloc_chunk*)((char*)newp + newsize))->size |= 1;
        ((malloc_chunk*)((int)rawMem - 8))->size = (((malloc_chunk*)((int)rawMem - 8))->size & 1) | leadsize;
        ((cDynamicMemMan*)ms)->dlfree(&memChunk->fd);
        memChunk = newp;
    }
    if (!(memChunk->size & 2)) {
        size = memChunk->size & ~3;
        if (size > nb + 16) {
            remainder_size = size - nb;
            remainder = (malloc_chunk*)((char*)memChunk + nb);
            remainder->size = remainder_size | 1;
            memChunk->size = (memChunk->size & 1) | nb;
            ((cDynamicMemMan*)ms)->dlfree(&remainder->fd);
        }
    }
    return (char*)&memChunk->fd;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlcalloc__14cDynamicMemManUiUi);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Allocates @p n * @p elem_size bytes with cDynamicMemMan::dlmalloc and zeroes them (dlmalloc 2.7's calloc).
 *
 * Small chunks are cleared word by word, larger ones with MEM_fill. The product is not checked for overflow.
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param n  the number of elements
 * @param elem_size  the size of one element
 * @return the zeroed memory, or null
 */
// dlmalloc 2.7 cALLOc()
void* cDynamicMemMan::dlcalloc(unsigned int n, unsigned int elem_size)
{
    // ORIGINAL-PTR: dlmalloc 2.7's mem2chunk: the chunk header sits 8 bytes before the user memory and its size
    // word 4 bytes before it (a byte heap)
    unsigned int bytes = n * elem_size;
    void* mem = dlmalloc(bytes);
    if (mem != 0) {
        unsigned int csz = *(unsigned int*)((char*)mem - 4);
        if (!(csz & 2)) {
            unsigned int clearsize = (csz & ~3U) - 4;
            unsigned int nclears = clearsize >> 2;
            unsigned int* words = (unsigned int*)mem;
            if (nclears > 9) {
                MEM_fill(words, 0, clearsize);
            } else {
                words[0] = 0;
                words[1] = 0;
                words[2] = 0;
                if (nclears > 4) {
                    words[3] = 0;
                    words[4] = 0;
                    if (nclears > 6) {
                        words[5] = 0;
                        words[6] = 0;
                        if (nclears > 8) {
                            words[7] = 0;
                            words[8] = 0;
                        }
                    }
                }
            }
        } else {
            MEM_fill(mem, 0, (csz & ~3U) - 8);
        }
    }
    return mem;
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", dlcfree__14cDynamicMemManPv);
#ifdef SKIP_ASM
/**
 * Frees an allocation through cDynamicMemMan::dlfree.
 *
 * @param mem  the allocation
 */
void cDynamicMemMan::dlcfree(void* mem)
{
    dlfree(mem);
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", dlindependent_calloc__14cDynamicMemManUiUiPPv);
#ifdef SKIP_ASM
extern "C" void* iALLOc__14cDynamicMemManUiPUiiPPv(cDynamicMemMan* ms, unsigned int n, unsigned int* sizes, int opts, void** chunks);

/**
 * Allocates @p n zeroed elements of @p elem_size bytes as separate chunks in one block (cDynamicMemMan::iALLOc with options 3).
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param n  the number of elements
 * @param elem_size  the size of each element
 * @param chunks  receives the element pointers, or null to allocate the array too
 * @return the pointer array, or null
 */
// dlmalloc 2.7 independent_calloc()
void* cDynamicMemMan::dlindependent_calloc(unsigned int n, unsigned int elem_size, void** chunks)
{
    unsigned int sz = elem_size;
    return iALLOc(n, &sz, 3, chunks);
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", dlindependent_comalloc__14cDynamicMemManUiPUiPPv);
#ifdef SKIP_ASM
/**
 * Allocates @p n chunks of the sizes in @p sizes in one block (cDynamicMemMan::iALLOc with options 0).
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param n  the number of chunks
 * @param sizes  the size of each chunk
 * @param chunks  receives the chunk pointers, or null to allocate the array too
 * @return the pointer array, or null
 */
// dlmalloc 2.7 independent_comalloc()
void* cDynamicMemMan::dlindependent_comalloc(unsigned int n, unsigned int* sizes, void** chunks)
{
    return iALLOc(n, sizes, 0, chunks);
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", iALLOc__14cDynamicMemManUiPUiiPPv);
#ifdef SKIP_ASM
/**
 * Allocates @p n chunks from one block and returns an array of pointers to them (the worker behind dlmalloc 2.7's
 * independent_calloc and independent_comalloc).
 *
 * Bit 0 of @p opts means all elements have the size *@p sizes, bit 1 zeroes the contents. Without @p chunks the pointer
 * array is carved from the same block. The mmap count limit (+0x354) is set to 0 around the cDynamicMemMan::dlmalloc call. @p n of
 * 0 returns @p chunks, or cDynamicMemMan::dlmalloc(0) when that is null.
 *
 * @param n  the number of chunks
 * @param sizes  the chunk sizes (one size when bit 0 of @p opts is set)
 * @param opts  bit 0: same size for all; bit 1: zero the memory
 * @param chunks  receives the chunk pointers, or null
 * @return the pointer array, or null
 */
void* cDynamicMemMan::iALLOc(unsigned int n, unsigned int* sizes, int opts, void** chunks)
{
    // ORIGINAL-PTR: dlmalloc 2.7 addresses chunks by byte offsets in its heap (chunk_at_offset, mem2chunk /
    // chunk2mem, bin_at's fake chunk 8 bytes before each bins[] pair): a byte heap
    malloc_state* av = *(malloc_state**)this;
    unsigned int element_size;
    unsigned int contents_size;
    unsigned int array_size;
    void* mem;
    malloc_chunk* chunk;
    unsigned int remainder_size;
    void** marray;
    malloc_chunk* array_chunk;
    int mmx;
    unsigned int size;
    unsigned int i;

    if (av->max_fast == 0)
        malloc_consolidate(av);

    if (chunks != 0) {
        if (n == 0)
            return chunks;
        marray = chunks;
        array_size = 0;
    } else {
        if (n == 0)
            return dlmalloc(0);
        marray = 0;
        array_size = (n * sizeof(void*) + 4 + 15 < 16) ? 16 : (n * sizeof(void*) + 4 + 15) & ~15;
    }

    if (opts & 1) {
        element_size = (*sizes + 4 + 15 < 16) ? 16 : (*sizes + 4 + 15) & ~15;
        contents_size = n * element_size;
    } else {
        element_size = 0;
        contents_size = 0;
        for (i = 0; i != n; ++i)
            contents_size += (sizes[i] + 4 + 15 < 16) ? 16 : (sizes[i] + 4 + 15) & ~15;
    }

    size = contents_size + array_size - 15;

    mmx = av->n_mmaps_max;
    av->n_mmaps_max = 0;
    mem = dlmalloc(size);
    av->n_mmaps_max = mmx;
    if (mem == 0)
        return 0;

    chunk = (malloc_chunk*)((char*)mem - 8);
    remainder_size = *(unsigned int*)((char*)mem - 4) & ~3;

    if (opts & 2)
        MEM_fill(mem, 0, remainder_size - 4 - array_size);

    if (marray == 0) {
        array_chunk = (malloc_chunk*)((char*)chunk + contents_size);
        marray = (void**)(&array_chunk->fd);
        array_chunk->size = (remainder_size - contents_size) | 1;
        remainder_size = contents_size;
    }

    for (i = 0; ; ++i) {
        marray[i] = (char*)&chunk->fd;
        if (i != n - 1) {
            if (element_size != 0)
                size = element_size;
            else
                size = (sizes[i] + 4 + 15 < 16) ? 16 : (sizes[i] + 4 + 15) & ~15;
            remainder_size -= size;
            chunk->size = size | 1;
            chunk = (malloc_chunk*)((char*)chunk + size);
        } else {
            chunk->size = remainder_size | 1;
            break;
        }
    }
    return marray;
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", cDynamicMemMan_dlvalloc);
#ifdef SKIP_ASM
/**
 * Allocates @p bytes aligned to the page size (+0x35C of the malloc state) with cDynamicMemMan_dlmemalign.
 *
 * Sets the state up first (cDynamicMemMan::malloc_consolidate) when its fastbin limit is still 0.
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param bytes  the size requested
 * @return the memory, or null
 */
extern "C" void* cDynamicMemMan_dlvalloc(void** ms, unsigned int bytes)
{
    malloc_state* av = *(malloc_state**)ms;
    if (av->max_fast == 0) {
        ((cDynamicMemMan*)ms)->malloc_consolidate((malloc_state*)av);
    }
    return cDynamicMemMan_dlmemalign(ms, av->pagesize, bytes);
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", cDynamicMemMan_dlpvalloc);
#ifdef SKIP_ASM
/**
 * Allocates @p bytes rounded up to whole pages, page-aligned, with cDynamicMemMan_dlmemalign.
 *
 * Sets the state up first (cDynamicMemMan::malloc_consolidate) when its fastbin limit is still 0. The page size is +0x35C of the malloc
 * state.
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param bytes  the size requested
 * @return the memory, or null
 */
extern "C" void* cDynamicMemMan_dlpvalloc(void** ms, unsigned int bytes)
{
    malloc_state* av = *(malloc_state**)ms;
    if (av->max_fast == 0) {
        ((cDynamicMemMan*)ms)->malloc_consolidate((malloc_state*)av);
    }
    unsigned int pagesize = av->pagesize;
    return cDynamicMemMan_dlmemalign(ms, pagesize, (bytes + pagesize - 1) & ~(pagesize - 1));
}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", cDynamicMemMan_dlmalloc_trim);
#ifdef SKIP_ASM
/**
 * Consolidates the fast bins (cDynamicMemMan::malloc_consolidate) and returns unused top memory beyond @p topPad to the core
 * (cDynamicMemMan::sYSTRIm).
 *
 * @param ms  the heap manager; its first word points to the malloc state
 * @param topPad  bytes to keep above what is in use
 * @return 1 when memory was released, else 0
 */
// dlmalloc 2.7 malloc_trim(): consolidate fastbins, then sYSTRIm.
extern "C" int cDynamicMemMan_dlmalloc_trim(void** ms, unsigned int topPad)
{
    void* av = *ms;
    ((cDynamicMemMan*)ms)->malloc_consolidate((malloc_state*)av);
    return ((cDynamicMemMan*)ms)->sYSTRIm(topPad, (malloc_state*)av);
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlmalloc_usable_size__14cDynamicMemManPv);
#ifdef SKIP_ASM
/**
 * Returns how many bytes of an allocation can be used: its chunk size minus the header overhead.
 *
 * 0 for null or for a chunk whose next chunk does not mark it in use.
 *
 * @param mem  the allocation
 * @return the usable size, or 0
 */
unsigned int cDynamicMemMan::dlmalloc_usable_size(void* mem)
{
    // ORIGINAL-PTR: dlmalloc 2.7's mem2chunk: the chunk header sits 8 bytes before the user memory and its size
    // word 4 bytes before it (a byte heap)
    if (mem != 0) {
        unsigned int size = *(unsigned int*)((char*)mem - 4);
        char* chunk = (char*)mem - 8;
        if (size & 2) {
            return (size & ~3U) - 8;
        } else if (*(unsigned int*)(chunk + (size & ~1U) + 4) & 1) {
            return (size & ~3U) - 4;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", dlmallinfo__14cDynamicMemMan);
#ifdef SKIP_ASM
/**
 * Returns heap statistics: free and used totals, block counts and the top size (dlmalloc 2.7's mallinfo).
 *
 * Counts the fast bins and walks every regular bin; unlike dlmalloc it stops a bin walk early when the links loop back
 * on themselves. A state with no top yet is set up first (cDynamicMemMan::malloc_consolidate). The structure is returned by value.
 *
 * @return the statistics
 */
mallinfo cDynamicMemMan::dlmallinfo()
{
    // ORIGINAL-PTR: dlmalloc 2.7's bin_at: each bin is a fake chunk 8 bytes before its bins[] pair, so its fd / bk
    // land on the pair; the bins are walked in 8-byte steps (a byte heap)
    malloc_state* av = *(malloc_state**)this;
    mallinfo mi;
    int i;
    malloc_chunk* binHead;
    malloc_chunk* chunk;
    unsigned int avail;
    unsigned int fastavail;
    int nblocks;
    int nfastblocks;

    if (av->top == 0) {
        malloc_consolidate((malloc_state*)av);
    }

    avail = av->top->size & ~3U;
    nblocks = 1;

    nfastblocks = 0;
    fastavail = 0;

    for (i = 0; (unsigned int)i < 11U; ++i) {
        for (chunk = av->fastbins[i]; chunk != 0; chunk = chunk->fd) {
            ++nfastblocks;
            fastavail += chunk->size & ~3U;
        }
    }

    avail += fastavail;

    for (i = 1; i < 96; ++i) {
        malloc_chunk** bp = &((malloc_chunk**)&av->bins[0])[i << 1];
        binHead = (malloc_chunk*)((char*)bp - 8);
        for (chunk = bp[1]; chunk != binHead; chunk = chunk->bk) {
            ++nblocks;
            avail += chunk->size & ~3U;
            if (chunk == chunk->bk->bk) break;
            if (chunk == chunk->bk && chunk != binHead) break;
        }
    }

    mi.smblks = nfastblocks;
    mi.ordblks = nblocks;
    mi.fordblks = avail;
    mi.uordblks = av->sbrked_mem - avail;
    mi.arena = av->sbrked_mem;
    mi.hblks = av->n_mmaps;
    mi.hblkhd = av->mmapped_mem;
    mi.fsmblks = fastavail;
    mi.keepcost = av->top->size & ~3U;
    mi.usmblks = av->max_total_mem;
    return mi;
}
#endif

//100%
INCLUDE_ASM("bx/dlmalloc", func_0031FE28);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body).
 *
 * Sits between cDynamicMemMan::dlmallinfo and cDynamicMemMan::dlmallopt, where dlmalloc 2.7 defines its statistics printer. Nothing calls it.
 */
extern "C" void func_0031FE28(void) {

}
#endif
//100%
INCLUDE_ASM("bx/dlmalloc", dlmallopt__14cDynamicMemManiUi);
#ifdef SKIP_ASM
/**
 * Sets a heap parameter and returns whether the value was accepted (dlmalloc 2.7's mallopt).
 *
 * Consolidates the fast bins first (malloc_consolidate). @p kind M_MXFAST sets the fastbin limit (+0x0)
 * for values up to 80; M_TRIM_THRESHOLD the trim threshold (+0x344), M_TOP_PAD the top pad (+0x348),
 * M_MMAP_THRESHOLD the mmap threshold (+0x34C), and M_MMAP_MAX the mmap count (+0x354), which only accepts 0.
 *
 * @param kind  the parameter (eMallocOption)
 * @param val  the new value
 * @return true when accepted
 */
bool cDynamicMemMan::dlmallopt(int kind, unsigned int val) {
    malloc_state* ms = MallocState;
    malloc_consolidate(ms);
    switch (kind) {
    case M_MXFAST:
        if (val < 81U) {
            int low = (*(int*)ms) & 3;
            int res;
            if (val != 0) {
                unsigned int rounded = val + 19;
                if (rounded >= 0x10U) {
                    res = (rounded & 0xFFFFFFF0) | low;
                } else {
                    res = low | 0x10;
                }
            } else {
                res = low | 8;
            }
            *(int*)ms = res;
            return true;
        }
        return false;
    case M_TRIM_THRESHOLD:
        ms->trim_threshold = val;
        return true;
    case M_TOP_PAD:
        ms->top_pad = val;
        return true;
    case M_MMAP_THRESHOLD:
        ms->mmap_threshold = val;
        return true;
    case M_MMAP_MAX:
        if (val == 0) {
            ms->n_mmaps_max = 0;
            return true;
        }
        return false;
    default:
        return false;
    }
}
#endif
