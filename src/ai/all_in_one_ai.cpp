#include "common.h"

// The out-of-line copies of ai/'s inline functions. EA compiled the folder as one file, all_in_one_ai.cpp, and g++ puts
// these copies at the end of a compilation, in the order of their declarations. The code is in the headers: this
// file only asks the compiler for the copies.
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setInput__9cComputerP6cInput);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getCurrentTarget__9cComputer);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", isAboutToRail__9cComputerf);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setCruiseLogic__9cComputeri);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", OnLoseState__15cAIStateHandlerR3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getDangerMan__C3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getNumRiders__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getNumPlayers__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getNumComputers__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getNumActors__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getNumMissionRiders__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getRider__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getPlayer__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getComputer__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getActor__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getMissionRider__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setComputerRidersActive__3cAIb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setComputerActorsActive__3cAIb);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getComputerActorsActive__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getAITick__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setAITick__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getEventTimerTick__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", incrementEventTimerTick__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setEventTimerTick__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getRaceTimeElapsed__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getAIState__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getCountdownTicksLeft__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setCountdownTicksLeft__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", setPodiumActor__3cAIi13eBECharacters);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getPodiumActor__3cAIi);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getEndOfRaceTimer__C3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", getFocusMan__3cAI);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", DeleteTrackedDangerElemRecord__10cDangerManPQ210cDangerMan15tDangerElemInfo);
HEADER_INCLUDE_ASM("ai/all_in_one_ai", CalcAppliedDangerLevel__10cDangerMani);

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
