#ifndef FE_FESTATENET_H
#define FE_FESTATENET_H
#pragma interface

// cFEStateNet: the base of every online screen (cFEStateNetMessenger, cFEStateLogin, cFEStateNetConfig, ...): it
// passes the lobby's events on to the screen, shows the popups they all share and says where the player is to the
// buddies' games. docs/classes/festatenet.md has the evidence for the layout and the names.

#include "layout.h"
#include "bool32.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "bx/bxstring.h"
#include "online/buddyroster.h"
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

// The online popups' ids: cPopupInfo::miMiscData, cUIState::miMiscData for a state opened as a popup (names ours).
enum eNetPopupId {
    kNetPopup_Error = 258,              // buildErrorPopup: the error event's number
    kNetPopup_Challenge = 2048,         // cFEStateChallengePopup
    kNetPopup_ChallengeReceived = 2049, // cFEStateChallengeReceivedPopup
    kNetPopup_NameLength = 2054,        // the messenger's search: its errors and its answers
    kNetPopup_SubmittingFind = 2055,
    kNetPopup_LookingForSelf = 2056,
    kNetPopup_UserFound = 2057,
    kNetPopup_UserNotFound = 2058,
    kNetPopup_UserChallenge = 2059,     // fillUserPopup with a challenge as its first option
    kNetPopup_User = 2060,              // and without one
    kNetPopup_AccountInfo = 2061,       // cFEStateCreateStep1..3's checks of what was typed
    kNetPopup_Connecting = 2062,        // connecting, or waiting for the lobby server's answer
    kNetPopup_PersonaNameLength = 2068,
    kNetPopup_SubmittingPersona = 2069,
    kNetPopup_AuthDNAS = 2074,          // cFEStateNetConfig's: the two DNAS popups, a network error,
    kNetPopup_AuthDNASError = 2075,
    kNetPopup_ConnectionWarning = 2076,
    kNetPopup_EditingAccount = 2077,
    kNetPopup_AskSaveEdited = 2078,     // save the edited account on the card? and the new one?
    kNetPopup_AskSaveNew = 2079,
    kNetPopup_SubmittingAccount = 2080,
    kNetPopup_ParentEmail = 2081,
    kNetPopup_InvalidParentEmail = 2082,
    kNetPopup_SaveAccount = 2092,       // cFEStateNetAccountMem
    kNetPopup_AccountMem = 2098,
    kNetPopup_Messenger = 2099,
    kNetPopup_NestedChallenge = 2100,   // either challenge popup, opened from the user popup
    kNetPopup_ChallengeError = 2101,
    kNetPopup_WaitPlayer = 2102,
    kNetPopup_ChallengeLost = 2103,
    kNetPopup_Disconnected = 2109,
    kNetPopup_NetInterrupted = 2110,
    kNetPopup_CheckingCard = 2111,      // and the memory card's search for network settings
    kNetPopup_NoConfig = 2112,
    kNetPopup_CardUnformatted = 2113,
    kNetPopup_CardCorrupt = 2114,
    kNetPopup_NoConfigOnConnect = 2115,
    kNetPopup_CreateConfig = 2116,
    kNetPopup_MaxBuddies = 2117
};

struct cFEStateNet : public cUIState {
    int mHasFocus;                  // 0x048
    unsigned int mLastPollFrame;    // 0x04C
    unsigned int mMessageHintFrame; // 0x050
    unsigned int mChallengeHintFrame; // 0x054
    bool32 mBlockInput;             // 0x058 (name ours)
    char mszMaskedText[0x40];       // 0x05C
    unsigned short mustrMessage[0x200]; // 0x09C
    unsigned short mustrStatusLine1[0x80]; // 0x49C
    unsigned short mustrStatusLine2[0x80]; // 0x59C
    cKeyboardPopup* mpKeyboard;     // 0x69C
    cScreenPopup* mpPopup;          // 0x6A0
    cUIText* mpKeyboardText;        // 0x6A4
    int mNeedsLobby;                // 0x6A8
    int mDisconnectPopupOpen;       // 0x6AC
    int mLeavingOnline;             // 0x6B0 (name ours)
    int mEventPending;              // 0x6B4
    void* mpPopupTextBuf;           // 0x6B8
    int mPopupResult;               // 0x6BC (name ours)
    cBXString mszTargetUser;        // 0x6C0
    int mUserPopupOpen;             // 0x6C4 (name ours)
    sEventList mMsgList;            // 0x6C8

    // The front-end path (names ours).
    enum { kFEPathOffline = 0, kFEPathOnline = 1 };

    cFEStateNet();
    cFEStateNet(cUIEngine* engine, cUIState* owner);
    virtual ~cFEStateNet();
    virtual void onCreateScreen();
    virtual void onUpdate();
    virtual bool onGainTransition(bool);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onPopupEvent(cUIState* popup, unsigned int event);
    virtual int handleEvent(int msg, void* pParam);   // 24
    // Its own virtuals, slots 25-32:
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
    void showBuddyPresence(const char* name, int sameGame);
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
    cScreenPopup* createPopup();
    void buildErrorPopup(void** popup, void* owner, online_ErrorEvent* data);
    unsigned short* getNetErrorText(online_NetErrorEvent* msg);
    void showWaitPlayerPopup();
    void showChallengeErrorPopup(int err);
    void showChallengeLostPopup(int err);
    void openUserPopup(const char* playerName, int fiveOptions);
    void refreshUserPopup(const char* playerName, int fiveOptions);
    void fillUserPopup(cScreenPopup* popup, const char* namePtr, int fiveOptions, int selectedOption);
    void openPlayerMessages(const char* playerName, void* popup, int event);
    void toggleBlockPlayer(const char* playerName, eBuddyRosterError* outError);
    void challengePlayer(const char* playerName, void* popup, int event, int fromPopup);
    void toggleBuddy(const char* playerName, eBuddyRosterError* outError);
    void showMaxBuddiesPopup();
    void swallowFirstOptionPopupEvent(void* popup, int kind);
    void setLeavingOnline() { mLeavingOnline = 1; }
    void setUserPopupOpen(int value) { mUserPopupOpen = value; }
    virtual void onGainFocus(cUIState* pPrevState);
    // Overrides of base-class virtuals.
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
