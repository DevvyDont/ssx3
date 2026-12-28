#include "common.h"
#include "vtable.h"
#include "camera/cameracontroller.h"
#include "pc_hook.h"
#include "bx/memnew.h"
#include "ai/focusbox.h"
#include "ai/player.h"
#include "visualfx/fog.h"
#include "visualfx/lensfx.h"
#include "wscript/wscriptcache.h"
#include "object/flagset.h"
#include "visualfx/snowfall.h"
#include "object/skybox.h"
#include "sound/icepick/worldtriggermanager.h"
#include "camera/trigger/cameratriggerman.h"
#include "be/beintnewrace.h"
#include "main/loadscreens.h"
#include "be/beintnetwork.h"
#include "bx/bigfile.h"
#include "main/streampause.h"
#include "object/instanceman.h"
#include "render/font.h"
#include "render/bezierman.h"
#include "render/occlusionman.h"
#include "visualfx/worldlightman.h"
#include "be/be.h"
#include "fe/bxloadindicator.h"
#include "fe/feasyncmanager.h"
#include "input/input.h"
#include "online/voipman.h"
#include "path/pathsys.h"
#include "render/garbageman.h"
#include "util/locale.h"
#include "util/surfprop.h"
#include "visualfx/cutscenetransitionman.h"
#include "visualfx/renderstateman.h"
#include "ealib/threads.h"
#include "fe/ovstatehud.h"
#include "fe/messagecenter.h"
#include "main/gameobjnodes.h"
#include "movie/movieplayer.h"
#include "object/railmannode.h"
#include "visualfx/fxloader.h"
#include "fe/fesound.h"
#include "visualfx/splashfx.h"
#include "visualfx/transitionman.h"
#include "be/beintbolt.h"
#include "be/beintsavefile.h"
#include "ealib/filesys.h"
#include "ealib/shape.h"
#include "fe/feinput.h"
#include "main/gamemode.h"
#ifdef SKIP_ASM
#include "game.inl"
#endif

// How far a camera sees; less with two views, which cost twice as much.
static const float kGameViewMaxFar_View = 30000.0f;
static const float kGameViewMaxFar_ViewMP = 20000.0f;

//100%
INCLUDE_ASM("main/game", __12cGameViewManUi);
#ifdef SKIP_ASM
cGameViewMan::cGameViewMan(unsigned int uiNumPlayers)
{
    m_uiNumPlayers = uiNumPlayers;
    float maxFar = kGameViewMaxFar_View;
    if (uiNumPlayers >= 2)
        maxFar = kGameViewMaxFar_ViewMP;
    for (unsigned int i = 0; i < 2; i++) {
        if (i < m_uiNumPlayers) {
            PlayerCamera[i] = new ("GameCamera", 0x20000000, 0) cCamera(i);
            PlayerCamera[i]->init(0.7853982f /* 45 degrees */, 30.0f, maxFar, i);
            PlayerCamera[i]->setCurrentController(CAMERA_CONTROLLER_CHASE);
        } else {
            PlayerCamera[i] = 0;
        }
    }
    m_GFState = kGFSM_Null;
    m_uiNumView = kOneView;
    m_uiCurrentView = kPlayer1View;
    float width = GrMan->GetScreenWidth();
    float height = GrMan->GetScreenHeight();
    m_ViewRect[0].W = width;
    m_ViewRect[0].H = height;
    m_ViewRect[0].X = 0;
    m_ViewRect[0].Y = 0;
}
#endif

//100%
INCLUDE_ASM("main/game", updateViewState__12cGameViewMan);
#ifdef SKIP_ASM
/** Two players share the picture from the gate to the finish line, and only while no replay plays. */
void cGameViewMan::updateViewState()
{
    int state = SSXApp->Game->mCurrentStateID;
    if (m_GFState == state || SSXApp->Game->Replay->isPlayback())
        return;
    m_GFState = state;
    if (m_uiNumPlayers == 1)
        return;
    float width = GrMan->GetScreenWidth();
    float height = GrMan->GetScreenHeight();
    switch (m_GFState) {
    case kGFSM_Gate:
    case kGFSM_Riding:
    case kGFSM_Finishline: {
        float halfWidth = width * 0.5f;
        m_uiNumView = kTwoViews;
        m_uiCurrentView = kPlayer1View;
        m_ViewRect[0].X = 0.0f;
        m_ViewRect[0].Y = 0.0f;
        m_ViewRect[0].W = halfWidth;
        m_ViewRect[0].H = height;
        m_ViewRect[1].X = halfWidth;
        m_ViewRect[1].Y = 0.0f;
        m_ViewRect[1].W = halfWidth;
        m_ViewRect[1].H = height;
        PlayerCamera[0]->MaxFar = kGameViewMaxFar_ViewMP;
        PlayerCamera[1]->MaxFar = kGameViewMaxFar_ViewMP;
        break;
    }
    default:
        m_uiNumView = kOneView;
        m_ViewRect[0].W = width;
        m_ViewRect[0].H = height;
        m_uiCurrentView = kPlayer1View;
        m_ViewRect[0].X = 0.0f;
        m_ViewRect[0].Y = 0.0f;
        PlayerCamera[0]->MaxFar = kGameViewMaxFar_View;
        break;
    }
    // The world is streamed around the views in use only.
    if (m_uiNumView == kOneView) {
        int secondFocus = PlayerCamera[1]->StreamFocusID;
        SSXApp->Game->World->m_pWorldCache->m_WorldView.m_StreamFocus[secondFocus].m_bActive = false;
    } else {
        SSXApp->Game->World->m_pWorldCache->m_WorldView.m_StreamFocus[0].m_bActive = false;
        SSXApp->Game->World->m_pWorldCache->m_WorldView.m_StreamFocus[1].m_bActive = false;
    }
}
#endif

//100%
INCLUDE_ASM("main/game", _$_12cGameViewMan);
#ifdef SKIP_ASM
cGameViewMan::~cGameViewMan()
{
    for (unsigned int i = 0; i < m_uiNumPlayers; i++)
        delete PlayerCamera[i];
    m_uiNumView = 0;
}
#endif

//100%
INCLUDE_ASM("main/game", snapAll__12cGameViewMan);
#ifdef SKIP_ASM
/** Puts each view's camera where it belongs at once, instead of letting it glide there. */
void cGameViewMan::snapAll()
{
    for (unsigned int i = 0; i < m_uiNumView; i++)
        PlayerCamera[i]->Controller->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("main/game", updateAll__12cGameViewMan);
#ifdef SKIP_ASM
void cGameViewMan::updateAll()
{
    for (unsigned int i = 0; i < m_uiNumView; i++)
        PlayerCamera[i]->update();
}
#endif

//100%
INCLUDE_ASM("main/game", updateStreamFocus__12cGameViewMan);
#ifdef SKIP_ASM
void cGameViewMan::updateStreamFocus()
{
    if (PC_HOOK_HANDLED(stream_focus, this)) { // PC: a re-simulated frame repeats its first run's (pc/net/rollback.cpp)
        return;
    }
    for (unsigned int i = 0; i < m_uiNumView; i++)
        PlayerCamera[i]->updateStreamFocus();
}
#endif

//100%
INCLUDE_ASM("main/game", isStreamReady__12cGameViewMan);
#ifdef SKIP_ASM
bool cGameViewMan::isStreamReady()
{
    for (unsigned int i = 0; i < m_uiNumView; i++) {
        if (!PlayerCamera[i]->bStreamIsReady)
            return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/game", __5cGame);
#ifdef SKIP_ASM
cGame::cGame() : AI(0), DebugFont(0), UI(0), InputSync(0), ViewMan(0)
{
    PauseOwner = -1;
    ControllerUnplugged = 0;
    for (int i = 0; i < 2; i++) {
        TransitionMan[i] = 0;
        SplashManager[i] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/game", load__5cGame);
#ifdef SKIP_ASM
/** Builds everything an event needs, in an order that matters, and then waits until the first state has loaded. */
void cGame::load()
{
    // Set here and not at their loop: that gives retail's registers.
    cTransitionMan** transitionMan = TransitionMan;
    cSplashManager** splashManager = SplashManager;
    PC_HOOK(game_load, this); // PC: a co-op world's heap as every load of it finds it (pc/net/heapbase.cpp)

    cAppMan_TheAppMan->LoadTimer.startload(13.2f);
    cAppMan_TheAppMan->LoadTimer.setnextpercent(43.5f);
    SSXApp->FELocale->loadOV();
    GrMan->InitTextures(0);
    IsStreamPaused = false;
    m_bFlushStreamer = false;
    ScriptEngine->Load();
    BXNash = new ("Nash", 0, 0) cBXNash;
    cBE::getBE()->getInterface(kInt_Newrace);
    DebugFont = new ("DebugFont", 0, 0) cFont("data/fonts/debugfnt.sfn", 0);
    if (cGameComm_mGameComm != 0)
        cGameComm_mGameComm->syncGame();
    ((cBEBoltInterface*)cBE::getBE()->getInterface(kInt_Bolt))->refreshVisibleBolts();
    gBucketMan.init(kNumBuckets);
    gBucketMan.setsortflag(kBucket_WorldObjects);
    gCamTriggerMan.init();
    StreamPause = cStreamPause::construct();
    OcclusionMan = new ("OcclusionMan", 0x20000000, 0) cOcclusionMan;
    World = new ("World", 0, 0) cWorld;
    WorldLightMan = new ("WorldLightMan", 0x20000000, 0) cWorldLightMan(BXNash);
    WScriptMan = new ("WScriptMan", 0x20000000, 0) cWScriptMan;
    CrowdMan2d = new ("CrowdMan2d", 0x20000000, 0) cCrowdMan2d;
    CrowdMan3d = new ("CrowdMan3d", 0x20000000, 0) cCrowdMan3d;
    MultiParticleMan = new ("MultiParticleMan", 0x20000000, 0) cMultiParticleMan;
    InstanceMan = new ("InstancesMan", 0x20000000, 0) cInstanceMan(128, 64);
    PC_HOOK(instance_pool, this); // PC: an imported track's spline copies get a bigger pool (pc/tracks/pools.cpp)
    cIrradianceDataBase::TheDataBase.Load();
    LoadIndicator = new ("LoadIndicator", 0x20000000, 0) cBXLoadIndicator;
    mpTrackBigFile = new ("BigFile", 0, 0) cBigFile;
    loadTrack();
    Replay = new ("Replay", 0, 0) cReplay;
    FXLoader = new ("FXLoader", 0, 0) cFXLoader(false);
    SSXApp->BE->getInterface(kInt_Network);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame) {
        // As many ticks as the connection's delay and one packet's samples last.
        float latency = cBENetworkInterface_networkOpt.fLatency
            + cGameComm_mGameComm->mNumSamples * SSXApp->TimerPeriod;
        int latencyTicks = (int)(latency / SSXApp->TimerPeriod) + 2;
        InputSync = new ("InputSync", 0, 0) cInputSync(latencyTicks, cGameComm_mGameComm->mNumSamples);
    } else {
        GMsrand(BXrand()); // online, the two machines agree on the seed
    }
    PC_HOOK(race_seed, this); // PC: a descriptor race's seeds (pc/net/race.cpp)
    AI = new ("AI", 0, 0) cAI;
    AI->init();
    cAppMan_TheAppMan->LoadTimer.setnextpercent(55.0f);
    PlaybackMan = new ("PlaybackMan", 0x20000000, 0) cPlaybackMan(40);
    Replay->init();
    cBESaveInterface* savefile = (cBESaveInterface*)SSXApp->BE->getInterface(kInt_Save);
    int gotoReplay = cBESaveInterface::bDoReplay;
    if (gotoReplay) {
        AI->initAIRiders();
        SSXApp->GameModeMan->initGameMode(cBENewRaceInterface_newRace.cGameEvent);
        tReplayManSaveHeader* load = (tReplayManSaveHeader*)savefile->getGameReplayBuffer();
        AI->setPodiumActorList((eBECharacters*)load->PodiumActorList);
        int gameMode = cBENewRaceInterface_newRace.cGameMode;
        int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
        if (gameMode == 4) {
        } else if (gameMode == 5 && gameEvent != 4) {
        } else if (gameMode == 6 && gameEvent != 5) {
        } else if (AI->getNumComputers() == 0) {
            if (gameMode == 0)
                AI->initAIActors(0);
            else
                AI->initAIActors(2);
            AI->setComputerActorsActive(false);
        }
        while (!AI->isAILoadedAndReady()) {
            AI->loadRiders();
            THREAD_yieldticks(1);
        }
        Replay->initLoad();
        Replay->load(savefile->getGameReplayBuffer());
        Replay->purgeLoad();
        savefile->releaseReplayBuffer();
    }
    // PC: a descriptor race has one view, as the 2003 online game (pc/net/race.cpp)
    if (cBENetworkInterface_networkOpt.bIsNetworkGame || PC_HOOK_HANDLED(race_views, this))
        ViewMan = new ("GameViewMan", 0x20000000, 0) cGameViewMan(1);
    else
        ViewMan = new ("GameViewMan", 0x20000000, 0) cGameViewMan(cBENewRaceInterface_newRace.iNumberHumans);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame && !cBENetworkInterface_networkOpt.bIsHost) {
        cRider* rider = AI->getPlayer(1);
        ViewMan->getView(0)->switchChaseControllerTargetRider(rider);
    }
    PC_HOOK(race_camera, this); // PC: the view follows the local slot's rider (pc/net/race.cpp)
    MenuSys = new ("MenuSys", 0, 0) cMenuSys;
    MenuSys->Font = DebugFont;
    MenuSys->Input = SSXApp->Inputs[0];
    char* f = (char*)FILE_load("data/fonts/menu.ssh", 0x100);
    mBoxTextureID = GrMan->AddTexture(INLINESHAPE_pointer(f, 0), "menu", GM_TEXTYPE_DYNAMIC, 1, -1);
    MenuSys->BoxTexture = mBoxTextureID;
    if (f != 0)
        cMemMan_free(f);
    cAppMan_TheAppMan->LoadTimer.setnextpercent(93.0f);
    for (unsigned int i = 0; i < 2; i++) {
        transitionMan[i] = new ("cTransitionMan", 0, 0) cTransitionMan(kBucket_Effects, i);
        splashManager[i] = new ("cSplashManager", 0, 0) cSplashManager(kBucket_Weather, i);
    }
    CutSceneTransitionMan = new ("cCutSceneTransitionMan", 0, 0) cCutSceneTransitionMan(kBucket_Effects);
    FlagManager = new ("cFlagManager", 0, 0) cFlagManager(kBucket_Weather);
    SnowFall = new ("SnowFall", 0, 0) cSnowFall(kBucket_Weather);
    mUpdateTick = 0;
    gSSXAudio->InGameLoad();
    cAppMan_TheAppMan->LoadTimer.setnextpercent(99.0f);
    UI = new ("UIEngine", 0, 0) cUIEngine;
    UI->setLocaleInterface(SSXApp->FELocale);
    const char uifilename[] = "data/ui/ov"; // never read
    UI->loadFile("data/ui/ov");
    UI->setInput(new ("OVUIInput", 0, 0) cFEInput);
    UI->setSoundInterface(new ("OVUISound", 0, 0) cOVSound);
    UI->setFontInterface(SSXApp->Fonts);
    cOVStateHUD1P* pState = new ("cOVStateHUD1P", 0, 0) cOVStateHUD1P(UI, 0);
    pState->mAttrBits.mMode = 5;
    UI->mStateStack.pushExplicit(pState);
    mPreloadingState = 0;
    mPrevState = 0;
    mCurrentState = 0;
    mPreloadStateID = 0;
    mPendingPreloadStateID = 0;
    mPrevStateID = 0;
    mCurrentStateID = 0;
    mPendingStateID = 0;
    mPendingStateStartupFlag = 0;
    cGameState::mpGame = this;
    if (gotoReplay) {
        Replay->setReplayPadNum(gReplayPadNum);
        setState(kGFSM_ReplayStart, 0, false);
    } else {
        setPreloadState(kGFSM_TrackStart);
        do {
            updateState();
            THREAD_yield(0);
        } while (!isPreloadedStateReady());
        if (cGameComm_mGameComm != 0)
            cGameComm_mGameComm->syncWait();
        if (cBENewRaceInterface_newRace.cGamePath == 0) // the two branches are the same in retail
            setState(kGFSM_TrackStart, 0, false);
        else
            setState(kGFSM_TrackStart, 0, false);
    }
    AIVisualEffectsMan = new ("AIVisualEffectsMan", 0, 0) cAIVisualEffectsObjNode(kBucket_AIEffects);
    VisualEffectsMan = new ("VisualEffectsMan", 0, 0) cVisualEffectsObjNode(kBucket_Effects);
    SSXStatsMan = new ("SSXStatsMan", 0, 0) cSSXStatsObjNode(kBucket_Stats);
}
#endif

//100%
INCLUDE_ASM("main/game", loadTrack__5cGame);
#ifdef SKIP_ASM
#ifdef HOST
// The host's fog-particle renderer (host/gfx): the PS2 class draws on the scratchpad and the GIF and reads
// cPS2GraphicsMan's own matrices, which a host renderer does not have. Retail has no factory here.
cFogParticleMan* cFogParticleMan_construct();
#endif /* HOST */

/** Opens the world's files and streams the section the riders start in. */
void cGame::loadTrack()
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    cBXString bigfilename;
    if (cBENewRaceInterface::bIsBamLocation)
        bigfilename = "data/worlds/" + cBXString(newRace->getLocation()->bigfileName);
    else
        bigfilename = "data/worlds/" + cBXString(newRace->getLocation()->fileName);
    mpTrackBigFile->open((bigfilename + ".big").Str, 0);
    World->load(bigfilename.Str, BXNash);
    SkyBox = new ("SkyBox", 0, 0) cSkyBox;
    SectionMan = new ("SectionMan", 0, 0) cSectionMan(this);
    SurfPropCache = new ("SurfPropCache", 0, 0) cSurfPropCache;
    SurfPropCache->init();
    WorldSound = new ("cWorldSound", 0, 0) cWorldSound(false);
    BXNash->initTheAIFwdDiffCache();
    cBXString filename;
    World->m_pWorldCache->m_StreamMan.m_bLimitBandWidth = false;
    filename = "data/worlds/" + cBXString(newRace->getLocation()->fileName);
    int locationID = newRace->getLocation()->locationID;
    SectionMan->activate(locationID, kSMMode_None);
    SectionMan->m_bTriggerSkySwap = true;
    while (!SectionMan->isLoaded(locationID)) {
        SectionMan->update();
        World->update();
        THREAD_yield(0);
    }
    World->m_pWorldCache->m_StreamMan.m_bLimitBandWidth = true;
    gCamTriggerMan.loadTriggersIfNotStreaming(("|" + filename + ".cam").Str);
#ifdef HOST
    FogMan = cFogParticleMan_construct();
#else
    FogMan = new ("cPS2FogParticleMan", 0, 0) cPS2FogParticleMan;
#endif /* HOST */
    LensFxMan = cLensFxMan_construct();
    cRenderStateMan::init();
}
#endif

//100%
INCLUDE_ASM("main/game", purge__5cGame);
#ifdef SKIP_ASM
/** Sends an online event's result to the back end, then takes everything apart that load built. */
void cGame::purge()
{
    cBE::setState(0);
    cBEInterface* network = SSXApp->BE->getInterface(kInt_Network);
    if (cBENetworkInterface_networkOpt.bIsNetworkGame && cBENetworkInterface_networkOpt.bIsRankedGame) {
        // The host is rider 0 on both machines.
        int isHost = cBENetworkInterface_networkOpt.bIsHost;
        int opponent = isHost != 0;
        cBENetworkInterface_networkOpt.MyStats = SSXApp->Game->AI->getRider(isHost == 0)->mMetrix->Totals;
        cBENetworkInterface_networkOpt.OpponentStats = SSXApp->Game->AI->getRider(opponent)->mMetrix->Totals;
        network->submit();
    }
    gCamTriggerMan.cleanupOnExit();
    GrMan->FlushRenderer();
    SSXApp->mFEAsyncManager->FlushFEAsyncTextures();
    ScriptEngine->ForceEndScriptsAll();
    delete UI;
    delete InputSync;
    CutSceneTransitionMan->ForceToRegularMode();
    SurfPropCache->purge();
    operator_delete((int*)SurfPropCache);
    delete SkyBox;
    delete FogMan;
    delete LensFxMan;
    PC_HOOK(marathon_paths_end, gPaths); // PC: a Marathon run's other path systems freed (pc/net/marathon.cpp)
    ((cPathSys*)gPaths)->purgePaths();
    BXNash->purgeTheAIFwdDiffCache();
    delete MenuSys;
    gBucketMan.mergeBucket(kBucket_WorldObjects);
    gBucketMan.purge();
    delete WScriptMan;
    delete CrowdMan2d;
    delete CrowdMan3d;
    delete MultiParticleMan;
    delete PlaybackMan;
    delete InstanceMan;
    gCamTriggerMan.purge();
    cRenderStateMan::purge();
    delete ViewMan;
    delete AI;
    delete Replay;
    delete StreamPause;
    delete SectionMan;
    delete FXLoader;
    delete WorldLightMan;
    delete World;
    delete OcclusionMan;
    delete mpTrackBigFile;
    operator_delete((int*)LoadIndicator);
    delete DebugFont;
    delete BXNash;
    GrMan->PurgeCharModels();
    GrMan->RemoveTexture(mBoxTextureID);
    GrMan->PurgeTextures();
    cIrradianceDataBase::TheDataBase.Purge();
    SSXApp->Game = 0;
    delete WorldSound;
    gWorldTriggerManager->Reset();
    PC_HOOK(game_purge, this); // PC: an imported track's sound banks detached before the purge frees them (pc/tracks)
    gSSXAudio->InGameDeInit();
    gSSXAudio->InGamePurge();
    ScriptEngine->Purge();
    cGarbageMan::Purge();
    cPauseState::StackIdx = 0;
    cAppMan_TheAppMan->mLock30Fps = 0;
}
#endif

//100%
INCLUDE_ASM("main/game", gainFocus__5cGame);
#ifdef SKIP_ASM
void cGame::gainFocus()
{
    PC_HOOK(game_focus, this); // PC: the same, once the menus are purged (pc/net/heapbase.cpp)
    SSXApp->FELocale->unloadFE();
    cOVStateManager_mpPDATemplate = 0;
    LoadIndicator->Init();
    ScriptEngine->Init();
    cBezierMan_TheBezierMan->ClearPatches();
    cBezierMan_TheBezierMan->Reset();
    GrMan->UploadTextures();
    World->init();
    gWorldTriggerManager->Reset();
    gSSXAudio->InGameInit();
    cDepthFog::m_Enable = 1;
    cScreenTint::m_Enable = 1;
    cLightGlow::m_Enable = 1;
}
#endif

//100%
INCLUDE_ASM("main/game", resetWorld__5cGame);
#ifdef SKIP_ASM
/** Puts the mountain back as it was at the start, and starts its scripts and missions again. */
void cGame::resetWorld()
{
    PlaybackMan->restart();
    WScriptMan->initMissions();
    gBucketMan.mergeBucket(kBucket_WorldObjects);
    gBucketMan.purgeBucket(kBucket_WorldObjects);
    gBucketMan.purgeBucket(8);
    AI->getFocusMan()->reset();
    cAvalanche::reset();
    World->resetMap();
    cWScriptMan::TheWScriptMan->runGlobalScripts();
    WScriptMan->setupMissions();
}
#endif

//100%
INCLUDE_ASM("main/game", partialRestart__5cGame);
#ifdef SKIP_ASM
/** Everything a restart puts back but the game mode, the boost and the state: a new heat needs those as they are. */
void cGame::partialRestart()
{
    PlaybackMan->restart();
    WScriptMan->initMissions();
    gBucketMan.mergeBucket(kBucket_WorldObjects);
    gBucketMan.purgeBucket(kBucket_WorldObjects);
    gBucketMan.purgeBucket(8);
    AI->restart(AIS_PreRace);
    cAvalanche::reset();
    ViewMan->snapAll();
    World->resetMap();
    Replay->reset();
    ScriptEngine->Restart();
    cCamera::onRestart();
    CrowdMan2d->restart();
    CrowdMan3d->clearAllBlocks();
    MultiParticleMan->reset();
    cUIState* hud = UI->mStateStack.findState(GetHashValue32("hud"));
    if (hud != 0)
        hud->handleEvent(7, 0);
    cWScriptMan::TheWScriptMan->runGlobalScripts();
    WScriptMan->setupMissions();
    cAudioInterface::bxAudio()->PartialRestart();
}
#endif

//100%
INCLUDE_ASM("main/game", restart__5cGame);
#ifdef SKIP_ASM
/** Restarts the event from its opening. A boost won by the last heat's place is lost. */
void cGame::restart()
{
    partialRestart();
    SSXApp->GameModeMan->restartHeat();
    for (int i = 0; i < AI->getNumRiders(); i++)
        AI->getRider(i)->BoostPowerBar = 0.0f;
    setState(kGFSM_EventStart, cGFEventStartState::keStartUpFlag_Restart, true);
    cAudioInterface::bxAudio()->RestartEvent();
}
#endif

//100%
INCLUDE_ASM("main/game", sectionLoaded__5cGameUi);
#ifdef SKIP_ASM
/** The new ground may change what the riders look at: the focus manager has to look again. */
void cGame::sectionLoaded(unsigned int)
{
    if (AI != 0 && AI->getFocusMan() != 0)
        AI->getFocusMan()->LastUpdateTick = -1;
}
#endif

//100%
INCLUDE_ASM("main/game", sectionUnloading__5cGameUi);
#ifdef SKIP_ASM
/** Removes all that stands in, or points into, a section that is about to go. */
void cGame::sectionUnloading(unsigned int sectionId)
{
    cRailManNode_unloadSection(sectionId);
    TheCrowdMan2d->releaseSectionQuads(sectionId);
    TheCrowdMan3d->removeSectionMembers(sectionId);
    cMultiParticleMan::TheMultiParticleMan->unloadSection(sectionId);
    gBucketMan.mergeBucket(kBucket_WorldObjects);
    gBucketMan.purgeBucket1(kBucket_WorldObjects, sectionId);
    gBucketMan.purgeBucket1(8, sectionId);
    if (AI != 0 && AI->getFocusMan() != 0) {
        AI->getFocusMan()->purgesection(sectionId);
        AI->getFocusMan()->purgesection(0x80);
    }
    WScriptMan->unloadSection(sectionId);
}
#endif

//100%
INCLUDE_ASM("main/game", loadWScriptManSection__5cGameUi);
#ifdef SKIP_ASM
/** Starts a section's scripts, if they have been loaded already. */
void cGame::loadWScriptManSection(unsigned int sectionId)
{
    if (cWorld_m_pTheWorld->m_pWScriptCache->isLoaded(sectionId))
        cWScriptMan::TheWScriptMan->loadSection(sectionId);
}
#endif

//100%
INCLUDE_ASM("main/game", cGame_exit);
#ifdef SKIP_ASM
/** Leaves for the front end or, with @p reEntry, for the load of another event. */
void cGame::exit(bool reEntry)
{
    Replay->stopAutoReplay();
    setState(kGFSM_End, 0, false);
    if (cGameComm_mGameComm != 0)
        cGameComm_mGameComm->gameExit();
    if (VoipMan != 0)
        VoipMan->disconnect();
    if (reEntry)
        SSXApp->setNextModule(new ("PreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
    else
        SSXApp->setNextModule(new ("PreFELoad", 0x100, 0) cPreFELoadScreen);
}
#endif

//100%
INCLUDE_ASM("main/game", startReplay__5cGame);
#ifdef SKIP_ASM
void cGame::startReplay()
{
    cPauseState::push(kPauseState_Replay);
    Replay->startReplay(0, false, false);
    MenuSys->activate(0);
}
#endif

//100%
INCLUDE_ASM("main/game", stopReplay__5cGame);
#ifdef SKIP_ASM
void cGame::stopReplay()
{
    Replay->stopReplay();
    MenuSys->activate(1);
    MenuSys->popMenu();
    cPauseState::pop();
}
#endif

//100%
INCLUDE_ASM("main/game", renderBuckets__5cGame);
#ifdef SKIP_ASM
void cGame::renderBuckets()
{
    for (int i = 0; i < 6; i++)
        gBucketMan.renderBucket(gRenderBuckets[i]);
}
#endif

//100%
INCLUDE_ASM("main/game", getTransitionMan__5cGamei);
#ifdef SKIP_ASM
cTransitionMan* cGame::getTransitionMan(int viewIndex)
{
    return TransitionMan[viewIndex];
}
#endif

//100%
INCLUDE_ASM("main/game", getSplashManager__5cGamei);
#ifdef SKIP_ASM
cSplashManager* cGame::getSplashManager(int viewIndex)
{
    return SplashManager[viewIndex];
}
#endif

//100%
INCLUDE_ASM("main/game", update__5cGame);
#ifdef SKIP_ASM
/** One tick of the game. What holds it (a fade, the streamer, a menu) returns false and ends the tick there. */
void cGame::update()
{
    if (PC_HOOK_HANDLED(race_hold, this)) // PC: a descriptor race's load barrier, its intro's end (pc/net/race.cpp)
        return;
    PC_HOOK(update_begin, this); // PC: online rollback's frame boundary: snapshots, the sync test (pc/net/rollback.cpp)
    // 30 pictures a second with two views, and where the world painter asks for it (a sky box rotation of 1).
    if (ViewMan->getNumView() >= cGameViewMan::kTwoViews)
        cAppMan_TheAppMan->mLock30Fps = 1;
    else
        cAppMan_TheAppMan->mLock30Fps = cRenderStateMan::SkyBoxRotation(eRSCamera0) > 0.9f;
    PC_HOOK(game_lock30fps, &cAppMan_TheAppMan->mLock30Fps, ViewMan->m_uiNumView); // PC: pc/framerate.cpp
    preUpdateOnline();
    ScriptEngine->UpdateLoad();
    if (updateScreenFade() && updateStreamLoading()) {
        if (InputSync != 0)
            InputSync->preupdate();
        if (updateUI()) {
            updateAI();
            updateVibration();
        }
        if (InputSync != 0)
            InputSync->postupdate();
    }
    postUpdateOnline();
    if (SSXApp->mFEAsyncManager != 0)
        SSXApp->mFEAsyncManager->Update();
    updateTimedMessages();
    LoadIndicator->Update();
    PC_HOOK(update_end, this); // PC: online rollback's frame end: the frame's sound calls (pc/net/sndseam.cpp)
}
#endif

//100%
INCLUDE_ASM("main/game", func_00230E90);
#ifdef SKIP_ASM
extern "C" void func_00230E90(void) {

}
#endif

//100%
INCLUDE_ASM("main/game", loseFocus__5cGame);
#ifdef SKIP_ASM
/** @return false while the streamer is still busy or the picture still fades; the application then asks again. */
bool cGame::loseFocus()
{
    if (!StreamPause->Flush())
        return false;
    if (!cFadeScreen::loseFocus())
        return false;
    GrMan->SetScreenClearColour(tRGB(0.0f, 0.0f, 0.0f));
    GrMan->SetNumViews(1);
    cDepthFog::m_Enable = 0;
    cScreenTint::m_Enable = 0;
    cLightGlow::m_Enable = 0;
    ScriptEngine->DeInit();
    LoadIndicator->DeInit();
    return true;
}
#endif

//100%
INCLUDE_ASM("main/game", updateState__5cGame);
#ifdef SKIP_ASM
/** Runs the current state, starts and runs a preload that was asked for, and then changes to the state asked for. */
void cGame::updateState()
{
    SSXApp->BE->getInterface(kInt_Network);
    if (!cBENetworkInterface_networkOpt.bIsNetworkGame && ControllerUnplugged != 0)
        return;
    if (cPauseState::isPaused(cPauseState::kStopGameFlow))
        return;
    // The gate's countdown stops as soon as another state is asked for.
    if (mCurrentState != 0 && (mCurrentStateID != kGFSM_Gate || mPendingStateID == 0))
        mCurrentState->update();

    if (mPendingPreloadStateID != 0) {
        switch (mPendingPreloadStateID) {
        case kGFSM_EventStart: mPreloadingState = &mEventStartState; break;
        case kGFSM_PreEvent: mPreloadingState = &mPreEventState; break;
        case kGFSM_Gate: mPreloadingState = &mGateState; break;
        case kGFSM_Riding: mPreloadingState = &mRidingState; break;
        case kGFSM_Finishline: mPreloadingState = &mFinishlineState; break;
        case kGFSM_End: mPreloadingState = &mEndState; break;
        case kGFSM_PostEvent: mPreloadingState = &mPostEventState; break;
        case kGFSM_EndWait: mPreloadingState = &mEndWaitState; break;
        case kGFSM_TransportWait: mPreloadingState = &mTransportWaitState; break;
        case kGFSM_TrackStart: mPreloadingState = &mTrackStartState; break;
        case kGFSM_SectionLoad: mPreloadingState = &mSectionLoadState; break;
        case kGFSM_Podium: mPreloadingState = &mPodiumState; break;
        case kGFSM_NextHeat: mPreloadingState = &mNextHeatState; break;
        case kGFSM_UserSelect: mPreloadingState = &mUserSelectState; break;
        case kGFSM_SessionTeleport: mPreloadingState = &mSessionTeleportState; break;
        case kGFSM_ReplayStart: mPreloadingState = &mReplayStartState; break;
        }
        mPreloadStateID = mPendingPreloadStateID;
        mPendingPreloadStateID = 0;
        mPreloadingState->preloadInit();
    }
    if (mPreloadingState != 0)
        mPreloadingState->preloadUpdate();

    int pendingStateID = mPendingStateID;
    if (pendingStateID == 0)
        return;
    int pendingStateStartupFlag = mPendingStateStartupFlag;
    if (mCurrentState != 0)
        mCurrentState->loseFocus();
    mPrevStateID = mCurrentStateID;
    mPrevState = mCurrentState;
    switch (pendingStateID) {
    case kGFSM_EventStart: mCurrentState = &mEventStartState; mCurrentStateID = kGFSM_EventStart; break;
    case kGFSM_PreEvent: mCurrentState = &mPreEventState; mCurrentStateID = kGFSM_PreEvent; break;
    case kGFSM_Gate: mCurrentState = &mGateState; mCurrentStateID = kGFSM_Gate; break;
    case kGFSM_Riding: mCurrentState = &mRidingState; mCurrentStateID = kGFSM_Riding; break;
    case kGFSM_Finishline: mCurrentState = &mFinishlineState; mCurrentStateID = kGFSM_Finishline; break;
    case kGFSM_End: mCurrentState = &mEndState; mCurrentStateID = kGFSM_End; break;
    case kGFSM_PostEvent: mCurrentState = &mPostEventState; mCurrentStateID = kGFSM_PostEvent; break;
    case kGFSM_EndWait: mCurrentState = &mEndWaitState; mCurrentStateID = kGFSM_EndWait; break;
    case kGFSM_TransportWait: mCurrentState = &mTransportWaitState; mCurrentStateID = kGFSM_TransportWait; break;
    case kGFSM_TrackStart: mCurrentState = &mTrackStartState; mCurrentStateID = kGFSM_TrackStart; break;
    case kGFSM_SectionLoad: mCurrentState = &mSectionLoadState; mCurrentStateID = kGFSM_SectionLoad; break;
    case kGFSM_Podium: mCurrentState = &mPodiumState; mCurrentStateID = kGFSM_Podium; break;
    case kGFSM_NextHeat: mCurrentState = &mNextHeatState; mCurrentStateID = kGFSM_NextHeat; break;
    case kGFSM_UserSelect: mCurrentState = &mUserSelectState; mCurrentStateID = kGFSM_UserSelect; break;
    case kGFSM_SessionTeleport:
        mCurrentState = &mSessionTeleportState;
        mCurrentStateID = kGFSM_SessionTeleport;
        break;
    case kGFSM_ReplayStart: mCurrentState = &mReplayStartState; mCurrentStateID = kGFSM_ReplayStart; break;
    }
    mPendingStateID = 0;
    mPendingStateStartupFlag = 0;
    if (mPreloadStateID == mCurrentStateID) {
        mPreloadStateID = 0;
        mPreloadingState = 0;
    }
    if (mCurrentState != 0) {
        ViewMan->updateViewState();
        mCurrentState->gainFocus(pendingStateStartupFlag);
    }
}
#endif

//100%
INCLUDE_ASM("main/game", cGame_setState);
#ifdef SKIP_ASM
/** Asks for a new state, which begins with the next updateState or, with @p bForce, now. */
void cGame::setState(int iNextState, int startupFlag, bool bForce)
{
    mPendingStateID = iNextState;
    mPendingStateStartupFlag = startupFlag;
    if (bForce)
        updateState();
}
#endif

//100%
INCLUDE_ASM("main/game", setPreloadState__5cGamei);
#ifdef SKIP_ASM
void cGame::setPreloadState(int iNextState)
{
    mPendingPreloadStateID = iNextState;
}
#endif

//100%
INCLUDE_ASM("main/game", cancelPreloadingState__5cGame);
#ifdef SKIP_ASM
void cGame::cancelPreloadingState()
{
    if (mPendingPreloadStateID != 0)
        mPendingPreloadStateID = 0;
    if (mPreloadStateID != 0) {
        mPreloadingState->preloadCancel();
        mPreloadStateID = 0;
        mPreloadingState = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/game", isPreloadedStateReady__5cGame);
#ifdef SKIP_ASM
bool cGame::isPreloadedStateReady()
{
    if (mPendingPreloadStateID != 0)
        return false;
    if (mPreloadingState == 0)
        return true;
    return mPreloadingState->isPreloadComplete();
}
#endif

//100%
INCLUDE_ASM("main/game", doNextState__5cGame);
#ifdef SKIP_ASM
void cGame::doNextState()
{
    if (mCurrentState != 0)
        mCurrentState->gotoNextState();
}
#endif

//100%
INCLUDE_ASM("main/game", writeToReplayFrame__5cGameP15cReplayFramePtr);
#ifdef SKIP_ASM
/** Saves all states but the replay start state. */
void cGame::writeToReplayFrame(cReplayFramePtr* stream)
{
    FlagManager->writeToReplayFrame(stream);
    SnowFall->writeToReplayFrame(stream);
    stream->write((const char*)&mCurrentStateID, sizeof(mCurrentStateID));
    stream->write((const char*)&mPrevStateID, sizeof(mPrevStateID));
    stream->write((const char*)&mPendingStateID, sizeof(mPendingStateID));
    stream->write((const char*)&mPendingStateStartupFlag, sizeof(mPendingStateStartupFlag));
    mEventStartState.writeToReplayFrame(stream);
    mPreEventState.writeToReplayFrame(stream);
    mGateState.writeToReplayFrame(stream);
    mRidingState.writeToReplayFrame(stream);
    mFinishlineState.writeToReplayFrame(stream);
    mEndState.writeToReplayFrame(stream);
    mPostEventState.writeToReplayFrame(stream);
    mEndWaitState.writeToReplayFrame(stream);
    mTransportWaitState.writeToReplayFrame(stream);
    mTrackStartState.writeToReplayFrame(stream);
    mSectionLoadState.writeToReplayFrame(stream);
    mPodiumState.writeToReplayFrame(stream);
    mNextHeatState.writeToReplayFrame(stream);
    mUserSelectState.writeToReplayFrame(stream);
    mSessionTeleportState.writeToReplayFrame(stream);
}
#endif

//100%
INCLUDE_ASM("main/game", readFromReplayFrame__5cGameP15cReplayFramePtr);
#ifdef SKIP_ASM
void cGame::readFromReplayFrame(cReplayFramePtr* stream)
{
    FlagManager->readFromReplayFrame(stream);
    SnowFall->readFromReplayFrame(stream);
    stream->read((char*)&mCurrentStateID, sizeof(mCurrentStateID));
    stream->read((char*)&mPrevStateID, sizeof(mPrevStateID));
    stream->read((char*)&mPendingStateID, sizeof(mPendingStateID));
    stream->read((char*)&mPendingStateStartupFlag, sizeof(mPendingStateStartupFlag));
    mEventStartState.readFromReplayFrame(stream);
    mPreEventState.readFromReplayFrame(stream);
    mGateState.readFromReplayFrame(stream);
    mRidingState.readFromReplayFrame(stream);
    mFinishlineState.readFromReplayFrame(stream);
    mEndState.readFromReplayFrame(stream);
    mPostEventState.readFromReplayFrame(stream);
    mEndWaitState.readFromReplayFrame(stream);
    mTransportWaitState.readFromReplayFrame(stream);
    mTrackStartState.readFromReplayFrame(stream);
    mSectionLoadState.readFromReplayFrame(stream);
    mPodiumState.readFromReplayFrame(stream);
    mNextHeatState.readFromReplayFrame(stream);
    mUserSelectState.readFromReplayFrame(stream);
    mSessionTeleportState.readFromReplayFrame(stream);

    switch (mCurrentStateID) {
    case kGFSM_Null: mCurrentState = 0; break;
    case kGFSM_EventStart: mCurrentState = &mEventStartState; break;
    case kGFSM_PreEvent: mCurrentState = &mPreEventState; break;
    case kGFSM_Gate: mCurrentState = &mGateState; break;
    case kGFSM_Riding: mCurrentState = &mRidingState; break;
    case kGFSM_Finishline: mCurrentState = &mFinishlineState; break;
    case kGFSM_End: mCurrentState = &mEndState; break;
    case kGFSM_PostEvent: mCurrentState = &mPostEventState; break;
    case kGFSM_EndWait: mCurrentState = &mEndWaitState; break;
    case kGFSM_TransportWait: mCurrentState = &mTransportWaitState; break;
    case kGFSM_TrackStart: mCurrentState = &mTrackStartState; break;
    case kGFSM_SectionLoad: mCurrentState = &mSectionLoadState; break;
    case kGFSM_Podium: mCurrentState = &mPodiumState; break;
    case kGFSM_NextHeat: mCurrentState = &mNextHeatState; break;
    case kGFSM_UserSelect: mCurrentState = &mUserSelectState; break;
    case kGFSM_SessionTeleport: mCurrentState = &mSessionTeleportState; break;
    case kGFSM_ReplayStart: mCurrentState = &mReplayStartState; break;
    default:
        mCurrentState = 0;
        mCurrentStateID = kGFSM_Null;
        break;
    }
    switch (mPrevStateID) {
    case kGFSM_EventStart: mPrevState = &mEventStartState; break;
    case kGFSM_PreEvent: mPrevState = &mPreEventState; break;
    case kGFSM_Gate: mPrevState = &mGateState; break;
    case kGFSM_Riding: mPrevState = &mRidingState; break;
    case kGFSM_Finishline: mPrevState = &mFinishlineState; break;
    case kGFSM_End: mPrevState = &mEndState; break;
    case kGFSM_PostEvent: mPrevState = &mPostEventState; break;
    case kGFSM_EndWait: mPrevState = &mEndWaitState; break;
    case kGFSM_TransportWait: mPrevState = &mTransportWaitState; break;
    case kGFSM_TrackStart: mPrevState = &mTrackStartState; break;
    case kGFSM_SectionLoad: mPrevState = &mSectionLoadState; break;
    case kGFSM_Podium: mPrevState = &mPodiumState; break;
    case kGFSM_NextHeat: mPrevState = &mNextHeatState; break;
    case kGFSM_UserSelect: mPrevState = &mUserSelectState; break;
    case kGFSM_SessionTeleport: mPrevState = &mSessionTeleportState; break;
    case kGFSM_ReplayStart: mPrevState = &mReplayStartState; break;
    default:
        mPrevStateID = kGFSM_Null;
        // fall through
    case kGFSM_Null:
        mPrevState = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/game", activatePauseMenu__5cGameb);
#ifdef SKIP_ASM
/**
 * Asks the pads of this machine's players whether the pause menu should open, and remembers whose it is. A pad that
 * was pulled out pauses too; its menu belongs to whoever pressed the button, or to the first player with a pad.
 */
bool cGame::activatePauseMenu(bool)
{
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mDisplayError > 0)
        return false;
    if (PC_HOOK_HANDLED(pause_hold, this)) return false; // PC: online, none before the start (pc/net/pause.cpp)
    int newunplugged = 0; // a bit for each pad
    cBENewPlayerInterface* playerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    int pauseowner = -1;
    if (Replay->isLoaded()) {
        int ctrlId = Replay->PadNum;
        cInput* input = SSXApp->Inputs[ctrlId];
        if (!input->isActive())
            newunplugged = 1 << ctrlId;
        else if (!cMoviePlayer::m_isPlaying && input->getMenuButtonState())
            pauseowner = ctrlId;
    } else {
        for (int i = 0; i < AI->getNumPlayers(); i++) {
            if (AI->getPlayer(i)->mIsLocal) {
                int ctrlId = playerInt->getRiderCtrlID(i);
                PC_HOOK(pause_ctrl, &ctrlId); // PC: online, this machine's pad is port 0 (pc/net/pause.cpp)
                cInput* input = SSXApp->Inputs[ctrlId];
                if (!input->isActive())
                    newunplugged |= 1 << ctrlId;
                else if (pauseowner < 0 && !cMoviePlayer::m_isPlaying && input->getMenuButtonState())
                    pauseowner = ctrlId;
            }
        }
    }
    ControllerUnplugged = newunplugged;
    if (newunplugged) {
        if (pauseowner < 0) {
            pauseowner = 0;
            for (int i = 0; i < AI->getNumPlayers(); i++) {
                if (AI->getPlayer(i)->mIsLocal) {
                    int ctrlId = playerInt->getRiderCtrlID(i);
                    PC_HOOK(pause_ctrl, &ctrlId); // PC: online, this machine's pad is port 0 (pc/net/pause.cpp)
                    if (SSXApp->Inputs[ctrlId]->isActive()) {
                        pauseowner = ctrlId;
                        break;
                    }
                }
            }
        }
        PauseOwner = pauseowner;
        return true;
    }
    if (pauseowner >= 0) {
        cBE::getBE()->getInterface(kInt_Network);
        if (cBENetworkInterface_networkOpt.bIsNetworkGame || canUserActivatePauseMenu()) {
            PauseOwner = pauseowner;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/game", canUserActivatePauseMenu__5cGame);
#ifdef SKIP_ASM
/** Not while an event opens or ends, on the map, or in a cut scene that forbids it. */
bool cGame::canUserActivatePauseMenu()
{
    if (mPendingStateID != 0) {
        if (mPendingStateID == kGFSM_Finishline || mPendingStateID == kGFSM_UserSelect
            || mPendingStateID == kGFSM_EventStart || mPendingStateID == kGFSM_TrackStart)
            return false;
    }
    return ScriptEngine->IsPauseMenuAllowed() && mCurrentStateID != kGFSM_Finishline
           && mCurrentStateID != kGFSM_UserSelect && mCurrentStateID != kGFSM_EventStart
           && mCurrentStateID != kGFSM_TrackStart;
}
#endif
