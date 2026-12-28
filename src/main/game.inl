// cGame's steps of a frame, inline in cGame::update and cGame::render (docs/classes/game.md). Its units include it
// under SKIP_ASM: the strings below are in retail's assembly already.

#include "ai/ai.h"
#include "ai/rider.h"
#include "bx/bxutil.h"
#include "camera/camera.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "fe/ovstatemanager.h"
#include "input/padcache.h"
#include "main/crowdman2d.h"
#include "main/crowdman3d.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/inputsync.h"
#include "main/sectionman.h"
#include "main/ssxapp.h"
#include "object/bucketman.h"
#include "object/multiparticle.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "pc_hook.h"
#include "render/ps2graphicsman.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "scripter/ssxscriptengine.h"
#include "dirtysock/netconn.h"
#include "sound/audiointerface.h"
#include "sound/icepick/worldsound.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "util/menusys.h"
#include "world/world.h"
#include "wscript/wscriptman.h"

/** @return whether the stream is there for this picture; a view without it stops the game until updateStreamLoading */
inline bool cGame::updateStreamFocus()
{
    ViewMan->updateStreamFocus();
    if (IsStreamPaused)
        return false;
    if (!ViewMan->isStreamReady()) {
        IsStreamPaused = true;
        m_bFlushStreamer = true;
        return false;
    }
    return true;
}

/** @return false while the game stands still for the streamer, which then may use the disc's whole bandwidth */
inline bool cGame::updateStreamLoading()
{
#ifdef HOST
    int forced = 0;
    PC_HOOK(stream_pause, this, &forced); // PC: a re-simulated frame repeats its first run's pause (pc/net/rollback)
    if (forced != 2 && (forced == 1 || !ViewMan->isStreamReady() || !SectionMan->m_bStreamReady)) {
#else
    if (!ViewMan->isStreamReady() || !SectionMan->m_bStreamReady) {
#endif /* HOST */
        World->m_pWorldCache->m_StreamMan.m_bLimitBandWidth = false;
        World->update();
        ViewMan->updateAll();
        if (!SectionMan->m_bStreamReady) {
            updateState();
            SectionMan->update();
        }
        if (!IsStreamPaused && !ViewMan->isStreamReady())
            m_bFlushStreamer = true;
        IsStreamPaused = true;
        if (m_bFlushStreamer) {
#ifdef HOST
            if (forced != 1) // a re-simulated pause skips the streamer flush (page work)
#endif /* HOST */
            {
                GrMan->FlushRenderer();
                ViewMan->updateStreamFocus();
                World->m_pWorldCache->flushInActivePages();
            }
            m_bFlushStreamer = false;
        }
        return false;
    }
    World->m_pWorldCache->m_StreamMan.m_bLimitBandWidth = true;
    IsStreamPaused = false;
    m_bFlushStreamer = false;
    World->update();
    SectionMan->update();
    return true;
}

/**
 * Opens what wants to open: a mission's page, the message center, the pause menu.
 * @return whether the game runs
 */
inline bool cGame::updateUI()
{
    cOVStateManager_update();
    if (!MenuSys->isActive() && WScriptMan->isMenuQueueReady()) {
        tMissionMenuQueueEntry* entry = WScriptMan->getMenuQueueEntry();
        if (entry->Cmd == kMissionCmd_MenuStart) {
            cOVStateManager_triggerOverlay(kOVSTATE_BIGCHALLENGE_START);
            cPauseState::push(kPauseState_Mission);
            cAudioInterface::bxAudio()->PlayIconSound(keIcon_Mission, 0, 1.0f);
            return false;
        }
        if (entry->Cmd == kMissionCmd_MenuFail) {
            WScriptMan->doMissionCmd(entry->MissionId, kMissionCmd_Fail, entry->Being);
            if (UI->mStateStack.findState(GetHashValue32("90bc_fail")) == 0) {
                cOVStateManager_triggerOverlay(kOVSTATE_BIGCHALLENGE_FAIL);
                cPauseState::push(kPauseState_Mission);
                UI->update();
            } else {
                cWScriptMan::TheWScriptMan->popMenuQueueEntry();
            }
            return false;
        }
    }
    if (cOVState_MESSAGECENTER::isOpenRequested()) {
        cOVStateManager_triggerOverlay(kOVSTATE_MESSAGECENTER);
        cPauseState::push(kPauseState_MessageCenter);
        cOVState_MESSAGECENTER::openRequest = cOVState_MESSAGECENTER::kNoRequest;
        cAudioInterface::bxAudio()->StopRiderLoops();
        return false;
    }
    if (MenuSys->isActive()) {
        UI->update();
        MenuSys->input();
        return false;
    }
    if (activatePauseMenu(false) && !Replay->isPlayback() && !PlaybackMan->isPreview()
        && cOVStateManager_allowPauseMenu()) {
        PadCache->clearAllVibrations();
        cOVStateManager_triggerPauseMenu();
        cPauseState::push(kPauseState_Menu);
        UI->mpInput->setPadNum(PauseOwner);
        if (PC_HOOK_HANDLED(pause_open, this)) // PC: online, the race runs on under the menu (pc/net/pause.cpp)
            return true;
        cAudioInterface::bxAudio()->PauseAudio();
        cAudioInterface::bxAudio()->PlayPauseSound();
        return false;
    }
    bool wasPaused = cPauseState::isPaused();
    UI->update();
    // PC: online, the open pause menu does not stop the race (pc/net/pause.cpp)
    if (cOVStateManager_pauseOverlayActive() && !PC_HOOK_HANDLED(pause_live, this))
        return false;
    PlaybackMan->update();
    if (MenuSys->isActive())
        return false;
    if (wasPaused && !cPauseState::isPaused()) // a menu closed in this tick: the game goes on with the next
        return false;
    return true;
}

/** Moves the game on by one tick: its state, the riders and all that lives in the world. */
inline void cGame::updateAI()
{
    if (InputSync == 0 || InputSync->aiinputready()) {
        if (mCurrentStateID == kGFSM_Gate) {
            updateState();
            gBucketMan.mergeBucket(kBucket_WorldObjects);
        } else {
            updateState();
        }
        if (!cPauseState::isPaused())
            Replay->update();
        if (!Replay->isPauseAI() && cPauseState::isActive(cPauseState::kStopScripts))
            ScriptEngine->Update();
    }
    bool pauseAI = false;
    if (cPauseState::isPaused() || Replay->isPauseAI())
        pauseAI = true;
    // An online game waits for the other side's input.
    if (!pauseAI && ((InputSync != 0 && !InputSync->aiupdate()) || PlaybackMan->isPauseAI()))
        pauseAI = true;
    if (!pauseAI) {
        if (cPauseState::isActive(cPauseState::kStopWorldObjects))
            gBucketMan.updateBucket(kBucket_WorldObjects);
        gBucketMan.updateBucket(5);
        gBucketMan.updateBucket(kBucket_AIEffects);
        if (cPauseState::isActive(cPauseState::kStopWorldObjects))
            gBucketMan.applyBucket(kBucket_WorldObjects);
        PC_HOOK(tick_input, this); // PC: the pads as this AI tick reads them (pc/record/inputrecord.cpp)
        AI->update();
        if (cPauseState::isActive(cPauseState::kStopWeather))
            gBucketMan.updateBucket(kBucket_Weather);
        if (cPauseState::isActive(cPauseState::kStopEffects))
            gBucketMan.updateBucket(kBucket_Effects);
        WScriptMan->update();
        CrowdMan2d->update();
        CrowdMan3d->update();
        MultiParticleMan->update();
        gBucketMan.mergeBucket(kBucket_WorldObjects);
        PC_HOOK(tick_end, this); // PC: the tick's state hash (pc/net/statehash.cpp)
    } else {
        gBucketMan.updateBucket(5);
        if (cPauseState::isActive(cPauseState::kStopEffects))
            gBucketMan.updateBucket(kBucket_Effects);
    }
    gBucketMan.updateBucket(kBucket_Stats);
    if (!Replay->isPlayback() || !Replay->isPlaybackInput())
        ViewMan->updateAll();
    mUpdateTick++;
    for (unsigned int i = 0; i < ViewMan->getNumView(); i++)
        WorldSound->TriggerWorldAudio(ViewMan->getView(i)->Pose.P, i);
}

inline void cGame::preUpdateOnline()
{
    if (cGameComm_mGameComm != 0)
        cGameComm_mGameComm->update();
}

inline void cGame::postUpdateOnline()
{
    if (cCommSystem_mCommSystem != 0)
        NetConnIdle();
}

/** @return false once the next module is loading: the picture then fades out and the game does nothing more */
inline bool cGame::updateScreenFade()
{
    cFadeScreen::update();
    if (SSXApp->LoadingModule != 0) {
        IsEnding = true;
        return false;
    }
    return true;
}

inline void cGame::updateVibration()
{
    for (int i = 0; i < AI->getNumRiders(); i++)
        AI->getRider(i)->vibrationUpdate();
}
