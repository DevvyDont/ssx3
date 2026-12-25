#include "common.h"
#include "ai/ai.h"
#include "main/game.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "online/gamecomm.h"

// The event's state machine: game init, free ride, race, end of the race; or pre-race, countdown, race, end. The game's
// own states (main/gamestate.cpp) choose where it starts.

//100%
INCLUDE_ASM("ai/aistate", setAIState__3cAI8tAIState);
#ifdef SKIP_ASM
void cAI::setAIState(tAIState state)
{
    if (state != CurrentAIState) {
        PreviousAIState = CurrentAIState;
        PreviousAIStateHandler = CurrentAIStateHandler;
        forceAIState(state);
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cAI_forceAIState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/** Installs a state with its handler and its name. */
void cAI::forceAIState(tAIState state)
{
    switch (state) {
    case AIS_GameInit:
        CurrentAIState = AIS_GameInit;
        AIStateName = "GameInit";
        CurrentAIStateHandler = &mGameInitHandler;
        break;
    case AIS_Freeride:
        CurrentAIState = AIS_Freeride;
        AIStateName = "Freeride";
        CurrentAIStateHandler = &mFreerideHandler;
        break;
    case AIS_PreRace:
        CurrentAIState = AIS_PreRace;
        AIStateName = "PreRace";
        CurrentAIStateHandler = &mPreRaceHandler;
        break;
    case AIS_Countdown:
        CurrentAIState = AIS_Countdown;
        AIStateName = "Countdown";
        CurrentAIStateHandler = &mCountdownHandler;
        break;
    case AIS_Race:
        CurrentAIState = AIS_Race;
        AIStateName = "Race";
        CurrentAIStateHandler = &mRaceHandler;
        break;
    case AIS_EndRace:
        CurrentAIState = AIS_EndRace;
        AIStateName = "EndRace";
        CurrentAIStateHandler = &mEndRaceHandler;
        break;
    case AIS_Shutdown:
        CurrentAIState = AIS_Shutdown;
        AIStateName = "Shutdown";
        CurrentAIStateHandler = &mShutdownHandler;
        break;
    default:
        CurrentAIStateHandler = 0;
        AIStateName = 0;
        CurrentAIState = AIS_Null;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", AIStateUpdate__3cAI);
#ifdef SKIP_ASM
void cAI::AIStateUpdate()
{
    if (PreviousAIState != CurrentAIState) {
        if (PreviousAIStateHandler)
            PreviousAIStateHandler->OnLoseState(*this);
        CurrentAIStateHandler->OnGainState(*this);
        PreviousAIStateHandler = 0;
        PreviousAIState = CurrentAIState;
    }
    CurrentAIStateHandler->OnUpdate(*this);
}
#endif

void cGameInitHandler::OnGainState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", OnUpdate__16cGameInitHandlerR3cAI);
#ifdef SKIP_ASM
void cGameInitHandler::OnUpdate(cAI& ai)
{
    ai.setAIState(AIS_Freeride);
}
#endif

void cGameInitHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", OnGainState__16cFreerideHandlerR3cAI);
#ifdef SKIP_ASM
void cFreerideHandler::OnGainState(cAI& ai)
{
    ai.ComputerRidersActive = 0;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnUpdate__16cFreerideHandlerR3cAI);
#ifdef SKIP_ASM
void cFreerideHandler::OnUpdate(cAI& ai)
{
    ai.setAIState(AIS_Race);
}
#endif

void cFreerideHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", OnGainState__15cPreRaceHandlerR3cAI);
#ifdef SKIP_ASM
void cPreRaceHandler::OnGainState(cAI& ai)
{
    ai.EventTimerTick = 0;
    mState = 0;
}
#endif

void cPreRaceHandler::OnUpdate(cAI&)
{
}

void cPreRaceHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", OnGainState__17cCountdownHandlerR3cAI);
#ifdef SKIP_ASM
void cCountdownHandler::OnGainState(cAI& ai)
{
    ai.CountdownTicksLeft = 3 * kFrameUpdateHz;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnUpdate__17cCountdownHandlerR3cAI);
#ifdef SKIP_ASM
void cCountdownHandler::OnUpdate(cAI& ai)
{
    int CurrentTicksLeft = ai.getCountdownTicksLeft();
    if (CurrentTicksLeft <= 0) {
        ai.setAIState(AIS_Race);
        return;
    }
    ai.setCountdownTicksLeft(CurrentTicksLeft - 1);
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnLoseState__17cCountdownHandlerR3cAI);
#ifdef SKIP_ASM
void cCountdownHandler::OnLoseState(cAI& ai)
{
    ai.CountdownTicksLeft = 0;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnGainState__12cRaceHandlerR3cAI);
#ifdef SKIP_ASM
void cRaceHandler::OnGainState(cAI&)
{
    if (cGameComm_mGameComm)
        cGameComm_mGameComm->gameStartRace();
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnUpdate__12cRaceHandlerR3cAI);
#ifdef SKIP_ASM
/** Runs the event's clock until every player is home. */
void cRaceHandler::OnUpdate(cAI& ai)
{
    ai.incrementEventTimerTick();
    if (ai.isRaceFinished() == true) {
        ai.setAIState(AIS_EndRace);
        SSXApp->Game->setState(kGFSM_Finishline, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", OnGainState__15cEndRaceHandlerR3cAI);
#ifdef SKIP_ASM
void cEndRaceHandler::OnGainState(cAI&)
{
    if (cGameComm_mGameComm)
        cGameComm_mGameComm->gameEnded();
}
#endif

void cEndRaceHandler::OnUpdate(cAI&)
{
}

void cEndRaceHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", OnGainState__16cShutdownHandlerR3cAI);
#ifdef SKIP_ASM
void cShutdownHandler::OnGainState(cAI& ai)
{
    ai.shutdown();
}
#endif
