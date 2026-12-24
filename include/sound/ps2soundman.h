#ifndef SOUND_PS2SOUNDMAN_H
#define SOUND_PS2SOUNDMAN_H
#pragma interface

// cPS2SoundManager: the PS2 sound back end owned by cSoundSys (cSoundSys::pManager): initialises the EA sound
// driver for the audio mode and runs a 32-node allocator for SPU sound RAM (bank uploads), growing down from
// mMainMemHighAddr. EA source d:/ssx/code/source/sound/ps2soundman.cpp (preview assert strings "mSoundHeap == NULL",
// "pCurrFreeNode->state == kePS2SoundMemAllocState_Free", "memHandle >= 0 && memHandle <
// kPS2SOUNDMANAGER_MAX_SOUNDMEM_ALLOCS", "pNode->lowAddr == mMainMemHighAddr", ...); preview vtable
// _vt$16cPS2SoundManager. Retail methods: sound/ps2soundman unit 0x2A8C20..0x2A9350.
//   cPS2SoundManager : cSoundManager (On Tour: an interface with only a vptr, size 0x4; On Tour's PSP version is
//   cPSPSoundManager, 0x8)
// Size 0x320 [R]: cSoundManager::Construct (cSoundManager_Construct) = ctor cPS2SoundManager_cPS2SoundManager(cMemMan_alloc(0x320,
// "PS2SoundManager")). Vtable cPS2SoundManager_vtbl: Init, SetMode, Shutdown, AllocSoundMem, DeallocSoundMem,
// SetSoundMemLoadLimits, RestoreSoundMemLoadLimits, dtor (preview cPS2SoundManager::<virtual slot 1..8>, On Tour's
// cSoundManager method order). The preview's offsets agree with retail (asserts at preview 0x27A37C..0x27AD4C).
//
// A real polymorphic class over the empty interface cSoundManager (its vptr at 0x0, the data after it). Evidence tags:
//   [R] the constructor cPS2SoundManager_cPS2SoundManager, Init cPS2SoundManager_Init (allocation tag), the
//       destructor _$_16cPS2SoundManager;
//   [P] the preview's assert strings next to the field they test;
//   [O] SSX On Tour's DWARF (cSoundManager / cPSPSoundManager: method names only);
//   [U] how the retail methods use the field.

#include "layout.h"
#include "vtable.h"
#include "bx/memman.h" /* __builtin_delete: the deleting destructor */

// One sound-RAM allocation node (0x18; our struct name, EA member names from the preview's asserts, which call the
// nodes pCurrFreeNode / pNewNode / pNode).
struct tPS2SoundMemNode {
    int index;    // 0x00 [R] Init sets node i's to i; [U] AllocSoundMem returns it as the memory handle
    int lowAddr;  // 0x04 [P] "pCurrFreeNode->lowAddr != -1 && pCurrFreeNode->highAddr != -1" (preview lw 4); [R] Init -1
    int highAddr; // 0x08 [P] same assert (preview lw 8); [R] Init -1
    int size;     // 0x0C [P] "pCurrFreeNode->size > 0" (preview lw 12); [R] Init 0
    int state;    // 0x10 [P] kePS2SoundMemAllocState_Free (1) / _Used (2) asserts (preview lw 16); [R] Init 0 (_Unused)
    int next;     // 0x14 [R] Init i - 1 (unused-node chain); [U] free-list link, -1 ends it
};

// cSoundManager [O]: On Tour's sound back-end interface (only a vptr, size 0x4), the type of cSoundSys::pManager. Its
// virtuals in On Tour's order, which is cPS2SoundManager_vtbl's [R]. Retail has no table of its own (no unit
// constructs a bare cSoundManager). It declares no destructor ([O] none in its DWARF, unlike cPSPSoundManager's):
// cPS2SoundManager's virtual destructor is that class's own last slot (8), cPS2SoundManager's ctor and dtor store
// only cPS2SoundManager_vtbl, and cSoundSys's destructor deletes the manager without a virtual call.
struct cSoundManager {
    static cSoundManager* Construct() __asm__("cSoundManager_Construct");
    // Retail has no body for these: plain declarations on the PS2 build; pure on the host, so clang needs no vtable
    // or type_info keyed on Init().
#if RETAIL_VTABLES
    virtual void Init(int mode);
    virtual int SetMode(int mode);
    virtual void Shutdown();
    virtual int AllocSoundMem(int size);
    virtual void DeallocSoundMem(int memHandle);
    virtual void SetSoundMemLoadLimits(int memHandle);
    virtual void RestoreSoundMemLoadLimits();
#else
    virtual void Init(int mode) = 0;
    virtual int SetMode(int mode) = 0;
    virtual void Shutdown() = 0;
    virtual int AllocSoundMem(int size) = 0;
    virtual void DeallocSoundMem(int memHandle) = 0;
    virtual void SetSoundMemLoadLimits(int memHandle) = 0;
    virtual void RestoreSoundMemLoadLimits() = 0;
#endif /* RETAIL_VTABLES */
};

struct cPS2SoundManager : cSoundManager {
    // 0x000: cSoundManager's vptr: [R] cPS2SoundManager_vtbl (_vt$16cPS2SoundManager), stored by the ctor and dtor
    void* mSoundHeap;                 // 0x004 [P] "mSoundHeap == NULL" (preview dtor lw 4); [R] Init: operator new(0x32000, "mSoundHeap"), passed to the sound driver; Shutdown / dtor cMemMan_free() it
    int mModeGroup;                   // 0x008 (name ours) [R] ctor 0; [U] the mode group cPS2SoundManager_SetMode
                                      //        applied (2 after mode 3, 1 after the others); it refuses (returns 1)
                                      //        when the OTHER group is recorded, likely an inverted test
    tPS2SoundMemNode mNodes[32];      // 0x00C [P] kPS2SOUNDMANAGER_MAX_SOUNDMEM_ALLOCS (preview sltiu 32, stride 24, base 12); [R] Init chains them
    int mMainMemHighAddr;             // 0x30C [P] "(mainMemLowAddr + mainMemSize) == mMainMemHighAddr", "pNode->lowAddr == mMainMemHighAddr" (preview lw 780); [R] ctor -1, Init = sound RAM top; [U] AllocSoundMem moves it down
    int mUnusedNodeHead;              // 0x310 (name ours) [R] ctor -1, Init 31; [U] head of the unused-node chain
                                      //        (cPS2SoundManager_TakeUnusedNode pops, cPS2SoundManager_FreeTopBlock pushes)
    char unk_314[0x4];                // 0x314 no access
    int mFreeNodeHead;                // 0x318 (name ours) [R] ctor -1; Init -1; [U] head of the free-block list (sorted
                                      //        by address: AllocSoundMem / DeallocSoundMem)
    int mMemLoadLimited;              // 0x31C [R] ctor 0; [U] SetSoundMemLoadLimits (cPS2SoundManager_SetSoundMemLoadLimits) 1, RestoreSoundMemLoadLimits (cPS2SoundManager_RestoreSoundMemLoadLimits) 0; AllocSoundMem returns -2 while set (preview lw 796)

    cPS2SoundManager() __asm__("cPS2SoundManager_cPS2SoundManager");
    virtual void Init(int mode) __asm__("cPS2SoundManager_Init");
    virtual int SetMode(int mode) __asm__("cPS2SoundManager_SetMode");
    virtual void Shutdown() __asm__("cPS2SoundManager_Shutdown");
    virtual int AllocSoundMem(int size) __asm__("cPS2SoundManager_AllocSoundMem");
    virtual void DeallocSoundMem(int memHandle) __asm__("cPS2SoundManager_DeallocSoundMem");
    virtual void SetSoundMemLoadLimits(int memHandle) __asm__("cPS2SoundManager_SetSoundMemLoadLimits");
    virtual void RestoreSoundMemLoadLimits() __asm__("cPS2SoundManager_RestoreSoundMemLoadLimits");
    virtual ~cPS2SoundManager();

    // Methods bound to their retail symbols by asm labels.
    tPS2SoundMemNode* TakeUnusedNode() __asm__("cPS2SoundManager_TakeUnusedNode");
    void FreeTopBlock(tPS2SoundMemNode* memNode) __asm__("cPS2SoundManager_FreeTopBlock");
};
RETAIL_VTABLE_ALIAS("_vt$16cPS2SoundManager", "cPS2SoundManager_vtbl")

CHECK_OFFSET(tPS2SoundMemNode, index, 0x00);
CHECK_OFFSET(tPS2SoundMemNode, lowAddr, 0x04);
CHECK_OFFSET(tPS2SoundMemNode, highAddr, 0x08);
CHECK_OFFSET(tPS2SoundMemNode, size, 0x0C);
CHECK_OFFSET(tPS2SoundMemNode, state, 0x10);
CHECK_OFFSET(tPS2SoundMemNode, next, 0x14);
CHECK_SIZE(tPS2SoundMemNode, 0x18);
CHECK_OFFSET(cPS2SoundManager, mSoundHeap, 0x004);
CHECK_OFFSET(cPS2SoundManager, mModeGroup, 0x008);
CHECK_OFFSET(cPS2SoundManager, mNodes, 0x00C);
CHECK_OFFSET(cPS2SoundManager, mMainMemHighAddr, 0x30C);
CHECK_OFFSET(cPS2SoundManager, mUnusedNodeHead, 0x310);
CHECK_OFFSET(cPS2SoundManager, unk_314, 0x314);
CHECK_OFFSET(cPS2SoundManager, mFreeNodeHead, 0x318);
CHECK_OFFSET(cPS2SoundManager, mMemLoadLimited, 0x31C);
CHECK_SIZE(cPS2SoundManager, 0x320);

#endif /* SOUND_PS2SOUNDMAN_H */
