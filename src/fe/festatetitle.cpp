#include "common.h"
#include "vtable.h"
#include "sound/ssxaudio.h"
#include "ui/uiscreen.h"
#include "fe/festatetransition.h"
#include "fe/festatetitle.h"
#include "placementnew.h"
#include "ui/uiengine.h"
#include "bx/bxutil.h"
#include "sound/audiointerface.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "be/beintoption.h"
#include "input/inputpad.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "ui/uitext.h"
#include "fe/festatemainmenu.h"
#include "fe/festatebonusmaterial.h"
#include "be/beintnetwork.h"
#include "main/ssxapp.h"
#include "input/input.h"
#include "ui/uiinput.h"
#include "ui/uimenu.h"
#include "be/beintnewrace.h"
#include "pc_hook.h"
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "bx/memnew.h"
#include "fe/fereal.h"
#include "fe/festatebigradio.h"
#include "fe/festateoptions.h"

//100%
INCLUDE_ASM("fe/festatetitle", cFEStateTitle1__13cFEStateTitleP9cUIEngine);
#ifdef SKIP_ASM
extern "C" void* cUIState_cUIState(void* self);

/**
 * Constructs the title-screen state (allocated as "cFEStateTitle", 76 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState; the engine argument reaches it untouched in the second argument
 * register), stores cFEStateTitle_vtbl, clears +0x48 (On Tour mNumTicksIdle) and sets mHashName to 0.
 *
 * @param engine  the UI engine (on the PS2 it reaches cUIState's constructor in its register)
 * @return @p self
 */
void* cFEStateTitle::cFEStateTitle1(cUIEngine* engine)
{
#if RETAIL_VTABLES
    cUIState_cUIState(this);
    VPTR_OF(cListNode, this) = cFEStateTitle_vtbl;
    mNumTicksIdle = 0;
    mHashName = 0;
    return ((void*)this);
#else
    return new (this) cFEStateTitle(engine);
#endif /* RETAIL_VTABLES */
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: constructs the title-screen state: no idle ticks yet, state id 0.
 *
 * @param engine  the UI engine
 */
cFEStateTitle::cFEStateTitle(cUIEngine* engine) : cFEState(engine)
{
    mNumTicksIdle = 0;
    mHashName = 0;
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("fe/festatetitle", onCreateScreen__13cFEStateTitle);
#ifdef SKIP_ASM
/**
 * Builds the title screen ("06title"), plays its first frame, clears its idle timer and sets the front-end
 * music state to the title (cSSXAudio::SetFrontEndMusicMode(audio, 0)).
 */
void cFEStateTitle::onCreateScreen()
{
    cUIEngine* engine;
    cUIScreen* screen;
    mNumTicksIdle = 0;
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("06title"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cAudioInterface::bxAudio()->SetFrontEndMusicMode(0);
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onGainTransition__13cFEStateTitleb);
#ifdef SKIP_ASM
/**
 * Holds the title's first appearance for 300 calls, then focuses its menu and shows "tReal".
 *
 * The countdown gTitleScreenDelay is global and stays 0 afterwards, so later visits finish at once. "Menu0000" gets
 * setFocus(1) (slot 7) and "tReal" (the Press START text) becomes visible.
 *
 * @return true when the transition is done, false while waiting
 */
bool cFEStateTitle::onGainTransition(bool)
{
    if (gTitleScreenDelay == 0 || --gTitleScreenDelay == 0) {
        cUIThing* uiObj = mpScreen->getObjectByHashName(GetHashValue32("Menu0000"));
        if (uiObj != 0) {
            uiObj->setFocus(1);
        }
        uiObj = mpScreen->getObjectByHashName(GetHashValue32("tReal"));
        if (uiObj != 0) {
            uiObj->setVisible(1);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onUpdate__13cFEStateTitle);
#ifdef SKIP_ASM
static inline int isActive_1948A8(cInputPad* l, int j)
{
    if (j < l->NumButtons) {
        return ((&l->Buttons[0]))[j].IsHeld;
    }
    return 0;
}

/**
 * Counts idle frames on the title screen and requests the attract movie after 1800 of them.
 *
 * After the UI update (cUIState::onUpdate), a held button on either controller's pad (SSXApp->Inputs[i]->Pad) resets
 * the timer (mNumTicksIdle). Past 1800 frames (30 s at 60 Hz) the timer restarts and bit 0x4 of cRealFE::mMovieList
 * is set, which cRealFE::update plays as a skippable movie. The PC port's hook title_update (pc/title.cpp) lets any
 * key, gamepad button or left click continue; the PS2 has none.
 */
void cFEStateTitle::onUpdate()
{
    cUIState::onUpdate();
    PC_HOOK(title_update, this);
    mNumTicksIdle += 1;
    if (mNumTicksIdle > 1800) {
        mNumTicksIdle = 0;
        cRealFE::mMovieList |= 4;
        return;
    }
    int found = 0;
    int i;
    for (i = 0; i < 2; i++) {
        cInputPad* list = SSXApp->Inputs[i]->Pad;
        int n = list->NumButtons;
        if (n != 0) {
            int j;
            for (j = 0; j < n; j++) {
                if (isActive_1948A8(list, j)) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                mNumTicksIdle = 0;
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onPopupEvent__13cFEStateTitleP8cUIStateUi);
#ifdef SKIP_ASM
/**
 * Ignores popup events: the title state's onPopupEvent has an empty body.
 */
void cFEStateTitle::onPopupEvent(cUIState*, unsigned int)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onWidgetCreate__13cFEStateTitleP8cUIThing);
#ifdef SKIP_ASM
/**
 * Gives the title's "tReal" item choice id 0 and silences its error sound (mSound[0] = 0).
 *
 * @param item  the widget being created
 */
void cFEStateTitle::onWidgetCreate(cUIThing* item)
{
    int id = item->mHashName;
    if (id == GetHashValue32("tReal")) {
        item->mMiscData = 0;
        item->setSound(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onWidgetEvent__13cFEStateTitleP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * On Cross / Start, asks the front end for the next state and pushes it.
 *
 * The engine's custom interface (vtable slot 4, On Tour getNextState) gets the item's miscData; a non-null
 * result goes onto the UI state stack.
 *
 * @param msg  the widget (On Tour pWidget), despite the name
 * @param type  the widget event; only kONNEXT acts
 */
void cFEStateTitle::onWidgetEvent(cUIThing* msg, unsigned int type)
{
    if (type == cUIState::kONNEXT) {
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getNextState((cUIState*)this, msg->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatetitle", onWidgetMenu__13cFEStateTitleP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Picks the title menu's button feedback: only Cross plays a sound.
 *
 * @param pMenu  the menu (On Tour pMenu); unused
 * @param Event  the menu event (6 Cross)
 * @return 0x101 (animation and sound) for kONNEXT, else 0x100 (animation only)
 */
int cFEStateTitle::onWidgetMenu(cUIMenu* pMenu, unsigned int Event, unsigned int)
{
    return Event != cUIMenu::kONNEXT ? 0x100 : 257;
}
#endif
