extern int cMCOverlayManager_mSaveInProgress;
void strcpy3_view(void*, void*) __asm__("strcpy3");
extern "C" void cMCOverlayManager_getFileName_r(void* self, int mode, void* buf, int size) __asm__("cMCOverlayManager_getFileName");
extern "C" void cMCOverlayManager_getProductCode_r(void* buf, int size) __asm__("cMCOverlayManager_getProductCode");
extern "C" void sprintf1_v(void* dst, void* fmt, ...) __asm__("sprintf1");
extern char str_pct_s_pct_spct_04d_b[];

/**
 * Enters a memory-card overlay state: stores it in mState and runs the state's set-up.
 *
 * Most states call the front end's callback of the same name; the wait states set mDisplayWaitTicks and restart the
 * flash (mFlash 1.0, mFlashStep 1/60); the card states start the card operation (CheckDevice, GetDir1 on mMatch,
 * Format, DeleteFileSlot, CreateFileSlot1 on the "<product>-<name><nnnn>" file name built in mFileName) and set
 * cMCOverlayManager_mSaveInProgress while it runs. kMCOverlay_InitCardsCheckDone, kMCOverlay_InitFileCheckDone and
 * a busy kMCOverlay_InitFileCheck (which moves on to kMCOverlay_InitFileCheckWait) return without storing mState.
 *
 * @param state  the new state (tMCOverlayManagerState)
 */
// NOTE: cMCOverlayManager::SetState (vtable slot 1) has no asm label in movie/mcoverlaymanager.h.
extern "C" void cMCOverlayManager_SetState(cMCOverlayManager* const self, int state)
{
    char name[0x200];
    char code[0x200];
    char fmt[0x200];
    switch (state) {
    case kMCOverlay_Done:
        cMCOverlayManager_mSaveInProgress = 0;
        self->SetAction(kMCOVAction_DeviceSelect);
        self->mFormatPressedBuffered = 0;
        self->mSaveProfileID = -1;
        self->mSave = 0;
        self->mDelete = 0;
        break;
    case kMCOverlay_InitCardsCheck:
        self->mCardChanged = 0;
        self->checkDevice(self->mSelectedDevice);
        self->mCheckCard = 1;
        break;
    case kMCOverlay_InitCardsCheckDone:
        self->mCurrCheckDevice = self->mSelectedDevice;
        self->GatherDeviceInfo();
        if (!self->mpMemCard->IsAvailable1()) {
            self->mDevices[self->mCurrCheckDevice].bPluggedIn = 0;
        }
        self->callbackCardsChecked();
        return;
    case kMCOverlay_InitFileCheck:
        self->mCardChanged = 0;
        if (self->mpMemCard->IsBusy()) {
            self->SetState(kMCOverlay_InitFileCheckWait);
            return;
        }
        self->mpMemCard->GetDir1(self->mMatch);
        break;
    case kMCOverlay_InitFileCheckDone:
        self->callbackFileChecked();
        return;
    case kMCOverlay_CheckCardsWait:
        self->mDisplayWaitTicks = 90;
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        break;
    case kMCOverlay_CheckCards:
        if (self->mpMemCard->IsBusy() == 0 && self->mCheckCard == 0) {
            self->mpMemCard->CheckDevice(self->mSelectedDevice);
            self->mCheckCard = 1;
        }
        break;
    case kMCOverlay_DeleteConfirm:
        self->mDelete = 1;
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        self->callbackConfirmDelete();
        break;
    case kMCOverlay_ReadingCard:
        self->mCardChanged = 0;
        self->mpMemCard->GetDir1(self->mMatch);
        break;
    case kMCOverlay_FormatProgress:
        cMCOverlayManager_mSaveInProgress = 1;
        self->mpMemCard->Format();
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        self->mDisplayWaitTicks = 120;
        break;
    case kMCOverlay_PreSaveFile:
        cMCOverlayManager_mSaveInProgress = 1;
        self->setTitleString(self->mFileCursor);
        self->mProgress = 0;
        self->mSavedSize = 0;
        self->mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_LoadDone:
        self->mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_PreSaveFileDelete:
        self->mDelete = 1;
        cMCOverlayManager_mSaveInProgress = 1;
        self->mpMemCard->DeleteFileSlot(self->mFileCursor);
        break;
    case kMCOverlay_CreateFile:
        if (self->mFileType == kMCFileType_Replay) {
            cMCOverlayManager_getFileName_r(self, kMCFileType_Replay, name, 0x100);
            strcpy3_view(fmt, str_pct_s_pct_spct_04d_b);
            cMCOverlayManager_getProductCode_r(code, 0x100);
            sprintf1_v(self->mFileName, fmt, code, name, self->mFileCursor + 1);
        } else if (self->mFileType == kMCFileType_Settings) {
            strcpy3_view(fmt, str_pct_s_pct_spct_04d_b);
            cMCOverlayManager_getProductCode_r(name, 0x200);
            cMCOverlayManager_getFileName_r(self, kMCFileType_Settings, code, 0x200);
            sprintf1_v(self->mFileName, fmt, name, code, 1);
        } else {
            cMCOverlayManager_getFileName_r(self, kMCFileType_Profile, name, 0x100);
            strcpy3_view(fmt, str_pct_s_pct_spct_04d_b);
            cMCOverlayManager_getProductCode_r(code, 0x100);
            sprintf1_v(self->mFileName, fmt, code, name, self->mFileCursor + 1);
        }
        self->mpMemCard->SetFileSlotInfo("data/icon", 0);
        cMCOverlayManager_mSaveInProgress = 1;
        self->mWriteInProgress = 1;
        self->mpMemCard->CreateFileSlot1(self->mFileName);
        break;
    case kMCOverlay_SaveProgress:
        self->mDisplayWaitTicks = 60;
        self->callbackWriteStart();
        break;
    case kMCOverlay_LoadStart:
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        self->mpMemCard->GetTitleString(self->mFileCursor, self->mActiveTitleString);
        self->mProgress = 0;
        self->mLoadedSize = 77;
        self->callbackLoadStart();
        break;
    case kMCOverlay_LoadProgress:
        self->mDisplayWaitTicks = 60;
        self->callbackReadStart();
        break;
    case kMCOverlay_DeleteProgress:
        self->mDelete = 1;
        cMCOverlayManager_mSaveInProgress = 1;
        self->mDisplayWaitTicks = 60;
        self->mpMemCard->DeleteFileSlot(self->mFileCursor);
        break;
    case kMCOverlay_DeleteDone:
        self->mDelete = 0;
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_DeleteFailed:
        self->mDelete = 0;
        self->callbackDeleteFailed();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_SaveDone:
        cMCOverlayManager_mSaveInProgress = 0;
        self->mSaved = 1;
        self->mSaveProfileID = -1;
        break;
    case kMCOverlay_FormatConfirm:
        self->callbackConfirmFormat();
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        break;
    case kMCOverlay_FormatFailed:
        self->callbackConfirmFormatFail();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_OverwriteConfirm:
        self->callbackConfirmOverwrite();
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        break;
    case kMCOverlay_SaveFailed:
        self->callbackConfirmSaveFailed();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_SaveTooBig:
        self->callbackConfirmSaveTooBig();
        break;
    case kMCOverlay_NoFreeBlocks:
        self->callbackConfirmNoFreeBlocks();
        break;
    case kMCOverlay_NoCardsError:
        self->callbackConfirmNoCards();
        break;
    case kMCOverlay_LoadFailed:
        self->callbackConfirmLoadFailed();
        self->mDisplayWaitTicks = 0;
        break;
    case kMCOverlay_LoadCorrupt:
        self->callbackFileCorrupt();
        break;
    case kMCOverlay_SaveCorrupt:
        self->callbackSaveFileCorrupt();
        break;
    case kMCOverlay_InitFormatConfirm:
        self->callbackConfirmFormat();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_InitFormatProgress:
        cMCOverlayManager_mSaveInProgress = 1;
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        self->mDisplayWaitTicks = 120;
        self->mpMemCard->Format();
        break;
    case kMCOverlay_InitFormatFailed:
        self->callbackConfirmFormatFail();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_InitFormatDone:
        self->callbackConfirmFormatDone();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_InitDeleteConfirm:
        self->callbackConfirmDelete();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_InitDeleteProgress:
        cMCOverlayManager_mSaveInProgress = 1;
        self->mFlash = 1.0f;
        self->mFlashStep = 0.016669999808073044f;
        self->mDisplayWaitTicks = 60;
        self->mCurrDeleteFile = 0;
        break;
    case kMCOverlay_CardInvalid:
    case kMCOverlay_CardDamaged:
        self->callbackConfirmInvalidCard();
        break;
    case kMCOverlay_InitDeleteFailed:
    case kMCOverlay_InitDeleteDone:
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_FileExists:
        self->callbackFileExists();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    case kMCOverlay_CardChanged:
        self->callbackCardChanged();
        cMCOverlayManager_mSaveInProgress = 0;
        break;
    }
    self->mState = state;
}
