#include "common.h"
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
#include "fe/festatenet.h"
#include "online/buddyman.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memnew.h"
#include "fe/fereal.h"
#include "fe/festatebigradio.h"
#include "fe/festateoptions.h"
#include "fe/festatevideoplayer.h"

//100%
INCLUDE_ASM("fe/festatebonusmaterial", __21cFEStateBonusMaterialP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the front end's bonus material state: the cUIState constructor (cUIState_cUIState) with @p engine, the
 * vtable cFEStateBonusMaterial_vtbl and mHashName 5.
 *
 * @param engine  the UI engine
 */
cFEStateBonusMaterial::cFEStateBonusMaterial(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 5;
}
#endif

//100%
INCLUDE_ASM("fe/festatebonusmaterial", onCreateScreen__21cFEStateBonusMaterial);
#ifdef SKIP_ASM
/**
 * Creates the bonus material screen ("146Bonusmat") and plays its first frame.
 */
void cFEStateBonusMaterial::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("146Bonusmat"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebonusmaterial", onWidgetCreate__21cFEStateBonusMaterialP8cUIThing);
#ifdef SKIP_ASM
/**
 * Numbers the bonus material entries "1", "2" and "3" as 0-2.
 *
 * @param menu  the widget being created
 */
void cFEStateBonusMaterial::onWidgetCreate(cUIThing* menu)
{
    int menuHash = menu->mHashName;
    if (menuHash == GetHashValue32("1")) {
        menu->mMiscData = 0;
    }
    menuHash = menu->mHashName;
    if (menuHash == GetHashValue32("2")) {
        menu->mMiscData = 1;
    }
    menuHash = menu->mHashName;
    if (menuHash == GetHashValue32("3")) {
        menu->mMiscData = 2;
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatebonusmaterial", onWidgetMenu__21cFEStateBonusMaterialP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Swallows menu events 8 and 9 on the bonus material screen.
 *
 * @param menu  the menu (On Tour cUIMenu* pMenu), unused
 * @param key  menu event number (On Tour Event)
 * @return 0x100 for events 8 and 9, otherwise 0x101
 */
// Key filter: keys 8 and 9 return 0x100, every other key 0x101.
int cFEStateBonusMaterial::onWidgetMenu(cUIMenu* menu, unsigned int key, unsigned int)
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
INCLUDE_ASM("fe/festatebonusmaterial", onGainFocus__21cFEStateBonusMaterialP8cUIState);
#ifdef SKIP_ASM
/**
 * Gives the bonus-material state focus using the base cUIState::onGainFocus().
 *
 * @param pPrevState  the state that had focus before, passed on
 */
void cFEStateBonusMaterial::onGainFocus(cUIState* pPrevState)
{
    cUIState::onGainFocus(pPrevState);
}
#endif

//100%
INCLUDE_ASM("fe/festatebonusmaterial", onWidgetEvent__21cFEStateBonusMaterialP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * Plays the selected bonus video in a cFEStateVideoPlayer popup, or on kONPREV pushes the factory's state.
 *
 * @param item  the entry (its index at +0x18 picks the video from cFEStateBonusMaterial::videoFiles), or 0
 * @param event  widget event number (On Tour Event)
 */
void cFEStateBonusMaterial::onWidgetEvent(cUIThing* item, unsigned int event)
{
    if (((void*)item) == 0)
        return;
    switch (event) {
    case cUIState::kONSELECT:
        break;
    case cUIState::kONNEXT: {
        cFEStateVideoPlayer* popup = new ("cFEStateVideoPlayer", 0, 0) cFEStateVideoPlayer(mpEngine, this, mUserNum);
        popup->setVideoSourceFiles(cFEStateBonusMaterial::videoFiles[item->mMiscData], 0);
        mpEngine->mStateStack.pushPopup((cUIState*)popup);
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* factory = (cUICustomInterface*)((char*)mpEngine->mpCustom);
        void* nextState = factory->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0)
            mpEngine->mStateStack.push((cUIState*)nextState);
        break;
    }
    }
}
#endif
