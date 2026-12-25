#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "be/bedbprofile.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "be/beintnetwork.h"
#include "be/beintoption.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "placementnew.h"
#include "bx/memnew.h"
#include "util/bxps2memcard.h"
#include "be/beintaggression.h"
#include "be/beintscore.h"
#include "be/belibrary.h"

#ifdef SKIP_ASM
int cBELibrary_getProfileIndex(int);
extern cBECharProfileDB cBELibrary_profileLib[][10];
int cBENewPlayerInterface_isMissionMan(int index);
#endif

//100%
INCLUDE_ASM("be/beintstat", getThis__16cBEStatInterface);
#ifdef SKIP_ASM
extern sVEntry<void(void*)> cBEStatInterface_vtbl[];

/**
 * Returns the stat interface singleton, creating it on first use.
 *
 * The instance lives in cBEStatInterface_instance: 0x10 bytes tagged "BECharInt", with its vtable stored and slot 2
 * (discard) run on it.
 *
 * @return the stat interface
 */
void* cBEStatInterface::getThis()
{
    if (cBEStatInterface_instance == 0) {
#if RETAIL_VTABLES
        cBEStatInterface* mem = (cBEStatInterface*)cMemMan_alloc(0x10, "BECharInt", 0, 0);
        cBEStatInterface_instance = (cBEStatInterface*)(mem);
        sVEntry<void(void*)>* vt = cBEStatInterface_vtbl;
        short thisAdjust = vt[2].delta; // slot 2: discard, read before the vptr store
        void (*fn)(void*) = vt[2].fn;
        (*(void**)&VPTR_OF(cBEInterface, mem)) = vt;
        mem->bIsActive = 0;
        fn(vthis(mem, thisAdjust));
#else
        cBEStatInterface* mem = new ("BECharInt", 0, 0) cBEStatInterface;
        cBEStatInterface_instance = mem;
        mem->bIsActive = 0;
        mem->discard();
#endif /* RETAIL_VTABLES */
    }
    return cBEStatInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", submit__16cBEStatInterface);
#ifdef SKIP_ASM
struct sPlayerStatRow;
extern sPlayerStatRow cBEStatInterface_currentStat[];

/**
 * Commits the working character stats cBEStatInterface_currentStat to the profiles.
 *
 * Copies the 7 stat bytes of each of 10 characters in 3 profiles into +0xBDF of the character records.
 */
void cBEStatInterface::submit()
{
    for (int i = 0; i < 10; i++)
    {
        cBELibrary_profileLib[0][i].statDB = ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[0][i];
        cBELibrary_profileLib[1][i].statDB = ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[1][i];
        cBELibrary_profileLib[2][i].statDB = ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[2][i];
    }
}
#endif

//100%
INCLUDE_ASM("be/beintstat", discard__16cBEStatInterface);
#ifdef SKIP_ASM
/**
 * Reloads the working character stats cBEStatInterface_currentStat from the profiles (the reverse of submit).
 */
void cBEStatInterface::discard()
{
    for (int i = 0; i < 10; i++)
    {
        ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[0][i] = cBELibrary_profileLib[0][i].statDB;
        ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[1][i] = cBELibrary_profileLib[1][i].statDB;
        ((tBEStatDB (*)[10])cBEStatInterface_currentStat)[2][i] = cBELibrary_profileLib[2][i].statDB;
    }
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getStatFromProfile__16cBEStatInterfaceiUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Returns one of the seven attribute bytes of a profile's current character, or -1 for an unknown attribute.
 *
 * Reads byte @p stat of statDB in the record of character cBELibrary_getCharacterID(@p profile) in profile
 * @p profile of cBELibrary_profileLib.
 *
 * @param profile  the human, used both as the profile index and to look up the character (On Tour iHuman)
 * @param stat  the attribute (eBEAttributes), 0-6
 * @return the attribute value, or -1
 */
// Returns one of a character's seven stat levels for the given profile, or -1.
int cBEStatInterface::getStatFromProfile(int profile, unsigned int stat)
{
    int charId = ((int)cBELibrary_getCharacterID(profile));
    switch (stat) {
    case kATTRIB_SPEED: {
        return cBELibrary_profileLib[profile][charId].statDB.cSpeed;
    }
    case kATTRIB_ACCEL: {
        return cBELibrary_profileLib[profile][charId].statDB.cAccel;
    }
    case kATTRIB_TRICK: {
        return cBELibrary_profileLib[profile][charId].statDB.cTrick;
    }
    case kATTRIB_EDGING: {
        return cBELibrary_profileLib[profile][charId].statDB.cEdging;
    }
    case kATTRIB_SPIN: {
        return cBELibrary_profileLib[profile][charId].statDB.cSpin;
    }
    case kATTRIB_TOUGH: {
        return cBELibrary_profileLib[profile][charId].statDB.cToughness;
    }
    case kATTRIB_STAB: {
        return cBELibrary_profileLib[profile][charId].statDB.cStability;
    }
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", cBEStatInterface_getStatDefault);
#ifdef SKIP_ASM
extern tBEStatDefault cBELibrary_statDefault_001482D0[] __asm__("cBELibrary_statDefault");

/**
 * Copies record @p character of cBELibrary_statDefault, the 15-byte per-character default-stat table, into @p dst.
 *
 * The struct is returned by value: @p dst is the caller's buffer (g++ passes it first) and @p iface the stat
 * interface. The record has the size of On Tour's tBEStatDefault (character id, start stats, maximum stats).
 *
 * @param dst  the result buffer
 * @param iface  the stat interface (not used)
 * @param character  the character
 * @return @p dst
 */
extern "C" tBEStatDefault* cBEStatInterface_getStatDefault(tBEStatDefault* dst, int iface, int character)
{
    *dst = cBELibrary_statDefault_001482D0[character];
    return dst;
}
#endif
//100%
INCLUDE_ASM("be/beintstat", cBEStatInterface_getRiderStatDefault);
#ifdef SKIP_ASM
extern tBEStatDefault cBELibrary_statDefault_00148328[] __asm__("cBELibrary_statDefault");

/**
 * Copies a rider's record of cBELibrary_statDefault, the 15-byte per-character default-stat table, into @p dst.
 *
 * The record is the one of character cBELibrary_getCharacterID(@p rider). The struct is returned by value: @p dst is
 * the caller's buffer (g++ passes it first) and @p iface the stat interface.
 *
 * @param dst  the result buffer
 * @param iface  the stat interface (not used)
 * @param rider  the rider
 * @return @p dst
 */
extern "C" tBEStatDefault* cBEStatInterface_getRiderStatDefault(tBEStatDefault* dst, int iface, int rider)
{
    int charId = ((int)cBELibrary_getCharacterID(rider));
    *dst = cBELibrary_statDefault_00148328[charId];
    return dst;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setSpeed__16cBEStatInterfaceii);
#ifdef SKIP_ASM
// Same layout as the unit's sPlayerStatRowView_00148410 (defined later in the unit).
struct sPlayerStat7View_001483A0 {
    signed char v[7];
};
struct sPlayerStatRowView_001483A0 {
    sPlayerStat7View_001483A0 e[10];
};
extern sPlayerStatRowView_001483A0 cBEStatInterface_currentStat_view001483A0[] __asm__("cBEStatInterface_currentStat");

/**
 * Sets a rider's speed stat: byte 0 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 0 is On Tour's tBEStatDB::cSpeed. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setSpeed(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view001483A0[profile].e[charId].v[0] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getSpeed__C16cBEStatInterfacei);
#ifdef SKIP_ASM
struct sPlayerStat7View_00148410 {
    signed char v[7];
};
struct sPlayerStatRowView_00148410 {
    sPlayerStat7View_00148410 e[10];
};
extern sPlayerStatRowView_00148410 cBEStatInterface_currentStat_view[] __asm__("cBEStatInterface_currentStat");

/**
 * Returns a rider's speed stat: byte 0 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 0 is On Tour's tBEStatDB::cSpeed.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getSpeed(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[0];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setAccel__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's acceleration stat: byte 1 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 1 is On Tour's tBEStatDB::cAccel. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setAccel(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profile].e[charId].v[1] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getAccel__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's acceleration stat: byte 1 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 1 is On Tour's tBEStatDB::cAccel.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getAccel(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[1];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setTrick__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's trick stat: byte 2 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 2 is On Tour's tBEStatDB::cTrick. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setTrick(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profile].e[charId].v[2] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getTrick__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's trick stat: byte 2 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 2 is On Tour's tBEStatDB::cTrick.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getTrick(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[2];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setEdging__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's edging stat: byte 3 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 3 is On Tour's tBEStatDB::cEdging. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setEdging(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profile].e[charId].v[3] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getEdging__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's edging stat: byte 3 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 3 is On Tour's tBEStatDB::cEdging.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getEdging(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[3];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setSpin__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's spin stat: byte 4 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 4 is On Tour's tBEStatDB::cSpin. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setSpin(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profile].e[charId].v[4] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getSpin__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's spin stat: byte 4 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 4 is On Tour's tBEStatDB::cSpin.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getSpin(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[4];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setToughness__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's toughness stat: byte 5 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 5 is On Tour's tBEStatDB::cToughness. cBEStatInterface::setStatLevel stores level x 5 here.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the stat value
 */
void cBEStatInterface::setToughness(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profile].e[charId].v[5] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getToughness__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's toughness stat: byte 5 of its 7-byte record in cBEStatInterface_currentStat.
 *
 * The record is [cBELibrary_getProfileIndex(@p rider)][cBELibrary_getCharacterID(@p rider)] (10 characters per
 * profile); byte 5 is On Tour's tBEStatDB::cToughness.
 *
 * @param rider  the rider (On Tour iRider)
 * @return the stat value
 */
signed char cBEStatInterface::getToughness(int rider) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charId = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profile].e[charId].v[5];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setStability__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets a rider's stability stat (the seventh entry of its character's stat record) in the current-stat table.
 *
 * Looks up the rider's profile with cBELibrary_getProfileIndex() and character with cBELibrary_getCharacterID(), then
 * stores @p value as a byte in cBEStatInterface_currentStat[profile][character][6] (On Tour tBEStatDB.cStability).
 * cBEStatInterface::setStatLevel() calls it with level * 5.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  new stat value (On Tour var)
 */
void cBEStatInterface::setStability(int rider, int value)
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    int charID = ((int)cBELibrary_getCharacterID(rider));
    cBEStatInterface_currentStat_view[profileIndex].e[charID].v[6] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getStability__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's stability stat (the seventh entry of its character's stat record) from the current-stat table.
 *
 * Reads cBEStatInterface_currentStat[profile][character][6] (On Tour tBEStatDB.cStability), with the profile from
 * cBELibrary_getProfileIndex() and the character from cBELibrary_getCharacterID().
 *
 * @param rider  race rider slot (On Tour iRider)
 * @return the stability stat (5 per level)
 */
signed char cBEStatInterface::getStability(int rider) const
{
    int profileIndex = cBELibrary_getProfileIndex(rider);
    int charID = ((int)cBELibrary_getCharacterID(rider));
    return cBEStatInterface_currentStat_view[profileIndex].e[charID].v[6];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getStatLevel__C16cBEStatInterfacei);
#ifdef SKIP_ASM
/**
 * Returns a rider's overall stat level: the average of its seven stat levels, at least 1.
 *
 * Reads the speed, acceleration, trick, edging, spin, toughness and stability stats (cBEStatInterface::getSpeed, cBEStatInterface::getAccel,
 * cBEStatInterface::getTrick, cBEStatInterface::getEdging, cBEStatInterface::getSpin, cBEStatInterface::getToughness, cBEStatInterface::getStability), divides each by 5 (5 stat points per
 * level), sums the seven levels and divides by 7, rounding down. The inverse of cBEStatInterface::setStatLevel(), which
 * stores level * 5 in each stat. The front end shows it as the rider's level (ovstatelodge, festateloadhint).
 *
 * @param rider  race rider slot (On Tour iRider)
 * @return the average level, or 1 when it would be 0 or less
 */
int cBEStatInterface::getStatLevel(int rider) const
{
    int statValue;
    statValue = getAccel(rider);
    int sum = statValue / 5;
    statValue = getEdging(rider);
    sum += statValue / 5;
    statValue = getSpeed(rider);
    sum += statValue / 5;
    statValue = getSpin(rider);
    sum += statValue / 5;
    statValue = getToughness(rider);
    sum += statValue / 5;
    statValue = getStability(rider);
    sum += statValue / 5;
    statValue = getTrick(rider);
    sum += statValue / 5;
    int average = sum / 7;
    if (average > 0)
        return average;
    return 1;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintstat", setStatLevel__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Sets every attribute of a rider to the same stat level.
 *
 * Each of cBEStatInterface::setAccel, cBEStatInterface::setEdging, cBEStatInterface::setSpeed, cBEStatInterface::setSpin, cBEStatInterface::setToughness, cBEStatInterface::setStability and cBEStatInterface::setTrick
 * (On Tour setAccel, setEdging, setSpeed, setSpin, setToughness, setStability, setTrick) gets @p value * 5. The release
 * build drops On Tour's range and read-back asserts.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the level (On Tour iLevel), 1 to the number of levels
 */
void cBEStatInterface::setStatLevel(int rider, int value)
{
    int statPoints = value * 5;
    setAccel(rider, statPoints);
    setEdging(rider, statPoints);
    setSpeed(rider, statPoints);
    setSpin(rider, statPoints);
    setToughness(rider, statPoints);
    setStability(rider, statPoints);
    setTrick(rider, statPoints);
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanSpeed__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
// Same layout as the unit's sPlayerStatRow (defined at cBEStatInterface::getHumanSpeed, later in the unit).
struct sPlayerStat7View_00148B50 {
    signed char v[7];
};
struct sPlayerStatRowView_00148B50 {
    sPlayerStat7View_00148B50 e[10];
};
extern sPlayerStatRowView_00148B50 cBEStatInterface_currentStat_view00148B50[] __asm__("cBEStatInterface_currentStat");

/**
 * Stores a profile's speed stat for one character (byte 0 of the character's stat record) in the current-stat table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][0] (On Tour tBEStatDB.cSpeed). Unlike the rider-slot setters, it takes
 * the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanSpeed(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat_view00148B50[humanIndex].e[charType].v[0] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanSpeed__16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStat7 {
    signed char v[7];
};
struct sPlayerStatRow {
    sPlayerStat7 e[10]; // 0x46 bytes
};

/**
 * Returns a profile's speed stat for one character (byte 0 of the character's stat record) from the current-stat table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][0] (On Tour tBEStatDB.cSpeed).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the speed stat (5 per level)
 */
signed char cBEStatInterface::getHumanSpeed(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[0];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanAccel__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's acceleration stat for one character (byte 1 of the character's stat record) in the current-stat
 * table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][1] (On Tour tBEStatDB.cAccel). Unlike the rider-slot setters, it takes
 * the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanAccel(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[1] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanAccel__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's acceleration stat for one character (byte 1 of the character's stat record) from the current-stat
 * table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][1] (On Tour tBEStatDB.cAccel).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the acceleration stat (5 per level)
 */
signed char cBEStatInterface::getHumanAccel(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[1];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanTrick__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's trick stat for one character (byte 2 of the character's stat record) in the current-stat table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][2] (On Tour tBEStatDB.cTrick). Unlike the rider-slot setters, it takes
 * the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanTrick(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[2] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanTrick__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's trick stat for one character (byte 2 of the character's stat record) from the current-stat table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][2] (On Tour tBEStatDB.cTrick).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the trick stat (5 per level)
 */
signed char cBEStatInterface::getHumanTrick(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[2];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanEdging__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's edging stat for one character (byte 3 of the character's stat record) in the current-stat table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][3] (On Tour tBEStatDB.cEdging). Unlike the rider-slot setters, it takes
 * the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanEdging(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[3] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanEdging__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's edging stat for one character (byte 3 of the character's stat record) from the current-stat
 * table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][3] (On Tour tBEStatDB.cEdging).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the edging stat (5 per level)
 */
signed char cBEStatInterface::getHumanEdging(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[3];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanSpin__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's spin stat for one character (byte 4 of the character's stat record) in the current-stat table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][4] (On Tour tBEStatDB.cSpin). Unlike the rider-slot setters, it takes the
 * profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanSpin(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[4] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanSpin__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's spin stat for one character (byte 4 of the character's stat record) from the current-stat table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][4] (On Tour tBEStatDB.cSpin).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the spin stat (5 per level)
 */
signed char cBEStatInterface::getHumanSpin(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[4];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanToughness__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's toughness stat for one character (byte 5 of the character's stat record) in the current-stat
 * table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][5] (On Tour tBEStatDB.cToughness). Unlike the rider-slot setters, it
 * takes the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanToughness(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[5] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanToughness__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's toughness stat for one character (byte 5 of the character's stat record) from the current-stat
 * table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][5] (On Tour tBEStatDB.cToughness).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the toughness stat (5 per level)
 */
signed char cBEStatInterface::getHumanToughness(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[5];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", setHumanStability__16cBEStatInterfaceiii);
#ifdef SKIP_ASM
/**
 * Stores a profile's stability stat for one character (byte 6 of the character's stat record) in the current-stat
 * table.
 *
 * Writes @p value to cBEStatInterface_currentStat[@p humanIndex][@p charType][6] (On Tour tBEStatDB.cStability). Unlike the rider-slot setters, it
 * takes the profile and the character directly.
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param value  new stat value (On Tour var)
 * @param charType  character ID (On Tour charType)
 */
void cBEStatInterface::setHumanStability(int humanIndex, int value, int charType)
{
    cBEStatInterface_currentStat[humanIndex].e[charType].v[6] = value;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getHumanStability__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a profile's stability stat for one character (byte 6 of the character's stat record) from the current-stat
 * table.
 *
 * Reads cBEStatInterface_currentStat[@p humanIndex][@p charType][6] (On Tour tBEStatDB.cStability).
 *
 * @param humanIndex  profile index (On Tour iHuman)
 * @param charType  character ID (On Tour charType)
 * @return the stability stat (5 per level)
 */
signed char cBEStatInterface::getHumanStability(int humanIndex, int charType)
{
    return cBEStatInterface_currentStat[humanIndex].e[charType].v[6];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintstat", getBrakingAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
extern tBEStatDefault cBELibrary_statDefault[];

/**
 * Returns a rider's braking attribute as a fraction of the character's maximum edging level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's edging stat for the character (cBEStatInterface_currentStat[profile][character][3], On Tour cEdging) divided by 5; the result
 * is that level over the character's cMaxEdging (byte 0xB of its cBELibrary_statDefault default-stat record). cBEStatInterface::getBrakingAttrib and
 * cBEStatInterface::getEdgingAttrib have identical bodies.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's edging maximum
 */
float cBEStatInterface::getBrakingAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = ((int)cBELibrary_getCharacterID(rider));
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat[profile].e[charID].v[3] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault[charID].cMaxEdging;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("be/beintstat", getEdgingAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a rider's edging attribute as a fraction of the character's maximum edging level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's edging stat for the character (cBEStatInterface_currentStat[profile][character][3], On Tour cEdging) divided by 5; the result
 * is that level over the character's cMaxEdging (byte 0xB of its cBELibrary_statDefault default-stat record). cBEStatInterface::getBrakingAttrib and
 * cBEStatInterface::getEdgingAttrib have identical bodies.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's edging maximum
 */
float cBEStatInterface::getEdgingAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = ((int)cBELibrary_getCharacterID(rider));
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat[profile].e[charID].v[3] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault[charID].cMaxEdging;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getCollisionAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_getCollisionAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
extern sPlayerStatRow_getCollisionAttrib cBEStatInterface_currentStat_getCollisionAttrib[] __asm__("cBEStatInterface_currentStat");
extern tBEStatDefault cBELibrary_statDefault_getCollisionAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns a rider's collision attribute as a fraction of the character's maximum.
 *
 * Mission riders get 0.5. The level is @p value when positive, else the profile's stat level for the
 * character
 * divided by 5.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's collision maximum
 */
float cBEStatInterface::getCollisionAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat_getCollisionAttrib[profile].e[charID][5] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault_getCollisionAttrib[charID].cMaxToughness;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getStrikingAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getStrikingAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
extern sPlayerStatRow_cBEStatInterface_getStrikingAttrib cBEStatInterface_currentStat_cBEStatInterface_getStrikingAttrib[] __asm__("cBEStatInterface_currentStat");
extern tBEStatDefault cBELibrary_statDefault_cBEStatInterface_getStrikingAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns how hard a rider hits, as a fraction of the character's best.
 *
 * A mission man (cBENewPlayerInterface_isMissionMan) gets 0.5. Otherwise the level is @p value when positive, else
 * attribute 5 of the rider's profile/character stats (cBEStatInterface_currentStat) / 5, divided by the character's entry 0xD in
 * cBELibrary_statDefault.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  a level that overrides the rider's own when positive (On Tour overrideAttribLevel)
 * @return the striking attribute, usually 0 to 1
 */
float cBEStatInterface::getStrikingAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int character = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int level;
    if (value > 0)
        level = value;
    else
        level = cBEStatInterface_currentStat_cBEStatInterface_getStrikingAttrib[profile].e[character][5] / 5;
    return (float)level / (float)cBELibrary_statDefault_cBEStatInterface_getStrikingAttrib[character].cMaxToughness;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getLandingAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getLandingAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
struct sCharStat_cBEStatInterface_getLandingAttrib
{
    signed char v[15];
};
extern sPlayerStatRow_cBEStatInterface_getLandingAttrib cBEStatInterface_currentStat_cBEStatInterface_getLandingAttrib[] __asm__("cBEStatInterface_currentStat");
extern sCharStat_cBEStatInterface_getLandingAttrib cBELibrary_statDefault_cBEStatInterface_getLandingAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns how well a rider lands, as a fraction of the character's best.
 *
 * A mission man gets 0.5. Otherwise the level is @p value when positive, else attribute 6 of the rider's
 * profile/character stats (cBEStatInterface_currentStat) / 5, divided by the character's entry 0xE in cBELibrary_statDefault.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  a level that overrides the rider's own when positive (On Tour overrideAttribLevel)
 * @return the landing attribute, usually 0 to 1
 */
float cBEStatInterface::getLandingAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int character = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int level;
    if (value > 0)
        level = value;
    else
        level = cBEStatInterface_currentStat_cBEStatInterface_getLandingAttrib[profile].e[character][6] / 5;
    return (float)level / (float)cBELibrary_statDefault_cBEStatInterface_getLandingAttrib[character].v[0xE];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getBalanceAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getBalanceAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
struct sCharStat_cBEStatInterface_getBalanceAttrib
{
    signed char v[15];
};
extern sPlayerStatRow_cBEStatInterface_getBalanceAttrib cBEStatInterface_currentStat_cBEStatInterface_getBalanceAttrib[] __asm__("cBEStatInterface_currentStat");
extern sCharStat_cBEStatInterface_getBalanceAttrib cBELibrary_statDefault_cBEStatInterface_getBalanceAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns a rider's balance attribute as a fraction of the character's maximum stability level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's stability stat for the character (cBEStatInterface_currentStat[profile][character][6]) divided by 5; the result is that level
 * over the character's cMaxStability (byte 0xE of its cBELibrary_statDefault default-stat record). cBEStatInterface::getBalanceAttrib and cBEStatInterface::getRecoveryAttrib
 * have identical bodies.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's stability maximum
 */
float cBEStatInterface::getBalanceAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat_cBEStatInterface_getBalanceAttrib[profile].e[charID][6] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault_cBEStatInterface_getBalanceAttrib[charID].v[0xE];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getRecoveryAttrib__16cBEStatInterfaceii);
#ifdef SKIP_ASM
/**
 * Returns a rider's recovery attribute as a fraction of the character's maximum stability level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's stability stat for the character (cBEStatInterface_currentStat[profile][character][6]) divided by 5; the result is that level
 * over the character's cMaxStability (byte 0xE of its cBELibrary_statDefault default-stat record). cBEStatInterface::getBalanceAttrib and cBEStatInterface::getRecoveryAttrib
 * have identical bodies.
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's stability maximum
 */
float cBEStatInterface::getRecoveryAttrib(int rider, int value)
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat_cBEStatInterface_getStrikingAttrib[profile].e[charID][6] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault_cBEStatInterface_getStrikingAttrib[charID].cMaxStability;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getAccelerationAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getAccelerationAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
struct sCharStat_cBEStatInterface_getAccelerationAttrib
{
    signed char v[15];
};
extern sPlayerStatRow_cBEStatInterface_getAccelerationAttrib cBEStatInterface_currentStat_cBEStatInterface_getAccelerationAttrib[] __asm__("cBEStatInterface_currentStat");
extern sCharStat_cBEStatInterface_getAccelerationAttrib cBELibrary_statDefault_cBEStatInterface_getAccelerationAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns a rider's acceleration attribute as a fraction of the character's maximum acceleration level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's acceleration stat for the character (cBEStatInterface_currentStat[profile][character][1]) divided by 5; the result is that
 * level over the character's cMaxAccel (byte 0x9 of its cBELibrary_statDefault default-stat record).
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's acceleration maximum
 */
float cBEStatInterface::getAccelerationAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat_cBEStatInterface_getAccelerationAttrib[profile].e[charID][1] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault_cBEStatInterface_getAccelerationAttrib[charID].v[0x9];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getSpeedAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getSpeedAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
struct sCharStat_cBEStatInterface_getSpeedAttrib
{
    signed char v[15];
};
extern sPlayerStatRow_cBEStatInterface_getSpeedAttrib cBEStatInterface_currentStat_cBEStatInterface_getSpeedAttrib[] __asm__("cBEStatInterface_currentStat");
extern sCharStat_cBEStatInterface_getSpeedAttrib cBELibrary_statDefault_cBEStatInterface_getSpeedAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns a rider's speed attribute as a fraction of the character's maximum speed level.
 *
 * Mission riders (cBENewPlayerInterface_isMissionMan()) get 0.5. The level is @p value when positive, else the
 * profile's speed stat for the character (cBEStatInterface_currentStat[profile][character][0]) divided by 5; the result is that level
 * over the character's cMaxSpeed (byte 0x8 of its cBELibrary_statDefault default-stat record).
 *
 * @param rider  race rider slot (On Tour iRider)
 * @param value  attribute level to use instead of the stored one, when positive (On Tour overrideAttribLevel)
 * @return the attribute level divided by the character's speed maximum
 */
float cBEStatInterface::getSpeedAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int charID = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int attribLevel;
    if (value > 0)
        attribLevel = value;
    else
        attribLevel = cBEStatInterface_currentStat_cBEStatInterface_getSpeedAttrib[profile].e[charID][0] / 5;
    return (float)attribLevel / (float)cBELibrary_statDefault_cBEStatInterface_getSpeedAttrib[charID].v[0x8];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getSpinAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getSpinAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
struct sCharStat_cBEStatInterface_getSpinAttrib
{
    signed char v[15];
};
extern sPlayerStatRow_cBEStatInterface_getSpinAttrib cBEStatInterface_currentStat_cBEStatInterface_getSpinAttrib[] __asm__("cBEStatInterface_currentStat");
extern sCharStat_cBEStatInterface_getSpinAttrib cBELibrary_statDefault_cBEStatInterface_getSpinAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns how fast a rider spins, as a fraction of the character's best.
 *
 * A mission man gets 0.5. Otherwise the level is @p value when positive, else attribute 4 of the rider's
 * profile/character stats (cBEStatInterface_currentStat) / 5, divided by the character's entry 0xC in cBELibrary_statDefault.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  a level that overrides the rider's own when positive (On Tour overrideAttribLevel)
 * @return the spin attribute, usually 0 to 1
 */
float cBEStatInterface::getSpinAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int character = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int level;
    if (value > 0)
        level = value;
    else
        level = cBEStatInterface_currentStat_cBEStatInterface_getSpinAttrib[profile].e[character][4] / 5;
    return (float)level / (float)cBELibrary_statDefault_cBEStatInterface_getSpinAttrib[character].v[0xC];
}
#endif

//100%
INCLUDE_ASM("be/beintstat", getTrickAttrib__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
struct sPlayerStatRow_cBEStatInterface_getTrickAttrib
{
    signed char e[10][7]; // 0x46 bytes
};
extern sPlayerStatRow_cBEStatInterface_getTrickAttrib cBEStatInterface_currentStat_cBEStatInterface_getTrickAttrib[] __asm__("cBEStatInterface_currentStat");
extern tBEStatDefault cBELibrary_statDefault_cBEStatInterface_getTrickAttrib[] __asm__("cBELibrary_statDefault");

/**
 * Returns a rider's trick skill, as a fraction of the character's best.
 *
 * A mission man gets 0.5. Otherwise the level is @p value when positive, else attribute 2 of the rider's
 * profile/character stats (cBEStatInterface_currentStat) / 5, divided by the character's entry 0xA in cBELibrary_statDefault.
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  a level that overrides the rider's own when positive (On Tour overrideAttribLevel)
 * @return the trick attribute, usually 0 to 1
 */
float cBEStatInterface::getTrickAttrib(int rider, int value) const
{
    int profile = cBELibrary_getProfileIndex(rider);
    int character = cBELibrary_getCharacterID(rider);
    if (cBENewPlayerInterface_isMissionMan(rider))
        return 0.5f;
    int level;
    if (value > 0)
        level = value;
    else
        level = cBEStatInterface_currentStat_cBEStatInterface_getTrickAttrib[profile].e[character][2] / 5;
    return (float)level / (float)cBELibrary_statDefault_cBEStatInterface_getTrickAttrib[character].cMaxTrick;
}
#endif

//100%
INCLUDE_ASM("be/beintstat", shouldCelebrateTrick__C16cBEStatInterfaceii);
#ifdef SKIP_ASM
// Local threshold table; the original was likely an `int t[11] = {...};` whose
// compiler-generated initializer splat names D_0045A2B0.
struct sLevelTable_00149778
{
    int v[11];
};
extern const sLevelTable_00149778 D_0045A2B0;

/**
 * Decides whether a trick scored enough, for this rider's level, to deserve a celebration.
 *
 * Mission men never celebrate. The threshold is D_0045A2B0[clamp(cBEStatInterface::getStatLevel level - 1, 0, 10)] (On Tour getStatLevel
 * and bracket).
 *
 * @param rider  the rider (On Tour iRider)
 * @param value  the trick's points (On Tour iPoints)
 * @return true when the points reach the threshold
 */
bool cBEStatInterface::shouldCelebrateTrick(int rider, int value) const
{
    if (cBENewPlayerInterface_isMissionMan(rider))
        return false;
    sLevelTable_00149778 pointThresholds = D_0045A2B0;
    int n = getStatLevel(rider) - 1;
    int lvl;
    int hi = 10;
    if (n >= 0)
    {
        lvl = n;
        if (lvl > hi)
            lvl = hi;
    }
    else
        lvl = 0;
    return value >= pointThresholds.v[lvl];
}
#endif
