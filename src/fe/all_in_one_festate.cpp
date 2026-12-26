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
#include "libc.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetmessenger.h"
#include "vtable.h"
#include "render/font.h"
#include "online/privatemessage.h"
#include "fe/festatelegal.h"
#include "fe/fepopupoptionreset.h"
#include "fe/fereal.h"
#include "fe/fepopupconfirm.h"
#include "fe/debugfe.h"
#include "fe/screenkeyboard.h"
#include "fe/festatememcard.h"
#include "fe/festateriderdetail.h"
#include "fe/fecustom.h"
#include "fe/festatecharsetup.h"
#include "fe/festateoptions.h"
#include "fe/festateload.h"
#include "fe/festateprofile.h"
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
#include "fe/keyboardpopup.h"
#include "fe/uistatebuypopup.h"
#include "bx/memnew.h"
#include "fe/festatenetchallenge.h"
#include "main/all_in_one_main.h"
#include "fe/festateonlineagreement.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/festatestats.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatetrophyroom.h"
#include "fe/festatenethelppopup.h"
#include "fe/festatevideoplayer.h"
#include "fe/festatebigradio.h"
#include "fe/festatecharequip.h"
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
#include "fe/festatechatroom.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "be/be.h"
#include "be/beintoption.h"
#include "fe/all_in_one_festate.h"
#include "fe/fepopup.h"

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001DBC98);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The front end's static constructors, as g++ writes them for one unit: the colours and sizes of its screens, and the
// destructor of the online states' flow.
// 0.0f, as the light above got it: the constant itself is stored another way.
#define kZero cfm_sav_Render_Halo_SUN_LENS0_kLens0Colour_festates.B
void func_001DBC98(int bConstruct, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY) {
        if (bConstruct) {
            CFM_SAV_CONSTRUCT(festates);
            kNullNameField_festates_word1 = 0;
            kNullNameField_festates = 0;
            WPR_CONSTRUCT(festates);
            int noRegion = -1;  // (the constant itself is stored another way)
            new (&D_004A4E78) tWorldPainterRegionType(noRegion, noRegion);
            new (&gSmallSize) t3Vector(100.0f, 128.0f, 0.0f);
            new (&gBigSize) t3Vector(130.0f, 166.0f, 0.0f);
            new (&gStaticColour) tARGB(0.5f, kZero, kZero, kZero);
            new (&gDisableColour) tARGB(1.0f, 0.6f, 0.6f, 0.6f);
            new (&kInvalidColour) tARGB(1.0f, 0.90196085f, 0.11764707f, 0.11764707f);
            new (&kOriginalColour) tARGB(1.0f, 0.86274517f, 87.0f / 255.0f, kZero);
            new (&kColourEnabled) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004C6718) tARGB(1.0f, 0.8f, 0.2f, 0.2f);
            new (&D_004C6728) tARGB(1.0f, kZero, 1.0f, kZero);
            new (&D_004C6738) tARGB(1.0f, kZero, kZero, kZero);
            new (&D_004C6748) tARGB(1.0f, 1.0f, 1.0f, kZero);
            new (&D_004C6758) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004C6768) tARGB(1.0f, 0.5f, 1.0f, 1.0f);
            gFlowState.mNumStates = 0;
            D_004A4E84 = 0;
            cFEStateChallengePopup::raceSetup[0] = 0;
            cFEStateChallengePopup::raceSetup[1] = 0;
            new (&D_004C6778) tARGB(1.0f, kZero, 0.1f, 0.9f);
            new (&gPopupWhite) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&gPopupBlack) tARGB(1.0f, kZero, kZero, kZero);
            new (&gPopupBlue) tARGB(1.0f, 0.4f, 0.72f, 0.79f);
            new (&gtStaticColor) tARGB(0.4f, kZero, kZero, kZero);
            new (&gtNotStatic) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&gtEnabled) tARGB(1.0f, 1.0f, 0.5f, 0.25f);
            new (&gtSelectedKey) tARGB(1.0f, kZero, kZero, kZero);
            new (&gtNonSelectedKey) tARGB(0.3f, kZero, kZero, kZero);
            new (&gSolidColour) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&gFadedColour) tARGB(0.6f, 1.0f, 1.0f, 1.0f);
            new (&D_004C6828) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
            new (&D_004C6838) tARGB(1.0f, 1.0f, 1.0f, 1.0f);
        } else {
            gFlowState.purge();
        }
    }
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_10cAppModule);

void cAppModule::purge()
{
}

void cAppModule::gainFocus()
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_12cDebugScreen);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getFont__8cDebugFE);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getBoxTID__8cDebugFE);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", startlobby__8cDebugFE);

//100%
INCLUDE_ASM("fe/all_in_one_festate", textf__5cFontffPCce);
#ifdef SKIP_ASM
void cFont::textf(float x, float y, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vtextf(x, y, fmt, args);
    va_end(args);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", textf1__5cFontffffPCce);
#ifdef SKIP_ASM
// textf at a scale of its own.
void cFont::textf1(float x, float y, float scaleX, float scaleY, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    setScale(scaleX, scaleY);
    vtextf(x, y, fmt, args);
    Scale = BaseScale;
    va_end(args);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", centertextf__5cFontffPCce);
#ifdef SKIP_ASM
void cFont::centertextf(float x, float y, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vcentertextf(x, y, fmt, args);
    va_end(args);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", righttextf__5cFontffPCce);
#ifdef SKIP_ASM
void cFont::righttextf(float x, float y, const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vrighttextf(x, y, fmt, args);
    va_end(args);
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
tAttrLocale::tAttrLocale()
{
    mLocaleTest = 0;
    mObjPivot = 0;
    mTextBox = 0;
    mTextNumChar = 0;
    mTextRefresh = 0;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", getStringByHash__18cUILocaleInterfaceUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFECustom1__9cFECustom);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_9cFECustom);

void cFECustom::onUpdate()
{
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
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_11AccountMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17DeletePersonaMenu);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17CreatePersonaMenu);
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
// tAttrScreen's constructor, which its callers call by this name: focused, no buffer allocated.
extern "C" unsigned short* tAttrScreen_tAttrScreen(unsigned short* attr)
{
    *attr = (*attr | 1) & ~2;
    return attr;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_15cScreenKeyboard);

//100%
INCLUDE_ASM("fe/all_in_one_festate", cScreenKeyboard_cScreenKeyboard);
#ifdef SKIP_ASM
extern "C" void cList_cList(void*);
extern "C" int cUIThing_cUIThing(void*, int, int);

// Its cUIScreen part with no state; none of the keyboard's own members is set, unlike the constructor with a state.
#if RETAIL_VTABLES
// cUIScreen's constructor inlined, step by step: the real one stands out of line (ui/uiscreen).
extern "C" void* cScreenKeyboard_cScreenKeyboard(cScreenKeyboard* self)
{
    self->mpNext = (cListNode*)self;
    self->mpPrev = (cListNode*)self;
    self->mpBuffer = 0;
    self->mpScreenHeader = 0;
    VPTR_OF(cListNode, self) = (void**)cUIScreen_vtbl;
    tAttrScreen_tAttrScreen((unsigned short*)&self->mAttrScreen);
    cList_cList(&self->mThreads);
    self->mpKeyframeBlock = 0;
    self->mpObjectBlock = 0;
    self->mppObjectList = 0;
    cUIThing_cUIThing(&self->mRootGroup, 0, 0);
    VPTR_OF(cListNode, &self->mRootGroup) = (void**)cUIGroup_vtbl;
    cList_cList(&self->mRootGroup.mList);
    self->mpState = 0;
    VPTR_OF(cListNode, self) = (void**)cScreenKeyboard_vtbl;
    return self;
}
#else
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
// The state listens to the pads that none of the first @p numUsers users has.
void cFEState::setControllerFilter(signed char numUsers)
{
    int mask = 0xFF;
    cFECustom* custom = (cFECustom*)getEngine()->mpCustom;
    for (int user = 0; user < numUsers; user++) {
        mask &= ~custom->getPlayerCtrlMask(user);
    }
    mCtrlBits = mask;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", setControllerMask__8cFEStateScSc);
#ifdef SKIP_ASM
void cFEState::setControllerMask(signed char user, signed char padNum)
{
    ((cFECustom*)getEngine()->mpCustom)->setPlayerCtrlMask(user, 1 << padNum);
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", isDone__23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", getCheatCharID__23cFEStateCheatCharSelect);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateCharSetup);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEStateRiderDetail);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEStateUberTrick);

void cFEStateUberTrick::onMenuGainFocus(cUIGroup*)
{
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

void cFEMemCard::onCreateScreen()
{
}

void cFEMemCard::onMenuGainFocus(cUIGroup*)
{
}

void cFEMemCard::onWidgetEvent(cUIThing*, unsigned int)
{
}

void cFEMemCard::displayStatus()
{
}

void cFEMemCard::updateDone()
{
}

void cFEMemCard::hideActionButtons(bool)
{
}

void cFEMemCard::hideDeleteButton(bool)
{
}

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

void cFEStateOptionsGame::onLoseFocus(cUIState*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __20cFEStateOptionsSound);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_20cFEStateOptionsSound);

void cFEStateOptionsSound::onLoseFocus(cUIState*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __18cFEStateOptionsHUD);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_18cFEStateOptionsHUD);

void cFEStateOptionsHUD::onLoseFocus(cUIState*)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __25cFEStateOptionsController);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_25cFEStateOptionsController);

void cFEStateOptionsController::onLoseFocus(cUIState*)
{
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

void cFEStateEventSelect::onMenuGainFocus(cUIGroup*)
{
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
cFEStateNet::cFEStateNet()
    : cUIState(0, 0), mHasFocus(0), mBlockInput(0), mpKeyboard(0), mpKeyboardText(0), mDisconnectPopupOpen(0),
      mLeavingOnline(0), mpPopupTextBuf(0), mPopupResult(2), mszTargetUser(str_sp)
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

extern "C" void func_001DE868(void)
{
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
extern "C" int func_001DE908()
{
    return 0;
}
#endif

extern "C" void func_001DE910(void)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEBlankPopup);

void cFEStateMemCard::onWidgetEvent(cUIThing*, unsigned int)
{
}

void cFEStateMemCard::hideActionButtons(bool)
{
}

HEADER_INCLUDE_ASM("fe/all_in_one_festate", __15cFEStateMemCard);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", __13cFEStateLegal);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_13cFEStateLegal);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__13cFEStateLegalb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_19cFEPopupOptionReset);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__19cFEPopupOptionReset);
#ifdef SKIP_ASM
/** Adds the screen "111resetopts" and starts it. */
void cFEPopupOptionReset::onCreateScreen()
{
    int hashName = GetHashValue32("111resetopts");
    mHashName = hashName;
    cUIScreen* screen = mpEngine->addScreenByHashName(this, hashName, 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetMenu__19cFEPopupOptionResetP7cUIMenuUiUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onWidgetEvent__19cFEPopupOptionResetP8cUIThingUi);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEPopupOptionReset_getData);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_24cFEPopupVideoCalibration);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__24cFEPopupVideoCalibrationb);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__24cFEPopupVideoCalibration);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__24cFEPopupVideoCalibration);
#ifdef SKIP_ASM
// The first of the two pictures, for the brightness.
void cFEPopupVideoCalibration::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("156thx"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
    }
    cUIThing* picture = mpScreen->getObjectByHashName(GetHashValue32(widgetNames[0]));
    if (picture != 0) {
        picture->setVisible(true);
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text0000"));
    if (text != 0) {
        text->setUnicodeStringByID(GetHashValue32("kT_THXBrightness"));
    }
    mImage = 0;
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", onInputBegin__24cFEPopupVideoCalibrationP8cUIInput);
#ifdef SKIP_ASM
static inline void playSound(cUIEngine* engine, int sound)
{
    cUISoundInterface* interface = engine->mpSound;
    if (interface == 0)
        interface = &gUISoundNull;
    if (interface != 0)
        interface->playSound(sound);
}

// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Next: the second picture, the colour bars, then out.
bool cFEPopupVideoCalibration::onInputBegin(cUIInput* pInput)
{
    if (pInput->isNext() != 0) {
        if (mImage == 0) {
            cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32(widgetNames[0]));
            if (widget != 0) {
                widget->setVisible(false);
            }
            widget = mpScreen->getObjectByHashName(GetHashValue32(widgetNames[1]));
            if (widget != 0) {
                widget->setVisible(true);
            }
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Text0000"));
            if (text != 0) {
                text->setUnicodeStringByID(GetHashValue32("kT_THXBars"));
            }
            widget = mpScreen->getObjectByHashName(GetHashValue32("Text0001"));
            if (widget != 0) {
                widget->setVisible(false);
            }
            mImage = 1;
        } else {
            setPendingDelete(true);
            mAttrBits.mMode = kLOSEFOCUS;
        }
        playSound(getEngine(), cUISoundInterface::kMenuSelect);
    }
    return true;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", _$_17cFEPopupScreenPos);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__17cFEPopupScreenPos);
#ifdef SKIP_ASM
void cFEPopupScreenPos::onCreateScreen()
{
    mpScreen = getEngine()->addScreenByHashName(this, GetHashValue32("24screen_position"), 0);
    if (mpScreen != 0) {
        mpScreen->playFrame(0, 0);
        mHashName = GetHashValue32("24screen_position");
    }
    cBEOptionInterface* option = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    int& x = mX;
    x = option->getOptions().iHzDelta;
    int& y = mY;
    y = option->getOptions().iVtDelta;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", cFEPopupScreenPos_getData);

//100%
INCLUDE_ASM("fe/all_in_one_festate", onUpdate__17cFEPopupScreenPos);
#ifdef SKIP_ASM
static inline int clamp(int value, int min, int max)
{
    if (value >= min) {
        if (value > max) {
            value = max;
        }
    } else {
        value = min;
    }
    return value;
}

static inline void playFrames(cUIState* state, char* label)
{
    unsigned short frame = state->mpScreen->getFrameByLabel(GetHashValue32(label));
    if (frame != cUIScreen::kNoFrame)
        state->mpScreen->playFrame(frame, 1);
}

// The first pad with a button down moves the picture by one, or closes the popup: next keeps the place, previous does
// not.
void cFEPopupScreenPos::onUpdate()
{
    const int kMaxOffset = 20;
    cUIInput* input = getEngine()->mpInput;
    for (int i = 0; i < 2; i++) {
        input->setPadNum(i);
        if (input->keyPressed() == 0) {
            continue;
        }
        if (input->isNext()) {
            playSound(getEngine(), cUISoundInterface::kMenuSelect);
            mAccept = 1;
            setPendingDelete(true);
            getEngine()->mStateStack.pop(1);
        } else if (input->isPrevious()) {
            playSound(getEngine(), cUISoundInterface::kMenuCancel);
            mAccept = 0;
            setPendingDelete(true);
            getEngine()->mStateStack.pop(1);
        } else if (input->isLeft()) {
            mX--;
            playFrames(this, "hl left");
        } else if (input->isRight()) {
            mX++;
            playFrames(this, "hl right");
        } else if (input->isUp()) {
            mY++;
            playFrames(this, "hl up");
        } else if (input->isDown()) {
            mY--;
            playFrames(this, "hl down");
        }
        if (mX < -kMaxOffset || mX > kMaxOffset || mY < -kMaxOffset || mY > kMaxOffset) {
            playSound(getEngine(), cUISoundInterface::kMenuError);
        }
        mX = clamp(mX, -kMaxOffset, kMaxOffset);
        mY = clamp(mY, -kMaxOffset, kMaxOffset);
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
// The option's place that EA's array of vectors began with (On Tour's mtObjectInitialPos): its empty constructors leave
// a loop, and nothing else of it is left in retail.
struct tHelpObjectPos {
    int x;
    tHelpObjectPos() {}
};

cFEStateNetHelpPopup::cFEStateNetHelpPopup() : cUIState(0)
{
    new (unk_0F4) tHelpObjectPos[7];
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

//100%
INCLUDE_ASM("fe/all_in_one_festate", onCreateScreen__29cFEPopupSelectMultiplayerMode);
#ifdef SKIP_ASM
/** Adds the screen "86multiplayermode" and starts it. */
void cFEPopupSelectMultiplayerMode::onCreateScreen()
{
    int hash = GetHashValue32("86multiplayermode");
    mHashName = hash;
    cUIScreen* screen = mpEngine->addScreenByHashName(this, hash, 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", onWidgetCreate__29cFEPopupSelectMultiplayerModeP8cUIThing);
#ifdef SKIP_ASM
/**
 * Sets up the menu (vertical, two rows, wrapping) and numbers its two items.
 *
 * @param item  the widget that was made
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
cFEStateNetMessenger::cFEStateNetMessenger() : cFEStateNet(0, 0)
{
    int framePad[4];    // (unused: for the frame's size)
    mNames.mpStart = 0;
    mNames.mpFinish = 0;
    mNames.mpEndOfStorage = 0;
}
#endif

HEADER_INCLUDE_ASM("fe/all_in_one_festate", onLoseTransition__20cFEStateNetMessenger);
HEADER_INCLUDE_ASM("fe/all_in_one_festate", onGainTransition__20cFEStateNetMessengerb);

//100%
INCLUDE_ASM("fe/all_in_one_festate", __24cFEStateReadMessagePopup);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
cFEStateReadMessagePopup::cFEStateReadMessagePopup() : cFEStateNet(0, 0)
{
    int framePad[4];    // (unused: for the frame's size)
    mMessages.mpStart = 0;
    mMessages.mpFinish = 0;
    mMessages.mpEndOfStorage = 0;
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
// The unit's entries in the tables of static constructors and destructors.
void func_001E12B0(void*)
{
    func_001DBC98(1, DEFAULT_INIT_PRIORITY);
}
#endif

//100%
INCLUDE_ASM("fe/all_in_one_festate", func_001E12D0__FPv);
#ifdef SKIP_ASM
void func_001E12D0(void*)
{
    func_001DBC98(0, DEFAULT_INIT_PRIORITY);
}
#endif
