#include "common.h"
#include "ui/uistate.h"
#include "movie/mcoverlaymanager.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/festatelogin.h"
#include "fe/festaterelogin.h"
#include "fe/festatetrophyroom.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uiicon.h"
#include "fe/fememcard.h"
#include "ui/uiengine.h"
#include "fe/festaterewardsroom.h"
#include "online/onlineevent.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "fe/festateoptionssound.h"
#include "sound/soundsys.h"
#include "be/be.h"
#include "be/beintsavefile.h"
#include "fe/fecustom.h"
#include "replay/replay.h"
#include "ui/uiscreen.h"
#include "be/beintoption.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "fe/festatenetconfig.h"
#include "fe/festateonlinemainmenu.h"
#include "util/locale.h"
#include "fe/fepopupconfirm.h"
#include "fe/festatenethelppopup.h"
#include "ui/uiinput.h"
#include "util/bxmemcard.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/fememcard", __10cFEMemCardP9cUIEnginei12tOVStateEnum);
#ifdef SKIP_ASM
/**
 * Constructs a memory-card overlay state of type @p memCardType for overlay id @p overlayId: cFEMemCard::cFEMemCard's
 * work, but with mOVID = @p overlayId.
 *
 * The inline cOVState constructor (fe/ovstate.h) runs cUIState's with @p engine, stores @p overlayId in mOVID, clears
 * mDoneTransition, mAllowPauseMenu and mRemovePDA and copies " " into mszChatBuff; then initFEMemCard sets the screen
 * up for @p memCardType. cOVState_SAVEREPLAY::cOVState_SAVEREPLAY and cOVState_SAVEOPTIONS::cOVState_SAVEOPTIONS
 * (fe/ovstatepause) call it with types 1 and 2.
 *
 * @param engine  the UI engine, passed on to cUIState's constructor
 * @param memCardType  the memory-card screen type, passed to cFEMemCard::initFEMemCard
 * @param overlayId  the overlay id, stored in mOVID
 */
cFEMemCard::cFEMemCard(cUIEngine* engine, int memCardType, tOVStateEnum overlayId) : cOVState(engine, overlayId)
{
    initFEMemCard(memCardType);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", __10cFEMemCardP9cUIEnginei);
#ifdef SKIP_ASM
/**
 * Constructs the memory card screen base used by the profile, autosave and save screens.
 *
 * The inline cOVState constructor (fe/ovstate.h) runs cUIState's with @p engine and overlay id 0 (kOVSTATE_NULL):
 * mOVID, mDoneTransition, mAllowPauseMenu and mRemovePDA are cleared and mszChatBuff gets " "; then initFEMemCard (On
 * Tour initFEMemCard) sets the screen up for @p iType.
 *
 * @param engine  the UI engine, passed on to cUIState's constructor
 * @param iType  what the screen is for (On Tour iType)
 */
cFEMemCard::cFEMemCard(cUIEngine* engine, int iType) : cOVState(engine, kOVSTATE_NULL)
{
    initFEMemCard(iType);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", _$_10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Destroys a memory-card screen: clears the live-screen pointer cFEMemCard_mInstance; its cOVState and cUIState parts
 * do the rest and free it when asked. The destructors of every memory-card screen (cFEStateMemCard,
 * cFEStateProfileLoad, cFEStateOptionsDeviceSelect and the cOVState_ save overlays) end in it.
 */
cFEMemCard::~cFEMemCard()
{
    cFEMemCard_mInstance = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onWidgetMenu__10cFEMemCardP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the memory-card screens' menu events: 0x100 for events 8 and 9, otherwise 0x101.
 *
 * onWidgetMenu slot (+0xA4) of cFEMemCard's vtable cFEMemCard_vtbl, also used by cOVState_AUTOSAVE_vtbl, cOVState_SAVEOPTIONS_vtbl and
 * cOVState_SAVEREPLAY_vtbl.
 *
 * @param menu  the menu that asks (not used)
 * @param key  the menu event
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
int cFEMemCard::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 8) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", initFEMemCard__10cFEMemCardi);
#ifdef SKIP_ASM
extern "C" void getFileName__17cMCOverlayManageriPUsi(void* app, int a, char* buf, int n);
extern "C" void sprintf1(void* dst, char* a, char* b, char* c);
// PORT: callback function addresses taken through asm-label views (their real prototypes vary).
extern char cFEMemCard_writeStart_a5488[] __asm__("writeStart__10cFEMemCard");
extern char cFEMemCard_callbackWriteUpdate_a5488[] __asm__("callbackWriteUpdate__10cFEMemCardi");
extern char cFEMemCard_writeDone_a5488[] __asm__("writeDone__10cFEMemCard");
extern char cFEMemCard_callbackSaveSuccess_a5488[] __asm__("callbackSaveSuccess__10cFEMemCard");
extern char cFEMemCard_callbackConfirmSaveFailed_a5488[] __asm__("callbackConfirmSaveFailed__10cFEMemCard");
extern char cFEMemCard_readStart_a5488[] __asm__("readStart__10cFEMemCard");
extern char cFEMemCard_callbackReadUpdate_a5488[] __asm__("callbackReadUpdate__10cFEMemCardi");
extern char cFEMemCard_readDone_a5488[] __asm__("readDone__10cFEMemCard");
extern char cFEMemCard_callbackConfirmLoadFailed_a5488[] __asm__("callbackConfirmLoadFailed__10cFEMemCard");
extern char cFEMemCard_callbackReadSuccess_a5488[] __asm__("callbackReadSuccess__10cFEMemCard");
extern char cFEMemCard_callbackDeleteDone_a5488[] __asm__("callbackDeleteDone__10cFEMemCard");
extern char cFEMemCard_callbackDeleteFailed_a5488[] __asm__("callbackDeleteFailed__10cFEMemCard");
extern char cFEMemCard_callbackFileNotFound_a5488[] __asm__("callbackFileNotFound__10cFEMemCard");
extern char cFEMemCard_callbackConfirmNoCards_a5488[] __asm__("callbackConfirmNoCards__10cFEMemCard");
extern char cFEMemCard_callbackFileCorrupt_a5488[] __asm__("callbackFileCorrupt__10cFEMemCard");
extern char cFEMemCard_callbackConfirmOverwrite_a5488[] __asm__("callbackConfirmOverwrite__10cFEMemCard");
extern char cFEMemCard_callbackConfirmFormat_a5488[] __asm__("callbackConfirmFormat__10cFEMemCard");
extern char cFEMemCard_callbackConfirmFormatFail_a5488[] __asm__("callbackConfirmFormatFail__10cFEMemCard");
extern char cFEMemCard_callbackConfirmFormatDone_a5488[] __asm__("callbackConfirmFormatDone__10cFEMemCard");
extern char cFEMemCard_callbackConfirmDelete_a5488[] __asm__("callbackConfirmDelete__10cFEMemCard");
extern char cFEMemCard_callbackConfirmInvalidCard_a5488[] __asm__("callbackConfirmInvalidCard__10cFEMemCard");
extern char cFEMemCard_callbackConfirmNoFreeBlocks_a5488[] __asm__("callbackConfirmNoFreeBlocks__10cFEMemCard");
extern char cFEMemCard_callbackConfirmSaveTooBig_a5488[] __asm__("callbackConfirmSaveTooBig__10cFEMemCard");
extern char cFEMemCard_isSavePressed_a5488[] __asm__("isSavePressed__10cFEMemCard");
extern char cFEMemCard_isDeletePressed_a5488[] __asm__("isDeletePressed__10cFEMemCard");
extern char cFEMemCard_isCancelPressed_a5488[] __asm__("isCancelPressed__10cFEMemCard");
extern char cFEMemCard_isOWPressed_a5488[] __asm__("isOWPressed__10cFEMemCard");
extern char cFEMemCard_isDeviceSelected_a5488[] __asm__("isDeviceSelected__10cFEMemCard");
extern char cFEMemCard_isLoadPressed_a5488[] __asm__("isLoadPressed__10cFEMemCard");
extern char cFEMemCard_isNextMCPressed_a5488[] __asm__("isNextMCPressed__10cFEMemCard");
extern char cFEMemCard_isPrevMCPressed_a5488[] __asm__("isPrevMCPressed__10cFEMemCard");
extern char cFEMemCard_callbackIsRetryPressed_a5488[] __asm__("callbackIsRetryPressed__10cFEMemCard");
extern char cFEMemCard_isFormatPressed_a5488[] __asm__("isFormatPressed__10cFEMemCard");
extern char cFEMemCard_callbackSaveFileCorrupt_a5488[] __asm__("callbackSaveFileCorrupt__10cFEMemCard");
extern char cFEMemCard_callbackCardsChecked_a5488[] __asm__("callbackCardsChecked__10cFEMemCard");
extern char cFEMemCard_callbackFileChecked_a5488[] __asm__("callbackFileChecked__10cFEMemCard");
extern char cFEMemCard_callbackDisplayNoFiles_a5488[] __asm__("callbackDisplayNoFiles__10cFEMemCard");
extern char cFEMemCard_callbackDisplayNoCards_a5488[] __asm__("callbackDisplayNoCards__10cFEMemCard");
extern char cFEMemCard_callbackFileExists_a5488[] __asm__("callbackFileExists__10cFEMemCard");
extern char cFEMemCard_callbackCardChanged_a5488[] __asm__("callbackCardChanged__10cFEMemCard");

/**
 * Sets up a memory-card screen: makes it the active instance, plugs the front end's handlers into the memory-card
 * manager and sizes the manager's file operations for the screen's save kind.
 *
 * Stores @p self_ in cFEMemCard_mInstance and fills 40 of the 45 cMCOverlayManager callback slots
 * (cSSXApp::getMCManager): callbackWriteStart = cFEMemCard::writeStart, callbackWriteUpdate = cFEMemCard::callbackWriteUpdate,
 * callbackWriteEnd = cFEMemCard::writeDone, callbackReadStart = cFEMemCard::readStart, callbackReadUpdate =
 * cFEMemCard::callbackReadUpdate, callbackReadEnd = cFEMemCard::readDone, the cFEMemCard_callback* handlers in the slots of the
 * same name, the button queries (cFEMemCard::isSavePressed, cFEMemCard::isCancelPressed,
 * cFEMemCard::callbackIsRetryPressed, ...) in the callbackIs* slots, and unnamed handlers (cFEMemCard::callbackConfirmOverwrite ...
 * cFEMemCard::callbackDisplayNoFiles) in the rest; callbackLoadStart, callbackReadFailed, callbackLoadReady, callbackSysRecheckFile and
 * callbackAcknowledgeCardStatusChange keep their defaults.
 *
 * Then stores @p mode at +0x1BC and 25 at +0x19C, zeroes the state words from +0x1A0 to +0x228 and the short at +0x9C,
 * and calls cMCOverlayManager::ManagerGainState (On Tour cMCOverlayManager::ManagerGainState). By mode it sets the manager's write size, read
 * size and file type (cMCOverlayManager::writeSetSize, cMCOverlayManager::readSetSize,
 * cMCOverlayManager::readSetFileType): kTYPE_GAMEOPTIONS = settings, cBESaveInterface::getSaveGameSize bytes, file
 * type 2 ("SET"); kTYPE_REPLAY = replay, 0x80000 bytes, file type 0 ("REP"); anything else = profile,
 * cBESaveInterface::getSaveProfileSize bytes, file type 1 ("GAM"). Last it builds the 16-bit file-name wildcard
 * "<product code>-<type>*" ("%s-%s*" with cMCOverlayManager::getProductCode and cMCOverlayManager::getFileName for mFileType) at +0x11C.
 *
 * @param mode  the save kind: kTYPE_PROFILE, kTYPE_REPLAY or kTYPE_GAMEOPTIONS (On Tour iType)
 */
void cFEMemCard::initFEMemCard(int mode)
{
    cSSXApp* gapp = SSXApp;
    cFEMemCard_mInstance = this;
    mState = 0;
    mScreenStatus = 0;
    cMCOverlayManager* app = (cMCOverlayManager*)gapp->getMCManager();
    app->callbackWriteStart = (void (*)())cFEMemCard_writeStart_a5488;
    app->callbackReadStart = (void (*)())cFEMemCard_readStart_a5488;
    app->callbackWriteEnd = (void (*)())cFEMemCard_writeDone_a5488;
    app->callbackReadEnd = (int (*)())cFEMemCard_readDone_a5488;
    app->callbackIsCancelPressed = (int (*)())cFEMemCard_isCancelPressed_a5488;
    app->callbackIsDeletePressed = (int (*)())cFEMemCard_isDeletePressed_a5488;
    app->callbackIsSavePressed = (int (*)())cFEMemCard_isSavePressed_a5488;
    app->callbackIsOverwritePressed = (int (*)())cFEMemCard_isOWPressed_a5488;
    app->callbackIsDeviceSelected = (int (*)())cFEMemCard_isDeviceSelected_a5488;
    app->callbackIsLoadPressed = (int (*)())cFEMemCard_isLoadPressed_a5488;
    app->callbackIsNextDevicePressed = (int (*)())cFEMemCard_isNextMCPressed_a5488;
    app->callbackIsPrevDevicePressed = (int (*)())cFEMemCard_isPrevMCPressed_a5488;
    app->callbackIsRetryPressed = (int (*)())cFEMemCard_callbackIsRetryPressed_a5488;
    app->callbackWriteUpdate = (int (*)(int))cFEMemCard_callbackWriteUpdate_a5488;
    app->callbackConfirmOverwrite = (void (*)())cFEMemCard_callbackConfirmOverwrite_a5488;
    app->callbackFileCorrupt = (void (*)())cFEMemCard_callbackFileCorrupt_a5488;
    app->callbackReadUpdate = (int (*)(int))cFEMemCard_callbackReadUpdate_a5488;
    app->callbackIsFormatPressed = (int (*)())cFEMemCard_isFormatPressed_a5488;
    app->callbackConfirmFormat = (void (*)())cFEMemCard_callbackConfirmFormat_a5488;
    app->callbackConfirmFormatDone = (void (*)())cFEMemCard_callbackConfirmFormatDone_a5488;
    app->callbackConfirmFormatFail = (void (*)())cFEMemCard_callbackConfirmFormatFail_a5488;
    app->callbackConfirmDelete = (void (*)())cFEMemCard_callbackConfirmDelete_a5488;
    app->callbackFileNotFound = (void (*)())cFEMemCard_callbackFileNotFound_a5488;
    app->callbackReadSuccess = (void (*)())cFEMemCard_callbackReadSuccess_a5488;
    app->callbackConfirmLoadFailed = (void (*)())cFEMemCard_callbackConfirmLoadFailed_a5488;
    app->callbackConfirmNoCards = (void (*)())cFEMemCard_callbackConfirmNoCards_a5488;
    app->callbackConfirmInvalidCard = (void (*)())cFEMemCard_callbackConfirmInvalidCard_a5488;
    app->callbackConfirmSaveFailed = (void (*)())cFEMemCard_callbackConfirmSaveFailed_a5488;
    app->callbackSaveSuccess = (void (*)())cFEMemCard_callbackSaveSuccess_a5488;
    app->callbackConfirmSaveTooBig = (void (*)())cFEMemCard_callbackConfirmSaveTooBig_a5488;
    app->callbackDeleteDone = (int (*)())cFEMemCard_callbackDeleteDone_a5488;
    app->callbackDeleteFailed = (int (*)())cFEMemCard_callbackDeleteFailed_a5488;
    app->callbackSaveFileCorrupt = (void (*)())cFEMemCard_callbackSaveFileCorrupt_a5488;
    app->callbackCardsChecked = (void (*)())cFEMemCard_callbackCardsChecked_a5488;
    app->callbackFileChecked = (void (*)())cFEMemCard_callbackFileChecked_a5488;
    app->callbackDisplayNoFiles = (void (*)())cFEMemCard_callbackDisplayNoFiles_a5488;
    app->callbackDisplayNoCards = (void (*)())cFEMemCard_callbackDisplayNoCards_a5488;
    app->callbackConfirmNoFreeBlocks = (void (*)())cFEMemCard_callbackConfirmNoFreeBlocks_a5488;
    app->callbackFileExists = (void (*)())cFEMemCard_callbackFileExists_a5488;
    app->callbackCardChanged = (void (*)())cFEMemCard_callbackCardChanged_a5488;
    mPopupType = 25;
    mType = mode;
    mIsProcessing = 0;
    mIsDone = 0;
    mIsLoadWait = 0;
    mIsLoadDoneOK = 0;
    mIsInvalidConfirmed = 0;
    mSlot = 0;
    mPlayerIdx = 0;
    mIsManagerStarted = 0;
    mIsSavePressed = 0;
    mIsDeletePressed = 0;
    mIsCancelPressed = 0;
    mIsFormatPressed = 0;
    mIsRetryPressed = 0;
    mIsOverwriteOK = 0;
    mIsLoadPressed = 0;
    mDoNextMemCard = 0;
    mDoPrevMemCard = 0;
    mLoadBEData = 0;
    mAutoLoadOn = 0;
    mAutoSaveOn = 0;
    mFirstCheck = 0;
    mIsStatusPopupOn = 0;
    mStatusPopup = 0;
    mLastSelectedDevice = 0;
    mProcessingKeyboard = 0;
    mpKeyboard = 0;
    mDeleteButtonActive = 0;
    mMainButtonActive = 0;
    mBufferState = 0;
    mpStartReadBuffer = 0;
    mpReadBuffer = 0;
    mIsReplayAlloc = 0;
    mLastLoadFileName[0] = 0;
    app->ManagerGainState();
    cBE::getBE()->getInterface(5);
    if (mType == kTYPE_GAMEOPTIONS)
    {
        int n = cBESaveInterface::getSaveGameSize();
        app->writeSetSize(n);
        app->readSetSize(n);
        app->readSetFileType(kMCFileType_Settings);
    }
    else if (mType == kTYPE_REPLAY)
    {
        app->writeSetSize(0x80000);
        app->readSetSize(0x80000);
        app->readSetFileType(kMCFileType_Replay);
    }
    else
    {
        int n = cBESaveInterface::getSaveProfileSize();
        app->writeSetSize(n);
        app->readSetSize(n);
        app->readSetFileType(kMCFileType_Profile);
    }
    char saveType[0x200];
    char productCode[0x200];
    char format[0x200];
    getFileName__17cMCOverlayManageriPUsi(app, app->mFileType, saveType, 0x100);
    strcpy3((unsigned short*)format, "%s-%s*");
    cMCOverlayManager::getProductCode(productCode, 0x100);
    sprintf1(&mFileName[0], format, productCode, saveType);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onDestroyScreen__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Memory card screen teardown: releases the save buffers and shuts the memory card manager down.
 *
 * In replay mode (+0x1BC == kTYPE_REPLAY) with an external replay buffer (+0x228 == keBufferState_ReplayExternal) that
 * was not kept (+0x1B4 == 0), releases the save interface's replay buffer (cBESaveInterface::releaseReplayBuffer) and
 * forgets it; always releases its general buffer (cBESaveInterface::releaseBuffer). If the memory card manager is
 * active (+0x434), cleans it up (cMCOverlayManager::cleanUp, cMCOverlayManager::ManagerLoseState,
 * cMCOverlayManager::purge). A buffer this screen allocated (+0x228 == keBufferState_Valid) is freed. Ends with
 * cOVState::onDestroyScreen.
 */
void cFEMemCard::onDestroyScreen()
{
    cBESaveInterface* iface = (cBESaveInterface*)cBE::getBE()->getInterface(5);
    if (mType == cFEMemCard::kTYPE_REPLAY && mBufferState == cFEMemCard::keBufferState_ReplayExternal
        && mIsLoadDoneOK == 0) {
        iface->releaseReplayBuffer();
        mpStartReadBuffer = 0;
        mpReadBuffer = 0;
        mBufferState = 0;
    }
    iface->releaseBuffer();
    cMCOverlayManager* app = (cMCOverlayManager*)((char*)SSXApp->getMCManager());
    if ((int)app->mpMemCard != 0) {
        app->cleanUp();
        app->ManagerLoseState();
        app->purge();
    }
    if (mBufferState == cFEMemCard::keBufferState_Valid) {
        mBufferState = 0;
        if (mpStartReadBuffer != 0) {
            cMemMan_free(mpStartReadBuffer);
        }
        mpStartReadBuffer = 0;
        mpReadBuffer = 0;
    }
    cOVState::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", writeStart__10cFEMemCard);
#ifdef SKIP_ASM
extern "C" int generateSaveProfile__16cBESaveInterfacei(void* iface, int a);
// PORT: the unit declares strcpy3 as void; it returns dst (bound by asm label so the call is a call_value).
extern "C" void sprintf1_59A0(char* dst, char* fmt, char* a, char* b, int n) __asm__("sprintf1");
extern "C" void GetMessage__17cMCOverlayManagerPUsi(void* app, char* buf, int n);


/**
 * Memory card callback: starts writing the current save (settings, replay or profile).
 *
 * kTYPE_GAMEOPTIONS (cFEMemCard_mInstance +0x1BC) writes settings (cMCOverlayManager::SettingsWriteStart). kTYPE_REPLAY
 * saves the replay: cReplay::initSave,
 * a read buffer of the back end's data size filled by cBE_writeToData, then cMCOverlayManager_WriteFile under a title built from
 * the file name and "%s %s%04d". kTYPE_PROFILE saves the profile from the save interface
 * (cBESaveInterface::generateSaveProfile, cBESaveInterface::getSaveProfileSize). The first time (+0x210 and +0x208
 * clear), also shows the manager's current message through virtual slot 36 and sets +0x210.
 */
void cFEMemCard::writeStart()
{
    char name[144];
    char title[144];
    char slot[0x200];
    char fmt1[0x200];
    char fmt2[0x200];
    cMCOverlayManager* app = (cMCOverlayManager*)SSXApp->getMCManager();
    int mode = cFEMemCard_mInstance->mType;
    if (mode == cFEMemCard::kTYPE_GAMEOPTIONS) {
        app->SettingsWriteStart();
    } else if (mode == cFEMemCard::kTYPE_REPLAY) {
        cReplay* replay = SSXApp->Game->Replay;
        cFEMemCard_mInstance->mIsReplayAlloc = mode;
        replay->initSave();
        int size = cBE::getBE()->getDataSize();
        cFEMemCard_mInstance->createReadBuffer(size);
        cBE::getBE()->writeToData(cFEMemCard_mInstance->mpStartReadBuffer);
        getFileName__17cMCOverlayManageriPUsi(app, 0, name, 65);
        strcpy3((unsigned short*)fmt1, "%s-%s%04d");
        cMCOverlayManager::getProductCode(slot, 0x100);
        sprintf1_59A0(title, fmt1, slot, name, app->mFileCursor + 1);
        app->WriteFile((unsigned short*)title, (int)cFEMemCard_mInstance->mpStartReadBuffer, size);
    } else {
        cMCOverlayManager* app2 = (cMCOverlayManager*)SSXApp->getMCManager();
        void* iface = cBE::getBE()->getInterface(5);
        int profileData = generateSaveProfile__16cBESaveInterfacei(iface, cFEMemCard_mInstance->mPlayerIdx);
        int profileSize = cBESaveInterface::getSaveProfileSize();
        getFileName__17cMCOverlayManageriPUsi(app2, 1, name, 65);
        strcpy3((unsigned short*)fmt2, "%s-%s%04d");
        cMCOverlayManager::getProductCode(slot, 0x100);
        sprintf1_59A0(title, fmt2, slot, name, app2->mFileCursor + 1);
        app2->WriteFile((unsigned short*)title, profileData, profileSize);
    }
    cFEMemCard* fe = cFEMemCard_mInstance;
    if (fe->mIsStatusPopupOn == 0 && fe->mAutoSaveOn == 0) {
        fe->mPopupType = 22;
        char* buf = (char*)operator_new(1600, "Temp String", 0x100, 0);
        GetMessage__17cMCOverlayManagerPUsi(app, buf, 800);
        cFEMemCard_mInstance->getPopup((unsigned short*)buf, true, true, 0, false, true);
        cFEMemCard_mInstance->mIsStatusPopupOn = 1;
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackReadUpdate__10cFEMemCardi);
#ifdef SKIP_ASM
extern "C" void cMCOverlayManager_ReadData(void* self, char* a, int n);
extern "C" int MEM_crc16(void* buf, int size, int seed);

/**
 * Memory card read progress callback: checks and loads a replay as it arrives.
 *
 * Only replay reads (kTYPE_REPLAY) are handled; others return true. On the first call after the read started, CRCs the
 * data (seed 0xFBEA) and compares it with the 4 bytes after it: on a mismatch releases the replay buffer, clears
 * the buffer state and returns false; otherwise sets gWeHaveToClearTheBackEnd and loads the back end from it
 * (cBE_readFromData__FPvi). Then asks the manager for the next chunk of up to 0x4000 bytes (cMCOverlayManager_ReadData).
 *
 * @param size  bytes to read next
 * @return false when the replay failed its CRC check, else true
 */
bool cFEMemCard::callbackReadUpdate(int size)
{
    cFEMemCard* memCard = cFEMemCard_mInstance;
    int mode = memCard->mType;
    if (mode != cFEMemCard::kTYPE_REPLAY) {
        return true;
    }
    if (memCard->mLoadBEData != 0) {
        memCard->mLoadBEData = 0;
        char* base = memCard->mpReadBuffer;
        int crc = MEM_crc16(memCard->mpReadBuffer, cBE::getBE()->getDataSize() - 4, 64490);
        cFEMemCard_mInstance->mpReadBuffer += cBE::getBE()->getDataSize() - 4;
        int stored = 0;
        memcpy(&stored, cFEMemCard_mInstance->mpReadBuffer, 4);
        cFEMemCard_mInstance->mpReadBuffer += 4;
        if (crc != stored) {
            ((cBESaveInterface*)cBE::getBE()->getInterface(5))->releaseReplayBuffer();
            cFEMemCard_mInstance->mpStartReadBuffer = 0;
            cFEMemCard_mInstance->mpReadBuffer = 0;
            cFEMemCard_mInstance->mBufferState = 0;
            return false;
        }
        gWeHaveToClearTheBackEnd = mode;
        cBE::getBE()->readFromData((int)base);
    }
    if (size > 0) {
        if (size > 0x4000) {
            size = 0x4000;
        }
        cMCOverlayManager_ReadData(SSXApp->getMCManager(), cFEMemCard_mInstance->mpReadBuffer, size);
        cFEMemCard_mInstance->mpReadBuffer += size;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackWriteUpdate__10cFEMemCardi);
#ifdef SKIP_ASM
/**
 * Memory-card write-progress callback: feeds the manager the next block of a replay being saved.
 *
 * Only replay saves (mode +0x1BC of cFEMemCard_mInstance == kTYPE_REPLAY) are handled. cReplay_getSaveData on
 * SSXApp->Game->Replay produces the next block; when it does, cMCOverlayManager_WriteData writes it through the manager
 * (cSSXApp::getMCManager) and adds its size to mSavedSize.
 *
 * @param key  the size the manager asks for; cReplay_getSaveData overwrites it with the size of the produced block
 * @return true when a block was handed over, false when the replay is complete or the screen is not saving a replay
 */
bool cFEMemCard::callbackWriteUpdate(int key)
{
    int out;
    if ((cFEMemCard_mInstance)->mType == cFEMemCard::kTYPE_REPLAY) {
        cMCOverlayManager* mcManager = (cMCOverlayManager*)SSXApp->getMCManager();
        if (SSXApp->Game->Replay->getSaveData((char**)&out, key) != 0) {
            mcManager->WriteData(out, key);
            return true;
        }
        return false;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", readStart__10cFEMemCard);
#ifdef SKIP_ASM
extern "C" void cMCOverlayManager_readFile(void* self, int a, char* b, int c);


// PORT: cFEMemCard_mInstance holds the trophy room state pointer.
extern "C" int getReplayBuffer__16cBESaveInterface(void* iface);

/**
 * Memory card callback: starts reading a save (settings, replay or profile) into a buffer.
 *
 * Marks the read as started (+0x1B0 = 1, +0x1B4 = 0) and gives the manager the slot (+0x1D8). kTYPE_GAMEOPTIONS reads
 * a save game of cBESaveInterface::getSaveGameSize's size into a new read buffer; kTYPE_REPLAY reads a replay
 * straight into the save interface's replay buffer (cBESaveInterface::getReplayBuffer) and flags it for the CRC check
 * in cFEMemCard::callbackReadUpdate; kTYPE_PROFILE reads a
 * profile of cBESaveInterface::getSaveProfileSize's size. Each read starts with cMCOverlayManager_readFile.
 */
void cFEMemCard::readStart()
{
    void* iface = cBE::getBE()->getInterface(5);
    cMCOverlayManager* app = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEMemCard* memCard = cFEMemCard_mInstance;
    memCard->mIsLoadWait = 1;
    memCard->mIsLoadDoneOK = 0;
    app->mFileCursor = memCard->mSlot;
    int mode = memCard->mType;
    switch (mode) {
    case cFEMemCard::kTYPE_GAMEOPTIONS: {
        int n = cBESaveInterface::getSaveGameSize();
        cFEMemCard_mInstance->createReadBuffer(n);
        cMCOverlayManager_readFile(app, cFEMemCard_mInstance->mSlot, (cFEMemCard_mInstance->mpReadBuffer), n);
        break;
    }
    case cFEMemCard::kTYPE_REPLAY: {
        cFEMemCard_mInstance->mBufferState = 2;
        int replayBuffer = getReplayBuffer__16cBESaveInterface(iface);
        cFEMemCard* memCardInst = cFEMemCard_mInstance;
        (*(int*)&memCardInst->mpStartReadBuffer) = (*(int*)&memCardInst->mpReadBuffer) = replayBuffer;
        cMCOverlayManager_readFile(app, memCardInst->mSlot, (memCardInst->mpReadBuffer), cBE::getBE()->getDataSize());
        cFEMemCard_mInstance->mLoadBEData = mode;
        break;
    }
    case cFEMemCard::kTYPE_PROFILE: {
        int n = cBESaveInterface::getSaveProfileSize();
        cFEMemCard_mInstance->createReadBuffer(n);
        cMCOverlayManager_readFile(app, cFEMemCard_mInstance->mSlot, (cFEMemCard_mInstance->mpReadBuffer), n);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", writeDone__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Memory-card write-finished callback; does nothing.
 *
 * cFEMemCard::initFEMemCard installs it as the manager's callbackWriteEnd.
 */
void cFEMemCard::writeDone()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", readDone__10cFEMemCard);
#ifdef SKIP_ASM
extern "C" void setSoundMode__10cFEMemCardUi(unsigned int mode);

struct sSndCfg_1D5F40 {
    unsigned int sfxVol : 4;        // bits 0-3
    unsigned int musicVol : 4;      // bits 4-7
    unsigned int speechVol : 4;     // bits 8-11
    unsigned int output : 2;        // bits 12-13
    unsigned int pad14 : 2;
    int iUseArcadeSFX : 1;          // bit 16
    int iUseDJSpeech : 1;           // bit 17
    int pad18 : 14;
    char rest[0x288 - 4];
};
// PORT: cBEOptionInterface_mOption is viewed with different types across the program; view bound by asm label
extern sSndCfg_1D5F40 cBEOptionInterface_mOption_1D5F40 __asm__("cBEOptionInterface_mOption");

static inline sSndCfg_1D5F40 Cfg_1D5F40()
{
    return cBEOptionInterface_mOption_1D5F40;
}


/**
 * Memory-card read-finished callback: loads what was read into the back end and frees the read buffer.
 *
 * With the save interface (back-end interface 5) it handles the read by the screen's mode (+0x1BC of
 * cFEMemCard_mInstance). kTYPE_GAMEOPTIONS (settings) loads the buffer at +0x1D0 with cBESaveInterface::loadSaveGame
 * (On Tour cBESaveInterface::loadSaveGame) and, when the audio object exists (cAudioInterface::bxAudio), applies the
 * loaded sound options from cBEOptionInterface_mOption: the output mode (bits 12-13) through cFEMemCard::setSoundMode,
 * the SFX, speech and music volumes (4-bit fields) through cSSXAudio::ApplyMusicVolume, cSSXAudio::SetSFXVolume and
 * cSSXAudio::ApplySpeechVolume, bit 17 through cSSXAudio::SetDJSpeech and bit 16 through cSSXAudio::SetArcadeSFX.
 * kTYPE_PROFILE loads it with cBESaveInterface::loadSaveProfile (On Tour loadSaveProfile) into slot +0x1CC.
 * kTYPE_REPLAY does nothing here. A failed load returns false at once, keeping the buffer.
 *
 * Afterwards, when the buffer state (+0x228) is keBufferState_Valid (allocated by this screen), frees the allocation at
 * +0x1D4 and clears +0x1D0, +0x1D4 and +0x228.
 *
 * @return false when the save interface rejected the data, else true
 */
bool cFEMemCard::readDone()
{
    cBESaveInterface* iface = (cBESaveInterface*)cBE::getBE()->getInterface(5);
    switch ((cFEMemCard_mInstance)->mType) {
    case cFEMemCard::kTYPE_GAMEOPTIONS:
        if (!iface->loadSaveGame((cFEMemCard_mInstance)->mpReadBuffer))
            return false;
        if (cAudioInterface::bxAudio() != 0) {
            cBE::getBE()->getInterface(4);
            cFEMemCard::setSoundMode(Cfg_1D5F40().output);
            cAudioInterface::bxAudio()->ApplyMusicVolume(Cfg_1D5F40().sfxVol);
            cAudioInterface::bxAudio()->SetSFXVolume(Cfg_1D5F40().speechVol);
            cAudioInterface::bxAudio()->ApplySpeechVolume(Cfg_1D5F40().musicVol);
            cAudioInterface::bxAudio()->SetDJSpeech(Cfg_1D5F40().iUseDJSpeech != 0);
            cAudioInterface::bxAudio()->SetArcadeSFX(Cfg_1D5F40().iUseArcadeSFX != 0);
        }
        break;
    case cFEMemCard::kTYPE_PROFILE:
        if (!iface->loadSaveProfile((cFEMemCard_mInstance)->mpReadBuffer, (cFEMemCard_mInstance)->mPlayerIdx))
            return false;
        break;
    case cFEMemCard::kTYPE_REPLAY:
        break;
    }
    if ((cFEMemCard_mInstance)->mBufferState == cFEMemCard::keBufferState_Valid) {
        if ((cFEMemCard_mInstance)->mpStartReadBuffer != 0)
            cMemMan_free((cFEMemCard_mInstance)->mpStartReadBuffer);
        (cFEMemCard_mInstance)->mpReadBuffer = 0;
        (cFEMemCard_mInstance)->mpStartReadBuffer = 0;
        (cFEMemCard_mInstance)->mBufferState = 0;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", setSoundMode__10cFEMemCardUi);
#ifdef SKIP_ASM
/**
 * Switches the audio output mode, restarting the sound system when the mode changes.
 *
 * The output setting @p mode maps to an SSXAUDIO mode: kSpeakerSurround -> keSOUNDDEF_MODE_DOLBYSURROUND, kSpeakerMono
 * -> keSOUNDDEF_MODE_MONO, kSpeakerDTS -> 3, anything else -> keSOUNDDEF_MODE_STEREO. The audio object
 * (cAudioInterface::bxAudio) is asked to switch through its cSoundSys base's SetMode (reached from the cMusicSys
 * base); only when that returns keSOUNDMANAGER_SETMODE_RESTART does the restart run: it saves the music, SFX and
 * speech volumes (cSSXAudio::GetMusicVolumeSetting, cSSXAudio::GetSFXVolume, cSSXAudio::GetSpeechVolumeSetting), the
 * DJ-speech flag (mDJSpeech), the arcade-SFX flag (mArcadeSFX) and mMusicState, then calls cSSXAudio::FrontEndPurge,
 * SSXAUDIO_DeInit and SSXAUDIO_Init(new mode), puts the volumes and flags back (cSSXAudio::ApplyMusicVolume,
 * cSSXAudio::SetSFXVolume, cSSXAudio::ApplySpeechVolume, cSSXAudio::SetDJSpeech, cSSXAudio::SetArcadeSFX), reloads with
 * cSSXAudio::FrontEndLoad and hands the saved music state back through SetMusicState (cMusicSys virtual slot 4).
 *
 * @param mode  the output setting, kSpeakerStereo .. kSpeakerDTS (bits 12-13 of cBEOptionInterface_mOption)
 */
void cFEMemCard::setSoundMode(unsigned int mode)
{
    int lang;
    switch (mode) {
    case cFEStateOptionsSound::kSpeakerSurround:
        lang = keSOUNDDEF_MODE_DOLBYSURROUND;
        break;
    case cFEStateOptionsSound::kSpeakerMono:
        lang = keSOUNDDEF_MODE_MONO;
        break;
    case cFEStateOptionsSound::kSpeakerDTS:
        lang = 3;
        break;
    case cFEStateOptionsSound::kSpeakerStereo:
    default:
        lang = keSOUNDDEF_MODE_STEREO;
        break;
    }
    cMusicSys& musicSys = *cAudioInterface::bxAudio();
    cSoundSys& soundSys = musicSys;
    if (soundSys.SetMode(lang) == keSOUNDMANAGER_SETMODE_RESTART) {
        float sfxVolume = cAudioInterface::bxAudio()->GetMusicVolumeSetting();
        float speechVolume = cAudioInterface::bxAudio()->GetSFXVolume();
        float musicVolume = cAudioInterface::bxAudio()->GetSpeechVolumeSetting();
        int djSpeech = cAudioInterface::bxAudio()->mDJSpeech;
        int arcadeSfx = cAudioInterface::bxAudio()->mArcadeSFX;
        int savedMusicState = cAudioInterface::bxAudio()->mMusicState;
        cAudioInterface::bxAudio()->FrontEndPurge();
        SSXAUDIO_DeInit();
        SSXAUDIO_Init(lang);
        cAudioInterface::bxAudio()->ApplyMusicVolume((int)sfxVolume);
        cAudioInterface::bxAudio()->SetSFXVolume((int)speechVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume((int)musicVolume);
        cAudioInterface::bxAudio()->SetDJSpeech(djSpeech);
        cAudioInterface::bxAudio()->SetArcadeSFX(arcadeSfx);
        cAudioInterface::bxAudio()->FrontEndLoad();
        cSSXAudio* audio = cAudioInterface::bxAudio();
        audio->SetMusicState(savedMusicState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackSaveSuccess__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Memory-card callback for a finished save: resets the screen's save state and reports the success.
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. Runs cFEMemCard::exitSave() (busy flag +0x1A8 cleared, screen state +0x1C0 back to 1)
 * and clears +0x1F0. Unless the flag at +0x208 is set it shows popup 5 (+0x19C), "kT_MEMOVSaveDone"; with the
 * flag set it calls the screen's vtable slot 40 instead (cFEMemCard::exit, screen state 6).
 *
 * The popup opens through the screen's getPopup (vtable slot 36, cFEMemCard::getPopup) with one button, which the
 * popup's setButtonText (slot 26) labels "kT_CMNContinue".
 */
void cFEMemCard::callbackSaveSuccess()
{
    cFEMemCard_mInstance->exitSave();
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mIsOverwriteOK = 0;
    if (fe->mAutoSaveOn == 0) {
        cFELocale* locale = SSXApp->FELocale;
        unsigned short* str = locale->getStringByHash(GetHashValue32("kT_MEMOVSaveDone"));
        cFEMemCard* fe2 = cFEMemCard_mInstance;
        fe2->mPopupType = cFEMemCard::kPOP_SAVEDONE;
        fe2->getPopup(str, true, false, 0, false, false);
        cFELocale* locale2 = SSXApp->FELocale;
        unsigned short* str2 = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
        cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
        popup->setButtonText(str2, 0);
    } else {
        fe->exit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackReadSuccess__10cFEMemCard);
#ifdef SKIP_ASM
extern "C" void SetLoadPressed__10cFEMemCardb(cFEMemCard*, bool);



/**
 * Memory-card callback for a finished load: clears the screen's busy state and reports the success.
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. Clears the cached file name (cFEMemCard::SetLoadPressed(screen, 0)), sets +0x1B4 and clears
 * the busy flag +0x1A8. Unless the flag at +0x204 is set it shows popup 6 (+0x19C), "kT_MEMOVLoadDone"; with
 * the flag set it calls the screen's vtable slot 40 instead (cFEMemCard::exit, screen state 6).
 *
 * The popup opens through the screen's getPopup (vtable slot 36, cFEMemCard::getPopup) with one button, which the
 * popup's setButtonText (slot 26) labels "kT_CMNContinue".
 */
void cFEMemCard::callbackReadSuccess()
{
    cFEMemCard_mInstance->SetLoadPressed(false);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mIsLoadDoneOK = 1;
    fe->mIsProcessing = 0;
    if (fe->mAutoLoadOn == 0) {
        cFELocale* locale = SSXApp->FELocale;
        unsigned short* str = locale->getStringByHash(GetHashValue32("kT_MEMOVLoadDone"));
        cFEMemCard* fe2 = cFEMemCard_mInstance;
        fe2->mPopupType = cFEMemCard::kPOP_LOADDONE;
        fe2->getPopup(str, true, false, 0, false, false);
        cFELocale* locale2 = SSXApp->FELocale;
        unsigned short* str2 = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
        cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
        popup->setButtonText(str2, 0);
    } else {
        fe->exit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmOverwrite__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" void sprintf1_2(unsigned short* dst, const unsigned short* fmt, ...) __asm__("sprintf1");



/**
 * Asks whether to overwrite the existing save file (popup 1).
 *
 * Callback that cFEMemCard::initFEMemCard plugs into the memory-card manager's callbackConfirmOverwrite slot (0x44); works on
 * cFEMemCard_mInstance. Allocates a 1600-byte "Temp String" buffer, has the card's GetTitleString (slot 14) write the
 * title of the file at mFileCursor, formats it into the localized kT_MEMOVOverWriteFile text, sets popup id 1 (+0x19C)
 * and opens it through getPopup (vtable slot 36, cFEMemCard::getPopup) with passUpdate set; getPopup makes button 1 the
 * default for popup 1. Frees the buffer. In cFEMemCard::onPopupEvent, button 0 sets screen state 3 and the overwrite word (+0x1F0)
 * that cFEMemCard::isOWPressed returns; button 1 cancels.
 */
void cFEMemCard::callbackConfirmOverwrite()
{
    unsigned short name[40];
    unsigned short* buf = (unsigned short*)operator_new(1600, "Temp String", 0x100, 0);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cMemCard* memCard = mp->mpMemCard;
    memCard->GetTitleString(mp->mFileCursor, (unsigned short*)name);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVOverWriteFile")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_OVERWRITE;
    fe->getPopup(buf, false, false, 0, true, false);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", confirmLoad__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" void* strcpy1(void* dst, void* src);



/**
 * Asks the player to confirm the load (popup 2).
 *
 * Vtable slot +0x164 of the memory-card screens; works on cFEMemCard_mInstance. Copies the localized
 * kT_POPUP200CreateEdit text into a 2000-byte "Temp String" buffer, sets popup id 2 (+0x19C), opens a two-button popup
 * through getPopup (slot 36), makes button 1 the default (popup slot 25) and frees the buffer. In cFEMemCard::onPopupEvent, button
 * 0 starts the load (slot 45, cFEMemCard::startLoad); the other buttons set screen state 1.
 */
void cFEMemCard::confirmLoad()
{
    void* buf = operator_new(2000, "Temp String", 0x100, 0);
    cFELocale* locale = SSXApp->FELocale;
    strcpy1(buf, locale->getStringByHash(GetHashValue32("kT_POPUP200CreateEdit")));
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_CONFIRMLOAD;
    fe->getPopup((unsigned short*)buf, false, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setDefaultButton(1);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmLoadFailed__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Reports a failed load with a Continue button (popup 10).
 *
 * Callback for the memory-card manager's callbackConfirmLoadFailed slot (0x24), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMOVLoadFailedPS2NGC text (2000-byte "Temp String" buffer), sets
 * popup id 10 (+0x19C of cFEMemCard_mInstance), opens a one-button popup through getPopup (slot 36), labels the button
 * "kT_CMNContinue" (popup slot 26) and frees the buffer. Continue cancels the operation (cFEMemCard::onPopupEvent).
 */
void cFEMemCard::callbackConfirmLoadFailed()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVLoadFailedPS2NGC")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_LOADFAILED;
    fe->getPopup(buf, true, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmSaveFailed__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Reports a failed save with a Continue button (popup 11).
 *
 * Callback for the memory-card manager's callbackConfirmSaveFailed slot (0x10), installed by cFEMemCard::initFEMemCard. Sets popup
 * id 11 (+0x19C of cFEMemCard_mInstance), writes the selected device's number into the localized kT_MEMOVSaveFailed
 * text (2000-byte "Temp String" buffer), opens a one-button popup through getPopup (slot 36), labels the button
 * "kT_CMNContinue" (popup slot 26) and frees the buffer. Continue clears the overwrite word (+0x1F0) and cancels
 * (cFEMemCard::onPopupEvent).
 */
void cFEMemCard::callbackConfirmSaveFailed()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_SAVEFAILED;
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVSaveFailed")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->getPopup(buf, true, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmNoCards__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

static inline unsigned short* Str_1D6D88(char* key)
{
    cFELocale* o = SSXApp->FELocale;
    return o->getStringByHash(GetHashValue32(key));
}

static inline void SetLine_1D6D88(char* key, int a)
{
    cFEMemCard_mInstance->mStatusPopup->setButtonText(Str_1D6D88(key), a);
}

/**
 * Reports that no memory card was detected (popup 9): Retry/Cancel when no operation is pending, else Continue.
 *
 * Callback for the memory-card manager's callbackConfirmNoCards slot (0x3C), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMOVNotDetectedPS2 text (2000-byte "Temp String" buffer) and sets
 * popup id 9 (+0x19C of cFEMemCard_mInstance). Unless the manager has mSave or mDelete set or its
 * callbackIsLoadPressed() is true, it opens a two-button popup through getPopup (slot 36) with button 1 "kT_MEMOVRetry"
 * (the default) and button 0 "kT_BTNCancel"; otherwise a one-button popup with "kT_CMNContinue". Frees the buffer. In
 * cFEMemCard::onPopupEvent, button 0 cancels and button 1 sets the retry flag (+0x1EC).
 */
void cFEMemCard::callbackConfirmNoCards()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVNotDetectedPS2")), name);
    cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_NOCARD;
    if (!(mp->mSave || mp->mDelete || (mp->callbackIsLoadPressed)())) {
        cFEMemCard* fe = cFEMemCard_mInstance;
        fe->getPopup(buf, false, false, 0, false, false);
        SetLine_1D6D88("kT_MEMOVRetry", 1);
        cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
        popup->setDefaultButton(1);
        SetLine_1D6D88("kT_BTNCancel", 0);
    } else {
        cFEMemCard* fe = cFEMemCard_mInstance;
        fe->getPopup(buf, true, false, 0, false, false);
        SetLine_1D6D88("kT_CMNContinue", 0);
    }
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileCorrupt__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label


/**
 * Reports a corrupt save file with a Continue button (popup 12).
 *
 * Callback for the memory-card manager's callbackFileCorrupt slot (0x40), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMOVGameCorruptPS2 text (2000-byte "Temp String" buffer), sets popup
 * id 12 (+0x19C of cFEMemCard_mInstance), opens a one-button popup through getPopup (slot 36) with passUpdate set,
 * labels the button "kT_CMNContinue" (popup slot 26) and frees the buffer. Continue cancels the operation and sets
 * screen state 1 (cFEMemCard::onPopupEvent).
 *
 * Quirk: the card's GetTitleString (slot 14) writes the title of the file at mFileCursor into a second buffer that is
 * never used.
 */
void cFEMemCard::callbackFileCorrupt()
{
    unsigned short name[0x100];
    unsigned short name2[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    mp->mpMemCard->GetTitleString(mp->mFileCursor, name2);
    (cFEMemCard_mInstance)->mPopupType = cFEMemCard::kPOP_CORRUPT;
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVGameCorruptPS2")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->getPopup(buf, true, false, 0, true, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackSaveFileCorrupt__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports a corrupt save file before saving (popup 13), with button 1 as the default.
 *
 * Callback for the memory-card manager's callbackSaveFileCorrupt slot (0x8C), installed by cFEMemCard::initFEMemCard; cFEMemCard::onPopupEvent
 * also calls it for button 2 of popup 12. Sets popup id 13 (+0x19C of cFEMemCard_mInstance), writes the selected
 * device's number into the localized kT_MEMCorruptSavePS2 text (2000-byte "Temp String" buffer), opens a two-button
 * popup through getPopup (slot 36) with passUpdate set, makes button 1 the default (popup slot 25) and frees the
 * buffer. In cFEMemCard::onPopupEvent, button 0 sets screen state 3 and the overwrite word (+0x1F0); the other buttons cancel.
 */
void cFEMemCard::callbackSaveFileCorrupt()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cSSXApp* app = SSXApp;
    cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_CORRUPTDELETE;
    cFELocale* locale = app->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMCorruptSavePS2")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->getPopup(buf, false, false, 0, true, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setDefaultButton(1);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileNotFound__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Handles a missing file: cancels the screen and moves the memory-card manager to LoadFailed (36), action 0.
 *
 * Callback for the manager's callbackFileNotFound slot (0x38), installed by cFEMemCard::initFEMemCard. Calls the screen's cancel
 * (vtable slot 41, cFEMemCard::cancel) on cFEMemCard_mInstance, clears the cancel word (+0x1E4) that cancel just set, then
 * SetState(kMCOverlay_LoadFailed) (manager vtable slot 1) and cMCOverlayManager::SetAction(manager, 0).
 */
void cFEMemCard::callbackFileNotFound()
{
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->cancel();
    cSSXApp* app = SSXApp;
    cFEMemCard_mInstance->mIsCancelPressed = 0;
    cMCOverlayManager* mgr = (cMCOverlayManager*)app->getMCManager();
    mgr->SetState(kMCOverlay_LoadFailed);
    mgr->SetAction(kMCOVAction_LoadSave);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormat__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Asks whether to format the memory card (popup 14), with button 1 as the default.
 *
 * Callback for the memory-card manager's callbackConfirmFormat slot (0x48), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMFormatCardPS2 text (2000-byte "Temp String" buffer), sets popup id
 * 14 (+0x19C of cFEMemCard_mInstance), opens a two-button popup through getPopup (slot 36) with passUpdate set, makes
 * button 1 the default (popup slot 25) and frees the buffer. In cFEMemCard::onPopupEvent, button 0 sets +0x1A8 and the format word
 * (+0x1E8) that cFEMemCard::isFormatPressed returns; button 1 clears it and cancels.
 */
void cFEMemCard::callbackConfirmFormat()
{
    unsigned short name[0x100];
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMFormatCardPS2")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_FORMAT;
    fe->getPopup(buf, false, false, 0, true, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setDefaultButton(1);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormatDone__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Memory-card callback for a finished format: shows "kT_MEMOVFormatComplete" as popup 0x10 (+0x19C).
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. The text is copied into a 0x7D0-byte "Temp String" buffer, freed again at the
 * end. The popup opens through the screen's getPopup (vtable slot 36, cFEMemCard::getPopup) with one button, which
 * the popup's setButtonText (slot 26) labels "kT_CMNContinue". The result of its cSSXApp::getMCManager() call
 * is unused.
 */
void cFEMemCard::callbackConfirmFormatDone()
{
    void* buf = operator_new(2000, "Temp String", 0x100, 0);
    SSXApp->getMCManager();
    cFELocale* locale = SSXApp->FELocale;
    strcpy1(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVFormatComplete")));
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_FORMATDONE;
    fe->getPopup((unsigned short*)buf, true, false, 0, false, false);
    cFELocale* locale2 = SSXApp->FELocale;
    unsigned short* str = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(str, 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormatFail__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports a failed format with a Continue button (popup 17).
 *
 * Callback for the memory-card manager's callbackConfirmFormatFail slot (0x4C), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMFEFormatFailed text (2000-byte "Temp String" buffer), sets popup id
 * 17 (+0x19C of cFEMemCard_mInstance), opens a one-button popup through getPopup (slot 36), labels the button
 * "kT_CMNContinue" (popup slot 26) and frees the buffer. Continue clears the format word (+0x1E8) and cancels
 * (cFEMemCard::onPopupEvent).
 */
void cFEMemCard::callbackConfirmFormatFail()
{
    unsigned short name[0x100];
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMFEFormatFailed")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_FORMATFAIL;
    fe->getPopup(buf, true, false, 0, false, false);
    cFELocale* locale2 = SSXApp->FELocale;
    unsigned short* str2 = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(str2, 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmDelete__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label


/**
 * Memory-card callback asking to confirm a delete: a Yes/No popup naming the file under the cursor.
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. Only when the card (cMCOverlayManager::mpMemCard) holds a save file (its vtable
 * slot 13 counts them): sets popup kPOP_DELETE (+0x19C), formats "kT_MEMConfirmDeletePS2" with the name of file
 * mFileCursor (card slot 14) into a "Temp String" buffer, opens a two-button popup that passes updates
 * through and makes button 1 (No) the default. With no files it clears +0x1A8 and +0x1E0 when the screen
 * state (+0x1C0) is kDELETING.
 */
void cFEMemCard::callbackConfirmDelete()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cMemCard* sf = mp->mpMemCard;
    if (sf->GetNumFiles() > 0) {
        unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
        cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_DELETE;
        cMemCard* sf2 = mp->mpMemCard;
        sf2->GetTitleString(mp->mFileCursor, (unsigned short*)name);
        cFELocale* locale = SSXApp->FELocale;
        sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMConfirmDeletePS2")), name);
        cFEMemCard* fe = cFEMemCard_mInstance;
        fe->getPopup(buf, false, false, 0, true, false);
        cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
        popup->setDefaultButton(1);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    } else {
        cFEMemCard* fe = cFEMemCard_mInstance;
        if (fe->mState == cFEMemCard::kDELETING) {
            fe->mIsProcessing = 0;
            fe->mIsDeletePressed = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmInvalidCard__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports an unusable memory card with Retry and Cancel buttons (popup 18).
 *
 * Callback for the memory-card manager's callbackConfirmInvalidCard slot (0x58), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMOVNotDetectedPS2 text (the same text as cFEMemCard::callbackConfirmNoCards; 2000-byte
 * "Temp String" buffer), sets popup id 18 (+0x19C of cFEMemCard_mInstance), opens a two-button popup through getPopup
 * (slot 36), labels button 0 "kT_MEMOVRetry" and button 1 "kT_BTNCancel" (popup slot 26) and frees the buffer. In
 * cFEMemCard::onPopupEvent, button 0 sets the retry flag (+0x1EC) and the other buttons cancel.
 */
void cFEMemCard::callbackConfirmInvalidCard()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVNotDetectedPS2")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_INVALID;
    fe->getPopup(buf, false, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_MEMOVRetry")), 0);
    cFEPopupConfirm* popup3 = cFEMemCard_mInstance->mStatusPopup;
    popup3->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_BTNCancel")), 1);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmSaveTooBig__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label


/**
 * Reports that the save does not fit on the memory card (popup 19), with a Continue button.
 *
 * Callback for the memory-card manager's callbackConfirmSaveTooBig slot (0x60), installed by cFEMemCard::initFEMemCard. Sets popup
 * id 19 (+0x19C of cFEMemCard_mInstance), writes the selected device's number and the card's SpaceRequired1 (slot 23:
 * the space the current file size needs) into the localized kT_MEMFETooBigPS2 text (2000-byte "Temp String" buffer),
 * opens a one-button popup through getPopup (slot 36) with layer offset 3 and passUpdate set, labels the button
 * "kT_CMNContinue" (popup slot 26) and frees the buffer. In cFEMemCard::onPopupEvent, button 0 clears the overwrite word (+0x1F0)
 * and cancels.
 */
void cFEMemCard::callbackConfirmSaveTooBig()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_FREESPACE;
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_MEMFETooBigPS2"));
    int n = mp->mpMemCard->SpaceRequired1();
    sprintf1_2(buf, fmt, name, n);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->getPopup(buf, true, false, 3, true, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmNoFreeBlocks__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports that the memory card has too little free space (popup 19), with a Continue button.
 *
 * Callback for the memory-card manager's callbackConfirmNoFreeBlocks slot (0x5C), installed by cFEMemCard::initFEMemCard. Same
 * popup as cFEMemCard::callbackConfirmSaveTooBig (id 19, kT_MEMFETooBigPS2 with the device number and the card's SpaceRequired1, slot 23; layer
 * offset 3, passUpdate set, "kT_CMNContinue"), but formatted into an 800-char stack buffer instead of a heap one.
 */
void cFEMemCard::callbackConfirmNoFreeBlocks()
{
    unsigned short buf[800];
    unsigned short name[16];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEMemCard_mInstance->mPopupType = cFEMemCard::kPOP_FREESPACE;
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_MEMFETooBigPS2"));
    int n = mp->mpMemCard->SpaceRequired1();
    sprintf1_2(buf, fmt, name, n);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->getPopup(buf, true, false, 3, true, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileExists__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Memory-card callback for a name clash: shows popup 0x17, "kT_FENameAlreadyExists", with a Continue button.
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. The popup opens through the screen's getPopup (vtable slot 36, cFEMemCard::getPopup)
 * with one button, which the popup's setButtonText (slot 26) labels "kT_CMNContinue". Then sets the screen
 * state (+0x1C0) to 1.
 */
void cFEMemCard::callbackFileExists()
{
    cSSXApp* app = SSXApp;
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_FILEEXISTS;
    cFELocale* locale = app->FELocale;
    fe->getPopup(locale->getStringByHash(GetHashValue32("kT_FENameAlreadyExists")), true, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    cFELocale* locale2 = SSXApp->FELocale;
    popup->setButtonText(locale2->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    cFEMemCard_mInstance->mState = cFEMemCard::kCHECKING;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackCardChanged__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Reports that a different memory card was inserted (popup 24), with a Continue button.
 *
 * Callback for the memory-card manager's callbackCardChanged slot (0xA8), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMDifferentMemcardPS2 text (1600-byte "Temp String" buffer), sets
 * popup id 24 (+0x19C of cFEMemCard_mInstance), opens a one-button popup through getPopup (slot 36), labels the button
 * "kT_CMNContinue" (popup slot 26), sets the screen state (+0x1C0) to 1 and frees the buffer. Continue cancels
 * (cFEMemCard::onPopupEvent).
 */
void cFEMemCard::callbackCardChanged()
{
    unsigned short name[0x100];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    unsigned short* buf = (unsigned short*)operator_new(1600, "Temp String", 0x100, 0);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMDifferentMemcardPS2")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_CARDCHANGED;
    fe->getPopup(buf, true, false, 0, false, false);
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNContinue")), 0);
    cFEMemCard_mInstance->mState = cFEMemCard::kCHECKING;
    if (buf != 0) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDeleteDone__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Memory-card callback for a finished delete: reports the success and resets the screen state.
 *
 * Works on the current memory-card screen cFEMemCard_mInstance and is plugged into the cMCOverlayManager slot of the
 * same name by cFEMemCard::initFEMemCard. Unless the flag at +0x204 is set it copies "kT_MEMDeleteSuccess" into a "Temp
 * String" buffer and shows it as popup kPOP_DELETEDONE (+0x19C). Then a screen state (+0x1C0) of kDELETING is set
 * back to kCHECKING.
 *
 * The popup opens through the screen's getPopup (vtable slot 36, cFEMemCard::getPopup) with one button, which the
 * popup's setButtonText (slot 26) labels "kT_CMNContinue".
 *
 * @return 1, always
 */
int cFEMemCard::callbackDeleteDone()
{
    if (cFEMemCard_mInstance->mAutoLoadOn == 0) {
        void* buf = operator_new(2000, "Temp String", 0x100, 0);
        cFELocale* locale = SSXApp->FELocale;
        strcpy1(buf, locale->getStringByHash(GetHashValue32("kT_MEMDeleteSuccess")));
        cFEMemCard* fe = cFEMemCard_mInstance;
        fe->mPopupType = cFEMemCard::kPOP_DELETEDONE;
        fe->getPopup((unsigned short*)buf, true, false, 0, false, false);
        cFELocale* locale2 = SSXApp->FELocale;
        unsigned short* str2 = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
        cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
        popup->setButtonText(str2, 0);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
    cFEMemCard* fe = cFEMemCard_mInstance;
    if (fe->mState == cFEMemCard::kDELETING) {
        fe->mState = cFEMemCard::kCHECKING;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDeleteFailed__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports a failed delete with a Continue button (popup 8).
 *
 * Callback for the memory-card manager's callbackDeleteFailed slot (0x34), installed by cFEMemCard::initFEMemCard. Writes the
 * selected device's number into the localized kT_MEMOVDeleteFailedError text (2000-byte "Temp String" buffer), sets
 * popup id 8 (+0x19C of cFEMemCard_mInstance), opens a one-button popup through getPopup (slot 36), labels the button
 * "kT_CMNContinue" (popup slot 26) and frees the buffer. Continue cancels (cFEMemCard::onPopupEvent).
 *
 * @return always 0
 */
int cFEMemCard::callbackDeleteFailed()
{
    unsigned short name[0x100];
    unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(name, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    sprintf1_2(buf, locale->getStringByHash(GetHashValue32("kT_MEMOVDeleteFailedError")), name);
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mPopupType = cFEMemCard::kPOP_DELETEFAIL;
    fe->getPopup(buf, true, false, 0, false, false);
    cFELocale* locale2 = SSXApp->FELocale;
    unsigned short* str2 = locale2->getStringByHash(GetHashValue32("kT_CMNContinue"));
    cFEPopupConfirm* popup = cFEMemCard_mInstance->mStatusPopup;
    popup->setButtonText(str2, 0);
    if (buf != 0) {
        cMemMan_free(buf);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackCardsChecked__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Moves the card check to the next device, or picks the device to use once every device is checked.
 *
 * Callback for the memory-card manager's callbackCardsChecked slot (0x90), installed by cFEMemCard::initFEMemCard.
 * While mSelectedDevice + 1 is below mMaxDevices it selects that device (cMCOverlayManager::selectDevice) and goes to
 * InitCardsCheck (49, SetState through vtable slot 1). Otherwise it selects device 0; when the card's IsAvailable (slot
 * 52) says device 0 has no card, an auto-save screen (+0x208 of cFEMemCard_mInstance set) gets screen state 6 and the
 * manager CheckCardsWait (2), and any other screen moves the highlight to the next device with a card
 * (cMCOverlayManager::OnHighlightNextDevice). Then cMCOverlayManager::setSelectedDevice and InitFileCheckDevice (54).
 */
void cFEMemCard::callbackCardsChecked()
{
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    int next = mp->mSelectedDevice + 1;
    if (next < mp->mMaxDevices) {
        mp->selectDevice(next);
        mp->SetState(kMCOverlay_InitCardsCheck);
        return;
    }
    mp->selectDevice(0);
    if (mp->mpMemCard->IsAvailable(0) == 0) {
        cFEMemCard* fe = cFEMemCard_mInstance;
        if (fe->mAutoSaveOn != 0) {
            fe->mState = cFEMemCard::kDONE;
            mp->SetState(kMCOverlay_CheckCardsWait);
            return;
        }
        mp->OnHighlightNextDevice();
    }
    mp->setSelectedDevice();
    mp->SetState(kMCOverlay_InitFileCheckDevice);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDisplayNoCards__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Shows the "no memory cards" message in the screen's "text box message" object and switches to display state
 * kDISPLAY_OFF.
 *
 * Callback for the memory-card manager's callbackDisplayNoCards slot (0x9C), installed by cFEMemCard::initFEMemCard; many
 * memory-card screens also call it directly. Sets the screen state (+0x1C0 of cFEMemCard_mInstance) to kCHECKING;
 * when the display state (+0x214) is not kDISPLAY_OFF yet it records kDISPLAY_OFF there and calls triggerDisplayState
 * (vtable slot 35, cFEMemCard::triggerDisplayState) with it. When the screen has a "text box message" object, the
 * localized kT_MEMNoCardsPS2 text is copied into a 2000-byte "Temp String" buffer, word-wrapped into the object
 * (cUIText::setUnicodeStringWrap) and the object is shown (slot 9 with 1).
 */
void cFEMemCard::callbackDisplayNoCards()
{
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mState = cFEMemCard::kCHECKING;
    if (fe->mScreenStatus != cFEMemCard::kDISPLAY_OFF) {
        fe->mScreenStatus = cFEMemCard::kDISPLAY_OFF;
        fe->triggerDisplayState(cFEMemCard::kDISPLAY_OFF);
    }
    cUIText* obj = (cUIText*)cFEMemCard_mInstance->mpScreen->getObjectByHashName(GetHashValue32("text box message"));
    if (obj) {
        unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
        cFELocale* locale = SSXApp->FELocale;
        strcpy1(buf, locale->getStringByHash(GetHashValue32("kT_MEMNoCardsPS2")));
        obj->setUnicodeStringWrap(buf);
        obj->setVisible(1);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDisplayNoFiles__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Switches the memory-card screen to display state kDISPLAY_FILES when no files were found, while the screen is still
 * starting.
 *
 * Callback for the memory-card manager's callbackDisplayNoFiles slot (0x98), installed by cFEMemCard::initFEMemCard. Only when the
 * screen state (+0x1C0 of cFEMemCard_mInstance) is kSTART and the display state (+0x214) is not already
 * kDISPLAY_FILES: records kDISPLAY_FILES and calls triggerDisplayState (vtable slot 35) with it.
 */
void cFEMemCard::callbackDisplayNoFiles()
{
    cFEMemCard* fe = cFEMemCard_mInstance;
    if (fe->mScreenStatus != cFEMemCard::kDISPLAY_FILES && fe->mState == 0) {
        fe->mScreenStatus = cFEMemCard::kDISPLAY_FILES;
        fe->triggerDisplayState(cFEMemCard::kDISPLAY_FILES);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileChecked__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label


static inline void SetMode_001D83A8(char* vfe, int mode)
{
    cFEMemCard* fe = (cFEMemCard*)vfe;
    if (fe->mScreenStatus != mode) {
        fe->mScreenStatus = mode;
        fe->triggerDisplayState(mode);
    }
}

/**
 * Handles a finished file check: back to the checking state, then display state 3 with a card, or 1 and the "no cards"
 * text without.
 *
 * Callback for the memory-card manager's callbackFileChecked slot (0x94), installed by cFEMemCard::initFEMemCard. Sets the screen
 * state (+0x1C0 of cFEMemCard_mInstance) to 1 and moves the manager to CheckCardsWait (2, SetState through vtable slot
 * 1). When the card's slot 53 (IsAvailable for its own device) is true it switches to display state 3 (+0x214 and
 * triggerDisplayState, vtable slot 35, when it changes); otherwise to display state 1 and, when the screen has a "text
 * box message" object, shows kT_MEMNoCardsPS2 in it as cFEMemCard::callbackDisplayNoCards does.
 */
void cFEMemCard::callbackFileChecked()
{
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEMemCard_mInstance->mState = cFEMemCard::kCHECKING;
    mp->SetState(kMCOverlay_CheckCardsWait);
    cMemCard* sf = mp->mpMemCard;
    int busy = sf->IsAvailable1();
    if (busy) {
        SetMode_001D83A8((char*)cFEMemCard_mInstance, 3);
    } else {
        SetMode_001D83A8((char*)cFEMemCard_mInstance, 1);
        cUIText* obj = (cUIText*)cFEMemCard_mInstance->mpScreen->getObjectByHashName(
                GetHashValue32("text box message"));
        if (obj) {
            unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
            cFELocale* locale = SSXApp->FELocale;
            strcpy1(buf, locale->getStringByHash(GetHashValue32("kT_MEMNoCardsPS2")));
            obj->setUnicodeStringWrap(buf);
            obj->setVisible(1);
            if (buf != 0) {
                cMemMan_free(buf);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", getPopup__10cFEMemCardPUsbT2iT2T2);
#ifdef SKIP_ASM
/**
 * Opens the memory-card screen's confirmation popup, or re-initialises the one already open.
 *
 * Vtable slot +0x124 of the memory-card screens. Clears the status-popup flag (+0x210) unless the popup id (+0x19C of
 * cFEMemCard_mInstance) is kPOP_STATUS. An existing popup (+0x218) gets initPopup (popup vtable slot 28) with the six
 * arguments; otherwise a cFEPopupConfirm is allocated (cMemMan_alloc(3068, "cFEPopupConfirm", 0x100, 0)), constructed
 * with the instance's engine (+0x10) and the instance as parent, stored in +0x218 and pushed onto the engine's state
 * stack (+0x18, cUIStateStack::pushPopup). For popup id kPOP_OVERWRITE it makes button 1 the default (popup slot 25).
 *
 * Reads the popup id through cFEMemCard_mInstance but writes +0x210 and +0x218 through @p self_; callers pass the
 * instance.
 *
 * @param displayText  the 16-bit message text
 * @param yesOnly  nonzero for a single (yes) button
 * @param noButtons  nonzero for no buttons
 * @param layerOffset  layer offset of the popup
 * @param passUpdate  passUpdate: nonzero lets updates pass to the screen below
 * @param snowFlake  nonzero for the snowflake variant
 */
void cFEMemCard::getPopup(unsigned short*displayText, bool yesOnly, bool noButtons, int layerOffset, bool passUpdate,
                          bool snowFlake)
{
    if (cFEMemCard_mInstance->mPopupType != cFEMemCard::kPOP_STATUS) {
        mIsStatusPopupOn = 0;
    }
    cFEPopupConfirm* existingPopup = mStatusPopup;
    if (existingPopup != 0) {
        existingPopup->initPopup(displayText, yesOnly, noButtons, layerOffset, passUpdate, snowFlake);
    } else {
        void* mem = cMemMan_alloc(3068, "cFEPopupConfirm", 0x100, 0);
        cUIEngine* engine = cFEMemCard_mInstance->mpEngine;
        cFEPopupConfirm* n = new (mem) cFEPopupConfirm(engine, cFEMemCard_mInstance, displayText, yesOnly, noButtons,
            layerOffset, passUpdate, snowFlake);
        mStatusPopup = n;
        mpEngine->mStateStack.pushPopup(n);
    }
    if (cFEMemCard_mInstance->mPopupType == cFEMemCard::kPOP_OVERWRITE) {
        mStatusPopup->setDefaultButton(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exitDelete__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Leaves the delete flow: screen state kDELETING goes back to kCHECKING, and +0x1A8 and the delete word (+0x1E0)
 * are cleared.
 *
 * Vtable slot +0x174 of the memory-card screens; works on cFEMemCard_mInstance. +0x1E0 is the word
 * cFEMemCard::isDeletePressed returns.
 */
void cFEMemCard::exitDelete()
{
    if (cFEMemCard_mInstance->mState == cFEMemCard::kDELETING) {
        cFEMemCard_mInstance->mState = cFEMemCard::kCHECKING;
    }
    cFEMemCard* fe = cFEMemCard_mInstance;
    fe->mIsProcessing = 0;
    fe->mIsDeletePressed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exit__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Sets the memory-card screen's state (+0x1C0) to 6.
 */
void cFEMemCard::exit()
{
    mState = cFEMemCard::kDONE;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", startLoad__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Starts the load: records the load request, sets +0x1A8 and screen state 5 (loading), and shows the status popup.
 *
 * Calls cFEMemCard::SetLoadPressed(@p self, 1), then vtable slot 47 (cFEMemCard::displayStatusPopup).
 */
void cFEMemCard::startLoad()
{
    SetLoadPressed(true);
    mIsProcessing = 1;
    mState = cFEMemCard::kLOADING;
    displayStatusPopup();
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onPopupEvent__10cFEMemCardP8cUIStateUi);
#ifdef SKIP_ASM
static inline void notifyK1D8700(char* vself, char* mp)
{
    cFEMemCard* self = (cFEMemCard*)vself;
    if (self->mAutoLoadOn == 1) {
        ((cMCOverlayManager*)mp)->mCurrDeviceStateAck = self->mAutoLoadOn;
        self->exit();
    }
}

/**
 * Handles a button on the memory-card screen's popup, by popup id (+0x19C).
 *
 * Buttons kONSCREENPOPUPOPTION0 .. kONSCREENPOPUPOPTION2 are choices 0, 1 and 2. "Cancel" is cancel() (vtable slot
 * 41); "finish" means that on an auto-load screen (+0x204 is 1) the manager's mCurrDeviceStateAck is
 * set to 1 and vtable slot 40 (cFEMemCard::exit, state kDONE) runs. Per popup:
 * - kPOP_CONFIRMLOAD: choice 0 starts the load (slot 45), else screen state (+0x1C0) kCHECKING.
 * - kPOP_FREESPACE: choice 0 clears the overwrite word (+0x1F0), cancels, finishes; else sets the retry word (+0x1EC).
 * - kPOP_OVERWRITE and kPOP_CORRUPTDELETE: choice 0 sets state kSAVING and +0x1F0 (overwrite), else cancel and finish.
 * - kPOP_NOCARD: choice 0 cancels and finishes, else retry. kPOP_INVALID: choice 0 retries, else cancel and finish.
 * - kPOP_LOADFAILED: choice 0 cancels and finishes. kPOP_SAVEFAILED: clears +0x1F0, cancels, finishes.
 * - kPOP_MESSAGE, kPOP_SAVEDONE, kPOP_LOADDONE: slot 40.
 * - kPOP_DELETE: clears +0x1B0; choice 0 sets +0x1A8 and the delete word (+0x1E0), else cancel and finish.
 * - kPOP_CORRUPT: choice 0 cancels, sets state kCHECKING, finishes; choice 1 retries; choice 2 opens popup
 *   kPOP_CORRUPTDELETE (cFEMemCard::callbackSaveFileCorrupt) and returns at once.
 * - kPOP_DELETEDONE: clears +0x1A8 and +0x1E0, cancels when the load word (+0x1F4) is set, sets +0x1A8 again when the
 *   save word (+0x1DC) is set, finishes.
 * - kPOP_FORMATDONE: clears the format word (+0x1E8) and the load request (cFEMemCard::SetLoadPressed 0), sets +0x1A8
 *   only when the save word (+0x1DC) is set, finishes.
 * - kPOP_FORMATFAIL: clears +0x1E8 and cancels. kPOP_FORMAT and kPOP_FORMATNGC: clear +0x1B0; choice 0 sets +0x1A8
 *   and +0x1E8, choice 1 clears +0x1E8, cancels, finishes.
 * - kPOP_DELETEFAIL, kPOP_FILEEXISTS, kPOP_CARDCHANGED: cancel.
 *
 * Unless the popup id is kPOP_STATUS, cUIStateStack::pop then flags the top state of the engine's state stack (+0x18)
 * to close; +0x210 is cleared. kONPOPUPDESTROY (popup closed) clears the words +0x1A4 and +0x1A0 when +0x1A0 is set;
 * otherwise it clears +0x210 (popup id kPOP_STATUS only) and the instance's popup pointer (+0x218).
 *
 * @param popup  the popup state that sent the event (unused)
 * @param button  the popup event: kONSCREENPOPUPOPTION0 .. kONSCREENPOPUPOPTION2 for buttons 0-2, kONPOPUPDESTROY
 *                when the popup closes
 */
void cFEMemCard::onPopupEvent(cUIState* popup, unsigned int button)
{
    cFEMemCard* self = (cFEMemCard*)this;
    if (button >= cUIState::kONSCREENPOPUPOPTION0 && button <= cUIState::kONSCREENPOPUPOPTION2) {
        int choice = 0;
        if (button == cUIState::kONSCREENPOPUPOPTION1) {
            choice = 1;
        } else if (button == cUIState::kONSCREENPOPUPOPTION2) {
            choice = 2;
        }
        char* mp = (char*)SSXApp->getMCManager();
        switch (self->mPopupType) {
        case cFEMemCard::kPOP_CONFIRMLOAD:
            if (choice == 0) {
                self->startLoad();
            } else {
                self->mState = cFEMemCard::kCHECKING;
            }
            break;
        case cFEMemCard::kPOP_FREESPACE:
            if (choice == 0) {
                self->mIsOverwriteOK = 0;
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            } else {
                self->mIsRetryPressed = 1;
            }
            break;
        case cFEMemCard::kPOP_OVERWRITE:
            if (choice != 0) {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            } else {
                self->mState = cFEMemCard::kSAVING;
                self->mIsOverwriteOK = 1;
            }
            break;
        case cFEMemCard::kPOP_NOCARD:
            if (choice == 0) {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            } else {
                self->mIsRetryPressed = 1;
            }
            break;
        case cFEMemCard::kPOP_INVALID:
            if (choice == 0) {
                self->mIsRetryPressed = 1;
            } else {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            }
            break;
        case cFEMemCard::kPOP_LOADFAILED:
            if (choice == 0) {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            }
            break;
        case cFEMemCard::kPOP_SAVEFAILED:
            self->mIsOverwriteOK = 0;
            self->cancel();
            notifyK1D8700(((char*)self), mp);
            break;
        case cFEMemCard::kPOP_MESSAGE:
        case cFEMemCard::kPOP_SAVEDONE:
        case cFEMemCard::kPOP_LOADDONE:
            self->exit();
            break;
        case cFEMemCard::kPOP_DELETE:
            self->mIsLoadWait = 0;
            if (choice == 0) {
                self->mIsProcessing = 1;
                self->mIsDeletePressed = 1;
            } else {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            }
            break;
        case cFEMemCard::kPOP_CORRUPT:
            if (choice == 0) {
                self->cancel();
                self->mState = cFEMemCard::kCHECKING;
                notifyK1D8700(((char*)self), mp);
            } else if (choice == 1) {
                self->mIsRetryPressed = 1;
            } else {
                cFEMemCard::callbackSaveFileCorrupt();
                return;
            }
            break;
        case cFEMemCard::kPOP_CORRUPTDELETE:
            if (choice == 0) {
                self->mState = cFEMemCard::kSAVING;
                self->mIsOverwriteOK = 1;
            } else {
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            }
            break;
        case cFEMemCard::kPOP_DELETEDONE:
            self->mIsProcessing = 0;
            self->mIsDeletePressed = 0;
            if (self->mIsLoadPressed != 0) {
                self->cancel();
            }
            if (self->mIsSavePressed != 0) {
                self->mIsProcessing = 1;
            }
            notifyK1D8700(((char*)self), mp);
            break;
        case cFEMemCard::kPOP_FORMATDONE:
            self->mIsFormatPressed = 0;
            self->SetLoadPressed(false);
            if (self->mIsSavePressed != 0) {
                self->mIsProcessing = 1;
            } else {
                self->mIsProcessing = 0;
            }
            notifyK1D8700(((char*)self), mp);
            break;
        case cFEMemCard::kPOP_FORMATFAIL:
            self->mIsFormatPressed = 0;
            self->cancel();
            break;
        case cFEMemCard::kPOP_FORMAT:
        case cFEMemCard::kPOP_FORMATNGC:
            self->mIsLoadWait = 0;
            if (choice == 0) {
                self->mIsProcessing = 1;
                self->mIsFormatPressed = 1;
            } else if (choice == 1) {
                self->mIsFormatPressed = 0;
                self->cancel();
                notifyK1D8700(((char*)self), mp);
            }
            break;
        case cFEMemCard::kPOP_DELETEFAIL:
        case cFEMemCard::kPOP_FILEEXISTS:
            self->cancel();
            break;
        case cFEMemCard::kPOP_CARDCHANGED:
            self->cancel();
            break;
        }
        if (self->mPopupType != cFEMemCard::kPOP_STATUS) {
            cFEMemCard_mInstance->mpEngine->mStateStack.pop(1);
        }
        self->mIsStatusPopupOn = 0;
    } else if (button == cUIState::kONPOPUPDESTROY) {
        cFEMemCard* fe = cFEMemCard_mInstance;
        if (fe->mProcessingKeyboard != 0) {
            fe->mpKeyboard = 0;
            fe->mProcessingKeyboard = 0;
        } else {
            if (self->mPopupType == button) {
                self->mIsStatusPopupOn = 0;
            }
            cFEMemCard_mInstance->mStatusPopup = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", cancel__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Cancels the memory-card screen's operation: clears its request words, sets the cancel word and screen state 2.
 *
 * Clears +0x1A8, the overwrite (+0x1F0), retry (+0x1EC), +0x1B0, delete (+0x1E0), format (+0x1E8) and save (+0x1DC)
 * words and the load request (cFEMemCard::SetLoadPressed 0); sets the cancel word (+0x1E4) that
 * cFEMemCard::isCancelPressed returns and the screen state (+0x1C0) to 2.
 */
void cFEMemCard::cancel()
{
    mIsProcessing = 0;
    mIsOverwriteOK = 0;
    mIsRetryPressed = 0;
    mIsLoadWait = 0;
    mIsCancelPressed = 1;
    SetLoadPressed(false);
    mState = cFEMemCard::kSKIP;
    mIsDeletePressed = 0;
    mIsFormatPressed = 0;
    mIsSavePressed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exitSave__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Leaves the memory card save flow after a successful save.
 *
 * Clears the flags at +0x1A8 and +0x1DC and sets +0x1C0 to 1.
 */
void cFEMemCard::exitSave()
{
    mIsProcessing = 0;
    mState = kCHECKING;
    mIsSavePressed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onInputBegin__10cFEMemCardP8cUIInput);
#ifdef SKIP_ASM
struct cUIScreen;


/**
 * Handles left/right on the memory-card screen: requests the previous or next card device, pulsing its arrow.
 *
 * Ignores all input while the busy flag (+0x1A8) is 1. Left (input vtable slot 19, probably isLeft) sets
 * +0x1FC, which callbackIsPrevDevicePressed (cFEMemCard::isPrevMCPressed) reads and clears; right (slot 20) sets +0x1F8 for
 * callbackIsNextDevicePressed (cFEMemCard::isNextMCPressed). Either one plays the "left arr" or "right arr" frame label
 * when the screen (+0x40) exists.
 *
 * @param input  the UI input (On Tour cUIInput* pInput)
 * @return 1 when left or right was pressed, otherwise 0
 */
bool cFEMemCard::onInputBegin(cUIInput* input)
{
    int handled = 0;
    if (mIsProcessing == true)
        return false;
    if (input->isLeft()) {
        handled = 1;
        mDoPrevMemCard = handled;
        if (mpScreen) {
            unsigned short frame = mpScreen->getFrameByLabel(GetHashValue32("left arr"));
            if (frame != cUIScreen::kNoFrame)
                mpScreen->playFrame(frame, 1);
        }
    } else {
        if (input->isRight()) {
            handled = 1;
            mDoNextMemCard = handled;
            if (mpScreen) {
                unsigned short frame = mpScreen->getFrameByLabel(GetHashValue32("right arr"));
                if (frame != cUIScreen::kNoFrame)
                    mpScreen->playFrame(frame, 1);
            }
        }
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", displayStatusPopup__10cFEMemCard);
#ifdef SKIP_ASM
extern "C" void cMCOverlayManager_GetMessage_2(void*, unsigned short*, int) __asm__("GetMessage__17cMCOverlayManagerPUsi");

/**
 * Opens the memory-card status popup (popup 22) with the manager's current message and no buttons.
 *
 * Sets popup id 22 (+0x19C), fills an 800-char buffer with cMCOverlayManager::GetMessage and opens it through getPopup
 * (vtable slot 36) with yes-only, no-buttons and snowflake set, then sets the status-popup flag (+0x210); cFEMemCard::onUpdate
 * refreshes the text every frame while that flag is set.
 */
void cFEMemCard::displayStatusPopup()
{
    unsigned short buf[800];
    void* obj = SSXApp->getMCManager();
    mPopupType = cFEMemCard::kPOP_STATUS;
    cMCOverlayManager_GetMessage_2(obj, buf, 800);
    getPopup(buf, true, true, 0, false, true);
    mIsStatusPopupOn = 1;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onUpdate__10cFEMemCard);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
extern "C" bool isManagerDone__17cMCOverlayManager(void*);

// The card work is still running: a load waiting on the manager, or the card itself busy.
#define MEMCARD_BUSY(self, mp) (((self)->mIsLoadWait == 1 && isManagerDone__17cMCOverlayManager(mp) == 0) \
        || ((self)->mIsLoadWait == 0 && (mp)->mpMemCard->IsBusy() != 0))

/**
 * Runs the memory-card screen's per-frame update: UI input, the memory-card manager, the screen-state handler and the
 * status display.
 *
 * Without a popup (mStatusPopup) and with no keyboard (mpKeyboard) it runs the base update: cOVState::onUpdate in game
 * (SSXApp->Game set), cUIState::onUpdate otherwise. The first time (mIsManagerStarted clear) it starts the manager
 * (cMCOverlayManager::ManagerStart), sets mIsManagerStarted, display state kDISPLAY_OFF (mScreenStatus and
 * triggerDisplayState) and the manager's kMCOverlay_InitCardsCheck. cMCOverlayManager::update runs unless mState is
 * kDONE and the card work is over;
 * busy means mIsLoadWait is 1 and cMCOverlayManager::isManagerDone is false, or mIsLoadWait is 0 and the card's IsBusy
 * is true. mState picks the handler: kSTART updateStart, kCHECKING updateChecking, kSKIP updateSkip, kSAVING
 * updateSaving, kDELETING updateDeleting, kLOADING updateLoading, kDONE updateDone (only when not busy). With no status
 * popup (mIsStatusPopupOn) and neither auto-load nor auto-save set, a manager mState in a format, save, load or delete
 * progress state (kMCOverlay_FormatProgress, kMCOverlay_InitFormatProgress, kMCOverlay_CreateFile ..
 * kMCOverlay_SaveClosing, kMCOverlay_DeleteProgress, kMCOverlay_DeleteDoneWait, kMCOverlay_InitDeleteProgress,
 * kMCOverlay_LoadStart .. kMCOverlay_LoadDoneWait) opens the status popup (displayStatusPopup); while it is open its
 * text is refreshed (cMCOverlayManager::GetMessage, then the popup's setMessage). Then displayStatus. Without a popup
 * and when the card's IsFileInfoValid (the last operation's outcome) is set, the selected slot (the "onmenu" menu's
 * mScrollItemCurrent, else mSlot) decides hideDeleteButton and hideMainButton: no file in the slot (the card's
 * HasFileName) or no card (IsAvailable1).
 *
 */
void cFEMemCard::onUpdate()
{
    if (mStatusPopup == 0 && mpKeyboard == 0) {
        if ((int)SSXApp->Game != 0) {
            cOVState::onUpdate();
        } else {
            cUIState::onUpdate();
        }
    }
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    if (mIsManagerStarted == 0) {
        mp->ManagerStart();
        mIsManagerStarted = 1;
        mScreenStatus = cFEMemCard::kDISPLAY_OFF;
        triggerDisplayState(cFEMemCard::kDISPLAY_OFF);
        mp->SetState(kMCOverlay_InitCardsCheck);
    }
    if (mState != cFEMemCard::kDONE || MEMCARD_BUSY(this, mp)) {
        mp->update();
    }
    switch (mState) {
    case cFEMemCard::kSTART:
        updateStart();
        break;
    case cFEMemCard::kCHECKING:
        updateChecking();
        break;
    case cFEMemCard::kSKIP:
        updateSkip();
        break;
    case cFEMemCard::kSAVING:
        updateSaving();
        break;
    case cFEMemCard::kDELETING:
        updateDeleting();
        break;
    case cFEMemCard::kLOADING:
        updateLoading();
        break;
    case cFEMemCard::kDONE:
        {
            cMCOverlayManager* mp2 = (cMCOverlayManager*)SSXApp->getMCManager();
            if (!MEMCARD_BUSY(this, mp2))
                updateDone();
        }
        break;
    }
    if (cFEMemCard_mInstance->mIsStatusPopupOn == 0 && cFEMemCard_mInstance->mAutoSaveOn == 0 && cFEMemCard_mInstance->mAutoLoadOn == 0) {
        int managerState = mp->mState;
        if (managerState == kMCOverlay_InitFormatProgress || managerState == kMCOverlay_FormatProgress
            || managerState == kMCOverlay_CreateFile || managerState == kMCOverlay_SaveFile
            || managerState == kMCOverlay_SaveProgress || managerState == kMCOverlay_SaveClosing
            || managerState == kMCOverlay_LoadStart || managerState == kMCOverlay_LoadClosing
            || managerState == kMCOverlay_LoadProgress || managerState == kMCOverlay_LoadDoneWait
            || managerState == kMCOverlay_InitDeleteProgress || managerState == kMCOverlay_DeleteProgress
            || managerState == kMCOverlay_DeleteDoneWait) {
            displayStatusPopup();
        }
    }
    if (cFEMemCard_mInstance->mIsStatusPopupOn != 0) {
        unsigned short* buf = (unsigned short*)operator_new(2000, "Temp String", 0x100, 0);
        cMCOverlayManager_GetMessage_2(mp, buf, 800);
        mStatusPopup->setMessage(buf);
        if (buf != 0) {
            cMemMan_free(buf);
        }
    }
    displayStatus();
    if (mStatusPopup == 0 && mp->mpMemCard->IsFileInfoValid() != 0) {
        cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        int sel = mSlot;
        if (menu != 0) {
            sel = menu->mScrollItemCurrent;
        }
        hideDeleteButton(mp->mpMemCard->HasFileName(sel) == 0 || mp->mpMemCard->IsAvailable1() == 0);
        bool slotEmpty = !mp->mpMemCard->HasFileName(sel);
        bool cardMissing = !mp->mpMemCard->IsAvailable1();
        hideMainButton(slotEmpty, cardMissing);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", setMenuHighlight__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Highlights a valid entry of the memory card screen's menu.
 *
 * Finds the "onmenu" menu on the screen (+0x40). When it has no current item or the current one is disabled
 * (flag bit 5), picks the first highlightable item; selects that index with cUIMenu::setSelectedByIndex (index 0
 * when none is highlightable) and stores it at +0x1C4.
 */
void cFEMemCard::setMenuHighlight()
{
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
    if (((void*)menu) != 0) {
        cUIThing* item = menu->mpSelected;
        int idx = menu->mScrollItemCurrent;
        if (((void*)item) == 0 || item->mAttr.isStatic()) {
            idx = menu->findFirstHighlightable(0);
        }
        if (idx != cUIMenu::kNoItem) {
            menu->setSelectedByIndex(idx);
            mSlot = idx;
        } else {
            menu->setSelectedByIndex(0);
            mSlot = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", SetLoadPressed__10cFEMemCardb);
#ifdef SKIP_ASM
/**
 * Records whether a load was requested, and remembers the last loaded file's name when it was.
 *
 * Stores @p on at +0x1F4. When set, calls virtual slot 14 of the memory card manager's object (+0x434) with its
 * +0xF8 and this screen's name buffer (+0x9C); otherwise clears the buffer's first character.
 *
 * @param on  nonzero when load was pressed
 */
void cFEMemCard::SetLoadPressed(bool on)
{
    mIsLoadPressed = on;
    if (on) {
        cMCOverlayManager* mcManager = (cMCOverlayManager*)((char*)SSXApp->getMCManager());
        cMemCard* obj = mcManager->mpMemCard;
        obj->GetTitleString(mcManager->mFileCursor, (unsigned short*)&mLastLoadFileName);
    } else {
        mLastLoadFileName[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateStart__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Switches the memory-card screen to display state kDISPLAY_OFF unless it is already there.
 *
 * When the display state (+0x214) is not kDISPLAY_OFF, sets it and calls vtable entry 35
 * (cFEMemCard::triggerDisplayState) with it. Fills vtable entry 31 (+0xFC) of the memory-card states (cFEStateMemCard,
 * cFEStateProfileLoad, cFEStateOptionsDeviceSelect), between the empty update entries and the skip handler.
 */
void cFEMemCard::updateStart()
{
    if (mScreenStatus != cFEMemCard::kDISPLAY_OFF) {
        mScreenStatus = cFEMemCard::kDISPLAY_OFF;
        triggerDisplayState(cFEMemCard::kDISPLAY_OFF);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateChecking__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Does nothing (the memory-card screen's empty update handler in vtable entry 27, +0xDC).
 */
void cFEMemCard::updateChecking()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateSkip__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Sets the memory-card screen state (+0x1C0) to 1.
 */
void cFEMemCard::updateSkip()
{
    mState = cFEMemCard::kCHECKING;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateSaving__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Does nothing (the memory-card screen's empty update handler in vtable entry 28, +0xE4).
 */
void cFEMemCard::updateSaving()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateDeleting__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Does nothing (the memory-card screen's empty update handler in vtable entry 30, +0xF4).
 */
void cFEMemCard::updateDeleting()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateLoading__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Does nothing (the memory-card screen's empty update handler in vtable entry 29, +0xEC).
 */
void cFEMemCard::updateLoading()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onLoseTransition__10cFEMemCard);
#ifdef SKIP_ASM
/**
 * Reports whether the memory-card screen may finish its leaving transition: the screen state (+0x1C0) is kDONE.
 *
 * Installed in the cUIState onLoseTransition entry (vtable entry 10) of the memory-card states.
 *
 * @return true when the screen state is kDONE
 */
bool cFEMemCard::onLoseTransition()
{
    return mState == cFEMemCard::kDONE;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", triggerArrowPulse__10cFEMemCardPCcT1);
#ifdef SKIP_ASM
// GetHashValue32 takes a char* but only reads the string (the calls below cast the const away).
extern "C" void playAnimation__8cUIThingP12cUIAnimationUcUsb(void* obj, void* anim, int a, int b, int c);

/**
 * Plays an animation on a named widget of the memory-card screen.
 *
 * Looks up the widget @p objName on the state's screen (mpScreen, +0x40) and the animation @p animName in the UI
 * engine's animation bank (mpEngine + 0x50, cUIAnimationBank::getAnimationByHashName), both by GetHashValue32(), and
 * plays it with cUIThing::playAnimation(widget, anim, 3, 0, 1). Does nothing when either is missing.
 *
 * @param objName   name of the widget to animate
 * @param animName  name of the animation to play
 */
void cFEMemCard::triggerArrowPulse(const char* objName, const char* animName)
{
    void* obj = mpScreen->getObjectByHashName(GetHashValue32(objName));
    if (obj != 0) {
        cUIAnimationBank* bank = &mpEngine->mAnimBank;
        void* anim = bank->getAnimationByHashName(GetHashValue32(animName));
        if (anim != 0) {
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, 3, 0, 1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", triggerDisplayState__10cFEMemCardi);
#ifdef SKIP_ASM
struct cUIScreen;
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label



/**
 * Switches the memory-card screen's display state: moves the menu focus and jumps to that state's frame.
 *
 * Stores @p state at +0x214. kDISPLAY_OFF and kDISPLAY_FILES take the focus from "onmenu" to "offmenu", jump to the
 * "off" or "file display" frame label and show "kT_MEMFECheckingCardPS2" for the selected slot (mSelectedDevice + 1)
 * in "text box message". kDISPLAY_ON focuses "onmenu" and jumps to "on"; any other value is only stored.
 *
 * @param state  the display state, kDISPLAY_OFF .. kDISPLAY_ON (On Tour gotoScreenState)
 */
void cFEMemCard::triggerDisplayState(int state)
{
    unsigned short buf[0x100];
    int frame = 0xFFFF;
    mScreenStatus = state;
    switch (state) {
    case cFEMemCard::kDISPLAY_OFF: {
        cUIThing* widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (widget) {
            widget->setFocus(0);
        }
        widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (widget) {
            widget->setFocus(1);
        }
        frame = mpScreen->getFrameByLabel(GetHashValue32("off"));
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("text box message"));
        if (text) {
            unsigned short* str = (unsigned short*)operator_new(1600, "Temp String", 0x100, 0);
            cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
            mp->getDeviceNumberString(buf, mp->mSelectedDevice);
            cFELocale* locale = SSXApp->FELocale;
            sprintf1_2(str, locale->getStringByHash(GetHashValue32("kT_MEMFECheckingCardPS2")), buf);
            text->setUnicodeStringWrap(str);
            text->setVisible(1);
            if (str)
                cMemMan_free(str);
        }
        break;
    }
    case cFEMemCard::kDISPLAY_FILES: {
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        cUIThing* widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (widget) {
            widget->setFocus(0);
        }
        widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (widget) {
            widget->setFocus(1);
        }
        frame = mpScreen->getFrameByLabel(GetHashValue32("file display"));
        cUIText* text = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("text box message"));
        if (text) {
            unsigned short* str = (unsigned short*)operator_new(1600, "Temp String", 0x100, 0);
            mp->getDeviceNumberString(buf, mp->mSelectedDevice);
            cFELocale* locale = SSXApp->FELocale;
            sprintf1_2(str, locale->getStringByHash(GetHashValue32("kT_MEMFECheckingCardPS2")), buf);
            text->setUnicodeStringWrap(str);
            text->setVisible(1);
            if (str)
                cMemMan_free(str);
        }
        break;
    }
    case cFEMemCard::kDISPLAY_ON: {
        cUIThing* widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (widget) {
            widget->setFocus(1);
        }
        widget = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (widget) {
            widget->setFocus(0);
        }
        frame = mpScreen->getFrameByLabel(GetHashValue32("on"));
        break;
    }
    }
    if (frame != cUIScreen::kNoFrame)
        mpScreen->jumpToFrame(frame);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", checkNextAvailableDevice__10cFEMemCardP17cMCOverlayManagerib);
#ifdef SKIP_ASM
/**
 * Tells whether there is another memory card device in the given direction of the device list.
 *
 * @param list  the memory card overlay manager holding the device list (On Tour cMCOverlayManager*); the device
 *              count is at +0x424
 * @param idx   the current device index
 * @param back  nonzero to step backwards
 * @return 1 when idx + 1 (or idx - 1) is a valid device index, otherwise -1
 */
int cFEMemCard::checkNextAvailableDevice(cMCOverlayManager* list, int idx, bool back)
{
    int step = 1;
    if (back) {
        step = -1;
    }
    idx += step;
    if (idx >= 0 && idx <= list->mMaxDevices - 1) {
        return 1;
    }
    return -1;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onGainFocus__10cFEMemCardP8cUIState);
#ifdef SKIP_ASM
extern "C" void* onGainFocus__8cUIStateP8cUIState(void* self);

/**
 * Gains focus for the memory-card screen and hides its "text box message" widget.
 *
 * Runs the base cUIState::onGainFocus(), then looks up "text box message" (str_text_box_message) on mpScreen (+0x40)
 * and calls its setVisible (cUIThing vtable slot 9) with 0.
 */
void cFEMemCard::onGainFocus(cUIState*)
{
    onGainFocus__8cUIStateP8cUIState(this);
    cUIThing* obj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("text box message"));
    if (((void*)obj) != 0) {
        obj->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onLoseFocus__10cFEMemCardP8cUIState);
#ifdef SKIP_ASM
/**
 * Does nothing (the memory-card screen's onLoseFocus handler, vtable entry 11).
 */
void cFEMemCard::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", displayFileOK__10cFEMemCard);
#ifdef SKIP_ASM
static inline bool IsModeK1D9880(cMCOverlayManager* mp, int m) { return mp->mState == m; }

/**
 * Reports whether the memory-card screen may show the file display now.
 *
 * True only when the screen state (+0x1C0) is neither kSTART nor kDONE, the memory-card overlay manager
 * (cSSXApp::getMCManager(SSXApp)) has mCheckAllowed set and mGetDir clear, its card (mpMemCard) answers 0 from virtual
 * slot 11, the manager's mState is neither kMCOverlay_ReadingCard nor kMCOverlay_Done, and the card answers non-zero
 * from virtual slot 75.
 *
 * @return 1 when all the checks pass, else 0
 */
bool cFEMemCard::displayFileOK()
{
    int allowed = 0;
    int one = 1;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    int st = mState;
    if (st != cFEMemCard::kSTART && st != cFEMemCard::kDONE && mp->mCheckAllowed != 0 && mp->mGetDir == 0
        && mp->mpMemCard->IsBusy() == 0) {
        if (!IsModeK1D9880(mp, kMCOverlay_ReadingCard) && !IsModeK1D9880(mp, kMCOverlay_Done)) {
            if (mp->mpMemCard->IsFileInfoValid() != 0) {
                allowed = one;
            }
        }
    }
    return allowed;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", createReadBuffer__10cFEMemCardi);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Allocates the memory-card screen's read buffer, freeing the one it owns first.
 *
 * When +0x228 says a buffer is owned, frees the block at +0x1D4 and clears both. The new block (tag "read
 * buffer") goes to +0x1D0 and +0x1D4, and +0x228 is set to keBufferState_Valid.
 *
 * @param size  size of the buffer in bytes (On Tour iSize)
 */
void cFEMemCard::createReadBuffer(int size)
{
    if (mBufferState == keBufferState_Valid) {
        void* buf = mpStartReadBuffer;
        if (buf != 0) {
            cMemMan_free(buf);
        }
        mpStartReadBuffer = 0;
        mBufferState = keBufferState_Invalid;
    }
    void* readBuffer = operator_new(size, "read buffer", 0x100, 0);
    mpReadBuffer = (char*)readBuffer;
    mpStartReadBuffer = (char*)readBuffer;
    mBufferState = keBufferState_Valid;
}
#endif
