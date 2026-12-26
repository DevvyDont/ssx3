#ifndef ONLINE_SHAREDLOGINMAN_H
#define ONLINE_SHAREDLOGINMAN_H

// cSharedLoginMan: keeps the online account (name and password) on the memory card, for all of EA's games: load,
// save, create, delete and format, a step a frame (cSharedLoginMan_update). The card object and the account buffer
// are statics of its .cpp. docs/classes/sharedloginman.md has the evidence for the layout and the names.

#include "layout.h"
#include "bx/memory.h"

struct cPS2MemCard;

// TibExtMemAlloc's alignment argument (uAlign).
enum { TIBMEM_ALIGN4 = 4, TIBMEM_ALIGN32 = 32 };

struct cSharedLoginMan {
    // mState (names ours). Each request X is followed by X + 1 while the library works, X + 2 when it is done and
    // X + 3 when it failed; format has a second step.
    enum {
        kLogin_ShutDown = 0,
        kLogin_Idle = 1,
        kLogin_ReadRequested = 2,
        kLogin_Reading = 3,
        kLogin_ReadDone = 4,
        kLogin_ReadFailed = 5,
        kLogin_SaveRequested = 6,
        kLogin_Saving = 7,
        kLogin_SaveDone = 8,
        kLogin_SaveFailed = 9,
        kLogin_CreateRequested = 10,
        kLogin_Creating = 11,
        kLogin_CreateDone = 12,
        kLogin_CreateFailed = 13,
        kLogin_DeleteRequested = 14,
        kLogin_Deleting = 15,
        kLogin_DeleteDone = 16,
        kLogin_DeleteFailed = 17,
        kLogin_FormatRequested = 18,
        kLogin_FormatWaiting = 19,
        kLogin_Formatting = 20,
        kLogin_FormatDone = 21,
        kLogin_FormatFailed = 22
    };

    int mState;                     // 0x0
    int mError;                     // 0x4

    void init();
    void shutdown();
    void recheckCard();
    int getCardFreeSpace();
    bool isCardUnformatted();
    void clearCardChanged();
    int hasCardChanged();
    bool isCardMissing();
    void startReadAccount();
    void requestReadAccount();
    void requestSaveAccount();
    void requestCreateAccount();
    void requestFormat();
    void startSaveAccount();
    void startCreateAccount();
    void startFormat();
    void requestDeleteAccount();
    void startDeleteAccount();

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cSharedLoginMan();
    ~cSharedLoginMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance();
    static void destroyInstance();
};

CHECK_OFFSET(cSharedLoginMan, mState, 0x0);
CHECK_OFFSET(cSharedLoginMan, mError, 0x4);
CHECK_SIZE(cSharedLoginMan, 0x8);

// AccountData: the account record the shared-login library reads from and writes to the memory card (type name ours).
struct tSharedLoginAccount {
    char strAccountName[0x11];      // 0x00 [S]
    char strAccountPassword[0x11];  // 0x11 [S]
    char pad22[2];                  // 0x22 cleared with the record; no reader found
};
CHECK_OFFSET(tSharedLoginAccount, strAccountPassword, 0x11);
CHECK_SIZE(tSharedLoginAccount, 0x24);
extern tSharedLoginAccount AccountData;

extern char sharedlogin_accountIconData[];
extern char sharedlogin_cardCallbackTable[];
extern char sharedlogin_dirEntryName[];
extern cPS2MemCard* sharedlogin_memCard;
extern int MemCardDevice;
extern int sharedlogin_cardCheckedFlag;
extern int sharedlogin_cardCheckRetryCount;
extern int sharedlogin_cardOp;
extern cSharedLoginMan* SharedLoginMan;

extern "C" int sharedlogin_cardMapError(int err);
extern "C" void cSharedLoginMan_update(cSharedLoginMan* self);
extern "C" void sharedlogin_setAccountName(const char* name);
extern "C" void sharedlogin_setAccountPassword(const char* name);

#endif /* ONLINE_SHAREDLOGINMAN_H */
