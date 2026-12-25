#ifndef FE_FESTATECREATEDUPLICATE_H
#define FE_FESTATECREATEDUPLICATE_H
#pragma interface

// cFEStateCreateDuplicate: screen "212create_duplicate": the server refused a new account name (mbAccount) or persona
// name; it lists the server's suggested names (tLobbyAccount mNameOptions) and lets the player pick one or type
// another, then resubmits. A cFEStateNet state (fe/festatenet.h, 0x6D0). EA's name: the preview's
// __23cFEStateCreateDuplicate / _$_23cFEStateCreateDuplicate. EA's source file is probably
// d:/ssx/code/source/fe/festatenetcreate.cpp (its code follows cFEStateCreateStep2's, see fe/festatenetcreate.h, in
// both builds; no assert of its own), so this header could also be merged into fe/festatenetcreate.h.
//
// Size 0x6E0: cMemMan_alloc(0x6E0, "cFEStateCreateDuplicate") + cFEStateCreateDuplicate::cFEStateCreateDuplicate(mem, pEngine, bAccount) at both sites
// (cFEStateSelectPersona::handlePersonaError with 0, cFEStateCreateStep2::handleAccountError). Constructors cFEStateCreateDuplicate::cFEStateCreateDuplicate (cFEStateNet(pEngine, 0), vtable cFEStateCreateDuplicate_vtbl,
// mHashName 0x4F, mNeedsLobby = 0) and the default cFEStateCreateDuplicate::cFEStateCreateDuplicate
// (fe/all_in_one_festate); destructor cFEStateCreateDuplicate__cFEStateCreateDuplicate
// (fe/all_in_one_festate;
// slot 1; the preview's _$_23cFEStateCreateDuplicate). Retail vtable cFEStateCreateDuplicate_vtbl (32 slots: 4 onCreateScreen
// cFEStateCreateDuplicate::onCreateScreen, 12 onUpdate cFEStateCreateDuplicate::onUpdate, 17 onPopupEvent cFEStateCreateDuplicate::onPopupEvent, 18 onWidgetCreate cFEStateCreateDuplicate::onWidgetCreate,
// 19 onWidgetEvent cFEStateCreateDuplicate::onWidgetEvent, 25 cFEStateCreateDuplicate::fillHelpPopup (help), 29 cFEStateCreateDuplicate::isOnlineState, 31 cFEStateCreateDuplicate::onNetEvent (net events)).
// Methods: fe/festatenetcreate 0x1BBD08-0x1BC990.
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

struct tLobbyAccount;

struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateCreateDuplicate : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateCreateDuplicate_vtbl (vtables.tsv; 32 slots), stored by
    //       cFEStateCreateDuplicate::cFEStateCreateDuplicate / cFEStateCreateDuplicate::cFEStateCreateDuplicate after
    //       the cFEStateNet ctor and by the destructor cFEStateCreateDuplicate__cFEStateCreateDuplicate
    // cFEStateCreateDuplicate's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateCreateDuplicate::cFEStateCreateDuplicate
    //       stores 0x4F
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateCreateDuplicate
    int mbAccount;                  // 0x6D0 [R] the ctor's 3rd argument (0 from cFEStateSelectPersona cFEStateSelectPersona::handlePersonaError:
                                    //       a persona name; cFEStateCreateStep2::handleAccountError: the account name); [U] onWidgetCreate
                                    //       cFEStateCreateDuplicate::onWidgetCreate / onWidgetEvent cFEStateCreateDuplicate::onWidgetEvent / help cFEStateCreateDuplicate::fillHelpPopup pick the
                                    //       account or persona texts and actions by it
    int mbAskSave;                  // 0x6D4 [U] cFEStateCreateDuplicate::onAccountMemPopupEvent (popup 0x82C, the cFEStateNetAccountMem result): 1 on
                                    //       0x11, 0 on 0xF/0x10/0x14; on 0x16 it opens "kT_POPUP204SaveAccount"
                                    //       (0x81F) when set, else verifies the account (LobbyMan::authenticate); then clears
                                    //       it
    tLobbyAccount* mpAccount;       // 0x6D8 [U] onCreateScreen cFEStateCreateDuplicate::onCreateScreen stores (char*)LobbyMan_mLobbyMan + 0x260
                                    //       (the new-account form, online/lobbyman.h); cFEStateCreateDuplicate::showNameSuggestions shows its
                                    //       mNameOptions[0..mNumNameOptions) in "SelectName0".."3"; onWidgetEvent
                                    //       assigns the chosen option or the typed name to its mName; cFEStateCreateDuplicate::onSaveAccountPopupEvent /
                                    //       cFEStateCreateDuplicate::onAccountMemPopupEvent pass mName / mPassword on
    int unk_6DC;                    // 0x6DC no access seen (inside the 0x6E0 allocation)

    // Methods bound to their retail symbols by asm labels.
    cFEStateCreateDuplicate(cUIEngine* pEngine, int bAccount)
        __asm__("__23cFEStateCreateDuplicateP9cUIEnginei");
    cFEStateCreateDuplicate();
    virtual ~cFEStateCreateDuplicate();   // g++'s own symbol _$_23cFEStateCreateDuplicate (the retail label renamed)
    virtual void onCreateScreen();
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual void onWidgetCreate(cUIThing* pWidget);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void resubmitAccount();
    void createPersona(const char* name);
    void showNameSuggestions();
    int onNetEvent(int id, void* data);
    void onVerifyPopupEvent(cUIState* popup, int event);
    void onSaveAccountPopupEvent(cUIState* popup, int kind);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    int isOnlineState();
};

CHECK_OFFSET(cFEStateCreateDuplicate, mbAccount, 0x6D0);
CHECK_OFFSET(cFEStateCreateDuplicate, mbAskSave, 0x6D4);
CHECK_OFFSET(cFEStateCreateDuplicate, mpAccount, 0x6D8);
CHECK_OFFSET(cFEStateCreateDuplicate, unk_6DC, 0x6DC);
CHECK_SIZE(cFEStateCreateDuplicate, 0x6E0);
RETAIL_VTABLE_ALIAS("_vt$23cFEStateCreateDuplicate", "cFEStateCreateDuplicate_vtbl")

#endif /* FE_FESTATECREATEDUPLICATE_H */
