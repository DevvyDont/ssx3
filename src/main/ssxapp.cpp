#include "common.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "be/beintoption.h"
#include "util/consoleconfig.h"
#include "intersect/bxnash.h"
#include "main/game.h"
#include "ai/ai.h"
#include "world/worldrecords.h"
#include "world/instancerecord.h"
#include "render/occlusionman.h"
#include "vtable.h"
#include "input/inputparse.h"
#include "input/inputmap.h"
#include "input/input.h"
#include "ui/uifontinterface.h"
#include "bx/math3d.h"
#include "main/crowdman2d.h"
#include "visualfx/crowdanim2d.h"
#include "main/gamerender.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "world/world.h"
#include "online/commsystem.h"
#include "scripter/ssxscriptengine.h"
#include "bx/bxstring.h"
#include "main/ssxapp.h"
#include "replay/bxreplayframe.h"
#include "render/graphicsman.h"
#include "input/padcache.h"
#include "main/loadindicator.h"
#include "util/locale.h"
#include "world/patchrecord.h"
#include "world/worldcache.h"
#include "visualfx/lensfx.h"
#include "fe/feasyncmanager.h"
#include "animation/animdatabase.h"
#include "animation/gameanimmap.h"
#include "main/streampause.h"
#if !RETAIL_VTABLES
#include "camera/camera.h"      // cSimpleCamera: the host layout check of sCam_22B008
#endif /* RETAIL_VTABLES */
#include "main/loadscreens.h"
#include "object/skybox.h"
#include "render/font.h"
#include "fe/fereal.h"
#include "fe/debugfe.h"
#include "vu0prog.h"
#include "placementnew.h"
#include "pc_hook.h"

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_cSSXApp);
#ifdef SKIP_ASM
extern "C" void* cAppMan_cAppMan(void* self);
extern "C" void MEM_fill(void* dst, int c, int n);
extern char* cBXString_EmptyString;
extern void* cSSXApp_vtbl[];


#if RETAIL_VTABLES
/**
 * Constructs the SSX application object on top of cAppMan, with empty settings.
 *
 * After cAppMan_cAppMan() and the vtable, UserName, Password and CommandLineTrack point at the shared empty
 * string, several state words are zeroed, +0x60 and +0x64 are set to 1, and the two-entry InputPads, InputMaps
 * and Inputs arrays are cleared.
 *
 * @return @p self
 */
extern "C" cSSXApp* cSSXApp_cSSXApp(cSSXApp* self)
{
    cAppMan_cAppMan((self));
    VPTR_OF(cAppMan, self) = cSSXApp_vtbl;
    self->UserName.Str = cBXString_EmptyString;
    self->Password.Str = cBXString_EmptyString;
    self->CommandLineTrack.Str = cBXString_EmptyString;
    self->mAudioBigFile = 0;
    self->mMusicBigFile = 0;
    self->mMusic2BigFile = 0;
    self->mSpeechBigFile = 0;
    self->mScriptDataBigFile = 0;
    self->mModelBigFile = 0;
    int i;
    for (i = 0; i < 11; i++) {
        self->mTextureBigFile[i] = 0;
    }
    self->mRewardsBigFile = 0;
    self->AutoLobby = 0;
    self->EnableAudioTool = 0;
    self->EnableScreenShot = 0;
    self->EnableSpeechEvents = 0;
    self->UseRealFE = 1;
    self->ShowHUD = 1;
    MEM_fill(((char*)&self->InputPads[0]), 0, 8);
    MEM_fill(((char*)&self->InputMaps[0]), 0, 8);
    MEM_fill(((char*)&self->Inputs[0]), 0, 8);
    return (self);
}
#else
/**
 * Constructs the SSX application object on top of cAppMan, with empty settings.
 *
 * UserName, Password and CommandLineTrack start empty (their constructors), the big-file handles and several state
 * words are zeroed, UseRealFE and ShowHUD are set, and the two-entry InputPads, InputMaps and Inputs arrays are
 * cleared.
 */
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
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (main/streampause's static constructor).
 *
 * @param self  memory for the application object
 * @return @p self
 */
extern "C" cSSXApp* cSSXApp_cSSXApp(cSSXApp* self)
{
    return new (self) cSSXApp;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_init);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);

extern "C" void cPadCache_init(cPadCache* self);

// cLoadIndicator with its inline constructor: phase, alpha and locale 0, then an opaque white colour.
struct cLoadIndicatorNew : cLoadIndicator {
    cLoadIndicatorNew() { phase = 0; alpha = 0; locale = 0; colour = tARGB(1.0f, 1.0f, 1.0f, 1.0f); }
};

extern void* PadCache;
extern void* G2D;
extern char str_PadCache[];
extern char str_2DRender[];
extern char str_InputPad[];
extern char str_loadicon[];
extern char str_LoadIndicator[];
extern char str_PreStartScreen[];
extern char str_FEAsyncManager[];
extern char loadicon[];
extern char str_load[];
extern "C" void* cGraphicsMan_construct();
void cLightMan_construct() __asm__("cLightMan_construct__Fv");
void cBezierMan_construct();
extern "C" void cSSXApp_parseCommandLine(cSSXApp* self, int argc, char** argv);
extern "C" void* SHAPE_locate(const char* name, void* list);
extern "C" void cGraphicsMan_UploadTextures(void* gfx);
cPreStartScreen* cPreStartScreen_cPreStartScreen(void* p) __asm__("cPreStartScreen_cPreStartScreen__FPv");
extern "C" void cFEAsyncManager_Init(void* p);
extern "C" void* cGameModeMan_getGM();

/**
 * Initialises the application: creates the core subsystems, parses the command line and queues the first
 * module.
 *
 * Sets SSXApp; creates ConsoleConfig, the pad cache ("PadCache", also the global PadCache), GrMan (then its
 * Init, slot 2), the light and bezier managers, a "2DRender" object and the two "InputPad"s; clears Game,
 * DebugFE and RealFE; parses the arguments; loads the "loadicon" texture (+0xA0) from an embedded shape file;
 * creates the white LoadIndicator; queues a new cPreStartScreen; creates and inits the cFEAsyncManager.
 *
 * @param argc  number of command-line arguments (On Tour ac)
 * @param argv  the command-line arguments (On Tour av)
 */
void cSSXApp::init(int argc, char** argv)
{
    SSXApp = (cSSXApp*)this;
    ConsoleConfig = cConsoleConfig::construct();
    cPadCache* volatile pm = (cPadCache*)cMemMan_alloc(12028, str_PadCache, 0, 0);
    cPadCache_init(pm);
    PadCache = pm;
    cPS2GraphicsMan* graphicsMan = (cPS2GraphicsMan*)cGraphicsMan_construct();
    GrMan = graphicsMan;
    graphicsMan->Init();
    cLightMan_construct();
    cBezierMan_construct();
    G2D = cMemMan_alloc(1, str_2DRender, 0, 0);
    int i;
    for (i = 0; i < 2; i++) {
        int* inputPad = (int*)cMemMan_alloc(676, str_InputPad, 0, 0);
        InputPads[i] = (cInputPad*)inputPad;
        *inputPad = 0;
    }
    Game = 0;
    DebugFE = 0;
    RealFE = 0;
    parseCommandLine(argc, argv);
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->InitTextures(0x100);
    cPS2GraphicsMan* gfxMan = GrMan;
#if RETAIL_VTABLES
    sVEntry<int(void*, void*, const char*, int, int, int)>* vt3 =
        (sVEntry<int(void*, void*, const char*, int, int, int)>*)VPTR_OF(cGraphicsMan, gfxMan);
    void* gfxThis = vthis(gfxMan, vt3[46]); // slot 46: AddTexture
    void* loadShape = SHAPE_locate(loadicon, str_load);
    SSXApp->LoadIconTextureID = vt3[46].fn(gfxThis, loadShape, str_loadicon, 0, 1, -1);
#else
    const SHAPE* loadShape = static_cast<const SHAPE*>(SHAPE_locate(loadicon, str_load));
    SSXApp->LoadIconTextureID = gfxMan->AddTexture(loadShape, str_loadicon, 0, 1, -1);
#endif /* RETAIL_VTABLES */
    cGraphicsMan_UploadTextures(GrMan);
    LoadIndicator = new (str_LoadIndicator, 0, 0) cLoadIndicatorNew;
#if RETAIL_VTABLES
    setNextModule(cPreStartScreen_cPreStartScreen(cMemMan_alloc(0xC, str_PreStartScreen, 0x100, 0)));
#else
    setNextModule(new (str_PreStartScreen, 0x100, 0) cPreStartScreen);
#endif /* RETAIL_VTABLES */
    GameModeMan = (cGameModeMan*)cGameModeMan_getGM();
    cFEAsyncManager* feAsyncManager = new (str_FEAsyncManager, 0, 0) cFEAsyncManager;
    mFEAsyncManager = feAsyncManager;
    cFEAsyncManager_Init(feAsyncManager);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_loadInputMap);
#ifdef SKIP_ASM
extern "C" void* cInputPreProcessor_loadFileSize(void* buf, const char* path, int* outSize);
// The member cInputMap::loadMapFile takes the length as a void* (its parser's constructor, __15cInputMapParserPvT1,
// takes two pointers); this caller passes the int size.
extern "C" void cInputMap_loadMapFile(cInputMap* self, void* data, int size);
void cMemMan_free(void* p);
extern char str_InputMap[];
extern char str_CruiseTurn[];
extern char str_CruiseCrouch[];
extern char str_CruiseBrake[];
extern char str_BoardPress[];
extern char str_BoardPivot[];
extern char str_AttackLeft[];
extern char str_AttackRight[];
extern char str_PrewindTurn[];
extern char str_PrewindSpin[];
extern char str_PrewindFlip[];
extern char str_AirAdjRotFB[];
extern char str_AirAdjRotLR[];
extern char str_LateSpin[];
extern char str_RailSpin[];
extern char str_Spin[];
extern char str_Flip[];
extern char str_WipeoutRecover[];
extern char str_JumpPressed[];
extern char str_JumpHeld[];
extern char str_BoostPressed[];
extern char str_BoostHeld[];
extern char str_Tweak[];
extern char str_OllieHeld[];
extern char str_RailBalance[];
extern char str_HandplantBalance[];
extern char str_Handplant[];
extern char str_GateAnticipate[];
extern char str_UberGrind1[];
extern char str_UberGrind2[];
extern char str_UberGrind3[];
extern char str_UberGrind4[];
extern char str_Trick1[];
extern char str_Trick2[];
extern char str_Trick3[];
extern char str_Trick4[];
extern char str_Trick5[];
extern char str_Trick6[];
extern char str_Trick7[];
extern char str_Trick8[];
extern char str_Trick9[];
extern char str_Trick10[];
extern char str_Trick11[];
extern char str_Trick12[];
extern char str_Trick13[];
extern char str_Trick14[];
extern char str_Trick15[];
extern char str_ResetPath[];
extern char str_CameraActivate[];
extern char str_CameraTurn[];
extern char str_CameraPitch[];
extern char str_CameraMove[];
extern char str_CameraStrafe[];
extern char str_CameraBoost[];
extern char str_CameraInGameTurn[];
extern char str_CameraInGamePitch[];
extern char str_CameraInGameZoom[];
extern char str_CameraInGameNext[];
extern char str_CameraNextStatCam[];
extern char str_CameraPrevStatCam[];
extern char str_CameraGoToStatCam[];
extern char str_MenuButton[];
extern char str_MenuKey[];
extern char str_MenuLeft[];
extern char str_MenuRight[];
extern char str_MenuUp[];
extern char str_MenuDown[];
extern char str_MenuLeftShift[];
extern char str_MenuRightShift[];
extern char str_EditorHelp[];
extern char str_EditorCursorSnap[];
extern char str_EditorRotateLeft[];
extern char str_EditorRotateRight[];
extern char str_EditorRotateUp[];
extern char str_EditorRotateDown[];
extern char str_EditorRotateHold[];
extern char str_EditorZoomIn[];
extern char str_EditorZoomOut[];
extern char str_EditorModeOrient[];
extern char str_EditorModeSlow[];
extern char str_EditorModeFast[];
extern char str_EditorModeFaster[];
extern char str_EditorModeLeft[];
extern char str_EditorModeRight[];
extern char str_EditorModeUp[];
extern char str_EditorModeDown[];
extern char str_EditorTeleportAI[];
extern char str_PEAddEvent[];
extern char str_PEStartPath[];
extern char str_PEMoveNode[];
extern char str_PEDeleteNode[];
extern char str_PEWaitForNoInput[];
extern char str_CVToggleDisplayMode[];
extern char str_CVMoveCursor[];
extern char str_CVTriggerHeld[];
extern char str_CVTriggerReleased[];
extern char str_CVMoveModelChangeAxis[];
extern char str_CVMoveModelToggle[];
extern char str_CVMoveModelCancel[];
extern char str_CVEditModelSelect[];
extern char str_CVEditModelHideMenu[];
extern char str_CVEditModelZeroValue[];
extern char str_FEAdvance[];
extern char str_ReplayExit[];
extern char str_ReplayPlay[];
extern char str_ReplayFForward[];
extern char str_ReplayFBackward[];
extern char str_ReplayStepForward[];
extern char str_ReplayStepSlow[];
extern char str_ReplayCycleCamera[];
extern char str_ReplayDebugLoad[];
extern char str_ReplayDebugSave[];
extern char str_NISSkip[];
extern char str_UIStart[];
extern char str_UISelect[];
extern char str_UIUp[];
extern char str_UIDown[];
extern char str_UILeft[];
extern char str_UIRight[];
extern char str_UIUp2[];
extern char str_UIDown2[];
extern char str_UILeft2[];
extern char str_UIRight2[];
extern char str_UINext[];
extern char str_UIPrevious[];
extern char str_UIOption[];
extern char str_UIMisc[];
extern char str_UIRShift1[];
extern char str_UIRShift2[];
extern char str_UILShift1[];
extern char str_UILShift2[];
extern char str_UIRShift1Held[];
extern char str_UIRShift2Held[];
extern char str_UILShift1Held[];
extern char str_UILShift2Held[];
extern char str_UICheatMode[];
extern char str_UICheatUp[];
extern char str_UICheatDown[];
extern char str_UICheatLeft[];
extern char str_UICheatRight[];
extern char str_UICheatButton1[];
extern char str_UICheatButton2[];
extern char str_UICheatButton3[];
extern char str_UICheatButton4[];
extern char str_UICheatAnyKey[];
extern char str_UICamZoom[];
extern char str_UICamRotate[];
extern char str_UICamPan[];
extern char str_UIUpHeld[];
extern char str_UIDownHeld[];
extern char str_UILeftHeld[];
extern char str_UIRightHeld[];
extern char str_UINextHeld[];
extern char str_UIPreviousHeld[];
extern char str_UIOptionHeld[];
extern char str_UIMiscHeld[];
extern char str_UINextReleased[];
extern char str_UIPreviousReleased[];
extern char str_UIOptionReleased[];
extern char str_UIMiscReleased[];
extern char str_ScriptMenuKey[];
extern char str_ScriptEditHelp[];
extern char str_ScriptEditHeadingDelta[];
extern char str_ScriptEditPitchDelta[];
extern char str_ScriptEditFOVDelta[];
extern char str_ScriptEditRollDelta[];
extern char str_ScriptEditJitterDelta[];
extern char str_ScriptEditJitterRollDelta[];
extern char str_ScriptEditManualForwardMove[];
extern char str_ScriptEditManualSideMove[];
extern char str_ScriptEditManualUpMove[];
extern char str_ScriptEditTargetForwardMove[];
extern char str_ScriptEditTargetSideMove[];
extern char str_ScriptEditTargetUpMove[];
extern char str_ScriptEditTargetCamDistDelta[];
extern char str_ScriptEditSubjectLeadDistDelta[];
extern char str_ScriptEditSubjectLeadHeightDelta[];
extern char str_ScriptEditSubjectMoveCamForward[];
extern char str_ScriptEditAlgoLeadDistDelta[];
extern char str_ScriptEditAlgoLeadHeightDelta[];
extern char str_ScriptEditAlgoCamDistDelta[];
extern char str_ScreenCapture[];
extern char str_VideoCapture[];
extern char str_NetRiderAnalyzerToggle[];
extern char str_MemCardKey[];
extern char str_TestCameraFB[];
extern char str_TestCameraLR[];
extern char str_TestCameraOnOff[];
extern char str_ChaseCamZoom[];
extern char str_ChaseCamLR[];
extern char str_ChaseCam[];
extern char str_ChaseManualCamHeading[];
extern char str_ChaseManualCamPitch[];
extern char str_ChaseManualCamStrafe[];
extern char str_ChaseManualCamForward[];
extern char str_ChaseManualCamFast[];
extern char str_TestTerrainType[];
extern char str_MissionDebugPlay[];
extern char str_MissionDebugPreview[];
extern char str_MissionDebugRecord[];
extern char str_MissionDebugAnyPressed[];
extern char str_VoipOnOff[];
extern char str_ConsoleReset[];
extern char str_ReplayMenuUp[];
extern char str_ReplayMenuDown[];
extern char str_ReplayTimeLine[];


/**
 * Loads an input map file and compiles it into a new cInputMap.
 *
 * Reads the file (cInputPreProcessor_loadFileSize()), creates a 0x18-byte "InputMap" for 205 actions, parses
 * the file data and frees it, compiles actions 0-204 by name ("CruiseTurn", "CruiseCrouch" ...
 * "ReplayTimeLine"), then drops the parsed file.
 *
 * @param path  the map file, e.g. "data/config/input.map"
 * @return the new cInputMap
 */
cInputMap* cSSXApp::loadInputMap(const char* path)
{
    cInputPreProcessor buf;
    int size;
    void* data = cInputPreProcessor_loadFileSize(&buf, path, &size);
    cInputMap* map = new (str_InputMap, 0, 0) cInputMap;
    map->init(205);
    cInputMap_loadMapFile(map, data, size);
    if (data != 0) {
        cMemMan_free(data);
    }
    map->compileMap(0, str_CruiseTurn);
    map->compileMap(1, str_CruiseCrouch);
    map->compileMap(2, str_CruiseBrake);
    map->compileMap(3, str_BoardPress);
    map->compileMap(4, str_BoardPivot);
    map->compileMap(5, str_AttackLeft);
    map->compileMap(6, str_AttackRight);
    map->compileMap(7, str_PrewindTurn);
    map->compileMap(8, str_PrewindSpin);
    map->compileMap(9, str_PrewindFlip);
    map->compileMap(10, str_AirAdjRotFB);
    map->compileMap(11, str_AirAdjRotLR);
    map->compileMap(12, str_LateSpin);
    map->compileMap(13, str_RailSpin);
    map->compileMap(14, str_Spin);
    map->compileMap(15, str_Flip);
    map->compileMap(16, str_WipeoutRecover);
    map->compileMap(17, str_JumpPressed);
    map->compileMap(18, str_JumpHeld);
    map->compileMap(19, str_BoostPressed);
    map->compileMap(20, str_BoostHeld);
    map->compileMap(21, str_Tweak);
    map->compileMap(22, str_OllieHeld);
    map->compileMap(23, str_RailBalance);
    map->compileMap(24, str_HandplantBalance);
    map->compileMap(25, str_Handplant);
    map->compileMap(26, str_GateAnticipate);
    map->compileMap(27, str_UberGrind1);
    map->compileMap(28, str_UberGrind2);
    map->compileMap(29, str_UberGrind3);
    map->compileMap(30, str_UberGrind4);
    map->compileMap(31, str_Trick1);
    map->compileMap(32, str_Trick2);
    map->compileMap(33, str_Trick3);
    map->compileMap(34, str_Trick4);
    map->compileMap(35, str_Trick5);
    map->compileMap(36, str_Trick6);
    map->compileMap(37, str_Trick7);
    map->compileMap(38, str_Trick8);
    map->compileMap(39, str_Trick9);
    map->compileMap(40, str_Trick10);
    map->compileMap(41, str_Trick11);
    map->compileMap(42, str_Trick12);
    map->compileMap(43, str_Trick13);
    map->compileMap(44, str_Trick14);
    map->compileMap(45, str_Trick15);
    map->compileMap(46, str_ResetPath);
    map->compileMap(47, str_CameraActivate);
    map->compileMap(48, str_CameraTurn);
    map->compileMap(49, str_CameraPitch);
    map->compileMap(50, str_CameraMove);
    map->compileMap(51, str_CameraStrafe);
    map->compileMap(52, str_CameraBoost);
    map->compileMap(53, str_CameraInGameTurn);
    map->compileMap(54, str_CameraInGamePitch);
    map->compileMap(55, str_CameraInGameZoom);
    map->compileMap(56, str_CameraInGameNext);
    map->compileMap(57, str_CameraNextStatCam);
    map->compileMap(58, str_CameraPrevStatCam);
    map->compileMap(59, str_CameraGoToStatCam);
    map->compileMap(60, str_MenuButton);
    map->compileMap(61, str_MenuKey);
    map->compileMap(62, str_MenuLeft);
    map->compileMap(63, str_MenuRight);
    map->compileMap(64, str_MenuUp);
    map->compileMap(65, str_MenuDown);
    map->compileMap(66, str_MenuLeftShift);
    map->compileMap(67, str_MenuRightShift);
    map->compileMap(68, str_EditorHelp);
    map->compileMap(69, str_EditorCursorSnap);
    map->compileMap(70, str_EditorRotateLeft);
    map->compileMap(71, str_EditorRotateRight);
    map->compileMap(72, str_EditorRotateUp);
    map->compileMap(73, str_EditorRotateDown);
    map->compileMap(74, str_EditorRotateHold);
    map->compileMap(75, str_EditorZoomIn);
    map->compileMap(76, str_EditorZoomOut);
    map->compileMap(77, str_EditorModeOrient);
    map->compileMap(78, str_EditorModeSlow);
    map->compileMap(79, str_EditorModeFast);
    map->compileMap(80, str_EditorModeFaster);
    map->compileMap(81, str_EditorModeLeft);
    map->compileMap(82, str_EditorModeRight);
    map->compileMap(83, str_EditorModeUp);
    map->compileMap(84, str_EditorModeDown);
    map->compileMap(85, str_EditorTeleportAI);
    map->compileMap(86, str_PEAddEvent);
    map->compileMap(87, str_PEStartPath);
    map->compileMap(88, str_PEMoveNode);
    map->compileMap(89, str_PEDeleteNode);
    map->compileMap(90, str_PEWaitForNoInput);
    map->compileMap(91, str_CVToggleDisplayMode);
    map->compileMap(92, str_CVMoveCursor);
    map->compileMap(93, str_CVTriggerHeld);
    map->compileMap(94, str_CVTriggerReleased);
    map->compileMap(95, str_CVMoveModelChangeAxis);
    map->compileMap(96, str_CVMoveModelToggle);
    map->compileMap(97, str_CVMoveModelCancel);
    map->compileMap(98, str_CVEditModelSelect);
    map->compileMap(99, str_CVEditModelHideMenu);
    map->compileMap(100, str_CVEditModelZeroValue);
    map->compileMap(101, str_FEAdvance);
    map->compileMap(102, str_ReplayExit);
    map->compileMap(103, str_ReplayPlay);
    map->compileMap(104, str_ReplayFForward);
    map->compileMap(105, str_ReplayFBackward);
    map->compileMap(106, str_ReplayStepForward);
    map->compileMap(107, str_ReplayStepSlow);
    map->compileMap(108, str_ReplayCycleCamera);
    map->compileMap(109, str_ReplayDebugLoad);
    map->compileMap(110, str_ReplayDebugSave);
    map->compileMap(111, str_NISSkip);
    map->compileMap(112, str_UIStart);
    map->compileMap(113, str_UISelect);
    map->compileMap(114, str_UIUp);
    map->compileMap(115, str_UIDown);
    map->compileMap(116, str_UILeft);
    map->compileMap(117, str_UIRight);
    map->compileMap(118, str_UIUp2);
    map->compileMap(119, str_UIDown2);
    map->compileMap(120, str_UILeft2);
    map->compileMap(121, str_UIRight2);
    map->compileMap(122, str_UINext);
    map->compileMap(123, str_UIPrevious);
    map->compileMap(124, str_UIOption);
    map->compileMap(125, str_UIMisc);
    map->compileMap(126, str_UIRShift1);
    map->compileMap(127, str_UIRShift2);
    map->compileMap(128, str_UILShift1);
    map->compileMap(129, str_UILShift2);
    map->compileMap(130, str_UIRShift1Held);
    map->compileMap(131, str_UIRShift2Held);
    map->compileMap(132, str_UILShift1Held);
    map->compileMap(133, str_UILShift2Held);
    map->compileMap(134, str_UICheatMode);
    map->compileMap(135, str_UICheatUp);
    map->compileMap(136, str_UICheatDown);
    map->compileMap(137, str_UICheatLeft);
    map->compileMap(138, str_UICheatRight);
    map->compileMap(139, str_UICheatButton1);
    map->compileMap(140, str_UICheatButton2);
    map->compileMap(141, str_UICheatButton3);
    map->compileMap(142, str_UICheatButton4);
    map->compileMap(143, str_UICheatAnyKey);
    map->compileMap(144, str_UICamZoom);
    map->compileMap(145, str_UICamRotate);
    map->compileMap(146, str_UICamPan);
    map->compileMap(147, str_UIUpHeld);
    map->compileMap(148, str_UIDownHeld);
    map->compileMap(149, str_UILeftHeld);
    map->compileMap(150, str_UIRightHeld);
    map->compileMap(151, str_UINextHeld);
    map->compileMap(152, str_UIPreviousHeld);
    map->compileMap(153, str_UIOptionHeld);
    map->compileMap(154, str_UIMiscHeld);
    map->compileMap(155, str_UINextReleased);
    map->compileMap(156, str_UIPreviousReleased);
    map->compileMap(157, str_UIOptionReleased);
    map->compileMap(158, str_UIMiscReleased);
    map->compileMap(159, str_ScriptMenuKey);
    map->compileMap(160, str_ScriptEditHelp);
    map->compileMap(161, str_ScriptEditHeadingDelta);
    map->compileMap(162, str_ScriptEditPitchDelta);
    map->compileMap(163, str_ScriptEditFOVDelta);
    map->compileMap(164, str_ScriptEditRollDelta);
    map->compileMap(165, str_ScriptEditJitterDelta);
    map->compileMap(166, str_ScriptEditJitterRollDelta);
    map->compileMap(167, str_ScriptEditManualForwardMove);
    map->compileMap(168, str_ScriptEditManualSideMove);
    map->compileMap(169, str_ScriptEditManualUpMove);
    map->compileMap(170, str_ScriptEditTargetForwardMove);
    map->compileMap(171, str_ScriptEditTargetSideMove);
    map->compileMap(172, str_ScriptEditTargetUpMove);
    map->compileMap(173, str_ScriptEditTargetCamDistDelta);
    map->compileMap(174, str_ScriptEditSubjectLeadDistDelta);
    map->compileMap(175, str_ScriptEditSubjectLeadHeightDelta);
    map->compileMap(176, str_ScriptEditSubjectMoveCamForward);
    map->compileMap(177, str_ScriptEditAlgoLeadDistDelta);
    map->compileMap(178, str_ScriptEditAlgoLeadHeightDelta);
    map->compileMap(179, str_ScriptEditAlgoCamDistDelta);
    map->compileMap(180, str_ScreenCapture);
    map->compileMap(181, str_VideoCapture);
    map->compileMap(182, str_NetRiderAnalyzerToggle);
    map->compileMap(183, str_MemCardKey);
    map->compileMap(184, str_TestCameraFB);
    map->compileMap(185, str_TestCameraLR);
    map->compileMap(186, str_TestCameraOnOff);
    map->compileMap(187, str_ChaseCamZoom);
    map->compileMap(188, str_ChaseCamLR);
    map->compileMap(189, str_ChaseCam);
    map->compileMap(190, str_ChaseManualCamHeading);
    map->compileMap(191, str_ChaseManualCamPitch);
    map->compileMap(192, str_ChaseManualCamStrafe);
    map->compileMap(193, str_ChaseManualCamForward);
    map->compileMap(194, str_ChaseManualCamFast);
    map->compileMap(195, str_TestTerrainType);
    map->compileMap(196, str_MissionDebugPlay);
    map->compileMap(197, str_MissionDebugPreview);
    map->compileMap(198, str_MissionDebugRecord);
    map->compileMap(199, str_MissionDebugAnyPressed);
    map->compileMap(200, str_VoipOnOff);
    map->compileMap(201, str_ConsoleReset);
    map->compileMap(202, str_ReplayMenuUp);
    map->compileMap(203, str_ReplayMenuDown);
    map->compileMap(204, str_ReplayTimeLine);
    map->purgeMapFile();
    return map;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_parseCommandLine);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" int strcasecmp(const char* a, const char* b);
extern int cRenderToggles_m_DisableHUD;
extern char str_track[];
extern char str_realfe[];
extern char str_nohud[];
extern char str_username_b[];
extern char str_password[];
extern char str_autolobby[];

#define MAX_7BF0(x, y) ((x) > (y) ? (x) : (y))

/**
 * Reads the game's command-line options (each starts with '-'; names compare case-insensitively).
 *
 * -track NAME stores NAME without its directory and cut at its first '.' in CommandLineTrack (+0xCC);
 * -username and -password store the next argument in UserName and Password; -realfe sets unk_60 (already 1
 * from the constructor), -nohud clears unk_64 and -autolobby sets unk_74. An option missing its value ends
 * the scan.
 *
 * Finally cRenderToggles_m_DisableHUD is set to (unk_64 == 0), so -nohud sets it.
 *
 * @param argc  number of arguments; argv[0] is skipped
 * @param argv  the arguments
 */
// PORT: cBXString keeps its length in a header 8 bytes before the text (pointer held in int).
void cSSXApp::parseCommandLine(int argc, char** argv)
{
    int i = 1;
    while (i < argc) {
        if (argv[i][0] == '-') {
            char* opt = &argv[i][1];
            if (strcasecmp(opt, str_track) == 0) {
                i++;
                if (i >= argc) {
                    break;
                }
                cBXString track(argv[i]);
                int slash = track.reverseFind('/');
                int backslash = track.reverseFind('\\');
                int colon = track.reverseFind(':');
                int sepPos = MAX_7BF0(slash, MAX_7BF0(backslash, colon));
                if (sepPos >= 0) {
                    track = track.right(track.getData()->DataLength - sepPos - 1);
                }
                int dot = track.find('.', 0);
                if (dot >= 0) {
                    track = track.left(dot);
                }
                cBXString_operatorE(&CommandLineTrack, &track);
            } else if (strcasecmp(opt, str_username_b) == 0) {
                i++;
                if (i >= argc) {
                    break;
                }
                cBXString_operatorE1(&UserName, argv[i]);
            } else if (strcasecmp(opt, str_password) == 0) {
                i++;
                if (i >= argc) {
                    break;
                }
                cBXString_operatorE1(&Password, argv[i]);
            } else if (strcasecmp(opt, str_realfe) == 0) {
                UseRealFE = 1;
            } else if (strcasecmp(opt, str_nohud) == 0) {
                ShowHUD = 0;
            } else if (strcasecmp(opt, str_autolobby) == 0) {
                AutoLobby = 1;
            }
        }
        i++;
    }
    cRenderToggles_m_DisableHUD = ShowHUD == 0;
}
#endif

extern "C" int cPadCache_flush(void* mgr);
extern void* PadCache;

//99.9%
INCLUDE_ASM("main/ssxapp", cSSXApp_flush__Fv);
#ifdef SKIP_ASM
/**
 * Flushes the pad input cache, if one exists.
 *
 * @return the result of cPadCache_flush(), or 0 when there is no PadCache
 */
int cSSXApp::flush()
{
    if (PadCache != 0) {
        return cPadCache_flush(PadCache);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_preUpdate);
#ifdef SKIP_ASM
extern "C" bool cPadCache_nextInput(void* pad);
extern "C" void cCommSystem_update(void* p);
extern "C" void cUsbKeyboard_update(void* p);
extern "C" int cPadCache_numButtons(void* self, int i);
extern "C" void* cPadCache_buttonValues(void* self, int i);
extern "C" void cInputPad_update(void* target, int a, void* data);
extern void* PadCache;
extern void* Keyboard;

/**
 * Starts a frame's input: when the pad cache has a new sample, updates the network and keyboard and feeds the
 * pads.
 *
 * Advances the pad cache's read position (cPadCache_nextInput); on success it updates cCommSystem_mCommSystem and
 * the keyboard object Keyboard when they exist, and passes each of the two sample slots (value count and
 * values) to InputPads[i] through cInputPad_update().
 *
 * @return true when a new input sample was taken, false when none was ready
 */
bool cSSXApp::preUpdate()
{
    if (PadCache != 0 && cPadCache_nextInput(PadCache) != 0) {
        if (cCommSystem_mCommSystem != 0) {
            cCommSystem_update(cCommSystem_mCommSystem);
        }
        if (Keyboard != 0) {
            cUsbKeyboard_update(Keyboard);
        }
        int i;
        for (i = 0; i < 2; i++) {
            int valueCount = cPadCache_numButtons(PadCache, i);
            void* values = cPadCache_buttonValues(PadCache, i);
            PC_HOOK(pad_line, i, valueCount, values); // PC: the controls' filters on the line (pc/controls/state.cpp)
            cInputPad_update(InputPads[i], valueCount, values);
        }
        return true;
    }
    return false;
}
#endif

extern "C" void cPadCache_cacheInput(void* mgr);

//99.89%
INCLUDE_ASM("main/ssxapp", cSSXApp_timerCallback__Fv);
#ifdef SKIP_ASM
/**
 * Timer callback that caches the current pad input, if a pad cache exists.
 */
void cSSXApp::timerCallback()
{
    if (PadCache != 0) {
        cPadCache_cacheInput(PadCache);
    }
}
#endif

void* cMCOverlayManager_getManager();

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_getMCManager);
#ifdef SKIP_ASM
/**
 * Returns the memory-card overlay manager.
 *
 * @return the result of cMCOverlayManager_getManager()
 */
extern "C" void* cSSXApp_getMCManager()
{
    return cMCOverlayManager_getManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_hasMCManager);
#ifdef SKIP_ASM
extern "C" void cMCOverlayManager_hasManager();

/**
 * Asks whether the memory card overlay manager exists: calls cMCOverlayManager_hasManager, which tests cMCOverlayManager_instance.
 *
 * The source declares it void, but the callee's result stays in the return register.
 */
extern "C" void cSSXApp_hasMCManager(void) {
    cMCOverlayManager_hasManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_purge);
#ifdef SKIP_ASM
void operator_delete(int* p);
extern "C" void cUIFontInterface_purgeFonts(void* p);
extern "C" void cPadCache_purge(void* p);
extern "C" void cSSXScriptEngine_DeInitOnce(void* p);
extern "C" void FILESYS_delbigsync(int bighandle, int priority);
// PORT: WORLDTRIGGERMANAGER_DeInit is declared (void*) but never reads it; this caller passes nothing.
extern "C" void WORLDTRIGGERMANAGER_DeInit_noarg() __asm__("WORLDTRIGGERMANAGER_DeInit");
extern "C" void SSXAUDIO_DeInit();
extern "C" void cBE_purgeBE(void* p);
extern "C" void cGameModeMan_purgeGM(void* p);
extern "C" void _$_15cFEAsyncManager(void* p, int flags);
extern void* PadCache;

/**
 * Shuts the application down: frees what init and initload created and closes the big files.
 *
 * Deletes both InputMaps, the font interface, the pad cache, ScriptEngine and GrMan (after its slot 3);
 * closes the script, character and audio big files (handles +0xD4 to +0x118); deinits the world triggers and
 * audio; purges the BE and GameModeMan; deletes the cFEAsyncManager and ConsoleConfig; clears SSXApp.
 *
 * InputPads, Inputs, LoadIndicator and FELocale are not freed here.
 */
void cSSXApp::purge()
{
    int i;
    for (i = 0; i < 2; i++) {
        if (InputMaps[i]) {
            operator_delete((int*)InputMaps[i]);
        }
    }
    cUIFontInterface* fontInterface = Fonts;
    if (fontInterface) {
        cUIFontInterface_purgeFonts(fontInterface);
        operator_delete((int*)fontInterface);
    }
    int* mgr = (int*)PadCache;
    Fonts = 0;
    PadCache = 0;
    cPadCache_purge(mgr);
    operator_delete(mgr);
    if (ScriptEngine) {
        cSSXScriptEngine_DeInitOnce(ScriptEngine);
        delete ScriptEngine;
        ScriptEngine = 0;
    }
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        ps2GraphicsMan->Purge();
    }
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        if (ps2GraphicsMan) {
            delete ps2GraphicsMan;
        }
    }
    GrMan = 0;
    if (mScriptDataBigFile) FILESYS_delbigsync(mScriptDataBigFile, 100);
    if (mModelBigFile) FILESYS_delbigsync(mModelBigFile, 100);
    for (i = 0; i < 11; i++) {
        if (mTextureBigFile[i]) {
            FILESYS_delbigsync(mTextureBigFile[i], 100);
        }
    }
    if (mRewardsBigFile) FILESYS_delbigsync(mRewardsBigFile, 100);
    WORLDTRIGGERMANAGER_DeInit_noarg();
    SSXAUDIO_DeInit();
    if (mAudioBigFile) FILESYS_delbigsync(mAudioBigFile, 100);
    if (mMusicBigFile) FILESYS_delbigsync(mMusicBigFile, 100);
    if (mMusic2BigFile) FILESYS_delbigsync(mMusic2BigFile, 100);
    if (mSpeechBigFile) FILESYS_delbigsync(mSpeechBigFile, 100);
    if (BE) cBE_purgeBE(BE);
    cGameModeMan_purgeGM(GameModeMan);
    delete mFEAsyncManager;
    {
        cConsoleConfig* consoleConfig = ConsoleConfig;
        delete consoleConfig;
    }
    SSXApp = 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_startGameLoad);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" cGame* cGame_cGame(void* self);
extern "C" void* cGameModeMan_getGM();
extern char str_GameModule[];

/**
 * Starts the in-game module: creates the cGame and queues it as the application's next module.
 *
 * Allocates 0x22C bytes ("GameModule"), runs cGame_cGame(), stores the result in Game and refreshes
 * GameModeMan from cGameModeMan_getGM().
 */
void cSSXApp::startGameLoad()
{
    PC_HOOK(game_start, this); // PC: an imported track enters location 22 (pc/tracks/location.cpp)
#if RETAIL_VTABLES
    cGame* game = cGame_cGame(cMemMan_alloc(556, str_GameModule, 0, 0));
#else
    cGame* game = new (str_GameModule, 0, 0) cGame;
#endif /* RETAIL_VTABLES */
    Game = game;
    setNextModule(game);
    GameModeMan = (cGameModeMan*)cGameModeMan_getGM();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_startFELoad);
#ifdef SKIP_ASM
extern int cFEPopupConfirm_mUsePreFE;
extern char str_FEModule[];
extern "C" cRealFE* cRealFE_cRealFE(void* p);
extern "C" cDebugFE* cDebugFE_cDebugFE(void* p);

/**
 * Starts the front-end module: creates the real or the debug front end and queues it as the next module.
 *
 * Clears cFEPopupConfirm_mUsePreFE, then builds the 0xB5AE0-byte real front end (RealFE) when unk_60 is set, as the
 * constructor leaves it, or else the 0x238-byte debug front end (DebugFE); both are tagged "FEModule".
 */
void cSSXApp::startFELoad()
{
    PC_HOOK(fe_start, this); // PC: location 22 restored when the game module ends (pc/tracks/location.cpp)
    PC_HOOK(race_boot, this); // PC: the boot's profiles for online races, at the first start (pc/net/race.cpp)
    cFEPopupConfirm_mUsePreFE = 0;
#ifdef HOST
    {   // the debug front end: SSX3_DEBUGFE, or a descriptor race (SSX3_RACE; a net client, SSX3_CONNECT: pc/net/)
        extern const char* GfxGetEnv(const char* name);
        if (GfxGetEnv("SSX3_DEBUGFE") || GfxGetEnv("SSX3_RACE") || GfxGetEnv("SSX3_CONNECT"))
            UseRealFE = 0;
    }
#endif /* HOST */
    if (UseRealFE != 0) {
#if RETAIL_VTABLES
        cRealFE* frontEnd = cRealFE_cRealFE(cMemMan_alloc(0xB5AE0, str_FEModule, 0, 0));
#else
        cRealFE* frontEnd = new (str_FEModule, 0, 0) cRealFE;
#endif /* RETAIL_VTABLES */
        RealFE = frontEnd;
        setNextModule(frontEnd);
    } else {
#if RETAIL_VTABLES
        cDebugFE* frontEnd = cDebugFE_cDebugFE(cMemMan_alloc(568, str_FEModule, 0, 0));
#else
        cDebugFE* frontEnd = new (str_FEModule, 0, 0) cDebugFE;
#endif /* RETAIL_VTABLES */
        DebugFE = frontEnd;
        setNextModule(frontEnd);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", cSSXApp_initload);
#ifdef SKIP_ASM
extern "C" void initOnline();
extern "C" int BXFILE_exists(const char* name);
extern "C" int FILESYS_addbigsync(const char* name, int a1, int a2, void* out);
extern "C" void dnas_addOverlayArchive();
extern "C" void* cSSXScriptEngine_cSSXScriptEngine(void* self);
extern "C" void cSSXScriptEngine_InitOnce(void* self);
int GetHashValue32(const char* s) __asm__("GetHashValue32__FPc");
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cRiderAnimBase_initAIAnimEventMap();
extern "C" cSSXAudio* cAudioInterface_bxAudio();
extern "C" int cSSXAudio_BEAudioModeToAudioMode(void* self, unsigned char a1);
extern "C" void SSXAUDIO_Init(int a);
extern "C" void setLoaderThreadPriority();
extern "C" void cSSXAudio_ApplyMusicVolume(void* opt, int v);
extern "C" void cSSXAudio_SetSFXVolume(void* opt, int v);
extern "C" void cSSXAudio_ApplySpeechVolume(void* opt, int v);
extern "C" void cSSXAudio_SetDJSpeech(void* opt, int v);
extern "C" void cSSXAudio_SetArcadeSFX(void* opt, int v);
void WORLDTRIGGERMANAGER_Init();
extern "C" int strcmp(const void* a, const void* b);

extern char str_data_audio_music_big[];
extern char str_data_audio_music2_big[];
extern char str_data_audio_audio_big[];
extern char str_data_audio_speech_big[];
extern char str_data_scripts_scdat_big[];
extern char* cSSXApp_modelBigFileName;
extern char* cSSXApp_rewardsBigFileName;
extern char* cSSXApp_textureBigFileTable[];
extern char str_ScriptEngine[];
extern char str_data_config_input_map[];
extern char str_data_config_input2_map[];
extern char str_Input[];
extern char str_cUIFontInterface[];
extern char str_fefont_b[];
extern char str_hudfont_b[];
extern char str_data_fonts_fefont_sfn[];
extern char str_data_fonts_hudfont_sfn[];
extern char str_GameAnimMap[];
extern char str_AnimDataBase[];
extern char str_empty_t[];
extern int cBENewRaceInterface_commandLineTrack;

extern tBEOptionDB cBEOptionInterface_mOption;

// The option block by value, as be/bedbreward's getOptions returns it (retail copies all 0x288 bytes per read).
static inline tBEOptionDB getOptions()
{
    return cBEOptionInterface_mOption;
}

/**
 * Runs the game's one-time load: network modules, big files, scripts, input, fonts, animation data and audio.
 *
 * Calls initOnline(); opens the music, music2, audio and speech big files that exist, then scdat.big,
 * mdlps2.big, the 11 character texture files and rwrdps2.big; creates the ScriptEngine; loads input.map and
 * input2.map into InputMaps and gives both players a cInput using InputMaps[0]; loads fefont and hudfont.
 *
 * Then applies the BE options and the locale, builds GameAnimMap and AnimDataBase, starts audio with the
 * saved volumes, inits the world triggers, and copies a non-empty CommandLineTrack into the string
 * cBENewRaceInterface_commandLineTrack.
 */
void cSSXApp::initload()
{
    initOnline();
    if (BXFILE_exists(str_data_audio_music_big)) {
        FILESYS_addbigsync(str_data_audio_music_big, 0, 100, &mMusicBigFile);
    }
    if (BXFILE_exists(str_data_audio_music2_big)) {
        FILESYS_addbigsync(str_data_audio_music2_big, 0, 100, &mMusic2BigFile);
    }
    if (BXFILE_exists(str_data_audio_audio_big)) {
        FILESYS_addbigsync(str_data_audio_audio_big, 0, 100, &mAudioBigFile);
    }
    if (BXFILE_exists(str_data_audio_speech_big)) {
        FILESYS_addbigsync(str_data_audio_speech_big, 0, 100, &mSpeechBigFile);
    }
    dnas_addOverlayArchive();
    FILESYS_addbigsync(str_data_scripts_scdat_big, 0, 100, &mScriptDataBigFile);
    FILESYS_addbigsync(cSSXApp_modelBigFileName, 0, 100, &mModelBigFile);
    for (int i = 0; i < 11; i++) {
        FILESYS_addbigsync(cSSXApp_textureBigFileTable[i], 0, 100, &mTextureBigFile[i]);
    }
    FILESYS_addbigsync(cSSXApp_rewardsBigFileName, 0, 100, &mRewardsBigFile);
#if RETAIL_VTABLES
    cSSXScriptEngine* sm = (cSSXScriptEngine*)cSSXScriptEngine_cSSXScriptEngine(cMemMan_alloc(2640, str_ScriptEngine, 0, 0));
#else
    cSSXScriptEngine* sm = new (str_ScriptEngine, 0, 0) cSSXScriptEngine;
#endif /* RETAIL_VTABLES */
    ScriptEngine = sm;
    cSSXScriptEngine_InitOnce(sm);
    InputMaps[0] = loadInputMap(str_data_config_input_map);
    InputMaps[1] = loadInputMap(str_data_config_input2_map);
    for (int j = 0; j < 2; j++) {
        Inputs[j] = new (str_Input, 0, 0) cInput(InputPads[j], InputMaps[0]);
    }
    cUIFontInterface*& fonts = Fonts;
    fonts = new (str_cUIFontInterface, 0, 0) cUIFontInterface;
    Fonts->addFontEntry(0, str_data_fonts_fefont_sfn, GetHashValue32(str_fefont_b));
    Fonts->addFontEntry(1, str_data_fonts_hudfont_sfn, GetHashValue32(str_hudfont_b));
    Fonts->loadFonts();
    BE = (cBE*)cBE_getBE();
    activateBEOptions();
    initLocale();
    cRiderAnimBase_initAIAnimEventMap();
    GameAnimMap = new (str_GameAnimMap, 0, 0) cGameAnimMap;
    GameAnimMap->initMap();
    AnimDataBase = new (str_AnimDataBase, 0, 0) cAnimDataBase;
    cBE_getInterface_Fv(cBE_getBE(), 4);
    SSXAUDIO_Init(cSSXAudio_BEAudioModeToAudioMode(cAudioInterface_bxAudio(), cBEOptionInterface_mOption.iSoundMode));
    setLoaderThreadPriority();
    cSSXAudio_ApplyMusicVolume(cAudioInterface_bxAudio(), getOptions().iRadioBigVolume);
    cSSXAudio_SetSFXVolume(cAudioInterface_bxAudio(), getOptions().iSFXVolume);
    cSSXAudio_ApplySpeechVolume(cAudioInterface_bxAudio(), getOptions().iCharVolume);
    cSSXAudio_SetDJSpeech(cAudioInterface_bxAudio(), getOptions().iUseDJSpeech != 0);
    cSSXAudio_SetArcadeSFX(cAudioInterface_bxAudio(), getOptions().iUseArcadeSFX != 0);
    WORLDTRIGGERMANAGER_Init();
    if (strcmp(CommandLineTrack.Str, str_empty_t)) {
        cBE_getInterface_Fv(cBE_getBE(), 0);
        cBXString_operatorE1(&cBENewRaceInterface_commandLineTrack, CommandLineTrack.Str);
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_initLocale);
#ifdef SKIP_ASM
extern "C" void* cBE_getBE();
// PORT: cBE_getInterface__Fv really takes (be, kind); bound by asm label
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void* cFELocale_cFELocale(void* self);
extern "C" void cFELocale_loadCommon(void* self);
extern char str_FELocale[];

struct sOptions_228A78 {
    unsigned int pad0 : 22;
    unsigned int language : 3;
    unsigned int pad25 : 7;
    int data[0x284 / 4];
};
extern sOptions_228A78 cBEOptionInterface_mOption_228A78 __asm__("cBEOptionInterface_mOption");


static inline int optLanguage_228A78(sOptions_228A78 o)
{
    return o.language;
}

/**
 * Creates the front-end locale if needed and sets it to the language chosen in the options.
 *
 * Allocates the 0xC0-byte "FELocale" on first use, passes the options' language field (bits 22-24 of
 * cBEOptionInterface_mOption) to its setLanguage (vtable slot 3), then calls cFELocale_loadCommon() on it. BE interface
 * 4 is fetched and unused.
 */
void cSSXApp::initLocale()
{
    if (FELocale == 0) {
#if RETAIL_VTABLES
        FELocale = (cFELocale*)cFELocale_cFELocale(cMemMan_alloc(0xC0, str_FELocale, 0, 0));
#else
        FELocale = new (str_FELocale, 0, 0) cFELocale;
#endif /* RETAIL_VTABLES */
    }
    cBE_getInterface_Fv(cBE_getBE(), 4);
    cFELocale* loc = FELocale;
#if RETAIL_VTABLES
    sVEntry<void(void*, int)>* vt = (sVEntry<void(void*, int)>*)VPTR_OF(cUILocaleInterface, loc);
    void* thisp = vthis(loc, vt[3]); // slot 3: setLanguage
    void (**pfn)(void*, int) = &vt[3].fn;
    (*pfn)(thisp, optLanguage_228A78(cBEOptionInterface_mOption_228A78));
#else
    loc->setLanguage(optLanguage_228A78(cBEOptionInterface_mOption_228A78));
#endif /* RETAIL_VTABLES */
    cFELocale_loadCommon(FELocale);
}
#endif

extern "C" void WORLDTRIGGERMANAGER_DeInit(void* self);
extern "C" void SSXAUDIO_DeInit();
extern "C" void cAppMan_loadexecpurge(void* self);


//99.95%
INCLUDE_ASM("main/ssxapp", cSSXApp_loadexecpurge__FPv);
#ifdef SKIP_ASM
/**
 * Shuts down the world triggers, audio, the current module and the graphics, probably before a LoadExecPS2.
 *
 * Calls WORLDTRIGGERMANAGER_DeInit(), SSXAUDIO_DeInit() and cAppMan_loadexecpurge() (the current module's
 * slot 3, then its deletion), then the graphics manager's loadexecpurge (vtable slot 119).
 */
void cSSXApp::loadexecpurge()
{
    WORLDTRIGGERMANAGER_DeInit(this);
    SSXAUDIO_DeInit();
    cAppMan_loadexecpurge(this);
    cGraphicsMan_TheGraphicsMan->loadexecpurge();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_activateBEOptions);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
extern tBEOptionDB cBEOptionInterface_mOption;

// The option block by value, as be/bedbreward's getOptions returns it (retail copies all 0x288 bytes per read).
static inline tBEOptionDB GetOptions_228C08()
{
    return cBEOptionInterface_mOption;
}

/**
 * Applies the saved display options to the graphics manager: the TV display format and the screen offset.
 *
 * Passes the options' 2-bit display format (iUseWidescreen of cBEOptionInterface_mOption; values above 2 count as 0) to
 * GrMan's slot 40 (0 normal, 1 letterbox, 2 widescreen, by the scales cPS2GraphicsMan_SetTVDisplayFormat sets), then
 * iHzDelta and iVtDelta to slot 12 (SetScreenOffset), the screen x and y offset.
 */
void cSSXApp::activateBEOptions()
{
    cBE_getInterface_Fv(cBE_getBE(), 4);
    switch (GetOptions_228C08().iUseWidescreen) {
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
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
#if RETAIL_VTABLES
    sVEntry<void(void*, int, int)>* vt = (sVEntry<void(void*, int, int)>*)VPTR_OF(cGraphicsMan, ps2GraphicsMan);
    void* thisp = vthis(ps2GraphicsMan, vt[12]); // slot 12: SetScreenOffset
    void (**pfn)(void*, int, int) = &vt[12].fn;
    (*pfn)(thisp, GetOptions_228C08().iHzDelta, GetOptions_228C08().iVtDelta);
#else
    ps2GraphicsMan->SetScreenOffset(GetOptions_228C08().iHzDelta, GetOptions_228C08().iVtDelta);
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initOnline);
#ifdef SKIP_ASM
extern int bxIop_instance;
extern int EnableOnline;
extern char str_cdrom0[];
extern char str_1[];
extern char str_PPP_IRX[];
extern char str_USBD_IRX[];
extern char str_hub_1[];
extern char str_USBKB_IRX[];
extern char str_keybd_2[];
extern char str_DEV9_IRX[];
extern char str_INET_IRX[];
extern char str_mem_96KB[];
extern char str_icon_pct_sCNF_SYS_NET_ICOpct_spct_cicons[];
extern char str_NETCNF_IRX[];
extern char str_INETCTL_IRX[];
extern char str_no_auto[];
extern char str_SMAP_IRX[];
extern char str_dial_pct_sCNF_DIAL_SPD_CNFpct_spct_c_nog[];
extern char str_SPDUART_IRX[];
extern char str_PPPOE_IRX[];
extern char str_LIBNET_IRX[];
extern char str_DRTYSCKF_IRX[];
extern char str_LGAUD_IRX[];
extern char str_rpc_0[];
extern char str_VOIPF_IRX[];
extern "C" int bxIop_loadModule(int loader, const char* name, int flags, int argLen, const char* args);
extern "C" void bxIop_installPowerOffHandler(int loader);
extern "C" void bxIop_loadMsifrpc(int loader);
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void THREAD_yieldticks(int ticks);
extern "C" void func_0040B130(int a);
extern "C" void voipRpc_bind();
extern "C" void voipRpc_unbind();
extern "C" void cUsbKeyboard_createInstance();

/**
 * Loads the IOP modules for USB, the keyboard, the network adapter, the modem and voice chat.
 *
 * Loads USBD, USBKB, DEV9, INET, NETCNF (with icon paths), INETCTL, SMAP and PPP through bxIop_loadModule.
 * EnableOnline (network hardware present) is set when SMAP (network adapter) or SPDUART (modem) loads, and
 * PPPOE is loaded only after SMAP.
 *
 * With network hardware it then loads MSIFRPC, LIBNET, DRTYSCKF (DirtySock) and LGAUD; when VOIPF loads it
 * binds a SIF RPC client, probably VOIPF's (voipRpc_bind), else marks it unbound (voipRpc_unbind).
 */
extern "C" void initOnline()
{
    char buf[0x100];
    bxIop_loadModule(bxIop_instance, str_USBD_IRX, 0, 43, str_hub_1);
    int ok = 0;
    bxIop_loadModule(bxIop_instance, str_USBKB_IRX, 0, 0x10, str_keybd_2);
    bxIop_loadModule(bxIop_instance, str_DEV9_IRX, 0, 0, 0);
    bxIop_installPowerOffHandler(bxIop_instance);
    bxIop_loadModule(bxIop_instance, str_INET_IRX, 1, 18, str_mem_96KB);
    int n = sprintf(buf, str_icon_pct_sCNF_SYS_NET_ICOpct_spct_cicons, str_cdrom0, str_1, 0, str_cdrom0, str_1);
    bxIop_loadModule(bxIop_instance, str_NETCNF_IRX, 1, n + 1, buf);
    bxIop_loadModule(bxIop_instance, str_INETCTL_IRX, 1, 20, str_no_auto);
    EnableOnline = 0;
    if (bxIop_loadModule(bxIop_instance, str_SMAP_IRX, 0, 0, 0) >= 0) {
        EnableOnline = 1;
        ok = 1;
    }
    bxIop_loadModule(bxIop_instance, str_PPP_IRX, 1, 0, 0);
    n = sprintf(buf, str_dial_pct_sCNF_DIAL_SPD_CNFpct_spct_c_nog, str_cdrom0, str_1, 0);
    if (bxIop_loadModule(bxIop_instance, str_SPDUART_IRX, 0, n + 1, buf) >= 0) {
        EnableOnline = 1;
    }
    if (EnableOnline && ok) {
        bxIop_loadModule(bxIop_instance, str_PPPOE_IRX, 1, 0, 0);
    }
    THREAD_yieldticks(10);
    if (EnableOnline) {
        bxIop_loadMsifrpc(bxIop_instance);
        bxIop_loadModule(bxIop_instance, str_LIBNET_IRX, 1, 0, 0);
        func_0040B130(0);
        bxIop_loadModule(bxIop_instance, str_DRTYSCKF_IRX, 1, 0, 0);
        bxIop_loadModule(bxIop_instance, str_LGAUD_IRX, 0, 18, str_rpc_0);
        if (bxIop_loadModule(bxIop_instance, str_VOIPF_IRX, 0, 0, 0) >= 0) {
            voipRpc_bind();
        } else {
            voipRpc_unbind();
        }
    }
    cUsbKeyboard_createInstance();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", __11cCrowdMan2d);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_resetSlots(cCrowdMan2d* self);
// The ctor's retail name mangles an int parameter; it receives the allocated block.
void* cCrowdRender2D_cCrowdRender2D(void* mem) __asm__("cCrowdRender2D_cCrowdRender2D__Fi");
void* cCrowdRender2D_constructCrowdAnim2D(void* r);
extern char str_cCrowdRender2D[];
extern int TheCrowdMan2d;

inline void* operator new[](unsigned int, void* p) { return p; }

struct sCrowdCfg_229180 {
    short f0;
    short f2;
    short f4;
    short f6;
    int f8;
    int fC;
    int f10;
};
extern sCrowdCfg_229180 cCrowdMan2d_sharedPose_229180[] __asm__("cCrowdMan2d_sharedPose");

struct sCrowdId_229180 {
    unsigned int id;
    sCrowdId_229180() : id(0xFFFFFFFF) {}
};

struct sCrowdSlot_229180 {
    char data[0x40];
    sCrowdSlot_229180() {}
};

struct sCrowdRest_229180 {
    char data[0x20];
    sCrowdRest_229180() {}
};

static inline int AnimCount_229180(char* anim)
{
    return *(int*)(anim + 0x10);
}


/**
 * Constructs the 2D crowd manager: empty quad slots, its crowd renderer and animation, and the shared crowd record.
 *
 * Builds 128 resource ids (+0x8) set to 0xFFFFFFFF, 128 0x40-byte quad slots (+0x210) and the 40 0x20-byte marker ring
 * entries (+0x2220); makes itself the singleton TheCrowdMan2d. Creates a cCrowdRender2D (0x10 bytes, tag "cCrowdRender2D")
 * at +0x0 and its animation (cCrowdRender2D_constructCrowdAnim2D) at +0x4. Fills the shared record cCrowdMan2d_sharedPose: the
 * first short takes the animation's current frame texture id (+0x10), +0xC 0x20000, the shorts at +0x2, +0x4 and +0x6
 * -1, +0x8 and +0x10 0. Then resets the slots (cCrowdMan2d_resetSlots). cGame_load builds it as CrowdMan2d (10016 bytes).
 */
cCrowdMan2d::cCrowdMan2d()
{
    new ((char*)&mQuadId[0]) sCrowdId_229180[128];
    new ((char*)&mQuad[0]) sCrowdSlot_229180[128];
    new ((char*)&mMarker[0]) sCrowdRest_229180[40];
    // PORT: the singleton pointer is held in an int global
    TheCrowdMan2d = (int)this;
    mpRender = (cCrowdRender2D*)cCrowdRender2D_cCrowdRender2D(cMemMan_alloc(0x10, str_cCrowdRender2D, 0x20000000, 0));
    char* anim = (char*)cCrowdRender2D_constructCrowdAnim2D(mpRender);
    mpAnim = (cCrowdAnim2D*)anim;
    cCrowdMan2d_sharedPose_229180[0].f0 = AnimCount_229180(anim);
    cCrowdMan2d_sharedPose_229180[0].fC = 0x20000;
    cCrowdMan2d_sharedPose_229180[0].f10 = 0;
    cCrowdMan2d_sharedPose_229180[0].f2 = -1;
    cCrowdMan2d_sharedPose_229180[0].f4 = -1;
    cCrowdMan2d_sharedPose_229180[0].f8 = 0;
    cCrowdMan2d_sharedPose_229180[0].f6 = -1;
    resetSlots();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", _$_11cCrowdMan2d);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_releaseAllQuads(cCrowdMan2d* self);
extern int TheCrowdMan2d;
void operator_delete(int* p);
void cCrowdRender2D__cCrowdRender2D(int* self, int flags);

/**
 * Destroys the 2D crowd manager: releases every slot, clears the singleton TheCrowdMan2d, frees the animation (+0x4),
 * destroys the renderer (+0x0) and frees the object when bit 0 of g++'s delete flag is set.
 *
 * Uses cCrowdMan2d_releaseAllQuads, operator_delete and cCrowdRender2D__cCrowdRender2D(renderer, 3). cGame_purge calls it.
 */
cCrowdMan2d::~cCrowdMan2d()
{
    releaseAllQuads();
    int* crowdAnim = (int*)mpAnim;
    TheCrowdMan2d = 0;
    operator_delete(crowdAnim);
    int* renderer = *(int**)this;
    if (renderer != 0) {
        cCrowdRender2D__cCrowdRender2D(renderer, 3);
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_resetSlots);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
unsigned int BXrand();



/**
 * Resets the 2D crowd manager's slots and markers.
 *
 * Clears the crowd level (+0x2210) and the 128 quad slots (+0x210, 0x2000 bytes); sets every resource id (+0x8) to
 * 0xFFFFFFFF and every slot's delay (+0x30) to 300 + BXrand() % 300; clears the marker ring index (+0x2214) and its 40
 * entries (+0x2220, 1280 bytes).
 */
void cCrowdMan2d::resetSlots()
{
    cCrowdMan2d* crowd = this;
    int i;
    crowd->mCheerLevel = 0;
    MEM_fill(((&crowd->mQuad[0])), 0, 0x2000);
    for (i = 0; i < 128; i++) {
        crowd->mQuadId[i] = 0xFFFFFFFF;
        ((&crowd->mQuad[0]))[i].mDelay = BXrand() % 300 + 300;
    }
    crowd->mMarkerIndex = 0;
    MEM_fill(((char*)&crowd->mMarker[0]), 0, 1280);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_releaseAllQuads);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" void cCrowdMan2d_freeQuad(cCrowdMan2d* self, int a1);

/**
 * Releases every used quad slot of the 2D crowd manager (each resource id at +0x8 other than 0xFFFFFFFF) with
 * cCrowdMan2d_freeQuad.
 */
void cCrowdMan2d::releaseAllQuads()
{
    int i;
    for (i = 0; i < 0x80; i++) {
        unsigned int* slotId = &mQuadId[0] + i;
        if (*slotId != cCrowdMan2d::kFreeQuad) {
            freeQuad(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_releaseSectionQuads);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_freeQuad(cCrowdMan2d* self, int a1);

/**
 * Releases the 2D crowd manager's quad slots in one world section: each used slot whose resource id has @p id as its
 * low (section) byte.
 *
 * cGame_sectionUnloading calls it through the singleton TheCrowdMan2d.
 *
 * @param id  the world section id
 */
void cCrowdMan2d::releaseSectionQuads(int id)
{
    int i;
    for (i = 0; i < 0x80; i++) {
        unsigned int* slotId = &mQuadId[0] + i;
        if (*slotId != cCrowdMan2d::kFreeQuad && *(unsigned char*)slotId == id) {
            freeQuad(i);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_restart);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_releaseAllQuads(cCrowdMan2d* self);
extern "C" void cCrowdMan2d_resetSlots(cCrowdMan2d* self);

/**
 * Restarts the 2D crowd manager: releases every slot (cCrowdMan2d_releaseAllQuads) and resets slots and markers (cCrowdMan2d_resetSlots).
 *
 * cGame_partialRestart calls it.
 */
void cCrowdMan2d::restart()
{
    releaseAllQuads();
    resetSlots();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_update);
#ifdef SKIP_ASM
extern short cCrowdMan2d_sharedPose[];

/**
 * Updates the 2D crowd manager once per frame: the crowd animation, the shared frame, the marker lifetimes, then the
 * marker spawns.
 *
 * Calls cCrowdAnim2D_update on the animation (+0x4) and copies its current frame texture id (+0x10) into the first
 * short of cCrowdMan2d_sharedPose; counts down each live marker of the 40-entry ring (+0x2230 in each 0x20-byte entry); then calls
 * cCrowdMan2d_spawnMarkers. cGame_update calls it.
 */
void cCrowdMan2d::update()
{
    mpAnim->update();
    int frameTexId = mpAnim->m_iCurrentFrameTexID;
    cCrowdMan2d_sharedPose[0] = frameTexId;
    for (int i = 0; i < 40; i++) {
        if (mMarker[i].mLife > 0) {
            mMarker[i].mLife--;
        }
    }
    spawnMarkers();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_spawnMarkers);
#ifdef SKIP_ASM
unsigned int BXrand();
extern "C" int cCrowdSys_GetCurrentCheer(void* self, int a1);


static inline float randf_229530()
{
    union { int i; float f; } u;
    u.i = (BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float rands_229530(float lo, float hi)
{
    return randf_229530() * (hi - lo) + lo;
}

/**
 * Spawns markers over the crowd quads at a rate that follows the crowd's cheer level.
 *
 * Takes the absolute value of cCrowdSys_GetCurrentCheer(gSSXAudio, 0) (crowd instance 0's cheer value); when it changes, stores it
 * as the crowd level (+0x2210) and sets the animation's target state (+0x0) to it, at least 1. Each used slot's delay
 * (+0x30) falls by 10 * level + 4; when it reaches 0, a marker goes into the ring (cCrowdMan2d_addMarker, lifetime 3) at the
 * slot's centre (+0x0) plus its two half-axes (+0x10, +0x20) each scaled by a random value in [-1, 1), and the delay
 * restarts at 300 + BXrand() % 300.
 *
 */
void cCrowdMan2d::spawnMarkers()
{
    int n = cCrowdSys_GetCurrentCheer(gSSXAudio, 0);
    n = n > -1 ? n : -n;
    if (n != mCheerLevel) {
        int animCount = n > 0 ? n : 1;
        mCheerLevel = n;
        mpAnim->m_TargetState = animCount;
    }
    int dec = mCheerLevel * 10 + 4;
    for (int i = 0; i < 128; i++) {
        if (mQuadId[i] != cCrowdMan2d::kFreeQuad) {
            mQuad[i].mDelay -= dec;
            if (mQuad[i].mDelay <= 0) {
                float dxScale = rands_229530(-1.0f, 1.0f);
                float dyScale = rands_229530(-1.0f, 1.0f);
                t4Vector spawnPos = Vec4Add(Vec4Add(mQuad[i].mCentre, Vec4Scale(mQuad[i].mHalfX, dxScale)),
                                            Vec4Scale(mQuad[i].mHalfY, dyScale));
                addMarker(&spawnPos, 3);
                mQuad[i].mDelay = BXrand() % 300 + 300;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_addMarker);
#ifdef SKIP_ASM
/**
 * Adds a marker to the 2D crowd manager's 40-entry ring: stores @p pos and @p life in the entry at the ring index
 * (mMarkerIndex), then advances the index modulo 40.
 *
 * The oldest marker is overwritten when the ring is full.
 *
 * @param pos  the marker position
 * @param life  the marker's lifetime in updates
 */
void cCrowdMan2d::addMarker(const t4Vector* pos, int life)
{
    mMarker[mMarkerIndex].mPos = *pos;
    mMarker[mMarkerIndex].mLife = life;
    mMarkerIndex++;
    mMarkerIndex %= 40;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_addQuad);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_placeQuad(void* self, int slot, int a1);

/**
 * Takes the first free quad slot among the first 64 and places it on the model of @p resourceId (cCrowdMan2d_placeQuad).
 *
 * Does nothing when those 64 are all used. Crowd2dFunc (a script command) calls it for its command 2.
 *
 * @param resourceId  the world resource id of the crowd model
 */
void cCrowdMan2d::addQuad(int resourceId)
{
    int i;
    for (i = 0; i < 0x40; i++) {
        if (((unsigned int*)(&mQuadId[0]))[i] == cCrowdMan2d::kFreeQuad) {
            cCrowdMan2d_placeQuad(this, i, resourceId);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_removeQuad);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_freeQuad(cCrowdMan2d* self, int a1);

/**
 * Releases the first quad slot among the first 64 whose resource id equals @p val (cCrowdMan2d_freeQuad).
 *
 * Crowd2dFunc (a script command) calls it for its command 3.
 *
 * @param val  the world resource id
 */
void cCrowdMan2d::removeQuad(int val)
{
    int i;
    for (i = 0; i < 0x40; i++) {
        if (((int*)this)[i + 2] == val) {
            freeQuad(i);
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_attachBoneToCrowdPose);
#ifdef SKIP_ASM
// PORT: decodes the cache's word address into a pointer ((void*)(memLoc << 2)); not 64-bit safe.
extern "C" cWorld* cObjectInterface_getWorld(void);
extern tMaterialRecord cCrowdMan2d_sharedPose_229820 __asm__("cCrowdMan2d_sharedPose");

static inline tInstanceRecord* memLocToInstance_229820(unsigned int memLoc)
{
    return (tInstanceRecord*)(memLoc << 2);
}

// The instance entry @p uid of a section's cache table: its memory location (a word address), or 0 when empty.
static inline tInstanceRecord* lookup_229820(cWorldCacheTable* table, unsigned int uid)
{
    unsigned int memLoc = table->m_pCacheTable[kBxStreamData_Instance].m_pDataTag[uid].m_bfuiMemLoc;
    if (memLoc == 0) {
        return 0;
    }
    return memLocToInstance_229820(memLoc);
}

// The loaded instance record behind a resource id: the section's cache table (low byte), then the instance entry (the
// upper 24 bits), or 0 when either is missing.
static inline tInstanceRecord* instanceOf_229820(unsigned int handle)
{
    cWorldCacheTable* table = cObjectInterface_getWorld()->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (table == 0) {
        return 0;
    }
    return lookup_229820(table, handle >> 8);
}

/**
 * Points one bone of a model's pose at the shared crowd record cCrowdMan2d_sharedPose.
 *
 * Finds the model behind @p handle in the world cache (cObjectInterface_getWorld: table by the low byte, entry by the
 * rest); when part @p partIndex exists in its skeleton (+0x80) and has a bone @p boneIndex, stores cCrowdMan2d_sharedPose in the pose (+0x94) entry
 * of that bone. @p self is not used. Crowd2dFunc (a script command) calls it for its command 0.
 *
 * @param handle  the model's resource handle
 * @param partIndex  the skeleton part index
 * @param boneIndex  the bone index within the part
 */
// Points bone b of part a of the model behind handle at the shared crowd pose.
void cCrowdMan2d::attachBoneToCrowdPose(unsigned int handle, int partIndex, int boneIndex)
{
    tInstanceRecord* model = instanceOf_229820(handle);
    if (model != 0) {
        tModelRecord* skeleton = model->m_Model;
        tMaterialRecord** dst = model->m_MaterialBlock->GetMaterialRecordList();
        tMeshHeirarchyRecord* parts = (skeleton->m_MeshHeirarchy);
        if (partIndex < skeleton->m_iNumMeshes) {
            tMeshRecord* skelPart = (parts[partIndex].m_Mesh);
            if (boneIndex < skelPart->m_iNumContexts)
                dst[*((short*)skelPart->m_pContexts[boneIndex])] = &cCrowdMan2d_sharedPose_229820;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_placeQuad);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sV3_229910 {
    float x, y, z;
    sV3_229910() {}
};

struct sV4_229910 {
    float x, y, z, w;
    sV4_229910() {}
    sV4_229910(const sV3_229910& v, const float& d) : x(v.x), y(v.y), z(v.z), w(d) {}
} __attribute__((aligned(16)));

struct sV2_229910 {
    float u, v;
    sV2_229910() {}
};

struct sHTable_229910 {
    char pad[0x1C];
    unsigned int* entries;      // 0x1C
};

struct sHMgr_229910 {
    char pad[0x8];
    sHTable_229910** tables;    // 0x8
};


struct sModel_229910 {
    char pad[0x10];
    sV4_229910 mat[4];          // 0x10
};

struct sVEntry_229910 {
    short delta;
    short index;
    void (*fn)(void*, sModel_229910*, int, sV3_229910*, sV2_229910*, sV4_229910*);
};

struct sGfx_229910 {
    char pad[0x10D8];
    sVEntry_229910* vt;         // 0x10D8
};


static inline sModel_229910* refToPtr_229910(unsigned int p)
{
    return (sModel_229910*)(p << 2);
}

static inline sModel_229910* lookup_229910(sHTable_229910* t, unsigned int idx)
{
    unsigned int p = WC_TAG_LOC(t->entries[idx]);
    if (p == 0) {
        return 0;
    }
    return refToPtr_229910(p);
}

struct tResourceID_229910 {
    struct {
        unsigned int m_uiSectionID : 8;
        unsigned int m_uiUID : 24;
    } m_bfRID;
};

static inline sModel_229910* HandleToModel_229910(tResourceID_229910 RID)
{
    sHTable_229910* t = ((sHMgr_229910*)cWorld_m_pTheWorld->m_pWorldCache)->tables[RID.m_bfRID.m_uiSectionID];
    if (t == 0) {
        return 0;
    }
    return lookup_229910(t, RID.m_bfRID.m_uiUID);
}

// PORT: PS2-only VU0 inline asm (matrix * vector).
static inline sV4_229910 MulMV_229910(const sV4_229910* m, const sV4_229910& v)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf8, %1\n"
        "lqc2      $vf4, 0x0(%2)\n"
        "lqc2      $vf5, 0x10(%2)\n"
        "lqc2      $vf6, 0x20(%2)\n"
        "lqc2      $vf7, 0x30(%2)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "m"(v), "r"(m)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = m->x * v.x + m[1].x * v.y + m[2].x * v.z + m[3].x * v.w;
    r.y = m->y * v.x + m[1].y * v.y + m[2].y * v.z + m[3].y * v.w;
    r.z = m->z * v.x + m[1].z * v.y + m[2].z * v.z + m[3].z * v.w;
    r.w = m->w * v.x + m[1].w * v.y + m[2].w * v.z + m[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sV4_229910 Sub_229910(const sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sV4_229910 Add_229910(const sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void AddTo_229910(sV4_229910& a, const sV4_229910& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline sV4_229910 Scale_229910(const sV4_229910& v, float s)
{
#if EE_INLINE_ASM
    sV4_229910 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sV4_229910 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

struct sCrowdSlot_229910 {
    sV4_229910 pos;             // 0x00
    sV4_229910 dx;              // 0x10
    sV4_229910 dy;              // 0x20
    int delay;                  // 0x30
    char pad_0x34[0xC];
};


// PORT: callers declare cCrowdMan2d_placeQuad as (void*, int, int); defined under an asm label.
extern "C" void cCrowdMan2d_placeQuad_r(cCrowdMan2d* self, int index, tResourceID_229910 RID) __asm__("cCrowdMan2d_placeQuad");

/**
 * Places quad slot @p index on the crowd model of @p RID: keeps the id and derives the slot's centre and half-axes from
 * the model's quad.
 *
 * Stores @p RID in the slot's id (+0x8). Gets the model's four corners (with texture coordinates and colours) from
 * GrMan's GetMeshQuad (slot 97) and transforms them by the model's matrix (+0x10). The centre (+0x0) is corner 0 plus
 * half of (corner 3 - corner 0), raised by 150 in z; the half-axes are 0.45 * (corner 2 - corner 0) (+0x10) and 0.45 *
 * (corner 1 - corner 0) (+0x20). The model must exist: the lookup result is not checked.
 *
 * @param index  the quad slot (0-127)
 * @param RID  the world resource id of the model
 */
// Places crowd quad index on the model behind RID: corner points from the renderer, then base/width/height.
extern "C" void cCrowdMan2d_placeQuad_r(cCrowdMan2d* self, int index, tResourceID_229910 RID)
{
    ((tResourceID_229910*)&self->mQuadId[0])[index] = RID;
    sV4_229910 pts[4];
    sV3_229910 pos[4];
    sV2_229910 uv[4];
    sV4_229910 col[4];
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    sModel_229910* model = HandleToModel_229910(RID);
    ps2GraphicsMan->GetMeshQuad((const tInstanceRecord*)model, 0, (t3Vector*)pos, (t2Vector*)uv, (tARGB*)col);
    for (int i = 0; i < 4; i++) {
        pts[i] = MulMV_229910(model->mat, sV4_229910(pos[i], 1.0f));
    }
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].pos = Add_229910(pts[0], Scale_229910(Sub_229910(pts[3], pts[0]), 0.5f));
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].dx = Scale_229910(Sub_229910(pts[2], pts[0]), 0.45f);
    ((sCrowdSlot_229910*)&self->mQuad[0])[index].dy = Scale_229910(Sub_229910(pts[1], pts[0]), 0.45f);
    sV4_229910 up;
    up.x = 0.0f;
    up.y = 0.0f;
    up.z = 150.0f;
    up.w = 0.0f;
    AddTo_229910(((sCrowdSlot_229910*)&self->mQuad[0])[index].pos, up);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_freeQuad);
#ifdef SKIP_ASM
/**
 * Frees quad slot @p slotIndex of the 2D crowd manager: sets its resource id (+0x8) to 0xFFFFFFFF.
 *
 * @param slotIndex  the slot (0-127)
 */
void cCrowdMan2d::freeQuad(int slotIndex)
{
    ((unsigned int*)this)[slotIndex + 2] = 0xFFFFFFFFU;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_renderMarkers);
#ifdef SKIP_ASM
// PORT: PS2-only inline asm; needs a C fallback off-PS2.
// From peak3project's fork (github.com/peak3project/ssx3).
struct sV2_229BA8 {
    float x, y;
    sV2_229BA8() : x(0.0f), y(0.0f) {}
    sV2_229BA8(const float& ax, const float& ay) : x(ax), y(ay) {}
};

struct sV4_229BA8 {
    float x, y, z, w;
    sV4_229BA8() {}
    sV4_229BA8(const float& ax, const float& ay, const float& az, const float& aw) : x(ax), y(ay), z(az), w(aw) {}
};


extern sDrawState sDrawState_s_defaultDrawState_229BA8 __asm__("sDrawState_s_defaultDrawState");


static inline int GetTexId_229BA8(cPS2GraphicsMan* g, int i)
{
    return g->_EffectTexMap[i + 0x33];
}

static inline void set0_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[0] = (((int)state->m_bitGroups[0]) & ~mask) | ((v << shift) & mask);
}

static inline void set1_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[1] = (((int)state->m_bitGroups[1]) & ~mask) | ((v << shift) & mask);
}

// Full-mask field set (value == mask), as main/game's draw-state code writes it.
static inline void SetBits_229BA8(int* p, int mask, int bits) { *p = (*p & ~mask) | bits; }

static inline void set2_229BA8(cPS2GraphicsMan* g, int mask, int shift, int v)
{
    sDrawState* state = g->m_pCurrentDrawState;
    state->m_bitGroups[2] = (((int)state->m_bitGroups[2]) & ~mask) | ((v << shift) & mask);
}




/**
 * Draws each live crowd marker as a 100 x 100 white sprite.
 *
 * The first live marker (count at +0x10 of each 0x20-byte ring entry, from +0x2220) pushes a draw state reset to
 * sDrawState_s_defaultDrawState, with GrMan's texture id entry 14 (+0x1054) as texture and its blend and test bits set.
 * Each live marker is drawn with GrMan's DrawSprite (slot 78) at its position, texture coordinates (0, 0)-(1, 1) and
 * colour (1, 1, 1, 1); the state is popped at the end. cGame_render calls it for CrowdMan2d.
 *
 */
void cCrowdMan2d::renderMarkers()
{
    cCrowdMan2d* self = this;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    int pushed = 0;
    sV2_229BA8 uv0;
    sV2_229BA8 uv1(1.0f, 1.0f);
    sV4_229BA8 col(1.0f, 1.0f, 1.0f, 1.0f);
    sV2_229BA8 size(100.0f, 100.0f);
    tCrowdMarker2d* markerList = ((&self->mMarker[0]));
    for (int i = 0; i < 40; i++) {
        if (markerList[i].mLife > 0) {
            if (!pushed) {
                pushed = 1;
                ps2GraphicsMan->m_pCurrentDrawState[1] = ps2GraphicsMan->m_pCurrentDrawState[0];
                ps2GraphicsMan->m_pCurrentDrawState++;
                *ps2GraphicsMan->m_pCurrentDrawState = sDrawState_s_defaultDrawState_229BA8;
                ps2GraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] = GetTexId_229BA8(ps2GraphicsMan, 14);
                set0_229BA8(ps2GraphicsMan, 0xC, 2, 3);
                SetBits_229BA8(&(*(int*)&ps2GraphicsMan->m_pCurrentDrawState->m_bitGroups[1]), 0x400000, 0x400000);
                set1_229BA8(ps2GraphicsMan, 0x1800000, 23, 0);
                set1_229BA8(ps2GraphicsMan, 0x300000, 20, 0);
                set1_229BA8(ps2GraphicsMan, 0xFF000, 12, 20);
                set1_229BA8(ps2GraphicsMan, 0x3, 0, 1);
                set2_229BA8(ps2GraphicsMan, 0x1FFFFC00, 10, 0);
                set2_229BA8(ps2GraphicsMan, 0x3E0, 5, 4);
                set1_229BA8(ps2GraphicsMan, 0x7C, 2, 7);
            }
            ps2GraphicsMan->DrawSprite(*(const t4Vector*)&(*(sV4_229BA8*)&((&self->mMarker[0]))[i].mPos), *(const t2Vector*)&size, *(const t2Vector*)&uv0, *(const t2Vector*)&uv1, *(const tARGB*)&col);
        }
    }
    if (pushed) {
        ps2GraphicsMan->m_pCurrentDrawState--;
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_writeToReplayFrame);
#ifdef SKIP_ASM
// Serialisation stream (a replay frame): write(buf, size) is its first virtual, read(buf, size) its second.
/**
 * Saves the 2D crowd manager into a replay frame: writes its 128 resource ids (0x200 bytes at +0x8) with the stream's
 * first virtual.
 *
 * cReplay_saveFrame calls it.
 *
 * @param stream  the replay stream
 */
void cCrowdMan2d::writeToReplayFrame(cBxReplayFrame* stream)
{
    stream->write((const char*)&mQuadId[0], 0x200);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", cCrowdMan2d_readFromReplayFrame);
#ifdef SKIP_ASM
extern "C" void cCrowdMan2d_releaseAllQuads(cCrowdMan2d* self);
extern "C" void cCrowdMan2d_resetSlots(cCrowdMan2d* self);
extern "C" void cCrowdMan2d_placeQuad(void* self, int slot, int a1);

// Serialisation stream (a replay frame): write(buf, size) is its first virtual, read(buf, size) its second.
struct sCrowdId_229E58 {
    unsigned int id;
    sCrowdId_229E58() : id(0xFFFFFFFF) {}
};

/**
 * Restores the 2D crowd manager from a replay frame: releases and resets every slot, reads 128 resource ids (0x200
 * bytes) with the stream's second virtual and places each used one again (cCrowdMan2d_placeQuad).
 *
 * The slot delays restart at random values (cCrowdMan2d_resetSlots). cReplay_restoreFrame calls it.
 *
 * @param stream  the replay stream
 */
void cCrowdMan2d::readFromReplayFrame(cBxReplayFrame* stream)
{
    releaseAllQuads();
    resetSlots();
    sCrowdId_229E58 ids[128];
    stream->read((char*)ids, 0x200);
    int i;
    for (i = 0; i < 128; i++) {
        if (ids[i].id != cCrowdMan2d::kFreeQuad) {
            cCrowdMan2d_placeQuad(this, i, ids[i].id);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", vu0_storeTwoMatrices);
#ifdef SKIP_ASM
/**
 * Stores two 4x4 matrices in VU0 data memory, eight quadwords from the address 0x40 put in vi1.
 *
 * The matrices go in order, @p firstMatrix then @p secondMatrix, with vsqi (which advances vi1 by one quadword).
 * FrustumIntersector::FrustumIntersector calls it with its two matrices before gathering the visible world.
 *
 * @param firstMatrix  the first 4x4 matrix (16-byte aligned)
 * @param secondMatrix  the second 4x4 matrix (16-byte aligned)
 */
// Upload two 4x4 matrices (a, b) to VU0 data memory starting at quadword 0x40 (vi1 counts quadwords).
// PORT: PS2-only VU0 inline asm (ctc2/lqc2/vsqi); other builds store the matrices in gVu0Frustum
// (include/vu0prog.h).
extern "C" void vu0_storeTwoMatrices(const t4Matrix* firstMatrix, const t4Matrix* secondMatrix)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "ctc2.ni   %0, $vi1\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x10(%1)\n"
        "lqc2      $vf3, 0x20(%1)\n"
        "lqc2      $vf4, 0x30(%1)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        "lqc2      $vf1, 0x0(%2)\n"
        "lqc2      $vf2, 0x10(%2)\n"
        "lqc2      $vf3, 0x20(%2)\n"
        "lqc2      $vf4, 0x30(%2)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        ".set reorder\n"
        :
        : "r"(0x40), "r"(firstMatrix), "r"(secondMatrix)
        : "memory");
#else
    gVu0Frustum.view = *firstMatrix;
    gVu0Frustum.guardBand = *secondMatrix;
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", func_00229F80__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: FrustumIntersector::FrustumIntersector calls it right after vu0_storeTwoMatrices.
 */
void func_00229F80(void* self)
{
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", vu0_storeVectorAndMatrix);
#ifdef SKIP_ASM
/**
 * Stores a vector and a 4x4 matrix (five quadwords) in VU0 data memory at quadword 80 + 5 * @p index.
 *
 * cOcclusionMan_updateView (movie player) calls it.
 *
 * @param index  the slot
 * @param vector  the vector (16-byte aligned)
 * @param matrix  the 4x4 matrix (16-byte aligned)
 */
// Upload a vector plus a 4x4 matrix (5 qwords) to VU0 data memory slot `index`,
// starting at qword 0x50 + index * 5.
// PORT: PS2-only VU0 inline asm (ctc2/lqc2/vsqi); other builds store the slot in gVu0Occluders
// (include/vu0prog.h).
extern "C" void vu0_storeVectorAndMatrix(int index, const t4Vector* vector, const t4Matrix* matrix)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "ctc2.ni   %0, $vi1\n"
        "lqc2      $vf1, 0x0(%1)\n"
        "lqc2      $vf2, 0x0(%2)\n"
        "lqc2      $vf3, 0x10(%2)\n"
        "lqc2      $vf4, 0x20(%2)\n"
        "lqc2      $vf5, 0x30(%2)\n"
        "vsqi.xyzw $vf1, ($vi1++)\n"
        "vsqi.xyzw $vf2, ($vi1++)\n"
        "vsqi.xyzw $vf3, ($vi1++)\n"
        "vsqi.xyzw $vf4, ($vi1++)\n"
        "vsqi.xyzw $vf5, ($vi1++)\n"
        ".set reorder\n"
        :
        : "r"(index * 5 + 80), "r"(vector), "r"(matrix)
        : "memory");
#else
    Vu0OccluderVolume& slot = gVu0Occluders[index];
    int row;
    slot.planes[0] = *vector;
    for (row = 0; row < 4; row++)
        slot.planes[1 + row] = matrix->row[row];
#endif /* EE_INLINE_ASM */
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_crossinginstance);
#ifdef SKIP_ASM
struct sVisEnt_9FC8 {
    int a;
    int f4;
};
struct sVisRec_9FC8 {
    int f0;
    int pad[5];
};
struct sVisTbl_9FC8 {
    char pad0[0x20];
    sVisEnt_9FC8 ent[0x7A];
    sVisRec_9FC8 rec[1];
};

#ifdef HOST
// The host's FrustumIntersector has larger lists (gamerender.h, round GB1): this view keeps its fields at the host's
// offsets (world, numinstancesinside .. lastinstance), which differ from the PS2's below.
struct sVisOwner_9FC8 {
    char pad0[__builtin_offsetof(FrustumIntersector, world)];
    char **tblp;
    char pad94[__builtin_offsetof(FrustumIntersector, numinstancesinside)
               - __builtin_offsetof(FrustumIntersector, world) - sizeof(char**)];
    int countA;
    void *nodesA[kFrustumMaxInstancesInside];
    int countB;
    void *nodesB[kFrustumMaxInstancesCrossing];
    void *last;
};
typedef char check_sVisOwner_9FC8_last[__builtin_offsetof(sVisOwner_9FC8, last) ==
                                       __builtin_offsetof(FrustumIntersector, lastinstance) ? 1 : -1];
#else
struct sVisOwner_9FC8 {
    char pad0[0x90];
    char **tblp;                  // 0x90
    char pad94[0x209C - 0x94];
    int countA;                   // 0x209C
    void *nodesA[0x800];          // 0x20A0
    int countB;                   // 0x40A0
    void *nodesB[0x400];          // 0x40A4
    void *last;                   // 0x50A4
};
#endif /* HOST */

static inline int visOk_9FC8(sVisOwner_9FC8 *self, char *vvnode)
{
    tInstanceRecord* vnode = (tInstanceRecord*)vvnode;
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    if ((node->m_iFlags & 3) != 3) {
        return 0;
    }
    sVisTbl_9FC8 *tbl = (sVisTbl_9FC8 *)*self->tblp;
    if (node->m_SMap.m_uiSectionID == 0xFF) {
        return 1;
    }
    if ((tbl->ent[node->m_SMap.m_uiSectionID].f4 ^ 6) == 0) {
        return tbl->rec[node->m_SMap.m_iHullID].f0 == 3;
    }
    return 0;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
extern "C" void FrustumIntersector_crossinginstance_impl(sVisOwner_9FC8 *self, void *vnode, int frustum) __asm__("FrustumIntersector_crossinginstance");
/**
 * Files the previously tested world node by its VU0 frustum result, then starts the test for @p vnode.
 *
 * Reads the last microprogram's result (cfc2 of vi1) and files the pending node (+0x50A4): result 0 or 3 appends it to
 * the list at +0x20A0 (count +0x209C, 0x800 entries), 4 to the list at +0x40A4 (count +0x40A0, 0x400 entries), 1 or 2
 * drops it. Then @p vnode becomes pending. A node is tested only when the low two bits of its flags (+0x8) are set and
 * it is resident: its section byte (+0x7D) is 0xFF, or that section's state in the world cache's view is 6 and its hull
 * page (+0x7E) is loaded (m_State 3), the cache being m_pWorldCache of the world at +0x90. Otherwise the call returns
 * at once and the pending node waits for the next call. The test loads the node's box (+0x60 min, +0x6C max, w = 1) and
 * the vector at +0x50 into vf20-vf22 and @p frustum into vi14, and starts the VU0 microprogram at 0xDB8 (vcallms).
 * FrustumIntersector_AddAllInstancesCrossing calls it for each node, then once with null to file the last one.
 *
 * @param vnode  the node to test, or null to file the pending node
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
extern "C" void FrustumIntersector_crossinginstance_impl(sVisOwner_9FC8 *self, void *vnode, int frustum)
{
    tInstanceRecord* node = (tInstanceRecord*)vnode;
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    FrustumIntersector* intersector = (FrustumIntersector*)self;
    testResult = intersector->pendingTestResult;
#endif /* !EE_INLINE_ASM */

    if (((char*)node) != 0) {
        if (!visOk_9FC8(self, ((char*)node))) {
            return;
        }
        {
            float lo[4] __attribute__((aligned(16)));
            float hi[4] __attribute__((aligned(16)));
            lo[0] = node->m_fvMin.m[0];
            lo[1] = node->m_fvMin.m[1];
            lo[2] = node->m_fvMin.m[2];
            hi[0] = node->m_fvMax.m[0];
            hi[1] = node->m_fvMax.m[1];
            hi[2] = node->m_fvMax.m[2];
            lo[3] = 1.0f;
            hi[3] = 1.0f;
#if EE_INLINE_ASM
            __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
            __asm__ __volatile__(
                "lqc2      $vf20, 0x0(%0)\n"
                "lqc2      $vf21, 0x0(%1)\n"
                "lqc2      $vf22, 0x0(%2)\n"
                "ctc2.ni   %3, $vi14\n"
                "vcallms   0xDB8\n"
                :
                : "r"(lo), "r"(hi), "r"((char*)&node->m_fvBSphere), "r"(frustum));
#else
            intersector->pendingTestResult = Vu0ClassifyObject(frustum, node->m_fvMin, node->m_fvMax,
                                                               node->m_fvBSphere);
#endif /* EE_INLINE_ASM */
        }
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (self->last != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumInstancesInside, intersector->instancesinside, self->countA))
#endif /* HOST */
            self->nodesA[self->countA++] = self->last;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (self->last != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumInstancesCrossing, intersector->instancescrossing, self->countB))
#endif /* HOST */
            self->nodesB[self->countB++] = self->last;
        }
        break;
    }
    self->last = ((char*)node);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_crossingpatch);
#ifdef SKIP_ASM
static inline int visOk_A128(FrustumIntersector *self, tPatchRecord *node)
{
    int idx = node->m_SMap.m_iHullID;
    cWorldCache *cache = self->world->m_pWorldCache;
    if (idx < 0) {
        return 0;
    }
    if ((cache->m_WorldView.mp_SectionState[node->m_SMap.m_uiSectionID].state ^ 6) == 0) {
        return cache->m_HullPages[idx].m_State == 3;
    }
    return 0;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
/**
 * Files the previously tested patch (a tPatchRecord) by its VU0 frustum result, then starts the test for @p vnode.
 *
 * Same pipeline as FrustumIntersector_crossinginstance for patches: the pending one is lastpatch; result 0 or 3
 * appends it to patchesinside (count numpatchesinside, 0x800 entries), 4 to patchescrossing (count
 * numpatchescrossing, 0x200 entries). A patch is tested only when its m_SMap hull page is not negative, the state of
 * its section in the world cache's view is 6 and the page is loaded (m_State 3). The test uses the box m_fvMin /
 * m_fvMax and m_fvBSphere. FrustumIntersector_AddAllPatchesCrossing calls it.
 *
 * @param vnode  the node to test, or null to file the pending node
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
void FrustumIntersector::crossingpatch(void *vnode, int frustum)
{
    tPatchRecord *node = (tPatchRecord *)vnode;
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    testResult = pendingTestResult;
#endif /* !EE_INLINE_ASM */

    if (node != 0) {
        if (!visOk_A128(this, node)) {
            return;
        }
        {
            float lo[4] __attribute__((aligned(16)));
            float hi[4] __attribute__((aligned(16)));
            lo[0] = node->m_fvMin.m[0];
            lo[1] = node->m_fvMin.m[1];
            lo[2] = node->m_fvMin.m[2];
            hi[0] = node->m_fvMax.m[0];
            hi[1] = node->m_fvMax.m[1];
            hi[2] = node->m_fvMax.m[2];
            lo[3] = 1.0f;
            hi[3] = 1.0f;
#if EE_INLINE_ASM
            __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
            __asm__ __volatile__(
                "lqc2      $vf20, 0x0(%0)\n"
                "lqc2      $vf21, 0x0(%1)\n"
                "lqc2      $vf22, 0x0(%2)\n"
                "ctc2.ni   %3, $vi14\n"
                "vcallms   0xDB8\n"
                :
                : "r"(lo), "r"(hi), "r"((char*)&node->m_fvBSphere), "r"(frustum));
#else
            pendingTestResult = Vu0ClassifyObject(frustum, node->m_fvMin, node->m_fvMax, node->m_fvBSphere);
#endif /* EE_INLINE_ASM */
        }
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1\n" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (lastpatch != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumPatchesInside, patchesinside, numpatchesinside))
#endif /* HOST */
            patchesinside[numpatchesinside++] = lastpatch;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (lastpatch != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumPatchesCrossing, patchescrossing, numpatchescrossing))
#endif /* HOST */
            patchescrossing[numpatchescrossing++] = lastpatch;
        }
        break;
    }
    lastpatch = node;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_crossingfogvolume);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: callers declare FrustumIntersector_crossingfogvolume with other pointer types; defined under an asm label.
extern "C" void FrustumIntersector_crossingfogvolume_impl(FrustumIntersector* self, tParticleInstanceRecord* obj,
                                                          int frustum) __asm__("FrustumIntersector_crossingfogvolume");

/**
 * Files the previously tested object by its VU0 frustum result, then starts the test for @p obj.
 *
 * Same pipeline as FrustumIntersector_crossinginstance without the residency checks: the pending object is
 * lastfogvolume, result 0 or 3 appends it to fogvolumesinside, 4 to fogvolumescrossing. The test uses the box
 * (m_fvMin / m_fvMax) and the bounding sphere (m_fvBSphere). FrustumIntersector_AddAllTypedCrossing calls it for
 * objects of type 7.
 *
 * @param obj  the object to test, or null to file the pending object
 * @param frustum  the occluder mask put in vi14 for the microprogram (0: no occluder test)
 */
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xDB8; other builds call Vu0ClassifyObject
// (include/vu0prog.h) and keep its result in pendingTestResult, as the PS2 keeps it in vi1.
// Files the previous object by the result of its test, then starts the test for this one.
void FrustumIntersector::crossingfogvolume(tParticleInstanceRecord* obj, int frustum)
{
    unsigned int testResult;
#if !EE_INLINE_ASM
    // the previous object's result, which the PS2 reads from VU0's vi1 in each branch below
    testResult = pendingTestResult;
#endif /* !EE_INLINE_ASM */
    if (obj != 0) {
        float lo[4] __attribute__((aligned(16)));
        float hi[4] __attribute__((aligned(16)));
        lo[0] = obj->m_fvMin.m[0];
        lo[1] = obj->m_fvMin.m[1];
        lo[2] = obj->m_fvMin.m[2];
        hi[0] = obj->m_fvMax.m[0];
        hi[1] = obj->m_fvMax.m[1];
        hi[2] = obj->m_fvMax.m[2];
        lo[3] = 1.0f;
        hi[3] = 1.0f;
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1
" : "=r"(testResult));
        __asm__ __volatile__(
            "lqc2      $vf20, 0x0(%0)
"
            "lqc2      $vf21, 0x0(%1)
"
            "lqc2      $vf22, 0x0(%2)
"
            "ctc2.ni   %3, $vi14
"
            "vcallms   3512
"
            :
            : "r"(lo), "r"(hi), "r"(obj->m_fvBSphere.m), "r"(frustum));
#else
        pendingTestResult = Vu0ClassifyObject(frustum, obj->m_fvMin, obj->m_fvMax, obj->m_fvBSphere);
#endif /* EE_INLINE_ASM */
    } else {
#if EE_INLINE_ASM
        __asm__ __volatile__("cfc2.i    %0, $vi1
" : "=r"(testResult));
#endif /* EE_INLINE_ASM */
    }
    switch (testResult) {
    case 0:
    case 3:
        if (lastfogvolume != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesInside, fogvolumesinside, numfogvolumesinside))
#endif /* HOST */
            fogvolumesinside[numfogvolumesinside++] = lastfogvolume;
        }
        break;
    case 1:
    case 2:
        break;
    case 4:
        if (lastfogvolume != 0) {
#ifdef HOST
            if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesCrossing, fogvolumescrossing, numfogvolumescrossing))
#endif /* HOST */
            fogvolumescrossing[numfogvolumescrossing++] = lastfogvolume;
        }
        break;
    }
    lastfogvolume = obj;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllInstancesCrossing);
#ifdef SKIP_ASM
extern "C" void FrustumIntersector_crossinginstance(void* self, void* node, int frustum);

/**
 * Frustum-tests the nodes of each listed source with FrustumIntersector_crossinginstance, then files the last pending one.
 *
 * Each of the @p count 8-byte entries holds a cell and a frustum value; the cell's instance list (nodesinside[0], at
 * +0x20) is walked through each node's next link. Ends with FrustumIntersector_crossinginstance(self, 0, 0) when a node
 * is pending (lastinstance). FrustumIntersector::FrustumIntersector calls it.
 *
 * @param list  the source entries
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllInstancesCrossing(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        nash_Node* n = list->pCell->nodesinside[0].head;
        while (n != 0) {
            FrustumIntersector_crossinginstance(this, n, ((int)list->uVisMask));
            n = n->next;
        }
    }
    if (lastinstance != 0) {
        FrustumIntersector_crossinginstance(this, 0, 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllPatchesCrossing);
#ifdef SKIP_ASM
extern "C" void FrustumIntersector_crossingpatch(void* self, void* node, int frustum);

/**
 * Frustum-tests the nodes of each listed source with FrustumIntersector_crossingpatch, then files the last pending one.
 *
 * Same as FrustumIntersector_AddAllInstancesCrossing with each cell's patch list (nodesinside[1], at +0x24) and the
 * pending node in lastpatch. FrustumIntersector::FrustumIntersector calls it.
 *
 * @param list  the source entries
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllPatchesCrossing(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        nash_Node* n = list->pCell->nodesinside[1].head;
        while (n != 0) {
            FrustumIntersector_crossingpatch(this, n, ((int)list->uVisMask));
            n = n->next;
        }
    }
    if (lastpatch != 0) {
        FrustumIntersector_crossingpatch(this, 0, 0);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllTypedCrossing);
#ifdef SKIP_ASM


extern "C" void FrustumIntersector_crossingfogvolume(void* self, cTypedSpaceNode* node, int arg);

/**
 * Sorts the objects of each listed source: kSNT_FogVol (7) is frustum-tested (FrustumIntersector_crossingfogvolume),
 * kSNT_Halo (8) goes straight into lighthalosinside (count numlighthalosinside).
 *
 * Walks the typed list (nodesinside[2]) of each of the @p n entries' cells (cell, frustum value), switching on each
 * object's type. Other types are skipped. Ends with FrustumIntersector_crossingfogvolume(self, 0, 0) when an object
 * is pending (lastfogvolume).
 * FrustumIntersector::FrustumIntersector calls it.
 *
 * @param items  the source entries
 * @param n  the number of entries
 */
void FrustumIntersector::AddAllTypedCrossing(CellClipT* items, int n)
{
    for (; n > 0; n--, items++) {
        cTypedSpaceNode* object = (cTypedSpaceNode*)items->pCell->nodesinside[2].head;
        for (; object != 0; object = ((cTypedSpaceNode*)object->next)) {
            if (object->type == kSNT_FogVol) {
                FrustumIntersector_crossingfogvolume(this, object, ((int)items->uVisMask));
            } else if (object->type == kSNT_Halo) {
#ifdef HOST
                if (FRUSTUM_LIST_ROOM(kFrustumLightHalosInside, lighthalosinside, numlighthalosinside))
#endif /* HOST */
                lighthalosinside[numlighthalosinside++] = (tHaloRecord*)object;
            }
        }
    }
    if (lastfogvolume != 0) {
        FrustumIntersector_crossingfogvolume(this, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllInstancesInside);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sVisNode_A5A0 {
    sVisNode_A5A0* next;    // 0x00
    int pad_0x4;
    unsigned int flags;     // 0x08
    char pad_0xC[0x44];
    tf4Vector sphere;       // 0x50
    char pad_0x60[0x1D];
    unsigned char slot;     // 0x7D
    short path;             // 0x7E
};

struct sVisSrc_A5A0 {
    char pad_0x0[0x20];
    sVisNode_A5A0* head;    // 0x20
};

struct sVisList_A5A0 {
    sVisSrc_A5A0* src;
    int vuFrustum;
};

struct sVisSlot_A5A0 {
    int f0;
    int type;
};

struct sVisCam_A5A0 {
    char pad_0x0[0x20];
    sVisSlot_A5A0 slots[(0x3F0 - 0x20) / 8];  // 0x20
    struct {
        int kind;
        char pad[0x14];
    } paths[1];                     // 0x3F0
};

struct sVisOwner_A5A0 {
    char pad_0x0[0x90];
    sVisCam_A5A0** cam;             // 0x90
    char pad_0x94[0x209C - 0x94];
    int count;                      // 0x209C
    sVisNode_A5A0* nodes[1];        // 0x20A0
};

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A5A0(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %2, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=&r"(r)
        : "r"(sphere), "r"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

static inline bool IsT6_A5A0(sVisCam_A5A0* c, int i)
{
    return c->slots[i].type == 6;
}

// Path-bound nodes are usable when unassigned (slot 0xFF) or when their slot is a type-6 camera slot on a kind-3 path.
static inline int visOnPath_A5A0(sVisCam_A5A0* cam, sVisNode_A5A0* n)
{
    if (n->slot == 0xFF)
        return 1;
    if (IsT6_A5A0(cam, n->slot))
        return cam->paths[n->path].kind == 3;
    return 0;
}

static inline int visUsable_A5A0(sVisOwner_A5A0* self, sVisNode_A5A0* n)
{
    if ((n->flags & 3) != 3)
        return 0;
    return visOnPath_A5A0(*self->cam, n);
}

/**
 * Collects the visible, path-usable objects of each listed octree cell into the world view's object list at +0x20A0.
 *
 * Each of the @p count 8-byte entries holds a cell (its linked object list starts at +0x20, next link at +0x0) and the
 * cell's remaining clip-plane mask. An object qualifies when both low bits of its flags (+0x8) are set and it is either
 * unassigned (slot +0x7D is 0xFF) or its slot in the camera-slot table (*(self + 0x90), entries at +0x20) has type 6
 * and the path it names (+0x7E) has kind 3. Qualifying objects are sphere-tested against the masked occluders by the
 * VU0 microprogram at 0xEF0 (skipped when the mask is 0; kSphereTestOccluded: an occluder hides the object) and, unless
 * hidden, appended to the list at +0x20A0, count +0x209C (no bounds check). FrustumIntersector::FrustumIntersector
 * calls it with the fully-inside cell list (+0x98, count +0x94).
 *
 * @param list_  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllInstancesInside(void* list_, int count)
{
    sVisOwner_A5A0* self = (sVisOwner_A5A0*)this;
    sVisList_A5A0* list = (sVisList_A5A0*)list_;
    for (; count > 0; count--, list++) {
        sVisNode_A5A0* n = list->src->head;
        while (n != 0) {

                int frustum = list->vuFrustum;
                if (visUsable_A5A0(self, n)) {
                    if (frustum == 0 || visSphereTest_A5A0(&n->sphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                        // the host's lists are larger (gamerender.h): the members, not the view's retail offsets
                        if (FRUSTUM_LIST_ROOM(kFrustumInstancesInside, instancesinside, numinstancesinside))
                            instancesinside[numinstancesinside++] = (tInstanceRecord*)n;
#else
                        self->nodes[self->count++] = n;
#endif /* HOST */
                    }
                }
                n = n->next;

        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllPatchesInside);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A698(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %2, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=&r"(r)
        : "r"(sphere), "r"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

static inline bool IsT6_A698(cWorldCache* c, int i)
{
    return c->m_WorldView.mp_SectionState[i].state == 6;
}

static inline int visOnPath_A698(cWorldCache* cache, tPatchRecord* n)
{
    if (n->m_SMap.m_iHullID < 0)
        return 0;
    if (IsT6_A698(cache, n->m_SMap.m_uiSectionID))
        return cache->m_HullPages[n->m_SMap.m_iHullID].m_State == 3;
    return 0;
}

/**
 * Collects the visible patches of each listed octree cell into patchesinside.
 *
 * Same walk as FrustumIntersector_AddAllInstancesInside over each cell's patch list (nodesinside[1]): a patch qualifies
 * when its m_SMap hull page is not negative, its section's state in the world cache's view is 6 and that page is loaded
 * (m_State 3). Its m_fvBSphere is tested on VU0 (microprogram 0xEF0, kSphereTestOccluded = hidden) unless the entry's
 * plane mask is 0; survivors go to patchesinside, count numpatchesinside (no bounds check).
 *
 * @param list_  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllPatchesInside(void* list_, int count)
{
    CellClipT* list = (CellClipT*)list_;
    for (; count > 0; count--, list++) {
        tPatchRecord* n = (tPatchRecord*)list->pCell->nodesinside[1].head;
        while (n != 0) {
            // A do/while(0) block around the body (as a macro would) reproduces the target's register choice.
            do {
                int frustum = ((int)list->uVisMask);
                if (visOnPath_A698(world->m_pWorldCache, n)) {
                    if (frustum == 0 || visSphereTest_A698(&n->m_fvBSphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                        if (FRUSTUM_LIST_ROOM(kFrustumPatchesInside, patchesinside, numpatchesinside))
#endif /* HOST */
                        patchesinside[numpatchesinside++] = n;
                    }
                }
                n = (tPatchRecord*)n->m_iIntersect.next;
            } while (0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumIntersector_AddAllTypedInside);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallms/cfc2) at 0xEF0; other builds call
// Vu0SphereHiddenByOccluders (include/vu0prog.h).
static inline int visSphereTest_A770(tf4Vector* sphere, int frustum)
{
    int r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf22, 0x0(%1)\n"
        "ctc2.ni   %0, $vi14\n"
        "vcallms   0xEF0\n"
        "cfc2.i    %0, $vi1\n"
        : "=r"(r)
        : "r"(sphere), "0"(frustum));
#else
    r = Vu0SphereHiddenByOccluders(frustum, *sphere);
#endif /* EE_INLINE_ASM */
    return r;
}

/**
 * Sorts the objects of each listed octree cell by type into two lists of the world view.
 *
 * Walks each entry's cell's typed list (nodesinside[2]), switching on each node's type. Fog volumes (kSNT_FogVol) are
 * sphere-tested on VU0 (microprogram 0xEF0, kSphereTestOccluded = hidden; skipped when the entry's plane mask is 0) and
 * appended to fogvolumesinside (count numfogvolumesinside); light halos (kSNT_Halo) go to lighthalosinside (count
 * numlighthalosinside) untested. Other types are skipped. Neither append checks for overflow.
 *
 * @param list  the cell entries (cell, plane mask)
 * @param count  the number of entries
 */
void FrustumIntersector::AddAllTypedInside(CellClipT* list, int count)
{
    for (; count > 0; count--, list++) {
        cTypedSpaceNode* n = (cTypedSpaceNode*)list->pCell->nodesinside[2].head;
        while (n != 0) {
            if (n->type == kSNT_FogVol) {
                // the typed records begin with the cTypedSpaceNode words: the casts view the node as its record
                tParticleInstanceRecord* fog = (tParticleInstanceRecord*)n;
                int frustum = ((int)list->uVisMask);
                if (frustum == 0 || visSphereTest_A770(&fog->m_fvBSphere, frustum) != kSphereTestOccluded) {
#ifdef HOST
                    if (FRUSTUM_LIST_ROOM(kFrustumFogVolumesInside, fogvolumesinside, numfogvolumesinside))
#endif /* HOST */
                    fogvolumesinside[numfogvolumesinside++] = fog;
                }
            } else if (n->type == kSNT_Halo) {
#ifdef HOST
                if (FRUSTUM_LIST_ROOM(kFrustumLightHalosInside, lighthalosinside, numlighthalosinside))
#endif /* HOST */
                lighthalosinside[numlighthalosinside++] = (tHaloRecord*)n;
            }
            n = (cTypedSpaceNode*)n->next;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", FrustumCallback_operatorCall);
#ifdef SKIP_ASM
extern char D_948[];
extern t4Vector FrustumCallback_cellBoxExtents[2];





static inline float cellScale_A830(int level)
{
    union { int i; float f; } s;
    s.i = (level + 127) << 23;
    return s.f;
}

// PORT: PS2-only VU0 microprogram call (lqc2/ctc2/vcallmsr/cfc2) at D_948; other builds call
// Vu0ClassifySphereAgainstCurtain (include/vu0prog.h).
static inline int sphereTest_A830(cOcclusionMan* inst, int* mask, t4Vector* sphere)
{
    int res = 1;
    for (int i = 0; i < inst->m_iNumActive; i++) {
        int bit = 1 << i;
        if (*mask & bit) {
            t4Vector* m = ((&inst->m_InView[i].pVis->m_fvPlaneCoeffs));
            int r;
#if EE_INLINE_ASM
            __asm__ __volatile__(
                "lqc2      $vf1, %1\n"
                "lqc2      $vf2, %2\n"
                "lqc2      $vf3, %3\n"
                "lqc2      $vf4, %4\n"
                "lqc2      $vf5, %5\n"
                "lqc2      $vf6, %6\n"
                "ctc2.ni   %7, $vi27\n"
                "vnop\n"
                "vnop\n"
                "vcallmsr  $vi27\n"
                "cfc2.i    %0, $vi1\n"
                : "=r"(r)
                : "m"(m[0]), "m"(m[1]), "m"(m[2]), "m"(m[3]), "m"(m[4]), "m"(*sphere), "r"((int)D_948 >> 3)
                : "memory");
#else
            r = Vu0ClassifySphereAgainstCurtain(*inst->m_InView[i].pVis, *sphere);
#endif /* EE_INLINE_ASM */
            if (r == 0)
                return 0;
            if (r == 2)
                res = 2;
            else
                *mask &= ~bit;
        }
    }
    return res;
}

static inline void boxResult_A830(int* r)
{
    int out, part;
    __asm__ __volatile__(
        "cfc2.i    %0, $vi1\n"
        "cfc2.ni   %1, $vi2\n"
        : "=r"(part), "=r"(out));
    if (out != 0)
        *r = 1;
    else if (part != 0)
        *r = 2;
    else
        *r = 0;
}

/**
 * Culls one octree cell against the view and, when it is visible, files it and recurses into its eight children.
 *
 * The context @p vctx holds the world view being built (+0x0), the clip-plane source (+0x4: plane count at +0x10C,
 * planes at +0x8 in 8-byte steps), the mask of planes still to test (+0x8) and an inside flag (+0xC). A cell's size is
 * 2^level (built from the float exponent). Unless the parent was fully inside, the cell box goes through the VU0
 * box-vs-frustum microprogram at 0x570 (matrices at FrustumCallback_cellBoxExtents and the view's +0x10; GMClipCodes): GM_CLIPCODE_OUTSIDE
 * returns, GM_CLIPCODE_CROSSING is partly inside, GM_CLIPCODE_INSIDE is inside. With a non-zero mask the cell's
 * bounding sphere (center at the cell middle, radius 1.2124 * size) is then tested against each masked plane by the
 * microprogram at D_948: 0 culls the cell, and planes the sphere is wholly in front of are cleared from the mask. A
 * fully-inside cell is appended (node, mask) to the list at +0x98 (count +0x94) and its children are visited with the
 * inside flag set; a partly-inside one goes to the list at +0x109C (count +0x1098) and its children are box-tested
 * again. Children are visited unless the level is kLeafLevel (11); child index bit 2 is +x, bit 1 +y, bit 0 +z. No list
 * bounds checks.
 *
 * @param vctx  the cull context (view, plane source, plane mask, inside flag)
 * @param vnode  the octree node (eight child pointers)
 * @param vcfg  the cell: level (+0x0) and integer x, y, z (+0x4..+0xC)
 */
extern "C" void FrustumCallback_operatorCall(void* vctx, void* vnode, void* vcfg)
{
    FrustumCallback* ctx = (FrustumCallback*)vctx;
    nash_Cell* node = (nash_Cell*)vnode;
    nash_CellKey* cfg = (nash_CellKey*)vcfg;
    int vec[4] __attribute__((aligned(16)));
    t4Vector sphere;
    int mask = ((int)ctx->vismask_);
    int cullResult;
    if (ctx->insidefrustum_ != 0) {
        cullResult = GM_CLIPCODE_INSIDE;
        if (mask != 0)
            { t4Vector cellSphere; float cellSize = cellScale_A830(cfg->level); cellSphere.w = cellSize * 1.2124354839324951f; cellSphere.x = ((float)cfg->x + 0.5f) * cellSize; cellSphere.y = ((float)cfg->y + 0.5f) * cellSize; cellSphere.z = ((float)cfg->z + 0.5f) * cellSize; sphere = cellSphere; }
    } else {
        vec[0] = cfg->x;
        vec[1] = cfg->y;
        vec[2] = cfg->z;
        vec[3] = (cfg->level + 127) << 23;
        // PORT: PS2-only VU0 microprogram call (box vs frustum test at 0x570); other builds call Vu0ClipBox
        // (include/vu0prog.h) on the same box.
#if EE_INLINE_ASM
        __asm__ __volatile__(
            "lqc2      $vf1, 0x0(%0)\n"
            "lqc2      $vf2, 0x0(%1)\n"
            "lqc2      $vf3, 0x10(%1)\n"
            "vitof0.xyz $vf1, $vf1\n"
            "lqc2      $vf10, 0x0(%2)\n"
            "lqc2      $vf11, 0x10(%2)\n"
            "lqc2      $vf12, 0x20(%2)\n"
            "lqc2      $vf13, 0x30(%2)\n"
            "vmulaw.xyz ACC, $vf1, $vf1w\n"
            "vmaddw.xyz $vf15, $vf2, $vf1w\n"
            "vmulaw.xyz ACC, $vf1, $vf1w\n"
            "vmaddw.xyz $vf16, $vf3, $vf1w\n"
            "vcallms   0x570\n"
            :
            : "r"(vec), "r"(FrustumCallback_cellBoxExtents), "r"((char*)&ctx->intersector->VFIntersect)
            : "memory");
#else
        // the cell's box: (corner + extent) * size in cell units, summed as the PS2's vmulaw / vmaddw pair does
        float boxSize = cellScale_A830(cfg->level);
        t4Vector boxMin, boxMax;
        boxMin.x = (float)cfg->x * boxSize + FrustumCallback_cellBoxExtents[0].x * boxSize;
        boxMin.y = (float)cfg->y * boxSize + FrustumCallback_cellBoxExtents[0].y * boxSize;
        boxMin.z = (float)cfg->z * boxSize + FrustumCallback_cellBoxExtents[0].z * boxSize;
        boxMax.x = (float)cfg->x * boxSize + FrustumCallback_cellBoxExtents[1].x * boxSize;
        boxMax.y = (float)cfg->y * boxSize + FrustumCallback_cellBoxExtents[1].y * boxSize;
        boxMax.z = (float)cfg->z * boxSize + FrustumCallback_cellBoxExtents[1].z * boxSize;
        Vu0BoxClipCodes cellClip = Vu0ClipBox(ctx->intersector->VFIntersect, boxMin, boxMax);
        if (cellClip.everyCorner != 0)
            cullResult = GM_CLIPCODE_OUTSIDE;
        else if (cellClip.anyCorner != 0)
            cullResult = GM_CLIPCODE_CROSSING;
        else
            cullResult = GM_CLIPCODE_INSIDE;
#endif /* EE_INLINE_ASM */
        if (mask != 0)
            { t4Vector cellSphere; float cellSize = cellScale_A830(cfg->level); cellSphere.w = cellSize * 1.2124354839324951f; cellSphere.x = ((float)cfg->x + 0.5f) * cellSize; cellSphere.y = ((float)cfg->y + 0.5f) * cellSize; cellSphere.z = ((float)cfg->z + 0.5f) * cellSize; sphere = cellSphere; }
#if EE_INLINE_ASM
        boxResult_A830(&cullResult); // VU0 ran the box test while the EE built the sphere
#endif /* EE_INLINE_ASM */
    }
    bool out_ = cullResult == GM_CLIPCODE_OUTSIDE;
    if (out_)
        return;
    if (mask != 0 && sphereTest_A830(ctx->occlusionman, &mask, &sphere) == 0)
        return;
    if (cullResult == GM_CLIPCODE_INSIDE) {
#ifdef HOST
        FrustumIntersector* fi = ctx->intersector;
        if (!FRUSTUM_LIST_ROOM(kFrustumCellsInside, fi->cellsinside, fi->numcellsinside))
            return; // the bound (gamerender.h): this cell and its children are not filed
#endif /* HOST */
        ctx->intersector->cellsinside[ctx->intersector->numcellsinside].pCell = node;
        ctx->intersector->cellsinside[ctx->intersector->numcellsinside].uVisMask = mask;
        ctx->intersector->numcellsinside++;
        FrustumCallback childCtx;
        childCtx.insidefrustum_ = 1;
        childCtx.intersector = ctx->intersector;
        childCtx.occlusionman = ctx->occlusionman;
        childCtx.vismask_ = mask;
        if (cfg->level != nash_CellKey::kLeafLevel) {
            nash_CellKey n;
            n.level = cfg->level - 1;
            n.x = cfg->x * 2;
            n.y = cfg->y * 2;
            n.z = cfg->z * 2;
            if (node->children[0][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][0], &n);
            n.x++;
            if (node->children[1][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][0], &n);
            n.y++;
            if (node->children[1][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][0], &n);
            n.x--;
            if (node->children[0][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][0], &n);
            n.z++;
            if (node->children[0][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][1], &n);
            n.x++;
            if (node->children[1][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][1], &n);
            n.y--;
            if (node->children[1][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][1], &n);
            n.x--;
            if (node->children[0][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][1], &n);
        }
    } else if (cullResult == GM_CLIPCODE_CROSSING) {
#ifdef HOST
        FrustumIntersector* fi = ctx->intersector;
        if (!FRUSTUM_LIST_ROOM(kFrustumCellsCrossing, fi->cellscrossing, fi->numcellscrossing))
            return; // the bound (gamerender.h): this cell and its children are not filed
#endif /* HOST */
        ctx->intersector->cellscrossing[ctx->intersector->numcellscrossing].pCell = node;
        ctx->intersector->cellscrossing[ctx->intersector->numcellscrossing].uVisMask = mask;
        ctx->intersector->numcellscrossing++;
        FrustumCallback childCtx;
        childCtx.insidefrustum_ = 0;
        childCtx.intersector = ctx->intersector;
        childCtx.occlusionman = ctx->occlusionman;
        childCtx.vismask_ = mask;
        if (cfg->level != nash_CellKey::kLeafLevel) {
            nash_CellKey n;
            n.level = cfg->level - 1;
            n.x = cfg->x * 2;
            n.y = cfg->y * 2;
            n.z = cfg->z * 2;
            if (node->children[0][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][0], &n);
            n.x++;
            if (node->children[1][0][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][0], &n);
            n.y++;
            if (node->children[1][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][0], &n);
            n.x--;
            if (node->children[0][1][0]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][0], &n);
            n.z++;
            if (node->children[0][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][1][1], &n);
            n.x++;
            if (node->children[1][1][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][1][1], &n);
            n.y--;
            if (node->children[1][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[1][0][1], &n);
            n.x--;
            if (node->children[0][0][1]) FrustumCallback_operatorCall(&childCtx, node->children[0][0][1], &n);
        }
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld);
#ifdef SKIP_ASM
extern "C" void cOcclusionMan_updateView(void* a, void* b);
extern "C" void vu0_storeTwoMatrices(const t4Matrix* a, const t4Matrix* b);
void func_00229F80(void* p);
extern "C" void FrustumCallback_operatorCall(void* ctx, void* data, void* cfg);
extern "C" void FrustumIntersector_AddAllPatchesInside(FrustumIntersector* self, void* list, int n);
extern "C" void FrustumIntersector_AddAllInstancesInside(FrustumIntersector* self, void* list, int n);



static inline void Load_22ADD8(FrustumCallback* callback, nash_Cell* root, nash_Octant* octant)
{
    if (root) {
        FrustumCallback_operatorCall(callback, root, octant);
    }
}

extern "C" FrustumIntersector* __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld(
        FrustumIntersector* self, cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox,
        cWorld* world);

/**
 * Builds a camera view's visible world: culls the octree and fills the view's object lists.
 *
 * Stores @p occlusionMan, @p cameraBox and @p world and zeroes every list count (numcellsinside ..
 * numlighthaloscrossing) and pending object (lastinstance, lastpatch, lastfogvolume). Copies the matrix returned by
 * the graphics manager's GetNetMatrix (vtable slot 43) to VFIntersect and GrMan's mGuardBandMatrix to GFIntersect,
 * calls cOcclusionMan_updateView(@p occlusionMan, @p cameraBox), loads both matrices into VU0 with vu0_storeTwoMatrices and
 * calls func_00229F80 (empty). Then runs FrustumCallback_operatorCall on the root cell of each of the Nash's eight
 * octants that has one, with the occlusion man's m_uiVisMask as the plane mask, and sorts the culled cells' objects:
 * FrustumIntersector_AddAllPatchesInside, FrustumIntersector_AddAllInstancesInside and
 * FrustumIntersector_AddAllTypedInside over cellsinside, FrustumIntersector_AddAllPatchesCrossing,
 * FrustumIntersector_AddAllInstancesCrossing and FrustumIntersector_AddAllTypedCrossing over cellscrossing.
 * cGame_render calls it once per view with a stack-allocated view.
 *
 * @param nash  the world's Nash grid (its eight octants, walked in flat order)
 * @param occlusionMan  the occlusion manager: holds the clip planes and the initial plane mask (m_uiVisMask)
 * @param cameraBox  the view's bounding box (passed to cOcclusionMan_updateView)
 * @param world  the world (read by FrustumIntersector_AddAllInstancesInside and FrustumIntersector_AddAllPatchesInside)
 */
FrustumIntersector::FrustumIntersector(cBXNash* nash, cOcclusionMan* occlusionMan, const tBoundBox* cameraBox,
                                       cWorld* world)
{
    occlusionman = occlusionMan;
    camerabox = cameraBox;
    this->world = world;
    numcellsinside = 0;
    numcellscrossing = 0;
    numinstancesinside = 0;
    numinstancescrossing = 0;
    numpatchesinside = 0;
    numpatchescrossing = 0;
    numfogvolumesinside = 0;
    numfogvolumescrossing = 0;
    numlighthalosinside = 0;
    numlighthaloscrossing = 0;
    lastinstance = 0;
    lastpatch = 0;
    lastfogvolume = 0;
#if !EE_INLINE_ASM
    pendingTestResult = 0; // nothing pending: last* are null (the PS2's vi1 holds whatever the last program left)
#endif /* !EE_INLINE_ASM */
    {
        cPS2GraphicsMan* ps2GraphicsMan = GrMan;
        t4Matrix gfxMatrix = ps2GraphicsMan->GetNetMatrix();
        Mat4CopyVolatile(&VFIntersect, &gfxMatrix);
    }
#ifdef HOST
    {
        // The PS2 renderer's guard-band matrix is its own member (cPS2GraphicsMan::mGuardBandMatrix, no cGraphicsMan
        // slot). A host renderer clips in hardware and has no guard band: the frustum (the net matrix) stands in, so
        // the cells VU0 finds "crossing" are those crossing the view itself.
        t4Matrix guardBand = GrMan->GetNetMatrix();
        PC_HOOK(track_guard_band, &guardBand.row[0].x); // PC: an imported track's PS2 band (pc/tracks/frustum.cpp)
        Mat4CopyVolatile(&GFIntersect, &guardBand);
    }
#else
    Mat4CopyVolatile(&GFIntersect, ((&GrMan->mGuardBandMatrix)));
#endif /* HOST */
    cOcclusionMan_updateView(occlusionman, (void*)camerabox);
    vu0_storeTwoMatrices(&VFIntersect, &GFIntersect);
    func_00229F80((void*)camerabox);
    if (PC_HOOK_HANDLED(frustum_walk, this)) // PC: a re-simulated frame's dropped render (pc/net/rollback.cpp)
        return;
    FrustumCallback callback;
    cOcclusionMan* om = occlusionman;
    unsigned int visMask = om->m_uiVisMask;
    callback.intersector = this;
    callback.occlusionman = om;
    callback.vismask_ = visMask;
    callback.insidefrustum_ = 0;
    Load_22ADD8(&callback, nash->octant[0][0][0].rootcell, &nash->octant[0][0][0]);
    Load_22ADD8(&callback, nash->octant[0][0][1].rootcell, &nash->octant[0][0][1]);
    Load_22ADD8(&callback, nash->octant[0][1][0].rootcell, &nash->octant[0][1][0]);
    Load_22ADD8(&callback, nash->octant[0][1][1].rootcell, &nash->octant[0][1][1]);
    Load_22ADD8(&callback, nash->octant[1][0][0].rootcell, &nash->octant[1][0][0]);
    Load_22ADD8(&callback, nash->octant[1][0][1].rootcell, &nash->octant[1][0][1]);
    Load_22ADD8(&callback, nash->octant[1][1][0].rootcell, &nash->octant[1][1][0]);
    Load_22ADD8(&callback, nash->octant[1][1][1].rootcell, &nash->octant[1][1][1]);
    AddAllPatchesInside(cellsinside, numcellsinside);
    AddAllInstancesInside(cellsinside, numcellsinside);
    AddAllTypedInside(cellsinside, numcellsinside);
    AddAllPatchesCrossing(cellscrossing, numcellscrossing);
    AddAllInstancesCrossing(cellscrossing, numcellscrossing);
    AddAllTypedCrossing(cellscrossing, numcellscrossing);
#ifdef HOST
    GfxFrustumListsDone(this); // the lists' peaks under the test switch SSX3_FRUSTUM_STATS (gamerender.h)
#endif /* HOST */
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", cGame_render);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cGameViewMan_updateStreamFocus(void* views);
extern "C" int cGameViewMan_isStreamReady(void* views);
extern "C" void cGame_renderVideo(void* self);
extern "C" void cGarbageMan_Update();
extern "C" void t4mat_invert(void* m);
extern "C" void cGame_renderBuckets(void* self);
extern "C" void cCrowdMan2d_renderMarkers(cCrowdMan2d* p);
extern "C" void cCrowdMan3d_render(void* p);
extern "C" void cMultiParticleMan_render(void* p);
extern "C" void cGame_renderModels(void* self, void* world);
extern "C" void cGame_renderFogVolumes(void* self, void* world);
extern "C" void cGame_renderLightHalos(void* self, void* world, int view);
extern "C" void cGame_renderPatches(void* self, void* world);
extern "C" int cMenuSys_isActive(void* menu);
extern "C" void cMenuSys_render(void* menu);
extern "C" void cUIEngine_render2D(void* p);
void cWScriptMan_render(void* p) __asm__("cWScriptMan_render__FPv");
extern "C" void cBXLoadIndicator_Render(void* p);
extern "C" void cSSXAudio_Update(void* snd, float dt, int a2);
extern "C" void cWorldTriggerManager_Update(void* p);

struct sBox_22B008 {
    t4Vector min;
    t4Vector max;
};

extern sDrawState sDrawState_s_defaultDrawState_22B008 __asm__("sDrawState_s_defaultDrawState");
extern t4Matrix t4mat_Identity_22B008 __asm__("t4mat_Identity");

// A game camera (cCamera) by cSimpleCamera's retail offsets: View, Near, Far and CamMat. The host's cSimpleCamera has
// its vptr at 0 (g++ 2.95 put it at 0x90), which moves these members up: hostVptr stands for it there.
struct sCam_22B008 {
#if !RETAIL_VTABLES
    void* hostVptr;
#endif /* RETAIL_VTABLES */
    float fov;              // 0x0
    float nearClip;         // 0x4
    float farClip;          // 0x8
    char pad_0xC[0x40 - 0xC];
    t4Matrix mat;        // 0x40
};
#if !RETAIL_VTABLES
typedef char check_sCam_22B008_fov[DECOMP_OFFSETOF(sCam_22B008, fov) == DECOMP_OFFSETOF(cSimpleCamera, View) ? 1 : -1];
typedef char check_sCam_22B008_far[DECOMP_OFFSETOF(sCam_22B008, farClip) == DECOMP_OFFSETOF(cSimpleCamera, Far) ? 1
                                                                                                                 : -1];
typedef char check_sCam_22B008_mat[DECOMP_OFFSETOF(sCam_22B008, mat) == DECOMP_OFFSETOF(cSimpleCamera, CamMat) ? 1
                                                                                                                : -1];
#endif /* RETAIL_VTABLES */

struct sViewMan_22B008 {
    unsigned int count;         // 0x0
    sCam_22B008* cams[3];       // 0x4
    unsigned int views;         // 0x10
    unsigned int cur;           // 0x14
    tRect rects[2];             // 0x18
};


struct sVEView_22B008 {
    short delta;
    short index;
    void (*fn)(void*, float, float, float, float, int);
};

struct sWorld_22B008 {
#ifdef HOST
    char data[sizeof(FrustumIntersector)]; // the host's is larger (gamerender.h, round GB1)
#else
    char data[0x81D0];
#endif /* HOST */
} __attribute__((aligned(16)));


// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector operator+(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector operator-(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector operator*(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// Grows the box to contain c.
static inline void Grow_22B008(sBox_22B008& b, const t4Vector& c)
{
    if (c.x < b.min.x)
        b.min.x = c.x;
    if (c.y < b.min.y)
        b.min.y = c.y;
    if (c.z < b.min.z)
        b.min.z = c.z;
    if (c.x > b.max.x)
        b.max.x = c.x;
    if (c.y > b.max.y)
        b.max.y = c.y;
    if (c.z > b.max.z)
        b.max.z = c.z;
}

static inline bool IsReady_22B008(cGame* self)
{
    cGameViewMan_updateStreamFocus(((sViewMan_22B008*)self->ViewMan));
    if (self->IsStreamPaused != 0) {
        return false;
    }
    if (cGameViewMan_isStreamReady(((sViewMan_22B008*)self->ViewMan)) == 0) {
        self->IsStreamPaused = 1;
        self->m_bFlushStreamer = 1;
        return false;
    }
    return true;
}

/**
 * Draws one game frame: every camera view of the world, then the 2D overlays, UI and audio tick.
 *
 * Returns false when GrMan's slot 17 returns 0; returns true early while StreamPause (StreamFocusRender) holds the
 * frame, while the fade screen is fully faded (drawFade) or while a script plays (cGame_renderVideo draws the cut
 * scene).
 * Picks the frame's specular texture ids (mSpecTexID / mPatchSpecTexID) from the effect texture map, then for each
 * ViewMan view: sets the view, viewport (slot 24), camera matrix (slot 34) and projection (slot 25), draws the
 * SkyBox (cSkyBox::render) with a near plane of 1.0, then the real near / far planes and render states; builds the
 * world-space box of the view frustum's eight corners (each corner sum, camera position included, is scaled by the
 * near or far distance), gathers the visible world (FrustumIntersector::FrustumIntersector with BXNash, OcclusionMan
 * and World), and draws cGame_renderBuckets, CrowdMan2d, CrowdMan3d, MultiParticleMan, the AI (riders, slot 4),
 * models, fog volumes, light halos and patches. Then a 640x480 2D pass: DebugFont at 0.8 scale, MenuSys when active,
 * the UI engine and WScriptMan (unless cRenderToggles_m_DisableHUD), the script engine, LoadIndicator, GrMan slot 20,
 * the audio update for mUpdateTick / 60 seconds and the world triggers; clears mUpdateTick.
 *
 * @return false when GrMan's slot 17 returns 0, otherwise true
 */
bool cGame::render()
{
    if (GrMan->IsRenderReady() == 0) {
        return false;
    }
    GrMan->RenderFullScreenEffects(-1);
    {
        // cStreamPause::StreamFocusRender written out: g++ keeps the slot's address across the argument's calls,
        // retail keeps the address of its function word.
#if RETAIL_VTABLES
        sVEntry<bool(void*, bool)>* vt = (sVEntry<bool(void*, bool)>*)VPTR_OF(cStreamPause, StreamPause);
        char* thisp = (char*)StreamPause + vt[2].delta;
        bool (**pfn)(void*, bool) = &vt[2].fn;
        if (!(*pfn)(thisp, IsReady_22B008(this))) {
            return true;
        }
#else
        if (!StreamPause->StreamFocusRender(IsReady_22B008(this))) {
            return true;
        }
#endif /* RETAIL_VTABLES */
    }
    if (drawFade()) {
        return true;
    }
    if (ScriptEngine->mIsPlaying != 0) {
        cGame_renderVideo(this);
        return true;
    }
    PC_HOOK(game_render_views, this); // PC: the online wait's camera behind the local rider (pc/net/prerace.cpp)
    cGarbageMan_Update();
    cPS2GraphicsMan* ps2GraphicsMan = GrMan;
    ps2GraphicsMan->mSpecTexID = ps2GraphicsMan->_EffectTexMap[ps2GraphicsMan->m_SpecularTextureId[6]];
    ps2GraphicsMan->mPatchSpecTexID = ps2GraphicsMan->_EffectTexMap[ps2GraphicsMan->m_PatchSpecularTextureId[6]];
    LensFxMan->mNumViews = ((sViewMan_22B008*)ViewMan)->views;
    ps2GraphicsMan->cGraphicsMan::mNumViews = ((sViewMan_22B008*)ViewMan)->views;
    sWorld_22B008* world = 0;
    for (unsigned int i = 0; i < ((sViewMan_22B008*)ViewMan)->views; i++) {
        GrMan->mViewIndex = i;
        GrMan->ClearProjTextures();
        ((sViewMan_22B008*)ViewMan)->cur = i;
        sCam_22B008* cam = ((sViewMan_22B008*)ViewMan)->cams[((sViewMan_22B008*)ViewMan)->cur];
        GrMan->SetViewportWindow1(((sViewMan_22B008*)ViewMan)->rects[i], 1);
        GrMan->SetView1(cam->mat);
        GrMan->SetViewportPerspective(cam->fov, 1.0f, cam->farClip);
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | 0x800000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFCFFFFF) | 0x300000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0xD000;
        PC_HOOK(sky_view, this, i); // PC: a multi-rider world: the shown rider's sky (pc/net/freeride.cpp)
        PC_HOOK(view_sections, this, i); // PC: a multi-rider world: its rider's sections drawn (pc/net/freeride.cpp)
        SkyBox->render();
        GrMan->SetViewportPerspective(cam->fov, cam->nearClip, cam->farClip);
        GrMan->RenderFullScreenEffects(i);
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        short* texSlot = &GrMan->m_pCurrentDrawState->m_textureState.m_texid[1];
        *texSlot = GrMan->getEffectTexMap(GrMan->m_SpecularTextureId[6]);
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0xF80) | 0x380;
        GrMan->m_pCurrentDrawState->m_bitGroups[0] |= 0x30;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF) | 0x800000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] =
            (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFCFFFFF) | 0x300000;
        GrMan->m_pCurrentDrawState->m_bitGroups[1] = (GrMan->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0xD000;
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        sBox_22B008 box;
        t4Matrix view = GrMan->GetNetMatrix();
        float nearClip = cam->nearClip;
        float farClip = cam->farClip;
        t4Matrix inv;
        Mat4CopySetReorderVolatile(&inv, &view);
        t4mat_invert(&inv);
        t4Matrix invView = inv;
        sBox_22B008& bounds = box;
        const t4Vector& right = invView.row[0];
        const t4Vector& up = invView.row[1];
        const t4Vector& front = invView.row[2];
        const t4Vector& pos = invView.row[3];
        t4Vector corner;
        corner = (pos - front + right + up) * nearClip;
        corner.w = 1.0f;
        bounds.min = corner;
        bounds.max = corner;
        corner = (pos - front + right - up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos - front - right + up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos - front - right - up) * nearClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front - right - up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front - right + up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front + right - up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        corner = (pos + front + right + up) * farClip;
        corner.w = 1.0f;
        Grow_22B008(bounds, corner);
        sWorld_22B008 worldData;
        world = &worldData;
        // sBox_22B008 has tBoundBox's layout (MinPoint, MaxPoint)
        __18FrustumIntersectorP7cBXNashP13cOcclusionManPC9tBoundBoxP6cWorld(
                (FrustumIntersector*)world, BXNash, OcclusionMan, (const tBoundBox*)&box, World);
        cGame_renderBuckets(this);
        CrowdMan2d->renderMarkers();
        cCrowdMan3d_render(((void*)CrowdMan3d));
        cMultiParticleMan_render(((void*)MultiParticleMan));
        PC_HOOK(track_particles_render, this); // PC: an imported track's Tricky emitters (pc/tracks/particles.cpp)
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x80;
        AI->render();
        cGame_renderModels(this, world);
        PC_HOOK(track_models_render, this, i);  // PC: SSX (2000)'s crowd stands (pc/tracks/ogcrowds.cpp)
        cGame_renderFogVolumes(this, world);
        cGame_renderLightHalos(this, world, i);
        PC_HOOK(track_lens_render, this, i);    // PC: an imported track's Tricky light lens effect (pc/tracks/lens.cpp)
        GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x40;
        cGame_renderPatches(this, world);
        PC_HOOK(view_sections_end, this, i); // PC: the sections view_sections hid, back (pc/net/freeride.cpp)
    }
    {
#if RETAIL_VTABLES
        sVEView_22B008* vt = (sVEView_22B008*)VPTR_OF(cGraphicsMan, GrMan);
        char* thisp = (char*)GrMan + vt[23].delta;
        void (**pfn)(void*, float, float, float, float, int) = &vt[23].fn;
        (*pfn)(thisp, 0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
#else
        GrMan->SetViewportWindow(0.0f, 0.0f, (float)GrMan->GetScreenWidth(), (float)GrMan->GetScreenHeight(), 1);
#endif /* RETAIL_VTABLES */
    }
    GrMan->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f, 0, 0);
    GrMan->SetView1(t4mat_Identity_22B008);
    GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x300;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x14;
    cFont* hud = DebugFont;
    hud->Scale.x = hud->BaseScale.x * 0.8f;
    hud->Scale.y = hud->BaseScale.y * 0.8f;
    DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
    DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    if (cMenuSys_isActive(((void*)MenuSys)) != 0) {
        cMenuSys_render(((void*)MenuSys));
        DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
        DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    }
    *GrMan->m_pCurrentDrawState = sDrawState_s_defaultDrawState_22B008;
    GrMan->m_pCurrentDrawState->m_bitGroups[2] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[2] & ~0x3E0) | 0x300;
    GrMan->m_pCurrentDrawState->m_bitGroups[1] = ((int)GrMan->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C) | 0x14;
    DebugFont->ShadowOffset = t2Vector(2.0f, 2.0f);
    DebugFont->Color = tARGB(1.0f, 0.8f, 0.8f, 0.0f);
    if (cRenderToggles_m_DisableHUD == 0) {
        DebugFont->ShadowOffset = t2Vector(0.0f, 0.0f);
        cUIEngine_render2D(((void*)UI));
        cWScriptMan_render(((void*)WScriptMan));
    }
    ScriptEngine->Render();
    cBXLoadIndicator_Render(((void*)LoadIndicator));
    PC_HOOK(game_render_top, this); // PC: the online pre-race's fades and its waiting text (pc/net/prerace.cpp)
    PC_HOOK(track_clear_colour, this); // PC: an imported track's sky clear colour (pc/tracks/sky.cpp)
    GrMan->DrawFrame();
    cSSXAudio_Update(gSSXAudio, (float)mUpdateTick * (1.0f / 60.0f), 1);
    cWorldTriggerManager_Update(gWorldTriggerManager);
    mUpdateTick = 0;
    return true;
}
#endif

