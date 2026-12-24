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
#include "be/beintscore.h"
#include "be/beintstat.h"
#include "ui/uiprogress.h"
#include "fe/ovstate.h"
#include "fe/ovstatemap.h"
#include "libc.h"
#include "seg/libgcc.h"
#if !RETAIL_VTABLES
#include "fe/festatememcard.h"
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_00242EB8);
#ifdef SKIP_ASM
struct sSlot_2EB8 {
    unsigned a : 8;
    unsigned b : 24;
    int c;
    sSlot_2EB8(int n) { a = n; b = n; }
};


struct sAppMan_2EB8 {
    char pad[0xC4];
    ~sAppMan_2EB8() { cAppMan__cAppMan(this, 2); }
};

struct sSSXApp_2EB8 : sAppMan_2EB8 {
    cBXString s0;
    cBXString s1;
    cBXString s2;
};

CFM_SAV_DECLARE(main)
extern char D_004C9428[];
extern char GMrandom_2[] __asm__("GMrandom");
WPR_DECLARE(main)
extern sSlot_2EB8 kAnimIDInvalid_main;

/**
 * Runs the static constructors or destructors of this unit's globals (g++'s static initialization and destruction).
 *
 * Only priority DEFAULT_INIT_PRIORITY (0xFFFF) does anything. With @p init set it constructs the 56 four-float
 * constants cfm_sav_* (colour and blend vectors), the fifteen two-word slots kAnimIDInvalid_main (-1) and
 * kWPR_* (0..13) whose first word packs the number twice (8 + 24 bits), clears kNullNameField_main /
 * kNullNameField_main_word1, constructs the application object at D_004C9428 with cSSXApp_cSSXApp and GMrandom with
 * cRandom_init. With @p init clear it destroys the application object (its three cBXString members, then the cAppMan
 * base). func_00247E20 calls it with (1, 0xFFFF) and func_00247E40 with (0, 0xFFFF).
 *
 * @param init  1 to construct, 0 to destroy
 * @param prio  the init priority; only DEFAULT_INIT_PRIORITY is handled
 */
extern "C" void func_00242EB8(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init != 0) {
            CFM_SAV_CONSTRUCT(main);
            new (&kAnimIDInvalid_main) sSlot_2EB8(-1);
            kNullNameField_main_word1 = 0;
            kNullNameField_main = 0;
            WPR_CONSTRUCT(main);
            cSSXApp_cSSXApp((cSSXApp*)D_004C9428);
            cRandom_init(GMrandom_2);
        } else {
            ((sSSXApp_2EB8*)D_004C9428)->~sSSXApp_2EB8();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGame__cGame);
#ifdef SKIP_ASM
extern void* cGameState_vtbl_view[] __asm__("cGameState_vtbl");

/**
 * Destroys the game object: restores its vtable and resets the 16 embedded game-flow states to the cGameState
 * base vtable (cGameState_vtbl).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cGame__cGame(cGame* self, int flags)
{
#if RETAIL_VTABLES
    void** gameStateVtbl = cGameState_vtbl_view;
    VPTR_OF(cAppModule, self) = cAppModule_vtbl;
    VPTR_OF(cGameState, &self->mReplayStartState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mSessionTeleportState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mUserSelectState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mNextHeatState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPodiumState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mSectionLoadState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mTrackStartState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mTransportWaitState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEndWaitState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPostEventState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEndState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mFinishlineState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mRidingState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mGateState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mPreEventState) = gameStateVtbl;
    VPTR_OF(cGameState, &self->mEventStartState) = gameStateVtbl;
#else
    self->cGame::~cGame();
#endif /* RETAIL_VTABLES */
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif
#if !RETAIL_VTABLES

/**
 * Destroys the game module (host build). The body is empty: the sixteen game states and the cFadeScreen /
 * cAppModule bases are destroyed implicitly, as in the retail destructor above. Declared on the host only (main/game.h)
 * as cGame's key function.
 */
cGame::~cGame()
{
}
#endif /* !RETAIL_VTABLES */


//100%
INCLUDE_ASM("main/all_in_one_main", func_002438B0);
#ifdef SKIP_ASM
/**
 * Destroys an object of a cAppModule-derived class: resets the vtable to the cAppModule vtable cAppModule_vtbl and frees the
 * object when asked (unreferenced copy).
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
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
/**
 * Does nothing (empty body; no callers or references).
 */
extern "C" void func_002438E0(void) {

}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", func_002438E8);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or references).
 */
extern "C" void func_002438E8(void) {

}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp__cSSXApp);
#ifdef SKIP_ASM
/**
 * Destroys the SSX application: destroys its three cBXString members, then runs the cAppMan destructor.
 *
 * The strings CommandLineTrack, Password and UserName are destroyed in that order (reverse member order).
 *
 * @param flags  g++ destructor flags, passed to cAppMan__cAppMan(); bit 0 set frees the object's memory
 */
extern "C" void cSSXApp__cSSXApp(cSSXApp* self, int flags)
{
    self->CommandLineTrack.~cBXString();
    self->Password.~cBXString();
    self->UserName.~cBXString();
    cAppMan__cAppMan(self, flags);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getBE);
#ifdef SKIP_ASM
/**
 * Returns the application's back end (BE).
 *
 * @return BE (+0x78)
 */
cBE* cSSXApp::getBE()
{
    return BE;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getRealFE);
#ifdef SKIP_ASM
/**
 * Returns the application's real front end (RealFE).
 *
 * @return RealFE (+0x7C)
 */
cFE* cSSXApp::getRealFE()
{
    return RealFE;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getDebugFE);
#ifdef SKIP_ASM
/**
 * Returns the application's debug front end (DebugFE).
 *
 * @return DebugFE (+0x80)
 */
cDebugFE* cSSXApp::getDebugFE()
{
    return DebugFE;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getGame);
#ifdef SKIP_ASM
/**
 * Returns the application's game object (Game).
 *
 * @return Game (+0x84); 0 outside a game
 */
cGame* cSSXApp::getGame()
{
    return Game;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getFonts);
#ifdef SKIP_ASM
/**
 * Returns the application's UI font interface (Fonts).
 *
 * @return Fonts (+0x88)
 */
cUIFontInterface* cSSXApp::getFonts()
{
    return Fonts;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getFELocale);
#ifdef SKIP_ASM
/**
 * Returns the application's front-end locale (FELocale).
 *
 * @return FELocale (+0x8C)
 */
cFELocale* cSSXApp::getFELocale()
{
    return FELocale;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getInput);
#ifdef SKIP_ASM
/**
 * Returns one player's input object from Inputs.
 *
 * @param index  the player (0 or 1; not range-checked)
 * @return Inputs[@p index] (+0xB0)
 */
cInput* cSSXApp::getInput(int index)
{
    return Inputs[index];
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getInputMap);
#ifdef SKIP_ASM
/**
 * Returns one player's input map from InputMaps.
 *
 * @param index  the player (0 or 1; not range-checked)
 * @return InputMaps[@p index] (+0xB8)
 */
cInputMap* cSSXApp::getInputMap(int index)
{
    return InputMaps[index];
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getGameManager);
#ifdef SKIP_ASM
/**
 * Returns the application's game mode manager (GameModeMan).
 *
 * @return GameModeMan (+0xC0)
 */
cGameModeMan* cSSXApp::getGameManager()
{
    return GameModeMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getUserName);
#ifdef SKIP_ASM
/**
 * Returns the address of the application's UserName string.
 *
 * @param ssxApp  the application object (taken as an int)
 * @return @p ssxApp + 0xC4, the UserName cBXString
 */
extern "C" int cSSXApp_getUserName(int ssxApp) {
    return ssxApp + 196;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getPassword);
#ifdef SKIP_ASM
/**
 * Returns the address of the application's Password string.
 *
 * @param ssxApp  the application object (taken as an int)
 * @return @p ssxApp + 0xC8, the Password cBXString
 */
extern "C" int cSSXApp_getPassword(int ssxApp) {
    return ssxApp + 200;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getNetMan);
#ifdef SKIP_ASM
/**
 * Returns the application's network manager (NetMan).
 *
 * @return NetMan (+0xD0)
 */
cNetMan* cSSXApp::getNetMan()
{
    return NetMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getConsoleConfig);
#ifdef SKIP_ASM
/**
 * Returns the application's console configuration (ConsoleConfig).
 *
 * @return ConsoleConfig (+0x9C)
 */
cConsoleConfig* cSSXApp::getConsoleConfig()
{
    return ConsoleConfig;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getLoadIndicator);
#ifdef SKIP_ASM
/**
 * Returns the application's load indicator (LoadIndicator).
 *
 * @return LoadIndicator (+0xA4)
 */
cLoadIndicator* cSSXApp::getLoadIndicator()
{
    return LoadIndicator;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getNumInputs);
#ifdef SKIP_ASM
/**
 * Returns the number of player inputs: always 2.
 *
 * @return 2
 */
int cSSXApp::getNumInputs() {
    return 2;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_getLoadIconTextureID);
#ifdef SKIP_ASM
/**
 * Returns the texture id of the loading icon (LoadIconTextureID).
 *
 * @return LoadIconTextureID (+0xA0)
 */
int cSSXApp::getLoadIconTextureID() const
{
    return (LoadIconTextureID);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_setLoadIconTextureID);
#ifdef SKIP_ASM
/**
 * Sets the texture id of the loading icon (LoadIconTextureID).
 *
 * @param textureId  the new texture id
 */
void cSSXApp::setLoadIconTextureID(int textureId)
{
    LoadIconTextureID = textureId;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_endFE);
#ifdef SKIP_ASM
/**
 * Clears both front-end pointers, RealFE and DebugFE, marking the front end as ended.
 */
void cSSXApp::endFE()
{
    RealFE = 0;
    DebugFE = 0;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_endGame);
#ifdef SKIP_ASM
/**
 * Clears the Game pointer, marking the game as ended.
 *
 */
void cSSXApp::endGame()
{
    Game = 0;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_InGame);
#ifdef SKIP_ASM
/**
 * Returns whether a game is running (Game is set).
 *
 * @return true when Game (+0x84) is non-null
 */
bool cSSXApp::InGame()
{
    return Game != 0;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_InFE);
#ifdef SKIP_ASM
/**
 * Returns whether the front end is running (RealFE or DebugFE is set).
 *
 * @return 1 when RealFE (+0x7C) or DebugFE (+0x80) is non-null, else 0
 */
int cSSXApp::InFE()
{
    int var_3;

    var_3 = 0;
    if (RealFE != 0 || DebugFE != 0) {
        var_3 = 1;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cSSXApp_GetFEAsyncManager);
#ifdef SKIP_ASM
/**
 * Returns the application's front-end async manager (mFEAsyncManager).
 *
 * @return mFEAsyncManager (+0x11C)
 */
cFEAsyncManager* cSSXApp::GetFEAsyncManager()
{
    return mFEAsyncManager;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFadeScreen__cFadeScreen);
#ifdef SKIP_ASM
/**
 * Destroys a screen fade: resets the vtable to the root module vtable cAppModule_vtbl and frees the object when asked.
 *
 * It is the destructor slot (+0xC) of cFadeScreen_vtbl, the vtable cFadeScreen_cFadeScreen (the fade constructor) installs
 * and whose loseFocus and update slots are cFadeScreen_loseFocus and cFadeScreen_update.
 *
 * The out-of-line copy of cFadeScreen's implicit inline destructor (main/fadescreen.h), so a C function.
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void cFadeScreen__cFadeScreen(cFadeScreen* self, int flags)
{
    self->cFadeScreen::~cFadeScreen();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFadeScreen_allowFade);
#ifdef SKIP_ASM
/**
 * Sets the screen fade's ending flag (+0x8) to 1.
 *
 * cFadeScreen_cFadeScreen (the fade constructor) clears this flag; cFadeScreen_loseFocus starts the fade-out.
 *
 */
void cFadeScreen::allowFade()
{
    IsEnding = 1;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_15cPreStartScreen);
#ifdef SKIP_ASM
/**
 * Destroys the pre-start screen: it owns nothing of its own, so the inlined cAppModule destructor only puts back the
 * root module vtable cAppModule_vtbl, and g++ frees the object when asked.
 */
cPreStartScreen::~cPreStartScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cPreStartScreen_load__FPv);
#ifdef SKIP_ASM
/**
 * Loads nothing: the pre-start screen has no data of its own (empty, as in On Tour).
 */
void cPreStartScreen::load()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cInitLoadScreen_cInitLoadScreen);
#ifdef SKIP_ASM
/**
 * Constructs the initial load screen: installs cInitLoadScreen_vtbl and clears its two flags (+0x4 and +0x8).
 *
 * The out-of-line copy of cInitLoadScreen's inline constructor (main/loadscreens.h), so a C function.
 *
 * @return @p self
 */
extern "C" void *cInitLoadScreen_cInitLoadScreen(cInitLoadScreen* self) {
    return new (self) cInitLoadScreen;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cInitLoadScreen_activateProgressiveMode);
#ifdef SKIP_ASM
/**
 * Sets the initial load screen's flag at +0x4 to 1 (the field after the vtable, cleared by cInitLoadScreen_cInitLoadScreen).
 *
 * cInitLoadScreen_loseFocus uses the other flag (+0x8) as the ending flag.
 *
 */
void cInitLoadScreen::activateProgressiveMode()
{
    progressive = 1;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cLoadScreen__cLoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys a plain load screen: resets the vtable to the root module vtable cAppModule_vtbl and frees the object when asked.
 *
 * It is the destructor slot (+0xC) of cLoadScreen_vtbl, the vtable cLoadScreen_cLoadScreen installs (loseFocus is
 * cLoadScreen_loseFocus).
 *
 * The out-of-line copy of cLoadScreen's implicit inline destructor (main/loadscreens.h), so a C function.
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void cLoadScreen__cLoadScreen(cLoadScreen* self, int flags)
{
    self->cLoadScreen::~cLoadScreen();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cLoadScreen_cLoadScreen);
#ifdef SKIP_ASM
extern "C" void cFadeScreen_cFadeScreen(void *);

/**
 * Constructs a plain load screen: runs the fade constructor cFadeScreen_cFadeScreen, clears the UI engine pointer
 * (+0xC) and installs vtable cLoadScreen_vtbl.
 *
 * cLoadScreen_vtbl's loseFocus slot is cLoadScreen_loseFocus and its update slot is cLoadScreen_update.
 *
 * The out-of-line copy of cLoadScreen's inline constructor (main/loadscreens.h), so a C function.
 *
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" void *cLoadScreen_cLoadScreen(cLoadScreen* self) {
    cFadeScreen_cFadeScreen(self);
    self->mpUI = 0;
    VPTR_OF(cAppModule, self) = (void**)cLoadScreen_vtbl;
    return ((void*)self);
}
#else
/**
 * Constructs a plain load screen: the fade screen part (cFadeScreen::cFadeScreen), then no UI engine yet (mpUI).
 *
 * cLoadScreen is abstract: the start screen and the load screens run this one first.
 */
cLoadScreen::cLoadScreen()
{
    mpUI = 0;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_12cStartScreen);
#ifdef SKIP_ASM
/**
 * Destroys the start screen: it owns nothing of its own (purge frees the UI), so the inlined cLoadScreen / cFadeScreen
 * / cAppModule destructors only put back the root module vtable cAppModule_vtbl, and g++ frees the object when asked.
 *
 * It is the destructor slot (+0xC) of cStartScreen_vtbl, whose load slot is cStartScreen_load (loads the "data/ui/su"
 * start screen).
 */
cStartScreen::~cStartScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_15cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys the game load screen: it owns nothing of its own (purge frees the UI and textures), so the inlined
 * cLoadScreen / cFadeScreen / cAppModule destructors only put back the root module vtable cAppModule_vtbl, and g++
 * frees the object when asked.
 *
 * It is the destructor slot (+0xC) of cGameLoadScreen_vtbl, whose load slot is cGameLoadScreen_load (loads the
 * "data/ui/gl" game load screen); cGameLoadScreen_cGameLoadScreen installs that vtable.
 */
cGameLoadScreen::~cGameLoadScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadScreen_cGameLoadScreen);
#ifdef SKIP_ASM
/**
 * Constructs the game load screen: runs the fade constructor cFadeScreen_cFadeScreen, clears the UI engine pointer
 * (+0xC), installs vtable cGameLoadScreen_vtbl and clears its two texture ids (+0x10, +0x14).
 *
 * The out-of-line copy of cGameLoadScreen's inline constructor (main/loadscreens.h), so a C function.
 *
 * @return @p self
 */
extern "C" void *cGameLoadScreen_cGameLoadScreen(cGameLoadScreen* self) {
    return new (self) cGameLoadScreen;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadScreen_getTexttureID);
#ifdef SKIP_ASM
/**
 * Returns one of the game load screen's two texture ids (+0x10).
 *
 * @param index  which texture (0 or 1; not range-checked)
 * @return the texture id at +0x10 + 4 * @p index
 */
int cGameLoadScreen::getTexttureID(int index)
{
    return mTexID[index];
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_13cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Destroys a front-end load screen: it owns nothing of its own (purge frees the UI and textures), so the inlined
 * cLoadScreen / cFadeScreen / cAppModule destructors only put back the root module vtable cAppModule_vtbl, and g++
 * frees the object when asked.
 */
cFELoadScreen::~cFELoadScreen()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadScreen_cFELoadScreen);
#ifdef SKIP_ASM
/**
 * Constructs a front-end load screen: runs the fade constructor cFadeScreen_cFadeScreen, clears the UI engine pointer
 * (+0xC), installs cFELoadScreen_vtbl and clears its two texture ids (+0x10, +0x14).
 *
 * The out-of-line copy of cFELoadScreen's inline constructor (main/loadscreens.h), so a C function.
 *
 * @return @p self
 */
extern "C" void *cFELoadScreen_cFELoadScreen(cFELoadScreen* self) {
    return new (self) cFELoadScreen;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadScreen_getTexttureID);
#ifdef SKIP_ASM
/**
 * Returns one of the front-end load screen's two texture ids (+0x10).
 *
 * @param index  which texture (0 or 1; not range-checked)
 * @return the texture id at +0x10 + 4 * @p index
 */
int cFELoadScreen::getTexttureID(int index)
{
    return mTexID[index];
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState__cGameState);
#ifdef SKIP_ASM
/**
 * Destroys a game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl and frees the
 * object when asked.
 *
 * cGameState_vtbl is the base vtable whose slots are the cGameState_* defaults (preloadInit, preloadUpdate, preloadCancel,
 * loseFocus, isPreloadComplete, onWidgetEvent).
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void cGameState__cGameState(cGameState* self, int flags)
{
    self->cGameState::~cGameState();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_preloadInit__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's preloadInit has an empty body.
 */
void cGameState::preloadInit()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_preloadUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's preloadUpdate has an empty body.
 */
void cGameState::preloadUpdate()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_preloadCancel__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's preloadCancel has an empty body.
 */
void cGameState::preloadCancel()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_gainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's gainFocus has an empty body.
 *
 * It fills slot +0x2C of the base game-state vtable cGameState_vtbl and of the states that keep the default (the end-wait
 * and transport-wait states).
 */
void cGameState::gainFocus(int)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's update has an empty body.
 *
 * It fills slot +0x34 of the base game-state vtable cGameState_vtbl and of the states without their own update (end,
 * end-wait, transport-wait, riding).
 */
void cGameState::update()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_loseFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game state's loseFocus has an empty body.
 */
void cGameState::loseFocus()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_isPreloadComplete__FPv);
#ifdef SKIP_ASM
/**
 * Reports the base game state's preload as already complete.
 *
 * @return always true
 */
bool cGameState::isPreloadComplete()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameState_onWidgetEvent__FPv);
#ifdef SKIP_ASM
/**
 * Ignores widget events: the base game state's onWidgetEvent has an empty body.
 */
void cGameState::onWidgetEvent(cUIThing*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_11cGFEndState);
#ifdef SKIP_ASM
/**
 * Destroys the end game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl and frees
 * the object when asked.
 *
 * It is the destructor slot of cGFEndState_vtbl, the vtable cGFEndState_cGFEndState installs (gainFocus cGFEndState_gainFocus, loseFocus
 * cGFEndState_loseFocus).
 */
cGFEndState::~cGFEndState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFEndState_cGFEndState);
#ifdef SKIP_ASM
/**
 * Constructs the end game-flow state (after the inline cGameState constructor): mNextState kGFSM_EndWait (the state
 * that follows it), mStartupFlag 0.
 */
cGFEndState::cGFEndState()
{
    mNextState = kGFSM_EndWait;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_15cGFEndWaitState);
#ifdef SKIP_ASM
/**
 * Destroys the end-wait game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl and
 * frees the object when asked.
 *
 * It is the destructor slot of cGFEndWaitState_vtbl, a vtable that keeps every other default (On Tour's cGFEndWaitState overrides
 * only the replay methods).
 */
cGFEndWaitState::~cGFEndWaitState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_18cGFFinishlineState);
#ifdef SKIP_ASM
/**
 * Destroys the finish-line game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl
 * and frees the object when asked.
 *
 * It is the destructor slot of cGFFinishlineState_vtbl, whose gainFocus, update and loseFocus (cGFFinishlineState_gainFocus, cGFFinishlineState_update,
 * cGFFinishlineState_loseFocus) sit right before cGFFinishlineState_writeToReplayFrame in fe/festateloadscreen.
 */
cGFFinishlineState::~cGFFinishlineState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_21cGFTransportWaitState);
#ifdef SKIP_ASM
/**
 * Destroys the transport-wait game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable
 * cGameState_vtbl and frees the object when asked.
 *
 * It is the destructor slot of cGFTransportWaitState_vtbl, whose loseFocus slot is cGFTransportWaitState_loseFocus.
 */
cGFTransportWaitState::~cGFTransportWaitState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFTransportWaitState_cGFTransportWaitState);
#ifdef SKIP_ASM
/**
 * Constructs the transport-wait game-flow state (after the inline cGameState constructor): mNextState kGFSM_TrackStart
 * (the state that follows it), mStartupFlag 0.
 */
cGFTransportWaitState::cGFTransportWaitState()
{
    mNextState = kGFSM_TrackStart;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_18cGFEventStartState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFEventStartState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees
 * the object when asked to.
 */
cGFEventStartState::~cGFEventStartState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_12cGFGateState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFGateState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees the
 * object when asked to.
 */
cGFGateState::~cGFGateState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFGateState_cGFGateState);
#ifdef SKIP_ASM
/**
 * Constructs the start-gate game-flow state (after the inline cGameState constructor): mNextState kGFSM_Riding (the
 * state that follows it), mStartupFlag 0.
 */
cGFGateState::cGFGateState()
{
    mNextState = kGFSM_Riding;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_14cGFRidingState);
#ifdef SKIP_ASM
/**
 * Destroys the riding game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl and
 * frees the object when asked.
 *
 * It is the destructor slot of cGFRidingState_vtbl, whose gainFocus is cGFRidingState_gainFocus.
 */
cGFRidingState::~cGFRidingState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFRidingState_cGFRidingState);
#ifdef SKIP_ASM
/**
 * Constructs the riding game-flow state (after the inline cGameState constructor): mNextState kGFSM_Finishline (the
 * state that follows it), mStartupFlag 0.
 */
cGFRidingState::cGFRidingState()
{
    mNextState = kGFSM_Finishline;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_18cGFTrackStartState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFTrackStartState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees
 * the object when asked to.
 */
cGFTrackStartState::~cGFTrackStartState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cGFNextHeatState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFNextHeatState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees
 * the object when asked to.
 */
cGFNextHeatState::~cGFNextHeatState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFNextHeatState_cGFNextHeatState);
#ifdef SKIP_ASM
/**
 * Constructs the next-heat game-flow state (after the inline cGameState constructor): mNextState kGFSM_EventStart (the
 * state that follows it), mStartupFlag 3, WaitTicks 0, PlayTransport 0.
 */
cGFNextHeatState::cGFNextHeatState()
{
    mNextState = kGFSM_EventStart;
    mStartupFlag = 3;
    WaitTicks = 0;
    PlayTransport = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_23cGFSessionTeleportState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFSessionTeleportState game-flow state: restores the base game-state vtable (cGameState_vtbl), then
 * frees the object when asked to.
 */
cGFSessionTeleportState::~cGFSessionTeleportState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFSessionTeleportState_cGFSessionTeleportState);
#ifdef SKIP_ASM
/**
 * Constructs the session-teleport game-flow state (after the inline cGameState constructor): mNextState
 * kGFSM_TrackStart (the state that follows it), mStartupFlag 0.
 */
cGFSessionTeleportState::cGFSessionTeleportState()
{
    mNextState = kGFSM_TrackStart;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_18cGFUserSelectState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFUserSelectState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees
 * the object when asked to.
 */
cGFUserSelectState::~cGFUserSelectState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFUserSelectState_setNextLocation);
#ifdef SKIP_ASM
/**
 * Sets the user-select state's next location (+0x18).
 *
 * @param location  the location to go to next
 */
void cGFUserSelectState::setNextLocation(int location)
{
    mNextLocation = location;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_19cGFSectionLoadState);
#ifdef SKIP_ASM
/**
 * Destroys the section-load game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl
 * and frees the object when asked.
 *
 * It is the destructor slot of cGFSectionLoadState_vtbl, whose gainFocus/update/loseFocus are cGFSectionLoadState_*.
 */
cGFSectionLoadState::~cGFSectionLoadState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cGFPreEventState);
#ifdef SKIP_ASM
/**
 * Destroys the pre-event game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl and
 * frees the object when asked.
 *
 * It is the destructor slot of cGFPreEventState_vtbl, whose gainFocus/update/loseFocus are cGFPreEventState_*.
 */
cGFPreEventState::~cGFPreEventState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFPreEventState_cGFPreEventState);
#ifdef SKIP_ASM
/**
 * Constructs the pre-event game-flow state (after the inline cGameState constructor): mNextState kGFSM_Gate (the state
 * that follows it), mStartupFlag 0.
 */
cGFPreEventState::cGFPreEventState()
{
    mNextState = kGFSM_Gate;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_17cGFPostEventState);
#ifdef SKIP_ASM
/**
 * Destroys the post-event game-flow state: resets the vtable pointer (+0xC) to the base game-state vtable cGameState_vtbl
 * and frees the object when asked.
 *
 * It is the destructor slot of cGFPostEventState_vtbl, whose gainFocus/update/loseFocus are cGFPostEventState_*.
 */
cGFPostEventState::~cGFPostEventState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFPostEventState_cGFPostEventState);
#ifdef SKIP_ASM
/**
 * Constructs the post-event game-flow state (after the inline cGameState constructor): mNextState kGFSM_EndWait (the
 * state that follows it), mStartupFlag 0.
 */
cGFPostEventState::cGFPostEventState()
{
    mNextState = kGFSM_EndWait;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_14cGFPodiumState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFPodiumState game-flow state: restores the base game-state vtable (cGameState_vtbl), then frees the
 * object when asked to.
 */
cGFPodiumState::~cGFPodiumState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFPodiumState_cGFPodiumState);
#ifdef SKIP_ASM
/**
 * Constructs the podium game-flow state (after the inline cGameState constructor): mNextState kGFSM_PostEvent (the
 * state that follows it), mStartupFlag 0.
 */
cGFPodiumState::cGFPodiumState()
{
    mNextState = kGFSM_PostEvent;
    mStartupFlag = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_19cGFReplayStartState);
#ifdef SKIP_ASM
/**
 * Destroys a cGFReplayStartState game-flow state: restores the base game-state vtable (cGameState_vtbl), then
 * frees the object when asked to.
 */
cGFReplayStartState::~cGFReplayStartState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGFReplayStartState_cGFReplayStartState);
#ifdef SKIP_ASM
/**
 * Constructs the replay-start game-flow state (after the inline cGameState constructor): mNextState kGFSM_Riding (the
 * state that follows it), mStartupFlag 0.
 */
cGFReplayStartState::cGFReplayStartState()
{
    mNextState = kGFSM_Riding;
    mStartupFlag = 0;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", func_00244230);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or vtable references).
 */
extern "C" void func_00244230(void) {

}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", func_00244238);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or vtable references).
 */
extern "C" void func_00244238(void) {

}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cPauseState_set);
#ifdef SKIP_ASM
/**
 * Makes @p id the current pause owner: loads its pause flags and records it on top of the pause stack.
 *
 * Sets cPauseState_Flags to cPauseState_FlagsTable[@p id] (one flag word per owner) and stores @p id at cPauseState_Stack[cPauseState_StackIdx] (the
 * stack entry at the current depth, which it does not change). cGame_cGame calls it three times.
 *
 * @param id  the pause owner (index into the flag table)
 */
extern "C" void cPauseState_set(int id)
{
    cPauseState_Flags = cPauseState_FlagsTable[id];
    cPauseState_Stack[cPauseState_StackIdx] = id;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCurrentState);
#ifdef SKIP_ASM
/**
 * Returns the current game-flow state number (mCurrentStateID).
 *
 * @return mCurrentStateID (+0x214)
 */
int cGame::getCurrentState()
{
    return (mCurrentStateID);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getPreviousState);
#ifdef SKIP_ASM
/**
 * Returns the previous game-flow state number (mPrevStateID).
 *
 * @return mPrevStateID (+0x218)
 */
int cGame::getPreviousState()
{
    return (mPrevStateID);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCurrentStateInstance);
#ifdef SKIP_ASM
/**
 * Returns the current game-flow state object (mCurrentState).
 *
 * @return mCurrentState (+0x200)
 */
cGameState* cGame::getCurrentStateInstance()
{
    return mCurrentState;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getNash);
#ifdef SKIP_ASM
/**
 * Returns the game's Nash ray-query object (BXNash).
 *
 * @return BXNash (+0x20)
 */
cBXNash* cGame::getNash()
{
    return BXNash;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getWorld);
#ifdef SKIP_ASM
/**
 * Returns the game's world (World).
 *
 * @return World (+0x10)
 */
cWorld* cGame::getWorld()
{
    return World;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getDebugFont);
#ifdef SKIP_ASM
/**
 * Returns the game's debug font (DebugFont).
 *
 * @return DebugFont (+0x24)
 */
cFont* cGame::getDebugFont()
{
    return DebugFont;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getMenuSys);
#ifdef SKIP_ASM
/**
 * Returns the game's menu system (MenuSys).
 *
 * @return MenuSys (+0xA4)
 */
cMenuSys* cGame::getMenuSys()
{
    return MenuSys;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getAI);
#ifdef SKIP_ASM
/**
 * Returns the game's AI (AI).
 *
 * @return AI (+0xC)
 */
cAI* cGame::getAI()
{
    return AI;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getUI);
#ifdef SKIP_ASM
/**
 * Returns the game's UI engine (UI).
 *
 * @return UI (+0x48)
 */
cUIEngine* cGame::getUI()
{
    return UI;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getReplay);
#ifdef SKIP_ASM
/**
 * Returns the game's replay (Replay).
 *
 * @return Replay (+0x28)
 */
cReplay* cGame::getReplay()
{
    return Replay;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getFXLoader);
#ifdef SKIP_ASM
/**
 * Returns the game's effects loader (FXLoader).
 *
 * @return FXLoader (+0x2C)
 */
cFXLoader* cGame::getFXLoader()
{
    return FXLoader;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getSurfPropCache);
#ifdef SKIP_ASM
/**
 * Returns the game's surface property cache (SurfPropCache).
 *
 * @return SurfPropCache (+0x44)
 */
cSurfPropCache* cGame::getSurfPropCache()
{
    return SurfPropCache;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getWorldSound);
#ifdef SKIP_ASM
/**
 * Returns the game's world sound (WorldSound).
 *
 * @return WorldSound (+0x4C)
 */
cWorldSound* cGame::getWorldSound()
{
    return WorldSound;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getAIVisualEffectsObjNode);
#ifdef SKIP_ASM
/**
 * Returns the game's AI visual-effects object node (AIVisualEffectsMan).
 *
 * @return AIVisualEffectsMan (+0x50)
 */
cAIVisualEffectsObjNode* cGame::getAIVisualEffectsObjNode()
{
    return AIVisualEffectsMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getVisualEffectsObjNode);
#ifdef SKIP_ASM
/**
 * Returns the game's visual-effects object node (VisualEffectsMan).
 *
 * @return VisualEffectsMan (+0x54)
 */
cVisualEffectsObjNode* cGame::getVisualEffectsObjNode()
{
    return VisualEffectsMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCutSceneTransitionman);
#ifdef SKIP_ASM
/**
 * Returns the game's cut-scene transition manager (CutSceneTransitionMan).
 *
 * @return CutSceneTransitionMan (+0x64)
 */
cCutSceneTransitionMan* cGame::getCutSceneTransitionman()
{
    return CutSceneTransitionMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getFlagManager);
#ifdef SKIP_ASM
/**
 * Returns the game's flag manager (FlagManager).
 *
 * @return FlagManager (+0x70)
 */
cFlagManager* cGame::getFlagManager()
{
    return FlagManager;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getSnowFall);
#ifdef SKIP_ASM
/**
 * Returns the game's snowfall effect (SnowFall).
 *
 * @return SnowFall (+0x74)
 */
cSnowFall* cGame::getSnowFall()
{
    return SnowFall;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getPlaybackMan);
#ifdef SKIP_ASM
/**
 * Returns the game's replay playback manager (PlaybackMan).
 *
 * @return PlaybackMan (+0x34)
 */
cPlaybackMan* cGame::getPlaybackMan()
{
    return PlaybackMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getSectionMan);
#ifdef SKIP_ASM
/**
 * Returns the game's section manager (SectionMan).
 *
 * @return SectionMan (+0x78)
 */
cSectionMan* cGame::getSectionMan()
{
    return SectionMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getInputSync);
#ifdef SKIP_ASM
/**
 * Returns the game's input synchroniser (InputSync).
 *
 * @return InputSync (+0x7C)
 */
cInputSync* cGame::getInputSync()
{
    return InputSync;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getSkyBox);
#ifdef SKIP_ASM
/**
 * Returns the game's sky box (SkyBox).
 *
 * @return SkyBox (+0x14)
 */
cSkyBox* cGame::getSkyBox()
{
    return SkyBox;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCrowdMan2d);
#ifdef SKIP_ASM
/**
 * Returns the game's 2D crowd manager (CrowdMan2d).
 *
 * @return CrowdMan2d (+0x38)
 */
cCrowdMan2d* cGame::getCrowdMan2d() const
{
    return CrowdMan2d;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCrowdMan3d);
#ifdef SKIP_ASM
/**
 * Returns the game's 3D crowd manager (CrowdMan3d).
 *
 * @return CrowdMan3d (+0x3C)
 */
cCrowdMan3d* cGame::getCrowdMan3d() const
{
    return CrowdMan3d;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getMultiParticleMan);
#ifdef SKIP_ASM
/**
 * Returns the game's multi-particle manager (MultiParticleMan).
 *
 * @return MultiParticleMan (+0x40)
 */
cMultiParticleMan* cGame::getMultiParticleMan() const
{
    return MultiParticleMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getInstanceMan);
#ifdef SKIP_ASM
/**
 * Returns the game's instance manager (InstanceMan).
 *
 * @return InstanceMan (+0x88)
 */
cInstanceMan* cGame::getInstanceMan() const
{
    return InstanceMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getOcclusionMan);
#ifdef SKIP_ASM
/**
 * Returns the game's occlusion manager (OcclusionMan).
 *
 * @return OcclusionMan (+0x8C)
 */
cOcclusionMan* cGame::getOcclusionMan() const
{
    return OcclusionMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getWorldLightMan);
#ifdef SKIP_ASM
/**
 * Returns the game's world light manager (WorldLightMan).
 *
 * @return WorldLightMan (+0x90)
 */
cWorldLightMan* cGame::getWorldLightMan() const
{
    return WorldLightMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getLoadIndicator);
#ifdef SKIP_ASM
/**
 * Returns the game's load indicator (LoadIndicator).
 *
 * @return LoadIndicator (+0x94)
 */
cBXLoadIndicator* cGame::getLoadIndicator() const
{
    return LoadIndicator;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getControllerUnplugged);
#ifdef SKIP_ASM
/**
 * Returns the game's controller-unplugged flag (ControllerUnplugged).
 *
 * @return ControllerUnplugged (+0x224)
 */
int cGame::getControllerUnplugged()
{
    return (ControllerUnplugged);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getViewMan);
#ifdef SKIP_ASM
/**
 * Returns the game's game view manager (ViewMan).
 *
 * @return ViewMan (+0x84)
 */
cGameViewMan* cGame::getViewMan()
{
    return ViewMan;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getGameView);
#ifdef SKIP_ASM
/**
 * Returns one camera view from the game's view manager (ViewMan): the camera pointer at +0x4 + 4 * @p index of it.
 *
 * @param index  the view number (not range-checked)
 * @return the view's camera
 */
int cGame::getGameView(unsigned int index)
{
    return *(int *)((char *)((int)ViewMan) + (index << 2) + 4);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getNumGameView);
#ifdef SKIP_ASM
/**
 * Returns the number of camera views in the game's view manager (ViewMan +0x10).
 *
 * @return the view count
 */
int cGame::getNumGameView()
{
    return ((int)ViewMan->m_uiNumView);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCurrentRenderView);
#ifdef SKIP_ASM
/**
 * Returns the camera of the view being rendered: ViewMan's camera indexed by its current view number (+0x14).
 *
 * @return the current render view's camera
 */
int cGame::getCurrentRenderView()
{
    cGameViewMan* list = ViewMan;
    return (int)list->PlayerCamera[(int)list->m_uiCurrentView];
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_getCurrentRenderViewNum);
#ifdef SKIP_ASM
/**
 * Returns the number of the view being rendered (ViewMan +0x14).
 *
 * @return the current render view number
 */
int cGame::getCurrentRenderViewNum()
{
    return ((int)ViewMan->m_uiCurrentView);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_19cGenericStreamPause);
#ifdef SKIP_ASM
/**
 * Destroys the game's stream-pause object. The body is empty: the inline ~cStreamPause stores cStreamPause_vtbl.
 *
 * Slot 1 of cGenericStreamPause_vtbl, the class cStreamPause::construct creates ("GenericStreamPause"); cGame::purge
 * deletes the object through it.
 */
cGenericStreamPause::~cGenericStreamPause()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGenericStreamPause_StreamFocusRender);
#ifdef SKIP_ASM
/**
 * Reports the stream focus as rendered exactly when the stream is ready: returns @p bStreamReady unchanged.
 *
 * Slot 2 of cGenericStreamPause_vtbl; cGame::render draws the frame only when it returns true.
 *
 * @param bStreamReady  whether the stream is ready
 * @return @p bStreamReady
 */
bool cGenericStreamPause::StreamFocusRender(bool bStreamReady)
{
    return bStreamReady;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGenericStreamPause_Flush__FPv);
#ifdef SKIP_ASM
/**
 * The generic stream pause always reports the flush as done.
 *
 * Slot 3 of cGenericStreamPause_vtbl; cGame::loseFocus gives up focus only when it returns true.
 *
 * @return true
 */
bool cGenericStreamPause::Flush()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cInput_setPad__FPvi);
#ifdef SKIP_ASM
/**
 * Sets an input's pad (+0x0).
 *
 * The cInput constructor (cSSXApp::initload, cInputSync_createlocalinput / createremoteinput) and
 * cPlaybackMan::cPlaybackMan call it on new 8-byte "cInput" objects with a 0x2A4-byte "cInputPad" block.
 *
 * @param inputPad  the pad
 */
void cInput::setPad(cInputPad* inputPad)
{
    Pad = inputPad;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cInput_setMap__FPvi);
#ifdef SKIP_ASM
/**
 * Sets an input's input map (+0x4).
 *
 * Called right after cInput::setPad on the same new "cInput" objects.
 *
 * @param map  the input map
 */
void cInput::setMap(cInputMap* map)
{
    Map = map;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_21cVisualEffectsObjNode);
#ifdef SKIP_ASM
/**
 * Destroys the visual-effects object node: deletes the cVisualEffectsMan it owns (VisualEffectsMan, through its virtual
 * destructor) when there is one; the cObjNode part does the rest and frees it when asked.
 */
cVisualEffectsObjNode::~cVisualEffectsObjNode()
{
    delete VisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cVisualEffectsObjNode_update);
#ifdef SKIP_ASM
/**
 * Updates the visual-effects object node: calls the owned cVisualEffectsMan's (+0x10) update (virtual slot 2).
 *
 * Slot +0x14 (update) of cVisualEffectsObjNode_vtbl.
 */
void cVisualEffectsObjNode::update()
{
    VisualEffectsMan->update();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cVisualEffectsObjNode_render);
#ifdef SKIP_ASM
/**
 * Renders the visual-effects object node: calls the owned cVisualEffectsMan's (+0x10) render (virtual slot 3).
 *
 * Slot +0x24 (render) of cVisualEffectsObjNode_vtbl.
 */
void cVisualEffectsObjNode::render()
{
    VisualEffectsMan->render();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_cGameModeHandler);
#ifdef SKIP_ASM
/**
 * Constructs a game mode handler: installs the base handler vtable cGameModeHandler_vtbl.
 *
 * cGameModeHandler_vtbl's slots are the base cGameModeHandler methods (cGameModeHandler_purge, cleanRiderRanksPoints,
 * cleanRiderRanksTime and the stubs after cGameModeHandler_setManager).
 *
 * @param handler  the handler
 * @return @p handler
 */
extern "C" int **cGameModeHandler_cGameModeHandler(int **handler) {
    new (handler) cGameModeHandler;
    return handler;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler__cGameModeHandler);
#ifdef SKIP_ASM
/**
 * Destroys a game mode handler: resets the vtable to the base handler vtable cGameModeHandler_vtbl and frees the object when
 * asked.
 *
 * It is the destructor slot of cGameModeHandler_vtbl itself.
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void cGameModeHandler__cGameModeHandler(cGameModeHandler* self, int flags)
{
    self->cGameModeHandler::~cGameModeHandler();
    if (flags & 1) {
        operator_delete(((int*)self));
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_setManager);
#ifdef SKIP_ASM
/**
 * Sets the game mode manager that every game mode handler uses (the static cGameModeHandler_pManager).
 *
 * @param gameModeMan  the cGameModeMan (passed as an int)
 */
extern "C" void cGameModeHandler_setManager(int gameModeMan) {
    cGameModeHandler_pManager = (cGameModeMan*)(gameModeMan);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_init__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game mode handler's init.
 *
 * Slot +0x14 of the base handler vtable cGameModeHandler_vtbl; the event handlers override it with their heat set-up (for example
 * cGMBigAirHandler_init, cGMRaceHandler_init).
 */
void cGameModeHandler::init()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_riderCheckpointHit__FPv);
#ifdef SKIP_ASM
/**
 * Returns true: the base game mode handler's checkpoint handler accepts every checkpoint.
 *
 * Slot +0x34 of the base handler vtable cGameModeHandler_vtbl (and of the handlers that keep it); the overrides (for example
 * cGMBigAirHandler_riderCheckpointHit) take the rider and the seconds added.
 *
 * @return true
 */
bool cGameModeHandler::riderCheckpointHit(int, int)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_riderGateHit__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game mode handler's gate handler.
 *
 * Slot +0x3C of the base handler vtable cGameModeHandler_vtbl and of most event handlers.
 */
void cGameModeHandler::riderGateHit(int, int)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_raceFinish__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game mode handler's race-finish handler.
 *
 * Slot +0x44 of the base handler vtable cGameModeHandler_vtbl; the event handlers override it to record a rider's result (for
 * example cGMBigAirHandler_raceFinish, cGMRaceHandler_raceFinish).
 */
void cGameModeHandler::raceFinish(int)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_getHeatScore__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the base game mode handler has no heat scores.
 *
 * Slot +0x4C of the base handler vtable cGameModeHandler_vtbl; cGMBigAirHandler_getHeatScore overrides it for the scored event.
 *
 * @return 0
 */
unsigned int cGameModeHandler::getHeatScore(int, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game mode handler saves nothing into a replay frame.
 *
 * Slot +0x54 of the base handler vtable cGameModeHandler_vtbl; cGMBigAirHandler_writeToReplayFrame overrides it for the scored event.
 */
void cGameModeHandler::writeToReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeHandler_readFromReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base game mode handler restores nothing from a replay frame.
 *
 * Slot +0x5C of the base handler vtable cGameModeHandler_vtbl; cGMBigAirHandler_readFromReplayFrame overrides it for the scored event.
 */
void cGameModeHandler::readFromReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cGMBigAirHandler);
#ifdef SKIP_ASM
/**
 * Destroys the scored three-heat event handler (handler 0); it owns nothing, so this only frees the object when
 * asked.
 */
cGMBigAirHandler::~cGMBigAirHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_14cGMRaceHandler);
#ifdef SKIP_ASM
/**
 * Destroys the three-heat race event handler (handler 1); it owns nothing, so this only frees the object when asked.
 */
cGMRaceHandler::~cGMRaceHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cGMMPRaceHandler);
#ifdef SKIP_ASM
/**
 * Destroys the multiplayer race handler (handler 8); it owns nothing, so this only frees the object when asked.
 */
cGMMPRaceHandler::~cGMMPRaceHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_17cGMMPSlopeHandler);
#ifdef SKIP_ASM
/**
 * Destroys the multiplayer slope-style handler (handler 9); it owns nothing, so this only frees the object when
 * asked.
 */
cGMMPSlopeHandler::~cGMMPSlopeHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGMMPSlopeHandler_writeToReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: handler 9 (the two-player online event, vtable cGMMPSlopeHandler_vtbl) saves nothing into a replay frame.
 *
 * Slot +0x54 (writeToReplayFrame) of cGMMPSlopeHandler_vtbl.
 */
void cGMMPSlopeHandler::writeToReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGMMPSlopeHandler_readFromReplayFrame__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: handler 9 (the two-player online event, vtable cGMMPSlopeHandler_vtbl) restores nothing from a replay frame.
 *
 * Slot +0x5C (readFromReplayFrame) of cGMMPSlopeHandler_vtbl.
 */
void cGMMPSlopeHandler::readFromReplayFrame(cReplayFramePtr*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_18cGMFreerideHandler);
#ifdef SKIP_ASM
/**
 * Destroys the freeride handler (handler 2); it owns nothing, so this only frees the object when asked.
 */
cGMFreerideHandler::~cGMFreerideHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_14cGMTimeHandler);
#ifdef SKIP_ASM
/**
 * Destroys the time peak challenge handler (handler 4); it owns nothing, so this only frees the object when asked.
 */
cGMTimeHandler::~cGMTimeHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_19cGMRivalTimeHandler);
#ifdef SKIP_ASM
/**
 * Destroys the head-to-head event handler (handler 5); it owns nothing, so this only frees the object when asked.
 */
cGMRivalTimeHandler::~cGMRivalTimeHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_20cGMRivalPointHandler);
#ifdef SKIP_ASM
/**
 * Destroys the head-to-head scored event handler (handler 6); it owns nothing, so this only frees the object when
 * asked.
 */
cGMRivalPointHandler::~cGMRivalPointHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_15cGMPointHandler);
#ifdef SKIP_ASM
/**
 * Destroys the points peak challenge handler (handler 7); it owns nothing, so this only frees the object when asked.
 */
cGMPointHandler::~cGMPointHandler()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGMDebugHandler__cGMDebugHandler);
#ifdef SKIP_ASM
/**
 * Destroys the single-heat random line-up handler: resets the vtable to the base handler vtable cGameModeHandler_vtbl and frees
 * the object when asked.
 *
 * Its vtable starts at cMCOverlayManager_vtbl + 0x20 (0x0047CBF8; the label covers both tables), with init
 * cGMDebugHandler_init.
 *
 * @param flags  destructor flags; bit 0 frees the memory with operator_delete()
 */
extern "C" void cGMDebugHandler__cGMDebugHandler(int* self, int flags)
{
    ((cGameModeHandler*)self)->cGameModeHandler::~cGameModeHandler();
    if (flags & 1) {
        operator_delete(self);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_getMemCard);
#ifdef SKIP_ASM
/**
 * Returns the memory-card overlay manager's card interface (mpMemCard).
 *
 * @return mpMemCard (+0x434)
 */
cMemCard* cMCOverlayManager::getMemCard() const
{
    return mpMemCard;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_GetState);
#ifdef SKIP_ASM
/**
 * Returns the memory-card overlay manager's current state (mState).
 *
 * @return mState (+0x130)
 */
int cMCOverlayManager::GetState()
{
    return (mState);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_isInSaveOperation);
#ifdef SKIP_ASM
/**
 * Returns whether the overlay manager is running a save (mSave).
 *
 * @return mSave (+0xBC)
 */
int cMCOverlayManager::isInSaveOperation()
{
    return (mSave);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_isInDeleteOperation);
#ifdef SKIP_ASM
/**
 * Returns whether the overlay manager is running a delete (mDelete).
 *
 * @return mDelete (+0xC0)
 */
int cMCOverlayManager::isInDeleteOperation()
{
    return (mDelete);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_isInLoadOperation);
#ifdef SKIP_ASM
/**
 * Calls the overlay manager's callbackIsLoadPressed (+0x78).
 *
 * Declared void here, but the callback's result is left in the return register.
 *
 */
void cMCOverlayManager::isInLoadOperation()
{
    (callbackIsLoadPressed)();
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_isCardStatusErrorUnacknowledged);
#ifdef SKIP_ASM
/**
 * Returns whether a card status error is pending acknowledgement.
 *
 * @return 1 when mCurrDeviceStateAck (+0x440) is clear and mCurrDeviceStateLast (+0x43C) is non-zero, else 0
 */
int cMCOverlayManager::isCardStatusErrorUnacknowledged()
{
    int var_3;

    var_3 = 0;
    if (mCurrDeviceStateAck == 0) {
        var_3 = mCurrDeviceStateLast != 0;
    }
    return var_3;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_hasCardStatusError);
#ifdef SKIP_ASM
/**
 * Returns whether the last card status is an error (mCurrDeviceStateLast is non-zero).
 *
 * @return true when mCurrDeviceStateLast (+0x43C) is non-zero
 */
bool cMCOverlayManager::hasCardStatusError()
{
    return (mCurrDeviceStateLast) != 0;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_getCardLastState);
#ifdef SKIP_ASM
/**
 * Returns the last card status word (mCurrDeviceStateLast; bits: 4 full, 8 no card, 0x10 unformatted).
 *
 * @return mCurrDeviceStateLast (+0x43C)
 */
int cMCOverlayManager::getCardLastState()
{
    return (mCurrDeviceStateLast);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_forceCardStatusAck);
#ifdef SKIP_ASM
/**
 * Acknowledges the current card status: sets mCurrDeviceStateAck (+0x440) to 1.
 *
 */
void cMCOverlayManager::forceCardStatusAck()
{
    mCurrDeviceStateAck = 1;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_getFirstCorruptFile);
#ifdef SKIP_ASM
/**
 * Returns the first corrupt file's index, from bits 5..8 of mCurrDeviceStateLast (+0x43C), minus 1.
 *
 * @return the 4-bit field minus 1 (-1 when it is 0)
 */
int cMCOverlayManager::getFirstCorruptFile()
{
    return (((unsigned int) ((unsigned int)mCurrDeviceStateLast) >> 5) & 0xF) - 1;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_setNewFileName);
#ifdef SKIP_ASM
extern "C" unsigned short* strcpy1(unsigned short* dst, unsigned short* src);

/**
 * Copies a 16-bit string into the new file name (mNewFileName, +0x276) with strcpy1.
 *
 * @param name  the new file name (16-bit characters)
 */
void cMCOverlayManager::setNewFileName(unsigned short* name)
{
    strcpy1(mNewFileName, name);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_setNewFileName1);
#ifdef SKIP_ASM
/**
 * Converts an 8-bit string into the new file name (mNewFileName, +0x276) with strcpy3.
 *
 * @param name  the new file name (8-bit characters)
 */
void cMCOverlayManager::setNewFileName1(char* name)
{
    strcpy3(mNewFileName, name);
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_getNewFileName);
#ifdef SKIP_ASM
/**
 * Returns the overlay manager's new file name (mNewFileName, a 16-bit string).
 *
 * @param overlayManager  the cMCOverlayManager (taken as an int)
 * @return @p overlayManager + 0x276
 */
extern "C" int cMCOverlayManager_getNewFileName(int overlayManager) {
    return overlayManager + 630;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_PollForFullCard);
#ifdef SKIP_ASM
/**
 * Sets whether the overlay manager polls for a full card (mPollForFullCard, +0x11C).
 *
 * @param pollFullCard  non-zero to poll
 */
void cMCOverlayManager::PollForFullCard(bool pollFullCard)
{
    mPollForFullCard = pollFullCard;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_PollForUnformatted);
#ifdef SKIP_ASM
/**
 * Sets whether the overlay manager polls for an unformatted card (mPollForUnformatted, +0x120).
 *
 * @param pollUnformatted  non-zero to poll
 */
void cMCOverlayManager::PollForUnformatted(int pollUnformatted)
{
    mPollForUnformatted = pollUnformatted;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_PollForNoCard);
#ifdef SKIP_ASM
/**
 * Sets whether the overlay manager polls for a missing card (mPollForNoCard, +0x124).
 *
 * @param pollNoCard  non-zero to poll
 */
void cMCOverlayManager::PollForNoCard(int pollNoCard)
{
    mPollForNoCard = pollNoCard;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_ShowCardChangeNotify);
#ifdef SKIP_ASM
/**
 * Sets whether the overlay manager shows the card-changed notice (mShowCardChangeNotify, +0x128).
 *
 * @param showCardChange  non-zero to show it
 */
void cMCOverlayManager::ShowCardChangeNotify(int showCardChange)
{
    mShowCardChangeNotify = showCardChange;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_RetryToInit);
#ifdef SKIP_ASM
/**
 * Sets the overlay manager's retry-to-init flag (mRetryToInit, +0x12C).
 *
 * @param retryToInit  the new flag value
 */
void cMCOverlayManager::RetryToInit(int retryToInit)
{
    mRetryToInit = retryToInit;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_CallbackMemcard__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the default for the overlay manager's void callbacks.
 *
 * cMCOverlayManager_cMCOverlayManager stores it in every void callback slot until the front end plugs in its own.
 */
void cMCOverlayManager::CallbackMemcard()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_CallbackFalse__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: a default for the overlay manager's bool callbacks.
 *
 * cMCOverlayManager_cMCOverlayManager stores it in callback slots such as callbackReadEnd.
 *
 * @return 0
 */
int cMCOverlayManager::CallbackFalse()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_CallbackTrue__FPv);
#ifdef SKIP_ASM
/**
 * Returns 1: a default for the overlay manager's bool callbacks.
 *
 * cMCOverlayManager_cMCOverlayManager stores it in callback slots such as callbackDeleteDone and callbackDeleteFailed.
 *
 * @return 1
 */
int cMCOverlayManager::CallbackTrue()
{
    return 0x1;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cMCOverlayManager_Callbackpdate__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the default for the overlay manager's progress callbacks (callbackWriteUpdate, callbackReadUpdate).
 *
 * @return 0
 */
int cMCOverlayManager::Callbackpdate()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameComm_stopSyncInput__FPv);
#ifdef SKIP_ASM
/**
 * Stops exchanging input with the peer: clears the game comm's mSyncInput (+0x40).
 *
 * cGFFinishlineState_gainFocus calls it on cGameComm_mGameComm before the race-end flow.
 */
void cGameComm::stopSyncInput()
{
    mSyncInput = 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateStreamFocus);
#ifdef SKIP_ASM
/**
 * Refreshes the views' stream focus and reports whether the stream is ready.
 *
 * Calls cGameViewMan_updateStreamFocus on ViewMan (+0x84). When IsStreamPaused (+0x9C) is already set it returns false;
 * otherwise, when cGameViewMan_isStreamReady says the stream is not ready, it sets IsStreamPaused and m_bFlushStreamer
 * (+0xA0) and returns false.
 *
 * @return true when the stream is ready and not paused
 */
bool cGame::updateStreamFocus()
{
    ViewMan->updateStreamFocus();
    if (IsStreamPaused != 0) {
        return false;
    }
    if (ViewMan->isStreamReady() == 0) {
        IsStreamPaused = 1;
        m_bFlushStreamer = 1;
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_23cAIVisualEffectsObjNode);
#ifdef SKIP_ASM
/**
 * Destroys the AI visual-effects object node: deletes the cAIVisualEffectsMan it owns (AIVisualEffectsMan, through its
 * virtual destructor: slot 1, vptr at +0x4, flags 3) when there is one; the cObjNode part does the rest and frees it
 * when asked.
 */
cAIVisualEffectsObjNode::~cAIVisualEffectsObjNode()
{
    delete AIVisualEffectsMan;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cAIVisualEffectsObjNode_update);
#ifdef SKIP_ASM
/**
 * Updates the AI visual-effects object node: calls the owned cAIVisualEffectsMan's (+0x10) virtual slot 2 (vptr at
 * +0x4).
 *
 * Slot +0x14 (update) of cAIVisualEffectsObjNode_vtbl.
 */
void cAIVisualEffectsObjNode::update()
{
    AIVisualEffectsMan->update();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cAIVisualEffectsObjNode_render);
#ifdef SKIP_ASM
/**
 * Renders the AI visual-effects object node: calls the owned cAIVisualEffectsMan's (+0x10) virtual slot 3 (vptr at
 * +0x4).
 *
 * Slot +0x24 (render) of cAIVisualEffectsObjNode_vtbl.
 */
void cAIVisualEffectsObjNode::render()
{
    AIVisualEffectsMan->render();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cSSXStatsObjNode);
#ifdef SKIP_ASM
/**
 * Destroys the stats object node: frees the stats manager it holds (SSXStatsMan, with operator delete: no destructor
 * runs on it); the cObjNode part does the rest and frees it when asked.
 */
cSSXStatsObjNode::~cSSXStatsObjNode()
{
    operator_delete((int*)SSXStatsMan);
}
#endif


//100%
INCLUDE_ASM("main/all_in_one_main", cSSXStatsObjNode_update);
#ifdef SKIP_ASM
/**
 * Updates the stats node by calling cSSXStatsMan_update() on the object it holds (+0x10); that function is empty.
 */
void cSSXStatsObjNode::update()
{
    cSSXStatsMan_update(SSXStatsMan);
}
#endif


//100%
INCLUDE_ASM("main/all_in_one_main", cSSXStatsObjNode_render);
#ifdef SKIP_ASM
/**
 * Renders the stats node by calling cSSXStatsMan_render() on the object it holds (+0x10); that function is empty.
 */
void cSSXStatsObjNode::render()
{
    cSSXStatsMan_render(SSXStatsMan);
}
#endif

extern "C" void* cUIState__cUIState(void* self) __asm__("_$_8cUIState");

//100%
INCLUDE_ASM("main/all_in_one_main", func_00244A38);
#ifdef SKIP_ASM
/**
 * Does nothing (empty body; no callers or vtable references).
 */
extern "C" void func_00244A38(void) {

}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateStreamLoading);
#ifdef SKIP_ASM
extern "C" void cWorldCache_flushInActivePages(void *);

/**
 * Updates world streaming for one frame and reports whether the game may run normally.
 *
 * When cGameViewMan_isStreamReady(ViewMan) fails or the section manager's m_bStreamReady (SectionMan +0x1D0) is clear,
 * the game waits on the stream: the streamer's bandwidth limit (world cache +0x3D4) is lifted, cWorld_update and
 * cGameViewMan_updateAll run (plus cGame_updateState and cSectionMan_update when m_bStreamReady is clear),
 * IsStreamPaused (+0x9C) is set and, the first time the views are not ready, m_bFlushStreamer (+0xA0) too; a pending
 * flush calls GrMan->FlushRenderer() (virtual slot 19), cGameViewMan_updateStreamFocus and
 * cWorldCache_flushInActivePages, then clears the flag. Otherwise the bandwidth limit goes back on, both flags are
 * cleared and cWorld_update and cSectionMan_update run. cGame_update has the same code inline.
 *
 * @return false while waiting on the stream, true when the game can update
 */
bool cGame::updateStreamLoading()
{
    if ((ViewMan->isStreamReady() == 0) || (SectionMan->m_bStreamReady == 0)) {
        *(int *)(*(char**)World + 0x3D4) = 0;
        World->update();
        ViewMan->updateAll();
        if (SectionMan->m_bStreamReady == 0) {
            updateState();
            SectionMan->update();
        }
        if ((IsStreamPaused == 0) && (ViewMan->isStreamReady() == 0)) {
            m_bFlushStreamer = 1;
        }
        IsStreamPaused = 1;
        if (m_bFlushStreamer != 0) {
            GrMan->FlushRenderer();
            ViewMan->updateStreamFocus();
            cWorldCache_flushInActivePages(*(void**)World);
            m_bFlushStreamer = 0;
        }
        return false;
    }
    *(int *)(*(char**)World + 0x3D4) = 1;
    IsStreamPaused = 0;
    m_bFlushStreamer = 0;
    World->update();
    SectionMan->update();
    return true;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateUI);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cGame_activatePauseMenu(char* self, int a);
int cOVStateManager_pauseOverlayActive_view(void) __asm__("cOVStateManager_pauseOverlayActive");
extern void* PadCache_view __asm__("PadCache");
// Pending script pause request; 0xFFFFFFFF = none (the store is lui/ori, so the global is unsigned).
extern unsigned int cOVState_MESSAGECENTER_openRequest_4B48 __asm__("cOVState_MESSAGECENTER_openRequest");





struct sStateStack_4B48 {
    void* top;
};

extern "C" int cUIStateStack_findState(sStateStack_4B48* p, int hash);



static inline bool racing_4B48(int s)
{
    return s != 0 && s < 10;
}

static inline bool pending_4B48()
{
    return cOVState_MESSAGECENTER_openRequest_4B48 != 0xFFFFFFFF;
}

static inline bool playing_4B48(char* pb)
{
    return *(int*)(pb + 0x70) == 1;
}

/**
 * Runs the in-game UI for one frame (overlays, script messages, pause requests) and decides whether the race updates.
 *
 * Calls cOVStateManager_update. While MenuSys (+0xA4) is not active, the next message of the world script manager's
 * queue is handled: kMissionCmd_MenuStart opens overlay 29 and pushes pause owner 3 (cPauseState_FlagsTable[3]) with an
 * icon sound; kMissionCmd_MenuFail runs cWScriptMan_doMissionCmd(..., kMissionCmd_Fail, ...) and either opens overlay
 * 0x1E with pause owner 3 (when the UI has no "fail" state) or pops the message. A pending script pause request
 * (cOVState_MESSAGECENTER_openRequest not 0xFFFFFFFF) opens overlay 34 with pause owner 0xC and clears the request. An active MenuSys is
 * updated (cMenuSys_input). When cGame_activatePauseMenu allows it, no replay mode 1..9 is set and no playback is
 * running, cOVStateManager_allowPauseMenu opens the pause menu: pause owner 2, the UI's virtual slot 44 with PauseOwner
 * (+0x228), audio paused. Otherwise cUIEngine_update(UI), cOVStateManager_pauseOverlayActive and cPlaybackMan_update
 * run. Each pause push writes cPauseState_Stack[++cPauseState_StackIdx] and cPauseState_Flags.
 *
 * @return true when the race should update this frame (no menu, no new pause, not just unpaused), else false
 */
// Handles script messages and pause requests; returns true when the race should run this frame.
bool cGame::updateUI()
{
    cOVStateManager_update();
    if (MenuSys->isActive() == 0) {
        cWScriptMan* sm = WScriptMan;
        tMissionMenuQueue* msgQueue = &sm->MissionMenuQueue;
        // cWScriptMan::isMenuQueueReady, inline here
        if (sm->MissionMenuQueue.Current != sm->MissionMenuQueue.Next) {
            tMissionMenuQueueEntry* msg = msgQueue->getEntry();
            if (msg->Cmd == kMissionCmd_MenuStart) {
                cOVStateManager_triggerOverlay(29);
                cPauseState_Stack[++cPauseState_StackIdx] = 3;
                cPauseState_Flags = cPauseState_FlagsTable[3];
                cAudioInterface_bxAudio()->PlayIconSound(keIcon_Mission, 0, 1.0f);
                return false;
            }
            if (msg->Cmd == kMissionCmd_MenuFail) {
                WScriptMan->doMissionCmd(msg->MissionId, kMissionCmd_Fail, msg->Being);
                if (cUIStateStack_findState(&(*(sStateStack_4B48*)&UI->mStateStack),
                        GetHashValue32("90bc_fail")) == 0) {
                    cOVStateManager_triggerOverlay(0x1E);
                    cPauseState_Stack[++cPauseState_StackIdx] = 3;
                    cPauseState_Flags = cPauseState_FlagsTable[3];
                    UI->update();
                } else {
                    cWScriptMan::TheWScriptMan->MissionMenuQueue.getNextEntry();   // popMenuQueueEntry, inline
                }
                return false;
            }
        }
    }
    if (pending_4B48()) {
        cOVStateManager_triggerOverlay(34);
        cPauseState_Stack[++cPauseState_StackIdx] = 0xC;
        cPauseState_Flags = cPauseState_FlagsTable[12];
        cOVState_MESSAGECENTER_openRequest_4B48 = 0xFFFFFFFF;
        cAudioInterface_bxAudio()->StopRiderLoops();
        return false;
    }
    if (MenuSys->isActive() != 0) {
        UI->update();
        MenuSys->input();
        return false;
    }
    if (cGame_activatePauseMenu((char*)this, 0) != 0 && !racing_4B48(*((int*)Replay))
        && !playing_4B48(((char*)PlaybackMan)) && cOVStateManager_allowPauseMenu() != 0) {
        ((cPadCache*)PadCache_view)->clearAllVibrations();
        cOVStateManager_triggerPauseMenu();
        cPauseState_Stack[++cPauseState_StackIdx] = 2;
        cPauseState_Flags = cPauseState_FlagsTable[2];
        UI->mpInput->setPadNum(*(unsigned char*)&PauseOwner);
        cAudioInterface_bxAudio()->PauseAudio();
        cAudioInterface_bxAudio()->PlayPauseSound();
        return false;
    }
    int wasPaused = cPauseState_Flags & 1;
    UI->update();
    if (cOVStateManager_pauseOverlayActive_view() != 0) {
        return false;
    }
    PlaybackMan->update();
    if (MenuSys->isActive() != 0) {
        return false;
    }
    if (wasPaused && (cPauseState_Flags & 1) == 0) {
        return false;
    }
    return true;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateAI);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cPlaybackMan_isPauseAI(int);
extern "C" void cWScriptMan_update(int);
extern "C" void cCrowdMan2d_update(int);
extern "C" void cCrowdMan3d_update(int);
extern "C" void cMultiParticleMan_update(int);
extern "C" void cWorldSound_TriggerWorldAudio(int, int, int);
extern char gBucketMan[8];
struct sList_244E60 { int pad0; int items[3]; unsigned int count; };

/**
 * Updates the game simulation for one frame: game state, replay, scripts, AI, update buckets and views.
 *
 * When InputSync (+0x7C) is null or cInputSync_aiinputready accepts: cGame_updateState (merging bucket 1 in
 * kGFSM_Gate), cReplay_update unless paused (cPauseState_Flags bit 0), and ScriptEngine's virtual slot 5 unless the
 * replay pauses the AI or flag 8 is set. The AI step is skipped while paused, while the replay or the playback manager
 * pauses the AI or when cInputSync_aiupdate fails; otherwise it updates gBucketMan buckets 1 (unless flag 2), 5 and 6,
 * applies bucket 1, calls the AI's virtual slot 3 (vptr at +0xCC), updates buckets 2 (unless flag 0x10) and 3 (unless
 * flag 4), WScriptMan, both crowd managers and MultiParticleMan, and merges bucket 1. Skipped, only buckets 5 and 3
 * run. Then bucket 4, cGameViewMan_updateAll (except in replay mode 3), mUpdateTick (+0xAC) is counted and
 * cWorldSound_TriggerWorldAudio runs for each view camera (+0x20 of it). cGame_update has the same code inline.
 */
void cGame::updateAI()
{
    cBucketMan* obj;
    int skip;
    if (InputSync == 0 || InputSync->aiinputready() != 0) {
        if (mCurrentStateID == kGFSM_Gate) {
            obj = (cBucketMan*)gBucketMan;
            updateState();
            obj->mergeBucket(1);
        } else {
            obj = (cBucketMan*)gBucketMan;
            updateState();
        }
        if ((cPauseState_Flags & 1) == 0)
            Replay->update();
        if (Replay->isPauseAI() == 0 && (cPauseState_Flags & 8) == 0) {
            ScriptEngine->Update();
        }
    }
    obj = (cBucketMan*)gBucketMan;
    skip = 0;
    if ((cPauseState_Flags & 1) != 0 || Replay->isPauseAI() != 0)
        skip = 1;
    if (skip == 0) {
        if (InputSync == 0 || InputSync->aiupdate() != 0) {
            if (cPlaybackMan_isPauseAI((int)PlaybackMan) != 0)
                goto setskip;
        } else {
            setskip:
            skip = 1;
        }
    }
    if (!skip) {
        if ((cPauseState_Flags & 2) == 0)
            obj->updateBucket(1);
        obj->updateBucket(5);
        obj->updateBucket(6);
        if ((cPauseState_Flags & 2) == 0)
            obj->applyBucket(1);
        AI->update();
        if ((cPauseState_Flags & 0x10) == 0)
            obj->updateBucket(2);
        if ((cPauseState_Flags & 4) == 0)
            obj->updateBucket(3);
        cWScriptMan_update((int)WScriptMan);
        cCrowdMan2d_update((int)CrowdMan2d);
        cCrowdMan3d_update((int)CrowdMan3d);
        cMultiParticleMan_update((int)MultiParticleMan);
        obj->mergeBucket(1);
    } else {
        obj->updateBucket(5);
        if ((cPauseState_Flags & 4) == 0)
            obj->updateBucket(3);
    }
    obj->updateBucket(4);
    {
        int replayMode = *(int*)Replay;
        int ok = replayMode != 0 && replayMode < 10;
        int x3 = replayMode ^ 3;
        if (!ok || x3 != 0)
            ViewMan->updateAll();
    }
    mUpdateTick = mUpdateTick + 1;
    {
        sList_244E60* viewMan = (sList_244E60*)ViewMan;
        if (viewMan->count != 0) {
            unsigned int i = 0;
            do {
                cWorldSound_TriggerWorldAudio((int)WorldSound, ((sList_244E60*)ViewMan)->items[i] + 0x20, i);
                i++;
            } while (i < ((sList_244E60*)(char*)ViewMan)->count);
        }
    }
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_preUpdateOnline);
#ifdef SKIP_ASM
/**
 * Updates online play before the frame: cGameComm_update on cGameComm_mGameComm when one exists.
 */
void cGame::preUpdateOnline() {
    if (cGameComm_mGameComm != 0) {
        cGameComm_mGameComm->update();
    }
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_postUpdateOnline);
#ifdef SKIP_ASM
/**
 * Idles the network connection after the frame: NetConnIdle() when cCommSystem_mCommSystem exists.
 */
void cGame::postUpdateOnline() {
    if (cCommSystem_mCommSystem != 0) {
        NetConnIdle();
    }
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateScreenFade);
#ifdef SKIP_ASM
/**
 * Advances the game's screen fade and reports whether the game may update.
 *
 * Runs its fade's update (cFadeScreen::update, cGame's base). When the application's next module (LoadingModule, its
 * cAppMan base) is set, it sets the fade's ending flag (IsEnding) and returns false. cGame_update has the same code
 * inline.
 *
 * @return true when the game may update, false when it is ending
 */
bool cGame::updateScreenFade()
{
    cFadeScreen::update();
    if (SSXApp->LoadingModule != 0) {
        IsEnding = 1;
        return false;
    }
    return true;
}
#endif
//100%
INCLUDE_ASM("main/all_in_one_main", cGame_updateVibration);
#ifdef SKIP_ASM
/**
 * Calls vibrationUpdate() (virtual slot 19) on each rider in AI's Riders, up to NumberOfRidersAllocated.
 *
 * cGame_update ends its update with the same loop.
 */
void cGame::updateVibration()
{
    int i;
    cRider* obj;

    i = 0;
    if (AI->NumberOfRidersAllocated > 0) {
        do {
            obj = (cRider*)AI->Riders[i];
            i++;
            obj->vibrationUpdate();
        } while (i < AI->NumberOfRidersAllocated);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFEStateProgressive__cFEStateProgressive__FPv);
#ifdef SKIP_ASM
/**
 * Destroys the progressive-scan popup state (vtable cFEStateProgressive_vtbl) through the UI-state base destructor cUIState__cUIState.
 *
 * The destructor flags pass through in the second argument register; unlike the other states here it does not reset its
 * own vtable first.
 *
 * @return cUIState__cUIState's result, passed through
 */
#if RETAIL_VTABLES
void* cFEStateProgressive__cFEStateProgressive(void* self)
{
    return cUIState__cUIState(self);
}
#else
/**
 * Destroys the progressive-scan question: nothing of its own, then the cUIState part.
 */
cFEStateProgressive::~cFEStateProgressive()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFEStateProgressive_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;
extern char str_Do_you_want_to_display_the_game_in_Progr[];

/**
 * Creates the progressive-scan question popup.
 *
 * Adds the "supopup" screen to the UI engine (+0x10) with this state as owner, keeps it at +0x40 and plays its first
 * frame, then sets its "Title" text to "Do you want to display the game in Progr..." (the progressive-scan question).
 * Slot +0x24 (onCreateScreen) of cFEStateProgressive_vtbl.
 */
void cFEStateProgressive::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("supopup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Title"));
    if (text != 0) {
        text->setAsciiString(str_Do_you_want_to_display_the_game_in_Progr);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFEStateProgressive_onWidgetEvent);
#ifdef SKIP_ASM
static inline int isHash_2452D8(int id, char* s)
{
    return id == GetHashValue32(s);
}

/**
 * Handles the progressive-scan popup's answer: pushes a new UI state that records it.
 *
 * Only widget events of type cUIState::kONNEXT with a message count. A new 0x50-byte UI state (cUIState_cUIState on the
 * UI engine, vtable cUIStateDisplayModePopup_vtbl) is pushed on the UI state stack (engine + 0x18) with its flag at +0x48 cleared for
 * "yes" (the message hash at +0x38) or set otherwise; "yes" also calls cGraphicsMan_TheGraphicsMan's vtable slot 8 with
 * 1. Slot +0x9C (onWidgetEvent) of cFEStateProgressive_vtbl.
 *
 * @param msg  the widget event message (ignored when null)
 * @param type  the event type (only cUIState::kONNEXT is handled)
 */
/**
 * Handles the progressive-scan question's answer: pushes a display-mode popup on the UI state stack, set to
 * progressive for "yes" (which also switches the display, SetDTV(1)) and to interlaced otherwise.
 *
 * @param pWidget  the button (ignored when null); its hash name tells the answer
 * @param Event  the widget event (only kONNEXT is handled)
 */
void cFEStateProgressive::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget == 0 || Event != kONNEXT) {
        return;
    }
    if (isHash_2452D8(pWidget->mHashName, "yes")) {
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
INCLUDE_ASM("main/all_in_one_main", cFEStateProgressive_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers the progressive-scan popup's menu query: 257 for cUIMenu::kONNEXT, else 0. Slot +0xA4 (onWidgetMenu) of
 * cFEStateProgressive_vtbl.
 *
 * @param pMenu  the menu widget (unused)
 * @param Event  the menu event
 * @param index  the menu item (unused)
 * @return 257 when @p Event is cUIMenu::kONNEXT, else 0
 */
int cFEStateProgressive::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_14cGameLoadState);
#ifdef SKIP_ASM
/**
 * Destroys the match / event loading state; it owns nothing of its own, so its cUIState part does the work and frees it
 * when asked.
 */
cGameLoadState::~cGameLoadState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Creates the match / event loading screen: "102MPMatch" when newRace.cGamePath is kGAMEPATH_MULTIPLAYER, else
 * "99QPEvent".
 *
 * Fetches the BE interface 0 first (result unused), adds the screen to the UI engine (+0x10) with this state as owner,
 * keeps it at +0x40 and plays its first frame, then fills both players' panels with cGameLoadState_showPlayerStats(self, 0) and (self,
 * 1). Slot +0x24 (onCreateScreen) of cGameLoadState_vtbl.
 */
void cGameLoadState::onCreateScreen()
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cUIEngine* engine = mpEngine;
        cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("102MPMatch"), 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
        }
    } else {
        cUIEngine* engine = mpEngine;
        cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("99QPEvent"), 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
        }
    }
    showPlayerStats(0);
    showPlayerStats(1);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_onGainTransition);
#ifdef SKIP_ASM
extern "C" void sprintf2(char* dst, const char* fmt, ...);

/**
 * Shows the loading percentage on the match / event loading screen and optionally refreshes the player panels.
 *
 * Formats cAppMan_TheAppMan's float at +0x38 as an int with str_pct_3dpct_pct into the text widget hashed from
 * str_pct on the screen at +0x40; with @p refresh set it also runs cGameLoadState_showPlayerStats for players 0 and 1. Slot +0x3C
 * (onGainTransition) of cGameLoadState_vtbl.
 *
 * @param refresh  non-zero to refresh both player panels
 * @return 0
 */
bool cGameLoadState::onGainTransition(bool refresh)
{
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        char buf[208];
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    if (refresh != 0) {
        showPlayerStats(0);
        showPlayerStats(1);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_onWidgetCreate);
#ifdef SKIP_ASM
/**
 * Creates a widget of the match / event loading screen: widgetCreateMultiP() when newRace.cGamePath is
 * kGAMEPATH_MULTIPLAYER, else widgetCreateQP().
 *
 * Fetches the BE interface 0 first (result unused). Slot +0x94 (onWidgetCreate) of cGameLoadState_vtbl.
 *
 * @param widget  the widget being created (passed on)
 */
void cGameLoadState::onWidgetCreate(cUIThing* widget)
{
    cBE::getBE()->getInterface(0);
    bool ok = cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER;
    if (ok) {
        widgetCreateQP(widget);
    } else {
        widgetCreateMultiP(widget);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_22cGameLoadStateOutLodge);
#ifdef SKIP_ASM
/**
 * Destroys the leaving-the-lodge loading state; it owns nothing of its own, so its cUIState part does the work and
 * frees it when asked.
 */
cGameLoadStateOutLodge::~cGameLoadStateOutLodge()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateOutLodge_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Creates the leaving-the-lodge loading screen ("118loadoutlodge"): adds it to the UI engine (+0x10) with this state as
 * owner, keeps it at +0x40 and plays its first frame. Slot +0x24 (onCreateScreen) of cGameLoadStateOutLodge_vtbl.
 */
void cGameLoadStateOutLodge::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("118loadoutlodge"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateOutLodge_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the leaving-the-lodge loading state creates no widgets of its own. Slot +0x94 (onWidgetCreate) of
 * cGameLoadStateOutLodge_vtbl.
 */
void cGameLoadStateOutLodge::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateOutLodge_onGainTransition);
#ifdef SKIP_ASM
/**
 * Shows the loading percentage on the leaving-the-lodge loading screen.
 *
 * Formats cAppMan_TheAppMan's float at +0x38 as an int with str_pct_3dpct_pct into the text widget hashed from
 * str_pct on the screen at +0x40. Slot +0x3C (onGainTransition) of cGameLoadStateOutLodge_vtbl.
 *
 * @return 0
 */
bool cGameLoadStateOutLodge::onGainTransition(bool)
{
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        char buf[208];
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_21cGameLoadStateConquer);
#ifdef SKIP_ASM
/**
 * Destroys the controller-layout loading state; it owns nothing of its own, so its cUIState part does the work and
 * frees it when asked.
 */
cGameLoadStateConquer::~cGameLoadStateConquer()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateConquer_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Creates the controller-layout loading screen ("110ctrl_load") and shows the layout player 1 uses.
 *
 * Adds the screen to the UI engine (+0x10) with this state as owner, keeps it at +0x40 and plays its first frame. Reads
 * the controller mapping of the BE player interface (cBENewPlayerInterface_getControllerMapping(interface 1, 0)) and
 * makes "CtrlPS2_default" and "default_text" visible for mapping 0, "CtrlPS2_pro" and "pro_text" otherwise (widget
 * virtual slot 9). Slot +0x24 (onCreateScreen) of cGameLoadStateConquer_vtbl.
 */
void cGameLoadStateConquer::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* scr = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("110ctrl_load"), 0);
    mpScreen = scr;
    if (scr != 0) {
        scr->playFrame(0, 0);
    }
    char* ctrlDefault = "CtrlPS2_default";
    char* ctrlPro = "CtrlPS2_pro";
    int controlConfig = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getControllerMapping(0);
    cUIThing* widget;
    widget = mpScreen->getObjectByHashName(GetHashValue32(ctrlDefault));
    if (widget != 0) {
        widget->setVisible(controlConfig == 0);
    }
    widget = mpScreen->getObjectByHashName(GetHashValue32("default text"));
    if (widget != 0) {
        widget->setVisible(controlConfig == 0);
    }
    widget = mpScreen->getObjectByHashName(GetHashValue32(ctrlPro));
    if (widget != 0) {
        widget->setVisible(controlConfig != 0);
    }
    widget = mpScreen->getObjectByHashName(GetHashValue32("pro text"));
    if (widget != 0) {
        widget->setVisible(controlConfig != 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateConquer_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the controller-layout loading state creates no widgets of its own. Slot +0x94 (onWidgetCreate) of
 * cGameLoadStateConquer_vtbl.
 */
void cGameLoadStateConquer::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadStateConquer_onGainTransition);
#ifdef SKIP_ASM
/**
 * Shows the loading percentage on the controller-layout loading screen.
 *
 * Formats cAppMan_TheAppMan's float at +0x38 as an int with str_pct_3dpct_pct into the text widget hashed from
 * str_pct on the screen at +0x40. Slot +0x3C (onGainTransition) of cGameLoadStateConquer_vtbl.
 *
 * @return 0
 */
bool cGameLoadStateConquer::onGainTransition(bool)
{
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        char buf[208];
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_16cFELoadHintState);
#ifdef SKIP_ASM
/**
 * Destroys the front-end load-hint state; it owns nothing of its own, so its cUIState part does the work and frees it
 * when asked.
 */
cFELoadHintState::~cFELoadHintState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadHintState_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Creates the loading-hint screen ("101QPMPHints") and fills it with the next hint and the loading image.
 *
 * Hints cycle through kT_FEHINTTitle%d / kT_FEHINTDES%d numbers 1-15, skipping 12 (counter
 * cFELoadHintState::hintCounter). The image comes from the load info at +0x48 (its word at +0x10) and goes on the
 * "Bitmap0000" widget.
 */
void cFELoadHintState::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("101QPMPHints"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    int n = cFELoadHintState::hintCounter + 1;
    if (n == 12) {
        cFELoadHintState::hintCounter++;
        n = cFELoadHintState::hintCounter + 1;
    }
    char title[0x40];
    char body[0x40];
    sprintf(title, "kT_FEHINTTitle%d", n);
    sprintf(body, "kT_FEHINTDES%d", n);
    cFELoadHintState::hintCounter = (cFELoadHintState::hintCounter + 1) % 15;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("hint title"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32(title));
    }
    text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("hint body"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32(body));
    }
    cUIIcon* icon = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32("Bitmap0000"));
    if (((char*)icon) != 0) {
        cFELoadScreen* loadInfo = mpParentModule;
        if (((char*)loadInfo) != 0) {
            int textureId = loadInfo->mTexID[0];
            if (textureId != 0) {
                icon->mTextureID = textureId;
                icon->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadHintState_onGainTransition);
#ifdef SKIP_ASM
extern "C" void sprintf2(char* buf, const char* fmt, ...);

/**
 * Shows the loading percentage on the hint screen's "%" text widget.
 *
 * The value is the float at cAppMan_TheAppMan + 0x38, printed as "%3d%%"; it is probably the load progress.
 *
 * @return always 0
 */
bool cFELoadHintState::onGainTransition(bool)
{
    char buf[200];
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadHintState_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the load-hint state's onWidgetCreate has an empty body.
 */
void cFELoadHintState::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_12cFELoadState);
#ifdef SKIP_ASM
/**
 * Destroys the front-end load state; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFELoadState::~cFELoadState()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadState_onCreateScreen);
#ifdef SKIP_ASM
extern "C" void cFELoadState_InitwidgetMultiP(void* self, int idx);

/**
 * Creates the loading screen with rider stats: "103MPStat" for both players online, else "100QPStat".
 *
 * The online check is the new-race game path (newRace.cGamePath == kGAMEPATH_MULTIPLAYER); the two-player screen is
 * filled with InitwidgetMultiP() for players 0 and 1.
 */
void cFELoadState::onCreateScreen()
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        cUIEngine* engine = mpEngine;
        cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("103MPStat"), 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
            InitwidgetMultiP(0);
            InitwidgetMultiP(1);
        }
    } else {
        cUIEngine* engine = mpEngine;
        cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("100QPStat"), 0);
        mpScreen = screen;
        if (screen != 0) {
            screen->playFrame(0, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadState_onGainTransition);
#ifdef SKIP_ASM
/**
 * Shows the loading percentage on the stats loading screen's "%" text widget.
 *
 * Same as cFELoadHintState_onGainTransition(): the float at cAppMan_TheAppMan + 0x38 printed as "%3d%%".
 *
 * @return always 0
 */
bool cFELoadState::onGainTransition(bool)
{
    char buf[200];
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadState_onWidgetCreate);
#ifdef SKIP_ASM
extern "C" void cFELoadState_widgetCreateQP(cFELoadState* self, cUIThing* widget);

/**
 * Creates the load screen's quick-play widget, except on the online game path.
 *
 * Fetches back-end interface 0 (the result is unused), then calls cFELoadState_widgetCreateQP() unless the
 * race's game path (newRace.cGamePath) is kGAMEPATH_MULTIPLAYER, online.
 *
 * @param widget  the widget being created
 */
void cFELoadState::onWidgetCreate(cUIThing* widget)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER) {
        widgetCreateQP(widget);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", _$_19cFELoadStateInLodge);
#ifdef SKIP_ASM
/**
 * Destroys the in-lodge load state; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFELoadStateInLodge::~cFELoadStateInLodge()
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadStateInLodge_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Creates the in-lodge loading screen ("117loadinlodge") and plays its first frame.
 */
void cFELoadStateInLodge::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("117loadinlodge"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadStateInLodge_onWidgetCreate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the in-lodge loading state's onWidgetCreate has an empty body.
 */
void cFELoadStateInLodge::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadStateInLodge_onGainTransition);
#ifdef SKIP_ASM
/**
 * Shows the loading percentage on the in-lodge loading screen's "%" text widget.
 *
 * Same as cFELoadHintState_onGainTransition(): the float at cAppMan_TheAppMan + 0x38 printed as "%3d%%".
 *
 * @return always 0
 */
bool cFELoadStateInLodge::onGainTransition(bool)
{
    char buf[200];
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("%"));
    if (obj != 0) {
        sprintf2(buf, "%3d%%", (int)cAppMan_TheAppMan->LoadTimer.loadpercent);
        obj->setUnicodeString((const unsigned short*)buf);
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeMan_cmpScores);
#ifdef SKIP_ASM
/**
 * Compares two rider indices by their scores in cGameModeMan::uiFinalScores, higher score first (qsort comparator).
 *
 * cGameModeMan_sortScores() passes it to qsort() to sort cGameModeMan::iCharRank. The scores are compared unsigned.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return -1 when @p firstRider's score is higher, 1 when it is lower, 0 when equal
 */
extern "C" int cGameModeMan_cmpScores(int* firstRider, int* secondRider)
{
    unsigned int va = cGameModeMan::uiFinalScores[*firstRider];
    unsigned int vb = cGameModeMan::uiFinalScores[*secondRider];
    if (vb < va) {
        return -1;
    }
    return va != vb;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeMan_cmpTimes);
#ifdef SKIP_ASM
/**
 * Compares two rider indices by their values in cGameModeMan::uiFinalScores, lower value first (qsort comparator).
 *
 * cGameModeMan_sortTimes() passes it to qsort() to sort cGameModeMan::iCharRank. The values are compared unsigned.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return -1 when @p firstRider's value is lower, 1 when it is higher, 0 when equal
 */
extern "C" int cGameModeMan_cmpTimes(int* firstRider, int* secondRider)
{
    unsigned int va = cGameModeMan::uiFinalScores[*firstRider];
    unsigned int vb = cGameModeMan::uiFinalScores[*secondRider];
    if (va < vb) {
        return -1;
    }
    return va != vb;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameModeMan_cmpRanks);
#ifdef SKIP_ASM
/**
 * Compares two rider indices by their entries in cGameModeMan::iCharRank (qsort comparator), giving each rider's
 * position in the sorted order.
 *
 * cGameModeMan_sortScores() and cGameModeMan_sortTimes() use it to sort cGameModeMan::iRanking after
 * cGameModeMan::iCharRank holds the ranked riders. It never returns 0, which is harmless here because the entries of
 * cGameModeMan::iCharRank are distinct.
 *
 * @param firstRider  the first rider index
 * @param secondRider  the second rider index
 * @return 1 when @p firstRider's entry is greater, otherwise -1
 */
extern "C" int cGameModeMan_cmpRanks(int* firstRider, int* secondRider)
{
    int va = cGameModeMan::iCharRank[*firstRider];
    int vb = cGameModeMan::iCharRank[*secondRider];
    if (vb < va) {
        return 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cStreamPause__cStreamPause);
#ifdef SKIP_ASM
/**
 * Destroys a stream-pause object of the base class: stores the base vtable cStreamPause_vtbl back and frees the object
 * when bit 0 of @p flags is set. Retail's out-of-line copy of the inline ~cStreamPause (main/streampause.h; slot 1 of
 * cStreamPause_vtbl, whose slots 2 and 3 are __pure_virtual); ~cGenericStreamPause compiles to the same code.
 *
 * @param flags  g++ destructor flags (bit 0: free with operator_delete)
 */
extern "C" void cStreamPause__cStreamPause(cStreamPause* self, int flags)
{
    self->cStreamPause::~cStreamPause();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

extern "C" void* cUIState__cUIState(void* self) __asm__("_$_8cUIState");

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup__cUIStateDisplayModePopup__FPv);
#ifdef SKIP_ASM
/**
 * Destroys the display-mode popup state (vtable cUIStateDisplayModePopup_vtbl) by running the cUIState destructor cUIState__cUIState().
 *
 * The g++ delete flags pass through untouched in the second argument register.
 *
 * @return cUIState__cUIState()'s return value
 */
#if RETAIL_VTABLES
void* cUIStateDisplayModePopup__cUIStateDisplayModePopup(void* self)
{
    return cUIState__cUIState(self);
}
#else
/**
 * Destroys the display-mode popup: nothing to free of its own, then the cUIState part.
 */
cUIStateDisplayModePopup::~cUIStateDisplayModePopup()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;
extern char str_The_display_mode_has_been_switched_to_Pr[];
extern char str_The_display_mode_has_been_set_to_interla[];

/**
 * Creates the display-mode popup's "supopup" screen and fills in its message and buttons (onCreateScreen slot of
 * cUIStateDisplayModePopup_vtbl).
 *
 * Adds the screen through the engine (cUIEngine_addScreenByHashName()), stores it in mpScreen (+0x40) and plays frame
 * 0. The "Title" text gets "The display mode has been switched to Pr..." when the flag at +0x48 is 0, or "The display
 * mode has been set to interla..." otherwise; "yes" gets the localised "kT_CMNContinue"; "no" is hidden (setVisible,
 * slot 9, with 0) and made static (setStatic, slot 8, with 1). Starts the 300-frame countdown at +0x4C. The state is
 * pushed by cFEStateProgressive_onWidgetEvent() after the progressive-scan choice.
 */
void cUIStateDisplayModePopup::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("supopup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Title"));
    if (text != 0) {
        if (mInterlaced == 0)
            text->setAsciiString(str_The_display_mode_has_been_switched_to_Pr);
        else
            text->setAsciiString(str_The_display_mode_has_been_set_to_interla);
    }
    cUIText* text2 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("yes"));
    if (text2 != 0) {
        text2->setUnicodeStringByID(GetHashValue32("kT_CMNContinue"));
    }
    cUIThing* noButton = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("no"));
    if (((char*)noButton) != 0) {
        noButton->setVisible(0);
        noButton->setStatic(1);
    }
    mConfirmTimer = 300;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup_onUpdate);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Counts down the display-mode popup's confirm timer and, when it runs out unanswered, switches back to interlaced
 * output (onUpdate slot of cUIStateDisplayModePopup_vtbl).
 *
 * When the counter at +0x4C reaches 0 while the flag at +0x48 is 0 (the "switched to progressive" message), sets the
 * flag to 1, rewrites "Title", "yes" and "no" as cUIStateDisplayModePopup_onCreateScreen() does (so the text now says the mode was set to
 * interlaced) and calls cGraphicsMan_TheGraphicsMan's SetDTV (slot 8) with 0. Always ends with cUIState_onUpdate().
 */
void cUIStateDisplayModePopup::onUpdate()
{
    if (mConfirmTimer != 0) {
        if (--mConfirmTimer == 0) {
            if (mInterlaced == 0) {
                mInterlaced = 1;
                cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Title"));
                if (text != 0) {
                    if (mInterlaced == 0)
                        text->setAsciiString(str_The_display_mode_has_been_switched_to_Pr);
                    else
                        text->setAsciiString(str_The_display_mode_has_been_set_to_interla);
                }
                cUIText* text2 = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("yes"));
                if (text2 != 0) {
                    text2->setUnicodeStringByID(GetHashValue32("kT_CMNContinue"));
                }
                cUIThing* noButton = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("no"));
                if (((char*)noButton) != 0) {
                    noButton->setVisible(0);
                    noButton->setStatic(1);
                }
                cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
                ps2GraphicsMan->SetDTV(0);
            }
        }
    }
    cUIState::onUpdate();
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cFEStateMemCard_cFEStateMemCard1(void* self, void* engine);
extern "C" void cUIStateStack_push(void* list, void* item);

/**
 * Handles a button press on the display-mode popup: "yes" (accept, kONNEXT) pushes a new memory-card load state.
 *
 * The state is a 584-byte "cFEStateMemCard" built by cFEStateMemCard_cFEStateMemCard1() on this state's engine and pushed on its state
 * stack (mpEngine +0x18). Other buttons and events do nothing. onWidgetEvent slot of cUIStateDisplayModePopup_vtbl.
 *
 * @param item  the widget (ignored when 0); its hash name is at +0x38
 * @param msg  the widget event
 */
#if RETAIL_VTABLES
extern "C" void cUIStateDisplayModePopup_onWidgetEvent(cUIState* self, void* item, int msg)
{
    if (item != 0) {
        if (msg == cUIState::kONNEXT) {
            int hash = *(int*)((char*)item + 0x38);
            if (hash == GetHashValue32("yes")) {
                void* state = cFEStateMemCard_cFEStateMemCard1(cMemMan_alloc(584, "cFEStateMemCard", 0, 0),
                                                               self->mpEngine);
                cUIStateStack_push((char*)self->mpEngine + 0x18, state);
            }
        }
    }
}
#else
/**
 * Handles a button press on the display-mode popup: "yes" (kONNEXT) pushes a new memory-card state on this state's
 * engine. Other buttons and events do nothing.
 *
 * @param pWidget  the button (ignored when null)
 * @param Event  the widget event
 */
void cUIStateDisplayModePopup::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (pWidget != 0 && Event == kONNEXT && pWidget->mHashName == GetHashValue32("yes")) {
        mpEngine->mStateStack.push(new ("cFEStateMemCard", 0, 0) cFEStateMemCard(mpEngine));
    }
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cUIStateDisplayModePopup_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Answers 257 to menu event kONNEXT and 0 to everything else (onWidgetMenu slot of cUIStateDisplayModePopup_vtbl).
 *
 * @param pMenu  the menu (unused)
 * @param Event  the menu event
 * @param index  the menu item (unused)
 * @return 257 (0x101) for kONNEXT, else 0
 */
int cUIStateDisplayModePopup::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
{
    return Event == cUIMenu::kONNEXT ? 257 : 0;
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_widgetCreateMultiP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);
extern "C" int cBENewRaceInterface_getLocationName1(void* iface);

static inline unsigned short* Loc_246278(char* key)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(key));
}

static inline void Fmt_246278(char* buf, char* fmt, char* key, void* iface)
{
    unsigned short* str = Loc_246278(key);
    sprintf2(buf, fmt, str, cBENewRaceInterface_getLocationName1(iface));
}

static inline bool IsId_246278(cUIThing* pWidget, char* key)
{
    int id = pWidget->mHashName;
    return id == GetHashValue32(key);
}

/**
 * Fills in one widget of the online load screen as it is created: the location text or the game-mode title.
 *
 * cGameLoadState_onWidgetCreate() calls it when the game path (cBENewRaceInterface_newRace.cGamePath) is
 * kGAMEPATH_MULTIPLAYER (online). "Location Text" gets "%s-%S" of the localised peak name
 * ("kT_Peak1name".."kT_Peak3name" by cBENewRaceInterface_getLocationPeak1(), the location's peak) and the location name
 * (cBENewRaceInterface_getLocationName1()). Otherwise the title widget matching the game mode (newRace.cGameMode) is
 * shown (setVisible, slot 9, with 1): "Title_Multi_Race" for modes 0 and 4, "_SS" 1, "_BA" 2, "_SP" 3, "_BC" 5 and 6.
 *
 * @param pWidget  the widget being created
 */
void cGameLoadState::widgetCreateMultiP(cUIThing* pWidget)
{
    void* iface = cBE::getBE()->getInterface(0);
    if (IsId_246278(pWidget, "Location Text")) {
        char buf[200];
        memset(buf, 0, 200);
        char* fmt = "%s-%S";
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            Fmt_246278(buf, fmt, "kT_Peak1name", iface);
            break;
        case kPEAK_2:
            Fmt_246278(buf, fmt, "kT_Peak2name", iface);
            break;
        case kPEAK_3:
            Fmt_246278(buf, fmt, "kT_Peak3name", iface);
            break;
        }
        ((cUIText*)pWidget)->setUnicodeString((const unsigned short*)buf);
        return;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_246278(pWidget, "Title Multi Race")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_246278(pWidget, "Title Multi SS")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_246278(pWidget, "Title Multi BA")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_246278(pWidget, "Title Multi SP")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_FREERIDE:
        if (IsId_246278(pWidget, "Title Multi Race")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_246278(pWidget, "Title Multi BC")) pWidget->setVisible(1);
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_246278(pWidget, "Title Multi BC")) pWidget->setVisible(1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_widgetCreateQP);
#ifdef SKIP_ASM
extern "C" void* strcpy1_2(void* dst, void* src) __asm__("strcpy1");
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);

// 17 per-event values (two rodata tables copied to the stack)
struct sTable17_2464E8 {
    int v[17];
};
extern sTable17_2464E8 D_0047BAE0;
extern sTable17_2464E8 D_0047BB28;

// tBEBraggingRights (be/beintoption.h) with its flag word as bits, under their [O] names.
struct sOptTriple_2464E8 {
    unsigned int FastRecovery : 1;
    unsigned int Level1Character : 1;
    int StartingPoints;
    int HeadStartSecs;
};
extern sOptTriple_2464E8 cBERules_mRules[];

static inline unsigned short* Loc_2464E8(char* key)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(key));
}

static inline bool IsId_2464E8(cUIThing* pWidget, char* key)
{
    int id = pWidget->mHashName;
    return id == GetHashValue32(key);
}

static inline void Fmt_2464E8(char* buf, char* fmt, char* key, void* iface)
{
    unsigned short* str = Loc_2464E8(key);
    sprintf2(buf, fmt, str, cBENewRaceInterface_getLocationName1(iface));
}

/**
 * Fills in one widget of the offline load screen as it is created: location, titles, course stats, rider name and
 * level, and the map image.
 *
 * cGameLoadState_onWidgetCreate() calls it when the game path (newRace.cGamePath) is not kGAMEPATH_MULTIPLAYER.
 * "Location" gets the peak and location name as in cGameLoadState_widgetCreateMultiP(). The widgets matching the game
 * mode (cBENewRaceInterface_newRace.cGameMode) are shown (setVisible, slot 9, with 1): "Title_Quick_Race/SS/BA/SP/BC"
 * (modes 0/4, 1, 2, 3, 5/6) and "et_race/SS/BA/SP/TChal/PChal" (modes 0, 1, 2, 3, 5, 6), and "ec_beg/inter/expert" by
 * the location's cBENewRaceInterface_getLocationDifficulty() value (0-2). "vert_drop_percent" and "cou_leng_percent"
 * get "kT_OVRCMNNumberOfFeet" with the location's entry in the 17-entry tables D_0047BB28 and D_0047BAE0. "rider_name"
 * gets the first human rider's short name (cBECharacterInterface_getShortName()), "player_rank_num" gets
 * "kT_OVRCMNLevelNum" with the rider's level (cBEStatInterface_getStatLevel(), or 1 when bit 1 of the rule record
 * cBERules_mRules[rider] is set), and "map box" takes the portrait texture (mTextureID, clearing mpTextureElem) that
 * cFELoadScreen_loadTexture() loaded into the load screen at +0x48 (its +0x10), when there is one.
 *
 * @param pWidget  the widget being created
 */
void cGameLoadState::widgetCreateQP(cUIThing* pWidget)
{
    sTable17_2464E8 tA = D_0047BAE0;
    sTable17_2464E8 tB = D_0047BB28;
    cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    char buf[200];
    unsigned short fmtA[100];
    unsigned short fmtB[100];
    if (IsId_2464E8(pWidget, "Location")) {
        memset(buf, 0, 200);
        char* fmt = "%s-%S";
        switch (cBENewRaceInterface_getLocationPeak1(iface)) {
        case kPEAK_1:
            Fmt_2464E8(buf, fmt, "kT_Peak1name", iface);
            break;
        case kPEAK_2:
            Fmt_2464E8(buf, fmt, "kT_Peak2name", iface);
            break;
        case kPEAK_3:
            Fmt_2464E8(buf, fmt, "kT_Peak3name", iface);
            break;
        }
        ((cUIText*)pWidget)->setUnicodeString((const unsigned short*)buf);
        return;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_2464E8(pWidget, "Title Quick Race")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_2464E8(pWidget, "Title Quick SS")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_2464E8(pWidget, "Title Quick BA")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_2464E8(pWidget, "Title Quick SP")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_FREERIDE:
        if (IsId_2464E8(pWidget, "Title Quick Race")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_2464E8(pWidget, "Title Quick BC")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_2464E8(pWidget, "Title Quick BC")) { pWidget->setVisible(1); return; }
        break;
    }
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE:
        if (IsId_2464E8(pWidget, "et_race")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_SLOPESTYLE:
        if (IsId_2464E8(pWidget, "et_SS")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_BIGAIR:
        if (IsId_2464E8(pWidget, "et_BA")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_HALFPIPE:
        if (IsId_2464E8(pWidget, "et_SP")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_TIMECHALLENGE:
        if (IsId_2464E8(pWidget, "et_TChal")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_PNTSCHALLENGE:
        if (IsId_2464E8(pWidget, "et_PChal")) { pWidget->setVisible(1); return; }
        break;
    case kGAMEMODE_NUM:
        break;
    }
    switch (iface->getLocationDifficulty(iface->getLocationID())) {
    case 0:
        if (IsId_2464E8(pWidget, "ec_beg")) { pWidget->setVisible(1); return; }
        break;
    case 1:
        if (IsId_2464E8(pWidget, "ec_inter")) { pWidget->setVisible(1); return; }
        break;
    case 2:
        if (IsId_2464E8(pWidget, "ec_expert")) { pWidget->setVisible(1); return; }
        break;
    }
    if (IsId_2464E8(pWidget, "vert drop percent")) {
        strcpy1_2(fmtA, Loc_2464E8("kT_OVRCMNNumberOfFeet"));
        sprintf1((unsigned short*)buf, fmtA, tB.v[iface->getLocationID()]);
        ((cUIText*)pWidget)->setUnicodeString((const unsigned short*)buf);
    } else if (IsId_2464E8(pWidget, "cou leng percent")) {
        strcpy1_2(fmtB, Loc_2464E8("kT_OVRCMNNumberOfFeet"));
        sprintf1((unsigned short*)buf, fmtB, tA.v[iface->getLocationID()]);
        ((cUIText*)pWidget)->setUnicodeString((const unsigned short*)buf);
    } else if (IsId_2464E8(pWidget, "rider name")) {
        cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
        ((cUIText*)pWidget)->setAsciiString((const char*)iface2->getShortName(iface1->getHumanRider(false)));
    } else if (IsId_2464E8(pWidget, "player rank num")) {
        cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        cBEStatInterface* iface3 = (cBEStatInterface*)cBE::getBE()->getInterface(3);
        strcpy1_2(fmtA, Loc_2464E8("kT_OVRCMNLevelNum"));
        int v = iface3->getStatLevel(iface1->getHumanRider(false));
        int idx = iface1->getHumanRider(false);
        sprintf1((unsigned short*)buf, fmtA, cBERules_mRules[idx].Level1Character ? 1 : v);
        ((cUIText*)pWidget)->setUnicodeString((const unsigned short*)buf);
    } else if (IsId_2464E8(pWidget, "map box")) {
        cGameLoadScreen* loadScreen = mpParentModule;
        if (((char*)loadScreen) != 0) {
            int v = loadScreen->mTexID[0];
            if (v != 0) {
                cUIIcon* mapBox = (cUIIcon*)pWidget;
                mapBox->mTextureID = v;
                mapBox->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cGameLoadState_showPlayerStats);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry_6CF8<void> is a raw slot). Virtual calls in this unit go through these by hand.
template <class F> struct sVEntry_6CF8 {
    short delta;
    short index;
    F* fn;
};














extern char str_100[];
extern char str_0_d[];
extern char str_00pb[];
// Inline copy of the BE stat-block getter (cBENetworkInterface_getOpponentAttributes).
static inline unsigned char* GetStats_6CF8() { return cBENetworkInterface_networkOpt.oppCharacterAttributes; }
// PORT: the widget name templates are splat-named literals; copied from the symbols as char-array structs.
struct sName4_6CF8 { char c[4]; };
struct sName2_6CF8 { char c[2]; };
struct sName5_6CF8 { char c[5]; };

/**
 * Shows one player's level and seven attribute bars on the online load screen.
 *
 * Does nothing unless the game path (newRace.cGamePath) is kGAMEPATH_MULTIPLAYER (online). The level is
 * cBEStatInterface_getStatLevel() for the player's human rider (1 when bit 1 of the rule record cBERules_mRules[rider]
 * is set) and the stats are the rider's seven attributes (cBEStatInterface_getAccel, cBEStatInterface_getEdging,
 * cBEStatInterface_getSpeed, cBEStatInterface_getSpin, cBEStatInterface_getStability, cBEStatInterface_getToughness,
 * cBEStatInterface_getTrick). With a comm system (cCommSystem_mCommSystem) and either player 1 or a ranked game
 * (cBENetworkInterface_networkOpt.bIsRankedGame): a ranked game shows level 8 and all stats 40, the rule bit shows all
 * stats 5, otherwise the level is the sum of oppCharacterAttributes / 35 and the stats come from the BE stat block
 * cBENetworkInterface_networkOpt.oppCharacterAttributes. Writes the level ("%d") into "ranking00" or "ranking01"; for
 * each stat i shows label "<player+1>0<i>" (setVisible 1, text "kT_CMNLvNum" with stat / 5) and sets bar
 * "<player><i>pb" to range 55 (+0x80) and value stat (cUIProgress_setValue()). The picture widget "<player>" takes this
 * player's portrait texture (+0x10 or +0x14 of the load screen at +0x48, loaded by cFELoadScreen_loadTexture()).
 * cGameLoadState_onCreateScreen() and cGameLoadState_onGainTransition() call it for players 0 and 1.
 *
 * @param player  the player slot (0 or 1)
 */
void cGameLoadState::showPlayerStats(char player)
{
    cBE::getBE()->getInterface(0);
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) {
        sName4_6CF8 statName = *(sName4_6CF8*)str_100;
        sName2_6CF8 picName = *(sName2_6CF8*)str_0_d;
        sName5_6CF8 barName = *(sName5_6CF8*)str_00pb;
        int stats[12];                  // 7 used; the frame has room for 12 (buf sits at sp+0x60)
        char buf[0x20];
        unsigned short text[100];
        picName.c[0] = player + '0';
        statName.c[0] = player + '1';
        cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        int idx = iface1->getHumanRider(player != 0);
        cBEStatInterface* iface3 = (cBEStatInterface*)cBE::getBE()->getInterface(3);
        int rank = iface3->getStatLevel(iface1->getHumanRider(player != 0));
        if (cBERules_mRules[iface1->getHumanRider(player != 0)].Level1Character) {
            rank = 1;
        }
        SSXApp->BE->getInterface(7);
        if (cCommSystem_mCommSystem != 0 && (player == 1 || cBENetworkInterface_networkOpt.bIsRankedGame != 0)) {
            if (cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
                rank = 8;
                for (int i = 0; i < 7; i++) {
                    stats[i] = 40;
                }
            } else if (cBERules_mRules[idx].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                int sum = 0;
                for (int i = 0; i < 7; i++) {
                    sum += cBENetworkInterface_networkOpt.oppCharacterAttributes[i];
                }
                rank = sum / 35;
                unsigned char* statBlock = GetStats_6CF8();
                for (int i = 0; i < 7; i++) {
                    stats[i] = statBlock[i];
                }
            }
        } else {
            if (cBERules_mRules[idx].Level1Character) {
                for (int i = 0; i < 7; i++) {
                    stats[i] = 5;
                }
            } else {
                stats[0] = iface3->getAccel(idx);
                stats[1] = iface3->getEdging(idx);
                stats[2] = iface3->getSpeed(idx);
                stats[3] = iface3->getSpin(idx);
                stats[4] = iface3->getStability(idx);
                stats[5] = iface3->getToughness(idx);
                stats[6] = iface3->getTrick(idx);
            }
        }
        // fmt stays in $18 across both GetHashValue32/getObjectByHashName calls: the target computes
        // the full address before the player test (a literal is rematerialised at the sprintf).
        char* fmt = "%d";
        cUIText* obj;
        if (player == 0) {
            obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ranking00"));
        } else {
            obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ranking01"));
        }
        sprintf(buf, fmt, rank);
        if (obj != 0) {
            obj->setAsciiString(buf);
        }
        for (int i = 0; i < 7; i++) {
            statName.c[2] = i + '0';
            cUIText* label = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(statName.c));
            barName.c[0] = player + '0';
            barName.c[1] = i + '0';
            char* bar = (char*)mpScreen->getObjectByHashName(GetHashValue32(barName.c));
            if (label != 0 && bar != 0) {
                int statValue = stats[i];
                int level = statValue / 5;
                sprintf1(text, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNLvNum")), level);
                label->setVisible(1);
                label->setUnicodeString(text);
                *(int*)(bar + 0x80) = 55;
                ((cUIProgress*)bar)->setValue(statValue);
            }
        }
        cUIIcon* pic = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32(picName.c));
        cGameLoadScreen* loadScreen = mpParentModule;
        if (loadScreen != 0 && ((char*)pic) != 0) {
            int portraitTexture = loadScreen->mTexID[player];
            if (portraitTexture != 0) {
                pic->mTextureID = portraitTexture;
                pic->mpTextureElem = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadState_InitwidgetMultiP);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

// Declarations shared by the functions of this unit.
struct cUIText;















// PORT: the widget name templates are splat-named literals; copied from the symbols as char-array structs.
struct sName19_72C0 { char c[19]; };
struct sName12_72C0 { char c[12]; };
struct sName10_72C0 { char c[10]; };
struct sName8_72C0 { char c[8]; };
struct sName7_72C0 { char c[7]; };
struct sName2_72C0 { char c[2]; };
extern char str_1_Player_rank_numb[];
extern char str_1_rank[];
extern char str_1_time[];
extern char str_1knockdowns[];
extern char str_1wipeouts[];
extern char str_1tricks[];
extern char str_1handplants[];
extern char str_1ubertricks[];
extern char str_1ubergrinds[];
// PORT: the literal "%d" (strcpy of a constant expands to an aligned 3-byte copy).
extern char str_pct_d_g[] __attribute__((aligned(8)));


// The player index is a char parameter (the caller in onCreateScreen declares it int); bound by asm label.

/**
 * Fills one player's column of the two-player loading screen with that rider's stats and picture.
 *
 * Widget names start with the side number ("1 rank", "2 time", ...). Fills rank number, level
 * (kT_OVRCMNLevelNum;
 * fixed at 8 in a ranked online game), time (kGAMEMODE_RACE and kGAMEMODE_TIMECHALLENGE) or score, knockdowns,
 * wipeouts, tricks, handplants, ubertricks and ubergrinds. In an online game the client swaps the player index, so each
 * side shows
 * the same rider on both machines.
 *
 * @param player  screen side, 0 or 1 (On Tour iHuman)
 */
void cFELoadState::InitwidgetMultiP(char player)
{
    sName19_72C0 rankNumName = *(sName19_72C0*)str_1_Player_rank_numb;
    sName7_72C0 rankName = *(sName7_72C0*)str_1_rank;
    sName7_72C0 timeName = *(sName7_72C0*)str_1_time;
    sName12_72C0 knockdownsName = *(sName12_72C0*)str_1knockdowns;
    sName10_72C0 wipeoutsName = *(sName10_72C0*)str_1wipeouts;
    sName8_72C0 tricksName = *(sName8_72C0*)str_1tricks;
    sName12_72C0 handplantsName = *(sName12_72C0*)str_1handplants;
    sName12_72C0 ubertricksName = *(sName12_72C0*)str_1ubertricks;
    sName12_72C0 ubergrindsName = *(sName12_72C0*)str_1ubergrinds;
    char buf[0x20];
    char fmt[0x20];
    char side = player;
    SSXApp->BE->getInterface(7);
    if (cBENetworkInterface_networkOpt.bIsHost == 0 && cBENetworkInterface_networkOpt.bIsNetworkGame != 0) {
        player = !player;
    }
    if (side == 1) {
        rankNumName.c[0] = '2';
        rankName.c[0] = '2';
        timeName.c[0] = '2';
        knockdownsName.c[0] = '2';
        wipeoutsName.c[0] = '2';
        tricksName.c[0] = '2';
        handplantsName.c[0] = '2';
        ubertricksName.c[0] = '2';
        ubergrindsName.c[0] = '2';
    }
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(0);
    cBEStatInterface* iface3 = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    cGameModeMan::getGM();
    cBEScoreInterface* iface8 = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    tRiderStats* st = (tRiderStats*)iface8->getPlayerLastCompletedEventStats(iface1->getHumanRider(player != 0));
    cUIText* obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(rankNumName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, cGameModeMan::iRanking[player] + 1);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(rankName.c));
    if (obj != 0) {
        SSXApp->BE->getInterface(7);
        int rank;
        if (cBENetworkInterface_networkOpt.bIsNetworkGame != 0 && cBENetworkInterface_networkOpt.bIsRankedGame != 0) {
            rank = 8;
        } else {
            rank = iface3->getStatLevel(iface1->getHumanRider(player != 0));
        }
        unsigned short fmtw[50];
        unsigned short text[100];
        strcpy1_2(fmtw, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNLevelNum")));
        sprintf1(text, fmtw, rank);
        obj->setUnicodeString(text);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(timeName.c));
    if (obj != 0) {
        if (cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE
        || cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_TIMECHALLENGE) {
            int i = iface1->getHumanRider(player != 0);
            unsigned int seconds = fptoui((float)cGameModeMan::uiFinalScores[i] * (1.0f / 60.0f));
            cUIThing* o = mpScreen->getObjectByHashName(GetHashValue32("Time"));
            if (o != 0) {
                o->setVisible(1);
            }
            strcpy(buf, formatMinutesSeconds(seconds));
        } else {
            int i = iface1->getHumanRider(player != 0);
            unsigned int score = cGameModeMan::uiFinalScores[i];
            cUIThing* o = mpScreen->getObjectByHashName(GetHashValue32("Score"));
            if (o != 0) {
                o->setVisible(1);
            }
            sprintf(buf, "%d", score);
        }
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(knockdownsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumFrags);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(wipeoutsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumWipeouts);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(tricksName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumTricksLanded);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(handplantsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumHandplants);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(ubertricksName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumUberTricks);
        obj->setAsciiString(buf);
    }
    obj = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(ubergrindsName.c));
    if (obj != 0) {
        __builtin_memcpy(fmt, str_pct_d_g, sizeof("%d"));
        sprintf(buf, fmt, st->NumUberGrindTricks);
        obj->setAsciiString(buf);
    }
    sName2_72C0 picName = *(sName2_72C0*)str_0_d;
    picName.c[0] = side + '0';
    cUIIcon* pic = (cUIIcon*)mpScreen->getObjectByHashName(GetHashValue32(picName.c));
    cFELoadScreen* loadInfo = mpParentModule;
    if (loadInfo != 0 && ((char*)pic) != 0) {
        int textureId = loadInfo->mTexID[player];
        if (textureId != 0) {
            pic->mTextureID = textureId;
            pic->mpTextureElem = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", cFELoadState_widgetCreateQP);
#ifdef SKIP_ASM
struct cUIText;
// PORT: the literal "%02.0f:%02.0f" (strcpy of a constant expands to an aligned 14-byte copy);
// splat names it, so copy from the symbol with the literal's length and rodata alignment.
extern char str_pct_02_0f_pct_02_0f_d[] __attribute__((aligned(8)));

static inline int wHash_7AB0(cUIThing* w) { return w->mHashName; }

/**
 * Fills one widget of the single-player loading screen with the human rider's stats, chosen by widget name.
 *
 * Handles results_rider (short name), results_ranking (level, kT_OVRCMNLevelNum), results_knockdown,
 * results_wipeouts, results_ubertricks, results_ubergrinds, results_handplants, results_grabtime (mm:ss) and
 * results_best combo; other widgets are left alone.
 *
 * @param widget  the widget being created (On Tour cUIThing* pWidget)
 */
void cFELoadState::widgetCreateQP(cUIThing* widget)
{
    cBENewPlayerInterface* iface1 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBECharacterInterface* iface2 = (cBECharacterInterface*)cBE::getBE()->getInterface(2);
    cBEStatInterface* iface3 = (cBEStatInterface*)cBE::getBE()->getInterface(3);
    cBEScoreInterface* iface8 = (cBEScoreInterface*)cBE::getBE()->getInterface(8);
    tRiderStats* st = (tRiderStats*)iface8->getPlayerLastCompletedEventStats(iface1->getHumanRider(false));
    unsigned short text[0x18];
    unsigned short fmtw[0x20];
    if (wHash_7AB0(widget) == GetHashValue32("results_rider")) {
        strcpy3(text, (char*)(const char*)iface2->getShortName(iface1->getHumanRider(false)));
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_ranking")) {
        strcpy1_2(fmtw, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVRCMNLevelNum")));
        sprintf1(text, fmtw, iface3->getStatLevel(iface1->getHumanRider(false)));
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_knockdown")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->NumFrags);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_wipeouts")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->NumWipeouts);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_ubertricks")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->NumUberTricks);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_ubergrinds")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->NumUberGrindTricks);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_handplants")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->NumHandplants);
        ((cUIText*)widget)->setUnicodeString(text);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_grabtime")) {
        int totalSeconds = (int)st->GrabTime;
        int min = totalSeconds / 60;
        int sec = totalSeconds % 60;
        char fmt[0x20];
        char buf[0x20];
        __builtin_memcpy(fmt, str_pct_02_0f_pct_02_0f_d, sizeof("%02.0f:%02.0f"));
        sprintf(buf, fmt, fptodp((float)min), fptodp((float)sec));
        ((cUIText*)widget)->setAsciiString(buf);
    } else if (wHash_7AB0(widget) == GetHashValue32("results_best combo")) {
        strcpy3(fmtw, "%d");
        sprintf1(text, fmtw, st->LongestCombo);
        ((cUIText*)widget)->setUnicodeString(text);
    }
}
#endif


//100%
INCLUDE_ASM("main/all_in_one_main", func_00247E20__FPv);
#ifdef SKIP_ASM
/**
 * Runs a static-constructor pass: calls func_00242EB8(1, 0xFFFF), the static initialiser of the SSXApp globals.
 *
 * It is entry +0x2C of the global constructor table __CTOR_LIST__; func_00247E40 is its destructor twin. The declared
 * parameter is not used.
 */
void func_00247E20(void* self)
{
    func_00242EB8(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("main/all_in_one_main", func_00247E40__FPv);
#ifdef SKIP_ASM
/**
 * Runs a static-destructor pass: calls func_00242EB8(0, 0xFFFF), destroying what func_00247E20 constructed.
 *
 * It is entry +0x10 of the global destructor table D_0043CEE4. The declared parameter is not used.
 */
void func_00247E40(void* self)
{
    func_00242EB8(0, 0xffff);
}
#endif
