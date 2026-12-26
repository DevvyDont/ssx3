#include "common.h"
#include "vtable.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "be/be.h"
#include "be/beintaggression.h"
#include "be/beintmission.h"
#include "be/beintnetwork.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "bx/bxutil.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "eefpu.h"
#include "fe/bxloadindicator.h"
#include "fe/ovstate.h"
#include "fe/ovstatehud.h"
#include "fe/ovstatemanager.h"
#include "fe/uitemplatemap.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/gameviewman.h"
#include "main/pausestate.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "online/gamecomm.h"
#include "path/pathstarttype.h"
#include "pc_hook.h"
#include "replay/frameptr.h"
#include "replay/replay.h"
#include "scripter/nislist.h"
#include "scripter/ssxscriptcategory.h"
#include "scripter/ssxscriptengine.h"
#include "sound/audiointerface.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "units.h"
#include "visualfx/cutscenetransitionman.h"
#include "visualfx/transitionman.h"
#include "visualfx/transitionobj.h"
#include "vu0.h"
#include "world/world.h"
#include "wscript/wscriptman.h"

// While the riders are flown from one place to another, the new one is loaded this far around them, and the flight goes
// on until this much of it is there (names ours).
static const float kTransportLoadRadius = 45000.0f;
static const float kTransportReadyRadius = 20000.0f;

static inline bool isFreeride()
{
    return cBENewRaceInterface::getGameMode() == kGAMEMODE_FREERIDE;
}

static inline bool isStation(int location)
{
    return location >= kLOCATION_HUB_A;
}

static inline bool isNISListLoaded(eNISList list)
{
    return ScriptEngine->GetNISListState(list) != keNISListState_Loading;
}

//100%
INCLUDE_ASM("main/gamestate", gotoNextState__10cGameState);
#ifdef SKIP_ASM
void cGameState::gotoNextState()
{
    if (mNextState != kGFSM_Null) {
        mpGame->setState(mNextState, mStartupFlag, false);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadNextState__10cGameStatei);
#ifdef SKIP_ASM
void cGameState::preloadNextState(int state)
{
    mpGame->setPreloadState(state);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__10cGameStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGameState::writeToReplayFrame(cReplayFramePtr* stream)
{
    stream->write((const char*)&mNextState, sizeof(mNextState));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__10cGameStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGameState::readFromReplayFrame(cReplayFramePtr* stream)
{
    stream->read((char*)&mNextState, sizeof(mNextState));
}
#endif

// ---- cGFEndState, cGFEndWaitState ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__11cGFEndStatei);
#ifdef SKIP_ASM
void cGFEndState::gainFocus(int)
{
    mpGame->setState(kGFSM_TrackStart, 0, false);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__11cGFEndState);
#ifdef SKIP_ASM
void cGFEndState::loseFocus()
{
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__11cGFEndStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEndState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__11cGFEndStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEndState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__15cGFEndWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEndWaitState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//99.29%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__15cGFEndWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEndWaitState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFFinishlineState: from the finish until the results are shown ----

//100%
INCLUDE_ASM("main/gamestate", __18cGFFinishlineState);
#ifdef SKIP_ASM
cGFFinishlineState::cGFFinishlineState()
{
    mNextState = kGFSM_PostEvent;
    mSubState = kFinishline_Done;
    mStartupFlag = 0;
    mShowEventResultsDelay = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFFinishlineStatei);
#ifdef SKIP_ASM
void cGFFinishlineState::gainFocus(int)
{
    PC_HOOK(net_finish_unpause, cGameState::mpGame); // PC: online, a pause menu open at the end closed (pc/net)
    mpGame->Replay->endReplay();
    mpGame->UI->mStateStack.purgeNormalStates();
    ScriptEngine->ResetNISList(keNISList_Main);
    mSubState = kFinishline_WaitStop;
    mShowEventResultsDelay = 3 * 60;
    SSXApp->Game->LoadIndicator->Show(cBXLoadIndicator::keLoadIndicator_FinishLine);
    cGameComm* gameComm = cGameComm_mGameComm;
    if (gameComm != 0) {
        gameComm->stopSyncInput();
        gameComm->mAtFinishLine = true;
    }
}
#endif
// PORT: update's `static const float kVelocityStopThresholdCPS = kph2cps(10.0f)` and its guard, by the names retail's
// data has here.
extern const float cGFFinishlineState_update_kVelocityStopThresholdCPS;
extern int cGFFinishlineState_update_initFlag;

//100%
INCLUDE_ASM("main/gamestate", update__18cGFFinishlineState);
#ifdef SKIP_ASM
// Shows the results after a moment. When the players have stopped, plays the end of the event, or the podium's.
void cGFFinishlineState::update()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (mShowEventResultsDelay != 0) {
        if (--mShowEventResultsDelay == 0 && !SSXApp->Game->Replay->isPlayback()) {
            cOVStateManager::triggerFinishOverlay();
            if (mSubState != kFinishline_Done) {
                cUIState* finishState = SSXApp->Game->UI->mStateStack.findState(GetHashValue32("finishov"));
                if (finishState != 0) {
                    finishState->handleEvent(0, 0);
                }
            }
        }
    }
    switch (mSubState) {
    case kFinishline_WaitStop: {
        cGameModeMan* pGameModeManager = SSXApp->GameModeMan;
        cAI* pAI = SSXApp->Game->AI;
        int numPlayers = pAI->getNumPlayers();
        if (!cGameModeMan::bDidNotFinish[0]) {
            for (int i = 0; i < numPlayers; i++) {
                if (!cGFFinishlineState_update_initFlag) {
                    *(float*)&cGFFinishlineState_update_kVelocityStopThresholdCPS = kph2cps(10.0f);
                    cGFFinishlineState_update_initFlag = 1;
                }
                if (PC_HOOK_HANDLED(net_leaver_coasts, i)) // PC: online, a gone player's rider (pc/net/leaver.cpp)
                    continue;
                if (Vec4Length(*pAI->getPlayer(i)->getVelocity())
                    > cGFFinishlineState_update_kVelocityStopThresholdCPS) {
                    return;
                }
            }
        }
        bool isWaitingForResults =
            !isFreeride() && pGameModeManager->bIsLastHeat && !pGameModeManager->bAreResultsLocked;
        if (isWaitingForResults) {
            return;
        }
        ScriptEngine->ResetNISList(keNISList_Main);
        ScriptEngine->AppendEndEventSequence();
        ScriptEngine->ReadyNISList(keNISList_Main);
        if (ScriptEngine->GetNISListLength(keNISList_Main) > 0) {
            mNextState = kGFSM_Podium;
        }
        if (cBENewRaceInterface::getGameMode() == kGAMEMODE_RACE) {
            cBEAggressionInterface_getThis()->regressAggression();
        }
        mSubState = kFinishline_WaitNIS;
        break;
    }
    case kFinishline_WaitNIS: {
        if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Loading) {
            break;
        }
        cUIState* finishState = SSXApp->Game->UI->mStateStack.findState(GetHashValue32("finishov"));
        if (finishState != 0) {
            finishState->handleEvent(1, 0);
        }
        SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_FinishLine);
        mSubState = kFinishline_Done;
        break;
    }
    case kFinishline_Done:
        if (cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT
            && cBENewRaceInterface::getGameMode() == kGAMEMODE_FREERIDE) {
            gotoNextState();
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__18cGFFinishlineState);
#ifdef SKIP_ASM
void cGFFinishlineState::loseFocus()
{
    int numView = SSXApp->Game->ViewMan->getNumView();
    for (int i = 0; i < numView; i++) {
        SSXApp->Game->ViewMan->getView(i)->ChaseController->switchCamera_EndPostRace();
    }
    mSubState = kFinishline_Done;
    ScriptEngine->PlayNISList(keNISList_Main, true, false);
    ScriptEngine->DisallowNISListSkip(1);
    mNextState = kGFSM_PostEvent;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFFinishlineStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFFinishlineState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mSubState, sizeof(mSubState));
    stream->write((const char*)&mShowEventResultsDelay, sizeof(mShowEventResultsDelay));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFFinishlineStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFFinishlineState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mSubState, sizeof(mSubState));
    stream->read((char*)&mShowEventResultsDelay, sizeof(mShowEventResultsDelay));
}
#endif

// ---- cGFEventStartState: the event's riders and opening scenes ----

//100%
INCLUDE_ASM("main/gamestate", __18cGFEventStartState);
#ifdef SKIP_ASM
cGFEventStartState::cGFEventStartState()
{
    mNextState = kGFSM_PreEvent;
    mSubState = keEventStartSubState_Complete;
    mStartupFlag = 0;
    mPurgeCPURiders = false;
    mHasTransitionNIS = false;
    mOverlayDone = false;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFEventStartStatei);
#ifdef SKIP_ASM
void cGFEventStartState::gainFocus(int startupFlag)
{
    int i = 0;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    mpGame->AI->setAIState(AIS_PreRace);
    SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_Section);
    cBE::setState(0);
    cGameModeMan* pGM = SSXApp->GameModeMan;
    mpGame->Replay->reset();
    int numAI = pGM->iNumberAI - pGM->iSimAI;
    int numHumans = mpGame->AI->getNumPlayers();
    newRace->setNumberAI(numAI);
    newRace->submit();
    for (; i < numAI; i++) {
        newPlayer->setRiderCharID(i + numHumans, pGM->iCharacters[numHumans + i]);
        newPlayer->setRiderCheatCharID(i + numHumans, pGM->iCheatCharacters[numHumans + i]);
    }
    newPlayer->submit();
    switch (startupFlag) {
    case keStartUpFlag_QuickEvent:
        break;
    case keStartUpFlag_Restart:
        ScriptEngine->ResetNISList(keNISList_Main);
        ScriptEngine->AppendStartSequence(keNISStartSituation_RestartEvent);
        ScriptEngine->ReadyNISList(keNISList_Main);
        break;
    case keStartUpFlag_WCEventEntry:
        if (!isFreeride()) {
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
void cGFEventStartState::update()
{
    // The scenes wait for the riders.
    if (mSubState < keEventStartSubState_WaitNIS) {
        SSXApp->Game->LoadIndicator->Show(cBXLoadIndicator::keLoadIndicator_Event);
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_GoingToNext)
            ScriptEngine->PauseNISList(keNISList_Main, true);
    } else {
        if (ScriptEngine->GetNISListPlayState(keNISList_Main) == keNISListStatePlay_Paused)
            ScriptEngine->PauseNISList(keNISList_Main, false);
        SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_Event);
    }
    switch (mSubState) {
    case keEventStartSubState_WaitNISTransition:
        if (!ScriptEngine->IsActiveNISInTransition())
            mSubState = keEventStartSubState_SetupEvent;
        break;
    case keEventStartSubState_SetupEvent: {
        cBE::getBE()->getInterface(kInt_Newrace);
        ReadyEvent();
        int gameMode = cBENewRaceInterface::getGameMode();
        int gamePath = cBENewRaceInterface::getGamePath();
        int gameEvent = cBENewRaceInterface::getGameEvent();
        if (gameMode == kGAMEMODE_FREERIDE
            || (gameMode == kGAMEMODE_TIMECHALLENGE && gameEvent != kGAMEEVENT_RIVALTIME)
            || (gameMode == kGAMEMODE_PNTSCHALLENGE && gameEvent != kGAMEEVENT_RIVALPOINTS)) {
            mpGame->AI->prepareToPurgeComputerRiders();
            mpGame->AI->prepareToPurgeComputerActors();
            mPurgeCPURiders = true;
        } else if (gamePath == kGAMEPATH_WORLDCIRCUIT) {
            mpGame->AI->initAIRiders();
            if (mpGame->AI->getNumComputers() == 0) {
                if (gameMode == kGAMEMODE_RACE)
                    mpGame->AI->initAIActors(0);
                else
                    mpGame->AI->initAIActors(2);
            }
            mpGame->AI->setComputerActorsActive(false);
        }
        mpGame->AI->setRaceRankType(AI_RR_None);
        if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_RACE)
            mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
        else if (gameMode != kGAMEMODE_FREERIDE)
            mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
        mSubState = keEventStartSubState_WaitLoading;
        break;
    }
    case keEventStartSubState_WaitLoading:
        if (!mpGame->AI->isAILoadedAndReady())
            mpGame->AI->loadRiders();
        else
            mSubState = keEventStartSubState_WaitNIS;
        break;
    case keEventStartSubState_WaitNIS: {
        if (ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) != keNISListStatePlay_Stopped)
            break;
        if (mpGame->AI->getNumActors() > 0)
            mpGame->AI->setComputerActorsActive(true);
        if (mpGame->AI->getNumComputers() > 0)
            mpGame->AI->setComputerRidersActive(true);
        if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Ready) {
            ScriptEngine->PlayNISList(keNISList_Main, !mHasTransitionNIS, true);
            break;
        }
        int mainNISListPlayState = ScriptEngine->GetNISListPlayState(keNISList_Main);
        int currPlayScriptCat = ScriptEngine->GetNISListScriptCategory(keNISList_Main, 0);
        bool isIntroPlaying = mainNISListPlayState != keNISListStatePlay_Stopped
                              && currPlayScriptCat != keSSXScriptCategory_wcracestartframe;
        if (isIntroPlaying)
            break;
        cBE::getBE()->getInterface(kInt_Newrace);
        if (cBENewRaceInterface::getGameMode() != kGAMEMODE_FREERIDE) {
            mpGame->AI->resolveRace();
            if (mpGame->AI->getNumComputers() > 0)
                mpGame->AI->setComputerRidersActive(true);
        }
        if (mPurgeCPURiders) {
            if (!mpGame->AI->isReadyToPurgeComputerRiders())
                break;
            if (!mpGame->AI->isReadyToPurgeComputerActors())
                break;
            mpGame->AI->cleanupAfterRace();
            mpGame->AI->cleanupActors();
            mPurgeCPURiders = false;
        }
        mSubState = keEventStartSubState_Complete;
        gotoNextState();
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
void cGFEventStartState::loseFocus()
{
    ScriptEngine->ResetNISList(keNISList_AuxTransition);
    cBE::getBE()->getInterface(kInt_Newrace);
    int gameMode = cBENewRaceInterface::getGameMode();
    if (gameMode == kGAMEMODE_RACE) {
        mpGame->AI->initAIRiders();
        mpGame->AI->resolveRace();
    } else {
        mpGame->AI->initFreeride();
        mpGame->Replay->startRace();
    }
    if (gameMode != kGAMEMODE_FREERIDE) {
        mpGame->AI->restart(AIS_PreRace);
        mpGame->AI->setComputerRidersActive(true);
    }
    mpGame->AI->setRaceRankType(AI_RR_None);
    if (gameMode == kGAMEMODE_TIMECHALLENGE || gameMode == kGAMEMODE_RACE)
        mpGame->AI->setRaceRankType(AI_RR_DistToFinish);
    else if (gameMode != kGAMEMODE_FREERIDE)
        mpGame->AI->setRaceRankType(AI_RR_TotalPoints);
    cWScriptMan::TheWScriptMan->purgeMissions();
    cWScriptMan::TheWScriptMan->setupMissions();
    mpGame->AI->setComputerActorsActive(false);
    mpGame->AI->setAIState(AIS_PreRace);
    cBE::setState(1);
    mpGame->AI->updateAnimation();
    if (cBENewRaceInterface::getGamePath() != kGAMEPATH_WORLDCIRCUIT)
        cBEAggressionInterface_getThis()->regressAggression();
    mHasTransitionNIS = false;
    if (SSXApp->Game->ViewMan->getNumView() == cGameViewMan::kOneView) {
        // The transport used the other one.
        SSXApp->Game->World->enableStreamFocus(
            SSXApp->Game->ViewMan->getView(0)->StreamFocusID == kStreamFocus_0 ? kStreamFocus_1 : kStreamFocus_0,
                false);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", ReadyEvent__18cGFEventStartState);
#ifdef SKIP_ASM
void cGFEventStartState::ReadyEvent()
{
    if (!ScriptEngine->IsNISActive()) {
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, true);
    }
    if (!ScriptEngine->IsNISActive()) {
        ScriptEngine->PlayNISList(keNISList_Main, true, true);
    }
    mHasTransitionNIS = false;
    if (ScriptEngine->mPlayingNISList == keNISList_AuxTransition) {
        mHasTransitionNIS = true;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFEventStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEventStartState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mPurgeCPURiders, sizeof(mPurgeCPURiders));
    stream->write((const char*)&mHasTransitionNIS, sizeof(mHasTransitionNIS));
    stream->write((const char*)&mSubState, sizeof(mSubState));
    stream->write((const char*)&mOverlayDone, sizeof(mOverlayDone));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFEventStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFEventStartState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mPurgeCPURiders, sizeof(mPurgeCPURiders));
    stream->read((char*)&mHasTransitionNIS, sizeof(mHasTransitionNIS));
    stream->read((char*)&mSubState, sizeof(mSubState));
    stream->read((char*)&mOverlayDone, sizeof(mOverlayDone));
}
#endif

// ---- cGFGateState: the start gate's countdown ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__12cGFGateStatei);
#ifdef SKIP_ASM
void cGFGateState::gainFocus(int)
{
    mpGame->AI->setComputerActorsActive(false);
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->gameStartGate();
    }
    cBE::setState(0);
    SSXApp->BE->getInterface(kInt_Network);
    if (cBENetworkInterface::getIsNetworkGame()) {
        mpGame->resetWorld();
    }
    mpGame->Replay->reset();
    mpGame->Replay->startRace();
    cBE::getBE()->getInterface(kInt_Newrace);
    int mode = cBENewRaceInterface::getGameMode();
    // PC: a sit-down start's countdown in a mode with no gate (pc/sitstart.cpp)
    if (mode >= kGAMEMODE_FREERIDE && mode <= kGAMEMODE_PNTSCHALLENGE && !PC_HOOK_HANDLED(gate_countdown, mode)) {
        PC_HOOK(freeride_start, mode); // PC: a standalone free ride's run starts (pc/tracks/freeride.cpp)
        gotoNextState();
        return;
    }
    mpGame->AI->setAIState(AIS_Countdown);
    cAudioInterface::bxAudio()->CountdownStart();
    if (!PC_HOOK_HANDLED(countdown_beep, 3)) // PC: a drop-in start's gate has no first beep (pc/net/dropin.cpp)
        cAudioInterface::bxAudio()->CountdownBeep(3);
    runScript(GetHashValue32("StartlightBegin"));
    mpGame->UI->mStateStack.purgeNormalStates();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", runScript__12cGFGateStateUi);
#ifdef SKIP_ASM
// Runs a script of the course's section of the world, if it has it.
void cGFGateState::runScript(unsigned int hashID)
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cSectionMan* sectionMan = SSXApp->Game->SectionMan;
    int sectionID = sectionMan->getWorldSectionIDFromBELocationID(newRace->getLocation()->locationID);
    if (cWScriptMan::TheWScriptMan->isFunc(sectionID, hashID)) {
        cWScriptMan::TheWScriptMan->runFunc(sectionID, hashID);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__12cGFGateState);
#ifdef SKIP_ASM
void cGFGateState::update()
{
    if (mpGame->Replay->isPauseAI()) {
        return;
    }
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGameMode() == kGAMEMODE_FREERIDE) {
        return;
    }
    if (mpGame->AI->getCountdownTicksLeft() <= 0) {
        runScript(GetHashValue32("StartgateOpen"));
        cUIState* hudState = mpGame->UI->mStateStack.findState(GetHashValue32("hud"));
        if (hudState != 0) {
            hudState->handleEvent(cOVStateHUD1P::HUD_COUNTDOWNGO, 0);
        }
        cAudioInterface::bxAudio()->CountdownGateDrop();
        cAudioInterface::bxAudio()->SetJumpCountdown(2 * 60);
        gotoNextState();
    }
    int ticks = mpGame->AI->getCountdownTicksLeft();
    float seconds = ticks / 60;
    if (ticks % 60 == 0) {
        cAudioInterface::bxAudio()->CountdownBeep((int)FloorF(seconds));
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__12cGFGateStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFGateState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__12cGFGateStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFGateState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFRidingState: the event itself ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__14cGFRidingStatei);
#ifdef SKIP_ASM
void cGFRidingState::gainFocus(int)
{
    mpGame->AI->setAIState(AIS_Race);
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGameMode() != kGAMEMODE_FREERIDE) {
        mpGame->AI->setComputerRidersActive(true);
        mpGame->AI->setComputerActorsActive(false);
    }
    cBE::setState(1);
    if (!mpGame->Replay->isPlayback()) {
        mpGame->UI->mStateStack.purgeNormalStates();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__14cGFRidingStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFRidingState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__14cGFRidingStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFRidingState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFTrackStartState: a place's first moment, prepared (preload) while the last state still runs ----

//100%
INCLUDE_ASM("main/gamestate", __18cGFTrackStartState);
#ifdef SKIP_ASM
cGFTrackStartState::cGFTrackStartState()
{
    mNextState = kGFSM_Riding;
    mPreLoadState = kPreLoad_Done;
    mStartupFlag = 0;
    mPlayFirstTimeBCVideo = false;
    mPreLoadTicks = 0;
    mCheckTransportEnd = false;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadInit__18cGFTrackStartState);
#ifdef SKIP_ASM
void cGFTrackStartState::preloadInit()
{
    mPreLoadTicks = 0;
    mpGame->Replay->reset();
    ScriptEngine->ResetNISList(keNISList_Main);
    ScriptEngine->PurgeTrack();
    ScriptEngine->AsyncLoadTrack();
    cBE::getBE()->getInterface(kInt_Newrace);
    mPlayFirstTimeBCVideo = false;
    int gamePath = cBENewRaceInterface::getGamePath();
    mpGame->AI->prepareToPurgeComputerRiders();
    mpGame->AI->prepareToPurgeComputerActors();
    if (gamePath == kGAMEPATH_WORLDCIRCUIT) {
        int loadLocation = SSXApp->Game->SectionMan->getLocationID();
        if (loadLocation >= kLOCATION_ABC1 && loadLocation <= kLOCATION_EBC3) {
            cBENewPlayerInterface* pIntPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
            if (pIntPlayer->isFirstTimeOnTrack(mpGame->AI->getPlayer(0)->getAIIndex(), loadLocation)) {
                cSSXAudio* audio = cAudioInterface::bxAudio();
                audio->mPeakIntroDone = false;
                audio->mFirstTimeOnPeak = true;
                audio->mInTransport = true;
                mPlayFirstTimeBCVideo = true;
            }
        }
    } else {
        ScriptEngine->AppendStartSequence(keNISStartSituation_InitEvent);
    }
    PC_HOOK(track_intro, &mPlayFirstTimeBCVideo); // PC: online, the backcountry's helicopter opening (pc/net/intro.cpp)
    mPreLoadState = kPreLoad_TrackScripts;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadUpdate__18cGFTrackStartState);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cGFTrackStartState::preloadUpdate()
{
    mPreLoadTicks++;
    switch (mPreLoadState) {
    case kPreLoad_TrackScripts: {
        if (!ScriptEngine->IsLoadTrackComplete())
            break;
        ScriptEngine->ReadyNISList(keNISList_Main);
        cSectionMan* pSectionMan = SSXApp->Game->SectionMan;
        int loadLocation = pSectionMan->getLocationID();
        bool isBackCountry = loadLocation >= kLOCATION_ABC1 && loadLocation <= kLOCATION_EBC3;
        if (mPlayFirstTimeBCVideo) {
            // A peak's first time: its movie, then the ride there.
            if (loadLocation == kLOCATION_ABC1) {
                if (!PC_HOOK_HANDLED(story_movie, loadLocation)) // PC: no story movie online (pc/net/viewer.cpp)
                    ScriptEngine->AddToNISListByVideoCategory(keNISList_AuxTransition, keNISVideoCategory_WCStart, 3);
                cAudioInterface::bxAudio()->PlayPkTransSong();
                cAudioInterface::bxAudio()->PauseSong();
                ScriptEngine->AddToNISListByScriptCategory(
                    keNISList_AuxTransition, keSSXScriptCategory_wcentryfirsttimearrive, 3, false, -1, -1, -1);
                ScriptEngine->AddToNISListByScriptCategory(
                    keNISList_AuxTransition, keSSXScriptCategory_wcentryfirsttimeunload, 3, false, -1, -1, -1);
            } else {
                if (!PC_HOOK_HANDLED(story_movie, loadLocation)) // PC: no story movie online (pc/net/viewer.cpp)
                    ScriptEngine->AddToNISListByVideoCategory(
                        keNISList_AuxTransition,
                        loadLocation == kLOCATION_DBC2 ? keNISVideoCategory_FirstTimePeak2
                                                       : keNISVideoCategory_FirstTimePeak3, 3);
                ScriptEngine->AddToNISListByScriptCategory(
                    keNISList_AuxTransition, keSSXScriptCategory_wctransporthelibcarrive, 3, false, -1, -1, -1);
                ScriptEngine->AddToNISListByScriptCategory(
                    keNISList_AuxTransition, keSSXScriptCategory_wctransporthelibcunload, 3, false, -1, -1, -1);
            }
            ScriptEngine->ReadyNISList(keNISList_AuxTransition);
        } else if (pSectionMan->iswaitingtransport() && isBackCountry) {
            ScriptEngine->AddToNISListByScriptCategory(
                keNISList_AuxTransition, keSSXScriptCategory_wctransporthelibcarrive, 3, false, -1, -1, -1);
            ScriptEngine->AddToNISListByScriptCategory(
                keNISList_AuxTransition, keSSXScriptCategory_wctransporthelibcunload, 3, false, -1, -1, -1);
        }
        mPreLoadState = kPreLoad_WaitNIS;
        break;
    }
    case kPreLoad_WaitNIS: {
        // (a long: retail tests 64 bits)
        long areListsLoaded = isNISListLoaded(keNISList_Main) && isNISListLoaded(keNISList_AuxTransition);
        if (areListsLoaded)
            mPreLoadState = kPreLoad_InitRiders;
        break;
    }
    case kPreLoad_InitRiders: {
        // FAKEMATCH: the limit in a variable, up here. Written in the condition, the compiler tests `< 12` instead.
        int lastPeakEvent = kGAMEEVENT_POINTS_PEAK3;
        if (!mpGame->AI->isReadyToPurgeComputerRiders())
            break;
        if (!mpGame->AI->isReadyToPurgeComputerActors())
            break;
        cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cGameModeMan* pGM = SSXApp->GameModeMan;
        // A peak challenge has set its mode up already.
        if (cBENewRaceInterface::getGameEvent() < kGAMEEVENT_TIME_PEAK1
            || cBENewRaceInterface::getGameEvent() > lastPeakEvent)
            pGM->initGameMode(cBENewRaceInterface::getGameEvent());
        int numAI = pGM->iNumberAI - pGM->iSimAI;
        int numHumans = mpGame->AI->getNumPlayers();
        newRace->setNumberAI(numAI);
        newRace->submit();
        for (int i = 0; i < numAI; i++) {
            newPlayer->setRiderCharID(i + numHumans, pGM->iCharacters[numHumans + i]);
            newPlayer->setRiderCheatCharID(i + numHumans, pGM->iCheatCharacters[numHumans + i]);
        }
        newPlayer->submit();
        mpGame->AI->cleanupAfterRace();
        mpGame->AI->cleanupActors();
        bool isActorRequired = cBENewRaceInterface::getGameMode() == kGAMEMODE_RACE
                               && cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT;
        mpGame->AI->initAIRiders();
        if (numAI == 0 && isActorRequired) {
            if (cBENewRaceInterface::getGameMode() == kGAMEMODE_RACE)
                mpGame->AI->initAIActors(0);
            else
                mpGame->AI->initAIActors(2);
        }
        mPreLoadState = kPreLoad_LoadRiders;
        break;
    }
    case kPreLoad_LoadRiders:
        if (mpGame->AI->isAILoadedAndReady()) {
            cBE::getBE()->getInterface(kInt_Newrace);
            int gameMode = cBENewRaceInterface::getGameMode();
            if (gameMode == kGAMEMODE_RACE) {
                mpGame->AI->resolveRace();
                if (mpGame->AI->getNumComputers() > 0)
                    mpGame->AI->setComputerRidersActive(true);
                if (mpGame->AI->getNumActors() > 0)
                    mpGame->AI->setComputerActorsActive(true);
            }
            if (gameMode == kGAMEMODE_TIMECHALLENGE
                && cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT)
                mpGame->AI->initFreeride();
            mPreLoadState = kPreLoad_Intro;
        } else {
            mpGame->AI->loadRiders();
        }
        break;
    case kPreLoad_Intro:
        if (mPlayFirstTimeBCVideo && mPreLoadTicks < 3 * 60)
            break;
        mPreLoadState = kPreLoad_Done;
        break;
    case kPreLoad_Done:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", preloadCancel__18cGFTrackStartState);
#ifdef SKIP_ASM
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
bool cGFTrackStartState::isPreloadComplete()
{
    return mPreLoadState == kPreLoad_Done;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFTrackStartStatei);
#ifdef SKIP_ASM
void cGFTrackStartState::gainFocus(int)
{
    mCheckTransportEnd = false;
    if (ScriptEngine->IsInTransportSequence())
        mCheckTransportEnd = true;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    ((cBERewardInterface*)cBE::getBE()->getInterface(kInt_Reward))->clearUserAwards();
    int gamePath = cBENewRaceInterface::getGamePath();
    int gameMode = cBENewRaceInterface::getGameMode();
    // On the career's mountain one rides on; an event, or a backcountry, starts at its gate.
    if (gamePath == kGAMEPATH_WORLDCIRCUIT && !SSXApp->Game->SectionMan->isBackCountry()) {
        mStartupFlag = 0;
        mNextState = kGFSM_Riding;
    } else {
        mNextState = kGFSM_EventStart;
        mStartupFlag = gamePath == kGAMEPATH_WORLDCIRCUIT;
    }
    PC_HOOK(freeroam_track_start, &mNextState, &mStartupFlag); // PC: a course's free ride starts as the backcountry's
    if (gameMode == kGAMEMODE_FREERIDE)
        mpGame->AI->setAIState(AIS_PreRace);
    cBE::setState(0);
    cWScriptMan::TheWScriptMan->initMissions();
    cWScriptMan::TheWScriptMan->runGlobalScripts();
    if (newRace->getLocationType(newRace->getLocationID()) == kLOCATIONTYPE_HUB) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        newPlayer->setLastHub(0, newRace->getLocationID());
        newPlayer->submit();
    }
    mpGame->AI->setComputerRidersActive(gameMode != kGAMEMODE_FREERIDE);
    SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_Section);
    if (gamePath != kGAMEPATH_WORLDCIRCUIT) {
        mNextState = kGFSM_EventStart;
        mStartupFlag = 0;
        if (!ScriptEngine->IsNISActive()) {
            ScriptEngine->PlayNISList(keNISList_AuxTransition, false, true);
            if (!ScriptEngine->IsNISActive())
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
void cGFTrackStartState::update()
{
    if (mCheckTransportEnd && !ScriptEngine->IsInTransportSequence()) {
        SSXApp->Game->SectionMan->tiggerskyswap();
        mCheckTransportEnd = false;
    }
    if (ScriptEngine->GetNISListPlayState(keNISList_AuxTransition) == keNISListStatePlay_Stopped) {
        gotoNextState();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__18cGFTrackStartState);
#ifdef SKIP_ASM
void cGFTrackStartState::loseFocus()
{
    cWScriptMan::TheWScriptMan->purgeMissions();
    cWScriptMan::TheWScriptMan->setupMissions();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    mpGame->Replay->reset();
    mpGame->Replay->startRace();
    mPlayFirstTimeBCVideo = false;
    // PC: an imported track's visited bit stays out of the save (pc/tracks)
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT
        && !PC_HOOK_HANDLED(track_save, 3, newRace->getLocation()->locationID)) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        newPlayer->setFirstTimeOnTrack(false, 0, newRace->getLocation()->locationID);
    }
    // The first checkpoint starts a peak challenge's clock.
    if (cBENewRaceInterface::getGameMode() == kGAMEMODE_TIMECHALLENGE
        || cBENewRaceInterface::getGameMode() == kGAMEMODE_PNTSCHALLENGE) {
        SSXApp->GameModeMan->riderCheckpointHit(0, 0);
    }
    if (SSXApp->Game->ViewMan->getNumView() == cGameViewMan::kOneView) {
        // The transport used the other one.
        SSXApp->Game->World->enableStreamFocus(
            SSXApp->Game->ViewMan->getView(0)->StreamFocusID == kStreamFocus_0 ? kStreamFocus_1 : kStreamFocus_0,
                false);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFTrackStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFTrackStartState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mPreLoadState, sizeof(mPreLoadState));
    stream->write((const char*)&mPlayFirstTimeBCVideo, sizeof(mPlayFirstTimeBCVideo));
    stream->write((const char*)&mPreLoadTicks, sizeof(mPreLoadTicks));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFTrackStartStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFTrackStartState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mPreLoadState, sizeof(mPreLoadState));
    stream->read((char*)&mPlayFirstTimeBCVideo, sizeof(mPlayFirstTimeBCVideo));
    stream->read((char*)&mPreLoadTicks, sizeof(mPreLoadTicks));
}
#endif

// ---- cGFNextHeatState: from one heat of an event to the next ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__16cGFNextHeatStatei);
#ifdef SKIP_ASM
void cGFNextHeatState::gainFocus(int)
{
    cBE::setState(0);
    cWScriptMan::TheWScriptMan->failActiveLocalMission();
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cGameModeMan* pGM = SSXApp->GameModeMan;
    pGM->restartHeat();
    SSXApp->Game->partialRestart();
    if (cBENewRaceInterface::getGameMode() == kGAMEMODE_TIMECHALLENGE
        || cBENewRaceInterface::getGameMode() == kGAMEMODE_PNTSCHALLENGE
        || cBENewRaceInterface::getGamePath() != kGAMEPATH_WORLDCIRCUIT) {
        CurrentNextHeatState = NH_DONE;
        return;
    }
    // The next heat's opponents.
    int numAI = pGM->iNumberAI - pGM->iSimAI;
    int numHumans = mpGame->AI->getNumPlayers();
    int i = 0;
    newRace->setNumberAI(numAI);
    newRace->submit();
    for (; i < numAI; i++) {
        newPlayer->setRiderCharID(i + numHumans, pGM->iCharacters[numHumans + i]);
        newPlayer->setRiderCheatCharID(i + numHumans, pGM->iCheatCharacters[numHumans + i]);
    }
    newPlayer->submit();
    SSXApp->Game->AI->prepareToPurgeComputerRiders();
    if (numAI >= 2)
        SSXApp->Game->AI->prepareToPurgeComputerActors();
    PlayTransport = false;
    if (cBENewRaceInterface::getGameMode() == kGAMEMODE_RACE) {
        PlayTransport = true;
        ScriptEngine->PlayTransportSequence(true, false);
    }
    ScriptEngine->ResetNISList(keNISList_Main);
    ScriptEngine->AppendStartSequence(pGM->bIsLastHeat ? keNISStartSituation_LastHeat : keNISStartSituation_NextHeat);
    ScriptEngine->ReadyNISList(keNISList_Main);
    SSXApp->Game->LoadIndicator->Show(cBXLoadIndicator::keLoadIndicator_NextHeat);
    WaitTicks = 0;
    CurrentNextHeatState = NH_PURGING;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__16cGFNextHeatState);
#ifdef SKIP_ASM
void cGFNextHeatState::update()
{
    WaitTicks++;
    cBE::getBE()->getInterface(kInt_Newrace);
    cWorld* world = SSXApp->Game->World;
    int focusID = SSXApp->Game->ViewMan->getView(0)->StreamFocusID == kStreamFocus_0 ? kStreamFocus_1 : kStreamFocus_0;
    switch (CurrentNextHeatState) {
    case NH_PURGING:
        if (SSXApp->Game->AI->isReadyToPurgeComputerRiders()) {
            SSXApp->Game->AI->cleanupAfterRace();
            if (cBENewRaceInterface::getAIRiders_Num() >= 2)
                SSXApp->Game->AI->cleanupActors();
            SSXApp->Game->AI->initAIRiders();
            CurrentNextHeatState = NH_LOADINGAI;
        }
        break;
    case NH_LOADINGAI:
        if (SSXApp->Game->AI->isAILoadedAndReady()) {
            SSXApp->Game->AI->resolveRace();
            mpGame->AI->setComputerRidersActive(true);
            world->enableStreamFocus(focusID, true);
            world->setStreamFocus(focusID, SSXApp->Game->AI->getPlayer(0)->getEventStartPos(), kTransportLoadRadius);
            CurrentNextHeatState = NH_READY;
        } else {
            SSXApp->Game->AI->loadRiders();
        }
        break;
    case NH_READY:
        if (PlayTransport) {
            t4Vector focusPos;
            float radius;
            world->getTestStreamFocus(focusID, focusPos, radius);
            if (radius < kTransportReadyRadius)
                break;
            if (WaitTicks < 2 * 60)
                break;
            if (ScriptEngine->GetNISListState(keNISList_Main) == keNISListState_Loading)
                break;
            cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
            if (ScriptEngine->IsActiveNISInTransition())
                break;
            if (transitionMan->IsTransitionPending())
                break;
            if (transitionMan->mbPlayingTransition)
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
void cGFNextHeatState::loseFocus()
{
    SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_NextHeat);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__16cGFNextHeatStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFNextHeatState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&CurrentNextHeatState, sizeof(CurrentNextHeatState));
    stream->write((const char*)&WaitTicks, sizeof(WaitTicks));
    stream->write((const char*)&PlayTransport, sizeof(PlayTransport));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__16cGFNextHeatStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFNextHeatState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&CurrentNextHeatState, sizeof(CurrentNextHeatState));
    stream->read((char*)&WaitTicks, sizeof(WaitTicks));
    stream->read((char*)&PlayTransport, sizeof(PlayTransport));
}
#endif

// ---- cGFSessionTeleportState: from the map straight to one of a course's start points ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__23cGFSessionTeleportStatei);
#ifdef SKIP_ASM
void cGFSessionTeleportState::gainFocus(int)
{
    cGameModeMan* pGM = SSXApp->GameModeMan;
    cWScriptMan::TheWScriptMan->failActiveLocalMission();
    pGM->initGameMode(kGAMEEVENT_FREERIDE);
    cBEMissionInterface* pMissionInt = (cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission);
    SSXApp->Game->partialRestart();
    SSXApp->Game->AI->getPlayer(0)->putAtStartpoint(pMissionInt->nextSessionID, kPATH_START_Session);
    SSXApp->Game->AI->getPlayer(0)->cleanupAfterPutAt(true);
    SSXApp->Game->getTransitionMan(0)->StartTransition(eTransitionInitiator_Rider, 0,
                                                       new cFade_TObj(tARGB(1.0f, 1.0f, 1.0f, 1.0f)), 0.0f, 0.0f, 1.0f,
                                                       false, 0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__23cGFSessionTeleportState);
#ifdef SKIP_ASM
void cGFSessionTeleportState::update()
{
    SSXApp->Game->setState(kGFSM_EventStart, 0, false);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__23cGFSessionTeleportStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFSessionTeleportState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__23cGFSessionTeleportStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFSessionTeleportState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFUserSelectState: the lodge's menu or the transport map, then the way to the place chosen there ----

//100%
INCLUDE_ASM("main/gamestate", __18cGFUserSelectState);
#ifdef SKIP_ASM
cGFUserSelectState::cGFUserSelectState()
{
    mNextState = kGFSM_Riding;
    mNextLocation = kMAX_LOCATIONS;
    mStartupFlag = 0;
    mOverlayDone = false;
    mMode = keUserSelectMode_Lodge;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__18cGFUserSelectStatei);
#ifdef SKIP_ASM
// startupFlag is an eUserSelectMode. From the pause menu's map the place is known already.
void cGFUserSelectState::gainFocus(int startupFlag)
{
    cWScriptMan::TheWScriptMan->failActiveLocalMission();
    cBENewRaceInterface* intRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    mpGame->AI->setAIState(AIS_PreRace);
    mpGame->AI->getPlayer(0)->BoostPowerBar = 0.0f;
    mCurrState = US_WAITSTARTNIS;
    mMode = startupFlag;
    mOverlayDone = false;
    mWaitingForOverlay = false;
    mNextLocation = kMAX_LOCATIONS;
    if (mMode == keUserSelectMode_TransportPauseMenu) {
        mOverlayDone = true;
        cBE::getBE()->getInterface(kInt_Newrace);
        mNextLocation = cBENewRaceInterface::mNextLocation;
    }
    if (mNextLocation == intRace->getLocation()->locationID)
        SSXApp->Game->partialRestart();
    switch (mMode) {
    case keUserSelectMode_Lodge:
        ScriptEngine->AddToNISListByScriptCategory(
            keNISList_AuxTransition, keSSXScriptCategory_wclodgearrive, 3, false, -1, -1, -1);
        ScriptEngine->AddToNISListByScriptCategory(
            keNISList_AuxTransition, keSSXScriptCategory_wclodgeleave, 1, false, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_AuxTransition);
        ScriptEngine->PlayNISList(keNISList_AuxTransition, true, false);
        break;
    case keUserSelectMode_TransportPauseMenu:
    case keUserSelectMode_Transport:
    case keUserSelectMode_TransportNoTransitionIn:
        bool needsArrival = mMode != keUserSelectMode_TransportPauseMenu;
        if (needsArrival)
            ScriptEngine->AddToNISListByScriptCategory(
                keNISList_AuxTransition, keSSXScriptCategory_wctransportstart, 3, false, -1, -1, -1);
        ScriptEngine->ReadyNISList(keNISList_AuxTransition);
        SSXApp->Game->AI->getPlayer(0)->initAlways();
        ScriptEngine->PlayNISList(keNISList_AuxTransition, mMode == keUserSelectMode_Transport, false);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__18cGFUserSelectState);
#ifdef SKIP_ASM
void cGFUserSelectState::update()
{
    switch (mCurrState) {
    case US_WAITSTARTNIS: {
        int nisPlayState = ScriptEngine->GetNISListPlayState(keNISList_AuxTransition);
        if (nisPlayState == keNISListStatePlay_GoingToNext || nisPlayState == keNISListStatePlay_GoingToStop
            || nisPlayState == keNISListStatePlay_Stopped) {
            if (mMode == keUserSelectMode_Lodge) {
                cOVStateManager::triggerOverlay(kOVSTATE_ENTERLODGE);
                cPauseState::push(kPauseState_Menu);
                mOverlayDone = false;
            } else if (mMode == keUserSelectMode_Transport) {
                cBENewRaceInterface* intRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                bool isAtStation = false;
                if (isStation(intRace->getLocation()->locationID)) {
                    if (cBENewRaceInterface::getGameMode() == kGAMEMODE_FREERIDE)
                        isAtStation = true;
                }
                if (isAtStation)
                    cUITemplate_MAP::mMapStyle = cUITemplate_MAP::kMAPSTYLE_TRANSPORT;
                else
                    cUITemplate_MAP::mMapStyle = cUITemplate_MAP::kMAPSTYLE_EOE_TRANSPORT;
                cOVStateManager::triggerOverlay(kOVSTATE_TRANSPORT);
                cPauseState::push(kPauseState_Menu);
                mOverlayDone = false;
            }
            mCurrState = US_WAITOVERLAY;
        }
        break;
    }
    case US_WAITOVERLAY:
        if (mOverlayDone) {
            ScriptEngine->DisallowNISListSkip(30);
            const int& mode = mMode; // (read again after the pop)
            bool hasPaused = mode != keUserSelectMode_TransportPauseMenu;
            if (hasPaused)
                cPauseState::pop();
            if (mode != keUserSelectMode_Lodge) {
                cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
                int currLocationID = newRace->getLocation()->locationID;
                bool isDestBackCountry = mNextLocation >= kLOCATION_ABC1 && mNextLocation <= kLOCATION_EBC3;
                bool isSourceBackCountry = currLocationID >= kLOCATION_ABC1 && currLocationID <= kLOCATION_EBC3;
                if (mNextLocation == currLocationID && !isDestBackCountry) {
                    mCurrState = US_WAITEND;
                    ((cBEMissionInterface*)cBE::getBE()->getInterface(kInt_Mission))->nextSessionID = 1;
                    SSXApp->Game->setState(kGFSM_SessionTeleport, 0, false);
                    break;
                }
                if (isDestBackCountry && cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT)
                    mOverlayDone = false;
                ScriptEngine->PlayTransportSequence(!isDestBackCountry && !isSourceBackCountry, true);
            }
            mCurrState = US_WAITLEAVE;
        }
        break;
    case US_WAITLEAVE:
        if (mMode != keUserSelectMode_Lodge) {
            // The place is loaded while the ride there loops.
            int currScriptCat = ScriptEngine->GetNISListScriptCategory(keNISList_AuxTransition, 0);
            if (currScriptCat == keSSXScriptCategory_wctransportheliintransitloop
                || currScriptCat == keSSXScriptCategory_wctransportgondolaintransitloop) {
                if (!mOverlayDone) {
                    if (!mWaitingForOverlay) {
                        mWaitingForOverlay = true;
                        mOverlayDone = true;
                    }
                } else {
                    mWaitingForOverlay = false;
                    SSXApp->Game->SectionMan->transportwait(true);
                    SSXApp->Game->SectionMan->load(mNextLocation, kSMMode_Default);
                    mCurrState = US_WAITEND;
                }
            } else if (currScriptCat == keSSXScriptCategory_wctransportheliintransitstart
                       || currScriptCat == keSSXScriptCategory_wctransportgondolaintransitstart) {
                SSXApp->Game->LoadIndicator->Show(cBXLoadIndicator::keLoadIndicator_Section);
            }
        } else {
            gotoNextState();
            mCurrState = US_WAITEND;
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__18cGFUserSelectStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFUserSelectState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
    stream->write((const char*)&mCurrState, sizeof(mCurrState));
    stream->write((const char*)&mMode, sizeof(mMode));
    stream->write((const char*)&mOverlayDone, sizeof(mOverlayDone));
    stream->write((const char*)&mNextLocation, sizeof(mNextLocation));
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__18cGFUserSelectStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFUserSelectState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
    stream->read((char*)&mCurrState, sizeof(mCurrState));
    stream->read((char*)&mMode, sizeof(mMode));
    stream->read((char*)&mOverlayDone, sizeof(mOverlayDone));
    stream->read((char*)&mNextLocation, sizeof(mNextLocation));
}
#endif

// ---- cGFSectionLoadState: a new part of the mountain is loaded ----

//100%
INCLUDE_ASM("main/gamestate", __19cGFSectionLoadState);
#ifdef SKIP_ASM
cGFSectionLoadState::cGFSectionLoadState()
{
    mNextState = kGFSM_TrackStart;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__19cGFSectionLoadStatei);
#ifdef SKIP_ASM
void cGFSectionLoadState::gainFocus(int)
{
    cBE::setState(0);
    mpGame->Replay->reset();
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        int i = 0;
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        for (; i < cBENewRaceInterface_newRace.iNumberRiders; i++) {
            newPlayer->setIsFirstTimeWC(i, false);
        }
    }
    mSubState = kSectionLoad_WaitSection;
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__19cGFSectionLoadState);
#ifdef SKIP_ASM
// While a ride to the place goes on (cGFUserSelectState): puts the player there when enough of the place is loaded.
void cGFSectionLoadState::update()
{
    cSectionMan* sectionMan = SSXApp->Game->SectionMan;
    if (!sectionMan->iswaitingtransport()) {
        return;
    }
    cWorld* world = SSXApp->Game->World;
    int focusID = SSXApp->Game->ViewMan->getView(0)->StreamFocusID == kStreamFocus_0 ? kStreamFocus_1 : kStreamFocus_0;
    switch (mSubState) {
    case kSectionLoad_WaitSection:
        if (sectionMan->isLoaded(sectionMan->getLocationID())) {
            t4Vector pos = SSXApp->Game->AI->getPlayer(0)->GetNISEndPosition();
            world->enableStreamFocus(focusID, true);
            world->setStreamFocus(focusID, pos, kTransportLoadRadius);
            mSubState = kSectionLoad_WaitTransport;
        }
        break;
    case kSectionLoad_WaitTransport: {
        t4Vector focusPos;
        float radius;
        world->getTestStreamFocus(focusID, focusPos, radius);
        if (radius < kTransportReadyRadius) {
            break;
        }
        cTransitionMan* transitionMan = SSXApp->Game->getTransitionMan(0);
        if (transitionMan->IsTransitionPending()) {
            break;
        }
        if (transitionMan->mbPlayingTransition) {
            break;
        }
        if (ScriptEngine->IsActiveNISInTransition()) {
            break;
        }
        ScriptEngine->EndTransportSequence();
        sectionMan->transportwait(false);
        sectionMan->activate(sectionMan->getLocationID(), kSMMode_Default);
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
void cGFSectionLoadState::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__19cGFSectionLoadStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFSectionLoadState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__19cGFSectionLoadStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFSectionLoadState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFTransportWaitState ----

//100%
INCLUDE_ASM("main/gamestate", loseFocus__21cGFTransportWaitState);
#ifdef SKIP_ASM
void cGFTransportWaitState::loseFocus()
{
    mpGame->AI->restart(AIS_PreRace);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__21cGFTransportWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFTransportWaitState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__21cGFTransportWaitStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFTransportWaitState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFPreEventState, cGFPostEventState: the screens before and after an event ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__16cGFPreEventStatei);
#ifdef SKIP_ASM
void cGFPreEventState::gainFocus(int)
{
    mOverlayDone = false;
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mError) {
        SSXApp->Game->CutSceneTransitionMan->ForceToRegularMode();
        cBE::setState(0);
        return;
    }
    cOVStateManager::gotoOverlay(kGFSM_PreEvent);
    cPauseState::push(kPauseState_EventOverlay);
    SSXApp->Game->CutSceneTransitionMan->ForceToRegularMode();
    cBE::setState(0);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__16cGFPreEventState);
#ifdef SKIP_ASM
void cGFPreEventState::update()
{
    if (cGameComm_mGameComm == 0 || !cGameComm_mGameComm->mError) {
        if (mOverlayDone == true) {
            gotoNextState();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__16cGFPreEventState);
#ifdef SKIP_ASM
void cGFPreEventState::loseFocus()
{
    cPauseState::pop();
    ResetGameState();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", ResetGameState__16cGFPreEventState);
#ifdef SKIP_ASM
void cGFPreEventState::ResetGameState()
{
    ScriptEngine->ResetNISList(keNISList_Main);
    cBE::getBE()->getInterface(kInt_Newrace);
    if (!isFreeride()) {
        mpGame->AI->restart(AIS_PreRace);
        mpGame->AI->setComputerRidersActive(true);
    }
    cAudioInterface::bxAudio()->ResetAudioVariables();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__16cGFPreEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPreEventState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__16cGFPreEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPreEventState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", gainFocus__17cGFPostEventStatei);
#ifdef SKIP_ASM
void cGFPostEventState::gainFocus(int)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_WORLDCIRCUIT) {
        int i = 0;
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        for (; i < cBENewRaceInterface_newRace.iNumberRiders; i++) {
            newPlayer->setIsFirstTimeWC(i, false);
        }
    }
    ScriptEngine->ResetNISList(keNISList_Main);
    mOverlayDone = false;
    cOVStateManager::gotoOverlay(kGFSM_PostEvent);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__17cGFPostEventState);
#ifdef SKIP_ASM
void cGFPostEventState::update()
{
    if (mOverlayDone == true) {
        SSXApp->Game->setState(kGFSM_UserSelect, cGFUserSelectState::keUserSelectMode_Transport, false);
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__17cGFPostEventState);
#ifdef SKIP_ASM
void cGFPostEventState::loseFocus()
{
    mpGame->UI->mStateStack.purgeNormalStates();
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__17cGFPostEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPostEventState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__17cGFPostEventStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPostEventState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFPodiumState: the winners' scene ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__14cGFPodiumStatei);
#ifdef SKIP_ASM
void cGFPodiumState::gainFocus(int)
{
    cAudioInterface::bxAudio()->PlayCharTune();
    SSXApp->Game->AI->setComputerActorsActive(true);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__14cGFPodiumState);
#ifdef SKIP_ASM
void cGFPodiumState::update()
{
    int playState = ScriptEngine->GetNISListPlayState(keNISList_Main);
    bool isPlaying = playState != keNISListStatePlay_Stopped && playState != keNISListStatePlay_GoingToStop;
    if (!isPlaying) {
        gotoNextState();
    }
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__14cGFPodiumState);
#ifdef SKIP_ASM
void cGFPodiumState::loseFocus()
{
    SSXApp->Game->AI->setComputerActorsActive(false);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", writeToReplayFrame__14cGFPodiumStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPodiumState::writeToReplayFrame(cReplayFramePtr* stream)
{
    cGameState::writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", readFromReplayFrame__14cGFPodiumStateP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGFPodiumState::readFromReplayFrame(cReplayFramePtr* stream)
{
    cGameState::readFromReplayFrame(stream);
}
#endif

// ---- cGFReplayStartState: a saved replay is watched ----

//100%
INCLUDE_ASM("main/gamestate", gainFocus__19cGFReplayStartStatei);
#ifdef SKIP_ASM
void cGFReplayStartState::gainFocus(int)
{
    cWScriptMan::TheWScriptMan->initMissions();
    cWScriptMan::TheWScriptMan->runGlobalScripts();
    SSXApp->Game->LoadIndicator->Hide(cBXLoadIndicator::keLoadIndicator_Section);
    cOVStateManager::triggerOverlay(kOVSTATE_REPLAY);
}
#endif

//100%
INCLUDE_ASM("main/gamestate", update__19cGFReplayStartState);
#ifdef SKIP_ASM
void cGFReplayStartState::update()
{
}
#endif

//100%
INCLUDE_ASM("main/gamestate", loseFocus__19cGFReplayStartState);
#ifdef SKIP_ASM
void cGFReplayStartState::loseFocus()
{
    cWScriptMan::TheWScriptMan->purgeMissions();
    cWScriptMan::TheWScriptMan->setupMissions();
}
#endif
