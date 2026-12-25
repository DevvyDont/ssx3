#include "common.h"
#include "fe/festatetransition.h"
#include "fe/feinput.h"
#include "be/beintoption.h"
#include "sound/ssxaudio.h"
#include "bx/appman.h"
#include "fe/fesound.h"
#include "fe/festateselectmp.h"
#include "fe/fereal.h"
#include "fe/fecustom.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "be/beintnewrace.h"
#include "main/ssxapp.h"
#include "main/loadscreens.h"
#include "fe/festatebigradio.h"     // cFEStateRequestLine (its size: the host's holds 128 songs)
#include "be/beintnetwork.h"
#include "fe/festatenet.h"
#include "fe/festatetitle.h"
#include "util/locale.h"
#include "bx/bxutil.h"
#include "fe/fepopupselectmultiplayermode.h"
#include "fe/festateaudiooptions.h"
#include "fe/festatebonusmaterial.h"
#include "fe/festatebuyattrib.h"
#include "fe/festatecareerstats.h"
#include "fe/festatecharselect.h"
#include "fe/festatecharsetup.h"
#include "fe/festatecredits.h"
#include "fe/festateload.h"
#include "fe/festatelodge.h"
#include "fe/festatelodgeriderdetail.h"
#include "fe/festatemainmenu.h"
#include "fe/festatemountainroom.h"
#include "fe/festatempcircuit.h"
#include "fe/festatenetconfig.h"
#include "fe/festatenetssxworld.h"
#include "fe/festateonlinemainmenu.h"
#include "fe/festateoptions.h"
#include "fe/festateoptionsgame.h"
#include "fe/festateoptionshud.h"
#include "fe/festateoptionssound.h"
#include "fe/festatepeakroom.h"
#include "fe/festateprofile.h"
#include "fe/festaterelogin.h"
#include "fe/festaterewards.h"
#include "fe/festaterewardsroom.h"
#include "fe/festateriderbio.h"
#include "fe/festateruleselect.h"
#include "fe/festatetrophyroom.h"
#include "fe/festateubertrick.h"
#include "ui/uithing.h"
#include "ui/uiscreen.h"

//100%
INCLUDE_ASM("fe/festateselectmp", __29cFEStateSelectMultiplayerModeP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs a select-multiplayer-mode state.
 *
 * Runs the cUIState constructor cUIState_cUIState(owner), sets the state id (+0xC) to 22 and stores
 * cFEStateSelectMultiplayerMode_vtbl.
 *
 * @param owner  the UI engine
 */
cFEStateSelectMultiplayerMode::cFEStateSelectMultiplayerMode(cUIEngine* owner) : cFEState(owner)
{
    mHashName = 22;
}
#endif

//100%
INCLUDE_ASM("fe/festateselectmp", onCreateScreen__29cFEStateSelectMultiplayerMode);
#ifdef SKIP_ASM
/**
 * Builds the select-multiplayer-mode screen: adds "86sel_multi" to the state and plays its frame 0.
 *
 * The new screen is kept in mpScreen (+0x40); the frame is played only when the screen was created.
 */
void cFEStateSelectMultiplayerMode::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("86sel_multi"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateselectmp", onWidgetCreate__29cFEStateSelectMultiplayerModeP8cUIThing);
#ifdef SKIP_ASM
/**
 * Tags the multiplayer-mode choices as they are created: the widget named "1" gets misc data 0, "2" gets 1.
 *
 * The value (mMiscData, +0x18) is what onWidgetEvent() hands to the engine's custom interface.
 *
 * @param item  the widget just created (On Tour pWidget)
 */
void cFEStateSelectMultiplayerMode::onWidgetCreate(cUIThing* item)
{
    int id = item->mHashName;
    if (id == GetHashValue32("1")) {
        item->mMiscData = 0;
    } else {
        int id2 = item->mHashName;
        if (id2 == GetHashValue32("2")) {
            item->mMiscData = 1;
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateselectmp", onWidgetEvent__29cFEStateSelectMultiplayerModeP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Handles the select-multiplayer-mode screen's widget events by moving to the next or previous state.
 *
 * kONNEXT calls the engine's custom interface getNextState (vtable slot 4, cFECustom_getNextState), kONPREV
 * its slot 5 (probably getPrevState), each with this state and the widget's misc data; a state returned is
 * pushed on the engine's state stack (+0x18). A null widget is ignored.
 *
 * @param item  the widget (On Tour pWidget)
 * @param msg  the event (On Tour Event)
 */
void cFEStateSelectMultiplayerMode::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getNextState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = mpEngine->mpCustom;
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    }
}
#endif
