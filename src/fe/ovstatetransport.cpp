#include "common.h"
#include "ui/uiengine.h"
#include "sound/ssxaudio.h"
#include "fe/uitemplatemap.h"
#include "ui/uistate.h"
#include "fe/ovstatetransport.h"
#include "main/ssxapp.h"
#include "util/locale.h"
#include "ui/uithing.h"
#include "ui/uiicon.h"
#include "ui/uimenu.h"
#include "ui/uiinput.h"
#include "ui/uitext.h"
#include "be/beintnewrace.h"
#include "be/beintmission.h"
#include "be/beintplayer.h"
#include "be/beintscore.h"
#include "ui/uiscreen.h"
#include "be/belibrary.h"
#include "bx/bxutil.h"
#include "fe/festatecharequip.h"
#include "fe/ovstate.h"
#include "fe/ovstatemap.h"
#include "fe/ovstatepause.h"
#include "util/bxps2memcard.h"

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onCreateScreen__18cOVState_TRANSPORT);
#ifdef SKIP_ASM
/**
 * Builds the transport overlay's screen: adds the "Map" screen, plays its frame 0, then runs the overlay and
 * map-template screen setup.
 *
 * Adds the screen with cUIEngine_addScreenByHashName on mpEngine and keeps it in mpScreen, plays frame 0 when it
 * exists, calls cOVState::onCreateScreen and then cUITemplate_MAP::onCreateScreen for the template embedded at +0x9C
 * with mpScreen and this state. It is the onCreateScreen slot (+0x24) of cOVState_TRANSPORT_vtbl, the vtable of overlay
 * 33 (cOVStateManager_triggerOverlay), whose template cUITemplate_MAP::init initialises.
 */
void cOVState_TRANSPORT::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("Map"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    mMap.onCreateScreen(mpScreen, (cUIState*)this);
}
#endif

//99.29%
INCLUDE_ASM("fe/ovstatetransport", onWidgetCreate__18cOVState_TRANSPORTP8cUIThing);
#ifdef SKIP_ASM
/**
 * Transport overlay's widget-create hook: forwards to the embedded map template (cUITemplate_MAP::onWidgetCreate on +0x9C).
 *
 * @param widget  the widget being created
 */
void cOVState_TRANSPORT::onWidgetCreate(cUIThing* widget)
{
    mMap.onWidgetCreate(widget);
}
#endif

//99.29%
INCLUDE_ASM("fe/ovstatetransport", onGainTransition__18cOVState_TRANSPORTb);
#ifdef SKIP_ASM
/**
 * Transport overlay's gain-transition hook: forwards to the embedded map template (cUITemplate_MAP::onGainTransition on
 * +0x9C).
 *
 * @param on  the first-time flag, passed on
 * @return the template's result
 */
bool cOVState_TRANSPORT::onGainTransition(bool on)
{
    return mMap.onGainTransition(on);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onGainFocus__18cOVState_TRANSPORTP8cUIState);
#ifdef SKIP_ASM
extern "C" void onGainFocus__8cUIStateP8cUIState(void* self);

/**
 * Transport overlay's gain-focus hook: runs cUIState::onGainFocus, then cUITemplate_MAP::onGainFocus for the template
 * at
 * +0x9C.
 */
void cOVState_TRANSPORT::onGainFocus(cUIState*)
{
    onGainFocus__8cUIStateP8cUIState(this);
    mMap.onGainFocus();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onDestroyScreen__18cOVState_TRANSPORT);
#ifdef SKIP_ASM
/**
 * Transport overlay's screen teardown: tears down the map template at +0x9C (cUITemplate_MAP::onDestroyScreen), then runs
 * cOVState::onDestroyScreen.
 */
void cOVState_TRANSPORT::onDestroyScreen()
{
    mMap.onDestroyScreen();
    cOVState::onDestroyScreen();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onWidgetEvent__18cOVState_TRANSPORTP8cUIThingUi);
#ifdef SKIP_ASM
// PORT: returns int (value unused here); the int return type keeps the target's register choice after the call.

/**
 * Transport overlay's widget handler: when the map template reports a pick (cUITemplate_MAP_onWidgetEvent returns 1),
 * closes the overlay.
 *
 * Then pops one state from mpEngine's state stack (cUIStateStack::pop, On Tour cUIStateStack::pop) and sets mode 7 plus the
 * pending-delete bit in mAttrState (bits 8-13 = 7, bit 7 set). The template call gets the template (+0x9C) and the
 * widget and event, passed on.
 *
 * @param pWidget  the widget the event came from
 * @param Event  the event
 */
void cOVState_TRANSPORT::onWidgetEvent(cUIThing* pWidget, unsigned int Event)
{
    if (cUITemplate_MAP_onWidgetEvent(&mMap, pWidget, Event) == 1) {
        mpEngine->mStateStack.pop(1);
        mAttrState = (mAttrState & ~0x3F00) | 0x780;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onWidgetMenu__18cOVState_TRANSPORTP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Transport overlay's menu-event filter: forwards to the map template's filter (cUITemplate_MAP::onWidgetMenu) and returns 0x101 when
 * that one returns nonzero, else 0.
 *
 * @param menu  the menu, passed on
 * @param event  the menu event, passed on
 * @return 0x101 or 0
 */
int cOVState_TRANSPORT::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    if (mMap.onWidgetMenu(menu, event) != 0) {
        return 257;
    }
    return 0;
}
#endif

//99.29% - identical instructions; jal addend differs only because the
// callee sits at a different .text offset in our object than in the target
INCLUDE_ASM("fe/ovstatetransport", onInputBegin__18cOVState_TRANSPORTP8cUIInput);
#ifdef SKIP_ASM
/**
 * Transport overlay's input hook: returns the map template's (cUITemplate_MAP::onInputBegin on mMap).
 *
 * @param input  the input, passed on to the template
 * @return the template's result
 */
bool cOVState_TRANSPORT::onInputBegin(cUIInput* input)
{
    return mMap.onInputBegin(input);
}
#endif

//99.29%
INCLUDE_ASM("fe/ovstatetransport", onInputAlways__18cOVState_TRANSPORTP8cUIInput);
#ifdef SKIP_ASM
/**
 * Transport overlay's every-frame input hook: forwards to cUITemplate_MAP::onInputAlways for the template at +0x9C.
 *
 * @param input  the frame's input
 */
void cOVState_TRANSPORT::onInputAlways(cUIInput* input)
{
    mMap.onInputAlways(input);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatetransport", onUpdate__18cOVState_TRANSPORT);
#ifdef SKIP_ASM
/**
 * Transport overlay's update: runs cOVState::onUpdate, then cUITemplate_MAP::onUpdate for the template at +0x9C.
 */
void cOVState_TRANSPORT::onUpdate()
{
    cOVState::onUpdate();
    mMap.onUpdate();
}
#endif
