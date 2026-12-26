#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "bx/math3d.h"
#include "be/beinterface.h"
#include "fe/feinput.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "main/gamemode.h"
#include "sound/ssxaudio.h"
#include "main/gameviewman.h"
#include "ui/uiengine.h"
#include "main/loadscreens.h"
#include "main/gamestate.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "camera/camera.h"
#include "scripter/nislist.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "units.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintplayer.h"
#include "camera/race/racecontroller.h"
#include "fe/bxloadindicator.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/fereal.h"
#include "fe/ovstatemanager.h"
#include "sound/audiointerface.h"
#include "eefpu.h"
#include "ui/uistate.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "main/sectionman.h"
#include "be/beintmission.h"
#include "be/beintreward.h"
#include "visualfx/cutscenetransitionman.h"
#include "path/pathstarttype.h"
#include "fe/ovstates.h"
#include "fe/uitemplatemap.h"
#include "main/ssxappdtor.h"

//100%
INCLUDE_ASM("main/gamestate", gotoNextState__10cGameState);
#ifdef SKIP_ASM
/**
 * Switches the game to the state's next state (mNextState) with its startup flag, when one is set.
 */
void cGameState::gotoNextState()
{
    int nextState = mNextState;
    if (nextState != 0) {
        cGameState::mpGame->setState(nextState, mStartupFlag, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadNextState__10cGameStatei);
#ifdef SKIP_ASM
/**
 * Asks the game to preload a game-flow state: calls cGame::setPreloadState() on cGameState::mpGame.
 *
 * @param state  the game-flow state (eGFState)
 */
void cGameState::preloadNextState(int state)
{
    mpGame->setPreloadState(state);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__10cGameStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the base game-state data into a replay frame: the state's first word.
 *
 * Writes 4 bytes from this state (mNextState, +0x0) through the stream's virtual slot 1 (write). Every game-flow
 * state's own writeToReplayFrame calls this (cGFEndState::writeToReplayFrame, cGFGateState::writeToReplayFrame,
 * ...).
 *
 * @param obj  the replay frame stream (On Tour cReplayFramePtr)
 * @return the stream write's result, passed through (On Tour's writeToReplayFrame returns nothing)
 */
void cGameState::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)&mNextState, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__10cGameStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the base game-state data from a replay frame: the state's first word.
 *
 * Reads 4 bytes into this state (mNextState, +0x0) through the stream's virtual slot 2 (read); the mirror of
 * cGameState::writeToReplayFrame.
 *
 * @param obj  the replay frame stream (On Tour cReplayFramePtr)
 * @return the stream read's result, passed through (On Tour's readFromReplayFrame returns nothing)
 */
void cGameState::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)&mNextState, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__11cGFEndStatei);
#ifdef SKIP_ASM
/**
 * Switches the game to game-flow state 10 at its next state update: cGame_setState(cGameState::mpGame, 10, 0, 0).
 *
 * It is the gainFocus slot of vtable cGFEndState_vtbl, the game-flow state cGFEndState_cGFEndState constructs (mNextState 8).
 */
void cGFEndState::gainFocus(int)
{
    cGameState::mpGame->setState(10, 0, 0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__11cGFEndState);
#ifdef SKIP_ASM
/**
 * Does nothing: the loseFocus slot of vtable cGFEndState_vtbl.
 */
void cGFEndState::loseFocus()
{
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__11cGFEndStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the end game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__11cGFEndStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the end game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__15cGFEndWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the end-wait game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndWaitState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__15cGFEndWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the end-wait game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEndWaitState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", __18cGFFinishlineState);
#ifdef SKIP_ASM
/**
 * Constructs the finish-line game-flow state (after the inline cGameState constructor): mNextState kGFSM_PostEvent (the
 * state that follows it), mStartupFlag 0, mSubState 2, mShowEventResultsDelay 0.
 */
cGFFinishlineState::cGFFinishlineState()
{
    mNextState = kGFSM_PostEvent;
    mSubState = 2;
    mStartupFlag = 0;
    mShowEventResultsDelay = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFFinishlineStatei);
#ifdef SKIP_ASM
/**
 * Starts the finish-line state: ends the replay, clears the UI states and NIS list, and starts the 180-frame results
 * delay.
 *
 * Calls cReplay::endReplay() on the game's Replay, cUIStateStack::purgeNormalStates() on the game UI's state stack and
 * cSSXScriptEngine::ResetNISList() for list 0, sets the sub-state (+0x10) to 0 and the delay (+0x14) to 180, shows load
 * indicator bit 4 (cBXLoadIndicator::Show()) and, with a cGameComm_mGameComm, calls cGameComm::stopSyncInput() on it and sets its
 * mAtFinishLine to 1. gainFocus slot of vtable cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::gainFocus(int)
{
    PC_HOOK(net_finish_unpause, cGameState::mpGame); // PC: online, a pause menu open at the end closed (pc/net)
    cGameState::mpGame->Replay->endReplay();
    cGameState::mpGame->UI->mStateStack.purgeNormalStates();
    ScriptEngine->ResetNISList(keNISList_Main);
    mSubState = 0;
    mShowEventResultsDelay = 180;
    SSXApp->Game->LoadIndicator->Show(4);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->stopSyncInput();
        gameComm->mAtFinishLine = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__18cGFFinishlineState);
#ifdef SKIP_ASM
// PORT: function-local `static const float` with a dynamic initializer (guard cGFFinishlineState_update_initFlag),
// spelled with splat's globals; the const object's loads are loop-invariant (RTX_UNCHANGING).
extern const float cGFFinishlineState_update_kVelocityStopThresholdCPS;
extern int cGFFinishlineState_update_initFlag;

struct sRace_233CD8 {
    char pad0[0x48];
    signed char mode48;
    signed char flag49;
};

static inline int isMode_233CD8(sRace_233CD8* r, int m)
{
    return r->mode48 == m;
}


/**
 * Runs the finish-line state each frame: counts down the results delay, then plays the end-of-event NIS and moves on
 * when the race says so.
 *
 * When the delay (+0x14) reaches 0 and no replay is running (the Replay's first word is 0 or 10 or more), it calls
 * cOVStateManager_triggerFinishOverlay() and, unless the sub-state (+0x10) is already 2, handleEvent (slot 24) with (0, 0) on the "finishov"
 * UI state. Sub-state 0: unless cGameModeMan::bDidNotFinish[0] is set, waits while any player's getVelocity()
 * is longer than 277.78 (a function-local static float); also waits while the race mode is not 4 and the game
 * mode manager has +0x98 set and +0x9C clear. Then it builds and readies NIS list 0 with the end-event sequence
 * (cSSXScriptEngine::AppendEndEventSequence()), sets mNextState (+0x0) to 12 when the list is not empty, calls
 * cBEAggressionInterface::regressAggression() on the aggression interface in race mode 0, and moves to sub-state 1. Sub-state 1: once the NIS list
 * is no longer playing (state 1), calls "finishov"'s handleEvent with (1, 0), hides load indicator bit 4 and moves to
 * 2. Sub-state 2: calls cGameState::gotoNextState() when the race's mode (+0x48) is 4 and its +0x49 flag is clear.
 * update slot of vtable cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::update()
{
    cBE::getBE()->getInterface(0);
    if (mShowEventResultsDelay != 0) {
        if (--mShowEventResultsDelay == 0) {
            int n = *(int*)SSXApp->Game->Replay;
            int ok = n != 0 && n < 10;
            if (!ok) {
                cOVStateManager_triggerFinishOverlay();
                if (mSubState != 2) {
                    cUIState* finishOverlay = (cUIState*)SSXApp->Game->UI->mStateStack.findState(
                            GetHashValue32("finishov"));
                    if (finishOverlay != 0) {
                        finishOverlay->handleEvent(0, 0);
                    }
                }
            }
        }
    }
    int state = mSubState;
    switch (state) {
    case 0: {
        cSSXApp* ssxApp = SSXApp;
        cGameModeMan* x = ssxApp->GameModeMan;
        cAI* gameAI = ssxApp->Game->AI;
        int cnt = gameAI->NumberOfPlayersAllocated;
        if (cGameModeMan::bDidNotFinish[0] == 0) {
            for (int i = 0; i < cnt; i++) {
                if (cGFFinishlineState_update_initFlag == 0) {
                    *(float*)&cGFFinishlineState_update_kVelocityStopThresholdCPS = kph2cps(10.0f);
                    cGFFinishlineState_update_initFlag = 1;
                }
                if (PC_HOOK_HANDLED(net_leaver_coasts, i)) // PC: online, a gone player's rider (pc/net/leaver.cpp)
                    continue;
                if (cGFFinishlineState_update_kVelocityStopThresholdCPS <
                    Vec4Length(*gameAI->Players[i]->getVelocity())) {
                    return;
                }
            }
        }
        sRace_233CD8* rc = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        int skip = !isMode_233CD8(rc, 4) && x->bIsLastHeat != 0 && x->bAreResultsLocked == 0;
        if (skip) {
            return;
        }
        ScriptEngine->ResetNISList(keNISList_Main);
        ScriptEngine->AppendEndEventSequence();
        ScriptEngine->ReadyNISList(keNISList_Main);
        if (ScriptEngine->GetNISListLength(keNISList_Main) > 0) {
            mNextState = kGFSM_Podium;
        }
        sRace_233CD8* rc2 = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        if (rc2->mode48 == 0) {
            ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->regressAggression();
        }
        mSubState = 1;
        break;
    }
    case 1: {
        if (ScriptEngine->GetNISListState(keNISList_Main) == 1) {
            break;
        }
        cUIState* finishOverlay = (cUIState*)SSXApp->Game->UI->mStateStack.findState(GetHashValue32("finishov"));
        if (finishOverlay != 0) {
            finishOverlay->handleEvent(1, 0);
        }
        SSXApp->Game->LoadIndicator->Hide(4);
        mSubState = 2;
        break;
    }
    case 2: {
        sRace_233CD8* rc = &(*(sRace_233CD8*)&cBENewRaceInterface_newRace);
        if (rc->flag49 == kGAMEPATH_WORLDCIRCUIT && rc->mode48 == kGAMEMODE_FREERIDE) {
            ((cGameState*)this)->gotoNextState();
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__18cGFFinishlineState);
#ifdef SKIP_ASM
/**
 * Leaves the finish-line state: updates every game view's camera, starts NIS list 0 and sets the next state to 7.
 *
 * For each of the game ViewMan's m_uiNumView views calls cChaseCameraController::switchCamera_EndPostRace() on the
 * view camera's ChaseController, sets mSubState to 2, calls cSSXScriptEngine::PlayNISList(ScriptEngine, 0, 1, 0) and
 * cSSXScriptEngine::DisallowNISListSkip(ScriptEngine, 1), and stores mNextState 7. loseFocus slot of vtable
 * cGFFinishlineState_vtbl.
 */
void cGFFinishlineState::loseFocus()
{
    int n = (int)SSXApp->Game->ViewMan->m_uiNumView;
    int i;
    for (i = 0; i < n; i++) {
        cGameViewMan* list = SSXApp->Game->ViewMan;
        cCamera* item = list->PlayerCamera[i];
        item->ChaseController->switchCamera_EndPostRace();
    }
    mSubState = 2;
    ScriptEngine->PlayNISList(keNISList_Main, true, false);
    ScriptEngine->DisallowNISListSkip(1);
    mNextState = 7;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFFinishlineStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Finish-line state: saves its replay data.
 *
 * Writes the base game-state part (cGameState::writeToReplayFrame), then the words at +0x10 and +0x14 through the stream's
 * virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFFinishlineState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mSubState, 4);
    stream->write((const char*)&mShowEventResultsDelay, 4);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFFinishlineStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Finish-line state: restores its replay data.
 *
 * Reads the base game-state part (cGameState::readFromReplayFrame), then the words at +0x10 and +0x14 through the stream's
 * virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFFinishlineState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mSubState, 4);
    stream->read((char*)&mShowEventResultsDelay, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", __18cGFEventStartState);
#ifdef SKIP_ASM
/**
 * Constructs the event-start game-flow state (after the inline cGameState constructor): mNextState kGFSM_PreEvent (the
 * state that follows it), mStartupFlag 0, mSubState 4, mPurgeCPURiders 0, mHasTransitionNIS 0, mOverlayDone 0.
 */
cGFEventStartState::cGFEventStartState()
{
    mNextState = kGFSM_PreEvent;
    mSubState = 4;
    mStartupFlag = 0;
    mPurgeCPURiders = 0;
    mHasTransitionNIS = 0;
    mOverlayDone = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFEventStartStatei);
#ifdef SKIP_ASM
static inline int isMode4_2341D0()
{
    return cBENewRaceInterface_newRace.cGameMode == 4;
}

/**
 * Prepares an event start: resets the AI, BE state and replay and copies the game mode's AI riders into the
 * race.
 *
 * Sets the AI state to 3, hides the load indicator, sets BE state 0 and resets the replay. The AI count is the
 * game mode manager's rider total minus its humans; each AI rider from the AI's first index
 * (NumberOfPlayersAllocated) gets the mode's character id and a second per-rider value
 * (cBENewPlayerInterface::setRiderCheatCharID, probably the board), and both interfaces are submitted. Mode 2 queues
 * start sequence 1, mode 1 sequence 0 (not when the race mode byte newRace.cGameMode is 4), mode 0 none. Finally
 * clears mSubState.
 *
 * @param mode  startup flag (On Tour: startupFlag): 0 no start sequence, 1 or 2 as above
 */
void cGFEventStartState::gainFocus(int mode)
{
    int i = 0;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cGameState::mpGame->AI->setAIState(AIS_PreRace);
    SSXApp->Game->LoadIndicator->Hide(0);
    cBE::setState(0);
    cGameModeMan* gm = SSXApp->GameModeMan;
    cGameState::mpGame->Replay->reset();
    int n = gm->iNumberAI - gm->iSimAI;
    int base = cGameState::mpGame->AI->NumberOfPlayersAllocated;
    race->setNumberAI(n);
    {
        race->submit();
    }
    for (; i < n; i++) {
        player->setRiderCharID(i + base, gm->iCharacters[base + i]);
        player->setRiderCheatCharID(i + base, gm->iCheatCharacters[base + i]);
    }
    {
        player->submit();
    }
    switch (mode) {
    case 0:
        break;
    case 2:
        ScriptEngine->ResetNISList(keNISList_Main);
        ScriptEngine->AppendStartSequence(keNISStartSituation_RestartEvent);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case 1:
        if (!isMode4_2341D0()) {
            ScriptEngine->ResetNISList(keNISList_Main);
            ScriptEngine->AppendStartSequence(keNISStartSituation_InitEvent);
            ScriptEngine->ReadyNISList(keNISList_Main);
        }
        break;
    }
    mSubState = keEventStartSubState_WaitNISTransition;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__18cGFEventStartState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void ReadyEvent__18cGFEventStartState(cGFEventStartState* self);
void cAI_resolveRace(void* o) __asm__("resolveRace__3cAI");


static inline void* hud_43B0()
{
    return SSXApp->Game->LoadIndicator;
}

/**
 * Steps the event-start state: readies the event, sets up and loads the AI riders, then starts the event.
 *
 * The load indicator shows (and NIS list 0 pauses) until keEventStartSubState_WaitNIS.
 * keEventStartSubState_WaitNISTransition waits for NIS transitions; keEventStartSubState_SetupEvent readies the event,
 * then either prepares to purge the computer riders and actors (kGAMEMODE_FREERIDE, kGAMEMODE_TIMECHALLENGE unless
 * kGAMEEVENT_RIVALTIME, kGAMEMODE_PNTSCHALLENGE unless kGAMEEVENT_RIVALPOINTS) or, on kGAMEPATH_WORLDCIRCUIT,
 * initialises the AI riders (and the actors when no computers are allocated), and sets the rank type;
 * keEventStartSubState_WaitLoading loads riders until the AI is ready; keEventStartSubState_WaitNIS waits for the NIS
 * lists, activates the computers, purges if pending and goes to the next game state (keEventStartSubState_Complete).
 */
// Load screen update: drives the loading state machine (stream start, track setup, wait for load, finish).
void cGFEventStartState::update()
{
    if (mSubState < keEventStartSubState_WaitNIS) {
        ((cBXLoadIndicator*)hud_43B0())->Show(2);
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_GoingToNext)
            ScriptEngine->PauseNISList(keNISList_Main, true);
    } else {
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_Paused)
            ScriptEngine->PauseNISList(keNISList_Main, false);
        ((cBXLoadIndicator*)hud_43B0())->Hide(2);
    }
    switch (mSubState) {
    case keEventStartSubState_WaitNISTransition:
        if (ScriptEngine->IsActiveNISInTransition() == 0)
            mSubState = keEventStartSubState_SetupEvent;
        break;
    case keEventStartSubState_SetupEvent: {
        cBE::getBE()->getInterface(0);
        ReadyEvent();
        int mode = cBENewRaceInterface_newRace.cGameMode;
        int skip = cBENewRaceInterface_newRace.cGamePath;
        int sub = cBENewRaceInterface_newRace.cGameEvent;
        if (mode == kGAMEMODE_FREERIDE || (mode == kGAMEMODE_TIMECHALLENGE && sub != kGAMEEVENT_RIVALTIME)
            || (mode == kGAMEMODE_PNTSCHALLENGE && sub != kGAMEEVENT_RIVALPOINTS)) {
            cGameState::mpGame->AI->prepareToPurgeComputerRiders();
            cGameState::mpGame->AI->prepareToPurgeComputerActors();
            mPurgeCPURiders = 1;
        } else if (skip == 0) {
            cGameState::mpGame->AI->initAIRiders();
            cAI* aiObj = cGameState::mpGame->AI;
            if (aiObj->NumberOfComputersAllocated == 0) {
                if (mode == kGAMEMODE_RACE)
                    aiObj->initAIActors(0);
                else
                    aiObj->initAIActors(2);
            }
            cGameState::mpGame->AI->ComputerActorsActive = 0;
        }
        cGameState::mpGame->AI->setRaceRankType(AI_RR_None);
        if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_RACE)
            cGameState::mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
        else if (mode != kGAMEMODE_FREERIDE)
            cGameState::mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
        mSubState = keEventStartSubState_WaitLoading;
        break;
    }
    case keEventStartSubState_WaitLoading:
        if (!cGameState::mpGame->AI->isAILoadedAndReady())
            cGameState::mpGame->AI->loadRiders();
        else
            mSubState = keEventStartSubState_WaitNIS;
        break;
    case keEventStartSubState_WaitNIS: {
        if (ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) != 0)
            break;
        if (cGameState::mpGame->AI->NumberOfActorsAllocated > 0)
            cGameState::mpGame->AI->ComputerActorsActive = 1;
        if (cGameState::mpGame->AI->NumberOfComputersAllocated > 0)
            cGameState::mpGame->AI->ComputerRidersActive = 1;
        if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Ready) {
            ScriptEngine->PlayNISList(keNISList_Main, mHasTransitionNIS == 0, true);
            break;
        }
        int nisState = ScriptEngine->GetNISListPlayState(keNISList_Main);
        int scriptCategory = ScriptEngine->GetNISListScriptCategory(keNISList_Main, 0);
        int busy = nisState && scriptCategory != keSSXScriptCategory_wcracestartframe;
        if (busy)
            break;
        cBE::getBE()->getInterface(0);
        if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE) {
            cAI_resolveRace(cGameState::mpGame->AI);
            if (cGameState::mpGame->AI->NumberOfComputersAllocated > 0)
                cGameState::mpGame->AI->ComputerRidersActive = 1;
        }
        if (mPurgeCPURiders) {
            if (!cGameState::mpGame->AI->isReadyToPurgeComputerRiders())
                break;
            if (!cGameState::mpGame->AI->isReadyToPurgeComputerActors())
                break;
            cGameState::mpGame->AI->cleanupAfterRace();
            cGameState::mpGame->AI->cleanupActors();
            mPurgeCPURiders = 0;
        }
        mSubState = keEventStartSubState_Complete;
        ((cGameState*)this)->gotoNextState();
        break;
    }
    case keEventStartSubState_Complete:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__18cGFEventStartState);
#ifdef SKIP_ASM
extern void* cWScriptMan_TheWScriptMan;



static inline int otherSide_234750(char* p)
{
    return *(int*)(p + 0xB0) == 0;
}

/**
 * Starts the event as the event-start state ends: initialises the AI and missions and enters the race state.
 *
 * Resets NIS list 1; game mode 0 initialises the AI riders, other modes cAI::initFreeride() and the replay's race
 * start.
 * Outside mode 4 the AI restarts in AIS_PreRace (cAI::restart) and the computer riders are made active. Sets the rank
 * type, missions (cWScriptMan::setupMissions()), clears ComputerActorsActive, sets AI state 3 and back-end state 1,
 * refreshes the riders' animation, re-clamps aggression on game paths other than 0 and clears mHasTransitionNIS
 * (+0x14). With one view it also deactivates the world view's stream focus for the other side.
 */
void cGFEventStartState::loseFocus()
{
    ScriptEngine->ResetNISList(keNISList_AuxTransition);
    cBE::getBE()->getInterface(0);
    cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
    int mode = beRaceDB->cGameMode;
    if (mode == 0) {
        cGameState::mpGame->AI->initAIRiders();
        cGameState::mpGame->AI->resolveRace();
    } else {
        cGameState::mpGame->AI->initFreeride();
        cGameState::mpGame->Replay->startRace();
    }
    if (mode != kGAMEMODE_FREERIDE) {
        cGameState::mpGame->AI->restart(AIS_PreRace);
        cGameState::mpGame->AI->ComputerRidersActive = 1;
    }
    cGameState::mpGame->AI->setRaceRankType(AI_RR_None);
    if (mode == kGAMEMODE_TIMECHALLENGE || mode == kGAMEMODE_RACE)
        cGameState::mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
    else if (mode != kGAMEMODE_FREERIDE)
        cGameState::mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->purgeMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->setupMissions();
    cGameState::mpGame->AI->ComputerActorsActive = 0;
    cGameState::mpGame->AI->setAIState(AIS_PreRace);
    cBE::setState(1);
    cGameState::mpGame->AI->updateAnimation();
    cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
    if (raceDB->cGamePath != 0)
        ((cBEAggressionInterface*)cBEAggressionInterface_getThis())->regressAggression();
    mHasTransitionNIS = 0;
    cGame* game = SSXApp->Game;
    cGameViewMan* x = game->ViewMan;
    if ((int)x->m_uiNumView == 1) {
        cWorldCache* cache = game->World->m_pWorldCache;
        cache->m_WorldView.m_StreamFocus[otherSide_234750((char*)x->PlayerCamera[0])].m_bActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", ReadyEvent__18cGFEventStartState);
#ifdef SKIP_ASM
static inline int isState00234910(void* e, int s)
{
    return *(int*)((char*)e + 0x550) == s;
}

/**
 * Starts the event's opening NIS lists: plays list 1 and then list 0 when the script engine plays none (keNISList_Num),
 * and records whether a list is playing.
 *
 * Each call is cSSXScriptEngine::PlayNISList(ScriptEngine, list, 1, 1), made only while the engine's +0x550
 * (mPlayingNISList) is keNISList_Num. Then +0x14 is 1 when mPlayingNISList is keNISList_AuxTransition, else 0.
 * cGFEventStartState::update() calls it.
 */
void cGFEventStartState::ReadyEvent()
{
    if (isState00234910(ScriptEngine, keNISList_Num)) {
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, true);
    }
    if (isState00234910(ScriptEngine, keNISList_Num)) {
        ScriptEngine->PlayNISList(keNISList_Main, true, true);
    }
    mHasTransitionNIS = 0;
    if (ScriptEngine->mPlayingNISList == keNISList_AuxTransition) {
        mHasTransitionNIS = 1;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFEventStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Event-start state: saves its replay data.
 *
 * Writes the base game-state part (cGameState::writeToReplayFrame), then the words at +0x10, +0x14, +0x1C and +0x8 through the
 * stream's virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEventStartState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mPurgeCPURiders, 4);
    stream->write((const char*)&mHasTransitionNIS, 4);
    stream->write((const char*)&mSubState, 4);
    stream->write((const char*)&mOverlayDone, 4);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFEventStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Event-start state: restores its replay data.
 *
 * Reads the base game-state part (cGameState::readFromReplayFrame), then the words at +0x10, +0x14, +0x1C and +0x8 through the
 * stream's virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFEventStartState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mPurgeCPURiders, 4);
    stream->read((char*)&mHasTransitionNIS, 4);
    stream->read((char*)&mSubState, 4);
    stream->read((char*)&mOverlayDone, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__12cGFGateStatei);
#ifdef SKIP_ASM
extern "C" void runScript__12cGFGateStateUi(cGFGateState* self, int a1);
extern cGame* cGameState_mpGame;


/**
 * Starts the start-gate countdown: resets the replay for the race, puts the AI in state 4 and fires
 * "StartlightBegin".
 *
 * An online game first resets the world. Game modes 4-6 skip the gate and go straight to the next state.
 */
void cGFGateState::gainFocus(int)
{
    cGameState_mpGame->AI->ComputerActorsActive = 0;
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->gameStartGate();
    }
    cBE::setState(0);
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        cGameState_mpGame->resetWorld();
    }
    cGameState_mpGame->Replay->reset();
    cGameState_mpGame->Replay->startRace();
    cBE::getBE()->getInterface(0);
    int mode = cBENewRaceInterface_newRace.cGameMode;
    // PC: a sit-down start's countdown in a mode with no gate (pc/sitstart.cpp)
    if (mode >= 4 && mode <= 6 && !PC_HOOK_HANDLED(gate_countdown, mode)) {
        PC_HOOK(freeride_start, mode); // PC: a standalone free ride's run starts (pc/tracks/freeride.cpp)
        gotoNextState();
        return;
    }
    cGameState_mpGame->AI->setAIState(AIS_Countdown);
    cAudioInterface::bxAudio()->CountdownStart();
    if (!PC_HOOK_HANDLED(countdown_beep, 3)) // PC: a drop-in start's gate has no first beep (pc/net/dropin.cpp)
        cAudioInterface::bxAudio()->CountdownBeep(3);
    runScript(GetHashValue32("StartlightBegin"));
    cGameState_mpGame->UI->mStateStack.purgeNormalStates();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", runScript__12cGFGateStateUi);
#ifdef SKIP_ASM
// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
extern "C" int* getLocation__C19cBENewRaceInterface(void* iface);
extern void* cWScriptMan_TheWScriptMan;

/**
 * Runs a world script of the race's location by hash, if the location has it.
 *
 * Gets the world section of the current race location, asks cWScriptMan_TheWScriptMan whether that section has the
 * script (cWScriptMan::isFunc) and runs it (cWScriptMan::runFunc).
 *
 * @param hashID  the script's hash (On Tour HashID)
 */
void cGFGateState::runScript(unsigned int hashID)
{
    void* iface = cBE::getBE()->getInterface(0);
    cSectionMan* world = SSXApp->Game->SectionMan;
    int id = world->getWorldSectionIDFromBELocationID(*getLocation__C19cBENewRaceInterface(iface));
    if (((cWScriptMan*)cWScriptMan_TheWScriptMan)->isFunc(id, hashID) != 0) {
        ((cWScriptMan*)cWScriptMan_TheWScriptMan)->runFunc(id, hashID);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__12cGFGateState);
#ifdef SKIP_ASM
/**
 * Runs the start-gate countdown: announces each second, and at zero opens the gate ("StartgateOpen") and
 * moves on.
 *
 * At zero it also tells the HUD (event 6) and the audio system, then goes to the next state. Nothing happens
 * while a replay plays or in kGAMEMODE_FREERIDE.
 */
void cGFGateState::update()
{
    if (cGameState_mpGame->Replay->isPauseAI() != 0) {
        return;
    }
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE) {
        return;
    }
    if (cGameState_mpGame->AI->CountdownTicksLeft <= 0) {
        runScript(GetHashValue32("StartgateOpen"));
        cUIState* obj = (cUIState*)cGameState_mpGame->UI->mStateStack.findState(GetHashValue32("hud"));
        if (obj != 0) {
            obj->handleEvent(6, 0);
        }
        cAudioInterface::bxAudio()->CountdownGateDrop();
        cAudioInterface::bxAudio()->SetJumpCountdown(0x78);
        gotoNextState();
    }
    int frames = cGameState_mpGame->AI->CountdownTicksLeft;
    float secs = frames / 60;
    if (frames % 60 == 0) {
        cAudioInterface::bxAudio()->CountdownBeep((int)FloorF(secs));
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__12cGFGateStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the gate game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFGateState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__12cGFGateStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the gate game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFGateState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__14cGFRidingStatei);
#ifdef SKIP_ASM
/**
 * Starts the riding game state: lets the AI riders go and hands the game to the back end's racing state.
 *
 * Calls cAI::setAIState on the game's AI (cGameState_mpGame->AI) with 5; unless the race's game mode
 * (newRace.cGameMode) is kGAMEMODE_FREERIDE, sets the AI's ComputerRidersActive to 1 and ComputerActorsActive to 0.
 * Then cBE::setState(1) and, when no replay is playing (Replay state outside 1-9), purges the UI's normal states
 * (cUIStateStack::purgeNormalStates). Slot +0x2C (gainFocus) of cGFRidingState_vtbl.
 */
void cGFRidingState::gainFocus(int)
{
    cGameState_mpGame->AI->setAIState(AIS_Race);
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_FREERIDE) {
        cGame* game = cGameState_mpGame;
        game->AI->ComputerRidersActive = 1;
        game->AI->ComputerActorsActive = 0;
    }
    cBE::setState(1);
    cGame* gs = cGameState_mpGame;
    int n = gs->Replay->State;
    int ok = n != 0 && n < 10;
    if (!ok) {
        gs->UI->mStateStack.purgeNormalStates();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__14cGFRidingStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the riding game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFRidingState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__14cGFRidingStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the riding game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFRidingState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", __18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Constructs the track-start game-flow state (after the inline cGameState constructor): mNextState kGFSM_Riding (the
 * state that follows it), mStartupFlag 0, mPreLoadState cGFTrackStartState::kPreLoad_Done, mPlayFirstTimeBCVideo 0,
 * mPreLoadTicks 0, mCheckTransportEnd 0.
 */
cGFTrackStartState::cGFTrackStartState()
{
    mNextState = kGFSM_Riding;
    mPreLoadState = cGFTrackStartState::kPreLoad_Done;
    mStartupFlag = 0;
    mPlayFirstTimeBCVideo = 0;
    mPreLoadTicks = 0;
    mCheckTransportEnd = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadInit__18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Prepares the track-start preload: resets the replay and NIS list, reloads the track scripts and sets up the
 * AI.
 *
 * Offline at locations 14-16 a first visit (by player 1's rider, getAIIndex) plays the location's intro (sets the
 * audio flags and mPlayFirstTimeBCVideo); otherwise the start sequence is appended to the NIS list.
 */
void cGFTrackStartState::preloadInit()
{
    mPreLoadTicks = 0;
    cGameState_mpGame->Replay->reset();
    ScriptEngine->ResetNISList(keNISList_Main);
    ScriptEngine->PurgeTrack();
    ScriptEngine->AsyncLoadTrack();
    cBE::getBE()->getInterface(0);
    mPlayFirstTimeBCVideo = 0;
    int gamePath = cBENewRaceInterface_newRace.cGamePath;
    cGameState_mpGame->AI->prepareToPurgeComputerRiders();
    cGameState_mpGame->AI->prepareToPurgeComputerActors();
    if (gamePath == 0) {
        int locationId = SSXApp->Game->SectionMan->mBELocationID;
        if (locationId >= 14 && locationId <= 16) {
            cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
            cRider& rider = *cGameState_mpGame->AI->Players[0];
            if (iface->isFirstTimeOnTrack(rider.getAIIndex(), locationId) != 0) {
                cSSXAudio* audio = cAudioInterface::bxAudio();
                audio->mPeakIntroDone = 0;
                audio->mFirstTimeOnPeak = 1;
                audio->mInTransport = 1;
                mPlayFirstTimeBCVideo = 1;
            }
        }
    } else {
        ScriptEngine->AppendStartSequence(keNISStartSituation_InitEvent);
    }
    PC_HOOK(track_intro, &mPlayFirstTimeBCVideo); // PC: online, the backcountry's helicopter opening (pc/net/intro.cpp)
    mPreLoadState = 0;
}
#endif

extern "C" void preloadUpdate__18cGFTrackStartState(cGFTrackStartState* self);

// Declared again in the block below; this first declaration gives the host the retail name.
void cAI_resolveRace(void* p) __asm__("resolveRace__3cAI");

//100%
INCLUDE_ASM("main/gamestate", preloadUpdate__18cGFTrackStartState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the range bounds 6 / 11 as locals `first` / `last` (li + slt instead of slti); plain literals 98.25%.
// Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type).
// Virtual calls in this unit go through these by hand.



// The race (seg/seg_1FBE38 / main/gamemode layout). It is a class with its vtable pointer at 0xCC. The named members
// are cAI's (ai/ai.h) at the same offsets, on the host too: players[] spans cAI's Players, Computers[5] and Actors[5]
// (the host's Players has 6 entries, cAI::kMaxPlayers; the checks after the class).
class cRace {
public:
    char pad_0x0[0x14];
    int ComputerRidersActive;   // 0x14
    char pad_0x18[0x4];
    int f1C;                    // 0x1C frame counter
    char pad_0x20[0x20];
    void* players[cAI::kMaxPlayers + 10]; // 0x40
    char pad_0x70[0xC];
    int numPlayers;             // 0x7C
    int NumberOfComputersAllocated; // 0x80
    int NumberOfActorsAllocated; // 0x84
    char pad_0x88[0x4];
    int ComputerActorsActive;   // 0x8C
    char pad_0x90[0x3C];
    virtual void v01();         // vtable pointer at 0xCC
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05(int);
};

#ifdef HOST
// The view's members where cAI has them (both are polymorphic: clang's layout, the vptr first).
typedef char check_cRace_numPlayers[__builtin_offsetof(cRace, numPlayers)
                                    == __builtin_offsetof(cAI, NumberOfPlayersAllocated) ? 1 : -1];
typedef char check_cRace_ComputerActorsActive[__builtin_offsetof(cRace, ComputerActorsActive)
                                              == __builtin_offsetof(cAI, ComputerActorsActive) ? 1 : -1];
#endif /* HOST */

// The game (cGameState_mpGame_date, also SSXApp_date->game).
struct sGame {
    char pad_0x0[0xC];
    cRace* race;                // 0xC
    void* cache;                // 0x10
    char pad_0x14[0x14];
    int* f28;                   // 0x28
    char pad_0x2C[0x1C];
    char* f48;                  // 0x48 (+0x18: the list for cUIStateStack::purgeNormalStates / func_0039F9D8)
    char pad_0x4C[0x18];
    void* f64;                  // 0x64
    char pad_0x68[0x10];
    char* SectionMan;           // 0x78 (cGame's [P] name)
    char pad_0x7C[0x8];
    void* cameras;              // 0x84
    char pad_0x88[0xC];
    void* f94;                  // 0x94 (the HUD for func_001F36D8 / cBXLoadIndicator::Show)
};

extern sGame* cGameState_mpGame_date __asm__("cGameState_mpGame");

// The game singleton (SSXApp_date).
struct sApp {
    char pad_0x0[0x78];
    void* f78;                  // 0x78
    char pad_0x7C[0x8];
    sGame* game;                // 0x84
    char pad_0x88[0x38];
    cGameModeMan* gm;           // 0xC0
};

extern sApp* SSXApp_date __asm__("SSXApp");

extern "C" void* cBE_getBE();

// PORT: cBE_getInterface__Fv is called with (be, kind) here; bind the 2-arg form to that symbol.
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");

extern "C" cSSXAudio* bxAudio__15cAudioInterface(void);


// PORT: cSSXScriptEngine::ReadyNISList returns tNISList::ReadyList's result (ssxscriptengine defines it void).
extern "C" int ReadyNISList__16cSSXScriptEngine8eNISList(void* self, int i);

extern "C" int setNumberAI__19cBENewRaceInterfaceUi(void* self, int count);

extern "C" void setRiderCharID__21cBENewPlayerInterfaceii(void* player, int i, int id);

extern "C" void setRiderCheatCharID__21cBENewPlayerInterfaceii(void* player, int i, int v);

extern "C" int isReadyToPurgeComputerRiders__3cAI(void* p);

extern "C" int isAILoadedAndReady__3cAI(void* p);

void cAI_resolveRace(void* p);

extern "C" int GetNISListState__16cSSXScriptEngine8eNISList(void* p, int a);

extern "C" void initGameMode__12cGameModeMani(void* gm, int mode);

extern "C" int IsLoadTrackComplete__16cSSXScriptEngine(void* self);
extern "C" void PlayPkTransSong__9cSSXAudio(void* self);
extern "C" void PauseSong__9cMusicSys(void* self);
extern "C" int isReadyToPurgeComputerActors__3cAI(void* p);
extern "C" void cleanupAfterRace__3cAI(void* p);
extern "C" void cleanupActors__3cAI(void* p);
extern "C" void initAIRiders__3cAI(void* p);
extern "C" void loadRiders__3cAI(void* p);
extern "C" void initAIActors__3cAIi(void* self, int n);
extern "C" void initFreeride__3cAI(void* self);

static inline int isOne_235080(int v)
{
    return v == 1;
}

/**
 * Steps the track-start preload: track scripts and intro NIS, wait for the NIS lists, AI riders, loaded
 * check, intro time.
 *
 * Step 2 reinitialises the game mode (except events 6-11), sets the computer riders' characters from the game
 * mode
 * and rebuilds the AI riders and actors; step 3 loads riders until ready. An intro holds the last step for
 * 180
 * frames.
 */
extern "C" void preloadUpdate__18cGFTrackStartState(cGFTrackStartState* self)
{
    self->mPreLoadTicks += 1;
    switch (self->mPreLoadState) {
    case 0: {
        if (IsLoadTrackComplete__16cSSXScriptEngine(ScriptEngine) == 0)
            break;
        ReadyNISList__16cSSXScriptEngine8eNISList(ScriptEngine, 0);
        cSectionMan* sectionMan = (cSectionMan*)SSXApp_date->game->SectionMan;
        int locationId = sectionMan->mBELocationID;
        int range = locationId >= 14 && locationId <= 16;
        if (self->mPlayFirstTimeBCVideo != 0) {
            if (locationId == 14) {
                if (!PC_HOOK_HANDLED(story_movie, locationId)) // PC: no story movie online (pc/net/viewer.cpp)
                    ScriptEngine->AddToNISListByVideoCategory(keNISList_AuxTransition, keNISVideoCategory_WCStart, 3);
                PlayPkTransSong__9cSSXAudio(cAudioInterface::bxAudio());
                cAudioInterface::bxAudio()->PauseSong();
                ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                    keSSXScriptCategory_wcentryfirsttimearrive, 3, false, -1, -1, -1);
                ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                    keSSXScriptCategory_wcentryfirsttimeunload, 3, false, -1, -1, -1);
            } else {
                if (!PC_HOOK_HANDLED(story_movie, locationId)) // PC: no story movie online (pc/net/viewer.cpp)
                    ScriptEngine->AddToNISListByVideoCategory(keNISList_AuxTransition,
                        locationId == 15 ? keNISVideoCategory_FirstTimePeak2 : keNISVideoCategory_FirstTimePeak3, 3);
                ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                    keSSXScriptCategory_wctransporthelibcarrive, 3, false, -1, -1, -1);
                ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                    keSSXScriptCategory_wctransporthelibcunload, 3, false, -1, -1, -1);
            }
            ReadyNISList__16cSSXScriptEngine8eNISList(ScriptEngine, 1);
        } else if (sectionMan->mWaitTransport != 0 && range) {
            ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                keSSXScriptCategory_wctransporthelibcarrive, 3, false, -1, -1, -1);
            ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                keSSXScriptCategory_wctransporthelibcunload, 3, false, -1, -1, -1);
        }
        self->mPreLoadState = 1;
        break;
    }
    case 1: {
        long done = 0;
        if (!isOne_235080(GetNISListState__16cSSXScriptEngine8eNISList(ScriptEngine, 0))) {
            if (!isOne_235080(GetNISListState__16cSSXScriptEngine8eNISList(ScriptEngine, 1)))
                done = 1;
        }
        if (done)
            self->mPreLoadState = 2;
        break;
    }
    case 2: {
        // Modes first..last are already set up; anything else needs initGameMode.
        int first = 6, last = 11;
        if (isReadyToPurgeComputerRiders__3cAI(cGameState_mpGame_date->race) == 0)
            break;
        if (isReadyToPurgeComputerActors__3cAI(cGameState_mpGame_date->race) == 0)
            break;
        cBEInterface* newRace = cBE_getInterface_Fv(cBE_getBE(), 0);
        cBEInterface* newPlayer = cBE_getInterface_Fv(cBE_getBE(), 1);
        cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
        cGameModeMan* gm = SSXApp_date->gm;
        int mode = beRaceDB->cGameEvent;
        if (mode < first || mode > last)
            initGameMode__12cGameModeMani(gm, mode);
        int numAI = gm->iNumberAI - gm->iSimAI;
        int base = cGameState_mpGame_date->race->numPlayers;
        int i = 0;
        setNumberAI__19cBENewRaceInterfaceUi(newRace, numAI);
        {
            newRace->submit();
        }
        for (; i < numAI; i++) {
            setRiderCharID__21cBENewPlayerInterfaceii(newPlayer, i + base, gm->iCharacters[base + i]);
            setRiderCheatCharID__21cBENewPlayerInterfaceii(newPlayer, i + base, gm->iCheatCharacters[base + i]);
        }
        {
            newPlayer->submit();
        }
        cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
        int quick = 0;
        cleanupAfterRace__3cAI(cGameState_mpGame_date->race);
        cleanupActors__3cAI(cGameState_mpGame_date->race);
        if (raceDB->cGameMode == 0)
            quick = raceDB->cGamePath == 0;
        initAIRiders__3cAI(cGameState_mpGame_date->race);
        if (numAI == 0 && quick) {
            if (raceDB->cGameMode == 0)
                initAIActors__3cAIi(cGameState_mpGame_date->race, 0);
            else
                initAIActors__3cAIi(cGameState_mpGame_date->race, 2);
        }
        self->mPreLoadState = 3;
        break;
    }
    case 3: {
        if (isAILoadedAndReady__3cAI(cGameState_mpGame_date->race)) {
            cBE_getInterface_Fv(cBE_getBE(), 0);
            cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
            int gameMode = beRaceDB->cGameMode;
            if (gameMode == 0) {
                cAI_resolveRace(cGameState_mpGame_date->race);
                if (cGameState_mpGame_date->race->NumberOfComputersAllocated > 0)
                    cGameState_mpGame_date->race->ComputerRidersActive = 1;
                if (cGameState_mpGame_date->race->NumberOfActorsAllocated > 0)
                    cGameState_mpGame_date->race->ComputerActorsActive = 1;
            }
            if (gameMode == 5) {
                cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
                if (raceDB->cGamePath == 0)
                    initFreeride__3cAI(cGameState_mpGame_date->race);
            }
            self->mPreLoadState = 4;
        } else {
            loadRiders__3cAI(cGameState_mpGame_date->race);
        }
        break;
    }
    case 4:
        if (self->mPlayFirstTimeBCVideo != 0 && self->mPreLoadTicks < 180)
            break;
        self->mPreLoadState = 5;
        break;
    case 5:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadCancel__18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Cancels the track-start preload: purges the script engine's track and marks the preload as finished.
 *
 * Calls cSSXScriptEngine::PurgeTrack() and cSSXScriptEngine::ResetNISList(ScriptEngine, 1), then sets the preload
 * state (+0x10, On Tour mPreLoadState) to 5, the value cGFTrackStartState::isPreloadComplete() tests.
 */
void cGFTrackStartState::preloadCancel()
{
    ScriptEngine->PurgeTrack();
    ScriptEngine->ResetNISList(keNISList_AuxTransition);
    mPreLoadState = kPreLoad_Done;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", isPreloadComplete__18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Tells whether the track-start preload has finished: its preload state (+0x10) is kPreLoad_Done.
 *
 * @return true when the preload is complete
 */
bool cGFTrackStartState::isPreloadComplete()
{
    return mPreLoadState == kPreLoad_Done;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFTrackStartStatei);
#ifdef SKIP_ASM
static inline int inRange_2355C0(int t)
{
    return t >= 14 && t <= 16;
}

static inline int isMode2_2355C0(cSSXScriptEngine* s)
{
    return s->mPlayingNISList == 2;
}

/**
 * Starts a track: picks the start flow, initialises the missions and global scripts, and plays the start NIS
 * lists.
 *
 * Offline outside locations 14-16 the state goes to step 4; otherwise to step 1. kGAMEMODE_FREERIDE puts the AI in
 * state 3 and disables its countdown flag. A hub (kLOCATIONTYPE_HUB) is recorded as player 1's last hub.
 */
void cGFTrackStartState::gainFocus(int)
{
    mCheckTransportEnd = 0;
    if (ScriptEngine->IsInTransportSequence())
        mCheckTransportEnd = 1;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    ((cBERewardInterface*)cBE::getBE()->getInterface(13))->clearUserAwards();
    cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
    int flag = beRaceDB->cGamePath;
    int mode = beRaceDB->cGameMode;
    if (flag == 0 && !inRange_2355C0(SSXApp->Game->SectionMan->mBELocationID)) {
        mStartupFlag = 0;
        mNextState = 4;
    } else {
        mNextState = 1;
        mStartupFlag = flag == 0;
    }
    PC_HOOK(freeroam_track_start, &mNextState, &mStartupFlag); // PC: a course's free ride starts as the backcountry's
    if (mode == kGAMEMODE_FREERIDE)
        cGameState_mpGame->AI->setAIState(AIS_PreRace);
    cBE::setState(0);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->initMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->runGlobalScripts();
    if (race->getLocationType(race->getLocationID()) == kLOCATIONTYPE_HUB) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        player->setLastHub(0, race->getLocationID());
        player->submit();
    }
    cGameState_mpGame->AI->ComputerRidersActive = mode != kGAMEMODE_FREERIDE;
    SSXApp->Game->LoadIndicator->Hide(0);
    if (flag) {
        mNextState = 1;
        mStartupFlag = 0;
        if (isMode2_2355C0(ScriptEngine)) {
            ScriptEngine->PlayNISList(keNISList_AuxTransition, false, true);
            if (isMode2_2355C0(ScriptEngine))
                ScriptEngine->PlayNISList(keNISList_Main, false, true);
        }
    } else if (mPlayFirstTimeBCVideo) {
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, false);
    }
    cAudioInterface::bxAudio()->ResumeSong();
    cAudioInterface::bxAudio()->StopSpeechForPkTrans();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Waits for the track-start NIS to finish, then moves the game to its next state.
 *
 * While the transport-end check flag (+0x1C, On Tour mCheckTransportEnd) is set and the script engine has left
 * its transport sequence, sets the word at SectionMan + 0x1A4 and clears the flag. Calls
 * cGameState::gotoNextState() once NIS list 1 reports play state 0.
 */
void cGFTrackStartState::update()
{
    if (mCheckTransportEnd != 0 && ScriptEngine->IsInTransportSequence() == 0) {
        SSXApp->Game->SectionMan->m_bTriggerSkySwap = 1;
        mCheckTransportEnd = 0;
    }
    if (ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) == 0) {
        gotoNextState();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__18cGFTrackStartState);
#ifdef SKIP_ASM
static inline int otherSide_235868(cCamera* camera)
{
    return camera->StreamFocusID == 0;
}

/**
 * Finishes the track start: sets up the missions, restarts the replay recording and resets heat flags.
 *
 * Offline it records the location as visited for player 1; kGAMEMODE_TIMECHALLENGE and kGAMEMODE_PNTSCHALLENGE reset
 * the heat in the game mode manager; a split-screen game clears the other view's cache flag.
 */
void cGFTrackStartState::loseFocus()
{
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->purgeMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->setupMissions();
    void* race = cBE::getBE()->getInterface(0);
    cGameState_mpGame->Replay->reset();
    cGameState_mpGame->Replay->startRace();
    mPlayFirstTimeBCVideo = 0;
    cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
    // PC: an imported track's visited bit stays out of the save (pc/tracks)
    if (beRaceDB->cGamePath == 0 && !PC_HOOK_HANDLED(track_save, 3, *getLocation__C19cBENewRaceInterface(race))) {
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        player->setFirstTimeOnTrack(0, 0, *getLocation__C19cBENewRaceInterface(race));
    }
    int gameMode = beRaceDB->cGameMode;
    if (gameMode == kGAMEMODE_TIMECHALLENGE) {
        goto restart;
    }
    if (gameMode == kGAMEMODE_PNTSCHALLENGE) {
    restart:
        SSXApp->GameModeMan->riderCheckpointHit(0, 0);
    }
    cGame* game = SSXApp->Game;
    cGameViewMan* x = game->ViewMan;
    if ((int)x->m_uiNumView == 1) {
        cWorldCache* cache = game->World->m_pWorldCache;
        cache->m_WorldView.m_StreamFocus[otherSide_235868(x->PlayerCamera[0])].m_bActive = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFTrackStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Track-start state: saves its replay data.
 *
 * Writes the base game-state part (cGameState::writeToReplayFrame), then the words at +0x10, +0x14 and +0x18 through the stream's
 * virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFTrackStartState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mPreLoadState, 4);
    stream->write((const char*)&mPlayFirstTimeBCVideo, 4);
    stream->write((const char*)&mPreLoadTicks, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFTrackStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Track-start state: restores its replay data.
 *
 * Reads the base game-state part (cGameState::readFromReplayFrame), then the words at +0x10, +0x14 and +0x18 through the stream's
 * virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFTrackStartState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mPreLoadState, 4);
    stream->read((char*)&mPlayFirstTimeBCVideo, 4);
    stream->read((char*)&mPreLoadTicks, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__16cGFNextHeatStatei);
#ifdef SKIP_ASM
// PORT: cSSXScriptEngine::ReadyNISList returns tNISList::ReadyList's result (ssxscriptengine defines it void).

/**
 * Starts the next heat: restarts the heat and the game, re-picks the computer riders and queues the start
 * sequence.
 *
 * kGAMEMODE_TIMECHALLENGE and kGAMEMODE_PNTSCHALLENGE, and online games, skip straight to NH_DONE. Race mode also plays
 * the transport sequence.
 */
void cGFNextHeatState::gainFocus(int)
{
    cBE::setState(0);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->failActiveLocalMission();
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cGameModeMan* gm = SSXApp->GameModeMan;
    gm->restartHeat();
    SSXApp->Game->partialRestart();
    cBERaceDB* beRaceDB = &cBENewRaceInterface_newRace;
    int gameMode = beRaceDB->cGameMode;
    if (gameMode == kGAMEMODE_TIMECHALLENGE)
        goto bail;
    if (gameMode == kGAMEMODE_PNTSCHALLENGE)
        goto bail;
    if (beRaceDB->cGamePath != 0) {
    bail:
        CurrentNextHeatState = NH_DONE;
        return;
    }
    int n = gm->iNumberAI - gm->iSimAI;
    int base = cGameState_mpGame->AI->NumberOfPlayersAllocated;
    int i = 0;
    race->setNumberAI(n);
    {
        race->submit();
    }
    for (; i < n; i++) {
        player->setRiderCharID(i + base, gm->iCharacters[base + i]);
        player->setRiderCheatCharID(i + base, gm->iCheatCharacters[base + i]);
    }
    {
        player->submit();
    }
    SSXApp->Game->AI->prepareToPurgeComputerRiders();
    if (n >= 2)
        SSXApp->Game->AI->prepareToPurgeComputerActors();
    PlayTransport = 0;
    cBERaceDB* raceDB = &cBENewRaceInterface_newRace;
    if (raceDB->cGameMode == 0) {
        cSSXScriptEngine* sc = ScriptEngine;
        PlayTransport = 1;
        sc->PlayTransportSequence(true, false);
    }
    ScriptEngine->ResetNISList(keNISList_Main);
    ScriptEngine->AppendStartSequence(gm->bIsLastHeat ? keNISStartSituation_LastHeat : keNISStartSituation_NextHeat);
    ScriptEngine->ReadyNISList(keNISList_Main);
    SSXApp->Game->LoadIndicator->Show(3);
    WaitTicks = 0;
    CurrentNextHeatState = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__16cGFNextHeatState);
#ifdef SKIP_ASM
extern "C" t4Vector getEventStartPos__6cRider(void* rider);

/**
 * Steps the next-heat setup: rebuild the AI riders, place the world-cache focus at the first rider, end the
 * transport, continue.
 *
 * Step 2 waits until the focus is 20000 units away, 120 frames have passed and the transport NIS and rider
 * are idle.
 */
void cGFNextHeatState::update()
{
    WaitTicks += 1;
    cBE::getBE()->getInterface(0);
    cGame* game = SSXApp->Game;
    int state = CurrentNextHeatState;
    cWorld* world = game->World;
    int idx = game->ViewMan->PlayerCamera[0]->StreamFocusID == 0;
    switch (state) {
    case NH_PURGING:
        if (game->AI->isReadyToPurgeComputerRiders()) {
            SSXApp->Game->AI->cleanupAfterRace();
            if (cBENewRaceInterface_newRace.iNumberAI >= 2)
                SSXApp->Game->AI->cleanupActors();
            SSXApp->Game->AI->initAIRiders();
            CurrentNextHeatState = NH_LOADINGAI;
        }
        break;
    case NH_LOADINGAI:
        if (game->AI->isAILoadedAndReady()) {
            cAI_resolveRace(SSXApp->Game->AI);
            cGameState_mpGame->AI->ComputerRidersActive = 1;
            world->m_pWorldCache->m_WorldView.m_StreamFocus[idx].m_bActive = 1;
            cRider& rider = *SSXApp->Game->AI->Players[0];
            t4Vector pos = getEventStartPos__6cRider(&rider);
            world->m_pWorldCache->m_WorldView.setFocus(idx, pos, 45000.0f);
            CurrentNextHeatState = NH_READY;
        } else {
            SSXApp->Game->AI->loadRiders();
        }
        break;
    case NH_READY:
        if (PlayTransport != 0) {
            t4Vector focusPos;
            float dist;
            world->m_pWorldCache->m_WorldView.getTestFocus(idx, focusPos, dist);
            if (dist < 20000.0f)
                break;
            if (WaitTicks < 120)
                break;
            if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Loading)
                break;
            cTransitionMan* transitionMan = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
            if (ScriptEngine->IsActiveNISInTransition() != 0)
                break;
            if (transitionMan->IsTransitionPending() != 0)
                break;
            if (transitionMan->mbPlayingTransition != 0)
                break;
            ScriptEngine->EndTransportSequence();
        }
        CurrentNextHeatState = NH_DONE;
        break;
    case NH_DONE:
        gotoNextState();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__16cGFNextHeatState);
#ifdef SKIP_ASM
/**
 * Hides the game's load indicator when the next-heat state loses focus.
 *
 * Calls cBXLoadIndicator::Hide(SSXApp->Game->LoadIndicator, 3).
 */
void cGFNextHeatState::loseFocus()
{
    SSXApp->Game->LoadIndicator->Hide(3);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__16cGFNextHeatStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Next-heat state: saves its replay data.
 *
 * Writes the base game-state part (cGameState::writeToReplayFrame), then the words at +0x10, +0x14 and +0x18 through the stream's
 * virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFNextHeatState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&CurrentNextHeatState, 4);
    stream->write((const char*)&WaitTicks, 4);
    stream->write((const char*)&PlayTransport, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__16cGFNextHeatStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Next-heat state: restores its replay data.
 *
 * Reads the base game-state part (cGameState::readFromReplayFrame), then the words at +0x10, +0x14 and +0x18 through the stream's
 * virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFNextHeatState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&CurrentNextHeatState, 4);
    stream->read((char*)&WaitTicks, 4);
    stream->read((char*)&PlayTransport, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__23cGFSessionTeleportStatei);
#ifdef SKIP_ASM
// cTransitionObj's constructor: the white fade is built by hand, as retail fills its colour after the allocation,
// straight into the constructor's argument (EA's inline tARGB(a, r, g, b), which our tARGB lacks).
void* cTransitionObj_cTransitionObj(void* self) __asm__("__14cTransitionObj");


/**
 * Teleports the rider for a new session: free-ride event 12, a partial restart at the mission start point, a
 * white fade.
 */
void cGFSessionTeleportState::gainFocus(int)
{
    cGameModeMan* gm = SSXApp->GameModeMan;
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->failActiveLocalMission();
    float one = 1.0f;
    gm->initGameMode(0xC);
    cBEMissionInterface* iface = (cBEMissionInterface*)cBE::getBE()->getInterface(10);
    SSXApp->Game->partialRestart();
    SSXApp->Game->AI->Players[0]->putAtStartpoint(iface->nextSessionID, kPATH_START_Session);
    SSXApp->Game->AI->Players[0]->cleanupAfterPutAt(true);
    cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
    cFade_TObj* fade = (cFade_TObj*)cTransitionObj::operator new(sizeof(cFade_TObj));
    tARGB colour;
    colour.A = one;
    colour.R = one;
    colour.G = one;
    colour.B = one;
#if RETAIL_VTABLES
    cTransitionObj_cTransitionObj(fade);
    VPTR_AT(fade, 0) = cFade_TObj_vtbl;
    fade->mColour = colour;
#else
    ::new (fade) cFade_TObj(colour);
#endif /* RETAIL_VTABLES */
    transitionMan->StartTransition(1, 0, fade, 0.0f, 0.0f, one, false, 0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__23cGFSessionTeleportState);
#ifdef SKIP_ASM
/**
 * Updates the session-teleport state with one fixed call on the game object.
 *
 * Calls cGame_setState(SSXApp->Game, 1, 0, 0), which stores 1 and 0 in two game fields (offsets 0x210 and
 * 0x21C) and skips its refresh step.
 */
void cGFSessionTeleportState::update()
{
    SSXApp->Game->setState(1, 0, 0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__23cGFSessionTeleportStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the session-teleport game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFSessionTeleportState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__23cGFSessionTeleportStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the session-teleport game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFSessionTeleportState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", __18cGFUserSelectState);
#ifdef SKIP_ASM
/**
 * Constructs the user-select game-flow state (after the inline cGameState constructor): mNextState kGFSM_Riding (the
 * state that follows it), mStartupFlag 0, mNextLocation 23, mOverlayDone 0, mMode 0.
 */
cGFUserSelectState::cGFUserSelectState()
{
    mNextState = kGFSM_Riding;
    mNextLocation = 23;
    mStartupFlag = 0;
    mOverlayDone = 0;
    mMode = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFUserSelectStatei);
#ifdef SKIP_ASM
// PORT: cSSXScriptEngine::ReadyNISList returns tNISList::ReadyList's result (ssxscriptengine defines it void).

static inline int isOne_6250(int m)
{
    return m == 1;
}

/**
 * Starts the user-select flow (choosing where to go next) and plays its NIS.
 *
 * @param mode  how it was entered (On Tour startupFlag; eUserSelectMode): keUserSelectMode_Lodge the session menu,
 *              keUserSelectMode_TransportPauseMenu a saved target location, keUserSelectMode_Transport or
 *              keUserSelectMode_TransportNoTransitionIn the transport map
 */
void cGFUserSelectState::gainFocus(int mode)
{
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->failActiveLocalMission();
    void* iface = cBE::getBE()->getInterface(0);
    cGameState_mpGame->AI->setAIState(AIS_PreRace);
    cGameState_mpGame->AI->Players[0]->BoostPowerBar = 0.0f;
    mNextLocation = 23;
    mCurrState = US_WAITSTARTNIS;
    mMode = mode;
    mOverlayDone = 0;
    mWaitingForOverlay = 0;
    if (mode == keUserSelectMode_TransportPauseMenu) {
        mOverlayDone = mode;
        cBE::getBE()->getInterface(0);
        mNextLocation = cBENewRaceInterface::mNextLocation;
    }
    if (mNextLocation == *getLocation__C19cBENewRaceInterface(iface))
        SSXApp->Game->partialRestart();
    int curMode = mMode;
    if (curMode == keUserSelectMode_Lodge) {
        ScriptEngine->AddToNISListByScriptCategory(
                keNISList_AuxTransition, keSSXScriptCategory_wclodgearrive, 3, 0, -1, -1, -1);
        ScriptEngine->AddToNISListByScriptCategory(
                keNISList_AuxTransition, keSSXScriptCategory_wclodgeleave, 1, 0, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_AuxTransition);
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, false);
    } else if (curMode >= 0) {
        if (curMode < keUserSelectMode_Num) {
            if (!isOne_6250(curMode))
                ScriptEngine->AddToNISListByScriptCategory(keNISList_AuxTransition,
                                                           keSSXScriptCategory_wctransportstart, 3, 0, -1, -1, -1);
            ReadyNISList__16cSSXScriptEngine8eNISList(ScriptEngine, 1);
            SSXApp->Game->AI->Players[0]->initAlways();
            ScriptEngine->PlayNISList(keNISList_AuxTransition, mMode == keUserSelectMode_Transport, false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__18cGFUserSelectState);
#ifdef SKIP_ASM
static inline void push2_6418()
{
    cPauseState_Stack[++cPauseState_StackIdx] = 2;
    cPauseState_Flags = cPauseState_FlagsTable[2];
}

static inline int atLeast_6418(int n)
{
    return n >= 0x11;
}

static inline int isOne_6418(int m)
{
    return m == 1;
}

static inline void pop_6418()
{
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
}

/**
 * Steps the user-select flow: open the session overlay or transport map, then transport or teleport to the
 * choice.
 *
 * Choosing the current location (outside 14-16) asks the game flow to teleport (0xF); otherwise it plays the
 * transport sequence, then loads the target location (cSectionMan load, mode 7) during it.
 */
void cGFUserSelectState::update()
{
    // Retail builds `flag` as a copy of a register holding 1, then `movn flag, zero, (D != 4)`: a condition the
    //       compiler
    // folded to the constant 1 (a local flag, e.g. a feature toggle). A literal 1 gives a run-time sltiu instead
    //       (96.81).
    int one = 1;
    int ns;
    switch (mCurrState) {
    case US_WAITSTARTNIS: {
        int nisListInfo = ScriptEngine->GetNISListPlayState(keNISList_AuxTransition);
        if (!(nisListInfo == keNISListStatePlay_GoingToNext || nisListInfo == keNISListStatePlay_GoingToStop
              || nisListInfo == keNISListStatePlay_Stopped))
            return;
        int curMode = mMode;
        if (curMode == keUserSelectMode_Lodge) {
            cOVStateManager_triggerOverlay(0x1F);
            push2_6418();
            mOverlayDone = 0;
        } else if (curMode == keUserSelectMode_Transport) {
            int flag = 0;
            if (atLeast_6418(*getLocation__C19cBENewRaceInterface(cBE::getBE()->getInterface(0))))
                flag = one && cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_FREERIDE;
            if (flag)
                cUITemplate_MAP::mMapStyle = 3;
            else
                cUITemplate_MAP::mMapStyle = 4;
            cOVStateManager_triggerOverlay(33);
            push2_6418();
            mOverlayDone = 0;
        }
        ns = US_WAITOVERLAY;
        break;
    }
    case US_WAITOVERLAY: {
        if (mOverlayDone == 0)
            return;
        ScriptEngine->DisallowNISListSkip(0x1E);
        // Read through a plain int pointer: retail reloads the mode after pop_6418's stores (ee-gcc 2.95 lets a
        // direct member load survive stores to scalar globals).
        int* mode = &mMode;
        if (!isOne_6418(*mode))
            pop_6418();
        if (*mode == keUserSelectMode_Lodge) {
            ns = US_WAITLEAVE;
            break;
        }
        {
            int curLocation = *getLocation__C19cBENewRaceInterface(cBE::getBE()->getInterface(0));
            int destLocation = mNextLocation;
            int curInBackcountry = (unsigned)(curLocation - 0xE) < 3;
            int destInBackcountry = (unsigned)(destLocation - 0xE) < 3;
            if (destLocation == curLocation && !destInBackcountry) {
                mCurrState = US_WAITEND;
                ((cBEMissionInterface*)cBE::getBE()->getInterface(10))->nextSessionID = one;
                SSXApp->Game->setState(0xF, 0, 0);
                return;
            }
            if (destInBackcountry && cBENewRaceInterface_newRace.cGamePath == 0)
                mOverlayDone = 0;
            ScriptEngine->PlayTransportSequence(!destInBackcountry && !curInBackcountry, true);
            ns = US_WAITLEAVE;
        }
        break;
    }
    case US_WAITLEAVE:
        if (mMode != keUserSelectMode_Lodge) {
            int nisListInfo = ScriptEngine->GetNISListScriptCategory(keNISList_AuxTransition, 0);
            if (nisListInfo == keSSXScriptCategory_wctransportheliintransitloop
                || nisListInfo == keSSXScriptCategory_wctransportgondolaintransitloop) {
                if (mOverlayDone == 0) {
                    if (mWaitingForOverlay != 0)
                        return;
                    mWaitingForOverlay = one;
                    mOverlayDone = one;
                    return;
                }
                mWaitingForOverlay = 0;
                ((cSectionMan*)(void*)SSXApp->Game->SectionMan)->mWaitTransport = one;
                SSXApp->Game->SectionMan->load(mNextLocation, kSMMode_Default);
                ns = US_WAITEND;
                break;
            }
            if (nisListInfo == keSSXScriptCategory_wctransportheliintransitstart
                || nisListInfo == keSSXScriptCategory_wctransportgondolaintransitstart)
                SSXApp->Game->LoadIndicator->Show(0);
            return;
        }
        gotoNextState();
        ns = US_WAITEND;
        break;
    default:
        return;
    }
    mCurrState = ns;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFUserSelectStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * User-select state: saves its replay data.
 *
 * Writes the base game-state part (cGameState::writeToReplayFrame), then the words at +0x10, +0x14, +0x8 and +0x18 through the stream's
 * virtual slot 1 (write).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFUserSelectState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mCurrState, 4);
    stream->write((const char*)&mMode, 4);
    stream->write((const char*)&mOverlayDone, 4);
    stream->write((const char*)&mNextLocation, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFUserSelectStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * User-select state: restores its replay data.
 *
 * Reads the base game-state part (cGameState::readFromReplayFrame), then the words at +0x10, +0x14, +0x8 and +0x18 through the stream's
 * virtual slot 2 (read).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFUserSelectState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mCurrState, 4);
    stream->read((char*)&mMode, 4);
    stream->read((char*)&mOverlayDone, 4);
    stream->read((char*)&mNextLocation, 4);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", __19cGFSectionLoadState);
#ifdef SKIP_ASM
/**
 * Constructs the section-load game-flow state (after the inline cGameState constructor): mNextState kGFSM_TrackStart
 * (the state that follows it), mStartupFlag 0.
 */
cGFSectionLoadState::cGFSectionLoadState()
{
    mNextState = kGFSM_TrackStart;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__19cGFSectionLoadStatei);
#ifdef SKIP_ASM
/**
 * Starts the section-load game state: back end state 0, replay reset, and on the career path resets each rider's entry.
 *
 * Calls cBE::setState(0) and cReplay::reset on the game's replay; when the race's cGamePath is 0, calls
 * cBENewPlayerInterface::setIsFirstTimeWC(player interface, i, 0) for each of the race's iNumberRiders. Clears the sub-state (+0x10). Slot +0x2C
 * (gainFocus) of cGFSectionLoadState_vtbl.
 */
void cGFSectionLoadState::gainFocus(int)
{
    cBE::setState(0);
    cGameState_mpGame->Replay->reset();
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        int i = 0;
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        for (; i < cBENewRaceInterface_newRace.iNumberRiders; i++) {
            iface->setIsFirstTimeWC(i, 0);
        }
    }
    mSubState = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__19cGFSectionLoadState);
#ifdef SKIP_ASM
/**
 * Steps the section-load game state while the section manager waits for a transport.
 *
 * Does nothing unless the section manager's mWaitTransport (+0x1C8) is set. In kSectionLoad_WaitSection, once the
 * location's section (mBELocationID) is loaded, puts the world view's focus for the inactive view at the first rider's
 * NIS end position (cRider::GetNISEndPosition) with radius 45000 and goes to kSectionLoad_WaitTransport. There it waits
 * until the test focus is at least 20000 away, the first transition manager (cGame::getTransitionMan) is idle and no
 * NIS is in transition, then ends the transport sequence (cSSXScriptEngine::EndTransportSequence), clears
 * mWaitTransport, activates the location in mode 7 (cSectionMan_activate) and goes to kSectionLoad_Done. Slot +0x34
 * (update) of cGFSectionLoadState_vtbl.
 */
void cGFSectionLoadState::update()
{
    cGame* appGame = SSXApp->Game;
    cSectionMan* sectionMan = appGame->SectionMan;
    if (sectionMan->mWaitTransport == 0) {
        return;
    }
    int state = mSubState;
    cWorld* world = appGame->World;
    int idx = appGame->ViewMan->PlayerCamera[0]->StreamFocusID == 0;
    switch (state) {
    case kSectionLoad_WaitSection:
        if (sectionMan->isLoaded(sectionMan->mBELocationID) != 0) {
            cPlayer* aiPlayer = SSXApp->Game->AI->Players[0];
            t4Vector pos = aiPlayer->GetNISEndPosition();
            world->m_pWorldCache->m_WorldView.m_StreamFocus[idx].m_bActive = 1;
            world->m_pWorldCache->m_WorldView.setFocus(idx, pos, 45000.0f);
            mSubState = kSectionLoad_WaitTransport;
        }
        break;
    case kSectionLoad_WaitTransport: {
        t4Vector focusPos;
        float dist;
        world->m_pWorldCache->m_WorldView.getTestFocus(idx, focusPos, dist);
        if (dist < 20000.0f) {
            break;
        }
        cTransitionMan* transitionMan = (cTransitionMan*)SSXApp->Game->getTransitionMan(0);
        if (transitionMan->IsTransitionPending() != 0) {
            break;
        }
        if (transitionMan->mbPlayingTransition != 0) {
            break;
        }
        if (ScriptEngine->IsActiveNISInTransition() != 0) {
            break;
        }
        ScriptEngine->EndTransportSequence();
        sectionMan->mWaitTransport = 0;
        sectionMan->activate(sectionMan->mBELocationID, kSMMode_Default);
        mSubState = kSectionLoad_Done;
        break;
    }
    case kSectionLoad_Done:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__19cGFSectionLoadState);
#ifdef SKIP_ASM
/**
 * Does nothing: the section-load game state's loseFocus (slot +0x3C of cGFSectionLoadState_vtbl).
 */
void cGFSectionLoadState::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__19cGFSectionLoadStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the section-load game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFSectionLoadState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__19cGFSectionLoadStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the section-load game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFSectionLoadState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__21cGFTransportWaitState);
#ifdef SKIP_ASM
/**
 * Ends the transport-wait game state: restarts the game's AI (its virtual restart) in the pre-race state.
 *
 * Slot +0x3C (loseFocus) of cGFTransportWaitState_vtbl.
 */
void cGFTransportWaitState::loseFocus()
{
    cGameState_mpGame->AI->restart(AIS_PreRace);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__21cGFTransportWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the transport-wait game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFTransportWaitState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__21cGFTransportWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the transport-wait game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFTransportWaitState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__16cGFPreEventStatei);
#ifdef SKIP_ASM
struct sMgr_6BB0 {
    char pad0[0x64];
    void* world;    // 0x64
};
struct sApp_6BB0 {
    char pad0[0x84];
    sMgr_6BB0* mgr; // 0x84
};
extern sApp_6BB0* SSXApp_s __asm__("SSXApp");

/**
 * Starts the pre-event game state: opens overlay 2 under pause state 1, unless the online session has failed.
 *
 * Clears the overlay-done flag (+0x8). When cGameComm_mGameComm reports an error it only forces the cut-scene
 * transition to regular mode and calls cBE::setState(0); otherwise it also calls cOVStateManager_gotoOverlay(2) and
 * pushes pause state 1 (cPauseState_Stack[++cPauseState_StackIdx] = 1, cPauseState_Flags = cPauseState_FlagsTable[1]).
 * Slot +0x2C (gainFocus) of cGFPreEventState_vtbl.
 */
void cGFPreEventState::gainFocus(int)
{
    mOverlayDone = 0;
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mError != 0) {
        ((cCutSceneTransitionMan*)SSXApp_s->mgr->world)->ForceToRegularMode();
        cBE::setState(0);
        return;
    }
    cOVStateManager_gotoOverlay(2);
    cPauseState_Stack[++cPauseState_StackIdx] = 1;
    cPauseState_Flags = cPauseState_FlagsTable[1];
    ((cCutSceneTransitionMan*)SSXApp_s->mgr->world)->ForceToRegularMode();
    cBE::setState(0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__16cGFPreEventState);
#ifdef SKIP_ASM
/**
 * Steps the pre-event game state: moves to the next state once the overlay is done (+0x8 is 1), unless the online
 * session has failed.
 *
 * Calls cGameState::gotoNextState. Slot +0x34 (update) of cGFPreEventState_vtbl.
 */
void cGFPreEventState::update()
{
    if (cGameComm_mGameComm == 0 || cGameComm_mGameComm->mError == 0) {
        if (mOverlayDone == true) {
            gotoNextState();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__16cGFPreEventState);
#ifdef SKIP_ASM
extern "C" void ResetGameState__16cGFPreEventState(cGFPreEventState* self);

/**
 * Ends the pre-event game state: pops the pause stack (restoring cPauseState_Flags) and resets the game state with
 * cGFPreEventState::ResetGameState.
 *
 * Slot +0x3C (loseFocus) of cGFPreEventState_vtbl. The pause stack index is not checked.
 */
void cGFPreEventState::loseFocus()
{
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
    ResetGameState();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", ResetGameState__16cGFPreEventState);
#ifdef SKIP_ASM
static inline int isMode4_236CD8()
{
    return cBENewRaceInterface_newRace.cGameMode == 4;
}

/**
 * Resets the race for the event: clears the NIS list, sets the AI back, and resets the audio.
 *
 * Calls cSSXScriptEngine::ResetNISList(ScriptEngine, 0); unless the race's game mode (newRace.cGameMode) is 4, calls
 * the AI's virtual restart with the pre-race state and sets its ComputerRidersActive to 1; then
 * cSSXAudio::ResetAudioVariables on the audio (cAudioInterface::bxAudio).
 */
void cGFPreEventState::ResetGameState()
{
    ScriptEngine->ResetNISList(keNISList_Main);
    cBE::getBE()->getInterface(0);
    if (!isMode4_236CD8()) {
        cGameState_mpGame->AI->restart(AIS_PreRace);
        cGameState_mpGame->AI->ComputerRidersActive = 1;
    }
    cAudioInterface::bxAudio()->ResetAudioVariables();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__16cGFPreEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the pre-event game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPreEventState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__16cGFPreEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the pre-event game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPreEventState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__17cGFPostEventStatei);
#ifdef SKIP_ASM
/**
 * Starts the post-event game state: on the career path resets each rider's entry, clears the NIS list and opens overlay
 * 7.
 *
 * When the race's cGamePath is 0, calls cBENewPlayerInterface::setIsFirstTimeWC(player interface, i, 0) for each rider; then
 * cSSXScriptEngine::ResetNISList(ScriptEngine, 0), clears the overlay-done flag (+0x8) and calls
 * cOVStateManager_gotoOverlay(7). Slot +0x2C (gainFocus) of cGFPostEventState_vtbl.
 */
void cGFPostEventState::gainFocus(int)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == 0) {
        int i = 0;
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        for (; i < cBENewRaceInterface_newRace.iNumberRiders; i++) {
            iface->setIsFirstTimeWC(i, 0);
        }
    }
    ScriptEngine->ResetNISList(keNISList_Main);
    mOverlayDone = 0;
    cOVStateManager_gotoOverlay(7);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__17cGFPostEventState);
#ifdef SKIP_ASM
/**
 * Steps the post-event game state: once the overlay is done (+0x8 is 1) sets the game's state to 14 with
 * cGame_setState(game, 0xE, 2, 0).
 *
 * Slot +0x34 (update) of cGFPostEventState_vtbl.
 */
void cGFPostEventState::update()
{
    if (mOverlayDone == true) {
        SSXApp->Game->setState(0xE, 2, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__17cGFPostEventState);
#ifdef SKIP_ASM
/**
 * Ends the post-event game state: purges the UI's normal states (cUIStateStack::purgeNormalStates on the UI engine's
 * mStateStack, cGameState_mpGame->UI).
 *
 * Slot +0x3C (loseFocus) of cGFPostEventState_vtbl.
 */
void cGFPostEventState::loseFocus()
{
    cGameState_mpGame->UI->mStateStack.purgeNormalStates();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__17cGFPostEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the post-event game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPostEventState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__17cGFPostEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the post-event game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPostEventState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__14cGFPodiumStatei);
#ifdef SKIP_ASM
/**
 * Enters the podium state: calls cSSXAudio::PlayCharTune() on the audio object and turns the AI's computer actors on.
 *
 * cAudioInterface::bxAudio() returns gSSXAudio; the AI's ComputerActorsActive (+0x8C) is set to 1. On Tour's version takes
 * this and a startup flag, which the body does not use.
 */
void cGFPodiumState::gainFocus(int)
{
    cAudioInterface::bxAudio()->PlayCharTune();
    SSXApp->Game->AI->ComputerActorsActive = 1;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__14cGFPodiumState);
#ifdef SKIP_ASM
/**
 * Waits for the podium NIS to end, then moves the game to its next state.
 *
 * Calls cGameState::gotoNextState() once NIS list 0 reports play state keNISListStatePlay_Stopped or
 * keNISListStatePlay_GoingToStop.
 */
void cGFPodiumState::update()
{
    int playState = ScriptEngine->GetNISListPlayState(keNISList_Main);
    int busy = playState != keNISListStatePlay_Stopped && playState != keNISListStatePlay_GoingToStop;
    if (!busy) {
        gotoNextState();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__14cGFPodiumState);
#ifdef SKIP_ASM
/**
 * Leaves the podium state by turning the AI's computer actors off (ComputerActorsActive = 0).
 */
void cGFPodiumState::loseFocus()
{
    SSXApp->Game->AI->ComputerActorsActive = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__14cGFPodiumStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Saves the podium game-flow state into a replay frame: only the base game-state part
 * (cGameState::writeToReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPodiumState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__14cGFPodiumStateP15cReplayFramePtr);
#ifdef SKIP_ASM
/**
 * Restores the podium game-flow state from a replay frame: only the base game-state part
 * (cGameState::readFromReplayFrame).
 *
 * @param stream  the replay frame stream (On Tour cReplayFramePtr)
 */
void cGFPodiumState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__19cGFReplayStartStatei);
#ifdef SKIP_ASM
/**
 * Starts a replay: initialises the missions and global scripts, hides the load indicator and opens the replay
 * overlay (0x11).
 */
void cGFReplayStartState::gainFocus(int)
{
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->initMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->runGlobalScripts();
    SSXApp->Game->LoadIndicator->Hide(0);
    cOVStateManager_triggerOverlay(17);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__19cGFReplayStartState);
#ifdef SKIP_ASM
/**
 * Does nothing: the replay-start state's update has an empty body.
 */
void cGFReplayStartState::update()
{
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__19cGFReplayStartState);
#ifdef SKIP_ASM
/**
 * Leaves the replay-start state by purging the world script missions and setting them up again.
 *
 * Calls cWScriptMan::purgeMissions (On Tour cWScriptMan::purgeMissions) and cWScriptMan::setupMissions() on TheWScriptMan.
 */
void cGFReplayStartState::loseFocus()
{
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->purgeMissions();
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->setupMissions();
}
#endif
