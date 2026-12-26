#ifndef FE_FESTATENETACCOUNT_H
#define FE_FESTATENETACCOUNT_H
#pragma interface

// The online account screens (EA's d:/ssx/code/source/fe/festatenetaccount.cpp: the preview's assert at line 852
// sits in retail cFEStateSelectPersona::onDeletePersonaPopupEvent, a cFEStateSelectPersona popup handler; cFEUseExistingAccount's code comes right
// before it in both builds, after cFEBlankPopup). Two cFEStateNet states (fe/festatenet.h, 0x6D0) live here:
//
// cFEUseExistingAccount: screen "204use_existing_account": account name and password boxes, "forgot password" /
// "forgot account" requests (by e-mail) and the verify step, then the memory-card save popup
// (cFEStateNetAccountMem) and cFEStateSelectPersona. EA's name: the preview's __21cFEUseExistingAccount and
// _vt$21cFEUseExistingAccount. Size 0x6E4: cMemMan_alloc(0x6E4, "cFEUseExistingAccount") + cFEUseExistingAccount::cFEUseExistingAccount(mem,
// pEngine) (cFEStateLogin::onWidgetEvent, the only site). Constructors cFEUseExistingAccount::cFEUseExistingAccount (cFEStateNet(pEngine, 0), vtable cFEUseExistingAccount_vtbl,
// mHashName 0x35) and the default cFEUseExistingAccount::cFEUseExistingAccount (fe/all_in_one_festate); destructor
// cFEUseExistingAccount__cFEUseExistingAccount (slot 1: destroys
// mszEmail, then cFEStateNet's cFEStateNet__cFEStateNet). Retail vtable cFEUseExistingAccount_vtbl (32 slots: 1 dtor, 4 onCreateScreen
// cFEUseExistingAccount::onCreateScreen, 12 onUpdate cFEUseExistingAccount::onUpdate, 17 onPopupEvent cFEUseExistingAccount::onPopupEvent, 18 onWidgetCreate cFEUseExistingAccount::onWidgetCreate,
// 19 onWidgetEvent cFEUseExistingAccount::onWidgetEvent, 20 cFEUseExistingAccount::onWidgetMenu, 25 cFEUseExistingAccount::fillHelpPopup (help texts), 29 cFEUseExistingAccount::isOnlineState,
// 31 cFEUseExistingAccount::onNetEvent (net events 0xC9/0xCF/0xD2/0xD4)). Methods: fe/festatenetaccount
// 0x1AC010-0x1ACEF8.
//
// cFEStateSelectPersona: screen "220select_persona": the account's persona list ("PersonaMenu"), create / delete
// persona. EA's name: the preview's __21cFEStateSelectPersona / _$_21cFEStateSelectPersona. Size 0x6D8:
// cMemMan_alloc(0x6D8, "cFEStateSelectPersona") + cFEStateSelectPersona::cFEStateSelectPersona(mem, pEngine) at all 10
// sites (fe/festatenetaccount).
// Constructors cFEStateSelectPersona::cFEStateSelectPersona (vtable cFEStateSelectPersona_vtbl, mHashName 0x38) and the
// default cFEStateSelectPersona::cFEStateSelectPersona (fe/all_in_one_festate);
// destructor cFEStateSelectPersona__cFEStateSelectPersona (fe/all_in_one_festate; slot 1; the preview's
// _$_21cFEStateSelectPersona). Retail vtable
// cFEStateSelectPersona_vtbl (33 slots: 4 onCreateScreen cFEStateSelectPersona::onCreateScreen, 12 onUpdate cFEStateSelectPersona::onUpdate, 17 onPopupEvent cFEStateSelectPersona::onPopupEvent,
// 18 onWidgetCreate cFEStateSelectPersona::onWidgetCreate, 19 onWidgetEvent cFEStateSelectPersona::onWidgetEvent, 25 cFEStateSelectPersona::fillHelpPopup (help), 29 cFEStateSelectPersona::isOnlineState,
// 31 cFEStateSelectPersona::onNetEvent (net events), 32 cFEStateSelectPersona::publishPresence, 33
// cFEStateSelectPersona::onDeletePersonaPopupEvent). Methods: fe/festatenetaccount 0x1AD130-0x1ADC30.
//
// Derives from cFEStateNet (fe/festatenet.h); its own members at their retail offsets. There is no On Tour DWARF for
// these classes (On Tour has no online FE), so the own fields are named from their retail use unless noted.
// Evidence tags:
//   [R] retail's constructors / destructors named above (and cFEStateNet's, see fe/festatenet.h);
//   [P] the July 2003 preview (its default constructors, destructors and inline accessors, see fe/festatenet.h);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only.
// Popup events (onPopupEvent / the cFEStateNet popup handlers): 0xF + i = option i chosen, 0x14 = back, 0x16 = the
// popup closed (fe/screenpopup.h). The popup id is the cScreenPopup's miMiscData (+ 0x18), set to 0x8xx by its
// creator.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "bx/bxstring.h"

struct cUIThing;
struct cUIText;

struct cFEStateNetHelpPopup;
struct cScreenPopup;
struct cUIState;

struct cFEUseExistingAccount : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEUseExistingAccount_vtbl (vtables.tsv; 32 slots), stored by cFEUseExistingAccount::cFEUseExistingAccount
    //       / cFEUseExistingAccount::cFEUseExistingAccount after the cFEStateNet ctor and by the destructor
    //       cFEUseExistingAccount__cFEUseExistingAccount
    // cFEUseExistingAccount's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEUseExistingAccount::cFEUseExistingAccount stores
    //       0x35
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEUseExistingAccount
    int unk_6D0;                    // 0x6D0 [R] 0 (cFEUseExistingAccount::cFEUseExistingAccount, cFEUseExistingAccount::cFEUseExistingAccount); no other access seen
    int mbAskSave;                  // 0x6D4 [U] cFEUseExistingAccount::onAccountMemPopupEvent (popup 0x82C, the cFEStateNetAccountMem result): 1 on
                                    //       0x11 (option 2), 0 on 0xF/0x10 (then pushes cFEStateSelectPersona); on
                                    //       0x16 it opens the "kT_POPUP204SaveAccount" yes/no popup (0x81E) when set,
                                    //       then clears it
    int miRequest;                  // 0x6D8 [U] the pending LobbyMan request: onWidgetEvent cFEUseExistingAccount::onWidgetEvent stores 4
                                    //       (verify, "kT_POPUP201Verify") and 2 (forgotten password), cFEUseExistingAccount::onEmailEntryPopupEvent
                                    //       stores 3 (forgotten account name); the net-event handler cFEUseExistingAccount::onNetEvent on
                                    //       0xC9 sends it: 2 -> LobbyMan::requestLostPassword(mUserName), 3 ->
                                    //       LobbyMan::requestLostAccount(mszEmail), 4 -> LobbyMan::authenticate
    cBXString mszEmail;             // 0x6DC [R] cBXString: the empty-string rep cBXString_EmptyString (both ctors), destroyed by
                                    //       the implicit member destructor (~cBXString, flags 2); [U] cFEUseExistingAccount::onEmailEntryPopupEvent assigns
                                    //       the e-mail address the request popup returned (popup + 0x2B0;
                                    //       cBXString_operatorE1); cFEUseExistingAccount::checkEmailEntered opens "kT_POPUP204RequestAccount"
                                    //       when its length (the word before the text) is 0; cFEUseExistingAccount::onNetEvent passes it
                                    //       to LobbyMan::requestLostAccount
    cUIText* mpTextForgotPassword;  // 0x6E0 [R] 0; [U] onWidgetCreate cFEUseExistingAccount::onWidgetCreate: widget
                                    //       "TextForgotPassword"
                                    //       (miMiscData 2), then its slots 25 and 8 with 1; cFEUseExistingAccount::handleKeyboardText calls its
                                    //       slot 8 with 0 once an account name is entered, 1 when the name is empty

    cFEUseExistingAccount(cUIEngine* pEngine);
    cFEUseExistingAccount() : cFEStateNet(0, 0)
    {
        unk_6D0 = 0;
        mpTextForgotPassword = 0;
    }
    virtual ~cFEUseExistingAccount();   // g++'s own symbol _$_21cFEUseExistingAccount (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual void onWidgetCreate(cUIThing* pWidget);
    bool checkPasswordEntered();
    bool checkAccountNameEntered();
    int checkLoginFields();
    bool checkEmailEntered();
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onEmailEntryPopupEvent(cScreenPopup* popup, int event);
    void onVerifyingPopupEvent(cUIState* popup, int event);
    void onAccountMemPopupEvent(cUIState* popup, int kind);
    void onSaveAccountPopupEvent(cUIState* popup, int kind);
    void handleKeyboardText();
    int onNetEvent(int id, void* data);
    int isOnlineState() { return 0; }
};

CHECK_OFFSET(cFEUseExistingAccount, unk_6D0, 0x6D0);
CHECK_OFFSET(cFEUseExistingAccount, mbAskSave, 0x6D4);
CHECK_OFFSET(cFEUseExistingAccount, miRequest, 0x6D8);
CHECK_OFFSET(cFEUseExistingAccount, mszEmail, 0x6DC);
CHECK_OFFSET(cFEUseExistingAccount, mpTextForgotPassword, 0x6E0);
CHECK_SIZE(cFEUseExistingAccount, 0x6E4);
RETAIL_VTABLE_ALIAS("_vt$21cFEUseExistingAccount", "cFEUseExistingAccount_vtbl")

struct cFEStateNetHelpPopup;

struct cFEStateSelectPersona : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateSelectPersona_vtbl (vtables.tsv; 33 slots), stored by cFEStateSelectPersona::cFEStateSelectPersona
    //       / cFEStateSelectPersona::cFEStateSelectPersona after the cFEStateNet ctor and by the destructor
    //       cFEStateSelectPersona__cFEStateSelectPersona
    // cFEStateSelectPersona's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateSelectPersona::cFEStateSelectPersona stores
    //       0x38
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateSelectPersona
    int mbExistingPersona;          // 0x6D0 [R] 0 (cFEStateSelectPersona::cFEStateSelectPersona; not set by the default ctor); [U] onWidgetEvent
                                    //       cFEStateSelectPersona::onWidgetEvent: 1 when an existing persona row is chosen (LobbyMan::selectPersonaAt
                                    //       selects it), 0 when the "create new persona" row opens the keyboard; the
                                    //       net-event handler cFEStateSelectPersona::handlePersonaError picks "kT_POPUPCMNProfanity" (set) or
                                    //       "kT_POPUPCMNProfanityPersona" (clear) on the "filt" reply
    int miDeletePersona;            // 0x6D4 [U] onWidgetEvent cFEStateSelectPersona::onWidgetEvent (message 8, the delete key) stores the
                                    //       persona row and opens "kT_POPUP220DeleteInitial"; cFEStateSelectPersona::onDeletePersonaPopupEvent (popup
                                    //       0x816, option 0xF) deletes it: LobbyMan::deletePersona(LobbyMan, it) (the C body
                                    //       reads it as a void*)

    // Methods bound to their retail symbols by asm labels.
    cFEStateSelectPersona(cUIEngine* pEngine) __asm__("__21cFEStateSelectPersonaP9cUIEngine");
    cFEStateSelectPersona() : cFEStateNet(0, 0) {}
    virtual ~cFEStateSelectPersona() {}
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void createPersona(const char* name);
    void fillPersonaMenu(cUIText* text);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onMessengerErrorPopupEvent(void* popup, int event);
    virtual void onDeletePersonaPopupEvent(void* popup, int event);            // 33 (its own virtual)
    int onNetEvent(int msgId, void* data);
    void handlePersonaError(void* msgPtr);
    int isOnlineState() { return 0; }
    virtual void publishPresence() {}
};

CHECK_OFFSET(cFEStateSelectPersona, mbExistingPersona, 0x6D0);
CHECK_OFFSET(cFEStateSelectPersona, miDeletePersona, 0x6D4);
CHECK_SIZE(cFEStateSelectPersona, 0x6D8);
RETAIL_VTABLE_ALIAS("_vt$21cFEStateSelectPersona", "cFEStateSelectPersona_vtbl")

extern "C" void showQualityMeter(void* screen, int slot, int ping);
void func_001A94D8(void* self);

#endif /* FE_FESTATENETACCOUNT_H */
