#include "common.h"
#include "vtable.h"
#include "be/bedbprofile.h"
#include "be/belibrary.h"
#include "bx/memnew.h"
#include "be/beinterface.h"
#include "be/beintecon.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "be/be.h"
#include "be/beintstat.h"
#include "libc.h"

//100%
INCLUDE_ASM("be/beintecon", be_initStartingTricks);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct sBagtSlot0558 {
    unsigned char a;
    unsigned char b;
    unsigned short c;
    unsigned short d;
};
struct sBagtDef0558 {
    int pad_0x00[3];
    unsigned short count;
    unsigned short pad_0x0E;
    int pad_0x10;
};
extern const sBagtDef0558 kGrabDB_bagt[] __asm__("kGrabDB");
extern "C" void MEM_fill(void*, int, int);

/**
 * Fills one character's trick record with its starting choices: chosen variants for grabs 0-4 and 9 by @p mode, and
 * the variant masks of the first 15 grabs.
 *
 * Clears 90 bytes, then sets each grab's two variant bytes from a per-character table (@p mode 0-8, else a default).
 * For grabs 0-14 both masks get one bit per variant in kGrabDB (+0xC count) minus bits 0-1; the first mask (for
 * sale) also drops the second chosen variant. cBECharProfileDB::init calls it.
 *
 * @param mode  the character (eBECharacters; selects the starting choices)
 * @param entries  the record's first entries (6 bytes each)
 */
extern "C" void be_initStartingTricks(int mode, sBagtSlot0558* entries)
{
    int i;
    MEM_fill(entries, 0, 90);
    switch (mode) {
    case kCHAR_MOBY:
        entries[0].a = 1; entries[0].b = 3; entries[1].a = 0; entries[1].b = 2; entries[2].a = 0; entries[2].b = 2;
        entries[3].a = 1; entries[3].b = 2; entries[4].a = 0; entries[4].b = 7; entries[9].a = 1; entries[9].b = 3;
        break;
    case kCHAR_KAORI:
        entries[0].a = 0; entries[0].b = 2; entries[1].a = 0; entries[1].b = 2; entries[2].a = 1; entries[2].b = 3;
        entries[3].a = 0; entries[3].b = 3; entries[4].a = 1; entries[4].b = 2; entries[9].a = 0; entries[9].b = 9;
        break;
    case kCHAR_ALLEGRA:
        entries[0].a = 1; entries[0].b = 3; entries[1].a = 1; entries[1].b = 3; entries[2].a = 0; entries[2].b = 2;
        entries[3].a = 0; entries[3].b = 2; entries[4].a = 0; entries[4].b = 8; entries[9].a = 1; entries[9].b = 3;
        break;
    case kCHAR_MAC:
        entries[0].a = 1; entries[0].b = 2; entries[1].a = 0; entries[1].b = 3; entries[2].a = 0; entries[2].b = 3;
        entries[3].a = 1; entries[3].b = 2; entries[4].a = 0; entries[4].b = 2; entries[9].a = 1; entries[9].b = 6;
        break;
    case kCHAR_ZOE:
        entries[0].a = 1; entries[0].b = 3; entries[1].a = 1; entries[1].b = 2; entries[2].a = 0; entries[2].b = 2;
        entries[3].a = 1; entries[3].b = 2; entries[4].a = 1; entries[4].b = 10; entries[9].a = 1; entries[9].b = 3;
        break;
    case kCHAR_GRIFF:
        entries[0].a = 0; entries[0].b = 2; entries[1].a = 0; entries[1].b = 3; entries[2].a = 0; entries[2].b = 2;
        entries[3].a = 0; entries[3].b = 2; entries[4].a = 0; entries[4].b = 3; entries[9].a = 1; entries[9].b = 7;
        break;
    case kCHAR_ELISE:
        entries[0].a = 0; entries[0].b = 2; entries[1].a = 0; entries[1].b = 2; entries[2].a = 1; entries[2].b = 3;
        entries[3].a = 0; entries[3].b = 3; entries[4].a = 1; entries[4].b = 2; entries[9].a = 0; entries[9].b = 8;
        break;
    case kCHAR_NATE:
        entries[0].a = 1; entries[0].b = 3; entries[1].a = 1; entries[1].b = 2; entries[2].a = 0; entries[2].b = 2;
        entries[3].a = 1; entries[3].b = 3; entries[4].a = 0; entries[4].b = 9; entries[9].a = 0; entries[9].b = 2;
        break;
    case kCHAR_PSYMON:
        entries[0].a = 1; entries[0].b = 3; entries[1].a = 1; entries[1].b = 2; entries[2].a = 0; entries[2].b = 3;
        entries[3].a = 1; entries[3].b = 2; entries[4].a = 0; entries[4].b = 3; entries[9].a = 0; entries[9].b = 10;
        break;
    default:
        entries[0].a = 0; entries[0].b = 2; entries[1].a = 1; entries[1].b = 3; entries[2].a = 0; entries[2].b = 3;
        entries[3].a = 1; entries[3].b = 3; entries[4].a = 1; entries[4].b = 6; entries[9].a = 1; entries[9].b = 2;
        break;
    }
    for (i = 0; i < 15; i++) {
        int j;
        entries[i].c = 0;
        entries[i].d = 0;
        for (j = 0; j < kGrabDB_bagt[i].count; j++) {
            entries[i].c |= 1 << j;
            entries[i].d |= 1 << j;
        }
        entries[i].d &= 0xFFFC;
        entries[i].c = (entries[i].c & 0xFFFC) & ~(1 << entries[i].b);
    }
}
#endif

//99.58%
INCLUDE_ASM("be/beintecon", cBEEconInterface_getThis__Fv);
#ifdef SKIP_ASM
/**
 * Returns the back end's economy interface singleton, creating it on first use.
 *
 * The first call allocates 0x10 bytes tagged "BEEconInt", clears the word at +0x8 and stores the vtable.
 *
 * @return the economy interface
 */
void* cBEEconInterface_getThis()
{
    if (cBEEconInterface_instance == 0) {
#if RETAIL_VTABLES
        cBEEconInterface* mem = (cBEEconInterface*)cMemMan_alloc(0x10, "BEEconInt", 0, 0);
        mem->bIsActive = 0;
        *(void**)&VPTR_OF(cBEInterface, mem) = cBEEconInterface_vtbl;
#else
        cBEEconInterface* mem = new ("BEEconInt", 0, 0) cBEEconInterface;
        mem->bIsActive = 0;
#endif /* RETAIL_VTABLES */
        cBEEconInterface_instance = (cBEEconInterface*)(mem);
    }
    return cBEEconInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", cBEEconInterface_getMoney);
#ifdef SKIP_ASM
/**
 * Returns a character's cash (mMoney of its profile record).
 *
 * @param iHuman  the profile index; 2 or more gives 0
 * @param charType  the character id
 * @return the cash, or 0
 */
int cBEEconInterface::getMoney(int iHuman, int charType) const
{
    if (iHuman >= 2) {
        return 0;
    }
    return cBELibrary::profileLib[iHuman][charType].mMoney;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getMoney1__C16cBEEconInterfacei);
#ifdef SKIP_ASM
/**
 * Returns @p rider's money: mMoney of its character profile (cBELibrary::profileLib[profile][character]).
 *
 * @param rider  the rider (selects profile slot and character)
 * @return the money
 */
int cBEEconInterface::getMoney1(int rider) const
{
    int profileSlot = cBELibrary_getProfileIndex(rider);
    int characterId = cBELibrary_getCharacterID(rider);
    return cBELibrary::profileLib[profileSlot][characterId].mMoney;
}
#endif


//100%
INCLUDE_ASM("be/beintecon", cBEEconInterface_getTotalMoneyEarned__FPvii);
#ifdef SKIP_ASM
/**
 * Returns the total money a character has earned (mTotalMoneyEarned of its profile record).
 *
 * @param iHuman  the profile index; 2 or more gives 0
 * @param charType  the character id
 * @return the total earned, or 0
 */
int cBEEconInterface::getTotalMoneyEarned(int iHuman, int charType) const
{
    if (iHuman >= 2) {
        return 0;
    }
    return cBELibrary::profileLib[iHuman][charType].mTotalMoneyEarned;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getTotalMoneyEarned1__C16cBEEconInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the total money earned by a rider's character, found from the rider's profile and character.
 *
 * @param rider  the rider index (On Tour: iRider)
 * @return the total earned (mTotalMoneyEarned of the profile record)
 */
int cBEEconInterface::getTotalMoneyEarned1(int rider) const
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    int characterId = cBELibrary_getCharacterID(rider);
    return cBELibrary::profileLib[profileIndex][characterId].mTotalMoneyEarned;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", setMoney__16cBEEconInterfaceiii);
#ifdef SKIP_ASM
/**
 * Sets the money (mMoney) of character @p characterId in profile slot @p profileIndex; does nothing for slots >= 2.
 *
 * @param profileIndex  the profile slot (only 0 and 1 are stored)
 * @param characterId  the character
 * @param value  the new amount
 */
void cBEEconInterface::setMoney(int profileIndex, int characterId, int value)
{
    if (profileIndex < 2) {
        cBELibrary::profileLib[profileIndex][characterId].mMoney = value;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintecon", cBEEconInterface_addMoney);
#ifdef SKIP_ASM
/**
 * Adds @p amount to the money (mMoney) and the total money earned (mTotalMoneyEarned) of character @p characterId in
 * profile slot @p humanIndex.
 *
 * @param humanIndex  the profile slot (0 or 1; 2 and up do nothing and return 0)
 * @param characterId  the character
 * @param amount  the money earned
 * @return the new money, or 0
 */
int cBEEconInterface::addMoney(int humanIndex, int characterId, unsigned int amount)
{
    if (humanIndex >= 2) {
        return 0;
    }
    cBELibrary::profileLib[humanIndex][characterId].mMoney += amount;
    cBELibrary::profileLib[humanIndex][characterId].mTotalMoneyEarned += amount;
    return cBELibrary::profileLib[humanIndex][characterId].mMoney;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", addMoney1__16cBEEconInterfaceii);
#ifdef SKIP_ASM
/**
 * Adds @p amount to @p rider's money and total earned: cBEEconInterface_addMoney with the rider's profile slot and character.
 *
 * @param rider  the rider
 * @param amount  the money earned
 * @return the new money, or 0 for profile slots >= 2
 */
int cBEEconInterface::addMoney1(int rider, int amount)
{
    int profile = cBELibrary_getProfileIndex(rider);
    return addMoney(profile, cBELibrary_getCharacterID(rider), amount);
}
#endif

//100%
INCLUDE_ASM("be/beintecon", cBEEconInterface_reduceMoney);
#ifdef SKIP_ASM
/**
 * Subtracts @p amount from the money (mMoney) of character @p characterId in profile slot @p profileIndex.
 *
 * The total earned (mTotalMoneyEarned) is left alone; there is no check that the balance covers the amount.
 *
 * @param profileIndex  the profile slot (0 or 1; 2 and up do nothing and return 0)
 * @param characterId  the character
 * @param amount  the money spent
 * @return the money left, or 0
 */
int cBEEconInterface::reduceMoney(int profileIndex, int characterId, unsigned int amount)
{
    if (profileIndex >= 2) {
        return 0;
    }
    return cBELibrary::profileLib[profileIndex][characterId].mMoney -= amount;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getPeakPass__16cBEEconInterfaceiiii);
#ifdef SKIP_ASM
/**
 * Unlocks or locks peak @p peak (kPEAK_2 or kPEAK_3) for character @p characterId of profile slot @p profileIndex:
 * stores !@p unlocked in bPeak2Locked (peak 1) or bPeak3Locked (peak 2) of the character's profile record.
 *
 * Other peak numbers change nothing.
 *
 * @param profileIndex  the profile slot (0 or 1; 2 and up return 0)
 * @param characterId  the character
 * @param peak  the peak (eBEPeakID), kPEAK_2 or kPEAK_3
 * @param unlocked  nonzero to unlock
 * @return true, or false for profile slots >= 2
 */
// Sets the locked state of a peak for a profile/character: stores the inverse of `unlocked`.
bool cBEEconInterface::getPeakPass(int profileIndex, int characterId, int peak, int unlocked)
{
    if (profileIndex >= 2) {
        return false;
    }
    unlocked ^= 1;
    if (peak == kPEAK_2) {
        cBELibrary::profileLib[profileIndex][characterId].bPeak2Locked = unlocked;
    } else if (peak == kPEAK_3) {
        cBELibrary::profileLib[profileIndex][characterId].bPeak3Locked = unlocked;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", buyAttribute__16cBEEconInterfaceiiUi);
#ifdef SKIP_ASM
/**
 * Buys one point of attribute @p attribute for character @p characterId of profile slot @p humanIndex, if affordable.
 *
 * The seven attribute bytes are the character profile's statDB. The price is cBEEconInterface::getAttribCost(points / 5
 * - 1); when the money (mMoney) covers it and the attribute is not at kAttribPointsMax (55), the money drops by the
 * price, the attribute rises by 1 and the stat interface's vtable slot 2 runs.
 *
 * @param humanIndex  the profile slot (2 and up return 0)
 * @param characterId  the character
 * @param attribute  the attribute (eBEAttributes), 0-6 (others read a null pointer)
 * @return true if bought
 */
bool cBEEconInterface::buyAttribute(int humanIndex, int characterId, unsigned int attribute)
{
    signed char *attribLevel;
    int cur;
    int cost;

    if (humanIndex >= 2) {
        return false;
    }
    {
        attribLevel = 0;
        cur = cBELibrary::profileLib[humanIndex][characterId].mMoney;
        switch (attribute) {
        case kATTRIB_SPEED:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cSpeed;
            break;
        case kATTRIB_ACCEL:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cAccel;
            break;
        case kATTRIB_TRICK:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cTrick;
            break;
        case kATTRIB_EDGING:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cEdging;
            break;
        case kATTRIB_SPIN:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cSpin;
            break;
        case kATTRIB_TOUGH:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cToughness;
            break;
        case kATTRIB_STAB:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cStability;
            break;
        }
        cost = this->getAttribCost(*attribLevel / 5 - 1);
        if (cur < cost || *attribLevel == kAttribPointsMax) {
            return false;
        }
        cBELibrary::profileLib[humanIndex][characterId].mMoney -= cost;
        *attribLevel = (unsigned char)*attribLevel + 1;
        ((cBEInterface*)cBEStatInterface::getThis())->discard();
        return true;
    }
}
#endif


//100%
INCLUDE_ASM("be/beintecon", getAttribCost__16cBEEconInterfacei);
#ifdef SKIP_ASM
struct sEconEntry {
    int key;
    int value;
};

struct sEconTable {
    sEconEntry entries[1];
};

/**
 * Returns the price of an attribute point at level @p levelIndex: the second word of entry @p levelIndex of
 * cBELibrary::attribCost.
 *
 * @param levelIndex  the level index (callers pass level - 1)
 * @return the price
 */
int cBEEconInterface::getAttribCost(int levelIndex)
{
    return ((sEconTable*)cBELibrary::attribCost)->entries[levelIndex].value;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", sellAttribute__16cBEEconInterfaceiiUi);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
struct sEcon0E68 { int a; int b; };
extern sEcon0E68 cBELibrary_attribCost_0E68[] __asm__("cBELibrary_attribCost");

/**
 * Refunds one point of attribute @p kind for character @p characterId of slot @p profile, unless the attribute is at
 * kAttribPointsMin (5).
 *
 * Adds the price cBELibrary::attribCost[(points - 1) / 5] to the money (mMoney), then increments the attribute byte
 * (statDB byte @p kind) instead of decrementing it (likely a bug; nothing calls this function).
 *
 * @param profile  the profile slot (2 and up return 0)
 * @param characterId  the character
 * @param kind  the attribute (eBEAttributes), 0-6
 * @return true if refunded
 */
bool cBEEconInterface::sellAttribute(int profile, int characterId, unsigned int kind)
{
    signed char* attribLevel;
    if (profile >= 2) return false;
    attribLevel = 0;
    switch (kind) {
    case kATTRIB_SPEED: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cSpeed; break;
    case kATTRIB_ACCEL: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cAccel; break;
    case kATTRIB_TRICK: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cTrick; break;
    case kATTRIB_EDGING: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cEdging; break;
    case kATTRIB_SPIN: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cSpin; break;
    case kATTRIB_TOUGH: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cToughness; break;
    case kATTRIB_STAB: attribLevel = &cBELibrary::profileLib[profile][characterId].statDB.cStability; break;
    }
    if (*attribLevel == kAttribPointsMin) return false;
    {
        int refund = cBELibrary_attribCost_0E68[(*attribLevel - 1) / 5].b;
        cBELibrary::profileLib[profile][characterId].mMoney += refund;
    }
    (*attribLevel)++;
    return true;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getCashReward__16cBEEconInterfaceiii);
#ifdef SKIP_ASM
struct sEconPrize_151040
{
    int key;
    int prize[4];
};
extern sEconPrize_151040 cBELibrary_cashPrizeTable[];

/**
 * Returns the prize money for medal @p medal.
 *
 * For @p place 6-11: cBENewRaceInterface::getPeakRewardAmount(race, @p place, tier) with tier 2 for medals 0-1, 1 for medal 2 and 0 for medal 3.
 * Otherwise the cBELibrary_cashPrizeTable row (17 rows) whose key is @p key, column @p medal, times 100. 0 when nothing matches.
 *
 * @param medal  the medal (eBEMedalID), 0-3
 * @param key  the track key matched against cBELibrary_cashPrizeTable
 * @param place  the event (6-11 are the peak events)
 * @return the money
 */
int cBEEconInterface::getCashReward(int medal, int key, int place)
{
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    int reward = 0;
    if ((unsigned int)(place - 6) < 6)
    {
        switch (medal)
        {
        case kMEDAL_PLATINUM:
        case kMEDAL_GOLD:
            reward = race->getPeakRewardAmount(place, 2);
            break;
        case kMEDAL_SILVER:
            reward = race->getPeakRewardAmount(place, 1);
            break;
        case kMEDAL_BRONZE:
            reward = race->getPeakRewardAmount(place, 0);
            break;
        }
    }
    else
    {
        for (int i = 0; i < 17; i++)
        {
            if (cBELibrary_cashPrizeTable[i].key != key) continue;
            switch (medal)
            {
            case kMEDAL_PLATINUM:
                reward = cBELibrary_cashPrizeTable[i].prize[0] * 100;
                break;
            case kMEDAL_GOLD:
                reward = cBELibrary_cashPrizeTable[i].prize[1] * 100;
                break;
            case kMEDAL_SILVER:
                reward = cBELibrary_cashPrizeTable[i].prize[2] * 100;
                break;
            case kMEDAL_BRONZE:
                reward = cBELibrary_cashPrizeTable[i].prize[3] * 100;
                break;
            }
        }
    }
    return reward;
}
#endif

//100%
INCLUDE_ASM("be/beintecon", cBEEconInterface_getCollectableCash);
#ifdef SKIP_ASM
/**
 * Returns the cash a collectible is worth on peak @p level: 1000 for 1, 2000 for 2, otherwise 500.
 *
 * @param level  the peak (eBEPeakID; [O] On Tour eBEPeakID peak), 0-2
 * @return the cash
 */
int cBEEconInterface::getCollectableCash(int level) const
{
    switch (level)
    {
    case kPEAK_1:
    default:
        return 500;
    case kPEAK_2:
        return 1000;
    case kPEAK_3:
        return 2000;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getMissionCash__C16cBEEconInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the cash a mission of difficulty @p level pays: 4000 for 2, 6000 for 3, otherwise 2000.
 *
 * @param level  the mission level, 1-3
 * @return the cash
 */
int cBEEconInterface::getMissionCash(int level) const
{
    switch (level)
    {
    case 1:
    default:
        return 2000;
    case 2:
        return 4000;
    case 3:
        return 6000;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintecon", getCostForNextIncrement__16cBEEconInterfaceiiUi);
#ifdef SKIP_ASM
/**
 * Returns the attribute-cost table price for the next point of attribute @p attribute of character @p characterId in slot @p humanIndex:
 * cBELibrary::attribCost[(points + 1) / 5].
 *
 * Note cBEEconInterface::buyAttribute charges cBELibrary::attribCost[points / 5 - 1] instead.
 *
 * @param humanIndex  the profile slot (2 and up return 0)
 * @param characterId  the character
 * @param attribute  the attribute (eBEAttributes), 0-6
 * @return the price
 */
int cBEEconInterface::getCostForNextIncrement(int humanIndex, int characterId, unsigned int attribute)
{
    signed char *attribLevel;
    if (humanIndex >= 2) {
        return 0;
    }
    {
        attribLevel = 0;
        switch (attribute) {
        case kATTRIB_SPEED:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cSpeed;
            break;
        case kATTRIB_ACCEL:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cAccel;
            break;
        case kATTRIB_TRICK:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cTrick;
            break;
        case kATTRIB_EDGING:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cEdging;
            break;
        case kATTRIB_SPIN:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cSpin;
            break;
        case kATTRIB_TOUGH:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cToughness;
            break;
        case kATTRIB_STAB:
            attribLevel = &cBELibrary::profileLib[humanIndex][characterId].statDB.cStability;
            break;
        }
        return ((sEconTable*)cBELibrary::attribCost)->entries[(*attribLevel + 1) / 5].value;
    }
}
#endif
