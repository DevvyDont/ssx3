#ifndef FE_FESTATENET_H
#define FE_FESTATENET_H
#pragma interface

// cFEStateNet: the base of every online front-end state (the 29 classes in fe/festatenet.cpp: cFEStateNetMessenger,
// cFEStateLogin, cFEStateLobbyMenu, cFEStateNetConfig, cFEStateCreateStep1/2, cFEStateStats, cFEBlankPopup, ...,
// plus cFEStateBraggingRights in festateruleselect.cpp). A cUIState that adds the net popups (mpPopup, mpKeyboard),
// three unicode text buffers, an ascii mask buffer and a queue of pending net messages.
//
// Size 0x6D0: cFEStateOnlineMainMenu, cFEStateNetNews and cFEStateNetSSXWorld are allocated with
// cMemMan_alloc(0x6D0, "<class name>") and their constructors (cFEStateOnlineMainMenu::cFEStateOnlineMainMenu, cFEStateNetNews::cFEStateNetNews, cFEStateNetSSXWorld::cFEStateNetSSXWorld) only
// call this class's constructor and store mHashName and the vtable; every other subclass's own fields start at 0x6D0.
// Constructors: cFEStateNet(cUIEngine*, cUIState*) = cFEStateNet::cFEStateNet (unit fe/festatenet), default copy
// cFEStateNet::cFEStateNet
// (fe/all_in_one_festate); destructor cFEStateNet__cFEStateNet. Retail vtable _vt$11cFEStateNet = cFEStateNet_vtbl (32
// slots; slots 24-31
// are its own virtuals: func_001DE868, cFEStateNet::validatePushState, cFEStateNet::pollPendingMessages, cFEStateNet::blinkPendingHints, func_001DE870, cFEStateNet::isProcessingEvents,
// cFEStateNet::onNetEvent, cFEStateNet::publishPresence). Methods: fe/festatenet 0x1A8500-0x1ABED8, plus the
// out-of-line inlines
// cFEStateNet_onInputBegin/func_001DE868/func_001DE870/cFEStateNet::setLeavingOnline/cFEStateNet::setUserPopupOpen/cFEStateNet::isProcessingEvents in main/all_in_one_main.
// EA source: probably d:/ssx/code/source/fe/festatenet.cpp (the preview's assert strings name its subclasses' files,
// festatenetmessenger.cpp, festatenetlobby.cpp ..., not this one).
//
// Derives from cUIState (ui/uistate.h); its own members at their retail offsets. Subclasses: retype a subclass method
// with this header only when it touches nothing past 0x6D0; otherwise use the subclass's own header (e.g.
// fe/festatenetmessenger.h).
// Evidence tags:
//   [R] retail's constructors cFEStateNet::cFEStateNet / cFEStateNet::cFEStateNet and destructor cFEStateNet__cFEStateNet (and the cUIState
//       constructor cUIState_cUIState1 for the base);
//   [P] the July 2003 preview: _vt$11cFEStateNet, its inline isProcessingEvents (lw 0x38 = preview mpScreen),
//       getFEPath/fePathIsOnline (a global, cFEStateNet_fePath in retail, not a member) and its default constructor
//       __11cFEStateNet (a 0xAC-byte class; its list at 0xA4/0xA8 is retail 0x6C8/0x6CC, +0x624: the preview had no
//       text buffers). Preview offsets are not used directly;
//   [U] how retail code uses the field (the methods named above and the subclasses' methods);
//   [O] SSX On Tour's DWARF for the cListNode/cUIState base only (On Tour has no cFEStateNet).
// Names: base fields are EA's (ui/uistate.h); cFEStateNet's own fields carry no EA names (no DWARF, no preview
// accessors), so only fields whose use is unambiguous are named, the rest are unk_.

#include "layout.h"
#include "bool32.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "bx/bxstring.h"
#include "online/eventlist.h"      // sEventList

struct cListNode;
struct cUIEngine;
struct cUIState;
struct cUIScreen;
struct cUIText;
struct cScreenPopup;
struct cKeyboardPopup;

struct cUIListBox;
namespace online {
struct Event;                       // online/onlineevent.h
struct ErrorEvent;
struct NetErrorEvent;
}
typedef online::Event online_Event;
typedef online::ErrorEvent online_ErrorEvent;
typedef online::NetErrorEvent online_NetErrorEvent;

struct cFEStateNetHelpPopup;

struct cFEStateNet : public cUIState {
    // cUIState (ui/uistate.h, 0x48): the vptr at 0x008:
    //   [R] _vt$11cFEStateNet cFEStateNet_vtbl, stored by cFEStateNet::cFEStateNet/cFEStateNet::cFEStateNet; subclasses
    //       store theirs after calling it
    // cFEStateNet's notes on cUIState's fields:
    //   mpEngine: [R] the ctor's engine argument; [U] passed to every child state's ctor (cMemMan_alloc(..) +
    //       ctor(mem, mpEngine)); mpEngine + 0x18 = the state stack
    //   mpParentState: [U] cFEStateNet::onNestedChallengePopupEvent calls its slot 17 (onPopupEvent)
    //   mpScreen: [U] cUIEngine_addScreenByHashName result (onCreateScreen overrides),
    //       cUIScreen::getObjectByHashName(mpScreen, ...) everywhere
    //   mUserNum: [R] cUIState ctor -1, then cFEStateNet::cFEStateNet stores 0 (sb)
    // --- cFEStateNet
    int mHasFocus;                  // 0x048 [R] 0; [U] the onGainFocus override cFEStateNet::onGainFocus sets 1;
                                    //       cFEStateNet::isProcessingEvents (own virtual, slot 29) returns mpScreen !=
                                    //       0 && mHasFocus != 0 (the preview's isProcessingEvents tested only the
                                    //       screen)
    unsigned int mLastPollFrame;    // 0x04C [R] 0; [U] cFEStateNet::pollPendingMessages (slot 26) polls the session for new messages /
                                    //       challenges at most once per 60 frames and stores the frame here
    unsigned int mMessageHintFrame; // 0x050 [R] 0; [U] cFEStateNet::pollPendingMessages stores the frame when the session's count
                                    //       (BuddyMan::getNumMessages) becomes > 0 and 0 when it drops; cFEStateNet::blinkPendingHints (slot 27)
                                    //       blinks widgets "IconMessageHint"/"TextMessageCount" while
                                    //       (frame - it) % 60 > 30 (frame counter cAppMan_TheAppMan + 0x18)
    unsigned int mChallengeHintFrame; // 0x054 [R] 0; [U] cFEStateNet::pollPendingMessages, the same for the session's other list (the
                                    //       vector at session + 0xBC); cFEStateNet::blinkPendingHints blinks "IconChallengeHint" with it
    bool32 mBlockInput;             // 0x058 (name ours) [R] 0; [U] onDisconnectedPopupEvent and
                                    //       onNetInterruptedPopupEvent set 1 before pushing
                                    //       cFEStateLogin; cFEStateNet_onInputBegin (slot 7, the onInputBegin
                                    //       override) returns it (input swallowed while set)
    char mszMaskedText[0x40];       // 0x05C [U] cFEStateNet::setMaskedText writes one '*' per character of its string (at most 0x3F;
                                    //       " " when empty) and a NUL; cUIText::setAsciiString(.., mszMaskedText) in
                                    //       cFEUseExistingAccount::handleKeyboardText, cFEStateCreateStep1::showPassword, cFEStateCreateStep1::showConfirmPassword, cFEStateCreateStep1::handleKeyboardText (password boxes)
    unsigned short mustrMessage[0x200]; // 0x09C [U] sprintf1 (EA's unicode sprintf) target that becomes the popup's
                                    //       message (cFEStateNetMessenger::showFindUserError); extent: up to the next used offset
    unsigned short mustrStatusLine1[0x80]; // 0x49C [U] cFEStateNet::fillUserPopup: sprintf1 of a status line, then
                                    //       setPopupConfirmation (cPopupInfo::setPopupConfirmation1, unicode) with it
    unsigned short mustrStatusLine2[0x80]; // 0x59C [U] cFEStateNet::fillUserPopup: the second status line, used the same way
    cKeyboardPopup* mpKeyboard;     // 0x69C [R] 0; [U] cFEStateNet::createKeyboard stores cMemMan_alloc(0x444, "cKeyboardPopup") +
                                    //       cKeyboardPopup::cKeyboardPopup and pushes it; cFEStateNet::openKeyboardWithAsciiLabel/90F0/9150 set its texts;
                                    //       cFEStateNet::onPopupEvent compares the closing popup with it
    cScreenPopup* mpPopup;          // 0x6A0 [R] 0; [U] createPopup cFEStateNet::createPopup: cMemMan_alloc(0x360, "createPopup") +
                                    //       cScreenPopup::cScreenPopup, reused (cPopupInfo::clear) when set; cFEStateNet::showPopup
                                    //       shows it; cFEStateNet::handleDefaultPopupEvent clears it when that popup closes (event 22)
    cUIText* mpKeyboardText;        // 0x6A4 [R] 0; [U] cFEStateNet::createKeyboard stores its a1 (the text box the
                                    //       keyboard edits); cUIText::setAsciiString(mpKeyboardText, mszMaskedText)
    int mNeedsLobby;                // 0x6A8 [R] 1; 0 in the ctors of cFEUseExistingAccount, cFEStateNetConfig,
                                    //       cFEStateAuthDNAS, cFEStateCreateStep1/2, cFEStateCreateDuplicate,
                                    //       cFEStateLogin; [U] while set and the lobby is disconnected, cFEStateNet::validatePushState
                                    //       (slot 25) refuses to push any state but 0x31/0x33/0x4D/0x4E (net config,
                                    //       login, account creation steps 1/2: mHashName) and opens the disconnect
                                    //       popup (cFEStateNet::showDisconnectPopup)
    int mDisconnectPopupOpen;       // 0x6AC [R] 0; [U] cFEStateNet::showDisconnectPopup sets it when it opens the
                                    //       "kT_POPUPCMNNetInterrupted" / "kT_POPUPCMNDisconnected" popup (only when
                                    //       clear); cFEStateNet::onDisconnectedPopupEvent/cFEStateNet::onNetInterruptedPopupEvent clear it, cFEStateNetMessenger::onNetEvent tests it
    int mLeavingOnline;             // 0x6B0 (name ours) [R] 0; [U] set to 1 by cFEStateNet::setLeavingOnline (inline setter) and by
                                    //       cFEStateLogin::onNetConfigPopupEvent / cFEStateOnlineMainMenu::onLogOffPopupEvent as they leave for the network config or
                                    //       main menu and log off; no read seen
    int mEventPending;              // 0x6B4 [R] 0; [U] handleEvent cFEStateNet::handleEvent: 1 while a net event
                                    //       (0xC8..0x116) waits for slot 30 to accept it, 0 once delivered
    void* mpPopupTextBuf;           // 0x6B8 [R] 0; [U] a heap text buffer: cFEStateNet::buildErrorPopup frees and reallocates it and
                                    //       points the popup's message at it; the destructor frees it
    int mPopupResult;               // 0x6BC (name ours) [R] 2; [U] cFEStateNet::onNestedChallengePopupEvent (popup events): 2 on event 21, 0 on
                                    //       event 15; on event 22 it tells the parent state (slot 17, event 0xF) when 0
    cBXString mszTargetUser;        // 0x6C0 [R] cBXString built from str_sp (cBXString_cBXString2), destroyed by the
                                    //       dtor; [U] cFEStateNet::setTargetUser assigns it (cBXString_operatorE1), cFEStateNet::getTargetUser
                                    //       returns the text: the user name passed to the session calls
                                    //       (BuddyMan::sendMessage); the messenger sets it to the selected buddy
                                    //       (cFEStateNetMessenger::onFoundUserPopupEvent)
    int mUserPopupOpen;             // 0x6C4 (name ours) [R] 0; [U] cFEStateNet::setUserPopupOpen (inline setter) and cFEStateNet::openUserPopup
                                    //       (opens the user-actions popup) set it, the popup's actions clear it;
                                    //       cFEStateNet::openPlayerMessages / cFEStateNet::refreshUserPopup rebuild that popup only when it and mpPopup
                                    //       are set
    sEventList mMsgList;            // 0x6C8 [R] the pending-message queue, std::list<online::Event*>
                                    //       (online/eventlist.h): the constructors allocate its head node
                                    //       (cMemMan_alloc(0xC, "StlBlock")) linked to itself; queueEvent appends a
                                    //       clone of each message, handleEvent drains it, the destructor deletes the
                                    //       messages and clears it (sEventList::clear); [P] the preview's list
                                    //       at 0xA4

    // The front-end path, the global cFEStateNet_fePath (names ours): [P] the preview reads it through getFEPath and
    // fePathIsOnline (path == 1); [U] its setter cFEStateNet::setFEPath is only passed 0 or 1 (fereal enters the online menus
    // with 1; leaving them and ovstates pass 0, which also logs out of the buddy server).
    enum { kFEPathOffline = 0, kFEPathOnline = 1 };

    // Methods bound to their retail symbols by asm labels.
    cFEStateNet();
    cFEStateNet(cUIEngine* engine, cUIState* owner);
    virtual ~cFEStateNet();   // g++'s own symbol _$_11cFEStateNet (the retail label renamed; still a C function)
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onGainTransition(bool);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual int handleEvent(int msg, void* pParam);   // 24
    // Its own virtuals, slots 25-32 of cFEStateNet_vtbl (the subclasses' vtables name 25 and 29):
    virtual void fillHelpPopup(cFEStateNetHelpPopup* popup) __asm__("func_001DE868");     // 25 (empty)
    virtual void* validatePushState(cUIState* msg);  // 26
    virtual void pollPendingMessages();        // 27
    virtual void blinkPendingHints();            // 28
    virtual int isOnlineState() __asm__("func_001DE870");                                 // 29 (returns 1)
    virtual int isProcessingEvents() const  // 30
    {
        int var_3;

        var_3 = 0;
        if (mpScreen != 0) {
            var_3 = mHasFocus != 0;
        }
        return var_3;
    }
    virtual int onNetEvent(int msg, void* data);        // 31
    virtual void publishPresence();                // 32
    bool pushState(cUIState* pState);
    void queueEvent(online_Event* obj);
    void showBuddyPresence(const char* name, int mode);
    void showNetInterruptedAndLogOut();
    void openKeyboardWithAsciiLabel(void* textObj, const char* staticLabel, char* inputText, int password, int popupId,
                                    int maxChars);
    void openKeyboardWithUnicodeLabel(void* textObj, int staticText, char* inputText, int password, int popupId,
                                      int maxChars);
    void openKeyboardWithLabelID(void* textObj, int staticText, char* inputText, int password, int popupId,
                                 int maxChars);
    void createKeyboard(void* textObj, int password, int popupId, int maxChars);
    void onMessengerPopupEvent(cUIState* popup, int event);
    void onNestedChallengePopupEvent(cUIState* popup, unsigned int kind);
    void handleDefaultPopupEvent(cUIState* popup, int event);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    void onKeyboardPopupEvent(cUIState* popup, int event);
    void onChallengeLostPopupEvent(cUIState* popup, int event);
    void onWaitPlayerPopupEvent(cUIState* popup, int event);
    void onDisconnectedPopupEvent(cUIState* popup, int event);
    void onNetInterruptedPopupEvent(cUIState* popup, int event);
    void setTargetUser(const char* str);
    char* getTargetUser();
    void setMaskedText(const char* str);
    void showDisconnectPopup();
    void fillYesNoListBox(cUIListBox* box, int value);
    void fillOnOffListBox(cUIListBox* box, int value);
    void openMessenger();
    void showPopup(cScreenPopup* popup);
    void* createPopup();
    void buildErrorPopup(void** popup, void* owner, online_ErrorEvent* data);
    unsigned short* getNetErrorText(online_NetErrorEvent* msg);
    void showWaitPlayerPopup();
    void showChallengeErrorPopup(int err);
    void showChallengeLostPopup(int err);
    void openUserPopup(const char* playerName, int fiveOptions);
    void refreshUserPopup(const char* playerName, int fiveOptions);
    void fillUserPopup(cScreenPopup* popup, const char* namePtr, int fiveOptions, int selectedOption);
    void openPlayerMessages(const char* playerName, void* popup, int event);
    void toggleBlockPlayer(const char* playerName, int* outError)
        __asm__("toggleBlockPlayer__11cFEStateNetPCcP17eBuddyRosterError");
    void challengePlayer(const char* playerName, void* popup, int event, int fromPopup);
    void toggleBuddy(const char* playerName, int* outError)
        __asm__("toggleBuddy__11cFEStateNetPCcP17eBuddyRosterError");
    void showMaxBuddiesPopup();
    void swallowFirstOptionPopupEvent(void* popup, int kind);
    void setLeavingOnline() { mLeavingOnline = 1; }
    void setUserPopupOpen(int value) { mUserPopupOpen = value; }
    virtual void onGainFocus(cUIState* pPrevState);
    // Overrides of base-class virtuals: the functions retail's vtable holds in their slots.
    virtual bool onInputBegin(cUIInput* pInput) __asm__("cFEStateNet_onInputBegin");
    static void setFEPath(int on);
    static int getFEPath() { return cFEStateNet::fePath; }
    static bool fePathIsOnline() { return cFEStateNet::fePath == cFEStateNet::kFEPathOnline; }

    static int fePath __asm__("cFEStateNet_fePath");
};

inline bool cFEStateNet::onInputBegin(cUIInput*) { return mBlockInput; }
inline int cFEStateNet::isOnlineState() { return 1; }

CHECK_OFFSET(cFEStateNet, mHasFocus, 0x048);
CHECK_OFFSET(cFEStateNet, mLastPollFrame, 0x04C);
CHECK_OFFSET(cFEStateNet, mMessageHintFrame, 0x050);
CHECK_OFFSET(cFEStateNet, mChallengeHintFrame, 0x054);
CHECK_OFFSET(cFEStateNet, mBlockInput, 0x058);
CHECK_OFFSET(cFEStateNet, mszMaskedText, 0x05C);
CHECK_OFFSET(cFEStateNet, mustrMessage, 0x09C);
CHECK_OFFSET(cFEStateNet, mustrStatusLine1, 0x49C);
CHECK_OFFSET(cFEStateNet, mustrStatusLine2, 0x59C);
CHECK_OFFSET(cFEStateNet, mpKeyboard, 0x69C);
CHECK_OFFSET(cFEStateNet, mpPopup, 0x6A0);
CHECK_OFFSET(cFEStateNet, mpKeyboardText, 0x6A4);
CHECK_OFFSET(cFEStateNet, mNeedsLobby, 0x6A8);
CHECK_OFFSET(cFEStateNet, mDisconnectPopupOpen, 0x6AC);
CHECK_OFFSET(cFEStateNet, mLeavingOnline, 0x6B0);
CHECK_OFFSET(cFEStateNet, mEventPending, 0x6B4);
CHECK_OFFSET(cFEStateNet, mpPopupTextBuf, 0x6B8);
CHECK_OFFSET(cFEStateNet, mPopupResult, 0x6BC);
CHECK_OFFSET(cFEStateNet, mszTargetUser, 0x6C0);
CHECK_OFFSET(cFEStateNet, mUserPopupOpen, 0x6C4);
CHECK_OFFSET(cFEStateNet, mMsgList, 0x6C8);
CHECK_SIZE(cFEStateNet, 0x6D0);
RETAIL_VTABLE_ALIAS("_vt$11cFEStateNet", "cFEStateNet_vtbl")

extern void* cFEStateNet_vtbl[];

#endif /* FE_FESTATENET_H */
