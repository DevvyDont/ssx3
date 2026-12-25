#include "common.h"
#include "be/beintnewrace.h"
#include "vtable.h"
#include "fe/feboltfilemanager.h"
#include "placementnew.h"
#include "ealib/hlafile.h"
#include "ui/uiicon.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "ui/uimenu.h"
#include "fe/uistatebuypopup.h"
#include "fe/festatecharequip.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "main/ssxapp.h"
#include "ui/uiinput.h"
#include "animation/rideranimbase.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "be/belibrary.h"
#include "bx/bx.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/filesys.h"
#include "ealib/refpack.h"
#include "ealib/threads.h"
#include "fe/ovstate.h"
#include "libc.h"

#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, unsigned int value, int size);
extern "C" void releaseFile__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int i);
extern "C" bool isFileLoaded__18cFEBoltFileManagerii(cFEBoltFileManager* self, int a1, int a2);
extern "C" void* getFileDataValue__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int slotIndex);
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", allocNode__21cBoltFileIndexManager);
#ifdef SKIP_ASM
extern "C" tBoltFileIndexNode* getNextNode__21cBoltFileIndexManagerP18tBoltFileIndexNode(cBoltFileIndexManager* self, tBoltFileIndexNode* item);

/**
 * Takes the first node off the node pool's free list (+0x1F40) and returns it.
 *
 * The next node (cBoltFileIndexManager::getNextNode) becomes the head with its previous index (+0xC) cleared; the taken node's next index
 * (+0xE) is set to -1. Likely bug: an empty free list is not checked, so the null head is written through.
 *
 * @return the node
 */
tBoltFileIndexNode* cBoltFileIndexManager::allocNode()
{
    tBoltFileIndexNode* item = mpFreeList;
    mpFreeList = getNextNode(item);
    item->next = -1;
    tBoltFileIndexNode* head = mpFreeList;
    if (head != 0) {
        head->prev = -1;
    }
    return item;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getPrevNode__21cBoltFileIndexManagerP18tBoltFileIndexNode);
#ifdef SKIP_ASM
/**
 * Returns the node before @p item: the pool's 16-byte node at index +0xC of @p item.
 *
 * @param item  the node, or null
 * @return the previous node, or null when there is none
 */
tBoltFileIndexNode* cBoltFileIndexManager::getPrevNode(tBoltFileIndexNode* item)
{
    if (item != 0) {
        short idx = item->prev;
        if (idx >= 0) {
            return &mNodes[idx];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getNextNode__21cBoltFileIndexManagerP18tBoltFileIndexNode);
#ifdef SKIP_ASM
/**
 * Returns the node after @p item: the pool's 16-byte node at index +0xE of @p item.
 *
 * @param item  the node, or null
 * @return the next node, or null when there is none
 */
tBoltFileIndexNode* cBoltFileIndexManager::getNextNode(tBoltFileIndexNode* item)
{
    if (item != 0) {
        short idx = item->next;
        if (idx >= 0) {
            return &mNodes[idx];
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getNodeIndex__21cBoltFileIndexManagerP18tBoltFileIndexNode);
#ifdef SKIP_ASM
/**
 * Returns the pool index of the node at @p node ((address - pool) / 16).
 *
 * @param node  the node, or 0
 * @return the index, or -1 for 0
 */
int cBoltFileIndexManager::getNodeIndex(tBoltFileIndexNode* node)
{
    if (node != 0) return node - mNodes;
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", findNode__21cBoltFileIndexManageriii);
#ifdef SKIP_ASM
/**
 * Finds the node for a two-part key in the file-index hash table, optionally creating it.
 *
 * The table (allocated as "BoltFileIndexManager", 8004 bytes; cBoltFileIndexManager::instance) holds 400 16-byte nodes
 * at +0x0, 400 bucket head pointers at +0x1900 and the free-list head at +0x1F40. The key is (@p hi << 16) | @p lo and
 * its bucket is key % 400. Walks the bucket's chain (next index at node +0xE, via cBoltFileIndexManager::getNextNode)
 * for a node with that key. When the chain ends and @p create is set, takes a node from the free list
 * (cBoltFileIndexManager::allocNode) and appends it: its prev index (+0xC) is
 * the old tail's index (cBoltFileIndexManager::getNodeIndex) or -1 when it becomes the bucket head, and its next index is -1. Whatever node
 * results gets the key stored at +0x0.
 *
 * The search also stops when the free list is empty and the chain is exhausted, so a missing key with no free node
 * returns 0 even with @p create set.
 *
 * @param hi  high half of the key (the rider manager passes the rider's +0x4, its profile index, also used as the mask
 *            bit)
 * @param lo  low half of the key (the callers pass an item id)
 * @param create  nonzero to add a node when the key is missing
 * @return the node, or 0 when the key is missing and no node was created
 */
tBoltFileIndexNode* cBoltFileIndexManager::findNode(int hi, int lo, int create)
{
    int key = (hi << 16) | lo;
    int bucket = key % 400;
    tBoltFileIndexNode* prev = 0;
    tBoltFileIndexNode* n = mBuckets[bucket];
    while (mpFreeList != 0 || n != 0) {
        if (n == 0) {
            if (create) {
                n = allocNode();
                n->prev = getNodeIndex(prev);
                if (prev != 0) {
                    n->prev = getNodeIndex(prev);
                    prev->next = getNodeIndex(n);
                } else {
                    n->prev = -1;
                    mBuckets[bucket] = n;
                }
                n->next = -1;
            }
            break;
        }
        if (n->key == key)
            break;
        prev = n;
        n = getNextNode(prev);
    }
    if (n != 0)
        n->key = key;
    return n;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", freeNode__21cBoltFileIndexManagerP18tBoltFileIndexNode);
#ifdef SKIP_ASM
/**
 * Unlinks a node from its hash bucket in the file-index table and returns it to the free list.
 *
 * Does nothing for a null @p node. Otherwise the bucket (key % 400) head at +0x1900 or the previous node's next index
 * takes the node's next, the next node's prev index takes the node's prev, the node's key and both values (+0x8, +0xA)
 * and prev index become -1, and the node is pushed onto the free list at +0x1F40 (its next index is the old head's
 * index, cBoltFileIndexManager::getNodeIndex).
 *
 * @param node  the node to release (from cBoltFileIndexManager::findNode), or 0
 */
void cBoltFileIndexManager::freeNode(tBoltFileIndexNode* node)
{
    if (node != 0) {
        int bucketIndex = node->key % 400;
        if (node->prev < 0) {
            mBuckets[bucketIndex] = getNextNode(node);
        } else {
            getPrevNode(node)->next = node->next;
        }
        if (node->next >= 0) {
            getNextNode(node)->prev = node->prev;
        }
        node->key = -1;
        node->modelPartFile = -1;
        node->partTextureFile = -1;
        node->prev = -1;
        node->next = getNodeIndex(mpFreeList);
        mpFreeList = node;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", __21cBoltFileIndexManager);
#ifdef SKIP_ASM
extern "C" void reset__21cBoltFileIndexManager(cBoltFileIndexManager* self);

/**
 * Constructs the file-index hash table by resetting it with cBoltFileIndexManager::reset.
 */
cBoltFileIndexManager::cBoltFileIndexManager()
{
    reset();
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", reset__21cBoltFileIndexManager);
#ifdef SKIP_ASM
/**
 * Resets the file-index hash table to 400 free nodes and empty buckets.
 *
 * Fills the 400 16-byte nodes (6400 bytes) with 0xFF, clears the 400 bucket heads at +0x1900, points the free-list head
 * (+0x1F40) at node 0 and chains every node to its neighbours (prev i - 1, next i + 1, the last next -1) with both mask
 * words (+0x4, +0x6) cleared.
 */
void cBoltFileIndexManager::reset()
{
    MEM_fill(mNodes, 0xFFFFFFFF, sizeof(mNodes));
    MEM_fill(mBuckets, 0, sizeof(mBuckets));
    mpFreeList = mNodes;
    tBoltFileIndexNode* n = mNodes;
    for (int i = 0; i < 400; i++) {
        n[i].next = i + 1;
        n[i].prev = i - 1;
        n[i].partTextureMask = 0;
        n[i].modelPartMask = 0;
    }
    n[399].next = -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", getModelPartFile__21cBoltFileIndexManagerii);
#ifdef SKIP_ASM
/**
 * Returns the second value stored for a key in the file-index hash table, or -1 when it is not set.
 *
 * Looks the node up without creating it (cBoltFileIndexManager::findNode) and returns its value at +0xA when bit @p bit of its mask at
 * +0x6 is set. The rider manager stores, per profile index and item id, the FE file cache slot of the item's type-8
 * file here (a cFEBoltFileManager_requestFile result).
 *
 * @param bit  high half of the key and the mask bit to test (the rider manager passes the rider's profile index, +0x4)
 * @param lowKey  low half of the key (an item id)
 * @return the stored value, or -1
 */
int cBoltFileIndexManager::getModelPartFile(int bit, int lowKey)
{
    tBoltFileIndexNode* node = findNode(bit, lowKey, 0);
    if (node != 0) {
        if ((node->modelPartMask >> bit) & 1) {
            return node->modelPartFile;
        }
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", setModelPartFile__21cBoltFileIndexManageriii);
#ifdef SKIP_ASM
/**
 * Stores or clears the second value for a key in the file-index hash table.
 *
 * A @p val of kNoBoltFile (-1) looks the node up without creating it; any other value creates it if needed
 * (cBoltFileIndexManager::findNode). A negative @p val clears bit @p bit of the mask at +0x6 and, once that mask is 0 and the first value
 * (+0x8) is negative, frees the node (cBoltFileIndexManager::freeNode). Otherwise the value goes to +0xA and the mask bit is set.
 *
 * Quirk: the free test checks the first value rather than the first mask, and +0x8 is only reset to -1 when a node is
 * freed, so a node whose first value was ever set stays allocated after both masks clear.
 *
 * @param bit  high half of the key and the mask bit (the rider manager passes the rider's profile index, +0x4)
 * @param lowKey  low half of the key (an item id)
 * @param val  value to store, or a negative value to clear it
 */
void cBoltFileIndexManager::setModelPartFile(int bit, int lowKey, int val)
{
    tBoltFileIndexNode* node = findNode(bit, lowKey, val != kNoBoltFile);
    if (node != 0) {
        if (val < 0) {
            if ((node->modelPartMask >> bit) & 1) {
                node->modelPartMask &= ~(1 << bit);
                if (node->modelPartMask == 0 && node->partTextureFile < 0) {
                    freeNode(node);
                }
            }
        } else {
            node->modelPartFile = val;
            node->modelPartMask |= 1 << bit;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", getPartTextureFile__21cBoltFileIndexManagerii);
#ifdef SKIP_ASM
/**
 * Returns the first value stored for a key in the file-index hash table, or -1 when it is not set.
 *
 * Looks the node up without creating it (cBoltFileIndexManager::findNode) and returns its value at +0x8 when bit @p bit of its mask at
 * +0x4 is set. The rider manager stores, per profile index and item id, the FE file cache slot of the item's type-11
 * file here (a cFEBoltFileManager_requestFile result).
 *
 * @param bit  high half of the key and the mask bit to test (the rider manager passes the rider's profile index, +0x4)
 * @param lowKey  low half of the key (an item id)
 * @return the stored value, or -1
 */
int cBoltFileIndexManager::getPartTextureFile(int bit, int lowKey)
{
    tBoltFileIndexNode* node = findNode(bit, lowKey, 0);
    if (node != 0) {
        if ((node->partTextureMask >> bit) & 1) {
            return node->partTextureFile;
        }
    }
    return -1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", setPartTextureFile__21cBoltFileIndexManageriii);
#ifdef SKIP_ASM
/**
 * Stores or clears the first value for a key in the file-index hash table.
 *
 * A @p val of kNoBoltFile (-1) looks the node up without creating it; any other value creates it if needed
 * (cBoltFileIndexManager::findNode). A negative @p val clears bit @p bit of the mask at +0x4 and, once that mask is 0 and the second
 * value (+0xA) is negative, frees the node (cBoltFileIndexManager::freeNode). Otherwise the value goes to +0x8 and the mask bit is set.
 * Same quirk as cBoltFileIndexManager::setModelPartFile: the free test checks the other value, not the other mask.
 *
 * @param bit  high half of the key and the mask bit (the rider manager passes the rider's profile index, +0x4)
 * @param lowKey  low half of the key (an item id)
 * @param val  value to store, or a negative value to clear it
 */
void cBoltFileIndexManager::setPartTextureFile(int bit, int lowKey, int val)
{
    tBoltFileIndexNode* node = findNode(bit, lowKey, val != kNoBoltFile);
    if (node != 0) {
        if (val < 0) {
            if ((node->partTextureMask >> bit) & 1) {
                node->partTextureMask &= ~(1 << bit);
                if (node->partTextureMask == 0 && node->modelPartFile < 0) {
                    freeNode(node);
                }
            }
        } else {
            node->partTextureFile = val;
            node->partTextureMask |= 1 << bit;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", __18cFEBoltFileManager);
#ifdef SKIP_ASM
extern "C" void init__18cFEBoltFileManager(cFEBoltFileManager* self);

/**
 * Constructs the FE file cache: records it in cFEBoltFileManager::instance and initialises it with
 * cFEBoltFileManager::init.
 *
 * cFE::cFE builds it at the front end's +0x1A70. cFEBoltFileManager::instance is what the sort comparators
 * compareDeferredModelPartFiles and compareDeferredPartTextureFiles
 * read.
 */
cFEBoltFileManager::cFEBoltFileManager()
{
    cFEBoltFileManager::instance = this;
    init();
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", _$_18cFEBoltFileManager);
#ifdef SKIP_ASM
extern "C" void purge__18cFEBoltFileManager(cFEBoltFileManager* self);

/**
 * Destroys the FE file cache: clears cFEBoltFileManager::instance, purges every slot (cFEBoltFileManager::purge) and
 * frees the object when bit 0 of g++'s delete flag is set.
 */
cFEBoltFileManager::~cFEBoltFileManager()
{
    cFEBoltFileManager::instance = 0;
    purge();
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFEBoltFileManager__cFEBoltFileManager(cFEBoltFileManager* self, int flags)
    __asm__("_$_18cFEBoltFileManager");
extern "C" void cFEBoltFileManager__cFEBoltFileManager(cFEBoltFileManager* self, int flags)
{
    self->cFEBoltFileManager::~cFEBoltFileManager();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/feboltfilemanager", init__18cFEBoltFileManager);
#ifdef SKIP_ASM
/**
 * Initialises the FE file cache and its file-index hash table.
 *
 * For each of the 10 banks it clears all 256 slots (state, name, data, handle, size and use count `timer` to 0, type
 * -1) and sets the bank's stamp counter (counts) to 1; then clears used and nPending. The file-index table
 * cBoltFileIndexManager::instance is allocated on first use (cMemMan_alloc, 8004 bytes, tag "BoltFileIndexManager",
 * built by cBoltFileIndexManager::cBoltFileIndexManager), otherwise
 * reset with cBoltFileIndexManager::reset. cRealFE::load calls it on the front end's +0x1A70.
 */
void cFEBoltFileManager::init()
{
    int i;
    int j;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 256; j++) {
            tBoltFile* slot = &mFiles[i][j];
            slot->flags = 0;
            slot->fileName[0] = 0;
            slot->dataPtr = 0;
            slot->fileSize = 0;
            slot->asyncFileHandle = 0;
            slot->refCount = 0;
            slot->fileType = -1;
        }
        mNextStamp[i] = 1;
    }
    mNumLoadThreads = 0;
    mMemUsed = 0;
    if (cBoltFileIndexManager::instance == 0) {
        cBoltFileIndexManager::instance = new ("BoltFileIndexManager", 0, 0) cBoltFileIndexManager;
    } else {
        cBoltFileIndexManager::instance->reset();
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", purge__18cFEBoltFileManager);
#ifdef SKIP_ASM
extern "C" void freeFile__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int i);


/**
 * Empties the FE file cache and frees its file-index hash table.
 *
 * Releases every slot of the 10 banks with cFEBoltFileManager::freeFile and resets each bank's stamp counter to 1, then deletes
 * cBoltFileIndexManager::instance (a plain delete) and clears it. nPending is not reset here. Called by the cache's
 * destructor and by cRealFE::purge.
 */
void cFEBoltFileManager::purge()
{
    int i;
    int j;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 256; j++) {
            freeFile(i, j);
        }
        mNextStamp[i] = 1;
    }
    if (cBoltFileIndexManager::instance != 0) {
        delete cBoltFileIndexManager::instance;
    }
    cBoltFileIndexManager::instance = 0;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", unpackFile__18cFEBoltFileManageriP9tBoltFile);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" void unpack(void* src, void* dst);
extern "C" void makeRoom__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int size);
extern "C" void evictBytes__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int size);
extern char cMemMan_m_mutex_view[] __asm__("cMemMan_m_mutex");


/**
 * Unpacks a slot's compressed file data in place in the FE file cache.
 *
 * Does nothing when @p rawSlot or its data is null or unpacksizez() reports no unpacked size. Otherwise it makes room
 * for the unpacked size (cFEBoltFileManager::makeRoom), allocates it (operator new, tag "UncompressedData", flags 0x60000000), and
 * while that fails it locks and unlocks cMemMan_m_mutex, evicts that many bytes (cFEBoltFileManager::evictBytes) and retries. It then
 * unpacks into the new block, frees the packed data, stores the new block as the slot's data and adjusts used by the
 * size difference. Called when an asynchronous load completes (cFEBoltFileManager::update, cFEBoltFileManager::releaseFile).
 *
 * @param bank  the slot's bank (0-9), passed to the eviction helpers
 * @param rawSlot  the slot
 */
void cFEBoltFileManager::unpackFile(int bank, tBoltFile* rawSlot)
{
    tBoltFile* slot = (tBoltFile*)rawSlot;
    if (slot == 0)
        return;
    if (slot->dataPtr == 0)
        return;
    int size = unpacksizez((unsigned char*)slot->dataPtr);
    if (size <= 0)
        return;
    makeRoom(bank, size);
    void* buf = operator_new(size, "UncompressedData", 0x60000000, 0);
    while (buf == 0) {
        MUTEX_lock(cMemMan_m_mutex_view);
        MUTEX_unlock(cMemMan_m_mutex_view);
        evictBytes(bank, size);
        buf = operator_new(size, "UncompressedData", 0x60000000, 0);
    }
    unpack(slot->dataPtr, buf);
    if (slot->dataPtr != 0)
        cMemMan_free(slot->dataPtr);
    slot->dataPtr = buf;
    mMemUsed += size - slot->fileSize;
    slot->fileSize = size;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", startNextQueuedLoad__18cFEBoltFileManageri);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void loadFile__18cFEBoltFileManagerii(cFEBoltFileManager* self, int bank, int i);

/**
 * Starts the oldest queued load, preferring the given bank of the FE file cache.
 *
 * Picks the queued (kBoltFileFlag_Queued) slot with the lowest stamp in @p bank; when the bank has none, it searches
 * the other banks in order and takes the lowest-stamp queued slot of the first bank that has one. The chosen slot is
 * loaded with cFEBoltFileManager::loadFile.
 *
 * Quirk: a best stamp of 0 counts as "nothing chosen yet", so a queued slot with stamp 0 loses to any later queued
 * slot.
 *
 * @param bank  the bank to try first
 */
void cFEBoltFileManager::startNextQueuedLoad(int bank)
{
    unsigned int best = 0;
    int bestIdx = kNoBoltFile;
    int found;
    int i;
    tBoltFile* slot = mFiles[bank];
    found = bank;
    for (i = 0; i < 256; i++, slot++) {
        if (slot->flags == kBoltFileFlag_Queued && (best == 0 || slot->stamp < best)) {
            best = slot->stamp;
            bestIdx = i;
        }
    }
    if (bestIdx == kNoBoltFile) {
        int otherBank;
        for (otherBank = 0; otherBank < 10; otherBank++) {
            if (otherBank == bank) {
                continue;
            }
            slot = mFiles[otherBank];
            for (i = 0; i < 256; i++, slot++) {
                if (slot->flags == kBoltFileFlag_Queued && (best == 0 || slot->stamp < best)) {
                    best = slot->stamp;
                    found = otherBank;
                    bestIdx = i;
                }
            }
            if (bestIdx >= 0) {
                break;
            }
        }
    }
    if (bestIdx >= 0) {
        loadFile(found, bestIdx);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", update__18cFEBoltFileManager);
#ifdef SKIP_ASM
/**
 * Polls the FE file cache's asynchronous loads once per frame (cRealFE::update).
 *
 * For every slot of the 10 banks: an asynchronous load in flight (pending set, kBoltFileFlag_Loading) whose
 * ASYNCFILE_getstatus() reports kASYNCFILE_Done is released (ASYNCFILE_release), unpacked (cFEBoltFileManager::unpackFile) and becomes
 * loaded (kBoltFileFlag_Done) or idle (kBoltFileFlag_Idle)
 * when its use count is 0; pending is cleared and nPending decremented, and when no loads remain in flight the next
 * queued load starts (cFEBoltFileManager::startNextQueuedLoad for that bank). A queued slot (kBoltFileFlag_Queued) starts loading (cFEBoltFileManager::loadFile)
 * whenever no loads are in flight.
 *
 */
void cFEBoltFileManager::update()
{
    int i;
    int j;
    for (i = 0; i < 10; i++) {
        tBoltFile* slot = mFiles[i];
        for (j = 0; j < 256; j++, slot++) {
            if (slot->async != 0 && slot->flags == kBoltFileFlag_Loading) {
                int asyncStatus = ASYNCFILE_getstatus(slot->asyncFileHandle);
                if (asyncStatus == kASYNCFILE_Done) {
                    int status[4];
                    ASYNCFILE_release(slot->asyncFileHandle, 0, status);
                    unpackFile(i, slot);
                    if (slot->refCount == 0)
                        slot->flags = 0;
                    else
                        slot->flags = asyncStatus;
                    slot->async = 0;
                    if (--mNumLoadThreads <= 0)
                        startNextQueuedLoad(i);
                }
            } else if (mNumLoadThreads <= 0 && slot->flags == kBoltFileFlag_Queued) {
                loadFile(i, j);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", findFreeSlot__18cFEBoltFileManageri);
#ifdef SKIP_ASM
/**
 * Picks the slot to reuse for a new file in a bank of the FE file cache.
 *
 * Returns the first idle slot (state 0) that holds no data; otherwise the idle slot with the oldest stamp (least
 * recently used).
 *
 * @param bank  the bank (0-9)
 * @return the slot index, or -1 when no slot of the bank is idle
 */
int cFEBoltFileManager::findFreeSlot(int bank)
{
    unsigned int best = 0;
    int bestIdx = -1;
    tBoltFile* slot = mFiles[bank];
    for (int i = 0; i < 256; i++, slot++) {
        if (slot->flags == kBoltFileFlag_Idle) {
            if (slot->dataPtr == 0) {
                return i;
            }
            if (bestIdx < 0 || slot->stamp < best) {
                best = slot->stamp;
                bestIdx = i;
            }
        }
    }
    return bestIdx;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", findFile__18cFEBoltFileManageriPCc);
#ifdef SKIP_ASM
/**
 * Finds the slot holding a file name in a bank of the FE file cache.
 *
 * Compares @p name with every non-empty slot name using strcmp (a strcmp routine).
 *
 * @param bank  the bank (0-9)
 * @param name  the file name
 * @return the slot index, or -1 when the name is not cached
 */
int cFEBoltFileManager::findFile(int bank, const char* name)
{
    for (int i = 0; i < 256; i++) {
        tBoltFile* slot = &mFiles[bank][i];
        if (slot->fileName[0] != 0 && strcmp(mFiles[bank][i].fileName, name) == 0) {
            return i;
        }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", freeFile__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Frees one slot of the FE file cache.
 *
 * When an asynchronous load is in flight (kBoltFileFlag_Loading, pending) it releases the request (ASYNCFILE_release).
 * Subtracts the slot's size from used, frees its data and clears data, size, state, name, handle, pending and use
 * count; the type becomes -1. The stamp is kept and nPending is not adjusted.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 */
void cFEBoltFileManager::freeFile(int bank, int i)
{
    int status;
    tBoltFile* slot = &mFiles[bank][i];
    if (slot->flags == kBoltFileFlag_Loading) {
        if (slot->async != 0) {
            ASYNCFILE_release(slot->asyncFileHandle, 0, &status);
        }
    }
    mMemUsed -= slot->fileSize;
    if (slot->dataPtr != 0) {
        cMemMan_free(slot->dataPtr);
    }
    slot->dataPtr = 0;
    slot->fileSize = 0;
    slot->flags = kBoltFileFlag_Idle;
    slot->fileName[0] = 0;
    slot->asyncFileHandle = 0;
    slot->async = 0;
    slot->refCount = 0;
    slot->fileType = -1;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", makeRoom__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Evicts idle cached files until a new file fits in the FE file cache's 9,999,999-byte budget.
 *
 * Returns at once when used plus @p size fits. Otherwise frees idle slots (data present, use count 0, state 0) of the
 * other banks in bank order, stopping as soon as it fits, then frees this bank's idle slots oldest stamp first until it
 * fits or none remain (cFEBoltFileManager::freeFile).
 *
 * @param bank  the bank being loaded into; its own files go last
 * @param size  bytes about to be added
 */
void cFEBoltFileManager::makeRoom(int bank, int size)
{
    if (mMemUsed + size <= 9999999)
        return;
    int otherBank;
    int j;
    for (otherBank = 0; otherBank < 10; otherBank++) {
        if (otherBank == bank)
            continue;
        for (j = 0; j < 256; j++) {
            tBoltFile* slot = &mFiles[otherBank][j];
            if (slot->dataPtr != 0 && slot->refCount == 0 && slot->flags == 0) {
                freeFile(otherBank, j);
                if (mMemUsed + size <= 9999999)
                    return;
            }
        }
    }
    do {
        int best = -1;
        unsigned int stamp = 0;
        for (int k = 0; k < 256; k++) {
            tBoltFile* slot = &mFiles[bank][k];
            if (slot->dataPtr != 0 && slot->flags == 0 && slot->refCount == 0) {
                if (best < 0 || slot->stamp < stamp) {
                    stamp = slot->stamp;
                    best = k;
                }
            }
        }
        if (best < 0)
            return;
        freeFile(bank, best);
    } while (mMemUsed + size > 9999999);
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", evictBytes__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Evicts at least a given number of bytes of idle cached files from the FE file cache.
 *
 * Used after an allocation fails, regardless of the budget. Frees idle slots (data present, use count 0, state 0) of
 * the other banks in bank order until the freed sizes reach @p size, then this bank's idle slots oldest stamp first
 * until they do or none remain (cFEBoltFileManager::freeFile).
 *
 * @param bank  the bank being loaded into; its own files go last
 * @param size  bytes to free
 */
void cFEBoltFileManager::evictBytes(int bank, int size)
{
    int otherBank;
    int j;
    for (otherBank = 0; otherBank < 10; otherBank++) {
        if (otherBank == bank)
            continue;
        for (j = 0; j < 256; j++) {
            tBoltFile* slot = &mFiles[otherBank][j];
            if (slot->dataPtr != 0 && slot->refCount == 0 && slot->flags == 0) {
                size -= slot->fileSize;
                freeFile(otherBank, j);
                if (size <= 0)
                    return;
            }
        }
    }
    do {
        int best = -1;
        unsigned int stamp = 0;
        for (int k = 0; k < 256; k++) {
            tBoltFile* slot = &mFiles[bank][k];
            if (slot->dataPtr != 0 && slot->flags == 0 && slot->refCount == 0) {
                if (best < 0 || slot->stamp < stamp) {
                    stamp = slot->stamp;
                    best = k;
                }
            }
        }
        if (best < 0)
            return;
        size -= mFiles[bank][best].fileSize;
        freeFile(bank, best);
    } while (size > 0);
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", loadFile__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" int ASYNCFILE_loadat(const char* name, void* data, int size);
extern "C" int FILE_loadatz(const char* name, void* data, int size);


/**
 * Starts loading a slot's file into the FE file cache.
 *
 * Reads the file size (BXFILE_sizez), makes room (cFEBoltFileManager::makeRoom) and allocates the data (operator new, tag "Bolt
 * FileData", flags 0x60000000), and while that fails it locks and unlocks cMemMan_m_mutex, evicts that many bytes
 * (cFEBoltFileManager::evictBytes) and retries; used grows by the size. With pending set the load is asynchronous: state 2, handle from
 * ASYNCFILE_loadat (an async load request) and nPending incremented. Otherwise FILE_loadatz() loads it at once and the
 * state becomes 1 (loaded).
 *
 * Quirk: a synchronous load is not unpacked; only completed asynchronous loads go through cFEBoltFileManager::unpackFile.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 */
void cFEBoltFileManager::loadFile(int bank, int i)
{
    tBoltFile* slot = &mFiles[bank][i];
    int size = BXFILE_sizez(slot->fileName);
    makeRoom(bank, size);
    slot->dataPtr = operator_new(size, "Bolt FileData", 0x60000000, 0);
    while (slot->dataPtr == 0) {
        MUTEX_lock(cMemMan_m_mutex_view);
        MUTEX_unlock(cMemMan_m_mutex_view);
        evictBytes(bank, size);
        slot->dataPtr = operator_new(size, "Bolt FileData", 0x60000000, 0);
    }
    mMemUsed += size;
    if (slot->async != 0) {
        slot->fileSize = size;
        slot->flags = 2;
        slot->asyncFileHandle = ASYNCFILE_loadat(slot->fileName, slot->dataPtr, size);
        mNumLoadThreads += 1;
    } else {
        slot->fileSize = size;
        FILE_loadatz(slot->fileName, slot->dataPtr, size);
        slot->flags = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", cFEBoltFileManager_requestFile);
#ifdef SKIP_ASM
/**
 * Requests a file from the FE file cache and returns its slot, adding one use.
 *
 * When the name is already cached (cFEBoltFileManager::findFile): the stamp becomes 0 with @p deferred or the bank's next stamp otherwise;
 * with @p async an idle slot becomes loaded (kBoltFileFlag_Done); without it, pending is cleared, an in-flight load is
 * waited on (ASYNCFILE_release), a queued one is loaded at once (cFEBoltFileManager::loadFile), and the slot is marked loaded with
 * handle -1. Otherwise it reuses a slot (cFEBoltFileManager::findFreeSlot, emptied with cFEBoltFileManager::freeFile), stamps it the same way, copies the
 * name and stores @p fileType as the type and @p async as pending; it loads at once (cFEBoltFileManager::loadFile) unless @p deferred
 * is set or an asynchronous request meets loads already in flight, in which case it is queued (kBoltFileFlag_Queued).
 * Either way the use count (timer) goes up by 1; cFEBoltFileManager::releaseFile gives the use back.
 *
 * Likely bug: the cached path that waits on an in-flight load neither unpacks it (cFEBoltFileManager::unpackFile) nor decrements
 * nPending, unlike cFEBoltFileManager::releaseFile. Likely bug: a -1 from cFEBoltFileManager::findFreeSlot (no idle slot) is used as a slot index.
 *
 * @param cache  the FE file cache
 * @param bank  the bank (0-9)
 * @param namep  the file name
 * @param fileType  the file type stored in the slot (the rider manager uses 8 and 11)
 * @param async  nonzero to load asynchronously
 * @param deferred  nonzero to defer the load: stamp 0 and queued, to be ordered later by cFEBoltFileManager::startDeferredModelPartLoads or cFEBoltFileManager::startDeferredPartTextureLoads
 * @return the slot index
 */
extern "C" int cFEBoltFileManager_requestFile(void* cache, int bank, void* namep, int fileType, int async, int deferred)
{
    cFEBoltFileManager* self = (cFEBoltFileManager*)cache;
    const char* name = (const char*)namep;
    int i = self->findFile(bank, name);
    if (i >= 0) {
        tBoltFile* slot = &self->mFiles[bank][i];
        if (deferred)
            slot->stamp = 0;
        else
            slot->stamp = self->mNextStamp[bank]++;
        if (async) {
            if (slot->flags == 0)
                slot->flags = 1;
        } else {
            slot->async = 0;
            if (slot->flags == kBoltFileFlag_Loading) {
                int status;
                ASYNCFILE_release(slot->asyncFileHandle, 0, &status);
            } else if (slot->flags == kBoltFileFlag_Queued) {
                self->loadFile(bank, i);
            }
            slot->flags = 1;
            slot->asyncFileHandle = -1;
        }
        slot->refCount++;
    } else {
    i = self->findFreeSlot(bank);
    tBoltFile* slot = &self->mFiles[bank][i];
    self->freeFile(bank, i);
    if (deferred)
        slot->stamp = 0;
    else
        slot->stamp = self->mNextStamp[bank]++;
    strcpy(slot->fileName, name);
    slot->refCount++;
    slot->fileType = fileType;
    slot->async = async;
    if (deferred == 0 && (async == 0 || self->mNumLoadThreads <= 0))
        self->loadFile(bank, i);
    else
        slot->flags = 3;
    }
    return i;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/feboltfilemanager", releaseFile__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Drops one use of a slot in the FE file cache, keeping its data cached for reuse.
 *
 * Decrements the use count (timer) and returns while it is still positive. An asynchronous load still in flight
 * (ASYNCFILE_getstatus() not kASYNCFILE_Done) is left to finish; a finished one is released, unpacked (cFEBoltFileManager::unpackFile)
 * and counted out of nPending. A slot without data is then freed (cFEBoltFileManager::freeFile); one with data becomes idle (state 0),
 * so a later request can reuse it until it is evicted.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index (from cFEBoltFileManager_requestFile)
 */
void cFEBoltFileManager::releaseFile(int bank, int i)
{
    int status;
    tBoltFile* slot = &mFiles[bank][i];
    if (--slot->refCount > 0) {
        return;
    }
    if (slot->flags == kBoltFileFlag_Loading) {
        if (ASYNCFILE_getstatus(slot->asyncFileHandle) != kASYNCFILE_Done) {
            return;
        }
        ASYNCFILE_release(slot->asyncFileHandle, 0, &status);
        unpackFile(bank, slot);
        slot->async = 0;
        slot->flags = 0;
        mNumLoadThreads -= 1;
    }
    if (slot->dataPtr == 0) {
        freeFile(bank, i);
    } else {
        slot->flags = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", compareDeferredModelPartFiles);
#ifdef SKIP_ASM
/**
 * Compares two FE file cache slots to sort the deferred kBoltFileType_ModelPart (8) loads by name (qsort comparator).
 *
 * Each argument is a packed key (bank << 16 | slot) into the cache cFEBoltFileManager::instance; both use the first
 * key's bank. A slot counts when it is queued (kBoltFileFlag_Queued), has type kBoltFileType_ModelPart and stamp 0.
 * Two counted slots compare by name with strcasecmp; a counted slot sorts before any other; two others compare equal.
 *
 * @param firstKey  first packed key
 * @param secondKey  second packed key
 * @return negative, 0 or positive in qsort fashion
 */
extern "C" int compareDeferredModelPartFiles(const int* firstKey, const int* secondKey)
{
    int ka = *firstKey;
    tBoltFile* bank = cFEBoltFileManager::instance->mFiles[ka >> 16];
    tBoltFile* sa = &bank[ka & 0xFFFF];
    tBoltFile* sb = &bank[*secondKey & 0xFFFF];
    if (sa->flags == kBoltFileFlag_Queued && sa->fileType == kBoltFileType_ModelPart && sa->stamp == 0) {
        if (sb->flags == kBoltFileFlag_Queued && sb->fileType == kBoltFileType_ModelPart && sb->stamp == 0)
            return strcasecmp(sa->fileName, sb->fileName);
        return -1;
    }
    if (sb->flags == kBoltFileFlag_Queued && sb->fileType == kBoltFileType_ModelPart && sb->stamp == 0) {
        if (sa->flags == kBoltFileFlag_Queued && sa->fileType == kBoltFileType_ModelPart && sa->stamp == 0)
            return strcasecmp(sa->fileName, sb->fileName);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", compareDeferredPartTextureFiles);
#ifdef SKIP_ASM
/**
 * Compares two FE file cache slots to sort the deferred kBoltFileType_PartTexture (11) loads by name (qsort
 * comparator).
 *
 * Same as compareDeferredModelPartFiles for kBoltFileType_PartTexture: queued, type 11, stamp 0 slots sort first, by name with
 * strcasecmp; two others compare equal.
 *
 * @param firstKey  first packed key
 * @param secondKey  second packed key
 * @return negative, 0 or positive in qsort fashion
 */
extern "C" int compareDeferredPartTextureFiles(const int* firstKey, const int* secondKey)
{
    int ka = *firstKey;
    tBoltFile* bank = cFEBoltFileManager::instance->mFiles[ka >> 16];
    tBoltFile* sa = &bank[ka & 0xFFFF];
    tBoltFile* sb = &bank[*secondKey & 0xFFFF];
    if (sa->flags == kBoltFileFlag_Queued && sa->fileType == kBoltFileType_PartTexture && sa->stamp == 0) {
        if (sb->flags == kBoltFileFlag_Queued && sb->fileType == kBoltFileType_PartTexture && sb->stamp == 0)
            return strcasecmp(sa->fileName, sb->fileName);
        return -1;
    }
    if (sb->flags == kBoltFileFlag_Queued && sb->fileType == kBoltFileType_PartTexture && sb->stamp == 0) {
        if (sa->flags == kBoltFileFlag_Queued && sa->fileType == kBoltFileType_PartTexture && sa->stamp == 0)
            return strcasecmp(sa->fileName, sb->fileName);
        return 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", startDeferredModelPartLoads__18cFEBoltFileManageri);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 2766)


/**
 * Stamps a bank's deferred kBoltFileType_ModelPart (8) loads in name order and starts the first one.
 *
 * Sorts the bank's 256 packed keys with qsort (qsort) and compareDeferredModelPartFiles, then walks them while the slot has
 * type 8 and stamp 0: each gets the bank's next stamp (mNextStamp) and, when no loads are in flight and it is queued,
 * starts loading (loadFile). The rider manager (cFERider::loadModels) calls it after requesting deferred files.
 *
 * @param bank  the bank (0-9)
 */
void cFEBoltFileManager::startDeferredModelPartLoads(int bank)
{
    int keys[256];
    for (int i = 0; i < 256; i++)
        keys[i] = (bank << 16) | i;
    qsort(keys, 256, 4, (int (*)(const void*, const void*))compareDeferredModelPartFiles);
    for (int i = 0; i < 256; i++) {
        unsigned short idx = keys[i] & 0xFFFF;
        tBoltFile* slot = &mFiles[bank][idx];
        if (slot->stamp != 0 || slot->fileType != kBoltFileType_ModelPart)
            break;
        slot->stamp = mNextStamp[bank]++;
        if (mNumLoadThreads <= 0 && slot->flags == kBoltFileFlag_Queued)
            loadFile(bank, idx);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", startDeferredPartTextureLoads__18cFEBoltFileManageri);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// (prototype from their definition at line 2789)


/**
 * Stamps a bank's deferred kBoltFileType_PartTexture (11) loads in name order and starts the first one.
 *
 * Same as startDeferredModelPartLoads with compareDeferredPartTextureFiles and kBoltFileType_PartTexture. The rider
 * manager (cFERider::loadTextures) calls it after requesting deferred files.
 *
 * @param bank  the bank (0-9)
 */
void cFEBoltFileManager::startDeferredPartTextureLoads(int bank)
{
    int keys[256];
    for (int i = 0; i < 256; i++)
        keys[i] = (bank << 16) | i;
    qsort(keys, 256, 4, (int (*)(const void*, const void*))compareDeferredPartTextureFiles);
    for (int i = 0; i < 256; i++) {
        unsigned short idx = keys[i] & 0xFFFF;
        tBoltFile* slot = &mFiles[bank][idx];
        if (slot->stamp != 0 || slot->fileType != kBoltFileType_PartTexture)
            break;
        slot->stamp = mNextStamp[bank]++;
        if (mNumLoadThreads <= 0 && slot->flags == kBoltFileFlag_Queued)
            loadFile(bank, idx);
    }
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", isBankIdle__18cFEBoltFileManageri);
#ifdef SKIP_ASM
/**
 * Returns whether a bank of the FE file cache has no load in flight or queued.
 *
 * @param bank  the bank (0-9)
 * @return false when any slot is loading or queued (state kBoltFileFlag_Loading / kBoltFileFlag_Queued, or a
 *         negative state), else true
 */
bool cFEBoltFileManager::isBankIdle(int bank)
{
    for (int i = 0; i < 0x100; i++) {
        if ((unsigned int)mFiles[bank][i].flags >= 2) return false;
    }
    return true;
}
#endif
//100%
INCLUDE_ASM("fe/feboltfilemanager", isFileLoading__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns whether a slot of the FE file cache is loading (state kBoltFileFlag_Loading).
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 * @return true while the load is in flight, else false
 */
bool cFEBoltFileManager::isFileLoading(int bank, int i)
{
    return mFiles[bank][i].flags == kBoltFileFlag_Loading;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", isFileLoaded__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns whether a slot of the FE file cache is loaded (state kBoltFileFlag_Done).
 *
 * @param bank  the bank (0-9)
 * @param slotIndex  the slot index
 * @return true when loaded, else false
 */
bool cFEBoltFileManager::isFileLoaded(int bank, int slotIndex)
{
    return mFiles[bank][slotIndex].flags == kBoltFileFlag_Done;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getFileName__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns a slot's file name in the FE file cache.
 *
 * Returns 0 only for state kBoltFileFlag_Invalid (-1), which the cache's own functions never set.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 * @return the name buffer, or 0
 */
char* cFEBoltFileManager::getFileName(int bank, int i)
{
    if (mFiles[bank][i].flags == kBoltFileFlag_Invalid) return 0;
    return mFiles[bank][i].fileName;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getFileDataValue__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns a slot's file data in the FE file cache once it is loaded.
 *
 * The view calls the data pointer at +0x104 `value`; cFEBoltFileManager::getFileData is the same lookup typed as a pointer.
 *
 * @param bank  the bank (0-9)
 * @param slotIndex  the slot index
 * @return the data pointer as an int when the state is kBoltFileFlag_Done, else 0
 */
void* cFEBoltFileManager::getFileDataValue(int bank, int slotIndex)
{
    if (mFiles[bank][slotIndex].flags != kBoltFileFlag_Done) {
        return 0;
    }
    return mFiles[bank][slotIndex].dataPtr;
}
#endif

//100%
INCLUDE_ASM("fe/feboltfilemanager", getFileData__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns a slot's file data in the FE file cache once it is loaded (state kBoltFileFlag_Done), else 0.
 *
 * Same as cFEBoltFileManager::getFileDataValue, typed as a pointer.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 * @return the data, or 0
 */
void* cFEBoltFileManager::getFileData(int bank, int i)
{
    if (mFiles[bank][i].flags != kBoltFileFlag_Done) return 0;
    return mFiles[bank][i].dataPtr;
}
#endif
//100%
INCLUDE_ASM("fe/feboltfilemanager", detachFileData__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Detaches a slot's file data from the FE file cache and returns it.
 *
 * Clears the slot's data and size and subtracts the size from mMemUsed; state, name and use count stay. The
 * reward database (cBERewardDB::update) takes the block this way and then drops its use with cFEBoltFileManager::releaseFile, which frees the
 * now empty slot.
 *
 * @param bank  the bank (0-9)
 * @param slotIndex  the slot index
 * @return the data pointer as an int (the caller now owns it)
 */
void* cFEBoltFileManager::detachFileData(int bank, int slotIndex)
{
    void* data = mFiles[bank][slotIndex].dataPtr;
    mFiles[bank][slotIndex].dataPtr = 0;
    mMemUsed -= mFiles[bank][slotIndex].fileSize;
    mFiles[bank][slotIndex].fileSize = 0;
    return data;
}
#endif
//100%
INCLUDE_ASM("fe/feboltfilemanager", getFileType__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns a slot's file type (+0x110, as passed to cFEBoltFileManager_requestFile) in the FE file cache.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 * @return the type
 */
int cFEBoltFileManager::getFileType(int bank, int i)
{
    return mFiles[bank][i].fileType;
}
#endif
//100%
INCLUDE_ASM("fe/feboltfilemanager", getUseCount__18cFEBoltFileManagerii);
#ifdef SKIP_ASM
/**
 * Returns a slot's use count (+0x114, `timer` in the views) in the FE file cache.
 *
 * @param bank  the bank (0-9)
 * @param i  the slot index
 * @return the use count
 */
int cFEBoltFileManager::getUseCount(int bank, int i)
{
    return mFiles[bank][i].refCount;
}
#endif
