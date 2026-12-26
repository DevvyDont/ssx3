#include "common.h"
#include "ai/rider.h"
#include "be/bedbbolt.h"
#include "be/bedbprofile.h"
#include "be/beintbolt.h"
#include "fe/fereal.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "visualfx/attachedemitterfx.h"
#include "visualfx/boltonfx.h"

//100%
INCLUDE_ASM("visualfx/boltonfx", __14tBoltOnFXEntry);
#ifdef SKIP_ASM
tBoltOnFXEntry::tBoltOnFXEntry() : mEmitter(kNoEmitter)
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", __18cBoltOnFXInterfaceP6cRiderP18cAttachedEmitterFX);
#ifdef SKIP_ASM
cBoltOnFXInterface::cBoltOnFXInterface(cRider* rider, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(rider), mpCharId(0), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", __18cBoltOnFXInterfacePiP18cAttachedEmitterFX);
#ifdef SKIP_ASM
cBoltOnFXInterface::cBoltOnFXInterface(int* charIdPtr, cAttachedEmitterFX* emitterOwner)
    : mDirty(1), mpRider(0), mpCharId(charIdPtr), mAttachedEmitterFX(emitterOwner)
{
    clearEntries();
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", clearEntries__18cBoltOnFXInterface);
#ifdef SKIP_ASM
void cBoltOnFXInterface::clearEntries()
{
    for (int i = 0; i < kMaxEntries; i++) {
        mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
    }
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", _$_18cBoltOnFXInterface);
#ifdef SKIP_ASM
cBoltOnFXInterface::~cBoltOnFXInterface()
{
    for (int i = 0; i < kMaxEntries; i++) {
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
int cBoltOnFXInterface::findOrCreateEntry(int kind, int item)
{
    for (int i = 0; i < kMaxEntries; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter && mEntries[i].mItem == item &&
            mEntries[i].mKind == kind) {
            return i;
        }
    }
    return createEntry(kind, item);
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", createEntry__18cBoltOnFXInterfaceii);
#ifdef SKIP_ASM
int cBoltOnFXInterface::createEntry(int kind, int item)
{
    for (int i = 0; i < kMaxEntries; i++) {
        if (mEntries[i].mEmitter == tBoltOnFXEntry::kNoEmitter) {
            mEntries[i].mEmitter = mAttachedEmitterFX->createEmitter(kind, item);
            mEntries[i].mItem = item;
            mEntries[i].mKind = kind;
            return i;
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("visualfx/boltonfx", rebuild__18cBoltOnFXInterface);
#ifdef SKIP_ASM
// Makes the emitters of what the character wears now, and ends the others.
void cBoltOnFXInterface::rebuild()
{
    int used[kMaxEntries];
    for (int i = kMaxEntries - 1; i >= 0; i--) used[i] = 0;
    cBEBoltInterface* boltInterface = cBEBoltInterface::getThis();
    cBECharProfileDB* profile = 0;
    int id = -1;
    if (mpRider != 0) {
        profile = boltInterface->getRiderCharProfile(mpRider->getAIIndex());
        id = mpRider->getCheatIdentity();
        if (id < 10) {
            id = mpRider->getIdentity();
        }
    } else if (mpCharId != 0) {
        cUIState* state = (cUIState*)SSXApp->RealFE->mpUI->mStateStack.getCurrentState();
#ifdef HOST
        // The host's FE riders 2-5 and the hub's scene (pc/hub/hubscene.cpp) wear looks the state's user does not
        // name (its mUserNum is -1 on a page with no user): their own profile then, the cFERider's mProfileIndex
        // after the mCharID that mpCharId points at. Retail's two riders keep the state's user.
        int user = state->mUserNum;
        if (user < 0 || mpCharId[1] >= 2)
            user = mpCharId[1];
        profile = boltInterface->getCharProfile(user, *mpCharId);
#else
        profile = boltInterface->getCharProfile(state->mUserNum, *mpCharId);
#endif /* HOST */
        id = *mpCharId;
    }
    cBEBoltDB* boltDB = cBEBoltInterface::getBoltDB();
    int numBolts = boltDB->getNumCharBolts(id);
    tBEBoltDef* bolt = boltDB->getCharBolts(id);
    for (int i = 0; i < numBolts; i++, bolt++) {
        int effect = bolt->effect;
        if (effect == tBEBoltDef::kNoEffect) {
            continue;
        }
        tBEProfileBolt* profileBolt = profile->findBolt(bolt->id);
        if (id < 10 && (profileBolt->flags & tBEProfileBolt::kFlag_Visible) == 0) {
            continue;       // the cheat characters wear everything
        }
        for (int j = 0; j < 2; j++) {
            int place = bolt->effectPlaces[j];
            if (place == tBEBoltDef::kNoEffect) {
                continue;
            }
            if (effect >= tBEBoltDef::kDoubleEffect) {
                used[findOrCreateEntry(effect - tBEBoltDef::kDoubleEffect, place)] = 1;
                used[findOrCreateEntry(effect - tBEBoltDef::kDoubleEffect + 1, place)] = 1;
            } else {
                used[findOrCreateEntry(effect, place)] = 1;
            }
        }
    }
    for (int i = 0; i < kMaxEntries; i++) {
        if (mEntries[i].mEmitter != tBoltOnFXEntry::kNoEmitter && !used[i]) {
            mAttachedEmitterFX->deleteEmitter(mEntries[i].mEmitter);
            mEntries[i].mEmitter = tBoltOnFXEntry::kNoEmitter;
        }
    }
    mDirty = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("visualfx/boltonfx", updateIfDirty__18cBoltOnFXInterface);
#ifdef SKIP_ASM
void cBoltOnFXInterface::updateIfDirty()
{
    if (mDirty != 0) {
        rebuild();
    }
}
#endif
