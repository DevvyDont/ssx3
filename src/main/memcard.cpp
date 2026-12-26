#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "render/ps2graphicsman.h"
#include "movie/mcoverlaymanager.h"
#include "main/ssxapp.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "placementnew.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintsavefile.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "util/bxps2memcard.h"

//99.53%
INCLUDE_ASM("main/memcard", cMCOverlayManager_getManager__Fv);
#ifdef SKIP_ASM
/**
 * Returns the memory-card overlay manager, creating it on first use.
 *
 * The single instance (0x74C bytes, allocated as "MCManager") is kept in cMCOverlayManager::instance.
 *
 * @return the cMCOverlayManager instance
 */
cMCOverlayManager* cMCOverlayManager_getManager()
{
    if (cMCOverlayManager::instance == 0) {
        void* mem = cMemMan_alloc(1868, "MCManager", 0, 0);
        cMCOverlayManager::instance = (cMCOverlayManager*)__17cMCOverlayManager((cMCOverlayManager*)mem);
    }
    return cMCOverlayManager::instance;
}
#endif

//100%
INCLUDE_ASM("main/memcard", hasManager__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether the memory-card overlay manager has been created (cMCOverlayManager::instance is set).
 *
 * @return 1 when the instance exists, else 0
 */
bool cMCOverlayManager::hasManager() {
    return cMCOverlayManager::instance != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", purge__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Destroys the memory card overlay manager singleton.
 *
 * Deletes cMCOverlayManager::instance and sets it to null.
 */
void cMCOverlayManager::purge()
{
    delete (cMCOverlayManager*)cMCOverlayManager::instance;
    cMCOverlayManager::instance = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isManagerDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether the memory card manager has finished its operation: mState (+0x130) is 1 (On Tour kMCOverlay_Done).
 *
 * @return 1 when done, otherwise 0
 */
bool cMCOverlayManager::isManagerDone()
{
    return mState == kMCOverlay_Done;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isManagerLoaded__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether the manager's load has finished: mState is 35 (On Tour's kMCOverlay_LoadDone).
 *
 * @return 1 when loaded, else 0
 */
bool cMCOverlayManager::isManagerLoaded()
{
    return (mState) == kMCOverlay_LoadDone;
}
#endif
//100%
INCLUDE_ASM("main/memcard", isManagerSaved__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Returns mSaved, set when the manager's last save completed.
 *
 * @return mSaved
 */
int cMCOverlayManager::isManagerSaved()
{
    return (mSaved);
}
#endif
//100%
INCLUDE_ASM("main/memcard", isSaveInProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether a memory-card write is in progress (cMCOverlayManager::mSaveInProgress is set).
 *
 * @return 1 while saving, else 0
 */
bool cMCOverlayManager::isSaveInProgress() {
    return cMCOverlayManager::mSaveInProgress != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", hasCardStatusCriticalError__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether the last card state has an error other than the non-critical ones.
 *
 * Masks bit 0x4 (card full) and bits 0x1E0 out of mCurrDeviceStateLast (+0x43C) and tests what is left.
 *
 * @return 1 when another bit is set, otherwise 0
 */
bool cMCOverlayManager::hasCardStatusCriticalError()
{
    // masks applied as separate statements; folding them into one
    // expression collapses the two `and` instructions into one
    int stateTest = mCurrDeviceStateLast;
    stateTest &= -5;
    stateTest &= -481;
    return stateTest != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", readSetFileType__17cMCOverlayManager11tMCFileType);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.
extern "C" void sprintf1_v(void* dst, void* fmt, ...) __asm__("sprintf1");


/**
 * Prepares a memory-card read of file type @p mode (tMCFileType: replay, profile or settings).
 *
 * Stores mFileType, switches to the device-select action (kMCOVAction_DeviceSelect), sets mSaveProfileID to -1
 * and mSave to 0, sets mMaxFiles (4 replays, 6 profiles, 1 settings file) and the card's data size (mpMemCard slot 19:
 * 0x80000 for replays, else cBESaveInterface::getSaveProfileSize / cBESaveInterface::getSaveGameSize), then writes the
 * search pattern "<product code>-<type>*" (cMCOverlayManager::getProductCode, cMCOverlayManager::getFileName) into mMatch.
 *
 * @param mode  the file type
 */
void cMCOverlayManager::readSetFileType(tMCFileType mode)
{
    unsigned short desc[0x100];
    unsigned short name[0x100];
    char fmt[0x200];
    mFileType = mode;
    SetAction(kMCOVAction_DeviceSelect);
    mSaveProfileID = -1;
    mSave = 0;
    int fileType = mFileType;
    if (fileType == kMCFileType_Replay) {
        mMaxFiles = 4;
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(0x80000);
    } else if (fileType == kMCFileType_Profile) {
        mMaxFiles = 6;
        cBE::getBE()->getInterface(5);
        int fileSize = cBESaveInterface::getSaveProfileSize();
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(fileSize);
    } else {
        mMaxFiles = 1;
        cBE::getBE()->getInterface(5);
        int fileSize = cBESaveInterface::getSaveGameSize();
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(fileSize);
    }
    strcpy3((unsigned short*)fmt, "%s-%s*");
    cMCOverlayManager::getProductCode(desc, 0x200);
    getFileName(mFileType, name, 0x100);
    sprintf1_v(&mMatch[0], fmt, desc, name);
}
#endif

//100%
INCLUDE_ASM("main/memcard", readFile__17cMCOverlayManageriPci);
#ifdef SKIP_ASM
/**
 * Starts reading a save file from the memory card.
 *
 * Calls virtual slot 29 of the memory card object (+0x434) with the three arguments and stores @p size at +0xE8.
 *
 * @param file  which file
 * @param data  destination buffer
 * @param size  bytes to read
 */
void cMCOverlayManager::readFile(int file, char* data, int size)
{
    cMemCard* obj = mpMemCard;
    obj->StartFileSlotRead(file, (int)data, size);
    mLoadedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", readClose__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Closes the current card read: calls mpMemCard's vtable slot 32 (On Tour's cMemCard::SetReadClose by declaration
 * order).
 */
void cMCOverlayManager::readClose()
{
    cMemCard* obj = mpMemCard;
    obj->SetReadClose();
}
#endif

//100%
INCLUDE_ASM("main/memcard", readSetSize__17cMCOverlayManageri);
#ifdef SKIP_ASM
// PORT: the unit declares cMCOverlayManager::readSetSize(void* self), but the body takes a
// second argument (callers pass it in $5); the real body is bound by asm label.

/**
 * Sets the size of the file to read or write: passes @p size to mpMemCard's slot 19 (SetDataSize by On Tour's cMemCard
 * order) and stores it in mSize.
 *
 * @param size  the file's data size
 */
void cMCOverlayManager::readSetSize(int size)
{
    cMemCard* obj = mpMemCard;
    obj->SetDataSize(size);
    mSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", writeSetFileType__17cMCOverlayManager11tMCFileTypei);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.


/**
 * Prepares a memory-card write of file type @p mode for profile @p profileId.
 *
 * As cMCOverlayManager::readSetFileType, but sets mSave to 1 and mSaveProfileID to @p profileId: stores mFileType, switches to the
 * device-select action, sets mMaxFiles and the card's data size by type and builds mMatch.
 *
 * @param mode  the file type (tMCFileType)
 * @param profileId  the profile to save, or -1
 */
void cMCOverlayManager::writeSetFileType(tMCFileType mode, int profileId)
{
    unsigned short desc[0x100];
    unsigned short name[0x100];
    char fmt[0x200];
    mFileType = mode;
    SetAction(kMCOVAction_DeviceSelect);
    mSaveProfileID = profileId;
    mSave = 1;
    int fileType = mFileType;
    if (fileType == kMCFileType_Replay) {
        mMaxFiles = 4;
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(0x80000);
    } else if (fileType == kMCFileType_Profile) {
        mMaxFiles = 6;
        cBE::getBE()->getInterface(5);
        int fileSize = cBESaveInterface::getSaveProfileSize();
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(fileSize);
    } else {
        mMaxFiles = 1;
        cBE::getBE()->getInterface(5);
        int fileSize = cBESaveInterface::getSaveGameSize();
        cMemCard* memCard = mpMemCard;
        memCard->SetDataSize(fileSize);
    }
    strcpy3((unsigned short*)fmt, "%s-%s*");
    cMCOverlayManager::getProductCode(desc, 0x200);
    getFileName(mFileType, name, 0x100);
    sprintf1_v(&mMatch[0], fmt, desc, name);
}
#endif

//100%
INCLUDE_ASM("main/memcard", writeClose__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Closes the current card write when one was started (mWriteInProgress): calls mpMemCard's slot 43 (SetWriteClose by On
 * Tour's cMemCard order).
 */
void cMCOverlayManager::writeClose()
{
    if (mWriteInProgress != 0) {
        cMemCard* obj = mpMemCard;
        obj->SetWriteClose();
    }
}
#endif

//99.29%
INCLUDE_ASM("main/memcard", writeSetSize__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Sets the size of the file to write: forwards to cMCOverlayManager::readSetSize.
 *
 * @param size  the file size in bytes
 */
void cMCOverlayManager::writeSetSize(int size)
{
    readSetSize(size);
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetTitleString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.
extern "C" void* strcpy1(void* dst, void* src);


/**
 * Writes the title of file slot @p n, as a 16-bit string, into @p dst.
 *
 * For replays (kMCFileType_Replay) and profiles (kMCFileType_Profile) prints "<type name> <n + 1>" (str_pct_spct_d_b
 * widened, the type name from cMCOverlayManager::getFileName); for settings (kMCFileType_Settings) copies the localised
 * "kT_OVGameOptions" text (FELocale slot 4 with its hash).
 *
 * @param n  the file slot
 * @param dst  16-bit destination buffer
 */
void cMCOverlayManager::GetTitleString(int n, char* dst)
{
    unsigned short name[0x80];
    char fmt[0x200];
    switch (mFileType) {
    case kMCFileType_Replay:
        strcpy3((unsigned short*)fmt, "%s%d");
        getFileName(mFileType, name, 0x80);
        sprintf1_v(dst, fmt, name, n + 1);
        break;
    case kMCFileType_Settings: {
        cFELocale* loc = SSXApp->FELocale;
        strcpy1(dst, loc->getStringByHash(GetHashValue32("kT_OVGameOptions")));
        break;
    }
    case kMCFileType_Profile:
        strcpy3((unsigned short*)fmt, "%s%d");
        getFileName(mFileType, name, 0x80);
        sprintf1_v(dst, fmt, name, n + 1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", setTitleString__17cMCOverlayManageri);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.
extern char str_SSX_3_pct_s[];



/**
 * Builds the save-file title for a file slot and hands it to the memory card.
 *
 * The title depends on mFileType: type 0 formats the localized kT_MEMFileNameReplay text with @p n, type 1
 * uses
 * the profile name of mSaveProfileID, others use kT_OVGameOptions, each inside "SSX 3 %s". The result goes to
 * the
 * card object (vtable slot 45) and into mActiveTitleString.
 *
 * @param n  file slot number (On Tour calls it file)
 */
void cMCOverlayManager::setTitleString(int n)
{
    unsigned short out[0x100];
    char title[0x200];
    char fmt[0x200];
    char name[0x200];
    GetTitleString(n, title);
    strcpy3((unsigned short*)fmt, str_SSX_3_pct_s);
    switch (mFileType) {
    case kMCFileType_Replay: {
        cFELocale* loc = SSXApp->FELocale;
        sprintf1_v(title, fmt, loc->getStringByHash(GetHashValue32("kT_MEMFileNameReplay")));
        sprintf1_v(out, title, n);
        break;
    }
    case kMCFileType_Profile: {
        cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        strcpy3((unsigned short*)name, iface->getPlayerName(mSaveProfileID));
        sprintf1_v(out, fmt, name);
        break;
    }
    default: {
        cFELocale* loc = SSXApp->FELocale;
        strcpy1(title, loc->getStringByHash(GetHashValue32("kT_OVGameOptions")));
        sprintf1_v(out, fmt, title);
        break;
    }
    }
    mpMemCard->SetTitleString(out);
    strcpy1(mActiveTitleString, out);
}
#endif

//100%
INCLUDE_ASM("main/memcard", SetState__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Enters a memory-card overlay state: stores it in mState and runs the state's set-up.
 *
 * Most states call the front end's callback of the same name; the wait states set mDisplayWaitTicks and restart the
 * flash (mFlash 1.0, mFlashStep 1/60); the card states start the card operation (CheckDevice, GetDir1 on mMatch,
 * Format, DeleteFileSlot, CreateFileSlot1 on the "<product>-<name><nnnn>" file name built in mFileName) and set
 * mSaveInProgress while it runs. kMCOverlay_InitCardsCheckDone, kMCOverlay_InitFileCheckDone and
 * a busy kMCOverlay_InitFileCheck (which moves on to kMCOverlay_InitFileCheckWait) return without storing mState.
 *
 * @param state  the new state (tMCOverlayManagerState)
 */
void cMCOverlayManager::SetState(int state)
{
    unsigned short name[0x100];
    unsigned short code[0x100];
    unsigned short fmt[0x100];
    switch (state) {
    case kMCOverlay_Done:
        mSaveInProgress = 0;
        SetAction(kMCOVAction_DeviceSelect);
        mFormatPressedBuffered = 0;
        mSaveProfileID = -1;
        mSave = 0;
        mDelete = 0;
        break;
    case kMCOverlay_InitCardsCheck:
        mCardChanged = 0;
        checkDevice(mSelectedDevice);
        mCheckCard = 1;
        break;
    case kMCOverlay_InitCardsCheckDone:
        mCurrCheckDevice = mSelectedDevice;
        GatherDeviceInfo();
        if (!mpMemCard->IsAvailable1()) {
            mDevices[mCurrCheckDevice].bPluggedIn = 0;
        }
        callbackCardsChecked();
        return;
    case kMCOverlay_InitFileCheck:
        mCardChanged = 0;
        if (mpMemCard->IsBusy()) {
            SetState(kMCOverlay_InitFileCheckWait);
            return;
        }
        mpMemCard->GetDir1(mMatch);
        break;
    case kMCOverlay_InitFileCheckDone:
        callbackFileChecked();
        return;
    case kMCOverlay_CheckCardsWait:
        mDisplayWaitTicks = 90;
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        break;
    case kMCOverlay_CheckCards:
        if (mpMemCard->IsBusy() == 0 && mCheckCard == 0) {
            mpMemCard->CheckDevice(mSelectedDevice);
            mCheckCard = 1;
        }
        break;
    case kMCOverlay_DeleteConfirm:
        mDelete = 1;
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        callbackConfirmDelete();
        break;
    case kMCOverlay_ReadingCard:
        mCardChanged = 0;
        mpMemCard->GetDir1(mMatch);
        break;
    case kMCOverlay_FormatProgress:
        mSaveInProgress = 1;
        mpMemCard->Format();
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        mDisplayWaitTicks = 120;
        break;
    case kMCOverlay_PreSaveFile:
        mSaveInProgress = 1;
        setTitleString(mFileCursor);
        mProgress = 0;
        mSavedSize = 0;
        mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_LoadDone:
        mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_PreSaveFileDelete:
        mDelete = 1;
        mSaveInProgress = 1;
        mpMemCard->DeleteFileSlot(mFileCursor);
        break;
    case kMCOverlay_CreateFile:
        if (mFileType == kMCFileType_Replay) {
            getFileName(kMCFileType_Replay, name, 0x100);
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(code, 0x100);
            sprintf1_v(mFileName, fmt, code, name, mFileCursor + 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        } else if (mFileType == kMCFileType_Settings) {
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(name, 0x200);
            getFileName(kMCFileType_Settings, code, 0x200);
            sprintf1_v(mFileName, fmt, name, code, 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        } else {
            getFileName(kMCFileType_Profile, name, 0x100);
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(code, 0x100);
            sprintf1_v(mFileName, fmt, code, name, mFileCursor + 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        }
        mSaveInProgress = 1;
        mWriteInProgress = 1;
        mpMemCard->CreateFileSlot1(mFileName);
        break;
    case kMCOverlay_SaveProgress:
        mDisplayWaitTicks = 60;
        callbackWriteStart();
        break;
    case kMCOverlay_LoadStart:
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
        mProgress = 0;
        mLoadedSize = 77;
        callbackLoadStart();
        break;
    case kMCOverlay_LoadProgress:
        mDisplayWaitTicks = 60;
        callbackReadStart();
        break;
    case kMCOverlay_DeleteProgress:
        mDelete = 1;
        mSaveInProgress = 1;
        mDisplayWaitTicks = 60;
        mpMemCard->DeleteFileSlot(mFileCursor);
        break;
    case kMCOverlay_DeleteDone:
        mDelete = 0;
        mSaveInProgress = 0;
        break;
    case kMCOverlay_DeleteFailed:
        mDelete = 0;
        callbackDeleteFailed();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_SaveDone:
        mSaveInProgress = 0;
        mSaved = 1;
        mSaveProfileID = -1;
        break;
    case kMCOverlay_FormatConfirm:
        callbackConfirmFormat();
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        break;
    case kMCOverlay_FormatFailed:
        callbackConfirmFormatFail();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_OverwriteConfirm:
        callbackConfirmOverwrite();
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        break;
    case kMCOverlay_SaveFailed:
        callbackConfirmSaveFailed();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_SaveTooBig:
        callbackConfirmSaveTooBig();
        break;
    case kMCOverlay_NoFreeBlocks:
        callbackConfirmNoFreeBlocks();
        break;
    case kMCOverlay_NoCardsError:
        callbackConfirmNoCards();
        break;
    case kMCOverlay_LoadFailed:
        callbackConfirmLoadFailed();
        mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_LoadCorrupt:
        callbackFileCorrupt();
        break;
    case kMCOverlay_SaveCorrupt:
        callbackSaveFileCorrupt();
        break;
    case kMCOverlay_InitFormatConfirm:
        callbackConfirmFormat();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_InitFormatProgress:
        mSaveInProgress = 1;
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        mDisplayWaitTicks = 120;
        mpMemCard->Format();
        break;
    case kMCOverlay_InitFormatFailed:
        callbackConfirmFormatFail();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_InitFormatDone:
        callbackConfirmFormatDone();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_InitDeleteConfirm:
        callbackConfirmDelete();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_InitDeleteProgress:
        mSaveInProgress = 1;
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        mDisplayWaitTicks = 60;
        mCurrDeleteFile = 0;
        break;
    case kMCOverlay_CardInvalid:
    case kMCOverlay_CardDamaged:
        callbackConfirmInvalidCard();
        break;
    case kMCOverlay_InitDeleteFailed:
    case kMCOverlay_InitDeleteDone:
        mSaveInProgress = 0;
        break;
    case kMCOverlay_FileExists:
        callbackFileExists();
        mSaveInProgress = 0;
        break;
    case kMCOverlay_CardChanged:
        callbackCardChanged();
        mSaveInProgress = 0;
        break;
    }
    mState = state;
}
#endif

//100%
INCLUDE_ASM("main/memcard", SetAction__17cMCOverlayManager23tMCOverlayManagerAction);
#ifdef SKIP_ASM
/**
 * Switches the memory-card manager to another action, starting the display timers for kMCOVAction_DeviceSelect.
 *
 * Stores @p mode in mAction, which cMCOverlayManager::update() switches on. kMCOVAction_DeviceSelect also sets mFlash
 * to
 * 1.0, mFlashStep to 1/60 and mDisplayWaitTicks to 60; any other value only stores mAction.
 *
 * @param mode  new action (tMCOverlayManagerAction): kMCOVAction_LoadSave runs the load/save state machine,
 *              kMCOVAction_DeviceSelect the initial card and file checks
 * @return nothing meaningful; the body has no return statement
 */
void cMCOverlayManager::SetAction(tMCOverlayManagerAction mode)
{
    mAction = mode;
    switch (mode) {
    case kMCOVAction_LoadSave:
        break;
    case kMCOVAction_DeviceSelect:
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        mDisplayWaitTicks = 0x3C;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerGainState__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Creates the manager's memory card (cMemCard::CreateInstance into mpMemCard), zeroes mStackDepth and sets mFlash to
 * 1.0 and mFlashStep to 1/60.
 */
void cMCOverlayManager::ManagerGainState()
{
    cMemCard* memCard = cMemCard::CreateInstance();
//START
    mpMemCard = memCard;
    mStackDepth = 0;
    mFlash = 1.0f;
    mFlashStep = 0.01667f;
//END
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerLoseState__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Releases the memory card object when the memory card screen goes away.
 *
 * Deletes mpMemCard with cMemCard::DeleteInstance and clears it.
 */
void cMCOverlayManager::ManagerLoseState()
{
    cMemCard::DeleteInstance(mpMemCard);
    mpMemCard = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", update__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" void ManagerLoadSaveUpdate__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void managerDeviceSelectUpdate__17cMCOverlayManager(cMCOverlayManager* self);

/**
 * Runs one update of the memory-card manager for its current action.
 *
 * kMCOVAction_LoadSave calls ManagerLoadSaveUpdate__17cMCOverlayManager(); kMCOVAction_DeviceSelect calls
 * cMCOverlayManager::managerDeviceSelectUpdate(), which drives the initial card and file checks (UpdateInitCardsCheck,
 * UpdateInitFileCheck, UpdateInitFileCheckDevice) and can switch back to kMCOVAction_LoadSave. Other actions do
 * nothing.
 */
void cMCOverlayManager::update()
{
    switch (mAction) {
    case kMCOVAction_LoadSave:
        ManagerLoadSaveUpdate();
        break;
    case kMCOVAction_DeviceSelect:
        managerDeviceSelectUpdate();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", managerDeviceSelectUpdate__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" int getMaxDevicesSupported__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitCardsCheck__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFileCheckDevice__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFileCheck__17cMCOverlayManager(cMCOverlayManager* self);


static inline bool isState_23D660(cMCOverlayManager* manager, int state)
{
    return manager->mState == state;
}

/**
 * Runs the manager's device-select action for one frame (cMCOverlayManager::update calls it for
 * kMCOVAction_DeviceSelect).
 *
 * Updates the card (mpMemCard slot 3); while mCheckCard is set it waits for the card to go idle (slot 11) and then
 * clears it. Fills mMaxDevices on first use (cMCOverlayManager::getMaxDevicesSupported). Once the card is idle it
 * switches back to the load/save action (kMCOVAction_LoadSave) and, unless mState is one of the init checks
 * (kMCOverlay_InitCardsCheck .. kMCOverlay_InitFileCheckDone, kMCOverlay_InitFileCheckDevice), sets
 * kMCOverlay_CheckCards through vtable slot 1 (cMCOverlayManager::SetState). Then runs the init state handlers:
 * cMCOverlayManager::UpdateInitCardsCheck, cMCOverlayManager::UpdateInitFileCheck or
 * cMCOverlayManager::UpdateInitFileCheckDevice, for the states of the same names.
 */
void cMCOverlayManager::managerDeviceSelectUpdate()
{
    cMemCard* memCard = mpMemCard;
    memCard->Update();
    if (mCheckCard != 0) {
        memCard = mpMemCard;
        if (memCard->IsBusy() != 0) {
            return;
        }
        mCheckCard = 0;
    }
    if (mMaxDevices == kMaxDevicesUnknown) {
        mMaxDevices = getMaxDevicesSupported();
    }
    memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetAction(kMCOVAction_LoadSave);
        int ok = !(isState_23D660(this, kMCOverlay_InitCardsCheck)
                   || isState_23D660(this, kMCOverlay_InitCardsCheckDone)
                   || isState_23D660(this, kMCOverlay_InitFileCheck)
                   || isState_23D660(this, kMCOverlay_InitFileCheckDone)
                   || isState_23D660(this, kMCOverlay_InitFileCheckDevice));
        if (ok) {
            SetState(kMCOverlay_CheckCards);
        }
    }
    int st = mState;
    if (st == kMCOverlay_InitCardsCheck) {
        UpdateInitCardsCheck();
    } else if (st == kMCOverlay_InitFileCheck) {
        UpdateInitFileCheck();
    } else if (st == kMCOverlay_InitFileCheckDevice) {
        UpdateInitFileCheckDevice();
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", isLoadCardStatusErrorUnacknowledged__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells whether a card status error that matters to a load is unacknowledged: mCurrDeviceStateAck is clear and
 * mCurrDeviceStateLast has a bit set other than "full" (4) and "unformatted" (0x10).
 *
 * @return true for an unacknowledged error
 */
bool cMCOverlayManager::isLoadCardStatusErrorUnacknowledged()
{
    int deviceState = mCurrDeviceStateLast;
    deviceState &= ~4;
    deviceState &= ~0x10;
    return mCurrDeviceStateAck == 0 && deviceState != 0;
}
#endif

extern "C" void OnHighlightNextDevice__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateCardDamaged__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateFormatConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitDeleteConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadCorrupt__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadDoneWait__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateNoCardsError__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateNoFreeBlocks__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSave__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveClosing__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveCorrupt__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveTooBig__17cMCOverlayManager(cMCOverlayManager* self);

// Declared again in the block below; these first declarations give the host the retail names.
void cMCOverlayManager_UpdateCardUnusable(void* self) __asm__("UpdateCardUnusable__17cMCOverlayManager");
void cMCOverlayManager_UpdateInitFileCheckDone(void* self) __asm__("UpdateInitFileCheckDone__17cMCOverlayManager");
void cMCOverlayManager_UpdateInitCardsCheckDone(void* self) __asm__("UpdateInitCardsCheckDone__17cMCOverlayManager");

//100%
INCLUDE_ASM("main/memcard", ManagerLoadSaveUpdate__17cMCOverlayManager);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: an empty ASSERT macro (`do { } while (0)`) in the isState inline, perhaps EA's compiled-out assert but unconfirmed; plain form 99.28%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type).



// PORT: the unit declares cMCOverlayManager::GatherDeviceInfo1 as returning void*, but it returns nothing; bind the void body by asm label.
extern "C" void cMCOverlayManager_GatherDeviceInfo1_v(void* self, int i) __asm__("GatherDeviceInfo1__17cMCOverlayManageri");
extern "C" void MEM_fill(void* p, int c, int n);
extern "C" void InitiateFileCheck__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void checkDevice__17cMCOverlayManageri(cMCOverlayManager* self, int v);
extern "C" void UpdateInitFileCheckWait__17cMCOverlayManager(cMCOverlayManager* self);
void cMCOverlayManager_UpdateInitCardsCheckDone(void* self);
void cMCOverlayManager_UpdateInitFileCheckDone(void* self);
extern "C" void UpdateCheckCardsWait__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateCheckCards__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateNoCardsError__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateCardInvalid__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateReadingCard__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateFormatConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateFormatProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateFormatFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveCorrupt__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveDone__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveTooBig__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateNoFreeBlocks__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdatePreSaveFile__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdatePreSaveFileDelete__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateCreateFile__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveFile__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSave__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateSaveClosing__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadDoneWait__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadDone__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadCorrupt__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadStart__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoad__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadClosing__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateLoadFileNotFound__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteDoneWait__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteDone__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateDeleteFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateOverwriteConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFormatConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFormatProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFormatFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitFormatDone__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitDeleteConfirm__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitDeleteProgress__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitDeleteFailed__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateInitDeleteDone__17cMCOverlayManager(cMCOverlayManager* self);
void cMCOverlayManager_UpdateCardUnusable(void* self);
extern "C" void UpdateCardDamaged__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateFileExists__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void UpdateCardChanged__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void OnHighlightNextDevice__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void OnHighlightPrevDevice__17cMCOverlayManager(cMCOverlayManager* self);

// The player's decoder at 0x434, called through its vtable slots by hand (re-read for every call).

static inline int isBusy_7D8(cMCOverlayManager* s) { return s->mpMemCard->IsBusy(); }
// Release-build assert: compiles to an empty do { } while (0) (its loop notes still shape the code).
#define ASSERT_7D8(cond) do { } while (0)

static inline bool isState_7D8(cMCOverlayManager* s, int k)
{
    ASSERT_7D8(k > 0);
    return s->mState == k;
}
static inline bool isActive_7D8(cMCOverlayManager* s)
{
    return !(isState_7D8(s, 0x14) || isState_7D8(s, 0x24) || isState_7D8(s, 0x25) || isState_7D8(s, 0x1C) || isState_7D8(s, 0xC));
}
static inline bool canLoad_7D8(cMCOverlayManager* s)
{
    return !(isState_7D8(s, 0x14) || isState_7D8(s, 0x24) || isState_7D8(s, 0x25) || isState_7D8(s, 0x1C)
        || isState_7D8(s, 0xC) || isState_7D8(s, 0x31) || isState_7D8(s, 0x32) || isState_7D8(s, 0x33)
        || isState_7D8(s, 0x34) || isState_7D8(s, 0x35) || isState_7D8(s, 0x36) || s->mLastCheckDevice < 0);
}
// Decoder capability tests, written to the player's flag words.
static inline void canPlay_7D8(cMCOverlayManager* s, int& out)
{
    out = s->mpMemCard->IsAvailable1() && !s->mpMemCard->IsFileSlotBroken(s->mFileCursor) && !s->mpMemCard->IsFileSlotDisabled(s->mFileCursor);
}
static inline void canSkip_7D8(cMCOverlayManager* s, int& out)
{
    out = s->mpMemCard->IsFormatted() && s->mpMemCard->IsEncodingCorrect1() && !s->mpMemCard->IsDamaged1() && !s->mpMemCard->IsWrongDevice()
        && s->mpMemCard->HasFileName(s->mFileCursor) && !s->mpMemCard->IsFileSlotBroken(s->mFileCursor) && !s->mpMemCard->IsFileSlotDisabled(s->mFileCursor);
}

/**
 * Runs one frame of the memory-card manager: polls the devices, then runs the handler for the current state.
 *
 * Recomputes the save/load/delete/cancel permissions, notices card changes, regathers device info for the
 * device
 * being polled, handles next/previous-device input in the Save (7) and Load (29) states, and every few frames
 * picks
 * the next device to check. The state numbers dispatched here match On Tour's tMCOverlayManagerState names.
 */
extern "C" void ManagerLoadSaveUpdate__17cMCOverlayManager(cMCOverlayManager* self)
{
    if (self->mState == 1)
        return;
    self->mSaveOk = 0;
    self->mLoadOk = 0;
    self->mDeleteOk = 0;
    self->mCancelOk = 0;
    self->mpMemCard->Update();
    if (isBusy_7D8(self) || isActive_7D8(self)) {
        int st = self->mState;
        if (st == 7 || st == 29) {
            self->mCancelOk = 1;
            canPlay_7D8(self, self->mSaveOk);
            canSkip_7D8(self, self->mLoadOk);
            if (self->mState == 29)
                self->mDeleteOk = 0;
            else
                self->mDeleteOk = self->mpMemCard->HasFileName(self->mFileCursor);
        }
        if (self->mpMemCard->CardChanged()) {
            self->mCardChanged = 1;
            self->mpMemCard->ClearCardChanged();
        }
    }
    if (!isBusy_7D8(self)) {
        if (canLoad_7D8(self)) {
            cMCOverlayManager* mgr = self;
            int idx = self->mLastCheckDevice;
            if (((&mgr->mDevices[0]))[idx].bPluggedIn == 0) {
                if (self->mpMemCard->IsAvailable(idx)) {
                    if (self->mLastCheckDevice == self->mSelectedDevice) {
                        self->SetState(49);
                    } else {
                        cMCOverlayManager_GatherDeviceInfo1_v(self, self->mLastCheckDevice);
                    }
                } else {
                    MEM_fill(&((&mgr->mDevices[0]))[self->mLastCheckDevice], 0, 0xE0);
                    if (self->mSelectedDevice == self->mLastCheckDevice && !(self->callbackIsDeviceSelected)()
                        && !(self->callbackIsSavePressed)() && !(self->callbackIsLoadPressed)() && !(self->callbackIsDeletePressed)()
                        && !(self->callbackIsFormatPressed)() && self->mSave == 0 && self->mDelete == 0
                        && !(self->callbackIsLoadPressed)())
                        OnHighlightNextDevice__17cMCOverlayManager(self);
                }
            } else {
                if (!self->mpMemCard->IsAvailable(idx))
                    MEM_fill(&((&mgr->mDevices[0]))[self->mLastCheckDevice], 0, 0xE0);
                else
                    cMCOverlayManager_GatherDeviceInfo1_v(self, self->mLastCheckDevice);
            }
        }
    }
    if (!isBusy_7D8(self)) {
        if (self->mCheckCard != 0) {
            self->mCheckCard = 0;
            self->mCheckDeviceTicks = 5;
        }
        int st = self->mState;
        if (st == 7 || st == 29) {
            if ((self->callbackIsNextDevicePressed)()) {
                int old = self->mSelectedDevice;
                OnHighlightNextDevice__17cMCOverlayManager(self);
                if (old != self->mSelectedDevice)
                    InitiateFileCheck__17cMCOverlayManager(self);
            } else if ((self->callbackIsPrevDevicePressed)()) {
                int old = self->mSelectedDevice;
                OnHighlightPrevDevice__17cMCOverlayManager(self);
                if (old != self->mSelectedDevice)
                    InitiateFileCheck__17cMCOverlayManager(self);
            }
        }
    }
    int go = 0;
    int st = self->mState;
    if (st == 7 || st == 22 || st == 20 || st == 29 || st == 4 || st == 23 || st == 0x18 || st == 9 || st == 10) {
        (self->mCheckDeviceTicks)--;
        if (self->mCheckCard == 0 && self->mCheckDeviceTicks <= 0)
            go = !isBusy_7D8(self);
    }
    if (go) {
        bool changed = false;
        for (int i = 0; i < getMaxDevicesSupported__17cMCOverlayManager(self); i++) {
            if (self->mpMemCard->IsDeviceChanged(i)) {
                if (self->mLastCheckDevice < i || self->mLastCheckDevice == getMaxDevicesSupported__17cMCOverlayManager(self) - 1) {
                    self->mCurrCheckDevice = i;
                    self->mLastCheckDevice = i;
                    if (i != self->mSelectedDevice) changed = true; else changed = false;
                    self->mpMemCard->CheckDevice(i);
                    self->mCheckCard = 1;
                    self->mpMemCard->ClearDeviceChanges(self->mCurrCheckDevice);
                    break;
                }
            }
        }
        if (changed)
            checkDevice__17cMCOverlayManageri(self, self->mSelectedDevice);
    }
    switch (self->mState) {
    case 49:
        UpdateInitCardsCheck__17cMCOverlayManager(self);
        break;
    case 50:
        cMCOverlayManager_UpdateInitCardsCheckDone(self);
        break;
    case 53:
        UpdateInitFileCheckWait__17cMCOverlayManager(self);
        break;
    case 54:
        UpdateInitFileCheckDevice__17cMCOverlayManager(self);
        break;
    case 51:
        UpdateInitFileCheck__17cMCOverlayManager(self);
        break;
    case 52:
        cMCOverlayManager_UpdateInitFileCheckDone(self);
        break;
    case 2:
        UpdateCheckCardsWait__17cMCOverlayManager(self);
        break;
    case 3:
        UpdateCheckCards__17cMCOverlayManager(self);
        break;
    case 4:
        UpdateNoCardsError__17cMCOverlayManager(self);
        break;
    case 5:
        UpdateCardInvalid__17cMCOverlayManager(self);
        break;
    case 6:
        UpdateReadingCard__17cMCOverlayManager(self);
        break;
    case 10:
        UpdateFormatConfirm__17cMCOverlayManager(self);
        break;
    case 11:
        UpdateFormatProgress__17cMCOverlayManager(self);
        break;
    case 12:
        UpdateFormatFailed__17cMCOverlayManager(self);
        break;
    case 22:
        UpdateSaveCorrupt__17cMCOverlayManager(self);
        break;
    case 19:
        UpdateSaveDone__17cMCOverlayManager(self);
        break;
    case 20:
        UpdateSaveFailed__17cMCOverlayManager(self);
        break;
    case 21:
        UpdateSaveTooBig__17cMCOverlayManager(self);
        break;
    case 23:
        UpdateNoFreeBlocks__17cMCOverlayManager(self);
        break;
    case 13:
        UpdatePreSaveFile__17cMCOverlayManager(self);
        break;
    case 14:
        UpdatePreSaveFileDelete__17cMCOverlayManager(self);
        break;
    case 15:
        UpdateCreateFile__17cMCOverlayManager(self);
        break;
    case 16:
        UpdateSaveFile__17cMCOverlayManager(self);
        break;
    case 17:
        UpdateSaveProgress__17cMCOverlayManager(self);
        break;
    case 7:
        UpdateSave__17cMCOverlayManager(self);
        break;
    case 18:
        UpdateSaveClosing__17cMCOverlayManager(self);
        break;
    case 34:
        UpdateLoadDoneWait__17cMCOverlayManager(self);
        break;
    case 35:
        UpdateLoadDone__17cMCOverlayManager(self);
        break;
    case 36:
        UpdateLoadFailed__17cMCOverlayManager(self);
        break;
    case 37:
        UpdateLoadCorrupt__17cMCOverlayManager(self);
        break;
    case 30:
        UpdateLoadConfirm__17cMCOverlayManager(self);
        break;
    case 31:
        UpdateLoadStart__17cMCOverlayManager(self);
        break;
    case 32:
        UpdateLoadProgress__17cMCOverlayManager(self);
        break;
    case 29:
        UpdateLoad__17cMCOverlayManager(self);
        break;
    case 33:
        UpdateLoadClosing__17cMCOverlayManager(self);
        break;
    case 38:
        UpdateLoadFileNotFound__17cMCOverlayManager(self);
        break;
    case 24:
        UpdateDeleteConfirm__17cMCOverlayManager(self);
        break;
    case 25:
        UpdateDeleteProgress__17cMCOverlayManager(self);
        break;
    case 26:
        UpdateDeleteDoneWait__17cMCOverlayManager(self);
        break;
    case 27:
        UpdateDeleteDone__17cMCOverlayManager(self);
        break;
    case 28:
        UpdateDeleteFailed__17cMCOverlayManager(self);
        break;
    case 9:
        UpdateOverwriteConfirm__17cMCOverlayManager(self);
        break;
    case 39:
        UpdateInitFormatConfirm__17cMCOverlayManager(self);
        break;
    case 40:
        UpdateInitFormatProgress__17cMCOverlayManager(self);
        break;
    case 41:
        UpdateInitFormatFailed__17cMCOverlayManager(self);
        break;
    case 42:
        UpdateInitFormatDone__17cMCOverlayManager(self);
        break;
    case 43:
        UpdateInitDeleteConfirm__17cMCOverlayManager(self);
        break;
    case 44:
        UpdateInitDeleteProgress__17cMCOverlayManager(self);
        break;
    case 45:
        UpdateInitDeleteFailed__17cMCOverlayManager(self);
        break;
    case 46:
        UpdateInitDeleteDone__17cMCOverlayManager(self);
        break;
    case 47:
        cMCOverlayManager_UpdateCardUnusable(self);
        break;
    case 48:
        UpdateCardDamaged__17cMCOverlayManager(self);
        break;
    case 55:
        UpdateFileExists__17cMCOverlayManager(self);
        break;
    case 56:
        UpdateCardChanged__17cMCOverlayManager(self);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitCardsCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the initial card check to finish, then moves to InitCardsCheckDone (state 50).
 *
 * The card is idle once its vtable slot 11 (busy) returns 0; the state change goes through the virtual
 * SetState
 * (vtable slot 1).
 */
void cMCOverlayManager::UpdateInitCardsCheck()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetState(50);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitCardsCheckDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Does nothing: the memory-card overlay's init-cards-check-done update has an empty body.
 */
void cMCOverlayManager::UpdateInitCardsCheckDone()
{
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckWait__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the card to go idle, then moves to InitFileCheck (state 51).
 */
void cMCOverlayManager::UpdateInitFileCheckWait()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetState(51);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Once the card is idle, starts the file check on the selected device or reports that no card is present.
 *
 * If the card says the selected device is not present (card slot 52), moves to CheckCardsWait (2) and calls
 * callbackDisplayNoCards; otherwise starts InitiateFileCheck() and calls callbackDisplayNoFiles.
 */
void cMCOverlayManager::UpdateInitFileCheckDevice()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        cMemCard* card = mpMemCard;
        if (card->IsAvailable(mSelectedDevice) == 0) {
            SetState(2);
            (callbackDisplayNoCards)();
        } else {
            InitiateFileCheck();
            (callbackDisplayNoFiles)();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFileExists__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits on the "file exists" message: once the card is idle, cancelling returns to CheckCards (state 3).
 */
void cMCOverlayManager::UpdateFileExists()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            SetState(3);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardChanged__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" void CancelCardOp__17cMCOverlayManagerb(cMCOverlayManager* self, bool v);
extern "C" void RecheckCard__17cMCOverlayManager(cMCOverlayManager* self);

/**
 * Waits on the "card changed" message: once the card is idle, cancelling aborts the operation and rechecks
 * the card.
 *
 * Calls CancelCardOp(0), clears mCardChanged and calls RecheckCard().
 */
void cMCOverlayManager::UpdateCardChanged()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
            mCardChanged = 0;
            RecheckCard();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the initial file check to finish, then moves to InitFileCheckDone (state 52).
 */
void cMCOverlayManager::UpdateInitFileCheck()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetState(52);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Does nothing: the memory-card overlay's init-file-check-done update has an empty body.
 */
void cMCOverlayManager::UpdateInitFileCheckDone()
{
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCheckCardsWait__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits out the memory-card check display delay, then moves on with state code 3.
 *
 * Decrements mDisplayWaitTicks (SetAction(1) sets it to 60); once it was already 0 or less, passes code 3 to
 * the manager's virtual state handler (vtable slot 1, cMCOverlayManager::SetState).
 */
void cMCOverlayManager::UpdateCheckCardsWait()
{
    if ((mDisplayWaitTicks)-- <= 0) {
        SetState(3);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCheckCards__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" int updateDeviceStateMonitor__17cMCOverlayManager(cMCOverlayManager* self);
extern "C" void TriggerPollNoCardError__17cMCOverlayManager(cMCOverlayManager* self);

#define S_E540 ((char*)self)

/**
 * Polls the memory cards while checking them and passes the next state code to the virtual state handler.
 *
 * Waits while the card object is busy (its virtual slot 11). A pending save, delete or load press means the
 * user wants to leave: a changed card with mShowCardChangeNotify set gives 0x38. On a device state change it
 * raises the no-card error (TriggerPollNoCardError) when polling for it, posts 5 (state bit 1) or 0x27
 * (unformatted, when mPollForUnformatted), or starts a file check when a card arrives or its state clears.
 * Without a pending action it rechecks a changed card or posts 0x31 for no card. Otherwise it posts 6 when the
 * card object's slots 55 and 58 report true and 51 and 59 false, else 7 when saving or 0x1D when not.
 */
void cMCOverlayManager::UpdateCheckCards()
{
    if (mpMemCard->IsBusy())
        return;
    int quit = 0;
    if (mSave || mDelete || (callbackIsLoadPressed)())
        quit = 1;
    if (mShowCardChangeNotify && mCardChanged && quit) {
        SetState(0x38);
        return;
    }
    int held = mCurrDeviceStateLast;
    if (updateDeviceStateMonitor()) {
        if ((mPollForNoCard || quit) && (mCurrDeviceStateLast & 8)) {
            TriggerPollNoCardError();
            return;
        }
        if (!(mCurrDeviceStateLast & 8)) {
            if (mCurrDeviceStateLast & 1) {
                SetState(5);
                return;
            }
            if (mPollForUnformatted && (mCurrDeviceStateLast & 0x10)) {
                SetState(39);
                return;
            }
        }
        int rel;
        if ((!(mCurrDeviceStateLast & 8) && (held & 8)) || (rel = held & ~4, mCurrDeviceStateLast == 0 && rel)) {
            InitiateFileCheck();
            return;
        }
    }
    if (!quit) {
        if (mCardChanged) {
            mCardChanged = 0;
            RecheckCard();
            return;
        }
        if (mCurrDeviceStateLast & 8) {
            SetState(49);
            return;
        }
    }
    if (mSave) {
        if (mpMemCard->IsFormatted() && mpMemCard->IsEncodingCorrect1() && !mpMemCard->IsDamaged1() && !mpMemCard->IsWrongDevice())
            SetState(6);
        else
            SetState(7);
    } else {
        if (mpMemCard->IsFormatted() && mpMemCard->IsEncodingCorrect1() && !mpMemCard->IsDamaged1() && !mpMemCard->IsWrongDevice())
            SetState(6);
        else
            SetState(29);
    }
}
#undef S_E540
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateNoCardsError__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" void RetryCardOp__17cMCOverlayManager(cMCOverlayManager* self);

/**
 * Handles the "no memory card" error: once the card is idle, cancel aborts the operation and retry retries
 * it.
 */
void cMCOverlayManager::UpdateNoCardsError()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
        } else if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", CheckForCard__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Checks the selected card and moves the manager to the matching state through vtable slot 1
 * (cMCOverlayManager::SetState).
 *
 * Uses mpMemCard's status slots (by On Tour's cMemCard order: 53 IsAvailable, 49 IsInvalid, 51 IsDamaged, 59
 * IsWrongDevice, 55 IsFormatted, 58 IsEncodingCorrect). With no usable card: kMCOverlay_CardInvalid when it is
 * invalid, damaged or the wrong device, else kMCOverlay_NoCardsError unless already there. With a formatted,
 * correctly encoded, undamaged card: kMCOverlay_ReadingCard when @p flag is set. Otherwise (or when not)
 * kMCOverlay_Save for a save (mSave) or kMCOverlay_Load for a load.
 *
 * @param flag  nonzero to go to kMCOverlay_ReadingCard when the card is good
 */
void cMCOverlayManager::CheckForCard(int flag)
{
    cMCOverlayManager* manager = (cMCOverlayManager*)((char*)this);

    if (manager->mpMemCard->IsAvailable1() == 0) {
        if (manager->mpMemCard->IsInvalid1() != 0 || manager->mpMemCard->IsDamaged1() != 0 || manager->mpMemCard->IsWrongDevice() != 0) {
            manager->SetState(kMCOverlay_CardInvalid);
        } else {
            int ok = manager->mState != kMCOverlay_NoCardsError;
            if (ok) {
                manager->SetState(kMCOverlay_NoCardsError);
            }
        }
    } else {
        if (manager->mpMemCard->IsFormatted() != 0 && manager->mpMemCard->IsEncodingCorrect1() != 0 && manager->mpMemCard->IsDamaged1() == 0 && manager->mpMemCard->IsWrongDevice() == 0) {
            if (flag != 0) {
                manager->SetState(kMCOverlay_ReadingCard);
            }
        } else if (manager->mSave != 0) {
            manager->SetState(kMCOverlay_Save);
        } else {
            manager->SetState(kMCOverlay_Load);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", CancelCardOp__17cMCOverlayManagerb);
#ifdef SKIP_ASM
extern "C" void WriteFailed__17cMCOverlayManagerb(cMCOverlayManager* self, bool a1);

/**
 * Abandons the current memory-card operation and returns the manager to Done (state 1).
 *
 * A save in progress is reported as failed through WriteFailed(); also clears the global save-in-progress
 * flag,
 * mDelete and the buffered format press, and marks the device state as acknowledged.
 *
 * @param showFailMessage  passed to WriteFailed() when a save is being abandoned: show the write-failed popup
 */
void cMCOverlayManager::CancelCardOp(bool showFailMessage)
{
    int on = mSave;
    cMCOverlayManager::mSaveInProgress = 0;
    if (on != 0) {
        mSave = 0;
        WriteFailed(showFailMessage);
    }
    mDelete = 0;
    mCurrDeviceStateAck = 1;
    mFormatPressedBuffered = 0;
    SetState(1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", RetryCardOp__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" void setSelectedDevice__17cMCOverlayManager(cMCOverlayManager* self);

/**
 * Retries the operation that failed: a save restarts from CheckCardsWait, anything else rechecks the card.
 *
 * For a save, an unfinished card write is first stopped (card vtable slot 44). Otherwise, with mRetryToInit
 * set it
 * reselects device 0 and returns to InitCardsCheck (49); else it restarts the file check when the device
 * state
 * shows no problem besides a full card (cMCOverlayManager::hasCardStatusCriticalError()), or rechecks the card.
 */
void cMCOverlayManager::RetryCardOp()
{
    if (mSave != 0) {
        int playing = mWriteInProgress;
        cMCOverlayManager::mSaveInProgress = 0;
        if (playing != 0) {
            cMemCard* memCard = mpMemCard;
            memCard->SetWriteFailed();
        }
        SetState(2);
    } else {
        mCurrDeviceStateAck = 0;
        if (mRetryToInit != 0) {
            selectDevice(0);
            setSelectedDevice();
            SetState(49);
        } else if (hasCardStatusCriticalError() == 0) {
            InitiateFileCheck();
        } else {
            RecheckCard();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", TriggerPollNoCardError__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Reports a missing memory card by passing code 4 to the manager's virtual state handler (vtable slot 1).
 */
void cMCOverlayManager::TriggerPollNoCardError()
{
    SetState(4);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardInvalid__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "invalid card" error: once the card is idle, cancel aborts (with the fail message) and retry
 * retries.
 */
void cMCOverlayManager::UpdateCardInvalid()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(true);
        } else if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateReadingCard__17cMCOverlayManager);
#ifdef SKIP_ASM
// PORT: the target calls cMCOverlayManager::GatherDeviceInfo as a void function here (the unit defines it returning void*).

/**
 * Waits while the card is being read, then picks the next state from the device status and the pending
 * operation.
 *
 * After the display delay and once the card is idle: a card change goes to CardChanged (56) or back to
 * ReadingCard; a save goes to SaveFailed (20), SaveTooBig (21) or Save (7); a delete or load goes to the
 * no-card
 * error, LoadFailed (36), CardInvalid (5) or Load (29). Device status bits come from mCurrDeviceStateLast
 * (1 error, 8 no card).
 */
void cMCOverlayManager::UpdateReadingCard()
{
    int ready = updateDeviceStateMonitor();
    if ((mDisplayWaitTicks)-- > 0)
        return;
    if (mpMemCard->IsBusy())
        return;
    if (mCardChanged) {
        int busy = 0;
        if (mSave || mDelete || (callbackIsLoadPressed)())
            busy = 1;
        if (mShowCardChangeNotify && busy) {
            SetState(0x38);
            return;
        }
        if (mpMemCard->IsFormatted() && mpMemCard->IsEncodingCorrect1() && !mpMemCard->IsDamaged1() && !mpMemCard->IsWrongDevice()) {
            SetState(6);
            return;
        }
    }
    if (mSave) {
        int deviceState = mCurrDeviceStateLast;
        if (!(deviceState & 8)) {
            if (deviceState & 1) {
                SetState(20);
                return;
            }
            if (mpMemCard->IsFormatted() && mpMemCard->IsEncodingCorrect1() && !mpMemCard->IsDamaged1() && !mpMemCard->IsWrongDevice() && !mpMemCard->GetNumFiles()) {
                int neededSpace = mpMemCard->SpaceRequired1();
                if (mpMemCard->GetFreeSpace() < neededSpace || !mpMemCard->GetFreeDirEntries()) {
                    SetState(21);
                    return;
                }
            }
        } else if (ready) {
            TriggerPollNoCardError();
            return;
        }
        GatherDeviceInfo();
        SetState(7);
        return;
    }
    {
        int busy = 0;
        if (mDelete || (callbackIsLoadPressed)())
            busy = 1;
        if (mPollForNoCard || busy) {
            if (mCurrDeviceStateLast & 8) {
                TriggerPollNoCardError();
                return;
            }
        } else if (mCurrDeviceStateLast & 8) {
            goto fail;
        }
        if (mCurrDeviceStateLast & 1) {
            if ((callbackIsLoadPressed)())
                SetState(36);
            else
                SetState(5);
            return;
        }
    fail:
        GatherDeviceInfo();
        SetState(29);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the format-card confirmation: starts the format once confirmed, or reports a missing or failed
 * card.
 *
 * When no recheck is pending: a missing card goes to NoCardsError (4), a card error to FormatFailed (12), and
 * a
 * buffered format press to FormatProgress (11). Cancel aborts; the format button is buffered in
 * mFormatPressedBuffered for the next frame.
 */
void cMCOverlayManager::UpdateFormatConfirm()
{
    if (mCheckCard == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if (mpMemCard->DidFormatFail() != 0) {
            SetState(0xC);
            return;
        }
        if (mFormatPressedBuffered != 0) {
            mFormatPressedBuffered = 0;
            SetState(11);
            return;
        }
    }
    if ((callbackIsCancelPressed)() != 0) {
        CancelCardOp(false);
        return;
    }
    if ((callbackIsFormatPressed)() != 0) {
        mFormatPressedBuffered = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for a card format to finish, then moves to FormatFailed (12) on error or PreSaveFile (13) on success.
 */
void cMCOverlayManager::UpdateFormatProgress()
{
    int waitTicks = (mDisplayWaitTicks)--;
    if (waitTicks <= 0) {
        if (mpMemCard->IsBusy() == 0) {
            if (mpMemCard->DidFormatFail() != 0) {
                SetState(0xC);
            } else {
                SetState(13);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the format-failed card state: once cancel is pressed, abandons the operation and rechecks the card.
 *
 * When callbackIsCancelPressed() returns nonzero: cMCOverlayManager::CancelCardOp(self, 0),
 * cMCOverlayManager::checkDevice() on mSelectedDevice, and mCheckCard = 1. Otherwise it keeps waiting.
 */
void cMCOverlayManager::UpdateFormatFailed()
{
    if ((callbackIsCancelPressed)() != 0) {
        CancelCardOp(false);
        checkDevice(mSelectedDevice);
        mCheckCard = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "save failed" message: once the card is idle, cancel aborts and retry restarts the save.
 */
void cMCOverlayManager::UpdateSaveFailed()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
        } else if ((callbackIsRetryPressed)() != 0) {
            mSave = 1;
            RetryCardOp();
            mCurrDeviceStateAck = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveTooBig__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "not enough space" message: once the card is idle, cancel aborts and retry retries the
 * operation.
 */
void cMCOverlayManager::UpdateSaveTooBig()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
        } else if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateNoFreeBlocks__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "no free blocks" message: once the card is idle, retry retries and cancel aborts.
 */
void cMCOverlayManager::UpdateNoFreeBlocks()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        } else if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Finishes a completed save by passing code 1 to the manager's virtual state handler (vtable slot 1).
 */
void cMCOverlayManager::UpdateSaveDone()
{
    SetState(1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdatePreSaveFile__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Decides whether a save must first delete the existing file in the chosen slot.
 *
 * If the card reports the slot in use (card slots 67 or 65 for mFileCursor), moves to PreSaveFileDelete (14),
 * otherwise straight to CreateFile (15).
 */
void cMCOverlayManager::UpdatePreSaveFile()
{
    cMemCard* memCard = mpMemCard;
    cMemCard* card;
    sVEntry<int(void*, int)>* vtb;
    if (memCard->HasFileName(mFileCursor) != 0
        || (card = mpMemCard, vtb = *(sVEntry<int(void*, int)>**)card,
            card->IsFileSlotBroken(mFileCursor) != 0)) {
        SetState(0xE);
    } else {
        SetState(0xF);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdatePreSaveFileDelete__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the old save file to be deleted, then moves to CreateFile (15), or SaveFailed (20) on a card
 * error.
 */
void cMCOverlayManager::UpdatePreSaveFileDelete()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        cMemCard* card = mpMemCard;
        if (card->DidErrorOccur() != 0) {
            SetState(20);
        } else {
            SetState(0xF);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCreateFile__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the save file to be created, then moves to SaveFile (16), or reports the error.
 *
 * A card error goes to FileExists (55) when card slot 74 says so, otherwise to SaveFailed (20).
 */
void cMCOverlayManager::UpdateCreateFile()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->DidErrorOccur() != 0) {
            if (mpMemCard->FileExistsError() != 0) {
                SetState(55);
            } else {
                SetState(20);
            }
        } else {
            SetState(0x10);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveFile__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Updates the save progress and moves to SaveProgress (17), or fails the write when the card reports an
 * error.
 */
void cMCOverlayManager::UpdateSaveFile()
{
    cMemCard* memCard;
    mProgress = (float)mSavedSize / (float)mSize;
    memCard = mpMemCard;
    if (memCard->DidErrorOccur() != 0) {
        WriteFailed(true);
    } else {
        SetState(17);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Feeds the save data to the card until it is all written, then finishes the write and moves to SaveClosing
 * (18).
 *
 * Updates mProgress = mSavedSize / mSize; while data remains, callbackWriteUpdate gets the remaining byte
 * count
 * and a 0 result fails the write, as does a card error.
 */
void cMCOverlayManager::UpdateSaveProgress()
{
    mDisplayWaitTicks -= 1;
    mProgress = (float)mSavedSize / (float)mSize;
    if (mpMemCard->DidErrorOccur() != 0) {
        WriteFailed(true);
        return;
    }
    if (mpMemCard->IsWriteWaiting() == true) {
        int savedSize = mSavedSize;
        int totalSize = mSize;
        if (savedSize < totalSize) {
            if ((callbackWriteUpdate)(totalSize - savedSize) == 0) {
                WriteFailed(true);
            }
        } else {
            writeClose();
            (callbackWriteEnd)();
            SetState(18);
        }
    } else {
        if (mpMemCard->DidErrorOccur() != 0) {
            WriteFailed(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSave__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Runs the save screen (state Save, 7): reacts to card status changes and starts a save, overwrite or delete.
 *
 * Card problems found by updateDeviceStateMonitor() send it to the no-card error, InitFormatConfirm (39),
 * CardDamaged (48), CardInvalid (5) or NoFreeBlocks (23). Pressing save checks the card is usable and has
 * room,
 * refuses a name already used by another slot (FileExists, 55), and goes to OverwriteConfirm (9) for a used
 * slot
 * or PreSaveFile (13) for an empty one; delete goes to DeleteConfirm (24) and cancel to Done (1).
 */
void cMCOverlayManager::UpdateSave()
{
    if (mCheckCard)
        return;
    if (mShowCardChangeNotify && mCardChanged) {
        SetState(0x38);
        return;
    }
    int ready = updateDeviceStateMonitor();
    if (!(callbackIsSavePressed)() && ready) {
        int deviceState = mCurrDeviceStateLast;
        if (deviceState & 8) {
            TriggerPollNoCardError();
            return;
        }
        if (deviceState & 0x10) {
            SetState(39);
            return;
        }
        if (deviceState & 2) {
            SetState(0x30);
            return;
        }
        if (deviceState & 1) {
            SetState(5);
            return;
        }
        if (deviceState & 4) {
            SetState(23);
            return;
        }
    }
    if (mCardChanged) {
        mCardChanged = 0;
        RecheckCard();
        return;
    }
    if ((callbackIsCancelPressed)()) {
        SetState(1);
        return;
    }
    if ((callbackIsSavePressed)()) {
        mFlash = 1.0f;
        mFlashStep = 0.01667f;
        if (mSaveOk) {
            if (mpMemCard->IsFormatted() && mpMemCard->IsEncodingCorrect1() && !mpMemCard->IsDamaged1() && !mpMemCard->IsWrongDevice()) {
                if (!mpMemCard->HasFileName(mFileCursor)) {
                    int neededSpace = mpMemCard->SpaceRequired1();
                    if (mpMemCard->GetFreeSpace() < neededSpace || !mpMemCard->GetFreeDirEntries()) {
                        SetState(21);
                        return;
                    }
                }
                for (int i = 0; i < 6; i++) {
                    if (mpMemCard->HasFileName(i)) {
                        unsigned short buf[0x100];
                        mpMemCard->GetTitleString(i, buf);
                        if (USTR_compare(&mNewFileName[0], buf) == 0 && i != mFileCursor) {
                            SetState(55);
                            return;
                        }
                    }
                }
                if (mpMemCard->HasFileName(mFileCursor)) {
                    mpMemCard->GetTitleString(mFileCursor, &mActiveTitleString[0]);
                    SetState(9);
                    return;
                }
                SetState(13);
            } else {
                SetState(10);
                return;
            }
        } else if (mpMemCard->IsFileSlotBroken(mFileCursor)) {
            SetState(22);
        } else if (mpMemCard->IsFileSlotDisabled(mFileCursor)) {
            SetState(23);
        } else if (!mpMemCard->IsAvailable1()) {
            SetState(20);
        }
    }
    if ((callbackIsDeletePressed)() && mDeleteOk) {
        mpMemCard->GetTitleString(mFileCursor, &mActiveTitleString[0]);
        SetState(0x18);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", setSelectedDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Makes the highlighted memory card device the selected one and checks it.
 *
 * When the device index (+0x428) differs from the last selected one (+0x444), stores it there and clears the
 * card status words (+0x43C, +0x440); then calls cMCOverlayManager::checkDevice for it.
 */
void cMCOverlayManager::setSelectedDevice()
{
    int cur = mSelectedDevice;
    if (mLastMountedDevice != cur) {
        mLastMountedDevice = cur;
        mCurrDeviceStateLast = 0;
        mCurrDeviceStateAck = 0;
    }
    checkDevice(mSelectedDevice);
}
#endif

//100%
INCLUDE_ASM("main/memcard", selectDevice__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Sets mSelectedDevice to @p val.
 *
 * @param val  the device index
 */
void cMCOverlayManager::selectDevice(int val)
{
    mSelectedDevice = val;
}
#endif

//100%
INCLUDE_ASM("main/memcard", checkDevice__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Starts a status check of one memory-card device: records it in mCurrCheckDevice and asks the card to check
 * it.
 *
 * @param iSlot  device (card slot) to check
 */
void cMCOverlayManager::checkDevice(int iSlot)
{
    mCurrCheckDevice = iSlot;
    cMemCard* obj = mpMemCard;
    obj->CheckDevice(iSlot);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReturnToDevSelectScreen__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Returns the memory-card screens to device selection, dropping any pending save, delete or format.
 *
 * Resets mLastCheckDevice to -1 and mCurrCheckDevice to 0, clears mSave, mDelete and mFormatPressedBuffered,
 * passes code 0 to the virtual state handler (vtable slot 1), then calls cMCOverlayManager::SetAction(self, 1).
 */
void cMCOverlayManager::ReturnToDevSelectScreen()
{
    mLastCheckDevice = -1;
    mCurrCheckDevice = 0;
    mSave = 0;
    mDelete = 0;
    mFormatPressedBuffered = 0;
    SetState(0);
    SetAction(kMCOVAction_DeviceSelect);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveClosing__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the save file to close: on success calls callbackSaveSuccess and moves to SaveDone (19).
 *
 * A card error goes to SaveFailed (20) instead; the display delay (mDisplayWaitTicks) must also have run out.
 */
void cMCOverlayManager::UpdateSaveClosing()
{
    (mDisplayWaitTicks)--;
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(20);
            return;
        }
        if (mDisplayWaitTicks <= 0) {
            (callbackSaveSuccess)();
            SetState(19);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "load failed" message: once the card is idle, cancel goes to CheckCards (3), retry to
 * ReadingCard (6).
 */
void cMCOverlayManager::UpdateLoadFailed()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            SetState(3);
        } else if ((callbackIsRetryPressed)() != 0) {
            SetState(6);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadFileNotFound__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the load-file-not-found card state: cancels the card operation and notifies the front end.
 *
 * Calls cMCOverlayManager::CancelCardOp(self, 1), then the callbackFileNotFound handler.
 */
void cMCOverlayManager::UpdateLoadFileNotFound()
{
    CancelCardOp(true);
    (callbackFileNotFound)();
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveCorrupt__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles a corrupt save file found while saving: offers cancel, retry, delete of the file, or overwrite.
 *
 * Once the card is idle: a missing card goes to NoCardsError (4); delete asks the card to delete the slot's
 * file
 * (mFileCursor) and moves to DeleteProgress (25); overwrite goes to PreSaveFile (13).
 */
void cMCOverlayManager::UpdateSaveCorrupt()
{
    if (mpMemCard->IsBusy() != 0) {
        return;
    }
    if (mCheckCard == 0 && mpMemCard->IsAvailable1() == 0) {
        SetState(4);
        return;
    }
    if ((callbackIsCancelPressed)() != 0) {
        CancelCardOp(false);
        return;
    }
    if ((callbackIsRetryPressed)() != 0) {
        RetryCardOp();
        return;
    }
    if ((callbackIsDeletePressed)() != 0) {
        mpMemCard->GetTitleString(mFileCursor, &mActiveTitleString[0]);
        SetState(25);
        return;
    }
    if ((callbackIsOverwritePressed)() != 0) {
        SetState(13);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadCorrupt__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles a corrupt save file found while loading: cancel aborts with the fail message, retry retries.
 *
 * Otherwise it calls callbackIsDeletePressed and ignores the result.
 */
void cMCOverlayManager::UpdateLoadCorrupt()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(true);
        } else if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        } else {
            ((void (*)())callbackIsDeletePressed)();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadDoneWait__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits out the display delay after a load, then reports the result to the front end.
 *
 * A card error goes to LoadFailed (36) and calls callbackReadFailed; otherwise moves to LoadDone (35) and
 * calls
 * callbackReadSuccess.
 */
void cMCOverlayManager::UpdateLoadDoneWait()
{
    int n = mDisplayWaitTicks;
    if (n > 0) {
        mDisplayWaitTicks = n - 1;
        return;
    }
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(36);
            (callbackReadFailed)();
        } else {
            SetState(35);
            (callbackReadSuccess)();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Finishes a completed load by passing code 1 to the manager's virtual state handler (vtable slot 1).
 */
void cMCOverlayManager::UpdateLoadDone()
{
    SetState(1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the load confirmation: load starts the read (LoadStart, 31) and cancel returns to Load (29).
 *
 * A missing card goes to NoCardsError (4).
 */
void cMCOverlayManager::UpdateLoadConfirm()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if ((callbackIsLoadPressed)() != 0) {
            SetState(0x1F);
            return;
        }
        if ((callbackIsCancelPressed)() != 0) {
            SetState(29);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadStart__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Starts the load: moves to LoadProgress (32), or to LoadFailed (36) with callbackReadFailed on a card error.
 */
void cMCOverlayManager::UpdateLoadStart()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->DidErrorOccur() != 0) {
        SetState(36);
        (callbackReadFailed)();
    } else {
        SetState(0x20);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" void ReadFailed__17cMCOverlayManager(cMCOverlayManager* self);

/**
 * Tracks a save-file read and passes the data to the front end until the whole file is loaded.
 *
 * mProgress is the card's byte count (card slot 18) over mSize. When the card's read completes, the front end
 * gets
 * callbackReadUpdate with the remaining size, then callbackReadEnd; a 0 from either fails the load through
 * cMCOverlayManager::ReadFailed(), otherwise the manager moves to LoadClosing (33). A card error goes to LoadFailed (36).
 */
void cMCOverlayManager::UpdateLoadProgress()
{
    mDisplayWaitTicks -= 1;
    int n = mpMemCard->GetDataSize();
    mProgress = (float)n / (float)mSize;
    if (mpMemCard->DidErrorOccur() != 0) {
        SetState(36);
        (callbackReadFailed)();
        return;
    }
    if (mpMemCard->IsReadWaiting() == true) {
        int loadedSize = mLoadedSize;
        int totalSize = mSize;
        if (loadedSize < totalSize) {
            if ((callbackReadUpdate)(totalSize - loadedSize) == 0)
                ReadFailed();
        } else if ((callbackReadEnd)() == 0) {
            mpMemCard->SetBrokenFile(mFileCursor);
            ReadFailed();
        } else {
            readClose();
            SetState(33);
        }
        return;
    }
    if (mpMemCard->DidErrorOccur() != 0) {
        (callbackReadFailed)();
        SetState(36);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoad__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Runs the load screen (state Load, 29): reacts to card status changes and starts a load or a delete.
 *
 * Card problems go to the no-card error, InitFormatConfirm (39), CardInvalid (5) or NoFreeBlocks (23) as far
 * as
 * the mPollFor* flags allow; a card inserted or recovered restarts the file check. After callbackLoadReady,
 * load
 * goes to LoadStart (31), LoadFailed (36) or LoadCorrupt (37), delete to DeleteConfirm (24), cancel to Done
 * (1).
 */
void cMCOverlayManager::UpdateLoad()
{
    if (mCheckCard)
        return;
    int quit = 0;
    if (mSave || mDelete || callbackIsLoadPressed())
        quit = 1;
    int held = mCurrDeviceStateLast;
    int ready = updateDeviceStateMonitor();
    if (!callbackIsLoadPressed() && ready) {

        if (mCurrDeviceStateLast & 8) {
            if (mPollForNoCard || callbackIsLoadPressed() || callbackIsDeletePressed() || quit) {
                TriggerPollNoCardError();
                return;
            }
        } else {
            if (mPollForUnformatted && (mCurrDeviceStateLast & 0x10)) {
                SetState(39);
                return;
            }
            if (mCurrDeviceStateLast & 1) {
                SetState(5);
                return;
            }
            if (mPollForFullCard && (mCurrDeviceStateLast & 4)) {
                SetState(23);
                return;
            }
        }
        if (!(mCurrDeviceStateLast & 8) && (held & 8)) {
            InitiateFileCheck();
            return;
        }
        int rel = held & ~4;
        if (mCurrDeviceStateLast == 0 && rel) {
            InitiateFileCheck();
            return;
        }
    }
    if (!quit) {
        if (mCardChanged) {
            mCardChanged = 0;
            RecheckCard();
        }
        if (mCurrDeviceStateLast & 8) {
            SetState(49);
            return;
        }
    }
    (callbackLoadReady)();
    if ((mState ^ 0x1D) != 0)
        return;
    if (callbackIsLoadPressed()) {
        if (mLoadOk) {
            SetState(0x1F);
            return;
        }
        if (!mpMemCard->IsAvailable1()) {
            SetState(36);
            return;
        }
        if (!mpMemCard->HasFileName(mFileCursor)) {
            SetState(37);
            return;
        }
        if (!mpMemCard->IsFileSlotBroken(mFileCursor))
            return;
        SetState(37);
        return;
    }
    if (callbackIsDeletePressed()) {
        if (!mDeleteOk)
            return;
        mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
        SetState(0x18);
        return;
    }
    if (callbackIsCancelPressed())
        SetState(1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadClosing__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the loaded file to close, then moves to LoadDoneWait (34), or to LoadFailed (36) on a card error.
 */
void cMCOverlayManager::UpdateLoadClosing()
{
    (mDisplayWaitTicks)--;
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(36);
            (callbackReadFailed)();
            return;
        }
        if (mDisplayWaitTicks <= 0) {
            SetState(34);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the delete confirmation: delete moves to DeleteProgress (25) and cancel aborts with the fail
 * message.
 *
 * Once the card is idle, a missing card goes to NoCardsError (4) and a card error to DeleteFailed (28).
 */
void cMCOverlayManager::UpdateDeleteConfirm()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(0x1C);
            return;
        }
        if ((callbackIsDeletePressed)() != 0) {
            SetState(25);
            return;
        }
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for a file delete to finish, then moves to DeleteDoneWait (26), or DeleteFailed (28) on a card error.
 */
void cMCOverlayManager::UpdateDeleteProgress()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        cMemCard* card = mpMemCard;
        if (card->DidErrorOccur() != 0) {
            SetState(0x1C);
        } else {
            SetState(26);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "delete failed" message: once the card is idle, cancel aborts the operation.
 */
void cMCOverlayManager::UpdateDeleteFailed()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteDoneWait__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits out the display delay after a delete, then moves to DeleteDone (27), or DeleteFailed (28) on a card
 * error.
 *
 * While the delay runs, each idle frame asks the card to recheck the selected device.
 */
void cMCOverlayManager::UpdateDeleteDoneWait()
{
    cMemCard* memCard = mpMemCard;
    if (mDisplayWaitTicks > 0) {
        if (memCard->IsBusy() == 0) {
            if (mpMemCard->DidErrorOccur() != 0) {
                SetState(0x1C);
                return;
            }
            mpMemCard->CheckDevice(mSelectedDevice);
        }
        mDisplayWaitTicks -= 1;
    } else {
        if (memCard->IsBusy() != 0) {
            return;
        }
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(0x1C);
        } else {
            SetState(27);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Finishes a delete: once the card is idle and callbackDeleteDone accepts, rereads the card (ReadingCard, 6).
 */
void cMCOverlayManager::UpdateDeleteDone()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackDeleteDone)() != 0) {
            SetState(6);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateOverwriteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the overwrite confirmation: overwrite goes to PreSaveFile (13) and cancel to Done (1).
 *
 * Once the card is idle, a missing card goes to NoCardsError (4) and a card error to SaveFailed (20).
 */
void cMCOverlayManager::UpdateOverwriteConfirm()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if (mpMemCard->DidErrorOccur() != 0) {
            SetState(20);
            return;
        }
        if ((callbackIsOverwritePressed)() != 0) {
            SetState(13);
            return;
        }
        if ((callbackIsCancelPressed)() != 0) {
            SetState(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the format prompt for an unformatted card: format starts it (InitFormatProgress, 40).
 *
 * Once the card is idle: a missing card goes to NoCardsError (4), cancel aborts with the fail message, retry
 * retries.
 */
void cMCOverlayManager::UpdateInitFormatConfirm()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if ((callbackIsFormatPressed)() != 0) {
            SetState(40);
            return;
        }
        if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(true);
            return;
        }
        if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Waits for the card format to finish, then moves to InitFormatFailed (41) or InitFormatDone (42).
 */
void cMCOverlayManager::UpdateInitFormatProgress()
{
    int waitTicks = (mDisplayWaitTicks)--;
    if (waitTicks <= 0) {
        if (mpMemCard->IsBusy() == 0) {
            if (mpMemCard->DidFormatFail() != 0) {
                SetState(41);
            } else {
                SetState(42);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles a failed format during the initial card check: once cancel is pressed, rechecks the selected card.
 *
 * When callbackIsCancelPressed() returns nonzero: passes code 1 to the virtual state handler (vtable slot 1),
 * calls cMCOverlayManager::checkDevice() on mSelectedDevice and sets mCheckCard. Otherwise it keeps waiting.
 */
void cMCOverlayManager::UpdateInitFormatFailed()
{
    if ((callbackIsCancelPressed)() != 0) {
        SetState(1);
        checkDevice(mSelectedDevice);
        mCheckCard = 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Finishes a format during the initial card check by passing code 6 to the virtual state handler (vtable slot
 * 1).
 */
void cMCOverlayManager::UpdateInitFormatDone()
{
    SetState(6);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the prompt to delete the card's files: delete starts it (InitDeleteProgress, 44), cancel rereads
 * the card.
 *
 * Once the card is idle a missing card goes to NoCardsError (4); while waiting it keeps asking the card to
 * recheck
 * the selected device.
 */
void cMCOverlayManager::UpdateInitDeleteConfirm()
{
    if (mpMemCard->IsBusy() == 0) {
        if (mpMemCard->IsAvailable1() == 0) {
            SetState(4);
            return;
        }
        if ((callbackIsDeletePressed)() != 0) {
            SetState(44);
            return;
        }
        if ((callbackIsCancelPressed)() != 0) {
            SetState(6);
            return;
        }
        mpMemCard->CheckDevice(mSelectedDevice);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Deletes the card's files one per frame, then moves to InitDeleteDone (46), or InitDeleteFailed (45) on an
 * error.
 *
 * mCurrDeleteFile walks the card's file list; each entry the card says can be deleted is deleted. The local
 * view
 * calls these card methods getCount, canSeek and seek (names copied from the movie-decoder views).
 */
void cMCOverlayManager::UpdateInitDeleteProgress()
{
    mDisplayWaitTicks -= 1;
    if (mpMemCard->IsBusy() != 0) {
        return;
    }
    if (mDisplayWaitTicks > 0) {
        return;
    }
    if (mpMemCard->DidErrorOccur() != 0) {
        SetState(45);
        return;
    }
    if (mCurrDeleteFile < mpMemCard->GetNumFiles()) {
        if (mpMemCard->IsFileSlotBroken(mCurrDeleteFile) != 0) {
            mpMemCard->DeleteFileSlot(mCurrDeleteFile);
        }
        mCurrDeleteFile += 1;
    } else {
        SetState(46);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles a failed delete during the initial check by passing code 1 to the virtual state handler (vtable slot
 * 1).
 */
void cMCOverlayManager::UpdateInitDeleteFailed()
{
    SetState(1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteDone__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Finishes a delete during the initial check by passing code 6 to the virtual state handler (vtable slot 1).
 */
void cMCOverlayManager::UpdateInitDeleteDone()
{
    SetState(6);
}
#endif

//99.29%
INCLUDE_ASM("main/memcard", UpdateCardUnusable__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles an unusable memory card by returning to the device-select screen.
 */
void cMCOverlayManager::UpdateCardUnusable()
{
    ReturnToDevSelectScreen();
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardDamaged__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Handles the "damaged card" message: once the card is idle, retry retries and cancel aborts with the fail
 * message.
 */
void cMCOverlayManager::UpdateCardDamaged()
{
    cMemCard* memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        if ((callbackIsRetryPressed)() != 0) {
            RetryCardOp();
        } else if ((callbackIsCancelPressed)() != 0) {
            CancelCardOp(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile1__17cMCOverlayManagerPCcii);
#ifdef SKIP_ASM
/**
 * Starts writing a file to the card: sets cMCOverlayManager::mSaveInProgress, calls mpMemCard's slot 36 (the first of
 * On Tour's three cMemCard::StartFileSlotWrite overloads) with @p filename, @p data and @p size, and stores @p size in
 * mSavedSize.
 *
 * @param filename  the file name (8-bit string)
 * @param data  the data
 * @param size  the data size
 */
void cMCOverlayManager::WriteFile1(const char* filename, int data, int size)
{
    cMemCard* memCard = mpMemCard;
    cMCOverlayManager::mSaveInProgress = 1;
    memCard->StartFileSlotWrite(filename, data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile__17cMCOverlayManagerPUsPCvi);
#ifdef SKIP_ASM
/**
 * Starts writing a file to the card under a 16-bit name: sets cMCOverlayManager::mSaveInProgress, calls mpMemCard's
 * slot 37 (a cMemCard::StartFileSlotWrite overload) with @p filename, @p data and @p size, and stores @p size in
 * mSavedSize.
 *
 * @param filename  the file name (16-bit string)
 * @param data  the data
 * @param size  the data size
 */
void cMCOverlayManager::WriteFile(unsigned short* filename, const void* data, int size)
{
    cMemCard* memCard = mpMemCard;
    cMCOverlayManager::mSaveInProgress = 1;
    memCard->StartFileSlotWrite1(filename, (int)data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile2__17cMCOverlayManageriii);
#ifdef SKIP_ASM
/**
 * Starts writing a file to the card: sets cMCOverlayManager::mSaveInProgress, calls mpMemCard's slot 38 (the third
 * cMemCard::StartFileSlotWrite overload) with @p file, @p data and @p size, and stores @p size in mSavedSize.
 *
 * @param file  the file to write (the slot's first argument)
 * @param data  the data
 * @param size  the data size
 */
void cMCOverlayManager::WriteFile2(int file, int data, int size)
{
    cMemCard* memCard = mpMemCard;
    cMCOverlayManager::mSaveInProgress = 1;
    memCard->StartFileSlotWrite2(file, data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", cleanUp__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Tells the memory card object (+0x434) to clean up, through its virtual slot 12.
 */
void cMCOverlayManager::cleanUp()
{
    cMemCard* obj = mpMemCard;
    obj->CleanUp();
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetMaxFiles__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Returns the number of file slots: mMaxFiles, capped at the card's own limit (mpMemCard slot 68, GetMaxFiles by On
 * Tour's cMemCard order).
 *
 * @return the usable file count
 */
int cMCOverlayManager::GetMaxFiles()
{
    cMemCard* memCard = mpMemCard;
    if (mMaxFiles < memCard->GetMaxFiles()) {
        return mMaxFiles;
    }
    cMemCard* memCardAgain = mpMemCard;
    return memCardAgain->GetMaxFiles();
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteData__17cMCOverlayManagerPCci);
#ifdef SKIP_ASM
/**
 * Writes the next block of save data: adds @p size to mSavedSize, sets cMCOverlayManager::mSaveInProgress and passes
 * @p data and @p size to mpMemCard's slot 41 (WriteData by On Tour's cMemCard order).
 *
 * @param data  the block
 * @param size  its size
 */
void cMCOverlayManager::WriteData(const char* data, int size)
{
    cMemCard* memCard = mpMemCard;
    int one = 1;
    mSavedSize += size;
    cMCOverlayManager::mSaveInProgress = one;
    memCard->WriteData((int)data, size);
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFailed__17cMCOverlayManagerb);
#ifdef SKIP_ASM
extern "C" void cMCOverlayManager_SetAction_v(void* self, int v) __asm__("SetAction__17cMCOverlayManager23tMCOverlayManagerAction");



/**
 * Ends a failed save: stops the card write if one is in progress and optionally shows the failure.
 *
 * Clears the global save-in-progress flag; with @p showWriteFailPopup it also calls SetAction(0) and moves to
 * SaveFailed (20).
 *
 * @param showWriteFailPopup  nonzero to show the save-failed state
 */
void cMCOverlayManager::WriteFailed(bool showWriteFailPopup)
{
    int on = mWriteInProgress;
    cMCOverlayManager::mSaveInProgress = 0;
    if (on != 0) {
        cMemCard* memCard = mpMemCard;
        memCard->SetWriteFailed();
    }
    if (showWriteFailPopup != 0) {
        cMCOverlayManager_SetAction_v(this, 0);
        SetState(20);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReadData__17cMCOverlayManagerPci);
#ifdef SKIP_ASM
/**
 * Reads the next chunk of the file being loaded.
 *
 * Adds @p n to the running byte count (+0xE8) and calls virtual slot 30 of the memory card object (+0x434).
 *
 * @param data  destination buffer
 * @param n  bytes to read
 */
void cMCOverlayManager::ReadData(char* data, int n)
{
    mLoadedSize += n;
    cMemCard* obj = mpMemCard;
    obj->ReadData((int)data, n);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReadFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Fails the current read: tells the card (mpMemCard slot 33, SetReadFailed by On Tour's cMemCard order), sets state 36
 * through vtable slot 1 (cMCOverlayManager::SetState) and calls callbackReadFailed.
 */
void cMCOverlayManager::ReadFailed()
{
    cMemCard* memCard = mpMemCard;
    memCard->SetReadFailed();
    SetState(36);
    (callbackReadFailed)();
}
#endif

//100%
INCLUDE_ASM("main/memcard", SettingsWriteStart__17cMCOverlayManager);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.

/**
 * Saves the game settings: sets cMCOverlayManager::mSaveInProgress, generates the save data
 * (cBESaveInterface::generateSaveGame) and its size, and starts writing it (WriteFile__17cMCOverlayManagerPUsPCvi)
 * under the title "<product
 * code>-<type name><file cursor + 1>" (str_pct_s_pct_spct_04d_b; type name of file type 2).
 */
void cMCOverlayManager::SettingsWriteStart()
{
    char text[130];
    unsigned short name[65];
    unsigned short desc[0x100];
    char fmt[0x200];
    cMCOverlayManager::mSaveInProgress = 1;
    void* saveData = ((cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save))->generateSaveGame();
    int saveSize = cBESaveInterface::getSaveGameSize();
    strcpy3((unsigned short*)fmt, "%s-%s%04d");
    getFileName(2, name, 130);
    cMCOverlayManager::getProductCode(desc, 0x200);
    sprintf1_v(text, fmt, desc, name, mFileCursor + 1);
    WriteFile((unsigned short*)text, saveData, saveSize);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerStart__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Starts the manager's card check.
 *
 * Sets mCheckAllowed, clears mSaved, mCurrCheckDevice and mFileCursor, sets mLastCheckDevice, mSaveProfileID and
 * mLastMountedDevice to -1, selects device 0 (cMCOverlayManager::selectDevice, cMCOverlayManager::setSelectedDevice), sets mCheckCard,
 * puts mState to 2 (On Tour's kMCOverlay_CheckCardsWait) and updates the card (mpMemCard slot 3).
 */
void cMCOverlayManager::ManagerStart()
{
    int one = 1;
    cMemCard* memCard;
    mCheckAllowed = one;
    mSaved = 0;
    mCurrCheckDevice = 0;
    mFileCursor = 0;
    mLastCheckDevice = -1;
    mSaveProfileID = -1;
    mLastMountedDevice = -1;
    selectDevice(0);
    setSelectedDevice();
    mCheckCard = one;
    mState = 2;
    memCard = mpMemCard;
    memCard->Update();
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightNextDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
static inline int nextChapter_241400(cMCOverlayManager* manager, int i)
{
    if (i < manager->mMaxDevices - 1) {
        return i + 1;
    }
    if (manager->mWrapItems != 0) {
        return 0;
    }
    return i;
}

/**
 * Moves the memory card device highlight to the next device that has a card.
 *
 * Does nothing when no device count is known (+0x424 == kMaxDevicesUnknown). Steps from the current device (+0x428) to
 * the next one the memory card object (+0x434) reports present, stopping at the last device unless wrapping is allowed
 * (+0x100); falls back to the current device or device 0. A new device is selected with cMCOverlayManager::selectDevice
 * and cMCOverlayManager::setSelectedDevice; +0xE0 is cleared. (The C's helper type names,
 * cMovieDecoder_241400/hasChapter, are leftovers: this is the memory card device list.)
 */
void cMCOverlayManager::OnHighlightNextDevice()
{
    int i = mSelectedDevice;
    if (mMaxDevices == kMaxDevicesUnknown) {
        return;
    }
    while (i = nextChapter_241400(this, i), mpMemCard->IsAvailable(i) == 0) {
        if (i == mMaxDevices - 1 || mWrapItems != 0) {
            if (i == mSelectedDevice) {
                break;
            }
            if (mWrapItems != true) {
                break;
            }
        }
    }
    if (mWrapItems == 0 && i == mMaxDevices - 1 && mpMemCard->IsAvailable(i) == 0) {
        i = mSelectedDevice;
        if (mpMemCard->IsAvailable(i) == 0) {
            i = 0;
        }
    }
    if (mSelectedDevice != i) {
        selectDevice(i);
        setSelectedDevice();
    }
    mGetDir = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightPrevDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
static inline int prevChapter_241540(cMCOverlayManager* manager, int i)
{
    if (i > 0) {
        return i - 1;
    }
    if (manager->mWrapItems != 0) {
        return manager->mMaxDevices - 1;
    }
    return i;
}

/**
 * Moves the device highlight to the previous memory-card device that the card object reports as available.
 *
 * Does nothing while mMaxDevices is kMaxDevicesUnknown. Steps mSelectedDevice down, wrapping to mMaxDevices - 1 when
 * mWrapItems is set, until the card object's virtual slot 52 accepts the device or the search gives up. Without
 * wrapping, an unavailable device 0 keeps the current device (or 0 if that one is unavailable too). A new selection
 * goes through cMCOverlayManager::selectDevice() and cMCOverlayManager::setSelectedDevice(), which resets the device
 * state monitor. Always clears mGetDir.
 */
void cMCOverlayManager::OnHighlightPrevDevice()
{
    int i = mSelectedDevice;
    if (mMaxDevices == kMaxDevicesUnknown) {
        return;
    }
    while (i = prevChapter_241540(this, i), mpMemCard->IsAvailable(i) == 0) {
        if (i == 0 || mWrapItems != 0) {
            if (i == mSelectedDevice) {
                break;
            }
            if (mWrapItems != true) {
                break;
            }
        }
    }
    if (mWrapItems == 0 && i == 0 && mpMemCard->IsAvailable(0) == 0) {
        i = mSelectedDevice;
        if (mpMemCard->IsAvailable(i) == 0) {
            i = 0;
        }
    }
    if (mSelectedDevice != i) {
        selectDevice(i);
        setSelectedDevice();
    }
    mGetDir = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightPrevFile__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Moves the file cursor (mFileCursor) back one slot; at slot 0 it wraps to the last slot (cMCOverlayManager::GetMaxFiles - 1) when
 * mWrapItems is set.
 */
void cMCOverlayManager::OnHighlightPrevFile()
{
    int n = mFileCursor;
    if (n > 0) {
        mFileCursor = n - 1;
    } else if (mWrapItems != 0) {
        mFileCursor = GetMaxFiles() - 1;
    }
}
#endif
//100%
INCLUDE_ASM("main/memcard", OnHighlightNextFile__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Moves the file cursor (mFileCursor) forward one slot; at the last slot (cMCOverlayManager::GetMaxFiles - 1) it wraps to 0 when
 * mWrapItems is set.
 */
void cMCOverlayManager::OnHighlightNextFile()
{
    int n = GetMaxFiles() - 1;
    int cur = mFileCursor;
    if (cur < n) {
        mFileCursor = cur + 1;
    } else if (mWrapItems != 0) {
        mFileCursor = 0;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetDeviceDisplayString__17cMCOverlayManageriPUsi);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.
extern "C" void getDeviceNumberString__17cMCOverlayManagerPUsi(cMCOverlayManager* self, void* dst, int n);

static inline unsigned short* Loc_241710(char* key)
{
    cFELocale* loc = SSXApp->FELocale;
    return loc->getStringByHash(GetHashValue32(key));
}

/**
 * Builds the on-screen label for a memory-card device.
 *
 * A missing or failing device gets the localized kT_MEMOVNotDetectedPS2 text and an unformatted one
 * kT_MEMOVNotFormattedPS2, both formatted with the device number (idx + 1). A usable device shows its card
 * name, or
 * kT_MEMMemDevicePS2 when the name is empty. A formatted card with the wrong encoding leaves @p dst
 * untouched.
 *
 * @param idx  device index
 * @param dst  receives the label (16-bit string)
 */
void cMCOverlayManager::GetDeviceDisplayString(int idx, unsigned short* dst, int)
{
    unsigned short buf[0x100];
    if (mpMemCard->IsAvailable(idx))
    {
        if (mpMemCard->IsInvalid(idx) || mpMemCard->IsDamaged(idx) || mpMemCard->IsWrongDevice1(idx))
        {
            getDeviceNumberString(buf, idx);
            sprintf1_v(dst, Loc_241710("kT_MEMOVNotDetectedPS2"), buf);
        }
        else if (!mpMemCard->IsFormatted1(idx))
        {
            getDeviceNumberString(buf, idx);
            sprintf1_v(dst, Loc_241710("kT_MEMOVNotFormattedPS2"), buf);
        }
        else if (mpMemCard->IsEncodingCorrect(idx))
        {
            getDeviceNumberString(buf, idx);
            char* name = ((char*)&((&mDevices[0]))[idx].szName[0]);
            if (strlen1((unsigned short*)name) == 0)
                sprintf1_v(dst, Loc_241710("kT_MEMMemDevicePS2"), buf);
            else
                strcpy1(dst, name);
        }
    }
    else
    {
        getDeviceNumberString(buf, idx);
        sprintf1_v(dst, Loc_241710("kT_MEMOVNotDetectedPS2"), buf);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetDeviceFreeString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Prints device @p i's free space as "<iFreeSpace> Free" (str_pct_d_pct_s with str_Free, both widened) into @p out,
 * when the device is valid, formatted, correctly encoded and plugged in (mDevices[i]).
 *
 * @param i  the device
 * @param out  16-bit destination buffer
 */
void cMCOverlayManager::GetDeviceFreeString(int i, void* out)
{
    if (mDevices[i].bPluggedIn != 0 && mDevices[i].bValid != 0 && mDevices[i].bFormatted != 0
        && mDevices[i].bCorrectEncoding != 0) {
        char name[0x200];
        char path[0x200];
        strcpy3((unsigned short*)name, "Free");
        strcpy3((unsigned short*)path, "%d %s");
        sprintf1_v(out, path, mDevices[i].iFreeSpace, name);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetFreeSpace__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Returns mDevices[@p device].iFreeSpace.
 *
 * @param device  the device
 * @return its free space
 */
int cMCOverlayManager::GetFreeSpace(int device)
{
    return mDevices[device].iFreeSpace;
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetDeviceTotalString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
/**
 * Writes a device's total space as "<total> Total" into a 16-bit string, when the device is usable.
 *
 * Writes nothing unless the device is plugged in, valid, formatted and correctly encoded; the format "%d %s"
 * and "Total" are converted to 16-bit strings first.
 *
 * @param idx  index of the device record in mDevices (On Tour iDevice)
 * @param dst  destination 16-bit string
 */
void cMCOverlayManager::GetDeviceTotalString(int idx, unsigned short* dst)
{
    unsigned short str[256];
    unsigned short fmt[256];
    if (mDevices[idx].bPluggedIn == 0) return;
    if (mDevices[idx].bValid && mDevices[idx].bFormatted && mDevices[idx].bCorrectEncoding) {
        strcpy3(str, "Total");
        strcpy3(fmt, "%d %s");
        sprintf1_v(dst, fmt, mDevices[idx].iTotalSpace, str);
    }
}
#endif

struct sPad16 { char x; int pad[3]; };
extern sPad16 str_BASLUS_20772;

//100%
INCLUDE_ASM("main/memcard", getProductCode__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
/**
 * Writes the game's product code "BASLUS-20772" (str_BASLUS_20772), widened to 16 bits (strcpy3), into @p buffer.
 *
 * @param buffer  the destination
 * @param size  the buffer's size (ignored)
 */
void cMCOverlayManager::getProductCode(unsigned short* buffer, int size)
{
    strcpy3(buffer, (char*)(&str_BASLUS_20772));
}
#endif

//100%
INCLUDE_ASM("main/memcard", getMaxDevicesSupported__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Returns how many memory-card devices the manager uses, asking the card once and caching the answer.
 *
 * The card's count (card vtable slot 69) is clamped to 1, so only the first device is ever used.
 *
 * @return the number of devices (cached in mMaxDevices)
 */
int cMCOverlayManager::getMaxDevicesSupported()
{
    if (mMaxDevices < 0) {
        cMemCard* memCard = mpMemCard;
        int n = memCard->GetMaxDevices();
        mMaxDevices = n;
        if (n >= 2) {
            mMaxDevices = 1;
        }
    }
    return mMaxDevices;
}
#endif

//100%
INCLUDE_ASM("main/memcard", getDeviceState__17cMCOverlayManager);
#ifdef SKIP_ASM
struct sMovieFlags_1B20
{
    unsigned int a : 1;
    unsigned int b : 1;
    unsigned int c : 1;
    unsigned int d : 1;
    unsigned int e : 1;
    unsigned int f : 4;
    unsigned int rest : 23;
};

// PORT: the unit declares getDeviceState__17cMCOverlayManager as returning int; it really returns this 4-byte flags
// struct in $v0.
extern "C" sMovieFlags_1B20 cMCOverlayManager_getDeviceState_s(void* self)
    __asm__("getDeviceState__17cMCOverlayManager");

/**
 * Returns the status flags of the selected memory-card device.
 *
 * While another device is being checked it returns the last stored state (mCurrDeviceStateLast). Otherwise it
 * asks
 * the card and builds the flags: error, damaged, full (free space below what the save needs), no card,
 * unformatted.
 *
 * @return the device state (bits 1 error, 2 damaged, 4 full, 8 no card, 0x10 unformatted in
 *         mCurrDeviceStateLast)
 */
extern "C" sMovieFlags_1B20 cMCOverlayManager_getDeviceState_s(void* vself)
{
    cMCOverlayManager* self = (cMCOverlayManager*)vself;
    if (self->mCurrCheckDevice != self->mSelectedDevice)
        return *(sMovieFlags_1B20*)&self->mCurrDeviceStateLast;
    sMovieFlags_1B20 state = {0, 0, 0, 0, 0, 0, 0};
    state.a = self->mpMemCard->IsInvalid1();
    int isDamaged = self->mpMemCard->IsDamaged1() || self->mpMemCard->IsWrongDevice();
    state.b = isDamaged;
    int isFull = !self->mpMemCard->GetNumFiles() && self->mpMemCard->GetFreeSpace() < self->mpMemCard->SpaceRequired1();
    state.c = isFull;
    state.d = !self->mpMemCard->IsAvailable1();
    int isUnformatted = !self->mpMemCard->IsFormatted() || !self->mpMemCard->IsEncodingCorrect1();
    state.e = isUnformatted;
    state.f = 0;
    return state;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("main/memcard", updateDeviceStateMonitor__17cMCOverlayManager);
#ifdef SKIP_ASM
extern "C" int getDeviceState__17cMCOverlayManager(void* self);

/**
 * Polls the selected device's state and tells whether an unacknowledged state change is waiting.
 *
 * Stores the state from getDeviceState__17cMCOverlayManager() in mCurrDeviceStateLast. On a change, the front
 * end's callbackAcknowledgeCardStatusChange() decides whether it is acknowledged (mCurrDeviceStateAck).
 *
 * @return 1 when the current state is not acknowledged, otherwise 0
 */
int cMCOverlayManager::updateDeviceStateMonitor()
{
#ifdef HOST
    // The definition returns its 4-byte flags record, which i386 passes back through a hidden pointer; retail reads
    // the record's word from $v0.
    union {
        sMovieFlags_1B20 flags;
        int word;
    } got;
    got.flags = cMCOverlayManager_getDeviceState_s(this);
    int newState = got.word;
#else
    int newState = getDeviceState__17cMCOverlayManager(this);
#endif /* HOST */
    int changed = mCurrDeviceStateLast != newState;
    if (mCurrDeviceStateAck == 0 || changed) {
        mCurrDeviceStateLast = newState;
        if (changed) {
            mCurrDeviceStateAck = (callbackAcknowledgeCardStatusChange)(newState);
        }
        return mCurrDeviceStateAck ^ 1;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", getFileName__17cMCOverlayManageriPUsi);
#ifdef SKIP_ASM
extern char str_REP[];

/**
 * Writes the three-letter name of file type @p mode, widened to 16 bits, into @p buf: "REP" (kMCFileType_Replay),
 * "GAM" (kMCFileType_Profile) or "SET" (kMCFileType_Settings); other types leave it untouched.
 *
 * @param mode  the file type (tMCFileType)
 * @param buf  16-bit destination buffer
 */
void cMCOverlayManager::getFileName(int mode, unsigned short* buf, int)
{
    switch (mode) {
    case kMCFileType_Replay:
        strcpy3(buf, str_REP);
        break;
    case kMCFileType_Profile:
        strcpy3(buf, "GAM");
        break;
    case kMCFileType_Settings:
        strcpy3(buf, "SET");
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", func_00241DC0);
#ifdef SKIP_ASM
/**
 * Returns 0x30 (the character '0').
 *
 * @return 0x30
 */
extern "C" int func_00241DC0(void) {
    return 0x30;
}
#endif

//100%
INCLUDE_ASM("main/memcard", getDeviceNumberString__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
extern "C" void sprintf1(void* dst, void* src, int n);

/**
 * Writes a device's number for display ("1", "2", ...) as a wide string.
 *
 * @param dst  the destination wide-string buffer
 * @param n    the zero-based device index; the text shows @p n + 1
 */
void cMCOverlayManager::getDeviceNumberString(unsigned short* dst, int n)
{
    unsigned short buf[256];
    strcpy3(buf, "%d");
    sprintf1(dst, buf, n + 1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetMessage__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline unsigned short* Loc_00241E18(char* key)
{
    cFELocale* obj = SSXApp->FELocale;
    return obj->getStringByHash(GetHashValue32(key));
}

static inline void SetText_00241E18(void* out, char* key, void* arg)
{
    unsigned short* str = Loc_00241E18(key);
    sprintf1_v(out, str, arg);
}

/**
 * Fills a wide-string buffer with the status message for the memory card manager's current state.
 *
 * Starts from an empty string, gets the device number text (getDeviceNumberString__17cMCOverlayManagerPUsi) and, by
 * state (+0x130), formats
 * kT_MEMFECheckingCardPS2, kT_MEMOVNotDetectedPS2, kT_MEMFormattingPS2, kT_MEMOVSaveSavingPS2NGC or
 * kT_MEMOVLoadingPS2NGC with it, or copies kT_MEMDeletingPS2; kMCOverlay_FileExists and others leave it empty.
 *
 * @param out  the destination wide-string buffer
 */
void cMCOverlayManager::GetMessage(unsigned short* out, int)
{
    unsigned short num[256];
    unsigned short num2[256];
    strcpy3(out, "");
    getDeviceNumberString(num, mSelectedDevice);
    switch (mState) {
    case kMCOverlay_Idle: case kMCOverlay_CheckCardsWait: case kMCOverlay_CheckCards: case kMCOverlay_ReadingCard:
    case kMCOverlay_Save: case kMCOverlay_PreSaveFile: case kMCOverlay_Load:
    case kMCOverlay_InitCardsCheck: case kMCOverlay_InitCardsCheckDone: case kMCOverlay_InitFileCheck:
    case kMCOverlay_InitFileCheckDone: case kMCOverlay_InitFileCheckWait: case kMCOverlay_InitFileCheckDevice:
        SetText_00241E18(out, "kT_MEMFECheckingCardPS2", num);
        break;
    case kMCOverlay_NoCardsError:
        getDeviceNumberString(num2, mSelectedDevice);
        SetText_00241E18(out, "kT_MEMOVNotDetectedPS2", num2);
        break;
    case kMCOverlay_FormatConfirm: case kMCOverlay_FormatProgress:
    case kMCOverlay_InitFormatConfirm: case kMCOverlay_InitFormatProgress:
        SetText_00241E18(out, "kT_MEMFormattingPS2", num);
        break;
    case kMCOverlay_CreateFile: case kMCOverlay_SaveFile: case kMCOverlay_SaveProgress: case kMCOverlay_SaveClosing:
        SetText_00241E18(out, "kT_MEMOVSaveSavingPS2NGC", num);
        break;
    case kMCOverlay_LoadStart: case kMCOverlay_LoadProgress: case kMCOverlay_LoadClosing: case kMCOverlay_LoadDoneWait:
        SetText_00241E18(out, "kT_MEMOVLoadingPS2NGC", num);
        break;
    case kMCOverlay_DeleteProgress: case kMCOverlay_DeleteDoneWait: case kMCOverlay_InitDeleteProgress:
        strcpy1(out, Loc_00241E18("kT_MEMDeletingPS2"));
        break;
    case kMCOverlay_FileExists:
        break;
    }
}
#endif

extern "C" void GatherDeviceInfo1__17cMCOverlayManageri(void*, int);

//100%
INCLUDE_ASM("main/memcard", GatherDeviceInfo__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Refreshes the info record of the device being checked (mCurrCheckDevice) through GatherDeviceInfo1().
 */
void cMCOverlayManager::GatherDeviceInfo()
{
    GatherDeviceInfo1(mCurrCheckDevice);
}
#endif

//100%
INCLUDE_ASM("main/memcard", InitiateFileCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Starts looking for the game's files on the card: calls callbackSysRecheckFile and moves to a file-check
 * state.
 *
 * Goes to InitFileCheck (51) when the card is idle, otherwise InitFileCheckWait (53).
 */
void cMCOverlayManager::InitiateFileCheck()
{
    cMemCard* memCard;
    (callbackSysRecheckFile)();
    memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetState(51);
    } else {
        SetState(53);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", RecheckCard__17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Starts a fresh card check: clears mCheckCard and moves to CheckCardsWait (2), or CheckCards (3) if the card
 * is busy.
 */
void cMCOverlayManager::RecheckCard()
{
    cMemCard* memCard;
    mCheckCard = 0;
    memCard = mpMemCard;
    if (memCard->IsBusy() == 0) {
        SetState(2);
    } else {
        SetState(3);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GatherDeviceInfo1__17cMCOverlayManageri);
#ifdef SKIP_ASM
/**
 * Refreshes the record for one memory-card device from the card.
 *
 * Marks the device valid, formatted, correctly encoded and plugged in, then clears whichever flag the card
 * contradicts and stops there. For a usable card it reads the card's name (100 characters), and for the
 * device
 * being checked (mCurrCheckDevice) also its free space.
 *
 * @param i  device index
 */
void cMCOverlayManager::GatherDeviceInfo1(int i)
{
    mDevices[i].bValid = 1;
    char* bb = (char*)&mDevices[0].bFormatted;
    int* pb = (int*)(bb + i * 0xE0);
    char* bc = (char*)&mDevices[0].bCorrectEncoding;
    int* pc = (int*)(bc + i * 0xE0);
    *pb = 1;
    *pc = 1;
    char* name = (char*)mDevices[i].szName;
    mDevices[i].bPluggedIn = 1;
    MEM_fill(name, 0, 200);
    if (mpMemCard->IsInvalid(i) || mpMemCard->IsDamaged(i) || mpMemCard->IsWrongDevice1(i))
    {
        mDevices[i].bValid = 0;
        return;
    }
    if (!mpMemCard->IsFormatted1(i))
    {
        *pb = 0;
        return;
    }
    if (!mpMemCard->IsEncodingCorrect(i))
    {
        *pc = 0;
        return;
    }
    if (i == mCurrCheckDevice)
        mDevices[mCurrCheckDevice].iFreeSpace = mpMemCard->GetFreeSpace();
    mpMemCard->GetDeviceName(i, (unsigned short*)name, 100);
}
#endif

//100%
INCLUDE_ASM("main/memcard", __17cMCOverlayManager);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
void cMCOverlayManager_CallbackMemcard(void*) __asm__("CallbackMemcard__17cMCOverlayManager");
void cMCOverlayManager_CallbackFalse(void*) __asm__("CallbackFalse__17cMCOverlayManager");
void cMCOverlayManager_CallbackTrue(void*) __asm__("CallbackTrue__17cMCOverlayManager");
void cMCOverlayManager_Callbackpdate(void*) __asm__("Callbackpdate__17cMCOverlayManager");

#if RETAIL_VTABLES
/**
 * Constructs the memory-card overlay manager: resets every state field and installs the default callbacks.
 *
 * Sets mFileType 2 and SetAction(1), and fills the 45 front-end callback slots with stubs that do nothing or
 * return 0 or 1, as fitting each slot. The device records are zeroed and mMaxDevices is -1 (not yet asked).
 *
 * @return @p self
 */
extern "C" void* __17cMCOverlayManager(cMCOverlayManager* self)
{
    int* w = (int*)self;
    void** callbacks = (void**)self;
    cMCOverlayManager_sdevice* dev = self->mDevices;
    w[45] = 2;
    w[47] = 0;
    w[0x30] = 0;
    w[49] = 0;
    w[466] = (int)cMCOverlayManager_vtbl;
    self->SetAction(kMCOVAction_DeviceSelect);
    w[76] = 0;
    w[0x3E] = 0;
    w[0x3F] = -1;
    w[67] = 0;
    w[65] = 0;
    w[66] = 0;
    w[50] = 0;
    w[51] = 0;
    w[52] = 0;
    w[53] = 0;
    w[54] = 0;
    w[0x38] = 0;
    w[0x3C] = 0;
    w[58] = 0;
    w[57] = 0;
    w[61] = 0;
    w[55] = 0;
    w[59] = 0;
    w[265] = -1;
    w[0x40] = 0;
    w[75] = 0;
    w[70] = 0;
    w[71] = 0;
    w[72] = 0;
    w[73] = 0;
    w[74] = 1;
    self->mFlash = 1.0f;
    self->mFlashStep = 0.01667f;
    MEM_fill(dev, 0, 0xE0);
    w[273] = -1;
    w[266] = 0;
    w[267] = 0;
    w[271] = 0;
    w[272] = 0;
    MEM_fill(w + 0x8D, 0, 66);
    w[269] = 0;
    w[207] = 5;
    w[208] = 0;
    w[206] = 0;
    cMCOverlayManager::mSaveInProgress = 0;
    w[270] = 0;
    callbacks[0] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[1] = (void*)cMCOverlayManager_Callbackpdate;
    callbacks[2] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[3] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[4] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[5] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[6] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[7] = (void*)cMCOverlayManager_Callbackpdate;
    callbacks[8] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[9] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[10] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[11] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[12] = (void*)cMCOverlayManager_CallbackTrue;
    callbacks[13] = (void*)cMCOverlayManager_CallbackTrue;
    callbacks[14] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[15] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[16] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[17] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[18] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[19] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[20] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[21] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[22] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[23] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[24] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[25] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[26] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[27] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[28] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[29] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[30] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[31] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[32] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[33] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[34] = (void*)cMCOverlayManager_CallbackFalse;
    callbacks[35] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[36] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[37] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[38] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[39] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[40] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[41] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[42] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[43] = (void*)cMCOverlayManager_CallbackMemcard;
    callbacks[44] = (void*)cMCOverlayManager_CallbackFalse;
    for (int i = 0; i < 1; i++) {   // every device record (mDevices has one)
        MEM_fill(&dev[i], 0, 0xE0);
    }
    return ((void*)self);
}
#else
// The default callback stubs (main/all_in_one_main) under the types of the slots they fill: a void slot's, a bool
// slot's
// and an int-argument slot's.
void cMCOverlayManager_noAction() __asm__("CallbackMemcard__17cMCOverlayManager");
int cMCOverlayManager_returnFalse() __asm__("CallbackFalse__17cMCOverlayManager");
bool cMCOverlayManager_readNotDone() __asm__("CallbackFalse__17cMCOverlayManager");
int cMCOverlayManager_returnTrue() __asm__("CallbackTrue__17cMCOverlayManager");
int cMCOverlayManager_returnFalseFor(int) __asm__("CallbackFalse__17cMCOverlayManager");
bool cMCOverlayManager_noProgress(int) __asm__("Callbackpdate__17cMCOverlayManager");

/**
 * Constructs the memory-card overlay manager: resets every state field and installs the default callbacks.
 *
 * Sets mFileType 2 and SetAction(1), and fills the 45 front-end callback slots with stubs that do nothing or
 * return 0 or 1, as fitting each slot. The device records are zeroed and mMaxDevices is kMaxDevicesUnknown.
 */
cMCOverlayManager::cMCOverlayManager() : mFileType(2), mSave(0), mDelete(0), mFormatPressedBuffered(0)
{
    SetAction(kMCOVAction_DeviceSelect);
    mState = 0;
    mFileCursor = 0;
    mSaveProfileID = -1;
    mProgress = 0.0f;
    mStackDepth = 0;
    mDisplayWaitTicks = 0;
    mCardChanged = 0;
    mSaveOk = 0;
    mLoadOk = 0;
    mDeleteOk = 0;
    mCancelOk = 0;
    mGetDir = 0;
    mSize = 0;
    mLoadedSize = 0;
    mSavedSize = 0;
    mCheckSize = 0;
    mSaved = 0;
    mMaxFiles = 0;
    mMaxDevices = kMaxDevicesUnknown;
    mWrapItems = 0;
    mRetryToInit = 0;
    mWriteInProgress = 0;
    mPollForFullCard = 0;
    mPollForUnformatted = 0;
    mPollForNoCard = 0;
    mShowCardChangeNotify = 1;
    mFlash = 1.0f;
    mFlashStep = 0.01667f;
    MEM_fill(mDevices, 0, sizeof(mDevices));
    mLastMountedDevice = -1;
    mSelectedDevice = 0;
    mCurrCheckDevice = 0;
    mCurrDeviceStateLast = 0;
    mCurrDeviceStateAck = 0;
    MEM_fill(mActiveTitleString, 0, sizeof(mActiveTitleString));
    mpMemCard = 0;
    mCheckDeviceTicks = 5;
    mCheckAllowed = 0;
    mCheckCard = 0;
    cMCOverlayManager::mSaveInProgress = 0;
    mCurrDeleteFile = 0;
    callbackWriteStart = cMCOverlayManager_noAction;
    callbackWriteUpdate = cMCOverlayManager_noProgress;
    callbackWriteEnd = cMCOverlayManager_noAction;
    callbackSaveSuccess = cMCOverlayManager_noAction;
    callbackConfirmSaveFailed = cMCOverlayManager_noAction;
    callbackLoadStart = cMCOverlayManager_noAction;
    callbackReadStart = cMCOverlayManager_noAction;
    callbackReadUpdate = cMCOverlayManager_noProgress;
    callbackReadEnd = cMCOverlayManager_readNotDone;
    callbackConfirmLoadFailed = cMCOverlayManager_noAction;
    callbackReadSuccess = cMCOverlayManager_noAction;
    callbackReadFailed = cMCOverlayManager_noAction;
    callbackDeleteDone = cMCOverlayManager_returnTrue;
    callbackDeleteFailed = cMCOverlayManager_returnTrue;
    callbackFileNotFound = cMCOverlayManager_noAction;
    callbackConfirmNoCards = cMCOverlayManager_noAction;
    callbackFileCorrupt = cMCOverlayManager_noAction;
    callbackConfirmOverwrite = cMCOverlayManager_noAction;
    callbackConfirmFormat = cMCOverlayManager_noAction;
    callbackConfirmFormatFail = cMCOverlayManager_noAction;
    callbackConfirmFormatDone = cMCOverlayManager_noAction;
    callbackConfirmDelete = cMCOverlayManager_noAction;
    callbackConfirmInvalidCard = cMCOverlayManager_noAction;
    callbackConfirmNoFreeBlocks = cMCOverlayManager_noAction;
    callbackConfirmSaveTooBig = cMCOverlayManager_noAction;
    callbackIsSavePressed = cMCOverlayManager_returnFalse;
    callbackIsDeletePressed = cMCOverlayManager_returnFalse;
    callbackIsCancelPressed = cMCOverlayManager_returnFalse;
    callbackIsOverwritePressed = cMCOverlayManager_returnFalse;
    callbackIsDeviceSelected = cMCOverlayManager_returnFalse;
    callbackIsLoadPressed = cMCOverlayManager_returnFalse;
    callbackIsNextDevicePressed = cMCOverlayManager_returnFalse;
    callbackIsPrevDevicePressed = cMCOverlayManager_returnFalse;
    callbackIsRetryPressed = cMCOverlayManager_returnFalse;
    callbackIsFormatPressed = cMCOverlayManager_returnFalse;
    callbackSaveFileCorrupt = cMCOverlayManager_noAction;
    callbackCardsChecked = cMCOverlayManager_noAction;
    callbackFileChecked = cMCOverlayManager_noAction;
    callbackDisplayNoFiles = cMCOverlayManager_noAction;
    callbackDisplayNoCards = cMCOverlayManager_noAction;
    callbackFileExists = cMCOverlayManager_noAction;
    callbackLoadReady = cMCOverlayManager_noAction;
    callbackCardChanged = cMCOverlayManager_noAction;
    callbackSysRecheckFile = cMCOverlayManager_noAction;
    callbackAcknowledgeCardStatusChange = cMCOverlayManager_returnFalseFor;
    for (int i = 0; i < 1; i++) {   // every device record (mDevices has one)
        MEM_fill(&mDevices[i], 0, sizeof(mDevices[i]));
    }
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C caller (getManager).
 *
 * @param self  memory for the manager
 * @return the manager (@p self)
 */
extern "C" void* __17cMCOverlayManager(cMCOverlayManager* self)
{
    return new (self) cMCOverlayManager;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("main/memcard", _$_17cMCOverlayManager);
#ifdef SKIP_ASM
/**
 * Destroys the memory-card overlay manager: clears the save-in-progress flag (cMCOverlayManager::mSaveInProgress) and
 * frees the object when asked.
 */
cMCOverlayManager::~cMCOverlayManager()
{
    cMCOverlayManager::mSaveInProgress = 0;
}
#endif
