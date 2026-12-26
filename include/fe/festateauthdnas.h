#ifndef FE_FESTATEAUTHDNAS_H
#define FE_FESTATEAUTHDNAS_H
#pragma interface

// The DNAS authentication popups of the network configuration (EA's d:/ssx/code/source/fe/festatenetconfig.cpp: the
// preview's assert at line 641 sits in cFEStateAuthDNAS's onCreateScreen, retail cFEStateAuthDNAS::onCreateScreen, and
// cFEStateAuthDNASError's code lies between it and cFEStateNetAccountMem's, whose asserts name the same file). Both
// are cFEStateNet states (fe/festatenet.h, 0x6D0) pushed by cFEStateNetConfig (fe/festatenetconfig.h); this header
// could also be merged into fe/festatenetconfig.h.
//
// cFEStateAuthDNAS: screen "205AuthenticatingDNAS": runs the DNAS authentication object and reports to its parent
// (slot 17: 0xF ok, 0x10 error with the three texts copied into cFEStateNetConfig's mpustrAuthError[], 0x14 cancel).
// EA's name: the preview's __16cFEStateAuthDNAS, onGainTransition__16cFEStateAuthDNASb, onLoseTransition__16...
// Size 0x700: cMemMan_alloc(0x700, "NetConfigAuthPopup") + cFEStateAuthDNAS::cFEStateAuthDNAS(mem, pEngine, pParent) (cFEStateNetConfig::onConnectingPopupEvent, the
// only site). Constructors cFEStateAuthDNAS::cFEStateAuthDNAS (cFEStateNet(pEngine, pParent), vtable cFEStateAuthDNAS_vtbl, mHashName 0x44, mNeedsLobby =
// 0) and the default cFEStateAuthDNAS::cFEStateAuthDNAS (fe/all_in_one_festate); destructor
// cFEStateAuthDNAS__cFEStateAuthDNAS (slot 1: deletes mpAuth, frees
// mpustrText). Retail vtable cFEStateAuthDNAS_vtbl (32 slots; vtables.tsv lists 24: 4 onCreateScreen cFEStateAuthDNAS::onCreateScreen, 7
// cFEStateAuthDNAS::onGainTransition
// (onGainTransition), 8 cFEStateAuthDNAS::onInputBegin, 10 cFEStateAuthDNAS::onLoseTransition, 12 onUpdate cFEStateAuthDNAS::onUpdate, 18
// onWidgetCreate cFEStateAuthDNAS::onWidgetCreate, 19 onWidgetEvent cFEStateAuthDNAS::onWidgetEvent, 20 cFEStateAuthDNAS::onWidgetMenu, 24 handleEvent cFEStateAuthDNAS::handleEvent, 29
// cFEStateAuthDNAS::isOnlineState, 32 cFEStateAuthDNAS::publishPresence).
// Methods: fe/festatenetconfig 0x1B6288-0x1B6A90.
//
// cFEStateAuthDNASError: screen "207DNASerror": shows the three DNAS error texts. EA's name: the allocation tag.
// Size 0x6E8: cMemMan_alloc(0x6E8, "cFEStateAuthDNASError") + cFEStateAuthDNASError::cFEStateAuthDNASError(mem, pEngine, pParent,
// mpustrAuthError[1],
// [2], [0]) (cFEStateNetConfig's cFEStateNetConfig::onDNASAuthPopupEvent, the only site). Constructors cFEStateAuthDNASError::cFEStateAuthDNASError (vtable cFEStateAuthDNASError_vtbl,
// mHashName
// 0x45) and the default cFEStateAuthDNASError::cFEStateAuthDNASError (fe/all_in_one_festate); destructor
// cFEStateAuthDNASError__cFEStateAuthDNASError (slot 1). Retail vtable cFEStateAuthDNASError_vtbl
// (32 slots; vtables.tsv lists 24: 4 onCreateScreen cFEStateAuthDNASError::onCreateScreen, 7 cFEStateAuthDNASError::onGainTransition, 10 cFEStateAuthDNASError::onLoseTransition, 12 onUpdate
// cFEStateNet's cFEStateNet::onUpdate, 18 onWidgetCreate cFEStateAuthDNASError::onWidgetCreate, 19 onWidgetEvent cFEStateAuthDNASError::onWidgetEvent, 20 cFEStateAuthDNASError::onWidgetMenu, 24
// handleEvent cFEStateAuthDNASError::handleEvent, 29 cFEStateAuthDNASError::isOnlineState, 32
// cFEStateAuthDNASError::publishPresence). Methods: fe/festatenetconfig 0x1B6AB8-0x1B6EA8.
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

struct DNASMan;
#include "fe/festatenet.h"

struct cUIThing;

struct cFEStateAuthDNAS : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateAuthDNAS_vtbl (vtables.tsv), stored by cFEStateAuthDNAS::cFEStateAuthDNAS /
    //       cFEStateAuthDNAS::cFEStateAuthDNAS after the cFEStateNet ctor and by the destructor
    //       cFEStateAuthDNAS__cFEStateAuthDNAS
    // cFEStateAuthDNAS's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateAuthDNAS::cFEStateAuthDNAS stores 0x44
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateAuthDNAS
    DNASMan* mpAuth;                // 0x6D0 [R] 0; [U] onCreateScreen cFEStateAuthDNAS::onCreateScreen stores
                                    //       DNASMan_DNASMan(cMemMan_alloc(0xA50, "cFEStateAuthDNASCreate")) (the DNAS
                                    //       authentication object, online/dnasman.h) and starts it in the mode of the
                                    //       profile bits cBEOptionInterface_mOption; onUpdate cFEStateAuthDNAS::onUpdate polls it (its first word:
                                    //       >= 3 ready, 5 done; + 0x1C error; error texts at + 0x450/0x650/0x850),
                                    //       cFEStateAuthDNAS::onInputBegin cancels it (+ 0x14 = 1); the destructor shuts it down
                                    //       (DNASMan::freeBuffers) and deletes it
    cUIText* mpTextAuth;            // 0x6D4 [R] 0; [U] onWidgetCreate cFEStateAuthDNAS::onWidgetCreate: widget "TextAuth"
                                    //       ("kT_ovrcmnloading", then "kT_205Authenticating" in onUpdate)
    cUIText* mpTextCancel;          // 0x6D8 [U] onWidgetCreate: widget "TextCancel" (hidden; onUpdate shows it with
                                    //       the next two once the object is ready)
    cUIThing* mpXButton;            // 0x6DC [U] onWidgetCreate: widget "XButton" (hidden)
    cUIThing* mpSubmitRect;         // 0x6E0 [U] onWidgetCreate: widget "submitrect" (hidden)
    int miState;                    // 0x6E4 [R] 0; [U] onCreateScreen sets 1; onUpdate cFEStateAuthDNAS::onUpdate: 1 -> 2 when the
                                    //       object is ready (starts it), 2 -> 3 when done, 3 reports ok / error to
                                    //       mpParentState, 4 (cancelled by cFEStateAuthDNAS::onInputBegin in state 2) reports 0x14
                                    //       when done
    char unk_6E8[0xC];              // 0x6E8 no access seen
    int unk_6F4;                    // 0x6F4 [R] 2 (both ctors); no other access seen
    int unk_6F8;                    // 0x6F8 [R] 0x1E (both ctors); no other access seen
    unsigned short* mpustrText;     // 0x6FC [R] 0, then operator_new_tag((USTR_length("kT_205Authenticating") + 5) *
                                    //       2, "cFEStateAuthDNAS") (cFEStateAuthDNAS::cFEStateAuthDNAS); freed by the destructor; no other
                                    //       access seen

    // Methods bound to their retail symbols by asm labels.
    cFEStateAuthDNAS(cUIEngine* pEngine, cFEStateNet* pParentState) __asm__("__16cFEStateAuthDNASP9cUIEngineP11cFEStateNet");
    cFEStateAuthDNAS() : cFEStateNet(0, 0)
    {
        mpAuth = 0;
        mpTextAuth = 0;
        miState = 0;
        unk_6F4 = 2;
        unk_6F8 = 0x1E;
        mpustrText = 0;
    }
    virtual ~cFEStateAuthDNAS();   // g++'s own symbol _$_16cFEStateAuthDNAS (the retail label renamed)
    virtual void onCreateScreen();
    virtual bool onInputBegin(cUIInput* obj);
    virtual void onUpdate();
    virtual bool onLoseTransition() { return true; }
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    virtual void onWidgetCreate(cUIThing* pWidget);
    int isOnlineState() { return 0; }
    virtual int handleEvent(int msg, void* pParam);
    virtual bool onGainTransition(bool) { return true; }
    virtual void publishPresence() {}
};

CHECK_OFFSET(cFEStateAuthDNAS, mpAuth, 0x6D0);
CHECK_OFFSET(cFEStateAuthDNAS, mpTextAuth, 0x6D4);
CHECK_OFFSET(cFEStateAuthDNAS, mpTextCancel, 0x6D8);
CHECK_OFFSET(cFEStateAuthDNAS, mpXButton, 0x6DC);
CHECK_OFFSET(cFEStateAuthDNAS, mpSubmitRect, 0x6E0);
CHECK_OFFSET(cFEStateAuthDNAS, miState, 0x6E4);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6E8, 0x6E8);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6F4, 0x6F4);
CHECK_OFFSET(cFEStateAuthDNAS, unk_6F8, 0x6F8);
CHECK_OFFSET(cFEStateAuthDNAS, mpustrText, 0x6FC);
CHECK_SIZE(cFEStateAuthDNAS, 0x700);
RETAIL_VTABLE_ALIAS("_vt$16cFEStateAuthDNAS", "cFEStateAuthDNAS_vtbl")

struct cFEStateAuthDNASError : public cFEStateNet {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] cFEStateAuthDNASError_vtbl (vtables.tsv), stored by cFEStateAuthDNASError::cFEStateAuthDNASError /
    //       cFEStateAuthDNASError::cFEStateAuthDNASError after the cFEStateNet ctor and by the destructor
    //       cFEStateAuthDNASError__cFEStateAuthDNASError
    // cFEStateAuthDNASError's notes on cUIState's fields:
    //   mHashName: [P] cUIState::getHashName (ui/uistate.h); [R] cFEStateAuthDNASError::cFEStateAuthDNASError stores
    //       0x45
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // cFEStateNet (fe/festatenet.h, 0x6D0)
    // --- cFEStateAuthDNASError
    unsigned short* mpustrBody;     // 0x6D0 [R] the ctor's 4th argument (cFEStateNetConfig's mpustrAuthError[1]), 0
                                    //       in the default ctor; [U] cFEStateAuthDNASError::onGainTransition (slot 7) wraps it into mpBody, or
                                    //       hides mpBody when empty (strlen1)
    unsigned short* mpustrFooter;   // 0x6D4 [R] the 5th argument (mpustrAuthError[2]), 0; [U] cFEStateAuthDNASError::onGainTransition plays
                                    //       frame "full" and wraps it into mpFooter, or plays "short" and hides
                                    //       mpFooter when empty
    unsigned short* mpustrTitle;    // 0x6D8 [R] the 6th argument (mpustrAuthError[0]), 0; [U] cFEStateAuthDNASError::onGainTransition wraps it
                                    //       into mpTitle, or hides mpTitle when empty
    cUIText* mpFooter;              // 0x6DC [U] onWidgetCreate cFEStateAuthDNASError::onWidgetCreate: widget "Footer"
    cUIText* mpBody;                // 0x6E0 [U] onWidgetCreate: widget "Body"
    cUIText* mpTitle;               // 0x6E4 [U] onWidgetCreate: widget "Title"

    // Methods bound to their retail symbols by asm labels.
    cFEStateAuthDNASError(cUIEngine* pEngine, cFEStateNet* pParentState, unsigned short* pustrBody,
        unsigned short* pustrFooter, unsigned short* pustrTitle)
        __asm__("__21cFEStateAuthDNASErrorP9cUIEngineP11cFEStateNetPUsN23");
    virtual ~cFEStateAuthDNASError();   // g++'s own symbol _$_21cFEStateAuthDNASError (the retail label renamed)
    cFEStateAuthDNASError() : cFEStateNet(0, 0)
    {
        mpustrBody = 0;
        mpustrFooter = 0;
        mpustrTitle = 0;
    }
    // onWidgetCreate stays a C function (cFEStateAuthDNASError::onWidgetCreate): declared first, it is the vtable's key
    // function, which keeps the vtable out of the units defining the other overrides
    virtual void onWidgetCreate(cUIThing* obj);
    virtual bool onGainTransition(bool on);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual bool onLoseTransition() { return true; }
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int);
    int isOnlineState() { return 0; }
    virtual int handleEvent(int msg, void* pParam);
    virtual void onCreateScreen();
    virtual void publishPresence() {}
};

CHECK_OFFSET(cFEStateAuthDNASError, mpustrBody, 0x6D0);
CHECK_OFFSET(cFEStateAuthDNASError, mpustrFooter, 0x6D4);
CHECK_OFFSET(cFEStateAuthDNASError, mpustrTitle, 0x6D8);
CHECK_OFFSET(cFEStateAuthDNASError, mpFooter, 0x6DC);
CHECK_OFFSET(cFEStateAuthDNASError, mpBody, 0x6E0);
CHECK_OFFSET(cFEStateAuthDNASError, mpTitle, 0x6E4);
CHECK_SIZE(cFEStateAuthDNASError, 0x6E8);
RETAIL_VTABLE_ALIAS("_vt$21cFEStateAuthDNASError", "cFEStateAuthDNASError_vtbl")

#endif /* FE_FESTATEAUTHDNAS_H */
