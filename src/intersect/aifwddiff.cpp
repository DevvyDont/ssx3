#include "vtable.h"
#include "common.h"
#include "input/ps2pad.h"
#include "intersect/aifwddiff.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"
#include "object/rollermodifier.h"
#include "bx/math3d.h"
#include "render/ps2graphicsman.h"
#include "world/patchrecord.h"
#include "render/lightman.h"

#ifdef SKIP_ASM
void cMemMan_free(void* ptr);
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", __15cAIFwdDiffCache);
#ifdef SKIP_ASM
/**
 * Constructs an AI forward-difference cache by zeroing its four words.
 */
cAIFwdDiffCache::cAIFwdDiffCache()
{
    mCache = 0;
    mAgeQueue = 0;
    mPatchHash = 0;
    mHashSize = 0;
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", _$_15cAIFwdDiffCache);
#ifdef SKIP_ASM
/**
 * Destroys an AI forward-difference cache: frees its node array and hash table and, when asked, the cache itself.
 *
 * Frees the words at +0x0 and +0x8 with cMemMan_free when set, then calls operator delete when bit 0 of g++'s delete
 * flag is set. Called by cBXNash::purgeTheAIFwdDiffCache.
 */
cAIFwdDiffCache::~cAIFwdDiffCache()
{
    if (*(void**)this != 0) {
        cMemMan_free(*(void**)this);
    }
    if (mPatchHash != 0) {
        cMemMan_free(mPatchHash);
    }
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAIFwdDiffCache__cAIFwdDiffCache(cAIFwdDiffCache* self, int flags) __asm__("_$_15cAIFwdDiffCache");
extern "C" void cAIFwdDiffCache__cAIFwdDiffCache(cAIFwdDiffCache* self, int flags)
{
    self->cAIFwdDiffCache::~cAIFwdDiffCache();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("intersect/aifwddiff", Init__15cAIFwdDiffCachei);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" void __10tAIFwdDiff(void* self);


/**
 * Sets up the AI forward-difference cache: a ring of empty entries ("AIFwdDiffCache") and a hash table of
 * 2n+13 buckets.
 *
 * @param n  number of cache entries (On Tour num)
 */
void cAIFwdDiffCache::Init(int n)
{
    tAIFwdDiff* mem = (tAIFwdDiff*)operator_new(n * sizeof(tAIFwdDiff), "AIFwdDiffCache", 0, 0);
    tAIFwdDiff* entry = mem;
    for (int k = n - 1; k != -1; k--, entry++) {
        __10tAIFwdDiff(entry);
    }
    mCache = mem;
    for (int i = 0; i < n; i++) {
        mCache[i].mNext = &mCache[i] + 1;
        mCache[i].mPrev = &mCache[i] - 1;
        mCache[i].mKey = tAIFwdDiff::kUnusedKey;
    }
    mCache[0].mPrev = (mCache) + n - 1;
    mCache[n - 1].mNext = (mCache);
    mHashSize = n * 2 + 13;
    mAgeQueue = mCache;
    mPatchHash = (tAIFwdDiff**)operator_new(((int)mHashSize) * 4, "AIFwdDiffHash", 0x80000000, 0);
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", GetFwdDiff__15cAIFwdDiffCacheRC12tPatchRecordPP10tAIFwdDiff);
#ifdef SKIP_ASM
extern "C" void RemoveFromHash__15cAIFwdDiffCacheP10tAIFwdDiff(void* self, void* node);
extern "C" void AddToHash__15cAIFwdDiffCacheP10tAIFwdDiff(cAIFwdDiffCache* table, tAIFwdDiff* node);
extern "C" void TesselatePatch__15cAIFwdDiffCacheRC12tPatchRecordP10tAIFwdDiff(cAIFwdDiffCache* self, tPatchRecord* src, tAIFwdDiff* node);



static inline int cAIFwdDiffCache_GetFwdDiff_less(unsigned int a, unsigned int b) { return a < b; }

/**
 * Returns the forward-difference tessellation of a terrain patch from the AI cache, building it when it is not cached.
 *
 * Looks the patch's key (m_RID) up in its hash bucket (key modulo the bucket count mHashSize; chains are sorted by
 * key). On a hit the node is moved to the tail of the age queue (cAIFwdDiffCache::MoveToAgeQueueTail). On a miss the
 * oldest node (mAgeQueue) is reused: it
 * is taken out of the hash (cAIFwdDiffCache::RemoveFromHash), given the key, hashed again (cAIFwdDiffCache::AddToHash), the age queue head moves on,
 * and the patch is tessellated into it (cAIFwdDiffCache::TesselatePatch). Called by cOverlapList::terrainIntersect and
 * TerrainCallback::intersectpatch.
 *
 * @param src  the terrain patch record (On Tour const tPatchRecord&)
 * @param out  receives the cache node (On Tour ppFwdDiff)
 */
void cAIFwdDiffCache::GetFwdDiff(const tPatchRecord& src, tAIFwdDiff** out)
{
    unsigned int key = src.m_RID;
    tAIFwdDiff* n = mPatchHash[key % mHashSize];
    while (n != 0 && !cAIFwdDiffCache_GetFwdDiff_less(key, n->mKey)) {
        if (n->mKey == key) {
            MoveToAgeQueueTail(n);
            *out = n;
            return;
        }
        n = n->mHashLink;
    }
    n = (mAgeQueue);
    RemoveFromHash(n);
    n->mKey = key;
    AddToHash(n);
    mAgeQueue = n->mNext;
    TesselatePatch(src, n);
    *out = n;
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", MoveToAgeQueueTail__15cAIFwdDiffCacheP10tAIFwdDiff);
#ifdef SKIP_ASM
/**
 * Moves an AI forward-difference cache node to the tail of the age queue, making it the most recently used.
 *
 * The queue is circular with its head (oldest) at +0x4: if the node is the head the head just moves on, if it is
 * already the tail (head->prev) nothing changes, otherwise it is unlinked and reinserted before the head.
 *
 * @param n  the node (On Tour node)
 */
void cAIFwdDiffCache::MoveToAgeQueueTail(tAIFwdDiff* n)
{
    if (mAgeQueue == n) {
        mAgeQueue = n->mNext;
        return;
    }
    if (mAgeQueue->mPrev == n) {
        return;
    }
    n->mPrev->mNext = n->mNext;
    n->mNext->mPrev = n->mPrev;
    n->mPrev = mAgeQueue->mPrev;
    n->mNext = mAgeQueue;
    mAgeQueue->mPrev->mNext = n;
    mAgeQueue->mPrev = n;
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", RemoveFromHash__15cAIFwdDiffCacheP10tAIFwdDiff);
#ifdef SKIP_ASM
static inline int less_7B30(unsigned int a, unsigned int b) { return a < b; }

/**
 * Removes an AI forward-difference cache node from the patch hash table.
 *
 * Does nothing for an unused node (key tAIFwdDiff::kUnusedKey). Otherwise walks the node's bucket (key modulo
 * mHashSize; the chain is sorted by key, so the walk stops at a larger key) and unlinks the entry with the node's key.
 *
 * @param node  the node (On Tour node)
 */
void cAIFwdDiffCache::RemoveFromHash(tAIFwdDiff* node)
{
    unsigned int key = node->mKey;
    if (key == tAIFwdDiff::kUnusedKey)
        return;
    tAIFwdDiff** link = &mPatchHash[key % mHashSize];
    if (*link == 0)
        return;
    tAIFwdDiff* n = *link;
    while (n != 0 && !less_7B30(key, n->mKey)) {
        if (n->mKey == key) {
            *link = n->mHashLink;
            return;
        }
        link = &(*link)->mHashLink;
        n = *link;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", AddToHash__15cAIFwdDiffCacheP10tAIFwdDiff);
#ifdef SKIP_ASM
/**
 * Adds an AI forward-difference cache node to the patch hash table, keeping its bucket sorted by key.
 *
 * The bucket is the node's key modulo the bucket count (mHashSize); the node goes before the first entry with a larger key.
 *
 * @param node  the node (On Tour anode)
 */
void cAIFwdDiffCache::AddToHash(tAIFwdDiff* node)
{
    unsigned int key = node->mKey;
    tAIFwdDiff** link = &mPatchHash[key % mHashSize];
    for (;;) {
        tAIFwdDiff* cur = *link;
        if (cur == 0 || key < cur->mKey) {
            *link = node;
            node->mHashLink = cur;
            return;
        }
        link = &cur->mHashLink;
    }
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", TesselatePatch__15cAIFwdDiffCacheRC12tPatchRecordP10tAIFwdDiff);
#ifdef SKIP_ASM
extern "C" void InitializeCache__15cAIFwdDiffCacheP10tAIFwdDiff(cAIFwdDiffCache* self, tAIFwdDiff* a);
extern "C" void vu0_waitReadVi1(void* t);
struct sGp2930 { int a, b; };
extern sGp2930 vu0_context; // placeholder: target is a raw $gp+0x2930 reference

/**
 * Tessellates a terrain patch into an AI forward-difference cache node on VU0.
 *
 * Loads the patch's 16 control points (+0x40) into VU0 and starts its micro-program (vu0_runProgramWithMatrices), resets the node's
 * cached face data (cAIFwdDiffCache::InitializeCache) while VU0 runs, waits for it (vu0_waitReadVi1) and copies the 10 x 10 evaluated
 * vertices from VU0 memory into the node (+0x10, vu0_readDataMemory). The object at $gp+0x2930 passed to the VU0 helpers is
 * not used by them. Called by cAIFwdDiffCache::GetFwdDiff on a cache miss.
 *
 * @param patch  the terrain patch record (On Tour const tPatchRecord&)
 * @param fwdDiff  the cache node to fill (On Tour node)
 */
void cAIFwdDiffCache::TesselatePatch(const tPatchRecord& patch, tAIFwdDiff* fwdDiff)
{
    sGp2930* patchEval = &vu0_context;
    vu0_runProgramWithMatrices(patchEval, (const t4Matrix*)patch.m_fBm0);
    InitializeCache(fwdDiff);
    vu0_waitReadVi1(patchEval);
    vu0_readDataMemory(patchEval, (t4Vector*)fwdDiff->mVertex);
}
#endif

//100%
INCLUDE_ASM("intersect/aifwddiff", InitializeCache__15cAIFwdDiffCacheP10tAIFwdDiff);
#ifdef SKIP_ASM
/**
 * Clears the face data of an AI forward-difference cache node: marks every entry as not yet computed.
 *
 * Sets the first float of each of the three leading vectors of the 81 entries at +0x650 and the 9 entries at +0x1A90
 * (0x40 bytes each) to 1e10. Called by cAIFwdDiffCache::TesselatePatch before the patch is evaluated.
 *
 * @param patch  the cache node (On Tour node; despite the name not a patch)
 */
void cAIFwdDiffCache::InitializeCache(tAIFwdDiff* patch)
{
    float* cell = (float*)(&patch->mInfo[0][0]);
    int n = 80;
    do {
        cell[0] = 1.0e10f;
        cell[4] = 1.0e10f;
        cell[8] = 1.0e10f;
        cell += 16;
    } while (n-- > 0);
    cell = (float*)(&patch->mLowInfo[0][0]);
    n = 8;
    do {
        cell[0] = 1.0e10f;
        cell[4] = 1.0e10f;
        cell[8] = 1.0e10f;
        cell += 16;
    } while (n-- > 0);
}
#endif
