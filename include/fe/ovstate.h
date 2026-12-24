#ifndef FE_OVSTATE_H
#define FE_OVSTATE_H
#pragma interface

// cOVState: the base of the in-game overlay states (pause menu, map, replay, autosave, big-challenge screens ...;
// cOVState_MAP, cOVState_REPLAY, ... derive from it). It is a cUIState with a few flags, a chat buffer and its
// overlay id. Retail vtable _vt$8cOVState = cOVState_vtbl (slot 4 cOVState_onCreateScreen, slot 5
// cOVState_onDestroyScreen); its constructor cOVState(cUIEngine*, tOVStateEnum) is cOVState_cOVState.
//
// Derives from cUIState (ui/uistate.h); its own members at their retail offsets. Subclasses' own
// fields start at 0x9C (e.g. the mission id at 0x9C in ovstateenterlodge.cpp), so this header covers the base only:
// retype a subclass method (cOVState_MAP_*, cOVState_REPLAY_*, ...) only with that subclass's own header.
// Evidence tags:
//   [R] retail's constructors: cUIState(cUIEngine*) = cUIState_cUIState / cUIState(cUIEngine*, cUIState*) =
//       cUIState_cUIState1 (ui/uiscreen.cpp) and cOVState(cUIEngine*, tOVStateEnum) = cOVState_cOVState;
//   [P] the July 2003 preview's cOVState::allowPauseMenu (lw 0x48), carried to retail 0x4C by tools/layout_xlate.py;
//   [U] how matched retail code uses the field;
//   [O] SSX On Tour's DWARF (class cListNode / cUIState / cOVState: same member order; On Tour's bools are
//       1 byte, retail's are words), used only where the fields on both sides are placed by other evidence.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"

struct tARGB;

extern "C" char* strcpy(char* dst, const char* src);

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;

// An overlay id (cOVState::mOVID, cOVStateManager_triggerOverlay's argument). Names [O] from On Tour's enum
// tOVStateEnum where the class matches; values [R] from retail's cOVStateManager_triggerOverlay, which builds for each
// id the class named here (its vtable cOVState_<NAME>_vtbl; retail has more overlays than On Tour, so the values
// differ).
// Names ours for the ids whose class has no name, after what [U] its methods show: 9 (onCreateScreen cOVState_FREESTYLE_PREEVENT_onCreateScreen
// adds "41freestyle_pre"), 14 (a bare cOVState: its vtable cOVState_EMPTY_vtbl overrides nothing), 20 (the rival / peak
// challenge pre-event: cOVState_CHALLENGE_PREEVENT_onGainTransition; cOVStateManager_gotoOverlay picks it for events kGAMEEVENT_RIVALTIME ..
// kGAMEEVENT_POINTS_PEAK3), 21 (cOVState_MULTI_PREEVENT_onCreateScreen adds "50multifs_pre"; picked on the multiplayer path), 22 (its
// onCreateScreen cOVState_PEAKCHAL_RESULTS_onCreateScreen adds "70peakchal_results"; cOVStateManager_getResultsOverlay picks it for the peak
// challenges) and 40 (cOVState_PRIVATEMESSAGE_onCreateScreen adds "282ReadPrivateMessage").
enum tOVStateEnum {
    kOVSTATE_NULL = 0, kOVSTATE_PAUSE_COMPETE = 1, kOVSTATE_PAUSE_BIGCHAL = 2, kOVSTATE_PAUSE_FREERIDE = 3,
    kOVSTATE_PAUSE_SPOKE = 4, kOVSTATE_PAUSE_QUICKPLAY = 5, kOVSTATE_PAUSE_ONLINE = 6, kOVSTATE_PAUSE_OPTIONS = 7,
    kOVSTATE_HEAT_PREEVENT = 8, kOVSTATE_FREESTYLE_PREEVENT = 9, kOVSTATE_HEAT_STANDINGS = 10,
    kOVSTATE_FINAL_STANDINGS = 11, kOVSTATE_RACE_FINISHOV = 12, kOVSTATE_BASSSP_QUAL_FINISHOV = 13,
    kOVSTATE_EMPTY = 14, kOVSTATE_TOPTIMES = 15, kOVSTATE_REWARDS = 16, kOVSTATE_REPLAY = 17,
    kOVSTATE_SAVEREPLAY = 18, kOVSTATE_SAVEOPTIONS = 19, kOVSTATE_CHALLENGE_PREEVENT = 20,
    kOVSTATE_MULTI_PREEVENT = 21, kOVSTATE_PEAKCHAL_RESULTS = 22, kOVSTATE_RESTART = 23, kOVSTATE_QUIT = 24,
    kOVSTATE_RESTARTCHALLENGE = 25, kOVSTATE_QUITCHALLENGE = 26, kOVSTATE_QUITCOMPETITION = 27,
    kOVSTATE_GIVEUP = 28, kOVSTATE_BIGCHALLENGE_START = 29, kOVSTATE_BIGCHALLENGE_FAIL = 30,
    kOVSTATE_ENTERLODGE = 31, kOVSTATE_MAP = 32, kOVSTATE_TRANSPORT = 33, kOVSTATE_MESSAGECENTER = 34,
    kOVSTATE_TOURNAMENT_STANDINGS = 35, kOVSTATE_PROFILE = 36, kOVSTATE_AUTOSAVE = 37, kOVSTATE_SAVEPROMPT = 38,
    kOVSTATE_PAUSE_ONLINE_ERROR = 39, kOVSTATE_PRIVATEMESSAGE = 40
};

struct cUIThing;
struct cKeyboardPopup;

struct cOVState : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] _vt$8cOVState cOVState_vtbl, stored by cOVState_cOVState after the base ctor
    // The default constructor is retail's uncalled out-of-line copy cOVState_cOVState1 (null engine, no fields set).
    cOVState() __asm__("cOVState_cOVState1");
    // inline: every overlay constructor (and cOVStateManager_triggerOverlay) inlines it; retail's out-of-line copy
    // cOVState_cOVState stays a C function
    cOVState(cUIEngine* engine, tOVStateEnum id) : cUIState(engine)
    {
        mOVID = id;
        mDoneTransition = 0;
        mAllowPauseMenu = false;
        mRemovePDA = 0;
        strcpy(mszChatBuff, " ");
    }
    // cOVState's notes on cUIState's fields:
    //   mpEngine: [R] the ctor's engine argument; [U] cUIStateStack_findState(mpEngine + 0x18)
    //   mCtrlBits: [R] ctor stores 0xF; [U] masks in cUIState_setCtrlBitsByCtrlIndex / cFEState_setControllerFilter
    //   mpScreen: [R] ctor zeroes it; [U] cUIScreen_getObjectByHashName(mpScreen, ...)
    // --- cOVState
    // cOVState's own slots ([R] cOVState_vtbl; types [O] On Tour's class cOVState):
    // inline and empty: every overlay's destructor inlines it; retail's out-of-line copy cOVState__cOVState stays a
    // C function
    virtual ~cOVState() {}
    virtual bool allowPauseMenu() __asm__("cOVState_allowPauseMenu");                              // 25
    int mDoneTransition;        // 0x048 [O] (On Tour: bool at 0x48); [R] cOVState_cOVState zeroes it
    bool mAllowPauseMenu;       // 0x04C [P] allowPauseMenu (preview 0x48); [R] cOVState_cOVState zeroes it;
                                //       [U] cOVState_allowPauseMenu returns it
    int mRestoreCutSceneMode;   // 0x050 [O]; [U] cOVState_onCreateScreen sets it when Game->CutSceneTransitionMan's
                                //       mode is 1 or 3 (after cCutSceneTransitionMan_ForceToRegularMode), onDestroyScreen undoes it (cCutSceneTransitionMan_ForceToCutSceneMode)
    int mRemovePDA;             // 0x054 [O]; [R] zeroed by cOVState_cOVState; [U] cOVState_onDestroyScreen calls
                                //       cOVStateManager_removePDATemplate when it is set
    char mszChatBuff[0x40];     // 0x058 [O] (On Tour: char[63]); [R] cOVState_cOVState copies " " into it (sh);
                                //       [U] cOVState_onUpdate_HandleIncomingChat fills it with the incoming chat name and prints it
    int mOVID;                  // 0x098 [O] tOVStateEnum; [R] cOVState_cOVState stores its id argument

    // Methods bound to their retail symbols by asm labels.
    int onUpdate_HandleIncomingChat() __asm__("cOVState_onUpdate_HandleIncomingChat");
    void triggerTextFade(char* objName, char* animName) __asm__("cOVState_triggerTextFade");
    virtual void onCreateScreen() __asm__("cOVState_onCreateScreen");
    virtual void onDestroyScreen() __asm__("cOVState_onDestroyScreen");
    virtual void onUpdate() __asm__("cOVState_onUpdate");
    void MAP_onWidgetCreate() __asm__("cOVState_MAP_onWidgetCreate__FPv");
    void SAVEOPTIONS_onDestroyScreen() __asm__("cOVState_SAVEOPTIONS_onDestroyScreen__FPv");
    void ViewPopup_onUpdate() __asm__("cOVState_ViewPopup_onUpdate__FPv");
    virtual void onRender2D() __asm__("cOVState_onRender2D__FPv");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cOVState_onWidgetEvent");

    static char* overlayOptionTextIDs[] __asm__("cOVState_overlayOptionTextIDs");
    static int platinumMedalFlag __asm__("cOVState_platinumMedalFlag");
};

CHECK_OFFSET(cOVState, mDoneTransition, 0x48);
CHECK_OFFSET(cOVState, mAllowPauseMenu, 0x4C);
CHECK_OFFSET(cOVState, mRestoreCutSceneMode, 0x50);
CHECK_OFFSET(cOVState, mRemovePDA, 0x54);
CHECK_OFFSET(cOVState, mszChatBuff, 0x58);
CHECK_OFFSET(cOVState, mOVID, 0x98);
CHECK_SIZE(cOVState, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$8cOVState", "cOVState_vtbl")

// ---------------------------------------------------------------------------------------------------------------------
// Six overlays that have no header of their own yet (names from their retail vtables; ids from tOVStateEnum above;
// their other methods are still declared on cOVState as <NAME>_method). All but cOVState_PRIVATEMESSAGE (0xE4) have
// no members: [R] cMemMan_alloc(0x9C, "cOVStateOverlay") in cOVStateManager_triggerOverlay, which
// builds each inline. Constructors and destructors in fe/all_in_one_fe.cpp. The vtables of FREESTYLE_PREEVENT and
// MULTI_PREEVENT reuse cOVTemplate_Simple_onWidgetEvent / onWidgetMenu, so EA derives them from cOVTemplate_Simple
// (fe/ovtemplatedialog.h) like cOVState_HEAT_PREEVENT (fe/ovstateheat.h); here, as there, they derive from cOVState.

// cOVState_EMPTY: overlay id 14, a bare cOVState: its vtable overrides nothing but the destructor.
struct cOVState_EMPTY : public cOVState {
    // the vptr: [R] cOVState_EMPTY_vtbl; cOVStateManager_triggerOverlay builds it inline (no out-of-line constructor)
    cOVState_EMPTY(cUIEngine* engine, tOVStateEnum overlayId) : cOVState(engine, overlayId) {}
    virtual ~cOVState_EMPTY();   // g++'s own symbol _$_14cOVState_EMPTY (the retail label renamed)
};

CHECK_SIZE(cOVState_EMPTY, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$14cOVState_EMPTY", "cOVState_EMPTY_vtbl")

// cOVState_FREESTYLE_PREEVENT: overlay id 9, the freestyle pre-event screen (onCreateScreen adds "41freestyle_pre").
struct cOVState_FREESTYLE_PREEVENT : public cOVState {
    // the vptr: [R] cOVState_FREESTYLE_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_FREESTYLE_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId)
        __asm__("cOVState_FREESTYLE_PREEVENT_cOVState_FREESTYLE_PREEVENT");
    // g++'s own symbol _$_27cOVState_FREESTYLE_PREEVENT (the retail label renamed)
    virtual ~cOVState_FREESTYLE_PREEVENT();
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cOVTemplate_Simple_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cOVTemplate_Simple_onWidgetMenu");
    virtual void onCreateScreen() __asm__("cOVState_FREESTYLE_PREEVENT_onCreateScreen");
    virtual void onGainFocus(cUIState* pPrevState) __asm__("cOVState_FREESTYLE_PREEVENT_onGainFocus");
};

CHECK_SIZE(cOVState_FREESTYLE_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$27cOVState_FREESTYLE_PREEVENT", "cOVState_FREESTYLE_PREEVENT_vtbl")

// cOVState_CHALLENGE_PREEVENT: overlay id 20, the rival / peak challenge pre-event screen ("68rival_pre").
struct cOVState_CHALLENGE_PREEVENT : public cOVState {
    // the vptr: [R] cOVState_CHALLENGE_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_CHALLENGE_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId)
        __asm__("cOVState_CHALLENGE_PREEVENT_cOVState_CHALLENGE_PREEVENT");
    // g++'s own symbol _$_27cOVState_CHALLENGE_PREEVENT (the retail label renamed)
    virtual ~cOVState_CHALLENGE_PREEVENT();
    virtual bool onGainTransition(bool firstTime) __asm__("cOVState_CHALLENGE_PREEVENT_onGainTransition");
    virtual void onWidgetEvent(cUIThing* widget, unsigned int event)
        __asm__("cOVState_CHALLENGE_PREEVENT_onWidgetEvent");
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onCreateScreen() __asm__("cOVState_CHALLENGE_PREEVENT_onCreateScreen");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cOVState_CHALLENGE_PREEVENT_onWidgetMenu");
};

CHECK_SIZE(cOVState_CHALLENGE_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$27cOVState_CHALLENGE_PREEVENT", "cOVState_CHALLENGE_PREEVENT_vtbl")

// cOVState_MULTI_PREEVENT: overlay id 21, the multiplayer pre-event screen (onCreateScreen adds "50multifs_pre").
struct cOVState_MULTI_PREEVENT : public cOVState {
    // the vptr: [R] cOVState_MULTI_PREEVENT_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_MULTI_PREEVENT(cUIEngine* engine, tOVStateEnum overlayId)
        __asm__("cOVState_MULTI_PREEVENT_cOVState_MULTI_PREEVENT");
    virtual ~cOVState_MULTI_PREEVENT();   // g++'s own symbol _$_23cOVState_MULTI_PREEVENT (the retail label renamed)
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cOVTemplate_Simple_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cOVTemplate_Simple_onWidgetMenu");
    virtual void onCreateScreen() __asm__("cOVState_MULTI_PREEVENT_onCreateScreen");
    virtual void onGainFocus(cUIState* pPrevState) __asm__("cOVState_MULTI_PREEVENT_onGainFocus");
    virtual bool onGainTransition(bool bFirstTime) __asm__("cOVState_MULTI_PREEVENT_onGainTransition");
    virtual void onLoseFocus(cUIState* pNextState) __asm__("cOVState_MULTI_PREEVENT_onLoseFocus");
    virtual void onUpdate() __asm__("cOVState_MULTI_PREEVENT_onUpdate");
};

CHECK_SIZE(cOVState_MULTI_PREEVENT, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$23cOVState_MULTI_PREEVENT", "cOVState_MULTI_PREEVENT_vtbl")

// cOVState_PEAKCHAL_RESULTS: overlay id 22, the peak-challenge results screen ("70peakchal_results").
struct cOVState_PEAKCHAL_RESULTS : public cOVState {
    // the vptr: [R] cOVState_PEAKCHAL_RESULTS_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_PEAKCHAL_RESULTS(cUIEngine* engine, tOVStateEnum overlayId)
        __asm__("cOVState_PEAKCHAL_RESULTS_cOVState_PEAKCHAL_RESULTS");
    // g++'s own symbol _$_25cOVState_PEAKCHAL_RESULTS (the retail label renamed)
    virtual ~cOVState_PEAKCHAL_RESULTS();
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual void onCreateScreen() __asm__("cOVState_PEAKCHAL_RESULTS_onCreateScreen");
    virtual void onGainFocus(cUIState* pPrevState) __asm__("cOVState_PEAKCHAL_RESULTS_onGainFocus");
    virtual bool onInputBegin(cUIInput* pInput) __asm__("cOVState_PEAKCHAL_RESULTS_onInputBegin__FPv");
    virtual void onUpdate() __asm__("cOVState_PEAKCHAL_RESULTS_onUpdate__FPv");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event)
        __asm__("cOVState_PEAKCHAL_RESULTS_onWidgetEvent");
    virtual int onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int index)
        __asm__("cOVState_PEAKCHAL_RESULTS_onWidgetMenu");
};

CHECK_SIZE(cOVState_PEAKCHAL_RESULTS, 0x9C);
RETAIL_VTABLE_ALIAS("_vt$25cOVState_PEAKCHAL_RESULTS", "cOVState_PEAKCHAL_RESULTS_vtbl")

// cOVState_PRIVATEMESSAGE: overlay id 40, the private-message screen ("282ReadPrivateMessage").
// [R] cOVStateManager_triggerOverlay allocates 0xE4 bytes for it. On Tour has no such overlay, so its own members are
// named from retail use.
struct cOVState_PRIVATEMESSAGE : public cOVState {
    // the vptr: [R] cOVState_PRIVATEMESSAGE_vtbl, stored after cOVState_vtbl by the constructors
    cOVState_PRIVATEMESSAGE() __asm__("cOVState_PRIVATEMESSAGE_cOVState_PRIVATEMESSAGE1");
    cOVState_PRIVATEMESSAGE(cUIEngine* engine, tOVStateEnum overlayId)
        __asm__("cOVState_PRIVATEMESSAGE_cOVState_PRIVATEMESSAGE");
    virtual ~cOVState_PRIVATEMESSAGE();   // g++'s own symbol _$_23cOVState_PRIVATEMESSAGE (the retail label renamed)
    // cUIState overrides ([R] cOVState_PRIVATEMESSAGE_vtbl's entries; cUIState's [O] signatures)
    virtual void onCreateScreen() __asm__("cOVState_PRIVATEMESSAGE_onCreateScreen");
    virtual bool onGainTransition(bool bFirstTime) __asm__("cOVState_PRIVATEMESSAGE_onGainTransition");
    virtual void onUpdate() __asm__("cOVState_PRIVATEMESSAGE_onUpdate");
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event) __asm__("cOVState_PRIVATEMESSAGE_onPopupEvent");
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int Event) __asm__("cOVState_PRIVATEMESSAGE_onWidgetEvent");

    // Methods bound to their retail symbols by asm labels.
    void addChatLine(char* text, int ownMessage) __asm__("cOVState_PRIVATEMESSAGE_addChatLine");
    void openKeyboard(int textObj, char* staticText, char* inputText, int password, int miscData, int maxChars)
        __asm__("cOVState_PRIVATEMESSAGE_openKeyboard");
    void createKeyboard(int textObj, int password, int miscData, int maxChars)
        __asm__("cOVState_PRIVATEMESSAGE_createKeyboard");

    // The incoming chat text (name ours): [U] onGainTransition / onUpdate / onWidgetEvent pass it to
    // cGameComm::getQueuedChat ([O] chatbuffer) with a maxsize of 65 and show it with addChatLine. 0x40 bytes reach the
    // next member, so the 65th byte of a full message lands on it.
    char mszMessage[0x40];          // 0x09C
    int unk_0DC;                    // 0x0DC [U] createKeyboard stores its textObj (the callers pass 0)
    cKeyboardPopup* mpKeyboard;     // 0x0E0 [O] EA's name for this role (cFEStateOptions, cFEMemCard, cScreenPopup);
                                    //       [U] createKeyboard stores the pushed popup, onPopupEvent clears it when
                                    //       that popup is destroyed, onWidgetEvent reads its mszEditString

    static tARGB chatSelectedColour __asm__("cOVState_PRIVATEMESSAGE_chatSelectedColour");
};

CHECK_OFFSET(cOVState_PRIVATEMESSAGE, mszMessage, 0x09C);
CHECK_OFFSET(cOVState_PRIVATEMESSAGE, unk_0DC, 0x0DC);
CHECK_OFFSET(cOVState_PRIVATEMESSAGE, mpKeyboard, 0x0E0);
CHECK_SIZE(cOVState_PRIVATEMESSAGE, 0xE4);

RETAIL_VTABLE_ALIAS("_vt$23cOVState_PRIVATEMESSAGE", "cOVState_PRIVATEMESSAGE_vtbl")

extern char cOVState_CHALLENGE_PREEVENT_vtbl[];
extern char cOVState_EMPTY_vtbl[];
extern char cOVState_FREESTYLE_PREEVENT_vtbl[];
extern char cOVState_MULTI_PREEVENT_vtbl[];
extern char cOVState_PEAKCHAL_RESULTS_vtbl[];
extern char cOVState_PRIVATEMESSAGE_vtbl[];
extern char cOVState_vtbl[];

#endif /* FE_OVSTATE_H */
