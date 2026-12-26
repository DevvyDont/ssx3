#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "game.h"
#pragma implementation "gamestate.h"
#pragma implementation "pausestate.h"
#pragma implementation "ssxapp.h"
#pragma implementation "fadescreen.h"
#pragma implementation "loadscreens.h"
#pragma implementation "streampause.h"
#pragma implementation "gameobjnodes.h"
#pragma implementation "gamemodehandler.h"
#pragma implementation "mcoverlaymanager.h"
#pragma implementation "appman.h"
#pragma implementation "festateprogressive.h"
#endif
#include "vtable.h"
#include "common.h"
#include "bx/appman.h"
#include "main/game.h"
#include "main/streampause.h"
#include "bx/bxstring.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "main/ssxapp.h"
#include "ui/uithing.h"
#include "visualfx/aivisualeffectsman.h"
#include "ui/uiengine.h"
#include "ui/uiinput.h"
#include "wscript/missionmenuqueue.h"
#include "wscript/wscriptman.h"
#include "ui/uimenu.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#include "sound/ssxaudio.h"
#include "main/gameviewman.h"
#include "main/fadescreen.h"
#include "main/gamemodehandler.h"
#include "main/gameobjnodes.h"
#include "input/input.h"
#include "main/gamestate.h"
#include "main/sectionman.h"
#include "be/beintnewrace.h"
#include "main/loadscreens.h"
#include "movie/mcoverlaymanager.h"
#include "render/ps2graphicsman.h"
#include "main/gamemode.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "scripter/ssxscriptengine.h"
#include "fe/festateprogressive.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "input/padcache.h"
#include "main/inputsync.h"
#include "object/bucketman.h"
#include "replay/playbackman.h"
#include "replay/replay.h"
#include "ui/uiscreen.h"
#include "util/menusys.h"
#include "world/world.h"
#include "fe/hudradar.h"
#include "fe/ovstatemanager.h"
#include "fe/ovstates.h"
#include "main/ssxappdtor.h"
#include "seg/dirtynet.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "util/objectinterface.h"
#include "util/locale.h"
#include "ai/ridermetrix.h"
#include "ui/uiicon.h"
#include "be/beintnetwork.h"
#include "be/beintcharacter.h"
#include "be/beintoption.h"
#include "be/beintscore.h"
#include "be/beintstat.h"
#include "ui/uiprogress.h"
#include "fe/ovstate.h"
#include "fe/ovstatemap.h"
#include "libc.h"
#include "util/string16.h"
#include "seg/libgcc.h"
#ifdef SKIP_ASM
#include "game.inl"
#endif
#include "fe/festatememcard.h"

// The animation id that is none, as g++ stored it (all_in_one_scripter has the same).
struct tAnimID {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    tAnimID(int n) { a = n; b = n; }
};
extern tAnimID kAnimIDInvalid_main;

CFM_SAV_DECLARE(main)
WPR_DECLARE(main)

// The game itself.
extern cSSXApp TheApp __asm__("D_004C9428");

//100%
INCLUDE_ASM("main/all_in_one_main", __sti__all_in_one_main_cpp);
#ifdef SKIP_ASM
// What g++ makes of the constants of all these headers and of the application above: built before main, and the
// application taken down after it.
extern "C" void __sti__all_in_one_main_cpp(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            CFM_SAV_CONSTRUCT(main);
            new (&kAnimIDInvalid_main) tAnimID(-1);
            kNullNameField_main_word1 = 0;
            kNullNameField_main = 0;
            WPR_CONSTRUCT(main);
            cSSXApp_cSSXApp(&TheApp);
            cRandom_init((int*)GMrandom);
        } else {
            TheApp.cSSXApp::~cSSXApp();
        }
    }
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_5cGame);
#if !RETAIL_VTABLES
cGame::~cGame()
{
}
#endif /* !RETAIL_VTABLES */

// A second copy of cAppModule's destructor, purge and gainFocus. Nothing reaches them.

//100%
INCLUDE_ASM("main/all_in_one_main", func_002438B0);
#ifdef SKIP_ASM
extern "C" void func_002438B0(cAppModule* self, int flags)
{
    self->cAppModule::~cAppModule();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_002438E0);
#ifdef SKIP_ASM
extern "C" void func_002438E0()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_002438E8);
#ifdef SKIP_ASM
extern "C" void func_002438E8()
{
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_7cSSXApp);

HEADER_INCLUDE_ASM("main/all_in_one_main", getBE__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getRealFE__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getDebugFE__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getGame__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getFonts__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getFELocale__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getInput__7cSSXAppi);
HEADER_INCLUDE_ASM("main/all_in_one_main", getInputMap__7cSSXAppi);
HEADER_INCLUDE_ASM("main/all_in_one_main", getGameManager__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getUserName__7cSSXApp);

HEADER_INCLUDE_ASM("main/all_in_one_main", getPassword__7cSSXApp);

HEADER_INCLUDE_ASM("main/all_in_one_main", getNetMan__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getConsoleConfig__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getLoadIndicator__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getNumInputs__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", getLoadIconTextureID__C7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", setLoadIconTextureID__7cSSXAppi);
HEADER_INCLUDE_ASM("main/all_in_one_main", endFE__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", endGame__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", InGame__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", InFE__7cSSXApp);
HEADER_INCLUDE_ASM("main/all_in_one_main", GetFEAsyncManager__7cSSXApp);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_11cFadeScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", allowFade__11cFadeScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_15cPreStartScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", load__15cPreStartScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", __15cInitLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", activateProgressiveMode__15cInitLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_11cLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", __11cLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_12cStartScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_15cGameLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", __15cGameLoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", getTexttureID__15cGameLoadScreeni);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_13cFELoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", __13cFELoadScreen);

HEADER_INCLUDE_ASM("main/all_in_one_main", getTexttureID__13cFELoadScreeni);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", preloadInit__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", preloadUpdate__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", preloadCancel__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", gainFocus__10cGameStatei);

HEADER_INCLUDE_ASM("main/all_in_one_main", update__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", loseFocus__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", isPreloadComplete__10cGameState);

HEADER_INCLUDE_ASM("main/all_in_one_main", onWidgetEvent__10cGameStateP8cUIThingUi);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_11cGFEndState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFEndState_cGFEndState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_15cGFEndWaitState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_18cGFFinishlineState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_21cGFTransportWaitState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFTransportWaitState_cGFTransportWaitState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_18cGFEventStartState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_12cGFGateState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFGateState_cGFGateState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_14cGFRidingState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFRidingState_cGFRidingState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_18cGFTrackStartState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cGFNextHeatState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFNextHeatState_cGFNextHeatState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_23cGFSessionTeleportState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFSessionTeleportState_cGFSessionTeleportState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_18cGFUserSelectState);

HEADER_INCLUDE_ASM("main/all_in_one_main", setNextLocation__18cGFUserSelectStatei);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cGFSectionLoadState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cGFPreEventState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFPreEventState_cGFPreEventState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_17cGFPostEventState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFPostEventState_cGFPostEventState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_14cGFPodiumState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFPodiumState_cGFPodiumState);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cGFReplayStartState);

HEADER_INCLUDE_ASM("main/all_in_one_main", cGFReplayStartState_cGFReplayStartState);

//100%
INCLUDE_ASM("main/all_in_one_main", func_00244230);
#ifdef SKIP_ASM
extern "C" void func_00244230(void) {

}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_00244238);
#ifdef SKIP_ASM
extern "C" void func_00244238(void) {

}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", set__11cPauseState11tPauseState);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCurrentState__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getPreviousState__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCurrentStateInstance__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getNash__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getWorld__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getDebugFont__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getMenuSys__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getAI__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getUI__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getReplay__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getFXLoader__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getSurfPropCache__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getWorldSound__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getAIVisualEffectsObjNode__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getVisualEffectsObjNode__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCutSceneTransitionman__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getFlagManager__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getSnowFall__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getPlaybackMan__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getSectionMan__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getInputSync__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getSkyBox__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCrowdMan2d__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCrowdMan3d__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getMultiParticleMan__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getInstanceMan__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getOcclusionMan__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getWorldLightMan__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getLoadIndicator__C5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getControllerUnplugged__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getViewMan__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getGameView__5cGameUi);
HEADER_INCLUDE_ASM("main/all_in_one_main", getNumGameView__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCurrentRenderView__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCurrentRenderViewNum__5cGame);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cGenericStreamPause);

HEADER_INCLUDE_ASM("main/all_in_one_main", StreamFocusRender__19cGenericStreamPauseb);

HEADER_INCLUDE_ASM("main/all_in_one_main", Flush__19cGenericStreamPause);

//100%
INCLUDE_ASM("main/all_in_one_main", setPad__6cInputP9cInputPad);
#ifdef SKIP_ASM
// Sets an input's pad.
void cInput::setPad(cInputPad* inputPad)
{
    Pad = inputPad;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", setMap__6cInputP9cInputMap);
#ifdef SKIP_ASM
// Sets an input's input map.
void cInput::setMap(cInputMap* map)
{
    Map = map;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_21cVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", update__21cVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", render__21cVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", __16cGameModeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cGameModeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", setManager__16cGameModeHandlerP12cGameModeMan);

HEADER_INCLUDE_ASM("main/all_in_one_main", init__16cGameModeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", riderCheckpointHit__16cGameModeHandlerii);

HEADER_INCLUDE_ASM("main/all_in_one_main", riderGateHit__16cGameModeHandlerii);

HEADER_INCLUDE_ASM("main/all_in_one_main", raceFinish__16cGameModeHandleri);

HEADER_INCLUDE_ASM("main/all_in_one_main", getHeatScore__16cGameModeHandlerii);

HEADER_INCLUDE_ASM("main/all_in_one_main", writeToReplayFrame__16cGameModeHandlerP15cReplayFramePtr);

HEADER_INCLUDE_ASM("main/all_in_one_main", readFromReplayFrame__16cGameModeHandlerP15cReplayFramePtr);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cGMBigAirHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_14cGMRaceHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cGMMPRaceHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_17cGMMPSlopeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", writeToReplayFrame__17cGMMPSlopeHandlerP15cReplayFramePtr);

HEADER_INCLUDE_ASM("main/all_in_one_main", readFromReplayFrame__17cGMMPSlopeHandlerP15cReplayFramePtr);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_18cGMFreerideHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_14cGMTimeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cGMRivalTimeHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_20cGMRivalPointHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_15cGMPointHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_15cGMDebugHandler);

HEADER_INCLUDE_ASM("main/all_in_one_main", getMemCard__C17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", GetState__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", isInSaveOperation__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", isInDeleteOperation__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", isInLoadOperation__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", isCardStatusErrorUnacknowledged__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", hasCardStatusError__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", getCardLastState__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", forceCardStatusAck__17cMCOverlayManager);
HEADER_INCLUDE_ASM("main/all_in_one_main", getFirstCorruptFile__17cMCOverlayManager);

//100%
INCLUDE_ASM("main/all_in_one_main", setNewFileName__17cMCOverlayManagerPCUs);
#ifdef SKIP_ASM
void cMCOverlayManager::setNewFileName(const unsigned short* name)
{
    strcpy1(mNewFileName, name);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", setNewFileName__17cMCOverlayManagerPCc);
#ifdef SKIP_ASM
void cMCOverlayManager::setNewFileName(const char* name)
{
    strcpy3(mNewFileName, name);
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", getNewFileName__17cMCOverlayManager);

HEADER_INCLUDE_ASM("main/all_in_one_main", PollForFullCard__17cMCOverlayManagerb);
HEADER_INCLUDE_ASM("main/all_in_one_main", PollForUnformatted__17cMCOverlayManageri);
HEADER_INCLUDE_ASM("main/all_in_one_main", PollForNoCard__17cMCOverlayManageri);
HEADER_INCLUDE_ASM("main/all_in_one_main", ShowCardChangeNotify__17cMCOverlayManageri);
HEADER_INCLUDE_ASM("main/all_in_one_main", RetryToInit__17cMCOverlayManageri);

HEADER_INCLUDE_ASM("main/all_in_one_main", CallbackMemcard__17cMCOverlayManager);

HEADER_INCLUDE_ASM("main/all_in_one_main", CallbackFalse__17cMCOverlayManager);

HEADER_INCLUDE_ASM("main/all_in_one_main", CallbackTrue__17cMCOverlayManager);

HEADER_INCLUDE_ASM("main/all_in_one_main", Callbackpdate__17cMCOverlayManager);

//100%
INCLUDE_ASM("main/all_in_one_main", stopSyncInput__9cGameComm);
#ifdef SKIP_ASM
// Stops exchanging input with the peer: clears the game comm's mSyncInput.
void cGameComm::stopSyncInput()
{
    mSyncInput = 0;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", updateStreamFocus__5cGame);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_23cAIVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", update__23cAIVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", render__23cAIVisualEffectsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cSSXStatsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", update__16cSSXStatsObjNode);

HEADER_INCLUDE_ASM("main/all_in_one_main", render__16cSSXStatsObjNode);

//100%
INCLUDE_ASM("main/all_in_one_main", func_00244A38);
#ifdef SKIP_ASM
extern "C" void func_00244A38(void) {

}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", updateStreamLoading__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", updateUI__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", updateAI__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", preUpdateOnline__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", postUpdateOnline__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", updateScreenFade__5cGame);
HEADER_INCLUDE_ASM("main/all_in_one_main", updateVibration__5cGame);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cFEStateProgressive);

// ---- The questions about progressive scan, and the loading screens ----

extern char str_The_display_mode_has_been_switched_to_Pr[];
extern char str_The_display_mode_has_been_set_to_interla[];

// A state's screen, at its first frame.
static inline void openScreen(cUIState* state, const char* name)
{
    cUIEngine* engine = state->mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(state, GetHashValue32(name), 0);
    state->mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}

static inline cUIThing* findThing(cUIState* state, const char* name)
{
    return state->mpScreen->getObjectByHashName(GetHashValue32(name));
}

static inline cUIText* findText(cUIState* state, const char* name)
{
    return (cUIText*)findThing(state, name);
}

static inline cUIIcon* findIcon(cUIState* state, const char* name)
{
    return (cUIIcon*)findThing(state, name);
}

static inline bool isNamed(cUIThing* widget, const char* name)
{
    int id = widget->mHashName;
    return id == GetHashValue32(name);
}

static inline unsigned short* getLocaleText(const char* id)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(id));
}

#ifdef SKIP_ASM
// How much is loaded, on the screen's "%".
static inline void showLoadPercent(cUIState* state)
{
    unsigned short buf[100];
    cUIText* text = findText(state, "%");
    if (text != 0) {
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        text->setUnicodeString(buf);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__19cFEStateProgressive);
#ifdef SKIP_ASM
extern char str_Do_you_want_to_display_the_game_in_Progr[];

void cFEStateProgressive::onCreateScreen()
{
    openScreen(this, "supopup");
    cUIText* text = findText(this, "Title");
    if (text != 0) {
        text->setAsciiString(str_Do_you_want_to_display_the_game_in_Progr);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onWidgetEvent__19cFEStateProgressiveP8cUIThingUi);
#ifdef SKIP_ASM
// Yes switches the picture over. Both answers ask again on a popup, which takes progressive scan back when nobody can
// read it.
void cFEStateProgressive::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0 || Event != kONNEXT) {
        return;
    }
    if (isNamed(pWidget, "yes")) {
        cUIStateDisplayModePopup* popup =
            new ("cFEStateProgressiveVerifyPS2", 0, 0) cUIStateDisplayModePopup(mpEngine, 0);
        mpEngine->mStateStack.push(popup);
        cGraphicsMan_TheGraphicsMan->SetDTV(1);
    } else {
        cUIStateDisplayModePopup* popup =
            new ("cFEStateProgressiveVerifyPS2", 0, 0) cUIStateDisplayModePopup(mpEngine, 1);
        mpEngine->mStateStack.push(popup);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onWidgetMenu__19cFEStateProgressiveP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Answers the progressive-scan popup's menu query: 257 for cUIMenu::kONNEXT, else 0.
int cFEStateProgressive::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_14cGameLoadState);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__14cGameLoadState);
#ifdef SKIP_ASM
void cGameLoadState::onCreateScreen()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_MULTIPLAYER) {
        openScreen(this, "102MPMatch");
    } else {
        openScreen(this, "99QPEvent");
    }
    showPlayerStats(0);
    showPlayerStats(1);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__14cGameLoadStateb);
#ifdef SKIP_ASM
bool cGameLoadState::onGainTransition(bool refresh)
{
    showLoadPercent(this);
    if (refresh) {
        showPlayerStats(0);
        showPlayerStats(1);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__14cGameLoadStateP8cUIThing);
#ifdef SKIP_ASM
void cGameLoadState::onWidgetCreate(cUIThing* widget)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    bool isAlone = cBENewRaceInterface::getGamePath() != kGAMEPATH_MULTIPLAYER;
    if (isAlone) {
        widgetCreateQP(widget);
    } else {
        widgetCreateMultiP(widget);
    }
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_22cGameLoadStateOutLodge);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__22cGameLoadStateOutLodge);
#ifdef SKIP_ASM
void cGameLoadStateOutLodge::onCreateScreen()
{
    openScreen(this, "118loadoutlodge");
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__22cGameLoadStateOutLodgeP8cUIThing);

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__22cGameLoadStateOutLodgeb);
#ifdef SKIP_ASM
bool cGameLoadStateOutLodge::onGainTransition(bool)
{
    showLoadPercent(this);
    return false;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_21cGameLoadStateConquer);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__21cGameLoadStateConquer);
#ifdef SKIP_ASM
// Shows the player's own layout of the controller.
void cGameLoadStateConquer::onCreateScreen()
{
    openScreen(this, "110ctrl_load");
    const char* defaultPicture = "CtrlPS2_default";
    const char* proPicture = "CtrlPS2_pro";
    int controlConfig =
        ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->getControllerMapping(0);
    cUIThing* widget = findThing(this, defaultPicture);
    if (widget != 0) {
        widget->setVisible(controlConfig == 0);
    }
    widget = findThing(this, "default text");
    if (widget != 0) {
        widget->setVisible(controlConfig == 0);
    }
    widget = findThing(this, proPicture);
    if (widget != 0) {
        widget->setVisible(controlConfig != 0);
    }
    widget = findThing(this, "pro text");
    if (widget != 0) {
        widget->setVisible(controlConfig != 0);
    }
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__21cGameLoadStateConquerP8cUIThing);

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__21cGameLoadStateConquerb);
#ifdef SKIP_ASM
bool cGameLoadStateConquer::onGainTransition(bool)
{
    showLoadPercent(this);
    return false;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_16cFELoadHintState);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__16cFELoadHintState);
#ifdef SKIP_ASM
// The next of the 15 hints; the twelfth is left out.
void cFELoadHintState::onCreateScreen()
{
    openScreen(this, "101QPMPHints");
    int hint = hintCounter + 1;
    if (hint == 12) {
        hintCounter++;
        hint = hintCounter + 1;
    }
    char title[64];
    char body[64];
    sprintf(title, "kT_FEHINTTitle%d", hint);
    sprintf(body, "kT_FEHINTDES%d", hint);
    hintCounter = (hintCounter + 1) % 15;
    cUIText* text = findText(this, "hint title");
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32(title));
    }
    text = findText(this, "hint body");
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32(body));
    }
    cUIIcon* icon = findIcon(this, "Bitmap0000");
    if (icon != 0) {
        cFELoadScreen* loadScreen = mpParentModule;
        if (loadScreen != 0) {
            int textureId = loadScreen->mTexID[0];
            if (textureId != 0) {
                icon->setTexture(textureId);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__16cFELoadHintStateb);
#ifdef SKIP_ASM
bool cFELoadHintState::onGainTransition(bool)
{
    showLoadPercent(this);
    return false;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__16cFELoadHintStateP8cUIThing);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_12cFELoadState);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__12cFELoadState);
#ifdef SKIP_ASM
void cFELoadState::onCreateScreen()
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_MULTIPLAYER) {
        cUIEngine* engine = mpEngine;
        cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("103MPStat"), 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
            InitwidgetMultiP(0);
            InitwidgetMultiP(1);
        }
    } else {
        openScreen(this, "100QPStat");
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__12cFELoadStateb);
#ifdef SKIP_ASM
bool cFELoadState::onGainTransition(bool)
{
    showLoadPercent(this);
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__12cFELoadStateP8cUIThing);
#ifdef SKIP_ASM
void cFELoadState::onWidgetCreate(cUIThing* widget)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() != kGAMEPATH_MULTIPLAYER) {
        widgetCreateQP(widget);
    }
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_19cFELoadStateInLodge);

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__19cFELoadStateInLodge);
#ifdef SKIP_ASM
void cFELoadStateInLodge::onCreateScreen()
{
    openScreen(this, "117loadinlodge");
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", onWidgetCreate__19cFELoadStateInLodgeP8cUIThing);

//100%
INCLUDE_ASM("main/all_in_one_main", onGainTransition__19cFELoadStateInLodgeb);
#ifdef SKIP_ASM
bool cFELoadStateInLodge::onGainTransition(bool)
{
    showLoadPercent(this);
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cmpScores__12cGameModeManPCvT1);
#ifdef SKIP_ASM
// The higher score first.
int cGameModeMan::cmpScores(const void* a, const void* b)
{
    unsigned int scoreA = uiFinalScores[*(const int*)a];
    unsigned int scoreB = uiFinalScores[*(const int*)b];
    if (scoreB < scoreA)
        return -1;
    return scoreA != scoreB;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cmpTimes__12cGameModeManPCvT1);
#ifdef SKIP_ASM
// The shorter time first.
int cGameModeMan::cmpTimes(const void* a, const void* b)
{
    unsigned int timeA = uiFinalScores[*(const int*)a];
    unsigned int timeB = uiFinalScores[*(const int*)b];
    if (timeA < timeB)
        return -1;
    return timeA != timeB;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cmpRanks__12cGameModeManPCvT1);
#ifdef SKIP_ASM
// Turns iCharRank round: sorted by it, the riders' numbers become their places.
int cGameModeMan::cmpRanks(const void* a, const void* b)
{
    int rankA = iCharRank[*(const int*)a];
    int rankB = iCharRank[*(const int*)b];
    if (rankB < rankA)
        return 1;
    return -1;
}
#endif

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_12cStreamPause);

HEADER_INCLUDE_ASM("main/all_in_one_main", _$_24cUIStateDisplayModePopup);

#ifdef SKIP_ASM
// What is shown now, with one button to go on.
static inline void showDisplayMode(cUIStateDisplayModePopup* popup)
{
    cUIText* text = findText(popup, "Title");
    if (text != 0) {
        if (popup->mInterlaced == 0)
            text->setAsciiString(str_The_display_mode_has_been_switched_to_Pr);
        else
            text->setAsciiString(str_The_display_mode_has_been_set_to_interla);
    }
    cUIText* yesButton = findText(popup, "yes");
    if (yesButton != 0) {
        yesButton->setUnicodeStringByID(GetHashValue32("kT_CMNContinue"));
    }
    cUIThing* noButton = findThing(popup, "no");
    if (noButton != 0) {
        noButton->setVisible(0);
        noButton->setStatic(1);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onCreateScreen__24cUIStateDisplayModePopup);
#ifdef SKIP_ASM
void cUIStateDisplayModePopup::onCreateScreen()
{
    openScreen(this, "supopup");
    showDisplayMode(this);
    mConfirmTimer = 5 * 60;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onUpdate__24cUIStateDisplayModePopup);
#ifdef SKIP_ASM
// Without an answer in five seconds the picture goes back: a TV that can't show it leaves the player blind.
void cUIStateDisplayModePopup::onUpdate()
{
    if (mConfirmTimer != 0) {
        if (--mConfirmTimer == 0) {
            if (mInterlaced == 0) {
                mInterlaced = 1;
                showDisplayMode(this);
                cGraphicsMan_TheGraphicsMan->SetDTV(0);
            }
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup_onWidgetEvent);
#ifdef SKIP_ASM
void cUIStateDisplayModePopup::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget != 0 && Event == kONNEXT && isNamed(pWidget, "yes")) {
        cFEStateMemCard* state = new ("cFEStateMemCard", 0, 0) cFEStateMemCard(mpEngine);
        mpEngine->mStateStack.push(state);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", onWidgetMenu__24cUIStateDisplayModePopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
// Answers 257 to menu event kONNEXT and 0 to everything else (onWidgetMenu slot of cUIStateDisplayModePopup_vtbl).
int cUIStateDisplayModePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

extern "C" int cBENewRaceInterface_getLocationPeak1(void* newRace);
extern "C" int cBENewRaceInterface_getLocationName1(void* newRace);

// "PEAK-Course", as every loading screen names its place.
static inline void printLocation(unsigned short* text, const char* fmt, const char* peakId,
    cBENewRaceInterface* newRace)
{
    unsigned short* peakName = getLocaleText(peakId);
    sprintf2(text, fmt, peakName, cBENewRaceInterface_getLocationName1(newRace));
}

//100%
INCLUDE_ASM("main/all_in_one_main", widgetCreateMultiP__14cGameLoadStateP8cUIThing);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The place, and the event's title: the screen has one for each mode and all are hidden.
void cGameLoadState::widgetCreateMultiP(cUIThing* pWidget)
{
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    if (isNamed(pWidget, "Location Text")) {
        unsigned short text[100];
        memset(text, 0, sizeof(text));
        const char* fmt = "%s-%S";
        switch (cBENewRaceInterface_getLocationPeak1(newRace)) {
        case kPEAK_1:
            printLocation(text, fmt, "kT_Peak1name", newRace);
            break;
        case kPEAK_2:
            printLocation(text, fmt, "kT_Peak2name", newRace);
            break;
        case kPEAK_3:
            printLocation(text, fmt, "kT_Peak3name", newRace);
            break;
        }
        ((cUIText*)pWidget)->setUnicodeString(text);
        return;
    }
    switch (cBENewRaceInterface::getGameMode()) {
    case kGAMEMODE_RACE:
        if (isNamed(pWidget, "Title Multi Race"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (isNamed(pWidget, "Title Multi SS"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_BIGAIR:
        if (isNamed(pWidget, "Title Multi BA"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_HALFPIPE:
        if (isNamed(pWidget, "Title Multi SP"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_FREERIDE:
        if (isNamed(pWidget, "Title Multi Race"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (isNamed(pWidget, "Title Multi BC"))
            pWidget->setVisible(1);
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (isNamed(pWidget, "Title Multi BC"))
            pWidget->setVisible(1);
        break;
    }
}
#endif

// Every course's length and drop in feet, by eBELocationID.
struct tCourseFeet {
    int feet[17];
};
extern tCourseFeet kCourseLength __asm__("D_0047BAE0");
extern tCourseFeet kCourseDrop __asm__("D_0047BB28");
extern tBERuleOptionDB cBERules_mRules;

//100%
INCLUDE_ASM("main/all_in_one_main", widgetCreateQP__14cGameLoadStateP8cUIThing);
#ifdef SKIP_ASM
// As above, and what the course and the rider are like.
void cGameLoadState::widgetCreateQP(cUIThing* pWidget)
{
    tCourseFeet length = kCourseLength;
    tCourseFeet drop = kCourseDrop;
    cBENewRaceInterface* newRace = (cBENewRaceInterface*)cBE::getBE()->getInterface(kInt_Newrace);
    unsigned short text[100];
    unsigned short fmtA[100];
    unsigned short fmtB[100];
    if (isNamed(pWidget, "Location")) {
        memset(text, 0, sizeof(text));
        const char* fmt = "%s-%S";
        switch (cBENewRaceInterface_getLocationPeak1(newRace)) {
        case kPEAK_1:
            printLocation(text, fmt, "kT_Peak1name", newRace);
            break;
        case kPEAK_2:
            printLocation(text, fmt, "kT_Peak2name", newRace);
            break;
        case kPEAK_3:
            printLocation(text, fmt, "kT_Peak3name", newRace);
            break;
        }
        ((cUIText*)pWidget)->setUnicodeString(text);
        return;
    }
    switch (cBENewRaceInterface::getGameMode()) {
    case kGAMEMODE_RACE:
        if (isNamed(pWidget, "Title Quick Race")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (isNamed(pWidget, "Title Quick SS")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_BIGAIR:
        if (isNamed(pWidget, "Title Quick BA")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_HALFPIPE:
        if (isNamed(pWidget, "Title Quick SP")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_FREERIDE:
        if (isNamed(pWidget, "Title Quick Race")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (isNamed(pWidget, "Title Quick BC")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (isNamed(pWidget, "Title Quick BC")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    }
    switch (cBENewRaceInterface::getGameMode()) {
    case kGAMEMODE_RACE:
        if (isNamed(pWidget, "et_race")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (isNamed(pWidget, "et_SS")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_BIGAIR:
        if (isNamed(pWidget, "et_BA")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_HALFPIPE:
        if (isNamed(pWidget, "et_SP")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (isNamed(pWidget, "et_TChal")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (isNamed(pWidget, "et_PChal")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case kGAMEMODE_NUM:
        break;
    }
    switch (newRace->getLocationDifficulty(newRace->getLocationID())) {
    case 0:
        if (isNamed(pWidget, "ec_beg")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case 1:
        if (isNamed(pWidget, "ec_inter")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    case 2:
        if (isNamed(pWidget, "ec_expert")) {
            pWidget->setVisible(1);
            return;
        }
        break;
    }
    if (isNamed(pWidget, "vert drop percent")) {
        strcpy1(fmtA, getLocaleText("kT_OVRCMNNumberOfFeet"));
        sprintf1(text, fmtA, drop.feet[newRace->getLocationID()]);
        ((cUIText*)pWidget)->setUnicodeString(text);
    } else if (isNamed(pWidget, "cou leng percent")) {
        strcpy1(fmtB, getLocaleText("kT_OVRCMNNumberOfFeet"));
        sprintf1(text, fmtB, length.feet[newRace->getLocationID()]);
        ((cUIText*)pWidget)->setUnicodeString(text);
    } else if (isNamed(pWidget, "rider name")) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        ((cUIText*)pWidget)->setAsciiString((const char*)character->getShortName(newPlayer->getHumanRider(false)));
    } else if (isNamed(pWidget, "player rank num")) {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        cBEStatInterface* stat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
        strcpy1(fmtA, getLocaleText("kT_OVRCMNLevelNum"));
        int level = stat->getStatLevel(newPlayer->getHumanRider(false));
        int rider = newPlayer->getHumanRider(false);
        sprintf1(text, fmtA, cBERules_mRules.Bragging[rider].Level1Character ? 1 : level);
        ((cUIText*)pWidget)->setUnicodeString(text);
    } else if (isNamed(pWidget, "map box")) {
        cGameLoadScreen* loadScreen = mpParentModule;
        if (loadScreen != 0) {
            int textureId = loadScreen->mTexID[0];
            if (textureId != 0) {
                ((cUIIcon*)pWidget)->setTexture(textureId);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", showPlayerStats__14cGameLoadStatec);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline unsigned char* getOpponentAttributes() { return cBENetworkInterface_networkOpt.oppCharacterAttributes; }

// A rider's level, seven attributes and picture. The other side's come over the net; in a ranked game all are the same.
void cGameLoadState::showPlayerStats(char player)
{
    cBE::getBE()->getInterface(kInt_Newrace);
    if (cBENewRaceInterface::getGamePath() == kGAMEPATH_MULTIPLAYER) {
        // The widgets' names, with the digits to fill in: PLAYER+1 0 ATTRIBUTE, PLAYER, PLAYER ATTRIBUTE pb.
        char statName[] = "100";
        char pictureName[] = "0";
        char barName[] = "00pb";
        int stats[12]; // (seven used)
        char buf[32];
        unsigned short text[100];
        pictureName[0] = player + '0';
        statName[0] = player + '1';
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        int rider = newPlayer->getHumanRider(player != 0);
        cBEStatInterface* stat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
        int level = stat->getStatLevel(newPlayer->getHumanRider(player != 0));
        if (cBERules_mRules.Bragging[newPlayer->getHumanRider(player != 0)].Level1Character) {
            level = 1;
        }
        SSXApp->BE->getInterface(kInt_Network);
        if (cCommSystem_mCommSystem != 0 && (player == 1 || cBENetworkInterface_networkOpt.bIsRankedGame)) {
            if (cBENetworkInterface_networkOpt.bIsRankedGame) {
                level = 8;
                for (int i = 0; i < 7; i++) {
                    stats[i] = 40;
                }
            } else if (cBERules_mRules.Bragging[rider].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                int sum = 0;
                for (int i = 0; i < 7; i++) {
                    sum += cBENetworkInterface_networkOpt.oppCharacterAttributes[i];
                }
                level = sum / (7 * 5);
                unsigned char* attributes = getOpponentAttributes();
                for (int i = 0; i < 7; i++) {
                    stats[i] = attributes[i];
                }
            }
        } else {
            if (cBERules_mRules.Bragging[rider].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                stats[0] = stat->getAccel(rider);
                stats[1] = stat->getEdging(rider);
                stats[2] = stat->getSpeed(rider);
                stats[3] = stat->getSpin(rider);
                stats[4] = stat->getStability(rider);
                stats[5] = stat->getToughness(rider);
                stats[6] = stat->getTrick(rider);
            }
        }
        const char* fmt = "%d";
        cUIText* levelText;
        if (player == 0) {
            levelText = findText(this, "ranking00");
        } else {
            levelText = findText(this, "ranking01");
        }
        sprintf(buf, fmt, level);
        if (levelText != 0) {
            levelText->setAsciiString(buf);
        }
        for (int i = 0; i < 7; i++) {
            statName[2] = i + '0';
            cUIText* label = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(statName));
            barName[0] = player + '0';
            barName[1] = i + '0';
            cUIProgress* bar = (cUIProgress*)mpScreen->getObjectByHashName(GetHashValue32(barName));
            if (label != 0 && bar != 0) {
                int value = stats[i];
                int statLevel = value / 5;
                sprintf1(text, getLocaleText("kT_CMNLvNum"), statLevel);
                label->setVisible(1);
                label->setUnicodeString(text);
                bar->mNumValues = 55;
                bar->setValue(value);
            }
        }
        cUIIcon* picture = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32(pictureName));
        cGameLoadScreen* loadScreen = mpParentModule;
        if (loadScreen != 0 && picture != 0) {
            int textureId = loadScreen->mTexID[player];
            if (textureId != 0) {
                picture->setTexture(textureId);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", InitwidgetMultiP__12cFELoadStatec);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// One side of the results of the last event, 0 left or 1 right. Online the client swaps them, so that both machines
// show the same.
void cFELoadState::InitwidgetMultiP(char player)
{
    // The widgets' names begin with their side.
    char placeName[] = "1 Player rank numb";
    char levelName[] = "1 rank";
    char timeName[] = "1 time";
    char knockdownsName[] = "1knockdowns";
    char wipeoutsName[] = "1wipeouts";
    char tricksName[] = "1tricks";
    char handplantsName[] = "1handplants";
    char ubertricksName[] = "1ubertricks";
    char ubergrindsName[] = "1ubergrinds";
    char buf[32];
    char fmt[32];
    char side = player;
    SSXApp->BE->getInterface(kInt_Network);
    if (!cBENetworkInterface_networkOpt.bIsHost && cBENetworkInterface_networkOpt.bIsNetworkGame) {
        player = !player;
    }
    if (side == 1) {
        placeName[0] = '2';
        levelName[0] = '2';
        timeName[0] = '2';
        knockdownsName[0] = '2';
        wipeoutsName[0] = '2';
        tricksName[0] = '2';
        handplantsName[0] = '2';
        ubertricksName[0] = '2';
        ubergrindsName[0] = '2';
    }
    cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBE::getBE()->getInterface(kInt_Newrace);
    cBEStatInterface* stat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    cGameModeMan::getGM();
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    tRiderStats* stats = (tRiderStats*)score->getPlayerLastCompletedEventStats(newPlayer->getHumanRider(player != 0));
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(placeName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, cGameModeMan::iRanking[player] + 1);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(levelName));
    if (text != 0) {
        SSXApp->BE->getInterface(kInt_Network);
        int level;
        if (cBENetworkInterface_networkOpt.bIsNetworkGame && cBENetworkInterface_networkOpt.bIsRankedGame) {
            level = 8;
        } else {
            level = stat->getStatLevel(newPlayer->getHumanRider(player != 0));
        }
        unsigned short levelFmt[50];
        unsigned short levelText[100];
        strcpy1(levelFmt, getLocaleText("kT_OVRCMNLevelNum"));
        sprintf1(levelText, levelFmt, level);
        text->setUnicodeString(levelText);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(timeName));
    if (text != 0) {
        if (cBENewRaceInterface::getGameMode() == kGAMEMODE_RACE
            || cBENewRaceInterface::getGameMode() == kGAMEMODE_TIMECHALLENGE) {
            int rider = newPlayer->getHumanRider(player != 0);
            unsigned int seconds = (unsigned int)((float)cGameModeMan::uiFinalScores[rider] * (1.0f / 60.0f));
            cUIThing* caption = findThing(this, "Time");
            if (caption != 0) {
                caption->setVisible(1);
            }
            strcpy(buf, formatMinutesSeconds(seconds));
        } else {
            int rider = newPlayer->getHumanRider(player != 0);
            unsigned int points = cGameModeMan::uiFinalScores[rider];
            cUIThing* caption = findThing(this, "Score");
            if (caption != 0) {
                caption->setVisible(1);
            }
            sprintf(buf, "%d", points);
        }
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(knockdownsName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumFrags);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(wipeoutsName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumWipeouts);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(tricksName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumTricksLanded);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(handplantsName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumHandplants);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(ubertricksName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumUberTricks);
        text->setAsciiString(buf);
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(ubergrindsName));
    if (text != 0) {
        strcpy(fmt, "%d");
        sprintf(buf, fmt, stats->NumUberGrindTricks);
        text->setAsciiString(buf);
    }
    char pictureName[] = "0";
    pictureName[0] = side + '0';
    cUIIcon* picture = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32(pictureName));
    cFELoadScreen* loadScreen = mpParentModule;
    if (loadScreen != 0 && picture != 0) {
        int textureId = loadScreen->mTexID[player];
        if (textureId != 0) {
            picture->setTexture(textureId);
        }
    }
}
#endif

static inline int nameOf(cUIThing* widget) { return widget->mHashName; }

//100%
INCLUDE_ASM("main/all_in_one_main", widgetCreateQP__12cFELoadStateP8cUIThing);
#ifdef SKIP_ASM
// The same for one player alone.
void cFELoadState::widgetCreateQP(cUIThing* widget)
{
    cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
    cBECharacterInterface* character = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
    cBEStatInterface* stat = (cBEStatInterface*)cBE::getBE()->getInterface(kInt_Stat);
    cBEScoreInterface* score = (cBEScoreInterface*)cBE::getBE()->getInterface(kInt_Score);
    tRiderStats* stats = (tRiderStats*)score->getPlayerLastCompletedEventStats(newPlayer->getHumanRider(false));
    unsigned short text[24];
    unsigned short fmt[32];
    if (nameOf(widget) == GetHashValue32("results_rider")) {
        strcpy3(text, (const char*)character->getShortName(newPlayer->getHumanRider(false)));
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_ranking")) {
        strcpy1(fmt, getLocaleText("kT_OVRCMNLevelNum"));
        sprintf1(text, fmt, stat->getStatLevel(newPlayer->getHumanRider(false)));
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_knockdown")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->NumFrags);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_wipeouts")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->NumWipeouts);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_ubertricks")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->NumUberTricks);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_ubergrinds")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->NumUberGrindTricks);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_handplants")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->NumHandplants);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (nameOf(widget) == GetHashValue32("results_grabtime")) {
        int seconds = (int)stats->GrabTime;
        int minutes = seconds / 60;
        seconds = seconds % 60;
        char timeFmt[32];
        char buf[32];
        strcpy(timeFmt, "%02.0f:%02.0f");
        sprintf(buf, timeFmt, (double)(float)minutes, (double)(float)seconds);
        ((cUIText*)widget)->setAsciiString(buf);
    } else if (nameOf(widget) == GetHashValue32("results_best combo")) {
        strcpy3(fmt, "%d");
        sprintf1(text, fmt, stats->LongestCombo);
        ((cUIText*)widget)->setUnicodeString(text);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_00247E20__FPv);
#ifdef SKIP_ASM
// __CTOR_LIST__'s entry for this file.
void func_00247E20(void*)
{
    __sti__all_in_one_main_cpp(1, DEFAULT_INIT_PRIORITY);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_00247E40__FPv);
#ifdef SKIP_ASM
// __DTOR_LIST__'s.
void func_00247E40(void*)
{
    __sti__all_in_one_main_cpp(0, DEFAULT_INIT_PRIORITY);
}
#endif
