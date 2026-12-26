#include "common.h"
#include "ui/uithing.h"
#include "be/beintoption.h"
#include "ui/uiengine.h"
#include "ui/uiscrollbar.h"
#include "ui/uitext.h"
#include "ui/uiscreen.h"
#include "fe/keyboardpopup.h"
#include "fe/ovstate.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "fe/hudradar.h"
#include "fe/ovstatetrophy.h"
#include "be/beintnetwork.h"
#include "fe/ovstateprofile.h"
#include "render/ps2graphicsman.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/messagecenter.h"
#include "libc.h"
#include "ui/uistatestack.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstateautosave.h"
#include "main/loadscreens.h"
#include "util/locale.h"
#include "ui/uimenu.h"
#include "fe/festatetitle.h"
#include "bx/memory.h"
#include "fe/ovstatemanager.h"
#include "main/all_in_one_main.h"
#include "util/bxps2memcard.h"
#include "fe/festatelodge.h"

//100%
INCLUDE_ASM("fe/ovstateprofile", __16cOVState_PROFILEP9cUIEngineUci);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Constructs the in-game profile (load/save) overlay for the controller that opened it.
 *
 * Runs cFEMemCard::cFEMemCard (the memory card screen base, type 0), sets the state id (+0xC) to 0x24, installs
 * cOVState_PROFILE_vtbl, stores @p parentOverlay (the overlay to return to) at +0x278 and clears +0x1CC, +0x22C and +0x230.
 * Then turns @p ucActiveControl into a controller index and stores at +0x1CC which player (one, or two in a two-player race)
 * uses that controller (cBENewPlayerInterface::getPlayerCtrlID).
 *
 * Likely bug (also in On Tour): the loop shifts @p ucActiveControl right by the loop counter each pass (1, then 2 more, ...)
 * instead of by 1, so bits 0 and 1 give controllers 0 and 1 but bit 2 gives 1 and bit 3 gives 2.
 *
 * @param pEngine  the UI engine
 * @param ucActiveControl  bit mask of the active controller (On Tour ucActiveControl)
 * @param parentOverlay  the overlay to return to (On Tour ov, kept in mParentOV)
 */
cOVState_PROFILE::cOVState_PROFILE(cUIEngine* pEngine, unsigned char ucActiveControl, int parentOverlay)
    : cFEMemCard(pEngine, 0)
{
    int idx = 0;
    mHashName = 36;
    mParentOV = parentOverlay;
    mPlayerIdx = 0;
    mIsOn = 0;
    mIsHidden = 0;
    int i;
    for (i = 1; i < 9; i++) {
        ucActiveControl >>= i;
        if (ucActiveControl == 0) {
            idx = i - 1;
            break;
        }
    }
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(0);
    int lim = 1;
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER) lim = 2;
    for (int n = 0; n < lim; n++) {
        if (iface->getPlayerCtrlID(n) == idx) {
            mPlayerIdx = n;
            break;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", onCreateScreen__16cOVState_PROFILE);
#ifdef SKIP_ASM
extern "C" void initGeneral__16cOVState_PROFILE(cOVState_PROFILE* self);

/**
 * Creates the in-game profile save overlay screen ("121Profilesave_pda").
 *
 * Adds the PDA template, numbers the slots (initGeneral) and runs cOVState::onCreateScreen.
 */
void cOVState_PROFILE::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("121Profilesave_pda"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVStateManager_addPDATemplate();
    initGeneral();
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", displayStatus__16cOVState_PROFILE);
#ifdef SKIP_ASM
extern "C" void displayOn__16cOVState_PROFILE(cOVState_PROFILE* self);
extern "C" void displayOff__16cOVState_PROFILE(cOVState_PROFILE* self);

/**
 * Refreshes the profile overlay's memory-card display: the file list when the screen is in display state kDISPLAY_ON,
 * the empty layout otherwise.
 *
 * When the card state +0x1C0 (On Tour mState) is nonzero it first sets +0x22C, the flag that lets cOVState_PROFILE::hideActionButtons show
 * the action buttons. Display state +0x214 (On Tour mScreenStatus, set by cFEMemCard::triggerDisplayState) 3 runs
 * cOVState_PROFILE::displayOn, any other cOVState_PROFILE::displayOff. It is the displayStatus slot (+0xD4) of cOVState_PROFILE_vtbl.
 */
void cOVState_PROFILE::displayStatus()
{
    if (mState != 0) {
        mIsOn = 1;
    }
    if (mScreenStatus == cFEMemCard::kDISPLAY_ON) {
        displayOn();
    } else {
        displayOff();
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", displayOff__16cOVState_PROFILE);
#ifdef SKIP_ASM
/**
 * Shows the profile overlay's empty layout, or switches to the file list as soon as a card is in.
 *
 * When cFEMemCard::displayFileOK (virtual slot 42) allows the file display and the memory card (mpMemCard of
 * cSSXApp::getMCManager, IsAvailable1, slot 53) says the card is present, moves to display state 3 through
 * cFEMemCard::triggerDisplayState (virtual slot 35) and runs cOVState_PROFILE::displayOn. Otherwise resets the six
 * profile buttons "player1" ... "player6" of mpScreen: setUseStaticColour(0) (slot 25) and setStatic(1) (slot 8).
 *
 */
void cOVState_PROFILE::displayOff()
{
    if (displayFileOK() != 0) {
        if (((cMCOverlayManager*)SSXApp->getMCManager())->mpMemCard->IsAvailable1() != 0) {
            triggerDisplayState(3);
            displayOn();
            return;
        }
    }
    for (int i = 1; i < 7; i++) {
        char buf[64];
        sprintf(buf, "player%d", i);
        cUIText* playerButton = (cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf));
        playerButton->setUseStaticColour(0);
        playerButton->setStatic(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", displayOn__16cOVState_PROFILE);
#ifdef SKIP_ASM
extern "C" void GetDeviceDisplayString__17cMCOverlayManageriPUsi(void* mp, int dev, unsigned short* buf, int len);


static inline cUIText* getObj_1380(cOVState_PROFILE* self, char* name)
{
    return (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Shows the profile overlay's file list for the selected memory card: the card's name, the six profile slots and the
 * device arrows.
 *
 * With the memory-card manager (cSSXApp::getMCManager) mp: when cFEMemCard::displayFileOK (virtual slot 42) allows the file display
 * but the card (mpMemCard slot 53) is missing, it shows the no-card message (cFEMemCard::callbackDisplayNoCards, the front end's
 * callbackDisplayNoCards) and falls back to cOVState_PROFILE::displayOff; otherwise it switches to display state 3
 * (cFEMemCard::triggerDisplayState, virtual slot 35) if not there yet. Then, still allowed: writes the device name of
 * mSelectedDevice (cMCOverlayManager::GetDeviceDisplayString) into "Memory card text", stores mSelectedDevice in
 * mLastSelectedDevice, runs cFEMemCard::setMenuHighlight (slot 43), colours "1percentage" with gStaticColour,
 * fills it from card slot 64 and hides it (slot 9). Each "player%d" button 1-6 gets the name of card file i - 1 (card
 * slot 14, through the 16-bit buffer mTitle), and its state from the card: when slots 67 and 66 both say no for that
 * file and slot 55 says yes, the first such button is made selectable (setStatic(0), slot 8) and later ones static
 * and greyed (setUseStaticColour(1), slot 25, and setStatic(1)); otherwise, when slot 54 accepts mSelectedDevice, a
 * button is static and greyed exactly when slot 66 says yes for its file (else selectable and normally coloured); with
 * no usable device every button is static and greyed. Finally
 * "arrowleft" / "arrowright" are shown only when cFEMemCard::checkNextAvailableDevice finds a device in that direction.
 *
 * @param profileState  the profile overlay state (this)
 */
// Refreshes the memory-card profile list: device name, then the six profile slots and the arrow hints.
void cOVState_PROFILE::displayOn()
{
    cOVState_PROFILE* self = this;
    unsigned short buf[800];
    char name[0x40];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    if (self->displayFileOK()) {
        if (!mp->mpMemCard->IsAvailable1()) {
            cFEMemCard::callbackDisplayNoCards();
            self->displayOff();
            return;
        }
        if (self->mScreenStatus != cFEMemCard::kDISPLAY_ON)
            self->triggerDisplayState(3);
    }
    if (self->displayFileOK()) {
        GetDeviceDisplayString__17cMCOverlayManageriPUsi(mp, mp->mSelectedDevice, buf, 800);
        int first = 0;
        getObj_1380(self, "Memory card text")->setUnicodeStringWrap(buf);
        self->mLastSelectedDevice = mp->mSelectedDevice;
        self->setMenuHighlight();
        cUIText* textWidget = getObj_1380(self, "1percentage");
        textWidget->mStaticColour = gStaticColour;
        mp->mpMemCard->GetStatus(buf);
        textWidget->setUnicodeString(buf);
        textWidget->setVisible(0);
        for (int i = 1; i < 7; i++) {
            sprintf(name, "player%d", i);
            textWidget = getObj_1380(self, name);
            mp->mpMemCard->GetTitleString(i - 1, self->mTitle);
            textWidget->setUnicodeString(self->mTitle);
            if (!mp->mpMemCard->HasFileName(i - 1) && !mp->mpMemCard->IsFileSlotDisabled(i - 1)
                && mp->mpMemCard->IsFormatted()) {
                if (!first) {
                    first = 1;
                    textWidget->setStatic(0);
                } else {
                    textWidget->setUseStaticColour(1);
                    textWidget->setStatic(1);
                }
            } else if (mp->mpMemCard->IsActionable(mp->mSelectedDevice)) {
                if (mp->mpMemCard->IsFileSlotDisabled(i - 1)) {
                    textWidget->setStatic(1);
                    textWidget->setUseStaticColour(1);
                } else {
                    textWidget->setStatic(0);
                    textWidget->setUseStaticColour(0);
                }
            } else {
                textWidget->setUseStaticColour(1);
                textWidget->setStatic(1);
            }
        }
        if (self->checkNextAvailableDevice(mp, mp->mSelectedDevice, true) == cFEMemCard::kNoNextDevice)
            getObj_1380(self, "arrowleft")->setVisible(0);
        else
            getObj_1380(self, "arrowleft")->setVisible(1);
        if (self->checkNextAvailableDevice(mp, mp->mSelectedDevice, false) == cFEMemCard::kNoNextDevice)
            getObj_1380(self, "arrowright")->setVisible(0);
        else
            getObj_1380(self, "arrowright")->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", hideActionButtons__16cOVState_PROFILEb);
#ifdef SKIP_ASM
/**
 * Hides or shows the profile overlay's action buttons ("ps2x_b", "x_save", "delete text", "ps2sq_b"), skipping the work
 * when nothing changes.
 *
 * The buttons stay hidden while mIsOn is clear; once it is set (cOVState_PROFILE::displayStatus sets it when the card
 * state mState is nonzero), @p show decides. The new hidden state is compared with the one cached in mIsHidden; on a
 * change every button
 * gets setVisible(!hidden) (slot 9; the two button icons are null-checked, the texts are not) and the cache is updated.
 * It is the hideActionButtons slot (+0x12C) of cOVState_PROFILE_vtbl.
 *
 * @param show  nonzero hides the buttons (On Tour bHide): despite its name a true value means hidden
 */
void cOVState_PROFILE::hideActionButtons(bool show)
{
    bool on = true;
    if (mIsOn != 0) {
        on = show;
    }
    if (mIsHidden != on) {
        int off = !on;
        cUIThing* xButton = mpScreen->getObjectByHashName(GetHashValue32("ps2x"));
        if (xButton != 0) {
            xButton->setVisible(off);
        }
        mpScreen->getObjectByHashName(GetHashValue32("x_save"))->setVisible(off);
        mpScreen->getObjectByHashName(GetHashValue32("delete text"))->setVisible(off);
        cUIThing* squareButton = mpScreen->getObjectByHashName(GetHashValue32("ps2sq"));
        if (squareButton != 0) {
            squareButton->setVisible(off);
        }
        mIsHidden = on;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", hideDeleteButton__16cOVState_PROFILEb);
#ifdef SKIP_ASM
/**
 * Hides or shows the profile overlay's delete button ("delete text" and "ps2sq_b") and records whether delete is
 * available.
 *
 * Both widgets get setVisible(!@p on) (slot 9, not null-checked) and mDeleteButtonActive becomes !@p on. It is the
 * hideDeleteButton slot (+0x134) of cOVState_PROFILE_vtbl.
 *
 * @param on  nonzero hides the button (On Tour bHide)
 */
void cOVState_PROFILE::hideDeleteButton(bool on)
{
    mpScreen->getObjectByHashName(GetHashValue32("delete text"))->setVisible(!on);
    mpScreen->getObjectByHashName(GetHashValue32("ps2sq"))->setVisible(!on);
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", hideMainButton__16cOVState_PROFILEbT1);
#ifdef SKIP_ASM
/**
 * Hides or shows the profile overlay's main (save) button ("ps2x_b" and "x_save") and records whether it is available.
 *
 * "x_save" and the X icon get setVisible(!@p on) (slot 9; neither is null-checked) and mMainButtonActive becomes
 * !@p on. @p loadBlocked is not used. It is the hideMainButton slot (+0x13C) of
 * cOVState_PROFILE_vtbl.
 *
 * @param loadBlocked  unused (On Tour bLoadHide)
 * @param on  nonzero hides the button (On Tour bSaveHide)
 */
void cOVState_PROFILE::hideMainButton(bool loadBlocked, bool on)
{
    cUIThing* xButton = mpScreen->getObjectByHashName(GetHashValue32("ps2x"));
    mpScreen->getObjectByHashName(GetHashValue32("x_save"))->setVisible(!on);
    mMainButtonActive = !on;
    xButton->setVisible(!on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", updateDone__16cOVState_PROFILE);
#ifdef SKIP_ASM
/**
 * Leaves the profile overlay once its memory-card work is done: quits the game when it was opened for kOVSTATE_QUIT,
 * otherwise pops the UI state stack.
 *
 * Runs only the first time (+0x1AC, On Tour mIsDone, clear): when +0x278 (the constructor's last argument, On Tour
 * tOVStateEnum ov) is kOVSTATE_QUIT it calls cGame_exit(SSXApp->Game, 0), else cUIStateStack_popToStateInclusive (On
 * Tour cUIStateStack::popToStateInclusive) on mpEngine's state stack (+0x18). Then sets +0x1AC. It is the updateDone
 * slot (+0x10C) of cOVState_PROFILE_vtbl.
 */
void cOVState_PROFILE::updateDone()
{
    if (mIsDone == 0) {
        if (mParentOV == kOVSTATE_QUIT) {
            SSXApp->Game->exit(0);
        } else {
            cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
        }
    }
    mIsDone = 1;
}
#endif


//100%
INCLUDE_ASM("fe/ovstateprofile", onDestroyScreen__16cOVState_PROFILE);
#ifdef SKIP_ASM
/**
 * Destroys the profile overlay's screens: runs the shared profile screen teardown, then clears the word at
 * +0x1A4.
 *
 * The teardown, cFEMemCard::onDestroyScreen(), calls helpers of back-end interface 5, runs three memory card manager calls
 * when its word at +0x434 is set, and frees the buffer at +0x1D4 when one is held.
 */
void cOVState_PROFILE::onDestroyScreen()
{
    cFEMemCard::onDestroyScreen();
    mpKeyboard = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", onWidgetMenu__16cOVState_PROFILEP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Profile overlay's menu-event filter: kONNEXT and kONOPTION get 0x100 when the selected memory card is not usable,
 * kONMISC always 0x100, everything else 0x101.
 *
 * Usability is the manager's mpMemCard->IsActionable(mSelectedDevice) (slot 54). It is the onWidgetMenu slot (+0xA4) of
 * cOVState_PROFILE_vtbl.
 *
 * @param menu  the menu (unused)
 * @param key  the menu event
 * @return 0x100 or 0x101 as above
 */
int cOVState_PROFILE::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
{
    cMCOverlayManager* mgr = (cMCOverlayManager*)SSXApp->getMCManager();
    switch (key) {
    case cUIMenu::kONNEXT:
    case cUIMenu::kONOPTION:
        if (mgr->mpMemCard->IsActionable(mgr->mSelectedDevice) == 0) return 0x100;
        break;
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", onWidgetEvent__16cOVState_PROFILEP8cUIThingUi);
#ifdef SKIP_ASM
extern "C" void SetAction__17cMCOverlayManager23tMCOverlayManagerAction(void* mp, int a1);

// The localised string for @p key: FELocale's getStringByHash (slot 4) by hand, its slot read before the key is hashed.
static inline unsigned short* GetText_K211BC8(char* key)
{
    cFELocale* db = SSXApp->FELocale;
    return db->getStringByHash(GetHashValue32(key));
}

/**
 * Handles the profile overlay's widget events: picking a profile slot, naming it on the on-screen keyboard, loading it,
 * and backing out.
 *
 * kONKEYBOARDEND (the keyboard finished): widens the typed name (mszEditString of the keyboard mpKeyboard) into the
 * manager's mNewFileName, gives the profile mPlayerIdx that name through cBENewPlayerInterface::setPlayerName on the
 * player interface (back-end interface 1), or, for an empty name, the localised "kT_MEMPlayerName" format with the
 * profile number; then calls the interface's submit, starts the save with
 * cMCOverlayManager::writeSetFileType(manager, 1, profile), and sets mIsProcessing, mIsSavePressed and the card state
 * mState = kSAVING.
 *
 * kONNEXT (select) on an item, when not processing and in display state kDISPLAY_ON (mScreenStatus): the item's misc
 * data becomes both mSlot and the manager's mFileCursor. In card state kCHECKING it opens the name keyboard: on first
 * use builds a cKeyboardPopup ("Keyboard", 1092 bytes) for mpEngine with the state's controller mask, id 55, at most 8
 * and at least 1 character, and a set of keys switched off through cKeyboardPopup::setIncludeKey; then sets its prompt
 * to the localised "kT_KEYUserName", its text to the profile's current name (cBENewPlayerInterface::getPlayerName) and
 * pushes it as a popup; mProcessingKeyboard is set and mPopupType cleared.
 *
 * kONPREV (back), unless processing or already in card state kDONE: sets mIsCancelPressed, puts the manager in state
 * kMCOverlay_Idle through its SetState (slot 1) when the card state is kSTART, kCHECKING or kSKIP, and sets card state
 * kDONE. kONOPTION, under the same condition and when mpMemCard slot 54 accepts mSelectedDevice: takes the item's slot
 * like kONNEXT and, in card state kCHECKING when slot 67 accepts that slot, sets processing, card state kDELETING,
 * cMCOverlayManager::SetAction(manager, 0) and manager state kMCOverlay_DeleteConfirm. kONKEYBOARDCANCEL and others do
 * nothing.
 *
 * @param item  the widget; its misc data (mMiscData) is the profile slot
 * @param event  the widget event: 5, 6, 7, 13 or 14
 */
// Profile screen: handles menu events (5 = name picked, 6 = back, 7 = slot chosen, 13 = name entered).
void cOVState_PROFILE::onWidgetEvent(cUIThing* item, unsigned int event)
{
    cOVState_PROFILE* self = this;
    switch (event) {
    case cUIState::kONKEYBOARDEND: {
        char buf[0x70];
        char fmt[0x70];
        char* name = self->mpKeyboard->mszEditString;
        strcpy3(((cMCOverlayManager*)SSXApp->getMCManager())->mNewFileName, name);
        cBENewPlayerInterface* player = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        if ((int)strlen(name) != 0) {
            player->setPlayerName(self->mPlayerIdx, name);
        } else {
            strcpy2(fmt, GetText_K211BC8("kT_MEMPlayerName"));
            sprintf(buf, fmt, self->mPlayerIdx + 1);
            player->setPlayerName(self->mPlayerIdx, buf);
        }
        player->submit();
        ((cMCOverlayManager*)SSXApp->getMCManager())->writeSetFileType(kMCFileType_Profile, self->mPlayerIdx);
        self->mIsProcessing = 1;
        self->mIsSavePressed = 1;
        self->mState = cFEMemCard::kSAVING;
        break;
    }
    case cUIState::kONNEXT: {
        if (((char*)item) == 0) break;
        if (self->mIsProcessing != 0) break;
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        if (self->mScreenStatus != cFEMemCard::kDISPLAY_ON) break;
        mp->mFileCursor = self->mSlot = item->mMiscData;
        if (self->mState == cFEMemCard::kCHECKING) {
            if (self->mpKeyboard == 0) {
                cKeyboardPopup* kb = new ("Keyboard", 0x100, 0)
                    cKeyboardPopup(self->mpEngine, this, 0, self->mCtrlBits);
                self->mpKeyboard = kb;
                kb->miCurrentKey = 55;
                self->mpKeyboard->setMaxCharacters(8);
                self->mpKeyboard->setIncludeKey(75, 1, eKeyStateType_Both);
                self->mpKeyboard->mbDisableForFirst = 1;
                self->mpKeyboard->setDisableShiftNumbers(1);
                self->mpKeyboard->setIncludeKey(0xE, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(39, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(40, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(52, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(26, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(25, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(53, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(0x40, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(65, 0, eKeyStateType_Both);
                self->mpKeyboard->setIncludeKey(66, 0, eKeyStateType_Both);
                self->mpKeyboard->setMinCharacters(1);
            }
            self->mpKeyboard->setStatic(GetText_K211BC8("kT_KEYUserName"));
            self->mpKeyboard->mbClearOnFirst = 1;
            self->mpKeyboard->setInputText(
                    ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerName(self->mPlayerIdx));
            self->mpScreen->mpState->mpEngine->mStateStack.pushPopup(self->mpKeyboard);
            self->mProcessingKeyboard = 1;
            self->mPopupType = 0;
        }
        break;
    }
    case cUIState::kONPREV: {
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        if (self->mIsProcessing != true) {
            int st = self->mState;
            if (st != cFEMemCard::kDONE) {
                self->mIsCancelPressed = 1;
                if (st == cFEMemCard::kSTART || st == cFEMemCard::kSKIP || st == cFEMemCard::kCHECKING) {
                    mp->SetState(kMCOverlay_Idle);
                }
                self->mState = cFEMemCard::kDONE;
            }
        }
        break;
    }
    case cUIState::kONOPTION:
        if (self->mIsProcessing != true && self->mState != cFEMemCard::kDONE) {
            cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
            if (mp->mpMemCard->IsActionable(mp->mSelectedDevice) != 0) {
                mp->mFileCursor = self->mSlot = item->mMiscData;
                if (self->mState == cFEMemCard::kCHECKING) {
                    if (mp->mpMemCard->HasFileName(self->mSlot) != 0) {
                        self->mIsProcessing = 1;
                        self->mState = cFEMemCard::kDELETING;
                        SetAction__17cMCOverlayManager23tMCOverlayManagerAction(mp, 0);
                        mp->SetState(kMCOverlay_DeleteConfirm);
                    }
                }
            }
        }
        break;
    case cUIState::kONKEYBOARDCANCEL:
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstateprofile", initGeneral__16cOVState_PROFILE);
#ifdef SKIP_ASM
struct cUIText;

/**
 * Numbers the six profile slot rows of the profile overlay.
 *
 * Sets the texts "1".."6" to their own number and gives "player1".."player6" misc data 0..5; the lookups are
 * not null-checked.
 */
void cOVState_PROFILE::initGeneral()
{
    char buf[16];
    int i;
    for (i = 1; i < 7; i++) {
        sprintf(buf, "%d", i);
        ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32(buf)))->setAsciiString(buf);
        sprintf(buf, "player%d", i);
        mpScreen->getObjectByHashName(GetHashValue32(buf))->mMiscData = i - 1;
    }
}
#endif
