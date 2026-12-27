#ifndef MEM_MEMSTD_H
#define MEM_MEMSTD_H

// EA's standard heap. A memory class (MEMCLASS) is one region of memory, cut into blocks from end to end: each has a
// header (MEMBLOCK) right before its data. The free ones are also on the class's list, sorted by address. The game's
// own allocator (bx/memman) replaced it: the functions whose names start with an underscore use the heap, and those
// without go to operator new and cMemMan. The evidence: docs/classes/memstd.md.

#include "layout.h"
#include "ealib/stream.h"   // MUTEX

#pragma interface

// MEMBLOCK::signature: two letters, B and a kind.
enum {
    kMemSigSentinel = 0x4253,       // "BS": an end of a region, or the head of the free list
    kMemSigFree = 0x4246,           // "BF"
    kMemSigUnlinked = 0x424F,       // "BO": was free, now part of another block
    kMemSigAlloc = 0x424D           // "BM"
};

// MEMBLOCK::type: the class's number and what to do. A caller of the allocators passes the first four.
enum {
    kMemClassMask = 0x3F,
    kMemFromTop = 0x100,            // look for room from the highest address down
    kMemLargest = 0x200,            // use the largest free block, not the first that will do
    kMemClassAlign = 0x400,         // align as the class says for its blocks (MEMCLASS::align)
    kMemComment = 0x800,            // a comment word is kept after the data
    kMemNamed = 0x1000,
    kMemEndMarked = 0x2000,         // kMemEndMarker follows the data
    kMemFree = 0x4000,
    kMemSentinel = 0x8000
};

enum { kMemEndMarker = 0x42454E44 };        // "BEND"
enum { kMemResizeMax = -1 };                // _MEM_resize: as large as the block after it allows

struct MEMBLOCK {
    unsigned short signature;       // 0x0
    unsigned short type;            // 0x2
    int size;                       // 0x4  of the data; of the whole block when it is free
    MEMBLOCK* next;                 // 0x8
    MEMBLOCK* prev;                 // 0xC

    char* data() { return (char*)(this + 1); }
};

CHECK_OFFSET(MEMBLOCK, signature, 0x0);
CHECK_OFFSET(MEMBLOCK, type, 0x2);
CHECK_OFFSET(MEMBLOCK, size, 0x4);
CHECK_OFFSET(MEMBLOCK, next, 0x8);
CHECK_OFFSET(MEMBLOCK, prev, 0xC);
CHECK_SIZE(MEMBLOCK, 0x10);

struct FREEBLOCK : MEMBLOCK {
    FREEBLOCK* nextfree;            // 0x10
    FREEBLOCK* prevfree;            // 0x14
};

CHECK_OFFSET(FREEBLOCK, signature, 0x00);
CHECK_OFFSET(FREEBLOCK, type, 0x02);
CHECK_OFFSET(FREEBLOCK, size, 0x04);
CHECK_OFFSET(FREEBLOCK, next, 0x08);
CHECK_OFFSET(FREEBLOCK, prev, 0x0C);
CHECK_OFFSET(FREEBLOCK, nextfree, 0x10);
CHECK_OFFSET(FREEBLOCK, prevfree, 0x14);
CHECK_SIZE(FREEBLOCK, 0x18);

// It is the data of its region's first block.
struct MEMCLASS {
    char name[8];                   // 0x00
    MEMBLOCK* bottomblock;          // 0x08
    MEMBLOCK* topblock;             // 0x0C
    FREEBLOCK freehead;             // 0x10  the free list's head and end: a size no search passes
    int defaultalign;               // 0x28  blocks start and end on this
    int align;                      // 0x2C
    int infosize;                   // 0x30  bytes kept after each block's data
    int flags;                      // 0x34
    int hasmutex;                   // 0x38
    MUTEX mutex;                    // 0x3C
    void* freeadr;                  // 0x4C

    static MEMCLASS* get(int memtype);
    static int remove(int id);
    static void* purge(int id);
    static int getfree();                               // a number no class has
    static int link(int id, char* mem, int size);       // adds memory to a class
};

CHECK_OFFSET(MEMCLASS, name, 0x00);
CHECK_OFFSET(MEMCLASS, bottomblock, 0x08);
CHECK_OFFSET(MEMCLASS, topblock, 0x0C);
CHECK_OFFSET(MEMCLASS, freehead, 0x10);
CHECK_OFFSET(MEMCLASS, defaultalign, 0x28);
CHECK_OFFSET(MEMCLASS, align, 0x2C);
CHECK_OFFSET(MEMCLASS, infosize, 0x30);
CHECK_OFFSET(MEMCLASS, flags, 0x34);
CHECK_OFFSET(MEMCLASS, hasmutex, 0x38);
CHECK_OFFSET(MEMCLASS, mutex, 0x3C);
CHECK_OFFSET(MEMCLASS, freeadr, 0x4C);
CHECK_SIZE(MEMCLASS, 0x50);

extern MEMCLASS* memclass[64];

inline MEMCLASS* MEMCLASS::get(int memtype) { return memclass[memtype & kMemClassMask]; }

extern "C" int checksentinel(MEMBLOCK* block);
extern "C" int MEM_crc16(void* p, int size, int seed);

// The first free block of at least size bytes with its header, 0 when there is none.
extern "C" inline FREEBLOCK* FREE_find(MEMCLASS* cls, int size, int fromTop)
{
    FREEBLOCK* block = &cls->freehead;
    if (fromTop == 0) {
        do {
            block = block->nextfree;
        } while (block->size < size);
    } else {
        do {
            block = block->prevfree;
        } while (block->size < size);
    }
    return block->signature != kMemSigSentinel ? block : 0;
}

// The largest free block, 0 when none has room for size bytes.
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" inline FREEBLOCK* FREE_findlargest(MEMCLASS* cls, int size, int fromTop)
{
    int largest = size - 1;
    if (largest < 0) largest = 0;
    FREEBLOCK* best = 0;
    FREEBLOCK* block = &cls->freehead;
    if (fromTop == 0) {
        block = cls->freehead.nextfree;
        for (;;) {
            if (largest < block->size - (int)sizeof(MEMBLOCK)) {
                if (block->signature == kMemSigSentinel) break;
                best = block;
                largest = best->size - sizeof(MEMBLOCK);
            }
            block = block->nextfree;
        }
    } else {
        block = cls->freehead.prevfree;
        for (;;) {
            if (largest < block->size - (int)sizeof(MEMBLOCK)) {
                if (block->signature == kMemSigSentinel) break;
                best = block;
                largest = best->size - sizeof(MEMBLOCK);
            }
            block = block->prevfree;
        }
    }
    return best;
}

extern "C" inline int FREE_gettotalfree(MEMCLASS* cls, int fromTop)
{
    int total = 0;
    FREEBLOCK* block;
    if (fromTop == 0) {
        for (block = cls->freehead.nextfree; block->signature != kMemSigSentinel; block = block->nextfree) {
            total += block->size - sizeof(MEMBLOCK);
        }
    } else {
        for (block = cls->freehead.prevfree; block->signature != kMemSigSentinel; block = block->prevfree) {
            total += block->size - sizeof(MEMBLOCK);
        }
    }
    return total;
}

// Puts a block on the free list, looking for its place from the nearer end.
extern "C" inline void FREE_add(MEMCLASS* cls, FREEBLOCK* block)
{
    FREEBLOCK* next = &cls->freehead;
    FREEBLOCK* prev = next;
    int size = (char*)block->next - (char*)block;
    if ((char*)cls->freehead.nextfree + ((char*)cls->freehead.prevfree - (char*)cls->freehead.nextfree) / 2
        < (char*)block) {
        do {
            prev = prev->prevfree;
        } while (block < prev);
        next = prev->nextfree;
    } else {
        do {
            next = next->nextfree;
        } while (next < block);
        prev = next->prevfree;
    }
    block->size = size;
    block->nextfree = next;
    block->prevfree = prev;
    prev->nextfree = block;
    next->prevfree = block;
    block->signature = kMemSigFree;
    block->type |= kMemFree;
}

extern "C" inline void FREE_remove(FREEBLOCK* block)
{
    FREEBLOCK* prev = block->prevfree;
    FREEBLOCK* next = block->nextfree;
    prev->nextfree = next;
    next->prevfree = prev;
    block->signature = kMemSigUnlinked;
    block->type &= ~kMemFree;
}

#endif /* MEM_MEMSTD_H */
