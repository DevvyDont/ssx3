#include "common.h"
#include "be/be.h"
#include "be/bestate.h"
#include "be/beintnewrace.h"
#include "be/beintaggression.h"
#include "replay/frameptr.h"
#include "bx/memnew.h"
#include "fe/ovstatehud.h"
#include "be/beintbolt.h"
#include "be/beintsavefile.h"
#include "be/beintcharacter.h"
#include "be/beintbagt.h"
#include "be/beintoption.h"
#include "be/beintecon.h"
#include "be/beintstat.h"
#include "be/beintplayer.h"
#include "be/beintnetwork.h"
#include "be/beintreward.h"
#include "be/beintmission.h"
#include "be/beintscore.h"

//100%
INCLUDE_ASM("be/beprepoststate", gotoNextState__8cBEState);
#ifdef SKIP_ASM
/**
 * Moves the back end to the next state: calls the current state's onExit, makes this state's nextState current
 * and calls the new state's onEnter.
 *
 * The states are cBE_aBEState[cBE_currentState]; onExit and onEnter are vtable slots 3 and 4 (vtable pointer at +0x4
 * of each state).
 */
void cBEState::gotoNextState()
{
    cBE_aBEState[cBE_currentState]->onExit();
    int next = nextState;
    cBE_currentState = next;
    cBE_aBEState[next]->onEnter();
}
#endif

//99.86%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_getState__FPv);
#ifdef SKIP_ASM
/**
 * Returns the cBEPostRaceState singleton, creating it on first use.
 *
 * The first call allocates it (8 bytes, tagged "BEPreRace": the post-race state reuses the pre-race tag) with @p nextState as its next state and keeps it in
 * cBEPostRaceState::instance. cBE_getBE() passes the state's own index (2).
 *
 * @param nextState  the state that cBEState::gotoNextState() moves to from this one
 * @return the cBEPostRaceState object
 */
cBEState* cBEPostRaceState::getState(int nextState)
{
    if (cBEPostRaceState::instance == 0) {
        cBEPostRaceState::instance = new ("BEPreRace", 0, 0) cBEPostRaceState(nextState);
    }
    return cBEPostRaceState::instance;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPostRaceState_getInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void* cBENewRaceInterface_getThis();
/**
 * Returns the back-end interface singleton for an interface kind while in the post-race state.
 *
 * Kinds: 0 new race, 1 new player, 2 character, 3 stat, 4 option, 5 save, 6 BAGT, 7 network, 8 score, 9
 * cBEBoltInterface::getThis's singleton (cBEBoltInterface_instance), 10 mission, 11 econ, 12 aggression, 13 reward. Retail's 9..13 are one off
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
        return cBENewPlayerInterface::getThis();
    case kInt_Character:
        return cBECharacterInterface::getThis();
    case kInt_Stat:
        return cBEStatInterface::getThis();
    case kInt_Option:
        return cBEOptionInterface_getThis();
    case kInt_Save:
        return cBESaveInterface_getThis();
    case kInt_Network:
        return cBENetworkInterface_getThis();
    case kInt_Score:
        return cBEScoreInterface::getThis();
    case kInt_Bolt:
        return cBEBoltInterface::getThis();
    case kInt_BAGT:
        return cBEBAGTInterface::getThis();
    case kInt_Economy:
        return cBEEconInterface_getThis();
    case kInt_Mission:
        return cBEMissionInterface::getThis();
    case kInt_Aggression:
        return cBEAggressionInterface_getThis();
    case kInt_Reward:
        return cBERewardInterface_getThis();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", onExit__16cBEPostRaceState);
#ifdef SKIP_ASM
/**
 * Leaves the post-race back-end state: marks its interfaces inactive.
 *
 * Clears the active flag of the new player, character, stat, option, save, network, cBEBoltInterface_instance (cBEBoltInterface::getThis's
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
INCLUDE_ASM("be/beprepoststate", onEnter__16cBEPostRaceState);
#ifdef SKIP_ASM
/**
 * Enters the post-race back-end state: marks its interfaces active.
 *
 * Sets the active flag of the new player, character, stat, option, save, network, cBEBoltInterface_instance (cBEBoltInterface::getThis's
 * singleton), BAGT, econ, aggression and reward interfaces (the same set cBEPostRaceState::onExit clears).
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


//99.86%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_getState__FPv);
#ifdef SKIP_ASM
/**
 * Returns the cBEPreRaceState singleton, creating it on first use.
 *
 * The first call allocates it (8 bytes, tagged "BEPreRace") with @p nextState as its next state and keeps it in
 * cBEPreRaceState::instance. cBE_getBE() passes the state's own index (0).
 *
 * @param nextState  the state that cBEState::gotoNextState() moves to from this one
 * @return the cBEPreRaceState object
 */
cBEState* cBEPreRaceState::getState(int nextState)
{
    if (cBEPreRaceState::instance == 0) {
        cBEPreRaceState::instance = new ("BEPreRace", 0, 0) cBEPreRaceState(nextState);
    }
    return cBEPreRaceState::instance;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", cBEPreRaceState_getInterface);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Returns the back-end interface singleton for an interface kind while in the pre-race state.
 *
 * Same table as cBEPostRaceState_getInterface: 0 new race, 1 new player, 2 character, 3 stat, 4 option, 5 save, 6
 * BAGT, 7 network, 8 score, 9 cBEBoltInterface::getThis's singleton, 10 mission, 11 econ, 12 aggression, 13 reward.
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
        return cBENewPlayerInterface::getThis();
    case kInt_Character:
        return cBECharacterInterface::getThis();
    case kInt_Stat:
        return cBEStatInterface::getThis();
    case kInt_Option:
        return cBEOptionInterface_getThis();
    case kInt_Save:
        return cBESaveInterface_getThis();
    case kInt_Network:
        return cBENetworkInterface_getThis();
    case kInt_Score:
        return cBEScoreInterface::getThis();
    case kInt_Bolt:
        return cBEBoltInterface::getThis();
    case kInt_BAGT:
        return cBEBAGTInterface::getThis();
    case kInt_Economy:
        return cBEEconInterface_getThis();
    case kInt_Mission:
        return cBEMissionInterface::getThis();
    case kInt_Aggression:
        return cBEAggressionInterface_getThis();
    case kInt_Reward:
        return cBERewardInterface_getThis();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("be/beprepoststate", onExit__15cBEPreRaceState);
#ifdef SKIP_ASM
/**
 * Leaves the pre-race back-end state: marks its interfaces inactive.
 *
 * Clears the active flag of the new race, new player, character, stat, option, save, network, cBEBoltInterface_instance
 * (cBEBoltInterface::getThis's singleton), BAGT, econ, aggression and reward interfaces; score and mission are not touched.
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
INCLUDE_ASM("be/beprepoststate", onEnter__15cBEPreRaceState);
#ifdef SKIP_ASM
/**
 * Enters the pre-race back-end state: marks its interfaces active.
 *
 * Sets the active flag of the new race, new player, character, stat, option, save, network, cBEBoltInterface_instance
 * (cBEBoltInterface::getThis's singleton), BAGT, econ, aggression and reward interfaces (the set
 * cBEPreRaceState::onExit clears).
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
