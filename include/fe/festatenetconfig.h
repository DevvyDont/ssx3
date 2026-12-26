#ifndef FE_FESTATENETCONFIG_H
#define FE_FESTATENETCONFIG_H
#pragma interface

// The network configuration screens.
//
// cFEStateNetConfig: picks a network adapter and a saved network configuration from the memory card, connects and
// runs the DNAS authentication (fe/festateauthdnas.h).
//
// cFEStateNetAccountMem: the popups that load, save, create or delete the online account on the memory card, by way
// of cSharedLoginMan.
//
// docs/classes/festatenetconfig.md has the evidence for the layouts and the names.

#include "layout.h"
#include "vtable.h"
#include "ui/uistate.h"
#include "fe/festatenet.h"
#include "fe/feblankpopup.h"
#include "online/onlineevent.h"

class cMemCard;
struct cUIListBox;
struct cUIMenu;
struct cUIScreen;
struct cUIThing;

struct cFEStateNetHelpPopup;
struct cUIState;

struct cFEStateNetConfig : public cFEStateNet {
    int miSelectedSetting;          // 0x6D0
    int miNumSettings;              // 0x6D4
    int mbCancelled;                // 0x6D8 (name ours)
    int mbPushLogin;                // 0x6DC (name ours)
    int miWaitFrames;               // 0x6E0
    cUIListBox* mpLBAdapters;       // 0x6E4
    cUIListBox* mpLBSettings;       // 0x6E8
    cUIThing* mpPairSettings;       // 0x6EC
    int unk_6F0;                    // 0x6F0
    cUIMenu* mpMenuConfig;          // 0x6F4
    cUIThing* mpConfigRectangle;    // 0x6F8
    cUIThing* mpNoConfiguration;    // 0x6FC
    int mbAuthFailed;               // 0x700 (name ours)
    unsigned short* mpustrPopupText; // 0x704
    int miState;                    // 0x708
    int miResult;                   // 0x70C
    unsigned short* mpustrAuthError[3]; // 0x710
    unsigned short mustrPopupText[0x100]; // 0x71C

    // miState (names ours): 1-5 look for the network settings on the card, 6-8 connect with the chosen one.
    enum {
        kState_Idle = 0,
        kState_LoadRequested = 1,
        kState_SelectCard = 2,
        kState_CheckCard = 3,
        kState_LoadConfigs = 4,
        kState_LoadDone = 5,                // the result stays up for miWaitFrames
        kState_ConnectRequested = 6,
        kState_ConnectSelectCard = 7,
        kState_ConnectCheckCard = 8
    };
    // mMiscData of the widgets (names ours).
    enum { kItemConnect = 0, kItemCreateConfig = 1, kItemSettings = 100, kItemAdapters = 101 };
    enum { kMaxSettings = 4 };
    // showCardErrorPopup's cardError, and miResult's own value beside netcnf's errors (names ours, after the texts).
    enum {
        kCardError_NotDetected = 2,
        kCardError_OtherConsole = 6,
        kCardError_Unformatted = 20,
        kCardError_Corrupt = 24
    };
    enum { kResult_Unformatted = -200 };

    cFEStateNetConfig(cUIEngine* pEngine) __asm__("__17cFEStateNetConfigP9cUIEngine");
    cFEStateNetConfig() : cFEStateNet(0, 0)
    {
        miSelectedSetting = 0;
        miNumSettings = 0;
        mbCancelled = 0;
        mbPushLogin = 0;
        mpLBAdapters = 0;
        mpLBSettings = 0;
        unk_6F0 = 0;
        mpMenuConfig = 0;
        mpConfigRectangle = 0;
        mpNoConfiguration = 0;
        mbAuthFailed = 0;
        mpustrPopupText = 0;
        mpustrAuthError[0] = 0;
        mpustrAuthError[1] = 0;
        mpustrAuthError[2] = 0;
    }
    virtual ~cFEStateNetConfig();
    virtual void onCreateScreen();
    virtual void onDestroyScreen();
    virtual void onUpdate();
    virtual void onWidgetCreate(cUIThing* item);
    virtual void onWidgetEvent(cUIThing* pWidget, unsigned int msg);
    virtual void onPopupEvent(cUIState* pPopup, unsigned int Event);
    virtual int onWidgetPair(cUIPair*, unsigned int);
    virtual int onWidgetListBox(cUIListBox* pListBox, unsigned int key);
    void startConnect();
    void checkCardAndLoadConfigs();
    void checkCardSlot();
    void connectWithSelectedConfig();
    void showCardErrorPopup(int popupId, int cardError, int cardSlot);
    void onNoConfigPopupEvent(cUIState* popup, int event);
    void onCardErrorPopupEvent(cUIState* popup, unsigned int event);
    void loadConfigs();
    void reportLoadResult(int result);
    void showConfigLists(int configCount);
    void rescanConfigs(int);
    void fillHelpPopup(cFEStateNetHelpPopup* popup);
    void onConnectingPopupEvent(cUIState* popup, unsigned int kind);
    void onDNASErrorPopupEvent(cUIState* popup, int event);
    void onDNASAuthPopupEvent(cUIState* popup, unsigned int kind);
    void onAccountMemPopupEvent(cUIState* popup, int event);
    void onCreateConfigPopupEvent(cUIState* popup, unsigned int kind);
    void onConnectionWarningPopupEvent(cUIState* popup, int event);
    int onNetEvent(int eventType, void* eventData);
    int isOnlineState() { return 0; }
    void showCheckingCardPopup(int cardSlot);
    virtual void publishPresence() {}

    static cMemCard* memCard __asm__("cFEStateNetConfig_memCard");
    static char* ethernetDeviceName __asm__("cFEStateNetConfig_ethernetDeviceName");
    static int cardDevice __asm__("cFEStateNetConfig_cardDevice");
    static char* cardDeviceNames[2] __asm__("cFEStateNetConfig_cardDeviceNames");
};

CHECK_OFFSET(cFEStateNetConfig, miSelectedSetting, 0x6D0);
CHECK_OFFSET(cFEStateNetConfig, miNumSettings, 0x6D4);
CHECK_OFFSET(cFEStateNetConfig, mbCancelled, 0x6D8);
CHECK_OFFSET(cFEStateNetConfig, mbPushLogin, 0x6DC);
CHECK_OFFSET(cFEStateNetConfig, miWaitFrames, 0x6E0);
CHECK_OFFSET(cFEStateNetConfig, mpLBAdapters, 0x6E4);
CHECK_OFFSET(cFEStateNetConfig, mpLBSettings, 0x6E8);
CHECK_OFFSET(cFEStateNetConfig, mpPairSettings, 0x6EC);
CHECK_OFFSET(cFEStateNetConfig, unk_6F0, 0x6F0);
CHECK_OFFSET(cFEStateNetConfig, mpMenuConfig, 0x6F4);
CHECK_OFFSET(cFEStateNetConfig, mpConfigRectangle, 0x6F8);
CHECK_OFFSET(cFEStateNetConfig, mpNoConfiguration, 0x6FC);
CHECK_OFFSET(cFEStateNetConfig, mbAuthFailed, 0x700);
CHECK_OFFSET(cFEStateNetConfig, mpustrPopupText, 0x704);
CHECK_OFFSET(cFEStateNetConfig, miState, 0x708);
CHECK_OFFSET(cFEStateNetConfig, miResult, 0x70C);
CHECK_OFFSET(cFEStateNetConfig, mpustrAuthError, 0x710);
CHECK_OFFSET(cFEStateNetConfig, mustrPopupText, 0x71C);
CHECK_SIZE(cFEStateNetConfig, 0x91C);
RETAIL_VTABLE_ALIAS("_vt$17cFEStateNetConfig", "cFEStateNetConfig_vtbl")

struct cFEStateNetAccountMem : public cFEBlankPopup {
    int miResult;                   // 0x6D0
    int miError;                    // 0x6D4
    int mbCardError;                // 0x6D8 (name ours)
    int miState;                    // 0x6DC
    char mszUserName[0x11];         // 0x6E0
    char mszPassword[0x11];         // 0x6F1
    unsigned short mustrText[0x201]; // 0x702
    int mbCardBusy;                 // 0xB04
    int mbAccountMismatch;          // 0xB08 (name ours)
    int miStartState;               // 0xB0C

    // The constructor's mode (names ours).
    enum { kMode_Load = 0, kMode_Save = 1, kMode_Create = 2, kMode_Delete = 3 };
    // miState (names ours): each mode starts at its own step.
    enum {
        kStep_Load = 0,
        kStep_LoadCheckCard = 1,
        kStep_LoadReading = 2,
        kStep_LoadError = 3,
        kStep_LoadDone = 4,
        kStep_Save = 5,
        kStep_SaveCheckCard = 6,
        kStep_AskOverwrite = 7,
        kStep_Saving = 8,
        kStep_SaveError = 9,
        kStep_SaveDone = 10,
        kStep_Create = 11,
        kStep_CreateCheckCard = 12,
        kStep_AskFormat = 13,
        kStep_Formatting = 14,
        kStep_FormatError = 15,
        kStep_Creating = 16,
        kStep_CreateError = 17,
        kStep_CreateDone = 18,
        kStep_Delete = 19,
        kStep_DeleteCheckCard = 20,
        kStep_AskDelete = 21,
        kStep_Deleting = 22,
        kStep_DeleteError = 23,
        kStep_DeleteDone = 24,
        kStep_AskReplaceDamaged = 25,
        kStep_DeletingDamaged = 26,
        kStep_Recreating = 27,
        kStep_RecreateError = 28,
        kStep_RecreateDone = 29
    };
    // miError: the shared-login library's error (names ours, after the texts showErrorPopup picks).
    enum {
        kError_None = 0,
        kError_NoAccount = 1,
        kError_NoCard = 2,                  // or an unformatted one (cSharedLoginMan::isCardUnformatted)
        kError_NoSpace = 3,
        kError_Corrupt = 5,
        kError_Damaged = 6,                 // also set when the card was changed under a question
        kError_WrongAccount = 24            // the card holds another account than the one to delete
    };
    enum { kAccountBlocks = 17 };           // free space the account file needs

    cFEStateNetAccountMem(cUIEngine* pEngine, cUIState* owner, int mode, const char* name, const char* password)
            __asm__("__21cFEStateNetAccountMemP9cUIEngineP8cUIStateiPCcT4");
    virtual ~cFEStateNetAccountMem();
    virtual void onUpdate();
    virtual void onPopupEvent(cUIState* w, unsigned int msg);
    virtual bool onLoseTransition() { return true; }
    void clearAccount();
    void setStep(int state);
    void showPopup(int popupId, int defaultSel, int firstButton, int secondButton, const unsigned short* titleText,
            const unsigned short* bodyText);
    void copyToAccountData();
    void updateCheckCardStep();
    void updateLoadReadStep();
    void updateSaveReadStep();
    void updateSaveStep();
    void updateMode2ReadStep();
    void updateFormatStep();
    void updateCreateSaveStep();
    void updateDeleteReadStep();
    void updateDeleteStep();
    void updateRemoveDamagedStep();
    void updateRecreateSaveStep();
    void showErrorPopup(unsigned int mode);
    void formatNotDetectedText();
    void formatFailedText();
    int getErrorStep(int id);
    virtual int handleEvent(int msg, void* pParam);
    virtual void onCreateScreen();
    virtual bool onGainTransition(bool) { return true; }
    // Overrides of base-class virtuals.
    virtual int isOnlineState() __asm__("func_001DE908");
    virtual void publishPresence() __asm__("func_001DE910");
};

CHECK_OFFSET(cFEStateNetAccountMem, miResult, 0x6D0);
CHECK_OFFSET(cFEStateNetAccountMem, miError, 0x6D4);
CHECK_OFFSET(cFEStateNetAccountMem, mbCardError, 0x6D8);
CHECK_OFFSET(cFEStateNetAccountMem, miState, 0x6DC);
CHECK_OFFSET(cFEStateNetAccountMem, mszUserName, 0x6E0);
CHECK_OFFSET(cFEStateNetAccountMem, mszPassword, 0x6F1);
CHECK_OFFSET(cFEStateNetAccountMem, mustrText, 0x702);
CHECK_OFFSET(cFEStateNetAccountMem, mbCardBusy, 0xB04);
CHECK_OFFSET(cFEStateNetAccountMem, mbAccountMismatch, 0xB08);
CHECK_OFFSET(cFEStateNetAccountMem, miStartState, 0xB0C);
CHECK_SIZE(cFEStateNetAccountMem, 0xB10);
RETAIL_VTABLE_ALIAS("_vt$21cFEStateNetAccountMem", "cFEStateNetAccountMem_vtbl")

extern void* cFEStateNetAccountMem_vtbl[];

extern "C" int findOnlineCharacterRow(int characterId);
extern "C" void buildRoomDisplayName(const char* src, void* out);
extern "C" void clearOpponentStats(cUIScreen* screen);
extern "C" void showOpponentConnection(cUIScreen* self, online_PingEvent* msg);
extern "C" void showOpponentStats(cUIScreen* screen, online_FindPlayerEvent* msg);

#endif /* FE_FESTATENETCONFIG_H */
