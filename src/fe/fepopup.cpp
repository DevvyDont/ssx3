#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "render/2drender.h"
#include "bx/bxstring.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "render/font.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uiscrollbar.h"
#include "util/menu.h"
#include "ui/uithing.h"
#include "fe/festatenethelppopup.h"
#include "ui/uimenu.h"
#include "fe/screenpopup.h"
#include "fe/keyboardpopup.h"
#include "be/beintnewrace.h"
#include "ui/uitext.h"
#include "fe/festatelogin.h"
#include "fe/festatenetcreateroompopup.h"
#include "fe/festateauthdnas.h"
#include "fe/festatenetquickmessages.h"
#include "fe/festateonlineagreement.h"
#include "fe/festatereadmessagepopup.h"
#include "fe/festatenetquickplaypopup.h"
#include "fe/festateonlinecharacterselect.h"
#include "fe/festatecreateduplicate.h"
#include "fe/festatechatroom.h"
#include "fe/festatenetchallenge.h"
#include "fe/festatenetaccount.h"
#include "fe/popupinfo.h"
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "online/gamecomm.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "be/be.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/ustr.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "main/all_in_one_main.h"
#include "seg/libgcc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"
#include "ui/uigroup.h"
#include "ui/uipair.h"
#include "ui/uivector.h"
#include "online/usbkeyboard.h"
#include "bx/math3d.h"
#include "fe/buypopupinfo.h"
#include "fe/uistatebuypopup.h"
#include "pc_hook.h"
#include "fe/fecustom.h"
#include "fe/fepopup.h"
#include "fe/festatecharequip.h"
#include "placementnew.h"
#include "mem/memfill.h"

extern "C" void USTR_copy(unsigned short* dst, const unsigned short* src);

//100%
INCLUDE_ASM("fe/fepopup", __10cPopupInfo);
#ifdef SKIP_ASM
cPopupInfo::cPopupInfo()
{
    clear();
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", clear__10cPopupInfo);
#ifdef SKIP_ASM
// A plain message without texts, buttons or questions. miMaxChars stays as it was.
void cPopupInfo::clear()
{
    memset(&mtMessage, 0, sizeof(mtMessage));
    memset(&mtTitle, 0, sizeof(mtTitle));
    memset(&mtEntryBoxTitle, 0, sizeof(mtEntryBoxTitle));
    memset(&mtEntryBoxInitial, 0, sizeof(mtEntryBoxInitial));
    for (int i = 0; i < kMaxOptions; i++) {
        memset(&mtOptionNames[i], 0, sizeof(mtOptionNames[i]));
        memset(&mtConfirmation[i], 0, sizeof(mtConfirmation[i]));
    }
    memset(&mtPostPending, 0, sizeof(mtPostPending));
    mbPassUpdate = 0;
    mbReceivePrev = 1;
    mbCenterText = 1;
    miMiscData = 0;
    mbCenterOptions = 0;
    mfMinSize = 0.0f;
    meType = ePopupType_NoButton;
    miLayerOffset = 0;
    mvOffset = t3vect_Zero;
    miDefaultOption = -1;
    meBackgroundType = ePopupBackground_Online;
    mbDeferEventsFlag = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", _$_10cPopupInfo);
#ifdef SKIP_ASM
cPopupInfo::~cPopupInfo()
{
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupOptionNames__10cPopupInfoiPCc);
#ifdef SKIP_ASM
// The four setters of an option's name, one for each kind of text.
void cPopupInfo::setPopupOptionNames(int index, const char* value)
{
    mtOptionNames[index].psz = value;
    mtOptionNames[index].eType = ePopupStringType_Ascii;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupOptionNames1__10cPopupInfoiPCUs);
#ifdef SKIP_ASM
void cPopupInfo::setPopupOptionNames1(int option, const unsigned short* unicodeName)
{
    mtOptionNames[option].pustr = unicodeName;
    mtOptionNames[option].eType = ePopupStringType_Unicode;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupOptionNames2__10cPopupInfoiUi);
#ifdef SKIP_ASM
void cPopupInfo::setPopupOptionNames2(int option, unsigned int nameId)
{
    mtOptionNames[option].ui = nameId;
    mtOptionNames[option].eType = ePopupStringType_ID;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupOptionNames3__10cPopupInfoiPC13tPopupElement);
#ifdef SKIP_ASM
void cPopupInfo::setPopupOptionNames3(int i, const tPopupElement* src)
{
    mtOptionNames[i] = *src;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getPopupOptionNames__10cPopupInfoi);
#ifdef SKIP_ASM
tPopupElement* cPopupInfo::getPopupOptionNames(int iEntryNum)
{
    return &mtOptionNames[iEntryNum];
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupConfirmation__10cPopupInfoiPCci);
#ifdef SKIP_ASM
// The question to ask before an option is taken, and the answer it starts on (extra).
void cPopupInfo::setPopupConfirmation(int i, const char* value, int extra)
{
    mtConfirmation[i].psz = value;
    mtConfirmation[i].eType = ePopupStringType_Ascii;
    mtConfirmation[i].iDefaultOption = extra;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupConfirmation1__10cPopupInfoiPCUsi);
#ifdef SKIP_ASM
void cPopupInfo::setPopupConfirmation1(int index, const unsigned short* value, int extra)
{
    mtConfirmation[index].pustr = value;
    mtConfirmation[index].eType = ePopupStringType_Unicode;
    mtConfirmation[index].iDefaultOption = extra;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", clearPopupConfirmation__10cPopupInfoi);
#ifdef SKIP_ASM
void cPopupInfo::clearPopupConfirmation(int iEntryNum)
{
    mtConfirmation[iEntryNum].eType = ePopupStringType_Invalid;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupConfirmation2__10cPopupInfoiii);
#ifdef SKIP_ASM
void cPopupInfo::setPopupConfirmation2(int index, int value, int extra)
{
    mtConfirmation[index].ui = value;
    mtConfirmation[index].eType = ePopupStringType_ID;
    mtConfirmation[index].iDefaultOption = extra;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPopupConfirmation3__10cPopupInfoiPC15tConfirmElement);
#ifdef SKIP_ASM
void cPopupInfo::setPopupConfirmation3(int i, const tConfirmElement* src)
{
    mtConfirmation[i] = *src;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getPopupConfirmation__10cPopupInfoi);
#ifdef SKIP_ASM
tConfirmElement* cPopupInfo::getPopupConfirmation(int iEntryNum)
{
    return &mtConfirmation[iEntryNum];
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", __12cScreenPopupP9cUIEngineP8cUIState);
#ifdef SKIP_ASM
cScreenPopup::cScreenPopup(cUIEngine* engine, cUIState* owner) : cUIState(engine, owner)
{
    miDefaultOption = -1;
    mpKeyboard = 0;
    mbShowing = 0;
    mbFirstGainTran = 0;
    meType = ePopupType_NoButton;
    mbPassUpdate = 0;
    miLayerOffset = 0;
    for (int j = 0; j < cPopupInfo::kMaxOptions; j++)
        memset(&mtConfirmation[j], 0, sizeof(tConfirmElement));
    mbReceivePrev = 1;
    mpBackGroundWhite = 0;
    mpBackGroundRed = 0;
    mpMenu = 0;
    mpButtonGroup = 0;
    mpMessageText = 0;
    mpPostText = 0;
    mpTitleText = 0;
    mpEnterBox = 0;
    mpTextBoxPair = 0;
    mpStaticBox = 0;
    mpEnterBoxBackground = 0;
    mpBackGroundGreyFade = 0;
    mpBackGroundLarge = 0;
    mpBackGroundLargeOutline = 0;
    mpBackGroundSmall = 0;
    mpBackGroundSmallOutline = 0;
    mpBackGroundShadow = 0;
    mpBackGroundBlack = 0;
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++)
        mpOptions[i] = 0;
    meBackgroundType = ePopupBackground_Online;
    mvCurrentScale = t3Vector(1.0f, 1.0f, 1.0f);
    mbCenterOptions = 0;
    mbCenterText = 0;
    mtHighlightedColor = gPopupWhite;
    mtUnhighlightColor = gPopupBlack;
    miMaxChars = cKeyboardPopup::kMaxTextLength;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", _$_12cScreenPopup);
#ifdef SKIP_ASM
cScreenPopup::~cScreenPopup()
{
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onCreateScreen__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("popup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        mbShowing = 1;
        screen->playFrame(0, 0);
    }
}
#endif


//100%
INCLUDE_ASM("fe/fepopup", onDestroyScreen__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::onDestroyScreen()
{
    mbShowing = 0;
    cUIState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onGainFocus__12cScreenPopupP8cUIState);
#ifdef SKIP_ASM
void cScreenPopup::onGainFocus(cUIState*)
{
    if (mpMenu != 0) {
        SetTextObjectsAlpha(1.0f);
        mpMenu->setStatic(0);
        setPrivateDefaultOption(mpMenu, miDefaultOption, meType);
        mpMenu->setFocus(1);
        onWidgetMenu(mpMenu, cUIMenu::kSCROLLCHANGE, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onGainTransition__12cScreenPopupb);
#ifdef SKIP_ASM
// The blue popup grows from a fifth of its size until the screen's "Start" frame, and its texts stay hidden until then.
bool cScreenPopup::onGainTransition(bool first)
{
    if (first) {
        t3Vector bgScale;
        bgScale.x = 0.2f;
        bgScale.y = 0.2f;
        bgScale.z = 1.0f;
        mbFirstGainTran = 1;
        initScreenPopup(&info);
        scaleBackground(bgScale);
        if (meBackgroundType == ePopupBackground_Blue)
            SetTextObjectsAlpha(0.0f);
        int startFrame = mpScreen->getFrameByLabel(GetHashValue32("Start"));
        if (startFrame != cUIScreen::kNoFrame)
            miStartFrame = startFrame;
        else
            miStartFrame = 25;
        if (miStartFrame == 1)
            miStartFrame = 2;
        miGainTransistionCount = 1;
        mvAnimateIncrement.x = (mvCurrentScale.x - 0.2f) / (float)(miStartFrame - 1);
        mvAnimateIncrement.y = (mvCurrentScale.y - 0.2f) / (float)(miStartFrame - 1);
    }
    if (meBackgroundType == ePopupBackground_Blue) {
        float transitionStep = (float)miGainTransistionCount;
        t3Vector pos = mpBackGroundSmall->mPosition;
        t3Vector bgScale;
        bgScale.x = transitionStep * mvAnimateIncrement.x + 0.2f;
        bgScale.y = transitionStep * mvAnimateIncrement.y + 0.2f;
        scaleBackground(bgScale);
        if (miGainTransistionCount < miStartFrame) {
            miGainTransistionCount += 1;
            return false;
        }
    } else {
        scaleBackground(mvCurrentScale);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onLoseTransition__12cScreenPopup);
#ifdef SKIP_ASM
bool cScreenPopup::onLoseTransition()
{
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", redrawPopup__12cScreenPopup);
#ifdef SKIP_ASM
// Lays the popup out again after info was changed while it is up.
void cScreenPopup::redrawPopup()
{
    if (mbFirstGainTran != 0) {
        restoreElements();
        initScreenPopup(&info);
        scaleBackground(mvCurrentScale);
        onGainFocus(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", SetTextObjectsVisibility__12cScreenPopupi);
#ifdef SKIP_ASM
// Any widget may be missing from the screen.
static inline void setVisibleSafe(cUIThing* widget, int visible)
{
    if (widget != 0) {
        widget->setVisible(visible);
    }
}

void cScreenPopup::SetTextObjectsVisibility(int visible)
{
    setVisibleSafe(mpButtonGroup, visible);
    setVisibleSafe(mpMessageText, visible);
    setVisibleSafe(mpPostText, visible);
    setVisibleSafe(mpTitleText, visible);
    setVisibleSafe(mpTextBoxPair, visible);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", SetTextObjectsAlpha__12cScreenPopupf);
#ifdef SKIP_ASM
static inline void setAlphaSafe(cUIThing* widget, float alpha)
{
    if (widget != 0) {
        tARGB colour = widget->mColour;
        colour.A = alpha;
        widget->setColour(colour);
    }
}

void cScreenPopup::SetTextObjectsAlpha(float fAlpha)
{
    setAlphaSafe(mpButtonGroup, fAlpha);
    setAlphaSafe(mpMessageText, fAlpha);
    setAlphaSafe(mpPostText, fAlpha);
    setAlphaSafe(mpTitleText, fAlpha);
    setAlphaSafe(mpTextBoxPair, fAlpha);
    // the button pictures of the three consoles
    setAlphaSafe(mpScreen->getObjectByHashName(GetHashValue32("ngca")), fAlpha);
    setAlphaSafe(mpScreen->getObjectByHashName(GetHashValue32("xba")), fAlpha);
    setAlphaSafe(mpScreen->getObjectByHashName(GetHashValue32("ps2x")), fAlpha);
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
        setAlphaSafe(mpOptions[i], fAlpha);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", FillObjectPointers__12cScreenPopup);
#ifdef SKIP_ASM
// Finds the popup's widgets by name and remembers where they stand before anything is moved (restoreElements).
void cScreenPopup::FillObjectPointers()
{
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("whitefg"))) {
        widget->getPosition(mvPosBackWhite);
        widget->getSize(&mvSizeBackWhite);
        mpBackGroundWhite = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("redbg"))) {
        widget->getPosition(mvPosBackRed);
        mpBackGroundRed = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("grey background")))
        mpBackGroundGreyFade = (cUIVector*)widget;
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Big outline"))) {
        widget->getPosition(mvPosBackLargeOutline);
        mpBackGroundLargeOutline = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Big shape"))) {
        widget->getPosition(mvPosBackLarge);
        mpBackGroundLarge = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Small outline"))) {
        widget->getPosition(mvPosBackSmallOutline);
        mpBackGroundSmallOutline = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Small shape"))) {
        widget->getPosition(mvPosBackSmall);
        widget->getSize(&mvSizeBackSmall);
        mpBackGroundSmall = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Shadow"))) {
        widget->getPosition(mvPosBackShadow);
        mpBackGroundShadow = (cUIVector*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("black bg")))
        mpBackGroundBlack = (cUIVector*)widget;
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("Menu0000"))) {
        widget->getPosition(mvPosMenu);
        mpMenu = (cUIMenu*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("buttons"))) {
        widget->getPosition(mvPosButtons);
        mpButtonGroup = (cUIGroup*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("popupText"))) {
        widget->getPosition(mvPosText);
        mpMessageText = (cUIText*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("popupTitle"))) {
        widget->getPosition(mvPosTitle);
        mpTitleText = (cUIText*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("popupPost"))) {
        widget->getPosition(mvPosPost);
        mpPostText = (cUIText*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("EnterTextBox"))) {
        widget->getPosition(mvPosEntryText);
        mpEnterBox = (cUIText*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("TextBoxPair"))) {
        widget->getPosition(mvPosTextBoxPair);
        mpTextBoxPair = (cUIPair*)widget;
    }
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("StaticTextBoxLabel")))
        mpStaticBox = (cUIText*)widget;
    if (cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("EnterBackground"))) {
        widget->getPosition(mvPosBackEnterBox);
        widget->getSize(&mvSizeBackEnterBox);
        mpEnterBoxBackground = (cUIVector*)widget;
    }
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
        char name[32];
        sprintf(name, "Option%d", i);
        cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (widget != 0)
            mpOptions[i] = (cUIText*)widget;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setupBackgroundType__12cScreenPopupi);
#ifdef SKIP_ASM
// Shows the pieces of this background and hides the others'; the texts are black on the light ones, white on black.
void cScreenPopup::setupBackgroundType(int)
{
    switch (meBackgroundType) {
    case ePopupBackground_Online:
        showWidgetSafe(mpBackGroundGreyFade);
        showWidgetSafe(mpBackGroundWhite);
        showWidgetSafe(mpBackGroundRed);
        hideWidgetSafe(mpBackGroundLarge);
        hideWidgetSafe(mpBackGroundLargeOutline);
        hideWidgetSafe(mpBackGroundSmall);
        hideWidgetSafe(mpBackGroundSmallOutline);
        hideWidgetSafe(mpBackGroundShadow);
        hideWidgetSafe(mpBackGroundBlack);
        if (mpMessageText != 0)
            mpMessageText->setColour(gPopupBlack);
        if (mpPostText != 0)
            mpPostText->setColour(gPopupBlack);
        if (mpTitleText != 0)
            mpTitleText->setColour(gPopupBlack);
        if (mpEnterBox != 0)
            mpEnterBox->setColour(gPopupBlack);
        mtHighlightedColor = gPopupWhite;
        mtUnhighlightColor = gPopupBlack;
        break;
    case ePopupBackground_Blue:
        showWidgetSafe(mpBackGroundGreyFade);
        showWidgetSafe(mpBackGroundLarge);
        showWidgetSafe(mpBackGroundLargeOutline);
        showWidgetSafe(mpBackGroundSmall);
        showWidgetSafe(mpBackGroundSmallOutline);
        showWidgetSafe(mpBackGroundShadow);
        hideWidgetSafe(mpBackGroundWhite);
        hideWidgetSafe(mpBackGroundRed);
        hideWidgetSafe(mpBackGroundBlack);
        if (mpMessageText != 0)
            mpMessageText->setColour(gPopupBlack);
        if (mpPostText != 0)
            mpPostText->setColour(gPopupBlack);
        if (mpTitleText != 0)
            mpTitleText->setColour(gPopupBlack);
        if (mpEnterBox != 0)
            mpEnterBox->setColour(gPopupBlack);
        mtHighlightedColor = gPopupWhite;
        mtUnhighlightColor = gPopupBlack;
        break;
    case ePopupBackground_Black:
        hideWidgetSafe(mpBackGroundWhite);
        hideWidgetSafe(mpBackGroundRed);
        hideWidgetSafe(mpBackGroundLarge);
        hideWidgetSafe(mpBackGroundLargeOutline);
        hideWidgetSafe(mpBackGroundSmall);
        hideWidgetSafe(mpBackGroundSmallOutline);
        hideWidgetSafe(mpBackGroundShadow);
        hideWidgetSafe(mpBackGroundGreyFade);
        showWidgetSafe(mpBackGroundBlack);
        if (mpMessageText != 0)
            mpMessageText->setColour(gPopupWhite);
        if (mpPostText != 0)
            mpPostText->setColour(gPopupWhite);
        if (mpTitleText != 0)
            mpTitleText->setColour(gPopupWhite);
        if (mpEnterBox != 0)
            mpEnterBox->setColour(gPopupWhite);
        mtHighlightedColor = gPopupBlue;
        mtUnhighlightColor = gPopupWhite;
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", initScreenPopup__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
// Fills the screen from the description. mvCurSize grows with every text put in; the background is scaled to it last.
void cScreenPopup::initScreenPopup(cPopupInfo* info)
{
    FillObjectPointers();
    miMiscData = info->miMiscData;
    mbPassUpdate = info->mbPassUpdate;
    mbReceivePrev = info->mbReceivePrev;
    meType = info->meType;
    mbCenterOptions = info->mbCenterOptions;
    mbCenterText = info->mbCenterText;
    mfMinSize = info->mfMinSize;
    if (mfMinSize != 0.0f)
        mvCurSize = t3Vector(mfMinSize, 0.0f, 0.0f);
    else if (mbCenterText == 0)
        mvCurSize = t3Vector(kTextWidth, 0.0f, 0.0f);
    else
        mvCurSize = t3Vector(300.0f, 0.0f, 0.0f);
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++)
        mtConfirmation[i] = *info->getPopupConfirmation(i);
    t3Vector offset = info->mvOffset;
    mvOffset = offset;
    createTitleBar(info);
    setPopupMessage(info);
    FillOptions(info);
    adjustMenuPosition();
    adjustButtonPosition();
    handlePostPending(info);
    miLayerOffset = info->miLayerOffset;
    if (miLayerOffset != 0)
        adjustLayer(miLayerOffset);
    meBackgroundType = info->meBackgroundType;
    setupBackgroundType(meBackgroundType);
    miDefaultOption = info->miDefaultOption;
    miMaxChars = info->miMaxChars;
    centerPopup();
    if (info->meType == ePopupType_EntryBox) {
        FillTextEntryBox();
        checkAndFixTextEntry(mpEnterBox, mszInputText.Str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleEntryBox__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
// Shows the text entry box with its label if the popup has one, else hides it. The rest of the layout then counts it as
// a popup with one option (FillOptions sets the type back).
bool cScreenPopup::handleEntryBox(cPopupInfo* pInfo)
{
    tRect size;
    if (pInfo->meType == ePopupType_EntryBox) {
        t3Vector pos = t3vect_Zero;
        float labelWidth = 0.0f;
        if (mpStaticBox != 0) {
            tRect labelSize;
            setTextString2(mpStaticBox, &pInfo->mtEntryBoxTitle);
            getStringSize3(mpStaticBox, &size);
            getStringSize(mpStaticBox, &pInfo->mtEntryBoxTitle, &labelSize);
            labelWidth = labelSize.W;
            mpStaticBox->getPosition(pos);
            mpStaticBox->setStatic(0);
            mpStaticBox->setVisible(1);
        }
        if (mpEnterBox != 0) {
            setTextString1(mszInputText, &pInfo->mtEntryBoxInitial);
            t3Vector boxPos = pos;
            boxPos.x = boxPos.x + labelWidth + 10.0f;
            mpEnterBox->setPosition(boxPos);
            increaseBoxSize(mvCurSize, size);
            mpEnterBox->setStatic(0);
            mpEnterBox->setVisible(1);
        }
        if (mpTextBoxPair != 0) {
            mpTextBoxPair->setStatic(0);
            mpTextBoxPair->setVisible(1);
        }
        if (mpEnterBoxBackground != 0) {
            mpEnterBoxBackground->setVisible(1);
        }
        pInfo->meType = ePopupType_1Option;
        return true;
    }
    if (mpTextBoxPair != 0) {
        mpTextBoxPair->setStatic(1);
        mpTextBoxPair->setVisible(0);
    }
    if (mpStaticBox != 0) {
        mpStaticBox->setStatic(1);
        mpStaticBox->setVisible(0);
    }
    if (mpEnterBox != 0) {
        mpEnterBox->setStatic(1);
        mpEnterBox->setVisible(0);
    }
    if (mpEnterBoxBackground != 0) {
        mpEnterBoxBackground->setVisible(0);
    }
    getStringSize3(mpEnterBox, &size);
    increaseBoxSize(mvCurSize, size);
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handlePostPending__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
// The text below the options.
void cScreenPopup::handlePostPending(cPopupInfo* pInfo)
{
    if (mpPostText != 0) {
        if (pInfo->mtPostPending.eType != ePopupStringType_Invalid) {
            t3Vector textPos = mvPosTitle;
            textPos.y += mvCurSize.y;
            mpPostText->setPosition(textPos);
            getTextBoxWrapSize(&pInfo->mtPostPending, mvCurSize, 10.0f, false);
            if (mbCenterText != 0) {
                changePivot(mpPostText, kPivotTopCenter, 0.0f);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setTextObjectSize__12cScreenPopupR8t3Vector);
#ifdef SKIP_ASM
// A size of 0 means "as it is", but only the text below the options keeps to that: the message and the title take vSize
// itself.
void cScreenPopup::setTextObjectSize(t3Vector& vSize)
{
    if (mpMessageText != 0) {
        t3Vector newSize;
        mpMessageText->getSize(&newSize);
        if (vSize.x != 0.0f) newSize.x = vSize.x;
        if (vSize.y != 0.0f) newSize.y = vSize.y;
        mpMessageText->setSize(vSize);
    }
    if (mpPostText != 0) {
        t3Vector newSize;
        mpPostText->getSize(&newSize);
        if (vSize.x != 0.0f) newSize.x = vSize.x;
        if (vSize.y != 0.0f) newSize.y = vSize.y;
        mpPostText->setSize(newSize);
    }
    if (mpTitleText != 0) {
        t3Vector newSize;
        mpTitleText->getSize(&newSize);
        if (vSize.x != 0.0f) newSize.x = vSize.x;
        if (vSize.y != 0.0f) newSize.y = vSize.y;
        mpTitleText->setSize(vSize);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", setPopupMessage__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
void cScreenPopup::setPopupMessage(cPopupInfo* pInfo)
{
    if (mpMessageText != 0) {
        t3Vector textPos = mvPosTitle;
        textPos.y += mvCurSize.y;
        mpMessageText->setPosition(textPos);
        if (mbCenterText != 0) {
            t3Vector wrapSize = t3vect_Zero;
            getMessageLineWrapSize1(&pInfo->mtMessage, wrapSize);
            if (wrapSize.x > mvCurSize.x)
                setTextObjectSize(wrapSize);
        }
        getTextBoxWrapSize(&pInfo->mtMessage, mvCurSize, 10.0f, true);
        if (mbCenterText != 0)
            changePivot(mpMessageText, kPivotTopCenter, 0.0f);
    }
    mvMenuSize = mvCurSize;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", FillOptions__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
// Up to five options, one below the other; mvLargestOption.x becomes the widest one's width.
void cScreenPopup::FillOptions(cPopupInfo* pInfo)
{
    // nothing to move between
    switch (pInfo->meType) {
    case ePopupType_NoButton:
        mpMenu->setDisableDirSound(true);
        break;
    case ePopupType_1Option:
        mpMenu->setDisableDirSound(true);
        break;
    default:
        mpMenu->setDisableDirSound(false);
        break;
    }
    mvButtonOffset.x = 0.0f;
    mvLargestOption.x = 0.0f;
    bool hasEntryBox = handleEntryBox(pInfo);
    if (pInfo->meType == ePopupType_NoButton)
        mpButtonGroup->setVisible(0);
    else
        mpButtonGroup->setVisible(1);
    for (int i = pInfo->meType; i < cPopupInfo::kMaxOptions; i++) {
        if (mpOptions[i] != 0) {
            mpOptions[i]->setStatic(1);
            mpOptions[i]->setVisible(0);
        }
    }
    for (int j = 0; j < pInfo->meType; j++) {
        cUIText* option = mpOptions[j];
        if (option != 0) {
            tRect size;
            tRect textSize;
            tPopupElement* optionName = pInfo->getPopupOptionNames(j);
            setTextString2(option, optionName);
            getStringSize3(option, &size);
            getStringSize(option, optionName, &textSize);
            if (mvLargestOption.x < textSize.W)
                mvLargestOption.x = textSize.W;
            increaseBoxSize(mvCurSize, size);
            option->setStatic(0);
            option->setVisible(1);
        }
    }
    mvCurSize.y += 10.0f;
    if (hasEntryBox)
        pInfo->meType = ePopupType_EntryBox;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPrivateDefaultOption__12cScreenPopupP7cUIMenuii);
#ifdef SKIP_ASM
// The menu's first item is the text entry box, the options follow it; type is an ePopupType, so the number of options.
void cScreenPopup::setPrivateDefaultOption(cUIMenu* menu, int option, int type)
{
    int first;
    int last = type;
    int index = option + 1;
    if (last == ePopupType_EntryBox) {
        first = 0;
        last = 1;
    } else {
        first = 1;
    }
    if (index < first) {
        index = first;
    } else if (index > last) {
        index = last;
    }
    menu->setSelectedByIndex(index);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", determineAndSetScaling__12cScreenPopupG8t3Vector);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The scale that makes the background a little larger than the texts.
void cScreenPopup::determineAndSetScaling(t3Vector vSize)
{
    switch (meBackgroundType) {
    case ePopupBackground_Online:
        mvCurrentScale.x = (vSize.x + 15.0f) / mvSizeBackWhite.x;
        mvCurrentScale.y = (vSize.y + 10.0f) / mvSizeBackWhite.y;
        break;
    case ePopupBackground_Blue:
        mvCurrentScale.x = (vSize.x + 20.0f) / mvSizeBackSmall.x * 1.05;
        mvCurrentScale.y = (vSize.y + 15.0f) / mvSizeBackSmall.y;
        break;
    case ePopupBackground_Black:
        mvCurrentScale.x = 1.0f;
        mvCurrentScale.y = 1.0f;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", scaleBackground__12cScreenPopupG8t3Vector);
#ifdef SKIP_ASM
static inline void setScaleSafe(cUIThing* widget, const t3Vector& scale)
{
    if (widget != 0) {
        widget->setScale(scale);
    }
}

void cScreenPopup::scaleBackground(t3Vector vScale)
{
    switch (meBackgroundType) {
    case ePopupBackground_Online:
        setScaleSafe(mpBackGroundWhite, vScale);
        setScaleSafe(mpBackGroundRed, vScale);
        break;
    case ePopupBackground_Blue:
        setScaleSafe(mpBackGroundSmall, vScale);
        setScaleSafe(mpBackGroundSmallOutline, vScale);
        setScaleSafe(mpBackGroundLarge, vScale);
        setScaleSafe(mpBackGroundLargeOutline, vScale);
        setScaleSafe(mpBackGroundShadow, vScale);
        break;
    case ePopupBackground_Black:
        setScaleSafe(mpBackGroundBlack, vScale);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", resizeBackground__12cScreenPopupG8t3Vectorff);
#ifdef SKIP_ASM
// Puts the background's middle behind the middle of the texts, which start at the title's place.
void cScreenPopup::resizeBackground(t3Vector vSize, float fXOffset, float fYOffset)
{
    float y = 0.0f;
    switch (meBackgroundType) {
    case ePopupBackground_Online:
        if (mpBackGroundWhite != 0) {
            t3Vector piecePos = mvPosBackWhite;
            y = mvPosTitle.y + fYOffset + vSize.y * 0.5f - 5.0f;
            piecePos.x += fXOffset;
            piecePos.y = y;
            mpBackGroundWhite->setPosition(piecePos);
        }
        if (mpBackGroundRed != 0) {
            t3Vector piecePos = mvPosBackRed;
            piecePos.y = y;
            piecePos.x += fXOffset;
            mpBackGroundRed->setPosition(piecePos);
        }
        break;
    case ePopupBackground_Blue:
        if (mpBackGroundSmall != 0) {
            t3Vector piecePos = mvPosBackSmall;
            y = mvPosTitle.y + fYOffset + vSize.y * 0.5f - 7.5;
            piecePos.x += fXOffset;
            piecePos.y = y;
            mpBackGroundSmall->setPosition(piecePos);
        }
        if (mpBackGroundSmallOutline != 0) {
            t3Vector piecePos = mvPosBackSmallOutline;
            piecePos.y = y;
            piecePos.x += fXOffset;
            mpBackGroundSmallOutline->setPosition(piecePos);
        }
        if (mpBackGroundLarge != 0) {
            t3Vector piecePos = mvPosBackLarge;
            piecePos.y = y;
            piecePos.x += fXOffset;
            mpBackGroundLarge->setPosition(piecePos);
        }
        if (mpBackGroundLargeOutline != 0) {
            t3Vector piecePos = mvPosBackLargeOutline;
            piecePos.y = y;
            piecePos.x += fXOffset;
            mpBackGroundLargeOutline->setPosition(piecePos);
        }
        if (mpBackGroundShadow != 0) {
            t3Vector piecePos = mvPosBackShadow;
            piecePos.y = y;
            piecePos.x += fXOffset;
            mpBackGroundShadow->setPosition(piecePos);
        }
        break;
    case ePopupBackground_Black:
        mvCurrentScale.y = mvCurrentScale.x = 1.0f;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", centerOffset__12cScreenPopup);
#ifdef SKIP_ASM
// How far the texts move right to stand in the middle of the screen; centred texts are placed on its middle instead.
float cScreenPopup::centerOffset()
{
    if (mbCenterText != 0) {
        return 0.0f;
    }
    return (640.0f - mvCurSize.x) * 0.5f - mvPosTitle.x;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", centerPopup__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::centerPopup()
{
    float x = centerOffset() + mvOffset.x;
    float y = mvOffset.y;
    determineAndSetScaling(mvCurSize);
    resizeBackground(mvCurSize, mvOffset.x, y);
    if (mpMenu != 0) {
        t3Vector pos = mpMenu->mPosition;
        pos.x += mvOffset.x;
        pos.y += y;
        mpMenu->setPosition(pos);
    }
    if (mpButtonGroup != 0) {
        t3Vector pos = mpButtonGroup->mPosition;
        pos.x += mvOffset.x;
        pos.y += y;
        mpButtonGroup->setPosition(pos);
    }
    if (mpMessageText != 0) {
        t3Vector pos = mpMessageText->mPosition;
        if (mbCenterText != 0) {
            pos.x = x + 320.0f;
        } else {
            pos.x += x;
        }
        pos.y += y;
        mpMessageText->setPosition(pos);
    }
    if (mpTitleText != 0) {
        t3Vector pos = mpTitleText->mPosition;
        if (mbCenterText != 0) {
            pos.x = x + 320.0f;
        } else {
            pos.x += x;
        }
        pos.y += y;
        mpTitleText->setPosition(pos);
    }
    if (mpPostText != 0) {
        t3Vector pos = mpPostText->mPosition;
        if (mbCenterText != 0) {
            pos.x = x + 320.0f;
        } else {
            pos.x += x;
        }
        pos.y += y;
        mpPostText->setPosition(pos);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", FillTextEntryBox__12cScreenPopup);
#ifdef SKIP_ASM
// The entry box takes the width the label leaves, and its background goes behind it.
void cScreenPopup::FillTextEntryBox()
{
    t3Vector enterPos = mpEnterBox->mPosition;
    t3Vector staticPos;
    t3Vector menuPos = mpMenu->mPosition;
    mpStaticBox->getPosition(staticPos);
    t3Vector size;
    mpEnterBox->getSize(&size);
    size.x = mvCurSize.x - (enterPos.x - staticPos.x) - 10.0f;
    mpEnterBox->setSize(size);
    t3Vector scale;
    scale.x = (size.x + 6.0f) / mvSizeBackEnterBox.x;
    scale.y = 1.0f;
    scale.z = 1.0f;
    if (mpEnterBoxBackground != 0) {
        t3Vector backPos = enterPos;
        backPos.y = backPos.y + mvSizeBackEnterBox.y * 0.5f + menuPos.y - 3.0f;
        backPos.x = backPos.x + (size.x + 6.0f) * 0.5f;
        mpEnterBoxBackground->setPosition(backPos);
        mpEnterBoxBackground->setScale(scale);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setTextString2__12cScreenPopupP7cUITextPC13tPopupElement);
#ifdef SKIP_ASM
void cScreenPopup::setTextString2(cUIText* text, const tPopupElement* element)
{
    switch (element->eType) {
    case ePopupStringType_Unicode:
        text->setUnicodeString(element->pustr);
        break;
    case ePopupStringType_Ascii:
        text->setAsciiString(element->psz);
        break;
    case ePopupStringType_ID:
        text->setUnicodeStringByID(element->ui);
        break;
    case ePopupStringType_Invalid:
        text->setAsciiString("");
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setTextString1__12cScreenPopupR9cBXStringPC13tPopupElement);
#ifdef SKIP_ASM
// strcpy2 narrows unicode to ascii.
void cScreenPopup::setTextString1(cBXString& dst, const tPopupElement* element)
{
    switch (element->eType) {
    case ePopupStringType_Unicode: {
        char* buf = new ("setTextString", 0x100, 0) char[USTR_length(element->pustr) + 1];
        strcpy2(buf, element->pustr);
        dst = buf;
        if (buf != 0) {
            cMemMan_free(buf);
        }
        break;
    }
    case ePopupStringType_Ascii:
        dst = element->psz;
        break;
    case ePopupStringType_ID: {
        unsigned short* str = SSXApp->FELocale->getStringByHash(element->ui);
        if (str) {
            char* buf = new ("setTextString", 0x100, 0) char[USTR_length(str) + 1];
            strcpy2(buf, str);
            dst = buf;
            if (buf != 0) {
                cMemMan_free(buf);
            }
        } else {
            char idText[64];
            sprintf(idText, "String %08x", element->ui);
            dst = idText;
        }
        break;
    }
    case ePopupStringType_Invalid:
        dst = "";
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setTextString__12cScreenPopupR9cBXStringP7cUIText);
#ifdef SKIP_ASM
void cScreenPopup::setTextString(cBXString& dst, cUIText* text)
{
    const char* ascii = text->getAsciiString();
    if (ascii != 0) {
        dst = ascii;
        return;
    }
    const unsigned short* unicode = text->getUnicodeString();
    if (unicode != 0) {
        char* buf = new ("ScreenPopuponWidgetEvent", 0x100, 0) char[USTR_length(unicode) + 1];
        strcpy2(buf, unicode);
        dst = buf;
        if (buf != 0) {
            cMemMan_free(buf);
        }
    } else {
        dst = "";
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getStringSize__12cScreenPopupP7cUITextPC13tPopupElementP5tRect);
#ifdef SKIP_ASM
// The size of the element's text on one line, in the widget's font at the widget's scale.
void cScreenPopup::getStringSize(cUIText* text, const tPopupElement* element, tRect* out)
{
    t3Vector scale = text->mScale;
    text->getFont()->setScale(scale.x, scale.y);
    switch (element->eType) {
    case ePopupStringType_Unicode:
        text->getFont()->textExtent(element->pustr, out, 0);
        break;
    case ePopupStringType_Ascii:
        text->getFont()->textExtent(element->psz, out, 0);
        break;
    case ePopupStringType_ID: {
        unsigned short* str = SSXApp->FELocale->getStringByHash(element->ui);
        if (str) {
            text->getFont()->textExtent(str, out, 0);
        } else {
            char buf[64];
            sprintf(buf, "String %08x", element->ui);
            text->getFont()->textExtent(buf, out, 0);
        }
        break;
    }
    case ePopupStringType_Invalid:
        out->W = 0.0f;
        out->H = 0.0f;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getStringSize1__12cScreenPopupP7cUITextPCcP5tRect);
#ifdef SKIP_ASM
// The width of the text and the height of a line.
void cScreenPopup::getStringSize1(cUIText* text, const char* str, tRect* out)
{
    t3Vector scale = text->mScale;
    text->getFont()->setScale(scale.x, scale.y);
    text->getFont()->textExtent(str, out, 0);
    cFont* font = text->getFont();
    out->H = scale.y * ((float)font->MaxCharHeight * font->BaseScale.y);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getStringSize2__12cScreenPopupP7cUITextPCUsP5tRect);
#ifdef SKIP_ASM
void cScreenPopup::getStringSize2(cUIText* text, const unsigned short* str, tRect* out)
{
    t3Vector scale = text->mScale;
    text->getFont()->setScale(scale.x, scale.y);
    text->getFont()->textExtent(str, out, 0);
    cFont* font = text->getFont();
    out->H = scale.y * ((float)font->MaxCharHeight * font->BaseScale.y);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getStringSize3__12cScreenPopupP7cUITextP5tRect);
#ifdef SKIP_ASM
// The size of the widget itself.
void cScreenPopup::getStringSize3(cUIText* text, tRect* out)
{
    t3Vector size;
    text->getSize(&size);
    out->W = size.x;
    out->H = size.y;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", createTitleBar__12cScreenPopupP10cPopupInfo);
#ifdef SKIP_ASM
void cScreenPopup::createTitleBar(cPopupInfo* pInfo)
{
    if (mpTitleText != 0) {
        tPopupElement* title = &pInfo->mtTitle;
        if (title->eType != ePopupStringType_Invalid) {
            tRect size;
            setTextString2(mpTitleText, title);
            mpTitleText->setVisible(1);
            getStringSize(mpTitleText, title, &size);
            increaseBoxSize(mvCurSize, size);
            mvCurSize.y += 5.0f;
            if (mbCenterText != 0) {
                changePivot(mpTitleText, kPivotTopCenter, 0.0f);
            }
        } else {
            mpTitleText->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", adjustMenuPosition__12cScreenPopup);
#ifdef SKIP_ASM
// Below the message, with the widest option in the middle of the screen.
void cScreenPopup::adjustMenuPosition()
{
    if (mpMenu != 0) {
        t3Vector firstOptionPos = mpOptions[0]->mPosition;
        float x = (640.0f - mvLargestOption.x) * 0.5f - firstOptionPos.x;
        t3Vector menuPos = mvPosMenu;
        menuPos.y += mvMenuSize.y;
        menuPos.x += x;
        mpMenu->setPosition(menuPos);
        t3Vector pairPos = mpTextBoxPair->mPosition;
        pairPos.x = pairPos.x - x + 5.0f;
        mpTextBoxPair->setPosition(pairPos);
        if (mbCenterOptions != 0) {
            for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
                if (mpOptions[i] != 0)
                    changePivot(mpOptions[i], kPivotMiddleCenter, mvLargestOption.x * 0.5f);
            }
        }
        mvButtonOffset.x = x;
        mvButtonOffset.y = mvMenuSize.y;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", adjustButtonPosition__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::adjustButtonPosition()
{
    if (mpButtonGroup != 0) {
        t3Vector buttonPos = mvPosButtons;
        buttonPos.y += mvButtonOffset.y;
        buttonPos.x += mvButtonOffset.x;
        mpButtonGroup->setPosition(buttonPos);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", changePivot__12cScreenPopupP7cUITextUcf);
#ifdef SKIP_ASM
// Changes the point the text is placed by and moves it, so that it stays where it is. An offset of 0 means half its
// width.
void cScreenPopup::changePivot(cUIText* text, unsigned char pivot, float fOffset)
{
    if (text->getPivot() == pivot)
        return;
    t3Vector size;
    text->getSize(&size);
    t3Vector pos = text->mPosition;
    text->setPivot(pivot);
    if (fOffset == 0.0f)
        fOffset = size.x * 0.5f;
    switch (pivot) {
    case kPivotTopCenter:
    case kPivotMiddleCenter:
        pos.x += fOffset;
        break;
    case kPivotTopLeft:
    case kPivotMiddleLeft:
        pos.x -= fOffset;
        break;
    }
    text->setPosition(pos);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", restoreElements__12cScreenPopup);
#ifdef SKIP_ASM
// Puts every widget back to where the screen had it, for the next layout (redrawPopup).
void cScreenPopup::restoreElements()
{
    if (mpBackGroundWhite != 0) {
        mpBackGroundWhite->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundWhite->setPosition(mvPosBackWhite);
    }
    if (mpBackGroundRed != 0) {
        mpBackGroundRed->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundRed->setPosition(mvPosBackRed);
    }
    if (mpBackGroundLarge != 0) {
        mpBackGroundLarge->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundLarge->setPosition(mvPosBackLarge);
    }
    if (mpBackGroundLargeOutline != 0) {
        mpBackGroundLargeOutline->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundLargeOutline->setPosition(mvPosBackLargeOutline);
    }
    if (mpBackGroundSmall != 0) {
        mpBackGroundSmall->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundSmall->setPosition(mvPosBackSmall);
    }
    if (mpBackGroundSmallOutline != 0) {
        mpBackGroundSmallOutline->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundSmallOutline->setPosition(mvPosBackSmallOutline);
    }
    if (mpBackGroundShadow != 0) {
        mpBackGroundShadow->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpBackGroundShadow->setPosition(mvPosBackShadow);
    }
    if (mpEnterBoxBackground != 0) {
        mpEnterBoxBackground->setScale(t3Vector(1.0f, 1.0f, 1.0f));
        mpEnterBoxBackground->setPosition(mvPosBackEnterBox);
    }
    if (mpMenu != 0) {
        mpMenu->setPosition(mvPosMenu);
    }
    if (mpButtonGroup != 0) {
        mpButtonGroup->setPosition(mvPosButtons);
    }
    // retail gives the message its pivot back three times and leaves the title's and the lower text's
    if (mpMessageText != 0) {
        mpMessageText->setPosition(mvPosText);
        changePivot(mpMessageText, kPivotTopLeft, 0.0f);
    }
    if (mpTitleText != 0) {
        mpTitleText->setPosition(mvPosTitle);
        changePivot(mpMessageText, kPivotTopLeft, 0.0f);
    }
    if (mpPostText != 0) {
        mpPostText->setPosition(mvPosPost);
        changePivot(mpMessageText, kPivotTopLeft, 0.0f);
    }
    if (mpEnterBox != 0) {
        mpEnterBox->setPosition(mvPosEntryText);
    }
    if (mpTextBoxPair != 0) {
        mpTextBoxPair->setPosition(mvPosTextBoxPair);
    }
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
        if (mpOptions[i] != 0) {
            changePivot(mpOptions[i], kPivotMiddleLeft, mvLargestOption.x * 0.5f);
        }
    }
    t3Vector textSize = t3vect_Zero;
    textSize.x = kTextWidth;
    setTextObjectSize(textSize);
    t3Vector scale;
    scale.x = 1.0f;
    scale.y = 1.0f;
    scale.z = 1.0f;
    mvCurrentScale = scale;
    adjustLayer(-miLayerOffset);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getTextBoxSize__12cScreenPopupPC13tPopupElementP8t3Vectorif);
#ifdef SKIP_ASM
// Adds the size of a text of several lines to size, in the message's font or the lower text's.
void cScreenPopup::getTextBoxSize(const tPopupElement* element, t3Vector* size, int isMessage, float extraHeight)
{
    cUIText* text;
    if (isMessage != 0)
        text = mpMessageText;
    else
        text = mpPostText;
    if (text == 0)
        return;
    switch (element->eType) {
    case ePopupStringType_Invalid:
        break;
    case ePopupStringType_Ascii:
        getTextBoxSize2(text, element->psz, *size);
        goto addHeight;
    case ePopupStringType_Unicode:
        getTextBoxSize1(text, element->pustr, *size);
        goto addHeight;
    case ePopupStringType_ID: {
        unsigned short* str = SSXApp->FELocale->getStringByHash(element->ui);
        if (str) {
            getTextBoxSize1(text, str, *size);
            goto addHeight;
        } else {
            char buf[64];
            sprintf(buf, "String %08x", element->ui);
            getTextBoxSize2(text, buf, *size);
        }
        break;
    }
    default:
    addHeight:
        size->y += extraHeight;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getTextBoxSize1__12cScreenPopupP7cUITextPCUsR8t3Vector);
#ifdef SKIP_ASM
// Lines end with "\\" (two backslashes) or a carriage return.
void cScreenPopup::getTextBoxSize1(cUIText* text, const unsigned short* str, t3Vector& size)
{
    int j = 0;
    int i = 0;
    tRect lineSize;
    unsigned short* line = new ("getTextBoxSize", 0x100, 0) unsigned short[USTR_length(str) + 1];
    line[0] = 0;
    int length = USTR_length(str);
    while (i < length) {
        unsigned short curChar = str[i];
        unsigned short nextChar = str[i + 1];
        if (curChar == gUSTRBackSlash1 && nextChar == gUSTRBackSlash1) {
            line[j] = 0;
            getStringSize2(text, line, &lineSize);
            i += 2;
            j = 0;
            increaseBoxSize(size, lineSize);
            size.y += 3.0f;
        } else if (curChar == '\r') {
            line[j] = 0;
            getStringSize2(text, line, &lineSize);
            i += 1;
            j = 0;
            increaseBoxSize(size, lineSize);
            size.y += 3.0f;
        } else {
            line[j] = curChar;
            i++;
            j++;
        }
    }
    if (j != 0) {
        line[j] = 0;
        getStringSize2(text, line, &lineSize);
        increaseBoxSize(size, lineSize);
        size.y += 3.0f;
    }
    if (line != 0)
        cMemMan_free(line);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getTextBoxSize2__12cScreenPopupP7cUITextPCcR8t3Vector);
#ifdef SKIP_ASM
void cScreenPopup::getTextBoxSize2(cUIText* text, const char* str, t3Vector& size)
{
    int j = 0;
    int i = 0;
    tRect lineSize;
    char* line = new ("getTextBoxSize", 0x100, 0) char[(int)strlen(str) + 1];
    line[0] = 0;
    int length = strlen(str);
    while (i < length) {
        char curChar = str[i];
        char nextChar = str[i + 1];
        if (curChar == '\\' && nextChar == '\\') {
            line[j] = 0;
            getStringSize1(text, line, &lineSize);
            i += 2;
            increaseBoxSize(size, lineSize);
            j = 0;
            size.y += 3.0f;
        } else if (curChar == '\r') {
            line[j] = 0;
            getStringSize1(text, line, &lineSize);
            i += 1;
            increaseBoxSize(size, lineSize);
            j = 0;
            size.y += 3.0f;
        } else {
            line[j] = curChar;
            i++;
            j++;
        }
    }
    if (j != 0) {
        line[j] = 0;
        getStringSize1(text, line, &lineSize);
        increaseBoxSize(size, lineSize);
    }
    if (line != 0)
        cMemMan_free(line);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getMessageLineWrapSize1__12cScreenPopupP13tPopupElementR8t3Vector);
#ifdef SKIP_ASM
void cScreenPopup::getMessageLineWrapSize1(tPopupElement* element, t3Vector& vSize)
{
    if (mpMessageText == 0)
        return;
    switch (element->eType) {
    case ePopupStringType_Invalid:
        break;
    case ePopupStringType_Ascii:
        getMessageLineWrapSize(mpMessageText, element->psz, vSize);
        break;
    case ePopupStringType_Unicode:
        getMessageLineWrapSize2(mpMessageText, element->pustr, vSize);
        break;
    case ePopupStringType_ID: {
        unsigned short* str = SSXApp->FELocale->getStringByHash(element->ui);
        if (str) {
            getMessageLineWrapSize2(mpMessageText, str, vSize);
        } else {
            char buf[64];
            sprintf(buf, "String %08x", element->ui);
            getMessageLineWrapSize(mpMessageText, buf, vSize);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getMessageLineWrapSize2__12cScreenPopupP7cUITextPCUsR8t3Vector);
#ifdef SKIP_ASM
// Sets vSize.x to the width of the text's first line that is wider than the widget, up to where it has to be broken; if
// all fit, to the last line's width.
void cScreenPopup::getMessageLineWrapSize2(cUIText* pText, const unsigned short* pString, t3Vector& pvSize)
{
    t3Vector& vSize = pvSize;
    pText->setWrap(true);
    cFont* pFont = pText->getFont();
    if (pFont == 0)
        return;
    int j = 0;
    int length = USTR_length(pString);
    float Pixels = 0.0f;
    bool bFound = false;
    unsigned short* pTempString = new ("UITEXTTEMP", 0x100, 0) unsigned short[length + 1];
    USTR_copy(pTempString, pString);
    t3Vector vScale;
    t3Vector vTextSize;
    pText->getSize(&vTextSize);
    pText->getScale(vScale);
    while (j < length) {
        if (pTempString[j] == gUSTRBackSlash1 && pTempString[j + 1] == gUSTRBackSlash1) {
            Pixels = 0.0f;
            j += 2;
        } else {
            float advance = pFont->charAdvance1(pTempString[j]) * vScale.x;
            Pixels += advance;
            if (vTextSize.x < Pixels) {
                bFound = true;
                vSize.x = Pixels - advance;
                break;
            }
            j++;
        }
    }
    if (!bFound)
        vSize.x = Pixels;
    if (pTempString != 0)
        cMemMan_free(pTempString);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getMessageLineWrapSize__12cScreenPopupP7cUITextPCcR8t3Vector);
#ifdef SKIP_ASM
void cScreenPopup::getMessageLineWrapSize(cUIText* pText, const char* pString, t3Vector& pvSize)
{
    t3Vector& vSize = pvSize;
    pText->setWrap(true);
    cFont* pFont = pText->getFont();
    if (pFont == 0)
        return;
    int length = strlen(pString);
    char* pTempString = new ("getMessageLineWrapSize", 0x100, 0) char[length + 1];
    strcpy(pTempString, pString);
    int j = 0;
    float Pixels = 0.0f;
    bool bFound = false;
    t3Vector vScale;
    t3Vector vTextSize;
    pText->getSize(&vTextSize);
    pText->getScale(vScale);
    while (pTempString[j] != 0) {
        char char1 = pTempString[j];
        char char2 = pTempString[j + 1];
        if (char1 == '\\' && char2 == '\\') {
            Pixels = 0.0f;
            j += 2;
        } else if (char1 == '\r') {
            Pixels = 0.0f;
            j++;
        } else {
            float advance = pFont->charAdvance(pTempString[j]) * vScale.x;
            Pixels += advance;
            if (vTextSize.x < Pixels) {
                bFound = true;
                vSize.x = Pixels - advance;
                break;
            }
            j++;
        }
    }
    if (!bFound)
        vSize.x = Pixels;
    if (pTempString != 0)
        cMemMan_free(pTempString);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getTextBoxWrapSize__12cScreenPopupP13tPopupElementR8t3Vectorfb);
#ifdef SKIP_ASM
// Puts the text into the message widget or the lower one, wrapped, and adds its size to vSize.
void cScreenPopup::getTextBoxWrapSize(tPopupElement* ptElement, t3Vector& vSize, float fExtraHeight, bool bMessage)
{
    cUIText* text;
    if (bMessage)
        text = mpMessageText;
    else
        text = mpPostText;
    if (text == 0)
        return;
    switch (ptElement->eType) {
    case ePopupStringType_Ascii:
        getTextBoxWrapSize2(text, ptElement->psz, vSize);
        break;
    case ePopupStringType_Unicode:
        getTextBoxWrapSize1(text, ptElement->pustr, vSize);
        break;
    case ePopupStringType_ID: {
        unsigned short* str = SSXApp->FELocale->getStringByHash(ptElement->ui);
        if (str) {
            getTextBoxWrapSize1(text, str, vSize);
        } else {
            char buf[64];
            sprintf(buf, "String %08x", ptElement->ui);
            getTextBoxWrapSize2(text, buf, vSize);
            return;
        }
        break;
    }
    case ePopupStringType_Invalid:
        setTextString2(text, ptElement);
        return;
    }
    vSize.y += fExtraHeight;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getTextBoxWrapSize1__12cScreenPopupP7cUITextPCUsR8t3Vector);
#ifdef SKIP_ASM
// Breaks a line that is wider than the widget at its last space.
void cScreenPopup::getTextBoxWrapSize1(cUIText* text, const unsigned short* str, t3Vector& vSize)
{
    text->setWrap(true);
    cFont* font = text->getFont();
    if (font == 0)
        return;
    int lastSpace = -1;
    int length = USTR_length(str);
    float lineWidth = 0.0f;
    int i = 0;
    unsigned short* buf = new ("UITEXTTEMP", 0x100, 0) unsigned short[length + 1];
    USTR_copy(buf, str);
    t3Vector textScale;
    t3Vector textSize;
    text->getSize(&textSize);
    text->getScale(textScale);
    while (i < length) {
        if (buf[i] == gUSTRBackSlash1 && buf[i + 1] == gUSTRBackSlash1) {
            lastSpace = -1;
            lineWidth = 0.0f;
            i += 2;
        } else {
            if (buf[i] == '\r') {
                lineWidth = 0.0f;
                lastSpace = -1;
            } else {
                float advance = font->charAdvance1(buf[i]) * textScale.x;
                if (buf[i] == ' ')
                    lastSpace = i;
                lineWidth += advance;
                if (textSize.x < lineWidth && lastSpace >= 0) {
                    buf[lastSpace] = '\r';
                    i = lastSpace;
                    lineWidth = 0.0f;
                    lastSpace = -1;
                }
            }
            i++;
        }
    }
    getTextBoxSize1(text, buf, vSize);
    text->setUnicodeString(buf);
    if (buf != 0)
        cMemMan_free(buf);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", getTextBoxWrapSize2__12cScreenPopupP7cUITextPCcR8t3Vector);
#ifdef SKIP_ASM
// Retail doesn't wrap ascii text.
void cScreenPopup::getTextBoxWrapSize2(cUIText* text, const char* str, t3Vector& vSize)
{
    getTextBoxSize2(text, str, vSize);
    text->setAsciiString(str);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", increaseBoxSize__12cScreenPopupR8t3VectorR5tRect);
#ifdef SKIP_ASM
// Makes room below for item: the width of the widest, the sum of the heights.
void cScreenPopup::increaseBoxSize(t3Vector& size, tRect& item)
{
    if (size.x < item.W) {
        size.x = item.W;
    }
    size.y += item.H;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", createConfirmationPopup__12cScreenPopupi);
#ifdef SKIP_ASM
// Asks the option's question with "yes" and "no" in a popup in front of this one.
void cScreenPopup::createConfirmationPopup(int option)
{
    cScreenPopup* popup = new ("Confirmation Popup", 0x100, 0) cScreenPopup(mpEngine, this);
    mpConfirmPopup = popup;
    popup->info.meType = ePopupType_2Option;
    popup->info.setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
    popup->info.setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
    t3Vector popupOffset(30.0f, 40.0f, 0.0f);
    popup->info.mvOffset = popupOffset;
    popup->info.miLayerOffset = miLayerOffset + 3;
    popup->info.miDefaultOption = mtConfirmation[option].iDefaultOption;
    popup->info.mtMessage = mtConfirmation[option];
    miActiveConfirmation = option;
    mpScreen->mpState->mpEngine->mStateStack.pushPopup(mpConfirmPopup);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", adjustLayer__12cScreenPopupi);
#ifdef SKIP_ASM
// Moves the whole popup in front of (or behind) what it covers.
void cScreenPopup::adjustLayer(int layerOffset)
{
    cUIThing* widget;
    // Both locals are shared by all the widgets, as if copied by hand: an inline function compiles differently.
    int layer;
#define ADD_LAYER(e) \
    widget = (e); \
    if (widget) { layer = widget->getDrawLayer(); widget->setDrawLayer(layer + layerOffset); }
    ADD_LAYER(mpBackGroundWhite);
    ADD_LAYER(mpBackGroundRed);
    ADD_LAYER(mpBackGroundLarge);
    ADD_LAYER(mpBackGroundLargeOutline);
    ADD_LAYER(mpBackGroundSmall);
    ADD_LAYER(mpBackGroundSmallOutline);
    ADD_LAYER(mpBackGroundShadow);
    ADD_LAYER(mpBackGroundGreyFade);
    ADD_LAYER(mpBackGroundBlack);
    ADD_LAYER(mpMessageText);
    ADD_LAYER(mpTitleText);
    ADD_LAYER(mpPostText);
    ADD_LAYER(mpEnterBox);
    ADD_LAYER(mpStaticBox);
    ADD_LAYER(mpEnterBoxBackground);
    ADD_LAYER(mpScreen->getObjectByHashName(GetHashValue32("ngca")));
    ADD_LAYER(mpScreen->getObjectByHashName(GetHashValue32("xba")));
    ADD_LAYER(mpScreen->getObjectByHashName(GetHashValue32("ps2x")));
    for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
        ADD_LAYER(mpOptions[i]);
    }
#undef ADD_LAYER
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setStatic__12cScreenPopupii);
#ifdef SKIP_ASM
// An option that can't be chosen, in its own colour.
void cScreenPopup::setStatic(int option, int bStatic)
{
    cUIText* text = mpOptions[option];
    if (text != 0) {
        text->setStatic(bStatic);
        text->setUseStaticColour(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getCurrentlySelected__12cScreenPopup);
#ifdef SKIP_ASM
// The option, counted from 0: the menu's first item is the text entry box, there or not.
int cScreenPopup::getCurrentlySelected()
{
    if (mpMenu == 0) {
        return info.miDefaultOption;
    }
    int index = mpMenu->getSelectedIndex();
    if (meType == ePopupType_EntryBox) {
        return index;
    }
    return index - 1;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetMenu__12cScreenPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
int cScreenPopup::onWidgetMenu(cUIMenu* menu, unsigned int msg, unsigned int)
{
    switch (msg) {
    case cUIMenu::kSCROLLCHANGE: {
        int selected = menu->getSelectedIndex();
        for (int i = 0; i < menu->getScrollNum(); i++) {
            cUIThing* widget = (cUIThing*)menu->mList.getByIndex(i);
            if (widget == mpTextBoxPair) {
                widget = mpStaticBox;
            }
            if (i == selected) {
                widget->setColour(mtHighlightedColor);
            } else {
                widget->setColour(mtUnhighlightColor);
            }
        }
        break;
    }
    case cUIMenu::kONOPTION:
    case cUIMenu::kONMISC:
        return cUIMenu::kREPLY_NOTHING;
    case cUIMenu::kONPREVIOUS:
        return mbReceivePrev ? cUIMenu::kREPLY_DEFAULT : cUIMenu::kREPLY_NOTHING;
    case cUIMenu::kONNEXT:
        return mbNoEntryOnNext ? cUIMenu::kREPLY_NOTHING : cUIMenu::kREPLY_DEFAULT;
    }
    return cUIMenu::kREPLY_DEFAULT;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetEvent__12cScreenPopupP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cScreenPopup::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    switch (event) {
    case cUIState::kONNEXT:
        if (meType != ePopupType_NoButton) {
            int handled = 0;
            mbNoEntryOnNext = 0;
            for (int i = 0; i < cPopupInfo::kMaxOptions; i++) {
                if (widget == mpOptions[i]) {
                    if (mtConfirmation[i].eType != ePopupStringType_Invalid) {
                        createConfirmationPopup(i);
                    } else {
                        mpParentState->onPopupEvent(this, i + cUIState::kONSCREENPOPUPOPTION0);
                    }
                    handled = 1;
                    break;
                }
            }
            if (handled) {
                break;
            }
            if (widget != mpTextBoxPair) {
                break;
            }
            mpKeyboard = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, kAllControllers);
            mpKeyboard->setMaxCharacters(miMaxChars);
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(mpKeyboard);
            if (mpStaticBox != 0) {
                setTextString(mszStaticText, mpStaticBox);
            }
        } else {
            mbNoEntryOnNext = 1;
        }
        break;
    case cUIState::kONPREV:
        if (mbReceivePrev != 0) {
            mpParentState->onPopupEvent(this, cUIState::kONSCREENPOPUPPREV);
        }
        break;
    case cUIState::kONOPTION:
    case cUIState::kONMISC:
        break;
    case cUIState::kONKEYBOARDEND:
        mszInputText = mpKeyboard->mszEditString;
        if (mpEnterBox != 0 && mszInputText.getData()->DataLength != 0) {
            checkAndFixTextEntry(mpEnterBox, mszInputText.Str);
        }
        break;
    default:
        mpParentState->onWidgetEvent(widget, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", hideWidgetSafe__12cScreenPopupP8cUIThing);
#ifdef SKIP_ASM
void cScreenPopup::hideWidgetSafe(cUIThing* widget)
{
    if (widget != 0) {
        widget->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", showWidgetSafe__12cScreenPopupP8cUIThing);
#ifdef SKIP_ASM
void cScreenPopup::showWidgetSafe(cUIThing* widget)
{
    if (widget != 0) {
        widget->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleEvent__12cScreenPopupiPv);
#ifdef SKIP_ASM
int cScreenPopup::handleEvent(int msg, void* pParam)
{
    return mpParentState->handleEvent(msg, pParam);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onUpdate__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::onUpdate()
{
    if (mbPassUpdate != 0) {
        mpParentState->onUpdate();
    }
    cUIState::onUpdate();
}
#endif


//100%
INCLUDE_ASM("fe/fepopup", onRender2D__12cScreenPopup);
#ifdef SKIP_ASM
void cScreenPopup::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onPopupEvent__12cScreenPopupP8cUIStateUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The keyboard and the "are you sure?" popup answer here; the option taken goes on to the parent once the question is
// gone.
void cScreenPopup::onPopupEvent(cUIState* child, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONPOPUPCREATE:
        if (child == mpKeyboard) {
            mpKeyboard->setInputText(mszInputText.Str);
            mpKeyboard->setStatic2(mszStaticText.Str);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION0:
        mpEngine->mStateStack.pop(1);
        miConfimationReturnCode = miActiveConfirmation + cUIState::kONSCREENPOPUPOPTION0;
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        miConfimationReturnCode = kNoConfirmationResult;
        mpEngine->mStateStack.pop(1);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
    case cUIState::kONSCREENPOPUPOPTION3:
    case cUIState::kONSCREENPOPUPOPTION4:
        mpEngine->mStateStack.pop(1);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (child == mpKeyboard) {
            mpKeyboard = 0;
        }
        if (child == mpConfirmPopup) {
            mpConfirmPopup = 0;
            if (miConfimationReturnCode != kNoConfirmationResult) {
                mpParentState->onPopupEvent(this, miConfimationReturnCode);
            }
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", checkAndFixTextEntry__12cScreenPopupP7cUITextPCc);
#ifdef SKIP_ASM
// Shows the entered text, cut and with "..." if it is wider than the box.
void cScreenPopup::checkAndFixTextEntry(cUIText* text, const char* str)
{
    int cut = 0;
    t3Vector scale = text->mScale;
    t3Vector boxSize;
    tRect textSize;
    tRect dotsSize;
    text->getSize(&boxSize);
    text->getFont()->setScale(scale.x, scale.y);
    char* buf = new ("checkAndFixTextEntry", 0x100, 0) char[miMaxChars + 4];
    int last = (int)strlen(str) - 1;
    strcpy(buf, str);
    const char* dots = "...";
    text->getFont()->textExtent(dots, &dotsSize, 0);
    text->getFont()->textExtent(buf, &textSize, 0);
    while (boxSize.x - dotsSize.W - 1.0f < textSize.W) {
        cut = 1;
        buf[last] = 0;
        last--;
        text->getFont()->textExtent(buf, &textSize, 0);
    }
    if (cut) {
        strcat(buf, dots);
        text->setAsciiString(buf);
    } else {
        text->setAsciiString(str);
    }
    if (buf != 0)
        cMemMan_free(buf);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", clear__13cBuyPopupInfo);
#ifdef SKIP_ASM
void cBuyPopupInfo::clear()
{
    MEM_fill(&mItemType, 0, sizeof(mItemType));
    MEM_fill(&mItemName, 0, sizeof(mItemName));
    MEM_fill(&mQuestion, 0, sizeof(mQuestion));
    mCost = 0;
    mMoney = 0;
    mCreditsLeft = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuySongByCredit__13cBuyPopupInfoPCci);
#ifdef SKIP_ASM
void cBuyPopupInfo::initBuySongByCredit(const char* songName, int credit)
{
    mItemType.setID(GetHashValue32("kT_OVRSong"));
    mItemName.setAscii(songName);
    mQuestion.setID(GetHashValue32("kT_OVRCMNBuySongCredit"));
    mCreditsLeft = credit;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuySong__13cBuyPopupInfoPCcii);
#ifdef SKIP_ASM
void cBuyPopupInfo::initBuySong(const char* songName, int cost, int money)
{
    mItemType.setID(GetHashValue32("kT_OVRSong"));
    mItemName.setAscii(songName);
    mQuestion.setID(GetHashValue32("kT_16BuyMusicTrack"));
    mCost = cost;
    mCreditsLeft = -1;
    mMoney = money;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuyReward__13cBuyPopupInfoiPCcii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cBuyPopupInfo::initBuyReward(int rewardType, const char* rewardName, int cost, int money)
{
    mItemName.setAscii(rewardName);
    mQuestion.setID(GetHashValue32("kT_OVRCMNBuyItem"));
    mCreditsLeft = -1;
    mCost = cost;
    mMoney = money;
    switch (rewardType) {
    case kRewardPoster:
        mItemType.setID(GetHashValue32("kT_OVRCMNPosterColon"));
        break;
    case kRewardCard:
        mItemType.setID(GetHashValue32("kT_OVRCMNCardColon"));
        break;
    case kRewardArt:
        mItemType.setID(GetHashValue32("kT_OVRCMNArtColon"));
        break;
    case kRewardVideo:
        mItemType.setID(GetHashValue32("kT_OVRCMNVideoColon"));
        break;
    case kRewardToy:
        mItemType.setID(GetHashValue32("kT_OVRCMNToyColon"));
        break;
    case kRewardCheatChar:
        mItemType.setID(GetHashValue32("kT_OVRCMNCheatCharColon"));
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuyBolt__13cBuyPopupInfoPCcii);
#ifdef SKIP_ASM
void cBuyPopupInfo::initBuyBolt(const char* boltName, int cost, int money)
{
    mItemType.setID(GetHashValue32("kT_CMNItemColon"));
    mItemName.setAscii(boltName);
    mQuestion.setID(GetHashValue32("kT_OVRCMNBuyItem"));
    mCost = cost;
    mCreditsLeft = -1;
    mMoney = money;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", __16cUIStateBuyPopupP9cUIEngineP8cUIStateSc);
#ifdef SKIP_ASM
cUIStateBuyPopup::cUIStateBuyPopup(cUIEngine* engine, cUIState* owner, signed char userNum) : cFEState(engine, owner)
{
    mInfo.clear();
    mUserNum = userNum;
    mHashName = kStateID;
    if (mpEngine->mpCustom != 0) {
        mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(userNum);
    }
    mInfo.clear();
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onCreateScreen__16cUIStateBuyPopup);
#ifdef SKIP_ASM
void cUIStateBuyPopup::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("139buy_popup"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetCreate__16cUIStateBuyPopupP8cUIThing);
#ifdef SKIP_ASM
// Songs can be bought with credits instead of money: then the credits left stand in the place of the cost and the cash.
void cUIStateBuyPopup::onWidgetCreate(cUIThing* widget)
{
    cUIText* text = (cUIText*)widget;
    int name = widget->getHashName();
    if (name == GetHashValue32("item type")) {
        int type = mInfo.mItemType.eType;
        if (type == ePopupStringType_Ascii)
            text->setAsciiString(mInfo.mItemType.psz);
        else if (type == ePopupStringType_Unicode)
            text->setUnicodeString(mInfo.mItemType.pustr);
        else if (type == ePopupStringType_ID)
            text->setUnicodeStringByID(mInfo.mItemType.ui);
    } else if (name == GetHashValue32("item name")) {
        int type = mInfo.mItemName.eType;
        if (type == ePopupStringType_Ascii)
            text->setAsciiString(mInfo.mItemName.psz);
        else if (type == ePopupStringType_Unicode)
            text->setUnicodeString(mInfo.mItemName.pustr);
        else if (type == ePopupStringType_ID)
            text->setUnicodeStringByID(mInfo.mItemName.ui);
    } else if (name == GetHashValue32("question")) {
        int type = mInfo.mQuestion.eType;
        if (type == ePopupStringType_Ascii)
            text->setAsciiString(mInfo.mQuestion.psz);
        else if (type == ePopupStringType_Unicode)
            text->setUnicodeString(mInfo.mQuestion.pustr);
        else if (type == ePopupStringType_ID)
            text->setUnicodeStringByID(mInfo.mQuestion.ui);
    } else if (name == GetHashValue32("cost_answer")) {
        if (mInfo.mCreditsLeft <= 0)
            text->setAsciiString(getDollarString(mInfo.mCost));
    } else if (name == GetHashValue32("you have_answer")) {
        if (mInfo.mCreditsLeft <= 0)
            text->setAsciiString(getDollarString(mInfo.mMoney));
    } else if (name == GetHashValue32("credits remain")) {
        if (mInfo.mCreditsLeft > 0) {
            char buf[16];
            sprintf(buf, "%d", mInfo.mCreditsLeft);
            text->setAsciiString(buf);
        }
    } else if (name == GetHashValue32("group credit")) {
        if (mInfo.mCreditsLeft <= 0)
            widget->setVisible(0);
    } else if (name == GetHashValue32("group cash")) {
        if (mInfo.mCreditsLeft > 0)
            widget->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetMenu__16cUIStateBuyPopupP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cUIStateBuyPopup::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    // only the menu's own "previous", "option" and "misc" (a plain test for the three keys compiles differently)
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key < cUIMenu::kONMISC + 1) {
        if (key < cUIMenu::kONPREVIOUS) {
            reply = cUIMenu::kREPLY_DEFAULT;
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetEvent__16cUIStateBuyPopupP8cUIThingUi);
#ifdef SKIP_ASM
void cUIStateBuyPopup::onWidgetEvent(cUIThing* widget, unsigned int event)
{
    if (widget != 0) {
        if (event == cUIState::kONNEXT) {
            if (widget->getHashName() == GetHashValue32("yes")) {
                mbAccept = 1;
            } else {
                mbAccept = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuyTrick__16cUIStateBuyPopupPCcii);
#ifdef SKIP_ASM
void cUIStateBuyPopup::initBuyTrick(const char* trickName, int cost, int money)
{
    mInfo.mCost = cost;
    mInfo.mMoney = money;
    mInfo.mItemName.setAscii(trickName);
    mInfo.mItemType.setID(GetHashValue32("kT_OVRCMNUbertrick"));
    mInfo.mQuestion.setID(GetHashValue32("kT_OVRCMNBuyThisUber"));
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", initBuyAttributes__16cUIStateBuyPopupPCcii);
#ifdef SKIP_ASM
void cUIStateBuyPopup::initBuyAttributes(const char*, int cost, int money)
{
    mInfo.mItemName.setAscii("");
    mInfo.mCost = cost;
    mInfo.mMoney = money;
    mInfo.mItemType.setID(GetHashValue32("kT_OVRCMNBuyAttributesColon"));
    mInfo.mQuestion.setAscii("");
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", __14cKeyboardPopupP9cUIEngineP8cUIStateiUc);
#ifdef SKIP_ASM
cKeyboardPopup::cKeyboardPopup(cUIEngine* engine, cUIState* owner, int Password, unsigned char CtrlBits)
    : cUIState(engine, owner)
{
    mCtrlBits = CtrlBits;
    mbPassword = Password;
    mbSetInputText = 0;
    mbTransistionDone = 0;
    mbPopOnEnd = 1;
    miMinCharacters = 0;
    mbShiftOn = false;
    mbCapsOn = 1;
    mszEditString[0] = 0;
    miCursorPos = 0;
    miViewableStartIndex = 0;
    miViewableEndIndex = 0;
    mbClearOnFirst = 0;
    mbDisableForFirst = 0;
    miMaxCharacters = kMaxTextLength;
    miCurrentKey = eKeyboard_Q;
    mszStatic.Reset();
    cUsbKeyboard* usbKeyboard = Keyboard;
    meSkipState = eKeyStateType_Both;
    miLastKey = eKeyboard_A;
    meType = eKeyboardType_Compact;
    mpustrStatic = 0;
    muiStatic = 0;
    meLastDirection = eMovementDirection_Up;
    mbReferEventsToParent = 0;
    mpBackCompact = 0;
    mpBackRegular = 0;
    mpBackExpand = 0;
    if (usbKeyboard != 0)
        mbCapsOn = (usbKeyboard->mSlots[0].mFlags >> 1) & 1;
    fillSelectableKeys();
    mbCallParentsUpdate = 0;
    mbAcceptText = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", _$_14cKeyboardPopup);
#ifdef SKIP_ASM
cKeyboardPopup::~cKeyboardPopup()
{
    if (mpustrStatic != 0) {
        cMemMan_free(mpustrStatic);
        mpustrStatic = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onCreateScreen__14cKeyboardPopup);
#ifdef SKIP_ASM
void cKeyboardPopup::onCreateScreen()
{
    cUIScreen* screen = (cUIScreen*)getEngine()->addScreenByHashName(this, GetHashValue32("Fullkeyboard"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onUpdate__14cKeyboardPopup);
#ifdef SKIP_ASM
// Goes away by itself when an online race starts.
void cKeyboardPopup::onUpdate()
{
    cUIState::onUpdate();
    PC_HOOK(keyboard_update, this);
    if (cGameComm_mGameComm != 0 && cGameComm_mGameComm->mOverlayTimeout == 0 && SSXApp->Game != 0) {
        mpEngine->mStateStack.pop(1);
    }
    if (mbCallParentsUpdate != 0) {
        if (mpParentState != 0) {
            mpParentState->onUpdate();
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetEvent__14cKeyboardPopupP8cUIThingUi);
#ifdef SKIP_ASM
void cKeyboardPopup::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    switch (Event) {
    case cUIState::kONNEXT:
    case cUIState::kONPREV:
        mpEngine->mStateStack.pop(1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onWidgetCreate__14cKeyboardPopupP8cUIThing);
#ifdef SKIP_ASM
static inline bool isInNetMenus()
{
    return cFEStateNet::fePath == 1;
}

void cKeyboardPopup::onWidgetCreate(cUIThing* widget)
{
    if (widget->getHashName() == GetHashValue32("HelpGroup")) {
        // the help key works in the online menus only (onInputBegin)
        widget->setVisible(0);
        if (isInNetMenus()) {
            widget->setVisible(1);
        }
        if (SSXApp->Game != 0) {
            widget->setVisible(0);
        }
    } else if (widget->getHashName() == GetHashValue32("back_com")) {
        mpBackCompact = (cUIVector*)widget;
    } else if (widget->getHashName() == GetHashValue32("back_exp")) {
        mpBackExpand = (cUIVector*)widget;
    } else if (widget->getHashName() == GetHashValue32("back_reg")) {
        mpBackRegular = (cUIVector*)widget;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleEvent__14cKeyboardPopupiPv);
#ifdef SKIP_ASM
int cKeyboardPopup::handleEvent(int msg, void* pParam)
{
    if (mbReferEventsToParent != 0) {
        if (mpParentState != 0) {
            return mpParentState->handleEvent(msg, pParam);
        }
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setInputText__14cKeyboardPopupPCc);
#ifdef SKIP_ASM
void cKeyboardPopup::setInputText(const char* str)
{
    int on = 1;
    mbSetInputText = on;
    strcpy(mszEditString, str);
    miCursorPos = strlen(mszEditString);
    miViewableStartIndex = 0;
    miViewableEndIndex = strlen(mszEditString);
    if (mbDisableForFirst != 0) {
        setIncludeKey(eKeyboard_SPACE, strlen(mszEditString) ? on : 0, eKeyStateType_Both);
    }
    if ((int)strlen(mszEditString) < miMinCharacters) {
        setIncludeKey(eKeyboard_ENTER, 0, eKeyStateType_Both);
    } else {
        setIncludeKey(eKeyboard_ENTER, 1, eKeyStateType_Both);
    }
    redrawScreen();
    if (mbTransistionDone != 0) {
        updateEdit(false);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", kbMoveLeft__14cKeyboardPopupb);
#ifdef SKIP_ASM
// The four moves work alike. A move straight back from the last one returns to the key it came from. Otherwise it goes
// to the next key of the row or column, round at the edge, over the places without a key ('*' in m_KeyValues) and over
// the keys that can't be chosen (by calling itself with false).
void cKeyboardPopup::kbMoveLeft(bool bControllerInput)
{
    bool capsOn = mbCapsOn != 0;
    int bUpper;
    if (mbShiftOn) {
        bUpper = capsOn;
        bUpper = !bUpper;
    } else {
        bUpper = capsOn != 0;
    }
    int key = miCurrentKey;
    int lastKey = miLastKey;
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    int lastDirection = meLastDirection;
    if (bControllerInput) {
        miLastKey = key;
        meLastDirection = eMovementDirection_Left;
        if (lastDirection == eMovementDirection_Right) {
            miCurrentKey = lastKey;
            return;
        }
    }
    int curKey = miCurrentKey;
    // the first key of each row
    if (curKey == eKeyboard_ESC || curKey == eKeyboard_TILDA || curKey == eKeyboard_TAB || curKey == eKeyboard_CAPS
        || curKey == eKeyboard_LSHIFT || curKey == eKeyboard_CLEAR)
        miCurrentKey += kKeysPerRow - 1;
    else
        miCurrentKey = curKey - 1;
    while (m_KeyValues[miCurrentKey] == '*')
        miCurrentKey -= 1;
    int inOtherCase;
    if (allowSelection(miCurrentKey, &inOtherCase)) {
        meSkipState = eKeyStateType_Both;
    } else {
        kbMoveLeft(false);
        if (inOtherCase)
            meSkipState = bUpper == 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", kbMoveRight__14cKeyboardPopupb);
#ifdef SKIP_ASM
void cKeyboardPopup::kbMoveRight(bool bControllerInput)
{
    bool capsOn = mbCapsOn != 0;
    int bUpper;
    if (mbShiftOn) {
        bUpper = capsOn;
        bUpper = !bUpper;
    } else {
        bUpper = capsOn != 0;
    }
    int key = miCurrentKey;
    int lastKey = miLastKey;
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    int lastDirection = meLastDirection;
    if (bControllerInput) {
        miLastKey = key;
        meLastDirection = eMovementDirection_Right;
        if (lastDirection == eMovementDirection_Left) {
            int skipState = meSkipState;
            if (skipState == eKeyStateType_Both || (bUpper && skipState == eKeyStateType_Reg)
                || (!bUpper && skipState == eKeyStateType_Reg)) {
                if (allowSelection(lastKey, 0)) {
                    // the registers come out right only with this do/while around the two lines
                    do {
                        miCurrentKey = lastKey;
                        return;
                    } while (0);
                }
            }
        }
    }
    int curKey = miCurrentKey;
    // the last key of each row
    if (curKey == eKeyboard_Q10 || curKey == eKeyboard_BACKSPACE || curKey == eKeyboard_BACKSLASH
        || curKey == eKeyboard_ENTER || curKey == eKeyboard_UARROW || curKey == eKeyboard_RARROW)
        miCurrentKey -= kKeysPerRow - 1;
    else
        miCurrentKey = curKey + 1;
    while (m_KeyValues[miCurrentKey] == '*')
        miCurrentKey += 1;
    int inOtherCase;
    if (allowSelection(miCurrentKey, &inOtherCase)) {
        meSkipState = eKeyStateType_Both;
    } else {
        kbMoveRight(false);
        if (inOtherCase)
            meSkipState = bUpper == 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", kbMoveUp__14cKeyboardPopupb);
#ifdef SKIP_ASM
// Wide keys and the bottom row have their own rules: the handleMovement functions, which return true if they moved.
void cKeyboardPopup::kbMoveUp(bool bControllerInput)
{
    bool capsOn = mbCapsOn != 0;
    int bUpper;
    if (mbShiftOn) {
        bUpper = capsOn;
        bUpper = !bUpper;
    } else {
        bUpper = capsOn != 0;
    }
    int key = miCurrentKey;
    int lastKey = miLastKey;
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    int lastDirection = meLastDirection;
    if (bControllerInput) {
        miLastKey = key;
        meLastDirection = eMovementDirection_Up;
        if (lastDirection == eMovementDirection_Down) {
            int skipState = meSkipState;
            if (skipState == eKeyStateType_Both || (bUpper && skipState == eKeyStateType_Reg)
                || (!bUpper && skipState == eKeyStateType_Reg)) {
                if (allowSelection(lastKey, 0)) {
                    miCurrentKey = lastKey;
                    return;
                }
            }
        }
    }
    unsigned int curKey = miCurrentKey;
    if (curKey >= eKeyboard_CLEAR && curKey <= eKeyboard_RARROW) {
        if (handleMovementUpFromLast(bUpper))
            return;
        curKey = miCurrentKey;
    } else if (curKey >= eKeyboard_TILDA && curKey <= eKeyboard_BACKSPACE) {
        if (handleMovementUpFromNumberRow(bUpper))
            return;
        curKey = miCurrentKey;
    } else if (curKey < eKeyboard_TILDA) {
        if (handleMovementUpFromQuickKeyRow(bUpper))
            return;
        curKey = miCurrentKey;
    }
    if (curKey < eKeyboard_TILDA)
        miCurrentKey = curKey + eKeyboard_CLEAR;
    else
        miCurrentKey -= kKeysPerRow;
    while (m_KeyValues[miCurrentKey] == '*')
        miCurrentKey -= 1;
    int inOtherCase;
    if (allowSelection(miCurrentKey, &inOtherCase)) {
        meSkipState = eKeyStateType_Both;
    } else {
        kbMoveUp(false);
        if (inOtherCase)
            meSkipState = bUpper == 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", kbMoveDown__14cKeyboardPopupb);
#ifdef SKIP_ASM
void cKeyboardPopup::kbMoveDown(bool bControllerInput)
{
    bool capsOn = mbCapsOn != 0;
    int bUpper;
    if (mbShiftOn) {
        bUpper = capsOn;
        bUpper = !bUpper;
    } else {
        bUpper = capsOn != 0;
    }
    int key = miCurrentKey;
    int lastKey = miLastKey;
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    int lastDirection = meLastDirection;
    if (bControllerInput) {
        miLastKey = key;
        meLastDirection = eMovementDirection_Down;
        if (lastDirection == eMovementDirection_Up) {
            int skipState = meSkipState;
            if (skipState == eKeyStateType_Both || (bUpper && skipState == eKeyStateType_Reg)
                || (!bUpper && skipState == eKeyStateType_Reg)) {
                if (allowSelection(lastKey, 0)) {
                    miCurrentKey = lastKey;
                    return;
                }
            }
        }
    }
    unsigned int curKey = miCurrentKey;
    if (curKey >= eKeyboard_LSHIFT && curKey <= eKeyboard_UARROW) {
        if (handleMovementDownToLast(bUpper))
            return;
    } else if (curKey >= eKeyboard_CLEAR && curKey <= eKeyboard_RARROW) {
        if (handleMovementDownFromLast(bUpper))
            return;
    } else if (curKey < eKeyboard_TILDA) {
        if (handleMovementDownFromQuickKeyRow(bUpper))
            return;
    }
    unsigned int updatedKey = miCurrentKey;
    if (updatedKey >= eKeyboard_CLEAR && updatedKey <= eKeyboard_RARROW)
        miCurrentKey = updatedKey - eKeyboard_CLEAR;
    else
        miCurrentKey = updatedKey + kKeysPerRow;
    while (m_KeyValues[miCurrentKey] == '*')
        miCurrentKey += 1;
    int inOtherCase;
    if (allowSelection(miCurrentKey, &inOtherCase)) {
        meSkipState = eKeyStateType_Both;
    } else {
        kbMoveDown(false);
        if (inOtherCase)
            meSkipState = bUpper == 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementUpFromQuickKeyRow__14cKeyboardPopupi);
#ifdef SKIP_ASM
// Each picks the key that lies nearest on the screen. If that one can't be chosen, a search goes on row by row from
// the key the move started on.
bool cKeyboardPopup::handleMovementUpFromQuickKeyRow(int bUpper)
{
    int inOtherCase;
    int key = miCurrentKey;
    if (key >= eKeyboard_Q2 && key <= eKeyboard_Q5) {
        if (allowSelection(eKeyboard_SPACE, &inOtherCase)) {
            miCurrentKey = eKeyboard_SPACE;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    } else if (key >= eKeyboard_Q6 && key <= eKeyboard_Q7) {
        if (allowSelection(eKeyboard_LARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_LARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    } else if (key >= eKeyboard_Q8 && key <= eKeyboard_Q9) {
        if (allowSelection(eKeyboard_DARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_DARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementDownFromQuickKeyRow__14cKeyboardPopupi);
#ifdef SKIP_ASM
bool cKeyboardPopup::handleMovementDownFromQuickKeyRow(int bUpper)
{
    int inOtherCase;
    int key = miCurrentKey;
    if (key == eKeyboard_Q1) {
        if (allowSelection(eKeyboard_2, &inOtherCase)) {
            miCurrentKey = eKeyboard_2;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            moveDownRows();
        }
        return true;
    } else if (key == eKeyboard_Q2) {
        if (allowSelection(eKeyboard_4, &inOtherCase)) {
            miCurrentKey = eKeyboard_4;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            moveDownRows();
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementDownFromLast__14cKeyboardPopupi);
#ifdef SKIP_ASM
bool cKeyboardPopup::handleMovementDownFromLast(int bUpper)
{
    int inOtherCase;
    int inOtherCaseToo;
    int key = miCurrentKey;
    if (key == eKeyboard_LARROW) {
        if (allowSelection(eKeyboard_ESC, &inOtherCase)) {
            miCurrentKey = eKeyboard_Q6;
        } else if (allowSelection(eKeyboard_9, &inOtherCase)) {
            miCurrentKey = eKeyboard_9;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToTop();
        }
        return true;
    } else if (key == eKeyboard_SPACE) {
        if (allowSelection(eKeyboard_5, &inOtherCaseToo)) {
            miCurrentKey = eKeyboard_5;
        } else {
            if (inOtherCaseToo)
                meSkipState = bUpper == 0;
            skipRowToTop();
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementUpFromNumberRow__14cKeyboardPopupi);
#ifdef SKIP_ASM
bool cKeyboardPopup::handleMovementUpFromNumberRow(int bUpper)
{
    int inOtherCase;
    int allowed = allowSelection(eKeyboard_ESC, 0);
    int key = miCurrentKey;
    if (allowed) {
        if (key >= eKeyboard_2 && key <= eKeyboard_3) {
            miCurrentKey = eKeyboard_Q1;
            return true;
        } else if (key == eKeyboard_4) {
            miCurrentKey = eKeyboard_Q2;
            return true;
        }
        return false;
    }
    if (key >= eKeyboard_1 && key <= eKeyboard_8) {
        if (allowSelection(eKeyboard_SPACE, &inOtherCase)) {
            miCurrentKey = eKeyboard_SPACE;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            if (miCurrentKey == eKeyboard_6) {
                skipRowToBottom(eKeyboard_N);
            } else {
                skipRowToBottom(kSearchFromCursor);
            }
        }
        return true;
    } else if (key == eKeyboard_9) {
        if (allowSelection(eKeyboard_LARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_LARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    } else if (key == eKeyboard_EQUALS) {
        if (allowSelection(eKeyboard_RARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_RARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    } else if (key >= eKeyboard_0 && key <= eKeyboard_MINUS) {
        if (allowSelection(eKeyboard_DARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_DARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToBottom(kSearchFromCursor);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementUpFromLast__14cKeyboardPopupi);
#ifdef SKIP_ASM
bool cKeyboardPopup::handleMovementUpFromLast(int bUpper)
{
    int inOtherCase;
    int key = miCurrentKey;
    if (key == eKeyboard_LARROW) {
        if (allowSelection(eKeyboard_FORWARDSLASH, &inOtherCase)) {
            miCurrentKey = eKeyboard_FORWARDSLASH;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            moveUpRows();
        }
        return true;
    } else if (key == eKeyboard_DARROW) {
        if (allowSelection(eKeyboard_FORWARDSLASH, &inOtherCase)) {
            miCurrentKey = eKeyboard_FORWARDSLASH;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            moveUpRows();
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleMovementDownToLast__14cKeyboardPopupi);
#ifdef SKIP_ASM
bool cKeyboardPopup::handleMovementDownToLast(int bUpper)
{
    int inOtherCase;
    int key = miCurrentKey;
    if (key == eKeyboard_Z) {
        if (allowSelection(eKeyboard_SPACE, &inOtherCase)) {
            miCurrentKey = eKeyboard_SPACE;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToTop();
        }
        return true;
    } else if (key >= eKeyboard_X && key <= eKeyboard_PERIOD) {
        if (allowSelection(eKeyboard_SPACE, &inOtherCase)) {
            miCurrentKey = eKeyboard_SPACE;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToTop();
        }
        return true;
    } else if (key == eKeyboard_FORWARDSLASH) {
        if (allowSelection(eKeyboard_LARROW, &inOtherCase)) {
            miCurrentKey = eKeyboard_LARROW;
        } else {
            if (inOtherCase)
                meSkipState = bUpper == 0;
            skipRowToTop();
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", skipRowToTop__14cKeyboardPopup);
#ifdef SKIP_ASM
// The highest key in this column that can be chosen, for a move down from the bottom rows.
void cKeyboardPopup::skipRowToTop()
{
    int key = miCurrentKey - 4 * kKeysPerRow;
    while (!allowSelection(key, 0)) {
        key += kKeysPerRow;
    }
    miCurrentKey = key;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", skipRowToBottom__14cKeyboardPopupi);
#ifdef SKIP_ASM
// The lowest one, looking up from the bottom row or from start.
void cKeyboardPopup::skipRowToBottom(int start)
{
    int key;
    if (start == kSearchFromCursor) {
        key = miCurrentKey + 4 * kKeysPerRow;
    } else {
        key = start;
    }
    while (!allowSelection(key, 0)) {
        key -= kKeysPerRow;
    }
    miCurrentKey = key;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", moveUpRows__14cKeyboardPopup);
#ifdef SKIP_ASM
void cKeyboardPopup::moveUpRows()
{
    int key = miCurrentKey - kKeysPerRow;
    while (!allowSelection(key, 0)) {
        key -= kKeysPerRow;
    }
    miCurrentKey = key;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", moveDownRows__14cKeyboardPopup);
#ifdef SKIP_ASM
void cKeyboardPopup::moveDownRows()
{
    int key = miCurrentKey + kKeysPerRow;
    while (!allowSelection(key, 0)) {
        key += kKeysPerRow;
    }
    miCurrentKey = key;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", pressKey__14cKeyboardPopupb);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// Does what the selected key does; with alreadyTyped the character came from a USB keyboard and is in the text already.
void cKeyboardPopup::pressKey(bool alreadyTyped)
{
    int cleared = 0;
    int dropFromRight;
    if (mbClearOnFirst != 0) {
        int key = miCurrentKey;
        if (key != eKeyboard_ENTER && key != eKeyboard_CLEAR) {
            mbClearOnFirst = 0;
            miCurrentKey = eKeyboard_CLEAR;
            pressKey(false);
            cleared = 1;
            miCurrentKey = key;
        }
    }
    dropFromRight = 0;
    if (!alreadyTyped && allowSelection(miCurrentKey, 0) != 0) {
        switch (miCurrentKey) {
        case eKeyboard_BACKSPACE: {
            int length = strlen(mszEditString);
            if (miCursorPos != length) {
                if (miCursorPos == 0)
                    break;
                if (miCursorPos > 0)
                    miCursorPos--;
                strcpy(&mszEditString[miCursorPos], &mszEditString[miCursorPos + 1]);
                if (miViewableStartIndex == miCursorPos + 1) {
                    miViewableStartIndex = miCursorPos;
                    dropFromRight = 1;
                }
                if (strlen(mszEditString) < (unsigned int)miViewableEndIndex)
                    miViewableEndIndex = strlen(mszEditString);
            } else if (miViewableStartIndex == miCursorPos) {
                miViewableStartIndex = 0;
            } else {
                if (miCursorPos > 0)
                    miCursorPos--;
                mszEditString[miCursorPos] = 0;
                miViewableEndIndex = miCursorPos;
            }
            break;
        }
        case eKeyboard_TAB:
        case eKeyboard_UARROW:
        case eKeyboard_DARROW:
            break;
        case eKeyboard_CAPS:
            mbCapsOn ^= 1;
            redrawScreen();
            break;
        case eKeyboard_LSHIFT:
            mbShiftOn = !mbShiftOn;
            redrawScreen();
            break;
        case eKeyboard_CLEAR:
            memset(mszEditString, 0, sizeof(mszEditString));
            mszEditString[0] = 0;
            miCursorPos = 0;
            miViewableEndIndex = 0;
            miViewableStartIndex = 0;
            break;
        case eKeyboard_LARROW:
            if (miCursorPos == miViewableStartIndex) {
                if (miCursorPos != 0)
                    miViewableStartIndex = miCursorPos - 1;
                dropFromRight = 1;
            }
            if (miCursorPos > 0)
                miCursorPos--;
            break;
        case eKeyboard_RARROW: {
            int length = strlen(mszEditString);
            if (miCursorPos != length) {
                if (miCursorPos < miMaxCharacters - 1)
                    miCursorPos++;
                if (miViewableEndIndex == miCursorPos)
                    miViewableEndIndex++;
            }
            break;
        }
        case eKeyboard_ENTER:
            if (mbPopOnEnd != 0)
                mpEngine->mStateStack.pop(1);
            mbAcceptText = 1;
            mpParentState->onWidgetEvent(0, cUIState::kONKEYBOARDEND);
            break;
        case eKeyboard_SPACE:
            if (allowSelection(eKeyboard_SPACE, 0) != 0)
                AddCharacterEdit();
            break;
        case eKeyboard_ESC:
            mpEngine->mStateStack.pop(1);
            mpParentState->onWidgetEvent(0, cUIState::kONKEYBOARDCANCEL);
            break;
        case eKeyboard_Q1:
        case eKeyboard_Q2:
        case eKeyboard_Q3:
        case eKeyboard_Q4:
        case eKeyboard_Q5:
        case eKeyboard_Q6:
        case eKeyboard_Q7:
        case eKeyboard_Q8:
        case eKeyboard_Q9:
        case eKeyboard_Q10:
            handleQuickKeyPress(miCurrentKey - eKeyboard_Q1);
            break;
        default:
            AddCharacterEdit();
            break;
        }
    }
    // shift holds for one key
    if (miCurrentKey != eKeyboard_LSHIFT && mbShiftOn) {
        mbShiftOn = !mbShiftOn;
        redrawScreen();
    }
    updateEdit(dropFromRight);
    if (mbDisableForFirst != 0)
        setIncludeKey(eKeyboard_SPACE, (int)strlen(mszEditString) != 0, eKeyStateType_Both);
    if ((int)strlen(mszEditString) < miMinCharacters)
        setIncludeKey(eKeyboard_ENTER, 0, eKeyStateType_Both);
    else
        setIncludeKey(eKeyboard_ENTER, 1, eKeyStateType_Both);
    redrawScreen();
    if (cleared) {
        char name[32];
        getObjName(eKeyboard_CLEAR, name, true);
        cUIThing* clearKey = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (clearKey != 0) {
            clearKey->setColour(tARGB(0.3f, 0.0f, 0.0f, 0.0f));
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", AddAsciiEdit__14cKeyboardPopupc);
#ifdef SKIP_ASM
// Writes over the character under the cursor; at the end of the text it makes it longer, up to the last place, where
// each character replaces the one before.
void cKeyboardPopup::AddAsciiEdit(char value)
{
    int length = strlen(mszEditString);
    int cursorPos = miCursorPos;
    mszEditString[cursorPos] = value;
    if (cursorPos == length) {
        if (miCursorPos == miMaxCharacters - 1) {
            mszEditString[miMaxCharacters] = 0;
            miViewableEndIndex = miCursorPos + 1;
        } else {
            if (miCursorPos < miMaxCharacters - 1) {
                miCursorPos++;
            }
            mszEditString[miCursorPos] = 0;
            miViewableEndIndex++;
        }
    } else {
        if (miCursorPos < miMaxCharacters - 1) {
            miCursorPos++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", updateToAscii__14cKeyboardPopupi);
#ifdef SKIP_ASM
// Selects the key that writes this character. '*' and a pair of '@' in the tables aren't characters.
bool cKeyboardPopup::updateToAscii(int value)
{
    char asciiChar = value;
    if (asciiChar == '`') {
        miCurrentKey = eKeyboard_TILDA;
        return true;
    }
    for (int i = 0; i < eKeyboard_Count; i++) {
        if ((m_KeyValues[i] == asciiChar || m_AltValues[i] == asciiChar) && m_KeyValues[i] != '*'
            && (m_KeyValues[i] != '@' || m_AltValues[i] != m_KeyValues[i])) {
            if (allowSelection(i, 0)) {
                miCurrentKey = i;
                return true;
            }
            return false;
        }
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", AddCharacterEdit__14cKeyboardPopup);
#ifdef SKIP_ASM
void cKeyboardPopup::AddCharacterEdit()
{
    bool capsOn = mbCapsOn != 0;
    int bUpper = mbShiftOn;
    if (bUpper) {
        bUpper = !capsOn;
    } else {
        bUpper = capsOn != 0;
    }
    int key = miCurrentKey;
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    if (bUpper) {
        AddAsciiEdit(m_KeyValues[key]);
    } else {
        AddAsciiEdit(m_AltValues[key]);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", updateEdit__14cKeyboardPopupb);
#ifdef SKIP_ASM
void cKeyboardPopup::updateEdit(bool bDropFromRight)
{
    updateViewable(bDropFromRight);
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterValue"));
    if (text != 0) {
        if (mbPassword != 0) {
            setPasswordText(mszViewableString);
            text->setAsciiString(mszPasswordString);
        } else {
            text->setAsciiString(mszViewableString);
        }
    }
    updateCursor();
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", updateViewable__14cKeyboardPopupb);
#ifdef SKIP_ASM
// Picks the part of the text that fits into the entry field (mszViewableString), with room for the cursor behind its
// end, and shows an arrow on each side where text is hidden. Text that is too wide goes at the left, or at the right
// with bDropFromRight.
void cKeyboardPopup::updateViewable(bool bDropFromRight)
{
    cUIThing* pCursor;
    if ((int)strlen(mszEditString) != 0) {
        float fAllowableLength;
        cUIText* pText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterValue"));
        tRect rectString;
        int iCutLength = miViewableEndIndex - miViewableStartIndex;
        strncpy(mszViewableString, mszEditString + miViewableStartIndex, iCutLength);
        mszViewableString[iCutLength] = 0;
        setScale(pText);
        pText->getFont()->textExtent(mszViewableString, &rectString, false);
        fAllowableLength = mvSizeEnter.x;
        if (miCursorPos == strlen(mszEditString)) {
            fAllowableLength -= mvSizeCursor.x;
            if (fAllowableLength < rectString.W) {
                if (bDropFromRight) {
                    fAllowableLength += mvSizeCursor.x;
                }
            }
        }
        while (fAllowableLength < rectString.W) {
            if (bDropFromRight) {
                miViewableEndIndex -= 1;
            } else {
                miViewableStartIndex += 1;
            }
            iCutLength = miViewableEndIndex - miViewableStartIndex;
            strncpy(mszViewableString, mszEditString + miViewableStartIndex, iCutLength);
            mszViewableString[iCutLength] = 0;
            setScale(pText);
            pText->getFont()->textExtent(mszViewableString, &rectString, false);
        }
        while (rectString.W < mvSizeEnter.x - mvSizeCursor.x) {
            if (miViewableEndIndex >= miMaxCharacters)
                break;
            iCutLength = ++miViewableEndIndex - miViewableStartIndex;
            strncpy(mszViewableString, mszEditString + miViewableStartIndex, iCutLength);
            mszViewableString[iCutLength] = 0;
            setScale(pText);
            pText->getFont()->textExtent(mszViewableString, &rectString, false);
        }
    } else {
        mszViewableString[0] = 0;
    }
    pCursor = mpScreen->getObjectByHashName(GetHashValue32("ExtendCursorLeft"));
    pCursor->setVisible(miViewableStartIndex != 0);
    pCursor = mpScreen->getObjectByHashName(GetHashValue32("ExtendCursorRight"));
    if ((int)strlen(mszEditString) != 0) {
        pCursor->setVisible(miViewableEndIndex < (unsigned int)strlen(mszEditString));
    } else {
        pCursor->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", updateCursor__14cKeyboardPopup);
#ifdef SKIP_ASM
// Puts the cursor under its character and makes it as wide.
void cKeyboardPopup::updateCursor()
{
    t3Vector cursorSize;
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterValue"));
    cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("EnterValue"));
    if (widget != 0) {
        widget->getSize(&mvSizeEnter);
        widget->getPosition(mvPosEnter);
    }
    mvPosCursor.y = mvSizeEnter.y + mvPosEnter.y - mvSizeCursor.y - 2.0f;
    unsigned char cursorChar = mszEditString[miCursorPos];
    char charAtCursor = mszEditString[miCursorPos];
    cursorSize = mvSizeCursor;
    if (charAtCursor != 0) {
        tRect size;
        char str[2];
        str[1] = 0;
        if (mbPassword != 0) {
            str[0] = '*';
        } else {
            str[0] = cursorChar;
        }
        setScale(text);
        text->getFont()->textExtent(str, &size, str[0] == ' ');
        cursorSize.x = size.W;
    }
    widget = mpScreen->getObjectByHashName(GetHashValue32("CharacterCursor"));
    widget->setSize(cursorSize);
    char textBefore[64];
    if (mbPassword != 0) {
        setPasswordText(mszViewableString);
        strncpy(textBefore, mszPasswordString, miCursorPos - miViewableStartIndex);
    } else {
        strncpy(textBefore, mszViewableString, miCursorPos - miViewableStartIndex);
    }
    textBefore[miCursorPos - miViewableStartIndex] = 0;
    setScale(text);
    tRect size;
    text->getFont()->textExtent(textBefore, &size, 1);
    t3Vector cursorPos = mvPosCursor;
    cursorPos.x = size.W + mvPosEnter.x;
    widget->setPosition(cursorPos);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setPasswordText__14cKeyboardPopupPc);
#ifdef SKIP_ASM
void cKeyboardPopup::setPasswordText(char* str)
{
    int length = strlen(str);
    int i;
    for (i = 0; i < length; i++) {
        mszPasswordString[i] = '*';
    }
    mszPasswordString[length] = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setStatic2__14cKeyboardPopupPCc);
#ifdef SKIP_ASM
// The label over the field, for each kind of text. Before the screen is there it is kept for onGainTransition.
void cKeyboardPopup::setStatic2(const char* str)
{
    if (mpScreen == 0) {
        mszStatic = str;
        return;
    }
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("StaticValue"));
    if (text != 0) {
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setStatic__14cKeyboardPopupPCUs);
#ifdef SKIP_ASM
void cKeyboardPopup::setStatic(const unsigned short* str)
{
    if (mpScreen == 0) {
        if (mpustrStatic != 0) {
            cMemMan_free(mpustrStatic);
            mpustrStatic = 0;
        }
        mpustrStatic = new ("cKeyboardPopup_setStatic", 0x100, 0) unsigned short[USTR_length(str) + 1];
        USTR_copy(mpustrStatic, str);
    } else {
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("StaticValue"));
        if (text != 0) {
            text->setUnicodeString(str);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setStatic1__14cKeyboardPopupUi);
#ifdef SKIP_ASM
void cKeyboardPopup::setStatic1(unsigned int id)
{
    if (mpScreen == 0) {
        muiStatic = id;
    } else {
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("StaticValue"));
        if (text != 0) {
            text->setUnicodeStringByID(id);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setMaxCharacters__14cKeyboardPopupi);
#ifdef SKIP_ASM
void cKeyboardPopup::setMaxCharacters(int iMaxCharacters)
{
    if (iMaxCharacters < 0) {
        miMaxCharacters = 0;
        return;
    }
    if (iMaxCharacters > kMaxTextLength) {
        miMaxCharacters = kMaxTextLength;
        return;
    }
    miMaxCharacters = iMaxCharacters;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setMinCharacters__14cKeyboardPopupi);
#ifdef SKIP_ASM
void cKeyboardPopup::setMinCharacters(int iMinCharacters)
{
    if (iMinCharacters < 0) {
        miMinCharacters = 0;
        return;
    }
    if (iMinCharacters > kMaxTextLength) {
        miMinCharacters = kMaxTextLength;
        return;
    }
    miMinCharacters = iMinCharacters;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", getObjName__14cKeyboardPopupiPcb);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The name of a key's text on the screen, or of its background. Returns false where there is no key.
bool cKeyboardPopup::getObjName(int key, char* out, bool background)
{
    char quickKey[16];
    char str[2];
    if (background) {
        strcpy(out, "cursor_");
    } else {
        strcpy(out, "keyboard_");
    }
    switch (key) {
    case eKeyboard_BACKSPACE: strcat(out, "back"); break;
    case eKeyboard_CAPS: strcat(out, "caps"); break;
    case eKeyboard_LSHIFT: strcat(out, "Lshift"); break;
    case eKeyboard_CLEAR: strcat(out, "clear"); break;
    case eKeyboard_LARROW: strcat(out, "arrLeft"); break;
    case eKeyboard_RARROW: strcat(out, "arrRight"); break;
    case eKeyboard_TAB: strcat(out, "tab"); break;
    case eKeyboard_ENTER: strcat(out, "enter"); break;
    case eKeyboard_UARROW: strcat(out, "arrUp"); break;
    case eKeyboard_DARROW: strcat(out, "arrDown"); break;
    case eKeyboard_SPACE: strcat(out, "space"); break;
    case eKeyboard_ESC: strcat(out, "ESC"); break;
    case eKeyboard_Q1: case eKeyboard_Q2: case eKeyboard_Q3: case eKeyboard_Q4: case eKeyboard_Q5:
    case eKeyboard_Q6: case eKeyboard_Q7: case eKeyboard_Q8: case eKeyboard_Q9: case eKeyboard_Q10:
        sprintf(quickKey, "Q%d", key - eKeyboard_Q1 + 1);
        strcat(out, quickKey);
        break;
    default:
        if (m_KeyValues[key] == '*') {
            return false;
        }
        str[0] = m_KeyValues[key];
        str[1] = 0;
        strcat(out, str);
        break;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onGainFocus__14cKeyboardPopupP8cUIState);
#ifdef SKIP_ASM
void cKeyboardPopup::onGainFocus(cUIState* pPrevState)
{
    if (miCursorPos == miMaxCharacters) {
        miCursorPos--;
    }
    updateCursor();
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onGainTransition__14cKeyboardPopupb);
#ifdef SKIP_ASM
// The first time: starts with an empty text (or the one from setInputText), shows the background and the frame of this
// type of keyboard, and takes the cursor's and the field's places from the screen.
bool cKeyboardPopup::onGainTransition(bool first)
{
    if (first) {
        char label[16];
        mbTransistionDone = 1;
        mbCapsOn = 1;
        if (Keyboard != 0) {
            mbCapsOn = (Keyboard->mSlots[0].mFlags >> 1) & 1;
        }
        mbShiftOn = false;
        if (mbSetInputText == 0) {
            mszEditString[0] = 0;
        }
        miViewableStartIndex = 0;
        miViewableEndIndex = 0;
        miCursorPos = 0;
        int showCompact = 0;
        int showRegular = 0;
        int showExpand = 0;
        redrawScreen();
        switch (meType) {
        case eKeyboardType_Regular:
            showRegular = 1;
            sprintf(label, "regular");
            break;
        case eKeyboardType_Extended:
            showExpand = 1;
            sprintf(label, "expanded");
            break;
        case eKeyboardType_Compact:
        default:
            showCompact = 1;
            sprintf(label, "compact");
            break;
        }
        if (mpBackCompact != 0) {
            mpBackCompact->setVisible(showCompact);
        }
        if (mpBackExpand != 0) {
            mpBackExpand->setVisible(showExpand);
        }
        if (mpBackRegular != 0) {
            mpBackRegular->setVisible(showRegular);
        }
        int frameNum = mpScreen->getFrameByLabel(GetHashValue32(label));
        if (frameNum != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frameNum, 1);
        }
        cUIThing* charCursor = mpScreen->getObjectByHashName(GetHashValue32("CharacterCursor"));
        if (charCursor != 0) {
            charCursor->getSize(&mvSizeCursor);
            charCursor->getPosition(mvPosCursor);
        }
        cUIThing* enterValue = mpScreen->getObjectByHashName(GetHashValue32("EnterValue"));
        if (enterValue != 0) {
            enterValue->getSize(&mvSizeEnter);
            enterValue->getPosition(mvPosEnter);
            mvPosCursor.y = mvSizeEnter.y + mvPosEnter.y;
        }
        cUIThing* nameBar = mpScreen->getObjectByHashName(GetHashValue32("Name bar"));
        if (nameBar != 0) {
            t3Vector nameBarPos = nameBar->mPosition;
            mvPosEnter.x += nameBarPos.x;
            mvPosEnter.y += nameBarPos.y;
            mvPosEnter.z += nameBarPos.z;
        }
        cUIThing* extendCursorLeft = mpScreen->getObjectByHashName(GetHashValue32("ExtendCursorLeft"));
        if (extendCursorLeft != 0) {
            extendCursorLeft->setVisible(0);
        }
        cUIThing* extendCursorRight = mpScreen->getObjectByHashName(GetHashValue32("ExtendCursorRight"));
        if (extendCursorRight != 0) {
            extendCursorRight->setVisible(0);
        }
        if (mbSetInputText != 0) {
            setInputText(mszEditString);
        }
        if (muiStatic != 0) {
            setStatic1(muiStatic);
            muiStatic = 0;
        } else if (mpustrStatic != 0) {
            setStatic(mpustrStatic);
            if (mpustrStatic != 0) {
                cMemMan_free(mpustrStatic);
            }
            mpustrStatic = 0;
        } else {
            if (mszStatic.getData()->DataLength != 0) {
                setStatic2(mszStatic.Str);
                mszStatic.Reset();
            } else {
                setStatic2("");
            }
        }
        updateCursor();
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", redrawScreen__14cKeyboardPopup);
#ifdef SKIP_ASM
static inline bool isOff(bool b)
{
    return !b;
}

// Writes every key in the case that shift and caps lock give, the ones that can't be pressed in gtStaticColor, and
// lights up the selected one.
void cKeyboardPopup::redrawScreen()
{
    char name[32];
    char str[2];
    if (mpScreen == 0) {
        return;
    }
    str[1] = 0;
    for (int i = 0; i < eKeyboard_Count; i++) {
        if (!getObjName(i, name, false)) {
            continue;
        }
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (m_KeyValues[i] == '@' || m_KeyValues[i] == ' ') {
            SetNameForKey(text, i);
        } else {
            int capsOn = mbCapsOn != 0;
            bool bUpper;
            if (mbShiftOn) {
                bUpper = isOff(capsOn);
            } else {
                bUpper = capsOn;
            }
            if (i >= eKeyboard_1 && i <= eKeyboard_EQUALS) {
                bUpper = !mbShiftOn;
            }
            checkAndFixConflict();
            if (bUpper) {
                str[0] = m_KeyValues[i];
            } else {
                str[0] = m_AltValues[i];
            }
            if (text != 0) {
                text->setAsciiString(str);
                if (allowSelection(i, 0) == 0) {
                    text->setColour(gtStaticColor);
                } else {
                    text->setColour(gtNotStatic);
                }
            }
        }
        getObjName(i, name, true);
        cUIThing* background = mpScreen->getObjectByHashName(GetHashValue32(name));
        if (background != 0) {
            if (meType == eKeyboardType_Compact) {
                // without the row of ESC and the quick messages
                if (i >= eKeyboard_ESC && i <= eKeyboard_Q10) {
                    background->setVisible(0);
                } else {
                    background->setVisible(1);
                }
            } else {
                background->setColour(gtNonSelectedKey);
                background->setVisible(1);
            }
        }
    }
    getObjName(miCurrentKey, name, true);
    cUIThing* selected = mpScreen->getObjectByHashName(GetHashValue32(name));
    if (selected != 0) {
        selected->setColour(gtSelectedKey);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", SetNameForKey__14cKeyboardPopupP7cUITexti);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// The keys with a word on them ('@' in m_KeyValues).
void cKeyboardPopup::SetNameForKey(cUIText* text, int key)
{
    char quickKey[16];
    if (text == 0) {
        return;
    }
    if (allowSelection(key, 0) == 0) {
        text->setColour(gtStaticColor);
    } else {
        text->setColour(gtNotStatic);
    }
    switch (key) {
    case eKeyboard_BACKSPACE:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardBackspace"));
        break;
    case eKeyboard_CAPS:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardCapsLock"));
        text->setColour(gtNotStatic);
        break;
    case eKeyboard_LSHIFT:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardShift"));
        text->setColour(gtNotStatic);
        break;
    case eKeyboard_CLEAR:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardClear"));
        break;
    case eKeyboard_TAB:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardTab"));
        break;
    case eKeyboard_ENTER:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardEnter"));
        break;
    case eKeyboard_SPACE:
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardSpace"));
        break;
    case eKeyboard_ESC:
        if (meType == eKeyboardType_Compact) {
            text->setVisible(0);
        } else {
            text->setVisible(1);
        }
        text->setUnicodeStringByID(GetHashValue32("kT_POPUPKeyboardESC"));
        break;
    case eKeyboard_Q1: case eKeyboard_Q2: case eKeyboard_Q3: case eKeyboard_Q4: case eKeyboard_Q5:
    case eKeyboard_Q6: case eKeyboard_Q7: case eKeyboard_Q8: case eKeyboard_Q9: case eKeyboard_Q10:
        if (meType == eKeyboardType_Compact) {
            text->setVisible(0);
        } else {
            text->setVisible(1);
        }
        sprintf(quickKey, "Q%d", key - eKeyboard_Q1 + 1);
        text->setAsciiString(quickKey);
        break;
    case eKeyboard_RARROW:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", onInputBegin__14cKeyboardPopupP8cUIInput);
#ifdef SKIP_ASM
// The pad moves over the keys and presses them, L1 / R1 are shift and caps lock; a USB keyboard's key selects the same
// key here and presses it, or writes its character.
bool cKeyboardPopup::onInputBegin(cUIInput* ev)
{
    if (PC_HOOK_HANDLED(keyboard_input, this, ev))
        return true;
    if (ev->isMisc())
        return true;
    {
        char name[32];
        int changed = 0;
        int sound = cUISoundInterface::kMenuNavHorizontal;
        getObjName(miCurrentKey, name, true);
        {
            cUIThing* background = mpScreen->getObjectByHashName(GetHashValue32(name));
            if (background != 0) {
                background->setColour(tARGB(0.3f, 0.0f, 0.0f, 0.0f));
            }
        }
        if (ev->isLeft()) {
            changed = 1;
            kbMoveLeft(true);
        } else if (ev->isRight()) {
            changed = 1;
            kbMoveRight(true);
        } else if (ev->isUp()) {
            changed = 1;
            kbMoveUp(true);
        } else if (ev->isDown()) {
            changed = 1;
            kbMoveDown(true);
        } else if (ev->isNext()) {
            changed = 1;
            pressKey(false);
        } else if (ev->isOption()) {
            if (isInNetMenus()) {
                if (SSXApp->Game == 0) {
                    changed = 1;
                    cFEStateNetHelpPopup* popup = new ("cFEStateNetHelpPopup", 0x100, 0)
                        cFEStateNetHelpPopup(mpEngine, this);
                    popup->setNumHelpOptions(6);
                    popup->muiScreenName = GetHashValue32("kT_HELPKeyboard");
                    popup->setDescription(0, GetHashValue32("kT_HELPKeyboardMessage"));
                    popup->setOption(0, GetHashValue32("kT_HELPKeyboardNavigateKeyboard"), 4);
                    popup->setOption(1, GetHashValue32("kT_HELPKeyboardNavigateKeyboard"), 3);
                    popup->setOption(2, GetHashValue32("kT_HELPKeyboardCapsLock"), 5);
                    popup->setOption(3, GetHashValue32("kT_HELPKeyboardShift"), 6);
                    popup->setOption(4, GetHashValue32("kT_HELPKeyboardSelectCharacter"), 0);
                    popup->setOption(5, GetHashValue32("kT_HELPKeyboardCancel"), 1);
                    mpEngine->mStateStack.pushPopup(popup);
                }
                sound = cUISoundInterface::kMenuOption;
            }
        } else if (ev->isPrevious()) {
            changed = 1;
            sound = cUISoundInterface::kMenuSelect;
            mpEngine->mStateStack.pop(1);
            mpParentState->onWidgetEvent(0, cUIState::kONKEYBOARDCANCEL);
        } else if (ev->isRShift1()) {
            changed = 1;
            mbCapsOn ^= 1;
            redrawScreen();
        } else if (ev->isLShift1()) {
            changed = 1;
            mbShiftOn = !mbShiftOn;
            redrawScreen();
        } else {
            int fail = 0;
            if (ev->getKeyReady()) {
                int typed = 0;
                switch (ev->getVKey()) {
                case kVK_Back:
                    if (allowSelection(eKeyboard_BACKSPACE, 0))
                        miCurrentKey = eKeyboard_BACKSPACE;
                    else
                        fail = 1;
                    break;
                case kVK_Return:
                    miCurrentKey = eKeyboard_ENTER;
                    break;
                case kVK_Shift:
                    if (allowSelection(eKeyboard_LSHIFT, 0))
                        miCurrentKey = eKeyboard_LSHIFT;
                    else
                        fail = 1;
                    break;
                case kVK_Capital:
                    if (allowSelection(eKeyboard_CAPS, 0))
                        miCurrentKey = eKeyboard_CAPS;
                    else
                        fail = 1;
                    break;
                case kVK_Escape:
                    if (allowSelection(eKeyboard_ESC, 0))
                        miCurrentKey = eKeyboard_ESC;
                    else
                        fail = 1;
                    break;
                case kVK_Left:
                    if (allowSelection(eKeyboard_LARROW, 0))
                        miCurrentKey = eKeyboard_LARROW;
                    else
                        fail = 1;
                    break;
                case kVK_Right:
                    if (allowSelection(eKeyboard_RARROW, 0))
                        miCurrentKey = eKeyboard_RARROW;
                    else
                        fail = 1;
                    break;
                case kVK_Up:
                    if (allowSelection(eKeyboard_UARROW, 0))
                        miCurrentKey = eKeyboard_UARROW;
                    else
                        fail = 1;
                    break;
                case kVK_Down:
                    if (allowSelection(eKeyboard_DARROW, 0))
                        miCurrentKey = eKeyboard_DARROW;
                    else
                        fail = 1;
                    break;
                case kVK_Tab:
                    if (allowSelection(eKeyboard_TAB, 0))
                        miCurrentKey = eKeyboard_TAB;
                    else
                        fail = 1;
                    break;
                case kVK_F1: case kVK_F2: case kVK_F3: case kVK_F4: case kVK_F5:
                case kVK_F6: case kVK_F7: case kVK_F8: case kVK_F9: case kVK_F10: {
                    int key = ev->getVKey() - kVK_F1 + eKeyboard_Q1;
                    if (allowSelection(key, 0))
                        miCurrentKey = key;
                    else
                        fail = 1;
                    break;
                }
                default:
                    if (ev->getAsciiKey() >= 0x20) {
                        char asciiChar = ev->getAsciiKey();
                        fail = !updateToAscii(asciiChar);
                        if (!fail) {
                            if (allowSelection(miCurrentKey, 0)) {
                                if (asciiChar == '`')
                                    AddAsciiEdit('~');
                                else
                                    AddAsciiEdit(asciiChar);
                            } else {
                                fail = 1;
                            }
                        }
                    }
                    typed = 1;
                    break;
                }
                if (!fail) {
                    changed = 1;
                    pressKey(typed);
                }
            }
        }
        getObjName(miCurrentKey, name, true);
        {
            cUIThing* background = mpScreen->getObjectByHashName(GetHashValue32(name));
            if (background != 0) {
                background->setColour(tARGB(1.0f, 0.0f, 0.0f, 0.0f));
            }
        }
        cUISoundInterface* soundInterface = mpEngine->mpSound;
        if (soundInterface == 0)
            soundInterface = &gUISoundNull;
        if (changed && soundInterface != 0)
            soundInterface->playSound(sound);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", fillSelectableKeys__14cKeyboardPopup);
#ifdef SKIP_ASM
// The keys that can be pressed on a new keyboard; its owner changes single ones (setIncludeTab and the like).
void cKeyboardPopup::fillSelectableKeys()
{
    for (int i = 0; i < eKeyboard_Count; i++) {
        if (m_KeyValues[i] == '*' || i == eKeyboard_TAB) {
            setIncludeKey(i, 0, eKeyStateType_Both);
        } else if (i == eKeyboard_UARROW || i == eKeyboard_DARROW || i == eKeyboard_BACKSLASH) {
            setIncludeKey(i, 0, eKeyStateType_Both);
        } else if (i == eKeyboard_SPACE) {
            if ((int)strlen(mszEditString) != 0 && mbDisableForFirst != 0)
                setIncludeKey(i, 1, eKeyStateType_Both);
            else
                setIncludeKey(i, 0, eKeyStateType_Both);
        } else {
            setIncludeKey(i, 1, eKeyStateType_Both);
        }
    }
    setIncludeQuickKeyRow(false);
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setIncludeKey__14cKeyboardPopupii13eKeyStateType);
#ifdef SKIP_ASM
void cKeyboardPopup::setIncludeKey(int key, int bIncludeKey, eKeyStateType mode)
{
    if (mode == eKeyStateType_Reg || mode == eKeyStateType_Both) {
        mbRegular[key] = bIncludeKey;
    }
    if (mode == eKeyStateType_Alt || mode == eKeyStateType_Both) {
        mbAlternate[key] = bIncludeKey;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setDisableShiftNumbers__14cKeyboardPopupb);
#ifdef SKIP_ASM
void cKeyboardPopup::setDisableShiftNumbers(bool bDisable)
{
    for (int i = eKeyboard_1; i <= eKeyboard_0; i++) {
        setIncludeKey(i, !bDisable, eKeyStateType_Alt);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setIncludeQuickKeyRow__14cKeyboardPopupb);
#ifdef SKIP_ASM
void cKeyboardPopup::setIncludeQuickKeyRow(bool included)
{
    for (int i = eKeyboard_ESC; i <= eKeyboard_Q10; i++) {
        setIncludeKey(i, included, eKeyStateType_Both);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", setScale__14cKeyboardPopupP7cUIText);
#ifdef SKIP_ASM
// Sets the text's font to the text's scale, for measuring.
void cKeyboardPopup::setScale(cUIText* text)
{
    t3Vector scale = text->mScale;
    text->getFont()->setScale(scale.x, scale.y);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/fepopup", checkAndFixConflict__14cKeyboardPopup);
#ifdef SKIP_ASM
// Leaves a key that shift or caps lock has made one that can't be pressed.
void cKeyboardPopup::checkAndFixConflict()
{
    if (allowSelection(miCurrentKey, 0) == 0) {
        kbMoveDown(false);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", allowSelection__14cKeyboardPopupiPi);
#ifdef SKIP_ASM
// Whether the key can be pressed as shift and caps lock stand (caps lock doesn't count for the numbers' row), and in
// inOtherCase, if it is given, whether it could be the other way round.
int cKeyboardPopup::allowSelection(int key, int* inOtherCase)
{
    bool capsOn = mbCapsOn != 0;
    int bUpper;
    if (mbShiftOn) {
        bUpper = capsOn;
        bUpper = !bUpper;
    } else {
        bUpper = capsOn != 0;
    }
    if (key >= eKeyboard_1 && key <= eKeyboard_EQUALS) {
        bUpper = !mbShiftOn;
    }
    if (bUpper) {
        if (inOtherCase)
            *inOtherCase = mbAlternate[key];
        return mbRegular[key];
    } else {
        if (inOtherCase)
            *inOtherCase = mbRegular[key];
        return mbAlternate[key];
    }
}
#endif

//100%
INCLUDE_ASM("fe/fepopup", handleQuickKeyPress__14cKeyboardPopupi);
#ifdef SKIP_ASM
// Appends the player's quick message for this key, or the game's own, as far as it fits.
void cKeyboardPopup::handleQuickKeyPress(int key)
{
    char message[64];
    int room = miMaxCharacters - (int)strlen(mszEditString);
    cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
    char* ownMessage = options->getQuickKeyMessage(key);
    if (ownMessage == 0) {
        unsigned short* str = SSXApp->FELocale->getStringByHash(options->getDefaultQuickKeyMessageHashValue(key));
        if (str)
            USTR_strcpyW(message, str);
        else
            message[0] = 0;
    } else {
        strcpy(message, ownMessage);
    }
    message[room] = 0;
    strcat(mszEditString, message);
    int length = strlen(mszEditString);
    miCursorPos = length - 1;
    if (miCursorPos < miMaxCharacters - 1)
        miCursorPos = length;
}
#endif
