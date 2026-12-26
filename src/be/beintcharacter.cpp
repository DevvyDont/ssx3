#include "common.h"
#include "vtable.h"
#include "be/beintplayer.h"
#include "be/beintoption.h"
#include "be/beintcharacter.h"
#include "be/beintnetwork.h"
#include "be/beinterface.h"
#include "be/be.h"
#include "be/belibrary.h"
#include "be/beintnewrace.h"
#include "bx/memnew.h"
#include "fe/ovstate.h"

//100%
INCLUDE_ASM("be/beintcharacter", getThis__21cBECharacterInterface);
#ifdef SKIP_ASM
/**
 * Returns the back end's character interface singleton, creating it on first use.
 *
 * The first call allocates 0x10 bytes tagged "BECharInt", clears bIsActive and stores the vtable.
 *
 * @return the character interface
 */
void* cBECharacterInterface::getThis()
{
    if (cBECharacterInterface_instance == 0) {
#if RETAIL_VTABLES
        cBECharacterInterface* mem = (cBECharacterInterface*)cMemMan_alloc(0x10, "BECharInt", 0, 0);
        mem->bIsActive = 0;
        VPTR_OF(cBEInterface, mem) = cBECharacterInterface_vtbl;
#else
        cBECharacterInterface* mem = new ("BECharInt", 0, 0) cBECharacterInterface;
        mem->bIsActive = 0;
#endif /* RETAIL_VTABLES */
        cBECharacterInterface_instance = (cBECharacterInterface*)(mem);
    }
    return cBECharacterInterface_instance;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getName__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns @p rider's character record (cBELibrary::characterDB + character * 0x88), whose first field is the
 * character's name.
 *
 * @param rider  the rider (cBELibrary_getCharacterID selects the record)
 * @return the name
 */
const char* cBECharacterInterface::getName(int rider)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(rider)].cName;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getShortName__21cBECharacterInterfacei);
#ifdef SKIP_ASM
struct sNetEntry8_0014EE58
{
    char data[8];
};

extern sNetEntry8_0014EE58 D_0043FA38_0014EE58[] __asm__("D_0043FA38");

/**
 * Returns a rider's short character name.
 *
 * A cheat character (cheat index 10 to 29) gets its 8-byte name from the table based at D_0043FA38 (index 10 is
 * "Brodi"); any other rider gets its character's cShortName (cBELibrary::characterDB, 0x88-byte
 * records).
 *
 * @param rider  the rider whose character is used
 * @return the name
 */
const char* cBECharacterInterface::getShortName(int rider)
{
    int characterId = cBELibrary_getCharacterID(rider);
    int index = cBELibrary::getCheatCharacterID(rider);
    if (index >= 10 && index < 30) {
        return D_0043FA38_0014EE58[index].data;
    }
    return cBELibrary::characterDB[characterId].cShortName;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getShortNameByCharacter__21cBECharacterInterfaceii);
#ifdef SKIP_ASM
struct sNetEntry8_0043FA38
{
    char data[8];
};

extern sNetEntry8_0043FA38 D_0043FA38[];

/**
 * Returns a rider name for character @p player: the cheat character's name D_0043FA38[@p index] when @p index is
 * 10-29, else the character's cShortName (+0x20 of its cBELibrary::characterDB record).
 *
 * @param player  the character id
 * @param index  the cheat character id (0 for none)
 * @return the name
 */
const char* cBECharacterInterface::getShortNameByCharacter(int player, int index)
{
    if (index >= 10 && index < 30) {
        return D_0043FA38[index].data;
    }
    return cBELibrary::characterDB[player].cShortName;
}
#endif


//100%
INCLUDE_ASM("be/beintcharacter", getNickName__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the 16-byte text at +0x30 of @p rider's character record: its cBELibrary::characterDB cNickName.
 *
 * @param rider  the rider (cBELibrary_getCharacterID selects the record)
 * @return the text
 */
void* cBECharacterInterface::getNickName(int rider)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(rider)].cNickName;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getWeight__C21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the weight of a rider's character.
 *
 * Looks up the rider's character id with cBELibrary_getCharacterID() and reads that character's iWeight from the
 * character table cBELibrary::characterDB.
 *
 * @param riderIndex  rider whose character is looked up
 * @return the character's weight
 */
int cBECharacterInterface::getWeight(int riderIndex) const
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].iWeight;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getIsGoofyFoot__C21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Tells whether a rider's character rides goofy (right foot forward).
 *
 * Looks up the character of @p riderIndex (cBELibrary_getCharacterID) in the 0x88-byte entries of
 * cBELibrary::characterDB and tests its bIsGoofyFoot.
 *
 * @param riderIndex  the rider (On Tour iRiderID)
 * @return true for a goofy-footed character
 */
bool cBECharacterInterface::getIsGoofyFoot(int riderIndex) const
{
    int charID = cBELibrary_getCharacterID(riderIndex);
    return cBELibrary::characterDB[charID].bIsGoofyFoot != 0;
}
#endif

//100%
INCLUDE_ASM("be/beintcharacter", getScale__C21cBECharacterInterfacei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

struct sCharScaleEntry_EFA8 {
    char pad_0x00[0x48];
    int mScale;         // 0x48, percent
    char pad_0x4C[0x88 - 0x4C];
};
extern sCharScaleEntry_EFA8 cBELibrary_characterDB_EFA8[] __asm__("cBELibrary_characterDB");

/**
 * Returns the size a rider's model is drawn at.
 *
 * A cheat character (cBELibrary::getCheatCharacterID, used for rider 0 only when newRace.cGamePath is set) gets a fixed scale
 * from 0.7 to 2.0 by id (default 0.9); a mission man (cBENewPlayerInterface_isMissionMan) 0.8; otherwise the character
 * entry's +0x48 percentage / 100 from cBELibrary::characterDB.
 *
 * @param riderIndex  the rider (On Tour iRiderID)
 * @return the scale factor, 1.0 = normal size
 */
// Model scale for a rider: fixed values for the cheat characters,
// 0.8 for mission men, otherwise the character table's percentage.
float cBECharacterInterface::getScale(int riderIndex) const
{
    int charID = cBELibrary_getCharacterID(riderIndex);
    int cheat = cBELibrary::getCheatCharacterID(riderIndex);
    cBE::getBE()->getInterface(0);
    if (cheat != 0 && (cBENewRaceInterface_newRace.cGamePath != 0 || riderIndex != 0)) {
        switch (cheat) {
        case 10:
            return 0.98f;
        case 11:
        case 14:
            return 0.85f;
        case 29:
            return 2.0f;
        case 28:
            return 0.7f;
        case 26:
            return 1.5f;
        case 20:
            return 1.2f;
        case 22:
        case 23:
            return 1.3f;
        case 15:
        case 17:
            return 0.75f;
        case 13:
        case 18:
        case 19:
        case 21:
            return 1.0f;
        default:
            return 0.9f;
        }
    }
    if (cBENewPlayerInterface_isMissionMan(riderIndex)) {
        return 0.8f;
    }
    return cBELibrary_characterDB_EFA8[charID].mScale * 0.01f;
}
#endif


//100%
INCLUDE_ASM("be/beintcharacter", func_0014F100);
#ifdef SKIP_ASM
/**
 * Does nothing; nothing in the code or data refers to it.
 *
 * An empty function between cBECharacterInterface::getScale and cBECharacterInterface::getBloodType.
 */
extern "C" void func_0014F100(void) {

}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getBloodType__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the 16-byte text at +0x4C of @p riderIndex's character record (cBELibrary::characterDB, 0x88-byte entries:
 * its cBloodType).
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return the text
 */
void* cBECharacterInterface::getBloodType(int riderIndex)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].cBloodType;
}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getIsFemale__C21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Tells whether @p riderIndex's character is female: bIsFemale (+0x5C) of its cBELibrary::characterDB record.
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return true when the word is nonzero
 */
bool cBECharacterInterface::getIsFemale(int riderIndex) const
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].bIsFemale != 0;
}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getAge__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the age of @p riderIndex's character: iAge (+0x60) of its cBELibrary::characterDB record.
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return the value
 */
int cBECharacterInterface::getAge(int riderIndex)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].iAge;
}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getHeight__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the 16-byte text at +0x64 of @p riderIndex's character record (cBELibrary::characterDB, 0x88-byte entries:
 * its cHeight).
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return the text
 */
void* cBECharacterInterface::getHeight(int riderIndex)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].cHeight;
}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getNationality__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the 16-byte text at +0x74 of @p riderIndex's character record (cBELibrary::characterDB, 0x88-byte entries:
 * its cNationality).
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return the text
 */
void* cBECharacterInterface::getNationality(int riderIndex)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].cNationality;
}
#endif
//100%
INCLUDE_ASM("be/beintcharacter", getVoiceID__21cBECharacterInterfacei);
#ifdef SKIP_ASM
/**
 * Returns the voice id of @p riderIndex's character: iVoiceID (+0x84, the last word) of its cBELibrary::characterDB
 * record.
 *
 * @param riderIndex  the rider (cBELibrary_getCharacterID selects the record)
 * @return the value
 */
int cBECharacterInterface::getVoiceID(int riderIndex)
{
    return cBELibrary::characterDB[cBELibrary_getCharacterID(riderIndex)].iVoiceID;
}
#endif
