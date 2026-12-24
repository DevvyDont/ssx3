#include "common.h"
#include "ui/uiinput.h"
#include "util/locale.h"
#include "fe/festateload.h"
#include "fe/festateoptions.h"
#include "ui/uilistbox.h"
#include "online/onlineevent.h"
#include "ui/uistate.h"
#include "be/beintoption.h"
#include "online/privatemessage.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiprogress.h"
#include "ui/uitextscroll.h"
#include "ui/uiscrollbar.h"
#include "bx/appman.h"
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
#include "fe/festatestats.h"
#include "fe/festatenetlobby.h"
#include "fe/festatenetcreate.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetmessenger.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "fe/festatenetnews.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festatenetssxworld.h"
#include "util/bxmemcard.h"
#include "be/beintmission.h"
#include "be/beintstat.h"
#include "online/connman.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
struct cUIScreen;
extern "C" void* cFEStateOnlineAgreement_cFEStateOnlineAgreement(cFEStateOnlineAgreement* self, cUIEngine* a1);
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_cFEStateOnlineAgreement1);
#ifdef SKIP_ASM
/**
 * Constructs the online agreement (terms of service) state: runs the cFEStateNet constructor with @p engine and
 * @p parent, sets mHashName to 67, installs cFEStateOnlineAgreement_vtbl and clears mpTOSLines and miNextTOSLine.
 *
 * @param engine  the UI engine, passed on to the cFEStateNet constructor
 * @param parent  the parent state, passed on to the cFEStateNet constructor
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement(cUIEngine* engine, cUIState* parent) : cFEStateNet(engine, parent)
{
    mHashName = 67;
    mpTOSLines = 0;
    miNextTOSLine = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_cFEStateOnlineAgreement);
#ifdef SKIP_ASM
/**
 * Constructs the online terms-of-service state: cFEStateNet constructor with no parent, mHashName 0x43, its vtable.
 *
 * Also clears mpTOSLines and miNextTOSLine. Where it goes afterwards is decided by the miMiscData its creator sets.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 67;
    mpTOSLines = 0;
    miNextTOSLine = (unsigned int)0;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_cFEStateOnlineAgreement2);
#ifdef SKIP_ASM
/**
 * Constructs the online agreement state without an engine or owner: cFEStateNet_cFEStateNet(0, 0), then clears
 * mpTOSLines and miNextTOSLine and installs cFEStateOnlineAgreement_vtbl (mHashName is not set).
 */
cFEStateOnlineAgreement::cFEStateOnlineAgreement() : cFEStateNet(0, 0)
{
    mpTOSLines = 0;
    miNextTOSLine = (unsigned int)0;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onCreateScreen);
#ifdef SKIP_ASM
extern "C" void cFEStateOnlineAgreement_buildTOSLines(cFEStateOnlineAgreement* self);

/**
 * Creates the "259Online_Agreement" screen and builds the terms-of-service line list.
 *
 * Adds the screen and, when it exists, plays it and fills mpTOSLines (cFEStateOnlineAgreement_buildTOSLines). Then sets
 * "AgreementMenu"'s mAttrMenu.mDisableDirSound; that lookup runs on mpScreen even when the screen could not be added.
 */
void cFEStateOnlineAgreement::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("259Online_Agreement"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
        this->buildTOSLines();
    }
    cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("AgreementMenu")));
    if (menu != 0) {
        menu->mAttrMenu.mDisableDirSound = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_buildTOSLines);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d)

/**
 * Builds the list of localisation ids for the membership agreement's 178 lines.
 *
 * Sets miNumTOSLines to 178, frees the previous mpTOSLines (cMemMan_free) and allocates a new array of 178 hash ids
 * (operator_new tagged "cFEStateOnlineAgreement"). It fills it in reading order with "kT_TOS%03d" for 0..117, 122..130
 * and 131..153 and 158..165, interleaved with the lettered extras "kT_TOS115a", "kT_TOS117a".."117e", "kT_TOS124a",
 * "kT_TOS125"/"125a"/"125b", "kT_TOS128a".."128e", "kT_TOS129", "kT_TOS130".."130d", "kT_TOS153a"/"153b". Numbers
 * 118-121 and 154-157 are never used; "kT_TOS125", "kT_TOS129" and "kT_TOS130" are added by name instead of by the
 * loop. Called from cFEStateOnlineAgreement_onCreateScreen.
 */
void cFEStateOnlineAgreement::buildTOSLines()
{
    miNumTOSLines = 178;
    if (mpTOSLines != 0) {
        cMemMan_free(mpTOSLines);
        mpTOSLines = 0;
    }
    if (miNumTOSLines != 0) {
        char buf[32];
        int i;
        int n;
        mpTOSLines = (int*)operator_new(miNumTOSLines * 4, "cFEStateOnlineAgreement", 0x100, 0);
        n = 0;
        for (i = 0x0; i < 116; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32("kT_TOS115a");
        for (i = 116; i < 118; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32("kT_TOS117a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS117b");
        mpTOSLines[n++] = GetHashValue32("kT_TOS117c");
        mpTOSLines[n++] = GetHashValue32("kT_TOS117d");
        mpTOSLines[n++] = GetHashValue32("kT_TOS117e");
        for (i = 122; i < 125; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32("kT_TOS124a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS125");
        mpTOSLines[n++] = GetHashValue32("kT_TOS125a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS125b");
        for (i = 0x7E; i < 129; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32("kT_TOS128a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS128b");
        mpTOSLines[n++] = GetHashValue32("kT_TOS128c");
        mpTOSLines[n++] = GetHashValue32("kT_TOS128d");
        mpTOSLines[n++] = GetHashValue32("kT_TOS128e");
        mpTOSLines[n++] = GetHashValue32("kT_TOS129");
        mpTOSLines[n++] = GetHashValue32("kT_TOS130");
        mpTOSLines[n++] = GetHashValue32("kT_TOS130a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS130b");
        mpTOSLines[n++] = GetHashValue32("kT_TOS130c");
        mpTOSLines[n++] = GetHashValue32("kT_TOS130d");
        for (i = 131; i < 154; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
        mpTOSLines[n++] = GetHashValue32("kT_TOS153a");
        mpTOSLines[n++] = GetHashValue32("kT_TOS153b");
        for (i = 158; i < 166; i++) {
            sprintf(buf, "kT_TOS%03d", i);
            mpTOSLines[n++] = GetHashValue32(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", _$_23cFEStateOnlineAgreement);
#ifdef SKIP_ASM
/**
 * Destroys the online terms-of-service state: frees its text lines (mpTOSLines) when it has them; the cFEStateNet part
 * does the rest and frees it when asked.
 */
cFEStateOnlineAgreement::~cFEStateOnlineAgreement()
{
    if (mpTOSLines != 0) {
        cMemMan_free(mpTOSLines);
        mpTOSLines = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onUpdate);
#ifdef SKIP_ASM
/**
 * Adds one terms-of-service line per frame to "AgTextScroll" until all miNumTOSLines are in.
 *
 * Each frame hands mpTOSLines[miNextTOSLine++] to the text scroll (cUITextScroll_addUnicodeStringByID), then runs the cFEStateNet update.
 */
void cFEStateOnlineAgreement::onUpdate()
{
    if (miNextTOSLine < miNumTOSLines && mpTOSLines != 0) {
        cUITextScroll* text = static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(
                GetHashValue32("AgTextScroll")));
        if (text != 0) {
            text->addUnicodeStringByID(mpTOSLines[(miNextTOSLine)++]);
        }
    }
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onWidgetMenu);
#ifdef SKIP_ASM
/**
 * Menu events on the terms-of-service screen: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEStateOnlineAgreement::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onGainTransition);
#ifdef SKIP_ASM
struct cUIText;
extern char str_top_arrow[];
extern char str_bot_arrow[];


/**
 * Wires the terms-of-service scroll bar to its text as the screen opens.
 *
 * Calls its slot 32, then gives "AgreementSlider" the arrows "ChatUpArrow" / "ChatDownArrow", the highlight names
 * "top arrow" / "bot arrow" (+0x8C / +0xA5, copied when at most 24 characters; the second is copied twice) and the
 * outline "slideroutline2"; "AgTextScroll" gets the slider (+0xB8), cUITextScroll_setInputMap(1) and focus. The slider is made
 * visible only when found, although it was already written to before that check.
 *
 * @return 1 (the transition is done)
 */
bool cFEStateOnlineAgreement::onGainTransition(bool)
{
    publishPresence();
    cUIScrollBar* scrollBar = static_cast<cUIScrollBar*>(mpScreen->getObjectByHashName(
            GetHashValue32("AgreementSlider")));
    cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatUpArrow"));
    cUIText* downArrow = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("ChatDownArrow"));
    cUIText* sliderOutline = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("slideroutline2"));
    scrollBar->mpUpArrow = (cUIThing*)uiText;
    scrollBar->mpDownArrow = (cUIThing*)downArrow;
    if ((unsigned int)strlen(str_top_arrow) > 24) {
        scrollBar->mszUpAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszUpAnimation, str_top_arrow);
    }
    if ((unsigned int)strlen(str_bot_arrow) > 24) {
        scrollBar->mszDownAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
    }
    if ((unsigned int)strlen(str_bot_arrow) > 24) {
        scrollBar->mszDownAnimation[0] = 0;
    } else {
        strcpy(scrollBar->mszDownAnimation, str_bot_arrow);
    }
    scrollBar->mpHideOnEmpty = (cUIThing*)sliderOutline;
    cUITextScroll* x = static_cast<cUITextScroll*>(mpScreen->getObjectByHashName(GetHashValue32("AgTextScroll")));
    x->mpScrollBar = (cUIThing*)scrollBar;
    x->setInputMap(1);
    x->setFocus(1);
    if (scrollBar) {
        scrollBar->setVisible(1);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onWidgetCreate);
#ifdef SKIP_ASM
/**
 * Sets attribute bit 0 of "AgreementSlider" as the screen creates it.
 *
 * @param item  the widget being created (On Tour pWidget)
 */
void cFEStateOnlineAgreement::onWidgetCreate(cUIThing* item)
{
    int hash = item->mHashName;
    if (hash == GetHashValue32("AgreementSlider")) {
        item->mAttr.mOrientation = cUIThing::kORIENTATION_VERTICAL;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onWidgetEvent);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cFEStateNetSSXWorld_cFEStateNetSSXWorld(cFEStateNet* self, cUIEngine* a1);

/**
 * Leaves the terms-of-service screen on select or back, for the screen chosen by its miMiscData.
 *
 * 0x12 a new cFEStateLogin, 0x14 a cFEStateCreateStep1 (flag 1), 0x15 a cFEStateCreateStep1 (flag 0), 0x16 a
 * cFEStateCreateStep2, 0x13 or anything else a cFEStateNetSSXWorld; the switch is cFEStateNet_pushState. A null widget is
 * ignored; other events go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); null is ignored
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateOnlineAgreement::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    void* obj;
    if (pWidget == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT:
    case cUIState::kONPREV:
        switch (miMiscData) {
        case 18:
            obj = new ("cFEStateNetLogin", 0, 0) cFEStateLogin(mpEngine);
            break;
        case 20:
            obj = new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 1);
            break;
        case 21:
            obj = new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 0);
            break;
        case 22:
            obj = new ("cFEStateCreateStep2", 0, 0) cFEStateCreateStep2(mpEngine);
            break;
        case 19:
        default:
            obj = new ("cFEStateNetSSXWorld", 0, 0) cFEStateNetSSXWorld(mpEngine);
            break;
        }
        pushState((cUIState*)obj);
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_onNetEvent__FPv);
#ifdef SKIP_ASM
/**
 * cFEStateOnlineAgreement's net-event handler (vtable slot 31): just calls cFEStateNet::onNetEvent.
 *
 * @param msg   the net event id
 * @param data  the event's data
 * @return cFEStateNet::onNetEvent's result
 */
int cFEStateOnlineAgreement::onNetEvent(int msg, void* data)
{
    return cFEStateNet::onNetEvent(msg, data);
}
#endif

//100%
INCLUDE_ASM("fe/festateonlineagreement", cFEStateOnlineAgreement_fillHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the membership agreement screen (cFEStateOnlineAgreement's vtable slot 25).
 *
 * Sets 2 help options (cFEStateNetHelpPopup_setNumHelpOptions__FPvi), the title "kT_HELP259MembershipAgreement" (popup + 0x54), the description
 * "kT_HELP259MembershipAgreementMessage" and the options "kT_HELP259ScrollAgreement" (icon 8) and "kT_HELPCmnPrevious"
 * (icon 1) via cFEStateNetHelpPopup_setOption__FPviii.
 *
 * @param popup  the help popup to fill
 */
void cFEStateOnlineAgreement::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(2);
    popup->muiScreenName = GetHashValue32("kT_HELP259MembershipAgreement");
    popup->setDescription(0, GetHashValue32("kT_HELP259MembershipAgreementMessage"));
    popup->setOption(0, GetHashValue32("kT_HELP259ScrollAgreement"), 8);
    popup->setOption(1, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif
