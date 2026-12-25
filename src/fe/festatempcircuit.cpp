#include "common.h"
#include "ui/uiengine.h"
#include "fe/festateselectmp.h"
#include "ui/uithing.h"
#include "fe/festatempcircuit.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "be/be.h"
#include "be/beintplayer.h"

//100%
INCLUDE_ASM("fe/festatempcircuit", __17cFEStateMPCircuitP9cUIEngine);
#ifdef SKIP_ASM
/**
 * Constructs the multiplayer circuit state (allocated as "cFEStateMPCircuit", 72 bytes).
 *
 * Runs cUIState's constructor (cUIState_cUIState) with @p engine, then stores cFEStateMPCircuit_vtbl and mHashName 23.
 *
 * @param engine  the UI engine
 */
cFEStateMPCircuit::cFEStateMPCircuit(cUIEngine* engine) : cFEState(engine)
{
    mHashName = 23;
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", onCreateScreen__17cFEStateMPCircuit);
#ifdef SKIP_ASM
// PORT: cFEStateMPCircuit::initCircuitList is called with (self, obj) here; bind the 2-arg form to that symbol.
void cFEStateMPCircuit_initCircuitList_2(void* self, void* obj) __asm__("initCircuitList__17cFEStateMPCircuit");

/**
 * Creates the multiplayer circuit select screen ("108cct_select") and sets up its "ListBox".
 *
 * Sets the list box's flag 0x80, clears flag 1, and fills it with cFEStateMPCircuit::initCircuitList().
 */
void cFEStateMPCircuit::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("108cct_select"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cUIThing* obj = (cUIThing*)mpScreen->getObjectByHashName(GetHashValue32("ListBox"));
    if (((void*)obj) != 0) {
        obj->mAttr.mOrientation = cUIThing::kORIENTATION_HORIZONTAL;
        obj->mAttr.mWrap = true;
        cFEStateMPCircuit_initCircuitList_2(this, obj);
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", onWidgetCreate__17cFEStateMPCircuitP8cUIThing);
#ifdef SKIP_ASM
/**
 * Does nothing: the multiplayer-circuit state's onWidgetCreate has an empty body.
 */
void cFEStateMPCircuit::onWidgetCreate(cUIThing*)
{
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", onGainFocus__17cFEStateMPCircuitP8cUIState);
#ifdef SKIP_ASM
struct cUIScreen;
extern "C" char* getCurrentAsciiText__10cUIListBox(void* self);

/**
 * Plays the screen frame named after the list box's current entry, then gives the state focus.
 *
 * cFEStateMPCircuit::updateWidget() is empty in this build.
 *
 * @param pPreSt  the state that had focus before (On Tour pPreSt), passed on to cUIState::onGainFocus()
 */
void cFEStateMPCircuit::onGainFocus(cUIState* pPreSt)
{
    void* obj = mpScreen->getObjectByHashName(GetHashValue32("ListBox"));
    if (obj != 0) {
        int frame = mpScreen->getFrameByLabel(GetHashValue32(getCurrentAsciiText__10cUIListBox(obj)));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
    }
    updateWidget();
    cUIState::onGainFocus(pPreSt);
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", onWidgetEvent__17cFEStateMPCircuitP8cUIThingUi);
#ifdef SKIP_ASM
struct cUIScreen;


/**
 * Handles the circuit select's widget events: select or kONPREV push the factory's state, a change plays the
 * entry's frame.
 *
 * @param item  the widget (its index at +0x18), or 0
 * @param msg  widget event number (On Tour Event)
 */
void cFEStateMPCircuit::onWidgetEvent(cUIThing* item, unsigned int msg)
{
    if (((void*)item) == 0) {
        return;
    }
    switch (msg) {
    case cUIState::kONNEXT: {
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getNextState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONPREV: {
        cUICustomInterface* obj = (cUICustomInterface*)((void*)mpEngine->mpCustom);
        void* nextState = obj->getPrevState((cUIState*)this, item->mMiscData);
        if (nextState != 0) {
            mpEngine->mStateStack.push((cUIState*)nextState);
        }
        break;
    }
    case cUIState::kONCHANGE: {
        int frame = mpScreen->getFrameByLabel(GetHashValue32(getCurrentAsciiText__10cUIListBox(item)));
        if (frame != cUIScreen::kNoFrame) {
            mpScreen->playFrame(frame, 1);
        }
        this->updateWidget();
        break;
    }
    }
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", initCircuitList__17cFEStateMPCircuit);
#ifdef SKIP_ASM
/**
 * Fills the multiplayer circuit select's list box; empty in this build.
 *
 * cFEStateMPCircuit::onCreateScreen calls it with the screen's "ListBox" widget as a second argument, which this
 * definition does not declare.
 */
void cFEStateMPCircuit::initCircuitList()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", updateWidget__17cFEStateMPCircuit);
#ifdef SKIP_ASM
/**
 * Refreshes the multiplayer circuit select after its selection changes; empty in this build.
 *
 * Called by cFEStateMPCircuit::onGainFocus and by cFEStateMPCircuit::onWidgetEvent for a list change (event 9), each
 * after playing the frame of the current entry.
 */
void cFEStateMPCircuit::updateWidget()
{
}
#endif

//100%
INCLUDE_ASM("fe/festatempcircuit", getCircuitEvent__17cFEStateMPCircuit);
#ifdef SKIP_ASM
/**
 * Stub that always returns -1; nothing in the program calls it.
 *
 * @return -1
 */
int cFEStateMPCircuit::getCircuitEvent() {
    return -1;
}
#endif
//100%
INCLUDE_ASM("fe/festatempcircuit", getTopUnlockedPeakNum__17cFEStateMPCircuit);
#ifdef SKIP_ASM
/**
 * Returns the highest count, over the two human riders, of peaks 1 and 2 that carry the peak flag
 * cBENewPlayerInterface_isPeakLocked1 reports.
 *
 * For the first and second human (cBENewPlayerInterface::getHumanRider on back-end interface 1) it adds
 * cBENewPlayerInterface_isPeakLocked1 for peaks 1 and 2 and keeps the largest sum (0-2). That interface's doc calls the
 * flag "locked"; for a function shaped like this the count reads more naturally as the number of unlocked peaks, so one
 * of the two may be named the wrong way round. Nothing in the program calls it.
 *
 * @return the largest per-rider count, 0-2
 */
unsigned int cFEStateMPCircuit::getTopUnlockedPeakNum()
{
    signed char i;
    unsigned char best = 0;
    cBENewPlayerInterface* iface = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    for (i = 0; i < 2; i++) {
        int rider = iface->getHumanRider(i != 0);
        unsigned char cnt = 0;
        signed char j;
        for (j = 1; j < 3; j++) {
            cnt += iface->isPeakLocked1(rider, j);
        }
        if (best < cnt) {
            best = cnt;
        }
    }
    return best;
}
#endif
