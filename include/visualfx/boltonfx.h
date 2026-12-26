#ifndef VISUALFX_BOLTONFX_H
#define VISUALFX_BOLTONFX_H
#pragma interface

// cBoltOnFXInterface: the particles that a rider's equipment gives off (tBEBoltDef::effect), as emitters of the rider's
// cAttachedEmitterFX. The preview's name; the members' are ours. docs/classes/boltonfx.md has what they rest on.

#include "layout.h"
#include "vtable.h"

struct cRider;
struct cAttachedEmitterFX; // preview class name (cAttachedEmitterFX::ShouldDisableSnowTrailSpray); no header yet

// One bolt-on emitter slot (0xC; our name and member names).
struct tBoltOnFXEntry {
    enum { kNoEmitter = -1 };
    int mEmitter;   // 0x0 the cAttachedEmitterFX's number for it
    int mItem;      // 0x4 eEmitterAttachPoint
    int mKind;      // 0x8 the emitter type

    tBoltOnFXEntry();
};

struct cBoltOnFXInterface {
    enum { kMaxEntries = 15 };

    int mDirty;                             // 0x00 the equipment has changed
    cRider* mpRider;                        // 0x04 or
    int* mpCharId;                          // 0x08 the front end's character
    cAttachedEmitterFX* mAttachedEmitterFX; // 0x0C
    tBoltOnFXEntry mEntries[kMaxEntries];            // 0x10

    cBoltOnFXInterface(cRider* rider, cAttachedEmitterFX* emitterOwner);
    cBoltOnFXInterface(int* charIdPtr, cAttachedEmitterFX* emitterOwner);
    virtual ~cBoltOnFXInterface();
    void clearEntries();
    int findOrCreateEntry(int kind, int item);
    int createEntry(int kind, int item);
    void rebuild();
    void updateIfDirty();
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
