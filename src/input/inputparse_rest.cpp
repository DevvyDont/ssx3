#include "vtable.h"
#include "common.h"
#include "input/ps2pad.h"
#include "intersect/aifwddiff.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
void cMemMan_free(void* ptr);
#endif

//100%
INCLUDE_ASM("input/inputparse_rest", cAIFwdDiffCache_cAIFwdDiffCache__FPv);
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
INCLUDE_ASM("input/inputparse_rest", _$_15cAIFwdDiffCache);
#ifdef SKIP_ASM
/**
 * Destroys an AI forward-difference cache: frees its node array and hash table and, when asked, the cache itself.
 *
 * Frees the words at +0x0 and +0x8 with cMemMan_free when set, then calls operator delete when bit 0 of g++'s delete
 * flag is set. Called by cBXNash_purgeTheAIFwdDiffCache.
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
