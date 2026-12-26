#include "common.h"
#include "be/bedbprofile.h"
#include "be/beintmission.h"
#include "be/beintecon.h"
#include "be/bedbbolt.h"
#include "be/beintreward.h"
#include "be/beintbolt.h"
#include "be/beintstat.h"
#include "be/belibrary.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"

//100%
INCLUDE_ASM("be/bedbprofile", _$_16cBECharProfileDB);
#ifdef SKIP_ASM
/**
 * Destroys a character profile: frees its item lookup table (+0x288, from cBECharProfileDB::buildBoltList) and clears the pointer; with
 * g++'s delete flag & 1 also frees the object.
 */
cBECharProfileDB::~cBECharProfileDB()
{
    void* buffer = mpBoltsMap;
    if (buffer != 0)
    {
        cMemMan_free(buffer);
    }
    mpBoltsMap = 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", applyStartingBolts__16cBECharProfileDB);
#ifdef SKIP_ASM
extern "C" bool setBoltVisible__16cBECharProfileDBii(cBECharProfileDB* self, int id, int on);



static inline tBEProfileBolt* Find_1513B8(cBECharProfileDB* self, int id)
{
    int idx = self->mpBoltsMap[id];
    if (idx >= 0)
        return &((&self->mBolts[0]))[idx];
    return 0;
}

static inline int Price_1513B8(tBEBoltDef* d)
{
    short v = d->price;
    int p = v;
    if (v > 0)
        p = v * 10;
    return p;
}

/**
 * Applies a character profile's starting item ownership: grants each group prize, marks owned items, and marks free
 * or built-in items.
 *
 * For the character kind (+0xBC0) from the item database cBELibrary_boltDB: owns each group's prize item (cBECharProfileDB::setBoltVisible);
 * owned items (flag 0x10) get flags 0x26; items priced 0 get flag 2, and items priced kBoltPriceBuiltIn (-1) also
 * become owned. If any did, owned items get flags 6 and the others lose flag 4. cBECharProfileDB::init and cBECharProfileDB::buildBoltList
 * call it.
 *
 */
void cBECharProfileDB::applyStartingBolts()
{
    cBECharProfileDB* self = this;
    cBEBoltDB* db = &cBELibrary_boltDB;
    int n = db->getNumCharGroups(self->mCharacterID);
    tBEBoltGroup* prizeGroup = db->getCharGroups(self->mCharacterID);
    for (int i = 0; i < n; i++, prizeGroup++)
    {
        self->setBoltVisible(prizeGroup->prize, 1);
    }
    int j;
    for (j = 0; j < self->mNumBolts; j++)
    {
        tBEProfileBolt* it = &((&self->mBolts[0]))[j];
        if ((*(short*)&it->flags) & 0x10)
            *(short*)&it->flags |= 0x26;
    }
    int numDefs = db->getNumCharBolts(self->mCharacterID);
    tBEBoltDef* itemDef = db->getCharBolts(self->mCharacterID);
    int changed = 0;
    for (int i = 0; i < numDefs; i++, itemDef++)
    {
        if (Price_1513B8(itemDef) == 0)
        {
            (*(short*)&Find_1513B8(self, itemDef->id)->flags) |= 2;
        }
        else if (Price_1513B8(itemDef) == kBoltPriceBuiltIn)
        {
            (*(short*)&Find_1513B8(self, itemDef->id)->flags) |= 2;
            self->setBoltVisible(itemDef->id, 1);
            changed = 1;
        }
    }
    if (changed)
    {
        int k;
        for (k = 0; k < self->mNumBolts; k++)
        {
            tBEProfileBolt* it = &((&self->mBolts[0]))[k];
            if ((*(short*)&it->flags) & 0x10)
                *(short*)&it->flags |= 6;
            else
                *(short*)&it->flags &= ~4;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", restoreVisibleFlags__16cBECharProfileDB);
#ifdef SKIP_ASM
/**
 * Copies each item's flag 4 into its flag 0x10 for a character profile's item list (+0x28C count, items at +0x290).
 *
 * The save-file loader calls it for every loaded profile.
 */
void cBECharProfileDB::restoreVisibleFlags()
{
    int n = mNumBolts;
    tBEProfileBolt* item = ((&mBolts[0]));
    for (int i = 0; i < n; i++, item++)
    {
        if ((*(short*)&item->flags) & 4)
            *(short*)&item->flags |= 0x10;
        else
            *(short*)&item->flags &= ~0x10;
    }
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", init__16cBECharProfileDBii);
#ifdef SKIP_ASM
// The stat-default table read one byte in: D_005308D9 is cBELibrary_statDefault + 1 (tBEStatDefault::start), so
// each 15-byte record begins with the character's starting attributes.
struct sEconColRec_1600 {
    tBEStatDB start;
    char pad[8];
};

extern "C" void MEM_fill(void* dst, int c, int n);
extern sEconColRec_1600 D_005308D9[];

/**
 * Resets one character's career record to its starting state.
 *
 * With @p reload, buildBoltList first reloads the item data for character @p k. Then: the peak flags get their
 * defaults, money (mMoney, mTotalMoneyEarned) and the visited-locations mask (mVisitLocFlags) are zeroed, the 26
 * score slots are blanked, the 23 collectible records cleared, the 88 mission flags (mMissions) take their initial
 * lock state from cBELibrary::missionInfo, the attributes come from D_005308D9[@p k], resetRelations and
 * be_initStartingTricks set the character's defaults, and the remaining records are cleared; locLastHub ends as 17.
 * Unlike On Tour's init(void) the retail version takes the character and a reload flag.
 *
 * @param k  the character the profile belongs to
 * @param reload  nonzero to reload the character's item data first (buildBoltList)
 */
void cBECharProfileDB::init(int k, int reload)
{
    if (reload) {
        buildBoltList(k);
    }
    bPeak1RivalPtsChallengePlayed = 0;
    bPeak2RivalPtsChallengePlayed = 0;
    bPeak3RivalPtsChallengePlayed = 0;
    bPeak1RivalTimeChallengePlayed = 0;
    bPeak2RivalTimeChallengePlayed = 0;
    bPeak3RivalTimeChallengePlayed = 0;
    bPeak2Locked = 1;
    bPeak3Locked = 1;
    bPeak1TimeRCLocked = 1;
    bPeak2TimeRCLocked = 1;
    bPeak3TimeRCLocked = 1;
    bPeak1FreeRCLocked = 1;
    bPeak2FreeRCLocked = 1;
    bPeak3FreeRCLocked = 1;
    bPeak1TCLocked = 1;
    bPeak2TCLocked = 1;
    bPeak3TCLocked = 1;
    bPeak1FCLocked = 1;
    bPeak2FCLocked = 1;
    bPeak3FCLocked = 1;
    bFirstTimeWorldCircuit = true;
    mDifficulty = 1;
    mFreestyleDifficulty = 1;
    mDifference = 0;
    mFreestyleDifference = 0;
    mVisitLocFlags = 0;
    memset(mPeakMainEventMedals, 0, 0x18);
    tBETrackScore blank;
    memset(&blank, 0, 8);
    blank.BestMedal = -1;
    int i;
    for (i = 0; i < 17; i++) {
        for (int j = 0; j < 26; j++) {
            mScoreStats[j] = blank;
        }
    }
    for (i = 0; i < 1; i++) {
        for (int j = 0; j < 23; j++) {
            memset((mCollectibles + i)[j].uiCollectedBits, 0, 8);
            (mCollectibles + i)[j].cTotalCollected = 0;
        }
    }
    for (i = 0; i < 88; i++) {
        tBEMissionInfo* missionDef = &cBELibrary::missionInfo[i];
        mMissions[i].bIsLocked = missionDef->bStartLocked;
        mMissions[i].bIsReady = 1;
        mMissions[i].bIsAvailable = 0;
        mMissions[i].bIsCompleted = 0;
        mMissions[i].bIsShowIcon = missionDef->bStartShowIcon;
    }
    memset(&statDB, 1, 7);
    statDB = D_005308D9[k].start;
    mMoney = 0;
    mTotalMoneyEarned = 0;
    resetRelations(mCharacterID);
    be_initStartingTricks(mCharacterID, (sBagtSlot0558*)mTrickChoices);
    memset(mCareerHighlights, 0, 8);
    memset(&mRiderBest, 0, 84);
    mNumMessages = 0;
    for (int i = 0; i < 25; i++) {
        *mMessages[i] = 0;
        mMessageReadBits &= ~(1 << i);
    }
    for (int i = 0; i < 61; i++) {
        mMessageGroupFlags[i / 32] &= ~(1 << (i % 32));
    }
    MEM_fill(mAwardsReceived, 0, 4);
    MEM_fill(&mRewards, 0, 80);
    mRadioMode = 0;
    locLastHub = 17;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", resetRelations__16cBECharProfileDBi);
#ifdef SKIP_ASM
struct sEconRange_001519E0
{
    int lo;
    int hi;
    int pad;
};

extern tBERelationDB D_004A1218[];
extern sEconRange_001519E0 cBECharProfileDB_relationRiderTable[];

/**
 * Resets a character profile's ten relation records (mRelations) to the default D_004A1218, then marks a friend and
 * an enemy.
 *
 * Record cBECharProfileDB_relationRiderTable[@p k].lo becomes aggState 0, aggLevel 0; record .hi aggState 3,
 * aggLevel 2 (the aggression states of cBEAggressionInterface::applyAggression).
 *
 * @param k  the character the profile belongs to
 */
void cBECharProfileDB::resetRelations(int k)
{
    tBERelationDB def = D_004A1218[0];
    for (int i = 0; i < 10; i++)
    {
        mRelations[i] = def;
        if (i == cBECharProfileDB_relationRiderTable[k].lo)
        {
            mRelations[i].aggState = 0;
            mRelations[i].aggLevel = 0;
        }
        else if (i == cBECharProfileDB_relationRiderTable[k].hi)
        {
            mRelations[i].aggState = 3;
            mRelations[i].aggLevel = 2;
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/bedbprofile", buildBoltList__16cBECharProfileDBi);
#ifdef SKIP_ASM
/**
 * Rebuilds a character profile's item list for character @p k from the item database and applies the starting
 * ownership.
 *
 * Sets the kind (+0xBC0) and count (+0x28C) from cBELibrary_boltDB; allocates the id-to-slot lookup (+0x288, kBolt_Num
 * shorts, "Profile_Bolts_Map") on first use and fills it with -1; gives each item a slot with flags 0 and clears the
 * rest of the 525 slots to id -1. Ends with cBECharProfileDB::applyStartingBolts.
 *
 * @param k  the character
 */
void cBECharProfileDB::buildBoltList(int k)
{
    cBEBoltDB* db = &cBELibrary_boltDB;
    tBEBoltDef* itemDef = db->getCharBolts(k);
    int n = db->getNumCharBolts(k);
    mCharacterID = k;
    mNumBolts = n;
    if (mpBoltsMap == 0)
        mpBoltsMap = (short*)operator_new(kBolt_Num * 2, "Profile Bolts Map", 0, 0);
    int i;
    for (i = 0; i < kBolt_Num; i++)
        mpBoltsMap[i] = -1;
    for (i = 0; i < n; i++, itemDef++)
    {
        tBEProfileBolt* itemSlot = &((&mBolts[0]))[i];
        itemSlot->flags = 0;
        int id = itemDef->id;
        itemSlot->id = id;
        mpBoltsMap[itemDef->id] = i;
    }
    for (i = n; i < 525; i++)
    {
        tBEProfileBolt* emptySlot = &((&mBolts[0]))[i];
        emptySlot->id = -1;
        emptySlot->flags = 0;
    }
    applyStartingBolts();
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", normalizeBoltFlags__16cBECharProfileDB);
#ifdef SKIP_ASM
static inline unsigned int clearBits_151BD0(unsigned int f, unsigned int m)
{
    return f & ~m;
}

/**
 * Normalises a character profile's item flags: items with flag 0x20 get flags 0x16; the others lose flags 0x10 and 4.
 */
void cBECharProfileDB::normalizeBoltFlags()
{
    for (int i = 0; i < mNumBolts; i++) {
        tBEProfileBolt* item = &((&mBolts[0]))[i];
        unsigned int oldFlags = item->flags;
        item->flags = (oldFlags & 0x20) ? (oldFlags | 0x16) : clearBits_151BD0(clearBits_151BD0(oldFlags, 0x10), 4);
    }
}
#endif
//100%
INCLUDE_ASM("be/bedbprofile", getBoltIdAt__16cBECharProfileDBi);
#ifdef SKIP_ASM
/**
 * Returns the item id in slot @p i of a profile's item list (+0x290), or -1 when @p i is past the count (+0x28C).
 *
 * @param i  the slot
 * @return the item id, or -1
 */
short cBECharProfileDB::getBoltIdAt(int i)
{
    if (i >= mNumBolts)
        return -1;
    return *(short*)((i << 2) + (int)this + 0x290);
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", setBoltBought__16cBECharProfileDBii);
#ifdef SKIP_ASM
/**
 * Sets or clears flag 2 of item @p id in a character profile's item list (through the lookup at +0x288).
 *
 * An id with no slot dereferences a null pointer.
 *
 * @param id  the item id
 * @param on  nonzero to set the flag
 */
void cBECharProfileDB::setBoltBought(int id, int on)
{
    int idx = mpBoltsMap[id];
    tBEProfileBolt* item;
    if (idx >= 0)
        item = &((&mBolts[0]))[idx];
    else
        item = 0;
    if (on)
        *(short*)&item->flags |= 2;
    else
        *(short*)&item->flags &= ~2;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", setBoltVisible__16cBECharProfileDBii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" bool applyBoltRules__16cBECharProfileDBii(cBECharProfileDB* self, int id, int on);



static inline tBEProfileBolt* getItem_151C90(cBECharProfileDB* self, int id)
{
    int idx = self->mpBoltsMap[id];
    if (idx >= 0)
        return &((&self->mBolts[0]))[idx];
    return 0;
}

static inline int isOwned_151C90(tBEProfileBolt* p)
{
    return p->flags & 0x10;
}

static inline int hasFlag_151C90(tBEBoltDef* d, int mask)
{
    return d->flags & mask;
}

static inline tBEBoltDef* getDef_151C90(cBEBoltDB* db, int i)
{
    if (i < 0)
        return 0;
    return &db->mpCharBolts[i];
}

/**
 * Marks item @p id owned or not (flag 0x10) in a character profile, cascading to related items.
 *
 * Owning an item whose definition has flag 1 first un-owns the other members of its group (those owned or with flag
 * 8); un-owning one that was owned (or has flag 8) un-owns its dependants. A real change then applies the item's links
 * (cBECharProfileDB::applyBoltRules). Returns false as soon as a nested change fails.
 *
 * @param id  the item id
 * @param on  nonzero to own
 * @return true on success, false on failure
 */
// Sets item id owned/unowned; turning on cascades turn-offs to conflicting items (def flag 1), turning off
// cascades to dependent items (owned before or def flag 8). Then applies the item's links; 0 on failure.
bool cBECharProfileDB::setBoltVisible(int id, int on)
{
    cBECharProfileDB* self = this;
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    tBEBoltDef* def = getDef_151C90(db, db->findBoltIndex(self->mCharacterID, id));
    tBEProfileBolt* item = getItem_151C90(self, id);
    int bit1 = hasFlag_151C90(def, 1) != 0;
    int bit8 = hasFlag_151C90(def, 8) != 0;
    int wasOn = isOwned_151C90(item) != 0;
    if (on)
        item->flags |= 0x10;
    else
        item->flags &= ~0x10;
    if (on && wasOn)
        return true;
    if (on && bit1)
    {
        int rid = def->parentId;
        tBEBoltDef* rel = db->getFirstChildBolt(self->mCharacterID, rid);
        int n = db->countChildBolts(self->mCharacterID, rid);
        for (int i = 0; i < n; i++, rel++)
        {
            int sid = rel->id;
            if (sid != id)
            {
                int j = self->mpBoltsMap[sid];
                if (j >= 0 && (isOwned_151C90(&((&self->mBolts[0]))[j]) || (rel->flags & 8)))
                {
                    if (self->setBoltVisible(sid, 0) == 0)
                        return false;
                }
            }
        }
    }
    else if (!on && (wasOn || bit8))
    {
        tBEBoltDef* rel = db->getFirstChildBolt(self->mCharacterID, id);
        int n = db->countChildBolts(self->mCharacterID, id);
        for (int i = 0; i < n; i++, rel++)
        {
            if (self->setBoltVisible(rel->id, 0) == 0)
                return false;
        }
    }
    if ((on && !wasOn) || (!on && wasOn))
    {
        if (self->applyBoltRules(id, on) == 0)
            return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", applyBoltRules__16cBECharProfileDBii);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getItem_151EF0(cBECharProfileDB* self, int id)
{
    int idx = self->mpBoltsMap[id];
    if (idx >= 0)
        return &((&self->mBolts[0]))[idx];
    return 0;
}

static inline int isOwned_151EF0(tBEProfileBolt* p)
{
    return p->flags & 0x10;
}

static inline tBEBoltDef* getDef_151EF0(cBEBoltDB* db, int i)
{
    if (i < 0)
        return 0;
    return &db->mpCharBolts[i];
}

/**
 * Applies the dependency links of item @p id for the given owned state: each link may own or un-own another item.
 *
 * Links come from cBEBoltDB::getBoltRules. A link is skipped when its target is kNoBoltID (-1), when its condition item's owned
 * state differs from the link's, or when the target is already in the wanted state (unless it is owned and its
 * definition has flag 8). A link to @p id itself only sets its flag; others go through
 * cBECharProfileDB::setBoltVisible.
 *
 * @param id  the item id
 * @param on  the item's new owned state
 * @return true on success, false if a nested change failed
 */
// Sets item id owned/unowned and applies its dependency links (cascading through cBECharProfileDB::setBoltVisible); 0 on failure.
bool cBECharProfileDB::applyBoltRules(int id, int on)
{
    cBECharProfileDB* self = this;
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    int n = 0;
    tBEBoltRule* link = db->getBoltRules(self->mCharacterID, id, on, &n);
    tBEProfileBolt* item = getItem_151EF0(self, id);
    for (int i = 0; i < n; i++, link++)
    {
        if (link->targetBoltId == kNoBoltID)
            continue;
        if (link->condBoltId != kNoBoltID)
        {
            if ((isOwned_151EF0(getItem_151EF0(self, link->condBoltId)) != 0) != (link->condOn != 0))
                continue;
        }
        tBEProfileBolt* targetItem = &((&self->mBolts[0]))[self->mpBoltsMap[link->targetBoltId]];
        int has = isOwned_151EF0(targetItem) != 0;
        if (has == (link->targetOn != 0))
        {
            if (has)
                continue;
            if (!(getDef_151EF0(db, db->findBoltIndex(self->mCharacterID, link->targetBoltId))->flags & 8))
                continue;
        }
        if (targetItem->id == id)
        {
            if (link->targetOn)
                item->flags |= 0x10;
            else
                item->flags &= ~0x10;
        }
        else if (self->setBoltVisible(targetItem->id, link->targetOn != 0) == 0)
        {
            return false;
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", reapplyBoltRules__16cBECharProfileDBPi);
#ifdef SKIP_ASM
static inline tBEProfileBolt* getItem_001520E8(cBECharProfileDB* self, int id)
{
    int idx = self->mpBoltsMap[id];
    if (idx >= 0)
        return &((&self->mBolts[0]))[idx];
    return 0;
}

/**
 * Re-applies the links of every owned item whose definition has flag 0x1000, and reports whether there were any.
 *
 * @param changed  receives 1 when at least one such item was owned, else 0
 * @return true on success, false if applying links failed
 */
bool cBECharProfileDB::reapplyBoltRules(int* changed)
{
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    int n = db->getNumCharBolts(mCharacterID);
    tBEBoltDef* def = db->getCharBolts(mCharacterID);
    *changed = 0;
    for (int i = 0; i < n; i++, def++)
    {
        if (def->flags & 0x1000)
        {
            if (getItem_001520E8((this), def->id)->flags & 0x10)
            {
                *changed = 1;
                if (applyBoltRules(def->id, 1) == 0)
                    return false;
            }
        }
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", showDefaultBolts__16cBECharProfileDB);
#ifdef SKIP_ASM
static inline tBEProfileBolt* Find_1521F0(cBECharProfileDB* self, int id)
{
    int idx = self->mpBoltsMap[id];
    if (idx >= 0)
        return &((&self->mBolts[0]))[idx];
    return 0;
}

/**
 * Gives a character profile each group's prize item when none of the group's owned items has definition flag 0x10.
 *
 * For each group of the character kind: lists the group's items (cBEBoltDB::collectChildBolts) and, if no owned item has flag 0x10,
 * owns the group's prize (cBECharProfileDB::setBoltVisible).
 *
 * @return 1, or 0 when a prize could not be owned
 */
int cBECharProfileDB::showDefaultBolts()
{
    int i = 0;
    int ok = 1;
    cBEBoltDB* db = (cBEBoltDB*)cBEBoltInterface::getBoltDB();
    tBEBoltGroup* group = db->getCharGroups(mCharacterID);
    int n = db->getNumCharGroups(mCharacterID);
    for (; i < n; i++, group++)
    {
        tBEBoltDef* list[528];
        int cnt = db->collectChildBolts(mCharacterID, group->id, list, -1, 1);
        int j;
        for (j = 0; j < cnt; j++)
        {
            if (!(Find_1521F0((this), list[j]->id)->flags & 0x10))
                continue;
            if (list[j]->flags & 0x10)
                break;
        }
        if (j == cnt)
        {
            if (setBoltVisible(group->prize, 1) == 0)
            {
                ok = 0;
                break;
            }
        }
    }
    return ok;
}
#endif


//100%
INCLUDE_ASM("be/bedbprofile", isBoltVisible__16cBECharProfileDBi);
#ifdef SKIP_ASM
static inline bool testFlag_152340(unsigned int flags, unsigned int mask)
{
    return (flags & mask) != 0;
}

/**
 * Tells whether item @p id is owned (flag 0x10) in a character profile's item list (no check for a missing id).
 *
 * @param id  the item id
 * @return true when owned
 */
bool cBECharProfileDB::isBoltVisible(int id)
{
    int idx = mpBoltsMap[id];
    unsigned int flags = *(unsigned short*)((idx << 2) + (int)this + 0x292);
    return testFlag_152340(flags, 0x10);
}
#endif
//100%
INCLUDE_ASM("be/bedbprofile", hasBoltFlags__16cBECharProfileDBiUi);
#ifdef SKIP_ASM
/**
 * Tells whether item @p id has every flag in @p mask set in a character profile's item list (no check for a missing
 * id).
 *
 * @param id  the item id
 * @param mask  the flags to test
 * @return true when all are set
 */
bool cBECharProfileDB::hasBoltFlags(int id, unsigned int mask)
{
    int idx = mpBoltsMap[id];
    unsigned int flags = *(unsigned short*)((idx << 2) + (int)this + 0x292);
    return (~flags & mask) == 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", cBECharProfileDB_getScoreStats__FPvii);
#ifdef SKIP_ASM


/**
 * Returns a character's score record for a location and event.
 *
 * The index comes from cBELibrary_getScoreType(); the 26 eight-byte records start at +0xAD0.
 *
 * @param locID  the location (On Tour: eBELocationID)
 * @param event  the event or stat kind (On Tour: eBEGameEvent)
 * @return the record, or 0 when the pair has none (kNoScoreType)
 */
void* cBECharProfileDB::getScoreStats(int locID, int event)
{
    int type = cBELibrary::getScoreType(locID, event);
    if (type == kNoScoreType) {
        return 0;
    }
    return &((&this->mScoreStats[0]))[type];
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", hasVisitedPeak__16cBECharProfileDBi);
#ifdef SKIP_ASM
// Local mask table; the original was likely `int masks[3] = { 0x64923, 0x18924C, 0x21A490 };`
// whose compiler-generated literal splat names D_0045A7C0.
struct sProfileMasks_001523E8
{
    int m[3];
};
extern const sProfileMasks_001523E8 D_0045A7C0;

/**
 * Returns whether the character has visited any location of peak @p kind (0-2).
 *
 * Tests the visited-location bits at +0xACC (cBECharProfileDB_setLocationVisited) against the peak's mask: 0x64923,
 * 0x18924C or 0x21A490 (from D_0045A7C0). No range check on @p kind.
 *
 * @param kind  the peak, 0-2
 * @return true when a location of that peak was visited
 */
bool cBECharProfileDB::hasVisitedPeak(int kind)
{
    sProfileMasks_001523E8 masks = D_0045A7C0;
    return ((int)mVisitLocFlags & masks.m[kind]) != 0;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", cBECharProfileDB_setLocationVisited);
#ifdef SKIP_ASM
/**
 * Marks a location as visited or not visited in a character profile.
 *
 * Sets or clears bit @p bit of the visited mask at +0xACC; the release build does not range-check it.
 *
 * @param bit  the location (On Tour eBELocationID locID)
 * @param on  On Tour visited: nonzero marks it visited
 */
void cBECharProfileDB::setLocationVisited(int bit, bool on)
{
    int mask = 1 << bit;
    if (on)
        *(int*)&mVisitLocFlags |= mask;
    else
        *(int*)&mVisitLocFlags &= ~mask;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", updateScoreStats__16cBECharProfileDBiiUi);
#ifdef SKIP_ASM

static inline int IsBetter_00152460(int stat, tBETrackScore* s, unsigned int value)
{
    switch (stat)
    {
    case 0:
    case 4:
    case 6:
    case 7:
    case 8:
        return value < s->uiHighScore;
    default:
        return s->uiHighScore < value;
    }
}

/**
 * Records @p value as the character's best for a location and event if it beats the stored one; returns true if so.
 *
 * The record is the 8-byte entry at +0xAD0 that cBELibrary_getScoreType(@p locationId, @p stat) selects (as in
 * cBECharProfileDB_getScoreStats); kNoScoreType (none) and @p value 0 return false. For @p stat 0, 4, 6, 7 and 8 lower
 * is better (times), for the rest higher (points); an empty record (0) always takes the value.
 *
 * @param locationId  the location
 * @param stat  the event kind, which also decides whether lower or higher is better
 * @param value  the new score or time
 * @return true when the record was updated
 */
bool cBECharProfileDB::updateScoreStats(int locationId, int stat, unsigned int value)
{
    int type = cBELibrary::getScoreType(locationId, stat);
    if (type == kNoScoreType)
        return false;
    if (value == 0)
        return false;
    tBETrackScore* scoreStat = &((&mScoreStats[0]))[type];
    if (scoreStat->uiHighScore == 0 || IsBetter_00152460(stat, scoreStat, value))
    {
        scoreStat->uiHighScore = value;
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("be/bedbprofile", updateMedalStats__16cBECharProfileDBiii);
#ifdef SKIP_ASM

struct sEventDef_00152528
{
    char pad0[0x54];
    int category;       // 0x54
    char pad58[0xC];
};
extern sEventDef_00152528 cBELibrary_locationDB[];

/**
 * Records finishing place @p place for an event in the character's profile; returns true when it is a new best.
 *
 * Nothing happens for @p place kMEDAL_NONE or a pair without a record (cBELibrary_getScoreType gives kNoScoreType).
 * Otherwise the record in mScoreStats is marked played and its count incremented for places 0 and 1. A place not
 * better than the stored best returns false. The first place stored (best still kMEDAL_NONE) also bumps the
 * mPeakMainEventMedals counters of the location's category (cBELibrary_locationDB[@p ev] +0x54): the race medals for
 * @p mode 0, the freestyle medals for modes 1-3.
 *
 * @param ev  the location
 * @param mode  the event kind
 * @param place  the finishing place / medal (eBEMedalID, 0 best), or kMEDAL_NONE for none
 * @return true when the best place was updated
 */
bool cBECharProfileDB::updateMedalStats(int ev, int mode, int place)
{
    if (place != kMEDAL_NONE)
    {
        int type = cBELibrary::getScoreType(ev, mode);
        if (type != kNoScoreType)
        {
            tBETrackScore* placeStat = &mScoreStats[type];
            placeStat->hasPlayed = 1;
            if ((unsigned int)place < 2)
                placeStat->iNumGoldOrPlat++;
            if (placeStat->BestMedal != kMEDAL_NONE)
            {
                if (place >= placeStat->BestMedal)
                    goto fail;
            }
            else
            {
                int cat = cBELibrary_locationDB[ev].category;
                if (mode == 0)
                    mPeakMainEventMedals[cat].uiNumRaceMedals++;
                else if ((unsigned int)(mode - 1) < 3)
                    mPeakMainEventMedals[cat].uiNumFreeStyleMedals++;
            }
            placeStat->BestMedal = place;
            return true;
        }
    }
fail:
    return false;
}
#endif
