#ifndef VISUALFX_BOLTONFX_H
#define VISUALFX_BOLTONFX_H
#pragma interface

// cBoltOnFXInterface: a rider's (or a front-end character's) bolt-on effect set - the attached particle emitters its
// equipment ("bolts": board, outfit and accessory parts) carries. It keeps up to 15 emitters, each created on an item
// (attach point) in the rider's cAttachedEmitterFX, and rebuilds them from the character's bolt definitions when marked
// dirty. EA source: d:/ssx/code/source/visualfx/boltonfx.cpp (July 2003 preview: assert strings
// "mAttachedEmitterFX!=NULL", "Ran out of bolt on emitters", "The bolt on interface has to have some sort of rider
// known to it", "pCharBolt!=NULL" with that file name). The retail methods sit in the splat unit visualfx/boltonfx
// (0x2EC9D0..0x2ECFA0).
// Class name: [R] the allocation tag "cBoltOnFXInterface" (cRider::cRider and cFERider::init: cMemMan_alloc(200,
// "cBoltOnFXInterface") + its constructor) and the preview's vtable _vt$18cBoltOnFXInterface (builds/x/v2: its slot 1
// matches _$_18cBoltOnFXInterface).
//
// Size 0xC8 [R] (cMemMan_alloc(200, ...)). No base class; the class declares a virtual destructor, so g++ 2.95 puts
// the vptr after its data, at +0xC4. Vtable cBoltOnFXInterface_vtbl (1 slot: the destructor _$_18cBoltOnFXInterface), stored by both
// constructors and the destructor.
// Owners: cRider::mBoltOnFX (+0x890, ai/rider.h; built with the rider's mAttachedEmitterFX), cFERider::mpBoltOnFX
// (+0xC74, fe/ferider.h). Each frame cRider::updateSplitMiscFX / cFERider::update call cBoltOnFXInterface_updateIfDirty (rebuild when dirty).
//
// A real class (the vptr is g++'s, bound to cBoltOnFXInterface_vtbl by the equate below). Evidence tags:
//   [R] the constructors cBoltOnFXInterface_cBoltOnFXInterface (rider) / cBoltOnFXInterface_cBoltOnFXInterface1 (front-end character id), the destructor _$_18cBoltOnFXInterface,
//       the allocation;
//   [P] the preview's assert strings (member names);
//   [U] how retail code uses the field.
// On Tour has no bolt-on class: no [O] evidence. Names marked "(our name)" describe the use.

#include "layout.h"
#include "vtable.h"

struct cRider;
struct cAttachedEmitterFX; // preview class name (cAttachedEmitterFX::ShouldDisableSnowTrailSpray); no header yet

// One bolt-on emitter slot (0xC; our name and member names). [R] tBoltOnFXEntry_tBoltOnFXEntry (the element constructor, run 15 times
// by both constructors) sets mEmitter = -1; cBoltOnFXInterface_clearEntries empties all 15.
struct tBoltOnFXEntry {
    // A free slot's mEmitter (name ours): [R] tBoltOnFXEntry_tBoltOnFXEntry sets it; [U] the dtor, cBoltOnFXInterface_findOrCreateEntry, cBoltOnFXInterface_createEntry and
    // cBoltOnFXInterface_rebuild treat it as no emitter.
    enum { kNoEmitter = -1 };
    int mEmitter;   // 0x0 (our name) the cAttachedEmitterFX emitter index, -1 = free: [U] cBoltOnFXInterface_createEntry stores
                    //     cAttachedEmitterFX_createEmitter's result; _$_18cBoltOnFXInterface / cBoltOnFXInterface_rebuild release it with cAttachedEmitterFX_deleteEmitter
    int mItem;      // 0x4 (our name) the item (attach point) id: [U] cBoltOnFXInterface_createEntry stores, cBoltOnFXInterface_findOrCreateEntry matches
    int mKind;      // 0x8 (our name) the particle effect kind: [U] cBoltOnFXInterface_createEntry stores, cBoltOnFXInterface_findOrCreateEntry matches

    tBoltOnFXEntry() __asm__("tBoltOnFXEntry_tBoltOnFXEntry__FPv");
};

struct cBoltOnFXInterface {
    int mDirty;                             // 0x00 (our name) [R] ctors 1; [U] cBoltOnFXInterface_updateIfDirty rebuilds while set,
                                            //      cBoltOnFXInterface_rebuild clears it
    cRider* mpRider;                        // 0x04 (our name) [R] cBoltOnFXInterface_cBoltOnFXInterface stores the rider, cBoltOnFXInterface_cBoltOnFXInterface1 0;
                                            //      [P] "The bolt on interface has to have some sort of rider known to
                                            //      it"; [U] cBoltOnFXInterface_rebuild reads its AI index and identity
    int* mpCharId;                          // 0x08 (our name) [R] cBoltOnFXInterface_cBoltOnFXInterface1 stores a pointer to the front-end
                                            //      character id, cBoltOnFXInterface_cBoltOnFXInterface 0; [U] cBoltOnFXInterface_rebuild uses it without a rider
    cAttachedEmitterFX* mAttachedEmitterFX; // 0x0C [P] "mAttachedEmitterFX!=NULL"; [R] both ctors store their third
                                            //      argument (cRider::mAttachedEmitterFX / cFERider's emitter owner);
                                            //      [U] passed to cAttachedEmitterFX_createEmitter / cAttachedEmitterFX_deleteEmitter (create / release)
    tBoltOnFXEntry mEntries[15];            // 0x10 (our name) [R] ctors construct 15 (tBoltOnFXEntry_tBoltOnFXEntry) and free them
                                            //      (cBoltOnFXInterface_clearEntries); [U] cBoltOnFXInterface_findOrCreateEntry / cBoltOnFXInterface_createEntry / cBoltOnFXInterface_rebuild /
                                            //      _$_18cBoltOnFXInterface walk 15; [P] "Ran out of bolt on emitters"
    //   the vptr 0xC4 [R] cBoltOnFXInterface_vtbl (_vt$18cBoltOnFXInterface), stored by the ctors / dtor

    // Methods bound to their retail symbols by asm labels.
    cBoltOnFXInterface(cRider* rider, cAttachedEmitterFX* emitterOwner)
        __asm__("cBoltOnFXInterface_cBoltOnFXInterface");
    cBoltOnFXInterface(int* charIdPtr, cAttachedEmitterFX* emitterOwner)
        __asm__("cBoltOnFXInterface_cBoltOnFXInterface1");
    virtual ~cBoltOnFXInterface();          // 1 (_$_18cBoltOnFXInterface)
    void clearEntries() __asm__("cBoltOnFXInterface_clearEntries");
    int findOrCreateEntry(int kind, int itemId) __asm__("cBoltOnFXInterface_findOrCreateEntry");
    int createEntry(int x, int y) __asm__("cBoltOnFXInterface_createEntry");
    void rebuild() __asm__("cBoltOnFXInterface_rebuild");
    void updateIfDirty() __asm__("cBoltOnFXInterface_updateIfDirty");
    // Marks the set dirty (rebuilt by the next updateIfDirty); inline ([R] the out-of-line copy
    // cBoltOnFXInterface_BoltOnsHaveBeenUpdated; cFERider::updateAnimModelParts inlines it).
    void BoltOnsHaveBeenUpdated() { mDirty = 1; }
};

CHECK_OFFSET(tBoltOnFXEntry, mEmitter, 0x0);
CHECK_OFFSET(tBoltOnFXEntry, mItem, 0x4);
CHECK_OFFSET(tBoltOnFXEntry, mKind, 0x8);
CHECK_SIZE(tBoltOnFXEntry, 0xC);

CHECK_OFFSET(cBoltOnFXInterface, mDirty, 0x00);
CHECK_OFFSET(cBoltOnFXInterface, mpRider, 0x04);
CHECK_OFFSET(cBoltOnFXInterface, mpCharId, 0x08);
CHECK_OFFSET(cBoltOnFXInterface, mAttachedEmitterFX, 0x0C);
CHECK_OFFSET(cBoltOnFXInterface, mEntries, 0x10);
CHECK_SIZE(cBoltOnFXInterface, 0xC8);
RETAIL_VTABLE_ALIAS("_vt$18cBoltOnFXInterface", "cBoltOnFXInterface_vtbl")

#endif /* VISUALFX_BOLTONFX_H */
