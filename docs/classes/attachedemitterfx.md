# cAttachedEmitterFX: where the names and the layout come from

**Tags.** *[O]* SSX On Tour's debug data; *[P]* the July 2003 preview; *[R]* retail's allocations and
constructors; *[U]* how retail code uses a field.

## The header's types (include/visualfx/attachedemitterfx.h)

cAttachedEmitterFX: a rider's attached particle emitters (the bolt-on / snow trail sprays that follow the rider's
bones). EA's source: d:/ssx/code/source/visualfx/attachedemitterfx.cpp (preview assert path). The class name: the
preview's linkonce ShouldDisableSnowTrailSpray__18cAttachedEmitterFX, read/writeToReplayFrame__18cAttachedEmitterFX
and _vt$18cAttachedEmitterFX; retail's allocation tag "AttachedEmitterFX". No On Tour class.

Size 0xA8: *[R]* the cRider ctor does cAttachedEmitterFX::cAttachedEmitterFX(cMemMan_alloc(168, "AttachedEmitterFX"), self) and stores the
result in cRider::mAttachedEmitterFX; the front-end rider builds one with cAttachedEmitterFX::cAttachedEmitterFX
(src/visualfx/attachedemitterfx.cpp).
No base class with data; the vptr sits at the end (0xA4): vtable cAttachedEmitterFX_vtbl (slot 1 the dtor
_$_18cAttachedEmitterFX). Methods: cAttachedEmitterFX::cAttachedEmitterFX / cAttachedEmitterFX::cAttachedEmitterFX (ctors), cAttachedEmitterFX::init (shared set-up),
cAttachedEmitterFX::clearDisableSnowTrailSpray, _$_18cAttachedEmitterFX, cAttachedEmitterFX::ShouldDisableSnowTrailSpray.
A real C++ class (`#pragma interface`; the equate after it binds g++'s vtable name to the retail table). The data
members' names are ours (from their uses; no On Tour class).

## `cAttachedEmitterFX`

vptr at 0x0A4: *[R]* cAttachedEmitterFX_vtbl (both ctors and the dtor store it)

## Member by member

### `cAttachedEmitterFX`

| Offset | Member | Evidence |
|---|---|---|
| 0x000 | `mBonesLookedUp` | *[U]* cAttachedEmitterFX::lookUpBones fills mBoneIndices and sets it, cAttachedEmitterFX::setModel clears it with a new model, cAttachedEmitterFX::update tests it (name ours) |
| 0x004 | `mBoneIndices` | *[U]* bone indices into mModel's matrices, one per attach point (cAttachedEmitterFX::lookUpBones; cAttachedEmitterFX::update reads them) (name ours) |
| 0x06C | `mEmitters` | *[R]* cAttachedEmitterFX::init clears the 10 emitter slots; the dtor deletes each through its virtual destructor; *[U]* cAttachedEmitterFX::createEmitter fills a free one with a cAttachedDynamicEmitter (a cBaseClass_DynamicEmitter subclass, 0x210 bytes) (name ours) |
| 0x094 | `mModel` | *[R]* both ctors store 0; *[U]* cAttachedEmitterFX::setModel stores the cAnimModel the emitters follow (name ours) |
| 0x098 | `mRider` | *[R]* cAttachedEmitterFX::cAttachedEmitterFX stores the owning cRider; cAttachedEmitterFX::cAttachedEmitterFX stores 0 (name ours) |
| 0x09C | `mFERider` | *[R]* cAttachedEmitterFX::cAttachedEmitterFX stores the front-end rider; cAttachedEmitterFX::cAttachedEmitterFX stores 0 (name ours) |
| 0x0A0 | `mDisableSnowTrailSpray` | *[U]* cAttachedEmitterFX::ShouldDisableSnowTrailSpray returns it; cAttachedEmitterFX::clearDisableSnowTrailSpray clears it; cAttachedEmitterFX::update sets it while an emitter sits on attach point 25 (name ours) |
