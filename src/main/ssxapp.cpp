#include "common.h"
#include "be/beintoption.h"
#include "util/consoleconfig.h"
#include "main/game.h"
#include "ai/ai.h"
#include "vtable.h"
#include "input/inputparse.h"
#include "input/inputmap.h"
#include "input/input.h"
#include "ui/uifontinterface.h"
#include "main/crowdman2d.h"
#include "sound/icepick/worldtriggermanager.h"
#include "sound/ssxaudio.h"
#include "render/ps2graphicsman.h"
#include "online/commsystem.h"
#include "scripter/ssxscriptengine.h"
#include "bx/bxstring.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "input/padcache.h"
#include "main/loadindicator.h"
#include "util/locale.h"
#include "visualfx/lensfx.h"
#include "fe/feasyncmanager.h"
#include "animation/animdatabase.h"
#include "animation/gameanimmap.h"
#include "main/streampause.h"
#include "main/loadscreens.h"
#include "object/skybox.h"
#include "fe/fereal.h"
#include "fe/debugfe.h"
#include "placementnew.h"
#include "pc_hook.h"
#include "animation/rideranimbase.h"
#include "be/be.h"
#include "input/inputpad.h"
#include "main/gamemode.h"
#include "movie/mcoverlaymanager.h"
#include "online/usbkeyboard.h"
#include "render/garbageman.h"
#include "render/lightman.h"
#include "ui/uiengine.h"
#include "wscript/wscriptman.h"
#include "be/beintnewrace.h"
#include "bx/appman.h"
#include "bx/bx.h"
#include "bx/bxutil.h"
#include "bx/memblockman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/threads.h"
#include "fe/fepopupconfirm.h"
#include "libc.h"
#include "online/dnasman.h"
#include "render/bezierman.h"
#include "seg/dirtynet.h"
#include "sound/audiointerface.h"
#include "ui/uivector.h"
#include "visualfx/visualeffectsman.h"

//100%
INCLUDE_ASM("main/ssxapp", cSSXApp_cSSXApp);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* dst, int c, int n);
extern char* cBXString_EmptyString;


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
INCLUDE_ASM("main/ssxapp", init__7cSSXAppiPPc);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.


// cLoadIndicator with its inline constructor: phase, alpha and locale 0, then an opaque white colour.
struct cLoadIndicatorNew : cLoadIndicator {
    cLoadIndicatorNew() { phase = 0; alpha = 0; locale = 0; colour = tARGB(1.0f, 1.0f, 1.0f, 1.0f); }
};

extern char str_load[];
extern "C" void parseCommandLine__7cSSXAppiPPc(cSSXApp* self, int argc, char** argv);
extern "C" void* SHAPE_locate(const char* name, void* list);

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
    cPadCache* volatile pm = (cPadCache*)cMemMan_alloc(12028, "PadCache", 0, 0);
    pm->init();
    PadCache = (cPadCache*)pm;
    cPS2GraphicsMan* graphicsMan = (cPS2GraphicsMan*)cGraphicsMan_construct();
    GrMan = graphicsMan;
    graphicsMan->Init();
    cLightMan::construct();
    cBezierMan_construct();
    G2D = (c2DRender*)cMemMan_alloc(1, "2DRender", 0, 0);
    int i;
    for (i = 0; i < 2; i++) {
        int* inputPad = (int*)cMemMan_alloc(676, "InputPad", 0, 0);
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
    SSXApp->LoadIconTextureID = vt3[46].fn(gfxThis, loadShape, "loadicon", 0, 1, -1);
#else
    const SHAPE* loadShape = static_cast<const SHAPE*>(SHAPE_locate(loadicon, str_load));
    SSXApp->LoadIconTextureID = gfxMan->AddTexture(loadShape, "loadicon", 0, 1, -1);
#endif /* RETAIL_VTABLES */
    GrMan->UploadTextures();
    LoadIndicator = new ("LoadIndicator", 0, 0) cLoadIndicatorNew;
    setNextModule(new ("PreStartScreen", 0x100, 0) cPreStartScreen);
    GameModeMan = cGameModeMan::getGM();
    cFEAsyncManager* feAsyncManager = new ("FEAsyncManager", 0, 0) cFEAsyncManager;
    mFEAsyncManager = feAsyncManager;
    feAsyncManager->Init();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", loadInputMap__7cSSXAppPCc);
#ifdef SKIP_ASM
// The member cInputMap::loadMapFile takes the length as a void* (its parser's constructor, __15cInputMapParserPCci,
// takes two pointers); this caller passes the int size.
extern "C" void loadMapFile__9cInputMapPCci(cInputMap* self, void* data, int size);


/**
 * Loads an input map file and compiles it into a new cInputMap.
 *
 * Reads the file (cInputPreProcessor::loadFileSize()), creates a 0x18-byte "InputMap" for 205 actions, parses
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
    void* data = buf.loadFileSize(path, &size);
    cInputMap* map = new ("InputMap", 0, 0) cInputMap;
    map->init(205);
    loadMapFile__9cInputMapPCci(map, data, size);
    if (data != 0) {
        cMemMan_free(data);
    }
    map->compileMap(0, "CruiseTurn");
    map->compileMap(1, "CruiseCrouch");
    map->compileMap(2, "CruiseBrake");
    map->compileMap(3, "BoardPress");
    map->compileMap(4, "BoardPivot");
    map->compileMap(5, "AttackLeft");
    map->compileMap(6, "AttackRight");
    map->compileMap(7, "PrewindTurn");
    map->compileMap(8, "PrewindSpin");
    map->compileMap(9, "PrewindFlip");
    map->compileMap(10, "AirAdjRotFB");
    map->compileMap(11, "AirAdjRotLR");
    map->compileMap(12, "LateSpin");
    map->compileMap(13, "RailSpin");
    map->compileMap(14, "Spin");
    map->compileMap(15, "Flip");
    map->compileMap(16, "WipeoutRecover");
    map->compileMap(17, "JumpPressed");
    map->compileMap(18, "JumpHeld");
    map->compileMap(19, "BoostPressed");
    map->compileMap(20, "BoostHeld");
    map->compileMap(21, "Tweak");
    map->compileMap(22, "OllieHeld");
    map->compileMap(23, "RailBalance");
    map->compileMap(24, "HandplantBalance");
    map->compileMap(25, "Handplant");
    map->compileMap(26, "GateAnticipate");
    map->compileMap(27, "UberGrind1");
    map->compileMap(28, "UberGrind2");
    map->compileMap(29, "UberGrind3");
    map->compileMap(30, "UberGrind4");
    map->compileMap(31, "Trick1");
    map->compileMap(32, "Trick2");
    map->compileMap(33, "Trick3");
    map->compileMap(34, "Trick4");
    map->compileMap(35, "Trick5");
    map->compileMap(36, "Trick6");
    map->compileMap(37, "Trick7");
    map->compileMap(38, "Trick8");
    map->compileMap(39, "Trick9");
    map->compileMap(40, "Trick10");
    map->compileMap(41, "Trick11");
    map->compileMap(42, "Trick12");
    map->compileMap(43, "Trick13");
    map->compileMap(44, "Trick14");
    map->compileMap(45, "Trick15");
    map->compileMap(46, "ResetPath");
    map->compileMap(47, "CameraActivate");
    map->compileMap(48, "CameraTurn");
    map->compileMap(49, "CameraPitch");
    map->compileMap(50, "CameraMove");
    map->compileMap(51, "CameraStrafe");
    map->compileMap(52, "CameraBoost");
    map->compileMap(53, "CameraInGameTurn");
    map->compileMap(54, "CameraInGamePitch");
    map->compileMap(55, "CameraInGameZoom");
    map->compileMap(56, "CameraInGameNext");
    map->compileMap(57, "CameraNextStatCam");
    map->compileMap(58, "CameraPrevStatCam");
    map->compileMap(59, "CameraGoToStatCam");
    map->compileMap(60, "MenuButton");
    map->compileMap(61, "MenuKey");
    map->compileMap(62, "MenuLeft");
    map->compileMap(63, "MenuRight");
    map->compileMap(64, "MenuUp");
    map->compileMap(65, "MenuDown");
    map->compileMap(66, "MenuLeftShift");
    map->compileMap(67, "MenuRightShift");
    map->compileMap(68, "EditorHelp");
    map->compileMap(69, "EditorCursorSnap");
    map->compileMap(70, "EditorRotateLeft");
    map->compileMap(71, "EditorRotateRight");
    map->compileMap(72, "EditorRotateUp");
    map->compileMap(73, "EditorRotateDown");
    map->compileMap(74, "EditorRotateHold");
    map->compileMap(75, "EditorZoomIn");
    map->compileMap(76, "EditorZoomOut");
    map->compileMap(77, "EditorModeOrient");
    map->compileMap(78, "EditorModeSlow");
    map->compileMap(79, "EditorModeFast");
    map->compileMap(80, "EditorModeFaster");
    map->compileMap(81, "EditorModeLeft");
    map->compileMap(82, "EditorModeRight");
    map->compileMap(83, "EditorModeUp");
    map->compileMap(84, "EditorModeDown");
    map->compileMap(85, "EditorTeleportAI");
    map->compileMap(86, "PEAddEvent");
    map->compileMap(87, "PEStartPath");
    map->compileMap(88, "PEMoveNode");
    map->compileMap(89, "PEDeleteNode");
    map->compileMap(90, "PEWaitForNoInput");
    map->compileMap(91, "CVToggleDisplayMode");
    map->compileMap(92, "CVMoveCursor");
    map->compileMap(93, "CVTriggerHeld");
    map->compileMap(94, "CVTriggerReleased");
    map->compileMap(95, "CVMoveModelChangeAxis");
    map->compileMap(96, "CVMoveModelToggle");
    map->compileMap(97, "CVMoveModelCancel");
    map->compileMap(98, "CVEditModelSelect");
    map->compileMap(99, "CVEditModelHideMenu");
    map->compileMap(100, "CVEditModelZeroValue");
    map->compileMap(101, "FEAdvance");
    map->compileMap(102, "ReplayExit");
    map->compileMap(103, "ReplayPlay");
    map->compileMap(104, "ReplayFForward");
    map->compileMap(105, "ReplayFBackward");
    map->compileMap(106, "ReplayStepForward");
    map->compileMap(107, "ReplayStepSlow");
    map->compileMap(108, "ReplayCycleCamera");
    map->compileMap(109, "ReplayDebugLoad");
    map->compileMap(110, "ReplayDebugSave");
    map->compileMap(111, "NISSkip");
    map->compileMap(112, "UIStart");
    map->compileMap(113, "UISelect");
    map->compileMap(114, "UIUp");
    map->compileMap(115, "UIDown");
    map->compileMap(116, "UILeft");
    map->compileMap(117, "UIRight");
    map->compileMap(118, "UIUp2");
    map->compileMap(119, "UIDown2");
    map->compileMap(120, "UILeft2");
    map->compileMap(121, "UIRight2");
    map->compileMap(122, "UINext");
    map->compileMap(123, "UIPrevious");
    map->compileMap(124, "UIOption");
    map->compileMap(125, "UIMisc");
    map->compileMap(126, "UIRShift1");
    map->compileMap(127, "UIRShift2");
    map->compileMap(128, "UILShift1");
    map->compileMap(129, "UILShift2");
    map->compileMap(130, "UIRShift1Held");
    map->compileMap(131, "UIRShift2Held");
    map->compileMap(132, "UILShift1Held");
    map->compileMap(133, "UILShift2Held");
    map->compileMap(134, "UICheatMode");
    map->compileMap(135, "UICheatUp");
    map->compileMap(136, "UICheatDown");
    map->compileMap(137, "UICheatLeft");
    map->compileMap(138, "UICheatRight");
    map->compileMap(139, "UICheatButton1");
    map->compileMap(140, "UICheatButton2");
    map->compileMap(141, "UICheatButton3");
    map->compileMap(142, "UICheatButton4");
    map->compileMap(143, "UICheatAnyKey");
    map->compileMap(144, "UICamZoom");
    map->compileMap(145, "UICamRotate");
    map->compileMap(146, "UICamPan");
    map->compileMap(147, "UIUpHeld");
    map->compileMap(148, "UIDownHeld");
    map->compileMap(149, "UILeftHeld");
    map->compileMap(150, "UIRightHeld");
    map->compileMap(151, "UINextHeld");
    map->compileMap(152, "UIPreviousHeld");
    map->compileMap(153, "UIOptionHeld");
    map->compileMap(154, "UIMiscHeld");
    map->compileMap(155, "UINextReleased");
    map->compileMap(156, "UIPreviousReleased");
    map->compileMap(157, "UIOptionReleased");
    map->compileMap(158, "UIMiscReleased");
    map->compileMap(159, "ScriptMenuKey");
    map->compileMap(160, "ScriptEditHelp");
    map->compileMap(161, "ScriptEditHeadingDelta");
    map->compileMap(162, "ScriptEditPitchDelta");
    map->compileMap(163, "ScriptEditFOVDelta");
    map->compileMap(164, "ScriptEditRollDelta");
    map->compileMap(165, "ScriptEditJitterDelta");
    map->compileMap(166, "ScriptEditJitterRollDelta");
    map->compileMap(167, "ScriptEditManualForwardMove");
    map->compileMap(168, "ScriptEditManualSideMove");
    map->compileMap(169, "ScriptEditManualUpMove");
    map->compileMap(170, "ScriptEditTargetForwardMove");
    map->compileMap(171, "ScriptEditTargetSideMove");
    map->compileMap(172, "ScriptEditTargetUpMove");
    map->compileMap(173, "ScriptEditTargetCamDistDelta");
    map->compileMap(174, "ScriptEditSubjectLeadDistDelta");
    map->compileMap(175, "ScriptEditSubjectLeadHeightDelta");
    map->compileMap(176, "ScriptEditSubjectMoveCamForward");
    map->compileMap(177, "ScriptEditAlgoLeadDistDelta");
    map->compileMap(178, "ScriptEditAlgoLeadHeightDelta");
    map->compileMap(179, "ScriptEditAlgoCamDistDelta");
    map->compileMap(180, "ScreenCapture");
    map->compileMap(181, "VideoCapture");
    map->compileMap(182, "NetRiderAnalyzerToggle");
    map->compileMap(183, "MemCardKey");
    map->compileMap(184, "TestCameraFB");
    map->compileMap(185, "TestCameraLR");
    map->compileMap(186, "TestCameraOnOff");
    map->compileMap(187, "ChaseCamZoom");
    map->compileMap(188, "ChaseCamLR");
    map->compileMap(189, "ChaseCam");
    map->compileMap(190, "ChaseManualCamHeading");
    map->compileMap(191, "ChaseManualCamPitch");
    map->compileMap(192, "ChaseManualCamStrafe");
    map->compileMap(193, "ChaseManualCamForward");
    map->compileMap(194, "ChaseManualCamFast");
    map->compileMap(195, "TestTerrainType");
    map->compileMap(196, "MissionDebugPlay");
    map->compileMap(197, "MissionDebugPreview");
    map->compileMap(198, "MissionDebugRecord");
    map->compileMap(199, "MissionDebugAnyPressed");
    map->compileMap(200, "VoipOnOff");
    map->compileMap(201, "ConsoleReset");
    map->compileMap(202, "ReplayMenuUp");
    map->compileMap(203, "ReplayMenuDown");
    map->compileMap(204, "ReplayTimeLine");
    map->purgeMapFile();
    return map;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", parseCommandLine__7cSSXAppiPPc);
#ifdef SKIP_ASM
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);

#define MAX_7BF0(x, y) ((x) > (y) ? (x) : (y))

/**
 * Reads the game's command-line options (each starts with '-'; names compare case-insensitively).
 *
 * -track NAME stores NAME without its directory and cut at its first '.' in CommandLineTrack (+0xCC);
 * -username and -password store the next argument in UserName and Password; -realfe sets unk_60 (already 1
 * from the constructor), -nohud clears unk_64 and -autolobby sets unk_74. An option missing its value ends
 * the scan.
 *
 * Finally cRenderToggles::m_DisableHUD is set to (unk_64 == 0), so -nohud sets it.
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
            if (strcasecmp(opt, "track") == 0) {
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
            } else if (strcasecmp(opt, "username") == 0) {
                i++;
                if (i >= argc) {
                    break;
                }
                cBXString_operatorE1(&UserName, argv[i]);
            } else if (strcasecmp(opt, "password") == 0) {
                i++;
                if (i >= argc) {
                    break;
                }
                cBXString_operatorE1(&Password, argv[i]);
            } else if (strcasecmp(opt, "realfe") == 0) {
                UseRealFE = 1;
            } else if (strcasecmp(opt, "nohud") == 0) {
                ShowHUD = 0;
            } else if (strcasecmp(opt, "autolobby") == 0) {
                AutoLobby = 1;
            }
        }
        i++;
    }
    cRenderToggles::m_DisableHUD = ShowHUD == 0;
}
#endif


//99.9%
INCLUDE_ASM("main/ssxapp", flush__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Flushes the pad input cache, if one exists.
 *
 * @return the result of cPadCache::flush(), or 0 when there is no PadCache
 */
int cSSXApp::flush()
{
    if (PadCache != 0) {
        return PadCache->flush();
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", preUpdate__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Starts a frame's input: when the pad cache has a new sample, updates the network and keyboard and feeds the
 * pads.
 *
 * Advances the pad cache's read position (cPadCache::nextInput); on success it updates cCommSystem_mCommSystem and
 * the keyboard object Keyboard when they exist, and passes each of the two sample slots (value count and
 * values) to InputPads[i] through cInputPad::update().
 *
 * @return true when a new input sample was taken, false when none was ready
 */
bool cSSXApp::preUpdate()
{
    if (PadCache != 0 && PadCache->nextInput() != 0) {
        if (cCommSystem_mCommSystem != 0) {
            cCommSystem_mCommSystem->update();
        }
        if (Keyboard != 0) {
            Keyboard->update();
        }
        int i;
        for (i = 0; i < 2; i++) {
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
/**
 * Timer callback that caches the current pad input, if a pad cache exists.
 */
void cSSXApp::timerCallback()
{
    if (PadCache != 0) {
        PadCache->cacheInput();
    }
}
#endif


//100%
INCLUDE_ASM("main/ssxapp", getMCManager__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Returns the memory-card overlay manager.
 *
 * @return the result of cMCOverlayManager_getManager()
 */
cMCOverlayManager* cSSXApp::getMCManager()
{
    return cMCOverlayManager_getManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", hasMCManager__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Asks whether the memory card overlay manager exists: calls cMCOverlayManager::hasManager, which tests cMCOverlayManager_instance.
 *
 * The source declares it void, but the callee's result stays in the return register.
 */
void cSSXApp::hasMCManager() {
    cMCOverlayManager::hasManager();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", purge__7cSSXApp);
#ifdef SKIP_ASM
extern "C" void FILESYS_delbigsync(int bighandle, int priority);
// PORT: WORLDTRIGGERMANAGER_DeInit is declared (void*) but never reads it; this caller passes nothing.
extern "C" void WORLDTRIGGERMANAGER_DeInit_noarg() __asm__("WORLDTRIGGERMANAGER_DeInit");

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
        fontInterface->purgeFonts();
        operator_delete((int*)fontInterface);
    }
    int* mgr = (int*)PadCache;
    Fonts = 0;
    PadCache = 0;
    ((cPadCache*)mgr)->purge();
    operator_delete(mgr);
    if (ScriptEngine) {
        ScriptEngine->DeInitOnce();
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
    if (BE) BE->purgeBE();
    GameModeMan->purgeGM();
    delete mFEAsyncManager;
    {
        cConsoleConfig* consoleConfig = ConsoleConfig;
        delete consoleConfig;
    }
    SSXApp = 0;
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", startGameLoad__7cSSXApp);
#ifdef SKIP_ASM
extern "C" cGame* __5cGame(void* self);

/**
 * Starts the in-game module: creates the cGame and queues it as the application's next module.
 *
 * Allocates 0x22C bytes ("GameModule"), runs cGame::cGame(), stores the result in Game and refreshes
 * GameModeMan from cGameModeMan::getGM().
 */
void cSSXApp::startGameLoad()
{
    PC_HOOK(game_start, this); // PC: an imported track enters location 22 (pc/tracks/location.cpp)
#if RETAIL_VTABLES
    cGame* game = __5cGame(cMemMan_alloc(556, "GameModule", 0, 0));
#else
    cGame* game = new ("GameModule", 0, 0) cGame;
#endif /* RETAIL_VTABLES */
    Game = game;
    setNextModule(game);
    GameModeMan = cGameModeMan::getGM();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", startFELoad__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Starts the front-end module: creates the real or the debug front end and queues it as the next module.
 *
 * Clears cFEPopupConfirm::mUsePreFE, then builds the 0xB5AE0-byte real front end (RealFE) when unk_60 is set, as the
 * constructor leaves it, or else the 0x238-byte debug front end (DebugFE); both are tagged "FEModule".
 */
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
    if (UseRealFE != 0) {
        cRealFE* frontEnd = new ("FEModule", 0, 0) cRealFE;
        RealFE = frontEnd;
        setNextModule(frontEnd);
    } else {
        cDebugFE* frontEnd = new ("FEModule", 0, 0) cDebugFE;
        DebugFE = frontEnd;
        setNextModule(frontEnd);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/ssxapp", initload__7cSSXApp);
#ifdef SKIP_ASM
extern "C" int FILESYS_addbigsync(const char* name, int a1, int a2, void* out);



// The option block by value, as be/all_in_one_be's getOptions returns it (retail copies all 0x288 bytes per read).
static inline tBEOptionDB getOptions()
{
    return cBEOptionInterface::mOption;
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
 * cBENewRaceInterface::commandLineTrack.
 */
void cSSXApp::initload()
{
    initOnline();
    if (BXFILE_exists("data/audio/music.big")) {
        FILESYS_addbigsync("data/audio/music.big", 0, 100, &mMusicBigFile);
    }
    if (BXFILE_exists("data/audio/music2.big")) {
        FILESYS_addbigsync("data/audio/music2.big", 0, 100, &mMusic2BigFile);
    }
    if (BXFILE_exists("data/audio/audio.big")) {
        FILESYS_addbigsync("data/audio/audio.big", 0, 100, &mAudioBigFile);
    }
    if (BXFILE_exists("data/audio/speech.big")) {
        FILESYS_addbigsync("data/audio/speech.big", 0, 100, &mSpeechBigFile);
    }
    dnas_addOverlayArchive();
    FILESYS_addbigsync("data/scripts/scdat.big", 0, 100, &mScriptDataBigFile);
    FILESYS_addbigsync(cSSXApp::modelBigFileName, 0, 100, &mModelBigFile);
    for (int i = 0; i < 11; i++) {
        FILESYS_addbigsync(cSSXApp::textureBigFileTable[i], 0, 100, &mTextureBigFile[i]);
    }
    FILESYS_addbigsync(cSSXApp::rewardsBigFileName, 0, 100, &mRewardsBigFile);
    cSSXScriptEngine* sm = new ("ScriptEngine", 0, 0) cSSXScriptEngine;
    ScriptEngine = sm;
    sm->InitOnce();
    InputMaps[0] = loadInputMap("data/config/input.map");
    InputMaps[1] = loadInputMap("data/config/input2.map");
    for (int j = 0; j < 2; j++) {
        Inputs[j] = new ("Input", 0, 0) cInput(InputPads[j], InputMaps[0]);
    }
    cUIFontInterface*& fonts = Fonts;
    fonts = new ("cUIFontInterface", 0, 0) cUIFontInterface;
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
    cAudioInterface::bxAudio()->ApplyMusicVolume(getOptions().iRadioBigVolume);
    cAudioInterface::bxAudio()->SetSFXVolume(getOptions().iSFXVolume);
    cAudioInterface::bxAudio()->ApplySpeechVolume(getOptions().iCharVolume);
    cAudioInterface::bxAudio()->SetDJSpeech(getOptions().iUseDJSpeech != 0);
    cAudioInterface::bxAudio()->SetArcadeSFX(getOptions().iUseArcadeSFX != 0);
    WORLDTRIGGERMANAGER_Init();
    if (strcmp(CommandLineTrack.Str, "")) {
        cBE::getBE()->getInterface(0);
        cBXString_operatorE1(&cBENewRaceInterface::commandLineTrack, CommandLineTrack.Str);
    }
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initLocale__7cSSXApp);
#ifdef SKIP_ASM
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
 * cBEOptionInterface::mOption) to its setLanguage (vtable slot 3), then calls cFELocale::loadCommon() on it. BE
 * interface 4 is fetched and unused.
 */
void cSSXApp::initLocale()
{
    if (FELocale == 0) {
        FELocale = new ("FELocale", 0, 0) cFELocale;
    }
    cBE::getBE()->getInterface(4);
    cFELocale* loc = FELocale;
    loc->setLanguage(optLanguage_228A78(cBEOptionInterface_mOption_228A78));
    FELocale->loadCommon();
}
#endif

extern "C" void WORLDTRIGGERMANAGER_DeInit(void* self);


//99.95%
INCLUDE_ASM("main/ssxapp", loadexecpurge__7cSSXApp);
#ifdef SKIP_ASM
/**
 * Shuts down the world triggers, audio, the current module and the graphics, probably before a LoadExecPS2.
 *
 * Calls WORLDTRIGGERMANAGER_DeInit(), SSXAUDIO_DeInit() and cAppMan::loadexecpurge() (the current module's
 * slot 3, then its deletion), then the graphics manager's loadexecpurge (vtable slot 119).
 */
void cSSXApp::loadexecpurge()
{
    WORLDTRIGGERMANAGER_DeInit(this);
    SSXAUDIO_DeInit();
    cAppMan::loadexecpurge();
    cGraphicsMan_TheGraphicsMan->loadexecpurge();
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", activateBEOptions__7cSSXApp);
#ifdef SKIP_ASM
// The option block by value, as be/bedbreward's getOptions returns it (retail copies all 0x288 bytes per read).
static inline tBEOptionDB GetOptions_228C08()
{
    return cBEOptionInterface::mOption;
}

/**
 * Applies the saved display options to the graphics manager: the TV display format and the screen offset.
 *
 * Passes the options' 2-bit display format (iUseWidescreen of cBEOptionInterface::mOption; values above 2 count as 0)
 * to GrMan's slot 40 (0 normal, 1 letterbox, 2 widescreen, by the scales cPS2GraphicsMan::SetTVDisplayFormat sets),
 * then iHzDelta and iVtDelta to slot 12 (SetScreenOffset), the screen x and y offset.
 */
void cSSXApp::activateBEOptions()
{
    cBE::getBE()->getInterface(4);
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
    ps2GraphicsMan->SetScreenOffset(GetOptions_228C08().iHzDelta, GetOptions_228C08().iVtDelta);
}
#endif

//100%
INCLUDE_ASM("main/ssxapp", initOnline);
#ifdef SKIP_ASM
extern int bxIop_instance_view __asm__("bxIop_instance");
extern char str_hub_1[];
extern char str_mem_96KB[];
extern char str_no_auto[];
extern char str_rpc_0[];
int bxIop_loadModule_view(int loader, const char* name, int flags, int argLen,
                          const char* args) __asm__("bxIop_loadModule");
extern "C" void bxIop_installPowerOffHandler(int loader);
extern "C" void bxIop_loadMsifrpc(int loader);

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
    bxIop_loadModule_view(bxIop_instance_view, "USBD.IRX", 0, 43, str_hub_1);
    int ok = 0;
    bxIop_loadModule_view(bxIop_instance_view, "USBKB.IRX", 0, 0x10, "keybd=2");
    bxIop_loadModule_view(bxIop_instance_view, "DEV9.IRX", 0, 0, 0);
    bxIop_installPowerOffHandler(bxIop_instance_view);
    bxIop_loadModule_view(bxIop_instance_view, "INET.IRX", 1, 18, str_mem_96KB);
    int n = sprintf(buf, "icon=%sCNF\\SYS_NET.ICO%s%ciconsys=%sCNF\\ICON.SYS%s", "cdrom0:\\", ";1", 0, "cdrom0:\\",
                    ";1");
    bxIop_loadModule_view(bxIop_instance_view, "NETCNF.IRX", 1, n + 1, buf);
    bxIop_loadModule_view(bxIop_instance_view, "INETCTL.IRX", 1, 20, str_no_auto);
    EnableOnline = 0;
    if (bxIop_loadModule_view(bxIop_instance_view, "SMAP.IRX", 0, 0, 0) >= 0) {
        EnableOnline = 1;
        ok = 1;
    }
    bxIop_loadModule_view(bxIop_instance_view, "PPP.IRX", 1, 0, 0);
    n = sprintf(buf, "dial=%sCNF\\DIAL_SPD.CNF%s%c-nogci", "cdrom0:\\", ";1", 0);
    if (bxIop_loadModule_view(bxIop_instance_view, "SPDUART.IRX", 0, n + 1, buf) >= 0) {
        EnableOnline = 1;
    }
    if (EnableOnline && ok) {
        bxIop_loadModule_view(bxIop_instance_view, "PPPOE.IRX", 1, 0, 0);
    }
    THREAD_yieldticks(10);
    if (EnableOnline) {
        bxIop_loadMsifrpc(bxIop_instance_view);
        bxIop_loadModule_view(bxIop_instance_view, "LIBNET.IRX", 1, 0, 0);
        func_0040B130(0);
        bxIop_loadModule_view(bxIop_instance_view, "DRTYSCKF.IRX", 1, 0, 0);
        bxIop_loadModule_view(bxIop_instance_view, "LGAUD.IRX", 0, 18, str_rpc_0);
        if (bxIop_loadModule_view(bxIop_instance_view, "VOIPF.IRX", 0, 0, 0) >= 0) {
            voipRpc_bind();
        } else {
            voipRpc_unbind();
        }
    }
    cUsbKeyboard::createInstance();
}
#endif
