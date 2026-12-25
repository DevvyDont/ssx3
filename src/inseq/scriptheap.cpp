#include "common.h"
#include "replay/frame.h"
#include "ai/rider.h"
#include "inseq/scriptplayerchannel.h"
#include "inseq/scriptheap.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "scripter/scanimmgr.h"

//100%
INCLUDE_ASM("inseq/scriptheap", __11cScriptHeapPci);
#ifdef SKIP_ASM
/**
 * Constructs a script heap over a caller-supplied buffer: the whole buffer becomes one free block.
 *
 * Stores @p pHeap in mpHeap and mpTopFreeBlock, @p heapSize in mHeapSize, and writes the first free block's header:
 * size @p heapSize - 8, no next block. cInSeq::cInSeq builds its heap member with it.
 *
 * @param pHeap  the heap buffer
 * @param heapSize  the buffer size in bytes
 */
cScriptHeap::cScriptHeap(char* pHeap, int heapSize)
{
    tFreeBlock* first = (tFreeBlock*)pHeap;
    mpTopFreeBlock = first;
    mpHeap = pHeap;
    mHeapSize = heapSize;
    first->pNext = 0;
    mpTopFreeBlock->size = heapSize - 0x8;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptheap", AllocMem__11cScriptHeapUi);
#ifdef SKIP_ASM
// First-fit allocation from the heap's free list (8-byte block headers); splits a block that has room to spare.
// PORT: the unit declares it as void*(void*, int); defined under its own name bound to the symbol.
/**
 * Allocates a block from the script heap (first fit).
 *
 * Rounds @p size up to 4 bytes and walks the address-ordered free list (mpTopFreeBlock) for the first block big enough;
 * a block more than 16 bytes larger is split, the remainder staying free. The block is unlinked and gets an 8-byte
 * header (size, next = 0). Likely bug, shared with On Tour: when nothing fits it returns 8 (a null block plus the
 * header size), not 0.
 *
 * @param size  the number of bytes wanted
 * @return the usable memory, just past the block header
 */
void* cScriptHeap::AllocMem(unsigned int size)
{
    size = (size + 3) & ~3;
    tFreeBlock* prev = 0;
    tFreeBlock* block = mpTopFreeBlock;
    tFreeBlock* found = 0;
    unsigned int split = size + 16;
    if (block != 0) {
        do {
            if (block->size >= size) {
                if (split < block->size) {
                    // ORIGINAL-PTR: an allocator carving a byte this: the remainder block starts size + 8 bytes in
                    tFreeBlock* nb = (tFreeBlock*)((char*)block + (size + 8));
                    nb->size = (block->size - size) - 8;
                    nb->pNext = block->pNext;
                    block->pNext = nb;
                    block->size = size;
                }
                found = block;
                if (prev == 0)
                    (mpTopFreeBlock) = found->pNext;
                else
                    prev->pNext = found->pNext;
                block->pNext = 0;
                break;
            }
            prev = block;
            block = block->pNext;
        } while (block != 0);
    }
    return (char*)&found->blockStart;
}
#endif

//100%
INCLUDE_ASM("inseq/scriptheap", cScriptHeap_FreeMem);
#ifdef SKIP_ASM
struct sRcBlock {
    int size;
    sRcBlock* next;
};


/**
 * Returns a block to the script heap, merging it with free neighbours.
 *
 * Does nothing for a null pointer. The block header sits 8 bytes before @p pMem. The block is inserted into the
 * address-ordered free list (mpTopFreeBlock); a free block directly before it absorbs it, and it absorbs a free block
 * directly after it. cScriptMemOp's operator delete (operator_delete1) and the script channel and entity Stop methods free
 * through it.
 *
 * @param pMem           memory returned by cScriptHeap::AllocMem
 */
void cScriptHeap::FreeMem(void* pMem)
{
    if (pMem) {
        // ORIGINAL-PTR: an allocator over a byte heap: headers sit 8 bytes before the memory, blocks are size + 8 long
        sRcBlock* block = (sRcBlock*)((char*)pMem - 8);
        if (!(sRcBlock*)mpTopFreeBlock) {
            mpTopFreeBlock = (tFreeBlock*)block;
            return;
        }
        sRcBlock* prev = 0;
        sRcBlock* cur = (sRcBlock*)mpTopFreeBlock;
        do {
            if (block < cur) {
                int size = block->size + 8;
                if ((sRcBlock*)((char*)block + size) == cur) {
                    block->next = cur->next;
                    block->size = size + cur->size;
                    if (!prev)
                        mpTopFreeBlock = (tFreeBlock*)block;
                    else
                        prev->next = block;
                    return;
                }
                if (!prev) {
                    block->next = (sRcBlock*)mpTopFreeBlock;
                    mpTopFreeBlock = (tFreeBlock*)block;
                } else {
                    block->next = prev->next;
                    prev->next = block;
                }
                return;
            }
            int size = cur->size + 8;
            if ((sRcBlock*)((char*)cur + size) == block) {
                cur->size = size + block->size;
                block = cur;
                cur = block->next;
                block->next = 0;
                if (!prev)
                    mpTopFreeBlock = (tFreeBlock*)cur;
                else
                    prev->next = cur;
            } else {
                prev = cur;
                cur = cur->next;
            }
        } while (cur);
        if (!prev) {
            block->next = (sRcBlock*)mpTopFreeBlock;
            mpTopFreeBlock = (tFreeBlock*)block;
        } else {
            block->next = prev->next;
            prev->next = block;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("inseq/scriptheap", __nw__12cScriptMemOpUiP11cScriptHeap);
#ifdef SKIP_ASM
/**
 * cScriptMemOp's operator new: allocates @p size bytes from script heap @p heap, with the heap pointer stored in front
 * so the block can be freed alone.
 *
 * Takes size + kScriptHeapPointerSize bytes from the heap (AllocMem), stores @p heap in the first word and returns the
 * memory after that header. cScriptMemOp's operator delete (operator_delete1) is the matching free; operator new[]
 * (operator_new_array) forwards to it.
 *
 * @param size  the number of bytes wanted
 * @param heap  the script heap to allocate from
 * @return the usable memory, just past the stored heap pointer
 */
void* cScriptMemOp::operator new(unsigned int size, cScriptHeap* heap)
{
    char* heapBlock = (char*)heap->AllocMem(size + kScriptHeapPointerSize);
    *(cScriptHeap**)heapBlock = heap;
    return heapBlock + kScriptHeapPointerSize;
}
#endif

//99.29%
INCLUDE_ASM("inseq/scriptheap", operator_new_array__FPv);
#ifdef SKIP_ASM
/**
 * The script heap's operator new[]: allocates script heap memory through cScriptMemOp's operator new
 * (cScriptMemOp::operator new).
 *
 * cScriptPlayerMain::~cScriptPlayerMain uses it for its entity player array.
 *
 * @param size  the number of bytes wanted
 * @param heap  the script heap to allocate from
 * @return the allocated memory
 */
void* operator_new_array(unsigned int size, cScriptHeap* heap)
{
    return cScriptMemOp::operator new(size, heap);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptheap", operator_delete1);
#ifdef SKIP_ASM
/**
 * cScriptMemOp's operator delete: frees memory from its operator new (cScriptMemOp::operator new) by stepping back over
 * the stored heap pointer and returning the block to that script heap.
 *
 * Reads the cScriptHeap pointer kScriptHeapPointerSize bytes before @p userBlock and calls cScriptHeap_FreeMem on it
 * with the block start. The script channel and entity destructors free themselves through it. (The unit also declares
 * operator_delete1 as a C function returning void* for its forwarding helpers.)
 *
 * @param userBlock  the memory cScriptMemOp::operator new returned
 */
void cScriptMemOp::operator delete(void* userBlock)
{
    char* userBytes = (char*)userBlock;
    char* allocBase = userBytes - kScriptHeapPointerSize;
    (*(cScriptHeap**)allocBase)->FreeMem(allocBase);
}
#endif


//99.29%
INCLUDE_ASM("inseq/scriptheap", operator_delete_array__FPv);
#ifdef SKIP_ASM
/**
 * Frees script heap memory by forwarding to operator_delete1.
 *
 * cScriptPlayerMain::DeInit frees its entity player array (allocated with operator_new_array) through it.
 */
void operator_delete_array(void* self)
{
    operator_delete1(self);
}
#endif

//100%
INCLUDE_ASM("inseq/scriptheap", func_00272530);
#ifdef SKIP_ASM
/**
 * Frees script heap memory by forwarding @p mem to operator_delete1.
 *
 * @param mem  the memory cScriptMemOp::operator new returned
 */
extern "C" void func_00272530(void *mem) {
    operator_delete1(mem);
}
#endif
//100%
INCLUDE_ASM("inseq/scriptheap", func_00272550);
#ifdef SKIP_ASM
/**
 * Frees script heap memory by forwarding @p userBlock to operator_delete1.
 *
 * @param userBlock  the memory cScriptMemOp::operator new returned
 */
extern "C" void func_00272550(void *userBlock) {
    operator_delete1(userBlock);
}
#endif
