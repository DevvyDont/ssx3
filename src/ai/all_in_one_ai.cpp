#include "common.h"

// The out-of-line copies of ai/'s inline functions. EA compiled the folder as one file, all_in_one_ai.cpp, and g++ puts
// these copies at the end of a compilation, in the order of their declarations. The code is in the headers: this
// file only asks the compiler for the copies.
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cComputer_setInput);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cComputer_getCurrentTarget);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cComputer_isAboutToRail);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cComputer_setCruiseLogic);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAIStateHandler_OnLoseState__FPv);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getDangerMan);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getNumRiders);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getNumPlayers);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getNumComputers);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getNumActors);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getNumMissionRiders);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getPlayer);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getComputer);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getActor);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getMissionRider);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setComputerRidersActive);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setComputerActorsActive);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getComputerActorsActive);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getAITick);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setAITick);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getEventTimerTick);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_incrementEventTimerTick);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setEventTimerTick);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getRaceTimeElapsed);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getAIState);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getCountdownTicksLeft);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setCountdownTicksLeft);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_setPodiumActor);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getPodiumActor);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getEndOfRaceTimer);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cAI_getFocusMan);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cDangerMan_DeleteTrackedDangerElemRecord__FPvT0);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", cDangerMan_CalcAppliedDangerLevel);

#ifdef SKIP_ASM
#pragma implementation "computer.h"
#pragma implementation "ai.h"
#pragma implementation "dangerman.h"
#include "ai/computer.h"
#include "ai/ai.h"
#include "ai/dangerman.h"
#include "ai/rider.h"
#include "visualfx/avalanche.h"
#include "dangerman.inl"
#endif
