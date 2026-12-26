#ifndef FE_FESTATENETCREATE_H
#define FE_FESTATENETCREATE_H
#pragma interface

// The account creation screens, which fill in a LobbyMan account form (tLobbyAccount, online/lobbyman.h).
//
// cFEStateCreateStep1: account name, password, e-mail and the two "may we write to you" boxes.
//
// cFEStateCreateStep2: birth date, gender, and what follows from them (the parents' e-mail address for a child).
//
// docs/classes/festatenetcreate.md has the evidence for the layouts and the names.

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
    tLobbyAccount* mpAccount;       // 0x6D0
    cBXString mszSavedPassword;     // 0x6D4
    cBXString mszSavedConfirm;      // 0x6D8
    cBXString mszSavedMail;         // 0x6DC
    int miSavedSpam[2];             // 0x6E0
    int mbSaveAccount;              // 0x6E8 (name ours)
    int mbNewAccount;               // 0x6EC
    cUIText* mpStaticContinue;      // 0x6F0

    // The keyboard popup's miMiscData, by the field typed (names ours).
    enum { kKeyboardName = 10, kKeyboardPassword = 11, kKeyboardConfirmPassword = 12, kKeyboardMail = 13 };
    // tLobbyAccount::mSpam (names ours).
    enum { kSpam_Inform = 0, kSpam_ShareInfo = 1 };

    cFEStateCreateStep1(cUIEngine* pEngine, int bNewAccount);
    cFEStateCreateStep1() : cFEStateNet(0, 0)
    {
        mbNewAccount = 1;
        mpStaticContinue = 0;
    }
    virtual ~cFEStateCreateStep1() {}
    virtual void onPopupEvent(cUIState*pPopup, unsigned int Event);
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool bFirstTime);
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onSaveAccountPopupEvent(cUIState* popup, int kind);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    int onNetEvent(int eventType, void* eventData);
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
CHECK_OFFSET(cFEStateCreateStep1, mbNewAccount, 0x6EC);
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
    tLobbyAccount* mpAccount;       // 0x6D0
    int mbScreenReady;              // 0x6D4
    int mbSaveAccount;              // 0x6D8 (name ours)
    int unk_6DC;                    // 0x6DC

    // The keyboard popup's miMiscData, by the field typed (names ours).
    enum { kKeyboardName = 10, kKeyboardPassword = 11, kKeyboardConfirmPassword = 12, kKeyboardMail = 13 };
    // tLobbyAccount::mSpam (names ours).
    enum { kSpam_Inform = 0, kSpam_ShareInfo = 1 };

    cFEStateCreateStep2(cUIEngine* pEngine) __asm__("__19cFEStateCreateStep2P9cUIEngine");
    cFEStateCreateStep2() : cFEStateNet(0, 0) {}
    virtual ~cFEStateCreateStep2() {}
    virtual void onCreateScreen();
    virtual void onWidgetCreate(cUIThing* pWidget);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void submitAccount(int connectFirst);
    int onNetEvent(int eventType, void* eventData);
    void handleAccountError(online_ErrorEvent* event);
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
    void fillGenderListBox(cUIListBox* box, int male);
    void fillMonthListBox(cUIListBox* box, int);
    void fillYearListBox(cUIListBox* box, int year);
    void fillDayListBox(cUIListBox* box, int month, int year, int sel);
    int isLeapYear(int year);
    int getDaysInMonth(int month, int year);
    bool isEmailAddress(const char* email);
    bool canSubmit();
    bool checkAge(int age);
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
