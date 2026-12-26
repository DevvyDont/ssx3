#include "vtable.h"
#include "common.h"
#include "movie/mcoverlaymanager.h"
#include "main/ssxapp.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "be/beintsavefile.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "util/bxps2memcard.h"
#include "util/string16.h"
#include "mem/memfill.h"

//99.53%
INCLUDE_ASM("main/memcard", cMCOverlayManager_getManager__Fv);
#ifdef SKIP_ASM
cMCOverlayManager* cMCOverlayManager_getManager()
{
    if (cMCOverlayManager::instance == 0) {
        cMCOverlayManager::instance = new ("MCManager", 0, 0) cMCOverlayManager;
    }
    return cMCOverlayManager::instance;
}
#endif

// mFlash moves by this much every tick.
static const float kFlashStep = 0.01667f;

//100%
INCLUDE_ASM("main/memcard", hasManager__17cMCOverlayManager);
#ifdef SKIP_ASM
bool cMCOverlayManager::hasManager()
{
    return instance != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", purge__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::purge()
{
    delete instance;
    instance = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isManagerDone__17cMCOverlayManager);
#ifdef SKIP_ASM
bool cMCOverlayManager::isManagerDone()
{
    return mState == kMCOverlay_Done;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isManagerLoaded__17cMCOverlayManager);
#ifdef SKIP_ASM
bool cMCOverlayManager::isManagerLoaded()
{
    return mState == kMCOverlay_LoadDone;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isManagerSaved__17cMCOverlayManager);
#ifdef SKIP_ASM
int cMCOverlayManager::isManagerSaved()
{
    return mSaved;
}
#endif

//100%
INCLUDE_ASM("main/memcard", isSaveInProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
bool cMCOverlayManager::isSaveInProgress()
{
    return mSaveInProgress != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", hasCardStatusCriticalError__17cMCOverlayManager);
#ifdef SKIP_ASM
// Anything but a full card or a broken file.
bool cMCOverlayManager::hasCardStatusCriticalError()
{
    sDeviceState state = mCurrDeviceStateLast;
    state.bFull = 0;
    state.iFirstCorruptFile = 0;
    return state.stateReg != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", readSetFileType__17cMCOverlayManager11tMCFileType);
#ifdef SKIP_ASM
// What will be read: which files belong to it, how many there can be and how large they are.
void cMCOverlayManager::readSetFileType(tMCFileType type)
{
    unsigned short desc[256];
    unsigned short name[256];
    unsigned short fmt[256];
    mFileType = type;
    SetAction(kMCOVAction_DeviceSelect);
    mSaveProfileID = -1;
    mSave = false;
    if (mFileType == kMCFileType_Replay) {
        mMaxFiles = kMaxReplayFiles;
        mpMemCard->SetDataSize(kReplayFileSize);
    } else if (mFileType == kMCFileType_Profile) {
        mMaxFiles = kMaxProfileFiles;
        cBE::getBE()->getInterface(kInt_Save);
        int size = cBESaveInterface::getSaveProfileSize();
        mpMemCard->SetDataSize(size);
    } else {
        mMaxFiles = 1;
        cBE::getBE()->getInterface(kInt_Save);
        int size = cBESaveInterface::getSaveGameSize();
        mpMemCard->SetDataSize(size);
    }
    strcpy3(fmt, "%s-%s*");
    getProductCode(desc, 0x200);
    getFileName(mFileType, name, 0x100);
    sprintf1(mMatch, fmt, desc, name);
}
#endif

//100%
INCLUDE_ASM("main/memcard", readFile__17cMCOverlayManageriPci);
#ifdef SKIP_ASM
void cMCOverlayManager::readFile(int file, char* data, int size)
{
    mpMemCard->StartFileSlotRead(file, (int)data, size);
    mLoadedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", readClose__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::readClose()
{
    mpMemCard->SetReadClose();
}
#endif

//100%
INCLUDE_ASM("main/memcard", readSetSize__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::readSetSize(int size)
{
    mpMemCard->SetDataSize(size);
    mSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", writeSetFileType__17cMCOverlayManager11tMCFileTypei);
#ifdef SKIP_ASM
// The same for a file that will be written; profileId is the profile's, or -1.
void cMCOverlayManager::writeSetFileType(tMCFileType type, int profileId)
{
    unsigned short desc[256];
    unsigned short name[256];
    unsigned short fmt[256];
    mFileType = type;
    SetAction(kMCOVAction_DeviceSelect);
    mSaveProfileID = profileId;
    mSave = true;
    if (mFileType == kMCFileType_Replay) {
        mMaxFiles = kMaxReplayFiles;
        mpMemCard->SetDataSize(kReplayFileSize);
    } else if (mFileType == kMCFileType_Profile) {
        mMaxFiles = kMaxProfileFiles;
        cBE::getBE()->getInterface(kInt_Save);
        int size = cBESaveInterface::getSaveProfileSize();
        mpMemCard->SetDataSize(size);
    } else {
        mMaxFiles = 1;
        cBE::getBE()->getInterface(kInt_Save);
        int size = cBESaveInterface::getSaveGameSize();
        mpMemCard->SetDataSize(size);
    }
    strcpy3(fmt, "%s-%s*");
    getProductCode(desc, 0x200);
    getFileName(mFileType, name, 0x100);
    sprintf1(mMatch, fmt, desc, name);
}
#endif

//100%
INCLUDE_ASM("main/memcard", writeClose__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::writeClose()
{
    if (mWriteInProgress) {
        mpMemCard->SetWriteClose();
    }
}
#endif

//99.29%
INCLUDE_ASM("main/memcard", writeSetSize__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::writeSetSize(int size)
{
    readSetSize(size);
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetTitleString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
// A file's title without the game's name: "REP1", the options' text, "GAM1".
void cMCOverlayManager::GetTitleString(int file, unsigned short* title)
{
    unsigned short name[128];
    unsigned short fmt[256];
    switch (mFileType) {
    case kMCFileType_Replay:
        strcpy3(fmt, "%s%d");
        getFileName(mFileType, name, 0x80);
        sprintf1(title, fmt, name, file + 1);
        break;
    case kMCFileType_Settings:
        strcpy1(title, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVGameOptions")));
        break;
    case kMCFileType_Profile:
        strcpy3(fmt, "%s%d");
        getFileName(mFileType, name, 0x80);
        sprintf1(title, fmt, name, file + 1);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", setTitleString__17cMCOverlayManageri);
#ifdef SKIP_ASM
extern char str_SSX_3_pct_s[];

// The title the console's browser shows for the file: the game's name, then the replay, the profile's name or the
// options.
void cMCOverlayManager::setTitleString(int file)
{
    unsigned short out[256];
    unsigned short title[256];
    unsigned short fmt[256];
    unsigned short name[256];
    GetTitleString(file, title);
    strcpy3(fmt, str_SSX_3_pct_s);
    switch (mFileType) {
    case kMCFileType_Replay:
        sprintf1(title, fmt, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_MEMFileNameReplay")));
        sprintf1(out, title, file);
        break;
    case kMCFileType_Profile: {
        cBENewPlayerInterface* newPlayer = (cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer);
        strcpy3(name, newPlayer->getPlayerName(mSaveProfileID));
        sprintf1(out, fmt, name);
        break;
    }
    default:
        strcpy1(title, SSXApp->FELocale->getStringByHash(GetHashValue32("kT_OVGameOptions")));
        sprintf1(out, fmt, title);
        break;
    }
    mpMemCard->SetTitleString(out);
    strcpy1(mActiveTitleString, out);
}
#endif

//100%
INCLUDE_ASM("main/memcard", SetState__17cMCOverlayManageri);
#ifdef SKIP_ASM
// Enters a state. The front end's callback shows it; the states that work the card start that here, and their Update
// function waits for it.
void cMCOverlayManager::SetState(int state)
{
    unsigned short name[256];
    unsigned short code[256];
    unsigned short fmt[256];
    switch (state) {
    case kMCOverlay_Done:
        mSaveInProgress = false;
        SetAction(kMCOVAction_DeviceSelect);
        mFormatPressedBuffered = false;
        mSaveProfileID = -1;
        mSave = false;
        mDelete = false;
        break;
    case kMCOverlay_InitCardsCheck:
        mCardChanged = false;
        checkDevice(mSelectedDevice);
        mCheckCard = true;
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
        mCardChanged = false;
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
        mFlashStep = kFlashStep;
        break;
    case kMCOverlay_CheckCards:
        if (!mpMemCard->IsBusy() && !mCheckCard) {
            mpMemCard->CheckDevice(mSelectedDevice);
            mCheckCard = true;
        }
        break;
    case kMCOverlay_DeleteConfirm:
        mDelete = true;
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        callbackConfirmDelete();
        break;
    case kMCOverlay_ReadingCard:
        mCardChanged = false;
        mpMemCard->GetDir1(mMatch);
        break;
    case kMCOverlay_FormatProgress:
        mSaveInProgress = true;
        mpMemCard->Format();
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        mDisplayWaitTicks = 120;
        break;
    case kMCOverlay_PreSaveFile:
        mSaveInProgress = true;
        setTitleString(mFileCursor);
        mProgress = 0;
        mSavedSize = 0;
        mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_LoadDone:
        mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_PreSaveFileDelete:
        mDelete = true;
        mSaveInProgress = true;
        mpMemCard->DeleteFileSlot(mFileCursor);
        break;
    case kMCOverlay_CreateFile:
        if (mFileType == kMCFileType_Replay) {
            getFileName(kMCFileType_Replay, name, 0x100);
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(code, 0x100);
            sprintf1(mFileName, fmt, code, name, mFileCursor + 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        } else if (mFileType == kMCFileType_Settings) {
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(name, 0x200);
            getFileName(kMCFileType_Settings, code, 0x200);
            sprintf1(mFileName, fmt, name, code, 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        } else {
            getFileName(kMCFileType_Profile, name, 0x100);
            strcpy3(fmt, "%s-%s%04d");
            getProductCode(code, 0x100);
            sprintf1(mFileName, fmt, code, name, mFileCursor + 1);
            mpMemCard->SetFileSlotInfo("data/icon", 0);
        }
        mSaveInProgress = true;
        mWriteInProgress = true;
        mpMemCard->CreateFileSlot1(mFileName);
        break;
    case kMCOverlay_SaveProgress:
        mDisplayWaitTicks = 60;
        callbackWriteStart();
        break;
    case kMCOverlay_LoadStart:
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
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
        mDelete = true;
        mSaveInProgress = true;
        mDisplayWaitTicks = 60;
        mpMemCard->DeleteFileSlot(mFileCursor);
        break;
    case kMCOverlay_DeleteDone:
        mDelete = false;
        mSaveInProgress = false;
        break;
    case kMCOverlay_DeleteFailed:
        mDelete = false;
        callbackDeleteFailed();
        mSaveInProgress = false;
        break;
    case kMCOverlay_SaveDone:
        mSaveInProgress = false;
        mSaved = true;
        mSaveProfileID = -1;
        break;
    case kMCOverlay_FormatConfirm:
        callbackConfirmFormat();
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        break;
    case kMCOverlay_FormatFailed:
        callbackConfirmFormatFail();
        mSaveInProgress = false;
        break;
    case kMCOverlay_OverwriteConfirm:
        callbackConfirmOverwrite();
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        break;
    case kMCOverlay_SaveFailed:
        callbackConfirmSaveFailed();
        mSaveInProgress = false;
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
        mSaveInProgress = false;
        break;
    case kMCOverlay_InitFormatProgress:
        mSaveInProgress = true;
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        mDisplayWaitTicks = 120;
        mpMemCard->Format();
        break;
    case kMCOverlay_InitFormatFailed:
        callbackConfirmFormatFail();
        mSaveInProgress = false;
        break;
    case kMCOverlay_InitFormatDone:
        callbackConfirmFormatDone();
        mSaveInProgress = false;
        break;
    case kMCOverlay_InitDeleteConfirm:
        callbackConfirmDelete();
        mSaveInProgress = false;
        break;
    case kMCOverlay_InitDeleteProgress:
        mSaveInProgress = true;
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        mDisplayWaitTicks = 60;
        mCurrDeleteFile = 0;
        break;
    case kMCOverlay_CardInvalid:
    case kMCOverlay_CardDamaged:
        callbackConfirmInvalidCard();
        break;
    case kMCOverlay_InitDeleteFailed:
    case kMCOverlay_InitDeleteDone:
        mSaveInProgress = false;
        break;
    case kMCOverlay_FileExists:
        callbackFileExists();
        mSaveInProgress = false;
        break;
    case kMCOverlay_CardChanged:
        callbackCardChanged();
        mSaveInProgress = false;
        break;
    }
    mState = state;
}
#endif

//100%
INCLUDE_ASM("main/memcard", SetAction__17cMCOverlayManager23tMCOverlayManagerAction);
#ifdef SKIP_ASM
void cMCOverlayManager::SetAction(tMCOverlayManagerAction mode)
{
    mAction = mode;
    switch (mode) {
    case kMCOVAction_LoadSave:
        break;
    case kMCOVAction_DeviceSelect:
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        mDisplayWaitTicks = 60;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerGainState__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::ManagerGainState()
{
    mpMemCard = cMemCard::CreateInstance();
    mStackDepth = 0;
    mFlash = 1.0f;
    mFlashStep = kFlashStep;
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerLoseState__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::ManagerLoseState()
{
    cMemCard::DeleteInstance(mpMemCard);
    mpMemCard = 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", update__17cMCOverlayManager);
#ifdef SKIP_ASM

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
// Until the card is known: the checks from kMCOverlay_InitCardsCheck on, or a plain check.
void cMCOverlayManager::managerDeviceSelectUpdate()
{
    mpMemCard->Update();
    if (mCheckCard) {
        if (mpMemCard->IsBusy()) {
            return;
        }
        mCheckCard = false;
    }
    if (mMaxDevices == kMaxDevicesUnknown) {
        mMaxDevices = getMaxDevicesSupported();
    }
    if (!mpMemCard->IsBusy()) {
        SetAction(kMCOVAction_LoadSave);
        bool isIdle = !(isState(kMCOverlay_InitCardsCheck) || isState(kMCOverlay_InitCardsCheckDone)
                        || isState(kMCOverlay_InitFileCheck) || isState(kMCOverlay_InitFileCheckDone)
                        || isState(kMCOverlay_InitFileCheckDevice));
        if (isIdle) {
            SetState(kMCOverlay_CheckCards);
        }
    }
    if (mState == kMCOverlay_InitCardsCheck) {
        UpdateInitCardsCheck();
    } else if (mState == kMCOverlay_InitFileCheck) {
        UpdateInitFileCheck();
    } else if (mState == kMCOverlay_InitFileCheckDevice) {
        UpdateInitFileCheckDevice();
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", isLoadCardStatusErrorUnacknowledged__17cMCOverlayManager);
#ifdef SKIP_ASM
// An error the player has not seen yet, but for those a load can live with.
bool cMCOverlayManager::isLoadCardStatusErrorUnacknowledged()
{
    sDeviceState state = mCurrDeviceStateLast;
    state.bFull = 0;
    state.bUnformatted = 0;
    return !mCurrDeviceStateAck && state.stateReg != 0;
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerLoadSaveUpdate__17cMCOverlayManager);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// FAKEMATCH: the empty `do { } while (0)` of an assert that is compiled out (perhaps EA's; without it 99.28%).
#define ASSERT(cond) do { } while (0)
static inline bool isState(cMCOverlayManager* manager, int state)
{
    ASSERT(state > 0);
    return manager->mState == state;
}

static inline bool isAlive(cMCOverlayManager* manager)
{
    return !(isState(manager, kMCOverlay_SaveFailed) || isState(manager, kMCOverlay_LoadFailed)
             || isState(manager, kMCOverlay_LoadCorrupt) || isState(manager, kMCOverlay_DeleteFailed)
             || isState(manager, kMCOverlay_FormatFailed));
}

static inline bool canCheckDevice(cMCOverlayManager* manager)
{
    return !(isState(manager, kMCOverlay_SaveFailed) || isState(manager, kMCOverlay_LoadFailed)
             || isState(manager, kMCOverlay_LoadCorrupt) || isState(manager, kMCOverlay_DeleteFailed)
             || isState(manager, kMCOverlay_FormatFailed) || isState(manager, kMCOverlay_InitCardsCheck)
             || isState(manager, kMCOverlay_InitCardsCheckDone) || isState(manager, kMCOverlay_InitFileCheck)
             || isState(manager, kMCOverlay_InitFileCheckDone) || isState(manager, kMCOverlay_InitFileCheckWait)
             || isState(manager, kMCOverlay_InitFileCheckDevice) || manager->mLastCheckDevice < 0);
}

static inline void canSave(cMCOverlayManager* manager, int& result)
{
    result = manager->mpMemCard->IsAvailable1() && !manager->mpMemCard->IsFileSlotBroken(manager->mFileCursor)
             && !manager->mpMemCard->IsFileSlotDisabled(manager->mFileCursor);
}

static inline void canLoad(cMCOverlayManager* manager, int& result)
{
    result = manager->mpMemCard->IsFormatted() && manager->mpMemCard->IsEncodingCorrect1()
             && !manager->mpMemCard->IsDamaged1() && !manager->mpMemCard->IsWrongDevice()
             && manager->mpMemCard->HasFileName(manager->mFileCursor)
             && !manager->mpMemCard->IsFileSlotBroken(manager->mFileCursor)
             && !manager->mpMemCard->IsFileSlotDisabled(manager->mFileCursor);
}

// Looks after the card (what may be done with it, whether it was pulled out or changed) and runs the state.
void cMCOverlayManager::ManagerLoadSaveUpdate()
{
    if (mState == kMCOverlay_Done)
        return;
    mSaveOk = false;
    mLoadOk = false;
    mDeleteOk = false;
    mCancelOk = false;
    mpMemCard->Update();
    if (mpMemCard->IsBusy() || isAlive(this)) {
        if (mState == kMCOverlay_Save || mState == kMCOverlay_Load) {
            mCancelOk = true;
            canSave(this, mSaveOk);
            canLoad(this, mLoadOk);
            if (mState == kMCOverlay_Load)
                mDeleteOk = false;
            else
                mDeleteOk = mpMemCard->HasFileName(mFileCursor);
        }
        if (mpMemCard->CardChanged()) {
            mCardChanged = true;
            mpMemCard->ClearCardChanged();
        }
    }
    if (!mpMemCard->IsBusy()) {
        if (canCheckDevice(this)) { // did a card come or go?
            int idx = mLastCheckDevice;
            if (mDevices[idx].bPluggedIn == 0) {
                if (mpMemCard->IsAvailable(idx)) {
                    if (mLastCheckDevice == mSelectedDevice) {
                        SetState(kMCOverlay_InitCardsCheck);
                    } else {
                        GatherDeviceInfo1(mLastCheckDevice);
                    }
                } else {
                    MEM_fill(&mDevices[mLastCheckDevice], 0, sizeof(mDevices[0]));
                    if (mSelectedDevice == mLastCheckDevice && !callbackIsDeviceSelected()
                        && !callbackIsSavePressed() && !callbackIsLoadPressed() && !callbackIsDeletePressed()
                        && !callbackIsFormatPressed() && !mSave && !mDelete
                        && !callbackIsLoadPressed())
                        OnHighlightNextDevice();
                }
            } else {
                if (!mpMemCard->IsAvailable(idx))
                    MEM_fill(&mDevices[mLastCheckDevice], 0, sizeof(mDevices[0]));
                else
                    GatherDeviceInfo1(mLastCheckDevice);
            }
        }
    }
    if (!mpMemCard->IsBusy()) {
        if (mCheckCard) {
            mCheckCard = false;
            mCheckDeviceTicks = 5;
        }
        if (mState == kMCOverlay_Save || mState == kMCOverlay_Load) {
            if (callbackIsNextDevicePressed()) {
                int old = mSelectedDevice;
                OnHighlightNextDevice();
                if (old != mSelectedDevice)
                    InitiateFileCheck();
            } else if (callbackIsPrevDevicePressed()) {
                int old = mSelectedDevice;
                OnHighlightPrevDevice();
                if (old != mSelectedDevice)
                    InitiateFileCheck();
            }
        }
    }
    // While the player is asked something, look every few ticks whether another card was put in.
    int isTimeToCheck = 0;
    if (mState == kMCOverlay_Save || mState == kMCOverlay_SaveCorrupt || mState == kMCOverlay_SaveFailed
        || mState == kMCOverlay_Load || mState == kMCOverlay_NoCardsError || mState == kMCOverlay_NoFreeBlocks
        || mState == kMCOverlay_DeleteConfirm || mState == kMCOverlay_OverwriteConfirm
        || mState == kMCOverlay_FormatConfirm) {
        mCheckDeviceTicks--;
        if (!mCheckCard && mCheckDeviceTicks <= 0)
            isTimeToCheck = mpMemCard->IsBusy() == 0;
    }
    if (isTimeToCheck) {
        bool changed = false;
        for (int i = 0; i < getMaxDevicesSupported(); i++) {
            if (mpMemCard->IsDeviceChanged(i)) {
                if (mLastCheckDevice < i || mLastCheckDevice == getMaxDevicesSupported() - 1) {
                    mCurrCheckDevice = i;
                    mLastCheckDevice = i;
                    if (i != mSelectedDevice)
                        changed = true;
                    else
                        changed = false;
                    mpMemCard->CheckDevice(i);
                    mCheckCard = true;
                    mpMemCard->ClearDeviceChanges(mCurrCheckDevice);
                    break;
                }
            }
        }
        if (changed)
            checkDevice(mSelectedDevice);
    }
    switch (mState) {
    case kMCOverlay_InitCardsCheck:
        UpdateInitCardsCheck();
        break;
    case kMCOverlay_InitCardsCheckDone:
        UpdateInitCardsCheckDone();
        break;
    case kMCOverlay_InitFileCheckWait:
        UpdateInitFileCheckWait();
        break;
    case kMCOverlay_InitFileCheckDevice:
        UpdateInitFileCheckDevice();
        break;
    case kMCOverlay_InitFileCheck:
        UpdateInitFileCheck();
        break;
    case kMCOverlay_InitFileCheckDone:
        UpdateInitFileCheckDone();
        break;
    case kMCOverlay_CheckCardsWait:
        UpdateCheckCardsWait();
        break;
    case kMCOverlay_CheckCards:
        UpdateCheckCards();
        break;
    case kMCOverlay_NoCardsError:
        UpdateNoCardsError();
        break;
    case kMCOverlay_CardInvalid:
        UpdateCardInvalid();
        break;
    case kMCOverlay_ReadingCard:
        UpdateReadingCard();
        break;
    case kMCOverlay_FormatConfirm:
        UpdateFormatConfirm();
        break;
    case kMCOverlay_FormatProgress:
        UpdateFormatProgress();
        break;
    case kMCOverlay_FormatFailed:
        UpdateFormatFailed();
        break;
    case kMCOverlay_SaveCorrupt:
        UpdateSaveCorrupt();
        break;
    case kMCOverlay_SaveDone:
        UpdateSaveDone();
        break;
    case kMCOverlay_SaveFailed:
        UpdateSaveFailed();
        break;
    case kMCOverlay_SaveTooBig:
        UpdateSaveTooBig();
        break;
    case kMCOverlay_NoFreeBlocks:
        UpdateNoFreeBlocks();
        break;
    case kMCOverlay_PreSaveFile:
        UpdatePreSaveFile();
        break;
    case kMCOverlay_PreSaveFileDelete:
        UpdatePreSaveFileDelete();
        break;
    case kMCOverlay_CreateFile:
        UpdateCreateFile();
        break;
    case kMCOverlay_SaveFile:
        UpdateSaveFile();
        break;
    case kMCOverlay_SaveProgress:
        UpdateSaveProgress();
        break;
    case kMCOverlay_Save:
        UpdateSave();
        break;
    case kMCOverlay_SaveClosing:
        UpdateSaveClosing();
        break;
    case kMCOverlay_LoadDoneWait:
        UpdateLoadDoneWait();
        break;
    case kMCOverlay_LoadDone:
        UpdateLoadDone();
        break;
    case kMCOverlay_LoadFailed:
        UpdateLoadFailed();
        break;
    case kMCOverlay_LoadCorrupt:
        UpdateLoadCorrupt();
        break;
    case kMCOverlay_LoadConfirm:
        UpdateLoadConfirm();
        break;
    case kMCOverlay_LoadStart:
        UpdateLoadStart();
        break;
    case kMCOverlay_LoadProgress:
        UpdateLoadProgress();
        break;
    case kMCOverlay_Load:
        UpdateLoad();
        break;
    case kMCOverlay_LoadClosing:
        UpdateLoadClosing();
        break;
    case kMCOverlay_LoadFileNotFound:
        UpdateLoadFileNotFound();
        break;
    case kMCOverlay_DeleteConfirm:
        UpdateDeleteConfirm();
        break;
    case kMCOverlay_DeleteProgress:
        UpdateDeleteProgress();
        break;
    case kMCOverlay_DeleteDoneWait:
        UpdateDeleteDoneWait();
        break;
    case kMCOverlay_DeleteDone:
        UpdateDeleteDone();
        break;
    case kMCOverlay_DeleteFailed:
        UpdateDeleteFailed();
        break;
    case kMCOverlay_OverwriteConfirm:
        UpdateOverwriteConfirm();
        break;
    case kMCOverlay_InitFormatConfirm:
        UpdateInitFormatConfirm();
        break;
    case kMCOverlay_InitFormatProgress:
        UpdateInitFormatProgress();
        break;
    case kMCOverlay_InitFormatFailed:
        UpdateInitFormatFailed();
        break;
    case kMCOverlay_InitFormatDone:
        UpdateInitFormatDone();
        break;
    case kMCOverlay_InitDeleteConfirm:
        UpdateInitDeleteConfirm();
        break;
    case kMCOverlay_InitDeleteProgress:
        UpdateInitDeleteProgress();
        break;
    case kMCOverlay_InitDeleteFailed:
        UpdateInitDeleteFailed();
        break;
    case kMCOverlay_InitDeleteDone:
        UpdateInitDeleteDone();
        break;
    case kMCOverlay_CardUnusable:
        UpdateCardUnusable();
        break;
    case kMCOverlay_CardDamaged:
        UpdateCardDamaged();
        break;
    case kMCOverlay_FileExists:
        UpdateFileExists();
        break;
    case kMCOverlay_CardChanged:
        UpdateCardChanged();
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitCardsCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateInitCardsCheck()
{
    if (!mpMemCard->IsBusy()) {
        SetState(kMCOverlay_InitCardsCheckDone);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitCardsCheckDone__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateInitCardsCheckDone()
{
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckWait__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateInitFileCheckWait()
{
    if (!mpMemCard->IsBusy()) {
        SetState(kMCOverlay_InitFileCheck);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
// Once the card is idle, starts the file check on the selected device or reports that no card is present.
void cMCOverlayManager::UpdateInitFileCheckDevice()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable(mSelectedDevice)) {
            SetState(kMCOverlay_CheckCardsWait);
            callbackDisplayNoCards();
        } else {
            InitiateFileCheck();
            callbackDisplayNoFiles();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFileExists__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits on the "file exists" message: once the card is idle, cancelling returns to CheckCards.
void cMCOverlayManager::UpdateFileExists()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            SetState(kMCOverlay_CheckCards);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardChanged__17cMCOverlayManager);
#ifdef SKIP_ASM

// Waits on the "card changed" message: once the card is idle, cancelling aborts the operation and rechecks the card.
void cMCOverlayManager::UpdateCardChanged()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(false);
            mCardChanged = false;
            RecheckCard();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateInitFileCheck()
{
    if (!mpMemCard->IsBusy()) {
        SetState(kMCOverlay_InitFileCheckDone);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFileCheckDone__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateInitFileCheckDone()
{
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCheckCardsWait__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdateCheckCardsWait()
{
    if (mDisplayWaitTicks-- <= 0) {
        SetState(kMCOverlay_CheckCards);
    }
}
#endif

// A card files can be read from and written to.
#define IS_CARD_USABLE(card) \
    ((card)->IsFormatted() && (card)->IsEncodingCorrect1() && !(card)->IsDamaged1() && !(card)->IsWrongDevice())

//100%
INCLUDE_ASM("main/memcard", UpdateCheckCards__17cMCOverlayManager);
#ifdef SKIP_ASM

// What the check found decides what comes next.
void cMCOverlayManager::UpdateCheckCards()
{
    if (mpMemCard->IsBusy())
        return;
    int quit = 0;
    if (mSave || mDelete || callbackIsLoadPressed())
        quit = 1;
    if (mShowCardChangeNotify && mCardChanged && quit) {
        SetState(kMCOverlay_CardChanged);
        return;
    }
    sDeviceState held = mCurrDeviceStateLast;
    if (updateDeviceStateMonitor()) {
        if ((mPollForNoCard || quit) && mCurrDeviceStateLast.bNoCard) {
            TriggerPollNoCardError();
            return;
        }
        if (!mCurrDeviceStateLast.bNoCard) {
            if (mCurrDeviceStateLast.bInvalid) {
                SetState(kMCOverlay_CardInvalid);
                return;
            }
            if (mPollForUnformatted && mCurrDeviceStateLast.bUnformatted) {
                SetState(kMCOverlay_InitFormatConfirm);
                return;
            }
        }
        // A card was put in, or what was wrong (but for a full one) is no more.
        if (!mCurrDeviceStateLast.bNoCard && held.bNoCard) {
            InitiateFileCheck();
            return;
        }
        sDeviceState wasWrong = held;
        wasWrong.bFull = 0;
        if (mCurrDeviceStateLast.stateReg == 0 && wasWrong.stateReg != 0) {
            InitiateFileCheck();
            return;
        }
    }
    if (!quit) {
        if (mCardChanged) {
            mCardChanged = false;
            RecheckCard();
            return;
        }
        if (mCurrDeviceStateLast.bNoCard) {
            SetState(kMCOverlay_InitCardsCheck);
            return;
        }
    }
    if (mSave) {
        if (IS_CARD_USABLE(mpMemCard))
            SetState(kMCOverlay_ReadingCard);
        else
            SetState(kMCOverlay_Save);
    } else {
        if (IS_CARD_USABLE(mpMemCard))
            SetState(kMCOverlay_ReadingCard);
        else
            SetState(kMCOverlay_Load);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateNoCardsError__17cMCOverlayManager);
#ifdef SKIP_ASM

// Handles the "no memory card" error: once the card is idle, cancel aborts the operation and retry retries it.
void cMCOverlayManager::UpdateNoCardsError()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(false);
        } else if (callbackIsRetryPressed()) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", CheckForCard__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::CheckForCard(int startReading)
{
    if (!mpMemCard->IsAvailable1()) {
        if (mpMemCard->IsInvalid1() || mpMemCard->IsDamaged1() || mpMemCard->IsWrongDevice()) {
            SetState(kMCOverlay_CardInvalid);
        } else {
            int isNews = mState != kMCOverlay_NoCardsError;
            if (isNews) {
                SetState(kMCOverlay_NoCardsError);
            }
        }
    } else {
        if (IS_CARD_USABLE(mpMemCard)) {
            if (startReading) {
                SetState(kMCOverlay_ReadingCard);
            }
        } else if (mSave) {
            SetState(kMCOverlay_Save);
        } else {
            SetState(kMCOverlay_Load);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", CancelCardOp__17cMCOverlayManagerb);
#ifdef SKIP_ASM
void cMCOverlayManager::CancelCardOp(bool showFailMessage)
{
    int wasSaving = mSave;
    mSaveInProgress = false;
    if (wasSaving) {
        mSave = false;
        WriteFailed(showFailMessage);
    }
    mDelete = false;
    mCurrDeviceStateAck = true;
    mFormatPressedBuffered = false;
    SetState(kMCOverlay_Done);
}
#endif

//100%
INCLUDE_ASM("main/memcard", RetryCardOp__17cMCOverlayManager);
#ifdef SKIP_ASM
// A save starts again with the card's check. For the rest the card is checked only if something was wrong with it.
void cMCOverlayManager::RetryCardOp()
{
    if (mSave) {
        int wasWriting = mWriteInProgress;
        mSaveInProgress = false;
        if (wasWriting) {
            mpMemCard->SetWriteFailed();
        }
        SetState(kMCOverlay_CheckCardsWait);
    } else {
        mCurrDeviceStateAck = false;
        if (mRetryToInit) {
            selectDevice(0);
            setSelectedDevice();
            SetState(kMCOverlay_InitCardsCheck);
        } else if (!hasCardStatusCriticalError()) {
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
void cMCOverlayManager::TriggerPollNoCardError()
{
    SetState(kMCOverlay_NoCardsError);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardInvalid__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "invalid card" error: once the card is idle, cancel aborts (with the fail message) and retry retries.
void cMCOverlayManager::UpdateCardInvalid()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(true);
        } else if (callbackIsRetryPressed()) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateReadingCard__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits while the card is being read, then picks the next state from the device status and the pending operation.
void cMCOverlayManager::UpdateReadingCard()
{
    int ready = updateDeviceStateMonitor();
    if (mDisplayWaitTicks-- > 0)
        return;
    if (mpMemCard->IsBusy())
        return;
    if (mCardChanged) {
        int busy = 0;
        if (mSave || mDelete || callbackIsLoadPressed())
            busy = 1;
        if (mShowCardChangeNotify && busy) {
            SetState(kMCOverlay_CardChanged);
            return;
        }
        if (IS_CARD_USABLE(mpMemCard)) {
            SetState(kMCOverlay_ReadingCard);
            return;
        }
    }
    if (mSave) {
        sDeviceState deviceState = mCurrDeviceStateLast;
        if (!deviceState.bNoCard) {
            if (deviceState.bInvalid) {
                SetState(kMCOverlay_SaveFailed);
                return;
            }
            if (IS_CARD_USABLE(mpMemCard) && !mpMemCard->GetNumFiles()) {
                int neededSpace = mpMemCard->SpaceRequired1();
                if (mpMemCard->GetFreeSpace() < neededSpace || !mpMemCard->GetFreeDirEntries()) {
                    SetState(kMCOverlay_SaveTooBig);
                    return;
                }
            }
        } else if (ready) {
            TriggerPollNoCardError();
            return;
        }
        GatherDeviceInfo();
        SetState(kMCOverlay_Save);
        return;
    }
    int busy = 0;
    if (mDelete || callbackIsLoadPressed())
        busy = 1;
    if (mPollForNoCard || busy) {
        if (mCurrDeviceStateLast.bNoCard) {
            TriggerPollNoCardError();
            return;
        }
    } else if (mCurrDeviceStateLast.bNoCard) {
        goto load;
    }
    if (mCurrDeviceStateLast.bInvalid) {
        if (callbackIsLoadPressed())
            SetState(kMCOverlay_LoadFailed);
        else
            SetState(kMCOverlay_CardInvalid);
        return;
    }
load:
    GatherDeviceInfo();
    SetState(kMCOverlay_Load);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the format-card confirmation: starts the format once confirmed, or reports a missing or failed card.
void cMCOverlayManager::UpdateFormatConfirm()
{
    if (!mCheckCard) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (mpMemCard->DidFormatFail()) {
            SetState(kMCOverlay_FormatFailed);
            return;
        }
        if (mFormatPressedBuffered) {
            mFormatPressedBuffered = false;
            SetState(kMCOverlay_FormatProgress);
            return;
        }
    }
    if (callbackIsCancelPressed()) {
        CancelCardOp(false);
        return;
    }
    if (callbackIsFormatPressed()) {
        mFormatPressedBuffered = true;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for a card format to finish, then moves to FormatFailed (12) on error or PreSaveFile (13) on success.
void cMCOverlayManager::UpdateFormatProgress()
{
    int waitTicks = mDisplayWaitTicks--;
    if (waitTicks <= 0) {
        if (!mpMemCard->IsBusy()) {
            if (mpMemCard->DidFormatFail()) {
                SetState(kMCOverlay_FormatFailed);
            } else {
                SetState(kMCOverlay_PreSaveFile);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateFormatFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the format-failed card state: once cancel is pressed, abandons the operation and rechecks the card.
void cMCOverlayManager::UpdateFormatFailed()
{
    if (callbackIsCancelPressed()) {
        CancelCardOp(false);
        checkDevice(mSelectedDevice);
        mCheckCard = true;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "save failed" message: once the card is idle, cancel aborts and retry restarts the save.
void cMCOverlayManager::UpdateSaveFailed()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(false);
        } else if (callbackIsRetryPressed()) {
            mSave = true;
            RetryCardOp();
            mCurrDeviceStateAck = false;
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveTooBig__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "not enough space" message: once the card is idle, cancel aborts and retry retries the operation.
void cMCOverlayManager::UpdateSaveTooBig()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(false);
        } else if (callbackIsRetryPressed()) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateNoFreeBlocks__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "no free blocks" message: once the card is idle, retry retries and cancel aborts.
void cMCOverlayManager::UpdateNoFreeBlocks()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsRetryPressed()) {
            RetryCardOp();
        } else if (callbackIsCancelPressed()) {
            CancelCardOp(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveDone__17cMCOverlayManager);
#ifdef SKIP_ASM
// Finishes a completed save by passing code 1 to the manager's virtual state handler.
void cMCOverlayManager::UpdateSaveDone()
{
    SetState(kMCOverlay_Done);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdatePreSaveFile__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::UpdatePreSaveFile()
{
    if (mpMemCard->HasFileName(mFileCursor) || mpMemCard->IsFileSlotBroken(mFileCursor)) {
        SetState(kMCOverlay_PreSaveFileDelete);
    } else {
        SetState(kMCOverlay_CreateFile);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdatePreSaveFileDelete__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for the old save file to be deleted, then moves to CreateFile (15), or SaveFailed (20) on a card error.
void cMCOverlayManager::UpdatePreSaveFileDelete()
{
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_SaveFailed);
        } else {
            SetState(kMCOverlay_CreateFile);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCreateFile__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for the save file to be created, then moves to SaveFile (16), or reports the error.
void cMCOverlayManager::UpdateCreateFile()
{
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            if (mpMemCard->FileExistsError()) {
                SetState(kMCOverlay_FileExists);
            } else {
                SetState(kMCOverlay_SaveFailed);
            }
        } else {
            SetState(kMCOverlay_SaveFile);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveFile__17cMCOverlayManager);
#ifdef SKIP_ASM
// Updates the save progress and moves to SaveProgress (17), or fails the write when the card reports an error.
void cMCOverlayManager::UpdateSaveFile()
{
    mProgress = (float)mSavedSize / (float)mSize;
    if (mpMemCard->DidErrorOccur()) {
        WriteFailed(true);
    } else {
        SetState(kMCOverlay_SaveProgress);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
// Feeds the save data to the card until it is all written, then finishes the write and moves to SaveClosing (18).
void cMCOverlayManager::UpdateSaveProgress()
{
    mDisplayWaitTicks--;
    mProgress = (float)mSavedSize / (float)mSize;
    if (mpMemCard->DidErrorOccur()) {
        WriteFailed(true);
        return;
    }
    if (mpMemCard->IsWriteWaiting() == true) {
        int savedSize = mSavedSize;
        int totalSize = mSize;
        if (savedSize < totalSize) {
            if (callbackWriteUpdate(totalSize - savedSize) == 0) {
                WriteFailed(true);
            }
        } else {
            writeClose();
            callbackWriteEnd();
            SetState(kMCOverlay_SaveClosing);
        }
    } else {
        if (mpMemCard->DidErrorOccur()) {
            WriteFailed(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSave__17cMCOverlayManager);
#ifdef SKIP_ASM
// Runs the save screen (state Save, 7): reacts to card status changes and starts a save, overwrite or delete.
void cMCOverlayManager::UpdateSave()
{
    if (mCheckCard)
        return;
    if (mShowCardChangeNotify && mCardChanged) {
        SetState(kMCOverlay_CardChanged);
        return;
    }
    int ready = updateDeviceStateMonitor();
    if (!callbackIsSavePressed() && ready) {
        sDeviceState deviceState = mCurrDeviceStateLast;
        if (deviceState.bNoCard) {
            TriggerPollNoCardError();
            return;
        }
        if (deviceState.bUnformatted) {
            SetState(kMCOverlay_InitFormatConfirm);
            return;
        }
        if (deviceState.bDamaged) {
            SetState(kMCOverlay_CardDamaged);
            return;
        }
        if (deviceState.bInvalid) {
            SetState(kMCOverlay_CardInvalid);
            return;
        }
        if (deviceState.bFull) {
            SetState(kMCOverlay_NoFreeBlocks);
            return;
        }
    }
    if (mCardChanged) {
        mCardChanged = false;
        RecheckCard();
        return;
    }
    if (callbackIsCancelPressed()) {
        SetState(kMCOverlay_Done);
        return;
    }
    if (callbackIsSavePressed()) {
        mFlash = 1.0f;
        mFlashStep = kFlashStep;
        if (mSaveOk) {
            if (IS_CARD_USABLE(mpMemCard)) {
                if (!mpMemCard->HasFileName(mFileCursor)) {
                    int neededSpace = mpMemCard->SpaceRequired1();
                    if (mpMemCard->GetFreeSpace() < neededSpace || !mpMemCard->GetFreeDirEntries()) {
                        SetState(kMCOverlay_SaveTooBig);
                        return;
                    }
                }
                for (int i = 0; i < kMaxProfileFiles; i++) { // another file of that name?
                    if (mpMemCard->HasFileName(i)) {
                        unsigned short buf[256];
                        mpMemCard->GetTitleString(i, buf);
                        if (USTR_compare(mNewFileName, buf) == 0 && i != mFileCursor) {
                            SetState(kMCOverlay_FileExists);
                            return;
                        }
                    }
                }
                if (mpMemCard->HasFileName(mFileCursor)) {
                    mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
                    SetState(kMCOverlay_OverwriteConfirm);
                    return;
                }
                SetState(kMCOverlay_PreSaveFile);
            } else {
                SetState(kMCOverlay_FormatConfirm);
                return;
            }
        } else if (mpMemCard->IsFileSlotBroken(mFileCursor)) {
            SetState(kMCOverlay_SaveCorrupt);
        } else if (mpMemCard->IsFileSlotDisabled(mFileCursor)) {
            SetState(kMCOverlay_NoFreeBlocks);
        } else if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_SaveFailed);
        }
    }
    if (callbackIsDeletePressed() && mDeleteOk) {
        mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
        SetState(kMCOverlay_DeleteConfirm);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", setSelectedDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::setSelectedDevice()
{
    if (mLastMountedDevice != mSelectedDevice) {
        mLastMountedDevice = mSelectedDevice;
        mCurrDeviceStateLast.stateReg = 0;
        mCurrDeviceStateAck = false;
    }
    checkDevice(mSelectedDevice);
}
#endif

//100%
INCLUDE_ASM("main/memcard", selectDevice__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::selectDevice(int device)
{
    mSelectedDevice = device;
}
#endif

//100%
INCLUDE_ASM("main/memcard", checkDevice__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::checkDevice(int iSlot)
{
    mCurrCheckDevice = iSlot;
    mpMemCard->CheckDevice(iSlot);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReturnToDevSelectScreen__17cMCOverlayManager);
#ifdef SKIP_ASM
// Returns the memory-card screens to device selection, dropping any pending save, delete or format.
void cMCOverlayManager::ReturnToDevSelectScreen()
{
    mLastCheckDevice = -1;
    mCurrCheckDevice = 0;
    mSave = false;
    mDelete = false;
    mFormatPressedBuffered = false;
    SetState(kMCOverlay_Idle);
    SetAction(kMCOVAction_DeviceSelect);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveClosing__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for the save file to close: on success calls callbackSaveSuccess and moves to SaveDone (19).
void cMCOverlayManager::UpdateSaveClosing()
{
    mDisplayWaitTicks--;
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_SaveFailed);
            return;
        }
        if (mDisplayWaitTicks <= 0) {
            callbackSaveSuccess();
            SetState(kMCOverlay_SaveDone);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "load failed" message: once the card is idle, cancel goes to CheckCards (3), retry to ReadingCard (6).
void cMCOverlayManager::UpdateLoadFailed()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            SetState(kMCOverlay_CheckCards);
        } else if (callbackIsRetryPressed()) {
            SetState(kMCOverlay_ReadingCard);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadFileNotFound__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the load-file-not-found card state: cancels the card operation and notifies the front end.
void cMCOverlayManager::UpdateLoadFileNotFound()
{
    CancelCardOp(true);
    callbackFileNotFound();
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateSaveCorrupt__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles a corrupt save file found while saving: offers cancel, retry, delete of the file, or overwrite.
void cMCOverlayManager::UpdateSaveCorrupt()
{
    if (mpMemCard->IsBusy()) {
        return;
    }
    if (!mCheckCard && !mpMemCard->IsAvailable1()) {
        SetState(kMCOverlay_NoCardsError);
        return;
    }
    if (callbackIsCancelPressed()) {
        CancelCardOp(false);
        return;
    }
    if (callbackIsRetryPressed()) {
        RetryCardOp();
        return;
    }
    if (callbackIsDeletePressed()) {
        mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
        SetState(kMCOverlay_DeleteProgress);
        return;
    }
    if (callbackIsOverwritePressed()) {
        SetState(kMCOverlay_PreSaveFile);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadCorrupt__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles a corrupt save file found while loading: cancel aborts with the fail message, retry retries.
void cMCOverlayManager::UpdateLoadCorrupt()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(true);
        } else if (callbackIsRetryPressed()) {
            RetryCardOp();
        } else {
            callbackIsDeletePressed();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadDoneWait__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits out the display delay after a load, then reports the result to the front end.
void cMCOverlayManager::UpdateLoadDoneWait()
{
    if (mDisplayWaitTicks > 0) {
        mDisplayWaitTicks--;
        return;
    }
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_LoadFailed);
            callbackReadFailed();
        } else {
            SetState(kMCOverlay_LoadDone);
            callbackReadSuccess();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadDone__17cMCOverlayManager);
#ifdef SKIP_ASM
// Finishes a completed load by passing code 1 to the manager's virtual state handler.
void cMCOverlayManager::UpdateLoadDone()
{
    SetState(kMCOverlay_Done);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the load confirmation: load starts the read (LoadStart, 31) and cancel returns to Load (29).
void cMCOverlayManager::UpdateLoadConfirm()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (callbackIsLoadPressed()) {
            SetState(kMCOverlay_LoadStart);
            return;
        }
        if (callbackIsCancelPressed()) {
            SetState(kMCOverlay_Load);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadStart__17cMCOverlayManager);
#ifdef SKIP_ASM
// Starts the load: moves to LoadProgress (32), or to LoadFailed (36) with callbackReadFailed on a card error.
void cMCOverlayManager::UpdateLoadStart()
{
    if (mpMemCard->DidErrorOccur()) {
        SetState(kMCOverlay_LoadFailed);
        callbackReadFailed();
    } else {
        SetState(kMCOverlay_LoadProgress);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadProgress__17cMCOverlayManager);
#ifdef SKIP_ASM

// Tracks a save-file read and passes the data to the front end until the whole file is loaded.
void cMCOverlayManager::UpdateLoadProgress()
{
    mDisplayWaitTicks--;
    mProgress = (float)mpMemCard->GetDataSize() / (float)mSize;
    if (mpMemCard->DidErrorOccur()) {
        SetState(kMCOverlay_LoadFailed);
        callbackReadFailed();
        return;
    }
    if (mpMemCard->IsReadWaiting() == true) {
        int loadedSize = mLoadedSize;
        int totalSize = mSize;
        if (loadedSize < totalSize) {
            if (callbackReadUpdate(totalSize - loadedSize) == 0)
                ReadFailed();
        } else if (callbackReadEnd() == 0) {
            mpMemCard->SetBrokenFile(mFileCursor);
            ReadFailed();
        } else {
            readClose();
            SetState(kMCOverlay_LoadClosing);
        }
        return;
    }
    if (mpMemCard->DidErrorOccur()) {
        callbackReadFailed();
        SetState(kMCOverlay_LoadFailed);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoad__17cMCOverlayManager);
#ifdef SKIP_ASM
// Runs the load screen (state Load, 29): reacts to card status changes and starts a load or a delete.
void cMCOverlayManager::UpdateLoad()
{
    if (mCheckCard)
        return;
    int quit = 0;
    if (mSave || mDelete || callbackIsLoadPressed())
        quit = 1;
    sDeviceState held = mCurrDeviceStateLast;
    int ready = updateDeviceStateMonitor();
    if (!callbackIsLoadPressed() && ready) {

        if (mCurrDeviceStateLast.bNoCard) {
            if (mPollForNoCard || callbackIsLoadPressed() || callbackIsDeletePressed() || quit) {
                TriggerPollNoCardError();
                return;
            }
        } else {
            if (mPollForUnformatted && mCurrDeviceStateLast.bUnformatted) {
                SetState(kMCOverlay_InitFormatConfirm);
                return;
            }
            if (mCurrDeviceStateLast.bInvalid) {
                SetState(kMCOverlay_CardInvalid);
                return;
            }
            if (mPollForFullCard && mCurrDeviceStateLast.bFull) {
                SetState(kMCOverlay_NoFreeBlocks);
                return;
            }
        }
        if (!mCurrDeviceStateLast.bNoCard && held.bNoCard) {
            InitiateFileCheck();
            return;
        }
        sDeviceState wasWrong = held;
        wasWrong.bFull = 0;
        if (mCurrDeviceStateLast.stateReg == 0 && wasWrong.stateReg != 0) {
            InitiateFileCheck();
            return;
        }
    }
    if (!quit) {
        if (mCardChanged) {
            mCardChanged = false;
            RecheckCard();
        }
        if (mCurrDeviceStateLast.bNoCard) {
            SetState(kMCOverlay_InitCardsCheck);
            return;
        }
    }
    callbackLoadReady();
    if (!isState(kMCOverlay_Load))
        return;
    if (callbackIsLoadPressed()) {
        if (mLoadOk) {
            SetState(kMCOverlay_LoadStart);
            return;
        }
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_LoadFailed);
            return;
        }
        if (!mpMemCard->HasFileName(mFileCursor)) {
            SetState(kMCOverlay_LoadCorrupt);
            return;
        }
        if (!mpMemCard->IsFileSlotBroken(mFileCursor))
            return;
        SetState(kMCOverlay_LoadCorrupt);
        return;
    }
    if (callbackIsDeletePressed()) {
        if (!mDeleteOk)
            return;
        mpMemCard->GetTitleString(mFileCursor, mActiveTitleString);
        SetState(kMCOverlay_DeleteConfirm);
        return;
    }
    if (callbackIsCancelPressed())
        SetState(kMCOverlay_Done);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateLoadClosing__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for the loaded file to close, then moves to LoadDoneWait (34), or to LoadFailed (36) on a card error.
void cMCOverlayManager::UpdateLoadClosing()
{
    mDisplayWaitTicks--;
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_LoadFailed);
            callbackReadFailed();
            return;
        }
        if (mDisplayWaitTicks <= 0) {
            SetState(kMCOverlay_LoadDoneWait);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the delete confirmation: delete moves to DeleteProgress (25) and cancel aborts with the fail message.
void cMCOverlayManager::UpdateDeleteConfirm()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_DeleteFailed);
            return;
        }
        if (callbackIsDeletePressed()) {
            SetState(kMCOverlay_DeleteProgress);
            return;
        }
        if (callbackIsCancelPressed()) {
            CancelCardOp(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for a file delete to finish, then moves to DeleteDoneWait (26), or DeleteFailed (28) on a card error.
void cMCOverlayManager::UpdateDeleteProgress()
{
    if (!mpMemCard->IsBusy()) {
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_DeleteFailed);
        } else {
            SetState(kMCOverlay_DeleteDoneWait);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "delete failed" message: once the card is idle, cancel aborts the operation.
void cMCOverlayManager::UpdateDeleteFailed()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsCancelPressed()) {
            CancelCardOp(false);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteDoneWait__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits out the display delay after a delete, then moves to DeleteDone (27), or DeleteFailed (28) on a card error.
void cMCOverlayManager::UpdateDeleteDoneWait()
{
    if (mDisplayWaitTicks > 0) {
        if (!mpMemCard->IsBusy()) {
            if (mpMemCard->DidErrorOccur()) {
                SetState(kMCOverlay_DeleteFailed);
                return;
            }
            mpMemCard->CheckDevice(mSelectedDevice);
        }
        mDisplayWaitTicks--;
    } else {
        if (mpMemCard->IsBusy()) {
            return;
        }
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_DeleteFailed);
        } else {
            SetState(kMCOverlay_DeleteDone);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateDeleteDone__17cMCOverlayManager);
#ifdef SKIP_ASM
// Finishes a delete: once the card is idle and callbackDeleteDone accepts, rereads the card (ReadingCard, 6).
void cMCOverlayManager::UpdateDeleteDone()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackDeleteDone() != 0) {
            SetState(kMCOverlay_ReadingCard);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateOverwriteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the overwrite confirmation: overwrite goes to PreSaveFile (13) and cancel to Done (1).
void cMCOverlayManager::UpdateOverwriteConfirm()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (mpMemCard->DidErrorOccur()) {
            SetState(kMCOverlay_SaveFailed);
            return;
        }
        if (callbackIsOverwritePressed()) {
            SetState(kMCOverlay_PreSaveFile);
            return;
        }
        if (callbackIsCancelPressed()) {
            SetState(kMCOverlay_Done);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the format prompt for an unformatted card: format starts it (InitFormatProgress, 40).
void cMCOverlayManager::UpdateInitFormatConfirm()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (callbackIsFormatPressed()) {
            SetState(kMCOverlay_InitFormatProgress);
            return;
        }
        if (callbackIsCancelPressed()) {
            CancelCardOp(true);
            return;
        }
        if (callbackIsRetryPressed()) {
            RetryCardOp();
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
// Waits for the card format to finish, then moves to InitFormatFailed (41) or InitFormatDone (42).
void cMCOverlayManager::UpdateInitFormatProgress()
{
    int waitTicks = mDisplayWaitTicks--;
    if (waitTicks <= 0) {
        if (!mpMemCard->IsBusy()) {
            if (mpMemCard->DidFormatFail()) {
                SetState(kMCOverlay_InitFormatFailed);
            } else {
                SetState(kMCOverlay_InitFormatDone);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles a failed format during the initial card check: once cancel is pressed, rechecks the selected card.
void cMCOverlayManager::UpdateInitFormatFailed()
{
    if (callbackIsCancelPressed()) {
        SetState(kMCOverlay_Done);
        checkDevice(mSelectedDevice);
        mCheckCard = true;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitFormatDone__17cMCOverlayManager);
#ifdef SKIP_ASM
// Finishes a format during the initial card check by passing code 6 to the virtual state handler.
void cMCOverlayManager::UpdateInitFormatDone()
{
    SetState(kMCOverlay_ReadingCard);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteConfirm__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the prompt to delete the card's files: delete starts it (InitDeleteProgress, 44), cancel rereads the card.
void cMCOverlayManager::UpdateInitDeleteConfirm()
{
    if (!mpMemCard->IsBusy()) {
        if (!mpMemCard->IsAvailable1()) {
            SetState(kMCOverlay_NoCardsError);
            return;
        }
        if (callbackIsDeletePressed()) {
            SetState(kMCOverlay_InitDeleteProgress);
            return;
        }
        if (callbackIsCancelPressed()) {
            SetState(kMCOverlay_ReadingCard);
            return;
        }
        mpMemCard->CheckDevice(mSelectedDevice);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteProgress__17cMCOverlayManager);
#ifdef SKIP_ASM
// Deletes the card's files one per frame, then moves to InitDeleteDone (46), or InitDeleteFailed (45) on an error.
void cMCOverlayManager::UpdateInitDeleteProgress()
{
    mDisplayWaitTicks--;
    if (mpMemCard->IsBusy()) {
        return;
    }
    if (mDisplayWaitTicks > 0) {
        return;
    }
    if (mpMemCard->DidErrorOccur()) {
        SetState(kMCOverlay_InitDeleteFailed);
        return;
    }
    if (mCurrDeleteFile < mpMemCard->GetNumFiles()) {
        if (mpMemCard->IsFileSlotBroken(mCurrDeleteFile)) {
            mpMemCard->DeleteFileSlot(mCurrDeleteFile);
        }
        mCurrDeleteFile++;
    } else {
        SetState(kMCOverlay_InitDeleteDone);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles a failed delete during the initial check by passing code 1 to the virtual state handler.
void cMCOverlayManager::UpdateInitDeleteFailed()
{
    SetState(kMCOverlay_Done);
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateInitDeleteDone__17cMCOverlayManager);
#ifdef SKIP_ASM
// Finishes a delete during the initial check by passing code 6 to the virtual state handler.
void cMCOverlayManager::UpdateInitDeleteDone()
{
    SetState(kMCOverlay_ReadingCard);
}
#endif

//99.29%
INCLUDE_ASM("main/memcard", UpdateCardUnusable__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles an unusable memory card by returning to the device-select screen.
void cMCOverlayManager::UpdateCardUnusable()
{
    ReturnToDevSelectScreen();
}
#endif

//100%
INCLUDE_ASM("main/memcard", UpdateCardDamaged__17cMCOverlayManager);
#ifdef SKIP_ASM
// Handles the "damaged card" message: once the card is idle, retry retries and cancel aborts with the fail message.
void cMCOverlayManager::UpdateCardDamaged()
{
    if (!mpMemCard->IsBusy()) {
        if (callbackIsRetryPressed()) {
            RetryCardOp();
        } else if (callbackIsCancelPressed()) {
            CancelCardOp(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile1__17cMCOverlayManagerPCcii);
#ifdef SKIP_ASM
void cMCOverlayManager::WriteFile1(const char* filename, int data, int size)
{
    mSaveInProgress = true;
    mpMemCard->StartFileSlotWrite(filename, data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile__17cMCOverlayManagerPUsPCvi);
#ifdef SKIP_ASM
void cMCOverlayManager::WriteFile(unsigned short* filename, const void* data, int size)
{
    mSaveInProgress = true;
    mpMemCard->StartFileSlotWrite1(filename, (int)data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFile2__17cMCOverlayManageriii);
#ifdef SKIP_ASM
void cMCOverlayManager::WriteFile2(int file, int data, int size)
{
    mSaveInProgress = true;
    mpMemCard->StartFileSlotWrite2(file, data, size);
    mSavedSize = size;
}
#endif

//100%
INCLUDE_ASM("main/memcard", cleanUp__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::cleanUp()
{
    mpMemCard->CleanUp();
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetMaxFiles__17cMCOverlayManager);
#ifdef SKIP_ASM
int cMCOverlayManager::GetMaxFiles()
{
    return mMaxFiles < mpMemCard->GetMaxFiles() ? mMaxFiles : mpMemCard->GetMaxFiles();
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteData__17cMCOverlayManagerPCci);
#ifdef SKIP_ASM
void cMCOverlayManager::WriteData(const char* data, int size)
{
    mSavedSize += size;
    mSaveInProgress = true;
    mpMemCard->WriteData((int)data, size);
}
#endif

//100%
INCLUDE_ASM("main/memcard", WriteFailed__17cMCOverlayManagerb);
#ifdef SKIP_ASM
void cMCOverlayManager::WriteFailed(bool showWriteFailPopup)
{
    int wasWriting = mWriteInProgress;
    mSaveInProgress = false;
    if (wasWriting) {
        mpMemCard->SetWriteFailed();
    }
    if (showWriteFailPopup) {
        SetAction(kMCOVAction_LoadSave);
        SetState(kMCOverlay_SaveFailed);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReadData__17cMCOverlayManagerPci);
#ifdef SKIP_ASM
void cMCOverlayManager::ReadData(char* data, int size)
{
    mLoadedSize += size;
    mpMemCard->ReadData((int)data, size);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ReadFailed__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::ReadFailed()
{
    mpMemCard->SetReadFailed();
    SetState(kMCOverlay_LoadFailed);
    callbackReadFailed();
}
#endif

//100%
INCLUDE_ASM("main/memcard", SettingsWriteStart__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::SettingsWriteStart()
{
    unsigned short filename[65];
    unsigned short name[65];
    unsigned short desc[256];
    unsigned short fmt[256];
    mSaveInProgress = true;
    void* saveData = ((cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save))->generateSaveGame();
    int saveSize = cBESaveInterface::getSaveGameSize();
    strcpy3(fmt, "%s-%s%04d");
    getFileName(kMCFileType_Settings, name, sizeof(name));
    getProductCode(desc, sizeof(desc));
    sprintf1(filename, fmt, desc, name, mFileCursor + 1);
    WriteFile(filename, saveData, saveSize);
}
#endif

//100%
INCLUDE_ASM("main/memcard", ManagerStart__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::ManagerStart()
{
    mCheckAllowed = true;
    mSaved = false;
    mCurrCheckDevice = 0;
    mFileCursor = 0;
    mLastCheckDevice = -1;
    mSaveProfileID = -1;
    mLastMountedDevice = -1;
    selectDevice(0);
    setSelectedDevice();
    mCheckCard = true;
    mState = kMCOverlay_CheckCardsWait;
    mpMemCard->Update();
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightNextDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
static inline int nextDevice(cMCOverlayManager* manager, int i)
{
    if (i < manager->mMaxDevices - 1) {
        return i + 1;
    }
    if (manager->mWrapItems) {
        return 0;
    }
    return i;
}

// Moves the memory card device highlight to the next device that has a card.
void cMCOverlayManager::OnHighlightNextDevice()
{
    int i = mSelectedDevice;
    if (mMaxDevices == kMaxDevicesUnknown) {
        return;
    }
    while (i = nextDevice(this, i), !mpMemCard->IsAvailable(i)) {
        if (i == mMaxDevices - 1 || mWrapItems) {
            if (i == mSelectedDevice) {
                break;
            }
            if (mWrapItems != true) {
                break;
            }
        }
    }
    if (!mWrapItems && i == mMaxDevices - 1 && !mpMemCard->IsAvailable(i)) {
        i = mSelectedDevice;
        if (!mpMemCard->IsAvailable(i)) {
            i = 0;
        }
    }
    if (mSelectedDevice != i) {
        selectDevice(i);
        setSelectedDevice();
    }
    mGetDir = false;
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightPrevDevice__17cMCOverlayManager);
#ifdef SKIP_ASM
static inline int prevDevice(cMCOverlayManager* manager, int i)
{
    if (i > 0) {
        return i - 1;
    }
    if (manager->mWrapItems) {
        return manager->mMaxDevices - 1;
    }
    return i;
}

// Moves the device highlight to the previous memory-card device that the card object reports as available.
void cMCOverlayManager::OnHighlightPrevDevice()
{
    int i = mSelectedDevice;
    if (mMaxDevices == kMaxDevicesUnknown) {
        return;
    }
    while (i = prevDevice(this, i), !mpMemCard->IsAvailable(i)) {
        if (i == 0 || mWrapItems) {
            if (i == mSelectedDevice) {
                break;
            }
            if (mWrapItems != true) {
                break;
            }
        }
    }
    if (!mWrapItems && i == 0 && !mpMemCard->IsAvailable(0)) {
        i = mSelectedDevice;
        if (!mpMemCard->IsAvailable(i)) {
            i = 0;
        }
    }
    if (mSelectedDevice != i) {
        selectDevice(i);
        setSelectedDevice();
    }
    mGetDir = false;
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightPrevFile__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::OnHighlightPrevFile()
{
    if (mFileCursor > 0) {
        mFileCursor--;
    } else if (mWrapItems) {
        mFileCursor = GetMaxFiles() - 1;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", OnHighlightNextFile__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::OnHighlightNextFile()
{
    if (mFileCursor < GetMaxFiles() - 1) {
        mFileCursor++;
    } else if (mWrapItems) {
        mFileCursor = 0;
    }
}
#endif

static inline unsigned short* getText(const char* id)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(id));
}

//100%
INCLUDE_ASM("main/memcard", GetDeviceDisplayString__17cMCOverlayManageriPUsi);
#ifdef SKIP_ASM
// The card's own name, or what is wrong with it.
void cMCOverlayManager::GetDeviceDisplayString(int device, unsigned short* text, int)
{
    unsigned short number[256];
    if (mpMemCard->IsAvailable(device)) {
        if (mpMemCard->IsInvalid(device) || mpMemCard->IsDamaged(device) || mpMemCard->IsWrongDevice1(device)) {
            getDeviceNumberString(number, device);
            sprintf1(text, getText("kT_MEMOVNotDetectedPS2"), number);
        } else if (!mpMemCard->IsFormatted1(device)) {
            getDeviceNumberString(number, device);
            sprintf1(text, getText("kT_MEMOVNotFormattedPS2"), number);
        } else if (mpMemCard->IsEncodingCorrect(device)) {
            getDeviceNumberString(number, device);
            if (strlen1(mDevices[device].szName) == 0)
                sprintf1(text, getText("kT_MEMMemDevicePS2"), number);
            else
                strcpy1(text, mDevices[device].szName);
        }
    } else {
        getDeviceNumberString(number, device);
        sprintf1(text, getText("kT_MEMOVNotDetectedPS2"), number);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetDeviceFreeString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
void cMCOverlayManager::GetDeviceFreeString(int device, unsigned short* text)
{
    if (mDevices[device].bPluggedIn && mDevices[device].bValid && mDevices[device].bFormatted
        && mDevices[device].bCorrectEncoding) {
        unsigned short name[256];
        unsigned short fmt[256];
        strcpy3(name, "Free");
        strcpy3(fmt, "%d %s");
        sprintf1(text, fmt, mDevices[device].iFreeSpace, name);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetFreeSpace__17cMCOverlayManageri);
#ifdef SKIP_ASM
int cMCOverlayManager::GetFreeSpace(int device)
{
    return mDevices[device].iFreeSpace;
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetDeviceTotalString__17cMCOverlayManageriPUs);
#ifdef SKIP_ASM
void cMCOverlayManager::GetDeviceTotalString(int device, unsigned short* text)
{
    unsigned short name[256];
    unsigned short fmt[256];
    if (!mDevices[device].bPluggedIn) {
        return;
    }
    if (mDevices[device].bValid && mDevices[device].bFormatted && mDevices[device].bCorrectEncoding) {
        strcpy3(name, "Total");
        strcpy3(fmt, "%d %s");
        sprintf1(text, fmt, mDevices[device].iTotalSpace, name);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", getProductCode__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
void cMCOverlayManager::getProductCode(unsigned short* buffer, int)
{
    strcpy3(buffer, "BASLUS-20772");
}
#endif

//100%
INCLUDE_ASM("main/memcard", getMaxDevicesSupported__17cMCOverlayManager);
#ifdef SKIP_ASM
// One card, however many slots there are.
int cMCOverlayManager::getMaxDevicesSupported()
{
    if (mMaxDevices < 0) {
        mMaxDevices = mpMemCard->GetMaxDevices();
        if (mMaxDevices > 1) {
            mMaxDevices = 1;
        }
    }
    return mMaxDevices;
}
#endif

//100%
INCLUDE_ASM("main/memcard", getDeviceState__17cMCOverlayManager);
#ifdef SKIP_ASM
sDeviceState cMCOverlayManager::getDeviceState()
{
    if (mCurrCheckDevice != mSelectedDevice)
        return mCurrDeviceStateLast;
    sDeviceState state;
    state.stateReg = 0;
    state.bInvalid = mpMemCard->IsInvalid1();
    state.bDamaged = mpMemCard->IsDamaged1() || mpMemCard->IsWrongDevice();
    state.bFull = !mpMemCard->GetNumFiles() && mpMemCard->GetFreeSpace() < mpMemCard->SpaceRequired1();
    state.bNoCard = !mpMemCard->IsAvailable1();
    state.bUnformatted = !mpMemCard->IsFormatted() || !mpMemCard->IsEncodingCorrect1();
    state.iFirstCorruptFile = 0;
    return state;
}
#endif

//100%
INCLUDE_ASM("main/memcard", updateDeviceStateMonitor__17cMCOverlayManager);
#ifdef SKIP_ASM
// Looks whether the card's state has changed. True until the front end has shown it to the player.
int cMCOverlayManager::updateDeviceStateMonitor()
{
    sDeviceState newState = getDeviceState();
    int changed = mCurrDeviceStateLast.stateReg != newState.stateReg;
    if (!mCurrDeviceStateAck || changed) {
        mCurrDeviceStateLast = newState;
        if (changed) {
            mCurrDeviceStateAck = callbackAcknowledgeCardStatusChange(newState.stateReg);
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

// Writes the three-letter name of file type mode, widened to 16 bits, into buf: "REP" (kMCFileType_Replay), "GAM"
// (kMCFileType_Profile) or "SET" (kMCFileType_Settings); other types leave it untouched.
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
extern "C" int func_00241DC0(void) {
    return 0x30;
}
#endif

//100%
INCLUDE_ASM("main/memcard", getDeviceNumberString__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
void cMCOverlayManager::getDeviceNumberString(unsigned short* text, int device)
{
    unsigned short fmt[256];
    strcpy3(fmt, "%d");
    sprintf1(text, fmt, device + 1);
}
#endif

//100%
INCLUDE_ASM("main/memcard", GetMessage__17cMCOverlayManagerPUsi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void setMessage(unsigned short* text, const char* id, const unsigned short* number)
{
    sprintf1(text, getText(id), number);
}

// What the manager is doing, for the player.
void cMCOverlayManager::GetMessage(unsigned short* text, int)
{
    unsigned short number[256];
    unsigned short deviceNumber[256];
    strcpy3(text, "");
    getDeviceNumberString(number, mSelectedDevice);
    switch (mState) {
    case kMCOverlay_Idle: case kMCOverlay_CheckCardsWait: case kMCOverlay_CheckCards: case kMCOverlay_ReadingCard:
    case kMCOverlay_Save: case kMCOverlay_PreSaveFile: case kMCOverlay_Load:
    case kMCOverlay_InitCardsCheck: case kMCOverlay_InitCardsCheckDone: case kMCOverlay_InitFileCheck:
    case kMCOverlay_InitFileCheckDone: case kMCOverlay_InitFileCheckWait: case kMCOverlay_InitFileCheckDevice:
        setMessage(text, "kT_MEMFECheckingCardPS2", number);
        break;
    case kMCOverlay_NoCardsError:
        getDeviceNumberString(deviceNumber, mSelectedDevice);
        setMessage(text, "kT_MEMOVNotDetectedPS2", deviceNumber);
        break;
    case kMCOverlay_FormatConfirm: case kMCOverlay_FormatProgress:
    case kMCOverlay_InitFormatConfirm: case kMCOverlay_InitFormatProgress:
        setMessage(text, "kT_MEMFormattingPS2", number);
        break;
    case kMCOverlay_CreateFile: case kMCOverlay_SaveFile: case kMCOverlay_SaveProgress: case kMCOverlay_SaveClosing:
        setMessage(text, "kT_MEMOVSaveSavingPS2NGC", number);
        break;
    case kMCOverlay_LoadStart: case kMCOverlay_LoadProgress: case kMCOverlay_LoadClosing: case kMCOverlay_LoadDoneWait:
        setMessage(text, "kT_MEMOVLoadingPS2NGC", number);
        break;
    case kMCOverlay_DeleteProgress: case kMCOverlay_DeleteDoneWait: case kMCOverlay_InitDeleteProgress:
        strcpy1(text, getText("kT_MEMDeletingPS2"));
        break;
    case kMCOverlay_FileExists:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GatherDeviceInfo__17cMCOverlayManager);
#ifdef SKIP_ASM
// Refreshes the info record of the device being checked (mCurrCheckDevice) through GatherDeviceInfo1().
void cMCOverlayManager::GatherDeviceInfo()
{
    GatherDeviceInfo1(mCurrCheckDevice);
}
#endif

//100%
INCLUDE_ASM("main/memcard", InitiateFileCheck__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::InitiateFileCheck()
{
    callbackSysRecheckFile();
    if (!mpMemCard->IsBusy()) {
        SetState(kMCOverlay_InitFileCheck);
    } else {
        SetState(kMCOverlay_InitFileCheckWait);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", RecheckCard__17cMCOverlayManager);
#ifdef SKIP_ASM
void cMCOverlayManager::RecheckCard()
{
    mCheckCard = false;
    if (!mpMemCard->IsBusy()) {
        SetState(kMCOverlay_CheckCardsWait);
    } else {
        SetState(kMCOverlay_CheckCards);
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", GatherDeviceInfo1__17cMCOverlayManageri);
#ifdef SKIP_ASM
void cMCOverlayManager::GatherDeviceInfo1(int device)
{
    mDevices[device].bValid = true;
    mDevices[device].bFormatted = true;
    mDevices[device].bCorrectEncoding = true;
    mDevices[device].bPluggedIn = true;
    MEM_fill(mDevices[device].szName, 0, sizeof(mDevices[device].szName));
    if (mpMemCard->IsInvalid(device) || mpMemCard->IsDamaged(device) || mpMemCard->IsWrongDevice1(device)) {
        mDevices[device].bValid = false;
        return;
    }
    if (!mpMemCard->IsFormatted1(device)) {
        mDevices[device].bFormatted = false;
        return;
    }
    if (!mpMemCard->IsEncodingCorrect(device)) {
        mDevices[device].bCorrectEncoding = false;
        return;
    }
    if (device == mCurrCheckDevice)
        mDevices[mCurrCheckDevice].iFreeSpace = mpMemCard->GetFreeSpace();
    mpMemCard->GetDeviceName(device, mDevices[device].szName, 100);
}
#endif

//100%
INCLUDE_ASM("main/memcard", __17cMCOverlayManager);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
cMCOverlayManager::cMCOverlayManager() : mFileType(2), mSave(0), mDelete(0), mFormatPressedBuffered(0)
{
    SetAction(kMCOVAction_DeviceSelect);
    mState = 0;
    mFileCursor = 0;
    mSaveProfileID = -1;
    mProgress = 0.0f;
    mStackDepth = 0;
    mDisplayWaitTicks = 0;
    mCardChanged = false;
    mSaveOk = false;
    mLoadOk = false;
    mDeleteOk = false;
    mCancelOk = false;
    mGetDir = false;
    mSize = 0;
    mLoadedSize = 0;
    mSavedSize = 0;
    mCheckSize = 0;
    mSaved = false;
    mMaxFiles = 0;
    mMaxDevices = kMaxDevicesUnknown;
    mWrapItems = 0;
    mRetryToInit = 0;
    mWriteInProgress = false;
    mPollForFullCard = 0;
    mPollForUnformatted = 0;
    mPollForNoCard = 0;
    mShowCardChangeNotify = 1;
    mFlash = 1.0f;
    mFlashStep = kFlashStep;
    MEM_fill(mDevices, 0, sizeof(mDevices));
    mLastMountedDevice = -1;
    mSelectedDevice = 0;
    mCurrCheckDevice = 0;
    mCurrDeviceStateLast.stateReg = 0;
    mCurrDeviceStateAck = false;
    MEM_fill(mActiveTitleString, 0, sizeof(mActiveTitleString));
    mpMemCard = 0;
    mCheckDeviceTicks = 5;
    mCheckAllowed = 0;
    mCheckCard = false;
    mSaveInProgress = false;
    mCurrDeleteFile = 0;
    callbackWriteStart = CallbackMemcard;
    callbackWriteUpdate = (bool (*)(int))Callbackpdate;
    callbackWriteEnd = CallbackMemcard;
    callbackSaveSuccess = CallbackMemcard;
    callbackConfirmSaveFailed = CallbackMemcard;
    callbackLoadStart = CallbackMemcard;
    callbackReadStart = CallbackMemcard;
    callbackReadUpdate = (bool (*)(int))Callbackpdate;
    callbackReadEnd = (bool (*)())CallbackFalse;
    callbackConfirmLoadFailed = CallbackMemcard;
    callbackReadSuccess = CallbackMemcard;
    callbackReadFailed = CallbackMemcard;
    callbackDeleteDone = CallbackTrue;
    callbackDeleteFailed = CallbackTrue;
    callbackFileNotFound = CallbackMemcard;
    callbackConfirmNoCards = CallbackMemcard;
    callbackFileCorrupt = CallbackMemcard;
    callbackConfirmOverwrite = CallbackMemcard;
    callbackConfirmFormat = CallbackMemcard;
    callbackConfirmFormatFail = CallbackMemcard;
    callbackConfirmFormatDone = CallbackMemcard;
    callbackConfirmDelete = CallbackMemcard;
    callbackConfirmInvalidCard = CallbackMemcard;
    callbackConfirmNoFreeBlocks = CallbackMemcard;
    callbackConfirmSaveTooBig = CallbackMemcard;
    callbackIsSavePressed = CallbackFalse;
    callbackIsDeletePressed = CallbackFalse;
    callbackIsCancelPressed = CallbackFalse;
    callbackIsOverwritePressed = CallbackFalse;
    callbackIsDeviceSelected = CallbackFalse;
    callbackIsLoadPressed = CallbackFalse;
    callbackIsNextDevicePressed = CallbackFalse;
    callbackIsPrevDevicePressed = CallbackFalse;
    callbackIsRetryPressed = CallbackFalse;
    callbackIsFormatPressed = CallbackFalse;
    callbackSaveFileCorrupt = CallbackMemcard;
    callbackCardsChecked = CallbackMemcard;
    callbackFileChecked = CallbackMemcard;
    callbackDisplayNoFiles = CallbackMemcard;
    callbackDisplayNoCards = CallbackMemcard;
    callbackFileExists = CallbackMemcard;
    callbackLoadReady = CallbackMemcard;
    callbackCardChanged = CallbackMemcard;
    callbackSysRecheckFile = CallbackMemcard;
    callbackAcknowledgeCardStatusChange = (int (*)(int))CallbackFalse;
    for (int i = 0; i < kMaxDevices; i++) {
        MEM_fill(&mDevices[i], 0, sizeof(mDevices[i]));
    }
}
#endif

//100%
INCLUDE_ASM("main/memcard", _$_17cMCOverlayManager);
#ifdef SKIP_ASM
// Destroys the memory-card overlay manager: clears the save-in-progress flag (mSaveInProgress) and
// frees the object when asked.
cMCOverlayManager::~cMCOverlayManager()
{
    mSaveInProgress = false;
}
#endif
