#include "vtable.h"
#include "common.h"
#include "fe/ferider.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/festateriderdetail.h"
#include "fe/festatecharsetup.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "ui/uimenu.h"
#include "ui/uitext.h"
#include "placementnew.h"
#include "animation/rideranimbase.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "sound/audiointerface.h"
#include "fe/festateoptions.h"
#include "fe/ovstatehud.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "ui/uistate.h"
#include "fe/festateubertrick.h"
#include "be/beintreward.h"
#include "libc.h"

//100%
INCLUDE_ASM("fe/festateriderdetail", cFEStateRiderDetail_cFEStateRiderDetail);
#ifdef SKIP_ASM
extern "C" void* __17cFEStateCharSetupP9cUIEngineSc(void* self, void* engine, signed char idx);

#if RETAIL_VTABLES
/**
 * Constructs the rider-detail state for a user on top of the character-setup state.
 *
 * Runs the character-setup constructor (cFEStateCharSetup::cFEStateCharSetup), then sets state id 13, the cFEStateRiderDetail_vtbl vtable, the
 * user (+0x44), cFECustom::getPlayerCtrlMask's value for the user at +0x15 and clears the show-rider flag (+0x4C).
 *
 * @param engine  the UI engine
 * @param idx  the user (controller) index
 * @return @p self
 */
extern "C" void* cFEStateRiderDetail_cFEStateRiderDetail(cFEStateRiderDetail* self, cUIEngine* engine, signed char idx)
{
    __17cFEStateCharSetupP9cUIEngineSc(self, engine, idx);
    self->mHashName = 13;
    VPTR_OF(cListNode, self) = cFEStateRiderDetail_vtbl;
    self->mUserNum = idx;
    self->mCtrlBits = ((cFECustom*)self->mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    self->mbDraw3D = 0;
    return ((void*)self);
}
#else
/**
 * Constructs the rider-detail state for a user on top of the character-setup state.
 *
 * Sets state id 13, the user (mUserNum), the user's controller bits (cFECustom::getPlayerCtrlMask) and clears the
 * show-rider flag (mbDraw3D). The fork models the class on cFEState with cFEStateCharSetup's fields written out, so
 * this skips the character-setup constructor: it stores the same four fields (state id 12), all stored again here.
 *
 * @param engine  the UI engine
 * @param idx  the user (controller) index
 */
cFEStateRiderDetail::cFEStateRiderDetail(cUIEngine* engine, signed char idx) : cFEState(engine)
{
    mHashName = 13;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mbDraw3D = 0;
}
#endif /* RETAIL_VTABLES */
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's constructor under its C name, for the C callers (the front end's state factories).
 *
 * @param self    the state's memory
 * @param engine  the UI engine
 * @param idx     the user (controller) index
 * @return the state (@p self)
 */
extern "C" void* cFEStateRiderDetail_cFEStateRiderDetail(cFEStateRiderDetail* self, cUIEngine* engine, signed char idx)
{
    return new (self) cFEStateRiderDetail(engine, idx);
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festateriderdetail", onCreateScreen__19cFEStateRiderDetail);
#ifdef SKIP_ASM
extern "C" void updateWidget__17cFEStateCharSetup(void* self);


/**
 * Creates the rider-details screen "154rider_details" and shows the player's character.
 *
 * Runs cFEStateCharSetup::updateWidget, reloads the player table (the interface's slot 2, discard), sets up the user's
 * front-end rider with the player's character, calls cSSXAudio::SetFrontEndMusicMode with 1, and sets +0x50 when the character
 * has any cheat characters unlocked (cBERewardInterface::getNumOwnedCheatChars).
 */
void cFEStateRiderDetail::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("154rider_details"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    updateWidget__17cFEStateCharSetup(this);
    cBENewPlayerInterface* pi = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int charID = pi->getPlayerCharID(mUserNum);
    pi->discard();
    SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 0);
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, charID, 0);
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(1);
    mbCheatCharEnable = 1;
    if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, charID) == 0) {
        mbCheatCharEnable = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderdetail", onGainFocus__19cFEStateRiderDetailP8cUIState);
#ifdef SKIP_ASM
extern "C" cUIThing* getObjectByHashName__9cUIScreenUi(void* self, int hash);

static inline void showObj_001833D0(void* self, char* name, int id)
{
    cUIThing* obj = getObjectByHashName__9cUIScreenUi(*(void**)((char*)self + 0x40), GetHashValue32(name));
    if (obj != 0) {
        obj->setVisible(1);
        obj->mMiscData = id;
    }
}

/**
 * Gives focus to the rider detail screen: shows its five option objects and tags them, then runs the base
 * handler.
 *
 * Each of "Option_1" to "Option_5" found on the screen (+0x40) is made visible (setVisible, slot 9) and gets 5
 * to 9 in mMiscData (+0x18). Then calls cFEState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState), passed on to cFEState::onGainFocus()
 */
void cFEStateRiderDetail::onGainFocus(cUIState* pPrevState)
{
    showObj_001833D0(this, "Option_1", 5);
    showObj_001833D0(this, "Option_2", 6);
    showObj_001833D0(this, "Option_3", 7);
    showObj_001833D0(this, "Option_4", 8);
    showObj_001833D0(this, "Option_5", 9);
    cFEState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festateriderdetail", onPreRender2D__19cFEStateRiderDetail);
#ifdef SKIP_ASM
extern "C" void DisableTextWidget(void* obj);

/**
 * Greys out "Option_2" (the cheat characters) when the character has none unlocked (+0x50 is 0).
 *
 * DisableTextWidget disables the widget and caps its alpha at 0.5.
 */
void cFEStateRiderDetail::onPreRender2D()
{
    if (mbCheatCharEnable == 0) {
        void* obj = mpScreen->getObjectByHashName(GetHashValue32("Option_2"));
        if (obj != 0) {
            DisableTextWidget(obj);
        }
    }
}
#endif


//100%
INCLUDE_ASM("fe/festateriderdetail", onRender2D__19cFEStateRiderDetail);
#ifdef SKIP_ASM
/**
 * Renders the rider-detail state's 2D layer with the shared UI-state render routine cUIState::onRender2D().
 */
void cFEStateRiderDetail::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festateriderdetail", onUpdate__19cFEStateRiderDetail);
#ifdef SKIP_ASM
extern "C" void updateCharacter3DPos__17cFEStateCharSetup(void*);

/**
 * Updates the rider-detail state: runs the base UI-state update, then poses the front-end rider model.
 *
 * cUIState::onUpdate() is the base UI-state update, which dispatches controller input to the state and its screens.
 * cFEStateCharSetup::updateCharacter3DPos() (shared with the character-setup state) places the loaded rider model and, when the state asks
 * for it, restarts its animation.
 */
void cFEStateRiderDetail::onUpdate()
{
    cUIState::onUpdate();
    updateCharacter3DPos__17cFEStateCharSetup(this);
}
#endif

//100%
INCLUDE_ASM("fe/festateriderdetail", onPopupEvent__19cFEStateRiderDetailP8cUIStateUi);
#ifdef SKIP_ASM
extern "C" void show3DCharacter__17cFEStateCharSetupi(void* self, int a1);


static inline int Is_001835F8(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Takes the result of the rider-details popups when one closes (kONPOPUPDESTROY): a cheat character or a name.
 *
 * From "131cheat_char" a confirmed choice (+0x74) is stored in the player table (cBENewPlayerInterface::setPlayerCheatCharID) and
 * committed; from the keyboard (hash name 0) an accepted, non-empty text becomes the player's name
 * (cBENewPlayerInterface::setPlayerName). Then cFEStateCharSetup::show3DCharacter with 1.
 *
 * @param item  the popup that sent the event
 * @param msg  the popup event; only 0x16 is handled
 */
void cFEStateRiderDetail::onPopupEvent(cUIState* item, unsigned int msg)
{
    cBENewPlayerInterface* pi = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    if (msg == cUIState::kONPOPUPDESTROY) {
        if (Is_001835F8(item->mHashName, "131cheat_char")) {
            int cheatCharId = ((cFEStateCheatCharSelect*)item)->mCheatCharID;
            if (((cFEStateCheatCharSelect*)item)->mDone != 0) {
                cBENewPlayerInterface* pi2 = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
                pi2->setPlayerCheatCharID(mUserNum, cheatCharId);
                pi2->submit();
            }
        } else if (item->mHashName == 0) {
            char* name = ((cKeyboardPopup*)item)->mszEditString;
            if (((cKeyboardPopup*)item)->mbAcceptText != 0 && strlen(name) != 0) {
                pi->setPlayerName(mUserNum, name);
                pi->submit();
            }
        }
        show3DCharacter__17cFEStateCharSetupi(this, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderdetail", onWidgetEvent__19cFEStateRiderDetailP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the rider-details options: edit the name, pick a cheat character, other screens, back and options.
 *
 * kONNEXT on option 8 opens an 8-character keyboard (several symbol keys excluded) holding the player's name;
 * on option 6 it opens "cFEStateCheatCharSelect" when the character has cheat characters; other options push
 * the custom interface's next state. kONPREV pushes the previous state; kONOPTION opens "FEOptions" (mode 1).
 *
 * @param item  the widget (ignored when 0); its mMiscData is the option
 * @param msg  the widget event
 */
void cFEStateRiderDetail::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((char*)item) == 0) return;
    switch (msg) {
    case cUIState::kONNEXT: {
        int sub = item->mMiscData;
        if (sub == 8) {
            cKeyboardPopup* w = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, 0xF);
            w->miCurrentKey = 55;
            w->setMaxCharacters(8);
            w->setIncludeKey(75, 1, eKeyStateType_Both);
            w->mbDisableForFirst = 1;
            w->setDisableShiftNumbers(1);
            w->setIncludeKey(0xE, 0, eKeyStateType_Both);
            w->setIncludeKey(39, 0, eKeyStateType_Both);
            w->setIncludeKey(40, 0, eKeyStateType_Both);
            w->setIncludeKey(52, 0, eKeyStateType_Both);
            w->setIncludeKey(26, 0, eKeyStateType_Both);
            w->setIncludeKey(25, 0, eKeyStateType_Both);
            w->setIncludeKey(53, 0, eKeyStateType_Both);
            w->setIncludeKey(0x40, 0, eKeyStateType_Both);
            w->setIncludeKey(65, 0, eKeyStateType_Both);
            w->setIncludeKey(66, 0, eKeyStateType_Both);
            mpEngine->mStateStack.pushPopup(w);
            w->setInputText(((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerName(mUserNum));
            show3DCharacter__17cFEStateCharSetupi(((char*)this), 0);
        } else if (sub == 6) {
            int cid = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
            if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, cid) > 0) {
                cFEStateCheatCharSelect* w = new ("cFEStateCheatCharSelect", 0, 0)
                    cFEStateCheatCharSelect(mpEngine, this, mUserNum, cid);
                w->mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(mUserNum);
                mpEngine->mStateStack.pushPopup(w);
                show3DCharacter__17cFEStateCharSetupi(((char*)this), 0);
            }
        } else {
            cUICustomInterface* obj = mpEngine->mpCustom;
            void* nextState = obj->getNextState((cUIState*)this, sub);
            if (nextState != 0) {
                mpEngine->mStateStack.push((cUIState*)nextState);
            }
        }
        show3DCharacter__17cFEStateCharSetupi(((char*)this), 0);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
            show3DCharacter__17cFEStateCharSetupi(((char*)this), 0);
        }
        break;
    }
    case cUIState::kONOPTION: {
        cUIState* w = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
        w->mAttrState = (w->mAttrState & ~0x3F00) | 0x100; // tAttrState mMode (bits 8-13) = 1
        mpEngine->mStateStack.pushSpecial(w, false, false);
        break;
    }
    }
}
#endif
