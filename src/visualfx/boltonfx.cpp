#include "common.h"
#include "be/bedbprofile.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ai/rider.h"
#include "worldpainter/worldpainterquery.h"
#include "ui/uithing.h"
#include "fe/fereal.h"
#include "visualfx/boltonfx.h"
#include "visualfx/ps2lensfx.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "be/bedbbolt.h"
#include "be/beintbolt.h"
#include "visualfx/attachedemitterfx.h"

//100%
INCLUDE_ASM("visualfx/boltonfx", __14tBoltOnFXEntry);
#ifdef SKIP_ASM
/**
 * Constructs a bolt-on FX entry with no emitter: sets the emitter index (+0x0) to -1 (tBoltOnFXEntry::kNoEmitter).
 *
 * The two cBoltOnFXInterface constructors construct their 15 entries with it before clearEntries.
 */
tBoltOnFXEntry::tBoltOnFXEntry() : mEmitter(kNoEmitter)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", __18cBoltOnFXInterfaceP6cRiderP18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Constructs a rider's bolt-on effect set ("cBoltOnFXInterface"): the attached particle emitters its equipment carries.
 *
 * g++ installs the vtable cBoltOnFXInterface_vtbl at +0xC4; the set starts dirty, with the rider and the
 * attached-emitter owner and no character id; the 15 entries (emitter index, item, kind) are constructed, then
 * emptied by clearEntries. cRider::cRider builds it on 200 bytes with the rider's mAttachedEmitterFX and stores it as
 * mBoltOnFX.
 *
 * @param rider  the rider
 * @param emitterOwner  the attached-emitter owner the emitters are created in
 */
cBoltOnFXInterface::cBoltOnFXInterface(cRider* rider, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(rider), mpCharId(0), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", __18cBoltOnFXInterfacePiP18cAttachedEmitterFX);
#ifdef SKIP_ASM
/**
 * Constructs a front-end character's bolt-on effect set ("cBoltOnFXInterface"), keyed by a character id instead of a
 * rider.
 *
 * Same as the rider constructor except that it keeps a pointer to the character id and no rider. cFERider::init
 * builds it on 200 bytes.
 *
 * @param charIdPtr  pointer to the character id
 * @param emitterOwner  the attached-emitter owner the emitters are created in
 */
cBoltOnFXInterface::cBoltOnFXInterface(int* charIdPtr, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(0), mpCharId(charIdPtr), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", clearEntries__18cBoltOnFXInterface);
#ifdef SKIP_ASM
/**
 * Marks all 15 entries of a bolt-on effect set as free (emitter index -1).
 *
 * The two constructors cBoltOnFXInterface::cBoltOnFXInterface and cBoltOnFXInterface::cBoltOnFXInterface call it.
 */
void cBoltOnFXInterface::clearEntries()
{
    int i;
    for (i = 0; i < 15; i++) {
        mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", _$_18cBoltOnFXInterface);
#ifdef SKIP_ASM
/**
 * Destroys a bolt-on effect set: releases every attached emitter it still holds, then frees the object when asked.
 *
 * Releases each used entry's emitter from the owner with cAttachedEmitterFX::deleteEmitter and marks it free; g++
 * re-installs cBoltOnFXInterface_vtbl first and frees the object when asked. It is the destructor slot of
 * cBoltOnFXInterface_vtbl.
 */
cBoltOnFXInterface::~cBoltOnFXInterface()
{
    int i;
    for (i = 0; i < 15; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter) {
            mAttachedEmitterFX->deleteEmitter(mEntries[i].mEmitter);
            mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
        }
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", findOrCreateEntry__18cBoltOnFXInterfaceii);
#ifdef SKIP_ASM
extern "C" int createEntry__18cBoltOnFXInterfaceii(cBoltOnFXInterface* self, int a1, int a2);

/**
 * Returns the entry of a bolt-on effect set that holds an emitter of @p kind on @p itemId, creating one when there is
 * none.
 *
 * Searches the 15 entries for a used one with item +0x4 == @p itemId and kind +0x8 == @p kind; otherwise cBoltOnFXInterface::createEntry
 * creates it. cBoltOnFXInterface::rebuild calls it.
 *
 * @param kind  the particle effect kind
 * @param itemId  the item (attach point) id
 * @return the entry index
 */
int cBoltOnFXInterface::findOrCreateEntry(int kind, int itemId)
{
    int i;
    for (i = 0; i < 15; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter && mEntries[i].mItem == itemId &&
            mEntries[i].mKind == kind) {
            return i;
        }
    }
    return createEntry(kind, itemId);
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", createEntry__18cBoltOnFXInterfaceii);
#ifdef SKIP_ASM
/**
 * Creates an attached emitter of a given kind on an item in the first free entry of a bolt-on effect set.
 *
 * The emitter comes from cAttachedEmitterFX::createEmitter on the owner (+0xC); the entry stores its index, @p y as the item (+0x4) and @p
 * x as the kind (+0x8). Returns 0 when all 15 entries are in use, so the caller then marks entry 0.
 *
 * @param x  the particle effect kind
 * @param y  the item (attach point) id
 * @return the entry index, or 0 when full
 */
int cBoltOnFXInterface::createEntry(int x, int y)
{
    cBoltOnFXInterface* self = this;
    int i;
    for (i = 0; i < 15; i++) {
        if (self->mEntries[i].mEmitter == tBoltOnFXEntry::kNoEmitter) {
            self->mEntries[i].mEmitter = self->mAttachedEmitterFX->createEmitter(x, y);
            self->mEntries[i].mItem = y;
            self->mEntries[i].mKind = x;
            return i;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", rebuild__18cBoltOnFXInterface);
#ifdef SKIP_ASM
struct sLensItem_CCB8 {
    // An unused kind or item id (name ours): [U] cBoltOnFXInterface::rebuild skips the bolt or the item slot.
    enum { kNone = -1 };
    char pad0[4];
    short slot;                 // 0x4
    char pad6[0x11 - 6];
    signed char kind;           // 0x11
    signed char ids[2];         // 0x12
    char pad14[0x38 - 0x14];
};


/**
 * Rebuilds a bolt-on effect set from the character's equipment: makes sure every needed emitter exists and releases the
 * rest.
 *
 * Finds the character record: for a rider (+0x4) cBEBoltInterface::getRiderCharProfile with its kRiderVt_getAIIndex and the id from
 * cRider::getCheatIdentity (cRider::getIdentity below 10); for a front-end character (+0x8) cBEBoltInterface::getCharProfile with the
 * current UI state's +0x44 and the id. Then walks the character's 0x38-byte bolt definitions (cBEBoltDB::getNumCharBolts count,
 * cBEBoltDB::getCharBolts) and, for each one with a kind (+0x11, not -1) whose part is fitted (the record's table at +0x288 for
 * slot +0x4; normal characters below 10 also need flag 0x10), marks cBoltOnFXInterface::findOrCreateEntry's entry for each of its two items
 * (+0x12, +0x13) as used; kinds of 50 and up use kinds k-50 and k-49. Unused entries' emitters are released with
 * cAttachedEmitterFX::deleteEmitter. Clears the dirty flag (+0x0).
 *
 */
void cBoltOnFXInterface::rebuild()
{
    cBoltOnFXInterface* self = this;
    int used[15];
    for (int z = 14; z >= 0; z--) {
        used[z] = 0;
    }
    cBEBoltInterface* lib = cBEBoltInterface::getThis();
    cBECharProfileDB* tbl = 0;
    int id = -1;
    cRider* rider = self->mpRider;
    if (rider != 0) {
        tbl = (cBECharProfileDB*)lib->getRiderCharProfile(rider->getAIIndex());
        id = self->mpRider->getCheatIdentity();
        if (id < 10) {
            id = self->mpRider->getIdentity();
        }
    } else if (self->mpCharId != 0) {
        cUIState* st = (cUIState*)SSXApp->RealFE->mpUI->mStateStack.getCurrentState();
#ifdef HOST
        // The host's FE riders 2-5 and the hub's scene (pc/hub/hubscene.cpp) wear looks the state's user does not
        // name (its mUserNum is -1 on a page with no user): their own profile then, the cFERider's mProfileIndex
        // after the mCharID that mpCharId points at. Retail's two riders keep the state's user.
        int profile = st->mUserNum;
        if (profile < 0 || self->mpCharId[1] >= 2)
            profile = self->mpCharId[1];
        tbl = (cBECharProfileDB*)lib->getCharProfile(profile, *self->mpCharId);
#else
        tbl = (cBECharProfileDB*)lib->getCharProfile(st->mUserNum, *self->mpCharId);
#endif /* HOST */
        id = *self->mpCharId;
    }
    cBEBoltDB* lib2 = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    int n;
    tBoltOnFXEntry* ents = &self->mEntries[0];
    n = lib2->getNumCharBolts(id);
    sLensItem_CCB8* item = (sLensItem_CCB8*)lib2->getCharBolts(id);
    for (int i = 0; i < n; i++, item++) {
        int k = item->kind;
        if (k == sLensItem_CCB8::kNone) {
            continue;
        }
        short tableIndex = (tbl->mpBoltsMap)[item->slot];
        tBEProfileBolt* tableEntry;
        if (tableIndex >= 0) {
            tableEntry = &tbl->mBolts[tableIndex];
        } else {
            tableEntry = 0;
        }
        if (id < 10 && (tableEntry->flags & 0x10) == 0) {
            continue;
        }
        for (int j = 0; j < 2; j++) {
            int itemId = item->ids[j];
            if (itemId == sLensItem_CCB8::kNone) {
                continue;
            }
            if (k >= 50) {
                used[self->findOrCreateEntry(k - 50, itemId)] = 1;
                used[self->findOrCreateEntry(k - 49, itemId)] = 1;
            } else {
                used[self->findOrCreateEntry(k, itemId)] = 1;
            }
        }
    }
    for (int entryIdx = 0; entryIdx < 15; entryIdx++) {
        if (ents[entryIdx].mEmitter != tBoltOnFXEntry::kNoEmitter && used[entryIdx] == 0) {
            self->mAttachedEmitterFX->deleteEmitter(ents[entryIdx].mEmitter);
            ents[entryIdx].mEmitter = tBoltOnFXEntry::kNoEmitter;
        }
    }
    self->mDirty = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", updateIfDirty__18cBoltOnFXInterface);
#ifdef SKIP_ASM
/**
 * Rebuilds a bolt-on effect set (cBoltOnFXInterface::rebuild) when it is marked dirty (+0x0).
 *
 * cRider::updateSplitMiscFX and cFERider::update call it each frame.
 */
void cBoltOnFXInterface::updateIfDirty()
{
    if (mDirty != 0) {
        rebuild();
    }
}
#endif
