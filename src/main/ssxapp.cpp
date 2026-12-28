#include "common.h"
#include "libc.h"
#include "pc_hook.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "animation/animdatabase.h"
#include "animation/gameanimmap.h"
#include "animation/rideranimbase.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "be/beintoption.h"
#include "bx/bx.h"
#include "bx/bxutil.h"
#include "bx/memblockman.h"
#include "bx/memman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/threads.h"
#include "fe/debugfe.h"
#include "fe/feasyncmanager.h"
#include "fe/fepopupconfirm.h"
#include "fe/fereal.h"
#include "input/input.h"
#include "input/inputmap.h"
#include "input/inputpad.h"
#include "input/inputparse.h"
#include "input/padcache.h"
#include "main/crowdman2d.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/loadindicator.h"
#include "main/loadscreens.h"
#include "mem/memfill.h"
#include "minmax.h"
#include "movie/mcoverlaymanager.h"
#include "online/commsystem.h"
#include "online/dnasman.h"
#include "online/usbkeyboard.h"
#include "render/2drender.h"
#include "render/bezierman.h"
#include "render/graphicsman.h"
#include "render/lightman.h"
#include "render/ps2graphicsman.h"
#include "scripter/ssxscriptengine.h"
#include "dirtysock/voiprpc.h"
#include "sound/audiointerface.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "sound/ssxaudiohelpers.h"
#include "ui/uifontinterface.h"
#include "ui/uivector.h"
#include "util/consoleconfig.h"
#include "util/locale.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("main/ssxapp", __7cSSXApp);
#ifdef SKIP_ASM
cSSXApp::cSSXApp()
{
    mAudioBigFile = 0;
    mMusicBigFile = 0;
    mMusic2BigFile = 0;
    mSpeechBigFile = 0;
    mScriptDataBigFile = 0;
    mModelBigFile = 0;
    for (int i = 0; i < 11; i++) {
        mTextureBigFile[i] = 0;
    }
    mRewardsBigFile = 0;
    AutoLobby = 0;
    EnableAudioTool = 0;
    EnableScreenShot = 0;
    EnableSpeechEvents = 0;
    UseRealFE = 1;
    ShowHUD = 1;
    MEM_fill(InputPads, 0, sizeof(InputPads));
    MEM_fill(InputMaps, 0, sizeof(InputMaps));
    MEM_fill(Inputs, 0, sizeof(Inputs));
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", init__7cSSXAppiPPc);
#ifdef SKIP_ASM
extern "C" SHAPE* SHAPE_locate(const void* file, const char* name);

void cSSXApp::init(int argc, char** argv)
{
    SSXApp = this;
    ConsoleConfig = cConsoleConfig::construct();
    // Volatile as in EA's source: the timer's callback (timerCallback) uses the cache as soon as it is set.
    cPadCache* volatile padCache = new ("PadCache", 0, 0) cPadCache;
    padCache->init();
    PadCache = padCache;
    GrMan = (cPS2GraphicsMan*)cGraphicsMan_construct();
    GrMan->Init();
    cLightMan::construct();
    cBezierMan_construct();
    G2D = new ("2DRender", 0, 0) c2DRender;
    for (int i = 0; i < getNumInputs(); i++) {
        InputPads[i] = new ("InputPad", 0, 0) cInputPad;
        InputPads[i]->NumButtons = 0;
    }
    Game = 0;
    DebugFE = 0;
    RealFE = 0;
    parseCommandLine(argc, argv);

    // The loading icon's picture is in the program itself.
    GrMan->InitTextures(0x100);
    SSXApp->setLoadIconTextureID(GrMan->AddTexture(SHAPE_locate(loadicon, "load"), "loadicon", 0, 1, -1));
    GrMan->UploadTextures();
    LoadIndicator = new ("LoadIndicator", 0, 0) cLoadIndicator;
    setNextModule(new ("PreStartScreen", 0x100, 0) cPreStartScreen);
    GameModeMan = cGameModeMan::getGM();
    mFEAsyncManager = new ("FEAsyncManager", 0, 0) cFEAsyncManager;
    mFEAsyncManager->Init();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", loadInputMap__7cSSXAppPCc);
#ifdef SKIP_ASM
cInputMap* cSSXApp::loadInputMap(const char* path)
{
    cInputPreProcessor preProcessor;
    int size;
    char* text = preProcessor.loadFileSize(path, &size);
    cInputMap* map = new ("InputMap", 0, 0) cInputMap;
    map->init(kIS_NumStates);
    map->loadMapFile(text, size);
    if (text != 0) cMemMan_free(text);
    map->compileMap(kIS_CruiseTurn, "CruiseTurn");
    map->compileMap(kIS_CruiseCrouch, "CruiseCrouch");
    map->compileMap(kIS_CruiseBrake, "CruiseBrake");
    map->compileMap(kIS_BoardPress, "BoardPress");
    map->compileMap(kIS_BoardPivot, "BoardPivot");
    map->compileMap(kIS_AttackLeft, "AttackLeft");
    map->compileMap(kIS_AttackRight, "AttackRight");
    map->compileMap(kIS_PrewindTurn, "PrewindTurn");
    map->compileMap(kIS_PrewindSpin, "PrewindSpin");
    map->compileMap(kIS_PrewindFlip, "PrewindFlip");
    map->compileMap(kIS_AirAdjRotFB, "AirAdjRotFB");
    map->compileMap(kIS_AirAdjRotLR, "AirAdjRotLR");
    map->compileMap(kIS_LateSpin, "LateSpin");
    map->compileMap(kIS_RailSpin, "RailSpin");
    map->compileMap(kIS_Spin, "Spin");
    map->compileMap(kIS_Flip, "Flip");
    map->compileMap(kIS_WipeoutRecover, "WipeoutRecover");
    map->compileMap(kIS_JumpPressed, "JumpPressed");
    map->compileMap(kIS_JumpHeld, "JumpHeld");
    map->compileMap(kIS_BoostPressed, "BoostPressed");
    map->compileMap(kIS_BoostHeld, "BoostHeld");
    map->compileMap(kIS_Tweak, "Tweak");
    map->compileMap(kIS_OllieHeld, "OllieHeld");
    map->compileMap(kIS_RailBalance, "RailBalance");
    map->compileMap(kIS_HandplantBalance, "HandplantBalance");
    map->compileMap(kIS_Handplant, "Handplant");
    map->compileMap(kIS_GateAnticipate, "GateAnticipate");
    map->compileMap(kIS_UberGrind1, "UberGrind1");
    map->compileMap(kIS_UberGrind2, "UberGrind2");
    map->compileMap(kIS_UberGrind3, "UberGrind3");
    map->compileMap(kIS_UberGrind4, "UberGrind4");
    map->compileMap(kIS_Trick1, "Trick1");
    map->compileMap(kIS_Trick2, "Trick2");
    map->compileMap(kIS_Trick3, "Trick3");
    map->compileMap(kIS_Trick4, "Trick4");
    map->compileMap(kIS_Trick5, "Trick5");
    map->compileMap(kIS_Trick6, "Trick6");
    map->compileMap(kIS_Trick7, "Trick7");
    map->compileMap(kIS_Trick8, "Trick8");
    map->compileMap(kIS_Trick9, "Trick9");
    map->compileMap(kIS_Trick10, "Trick10");
    map->compileMap(kIS_Trick11, "Trick11");
    map->compileMap(kIS_Trick12, "Trick12");
    map->compileMap(kIS_Trick13, "Trick13");
    map->compileMap(kIS_Trick14, "Trick14");
    map->compileMap(kIS_Trick15, "Trick15");
    map->compileMap(kIS_ResetPath, "ResetPath");
    map->compileMap(kIS_CameraActivate, "CameraActivate");
    map->compileMap(kIS_CameraTurn, "CameraTurn");
    map->compileMap(kIS_CameraPitch, "CameraPitch");
    map->compileMap(kIS_CameraMove, "CameraMove");
    map->compileMap(kIS_CameraStrafe, "CameraStrafe");
    map->compileMap(kIS_CameraBoost, "CameraBoost");
    map->compileMap(kIS_CameraInGameTurn, "CameraInGameTurn");
    map->compileMap(kIS_CameraInGamePitch, "CameraInGamePitch");
    map->compileMap(kIS_CameraInGameZoom, "CameraInGameZoom");
    map->compileMap(kIS_CameraInGameNext, "CameraInGameNext");
    map->compileMap(kIS_CameraNextStatCam, "CameraNextStatCam");
    map->compileMap(kIS_CameraPrevStatCam, "CameraPrevStatCam");
    map->compileMap(kIS_CameraGoToStatCam, "CameraGoToStatCam");
    map->compileMap(kIS_MenuButton, "MenuButton");
    map->compileMap(kIS_MenuKey, "MenuKey");
    map->compileMap(kIS_MenuLeft, "MenuLeft");
    map->compileMap(kIS_MenuRight, "MenuRight");
    map->compileMap(kIS_MenuUp, "MenuUp");
    map->compileMap(kIS_MenuDown, "MenuDown");
    map->compileMap(kIS_MenuLeftShift, "MenuLeftShift");
    map->compileMap(kIS_MenuRightShift, "MenuRightShift");
    map->compileMap(kIS_EditorHelp, "EditorHelp");
    map->compileMap(kIS_EditorCursorSnap, "EditorCursorSnap");
    map->compileMap(kIS_EditorRotateLeft, "EditorRotateLeft");
    map->compileMap(kIS_EditorRotateRight, "EditorRotateRight");
    map->compileMap(kIS_EditorRotateUp, "EditorRotateUp");
    map->compileMap(kIS_EditorRotateDown, "EditorRotateDown");
    map->compileMap(kIS_EditorRotateHold, "EditorRotateHold");
    map->compileMap(kIS_EditorZoomIn, "EditorZoomIn");
    map->compileMap(kIS_EditorZoomOut, "EditorZoomOut");
    map->compileMap(kIS_EditorModeOrient, "EditorModeOrient");
    map->compileMap(kIS_EditorModeSlow, "EditorModeSlow");
    map->compileMap(kIS_EditorModeFast, "EditorModeFast");
    map->compileMap(kIS_EditorModeFaster, "EditorModeFaster");
    map->compileMap(kIS_EditorModeLeft, "EditorModeLeft");
    map->compileMap(kIS_EditorModeRight, "EditorModeRight");
    map->compileMap(kIS_EditorModeUp, "EditorModeUp");
    map->compileMap(kIS_EditorModeDown, "EditorModeDown");
    map->compileMap(kIS_EditorTeleportAI, "EditorTeleportAI");
    map->compileMap(kIS_PEAddEvent, "PEAddEvent");
    map->compileMap(kIS_PEStartPath, "PEStartPath");
    map->compileMap(kIS_PEMoveNode, "PEMoveNode");
    map->compileMap(kIS_PEDeleteNode, "PEDeleteNode");
    map->compileMap(kIS_PEWaitForNoInput, "PEWaitForNoInput");
    map->compileMap(kIS_CVToggleDisplayMode, "CVToggleDisplayMode");
    map->compileMap(kIS_CVMoveCursor, "CVMoveCursor");
    map->compileMap(kIS_CVTriggerHeld, "CVTriggerHeld");
    map->compileMap(kIS_CVTriggerReleased, "CVTriggerReleased");
    map->compileMap(kIS_CVMoveModelChangeAxis, "CVMoveModelChangeAxis");
    map->compileMap(kIS_CVMoveModelToggle, "CVMoveModelToggle");
    map->compileMap(kIS_CVMoveModelCancel, "CVMoveModelCancel");
    map->compileMap(kIS_CVEditModelSelect, "CVEditModelSelect");
    map->compileMap(kIS_CVEditModelHideMenu, "CVEditModelHideMenu");
    map->compileMap(kIS_CVEditModelZeroValue, "CVEditModelZeroValue");
    map->compileMap(kIS_FEAdvance, "FEAdvance");
    map->compileMap(kIS_ReplayExit, "ReplayExit");
    map->compileMap(kIS_ReplayPlay, "ReplayPlay");
    map->compileMap(kIS_ReplayFForward, "ReplayFForward");
    map->compileMap(kIS_ReplayFBackward, "ReplayFBackward");
    map->compileMap(kIS_ReplayStepForward, "ReplayStepForward");
    map->compileMap(kIS_ReplayStepSlow, "ReplayStepSlow");
    map->compileMap(kIS_ReplayCycleCamera, "ReplayCycleCamera");
    map->compileMap(kIS_ReplayDebugLoad, "ReplayDebugLoad");
    map->compileMap(kIS_ReplayDebugSave, "ReplayDebugSave");
    map->compileMap(kIS_NISSkip, "NISSkip");
    map->compileMap(kIS_UIStart, "UIStart");
    map->compileMap(kIS_UISelect, "UISelect");
    map->compileMap(kIS_UIUp, "UIUp");
    map->compileMap(kIS_UIDown, "UIDown");
    map->compileMap(kIS_UILeft, "UILeft");
    map->compileMap(kIS_UIRight, "UIRight");
    map->compileMap(kIS_UIUp2, "UIUp2");
    map->compileMap(kIS_UIDown2, "UIDown2");
    map->compileMap(kIS_UILeft2, "UILeft2");
    map->compileMap(kIS_UIRight2, "UIRight2");
    map->compileMap(kIS_UINext, "UINext");
    map->compileMap(kIS_UIPrevious, "UIPrevious");
    map->compileMap(kIS_UIOption, "UIOption");
    map->compileMap(kIS_UIMisc, "UIMisc");
    map->compileMap(kIS_UIRShift1, "UIRShift1");
    map->compileMap(kIS_UIRShift2, "UIRShift2");
    map->compileMap(kIS_UILShift1, "UILShift1");
    map->compileMap(kIS_UILShift2, "UILShift2");
    map->compileMap(kIS_UIRShift1Held, "UIRShift1Held");
    map->compileMap(kIS_UIRShift2Held, "UIRShift2Held");
    map->compileMap(kIS_UILShift1Held, "UILShift1Held");
    map->compileMap(kIS_UILShift2Held, "UILShift2Held");
    map->compileMap(kIS_UICheatMode, "UICheatMode");
    map->compileMap(kIS_UICheatUp, "UICheatUp");
    map->compileMap(kIS_UICheatDown, "UICheatDown");
    map->compileMap(kIS_UICheatLeft, "UICheatLeft");
    map->compileMap(kIS_UICheatRight, "UICheatRight");
    map->compileMap(kIS_UICheatButton1, "UICheatButton1");
    map->compileMap(kIS_UICheatButton2, "UICheatButton2");
    map->compileMap(kIS_UICheatButton3, "UICheatButton3");
    map->compileMap(kIS_UICheatButton4, "UICheatButton4");
    map->compileMap(kIS_UICheatAnyKey, "UICheatAnyKey");
    map->compileMap(kIS_UICamZoom, "UICamZoom");
    map->compileMap(kIS_UICamRotate, "UICamRotate");
    map->compileMap(kIS_UICamPan, "UICamPan");
    map->compileMap(kIS_UIUpHeld, "UIUpHeld");
    map->compileMap(kIS_UIDownHeld, "UIDownHeld");
    map->compileMap(kIS_UILeftHeld, "UILeftHeld");
    map->compileMap(kIS_UIRightHeld, "UIRightHeld");
    map->compileMap(kIS_UINextHeld, "UINextHeld");
    map->compileMap(kIS_UIPreviousHeld, "UIPreviousHeld");
    map->compileMap(kIS_UIOptionHeld, "UIOptionHeld");
    map->compileMap(kIS_UIMiscHeld, "UIMiscHeld");
    map->compileMap(kIS_UINextReleased, "UINextReleased");
    map->compileMap(kIS_UIPreviousReleased, "UIPreviousReleased");
    map->compileMap(kIS_UIOptionReleased, "UIOptionReleased");
    map->compileMap(kIS_UIMiscReleased, "UIMiscReleased");
    map->compileMap(kIS_ScriptMenuKey, "ScriptMenuKey");
    map->compileMap(kIS_ScriptEditHelp, "ScriptEditHelp");
    map->compileMap(kIS_ScriptEditHeadingDelta, "ScriptEditHeadingDelta");
    map->compileMap(kIS_ScriptEditPitchDelta, "ScriptEditPitchDelta");
    map->compileMap(kIS_ScriptEditFOVDelta, "ScriptEditFOVDelta");
    map->compileMap(kIS_ScriptEditRollDelta, "ScriptEditRollDelta");
    map->compileMap(kIS_ScriptEditJitterDelta, "ScriptEditJitterDelta");
    map->compileMap(kIS_ScriptEditJitterRollDelta, "ScriptEditJitterRollDelta");
    map->compileMap(kIS_ScriptEditManualForwardMove, "ScriptEditManualForwardMove");
    map->compileMap(kIS_ScriptEditManualSideMove, "ScriptEditManualSideMove");
    map->compileMap(kIS_ScriptEditManualUpMove, "ScriptEditManualUpMove");
    map->compileMap(kIS_ScriptEditTargetForwardMove, "ScriptEditTargetForwardMove");
    map->compileMap(kIS_ScriptEditTargetSideMove, "ScriptEditTargetSideMove");
    map->compileMap(kIS_ScriptEditTargetUpMove, "ScriptEditTargetUpMove");
    map->compileMap(kIS_ScriptEditTargetCamDistDelta, "ScriptEditTargetCamDistDelta");
    map->compileMap(kIS_ScriptEditSubjectLeadDistDelta, "ScriptEditSubjectLeadDistDelta");
    map->compileMap(kIS_ScriptEditSubjectLeadHeightDelta, "ScriptEditSubjectLeadHeightDelta");
    map->compileMap(kIS_ScriptEditSubjectMoveCamForward, "ScriptEditSubjectMoveCamForward");
    map->compileMap(kIS_ScriptEditAlgoLeadDistDelta, "ScriptEditAlgoLeadDistDelta");
    map->compileMap(kIS_ScriptEditAlgoLeadHeightDelta, "ScriptEditAlgoLeadHeightDelta");
    map->compileMap(kIS_ScriptEditAlgoCamDistDelta, "ScriptEditAlgoCamDistDelta");
    map->compileMap(kIS_ScreenCapture, "ScreenCapture");
    map->compileMap(kIS_VideoCapture, "VideoCapture");
    map->compileMap(kIS_NetRiderAnalyzerToggle, "NetRiderAnalyzerToggle");
    map->compileMap(kIS_MemCardKey, "MemCardKey");
    map->compileMap(kIS_TestCameraFB, "TestCameraFB");
    map->compileMap(kIS_TestCameraLR, "TestCameraLR");
    map->compileMap(kIS_TestCameraOnOff, "TestCameraOnOff");
    map->compileMap(kIS_ChaseCamZoom, "ChaseCamZoom");
    map->compileMap(kIS_ChaseCamLR, "ChaseCamLR");
    map->compileMap(kIS_ChaseCam, "ChaseCam");
    map->compileMap(kIS_ChaseManualCamHeading, "ChaseManualCamHeading");
    map->compileMap(kIS_ChaseManualCamPitch, "ChaseManualCamPitch");
    map->compileMap(kIS_ChaseManualCamStrafe, "ChaseManualCamStrafe");
    map->compileMap(kIS_ChaseManualCamForward, "ChaseManualCamForward");
    map->compileMap(kIS_ChaseManualCamFast, "ChaseManualCamFast");
    map->compileMap(kIS_TestTerrainType, "TestTerrainType");
    map->compileMap(kIS_MissionDebugPlay, "MissionDebugPlay");
    map->compileMap(kIS_MissionDebugPreview, "MissionDebugPreview");
    map->compileMap(kIS_MissionDebugRecord, "MissionDebugRecord");
    map->compileMap(kIS_MissionDebugAnyPressed, "MissionDebugAnyPressed");
    map->compileMap(kIS_VoipOnOff, "VoipOnOff");
    map->compileMap(kIS_ConsoleReset, "ConsoleReset");
    map->compileMap(kIS_ReplayMenuUp, "ReplayMenuUp");
    map->compileMap(kIS_ReplayMenuDown, "ReplayMenuDown");
    map->compileMap(kIS_ReplayTimeLine, "ReplayTimeLine");
    map->purgeMapFile();
    return map;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", parseCommandLine__7cSSXAppiPPc);
#ifdef SKIP_ASM
#define MAX(a, b) ((a) > (b) ? (a) : (b))

// -track NAME, -username NAME, -password TEXT, -realfe, -nohud, -autolobby.
void cSSXApp::parseCommandLine(int argc, char** argv)
{
    for (int i = 1; i < argc; i++) {
        if (argv[i][0] == '-') {
            char* option = &argv[i][1];
            if (strcasecmp(option, "track") == 0) {
                i++;
                if (i >= argc) break;
                // The file's name without its folder and extension.
                cBXString track(argv[i]);
                int slash = track.reverseFind('/');
                int backslash = track.reverseFind('\\');
                int colon = track.reverseFind(':');
                int separator = MAX(slash, MAX(backslash, colon));
                if (separator >= 0) track = track.right(track.getData()->DataLength - separator - 1);
                int dot = track.find('.', 0);
                if (dot >= 0) track = track.left(dot);
                CommandLineTrack = track;
            } else if (strcasecmp(option, "username") == 0) {
                i++;
                if (i >= argc) break;
                UserName = argv[i];
            } else if (strcasecmp(option, "password") == 0) {
                i++;
                if (i >= argc) break;
                Password = argv[i];
            } else if (strcasecmp(option, "realfe") == 0) {
                UseRealFE = 1;
            } else if (strcasecmp(option, "nohud") == 0) {
                ShowHUD = 0;
            } else if (strcasecmp(option, "autolobby") == 0) {
                AutoLobby = 1;
            }
        }
    }
    cRenderToggles::m_DisableHUD = ShowHUD == 0;
}
#endif

//99.9%
INCLUDE_ASM("main/ssxapp", flush__7cSSXApp);
#ifdef SKIP_ASM
int cSSXApp::flush()
{
    if (PadCache != 0) return PadCache->flush();
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", preUpdate__7cSSXApp);
#ifdef SKIP_ASM
// Hands the pads the next cached sample. False when there is none: this frame is done.
bool cSSXApp::preUpdate()
{
    if (PadCache != 0 && PadCache->nextInput()) {
        if (cCommSystem_mCommSystem != 0) cCommSystem_mCommSystem->update();
        if (Keyboard != 0) Keyboard->update();
        for (int i = 0; i < getNumInputs(); i++) {
            int valueCount = PadCache->numButtons(i);
            void* values = PadCache->buttonValues(i);
            PC_HOOK(pad_line, i, valueCount, values); // PC: the controls' filters on the line (pc/controls/state.cpp)
            InputPads[i]->update(valueCount, (float*)values);
        }
        return true;
    }
    return false;
}
#endif

//99.89%
INCLUDE_ASM("main/ssxapp", timerCallback__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::timerCallback()
{
    if (PadCache != 0) PadCache->cacheInput();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", getMCManager__7cSSXApp);
#ifdef SKIP_ASM
cMCOverlayManager* cSSXApp::getMCManager()
{
    return cMCOverlayManager_getManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", hasMCManager__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::hasMCManager()
{
    cMCOverlayManager::hasManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", purge__7cSSXApp);
#ifdef SKIP_ASM
// Nothing frees the pads, the inputs, the load indicator and the locale.
void cSSXApp::purge()
{
    int i;
    for (i = 0; i < getNumInputs(); i++) {
        if (InputMaps[i]) delete InputMaps[i];
    }
    delete Fonts;
    cPadCache* padCache = PadCache;
    Fonts = 0;
    PadCache = 0;
    padCache->purge();
    delete padCache;
    if (ScriptEngine) {
        ScriptEngine->DeInitOnce();
        delete ScriptEngine;
        ScriptEngine = 0;
    }
    GrMan->Purge();
    delete GrMan;
    GrMan = 0;
    if (mScriptDataBigFile) FILESYS_delbigsync(mScriptDataBigFile, 100);
    if (mModelBigFile) FILESYS_delbigsync(mModelBigFile, 100);
    for (i = 0; i < kNumTextureBigFiles; i++) {
        if (mTextureBigFile[i]) FILESYS_delbigsync(mTextureBigFile[i], 100);
    }
    if (mRewardsBigFile) FILESYS_delbigsync(mRewardsBigFile, 100);
    WORLDTRIGGERMANAGER_DeInit();
    SSXAUDIO_DeInit();
    if (mAudioBigFile) FILESYS_delbigsync(mAudioBigFile, 100);
    if (mMusicBigFile) FILESYS_delbigsync(mMusicBigFile, 100);
    if (mMusic2BigFile) FILESYS_delbigsync(mMusic2BigFile, 100);
    if (mSpeechBigFile) FILESYS_delbigsync(mSpeechBigFile, 100);
    if (BE) BE->purgeBE();
    GameModeMan->purgeGM();
    delete mFEAsyncManager;
    delete ConsoleConfig;
    SSXApp = 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", startGameLoad__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::startGameLoad()
{
    PC_HOOK(game_start, this); // PC: an imported track enters location 22 (pc/tracks/location.cpp)
    Game = new ("GameModule", 0, 0) cGame;
    setNextModule(Game);
    GameModeMan = cGameModeMan::getGM();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", startFELoad__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::startFELoad()
{
    PC_HOOK(fe_start, this); // PC: location 22 restored when the game module ends (pc/tracks/location.cpp)
    PC_HOOK(race_boot, this); // PC: the boot's profiles for online races, at the first start (pc/net/race.cpp)
    cFEPopupConfirm::mUsePreFE = 0;
#ifdef HOST
    {   // the debug front end: SSX3_DEBUGFE, or a descriptor race (SSX3_RACE; a net client, SSX3_CONNECT: pc/net/)
        extern const char* GfxGetEnv(const char* name);
        if (GfxGetEnv("SSX3_DEBUGFE") || GfxGetEnv("SSX3_RACE") || GfxGetEnv("SSX3_CONNECT"))
            UseRealFE = 0;
    }
#endif /* HOST */
    if (UseRealFE) {
        RealFE = new ("FEModule", 0, 0) cRealFE;
        setNextModule(RealFE);
    } else {
        DebugFE = new ("FEModule", 0, 0) cDebugFE;
        setNextModule(DebugFE);
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initload__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::initload()
{
    initOnline();
    if (BXFILE_exists("data/audio/music.big")) FILESYS_addbigsync("data/audio/music.big", 0, 100, &mMusicBigFile);
    if (BXFILE_exists("data/audio/music2.big")) FILESYS_addbigsync("data/audio/music2.big", 0, 100, &mMusic2BigFile);
    if (BXFILE_exists("data/audio/audio.big")) FILESYS_addbigsync("data/audio/audio.big", 0, 100, &mAudioBigFile);
    if (BXFILE_exists("data/audio/speech.big")) FILESYS_addbigsync("data/audio/speech.big", 0, 100, &mSpeechBigFile);
    dnas_addOverlayArchive();
    FILESYS_addbigsync("data/scripts/scdat.big", 0, 100, &mScriptDataBigFile);
    FILESYS_addbigsync(modelBigFileName, 0, 100, &mModelBigFile);
    for (int i = 0; i < kNumTextureBigFiles; i++) {
        FILESYS_addbigsync(textureBigFileTable[i], 0, 100, &mTextureBigFile[i]);
    }
    FILESYS_addbigsync(rewardsBigFileName, 0, 100, &mRewardsBigFile);
    ScriptEngine = new ("ScriptEngine", 0, 0) cSSXScriptEngine;
    ScriptEngine->InitOnce();
    InputMaps[0] = loadInputMap("data/config/input.map");
    InputMaps[1] = loadInputMap("data/config/input2.map");
    for (int i = 0; i < getNumInputs(); i++) {
        Inputs[i] = new ("Input", 0, 0) cInput(InputPads[i], InputMaps[0]);
    }
    Fonts = new ("cUIFontInterface", 0, 0) cUIFontInterface;
    Fonts->addFontEntry(0, "data/fonts/fefont.sfn", GetHashValue32("fefont"));
    Fonts->addFontEntry(1, "data/fonts/hudfont.sfn", GetHashValue32("hudfont"));
    Fonts->loadFonts();
    BE = (cBE*)cBE::getBE();
    activateBEOptions();
    initLocale();
    cRiderAnimBase::initAIAnimEventMap();
    GameAnimMap = new ("GameAnimMap", 0, 0) cGameAnimMap;
    GameAnimMap->initMap();
    AnimDataBase = new ("AnimDataBase", 0, 0) cAnimDataBase;
    cBE::getBE()->getInterface(4);
    SSXAUDIO_Init(cAudioInterface::bxAudio()->BEAudioModeToAudioMode(cBEOptionInterface::mOption.iSoundMode));
    setLoaderThreadPriority();
    cAudioInterface::bxAudio()->ApplyMusicVolume(cBEOptionInterface::getOptions().iRadioBigVolume);
    cAudioInterface::bxAudio()->SetSFXVolume(cBEOptionInterface::getOptions().iSFXVolume);
    cAudioInterface::bxAudio()->ApplySpeechVolume(cBEOptionInterface::getOptions().iCharVolume);
    cAudioInterface::bxAudio()->SetDJSpeech(cBEOptionInterface::getOptions().iUseDJSpeech != 0);
    cAudioInterface::bxAudio()->SetArcadeSFX(cBEOptionInterface::getOptions().iUseArcadeSFX != 0);
    WORLDTRIGGERMANAGER_Init();
    if (strcmp(CommandLineTrack.Str, "")) {
        cBE::getBE()->getInterface(0);
        cBENewRaceInterface::commandLineTrack = CommandLineTrack.Str;
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initLocale__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::initLocale()
{
    if (FELocale == 0) FELocale = new ("FELocale", 0, 0) cFELocale;
    cBE::getBE()->getInterface(4);
    FELocale->setLanguage(cBEOptionInterface::getOptions().iLanguage);
    FELocale->loadCommon();
}
#endif

//99.95%
INCLUDE_ASM("main/ssxapp", loadexecpurge__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::loadexecpurge()
{
    WORLDTRIGGERMANAGER_DeInit();
    SSXAUDIO_DeInit();
    cAppMan::loadexecpurge();
    cGraphicsMan_TheGraphicsMan->loadexecpurge();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", activateBEOptions__7cSSXApp);
#ifdef SKIP_ASM
void cSSXApp::activateBEOptions()
{
    cBE::getBE()->getInterface(4);
    switch (cBEOptionInterface::getOptions().iUseWidescreen) {
    case kWidescreen_Off:
        cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat(GM_FULLSCREEN);
        break;
    case kWidescreen_16x9:
        cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat(GM_WIDESCREEN);
        break;
    case kWidescreen_Anamorphic:
        cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat(GM_ANIMORPHIC);
        break;
    default:
        cGraphicsMan_TheGraphicsMan->SetTVDisplayFormat(GM_FULLSCREEN);
        break;
    }
    cGraphicsMan_TheGraphicsMan->SetScreenOffset(cBEOptionInterface::getOptions().iHzDelta,
                                                 cBEOptionInterface::getOptions().iVtDelta);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initOnline);
#ifdef SKIP_ASM
// Each module's arguments, one string after another.
#define USB_ARGS "hub=1\0dev=11\0ed=32\0gtd=64\0itd=64\0ioreq=128"
#define INET_ARGS "mem=96KB\0debug=00"
#define INETCTL_ARGS "-no_auto\0-no_decode"
#define HEADSET_ARGS "rpc=0\0maxstream=0"

// Loads the I/O processor's modules for the keyboard, the network adapter, the modem and the headset. EnableOnline
// tells whether there is an adapter or a modem.
extern "C" void initOnline()
{
    char args[0x100];
    bxIop_loadModule(bxIop_instance, "USBD.IRX", 0, sizeof(USB_ARGS), USB_ARGS);
    int networkAdapter = 0;
    bxIop_loadModule(bxIop_instance, "USBKB.IRX", 0, 0x10, "keybd=2");
    bxIop_loadModule(bxIop_instance, "DEV9.IRX", 0, 0, 0);
    bxIop_installPowerOffHandler(bxIop_instance);
    bxIop_loadModule(bxIop_instance, "INET.IRX", 1, sizeof(INET_ARGS), INET_ARGS);
    int length = sprintf(args, "icon=%sCNF\\SYS_NET.ICO%s%ciconsys=%sCNF\\ICON.SYS%s", "cdrom0:\\", ";1", 0,
                         "cdrom0:\\", ";1");
    bxIop_loadModule(bxIop_instance, "NETCNF.IRX", 1, length + 1, args);
    bxIop_loadModule(bxIop_instance, "INETCTL.IRX", 1, sizeof(INETCTL_ARGS), INETCTL_ARGS);
    EnableOnline = 0;
    if (bxIop_loadModule(bxIop_instance, "SMAP.IRX", 0, 0, 0) >= 0) {
        EnableOnline = 1;
        networkAdapter = 1;
    }
    bxIop_loadModule(bxIop_instance, "PPP.IRX", 1, 0, 0);
    length = sprintf(args, "dial=%sCNF\\DIAL_SPD.CNF%s%c-nogci", "cdrom0:\\", ";1", 0);
    if (bxIop_loadModule(bxIop_instance, "SPDUART.IRX", 0, length + 1, args) >= 0) {
        EnableOnline = 1;
    }
    if (EnableOnline && networkAdapter) {
        bxIop_loadModule(bxIop_instance, "PPPOE.IRX", 1, 0, 0);
    }
    THREAD_yieldticks(10);
    if (EnableOnline) {
        bxIop_loadMsifrpc(bxIop_instance);
        bxIop_loadModule(bxIop_instance, "LIBNET.IRX", 1, 0, 0);
        func_0040B130(0);
        bxIop_loadModule(bxIop_instance, "DRTYSCKF.IRX", 1, 0, 0);
        bxIop_loadModule(bxIop_instance, "LGAUD.IRX", 0, sizeof(HEADSET_ARGS), HEADSET_ARGS);
        if (bxIop_loadModule(bxIop_instance, "VOIPF.IRX", 0, 0, 0) >= 0) {
            voipRpc_bind();
        } else {
            voipRpc_unbind();
        }
    }
    cUsbKeyboard::createInstance();
}
#endif
