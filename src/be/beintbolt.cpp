#include "common.h"
#include "be/bedbprofile.h"
#include "be/bedbbolt.h"
#include "be/beintbolt.h"
#include "vtable.h"
#include "be/beintplayer.h"
#include "be/beintoption.h"
#include "pc_hook.h"
#include "be/belibrary.h"
#include "be/be.h"
#include "be/beintecon.h"
#include "be/beintscore.h"
#include "be/beintstat.h"
#include "be/beinterface.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/mem.h"
#include "fe/ovstate.h"
#include "libc.h"

extern int cBELibrary_raceDB[];
#ifdef SKIP_ASM
signed char cBELibrary_getCharacterID(int index);
int cBELibrary_getProfileIndex(int index);
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getThis);
#ifdef SKIP_ASM
/**
 * Returns the bolt (equipment) interface singleton, creating it on first use.
 *
 * The first call allocates 0x10 bytes tagged "BEBoltInt" (cMemMan_alloc), clears bIsActive, stores
 * cBEInterface's vtable cBEInterface_vtbl and keeps the object in cBEBoltInterface_instance. It is BE interface 9 (cBE_getInterface(.., 9));
 * cBELibrary_cBELibrary creates it with the other interfaces.
 *
 * @return the interface
 */
cBEBoltInterface* cBEBoltInterface::getThis()
{
    if (cBEBoltInterface_instance == 0) {
#if RETAIL_VTABLES
        cBEBoltInterface* mem = (cBEBoltInterface*)cMemMan_alloc(sizeof(cBEBoltInterface), "BEBoltInt", 0, 0);
        mem->bIsActive = 0;
        VPTR_OF(cBEInterface, mem) = cBEInterface_vtbl;
#else
        // Retail stores cBEInterface's own vtable (g++ 2.95 emits none for cBEBoltInterface, which overrides nothing
        // and adds no data); the host's cBEBoltInterface vtable holds the same functions.
        cBEBoltInterface* mem = new ("BEBoltInt", 0, 0) cBEBoltInterface;
        mem->bIsActive = 0;
#endif /* RETAIL_VTABLES */
        cBEBoltInterface_instance = mem;
    }
    return cBEBoltInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getCharacterID);
#ifdef SKIP_ASM
/**
 * Returns a race rider's character ID (cBELibrary_getCharacterID()).
 *
 * @param rider  race rider slot
 * @return the character ID
 */
signed char cBEBoltInterface::getCharacterID(int rider)
{
    return cBELibrary_getCharacterID(rider);
}
#endif

//99.29% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getProfileIndex);
#ifdef SKIP_ASM
/**
 * Returns a race rider's profile index (cBELibrary_getProfileIndex()).
 *
 * @param rider  race rider slot
 * @return the profile index
 */
int cBEBoltInterface::getProfileIndex(int rider)
{
    return cBELibrary_getProfileIndex(rider);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getProfileAndCharacter);
#ifdef SKIP_ASM
/**
 * Returns a race rider's profile index and stores its character ID through @p outChar.
 *
 * @param rider  race rider slot
 * @param outChar  receives the character ID
 * @return the profile index
 */
int cBEBoltInterface::getProfileAndCharacter(int rider, int* outChar)
{
    *outChar = cBELibrary_getCharacterID(rider);
    return cBELibrary_getProfileIndex(rider);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_restoreBolts);
#ifdef SKIP_ASM
/**
 * Restores a character's bolt entries: copies 2100 bytes from @p src to +0x290 of the character record
 * (cBELibrary::profileLib + profile * 0x9B50 + character * 0xF88).
 *
 * The equip screen saves the 525 entries, tries changes, and puts them back with this.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param src  the saved entries
 */
void cBEBoltInterface::restoreBolts(int profileIndex, int characterId, void* src)
{
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    MEM_copy(&charRecord->mBolts[0], src, 2100);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_buildBoltList);
#ifdef SKIP_ASM
extern "C" void* cBEBoltInterface_getCharProfile(cBEBoltInterface* self, int a1, int a2);

/**
 * Reloads a character's bolt data: cBECharProfileDB_buildBoltList on the character record (cBEBoltInterface_getCharProfile) for that character.
 *
 * Nothing calls it.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 */
void cBEBoltInterface::buildBoltList(int profileIndex, int characterId)
{
    ((cBECharProfileDB*)getCharProfile(profileIndex, characterId))->buildBoltList(characterId);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getCharProfile);
#ifdef SKIP_ASM
/**
 * Returns the character record (cBELibrary::profileLib + profile * 0x9B50 + character * 0xF88).
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @return the 0xF88-byte character record
 */
void* cBEBoltInterface::getCharProfile(int profileIndex, int characterId)
{
#ifdef HOST
    void* look = 0;
    PC_HOOK(look_profile, profileIndex, characterId, &look);   // PC: the hub scene's looks (pc/hub/hubscene.cpp)
    if (look != 0)
        return look;
#endif /* HOST */
    return (char*)&cBELibrary::profileLib[profileIndex][characterId];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getRiderCharProfile);
#ifdef SKIP_ASM
/**
 * Returns a race rider's character record: cBEBoltInterface_getCharProfile for its profile (cBEBoltInterface_getProfileIndex) and character (cBEBoltInterface_getCharacterID).
 *
 * @param rider  race rider slot
 * @return the character record
 */
void* cBEBoltInterface::getRiderCharProfile(int rider)
{
    int profile = cBEBoltInterface::getProfileIndex(rider);
    return getCharProfile(profile, cBEBoltInterface::getCharacterID(rider));
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getBoltEntry);
#ifdef SKIP_ASM
/**
 * Returns the address of bolt entry @p slot of a character: +0x290 + slot * 4 of the character record
 * (cBELibrary::profileLib + profile * 0x9B50 + character * 0xF88).
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param slot  entry index
 * @return the entry
 */
void* cBEBoltInterface::getBoltEntry(int profileIndex, int characterId, int slot)
{
    int off = profileIndex * 39760 + characterId * 3976;
    char* charRecord = (char*)cBELibrary::profileLib + off;
    return charRecord + (slot * 4 + 656);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getRiderBoltEntry);
#ifdef SKIP_ASM
/**
 * Returns the address of bolt entry @p slot of a race rider's character (cBEBoltInterface_getProfileAndCharacter, then cBEBoltInterface_getBoltEntry).
 *
 * Nothing calls it.
 *
 * @param rider  race rider slot
 * @param slot  entry index
 * @return the entry
 */
void* cBEBoltInterface::getRiderBoltEntry(int rider, int slot)
{
    int ch = 0;
    int profile = getProfileAndCharacter(rider, &ch);
    return getBoltEntry(profile, ch, slot);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getBolts);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One character's flag table inside a profile record: cBELibrary::profileLib is
// [profile][character] of these (0x9B50 = 10 * 0xF88).
struct sBEProfileChar {
    char pad_0x000[0x288];
    short* index;                       // 0x288
    int count;                          // 0x28C
    tBEProfileBolt entries[0x20D];      // 0x290
    char pad_0xAC4[0xF88 - 0xAC4];

    int getCount() { return count; }
    tBEProfileBolt* getEntries() { return entries; }
};

extern sBEProfileChar cBELibrary_profileLib_pc[][10] __asm__("cBELibrary_profileLib");

/**
 * Returns a character's bolt entries (+0x290 of the character record (cBELibrary::profileLib + profile * 0x9B50 +
 * character * 0xF88)) and stores their count (+0x28C) through @p out.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param out  receives the number of entries
 * @return the first entry
 */
void* cBEBoltInterface::getBolts(int profileIndex, int characterId, int* out)
{
    *out = cBELibrary_profileLib_pc[profileIndex][characterId].getCount();
    return cBELibrary_profileLib_pc[profileIndex][characterId].getEntries();
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getRiderBolts);
#ifdef SKIP_ASM
/**
 * Returns a race rider's bolt entries and stores their count through @p out (cBEBoltInterface_getProfileAndCharacter, then cBEBoltInterface_getBolts).
 *
 * Nothing calls it.
 *
 * @param rider  race rider slot
 * @param out  receives the number of entries
 * @return the first entry
 */
void* cBEBoltInterface::getRiderBolts(int rider, int* out)
{
    int ch;
    int profile = getProfileAndCharacter(rider, &ch);
    return getBolts(profile, ch, out);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_storeVisibleFlags);
#ifdef SKIP_ASM
struct sBEFlagEntry {
    unsigned short field_0x0;
    short flags;
};

/**
 * Copies flag 0x10 of each of a character's bolt entries into flag 0x4.
 *
 * Walks the character record's bolt entries (+0x290, 4 bytes each: id, flags; count at +0x28C) of the character record
 * (cBELibrary::profileLib + profile * 0x9B50 + character * 0xF88). The equip screen calls it on entry and after a
 * successful toggle (cBEBoltInterface_trySetBoltVisible changes flag 0x10).
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 */
void cBEBoltInterface::storeVisibleFlags(int profileIndex, int characterId)
{
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    int count = charRecord->mNumBolts;
    sBEFlagEntry* flagEntry = (sBEFlagEntry*)(&charRecord->mBolts[0]);
    int i;
    for (i = 0; i < count; i++, flagEntry++) {
        if (flagEntry->flags & 0x10) {
            flagEntry->flags |= 4;
        } else {
            flagEntry->flags &= ~4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_restoreVisibleFlags);
#ifdef SKIP_ASM
/**
 * Copies flag 0x4 of every bolt entry into flag 0x10, for all ten characters of profiles 0 to 2.
 *
 * The reverse of cBEBoltInterface_storeVisibleFlags. The front end's load sequence (fereal) calls it on the bolt interface.
 */
void cBEBoltInterface::restoreVisibleFlags()
{
    int profileIndex;
    int characterId;
    for (profileIndex = 0; profileIndex < 3; profileIndex++) {
        for (characterId = 0; characterId < 10; characterId++) {
            cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
            int count = charRecord->mNumBolts;
            sBEFlagEntry* flagEntry = (sBEFlagEntry*)(&charRecord->mBolts[0]);
            int i;
            for (i = 0; i < count; i++, flagEntry++) {
                if (flagEntry->flags & 4) {
                    flagEntry->flags |= 0x10;
                } else {
                    flagEntry->flags &= ~0x10;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_trySetBoltVisible);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getEntry_14AFB0(cBECharProfileDB* p, int idx)
{
    short k = p->mpBoltsMap[idx];
    if (k >= 0)
        return &p->mBolts[k];
    return 0;
}

/**
 * Tries to equip (@p on) or take off bolt @p idx for a character, keeping the change only when the result is valid.
 *
 * Saves the character's 525 bolt entries (2100 bytes at +0x290 of the character record (cBELibrary::profileLib +
 * profile
 * * 0x9B50 + character * 0xF88)), then asks cBECharProfileDB_setBoltVisible(record, @p idx, @p on). If it agrees, sets or clears flag
 * 0x10 of the bolt's entry, and keeps the change when cBECharProfileDB_showDefaultBolts(record) passes and cBECharProfileDB_reapplyBoltRules(record, &n)
 * succeeds with n == 0 or a second cBECharProfileDB_showDefaultBolts check passing. Otherwise restores the saved entries.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param idx  the bolt id
 * @param on  1 to equip, 0 to take off
 * @return true when the change was kept
 */
bool cBEBoltInterface::trySetBoltVisible(int profileIndex, int characterId, int idx, int on)
{
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    tBEProfileBolt save[525];

    MEM_copy(save, charRecord->mBolts, 2100);
    if (charRecord->setBoltVisible(idx, on)) {
        tBEProfileBolt* flagEntry = getEntry_14AFB0(charRecord, idx);
        if (on)
            flagEntry->flags |= 0x10;
        else
            flagEntry->flags &= ~0x10;
        if (charRecord->showDefaultBolts()) {
            int n = 0;
            if (charRecord->reapplyBoltRules(&n)) {
                if (n == 0 || charRecord->showDefaultBolts())
                    return true;
            }
        }
    }
    MEM_copy(charRecord->mBolts, save, 2100);
    return false;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_toggleBoltVisible);
#ifdef SKIP_ASM
/**
 * Toggles bolt @p idx for a character: cBEBoltInterface_trySetBoltVisible with on = 1 unless the bolt's entry already has flag 0x10.
 *
 * Nothing calls it.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param idx  the bolt id
 */
void cBEBoltInterface::toggleBoltVisible(int profileIndex, int characterId, int idx)
{
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    tBEProfileBolt* flagEntry = getEntry_14AFB0(charRecord, idx);
    int on = 1;
    if (flagEntry->flags & 0x10) on = 0;
    trySetBoltVisible(profileIndex, characterId, idx, on);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_hasBoltFlags);
#ifdef SKIP_ASM
/**
 * Tests flags of one bolt of a character: cBECharProfileDB_hasBoltFlags(the character record (cBELibrary::profileLib +
 * profile * 0x9B50 + character * 0xF88), @p boltId, @p flagMask).
 *
 * cBECharProfileDB_hasBoltFlags is true when every bit of the mask is set in the bolt's entry flags. Nothing calls it; the result is
 * dropped.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param boltId  the bolt id
 * @param flagMask  the flag mask
 */
void cBEBoltInterface::hasBoltFlags(int profileIndex, int characterId, int boltId, int flagMask)
{
    cBELibrary::profileLib[profileIndex][characterId].hasBoltFlags(boltId, flagMask);
}
#endif
//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_riderHasBoltFlags);
#ifdef SKIP_ASM
/**
 * Tests flags of one bolt of a race rider's character: cBECharProfileDB_hasBoltFlags on the rider's character record (found with
 * cBEBoltInterface_getProfileAndCharacter).
 *
 * Nothing calls it; the result is dropped.
 *
 * @param rider  race rider slot
 * @param boltId  the bolt id
 * @param flagMask  the flag mask
 */
void cBEBoltInterface::riderHasBoltFlags(int rider, int boltId, int flagMask)
{
    int ch = 0;
    int profile = getProfileAndCharacter(rider, &ch);
    cBELibrary::profileLib[profile][ch].hasBoltFlags(boltId, flagMask);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getBoltsWithFlags);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One character's flag table inside a profile record: cBELibrary::profileLib is
// [profile][character] of these (0x9B50 = 10 * 0xF88).
extern sBEProfileChar cBELibrary_profileLib_pc[][10] __asm__("cBELibrary_profileLib");

/**
 * Copies every bolt entry of a character whose flags contain all of @p mask to @p out and returns how many.
 *
 * Walks the character record's bolt entries (+0x290, 4 bytes each: id, flags; count at +0x28C) of
 * cBELibrary::profileLib[@p profileIndex][@p characterId]. Nothing calls it.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param mask  flags an entry must have
 * @param out  receives the matching 4-byte entries
 * @return the number of entries copied
 */
int cBEBoltInterface::getBoltsWithFlags(int profileIndex, int characterId, unsigned int mask, tBEProfileBolt* out)
{
    int count = cBELibrary_profileLib_pc[profileIndex][characterId].getCount();
    tBEProfileBolt* flagEntry = cBELibrary_profileLib_pc[profileIndex][characterId].getEntries();
    int n = 0;
    int i;
    for (i = 0; i < count; i++, flagEntry++) {
        if ((flagEntry->flags & mask) == mask) {
            *out++ = *flagEntry;
            n++;
        }
    }
    return n;
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_countBoltsWithFlags);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One character's flag table inside a profile record: cBELibrary::profileLib is
// [profile][character] of these (0x9B50 = 10 * 0xF88).
extern sBEProfileChar cBELibrary_profileLib_pc[][10] __asm__("cBELibrary_profileLib");

/**
 * Counts the bolt entries of a character whose flags contain all of @p mask.
 *
 * Walks the character record's bolt entries (+0x290, 4 bytes each: id, flags; count at +0x28C) of
 * cBELibrary::profileLib[@p profileIndex][@p characterId]. Nothing calls it.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param mask  flags an entry must have
 * @return the number of matching entries
 */
int cBEBoltInterface::countBoltsWithFlags(int profileIndex, int characterId, unsigned int mask)
{
    int count = cBELibrary_profileLib_pc[profileIndex][characterId].getCount();
    tBEProfileBolt* flagEntry = cBELibrary_profileLib_pc[profileIndex][characterId].getEntries();
    int n = 0;
    int i;
    for (i = 0; i < count; i++, flagEntry++) {
        if ((flagEntry->flags & mask) == mask) {
            n++;
        }
    }
    return n;
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", func_0014B2F8);
#ifdef SKIP_ASM
extern "C" tBEBoltDef* cBEBoltDB_getCharBolts(cBEBoltDB* self, int i);

/**
 * Counts a character's bolt definitions whose variant is 0.
 *
 * Walks the character's 0x38-byte definitions in the bolt database cBELibrary_boltDB (cBEBoltDB_getCharBolts, count cBEBoltDB_getNumCharBolts).
 * Nothing calls it.
 *
 * @param characterId  character ID (the bolt database group)
 * @return the number of definitions with variant 0
 */
int cBEBoltInterface::func_0014B2F8(int characterId)
{
    int count = cBELibrary_boltDB.getNumCharBolts(characterId);
    tBEBoltDef* boltDef = cBELibrary_boltDB.getCharBolts(characterId);
    int n = 0;
    int i;
    for (i = 0; i < count; i++, boltDef++) {
        if (boltDef->variant == 0)
            n++;
    }
    return n;
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", func_0014B378);
#ifdef SKIP_ASM
/**
 * Copies a character's bolt definitions whose variant is 0 to @p out and returns how many.
 *
 * Walks the character's 0x38-byte definitions in the bolt database cBELibrary_boltDB (cBEBoltDB_getCharBolts, count cBEBoltDB_getNumCharBolts).
 * Nothing calls it.
 *
 * @param characterId  character ID (the bolt database group)
 * @param out  receives the definitions
 * @return the number of definitions copied
 */
int cBEBoltInterface::func_0014B378(int characterId, tBEBoltDef* out)
{
    int count = cBELibrary_boltDB.getNumCharBolts(characterId);
    tBEBoltDef* boltDef = cBELibrary_boltDB.getCharBolts(characterId);
    int n = 0;
    int i;
    for (i = 0; i < count; i++, boltDef++) {
        if (boltDef->variant == 0) {
            *out++ = *boltDef;
            n++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getUsedEquipPoints);
#ifdef SKIP_ASM
struct sBEFlagEntryB {
    unsigned short field_0x0;
    unsigned short flags;
};

struct sBEEntry38B {
    signed char group; // 0x0
    char pad_0x01[3];
    short id;          // 0x4 (tBEBoltDef's names; the rest ours, from use)
    short parentId;    // 0x6
    char pad_0x08[4];
    short equipPoints; // 0xC
    char pad_0x0E[0x2A];
};

/**
 * Returns the equip points a character's equipped bolts use: the sum of the short at +0xC of each bolt definition whose
 * entry has flag 0x10.
 *
 * Walks the character's definitions in the bolt database cBELibrary_boltDB and finds each one's entry through the lookup table
 * at +0x288 of the character record (cBELibrary::profileLib + profile * 0x9B50 + character * 0xF88) (no null check).
 * The equip screen shows it as the points spent.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @return the total equip points
 */
int cBEBoltInterface::getUsedEquipPoints(int profileIndex, int characterId)
{
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    int sum = 0;
    int count = cBELibrary_boltDB.getNumCharBolts(characterId);
    sBEEntry38B* boltDef = (sBEEntry38B*)cBELibrary_boltDB.getCharBolts(characterId);
    int i;
    for (i = 0; i < count; i++, boltDef++) {
        short entryIndex = (charRecord->mpBoltsMap)[boltDef->id];
        sBEFlagEntryB* flagEntry;
        if (entryIndex >= 0)
            flagEntry = (sBEFlagEntryB*)(&charRecord->mBolts[0]) + entryIndex;
        else
            flagEntry = 0;
        if (flagEntry->flags & 0x10)
            sum += boltDef->equipPoints;
    }
    return sum;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_buyBolt);
#ifdef SKIP_ASM
extern "C" int cBEBoltDB_findBoltIndex(cBEBoltDB* self, int g, int key);

static inline tBEBoltDef* entry_14B560(cBEBoltDB* t, int i)
{
    if (i < 0)
        return 0;
    return &t->mpCharBolts[i];
}

static inline int scale10_14B560(int v)
{
    if (v > 0) v *= 10;
    return v;
}

/**
 * Gives a character bolt @p key and the bolts bundled with it, charging its price when @p flag is set.
 *
 * Marks the bolt owned (flag 0x2, cBECharProfileDB_setBoltBought) in the character record (cBELibrary::profileLib +
 * profile * 0x9B50 + character * 0xF88), and also every bolt of the character whose price (short +0xE, times 10 when
 * positive) equals -@p key. With @p flag, takes the bolt's price (its definition found with cBEBoltDB_findBoltIndex)
 * times 10 off the character's money (cBEEconInterface_reduceMoney on the economy interface); otherwise just calls
 * cBEEconInterface_getMoney. The store's buy action and cBERewardInterface_awardUser (unpaid, for item awards) call it.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param key  the bolt id
 * @param flag  non-zero to charge the price
 * @return the character's money afterwards (cBEEconInterface_reduceMoney or cBEEconInterface_getMoney)
 */
int cBEBoltInterface::buyBolt(int profileIndex, int characterId, int key, int flag)
{
    cBEEconInterface* iface = (cBEEconInterface*)cBE::getBE()->getInterface(11);
    cBECharProfileDB* charRecord = &cBELibrary::profileLib[profileIndex][characterId];
    charRecord->setBoltBought(key, 1);
    tBEBoltDef* boltDef = ((cBEBoltDB*)cBEBoltInterface::getBoltDB())->getCharBolts(characterId);
    int n = ((cBEBoltDB*)cBEBoltInterface::getBoltDB())->getNumCharBolts(characterId);
    for (int j = 0; j < n; j++, boltDef++) {
        if (scale10_14B560(boltDef->price) == -key) {
            charRecord->setBoltBought(boltDef->id, 1);
        }
    }
    cBEBoltDB* boltDB = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    boltDef = entry_14B560(boltDB, boltDB->findBoltIndex(characterId, key));
    if (flag) {
        return iface->reduceMoney(profileIndex, characterId, scale10_14B560(boltDef->price));
    } else {
        return iface->getMoney(profileIndex, characterId);
    }
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getBigIconFileName);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the file name of a character's big icon texture, e.g. "data/char/mobytxp/big_moby_icons.ssh" for character 0.
 *
 * Characters 0-9 map to the moby, kaori, alleg (arielle), mac, zoe, griff (grommet), elise, nate (rocco), psymo
 * (psymon) and viggo (deiter) files. The equip screen builds its icon file names from it.
 *
 * @param x  character ID (eBECharacters), 0 to 9
 * @return the file name, or null for other IDs
 */
char* cBEBoltInterface::getBigIconFileName(unsigned int x)
{
    switch (x) {
    case kCHAR_MOBY: return "data/char/mobytxp.big|moby_icons.ssh";
    case kCHAR_KAORI: return "data/char/kaoritxp.big|kaori_icons.ssh";
    case kCHAR_ALLEGRA: return "data/char/allegtxp.big|arielle_icons.ssh";
    case kCHAR_MAC: return "data/char/mactxp.big|mac_icons.ssh";
    case kCHAR_ZOE: return "data/char/zoetxp.big|zoe_icons.ssh";
    case kCHAR_GRIFF: return "data/char/grifftxp.big|grommet_icons.ssh";
    case kCHAR_ELISE: return "data/char/elisetxp.big|elise_icons.ssh";
    case kCHAR_NATE: return "data/char/natetxp.big|rocco_icons.ssh";
    case kCHAR_PSYMON: return "data/char/psymotxp.big|psymon_icons.ssh";
    case kCHAR_VIGGO: return "data/char/viggotxp.big|deiter_icons.ssh";
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getVisibleModelFiles);
#ifdef SKIP_ASM
/**
 * Lists the distinct model file names of a character's equipped bolts, 256 bytes per name, and returns how many.
 *
 * For each of the character's bolt definitions with a file name (+0x2C) whose entry has flag 0x10, builds the name with
 * cBEBoltInterface_buildBoltModelFileName into the next 256-byte slot of @p out; a name equal (strcmp) to an earlier one is dropped.
 *
 * @param profile  profile index
 * @param ch  character ID
 * @param out  receives the names, 256 bytes each
 * @return the number of names
 */
int cBEBoltInterface::getVisibleModelFiles(int profile, int ch, char* out)
{
    int cnt = 0;
    cBEBoltDB* tables = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    cBECharProfileDB* prof = (cBECharProfileDB*)getCharProfile(profile, ch);
    tBEBoltDef* def = tables->getCharBolts(ch);
    int n = tables->getNumCharBolts(ch);
    int i;
    for (i = 0; i < n; i++, def++) {
        if (def->modelFileName != 0) {
            tBEProfileBolt* flagEntry = getEntry_14AFB0(prof, def->id);
            if (flagEntry->flags & 0x10) {
                char* dst = out + (cnt << 8);
                if (buildBoltModelFileName(profile, ch, def, dst)) {
                    int prev = cnt - 1;
                    int k;
                    for (k = prev; k >= 0; k--) {
                        if (strcmp(dst, out + (k << 8)) == 0) {
                            cnt = prev;
                            break;
                        }
                    }
                    cnt++;
                }
            }
        }
    }
    return cnt;
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getRiderVisibleModelFiles);
#ifdef SKIP_ASM
/**
 * Lists the distinct model file names of a race rider's equipped bolts (cBEBoltInterface_getVisibleModelFiles for its profile and character).
 *
 * Nothing calls it.
 *
 * @param rider  race rider slot
 * @param out  receives the names, 256 bytes each
 * @return the number of names
 */
int cBEBoltInterface::getRiderVisibleModelFiles(int rider, char* out)
{
    int profile = cBEBoltInterface::getProfileIndex(rider);
    return getVisibleModelFiles(profile, cBEBoltInterface::getCharacterID(rider), out);
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_buildBoltModelFileName);
#ifdef SKIP_ASM
/**
 * Builds the file name of one bolt for a character, filling its '$' wildcards from the other equipped bolts of the same
 * group.
 *
 * Copies the definition's name (+0x2C) to @p out; a definition with group (+0x3) kNoBoltGroup (-1) or no name gives an
 * empty string and 0. When the name has '$' characters, walks the character's bolts of the same group that have a name,
 * another id (+0x4) and flag 0x10 in the character record (cBELibrary::profileLib + profile * 0x9B50 + character *
 * 0xF88), and copies each one's characters into the '$' positions before the '.' until none is left. The rider loader
 * and the AI rider code use it to queue model files.
 *
 * @param profileIndex  profile index
 * @param characterId  character ID
 * @param boltDef  the bolt definition (0x38 bytes)
 * @param out  receives the file name
 * @return true when a name was written
 */
bool cBEBoltInterface::buildBoltModelFileName(int profileIndex, int characterId, tBEBoltDef* boltDef, char* out)
{
    signed char grp = boltDef->modelGroup;
    if (grp == kNoBoltGroup || boltDef->modelFileName == 0) {
        *out = 0;
        return false;
    }
    cBEBoltDB* tbl = &cBELibrary_boltDB;
    cBEBoltInterface* boltInterface = (cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt);
    cBECharProfileDB* prof = (cBECharProfileDB*)boltInterface->getCharProfile(profileIndex, characterId);
    strcpy(out, boltDef->modelFileName);
    char* wildcard = strchr(out, '$');
    if (wildcard == 0) return true;
    int n = tbl->getNumCharBolts(characterId);
    tBEBoltDef* otherDef = tbl->getCharBolts(characterId);
    for (int i = 0; i < n; i++, otherDef++) {
        if (otherDef->modelGroup != grp) continue;
        char* otherName = otherDef->modelFileName;
        if (otherName == 0) continue;
        if (otherDef->id == boltDef->id) continue;
        if (!(getEntry_14AFB0(prof, otherDef->id)->flags & 0x10)) continue;
        char* cursor = wildcard;
        int k = wildcard - out;
        while (*cursor != 0 && *cursor != '.') {
            if (otherName[k] != '$' && *cursor == '$') *cursor = otherName[k];
            cursor++;
            k++;
        }
        while (*wildcard != 0 && *wildcard != '$' && *wildcard != '.') wildcard++;
        if (*wildcard != '$') return true;
    }
    return true;
}
#endif

extern "C" void* cBEBoltDB_load(cBEBoltDB*);

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_buildRiderBoltModelFileName);
#ifdef SKIP_ASM
/**
 * Builds the file name of one bolt for a race rider's character (cBEBoltInterface_buildBoltModelFileName for its profile and character).
 *
 * Nothing calls it.
 *
 * @param rider  race rider slot
 * @param def  the bolt definition
 * @param out  receives the file name
 * @return 1 when a name was written, 0 for none
 */
int cBEBoltInterface::buildRiderBoltModelFileName(int rider, tBEBoltDef* def, char* out)
{
    int profile = cBEBoltInterface::getProfileIndex(rider);
    return buildBoltModelFileName(profile, cBEBoltInterface::getCharacterID(rider), def, out);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", func_0014BC18);
#ifdef SKIP_ASM
struct sBEEntry38_BC18 {
    char pad_0x00[4];
    short slot;         // 0x4
    char pad_0x06[0x22];
    char* name;         // 0x28
    char pad_0x2C[0xC];
};

/**
 * Lists the distinct second names (+0x28) of a character's equipped bolts, 256 bytes per name, and returns how many.
 *
 * For each of the character's bolt definitions with a name at +0x28 whose entry has flag 0x10, copies the name into the
 * next 256-byte slot of @p out unless an earlier slot holds the same string (strcmp). Nothing calls it.
 *
 * @param profile  profile index
 * @param ch  character ID
 * @param out  receives the names, 256 bytes each
 * @return the number of names
 */
int cBEBoltInterface::func_0014BC18(int profile, int ch, char* out)
{
    int cnt = 0;
    cBEBoltDB* tables = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    cBECharProfileDB* prof = (cBECharProfileDB*)getCharProfile(profile, ch);
    int n = tables->getNumCharBolts(ch);
    sBEEntry38_BC18* def = (sBEEntry38_BC18*)tables->getCharBolts(ch);
    int i;
    for (i = 0; i < n; i++, def++) {
        char* name = def->name;
        if (name != 0) {
            tBEProfileBolt* flagEntry = getEntry_14AFB0(prof, def->slot);
            if (flagEntry->flags & 0x10) {
                int k;
                for (k = cnt - 1; k >= 0; k--) {
                    if (strcmp(name, out + (k << 8)) == 0)
                        break;
                }
                if (k < 0) {
                    strcpy(out + (cnt << 8), name);
                    cnt++;
                }
            }
        }
    }
    return cnt;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_loadBoltDB__FPv);
#ifdef SKIP_ASM
/**
 * Loads the bolt database (cBELibrary_boltDB) unless it is already loaded and rebuilds its indexes (cBEBoltDB_load).
 *
 * The front end's load sequence (fereal) calls it on the bolt interface before cBEBoltInterface_restoreVisibleFlags.
 *
 * @return no meaningful value (cBEBoltDB_load sets none)
 */
void* cBEBoltInterface::loadBoltDB()
{
    return cBELibrary_boltDB.load();
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_refreshVisibleBolts__FPv);
#ifdef SKIP_ASM
/**
 * Re-derives every character's equipped bolt flags and rebuilds the bolt database's indexes (cBEBoltDB_refreshVisibleBolts on
 * cBELibrary_boltDB).
 *
 * Called from the game loader (gameload).
 */
void cBEBoltInterface::refreshVisibleBolts()
{
    cBELibrary_boltDB.refreshVisibleBolts();
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_getBoltDB__FPv);
#ifdef SKIP_ASM
/**
 * Returns the bolt (equipment item) database, cBELibrary_boltDB.
 *
 * Its 0x38-byte bolt definitions are grouped by character (cBEBoltDB_getNumCharBolts count, cBEBoltDB_getCharBolts
 * first).
 *
 * @return the bolt database
 */
void* cBEBoltInterface::getBoltDB()
{
    return &cBELibrary_boltDB;
}
#endif

//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_setBoltModelPart);
#ifdef SKIP_ASM
extern "C" void cBEBoltDB_setBoltModelPart(cBEBoltDB* db, int groupId, int boltId, int value);

/**
 * Sets byte +0x10 of a bolt definition in the bolt database cBELibrary_boltDB (cBEBoltDB_setBoltModelPart).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @param boltId  the bolt id
 * @param value  the new value
 */
void cBEBoltInterface::setBoltModelPart(int groupId, int boltId, int value) {
    cBELibrary_boltDB.setBoltModelPart(groupId, boltId, value);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", func_0014BE00);
#ifdef SKIP_ASM
/**
 * Sets byte +0x1 of a bolt definition in the bolt database cBELibrary_boltDB (func_0014C590).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @param boltId  the bolt id
 * @param value  the new value
 */
extern "C" void func_0014BE00(int groupId, int boltId, int value) {
    cBELibrary_boltDB.func_0014C590(groupId, boltId, value);
}
#endif
//100%
INCLUDE_ASM("be/beintbolt", cBEBoltInterface_setBoltEquipPoints);
#ifdef SKIP_ASM
extern "C" void cBEBoltDB_setBoltEquipPoints(cBEBoltDB* db, int groupId, int boltId, int value);

/**
 * Sets short +0xC (equip points) of a bolt definition in the bolt database cBELibrary_boltDB (cBEBoltDB_setBoltEquipPoints).
 *
 * Nothing calls it.
 *
 * @param groupId  the group (a character ID)
 * @param boltId  the bolt id
 * @param value  the new value
 */
void cBEBoltInterface::setBoltEquipPoints(int groupId, int boltId, int value) {
    cBELibrary_boltDB.setBoltEquipPoints(groupId, boltId, value);
}
#endif
