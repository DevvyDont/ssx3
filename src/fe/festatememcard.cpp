#include "common.h"
#include "vtable.h"
#include "movie/mcoverlaymanager.h"
#include "fe/fecustom.h"
#include "ui/uiengine.h"
#include "fe/festatememcard.h"
#include "fe/festateload.h"
#include "ui/uithing.h"
#include "main/ssxapp.h"
#include "fe/festatetransition.h"
#include "ui/uiinput.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "fe/festatenet.h"
#include "fe/fepopupconfirm.h"
#include "util/locale.h"
#include "ui/uitext.h"
#include "util/bxmemcard.h"
#include "fe/festatelegal.h"
#include "ui/uistate.h"
#include "fe/fememcard.h"
#include "be/be.h"
#include "be/beintsavefile.h"
#include "util/bxps2memcard.h"

//100%
INCLUDE_ASM("fe/festatememcard", __15cFEStateMemCardP9cUIEngine);
#ifdef SKIP_ASM
// cFEStateMemCard_mInstance holds the active load state (the unit declares it as int elsewhere).
extern void* cFEStateMemCard_mInstance_K186A08 __asm__("cFEStateMemCard_mInstance");
extern "C" void callbackLoadReady__15cFEStateMemCard();
extern "C" void callbackFileNotFound__15cFEStateMemCard();
extern "C" void callbackFileChecked__15cFEStateMemCard();
extern "C" void callbackSysRecheckFile__15cFEStateMemCard();
extern "C" void callbackCardsChecked__15cFEStateMemCard();
extern "C" void callbackConfirmFormat__15cFEStateMemCard();
extern "C" void callbackConfirmNoCards__15cFEStateMemCard();
extern "C" void callbackAcknowledgeCardStatusChange__15cFEStateMemCard();
extern "C" void callbackConfirmNoFreeBlocks__15cFEStateMemCard();



/**
 * Constructs the memory-card load state and points the memory-card manager's callbacks at the load handlers.
 *
 * Runs cFEMemCard::cFEMemCard() with type 2, stores cFEStateMemCard_vtbl, makes itself the active load state
 * (cFEStateMemCard_mInstance) and clears cFEStateMemCard::mProfileFile and cFEStateMemCard::mStage. Sets mHashName
 * (+0xC), +0x204 and +0x23C to 1, +0x230, +0x234, +0x240 and +0x244 to 0, +0x19C to 26 and +0x22C and +0x238 to -1. On
 * cSSXApp::getMCManager()'s manager it sets +0x120, +0x124 and +0x12C to 1, +0x11C and +0x128 to 0, and installs nine
 * callbacks from fememcard (cFEStateMemCard::callbackLoadReady,
 * cFEStateMemCard::callbackFileNotFound, cFEStateMemCard::callbackFileChecked, cFEStateMemCard::callbackSysRecheckFile, cFEStateMemCard::callbackCardsChecked, cFEStateMemCard::callbackConfirmFormat, cFEStateMemCard::callbackConfirmNoCards, cFEStateMemCard::callbackAcknowledgeCardStatusChange,
 * cFEStateMemCard::callbackConfirmNoFreeBlocks). Callers allocate 584 bytes ("cFEStateMemCard").
 *
 * @param engine  the UI engine
 */
cFEStateMemCard::cFEStateMemCard(cUIEngine* engine) : cFEMemCard(engine, 2)
{
    int one = 1;
    cFEStateMemCard_mInstance_K186A08 = this;
    cFEStateMemCard::mProfileFile = 0;
    cFEStateMemCard::mStage = 0;
    mAutoLoadOn = one;
    mHashName = one;
    mCard1Available = one;
    mTotalSpaceRequired = 0;
    mFreespaceCheckDone = 0;
    mCard1Full = 0;
    mCard1Error = 0;
    mPopupType = 26;
    mMissingSavedFileTypeFlags = -1;
    mCard1MissingSavedFileTypeFlags = -1;
    cMCOverlayManager* mc = (cMCOverlayManager*)SSXApp->getMCManager();
    mc->mRetryToInit = one;
    mc->mPollForNoCard = one;
    mc->mPollForUnformatted = one;
    mc->callbackLoadReady = (void (*)())((void*)callbackLoadReady__15cFEStateMemCard);
    mc->callbackFileNotFound = (void (*)())((void*)callbackFileNotFound__15cFEStateMemCard);
    mc->callbackFileChecked = (void (*)())((void*)callbackFileChecked__15cFEStateMemCard);
    mc->callbackSysRecheckFile = (void (*)())((void*)callbackSysRecheckFile__15cFEStateMemCard);
    mc->callbackCardsChecked = (void (*)())((void*)callbackCardsChecked__15cFEStateMemCard);
    mc->callbackConfirmFormat = (void (*)())((void*)callbackConfirmFormat__15cFEStateMemCard);
    mc->callbackConfirmNoCards = (void (*)())((void*)callbackConfirmNoCards__15cFEStateMemCard);
    mc->callbackAcknowledgeCardStatusChange =
        (int (*)(int))((void*)callbackAcknowledgeCardStatusChange__15cFEStateMemCard);
    mc->callbackConfirmNoFreeBlocks = (void (*)())((void*)callbackConfirmNoFreeBlocks__15cFEStateMemCard);
    mc->mShowCardChangeNotify = 0;
    mc->mPollForFullCard = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", _$_15cFEStateMemCard);
#ifdef SKIP_ASM
extern int cFEStateMemCard_mInstance;

/**
 * Destroys the start-up memory-card screen: clears the live-screen pointer cFEStateMemCard_mInstance; its cFEMemCard
 * part does the rest and frees it when asked.
 */
cFEStateMemCard::~cFEStateMemCard()
{
    cFEStateMemCard_mInstance = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", onWidgetMenu__15cFEStateMemCardP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Returns 0x100 for every menu event (the onWidgetMenu slot of cFEStateMemCard_vtbl).
 *
 * @return 0x100
 */
int cFEStateMemCard::onWidgetMenu(cUIMenu*, unsigned int, unsigned int)
{
    return 0x100;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", onCreateScreen__15cFEStateMemCard);
#ifdef SKIP_ASM
extern "C" void* getMCManager__7cSSXApp(void* p);


/**
 * Creates the memory-card screen "06cAutoload" and hides its "mc messages" object.
 *
 * Also calls cSSXApp::getMCManager() and discards the result; the "mc messages" object is used without a null
 * check.
 */
void cFEStateMemCard::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("06cAutoload"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    SSXApp->getMCManager();
    mpScreen->getObjectByHashName(GetHashValue32("mc messages"))->setVisible(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", onUpdate__15cFEStateMemCard);
#ifdef SKIP_ASM
/**
 * Runs the memory-card screen's per-frame update, then clears its busy markers once the card work is over.
 *
 * Calls the cFEMemCard update cFEMemCard::onUpdate first. When the memory-card overlay manager (cSSXApp::getMCManager)
 * is done (cMCOverlayManager::isManagerDone) or mState is kDONE, it deletes the animation of the "!"
 * object, when there is one, and hides "mc messages" (slot 9 with 0). "mc messages" is used without a null check.
 */
void cFEStateMemCard::onUpdate()
{
    cFEMemCard::onUpdate();
    if (((cMCOverlayManager*)SSXApp->getMCManager())->isManagerDone() != 0 || mState == cFEMemCard::kDONE) {
        cUIThing* obj = mpScreen->getObjectByHashName(GetHashValue32("exclam"));
        if (obj != 0) {
            obj->deleteAnimation();
        }
        mpScreen->getObjectByHashName(GetHashValue32("mc messages"))->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackConfirmFormat__15cFEStateMemCard);
#ifdef SKIP_ASM
extern "C" void sprintf1(unsigned short* dst, const unsigned short* fmt, ...);

extern cFEStateMemCard* cFEStateMemCard_mInstance_K186C98 __asm__("cFEStateMemCard_mInstance");


struct sLocalK186C98 {
    int v[8];
};

/**
 * Shows the memory-card state's "card not formatted" popup, with no buttons.
 *
 * Callback that the cFEStateMemCard constructor cFEStateMemCard::cFEStateMemCard plugs into the memory-card manager's
 * callbackConfirmFormat slot (0x48). It writes the selected device's number (cMCOverlayManager_getDeviceNumberString
 * with mSelectedDevice) into the localized kT_MEMOVNotFormattedPS2 text (FELocale slot 4, then sprintf1 into an
 * 800-char buffer), sets the popup id (+0x19C) of the memory-card state cFEStateMemCard_mInstance to 4 and opens it through the
 * state's getPopup (vtable slot 36, cFEMemCard::getPopup) with yes-only and no-buttons set. Popup 4 makes cFEStateMemCard_onPopupEvent leave
 * the screen (cFEStateMemCard::exitScreen).
 */
void cFEStateMemCard::callbackConfirmFormat()
{
    unsigned short buf[800];
    sLocalK186C98 loc;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(&loc, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    unsigned short* formatText = locale->getStringByHash(GetHashValue32("kT_MEMOVNotFormattedPS2"));
    sprintf1(buf, formatText, &loc);
    cFEStateMemCard* st = cFEStateMemCard_mInstance_K186C98;
    st->mPopupType = 4;
    st->getPopup(buf, true, true, 0, false, false);
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackConfirmNoCards__15cFEStateMemCard);
#ifdef SKIP_ASM
// Typed view of cFEStateMemCard_mInstance (other functions in this unit declare it as void*).
extern char* cFEStateMemCard_mInstance_86D60 __asm__("cFEStateMemCard_mInstance");

struct sVtW_86D60 { short delta; short index; void (*fn)(void*, unsigned short*, int); };
struct sLocal_86D60 { int v[8]; };

/**
 * Shows the memory-card state's "no card detected" popup with Yes and Retry buttons.
 *
 * Callback that the cFEStateMemCard constructor cFEStateMemCard::cFEStateMemCard plugs into the manager's callbackConfirmNoCards slot
 * (0x3C). The localized kT_MEMFENotDetectedStartUpPS2 text gets the selected device's number and the card space a
 * profile needs (the card's SpaceRequired, slot 22, of cBESaveInterface::getSaveProfileSize()); the
 * cBE_getInterface(cBE_getBE(), 5) result is discarded. Sets popup id 9 (+0x19C of cFEStateMemCard_mInstance) and opens a two-button
 * popup through getPopup (slot 36); the popup's setButtonText (slot 26) labels button 0 "kT_CMNYes" and button 1
 * "kT_MEMOVRetry", and setDefaultButton (slot 25) picks button 1. In cFEMemCard::onPopupEvent, button 0 cancels and button 1 sets
 * the retry flag (+0x1EC).
 */
void cFEStateMemCard::callbackConfirmNoCards()
{
    sLocal_86D60 loc;
    unsigned short buf[800];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->getDeviceNumberString(&loc, mp->mSelectedDevice);
    cBE::getBE()->getInterface(5);
    int need = mp->mpMemCard->SpaceRequired(cBESaveInterface::getSaveProfileSize());
    unsigned short* popupText = buf;
    cFELocale* lo = SSXApp->FELocale;
    unsigned short* fmt = lo->getStringByHash(GetHashValue32("kT_MEMFENotDetectedStartUpPS2"));
    sprintf1(popupText, fmt, &loc, need);
    cFEStateMemCard* st = (cFEStateMemCard*)cFEStateMemCard_mInstance_86D60;
    st->mPopupType = 9;
    st->getPopup(popupText, false, false, 0, false, false);

    {
#if RETAIL_VTABLES
        char* w = *(char**)(cFEStateMemCard_mInstance_86D60 + 0x218);
        cFELocale* lo2 = SSXApp->FELocale;
        sVtW_86D60* wvt = *(sVtW_86D60**)(w + 8);
        sVEntry<unsigned short*(void*, int)>* lvt2 = (sVEntry<unsigned short*(void*, int)>*)VPTR_OF(cUILocaleInterface, lo2);
        w += wvt[26].delta;
        void* lo2This = vthis(lo2, lvt2[4]);
        wvt[26].fn(w, lvt2[4].fn(lo2This, GetHashValue32("kT_CMNYes")), 0);
#else
        st->mStatusPopup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_CMNYes")), 0);
#endif /* RETAIL_VTABLES */
    }
    {
#if RETAIL_VTABLES
        char* w = *(char**)(cFEStateMemCard_mInstance_86D60 + 0x218);
        cFELocale* lo2 = SSXApp->FELocale;
        sVtW_86D60* wvt = *(sVtW_86D60**)(w + 8);
        sVEntry<unsigned short*(void*, int)>* lvt2 = (sVEntry<unsigned short*(void*, int)>*)VPTR_OF(cUILocaleInterface, lo2);
        w += wvt[26].delta;
        void* lo2This = vthis(lo2, lvt2[4]);
        wvt[26].fn(w, lvt2[4].fn(lo2This, GetHashValue32("kT_MEMOVRetry")), 1);
#else
        st->mStatusPopup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32("kT_MEMOVRetry")), 1);
#endif /* RETAIL_VTABLES */
    }
    ((cFEStateMemCard*)cFEStateMemCard_mInstance_86D60)->mStatusPopup->setDefaultButton(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackAcknowledgeCardStatusChange__15cFEStateMemCard);
#ifdef SKIP_ASM
/**
 * Tells the memory-card manager whether a card status change needs acknowledging during the start-up reads.
 *
 * Callback for the manager's callbackAcknowledgeCardStatusChange slot (0xB0), installed by cFEStateMemCard::cFEStateMemCard. True only
 * when the stage cFEStateMemCard::mStage is 4 or more (reading the settings file or the profile) and
 * cMCOverlayManager::hasCardStatusCriticalError reports a critical error.
 *
 * @return true when the stage is at least 4 and the card has a critical error, else false
 */
bool cFEStateMemCard::callbackAcknowledgeCardStatusChange()
{
    cMCOverlayManager* game = (cMCOverlayManager*)SSXApp->getMCManager();
    if (cFEStateMemCard::mStage >= 4) {
        if (game->hasCardStatusCriticalError()) {
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackLoadReady__15cFEStateMemCard);
#ifdef SKIP_ASM
extern "C" void terminateFreeSpaceCheck__15cFEStateMemCard(cFEStateMemCard* self);
// cFEStateMemCard_mInstance, typed (other functions in this unit declare it as void*).
extern cFEStateMemCard* cFEStateMemCard_mInstance_86F90 __asm__("cFEStateMemCard_mInstance");


/**
 * Checks that the selected card has room for the missing profile, or ends the free-space check and starts the reads.
 *
 * Callback for the manager's callbackLoadReady slot (0xA4), installed by cFEStateMemCard::cFEStateMemCard; works on the memory-card state
 * cFEStateMemCard_mInstance. When the free-space check is already done (mFreespaceCheckDone set) it only acts from
 * stage 4 on (cFEStateMemCard::mStage >= 4): the card's GetTitleString (slot 14) writes the title of the file at
 * mFileCursor into mLastLoadFileName. Otherwise, unless cMCOverlayManager::hasCardStatusCriticalError reports an error,
 * it totals the space needed into mTotalSpaceRequired: when the profile is missing (bit 0 of
 * mMissingSavedFileTypeFlags) that is the card's SpaceRequired (slot 22) of cBESaveInterface::getSaveProfileSize(), and
 * one directory entry. If the selected device's free space (cMCOverlayManager::GetFreeSpace, mDevices[].iFreeSpace) is
 * smaller, or the card's free directory entries (slot 25, read twice) are known (not -1) and fewer than needed, it sets
 * mFreespaceCheckDone and moves the manager to NoFreeBlocks (23, SetState through vtable slot 1). In all other cases
 * cFEStateMemCard::terminateFreeSpaceCheck ends the check.
 *
 * PS2's GetFreeDirEntries always returns -1, so the directory-entry test never fails on this platform.
 */
void cFEStateMemCard::callbackLoadReady()
{
    if (cFEStateMemCard_mInstance_86F90->mFreespaceCheckDone != 0) {
        if (cFEStateMemCard::mStage < 4)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        mp->mpMemCard->GetTitleString(mp->mFileCursor, cFEStateMemCard_mInstance_86F90->mLastLoadFileName);
        return;
    }
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    if (mp->hasCardStatusCriticalError() == 0) {
        int fail = 0;
        cBE::getBE()->getInterface(5);
        int extra = 0;
        int avail = mp->GetFreeSpace(mp->mSelectedDevice);
        cFEStateMemCard* st = cFEStateMemCard_mInstance_86F90;
        int flags = st->mMissingSavedFileTypeFlags;
        st->mTotalSpaceRequired = 0;
        if (flags & 1) {
            extra = 1;
            int profileSpace = mp->mpMemCard->SpaceRequired(cBESaveInterface::getSaveProfileSize());
            cFEStateMemCard_mInstance_86F90->mTotalSpaceRequired += profileSpace;
        }
        if (avail < cFEStateMemCard_mInstance_86F90->mTotalSpaceRequired
            || (mp->mpMemCard->GetFreeDirEntries() != -1 && mp->mpMemCard->GetFreeDirEntries() < extra))
            fail = 1;
        if (fail) {
            cFEStateMemCard_mInstance_86F90->mFreespaceCheckDone = 1;
            mp->SetState(23);
            return;
        }
    }
    cFEStateMemCard_mInstance_86F90->terminateFreeSpaceCheck();
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackFileNotFound__15cFEStateMemCard);
#ifdef SKIP_ASM
// cFEStateMemCard_mInstance typed (other functions in this unit declare it as void*).
extern cFEStateMemCard* cFEStateMemCard_mInstance_K187148 __asm__("cFEStateMemCard_mInstance");

/**
 * Handles a missing file on the memory-card state: cancels the card operation and marks the screen done.
 *
 * Callback for the manager's callbackFileNotFound slot (0x38), installed by cFEStateMemCard::cFEStateMemCard. Calls the state's cancel
 * (vtable slot 41, cFEMemCard::cancel, which leaves screen state 2) and then sets the screen state (+0x1C0 of cFEStateMemCard_mInstance) to
 * 6.
 */
void cFEStateMemCard::callbackFileNotFound()
{
    cFEStateMemCard_mInstance_K187148->cancel();
    cFEStateMemCard_mInstance_K187148->mState = 6;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackFileChecked__15cFEStateMemCard);
#ifdef SKIP_ASM
extern void* cFEStateMemCard_mInstance_2 __asm__("cFEStateMemCard_mInstance");
extern "C" void updateFreeSpaceCheckState__15cFEStateMemCard(cFEStateMemCard* self);

/**
 * Handles a finished file check on the memory-card state: runs the base handler, then advances the free-space check.
 *
 * Callback for the manager's callbackFileChecked slot (0x94), installed by cFEStateMemCard::cFEStateMemCard. Calls cFEMemCard's
 * file-checked handler cFEMemCard::callbackFileChecked, then cFEStateMemCard::updateFreeSpaceCheckState on the memory-card state cFEStateMemCard_mInstance.
 */
void cFEStateMemCard::callbackFileChecked()
{
    cFEMemCard::callbackFileChecked();
    ((cFEStateMemCard*)cFEStateMemCard_mInstance_2)->updateFreeSpaceCheckState();
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackCardsChecked__15cFEStateMemCard);
#ifdef SKIP_ASM
// cFEStateMemCard_mInstance, typed (other functions in this unit declare it as void*).
extern cFEStateMemCard* cFEStateMemCard_mInstance_K1871A8 __asm__("cFEStateMemCard_mInstance");
void cMCOverlayManager_selectDevice(void* mp, int a) __asm__("selectDevice__17cMCOverlayManageri");
extern "C" void setSelectedDevice__17cMCOverlayManager(void* mp);

/**
 * Starts the memory-card state's file checks on the first device once the cards are checked.
 *
 * Callback for the manager's callbackCardsChecked slot (0x90), installed by cFEStateMemCard::cFEStateMemCard. Selects device 0
 * (cMCOverlayManager::selectDevice, then cMCOverlayManager::setSelectedDevice) and moves the manager to InitFileCheckDevice (54, SetState
 * through vtable slot 1). Then restarts the check: stage cFEStateMemCard::mStage = 0, every file marked missing
 * (mMissingSavedFileTypeFlags of cFEStateMemCard_mInstance = -1), mFreespaceCheckDone cleared, the manager's file type
 * set to 2 (cMCOverlayManager::readSetFileType) and the screen's mType to 2.
 */
void cFEStateMemCard::callbackCardsChecked()
{
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    mp->selectDevice(0);
    mp->setSelectedDevice();
    mp->SetState(kMCOverlay_InitFileCheckDevice);
    cFEStateMemCard::mStage = 0;
    cFEStateMemCard_mInstance_K1871A8->mMissingSavedFileTypeFlags = -1;
    cFEStateMemCard_mInstance_K1871A8->mFreespaceCheckDone = 0;
    mp->readSetFileType(kMCFileType_Settings);
    cFEStateMemCard_mInstance_K1871A8->mType = 2;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackSysRecheckFile__15cFEStateMemCard);
#ifdef SKIP_ASM
// cFEStateMemCard_mInstance, typed (other functions in this unit declare it as void*).
extern cFEStateMemCard* cFEStateMemCard_mInstance_K187230 __asm__("cFEStateMemCard_mInstance");

/**
 * Restarts the memory-card state's free-space check when the manager rechecks the files.
 *
 * Callback for the manager's callbackSysRecheckFile slot (0xAC; cMCOverlayManager::InitiateFileCheck calls it),
 * installed by cFEStateMemCard::cFEStateMemCard. Resets the stage cFEStateMemCard::mStage to 0, marks every file
 * missing (mMissingSavedFileTypeFlags of cFEStateMemCard_mInstance = -1), clears mFreespaceCheckDone and sets the
 * manager's file type to 2 (cMCOverlayManager::readSetFileType).
 */
void cFEStateMemCard::callbackSysRecheckFile()
{
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEStateMemCard::mStage = 0;
    cFEStateMemCard_mInstance_K187230->mMissingSavedFileTypeFlags = -1;
    cFEStateMemCard_mInstance_K187230->mFreespaceCheckDone = 0;
    mp->readSetFileType(kMCFileType_Settings);
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", terminateFreeSpaceCheck__15cFEStateMemCard);
#ifdef SKIP_ASM
extern "C" void exitScreen__15cFEStateMemCard(cFEStateMemCard* self);
extern "C" void startProfileRead__15cFEStateMemCard(void);
extern "C" void startSettingsRead__15cFEStateMemCard(void);

/**
 * Ends the free-space check and starts reading the settings file or the profile from the first card, or leaves the
 * screen.
 *
 * Sets +0x234 (check done). The missing-file flags saved for the first card (+0x238) decide: settings file present (bit
 * 1 clear) selects device 0 (cMCOverlayManager::selectDevice, cMCOverlayManager::setSelectedDevice) and runs cFEStateMemCard::startSettingsRead; else profile
 * present (bit 0 clear) selects device 0 and runs cFEStateMemCard::startProfileRead; else cFEStateMemCard::exitScreen leaves the screen.
 */
void cFEStateMemCard::terminateFreeSpaceCheck()
{
    mFreespaceCheckDone = 1;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    int flags = mCard1MissingSavedFileTypeFlags;
    if (!(flags & 2)) {
        mp->selectDevice(0);
        mp->setSelectedDevice();
        cFEStateMemCard::startSettingsRead();
    } else if (!(flags & 1)) {
        mp->selectDevice(0);
        mp->setSelectedDevice();
        cFEStateMemCard::startProfileRead();
    } else {
        exitScreen();
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", exitScreen__15cFEStateMemCard);
#ifdef SKIP_ASM
/**
 * Leaves the memory-card state: sets the screen state (+0x1C0) to 6 and starts the front-end load once.
 *
 * Calls cSSXApp::startFELoad(SSXApp) only while the done flag (+0x1AC) is clear, then sets it.
 */
void cFEStateMemCard::exitScreen()
{
    mState = 6;
    if (mIsDone == 0)
        SSXApp->startFELoad();
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", callbackConfirmNoFreeBlocks__15cFEStateMemCard);
#ifdef SKIP_ASM
struct sLocal_00187360 {
    int v[8];
};

/**
 * Shows the memory-card state's "not enough space" popup, with a Retry button.
 *
 * Callback for the manager's callbackConfirmNoFreeBlocks slot (0x5C), installed by cFEStateMemCard::cFEStateMemCard. Sets popup id 20
 * (+0x19C of cFEStateMemCard_mInstance) and writes the selected device's number and the profile's needed space (the card's
 * SpaceRequired, slot 22, of cBESaveInterface::getSaveProfileSize()) into the localized kT_MEMNoSpaceStartPS2 text; the
 * cBE_getInterface(cBE_getBE(), 5) result is discarded. Opens a two-button popup through getPopup (slot 36), labels
 * button 1 "kT_MEMOVRetry" (setButtonText, slot 26; button 0 keeps its default label) and makes it the default (slot
 * 25). cFEStateMemCard_onPopupEvent handles the answer: button 0 continues (cancel, then cFEStateMemCard::terminateFreeSpaceCheck), button 1 sets the retry flag.
 */
void cFEStateMemCard::callbackConfirmNoFreeBlocks()
{
    unsigned short buf[800];
    sLocal_00187360 loc;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cBE::getBE()->getInterface(5);
    *(int*)((char*)cFEStateMemCard_mInstance_2 + 0x19C) = 20;
    int size = mp->mpMemCard->SpaceRequired(cBESaveInterface::getSaveProfileSize());
    mp->getDeviceNumberString(&loc, mp->mSelectedDevice);
    cFELocale* locale = SSXApp->FELocale;
    unsigned short* fmt = locale->getStringByHash(GetHashValue32("kT_MEMNoSpaceStartPS2"));
    sprintf1(buf, fmt, &loc, size);
    cFEStateMemCard_mInstance_K186C98->getPopup(buf, false, false, 0, false, false);
    cFEStateMemCard_mInstance_86F90->mStatusPopup->setButtonText(SSXApp->FELocale->getStringByHash(GetHashValue32(
            "kT_MEMOVRetry")), 1);
    cFEStateMemCard_mInstance_86F90->mStatusPopup->setDefaultButton(1);
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", updateDone__15cFEStateMemCard);
#ifdef SKIP_ASM
static inline int moviePlaying_K1874E8(void* vvmp)
{
    cMCOverlayManager* vmp = (cMCOverlayManager*)vvmp;
    cMCOverlayManager* mp = (cMCOverlayManager*)vmp;
    int r = 0;
    if (mp->mCurrDeviceStateAck == 0)
        r = mp->mCurrDeviceStateLast != 0;
    return r;
}

/**
 * Finishes the memory-card state's work: chains into the profile read after the settings read, or leaves the screen.
 *
 * The memory-card state's override of vtable slot +0x10C (cFEMemCard::updateDone in the base vtable cFEMemCard_vtbl). Does
 * nothing once the done flag (+0x1AC) is set or while the manager has an unacknowledged card state change
 * (mCurrDeviceStateAck clear and mCurrDeviceStateLast set). When the stage cFEStateMemCard::mStage is 4 (settings file
 * read) and the first card has a profile (bit 0 of +0x238 clear), it returns the manager to device selection
 * (cMCOverlayManager::ReturnToDevSelectScreen) and starts the profile read (cFEStateMemCard::startProfileRead); otherwise cFEStateMemCard::exitScreen
 * leaves the screen.
 */
void cFEStateMemCard::updateDone()
{
    if (mIsDone != 0)
        return;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    if (moviePlaying_K1874E8(mp))
        return;
    if (cFEStateMemCard::mStage == 4 && ((mCard1MissingSavedFileTypeFlags ^ 1) & 1)) {
        mp->ReturnToDevSelectScreen();
        cFEStateMemCard::startProfileRead();
        return;
    }
    exitScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", cFEStateMemCard_onPopupEvent);
#ifdef SKIP_ASM
// FAKEMATCH: `st` is reused as the temporary for the constant 1 stored to +0x1EC (permuter); plain form 99.86%. Byte-identical and behaves like the plain form; landed marked under the 2026-11-14
// ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.







extern "C" void onPopupEvent__10cFEMemCardP8cUIStateUi(void *self, void *a1, int key);
extern "C" void update__17cMCOverlayManager(void *mp);
/**
 * Handles a popup answer on the memory-card state: runs cFEMemCard's handler, then the state's own popups.
 *
 * The memory-card state's override of vtable slot +0x8C. Calls cFEMemCard::onPopupEvent first, then switches on the popup id
 * (+0x19C):
 * - 21: selects device 0 (cMCOverlayManager::selectDevice, cMCOverlayManager::setSelectedDevice) and reads the settings file
 *   (cFEStateMemCard::startSettingsRead) or the profile (cFEStateMemCard::startProfileRead) of the first card as in cFEStateMemCard::terminateFreeSpaceCheck, or leaves the screen
 *   (cFEStateMemCard::exitScreen).
 * - 10 with @p key 0xF (button 0), or 4: leaves the screen (cFEStateMemCard::exitScreen).
 * - 20 (no space): button 0 (0xF) cancels (vtable slot 41), updates the manager (cMCOverlayManager::update) and ends the
 *   free-space check (cFEStateMemCard::terminateFreeSpaceCheck); button 1 (0x10) sets the retry flag (+0x1EC).
 *
 * @param popup  the popup state that sent the event (passed on to cFEMemCard::onPopupEvent)
 * @param key  the popup event: 0xF / 0x10 / 0x11 for buttons 0-2, 0x16 when the popup closes
 */
extern "C" void cFEStateMemCard_onPopupEvent(cFEStateMemCard* self, cUIState* popup, int key)
{
  onPopupEvent__10cFEMemCardP8cUIStateUi(self, popup, key);
  int st = self->mPopupType;
  if (st == 21)
  {
    void *mp = getMCManager__7cSSXApp(SSXApp);
    cMCOverlayManager_selectDevice(mp, 0);
    setSelectedDevice__17cMCOverlayManager(mp);
    int flags = self->mCard1MissingSavedFileTypeFlags;
    if (!(flags & 2))
    {
      startSettingsRead__15cFEStateMemCard();
      return;
    }
    if (!(flags & 1))
    {
      startProfileRead__15cFEStateMemCard();
      return;
    }
    exitScreen__15cFEStateMemCard(self);
    return;
  }
  if ((st == 10) && (key == 0xF))
  {
    exitScreen__15cFEStateMemCard(self);
    return;
  }
  if ((self->mPopupType) == 4)
  {
    exitScreen__15cFEStateMemCard(self);
    return;
  }
  if (((key == 0xF) || (key == 0x10)) && ((self->mPopupType) == 20))
  {
    int cancel = key == 0x10;
    if (!cancel)
    {
      self->cancel();
      update__17cMCOverlayManager(getMCManager__7cSSXApp(SSXApp));
      terminateFreeSpaceCheck__15cFEStateMemCard(self);
    }
    else
    {
      st = 1;
      self->mIsRetryPressed = st;
    }
  }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", displayStatus__15cFEStateMemCard);
#ifdef SKIP_ASM
extern "C" void GetMessage__17cMCOverlayManagerPUsi(void*, unsigned short*, int);


/**
 * Shows the memory-card manager's status message in the screen's "mc messages" text while a load or a card check runs.
 *
 * The memory-card state's override of vtable slot +0xD4 (cFEMemCard::displayStatus in the base vtable). When the
 * manager's mState is a load state (kMCOverlay_LoadStart..LoadDoneWait) or a check state (kMCOverlay_CheckCardsWait,
 * CheckCards, ReadingCard, InitCardsCheck..InitFileCheckDevice), it fetches the message (cMCOverlayManager::GetMessage,
 * 800 chars), word-wraps it into the object (cUIText::setUnicodeStringWrap) and shows it (slot 9 with 1); otherwise it
 * hides the object (slot 9 with 0). The object is used without a null check.
 */
void cFEStateMemCard::displayStatus()
{
    cFEStateMemCard* st = cFEStateMemCard_mInstance_86F90;
    cUIText* obj = (cUIText*)st->mpScreen->getObjectByHashName(GetHashValue32("mc messages"));
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    int managerState = mp->mState;
    if (managerState == kMCOverlay_LoadStart || managerState == kMCOverlay_LoadClosing
        || managerState == kMCOverlay_LoadProgress || managerState == kMCOverlay_LoadDoneWait
        || managerState == kMCOverlay_InitCardsCheck || managerState == kMCOverlay_InitCardsCheckDone
        || managerState == kMCOverlay_InitFileCheck || managerState == kMCOverlay_InitFileCheckWait
        || managerState == kMCOverlay_InitFileCheckDevice || managerState == kMCOverlay_InitFileCheckDone
        || managerState == kMCOverlay_CheckCardsWait || managerState == kMCOverlay_CheckCards
        || managerState == kMCOverlay_ReadingCard) {
        unsigned short buf[800];
        GetMessage__17cMCOverlayManagerPUsi(mp, buf, 800);
        obj->setUnicodeStringWrap(buf);
        obj->setVisible(1);
    } else {
        obj->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", startProfileRead__15cFEStateMemCard);
#ifdef SKIP_ASM
// PORT: callers pass more args than the unit's declarations of these take.
extern "C" void cMCOverlayManager_getFileName_r(void* self, int mode, void* buf, int size) __asm__("getFileName__17cMCOverlayManageriPUsi");
extern "C" void playAnimation__8cUIThingP12cUIAnimationUcUsb(void* obj, void* anim, int a, int b, int c);


/**
 * Starts reading the profile from the memory card (stage 5).
 *
 * Sets the stage cFEStateMemCard::mStage to 5 and the screen state (mState of cFEStateMemCard_mInstance) to 5
 * (loading), the screen's file type (mType) to 0, the manager's read size to cBESaveInterface::getSaveProfileSize()
 * (cMCOverlayManager::readSetSize) and its file type to 1 (cMCOverlayManager::readSetFileType). The profile file slot
 * cFEStateMemCard::mProfileFile goes into the manager's mFileCursor and the screen's mSlot, and the manager moves to
 * InitFileCheckWait (53). mFileName becomes the wildcard "%s-%s*" of the product code
 * (cMCOverlayManager::getProductCode) and the profile file name (cMCOverlayManager::getFileName with type 1). Then
 * cFEMemCard::SetLoadPressed(state, 1), mIsProcessing = 1, and "@loadanim" (from the engine's animation bank) plays on
 * the "exclam" object when both exist. The cBE_getInterface(cBE_getBE(), 5) result is discarded; the stage and mType
 * are stored twice.
 */
void cFEStateMemCard::startProfileRead()
{
    unsigned short name[20];
    unsigned short desc[0x10];
    unsigned short fmt[8];
    int five = 5;
    cFEStateMemCard::mStage = five;
    cFEStateMemCard_mInstance_86F90->mState = five;
    cBE::getBE()->getInterface(5);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEStateMemCard_mInstance_86F90->mType = 0;
    cFEStateMemCard::mStage = five;
    mp->readSetSize(cBESaveInterface::getSaveProfileSize());
    mp->readSetFileType(kMCFileType_Profile);
    cFEStateMemCard* memCardState = cFEStateMemCard_mInstance_86F90;
    int profileFile = cFEStateMemCard::mProfileFile;
    mp->mFileCursor = profileFile;
    memCardState->mSlot = profileFile;
    memCardState->mType = 0;
    mp->SetState(53);
    cMCOverlayManager_getFileName_r(mp, 1, name, 20);
    strcpy3(fmt, "%s-%s*");
    cMCOverlayManager::getProductCode((char*)desc, 0x10);
    sprintf1(cFEStateMemCard_mInstance_86F90->mFileName, fmt, desc, name);
    ((cFEMemCard*)cFEStateMemCard_mInstance_2)->SetLoadPressed(true);
    cFEStateMemCard* st = cFEStateMemCard_mInstance_86F90;
    st->mIsProcessing = 1;
    void* obj = st->mpScreen->getObjectByHashName(GetHashValue32("exclam"));
    if (obj) {
        cUIAnimationBank* bank = &cFEStateMemCard_mInstance_86F90->mpEngine->mAnimBank;
        void* anim = bank->getAnimationByHashName(GetHashValue32("@loadanim"));
        if (anim)
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, 9, 0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", startSettingsRead__15cFEStateMemCard);
#ifdef SKIP_ASM
/**
 * Starts reading the settings file from the memory card (stage 4).
 *
 * Sets the stage cFEStateMemCard::mStage to 4, the screen state (mState of cFEStateMemCard_mInstance) to 5 (loading),
 * the screen's file type (mType) to 2 and its mSlot to 0, the manager's read size to the save-game size
 * (cBESaveInterface::getSaveGameSize, cMCOverlayManager::readSetSize) and its file type to 2
 * (cMCOverlayManager::readSetFileType), and moves the manager to InitFileCheckWait (53, SetState). Plays "@loadanim" on
 * the "exclam" object when both exist, then cFEMemCard::SetLoadPressed(state, 1) and mIsProcessing = 1. The
 * cBE_getInterface(cBE_getBE(), 5) result is discarded.
 */
void cFEStateMemCard::startSettingsRead()
{
    int two = 2;
    cFEStateMemCard::mStage = 4;
    cFEStateMemCard_mInstance_86F90->mState = 5;
    cBE::getBE()->getInterface(5);
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cFEStateMemCard* memCardState = cFEStateMemCard_mInstance_86F90;
    memCardState->mType = two;
    memCardState->mSlot = 0;
    mp->readSetSize(cBESaveInterface::getSaveGameSize());
    mp->readSetFileType(kMCFileType_Settings);
    mp->SetState(53);
    cFEStateMemCard* st = cFEStateMemCard_mInstance_86F90;
    st->mType = two;
    void* obj = st->mpScreen->getObjectByHashName(GetHashValue32("exclam"));
    if (obj) {
        cUIAnimationBank* bank = &cFEStateMemCard_mInstance_86F90->mpEngine->mAnimBank;
        void* anim = bank->getAnimationByHashName(GetHashValue32("@loadanim"));
        if (anim)
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, 9, 0, 0);
    }
    ((cFEMemCard*)cFEStateMemCard_mInstance_2)->SetLoadPressed(true);
    cFEStateMemCard_mInstance_86F90->mIsProcessing = 1;
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", updateFreeSpaceCheckState__15cFEStateMemCard);
#ifdef SKIP_ASM
// The missing-file bits of mMissingSavedFileTypeFlags (names ours: each bit is cleared when the card holds files of
// the type just read: stage 0 kMCFileType_Settings, stage 1 kMCFileType_Profile, stage 2 kMCFileType_Replay).
struct sMcFlags_87A38 {
    unsigned profileMissing : 1;    // name ours: cleared after the kMCFileType_Profile read
    unsigned settingsMissing : 1;   // name ours: cleared after the kMCFileType_Settings read
    unsigned replayMissing : 1;     // name ours: cleared after the kMCFileType_Replay read
    unsigned rest : 29;
};

/**
 * Advances the memory-card state's free-space check by one file type.
 *
 * Sets the stage cFEStateMemCard::mStage to 3 when cMCOverlayManager::hasCardStatusCriticalError reports an error, then
 * switches on it; "present" means the card's GetNumFiles (slot 13) is not 0:
 * - 0: settings file present clears bit 1 of the missing-file flags (+0x22C); file type 1 is next (cMCOverlayManager::readSetFileType), the
 *   manager goes to InitFileCheck (51), stage 1, screen file type (+0x1BC) 0.
 * - 1: profile present clears bit 0; on device 0 the profile file slot cFEStateMemCard::mProfileFile becomes the
 * card's GetLastSavedFile
 *   (slot 17; 0 when it returns -1); file type 0 is next, InitFileCheck (51), stage 2, screen file type 1.
 * - 2: file type 0 present clears bit 2; stage 3, then as 3.
 * - 3: on device 0 the flags are copied into +0x238 (the first card's flags); +0x234 is cleared.
 *
 */
void cFEStateMemCard::updateFreeSpaceCheckState()
{
    cFEStateMemCard* self = this;
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    cMemCard* card = mp->mpMemCard;
    if (mp->hasCardStatusCriticalError())
        cFEStateMemCard::mStage = 3;
    switch (cFEStateMemCard::mStage) {
    case 0:
        if (card->GetNumFiles())
            (*(sMcFlags_87A38*)&self->mMissingSavedFileTypeFlags).settingsMissing = 0;
        mp->readSetFileType(kMCFileType_Profile);
        mp->SetState(kMCOverlay_InitFileCheck);
        cFEStateMemCard::mStage++;
        self->mType = 0;
        break;
    case 1:
        if (card->GetNumFiles())
            (*(sMcFlags_87A38*)&self->mMissingSavedFileTypeFlags).profileMissing = 0;
        if (mp->mSelectedDevice == 0) {
            int lastSavedFile = mp->mpMemCard->GetLastSavedFile();
            cFEStateMemCard::mProfileFile = lastSavedFile;
            if (lastSavedFile == -1)
                cFEStateMemCard::mProfileFile = 0;
        }
        mp->readSetFileType(kMCFileType_Replay);
        mp->SetState(kMCOverlay_InitFileCheck);
        cFEStateMemCard::mStage++;
        self->mType = 1;
        break;
    case 2:
        if (card->GetNumFiles())
            (*(sMcFlags_87A38*)&self->mMissingSavedFileTypeFlags).replayMissing = 0;
        cFEStateMemCard::mStage++;
    case 3:
        if (mp->mSelectedDevice == 0)
            *(sMcFlags_87A38*)&self->mCard1MissingSavedFileTypeFlags = *(sMcFlags_87A38*)&self->mMissingSavedFileTypeFlags;
        self->mFreespaceCheckDone = 0;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatememcard", onInputBegin__15cFEStateMemCardP8cUIInput);
#ifdef SKIP_ASM
/**
 * Leaves controller input to the memory-card state's screens.
 *
 * The base UI update cUIState::onUpdate() hands the input on to the state's screens when this returns 0.
 *
 * @return always 0 (input not consumed)
 */
bool cFEStateMemCard::onInputBegin(cUIInput*)
{
    return false;
}
#endif
