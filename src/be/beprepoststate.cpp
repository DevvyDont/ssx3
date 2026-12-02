#include "common.h"
#include "be/beprofilelib.h"
#include "be/bestate.h"
#include "be/beintbolt.h"
#include "be/beintsavefile.h"
#include "be/beintaggression.h"
#include "be/beintnewrace.h"
#include "be/beintcharacter.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintecon.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "be/beintreward.h"

// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align).
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");


extern const char str_BEPreRace[];
extern cBEPostRaceState* cBEPostRaceState_instance;

//99.86%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_getState__FPv);
#ifdef SKIP_ASM
/**
 * Returns the cBEPostRaceState singleton, creating it on first use.
 *
 * The first call allocates it (8 bytes, tagged "BEPreRace": the post-race state reuses the pre-race tag) with @p nextState as its next state and keeps it in
 * cBEPostRaceState_instance. cBE_getBE() passes the state's own index (2).
 *
 * @param nextState  the state that cBEState::gotoNextState() moves to from this one
 * @return the cBEPostRaceState object
 */
cBEState* cBEPostRaceState::getState(int nextState)
{
    if (cBEPostRaceState_instance == 0) {
        cBEPostRaceState_instance = new (str_BEPreRace, 0, 0) cBEPostRaceState(nextState);
    }
    return cBEPostRaceState_instance;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_getInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void* cBENewRaceInterface_getThis();
void* cBENewPlayerInterface_getThis() __asm__("cBENewPlayerInterface_getThis__Fv");
extern "C" void* cBECharacterInterface_getThis();
extern "C" void* cBEStatInterface_getThis();
void* cBEOptionInterface_getThis();
void* cBESaveInterface_getThis();
void* cBENetworkInterface_getThis();
void* cBEScoreInterface_getThis() __asm__("cBEScoreInterface_getThis__Fv");
extern "C" void* cBEBoltInterface_getThis();
void* cBEBAGTInterface_getThis() __asm__("cBEBAGTInterface_getThis__Fv");
void* cBEEconInterface_getThis();
void* cBEMissionInterface_getThis() __asm__("cBEMissionInterface_getThis__Fv");
void* cBEAggressionInterface_getThis();
void* cBERewardInterface_getThis();
/**
 * Returns the back-end interface singleton for an interface kind while in the post-race state.
 *
 * Kinds: 0 new race, 1 new player, 2 character, 3 stat, 4 option, 5 save, 6 BAGT, 7 network, 8 score, 9
 * cBEBoltInterface_getThis's singleton (cBEBoltInterface_instance), 10 mission, 11 econ, 12 aggression, 13 reward. Retail's 9..13 are one off
 * from On Tour's eBE_Interface (kInt_Mission = 9 .. kInt_Reward = 12).
 *
 * @param kind  the interface kind (eBE_Interface; On Tour interfaceType)
 * @return the interface's getThis() singleton, or 0 for an unknown kind
 */
// Returns the backend interface singleton for the given kind.
void* cBEPostRaceState::getInterface(int kind)
{
    switch (kind) {
    case kInt_Newrace:
        return cBENewRaceInterface_getThis();
    case kInt_Newplayer:
        return cBENewPlayerInterface_getThis();
    case kInt_Character:
        return cBECharacterInterface_getThis();
    case kInt_Stat:
        return cBEStatInterface_getThis();
    case kInt_Option:
        return cBEOptionInterface_getThis();
    case kInt_Save:
        return cBESaveInterface_getThis();
    case kInt_Network:
        return cBENetworkInterface_getThis();
    case kInt_Score:
        return cBEScoreInterface_getThis();
    case kInt_Bolt:
        return cBEBoltInterface_getThis();
    case kInt_BAGT:
        return cBEBAGTInterface_getThis();
    case kInt_Economy:
        return cBEEconInterface_getThis();
    case kInt_Mission:
        return cBEMissionInterface_getThis();
    case kInt_Aggression:
        return cBEAggressionInterface_getThis();
    case kInt_Reward:
        return cBERewardInterface_getThis();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_onExit);
#ifdef SKIP_ASM
/**
 * Leaves the post-race back-end state: marks its interfaces inactive.
 *
 * Clears the active flag of the new player, character, stat, option, save, network, cBEBoltInterface_instance (cBEBoltInterface_getThis's
 * singleton), BAGT, econ, aggression and reward interfaces; new race, score and mission are not touched.
 */
void cBEPostRaceState::onExit()
{
    cBENewPlayerInterface_instance->bIsActive = 0;
    cBECharacterInterface_instance->bIsActive = 0;
    cBEStatInterface_instance->bIsActive = 0;
    cBEOptionInterface_instance->bIsActive = 0;
    cBESaveInterface_instance->bIsActive = 0;
    cBENetworkInterface_instance->bIsActive = 0;
    cBEBoltInterface_instance->bIsActive = 0;
    cBEBAGTInterface_instance->bIsActive = 0;
    cBEEconInterface_instance->bIsActive = 0;
    cBEAggressionInterface_instance->bIsActive = 0;
    (cBERewardInterface_instance)->bIsActive = 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_onEnter);
#ifdef SKIP_ASM
/**
 * Enters the post-race back-end state: marks its interfaces active.
 *
 * Sets the active flag of the new player, character, stat, option, save, network, cBEBoltInterface_instance (cBEBoltInterface_getThis's
 * singleton), BAGT, econ, aggression and reward interfaces (the same set cBEPostRaceState_onExit clears).
 */
void cBEPostRaceState::onEnter()
{
    cBENewPlayerInterface_instance->bIsActive = 1;
    cBECharacterInterface_instance->bIsActive = 1;
    cBEStatInterface_instance->bIsActive = 1;
    cBEOptionInterface_instance->bIsActive = 1;
    cBESaveInterface_instance->bIsActive = 1;
    cBENetworkInterface_instance->bIsActive = 1;
    cBEBoltInterface_instance->bIsActive = 1;
    cBEBAGTInterface_instance->bIsActive = 1;
    cBEEconInterface_instance->bIsActive = 1;
    cBEAggressionInterface_instance->bIsActive = 1;
    (cBERewardInterface_instance)->bIsActive = 1;
}
#endif

extern cBEPreRaceState* cBEPreRaceState_instance;

//99.86%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_getState__FPv);
#ifdef SKIP_ASM
/**
 * Returns the cBEPreRaceState singleton, creating it on first use.
 *
 * The first call allocates it (8 bytes, tagged "BEPreRace") with @p nextState as its next state and keeps it in
 * cBEPreRaceState_instance. cBE_getBE() passes the state's own index (0).
 *
 * @param nextState  the state that cBEState::gotoNextState() moves to from this one
 * @return the cBEPreRaceState object
 */
cBEState* cBEPreRaceState::getState(int nextState)
{
    if (cBEPreRaceState_instance == 0) {
        cBEPreRaceState_instance = new (str_BEPreRace, 0, 0) cBEPreRaceState(nextState);
    }
    return cBEPreRaceState_instance;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_getInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void* cBENewRaceInterface_getThis();
void* cBENewPlayerInterface_getThis() __asm__("cBENewPlayerInterface_getThis__Fv");
extern "C" void* cBECharacterInterface_getThis();
extern "C" void* cBEStatInterface_getThis();
void* cBEOptionInterface_getThis();
void* cBESaveInterface_getThis();
void* cBENetworkInterface_getThis();
void* cBEScoreInterface_getThis() __asm__("cBEScoreInterface_getThis__Fv");
extern "C" void* cBEBoltInterface_getThis();
void* cBEBAGTInterface_getThis() __asm__("cBEBAGTInterface_getThis__Fv");
void* cBEEconInterface_getThis();
void* cBEMissionInterface_getThis() __asm__("cBEMissionInterface_getThis__Fv");
void* cBEAggressionInterface_getThis();
void* cBERewardInterface_getThis();
/**
 * Returns the back-end interface singleton for an interface kind while in the pre-race state.
 *
 * Same table as cBEPostRaceState_getInterface: 0 new race, 1 new player, 2 character, 3 stat, 4 option, 5 save, 6
 * BAGT, 7 network, 8 score, 9 cBEBoltInterface_getThis's singleton, 10 mission, 11 econ, 12 aggression, 13 reward.
 *
 * @param kind  the interface kind (eBE_Interface; On Tour interfaceType)
 * @return the interface's getThis() singleton, or 0 for an unknown kind
 */
// Returns the backend interface singleton for the given kind.
void* cBEPreRaceState::getInterface(int kind)
{
    switch (kind) {
    case kInt_Newrace:
        return cBENewRaceInterface_getThis();
    case kInt_Newplayer:
        return cBENewPlayerInterface_getThis();
    case kInt_Character:
        return cBECharacterInterface_getThis();
    case kInt_Stat:
        return cBEStatInterface_getThis();
    case kInt_Option:
        return cBEOptionInterface_getThis();
    case kInt_Save:
        return cBESaveInterface_getThis();
    case kInt_Network:
        return cBENetworkInterface_getThis();
    case kInt_Score:
        return cBEScoreInterface_getThis();
    case kInt_Bolt:
        return cBEBoltInterface_getThis();
    case kInt_BAGT:
        return cBEBAGTInterface_getThis();
    case kInt_Economy:
        return cBEEconInterface_getThis();
    case kInt_Mission:
        return cBEMissionInterface_getThis();
    case kInt_Aggression:
        return cBEAggressionInterface_getThis();
    case kInt_Reward:
        return cBERewardInterface_getThis();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_onExit);
#ifdef SKIP_ASM
/**
 * Leaves the pre-race back-end state: marks its interfaces inactive.
 *
 * Clears the active flag of the new race, new player, character, stat, option, save, network, cBEBoltInterface_instance
 * (cBEBoltInterface_getThis's singleton), BAGT, econ, aggression and reward interfaces; score and mission are not touched.
 */
void cBEPreRaceState::onExit()
{
    cBENewRaceInterface_instance->bIsActive = 0;
    cBENewPlayerInterface_instance->bIsActive = 0;
    cBECharacterInterface_instance->bIsActive = 0;
    cBEStatInterface_instance->bIsActive = 0;
    cBEOptionInterface_instance->bIsActive = 0;
    cBESaveInterface_instance->bIsActive = 0;
    cBENetworkInterface_instance->bIsActive = 0;
    cBEBoltInterface_instance->bIsActive = 0;
    cBEBAGTInterface_instance->bIsActive = 0;
    cBEEconInterface_instance->bIsActive = 0;
    cBEAggressionInterface_instance->bIsActive = 0;
    (cBERewardInterface_instance)->bIsActive = 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_onEnter);
#ifdef SKIP_ASM
/**
 * Enters the pre-race back-end state: marks its interfaces active.
 *
 * Sets the active flag of the new race, new player, character, stat, option, save, network, cBEBoltInterface_instance
 * (cBEBoltInterface_getThis's singleton), BAGT, econ, aggression and reward interfaces (the set cBEPreRaceState_onExit
 * clears).
 */
void cBEPreRaceState::onEnter()
{
    cBENewRaceInterface_instance->bIsActive = 1;
    cBENewPlayerInterface_instance->bIsActive = 1;
    cBECharacterInterface_instance->bIsActive = 1;
    cBEStatInterface_instance->bIsActive = 1;
    cBEOptionInterface_instance->bIsActive = 1;
    cBESaveInterface_instance->bIsActive = 1;
    cBENetworkInterface_instance->bIsActive = 1;
    cBEBoltInterface_instance->bIsActive = 1;
    cBEBAGTInterface_instance->bIsActive = 1;
    cBEEconInterface_instance->bIsActive = 1;
    cBEAggressionInterface_instance->bIsActive = 1;
    (cBERewardInterface_instance)->bIsActive = 1;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEProfileLib_init);
#ifdef SKIP_ASM
extern "C" void cBECharProfileDB_init(void* p, int i, int arg);

/**
 * Resets all ten character profiles of a player profile.
 *
 * Calls cBECharProfileDB_init (cBECharProfileDB::init) for characters 0-9 with the character index and @p reload.
 *
 * @param reload  nonzero to reload each character's item data first
 */
void cBEProfileLib::init(int reload)
{
    int i;
    for (i = 0; i < 10; i++) {
        cBECharProfileDB_init(&charProfile[i], i, reload);
    }
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEProfileLib_resetAllRelations);
#ifdef SKIP_ASM

/**
 * Runs cBECharProfileDB_resetRelations on each of a profile's ten character records (0xF88 bytes apart), passing the character index.
 *
 * cBECharProfileDB_resetRelations is the part of cBECharProfileDB_init that sets a character kind's defaults. The network interface calls
 * this when it resets a player's profile.
 */
void cBEProfileLib::resetAllRelations()
{
    int i;
    for (i = 0; i < 10; i++) {
        charProfile[i].resetRelations(i);
    }
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEProfileLib_copy);
#ifdef SKIP_ASM
extern "C" void MEM_copy(void* dst, void* src, int n);
extern int kBolt_Num;

struct sEnt_156858
{
    short id;
    unsigned short flags;
};

struct sProfile_156858
{
    char pad[0x288];
    short* index;       // 0x288
};

/**
 * Copies a profile's ten character records over another profile's, keeping the destination's bolt lookup tables.
 *
 * For each character, copies the 0xF88-byte record but puts back the destination's lookup pointer (+0x288), then
 * rebuilds that lookup: all kBolt_Num ids are set to -1, and each of the 525 bolt entries (+0x290) with an id of 0 or
 * more maps its id to its index.
 *
 * @param dst  the destination profile (10 character records)
 * @param src  the source profile (On Tour pSrcProfileLib)
 */
extern "C" void cBEProfileLib_copy(char* dst, char* src)
{
    int i;
    for (i = 0; i < 10; i++) {
        char* charRecord = dst + i * 3976;
        short* index = ((sProfile_156858*)charRecord)->index;
        MEM_copy(charRecord, src + i * 3976, 3976);
        ((sProfile_156858*)charRecord)->index = index;
        int j;
        for (j = 0; j < kBolt_Num; j++)
            index[j] = -1;
        sEnt_156858* boltEntry = (sEnt_156858*)(dst + i * 0xF88 + 0x290);
        int n;
        for (n = 0; n < 525; n++, boltEntry++) {
            short k = boltEntry->id;
            if (k >= 0)
                index[k] = n;
        }
    }
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEProfileLib_backupCharProfile);
#ifdef SKIP_ASM
extern "C" void MEM_copy(void* dst, void* src, int n);
extern signed char cBEProfileLib_backupCharIndex;
extern char cBEProfileLib_BackupCharProfile[];

/**
 * Saves one character record of a profile into the backup buffer cBEProfileLib_BackupCharProfile and remembers its character index in
 * cBEProfileLib_backupCharIndex.
 *
 * @param idx  the character whose record is saved
 */
void cBEProfileLib::backupCharProfile(int idx)
{
    cBEProfileLib_backupCharIndex = idx;
    MEM_copy(cBEProfileLib_BackupCharProfile, &charProfile[idx], 3976);
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEProfileLib_restoreCharProfile);
#ifdef SKIP_ASM
extern "C" void MEM_copy(void* dst, void* src, int n);
extern signed char cBEProfileLib_backupCharIndex;
extern char cBEProfileLib_BackupCharProfile[];

/**
 * Copies the backup buffer cBEProfileLib_BackupCharProfile back into the profile's character record that cBEProfileLib_backupCharProfile saved (index
 * cBEProfileLib_backupCharIndex).
 *
 */
void cBEProfileLib::restoreCharProfile()
{
    MEM_copy(&charProfile[cBEProfileLib_backupCharIndex], cBEProfileLib_BackupCharProfile, 3976);
}
#endif

