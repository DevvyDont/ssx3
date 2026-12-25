#include "common.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "fe/ovstatehud.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "fe/festatelodge.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#if !RETAIL_VTABLES
#include "ai/ai.h"                 // the local players for the HUD panels (onCreateScreen's host loop)
#include "ai/player.h"
#endif
#include "pc_hook.h"
#include "fe/fepopupconfirm.h"
#include "fe/festateprofile.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatebuyattrib.h"
#include "be/beintstat.h"
#include "bx/memnew.h"
#include "fe/ovstatemission.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("fe/festatelodge", __13cFEStateLodgeP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the lodge front-end state.
 *
 * Runs the cUIState constructor cUIState_cUIState with @p engine, sets mHashName to 39 and mVtbl to cFEStateLodge_vtbl
 * and sets mUserNum to 0. When the engine's first word (an object) is set, the state is limited to player 0's
 * controller: mCtrlBits = 1 << cBENewPlayerInterface::getPlayerCtrlID(player 0), and the same mask is stored in that
 * object's byte at +0x8 (cFECustom::setPlayerCtrlMask, index 0). The callers allocate 88 bytes tagged "cFEStateLodge".
 *
 * @param engine  the UI engine
 */
cFEStateLodge::cFEStateLodge(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 39;
    int idx = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCtrlID(0);
    mUserNum = 0;
    cFECustom* factory = (cFECustom*)mpEngine->mpCustom;
    if (factory != 0) {
        unsigned char mask = 1 << idx;
        factory->setPlayerCtrlMask(0, mask);
        mCtrlBits = mask;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodge", onCreateScreen__13cFEStateLodge);
#ifdef SKIP_ASM
/**
 * Opens the lodge screen ("28lodge"), reads the user's cheat character and disables lodge option 7.
 *
 * Keeps the screen at 0x40, stores the user's cheat character id (cBENewPlayerInterface::getPlayerCheatCharID; On Tour mCheatCharID) at
 * 0x48, clears entry 7 of the option-enabled table gLodgeOptionUnlocked, switches the
 * front-end sound-bank mode to 1, clears bToNextState (0x4C) and mbIsYesOrNo (0x54) and sets
 * mPathToSaveProfile (0x50) to 0x12.
 */
void cFEStateLodge::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("28lodge"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    mCheatCharID = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCheatCharID(mUserNum);
    gLodgeOptionUnlocked[7] = 0;
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(1);
    bToNextState = 0;
    mPathToSaveProfile = 18;
    mbIsYesOrNo = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatelodge", onWidgetCreate__13cFEStateLodgeP8cUIThing);
#ifdef SKIP_ASM
struct cUIText;


/**
 * Numbers the lodge's option widgets and titles the screen with the current peak.
 *
 * "option_0" to "option_6" get misc data 0-6, except "option_5b" which gets 8; "option_7" gets 7 and is made
 * static and hidden (vtable slots 8 and 9). "title_lodge" shows kT_TITLELodgePeak1 for user 0's last hub
 * 17-18, kT_TITLELodgePeak2 for 19-20 and kT_TITLELodgePeak3 otherwise.
 *
 * @param w  the widget just created (its hash name is at +0x38)
 */
void cFEStateLodge::onWidgetCreate(cUIThing* w)
{
    int hashName = w->mHashName;
    if (hashName == GetHashValue32("option_0")) {
        w->mMiscData = 0;
    } else if (hashName == GetHashValue32("option_1")) {
        w->mMiscData = 1;
    } else if (hashName == GetHashValue32("option_2")) {
        w->mMiscData = 2;
    } else if (hashName == GetHashValue32("option_3")) {
        w->mMiscData = 3;
    } else if (hashName == GetHashValue32("option_4")) {
        w->mMiscData = 4;
    } else if (hashName == GetHashValue32("option_5")) {
        w->mMiscData = 5;
    } else if (hashName == GetHashValue32("option_5b")) {
        w->mMiscData = 8;
    } else if (hashName == GetHashValue32("option_6")) {
        w->mMiscData = 6;
    } else if (hashName == GetHashValue32("option_7")) {
        w->mMiscData = 7;
        w->setStatic(1);
        w->setVisible(0);
    } else if (hashName == GetHashValue32("title_lodge")) {
        int lvl = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getLastHub(0);
        if (lvl >= 17) {
            if (lvl < 19) {
                ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_TITLELodgePeak1"));
                return;
            }
            if (lvl < 21) {
                ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_TITLELodgePeak2"));
                return;
            }
        }
        ((cUIText*)w)->setUnicodeStringByID(GetHashValue32("kT_TITLELodgePeak3"));
    }
    PC_HOOK(ctm_lodge_item, this, w);
}
#endif

//100%
INCLUDE_ASM("fe/festatelodge", onWidgetEvent__13cFEStateLodgeP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIScreen;
int cUIScreen_getFrameByLabel(cUIScreen* screen, int hash) __asm__("cUIScreen_getFrameByLabel__FP9cUIScreeni");



/**
 * Acts on an accepted lodge option: asks to save or quit, opens the profile state, or moves on.
 *
 * Only kONNEXT, and only for options enabled in gLodgeOptionUnlocked. Until bToNextState (0x4C) is set, option 0 and
 * option 6 push a cFEPopupConfirm asking kT_CMNSaveProgress or kT_OVRCMNQuitTitlePrompt (path kPathSaveProgress or
 * kPathQuit at 0x50).
 * Option 8 sets the cFECustom's mProfileLaunchScreen to 0x27 and pushes a cFEStateProfileLoad
 * (cFEStateProfileLoad::cFEStateProfileLoad, mode 3); any other plays "TransitionOut" and pushes the custom interface's
 * getNextState for the option. BE interface 4 is fetched first and its result ignored.
 *
 * @param w  the option widget that sent the event; nothing happens when null
 * @param event  the widget event (only kONNEXT, accept, is handled)
 */
void cFEStateLodge::onWidgetEvent(cUIThing* w, unsigned int event)
{
    if (((char*)w) == 0) {
        return;
    }
    if (PC_HOOK_HANDLED(ctm_lodge, this, w, event)) {
        return;
    }
    if (event != cUIState::kONNEXT) {
        return;
    }
    if (gLodgeOptionUnlocked[w->mMiscData] == 0) {
        return;
    }
    cBE::getBE()->getInterface(4);
    if (w->mMiscData == 0 && bToNextState == 0) {
        cFELocale* mgr = SSXApp->FELocale;
        unsigned short* text = mgr->getStringByHash(GetHashValue32("kT_CMNSaveProgress"));
        void* mem = cMemMan_alloc(3068, "cFEPopupConfirm", 0x100, 0);
        void* newState = new (mem) cFEPopupConfirm(mpEngine, this, text, 0, 0, 0, 0, 0);
        mPathToSaveProfile = cFEStateLodge::kPathSaveProgress;
        mpEngine->mStateStack.pushPopup((cUIState*)newState);
        return;
    }
    int k = w->mMiscData;
    if (k == cFEStateLodge::kPathQuit && bToNextState == 0) {
        cFELocale* mgr = SSXApp->FELocale;
        unsigned short* text = mgr->getStringByHash(GetHashValue32("kT_OVRCMNQuitTitlePrompt"));
        void* mem = cMemMan_alloc(3068, "cFEPopupConfirm", 0x100, 0);
        void* newState = new (mem) cFEPopupConfirm(mpEngine, this, text, 0, 0, 0, 0, 0);
        mPathToSaveProfile = k;
        mpEngine->mStateStack.pushPopup((cUIState*)newState);
        return;
    }
    if (k == 8) {
        ((cFECustom*)mpEngine->mpCustom)->mProfileLaunchScreen = 39;
        void* mem = cMemMan_alloc(640, "cFEStateProfileLoad", 0, 0);
        void* newState = new (mem) cFEStateProfileLoad(mpEngine, 3, 1 << mCurrentCtrl);
        mpEngine->mStateStack.push((cUIState*)newState);
        return;
    }
    mpScreen->playFrame(cUIScreen_getFrameByLabel(mpScreen, GetHashValue32("TransitionOut")), 1);
    cUICustomInterface* obj = mpEngine->mpCustom;
    void* nextState = obj->getNextState((cUIState*)this, w->mMiscData);
    if (nextState != 0) {
        mpEngine->mStateStack.push((cUIState*)nextState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatelodge", onWidgetMenu__13cFEStateLodgeP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers the lodge menu's events: 0x100 for previous, option and misc (7, 8, 9), 0x101 for the rest.
 *
 * cUIMenu_onInput() sends 6 for the next button, 7 for previous, 8 for option and 9 for misc. Bit 0x100 plays
 * the selected item's feedback frame and bit 0 also plays its mSound[1], so a 0x100 answer leaves the button
 * silent.
 *
 * @param pMenu  the menu that sent the event (unused; On Tour pMenu)
 * @param key  the menu event
 * @return 0x100 for events 7, 8 and 9, otherwise 0x101
 */
// Key filter: keys 7, 8 and 9 return 0x100, every other key 0x101.
int cFEStateLodge::onWidgetMenu(cUIMenu* pMenu, unsigned int key, unsigned int)
{
    int result = 257;
    if (key < 10) {
        if (key < 7) {
            result = 257;
        } else {
            return 0x100;
        }
    }
    return result;
}
#endif

//100%
INCLUDE_ASM("fe/festatelodge", onPopupEvent__13cFEStateLodgeP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Runs the lodge's save and quit prompts: records yes or no, then saves, quits or carries on.
 *
 * kONSCREENPOPUPOPTION0 (yes) sets mbIsYesOrNo (0x54) and kONSCREENPOPUPOPTION1 (no) clears it, both popping the
 * prompt. No to the save prompt (kPathSaveProgress) sets bToNextState and re-sends accept for "option_0"; no to
 * save-before-quit (kPathSaveBeforeQuit) plays "TransitionOut" and pushes getNextState(6). When a prompt (state id 0)
 * closes (kONPOPUPDESTROY) after a yes, kPathSaveProgress or kPathSaveBeforeQuit pushes a cFEStateProfileLoad with
 * +0x27C = 1 or 2 and mode 1, and kPathQuit asks kT_CMNSaveBeforeQuit (kPathSaveBeforeQuit).
 *
 * @param msg  the popup that sent the event (despite the name)
 * @param id  the popup event (kONSCREENPOPUPOPTION0 yes, kONSCREENPOPUPOPTION1 no, kONPOPUPCREATE opened,
 *            kONPOPUPDESTROY closed)
 */
void cFEStateLodge::onPopupEvent(cUIState* msg, unsigned int id)
{
    switch (id) {
    case cUIState::kONSCREENPOPUPOPTION0:
        mbIsYesOrNo = 1;
        if (mPathToSaveProfile == cFEStateLodge::kPathQuit
            || mPathToSaveProfile == cFEStateLodge::kPathSaveProgress
            || mPathToSaveProfile == cFEStateLodge::kPathSaveBeforeQuit) {
            mpEngine->mStateStack.pop(1);
        }
        break;
    case cUIState::kONSCREENPOPUPOPTION1:
        mbIsYesOrNo = 0;
        mpEngine->mStateStack.pop(1);
        switch (mPathToSaveProfile) {
        case cFEStateLodge::kPathSaveProgress: {
            bToNextState = 1;
            onWidgetEvent(mpScreen->getObjectByHashName(GetHashValue32("option_0")), cUIState::kONNEXT);
            break;
        }
        case cFEStateLodge::kPathSaveBeforeQuit: {
            bToNextState = 1;
            mpScreen->playFrame(cUIScreen_getFrameByLabel(mpScreen, GetHashValue32("TransitionOut")), 1);
            cUICustomInterface* obj = mpEngine->mpCustom;
            void* nextState = obj->getNextState((cUIState*)this, 6);
            if (nextState != 0) {
                mpEngine->mStateStack.pushCheck((cUIState*)nextState);
            }
            break;
        }
        }
        break;
    case cUIState::kONPOPUPCREATE:
        break;
    case cUIState::kONPOPUPDESTROY:
        if (msg->mHashName != 0) {
            break;
        }
        if (mbIsYesOrNo == 0) {
            break;
        }
        switch (mPathToSaveProfile) {
        case cFEStateLodge::kPathSaveProgress: {
            void* mem = cMemMan_alloc(640, "cFEStateProfileLoad", 0x100, 0);
            cFEStateProfileLoad* newState =
                new (mem) cFEStateProfileLoad(mpEngine, 3, mCtrlBits);
            newState->mTypeOfQuit = 1;
            newState->mAttrState = (newState->mAttrState & ~0x3F00) | 0x100; // tAttrState mMode (bits 8-13) = 1
            mpEngine->mStateStack.pushSpecial(newState, false, true);
            break;
        }
        case cFEStateLodge::kPathSaveBeforeQuit: {
            void* mem = cMemMan_alloc(640, "cFEStateProfileLoad", 0x100, 0);
            cFEStateProfileLoad* newState =
                new (mem) cFEStateProfileLoad(mpEngine, 3, mCtrlBits);
            newState->mTypeOfQuit = 2;
            newState->mAttrState = (newState->mAttrState & ~0x3F00) | 0x100; // tAttrState mMode (bits 8-13) = 1
            mpEngine->mStateStack.pushSpecial(newState, false, true);
            break;
        }
        case cFEStateLodge::kPathQuit: {
            cFELocale* mgr = SSXApp->FELocale;
            unsigned short* text = mgr->getStringByHash(GetHashValue32("kT_CMNSaveBeforeQuit"));
            void* mem = cMemMan_alloc(3068, "cFEPopupConfirm", 0x100, 0);
            void* newState = new (mem) cFEPopupConfirm(mpEngine, this, text, 0, 0, 0, 0, 0);
            mPathToSaveProfile = cFEStateLodge::kPathSaveBeforeQuit;
            mpEngine->mStateStack.pushPopup((cUIState*)newState);
            break;
        }
        }
        break;
    }
}
#endif
