# cBoltOnFXInterface: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/boltonfx.h)

cBoltOnFXInterface: a rider's (or a front-end character's) bolt-on effect set - the attached particle emitters its
equipment ("bolts": board, outfit and accessory parts) carries. It keeps up to 15 emitters, each created on an item
(attach point) in the rider's cAttachedEmitterFX, and rebuilds them from the character's bolt definitions when marked
dirty. EA source: d:/ssx/code/source/visualfx/boltonfx.cpp (July 2003 preview: assert strings
"mAttachedEmitterFX!=NULL", "Ran out of bolt on emitters", "The bolt on interface has to have some sort of rider
known to it", "pCharBolt!=NULL" with that file name). The retail methods sit in the splat unit visualfx/boltonfx
(0x2EC9D0..0x2ECFA0).
Class name: *[R]* the allocation tag "cBoltOnFXInterface" (cRider::cRider and cFERider::init: cMemMan_alloc(200,
"cBoltOnFXInterface") + its constructor) and the preview's vtable _vt$18cBoltOnFXInterface (builds/x/v2: its slot 1
matches _$_18cBoltOnFXInterface).

Size 0xC8 *[R]* (cMemMan_alloc(200, ...)). No base class; the class declares a virtual destructor, so g++ 2.95 puts
the vptr after its data, at +0xC4. Vtable cBoltOnFXInterface_vtbl (1 slot: the destructor _$_18cBoltOnFXInterface), stored by both
constructors and the destructor.
Owners: cRider::mBoltOnFX (+0x890, ai/rider.h; built with the rider's mAttachedEmitterFX), cFERider::mpBoltOnFX
(+0xC74, fe/ferider.h). Each frame cRider::updateSplitMiscFX / cFERider::update call cBoltOnFXInterface::updateIfDirty (rebuild when dirty).

A real class (the vptr is g++'s, bound to cBoltOnFXInterface_vtbl by the equate below). Evidence tags:
  *[R]* the constructors cBoltOnFXInterface::cBoltOnFXInterface (rider) / cBoltOnFXInterface::cBoltOnFXInterface (front-end character id), the destructor _$_18cBoltOnFXInterface,
      the allocation;
  *[P]* the preview's assert strings (member names);
  *[U]* how retail code uses the field.
On Tour has no bolt-on class: no *[O]* evidence. Names marked "(our name)" describe the use.

## `tBoltOnFXEntry`

One bolt-on emitter slot (0xC; our name and member names). *[R]* tBoltOnFXEntry::tBoltOnFXEntry (the element constructor, run 15 times
by both constructors) sets mEmitter = -1; cBoltOnFXInterface::clearEntries empties all 15.

## `tBoltOnFXEntry`

A free slot's mEmitter (name ours): *[R]* tBoltOnFXEntry::tBoltOnFXEntry sets it; *[U]* the dtor, cBoltOnFXInterface::findOrCreateEntry, cBoltOnFXInterface::createEntry and
cBoltOnFXInterface::rebuild treat it as no emitter.

## `cBoltOnFXInterface`

  the vptr 0xC4 *[R]* cBoltOnFXInterface_vtbl (_vt$18cBoltOnFXInterface), stored by the ctors / dtor

## `cBoltOnFXInterface`

Marks the set dirty (rebuilt by the next updateIfDirty); inline (*[R]* the out-of-line copy
cBoltOnFXInterface::BoltOnsHaveBeenUpdated; cFERider::updateAnimModelParts inlines it).

## Member by member

### `tBoltOnFXEntry`

| Offset | Member | Evidence |
|---|---|---|
| 0x0 | `mEmitter` | (our name) the cAttachedEmitterFX emitter index, -1 = free: *[U]* cBoltOnFXInterface::createEntry stores cAttachedEmitterFX::createEmitter's result; _$_18cBoltOnFXInterface / cBoltOnFXInterface::rebuild release it with cAttachedEmitterFX::deleteEmitter |
| 0x4 | `mItem` | (our name) the item (attach point) id: *[U]* cBoltOnFXInterface::createEntry stores, cBoltOnFXInterface::findOrCreateEntry matches |
| 0x8 | `mKind` | (our name) the particle effect kind: *[U]* cBoltOnFXInterface::createEntry stores, cBoltOnFXInterface::findOrCreateEntry matches |

### `cBoltOnFXInterface`

| Offset | Member | Evidence |
|---|---|---|
| 0x00 | `mDirty` | (our name) *[R]* ctors 1; *[U]* cBoltOnFXInterface::updateIfDirty rebuilds while set, cBoltOnFXInterface::rebuild clears it |
| 0x04 | `mpRider` | (our name) *[R]* cBoltOnFXInterface::cBoltOnFXInterface stores the rider, cBoltOnFXInterface::cBoltOnFXInterface 0; *[P]* "The bolt on interface has to have some sort of rider known to it"; *[U]* cBoltOnFXInterface::rebuild reads its AI index and identity |
| 0x08 | `mpCharId` | (our name) *[R]* cBoltOnFXInterface::cBoltOnFXInterface stores a pointer to the front-end character id, cBoltOnFXInterface::cBoltOnFXInterface 0; *[U]* cBoltOnFXInterface::rebuild uses it without a rider |
| 0x0C | `mAttachedEmitterFX` | *[P]* "mAttachedEmitterFX!=NULL"; *[R]* both ctors store their third argument (cRider::mAttachedEmitterFX / cFERider's emitter owner); *[U]* passed to cAttachedEmitterFX::createEmitter / cAttachedEmitterFX::deleteEmitter (create / release) |
| 0x10 | `mEntries` | (our name) *[R]* ctors construct 15 (tBoltOnFXEntry::tBoltOnFXEntry) and free them (cBoltOnFXInterface::clearEntries); *[U]* cBoltOnFXInterface::findOrCreateEntry / cBoltOnFXInterface::createEntry / cBoltOnFXInterface::rebuild / _$_18cBoltOnFXInterface walk 15; *[P]* "Ran out of bolt on emitters" |
