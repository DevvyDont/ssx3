#include "common.h"
#include "eevarargs.h"
#include "libc.h"
#ifdef SKIP_ASM
#pragma implementation "memstd.h"
#endif
#include "mem/memstd.h"
#include "mem/memfill.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "ealib/printstr.h"
#include "ealib/threads.h"
#include "input/inputmap.h"

//100%
INCLUDE_ASM("mem/memstd", MEM_initblock);
#ifdef SKIP_ASM
// Writes a block's header and returns the block's size with it. The name and the class's infosize are not kept.
extern "C" int MEM_initblock(MEMBLOCK* block, const char* name, int size, int infosize, int memtype, MEMBLOCK* prev,
                             MEMBLOCK* next)
{
    block->signature = kMemSigAlloc;
    block->type = memtype;
    block->size = size;
    block->next = next;
    block->prev = prev;
    return size + sizeof(MEMBLOCK);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", clearMemClassBuffer);
#ifdef SKIP_ASM
extern "C" void clearMemClassBuffer()
{
    MEM_fill(memclass, 0, 64 * 4);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEMCLASS_create);
#ifdef SKIP_ASM
// Lays a region out: a sentinel block with the class in it, one free block and a sentinel at the end. Returns the free
// block's size.
extern "C" int MEMCLASS_create(int id, const char* name, char* mem, int size, int defaultalign, int align, int infosize,
                               int endmarked, int named, int lock)
{
    char blockName[0x100];
    int flags = id;
    if (endmarked) flags |= kMemEndMarked;
    if (named) flags |= kMemNamed;

    // The free block's data is aligned as asked.
    char* data = mem;
    data += infosize + sizeof(MEMBLOCK) + sizeof(MEMCLASS);
    data += align + 2 * sizeof(FREEBLOCK) - 1;
    data = (char*)((int)data & -align);
    char* end = mem + size;
    end -= infosize + 2 * sizeof(FREEBLOCK);

    sprintf(blockName, "%s LOW", name);
    FREEBLOCK* block = (FREEBLOCK*)(data - sizeof(MEMBLOCK));
    MEMBLOCK* bottom = (MEMBLOCK*)mem;
    MEMCLASS* cls = (MEMCLASS*)bottom->data();
    MEM_initblock(bottom, blockName, sizeof(MEMCLASS), infosize, flags | kMemSentinel, 0, block);
    MEM_initblock(block, 0, end - (char*)block - sizeof(MEMBLOCK), infosize, flags, bottom, (MEMBLOCK*)end);
    sprintf(blockName, "%s HIGH", name);
    MEM_initblock((MEMBLOCK*)end, blockName, 0, infosize, flags | kMemSentinel | kMemFromTop, block, 0);

    memclass[id & kMemClassMask] = cls;
    MEM_fill(cls, 0, sizeof(MEMCLASS));
    strcpy(cls->name, name);
    cls->topblock = (MEMBLOCK*)end;
    cls->bottomblock = bottom;
    cls->bottomblock->signature = kMemSigSentinel;
    cls->topblock->signature = kMemSigSentinel;
    cls->freehead.signature = kMemSigSentinel;
    cls->freehead.size = 0x7FFFFFFF;
    cls->defaultalign = defaultalign;
    cls->align = align;
    cls->infosize = infosize;
    cls->flags = flags;
    cls->freehead.nextfree = &cls->freehead;
    cls->freehead.prevfree = &cls->freehead;
    cls->hasmutex = 0;
    FREE_add(cls, block);
    if (lock) {
        MUTEX_create(&cls->mutex);
        cls->hasmutex = 1;
    }
    return block->size;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", remove__8MEMCLASSi);
#ifdef SKIP_ASM
// Forgets a class; its blocks are not freed. Returns 1 if there was one.
int MEMCLASS::remove(int id)
{
    MEMCLASS** slot = &memclass[id & kMemClassMask];
    MEMCLASS* cls = *slot;
    int removed = 0;
    if (cls != 0) {
        if (cls->hasmutex) MUTEX_destroy(&cls->mutex);
        MEM_fill(cls, 0, sizeof(MEMCLASS));
        *slot = 0;
        removed = 1;
    }
    return removed;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", purge__8MEMCLASSi);
#ifdef SKIP_ASM
// Frees all of a class's blocks. Likely bug: it reads a block's next after it freed the block.
void* MEMCLASS::purge(int id)
{
    MEMCLASS* cls = get(id);
    void* freed = (void*)1;
    for (MEMBLOCK* block = cls->bottomblock; block != 0 && freed != 0; block = block->next) {
        if (!(block->type & (kMemFree | kMemSentinel))) freed = MEM_free(block->data());
    }
    return freed;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", getfree__8MEMCLASS);
#ifdef SKIP_ASM
int MEMCLASS::getfree()
{
    int id = 2;
    while (id < 64 && memclass[id] != 0) id++;
    return id;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_largestunused);
#ifdef SKIP_ASM
extern "C" int MEM_largestunused(int memtype)
{
    if (memtype == 0) memtype = MEM_defaultClass;
    FREEBLOCK* block = FREE_findlargest(MEMCLASS::get(memtype), 0, 0);
    return block != 0 ? block->size : 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_totalunused);
#ifdef SKIP_ASM
extern "C" int MEM_totalunused(int memtype)
{
    if (memtype == 0) memtype = MEM_defaultClass;
    return FREE_gettotalfree(MEMCLASS::get(memtype), 0);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_findcontaining);
#ifdef SKIP_ASM
// The data of the block in use that an address is in, 0 when it is in none.
extern "C" void* MEM_findcontaining(const void* memadr)
{
    for (int id = 0; id < 64; id++) {
        MEMCLASS* cls = MEMCLASS::get(id);
        if (cls != 0) {
            MEMBLOCK* block = cls->bottomblock;
            char* data;
            while (1) {
                block = block->next;
                if (block == 0) break;
                data = block->data();
                if (memadr >= data && memadr < data + block->size) break;
            }
            if (block != 0 && !(block->type & (kMemFree | kMemSentinel))) return data;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_find);
#ifdef SKIP_ASM
// The data of the block with a name. No block has one here (MEM_name), so it finds nothing.
extern "C" void* MEM_find(const char* name)
{
    for (int id = 0; id < 64; id++) {
        MEMCLASS* cls = MEMCLASS::get(id);
        if (cls != 0) {
            MEMBLOCK* block = cls->bottomblock;
            char* data = block->data();
            do {
                const char* blockName = MEM_name(data);
                if (blockName != 0 && strcasecmp(blockName, name) == 0) return data;
                block = block->next;
                data = block->data();
            } while (block != 0);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_initsize);
#ifdef SKIP_ASM
extern "C" int MEM_initsize()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_init);
#ifdef SKIP_ASM
extern "C" int MEM_init()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_restore);
#ifdef SKIP_ASM
extern "C" void MEM_restore()
{
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_initadr);
#ifdef SKIP_ASM
extern "C" int MEM_initadr(char* mem, int size)
{
    return MEMCLASS_create(0, "RAM", mem, size, 0x40, 0x80, 0, 0, 0, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", link__8MEMCLASSiPci);
#ifdef SKIP_ASM
// The class's last sentinel now leads to the new memory, which gets a free block between two sentinels of its own.
int MEMCLASS::link(int id, char* mem, int size)
{
    MEMCLASS* cls = get(id);
    char blockName[0x100];
    int infosize = cls->infosize;
    int align = cls->align;
    char* end = mem + size;
    char* data = mem;
    data += infosize + sizeof(MEMBLOCK);
    data += align + 2 * sizeof(FREEBLOCK) - 1;
    data = (char*)((int)data & -align);
    end -= infosize + 2 * sizeof(FREEBLOCK);
    int flags = cls->flags;
    FREEBLOCK* block = (FREEBLOCK*)(data - sizeof(MEMBLOCK));
    MEMBLOCK* last = cls->topblock;
    sprintf(blockName, "%s LINK", cls->name);
    MEM_initblock(last, blockName, 0, infosize, flags | kMemSentinel, last->prev, (MEMBLOCK*)mem);
    MEM_initblock((MEMBLOCK*)mem, blockName, 0, infosize, flags | kMemSentinel, last, block);
    MEM_initblock(block, 0, end - (char*)block - sizeof(MEMBLOCK), infosize, flags, (MEMBLOCK*)mem, (MEMBLOCK*)end);
    sprintf(blockName, "%s HIGH", cls->name);
    MEM_initblock((MEMBLOCK*)end, blockName, 0, infosize, flags | kMemSentinel | kMemFromTop, block, 0);
    cls->topblock = (MEMBLOCK*)end;
    FREE_add(cls, block);
    return 1;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", DEBUG_trace);
#ifdef SKIP_ASM
extern "C" void DEBUG_trace(const char* fmt, ...)
{
    char text[0x200];
    va_list args;
    va_start(args, fmt);
    vsprintf(text, fmt, args);
    va_end(args);
    PRINT_string(2, text);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_printclass__Fi);
#ifdef SKIP_ASM
void MEM_printclass(int memtype)
{
    MEM_printclassf(memtype, "%-12s %-24.24s %08lx %11lu %11lu %04x %04x %3s %s", DEBUG_trace);
}
#endif

//99.25%
INCLUDE_ASM("mem/memstd", MEM_print__Fv);
#ifdef SKIP_ASM
void MEM_print()
{
    MEM_printclass(MEM_defaultClass);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_printclassf);
#ifdef SKIP_ASM
// A table of a class's blocks: a row for each, in the format given.
extern "C" void MEM_printclassf(int memtype, const char* fmt, void (*print)(const char*, ...))
{
    enum { kCrcSeed = 0xFBEA };
    int totalFree = 0;
    int crc = 0;
    print("Type         Name                      Address        Size      Actual Type  CRC Sentinel\n");
    print("--------------------------------------------------------------------------------------\n");
    MEMCLASS* cls = MEMCLASS::get(memtype);
    if (cls == 0) {
        print("Not initialized\n");
        return;
    }
    for (MEMBLOCK* block = cls->bottomblock; block != 0; block = block->next) {
        char* data = block->data();
        const char* name = MEM_name(data);
        if (name == 0) name = "";
        const char* comment = (const char*)MEM_comment(data);
        if (comment == 0) comment = "";
        if (block->type & kMemFree) {
            int size = block->size;
            if (size > (int)sizeof(MEMBLOCK) && !(block->type & kMemSentinel)) {
                crc = MEM_crc16((FREEBLOCK*)block + 1, size - sizeof(FREEBLOCK), kCrcSeed);
            }
            totalFree += size;
            int valid = checksentinel(block);
            print(fmt, "FREE", "   SPACE ", data, size, (char*)block->next - (char*)block, block->type, crc,
                  MEM_blockStateNameTable[valid], "");
        } else {
            int size = block->size;
            crc = 0;
            if (size != 0 && !(block->type & kMemSentinel)) crc = MEM_crc16(data, size, kCrcSeed);
            int valid = checksentinel(block);
            print(fmt, "unknown", name, data, block->size, (char*)block->next - (char*)block, block->type, crc,
                  MEM_blockStateNameTable[valid], comment);
        }
        print("\n");
    }
    print("\nTOTAL FREE MEMORY: %ld ($%08lx)\n", totalFree, totalFree);
    print("--------------------------------------------------------------------------------------\n");
}
#endif

//100%
INCLUDE_ASM("mem/memstd", checkfree);
#ifdef SKIP_ASM
extern "C" int MEMSYS_validaddress(void* p, int size, int flags);

// MEM_errorCode after a check that failed (names ours).
enum { kMemError_Link = 1, kMemError_Sentinel = 2, kMemError_EndMarker = 3, kMemError_Signature = 4 };

// Whether a link of the free list leads to a block that may be on it.
extern "C" int checkfree(FREEBLOCK* block)
{
    int valid = 0;
    if (MEMSYS_validaddress(block, sizeof(FREEBLOCK), 0)) {
        unsigned short signature = block->signature;
        if (signature == kMemSigFree || signature == kMemSigSentinel) {
            valid = 1;
        } else {
            MEM_errorCode = kMemError_Link;
        }
    } else {
        MEM_errorCode = kMemError_Link;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", checksentinel);
#ifdef SKIP_ASM
static inline unsigned int readBigEndian(const unsigned char* p)
{
    return (p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

// Whether a block's header is whole, and what follows its data where that is marked.
extern "C" int checksentinel(MEMBLOCK* block)
{
    int valid = 0;
    unsigned short signature = block->signature;
    if (signature == kMemSigSentinel) {
        if (block->type & kMemSentinel) {
            valid = 1;
        } else {
            MEM_errorCode = kMemError_Sentinel;
        }
    } else if (signature == kMemSigFree) {
        if (block->type & kMemFree) {
            FREEBLOCK* freeBlock = (FREEBLOCK*)block;
            valid = checkfree(freeBlock->nextfree);
            if (valid) valid = checkfree(freeBlock->prevfree);
        }
    } else if (signature == kMemSigAlloc) {
        if (!(block->type & kMemEndMarked)
            || readBigEndian((const unsigned char*)(block + 1) + block->size) == kMemEndMarker) {
            valid = 1;
        } else {
            MEM_errorCode = kMemError_EndMarker;
        }
    } else {
        MEM_errorCode = kMemError_Signature;
    }
    return valid;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_validate);
#ifdef SKIP_ASM
extern "C" int MEM_validate()
{
    return 1;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_free);
#ifdef SKIP_ASM
extern "C" void* MEM_free(void* p)
{
    if (p != 0) cMemMan_free(p);
    return (void*)1;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_free);
#ifdef SKIP_ASM
// The header of the block an allocator returned. The subtraction is done on an int: on a pointer the compiler writes
// it another way.
static inline MEMBLOCK* blockOf(void* data) { return (MEMBLOCK*)((int)data - sizeof(MEMBLOCK)); }

// Frees a block, together with the free blocks on either side of it.
extern "C" int _MEM_free(void* mem)
{
    if (mem != 0) {
        MEMCLASS* cls = MEMCLASS::get(blockOf(mem)->type);
        FREEBLOCK* block = (FREEBLOCK*)blockOf(mem);
        if (cls->hasmutex) MUTEX_lock(&cls->mutex);
        MEMBLOCK* prev = blockOf(mem)->prev;
        MEMBLOCK* next = blockOf(mem)->next;
        if (prev->type & kMemFree) {
            FREE_remove((FREEBLOCK*)prev);
            block = (FREEBLOCK*)prev;
            prev = block->prev;
            block->next = next;
            prev->next = block;
            next->prev = block;
        }
        if (next->type & kMemFree) {
            FREE_remove((FREEBLOCK*)next);
            next = next->next;
            block->prev = prev;
            block->next = next;
            next->prev = block;
        }

        // The block before may leave room between its end and this one.
        int size = prev->size + MEM_tailsize(MEM_name(prev->data()), prev->type);
        if (size < 8) size = 8;
        int prevSize = (size + cls->defaultalign + (int)sizeof(MEMBLOCK) - 1) & -cls->defaultalign;
        FREEBLOCK* start = (FREEBLOCK*)((char*)prev + prevSize);
        if (block != start) {
            start->type = block->type;
            block = start;
            block->next = next;
            block->prev = prev;
            prev->next = block;
            next->prev = block;
        }
        FREE_add(cls, block);
        if (cls->hasmutex) MUTEX_unlock(&cls->mutex);
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", blockSize);
#ifdef SKIP_ASM
extern "C" int blockSize(void* block)
{
    MUTEX_lock(cMemMan_m_mutex);
    int size = cMemMan_internalBlockSize(block);
    MUTEX_unlock(cMemMan_m_mutex);
    return size;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_size);
#ifdef SKIP_ASM
extern "C" int _MEM_size(void* mem)
{
    return ((MEMBLOCK*)mem - 1)->size;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_type);
#ifdef SKIP_ASM
extern "C" unsigned short MEM_type(void* mem)
{
    return ((MEMBLOCK*)mem - 1)->type;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_name__FPv);
#ifdef SKIP_ASM
// The blocks' names are not kept.
const char* MEM_name(void* mem)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_comment);
#ifdef SKIP_ASM
struct sUnalignedInt {
    int value;
} __attribute__((packed));

// The word kept 4 bytes after a block's data, for a block that has one.
extern "C" int MEM_comment(void* mem)
{
    int comment = 0;
    if (blockOf(mem)->type & kMemComment) {
        comment = ((sUnalignedInt*)((char*)mem + blockOf(mem)->size + 4))->value;
    }
    return comment;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_setcomment);
#ifdef SKIP_ASM
extern "C" int MEM_setcomment(void* mem, int comment)
{
    int stored = 0;
    if (blockOf(mem)->type & kMemComment) {
        stored = 1;
        ((sUnalignedInt*)((char*)mem + blockOf(mem)->size + 4))->value = comment;
    }
    return stored;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", resizeBlock);
#ifdef SKIP_ASM
extern "C" void* resizeBlock(void* block, int size)
{
    MUTEX_lock(cMemMan_m_mutex);
    void* resized = cMemMan_internalResizeBlock(block, size);
    MUTEX_unlock(cMemMan_m_mutex);
    return resized;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_resize);
#ifdef SKIP_ASM
// Makes a block smaller or larger where it is, into the free block after it if there is one. It gets what there is
// when that is less than asked.
extern "C" void* _MEM_resize(void* mem, int size)
{
    int memtype = blockOf(mem)->type;
    MEMCLASS* cls = MEMCLASS::get(memtype);
    MEMBLOCK* block = blockOf(mem);
    if (cls->hasmutex) MUTEX_lock(&cls->mutex);
    MEMBLOCK* next = blockOf(mem)->next;
    if (next->type & kMemFree) {
        FREE_remove((FREEBLOCK*)next);
        next = next->next;
        blockOf(mem)->next = next;
        next->prev = block;
    }

    int wanted = size;
    if (wanted < 8) {
        if (wanted == kMemResizeMax) {
            wanted = 0x40000000;
        } else if (wanted >= 0) {
            wanted = 8;
        }
    }
    int tailsize = MEM_tailsize(0, memtype);
    int room = (char*)next - (char*)block - sizeof(MEMBLOCK);
    wanted = ((wanted + tailsize + sizeof(MEMBLOCK) + (cls->defaultalign - 1)) & -cls->defaultalign) - sizeof(MEMBLOCK);
    if (room < wanted) {
        wanted = room;
        size = room - tailsize;
    }
    MEM_move((char*)mem + size, (char*)mem + block->size, tailsize);
    block->size = size;
    if (room - wanted > 0x40) {
        FREEBLOCK* rest = (FREEBLOCK*)((char*)mem + (wanted + sizeof(MEMBLOCK)));
        MEM_initblock(rest, 0, 0, 0, 0, block, next);
        FREE_add(cls, rest);
        next->prev = rest;
        block->next = rest;
    }
    if (cls->hasmutex) MUTEX_unlock(&cls->mutex);
    return mem;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_tailsize);
#ifdef SKIP_ASM
extern "C" int MEM_tailsize(const char* name, int memtype)
{
    return MEMCLASS::get(memtype)->infosize;
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_allocaligna);
#ifdef SKIP_ASM
void* MEM_allocaligna(const char* name, int size, int align, int hdrsize, int memtype, int abortflag)
{
    int level = memlog2(align) - 2 < 0 ? 0 : memlog2(align) - 2;
    return operator_new(size, name, memtype | (level << 24) | 0x10000000, hdrsize);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_allocaligna);
#ifdef SKIP_ASM
// Allocates from a class so that the data is aligned hdrsize bytes in. align 0: as the class says. When there is no
// room MEM_outOfMemoryHook may make some and return 1. abortflag is not read.
extern "C" void* _MEM_allocaligna(const char* name, int size, int align, int hdrsize, int memtype, int abortflag)
{
    MEMBLOCK links;                     // those of the free block that is used
    char* mem = 0;
    int retry;
    if (memtype == 0) memtype = MEM_defaultClass;
    MEMCLASS* cls = MEMCLASS::get(memtype);
    if (size < 0) return 0;
    int largest = memtype & kMemLargest;
    int fromTop = memtype & kMemFromTop;
    do {
        retry = 0;
        if (cls->hasmutex) MUTEX_lock(&cls->mutex);
        int defaultMask = cls->defaultalign - 1;
        int mask;
        if (align == 0) {
            mask = defaultMask;
            if (memtype & kMemClassAlign) mask = cls->align - 1;
        } else {
            mask = align - 1;
        }
        int dataSize = size + MEM_tailsize(0, memtype);
        if (dataSize < 8) dataSize = 8;
        int slack = mask + sizeof(MEMBLOCK);
        int needed = dataSize + slack;
        FREEBLOCK* block;
        if (largest) {
            block = FREE_findlargest(cls, needed, fromTop);
        } else {
            block = FREE_find(cls, needed, fromTop);
        }
        if (block != 0) {
            FREEBLOCK* rest = 0;
            int room = block->size;
            FREE_remove(block);
            links.next = block->next;
            links.prev = block->prev;
            if (fromTop) {
                mem = (char*)(((int)block + room - dataSize + hdrsize) & ~mask) - hdrsize;
                rest = block;
            } else {
                mem = (char*)(((int)((char*)block + (mask + sizeof(MEMBLOCK))) + hdrsize) & ~mask) - hdrsize;
            }
            block = (FREEBLOCK*)(mem - sizeof(MEMBLOCK));
            blockOf(mem)->next = links.next;
            blockOf(mem)->prev = links.prev;
            if (defaultMask + 0x30 < room - needed) {
                if (fromTop) {
                    rest->next->prev = block;
                    blockOf(mem)->next = rest->next;
                    blockOf(mem)->prev = rest;
                    MEM_initblock(rest, 0, 0, 0, 0, rest->prev, block);
                    FREE_add(cls, rest);
                } else {
                    rest = (FREEBLOCK*)(((int)mem + dataSize + defaultMask) & ~defaultMask);
                    block->next->prev = rest;
                    block->prev->next = block;
                    MEM_initblock(rest, 0, 0, 0, 0, block, blockOf(mem)->next);
                    FREE_add(cls, rest);
                    block->next = rest;
                }
            } else {
                block->next->prev = block;
                block->prev->next = block;
            }
            MEM_initblock((MEMBLOCK*)(mem - sizeof(MEMBLOCK)), 0, size, cls->infosize, memtype, block->prev,
                          block->next);
        } else if (MEM_outOfMemoryHook != 0) {
            retry = MEM_outOfMemoryHook(0, size, memtype);
        }
        if (cls->hasmutex) MUTEX_unlock(&cls->mutex);
    } while (retry == 1);
    return mem;
}
#endif

// The other allocators. One with a z returns 0 when there is no room; the others ask for an abort.

//100%
INCLUDE_ASM("mem/memstd", MEM_allocalign);
#ifdef SKIP_ASM
void* MEM_allocalign(const char* name, int size, int align, int hdrsize, int memtype)
{
    return MEM_allocaligna(name, size, align, hdrsize, memtype, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_allocalign);
#ifdef SKIP_ASM
extern "C" void* _MEM_allocalign(const char* name, int size, int align, int hdrsize, int memtype)
{
    return _MEM_allocaligna(name, size, align, hdrsize, memtype, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_alloc);
#ifdef SKIP_ASM
extern "C" void* MEM_alloc(const char* name, int size, int memtype)
{
    return MEM_allocaligna(name, size, 0x80, 0, memtype, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_alloc);
#ifdef SKIP_ASM
extern "C" void* _MEM_alloc(const char* name, int size, int memtype)
{
    return _MEM_allocaligna(name, size, 0x80, 0, memtype, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_allocz);
#ifdef SKIP_ASM
extern "C" void* MEM_allocz(const char* name, int size, int memtype)
{
    return MEM_allocaligna(name, size, 0, 0, memtype, 0);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_allocz);
#ifdef SKIP_ASM
extern "C" void* _MEM_allocz(const char* name, int size, int memtype)
{
    return _MEM_allocaligna(name, size, 0, 0, memtype, 0);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_allocsize);
#ifdef SKIP_ASM
extern "C" void* MEM_allocsize(int size)
{
    return MEM_allocaligna(0, size, 0, 0, 0, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_allocsize);
#ifdef SKIP_ASM
extern "C" void* _MEM_allocsize(int size)
{
    return _MEM_allocaligna(0, size, 0, 0, 0, 1);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", MEM_allocsizez);
#ifdef SKIP_ASM
extern "C" void* MEM_allocsizez(int size)
{
    return MEM_allocaligna(0, size, 0, 0, 0, 0);
}
#endif

//100%
INCLUDE_ASM("mem/memstd", _MEM_allocsizez);
#ifdef SKIP_ASM
extern "C" void* _MEM_allocsizez(int size)
{
    return _MEM_allocaligna(0, size, 0, 0, 0, 0);
}
#endif

// The copies of the inline functions in mem/memstd.h.
HEADER_INCLUDE_ASM("mem/memstd", FREE_find);
HEADER_INCLUDE_ASM("mem/memstd", FREE_findlargest);
HEADER_INCLUDE_ASM("mem/memstd", FREE_gettotalfree);
HEADER_INCLUDE_ASM("mem/memstd", FREE_add);
HEADER_INCLUDE_ASM("mem/memstd", FREE_remove);
