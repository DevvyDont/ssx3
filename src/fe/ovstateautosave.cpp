#include "common.h"
#include "fe/ovstate.h"
#include "fe/keyboardpopup.h"
#include "movie/mcoverlaymanager.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "fe/ovstateprofile.h"
#include "fe/ovstateautosave.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "ui/uimenu.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/festatetitle.h"
#include "main/game.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/festatelodge.h"

//100%
INCLUDE_ASM("fe/ovstateautosave", __17cOVState_AUTOSAVEP9cUIEnginei);
#ifdef SKIP_ASM
/**
 * Constructs the autosave overlay.
 *
 * Runs cFEMemCard::cFEMemCard (the memory card screen base, type 0), installs cOVState_AUTOSAVE_vtbl, sets the state id
 * (+0xC) to 0x25 and +0x208 to 1, stores @p iParent at +0x22C and clears +0x1C4 and +0x230.
 *
 * @param pEngine  the UI engine
 * @param iParent  the overlay to return to (On Tour iParent)
 */
cOVState_AUTOSAVE::cOVState_AUTOSAVE(cUIEngine* pEngine, int iParent) : cFEMemCard(pEngine, 0)
{
    mHashName = 37;
    mAutoSaveOn = 1;
    mParentScreen = iParent;
    mSlot = 0;
    mLastProcessState = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", onCreateScreen__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
/**
 * Creates the autosave overlay screen ("122Autosave") and runs the common overlay set-up.
 */
void cOVState_AUTOSAVE::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("122Autosave"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", onUpdate__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
/**
 * Per-frame update of the autosave overlay: starts the save and watches the memory card while it runs.
 *
 * In state kCHECKING (mState, +0x1C0) with nothing in progress (mIsProcessing, +0x1A8) it starts the save on the
 * memory-card overlay manager (cMCOverlayManager::writeSetFileType(pMC, 1, 0)), sets mIsProcessing, mIsSavePressed
 * (+0x1DC) and mIsOverwriteOK (+0x1F0) and moves to state kSAVING. In state kSAVING, if the selected card is no longer
 * plugged in, valid and formatted, it clears mIsSavePressed, sets mIsCancelPressed (+0x1E4), clears mIsProcessing and
 * moves to state kDONE. It always finishes with the memory-card base update cFEMemCard::onUpdate.
 */
// cOVState_AUTOSAVE::onUpdate (On Tour name); cFEMemCard fields: 0x1A8 mIsProcessing, 0x1C0 mState,
// 0x1DC mIsSavePressed, 0x1E4 mIsCancelPressed, 0x1F0 mIsOverwriteOK.
void cOVState_AUTOSAVE::onUpdate()
{
    cMCOverlayManager* pMC = (cMCOverlayManager*)SSXApp->getMCManager();
    if (mState == cFEMemCard::kCHECKING && !mIsProcessing) {
        pMC->writeSetFileType(kMCFileType_Profile, 0);
        mIsProcessing = 1;
        mIsSavePressed = 1;
        mIsOverwriteOK = 1;
        mState = cFEMemCard::kSAVING;
    } else if (mState == cFEMemCard::kSAVING) {
        if (!pMC->mDevices[pMC->mSelectedDevice].bPluggedIn || !pMC->mDevices[pMC->mSelectedDevice].bValid
            || !pMC->mDevices[pMC->mSelectedDevice].bFormatted) {
            mIsSavePressed = 0;
            mIsCancelPressed = 1;
            mIsProcessing = 0;
            mState = cFEMemCard::kDONE;
        }
    }
    cFEMemCard::onUpdate();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", onInputBegin__17cOVState_AUTOSAVEP8cUIInput);
#ifdef SKIP_ASM
/**
 * Leaves controller input to the autosave overlay's screens.
 *
 * The base UI update cUIState::onUpdate() hands the input on to the state's screens when this returns false.
 *
 * @return always false (input not consumed)
 */
bool cOVState_AUTOSAVE::onInputBegin(cUIInput*)
{
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", displayStatus__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
extern "C" void displayOn__17cOVState_AUTOSAVE(cOVState_AUTOSAVE* self);

/**
 * Shows the autosave indicator while a memory card operation is running.
 *
 * Calls displayOn when the memory card state (+0x1C0) is neither 0 nor 6, else hides "autosave_text" (virtual
 * slot 9).
 */
void cOVState_AUTOSAVE::displayStatus()
{
    int status = mState;
    if (status != cFEMemCard::kSTART && status != cFEMemCard::kDONE) {
        displayOn();
    } else {
        cUIThing* autosaveText = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("autosave_text"));
        autosaveText->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", displayOn__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
extern "C" void playAnimation__8cUIThingP12cUIAnimationUcUsb(void* obj, void* anim, int a2, int a3, int a4);
struct cUIText;


/**
 * Updates the autosave icon and text when the processing flag changes.
 *
 * Compares the processing flag (mIsProcessing) with its last shown value (mLastProcessState). While processing, with
 * cMCOverlayManager::isManagerDone(memory card manager) 0 and state not 6, it pulses "exclam" ("@pulsingicon") and
 * shows kT_MEMAutosaving; otherwise it stops the animation and hides the text.
 */
void cOVState_AUTOSAVE::displayOn()
{
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    int processState = mIsProcessing;
    if (processState == mLastProcessState) {
        return;
    }
    mLastProcessState = processState;
    cUIThing* obj = mpScreen->getObjectByHashName(GetHashValue32("exclam"));
    if (obj == 0) {
        return;
    }
    if (mIsProcessing != 0 && mp->isManagerDone() == 0 && mState != kDONE) {
        cUIAnimationBank* bank = &mpEngine->mAnimBank;
        void* anim = bank->getAnimationByHashName(GetHashValue32("@pulsingicon"));
        if (anim != 0) {
            playAnimation__8cUIThingP12cUIAnimationUcUsb(obj, anim, 9, 0, 0);
        }
        cUIText* autosaveText = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32("autosave_text"));
        autosaveText->setVisible(1);
        autosaveText->setUnicodeStringByID(GetHashValue32("kT_MEMAutosaving"));
    } else {
        obj->deleteAnimation();
        mpScreen->getObjectByHashName(GetHashValue32("autosave_text"))->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", updateDone__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
/**
 * Leaves the autosave overlay once its memory-card work is done: pops the UI state stack the first time.
 *
 * When +0x1AC (On Tour mIsDone) is clear, calls cUIStateStack_popToStateInclusive (On Tour cUIStateStack::popToStateInclusive) on
 * mpEngine's state stack (+0x18); then sets +0x1AC. It is the updateDone slot (+0x10C) of cOVState_AUTOSAVE_vtbl.
 */
void cOVState_AUTOSAVE::updateDone()
{
    if (mIsDone == 0) {
        cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateautosave", onDestroyScreen__17cOVState_AUTOSAVE);
#ifdef SKIP_ASM
/**
 * Tears down the autosave overlay and moves on to where the save was started from.
 *
 * After cFEMemCard::onDestroyScreen (the shared memory card teardown) it switches on +0x22C (the constructor's parent
 * code): 1 exits the game, 6 pushes cFEStateTitle, 7 pushes cFEStateLodge, 0 sets up a new race (game mode 4,
 * event 0xC, the last hub into newRace.iLocationIdx, cBENewRaceInterface::bIsBamLocation = 1) and makes
 * cPreGameLoadScreen the next module.
 */
void cOVState_AUTOSAVE::onDestroyScreen()
{
    cFEMemCard::onDestroyScreen();
    int parentScreen = mParentScreen;
    if (parentScreen == 1) {
        SSXApp->Game->exit(0);
    } else if (parentScreen == 6) {
        void* nextState = ((cFEStateTitle*)cMemMan_alloc(76, "cFEStateTitle", 0, 0))->cFEStateTitle1(mpEngine);
        mpEngine->mStateStack.push((cUIState*)nextState);
    } else if (parentScreen == 7) {
        void* nextState = new ("cFEStateLodge", 0, 0) cFEStateLodge(mpEngine);
        mpEngine->mStateStack.push((cUIState*)nextState);
    } else if (parentScreen == 0) {
        cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        race->setGameMode(4);
        race->setGameEvent(0xC);
        cBENewRaceInterface_newRace.iLocationIdx = player->getLastHub(0);
        cBENewRaceInterface::bIsBamLocation = 1;
        race->submit();
        SSXApp->setNextModule(new ("cPreGameLoadScreen", 0x100, 0) cPreGameLoadScreen);
    }
}
#endif
