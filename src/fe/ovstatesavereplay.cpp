#include "common.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"
#include "be/beintplayer.h"
#include "main/gamestate.h"
#include "ui/uiengine.h"
#include "movie/mcoverlaymanager.h"
#include "fe/ovstate.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "be/beintnewrace.h"
#include "fe/ovstateheat.h"
#include "fe/ovstaterewards.h"
#include "fe/ovstatepause.h"
#include "fe/ovstatesavereplay.h"
#include "fe/ovstatesaveoptions.h"
#include "online/lobbyman.h"
#include "be/beintnetwork.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "ui/uitext.h"
#include "util/bxmemcard.h"
#include "util/locale.h"
#include "ui/uislider.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "replay/replay.h"
#include "be/beintoption.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/ovstates.h"
#include "libc.h"
#include "main/ssxappdtor.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/ovstateprofile.h"
#include "ai/ai.h"

#ifdef SKIP_ASM
struct cUIScreen;
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", __19cOVState_SAVEREPLAYP9cUIEngine12tOVStateEnum);
#ifdef SKIP_ASM
/**
 * Constructs the save-replay memory-card overlay.
 *
 * Runs the 4-argument cFEMemCard constructor cFEMemCard::cFEMemCard with iType 1 (replay), installs this class's vtable
 * cOVState_SAVEREPLAY_vtbl and clears +0x22C (mIsHidden in On Tour, the hideActionButtons state). The overlay factory
 * (cOVStateManager_triggerOverlay, cOVStateManager_triggerPopup) builds it in 628 bytes for overlay type 18.
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param ovStateId  the overlay id, 18 (On Tour tOVStateEnum eOVState)
 */
cOVState_SAVEREPLAY::cOVState_SAVEREPLAY(cUIEngine* engine, tOVStateEnum ovStateId) : cFEMemCard(engine, 1, ovStateId)
{
    mIsHidden = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", onCreateScreen__19cOVState_SAVEREPLAY);
#ifdef SKIP_ASM
struct cUIText;
extern char str_pct_dmemory_card_b[];

static inline cUIThing* getObj_DC30(cUIState* self, char* name)
{
    return self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Builds the save-replay overlay's screen, pushes pause state 2 and runs the base overlay setup.
 *
 * Adds the "119Save_Replay" screen (kept in mpScreen); when it exists, plays frame 0, clears "1percentage_b" and
 * "Memory_card_info", shows "title_Save_Replay", hides "title_Save_Records" and "helptext01", and stores 0..3 in the
 * mMiscData of "1memory_card_b".."4memory_card_b". Adds the "OV_darkblue" backdrop, pushes pause state 2
 * (cPauseState_Stack[++cPauseState_StackIdx] = 2, cPauseState_Flags = cPauseState_FlagsTable[2]) and runs cOVState::onCreateScreen. The `//` note
 * above calls this a device-select overlay that pushes its menu state; it pushes the pause state.
 */
void cOVState_SAVEREPLAY::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("119Save Replay"), 0);
    mpScreen = screen;
    if (screen != 0) {
        cUIThing* widget;
        screen->playFrame(0, 0);
        widget = getObj_DC30(this, "1percentage");
        ((cUIText*)widget)->setAsciiString("");
        widget = getObj_DC30(this, "title_Save Replay");
        widget->setVisible(1);
        widget = getObj_DC30(this, "title_Save Records");
        widget->setVisible(0);
        widget = getObj_DC30(this, "helptext01");
        widget->setVisible(0);
        widget = getObj_DC30(this, "Memory card info");
        ((cUIText*)widget)->setAsciiString("");
        char name[0x20];
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            widget = getObj_DC30(this, name);
            widget->mMiscData = i - 1;
        }
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cPauseState_Stack[++cPauseState_StackIdx] = 2;
    cPauseState_Flags = cPauseState_FlagsTable[2];
    cOVState::onCreateScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", onDestroyScreen__19cOVState_SAVEREPLAY);
#ifdef SKIP_ASM
/**
 * Tears down the save-replay overlay and restarts the replay.
 *
 * When a replay save buffer is still held (+0x1C8, On Tour mIsReplayAlloc) it releases it (cReplay::purgeSave on
 * SSXApp->Game->Replay, On Tour cReplay::purgeSave) and clears the flag. Pops the pause state (cPauseState_Flags =
 * cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]]), runs cFEMemCard::onDestroyScreen and restarts playback with
 * cReplay::startReplay(Replay, 0, 0, 0).
 */
void cOVState_SAVEREPLAY::onDestroyScreen()
{
    if (mIsReplayAlloc == true) {
        SSXApp->Game->Replay->purgeSave();
        mIsReplayAlloc = 0;
    }
    cPauseState_Flags = cPauseState_FlagsTable[cPauseState_Stack[--cPauseState_StackIdx]];
    cFEMemCard::onDestroyScreen();
    SSXApp->Game->Replay->startReplay(0, false, false);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", updateDone__19cOVState_SAVEREPLAY);
#ifdef SKIP_ASM
/**
 * Finishes the save-replay overlay once: pops the UI state stack down to it.
 *
 * When +0x1AC (On Tour mIsDone) is still 0 it calls cUIStateStack_popToStateInclusive(mpEngine + 0x18) (On Tour
 * cUIStateStack::popToStateInclusive); then sets +0x1AC to 1.
 */
void cOVState_SAVEREPLAY::updateDone()
{
    if (mIsDone == 0) {
        cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", displayStatus__19cOVState_SAVEREPLAY);
#ifdef SKIP_ASM
extern "C" void GetDeviceDisplayString__17cMCOverlayManageriPUsi(void* mp, int dev, unsigned short* buf, int len);

static inline cUIText* getObj_DF40(cUIState* self, char* name)
{
    return (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Refreshes the save-replay overlay's device panel: card name, free space, the four save slots and the device arrows.
 *
 * Works on the memory-card manager (cSSXApp::getMCManager). When cFEMemCard::displayFileOK (vtable slot 42) reports the card can be
 * shown, a missing card (mpMemCard slot 53, cPS2MemCard::IsAvailable on the current device) shows the no-cards message
 * (cFEMemCard::callbackDisplayNoCards), else the screen moves to display state 3 (cFEMemCard::triggerDisplayState) unless already there. When
 * slot 42 still holds, it re-highlights the menu (cFEMemCard::setMenuHighlight), writes the selected device's label
 * (cMCOverlayManager::GetDeviceDisplayString on mSelectedDevice) into "Memory_card_info", puts the free-space text
 * (mpMemCard slot 64) into "1percentage_b" and hides it. It looks up kT_MEMEmpty_b and drops the result.
 *
 * Each of "1memory_card_b".."4memory_card_b" gets its file slot's title (mpMemCard slot 14,
 * cPS2MemCard::GetTitleString, through the buffer at +0x230). An empty slot (no cPS2MemCard::HasFileName, not
 * cPS2MemCard::IsFileSlotDisabled) on a formatted card (slot 55) is live only if it is the first such one; later empty
 * ones are static. A slot with a save is live when the device is usable (slot 54) and the slot is not disabled;
 * anything else is static. Static means setStatic(1) and vtable slot 25 (cUIText::setUseStaticColour) 1. "arrw_left_b"
 * / "arrw_right_b" are shown when cFEMemCard::checkNextAvailableDevice finds a device that way. When the display state
 * (+0x214) is not 3, all four slots end up static with the normal colour.
 */
void cOVState_SAVEREPLAY::displayStatus()
{
    unsigned short buf[800];
    char name[0x40];
    cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
    if (displayFileOK()) {
        if (!mp->mpMemCard->IsAvailable1()) {
            cFEMemCard::callbackDisplayNoCards();
        } else if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
            triggerDisplayState(cFEMemCard::kDISPLAY_ON);
        }
    }
    if (displayFileOK()) {
        int sel = 0;
        setMenuHighlight();
        GetDeviceDisplayString__17cMCOverlayManageriPUsi(mp, mp->mSelectedDevice, buf, 800);
        getObj_DF40(this, "Memory card info")->setUnicodeStringWrap(buf);
        cUIText* widget = getObj_DF40(this, "1percentage");
        mp->mpMemCard->GetStatus(buf);
        widget->setUnicodeString(buf);
        widget->setVisible(0);
        cFELocale* localeObj = SSXApp->FELocale;
        localeObj->getStringByHash(GetHashValue32("kT_MEMEmpty"));
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            widget = getObj_DF40(this, name);
            mp->mpMemCard->GetTitleString(i - 1, (unsigned short*)&mTitle);
            widget->setUnicodeString((unsigned short*)((char*)&mTitle));
            if (!mp->mpMemCard->HasFileName(i - 1) && !mp->mpMemCard->IsFileSlotDisabled(i - 1)
                && mp->mpMemCard->IsFormatted()) {
                if (sel == 0) {
                    sel = 1;
                    widget->setUseStaticColour(0);
                    widget->setStatic(0);
                } else {
                    widget->setUseStaticColour(1);
                    widget->setStatic(1);
                }
            } else if (mp->mpMemCard->IsActionable(mp->mSelectedDevice)) {
                if (mp->mpMemCard->IsFileSlotDisabled(i - 1)) {
                    widget->setStatic(1);
                    widget->setUseStaticColour(1);
                } else {
                    widget->setStatic(0);
                    widget->setUseStaticColour(0);
                }
            } else {
                widget->setUseStaticColour(1);
                widget->setStatic(1);
            }
        }
        if (checkNextAvailableDevice(mp, mp->mSelectedDevice, true)
            == cFEMemCard::kNoNextDevice)
            getObj_DF40(this, "arrw_left")->setVisible(0);
        else
            getObj_DF40(this, "arrw_left")->setVisible(1);
        if (checkNextAvailableDevice(mp, mp->mSelectedDevice, false)
            == cFEMemCard::kNoNextDevice)
            getObj_DF40(this, "arrw_right")->setVisible(0);
        else
            getObj_DF40(this, "arrw_right")->setVisible(1);
    }
    if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
        for (int i = 1; i < 5; i++) {
            sprintf(name, str_pct_dmemory_card_b, i);
            cUIText* widget = getObj_DF40(this, name);
            widget->setUseStaticColour(0);
            widget->setStatic(1);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", hideActionButtons__19cOVState_SAVEREPLAYb);
#ifdef SKIP_ASM
/**
 * Hides or shows all four action buttons of the save-replay overlay.
 *
 * Only acts when @p on differs from +0x22C (On Tour mIsHidden): sets "ps2x_b", "x_save", "o_delete" and "ps2sq_b"
 * visible when @p on is false and hidden when true, then stores @p on at +0x22C.
 *
 * @param on  true to hide the buttons
 */
void cOVState_SAVEREPLAY::hideActionButtons(bool on)
{
    if (mIsHidden != on) {
        int off = !on;
        mpScreen->getObjectByHashName(GetHashValue32("ps2x"))->setVisible(off);
        mpScreen->getObjectByHashName(GetHashValue32("x_save"))->setVisible(off);
        mpScreen->getObjectByHashName(GetHashValue32("o_delete"))->setVisible(off);
        mpScreen->getObjectByHashName(GetHashValue32("ps2sq"))->setVisible(off);
        mIsHidden = on;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", hideDeleteButton__19cOVState_SAVEREPLAYb);
#ifdef SKIP_ASM
/**
 * Hides or shows the save-replay overlay's delete button.
 *
 * Sets "o_delete" and "ps2sq_b" visible when @p on is false and hidden when true, and stores !@p on at +0x220 (On Tour
 * mDeleteButtonActive).
 *
 * @param on  true to hide the button
 */
void cOVState_SAVEREPLAY::hideDeleteButton(bool on)
{
    mpScreen->getObjectByHashName(GetHashValue32("o_delete"))->setVisible(!on);
    mpScreen->getObjectByHashName(GetHashValue32("ps2sq"))->setVisible(!on);
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", hideMainButton__19cOVState_SAVEREPLAYbT1);
#ifdef SKIP_ASM
/**
 * Hides or shows the save-replay overlay's save button.
 *
 * Sets "ps2x_b" and "x_save" visible when @p on is false and hidden when true, and stores !@p on at +0x224 (On Tour
 * mMainButtonActive). @p loadBlocked is ignored.
 *
 * @param loadBlocked  whether the load button should be hidden (unused: the screen has no load button)
 * @param on  true to hide the save button
 */
void cOVState_SAVEREPLAY::hideMainButton(bool loadBlocked, bool on)
{
    cUIThing* xButton = mpScreen->getObjectByHashName(GetHashValue32("ps2x"));
    mpScreen->getObjectByHashName(GetHashValue32("x_save"))->setVisible(!on);
    mMainButtonActive = !on;
    xButton->setVisible(!on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", onWidgetEvent__19cOVState_SAVEREPLAYP8cUIThingUi);
#ifdef SKIP_ASM
// PORT: the unit declares cMCOverlayManager::SetAction as returning void*; this caller ignores the result (void view by
// asm label).
extern "C" void cMCOverlayManager_SetAction_v(void* self, int mode) __asm__("SetAction__17cMCOverlayManager23tMCOverlayManagerAction");

/**
 * Handles the save-replay overlay's file-slot buttons: save to a slot, back out, or ask to delete a save.
 *
 * Ignores events without a widget or while busy (+0x1A8, mIsProcessing). kONNEXT (select), when the screen is not
 * leaving (mState +0x1C0 != kDONE) and the display state (+0x214) is kDISPLAY_ON: stores the widget's slot (miMiscData)
 * in +0x1C4 (mSlot) and the manager's mFileCursor, releases a held replay buffer (+0x1C8, cReplay::purgeSave on the
 * replay), starts the replay save with cMCOverlayManager::writeSetFileType(manager, 0, -1) (On Tour writeSetFileType,
 * file type 0 = replay), and sets mIsProcessing, mIsSavePressed (+0x1DC) and mState 3 (kSAVING). kONPREV (back) sets
 * mIsCancelPressed (+0x1E4), resets the manager to state 0 (vtable slot 1, cMCOverlayManager::SetState) when mState is
 * kSTART, kCHECKING or kSKIP, and sets mState kDONE. kONOPTION, on a usable device (mpMemCard slot 54) in mState
 * kCHECKING for a slot holding a save (cPS2MemCard::HasFileName): mIsProcessing, mState kDELETING,
 * cMCOverlayManager::SetAction(0) and manager state 0x18 (On Tour kMCOverlay_DeleteConfirm).
 *
 * @param msg  the widget the event is for (its mMiscData is the file slot)
 * @param type  the widget event: kONNEXT select, kONPREV back, kONOPTION delete
 */
void cOVState_SAVEREPLAY::onWidgetEvent(cUIThing* msg, unsigned int type)
{
    if (msg == 0)
        return;
    if (mIsProcessing != 0)
        return;
    switch (type)
    {
    case cUIState::kONNEXT:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        int st = mScreenStatus;
        if (st != cFEMemCard::kDISPLAY_ON)
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        mIsProcessing = one;
        if (mIsReplayAlloc == one)
        {
            SSXApp->Game->Replay->purgeSave();
            mIsReplayAlloc = 0;
        }
        mp->writeSetFileType(kMCFileType_Replay, -1);
        mIsSavePressed = one;
        mIsProcessing = one;
        mState = st;
        break;
    }
    case cUIState::kONPREV:
    {
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        if (mIsProcessing == true)
            return;
        int cardState = mState;
        if (cardState == cFEMemCard::kDONE)
            return;
        mIsCancelPressed = 1;
        if (cardState == cFEMemCard::kSTART || cardState == cFEMemCard::kSKIP || cardState == cFEMemCard::kCHECKING)
            mp->SetState(0);
        mState = cFEMemCard::kDONE;
        break;
    }
    case cUIState::kONOPTION:
    {
        int one = 1;
        if (mState == cFEMemCard::kDONE)
            return;
        cMCOverlayManager* mp = (cMCOverlayManager*)SSXApp->getMCManager();
        if (!mp->mpMemCard->IsActionable(mp->mSelectedDevice))
            return;
        int fileSlot = msg->mMiscData;
        mSlot = fileSlot;
        mp->mFileCursor = fileSlot;
        int cardState = mState;
        if (cardState != one)
            return;
        if (!mp->mpMemCard->HasFileName(mSlot))
            return;
        mIsProcessing = cardState;
        mState = cFEMemCard::kDELETING;
        cMCOverlayManager_SetAction_v(mp, 0);
        mp->SetState(0x18);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesavereplay", onPopupEvent__19cOVState_SAVEREPLAYP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Handles the save-replay overlay's popup events: frees the replay buffer once the save-done popup closes.
 *
 * On kONPOPUPDESTROY while the popup type (+0x19C, mPopupType) is kPOP_SAVEDONE, releases the replay save buffer
 * (cReplay::purgeSave on SSXApp->Game->Replay) and clears +0x1C8 (mIsReplayAlloc); then hands every event to the memory-card
 * base handler cFEMemCard::onPopupEvent.
 *
 * @param popup  the popup state that sent the event
 * @param key  the popup event
 */
void cOVState_SAVEREPLAY::onPopupEvent(cUIState* popup, unsigned int key)
{
    if (key == cUIState::kONPOPUPDESTROY) {
        if (mPopupType == cFEMemCard::kPOP_SAVEDONE) {
            SSXApp->Game->Replay->purgeSave();
            mIsReplayAlloc = 0;
        }
    }
    cFEMemCard::onPopupEvent(popup, key);
}
#endif
