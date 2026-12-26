#ifndef FE_FESTATENETCREATE_H
#define FE_FESTATENETCREATE_H
#pragma interface

// The online account-creation screens (EA's d:/ssx/code/source/fe/festatenetcreate.cpp: the preview's assert at line
// 1102 sits in cFEStateCreateStep2's onPopupEvent, retail cFEStateCreateStep2::onPopupEvent; Step1's code comes right before it in
// link order). Both are cFEStateNet states (fe/festatenet.h, 0x6D0) that edit a LobbyMan account form
// (tLobbyAccount, online/lobbyman.h). Two classes live here:
//
// cFEStateCreateStep1: screen "210create_step1": account name, password, confirmation, e-mail and the two
// "inform me" / "share info" yes-no boxes. Size 0x6F4: cFEStateCreateStep1 is allocated with
// cMemMan_alloc(0x6F4, "cFEStateCreateStep1") (cFEStateSelectPersona::onWidgetEvent, cFEStateCreateStep2::onWidgetEvent, cFEStateLogin::onWidgetEvent, cFEStateOnlineAgreement::onWidgetEvent) and
// constructed by cFEStateCreateStep1::cFEStateCreateStep1(mem, pEngine, bEdit); every own field ends below 0x6F4. Constructors cFEStateCreateStep1::cFEStateCreateStep1
// and the default cFEStateCreateStep1::cFEStateCreateStep1 (fe/all_in_one_festate; the preview's
// __19cFEStateCreateStep1), destructor cFEStateCreateStep1__cFEStateCreateStep1
// (fe/all_in_one_festate; the preview's _$_19cFEStateCreateStep1). Retail vtable cFEStateCreateStep1_vtbl (32 slots: 1
// dtor, 4
// onCreateScreen cFEStateCreateStep1::onCreateScreen, 7 onGainTransition cFEStateCreateStep1::onGainTransition, 12 onUpdate cFEStateCreateStep1::onUpdate, 17 onPopupEvent
// cFEStateCreateStep1::onPopupEvent, 18 onWidgetCreate cFEStateCreateStep1::onWidgetCreate, 19 onWidgetEvent cFEStateCreateStep1::onWidgetEvent, 25 cFEStateCreateStep1::fillHelpPopup (help text),
// 29 cFEStateCreateStep1::isOnlineState, 31 cFEStateCreateStep1::onNetEvent (net event 0xCE)). Methods:
// fe/festatenetcreate 0x1B88F0-0x1BA358.
//
// cFEStateCreateStep2: screen "211create_step2": birth date, gender and the spam option of the same form. Size
// 0x6E0: cMemMan_alloc(0x6E0, "cFEStateCreateStep2") + cFEStateCreateStep2::cFEStateCreateStep2(mem, pEngine) (cFEStateCreateStep1::onWidgetEvent, cFEStateOnlineAgreement::onWidgetEvent);
// own fields end below 0x6E0. Constructors cFEStateCreateStep2::cFEStateCreateStep2 and the default
// cFEStateCreateStep2::cFEStateCreateStep2 (fe/all_in_one_festate),
// destructor cFEStateCreateStep2__cFEStateCreateStep2 (fe/all_in_one_festate; the preview's _$_19cFEStateCreateStep2).
// Retail vtable cFEStateCreateStep2_vtbl
// (slots 4 onCreateScreen cFEStateCreateStep2::onCreateScreen, 12 onUpdate cFEStateCreateStep2::onUpdate, 17 onPopupEvent cFEStateCreateStep2::onPopupEvent, 18
// onWidgetCreate cFEStateCreateStep2::onWidgetCreate, 19 onWidgetEvent cFEStateCreateStep2::onWidgetEvent, 25 cFEStateCreateStep2::fillHelpPopup, 29 cFEStateCreateStep2::isOnlineState, 31
// cFEStateCreateStep2::onNetEvent). Methods: fe/festatenetcreate 0x1BA3E0-0x1BBC40.
//
// Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. There is no On Tour DWARF for
// these classes (On Tour has no online FE) and the preview keeps no accessors (tools/layout_xlate.py: preview
// 0xC4/0xC8 = retail 0x6EC/0x6F0 for Step1, a +0x628 shift; Step2 +0x624), so the own fields are named from their
// retail use. Evidence tags:
//   [R] retail's constructors / destructors named above (and cFEStateNet's, see fe/festatenet.h);
//   [P] the July 2003 preview (see fe/festatenet.h);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only.
// Popup events (cScreenPopup::onPopupEvent / onWidgetEvent): 0xF + i = option i chosen, 0x14 = back, 0x16 = the popup
// closed (fe/screenpopup.h).

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"

struct tLobbyAccount;
struct cUIText;

struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateCreateStep1 : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateCreateStep1_vtbl (32 slots), stored by cFEStateCreateStep1::cFEStateCreateStep1 /
    //       cFEStateCreateStep1::cFEStateCreateStep1 after the cFEStateNet ctor and by the destructor
    //       cFEStateCreateStep1__cFEStateCreateStep1
    // cFEStateCreateStep1's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateCreateStep1::cFEStateCreateStep1 stores 0x4D
    //       (edit) or 0x50 (create)
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateCreateStep1
    tLobbyAccount* mpAccount;       // 0x6D0 [U] the account form being edited: onCreateScreen cFEStateCreateStep1::onCreateScreen stores
                                    //       (char*)LobbyMan_mLobbyMan + 0x2B0 when mbEditAccount, else + 0x260 (online/lobbyman.h); every text box
                                    //       reads / writes its mName/mPassword/unk_08/mMail/mSpam fields (cFEStateCreateStep1::showAccountName..cFEStateCreateStep1::selectShareInfoOption, cFEStateCreateStep1::handleKeyboardText)
    cBXString mszSavedPassword;     // 0x6D4 [R] cBXString (cFEStateCreateStep1::cFEStateCreateStep1 stores the empty-string rep cBXString_EmptyString, cFEStateCreateStep1__cFEStateCreateStep1
                                    //       destroys it); [U] cFEStateCreateStep1::saveAccountFields saves mpAccount->mPassword here when editing, cFEStateCreateStep1::restoreAccountFields restores it,
                                    //       cFEStateCreateStep1::markChangedFields sets mpAccount->mChangePassword when it differs
    cBXString mszSavedConfirm;      // 0x6D8 [R] cBXString (as above); [U] the saved mpAccount->unk_08 (cFEStateCreateStep1::saveAccountFields / cFEStateCreateStep1::restoreAccountFields)
    cBXString mszSavedMail;         // 0x6DC [R] cBXString (as above); [U] the saved mpAccount->mMail; cFEStateCreateStep1::markChangedFields sets mChangeMail when
                                    //       it differs
    int miSavedSpam[2];             // 0x6E0 [U] cFEStateCreateStep1::saveAccountFields saves mpAccount->mSpam[0..1], cFEStateCreateStep1::restoreAccountFields restores them, cFEStateCreateStep1::markChangedFields
                                    //       sets mpAccount->mChangeSpam when either differs
    int mbSaveAccount;              // 0x6E8 (name ours) [U] cFEStateCreateStep1::onAccountMemPopupEvent (popup 0x82C events): 1 on 0x11 (option 2),
                                    //       0 on 0xF/0x10/0x14; on 0x16 it opens the "kT_POPUP204SaveAccount" yes/no
                                    //       popup when set, else pushes cFEStateSelectPersona
    int mbEditAccount;              // 0x6EC [R] cFEStateCreateStep1::cFEStateCreateStep1's 3rd argument (mHashName 0x4D when set, 0x50 when not), 1 in the default
                                    //       ctor; [U] onCreateScreen picks the form from it, onWidgetCreate/onWidgetEvent/cFEStateCreateStep1::saveAccountFields test it
    cUIText* mpStaticContinue;      // 0x6F0 [R] 0; [U] onWidgetCreate cFEStateCreateStep1::onWidgetCreate: widget "StaticContinue"; onGainTransition
                                    //       cFEStateCreateStep1::onGainTransition enables it (its slot 8) only when all four strings are set (cFEStateCreateStep1::isFormFilled)

    cFEStateCreateStep1(cUIEngine* pEngine, int bNewAccount);
    cFEStateCreateStep1() : cFEStateNet(0, 0)
    {
        mbEditAccount = 1;
        mpStaticContinue = 0;
    }
    virtual ~cFEStateCreateStep1() {}
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* w, unsigned int msg);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onSaveAccountPopupEvent(cUIState* popup, int kind);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    int onNetEvent(int msgId, void* data);
    bool isFormFilled();
    void showAccountName();
    void showPassword();
    void showConfirmPassword();
    void showEmail();
    void selectInformOption();
    void selectShareInfoOption();
    void handleKeyboardText();
    void setFittedText(cUIText* text, char* str);
    int checkEmail();
    bool isEmailAddress(const char* str);
    int checkAccountName();
    bool isCharInRange(signed char val, signed char lo, signed char hi);
    int checkPassword();
    int checkForm();
    void saveAccountFields();
    void restoreAccountFields();
    void submitAccountEdit();
    void markChangedFields();
    int isOnlineState() { return 0; }
};

CHECK_OFFSET(cFEStateCreateStep1, mpAccount, 0x6D0);
CHECK_OFFSET(cFEStateCreateStep1, mszSavedPassword, 0x6D4);
CHECK_OFFSET(cFEStateCreateStep1, mszSavedConfirm, 0x6D8);
CHECK_OFFSET(cFEStateCreateStep1, mszSavedMail, 0x6DC);
CHECK_OFFSET(cFEStateCreateStep1, miSavedSpam, 0x6E0);
CHECK_OFFSET(cFEStateCreateStep1, mbSaveAccount, 0x6E8);
CHECK_OFFSET(cFEStateCreateStep1, mbEditAccount, 0x6EC);
CHECK_OFFSET(cFEStateCreateStep1, mpStaticContinue, 0x6F0);
CHECK_SIZE(cFEStateCreateStep1, 0x6F4);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateCreateStep1", "cFEStateCreateStep1_vtbl")

struct cFEStateNetHelpPopup;
struct cScreenPopup;
struct cUIListBox;
struct cUIState;
namespace online {
struct ErrorEvent;                  // online/onlineevent.h
}
typedef online::ErrorEvent online_ErrorEvent;

struct cFEStateCreateStep2 : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateCreateStep2_vtbl (32 slots), stored by cFEStateCreateStep2::cFEStateCreateStep2 /
    //       cFEStateCreateStep2::cFEStateCreateStep2 and the destructor cFEStateCreateStep2__cFEStateCreateStep2
    // cFEStateCreateStep2's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateCreateStep2::cFEStateCreateStep2 stores 0x4E
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateCreateStep2
    tLobbyAccount* mpAccount;       // 0x6D0 [U] onCreateScreen cFEStateCreateStep2::onCreateScreen stores (char*)LobbyMan_mLobbyMan + 0x260 (online/lobbyman.h:
                                    //       the new-account form); the boxes read/write its mBornMonth/Day/Year (0x28/0x2C/0x30), mGender 0x34, 0x40
                                    //       (cFEStateCreateStep2::selectBornMonth..cFEStateCreateStep2::selectLegalAccepted, cFEStateCreateStep2::onWidgetEvent, cFEStateCreateStep2::fillDayListBox); cFEStateCreateStep2::onAccountMemPopupEvent sends mName/mPassword
    int mbScreenReady;              // 0x6D4 [U] onCreateScreen cFEStateCreateStep2::onCreateScreen clears it first and sets it once every box is filled;
                                    //       onWidgetEvent cFEStateCreateStep2::onWidgetEvent stores box changes into mpAccount only while it is set
    int mbSaveAccount;              // 0x6D8 (name ours) [U] cFEStateCreateStep2::onAccountMemPopupEvent (popup events): 1 on 0x11 (option 2), 0 on
                                    //       0xF/0x10/0x14; on 0x16 it opens "kT_POPUP204SaveAccount" when set, else
                                    //       "kT_POPUP201Verify" and submits the account (LobbyMan::authenticate)
    int unk_6DC;                    // 0x6DC [U] onCreateScreen cFEStateCreateStep2::onCreateScreen stores 0; no read seen

    // Methods bound to their retail symbols by asm labels.
    cFEStateCreateStep2(cUIEngine* pEngine) __asm__("__19cFEStateCreateStep2P9cUIEngine");
    cFEStateCreateStep2() : cFEStateNet(0, 0) {}
    virtual ~cFEStateCreateStep2() {}
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* box);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void submitAccount(int connectFirst);
    int onNetEvent(int id, void* data);
    void handleAccountError(online_ErrorEvent* msg);
    void onVerifyPopupEvent(cUIState* popup, int event);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    void onInvalidParentEmailPopupEvent(cUIState* popup, int event);
    void onParentEmailPopupEvent(cScreenPopup* popup, int event);
    void onSaveAccountPopupEvent(cUIState* popup, unsigned int kind);
    void selectBornMonth();
    void selectBornDay();
    void selectBornYear();
    void selectGender();
    void selectLegalAccepted();
    void fillGenderListBox(cUIListBox* box, int flag);
    void fillMonthListBox(cUIListBox* box, int ignored);
    void fillYearListBox(cUIListBox* box, int value);
    void fillDayListBox(cUIText* box, int month, int year, int sel)
        __asm__("fillDayListBox__19cFEStateCreateStep2P10cUIListBoxiii");
    int isLeapYear(int year);
    int getDaysInMonth(int month, int year);
    bool isEmailAddress(const char* email);
    bool canSubmit();
    bool checkAge(int code);
    bool checkLegalAccepted();
    int isOnlineState() { return 0; }
};

CHECK_OFFSET(cFEStateCreateStep2, mpAccount, 0x6D0);
CHECK_OFFSET(cFEStateCreateStep2, mbScreenReady, 0x6D4);
CHECK_OFFSET(cFEStateCreateStep2, mbSaveAccount, 0x6D8);
CHECK_OFFSET(cFEStateCreateStep2, unk_6DC, 0x6DC);
CHECK_SIZE(cFEStateCreateStep2, 0x6E0);
RETAIL_VTABLE_ALIAS("_vt$19cFEStateCreateStep2", "cFEStateCreateStep2_vtbl")

#endif /* FE_FESTATENETCREATE_H */
