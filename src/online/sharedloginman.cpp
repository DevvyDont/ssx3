#include "common.h"
#include "online/privatemessage.h"
#include "util/bxps2memcard.h"
#include "util/bxmemcard.h"
#include "be/beintoption.h"
#include "online/commchannel.h"
#include "online/onlineevent.h"
#include "online/sharedloginman.h"
#include "online/connman.h"
#include "online/buddyman.h"
#include "be/beintnewrace.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "placementnew.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "dirtysock/dirtydnas.h"
#include "fe/debugfe.h"
#include "fe/fereal.h"
#include "fe/ovstate.h"
#include "libc.h"
#include "seg/dirtynet.h"

#ifdef SKIP_ASM
extern "C" void* MEM_fill(void* dst, int value, int size);
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif

//100%
INCLUDE_ASM("online/sharedloginman", createInstance__15cSharedLoginMan);
#ifdef SKIP_ASM
extern "C" void* __15cSharedLoginMan(cSharedLoginMan* self);

/**
 * Creates the shared-login manager singleton SharedLoginMan.
 *
 * Allocates 8 bytes tagged "cSharedLoginMan" and runs the constructor cSharedLoginMan::cSharedLoginMan on them.
 * cFEStateNetAccountMem::cFEStateNetAccountMem calls it.
 */
void cSharedLoginMan::createInstance()
{
    SharedLoginMan = new ("cSharedLoginMan", 0x20000000, 0) cSharedLoginMan;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", destroyInstance__15cSharedLoginMan);
#ifdef SKIP_ASM
extern "C" void _$_15cSharedLoginMan(cSharedLoginMan* self, int flags);

/**
 * Destroys the shared-login manager singleton SharedLoginMan, if there is one, and clears the pointer.
 *
 * Calls the deleting destructor cSharedLoginMan::~cSharedLoginMan with flags 3.
 * _$_21cFEStateNetAccountMem calls it.
 */
void cSharedLoginMan::destroyInstance()
{
    if (SharedLoginMan != 0) {
        delete SharedLoginMan;
        SharedLoginMan = 0;
    }
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", __15cSharedLoginMan);
#ifdef SKIP_ASM
extern "C" void init__15cSharedLoginMan(cSharedLoginMan* self);

/**
 * Constructs a shared-login manager by running cSharedLoginMan::init on it.
 */
cSharedLoginMan::cSharedLoginMan()
{
    init();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", _$_15cSharedLoginMan);
#ifdef SKIP_ASM
extern "C" void shutdown__15cSharedLoginMan(cSharedLoginMan* self);

/**
 * Destroys a shared-login manager: runs cSharedLoginMan::shutdown, then frees the object when bit 0 of g++'s delete
 * flag is set.
 */
cSharedLoginMan::~cSharedLoginMan()
{
    shutdown();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", init__15cSharedLoginMan);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct sDsInit265950 { void* buf; int len; };
extern sDsInit265950 D_004A5B48_s __asm__("sharedlogin_initParams");

/**
 * Initializes the shared-login manager and the network-account library it serves.
 *
 * Sets the state word (+0x0) to 1 and the result word (+0x4) to 0, clears the card globals sharedlogin_cardOp (current card
 * operation), MemCardDevice (port), sharedlogin_cardCheckedFlag (card-checked flag) and sharedlogin_cardCheckRetryCount (retry count), hands the 17-entry
 * memory-card callback table sharedlogin_cardCallbackTable (sharedlogin_cardGetDir .. sharedlogin_cardGetFoundName) to the library through slogin_init
 * (sharedlogin_initParams = {table, 0}), clears the 0x40-byte name buffer sharedlogin_dirEntryName and creates the memory-card object sharedlogin_memCard
 * with cMemCard::CreateInstance (a cPS2MemCard).
 *
 * @param vself  the shared-login manager
 */
// Resets the DirtySock session state and creates the session object.
void cSharedLoginMan::init()
{
    mState = kLogin_Idle;
    sharedlogin_cardOp = 0;
    mError = 0;
    D_004A5B48_s.buf = sharedlogin_cardCallbackTable;
    sharedlogin_cardCheckedFlag = 0;
    MemCardDevice = 0;
    sharedlogin_cardCheckRetryCount = 0;
    D_004A5B48_s.len = 0;
    slogin_init((struct sNetInit*)(&D_004A5B48_s));
    MEM_fill(sharedlogin_dirEntryName, 0, 0x40);
    sharedlogin_memCard = (cPS2MemCard*)cMemCard::CreateInstance();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", shutdown__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Shuts the shared-login manager down: clears its state word, closes the network-account library and frees the card.
 *
 * Calls slogin_shutdown (the library shutdown) and cMemCard::DeleteInstance(sharedlogin_memCard).
 */
void cSharedLoginMan::shutdown()
{
    mState = kLogin_ShutDown;
    slogin_shutdown();
    cMemCard::DeleteInstance(sharedlogin_memCard);
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", recheckCard__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Restarts the card check on the account's port once the memory card is idle.
 *
 * When the card sharedlogin_memCard is not busy (virtual slot 11, cPS2MemCard::IsBusy) it calls slot 5 (cPS2MemCard::CheckDevice)
 * with the port MemCardDevice that sharedlogin_cardCheckPort recorded. cFEStateNetAccountMem::onUpdate calls it in its popup-wait
 * states 7, 13, 21 and 25.
 */
void cSharedLoginMan::recheckCard()
{
    if (((cMemCard*)sharedlogin_memCard)->IsBusy() == 0) {
        ((cMemCard*)sharedlogin_memCard)->CheckDevice(MemCardDevice);
    }
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", getCardFreeSpace__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Returns the free space on the memory card, through the card's virtual slot 20 (cPS2MemCard::GetFreeSpace).
 *
 * cFEStateNetAccountMem::setStep needs at least 17 before it starts saving a new account (cSharedLoginMan::requestCreateAccount).
 *
 * @return the free space in KB
 */
int cSharedLoginMan::getCardFreeSpace()
{
    return ((cMemCard*)sharedlogin_memCard)->GetFreeSpace();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", cSharedLoginMan_update);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void startReadAccount__15cSharedLoginMan(cSharedLoginMan* state);
extern "C" void startSaveAccount__15cSharedLoginMan(cSharedLoginMan* state);
extern "C" void startCreateAccount__15cSharedLoginMan(cSharedLoginMan* state);
extern "C" void startFormat__15cSharedLoginMan(cSharedLoginMan* state);

/**
 * Updates the shared-login manager's card state machine one step.
 *
 * First runs the card's Update (virtual slot 3 of sharedlogin_memCard). Then by the state word: 2, 6, 10 and 14 wait for the
 * card to be idle (slot 11, cPS2MemCard::IsBusy) and start their account operation (cSharedLoginMan::startReadAccount, cSharedLoginMan::startSaveAccount,
 * cSharedLoginMan::startCreateAccount, startDeleteAccount); 3, 7, 11 and 15 poll it with slogin_update, store the
 * error in the result word (+0x4)
 * and step to the next state when it finished (status 2) or two states on when it failed; 4, 8, 12, 16 and 21 restart
 * the card check on port 0 (slot 5) whenever the card is idle; 18 waits idle and starts the format setup
 * (cSharedLoginMan::startFormat); 19 formats the card (slot 8, cPS2MemCard::Format) and goes to 20; 20 waits idle and goes to 22 when
 * the last libmc result cPS2MemCard::mcResult is non-zero, else 21. cFEStateNetAccountMem::onUpdate calls it every
 * frame.
 *
 * @param state  the shared-login manager (its state word is the first field)
 */
// Advances the DirtySock login state machine one step; each "wait" state checks that the socket is idle.
extern "C" void cSharedLoginMan_update(cSharedLoginMan* self)
{
    ((cMemCard*)sharedlogin_memCard)->Update();
    int status = 0;
    switch (self->mState) {
    case cSharedLoginMan::kLogin_ShutDown:
        break;
    case cSharedLoginMan::kLogin_ReadRequested:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            self->startReadAccount();
        }
        break;
    case cSharedLoginMan::kLogin_SaveRequested:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            self->startSaveAccount();
        }
        break;
    case cSharedLoginMan::kLogin_CreateRequested:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            self->startCreateAccount();
        }
        break;
    case cSharedLoginMan::kLogin_DeleteRequested:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            self->startDeleteAccount();
        }
        break;
    case cSharedLoginMan::kLogin_FormatRequested:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            self->startFormat();
        }
        break;
    case cSharedLoginMan::kLogin_Reading:
    case cSharedLoginMan::kLogin_Saving:
    case cSharedLoginMan::kLogin_Creating:
    case cSharedLoginMan::kLogin_Deleting: {
        int pollError = slogin_update(&status);
        self->mError = pollError;
        if (pollError == 0) {
            if (status == 2) {
                self->mState += 1;
            }
        } else {
            self->mState += 2;
        }
        break;
    }
    case cSharedLoginMan::kLogin_ReadDone:
    case cSharedLoginMan::kLogin_SaveDone:
    case cSharedLoginMan::kLogin_CreateDone:
    case cSharedLoginMan::kLogin_DeleteDone:
    case cSharedLoginMan::kLogin_FormatDone:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            ((cMemCard*)sharedlogin_memCard)->CheckDevice(0);
        }
        break;
    case cSharedLoginMan::kLogin_FormatWaiting:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            ((cMemCard*)sharedlogin_memCard)->Format();
            self->mState = cSharedLoginMan::kLogin_Formatting;
        }
        break;
    case cSharedLoginMan::kLogin_Formatting:
        if (!((cMemCard*)sharedlogin_memCard)->IsBusy()) {
            if (cPS2MemCard::mcResult != 0) {
                self->mState = cSharedLoginMan::kLogin_FormatFailed;
            } else {
                self->mState = cSharedLoginMan::kLogin_FormatDone;
            }
        }
        break;
    case cSharedLoginMan::kLogin_FormatFailed:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", isCardUnformatted__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Tells whether the memory card is present but unformatted.
 *
 * Uses the card's virtual slots 53 (cPS2MemCard::IsAvailable1, cPS2MemCard::IsAvailable for the current port) and 55
 * (cPS2MemCard::IsFormatted, cPS2MemCard::IsFormatted1 for it).
 *
 * @return true when the card is available and not formatted
 */
bool cSharedLoginMan::isCardUnformatted()
{
    if (((cMemCard*)sharedlogin_memCard)->IsAvailable1() != 0) {
        return !((cMemCard*)sharedlogin_memCard)->IsFormatted();
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", clearCardChanged__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Clears the memory card's changed flag for the current port, through the card's virtual slot 47
 * (cPS2MemCard::ClearCardChanged).
 *
 * That slot also turns a last result of -1 into 0. cFEStateNetAccountMem::setStep calls it before starting most card steps.
 */
void cSharedLoginMan::clearCardChanged()
{
    ((cMemCard*)sharedlogin_memCard)->ClearCardChanged();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", hasCardChanged__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Tells whether the memory card in the current port was changed, through the card's virtual slot 63
 * (cPS2MemCard::CardChanged, cPS2MemCard::CardChanged).
 *
 * @return non-zero when the card was changed
 */
int cSharedLoginMan::hasCardChanged()
{
    return ((cMemCard*)sharedlogin_memCard)->CardChanged();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", isCardMissing__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Tells whether there is no usable memory card, by negating the card's virtual slot 53 (cPS2MemCard::IsAvailable1,
 * cPS2MemCard::IsAvailable for the current port).
 *
 * @return true when the card is not available
 */
bool cSharedLoginMan::isCardMissing()
{
    return !((cMemCard*)sharedlogin_memCard)->IsAvailable1();
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", startReadAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Starts reading the saved account from the card: the shared-login manager's step for state 2.
 *
 * Clears the result word (+0x4) and sharedlogin_cardCheckedFlag, zeroes the 36-byte account buffer AccountData (user name at +0,
 * password at +0x11), starts slogin_startReadAccount(AccountData) and sets the state word to 3. cFEStateNetAccountMem::updateDeleteReadStep later compares the
 * buffer with the typed user name and password.
 */
void cSharedLoginMan::startReadAccount()
{
    mError = 0;
    sharedlogin_cardCheckedFlag = 0;
    MEM_fill(&AccountData, 0, sizeof(AccountData));
    slogin_startReadAccount((struct sAcctOut*)(&AccountData));
    *(int*)this = 3;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", requestReadAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Requests a read of the saved account: sets the shared-login manager's state word to 2.
 *
 * cFEStateNetAccountMem::setStep uses it for its "checking card" steps; cSharedLoginMan_update then runs cSharedLoginMan::startReadAccount.
 */
void cSharedLoginMan::requestReadAccount()
{
    *(int*)this = 2;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", requestSaveAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Requests a save of the account: sets the shared-login manager's state word to 6.
 *
 * cSharedLoginMan_update then runs cSharedLoginMan::startSaveAccount.
 */
void cSharedLoginMan::requestSaveAccount()
{
    *(int*)this = 6;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", requestCreateAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Requests creating the account save: sets the shared-login manager's state word to 10.
 *
 * cFEStateNetAccountMem::setStep uses it once the card has at least 17 KB free; cSharedLoginMan_update then runs cSharedLoginMan::startCreateAccount.
 */
void cSharedLoginMan::requestCreateAccount()
{
    *(int*)this = 10;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", requestDeleteAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Requests the account operation run by startDeleteAccount: sets mState to kLogin_DeleteRequested.
 *
 * cFEStateNetAccountMem::setStep uses it in its delete-account step ("kT_MEMDeletingPS2") and in step 26.
 */
void cSharedLoginMan::requestDeleteAccount()
{
    mState = kLogin_DeleteRequested;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", requestFormat__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Requests a card format: sets the shared-login manager's state word to 18.
 *
 * cFEStateNetAccountMem::setStep uses it in its "formatting" step; cSharedLoginMan_update then formats the card.
 */
void cSharedLoginMan::requestFormat()
{
    *(int*)this = 18;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", startSaveAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Starts saving the account to the card: the shared-login manager's step for state 6.
 *
 * Clears the result word (+0x4) and sharedlogin_cardCheckedFlag, starts slogin_startSaveAccount(AccountData) (which copies the user name and
 * password from the buffer into the library session) and sets the state word to 7.
 */
void cSharedLoginMan::startSaveAccount()
{
    mError = 0;
    sharedlogin_cardCheckedFlag = 0;
    slogin_startSaveAccount((char*)(&AccountData));
    *(int*)this = 7;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", startCreateAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
extern "C" int slogin_startCreateAccount(void* a, void* b);

/**
 * Starts creating the account save: the shared-login manager's step for state 10.
 *
 * Clears the result word (+0x4) and sharedlogin_cardCheckedFlag, starts slogin_startCreateAccount(sharedlogin_accountIconData, AccountData) (which also copies the
 * user name and password from the buffer) and sets the state word to 11.
 */
void cSharedLoginMan::startCreateAccount()
{
    mError = 0;
    sharedlogin_cardCheckedFlag = 0;
    slogin_startCreateAccount(sharedlogin_accountIconData, &AccountData);
    *(int*)this = 11;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", startDeleteAccount__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Starts the network-account library's operation 3 (slogin_startDeleteAccount): the shared-login manager's step for state 14.
 *
 * Clears the result word (+0x4) and sharedlogin_cardCheckedFlag and sets the state word to 15.
 */
void cSharedLoginMan::startDeleteAccount()
{
    mError = 0;
    sharedlogin_cardCheckedFlag = 0;
    slogin_startDeleteAccount();
    mState = kLogin_Deleting;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", startFormat__15cSharedLoginMan);
#ifdef SKIP_ASM
/**
 * Prepares a card format: the shared-login manager's step for state 18.
 *
 * Clears the result word (+0x4) and sharedlogin_cardCheckedFlag and sets the state word to 19, where cSharedLoginMan_update formats the card.
 */
void cSharedLoginMan::startFormat()
{
    mError = 0;
    sharedlogin_cardCheckedFlag = 0;
    *(int*)this = 19;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_setAccountName);
#ifdef SKIP_ASM
/**
 * Copies a user name into the account buffer AccountData (17 bytes, cleared first; no length check on the copy).
 *
 * cFEStateNetAccountMem::copyToAccountData passes the account screen's mszUserName.
 *
 * @param name  the user name
 */
extern "C" void sharedlogin_setAccountName(const char* name)
{
    MEM_fill(AccountData.strAccountName, 0, sizeof(AccountData.strAccountName));
    strcpy(AccountData.strAccountName, name);
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_setAccountPassword);
#ifdef SKIP_ASM
/**
 * Copies a password into the account record's password field AccountData.strAccountPassword (17 bytes, cleared
 * first; no length check).
 *
 * cFEStateNetAccountMem::copyToAccountData passes the account screen's mszPassword.
 *
 * @param name  the password
 */
extern "C" void sharedlogin_setAccountPassword(const char* name)
{
    MEM_fill(AccountData.strAccountPassword, 0, sizeof(AccountData.strAccountPassword));
    strcpy(AccountData.strAccountPassword, name);
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardGetDir);
#ifdef SKIP_ASM
extern "C" int mcReq_getPortSlot(int code, void* out);

/**
 * Memory-card callback 0 of the network-account library: starts a directory search on the card.
 *
 * Decodes @p code into a port/slot pair (mcReq_getPortSlot; the result is not used), clears the 0x40-byte name buffer
 * sharedlogin_dirEntryName and starts a sceMcGetDir with @p pattern as the pattern (cPS2MemCard::startListDir on the card sharedlogin_memCard). Sets the
 * card operation sharedlogin_cardOp to 2; sharedlogin_cardPollStatus then looks for a matching entry. Entry 0 of sharedlogin_cardCallbackTable.
 *
 * @param pattern   the directory pattern
 * @param code  the library's card unit code
 */
extern "C" void sharedlogin_cardGetDir(void* pattern, int code)
{
    unsigned char portSlot[2];
    mcReq_getPortSlot(code, portSlot);
    MEM_fill(sharedlogin_dirEntryName, 0, 0x40);
    sharedlogin_memCard->startListDir((const char*)pattern);
    sharedlogin_cardOp = 2;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardGetFreeSpace);
#ifdef SKIP_ASM
/**
 * Memory-card callback 1 of the network-account library: asks for the card's free space.
 *
 * Decodes @p code (mcReq_getPortSlot) and sets the card operation sharedlogin_cardOp to 9; sharedlogin_cardPollStatus then reports the free
 * space in bytes. Entry 1 of sharedlogin_cardCallbackTable.
 *
 * @param code  the library's card unit code
 */
extern "C" void sharedlogin_cardGetFreeSpace(int code)
{
    unsigned char portSlot[2];
    mcReq_getPortSlot(code, portSlot);
    sharedlogin_cardOp = 9;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", func_00266038);
#ifdef SKIP_ASM
/**
 * Memory-card callback 2 of the network-account library: sets up a query that sharedlogin_cardPollStatus answers with 0x800.
 *
 * Decodes @p code (mcReq_getPortSlot) and sets the card operation sharedlogin_cardOp to 10. Entry 2 of sharedlogin_cardCallbackTable.
 *
 * @param code  the library's card unit code
 */
extern "C" void func_00266038(int code)
{
    unsigned char portSlot[2];
    mcReq_getPortSlot(code, portSlot);
    sharedlogin_cardOp = 10;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardCheckPort);
#ifdef SKIP_ASM
void cPS2MemCard_selectDevice(void* self, int a1) __asm__("selectDevice__11cPS2MemCardi");

/**
 * Memory-card callback 3 of the network-account library: starts checking the card in a port.
 *
 * Decodes @p code into a port/slot pair (mcReq_getPortSlot), stores the port in MemCardDevice, sets the retry count
 * sharedlogin_cardCheckRetryCount to 9, starts a card check on that port (cPS2MemCard::selectDevice: sceMcGetInfo) and sets the card operation
 * sharedlogin_cardOp to 1. sharedlogin_cardPollStatus repeats the check until the retries run out. Entry 3 of sharedlogin_cardCallbackTable.
 *
 * @param code  the library's card unit code (port in the high bits, slot in the low two)
 */
extern "C" void sharedlogin_cardCheckPort(int code)
{
    unsigned char portSlot[2];
    mcReq_getPortSlot(code, portSlot);
    MemCardDevice = portSlot[0];
    sharedlogin_cardCheckRetryCount = 9;
    cPS2MemCard_selectDevice(sharedlogin_memCard, MemCardDevice);
    sharedlogin_cardOp = 1;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", func_002660A0);
#ifdef SKIP_ASM
/**
 * Memory-card callback 4 of the network-account library: does no card work and reports success.
 *
 * Decodes @p code (mcReq_getPortSlot) and sets the card operation sharedlogin_cardOp to 3, which sharedlogin_cardPollStatus reports as done at
 * once. Entry 4 of sharedlogin_cardCallbackTable.
 *
 * @param code  the library's card unit code
 */
extern "C" void func_002660A0(int code)
{
    unsigned char portSlot[2];
    mcReq_getPortSlot(code, portSlot);
    sharedlogin_cardOp = 0x3;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardOpenFile);
#ifdef SKIP_ASM
/**
 * Memory-card callback 5 of the network-account library: opens a file on the card.
 *
 * Decodes @p code (mcReq_getPortSlot), joins @p dirName and @p fileName with "%s/%s" into an 80-byte stack buffer (no
 * length check), starts a sceMcOpen of it with mode @p openMode (cPS2MemCard::startOpenFile) and sets the card operation sharedlogin_cardOp
 * to 4. Entry 5 of sharedlogin_cardCallbackTable.
 *
 * @param dirName    the directory name
 * @param fileName    the file name
 * @param code  the library's card unit code
 * @param openMode    the open mode passed to sceMcOpen
 */
extern "C" void sharedlogin_cardOpenFile(const char* dirName, const char* fileName, int code, int openMode)
{
    unsigned char portSlot[2];
    char buf[80];
    mcReq_getPortSlot(code, portSlot);
    sprintf(buf, "%s/%s", dirName, fileName);
    sharedlogin_memCard->startOpenFile(buf, openMode);
    sharedlogin_cardOp = 4;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardCloseFile);
#ifdef SKIP_ASM
void cPS2MemCard_startCloseFile(void* obj) __asm__("startCloseFile__11cPS2MemCard");

/**
 * Memory-card callback 6 of the network-account library: closes the open card file (cPS2MemCard::startCloseFile, sceMcClose).
 *
 * Sets the card operation sharedlogin_cardOp to 8. Entry 6 of sharedlogin_cardCallbackTable.
 */
extern "C" void sharedlogin_cardCloseFile(void)
{
    cPS2MemCard_startCloseFile(sharedlogin_memCard);
    sharedlogin_cardOp = 8;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardMakeDir);
#ifdef SKIP_ASM
/**
 * Memory-card callback 7 of the network-account library: creates a directory on the card.
 *
 * Decodes @p code (mcReq_getPortSlot), copies @p name into an 80-byte stack buffer (no length check), starts a sceMcMkdir
 * of it (cPS2MemCard::startMakeDir, which also stores @p requestValue in the card's unk_020) and sets the card operation sharedlogin_cardOp
 * to 11. Entry 7 of sharedlogin_cardCallbackTable.
 *
 * @param name  the directory name
 * @param requestValue    value stored with the request (the card's unk_020)
 * @param code  the library's card unit code
 */
extern "C" void sharedlogin_cardMakeDir(const char* name, int requestValue, int code)
{
    unsigned char portSlot[2];
    char buf[80];
    mcReq_getPortSlot(code, portSlot);
    strcpy(buf, name);
    sharedlogin_memCard->startMakeDir(buf, requestValue);
    sharedlogin_cardOp = 11;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardDeleteFile);
#ifdef SKIP_ASM
/**
 * Memory-card callback 8 of the network-account library: deletes a file on the card.
 *
 * Decodes @p code (mcReq_getPortSlot), joins @p dirName and @p fileName with "%s/%s" into an 80-byte stack buffer (no
 * length check), starts a sceMcDelete of it (cPS2MemCard::startDeletePath) and sets the card operation sharedlogin_cardOp to 12. Entry 8 of
 * sharedlogin_cardCallbackTable.
 *
 * @param dirName    the directory name
 * @param fileName    the file name
 * @param code  the library's card unit code
 */
extern "C" void sharedlogin_cardDeleteFile(const char* dirName, const char* fileName, int code)
{
    unsigned char portSlot[2];
    char buf[80];
    mcReq_getPortSlot(code, portSlot);
    sprintf(buf, "%s/%s", dirName, fileName);
    sharedlogin_memCard->startDeletePath(buf);
    sharedlogin_cardOp = 0xC;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardDeleteDir);
#ifdef SKIP_ASM
/**
 * Memory-card callback 9 of the network-account library: deletes a directory on the card.
 *
 * Decodes @p code (mcReq_getPortSlot), copies @p name into an 80-byte stack buffer (no length check), starts a sceMcDelete
 * of it (cPS2MemCard::startDeletePath) and sets the card operation sharedlogin_cardOp to 13. Entry 9 of sharedlogin_cardCallbackTable.
 *
 * @param name  the directory name
 * @param code  the library's card unit code
 */
extern "C" void sharedlogin_cardDeleteDir(const char* name, int code)
{
    unsigned char portSlot[2];
    char buf[80];
    mcReq_getPortSlot(code, portSlot);
    strcpy(buf, name);
    sharedlogin_memCard->startDeletePath(buf);
    sharedlogin_cardOp = 13;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardReadFile);
#ifdef SKIP_ASM
void cPS2MemCard_startReadFile(void* obj, int a1, int a2) __asm__("startReadFile__11cPS2MemCardii");

/**
 * Memory-card callback 10 of the network-account library: reads from the open card file.
 *
 * Starts a sceMcRead into @p dest of @p byteCount bytes (cPS2MemCard::startReadFile) and sets the card operation sharedlogin_cardOp to 6;
 * sharedlogin_cardPollStatus reports the libmc result (bytes read). Entry 10 of sharedlogin_cardCallbackTable.
 *
 * @param fileHandle  not read (the library's file handle)
 * @param dest  the destination buffer
 * @param byteCount  the number of bytes to read
 */
extern "C" void sharedlogin_cardReadFile(int fileHandle, int dest, int byteCount)
{
    cPS2MemCard_startReadFile(sharedlogin_memCard, dest, byteCount);
    sharedlogin_cardOp = 6;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardWriteFile);
#ifdef SKIP_ASM
void cPS2MemCard_startWriteFile(void* obj, int a1, int a2) __asm__("startWriteFile__11cPS2MemCardii");

/**
 * Memory-card callback 11 of the network-account library: writes to the open card file.
 *
 * Starts a sceMcWrite from @p source of @p byteCount bytes (cPS2MemCard::startWriteFile) and sets the card operation sharedlogin_cardOp to
 * 14; sharedlogin_cardPollStatus reports the libmc result (bytes written). Entry 11 of sharedlogin_cardCallbackTable.
 *
 * @param fileHandle  not read (the library's file handle)
 * @param source  the source buffer
 * @param byteCount  the number of bytes to write
 */
extern "C" void sharedlogin_cardWriteFile(int fileHandle, int source, int byteCount)
{
    cPS2MemCard_startWriteFile(sharedlogin_memCard, source, byteCount);
    sharedlogin_cardOp = 0xE;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardSeekFile);
#ifdef SKIP_ASM
void cPS2MemCard_startSeekFile(void* obj, int a1, int a2) __asm__("startSeekFile__11cPS2MemCardii");

/**
 * Memory-card callback 12 of the network-account library: seeks in the open card file.
 *
 * Starts a sceMcSeek to @p offset (cPS2MemCard::startSeekFile) and sets the card operation sharedlogin_cardOp to 5. The origin passed on is
 * 1 when @p origin is 1 and 0 otherwise. Quirk: an origin of 2 (from the end) becomes 0 (from the start). Entry 12 of
 * sharedlogin_cardCallbackTable.
 *
 * @param fileHandle  not read (the library's file handle)
 * @param offset  the seek offset
 * @param origin  the seek origin (0 start, 1 current)
 */
extern "C" void sharedlogin_cardSeekFile(int fileHandle, int offset, int origin)
{
    int mcOrigin = 0;
    if (origin != 0) {
        mcOrigin = (origin == 1);
    }
    cPS2MemCard_startSeekFile(sharedlogin_memCard, offset, mcOrigin);
    sharedlogin_cardOp = 5;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardFlushFile);
#ifdef SKIP_ASM
void cPS2MemCard_startFlushFile(void* obj) __asm__("startFlushFile__11cPS2MemCard");

/**
 * Memory-card callback 13 of the network-account library: flushes the open card file (cPS2MemCard::startFlushFile, sceMcFlush).
 *
 * Sets the card operation sharedlogin_cardOp to 7. Entry 13 of sharedlogin_cardCallbackTable.
 */
extern "C" void sharedlogin_cardFlushFile(void)
{
    cPS2MemCard_startFlushFile(sharedlogin_memCard);
    sharedlogin_cardOp = 7;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", func_00266348);
#ifdef SKIP_ASM
/**
 * Memory-card callback 14 of the network-account library: does no card work, setting the card operation sharedlogin_cardOp to
 * 15, which sharedlogin_cardPollStatus reports as done at once.
 */
extern "C" void func_00266348(void)
{
    sharedlogin_cardOp = 0xF;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardPollStatus);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Memory-card callback 15 of the network-account library: polls the card operation started by the other callbacks.
 *
 * Operations 3, 15 and 16 report done (status 2) at once, operation 10 reports done with 0x800. Otherwise, while the
 * card sharedlogin_memCard is busy (slot 11) the status is 1; when it is idle the status is 2, and a card error
 * (cPS2MemCard::GetLastError for the current port) is returned through sharedlogin_cardMapError. Per operation sharedlogin_cardOp: 1
 * re-runs the card check while the retry count sharedlogin_cardCheckRetryCount lasts (status stays 1), then sets sharedlogin_cardCheckedFlag; 2 copies each
 * directory entry (mNumDirTable at +0x54, cPS2MemCard::getDirEntryName) into sharedlogin_dirEntryName and reports 1 for the first one mcReq_filterDirEntry
 * accepts; 5, 6 and 14 report the last libmc result cPS2MemCard::mcResult; 9 reports the free space (slot 20) times
 * 1024.
 *
 * @param status  receives 1 while busy, 2 when finished
 * @param out     receives the operation's result (0 when there is none)
 * @return 0, or the library error sharedlogin_cardMapError() maps a card error to
 */
// Polls the current DirtySock operation: *status is 1 while busy, 2 when finished; *out receives the result.
extern "C" int sharedlogin_cardPollStatus(int* status, int* out)
{
    *out = 0;
    switch (sharedlogin_cardOp) {
    case 3:
    case 15:
    case 16:
        *status = 2;
        return 0;
    case 10:
        *status = 2;
        *out = 0x800;
        return 0;
    }
    if (((cMemCard*)sharedlogin_memCard)->IsBusy()) {
        *status = 1;
        return 0;
    }
    *status = 2;
    if (sharedlogin_memCard->GetLastError(sharedlogin_memCard->mDevice)) {
        return sharedlogin_cardMapError(sharedlogin_memCard->GetLastError(sharedlogin_memCard->mDevice));
    }
    switch (sharedlogin_cardOp) {
    case 0:
        break;
    case 1:
        if (sharedlogin_cardCheckRetryCount > 0) {
            *status = 1;
            sharedlogin_cardCheckRetryCount--;
            sharedlogin_memCard->selectDevice(MemCardDevice);
            return 0;
        }
        sharedlogin_cardCheckedFlag = 1;
        break;
    case 2:
        if (sharedlogin_memCard->mNumDirTable <= 0) {
            *out = 0;
            break;
        }
        for (int i = 0; i < sharedlogin_memCard->mNumDirTable; i++) {
            sharedlogin_memCard->getDirEntryName(i, sharedlogin_dirEntryName);
            if (mcReq_filterDirEntry(sharedlogin_dirEntryName)) {
                *out = 1;
                return 0;
            }
        }
        *out = 0;
        break;
    case 5:
        *out = cPS2MemCard::mcResult;
        break;
    case 6:
        *out = cPS2MemCard::mcResult;
        break;
    case 14:
        *out = cPS2MemCard::mcResult;
        break;
    case 9:
        *out = ((cMemCard*)sharedlogin_memCard)->GetFreeSpace() << 10;
        break;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardGetFoundName);
#ifdef SKIP_ASM
/**
 * Memory-card callback 16 of the network-account library: copies the name found by the directory search.
 *
 * Copies sharedlogin_dirEntryName (the entry sharedlogin_cardPollStatus accepted) into @p dst and sets the card operation sharedlogin_cardOp to 16. Entry
 * 16 of sharedlogin_cardCallbackTable.
 *
 * @param dst  receives the file name
 */
extern "C" void sharedlogin_cardGetFoundName(char* dst)
{
    strcpy(dst, sharedlogin_dirEntryName);
    sharedlogin_cardOp = 0x10;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", sharedlogin_cardMapError);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Maps a memory-card error to a network-account library error code for the current card operation sharedlogin_cardOp.
 *
 * -2 gives 9 and -4 gives 4 for the search (2), open (4), seek (5), read (6), flush (7), close (8), write (14) and the
 * deletes (12, 13); -3, -5, -7 and -8 give 13 where open, seek, read and write list them, except that -3 gives 14 for
 * seek, write and mkdir (11); mkdir maps -2 to 9 and -4 to 8; the deletes map -5 and -6 to 5 and 6; the free-space
 * query (9) maps -2 to 17; close gives 17 for any other code. Anything unlisted, and every code during the card check
 * (1), gives 3.
 *
 * @param err  the card error (cPS2MemCard GetLastError result, negative)
 * @return the library error code
 */
// Maps a network error code to a front-end message id depending on the current connection stage.
extern "C" int sharedlogin_cardMapError(int err)
{
    switch (sharedlogin_cardOp) {
    case 1:
        break;
    case 2:
        switch (err) {
        case -2: return 9;
        case -4: return 4;
        }
        break;
    case 9:
        switch (err) {
        case -2: return 17;
        }
        break;
    case 4:
        switch (err) {
        case -2: return 9;
        case -3: return 13;
        case -4: return 4;
        case -5: return 13;
        case -7: return 13;
        }
        break;
    case 8:
        switch (err) {
        case -2: return 9;
        case -4: return 4;
        }
        return 17;
    case 5:
        switch (err) {
        case -2: return 9;
        case -3: return 0xE;
        case -4: return 4;
        case -5: return 13;
        case -8: return 13;
        }
        break;
    case 7:
        switch (err) {
        case -2: return 9;
        case -4: return 4;
        }
        break;
    case 6:
        switch (err) {
        case -2: return 9;
        case -4: return 4;
        case -5: return 13;
        }
        break;
    case 14:
        switch (err) {
        case -2: return 9;
        case -3: return 0xE;
        case -4: return 4;
        case -5: return 13;
        case -8: return 13;
        }
        break;
    case 11:
        switch (err) {
        case -2: return 9;
        case -3: return 0xE;
        case -4: return 8;
        }
        break;
    case 12:
    case 13:
        switch (err) {
        case -2: return 9;
        case -4: return 4;
        case -5: return 5;
        case -6: return 6;
        }
        break;
    }
    return 3;
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", TibExtMemAlloc);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Allocates memory for the DirtySock libraries, adding 0x400 bytes of slack.
 *
 * Uses operator new with the tag "TibExtMemAlloc" and flags 0x20000000, or 0x23000000 when @p uAlign is
 * TIBMEM_ALIGN32. The network-account and lobby code in sharedlogin/ and dirtysock/ call it as their allocator
 * (slogin_createSession, mcReq_open, crcIface_start, saveRec_open, saveRec_allocBuffer).
 *
 * @param size  the number of bytes wanted
 * @param uAlign  the alignment (TIBMEM_ALIGN4 or TIBMEM_ALIGN32); TIBMEM_ALIGN32 selects the other heap flags
 * @return the new block
 */
extern "C" void* TibExtMemAlloc(void* self, int size, int uAlign)
{
    int flags = 0x20000000;
    if (uAlign == TIBMEM_ALIGN32) {
        flags = 0x23000000;
    }
    return operator_new(size + 0x400, "TibExtMemAlloc", flags, 0);
}
#endif

//100%
INCLUDE_ASM("online/sharedloginman", TibExtMemFree);
#ifdef SKIP_ASM
/**
 * Frees a block from TibExtMemAlloc with cMemMan_free; a null pointer is ignored.
 *
 * @param ptr  the block, or 0
 */
extern "C" void TibExtMemFree(void* self, void* ptr)
{
    if (ptr != 0) {
        cMemMan_free(ptr);
    }
}
#endif
