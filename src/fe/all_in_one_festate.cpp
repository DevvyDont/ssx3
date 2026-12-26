#ifdef SKIP_ASM
// The inline functions whose copies the HEADER_INCLUDE_ASM lines ask for.
#pragma implementation "appman.h"
#pragma implementation "debugfe.h"
#pragma implementation "debuglobbymenus.h"
#pragma implementation "feblankpopup.h"
#pragma implementation "fecustom.h"
#pragma implementation "feinput.h"
#pragma implementation "fememcard.h"
#pragma implementation "fepopupconfirm.h"
#pragma implementation "fepopupoptionreset.h"
#pragma implementation "fepopupscreenpos.h"
#pragma implementation "fepopupselectmultiplayermode.h"
#pragma implementation "fepopupvideocalibration.h"
#pragma implementation "fereal.h"
#pragma implementation "fesound.h"
#pragma implementation "festate.h"
#pragma implementation "festateaudiooptions.h"
#pragma implementation "festateauthdnas.h"
#pragma implementation "festatebigradio.h"
#pragma implementation "festatebonusmaterial.h"
#pragma implementation "festatecharequip.h"
#pragma implementation "festatecharselect.h"
#pragma implementation "festatecharsetup.h"
#pragma implementation "festatechatroom.h"
#pragma implementation "festatecreateduplicate.h"
#pragma implementation "festatecredits.h"
#pragma implementation "festatelegal.h"
#pragma implementation "festateload.h"
#pragma implementation "festatelogin.h"
#pragma implementation "festatemainmenu.h"
#pragma implementation "festatememcard.h"
#pragma implementation "festatemountainroom.h"
#pragma implementation "festatempcircuit.h"
#pragma implementation "festatenet.h"
#pragma implementation "festatenetaccount.h"
#pragma implementation "festatenetchallenge.h"
#pragma implementation "festatenetconfig.h"
#pragma implementation "festatenetcreate.h"
#pragma implementation "festatenetcreateroompopup.h"
#pragma implementation "festatenethelppopup.h"
#pragma implementation "festatenetlobby.h"
#pragma implementation "festatenetmessenger.h"
#pragma implementation "festatenetnews.h"
#pragma implementation "festatenetquickmessages.h"
#pragma implementation "festatenetquickplaypopup.h"
#pragma implementation "festatenetssxworld.h"
#pragma implementation "festateonlineagreement.h"
#pragma implementation "festateonlinecharacterselect.h"
#pragma implementation "festateonlinemainmenu.h"
#pragma implementation "festateoptions.h"
#pragma implementation "festateoptionsgame.h"
#pragma implementation "festateoptionshud.h"
#pragma implementation "festateoptionssound.h"
#pragma implementation "festatepeakroom.h"
#pragma implementation "festatepreviewreward.h"
#pragma implementation "festateprofile.h"
#pragma implementation "festatereadmessagepopup.h"
#pragma implementation "festaterelogin.h"
#pragma implementation "festaterewards.h"
#pragma implementation "festaterewardsroom.h"
#pragma implementation "festateriderbio.h"
#pragma implementation "festateriderdetail.h"
#pragma implementation "festateruleselect.h"
#pragma implementation "festateselectmp.h"
#pragma implementation "festatestats.h"
#pragma implementation "festatetitle.h"
#pragma implementation "festatetransition.h"
#pragma implementation "festatetrophyroom.h"
#pragma implementation "festateubertrick.h"
#pragma implementation "festatevideoplayer.h"
#pragma implementation "keyboardpopup.h"
#pragma implementation "locale.h"
#pragma implementation "popupinfo.h"
#pragma implementation "privatemessage.h"
#pragma implementation "screenkeyboard.h"
#pragma implementation "screenpopup.h"
#pragma implementation "uiengine.h"
#pragma implementation "uiinput.h"
#pragma implementation "uistatebuypopup.h"
#endif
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
extern "C" void purge__12cFEFlowState(void*);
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
 * calls cFEFlowState::purge on gFlowState. The first colour values are the same as the ones func_003AD290 writes in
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
            gFlowState.mNumStates = 0;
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
            gtStaticColor.A = 0.4f;
            gtStaticColor.R = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtStaticColor.G = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtStaticColor.B = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNotStatic.A = 1.0f;
            gtNotStatic.R = 1.0f;
            gtNotStatic.G = 1.0f;
            gtNotStatic.B = 1.0f;
            gtEnabled[0] = 1.0f;
            gtEnabled[1] = 1.0f;
            gtEnabled[2] = 0.5f;
            gtEnabled[3] = 0.25f;
            gtSelectedKey.A = 1.0f;
            gtSelectedKey.R = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtSelectedKey.G = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtSelectedKey.B = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey.A = 0.3f;
            gtNonSelectedKey.R = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey.G = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
            gtNonSelectedKey.B = cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B;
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
            gFlowState.purge();
        }
    }
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_10cAppModule);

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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_12cDebugScreen);

//100%
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getFont__8cDebugFE);

//100%
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getBoxTID__8cDebugFE);

//100%
HEADER_INCLUDE_ASM("fe/all_in_one_festate", startlobby__8cDebugFE);

//100%
INCLUDE_ASM("fe/all_in_one_festate", textf__5cFontffPCce);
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
INCLUDE_ASM("fe/all_in_one_festate", textf1__5cFontffffPCce);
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
INCLUDE_ASM("fe/all_in_one_festate", centertextf__5cFontffPCce);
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
INCLUDE_ASM("fe/all_in_one_festate", righttextf__5cFontffPCce);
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_9cFECamera);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cPrivateMessage);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getCamera);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getCamera1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getHuman__3cFEi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getHuman1__3cFEi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getRiderManager);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getRiderManager1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getBoltFileManager);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFE_getBoltFileManager1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getUI__3cFE);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cUILocaleInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setDisplayMode__18cUILocaleInterfacec);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setLanguage__18cUILocaleInterfacec);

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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", getStringByHash__18cUILocaleInterfaceUi);

//100%
INCLUDE_ASM("fe/all_in_one_festate", cFECustom1__9cFECustom);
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_9cFECustom);

/**
 * Does nothing: cFECustom's per-frame update (slot 0x14 of cFECustom_vtbl).
 */
void cFECustom::onUpdate() {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", setProfileLaunchScreen__9cFECustomUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setStartState__7cRealFEi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getStartState__7cRealFE);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", playAttractMovie__7cRealFE);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cRealFE_getConnMan);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cRealFE_getGameConnMan);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setKey__8cUIInputi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16cDebugMenuScreen);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_12ContinueMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16AccountLoginMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18AccountDetailsMenu);

//100%
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_11AccountMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17DeletePersonaMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17CreatePersonaMenu);

//100%
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_11PersonaMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_9LobbyMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8RoomMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8ChatMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_21ChallengeResponseMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_9AbortMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEInput_cFEInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8cFEInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEInput_getKeyReady);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getVKey__C8cFEInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getAsciiKey__C8cFEInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getInput__8cFEInput);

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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cScreenKeyboard);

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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_getInputText);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCurrentKey__15cScreenKeyboard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setIncludeNumbers__15cScreenKeyboardb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setIncludeShift__15cScreenKeyboardb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setIncludeSpace__15cScreenKeyboardb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cursorRight__15cScreenKeyboard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cursorLeft__15cScreenKeyboard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEState_cFEState2);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8cFEState);

//100%
INCLUDE_ASM("fe/all_in_one_festate", setControllerFilter__8cFEStateSc);
#ifdef SKIP_ASM
extern "C" int getPlayerCtrlMask__C9cFECustomc(int, char);

/**
 * Narrows a front-end state's controller filter to the controllers no user claims.
 *
 * Starts from 0xFF and, for each user 0 .. @p n - 1, clears the bits of that user's controller mask, read with
 * cFECustom::getPlayerCtrlMask from the front-end handler (the first word of the UI engine at +0x10); stores the result in mCtrlBits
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
            mask &= ~getPlayerCtrlMask__C9cFECustomc(realFe, i);
            i++;
        } while (i < n);
    }
    mCtrlBits = mask;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", setControllerMask__8cFEStateScSc);
#ifdef SKIP_ASM
extern "C" void setPlayerCtrlMask__9cFECustomcUc(int, char, unsigned char);

/**
 * Gives one user one controller: sets the user's controller mask to the single bit for @p controllerNum.
 *
 * Calls cFECustom::setPlayerCtrlMask on the front-end handler (the first word of the UI engine at +0x10) with @p userNum and 1
 * << @p controllerNum.
 *
 * @param userNum  the user
 * @param controllerNum  the controller port
 */
void cFEState::setControllerMask(signed char userNum, signed char controllerNum)
{
    setPlayerCtrlMask__9cFECustomcUc(*((int*)mpEngine), userNum, (1 << controllerNum) & 0xFF);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDone__23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCheatCharID__23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateCharSetup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRiderDetail);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateUberTrick);

/**
 * Does nothing: the uber-trick state's onMenuGainFocus (slot 0x6C of its vtable cFEStateUberTrick_vtbl).
 */
void cFEStateUberTrick::onMenuGainFocus(cUIGroup*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupType__10cPopupInfo10ePopupType);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getPopupType__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setMiscData__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getMiscData__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPassUpdate__10cPopupInfob);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getPassUpdate__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setOffset__10cPopupInfoG8t3Vector);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getOffset);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setDefaultOption__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getDefaultOption__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setReceivePrevCommand__10cPopupInfob);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReceivePrevCommand__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setLayerOffset__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getLayerOffset__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setBackgroundType__10cPopupInfo16ePopupBackground);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getBackgroundType__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setMaxCharacters__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getMaxCharacters__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setMinBackgroundSize__10cPopupInfof);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getMinBackgroundSize__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setUseCenterAlignedOptions__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getUseCenterAlignedOptions__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setUseCenterAlignedText__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getUseCenterAlignedText__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupMessage__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupMessage1__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupMessage2__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupMessage3__10cPopupInfoPC13tPopupElement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupMessage);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupTitle__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupTitle1__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupTitle2__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupTitle3__10cPopupInfoPC13tPopupElement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupTitle);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxTitle__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxTitle1__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxTitle2__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxTitle3__10cPopupInfoPC13tPopupElement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupEntryBoxTitle);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxInitial__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxInitial1__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxInitial2__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupEntryBoxInitial3__10cPopupInfoPC13tPopupElement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupEntryBoxInitial);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupPostPending__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupPostPending1__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupPostPending2__10cPopupInfoUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopupPostPending3__10cPopupInfoPC13tPopupElement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cPopupInfo_getPopupPostPending);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setDeferEventsFlag__10cPopupInfoi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getDeferEventsFlag__10cPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __12cScreenPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cScreenPopup_getPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPassUpdate__12cScreenPopupb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getPassUpdate__12cScreenPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getEntryBoxText__12cScreenPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isShowing__12cScreenPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cUIStateBuyPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16cUIStateBuyPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cUIStateBuyPopup_getPopupInfo);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isAccept__16cUIStateBuyPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", initBuySongByCredit__16cUIStateBuyPopupPCci);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", initBuySong__16cUIStateBuyPopupPCcii);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", initBuyReward__16cUIStateBuyPopupiPCcii);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isSavePressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLoadPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDeletePressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isCancelPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOWPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDeviceSelected__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isNextMCPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPrevMCPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isFormatPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", callbackIsRetryPressed__10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInstance__10cFEMemCard);

/**
 * Does nothing: the memory-card screen base's onCreateScreen (slot +0x24 of its vtable cFEMemCard_vtbl).
 */
void cFEMemCard::onCreateScreen() {
}

/**
 * Does nothing: the memory-card screens' onMenuGainFocus (slot +0x6C).
 *
 * It sits in cFEMemCard_vtbl (the cFEMemCard::cFEMemCard vtable) and is inherited unchanged by cFEStateMemCard,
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
 * cOVState_AUTOSAVE::displayStatus.
 */
void cFEMemCard::displayStatus()
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x10C of cFEMemCard_vtbl, which cFEStateProfileLoad overrides with
 * cFEStateProfileLoad::updateDone and cFEStateOptionsDeviceSelect with cFEStateOptionsDeviceSelect::updateDone.
 */
void cFEMemCard::updateDone()
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x12C of cFEMemCard_vtbl.
 *
 * cFEStateProfileLoad (cFEStateProfileLoad::hideActionButtons), cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect::hideActionButtons), cOVState_PROFILE and
 * cFEStateMemCard override it with functions taking one flag.
 */
void cFEMemCard::hideActionButtons(bool)
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x134 of cFEMemCard_vtbl (kept by cFEStateMemCard and
 * cOVState_AUTOSAVE).
 *
 * cFEStateProfileLoad (cFEStateProfileLoad::hideDeleteButton) and cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect::hideDeleteButton) override it with functions taking
 * one flag.
 */
void cFEMemCard::hideDeleteButton(bool)
{
}

/**
 * Does nothing: the memory-card screen base's slot +0x13C of cFEMemCard_vtbl (kept by cFEStateMemCard and
 * cOVState_AUTOSAVE).
 *
 * cFEStateProfileLoad (cFEStateProfileLoad::hideMainButton) and cFEStateOptionsDeviceSelect (cFEStateOptionsDeviceSelect::hideMainButton) override it with functions taking
 * a load flag and a save flag.
 */
void cFEMemCard::hideMainButton(bool, bool)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __10cFEMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEPopupConfirm);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEPopupConfirm);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setUsePreFE__15cFEPopupConfirmb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEStateOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateOptionsGame);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateOptionsGame);

/**
 * Does nothing: the game options state's onLoseFocus (slot +0x5C of cFEStateOptionsGame_vtbl).
 */
void cFEStateOptionsGame::onLoseFocus(cUIState*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateOptionsSound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateOptionsSound);

/**
 * Does nothing: the sound options state's onLoseFocus (slot +0x5C of cFEStateOptionsSound_vtbl).
 */
void cFEStateOptionsSound::onLoseFocus(cUIState*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateOptionsHUD);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateOptionsHUD);

/**
 * Does nothing: the HUD options state's onLoseFocus (slot +0x5C of cFEStateOptionsHUD_vtbl).
 */
void cFEStateOptionsHUD::onLoseFocus(cUIState*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __25cFEStateOptionsController);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateOptionsController);

/**
 * Does nothing: the controller options state's onLoseFocus (slot +0x5C of cFEStateOptionsController_vtbl).
 */
void cFEStateOptionsController::onLoseFocus(cUIState*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __23cFEStateOptionsSaveLoad);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateOptionsSaveLoad);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_27cFEStateOptionsDeviceSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __27cFEStateOptionsDeviceSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEStateProfileSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateProfileSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateProfileLoad);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateProfileLoad);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setQuitPath__19cFEStateProfileLoadi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getInputText);

//100%
INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_getInputTextLength);
#ifdef SKIP_ASM
// (Not in the header: it would need libc.h, which the PC's own files cannot take.)
int cKeyboardPopup::getInputTextLength()
{
    return strlen(mszEditString);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCurrentKey__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setCurrentKey__14cKeyboardPopup19eScreenFullKeyboard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setKeyboardType__14cKeyboardPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getKeyboardType__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getPopOnEnd__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPopOnEnd__14cKeyboardPopupb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPassword__14cKeyboardPopupb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setClearOnFirstCharacter__14cKeyboardPopupb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setDisableSpaceForFirst__14cKeyboardPopupb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeSpace);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeTab);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeUp);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeDown);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeBackslash);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cKeyboardPopup_setIncludeQuestionMark);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getMinCharacters__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getMaxCharacters__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setReferEventsToParent__14cKeyboardPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReferEventsToParent__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setCallParentsUpdate__14cKeyboardPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isAcceptText__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cursorRight__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cursorLeft__14cKeyboardPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEStateCredits);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateEventSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateEventSelect);

/**
 * Does nothing: the event select state's onMenuGainFocus (slot +0x6C of cFEStateEventSelect_vtbl).
 */
void cFEStateEventSelect::onMenuGainFocus(cUIGroup*) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateBackground);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateBackgroundP9cUIEngine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateBackground);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateTransition);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateTransitionP9cUIEngine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateTransition);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __13cFEStateTitle);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateTitle);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cFEStateMainMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStateMainMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEStateBonusMaterial);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateBonusMaterial);

//100%
INCLUDE_ASM("fe/all_in_one_festate", __11cFEStateNet);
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateNet_onInputBegin);

/**
 * Does nothing: slot +0xCC, the first of cFEStateNet's own virtuals, in the cFEStateNet vtable cFEStateNet_vtbl and most of
 * the online states' vtables.
 */
extern "C" void func_001DE868(void) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", func_001DE870);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getFEPath__11cFEStateNet);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", fePathIsOnline__11cFEStateNet);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setLeavingOnline__11cFEStateNet);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setUserPopupOpen__11cFEStateNeti);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isProcessingEvents__C11cFEStateNet);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __13cFEBlankPopup);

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
 * cFEStateNet::publishPresence.
 */
extern "C" void func_001DE910(void) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEBlankPopup);

/**
 * Does nothing: the memory-card state's onWidgetEvent (slot +0x9C of cFEStateMemCard_vtbl).
 */
void cFEStateMemCard::onWidgetEvent(cUIThing*, unsigned int) {
}

/**
 * Does nothing: slot +0x12C of cFEStateMemCard_vtbl, the slot cFEMemCard::hideActionButtons fills in the memory-card base vtable
 * cFEMemCard_vtbl.
 */
void cFEStateMemCard::hideActionButtons(bool) {
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEStateMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __13cFEStateLegal);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateLegal);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__13cFEStateLegalb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEPopupOptionReset);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__19cFEPopupOptionReset);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetMenu__19cFEPopupOptionResetP7cUIMenuUiUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetEvent__19cFEPopupOptionResetP8cUIThingUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_getData);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_24cFEPopupVideoCalibration);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__24cFEPopupVideoCalibrationb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__24cFEPopupVideoCalibration);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__24cFEPopupVideoCalibration);
#ifdef SKIP_ASM
struct cUIText;
void cUIText_setUnicodeStringByID(cUIText* text, int id) __asm__("setUnicodeStringByID__7cUITextUi");

/**
 * Opens the THX video-calibration popup ("156thx") on its brightness page.
 *
 * Shows the "brightps2" image and sets Text0000 to kT_THXBrightness.
 */
void cFEPopupVideoCalibration::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("156thx"), 0);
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
INCLUDE_ASM("fe/all_in_one_festate", onInputBegin__24cFEPopupVideoCalibrationP8cUIInput);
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEPopupScreenPos);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__17cFEPopupScreenPos);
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
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("24screen_position"), 0);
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_getData);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onUpdate__17cFEPopupScreenPos);
#ifdef SKIP_ASM
struct cUIScreen;
// PORT: the unit declares cUIScreen::getFrameByLabel as returning int; the frame id is an unsigned short.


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

// cUIState::setPendingDelete as an inline (retail's own out-of-line copy is cUIState::setPendingDelete).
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

HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__17cFEPopupScreenPos);


HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cFEStateRiderBio);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStateRiderBio);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateRuleSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateRuleSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cBraggingRightsMenu);

//100%
INCLUDE_ASM("fe/all_in_one_festate", __22cFEStateBraggingRights);
#ifdef SKIP_ASM
inline void* operator new[](unsigned int, void* p) { return p; }

/**
 * Constructs a bragging-rights state with no engine (the default-constructor copy).
 *
 * The cFEStateNet part gets no engine and no owner; then the two rule-select columns mMenuCtrl are built. The full
 * constructor cFEStateBraggingRights::cFEStateBraggingRights also sets mHashName and clears mpGameEventMapping.
 */
cFEStateBraggingRights::cFEStateBraggingRights() : cFEStateNet(0, 0)
{
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateBraggingRights);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onMenuGainFocus__22cFEStateBraggingRightsP8cUIGroup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cFEStateChatRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onMenuGainFocus__16cFEStateChatRoomP8cUIGroup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __22cFEStateOnlineMainMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateOnlineMainMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__23cFEStateOnlineAgreement);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __25cFEStateNetQuickPlayPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateNetQuickPlayPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__25cFEStateNetQuickPlayPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateNetSSXWorld);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateNetSSXWorld);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __24cFEStateNetQuickMessages);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_24cFEStateNetQuickMessages);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isChanged__24cFEStateNetQuickMessages);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __17cFEStateLobbyMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateLobbyMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __26cFEStateNetCreateRoomPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_26cFEStateNetCreateRoomPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__26cFEStateNetCreateRoomPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRoomName__26cFEStateNetCreateRoomPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getChannelName__26cFEStateNetCreateRoomPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getPassword__26cFEStateNetCreateRoomPopup);
//100%
INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateNetHelpPopup);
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
 * of a 7-element array at +0x20 (only the loop is left). The full constructor is cFEStateNetHelpPopup::cFEStateNetHelpPopup.
 */
cFEStateNetHelpPopup::cFEStateNetHelpPopup() : cUIState(0)
{
    new ((char*)&mpParentState) sSlot_F900[7];
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateNetHelpPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__20cFEStateNetHelpPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setScreenName__20cFEStateNetHelpPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setBottomText__20cFEStateNetHelpPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setReferEventsToParent__20cFEStateNetHelpPopupi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReferEventsToParent__20cFEStateNetHelpPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInStore__17cFEStateCharEquip);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isIconsLoaded__C17cFEStateCharEquip);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setCanSwitchEquipMode__17cFEStateCharEquipi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", canSwitchEquipMode__17cFEStateCharEquip);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getStoreNum__C25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInStore__C25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getIconsFileName__25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isIconsLoaded__25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getIconID__25cFEStateRewardGalleryBasei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getTextureElement__25cFEStateRewardGalleryBasei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRewardsLoaded__25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", allocRewards__25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", purgeRewards__25cFEStateRewardGalleryBase);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__25cFEStateRewardGalleryBasei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__25cFEStateRewardGalleryBasePCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__25cFEStateRewardGalleryBasePCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__25cFEStateRewardGalleryBasePCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryPosters1__28cFEStateRewardGalleryPosters);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_28cFEStateRewardGalleryPosters);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__28cFEStateRewardGalleryPostersi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__28cFEStateRewardGalleryPostersPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__28cFEStateRewardGalleryPostersPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__28cFEStateRewardGalleryPostersPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryTradingCards1__33cFEStateRewardGalleryTradingCards);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_33cFEStateRewardGalleryTradingCards);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__33cFEStateRewardGalleryTradingCardsi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__33cFEStateRewardGalleryTradingCardsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__33cFEStateRewardGalleryTradingCardsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__33cFEStateRewardGalleryTradingCardsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryConceptArts1__32cFEStateRewardGalleryConceptArts);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_32cFEStateRewardGalleryConceptArts);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__32cFEStateRewardGalleryConceptArtsi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__32cFEStateRewardGalleryConceptArtsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__32cFEStateRewardGalleryConceptArtsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__32cFEStateRewardGalleryConceptArtsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryVideos1__27cFEStateRewardGalleryVideos);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_27cFEStateRewardGalleryVideos);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__27cFEStateRewardGalleryVideosi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__27cFEStateRewardGalleryVideosPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__27cFEStateRewardGalleryVideosPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__27cFEStateRewardGalleryVideosPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryToys1__25cFEStateRewardGalleryToys);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateRewardGalleryToys);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__25cFEStateRewardGalleryToysi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__25cFEStateRewardGalleryToysPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__25cFEStateRewardGalleryToysPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__25cFEStateRewardGalleryToysPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEStateRewardGalleryCheatChars1__31cFEStateRewardGalleryCheatChars);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_31cFEStateRewardGalleryCheatChars);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getReward__31cFEStateRewardGalleryCheatCharsi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardCost__31cFEStateRewardGalleryCheatCharsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardStoreNum__31cFEStateRewardGalleryCheatCharsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getRewardName__31cFEStateRewardGalleryCheatCharsPCv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEStatePreviewReward);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRewardHorizontal__21cFEStatePreviewReward);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRewardVertical__21cFEStatePreviewReward);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRewardSquare__21cFEStatePreviewReward);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__19cFEStateVideoPlayerb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__19cFEStateVideoPlayer);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setInterruptible__19cFEStateVideoPlayerb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setFullScreen__19cFEStateVideoPlayerb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setSound__19cFEStateVideoPlayerb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setOptions__19cFEStateVideoPlayerP17tMoviePlayOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateMountainRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPeakPassLoaded__20cFEStateMountainRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", hidePass__20cFEStateMountainRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPassVisible__20cFEStateMountainRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPassFrontVisible__20cFEStateMountainRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cFEStatePeakRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_16cFEStatePeakRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateTrophyRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateTrophyRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateRewardsRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRewardsRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInStore__19cFEStateRewardsRoom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEPopupSelectMultiplayerMode);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__29cFEPopupSelectMultiplayerMode);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetCreate__29cFEPopupSelectMultiplayerModeP8cUIThing);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetEvent__29cFEPopupSelectMultiplayerModeP8cUIThingUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetMenu__29cFEPopupSelectMultiplayerModeP7cUIMenuUiUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEPopupSelectMultiplayerMode_getData__FPv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__29cFEPopupSelectMultiplayerModeb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__29cFEPopupSelectMultiplayerMode);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateAudioOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateAudioOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInStore__20cFEStateAudioOptions);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isInStore__19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", countBits__19cFEStateRequestLineUl);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", selectSong__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", unselectSong__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isEmptyPlaylist__19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlySongInPlaylist__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isSongSelected__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getNumSongsInPlaylist__19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isSongOwned__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", ownSong__19cFEStateRequestLinei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getNumOwnedSongs__19cFEStateRequestLine);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8cFESound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundInitialize__8cFESound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundShutdown__8cFESound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8cOVSound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundInitialize__8cOVSound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundShutdown__8cOVSound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __29cFEStateSelectMultiplayerMode);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEStateSelectMultiplayerMode);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __17cFEStateMPCircuit);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateMPCircuit);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEUseExistingAccount);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__21cFEUseExistingAccount);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEStateSelectPersona);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_21cFEStateSelectPersona);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__21cFEStateSelectPersona);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", publishPresence__21cFEStateSelectPersona);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __22cFEStateChallengePopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_22cFEStateChallengePopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__22cFEStateChallengePopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __30cFEStateChallengeReceivedPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_30cFEStateChallengeReceivedPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__30cFEStateChallengeReceivedPopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __29cFEStateOnlineCharacterSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_29cFEStateOnlineCharacterSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __17cFEStateNetConfig);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", publishPresence__17cFEStateNetConfig);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__17cFEStateNetConfig);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __16cFEStateAuthDNAS);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__16cFEStateAuthDNASb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__16cFEStateAuthDNAS);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", publishPresence__16cFEStateAuthDNAS);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__16cFEStateAuthDNAS);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __21cFEStateAuthDNASError);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__21cFEStateAuthDNASError);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", publishPresence__21cFEStateAuthDNASError);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__21cFEStateAuthDNASError);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__21cFEStateNetAccountMemb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__21cFEStateNetAccountMem);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateCreateStep1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateCreateStep1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__19cFEStateCreateStep1);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __19cFEStateCreateStep2);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateCreateStep2);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__19cFEStateCreateStep2);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __23cFEStateCreateDuplicate);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateCreateDuplicate);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__23cFEStateCreateDuplicate);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __13cFEStateLogin);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", publishPresence__13cFEStateLogin);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOnlineState__13cFEStateLogin);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateStats);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onMenuGainFocus__13cFEStateStatsP8cUIGroup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateNetNews);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__15cFEStateNetNews);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEStateRelogin);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cFEStateRelogin);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__15cFEStateRelogin);

//100%
INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateNetMessenger);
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
 * Constructs the messenger state without an engine or owner: cFEStateNet::cFEStateNet(0, 0), then installs its
 * vtable cFEStateNetMessenger_vtbl, sets mszFoundName, mszSearchName and mszShownName to cBXString_EmptyString and
 * clears the three words at +0x6E8 (a vector's begin, end and capacity).
 */
cFEStateNetMessenger::cFEStateNetMessenger() : cFEStateNet(0, 0)
{
    InitVec_E0F60(this);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__20cFEStateNetMessenger);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__20cFEStateNetMessengerb);

//100%
INCLUDE_ASM("fe/all_in_one_festate", __24cFEStateReadMessagePopup);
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
 * Runs cFEStateNet::cFEStateNet(0, 0), stores cFEStateReadMessagePopup_vtbl, points mszSender at the empty
 * cBXString rep and zeroes the message vector mMessages (mpStart, mpFinish, mpEndOfStorage).
 */
cFEStateReadMessagePopup::cFEStateReadMessagePopup() : cFEStateNet(0, 0)
{
    InitVec_E0FF0(this);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__24cFEStateReadMessagePopup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cUISoundInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", playSound__17cUISoundInterfacei);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundInitialize__17cUISoundInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", soundShutdown__17cUISoundInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setTextNumCharFlag__18cUILocaleInterfaceb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cUICustomInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onUpdate__18cUICustomInterface);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onScreenEvent__18cUICustomInterfaceP9cUIScreenUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_getNextState__FPv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cUICustomInterface_getPrevState__FPv);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getState__C8cUIInputc);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isStart__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isSelect__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isNext__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPrevious__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOption__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isMisc__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isNextHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPreviousHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOptionHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isMiscHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isNextReleased__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isPreviousReleased__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isOptionReleased__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isMiscReleased__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isUp__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDown__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLeft__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRight__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isUpHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDownHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLeftHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRightHeld__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRShift1__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRShift2__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLShift1__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLShift2__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRShift1Held__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isRShift2Held__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLShift1Held__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isLShift2Held__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isCamZoom__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isCamPan__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isCamRotate__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCamZoom__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCamPan__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCamRotate__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", keyPressed__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getKeyReady__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getVKey__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getAsciiKey__C8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", setPadNum__8cUIInputUc);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isActive__8cUIInput);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", update__8cUIInput);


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
