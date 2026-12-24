#ifndef ONLINE_SHAREDLOGINMAN_H
#define ONLINE_SHAREDLOGINMAN_H

// cSharedLoginMan: the shared-login manager. It keeps the online account (user name + password, the network-account
// library's "shared login" record) on the memory card: read, save, create, delete and format, as a small state machine
// driven every frame by cSharedLoginMan_update from the account-on-memory-card front-end state (cFEStateNetAccountMem). The card
// object and the account buffers are statics (sharedlogin_memCard the cPS2MemCard, sharedlogin_cardOp the current card operation,
// MemCardDevice the port, sharedlogin_cardCheckedFlag / sharedlogin_cardCheckRetryCount, AccountData the 36-byte account record), not members.
// EA's source: d:/ssx/code/source/online/sharedloginman.cpp (the July 2003 preview's assert strings, with
// "!SharedLoginMan" and the allocation tag "cSharedLoginMan"). Retail code: online/sharedloginman
// 0x00265880..0x00265F00.
// One instance, SharedLoginMan: cSharedLoginMan_createInstance creates it, cSharedLoginMan_destroyInstance destroys it. No On Tour counterpart.
//
// Size 8: [R] cSharedLoginMan_createInstance: cMemMan_alloc(8, "cSharedLoginMan", 0x20000000) + the constructor cSharedLoginMan::cSharedLoginMan, which runs
// the init cSharedLoginMan_init (state 1, result 0). No vtable, no base class (the destructor cSharedLoginMan::~cSharedLoginMan is called directly).
//
// A FLAT layout, like main/game.h. Evidence tags: [R] the init cSharedLoginMan_init / shutdown cSharedLoginMan_shutdown; [U] how retail
// code uses the field (src/online/sharedloginman.cpp, src/fe/feasyncfile.cpp).
// mState values (cSharedLoginMan_update): 0 shut down, 1 idle; requests 2 read, 6 save, 10 create, 14 library operation 3, 18
// format (cSharedLoginMan_requestReadAccount .. cSharedLoginMan_requestFormat set them); each request starts in the next state (3, 7, 11, 15 / 19), polls,
// then moves one state on when done (4, 8, 12, 16) or two on when it failed; 20 / 21 / 22 format results.

#include "layout.h"
#include "bx/memory.h"

struct cPS2MemCard;

// TibExtMemAlloc's alignment argument (uAlign). [P] the preview's TibExtMemAlloc (sharedloginman.cpp; the function
// retail's TibExtMemAlloc pairs with) asserts "(uAlign == TIBMEM_ALIGN4) || (uAlign == TIBMEM_ALIGN32)" against 4 and
// 32; [U] retail's callers pass 4, and 32 selects the other heap flags.
enum { TIBMEM_ALIGN4 = 4, TIBMEM_ALIGN32 = 32 };


struct cSharedLoginMan {
    int mState;                     // 0x0 [R] init 1, shutdown 0; [U] the state machine above; the front end's
                                    //     cFEStateNetAccountMem tests it (*SharedLoginMan == state)
    int mError;                     // 0x4 [R] init 0; [U] each request step clears it, cSharedLoginMan_update stores the
                                    //     library poll's error (slogin_update)

    // Methods bound to their retail symbols by asm labels.
    void init() __asm__("cSharedLoginMan_init");
    void shutdown() __asm__("cSharedLoginMan_shutdown");
    void recheckCard() __asm__("cSharedLoginMan_recheckCard");
    int getCardFreeSpace() __asm__("cSharedLoginMan_getCardFreeSpace");
    bool isCardUnformatted() __asm__("cSharedLoginMan_isCardUnformatted");
    void clearCardChanged() __asm__("cSharedLoginMan_clearCardChanged");
    int hasCardChanged() __asm__("cSharedLoginMan_hasCardChanged");
    bool isCardMissing() __asm__("cSharedLoginMan_isCardMissing");
    void startReadAccount() __asm__("cSharedLoginMan_startReadAccount");
    void requestReadAccount() __asm__("cSharedLoginMan_requestReadAccount__FPv");
    void requestSaveAccount() __asm__("cSharedLoginMan_requestSaveAccount__FPv");
    void requestCreateAccount() __asm__("cSharedLoginMan_requestCreateAccount__FPv");
    void requestFormat() __asm__("cSharedLoginMan_requestFormat__FPv");
    void startSaveAccount() __asm__("cSharedLoginMan_startSaveAccount");
    void startCreateAccount() __asm__("cSharedLoginMan_startCreateAccount");
    void startFormat() __asm__("cSharedLoginMan_startFormat");
    void func_00265E20() __asm__("func_00265E20__FPv");
    void func_00265EC8() __asm__("func_00265EC8");

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    cSharedLoginMan();
    ~cSharedLoginMan();
    static void operator delete(void* p) { operator_delete((int*)p); }
    static void createInstance() __asm__("cSharedLoginMan_createInstance");
    static void destroyInstance() __asm__("cSharedLoginMan_destroyInstance");
};

CHECK_OFFSET(cSharedLoginMan, mState, 0x0);
CHECK_OFFSET(cSharedLoginMan, mError, 0x4);
CHECK_SIZE(cSharedLoginMan, 0x8);

// AccountData: the account record the shared-login library reads from and writes to the memory card (type name ours).
// Size 0x24: [R] cSharedLoginMan::startReadAccount clears 36 bytes before reading it. Members: [S] the July 2003
// preview's asserts "strlen(name) < sizeof(AccountData.strAccountName)" / "... sizeof(AccountData.strAccountPassword)";
// [R] 17 bytes each (sharedlogin_setAccountName / sharedlogin_setAccountPassword clear 17 bytes before the copy).
struct tSharedLoginAccount {
    char strAccountName[0x11];      // 0x00 [S]; [U] sharedlogin_setAccountName
    char strAccountPassword[0x11];  // 0x11 [S]; [U] sharedlogin_setAccountPassword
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
extern int* SharedLoginMan;

extern "C" int sharedlogin_cardMapError(int err);
extern "C" void cSharedLoginMan_update(int* state);
extern "C" void sharedlogin_setAccountName(const char* name);
extern "C" void sharedlogin_setAccountPassword(const char* name);

#endif /* ONLINE_SHAREDLOGINMAN_H */
