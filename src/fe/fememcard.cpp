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
#include "mem/memstd.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "fe/festatenetconfig.h"
#include "fe/festateonlinemainmenu.h"
#include "util/locale.h"
#include "util/string16.h"
#include "fe/fepopupconfirm.h"
#include "fe/festatenethelppopup.h"
#include "ui/uiinput.h"
#include "util/bxmemcard.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/fememcard", __10cFEMemCardP9cUIEnginei12tOVStateEnum);
#ifdef SKIP_ASM
cFEMemCard::cFEMemCard(cUIEngine* engine, int iType, tOVStateEnum eOVState) : cOVState(engine, eOVState)
{
    initFEMemCard(iType);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", __10cFEMemCardP9cUIEnginei);
#ifdef SKIP_ASM
cFEMemCard::cFEMemCard(cUIEngine* engine, int iType) : cOVState(engine, kOVSTATE_NULL)
{
    initFEMemCard(iType);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", _$_10cFEMemCard);
#ifdef SKIP_ASM
cFEMemCard::~cFEMemCard()
{
    mInstance = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onWidgetMenu__10cFEMemCardP7cUIMenuUiUi);
#ifdef SKIP_ASM
int cFEMemCard::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    int reply = cUIMenu::kREPLY_DEFAULT;
    if (key <= cUIMenu::kONMISC) {
        if (key < cUIMenu::kONOPTION) {
            reply = cUIMenu::kREPLY_DEFAULT;    // (a plain test for the two keys compiles differently)
        } else {
            return cUIMenu::kREPLY_PLAYEVENT;
        }
    }
    return reply;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", initFEMemCard__10cFEMemCardi);
#ifdef SKIP_ASM
// Makes this the live screen, hands its callbacks to the memory card manager and tells it what files to look for:
// iType is a kTYPE_...
void cFEMemCard::initFEMemCard(int iType)
{
    cSSXApp* app = SSXApp;
    mInstance = this;
    mState = kSTART;
    mScreenStatus = 0;
    cMCOverlayManager* manager = app->getMCManager();
    manager->callbackWriteStart = writeStart;
    manager->callbackReadStart = readStart;
    manager->callbackWriteEnd = writeDone;
    manager->callbackReadEnd = readDone;
    manager->callbackIsCancelPressed = isCancelPressed;
    manager->callbackIsDeletePressed = isDeletePressed;
    manager->callbackIsSavePressed = isSavePressed;
    manager->callbackIsOverwritePressed = isOWPressed;
    manager->callbackIsDeviceSelected = isDeviceSelected;
    manager->callbackIsLoadPressed = isLoadPressed;
    manager->callbackIsNextDevicePressed = isNextMCPressed;
    manager->callbackIsPrevDevicePressed = isPrevMCPressed;
    manager->callbackIsRetryPressed = callbackIsRetryPressed;
    manager->callbackWriteUpdate = callbackWriteUpdate;
    manager->callbackConfirmOverwrite = callbackConfirmOverwrite;
    manager->callbackFileCorrupt = callbackFileCorrupt;
    manager->callbackReadUpdate = callbackReadUpdate;
    manager->callbackIsFormatPressed = isFormatPressed;
    manager->callbackConfirmFormat = callbackConfirmFormat;
    manager->callbackConfirmFormatDone = callbackConfirmFormatDone;
    manager->callbackConfirmFormatFail = callbackConfirmFormatFail;
    manager->callbackConfirmDelete = callbackConfirmDelete;
    manager->callbackFileNotFound = callbackFileNotFound;
    manager->callbackReadSuccess = callbackReadSuccess;
    manager->callbackConfirmLoadFailed = callbackConfirmLoadFailed;
    manager->callbackConfirmNoCards = callbackConfirmNoCards;
    manager->callbackConfirmInvalidCard = callbackConfirmInvalidCard;
    manager->callbackConfirmSaveFailed = callbackConfirmSaveFailed;
    manager->callbackSaveSuccess = callbackSaveSuccess;
    manager->callbackConfirmSaveTooBig = callbackConfirmSaveTooBig;
    manager->callbackDeleteDone = callbackDeleteDone;
    manager->callbackDeleteFailed = callbackDeleteFailed;
    manager->callbackSaveFileCorrupt = callbackSaveFileCorrupt;
    manager->callbackCardsChecked = callbackCardsChecked;
    manager->callbackFileChecked = callbackFileChecked;
    manager->callbackDisplayNoFiles = callbackDisplayNoFiles;
    manager->callbackDisplayNoCards = callbackDisplayNoCards;
    manager->callbackConfirmNoFreeBlocks = callbackConfirmNoFreeBlocks;
    manager->callbackFileExists = callbackFileExists;
    manager->callbackCardChanged = callbackCardChanged;
    mPopupType = kPOP_OTHER;
    mType = iType;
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
    mBufferState = keBufferState_Invalid;
    mpStartReadBuffer = 0;
    mpReadBuffer = 0;
    mIsReplayAlloc = 0;
    mLastLoadFileName[0] = 0;
    manager->ManagerGainState();
    cBE::getBE()->getInterface(kInt_Save);
    if (mType == kTYPE_GAMEOPTIONS) {
        int size = cBESaveInterface::getSaveGameSize();
        manager->writeSetSize(size);
        manager->readSetSize(size);
        manager->readSetFileType(kMCFileType_Settings);
    } else if (mType == kTYPE_REPLAY) {
        manager->writeSetSize(0x80000);
        manager->readSetSize(0x80000);
        manager->readSetFileType(kMCFileType_Replay);
    } else {
        int size = cBESaveInterface::getSaveProfileSize();
        manager->writeSetSize(size);
        manager->readSetSize(size);
        manager->readSetFileType(kMCFileType_Profile);
    }
    // The names of all files of this type.
    unsigned short typeName[256];
    unsigned short productCode[256];
    unsigned short format[256];
    manager->getFileName(manager->mFileType, typeName, 256);
    strcpy3(format, "%s-%s*");
    cMCOverlayManager::getProductCode(productCode, 256);
    sprintf1(mFileName, format, productCode, typeName);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onDestroyScreen__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::onDestroyScreen()
{
    cBESaveInterface* save = (cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save);
    // A replay that loaded keeps its buffer: the game plays it from there.
    if (mType == kTYPE_REPLAY && mBufferState == keBufferState_ReplayExternal && mIsLoadDoneOK == 0) {
        save->releaseReplayBuffer();
        mpStartReadBuffer = 0;
        mpReadBuffer = 0;
        mBufferState = keBufferState_Invalid;
    }
    save->releaseBuffer();
    cMCOverlayManager* manager = SSXApp->getMCManager();
    if (manager->mpMemCard != 0) {
        manager->cleanUp();
        manager->ManagerLoseState();
        manager->purge();
    }
    if (mBufferState == keBufferState_Valid) {
        mBufferState = keBufferState_Invalid;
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
// Starts writing the file. A replay is written in two parts: the back end's state here, the ride block by block in
// callbackWriteUpdate.
void cFEMemCard::writeStart()
{
    unsigned short typeName[72];
    unsigned short fileName[72];
    unsigned short productCode[256];
    unsigned short replayFormat[256];
    unsigned short profileFormat[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    int type = mInstance->mType;
    if (type == kTYPE_GAMEOPTIONS) {
        manager->SettingsWriteStart();
    } else if (type == kTYPE_REPLAY) {
        cReplay* replay = SSXApp->Game->Replay;
        mInstance->mIsReplayAlloc = type;
        replay->initSave();
        int size = cBE::getBE()->getDataSize();
        mInstance->createReadBuffer(size);
        cBE::getBE()->writeToData(mInstance->mpStartReadBuffer);
        manager->getFileName(kMCFileType_Replay, typeName, 65);
        strcpy3(replayFormat, "%s-%s%04d");
        cMCOverlayManager::getProductCode(productCode, 256);
        sprintf1(fileName, replayFormat, productCode, typeName, manager->mFileCursor + 1);
        manager->WriteFile(fileName, mInstance->mpStartReadBuffer, size);
    } else {
        cMCOverlayManager* mcManager = SSXApp->getMCManager();
        cBESaveInterface* save = (cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save);
        void* profile = save->generateSaveProfile(mInstance->mPlayerIdx);
        int size = cBESaveInterface::getSaveProfileSize();
        mcManager->getFileName(kMCFileType_Profile, typeName, 65);
        strcpy3(profileFormat, "%s-%s%04d");
        cMCOverlayManager::getProductCode(productCode, 256);
        sprintf1(fileName, profileFormat, productCode, typeName, mcManager->mFileCursor + 1);
        mcManager->WriteFile(fileName, profile, size);
    }
    if (mInstance->mIsStatusPopupOn == 0 && mInstance->mAutoSaveOn == 0) {
        mInstance->mPopupType = kPOP_STATUS;
        unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[800];
        manager->GetMessage(message, 800);
        mInstance->getPopup(message, true, true, 0, false, true);
        mInstance->mIsStatusPopupOn = 1;
        if (message != 0) {
            cMemMan_free(message);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackReadUpdate__10cFEMemCardi);
#ifdef SKIP_ASM
// A replay arrives in blocks (size: what is left). The first holds the back end's state and its CRC; when that is bad
// the load is given up.
bool cFEMemCard::callbackReadUpdate(int size)
{
    enum { kCRCSize = 4, kBlockSize = 0x4000 };
    int type = mInstance->mType;
    if (type != kTYPE_REPLAY) {
        return true;
    }
    if (mInstance->mLoadBEData != 0) {
        mInstance->mLoadBEData = 0;
        char* data = mInstance->mpReadBuffer;
        int crc = MEM_crc16(mInstance->mpReadBuffer, cBE::getBE()->getDataSize() - kCRCSize, 0xFBEA);
        mInstance->mpReadBuffer += cBE::getBE()->getDataSize() - kCRCSize;
        int storedCRC = 0;
        memcpy(&storedCRC, mInstance->mpReadBuffer, kCRCSize);
        mInstance->mpReadBuffer += kCRCSize;
        if (crc != storedCRC) {
            ((cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save))->releaseReplayBuffer();
            mInstance->mpStartReadBuffer = 0;
            mInstance->mpReadBuffer = 0;
            mInstance->mBufferState = keBufferState_Invalid;
            return false;
        }
        gWeHaveToClearTheBackEnd = type;
        cBE::getBE()->readFromData((int)data);
    }
    if (size > 0) {
        if (size > kBlockSize) {
            size = kBlockSize;
        }
        SSXApp->getMCManager()->ReadData(mInstance->mpReadBuffer, size);
        mInstance->mpReadBuffer += size;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackWriteUpdate__10cFEMemCardi);
#ifdef SKIP_ASM
// Hands the manager the replay's next block, of at most size bytes. False: there is no more.
bool cFEMemCard::callbackWriteUpdate(int size)
{
    char* block;
    if (mInstance->mType == kTYPE_REPLAY) {
        cMCOverlayManager* manager = SSXApp->getMCManager();
        if (SSXApp->Game->Replay->getSaveData(&block, size)) {
            manager->WriteData(block, size);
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
void cFEMemCard::readStart()
{
    cBESaveInterface* save = (cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save);
    cMCOverlayManager* manager = SSXApp->getMCManager();
    mInstance->mIsLoadWait = 1;
    mInstance->mIsLoadDoneOK = 0;
    manager->mFileCursor = mInstance->mSlot;
    int type = mInstance->mType;
    switch (type) {
    case kTYPE_GAMEOPTIONS: {
        int size = cBESaveInterface::getSaveGameSize();
        mInstance->createReadBuffer(size);
        manager->readFile(mInstance->mSlot, mInstance->mpReadBuffer, size);
        break;
    }
    case kTYPE_REPLAY:
        mInstance->mBufferState = keBufferState_ReplayExternal;
        mInstance->mpStartReadBuffer = mInstance->mpReadBuffer = save->getReplayBuffer();
        manager->readFile(mInstance->mSlot, mInstance->mpReadBuffer, cBE::getBE()->getDataSize());
        mInstance->mLoadBEData = type;
        break;
    case kTYPE_PROFILE: {
        int size = cBESaveInterface::getSaveProfileSize();
        mInstance->createReadBuffer(size);
        manager->readFile(mInstance->mSlot, mInstance->mpReadBuffer, size);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", writeDone__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::writeDone()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", readDone__10cFEMemCard);
#ifdef SKIP_ASM
// Loads the file into the back end. False: the back end refused it.
bool cFEMemCard::readDone()
{
    cBESaveInterface* save = (cBESaveInterface*)cBE::getBE()->getInterface(kInt_Save);
    switch (mInstance->mType) {
    case kTYPE_GAMEOPTIONS:
        if (!save->loadSaveGame(mInstance->mpReadBuffer))
            return false;
        if (cAudioInterface::bxAudio() != 0) {
            cBEOptionInterface* options = (cBEOptionInterface*)cBE::getBE()->getInterface(kInt_Option);
            setSoundMode(options->getOptions().iSoundMode);
            cAudioInterface::bxAudio()->ApplyMusicVolume(options->getOptions().iRadioBigVolume);
            cAudioInterface::bxAudio()->SetSFXVolume(options->getOptions().iSFXVolume);
            cAudioInterface::bxAudio()->ApplySpeechVolume(options->getOptions().iCharVolume);
            cAudioInterface::bxAudio()->SetDJSpeech(options->getOptions().iUseDJSpeech != 0);
            cAudioInterface::bxAudio()->SetArcadeSFX(options->getOptions().iUseArcadeSFX != 0);
        }
        break;
    case kTYPE_PROFILE:
        if (!save->loadSaveProfile(mInstance->mpReadBuffer, mInstance->mPlayerIdx))
            return false;
        break;
    case kTYPE_REPLAY:
        break;
    }
    if (mInstance->mBufferState == keBufferState_Valid) {
        if (mInstance->mpStartReadBuffer != 0)
            cMemMan_free(mInstance->mpStartReadBuffer);
        mInstance->mpReadBuffer = 0;
        mInstance->mpStartReadBuffer = 0;
        mInstance->mBufferState = keBufferState_Invalid;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", setSoundMode__10cFEMemCardUi);
#ifdef SKIP_ASM
// cFEStateOptionsSound::setSoundMode's twin.
void cFEMemCard::setSoundMode(unsigned int mode)
{
    int audioMode;
    switch (mode) {
    case cFEStateOptionsSound::kSpeakerSurround:
        audioMode = keSOUNDDEF_MODE_DOLBYSURROUND;
        break;
    case cFEStateOptionsSound::kSpeakerMono:
        audioMode = keSOUNDDEF_MODE_MONO;
        break;
    case cFEStateOptionsSound::kSpeakerDTS:
        audioMode = 3;
        break;
    case cFEStateOptionsSound::kSpeakerStereo:
    default:
        audioMode = keSOUNDDEF_MODE_STEREO;
        break;
    }
    cSoundSys& soundSys = *cAudioInterface::bxAudio();
    if (soundSys.SetMode(audioMode) == keSOUNDMANAGER_SETMODE_RESTART) {
        float musicVolume = cAudioInterface::bxAudio()->GetMusicVolumeSetting();
        float sfxVolume = cAudioInterface::bxAudio()->GetSFXVolume();
        float speechVolume = cAudioInterface::bxAudio()->GetSpeechVolumeSetting();
        int djSpeech = cAudioInterface::bxAudio()->mDJSpeech;
        int arcadeSFX = cAudioInterface::bxAudio()->mArcadeSFX;
        int musicState = cAudioInterface::bxAudio()->mMusicState;
        cAudioInterface::bxAudio()->FrontEndPurge();
        SSXAUDIO_DeInit();
        SSXAUDIO_Init(audioMode);
        cAudioInterface::bxAudio()->ApplyMusicVolume((int)musicVolume);
        cAudioInterface::bxAudio()->SetSFXVolume((int)sfxVolume);
        cAudioInterface::bxAudio()->ApplySpeechVolume((int)speechVolume);
        cAudioInterface::bxAudio()->SetDJSpeech(djSpeech);
        cAudioInterface::bxAudio()->SetArcadeSFX(arcadeSFX);
        cAudioInterface::bxAudio()->FrontEndLoad();
        cAudioInterface::bxAudio()->SetMusicState(musicState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackSaveSuccess__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackSaveSuccess()
{
    mInstance->exitSave();
    mInstance->mIsOverwriteOK = 0;
    if (mInstance->mAutoSaveOn == 0) {
        unsigned short* message = getString("kT_MEMOVSaveDone");
        mInstance->mPopupType = kPOP_SAVEDONE;
        mInstance->getPopup(message, true, false, 0, false, false);
        unsigned short* button = getString("kT_CMNContinue");
        mInstance->mStatusPopup->setButtonText(button, 0);
    } else {
        mInstance->exit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackReadSuccess__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackReadSuccess()
{
    mInstance->SetLoadPressed(false);
    mInstance->mIsLoadDoneOK = 1;
    mInstance->mIsProcessing = 0;
    if (mInstance->mAutoLoadOn == 0) {
        unsigned short* message = getString("kT_MEMOVLoadDone");
        mInstance->mPopupType = kPOP_LOADDONE;
        mInstance->getPopup(message, true, false, 0, false, false);
        unsigned short* button = getString("kT_CMNContinue");
        mInstance->mStatusPopup->setButtonText(button, 0);
    } else {
        mInstance->exit();
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmOverwrite__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmOverwrite()
{
    unsigned short title[40];
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[800];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->mpMemCard->GetTitleString(manager->mFileCursor, title);
    sprintf1(message, getString("kT_MEMOVOverWriteFile"), title);
    mInstance->mPopupType = kPOP_OVERWRITE;
    mInstance->getPopup(message, false, false, 0, true, false);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", confirmLoad__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::confirmLoad()
{
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    strcpy1(message, getString("kT_POPUP200CreateEdit"));
    mInstance->mPopupType = kPOP_CONFIRMLOAD;
    mInstance->getPopup(message, false, false, 0, false, false);
    mInstance->mStatusPopup->setDefaultButton(1);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmLoadFailed__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmLoadFailed()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMOVLoadFailedPS2NGC"), device);
    mInstance->mPopupType = kPOP_LOADFAILED;
    mInstance->getPopup(message, true, false, 0, false, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmSaveFailed__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmSaveFailed()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    mInstance->mPopupType = kPOP_SAVEFAILED;
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMOVSaveFailed"), device);
    mInstance->getPopup(message, true, false, 0, false, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmNoCards__10cFEMemCard);
#ifdef SKIP_ASM
// Offers to retry only while nothing has been asked of the card yet.
void cFEMemCard::callbackConfirmNoCards()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMOVNotDetectedPS2"), device);
    mInstance->mPopupType = kPOP_NOCARD;
    if (!manager->mSave && !manager->mDelete && !manager->callbackIsLoadPressed()) {
        mInstance->getPopup(message, false, false, 0, false, false);
        mInstance->mStatusPopup->setButtonText(getString("kT_MEMOVRetry"), 1);
        mInstance->mStatusPopup->setDefaultButton(1);
        mInstance->mStatusPopup->setButtonText(getString("kT_BTNCancel"), 0);
    } else {
        mInstance->getPopup(message, true, false, 0, false, false);
        mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    }
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileCorrupt__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackFileCorrupt()
{
    unsigned short device[256];
    unsigned short title[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    manager->mpMemCard->GetTitleString(manager->mFileCursor, title);    // retail never shows it
    mInstance->mPopupType = kPOP_CORRUPT;
    sprintf1(message, getString("kT_MEMOVGameCorruptPS2"), device);
    mInstance->getPopup(message, true, false, 0, true, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackSaveFileCorrupt__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackSaveFileCorrupt()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    mInstance->mPopupType = kPOP_CORRUPTDELETE;
    sprintf1(message, getString("kT_MEMCorruptSavePS2"), device);
    mInstance->getPopup(message, false, false, 0, true, false);
    mInstance->mStatusPopup->setDefaultButton(1);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileNotFound__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackFileNotFound()
{
    mInstance->cancel();
    mInstance->mIsCancelPressed = 0;
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->SetState(kMCOverlay_LoadFailed);
    manager->SetAction(kMCOVAction_LoadSave);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormat__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmFormat()
{
    unsigned short device[256];
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMFormatCardPS2"), device);
    mInstance->mPopupType = kPOP_FORMAT;
    mInstance->getPopup(message, false, false, 0, true, false);
    mInstance->mStatusPopup->setDefaultButton(1);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormatDone__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmFormatDone()
{
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    SSXApp->getMCManager();
    strcpy1(message, getString("kT_MEMOVFormatComplete"));
    mInstance->mPopupType = kPOP_FORMATDONE;
    mInstance->getPopup(message, true, false, 0, false, false);
    unsigned short* button = getString("kT_CMNContinue");
    mInstance->mStatusPopup->setButtonText(button, 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmFormatFail__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmFormatFail()
{
    unsigned short device[256];
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMFEFormatFailed"), device);
    mInstance->mPopupType = kPOP_FORMATFAIL;
    mInstance->getPopup(message, true, false, 0, false, false);
    unsigned short* button = getString("kT_CMNContinue");
    mInstance->mStatusPopup->setButtonText(button, 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmDelete__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmDelete()
{
    unsigned short title[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    if (manager->mpMemCard->GetNumFiles() > 0) {
        unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
        mInstance->mPopupType = kPOP_DELETE;
        manager->mpMemCard->GetTitleString(manager->mFileCursor, title);
        sprintf1(message, getString("kT_MEMConfirmDeletePS2"), title);
        mInstance->getPopup(message, false, false, 0, true, false);
        mInstance->mStatusPopup->setDefaultButton(1);
        if (message != 0) {
            cMemMan_free(message);
        }
    } else {
        if (mInstance->mState == kDELETING) {
            mInstance->mIsProcessing = 0;
            mInstance->mIsDeletePressed = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmInvalidCard__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmInvalidCard()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMOVNotDetectedPS2"), device);
    mInstance->mPopupType = kPOP_INVALID;
    mInstance->getPopup(message, false, false, 0, false, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_MEMOVRetry"), 0);
    mInstance->mStatusPopup->setButtonText(getString("kT_BTNCancel"), 1);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmSaveTooBig__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmSaveTooBig()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    mInstance->mPopupType = kPOP_FREESPACE;
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    unsigned short* format = getString("kT_MEMFETooBigPS2");
    int spaceRequired = manager->mpMemCard->SpaceRequired1();
    sprintf1(message, format, device, spaceRequired);
    mInstance->getPopup(message, true, false, 3, true, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackConfirmNoFreeBlocks__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackConfirmNoFreeBlocks()
{
    unsigned short message[800];
    unsigned short device[16];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    mInstance->mPopupType = kPOP_FREESPACE;
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    unsigned short* format = getString("kT_MEMFETooBigPS2");
    int spaceRequired = manager->mpMemCard->SpaceRequired1();
    sprintf1(message, format, device, spaceRequired);
    mInstance->getPopup(message, true, false, 3, true, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileExists__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackFileExists()
{
    mInstance->mPopupType = kPOP_FILEEXISTS;
    mInstance->getPopup(getString("kT_FENameAlreadyExists"), true, false, 0, false, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    mInstance->mState = kCHECKING;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackCardChanged__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackCardChanged()
{
    unsigned short device[256];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[800];
    sprintf1(message, getString("kT_MEMDifferentMemcardPS2"), device);
    mInstance->mPopupType = kPOP_CARDCHANGED;
    mInstance->getPopup(message, true, false, 0, false, false);
    mInstance->mStatusPopup->setButtonText(getString("kT_CMNContinue"), 0);
    mInstance->mState = kCHECKING;
    if (message != 0) {
        cMemMan_free(message);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDeleteDone__10cFEMemCard);
#ifdef SKIP_ASM
int cFEMemCard::callbackDeleteDone()
{
    if (mInstance->mAutoLoadOn == 0) {
        unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
        strcpy1(message, getString("kT_MEMDeleteSuccess"));
        mInstance->mPopupType = kPOP_DELETEDONE;
        mInstance->getPopup(message, true, false, 0, false, false);
        unsigned short* button = getString("kT_CMNContinue");
        mInstance->mStatusPopup->setButtonText(button, 0);
        if (message != 0) {
            cMemMan_free(message);
        }
    }
    if (mInstance->mState == kDELETING) {
        mInstance->mState = kCHECKING;
    }
    return 1;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDeleteFailed__10cFEMemCard);
#ifdef SKIP_ASM
int cFEMemCard::callbackDeleteFailed()
{
    unsigned short device[256];
    unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    manager->getDeviceNumberString(device, manager->mSelectedDevice);
    sprintf1(message, getString("kT_MEMOVDeleteFailedError"), device);
    mInstance->mPopupType = kPOP_DELETEFAIL;
    mInstance->getPopup(message, true, false, 0, false, false);
    unsigned short* button = getString("kT_CMNContinue");
    mInstance->mStatusPopup->setButtonText(button, 0);
    if (message != 0) {
        cMemMan_free(message);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackCardsChecked__10cFEMemCard);
#ifdef SKIP_ASM
// Checks the next card. After the last one, goes on with the first card there is, or ends an autosave without one.
void cFEMemCard::callbackCardsChecked()
{
    cMCOverlayManager* manager = SSXApp->getMCManager();
    int next = manager->mSelectedDevice + 1;
    if (next < manager->mMaxDevices) {
        manager->selectDevice(next);
        manager->SetState(kMCOverlay_InitCardsCheck);
        return;
    }
    manager->selectDevice(0);
    if (!manager->mpMemCard->IsAvailable(0)) {
        if (mInstance->mAutoSaveOn != 0) {
            mInstance->mState = kDONE;
            manager->SetState(kMCOverlay_CheckCardsWait);
            return;
        }
        manager->OnHighlightNextDevice();
    }
    manager->setSelectedDevice();
    manager->SetState(kMCOverlay_InitFileCheckDevice);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDisplayNoCards__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackDisplayNoCards()
{
    mInstance->mState = kCHECKING;
    mInstance->showDisplayState(kDISPLAY_OFF);
    cUIText* text = mInstance->getText("text box message");
    if (text != 0) {
        unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
        strcpy1(message, getString("kT_MEMNoCardsPS2"));
        text->setUnicodeStringWrap(message);
        text->setVisible(1);
        if (message != 0) {
            cMemMan_free(message);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackDisplayNoFiles__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::callbackDisplayNoFiles()
{
    if (mInstance->mScreenStatus != kDISPLAY_FILES && mInstance->mState == kSTART) {
        mInstance->mScreenStatus = kDISPLAY_FILES;
        mInstance->triggerDisplayState(kDISPLAY_FILES);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", callbackFileChecked__10cFEMemCard);
#ifdef SKIP_ASM
// The first check is over: shows the files, or that there is no card.
void cFEMemCard::callbackFileChecked()
{
    cMCOverlayManager* manager = SSXApp->getMCManager();
    mInstance->mState = kCHECKING;
    manager->SetState(kMCOverlay_CheckCardsWait);
    if (manager->mpMemCard->IsAvailable1()) {
        mInstance->showDisplayState(kDISPLAY_ON);
    } else {
        mInstance->showDisplayState(kDISPLAY_OFF);
        cUIText* text = mInstance->getText("text box message");
        if (text != 0) {
            unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
            strcpy1(message, getString("kT_MEMNoCardsPS2"));
            text->setUnicodeStringWrap(message);
            text->setVisible(1);
            if (message != 0) {
                cMemMan_free(message);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", getPopup__10cFEMemCardPUsbT2iT2T2);
#ifdef SKIP_ASM
// Opens the screen's one popup, or gives the open one a new text. The caller has set mPopupType.
void cFEMemCard::getPopup(unsigned short* ustrDisplay, bool bYesOnly, bool bNoButtons, int layerOffset, bool passUpdate,
                          bool bSnowFlake)
{
    if (mInstance->mPopupType != kPOP_STATUS) {
        mIsStatusPopupOn = 0;
    }
    if (mStatusPopup != 0) {
        mStatusPopup->initPopup(ustrDisplay, bYesOnly, bNoButtons, layerOffset, passUpdate, bSnowFlake);
    } else {
        cFEPopupConfirm* popup = new ("cFEPopupConfirm", 0x100, 0) cFEPopupConfirm(mInstance->getEngine(), mInstance,
            ustrDisplay, bYesOnly, bNoButtons, layerOffset, passUpdate, bSnowFlake);
        mStatusPopup = popup;
        mpEngine->mStateStack.pushPopup(popup);
    }
    if (mInstance->mPopupType == kPOP_OVERWRITE) {
        mStatusPopup->setDefaultButton(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exitDelete__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::exitDelete()
{
    if (mInstance->mState == kDELETING) {
        mInstance->mState = kCHECKING;
    }
    mInstance->mIsProcessing = 0;
    mInstance->mIsDeletePressed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exit__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::exit()
{
    mState = kDONE;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", startLoad__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::startLoad()
{
    SetLoadPressed(true);
    mIsProcessing = 1;
    mState = kLOADING;
    displayStatusPopup();
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onPopupEvent__10cFEMemCardP8cUIStateUi);
#ifdef SKIP_ASM
// While a profile loads by itself, any answer that ends the operation also ends the screen.
static inline void exitAutoLoad(cFEMemCard* screen, cMCOverlayManager* manager)
{
    if (screen->mAutoLoadOn == true) {
        manager->mCurrDeviceStateAck = screen->mAutoLoadOn;
        screen->exit();
    }
}

// Acts on the button pressed in the screen's popup, by what the popup asked.
void cFEMemCard::onPopupEvent(cUIState* popup, unsigned int event)
{
    if (event >= kONSCREENPOPUPOPTION0 && event <= kONSCREENPOPUPOPTION2) {
        int button = 0;
        if (event == kONSCREENPOPUPOPTION1) {
            button = 1;
        } else if (event == kONSCREENPOPUPOPTION2) {
            button = 2;
        }
        cMCOverlayManager* manager = SSXApp->getMCManager();
        switch (mPopupType) {
        case kPOP_CONFIRMLOAD:
            if (button == 0) {
                startLoad();
            } else {
                mState = kCHECKING;
            }
            break;
        case kPOP_FREESPACE:
            if (button == 0) {
                mIsOverwriteOK = 0;
                cancel();
                exitAutoLoad(this, manager);
            } else {
                mIsRetryPressed = 1;
            }
            break;
        case kPOP_OVERWRITE:
            if (button != 0) {
                cancel();
                exitAutoLoad(this, manager);
            } else {
                mState = kSAVING;
                mIsOverwriteOK = 1;
            }
            break;
        case kPOP_NOCARD:
            if (button == 0) {
                cancel();
                exitAutoLoad(this, manager);
            } else {
                mIsRetryPressed = 1;
            }
            break;
        case kPOP_INVALID:
            if (button == 0) {
                mIsRetryPressed = 1;
            } else {
                cancel();
                exitAutoLoad(this, manager);
            }
            break;
        case kPOP_LOADFAILED:
            if (button == 0) {
                cancel();
                exitAutoLoad(this, manager);
            }
            break;
        case kPOP_SAVEFAILED:
            mIsOverwriteOK = 0;
            cancel();
            exitAutoLoad(this, manager);
            break;
        case kPOP_MESSAGE:
        case kPOP_SAVEDONE:
        case kPOP_LOADDONE:
            exit();
            break;
        case kPOP_DELETE:
            mIsLoadWait = 0;
            if (button == 0) {
                mIsProcessing = 1;
                mIsDeletePressed = 1;
            } else {
                cancel();
                exitAutoLoad(this, manager);
            }
            break;
        case kPOP_CORRUPT:
            if (button == 0) {
                cancel();
                mState = kCHECKING;
                exitAutoLoad(this, manager);
            } else if (button == 1) {
                mIsRetryPressed = 1;
            } else {
                callbackSaveFileCorrupt();
                return;
            }
            break;
        case kPOP_CORRUPTDELETE:
            if (button == 0) {
                mState = kSAVING;
                mIsOverwriteOK = 1;
            } else {
                cancel();
                exitAutoLoad(this, manager);
            }
            break;
        case kPOP_DELETEDONE:
            mIsProcessing = 0;
            mIsDeletePressed = 0;
            if (mIsLoadPressed != 0) {
                cancel();
            }
            if (mIsSavePressed != 0) {
                mIsProcessing = 1;
            }
            exitAutoLoad(this, manager);
            break;
        case kPOP_FORMATDONE:
            mIsFormatPressed = 0;
            SetLoadPressed(false);
            if (mIsSavePressed != 0) {
                mIsProcessing = 1;
            } else {
                mIsProcessing = 0;
            }
            exitAutoLoad(this, manager);
            break;
        case kPOP_FORMATFAIL:
            mIsFormatPressed = 0;
            cancel();
            break;
        case kPOP_FORMAT:
        case kPOP_FORMATNGC:
            mIsLoadWait = 0;
            if (button == 0) {
                mIsProcessing = 1;
                mIsFormatPressed = 1;
            } else if (button == 1) {
                mIsFormatPressed = 0;
                cancel();
                exitAutoLoad(this, manager);
            }
            break;
        case kPOP_DELETEFAIL:
        case kPOP_FILEEXISTS:
            cancel();
            break;
        case kPOP_CARDCHANGED:
            cancel();
            break;
        }
        if (mPopupType != kPOP_STATUS) {
            mInstance->mpEngine->mStateStack.pop(1);
        }
        mIsStatusPopupOn = 0;
    } else if (event == kONPOPUPDESTROY) {
        if (mInstance->mProcessingKeyboard != 0) {
            mInstance->mpKeyboard = 0;
            mInstance->mProcessingKeyboard = 0;
        } else {
            if (mPopupType == kPOP_STATUS) {
                mIsStatusPopupOn = 0;
            }
            mInstance->mStatusPopup = 0;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", cancel__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::cancel()
{
    mIsProcessing = 0;
    mIsOverwriteOK = 0;
    mIsRetryPressed = 0;
    mIsLoadWait = 0;
    mIsCancelPressed = 1;
    SetLoadPressed(false);
    mState = kSKIP;
    mIsDeletePressed = 0;
    mIsFormatPressed = 0;
    mIsSavePressed = 0;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", exitSave__10cFEMemCard);
#ifdef SKIP_ASM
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
// Left and right change the card, not while something is under way.
bool cFEMemCard::onInputBegin(cUIInput* pInput)
{
    int handled = 0;
    if (mIsProcessing == true)
        return false;
    if (pInput->isLeft()) {
        handled = 1;
        mDoPrevMemCard = handled;
        if (mpScreen != 0) {
            unsigned short frame = mpScreen->getFrameByLabel(GetHashValue32("left arr"));
            if (frame != cUIScreen::kNoFrame)
                mpScreen->playFrame(frame, 1);
        }
    } else if (pInput->isRight()) {
        handled = 1;
        mDoNextMemCard = handled;
        if (mpScreen != 0) {
            unsigned short frame = mpScreen->getFrameByLabel(GetHashValue32("right arr"));
            if (frame != cUIScreen::kNoFrame)
                mpScreen->playFrame(frame, 1);
        }
    }
    return handled;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", displayStatusPopup__10cFEMemCard);
#ifdef SKIP_ASM
// "Saving ... do not remove the card": no buttons; onUpdate keeps its text up to date.
void cFEMemCard::displayStatusPopup()
{
    unsigned short message[800];
    cMCOverlayManager* manager = SSXApp->getMCManager();
    mPopupType = kPOP_STATUS;
    manager->GetMessage(message, 800);
    getPopup(message, true, true, 0, false, true);
    mIsStatusPopupOn = 1;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onUpdate__10cFEMemCard);
#ifdef SKIP_ASM
// Runs the card manager and this screen's state, and shows what the card is doing.
void cFEMemCard::onUpdate()
{
    if (mStatusPopup == 0 && mpKeyboard == 0) {
        if (SSXApp->Game != 0) {
            cOVState::onUpdate();
        } else {
            cUIState::onUpdate();
        }
    }
    cMCOverlayManager* manager = SSXApp->getMCManager();
    if (mIsManagerStarted == 0) {
        manager->ManagerStart();
        mIsManagerStarted = 1;
        mScreenStatus = kDISPLAY_OFF;
        triggerDisplayState(kDISPLAY_OFF);
        manager->SetState(kMCOverlay_InitCardsCheck);
    }
    if (mState != kDONE || (mIsLoadWait == true && !manager->isManagerDone())
        || (mIsLoadWait == false && manager->mpMemCard->IsBusy())) {
        manager->update();
    }
    switch (mState) {
    case kSTART:
        updateStart();
        break;
    case kCHECKING:
        updateChecking();
        break;
    case kSKIP:
        updateSkip();
        break;
    case kSAVING:
        updateSaving();
        break;
    case kDELETING:
        updateDeleting();
        break;
    case kLOADING:
        updateLoading();
        break;
    case kDONE: {
        cMCOverlayManager* mcManager = SSXApp->getMCManager();
        if (!((mIsLoadWait == true && !mcManager->isManagerDone())
              || (mIsLoadWait == false && mcManager->mpMemCard->IsBusy()))) {
            updateDone();
        }
        break;
    }
    }
    if (mInstance->mIsStatusPopupOn == 0 && mInstance->mAutoSaveOn == 0 && mInstance->mAutoLoadOn == 0) {
        int managerState = manager->mState;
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
    if (mInstance->mIsStatusPopupOn != 0) {
        unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[1000];
        manager->GetMessage(message, 800);
        mStatusPopup->setMessage(message);
        if (message != 0) {
            cMemMan_free(message);
        }
    }
    displayStatus();
    if (mStatusPopup == 0 && manager->mpMemCard->IsFileInfoValid()) {
        cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        int slot = mSlot;
        if (menu != 0) {
            slot = menu->mScrollItemCurrent;
        }
        hideDeleteButton(!manager->mpMemCard->HasFileName(slot) || !manager->mpMemCard->IsAvailable1());
        bool slotEmpty = !manager->mpMemCard->HasFileName(slot);
        bool cardMissing = !manager->mpMemCard->IsAvailable1();
        hideMainButton(slotEmpty, cardMissing);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", setMenuHighlight__10cFEMemCard);
#ifdef SKIP_ASM
// Moves off a file that can no longer be chosen.
void cFEMemCard::setMenuHighlight()
{
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
    if (menu != 0) {
        cUIThing* selected = menu->mpSelected;
        int index = menu->mScrollItemCurrent;
        if (selected == 0 || selected->isStatic()) {
            index = menu->findFirstHighlightable(0);
        }
        if (index != cUIMenu::kNoItem) {
            menu->setSelectedByIndex(index);
            mSlot = index;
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
// Remembers the name of the file being loaded.
void cFEMemCard::SetLoadPressed(bool on)
{
    mIsLoadPressed = on;
    if (on) {
        cMCOverlayManager* manager = SSXApp->getMCManager();
        manager->mpMemCard->GetTitleString(manager->mFileCursor, mLastLoadFileName);
    } else {
        mLastLoadFileName[0] = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateStart__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateStart()
{
    showDisplayState(kDISPLAY_OFF);
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateChecking__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateChecking()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateSkip__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateSkip()
{
    mState = kCHECKING;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateSaving__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateSaving()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateDeleting__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateDeleting()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", updateLoading__10cFEMemCard);
#ifdef SKIP_ASM
void cFEMemCard::updateLoading()
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onLoseTransition__10cFEMemCard);
#ifdef SKIP_ASM
bool cFEMemCard::onLoseTransition()
{
    return mState == kDONE;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", triggerArrowPulse__10cFEMemCardPCcT1);
#ifdef SKIP_ASM
void cFEMemCard::triggerArrowPulse(const char* objName, const char* animName)
{
    cUIThing* arrow = mpScreen->getObjectByHashName(GetHashValue32(objName));
    if (arrow != 0) {
        cUIAnimationBank* bank = &mpEngine->mAnimBank;
        cUIAnimation* anim = bank->getAnimationByHashName(GetHashValue32(animName));
        if (anim != 0) {
            arrow->playAnimation(anim, 3, 0, true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", triggerDisplayState__10cFEMemCardi);
#ifdef SKIP_ASM
// Shows the screen of a display state (kDISPLAY_...) and gives its menu the focus.
void cFEMemCard::triggerDisplayState(int state)
{
    unsigned short device[256];
    int frame = cUIScreen::kNoFrame;
    mScreenStatus = state;
    switch (state) {
    case kDISPLAY_OFF: {
        cUIThing* menu = mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (menu != 0) {
            menu->setFocus(0);
        }
        menu = mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (menu != 0) {
            menu->setFocus(1);
        }
        frame = mpScreen->getFrameByLabel(GetHashValue32("off"));
        cUIText* text = getText("text box message");
        if (text != 0) {
            unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[800];
            cMCOverlayManager* manager = SSXApp->getMCManager();
            manager->getDeviceNumberString(device, manager->mSelectedDevice);
            sprintf1(message, getString("kT_MEMFECheckingCardPS2"), device);
            text->setUnicodeStringWrap(message);
            text->setVisible(1);
            if (message != 0) {
                cMemMan_free(message);
            }
        }
        break;
    }
    case kDISPLAY_FILES: {
        cMCOverlayManager* manager = SSXApp->getMCManager();
        cUIThing* menu = mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (menu != 0) {
            menu->setFocus(0);
        }
        menu = mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (menu != 0) {
            menu->setFocus(1);
        }
        frame = mpScreen->getFrameByLabel(GetHashValue32("file display"));
        cUIText* text = getText("text box message");
        if (text != 0) {
            unsigned short* message = new ("Temp String", 0x100, 0) unsigned short[800];
            manager->getDeviceNumberString(device, manager->mSelectedDevice);
            sprintf1(message, getString("kT_MEMFECheckingCardPS2"), device);
            text->setUnicodeStringWrap(message);
            text->setVisible(1);
            if (message != 0) {
                cMemMan_free(message);
            }
        }
        break;
    }
    case kDISPLAY_ON: {
        cUIThing* menu = mpScreen->getObjectByHashName(GetHashValue32("onmenu"));
        if (menu != 0) {
            menu->setFocus(1);
        }
        menu = mpScreen->getObjectByHashName(GetHashValue32("offmenu"));
        if (menu != 0) {
            menu->setFocus(0);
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
int cFEMemCard::checkNextAvailableDevice(cMCOverlayManager* manager, int device, bool back)
{
    int step = 1;
    if (back) {
        step = -1;
    }
    device += step;
    if (device >= 0 && device <= manager->mMaxDevices - 1) {
        return kNextDevice;
    }
    return kNoNextDevice;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onGainFocus__10cFEMemCardP8cUIState);
#ifdef SKIP_ASM
void cFEMemCard::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
    cUIText* text = getText("text box message");
    if (text != 0) {
        text->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", onLoseFocus__10cFEMemCardP8cUIState);
#ifdef SKIP_ASM
void cFEMemCard::onLoseFocus(cUIState*)
{
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", displayFileOK__10cFEMemCard);
#ifdef SKIP_ASM
// True once the card's files are known and nothing is changing them.
bool cFEMemCard::displayFileOK()
{
    int ok = 0;
    int yes = 1;                            // (ok = 1 below compiles differently)
    cMCOverlayManager* manager = SSXApp->getMCManager();
    if (mState != kSTART && mState != kDONE && manager->mCheckAllowed != 0 && manager->mGetDir == 0
        && !manager->mpMemCard->IsBusy()) {
        if (!manager->isState(kMCOverlay_ReadingCard) && !manager->isState(kMCOverlay_Done)) {
            if (manager->mpMemCard->IsFileInfoValid()) {
                ok = yes;
            }
        }
    }
    return ok;
}
#endif

//100%
INCLUDE_ASM("fe/fememcard", createReadBuffer__10cFEMemCardi);
#ifdef SKIP_ASM
void cFEMemCard::createReadBuffer(int iSize)
{
    if (mBufferState == keBufferState_Valid) {
        if (mpStartReadBuffer != 0) {
            cMemMan_free(mpStartReadBuffer);
        }
        mpStartReadBuffer = 0;
        mBufferState = keBufferState_Invalid;
    }
    mpReadBuffer = new ("read buffer", 0x100, 0) char[iSize];
    mpStartReadBuffer = mpReadBuffer;
    mBufferState = keBufferState_Valid;
}
#endif
