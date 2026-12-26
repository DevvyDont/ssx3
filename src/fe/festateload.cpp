#include "common.h"
#include "ui/uiengine.h"
#include "ui/uimenu.h"
#include "fe/festate.h"
#include "fe/festateload.h"
#include "ui/uiicon.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uithing.h"
#include "fe/festatecredits.h"
#include "render/ps2graphicsman.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "movie/mcoverlaymanager.h"
#include "fe/fecustom.h"
#include "fe/festatememcard.h"
#include "main/ssxapp.h"
#include "fe/festatetransition.h"
#include "pc_hook.h"
#include "fe/festatenet.h"
#include "fe/uitemplatemap.h"

//100%
INCLUDE_ASM("fe/festateload", __19cFEStateEventSelectP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the event-select state with an engine, as built by the state factory (cFECustom_getNextState).
 *
 * Builds the UI state (cUIState_cUIState with @p engine), sets state id 19 and the cFEStateEventSelect_vtbl vtable, and
 * calls cUITemplate_MAP::init on +0x48 (its definition takes no argument and, for map styles 2 and up, sets
 * cUITemplate_MAP_mPeak to the current race location's peak). cFEStateEventSelect::cFEStateEventSelect is the
 * null-engine variant of this constructor, which does not set the state id.
 *
 * @param engine  the UI engine
 */
cFEStateEventSelect::cFEStateEventSelect(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 19;
    mMap.init();
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onCreateScreen__19cFEStateEventSelect);
#ifdef SKIP_ASM
/**
 * Creates the event-select screens "Map" and "femap_template" and sets up the map template.
 *
 * Only "Map" is kept in the state's screen pointer. Clears cUITemplate_MAP::mMapStyle, then runs
 * cUITemplate_MAP::onCreateScreen() on the template at +0x48.
 */
void cFEStateEventSelect::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("Map"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    engine = mpEngine;
    screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("femap_template"), 0);
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIScreen* main = mpScreen;
    cUITemplate_MAP::mMapStyle = 0;
    mMap.onCreateScreen(main, this);
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onWidgetCreate__19cFEStateEventSelectP8cUIThing);
#ifdef SKIP_ASM
/**
 * Forwards widget creation to the embedded map template at +0x48 (cUITemplate_MAP::onWidgetCreate()).
 *
 * Sits in the onWidgetCreate slot of cFEStateEventSelect_vtbl; cUITemplate_MAP::onWidgetCreate() selects the peak in
 * the "SP_PeakList" menu.
 *
 * @param widget  the widget being created
 */
void cFEStateEventSelect::onWidgetCreate(cUIThing* widget)
{
    mMap.onWidgetCreate(widget);
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onGainTransition__19cFEStateEventSelectb);
#ifdef SKIP_ASM
/**
 * Forwards the gain-transition event to the event select state's map template (+0x48).
 *
 * @param on  the first-time flag, passed on
 * @return cUITemplate_MAP::onGainTransition()'s result
 */
bool cFEStateEventSelect::onGainTransition(bool on)
{
    return mMap.onGainTransition(on);
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onGainFocus__19cFEStateEventSelectP8cUIState);
#ifdef SKIP_ASM
extern "C" void* onGainFocus__8cUIStateP8cUIState(void* self);

/**
 * Gives focus to the event select state: runs cUIState::onGainFocus(), then the map template's (+0x48) handler.
 */
void cFEStateEventSelect::onGainFocus(cUIState*)
{
    onGainFocus__8cUIStateP8cUIState(this);
    mMap.onGainFocus();
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onDestroyScreen__19cFEStateEventSelect);
#ifdef SKIP_ASM
/**
 * Destroys the event select state's screens, then tears down its map template (+0x48).
 *
 * After cUIState::onDestroyScreen(), cUITemplate_MAP::onDestroyScreen() unloads the template's async file, removes the PDA template
 * in map states 1, 3 and 4, and calls cSSXAudio::LeaveMapScreen() on the audio object with 0.
 */
void cFEStateEventSelect::onDestroyScreen()
{
    // retail calls cUIState::onDestroyScreen directly (not virtually)
    cUIState::onDestroyScreen();
    mMap.onDestroyScreen();
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onWidgetEvent__19cFEStateEventSelectP8cUIThingUi);
#ifdef SKIP_ASM
static inline int IsQuick1867A8() { return cFEStateNet::fePath == 1; }

static inline void PlayIntro1867A8(void* vself)
{
    cFEStateEventSelect* self = (cFEStateEventSelect*)vself;
    int f = self->mpScreen->getFrameByLabel(GetHashValue32("TransitionOut"));
    if (f != 0xFFFF) {
        self->mpScreen->playFrame(f, 1);
    }
}

static inline void Opened1867A8(void* vself, void* item)
{
    cFEStateEventSelect* self = (cFEStateEventSelect*)vself;
    if (item != 0) {
        // The FE engine's custom interface is the cFECustom that cRealFE creates
        cFEStateTransition* c = static_cast<cFECustom*>(self->mpEngine->mpCustom)->mpTransitionState;
        if (c != 0) {
            c->handleEvent(1, 0);
        }
        PlayIntro1867A8(self);
        self->mpEngine->mStateStack.push((cUIState*)item);
    }
}

/**
 * Handles widget events for the event-select map screen, moving to the next or previous state on accept or back.
 *
 * Every event first goes to the embedded map template's handler, cUITemplate_MAP_onWidgetEvent() on +0x48. For kONNEXT
 * (accept) or 6 (back) that the template answers with 1: online (cFEStateNet::fePath == 1) it plays the screen's
 * "TransitionOut" frame and pops this state (cUIStateStack::pop() with count 1 on the engine's state stack, mpEngine
 * +0x18); otherwise it asks the engine's FE custom object for a state (cFECustom_getNextState(), slot 4, for 5;
 * cFECustom_getPrevState(), slot 5, for 6) with the widget's id (+0x18) and, when one comes back, calls handleEvent
 * (slot 24) with (1, 0) on the state at the custom object's +0x10, plays "TransitionOut" and pushes the new state.
 *
 * @param obj  the widget
 * @param msg  the widget event (5 accept, 6 back)
 */
void cFEStateEventSelect::onWidgetEvent(cUIThing* obj, unsigned int msg)
{
    if (PC_HOOK_HANDLED(track_packs_select, this, obj, msg))
        return;                             // PC: the "Track Packs" row opens its browser (pc/fe/trackpacks.cpp)
    if (msg == cUIState::kONNEXT) {
        if (cUITemplate_MAP_onWidgetEvent((char*)&mMap, obj, cUIState::kONNEXT) == 1) {
            if (IsQuick1867A8()) {
                PlayIntro1867A8(this);
                mpEngine->mStateStack.pop(1);
            } else {
                cUICustomInterface* feCustom = mpEngine->mpCustom;
                Opened1867A8(this, feCustom->getNextState(this, obj->mMiscData));
            }
        }
    } else if (msg == cUIState::kONPREV) {
        if (cUITemplate_MAP_onWidgetEvent((char*)&mMap, obj, cUIState::kONPREV) == 1) {
            if (IsQuick1867A8()) {
                PlayIntro1867A8(this);
                mpEngine->mStateStack.pop(1);
            } else {
                cUICustomInterface* feCustom = mpEngine->mpCustom;
                Opened1867A8(this, feCustom->getPrevState(this, obj->mMiscData));
            }
        }
    } else {
        cUITemplate_MAP_onWidgetEvent((char*)&mMap, obj, msg);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onWidgetMenu__19cFEStateEventSelectP7cUIMenuUiUi);
#ifdef SKIP_ASM
/**
 * Answers a menu event for the event-select screen with 257 when the map template accepts it, else 0.
 *
 * The map template's filter (mMap.onWidgetMenu(), cUITemplate_MAP::onWidgetMenu) rejects events 6, 8 and 9.
 *
 * @param menu  the menu
 * @param event  the menu event
 * @return 257 (0x101) when cUITemplate_MAP::onWidgetMenu() returns non-zero, else 0
 */
int cFEStateEventSelect::onWidgetMenu(cUIMenu* menu, unsigned int event, unsigned int)
{
    if (mMap.onWidgetMenu(menu, event) != 0) {
        return 257;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onInputBegin__19cFEStateEventSelectP8cUIInput);
#ifdef SKIP_ASM
/**
 * Passes the start of input handling to the map template (mMap) through cUITemplate_MAP::onInputBegin(), which returns
 * false.
 *
 * @param input  the input, passed on to the template
 * @return the template's result
 */
bool cFEStateEventSelect::onInputBegin(cUIInput* input)
{
    return mMap.onInputBegin(input);
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onInputAlways__19cFEStateEventSelectP8cUIInput);
#ifdef SKIP_ASM
/**
 * Passes the always-on input to the map template (+0x48), then to cUIState's handler.
 *
 * @param pInput  the input object
 */
void cFEStateEventSelect::onInputAlways(cUIInput* pInput)
{
    mMap.onInputAlways(pInput);
    cUIState::onInputAlways(pInput);
}
#endif

//100%
INCLUDE_ASM("fe/festateload", onUpdate__19cFEStateEventSelect);
#ifdef SKIP_ASM
/**
 * Per-frame update of the event select screen: the base UI state update, then the map template's.
 *
 * Calls cUIState::onUpdate() and then cUITemplate_MAP::onUpdate() on the template embedded at +0x48.
 */
void cFEStateEventSelect::onUpdate()
{
    cUIState::onUpdate();
    mMap.onUpdate();
}
#endif
