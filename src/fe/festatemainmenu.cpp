#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "be/beintoption.h"
#include "sound/ssxaudio.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "ui/uiengine.h"
#include "fe/festatetitle.h"
#include "fe/festatemainmenu.h"
#include "fe/festatebonusmaterial.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "ui/uiinput.h"
#include "ui/uimenu.h"
#include "be/beintnewrace.h"
#include "pc_hook.h"
#include "be/be.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "online/commsystem.h"
#include "online/gamecomm.h"
#include "online/lobbyman.h"
#include "online/voipman.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/fereal.h"
#include "fe/festatebigradio.h"
#include "main/crowdman2d.h"
#include "sound/audiointerface.h"
#include "fe/festateoptions.h"

#ifdef SKIP_ASM
extern "C" cUIThing* getObjectByHashName__9cUIScreenUi(void* self, int hash);
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", __16cFEStateMainMenuP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the front end's main menu state.
 *
 * Runs the cUIState constructor (cUIState_cUIState) with @p engine, sets mHashName to 2 and the vtable
 * cFEStateMainMenu_vtbl, and clears +0x48 and +0x4C.
 *
 * @param engine  the UI engine
 */
cFEStateMainMenu::cFEStateMainMenu(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 2;
    mGoToNextState = 0;
    mpSelectMultiModeWidget = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onCreateScreen__16cFEStateMainMenu);
#ifdef SKIP_ASM
extern "C" void MEM_fill(void* p, int v, int n);


/**
 * Builds the main menu ("07main_men"), shuts the online layer down and counts the connected controllers.
 *
 * Clears the option block cBERules_mRules, the choice flag (mGoToNextState) and the Circle counter (mHackCheatTotal);
 * destroys the voice object, BuddyMan, LobbyMan, cGameComm and cCommSystem (cVoipMan::destroyInstance, BuddyMan::destroyInstance,
 * LobbyMan::destroyInstance, cGameComm::destroy, cCommSystem::destroy); clears bIsNetworkGame and calls the network interface's slot
 * 1; sets the FE music state 1; stores the number of active pads (the UI input's setPadNum / isActive, slots 44 / 45)
 * in mNumOfCtrl.
 */
void cFEStateMainMenu::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("07main_men"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    MEM_fill(((char*)&cBERules_mRules), 0, 0x20);
    mGoToNextState = 0;
    mHackCheatTotal = 0;
    cVoipMan::destroyInstance();
    BuddyMan::destroyInstance();
    LobbyMan::destroyInstance();
    cGameComm::destroy();
    cCommSystem::destroy();
    cBEInterface* iface = SSXApp->BE->getInterface(7);
    cBENetworkInterface_networkOpt.bIsNetworkGame = 0;
    iface->submit();
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(1);
    cUIInput* input = mpEngine->mpInput;
    mNumOfCtrl = 0;
    for (int i = 0; i < 2; i++) {
        input->setPadNum(i);
        if (input->isActive()) {
            (*(unsigned char*)&mNumOfCtrl)++;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onPreRender2D__16cFEStateMainMenu);
#ifdef SKIP_ASM
extern "C" void DisableTextWidget(void* obj);


/**
 * Greys out Multi Play without two controllers and Online without online support, every frame.
 *
 * "3multi play" is greyed out (DisableTextWidget) with fewer than two active pads (+0x55); otherwise, while the
 * state's mode is 5, it is restored: slot 25 (cUIText::setUseStaticColour) and slot 8 (cUIThing::setStatic) cleared, alpha 1. "5online" is greyed out while EnableOnline (set by initOnline) is 0.
 */
void cFEStateMainMenu::onPreRender2D()
{
    // "3multi play" is the menu's text item (cUIText's setUseStaticColour)
    cUIText* obj = static_cast<cUIText*>(mpScreen->getObjectByHashName(GetHashValue32("3multi play")));
    if (obj != 0) {
        if (mNumOfCtrl < 2) {
            DisableTextWidget(obj);
#if RETAIL_VTABLES
        // the inline getMode reads the mode byte (lbu 0x1D); the word view's field reads the whole word
        } else if ((*(unsigned char*)((char*)this + 0x1D) & 0x3F) == 5) {
#else
        } else if (mAttrBits.mMode == kUPDATE) {
#endif /* RETAIL_VTABLES */
            obj->setUseStaticColour(0);
            obj->setStatic(0);
            tARGB color = obj->mColour;
            color.A = 1.0f;
            obj->setColour(color);
        }
    }
    if (EnableOnline == 0 && !PC_HOOK_HANDLED(main_menu_online, this)) {   // PC: live behind `online` (pc/hub)
        void* uiObj = mpScreen->getObjectByHashName(GetHashValue32("5online"));
        if (uiObj != 0) {
            DisableTextWidget(uiObj);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onWidgetCreate__16cFEStateMainMenuP8cUIThing);
#ifdef SKIP_ASM
/**
 * Tags the main-menu items with the choice ids that the event handler and the front end switch on.
 *
 * "1conquer" 11, "2quick play" 9, "3multi play" 22, "4bonus material" 5, "5online" 49 (miscData).
 *
 * @param item  the widget being created
 */
void cFEStateMainMenu::onWidgetCreate(cUIThing* item)
{
    int id;
    id = item->mHashName;
    if (id == GetHashValue32("1conquer")) {
        item->mMiscData = 11;
        return;
    }
    id = item->mHashName;
    if (id == GetHashValue32("2quick play")) {
        item->mMiscData = 9;
        return;
    }
    id = item->mHashName;
    if (id == GetHashValue32("3multi play")) {
        item->mMiscData = 22;
        return;
    }
    id = item->mHashName;
    if (id == GetHashValue32("4bonus material")) {
        item->mMiscData = 5;
        return;
    }
    id = item->mHashName;
    if (id == GetHashValue32("5online")) {
        item->mMiscData = 49;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onUpdate__16cFEStateMainMenu);
#ifdef SKIP_ASM
/**
 * Recounts the connected controllers and moves the selection off Multi Play when fewer than two remain.
 *
 * After the UI update, the engine's UI input (mpInput: setPadNum selects pad i, isActive, slots 44 / 45) counts
 * active pads into mNumOfCtrl; if "Menu" has row 2 selected (mScrollItemCurrent) and fewer than 2 are active, row 1
 * is selected.
 */
void cFEStateMainMenu::onUpdate()
{
    int i = 0;
    cUIState::onUpdate();
    cUIInput* input = mpEngine->mpInput;
    mNumOfCtrl = 0;
    for (; i < 2; i++) {
        input->setPadNum(i);
        if (input->isActive()) {
            (mNumOfCtrl)++;
        }
    }
    cUIMenu* menu = (cUIMenu*)mpScreen->getObjectByHashName(GetHashValue32("Menu"));
    if (menu != 0) {
        if (menu->mScrollItemCurrent == 2) {
            if (mNumOfCtrl < 2) {
                menu->setSelectedByIndex(1);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onWidgetEvent__16cFEStateMainMenuP8cUIThingUi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// PORT: cMemMan_alloc called as the game's operator new(size, tag, flags, align): gcc then treats the
// result as malloc-like (no aliasing), as the target shows. On PC use a real operator new.
extern "C" void cUIState_cUIState1(void* self, void* engine, void* owner);



static inline void setWidgetHidden_194EB0(char* self, char* name)
{
    cUIThing* o = getObjectByHashName__9cUIScreenUi(*(void**)(self + 0x40), GetHashValue32(name));
    if (o != 0) {
        o->setVisible(0);
    }
}

static inline void setWidgetVisible_194EB0(char* self, char* name)
{
    cUIThing* o = getObjectByHashName__9cUIScreenUi(*(void**)(self + 0x40), GetHashValue32(name));
    if (o != 0) {
        o->setStatic(0);
    }
}

/**
 * Handles a main-menu choice: sets the game path for the chosen mode and pushes the next front-end state.
 *
 * Cross (kONNEXT): cFEStateNet::setFEPath(0), then by the item's miscData: 11 Conquer kGAMEPATH_WORLDCIRCUIT, 9 Quick Play
 * kGAMEPATH_SINGLEEVENT, 22 Multi Play kGAMEPATH_MULTIPLAYER, 49 Online kGAMEPATH_MULTIPLAYER plus the online
 * singletons (cCommSystem_construct ...), 5 Bonus Material; each sets the choice flag (+0x48). After the race
 * interface's slot 1 it pushes the custom interface's getNextState(miscData). The Select Multiplayer Mode popup branch
 * needs +0x48 clear for item 22, which case 22 has just set, so it never runs. Triangle (kONPREV) pushes
 * getPrevState(); Square (kONOPTION) pushes a new "FEOptions" state (cFEStateOptions::cFEStateOptions); each Circle (kONMISC) counts in
 * +0x54 and from the 7th on clears the static flag of "2quick play", "3multi play" and "4online".
 *
 * @param item_  the item (On Tour pWidget); ignored when null
 * @param type  the widget event: kONNEXT Cross, kONPREV Triangle, kONOPTION Square, kONMISC Circle
 */
void cFEStateMainMenu::onWidgetEvent(cUIThing* item_, unsigned int type)
{
    if (((char*)item_) == 0)
        return;
    switch (type) {
    case cUIState::kONNEXT: {
        if (PC_HOOK_HANDLED(main_menu_select, this, item_))
            return;                         // PC: the Online row opens the online hub (pc/hub/hubpages.cpp)
        cFEStateNet::setFEPath(0);
        cBENewRaceInterface* iface = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
        switch (item_->mMiscData) {
        case 11:
            iface->setGamePath(kGAMEPATH_WORLDCIRCUIT);
            mGoToNextState = 1;
            break;
        case 9:
            iface->setGamePath(kGAMEPATH_SINGLEEVENT);
            mGoToNextState = 1;
            // both arms set the flag; the leftover compare on the cheat counter is in the target too
            if (mHackCheatTotal >= 7)
                mGoToNextState = 1;
            break;
        case 22:
            iface->setGamePath(kGAMEPATH_MULTIPLAYER);
            mGoToNextState = 1;
            break;
        case 49:
            iface->setGamePath(kGAMEPATH_MULTIPLAYER);
            cCommSystem_construct();
            LobbyMan::createInstance();
            BuddyMan::createInstance();
            cVoipMan::createInstance();
        case 5:
            mGoToNextState = 1;
            break;
        }
        iface->submit();
        if (item_->mMiscData == 22 && mGoToNextState == 0) {
            mSaveCurrentCtrl = mCurrentCtrl;
#if RETAIL_VTABLES
            cFEPopupSelectMultiplayerMode* popup = (cFEPopupSelectMultiplayerMode*)((char*)operator new(76,
                    "cFEPopupSelectMultiplayerMode", 0, 0));
            cUIState_cUIState1(popup, mpEngine, ((char*)this));
            VPTR_OF(cListNode, popup) = cFEPopupSelectMultiplayerMode_vtbl;
            int bit = 1;
            bit <<= mSaveCurrentCtrl;
            popup->mCtrlBits = bit;
            popup->mMultiMode = 0;
#else
            cFEPopupSelectMultiplayerMode* popup =
                new ("cFEPopupSelectMultiplayerMode", 0, 0) cFEPopupSelectMultiplayerMode(mpEngine, this);
            popup->mCtrlBits = 1 << mSaveCurrentCtrl;
#endif /* RETAIL_VTABLES */
            mpEngine->mStateStack.pushPopup(popup);
            mpSelectMultiModeWidget = (cUIThing*)item_;
            setWidgetHidden_194EB0(((char*)this), "hl");
            setWidgetHidden_194EB0(((char*)this), "3 help multi");
            setWidgetHidden_194EB0(((char*)this), "btext5");
            setWidgetHidden_194EB0(((char*)this), "ps2sq");
            return;
        }
        cUICustomInterface* obj = *(cUICustomInterface**)mpEngine;
        void* nextState = obj->getNextState((cUIState*)this, item_->mMiscData);
        if (nextState != 0)
            mpEngine->mStateStack.push((cUIState*)nextState);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = *(cUICustomInterface**)mpEngine;
        void* nextState = obj->getPrevState((cUIState*)this, item_->mMiscData);
        if (nextState != 0)
            mpEngine->mStateStack.push((cUIState*)nextState);
        break;
    }
    case cUIState::kONOPTION: {
        cUIState* optionsState =
            new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
        optionsState->mAttrState = (optionsState->mAttrState & ~0x3F00) | 0x100; // tAttrState::mMode = 1
        mpEngine->mStateStack.pushSpecial(optionsState, false, false);
        break;
    }
    case cUIState::kONMISC:
        if (++mHackCheatTotal >= 7) {
            setWidgetVisible_194EB0(((char*)this), "2quick play");
            setWidgetVisible_194EB0(((char*)this), "3multi play");
            setWidgetVisible_194EB0(((char*)this), "4online");
        }
        break;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onWidgetMenu__16cFEStateMainMenuP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Picks the main menu's button feedback: Cross skips the animation until a choice is made, Circle animates
 * silently.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (6 Cross, 9 Circle)
 * @return for kONNEXT, 1 (sound only) while the choice flag +0x48 is 0, else 0x101; 0x100 for kONMISC; 0x101
 *         otherwise
 */
int cFEStateMainMenu::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    switch (Event) {
    case cUIMenu::kONNEXT:
        return mGoToNextState == 0 ? 1 : 257;
    case cUIMenu::kONMISC:
        return 0x100;
    }
    return 257;
}
#endif

//100%
INCLUDE_ASM("fe/festatemainmenu", onPopupEvent__16cFEStateMainMenuP8cUIStateUi);
#ifdef SKIP_ASM
static inline void Show195328(void* self, char* name)
{
    cUIThing* o = getObjectByHashName__9cUIScreenUi(*(void**)((char*)self + 0x40), GetHashValue32(name));
    if (o != 0) {
        o->setVisible(1);
    }
}

/**
 * Handles the Select Multiplayer Mode popup closing: on a result, replays Cross on the remembered Multi Play
 * item.
 *
 * Only kONPOPUPDESTROY acts. If the popup's getData(0) (slot 23) is nonzero it sets the choice flag (+0x48),
 * restores mCurrentCtrl from +0x50, calls cUIThing::playKeyframerEvent(item, 2) and its own onWidgetEvent (slot 19) with the
 * item (+0x4C) and 5. Then "hl", "3 help multi", "btext5" and "ps2sq" are shown again.
 *
 * @param obj  the popup state (On Tour pPopup)
 * @param msg  the popup event (0x15, 0x16)
 */
// On confirm (msg 0x16) commits the selected entry, then re-shows the four main-menu buttons.
void cFEStateMainMenu::onPopupEvent(cUIState* obj, unsigned int msg)
{
    if (msg == cUIState::kONPOPUPCREATE) {
        return;
    }
    if (msg != cUIState::kONPOPUPDESTROY) {
        return;
    }
    if ((int)obj->getData(0) != 0) {
        mGoToNextState = 1;
        int savedCtrl = *(signed char*)&mSaveCurrentCtrl;
        mCurrentCtrl = savedCtrl;
        mpSelectMultiModeWidget->playKeyframerEvent(2);
        onWidgetEvent(mpSelectMultiModeWidget, 5);
    }
    Show195328(this, "hl");
    Show195328(this, "3 help multi");
    Show195328(this, "btext5");
    Show195328(this, "ps2sq");
}
#endif
