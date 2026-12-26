#include "common.h"
#include "world/chunkresolve.h"
#include "bx/appman.h"
#include "render/ps2graphicsman.h"
#include "world/worldview.h"
#include "world/worldcache.h"
#include "world/patchrecord.h"
#include "bx/bxstring.h"
#include "pc_hook.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "world/streamman.h"

//100%
INCLUDE_ASM("world/worldcache", init__20cWorldBlockAllocatorUiUi);
#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

/**
 * Sets up a world block allocator with a fixed number of equal-sized memory blocks.
 *
 * Allocates the block descriptors as "WORLD BLOCK ARRAY" and each block's memory as "WORLD MEMBLOCK" (type
 * 0x25000000, 128-byte aligned), marks every block unused and chains them all into the free list. The world memory
 * manager makes three: 2 blocks of 16 KB, none of 32 KB, and 53 of 128 KB.
 *
 * @param count      number of blocks
 * @param blockSize  size of each block in bytes
 */
void cWorldBlockAllocator::init(unsigned int count, unsigned int blockSize)
{
    m_uiBlockSize = blockSize;
    m_uiTotalBlocks = count;
    m_uiNumFreeBlocks = count;
    m_pBlockArray = new ("WORLD BLOCK ARRAY", 0x20000000, 0) tWorldMemBlock[count];
    unsigned int i;
    for (i = 0; i < m_uiTotalBlocks; i++) {
        m_pBlockArray[i].bActive = 0;
        m_pBlockArray[i].iBaseSize = m_uiBlockSize;
        m_pBlockArray[i].iOffset = 0;
        m_pBlockArray[i].iPad = 0;
        m_pBlockArray[i].pBaseMem = new ("WORLD MEMBLOCK", 0x25000000, 0) char[m_uiBlockSize];
        m_pBlockArray[i].pNext = (i < m_uiTotalBlocks - 1) ? &m_pBlockArray[i + 1] : 0;
    }
    m_pFreeBlocks = m_pBlockArray;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", _$_20cWorldBlockAllocator);
#ifdef SKIP_ASM
/**
 * Destroys a cWorldBlockAllocator: frees each block's memory (pBaseMem of the m_uiTotalBlocks entries of
 * m_pBlockArray), then the array.
 */
cWorldBlockAllocator::~cWorldBlockAllocator()
{
    for (unsigned int i = 0; i < m_uiTotalBlocks; i++) {
        if (m_pBlockArray[i].pBaseMem != 0) {
            cMemMan_free(m_pBlockArray[i].pBaseMem);
        }
    }
    if (m_pBlockArray != 0) {
        cMemMan_free(m_pBlockArray);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", getFreeBlock__20cWorldBlockAllocator);
#ifdef SKIP_ASM
/**
 * Takes a block from the pool's free list: pops m_pFreeBlocks, decrements m_uiNumFreeBlocks and sets the block's
 * bActive.
 *
 * There is no check for an empty free list.
 *
 * @return the tWorldMemBlock
 */
void* cWorldBlockAllocator::getFreeBlock()
{
    tWorldMemBlock* item = m_pFreeBlocks;
    m_pFreeBlocks = item->pNext;
    m_uiNumFreeBlocks -= 1;
    item->bActive = 1;
    return ((void*)item);
}
#endif

//100%
INCLUDE_ASM("world/worldcache", releaseBlock__20cWorldBlockAllocatorP14tWorldMemBlock);
#ifdef SKIP_ASM
/**
 * Returns a block to the pool's free list: clears its bActive, pushes it on m_pFreeBlocks and increments
 * m_uiNumFreeBlocks.
 *
 * @param vitem  the tWorldMemBlock
 */
void cWorldBlockAllocator::releaseBlock(tWorldMemBlock* vitem)
{
    tWorldMemBlock* item = vitem;
    item->bActive = 0;
    item->pNext = m_pFreeBlocks;
    m_pFreeBlocks = item;
    m_uiNumFreeBlocks += 1;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", __22cSectionBlockAllocatorP20cWorldBlockAllocatorUi);
#ifdef SKIP_ASM
/**
 * Constructs a cSectionBlockAllocator: stores the pool (@p allocator) and the section id (@p sectionId) and clears m_uiNumBlocks,
 * m_pAllocBlocks and m_pMRUBlock.
 *
 * @param allocator  the cWorldBlockAllocator to take blocks from
 * @param sectionId  the section id
 */
cSectionBlockAllocator::cSectionBlockAllocator(cWorldBlockAllocator* allocator, unsigned int sectionId)
{
    m_uiSectionID = sectionId;
    m_pBlockAllocator = allocator;
    m_uiNumBlocks = 0;
    m_pAllocBlocks = 0;
    m_pMRUBlock = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", _$_22cSectionBlockAllocator);
#ifdef SKIP_ASM
extern "C" void releaseBlocks__22cSectionBlockAllocator(cSectionBlockAllocator* self);

/**
 * Destroys a cSectionBlockAllocator: returns its blocks (cSectionBlockAllocator::releaseBlocks) and deletes it when bit 0 of g++'s delete flag is set.
 */
cSectionBlockAllocator::~cSectionBlockAllocator()
{
    releaseBlocks();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", releaseBlocks__22cSectionBlockAllocator);
#ifdef SKIP_ASM
void cWorldBlockAllocator_releaseBlock(void* self, void* item) __asm__("releaseBlock__20cWorldBlockAllocatorP14tWorldMemBlock");

/**
 * Returns all of a section arena's blocks to its pool (cWorldBlockAllocator::releaseBlock), counting m_uiNumBlocks
 * down.
 *
 * m_pAllocBlocks ends up null; m_pMRUBlock is not cleared.
 */
void cSectionBlockAllocator::releaseBlocks()
{
    if (m_pAllocBlocks != 0) {
        void* next;
        do {
            tWorldMemBlock* item = m_pAllocBlocks;
            next = (void*)item->pNext;
            cWorldBlockAllocator_releaseBlock(*(void**)this, item);
            m_pAllocBlocks = (tWorldMemBlock*)next;
            m_uiNumBlocks = (int)m_uiNumBlocks - 1;
        } while (next != 0);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", allocate__22cSectionBlockAllocatoriUi);
#ifdef SKIP_ASM
static inline void NewBlock_7878(cSectionBlockAllocator* self)
{
    tWorldMemBlock* b = (tWorldMemBlock*)self->m_pBlockAllocator->getFreeBlock();
    b->iOffset = 0;
    b->iPad = 0;
    b->pNext = (self->m_pAllocBlocks);
    *(tWorldMemBlock**)&self->m_pAllocBlocks = b;
    *(tWorldMemBlock**)&self->m_pMRUBlock = b;
    self->m_uiNumBlocks++;
}

/**
 * Allocates @p size bytes from a section's arena, taking a new block from its pool when no block has room.
 *
 * The alignment is 4 << ((flags >> 24) & 0xF). The most recently used block (m_pMRUBlock) is tried first, then (with
 * two or more blocks) every other block on m_pAllocBlocks; a block fits only when offset + padding + size is strictly
 * below iBaseSize, and the padding is added to its iPad. Otherwise cWorldBlockAllocator::getFreeBlock gives a new block, pushed on the list
 * and made the MRU, and the allocation starts at its base. Nothing checks that @p size fits in an empty block or that
 * the pool has a free block.
 *
 * @param size  the bytes wanted
 * @param flags  bits 24-27 select the alignment
 * @return the memory
 */
char* cSectionBlockAllocator::allocate(int size, unsigned int flags)
{
    if (m_uiNumBlocks == 0)
        NewBlock_7878(this);
    tWorldMemBlock* first = (m_pMRUBlock);
    int align = 4 << ((flags >> 24) & 0xF);
    int pos = first->iOffset;
    int rem = pos % align;
    int alignPad = 0;
    if (rem)
        alignPad = align - rem;
    if (pos + alignPad + size < first->iBaseSize)
    {
        first->iOffset = pos + (alignPad + size);
        char* allocPtr = first->pBaseMem + pos;
        allocPtr += alignPad;
        m_pMRUBlock->iPad += alignPad;
        return allocPtr;
    }
    if (m_uiNumBlocks >= 2)
    {
        m_pMRUBlock = m_pAllocBlocks;
        if ((m_pMRUBlock))
        {
            do
            {
                tWorldMemBlock* block = (m_pMRUBlock);
                if (block != first)
                {
                    int bpos = block->iOffset;
                    rem = bpos % align;
                    alignPad = 0;
                    if (rem)
                        alignPad = align - rem;
                    if (bpos + alignPad + size < block->iBaseSize)
                    {
                        block->iOffset = bpos + (alignPad + size);
                        char* allocPtr = block->pBaseMem + bpos;
                        allocPtr += alignPad;
                        m_pMRUBlock->iPad += alignPad;
                        return allocPtr;
                    }
                }
                m_pMRUBlock = m_pMRUBlock->pNext;
            } while ((m_pMRUBlock));
        }
    }
    NewBlock_7878(this);
    m_pMRUBlock->iOffset += size;
    return m_pMRUBlock->pBaseMem;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", __15cWorldMemoryMan);
#ifdef SKIP_ASM
struct cWorldMemoryMan_cWorldMemoryMan_sCfg {
    int id;
    int count;     // blocks in the pool (e.g. 53)
    int blockSize; // bytes per block (e.g. 128 KB)
};
extern cWorldMemoryMan_cWorldMemoryMan_sCfg cWorldMemoryMan_m_BlockMemType[];

/**
 * Constructs the world memory manager: three block allocators sized from cWorldMemoryMan_m_BlockMemType and 64 empty section
 * allocators.
 */
cWorldMemoryMan::cWorldMemoryMan()
{
    ((cWorldBlockAllocator*)this)->init(cWorldMemoryMan_m_BlockMemType[0].count, cWorldMemoryMan_m_BlockMemType[0].blockSize);
    m_BlockAllocator[1].init(cWorldMemoryMan_m_BlockMemType[1].count, cWorldMemoryMan_m_BlockMemType[1].blockSize);
    m_BlockAllocator[2].init(cWorldMemoryMan_m_BlockMemType[2].count, cWorldMemoryMan_m_BlockMemType[2].blockSize);
    int i;
    for (i = 63; i >= 0; i--) {
        ((int*)&m_pSectionAllocator)[i] = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", _$_15cWorldMemoryMan);
#ifdef SKIP_ASM
/**
 * Destroys the world memory manager: its three block allocators (m_BlockAllocator) are destroyed, last to first.
 */
cWorldMemoryMan::~cWorldMemoryMan()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", cWorldMemoryMan_activateSectionMem);
#ifdef SKIP_ASM
/**
 * Gives a world section its own "Section Allocator" drawing from one of the three block allocators.
 *
 * @param index  the section ID (On Tour uiSectionID)
 * @param section  despite the name, the block memory type that picks the allocator (On Tour
 *                 eWorldBlockMemType
 * blocktype)
 */
// PORT: the section pointer is passed as int (the callee's mangled name is __FPvii).
void cWorldMemoryMan::activateSectionMem(unsigned int index, int section)
{
    void** mem = (void**)&m_pSectionAllocator;
    void** slot = &mem[index];
    *slot = new ("Section Allocator", 0x20000000, 0) cSectionBlockAllocator(&m_BlockAllocator[section], index);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", deactivateSectionMem__15cWorldMemoryManUi);
#ifdef SKIP_ASM
/**
 * Destroys the arena of section @p i (cSectionBlockAllocator::~cSectionBlockAllocator with 3) and clears its m_pSectionAllocator slot.
 *
 * @param i  the section id
 */
void cWorldMemoryMan::deactivateSectionMem(unsigned int i)
{
    cSectionBlockAllocator** base = &m_pSectionAllocator[0];
    cSectionBlockAllocator** slot = base + i;
    delete *slot;
    *slot = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", __9cHullPagePUs);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.

/**
 * Constructs a hull page for a BSP hull's data, with an empty entry table sized by the hull's first word
 * ("cHullPage Entries").
 *
 * @param data  the hull data (On Tour const tBxBSPHull* pBSPHull)
 */
cHullPage::cHullPage(unsigned short* data)
{
    *(unsigned short**)this = data;
    unsigned short n = *data;
    m_uiCurrentPageEntry = 0;
    m_uiNumPageEntry = (unsigned int)n;
    m_pPageEntries = (tPageEntry*)operator_new(n * 4, "cHullPage Entries", 0x20000000, 0);
}
#endif

//100%
INCLUDE_ASM("world/worldcache", _$_9cHullPage);
#ifdef SKIP_ASM
/**
 * Destroys a cHullPage: sets m_uiNumPageEntry to 0, frees m_pPageEntries and deletes the page when bit 0 of g++'s
 * delete flag is set.
 */
cHullPage::~cHullPage()
{
    m_uiNumPageEntry = 0;
    if (m_pPageEntries != 0) {
        cMemMan_free(m_pPageEntries);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", __16cWorldCacheTablePv);
#ifdef SKIP_ASM
struct sWCTEntry {
    int* ptr;
    int count;
};

struct sWCTable {
    int* pool;
    sWCTEntry entries[28];
    short* sizes;
};

/**
 * Constructs a world cache table with 28 slot lists carved out of one pool.
 *
 * Reads the 28 list lengths from @p data, allocates one zeroed int pool of their total size named
 * "WorldCacheTableMem", and points every non-empty list at its slice of the pool.
 *
 * @param data   28 shorts giving each list's length (from the world data header); kept by the table
 */
cWorldCacheTable::cWorldCacheTable(void* data)
{
    sWCTable* self = (sWCTable*)this;
    self->sizes = (short*)data;
    memset(self->entries, 0, sizeof(self->entries));
    int total = 0;
    for (int i = 0; i < 28; i++) {
        int n = self->sizes[i];
        self->entries[i].count = n;
        total += n;
    }
    self->pool = new ("WorldCacheTableMem", 0, 0) int[total];
    memset(self->pool, 0, total * 4);
    int off = 0;
    int* pool = self->pool;
    for (int j = 0; j < 28; j++) {
        if (self->entries[j].count != 0) {
            self->entries[j].ptr = pool + off;
            off += self->entries[j].count;
        }
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", _$_16cWorldCacheTable);
#ifdef SKIP_ASM
/**
 * Destroys a cWorldCacheTable: frees m_pCacheTableMem and deletes the table when bit 0 of g++'s delete flag is set.
 */
cWorldCacheTable::~cWorldCacheTable()
{
    if (*(void**)this != 0) {
        cMemMan_free(*(void**)this);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", __11cWorldCache);
#ifdef SKIP_ASM
/**
 * Constructs the world cache with its world view and stream manager (members), nothing loaded, and a touch-stale age
 * of 0.1 s.
 *
 * @return @p self
 */
cWorldCache::cWorldCache()
{
    cAppMan* app = cAppMan_TheAppMan;
    mp_DataHeader = 0;
    m_uiNumHullPage = 0;
    mp_ChunkResolve = 0;
    m_pWorldMemMan = 0;
    m_pSharedCacheTable = 0;
    m_pSectionCacheTable = 0;
    m_iTouchStaleAge = (int)((float)app->TimerHz * 0.1f);
}
#endif

//100%
INCLUDE_ASM("world/worldcache", _$_11cWorldCache);
#ifdef SKIP_ASM
extern "C" void purge__11cWorldCache(cWorldCache* self);

/**
 * Destroys the world cache: purges it; the embedded stream manager and world view are then destroyed.
 */
cWorldCache::~cWorldCache()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("world/worldcache", purge__11cWorldCache);
#ifdef SKIP_ASM
extern "C" void resetPageMap__11cWorldCache(cWorldCache* self);
extern "C" void deactivateSectionMem__11cWorldCacheUi(cWorldCache* self, int i);




/**
 * Unloads everything the world cache holds: pages, chunk resolver, cache tables, active sections, header and
 * memory manager.
 *
 */
void cWorldCache::purge()
{
    cWorldCache* self = this;
    self->resetPageMap();
    delete self->mp_ChunkResolve;
    delete (cWorldCacheTable*)((int*)self->m_pSharedCacheTable);
    if (((void*)self->m_pSectionCacheTable) != 0) {
        unsigned int i;
        for (i = 0; i < (self->mp_DataHeader)->m_uiNumSections; i++) {
            if (self->m_WorldView.isSectionUnLoaded(i) == 0) {
                self->deactivateSectionMem(i);
            }
        }
        if (((void*)self->m_pSectionCacheTable) != 0) {
            cMemMan_free(((void*)self->m_pSectionCacheTable));
        }
    }
    if ((self->mp_DataHeader) != 0) {
        cMemMan_free((self->mp_DataHeader));
    }
    delete self->m_pWorldMemMan;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", reset__11cWorldCache);
#ifdef SKIP_ASM
/**
 * Purges the world cache, then clears its data header, hull page count and chunk resolver pointer.
 *
 * cWorldCache::purge() deletes the chunk resolver and the cache tables; reset then zeroes mp_DataHeader,
 * m_uiNumHullPage and mp_ChunkResolve.
 */
void cWorldCache::reset()
{
    purge();
    mp_DataHeader = 0;
    m_uiNumHullPage = (unsigned int)0;
    mp_ChunkResolve = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", init__11cWorldCachePCcPQ24nash4Nash);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" void* FILE_load(const char* name, int flags);
extern "C" int cStreamMan_init(void* self, const char* name, void* owner);
extern "C" void initPageMap__11cWorldCache(cWorldCache* self);




/**
 * Loads a world's stream-data header (.sdb) and sets up its memory, cache tables, chunk resolver, streaming
 * and view.
 *
 * @param name  the world's base file name (On Tour baseFileName)
 * @param pNash  the overlap system the chunk resolver uses (On Tour Nash*)
 * @return nonzero when the stream manager and the world view started, otherwise 0
 */
int cWorldCache::init(const char* name, nash::Nash* pNash)
{
    m_pWorldMemMan = new ("WORLD MEMMAN", 0, 0) cWorldMemoryMan;
    *(void**)this = FILE_load(("|" + cBXString(name) + ".sdb").Str, 0x2000000);
    tStreamDataHeader* hdr = mp_DataHeader;
    hdr->m_pSection = (struct tBxSection*)&hdr[1]; // the section records follow the 0x50-byte header
    m_pSharedCacheTable = new ("SharedTable", 0, 0) cWorldCacheTable(&mp_DataHeader->m_iTable[0]);
    m_pSectionCacheTable = (cWorldCacheTable**)((void**)operator_new((int)mp_DataHeader->m_uiNumSections * 4,
            "SectionTables", 0, 0));
    for (unsigned int i = 0; i < mp_DataHeader->m_uiNumSections; i++)
        m_pSectionCacheTable[i] = 0;
    cChunkResolve* resolver = (cChunkResolve*)cChunkResolve_construct();
    mp_ChunkResolve = resolver;
    resolver->init(pNash);
    if (cStreamMan_init((char*)&m_StreamMan, name, this) == 0)
        return 0;
    int viewOk = m_WorldView.init(mp_DataHeader, this);
    if (viewOk == 0)
        return 0;
    initPageMap();
    return viewOk;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", cWorldCache_activateSectionMem);
#ifdef SKIP_ASM
// cWorldCacheTable built by a new-expression: its constructor and cMemMan_alloc as the operator new.
struct cWorldCacheTableNew : cWorldCacheTable {
    cWorldCacheTableNew(short* table) __asm__("__16cWorldCacheTablePv");
    void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
};

/**
 * Activates a world section's memory: its section allocator and a "SectionTable" cache table from its header
 * entry.
 *
 * @param i  the section ID (On Tour uiSectionID)
 * @param section  despite the name, the block memory type (On Tour eWorldBlockMemType blocktype)
 */
void cWorldCache::activateSectionMem(unsigned int i, int section)
{
    m_pWorldMemMan->activateSectionMem(i, section);
    m_pSectionCacheTable[i] = new ("SectionTable", 0, 0)
        cWorldCacheTableNew(&mp_DataHeader->m_pSection[i].m_iTable[0]);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("world/worldcache", deactivateSectionMem__11cWorldCacheUi);
#ifdef SKIP_ASM
/**
 * Releases a world section's allocator and deletes its cache table.
 *
 * @param i  the section ID (On Tour uiSectionID)
 */
void cWorldCache::deactivateSectionMem(unsigned int i)
{
    m_pWorldMemMan->deactivateSectionMem(i);
    int* sectionTable = ((int*)m_pSectionCacheTable[i]);
    delete (cWorldCacheTable*)sectionTable;
    m_pSectionCacheTable[i] = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", update__11cWorldCache);
#ifdef SKIP_ASM
extern "C" void updatePages__11cWorldCache(cWorldCache* self);

/**
 * Runs the world cache's per-frame update.
 *
 * Updates the world view (offset 0x10), the cache pages, then the stream manager (offset 0x300) with
 * cStreamMan::update().
 */
void cWorldCache::update()
{
    m_WorldView.update();
    if (PC_HOOK_HANDLED(world_pages, this)) { // PC: a re-simulated tick skips the page work (pc/net/rollback.cpp)
        return;
    }
    updatePages();
    m_StreamMan.update();
}
#endif

//100%
INCLUDE_ASM("world/worldcache", initPageMap__11cWorldCache);
#ifdef SKIP_ASM
/**
 * Clears the world cache's page map, sizing it from the world view.
 *
 * Stores the view's page count (cWorldView::getNumHull, a word of the view's header) in m_uiNumHullPage and zeroes
 * the six words of each m_HullPages entry.
 */
void cWorldCache::initPageMap()
{
    unsigned int i;
    m_uiNumHullPage = m_WorldView.getNumHull();
    for (i = 0; i < m_uiNumHullPage; i++) {
        m_HullPages[i].m_State = 0;
        m_HullPages[i].m_bLock = 0;
        m_HullPages[i].mp_Page = 0;
        m_HullPages[i].m_iTouchTick = 0;
        m_HullPages[i].m_iRenderTick = 0;
        m_HullPages[i].m_fPriority = 0;
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", resetPageMap__11cWorldCache);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cancelStreamRequest__10cStreamMan(void* p, int i);
extern "C" void purgePage__11cWorldCacheUi(cWorldCache* self, int i);

/**
 * Empties every hull page: cancels pages being streamed, purges loaded ones, and clears each entry.
 *
 */
void cWorldCache::resetPageMap()
{
    unsigned int i;
    for (i = 0; i < m_uiNumHullPage; i++) {
        switch (m_HullPages[i].m_State) {
        case kHullPage_Empty:
        case kHullPage_Queued:
            break;
        case kHullPage_Loading:
            cancelStreamRequest__10cStreamMan(&m_StreamMan, i);
            m_HullPages[i].m_State = kHullPage_InActive;
            purgePage(i);
            break;
        case kHullPage_Active:
        case kHullPage_InActive:
            m_HullPages[i].m_State = kHullPage_InActive;
            purgePage(i);
            break;
        }
        m_HullPages[i].m_State = kHullPage_Empty;
        m_HullPages[i].mp_Page = 0;
        m_HullPages[i].m_bLock = 0;
        m_HullPages[i].m_iTouchTick = 0;
        m_HullPages[i].m_iRenderTick = 0;
        m_HullPages[i].m_fPriority = 0;
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", touchPage__11cWorldCacheUif);
#ifdef SKIP_ASM
/**
 * Marks hull page @p i as wanted: stores the app tick (cAppMan_TheAppMan + 0x1C) in m_iTouchTick and @p priority in
 * m_fPriority, clears m_bLock and moves Empty to Queued and InActive back to Active.
 *
 * @param i  the hull page
 * @param priority  the page's priority
 */
void cWorldCache::touchPage(unsigned int i, float priority)
{
    m_HullPages[i].m_iTouchTick = cAppMan_TheAppMan->Tick;
    m_HullPages[i].m_fPriority = priority;
    m_HullPages[i].m_bLock = 0;
    switch (m_HullPages[i].m_State) {
    case kHullPage_Empty:
        m_HullPages[i].m_State = kHullPage_Queued;
        break;
    case kHullPage_Queued:
    case kHullPage_Loading:
    case kHullPage_Active:
        break;
    case kHullPage_InActive:
        m_HullPages[i].m_State = kHullPage_Active;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", flushPage__11cWorldCacheUi);
#ifdef SKIP_ASM
// Its callers declare the id unsigned short (cWorldView::recursiveFlushPages); the body never masks it.
/**
 * Lets hull page @p i expire: clears m_bLock and backdates m_iTouchTick to the app tick minus m_iTouchStaleAge.
 *
 * @param i  the hull page
 */
void cWorldCache::flushPage(unsigned int i)
{
    m_HullPages[i].m_bLock = 0;
    m_HullPages[i].m_iTouchTick = cAppMan_TheAppMan->Tick - m_iTouchStaleAge;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", setPageLock__11cWorldCacheUib);
#ifdef SKIP_ASM
/**
 * Sets hull page @p hullPage's m_bLock to @p lock.
 *
 * @param hullPage  the hull page
 * @param lock  the lock flag
 */
void cWorldCache::setPageLock(unsigned int hullPage, bool lock)
{
    m_HullPages[hullPage].m_bLock = lock;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", isPageLocked__11cWorldCachei);
#ifdef SKIP_ASM
/**
 * Returns hull page @p hullPage's m_bLock.
 *
 * @param hullPage  the hull page
 * @return the lock flag
 */
int cWorldCache::isPageLocked(int hullPage)
{
    return m_HullPages[hullPage].m_bLock;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", purgePage__11cWorldCacheUi);
#ifdef SKIP_ASM
/**
 * Unloads a hull page: releases every stream resource it references (cWorldCache_removeBxStreamData), then deletes its list.
 *
 * @param cell  the page index (On Tour uiHullPage)
 */
// Unloads a cache cell: reports each referenced object (kind, handle) to cWorldCache_removeBxStreamData, then frees the list.
void cWorldCache::purgePage(unsigned int cell)
{
    cHullPage* list = m_HullPages[cell].mp_Page;
    tResourceID resHandle;
    for (int i = ((int)list->m_uiCurrentPageEntry) - 1; i >= 0; i--) {
        resHandle.m_bfRID.m_uiSectionID = (list->m_pPageEntries)[i].m_uiSectionID;
        resHandle.m_bfRID.m_uiUID = (list->m_pPageEntries)[i].m_uiGUID;
        removeBxStreamData(cell, (list->m_pPageEntries)[i].m_uiType, resHandle);
    }
    delete m_HullPages[cell].mp_Page;
    m_HullPages[cell].mp_Page = 0;
    m_HullPages[cell].m_State = 0;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", isPageLoaded__11cWorldCacheUi);
#ifdef SKIP_ASM
/**
 * Tells whether a hull page is loaded (kHullPage_Active).
 *
 * @param uiHullPage  the page index (On Tour uiHullPage)
 * @return true when loaded, otherwise false
 */
bool cWorldCache::isPageLoaded(unsigned int uiHullPage)
{
    return m_HullPages[uiHullPage].m_State == kHullPage_Active;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", isPageEmpty__11cWorldCacheUi);
#ifdef SKIP_ASM
/**
 * Tells whether a hull page is empty (kHullPage_Empty).
 *
 * @param uiHullPage  the page index (On Tour uiHullPage)
 * @return true when empty, otherwise false
 */
bool cWorldCache::isPageEmpty(unsigned int uiHullPage)
{
    return m_HullPages[uiHullPage].m_State == kHullPage_Empty;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", signalPageLoadComplete__11cWorldCacheUi);
#ifdef SKIP_ASM
/**
 * Marks a hull page as loaded (state 3).
 *
 * @param uiHullPage  the page index (On Tour uiHullPage)
 */
void cWorldCache::signalPageLoadComplete(unsigned int uiHullPage)
{
    m_HullPages[uiHullPage].m_State = 3;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", updatePages__11cWorldCache);
#ifdef SKIP_ASM
// PORT: g++ 2.95 new-expression; the ctor and the tagged allocator are bound to their symbols by asm label.
struct cHullPageNew : cHullPage {
    cHullPageNew(const tBxBSPHull* hull) __asm__("__9cHullPagePUs");
    void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
};

static inline int Frame_8668()
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    return ps2GraphicsMan->getCurrentFrameCount();
}

/**
 * Ages the hull pages and starts streaming the highest-priority requested page when the stream manager is
 * free.
 *
 * Page states: 0 empty, 1 requested, 2 streaming, 3 loaded, 4 being purged. Unlocked pages untouched for the
 * stale
 * age drop their request or start purging; a purge completes 5 frames later.
 */
void cWorldCache::updatePages()
{
    int now = cAppMan_TheAppMan->Tick;
    int best = -1;
    float bestPri = -1.0f;
    for (unsigned int i = 0; i < m_uiNumHullPage; i++)
    {
        int st = m_HullPages[i].m_State;
        if (st == kHullPage_Empty)
            continue;
        int expired = 0;
        if (m_HullPages[i].m_bLock == 0 && now - m_HullPages[i].m_iTouchTick >= m_iTouchStaleAge)
            expired = 1;
        switch (st)
        {
        case kHullPage_Loading:
            break;
        case kHullPage_Queued:
            if (expired)
            {
                m_HullPages[i].m_State = kHullPage_Empty;
                break;
            }
            if (m_HullPages[i].m_fPriority > bestPri)
            {
                bestPri = m_HullPages[i].m_fPriority;
                best = i;
            }
            break;
        case kHullPage_Active:
            if (!expired)
                break;
            m_HullPages[i].m_State = kHullPage_InActive;
            m_HullPages[i].m_iRenderTick = Frame_8668();
            break;
        case kHullPage_InActive:
            if (Frame_8668() - m_HullPages[i].m_iRenderTick < 5)
                break;
            purgePage(i);
            m_HullPages[i].m_State = kHullPage_Empty;
            break;
        }
    }
    if (best < 0)
        return;
    cStreamMan* mgr = &m_StreamMan;
    if (m_StreamMan.m_bActive != 0)
        return;
    tBxBSPHull* hull = (tBxBSPHull*)m_WorldView.getHull(best);
    m_HullPages[best].mp_Page = new ("cHullPage", 0x20000000, 0) cHullPageNew(hull);
    mgr->addStreamRequest(best, hull->m_uiNumChunk, hull->m_iStreamOffset);
    m_HullPages[best].m_State = kHullPage_Loading;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", flushInActivePages__11cWorldCache);
#ifdef SKIP_ASM
/**
 * Frees the hull pages that have gone stale.
 *
 * A page that is not locked and whose m_iTouchTick is before the app tick has expired. Queued pages that expired go
 * back to Empty; Active ones that expired become InActive and, like every InActive page, are purged
 * (cWorldCache::purgePage) and set Empty. Loading pages are left alone. Called by cGame::update and cGame::updateStreamLoading.
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cWorldCache::flushInActivePages()
{
    int now = cAppMan_TheAppMan->Tick;
    for (unsigned int i = 0; i < m_uiNumHullPage; i++)
    {
        int st = m_HullPages[i].m_State;
        if (st == kHullPage_Empty)
            continue;
        int expired = 0;
        if (m_HullPages[i].m_bLock == 0 && m_HullPages[i].m_iTouchTick < now)
            expired = 1;
        switch (st)
        {
        case kHullPage_Loading:
            break;
        case kHullPage_Queued:
            if (expired)
                m_HullPages[i].m_State = kHullPage_Empty;
            break;
        case kHullPage_Active:
            if (!expired)
                break;
            m_HullPages[i].m_State = kHullPage_InActive;
        case kHullPage_InActive:
            purgePage(i);
            m_HullPages[i].m_State = kHullPage_Empty;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", flushOnePage__11cWorldCache);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Purges the lowest-priority hull page that is Active or InActive, unlocked and below priority 1.0.
 *
 * The page is set InActive, purged (cWorldCache::purgePage) and set Empty. Does nothing when no page qualifies. No C
 * caller in the source.
 *
 */
void cWorldCache::flushOnePage()
{
    int best = -1;
    float bestPri = 1.0f;
    unsigned int i;
    for (i = 0; i < m_uiNumHullPage; i++) {
        int st = m_HullPages[i].m_State;
        if (st == kHullPage_Empty)
            continue;
        if (st <= kHullPage_Empty)
            continue;
        if (st < kHullPage_Active)
            continue;
        if (st > kHullPage_InActive)
            continue;
        if (m_HullPages[i].m_bLock != 0)
            continue;
        if (m_HullPages[i].m_fPriority < bestPri) {
            bestPri = m_HullPages[i].m_fPriority;
            best = i;
        }
    }
    if (best >= 0) {
        m_HullPages[best].m_State = kHullPage_InActive;
        purgePage(best);
        m_HullPages[best].m_State = kHullPage_Empty;
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", cWorldCache_addBxStreamDataTest);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.

static inline void* bxAlloc_8AA8(cWorldMemoryMan* mem, int bank, int size, unsigned int flags)
{
    if (bank == cWorldCache::kSharedBank)
        return operator_new(size, "BxStream SHAREDMEM", flags, 0);
    return mem->m_pSectionAllocator[bank]->allocate(size, flags);
}

// Takes a reference on a data tag; nonzero when the data was already referenced (resident or loading).
static inline int addRef_8AA8(tWorldCacheDataTag* tag)
{
    if (tag->m_bfuiRefCnt != 0) {
        tag->m_bfuiRefCnt++;
        return 1;
    }
    tag->m_bfuiRefCnt++;
    return 0;
}

// Drops the reference addRef_8AA8 took; at zero the whole tag is cleared (one word store of the count).
static inline void release_8AA8(tWorldCacheDataTag* tag)
{
    if (--tag->m_bfuiRefCnt == 0)
        *(unsigned int*)tag = tag->m_bfuiRefCnt;
}

/**
 * Reserves storage for one stream resource of a hull page, or records it on the page when it is already
 * resident.
 *
 * The key holds the bank in its low byte (0xFF for the shared bank) and the resource ID above it. Memory
 * comes
 * from a pool picked by the data type; AI paths (kBxStreamData_AIPath) use a "BxStream AIPATH" allocation.
 *
 * @param slot  the hull page (On Tour uiHullPage)
 * @param type  the data type (On Tour eBxStreamDataType dataType)
 * @param key  the resource ID (On Tour tResourceID RID)
 * @param size  the data size (On Tour uiDataSize)
 * @return the storage address; 0 when it is already resident or @p size is 0; kStreamNoRoom when allocation
 *         failed
 */
// Adds one stream data item (type, bank|id<<8) to a load list, allocating its storage on first use.
void* cWorldCache::addBxStreamDataTest(unsigned int slot, eBxStreamDataType type, unsigned int key, unsigned int size)
{
    int bank = key & 0xFF;
    unsigned int id = key >> 8;
    cWorldCacheTable* table;
    if (bank == kSharedBank)
        table = m_pSharedCacheTable;
    else
        table = m_pSectionCacheTable[bank];
    if (addRef_8AA8(&table->m_pCacheTable[type].m_pDataTag[id])) {
        cHullPage* page = m_HullPages[slot].mp_Page;
        page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiType = type;
        page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiSectionID = key;
        page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiGUID = key >> 8;
        page->m_uiCurrentPageEntry++;
        return 0;
    }
    if (size == 0)
        return 0;
    void* data;
    switch (type) {
    case kBxStreamData_Image:
    case kBxStreamData_LightPage:
        data = bxAlloc_8AA8(m_pWorldMemMan, bank, size, 0x45000000);
        break;
    case kBxStreamData_Patch:
    case kBxStreamData_Model:
    case kBxStreamData_Instance:
    case kBxStreamData_VisCurtain:
    case kBxStreamData_CollideModel:
        data = bxAlloc_8AA8(m_pWorldMemMan, bank, size, 0x22000000);
        break;
    case kBxStreamData_AIPath:
        data = operator_new(size, "BxStream AIPATH", 0, 0);
        break;
    default:
        data = bxAlloc_8AA8(m_pWorldMemMan, bank, size, 0);
        break;
    }
    PC_HOOK(world_alloc, this, type, key, size, data); // PC: the pools' guard and counters (pc/tracks/pools.cpp)
    if (data != 0)
        return data;
    release_8AA8(&table->m_pCacheTable[type].m_pDataTag[id]);
    return (void*)kStreamNoRoom;
}
#endif

//100%
INCLUDE_ASM("world/worldcache", cWorldCache_addBxStreamDataSubmit);
#ifdef SKIP_ASM
/**
 * Registers a streamed resource of hull page @p group: records it in the page's cHullPage, resolves it and stores its
 * address in the cache table.
 *
 * The table is m_pSharedCacheTable when the RID's section byte is 0xFF, else m_pSectionCacheTable[section]. The entry
 * (type, section byte, uid) is appended at m_uiCurrentPageEntry of the page's mp_Page. mp_ChunkResolve's resolve
 * (slot 3) resolves the data (with 0 when @p chunk is cStreamMan::NULLCHUNK, whose address is then stored); the result
 * >> 2 goes into the high 24 bits of the m_pCacheTable[type] tag, keeping its refcount byte.
 *
 * @param group  the hull page
 * @param id  the eBxStreamDataType
 * @param key  the tResourceID (section byte, uid << 8)
 * @param chunk  the data, or cStreamMan::NULLCHUNK
 */
void cWorldCache::addBxStreamDataSubmit(int group, int id, unsigned int key, void* chunk)
{
    cWorldCacheTable* table;
    cHullPage* page;
    unsigned int hi = key >> 8;
    if ((key & 0xFF) == kSharedBank) {
        table = m_pSharedCacheTable;
    } else {
        table = m_pSectionCacheTable[key & 0xFF];
    }
    page = m_HullPages[group].mp_Page;
    page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiType = id;
    page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiSectionID = key;
    page->m_pPageEntries[page->m_uiCurrentPageEntry].m_uiGUID = key >> 8;
    page->m_uiCurrentPageEntry++;
    if (chunk == &cStreamMan::NULLCHUNK) {
        mp_ChunkResolve->resolve(id, key, 0);
    } else {
        chunk = mp_ChunkResolve->resolve(id, key, (char*)chunk);
    }
    table->m_pCacheTable[id].m_pDataTag[hi].m_bfuiMemLoc = (int)chunk >> 2;  // retail shifts signed (sra)
}
#endif

//100%
INCLUDE_ASM("world/worldcache", cWorldCache_removeBxStreamData);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).



// Drops one reference; on the last one returns the stored data pointer and clears it.
static inline char* release_8E20(tWorldCacheDataTag* tag)
{
    if (--tag->m_bfuiRefCnt == 0) {
        unsigned int v = *(unsigned int*)tag;
#ifdef HOST
        char* d = (char*)(WC_TAG_LOC(*(unsigned int*)tag) << 2);   // a far tag's pointer (worldcache.h)
#else
        char* d = (char*)((v >> 8) << 2);
#endif /* HOST */
        *(unsigned int*)tag = v & 0xFF;
        return d;
    }
    return 0;
}

/**
 * Releases one streamed resource: drops its tag's refcount and, at zero, clears the address and unresolves the data.
 *
 * The table is chosen by the RID's section byte as in cWorldCache_addBxStreamDataSubmit. mp_ChunkResolve's unresolve (slot 4) gets the type,
 * RID and data (0 for cStreamMan::NULLCHUNK); a non-null result for a shared (0xFF) resource is freed with
 * cMemMan_free.
 * @p cell is not used.
 *
 * @param cell  the hull page (unused)
 * @param type  the eBxStreamDataType
 * @param key  the tResourceID
 */
void cWorldCache::removeBxStreamData(unsigned int cell, int type, tResourceID key)
{
    int bank = key.m_uiRID & 0xFF;
    unsigned int id = key.m_uiRID >> 8;
    cWorldCacheTable* table;
    if (bank == cWorldCache::kSharedBank)
        table = m_pSharedCacheTable;
    else
        table = m_pSectionCacheTable[bank];
    char* chunk = release_8E20(&table->m_pCacheTable[type].m_pDataTag[id]);
    if (chunk != 0) {
        if (chunk == (char*)&cStreamMan::NULLCHUNK) {
            chunk = (char*)mp_ChunkResolve->unresolve(type, key.m_uiRID, 0);
        } else {
            chunk = (char*)mp_ChunkResolve->unresolve(type, key.m_uiRID, chunk);
        }
        if (chunk != 0 && bank == cWorldCache::kSharedBank)
            cMemMan_free(chunk);
    }
}
#endif

//100%
INCLUDE_ASM("world/worldcache", activateSectionPatches__11cWorldCacheUi);
#ifdef SKIP_ASM
static inline char *refToPtr_8F10(unsigned i) { return (char*)(i << 2); }
static inline char *conv_8F10(unsigned i) { if (i == 0) return 0; return refToPtr_8F10(i); }
/**
 * Marks every patch of section @p idx active: sets bit 0x40 of the halfword at +0xA of each patch record.
 *
 * The count is the section's patch count (m_iTable[1] of its tBxSection) and the records come from the section's
 * cache table (m_pCacheTable[1], kBxStreamData_Patch). There is no check for an empty tag (a missing patch would be
 * written at address 0xA).
 *
 * @param idx  the section id
 */
// Sets flag 0x40 on every object listed for cell idx.
void cWorldCache::activateSectionPatches(unsigned int idx)
{
    int n = mp_DataHeader->m_pSection[idx].m_iTable[1];
    cWorldCacheTable* list = m_pSectionCacheTable[idx];
    for (unsigned i = 0; i < n; i++) {
        tPatchRecord* object = (tPatchRecord*)conv_8F10(list->m_pCacheTable[1].m_pDataTag[i].m_bfuiMemLoc);
        object->m_sSurfaceFlags |= 0x40;
    }
}
#endif
