#include "common.h"
#include "ealib/snd.h"
#include "sound/bankmonitor.h"
#include "sound/bankmanager.h"
#include "sound/streamsys.h"
#include "main/game.h"
#include "sound/ps2soundman.h"
#include "sound/crowdsys.h"
#include "sound/ssxaudio.h"
#include "be/beintoption.h"
#include "be/beintnewrace.h"
#include "scripter/ssxscriptengine.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "object/instancenode.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "replay/replay.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/dtsenc.h"
#include "ealib/system.h"
#include "fe/ovstate.h"

#ifdef SKIP_ASM
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", __16cPS2SoundManager);
#ifdef SKIP_ASM
/**
 * Constructs the PS2 sound manager.
 *
 * Resets the state: no mSoundHeap, driver mode mModeGroup 0, mMainMemHighAddr -1, empty unused-node and free-block
 * lists (mUnusedNodeHead / mFreeNodeHead -1) and load limits off (mMemLoadLimited 0). The nodes are set up later by
 * Init.
 */
cPS2SoundManager::cPS2SoundManager()
{
    mSoundHeap = 0;
    mModeGroup = 0;
    mMainMemHighAddr = -1;
    mUnusedNodeHead = -1;
    mMemLoadLimited = 0;
    mFreeNodeHead = -1;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", _$_16cPS2SoundManager);
#ifdef SKIP_ASM
/**
 * Destroys the PS2 sound manager, freeing its sound heap (cMemMan_free) when it has one.
 */
cPS2SoundManager::~cPS2SoundManager()
{
    void* soundHeap = mSoundHeap;
    if (soundHeap != 0) {
        cMemMan_free(soundHeap);
    }
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", Init__16cPS2SoundManageri);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d), like cMemMan_alloc.
extern "C" int SNDSYS_getLargestUnusedMem(int* out);

/**
 * Initialises the PS2 sound manager: allocates its sound heap and resets the sound-memory node list.
 *
 * Allocates mSoundHeap (0x32000 bytes, tag "mSoundHeap"), calls System_VectorToReal5, applies @p mode with the virtual
 * SetMode, registers the heap with SNDSYSI_init (flags 0x80303), then links the 32 sound-memory nodes into a free
 * list (each with no address range and size 0; free head 31, +0x318 = -1) and records the main-memory high address from
 * SNDSYS_getLargestUnusedMem in mMainMemHighAddr.
 *
 * @param mode  the sound mode (On Tour eSOUNDDEF_MODE mode)
 */
void cPS2SoundManager::Init(int mode)
{
    mSoundHeap = operator_new(0x32000, "mSoundHeap", 0, 0);
    System_VectorToReal5();
    SetMode(mode);
    SNDSYSI_init(mSoundHeap, 0x32000, 0x80303);
    mUnusedNodeHead = 31;
    mFreeNodeHead = -1;
    for (int i = 31; i >= 0; i--) {
        mNodes[i].index = i;
        mNodes[i].lowAddr = -1;
        mNodes[i].highAddr = -1;
        mNodes[i].size = 0;
        mNodes[i].state = 0;
        mNodes[i].next = i - 1;
    }
    mMemLoadLimited = 0;
    int blockAddr = 0;
    int blockSize = SNDSYS_getLargestUnusedMem(&blockAddr);
    mMainMemHighAddr = blockAddr + blockSize;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", SetMode__16cPS2SoundManageri);
#ifdef SKIP_ASM
/**
 * Switches the sound driver configuration for an audio mode.
 *
 * Fills a driver configuration (SNDSYS_getopts defaults, then rates 36000/24000 and fixed levels) with per-mode voice
 * and buffer counts: mode 3 (calls DTSENC_install, records mModeGroup = 2), mode 2 and modes 0/1 (record mModeGroup =
 * 1), and applies it with SNDSYS_setopts; any other mode applies the defaults. Likely bug: the early return tests the
 * other group's value (mode 3 returns 1 when mModeGroup is 1, modes 0-2 when it is 2), so re-applying the current
 * setting goes through and switching between the two groups never does.
 *
 * @param mode  the audio mode (On Tour eSOUNDDEF_MODE mode)
 * @return 1 when the call was refused, 2 when the configuration was applied (On Tour eSOUNDMANAGER_SETMODE)
 */
int cPS2SoundManager::SetMode(int mode)
{
    SNDSYSOPTS cfg;
    SNDSYS_getopts((struct SNDSYSOPTS*)(&cfg));
    cfg.set.outputrate = 36000;
    cfg.set.outputrateiopcpu = 24000;
    cfg.set.loadiopmodules = 0;
    cfg.set.resamplequality = 50;
    cfg.set.iopcpuresamplequality = 50;
    cfg.set.maxbanks = 20;
    switch (mode) {
    case 3:
        if (mModeGroup == 1) return 1;
        cfg.set.voicesmaincpu = 0x10;
        cfg.set.voicesiopcpu = 8;
        cfg.set.voicesspu = 0x18;
        cfg.set.outputchannels = 4;
        cfg.set.numrendermodes = 3;
        cfg.set.rendermode[0] = 40;
        cfg.set.rendermode[1] = 288;
        cfg.set.rendermode[2] = 36;
        cfg.set.outputspdifmode = 2;
        DTSENC_install();
        mModeGroup = 2;
        break;
    case 2:
        if (mModeGroup == 2) return 1;
        cfg.set.voicesmaincpu = 0x10;
        cfg.set.voicesiopcpu = 8;
        cfg.set.voicesspu = 0x30;
        cfg.set.outputspdifmode = 1;
        cfg.set.outputchannels = 2;
        cfg.set.numrendermodes = 6;
        cfg.set.rendermode[0] = 72;
        cfg.set.rendermode[1] = 320;
        cfg.set.rendermode[2] = 68;
        cfg.set.rendermode[3] = 40;
        cfg.set.rendermode[4] = 288;
        cfg.set.rendermode[5] = 36;
        mModeGroup = 1;
        break;
    case 0:
    case 1:
        if (mModeGroup == 2) return 1;
        cfg.set.voicesmaincpu = 0x10;
        cfg.set.voicesiopcpu = 8;
        cfg.set.voicesspu = 0x30;
        cfg.set.outputspdifmode = 1;
        cfg.set.outputchannels = 2;
        cfg.set.numrendermodes = 3;
        cfg.set.rendermode[0] = 40;
        cfg.set.rendermode[1] = 288;
        cfg.set.rendermode[2] = 36;
        mModeGroup = 1;
        break;
    }
    SNDSYS_setopts((struct SNDSYSOPTS*)(&cfg));
    return 2;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", Shutdown__16cPS2SoundManager);
#ifdef SKIP_ASM
/**
 * Shuts the PS2 sound manager down and releases its sound heap.
 *
 * Clears the sound-memory load limits (SNDSYS_setMemLimits(-1, -1)), restores the sound library (SNDSYS_restore), frees
 * mSoundHeap if set and zeroes it.
 */
void cPS2SoundManager::Shutdown()
{
    void* soundHeap;
    SNDSYS_setMemLimits(-1, -1);
    SNDSYS_restore();
    soundHeap = mSoundHeap;
    if (soundHeap != 0) {
        cMemMan_free(soundHeap);
    }
    mSoundHeap = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("sound/ps2soundman", Construct__13cSoundManager);
#ifdef SKIP_ASM
/**
 * Creates the platform sound manager: a cPS2SoundManager in 800 bytes tagged "PS2SoundManager".
 *
 * cSoundSys::cSoundSys calls it.
 *
 * @return the new cPS2SoundManager
 */
cSoundManager* cSoundManager::Construct()
{
    return new ("PS2SoundManager", 0, 0) cPS2SoundManager;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", AllocSoundMem__16cPS2SoundManageri);
#ifdef SKIP_ASM
// The unit defines cPS2SoundManager::TakeUnusedNode with its own entry/pool view types; bind this unit's struct view.

/**
 * Allocates a block of sound memory and returns its handle.
 *
 * First walks the free-block list (mFreeNodeHead, sorted by address): a block of exactly @p size is marked used and
 * unlinked, a bigger one is split (a new node from cPS2SoundManager::TakeUnusedNode takes its top @p size bytes). Otherwise carves the
 * block off the top of main sound memory: fails with -1 when SNDSYS_getLargestUnusedMem reports less free memory than @p size, with
 * -2 while load limits are on (mMemLoadLimited), else lowers mMainMemHighAddr by @p size and tells the driver
 * (SNDSYS_setMemLimits). No check that cPS2SoundManager::TakeUnusedNode found a node. Likely bug: an exact fit at the head of the free list is
 * never unlinked (mFreeNodeHead keeps pointing at the now-used node, whose next is cleared), so the rest of the free
 * list is lost and the next request of that size gets the same block again.
 *
 * @param size  bytes wanted
 * @return the node index (the memory handle), -1 when out of memory, -2 while load limits are set
 */
int cPS2SoundManager::AllocSoundMem(int size)
{
    int i = mFreeNodeHead;
    if (i >= 0) {
        tPS2SoundMemNode* prev = 0;
        tPS2SoundMemNode* ps2SoundMemNode = &((&mNodes[0]))[i];
        for (;;) {
            if (ps2SoundMemNode->size == size) {
                ps2SoundMemNode->state = 2;
                if (prev) {
                    prev->next = ps2SoundMemNode->next;
                }
                ps2SoundMemNode->next = -1;
                return ps2SoundMemNode->index;
            }
            if (size < ps2SoundMemNode->size) {
                tPS2SoundMemNode* n = TakeUnusedNode();
                int top = ps2SoundMemNode->highAddr;
                n->state = 2;
                n->next = -1;
                n->highAddr = top;
                n->lowAddr = top - size;
                n->size = size;
                ps2SoundMemNode->highAddr = top - size;
                ps2SoundMemNode->size -= size;
                return n->index;
            }
            if (ps2SoundMemNode->next < 0) break;
            prev = ps2SoundMemNode;
            ps2SoundMemNode = &((&mNodes[0]))[ps2SoundMemNode->next];
        }
    }
    int avail = 0;
    if (SNDSYS_getLargestUnusedMem(&avail) < size) {
        return -1;
    }
    if (mMemLoadLimited != 0) {
        return -2;
    }
    tPS2SoundMemNode* n = TakeUnusedNode();
    int top = mMainMemHighAddr;
    n->state = 2;
    n->lowAddr = top - size;
    n->next = -1;
    n->highAddr = top;
    n->size = size;
    SNDSYS_setMemLimits(-1, mMainMemHighAddr -= size);
    return n->index;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", DeallocSoundMem__16cPS2SoundManageri);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Frees a block of sound memory allocated by cPS2SoundManager::AllocSoundMem (cPS2SoundManager::AllocSoundMem).
 *
 * Marks node @p memHandle free. A block at mMainMemHighAddr goes back to main memory (cPS2SoundManager::FreeTopBlock), followed by every
 * free block that now sits at the new top; any other block is inserted into the free-block list (mFreeNodeHead) in
 * address order.
 *
 * @param memHandle  the memory handle (node index) AllocSoundMem returned (On Tour memHandle)
 */
void cPS2SoundManager::DeallocSoundMem(int memHandle)
{
    tPS2SoundMemNode* n = &((&mNodes[0]))[memHandle];
    n->state = 1;
    if (n->lowAddr == mMainMemHighAddr) {
        FreeTopBlock(n);
        while (mFreeNodeHead >= 0) {
            tPS2SoundMemNode* ps2SoundMemNode = &((&mNodes[0]))[mFreeNodeHead];
            if (ps2SoundMemNode->lowAddr != mMainMemHighAddr) return;
            mFreeNodeHead = ps2SoundMemNode->next;
            FreeTopBlock(ps2SoundMemNode);
        }
    } else if (mFreeNodeHead < 0) {
        n->next = mFreeNodeHead;
        mFreeNodeHead = n->index;
    } else {
        tPS2SoundMemNode* prev = 0;
        tPS2SoundMemNode* freeNode = &((&mNodes[0]))[mFreeNodeHead];
        for (;;) {
            if (n->lowAddr < freeNode->lowAddr) {
                if (prev) {
                    n->next = prev->next;
                    prev->next = n->index;
                } else {
                    n->next = mFreeNodeHead;
                    mFreeNodeHead = n->index;
                }
                return;
            }
            if (freeNode->next < 0) {
                freeNode->next = n->index;
                n->next = -1;
                return;
            }
            prev = freeNode;
            freeNode = &((&mNodes[0]))[freeNode->next];
        }
    }
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", SetSoundMemLoadLimits__16cPS2SoundManageri);
#ifdef SKIP_ASM
/**
 * Restricts sound-memory loading to one memory node's address range.
 *
 * Sets +0x31C to 1 and calls SNDSYS_setMemLimits with the node's lowAddr and highAddr.
 *
 * @param memHandle  index of the sound-memory node
 */
void cPS2SoundManager::SetSoundMemLoadLimits(int memHandle)
{
    mMemLoadLimited = 1;
    tPS2SoundMemNode* ps2SoundMemNode = &((&mNodes[0]))[memHandle];
    SNDSYS_setMemLimits(ps2SoundMemNode->lowAddr, ps2SoundMemNode->highAddr);
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", RestoreSoundMemLoadLimits__16cPS2SoundManager);
#ifdef SKIP_ASM
/**
 * Lifts the sound-memory load limit set by cPS2SoundManager::SetSoundMemLoadLimits.
 *
 * Calls SNDSYS_setMemLimits(-1, mMainMemHighAddr) and clears +0x31C.
 */
void cPS2SoundManager::RestoreSoundMemLoadLimits()
{
    SNDSYS_setMemLimits(-1, mMainMemHighAddr);
    mMemLoadLimited = 0;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", TakeUnusedNode__16cPS2SoundManager);
#ifdef SKIP_ASM
/**
 * Takes a node from the PS2 sound manager's chain of unused memory nodes (mUnusedNodeHead), or returns 0 when none is
 * left.
 *
 * The node is unlinked (next = -1). cPS2SoundManager::AllocSoundMem uses it.
 *
 * @return the node (tPS2SoundMemNode), or 0
 */
tPS2SoundMemNode* cPS2SoundManager::TakeUnusedNode()
{
    int i = mUnusedNodeHead;
    if (i < 0) {
        return 0;
    }
    tPS2SoundMemNode* ps2SoundMemNode = &((&mNodes[0]))[i];
    mUnusedNodeHead = ps2SoundMemNode->next;
    ps2SoundMemNode->next = -1;
    return ps2SoundMemNode;
}
#endif

//100%
INCLUDE_ASM("sound/ps2soundman", FreeTopBlock__16cPS2SoundManagerP16tPS2SoundMemNode);
#ifdef SKIP_ASM
/**
 * Returns the block at the top of main sound memory to the pool and puts its node back on the unused chain.
 *
 * mMainMemHighAddr becomes the node's highAddr; the node's lowAddr / highAddr become -1, size and state 0 (unused), and
 * it is pushed on mUnusedNodeHead. Unless load limits are set (mMemLoadLimited), SNDSYS_setMemLimits(-1, mMainMemHighAddr)
 * applies the new limit. cPS2SoundManager::DeallocSoundMem calls it.
 *
 * @param memNode  the memory node
 */
void cPS2SoundManager::FreeTopBlock(tPS2SoundMemNode* memNode)
{
    mMainMemHighAddr = memNode->highAddr;
    memNode->lowAddr = -1;
    memNode->highAddr = -1;
    memNode->size = 0;
    memNode->state = 0;
    memNode->next = mUnusedNodeHead;
    mUnusedNodeHead = memNode->index;
    if (mMemLoadLimited == 0) {
        SNDSYS_setMemLimits(-1, mMainMemHighAddr);
    }
}
#endif
