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
#include "fe/ovstate.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "fe/festatemainmenu.h"
#include "fe/festateruleselect.h"

#ifdef SKIP_ASM
extern "C" int BuddyMan_isLoggedIn(void* self);
extern "C" void* cBXString_operatorE1(void* self, const char* str);
extern "C" void* cBXString_operatorE(void* self, void* other);
extern "C" int addEntryByStringID__10cUIListBoxUiPv(void* box, int id, int a2);
extern "C" void setCurrentEntryByIndex__10cUIListBoxi(void* self, int a1);
extern "C" void* __23cFEStateCreateDuplicateP9cUIEnginei(cFEStateCreateDuplicate* self, cUIEngine* a1, int a2);
extern "C" unsigned char cUIListBox_addEntryByAsciiString(void* self, const char* text, int data);
struct cBXString;
extern "C" void deleteAllEntries__10cUIListBox(void* self);
struct cUIText;
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", __19cFEStateCreateStep1P9cUIEnginei);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs step 1 of the online account creation (or editing) screen.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet, no parent), stores cFEStateCreateStep1_vtbl, clears
 * mpStaticContinue and mNeedsLobby, points the saved password, confirmation and mail texts at cBXString_EmptyString (an
 * empty string), stores @p bNewAccount in mbEditAccount and mHashName 0x4D when it is set, else 0x50. Despite the
 * field's name a nonzero flag means a new account: the callers pass 1 from "create account"
 * (cFEStateLogin::onWidgetEvent, cFEStateOnlineAgreement id 0x14, Step2's back) and the screen then uses LobbyMan's
 * mNewAccount form.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 * @param bNewAccount  nonzero to create a new account, 0 to edit the logged-in one (stored in mbEditAccount)
 */
cFEStateCreateStep1::cFEStateCreateStep1(cUIEngine* pEngine, int bNewAccount) : cFEStateNet(pEngine, 0)
{
    mpStaticContinue = 0;
    if (bNewAccount != 0) {
        mHashName = 77;
    } else {
        mHashName = 80;
    }
    mbEditAccount = bNewAccount;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Opens the "210create_step1" screen on the account being edited or created.
 *
 * Points mpAccount at LobbyMan's mNewAccount form (+0x260) when mbEditAccount is set, else at the logged-in
 * mAccount (+0x2B0): a nonzero flag means creating (fe/festatenetcreate.h's note on mpAccount says the reverse).
 * Adds the screen by hash into mpScreen, plays its frame 0 and calls cFEStateNet::onCreateScreen (an empty cFEStateNet hook).
 */
void cFEStateCreateStep1::onCreateScreen()
{
    if (mbEditAccount != 0) {
        mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    } else {
        mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mAccount);
    }
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("210create_step1"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    // retail calls cFEStateNet::onCreateScreen directly (not virtually)
    cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Runs one frame of account creation step 1: only the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateCreateStep1::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onGainTransition__19cFEStateCreateStep1b);
#ifdef SKIP_ASM
extern "C" bool isFormFilled__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void showAccountName__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void showPassword__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void showConfirmPassword__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void showEmail__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void selectInformOption__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void selectShareInfoOption__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void saveAccountFields__19cFEStateCreateStep1(cFEStateCreateStep1* self);

/**
 * Fills account creation step 1's boxes the first time it gains focus and enables Continue when the form is
 * complete.
 *
 * On the first time it fills the name, password, confirmation, e-mail and the two yes/no boxes (cFEStateCreateStep1::showAccountName ..
 * cFEStateCreateStep1::selectInformOption), saves the account's fields (cFEStateCreateStep1::saveAccountFields) and sets mpStaticContinue's slot 8 with
 * !cFEStateCreateStep1::isFormFilled(self) (the "all four strings set" check).
 *
 * @param bFirstTime  nonzero on the first transition (On Tour bFirstTime)
 * @return always 0
 */
bool cFEStateCreateStep1::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        this->showAccountName();
        this->showPassword();
        this->showConfirmPassword();
        this->showEmail();
        this->selectShareInfoOption();
        this->selectInformOption();
        this->saveAccountFields();
        cUIText* obj = mpStaticContinue;
        if (obj != 0) {
            obj->setStatic(!this->isFormFilled());
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__19cFEStateCreateStep1P8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1B8AA0(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Sets up account creation step 1's widgets as the screen creates them.
 *
 * When mbEditAccount is 0 (editing, see below) "TextTitle" shows "kT_TITLEEditAccount" and "StaticAccountName" /
 * "EnterAccountName" are locked (slots 25 and 8 with 1), so the name cannot change. "LBInformYesNo" and
 * "LBShareInfoYesNo" become yes/no lists (cFEStateNet::fillYesNoListBox). "StaticContinue" is stored in mpStaticContinue: locked
 * the same way when mbEditAccount is set, else labelled "kT_CMNSubmit". The code thus treats a nonzero
 * mbEditAccount as creating a new account, the opposite of its name.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateCreateStep1::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (IsHash1B8AA0(text->mHashName, "TextTitle")) {
        if (mbEditAccount == 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_TITLEEditAccount"));
        }
    } else if (IsHash1B8AA0(text->mHashName, "StaticAccountName") ||
               IsHash1B8AA0(text->mHashName, "EnterAccountName")) {
        if (mbEditAccount == 0) {
            text->setUseStaticColour(1);
            text->setStatic(1);
        }
    } else if (IsHash1B8AA0(text->mHashName, "LBInformYesNo") || IsHash1B8AA0(text->mHashName, "LBShareInfoYesNo")) {
        this->fillYesNoListBox(static_cast<cUIListBox*>(pWidget), 1);
    } else if (IsHash1B8AA0(text->mHashName, "StaticContinue")) {
        if (mbEditAccount != 0) {
            text->setUseStaticColour(1);
            text->setStatic(1);
        } else {
            text->setUnicodeStringByID(GetHashValue32("kT_CMNSubmit"));
        }
        mpStaticContinue = text;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetEvent__19cFEStateCreateStep1P8cUIThingUi);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void handleKeyboardText__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" int checkForm__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void restoreAccountFields__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void submitAccountEdit__19cFEStateCreateStep1(cFEStateCreateStep1* self);
extern "C" void* __19cFEStateCreateStep2P9cUIEngine(cFEStateCreateStep2* self, cUIEngine* a1);

static inline int NameHash1B8C38(cUIThing* w)
{
    return w->mHashName;
}


/**
 * Handles account creation step 1's widget events: the text-entry keyboards, the yes/no boxes, continue and back.
 *
 * kONCHANGE: "LBInformYesNo" / "LBShareInfoYesNo" store (selected id == 1) in mpAccount->mSpam[0] / [1]. kONNEXT opens
 * the keyboard (cFEStateNet::openKeyboardWithLabelID) on the matching entry box: "StaticAccountName" -> "EnterAccountName" (mName, 16 chars,
 * keyboard +0x58 = 1, keys 0x4B and 0x35 included), "StaticPassword" (mPassword, masked), "StaticConfirmPassword"
 * (mConfirmPassword, masked), "StaticEmail" (mMail, 50 chars); "StaticContinue", once cFEStateCreateStep1::checkForm accepts the form,
 * goes on to a new cFEStateCreateStep2 when mbEditAccount is set, else submits with cFEStateCreateStep1::submitAccountEdit. kONPREV (back)
 * pushes a cFEStateNetAccountMem popup (id 0x832) when mbEditAccount is set, else restores the saved fields
 * (cFEStateCreateStep1::restoreAccountFields) and returns to cFEStateSelectPersona. kONKEYBOARDEND re-reads the boxes (cFEStateCreateStep1::handleKeyboardText) and updates
 * Continue; kONMISC opens cFEStateOnlineAgreement (miMiscData 0x14 or 0x15); kONKEYBOARDCANCEL is ignored; the rest go
 * to the cFEStateNet handler.
 *
 * @param w  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateStep1::onWidgetEvent(cUIThing* w, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONCHANGE:
        if (NameHash1B8C38(w) == GetHashValue32("LBInformYesNo") && w != 0) {
            mpAccount->mSpam[0] = ((cUIListBox*)w)->getCurrentEntryData() == 1;
        }
        if (NameHash1B8C38(w) == GetHashValue32("LBShareInfoYesNo") && w != 0) {
            mpAccount->mSpam[1] = ((cUIListBox*)w)->getCurrentEntryData() == 1;
        }
        break;
    case cUIState::kONNEXT:
        if (NameHash1B8C38(w) == GetHashValue32("StaticAccountName")) {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32("kT_210AccountName"),
                        mpAccount->mName.Str, 0, 10, 0x10);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32("StaticPassword")) {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterPassword"));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32("kT_210Password"),
                        mpAccount->mPassword.Str, 1, 11, 0x10);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32("StaticConfirmPassword")) {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterConfirmPassword"));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32("kT_210ConfirmPassword"),
                        mpAccount->mConfirmPassword.Str, 1, 12, 0x10);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32("StaticEmail")) {
            cUIText* uiText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterEmail"));
            if (uiText != 0) {
                this->openKeyboardWithLabelID(uiText, GetHashValue32("kT_210EmailAddress"),
                        mpAccount->mMail.Str, 0, 13, 50);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            }
        } else if (NameHash1B8C38(w) == GetHashValue32("StaticContinue")) {
            if (this->checkForm() != 0) {
                if (mbEditAccount != 0) {
                    pushState(new ("cFEStateCreateStep2", 0, 0) cFEStateCreateStep2(mpEngine));
                } else {
                    this->submitAccountEdit();
                }
            }
        }
        break;
    case cUIState::kONPREV:
        if (mbEditAccount != 0) {
            cUIState* newState = new ("cFEStateNetAccountMem", 0, 0) cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
            newState->miMiscData = 2098;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(newState);
        } else {
            this->restoreAccountFields();
            pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        }
        break;
    case cUIState::kONKEYBOARDEND: {
        this->handleKeyboardText();
        cUIText* staticContinue = mpStaticContinue;
        if (((char*)staticContinue) != 0) {
            staticContinue->setStatic(!this->isFormFilled());
        }
        break;
    }
    case cUIState::kONMISC: {
        cUIState* newState = new ("cFEStateOnlineAgreement", 0x100, 0) cFEStateOnlineAgreement(mpEngine);
        if (mbEditAccount != 0) {
            newState->miMiscData = 20;
        } else {
            newState->miMiscData = 21;
        }
        pushState(newState);
        break;
    }
    case cUIState::kONKEYBOARDCANCEL:
        break;
    default:
        cFEStateNet::onWidgetEvent(w, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillHelpPopup__19cFEStateCreateStep1P20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup of account-creation step 1 (cFEStateCreateStep1's vtable entry 25).
 *
 * 5 options; title "kT_HELP211CreateNewAccount", descriptions UniqueName, Password and ValidEmail, options
 * ChangeHighlight (3), ToggleHighlight (4), SelectHighlight (0), Previous (1) and MembershipAgreement (2), and the note
 * "kT_HELP211Note" (muiBottomText).
 *
 * @param popup  the cFEStateNetHelpPopup to fill
 */
void cFEStateCreateStep1::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP211CreateNewAccount");
    popup->setDescription(0, GetHashValue32("kT_HELP211UniqueName"));
    popup->setDescription(1, GetHashValue32("kT_HELP211Password"));
    popup->setDescription(2, GetHashValue32("kT_HELP211ValidEmail"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(4, GetHashValue32("kT_HELPCmnMembershipAgreement"), 2);
    popup->muiBottomText = GetHashValue32("kT_HELP211Note");
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__19cFEStateCreateStep1P8cUIStatei);
#ifdef SKIP_ASM
/**
 * Handles the "save account?" popup (id 2078) on account-creation step 1: Yes saves to the card, No goes to persona
 * select.
 *
 * Yes (kONSCREENPOPUPOPTION0) closes it and pushes a cFEStateNetAccountMem popup (mode 1, mpAccount's mName and
 * mPassword, id 2092) on the screen's state stack. No (OPTION1) or back (kONSCREENPOPUPPREV) pushes a new
 * cFEStateSelectPersona through cFEStateNet::pushState without closing the popup here. Other events go to
 * cFEStateNet::onPopupEvent. Same flow as cFEUseExistingAccount::onSaveAccountPopupEvent.
 *
 * @param popup  the popup state
 * @param kind  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateCreateStep1::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cUIState* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, this, 1, mpAccount->mName.Str, mpAccount->mPassword.Str);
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
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__19cFEStateCreateStep1P8cUIStatei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles the account memory-card popup (id 2092) on account-creation step 1: continue to persona select, or ask to
 * save again.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbSaveAccount and OPTION2 sets it (each also reaching
 * cFEStateNet::onPopupEvent). On kONPOPUPDESTROY, when mbSaveAccount is set, closes it and shows the
 * "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default 0, no back); otherwise pushes a new cFEStateSelectPersona
 * without passing kONPOPUPDESTROY on. mbSaveAccount is then cleared.
 *
 * @param popup  the popup state
 * @param event  popup event (kONSCREENPOPUPOPTION0 + chosen option, kONSCREENPOPUPPREV back, kONPOPUPDESTROY gone)
 */
void cFEStateCreateStep1::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        if (mbSaveAccount != 0) {
            cFEStateNet::onPopupEvent(popup, event);
            cScreenPopup* savePopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &savePopup->info;
            savePopup->info.meType = 2;
            savePopup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
            savePopup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            savePopup->info.miMiscData = 2078;
            savePopup->info.miDefaultOption = 0;
            savePopup->info.mbReceivePrev = 0;
            this->showPopup((cScreenPopup*)savePopup);
        } else {
            pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        }
        mbSaveAccount = 0;
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetcreate", onPopupEvent__19cFEStateCreateStep1P8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Hands a popup's event on account creation step 1 to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x81E cFEStateCreateStep1::onSaveAccountPopupEvent, 0x82C (the save-account question) cFEStateCreateStep1::onAccountMemPopupEvent;
 * any other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateStep1::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2078:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onNetEvent__19cFEStateCreateStep1iPv);
#ifdef SKIP_ASM
/**
 * Handles online events on account-creation step 1 (cFEStateCreateStep1's vtable entry 31).
 *
 * kNetEvent_AccountEdited (account edited) shows the "kT_POPUP204SaveAccount" Yes/No popup (id 2078, default 0, no
 * back); anything else goes to cFEStateNet::onNetEvent.
 *
 * @param msgId  event type
 * @param data  the event
 * @return -1 for kNetEvent_AccountEdited, else cFEStateNet::onNetEvent's result
 */
int cFEStateCreateStep1::onNetEvent(int msgId, void* data)
{
    if (msgId == kNetEvent_AccountEdited) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 2;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.miDefaultOption = 0;
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2078;
        this->showPopup(popup);
        return -1;
    }
    return cFEStateNet::onNetEvent(msgId, data);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isFormFilled__19cFEStateCreateStep1);
#ifdef SKIP_ASM
// The cBXString's length is non-zero.
static inline bool has_9558(char*& s)
{
    return ((cBXString*)&s)->getData()->DataLength != 0;
}

/**
 * Tells whether the account form's name, password, confirmation and e-mail are all filled in.
 *
 * Tests the cBXString lengths of mpAccount's mName, mPassword, mConfirmPassword and mMail in that order.
 *
 * @return true when none is empty
 */
bool cFEStateCreateStep1::isFormFilled()
{
    tLobbyAccount* account = mpAccount;
    bool ok = true;
    ok = ok && has_9558(account->mName.Str);
    ok = ok && has_9558(account->mPassword.Str);
    ok = ok && has_9558(account->mConfirmPassword.Str);
    ok = ok && has_9558(account->mMail.Str);
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showAccountName__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the form's account name (mpAccount->mName) in "EnterAccountName".
 */
void cFEStateCreateStep1::showAccountName()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
    if (text != 0) {
        text->setAsciiString(*(const char**)mpAccount);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetcreate", showPassword__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the form's password masked with '*' (cFEStateNet::setMaskedText into mszMaskedText) in "EnterPassword".
 */
void cFEStateCreateStep1::showPassword()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterPassword"));
    if (text != 0) {
        this->setMaskedText(mpAccount->mPassword.Str);
        text->setAsciiString((char*)&mszMaskedText);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/festatenetcreate", showConfirmPassword__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the form's password confirmation (mpAccount->mConfirmPassword) masked with '*' in "EnterConfirmPassword".
 */
void cFEStateCreateStep1::showConfirmPassword()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterConfirmPassword"));
    if (text != 0) {
        this->setMaskedText(mpAccount->mConfirmPassword.Str);
        text->setAsciiString((char*)&mszMaskedText);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showEmail__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void setFittedText__19cFEStateCreateStep1P7cUITextPc(cFEStateCreateStep1* self, cUIText* text, char* str);

/**
 * Shows the form's e-mail address in "EnterEmail", shortened to fit (cFEStateCreateStep1::setFittedText), when it is not empty.
 */
void cFEStateCreateStep1::showEmail()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterEmail"));
    if (text != 0) {
        char* email = mpAccount->mMail.Str;
        if (mpAccount->mMail.getData()->DataLength != 0) {
            setFittedText(text, email);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectInformOption__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;
extern "C" int cUIListBox_getEntryByData(void* self, int key, unsigned char* out);

/**
 * Selects the "LBInformYesNo" entry matching mpAccount->mSpam[0] (data 1 when set, 0 when not).
 */
void cFEStateCreateStep1::selectInformOption()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBInformYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mSpam[0] != 0, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectShareInfoOption__19cFEStateCreateStep1);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Selects the "LBShareInfoYesNo" entry matching mpAccount->mSpam[1] (data 1 when set, 0 when not).
 */
void cFEStateCreateStep1::selectShareInfoOption()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBShareInfoYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mSpam[1] != 0, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", handleKeyboardText__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Takes the text typed in an account-creation keyboard into the account form.
 *
 * By keyboard id: 10 the name (mName, shown in mpKeyboardText), 11 the password (mPassword) and 12 the confirmation
 * (mConfirmPassword), both shown masked (cFEStateNet::setMaskedText), and 13 the e-mail (mMail), shown shortened (cFEStateCreateStep1::setFittedText)
 * when not empty and without a mpKeyboardText null check. The stores construct over the old cBXString
 * (cBXString_operatorE1).
 */
void cFEStateCreateStep1::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch ((unsigned int)keyboard->miMiscData) {
    case 11:
        if (mpKeyboardText != 0) {
            this->setMaskedText(keyboard->mszEditString);
            mpKeyboardText->setAsciiString((char*)&mszMaskedText);
        }
        cBXString_operatorE1(&mpAccount->mPassword, mpKeyboard->mszEditString);
        break;
    case 12:
        if (mpKeyboardText != 0) {
            this->setMaskedText(keyboard->mszEditString);
            mpKeyboardText->setAsciiString((char*)&mszMaskedText);
        }
        cBXString_operatorE1(&mpAccount->mConfirmPassword, mpKeyboard->mszEditString);
        break;
    case 10:
        if (mpKeyboardText != 0) {
            mpKeyboardText->setAsciiString(keyboard->mszEditString);
        }
        cBXString_operatorE1((char*)mpAccount, mpKeyboard->mszEditString);
        break;
    case 13: {
        cBXString_operatorE1(&mpAccount->mMail, keyboard->mszEditString);
        char* email = mpAccount->mMail.Str;
        if (mpAccount->mMail.getData()->DataLength != 0) {
            setFittedText(mpKeyboardText, email);
        }
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", setFittedText__19cFEStateCreateStep1P7cUITextPc);
#ifdef SKIP_ASM
struct cUIText;



static inline void Measure1B9950(cUIText* text, const char* s, tRect* out)
{
    cFont* f = (cFont*)text->getFont();
    f->textExtent(s, out, 0, f->Scale.x, f->Scale.y);
}

/**
 * Sets a text widget to a string, cut down and ended with "..." when it is wider than the widget.
 *
 * Scales the widget's font by the text's scale (+0x50) and drops characters from the end until the width fits the
 * widget's width (vtable entry 20, getSize) minus the width of "...". Copies the string into an 80-byte buffer with
 * strcpy (no length check).
 *
 * @param text  the text widget
 * @param str  the ASCII string
 */
void cFEStateCreateStep1::setFittedText(cUIText* text, char* str)
{
    int cut = 0;
    t3Vector scale = *(&text->mScale);
    tRect box;
    ((cUIThing*)text)->getSize((t3Vector*)&box);
    cFont* font = (cFont*)text->getFont();
    float sx = scale.x;
    float sy = scale.y;
    font->Scale.x = font->BaseScale.x * sx;
    font->Scale.y = font->BaseScale.y * sy;
    int i = (int)strlen(str) - 1;
    char buf[80];
    strcpy(buf, str);
    const char* ell = "...";
    tRect sz;
    tRect dots;
    Measure1B9950(text, ell, &dots);
    Measure1B9950(text, buf, &sz);
    while (box.X - dots.W < sz.W) {
        cut = 1;
        buf[i--] = 0;
        Measure1B9950(text, buf, &sz);
    }
    if (cut) {
        strcat(buf, ell);
        text->setAsciiString(buf);
    } else {
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkEmail__19cFEStateCreateStep1);
#ifdef SKIP_ASM
extern "C" bool isEmailAddress__19cFEStateCreateStep1PCc(cFEStateCreateStep1* self, const char* str);

/**
 * Checks the account form's e-mail address and shows an OK popup (id 2061) for each problem found.
 *
 * Empty: "kT_POPUP210EmailMissing"; shorter than 7: "kT_POPUP210EmailLength" (also for an empty address, so that case
 * opens two popups; likely missing else); otherwise an address cFEStateCreateStep1::isEmailAddress rejects gets "kT_POPUP210EmailInvalid". A
 * local cPopupInfo is constructed and destroyed without being used.
 *
 * @return 1 when the address passes, else 0
 */
int cFEStateCreateStep1::checkEmail()
{
    int ok = 1;
    cPopupInfo popupInfo;
    int len = strlen(mpAccount->mMail.Str);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210EmailMissing");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    if (len < 7) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210EmailLength");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (!isEmailAddress(mpAccount->mMail.Str)) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210EmailInvalid");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isEmailAddress__19cFEStateCreateStep1PCc);
#ifdef SKIP_ASM
/**
 * Returns whether a string looks like an e-mail address: 1 when it contains at least one '@' and at least one '.'.
 *
 * Positions are not checked (a '.' before the '@' passes). Only caller: the e-mail check cFEStateCreateStep1::checkEmail, on
 * mpAccount->mMail.
 *
 * @param str  the NUL-terminated text to scan
 * @return true when both characters occur, else false
 */
bool cFEStateCreateStep1::isEmailAddress(const char* str)
{
    bool hasAt = false;
    bool hasDot = false;
    int len = strlen(str);
    int i;
    for (i = 0; i < len; i++) {
        if (str[i] == '@') {
            hasAt = true;
        } else if (str[i] == '.') {
            hasDot = true;
        }
    }
    return hasAt && hasDot;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkAccountName__19cFEStateCreateStep1);
#ifdef SKIP_ASM
extern "C" bool isCharInRange__19cFEStateCreateStep1ScScSc(cFEStateCreateStep1* self, signed char val, signed char lo, signed char hi);

/**
 * Validates the account name of the create/edit account form, showing an error popup when it is not acceptable.
 *
 * Checks mpAccount->mName: empty shows "kT_POPUP210AccountNameMissing"; shorter than 4 or longer than 16 characters
 * shows "kT_POPUP210AccountNameLength"; a first character strictly between '0' and '9' (so '0' and '9' themselves pass:
 * likely bug, the test was probably meant to be inclusive), or any character that is not a space and not in 0-9, a-z or
 * A-Z (cFEStateCreateStep1::isCharInRange), shows "kT_POPUP210AccountNameInvalid". Each popup comes from cFEStateNet::createPopup (one option
 * "kT_BTNOK", message by hash id, miMiscData 0x80D) and is shown with cFEStateNet::showPopup. A local cPopupInfo is built and
 * destroyed around the checks but never used.
 *
 * @return 1 when the name is valid, 0 after showing an error popup
 */
int cFEStateCreateStep1::checkAccountName()
{
    int ok = 1;
    cPopupInfo popupInfo;
    int len = strlen(*(const char**)mpAccount);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210AccountNameMissing");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (len < 4 || len > 16) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210AccountNameLength");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else {
        signed char firstChar = (*(signed char**)mpAccount)[0];
        if (firstChar > '0') {
            if (firstChar < '9') {
                cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                popup->info.meType = 1;
                cPopupInfo* sub = &popup->info;
                popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210AccountNameInvalid");
                ok = 0;
                popup->info.mtMessage.eType = 3;
                sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
                popup->info.miMiscData = 2061;
                this->showPopup(popup);
                goto done;
            }
        }
        int i;
        for (i = 0; i < len; i++) {
            signed char chr = (*(signed char**)mpAccount)[i];
            if (chr != ' ' && !isCharInRange(chr, '0', '9') && !isCharInRange(chr, 'a', 'z')
                && !isCharInRange(chr, 'A', 'Z')) {
                ok = 0;
                cScreenPopup* popup = (cScreenPopup*)this->createPopup();
                popup->info.meType = 1;
                cPopupInfo* sub = &popup->info;
                popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210AccountNameInvalid");
                popup->info.mtMessage.eType = 3;
                sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
                popup->info.miMiscData = 2061;
                this->showPopup(popup);
                break;
            }
        }
    }
done:
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isCharInRange__19cFEStateCreateStep1ScScSc);
#ifdef SKIP_ASM
/**
 * Returns whether a character lies in an inclusive range.
 *
 * @param val  the character to test
 * @param lo  the lowest accepted character
 * @param hi  the highest accepted character
 * @return true when lo <= val <= hi, else false
 */
bool cFEStateCreateStep1::isCharInRange(signed char val, signed char lo, signed char hi)
{
    if (val <= hi && val >= lo) {
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkPassword__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Validates the password and its confirmation in the create/edit account form, showing an error popup when they fail.
 *
 * Checks mpAccount->mPassword: empty shows "kT_POPUP210PasswordMissing"; a length outside 4..16 (one unsigned compare,
 * len - 4 > 12) shows "kT_POPUP210PasswordLength"; a password different from mpAccount->mConfirmPassword (the
 * confirmation box; strcmp compares the strings) shows "kT_POPUP210PasswordMatch". The popups are built like
 * cFEStateCreateStep1::checkAccountName's (one "kT_BTNOK" option, miMiscData 0x80D, shown with cFEStateNet::showPopup); the local cPopupInfo is unused.
 *
 * @return 1 when the password is accepted, 0 after showing an error popup
 */
int cFEStateCreateStep1::checkPassword()
{
    int ok = 1;
    cPopupInfo popupInfo;
    unsigned int len = strlen(mpAccount->mPassword.Str);
    if (len == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210PasswordMissing");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (len - 4 > 12) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210PasswordLength");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    } else if (strcmp(mpAccount->mPassword.Str, mpAccount->mConfirmPassword.Str)) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP210PasswordMatch");
        ok = 0;
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkForm__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Runs the three checks of the account form in order and stops at the first failure.
 *
 * Name (cFEStateCreateStep1::checkAccountName), then password (cFEStateCreateStep1::checkPassword), then e-mail (cFEStateCreateStep1::checkEmail); each shows its own error popup.
 * cFEStateCreateStep1::onWidgetEvent continues to the next step only when this passes.
 *
 * @return 1 when every check passed, else 0
 */
int cFEStateCreateStep1::checkForm()
{
    bool ok = true;
    ok = ok && checkAccountName();
    ok = ok && checkPassword();
    ok = ok && checkEmail();
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", saveAccountFields__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Saves the account's editable fields so the edit can be undone, and clears the account's change flags.
 *
 * When mbEditAccount is 0 it copies mpAccount->mPassword, mConfirmPassword and mMail into mszSavedPassword,
 * mszSavedConfirm and mszSavedMail (cBXString_operatorE) and mSpam[0..1] into miSavedSpam; otherwise it empties the
 * three saved strings (cBXString::Reset). Either way mChangeMail, mChangePassword and mChangeSpam are set to 0. Called
 * from cFEStateCreateStep1::onGainTransition. Note the header describes the saving as happening when editing; the code
 * saves when mbEditAccount is 0.
 */
void cFEStateCreateStep1::saveAccountFields()
{
    if (mbEditAccount == 0) {
        cBXString_operatorE(&mszSavedPassword, &mpAccount->mPassword);
        cBXString_operatorE(&mszSavedConfirm, &mpAccount->mConfirmPassword);
        cBXString_operatorE(&mszSavedMail, &mpAccount->mMail);
        tLobbyAccount* account = mpAccount;
        miSavedSpam[0] = account->mSpam[0];
        miSavedSpam[1] = account->mSpam[1];
    } else {
        mszSavedPassword.Reset();
        mszSavedConfirm.Reset();
        mszSavedMail.Reset();
    }
    mpAccount->mChangeMail = 0;
    mpAccount->mChangePassword = 0;
    mpAccount->mChangeSpam = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", restoreAccountFields__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Restores the account fields saved by cFEStateCreateStep1::saveAccountFields, undoing the user's edits.
 *
 * Copies mszSavedPassword, mszSavedConfirm and mszSavedMail back into mpAccount->mPassword, mConfirmPassword and mMail
 * (cBXString_operatorE) and miSavedSpam into mpAccount->mSpam[0..1]. Called when cFEStateCreateStep1::onWidgetEvent
 * leaves the screen with "back".
 */
void cFEStateCreateStep1::restoreAccountFields()
{
    cBXString_operatorE(&mpAccount->mPassword, &mszSavedPassword);
    cBXString_operatorE(&mpAccount->mConfirmPassword, &mszSavedConfirm);
    cBXString_operatorE(&mpAccount->mMail, &mszSavedMail);
    mpAccount->mSpam[0] = miSavedSpam[0];
    mpAccount->mSpam[1] = miSavedSpam[1];
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", submitAccountEdit__19cFEStateCreateStep1);
#ifdef SKIP_ASM
extern "C" void markChangedFields__19cFEStateCreateStep1(cFEStateCreateStep1* self);

/**
 * Submits an edited account: marks what changed, then either goes straight back to persona selection or sends the edit.
 *
 * Calls cFEStateCreateStep1::markChangedFields to set the change flags. When none of mChangeMail, mChangePassword and mChangeSpam is set it
 * switches to a new cFEStateSelectPersona (cMemMan_alloc(0x6D8) + its constructor, handed to cFEStateNet::pushState). Otherwise
 * it shows a buttonless popup "kT_POPUP210EditingAccount" (miMiscData 0x81D, mbReceivePrev 0) and sends the account to
 * the lobby server with LobbyMan::editAccount (the "edit" request).
 */
void cFEStateCreateStep1::submitAccountEdit()
{
    markChangedFields();
    tLobbyAccount* account = mpAccount;
    if (account->mChangeMail == 0 && account->mChangePassword == 0 && account->mChangeSpam == 0) {
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
    } else {
        cScreenPopup* pp = (cScreenPopup*)this->createPopup();
        pp->info.meType = 0;
        pp->info.mtMessage.ui = GetHashValue32("kT_POPUP210EditingAccount");
        pp->info.mtMessage.eType = 3;
        pp->info.miMiscData = 2077;
        pp->info.mbReceivePrev = 0;
        this->showPopup((cScreenPopup*)pp);
        LobbyMan_mLobbyMan->editAccount(mpAccount);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", markChangedFields__19cFEStateCreateStep1);
#ifdef SKIP_ASM
/**
 * Sets the account's change flags for every field that differs from the copy saved by cFEStateCreateStep1::saveAccountFields.
 *
 * mChangePassword when mpAccount->mPassword differs from mszSavedPassword, mChangeMail when mMail differs from
 * mszSavedMail (both compared with strcmp), mChangeSpam when either mSpam entry differs from miSavedSpam. Flags
 * are only ever set here, never cleared.
 */
void cFEStateCreateStep1::markChangedFields()
{
    if (strcmp(mpAccount->mPassword.Str, mszSavedPassword.Str) != 0) {
        mpAccount->mChangePassword = 1;
    }
    if (strcmp(mpAccount->mMail.Str, mszSavedMail.Str) != 0) {
        mpAccount->mChangeMail = 1;
    }
    tLobbyAccount* account = mpAccount;
    if (account->mSpam[0] != miSavedSpam[0] || account->mSpam[1] != miSavedSpam[1]) {
        account->mChangeSpam = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", __19cFEStateCreateStep2P9cUIEngine);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs step 2 of online account creation ("211create_step2": birth date, gender, legal box).
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet, no parent), stores mHashName 0x4E and cFEStateCreateStep2_vtbl
 * and clears mNeedsLobby.
 *
 * @param pEngine  the UI engine (On Tour cUIState ctor pEngine)
 */
cFEStateCreateStep2::cFEStateCreateStep2(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = 78;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__19cFEStateCreateStep2);
#ifdef SKIP_ASM
extern "C" void selectBornMonth__19cFEStateCreateStep2(cFEStateCreateStep2* self);
extern "C" void selectBornDay__19cFEStateCreateStep2(cFEStateCreateStep2* self);
extern "C" void selectBornYear__19cFEStateCreateStep2(cFEStateCreateStep2* self);
extern "C" void selectGender__19cFEStateCreateStep2(cFEStateCreateStep2* self);
extern "C" void selectLegalAccepted__19cFEStateCreateStep2(cFEStateCreateStep2* self);


/**
 * Opens the "211create_step2" screen on LobbyMan's new-account form and fills its boxes.
 *
 * Clears mbScreenReady, points mpAccount at LobbyMan's mNewAccount (+0x260), adds and plays the screen, clears the
 * form's mLegalAccepted and unk_6DC, fills the boxes (cFEStateCreateStep2::selectBornMonth .. cFEStateCreateStep2::selectLegalAccepted), runs the empty hook
 * cFEStateNet::onCreateScreen and sets mbScreenReady.
 */
void cFEStateCreateStep2::onCreateScreen()
{
    mbScreenReady = 0;
    mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName((this), GetHashValue32("211create_step2"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mpAccount->mLegalAccepted = 0;
    unk_6DC = 0;
    this->selectBornMonth();
    this->selectBornDay();
    this->selectBornYear();
    this->selectGender();
    this->selectLegalAccepted();
    cFEStateNet::onCreateScreen();
    mbScreenReady = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__19cFEStateCreateStep2);
#ifdef SKIP_ASM
/**
 * Runs one frame of account creation step 2: only the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateCreateStep2::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__19cFEStateCreateStep2P8cUIThing);
#ifdef SKIP_ASM
extern "C" void fillGenderListBox__19cFEStateCreateStep2P10cUIListBoxi(cFEStateCreateStep2* self, cUIListBox* box, int flag);
extern "C" void fillMonthListBox__19cFEStateCreateStep2P10cUIListBoxi(cFEStateCreateStep2* self, cUIListBox* box, int a2);
extern "C" void fillYearListBox__19cFEStateCreateStep2P10cUIListBoxi(cFEStateCreateStep2* self, cUIListBox* box, int value);
extern "C" void fillDayListBox__19cFEStateCreateStep2P7cUITextiii(cFEStateCreateStep2* self, cUIText* box, int a2, int a3, int a4);

static inline int IsHash1BA500(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Fills account creation step 2's list boxes as the screen creates them.
 *
 * "LBLegalYesNo" becomes a yes/no list (cFEStateNet::fillYesNoListBox, default 0), "LBMonth" the months (cFEStateCreateStep2::fillMonthListBox), "LBDay"
 * the days of month 1 of 1985 (cFEStateCreateStep2::fillDayListBox), "LBYear" the years from 1985 (cFEStateCreateStep2::fillYearListBox) and "LBGender" the
 * genders (cFEStateCreateStep2::fillGenderListBox).
 *
 * @param box  the widget being created (On Tour pWidget)
 */
void cFEStateCreateStep2::onWidgetCreate(cUIThing* box)
{
    if (IsHash1BA500(box->mHashName, "LBLegalYesNo")) {
        this->fillYesNoListBox((cUIListBox*)box, 0);
    } else if (IsHash1BA500(box->mHashName, "LBMonth")) {
        this->fillMonthListBox((cUIListBox*)box, 1);
    } else if (IsHash1BA500(box->mHashName, "LBDay")) {
        this->fillDayListBox((cUIText*)box, 1, 1985, 1);
    } else if (IsHash1BA500(box->mHashName, "LBYear")) {
        this->fillYearListBox((cUIListBox*)box, 1985);
    } else if (IsHash1BA500(box->mHashName, "LBGender")) {
        this->fillGenderListBox((cUIListBox*)box, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetEvent__19cFEStateCreateStep2P8cUIThingUi);
#ifdef SKIP_ASM
struct cUIText;
extern "C" void setEntryByAsciiString__10cUIListBoxUcPCcPv(void* box, int index, const char* str, int a3);
extern "C" void submitAccount__19cFEStateCreateStep2i(cFEStateCreateStep2* self, int a1);

static inline int IsHash_001BA618(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Handles account creation step 2's widget events: the birth-date, gender and legal boxes, submit and back.
 *
 * kONCHANGE (only once mbScreenReady is set) copies the box's selected id into the form: "LBMonth" mBornMonth, "LBYear"
 * mBornYear (row + 1900, shown with "%d" in row 0; also resets mParentMail), both refilling "LBDay" for the month and
 * year (cFEStateCreateStep2::fillDayListBox); "LBDay" mBornDay, "LBGender" mGender and "LBLegalYesNo" mLegalAccepted (id == 1). kONNEXT on
 * "StaticSubmit" submits (cFEStateCreateStep2::submitAccount(self, 1)) once cFEStateCreateStep2::canSubmit accepts the form. kONPREV returns to a new
 * cFEStateCreateStep1 (flag 1); kONMISC opens cFEStateOnlineAgreement with miMiscData 0x16; the rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget)
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateStep2::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* obj = pWidget;
    switch (msg) {
    case cUIState::kONCHANGE:
        if (mbScreenReady != 0) {
            if (IsHash_001BA618(obj->mHashName, "LBMonth")) {
                mpAccount->mBornMonth = ((cUIListBox*)obj)->getCurrentEntryData();
                cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    this->fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (IsHash_001BA618(obj->mHashName, "LBYear")) {
                char buf[16];
                mpAccount->mBornYear = ((cUIListBox*)obj)->mCurrentEntry + 1900;
                sprintf(buf, "%d", mpAccount->mBornYear);
                ((cUIListBox*)obj)->setEntryByAsciiString(0, buf, 0);
                mpAccount->mParentMail.Reset();
                cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    this->fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (IsHash_001BA618(obj->mHashName, "LBDay")) {
                mpAccount->mBornDay = ((cUIListBox*)obj)->getCurrentEntryData();
            }
            if (IsHash_001BA618(obj->mHashName, "LBGender")) {
                mpAccount->mGender = ((cUIListBox*)obj)->getCurrentEntryData();
            }
            if (IsHash_001BA618(obj->mHashName, "LBLegalYesNo")) {
                mpAccount->mLegalAccepted = ((cUIListBox*)obj)->getCurrentEntryData() == 1;
            }
        }
        break;
    case cUIState::kONNEXT:
        if (IsHash_001BA618(obj->mHashName, "StaticSubmit")) {
            if (this->canSubmit()) {
                this->submitAccount(1);
            }
        }
        break;
    case cUIState::kONPREV:
        pushState(new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 1));
        break;
    case cUIState::kONMISC: {
        cUIState* agreement = new ("cFEStateOnlineAgreement", 0x100, 0) cFEStateOnlineAgreement(mpEngine);
        agreement->miMiscData = 22;
        pushState(agreement);
        break;
    }
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillHelpPopup__19cFEStateCreateStep2P20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the account-creation screen (vtable slot 25 of cFEStateCreateStep2_vtbl).
 *
 * Sets 5 help options (cFEStateNetHelpPopup::setNumHelpOptions), the title "kT_HELP211CreateNewAccount" (muiScreenName), three description lines
 * ("kT_HELP211UniqueName", "kT_HELP211Password", "kT_HELP211ValidEmail", cFEStateNetHelpPopup::setDescription), the options "Change", "Toggle"
 * and "Select highlight", "Previous" and "Membership agreement" with icons 3, 4, 0, 1, 2 (cFEStateNetHelpPopup::setOption), and the note
 * "kT_HELP211Note" (muiBottomText). All texts are localisation hash ids (GetHashValue32).
 *
 * @param popup  the help popup to fill
 */
void cFEStateCreateStep2::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP211CreateNewAccount");
    popup->setDescription(0, GetHashValue32("kT_HELP211UniqueName"));
    popup->setDescription(1, GetHashValue32("kT_HELP211Password"));
    popup->setDescription(2, GetHashValue32("kT_HELP211ValidEmail"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), 4);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), 1);
    popup->setOption(4, GetHashValue32("kT_HELPCmnMembershipAgreement"), 2);
    popup->muiBottomText = GetHashValue32("kT_HELP211Note");
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", submitAccount__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
/**
 * Shows the "submitting" popup and starts sending the new account to the lobby server.
 *
 * The buttonless popup says "kT_POPUP211Submitting" (miMiscData 0x820, mbReceivePrev 0). With @p connectFirst set it connects to
 * the lobby first (LobbyMan::connect(LobbyMan_mLobbyMan, 0)); otherwise it sends the account form at LobbyMan + 0x260
 * directly (LobbyMan::createAccount, the create-account request). cFEStateCreateStep2::onWidgetEvent passes 1, cFEStateCreateStep2::onParentEmailPopupEvent 0.
 *
 * @param connectFirst  nonzero to connect first; 0 to send the account now
 */
void cFEStateCreateStep2::submitAccount(int connectFirst)
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211Submitting");
    popup->info.mtMessage.eType = 3;
    popup->info.mbReceivePrev = 0;
    popup->info.miMiscData = 2080;
    this->showPopup(popup);
    if (connectFirst != 0) {
        LobbyMan_mLobbyMan->connect(0);
    } else {
        LobbyMan_mLobbyMan->createAccount(&LobbyMan_mLobbyMan->mNewAccount);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onPopupEvent__19cFEStateCreateStep2P8cUIStateUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void onSaveAccountPopupEvent__19cFEStateCreateStep2P8cUIStateUi(cFEStateCreateStep2* self, cUIState* a1, unsigned int a2);
extern "C" void onParentEmailPopupEvent__19cFEStateCreateStep2P12cScreenPopupi(cFEStateCreateStep2* self, cScreenPopup* a1, int a2);
extern "C" void onInvalidParentEmailPopupEvent__19cFEStateCreateStep2P8cUIStatei(cFEStateCreateStep2* self, cUIState* a1, int a2);
extern "C" void onVerifyPopupEvent__19cFEStateCreateStep2P8cUIStatei(cFEStateCreateStep2* self, cUIState* a1, int a2);
extern "C" void onAccountMemPopupEvent__19cFEStateCreateStep2P8cUIStatei(cFEStateCreateStep2* self, cUIState* a1, int a2);
/**
 * Hands a popup's event on account creation step 2 to the handler for that popup's message id.
 *
 * The id is the popup's miMiscData (+0x18): 0x81F cFEStateCreateStep2::onSaveAccountPopupEvent, 0x821 cFEStateCreateStep2::onParentEmailPopupEvent, 0x822 cFEStateCreateStep2::onInvalidParentEmailPopupEvent, 0x80E
 * cFEStateCreateStep2::onVerifyPopupEvent, 0x82C (save account) cFEStateCreateStep2::onAccountMemPopupEvent; any other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateStep2::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case 2079:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2081:
        this->onParentEmailPopupEvent((cScreenPopup*)pPopup, Event);
        break;
    case 2082:
        this->onInvalidParentEmailPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onNetEvent__19cFEStateCreateStep2iPv);
#ifdef SKIP_ASM
extern "C" void handleAccountError__19cFEStateCreateStep2PQ26online10ErrorEvent(cFEStateCreateStep2* self, online_ErrorEvent* msg);

/**
 * Handles the lobby events cFEStateCreateStep2 cares about (its vtable slot 31), passing the rest to cFEStateNet's.
 *
 * kNetEvent_LobbyConnect (lobby connected) sends the new-account form at LobbyMan + 0x260 (LobbyMan::createAccount, the
 * create-account request); kNetEvent_AccountCreated (account created) shows the yes/no popup
 * "kT_POPUP211Congratulations2" (miMiscData 0x81F, mbReceivePrev 0); kNetEvent_Authentication (logged in) resets the
 * new-account form (LobbyMan::resetNewAccount) and switches to a new cFEStateSelectPersona (cMemMan_alloc 0x6D8, handed to
 * cFEStateNet::pushState); kNetEvent_Error (a lobby error reply) goes to cFEStateCreateStep2::handleAccountError with @p data. Any other id goes to
 * cFEStateNet::onNetEvent and its result is returned.
 *
 * @param id  the net event id
 * @param data  the event's message (for kNetEvent_Error: the error reply, its status code at +8)
 * @return -1 for the handled ids, else cFEStateNet::onNetEvent's result
 */
int cFEStateCreateStep2::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_LobbyConnect:
        LobbyMan_mLobbyMan->createAccount(&LobbyMan_mLobbyMan->mNewAccount);
        break;
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211Congratulations2");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2079;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_mLobbyMan->resetNewAccount();
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    case kNetEvent_Error:
        handleAccountError((online_ErrorEvent*)((void*)data));
        break;
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", handleAccountError__19cFEStateCreateStep2PQ26online10ErrorEvent);
#ifdef SKIP_ASM
extern "C" void checkAge__19cFEStateCreateStep2i(void* self, int state);

/**
 * Reacts to the lobby server refusing the new account, by the reply's status code.
 *
 * 'dupl' (0x6475706C, name taken) switches to a new cFEStateCreateDuplicate (cMemMan_alloc 0x6E0, constructed with mode
 * 1). 'tooy' (0x746F6F79, too young) calls cFEStateCreateStep2::checkAge with the age from the reply (online_AcctTooYoungEvent mAge).
 * 'pmal' (0x706D616C, parental e-mail) shows "kT_POPUP211InvalidParentalEmail" (one "kT_BTNOK" option, miMiscData
 * 0x822) when mpAccount->mParentMail is not empty (its cBXString length, getData()->DataLength), else calls
 * cFEStateCreateStep2::checkAge(self, 17). Other codes go to the generic handler cFEStateNet::onNetEvent with the message's id.
 *
 * @param msg  the lobby error event (type 258; for 'tooy' an online_AcctTooYoungEvent)
 */
void cFEStateCreateStep2::handleAccountError(online_ErrorEvent* msg)
{
    switch ((unsigned int)msg->mError) {
    case kLobbyErr_dupl:
        pushState(new ("cFEStateCreateDuplicate", 0, 0) cFEStateCreateDuplicate(mpEngine, 1));
        break;
    case kLobbyErr_tooy:
        checkAge(((online_AcctTooYoungEvent*)msg)->mAge);
        break;
    case kLobbyErr_pmal:
        if (mpAccount->mParentMail.getData()->DataLength != 0) {
            cScreenPopup* popup = (cScreenPopup*)this->createPopup();
            popup->info.meType = 1;
            cPopupInfo* sub = &popup->info;
            popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211InvalidParentalEmail");
            popup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = 2082;
            this->showPopup(popup);
        } else {
            checkAge(17);
        }
        break;
    default:
        cFEStateNet::onNetEvent(msg->mType, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onVerifyPopupEvent__19cFEStateCreateStep2P8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001BADE8()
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
 * Popup handler for the 0x80E popup ("kT_POPUP201Verify", the login wait with its Cancel option): on Cancel or back it
 * logs out and opens the account memory-card popup.
 *
 * On kONSCREENPOPUPOPTION0 (first option) or kONSCREENPOPUPPREV (back) it runs the default handler
 * (cFEStateNet::onPopupEvent), creates BuddyMan when needed (BuddyMan::createInstance, then BuddyMan::reconnect if BuddyMan_isLoggedIn says it
 * is not running), logs it out (BuddyMan::disconnect), disconnects the lobby (LobbyMan::disconnect) and pushes a new
 * cFEStateNetAccountMem (mode 0, no name or password; miMiscData 0x832) as a popup (cUIStateStack::pushPopup on the
 * state stack reached through mpScreen). Any other event only runs cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event (kONSCREENPOPUPOPTION0 + option index, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateCreateStep2::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
        ((BuddyMan*)GetSession_001BADE8())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__19cFEStateCreateStep2P8cUIStatei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Popup handler for the 0x82C popup of the account-creation screen: remembers whether option 2 was picked, then on
 * close either asks to save the account or logs in with it.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbSaveAccount, OPTION2 sets it; each also runs the default handler
 * cFEStateNet::onPopupEvent. On kONPOPUPDESTROY (closed) it runs cFEStateNet::onPopupEvent and then, with mbSaveAccount
 * set, shows the yes/no popup "kT_POPUP204SaveAccount" (miMiscData 0x81F); otherwise it shows "kT_POPUP201Verify" with
 * a "kT_BTNCancel" option (miMiscData 0x80E), copies mpAccount->mName and mPassword into LobbyMan's user name and
 * password (LobbyMan + 0x48 / 0x4C) and sends the login request LobbyMan::authenticate. mbSaveAccount is cleared afterwards.
 * Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateStep2::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, event);
        if (mbSaveAccount != 0) {
            cScreenPopup* nextPopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &nextPopup->info;
            nextPopup->info.meType = 2;
            nextPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
            nextPopup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            nextPopup->info.mbReceivePrev = 0;
            nextPopup->info.miMiscData = 2079;
            this->showPopup((cScreenPopup*)nextPopup);
        } else {
            cScreenPopup* nextPopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &nextPopup->info;
            nextPopup->info.meType = 1;
            nextPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
            nextPopup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
            nextPopup->info.miMiscData = 2062;
            this->showPopup((cScreenPopup*)nextPopup);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(char**)mpAccount);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
            LobbyMan_mLobbyMan->authenticate();
        }
        mbSaveAccount = 0;
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onInvalidParentEmailPopupEvent__19cFEStateCreateStep2P8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x822 (invalid parental e-mail) popup: once it closes, asks for the parental e-mail again.
 *
 * Always runs the default handler cFEStateNet::onPopupEvent; on kONPOPUPDESTROY (closed) it then calls
 * cFEStateCreateStep2::checkAge(self, 17).
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateStep2::onInvalidParentEmailPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONPOPUPDESTROY) {
        cFEStateNet::onPopupEvent(popup, event);
        checkAge(17);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onParentEmailPopupEvent__19cFEStateCreateStep2P12cScreenPopupi);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x821 popup (parental e-mail entry): on OK stores the typed address and resubmits the account.
 *
 * On kONSCREENPOPUPOPTION0 it runs cFEStateNet::onPopupEvent, copies the popup's entry text (popup + 0x2B0) into
 * mpAccount->mParentMail (cBXString_operatorE1) and calls cFEStateCreateStep2::submitAccount(self, 0) to send the form again; other events
 * only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the entry popup (its text at +0x2B0)
 * @param event  the popup event
 */
void cFEStateCreateStep2::onParentEmailPopupEvent(cScreenPopup* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cBXString_operatorE1(&mpAccount->mParentMail, popup->mszInputText.Str);
        submitAccount(0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__19cFEStateCreateStep2P8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x81F popup (the yes/no after "account created" / "save account"): yes saves the account to the
 * memory card, no logs in straight away.
 *
 * kONSCREENPOPUPOPTION0 (yes) runs cFEStateNet::onPopupEvent and pushes a new cFEStateNetAccountMem in mode 1 with
 * mpAccount's mName and mPassword (miMiscData 0x82C) as a popup (cUIStateStack::pushPopup). OPTION1 (no) and
 * kONSCREENPOPUPPREV (back) run cFEStateNet::onPopupEvent, show "kT_POPUP201Verify" with a "kT_BTNCancel" option
 * (miMiscData 0x80E), copy the name and password into LobbyMan + 0x48 / 0x4C and send the login request LobbyMan::authenticate.
 * Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateCreateStep2::onSaveAccountPopupEvent(cUIState* popup, unsigned int kind)
{
    switch (kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* newPopup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, 1, mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = 2092;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, kind);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 1;
        cPopupInfo* sub = &newPopup->info;
        newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
        newPopup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        newPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)newPopup);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(const char**)mpAccount);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
        LobbyMan_mLobbyMan->authenticate();
        break;
    }
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornMonth__19cFEStateCreateStep2);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Selects mpAccount->mBornMonth in the screen's "LBMonth" list box.
 *
 * Looks the box up by hash name and, when found, finds the entry whose data equals the month
 * (cUIListBox_getEntryByData) and makes it current. Called from cFEStateCreateStep2::onCreateScreen.
 */
void cFEStateCreateStep2::selectBornMonth()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBMonth"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mBornMonth, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornDay__19cFEStateCreateStep2);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Selects mpAccount->mBornDay in the screen's "LBDay" list box.
 *
 * Same as cFEStateCreateStep2::selectBornMonth but for the day box. Called from cFEStateCreateStep2::onCreateScreen.
 */
void cFEStateCreateStep2::selectBornDay()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mBornDay, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornYear__19cFEStateCreateStep2);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows mpAccount->mBornYear in the screen's "LBYear" list box.
 *
 * When the box exists it overwrites entry 0's text with the year printed by "%d" and makes entry (unsigned char)(year -
 * 108) current, which is year - 1900 modulo 256 (1900 = 7 * 256 + 108). Called from
 * cFEStateCreateStep2::onCreateScreen.
 */
void cFEStateCreateStep2::selectBornYear()
{
    char buf[16];
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBYear"));
    if (box != 0) {
        sprintf(buf, "%d", mpAccount->mBornYear);
        setEntryByAsciiString__10cUIListBoxUcPCcPv(box, 0, buf, 0);
        setCurrentEntryByIndex__10cUIListBoxi(box, (unsigned char)(mpAccount->mBornYear - 108));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectGender__19cFEStateCreateStep2);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Selects mpAccount->mGender in the screen's "LBGender" list box.
 *
 * Same as cFEStateCreateStep2::selectBornMonth but for the gender box. Called from cFEStateCreateStep2::onCreateScreen.
 */
void cFEStateCreateStep2::selectGender()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBGender"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mGender, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectLegalAccepted__19cFEStateCreateStep2);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Selects the "LBLegalYesNo" list box entry that matches mpAccount->mLegalAccepted (the legal agreement flag).
 *
 * Looks the box up by hash name and, when found, makes current the entry whose data is (mLegalAccepted != 0). Called
 * from cFEStateCreateStep2::onCreateScreen.
 */
void cFEStateCreateStep2::selectLegalAccepted()
{
    cUIText* box = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("LBLegalYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        cUIListBox_getEntryByData(box, mpAccount->mLegalAccepted != 0, &out);
        setCurrentEntryByIndex__10cUIListBoxi(box, out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillGenderListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
/**
 * Fills the gender list box with "kT_CMNMale" (data 0) and "kT_CMNFemale" (data 1) and selects one.
 *
 * Clears bit 0 and sets 0x80 in the box's flags word (+0x14), adds the two entries by string id, selects the entry
 * whose data is (flag == 0) and calls the box's virtual slot 9 with 1. cFEStateCreateStep2::onWidgetCreate passes 1, so
 * Male is selected.
 *
 * @param box  the "LBGender" list box
 * @param flag  0 selects Female, nonzero selects Male
 */
void cFEStateCreateStep2::fillGenderListBox(cUIListBox* box, int flag)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    box->addEntryByStringID(GetHashValue32("kT_CMNMale"), 0);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNFemale"), 1);
    box->getEntryByData(flag == 0, &out);
    box->setCurrentEntryByIndex(out);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillMonthListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
/**
 * Fills the month list box with "kT_CMNJanuary" .. "kT_CMNDecember" (data 1..12).
 *
 * Clears bit 0 and sets 0x80 in the box's flags word (+0x14) and adds the twelve entries by string id. It then selects
 * the entry with data 1 and right after that sets the current index to 1 directly, which wins (index 1 is the second
 * entry); finally it calls the box's virtual slot 9 with 1. @p ignored is not used.
 *
 * @param box  the "LBMonth" list box
 * @param ignored  unused (cFEStateCreateStep2::onWidgetCreate passes 1)
 */
void cFEStateCreateStep2::fillMonthListBox(cUIListBox* box, int ignored)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNJanuary"), 1);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNFebruary"), 2);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNMarch"), 3);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNApril"), 4);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNMay"), 5);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNJune"), 6);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNJuly"), 7);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNAugust"), 8);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNSeptember"), 9);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNOctober"), 10);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNNovember"), 11);
    addEntryByStringID__10cUIListBoxUiPv(box, GetHashValue32("kT_CMNDecember"), 12);
    box->getEntryByData(1, &out);
    box->setCurrentEntryByIndex(out);
    box->setCurrentEntryByIndex(1);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillYearListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
/**
 * Sets up the year list box as a callback list of 103 entries and selects a year.
 *
 * Resets the box (cUIListBox::deleteAllEntries), clears bit 0 and sets 0x80 in its flags word (+0x14), makes it a callback list box of
 * 103 entries (cUIListBox::setCallbackListBox), writes @p value printed by "%d" into entry 0 and makes entry (unsigned
 * char)(value - 108) current, which is value - 1900 modulo 256. Then calls the box's virtual slot 9 with 1.
 *
 * @param box  the "LBYear" list box
 * @param value  the year to select (cFEStateCreateStep2::onWidgetCreate passes 1985)
 */
void cFEStateCreateStep2::fillYearListBox(cUIListBox* box, int value)
{
    char buf[16];
    box->deleteAllEntries();
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    box->setCallbackListBox(103);
    sprintf(buf, "%d", value);
    box->setEntryByAsciiString(0, buf, 0);
    box->setCurrentEntryByIndex((unsigned char)(value - 108));
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillDayListBox__19cFEStateCreateStep2P7cUITextiii);
#ifdef SKIP_ASM
extern "C" int getDaysInMonth__19cFEStateCreateStep2ii(cFEStateCreateStep2* self, int month, int year);

/**
 * Refills the day list box with the days of a month and selects one, clamping it to the month's length.
 *
 * Gets the month's length from cFEStateCreateStep2::getDaysInMonth, resets the box (cUIListBox::deleteAllEntries), clears bit 0 and sets 0x80 in its flags
 * word (+0x14) and adds entries "1".."n" with data 1..n. When @p sel is past the end it becomes n and is also stored in
 * mpAccount->mBornDay. The entry with data sel is made current and the box's virtual slot 9 is called with 1. Used on
 * creation (month 1, 1985, day 1) and when cFEStateCreateStep2::onWidgetEvent sees the month or year change.
 *
 * @param box  the "LBDay" list box
 * @param month  the month, 1..12
 * @param year  the year (for February's length)
 * @param sel  the day to select
 */
void cFEStateCreateStep2::fillDayListBox(cUIText* box, int month, int year, int sel)
{
    char buf[16];
    unsigned char idx;
    int n = getDaysInMonth(month, year);
    deleteAllEntries__10cUIListBox(box);
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    int i;
    for (i = 1; i < n + 1; i++) {
        sprintf(buf, "%d", i);
        cUIListBox_addEntryByAsciiString(box, buf, i);
    }
    if (n < sel) {
        sel = n;
        mpAccount->mBornDay = sel;
    }
    idx = 0;
    cUIListBox_getEntryByData(box, sel, &idx);
    setCurrentEntryByIndex__10cUIListBoxi(box, idx);
    ((cUIThing*)box)->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isLeapYear__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
/**
 * Returns whether a year is a Gregorian leap year.
 *
 * Divisible by 4, except century years, which must be divisible by 400.
 *
 * @param year  the year
 * @return 1 for a leap year, else 0
 */
int cFEStateCreateStep2::isLeapYear(int year)
{
    int leap = 0;
    if ((year & 3) == 0) {
        leap = 1;
        if (year % 100 == 0) {
            leap = (year % 400 == 0);
        }
    }
    return leap;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", getDaysInMonth__19cFEStateCreateStep2ii);
#ifdef SKIP_ASM
/**
 * Returns the number of days in a month.
 *
 * February gives 29 or 28 by the leap-year test cFEStateCreateStep2::isLeapYear. For the others, months from August on are shifted by one
 * so odd months have 31 days and even ones 30.
 *
 * @param month  the month, 1..12
 * @param year  the year
 * @return 28, 29, 30 or 31
 */
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
// Days in a month (1-based); February uses the leap-year test.
int cFEStateCreateStep2::getDaysInMonth(int month, int year)
{
    if (month == 2) {
        if (isLeapYear(year))
            return 29;
        return 28;
    }
    if (month >= 8)
        month++;
    if (month % 2 == 1)
        return 31;
    return 30;
}

#endif

extern "C" void* checkLegalAccepted__19cFEStateCreateStep2(void* self);

//100%
INCLUDE_ASM("fe/festatenetcreate", isEmailAddress__19cFEStateCreateStep2PCc);
#ifdef SKIP_ASM
/**
 * Returns whether an e-mail address contains both an '@' and a '.'.
 *
 * The same test as cFEStateCreateStep1::isEmailAddress (positions not checked); nothing calls this copy.
 *
 * @param email  the text to scan
 * @return true when both characters occur, else false
 */
bool cFEStateCreateStep2::isEmailAddress(const char* email)
{
    int hasDot = 0;
    int hasAt = 0;
    int n = strlen(email);
    int i;
    for (i = 0; i < n; i++) {
        if (email[i] == '@')
            hasAt = 1;
        else if (email[i] == '.')
            hasDot = 1;
    }
    if (hasAt)
        return hasDot != 0;
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", canSubmit__19cFEStateCreateStep2);
#ifdef SKIP_ASM
/**
 * Returns whether the account-creation form passes its check (cFEStateCreateStep2::checkLegalAccepted), as 0 or 1.
 *
 * @return true when the form may be submitted, else false
 */
bool cFEStateCreateStep2::canSubmit()
{
    return (checkLegalAccepted__19cFEStateCreateStep2(this) != 0);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkAge__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
/**
 * Applies the age rule to an account the lobby refused: under 13 shows "too young", 13 to 17 asks for a parent's
 * e-mail.
 *
 * With @p code below 13 it shows "kT_POPUP211UnderAge" (one "kT_BTNOK" option, miMiscData 0x80D). Below 18 it shows an
 * entry-box popup (meType -1, miMaxChars 50) titled "kT_POPUPParentEmail" (also the entry box's title) with the message
 * "kT_POPUP211Age13to17", an "OK" option, mpAccount->mParentMail as the initial text and miMiscData 0x821 (handled by
 * cFEStateCreateStep2::onParentEmailPopupEvent). The local cPopupInfo is built and destroyed but never used.
 *
 * @param code  the age the server reported ('tooy' reply), or 17 to ask for the parental e-mail again
 * @return false after showing a popup, true for 18 and over
 */
bool cFEStateCreateStep2::checkAge(int code)
{
    cPopupInfo popupInfo;
    if (code < 13) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 1;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211UnderAge");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2061;
        this->showPopup(popup);
        return false;
    } else if (code < 18) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = -1;
        popup->info.miMaxChars = 50;
        cPopupInfo* sub = &popup->info;
        popup->info.mtTitle.ui = GetHashValue32("kT_POPUPParentEmail");
        popup->info.mtTitle.eType = 3;
        popup->info.mtEntryBoxTitle.ui = GetHashValue32("kT_POPUPParentEmail");
        popup->info.mtEntryBoxTitle.eType = 3;
        popup->info.mtEntryBoxInitial.psz = mpAccount->mParentMail.Str;
        popup->info.mtEntryBoxInitial.eType = 2;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211Age13to17");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = 2081;
        this->showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkLegalAccepted__19cFEStateCreateStep2);
#ifdef SKIP_ASM
/**
 * Checks that the legal agreement was accepted before the new account is submitted.
 *
 * When mpAccount->mLegalAccepted (the "LBLegalYesNo" choice) is 0 it shows "kT_POPUP211AcceptLegal" with one "kT_BTNOK"
 * option (miMiscData 0x80D). The local cPopupInfo is unused.
 *
 * @return true when accepted, false after showing the popup
 */
bool cFEStateCreateStep2::checkLegalAccepted()
{
    cPopupInfo popupInfo;
    if (mpAccount->mLegalAccepted == 0) {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        cPopupInfo* sub = &popup->info;
        popup->info.meType = 1;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211AcceptLegal");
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
INCLUDE_ASM("fe/festatenetcreate", __23cFEStateCreateDuplicateP9cUIEnginei);
#ifdef SKIP_ASM
// PORT: cFEStateNet::cFEStateNet takes (self, a1, a2); the unit declares it with one arg

/**
 * Constructs the "name already taken" state for an account name or a persona name.
 *
 * Runs the cFEStateNet constructor (cFEStateNet::cFEStateNet) with no parent, stores the kind in mbAccount, the vtable and
 * mHashName 0x4F, and clears mNeedsLobby.
 *
 * @param pEngine  the UI engine (On Tour cUIState's pEngine)
 * @param bAccount  nonzero for an account name, 0 for a persona name (stored in mbAccount)
 */
cFEStateCreateDuplicate::cFEStateCreateDuplicate(cUIEngine* pEngine, int bAccount) : cFEStateNet(pEngine, 0)
{
    mbAccount = bAccount;
    mHashName = 79;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
extern "C" void showNameSuggestions__23cFEStateCreateDuplicate(cFEStateCreateDuplicate* self);

/**
 * Creates the "212create_duplicate" screen and shows the suggested names.
 *
 * Points mpAccount at LobbyMan's new-account form (+0x260), adds and plays the screen, lists the suggestions
 * (cFEStateCreateDuplicate::showNameSuggestions) and runs the cFEStateNet hook (cFEStateNet::onCreateScreen).
 */
void cFEStateCreateDuplicate::onCreateScreen()
{
    mpAccount = (tLobbyAccount*)(&LobbyMan_mLobbyMan->mNewAccount);
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("212create_duplicate"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    this->showNameSuggestions();
    cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
/**
 * Updates the duplicate-name state: just the cFEStateNet update (cFEStateNet::onUpdate).
 */
void cFEStateCreateDuplicate::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__23cFEStateCreateDuplicateP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;

static inline int IsHash1BBE00(int id, char* name) { return id == GetHashValue32(name); }

/**
 * Numbers the duplicate-name widgets as the screen creates them.
 *
 * "SelectNew" gets id 4. For a persona name (mbAccount 0), "TextTitle" shows "kT_TITLEDuplicateUser" and
 * "StaticMenuName" "kT_212SuggestedUser". "SelectName0".."SelectName3" get ids 0-3 and, until cFEStateCreateDuplicate::showNameSuggestions fills
 * them, their own widget name as text.
 *
 * @param pWidget  the widget being created (On Tour pWidget)
 */
void cFEStateCreateDuplicate::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    char buf[0x40];
    if (IsHash1BBE00(text->mHashName, "SelectNew")) {
        text->mMiscData = 4;
    } else if (mbAccount == 0 && IsHash1BBE00(text->mHashName, "TextTitle")) {
        text->setUnicodeStringByID(GetHashValue32("kT_TITLEDuplicateUser"));
    } else if (mbAccount == 0 && IsHash1BBE00(text->mHashName, "StaticMenuName")) {
        text->setUnicodeStringByID(GetHashValue32("kT_212SuggestedUser"));
    } else {
        int i;
        for (i = 0; i < 4; i++) {
            sprintf(buf, "SelectName%d", i);
            if (IsHash1BBE00(text->mHashName, buf)) {
                text->setAsciiString(buf);
                text->mMiscData = i;
                break;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetEvent__23cFEStateCreateDuplicateP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void resubmitAccount__23cFEStateCreateDuplicate(cFEStateCreateDuplicate* self);
extern "C" void createPersona__23cFEStateCreateDuplicatePCc(cFEStateCreateDuplicate* self, const char* name);


static inline void* GetSession_001BBF18()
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
 * Handles the duplicate-name widgets: take a suggested name, type a new one, or back out.
 *
 * kONNEXT on "SelectNew" (id 4) opens the keyboard titled "kT_TITLEDuplicateAccount" (16 characters) or
 * "kT_TITLEDuplicateUser" (12); on a suggestion (id 0-3) assigns it to the account's mName and submits
 * (cFEStateCreateDuplicate::resubmitAccount), or for a persona passes the name to cFEStateCreateDuplicate::createPersona. kONPREV for an account disconnects BuddyMan and
 * LobbyMan and pushes a cFEStateNetAccountMem popup (0x832); for a persona switches back to a new
 * cFEStateSelectPersona. kONKEYBOARDEND (keyboard done) uses the typed name the same way. The rest go to the
 * cFEStateNet handler.
 *
 * @param pWidget  the widget (On Tour pWidget); reused for its id under kONNEXT
 * @param msg  the widget event (On Tour Event)
 */
void cFEStateCreateDuplicate::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case cUIState::kONNEXT: {
        int option = pWidget->mMiscData;
        if (option == 4) {
            if (mbAccount != 0) {
                this->openKeyboardWithLabelID(0, GetHashValue32("kT_TITLEDuplicateAccount"), "", 0, -1, 0x10);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            } else {
                this->openKeyboardWithLabelID(0, GetHashValue32("kT_TITLEDuplicateUser"), "", 0, -1, 0xC);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
            }
        } else if (mbAccount != 0) {
            tLobbyAccount* lobbyAccount = mpAccount;
            cBXString_operatorE(lobbyAccount, &lobbyAccount->mNameOptions[option]);
            this->resubmitAccount();
        } else {
            // through a pointer, not the array: retail adds the index first
            this->createPersona((&mpAccount->mNameOptions[0])[option].Str);
        }
        break;
    }
    case cUIState::kONPREV:
        if (mbAccount != 0) {
            ((BuddyMan*)GetSession_001BBF18())->disconnect();
            LobbyMan_mLobbyMan->disconnect();
            cFEStateNetAccountMem* popup = new ("cFEStateNetAccountMem", 0, 0)
                    cFEStateNetAccountMem(mpEngine, this, 0, 0, 0);
            popup->miMiscData = 2098;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        } else {
            pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        }
        break;
    case cUIState::kONKEYBOARDEND:
        if (mbAccount != 0) {
            cBXString_operatorE1(mpAccount, mpKeyboard->mszEditString);
            this->resubmitAccount();
        } else {
            this->createPersona(mpKeyboard->mszEditString);
        }
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillHelpPopup__23cFEStateCreateDuplicateP20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
/**
 * Fills the help popup for the duplicate-name screen (vtable slot 25 of cFEStateCreateDuplicate_vtbl).
 *
 * Sets 3 help options (cFEStateNetHelpPopup::setNumHelpOptions). The title (muiScreenName) and the one description line are
 * "kT_HELP212DuplicateAccountName" / "...AccountNameMessage" when mbAccount is set, else "kT_HELP212DuplicatePersona" /
 * "...PersonaMessage". Options: "kT_HELPCmnChangeHighlight" (icon 3), "kT_HELPCmnSelectHighlight" (icon 0),
 * "kT_HELPCmnPrevious" (icon 1), via cFEStateNetHelpPopup::setOption.
 *
 * @param popup  the help popup to fill
 */
void cFEStateCreateDuplicate::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(3);
    if (mbAccount != 0) {
        popup->muiScreenName = GetHashValue32("kT_HELP212DuplicateAccountName");
        popup->setDescription(0, GetHashValue32("kT_HELP212DuplicateAccountNameMessage"));
    } else {
        popup->muiScreenName = GetHashValue32("kT_HELP212DuplicatePersona");
        popup->setDescription(0, GetHashValue32("kT_HELP212DuplicatePersonaMessage"));
    }
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), 3);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), 0);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), 1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", resubmitAccount__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
/**
 * Shows the "submitting" popup and resends the new-account form after the player picked or typed another name.
 *
 * The buttonless popup says "kT_POPUP211Submitting" (miMiscData 0x820, mbReceivePrev 0); the form at LobbyMan + 0x260
 * is sent with LobbyMan::createAccount (the create-account request). Called from cFEStateCreateDuplicate::onWidgetEvent for the
 * account case.
 */
void cFEStateCreateDuplicate::resubmitAccount()
{
    cScreenPopup* popup = (cScreenPopup*)this->createPopup();
    popup->info.meType = 0;
    popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211Submitting");
    popup->info.mtMessage.eType = 3;
    popup->info.miMiscData = 2080;
    popup->info.mbReceivePrev = 0;
    this->showPopup(popup);
    LobbyMan_mLobbyMan->createAccount(&LobbyMan_mLobbyMan->mNewAccount);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", createPersona__23cFEStateCreateDuplicatePCc);
#ifdef SKIP_ASM
/**
 * Submits a new persona name, or shows an error when it is shorter than 3 characters.
 *
 * A short name shows "kT_POPUP220PersonaNameLength" with one "kT_BTNOK" option (miMiscData 0x814). Otherwise a
 * buttonless "kT_POPUP220SubmittingPersona" popup (miMiscData 0x815, mbReceivePrev 0) is shown and the name goes to
 * LobbyMan::createPersona (the create-persona request).
 *
 * @param name  the chosen suggestion or the typed name
 */
void cFEStateCreateDuplicate::createPersona(const char* name)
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
INCLUDE_ASM("fe/festatenetcreate", showNameSuggestions__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Shows the server's suggested names in the "SelectName0".."SelectName3" texts.
 *
 * For each of the four texts found on mpScreen: when i < mpAccount->mNumNameOptions it shows mNameOptions[i] and calls
 * the text's setStatic (virtual slot 8) with 0; otherwise it shows str_empty_d and calls it with 1. Called on screen
 * creation and again when a 'dupl' reply arrives (cFEStateCreateDuplicate::onNetEvent).
 */
void cFEStateCreateDuplicate::showNameSuggestions()
{
    char buf[64];
    int i;
    for (i = 0; i < 4; i++) {
        sprintf(buf, "SelectName%d", i);
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        if (text != 0) {
            tLobbyAccount* names = mpAccount;
            if (i < names->mNumNameOptions) {
                text->setAsciiString((&names->mNameOptions[0])[i].Str);
                text->setStatic(0);
            } else {
                text->setAsciiString("");
                text->setStatic(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onNetEvent__23cFEStateCreateDuplicateiPv);
#ifdef SKIP_ASM
/**
 * Handles the lobby events of the duplicate-name screen (vtable slot 31), passing the rest to cFEStateNet's handler.
 *
 * kNetEvent_AccountCreated (account created) shows the yes/no popup "kT_POPUP211Congratulations2" (miMiscData 0x81F,
 * mbReceivePrev 0). kNetEvent_Authentication (logged in) resets the new-account form (LobbyMan::resetNewAccount) and falls through
 * to kNetEvent_PersonaCreated, which switches to a new cFEStateSelectPersona (cMemMan_alloc 0x6D8, cFEStateNet::pushState).
 * kNetEvent_Error with status 'dupl' (the name is still taken) closes the top popup (cUIStateStack::pop on the engine's
 * state stack) when the open popup is the 0x820 or 0x815 "submitting" one, then shows the new suggestions
 * (cFEStateCreateDuplicate::showNameSuggestions); other kNetEvent_Error codes go to cFEStateNet::onNetEvent. Any other id returns cFEStateNet::onNetEvent's result.
 *
 * @param id  the net event id
 * @param data  the event's message (for kNetEvent_Error an online_ErrorEvent)
 * @return -1 for the handled ids, else cFEStateNet::onNetEvent's result
 */
int cFEStateCreateDuplicate::onNetEvent(int id, void* data)
{
    switch (id) {
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = (cScreenPopup*)this->createPopup();
        popup->info.meType = 2;
        cPopupInfo* sub = &popup->info;
        popup->info.mtMessage.ui = GetHashValue32("kT_POPUP211Congratulations2");
        popup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = 2079;
        this->showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_mLobbyMan->resetNewAccount();
    case kNetEvent_PersonaCreated:
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)data)->mError == kLobbyErr_dupl) {
            cScreenPopup* openPopup = mpPopup;
            if (((char*)openPopup) != 0) {
                int popupId = openPopup->miMiscData;
                if (popupId == 2080 || popupId == 2069) {
                    mpEngine->mStateStack.pop(1);
                }
            }
            showNameSuggestions();
        } else {
            cFEStateNet::onNetEvent(id, data);
        }
        break;
    default:
        return cFEStateNet::onNetEvent(id, data);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onPopupEvent__23cFEStateCreateDuplicateP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void onVerifyPopupEvent__23cFEStateCreateDuplicateP8cUIStatei(cFEStateCreateDuplicate* self, cUIState* a1, int a2);
extern "C" void onSaveAccountPopupEvent__23cFEStateCreateDuplicateP8cUIStatei(cFEStateCreateDuplicate* self, cUIState* a1, int a2);
extern "C" void onAccountMemPopupEvent__23cFEStateCreateDuplicateP8cUIStatei(cFEStateCreateDuplicate* self, cUIState* a1, int a2);

/**
 * Hands a popup's event on the duplicate-name screen to the handler for that popup's id.
 *
 * 0x81F (save account) cFEStateCreateDuplicate::onSaveAccountPopupEvent, 0x80E (verify) cFEStateCreateDuplicate::onVerifyPopupEvent, 0x82C (account memory card) cFEStateCreateDuplicate::onAccountMemPopupEvent, any
 * other the cFEStateNet handler (cFEStateNet::onPopupEvent).
 *
 * @param pPopup  the popup state that sent the event (On Tour pPopup)
 * @param Event  the popup event (On Tour Event)
 */
void cFEStateCreateDuplicate::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case 2079:
        this->onSaveAccountPopupEvent(pPopup, Event);
        break;
    case 2062:
        this->onVerifyPopupEvent(pPopup, Event);
        break;
    case 2092:
        this->onAccountMemPopupEvent(pPopup, Event);
        break;
    default:
        cFEStateNet::onPopupEvent(pPopup, Event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onVerifyPopupEvent__23cFEStateCreateDuplicateP8cUIStatei);
#ifdef SKIP_ASM
static inline void* GetSession_001BC728()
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
 * Popup handler for the 0x80E popup ("kT_POPUP201Verify", the login wait) of the duplicate-name screen: on Cancel or
 * back it logs out and opens the account memory-card popup.
 *
 * Identical to cFEStateCreateStep2's cFEStateCreateStep2::onVerifyPopupEvent: on kONSCREENPOPUPOPTION0 or kONSCREENPOPUPPREV it runs
 * cFEStateNet::onPopupEvent, makes sure BuddyMan exists and is started (BuddyMan::createInstance, BuddyMan_isLoggedIn, BuddyMan::reconnect),
 * logs it out (BuddyMan::disconnect), disconnects the lobby (LobbyMan::disconnect) and pushes a new cFEStateNetAccountMem (mode 0,
 * miMiscData 0x832) as a popup (cUIStateStack::pushPopup). Other events only run cFEStateNet::onPopupEvent.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event (kONSCREENPOPUPOPTION0 + option index, kONSCREENPOPUPPREV back, kONPOPUPDESTROY closed)
 */
void cFEStateCreateDuplicate::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == cUIState::kONSCREENPOPUPOPTION0 || event == cUIState::kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
        ((BuddyMan*)GetSession_001BC728())->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, ((cFEStateNet*)this), 0, 0, 0);
        accountMem->miMiscData = 2098;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__23cFEStateCreateDuplicateP8cUIStatei);
#ifdef SKIP_ASM
/**
 * Popup handler for the 0x81F yes/no popup of the duplicate-name screen: yes saves the account to the memory card, no
 * logs in straight away.
 *
 * Identical to cFEStateCreateStep2's cFEStateCreateStep2::onSaveAccountPopupEvent: kONSCREENPOPUPOPTION0 pushes a cFEStateNetAccountMem in mode 1 with
 * mpAccount's mName and mPassword (miMiscData 0x82C); OPTION1 and kONSCREENPOPUPPREV show "kT_POPUP201Verify" with
 * "kT_BTNCancel" (miMiscData 0x80E), copy the name and password into LobbyMan + 0x48 / 0x4C and send the login request
 * LobbyMan::authenticate. Every event also runs cFEStateNet::onPopupEvent first.
 *
 * @param popup  the popup that sent the event
 * @param kind  the popup event
 */
void cFEStateCreateDuplicate::onSaveAccountPopupEvent(cUIState* popup, int kind)
{
    switch ((unsigned int)kind) {
    case cUIState::kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, cUIState::kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* newPopup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, 1, mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = 2092;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
        break;
    }
    case cUIState::kONSCREENPOPUPOPTION1:
    case cUIState::kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, kind);
        cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
        newPopup->info.meType = 1;
        cPopupInfo* sub = &newPopup->info;
        newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
        newPopup->info.mtMessage.eType = 3;
        sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        newPopup->info.miMiscData = 2062;
        this->showPopup((cScreenPopup*)newPopup);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(const char**)mpAccount);
        cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
        LobbyMan_mLobbyMan->authenticate();
        break;
    }
    default:
        cFEStateNet::onPopupEvent(popup, kind);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__23cFEStateCreateDuplicateP8cUIStatei);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Popup handler for the 0x82C popup (the account memory-card popup) of the duplicate-name screen: on close either asks
 * to save the account or logs in.
 *
 * Options 0 and 1 and kONSCREENPOPUPPREV clear mbAskSave, OPTION2 sets it; each runs cFEStateNet::onPopupEvent. On
 * kONPOPUPDESTROY it runs cFEStateNet::onPopupEvent and,
 * with mbAskSave set, shows the yes/no "kT_POPUP204SaveAccount" (miMiscData 0x81F, mbReceivePrev 0, miDefaultOption 0);
 * otherwise it shows "kT_POPUP201Verify" with "kT_BTNCancel" (miMiscData 0x80E), copies mpAccount->mName and mPassword
 * into LobbyMan + 0x48 / 0x4C and sends the login request LobbyMan::authenticate. mbAskSave is cleared afterwards.
 *
 * @param popup  the popup that sent the event
 * @param event  the popup event
 */
void cFEStateCreateDuplicate::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case cUIState::kONSCREENPOPUPOPTION0: case cUIState::kONSCREENPOPUPOPTION1: case cUIState::kONSCREENPOPUPPREV:
        mbAskSave = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONSCREENPOPUPOPTION2:
        mbAskSave = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case cUIState::kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, event);
        if (mbAskSave != 0) {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &newPopup->info;
            newPopup->info.meType = 2;
            newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP204SaveAccount");
            newPopup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            sub->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            newPopup->info.miDefaultOption = 0;
            newPopup->info.mbReceivePrev = 0;
            newPopup->info.miMiscData = 2079;
            this->showPopup((cScreenPopup*)newPopup);
        } else {
            cScreenPopup* newPopup = (cScreenPopup*)this->createPopup();
            cPopupInfo* sub = &newPopup->info;
            newPopup->info.meType = 1;
            newPopup->info.mtMessage.ui = GetHashValue32("kT_POPUP201Verify");
            newPopup->info.mtMessage.eType = 3;
            sub->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
            newPopup->info.miMiscData = 2062;
            this->showPopup((cScreenPopup*)newPopup);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mUserName, *(char**)mpAccount);
            cBXString_operatorE1(&LobbyMan_mLobbyMan->mPassword, mpAccount->mPassword.Str);
            LobbyMan_mLobbyMan->authenticate();
        }
        mbAskSave = 0;
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif
