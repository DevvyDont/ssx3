#include "common.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "ai/ai.h"
#include "online/gamecomm.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"

//100%
INCLUDE_ASM("ai/aistate", cAI_setAIState);
#ifdef SKIP_ASM
/**
 * Changes the AI state when the requested one differs from the current one.
 *
 * Saves CurrentAIState and CurrentAIStateHandler as the previous state and handler, then calls
 * cAI_forceAIState(), which installs the new state's id, handler and name. Asking for the current state does
 * nothing.
 *
 * @param state  the new AI state (tAIState)
 */
void cAI::setAIState(tAIState state)
{
    int old = CurrentAIState;
    if (state != old) {
        PreviousAIState = old;
        PreviousAIStateHandler = CurrentAIStateHandler;
        forceAIState(state);
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cAI_forceAIState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Sets the AI's game-flow state with its handler and name, without any change handling.
 *
 * States: 1 GameInit, 2 Freeride, 3 PreRace, 4 Countdown, 5 Race, 6 EndRace, 7 Shutdown; anything else clears
 * all three.
 *
 * @param state  the state (On Tour tAIState)
 */
// Forces the AI into the given state: state id, its state block and its name.
void cAI::forceAIState(int state)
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
        CurrentAIState = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cAI_AIStateUpdate);
#ifdef SKIP_ASM
/**
 * Runs the AI's game-flow state: on a change, the old handler's exit (OnLoseState) and the new handler's enter
 * (OnGainState), then the update (OnUpdate).
 */
void cAI::AIStateUpdate()
{
    if (PreviousAIState != CurrentAIState) {
        cAIStateHandler* prev = PreviousAIStateHandler;
        if (prev != 0) {
            prev->OnLoseState(*this);
        }
        CurrentAIStateHandler->OnGainState(*this);
        PreviousAIStateHandler = 0;
        PreviousAIState = CurrentAIState;
    }
    CurrentAIStateHandler->OnUpdate(*this);
}
#endif

/**
 * Does nothing: the game-init state handler's enter step (slot 1, word 3, of its vtable cGameInitHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it with the handler and the AI when the AI enters the game-init state.
 */
void cGameInitHandler::OnGainState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", cGameInitHandler_OnUpdate);
#ifdef SKIP_ASM
/**
 * The game-init state handler's update step: moves the AI on to the freeride state (setAIState).
 *
 * Slot 3 (word 7) of the handler's vtable cGameInitHandler_vtbl; cAI_AIStateUpdate runs it every AI tick.
 *
 * @param ai  the AI
 */
void cGameInitHandler::OnUpdate(cAI& ai)
{
    ai.setAIState(AIS_Freeride);
}
#endif

/**
 * Does nothing: the game-init state handler's exit step (slot 2, word 5, of its vtable cGameInitHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it with the handler and the AI when the AI leaves the game-init state.
 */
void cGameInitHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", cFreerideHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * The freeride state handler's enter step: clears the AI's ComputerRidersActive (+0x14).
 *
 * Slot 1 (word 3) of the handler's vtable cFreerideHandler_vtbl; cAI_AIStateUpdate calls it when the AI enters the state.
 *
 * @param ai  the AI
 */
void cFreerideHandler::OnGainState(cAI& ai)
{
    ai.ComputerRidersActive = 0;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cFreerideHandler_OnUpdate);
#ifdef SKIP_ASM
/**
 * The freeride state handler's update step: moves the AI on to the race state (setAIState).
 *
 * Slot 3 (word 7) of the handler's vtable cFreerideHandler_vtbl; cAI_AIStateUpdate runs it every AI tick.
 *
 * @param ai  the AI
 */
void cFreerideHandler::OnUpdate(cAI& ai)
{
    ai.setAIState(AIS_Race);
}
#endif

/**
 * Does nothing: the freeride state handler's exit step (slot 2, word 5, of its vtable cFreerideHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it with the handler and the AI when the AI leaves the freeride state.
 */
void cFreerideHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", cPreRaceHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * The pre-race state handler's enter step: clears the AI's EventTimerTick (+0xC) and the handler's mState.
 *
 * Slot 1 (word 3) of the handler's vtable cPreRaceHandler_vtbl; cAI_AIStateUpdate calls it when the AI enters the state.
 *
 * @param ai  the AI
 */
void cPreRaceHandler::OnGainState(cAI& ai)
{
    ai.EventTimerTick = 0;
    mState = 0;
}
#endif

/**
 * Does nothing: the pre-race state handler's update step (slot 3, word 7, of its vtable cPreRaceHandler_vtbl).
 *
 * cAI_AIStateUpdate runs it every AI tick in the pre-race state.
 */
void cPreRaceHandler::OnUpdate(cAI&)
{
}

/**
 * Does nothing: the pre-race state handler's exit step (slot 2, word 5, of its vtable cPreRaceHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it when the AI leaves the pre-race state.
 */
void cPreRaceHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", cCountdownHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * Starts the race countdown: three seconds of AI ticks.
 *
 * Sets the AI's CountdownTicksLeft (+0x1C) to 180 (3 s at 60 Hz, On Tour kUpdateHz). Slot 1 of the countdown handler's
 * vtable (cCountdownHandler_vtbl), run by cAI_AIStateUpdate when the AI enters the countdown state.
 *
 * @param ai  the AI
 */
void cCountdownHandler::OnGainState(cAI& ai)
{
    ai.CountdownTicksLeft = 180;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cCountdownHandler_OnUpdate);
#ifdef SKIP_ASM
/**
 * Ticks the race countdown and starts the race when it runs out.
 *
 * Decrements the AI's CountdownTicksLeft (+0x1C) while it is positive; at 0 it moves the AI on to the race
 * state. Slot 3 of the countdown handler's vtable (cCountdownHandler_vtbl), run by cAI_AIStateUpdate every AI tick.
 *
 * @param ai  the AI
 */
void cCountdownHandler::OnUpdate(cAI& ai)
{
    int ticksLeft = ai.CountdownTicksLeft;
    if (ticksLeft <= 0) {
        ai.setAIState(AIS_Race);
        return;
    }
    ai.CountdownTicksLeft = ticksLeft - 1;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cCountdownHandler_OnLoseState);
#ifdef SKIP_ASM
/**
 * Ends the race countdown state by clearing the countdown.
 *
 * Sets the AI's CountdownTicksLeft (+0x1C) to 0. Slot 2 of the countdown handler's vtable (cCountdownHandler_vtbl), run by
 * cAI_AIStateUpdate when the AI leaves the countdown state.
 *
 * @param ai  the AI
 */
void cCountdownHandler::OnLoseState(cAI& ai)
{
    ai.CountdownTicksLeft = 0;
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cRaceHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * Tells the online game layer that the race has started.
 *
 * Calls cGameComm_gameStartRace on cGameComm_mGameComm when an online game comm exists. Slot 1 of cRaceHandler's vtable
 * (cRaceHandler_vtbl), run by cAI_AIStateUpdate when the AI enters the race state; it does not use the AI.
 */
void cRaceHandler::OnGainState(cAI&)
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->gameStartRace();
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cRaceHandler_OnUpdate);
#ifdef SKIP_ASM
/**
 * Advances the race clock and ends the race once it is finished.
 *
 * Increments the AI's EventTimerTick (+0xC). When cAI_isRaceFinished returns 1 it sets AI state 6 (end race) and the
 * game state to 5 (cGame_setState(SSXApp->Game, 5, 0, 0), On Tour cGame::setState). Slot 3 of cRaceHandler's vtable
 * (cRaceHandler_vtbl); cRaceHandler keeps the base cAIStateHandler_OnLoseState.
 *
 * @param ai  the AI
 */
void cRaceHandler::OnUpdate(cAI& ai)
{
    ai.EventTimerTick = ai.EventTimerTick + 1;
    if (ai.isRaceFinished() == true) {
        ai.setAIState(AIS_EndRace);
        SSXApp->Game->setState(5, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("ai/aistate", cEndRaceHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * The end-race state handler's enter step: tells the online game layer the game has ended.
 *
 * Calls cGameComm_gameEnded on cGameComm_mGameComm when an online game comm exists. Slot 1 (word 3) of the handler's
 * vtable cEndRaceHandler_vtbl; it does not use the AI.
 */
void cEndRaceHandler::OnGainState(cAI&)
{
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->gameEnded();
    }
}
#endif

/**
 * Does nothing: the end-race state handler's update step (slot 3, word 7, of its vtable cEndRaceHandler_vtbl).
 *
 * cAI_AIStateUpdate runs it every AI tick in the end-race state.
 */
void cEndRaceHandler::OnUpdate(cAI&)
{
}

/**
 * Does nothing: the end-race state handler's exit step (slot 2, word 5, of its vtable cEndRaceHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it when the AI leaves the end-race state.
 */
void cEndRaceHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/aistate", cShutdownHandler_OnGainState);
#ifdef SKIP_ASM
/**
 * Shuts the AI down when its state machine enters the shutdown state.
 *
 * Calls shutdown() on the AI the state machine passes in.
 *
 * @param ai  the AI that gains the state
 */
void cShutdownHandler::OnGainState(cAI& ai)
{
    ai.shutdown();
}
#endif
