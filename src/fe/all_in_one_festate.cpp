#include "common.h"
#include "eevarargs.h"
#include "bx/appman.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetmessenger.h"
#include "vtable.h"
#include "render/font.h"
#include "util/menu.h"
#include "online/privatemessage.h"
#include "fe/debuglobbymenus.h"
#include "fe/festatelegal.h"
#include "fe/festate.h"
#include "fe/fepopupoptionreset.h"
#include "fe/fereal.h"
#include "fe/fepopupconfirm.h"
#include "fe/debugfe.h"
#include "fe/screenkeyboard.h"
#include "fe/festatememcard.h"
#include "util/locale.h"
#include "fe/festateriderdetail.h"
#include "fe/fecustom.h"
#include "fe/festatecharsetup.h"
#include "fe/festateoptions.h"
#include "fe/festateload.h"
#include "fe/festateprofile.h"
#include "ui/uithing.h"
#include "fe/fememcard.h"
#include "fe/feinput.h"
#include "fe/festatecredits.h"
#include "fe/festatetransition.h"
#include "fe/festatetitle.h"
#include "fe/festateoptionssound.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionsgame.h"
#include "fe/festatemainmenu.h"
#include "fe/festatebonusmaterial.h"
#include "fe/fepopupvideocalibration.h"
#include "fe/festatecharselect.h"
#include "fe/festateubertrick.h"
#include "fe/popupinfo.h"
#include "fe/keyboardpopup.h"
#include "fe/screenpopup.h"
#include "fe/uistatebuypopup.h"
#include "fe/festatenet.h"
#include "fe/feblankpopup.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/buypopupinfo.h"
#include "fe/festatenetchallenge.h"
#include "main/all_in_one_main.h"
#include "ui/uigroup.h"
#include "ui/uiscreen.h"
#include "fe/festateonlineagreement.h"
#include "ui/uimenu.h"
#include "ui/uistate.h"
#include "be/berewarddb.h"
#include "be/beintscore.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "fe/ovstateeventresults.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/festatestats.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatetrophyroom.h"
#include "fe/festatenethelppopup.h"
#include "fe/festatevideoplayer.h"
#include "fe/festatebigradio.h"
#include "fe/festatecharequip.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uiicon.h"
#include "fe/festaterewardsroom.h"
#include "fe/festatepeakroom.h"
#include "fe/festatempcircuit.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "fe/fepopupscreenpos.h"
#include "fe/festateruleselect.h"
#include "fe/festateriderbio.h"
#include "fe/festatepreviewreward.h"
#include "fe/festatemountainroom.h"
#include "fe/festaterewards.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatenetaccount.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/messagecenter.h"
#include "fe/festatechatroom.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "input/ps2pad.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "be/be.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "fe/ovstatehud.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "libc.h"
#include "util/bxps2memcard.h"

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001DBC98);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sE { unsigned int id:8; int val:24; };
static inline void sE_init(sE* self, int n) { self->id = n; self->val = n; }
WPR_DECLARE(festates)
extern sE D_004A4E78;
extern int D_004A4E84;
extern "C" void cFEFlowState_purge(void*);
CFM_SAV_DECLARE(festates)
extern float gSmallSize_view[3] __asm__("gSmallSize");
extern float gBigSize_view[3] __asm__("gBigSize");
extern float gStaticColour_view[4] __asm__("gStaticColour");
extern float gDisableColour_view[4] __asm__("gDisableColour");
extern float D_004C6718[4];
extern float D_004C6728[4];
extern float D_004C6738[4];
extern float D_004C6748[4];
extern float D_004C6758[4];
extern float D_004C6768[4];
extern float D_004C6778[4];
extern float gPopupWhite[4];
extern float gPopupBlack[4];
extern float gPopupBlue_view[4] __asm__("gPopupBlue");
extern float D_004C6828[4];
extern float D_004C6838[4];
/**
 * Static initializer and destructor for all_in_one_main's globals (the init/priority routine g++ emits per unit).
 *
 * Only acts when @p prio is 0xFFFF. On the construct pass (@p init non-zero) it fills about 80 four-float colour
 * constants (cfm_sav_* .. D_004C6838, including gDisableColour = {1, 0.6, 0.6, 0.6}, gPopupWhite = {1, 1, 1, 1} and
 * gPopupBlack = {1, 0, 0, 0}), two three-float vectors (gSmallSize = {100, 128, 0}, gBigSize = {130, 166, 0}),
 * fifteen packed id/value pairs kWPR_* .. D_004A4E78 (0 to 13, then -1), and zeroes kNullNameField_festates,
 * kNullNameField_festates_word1 and the front-end flow state words gFlowState .. D_004A4E8C. On the destroy pass it
 * calls cFEFlowState_purge on gFlowState. The first colour values are the same as the ones func_003AD290 writes in
 * world/all_in_one_world, so they come from a shared header.
 *
 * @param init  1 to construct, 0 to destroy
 * @param prio  initialization priority; only DEFAULT_INIT_PRIORITY does anything
 */
void func_001DBC98(int init, int prio)
{
    if (prio == DEFAULT_INIT_PRIORITY) {
        if (init) {
            CFM_SAV_CONSTRUCT(festates);
            kNullNameField_festates_word1 = 0;
            kNullNameField_festates = 0;
            WPR_CONSTRUCT(festates);
            sE_init(&D_004A4E78, -1);
            gSmallSize_view[0] = 100.0f;
            gSmallSize_view[1] = 128.0f;
            gSmallSize_view[2] = 0.0f;
            gBigSize_view[0] = 130.0f;
            gBigSize_view[1] = 166.0f;
            gBigSize_view[2] = 0.0f;
            gStaticColour_view[0] = 0.5f;
            // LENS0's .B is 0.0f; a plain 0.0f here compiles differently
            gStaticColour_view[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gStaticColour_view[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gStaticColour_view[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gDisableColour_view[0] = 1.0f;
            gDisableColour_view[1] = 0.6f;
            gDisableColour_view[2] = 0.6f;
            gDisableColour_view[3] = 0.6f;
            kInvalidColour[0] = 1.0f;
            kInvalidColour[1] = 0.90196085f;
            kInvalidColour[2] = 0.11764707f;
            kInvalidColour[3] = 0.11764707f;
            kOriginalColour[0] = 1.0f;
            kOriginalColour[1] = 0.86274517f;
            kOriginalColour[2] = 87.0f / 255.0f;
            kOriginalColour[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            kColourEnabled[0] = 1.0f;
            kColourEnabled[1] = 1.0f;
            kColourEnabled[2] = 1.0f;
            kColourEnabled[3] = 1.0f;
            D_004C6718[0] = 1.0f;
            D_004C6718[1] = 0.8f;
            D_004C6718[2] = 0.2f;
            D_004C6718[3] = 0.2f;
            D_004C6728[0] = 1.0f;
            D_004C6728[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6728[2] = 1.0f;
            D_004C6728[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6738[0] = 1.0f;
            D_004C6738[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6738[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6738[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6748[0] = 1.0f;
            D_004C6748[1] = 1.0f;
            D_004C6748[2] = 1.0f;
            D_004C6748[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6758[0] = 1.0f;
            D_004C6758[1] = 1.0f;
            D_004C6758[2] = 1.0f;
            D_004C6758[3] = 1.0f;
            D_004C6768[0] = 1.0f;
            D_004C6768[1] = 0.5f;
            D_004C6768[2] = 1.0f;
            D_004C6768[3] = 1.0f;
            gFlowState = 0;
            D_004A4E84 = 0;
            cFEStateChallengePopup::raceSetup[0] = 0;
            cFEStateChallengePopup::raceSetup[1] = 0;
            D_004C6778[0] = 1.0f;
            D_004C6778[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            D_004C6778[2] = 0.1f;
            D_004C6778[3] = 0.9f;
            gPopupWhite[0] = 1.0f;
            gPopupWhite[1] = 1.0f;
            gPopupWhite[2] = 1.0f;
            gPopupWhite[3] = 1.0f;
            gPopupBlack[0] = 1.0f;
            gPopupBlack[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gPopupBlack[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gPopupBlack[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gPopupBlue_view[0] = 1.0f;
            gPopupBlue_view[1] = 0.4f;
            gPopupBlue_view[2] = 0.72f;
            gPopupBlue_view[3] = 0.79f;
            gtStaticColor[0] = 0.4f;
            gtStaticColor[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtStaticColor[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtStaticColor[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNotStatic[0] = 1.0f;
            gtNotStatic[1] = 1.0f;
            gtNotStatic[2] = 1.0f;
            gtNotStatic[3] = 1.0f;
            gtEnabled[0] = 1.0f;
            gtEnabled[1] = 1.0f;
            gtEnabled[2] = 0.5f;
            gtEnabled[3] = 0.25f;
            gtSelectedKey[0] = 1.0f;
            gtSelectedKey[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtSelectedKey[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtSelectedKey[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey[0] = 0.3f;
            gtNonSelectedKey[1] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey[2] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey[3] = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gSolidColour[0] = 1.0f;
            gSolidColour[1] = 1.0f;
            gSolidColour[2] = 1.0f;
            gSolidColour[3] = 1.0f;
            gFadedColour[0] = 0.6f;
            gFadedColour[1] = 1.0f;
            gFadedColour[2] = 1.0f;
            gFadedColour[3] = 1.0f;
            D_004C6828[0] = 1.0f;
            D_004C6828[1] = 1.0f;
            D_004C6828[2] = 1.0f;
            D_004C6828[3] = 1.0f;
            D_004C6838[0] = 1.0f;
            D_004C6838[1] = 1.0f;
            D_004C6838[2] = 1.0f;
            D_004C6838[3] = 1.0f;
        } else {
            cFEFlowState_purge(&gFlowState);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cAppModule__cAppModule);
#ifdef SKIP_ASM
/**
 * Destroys an app module base: stores the root module vtable cAppModule_vtbl at +0x0, then frees the object when asked
 * to. The out-of-line copy of cAppModule's inline destructor (bx/appman.h), so a C function.
 *
 * cAppModule_vtbl is the vtable every screen and module (cPreStartScreen, cInitLoadScreen, the front end, cSSXApp's
 * secondary vtable) falls back to; its slots are the destructor, load, purge, loseFocus, gainFocus, update and render.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAppModule__cAppModule(cAppModule* self, int flags) {
    self->cAppModule::~cAppModule();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

/**
 * Does nothing: the root module's default purge (vtable slot 3, +0x1C), which the load screens, the front end and
 * cSSXApp inherit.
 */
void cAppModule::purge()
{
}

/**
 * Does nothing: the root module's default gainFocus (vtable slot 5, +0x2C), which the load screens, the front end and
 * cSSXApp inherit.
 */
void cAppModule::gainFocus()
{
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cDebugScreen__cDebugScreen);
#ifdef SKIP_ASM
/**
 * Destroys a debug screen: restores cDebugScreen's vtable at +0x0, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDebugScreen__cDebugScreen(cDebugScreen* self, int flags) {
    self->cDebugScreen::~cDebugScreen();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cDebugFE_getFont);
#ifdef SKIP_ASM
/**
 * Returns the debug front end's font (Font, +0x18), the one cDebugMenuScreen_draw reads from SSXApp's DebugFE.
 *
 * @return the font
 */
cFont* cDebugFE::getFont()
{
    return Font;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cDebugFE_getBoxTID);
#ifdef SKIP_ASM
/**
 * Returns the word at +0x20 of the debug front end, 8 bytes after its font word (cDebugFE_getFont).
 *
 * @return the word at +0x20
 */
int cDebugFE::getBoxTID()
{
    return (BoxTID);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cDebugFE_startlobby);
#ifdef SKIP_ASM
/**
 * Makes the lobby screen (Screens[1], +0x10) the debug front end's active screen (ActiveScreen, +0x14).
 *
 */
void cDebugFE::startlobby()
{
    ActiveScreen = Screens[1];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFont_textf);
#ifdef SKIP_ASM
/**
 * Prints formatted text with a font at a position: a printf-style wrapper around cFont::vtextf.
 *
 * Builds the variable-argument list and passes the format, the list and the position to cFont::vtextf. The debug menu
 * screen and the 1-player HUD's time display use it.
 *
 * @param x  left edge of the text
 * @param y  top of the text
 * @param fmt  printf-style format string
 */
void cFont::textf(float x, float y, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vtextf(x, y, fmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFont_textf1);
#ifdef SKIP_ASM
/**
 * Prints formatted text with a font at a position and a temporary scale.
 *
 * Builds the variable-argument list, sets the font's current scale (+0x38, +0x3C) to its base scale (+0x30, +0x34)
 * times @p sx and @p sy, prints with cFont::vtextf, then copies the base scale back into the current scale. Used by the
 * debug menu screen.
 *
 * The object is the font (cFont).
 *
 * @param posX  left edge of the text
 * @param posY  top of the text
 * @param sx  horizontal scale factor
 * @param sy  vertical scale factor
 * @param fmt  printf-style format string
 */
void cFont::textf1(float posX, float posY, float sx, float sy, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    Scale.x = BaseScale.x * sx;
    Scale.y = BaseScale.y * sy;
    vtextf(posX, posY, fmt, ap);
    Scale = BaseScale;
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFont_centertextf);
#ifdef SKIP_ASM
/**
 * Prints horizontally centred formatted text with a font: a printf-style wrapper around cFont_vcentertextf.
 *
 * Builds the variable-argument list and passes the format, the list and the position to cFont::vcentertextf.
 *
 * @param x  horizontal centre of the text
 * @param y  top of the text
 * @param fmt  printf-style format string
 */
void cFont::centertextf(float x, float y, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vcentertextf(x, y, fmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFont_righttextf);
#ifdef SKIP_ASM
/**
 * Prints right-aligned formatted text with a font: a printf-style wrapper around cFont_vrighttextf.
 *
 * Builds the variable-argument list and passes the format, the list and the position to cFont::vrighttextf.
 *
 * @param x  right edge of the text
 * @param y  top of the text
 * @param fmt  printf-style format string
 */
void cFont::righttextf(float x, float y, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vrighttextf(x, y, fmt, ap);
    va_end(ap);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFECamera__cFECamera);
#ifdef SKIP_ASM
/**
 * Destroys the front end's camera: stores cSimpleCamera's vtable at +0x90, then frees the object when asked to.
 *
 * It is slot 1 of cFECamera_vtbl, the vtable cFE_cFE stores at +0x90 of the camera it builds at +0x10 of the front end; the
 * derived class adds nothing to destroy, so only the base vtable store is left.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cFECamera__cFECamera(cFECamera* self, int flags) {
    self->cFECamera::~cFECamera();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_15cPrivateMessage);
#ifdef SKIP_ASM
/**
 * Destroys a private message. The body is empty: the three strings are destroyed by their own destructors, mDate
 * first and mSender last.
 */
cPrivateMessage::~cPrivateMessage()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getCamera);
#ifdef SKIP_ASM
/**
 * Returns the front end's camera, the member at +0x10.
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0x10
 */
extern "C" int cFE_getCamera(int realFe) {
    return realFe + 0x10;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getCamera1);
#ifdef SKIP_ASM
/**
 * Returns the front end's camera, the member at +0x10 (the second of an identical pair of out-of-line copies).
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0x10
 */
extern "C" int cFE_getCamera1(int realFe) {
    return realFe + 0x10;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getHuman);
#ifdef SKIP_ASM
/**
 * Returns one human rider of the front end's rider manager.
 *
 * Calls cFERiderManager_getHuman on the rider manager at +0xB0 (it returns manager + index * 0xCE0).
 *
 * @param index  the rider
 * @return the rider
 */
void* cFE::getHuman(int index)
{
    return mRiderManager.getHuman(index);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getHuman1);
#ifdef SKIP_ASM
/**
 * Returns one human rider of the front end's rider manager (the second of an identical pair of out-of-line copies).
 *
 * Calls cFERiderManager_getHuman1 on the rider manager at +0xB0.
 *
 * @param index  the rider
 * @return the rider
 */
cFERider* cFE::getHuman1(int index)
{
    return mRiderManager.getHuman1(index);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getRiderManager);
#ifdef SKIP_ASM
/**
 * Returns the front end's rider manager, the member at +0xB0.
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0xB0
 */
extern "C" int cFE_getRiderManager(int realFe) {
    return realFe + 176;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getRiderManager1);
#ifdef SKIP_ASM
/**
 * Returns the front end's rider manager, the member at +0xB0 (the second of an identical pair of out-of-line copies).
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0xB0
 */
extern "C" int cFE_getRiderManager1(int realFe) {
    return realFe + 176;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getBoltFileManager);
#ifdef SKIP_ASM
/**
 * Returns the front end's member at +0x1A70 (the object cFE_cFE builds with cFEBoltFileManager::cFEBoltFileManager).
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0x1A70
 */
extern "C" int cFE_getBoltFileManager(int realFe) {
#ifdef HOST
    return (int)((cFE*)realFe)->mBoltFileManager;     // the host's six FE riders move it (fe/feridermanager.h)
#else
    return realFe + 6768;
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getBoltFileManager1);
#ifdef SKIP_ASM
/**
 * Returns the front end's member at +0x1A70 (the second of an identical pair of out-of-line copies).
 *
 * @param realFe  the front end (cRealFE / cFE)
 * @return @p realFe + 0x1A70
 */
extern "C" int cFE_getBoltFileManager1(int realFe) {
#ifdef HOST
    return (int)((cFE*)realFe)->mBoltFileManager;     // the host's six FE riders move it (fe/feridermanager.h)
#else
    return realFe + 6768;
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFE_getUI);
#ifdef SKIP_ASM
/**
 * Returns the front end's UI engine, the pointer at +0xC.
 *
 * @return the UI engine pointer cFE_cFE allocates ("UIEngine") and stores at +0xC
 */
cUIEngine* cFE::getUI()
{
    return mpUI;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUILocaleInterface__cUILocaleInterface);
#ifdef SKIP_ASM
/**
 * Destroys a UI locale interface: stores its vtable cUILocaleInterface_vtbl at +0x4, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cUILocaleInterface__cUILocaleInterface(cUILocaleInterface* self, int flags) {
    self->cUILocaleInterface::~cUILocaleInterface();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUILocaleInterface_setDisplayMode);
#ifdef SKIP_ASM
/**
 * Sets the locale's display mode (the byte at +0x0) and turns the text-num-char flag on for kDisplayNumChar.
 *
 * Stores @p mode at +0x0, then calls cUILocaleInterface_setTextNumCharFlag, which sets bit 3 of the attribute byte at
 * +0x3 (tAttrLocale's fourth flag, On Tour's mTextNumChar) when @p mode is kDisplayNumChar and clears it otherwise. It
 * is slot 0x14 of both the base locale vtable cUILocaleInterface_vtbl and the front-end locale's cFELocale_vtbl.
 *
 * The object is the locale interface.
 *
 * @param mode  the new display mode, cUILocaleInterface::eDisplayMode
 */
void cUILocaleInterface::setDisplayMode(char mode)
{
    mDisplayMode = mode;
    setTextNumCharFlag(mode == cUILocaleInterface::kDisplayNumChar);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUILocaleInterface_setLanguage);
#ifdef SKIP_ASM
/**
 * Sets the locale's language: the byte at +0x1.
 *
 * The base locale's version (vtable cUILocaleInterface_vtbl, slot 0x1C); the front-end locale overrides it with cFELocale_setLanguage, which
 * also reloads the language files.
 *
 * @param language  the language index
 */
void cUILocaleInterface::setLanguage(char language)
{
    mLanguage = language;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", tAttrLocale_tAttrLocale);
#ifdef SKIP_ASM
/**
 * Constructs a locale attribute byte: all five locale flags off.
 *
 * Clears the low five bits of the byte (On Tour's mLocaleTest, mObjPivot, mTextBox, mTextNumChar and
 * mTextRefresh flags), keeping the top three.
 *
 * @param attr  the attribute byte (this)
 * @return @p attr
 */
extern "C" unsigned char *tAttrLocale_tAttrLocale(unsigned char *attr) {
    *attr &= 0xE0;
    return attr;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUILocaleInterface_getStringByHash);
#ifdef SKIP_ASM
/**
 * Returns 0: the base locale's default for vtable slot 0x24 (cUILocaleInterface_vtbl).
 *
 * @return always 0
 */
unsigned short* cUILocaleInterface::getStringByHash(unsigned int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFECustom_cFECustom1);
#ifdef SKIP_ASM
/**
 * Constructs an object with cFECustom's vtable: zeroes the word at +0x0 and stores cFECustom_vtbl at +0x4.
 *
 * No other field is set. No caller in the code; it is an out-of-line copy of an inline constructor.
 *
 * @return @p feCustom
 */
void * cFECustom::cFECustom1()
{
#if RETAIL_VTABLES
    mpEngine = 0;
    VPTR_OF(cUICustomInterface, this) = cFECustom_vtbl;
    return ((void*)this);
#else
    return new (this) cFECustom;
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * The host's engine-less constructor of cFECustom, the form retail's out-of-line copy cFECustom1 builds: no
 * engine. Nothing calls it.
 */
cFECustom::cFECustom()
{
    mpEngine = 0;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_9cFECustom);
#ifdef SKIP_ASM
/**
 * Destroys the front end's custom interface; it owns nothing of its own, so its cUICustomInterface part does the work
 * and g++ frees it when asked.
 */
cFECustom::~cFECustom()
{
}
#endif

/**
 * Does nothing: cFECustom's per-frame update (slot 0x14 of cFECustom_vtbl).
 */
void cFECustom::onUpdate() {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFECustom_setProfileLaunchScreen);
#ifdef SKIP_ASM
/**
 * Stores a value in the word at +0xC of an object.
 *
 * No caller or vtable references it; it sits with the cFECustom helpers.
 *
 * @param launchScreen  the value to store
 */
void cFECustom::setProfileLaunchScreen(unsigned int launchScreen)
{
    mProfileLaunchScreen = launchScreen;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cRealFE_setStartState);
#ifdef SKIP_ASM
/**
 * Sets the front end's start state, the static cRealFE::mStartState.
 *
 * @param startState  the state to start the front end in
 */
void cRealFE::setStartState(int startState) {
    cRealFE::mStartState = startState;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cRealFE_getStartState);
#ifdef SKIP_ASM
/**
 * Returns the front end's start state, the static cRealFE::mStartState.
 *
 * @return cRealFE::mStartState
 */
int cRealFE::getStartState() {
    return cRealFE::mStartState;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cRealFE_playAttractMovie);
#ifdef SKIP_ASM
/**
 * Sets bit 2 (value 4) of the front end's movie flags, the static cRealFE::mMovieList.
 */
void cRealFE::playAttractMovie() {
    cRealFE::mMovieList |= 4;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cRealFE_getConnMan);
#ifdef SKIP_ASM
/**
 * Returns the front end's connection manager at +0xB5AB0 (the one cRealFE_cRealFE builds with cConnMan_cConnMan__FPv).
 *
 * @param realFe  the front end (cRealFE)
 * @return @p realFe + 0xB5AB0
 */
extern "C" int cRealFE_getConnMan(int realFe) {
#ifdef HOST
    return (int)&((cRealFE*)realFe)->mConnMan;    // the host's six FE riders move it (fe/feridermanager.h)
#else
    return realFe + 0xB5AB0;
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cRealFE_getGameConnMan);
#ifdef SKIP_ASM
/**
 * Returns the front end's game connection manager at +0xB5ABC (the one cRealFE_cRealFE builds with
 * cGameConnMan_cGameConnMan__FPv).
 *
 * @param realFe  the front end (cRealFE)
 * @return @p realFe + 0xB5ABC
 */
extern "C" int cRealFE_getGameConnMan(int realFe) {
#ifdef HOST
    return (int)&((cRealFE*)realFe)->mGameConnMan;    // the host's six FE riders move it (fe/feridermanager.h)
#else
    return realFe + 0xB5ABC;
#endif /* HOST */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_setKey);
#ifdef SKIP_ASM
/**
 * Sets the key code this UI input reports.
 *
 * Stores @p key in mKey (+0x0).
 *
 * @param key  the key code
 */
void cUIInput::setKey(int key)
{
    mKey = key;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cDebugMenuScreen__cDebugMenuScreen);
#ifdef SKIP_ASM
/**
 * Destroys a debug menu screen: tears down its id list member, then runs the cDebugScreen part.
 *
 * cBackgroundMan::~cBackgroundMan(self + 0x8C10, 2) releases each non-negative id in that list through the graphics manager's
 * virtual slot 50 and frees the array; then cDebugScreen's vtable is stored at +0x0. A C function: as
 * cDebugMenuScreen::~cDebugMenuScreen(), g++ would store cDebugMenuScreen's own vtable first, which retail does not.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cDebugMenuScreen__cDebugMenuScreen(cDebugMenuScreen* self, int flags) {
    self->cDebugMenuScreen::~cDebugMenuScreen();
    if (flags & 1) {
        operator_delete((int *)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", ContinueMenu__ContinueMenu);
#ifdef SKIP_ASM
extern "C" void cMenuItem__cMenuItem(void* item, int flags) __asm__("_$_9cMenuItem");
extern "C" void cMenu__cMenu(void* menu, int flags) __asm__("_$_5cMenu");

/**
 * Destroys the debug lobby's "Continue" menu (vtable ContinueMenu_vtbl, built by ContinueMenu_ContinueMenu): its one item, then the menu.
 *
 * Destroys the item at +0x130 with cMenuItem__cMenuItem (flags 2: no free), then runs cMenu__cMenu with the caller's
 * flags. The July 2003 preview calls this class ContinueMenu.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void ContinueMenu__ContinueMenu(void* object, int flags) {
    ContinueMenu* menu = (ContinueMenu*)object;
    cMenuItem__cMenuItem(&menu->mContinueItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", AccountDetailsMenu__AccountDetailsMenu1);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Login" menu (vtable AccountDetailsMenu1_vtbl, built by AccountDetailsMenu_AccountDetailsMenu1).
 *
 * Destroys its six items in reverse order (+0x1E4 Cancel, +0x1C0 the command item, +0x194 password, +0x168 login name,
 * +0x150 spacer, +0x134 title) with cMenuItem__cMenuItem (flags 2), then runs cMenu__cMenu with the caller's flags. The
 * preview calls this class AccountDetailsMenu<cDebugLobbyScreen::OnLogin>.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void AccountDetailsMenu__AccountDetailsMenu1(void* object, int flags) {
    AccountLoginMenu* menu = (AccountLoginMenu*)object;
    cMenuItem__cMenuItem(&menu->mCancelItem, 2);
    cMenuItem__cMenuItem(&menu->mActionItem, 2);
    cMenuItem__cMenuItem(&menu->mPasswordItem, 2);
    cMenuItem__cMenuItem(&menu->mLoginNameItem, 2);
    cMenuItem__cMenuItem(&menu->mSpaceItem, 2);
    cMenuItem__cMenuItem(&menu->mTitleItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", AccountDetailsMenu__AccountDetailsMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Create Account" menu (vtable AccountDetailsMenu_vtbl, built by AccountDetailsMenu_AccountDetailsMenu).
 *
 * Same layout as the Login menu: destroys the six items from +0x1E4 down to +0x134 with cMenuItem__cMenuItem (flags 2),
 * then runs cMenu__cMenu with the caller's flags. The preview calls this class
 * AccountDetailsMenu<cDebugLobbyScreen::OnCreate>.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void AccountDetailsMenu__AccountDetailsMenu(void* object, int flags) {
    AccountDetailsMenu* menu = (AccountDetailsMenu*)object;
    cMenuItem__cMenuItem(&menu->mCancelItem, 2);
    cMenuItem__cMenuItem(&menu->mActionItem, 2);
    cMenuItem__cMenuItem(&menu->mPasswordItem, 2);
    cMenuItem__cMenuItem(&menu->mLoginNameItem, 2);
    cMenuItem__cMenuItem(&menu->mSpaceItem, 2);
    cMenuItem__cMenuItem(&menu->mTitleItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", AccountMenu__AccountMenu);
#ifdef SKIP_ASM
// The rows of an embedded account menu (the same teardown as AccountDetailsMenu__AccountDetailsMenu, flags 2).
static inline void destroyAccountDetailsMenu(AccountDetailsMenu* m)
{
    cMenuItem__cMenuItem(&m->mCancelItem, 2);
    cMenuItem__cMenuItem(&m->mActionItem, 2);
    cMenuItem__cMenuItem(&m->mPasswordItem, 2);
    cMenuItem__cMenuItem(&m->mLoginNameItem, 2);
    cMenuItem__cMenuItem(&m->mSpaceItem, 2);
    cMenuItem__cMenuItem(&m->mTitleItem, 2);
    cMenu__cMenu(m, 2);
}

/**
 * Destroys the debug lobby's "Login Method" menu (vtable AccountMenu_vtbl, built by AccountMenu_AccountMenu) with its two submenus.
 *
 * Tears down, innermost first, the menu's four items (+0x578, +0x55C, +0x544, +0x528), the embedded Login menu at
 * +0x32C (its items and cMenu base) and the Create Account menu at +0x130 (its items and cMenu base), all with flags 2,
 * then runs cMenu__cMenu on itself with the caller's flags. The debug front end's destructor (cDebugLobbyScreen__cDebugLobbyScreen) calls it
 * for its member at +0x70. The preview calls this class AccountMenu<OnCreate, OnLogin>.
 *
 * @param flags  g++ destructor flags passed on to the last cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void AccountMenu__AccountMenu(AccountMenu* self, int flags)
{
    cMenuItem__cMenuItem(&self->mLoginItem, 2);
    cMenuItem__cMenuItem(&self->mCreateAccountItem, 2);
    cMenuItem__cMenuItem(&self->mSpaceItem, 2);
    cMenuItem__cMenuItem(&self->mTitleItem, 2);
    destroyAccountDetailsMenu(&self->mLoginMenu);
    destroyAccountDetailsMenu(&self->mCreateAccountMenu);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", DeletePersonaMenu__DeletePersonaMenu);
#ifdef SKIP_ASM
struct VEnt { short delta; short idx; void (*fn)(void*, int); };

/**
 * Destroys the debug lobby's "Delete Persona" menu (vtable DeletePersonaMenu_vtbl, built by DeletePersonaMenu_DeletePersonaMenu).
 *
 * Destroys the four command items at +0x168 (0x24 bytes each) in reverse order through each item's virtual destructor
 * (the vtable at +0x10 of the item, with the entry's this adjustment), then the spacer (+0x150) and the title (+0x134)
 * with cMenuItem__cMenuItem, and finally cMenu__cMenu with the caller's flags. The preview calls this class
 * DeletePersonaMenu<cDebugLobbyScreen::OnDeletePersona>.
 *
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void DeletePersonaMenu__DeletePersonaMenu(DeletePersonaMenu* self, int flags) {
    if (((&self->mPersonaItems[0])) != 0) {
        cCommandMenuItem *end = ((&self->mPersonaItems[0])) + 4;
        cCommandMenuItem *elem = end;
        while (((&self->mPersonaItems[0])) != elem) {
            elem--;
#if RETAIL_VTABLES
            ((VEnt*)VPTR_OF(cMenuItem, elem))[1].fn(vthis(elem, ((VEnt*)VPTR_OF(cMenuItem, elem))[1]), 0);
#else
            elem->~cCommandMenuItem();
#endif /* RETAIL_VTABLES */
        }
    }
    cMenuItem__cMenuItem(&self->mSpaceItem, 2);
    cMenuItem__cMenuItem(&self->mTitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", CreatePersonaMenu__CreatePersonaMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Create Persona" menu (vtable CreatePersonaMenu_vtbl, built by CreatePersonaMenu_CreatePersonaMenu).
 *
 * Destroys its four items (+0x194 Create, +0x168 persona name, +0x150 spacer, +0x134 title) with cMenuItem__cMenuItem
 * (flags 2), then runs cMenu__cMenu with the caller's flags. The preview calls this class
 * CreatePersonaMenu<cDebugLobbyScreen::OnCreatePersona>.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void CreatePersonaMenu__CreatePersonaMenu(void* object, int flags) {
    CreatePersonaMenu* menu = (CreatePersonaMenu*)object;
    cMenuItem__cMenuItem(&menu->mCreateItem, 2);
    cMenuItem__cMenuItem(&menu->mPersonaNameItem, 2);
    cMenuItem__cMenuItem(&menu->mSpaceItem, 2);
    cMenuItem__cMenuItem(&menu->mTitleItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", PersonaMenu__PersonaMenu);
#ifdef SKIP_ASM
#if RETAIL_VTABLES
// From peak3project's fork (github.com/peak3project/ssx3).
// PersonaMenu<cDebugLobbyScreen::OnSelectPersona, OnCreatePersona, OnDeletePersona>::~PersonaMenu (prototype name);
// the compiler-generated member cleanup of a real class layout. Member classes are stand-ins named by their dtors.
struct cMenuPart_DD0C8 {                    // dtor cMenuItem__cMenuItem
    char pad[0x18];
    ~cMenuPart_DD0C8();
};
struct cMenuBase_DD0C8 {                    // dtor cMenu__cMenu
    char pad[0x130];
    ~cMenuBase_DD0C8();
};
struct cItemBase_DD0C8 {
    char pad[0x10];
    virtual ~cItemBase_DD0C8();
};
struct cItem_DD0C8 : cItemBase_DD0C8 {
    char pad2[0x10];
};
struct cSubMenu_DD0C8 : cMenuBase_DD0C8 {
    char pad134[0x4];
    cMenuPart_DD0C8 part134;                // 0x134
    char pad14C[0x4];
    cMenuPart_DD0C8 part150;                // 0x150
    cItem_DD0C8 items[4];                   // 0x168
};
struct cPartMenu_DD0C8 : cMenuBase_DD0C8 {
    char pad130[0x4];
    cMenuPart_DD0C8 part134;                // 0x134
    char pad14C[0x4];
    cMenuPart_DD0C8 part150;                // 0x150
    cMenuPart_DD0C8 part168;                // 0x168
    char pad180[0x14];
    cMenuPart_DD0C8 part194;                // 0x194
    char pad1AC[0xC];
};
struct cPersonaMenu_DD0C8 : cMenuBase_DD0C8 {
    cPartMenu_DD0C8 menu130;                // 0x130
    cSubMenu_DD0C8 sub2E8;                  // 0x2E8
    char pad4E0[0x4];
    cMenuPart_DD0C8 part4E4;                // 0x4E4
    char pad4FC[0x4];
    cMenuPart_DD0C8 part500;                // 0x500
    cItem_DD0C8 items518[4];                // 0x518
    cMenuPart_DD0C8 part5A8;                // 0x5A8
    char pad5C0[0x4];
    cMenuPart_DD0C8 part5C4;                // 0x5C4
    ~cPersonaMenu_DD0C8();
};

/**
 * Destroys the debug lobby's "Select Persona" menu (vtable PersonaMenu_vtbl, built by PersonaMenu_PersonaMenu) with its two submenus.
 *
 * A compiler-generated destructor: it destroys the menu's own items (the Create/Delete Persona submenu items at +0x5C4
 * and +0x5A8, the four persona items at +0x518 through their virtual destructors, the spacer and the title), then the
 * embedded Delete Persona menu at +0x2E8 and the Create Persona menu at +0x130, and finally the cMenu base, freeing the
 * object when the g++ delete flag is set. The preview calls this class PersonaMenu<cDebugLobbyScreen::OnSelectPersona,
 * OnCreatePersona, OnDeletePersona>.
 */
cPersonaMenu_DD0C8::~cPersonaMenu_DD0C8()
{
}
// PORT: the compiler names these dtors _$_<len><Class>; map them to the address-derived names.
__asm__(".globl PersonaMenu__PersonaMenu\n.type PersonaMenu__PersonaMenu,@function\nPersonaMenu__PersonaMenu = _$_18cPersonaMenu_DD0C8\n.size PersonaMenu__PersonaMenu,0x18C\n");
__asm__("_$_15cMenuPart_DD0C8 = _$_9cMenuItem\n_$_15cMenuBase_DD0C8 = _$_5cMenu\n");
#else
/**
 * Destroys the debug lobby's "Select Persona" menu with its two submenus.
 *
 * A compiler-generated destructor: it destroys the menu's own items (the Create/Delete Persona submenu items, the four
 * persona items, the spacer and the title), then the embedded Delete Persona and Create Persona menus, and finally the
 * cMenu base. The PS2 build compiles it from the view above (cPersonaMenu_DD0C8).
 */
PersonaMenu::~PersonaMenu()
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", LobbyMenu__LobbyMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Select Room" menu (vtable LobbyMenu_vtbl, built by LobbyMenu_LobbyMenu).
 *
 * Destroys the twelve room items at +0x168 in reverse order through their virtual destructors, then the spacer (+0x150)
 * and the title (+0x134) with cMenuItem__cMenuItem, and finally cMenu__cMenu with the caller's flags. The preview calls
 * this class LobbyMenu<cDebugLobbyScreen::OnSelectRoom>.
 *
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void LobbyMenu__LobbyMenu(LobbyMenu* self, int flags) {
    if (((&self->mRoomItems[0])) != 0) {
        cCommandMenuItem *end = ((&self->mRoomItems[0])) + 12;
        cCommandMenuItem *elem = end;
        while (((&self->mRoomItems[0])) != elem) {
            elem--;
#if RETAIL_VTABLES
            ((VEnt*)VPTR_OF(cMenuItem, elem))[1].fn(vthis(elem, ((VEnt*)VPTR_OF(cMenuItem, elem))[1]), 0);
#else
            elem->~cCommandMenuItem();
#endif /* RETAIL_VTABLES */
        }
    }
    cMenuItem__cMenuItem(&self->mSpaceItem, 2);
    cMenuItem__cMenuItem(&self->mTitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", RoomMenu__RoomMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Room Occupants" menu (vtable RoomMenu_vtbl, built by RoomMenu_RoomMenu).
 *
 * Destroys the "Chat" item (+0x4CC), the 24 occupant items at +0x16C in reverse order through their virtual
 * destructors, the spacer (+0x154) and the title (+0x138), then runs cMenu__cMenu with the caller's flags. The preview
 * calls this class RoomMenu<cDebugLobbyScreen::OnSelectUser, OnChat>.
 *
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void RoomMenu__RoomMenu(RoomMenu* self, int flags) {
    cMenuItem__cMenuItem(&self->mChatItem, 2);
    if (((&self->mUserItems[0])) != 0) {
        cCommandMenuItem *elem = ((&self->mUserItems[0])) + 24;
        while (((&self->mUserItems[0])) != elem) {
            elem--;
#if RETAIL_VTABLES
            ((VEnt*)VPTR_OF(cMenuItem, elem))[1].fn(vthis(elem, ((VEnt*)VPTR_OF(cMenuItem, elem))[1]), 0);
#else
            elem->~cCommandMenuItem();
#endif /* RETAIL_VTABLES */
        }
    }
    cMenuItem__cMenuItem(&self->mSpaceItem, 2);
    cMenuItem__cMenuItem(&self->mTitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", ChatMenu__ChatMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Chat Menu" (vtable ChatMenu_vtbl, built by ChatMenu_ChatMenu).
 *
 * Destroys the 14 canned-message items at +0x194 in reverse order through their virtual destructors, then the chat
 * text-entry item (+0x168), the spacer (+0x150) and the title (+0x134) with cMenuItem__cMenuItem, and finally
 * cMenu__cMenu with the caller's flags. The preview calls this class ChatMenu<cDebugLobbyScreen::OnMessage>.
 *
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void ChatMenu__ChatMenu(ChatMenu* self, int flags) {
    if (((&self->mMessageItems[0])) != 0) {
        cCommandMenuItem *elem = ((&self->mMessageItems[0])) + 14;
        while (((&self->mMessageItems[0])) != elem) {
            elem--;
#if RETAIL_VTABLES
            ((VEnt*)VPTR_OF(cMenuItem, elem))[1].fn(vthis(elem, ((VEnt*)VPTR_OF(cMenuItem, elem))[1]), 0);
#else
            elem->~cCommandMenuItem();
#endif /* RETAIL_VTABLES */
        }
    }
    cMenuItem__cMenuItem(&self->mEnterChatItem, 2);
    cMenuItem__cMenuItem(&self->mSpaceItem, 2);
    cMenuItem__cMenuItem(&self->mTitleItem, 2);
    cMenu__cMenu(self, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", ChallengeResponseMenu__ChallengeResponseMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's challenge menu (vtable ChallengeResponseMenu_vtbl, built by ChallengeResponseMenu_ChallengeResponseMenu).
 *
 * Destroys its six items in reverse order (+0x1C8 Decline, +0x1A4 Accept, +0x18C spacer, +0x170 empty line, +0x154
 * "by", +0x138 "You've been Challenged!") with cMenuItem__cMenuItem (flags 2), then runs cMenu__cMenu with the caller's
 * flags. The preview calls this class ChallengeResponseMenu<OnAcceptChallenge, OnDeclineChallenge>.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void ChallengeResponseMenu__ChallengeResponseMenu(void* object, int flags) {
    ChallengeResponseMenu* menu = (ChallengeResponseMenu*)object;
    cMenuItem__cMenuItem(&menu->mDeclineItem, 2);
    cMenuItem__cMenuItem(&menu->mAcceptItem, 2);
    cMenuItem__cMenuItem(&menu->mSpaceItem, 2);
    cMenuItem__cMenuItem(&menu->mChallengerItem, 2);
    cMenuItem__cMenuItem(&menu->mByItem, 2);
    cMenuItem__cMenuItem(&menu->mTitleItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", AbortMenu__AbortMenu);
#ifdef SKIP_ASM
/**
 * Destroys the debug lobby's "Abort" menu (vtable AbortMenu_vtbl, built by AbortMenu_AbortMenu): its one item, then the menu.
 *
 * Destroys the command item at +0x134 with cMenuItem__cMenuItem (flags 2), then runs cMenu__cMenu with the caller's
 * flags. The preview calls this class AbortMenu<cDebugLobbyScreen::OnAbortChallenge>.
 *
 * @param object  the menu
 * @param flags  g++ destructor flags passed on to cMenu__cMenu; bit 0 set frees the menu
 */
extern "C" void AbortMenu__AbortMenu(void* object, int flags) {
    AbortMenu* menu = (AbortMenu*)object;
    cMenuItem__cMenuItem(&menu->mAbortItem, 2);
    cMenu__cMenu(menu, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEInput_cFEInput);
#ifdef SKIP_ASM
/**
 * Constructs a front-end input reader: no key ready, no keys, no input device.
 *
 * Clears the pad-number byte at +0x4, stores cFEInput_vtbl at +0x8 and zeroes the words at +0xC (key ready), +0x10
 * (virtual key), +0x14 (ASCII key) and +0x18 (input device pointer). The load screens build the same object inline.
 */
cFEInput::cFEInput()
{
    mPadNum = 0;
    mpInput = 0;
    mbKeyReady = 0;
    miVKey = 0;
    miAsciiKey = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_8cFEInput);
#ifdef SKIP_ASM
/**
 * Destroys the front end's input interface; it owns nothing of its own, so its cUIInput part does the work and g++
 * frees it when asked.
 */
cFEInput::~cFEInput()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEInput_getKeyReady);
#ifdef SKIP_ASM
/**
 * Tells whether a typed key is waiting: the key-ready flag at +0xC (On Tour mbKeyReady).
 *
 * @param input  the input (this)
 * @return nonzero when a key is ready
 */
extern "C" int cFEInput_getKeyReady(cFEInput* input) {
    return (input->mbKeyReady);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEInput_getVKey);
#ifdef SKIP_ASM
/**
 * Returns the virtual key code of the last typed key: +0x10 (On Tour miVKey).
 *
 * @return the virtual key code
 */
int cFEInput::getVKey() const
{
    return (miVKey);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEInput_getAsciiKey);
#ifdef SKIP_ASM
/**
 * Returns the character code of the last typed key: +0x14 (On Tour miAsciiKey).
 *
 * @return the character code
 */
int cFEInput::getAsciiKey() const
{
    return (miAsciiKey);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEInput_getInput);
#ifdef SKIP_ASM
/**
 * Returns the front-end input's input device, mpInput (+0x18), which cFEInput_cFEInput clears.
 *
 * It follows cFEInput's out-of-line getters (cFEInput_getKeyReady, getVKey, getAsciiKey).
 *
 * @return the input device
 */
cInput* cFEInput::getInput()
{
    return mpInput;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", tAttrScreen_tAttrScreen);
#ifdef SKIP_ASM
/**
 * Constructs a UI screen's attribute word: sets bit 0 and clears bit 1, leaving the other bits.
 *
 * cUIScreen_cUIScreen and the screen-keyboard constructors call it on +0x14 of the screen; On Tour's tAttrScreen has
 * mFocused in bit 0 and mBufferAlloc in bit 1.
 *
 * @param attr  the attribute word (this)
 * @return @p attr
 */
extern "C" unsigned short *tAttrScreen_tAttrScreen(unsigned short *attr) {
    *attr = (*attr | 1) & 0xFFFD;
    return attr;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard__cScreenKeyboard);
#ifdef SKIP_ASM
/**
 * Destroys an on-screen keyboard (vtable cScreenKeyboard_vtbl): chains straight to cUIScreen__cUIScreen.
 *
 * @param screen  the keyboard (its cUIScreen base)
 * @param flags  g++ destructor flags, passed on
 */
extern "C" void cScreenKeyboard__cScreenKeyboard(cUIScreen* screen, int flags) {
    cUIScreen__cUIScreen(screen, flags);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_cScreenKeyboard);
#ifdef SKIP_ASM
extern "C" void cList_cList(void *);
extern "C" int cUIThing_cUIThing(void *, int, int);

#if RETAIL_VTABLES
/**
 * Constructs an on-screen keyboard's cUIScreen part with no owning state.
 *
 * Links the list node to itself (+0x0, +0x4), zeroes the buffer and header pointers (+0xC, +0x10), stores
 * cUIScreen_vtbl, builds the attribute word (tAttrScreen_tAttrScreen, +0x14) and the thread list (cList_cList, +0x18), zeroes the
 * keyframe, object-block and object-list pointers (+0x34..+0x3C), builds the root group (cUIThing_cUIThing at +0x40,
 * cUIGroup_vtbl at +0x48, its cList at +0xB4), zeroes the state pointer at +0xD0 and finally stores the keyboard vtable
 * cScreenKeyboard_vtbl. Unlike cScreenKeyboard_cScreenKeyboard1 it sets none of the keyboard's own fields.
 *
 * @return @p self
 */
extern "C" void *cScreenKeyboard_cScreenKeyboard(cScreenKeyboard* self) {
    self->mpNext = (cListNode*)self;
    self->mpPrev = (cListNode*)self;
    self->mpBuffer = 0;
    self->mpScreenHeader = 0;
    VPTR_OF(cListNode, self) = (void**)cUIScreen_vtbl;
    tAttrScreen_tAttrScreen((unsigned short*)(&self->mAttrScreen));
    cList_cList(&self->mThreads);
    self->mpKeyframeBlock = 0;
    self->mpObjectBlock = 0;
    self->mppObjectList = 0;
    cUIThing_cUIThing(&self->mRootGroup, 0, 0);
    VPTR_OF(cListNode, &self->mRootGroup) = (void**)cUIGroup_vtbl;
    cList_cList(&self->mRootGroup.mList);
    self->mpState = 0;
    VPTR_OF(cListNode, self) = (void**)cScreenKeyboard_vtbl;
    return ((char*)self);
}
#else
/**
 * Constructs an on-screen keyboard with no owning state: only its cUIScreen part; unlike the state constructor it sets
 * none of the keyboard's own fields.
 */
cScreenKeyboard::cScreenKeyboard() : cUIScreen(0)
{
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_getInputText);
#ifdef SKIP_ASM
/**
 * Returns the on-screen keyboard's input text buffer at +0xEC.
 *
 * @param screen  the keyboard (vtable cScreenKeyboard_vtbl)
 * @return @p screen + 0xEC
 */
extern "C" int cScreenKeyboard_getInputText(int screen) {
    return screen + 236;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_getCurrentKey);
#ifdef SKIP_ASM
/**
 * Returns the on-screen keyboard's current key, the word at +0x170 (cScreenKeyboard_cScreenKeyboard1 starts it at 10).
 *
 * @return the word at +0x170
 */
int cScreenKeyboard::getCurrentKey()
{
    return (mCurrentKey);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_setIncludeNumbers);
#ifdef SKIP_ASM
/**
 * Sets the on-screen keyboard's word at +0xD8 (cScreenKeyboard_cScreenKeyboard1 starts it at 0).
 *
 * @param includeNumbers  the new value
 */
void cScreenKeyboard::setIncludeNumbers(bool includeNumbers)
{
    mIncludeNumbers = includeNumbers;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_setIncludeShift);
#ifdef SKIP_ASM
/**
 * Sets the on-screen keyboard's word at +0xDC (cScreenKeyboard_cScreenKeyboard1 starts it at 0).
 *
 * @param includeShift  the new value
 */
void cScreenKeyboard::setIncludeShift(bool includeShift)
{
    mIncludeShift = includeShift;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_setIncludeSpace);
#ifdef SKIP_ASM
/**
 * Sets the on-screen keyboard's word at +0xE0 (cScreenKeyboard_cScreenKeyboard1 starts it at 0).
 *
 * @param includeSpace  the new value
 */
void cScreenKeyboard::setIncludeSpace(bool includeSpace)
{
    mIncludeSpace = includeSpace;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_cursorRight);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's text cursor one place right, unless that would reach the length limit.
 *
 * Increments the cursor position at +0x16C only while the result stays below the limit at +0xD4 (cScreenKeyboard_cScreenKeyboard1 sets
 * 45).
 *
 */
void cScreenKeyboard::cursorRight()
{
    int temp_3;

    temp_3 = mCursorPos + 1;
    if (temp_3 < (mMaxChars)) {
        mCursorPos = temp_3;
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_cursorLeft);
#ifdef SKIP_ASM
/**
 * Moves the on-screen keyboard's text cursor one place left, unless it is already at 0.
 *
 * Decrements the cursor position at +0x16C when it is above 0.
 *
 */
void cScreenKeyboard::cursorLeft()
{
    int temp_2;

    temp_2 = mCursorPos;
    if (temp_2 > 0) {
        mCursorPos = (int) (temp_2 - 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState);
#ifdef SKIP_ASM
/**
 * Constructs a front-end state with no UI engine: runs cUIState's constructor (cUIState_cUIState) with a null engine, then
 * stores cFEState's vtable cFEState_vtbl at +0x8.
 *
 * @return @p self
 */
extern "C" void* cFEState_cFEState(cFEState* self) {
    return new (self) cFEState;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState1);
#ifdef SKIP_ASM
/**
 * Constructs a front-end state for a UI engine: runs cUIState's one-argument constructor (cUIState_cUIState), then stores
 * cFEState's vtable cFEState_vtbl at +0x8.
 *
 * The engine argument passes through untouched in the second argument register.
 *
 * @param engine  the UI engine the state runs on
 * @return @p self
 */
extern "C" void* cFEState_cFEState1(cFEState* self, cUIEngine* engine) {
    return new (self) cFEState(engine);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState2);
#ifdef SKIP_ASM
/**
 * Constructs a front-end state for a UI engine and a parent state: runs cUIState's two-argument constructor
 * (cUIState_cUIState1), then stores cFEState's vtable cFEState_vtbl at +0x8.
 *
 * The engine and parent arguments pass through untouched in the argument registers.
 *
 * @param engine  the UI engine the state runs on
 * @param parent  the parent state
 * @return @p self
 */
extern "C" void* cFEState_cFEState2(cFEState* self, cUIEngine* engine, cUIState* parent) {
    return new (self) cFEState(engine, parent);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState__cFEState);
#ifdef SKIP_ASM
extern "C" void* cUIState__cUIState_DD750(void*) __asm__("_$_8cUIState");

/**
 * Destroys a front-end state: restores cFEState's vtable cFEState_vtbl at +0x8 and runs cUIState's destructor
 * (cUIState__cUIState).
 *
 * The g++ delete flags pass through in the second argument register. cFEStateLodge, cFEStateLodgeRiderDetail,
 * cFEStateBuyAttrib, cFEStateCareerStats and cFEStateCredits destructors call it as their base destructor.
 */
extern "C" void cFEState__cFEState(cFEState* self) {
#if RETAIL_VTABLES
    VPTR_OF(cListNode, self) = cFEState_vtbl;
    cUIState__cUIState_DD750(self);
#else
    self->cFEState::~cFEState();
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState_setControllerFilter);
#ifdef SKIP_ASM
extern "C" int cFECustom_getPlayerCtrlMask(int, char);

/**
 * Narrows a front-end state's controller filter to the controllers no user claims.
 *
 * Starts from 0xFF and, for each user 0 .. @p n - 1, clears the bits of that user's controller mask, read with
 * cFECustom_getPlayerCtrlMask from the front-end handler (the first word of the UI engine at +0x10); stores the result in mCtrlBits
 * (+0x15).
 *
 * @param n  number of users whose masks to remove
 */
void cFEState::setControllerFilter(signed char n)
{
    int i = 0;
    int mask = 0xFF;
    int realFe = *(int*)mpEngine;
    if (n > 0) {
        do {
            mask &= ~cFECustom_getPlayerCtrlMask(realFe, i);
            i++;
        } while (i < n);
    }
    mCtrlBits = mask;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEState_setControllerMask);
#ifdef SKIP_ASM
extern "C" void cFECustom_setPlayerCtrlMask(int, char, unsigned char);

/**
 * Gives one user one controller: sets the user's controller mask to the single bit for @p controllerNum.
 *
 * Calls cFECustom_setPlayerCtrlMask on the front-end handler (the first word of the UI engine at +0x10) with @p userNum and 1
 * << @p controllerNum.
 *
 * @param userNum  the user
 * @param controllerNum  the controller port
 */
void cFEState::setControllerMask(signed char userNum, signed char controllerNum)
{
    cFECustom_setPlayerCtrlMask(*((int*)mpEngine), userNum, (1 << controllerNum) & 0xFF);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateCharSelect);
#ifdef SKIP_ASM
/**
 * Destroys the character select screen; it owns nothing of its own, so its cFEState and cUIState parts do the work and
 * free it when asked.
 */
cFEStateCharSelect::~cFEStateCharSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateCheatCharSelect);
#ifdef SKIP_ASM
/**
 * Destroys the cheat character select front-end state; it owns nothing of its own, so its cFEState and cUIState parts
 * do the work and free it when asked.
 */
cFEStateCheatCharSelect::~cFEStateCheatCharSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCheatCharSelect_isDone);
#ifdef SKIP_ASM
/**
 * Tells whether the cheat character select has finished: returns the word at +0x74 (On Tour's mDone).
 *
 * @return non-zero once a choice has been made
 */
int cFEStateCheatCharSelect::isDone()
{
    return (mDone);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCheatCharSelect_getCheatCharID);
#ifdef SKIP_ASM
/**
 * Returns the cheat character select's chosen character, the word at +0x70 (On Tour's mCheatCharID).
 *
 * @return the chosen character id
 */
int cFEStateCheatCharSelect::getCheatCharID()
{
    return (mCheatCharID);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateCharSetup);
#ifdef SKIP_ASM
/**
 * Destroys the character setup front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the
 * work and free it when asked.
 */
cFEStateCharSetup::~cFEStateCharSetup()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRiderDetail);
#ifdef SKIP_ASM
/**
 * Destroys the rider detail front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateRiderDetail::~cFEStateRiderDetail()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateUberTrick);
#ifdef SKIP_ASM
/**
 * Destroys the store's uber trick screen; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateUberTrick::~cFEStateUberTrick()
{
}
#endif

/**
 * Does nothing: the uber-trick state's onMenuGainFocus (slot 0x6C of its vtable cFEStateUberTrick_vtbl).
 */
void cFEStateUberTrick::onMenuGainFocus(cUIGroup*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupType);
#ifdef SKIP_ASM
/**
 * Sets a popup description's type, meType (+0x0).
 *
 * @param popupType  the type, an ePopupType: -1 entry box, 0 no buttons, 1..5 options
 */
void cPopupInfo::setPopupType(ePopupType popupType)
{
    meType = popupType;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupType);
#ifdef SKIP_ASM
/**
 * Returns a popup description's type, meType (+0x0).
 *
 * @return the popup type, an ePopupType
 */
int cPopupInfo::getPopupType()
{
    return meType;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setMiscData);
#ifdef SKIP_ASM
/**
 * Sets the id a popup reports back to its owner, miMiscData (+0x94).
 *
 * @param miscData  the value to report back
 */
void cPopupInfo::setMiscData(int miscData)
{
    miMiscData = miscData;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getMiscData);
#ifdef SKIP_ASM
/**
 * Returns the id a popup reports back to its owner, miMiscData (+0x94).
 *
 * @return miMiscData
 */
int cPopupInfo::getMiscData()
{
    return (miMiscData);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPassUpdate);
#ifdef SKIP_ASM
/**
 * Sets whether the popup lets the state below it keep updating, mbPassUpdate (+0x98).
 *
 * @param passUpdate  non-zero to keep updating the parent state
 */
void cPopupInfo::setPassUpdate(bool passUpdate)
{
    mbPassUpdate = passUpdate;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPassUpdate);
#ifdef SKIP_ASM
/**
 * Returns whether the popup lets the state below it keep updating, mbPassUpdate (+0x98).
 *
 * @return mbPassUpdate
 */
int cPopupInfo::getPassUpdate()
{
    return (mbPassUpdate);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setOffset);
#ifdef SKIP_ASM
/**
 * Sets a popup description's screen offset, mvOffset (+0x9C), from a vector passed by value.
 *
 * @param offset  the offset (x, y, z)
 */
void cPopupInfo::setOffset(t3Vector offset)
{
    mvOffset = offset;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getOffset);
#ifdef SKIP_ASM
/**
 * Returns a popup description's screen offset, mvOffset (+0x9C), by value.
 *
 * Copies the three words into the caller's result buffer.
 *
 * @param dst  the result buffer (the hidden return-value pointer)
 * @param src  the popup description (cPopupInfo)
 * @return @p dst
 */
extern "C" t3Vector* cPopupInfo_getOffset(t3Vector* dst, cPopupInfo* src) {
    *dst = src->mvOffset;
    return dst;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setDefaultOption);
#ifdef SKIP_ASM
/**
 * Sets the option a popup starts on, miDefaultOption (+0xAC).
 *
 * @param defaultOption  the option index (clear() sets -1)
 */
void cPopupInfo::setDefaultOption(int defaultOption)
{
    miDefaultOption = defaultOption;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getDefaultOption);
#ifdef SKIP_ASM
/**
 * Returns the option a popup starts on, miDefaultOption (+0xAC).
 *
 * @return miDefaultOption
 */
int cPopupInfo::getDefaultOption()
{
    return (miDefaultOption);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setReceivePrevCommand);
#ifdef SKIP_ASM
/**
 * Sets whether the popup reacts to the back command, mbReceivePrev (+0xA8).
 *
 * @param receivePrev  non-zero to receive the back command (clear() sets 1)
 */
void cPopupInfo::setReceivePrevCommand(bool receivePrev)
{
    mbReceivePrev = receivePrev;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getReceivePrevCommand);
#ifdef SKIP_ASM
/**
 * Returns whether the popup reacts to the back command, mbReceivePrev (+0xA8).
 *
 * @return mbReceivePrev
 */
int cPopupInfo::getReceivePrevCommand()
{
    return (mbReceivePrev);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setLayerOffset);
#ifdef SKIP_ASM
/**
 * Sets a popup's draw-layer offset, miLayerOffset (+0x90).
 *
 * @param layerOffset  the layer offset
 */
void cPopupInfo::setLayerOffset(int layerOffset)
{
    miLayerOffset = layerOffset;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getLayerOffset);
#ifdef SKIP_ASM
/**
 * Returns a popup's draw-layer offset, miLayerOffset (+0x90).
 *
 * @return miLayerOffset
 */
int cPopupInfo::getLayerOffset()
{
    return (miLayerOffset);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setBackgroundType);
#ifdef SKIP_ASM
/**
 * Sets a popup's background style, meBackgroundType (+0xC0).
 *
 * @param backgroundType  the background (0 online, 1 blue, 2 black)
 */
void cPopupInfo::setBackgroundType(ePopupBackground backgroundType)
{
    meBackgroundType = backgroundType;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getBackgroundType);
#ifdef SKIP_ASM
/**
 * Returns a popup's background style, meBackgroundType (+0xC0).
 *
 * @return meBackgroundType
 */
int cPopupInfo::getBackgroundType()
{
    return (meBackgroundType);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setMaxCharacters);
#ifdef SKIP_ASM
/**
 * Sets the most characters a popup's entry box takes, miMaxChars (+0xC4).
 *
 * @param maxChars  the character limit
 */
void cPopupInfo::setMaxCharacters(int maxChars)
{
    miMaxChars = maxChars;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getMaxCharacters);
#ifdef SKIP_ASM
/**
 * Returns the most characters a popup's entry box takes, miMaxChars (+0xC4).
 *
 * @return miMaxChars
 */
int cPopupInfo::getMaxCharacters()
{
    return (miMaxChars);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setMinBackgroundSize);
#ifdef SKIP_ASM
/**
 * Sets a popup's minimum background size, mfMinSize (+0xB0).
 *
 * @param fparg0  the minimum size
 */
void cPopupInfo::setMinBackgroundSize(float fparg0)
{
    mfMinSize = fparg0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getMinBackgroundSize);
#ifdef SKIP_ASM
/**
 * Returns a popup's minimum background size, mfMinSize (+0xB0).
 *
 * @return mfMinSize
 */
float cPopupInfo::getMinBackgroundSize()
{
    return (mfMinSize);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setUseCenterAlignedOptions);
#ifdef SKIP_ASM
/**
 * Sets whether a popup centres its options, mbCenterOptions (+0xB8).
 *
 * @param centerOptions  non-zero to centre the options
 */
void cPopupInfo::setUseCenterAlignedOptions(int centerOptions)
{
    mbCenterOptions = centerOptions;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getUseCenterAlignedOptions);
#ifdef SKIP_ASM
/**
 * Returns whether a popup centres its options, mbCenterOptions (+0xB8).
 *
 * @return mbCenterOptions
 */
int cPopupInfo::getUseCenterAlignedOptions()
{
    return (mbCenterOptions);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setUseCenterAlignedText);
#ifdef SKIP_ASM
/**
 * Sets whether a popup centres its text, mbCenterText (+0xBC).
 *
 * @param centerText  non-zero to centre the text (clear() sets 1)
 */
void cPopupInfo::setUseCenterAlignedText(int centerText)
{
    mbCenterText = centerText;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getUseCenterAlignedText);
#ifdef SKIP_ASM
/**
 * Returns whether a popup centres its text, mbCenterText (+0xBC).
 *
 * @return mbCenterText
 */
int cPopupInfo::getUseCenterAlignedText()
{
    return (mbCenterText);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupMessage);
#ifdef SKIP_ASM
/**
 * Sets a popup's message to an ASCII string: mtMessage (+0x4) becomes type 2 with the string pointer at +0x8.
 *
 * @param message  the ASCII string
 */
void cPopupInfo::setPopupMessage(unsigned int message)
{
    mtMessage.ui = message;
    mtMessage.eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupMessage1);
#ifdef SKIP_ASM
/**
 * Sets a popup's message to a Unicode string: mtMessage (+0x4) becomes type 1 with the string pointer at +0x8.
 *
 * @param message  the 16-bit string
 */
void cPopupInfo::setPopupMessage1(unsigned int message)
{
    mtMessage.ui = message;
    mtMessage.eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupMessage2);
#ifdef SKIP_ASM
/**
 * Sets a popup's message to a localised text id: mtMessage (+0x4) becomes type 3 with the id at +0x8.
 *
 * @param messageId  the text hash id
 */
void cPopupInfo::setPopupMessage2(unsigned int messageId)
{
    mtMessage.ui = messageId;
    mtMessage.eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupMessage3);
#ifdef SKIP_ASM
/**
 * Copies a whole popup element (type and value, 8 bytes) into a popup's message, mtMessage (+0x4).
 *
 * @param src  the element to copy (tPopupElement)
 */
void cPopupInfo::setPopupMessage3(const tPopupElement* src)
{
    mtMessage = *src;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupMessage);
#ifdef SKIP_ASM
/**
 * Returns a popup's message element, mtMessage (+0x4).
 *
 * @param popupInfo  the popup description (cPopupInfo)
 * @return @p popupInfo + 4
 */
extern "C" int cPopupInfo_getPopupMessage(int popupInfo) {
    return popupInfo + 4;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupTitle);
#ifdef SKIP_ASM
/**
 * Sets a popup's title to an ASCII string: mtTitle (+0xC) becomes type 2 with the string pointer at +0x10.
 *
 * @param title  the ASCII string
 */
void cPopupInfo::setPopupTitle(unsigned int title)
{
    mtTitle.ui = title;
    mtTitle.eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupTitle1);
#ifdef SKIP_ASM
/**
 * Sets a popup's title to a Unicode string: mtTitle (+0xC) becomes type 1 with the string pointer at +0x10.
 *
 * @param title  the 16-bit string
 */
void cPopupInfo::setPopupTitle1(unsigned int title)
{
    mtTitle.ui = title;
    mtTitle.eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupTitle2);
#ifdef SKIP_ASM
/**
 * Sets a popup's title to a localised text id: mtTitle (+0xC) becomes type 3 with the id at +0x10.
 *
 * @param titleId  the text hash id
 */
void cPopupInfo::setPopupTitle2(unsigned int titleId)
{
    mtTitle.ui = titleId;
    mtTitle.eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupTitle3);
#ifdef SKIP_ASM
/**
 * Copies a whole popup element (type and value) into a popup's title, mtTitle (+0xC).
 *
 * @param src  the element to copy (tPopupElement)
 */
void cPopupInfo::setPopupTitle3(const tPopupElement* src)
{
    mtTitle = *src;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupTitle);
#ifdef SKIP_ASM
/**
 * Returns a popup's title element, mtTitle (+0xC).
 *
 * @param popupInfo  the popup description (cPopupInfo)
 * @return @p popupInfo + 0xC
 */
extern "C" int cPopupInfo_getPopupTitle(int popupInfo) {
    return popupInfo + 0xC;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxTitle);
#ifdef SKIP_ASM
/**
 * Sets a popup's entry-box title to an ASCII string: mtEntryBoxTitle (+0x14) becomes type 2 with the pointer at +0x18.
 *
 * @param entryBoxTitle  the ASCII string
 */
void cPopupInfo::setPopupEntryBoxTitle(unsigned int entryBoxTitle)
{
    mtEntryBoxTitle.ui = entryBoxTitle;
    mtEntryBoxTitle.eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxTitle1);
#ifdef SKIP_ASM
/**
 * Sets a popup's entry-box title to a Unicode string: mtEntryBoxTitle (+0x14) becomes type 1 with the pointer at +0x18.
 *
 * @param entryBoxTitle  the 16-bit string
 */
void cPopupInfo::setPopupEntryBoxTitle1(unsigned int entryBoxTitle)
{
    mtEntryBoxTitle.ui = entryBoxTitle;
    mtEntryBoxTitle.eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxTitle2);
#ifdef SKIP_ASM
/**
 * Sets a popup's entry-box title to a localised text id: mtEntryBoxTitle (+0x14) becomes type 3 with the id at +0x18.
 *
 * @param entryBoxTitleId  the text hash id
 */
void cPopupInfo::setPopupEntryBoxTitle2(unsigned int entryBoxTitleId)
{
    mtEntryBoxTitle.ui = entryBoxTitleId;
    mtEntryBoxTitle.eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxTitle3);
#ifdef SKIP_ASM
/**
 * Copies a whole popup element (type and value) into a popup's entry-box title, mtEntryBoxTitle (+0x14).
 *
 * @param src  the element to copy (tPopupElement)
 */
void cPopupInfo::setPopupEntryBoxTitle3(const tPopupElement* src)
{
    mtEntryBoxTitle = *src;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupEntryBoxTitle);
#ifdef SKIP_ASM
/**
 * Returns a popup's entry-box title element, mtEntryBoxTitle (+0x14).
 *
 * @param popupInfo  the popup description (cPopupInfo)
 * @return @p popupInfo + 0x14
 */
extern "C" int cPopupInfo_getPopupEntryBoxTitle(int popupInfo) {
    return popupInfo + 20;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxInitial);
#ifdef SKIP_ASM
/**
 * Sets the text a popup's entry box starts with to an ASCII string: mtEntryBoxInitial (+0x1C) becomes type 2 with the
 * pointer at +0x20.
 *
 * @param entryBoxInitial  the ASCII string
 */
void cPopupInfo::setPopupEntryBoxInitial(unsigned int entryBoxInitial)
{
    mtEntryBoxInitial.ui = entryBoxInitial;
    mtEntryBoxInitial.eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxInitial1);
#ifdef SKIP_ASM
/**
 * Sets the text a popup's entry box starts with to a Unicode string: mtEntryBoxInitial (+0x1C) becomes type 1 with the
 * pointer at +0x20.
 *
 * @param entryBoxInitial  the 16-bit string
 */
void cPopupInfo::setPopupEntryBoxInitial1(unsigned int entryBoxInitial)
{
    mtEntryBoxInitial.ui = entryBoxInitial;
    mtEntryBoxInitial.eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxInitial2);
#ifdef SKIP_ASM
/**
 * Sets the text a popup's entry box starts with to a localised text id: mtEntryBoxInitial (+0x1C) becomes type 3 with
 * the id at +0x20.
 *
 * @param entryBoxInitialId  the text hash id
 */
void cPopupInfo::setPopupEntryBoxInitial2(unsigned int entryBoxInitialId)
{
    mtEntryBoxInitial.ui = entryBoxInitialId;
    mtEntryBoxInitial.eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupEntryBoxInitial3);
#ifdef SKIP_ASM
/**
 * Copies a whole popup element (type and value) into the text a popup's entry box starts with, mtEntryBoxInitial
 * (+0x1C).
 *
 * @param src  the element to copy (tPopupElement)
 */
void cPopupInfo::setPopupEntryBoxInitial3(const tPopupElement* src)
{
    mtEntryBoxInitial = *src;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupEntryBoxInitial);
#ifdef SKIP_ASM
/**
 * Returns the element holding the text a popup's entry box starts with, mtEntryBoxInitial (+0x1C).
 *
 * @param popupInfo  the popup description (cPopupInfo)
 * @return @p popupInfo + 0x1C
 */
extern "C" int cPopupInfo_getPopupEntryBoxInitial(int popupInfo) {
    return popupInfo + 0x1C;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupPostPending);
#ifdef SKIP_ASM
/**
 * Sets a popup's "post pending" text to an ASCII string: mtPostPending (+0x4C) becomes type 2 with the pointer at
 * +0x50.
 *
 * @param postPending  the ASCII string
 */
void cPopupInfo::setPopupPostPending(unsigned int postPending)
{
    mtPostPending.ui = postPending;
    mtPostPending.eType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupPostPending1);
#ifdef SKIP_ASM
/**
 * Sets a popup's "post pending" text to a Unicode string: mtPostPending (+0x4C) becomes type 1 with the pointer at
 * +0x50.
 *
 * @param postPending  the 16-bit string
 */
void cPopupInfo::setPopupPostPending1(unsigned int postPending)
{
    mtPostPending.ui = postPending;
    mtPostPending.eType = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupPostPending2);
#ifdef SKIP_ASM
/**
 * Sets a popup's "post pending" text to a localised text id: mtPostPending (+0x4C) becomes type 3 with the id at +0x50.
 *
 * @param postPendingId  the text hash id
 */
void cPopupInfo::setPopupPostPending2(unsigned int postPendingId)
{
    mtPostPending.ui = postPendingId;
    mtPostPending.eType = 3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setPopupPostPending3);
#ifdef SKIP_ASM
/**
 * Copies a whole popup element (type and value) into a popup's "post pending" text, mtPostPending (+0x4C).
 *
 * @param src  the element to copy (tPopupElement)
 */
void cPopupInfo::setPopupPostPending3(const tPopupElement* src)
{
    mtPostPending = *src;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupPostPending);
#ifdef SKIP_ASM
/**
 * Returns a popup's "post pending" text element, mtPostPending (+0x4C).
 *
 * @param popupInfo  the popup description (cPopupInfo)
 * @return @p popupInfo + 0x4C
 */
extern "C" int cPopupInfo_getPopupPostPending(int popupInfo) {
    return popupInfo + 76;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_setDeferEventsFlag);
#ifdef SKIP_ASM
/**
 * Sets a popup description's mbDeferEventsFlag (+0xB4); the online states set it to 1.
 *
 * @param deferEvents  the new flag value
 */
void cPopupInfo::setDeferEventsFlag(int deferEvents)
{
    mbDeferEventsFlag = deferEvents;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getDeferEventsFlag);
#ifdef SKIP_ASM
/**
 * Returns a popup description's mbDeferEventsFlag (+0xB4).
 *
 * @return mbDeferEventsFlag
 */
int cPopupInfo::getDeferEventsFlag()
{
    return (mbDeferEventsFlag);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_cScreenPopup1);
#ifdef SKIP_ASM
/**
 * Constructs a screen popup with no engine and no parent (the default constructor).
 *
 * Runs cUIState's two-argument constructor (cUIState_cUIState1) with null engine and parent, stores cScreenPopup_vtbl at
 * +0x8, constructs the popup description info and sets the input and static text strings
 * (+0x2B0, +0x2B4) to the empty cBXString.
 */
cScreenPopup::cScreenPopup() : cUIState(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_getPopupInfo);
#ifdef SKIP_ASM
/**
 * Returns a screen popup's description, the cPopupInfo at +0xBC.
 *
 * @param screenPopup  the popup (cScreenPopup)
 * @return @p screenPopup + 0xBC
 */
extern "C" int cScreenPopup_getPopupInfo(int screenPopup) {
    return screenPopup + 188;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_setPassUpdate);
#ifdef SKIP_ASM
/**
 * Sets whether a screen popup lets the state below it keep updating, mbPassUpdate (+0x2C0).
 *
 * @param passUpdate  non-zero to keep updating the parent state
 */
void cScreenPopup::setPassUpdate(bool passUpdate)
{
    mbPassUpdate = passUpdate;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_getPassUpdate);
#ifdef SKIP_ASM
/**
 * Returns whether a screen popup lets the state below it keep updating, mbPassUpdate (+0x2C0).
 *
 * @return mbPassUpdate
 */
int cScreenPopup::getPassUpdate()
{
    return (mbPassUpdate);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_getEntryBoxText);
#ifdef SKIP_ASM
/**
 * Returns the text typed into a screen popup's entry box, the string mszInputText (+0x2B0).
 *
 * @return the input text
 */
char* cScreenPopup::getEntryBoxText()
{
    return mszInputText.Str;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_isShowing);
#ifdef SKIP_ASM
/**
 * Tells whether a screen popup is on screen: returns mbShowing (+0x2B8), which onCreateScreen sets and onDestroyScreen
 * clears.
 *
 * @return mbShowing
 */
int cScreenPopup::isShowing()
{
    return (mbShowing);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_cUIStateBuyPopup1);
#ifdef SKIP_ASM
/**
 * Constructs a buy popup with no engine and no parent (the default constructor).
 *
 * Runs cUIState's two-argument constructor (cUIState_cUIState1) with null engine and parent, stores cUIStateBuyPopup_vtbl
 * and clears the purchase description at +0x48 with cBuyPopupInfo_clear.
 */
cUIStateBuyPopup::cUIStateBuyPopup() : cFEState(0, 0)
{
    mInfo.clear();
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_16cUIStateBuyPopup);
#ifdef SKIP_ASM
/**
 * Destroys the "buy this item?" popup; it owns nothing of its own, so its cFEState and cUIState parts do the work and
 * free it when asked.
 */
cUIStateBuyPopup::~cUIStateBuyPopup()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_getPopupInfo);
#ifdef SKIP_ASM
/**
 * Returns a buy popup's purchase description, the cBuyPopupInfo at +0x48.
 *
 * @param buyPopup  the popup (cUIStateBuyPopup)
 * @return @p buyPopup + 0x48
 */
extern "C" int cUIStateBuyPopup_getPopupInfo(int buyPopup) {
    return buyPopup + 72;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_isAccept);
#ifdef SKIP_ASM
/**
 * Tells whether the player accepted the purchase: returns mbAccept.
 *
 * @return mbAccept
 */
int cUIStateBuyPopup::isAccept()
{
    return (mbAccept);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_initBuySongByCredit);
#ifdef SKIP_ASM
/**
 * Sets the buy popup up to buy a song with credits: calls cBuyPopupInfo_initBuySongByCredit on the description at
 * +0x48.
 *
 * @param song  the song name (an ASCII string pointer)
 * @param credit  the credits left
 */
void cUIStateBuyPopup::initBuySongByCredit(int song, int credit)
{
    mInfo.initBuySongByCredit(song, credit);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_initBuySong);
#ifdef SKIP_ASM
/**
 * Sets the buy popup up to buy a song: calls cBuyPopupInfo_initBuySong on the description at +0x48.
 *
 * @param songName  the song title (an ASCII string pointer)
 * @param cost  the price
 * @param money  the player's cash
 */
void cUIStateBuyPopup::initBuySong(int songName, int cost, int money)
{
    mInfo.initBuySong(songName, cost, money);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_initBuyReward);
#ifdef SKIP_ASM
/**
 * Sets the buy popup up to buy a reward item: calls cBuyPopupInfo_initBuyReward on the description at +0x48, which
 * fills it with the item name and the "kT_CMNItemColon" / "kT_OVRCMNBuyItem" texts.
 *
 * @param kind  the reward type (tRewardType)
 * @param rewardName  the reward's name (an ASCII string pointer)
 * @param cost  the price
 * @param money  the player's cash
 */
void cUIStateBuyPopup::initBuyReward(int kind, int rewardName, int cost, int money)
{
    cBuyPopupInfo_initBuyReward((int*)(&mInfo), kind, rewardName, cost, money);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isSavePressed);
#ifdef SKIP_ASM
/**
 * Reports whether Save was pressed on the current memory-card screen: returns the word at +0x1DC of
 * cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsSavePressed (+0x64).
 *
 * @return the save-pressed word
 */
int cFEMemCard::isSavePressed() {
    return (cFEMemCard_mInstance->mIsSavePressed);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isLoadPressed);
#ifdef SKIP_ASM
/**
 * Reports whether Load was pressed on the current memory-card screen: returns the word at +0x1F4 of
 * cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsLoadPressed (+0x78).
 *
 * @return the load-pressed word
 */
int cFEMemCard::isLoadPressed() {
    return (cFEMemCard_mInstance->mIsLoadPressed);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isDeletePressed);
#ifdef SKIP_ASM
/**
 * Reports whether Delete was pressed on the current memory-card screen: returns the word at +0x1E0 of
 * cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsDeletePressed (+0x68).
 *
 * @return the delete-pressed word
 */
int cFEMemCard::isDeletePressed() {
    return (cFEMemCard_mInstance->mIsDeletePressed);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isCancelPressed);
#ifdef SKIP_ASM
/**
 * Reports whether Cancel was pressed on the current memory-card screen, and consumes it.
 *
 * Returns the word at +0x1E4 of cFEMemCard_mInstance and clears it. cFEMemCard_initFEMemCard installs it as the memory-card
 * manager's callbackIsCancelPressed (+0x6C).
 *
 * @return the cancel-pressed word before it was cleared
 */
int cFEMemCard::isCancelPressed() {
    int temp_2;

    temp_2 = cFEMemCard_mInstance->mIsCancelPressed;
    cFEMemCard_mInstance->mIsCancelPressed = 0;
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isOWPressed);
#ifdef SKIP_ASM
/**
 * Reports whether Overwrite was confirmed on the current memory-card screen: returns the word at +0x1F0 of
 * cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsOverwritePressed (+0x70).
 *
 * @return the overwrite-pressed word
 */
int cFEMemCard::isOWPressed() {
    return (cFEMemCard_mInstance->mIsOverwriteOK);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isDeviceSelected);
#ifdef SKIP_ASM
/**
 * Reports whether a memory-card device is selected: returns the word at +0x1A8 of cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsDeviceSelected (+0x74). The same word is the "busy"
 * flag that makes cFEMemCard_onInputBegin ignore input.
 *
 * @return the device-selected word
 */
int cFEMemCard::isDeviceSelected() {
    return (cFEMemCard_mInstance->mIsProcessing);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isNextMCPressed);
#ifdef SKIP_ASM
/**
 * Reports whether the next memory card was requested, and consumes it.
 *
 * Returns the word at +0x1F8 of cFEMemCard_mInstance and clears it; cFEMemCard_onInputBegin sets the word when right is
 * pressed. cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsNextDevicePressed (+0x7C).
 *
 * @return the next-device word before it was cleared
 */
int cFEMemCard::isNextMCPressed() {
    int temp_2;

    temp_2 = cFEMemCard_mInstance->mDoNextMemCard;
    cFEMemCard_mInstance->mDoNextMemCard = 0;
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isPrevMCPressed);
#ifdef SKIP_ASM
/**
 * Reports whether the previous memory card was requested, and consumes it.
 *
 * Returns the word at +0x1FC of cFEMemCard_mInstance and clears it; cFEMemCard_onInputBegin sets the word when left is
 * pressed. cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsPrevDevicePressed (+0x80).
 *
 * @return the previous-device word before it was cleared
 */
int cFEMemCard::isPrevMCPressed() {
    int temp_2;

    temp_2 = cFEMemCard_mInstance->mDoPrevMemCard;
    cFEMemCard_mInstance->mDoPrevMemCard = 0;
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isFormatPressed);
#ifdef SKIP_ASM
/**
 * Reports whether Format was confirmed on the current memory-card screen: returns the word at +0x1E8 of
 * cFEMemCard_mInstance.
 *
 * cFEMemCard_initFEMemCard installs it as the memory-card manager's callbackIsFormatPressed (+0x88).
 *
 * @return the format-pressed word
 */
int cFEMemCard::isFormatPressed() {
    return (cFEMemCard_mInstance->mIsFormatPressed);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_callbackIsRetryPressed);
#ifdef SKIP_ASM
/**
 * Reports whether Retry was pressed on the current memory-card screen, and consumes it.
 *
 * Returns the word at +0x1EC of cFEMemCard_mInstance and clears it. cFEMemCard_initFEMemCard installs it as the memory-card
 * manager's callbackIsRetryPressed (+0x84).
 *
 * @return the retry-pressed word before it was cleared
 */
int cFEMemCard::callbackIsRetryPressed() {
    int temp_2;

    temp_2 = cFEMemCard_mInstance->mIsRetryPressed;
    cFEMemCard_mInstance->mIsRetryPressed = 0;
    return temp_2;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_isInstance);
#ifdef SKIP_ASM
extern int cFEMemCard_mInstance_DDC8 __asm__("cFEMemCard_mInstance");

/**
 * Tells whether a memory-card screen exists: returns cFEMemCard_mInstance != 0.
 *
 * @return true when cFEMemCard_mInstance is set, otherwise false
 */
bool cFEMemCard::isInstance() {
    return cFEMemCard_mInstance_DDC8 != 0;
}
#endif

/**
 * Does nothing: the memory-card screen base's onCreateScreen (slot +0x24 of its vtable cFEMemCard_vtbl).
 */
void cFEMemCard::onCreateScreen() {
}

/**
 * Does nothing: the memory-card screens' onMenuGainFocus (slot +0x6C).
 *
 * It sits in cFEMemCard_vtbl (the cFEMemCard_cFEMemCard2 vtable) and is inherited unchanged by cFEStateMemCard,
 * cFEStateProfileLoad, cFEStateOptionsDeviceSelect, cOVState_AUTOSAVE, cOVState_PROFILE and two more vtables
 * (cOVState_SAVEOPTIONS_vtbl, cOVState_SAVEREPLAY_vtbl).
 */
void cFEMemCard::onMenuGainFocus(cUIGroup*) {
}

/**
 * Does nothing: the memory-card screen base's onWidgetEvent (slot +0x9C of cFEMemCard_vtbl).
 */
void cFEMemCard::onWidgetEvent(cUIThing*, unsigned int) {
}

/**
 * Does nothing: the memory-card screen base's slot +0xD4 of cFEMemCard_vtbl, which cOVState_AUTOSAVE fills with
 * cOVState_AUTOSAVE_displayStatus.
 */
void cFEMemCard::displayStatus()
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x10C of cFEMemCard_vtbl, which cFEStateProfileLoad overrides with
 * cFEStateProfileLoad_updateDone and cFEStateOptionsDeviceSelect with cFEStateOptionsDeviceSelect_updateDone.
 */
void cFEMemCard::updateDone()
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x12C of cFEMemCard_vtbl.
 *
 * cFEStateProfileLoad (cFEStateProfileLoad_hideActionButtons), cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect_hideActionButtons), cOVState_PROFILE and
 * cFEStateMemCard override it with functions taking one flag.
 */
void cFEMemCard::hideActionButtons(bool)
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x134 of cFEMemCard_vtbl (kept by cFEStateMemCard and
 * cOVState_AUTOSAVE).
 *
 * cFEStateProfileLoad (cFEStateProfileLoad_hideDeleteButton) and cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect_hideDeleteButton) override it with functions taking
 * one flag.
 */
void cFEMemCard::hideDeleteButton(bool)
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x13C of cFEMemCard_vtbl (kept by cFEStateMemCard and
 * cOVState_AUTOSAVE).
 *
 * cFEStateProfileLoad (cFEStateProfileLoad_hideMainButton) and cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect_hideMainButton) override it with functions taking
 * a load flag and a save flag.
 */
void cFEMemCard::hideMainButton(bool, bool)
{
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEMemCard_cFEMemCard1);
#ifdef SKIP_ASM
/**
 * Constructs a memory-card screen base with no engine (the default constructor).
 *
 * The inline cOVState constructor (fe/ovstate.h) runs cUIState's with a null engine and overlay id 0 (kOVSTATE_NULL):
 * mOVID, mDoneTransition, mAllowPauseMenu and mRemovePDA are cleared and mszChatBuff gets " ". Unlike the constructor
 * that takes an engine and a type, it does not run initFEMemCard, so cFEMemCard_mInstance is left alone.
 */
cFEMemCard::cFEMemCard() : cOVState(0, kOVSTATE_NULL)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupConfirm_cFEPopupConfirm1);
#ifdef SKIP_ASM
/**
 * Constructs a confirmation popup with no engine and no parent (the default constructor).
 *
 * Runs cScreenPopup_cScreenPopup with null engine and parent, then stores cFEPopupConfirm_vtbl at +0x8.
 */
cFEPopupConfirm::cFEPopupConfirm() : cScreenPopup(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEPopupConfirm);
#ifdef SKIP_ASM
/**
 * Destroys a confirm popup; it owns nothing of its own, so its cScreenPopup part does the work and frees it when asked.
 */
cFEPopupConfirm::~cFEPopupConfirm()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupConfirm_setUsePreFE);
#ifdef SKIP_ASM
/**
 * Sets the static cFEPopupConfirm::mUsePreFE flag.
 *
 * @param usePreFe  the new flag value
 */
void cFEPopupConfirm::setUsePreFE(bool usePreFe) {
    cFEPopupConfirm::mUsePreFE = usePreFe;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptions_cFEStateOptions);
#ifdef SKIP_ASM
/**
 * Constructs the options menu state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateOptions_vtbl at +0x8.
 */
cFEStateOptions::cFEStateOptions() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateOptions);
#ifdef SKIP_ASM
/**
 * Destroys the options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work and
 * free it when asked.
 */
cFEStateOptions::~cFEStateOptions()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsGame_cFEStateOptionsGame);
#ifdef SKIP_ASM
/**
 * Constructs the game options state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateOptionsGame_vtbl at +0x8.
 */
cFEStateOptionsGame::cFEStateOptionsGame() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateOptionsGame);
#ifdef SKIP_ASM
/**
 * Destroys the game options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateOptionsGame::~cFEStateOptionsGame()
{
}
#endif

/**
 * Does nothing: the game options state's onLoseFocus (slot +0x5C of cFEStateOptionsGame_vtbl).
 */
void cFEStateOptionsGame::onLoseFocus(cUIState*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsSound_cFEStateOptionsSound);
#ifdef SKIP_ASM
/**
 * Constructs the sound options state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateOptionsSound_vtbl at +0x8.
 */
cFEStateOptionsSound::cFEStateOptionsSound() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateOptionsSound);
#ifdef SKIP_ASM
/**
 * Destroys the sound options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the
 * work and free it when asked.
 */
cFEStateOptionsSound::~cFEStateOptionsSound()
{
}
#endif

/**
 * Does nothing: the sound options state's onLoseFocus (slot +0x5C of cFEStateOptionsSound_vtbl).
 */
void cFEStateOptionsSound::onLoseFocus(cUIState*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsHUD_cFEStateOptionsHUD);
#ifdef SKIP_ASM
/**
 * Constructs the HUD options state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine, then
 * stores its vtable cFEStateOptionsHUD_vtbl at +0x8.
 *
 * cFEStateOptionsHUD_vtbl is the vtable cFEStateOptionsHUD_cFEStateOptionsHUD1 stores in the state fereal.cpp allocates as "cFEStateOptionsHUD".
 */
cFEStateOptionsHUD::cFEStateOptionsHUD() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateOptionsHUD);
#ifdef SKIP_ASM
/**
 * Destroys the HUD options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateOptionsHUD::~cFEStateOptionsHUD()
{
}
#endif

/**
 * Does nothing: the HUD options state's onLoseFocus (slot +0x5C of cFEStateOptionsHUD_vtbl).
 */
void cFEStateOptionsHUD::onLoseFocus(cUIState*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsController_cFEStateOptionsController);
#ifdef SKIP_ASM
/**
 * Constructs the controller options state with no engine.
 *
 * Runs cUIState's constructor (cUIState_cUIState) with a null engine, stores cFEStateOptionsController_vtbl at +0x8 and
 * clears the byte at +0x50 (On Tour's mVibrateOn).
 */
cFEStateOptionsController::cFEStateOptionsController() : cFEState(0)
{
    mVibrateOn = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateOptionsController);
#ifdef SKIP_ASM
/**
 * Destroys the controller options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do
 * the work and free it when asked.
 */
cFEStateOptionsController::~cFEStateOptionsController()
{
}
#endif

/**
 * Does nothing: the controller options state's onLoseFocus (slot +0x5C of cFEStateOptionsController_vtbl).
 */
void cFEStateOptionsController::onLoseFocus(cUIState*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsSaveLoad_cFEStateOptionsSaveLoad);
#ifdef SKIP_ASM
/**
 * Constructs the save/load options state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null
 * engine, then stores cFEStateOptionsSaveLoad_vtbl at +0x8.
 */
cFEStateOptionsSaveLoad::cFEStateOptionsSaveLoad() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateOptionsSaveLoad);
#ifdef SKIP_ASM
/**
 * Destroys the save/load options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the
 * work and free it when asked.
 */
cFEStateOptionsSaveLoad::~cFEStateOptionsSaveLoad()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_27cFEStateOptionsDeviceSelect);
#ifdef SKIP_ASM
/**
 * Destroys the memory-card device select screen; it owns nothing of its own, so its cFEMemCard part does the work and
 * frees it when asked.
 */
cFEStateOptionsDeviceSelect::~cFEStateOptionsDeviceSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOptionsDeviceSelect_cFEStateOptionsDeviceSelect);
#ifdef SKIP_ASM
/**
 * Constructs the memory-card device select state with no engine: runs cFEMemCard_cFEMemCard2 with null engine and type
 * 0, then stores cFEStateOptionsDeviceSelect_vtbl at +0x8.
 */
cFEStateOptionsDeviceSelect::cFEStateOptionsDeviceSelect() : cFEMemCard(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateProfileSelect_cFEStateProfileSelect);
#ifdef SKIP_ASM
/**
 * Constructs the profile select state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateProfileSelect_vtbl at +0x8.
 */
cFEStateProfileSelect::cFEStateProfileSelect() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateProfileSelect);
#ifdef SKIP_ASM
/**
 * Destroys the profile menu; it owns nothing of its own, so its cFEState and cUIState parts do the work and free it
 * when asked.
 */
cFEStateProfileSelect::~cFEStateProfileSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateProfileLoad);
#ifdef SKIP_ASM
/**
 * Destroys the profile load / save screen; it owns nothing of its own, so its cFEMemCard part does the work and frees
 * it when asked.
 */
cFEStateProfileLoad::~cFEStateProfileLoad()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateProfileLoad_cFEStateProfileLoad1);
#ifdef SKIP_ASM
/**
 * Constructs the profile load/save state with no engine: runs cFEMemCard_cFEMemCard2 with null engine and type 0, then
 * stores cFEStateProfileLoad_vtbl at +0x8.
 *
 * Unlike cFEStateProfileLoad_cFEStateProfileLoad it sets none of the state's own fields.
 */
cFEStateProfileLoad::cFEStateProfileLoad() : cFEMemCard(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateProfileLoad_setQuitPath);
#ifdef SKIP_ASM
/**
 * Sets what a profile load/save state does when it finishes, the last word of the object (+0x27C).
 *
 * cFEStateProfileLoad_updateDone (the state's slot +0x10C) reads it: 0 pushes the state the parent's factory returns, 1 starts a
 * pre-game load (cPreGameLoadScreen), 2 returns to the title screen. The constructor clears it; cFEStateLodge's callers
 * set 1 or 2 directly.
 *
 * @param action  the action: 0, 1 or 2
 */
void cFEStateProfileLoad::setQuitPath(int action)
{
    mTypeOfQuit = action;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_cKeyboardPopup1);
#ifdef SKIP_ASM
/**
 * Constructs an on-screen keyboard popup with no engine and no parent (the default constructor).
 *
 * Runs cUIState's two-argument constructor (cUIState_cUIState1) with null engine and parent, stores cKeyboardPopup_vtbl,
 * sets miMaxCharacters (+0x60) to 63 and mszStatic (+0x424) to the empty cBXString.
 */
cKeyboardPopup::cKeyboardPopup() : cUIState(0, 0), miMaxCharacters(0x3F)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_onLoseTransition);
#ifdef SKIP_ASM
/**
 * Handles the keyboard popup's lose transition by reporting it finished immediately.
 *
 * @return always true
 */
bool cKeyboardPopup::onLoseTransition() {
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getInputText);
#ifdef SKIP_ASM
/**
 * Returns the keyboard popup's edited text, mszEditString (+0x74).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @return @p keyboard + 0x74
 */
extern "C" int cKeyboardPopup_getInputText(int keyboard) {
    return keyboard + 116;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getInputTextLength);
#ifdef SKIP_ASM
extern "C" void strlen_2(int) __asm__("strlen");

/**
 * Measures the keyboard popup's edited text: tail-calls strlen on mszEditString (+0x74), leaving its result as the
 * return value.
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 */
extern "C" void cKeyboardPopup_getInputTextLength(int keyboard) {
    strlen_2(keyboard + 116);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getCurrentKey);
#ifdef SKIP_ASM
/**
 * Returns the keyboard popup's selected key, miCurrentKey (+0x140; 0..83).
 *
 * @return miCurrentKey
 */
int cKeyboardPopup::getCurrentKey()
{
    return (miCurrentKey);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setCurrentKey);
#ifdef SKIP_ASM
/**
 * Sets the keyboard popup's selected key, miCurrentKey (+0x140).
 *
 * @param currentKey  the key index (0..83)
 */
void cKeyboardPopup::setCurrentKey(eScreenFullKeyboard currentKey)
{
    miCurrentKey = currentKey;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setKeyboardType);
#ifdef SKIP_ASM
/**
 * Sets the keyboard popup's layout, meType (+0x43C): 0 regular, 1 compact, 2 expanded.
 *
 * @param keyboardType  the layout
 */
void cKeyboardPopup::setKeyboardType(int keyboardType)
{
    meType = keyboardType;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getKeyboardType);
#ifdef SKIP_ASM
/**
 * Returns the keyboard popup's layout, meType (+0x43C).
 *
 * @return meType
 */
int cKeyboardPopup::getKeyboardType()
{
    return (meType);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getPopOnEnd);
#ifdef SKIP_ASM
/**
 * Returns whether accepting the text pops the keyboard popup, mbPopOnEnd (+0x420).
 *
 * @return mbPopOnEnd
 */
int cKeyboardPopup::getPopOnEnd()
{
    return (mbPopOnEnd);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setPopOnEnd);
#ifdef SKIP_ASM
/**
 * Sets whether accepting the text pops the keyboard popup, mbPopOnEnd (+0x420).
 *
 * @param popOnEnd  non-zero to pop on accept
 */
void cKeyboardPopup::setPopOnEnd(bool popOnEnd)
{
    mbPopOnEnd = popOnEnd;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setPassword);
#ifdef SKIP_ASM
/**
 * Sets whether the keyboard popup masks its text, mbPassword (+0x70).
 *
 * @param password  non-zero to show '*' characters
 */
void cKeyboardPopup::setPassword(bool password)
{
    mbPassword = password;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setClearOnFirstCharacter);
#ifdef SKIP_ASM
/**
 * Sets whether the first key press clears the text, mbClearOnFirst (+0x54).
 *
 * @param clearOnFirst  non-zero to clear on the first key
 */
void cKeyboardPopup::setClearOnFirstCharacter(bool clearOnFirst)
{
    mbClearOnFirst = clearOnFirst;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setDisableSpaceForFirst);
#ifdef SKIP_ASM
/**
 * Sets whether the space key stays disabled while the text is empty, mbDisableForFirst (+0x58).
 *
 * @param disableForFirst  non-zero to disable space for the first character
 */
void cKeyboardPopup::setDisableSpaceForFirst(bool disableForFirst)
{
    mbDisableForFirst = disableForFirst;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeSpace);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE350(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables the space key (key 75) in both key sets: cKeyboardPopup_setIncludeKey(keyboard, 75, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeSpace  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeSpace(int keyboard, int includeSpace) {
    cKeyboardPopup_setIncludeKey_DE350(keyboard, 75, includeSpace, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeTab);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE378(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables key 28 (the first key of the fourth row) in both key sets: cKeyboardPopup_setIncludeKey(keyboard,
 * 28, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeKey  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeTab(int keyboard, int includeKey) {
    cKeyboardPopup_setIncludeKey_DE378(keyboard, 0x1C, includeKey, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeUp);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE3A0(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables key 69 (the last key of the fifth row) in both key sets: cKeyboardPopup_setIncludeKey(keyboard,
 * 69, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeKey  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeUp(int keyboard, int includeKey) {
    cKeyboardPopup_setIncludeKey_DE3A0(keyboard, 69, includeKey, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeDown);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE3C8(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables key 79 (in the bottom row) in both key sets: cKeyboardPopup_setIncludeKey(keyboard, 79, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeKey  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeDown(int keyboard, int includeKey) {
    cKeyboardPopup_setIncludeKey_DE3C8(keyboard, 79, includeKey, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeBackslash);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE3F0(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables key 41 (the last key of the third row) in both key sets: cKeyboardPopup_setIncludeKey(keyboard,
 * 41, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeKey  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeBackslash(int keyboard, int includeKey) {
    cKeyboardPopup_setIncludeKey_DE3F0(keyboard, 41, includeKey, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeQuestionMark);
#ifdef SKIP_ASM
extern "C" void cKeyboardPopup_setIncludeKey_DE418(int, int, int, int) __asm__("cKeyboardPopup_setIncludeKey");

/**
 * Enables or disables key 66 in both key sets: cKeyboardPopup_setIncludeKey(keyboard, 66, flag, 2).
 *
 * @param keyboard  the keyboard popup (cKeyboardPopup)
 * @param includeKey  non-zero to enable the key
 */
extern "C" void cKeyboardPopup_setIncludeQuestionMark(int keyboard, int includeKey) {
    cKeyboardPopup_setIncludeKey_DE418(keyboard, 66, includeKey, 2);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getMinCharacters);
#ifdef SKIP_ASM
/**
 * Returns the keyboard popup's minimum text length, miMinCharacters (+0x64).
 *
 * @return miMinCharacters
 */
int cKeyboardPopup::getMinCharacters()
{
    return (miMinCharacters);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getMaxCharacters);
#ifdef SKIP_ASM
/**
 * Returns the keyboard popup's maximum text length, miMaxCharacters (+0x60).
 *
 * @return miMaxCharacters
 */
int cKeyboardPopup::getMaxCharacters()
{
    return (miMaxCharacters);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setReferEventsToParent);
#ifdef SKIP_ASM
/**
 * Sets whether the keyboard popup forwards its events to the parent state, mbReferEventsToParent (+0x438).
 *
 * @param referEvents  non-zero to forward events (cKeyboardPopup_handleEvent)
 */
void cKeyboardPopup::setReferEventsToParent(int referEvents)
{
    mbReferEventsToParent = referEvents;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getReferEventsToParent);
#ifdef SKIP_ASM
/**
 * Returns whether the keyboard popup forwards its events to the parent state, mbReferEventsToParent (+0x438).
 *
 * @return mbReferEventsToParent
 */
int cKeyboardPopup::getReferEventsToParent()
{
    return (mbReferEventsToParent);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setCallParentsUpdate);
#ifdef SKIP_ASM
/**
 * Sets whether the keyboard popup runs its parent's onUpdate each frame, mbCallParentsUpdate (+0x440).
 *
 * @param callParentUpdate  non-zero to update the parent too (cKeyboardPopup_onUpdate)
 */
void cKeyboardPopup::setCallParentsUpdate(int callParentUpdate)
{
    mbCallParentsUpdate = callParentUpdate;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_isAcceptText);
#ifdef SKIP_ASM
/**
 * Tells whether the player accepted the keyboard popup's text: returns mbAcceptText (+0x5C), which the accept key sets.
 *
 * @return mbAcceptText
 */
int cKeyboardPopup::isAcceptText()
{
    return (mbAcceptText);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_cursorRight);
#ifdef SKIP_ASM
/**
 * Moves the keyboard popup's text cursor one place right, while it stays below miMaxCharacters - 1.
 *
 * Increments miCursorPos (+0x134) only when it is below miMaxCharacters (+0x60) minus one.
 *
 */
void cKeyboardPopup::cursorRight()
{
    int temp_3;

    temp_3 = miCursorPos;
    if (temp_3 < (miMaxCharacters - 1)) {
        miCursorPos = (int) (temp_3 + 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_cursorLeft);
#ifdef SKIP_ASM
/**
 * Moves the keyboard popup's text cursor one place left, unless it is already at 0.
 *
 * Decrements miCursorPos (+0x134) when it is above 0.
 *
 */
void cKeyboardPopup::cursorLeft()
{
    int temp_2;

    temp_2 = miCursorPos;
    if (temp_2 > 0) {
        miCursorPos = (int) (temp_2 - 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCredits_cFEStateCredits);
#ifdef SKIP_ASM
/**
 * Constructs the credits state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine, then
 * stores cFEStateCredits_vtbl at +0x8.
 */
cFEStateCredits::cFEStateCredits() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateEventSelect_cFEStateEventSelect);
#ifdef SKIP_ASM
/**
 * Constructs the event select state with no engine.
 *
 * Runs cUIState's constructor (cUIState_cUIState) with a null engine, stores cFEStateEventSelect_vtbl at +0x8 and
 * constructs the member at +0x48 with cUITemplate_MAP_init (On Tour keeps its cUITemplate_MAP mMap there).
 */
cFEStateEventSelect::cFEStateEventSelect() : cFEState(0)
{
    mMap.init();
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateEventSelect);
#ifdef SKIP_ASM
/**
 * Destroys the event select front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateEventSelect::~cFEStateEventSelect()
{
}
#endif

/**
 * Does nothing: the event select state's onMenuGainFocus (slot +0x6C of cFEStateEventSelect_vtbl).
 */
void cFEStateEventSelect::onMenuGainFocus(cUIGroup*) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateBackground_cFEStateBackground1);
#ifdef SKIP_ASM
/**
 * Constructs the front-end background state with no engine (the default constructor): runs cUIState's constructor
 * (cUIState_cUIState) with a null engine, then stores cFEStateBackground_vtbl at +0x8.
 */
cFEStateBackground::cFEStateBackground() : cUIState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateBackground_cFEStateBackground);
#ifdef SKIP_ASM
/**
 * Constructs the front-end background state for a UI engine: runs cUIState's constructor (cUIState_cUIState) with the
 * engine, then stores cFEStateBackground_vtbl at +0x8.
 *
 * @param engine  the UI engine
 */
cFEStateBackground::cFEStateBackground(cUIEngine* engine) : cUIState(engine)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateBackground);
#ifdef SKIP_ASM
/**
 * Destroys the front-end background state; it owns nothing of its own, so its cUIState part does the work and frees it
 * when asked.
 */
cFEStateBackground::~cFEStateBackground()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateTransition_cFEStateTransition1);
#ifdef SKIP_ASM
/**
 * Constructs the screen transition state with no engine (the default constructor): runs cUIState's constructor
 * (cUIState_cUIState) with a null engine, then stores cFEStateTransition_vtbl at +0x8.
 *
 * Unlike cFEStateTransition_cFEStateTransition it leaves the two screen pointers (+0x48, +0x4C) unset.
 */
cFEStateTransition::cFEStateTransition() : cUIState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateTransition_cFEStateTransition);
#ifdef SKIP_ASM
/**
 * Constructs the screen transition state for a UI engine.
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores cFEStateTransition_vtbl at +0x8 and clears the
 * two screen pointers at +0x48 and +0x4C (On Tour's mpSnow and mpWhite).
 *
 * @param engine  the UI engine
 */
cFEStateTransition::cFEStateTransition(cUIEngine* engine) : cUIState(engine)
{
    mpSnow = 0;
    mpWhite = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateTransition);
#ifdef SKIP_ASM
/**
 * Destroys the front-end transition state; it owns nothing of its own, so its cUIState part does the work and frees it
 * when asked.
 */
cFEStateTransition::~cFEStateTransition()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateTitle_cFEStateTitle);
#ifdef SKIP_ASM
/**
 * Constructs the title screen state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateTitle_vtbl at +0x8.
 */
cFEStateTitle::cFEStateTitle() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateTitle);
#ifdef SKIP_ASM
/**
 * Destroys the title screen state; it owns nothing of its own, so its cFEState and cUIState parts do the work and free
 * it when asked.
 */
cFEStateTitle::~cFEStateTitle()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMainMenu_cFEStateMainMenu);
#ifdef SKIP_ASM
/**
 * Constructs the main menu state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine, then
 * stores cFEStateMainMenu_vtbl at +0x8.
 */
cFEStateMainMenu::cFEStateMainMenu() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStateMainMenu);
#ifdef SKIP_ASM
/**
 * Destroys the main menu state; it owns nothing of its own, so its cFEState and cUIState parts do the work and free it
 * when asked.
 */
cFEStateMainMenu::~cFEStateMainMenu()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateBonusMaterial_cFEStateBonusMaterial);
#ifdef SKIP_ASM
/**
 * Constructs the bonus material state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateBonusMaterial_vtbl at +0x8.
 */
cFEStateBonusMaterial::cFEStateBonusMaterial() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateBonusMaterial);
#ifdef SKIP_ASM
/**
 * Destroys the bonus material front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the
 * work and free it when asked.
 */
cFEStateBonusMaterial::~cFEStateBonusMaterial()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_cFEStateNet1);
#ifdef SKIP_ASM
extern char str_sp_E7B0[] __asm__("str_sp");

/**
 * Constructs an online front-end state with no engine and no parent (the default constructor).
 *
 * Runs cUIState's two-argument constructor (cUIState_cUIState1) with null engine and parent, clears mHasFocus,
 * mBlockInput, mpKeyboard, mpKeyboardText, mDisconnectPopupOpen, mLeavingOnline and mpPopupTextBuf, sets mPopupResult
 * to 2, stores the cFEStateNet vtable cFEStateNet_vtbl, builds mszTargetUser from the empty string str_sp
 * (cBXString_cBXString2) and allocates the pending-message list's sentinel node (cMemMan_alloc(0xC, "StlBlock")),
 * linking it to itself.
 */
cFEStateNet::cFEStateNet()
    : cUIState(0, 0), mHasFocus(0), mBlockInput(0), mpKeyboard(0), mpKeyboardText(0), mDisconnectPopupOpen(0),
      mLeavingOnline(0), mpPopupTextBuf(0), mPopupResult(2), mszTargetUser(str_sp_E7B0)
{
    // An unused 16-byte local is needed to reproduce the 0x40-byte frame.
    int framePad[4];
    sEventList* msgList = &mMsgList;
    mMsgList.mpHead = (tEventListNode*)cMemMan_alloc(0xC, "StlBlock", 0x20000000, 0);
    msgList->mpHead->_M_next = mMsgList.mpHead;
    msgList->mpHead->_M_prev = mMsgList.mpHead;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_onInputBegin);
#ifdef SKIP_ASM
/**
 * Returns an online state's mBlockInput as its onInputBegin result (slot +0x44 of the online states' vtables).
 *
 * cFEStateNet_onDisconnectedPopupEvent and cFEStateNet_onNetInterruptedPopupEvent set the word to 1 before pushing the login state.
 *
 * @param feStateNet  the online state (cFEStateNet)
 * @return mBlockInput
 */
extern "C" int cFEStateNet_onInputBegin(cFEStateNet* feStateNet) {
    return (feStateNet->mBlockInput);
}
#endif

/**
 * Does nothing: slot +0xCC, the first of cFEStateNet's own virtuals, in the cFEStateNet vtable cFEStateNet_vtbl and most of
 * the online states' vtables.
 */
extern "C" void func_001DE868(void) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001DE870);
#ifdef SKIP_ASM
/**
 * Returns 1: slot +0xEC of the cFEStateNet vtable cFEStateNet_vtbl and of most online states' vtables.
 *
 * cFEBlankPopup and cFEStateNetAccountMem fill the slot with func_001DE908, which returns 0.
 *
 * @return 1
 */
extern "C" int func_001DE870(void) {
    return 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_getFEPath);
#ifdef SKIP_ASM
/**
 * Returns the front end's path, the global cFEStateNet::fePath.
 *
 * @return cFEStateNet::fePath
 */
int cFEStateNet::getFEPath() {
    return cFEStateNet::fePath;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_fePathIsOnline);
#ifdef SKIP_ASM
/**
 * Tells whether the front end is on the online path: returns cFEStateNet::fePath == cFEStateNet::kFEPathOnline.
 *
 * @return true when cFEStateNet::fePath is cFEStateNet::kFEPathOnline, otherwise false
 */
bool cFEStateNet::fePathIsOnline() {
    return cFEStateNet::fePath == cFEStateNet::kFEPathOnline;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_setLeavingOnline);
#ifdef SKIP_ASM
/**
 * Sets an online state's mLeavingOnline to 1.
 *
 * cFEStateLogin_onNetConfigPopupEvent and cFEStateOnlineMainMenu_onLogOffPopupEvent set the same word; no read of it is known.
 *
 */
void cFEStateNet::setLeavingOnline()
{
    mLeavingOnline = 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_setUserPopupOpen);
#ifdef SKIP_ASM
/**
 * Sets an online state's mUserPopupOpen; cFEStateNet_openPlayerMessages opens the status popup only when it and mpPopup are set.
 *
 * @param value  the new value
 */
void cFEStateNet::setUserPopupOpen(int value)
{
    mUserPopupOpen = value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_isProcessingEvents);
#ifdef SKIP_ASM
/**
 * Tells whether an online state handles net events: its screen (+0x40) exists and mHasFocus (+0x48) is set.
 *
 * Slot +0xF4 of the cFEStateNet vtable cFEStateNet_vtbl and of most online states' vtables; cFEStateNet_onGainFocus calls it,
 * and sets mHasFocus to 1.
 *
 * @return 1 when both are set, otherwise 0
 */
int cFEStateNet::isProcessingEvents() const
{
    int var_3;

    var_3 = 0;
    if (mpScreen != 0) {
        var_3 = mHasFocus != 0;
    }
    return var_3;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEBlankPopup_cFEBlankPopup1);
#ifdef SKIP_ASM
/**
 * Constructs a blank online popup with no engine and no parent (the default constructor): the cFEStateNet
 * constructor with (0, 0), then cFEBlankPopup_vtbl.
 */
cFEBlankPopup::cFEBlankPopup() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001DE908);
#ifdef SKIP_ASM
/**
 * Returns 0: slot +0xEC of cFEBlankPopup_vtbl and cFEStateNetAccountMem_vtbl, where the other online states have
 * func_001DE870 (returns 1).
 *
 * @return 0
 */
extern "C" int func_001DE908(void) {
    return 0;
}
#endif

/**
 * Does nothing: slot +0x104 of cFEBlankPopup_vtbl and cFEStateNetAccountMem_vtbl, where the cFEStateNet vtable has
 * cFEStateNet_publishPresence.
 */
extern "C" void func_001DE910(void) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEBlankPopup);
#ifdef SKIP_ASM
/**
 * Destroys a blank popup state: its vtable, then the cFEStateNet destructor (which frees the object when asked to).
 */
cFEBlankPopup::~cFEBlankPopup()
{
}
#endif

/**
 * Does nothing: the memory-card state's onWidgetEvent (slot +0x9C of cFEStateMemCard_vtbl).
 */
void cFEStateMemCard::onWidgetEvent(cUIThing*, unsigned int) {
}

/**
 * Does nothing: slot +0x12C of cFEStateMemCard_vtbl, the slot cFEMemCard_hideActionButtons fills in the memory-card base vtable
 * cFEMemCard_vtbl.
 */
void cFEStateMemCard::hideActionButtons(bool) {
}

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMemCard_cFEStateMemCard);
#ifdef SKIP_ASM
/**
 * Constructs the memory-card state with no engine: runs cFEMemCard_cFEMemCard2 with null engine and type 0, then stores
 * cFEStateMemCard_vtbl at +0x8.
 */
cFEStateMemCard::cFEStateMemCard() : cFEMemCard(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLegal_cFEStateLegal);
#ifdef SKIP_ASM
/**
 * Constructs the legal screen state with no engine: runs cUIState's constructor (cUIState_cUIState) with a null engine,
 * then stores cFEStateLegal_vtbl at +0x8.
 */
cFEStateLegal::cFEStateLegal() : cUIState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateLegal);
#ifdef SKIP_ASM
/**
 * Destroys the legal-screen state; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFEStateLegal::~cFEStateLegal()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLegal_onGainTransition);
#ifdef SKIP_ASM
/**
 * Ends the legal screen's gain transition at once.
 *
 * Declared without parameters. The state stack update cUIStateStack_updateLoop() ends a state's gain transition once this
 * returns true.
 *
 * @return always true (transition finished)
 */
bool cFEStateLegal::onGainTransition(bool) {
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEPopupOptionReset);
#ifdef SKIP_ASM
/**
 * Destroys the options-reset popup; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFEPopupOptionReset::~cFEPopupOptionReset()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Opens the options-reset popup's screen: looks up the screen "111resetopts" and starts it from frame 0.
 *
 * Stores GetHashValue32("111resetopts") in mHashName (+0xC), adds the screen with cUIEngine_addScreenByHashName on the
 * engine (+0x10), keeps it at +0x40 and, when it exists, calls cUIScreen_playFrame(screen, 0, 0).
 */
void cFEPopupOptionReset::onCreateScreen()
{
    int hashName = GetHashValue32("111resetopts");
    mHashName = hashName;
    cUIScreen* screen = (cUIScreen*)mpEngine->addScreenByHashName(this, hashName, 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Filters the options-reset popup's menu: returns 0x100 for @p key 7, 8 or 9 and 0x101 for any other value.
 *
 * It fills the onWidgetMenu slot (+0xA4) of cFEPopupOptionReset_vtbl.
 *
 * @param menu  the menu (unused)
 * @param key  the menu event
 * @return 0x100 or 0x101
 */
int cFEPopupOptionReset::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 7) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_onWidgetEvent);
#ifdef SKIP_ASM
/**
 * Handles a button press on the options-reset popup: "yes" accepts, "no" declines, and either closes the popup.
 *
 * On event cUIState::kONNEXT from a widget, compares the widget's hash (+0x38) with GetHashValue32("yes") and ("no");
 * sets the accept byte (+0x48) to 1 or 0 and pops the engine's state stack (mStateStack, +0x18) with
 * cUIStateStack_pop. Other events and other widgets are ignored.
 *
 * @param widget  the widget (may be null)
 * @param event  the widget event
 */
void cFEPopupOptionReset::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (((char*)widget) != 0) {
        if (event == cUIState::kONNEXT) {
            int yesCheckHash = widget->mHashName;
            if (yesCheckHash == GetHashValue32("yes")) {
                mAccept = 1;
                mpEngine->mStateStack.pop(1);
            } else {
                int noCheckHash = widget->mHashName;
                if (noCheckHash == GetHashValue32("no")) {
                    mAccept = 0;
                    mpEngine->mStateStack.pop(1);
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_getData);
#ifdef SKIP_ASM
/**
 * Returns the options-reset popup's answer, the signed byte at +0x48 (1 yes, 0 no).
 *
 * @param resetPopup  the popup
 * @return the accept byte
 */
extern "C" signed char cFEPopupOptionReset_getData(cFEPopupOptionReset* resetPopup) {
    return resetPopup->mAccept;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_24cFEPopupVideoCalibration);
#ifdef SKIP_ASM
/**
 * Destroys the video calibration popup; it owns nothing of its own, so its cUIState part does the work and frees it
 * when asked.
 */
cFEPopupVideoCalibration::~cFEPopupVideoCalibration()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupVideoCalibration_onGainTransition);
#ifdef SKIP_ASM
/**
 * Ends the video-calibration popup's gain transition at once.
 *
 * Declared without parameters. The state stack update cUIStateStack_updateLoop() ends a state's gain transition once this
 * returns true.
 *
 * @return always true (transition finished)
 */
bool cFEPopupVideoCalibration::onGainTransition(bool) {
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupVideoCalibration_onLoseTransition);
#ifdef SKIP_ASM
/**
 * Ends the video-calibration popup's lose transition at once.
 *
 * Declared without parameters. The state stack update cUIStateStack_updateLoop() ends a state's lose transition once this
 * returns true.
 *
 * @return always true (transition finished)
 */
bool cFEPopupVideoCalibration::onLoseTransition() {
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupVideoCalibration_onCreateScreen);
#ifdef SKIP_ASM
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("cUIText_setUnicodeStringByID__FP7cUITexti");

/**
 * Opens the THX video-calibration popup ("156thx") on its brightness page.
 *
 * Shows the "brightps2" image and sets Text0000 to kT_THXBrightness.
 */
void cFEPopupVideoCalibration::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("156thx"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIThing* obj = mpScreen->getObjectByHashName(GetHashValue32(cFEPopupVideoCalibration::widgetNames));
    if (obj != 0) {
        obj->setVisible(1);
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text0000"));
    if (text != 0) {
        cUIText_setUnicodeStringByID(text, GetHashValue32("kT_THXBrightness"));
    }
    mImage = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupVideoCalibration_onInputBegin);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// cFEPopupVideoCalibration::widgetNames is an 8-byte string table; this reads its second entry.
extern char* cFEPopupVideoCalibration_widgetNames_DEC68[2] __asm__("cFEPopupVideoCalibration_widgetNames");


/**
 * Steps the video-calibration popup on input slot 5 (probably accept): first to the colour-bars page, then
 * marks it done.
 *
 * The bars page shows "barsps2" in place of "brightps2", sets Text0000 to kT_THXBars and hides Text0001. Each
 * press plays UI sound 6.
 *
 * @param in  the input (On Tour cUIInput* pInput)
 * @return 1 (the popup takes every input)
 */
bool cFEPopupVideoCalibration::onInputBegin(cUIInput* in)
{
    if (in->isNext() != 0) {
        if (mImage == 0) {
            cUIThing* obj = mpScreen->getObjectByHashName(GetHashValue32(cFEPopupVideoCalibration::widgetNames));
            if (obj != 0) {
                obj->setVisible(0);
            }
            obj = mpScreen->getObjectByHashName(GetHashValue32(cFEPopupVideoCalibration_widgetNames_DEC68[1]));
            if (obj != 0) {
                obj->setVisible(1);
            }
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text0000"));
            if (text != 0) {
                cUIText_setUnicodeStringByID(text, GetHashValue32("kT_THXBars"));
            }
            obj = mpScreen->getObjectByHashName(GetHashValue32("Text0001"));
            if (obj != 0) {
                obj->setVisible(0);
            }
            mImage = 1;
        } else {
            mAttrState = ((mAttrState | 0x80) & ~0x3F00) | 0x700;
        }
        cUISoundInterface* uiSound = mpEngine->mpSound;
        if (uiSound == 0)
            uiSound = &gUISoundNull;
        if (uiSound != 0)
            uiSound->playSound(6);
    }
    return true;
}

#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEPopupScreenPos);
#ifdef SKIP_ASM
/**
 * Destroys the screen-position popup; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFEPopupScreenPos::~cFEPopupScreenPos()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_onCreateScreen);
#ifdef SKIP_ASM
struct sOptions_EE10 {
    unsigned int flags;
    int pad_4 : 8;
    int b5 : 8;
    int b6 : 8;
    int pad_7 : 8;
    int data[(0x288 - 8) / 4];
};
extern sOptions_EE10 cBEOptionInterface_mOption_EE10 __asm__("cBEOptionInterface_mOption");

static inline int optB6_EE10(sOptions_EE10 o)
{
    return o.b6;
}

static inline int optB5_EE10(sOptions_EE10 o)
{
    return o.b5;
}

/**
 * Opens the screen-position popup ("24screen_position") and loads the current screen offset from the options.
 */
void cFEPopupScreenPos::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("24screen_position"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        mHashName = GetHashValue32("24screen_position");
    }
    cBE* be = cBE::getBE();
    be->getInterface(4);
    int* offsetX = (int*)&mX;
    *offsetX = optB6_EE10(cBEOptionInterface_mOption_EE10);
    int* p4C = (int*)&mY;
    *p4C = optB5_EE10(cBEOptionInterface_mOption_EE10);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_getData);
#ifdef SKIP_ASM
/**
 * Returns one of the screen-position popup's results.
 *
 * @param i  0 for the horizontal offset, 1 for the vertical offset (both clamped to -20..20 by the popup's
 *           update), anything else for the accepted flag
 * @return the x offset, the y offset, or 1 when the popup was accepted and 0 when it was cancelled
 */
extern "C" int cFEPopupScreenPos_getData(cFEPopupScreenPos* self, int i)
{
    switch (i) {
    case 0:
        return self->mX;
    case 1:
        return self->mY;
    }
    return self->mAccept;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_onUpdate);
#ifdef SKIP_ASM
struct cUIScreen;
// PORT: the unit declares cUIScreen_getFrameByLabel as returning int; the frame id is an unsigned short.


static inline void sound_F050(cFEPopupScreenPos* s, int msg)
{
    cUISoundInterface* p = s->mpEngine->mpSound;
    if (p == 0)
        p = &gUISoundNull;
    if (p != 0)
        p->playSound(msg);
}

static inline void playFrame_F050(cFEPopupScreenPos* s, char* name)
{
    unsigned short frame = s->mpScreen->getFrameByLabel(GetHashValue32(name));
    if (frame != cUIScreen::kNoFrame)
        s->mpScreen->playFrame(frame, 1);
}

static inline int clamp_F050(int v, int lo, int hi)
{
    if (v >= lo) {
        if (v > hi) {
            v = hi;
        }
    } else {
        v = lo;
    }
    return v;
}

// cUIState::setPendingDelete as an inline (retail's own out-of-line copy is cUIState_setPendingDelete).
static inline void setPendingDelete_F050(cUIState* state, bool pendingDelete)
{
    state->mAttrBits.mPendingDelete = pendingDelete;
}

/**
 * Moves the screen offset with the first pad that has input, or closes the popup on accept (keep) or back
 * (cancel).
 *
 * The offset stays within -20..20 on each axis (UI sound 4 when pushed past it) and is applied at once
 * through
 * the renderer (GrMan slot 12). Accept plays sound 6 and back sound 3.
 */
void cFEPopupScreenPos::onUpdate()
{
    cUIInput* in = (cUIInput*)((char*)mpEngine->mpInput);
    for (int i = 0; i < 2; i++) {
        in->setPadNum(i);
        if (in->keyPressed() == 0) {
            continue;
        }
        if (in->isNext()) {
            sound_F050((this), 6);
            mAccept = 1;
            setPendingDelete_F050(this, true);
            mpEngine->mStateStack.pop(1);
        } else if (in->isPrevious()) {
            sound_F050((this), 3);
            mAccept = 0;
            setPendingDelete_F050(this, true);
            mpEngine->mStateStack.pop(1);
        } else if (in->isLeft()) {
            mX--;
            playFrame_F050((this), "hl left");
        } else if (in->isRight()) {
            mX++;
            playFrame_F050((this), "hl right");
        } else if (in->isUp()) {
            mY++;
            playFrame_F050((this), "hl up");
        } else if (in->isDown()) {
            mY--;
            playFrame_F050((this), "hl down");
        }
        if (mX < -20 || mX > 20 || mY < -20 || mY > 20) {
            sound_F050((this), 4);
        }
        mX = clamp_F050(mX, -20, 20);
        mY = clamp_F050(mY, -20, 20);
        GrMan->SetScreenOffset(mX, mY);
        return;
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the screen-position popup's lose transition at once.
 *
 * The state stack update cUIStateStack_updateLoop() ends a state's lose transition once this returns nonzero.
 *
 * @return always true (transition finished)
 */
bool cFEPopupScreenPos::onLoseTransition()
{
    return true;
}
#endif


//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRiderBio_cFEStateRiderBio1);
#ifdef SKIP_ASM
/**
 * Constructs a rider-bio state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateRiderBio_vtbl; nothing else is set (the full
 * constructor cFEStateRiderBio_cFEStateRiderBio also stores the user number and controller bits).
 */
cFEStateRiderBio::cFEStateRiderBio() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStateRiderBio);
#ifdef SKIP_ASM
/**
 * Destroys the rider bio screen; it owns nothing of its own, so its cFEState and cUIState parts do the work and free it
 * when asked.
 */
cFEStateRiderBio::~cFEStateRiderBio()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRuleSelect_cFEStateRuleSelect1);
#ifdef SKIP_ASM
/**
 * Constructs a rule-select state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateRuleSelect_vtbl; nothing else is set (the
 * full constructor is cFEStateRuleSelect_cFEStateRuleSelect).
 */
cFEStateRuleSelect::cFEStateRuleSelect() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateRuleSelect);
#ifdef SKIP_ASM
/**
 * Destroys the rule select screen; it owns nothing of its own, so its cFEState and cUIState parts do the work and free
 * it when asked.
 */
cFEStateRuleSelect::~cFEStateRuleSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cBraggingRightsMenu);
#ifdef SKIP_ASM
/**
 * Destroys a bragging-rights column; it owns nothing (the list boxes, menu and group belong to the screen).
 * cFEStateBraggingRights holds two of them (mMenuCtrl).
 */
cBraggingRightsMenu::~cBraggingRightsMenu()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateBraggingRights_cFEStateBraggingRights1);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

/**
 * Constructs a bragging-rights state with no engine (the default-constructor copy).
 *
 * The cFEStateNet part gets no engine and no owner; then the two rule-select columns mMenuCtrl are built. The full
 * constructor cFEStateBraggingRights_cFEStateBraggingRights also sets mHashName and clears mpGameEventMapping.
 */
cFEStateBraggingRights::cFEStateBraggingRights() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateBraggingRights);
#ifdef SKIP_ASM
/**
 * Destroys the bragging-rights screen: its two menu columns (mMenuCtrl) are destroyed last first; the cFEStateNet
 * part does the rest.
 */
cFEStateBraggingRights::~cFEStateBraggingRights()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateBraggingRights_onMenuGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when a menu of this state gains the focus (an empty onMenuGainFocus override).
 *
 * On Tour's version also takes the root group (cUIGroup*), which this declaration leaves out.
 */
void cFEStateBraggingRights::onMenuGainFocus(cUIGroup*)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChatRoom_cFEStateChatRoom1);
#ifdef SKIP_ASM
/**
 * Constructs a chat-room state with no engine (the default-constructor copy).
 *
 * Runs cFEStateNet_cFEStateNet(0, 0), clears +0x6F8 and stores cFEStateChatRoom_vtbl.
 */
cFEStateChatRoom::cFEStateChatRoom() : cFEStateNet(0, 0)
{
    mbExiting = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChatRoom_onMenuGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when a menu of this state gains the focus (an empty onMenuGainFocus override).
 *
 * On Tour's version also takes the root group (cUIGroup*), which this declaration leaves out.
 */
void cFEStateChatRoom::onMenuGainFocus(cUIGroup*)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOnlineMainMenu_cFEStateOnlineMainMenu1);
#ifdef SKIP_ASM
/**
 * Constructs a cFEStateOnlineMainMenu without an engine or owner: the cFEStateNet constructor with (0, 0), then its vtable.
 */
cFEStateOnlineMainMenu::cFEStateOnlineMainMenu() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateOnlineMainMenu);
#ifdef SKIP_ASM
/**
 * Destroys the state: its vtable, then the cFEStateNet destructor (which frees the object when asked to).
 */
cFEStateOnlineMainMenu::~cFEStateOnlineMainMenu()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOnlineAgreement_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the terms-of-service state: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateOnlineAgreement::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetQuickPlayPopup_cFEStateNetQuickPlayPopup1);
#ifdef SKIP_ASM
/**
 * Constructs the quick-play popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * mbSearching and installs cFEStateNetQuickPlayPopup_vtbl.
 */
cFEStateNetQuickPlayPopup::cFEStateNetQuickPlayPopup() : cFEStateNet(0, 0)
{
    mbSearching = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateNetQuickPlayPopup);
#ifdef SKIP_ASM
/**
 * Destroys the online quick-play popup; it owns nothing of its own, so its cFEStateNet part does the work and frees it
 * when asked.
 */
cFEStateNetQuickPlayPopup::~cFEStateNetQuickPlayPopup()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetQuickPlayPopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the quick-match popup: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateNetQuickPlayPopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetSSXWorld_cFEStateNetSSXWorld1);
#ifdef SKIP_ASM
/**
 * Constructs a cFEStateNetSSXWorld without an engine or owner: the cFEStateNet constructor with (0, 0), then its vtable.
 */
cFEStateNetSSXWorld::cFEStateNetSSXWorld() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateNetSSXWorld);
#ifdef SKIP_ASM
/**
 * Destroys the state: its vtable, then the cFEStateNet destructor (which frees the object when asked to).
 */
cFEStateNetSSXWorld::~cFEStateNetSSXWorld()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetQuickMessages_cFEStateNetQuickMessages1);
#ifdef SKIP_ASM
/**
 * Constructs the quick-messages state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateNetQuickMessages_vtbl.
 */
cFEStateNetQuickMessages::cFEStateNetQuickMessages() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_24cFEStateNetQuickMessages);
#ifdef SKIP_ASM
/**
 * Destroys the online quick-messages state; it owns nothing of its own, so its cFEStateNet part does the work and frees
 * it when asked.
 */
cFEStateNetQuickMessages::~cFEStateNetQuickMessages()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetQuickMessages_isChanged);
#ifdef SKIP_ASM
/**
 * Returns the int at +0x6D0 of an online state.
 *
 * An out-of-line inline accessor with no caller. It sits right after cFEStateNetQuickMessages' destructor; in that
 * class +0x6D0 is mbChanged.
 *
 * @return the int at +0x6D0
 */
int cFEStateNetQuickMessages::isChanged()
{
    return (mbChanged);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLobbyMenu_cFEStateLobbyMenu1);
#ifdef SKIP_ASM
/**
 * Constructs the lobby menu without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateLobbyMenu_vtbl and sets mszChannelName and mszRoomName to cBXString_EmptyString.
 */
cFEStateLobbyMenu::cFEStateLobbyMenu() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateLobbyMenu);
#ifdef SKIP_ASM
/**
 * Destroys the lobby menu: destroys its room and channel name strings; the cFEStateNet part does the rest and frees it
 * when asked.
 */
cFEStateLobbyMenu::~cFEStateLobbyMenu()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetCreateRoomPopup_cFEStateNetCreateRoomPopup1);
#ifdef SKIP_ASM
/**
 * Constructs the create-room popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateNetCreateRoomPopup_vtbl and sets mszRoomName, mszChannelName and mszPassword to cBXString_EmptyString.
 */
cFEStateNetCreateRoomPopup::cFEStateNetCreateRoomPopup() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_26cFEStateNetCreateRoomPopup);
#ifdef SKIP_ASM
/**
 * Destroys the create-room popup: destroys its password, channel name and room name strings; the cFEStateNet part does
 * the rest and frees it when asked.
 */
cFEStateNetCreateRoomPopup::~cFEStateNetCreateRoomPopup()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetCreateRoomPopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the create-room popup: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateNetCreateRoomPopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetCreateRoomPopup_getRoomName);
#ifdef SKIP_ASM
/**
 * Returns the room name entered in the popup, mszRoomName (+0x6DC).
 *
 * @return the room name string
 */
char* cFEStateNetCreateRoomPopup::getRoomName()
{
    return mszRoomName.Str;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetCreateRoomPopup_getChannelName);
#ifdef SKIP_ASM
/**
 * Returns the popup's channel name, mszChannelName (+0x6E0).
 *
 * @return the channel name string
 */
char* cFEStateNetCreateRoomPopup::getChannelName()
{
    return mszChannelName.Str;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetCreateRoomPopup_getPassword);
#ifdef SKIP_ASM
/**
 * Returns the password entered in the popup, mszPassword (+0x6E4).
 *
 * @return the password string
 */
char* cFEStateNetCreateRoomPopup::getPassword()
{
    return mszPassword.Str;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_cFEStateNetHelpPopup1);
#ifdef SKIP_ASM
// Element type of an inline-constructed array; its empty constructor leaves only the loop counters.
struct sSlot_F900 {
    int v;
    sSlot_F900() {}
};

/**
 * Constructs a network help popup with no engine or parent (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0), stores cFEStateNetHelpPopup_vtbl and runs the empty constructor
 * of a 7-element array at +0x20 (only the loop is left). The full constructor is cFEStateNetHelpPopup_cFEStateNetHelpPopup.
 */
cFEStateNetHelpPopup::cFEStateNetHelpPopup() : cUIState(0)
{
    new ((char*)&mpParentState) sSlot_F900[7];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Destroys the network help popup; it owns nothing of its own, so its cUIState part does the work and frees it when
 * asked.
 */
cFEStateNetHelpPopup::~cFEStateNetHelpPopup()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the network help popup's lose transition at once.
 *
 * The state stack update cUIStateStack_updateLoop() ends a state's lose transition once this returns nonzero.
 *
 * @return always true (transition finished)
 */
bool cFEStateNetHelpPopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_setScreenName);
#ifdef SKIP_ASM
/**
 * Stores @p value at +0x54 of a network help popup: its title text id.
 *
 * cFEStateNetHelpPopup_onGainTransition shows the title from this id (an empty title when 0). An out-of-line inline
 * setter with no caller.
 *
 * @param value  the title's text id
 */
void cFEStateNetHelpPopup::setScreenName(int value)
{
    muiScreenName = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_setBottomText);
#ifdef SKIP_ASM
/**
 * Stores @p value at +0x64 of a network help popup: the text id of its bottom note.
 *
 * cFEStateNetHelpPopup_onGainTransition shows it in the third text widget (+0xB0). An out-of-line inline setter with no
 * caller.
 *
 * @param value  the bottom note's text id
 */
void cFEStateNetHelpPopup::setBottomText(int value)
{
    muiBottomText = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_setReferEventsToParent);
#ifdef SKIP_ASM
/**
 * Stores @p value at +0x50 of a network help popup: whether it passes events to its parent state.
 *
 * When it is nonzero, cFEStateNetHelpPopup_handleEvent forwards events to mpParentState. An out-of-line inline setter
 * with no caller.
 *
 * @param value  nonzero to forward events to the parent
 */
void cFEStateNetHelpPopup::setReferEventsToParent(int value)
{
    mbReferEventsToParent = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetHelpPopup_getReferEventsToParent);
#ifdef SKIP_ASM
/**
 * Returns +0x50 of a network help popup: whether it passes events to its parent state.
 *
 * An out-of-line inline getter with no caller (see cFEStateNetHelpPopup_setReferEventsToParent).
 *
 * @return the forwarding flag
 */
int cFEStateNetHelpPopup::getReferEventsToParent()
{
    return (mbReferEventsToParent);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCharEquip_isInStore);
#ifdef SKIP_ASM
/**
 * Reports whether the equip-gear state is in store (buying) mode: its mode at +0xC8 is kEquipModeStore.
 *
 * An out-of-line inline accessor with no caller; cFEStateCharEquip_cFEStateCharEquip stores kEquipModeStore there in
 * the store.
 *
 * @return true in store mode, else false
 */
bool cFEStateCharEquip::isInStore()
{
    return (mEquipMode) == kEquipModeStore;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCharEquip_isIconsLoaded);
#ifdef SKIP_ASM
/**
 * Returns the equip-gear state's icons-loaded flag (+0xA60).
 *
 * cFEStateCharEquip_onUpdate sets it to 1 once the character's icon file has arrived in the FE file cache. An
 * out-of-line inline getter with no caller.
 *
 * @return nonzero once the icons are loaded
 */
int cFEStateCharEquip::isIconsLoaded() const
{
    return (mIconsLoaded);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCharEquip_setCanSwitchEquipMode);
#ifdef SKIP_ASM
/**
 * Stores whether the equip-gear state may switch between store and inventory mode (+0xAE4).
 *
 * The constructor cFEStateCharEquip_cFEStateCharEquip stores its canSwitchMode argument there. An out-of-line inline
 * setter with no caller.
 *
 * @param value  nonzero to allow switching
 */
void cFEStateCharEquip::setCanSwitchEquipMode(int value)
{
    mCanSwitchMode = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCharEquip_canSwitchEquipMode);
#ifdef SKIP_ASM
/**
 * Returns whether the equip-gear state may switch between store and inventory mode (+0xAE4).
 *
 * An out-of-line inline getter with no caller.
 *
 * @return the stored flag
 */
int cFEStateCharEquip::canSwitchEquipMode()
{
    return (mCanSwitchMode);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_cFEStateRewardGalleryBase1);
#ifdef SKIP_ASM
/**
 * Constructs a reward-gallery base state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores the reward-gallery base vtable
 * cFEStateRewardGalleryBase_vtbl.
 */
cFEStateRewardGalleryBase::cFEStateRewardGalleryBase() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase__cFEStateRewardGalleryBase);
#ifdef SKIP_ASM
// PORT: unit declares cUIState__cUIState with one arg; the body takes (self, flags)
extern "C" void cUIState__cUIState_dtor(void* self, int flags) __asm__("_$_8cUIState");

/**
 * Destroys a reward-gallery state through the base classes.
 *
 * Stores the gallery base vtable cFEStateRewardGalleryBase_vtbl, runs the base's purgeRewards (cFEStateRewardGalleryBase_purgeRewards, empty) and releases the icon
 * textures (cFEStateRewardGalleryBase_purgeIcons), then stores the cFEState vtable cFEState_vtbl and calls the cUIState destructor cUIState__cUIState
 * with @p flags.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cFEStateRewardGalleryBase__cFEStateRewardGalleryBase(cFEStateRewardGalleryBase* self, int flags)
{
#if RETAIL_VTABLES
    VPTR_OF(cListNode, self) = cFEStateRewardGalleryBase_vtbl;
    self->cFEStateRewardGalleryBase::purgeRewards();
    self->purgeIcons();
    VPTR_OF(cListNode, self) = cFEState_vtbl;
    cUIState__cUIState_dtor(self, flags);
#else
    self->cFEStateRewardGalleryBase::~cFEStateRewardGalleryBase();
    if (flags & 1) {
        operator_delete((int*)self);
    }
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getStoreNum);
#ifdef SKIP_ASM
/**
 * Returns a reward gallery's store number (+0x8F0); negative when the gallery is not a store.
 *
 * An out-of-line inline getter with no caller.
 *
 * @return the store number, or a negative value outside a store
 */
int cFEStateRewardGalleryBase::getStoreNum() const
{
    return (mStoreNum);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_isInStore);
#ifdef SKIP_ASM
/**
 * Reports whether a reward gallery is a store: its store number (+0x8F0) is not negative.
 *
 * An out-of-line inline accessor with no caller.
 *
 * @return 1 when the store number is 0 or more, else 0
 */
unsigned int cFEStateRewardGalleryBase::isInStore() const
{
    return (unsigned int) ~(mStoreNum) >> 0x1F;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getIconsFileName__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base has no icon file name (vtable entry 25, +0xCC).
 *
 * The gallery classes override it with their icon file's name (posters: cFEStateRewardGalleryPosters_getIconsFileName__FPv); the cheat-character gallery
 * keeps this one.
 *
 * @return 0
 */
const char* cFEStateRewardGalleryBase::getIconsFileName()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_isIconsLoaded);
#ifdef SKIP_ASM
/**
 * Reports whether a reward gallery's icon file has finished loading (bit 3 of the flags at +0x48).
 *
 * cFEStateRewardGalleryBase_updateIconsLoad sets the bit when the icon file has arrived; cFEStateRewardGalleryBase_loadIcons sets it right away when there is no icon
 * file. An out-of-line inline accessor with no caller.
 *
 * @return 1 when the icons are loaded, else 0
 */
int cFEStateRewardGalleryBase::isIconsLoaded()
{
    return ((int) (mLoadingState) >> 3) & 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getIconID1__FPv);
#ifdef SKIP_ASM
/**
 * Returns -1: the reward-gallery base finds no icon for a reward (vtable entry 26, +0xD4).
 *
 * The poster-style galleries override it with a lookup by the reward's icon name (cFEStateRewardGalleryPosters_getIconID).
 *
 * @return -1
 */
int cFEStateRewardGalleryBase::getIconID(int)
{
    return -0x1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getTextureElement__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base has no texture element for a reward (vtable entry 27, +0xDC).
 *
 * The cheat-character gallery overrides it (cFEStateRewardGalleryCheatChars_getTextureElement looks the reward's texture up in the engine's texture bank).
 *
 * @return 0 (no texture element)
 */
const cTextureElement* cFEStateRewardGalleryBase::getTextureElement(int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_isRewardsLoaded);
#ifdef SKIP_ASM
/**
 * Reports whether a reward gallery's reward list has been built (bit 1 of the flags at +0x48).
 *
 * The gallery code sets bit 1 (clearing bit 0, loading) once the rewards are allocated. An out-of-line inline accessor
 * with no caller.
 *
 * @return 1 when the rewards are loaded, else 0
 */
int cFEStateRewardGalleryBase::isRewardsLoaded()
{
    return ((int) (mLoadingState) >> 1) & 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_allocRewards__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the reward-gallery base builds no reward list (vtable entry 28, +0xE4).
 *
 * Each gallery class overrides it with the code that fills its reward array at +0xA28 (posters: cFEStateRewardGalleryPosters_allocRewards).
 */
void cFEStateRewardGalleryBase::allocRewards()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_purgeRewards__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the reward-gallery base has no reward list to free (vtable entry 29, +0xEC).
 *
 * The gallery classes override it (posters: cFEStateRewardGalleryPosters_purgeRewards clears the list); the destructors call this base version
 * directly.
 */
void cFEStateRewardGalleryBase::purgeRewards()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getReward__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base has no reward to return (vtable entry 34, +0x114).
 *
 * @return 0
 */
const void* cFEStateRewardGalleryBase::getReward(int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getRewardCost__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base gives no reward a price (vtable entry 35, +0x11C).
 *
 * @return 0
 */
int cFEStateRewardGalleryBase::getRewardCost(const void*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getRewardStoreNum__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base puts every reward in store 0 (vtable entry 36, +0x124).
 *
 * @return 0
 */
int cFEStateRewardGalleryBase::getRewardStoreNum(const void*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryBase_getRewardName__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the reward-gallery base has no reward names (vtable entry 37, +0x12C).
 *
 * @return 0 (no name)
 */
const char* cFEStateRewardGalleryBase::getRewardName(const void*)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters_cFEStateRewardGalleryPosters1);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self, void* engine);

/**
 * Constructs the posters gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the posters gallery's vtable cFEStateRewardGalleryPosters_vtbl; the full
 * constructor (cFEStateRewardGalleryPosters_cFEStateRewardGalleryPosters, reward kind 3) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryPosters::cFEStateRewardGalleryPosters1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryPosters_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryPosters;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_28cFEStateRewardGalleryPosters);
#ifdef SKIP_ASM
/**
 * Destroys the posters gallery; it owns nothing of its own, so its gallery base part does the work (it purges the
 * rewards and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryPosters::~cFEStateRewardGalleryPosters()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the posters gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryPosters_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryPosters::getReward(int i)
{
    return mpPosters[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a posters gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryPosters_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryPosters::getRewardCost(const void* pReward)
{
    const tPosterInfo* reward = (const tPosterInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a posters gallery reward: its tPosterInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryPosters_vtbl.
 *
 * @param other  the reward record (a tPosterInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryPosters::getRewardStoreNum(const void* other)
{
    tPosterInfo* poster = (tPosterInfo*)other;
    return poster->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a posters gallery reward: its tPosterInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryPosters_vtbl.
 *
 * @param other  the reward record (a tPosterInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryPosters::getRewardName(const void* other)
{
    tPosterInfo* poster = (tPosterInfo*)other;
    return poster->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards_cFEStateRewardGalleryTradingCards1);
#ifdef SKIP_ASM
/**
 * Constructs the trading-card gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the trading-card gallery's vtable cFEStateRewardGalleryTradingCards_vtbl; the
 * full constructor (cFEStateRewardGalleryTradingCards_cFEStateRewardGalleryTradingCards, reward kind 4) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryTradingCards::cFEStateRewardGalleryTradingCards1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryTradingCards_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryTradingCards;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_33cFEStateRewardGalleryTradingCards);
#ifdef SKIP_ASM
/**
 * Destroys the trading-card gallery; it owns nothing of its own, so its gallery base part does the work (it purges the
 * rewards and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryTradingCards::~cFEStateRewardGalleryTradingCards()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the trading-card gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryTradingCards_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryTradingCards::getReward(int i)
{
    return mpTradingCards[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a trading-card gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryTradingCards_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryTradingCards::getRewardCost(const void* pReward)
{
    const tTradingCardInfo* reward = (const tTradingCardInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a trading-card gallery reward: its tTradingCardInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryTradingCards_vtbl.
 *
 * @param other  the reward record (a tTradingCardInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryTradingCards::getRewardStoreNum(const void* other)
{
    tTradingCardInfo* card = (tTradingCardInfo*)other;
    return card->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a trading-card gallery reward: its tTradingCardInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryTradingCards_vtbl.
 *
 * @param other  the reward record (a tTradingCardInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryTradingCards::getRewardName(const void* other)
{
    tTradingCardInfo* card = (tTradingCardInfo*)other;
    return card->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts_cFEStateRewardGalleryConceptArts1);
#ifdef SKIP_ASM
/**
 * Constructs the concept-art gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the concept-art gallery's vtable cFEStateRewardGalleryConceptArts_vtbl; the full
 * constructor (cFEStateRewardGalleryConceptArts_cFEStateRewardGalleryConceptArts, reward kind 5) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryConceptArts::cFEStateRewardGalleryConceptArts1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryConceptArts_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryConceptArts;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_32cFEStateRewardGalleryConceptArts);
#ifdef SKIP_ASM
/**
 * Destroys the concept-art gallery; it owns nothing of its own, so its gallery base part does the work (it purges the
 * rewards and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryConceptArts::~cFEStateRewardGalleryConceptArts()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the concept-art gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryConceptArts_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryConceptArts::getReward(int i)
{
    return mpConceptArts[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a concept-art gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryConceptArts_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryConceptArts::getRewardCost(const void* pReward)
{
    const tConceptArtInfo* reward = (const tConceptArtInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a concept-art gallery reward: its tConceptArtInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryConceptArts_vtbl.
 *
 * @param other  the reward record (a tConceptArtInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryConceptArts::getRewardStoreNum(const void* other)
{
    tConceptArtInfo* art = (tConceptArtInfo*)other;
    return art->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a concept-art gallery reward: its tConceptArtInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryConceptArts_vtbl.
 *
 * @param other  the reward record (a tConceptArtInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryConceptArts::getRewardName(const void* other)
{
    tConceptArtInfo* art = (tConceptArtInfo*)other;
    return art->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos_cFEStateRewardGalleryVideos1);
#ifdef SKIP_ASM
/**
 * Constructs the video gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the video gallery's vtable cFEStateRewardGalleryVideos_vtbl; the full
 * constructor (cFEStateRewardGalleryVideos_cFEStateRewardGalleryVideos, reward kind 6) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryVideos::cFEStateRewardGalleryVideos1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryVideos_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryVideos;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_27cFEStateRewardGalleryVideos);
#ifdef SKIP_ASM
/**
 * Destroys the video gallery; it owns nothing of its own, so its gallery base part does the work (it purges the rewards
 * and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryVideos::~cFEStateRewardGalleryVideos()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the video gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryVideos_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryVideos::getReward(int i)
{
    return mpVideos[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a video gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryVideos_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryVideos::getRewardCost(const void* pReward)
{
    const tVideoInfo* reward = (const tVideoInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a video gallery reward: its tVideoInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryVideos_vtbl.
 *
 * @param other  the reward record (a tVideoInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryVideos::getRewardStoreNum(const void* other)
{
    tVideoInfo* video = (tVideoInfo*)other;
    return video->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a video gallery reward: its tVideoInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryVideos_vtbl.
 *
 * @param other  the reward record (a tVideoInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryVideos::getRewardName(const void* other)
{
    tVideoInfo* video = (tVideoInfo*)other;
    return video->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys_cFEStateRewardGalleryToys1);
#ifdef SKIP_ASM
/**
 * Constructs the toy gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the toy gallery's vtable cFEStateRewardGalleryToys_vtbl; the full
 * constructor (cFEStateRewardGalleryToys_cFEStateRewardGalleryToys, reward kind 7) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryToys::cFEStateRewardGalleryToys1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryToys_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryToys;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateRewardGalleryToys);
#ifdef SKIP_ASM
/**
 * Destroys the toy gallery; it owns nothing of its own, so its gallery base part does the work (it purges the rewards
 * and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryToys::~cFEStateRewardGalleryToys()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the toy gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryToys_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryToys::getReward(int i)
{
    return mpToys[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a toy gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryToys_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryToys::getRewardCost(const void* pReward)
{
    const tToyInfo* reward = (const tToyInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a toy gallery reward: its tToyInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryToys_vtbl.
 *
 * @param other  the reward record (a tToyInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryToys::getRewardStoreNum(const void* other)
{
    tToyInfo* toy = (tToyInfo*)other;
    return toy->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a toy gallery reward: its tToyInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryToys_vtbl.
 *
 * @param other  the reward record (a tToyInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryToys::getRewardName(const void* other)
{
    tToyInfo* toy = (tToyInfo*)other;
    return toy->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars_cFEStateRewardGalleryCheatChars1);
#ifdef SKIP_ASM
/**
 * Constructs the cheat-character gallery state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(self, 0) and stores the cheat-character gallery's vtable cFEStateRewardGalleryCheatChars_vtbl; the
 * full constructor (cFEStateRewardGalleryCheatChars_cFEStateRewardGalleryCheatChars, reward kind 8) also builds the gallery base and clears the reward list.
 *
 * @return @p self
 */
void* cFEStateRewardGalleryCheatChars::cFEStateRewardGalleryCheatChars1()
{
#if RETAIL_VTABLES
    cUIState_cUIState(this, 0);
    VPTR_OF(cListNode, this) = cFEStateRewardGalleryCheatChars_vtbl;
    return ((void*)this);
#else
    return new (this) cFEStateRewardGalleryCheatChars;
#endif /* RETAIL_VTABLES */
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_31cFEStateRewardGalleryCheatChars);
#ifdef SKIP_ASM
/**
 * Destroys the cheat-character gallery; it owns nothing of its own, so its gallery base part does the work (it purges
 * the rewards and the icon textures) and its cFEState and cUIState parts free it when asked.
 */
cFEStateRewardGalleryCheatChars::~cFEStateRewardGalleryCheatChars()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars_getReward__FPvi);
#ifdef SKIP_ASM
/**
 * Returns the cheat-character gallery's reward @p i: entry @p i of its reward array at +0xA28.
 *
 * Vtable entry 34 (+0x114) of cFEStateRewardGalleryCheatChars_vtbl; no bounds check.
 *
 * @param i  the reward index
 * @return the reward record
 */
const void* cFEStateRewardGalleryCheatChars::getReward(int i)
{
    return mpCheatChars[i];
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars_getRewardCost);
#ifdef SKIP_ASM
/**
 * Returns the price of a cheat-character gallery reward: its mCost, times 10 when positive.
 *
 * Vtable entry 35 (+0x11C) of cFEStateRewardGalleryCheatChars_vtbl; zero and negative values are returned unchanged.
 *
 * @param pReward  the reward record
 * @return the price
 */
int cFEStateRewardGalleryCheatChars::getRewardCost(const void* pReward)
{
    const tCheatCharInfo* reward = (const tCheatCharInfo*)pReward;
    int value = reward->mCost;
    if (value > 0) value = value * 10;
    return value;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars_getRewardStoreNum__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the store number of a cheat-character gallery reward: its tCheatCharInfo's mStoreNum (a signed byte).
 *
 * Vtable entry 36 (+0x124) of cFEStateRewardGalleryCheatChars_vtbl.
 *
 * @param other  the reward record (a tCheatCharInfo)
 * @return the store the reward is sold in
 */
int cFEStateRewardGalleryCheatChars::getRewardStoreNum(const void* other)
{
    tCheatCharInfo* cheatChar = (tCheatCharInfo*)other;
    return cheatChar->mStoreNum;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars_getRewardName__FPvT0);
#ifdef SKIP_ASM
/**
 * Returns the name of a cheat-character gallery reward: its tCheatCharInfo's mNameStringID.
 *
 * Vtable entry 37 (+0x12C) of cFEStateRewardGalleryCheatChars_vtbl.
 *
 * @param other  the reward record (a tCheatCharInfo)
 * @return the reward's name
 */
const char* cFEStateRewardGalleryCheatChars::getRewardName(const void* other)
{
    tCheatCharInfo* cheatChar = (tCheatCharInfo*)other;
    return cheatChar->mNameStringID;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStatePreviewReward_cFEStatePreviewReward1);
#ifdef SKIP_ASM
/**
 * Constructs a reward-preview state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStatePreviewReward_vtbl. The full constructor is
 * cFEStatePreviewReward_cFEStatePreviewReward.
 */
cFEStatePreviewReward::cFEStatePreviewReward() : cFEState(0)
{
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStatePreviewReward_isRewardHorizontal);
#ifdef SKIP_ASM
/**
 * Returns 0.
 *
 * An out-of-line copy with no caller and no table entry; nothing in it shows which class it belongs to.
 *
 * @return 0
 */
int cFEStatePreviewReward::isRewardHorizontal() {
    return 0;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStatePreviewReward_isRewardVertical);
#ifdef SKIP_ASM
/**
 * Returns 0.
 *
 * An out-of-line copy with no caller and no table entry; nothing in it shows which class it belongs to.
 *
 * @return 0
 */
int cFEStatePreviewReward::isRewardVertical() {
    return 0;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStatePreviewReward_isRewardSquare);
#ifdef SKIP_ASM
/**
 * Returns 1.
 *
 * An out-of-line copy with no caller and no table entry; nothing in it shows which class it belongs to.
 *
 * @return 1
 */
int cFEStatePreviewReward::isRewardSquare() {
    return 1;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Lets the video-player state's gaining transition finish at once (vtable entry 7, onGainTransition).
 *
 * Entry 7 of cFEStateVideoPlayer_vtbl, the vtable cFEStateVideoPlayer_cFEStateVideoPlayer stores for the video-player state (video and audio file names at
 * +0x48 and +0x148, movie player at +0x248).
 *
 * @return true (transition done)
 */
bool cFEStateVideoPlayer::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Lets the video-player state's leaving transition finish at once (vtable entry 10, onLoseTransition).
 *
 * Entry 10 of cFEStateVideoPlayer_vtbl, the video-player state's vtable.
 *
 * @return true (transition done)
 */
bool cFEStateVideoPlayer::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_setInterruptible);
#ifdef SKIP_ASM
/**
 * Stores whether the video-player state's movie may be interrupted (+0x270).
 *
 * The constructor cFEStateVideoPlayer_cFEStateVideoPlayer sets it to 1; while it is set, the input handler cFEStateVideoPlayer_onInputBegin stops the movie when the
 * input's entry 5 or 6 answers nonzero. An out-of-line inline setter with no caller.
 *
 * @param value  nonzero to let input stop the movie
 */
void cFEStateVideoPlayer::setInterruptible(bool value)
{
    mInterruptible = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_setFullScreen);
#ifdef SKIP_ASM
/**
 * Stores the full-screen option of the video-player state's movie (+0x258, in the play options at +0x24C).
 *
 * An out-of-line inline setter with no caller.
 *
 * @param value  nonzero for full screen
 */
void cFEStateVideoPlayer::setFullScreen(bool value)
{
    mOptions.bFullScreen = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_setSound);
#ifdef SKIP_ASM
/**
 * Stores the sound option of the video-player state's movie (+0x254, in the play options at +0x24C).
 *
 * An out-of-line inline setter with no caller. The start routine cFEStateVideoPlayer_Start also sets the word to 1.
 *
 * @param value  nonzero to play the movie's sound
 */
void cFEStateVideoPlayer::setSound(bool value)
{
    mOptions.bSoundOn = value;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateVideoPlayer_setOptions);
#ifdef SKIP_ASM
/**
 * Copies a whole set of movie play options (0x24 bytes) into the video-player state at +0x24C.
 *
 * cFEStateVideoPlayer_Start hands that block to the movie player when the video starts. An out-of-line inline setter with no
 * caller.
 *
 * @param src  the options to copy (nine words)
 */
void cFEStateVideoPlayer::setOptions(tMoviePlayOptions* src)
{
    mOptions = *src;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMountainRoom_cFEStateMountainRoom1);
#ifdef SKIP_ASM
/**
 * Constructs a mountain-room state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateMountainRoom_vtbl; the full constructor is
 * cFEStateMountainRoom_cFEStateMountainRoom.
 */
cFEStateMountainRoom::cFEStateMountainRoom() : cFEState(0)
{
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMountainRoom_isPeakPassLoaded);
#ifdef SKIP_ASM
/**
 * Reports whether the mountain room has no peak-pass load outstanding: its load slot (+0xBC) is -1.
 *
 * The room starts the pass image load in its constructor and resets the slot to -1 once the image is taken
 * (cFEStateMountainRoom_updateTextureLoad). An out-of-line inline accessor with no caller.
 *
 * @return true when the slot is -1, else false
 */
bool cFEStateMountainRoom::isPeakPassLoaded()
{
    return ~(mTextureFileIndex) == 0;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMountainRoom_hidePass);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Hides the mountain room's peak-pass group (the widget at +0x48).
 *
 * Calls its setVisible with 0, as cFEStateMountainRoom_onInputBegin does to close the pass view. No null check.
 */
void cFEStateMountainRoom::hidePass()
{
    ((cUIThing*)mpPassGroup)->setVisible(0);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMountainRoom_isPassVisible);
#ifdef SKIP_ASM
/**
 * Reports whether the mountain room's peak-pass group (mpPassGroup) is visible.
 *
 * Reads the mVisible bit (bit 6) of the widget's mAttr; 0 when there is no widget. An out-of-line inline accessor with
 * no caller.
 *
 * @return 1 when the pass is shown, else 0
 */
int cFEStateMountainRoom::isPassVisible()
{
    int var_2;
    cUIGroup* temp_3;

    temp_3 = mpPassGroup;
    var_2 = 0;
    if (temp_3 != 0) {
        var_2 = temp_3->mAttr.isVisible();
    }
    return var_2;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMountainRoom_isPassFrontVisible);
#ifdef SKIP_ASM
/**
 * Reports whether both the mountain room's peak-pass group (mpPassGroup) and its pass picture (mpPassFrontGroup) are
 * visible.
 *
 * Each check reads the widget's mVisible bit (bit 6 of mAttr) and is 0 for a missing widget.
 * cFEStateMountainRoom_updateTextureLoad makes the same test before showing the pass. An out-of-line inline accessor
 * with no caller.
 *
 * @return 1 when both are shown, else 0
 */
int cFEStateMountainRoom::isPassFrontVisible()
{
    int frontVisible;
    int groupVisible;
    cUIGroup* group;
    cUIGroup* front;

    // each group's isVisible(): tAttrThing's mVisible, bit 6 of the mAttr word
    group = mpPassGroup;
    frontVisible = 0;
    groupVisible = 0;
    if (group != 0) {
        groupVisible = group->mAttr.isVisible();
    }
    if (groupVisible != 0) {
        front = mpPassFrontGroup;
        if (front != 0) {
            frontVisible = front->mAttr.isVisible();
        }
    }
    return frontVisible;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStatePeakRoom_cFEStatePeakRoom1);
#ifdef SKIP_ASM
/**
 * Constructs a peak-room state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStatePeakRoom_vtbl.
 */
cFEStatePeakRoom::cFEStatePeakRoom() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStatePeakRoom);
#ifdef SKIP_ASM
/**
 * Destroys the peak room front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStatePeakRoom::~cFEStatePeakRoom()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateTrophyRoom_cFEStateTrophyRoom1);
#ifdef SKIP_ASM
/**
 * Constructs a trophy-room state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateTrophyRoom_vtbl.
 */
cFEStateTrophyRoom::cFEStateTrophyRoom() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateTrophyRoom);
#ifdef SKIP_ASM
/**
 * Destroys the trophy-room front-end state: releases its five loaded images (purgeTextures); its cFEState and cUIState
 * parts do the rest and free it when asked.
 */
cFEStateTrophyRoom::~cFEStateTrophyRoom()
{
    purgeTextures();
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardsRoom_cFEStateRewardsRoom1);
#ifdef SKIP_ASM
/**
 * Constructs a rewards-room state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateRewardsRoom_vtbl. The full constructor is
 * cFEStateRewardsRoom_cFEStateRewardsRoom.
 */
cFEStateRewardsRoom::cFEStateRewardsRoom() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRewardsRoom);
#ifdef SKIP_ASM
/**
 * Destroys the rewards room front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateRewardsRoom::~cFEStateRewardsRoom()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardsRoom_isInStore);
#ifdef SKIP_ASM
/**
 * Reports whether the rewards room was opened as a store: its flag at +0x4C.
 *
 * The constructor cFEStateRewardsRoom_cFEStateRewardsRoom stores its inStore argument there. An out-of-line inline accessor with no caller.
 *
 * @return the in-store flag
 */
int cFEStateRewardsRoom::isInStore()
{
    return (mInStore);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEPopupSelectMultiplayerMode);
#ifdef SKIP_ASM
/**
 * Destroys the multiplayer-mode selection popup; it owns nothing of its own, so its cUIState part does the work and
 * frees it when asked.
 */
cFEPopupSelectMultiplayerMode::~cFEPopupSelectMultiplayerMode()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onCreateScreen);
#ifdef SKIP_ASM
/**
 * Opens the multiplayer-mode popup ("86multiplayermode").
 */
void cFEPopupSelectMultiplayerMode::onCreateScreen()
{
    int hash = GetHashValue32("86multiplayermode");
    mHashName = hash;
    cUIScreen* screen = (cUIScreen*)mpEngine->addScreenByHashName(this, hash, 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onWidgetCreate);
#ifdef SKIP_ASM
/**
 * Sets up the multiplayer-mode popup's widgets: menu0000 becomes a wrapping two-item menu (mAttr bits 0 and 7),
 * items "0" and "1" get mMiscData 0 and 1.
 *
 * @param item  the widget being created (On Tour cUIThing* pWidget)
 */
void cFEPopupSelectMultiplayerMode::onWidgetCreate(cUIThing* item)
{
    int itemHash = item->mHashName;
    if (itemHash == GetHashValue32("menu0000")) {
        item->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
        ((cUIMenu*)item)->setScrollableMenu(2);
        item->mAttr.mWrap = true;
        return;
    }
    int itemHash2 = item->mHashName;
    if (itemHash2 == GetHashValue32("0")) {
        item->mMiscData = 0;
        return;
    }
    int itemHash3 = item->mHashName;
    if (itemHash3 == GetHashValue32("1")) {
        item->mMiscData = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onWidgetEvent);
#ifdef SKIP_ASM
/**
 * Closes the multiplayer-mode popup: select (kONNEXT) records the chosen mode, back (kONPREV) cancels.
 *
 * Select stores whether item 1 was chosen in cFEPopupSelectMultiplayerMode::selectedMode, which the front end checks
 * when it starts the next multiplayer state.
 *
 * @param pWidget  the widget that sent the event
 * @param Event  the widget event
 */
void cFEPopupSelectMultiplayerMode::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    switch (Event) {
    case cUIState::kONNEXT: {
        cUIEngine* engine = mpEngine;
        mMultiMode = 1;
        cFEPopupSelectMultiplayerMode::selectedMode = pWidget->mMiscData != 0;
        engine->mStateStack.pop(1);
        break;
    }
    case cUIState::kONPREV: {
        cUIEngine* engine = mpEngine;
        mMultiMode = 0;
        engine->mStateStack.pop(1);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Handles the multiplayer-mode popup's menu events by moving the selection on scroll events.
 *
 * cUIMenu_onInputChangeItem() sends kSCROLLUP when the menu scrolls up and kSCROLLDOWN when it scrolls down.
 * kSCROLLDOWN selects item @p idx + 1; kSCROLLUP selects @p idx - 1 and then, falling through into kSCROLLDOWN's
 * case, @p idx + 1.
 *
 * @param menu  the menu that sent the event
 * @param key   menu event number (On Tour: Event)
 * @param idx   the event's index argument (the menu's scroll offset for kSCROLLUP and kSCROLLDOWN)
 * @return always 0x101, the base handler's result
 */
int cFEPopupSelectMultiplayerMode::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int idx)
{
    switch (key) {
    default:
        break;
    case cUIMenu::kSCROLLUPDATE:
    case cUIMenu::kSCROLLCHANGE:
    case cUIMenu::kONNEXT:
    case cUIMenu::kONPREVIOUS:
        if (key < cUIMenu::kONNEXT) {
            return 257;
        }
        break;
    case cUIMenu::kSCROLLUP:
        menu->setSelectedByIndex(idx - 1);
    case cUIMenu::kSCROLLDOWN:
        menu->setSelectedByIndex(idx + 1);
        break;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_getData__FPv);
#ifdef SKIP_ASM
signed char cFEPopupSelectMultiplayerMode_getData(void* vself) __asm__("cFEPopupSelectMultiplayerMode_getData__FPv");

/**
 * Returns whether a multiplayer mode was chosen in the popup: its getData override (vtable slot 23, void* there).
 *
 * @return 1 after an entry was chosen (widget event 5), 0 after widget event 6 (probably cancel)
 */
signed char cFEPopupSelectMultiplayerMode_getData(void* vself)
{
    cFEPopupSelectMultiplayerMode* self = (cFEPopupSelectMultiplayerMode*)vself;
    return self->mMultiMode;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the multiplayer-mode selection popup's gain transition at once.
 *
 * The state stack update cUIStateStack_updateLoop() ends a state's gain transition once this returns nonzero.
 *
 * @return always true (transition finished)
 */
bool cFEPopupSelectMultiplayerMode::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the multiplayer-mode selection popup's lose transition at once.
 *
 * The state stack update cUIStateStack_updateLoop() ends a state's lose transition once this returns nonzero.
 *
 * @return always true (transition finished)
 */
bool cFEPopupSelectMultiplayerMode::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAudioOptions_cFEStateAudioOptions1);
#ifdef SKIP_ASM
/**
 * Constructs an audio-options state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateAudioOptions_vtbl; the full constructor is
 * cFEStateAudioOptions_cFEStateAudioOptions.
 */
cFEStateAudioOptions::cFEStateAudioOptions() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateAudioOptions);
#ifdef SKIP_ASM
/**
 * Destroys the audio-options front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the
 * work and free it when asked.
 */
cFEStateAudioOptions::~cFEStateAudioOptions()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAudioOptions_isInStore);
#ifdef SKIP_ASM
/**
 * Reports whether the audio options were opened from a store: the flag at +0x74.
 *
 * An out-of-line inline accessor with no caller.
 *
 * @return the in-store flag
 */
int cFEStateAudioOptions::isInStore()
{
    return (mInStore);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_cFEStateRequestLine1);
#ifdef SKIP_ASM
/**
 * Constructs a request-line (radio playlist) state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateRequestLine_vtbl.
 */
cFEStateRequestLine::cFEStateRequestLine() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRequestLine);
#ifdef SKIP_ASM
/**
 * Destroys the request-line front-end state; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateRequestLine::~cFEStateRequestLine()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_isInStore);
#ifdef SKIP_ASM
/**
 * Reports whether the request line was opened as a store: the flag at +0x16C.
 *
 * An out-of-line inline accessor with no caller.
 *
 * @return the in-store flag
 */
int cFEStateRequestLine::isInStore()
{
    return (mInStore);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_countBits);
#ifdef SKIP_ASM
/**
 * Counts the set bits of a 64-bit mask.
 *
 * @param requestLine  the request-line state (not used)
 * @param bits    the 64-bit mask
 * @return the number of bits set (0..64)
 */
int cFEStateRequestLine::countBits(tSongMask bits)
{
    int count;
    int i;
    int bit;

    count = 0;
    i = 0;
    do {
        bit = (bits >> i) & 1;
        i += 1;
        count += bit;
    } while (i < kMaxSongs);
    return count;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_selectSong);
#ifdef SKIP_ASM
/**
 * Adds song @p bit to the request line's playlist: sets that bit of the 64-bit mask at +0x158.
 *
 * @param bit  the song index (0..63)
 */
void cFEStateRequestLine::selectSong(int bit)
{
    mPlaylist |= SONG_BIT_S64(bit);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_unselectSong);
#ifdef SKIP_ASM
/**
 * Removes song @p bit from the request line's playlist: clears that bit of the 64-bit mask at +0x158.
 *
 * @param bit  the song index (0..63)
 */
void cFEStateRequestLine::unselectSong(int bit)
{
    mPlaylist &= ~SONG_BIT_S64(bit);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_isEmptyPlaylist);
#ifdef SKIP_ASM
/**
 * Reports whether the request line's playlist (the 64-bit mask at +0x158) is empty.
 *
 * @param requestLine  the request-line state
 * @return true when no song is selected, else false
 */
bool cFEStateRequestLine::isEmptyPlaylist()
{
    return (SONG_S64(mPlaylist)) == 0;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_isOnlySongInPlaylist);
#ifdef SKIP_ASM
/**
 * Reports whether song @p bit is the only song the playlist could hold: no other bit of the mask at +0x158 is set.
 *
 * Also true for an empty playlist, since the song's own bit is ignored.
 *
 * @param bit  the song index (0..63)
 * @return true when no other song is selected, else false
 */
bool cFEStateRequestLine::isOnlySongInPlaylist(int bit)
{
    return (SONG_S64(mPlaylist) & ~SONG_BIT_S64(bit)) == 0;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_isSongSelected);
#ifdef SKIP_ASM
/**
 * Reports whether song @p bit is in the request line's playlist (bit @p bit of the mask at +0x158).
 *
 * @param bit  the song index (0..63)
 * @return 1 when selected, else 0
 */
int cFEStateRequestLine::isSongSelected(int bit)
{
    return (mPlaylist >> bit) & 1;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_getNumSongsInPlaylist);
#ifdef SKIP_ASM
/**
 * Counts the songs in the request line's playlist (the set bits of the 64-bit mask at +0x158).
 *
 * @param requestLine  the request-line state
 * @return the number of selected songs
 */
int cFEStateRequestLine::getNumSongsInPlaylist()
{
    int temp_2;
    int var_4;
    int var_5;

    var_5 = 0;
    var_4 = 0;
    do {
        temp_2 = (SONG_U64(mPlaylist) >> var_4) & 1;
        var_4 += 1;
        var_5 += temp_2;
    } while (var_4 < kMaxSongs);
    return var_5;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_isSongOwned);
#ifdef SKIP_ASM
/**
 * Reports whether song @p bit is owned (bit @p bit of the 64-bit mask at +0x160).
 *
 * @param bit  the song index (0..63)
 * @return 1 when owned, else 0
 */
int cFEStateRequestLine::isSongOwned(int bit)
{
    return (mOwnedSong >> bit) & 1;
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_ownSong);
#ifdef SKIP_ASM
/**
 * Marks song @p bit as owned: sets that bit of the 64-bit mask at +0x160.
 *
 * @param bit  the song index (0..63)
 */
void cFEStateRequestLine::ownSong(int bit)
{
    mOwnedSong |= SONG_BIT_S64(bit);
}
#endif
//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRequestLine_getNumOwnedSongs);
#ifdef SKIP_ASM
/**
 * Counts the owned songs (the set bits of the 64-bit mask at +0x160): the store's count (SONG_STORE: on the host, SSX
 * 3's songs alone; the song packs' songs, owned, are never counted).
 *
 * @param requestLine  the request-line state
 * @return the number of owned songs
 */
int cFEStateRequestLine::getNumOwnedSongs()
{
    int temp_2;
    int var_4;
    int var_5;

    var_5 = 0;
    var_4 = 0;
    do {
        temp_2 = (SONG_STORE(mOwnedSong) >> var_4) & 1;
        var_4 += 1;
        var_5 += temp_2;
    } while (var_4 < kMaxSongs);
    return var_5;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_8cFESound);
#ifdef SKIP_ASM
/**
 * Destroys the front end's sound interface; it owns nothing of its own, so its cUISoundInterface part does the work and
 * g++ frees it when asked. cFESound_cFESound (fe/fesound) builds it; its play routine is cFESound_playSound.
 */
cFESound::~cFESound()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFESound_soundInitialize__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the front end's sound interface needs no set-up (entry 3 of cFESound_vtbl).
 */
void cFESound::soundInitialize()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFESound_soundShutdown__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the front end's sound interface has nothing to shut down (entry 4 of cFESound_vtbl).
 */
void cFESound::soundShutdown()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_8cOVSound);
#ifdef SKIP_ASM
/**
 * Destroys the overlay sound interface; it owns nothing of its own (On Tour: only mDummyVar at +0x4), so its
 * cUISoundInterface part does the work and g++ frees it when asked.
 */
cOVSound::~cOVSound()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cOVSound_soundInitialize__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the overlay sound interface needs no set-up.
 *
 * Empty, like On Tour's cOVSound::soundInitialize. Vtable slot 3 of cOVSound_vtbl, after cOVSound_playSound (slot 2, which
 * plays the menu sounds) and before cOVSound_soundShutdown.
 */
void cOVSound::soundInitialize()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cOVSound_soundShutdown__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the overlay sound interface has nothing to shut down.
 *
 * Empty, like On Tour's cOVSound::soundShutdown. Vtable slot 4 of cOVSound_vtbl, the last one.
 */
void cOVSound::soundShutdown()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateSelectMultiplayerMode_cFEStateSelectMultiplayerMode1);
#ifdef SKIP_ASM
/**
 * Constructs a select-multiplayer-mode state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateSelectMultiplayerMode_vtbl.
 */
cFEStateSelectMultiplayerMode::cFEStateSelectMultiplayerMode() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEStateSelectMultiplayerMode);
#ifdef SKIP_ASM
/**
 * Destroys the select-multiplayer-mode menu; it owns nothing of its own, so its cFEState and cUIState parts do the work
 * and free it when asked.
 */
cFEStateSelectMultiplayerMode::~cFEStateSelectMultiplayerMode()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateMPCircuit_cFEStateMPCircuit1);
#ifdef SKIP_ASM
/**
 * Constructs a multiplayer-circuit state with no engine (the default-constructor copy).
 *
 * Runs the cUIState constructor cUIState_cUIState(0) and stores cFEStateMPCircuit_vtbl.
 */
cFEStateMPCircuit::cFEStateMPCircuit() : cFEState(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateMPCircuit);
#ifdef SKIP_ASM
/**
 * Destroys the multiplayer circuit front-end state; it owns nothing of its own, so its cFEState and cUIState parts do
 * the work and free it when asked.
 */
cFEStateMPCircuit::~cFEStateMPCircuit()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEUseExistingAccount_cFEUseExistingAccount1);
#ifdef SKIP_ASM
/**
 * Constructs the use-existing-account state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then
 * installs cFEUseExistingAccount_vtbl, sets mszEmail to cBXString_EmptyString and clears unk_6D0 and
 * mpTextForgotPassword.
 */
cFEUseExistingAccount::cFEUseExistingAccount() : cFEStateNet(0, 0)
{
    unk_6D0 = 0;
    mpTextForgotPassword = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEUseExistingAccount_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the use-existing-account state publishes the player's buddy presence as offline.
 *
 * Entry 29 (+0xEC) of cFEUseExistingAccount_vtbl; cFEStateNet's cFEStateNet_publishPresence asks this entry (func_001DE870, 1, by
 * default) whether to show the player online.
 *
 * @return 0
 */
int cFEUseExistingAccount::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateSelectPersona_cFEStateSelectPersona1);
#ifdef SKIP_ASM
/**
 * Constructs the persona selection state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateSelectPersona_vtbl.
 */
cFEStateSelectPersona::cFEStateSelectPersona() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateSelectPersona);
#ifdef SKIP_ASM
/**
 * Destroys the online persona select state; it owns nothing of its own, so its cFEStateNet part does the work and frees
 * it when asked.
 */
cFEStateSelectPersona::~cFEStateSelectPersona()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateSelectPersona_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the select-persona state publishes the player's buddy presence as offline.
 *
 * Entry 29 (+0xEC) of cFEStateSelectPersona_vtbl; cFEStateNet's cFEStateNet_publishPresence asks this entry (func_001DE870, 1, by
 * default) whether to show the player online.
 *
 * @return 0
 */
int cFEStateSelectPersona::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateSelectPersona_publishPresence__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the select-persona state does not publish the player's buddy presence when it gains focus.
 *
 * Entry 32 (+0x104) of cFEStateSelectPersona_vtbl, replacing cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus
 * calls.
 */
void cFEStateSelectPersona::publishPresence()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChallengePopup_cFEStateChallengePopup1);
#ifdef SKIP_ASM
/**
 * Constructs the challenge popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateChallengePopup_vtbl, points mpEventOptions at the default table cFEStateChallengePopup::defaultEventOptions
 * and clears mbChallengeSent.
 */
cFEStateChallengePopup::cFEStateChallengePopup() : cFEStateNet(0, 0)
{
    mpEventOptions = cFEStateChallengePopup::defaultEventOptions;
    mbChallengeSent = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateChallengePopup);
#ifdef SKIP_ASM
/**
 * Destroys the online challenge popup: tells its parent state (mpParentState, virtual slot 32) that it is going away;
 * the cFEStateNet part does the rest and frees it when asked.
 */
cFEStateChallengePopup::~cFEStateChallengePopup()
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    parent->publishPresence();
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChallengePopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the challenge popup: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateChallengePopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChallengeReceivedPopup_cFEStateChallengeReceivedPopup1);
#ifdef SKIP_ASM
/**
 * Constructs the challenge-received popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then
 * installs cFEStateChallengeReceivedPopup_vtbl and sets mszChallenger to cBXString_EmptyString.
 */
cFEStateChallengeReceivedPopup::cFEStateChallengeReceivedPopup() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_30cFEStateChallengeReceivedPopup);
#ifdef SKIP_ASM
/**
 * Destroys the challenge-received popup: tells its parent state (mpParentState, virtual slot 32) that it is going away
 * and destroys the challenger's name (mszChallenger); the cFEStateNet part does the rest and frees it when asked.
 */
cFEStateChallengeReceivedPopup::~cFEStateChallengeReceivedPopup()
{
    cFEStateNet* parent = (cFEStateNet*)mpParentState;
    parent->publishPresence();
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateChallengeReceivedPopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the challenge-received popup: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateChallengeReceivedPopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateOnlineCharacterSelect_cFEStateOnlineCharacterSelect1);
#ifdef SKIP_ASM
/**
 * Constructs the online character select without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * mbConfirmed and installs cFEStateOnlineCharacterSelect_vtbl.
 */
cFEStateOnlineCharacterSelect::cFEStateOnlineCharacterSelect() : cFEStateNet(0, 0)
{
    mbConfirmed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEStateOnlineCharacterSelect);
#ifdef SKIP_ASM
/**
 * Destroys the online character select state; it owns nothing of its own, so its cFEStateNet part does the work and
 * frees it when asked.
 */
cFEStateOnlineCharacterSelect::~cFEStateOnlineCharacterSelect()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetConfig_cFEStateNetConfig1);
#ifdef SKIP_ASM
/**
 * Constructs the network configuration state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then
 * installs cFEStateNetConfig_vtbl and clears its fields: miSelectedSetting, miNumSettings, mbCancelled, mbPushLogin,
 * mpLBAdapters, mpLBSettings, unk_6F0, mpMenuConfig, mpConfigRectangle, mpNoConfiguration, mbAuthFailed,
 * mpustrPopupText and the three mpustrAuthError entries.
 */
cFEStateNetConfig::cFEStateNetConfig() : cFEStateNet(0, 0)
{
    miSelectedSetting = 0;
    miNumSettings = 0;
    mbCancelled = 0;
    mbPushLogin = 0;
    mpLBAdapters = 0;
    mpLBSettings = 0;
    unk_6F0 = 0;
    mpMenuConfig = 0;
    mpConfigRectangle = 0;
    mpNoConfiguration = 0;
    mbAuthFailed = 0;
    mpustrPopupText = 0;
    mpustrAuthError[0] = 0;
    mpustrAuthError[1] = 0;
    mpustrAuthError[2] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetConfig_publishPresence__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the network-configuration state does not publish the player's buddy presence when it gains focus.
 *
 * Entry 32 (+0x104) of cFEStateNetConfig_vtbl, replacing cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus
 * calls.
 */
void cFEStateNetConfig::publishPresence()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetConfig_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the network-configuration state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateNetConfig_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateNetConfig::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNAS_cFEStateAuthDNAS1);
#ifdef SKIP_ASM
/**
 * Constructs the DNAS authentication state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then
 * installs cFEStateAuthDNAS_vtbl, clears mpAuth, mpTextAuth, miState and mpustrText, and sets unk_6F4 to 2 and unk_6F8
 * to 30.
 */
cFEStateAuthDNAS::cFEStateAuthDNAS() : cFEStateNet(0, 0)
{
    mpAuth = 0;
    mpTextAuth = 0;
    miState = 0;
    unk_6F4 = 2;
    unk_6F8 = 0x1E;
    mpustrText = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNAS_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Opening transition of the DNAS authentication state: nothing to animate, so it reports the transition done at once.
 *
 * @return 1 (done)
 */
bool cFEStateAuthDNAS::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNAS_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the DNAS authentication state: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateAuthDNAS::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNAS_publishPresence__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the DNAS authentication state does not publish the player's buddy presence when it gains focus.
 *
 * Entry 32 (+0x104) of cFEStateAuthDNAS_vtbl, replacing cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus
 * calls.
 */
void cFEStateAuthDNAS::publishPresence()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNAS_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the DNAS authentication state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateAuthDNAS_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateAuthDNAS::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNASError_cFEStateAuthDNASError1);
#ifdef SKIP_ASM
/**
 * Constructs the DNAS authentication error popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then
 * installs cFEStateAuthDNASError_vtbl and clears mpustrTitle, mpustrBody and mpustrFooter.
 */
cFEStateAuthDNASError::cFEStateAuthDNASError() : cFEStateNet(0, 0)
{
    mpustrBody = 0;
    mpustrFooter = 0;
    mpustrTitle = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNASError_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the DNAS error state: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateAuthDNASError::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNASError_publishPresence__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the DNAS error state does not publish the player's buddy presence when it gains focus.
 *
 * Entry 32 (+0x104) of cFEStateAuthDNASError_vtbl, replacing cFEStateNet's cFEStateNet_publishPresence, which cFEStateNet_onGainFocus
 * calls.
 */
void cFEStateAuthDNASError::publishPresence()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateAuthDNASError_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the DNAS error state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateAuthDNASError_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateAuthDNASError::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetAccountMem_onGainTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the account memory-card popup's gain-focus transition at once.
 *
 * @return always 1 (the transition is done)
 */
bool cFEStateNetAccountMem::onGainTransition(bool)
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetAccountMem_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Ends the account memory-card popup's lose-focus transition at once.
 *
 * @return always true (the transition is done)
 */
bool cFEStateNetAccountMem::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateStep1_cFEStateCreateStep11);
#ifdef SKIP_ASM
/**
 * Constructs an account-creation step-1 state with no engine (the default-constructor copy).
 *
 * Runs cFEStateNet_cFEStateNet(0, 0), stores cFEStateCreateStep1_vtbl, points mszSavedPassword, mszSavedConfirm
 * and mszSavedMail at the empty cBXString rep, sets mbEditAccount to 1 and clears mpStaticContinue.
 */
cFEStateCreateStep1::cFEStateCreateStep1() : cFEStateNet(0, 0)
{
    mbEditAccount = 1;
    mpStaticContinue = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Destroys the first account-creation step: destroys its saved e-mail, confirmation and password strings; the
 * cFEStateNet part does the rest and frees it when asked.
 */
cFEStateCreateStep1::~cFEStateCreateStep1()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateStep1_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the account-creation step-1 state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateCreateStep1_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateCreateStep1::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateStep2_cFEStateCreateStep21);
#ifdef SKIP_ASM
/**
 * Constructs an account-creation step-2 state with no engine (the default-constructor copy).
 *
 * Runs cFEStateNet_cFEStateNet(0, 0) and stores cFEStateCreateStep2_vtbl.
 */
cFEStateCreateStep2::cFEStateCreateStep2() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateCreateStep2);
#ifdef SKIP_ASM
/**
 * Destroys the second account-creation step; it owns nothing of its own, so its cFEStateNet part does the work and
 * frees it when asked.
 */
cFEStateCreateStep2::~cFEStateCreateStep2()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateStep2_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the account-creation step-2 state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateCreateStep2_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateCreateStep2::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateDuplicate_cFEStateCreateDuplicate1);
#ifdef SKIP_ASM
/**
 * Constructs the duplicate-account popup without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs
 * cFEStateCreateDuplicate_vtbl.
 */
cFEStateCreateDuplicate::cFEStateCreateDuplicate() : cFEStateNet(0, 0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
/**
 * Destroys the duplicate-account popup; it owns nothing of its own, so its cFEStateNet part does the work and frees it
 * when asked.
 */
cFEStateCreateDuplicate::~cFEStateCreateDuplicate()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateCreateDuplicate_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the duplicate-account state counts the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateCreateDuplicate_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateCreateDuplicate::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLogin_cFEStateLogin1);
#ifdef SKIP_ASM
/**
 * Constructs the login state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * mpustrDisconnect and installs cFEStateLogin_vtbl.
 */
cFEStateLogin::cFEStateLogin() : cFEStateNet(0, 0)
{
    mpustrDisconnect = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLogin_publishPresence__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the login and re-login states do not publish the player's buddy presence when they gain focus.
 *
 * Entry 32 (+0x104) of cFEStateLogin_vtbl and cFEStateRelogin_vtbl, replacing cFEStateNet's cFEStateNet_publishPresence, which
 * cFEStateNet_onGainFocus calls.
 */
void cFEStateLogin::publishPresence()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateLogin_isOnlineState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0, so the login and re-login states count the player as offline for buddy presence.
 *
 * Entry 29 (+0xEC) of cFEStateLogin_vtbl and cFEStateRelogin_vtbl, replacing cFEStateNet's func_001DE870 (returns 1).
 *
 * @return 0
 */
int cFEStateLogin::isOnlineState()
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateStats);
#ifdef SKIP_ASM
/**
 * Destroys the online stats state; it owns nothing of its own, so its cFEStateNet part does the work and frees it when
 * asked.
 */
cFEStateStats::~cFEStateStats()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateStats_onMenuGainFocus__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing when a menu of this state gains the focus (an empty onMenuGainFocus override).
 *
 * On Tour's version also takes the root group (cUIGroup*), which this declaration leaves out.
 */
void cFEStateStats::onMenuGainFocus(cUIGroup*)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateNetNews);
#ifdef SKIP_ASM
/**
 * Destroys the state: its vtable, then the cFEStateNet destructor (which frees the object when asked to).
 */
cFEStateNetNews::~cFEStateNetNews()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetNews_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the server-news state: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateNetNews::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRelogin_cFEStateRelogin1);
#ifdef SKIP_ASM
/**
 * Constructs the relogin state without an engine: the cFEStateLogin constructor with 0, then cFEStateRelogin_vtbl.
 */
cFEStateRelogin::cFEStateRelogin() : cFEStateLogin(0)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateRelogin);
#ifdef SKIP_ASM
/**
 * Destroys the relogin state: its vtable, then the login state's destructor (which frees the object when asked to).
 */
cFEStateRelogin::~cFEStateRelogin()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateRelogin_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Lets the transition away from the relogin state proceed at once.
 *
 * @return true (done)
 */
bool cFEStateRelogin::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetMessenger_cFEStateNetMessenger1);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sAlloc_E0F60 {
    sAlloc_E0F60() {}
    sAlloc_E0F60(const sAlloc_E0F60&) {}
};

// The zeroed triple at 0x6E8 looks like an STL vector; its constructor takes an
// allocator temporary, which is what leaves the unused stack slot.
static inline void InitVec_E0F60(void* vvself, const sAlloc_E0F60& a = sAlloc_E0F60())
{
    cFEStateNetMessenger* vself = (cFEStateNetMessenger*)vvself;
    cFEStateNetMessenger* self = (cFEStateNetMessenger*)vself;
    self->mNames.mpStart = 0;
    self->mNames.mpFinish = 0;
    self->mNames.mpEndOfStorage = 0;
}

/**
 * Constructs the messenger state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then installs its
 * vtable cFEStateNetMessenger_vtbl, sets mszFoundName, mszSearchName and mszShownName to cBXString_EmptyString and
 * clears the three words at +0x6E8 (a vector's begin, end and capacity).
 */
cFEStateNetMessenger::cFEStateNetMessenger() : cFEStateNet(0, 0)
{
    InitVec_E0F60(this);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetMessenger_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Lets the transition away from the messenger proceed at once.
 *
 * @return true
 */
bool cFEStateNetMessenger::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateNetMessenger_onGainTransition);
#ifdef SKIP_ASM
/**
 * Publishes the messenger presence through its own vtable slot 32 (cFEStateNetMessenger_publishPresence, which reports the player as "in the
 * messenger") and lets the transition proceed.
 *
 * @return 1
 */
bool cFEStateNetMessenger::onGainTransition(bool)
{
    // cFEStateNetMessenger_vtbl entry 32: cFEStateNetMessenger_publishPresence (publish the presence)
    publishPresence();
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateReadMessagePopup_cFEStateReadMessagePopup1);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

struct sAlloc_E0FF0 {
    sAlloc_E0FF0() {}
    sAlloc_E0FF0(const sAlloc_E0FF0&) {}
};

// The zeroed triple at 0x6DC is the STL vector mMessages; its constructor takes an
// allocator temporary, which is what leaves the unused stack slot.
static inline void InitVec_E0FF0(cFEStateReadMessagePopup* self, const sAlloc_E0FF0& a = sAlloc_E0FF0())
{
    self->mMessages.mpStart = 0;
    self->mMessages.mpFinish = 0;
    self->mMessages.mpEndOfStorage = 0;
}

/**
 * Constructs a read-message popup with no engine (the default-constructor copy).
 *
 * Runs cFEStateNet_cFEStateNet(0, 0), stores cFEStateReadMessagePopup_vtbl, points mszSender at the empty
 * cBXString rep and zeroes the message vector mMessages (mpStart, mpFinish, mpEndOfStorage).
 */
cFEStateReadMessagePopup::cFEStateReadMessagePopup() : cFEStateNet(0, 0)
{
    InitVec_E0FF0(this);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFEStateReadMessagePopup_onLoseTransition__FPv);
#ifdef SKIP_ASM
/**
 * Leaving transition of the read-message popup: nothing to animate, so it reports the transition done at once.
 *
 * @return true (done)
 */
bool cFEStateReadMessagePopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUISoundInterface__cUISoundInterface);
#ifdef SKIP_ASM
/**
 * Destroys a base UI sound interface, freeing it when asked.
 *
 * Stores the base sound-interface vtable cUISoundInterface_vtbl at +0x0 and calls operator_delete when bit 0 of @p flags is set.
 * cUISoundInterface_vtbl is also the vtable of the null sound object gUISoundNull.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cUISoundInterface__cUISoundInterface(cUISoundInterface* self, int flags)
{
    self->cUISoundInterface::~cUISoundInterface();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUISoundInterface_playSound__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI sound interface plays no sound (entry 2 of cUISoundInterface_vtbl).
 */
void cUISoundInterface::playSound(int)
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUISoundInterface_soundInitialize__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI sound interface needs no set-up (entry 3 of cUISoundInterface_vtbl).
 */
void cUISoundInterface::soundInitialize()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUISoundInterface_soundShutdown__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI sound interface has nothing to shut down (entry 4 of cUISoundInterface_vtbl).
 */
void cUISoundInterface::soundShutdown()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUILocaleInterface_setTextNumCharFlag);
#ifdef SKIP_ASM
/**
 * Sets or clears a locale interface's text-num-char flag (mAttrLocale.mTextNumChar: bit 3 of the attribute byte,
 * stored through the whole word at 0x0 as bit 27).
 *
 * cUILocaleInterface_setDisplayMode calls it with (mode == 2).
 *
 * @param enabled  nonzero to set the flag
 */
void cUILocaleInterface::setTextNumCharFlag(bool enabled)
{
    mAttrLocale.mTextNumChar = (enabled != 0);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface__cUICustomInterface);
#ifdef SKIP_ASM
/**
 * Destroys a base UI custom interface, freeing it when asked.
 *
 * Stores the base vtable cUICustomInterface_vtbl at +0x4 and calls operator_delete when bit 0 of @p flags is set;
 * cFECustom__cFECustom puts back the same table.
 *
 * @param flags  g++ destructor flags; bit 0 frees the object
 */
extern "C" void cUICustomInterface__cUICustomInterface(cUICustomInterface* self, int flags)
{
    self->cUICustomInterface::~cUICustomInterface();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_onUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the base UI custom interface has no per-frame work (entry 2 of cUICustomInterface_vtbl).
 */
void cUICustomInterface::onUpdate()
{
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_onScreenEvent__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the base UI custom interface handles no screen event (entry 3 of cUICustomInterface_vtbl).
 *
 * @return 0 (not handled)
 */
bool cUICustomInterface::onScreenEvent(cUIScreen*, unsigned int)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_getNextState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the base UI custom interface has no next state (entry 4 of cUICustomInterface_vtbl).
 *
 * @return 0 (no state)
 */
cUIState* cUICustomInterface::getNextState(cUIState*, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_getPrevState__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0: the base UI custom interface has no previous state (entry 5 of cUICustomInterface_vtbl).
 *
 * @return 0 (no state)
 */
cUIState* cUICustomInterface::getPrevState(cUIState*, int)
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput__cUIInput);
#ifdef SKIP_ASM
/**
 * Destroys a UI input object: restores cUIInput's vtable, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cUIInput__cUIInput(cUIInput* self, int flags)
{
    self->cUIInput::~cUIInput();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getState__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's getState: always 0 (On Tour getState(char state); retail's stub reads no state).
 *
 * @return always 0 (not active)
 */
bool cUIInput::getState(char) const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isStart__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's start test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isStart() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isSelect__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's select test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isSelect() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isNext__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's next test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isNext() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isPrevious__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's previous test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isPrevious() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isOption__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's option test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isOption() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isMisc__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's misc test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isMisc() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isNextHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's next-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isNextHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isPreviousHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's previous-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isPreviousHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isOptionHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's option-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isOptionHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isMiscHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's misc-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isMiscHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isNextReleased__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's next-released test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isNextReleased() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isPreviousReleased__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's previous-released test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isPreviousReleased() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isOptionReleased__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's option-released test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isOptionReleased() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isMiscReleased__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's misc-released test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isMiscReleased() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isUp__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's up test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isUp() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isDown__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's down test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isDown() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLeft__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's left test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLeft() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRight__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's right test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRight() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isUpHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's up-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isUpHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isDownHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's down-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isDownHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLeftHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's left-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLeftHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRightHeld__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's right-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRightHeld() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRShift1__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's R1 test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRShift1() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRShift2__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's R2 test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRShift2() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLShift1__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's L1 test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLShift1() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLShift2__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's L2 test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLShift2() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRShift1Held__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's R1-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRShift1Held() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isRShift2Held__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's R2-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isRShift2Held() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLShift1Held__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's L1-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLShift1Held() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isLShift2Held__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's L2-held test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isLShift2Held() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isCamZoom__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-zoom test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isCamZoom() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isCamPan__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-pan test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isCamPan() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isCamRotate__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-rotate test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isCamRotate() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getCamZoom__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-zoom amount: always 0.0; device classes override it.
 *
 * @return always 0.0
 */
float cUIInput::getCamZoom() const
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getCamPan__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-pan amount: always 0.0; device classes override it.
 *
 * @return always 0.0
 */
float cUIInput::getCamPan() const
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getCamRotate__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's camera-rotate amount: always 0.0; device classes override it.
 *
 * @return always 0.0
 */
float cUIInput::getCamRotate() const
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_keyPressed__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's key-pressed test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::keyPressed() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getKeyReady__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's key-ready test (a typed key waiting): always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::getKeyReady() const
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getVKey__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's virtual key code: always 0; device classes override it.
 *
 * @return always 0
 */
int cUIInput::getVKey() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_getAsciiKey__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's typed ASCII key: always 0; device classes override it.
 *
 * @return always 0
 */
int cUIInput::getAsciiKey() const
{
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_setPadNum__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the controller pad number of a UI input object.
 *
 * @param val  pad number (On Tour: unsigned char num)
 */
void cUIInput::setPadNum(unsigned char val)
{
    mPadNum = val;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_isActive__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's active test: always 0; device classes override it.
 *
 * @return always 0
 */
bool cUIInput::isActive()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", cUIInput_update__FPv);
#ifdef SKIP_ASM
/**
 * Base UI input's per-frame update: an empty stub; device classes override it.
 */
void cUIInput::update()
{
}
#endif


//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001E12B0__FPv);
#ifdef SKIP_ASM
/**
 * Runs all_in_one_main's static constructors: calls func_001DBC98(1, 0xFFFF).
 *
 * Entry +0x20 of the global constructor table __CTOR_LIST__ that __do_global_ctors (__do_global_ctors) walks; func_001E12D0 is
 * its destructor twin. The declared parameter is not used.
 */
void func_001E12B0(void* self)
{
    func_001DBC98(1, 0xffff);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001E12D0__FPv);
#ifdef SKIP_ASM
/**
 * Runs all_in_one_main's static destructors: calls func_001DBC98(0, 0xFFFF).
 *
 * Entry +0x8 of the global destructor table D_0043CEE4; func_001E12B0 is its constructor twin. The declared parameter
 * is not used.
 */
void func_001E12D0(void* self)
{
    func_001DBC98(0, 0xffff);
}
#endif
