#include "common.h"
#include "fe/fepopupconfirm.h"
#include "fe/festateprofile.h"
#include "util/locale.h"
#include "sound/ssxaudio.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatelodge.h"
#include "fe/festatebuyattrib.h"
#include "main/ssxapp.h"
#include "fe/fecustom.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintstat.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/ovstatemission.h"
#include "libc.h"
#include "placementnew.h"

#ifdef SKIP_ASM
struct cUIScreen;
int cUIScreen_getFrameByLabel(cUIScreen* screen, int hash) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", __24cFEStateLodgeRiderDetailP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the lodge rider-detail state: base cUIState, cFEStateLodgeRiderDetail_vtbl, state id 40, user 0.
 *
 * Runs the cUIState constructor cUIState_cUIState with @p engine, stores the vtable and mHashName 40, sets mUserNum
 * (+0x44) to 0 and mCtrlBits (+0x15) to rider slot 0's controller mask (cFECustom::getPlayerCtrlMask() on the engine's
 * FE custom object). cFECustom_getNextState() and cFECustom_getPrevState() create it.
 *
 * @param engine  the UI engine
 */
cFEStateLodgeRiderDetail::cFEStateLodgeRiderDetail(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 40;
    mUserNum = 0;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", onCreateScreen__24cFEStateLodgeRiderDetail);
#ifdef SKIP_ASM
/**
 * Opens the rider-details screen ("155rider_details_conquer") and checks for unlocked cheat characters.
 *
 * Keeps the screen at 0x40 and sets 0x48 (On Tour mbCheatCharEnable) to 1, or to 0 when cBERewardInterface::getNumOwnedCheatChars() on
 * the reward interface (13) counts no unlocked cheat characters (ids 10-29) for the user and their character.
 */
void cFEStateLodgeRiderDetail::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("155rider_details_conquer"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mbCheatCharEnable = 1;
    int charID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
    if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, charID) == 0) {
        mbCheatCharEnable = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", onPopupEvent__24cFEStateLodgeRiderDetailP8cUIStateUi);
#ifdef SKIP_ASM
static inline int IsK1F4108(int id, char* s)
{
    return id == GetHashValue32(s);
}


/**
 * Applies the rider-details popups when they close: the chosen cheat character or a new player name.
 *
 * Only kONPOPUPDESTROY. From the popup named "131cheat_char" with its confirm word (+0x74) set, stores its choice
 * (+0x70) as the user's cheat character (cBENewPlayerInterface::setPlayerCheatCharID); from a popup with state id 0 (the keyboard) that was
 * accepted (+0x5C) with a non-empty text (+0x74), sets the user's player name (cBENewPlayerInterface::setPlayerName). The player
 * interface's vtable slot 1 is then called, probably to commit the change.
 *
 * @param popup  the popup state that sent the event
 * @param event  the popup event (kONPOPUPDESTROY closed)
 */
void cFEStateLodgeRiderDetail::onPopupEvent(cUIState* popup, unsigned int event)
{
    cBENewPlayerInterface* np = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    if (event != cUIState::kONPOPUPDESTROY)
        return;
    if (IsK1F4108(popup->mHashName, "131cheat_char")) {
        int cheatCharId = ((cFEStateCheatCharSelect*)popup)->mCheatCharID;
        if (((cFEStateCheatCharSelect*)popup)->mDone != 0) {
            cBENewPlayerInterface* np2 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
            np2->setPlayerCheatCharID(mUserNum, cheatCharId);
            np2->submit();
        }
    } else if (popup->mHashName == 0) {
        if (((cKeyboardPopup*)popup)->mbAcceptText != 0) {
            char* name = ((cKeyboardPopup*)popup)->mszEditString;
            if ((int)strlen(name) != 0) {
                np->setPlayerName(mUserNum, name);
                np->submit();
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", onWidgetCreate__24cFEStateLodgeRiderDetailP8cUIThing);
#ifdef SKIP_ASM
int cBENewPlayerInterface_getRiderCharID(void* self, int riderIndex)
    __asm__("getRiderCharID__C21cBENewPlayerInterfacei");
struct cUIText;

/**
 * Numbers the rider-details options and shows the rider's name.
 *
 * "Option_1" to "Option_7" get misc data 9 to 15; "rider name" shows, as ASCII, cBECharacterInterface::getShortNameByCharacter()'s record (BE
 * interface 2) for the character of human rider 0.
 *
 * @param w  the widget just created (its hash name is at +0x38)
 */
void cFEStateLodgeRiderDetail::onWidgetCreate(cUIThing* w)
{
    int hashName = w->mHashName;
    if (hashName == GetHashValue32("Option_1")) {
        w->mMiscData = 9;
    }     else if (hashName == GetHashValue32("Option_2")) {
        w->mMiscData = 10;
    }     else if (hashName == GetHashValue32("Option_3")) {
        w->mMiscData = 11;
    }     else if (hashName == GetHashValue32("Option_4")) {
        w->mMiscData = 12;
    }     else if (hashName == GetHashValue32("Option_5")) {
        w->mMiscData = 13;
    }     else if (hashName == GetHashValue32("Option_6")) {
        w->mMiscData = 14;
    }     else if (hashName == GetHashValue32("Option_7")) {
        w->mMiscData = 15;
    } else if (hashName == GetHashValue32("rider name")) {
        cBENewPlayerInterface* np = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
        signed char cid = cBENewPlayerInterface_getRiderCharID(np, np->getHumanRider(false));
        ((cUIText*)w)->setAsciiString(
                (const char*)((cBECharacterInterface*)cBE::getBE()->getInterface(2))->getShortNameByCharacter(cid, 0));
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", onPreRender2D__24cFEStateLodgeRiderDetail);
#ifdef SKIP_ASM
extern "C" void DisableTextWidget(void* obj);

/**
 * Greys out "Option_3" (the cheat-character option) before each draw when no cheat character is unlocked.
 *
 * When 0x48 (On Tour mbCheatCharEnable) is 0, DisableTextWidget() makes the widget static and caps its alpha at
 * 0.5.
 */
void cFEStateLodgeRiderDetail::onPreRender2D()
{
    if (mbCheatCharEnable == 0) {
        void* obj = mpScreen->getObjectByHashName(GetHashValue32("Option_3"));
        if (obj != 0) {
            DisableTextWidget(obj);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodgeriderdetail", onWidgetMenu__24cFEStateLodgeRiderDetailP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the rider-details menu's events: 0x100 for the option and misc buttons (8, 9), else 0x101.
 *
 * cUIMenu_onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param key  the menu event
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cFEStateLodgeRiderDetail::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatelodgeriderdetail", onWidgetEvent__24cFEStateLodgeRiderDetailP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Acts on the rider-details options: renames the rider, picks a cheat character, opens a screen, or leaves.
 *
 * kONNEXT (accept), for options enabled in gLodgeOptionUnlocked (read at 9-15, past its 7 entries): option 14
 * ("Option_6") opens a "cKeyboardPopup" (cKeyboardPopup::cKeyboardPopup) limited to 8 characters, with some keys left out and
 * the player's name as its text; option 11 ("Option_3") opens a "cFEStateCheatCharSelect" popup
 * (cFEStateCheatCharSelect::cFEStateCheatCharSelect) when a cheat character is unlocked; any other plays "TransitionOut" and pushes
 * getNextState's state for the option. kONPREV (back) pushes getPrevState's state.
 *
 * @param w  the option widget that sent the event; nothing happens when null
 * @param event  the widget event (kONNEXT accept, kONPREV back)
 */
void cFEStateLodgeRiderDetail::onWidgetEvent(cUIThing* w, unsigned int event)
{
    if (((char*)w) == 0) {
        return;
    }
    switch (event) {
    case cUIState::kONNEXT: {
        int k = w->mMiscData;
        if (gLodgeOptionUnlocked[k] == 0) {
            return;
        }
        if (k == 14) {
            void* mem = cMemMan_alloc(1092, "cKeyboardPopup", 0x100, 0);
            cKeyboardPopup* popup =
                new (mem) cKeyboardPopup(mpEngine, this, 0, mCtrlBits);
            popup->mUserNum = 0;
            popup->miCurrentKey = 55;
            popup->setMaxCharacters(8);
            popup->setIncludeKey(75, 1, eKeyStateType_Both);
            popup->mbDisableForFirst = 1;
            popup->setDisableShiftNumbers(1);
            popup->setIncludeKey(0xE, 0, eKeyStateType_Both);
            popup->setIncludeKey(39, 0, eKeyStateType_Both);
            popup->setIncludeKey(40, 0, eKeyStateType_Both);
            popup->setIncludeKey(52, 0, eKeyStateType_Both);
            popup->setIncludeKey(26, 0, eKeyStateType_Both);
            popup->setIncludeKey(25, 0, eKeyStateType_Both);
            popup->setIncludeKey(53, 0, eKeyStateType_Both);
            popup->setIncludeKey(0x40, 0, eKeyStateType_Both);
            popup->setIncludeKey(65, 0, eKeyStateType_Both);
            popup->setIncludeKey(66, 0, eKeyStateType_Both);
            mpEngine->mStateStack.pushPopup(popup);
            popup->setInputText(((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerName(mUserNum));
            return;
        }
        if (k == 11) {
            int id = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
            if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, id) > 0) {
                void* mem = cMemMan_alloc(484, "cFEStateCheatCharSelect", 0, 0);
                void* popup = new (mem) cFEStateCheatCharSelect(mpEngine, this, mUserNum, id);
                mpEngine->mStateStack.pushPopup((cUIState*)popup);
            }
            return;
        }
        mpScreen->playFrame(cUIScreen_getFrameByLabel(mpScreen, GetHashValue32("TransitionOut")), 1);
        cUICustomInterface* obj = (cUICustomInterface*)((char*)mpEngine->mpCustom);
        void* nextState = obj->getNextState((cUIState*)this, w->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = (cUICustomInterface*)((char*)mpEngine->mpCustom);
        void* nextState = obj->getPrevState((cUIState*)this, 0);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    }
}
#endif
