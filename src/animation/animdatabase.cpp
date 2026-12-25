#include "common.h"
#include "animation/animdatabase.h"
#include "animation/adfdatasource.h"
#include "render/ps2graphicsman.h"
#include "bx/memory.h"
#include "libc.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("animation/animdatabase", gGenCacheBucket);
#ifdef SKIP_ASM
// PORT: operator_new__FUi is the game's tagged allocator (size, tag, flags, d); bound by asm label
// as operator new[] so the new-expressions below compute their destination before the call.



// Typed views of the pool tables (declared as int[] later in this unit).
extern tCmpChanCache* gChanCache_310F18[] __asm__("gChanCache");
extern tCmpChanCache* gChanCacheLRU_310F18[] __asm__("gChanCacheLRU");

/**
 * Allocates one channel-cache bucket: 20 nodes in a circular list, each with room for n channels.
 *
 * The 0x24-byte nodes and their n x 0x14-byte element buffers are tagged "AnimChanCache"; every node starts
 * unowned. The ring is stored in gChanCache[bank] and its head (the next node to reuse) in gChanCacheLRU[bank].
 *
 * @param bank  bucket number (On Tour: partID; cAdfDataSource_getFramePartData passes a block's kind byte)
 * @param n  number of channels per node (On Tour: numChan)
 * @return the first node, which is also the new head
 */
extern "C" tCmpChanCache* gGenCacheBucket(int bank, int n)
{
    gChanCache_310F18[bank] = new ("AnimChanCache", 0x20000000, 0) tCmpChanCache[20];
    for (int i = 0; i < 20; i++)
    {
        gChanCache_310F18[bank][i].next = &gChanCache_310F18[bank][i] + 1;
        gChanCache_310F18[bank][i].prev = &gChanCache_310F18[bank][i] - 1;
        gChanCache_310F18[bank][i].animChunk = 0;
        gChanCache_310F18[bank][i].cmpAccess.mChannels = new ("AnimChanCache", 0x20000000, 0) tCmpChannel[n];
    }
    gChanCache_310F18[bank][0].prev = &gChanCache_310F18[bank][19];
    gChanCache_310F18[bank][19].next = gChanCache_310F18[bank];
    return gChanCacheLRU_310F18[bank] = gChanCache_310F18[bank];
}
#endif

//100%
INCLUDE_ASM("animation/animdatabase", __13cAnimDataBase);
#ifdef SKIP_ASM
// PORT: prototype mismatch. cAnimDataBase::initChanCache is defined later in the unit as (void), but this
// caller passes the model in $4.
void cAnimDataBase_initChanCache_1(void* self) __asm__("initChanCache__13cAnimDataBase");

/**
 * Constructs the animation database: makes it the global instance, zeroes it and clears the channel cache.
 *
 * Stores the object in cAnimDataBase_TheAnimDataBase (whose start is the bank table cScriptAnimBankManager_LinkBank() installs banks
 * into), zero-fills its 0x3FC bytes (memset) and calls cAnimDataBase::initChanCache().
 */
cAnimDataBase::cAnimDataBase()
{
    cAnimDataBase_TheAnimDataBase = (cAnimDataBase*)(this);
    memset(this, 0, 0x3FC);
    cAnimDataBase_initChanCache_1(this);
}
#endif

//100%
INCLUDE_ASM("animation/animdatabase", _$_13cAnimDataBase);
#ifdef SKIP_ASM
// cAnimDataBase::purgeChanCache ignores its argument (matched as (void)); the call here passes self in a0.

/**
 * Destroys the animation database: clears cAnimDataBase_TheAnimDataBase and frees the channel cache.
 *
 * Calls cAnimDataBase::purgeChanCache (passing the object, which it ignores) and frees the object with operator_delete when bit 0 of
 * g++'s delete flag is set. Reverse of cAnimDataBase::cAnimDataBase.
 */
cAnimDataBase::~cAnimDataBase()
{
    cAnimDataBase_TheAnimDataBase = 0;
    purgeChanCache();
}
#endif

//100%
INCLUDE_ASM("animation/animdatabase", initChanCache__13cAnimDataBase);
#ifdef SKIP_ASM
extern int gChanCache[];
extern int gChanCacheLRU[];

/**
 * Clears the 48 bucket pointers in both tables of the animation channel cache.
 *
 * Zeroes gChanCache[i] and gChanCacheLRU[i] for i 0-47: the bucket node rings gGenCacheBucket() allocates and their
 * current nodes. It takes no parameters here, though On Tour declares it as a cAnimDataBase method.
 */
void cAnimDataBase::initChanCache()
{
    for (int i = 0; i < 48; i++)
    {
        gChanCache[i] = 0;
        gChanCacheLRU[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("animation/animdatabase", purgeChanCache__13cAnimDataBase);
#ifdef SKIP_ASM
struct sAnimNode_311110
{
    unsigned char* owner;       // 0x00
    void* data;                 // 0x04
    char pad8[0x14];
    sAnimNode_311110* prev;     // 0x1C
    sAnimNode_311110* next;     // 0x20
};

// Typed views of the pool tables (declared as int[] in this unit).
extern sAnimNode_311110* gChanCache_311110[] __asm__("gChanCache");
extern sAnimNode_311110* gChanCacheLRU_311110[] __asm__("gChanCacheLRU");

/**
 * Frees the animation channel cache: every allocated bucket of gChanCache, its nodes' data and the bucket itself.
 *
 * For each of the 48 buckets that is non-null, each of its 20 nodes (0x24 bytes) gets its owner's byte at +0x5 set to
 * 0xFF (no cached node) and its data freed with cMemMan_free; then the bucket array is freed and gChanCache[bank] and
 * gChanCacheLRU[bank] (the bucket's current node) are zeroed. Called by cAnimDataBase::~cAnimDataBase and before animation data is
 * unloaded (scripter/scanimmgr, fe/fereal, ai/ai).
 */
void cAnimDataBase::purgeChanCache()
{
    for (int bank = 0; bank < 48; bank++)
    {
        if (gChanCache_311110[bank] != 0)
        {
            for (int i = 0; i < 20; i++)
            {
                if (gChanCache_311110[bank][i].owner != 0)
                {
                    gChanCache_311110[bank][i].owner[5] = 0xFF;
                }
                if (gChanCache_311110[bank][i].data != 0)
                {
                    cMemMan_free(gChanCache_311110[bank][i].data);
                }
            }
            if (gChanCache_311110[bank] != 0)
            {
                cMemMan_free(gChanCache_311110[bank]);
            }
            gChanCache_311110[bank] = 0;
            gChanCacheLRU_311110[bank] = 0;
        }
    }
}
#endif
