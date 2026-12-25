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
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", __21cFEUseExistingAccountP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "use existing account" screen state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores cFEUseExistingAccount_vtbl and
 * mHashName 0x35, starts mszEmail as the empty string (cBXString_EmptyString), and clears unk_6D0, mpTextForgotPassword
 * and mNeedsLobby (so net messages are not filtered on this screen).
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEUseExistingAccount::cFEUseExistingAccount(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 53;
    unk_6D0 = 0;
    mpTextForgotPassword = 0;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", _$_21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Destroys the "use existing account" state: destroys its e-mail string (mszEmail); the cFEStateNet part does the rest
 * and frees it when asked.
 */
cFEUseExistingAccount::~cFEUseExistingAccount()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onCreateScreen__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Creates the "204use_existing_account" screen and clears LobbyMan's two login strings (+0x48 and +0x4C).
 *
 * Adds and plays the screen, assigns "" to both LobbyMan strings and runs the cFEStateNet hook (cFEStateNet::onCreateScreen).
 */
void cFEUseExistingAccount::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("204use_existing_account"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, "");
    cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, "");
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onUpdate__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Updates the "use existing account" state: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEUseExistingAccount::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onWidgetCreate__21cFEUseExistingAccountP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash_001AC170(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the "use existing account" widgets as the screen creates them.
 *
 * Widget ids (mMiscData, +0x18): "PairAccountName" 0, "PairPassword" 1, "TextForgotPassword" 2 (also kept in
 * mpTextForgotPassword, then setUseStaticColour(1) and setStatic(1)), "TextForgotAccount" 3, "TextOK" 4.
 * "EnterAccountName" and "EnterPassword" start empty.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEUseExistingAccount::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash_001AC170(text->mHashName, "PairAccountName")) {
        text->mMiscData = 0;
    } else if (IsHash_001AC170(text->mHashName, "PairPassword")) {
        text->mMiscData = 1;
    } else if (IsHash_001AC170(text->mHashName, "TextForgotPassword")) {
        mpTextForgotPassword = text;
        text->mMiscData = 2;
        mpTextForgotPassword->setUseStaticColour(1);
        mpTextForgotPassword->setStatic(1);
    } else if (IsHash_001AC170(text->mHashName, "TextForgotAccount")) {
        text->mMiscData = 3;
    } else if (IsHash_001AC170(text->mHashName, "EnterAccountName") ||
               IsHash_001AC170(text->mHashName, "EnterPassword")) {
        text->setAsciiString("");
    } else if (IsHash_001AC170(text->mHashName, "TextOK")) {
        text->mMiscData = 4;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", checkPasswordEntered__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Checks that a password was entered; if not, shows "kT_POPUP210PasswordMissing" (one OK, id 2061).
 *
 * Tests LobbyMan_mLobbyMan->mPassword.
 *
 * @return true when a password is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkPasswordEntered()
{
    if (strlen((LobbyMan_mLobbyMan->mPassword.Str)) == 0) {
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210PasswordMissing");
    popup->info.mtMessage.eType = 3;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = 2061;
    this->showPopup(popup);
    return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", checkAccountNameEntered__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Checks that an account name was entered; if not, shows "kT_POPUP210AccountNameMissing" (one OK, id 2061).
 *
 * Tests LobbyMan_mLobbyMan->mUserName.
 *
 * @return true when a name is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkAccountNameEntered()
{
    if (strlen((LobbyMan_mLobbyMan->mUserName.Str)) == 0) {
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    cPopupInfo* sub = &popup->info;
    popup->info.meType = 1;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210AccountNameMissing");
    popup->info.mtMessage.eType = 3;
    sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
    popup->info.miMiscData = 2061;
    this->showPopup(popup);
    return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", checkLoginFields__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Checks the login form: account name first (cFEUseExistingAccount::checkAccountNameEntered), then password (cFEUseExistingAccount::checkPasswordEntered).
 *
 * Stops at the first missing field, so only one popup is shown.
 *
 * @return 1 when both are set, else 0
 */
int cFEUseExistingAccount::checkLoginFields()
{
    bool ok = true;
    ok = ok && checkAccountNameEntered();
    ok = ok && checkPasswordEntered();
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", checkEmailEntered__21cFEUseExistingAccount);
#ifdef SKIP_ASM
/**
 * Checks that mszEmail is not empty; if it is, shows "kT_POPUP210EmailMissing" (one OK, id 2061).
 *
 * Reads the cBXString's length from its header (getData()->DataLength).
 *
 * @return true when an address is set, false when the popup was shown
 */
bool cFEUseExistingAccount::checkEmailEntered()
{
    if (mszEmail.getData()->DataLength == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210EmailMissing");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", fillHelpPopup__21cFEUseExistingAccountP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup of the "use existing account" screen (cFEUseExistingAccount's vtable entry 25).
 *
 * 3 options; title "kT_HELP204UseAnotherAccount", one description line, options ChangeHighlight (3), SelectHighlight
 * (0) and Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEUseExistingAccount::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(3);
    popup->muiScreenName = GetHashValue32("kT_HELP204UseAnotherAccount");
    popup->setDescription(0, GetHashValue32("kT_HELP204UseAnotherAccountMessage"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onWidgetMenu__21cFEUseExistingAccountP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Menu events on the "use existing account" screen: reports kONMISC as handled (0x100), any other as not (0x101).
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (On Tour Event)
 * @return 0x100 for kONMISC, else 0x101
 */
int cFEUseExistingAccount::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONMISC ? 257 : 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onWidgetEvent__21cFEUseExistingAccountP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Handles the "use existing account" widgets: name and password entry, verify, forgotten password or account, back.
 *
 * kONNEXT by widget id: 4 ("TextOK", once cFEUseExistingAccount::checkLoginFields accepts) shows a "kT_POPUP201Verify" popup with a cancel
 * option (id 0x80E), sets miRequest 4 and connects LobbyMan (LobbyMan::connect); 2 (forgot password, once cFEUseExistingAccount::checkAccountNameEntered
 * accepts) shows "kT_POPUP204RequestPassword" (id 0x812), sets miRequest 2 and connects; 3 (forgot account) shows an
 * e-mail entry popup "kT_POPUP204CheckAccount" ("kT_210EmailAddress", at most 50 characters, OK; id 0x80F); 0 and 1
 * open the keyboard (cFEStateNet::openKeyboardWithLabelID) on "EnterAccountName" / "EnterPassword" with LobbyMan's mUserName / mPassword, at
 * most 16 characters. kONPREV pushes a cFEStateNetAccountMem popup (miMiscData 0x832); kONKEYBOARDEND (keyboard done)
 * calls cFEUseExistingAccount::handleKeyboardText; the rest go to the cFEStateNet handler. The comment above it ("the network-config menu") is
 * stale.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEUseExistingAccount::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT:
        switch ((unsigned int)pWidget->mMiscData) {
        case 4: {
            if (!checkLoginFields()) {
                break;
            }
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 1;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
            popup->info.miMiscData = 2062;
            this->showPopup(popup);
            miRequest = 4;
            LobbyMan_mLobbyMan->connect(0);
            break;
        }
        case 2: {
            if (!checkAccountNameEntered()) {
                break;
            }
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 0;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204RequestPassword");
            popup->info.mtMessage.eType = 3;
            popup->info.mbReceivePrev = 0;
            popup->info.miMiscData = 2066;
            this->showPopup(popup);
            miRequest = 2;
            LobbyMan_mLobbyMan->connect(0);
            break;
        }
        case 3: {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = -1;
            popup->info.miMaxChars = 50;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204CheckAccount");
            popup->info.mtMessage.eType = 3;
            popup->info.mtEntryBoxTitle.ui = GetHashValue32("kT_210EmailAddress");
            popup->info.mtEntryBoxTitle.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2063;
            this->showPopup(popup);
            break;
        }
        case 0: {
            void* obj = mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
            if (obj == 0) {
                break;
            }
            char* inputText = LobbyMan_mLobbyMan->mUserName.Str;
            this->openKeyboardWithLabelID(obj, GetHashValue32("kT_204AccountName"), inputText, 0, 6, 0x10);
            mpKeyboard->mbDisableForFirst = 1;
            mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
            mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            break;
        }
        case 1: {
            void* obj = mpScreen->getObjectByHashName(GetHashValue32("EnterPassword"));
            if (obj == 0) {
                break;
            }
            char* inputText = LobbyMan_mLobbyMan->mPassword.Str;
            this->openKeyboardWithLabelID(obj, GetHashValue32("kT_210Password"), inputText, 1, 7, 0x10);
            mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            break;
        }
        }
        break;
    case cUIState::kONPREV: {
        cFEStateNetAccountMem* popup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
        popup->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case cUIState::kONKEYBOARDEND:
        handleKeyboardText();
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onPopupEvent__21cFEUseExistingAccountP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onEmailEntryPopupEvent__21cFEUseExistingAccountP12cScreenPopupi(cFEUseExistingAccount* self, cScreenPopup* a1, int a2);
extern "C" void onVerifyingPopupEvent__21cFEUseExistingAccountP8cUIStatei(cFEUseExistingAccount* self, cUIState* a1, int a2);
extern "C" void onAccountMemPopupEvent__21cFEUseExistingAccountP8cUIStatei(cFEUseExistingAccount* self, cUIState* a1, int a2);
extern "C" void onSaveAccountPopupEvent__21cFEUseExistingAccountP8cUIStatei(cFEUseExistingAccount* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the "use existing account" screen to the handler for that popup's id.
 *
 * By the popup's miMiscData (+0x18): 0x80E (verify) cFEUseExistingAccount::onVerifyingPopupEvent, 0x80F (forgot account) cFEUseExistingAccount::onEmailEntryPopupEvent, 0x82C (the
 * account memory-card popup) cFEUseExistingAccount::onAccountMemPopupEvent, 0x81E (save account) cFEUseExistingAccount::onSaveAccountPopupEvent, any other the cFEStateNet handler
 * (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEUseExistingAccount::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2062:
        this->onVerifyingPopupEvent(pPopup, Event);
        break;
    case 2063:
        this->onEmailEntryPopupEvent((cScreenPopup*)pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    case 2078:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onEmailEntryPopupEvent__21cFEUseExistingAccountP12cScreenPopupi);
#ifdef SKIP_ASM
/**
 * Handles the "check account" e-mail entry popup (id 2063): OK asks the server to mail the account name.
 *
 * On kONSCREENPOPUPOPTION0 it closes the popup, copies the typed address (the popup's mszInputText, +0x2B0) into
 * mszEmail, shows the button-less "kT_POPUP204RequestAccount" popup (id 2064, no back) and, when the address is not
 * empty (cFEUseExistingAccount::checkEmailEntered, which otherwise replaces that popup), sets miRequest to 3 and connects to the lobby
 * (LobbyMan::connect(.., 0)); cFEUseExistingAccount::onNetEvent sends the request once connected. Other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onEmailEntryPopupEvent(cScreenPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        int three = 3;
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cBXString_operatorE1(&mszEmail, popup->mszInputText.Str);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 0;
        newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP204RequestAccount");
        newPopup->info.mtMessage.eType = three;
        newPopup->info.mbReceivePrev = 0;
        newPopup->info.miMiscData = 2064;
        this->showPopup((cScreenPopup*)newPopup);
        if (checkEmailEntered() != 0) {
            miRequest = three;
            LobbyMan_mLobbyMan->connect(0);
        }
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onVerifyingPopupEvent__21cFEUseExistingAccountP8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001ACA88()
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
 * Handles the "verifying" popup (id 2062): Cancel or back disconnects from the buddy and lobby servers.
 *
 * On kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it calls BuddyMan::disconnect on BuddyMan (created or reconnected on demand)
 * and LobbyMan::disconnect on LobbyMan_mLobbyMan; every event then goes to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onVerifyingPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        ((BuddyMan*)GetSession_001ACA88())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNet::onPopupEvent(popup, event);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onAccountMemPopupEvent__21cFEUseExistingAccountP8cUIStatei);
#ifdef SKIP_ASM
extern "C" void* __21cFEStateSelectPersonaP9cUIEngine(cFEStateSelectPersona* self, cUIEngine* a1);

/**
 * Handles the account memory-card popup (id 2092): continue to persona select, or ask to save the account.
 *
 * Options 0 and 1 (kONSCREENPOPUPOPTION0/1) clear mbAskSave, close the popup and push a new cFEStateSelectPersona
 * (cFEStateNet::pushState). kONSCREENPOPUPOPTION2 sets mbAskSave. On kONPOPUPDESTROY, when mbAskSave is set, shows the
 * "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default option 0, no back); mbAskSave is then cleared. Everything
 * also reaches cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onAccountMemPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0:
    case cUIState::kONSCREENPOPUPOPTION1:
        mbAskSave = 0;
        cFEStateNet::onPopupEvent(popup, kind);
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbAskSave = 1;
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION2);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (mbAskSave != 0) {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            newPopup->info.meType = 2;
            cPopupInfo* sub = &newPopup->info;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            newPopup->info.miMiscData = 2078;
            newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
            newPopup->info.mtMessage.eType = 3;
            newPopup->info.miDefaultOption = 0;
            newPopup->info.mbReceivePrev = 0;
            this->showPopup((cScreenPopup*)newPopup);
        }
        mbAskSave = 0;
        cFEStateNet::onPopupEvent(popup, cUIState::kONPOPUPDESTROY);
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onSaveAccountPopupEvent__21cFEUseExistingAccountP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the "save account?" popup (id 2078): Yes opens the memory-card save, No or back goes to persona select.
 *
 * Yes (kONSCREENPOPUPOPTION0) closes it and pushes a cFEStateNetAccountMem popup (mode 1, LobbyMan's mUserName and
 * mPassword) with id 2092 (handled by cFEUseExistingAccount::onAccountMemPopupEvent). No (kONSCREENPOPUPOPTION1) or back (kONSCREENPOPUPPREV)
 * pushes a new cFEStateSelectPersona through cFEStateNet::pushState without
 * closing the popup here. Other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEUseExistingAccount::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0) cFEStateNetAccountMem(mpEngine,
                ((cFEStateNet*)this), 1, (LobbyMan_mLobbyMan->mUserName.Str), (LobbyMan_mLobbyMan->mPassword.Str));
        accountMem->miMiscData = 2092;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV:
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", handleKeyboardText__21cFEUseExistingAccount);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Takes the text typed in the login keyboard: the account name (keyboard id 6) or the password (id 7).
 *
 * 6: shows it in "EnterAccountName", makes "TextForgotPassword" selectable only once a name is entered (its vtable
 * entry 8, setStatic, with 0 / 1) and stores it in LobbyMan_mLobbyMan->mUserName. 7: when "EnterPassword" exists, masks
 * it (cFEStateNet::setMaskedText) into mpKeyboardText, and stores it in mPassword. Both stores construct over the old cBXString
 * (cBXString_operatorE1).
 */
void cFEUseExistingAccount::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch (keyboard->miMiscData) {
    case 6: {
        const char* name = keyboard->mszEditString;
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
        if (text != 0) {
            text->setAsciiString(name);
        }
        if ((int)strlen(name) != 0) {
            mpTextForgotPassword->setStatic(0);
        } else {
            mpTextForgotPassword->setStatic(1);
        }
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, name);
        break;
    }
    case 7: {
        const char* name = keyboard->mszEditString;
        if ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterPassword")) != 0) {
            this->setMaskedText(name);
            mpKeyboardText->setAsciiString((char*)&mszMaskedText);
        }
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, name);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onNetEvent__21cFEUseExistingAccountiPv);
#ifdef SKIP_ASM
/**
 * Handles online events on the "use existing account" screen (cFEUseExistingAccount's vtable entry 31).
 *
 * kNetEvent_LobbyConnect (connected to the lobby) sends the pending miRequest: 2 lost password for mUserName
 * (LobbyMan::requestLostPassword), 3 lost account name for mszEmail (LobbyMan::requestLostAccount), 4 the login (LobbyMan::authenticate).
 * kNetEvent_LostAccountRequestSent and kNetEvent_LostPasswordRequestSent show the "kT_POPUP204MailAccount" (id 2065) /
 * "MailPassword" (2067) OK popups. kNetEvent_Authentication (authenticated) asks "kT_POPUP204SaveAccount" Yes/No (id
 * 2078, default 0, no back). Others go to cFEStateNet::onNetEvent.
 *
 * @param id  event type
 * @param data  the event
 * @return 0, or cFEStateNet::onNetEvent's result
 */
int cFEUseExistingAccount::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_LobbyConnect:
        switch (miRequest) {
        case 2:
            LobbyMan_mLobbyMan->requestLostPassword((LobbyMan_mLobbyMan->mUserName.Str));
            break;
        case 3:
            LobbyMan_mLobbyMan->requestLostAccount(mszEmail.Str);
            break;
        case 4:
            LobbyMan_mLobbyMan->authenticate();
            break;
        }
        break;
    case kNetEvent_LostAccountRequestSent: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204MailAccount");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2065;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_LostPasswordRequestSent: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204MailPassword");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2067;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.miMiscData = 2078;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
        popup->info.mtMessage.eType = 3;
        popup->info.miDefaultOption = 0;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        break;
    }
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", __21cFEStateSelectPersonaP9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the persona-select screen state.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores mHashName 0x38 and
 * cFEStateSelectPersona_vtbl, and clears mbExistingPersona.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 */
cFEStateSelectPersona::cFEStateSelectPersona(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 0x38;
    mbExistingPersona = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetaccount", onCreateScreen__21cFEStateSelectPersona);
#ifdef SKIP_ASM
/**
 * Creates and plays the "220select_persona" screen, then runs the cFEStateNet hook (cFEStateNet::onCreateScreen).
 */
void cFEStateSelectPersona::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("220select_persona"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    this->cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onUpdate__21cFEStateSelectPersona);
#ifdef SKIP_ASM
/**
 * Updates the persona-select state: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateSelectPersona::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", createPersona__21cFEStateSelectPersonaPCc);
#ifdef SKIP_ASM
/**
 * Creates a persona with a typed name, or rejects a name shorter than 3 characters.
 *
 * Short names: "kT_POPUP220PersonaNameLength" with OK (id 2068). Otherwise the button-less
 * "kT_POPUP220SubmittingPersona" popup (id 2069, no back) and LobbyMan's create-persona request
 * LobbyMan::createPersona.
 *
 * @param name  the typed persona name
 */
void cFEStateSelectPersona::createPersona(const char* name)
{
    if ((int)strlen(name) < 3) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220PersonaNameLength");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2068;
        this->showPopup(popup);
    } else {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220SubmittingPersona");
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2069;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        LobbyMan_mLobbyMan->createPersona(name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onWidgetCreate__21cFEStateSelectPersonaP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void fillPersonaMenu__21cFEStateSelectPersonaP7cUIText(cFEStateSelectPersona* self, cUIText* text);

static inline int IsHash1AD308(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up the persona-select widgets as the screen creates them.
 *
 * "PersonaMenu" is filled by cFEStateSelectPersona::fillPersonaMenu, "EditAccount" gets id -1, "TextAccountName" shows LobbyMan's mUserName
 * and "TextESRBNotice" the "kT_220ESRBNotice" text.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateSelectPersona::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    if (IsHash1AD308(text->mHashName, "PersonaMenu")) {
        this->fillPersonaMenu(text);
    } else if (IsHash1AD308(text->mHashName, "EditAccount")) {
        text->mMiscData = -1;
    } else if (IsHash1AD308(text->mHashName, "TextAccountName")) {
        text->setAsciiString((lobbyMan->mUserName.Str));
    } else if (IsHash1AD308(text->mHashName, "TextESRBNotice")) {
        text->setUnicodeStringByID(GetHashValue32("kT_220ESRBNotice"));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", fillPersonaMenu__21cFEStateSelectPersonaP7cUIText);
#ifdef SKIP_ASM
struct cUIText;
extern "C" cUIText* getByIndex__5cListi(void* list, int i);

/**
 * Fills the persona menu's 4 rows: the account's personas, then "kT_220CreateNewPersona" in the free rows.
 *
 * Uses LobbyMan_mLobbyMan's mNumPersonas / mPersonas; each row (cList::getByIndex on the menu's list at +0x74) gets its
 * index in miMiscData and is made visible.
 *
 * @param text  the persona menu ("PersonaMenu")
 */
void cFEStateSelectPersona::fillPersonaMenu(cUIText* text)
{
    LobbyMan* lobbyMan = LobbyMan_mLobbyMan;
    int i = 0;
    for (; i < lobbyMan->mNumPersonas; i++) {
        cUIText* item = getByIndex__5cListi((char*)&text->mAttrText, i);
        item->mMiscData = i;
        item->setAsciiString(lobbyMan->mPersonas[i].Str);
        ((cUIThing*)item)->setVisible(1);
    }
    for (; i < 4; i++) {
        cUIText* item = getByIndex__5cListi((char*)&text->mAttrText, i);
        item->mMiscData = i;
        item->setUnicodeStringByID(GetHashValue32("kT_220CreateNewPersona"));
        ((cUIThing*)item)->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", fillHelpPopup__21cFEStateSelectPersonaP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the persona screen's help popup (cFEStateSelectPersona's vtable entry 25).
 *
 * 4 options; title "kT_HELP220Persona", descriptions CreateName / SelectName, options ChangeHighlight (3), DeleteName
 * (2), SelectHighlight (0), Previous (1).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateSelectPersona::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(4);
    popup->muiScreenName = GetHashValue32("kT_HELP220Persona");
    popup->setDescription(0, GetHashValue32("kT_HELP220CreateName"));
    popup->setDescription(1, GetHashValue32("kT_HELP220SelectName"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELP220DeleteName"), 2);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onWidgetEvent__21cFEStateSelectPersonaP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the persona-select widgets: choose, create or delete a persona, and back.
 *
 * kONNEXT by the row's id: -1 ("EditAccount") switches to a new cFEStateCreateStep1 (cFEStateNet::pushState); a row
 * past LobbyMan's mNumPersonas opens the keyboard titled "kT_220CreateNewPersona" (at most 12 characters) and clears
 * mbExistingPersona; an existing row selects that persona (LobbyMan::selectPersonaAt) and sets mbExistingPersona. kONPREV
 * disconnects BuddyMan (BuddyMan::disconnect) and LobbyMan (LobbyMan::disconnect) and pushes a cFEStateNetAccountMem popup (0x832).
 * kONMISC on an existing row stores it in miDeletePersona and asks "kT_POPUP220DeleteInitial" (Delete / Cancel,
 * Delete confirmed by "kT_POPUP220DeleteFinal"; id 0x816). kONKEYBOARDEND (keyboard done) creates the persona from the
 * typed name (cFEStateSelectPersona::createPersona); kONKEYBOARDCANCEL is ignored; the rest go to the cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param Event  the widget event (On Tour Event)
 */
void cFEStateSelectPersona::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    switch (Event) {
    case cUIState::kONNEXT: {
        int idx = pWidget->mMiscData;
        if (idx == -1) {
            pushState(new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 0));
            break;
        }
        if (idx >= LobbyMan_mLobbyMan->mNumPersonas) {
            this->openKeyboardWithLabelID(pWidget, GetHashValue32("kT_220CreateNewPersona"), "", 0, -1, 0xC);
            mpKeyboard->mbDisableForFirst = 1;
            mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
            mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            mbExistingPersona = 0;
        } else {
            LobbyMan_mLobbyMan->selectPersonaAt(idx);
            mbExistingPersona = 1;
        }
        break;
    }
    case cUIState::kONPREV: {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* popup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
        popup->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        break;
    }
    case cUIState::kONMISC: {
        int idx = pWidget->mMiscData;
        if (idx < 0) {
            break;
        }
        if (idx < LobbyMan_mLobbyMan->mNumPersonas) {
            miDeletePersona = idx;
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &popup->info;
            popup->info.meType = 2;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220DeleteInitial");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNDelete"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_BTNCancel"));
            sub->setPopupConfirmation2(0, GetHashValue32("kT_POPUP220DeleteFinal"), 1);
            popup->info.miDefaultOption = 1;
            popup->info.miMiscData = 2070;
            this->showPopup(popup);
        }
        break;
    }
    case cUIState::kONKEYBOARDEND:
        createPersona(mpKeyboard->mszEditString);
        break;
    case cUIState::kONKEYBOARDCANCEL:
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onPopupEvent__21cFEStateSelectPersonaP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onMessengerErrorPopupEvent__21cFEStateSelectPersonaPvi(cFEStateSelectPersona* self, void* a1, int a2);

/**
 * Hands a popup's event on the persona-select screen to the handler for that popup's id.
 *
 * By the popup's miMiscData (+0x18): 0x816 (delete persona) goes to its slot 33 (cFEStateSelectPersona::onDeletePersonaPopupEvent), 0x819 to
 * cFEStateSelectPersona::onMessengerErrorPopupEvent, any other to the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateSelectPersona::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2070:
        {
            onDeletePersonaPopupEvent(pPopup, Event);
        }
        break;
    case 2073:
        this->onMessengerErrorPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onMessengerErrorPopupEvent__21cFEStateSelectPersonaPvi);
#ifdef SKIP_ASM
/**
 * Handles the EA Messenger error popup (id 2073): OK opens the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 it closes the popup and pushes a cFEStateNetAccountMem popup (mode 0) with id 2098, whose
 * closing opens the login screen (cFEStateNet::onAccountMemPopupEvent). Other events go to cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateSelectPersona::onMessengerErrorPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onDeletePersonaPopupEvent__21cFEStateSelectPersonaPvi);
#ifdef SKIP_ASM
/**
 * Handles the delete-persona confirmation (id 2070): OK deletes persona miDeletePersona.
 *
 * cFEStateSelectPersona's vtable entry 33. On kONSCREENPOPUPOPTION0 it sends
 * LobbyMan::deletePersona(LobbyMan_mLobbyMan, miDeletePersona) (read as a pointer) before closing; every event goes to
 * cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateSelectPersona::onDeletePersonaPopupEvent(void* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        LobbyMan_mLobbyMan->deletePersona(miDeletePersona);
        cFEStateNet::onPopupEvent((cUIState*)popup, cUIState::kONSCREENPOPUPOPTION0);
    } else {
        cFEStateNet::onPopupEvent((cUIState*)popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", onNetEvent__21cFEStateSelectPersonaiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct cUIText;
extern "C" void handlePersonaError__21cFEStateSelectPersonaPv(cFEStateSelectPersona* self, void* a2);


/**
 * Handles online events on the persona screen (cFEStateSelectPersona's vtable entry 31).
 *
 * 217 shows the button-less "kT_POPUP220SelectingPersona" popup (id 2071). kNetEvent_BuddyConnect disconnects BuddyMan
 * and the lobby and shows "kT_POPUPCMNErrorEAMessenger" (OK, id 2073), then falls through (likely missing break) into
 * kNetEvent_PersonaCreated, which pops the top state (cUIStateStack::pop), and kNetEvent_PersonaDeleted, which re-runs
 * onWidgetCreate (vtable entry 18) on "PersonaMenu". kNetEvent_Error errors go to cFEStateSelectPersona::handlePersonaError, 273 pushes
 * cFEStateOnlineMainMenu, kNetEvent_RankListUpdate is ignored; anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return -1 when handled here, else cFEStateNet::onNetEvent's result
 */
int cFEStateSelectPersona::onNetEvent(int msgId, void* data)
{
    switch (msgId) {
    case 217: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 0;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220SelectingPersona");
        popup->info.mtMessage.eType = 3;
        popup->info.miMiscData = 2071;
        popup->info.mbReceivePrev = 0;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_BuddyConnect: {
        if (BuddyMan_mBuddyMan == 0) {
            BuddyMan::createInstance();
        }
        if (BuddyMan_isLoggedIn(BuddyMan_mBuddyMan) == 0) {
            BuddyMan_mBuddyMan->reconnect();
        }
        if (BuddyMan_mBuddyMan == 0) {
            LobbyMan_mLobbyMan->disconnect();
        }
        BuddyMan_mBuddyMan->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNErrorEAMessenger");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2073;
        this->showPopup(popup);
    }
    case kNetEvent_PersonaCreated:
        mpEngine->mStateStack.pop(1);
    case kNetEvent_PersonaDeleted:
        {
            onWidgetCreate((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("PersonaMenu")));
        }
        break;
    case kNetEvent_Error:
        handlePersonaError(data);
        break;
    case 273:
        pushState(new ("cFEStateOnlineMainMenu", 0, 0) cFEStateOnlineMainMenu(mpEngine));
        break;
    default:
        return cFEStateNet::onNetEvent(msgId, data);
    case kNetEvent_RankListUpdate:
        break;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetaccount", handlePersonaError__21cFEStateSelectPersonaPv);
#ifdef SKIP_ASM
/**
 * Handles a persona error event: name taken, bad length or profanity.
 *
 * 'dupl' pushes a cFEStateCreateDuplicate (third argument 0); 'inam' shows "kT_POPUP220PersonaNameLength" (id 2072);
 * 'filt' shows "kT_POPUPCMNProfanityPersona" (id 2072) for a new persona or "kT_POPUPCMNProfanity" (id 2109, back to
 * the login screen) when mbExistingPersona is set. Other codes go to cFEStateNet::onNetEvent.
 *
 * @param msgPtr  the error event (code at +0x8)
 */
void cFEStateSelectPersona::handlePersonaError(void* msgPtr)
{
    online_ErrorEvent* msg = (online_ErrorEvent*)((void*)msgPtr);
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_dupl:
        pushState(new ("cFEStateCreateDuplicate", 0, 0) cFEStateCreateDuplicate(mpEngine, 0));
        break;
    case kLobbyErr_inam:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP220PersonaNameLength");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2072;
            this->showPopup(popup);
        }
        break;
    case kLobbyErr_filt:
        {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            if (mbExistingPersona == 0) {
                popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNProfanityPersona");
                popup->info.mtMessage.eType = 3;
                popup->info.miMiscData = 2072;
            } else {
                popup->info.mtMessage.ui = GetHashValue32("kT_POPUPCMNProfanity");
                popup->info.mtMessage.eType = 3;
                popup->info.miMiscData = 2109;
            }
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            this->showPopup(popup);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif
