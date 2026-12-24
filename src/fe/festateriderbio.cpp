#include "vtable.h"
#include "common.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "fe/festateoptions.h"
#include "ui/uiengine.h"
#include "fe/ovstatehud.h"
#include "sound/ssxaudio.h"
#include "fe/fereal.h"
#include "fe/keyboardpopup.h"
#include "fe/festatecharselect.h"
#include "fe/festateriderdetail.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "fe/festateubertrick.h"
#include "main/ssxapp.h"
#include "be/be.h"
#include "be/beintreward.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#if !RETAIL_VTABLES
// Host build: the game's tagged operator new (cMemMan_alloc) for the new-expressions below; the PS2 build calls the
// constructors by their C names.
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onCreateScreen);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cFEStateCharSetup_updateWidget(void* self);
extern "C" cSSXAudio* cAudioInterface_bxAudio();


/**
 * Creates the rider-details screen "154rider_details" and shows the player's character.
 *
 * Runs cFEStateCharSetup_updateWidget, reloads the player table (the interface's slot 2, discard), sets up the user's
 * front-end rider with the player's character, calls cSSXAudio_SetFrontEndMusicMode with 1, and sets +0x50 when the character
 * has any cheat characters unlocked (cBERewardInterface_getNumOwnedCheatChars).
 */
void cFEStateRiderDetail::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("154rider_details"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cFEStateCharSetup_updateWidget(this);
    cBENewPlayerInterface* pi = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    int charID = pi->getPlayerCharID(mUserNum);
    pi->discard();
    SSXApp->RealFE->mRiderManager.setHumanVisible(mUserNum, 0);
    SSXApp->RealFE->mRiderManager.setHumanCharacter(mUserNum, charID, 0);
    cAudioInterface_bxAudio()->SetFrontEndMusicMode(1);
    mbCheatCharEnable = 1;
    if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, charID) == 0) {
        mbCheatCharEnable = 0;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onGainFocus);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

static inline void showObj_001833D0(void* self, char* name, int id)
{
    cUIThing* obj = cUIScreen_getObjectByHashName(*(void**)((char*)self + 0x40), GetHashValue32(name));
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
 * to 9 in mMiscData (+0x18). Then calls cFEState_onGainFocus().
 *
 * @param pPrevState  the state that had focus before (On Tour pPrevState), passed on to cFEState_onGainFocus()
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
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onPreRender2D);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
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
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onRender2D__FPv);
#ifdef SKIP_ASM
/**
 * Renders the rider-detail state's 2D layer with the shared UI-state render routine cUIState_onRender2D().
 */
void cFEStateRiderDetail::onRender2D()
{
    cUIState::onRender2D();
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onUpdate);
#ifdef SKIP_ASM
extern "C" void cFEStateCharSetup_updateCharacter3DPos(void*);

/**
 * Updates the rider-detail state: runs the base UI-state update, then poses the front-end rider model.
 *
 * cUIState_onUpdate() is the base UI-state update, which dispatches controller input to the state and its screens.
 * cFEStateCharSetup_updateCharacter3DPos() (shared with the character-setup state) places the loaded rider model and, when the state asks
 * for it, restarts its animation.
 */
void cFEStateRiderDetail::onUpdate()
{
    cUIState::onUpdate();
    cFEStateCharSetup_updateCharacter3DPos(this);
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onPopupEvent);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cFEStateCharSetup_show3DCharacter(void* self, int a1);
extern "C" unsigned int strlen(const char* s);


static inline int Is_001835F8(int id, char* s) { return id == GetHashValue32(s); }

/**
 * Takes the result of the rider-details popups when one closes (kONPOPUPDESTROY): a cheat character or a name.
 *
 * From "131cheat_char" a confirmed choice (+0x74) is stored in the player table (cBENewPlayerInterface_setPlayerCheatCharID) and
 * committed; from the keyboard (hash name 0) an accepted, non-empty text becomes the player's name
 * (cBENewPlayerInterface_setPlayerName). Then cFEStateCharSetup_show3DCharacter with 1.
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
        cFEStateCharSetup_show3DCharacter(this, 1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateRiderDetail_onWidgetEvent);
#ifdef SKIP_ASM
extern "C" void* cMemMan_alloc(int size, const char* tag, unsigned int flags, int d);
extern "C" void* cFEStateCheatCharSelect_cFEStateCheatCharSelect(void* mem, void* engine, void* owner, int rider, int cid);
extern "C" void cFEStateCharSetup_show3DCharacter(void* self, int a1);
extern "C" void* cFEStateOptions_cFEStateOptions1(void* mem, void* engine, int a2);
extern "C" void* cKeyboardPopup_cKeyboardPopup(void* self, void* engine, void* owner, int a3, unsigned char a4);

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
#if RETAIL_VTABLES
            cKeyboardPopup* w = (cKeyboardPopup*)cKeyboardPopup_cKeyboardPopup(
                cMemMan_alloc(1092, "cKeyboardPopup", 0x100, 0), mpEngine, ((char*)this), 0, 0xF);
#else
            cKeyboardPopup* w = new ("cKeyboardPopup", 0x100, 0) cKeyboardPopup(mpEngine, this, 0, 0xF);
#endif /* RETAIL_VTABLES */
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
            cFEStateCharSetup_show3DCharacter(((char*)this), 0);
        } else if (sub == 6) {
            int cid = ((cBENewPlayerInterface*)cBE::getBE()->getInterface(1))->getPlayerCharID(mUserNum);
            if (((cBERewardInterface*)cBE::getBE()->getInterface(13))->getNumOwnedCheatChars(mUserNum, cid) > 0) {
#if RETAIL_VTABLES
                cFEStateCheatCharSelect* w = (cFEStateCheatCharSelect*)cFEStateCheatCharSelect_cFEStateCheatCharSelect(
                    cMemMan_alloc(484, "cFEStateCheatCharSelect", 0, 0), mpEngine, ((char*)this),
                    mUserNum, cid);
#else
                cFEStateCheatCharSelect* w = new ("cFEStateCheatCharSelect", 0, 0)
                    cFEStateCheatCharSelect(mpEngine, this, mUserNum, cid);
#endif /* RETAIL_VTABLES */
                w->mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(mUserNum);
                mpEngine->mStateStack.pushPopup(w);
                cFEStateCharSetup_show3DCharacter(((char*)this), 0);
            }
        } else {
            cUICustomInterface* obj = mpEngine->mpCustom;
            void* nextState = obj->getNextState((cUIState*)this, sub);
            if (nextState != 0) {
                mpEngine->mStateStack.push((cUIState*)nextState);
            }
        }
        cFEStateCharSetup_show3DCharacter(((char*)this), 0);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
            cFEStateCharSetup_show3DCharacter(((char*)this), 0);
        }
        break;
    }
    case cUIState::kONOPTION: {
#if RETAIL_VTABLES
        cUIState* w = (cUIState*)cFEStateOptions_cFEStateOptions1(cMemMan_alloc(84, "FEOptions", 0x100, 0), mpEngine,
                                                                  1);
#else
        cUIState* w = new ("FEOptions", 0x100, 0) cFEStateOptions(mpEngine, 1);
#endif /* RETAIL_VTABLES */
        w->mAttrState = (w->mAttrState & ~0x3F00) | 0x100; // tAttrState mMode (bits 8-13) = 1
        mpEngine->mStateStack.pushSpecial(w, false, false);
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateUberTrick_cFEStateUberTrick);
#ifdef SKIP_ASM

/**
 * Constructs the uber-trick store state for a user (allocated as "cFEStateUberTrick", 0x60 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, stores the vtable cFEStateUberTrick_vtbl and
 * mHashName 18, sets mUserNum to @p userNum and mCtrlBits to that user's controller bits (cFECustom_getPlayerCtrlMask
 * on the engine's front end), and clears the two menu pointers +0x4C and +0x50 (On Tour mpMainMenu, mpTrickMenu) and
 * the rider-shown flag +0x48 (On Tour mbModelVisible).
 *
 * @param engine  the UI engine (only passed on to cUIState's constructor)
 * @param userNum  the user number
 */
cFEStateUberTrick::cFEStateUberTrick(cUIEngine* engine, signed char userNum) : cFEState(engine)
{
    signed char idx = userNum;
    mHashName = 18;
    mUserNum = idx;
    mCtrlBits = ((cFECustom*)mpEngine->mpCustom)->getPlayerCtrlMask(idx);
    mpMainMenu = 0;
    mpTrickMenu = 0;
    mbModelVisible = 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateUberTrick_activateMainMenu);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

/**
 * Switches the uber-trick screen's highlight and help text to the category menu.
 *
 * On mpScreen it hides "hilite_right" and "helptext_custom" and shows "hilite_left" and "helptext_choose"
 * (setVisible, vtable slot 9); objects that are missing are skipped. cFEStateUberTrick_activateTrickMenu does the opposite. Called when the
 * state gains focus (cFEStateUberTrick_onGainFocus) and when the trick menu is left (event 6 in cFEStateUberTrick_onWidgetEvent).
 */
void cFEStateUberTrick::activateMainMenu()
{
    cUIThing* hiliteRight = mpScreen->getObjectByHashName(GetHashValue32("hilite right"));
    if (hiliteRight != 0) {
        hiliteRight->setVisible(0);
    }
    cUIThing* hiliteLeft = mpScreen->getObjectByHashName(GetHashValue32("hilite left"));
    if (hiliteLeft != 0) {
        hiliteLeft->setVisible(1);
    }
    cUIThing* helpChoose = mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
    if (helpChoose != 0) {
        helpChoose->setVisible(1);
    }
    cUIThing* helpCustom = mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
    if (helpCustom != 0) {
        helpCustom->setVisible(0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", cFEStateUberTrick_activateTrickMenu);
#ifdef SKIP_ASM
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);

/**
 * Switches the uber-trick screen's highlight and help text to the trick menu.
 *
 * On mpScreen it shows "hilite_right" and "helptext_custom" and hides "hilite_left" and "helptext_choose"
 * (setVisible, vtable slot 9); objects that are missing are skipped. cFEStateUberTrick_activateMainMenu does the opposite. Called when a
 * category is accepted (event 5 in cFEStateUberTrick_onWidgetEvent).
 */
void cFEStateUberTrick::activateTrickMenu()
{
    cUIThing* hiliteRight = mpScreen->getObjectByHashName(GetHashValue32("hilite right"));
    if (hiliteRight != 0) {
        hiliteRight->setVisible(1);
    }
    cUIThing* hiliteLeft = mpScreen->getObjectByHashName(GetHashValue32("hilite left"));
    if (hiliteLeft != 0) {
        hiliteLeft->setVisible(0);
    }
    cUIThing* helpChoose = mpScreen->getObjectByHashName(GetHashValue32("helptext_choose"));
    if (helpChoose != 0) {
        helpChoose->setVisible(0);
    }
    cUIThing* helpCustom = mpScreen->getObjectByHashName(GetHashValue32("helptext_custom"));
    if (helpCustom != 0) {
        helpCustom->setVisible(1);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateriderbio", fitThingToTexture);
#ifdef SKIP_ASM

/**
 * Sizes a UI object to a texture element and shows it, or hides the object when there is no element.
 *
 * With @p rect it reads the object's size (getSize, vtable slot 20), sets x to (mRight - mLeft) * 256 * @p scale and y
 * to (mBottom - mTop) * 256 * @p scale from the cTextureElement (+0x14, +0x10, +0x18, +0xC), writes the size back
 * (setSize, slot 21) and shows the object (setVisible(1), slot 9). A null @p rect only hides it (setVisible(0)).
 * cFEStateUberTrick_updateTrickMenu uses it for the uber-trick screen's "InstBtn" button icons with scale 0.8.
 *
 * @param rect  the texture element (cTextureElement), or 0
 * @param scale  size factor on top of 256 per texture-coordinate unit
 */
extern "C" void fitThingToTexture(cUIThing* self, cTextureElement* rect, float scale)
{
    if (((void*)rect)) {
        t3Vector pos;
        self->getSize(&pos);
        float k = scale * 256.0f;
        pos.x = (rect->mRight - rect->mLeft) * k;
        pos.y = (rect->mBottom - rect->mTop) * k;
        self->setSize(pos);
        self->setVisible(1);
    } else {
        self->setVisible(0);
    }
}
#endif

