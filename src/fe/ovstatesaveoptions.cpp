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
#include "libc.h"
#include "ui/uistatestack.h"
#include "util/bxps2memcard.h"
#include "fe/ovstateprofile.h"
#include "ai/ai.h"

#ifdef SKIP_ASM
struct cUIScreen;
extern char str_pct_dmemory_card_b[];
extern "C" void GetDeviceDisplayString__17cMCOverlayManageriPUsi(void* mp, int dev, unsigned short* buf, int len);
extern "C" void cMCOverlayManager_SetAction_v(void* self, int mode) __asm__("SetAction__17cMCOverlayManager23tMCOverlayManagerAction");
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", __20cOVState_SAVEOPTIONSP9cUIEngine12tOVStateEnum);
#ifdef SKIP_ASM
/**
 * Constructs the save-records memory-card overlay.
 *
 * Runs the 4-argument cFEMemCard constructor cFEMemCard::cFEMemCard with iType 2 (settings), installs this class's vtable
 * cOVState_SAVEOPTIONS_vtbl and clears +0x22C (mIsHidden in On Tour). The overlay factory (cOVStateManager_triggerOverlay,
 * cOVStateManager_triggerPopup) builds it in 628 bytes for overlay type 19.
 *
 * @param engine  the UI engine (On Tour pEngine)
 * @param ovStateId  the overlay id, 19 (On Tour tOVStateEnum eOVState)
 */
cOVState_SAVEOPTIONS::cOVState_SAVEOPTIONS(cUIEngine* engine, tOVStateEnum ovStateId) : cFEMemCard(engine, 2, ovStateId)
{
    mIsHidden = 0;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", onCreateScreen__20cOVState_SAVEOPTIONS);
#ifdef SKIP_ASM
struct cUIText;

// The engine is read through this inline: reading self->mpEngine in the call reorders the prologue against retail.
static inline cUIEngine* engine_1FE9A8(cUIState* self)
{
    return self->mpEngine;
}

/**
 * Builds the save-records overlay's screen: one save slot under the "Save Records" title.
 *
 * Adds the shared "119Save_Replay" screen (kept in mpScreen); when it exists, plays frame 0, clears "1percentage_b" and
 * "Memory_card_info", hides "title_Save_Replay" and shows "title_Save_Records" and "helptext01". Slot "1memory_card_b"
 * gets mMiscData 0; "2memory_card_b".."4memory_card_b" are made static and hidden, as are their number labels
 * "2".."4". Adds the "OV_darkblue" backdrop and runs cOVState::onCreateScreen.
 */
void cOVState_SAVEOPTIONS::onCreateScreen()
{
    cUIScreen* scr = (cUIScreen*)engine_1FE9A8(this)->addScreenByHashName(this, GetHashValue32("119Save Replay"), 0);
    mpScreen = scr;
    if (scr != 0) {
        scr->playFrame(0, 0);
        ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("1percentage")))->setAsciiString("");
        cUIThing* widget = mpScreen->getObjectByHashName(GetHashValue32("title_Save Replay"));
        widget->setVisible(0);
        widget = mpScreen->getObjectByHashName(GetHashValue32("title_Save Records"));
        widget->setVisible(1);
        widget = mpScreen->getObjectByHashName(GetHashValue32("helptext01"));
        widget->setVisible(1);
        ((cUIText*)mpScreen->getObjectByHashName(GetHashValue32("Memory card info")))->setAsciiString("");
        for (int i = 1; i < 5; i++) {
            char buf[0x20];
            sprintf(buf, str_pct_dmemory_card_b, i);
            widget = mpScreen->getObjectByHashName(GetHashValue32(buf));
            if (i == 1) {
                widget->mMiscData = 0;
            } else {
                widget->setStatic(1);
                widget->setVisible(0);
            }
            sprintf(buf, "%d", i);
            widget = mpScreen->getObjectByHashName(GetHashValue32(buf));
            if (i >= 2)
                widget->setVisible(0);
        }
    }
    cUIScreen* backdrop = (cUIScreen*)engine_1FE9A8(this)->addScreenByHashName(this, GetHashValue32("OV_darkblue"), 0);
    if (backdrop != 0)
        backdrop->playFrame(0, 0);
    cOVState::onCreateScreen();
}
#endif


//100%
INCLUDE_ASM("fe/ovstatesaveoptions", cOVState_SAVEOPTIONS_onDestroyScreen__FPv);
#ifdef SKIP_ASM
/**
 * Tears down the save-records overlay: runs cFEMemCard::onDestroyScreen.
 */
void cOVState::SAVEOPTIONS_onDestroyScreen()
{
    ((cFEMemCard*)this)->cFEMemCard::onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", updateDone__20cOVState_SAVEOPTIONS);
#ifdef SKIP_ASM
/**
 * Finishes the save-records overlay once: pops the UI state stack down to it.
 *
 * When +0x1AC (On Tour mIsDone) is still 0 it calls cUIStateStack_popToStateInclusive(mpEngine + 0x18) (On Tour
 * cUIStateStack::popToStateInclusive); then sets +0x1AC to 1.
 */
void cOVState_SAVEOPTIONS::updateDone()
{
    if (mIsDone == 0) {
        cUIStateStack_popToStateInclusive(&mpEngine->mStateStack);
    }
    mIsDone = 1;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", displayStatus__20cOVState_SAVEOPTIONS);
#ifdef SKIP_ASM
static inline cUIText* getObj_ECA0(cUIState* self, char* name)
{
    return (cUIText*)self->mpScreen->getObjectByHashName(GetHashValue32(name));
}

/**
 * Refreshes the save-records overlay's device panel: card name, free space, its one save slot and the device arrows.
 *
 * The single-slot form of cOVState_SAVEREPLAY::displayStatus. When cFEMemCard::displayFileOK (vtable slot 42) reports the card can be shown, a missing
 * card (mpMemCard slot 53) shows the no-cards message (cFEMemCard::callbackDisplayNoCards), else the screen moves to display state 3
 * (cFEMemCard::triggerDisplayState) unless already there. When slot 42 still holds, it re-highlights the menu
 * (cFEMemCard::setMenuHighlight), writes the selected device's label into "Memory_card_info" and the free-space text
 * into "1percentage_b" (then hidden), and looks up kT_MEMEmpty_b without using it. "1memory_card_b" gets file slot 0's
 * title (cPS2MemCard::GetTitleString, through +0x230) and is live when empty on a formatted card, or when it holds a
 * save on a usable device and is not disabled; otherwise static (setStatic(1), slot 25 cUIText::setUseStaticColour 1).
 * The device arrows follow cFEMemCard::checkNextAvailableDevice. Outside display state 3 (+0x214) the slot ends up
 * static with the normal colour.
 */
void cOVState_SAVEOPTIONS::displayStatus()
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
        setMenuHighlight();
        GetDeviceDisplayString__17cMCOverlayManageriPUsi(mp, mp->mSelectedDevice, buf, 800);
        getObj_ECA0(this, "Memory card info")->setUnicodeStringWrap(buf);
        cUIText* widget = getObj_ECA0(this, "1percentage");
        mp->mpMemCard->GetStatus(buf);
        widget->setUnicodeString(buf);
        widget->setVisible(0);
        cFELocale* localeObj = SSXApp->FELocale;
        localeObj->getStringByHash(GetHashValue32("kT_MEMEmpty"));
        sprintf(name, str_pct_dmemory_card_b, 1);
        widget = getObj_ECA0(this, name);
        mp->mpMemCard->GetTitleString(0, (unsigned short*)&mTitle);
        widget->setUnicodeString((unsigned short*)((char*)&mTitle));
        if (!mp->mpMemCard->HasFileName(0) && !mp->mpMemCard->IsFileSlotDisabled(0)
            && mp->mpMemCard->IsFormatted()) {
            widget->setUseStaticColour(0);
            widget->setStatic(0);
        } else if (mp->mpMemCard->IsActionable(mp->mSelectedDevice)) {
            if (mp->mpMemCard->IsFileSlotDisabled(0)) {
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
        if (checkNextAvailableDevice(mp, mp->mSelectedDevice, true)
            == cFEMemCard::kNoNextDevice)
            getObj_ECA0(this, "arrw_left")->setVisible(0);
        else
            getObj_ECA0(this, "arrw_left")->setVisible(1);
        if (checkNextAvailableDevice(mp, mp->mSelectedDevice, false)
            == cFEMemCard::kNoNextDevice)
            getObj_ECA0(this, "arrw_right")->setVisible(0);
        else
            getObj_ECA0(this, "arrw_right")->setVisible(1);
    }
    if (mScreenStatus != cFEMemCard::kDISPLAY_ON) {
        sprintf(name, str_pct_dmemory_card_b, 1);
        cUIText* widget = getObj_ECA0(this, name);
        widget->setUseStaticColour(0);
        widget->setStatic(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", hideActionButtons__20cOVState_SAVEOPTIONSb);
#ifdef SKIP_ASM
/**
 * Hides or shows all four action buttons of the save-records overlay.
 *
 * Only acts when @p on differs from +0x22C (On Tour mIsHidden): sets "ps2x_b", "x_save", "o_delete" and "ps2sq_b"
 * visible when @p on is false and hidden when true, then stores @p on at +0x22C.
 *
 * @param on  true to hide the buttons
 */
void cOVState_SAVEOPTIONS::hideActionButtons(bool on)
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
INCLUDE_ASM("fe/ovstatesaveoptions", hideDeleteButton__20cOVState_SAVEOPTIONSb);
#ifdef SKIP_ASM
/**
 * Hides or shows the save-records overlay's delete button.
 *
 * Sets "o_delete" and "ps2sq_b" visible when @p on is false and hidden when true, and stores !@p on at +0x220 (On Tour
 * mDeleteButtonActive).
 *
 * @param on  true to hide the button
 */
void cOVState_SAVEOPTIONS::hideDeleteButton(bool on)
{
    mpScreen->getObjectByHashName(GetHashValue32("o_delete"))->setVisible(!on);
    mpScreen->getObjectByHashName(GetHashValue32("ps2sq"))->setVisible(!on);
    mDeleteButtonActive = !on;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", hideMainButton__20cOVState_SAVEOPTIONSbT1);
#ifdef SKIP_ASM
/**
 * Hides or shows the save-records overlay's save button.
 *
 * Sets "ps2x_b" and "x_save" visible when @p on is false and hidden when true, and stores !@p on at +0x224 (On Tour
 * mMainButtonActive). @p loadBlocked is ignored.
 *
 * @param loadBlocked  whether the load button should be hidden (unused: the screen has no load button)
 * @param on  true to hide the save button
 */
void cOVState_SAVEOPTIONS::hideMainButton(bool loadBlocked, bool on)
{
    cUIThing* xButton = mpScreen->getObjectByHashName(GetHashValue32("ps2x"));
    mpScreen->getObjectByHashName(GetHashValue32("x_save"))->setVisible(!on);
    mMainButtonActive = !on;
    xButton->setVisible(!on);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatesaveoptions", onWidgetEvent__20cOVState_SAVEOPTIONSP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the save-records overlay's file-slot buttons: save the settings, back out, or ask to delete a save.
 *
 * Same as cOVState_SAVEREPLAY::onWidgetEvent without the replay buffer. Ignores events without a widget or while busy (+0x1A8,
 * mIsProcessing). kONNEXT (select), when mState (+0x1C0) is not kDONE and the display state (+0x214) is kDISPLAY_ON:
 * stores the
 * widget's slot (miMiscData) in +0x1C4 (mSlot) and the manager's mFileCursor, starts the save with
 * cMCOverlayManager::writeSetFileType(manager, 2, -1) (On Tour writeSetFileType, file type 2 = settings) and sets mIsProcessing,
 * mIsSavePressed (+0x1DC) and mState 3 (kSAVING). kONPREV (back) sets mIsCancelPressed (+0x1E4), resets the manager
 * to state 0 (vtable slot 1, cMCOverlayManager::SetState) when mState is kSTART, kCHECKING or kSKIP, and sets mState
 * kDONE. kONOPTION, on a usable device (mpMemCard slot 54) in mState kCHECKING for a slot holding a save
 * (cPS2MemCard::HasFileName): mIsProcessing, mState kDELETING,
 * cMCOverlayManager::SetAction(0) and manager state 0x18 (On Tour kMCOverlay_DeleteConfirm).
 *
 * @param msg  the widget the event is for (its mMiscData is the file slot)
 * @param type  the widget event: kONNEXT select, kONPREV back, kONOPTION delete
 */
void cOVState_SAVEOPTIONS::onWidgetEvent(cUIThing* msg, unsigned int type)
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
        mp->writeSetFileType(kMCFileType_Settings, -1);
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
