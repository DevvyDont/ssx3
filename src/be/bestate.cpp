#include "common.h"
#include "be/bestate.h"
#include "be/beintbolt.h"
#include "be/beintsavefile.h"
#include "be/beintaggression.h"
#include "be/beintscore.h"
#include "be/beintnewrace.h"
#include "be/beintmission.h"
#include "be/beintoption.h"
#include "be/beintecon.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"

// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align).
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");


extern const char str_BERace[];
extern cBERaceState* cBERaceState_instance;

//99.86%
INCLUDE_ASM("be/bestate", cBERaceState_getState__FPv);
#ifdef SKIP_ASM
/**
 * Returns the cBERaceState singleton, creating it on first use.
 *
 * The first call allocates it (8 bytes, tagged "BERace") with @p nextState as its next state and keeps it in
 * cBERaceState_instance. cBE_getBE() passes the state's own index (1).
 *
 * @param nextState  the state that cBEState::gotoNextState() moves to from this one
 * @return the cBERaceState object
 */
cBEState* cBERaceState::getState(int nextState)
{
    if (cBERaceState_instance == 0) {
        cBERaceState_instance = new (str_BERace, 0, 0) cBERaceState(nextState);
    }
    return cBERaceState_instance;
}
#endif

//100%
INCLUDE_ASM("be/bestate", cBERaceState_getInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void* cBENewRaceInterface_getThis();
void* cBENewPlayerInterface_getThis() __asm__("cBENewPlayerInterface_getThis__Fv");
extern "C" void* cBECharacterInterface_getThis();
extern "C" void* cBEStatInterface_getThis();
void* cBEOptionInterface_getThis();
void* cBEBAGTInterface_getThis() __asm__("cBEBAGTInterface_getThis__Fv");
void* cBENetworkInterface_getThis();
void* cBEScoreInterface_getThis() __asm__("cBEScoreInterface_getThis__Fv");
extern "C" void* cBEBoltInterface_getThis();
void* cBEMissionInterface_getThis() __asm__("cBEMissionInterface_getThis__Fv");
void* cBEEconInterface_getThis();
void* cBEAggressionInterface_getThis();
void* cBERewardInterface_getThis();
void* cBESaveInterface_getThis();

/**
 * Returns the back-end interface singleton for an interface kind while racing.
 *
 * Same table as the pre/post-race states (case order differs only): 0 new race, 1 new player, 2 character, 3 stat,
 * 4 option, 5 save, 6 BAGT, 7 network, 8 score, 9 cBEBoltInterface_getThis's singleton, 10 mission, 11 econ, 12 aggression, 13
 * reward.
 *
 * @param kind  the interface kind (eBE_Interface; On Tour interfaceType)
 * @return the interface's getThis() singleton, or 0 for an unknown kind
 */
// Returns the backend interface singleton for the given kind.
void* cBERaceState::getInterface(int kind)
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
    case kInt_BAGT:
        return cBEBAGTInterface_getThis();
    case kInt_Network:
        return cBENetworkInterface_getThis();
    case kInt_Score:
        return cBEScoreInterface_getThis();
    case kInt_Bolt:
        return cBEBoltInterface_getThis();
    case kInt_Mission:
        return cBEMissionInterface_getThis();
    case kInt_Economy:
        return cBEEconInterface_getThis();
    case kInt_Aggression:
        return cBEAggressionInterface_getThis();
    case kInt_Reward:
        return cBERewardInterface_getThis();
    case kInt_Save:
        return cBESaveInterface_getThis();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/bestate", cBERaceState_onExit);
#ifdef SKIP_ASM
/**
 * Leaves the race back-end state: marks its interfaces inactive.
 *
 * Clears the active word (+0x8) of the option, score, cBEBoltInterface_instance (cBEBoltInterface_getThis's singleton), new player, new race,
 * mission, econ, aggression, reward and save interfaces. New player and new race are cleared here although
 * cBERaceState_onEnter never sets them.
 */
void cBERaceState::onExit()
{
    cBEOptionInterface_instance->bIsActive = 0;
    cBEScoreInterface_instance->bIsActive = 0;
    cBEBoltInterface_instance->bIsActive = 0;
    cBENewPlayerInterface_instance->bIsActive = 0;
    cBENewRaceInterface_instance->bIsActive = 0;
    cBEMissionInterface_instance->bIsActive = 0;
    cBEEconInterface_instance->bIsActive = 0;
    cBEAggressionInterface_instance->bIsActive = 0;
    cBERewardInterface_instance->bIsActive = 0;
    cBESaveInterface_instance->bIsActive = 0;
}
#endif

//100%
INCLUDE_ASM("be/bestate", cBERaceState_onEnter);
#ifdef SKIP_ASM
/**
 * Enters the race back-end state: marks its interfaces active.
 *
 * Sets the active word (+0x8) of the option, score, cBEBoltInterface_instance (cBEBoltInterface_getThis's singleton), mission, econ,
 * aggression, reward and save interfaces; the network, player and character interfaces stay as they were.
 */
void cBERaceState::onEnter()
{
    cBEOptionInterface_instance->bIsActive = 1;
    cBEScoreInterface_instance->bIsActive = 1;
    cBEBoltInterface_instance->bIsActive = 1;
    cBEMissionInterface_instance->bIsActive = 1;
    cBEEconInterface_instance->bIsActive = 1;
    cBEAggressionInterface_instance->bIsActive = 1;
    cBERewardInterface_instance->bIsActive = 1;
    cBESaveInterface_instance->bIsActive = 1;
}
#endif

