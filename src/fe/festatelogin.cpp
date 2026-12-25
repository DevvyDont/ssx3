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
#include "online/lobbyman.h"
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
#include "ealib/ustr.h"
#include "fe/festatecharselect.h"
#include "fe/festaterewards.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" int* lobbyman_getConnMan();
extern "C" void* __13cFEStateLoginP9cUIEngine(cFEStateLogin* mem, cUIEngine* a1);
struct cUIScreen;
extern char AccountData_view[] __asm__("AccountData");
#endif

//100%
INCLUDE_ASM("fe/festatelogin", __13cFEStateLoginP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the online login-type state (use, choose, create or delete an account).
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores mHashName 0x33 and cFEStateLogin_vtbl,
 * clears mpustrDisconnect and mNeedsLobby (net messages are not filtered here).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateLogin::cFEStateLogin(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 51;
    mpustrDisconnect = 0;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", _$_13cFEStateLogin);
#ifdef SKIP_ASM
/**
 * Destroys the online login state: frees its disconnect message (mpustrDisconnect) when it has one; the cFEStateNet
 * part does the rest and frees it when asked.
 */
cFEStateLogin::~cFEStateLogin()
{
    if (mpustrDisconnect != 0) {
        cMemMan_free(mpustrDisconnect);
        mpustrDisconnect = 0;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatelogin", onCreateScreen__13cFEStateLogin);
#ifdef SKIP_ASM
/**
 * Creates and plays the "201login_type" screen, then runs the cFEStateNet hook (cFEStateNet::onCreateScreen).
 */
void cFEStateLogin::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("201login_type"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onUpdate__13cFEStateLogin);
#ifdef SKIP_ASM
/**
 * cFEStateLogin's onUpdate (vtable slot 12): only runs cFEStateNet::onUpdate.
 */
void cFEStateLogin::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onWidgetCreate__13cFEStateLoginP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
// PORT: usprintf is a varargs formatter (buf, fmt, ...); the unit declares a 3-arg view
extern "C" void usprintf_1BEF60(unsigned short* buf, const char* fmt, ...) __asm__("usprintf");

static inline unsigned short* Loc_001BEF60(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

static inline int IsHash_001BEF60(int id, char* name) { return id == GetHashValue32(name); }


/**
 * Sets up the login-type widgets from the account saved on the memory card (AccountData).
 *
 * Ids (+0x18): "TextUseAccount" 0, "TextExistingAccount" 1, "TextCreateAccount" 2, "TextDelectAccount" 3 (sic).
 * "TextUseAccount" and "TextDelectAccount" read "kT_CMNUse" / "kT_BTNDelete" followed by the saved account name ("%s
 * %S"); with no saved name they are greyed (setUseStaticColour, setStatic) and hidden, as are "1rectangle" and
 * "4rectangle". The create and existing-account texts are always visible.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateLogin::onWidgetCreate(cUIThing* pWidget)
{
    unsigned short buf[64];
    if (IsHash_001BEF60(pWidget->mHashName, "TextUseAccount")) {
        pWidget->mMiscData = 0;
        unsigned short* locStr = Loc_001BEF60("kT_CMNUse");
        usprintf_1BEF60(buf, "%s %S", locStr, AccountData_view);
        ((cUIText*)pWidget)->setUnicodeString(buf);
        pWidget->setVisible(1);
        if (strlen(AccountData_view) == 0) {
            ((cUIText*)pWidget)->setUseStaticColour(1);
            pWidget->setStatic(1);
            pWidget->setVisible(0);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, "1rectangle")) {
        if (strlen(AccountData_view) == 0) {
            pWidget->setVisible(0);
        } else {
            pWidget->setVisible(1);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, "4rectangle")) {
        if (strlen(AccountData_view) == 0) {
            pWidget->setVisible(0);
        } else {
            pWidget->setVisible(1);
        }
    } else if (IsHash_001BEF60(pWidget->mHashName, "TextCreateAccount")) {
        pWidget->mMiscData = 2;
        pWidget->setVisible(1);
    } else if (IsHash_001BEF60(pWidget->mHashName, "TextExistingAccount")) {
        pWidget->mMiscData = 1;
        pWidget->setVisible(1);
    } else if (IsHash_001BEF60(pWidget->mHashName, "TextDelectAccount")) {
        pWidget->mMiscData = 3;
        unsigned short* locStr = Loc_001BEF60("kT_BTNDelete");
        usprintf_1BEF60(buf, "%s %S", locStr, AccountData_view);
        ((cUIText*)pWidget)->setUnicodeString(buf);
        pWidget->setVisible(1);
        if (strlen(AccountData_view) == 0) {
            ((cUIText*)pWidget)->setUseStaticColour(1);
            pWidget->setStatic(1);
            pWidget->setVisible(0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onNetEvent__13cFEStateLoginiPv);
#ifdef SKIP_ASM
/**
 * Handles the lobby events of the login screen (cFEStateLogin's vtable slot 31).
 *
 * 200 shows the "kT_POPUP201Verify" popup with a "kT_BTNCancel" option (miMiscData 0x80E). kNetEvent_LobbyConnect
 * (lobby connected) copies the account loaded from the memory card (AccountData: name, then the password at +0x11) into
 * LobbyMan + 0x48 / 0x4C and sends the login request LobbyMan::authenticate. kNetEvent_Authentication (logged in) switches to a
 * new cFEStateSelectPersona (cMemMan_alloc 0x6D8, cFEStateNet::pushState). Other ids return cFEStateNet::onNetEvent's result.
 *
 * @param id  the net event id
 * @param eventData  the event's data
 * @return 0 for the handled ids, else cFEStateNet::onNetEvent's result
 */
int cFEStateLogin::onNetEvent(int id, void* eventData)
{
    switch (id) {
    case 200: {
        cScreenPopup* verifyPopup = (cScreenPopup*)this->createPopup();
        verifyPopup->info.meType = 1;
        cPopupInfo* sub = &verifyPopup->info;
        verifyPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
        verifyPopup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        verifyPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)verifyPopup);
        break;
    }
    case kNetEvent_LobbyConnect: {
        char* names = AccountData_view;
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, names);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, names + 0x11);
        LobbyMan_mLobbyMan->authenticate();
        break;
    }
    case kNetEvent_Authentication:
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(id, eventData);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onVerifyPopupEvent__13cFEStateLoginPvi);
#ifdef SKIP_ASM
static inline void* GetSession_001BF378()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the login's "verify" popup (cFEStateLogin's vtable slot 33): Cancel or back logs out.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it makes sure BuddyMan exists and is started
 * (BuddyMan::createInstance, BuddyMan_isLoggedIn, BuddyMan::reconnect), logs it out (BuddyMan::disconnect) and
 * disconnects the lobby (LobbyMan::disconnect) before running cFEStateNet::onPopupEvent; other events only run
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateLogin::onVerifyPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        ((BuddyMan*)GetSession_001BF378())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    } else {
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onAccountMemPopupEvent__13cFEStateLoginP8cUIStatei);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Popup handler for the 0x82C popup (account memory card) of the login screen: after OK, refreshes the login menu.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet::onPopupEvent, then re-runs the state's onWidgetCreate (virtual slot 18)
 * on the widgets "TextUseAccount", "TextDelectAccount", "1rectangle" and "4rectangle" when present, and when
 * "Menu0000"'s selected item (mpSelected) has bit 5 (mStatic) set in its mAttr selects item 1 instead. Other events
 * only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateLogin::onAccountMemPopupEvent(cUIState* popup, int kind)
{
    if (kind == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        {
            cUIThing* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextUseAccount"));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("TextDelectAccount"));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("1rectangle"));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        {
            cUIThing* widget = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("4rectangle"));
            if (widget) {
                onWidgetCreate(widget);
            }
        }
        cUIMenu* menu = static_cast<cUIMenu*>(mpScreen->getObjectByHashName(GetHashValue32("Menu0000")));
        if (((void*)menu)) {
            cUIThing* item = menu->mpSelected;
            if (item && item->mAttr.isStatic()) {
                menu->setSelectedByIndex(1);
            }
        }
    } else {
        cFEStateNet::onPopupEvent(popup, kind);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onNetConfigPopupEvent__13cFEStateLoginP8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001BF5A8()
{
    if (BuddyMan_mBuddyMan == 0) {
        BuddyMan::createInstance();
    }
    if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
        BuddyMan_mBuddyMan->reconnect();
    }
    if (BuddyMan_mBuddyMan == 0) {
        LobbyMan_mLobbyMan->disconnect();
    }
    return BuddyMan_mBuddyMan;
}

/**
 * Popup handler for the login screen's 0x848 popup: option 1 leaves for the network configuration screen and logs off.
 *
 * On kONSCREENPOPUPOPTION0 it sets mLeavingOnline and switches to a new cFEStateNetConfig (cMemMan_alloc 0x91C,
 * cFEStateNet::pushState); when the switch is accepted it makes sure BuddyMan exists and is started, logs it out
 * (BuddyMan::disconnect), disconnects the lobby (LobbyMan::disconnect) and calls cConnMan::disconnect(lobbyman_getConnMan(), 0).
 * cFEStateNet::onPopupEvent is not run for kONSCREENPOPUPOPTION0. Every other event only runs
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateLogin::onNetConfigPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
        mLeavingOnline = 1;
        if (pushState(new ("cFEStateNetConfig", 0, 0) cFEStateNetConfig(mpEngine))) {
            ((BuddyMan*)GetSession_001BF5A8())->disconnect();
            LobbyMan_mLobbyMan->disconnect();
            ((cConnMan*)lobbyman_getConnMan())->disconnect(0);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatelogin", onPopupEvent__13cFEStateLoginP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on the login screen to the handler for that popup's id.
 *
 * 0x80E goes to onVerifyPopupEvent (its slot 33), 0x82C (account memory card) to cFEStateLogin::onAccountMemPopupEvent, 0x848 to cFEStateLogin::onNetConfigPopupEvent, any other to the
 * cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateLogin::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2062:
        onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2120:
        this->onNetConfigPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", onWidgetEvent__13cFEStateLoginP8cUIThingUi);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d)
extern "C" void sprintf2(void* dst, const char* fmt, const unsigned short* a, const unsigned short* b);

static inline unsigned short* Loc1BF758(char* name)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(name));
}

/**
 * Handles the online login screen: logs in with the saved account, creates or links one, manages it on the card, or
 * offers to disconnect.
 *
 * A null widget is ignored. kONNEXT by the widget's id (+0x18): 0 copies SSXApp->UserName and Password into
 * LobbyMan_mLobbyMan's strings at +0x48 / +0x4C and calls LobbyMan::connect(LobbyMan_mLobbyMan, 0); 2 switches
 * (cFEStateNet::pushState) to a new cFEStateCreateStep1 (mode 1); 1 to a new cFEUseExistingAccount; 3 pushes a
 * cFEStateNetAccountMem popup (mode 3, miMiscData 0x82C). kONPREV (back) frees mpustrDisconnect and rebuilds it as
 * "kT_POPUPCMNDisconnecting" + "kT_POPUPCMNDisconnect" ("%s%s"), then asks it with yes / no (id 0x848, default
 * no); when the allocation fails the popup shows "kT_POPUPCMNDisconnect" by id instead. kONMISC switches to a new
 * cFEStateOnlineAgreement (miMiscData 18); the rest go to the cFEStateNet handler cFEStateNet::onWidgetEvent. The subclass vtable
 * cFEStateRelogin_vtbl uses this handler too.
 *
 * @param popup  the widget (On Tour pWidget; not a popup despite the name); null is ignored
 * @param kind  the widget event (On Tour Event)
 */
void cFEStateLogin::onWidgetEvent(cUIThing* popup, unsigned int kind)
{
    if (((void*)popup) == 0) {
        return;
    }
    switch (kind) {
    case cUIState::kONNEXT:
        switch (popup->mMiscData) {
        case 0:
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, SSXApp->UserName.Str);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, SSXApp->Password.Str);
            LobbyMan_mLobbyMan->connect(0);
            break;
        case 2:
            pushState(new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 1));
            break;
        case 1:
            pushState(new ("cFEUseExistingAccount", 0, 0) cFEUseExistingAccount(mpEngine));
            break;
        case 3: {
            cUIState* newState = new ("cFEStateNetAccountMem", 0, 0) cFEStateNetAccountMem(mpEngine, this, 3, 0, 0);
            newState->miMiscData = 2092;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(newState);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        if (mpustrDisconnect != 0) {
            cMemMan_free(mpustrDisconnect);
            mpustrDisconnect = 0;
        }
        unsigned short* bodyText = Loc1BF758("kT_POPUPCMNDisconnecting");
        char* title = "kT_POPUPCMNDisconnect";
        unsigned short* titleText = Loc1BF758(title);
        char* sep = "%s\\\\\\\\%s";
        int len = USTR_length(bodyText) + USTR_length(titleText) + (int)strlen(sep) + 1;
        mpustrDisconnect = (unsigned short*)operator_new(len * 2, "cFEStateLogin", 0x100, 0);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &newPopup->info;
        if (mpustrDisconnect != 0) {
            sprintf2(mpustrDisconnect, sep, bodyText, titleText);
            newPopup->info.mtMessage.pustr = (const unsigned short*)((void*)mpustrDisconnect);
            newPopup->info.mtMessage.eType = 1;
        } else {
            newPopup->info.mtMessage.ui = GetHashValue32(title);
            newPopup->info.mtMessage.eType = 3;
        }
        sub->meType = ePopupType_2Option;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        sub->miDefaultOption = 1;
        sub->miMiscData = 2120;
        this->showPopup((cScreenPopup*)newPopup);
        break;
    }
    case cUIState::kONMISC: {
        cUIState* newState = new ("cFEStateOnlineAgreement", 0x100, 0) cFEStateOnlineAgreement(mpEngine);
        newState->miMiscData = 18;
        pushState(newState);
        break;
    }
    default:
        cFEStateNet::onWidgetEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelogin", fillHelpPopup__13cFEStateLoginP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the login-type screen (cFEStateLogin's vtable slot 25; a second vtable uses it too).
 *
 * Sets 4 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP201SelectLoginType" (popup + 0x54), the description
 * "kT_HELP201SelectLoginTypeMessage" and the options "Change highlight" (icon 3), "Select highlight" (0), "Previous"
 * (1) and "Membership agreement" (2) via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateLogin::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP201SelectLoginType");
    popup->setDescription(0, GetHashValue32("kT_HELP201SelectLoginTypeMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(3, GetHashValue32("kT_HELPCmnMembershipAgreement"), 2);
}
#endif
