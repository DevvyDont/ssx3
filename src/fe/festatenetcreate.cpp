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
#endif

static inline int isNamed(int id, char* name)
{
    return id == GetHashValue32(name);
}

//100%
INCLUDE_ASM("fe/festatenetcreate", __19cFEStateCreateStep1P9cUIEnginei);
#ifdef SKIP_ASM
cFEStateCreateStep1::cFEStateCreateStep1(cUIEngine* pEngine, int bNewAccount) : cFEStateNet(pEngine, 0)
{
    mpStaticContinue = 0;
    if (bNewAccount!= 0) {
        mHashName = kFESTATE_CREATEACCOUNT1;
    } else {
        mHashName = kFESTATE_EDITACCOUNT;
    }
    mbNewAccount= bNewAccount;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::onCreateScreen()
{
    if (mbNewAccount != 0) {
        mpAccount = &LobbyMan_mLobbyMan->mNewAccount;
    } else {
        mpAccount = &LobbyMan_mLobbyMan->mAccount;
    }
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("210create_step1"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onGainTransition__19cFEStateCreateStep1b);
#ifdef SKIP_ASM
bool cFEStateCreateStep1::onGainTransition(bool bFirstTime)
{
    if (bFirstTime != 0) {
        showAccountName();
        showPassword();
        showConfirmPassword();
        showEmail();
        selectShareInfoOption();
        selectInformOption();
        saveAccountFields();
        cUIText* submit = mpStaticContinue;
        if (submit != 0) {
            submit->setStatic(!isFormFilled());
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__19cFEStateCreateStep1P8cUIThing);
#ifdef SKIP_ASM
void cFEStateCreateStep1::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    if (isNamed(text->mHashName, "TextTitle")) {
        if (mbNewAccount == 0) {
            text->setUnicodeStringByID(GetHashValue32("kT_TITLEEditAccount"));
        }
    } else if (isNamed(text->mHashName, "StaticAccountName") ||
               isNamed(text->mHashName, "EnterAccountName")) {
        if (mbNewAccount == 0) {
            text->setUseStaticColour(1);
            text->setStatic(1);
        }
    } else if (isNamed(text->mHashName, "LBInformYesNo") || isNamed(text->mHashName, "LBShareInfoYesNo")) {
        fillYesNoListBox(static_cast<cUIListBox*>(pWidget), 1);
    } else if (isNamed(text->mHashName, "StaticContinue")) {
        if (mbNewAccount != 0) {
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
static inline int getNameHash(cUIThing* widget)
{
    return widget->mHashName;
}

void cFEStateCreateStep1::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case kONCHANGE:
        if (getNameHash(pWidget) == GetHashValue32("LBInformYesNo") && pWidget != 0) {
            mpAccount->mSpam[kSpam_Inform] = ((cUIListBox*)pWidget)->getCurrentEntryData() == 1;
        }
        if (getNameHash(pWidget) == GetHashValue32("LBShareInfoYesNo") && pWidget != 0) {
            mpAccount->mSpam[kSpam_ShareInfo] = ((cUIListBox*)pWidget)->getCurrentEntryData() == 1;
        }
        break;
    case kONNEXT:
        if (getNameHash(pWidget) == GetHashValue32("StaticAccountName")) {
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
            if (text != 0) {
                openKeyboardWithLabelID(text, GetHashValue32("kT_210AccountName"),
                        mpAccount->mName.Str, 0, kKeyboardName, 16);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(eKeyboard_SPACE, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            }
        } else if (getNameHash(pWidget) == GetHashValue32("StaticPassword")) {
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterPassword"));
            if (text != 0) {
                openKeyboardWithLabelID(text, GetHashValue32("kT_210Password"),
                        mpAccount->mPassword.Str, 1, kKeyboardPassword, 16);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            }
        } else if (getNameHash(pWidget) == GetHashValue32("StaticConfirmPassword")) {
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterConfirmPassword"));
            if (text != 0) {
                openKeyboardWithLabelID(text, GetHashValue32("kT_210ConfirmPassword"),
                        mpAccount->mConfirmPassword.Str, 1, kKeyboardConfirmPassword, 16);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            }
        } else if (getNameHash(pWidget) == GetHashValue32("StaticEmail")) {
            cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterEmail"));
            if (text != 0) {
                openKeyboardWithLabelID(text, GetHashValue32("kT_210EmailAddress"),
                        mpAccount->mMail.Str, 0, kKeyboardMail, 50);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            }
        } else if (getNameHash(pWidget) == GetHashValue32("StaticContinue")) {
            if (checkForm() != 0) {
                if (mbNewAccount != 0) {
                    pushState(new ("cFEStateCreateStep2", 0, 0) cFEStateCreateStep2(mpEngine));
                } else {
                    submitAccountEdit();
                }
            }
        }
        break;
    case kONPREV:
        if (mbNewAccount != 0) {
            cUIState* state = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Load, 0, 0);
            state->miMiscData = kNetPopup_AccountMem;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(state);
        } else {
            restoreAccountFields();
            pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        }
        break;
    case kONKEYBOARDEND: {
        handleKeyboardText();
        cUIText* staticContinue = mpStaticContinue;
        if (staticContinue != 0) {
            staticContinue->setStatic(!isFormFilled());
        }
        break;
    }
    case kONMISC: {
        cUIState* state = new ("cFEStateOnlineAgreement", 0x100, 0) cFEStateOnlineAgreement(mpEngine);
        if (mbNewAccount != 0) {
            state->miMiscData = 20;
        } else {
            state->miMiscData = 21;
        }
        pushState(state);
        break;
    }
    case kONKEYBOARDCANCEL:
        break;
    default:
        cFEStateNet::onWidgetEvent(pWidget, msg);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillHelpPopup__19cFEStateCreateStep1P20cFEStateNetHelpPopup);
#ifdef SKIP_ASM
void cFEStateCreateStep1::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP211CreateNewAccount");
    popup->setDescription(0, GetHashValue32("kT_HELP211UniqueName"));
    popup->setDescription(1, GetHashValue32("kT_HELP211Password"));
    popup->setDescription(2, GetHashValue32("kT_HELP211ValidEmail"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), kHelpObject_LeftRight);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), kHelpObject_Cross);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), kHelpObject_Triangle);
    popup->setOption(4, GetHashValue32("kT_HELPCmnMembershipAgreement"), kHelpObject_Circle);
    popup->muiBottomText = GetHashValue32("kT_HELP211Note");
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__19cFEStateCreateStep1P8cUIStatei);
#ifdef SKIP_ASM
void cFEStateCreateStep1::onSaveAccountPopupEvent(cUIState* popup, int event)
{
    switch ((unsigned int)event) {
    case kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
        cUIState* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Save,
                                  mpAccount->mName.Str, mpAccount->mPassword.Str);
        accountMem->miMiscData = kNetPopup_SaveAccount;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
        break;
    }
    case kONSCREENPOPUPOPTION1:
    case kONSCREENPOPUPPREV:
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__19cFEStateCreateStep1P8cUIStatei);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateCreateStep1::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0: case kONSCREENPOPUPOPTION1: case kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONPOPUPDESTROY:
        if (mbSaveAccount != 0) {
            cFEStateNet::onPopupEvent(popup, event);
            cScreenPopup* savePopup = createPopup();
            cPopupInfo* info = &savePopup->info;
            savePopup->info.meType = ePopupType_2Option;
            savePopup->info.mtMessage.setID(GetHashValue32("kT_POPUP204SaveAccount"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            savePopup->info.miMiscData = kNetPopup_AskSaveEdited;
            savePopup->info.miDefaultOption = 0;
            savePopup->info.mbReceivePrev = 0;
            showPopup(savePopup);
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

//100%
INCLUDE_ASM("fe/festatenetcreate", onPopupEvent__19cFEStateCreateStep1P8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateCreateStep1::onPopupEvent(cUIState*pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case kNetPopup_AskSaveEdited:
        onSaveAccountPopupEvent(pPopup, Event);
        break;
    case kNetPopup_SaveAccount:
        onAccountMemPopupEvent(pPopup, Event);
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
int cFEStateCreateStep1::onNetEvent(int eventType, void* eventData)
{
    if (eventType == kNetEvent_AccountEdited) {
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = ePopupType_2Option;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP204SaveAccount"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.miDefaultOption = 0;
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = kNetPopup_AskSaveEdited;
        showPopup(popup);
        return -1;
    }
    return cFEStateNet::onNetEvent(eventType, eventData);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isFormFilled__19cFEStateCreateStep1);
#ifdef SKIP_ASM
static inline bool hasText(cBXString& s)
{
    return s.getData()->DataLength != 0;
}

bool cFEStateCreateStep1::isFormFilled()
{
    tLobbyAccount* account = mpAccount;
    bool ok = true;
    ok = ok && hasText(account->mName);
    ok = ok && hasText(account->mPassword);
    ok = ok && hasText(account->mConfirmPassword);
    ok = ok && hasText(account->mMail);
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showAccountName__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::showAccountName()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterAccountName"));
    if (text != 0) {
        text->setAsciiString(mpAccount->mName.Str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showPassword__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::showPassword()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterPassword"));
    if (text != 0) {
        setMaskedText(mpAccount->mPassword.Str);
        text->setAsciiString(mszMaskedText);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showConfirmPassword__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::showConfirmPassword()
{
    cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("EnterConfirmPassword"));
    if (text != 0) {
        setMaskedText(mpAccount->mConfirmPassword.Str);
        text->setAsciiString(mszMaskedText);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showEmail__19cFEStateCreateStep1);
#ifdef SKIP_ASM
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
void cFEStateCreateStep1::selectInformOption()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBInformYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mSpam[kSpam_Inform] != 0, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectShareInfoOption__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::selectShareInfoOption()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBShareInfoYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mSpam[kSpam_ShareInfo] != 0, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", handleKeyboardText__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::handleKeyboardText()
{
    cKeyboardPopup* keyboard = mpKeyboard;
    switch ((unsigned int)keyboard->miMiscData) {
    case kKeyboardPassword:
        if (mpKeyboardText != 0) {
            setMaskedText(keyboard->mszEditString);
            mpKeyboardText->setAsciiString(mszMaskedText);
        }
        mpAccount->mPassword = mpKeyboard->mszEditString;
        break;
    case kKeyboardConfirmPassword:
        if (mpKeyboardText != 0) {
            setMaskedText(keyboard->mszEditString);
            mpKeyboardText->setAsciiString(mszMaskedText);
        }
        mpAccount->mConfirmPassword = mpKeyboard->mszEditString;
        break;
    case kKeyboardName:
        if (mpKeyboardText != 0) {
            mpKeyboardText->setAsciiString(keyboard->mszEditString);
        }
        mpAccount->mName = mpKeyboard->mszEditString;
        break;
    case kKeyboardMail: {
        mpAccount->mMail = keyboard->mszEditString;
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
static inline void measure(cUIText* text, const char* str, tRect* size)
{
    cFont* font = text->getFont();
    font->textExtent(str, size, 0, font->Scale.x, font->Scale.y);
}

// Shows str, cut short with "..." when it is wider than the widget.
void cFEStateCreateStep1::setFittedText(cUIText* text, char* str)
{
    int isCut = 0;
    t3Vector scale = *(&text->mScale);
    tRect widgetSize;
    text->getSize((t3Vector*)&widgetSize);
    cFont* font = text->getFont();
    float scaleX = scale.x;
    float scaleY = scale.y;
    font->Scale.x = font->BaseScale.x * scaleX;
    font->Scale.y = font->BaseScale.y * scaleY;
    int last = (int)strlen(str) - 1;
    char shown[80];
    strcpy(shown, str);
    const char* dots = "...";
    tRect size;
    tRect dotsSize;
    measure(text, dots, &dotsSize);
    measure(text, shown, &size);
    while (widgetSize.X - dotsSize.W < size.W) {
        isCut = 1;
        shown[last--] = 0;
        measure(text, shown, &size);
    }
    if (isCut) {
        strcat(shown, dots);
        text->setAsciiString(shown);
    } else {
        text->setAsciiString(str);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkEmail__19cFEStateCreateStep1);
#ifdef SKIP_ASM
int cFEStateCreateStep1::checkEmail()
{
    int ok = 1;
    cPopupInfo unused;              // (its constructor runs)
    int length = strlen(mpAccount->mMail.Str);
    if (length == 0) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210EmailMissing"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    }
    if (length < 7) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210EmailLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    } else if (!isEmailAddress(mpAccount->mMail.Str)) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210EmailInvalid"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isEmailAddress__19cFEStateCreateStep1PCc);
#ifdef SKIP_ASM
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
int cFEStateCreateStep1::checkAccountName()
{
    int ok = 1;
    cPopupInfo unused;              // (its constructor runs)
    int length = strlen(mpAccount->mName.Str);
    if (length == 0) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210AccountNameMissing"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    } else if (length < 4 || length > 16) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210AccountNameLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    } else {
        signed char firstChar = mpAccount->mName.Str[0];
        if (firstChar > '0') {
            if (firstChar < '9') {
                cScreenPopup* popup = createPopup();
                popup->info.meType = ePopupType_1Option;
                cPopupInfo* info = &popup->info;
                ok = 0;
                popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210AccountNameInvalid"));
                info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
                popup->info.miMiscData = kNetPopup_AccountInfo;
                showPopup(popup);
                goto done;
            }
        }
        int i;
        for (i = 0; i < length; i++) {
            signed char chr = mpAccount->mName.Str[i];
            if (chr != ' ' && !isCharInRange(chr, '0', '9') && !isCharInRange(chr, 'a', 'z')
                && !isCharInRange(chr, 'A', 'Z')) {
                ok = 0;
                cScreenPopup* popup = createPopup();
                popup->info.meType = ePopupType_1Option;
                cPopupInfo* info = &popup->info;
                popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210AccountNameInvalid"));
                info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
                popup->info.miMiscData = kNetPopup_AccountInfo;
                showPopup(popup);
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
int cFEStateCreateStep1::checkPassword()
{
    int ok = 1;
    cPopupInfo unused;              // (its constructor runs)
    unsigned int length = strlen(mpAccount->mPassword.Str);
    if (length == 0) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210PasswordMissing"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    } else if (length - 4 > 12) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210PasswordLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    } else if (strcmp(mpAccount->mPassword.Str, mpAccount->mConfirmPassword.Str)) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        ok = 0;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210PasswordMatch"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkForm__19cFEStateCreateStep1);
#ifdef SKIP_ASM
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
void cFEStateCreateStep1::saveAccountFields()
{
    if (mbNewAccount == 0) {
        mszSavedPassword = mpAccount->mPassword;
        mszSavedConfirm = mpAccount->mConfirmPassword;
        mszSavedMail = mpAccount->mMail;
        tLobbyAccount* account = mpAccount;
        miSavedSpam[kSpam_Inform] = account->mSpam[kSpam_Inform];
        miSavedSpam[kSpam_ShareInfo] = account->mSpam[kSpam_ShareInfo];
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
void cFEStateCreateStep1::restoreAccountFields()
{
    mpAccount->mPassword = mszSavedPassword;
    mpAccount->mConfirmPassword = mszSavedConfirm;
    mpAccount->mMail = mszSavedMail;
    mpAccount->mSpam[kSpam_Inform] = miSavedSpam[kSpam_Inform];
    mpAccount->mSpam[kSpam_ShareInfo] = miSavedSpam[kSpam_ShareInfo];
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", submitAccountEdit__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::submitAccountEdit()
{
    markChangedFields();
    tLobbyAccount* account = mpAccount;
    if (account->mChangeMail == 0 && account->mChangePassword == 0 && account->mChangeSpam == 0) {
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
    } else {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_NoButton;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP210EditingAccount"));
        popup->info.miMiscData = kNetPopup_EditingAccount;
        popup->info.mbReceivePrev = 0;
        showPopup(popup);
        LobbyMan_mLobbyMan->editAccount(mpAccount);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", markChangedFields__19cFEStateCreateStep1);
#ifdef SKIP_ASM
void cFEStateCreateStep1::markChangedFields()
{
    if (strcmp(mpAccount->mPassword.Str, mszSavedPassword.Str) != 0) {
        mpAccount->mChangePassword = 1;
    }
    if (strcmp(mpAccount->mMail.Str, mszSavedMail.Str) != 0) {
        mpAccount->mChangeMail = 1;
    }
    tLobbyAccount* account = mpAccount;
    if (account->mSpam[kSpam_Inform] != miSavedSpam[kSpam_Inform]
        || account->mSpam[kSpam_ShareInfo] != miSavedSpam[kSpam_ShareInfo]) {
        account->mChangeSpam = 1;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", __19cFEStateCreateStep2P9cUIEngine);
#ifdef SKIP_ASM
cFEStateCreateStep2::cFEStateCreateStep2(cUIEngine* pEngine) : cFEStateNet(pEngine, 0)
{
    mHashName = kFESTATE_CREATEACCOUNT2;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onCreateScreen()
{
    mbScreenReady = 0;
    mpAccount = &LobbyMan_mLobbyMan->mNewAccount;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("211create_step2"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mpAccount->mLegalAccepted = 0;
    unk_6DC = 0;
    selectBornMonth();
    selectBornDay();
    selectBornYear();
    selectGender();
    selectLegalAccepted();
    cFEStateNet::onCreateScreen();
    mbScreenReady = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__19cFEStateCreateStep2P8cUIThing);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onWidgetCreate(cUIThing* pWidget)
{
    if (isNamed(pWidget->mHashName, "LBLegalYesNo")) {
        fillYesNoListBox((cUIListBox*)pWidget, 0);
    } else if (isNamed(pWidget->mHashName, "LBMonth")) {
        fillMonthListBox((cUIListBox*)pWidget, 1);
    } else if (isNamed(pWidget->mHashName, "LBDay")) {
        fillDayListBox((cUIListBox*)pWidget, 1, 1985, 1);
    } else if (isNamed(pWidget->mHashName, "LBYear")) {
        fillYearListBox((cUIListBox*)pWidget, 1985);
    } else if (isNamed(pWidget->mHashName, "LBGender")) {
        fillGenderListBox((cUIListBox*)pWidget, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetEvent__19cFEStateCreateStep2P8cUIThingUi);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    cUIThing* widget = pWidget;
    switch (msg) {
    case kONCHANGE:
        if (mbScreenReady != 0) {
            if (isNamed(widget->mHashName, "LBMonth")) {
                mpAccount->mBornMonth = ((cUIListBox*)widget)->getCurrentEntryData();
                cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (isNamed(widget->mHashName, "LBYear")) {
                char text[16];
                mpAccount->mBornYear = ((cUIListBox*)widget)->mCurrentEntry + 1900;
                sprintf(text, "%d", mpAccount->mBornYear);
                ((cUIListBox*)widget)->setEntryByAsciiString(0, text, 0);
                mpAccount->mParentMail.Reset();
                cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
                if (box != 0) {
                    tLobbyAccount* account = mpAccount;
                    fillDayListBox(box, account->mBornMonth, account->mBornYear, account->mBornDay);
                }
            }
            if (isNamed(widget->mHashName, "LBDay")) {
                mpAccount->mBornDay = ((cUIListBox*)widget)->getCurrentEntryData();
            }
            if (isNamed(widget->mHashName, "LBGender")) {
                mpAccount->mGender = ((cUIListBox*)widget)->getCurrentEntryData();
            }
            if (isNamed(widget->mHashName, "LBLegalYesNo")) {
                mpAccount->mLegalAccepted = ((cUIListBox*)widget)->getCurrentEntryData() == 1;
            }
        }
        break;
    case kONNEXT:
        if (isNamed(widget->mHashName, "StaticSubmit")) {
            if (canSubmit()) {
                submitAccount(1);
            }
        }
        break;
    case kONPREV:
        pushState(new ("cFEStateCreateStep1", 0, 0) cFEStateCreateStep1(mpEngine, 1));
        break;
    case kONMISC: {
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
void cFEStateCreateStep2::fillHelpPopup(cFEStateNetHelpPopup* popup)
{
    popup->setNumHelpOptions(5);
    popup->muiScreenName = GetHashValue32("kT_HELP211CreateNewAccount");
    popup->setDescription(0, GetHashValue32("kT_HELP211UniqueName"));
    popup->setDescription(1, GetHashValue32("kT_HELP211Password"));
    popup->setDescription(2, GetHashValue32("kT_HELP211ValidEmail"));
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(1, GetHashValue32("kT_HELPCmnToggleHighlight"), kHelpObject_LeftRight);
    popup->setOption(2, GetHashValue32("kT_HELPCmnSelectHighlight"), kHelpObject_Cross);
    popup->setOption(3, GetHashValue32("kT_HELPCmnPrevious"), kHelpObject_Triangle);
    popup->setOption(4, GetHashValue32("kT_HELPCmnMembershipAgreement"), kHelpObject_Circle);
    popup->muiBottomText = GetHashValue32("kT_HELP211Note");
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", submitAccount__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
void cFEStateCreateStep2::submitAccount(int connectFirst)
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_NoButton;
    popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211Submitting"));
    popup->info.mbReceivePrev = 0;
    popup->info.miMiscData = kNetPopup_SubmittingAccount;
    showPopup(popup);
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
// Found by peak3project (github.com/peak3project/ssx3).
void cFEStateCreateStep2::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch (pPopup->miMiscData) {
    case kNetPopup_AskSaveNew:
        onSaveAccountPopupEvent(pPopup, Event);
        break;
    case kNetPopup_ParentEmail:
        onParentEmailPopupEvent((cScreenPopup*)pPopup, Event);
        break;
    case kNetPopup_InvalidParentEmail:
        onInvalidParentEmailPopupEvent(pPopup, Event);
        break;
    case kNetPopup_Connecting:
        onVerifyPopupEvent(pPopup, Event);
        break;
    case kNetPopup_SaveAccount:
        onAccountMemPopupEvent(pPopup, Event);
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
int cFEStateCreateStep2::onNetEvent(int eventType, void* eventData)
{
    switch (eventType) {
    case kNetEvent_LobbyConnect:
        LobbyMan_mLobbyMan->createAccount(&LobbyMan_mLobbyMan->mNewAccount);
        break;
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_2Option;
        cPopupInfo* info = &popup->info;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211Congratulations2"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = kNetPopup_AskSaveNew;
        showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_mLobbyMan->resetNewAccount();
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    case kNetEvent_Error:
        handleAccountError((online_ErrorEvent*)eventData);
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", handleAccountError__19cFEStateCreateStep2PQ26online10ErrorEvent);
#ifdef SKIP_ASM
void cFEStateCreateStep2::handleAccountError(online_ErrorEvent* event)
{
    switch ((unsigned int)event->mError) {
    case kLobbyErr_dupl:
        pushState(new ("cFEStateCreateDuplicate", 0, 0) cFEStateCreateDuplicate(mpEngine, 1));
        break;
    case kLobbyErr_tooy:
        checkAge(((online_AcctTooYoungEvent*)event)->mAge);
        break;
    case kLobbyErr_pmal:
        if (mpAccount->mParentMail.getData()->DataLength != 0) {
            cScreenPopup* popup = createPopup();
            popup->info.meType = ePopupType_1Option;
            cPopupInfo* info = &popup->info;
            popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211InvalidParentalEmail"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
            popup->info.miMiscData = kNetPopup_InvalidParentEmail;
            showPopup(popup);
        } else {
            checkAge(17);
        }
        break;
    default:
        cFEStateNet::onNetEvent(event->mType, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onVerifyPopupEvent__19cFEStateCreateStep2P8cUIStatei);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0 || event == kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Load, 0, 0);
        accountMem->miMiscData = kNetPopup_AccountMem;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__19cFEStateCreateStep2P8cUIStatei);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateCreateStep2::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0: case kONSCREENPOPUPOPTION1: case kONSCREENPOPUPPREV:
        mbSaveAccount = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONSCREENPOPUPOPTION2:
        mbSaveAccount = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, event);
        if (mbSaveAccount != 0) {
            cScreenPopup* nextPopup = createPopup();
            cPopupInfo* info = &nextPopup->info;
            nextPopup->info.meType = ePopupType_2Option;
            nextPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP204SaveAccount"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            nextPopup->info.mbReceivePrev = 0;
            nextPopup->info.miMiscData = kNetPopup_AskSaveNew;
            showPopup(nextPopup);
        } else {
            cScreenPopup* nextPopup = createPopup();
            cPopupInfo* info = &nextPopup->info;
            nextPopup->info.meType = ePopupType_1Option;
            nextPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP201Verify"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
            nextPopup->info.miMiscData = kNetPopup_Connecting;
            showPopup(nextPopup);
            LobbyMan_mLobbyMan->mUserName = mpAccount->mName.Str;
            LobbyMan_mLobbyMan->mPassword = mpAccount->mPassword.Str;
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
void cFEStateCreateStep2::onInvalidParentEmailPopupEvent(cUIState* popup, int event)
{
    if (event == kONPOPUPDESTROY) {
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
void cFEStateCreateStep2::onParentEmailPopupEvent(cScreenPopup* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0) {
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
        mpAccount->mParentMail = popup->mszInputText.Str;
        submitAccount(0);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__19cFEStateCreateStep2P8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateCreateStep2::onSaveAccountPopupEvent(cUIState* popup, unsigned int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* newPopup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Save,
                                      mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = kNetPopup_SaveAccount;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
        break;
    }
    case kONSCREENPOPUPOPTION1:
    case kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, event);
        cScreenPopup* newPopup = createPopup();
        newPopup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &newPopup->info;
        newPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP201Verify"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        newPopup->info.miMiscData = kNetPopup_Connecting;
        showPopup(newPopup);
        LobbyMan_mLobbyMan->mUserName = mpAccount->mName.Str;
        LobbyMan_mLobbyMan->mPassword = mpAccount->mPassword.Str;
        LobbyMan_mLobbyMan->authenticate();
        break;
    }
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornMonth__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::selectBornMonth()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBMonth"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mBornMonth, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornDay__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::selectBornDay()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBDay"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mBornDay, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectBornYear__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::selectBornYear()
{
    char text[16];
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBYear"));
    if (box != 0) {
        sprintf(text, "%d", mpAccount->mBornYear);
        box->setEntryByAsciiString(0, text, 0);
        box->setCurrentEntryByIndex((unsigned char)(mpAccount->mBornYear - 108));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectGender__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::selectGender()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBGender"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mGender, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", selectLegalAccepted__19cFEStateCreateStep2);
#ifdef SKIP_ASM
void cFEStateCreateStep2::selectLegalAccepted()
{
    cUIListBox* box = (cUIListBox*)mpScreen->getObjectByHashName(GetHashValue32("LBLegalYesNo"));
    if (box != 0) {
        unsigned char out = 0;
        box->getEntryByData(mpAccount->mLegalAccepted != 0, &out);
        box->setCurrentEntryByIndex(out);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillGenderListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
void cFEStateCreateStep2::fillGenderListBox(cUIListBox* box, int male)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    box->addEntryByStringID(GetHashValue32("kT_CMNMale"), 0);
    box->addEntryByStringID(GetHashValue32("kT_CMNFemale"), (void*)1);
    box->getEntryByData(male == 0, &out);
    box->setCurrentEntryByIndex(out);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillMonthListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
void cFEStateCreateStep2::fillMonthListBox(cUIListBox* box, int)
{
    unsigned char out = 0;
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    box->addEntryByStringID(GetHashValue32("kT_CMNJanuary"), (void*)1);
    box->addEntryByStringID(GetHashValue32("kT_CMNFebruary"), (void*)2);
    box->addEntryByStringID(GetHashValue32("kT_CMNMarch"), (void*)3);
    box->addEntryByStringID(GetHashValue32("kT_CMNApril"), (void*)4);
    box->addEntryByStringID(GetHashValue32("kT_CMNMay"), (void*)5);
    box->addEntryByStringID(GetHashValue32("kT_CMNJune"), (void*)6);
    box->addEntryByStringID(GetHashValue32("kT_CMNJuly"), (void*)7);
    box->addEntryByStringID(GetHashValue32("kT_CMNAugust"), (void*)8);
    box->addEntryByStringID(GetHashValue32("kT_CMNSeptember"), (void*)9);
    box->addEntryByStringID(GetHashValue32("kT_CMNOctober"), (void*)10);
    box->addEntryByStringID(GetHashValue32("kT_CMNNovember"), (void*)11);
    box->addEntryByStringID(GetHashValue32("kT_CMNDecember"), (void*)12);
    box->getEntryByData(1, &out);
    box->setCurrentEntryByIndex(out);
    box->setCurrentEntryByIndex(1);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillYearListBox__19cFEStateCreateStep2P10cUIListBoxi);
#ifdef SKIP_ASM
void cFEStateCreateStep2::fillYearListBox(cUIListBox* box, int year)
{
    char text[16];
    box->deleteAllEntries();
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    box->setCallbackListBox(103);
    sprintf(text, "%d", year);
    box->setEntryByAsciiString(0, text, 0);
    box->setCurrentEntryByIndex((unsigned char)(year - 108));
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", fillDayListBox__19cFEStateCreateStep2P10cUIListBoxiii);
#ifdef SKIP_ASM
void cFEStateCreateStep2::fillDayListBox(cUIListBox* box, int month, int year, int day)
{
    char text[16];
    unsigned char index;
    int numDays = getDaysInMonth(month, year);
    box->deleteAllEntries();
    box->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
    box->mAttr.mWrap = true;
    int i;
    for (i = 1; i < numDays + 1; i++) {
        sprintf(text, "%d", i);
        box->addEntryByAsciiString(text, i);
    }
    if (numDays < day) {
        day = numDays;
        mpAccount->mBornDay = day;
    }
    index = 0;
    box->getEntryByData(day, &index);
    box->setCurrentEntryByIndex(index);
    box->setVisible(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isLeapYear__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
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
// Found by candidtheartist (github.com/candidtheartist/ssx3).
int cFEStateCreateStep2::getDaysInMonth(int month, int year)
{
    if (month == 2) {
        if (isLeapYear(year)) {
            return 29;
        }
        return 28;
    }
    if (month >= 8) {
        month++;
    }
    if (month % 2 == 1) {
        return 31;
    }
    return 30;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", isEmailAddress__19cFEStateCreateStep2PCc);
#ifdef SKIP_ASM
bool cFEStateCreateStep2::isEmailAddress(const char* str)
{
    int hasDot = 0;
    int hasAt = 0;
    int length = strlen(str);
    int i;
    for (i = 0; i < length; i++) {
        if (str[i] == '@') {
            hasAt = 1;
        } else if (str[i] == '.') {
            hasDot = 1;
        }
    }
    if (hasAt) {
        return hasDot != 0;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", canSubmit__19cFEStateCreateStep2);
#ifdef SKIP_ASM
bool cFEStateCreateStep2::canSubmit()
{
    int accepted = checkLegalAccepted();
    return accepted != 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkAge__19cFEStateCreateStep2i);
#ifdef SKIP_ASM
bool cFEStateCreateStep2::checkAge(int age)
{
    cPopupInfo unused;              // (its constructor runs)
    if (age < 13) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &popup->info;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211UnderAge"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
        return false;
    } else if (age < 18) {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_EntryBox;
        popup->info.miMaxChars = 50;
        cPopupInfo* info = &popup->info;
        popup->info.mtTitle.setID(GetHashValue32("kT_POPUPParentEmail"));
        popup->info.mtEntryBoxTitle.setID(GetHashValue32("kT_POPUPParentEmail"));
        popup->info.mtEntryBoxInitial.psz = mpAccount->mParentMail.Str;
        popup->info.mtEntryBoxInitial.eType = ePopupStringType_Ascii;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211Age13to17"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_ParentEmail;
        showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", checkLegalAccepted__19cFEStateCreateStep2);
#ifdef SKIP_ASM
bool cFEStateCreateStep2::checkLegalAccepted()
{
    cPopupInfo unused;              // (its constructor runs)
    if (mpAccount->mLegalAccepted == 0) {
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = ePopupType_1Option;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211AcceptLegal"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_AccountInfo;
        showPopup(popup);
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", __23cFEStateCreateDuplicateP9cUIEnginei);
#ifdef SKIP_ASM
cFEStateCreateDuplicate::cFEStateCreateDuplicate(cUIEngine* pEngine, int bAccount) : cFEStateNet(pEngine, 0)
{
    mbAccount = bAccount;
    mHashName = kFESTATE_CREATEACCOUNT3;
    mNeedsLobby = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onCreateScreen__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::onCreateScreen()
{
    mpAccount = &LobbyMan_mLobbyMan->mNewAccount;
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = engine->addScreenByHashName(this, GetHashValue32("212create_duplicate"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    showNameSuggestions();
    cFEStateNet::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onUpdate__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::onUpdate()
{
    cFEStateNet::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onWidgetCreate__23cFEStateCreateDuplicateP8cUIThing);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::onWidgetCreate(cUIThing* pWidget)
{
    cUIText* text = (cUIText*)pWidget;
    char name[64];
    if (isNamed(text->mHashName, "SelectNew")) {
        text->mMiscData = kNumNames;
    } else if (mbAccount == 0 && isNamed(text->mHashName, "TextTitle")) {
        text->setUnicodeStringByID(GetHashValue32("kT_TITLEDuplicateUser"));
    } else if (mbAccount == 0 && isNamed(text->mHashName, "StaticMenuName")) {
        text->setUnicodeStringByID(GetHashValue32("kT_212SuggestedUser"));
    } else {
        int i;
        for (i = 0; i < kNumNames; i++) {
            sprintf(name, "SelectName%d", i);
            if (isNamed(text->mHashName, name)) {
                text->setAsciiString(name);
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
void cFEStateCreateDuplicate::onWidgetEvent(cUIThing* pWidget, unsigned int msg)
{
    switch (msg) {
    case kONNEXT: {
        int option = pWidget->mMiscData;
        if (option == kNumNames) {
            if (mbAccount != 0) {
                openKeyboardWithLabelID(0, GetHashValue32("kT_TITLEDuplicateAccount"), "", 0, -1, 16);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(eKeyboard_SPACE, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            } else {
                openKeyboardWithLabelID(0, GetHashValue32("kT_TITLEDuplicateUser"), "", 0, -1, 12);
                mpKeyboard->mbDisableForFirst = 1;
                mpKeyboard->setIncludeKey(eKeyboard_SPACE, 1, eKeyStateType_Both);
                mpKeyboard->setIncludeKey(eKeyboard_APOS, 0, eKeyStateType_Both);
            }
        } else if (mbAccount != 0) {
            tLobbyAccount* lobbyAccount = mpAccount;
            lobbyAccount->mName = lobbyAccount->mNameOptions[option];
            resubmitAccount();
        } else {
            // (through a pointer: retail adds the index first)
            createPersona((&mpAccount->mNameOptions[0])[option].Str);
        }
        break;
    }
    case kONPREV:
        if (mbAccount != 0) {
            BuddyMan::getBuddyMan()->disconnect();
            LobbyMan_mLobbyMan->disconnect();
            cFEStateNetAccountMem* popup = new ("cFEStateNetAccountMem", 0, 0)
                    cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Load, 0, 0);
            popup->miMiscData = kNetPopup_AccountMem;
            mpScreen->mpState->mpEngine->mStateStack.pushPopup(popup);
        } else {
            pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        }
        break;
    case kONKEYBOARDEND:
        if (mbAccount != 0) {
            mpAccount->mName = mpKeyboard->mszEditString;
            resubmitAccount();
        } else {
            createPersona(mpKeyboard->mszEditString);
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
    popup->setOption(0, GetHashValue32("kT_HELPCmnChangeHighlight"), kHelpObject_UpDown);
    popup->setOption(1, GetHashValue32("kT_HELPCmnSelectHighlight"), kHelpObject_Cross);
    popup->setOption(2, GetHashValue32("kT_HELPCmnPrevious"), kHelpObject_Triangle);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", resubmitAccount__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::resubmitAccount()
{
    cScreenPopup* popup = createPopup();
    popup->info.meType = ePopupType_NoButton;
    popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211Submitting"));
    popup->info.miMiscData = kNetPopup_SubmittingAccount;
    popup->info.mbReceivePrev = 0;
    showPopup(popup);
    LobbyMan_mLobbyMan->createAccount(&LobbyMan_mLobbyMan->mNewAccount);
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", createPersona__23cFEStateCreateDuplicatePCc);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::createPersona(const char* name)
{
    if ((int)strlen(name) < 3) {
        cScreenPopup* popup = createPopup();
        cPopupInfo* info = &popup->info;
        popup->info.meType = ePopupType_1Option;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP220PersonaNameLength"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNOK"));
        popup->info.miMiscData = kNetPopup_PersonaNameLength;
        showPopup(popup);
    } else {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_NoButton;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP220SubmittingPersona"));
        popup->info.miMiscData = kNetPopup_SubmittingPersona;
        popup->info.mbReceivePrev = 0;
        showPopup(popup);
        LobbyMan_mLobbyMan->createPersona(name);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", showNameSuggestions__23cFEStateCreateDuplicate);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::showNameSuggestions()
{
    char name[64];
    int i;
    for (i = 0; i < kNumNames; i++) {
        sprintf(name, "SelectName%d", i);
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(name));
        if (text != 0) {
            tLobbyAccount* account = mpAccount;
            if (i < account->mNumNameOptions) {
                text->setAsciiString((&account->mNameOptions[0])[i].Str);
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
int cFEStateCreateDuplicate::onNetEvent(int eventType, void* eventData)
{
    switch (eventType) {
    case kNetEvent_AccountCreated: {
        cScreenPopup* popup = createPopup();
        popup->info.meType = ePopupType_2Option;
        cPopupInfo* info = &popup->info;
        popup->info.mtMessage.setID(GetHashValue32("kT_POPUP211Congratulations2"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
        info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
        popup->info.mbReceivePrev = 0;
        popup->info.miMiscData = kNetPopup_AskSaveNew;
        showPopup(popup);
        break;
    }
    case kNetEvent_Authentication:
        LobbyMan_mLobbyMan->resetNewAccount();
        // fall through
    case kNetEvent_PersonaCreated:
        pushState(new ("cFEStateSelectPersona", 0, 0) cFEStateSelectPersona(mpEngine));
        break;
    case kNetEvent_Error:
        if (((online_ErrorEvent*)eventData)->mError == kLobbyErr_dupl) {
            cScreenPopup* openPopup = mpPopup;
            if (openPopup != 0) {
                int popupId = openPopup->miMiscData;
                if (popupId == kNetPopup_SubmittingAccount || popupId == kNetPopup_SubmittingPersona) {
                    mpEngine->mStateStack.pop(1);
                }
            }
            showNameSuggestions();
        } else {
            cFEStateNet::onNetEvent(eventType, eventData);
        }
        break;
    default:
        return cFEStateNet::onNetEvent(eventType, eventData);
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onPopupEvent__23cFEStateCreateDuplicateP8cUIStateUi);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::onPopupEvent(cUIState* pPopup, unsigned int Event)
{
    switch ((unsigned int)pPopup->miMiscData) {
    case kNetPopup_AskSaveNew:
        onSaveAccountPopupEvent(pPopup, Event);
        break;
    case kNetPopup_Connecting:
        onVerifyPopupEvent(pPopup, Event);
        break;
    case kNetPopup_SaveAccount:
        onAccountMemPopupEvent(pPopup, Event);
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
void cFEStateCreateDuplicate::onVerifyPopupEvent(cUIState* popup, int event)
{
    if (event == kONSCREENPOPUPOPTION0 || event == kONSCREENPOPUPPREV) {
        cFEStateNet::onPopupEvent(popup, event);
        BuddyMan::getBuddyMan()->disconnect();
        LobbyMan_mLobbyMan->disconnect();
        cFEStateNetAccountMem* accountMem = new ("cFEStateNetAccountMem", 0, 0)
            cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Load, 0, 0);
        accountMem->miMiscData = kNetPopup_AccountMem;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(accountMem);
    } else {
        cFEStateNet::onPopupEvent(popup, event);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onSaveAccountPopupEvent__23cFEStateCreateDuplicateP8cUIStatei);
#ifdef SKIP_ASM
void cFEStateCreateDuplicate::onSaveAccountPopupEvent(cUIState* popup, int event)
{
    switch ((unsigned int)event) {
    case kONSCREENPOPUPOPTION0: {
        cFEStateNet::onPopupEvent(popup, kONSCREENPOPUPOPTION0);
        cFEStateNetAccountMem* newPopup = new ("cFEStateNetAccountMem", 0, 0)
                cFEStateNetAccountMem(mpEngine, this, cFEStateNetAccountMem::kMode_Save,
                                      mpAccount->mName.Str, mpAccount->mPassword.Str);
        newPopup->miMiscData = kNetPopup_SaveAccount;
        mpScreen->mpState->mpEngine->mStateStack.pushPopup(newPopup);
        break;
    }
    case kONSCREENPOPUPOPTION1:
    case kONSCREENPOPUPPREV: {
        cFEStateNet::onPopupEvent(popup, event);
        cScreenPopup* newPopup = createPopup();
        newPopup->info.meType = ePopupType_1Option;
        cPopupInfo* info = &newPopup->info;
        newPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP201Verify"));
        info->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
        newPopup->info.miMiscData = kNetPopup_Connecting;
        showPopup(newPopup);
        LobbyMan_mLobbyMan->mUserName = mpAccount->mName.Str;
        LobbyMan_mLobbyMan->mPassword = mpAccount->mPassword.Str;
        LobbyMan_mLobbyMan->authenticate();
        break;
    }
    default:
        cFEStateNet::onPopupEvent(popup, event);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatenetcreate", onAccountMemPopupEvent__23cFEStateCreateDuplicateP8cUIStatei);
#ifdef SKIP_ASM
// Found by peak3project (github.com/peak3project/ssx3).

void cFEStateCreateDuplicate::onAccountMemPopupEvent(cUIState* popup, int event)
{
    switch (event) {
    case kONSCREENPOPUPOPTION0: case kONSCREENPOPUPOPTION1: case kONSCREENPOPUPPREV:
        mbAskSave = 0;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONSCREENPOPUPOPTION2:
        mbAskSave = 1;
        cFEStateNet::onPopupEvent(popup, event);
        break;
    case kONPOPUPDESTROY:
        cFEStateNet::onPopupEvent(popup, event);
        if (mbAskSave != 0) {
            cScreenPopup* newPopup = createPopup();
            cPopupInfo* info = &newPopup->info;
            newPopup->info.meType = ePopupType_2Option;
            newPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP204SaveAccount"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_CMNYes"));
            info->setPopupOptionNames2(1, GetHashValue32("kT_CMNNo"));
            newPopup->info.miDefaultOption = 0;
            newPopup->info.mbReceivePrev = 0;
            newPopup->info.miMiscData = kNetPopup_AskSaveNew;
            showPopup(newPopup);
        } else {
            cScreenPopup* newPopup = createPopup();
            cPopupInfo* info = &newPopup->info;
            newPopup->info.meType = ePopupType_1Option;
            newPopup->info.mtMessage.setID(GetHashValue32("kT_POPUP201Verify"));
            info->setPopupOptionNames2(0, GetHashValue32("kT_BTNCancel"));
            newPopup->info.miMiscData = kNetPopup_Connecting;
            showPopup(newPopup);
            LobbyMan_mLobbyMan->mUserName = mpAccount->mName.Str;
            LobbyMan_mLobbyMan->mPassword = mpAccount->mPassword.Str;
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
