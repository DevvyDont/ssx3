#include "common.h"
#include "object/effectmodifier.h"
#include "object/boostnode.h"
#include "object/deadfadenode.h"
#include "intersect/worldsphtree.h"
#include "render/ps2bezierman.h"
#include "ai/rider.h"
#include "ui/uithing.h"
#include "bx/appman.h"
#include "render/bxps2deferman.h"
#include "render/bxps2tex.h"
#include "object/objectnode.h"
#include "object/restorenode.h"
#include "object/particlenode.h"
#include "object/hidenode.h"
#include "object/flexbridgenode.h"
#include "object/debouncenode.h"
#include "object/deadnode.h"
#include "object/counternode.h"
#include "object/conveyornode.h"
#include "object/animdeltanode.h"
#include "object/animframe.h"
#include "object/flagset.h"
#include "object/animteeternode.h"
#include "object/springrailnode.h"
#include "object/floatrailnode.h"
#include "object/animcombonode.h"
#include "object/transformmodifier.h"
#include "object/splinemodifier.h"
#include "object/positionmodifier.h"
#include "object/physicsmodifier.h"
#include "object/parentmodifier.h"
#include "object/multisplinemodifier.h"
#include "object/magnetmodifier.h"
#include "object/floatingnode.h"
#include "object/boostmodifier.h"
#include "object/avasplinemodifier.h"
#include "object/rollermodifier.h"
#include "render/ps2graphicsman.h"
#include "placementnew.h"
#include "render/ps2scratchpad.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "libc.h"
#include "render/graphicsman.h"
#include "render/lightman.h"
#include "sce/eekernel.h"
#include "eeasm.h"
#include "fe/ovstate.h"
#include "visualfx/splashfx.h"

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

#ifdef SKIP_ASM
struct sRailPair {
    int a;
    int b;
};

extern "C" void InvalidDCache(void* begin, void* end);
extern "C" void scratchpad_storeSpareArea(void* base, int size, int mode);
extern "C" void MEM_fill(void* dst, int c, int n);
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_init);
#ifdef SKIP_ASM
// A block node (sRailNode's names, below).
struct sRailLinkE40 {
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

// A size-class head (a node; only its size-list links are used).
struct sRailSlotE40 {
    char pad_0x0[0x14];
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

struct sRailModE40 {
    sRailLinkE40 store[0x124];  // 0x0
    sRailLinkE40* links;        // 0x1FF0
    int heapSize;               // 0x1FF4
    sRailSlotE40 slotsA[17];    // 0x1FF8
    sRailSlotE40 slotsB[17];    // 0x21D4
    // Two more head nodes (names ours, from use): the address list's (0x23B0; its next is the first block,
    // vramHeap_freeUnlockedBlocks / vramHeap_evictCheapestRun walk from it) and the spare-link stack's (0x23CC; its next is the top,
    // vramHeap_popSpareLink pops it).
    char pad_0x23B0[0xC];
    int addrHeadPrev;           // 0x23BC
    int addrHead;               // 0x23C0
    int addrHeadSPrev;          // 0x23C4
    int addrHeadSNext;          // 0x23C8
    char pad_0x23CC[0xC];
    int spareHeadPrev;          // 0x23D8
    int spareHead;              // 0x23DC
    int spareHeadSPrev;         // 0x23E0
    int spareHeadSNext;         // 0x23E4
    void* pool;                 // 0x23E8
};

/**
 * Sets up a texture-memory block allocator with one free block and an empty link pool.
 *
 * Block 0 covers the whole size from the start address (+0x1FF4 = size), links 1-291 form the spare-link stack (head
 * +0x23DC = 1), the 17 size-class heads of both lists are emptied, the address list starts at block 0 (+0x23C0) and
 * block 0 is filed into its size class (vramHeap_fileBlock). pool (+0x23E8) is the owner table freed blocks report to.
 *
 * @param list  the allocator
 * @param startAddr  start address
 * @param heapSize  size
 * @param pool  owner table
 */
extern "C" void vramHeap_init(void* list, int startAddr, int heapSize, void* pool)
{
    sRailModE40* self = (sRailModE40*)list;
    int i;
    self->heapSize = heapSize;
    self->links[0].flags = startAddr;
    self->links[0].size = heapSize;
    self->links[0].prev = -1;
    self->links[0].next = -1;
    self->links[0].owner = -1;
    for (i = 1; i < 291; i++) {
        self->links[i].flags &= ~1;
        self->links[i].next = i + 1;
    }
    self->links[291].next = -1;
    for (i = 0; i < 17; i++) {
        self->slotsA[i].sNext = -1;
        self->slotsA[i].sPrev = -1;
        self->slotsB[i].sNext = -1;
        self->slotsB[i].sPrev = -1;
    }
    self->addrHead = 0;
    self->addrHeadPrev = -1;
    self->addrHeadSPrev = -1;
    self->addrHeadSNext = -1;
    vramHeap_fileBlock(self, 0);
    self->pool = pool;
    self->spareHeadPrev = -1;
    self->spareHeadSPrev = -1;
    self->spareHeadSNext = -1;
    self->spareHead = 1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_moveLinksToScratchpad);
#ifdef SKIP_ASM
extern "C" int scratchpad_loadSpareArea(void* base, int size, int mode);

/**
 * Moves a block allocator's link array into the scratchpad ring for fast access.
 *
 * Writes the 0x1FF0-byte array back from the data cache (SyncDCache), copies it with scratchpad_loadSpareArea and points the
 * links pointer (+0x1FF0) at the copy. vramHeap_moveLinksFromScratchpad undoes it.
 */
extern "C" void vramHeap_moveLinksToScratchpad(void* self)
{
    SyncDCache(self, (char*)self + 0x1FEF);
    *(int*)((char*)self + 0x1FF0) = scratchpad_loadSpareArea(self, 0x1FF0, 2);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_moveLinksFromScratchpad);
#ifdef SKIP_ASM
/**
 * Moves a block allocator's link array back from the scratchpad ring (InvalidDCache, scratchpad_storeSpareArea) and points the
 * links pointer (+0x1FF0) at it again.
 */
extern "C" void vramHeap_moveLinksFromScratchpad(void* self)
{
    InvalidDCache(self, (char*)self + 0x1FEF);
    scratchpad_storeSpareArea(self, 0x1FF0, 2);
    *(void**)((char*)self + 0x1FF0) = self;
}
#endif

//95.0% - logic verified correct; the target puts the mult result in v1 and
// ours lands in v0. Reordering the locals does not shift the allocation.
//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_popSpareLink);
#ifdef SKIP_ASM
/**
 * Pops a spare link off the allocator's stack (head +0x23DC).
 *
 * @return the link index
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Pop a link index off the free list headed at spareHead.
extern "C" int vramHeap_popSpareLink(sRailModE40* self)
{
    int i = self->spareHead;
    self->spareHead = self->links[i].next;
    return i;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_removeFromAddressList);
#ifdef SKIP_ASM
struct sRailNode {
    int mBlockAddr;
    int mBlockSize;               // 0x04
    int mOwner;                   // 0x08 (name ours) [U] the owning texture's index: vramHeap_allocBlock stores it,
                                  //      vramHeap_freeBlock clears that texture's block fields
    int mPrev;               // 0x0c
    int mNext;               // 0x10
    int mSPrev;              // 0x14
    int mSNext;              // 0x18

    // A list link (mPrev, mNext, mSPrev, mSNext; names ours): a node index, kLinkEnd at the end of a list, or a
    // size-class head, a negative word with kHeadListA or kHeadListB in kHeadListMask and the class in the low bits.
    // [U] vramHeap_fileBlock files used blocks under heads 0x90000000 | class (list A) and free ones under 0xA0000000 |
    // class (list B); vramHeap_removeFromAddressList, vramHeap_fileBlock and vramHeap_unfileBlock resolve a negative link through these bits.
    enum { kLinkEnd = -1, kHeadListMask = 0x70000000, kHeadListA = 0x10000000, kHeadListB = 0x20000000 };
    // The mOwner value vramHeap_freeBlock treats as "no owner texture" (name ours): it clears the owner's block fields
    // for any other value (vramHeap_allocFromBlock gives a split-off block -1 instead).
    enum { kNoOwner = 0x7FFFFFFF };
};

struct sRailNodeMan {
    char pad_0x0[0x1ff0];
    sRailNode* nodes;       // 0x1ff0
    int mHeapSize;          // 0x1ff4 (name ours) [U] vramHeap_init stores the heap size
    sRailNode headsA[17];   // 0x1ff8
    sRailNode headsB[18];   // 0x21d4
    char pad_0x23cc[0x10];
    int freeHead;           // 0x23dc
};

/**
 * Removes a block from the allocator's address list and returns its link to the spare stack (+0x23DC).
 *
 * @param idx  block index
 */
extern "C" void vramHeap_removeFromAddressList(sRailNodeMan* self, int idx)
{
    sRailNode* node = &self->nodes[idx];
    sRailNode* prev;
    int link = node->mPrev;
    if (link < 0) {
        if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
            prev = &self->headsA[link & 0x0FFFFFFF];
        } else {
            prev = &self->headsB[link & 0x0FFFFFFF];
        }
    } else {
        prev = &self->nodes[link];
    }
    prev->mNext = node->mNext;
    if (node->mNext >= 0) {
        self->nodes[node->mNext].mPrev = node->mPrev;
    }
    node->mNext = self->freeHead;
    self->freeHead = idx;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_fileBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin. Volatile so it stays before
// the size-class multiply, as in the target schedule.
static inline int railFloorLog2_60A8(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "r"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Files a block into its size-class list.
 *
 * The class is floor(log2(size)) - 6. Used blocks (address word bit 0) go into list A, ordered by address; free blocks
 * into list B, ordered by size.
 *
 * Quirk: an entry is compared only with members that have a successor, so one that belongs before the last member is
 * appended after it.
 *
 * @param selfp  the allocator
 * @param idx  block index
 */
extern "C" void vramHeap_fileBlock(void* selfp, int idx)
{
    sRailNodeMan* self = (sRailNodeMan*)selfp;
    sRailNode* node = &self->nodes[idx];
    sRailNode* heads;
    int tag;
    if (node->mBlockAddr & 1) {
        heads = self->headsA;
        tag = 0x90000000;
    } else {
        heads = self->headsB;
        tag = 0xA0000000;
    }
    int sizeClass = railFloorLog2_60A8(node->mBlockSize) - 6;
    sRailNode* head = &heads[sizeClass];
    int first = head->mSNext;
    if (first == sRailNode::kLinkEnd) {
        head->mSNext = idx;
        node->mSPrev = sizeClass | tag;
        node->mSNext = first;
        return;
    }
    for (int i = first; i >= 0; i = self->nodes[i].mSNext) {
        sRailNode* n = &self->nodes[i];
        if (n->mSNext == sRailNode::kLinkEnd) {
            n->mSNext = idx;
            node->mSPrev = i;
            node->mSNext = sRailNode::kLinkEnd;
            return;
        }
        if ((heads == self->headsA && n->mBlockAddr > node->mBlockAddr) ||
            (heads == self->headsB && n->mBlockSize >= node->mBlockSize)) {
            int link = n->mSPrev;
            node->mSNext = i;
            node->mSPrev = link;
            sRailNode* prev;
            if (link < 0) {
                if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
                    prev = &self->headsA[link & 0x0FFFFFFF];
                } else {
                    prev = &self->headsB[link & 0x0FFFFFFF];
                }
            } else {
                prev = &self->nodes[link];
            }
            prev->mSNext = idx;
            self->nodes[node->mSNext].mSPrev = idx;
            return;
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_unfileBlock);
#ifdef SKIP_ASM
/**
 * Removes a block from its size-class list.
 *
 * @param idx  block index
 */
extern "C" void vramHeap_unfileBlock(sRailNodeMan* self, int idx)
{
    sRailNode* node = &self->nodes[idx];
    sRailNode* prev;
    int link = node->mSPrev;
    if (link < 0) {
        if ((link & sRailNode::kHeadListMask) == sRailNode::kHeadListA) {
            prev = &self->headsA[link & 0x0FFFFFFF];
        } else {
            prev = &self->headsB[link & 0x0FFFFFFF];
        }
    } else {
        prev = &self->nodes[link];
    }
    prev->mSNext = node->mSNext;
    if (node->mSNext >= 0) {
        self->nodes[node->mSNext].mSPrev = node->mSPrev;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_allocFromBlock);
#ifdef SKIP_ASM
// PORT: the unit declares vramHeap_popSpareLink as void; it returns the popped free index.

/**
 * Allocates size units from a free block, splitting off the rest as a new free block when a spare link is left.
 *
 * The block leaves its size list; on an exact fit (or no spare link) the whole block is marked used. Otherwise a new
 * block (vramHeap_popSpareLink) takes the remainder, with no owner, after it in the address list and in its size class. The
 * block is marked used (bit 0) and refiled (vramHeap_fileBlock).
 *
 * @param idx  free block to allocate from
 * @param size  units needed
 */
extern "C" void vramHeap_allocFromBlock(sRailNodeMan* self, int idx, int size)
{
    sRailNode* node = &self->nodes[idx];
    vramHeap_unfileBlock(self, idx);
    if (size == node->mBlockSize || self->freeHead == sRailNode::kLinkEnd) {
        node->mBlockAddr |= 1;
    } else {
        int n = vramHeap_popSpareLink((sRailModE40*)self);
        sRailNode* nn = &self->nodes[n];
        nn->mBlockAddr = node->mBlockAddr + size;
        nn->mBlockSize = node->mBlockSize - size;
        nn->mOwner = -1;
        nn->mPrev = idx;
        int next = node->mNext;
        nn->mNext = next;
        if (next >= 0) {
            self->nodes[next].mPrev = n;
        }
        node->mNext = n;
        vramHeap_fileBlock(self, n);
        node->mBlockSize = size;
        node->mBlockAddr |= 1;
    }
    vramHeap_fileBlock(self, idx);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_freeBlock);
#ifdef SKIP_ASM
/**
 * Frees a used block, detaches it from its owner and merges it with free neighbours.
 *
 * Unless the owner (+0x8) is kNoOwner (0x7FFFFFFF), sets the owner texture's block fields (pool +0x23E8 entry:
 * +0x28/+0x30, or +0x2C/+0x34 when flag bit 2 is set) to -1. Clears the low six flag bits, refiles the block and
 * repeatedly joins it with a free block before or after it in the address list.
 *
 * @param selfp  the allocator
 * @param idx  block index
 */
extern "C" void vramHeap_freeBlock(void* selfp, int idx)
{
    sRailNodeMan* self = (sRailNodeMan*)selfp;
    sRailNode* n = &self->nodes[idx];
    if (n->mOwner != sRailNode::kNoOwner) {
        tTexInfo* owner = (tTexInfo*)(*(char***)((char*)self + 0x23E8))[n->mOwner];
        if ((n->mBlockAddr >> 2) & 1) {
            owner->mCLUTAddr = -1;
            owner->mCLUTBlock = -1;
        } else {
            owner->mTexAddr = -1;
            owner->mTexBlock = -1;
        }
    }
    n->mBlockAddr &= ~0x3F;
    vramHeap_unfileBlock(self, idx);
    vramHeap_fileBlock(self, idx);
    for (;;) {
        int prevIdx = n->mPrev;
        if (prevIdx >= 0 && (self->nodes[prevIdx].mBlockAddr & 1) == 0) {
            idx = prevIdx;
            n = &self->nodes[prevIdx];
        } else {
            int nextIdx = n->mNext;
            if (nextIdx < 0 || (self->nodes[nextIdx].mBlockAddr & 1)) {
                return;
            }
        }
        vramHeap_unfileBlock(self, idx);
        vramHeap_unfileBlock(self, n->mNext);
        n->mBlockSize += self->nodes[n->mNext].mBlockSize;
        vramHeap_removeFromAddressList(self, n->mNext);
        vramHeap_fileBlock(self, idx);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_freeUnlockedBlocks);
#ifdef SKIP_ASM
struct sRailLink6548 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Frees every used block of an allocator that is not locked (flag bit 1), walking the address list (+0x23C0).
 *
 * The next used block is found before each free, as freeing merges neighbours. cTextureMan::purgeAll (the texture manager's
 * purge) runs it on both of its allocators.
 */
extern "C" void vramHeap_freeUnlockedBlocks(void* self)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLink6548* links = *(sRailLink6548**)(heap + 0x1FF0);
        sRailLink6548* cur = &links[i];
        int next = cur->next;
        while (next >= 0) {
            if ((*(sRailLink6548**)(heap + 0x1FF0))[next].flags & 1) {
                break;
            }
            next = (*(sRailLink6548**)(heap + 0x1FF0))[next].next;
        }
        if (cur->flags & 1) {
            if (((cur->flags >> 1) & 1) == 0) {
                vramHeap_freeBlock(self, i);
            }
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_freeAllBlocks);
#ifdef SKIP_ASM
struct sRailLink6618 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Frees every used block of an allocator, clearing its lock bit (flag bit 1) first.
 */
extern "C" void vramHeap_freeAllBlocks(void* self)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLink6618* links = *(sRailLink6618**)(heap + 0x1FF0);
        sRailLink6618* cur = &links[i];
        int next = cur->next;
        while (next >= 0) {
            if ((*(sRailLink6618**)(heap + 0x1FF0))[next].flags & 1) {
                break;
            }
            next = (*(sRailLink6618**)(heap + 0x1FF0))[next].next;
        }
        if (cur->flags & 1) {
            if ((cur->flags >> 1) & 1) {
                cur->flags &= ~2;
            }
            vramHeap_freeBlock(self, i);
        }
        i = next;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", resetTextureUseTable);
#ifdef SKIP_ASM
struct sRailPair66F8 {
    int a;
    int b;
};

// PORT: 128-bit fill pattern built through a union of two 64-bit halves.
static inline cQuad128 makeFill66F8(ulong lo, ulong hi)
{
    union {
        ulong l[2];
        cQuad128 q;
    } u;
    u.l[0] = lo;
    u.l[1] = hi;
    return u.q;
}

// PORT: scratchpad (0x70000000..0x70004000) free space, pointer held in int.
static inline unsigned int spadFree66F8()
{
    char* p = (char*)cPS2ScratchPad::freeSpace;
    return p ? 0x70004000 - (int)p : 0;
}

/**
 * Resets the 2000-entry texture use table cPS2DeferManager::textureUseTable to all-ones (-1).
 *
 * Invalidates the table's cache lines (InvalidDCache), fills the free scratchpad above cPS2ScratchPad::freeSpace with
 * 0xFF bytes and copies that into the table in chunks with scratchpad_storeSpareArea.
 */
extern "C" void resetTextureUseTable()
{
    cQuad128 fill = makeFill66F8(0xFFFFFFFF, 0xFFFFFFFF);
    InvalidDCache(cPS2DeferManager::textureUseTable,
                  cPS2DeferManager::textureUseTable + sizeof(cPS2DeferManager::textureUseTable) - 1);
    cQuad128* spadCursor = (cQuad128*)cPS2ScratchPad::freeSpace;
    unsigned int n = spadFree66F8() >> 4;
    for (; n != 0; n--) {
        *spadCursor++ = fill;
    }
    int chunk = spadFree66F8() >> 3;
    for (int i = 0; i < 2000; i += chunk) {
        int left = 2000 - i;
        if (left < chunk) {
            chunk = left;
        }
        scratchpad_storeSpareArea(&((sRailPair66F8*)cPS2DeferManager::textureUseTable)[i], chunk * 8, 2);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_findFreeBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin.
static inline int railFloorLog2(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "0"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Finds the first free block of at least size units, searching the free lists from its size class upwards.
 *
 * @param size  units needed
 * @return the block index, or -1
 */
extern "C" int vramHeap_findFreeBlock(sRailNodeMan* self, int size)
{
    int bucket;
    for (bucket = railFloorLog2(size) - 6; bucket < 17; bucket++) {
        int i = self->headsB[bucket].mSNext;
        while (i >= 0) {
            if (self->nodes[i].mBlockSize >= size) {
                return i;
            }
            i = self->nodes[i].mSNext;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_findLargestFreeBlock);
#ifdef SKIP_ASM
struct sRailLink6888 {   // a block node (sRailNode's names)
    int flags;      // 0x0 the block address and its flag bits
    int size;       // 0x4
    int owner;      // 0x8
    int prev;       // 0xC
    int next;       // 0x10
    int sPrev;      // 0x14
    int sNext;      // 0x18
};

/**
 * Returns the largest free block in the address list (ties go to the later one).
 *
 * @return the block index, or -1 when no block is free
 */
extern "C" int vramHeap_findLargestFreeBlock(void* self)
{
    char* heapBase = (char*)self;
    int i = *(int*)(heapBase + 0x23C0);
    int best = 0;
    int idx = -1;
    while (i >= 0) {
        sRailLink6888* links = *(sRailLink6888**)(heapBase + 0x1FF0);
        if (!(links[i].flags & 1)) {
            int blockSize = links[i].size;
            if (blockSize >= best) {
                best = blockSize;
                idx = i;
            }
        }
        i = links[i].next;
    }
    return idx;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_evictCheapestBlock);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw); off-PS2 use a clz builtin. Volatile here: this caller's
// schedule keeps the prologue and the loop constants on either side of it.
static inline int railFloorLog2v(int x)
{
#if EE_INLINE_ASM
    int64_t r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "0"(x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

/**
 * Evicts the cheapest used block of size's size class that is large enough.
 *
 * Walks list A of that class, skipping blocks smaller than size, locked ones (flag bit 1) and those owned by skipA or
 * skipB. A block whose owner texture is used again later this frame (its last use in cPS2DeferManager::textureUseTable
 * is after age) costs size times its use count, any other costs 0; the cheapest is freed with vramHeap_freeBlock.
 *
 * @param size  units needed
 * @param skipA  owner to keep
 * @param skipB  another owner to keep
 * @param age  current position in the frame's draw order
 * @return true if a block was freed
 */
extern "C" bool vramHeap_evictCheapestBlock(sRailNodeMan* self, int size, int skipA, int skipB, int age)
{
    int i = self->headsA[railFloorLog2v(size) - 6].mSNext;
    int bestIdx = -1;
    int best = 0x7FFFFFFF;
    for (; i >= 0; i = self->nodes[i].mSNext) {
        sRailNode* n = &self->nodes[i];
        int sz = n->mBlockSize;
        if (sz < size) {
            continue;
        }
        if ((n->mBlockAddr >> 1) & 1) {
            continue;
        }
        int owner = n->mOwner;
        if (owner == skipA || owner == skipB) {
            continue;
        }
        sRailPair66F8* pr = &((sRailPair66F8*)cPS2DeferManager::textureUseTable)[owner];
        int cost = age < pr->a ? sz * pr->b : 0;
        if (cost < best) {
            best = cost;
            bestIdx = i;
        }
    }
    if (bestIdx < 0) {
        return false;
    }
    vramHeap_freeBlock(self, bestIdx);
    return true;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_evictCheapestRun);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Frees the cheapest run of neighbouring blocks (in address order) that together hold at least @p size bytes.
 *
 * Despite the unit, this is part of the GS memory block heap that cTextureMan keeps at +0x1F60 and +0x4350. It slides a
 * window along the address-ordered block list (headed at headsB[17].next): a used block that is locked (flag bit 1) or
 * owned by @p skipA or @p skipB breaks the window. A used block whose owner's entry in the 2000-pair table
 * cPS2DeferManager::textureUseTable has a > @p level adds size * b to the window's cost; free blocks cost nothing. The
 * search stops early at cost 0. Every used block in the winning window is then freed with vramHeap_freeBlock (which
 * also merges free neighbours). vramHeap_allocBlock calls it when freeing a single block (vramHeap_evictCheapestBlock)
 * was not enough.
 *
 * Likely bug: when no window qualifies, bestIdx stays -1 and the freeing loop still reads nodes[-1].
 *
 * @param size  the number of bytes the freed run must hold
 * @param skipA  an owner (texture index) whose blocks must be kept
 * @param skipB  a second owner whose blocks must be kept
 * @param level  the threshold compared with each owner's cPS2DeferManager::textureUseTable a value to decide whether
 * its block costs anything
 */
// Frees the cheapest run of neighbouring blocks (in address order) that together hold at least 'size' bytes;
// locked blocks and blocks of the two given owners break a run, owners above 'level' cost size*weight.
// The two 'skip kept blocks' loops are test-first (if + do/while): the plain while form compiles to an
// unrotated loop (92.15%).
extern "C" void vramHeap_evictCheapestRun(sRailNodeMan* self, int size, int skipA, int skipB, int level)
{
    int freeList[292];
    int bestIdx = -1;
    int best = 0x7FFFFFFF;
    int fl;
    int Start = self->headsB[17].mNext;
    sRailNode* StartPtr = &self->nodes[Start];
    if (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1)) {
        do {
            if (((fl >> 1) & 1) == 0 && StartPtr->mOwner != skipA && StartPtr->mOwner != skipB) {
                break;
            }
            Start = StartPtr->mNext;
            StartPtr = &self->nodes[Start];
        } while (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1));
    }
    int End = Start;
    sRailNode* EndPtr = StartPtr;
    int sum = 0;
    int cost = 0;
    while (End >= 0 && best > 0) {
        if (sum >= size) {
            if (cost < best) {
                best = cost;
                bestIdx = Start;
            }
            sRailPair* pr = &((sRailPair*)cPS2DeferManager::textureUseTable)[StartPtr->mOwner];
            sum -= StartPtr->mBlockSize;
            if ((StartPtr->mBlockAddr & 1) && level < pr->a) {
                cost -= StartPtr->mBlockSize * pr->b;
            }
            Start = StartPtr->mNext;
            StartPtr = &self->nodes[Start];
        } else {
            if ((EndPtr->mBlockAddr & 1) &&
                (((EndPtr->mBlockAddr >> 1) & 1) || EndPtr->mOwner == skipA || EndPtr->mOwner == skipB)) {
                Start = EndPtr->mNext;
                StartPtr = &self->nodes[Start];
                if (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1)) {
                    do {
                        if (((fl >> 1) & 1) == 0 && StartPtr->mOwner != skipA && StartPtr->mOwner != skipB) {
                            break;
                        }
                        Start = StartPtr->mNext;
                        StartPtr = &self->nodes[Start];
                    } while (Start >= 0 && ((fl = StartPtr->mBlockAddr) & 1));
                }
                End = Start;
                EndPtr = StartPtr;
                sum = 0;
                cost = 0;
            } else {
                sRailPair* pr = &((sRailPair*)cPS2DeferManager::textureUseTable)[EndPtr->mOwner];
                sum += EndPtr->mBlockSize;
                if ((EndPtr->mBlockAddr & 1) && level < pr->a) {
                    cost += EndPtr->mBlockSize * pr->b;
                }
                End = EndPtr->mNext;
                EndPtr = &self->nodes[End];
            }
        }
    }
    if (sum >= size && cost < best) {
        best = cost;
        bestIdx = Start;
    }
    int n = 0;
    int i = bestIdx;
    for (int got = 0; got < size; ) {
        if (self->nodes[i].mBlockAddr & 1) {
            freeList[n++] = i;
        }
        got += self->nodes[i].mBlockSize;
        i = self->nodes[i].mNext;
    }
    for (int k = 0; k < n; k++) {
        vramHeap_freeBlock(self, freeList[k]);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", vramHeap_allocBlock);
#ifdef SKIP_ASM
/**
 * Allocates a block of at least @p size bytes from a GS memory block heap for @p owner and returns its node index.
 *
 * When @p align is set the size is rounded up to a multiple of 0x2000 (one GS page); sizes below 0x100 become 0x100. It
 * loops until a block is found: vramHeap_findFreeBlock looks for a free block of that size in the size-class lists, and on
 * success vramHeap_allocFromBlock splits it and marks it used and the node's owner field (+0x8) is set to @p owner. Otherwise it
 * evicts other textures' blocks, first the cheapest single block (vramHeap_evictCheapestBlock), then, if that freed nothing, the
 * cheapest run of neighbours (vramHeap_evictCheapestRun); blocks of @p owner and @p skipB are never evicted. There is no failure
 * path: if nothing can be evicted the loop never ends.
 *
 * The callers in render/ps2graphicsman pass the cTextureMan heap at +0x1F60 (or +0x4350) and read the node's VRAM
 * address from its flags word (bits 8 up).
 *
 * @param size  the number of bytes wanted
 * @param owner  the texture index that will own the block (stored at node +0x8); its blocks are not evicted
 * @param skipB  a second texture index whose blocks are not evicted (-1 for none)
 * @param level  passed to the eviction helpers as their cost threshold
 * @param align  non-zero to round @p size up to a 0x2000-byte page
 * @return the index of the allocated node
 */
extern "C" int vramHeap_allocBlock(sRailNodeMan* self, int size, int owner, int skipB, int level, int align)
{
    int idx;
    if (align) {
        size += -size & 0x1FFF;
    }
    if (size < 0x100) {
        size = 0x100;
    }
    for (;;) {
        idx = vramHeap_findFreeBlock(self, size);
        if (idx >= 0) {
            vramHeap_allocFromBlock(self, idx, size);
            self->nodes[idx].mOwner = owner;
            return idx;
        }
        if (!vramHeap_evictCheapestBlock(self, size, owner, skipB, level)) {
            vramHeap_evictCheapestRun(self, size, owner, skipB, level);
        }
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", vramHeap_findOwnerBlock);
#ifdef SKIP_ASM
struct sRailLinkDD8 {
    int flags;      // 0x0
    int f4;
    int owner;      // 0x8 (the owning texture index, vramHeap_allocBlock stores it)
    int fC;
    int next;       // 0x10
    int f14;
    int f18;
};

/**
 * Returns the index of the first used block owned by @p key in a GS memory block heap, or -1 if there is none.
 *
 * Walks the address-ordered block list (head at +0x23C0, nodes at +0x1FF0, link at +0x10) and matches a block whose
 * flags (bit 0, used) are set and whose owner word (+0x8, where vramHeap_allocBlock stores the owning texture index)
 * equals @p key.
 *
 * @param key  the owner (texture index) to look for
 * @return the node index of that owner's first block in address order, or -1
 */
extern "C" int vramHeap_findOwnerBlock(void* self, int key)
{
    char* heap = (char*)self;
    int i = *(int*)(heap + 0x23C0);
    while (i >= 0) {
        sRailLinkDD8* links = *(sRailLinkDD8**)(heap + 0x1FF0);
        if ((links[i].flags & 1) && links[i].owner == key) {
            return i;
        }
        i = links[i].next;
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", vramHeap_freeTextureBlocks);
#ifdef SKIP_ASM
/**
 * Frees the GS memory blocks of texture @p i: its data block (node index at record +0x30) and its CLUT block (+0x34).
 *
 * The texture record is entry @p i of the record table whose pointer the heap keeps at +0x23E8. Each index that is not
 * negative is passed to vramHeap_freeBlock, which releases the block and resets the record's address and node fields to -1.
 * cTextureMan::dropVramCopy calls it on the cTextureMan heap at +0x1F60 or, for format 9, the one at +0x4350.
 *
 * @param i  the texture index (slot in the texture record table)
 */
extern "C" void vramHeap_freeTextureBlocks(void* self, int i)
{
    tTexInfo* entry = (tTexInfo*)(*(char***)((char*)self + 0x23E8))[i];
    if (entry->mTexBlock >= 0) {
        vramHeap_freeBlock(self, entry->mTexBlock);
    }
    if (entry->mCLUTBlock >= 0) {
        vramHeap_freeBlock(self, entry->mCLUTBlock);
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", rearrangeMipLevels__11cTextureManP8tTexInfo);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
void* operator new[](unsigned int size, const char* tag, unsigned int flags, int d) __asm__("operator_new__FUi");
extern "C" void tex_rearrange8BitTexture(void* self, int w, int h, void* buf, char* src);


/**
 * Converts the pixel data of every mip level of @p tex in place with tex_rearrange8BitTexture, then sets its format code to 10.
 *
 * Allocates a temporary buffer of the texture's size (+0x10) with tag "TempTex" and the manager's memory type (+0x1F58)
 * XOR 0x100. For each level 0 to mipCount (+0x24) it takes the width and height from the TEX0 register value at +0x38
 * (TW, TH), copies w * h * bpp / 8 bytes (at least 0x100) of the level to the buffer and lets tex_rearrange8BitTexture write the
 * re-laid-out level back over the source, then halves both sizes. Frees the buffer and stores 10 in the format code at
 * +0xC (the caller only converts format 9 textures).
 *
 * @param tex  the texture record to convert
 */
void cTextureMan::rearrangeMipLevels(tTexInfo* tex)
{
    int n = 0;
    char* buf = new ("TempTex", TexMemType ^ 0x100, 0) char[tex->mSize];
    int tw = (tex->mTEX0 >> 26) & 0xF;
    int th = (tex->mTEX0 >> 30) & 0xF;
    int bpp = tex->mBPP;
    int w = 1 << tw;
    int height = 1 << th;
    char* src = ((char*)tex->mpTexels);
    if (tex->mNumMips >= 0) {
        do {
            n++;
            int bytes = w * height * bpp / 8;
            if (bytes <= 0xFF) {
                bytes = 0x100;
            }
            MEM_copy(buf, src, bytes);
            tex_rearrange8BitTexture(this, w, height, buf, src);
            src += bytes;
            w >>= 1;
            height >>= 1;
        } while (n <= tex->mNumMips);
    }
    if (buf != 0) {
        cMemMan_free(buf);
    }
    tex->mFormat = 10;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", SetTextureMemType__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Sets the memory type (+0x1F58) the texture manager uses for its temporary allocations.
 *
 * @param val  the new memory type (cPS2GraphicsMan::InitTextures passes its memtype)
 */
void cTextureMan::SetTextureMemType(int val)
{
    TexMemType = val;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", init__11cTextureMan);
#ifdef SKIP_ASM
extern "C" void InitTexInfo__11cTextureMan(cTextureMan* self);

/**
 * Initialises the texture manager: clears its tables and sets up both GS memory block heaps.
 *
 * Zeroes the memory type (+0x1F58), resets the texture record table and free id list with cTextureMan::InitTexInfo, marks no
 * texture bound to either context (+0x1F4C, +0x1F50) and no CLUT loaded (+0x1F54) with -1, then vramHeap_init sets up
 * the heap at +0x1F60 over 0x400000 bytes (the 4 MB of GS memory) and the one at +0x4350 over 0x1000 bytes, both
 * pointing at the record table at +0x8. cPS2GraphicsMan_Init calls it right after allocating the manager.
 */
void cTextureMan::init()
{
    TexMemType = 0;
    InitTexInfo();
    int* bound = (int*)(&mBoundTex[0]);
    for (int i = 1; i >= 0; i--) {
        bound[i] = -1;
    }
    mCLUTTex = -1;
    vramHeap_init(mMainHeap, 0, 0x400000, &m_pTexInfo[0]);
    vramHeap_init(mTempHeap, 0, 0x1000, &m_pTexInfo[0]);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", freeAllHeapBlocks__11cTextureMan);
#ifdef SKIP_ASM
/**
 * Frees every block in both GS memory block heaps of the texture manager and forgets the bound textures.
 *
 * Calls vramHeap_freeAllBlocks (which clears each block's locked bit and frees it) on the heap at +0x4350 and then on the one at
 * +0x1F60, then sets the bound texture of both contexts (+0x1F4C, +0x1F50) and the loaded CLUT texture (+0x1F54) to -1.
 * cPS2GraphicsMan::applyDisplayMode calls it before reserving the frame and depth buffers.
 */
void cTextureMan::freeAllHeapBlocks()
{
    vramHeap_freeAllBlocks(mTempHeap);
    vramHeap_freeAllBlocks(mMainHeap);
    int* bound = (int*)(&mBoundTex[0]);
    for (int i = 1; i >= 0; i--) {
        bound[i] = -1;
    }
    mCLUTTex = -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", InitTexInfo__11cTextureMan);
#ifdef SKIP_ASM
/**
 * Resets the texture manager's record table and its free list of non-bound texture ids.
 *
 * Zeroes the two words at +0x0 and +0x4 (the latter counts allocated ids) and the 2000-entry record table at +0x8 (8000
 * bytes), then points the free list head (+0x1F48) at slot 1500 (+0x1778) and makes each of slots 1500 to 1998 point at
 * the next one; slot 1999 stays 0 and ends the list. cTextureMan::NewNonBindTexID pops ids from this list.
 */
void cTextureMan::InitTexInfo()
{
    int i;
    m_iNumBindTextures = 0;
    m_iNumNonBindTextures = 0;
    MEM_fill(&m_pTexInfo[0], 0, 8000);
    m_pNonBindFreeTexInfo = (cLinkTexInfo*)((void**)(&m_pTexInfo[1500]));
    for (i = 0; i < 499; i++) {
        void** list = (void**)m_pNonBindFreeTexInfo;
        list[i] = &list[i + 1];
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", NewNonBindTexID__11cTextureMan);
#ifdef SKIP_ASM
/**
 * Takes a free texture id from the texture manager and allocates its texture info.
 *
 * Pops the head of the free list (+0x1F48, a pointer into the 2000-slot array at +0x8; each free slot holds
 * the next free pointer), counts it at +0x4 and stores a new 0x58-byte "NBTexInfo" in the slot. The free list
 * is not checked for empty. Despite the On Tour class name, self is the graphics manager's mTexMan
 * (cTextureMan::AddTexture).
 *
 * @return the new texture id (its slot index)
 */
int cTextureMan::NewNonBindTexID()
{
    cLinkTexInfo* head = m_pNonBindFreeTexInfo;
    int id = head - m_pTexInfo;
    m_pNonBindFreeTexInfo = head->pNextFree;
    m_iNumNonBindTextures++;
    cLinkTexInfo* texInfo = m_pTexInfo;
    cLinkTexInfo* slot = texInfo + id;
    slot->pTexInfo = (tTexInfo*)cMemMan_alloc(88, "NBTexInfo", 0x21000000, 0);
    return id;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", DeleteNonBindTexID__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Frees a non-bound texture id: deletes its texture info and returns the slot to the free list.
 *
 * Deletes slots[@p id] (+0x8), stores the free-list head (+0x1F48) in the slot, makes the slot the new head and
 * decrements the allocated count at +0x4. Undoes cTextureMan::NewNonBindTexID; cTextureMan::RemoveTexture calls it for ids 1500
 * and up.
 *
 * @param id  the texture id (slot index) to free
 */
void cTextureMan::DeleteNonBindTexID(int id)
{
    operator_delete((int*)m_pTexInfo[id].pTexInfo);
    m_pTexInfo[id].pNextFree = m_pNonBindFreeTexInfo;
    m_pNonBindFreeTexInfo = &m_pTexInfo[id];
    m_iNumNonBindTextures--;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", PurgeNonBindTexIDs__11cTextureMan);
#ifdef SKIP_ASM
/**
 * Does nothing useful: counts through the 500 non-bound texture ids with an empty loop body.
 *
 * The per-id work of this purge is compiled out in retail; only the loop remains. cTextureMan::purgeAll calls it.
 */
void cTextureMan::PurgeNonBindTexIDs()
{
    for (int i = 0; i < 500; i++) {
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", NewBindTexID__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Allocates the texture info for a texture id the caller chose.
 *
 * Stores a new 0x58-byte "BTexInfo" in slot @p id of the array at +0x8 and increments the bound count at
 * +0x0; the free list is not touched. self is the texture manager, as for cTextureMan::NewNonBindTexID().
 *
 * @param id  texture id (slot index) to fill
 */
void cTextureMan::NewBindTexID(int id)
{
    cLinkTexInfo* texInfo = m_pTexInfo;
    cLinkTexInfo* slot = texInfo + id;
    slot->pTexInfo = (tTexInfo*)cMemMan_alloc(88, "BTexInfo", 0x21000000, 0);
    m_iNumBindTextures += 1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", DeleteBindTexID__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Frees a bound texture id: deletes its texture info, clears the slot and decrements the bound count (+0x0).
 *
 * Undoes cTextureMan::NewBindTexID; cTextureMan::RemoveTexture calls it for ids below 1500.
 *
 * @param idx  the texture id (slot index) to free
 */
void cTextureMan::DeleteBindTexID(int idx)
{
    int** base = ((int**)&m_pTexInfo[0]); int** slot = base + idx;
    operator_delete(*slot);
    *slot = 0;
    m_iNumBindTextures--;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", PurgeBindTexIDs__11cTextureMan);
#ifdef SKIP_ASM
/**
 * Does nothing useful: counts through the 1500 bound texture ids with an empty loop body.
 *
 * The per-id work of this purge is compiled out in retail; only the loop remains. cTextureMan::purgeAll calls it (passing the
 * texture manager, which the definition ignores).
 */
void cTextureMan::PurgeBindTexIDs()
{
    for (int i = 0; i < 1500; i++) {
    }
}
#endif


//100%
INCLUDE_ASM("render/bxps2tex", initTempHeap__11cTextureManii);
#ifdef SKIP_ASM
/**
 * Sets up the texture manager's second GS memory heap (+0x4350) to cover @p size units from @p start.
 *
 * Forwards to vramHeap_init (the heap initialiser, which starts with one free block) with the texture record table
 * (+0x8) as the owner table. Texel format 9 textures, sent as PSMT8H, are allocated from this heap. cPS2GraphicsMan::applyDisplayMode calls
 * it after allocating the frame and z buffers, with the start of the first 24-bit buffer (page << 11, i.e. in 32-bit
 * words) and the pixel count of the 24-bit buffers from there.
 *
 * @param start  the first address of the heap, in 32-bit words
 * @param size  the heap size, in 32-bit words
 */
void cTextureMan::initTempHeap(int start, int size)
{
    vramHeap_init(mTempHeap, start, size, &m_pTexInfo[0]);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", purgeAll__11cTextureMan);
#ifdef SKIP_ASM
// PORT: the unit defines cTextureMan::PurgeBindTexIDs(void), but this caller passes self.
void cPSPGraphicsMan_PurgeBindTexIDs_1(void* self) __asm__("PurgeBindTexIDs__11cTextureMan");

/**
 * Purges the texture manager: frees every unlocked VRAM block and forgets the textures bound to the GS contexts.
 *
 * Runs the two id purges (cTextureMan::PurgeNonBindTexIDs, cTextureMan::PurgeBindTexIDs), frees the unlocked blocks of both GS memory heaps (+0x1F60 and
 * +0x4350, vramHeap_freeUnlockedBlocks), and sets the per-context bound texture ids (+0x1F4C, two words) and the loaded-CLUT texture
 * (+0x1F54) to -1. cPS2GraphicsMan::Purge calls it on mTexMan.
 */
void cTextureMan::purgeAll()
{
    int i;
    cTextureMan::PurgeNonBindTexIDs();
    cPSPGraphicsMan_PurgeBindTexIDs_1(this);
    vramHeap_freeUnlockedBlocks(mMainHeap);
    vramHeap_freeUnlockedBlocks(mTempHeap);
    for (i = 1; i >= 0; i--) {
        ((int*)(&mBoundTex[0]))[i] = -1;
    }
    mCLUTTex = -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", func_003673D0__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: an empty texture manager hook that the frame-end code calls on mTexMan.
 */
void cTextureMan::func_003673D0()
{
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", allocLockedPages__11cTextureMani);
#ifdef SKIP_ASM
extern "C" int vramHeap_allocBlock_2(void* heap, int size, int idx, int other, int a4, int a5)
    __asm__("vramHeap_allocBlock");

/**
 * Allocates a locked block of @p size bytes in the texture manager's main GS memory heap and returns its page number.
 *
 * Takes a page-aligned block from the heap at +0x1F60 (vramHeap_allocBlock, no owner), sets flags 0x22 on its node (used and
 * locked) and owner 0x7FFFFFFF, and returns the block's address in 8 KB pages (node flags >> 13). cPS2GraphicsMan::applyDisplayMode
 * allocates the frame and z buffers with it.
 *
 * @param size  the number of bytes wanted
 * @return the block's first GS page
 */
int cTextureMan::allocLockedPages(int size)
{
    int idx = vramHeap_allocBlock_2(mMainHeap, size, -1, -1, -1, 1);
    char* node = *(char**)(((char*)this) + 0x3F50) + idx * 0x1C;
    *(int*)node |= 0x22;
    *(int*)(node + 8) = 0x7FFFFFFF;
    return *(int*)node >> 13;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", AddTexture__11cTextureManPvT1iiiiiT1iii);
#ifdef SKIP_ASM
// PORT: PS2-only MMI count-leading-sign-bits (plzcw) = floor(log2(x)); off-PS2 use a clz builtin.
// Volatile: the target keeps each log2 in order (zero-extend, plzcw, truncate).
// Volatile: the target keeps each log2 in order (zero-extend, plzcw, truncate) before the next.
static inline int texLog2_7440(unsigned int x)
{
#if EE_INLINE_ASM
    long r;
    __asm__ __volatile__("plzcw %0, %1\n\txori %0, %0, 0x1f\n\taddiu %0, %0, -1" : "=r"(r) : "r"((unsigned long)x));
    return r;
#else
    // plzcw counts the bits after the sign bit that equal it: this is floor(log2(x)) for x > 0 and -1 for x = 0
    unsigned int bits = (int)x < 0 ? ~x : x;
    return bits == 0 ? -1 : 31 - __builtin_clz(bits);
#endif /* EE_INLINE_ASM */
}

// GS pixel storage mode -> bits per pixel
static inline int psmBpp_7440(int psm)
{
    switch (psm) {
    case 0x0:
    case 0x1:
    case 0x30:
    case 0x31:
        return 32;
    case 0x2:
    case 0xA:
    case 0x32:
    case 0x3A:
        return 16;
    case 0x13:
    case 0x1B:
        return 8;
    case 0x14:
    case 0x24:
    case 0x2C:
        return 4;
    }
    return 0;
}

static inline int imax_7440(int a, int b)
{
    return a < b ? b : a;
}

// VRAM bytes for one level: the image rounded up to whole GS pages, then to 256 bytes
static inline int vramBytes_7440(int w, int h, int bpp)
{
    int pw, ph;
    switch (bpp) {
    case 4:
        pw = 0x80;
        ph = 0x80;
        break;
    case 8:
        pw = 0x80;
        ph = 0x40;
        break;
    case 15:
    case 16:
        pw = 0x40;
        ph = 0x40;
        break;
    case 32:
    default:
        pw = 0x40;
        ph = 0x20;
        break;
    }
    int n = imax_7440(w, pw) * imax_7440(h, ph) * bpp / 8;
    return n + (-n & 0xFF);
}

// CLUT format -> bytes per CLUT entry
static inline int clutEntryBytes_7440(int f)
{
    switch (f) {
    case 0:
        return 0;
    case 1:
        return 4;
    case 2:
        return 2;
    }
    return 0;
}

// CLUT format -> GS CPSM
static inline int clutPsm_7440(int f)
{
    switch (f) {
    case 0:
        return 0;
    case 1:
        return 0;
    case 2:
        return 2;
    }
    return 0;
}

/**
 * Creates a texture in the texture manager: takes an id, fills its texture info (sizes, GS TEX0/TEX1/MIPTBP registers)
 * and optionally copies the pixels and CLUT and reserves VRAM.
 *
 * The id is @p bindId when it is 0 or more (cTextureMan::NewBindTexID) or a free non-bound one
 * (cTextureMan::NewNonBindTexID). The 0x58-byte info gets: the copy flag (+0x0), 8 characters of @p texName (+0x4), the
 * texel format (+0xC), mip count (+0x24), tTexInfo::kNoVRAM in the four VRAM fields (+0x28..+0x34), and the bits per
 * pixel (+0x18) of the GS format chosen from @p texelFormat (GM_TEXEL_RGB888 -> PSMCT24, GM_TEXEL_ARGB1555 -> PSMCT16,
 * the INDEX8 formats -> PSMT8, the INDEX4 formats -> PSMT4, else PSMCT32). With pixels it sums the data size (+0x10,
 * each level at least 0x100 bytes) and the page-rounded VRAM size (+0x14) over levels 0 to @p mipCount, and either
 * copies the data into a new buffer tagged with the name (when @p ownsData) or keeps the pointer (+0x1C); without
 * pixels the data size is 0 and the VRAM size covers one level. A CLUT (16 entries for the INDEX4 formats, else 256) is
 * copied or referenced likewise (+0x20).
 *
 * TEX0 (+0x38) gets the buffer width, format, log2 size, TCC and the CLUT format; TEX1 (+0x40) the mip settings; with
 * mips, MIPTBP1/2 (+0x48/+0x50) get the level widths. @p vramMode GM_TEXTYPE_LOCKED allocates the VRAM block now (heap
 * +0x1F60, node flag 2) and GM_TEXTYPE_WINDOW allocates 0x2000 bytes more, locked (flags 0x22), with the address
 * rounded up to 32 blocks. A GM_TEXEL_INDEX8 texture becomes PSMT8H, or is converted by cTextureMan::rearrangeMipLevels when it owns its
 * data, the free space at +0x6344 is smaller than its VRAM size and @p vramMode is GM_TEXTYPE_DYNAMIC.
 * cPS2GraphicsMan::AddTexture1 and cTextureMan::AddLockedFrameTexture call it.
 *
 * @param pixelData  the pixel data (all mip levels), or null
 * @param texName  the texture name (8 characters are kept)
 * @param texWidth  width in texels
 * @param texHeight  height in texels
 * @param mipCount  number of extra mip levels
 * @param texelFormat  texel format, eGMTexelFormat (GM_TEXEL_RGB888 24-bit, GM_TEXEL_ARGB1555 16-bit, the INDEX8
 *                     formats 8-bit, the INDEX4 formats 4-bit, other 32-bit)
 * @param clutFormat  CLUT format (1 32-bit, 2 16-bit, 0 none)
 * @param clutData  the CLUT, or null
 * @param vramMode  VRAM handling, eGMTexLockType (On Tour lockType): GM_TEXTYPE_DYNAMIC on demand, GM_TEXTYPE_LOCKED
 *                  allocate now, GM_TEXTYPE_WINDOW allocate now and lock
 * @param ownsData  nonzero to copy the pixels and CLUT into the manager's own buffers
 * @param bindId  the id to use, or a negative value to take a free non-bound id
 * @return the texture id, or kNoTexID for a format with no bit depth
 */
int cTextureMan::AddTexture(void* pixelData, void* texName, int texWidth, int texHeight, int mipCount, int texelFormat,
                            int clutFormat, void* clutData, int vramMode, int ownsData, int bindId)
{
    void* data = pixelData;
    const char* name = (const char*)texName;
    unsigned int w = texWidth;
    unsigned int height = texHeight;
    int mip = mipCount;
    int fmt = texelFormat;
    int clutFmt = clutFormat;
    void* clut = clutData;
    int id;
    if (bindId < 0) {
        id = NewNonBindTexID();
    } else {
        NewBindTexID(bindId);
        id = bindId;
    }
    tTexInfo* tex = m_pTexInfo[id].pTexInfo;
    strncpy(tex->mName, name, 8);
    tex->mMemAlloc = ownsData;
    tex->mFormat = fmt;
    tex->mTexAddr = tTexInfo::kNoVRAM;
    tex->mTexBlock = tTexInfo::kNoVRAM;
    tex->mCLUTAddr = tTexInfo::kNoVRAM;
    tex->mNumMips = mip;
    tex->mCLUTBlock = tTexInfo::kNoVRAM;
    int psm;
    switch (fmt) {
    case GM_TEXEL_RGB888:
        psm = kGS_PSMCT24;
        break;
    case GM_TEXEL_ARGB1555:
        psm = kGS_PSMCT16;
        break;
    case GM_TEXEL_INDEX8:
    case GM_TEXEL_INDEX8S:
        psm = kGS_PSMT8;
        break;
    case GM_TEXEL_INDEX4:
    case GM_TEXEL_INDEX4S:
        psm = kGS_PSMT4;
        break;
    case GM_TEXEL_ARGB8888:
    default:
        psm = kGS_PSMCT32;
        break;
    }
    int bpp = psmBpp_7440(psm);
    tex->mBPP = bpp;
    if (bpp <= 0)
        return kNoTexID;
    if (data != 0) {
        int size = 0;
        int vram = 0;
        for (int lv = 0; lv <= mip; lv++) {
            int lw = w >> lv;
            int lh = height >> lv;
            int n = lw * lh * bpp / 8;
            if (n < 0x100)
                n = 0x100;
            size += n;
            vram += vramBytes_7440(lw, lh, bpp);
        }
        tex->mVRAMSize = vram;
        tex->mSize = size;
        if (tex->mMemAlloc != 0) {
            void* copy = operator_new(size, name, TexMemType | 0x05000000, 0);
            tex->mpTexels = copy;
            MEM_copy(copy, data, size);
        } else {
            tex->mpTexels = data;
        }
    } else {
        tex->mpTexels = 0;
        tex->mSize = 0;
        tex->mVRAMSize = vramBytes_7440(w, height, bpp);
    }
    int esz;
    if (clut != 0 && (esz = clutEntryBytes_7440(clutFmt)) != 0) {
        int entries = (unsigned int)(tex->mFormat - 11) <= 1 ? 0x10 : 0x100;
        if (tex->mMemAlloc != 0) {
            void* copy = operator_new(0x400, name, TexMemType | 0x05000000, 0);
            tex->mCLUTData = copy;
            MEM_copy(copy, clut, entries * esz);
        } else {
            tex->mCLUTData = clut;
        }
    } else {
        tex->mCLUTData = 0;
    }
    int lcm = 0;
    int lodL = 0;
    int k = -185;
    int mmin = 5;
    if (mip == 0) {
        lcm = 1;
        lodL = mip;
        k = 0;
        mmin = 1;
    }
    ulong* tex0p = (ulong*)(&tex->mTEX0);
    int lw2 = texLog2_7440(w - 1);
    int lh2 = texLog2_7440(height - 1);
    int cpsm = clutPsm_7440(clutFmt);
    *tex0p = (ulong)0 | ((ulong)((w + 63) >> 6) << 14) | ((ulong)psm << 20) | ((ulong)(lw2 + 1) << 26)
        | ((ulong)(lh2 + 1) << 30) | ((ulong)1 << 34) | ((ulong)0 << 35) | ((ulong)0 << 37)
        | ((ulong)cpsm << 51) | ((ulong)0 << 55) | ((ulong)0 << 56) | ((ulong)(bpp <= 8) << 61);
    tex->mTEX1 = (ulong)lcm | ((ulong)(unsigned int)mip << 2) | ((ulong)1 << 5)
        | ((ulong)mmin << 6) | ((ulong)lodL << 19) | ((ulong)k << 32);
    if (mip != 0) {
        tex->mMIPTBP1 = ((ulong)((w + 0x7F) >> 7) << 14) | ((ulong)((w + 0xFF) >> 8) << 34)
            | ((ulong)((w + 0x1FF) >> 9) << 54);
        tex->mMIPTBP2 = ((ulong)((w + 0x3FF) >> 10) << 14) | ((ulong)((w + 0x7FF) >> 11) << 34)
            | ((ulong)((w + 0xFFF) >> 12) << 54);
    }
    if (vramMode == GM_TEXTYPE_LOCKED) {
        int node = vramHeap_allocBlock_2(mMainHeap, tex->mVRAMSize, id, -1, -1, 1);
        int* nodeFlags = (int*)(*(char**)(((char*)this) + 0x3F50) + node * 0x1C);
        int fl = *nodeFlags | 2;
        *nodeFlags = fl;
        tex->mTexBlock = node;
        tex->mTexAddr = fl >> 8;
    } else if (vramMode == GM_TEXTYPE_WINDOW) {
        int node = vramHeap_allocBlock_2(mMainHeap, tex->mVRAMSize + 0x2000, id, -1, -1, 1);
        int* nodeFlags = (int*)(*(char**)(((char*)this) + 0x3F50) + node * 0x1C);
        int fl = *nodeFlags | 0x22;
        *nodeFlags = fl;
        tex->mTexBlock = node;
        int vramAddr = fl >> 8;
        tex->mTexAddr = vramAddr + (-vramAddr & 0x1F);
    }
    if (tex->mMemAlloc != 0) {
        if (tex->mFormat == GM_TEXEL_INDEX8) {
            if (*(int*)(((char*)this) + 0x6344) < tex->mVRAMSize && vramMode == GM_TEXTYPE_DYNAMIC)
                rearrangeMipLevels(tex);
            else
                tex->mTEX0 = (tex->mTEX0 & ~((ulong)0x3F << 20)) | ((ulong)27 << 20);
        }
    } else if (tex->mFormat == GM_TEXEL_INDEX8) {
        tex->mTEX0 = (tex->mTEX0 & ~((ulong)0x3F << 20)) | ((ulong)27 << 20);
    }
    return id;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", unlockTexture__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Unlocks texture @p i's VRAM block so the heap may evict it again.
 *
 * When the texture has a block (+0x28 not tTexInfo::kNoVRAM) it clears flag bit 1 of that block's node (+0x30) in the
 * main heap (+0x1F60), or the second heap (+0x4350) for GM_TEXEL_INDEX8. cPS2GraphicsMan::RemoveScreenGrabTexture and
 * cPlayerShadow::~cPlayerShadow call it on mTexMan.
 *
 * @param i  the texture id
 */
void cTextureMan::unlockTexture(int i)
{
    tTexInfo* obj = m_pTexInfo[i].pTexInfo;
    if (obj->mTexAddr != tTexInfo::kNoVRAM) {
        char* sub = obj->mFormat != GM_TEXEL_INDEX8 ? mMainHeap : mTempHeap;
        char* node = *(char**)(sub + 0x1FF0) + obj->mTexBlock * 0x1C;
        *(int*)node &= ~2;
    }
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", RemoveTexture__11cTextureMani);
#ifdef SKIP_ASM
static inline void fill7BC0(int* p, int v)
{
    for (int i = 1; i >= 0; i--) {
        p[i] = v;
    }
}

/**
 * Removes texture @p id from the texture manager: frees its VRAM blocks, owned buffers and id.  Frees the texture's
 * block (+0x30) in the main heap (+0x1F60; the second heap +0x4350 for GM_TEXEL_INDEX8) and its CLUT block (+0x34, main
 * heap) with vramHeap_freeBlock when they exist; when the texture owns its data (+0x0) frees the pixel and CLUT buffers
 * (+0x1C, +0x20). Then deletes the id (cTextureMan::DeleteBindTexID for ids below 1500, else
 * cTextureMan::DeleteNonBindTexID) and sets the per-context bound texture ids (+0x1F4C) and the loaded-CLUT texture
 * (+0x1F54) to -1. cPS2GraphicsMan::RemoveTexture calls it.
 *
 * @param id  the texture id
 */
void cTextureMan::RemoveTexture(int id)
{
    tTexInfo* tex = m_pTexInfo[id].pTexInfo;
    if (tex->mTexAddr != tTexInfo::kNoVRAM) {
        vramHeap_freeBlock(tex->mFormat != GM_TEXEL_INDEX8 ? mMainHeap : mTempHeap, tex->mTexBlock);
    }
    if (tex->mCLUTAddr != tTexInfo::kNoVRAM) {
        vramHeap_freeBlock(mMainHeap, tex->mCLUTBlock);
    }
    if (tex->mMemAlloc != 0) {
        if (tex->mpTexels != 0) {
            cMemMan_free(tex->mpTexels);
        }
        if (tex->mCLUTData != 0) {
            cMemMan_free(tex->mCLUTData);
        }
    }
    if (id < 1500) {
        DeleteBindTexID(id);
    } else {
        DeleteNonBindTexID(id);
    }
    fill7BC0(mBoundTex, -1);
    mCLUTTex = -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", AddLockedFrameTexture__11cTextureManiii);
#ifdef SKIP_ASM
extern char str_LockTex[];

/**
 * Creates a render-target texture: a texture named "LockTex" with no pixels, locked in VRAM.
 *
 * Calls cTextureMan::AddTexture with no data, @p width x @p height, no mips, texel format @p format, no CLUT, VRAM mode 3
 * (allocate now and lock), no copy and a free non-bound id. cPS2GraphicsMan::AddLockedFrameTexture calls it.
 *
 * @param width  width in texels
 * @param height  height in texels
 * @param format  the texel format
 * @return the new texture id
 */
int cTextureMan::AddLockedFrameTexture(int width, int height, int format)
{
    return AddTexture(0, str_LockTex, width, height, 0, format, 0, 0, 3, 0, -1);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", SetNewTextureData__11cTextureManiPviiiiiT2i);
#ifdef SKIP_ASM
extern "C" void dropVramCopy__11cTextureMani(cTextureMan* self, int idx);

/**
 * Replaces the pixels and CLUT of texture @p idx and marks it for re-upload.
 *
 * When @p upload is set, copies @p data over the texture's pixel buffer (+0x1C, size +0x10) and @p clut over its CLUT
 * buffer (+0x20, 4 << bits-per-pixel bytes), each only when given. Then calls cTextureMan::dropVramCopy on the texture. @p width,
 * @p height and the format arguments are not used. cPS2GraphicsMan::SetNewTextureData1 calls it on mTexMan.
 *
 * @param idx  the texture id
 * @param data  the new pixels, or null
 * @param width  not used
 * @param height  not used
 * @param mipCount  not used (the mip count of the caller's overload)
 * @param texelFormat  not used (the texel format)
 * @param clutFormat  not used (the CLUT format)
 * @param clut  the new CLUT, or null
 * @param upload  nonzero to copy the data into the texture's buffers
 */
void cTextureMan::SetNewTextureData(int idx, void* data, int width, int height, int mipCount, int texelFormat,
                                    int clutFormat, void* clut, int upload)
{
    tTexInfo* tex = m_pTexInfo[idx].pTexInfo;
    if (upload != 0) {
        if (data != 0) {
            MEM_copy(tex->mpTexels, data, tex->mSize);
        }
        if (clut != 0) {
            MEM_copy(tex->mCLUTData, clut, 4 << tex->mBPP);
        }
    }
    this->dropVramCopy(idx);
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", LockFrameToTexture__11cTextureManiPPUl);
#ifdef SKIP_ASM
static inline ulong gsSetFrame367DB8(int fbp, int fbw, int psm, int fbmsk)
{
    return (ulong)fbp | ((ulong)fbw << 16) | ((ulong)psm << 24) | ((ulong)fbmsk << 32);
}

/**
 * Appends a GS packet that makes texture @p idx the render target: FRAME_1, SCISSOR_1 and XYOFFSET_1.
 *
 * Writes at *@p pp a DMA cnt tag, a VIF DIRECT code and an A+D GIF tag of three registers: FRAME_1 (0x4C) with the
 * texture's VRAM address (mTexAddr) in pages, width / 64 and pixel format from its TEX0 (mTEX0Bits); SCISSOR_1 (0x40)
 * covering the texture; XYOFFSET_1 (0x18) placing it centred on 2048. Advances *@p pp.
 * cPS2GraphicsMan::LockFrameToTexture calls it.
 *
 * @param idx  the texture id
 * @param pp  the packet cursor, advanced past the 12 words written
 */
void cTextureMan::LockFrameToTexture(int idx, ulong** pp)
{
    tTexInfo* renderTex = m_pTexInfo[idx].pTexInfo;
    ulong* packet = *pp;
    packet[0] = 0x10000005;
    packet[1] = 0;
    packet[2] = (ulong)34816 << 45;
    packet[3] = (ulong)0x50000004 << 32;
    packet[4] = ((ulong)0x10000000 << 32) | 0x8003;
    packet[5] = 0xE;
    packet[6] = gsSetFrame367DB8(renderTex->mTexAddr >> 5, (1 << renderTex->mTEX0Bits.TW) >> 6,
                                 renderTex->mTEX0Bits.PSM, 0);
    packet[7] = 76;
    packet[8] = ((ulong)((1 << renderTex->mTEX0Bits.TW) - 1) << 16)
              | ((ulong)((1 << renderTex->mTEX0Bits.TH) - 1) << 48);
    packet[9] = 0x40;
    packet[10] = (ulong)((0x800 - ((1 << renderTex->mTEX0Bits.TW) >> 1)) << 4) |
            ((ulong)((0x800 - ((1 << renderTex->mTEX0Bits.TH) >> 1)) << 4) << 32);
    packet[11] = 0x18;
    packet += 12;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", ShadowClearLockTexture__11cTextureManiPfPPUl);
#ifdef SKIP_ASM
union sFloatBits7F18 {
    float f;
    int i;
};

/**
 * Appends a GS packet that fills texture @p idx (the current render target) with a flat colour and then shrinks the
 * scissor by a one-pixel border.
 *
 * Writes at *@p pp a DMA cnt tag, a VIF DIRECT code, a GIF tag with PRIM 0x10E (flat sprite), RGBAQ (R, G, B =
 * color[1..3] * 128, A = color[0] * 128, Q = 1) and the two XYZ2 corners of the texture centred on 2048, then an A+D
 * SCISSOR_1 (0x40) from 1 to size - 2. Advances *@p pp. cPS2GraphicsMan::ShadowClearLockTexture calls it.
 *
 * @param idx  the texture id
 * @param color  the fill colour {a, r, g, b} in 0..1
 * @param pp  the packet cursor, advanced past the 14 words written
 */
void cTextureMan::ShadowClearLockTexture(int idx, float* color, ulong** pp)
{
    tTexInfo* renderTex = m_pTexInfo[idx].pTexInfo;
    ulong* packet = *pp;
    sFloatBits7F18 qValue;
    qValue.f = 1.0f;
    packet[0] = 0x10000006;
    packet[1] = 0;
    packet[2] = 0;
    packet[3] = (ulong)0x50000005 << 32;
    packet[4] = ((ulong)0x44000000 << 32) | 1;
    packet[5] = 21776;
    packet[6] = 270;
    packet[7] = (ulong)(int)(color[1] * 128.0f) | ((ulong)(int)(color[2] * 128.0f) << 8) |
           ((ulong)(int)(color[3] * 128.0f) << 16) | ((ulong)(int)(color[0] * 128.0f) << 24) |
           ((ulong)qValue.i << 32);
    packet[8] = (ulong)((0x800 - ((1 << renderTex->mTEX0Bits.TW) >> 1)) << 4) |
           ((ulong)((0x800 - ((1 << renderTex->mTEX0Bits.TH) >> 1)) << 4) << 16) | ((ulong)1 << 32);
    packet[9] = (ulong)((((1 << renderTex->mTEX0Bits.TW) >> 1) + 2049) << 4) |
           ((ulong)((((1 << renderTex->mTEX0Bits.TH) >> 1) + 2049) << 4) << 16) | ((ulong)1 << 32);
    packet[10] = ((ulong)0x10000000 << 32) | 0x8001;
    packet[11] = 0xE;
    {
        ulong hi = ((ulong)((1 << renderTex->mTEX0Bits.TH) - 2) << 48) | (((ulong)1 << 32) | 1);
        packet[12] = ((ulong)((1 << renderTex->mTEX0Bits.TW) - 2) << 16) | hi;
    }
    packet[13] = 0x40;
    packet += 14;
    *pp = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", appendFixedPacketRef__11cTextureManPPUl);
#ifdef SKIP_ASM
/**
 * Appends a DMA ref tag that sends the fixed 0x22-quadword packet cTextureMan::fixedPacket.
 *
 * Writes the tag at *@p pkt and advances it by one quadword. The texture upload builders (cTextureMan::buildPixelUpload, cTextureMan::buildClutUpload)
 * and several draw paths in render/graphicsman and render/lightman end their uploads with it.
 *
 * @param pkt  the DMA packet cursor
 */
// PORT: 64-bit `ulong` DMA tag, pointer packed into the upper word
void cTextureMan::appendFixedPacketRef(ulong** pkt)
{
    (*pkt)[0] = ((ulong)(int)cTextureMan::fixedPacket << 32) | 0x30000022;
    (*pkt)[1] = 0;
    *pkt += 2;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", buildPixelUpload__11cTextureManiPPUlT2);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
typedef int cQuad128_8170 __attribute__((mode(TI)));

struct sBXTex_8170 {
    char pad_0x00[0xC];
    int psm;                // 0xC
    char pad_0x10[0x8];
    int bpp;                // 0x18
    int src;                // 0x1C
    char pad_0x20[0x4];
    int levels;             // 0x24
    int dbp;                // 0x28
    char pad_0x2C[0xC];
    ulong tex0;             // 0x38

    int Width() { return 1 << (int)((tex0 >> 26) & 0xF); }
    int Height() { return 1 << (int)((tex0 >> 30) & 0xF); }
    int BPP() { return bpp; }
};

struct sTexMgr_8170 {
    char pad_0x0[0x8];
    sBXTex_8170* texs[1];   // 0x8
};

template <class T> static inline T Max_8170(T a, T b)
{
    return a >= b ? a : b;
}

/**
 * Builds the GS upload of every mip level of texture @p idx: per level an image transfer of its pixels to VRAM.
 *
 * For levels 0 to the mip count (+0x24) it appends to the @p gif chain a DMA cnt with an A+D GIF tag for BITBLTBUF
 * (0x50: VRAM block, buffer width, format), TRXPOS (0x51), TRXREG (0x52: width x height) and TRXDIR (0x53), an IMAGE
 * GIF tag and a DMA ref to the level's pixels (at least 0x100 bytes), and an A+D TEXFLUSH (0x3F; end of packet on the
 * last level). Each level halves the size and moves the source and VRAM block on (VRAM in page-rounded steps). Texel
 * format GM_TEXEL_INDEX8S is sent as 32-bit at half size, GM_TEXEL_INDEX4S as 32-bit at a quarter, and GM_TEXEL_INDEX8
 * as PSMT8H with a smaller block shift. Ends the @p dma chain with cTextureMan::appendFixedPacketRef. cTextureMan::ensureContextTextures calls it for textures
 * not yet in VRAM.
 *
 * @param self_  the texture manager (this)
 * @param idx  the texture id
 * @param dma  the DMA chain cursor
 * @param gif  the upload chain cursor
 */
// PORT: 64-bit `ulong` GIF/DMA packet words.
void cTextureMan::buildPixelUpload(int idx, ulong** dma, ulong** gif)
{
    sTexMgr_8170* self = (sTexMgr_8170*)this;
    sBXTex_8170* texture = self->texs[idx];
    int psm = texture->psm;
    ulong* dmaCursor = *dma;
    int w = texture->Width();
    int height = texture->Height();
    int fmt = (int)((texture->tex0 >> 20) & 0x3F);
    ulong* gifCursor = *gif;
    int src = texture->src;
    int dbp = texture->dbp;
    int shift = 8;
    if (psm == GM_TEXEL_INDEX8S) {
        fmt = 0;
        w >>= 1;
        height >>= 1;
    } else if (psm == GM_TEXEL_INDEX8) {
        fmt = 27;
        shift = 6;
    } else if (psm == GM_TEXEL_INDEX4S) {
        fmt = 0;
        if (w == height) {
            w >>= 1;
            height >>= 2;
        } else {
            w >>= 2;
            height >>= 1;
        }
    }
    for (int i = 0; i <= texture->levels; i++) {
        int lw = texture->Width() >> i;
        int lh = texture->Height() >> i;
        int size = Max_8170(lw * lh * texture->BPP() / 8, 256);
        int bpp = texture->BPP();
        int pw, ph;
        switch (bpp) {
        case 4:
            pw = 0x80;
            ph = 0x80;
            break;
        case 8:
            pw = 0x80;
            ph = 0x40;
            break;
        case 15:
        case 16:
            pw = 0x40;
            ph = 0x40;
            break;
        case 32:
        default:
            pw = 0x40;
            ph = 0x20;
            break;
        }
        int vram = Max_8170(lw, pw) * Max_8170(lh, ph) * bpp / 8;
        vram += -vram & 0xFF;
        *(cQuad128_8170*)gifCursor = 0x10000006;
        gifCursor[2] = ((ulong)0x10000000 << 32) | 4;
        gifCursor[3] = 0xE;
        gifCursor[4] = ((ulong)dbp << 32) | ((ulong)((w + 63) >> 6) << 48) | ((ulong)fmt << 56);
        gifCursor[5] = 80;
        gifCursor[6] = 0;
        gifCursor[7] = 81;
        gifCursor[8] = w | ((ulong)height << 32);
        gifCursor[9] = 82;
        gifCursor[10] = 0;
        gifCursor[11] = 83;
        int nloop = size >> 4;
        if (nloop < 1) nloop = 1;
        gifCursor[12] = nloop | ((ulong)2 << 58);
        gifCursor[13] = 0;
        int qwc = size >> 4;
        if (qwc < 1) qwc = 1;
        gifCursor[14] = qwc | 0x30000000 | ((ulong)src << 32);
        gifCursor[15] = 0;
        gifCursor[16] = 0x10000002;
        gifCursor[17] = 0;
        gifCursor[18] = i == texture->levels ? ((ulong)0x10000000 << 32) | 0x8001 : ((ulong)0x10000000 << 32) | 1;
        gifCursor[19] = 0xE;
        gifCursor[20] = 0;
        gifCursor[21] = 0x3F;
        src += size;
        dbp += vram >> shift;
        w >>= 1;
        height >>= 1;
        gifCursor += 22;
    }
    ((cTextureMan*)self)->appendFixedPacketRef(&dmaCursor);
    *dma = dmaCursor;
    *gif = gifCursor;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", buildClutUpload__11cTextureManiPPUlT2);
#ifdef SKIP_ASM
struct sPs2UpTex {
    char pad_0x00[0xC];
    unsigned int psm;       // 0xC
    char pad_0x10[0x10];
    int addr;               // 0x20
    char pad_0x24[0x8];
    int dbp;                // 0x2C
};

/**
 * Builds the GS upload of texture @p idx's CLUT: one image transfer into its CLUT block.
 *
 * Appends to the @p gif chain an A+D BITBLTBUF/TRXPOS/TRXREG/TRXDIR set for the CLUT block (+0x2C) as 32-bit, 8 x 2 (16
 * entries, texel formats 11/12) or 16 x 16 (256 entries), an IMAGE GIF tag with a DMA ref to the CLUT (+0x20) and an
 * A+D TEXFLUSH; then ends the @p dma chain with appendFixedPacketRef. ensureContextTextures calls it when the CLUT is
 * not in VRAM. The record is read through sPs2UpTex: the format as unsigned (the 11/12 range test) and the CLUT
 * pointer as an int (the DMA ref).
 *
 * @param idx  the texture id
 * @param dma  the DMA chain cursor
 * @param gif  the upload chain cursor
 */
// PORT: 64-bit `ulong` GIF/DMA packet words.
void cTextureMan::buildClutUpload(int idx, ulong** dma, ulong** gif)
{
    sPs2UpTex* tex = (sPs2UpTex*)m_pTexInfo[idx].pTexInfo;
    ulong* gifCursor = *gif;
    ulong* dmaCursor = *dma;
    int w;
    int height;
    int qwc;
    if (tex->psm - 11 < 2) {
        w = 8;
        height = 2;
        qwc = 0x10;
    } else {
        w = 0x10;
        height = 0x10;
        qwc = 0x40;
    }
    gifCursor[0] = 0x10000006;
    gifCursor[1] = 0;
    gifCursor[2] = ((ulong)0x10000000 << 32) | 4;
    gifCursor[3] = 0xE;
    gifCursor[4] = ((ulong)tex->dbp << 32) | ((ulong)1 << 48);
    gifCursor[5] = 80;
    gifCursor[6] = 0;
    gifCursor[7] = 81;
    gifCursor[8] = w | ((ulong)height << 32);
    gifCursor[9] = 82;
    gifCursor[10] = 0;
    gifCursor[11] = 83;
    gifCursor[12] = qwc | ((ulong)2 << 58);
    gifCursor[13] = 0;
    gifCursor[14] = 0x30000000 | qwc | ((ulong)tex->addr << 32);
    gifCursor[15] = 0;
    gifCursor[16] = 0x10000002;
    gifCursor[17] = 0;
    gifCursor[18] = ((ulong)0x10000000 << 32) | 0x8001;
    gifCursor[19] = 0xE;
    gifCursor[20] = 0;
    gifCursor[21] = 0x3F;
    appendFixedPacketRef(&dmaCursor);
    gifCursor += 22;
    *dma = dmaCursor;
    *gif = gifCursor;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/bxps2tex", ensureContextTextures__11cTextureManiiiPPUlPPv);
#ifdef SKIP_ASM
extern "C" void selectContextTexture__11cTextureManiiPPUl(cTextureMan* self, int idx, int slot, ulong** dma);
extern "C" ulong* claimBuffer__14cPS2ScratchPadUiii(void* ring, unsigned int addr, int size, int flags);
extern "C" void* flushBufferTo__14cPS2ScratchPadPci(void* ring, ulong* p, int a2);

struct sUpNode_8660 {
    int flags;
    int f4[6];
};

struct sUpHeap_8660 {
    char pad_0x0[0x1FF0];
    sUpNode_8660* nodes;    // 0x1FF0
};


struct sUpMgr_8660 {
    char pad_0x0[0x8];
    tTexInfo* texs[0x7D1];   // 0x8
    int state[2];               // 0x1F4C
};

/**
 * Makes sure the textures for GS contexts 1 and 2 are in VRAM (uploading them if needed) and binds them.
 *
 * Does nothing when both ids are negative. For each given texture without a VRAM block (+0x28 < 0) it forgets the
 * context's bound id, allocates a block in the main heap (+0x1F60; +0x4350 with a shift of 2 for GM_TEXEL_INDEX8)
 * protecting the other context's texture, stores the node (+0x30) and address and queues the pixel upload
 * (cTextureMan::buildPixelUpload) in an upload chain opened at *@p gifOut; a CLUT not in VRAM gets a 0x100- or 0x400-byte block (flag
 * 4) and cTextureMan::buildClutUpload. The upload chain is closed into *@p gifOut; when nothing was sent a 1-quadword no-op goes to
 * *@p pp instead. Finally cTextureMan::selectContextTexture emits the register settings for each given texture. The rail/particle batch
 * renderer cPS2DeferManager_buildDmaChains calls it per draw node.
 *
 * @param context1Tex  texture id for context 1 (negative for none)
 * @param context2Tex  texture id for context 2 (negative for none)
 * @param evictLevel  passed to the VRAM allocator as its eviction level (the caller's running draw index)
 * @param pp  the DMA chain cursor
 * @param gifOut  the upload buffer cursor, updated when an upload chain was built
 */
// PORT: 64-bit `ulong` GIF/DMA packet words.
void cTextureMan::ensureContextTextures(int context1Tex, int context2Tex, int evictLevel, ulong** pp, void** gifOut)
{
    ulong* cur = *pp;
    tTexInfo* objs[2];
    if (context1Tex < 0 && context2Tex < 0)
        return;
    objs[0] = context1Tex >= 0 ? ((sUpMgr_8660*)this)->texs[context1Tex] : 0;
    objs[1] = context2Tex >= 0 ? ((sUpMgr_8660*)this)->texs[context2Tex] : 0;
    int sent = 0;
    ulong* gif = 0;
    for (int k = 0; k < 2; k++) {
        int idx = context2Tex;
        if (k == 0)
            idx = context1Tex;
        if (idx < 0)
            continue;
        int other = context1Tex;
        if (k == 0)
            other = context2Tex;
        tTexInfo* texRecord = ((sUpMgr_8660*)this)->texs[idx];
        sUpHeap_8660* heap;
        int shift;
        if (((unsigned int)texRecord->mFormat) == GM_TEXEL_INDEX8) {
            heap = (sUpHeap_8660*)(((char*)this) + 0x4350);
            shift = 2;
        } else {
            heap = (sUpHeap_8660*)(((char*)this) + 0x1F60);
            shift = 0;
        }
        if (texRecord->mTexAddr < 0) {
            ((sUpMgr_8660*)this)->state[k] = -1;
            int n = vramHeap_allocBlock_2(heap, texRecord->mVRAMSize, idx, other, evictLevel, 1);
            sUpNode_8660* nd = &heap->nodes[n];
            int fl = nd->flags;
            texRecord->mTexBlock = n;
            texRecord->mTexAddr = (fl >> 8) << shift;
            if (gif == 0)
                gif = claimBuffer__14cPS2ScratchPadUiii(SPRMan, *(unsigned int*)gifOut, -1, 0);
            buildPixelUpload(idx, &cur, &gif);
            sent = 1;
        }
        if (((int)texRecord->mCLUTData) != 0 && texRecord->mCLUTAddr < 0) {
            mCLUTTex = -1;
            int n = vramHeap_allocBlock_2(mMainHeap, ((unsigned int)texRecord->mFormat) - 11 < 2 ? 0x100 : 0x400, idx,
                other, evictLevel,
                    0);
            int* nodeFlags = &((sUpHeap_8660*)(((char*)this) + 0x1F60))->nodes[n].flags;
            int fl = *nodeFlags | 4;
            *nodeFlags = fl;
            texRecord->mCLUTBlock = n;
            texRecord->mCLUTAddr = fl >> 8;
            if (gif == 0)
                gif = claimBuffer__14cPS2ScratchPadUiii(SPRMan, *(unsigned int*)gifOut, -1, 0);
            buildClutUpload(idx, &cur, &gif);
            sent = 1;
        }
    }
    if (gif != 0)
        *gifOut = flushBufferTo__14cPS2ScratchPadPci(SPRMan, gif, 4);
    if (!sent) {
        cur[0] = 0x10000001;
        cur[1] = 0;
        cur[2] = 0;
        cur[3] = (ulong)34816 << 45;
        cur += 4;
    }
    if (context1Tex >= 0)
        selectContextTexture(context1Tex, 0, &cur);
    if (context2Tex >= 0)
        selectContextTexture(context2Tex, 1, &cur);
    *pp = cur;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", selectContextTexture__11cTextureManiiPPUl);
#ifdef SKIP_ASM
static inline int imax_8970(int a, int b)
{
    return a < b ? b : a;
}

// VRAM bytes of a w x h image: rounded up to whole GS pages, then to 256 bytes
static inline int vramBytes_8970(int w, int h, int bpp)
{
    int pw, ph;
    switch (bpp) {
    case 4:
        pw = 0x80;
        ph = 0x80;
        break;
    case 8:
        pw = 0x80;
        ph = 0x40;
        break;
    case 15:
    case 16:
        pw = 0x40;
        ph = 0x40;
        break;
    case 32:
    default:
        pw = 0x40;
        ph = 0x20;
        break;
    }
    int n = imax_8970(w, pw) * imax_8970(h, ph) * bpp / 8;
    return n + (-n & 0xFF);
}

// TEX0.TW / TEX0.TH of a texture record
static inline int texTW_8970(char* vt)
{
    tTexInfo* t = (tTexInfo*)vt;
    return (t->mTEX0 >> 26) & 0xF;
}

static inline int texTH_8970(char* vt)
{
    tTexInfo* t = (tTexInfo*)vt;
    return (t->mTEX0 >> 30) & 0xF;
}

// VRAM blocks of mip level lv
static inline int levelBlocks_8970(char* vt, int lv, int shift)
{
    tTexInfo* t = (tTexInfo*)vt;
    return vramBytes_8970((1 << texTW_8970(((char*)t))) >> lv, (1 << texTH_8970(((char*)t))) >> lv, t->mBPP) >> shift;
}

/**
 * Appends the GS register settings that select texture @p idx in context @p slot (TEX0, TEX1, MIPTBP1/2), or only the
 * CLUT load when it is already selected.
 *
 * When the context's bound id (+0x1F4C[@p slot]) differs, stores @p idx there and writes a DMA cnt, VIF DIRECT and A+D
 * GIF tag with: for mipmapped textures (+0x24 > 0) MIPTBP1 (0x34/0x35) built from the stored widths (+0x48) and the
 * levels' VRAM blocks, and MIPTBP2 (0x36/0x37, +0x50) when there are 4 or more levels; TEX1 (0x14/0x15, +0x40); and
 * TEX0 (0x06/0x07, +0x38) with the texture's VRAM block and its CLUT block, remembering the texture as the loaded CLUT
 * (+0x1F54) when it has one. When the context already has it but another texture's CLUT is loaded, writes only TEX2
 * (0x16/0x17) with this texture's CLUT. Advances *@p dma. cTextureMan::ensureContextTextures calls it.
 *
 * @param idx  the texture id
 * @param slot  the GS context: 0 for context 1, 1 for context 2
 * @param dma  the DMA chain cursor
 */
// PORT: 64-bit `ulong` GIF/DMA packet words.
void cTextureMan::selectContextTexture(int idx, int slot, ulong** dma)
{
    ulong* packet = *dma;
    int off = slot << 2;
    cTextureMan* bound = (cTextureMan*)((char*)&mBoundTex[0]);
    int* cur = (int*)(((char*)bound) + off);
    if (*cur != idx) {
        *cur = idx;
        tTexInfo* tex = m_pTexInfo[idx].pTexInfo;
        int rTex0, rTex1, rMip1, rMip2;
        if (slot == 0) {
            rTex0 = 6;
            rTex1 = 20;
            rMip1 = 52;
            rMip2 = 54;
        } else {
            rTex0 = 7;
            rTex1 = 21;
            rMip1 = 53;
            rMip2 = 55;
        }
        int shift = tex->mFormat == GM_TEXEL_INDEX8 ? 6 : 8;
        int n;
        if (tex->mNumMips >= 4) {
            n = 4;
        } else {
            n = 2;
            if (tex->mNumMips >= 1)
                n = 3;
        }
        packet[0] = (n + 2) | 0x10000000;
        packet[1] = 0;
        packet[2] = 0;
        unsigned int direct = (n + 1) | 0x50000000;
        packet[3] = (ulong)direct << 32;
        packet[4] = (ulong)(n | 0x8000) | ((ulong)1 << 60);
        packet[5] = 0xE;
        packet += 6;
        if (tex->mNumMips > 0) {
            int tbp1 = tex->mTexAddr + levelBlocks_8970(((char*)tex), 0, shift);
            int tbp2 = tbp1 + levelBlocks_8970(((char*)tex), 1, shift);
            int tbp3 = tbp2 + levelBlocks_8970(((char*)tex), 2, shift);
            packet[0] = tex->mMIPTBP1 | ((ulong)tbp1 | ((ulong)tbp2 << 20) | ((ulong)tbp3 << 40));
            packet[1] = rMip1;
            packet += 2;
            if (tex->mNumMips >= 4) {
                int tbp4 = tbp3 + levelBlocks_8970(((char*)tex), 3, shift);
                int tbp5 = tbp4 + levelBlocks_8970(((char*)tex), 4, shift);
                int tbp6 = tbp5 + levelBlocks_8970(((char*)tex), 5, shift);
                packet[0] = tex->mMIPTBP2 | ((ulong)tbp4 | ((ulong)tbp5 << 20) | ((ulong)tbp6 << 40));
                packet[1] = rMip2;
                packet += 2;
            }
        }
        packet[0] = tex->mTEX1;
        packet[1] = rTex1;
        int caddr = tex->mCLUTAddr;
        int cbp = 0;
        if (caddr >= 0) {
            mCLUTTex = idx;
            cbp = caddr;
        }
        packet[2] = tex->mTEX0 | ((ulong)tex->mTexAddr | ((ulong)cbp << 37));
        packet[3] = rTex0;
        packet += 4;
    } else if (mCLUTTex != idx) {
        tTexInfo* tex = m_pTexInfo[idx].pTexInfo;
        if (tex->mCLUTAddr >= 0) {
            mCLUTTex = idx;
            packet[0] = 0x10000003;
            packet[1] = 0;
            packet[2] = 0;
            packet[3] = (ulong)0x50000002 << 32;
            packet[4] = (ulong)(1 | 0x8000) | ((ulong)1 << 60);
            packet[5] = 0xE;
            packet[6] = tex->mTEX0 | ((ulong)tex->mCLUTAddr << 37);
            packet[7] = slot == 0 ? 22 : 23;
            packet += 8;
        }
    }
    *dma = packet;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", dropVramCopy__11cTextureMani);
#ifdef SKIP_ASM
/**
 * Drops texture @p idx's VRAM copy so it is uploaded again, and forgets the textures bound to the GS contexts.
 *
 * When the texture has a VRAM block (+0x28 not tTexInfo::kNoVRAM), vramHeap_freeTextureBlocks frees its data and CLUT blocks in the
 * main heap (+0x1F60), or the second heap (+0x4350) for GM_TEXEL_INDEX8. Then sets both per-context bound ids (+0x1F4C)
 * and the loaded-CLUT texture (+0x1F54) to -1. cTextureMan::SetNewTextureData calls it after replacing a texture's
 * data.
 *
 * @param idx  the texture id
 */
void cTextureMan::dropVramCopy(int idx)
{
    tTexInfo* tex = m_pTexInfo[idx].pTexInfo;
    if (tex->mTexAddr != tTexInfo::kNoVRAM) {
        if (tex->mFormat != GM_TEXEL_INDEX8) {
            vramHeap_freeTextureBlocks(mMainHeap, idx);
        } else {
            vramHeap_freeTextureBlocks(mTempHeap, idx);
        }
    }
    int unbound = -1;
    int* bound = (int*)(&mBoundTex[0]);
    for (int i = 1; i >= 0; i--) {
        bound[i] = unbound;
    }
    mCLUTTex = -1;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", setTextureFilter__11cTextureManiiiii);
#ifdef SKIP_ASM
/**
 * Sets the filtering fields of texture @p idx's GS TEX1 register value (mTEX1Bits): MMIN, MMAG, L and K.
 *
 * Only those four bit fields change. cPS2GraphicsMan::setTextureFilter calls it on mTexMan.
 *
 * @param idx  the texture id
 * @param mmin  the minification filter (TEX1.MMIN)
 * @param mmag  the magnification filter (TEX1.MMAG)
 * @param lodL  the LOD shift (TEX1.L)
 * @param k  the LOD bias (TEX1.K)
 */
void cTextureMan::setTextureFilter(int idx, int mmin, int mmag, int lodL, int k)
{
    tTexInfo* entry = m_pTexInfo[idx].pTexInfo;
    sGsTex1Reg tex1Reg = entry->mTEX1Bits;
    tex1Reg.L = lodL;
    tex1Reg.K = k;
    tex1Reg.MMIN = mmin;
    tex1Reg.MMAG = mmag;
    entry->mTEX1Bits = tex1Reg;
}
#endif

//100%
INCLUDE_ASM("render/bxps2tex", setTextureFunction__11cTextureManii);
#ifdef SKIP_ASM
/**
 * Sets the texture function (TEX0.TFX: modulate, decal, highlight, highlight 2) of texture @p idx.
 *
 * Changes only that field of the stored TEX0 value (mTEX0Bits); an @p idx of kNoTexID is ignored.
 * cPS2GraphicsMan::setTextureFunction calls it on mTexMan.
 *
 * @param idx  the texture id, or kNoTexID
 * @param tfx  the TFX value (0-3)
 */
void cTextureMan::setTextureFunction(int idx, int tfx)
{
    if (idx != kNoTexID) {
        m_pTexInfo[idx].pTexInfo->mTEX0Bits.TFX = tfx;
    }
}
#endif
