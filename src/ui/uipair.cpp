#include "common.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uithing.h"
#include "ui/uiprogress.h"
#include "ui/uipair.h"
#include "ui/uimenu.h"
#include "ui/uiscrollbar.h"
#include "fe/festaterewards.h"

#ifdef SKIP_ASM
struct cUIThing;
#endif

//100%
INCLUDE_ASM("ui/uipair", setUIData__7cUIPairP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets the pair's UI data using the base cUIThing::setUIData().
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUIPair::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
}
#endif

//100%
INCLUDE_ASM("ui/uipair", setActive__7cUIPairb);
#ifdef SKIP_ASM
/**
 * Marks a UI pair and both of its child objects as active or not.
 *
 * Sets the pair's mActive bit to @p on != 0, then calls setActive (vtable slot 4) on the entry (mpEntry,
 * not null-checked) and on the widget (mpWidget) when there is one.
 *
 * @param on  nonzero to activate (On Tour: active)
 */
void cUIPair::setActive(bool on)
{
    mAttr.mActive = (on != 0);
    mpEntry->setActive(on);
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        widget->setActive(on);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", setVisible__7cUIPairi);
#ifdef SKIP_ASM
/**
 * Shows or hides a widget pair and both of its widgets.
 *
 * @param on  nonzero to show (On Tour visible)
 */
void cUIPair::setVisible(int on)
{
    mAttr.mVisible = on != 0;
    cUIThing* entry = mpEntry;
    if (entry != 0) {
        entry->setVisible(on);
    }
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        widget->setVisible(on);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", setFocus__7cUIPairi);
#ifdef SKIP_ASM
struct cUIThing;

/**
 * Gives or removes focus on a widget pair: the label follows, the second widget plays its gain or lose event.
 *
 * The second widget's focus change is reported to the screen's state (onWidgetEvent: 1 gained, 2 lost).
 *
 * @param on  nonzero to focus (On Tour focus)
 */
void cUIPair::setFocus(int on)
{
    mAttr.mFocused = on != 0;
    cUIThing* entry = mpEntry;
    if (((char*)entry) != 0) {
        entry->setFocus(on);
    }
    cUIThing* widget = mpWidget;
    if (widget == 0) {
        return;
    }
    if (on) {
        unsigned short ev = widget->getKeyframerEvent(0);
        if (ev != cUIScreen::kNoFrame) {
            cUIScreen* scr = mpWidget->mpScreen;
            if (scr != 0) {
                scr->playFrame(ev, 1);
            }
        }
        cUIThing* widgetObj = mpWidget;
        widgetObj->setFocus(1);
        cUIState* screenState = mpScreen->mpState;
        screenState->onWidgetEvent(mpWidget, cUIState::kONGAINFOCUS);
    } else {
        unsigned short ev = widget->getKeyframerEvent(1);
        if (ev != cUIScreen::kNoFrame) {
            cUIScreen* scr = mpWidget->mpScreen;
            if (scr != 0) {
                scr->playFrame(ev, 1);
            }
        }
        cUIThing* widgetObj = mpWidget;
        widgetObj->setFocus(0);
        cUIState* screenState = mpScreen->mpState;
        screenState->onWidgetEvent(mpWidget, cUIState::kONLOSEFOCUS);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", traverseFlat__7cUIPairP13cListOperator);
#ifdef SKIP_ASM
/**
 * Applies a list operator to the pair itself, without visiting its two child objects.
 *
 * Returns the operator's onListNode for the pair, the same as cListNode's own traverseFlat.
 *
 * @param pOperator  the list operator (On Tour: pOperator)
 * @return the operator's onListNode result
 */
void* cUIPair::traverseFlat(cListOperator* pOperator)
{
    return pOperator->onListNode(this);
}
#endif

//100%
INCLUDE_ASM("ui/uipair", traverseRecurse__7cUIPairP13cListOperator);
#ifdef SKIP_ASM
/**
 * Searches the pair and then its two widgets for the first one the operator accepts.
 *
 * @param pOperator  the operator (On Tour cListOperator* pOperator)
 * @return the widget found, or 0
 */
void* cUIPair::traverseRecurse(cListOperator* pOperator)
{
    if (pOperator->onListNode(this)) {
        return ((void*)this);
    }
    if (mpEntry != 0 && mpEntry->traverseRecurse(pOperator) != 0) {
        return mpEntry;
    }
    if (mpWidget != 0) {
        return mpWidget->traverseRecurse(pOperator);
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uipair", updateLocale__7cUIPair);
#ifdef SKIP_ASM
/**
 * Refreshes the localized text of both widgets of a pair.
 */
void cUIPair::updateLocale()
{
    cUIThing* entry = mpEntry;
    if (entry != 0) {
        entry->updateLocale();
    }
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        widget->updateLocale();
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", destroyPair__7cUIPair);
#ifdef SKIP_ASM
/**
 * Deletes both widgets of a pair and clears the pointers.
 */
void cUIPair::destroyPair()
{
    cUIThing* entry = mpEntry;
    if (entry != 0) {
        delete entry;
        mpEntry = 0;
    }
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        delete widget;
        mpWidget = 0;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", onInput__7cUIPairPC8cUIInput);
#ifdef SKIP_ASM
struct cUIThing;

/**
 * Handles input for a widget pair: inputs 5 and 6 are reported to the state, input 4 notified, others go to
 * the second widget.
 *
 * @param in  the input (On Tour const cUIInput* pInput)
 * @return 1 when the pair used the input, otherwise the second widget's answer (0 without one)
 */
bool cUIPair::onInput(const cUIInput* in)
{
    int result = 0;
    cUISoundInterface* listener = &gUISoundNull;
    cUIEngine* owner = (cUIEngine*)((char*)getEngine());
    if (owner->mpSound != 0) {
        listener = owner->mpSound;
    }
    int moveResult;
    if (in->isNext()) {
        mpScreen->mpState->onWidgetEvent(this, cUIState::kONNEXT);
        moveResult = mpScreen->mpState->onWidgetPair(this, 0);
        if (moveResult & 0x100) {
            unsigned short ev = getKeyframerEvent(2);
            if (ev != cUIScreen::kNoFrame) {
                mpScreen->playFrame(ev, 1);
            }
        }
        if (moveResult & 1) {
            result = getSound(1);
        } else if (moveResult & 0x10) {
            result = getSound(0);
        }
        if (listener != 0) {
            listener->playSound(result);
        }
    } else if (in->isPrevious()) {
        mpScreen->mpState->onWidgetEvent(this, cUIState::kONPREV);
        moveResult = mpScreen->mpState->onWidgetPair(this, 1);
        if (moveResult & 0x100) {
            unsigned short ev = getKeyframerEvent(3);
            if (ev != cUIScreen::kNoFrame) {
                mpScreen->playFrame(ev, 1);
            }
        }
        if (moveResult & 1) {
            result = getSound(1);
        } else if (moveResult & 0x10) {
            result = getSound(0);
        }
        if (listener != 0) {
            listener->playSound(result);
        }
    } else if (in->isSelect()) {
        mpScreen->mpState->onWidgetEvent(this, cUIState::kONSELECT);
        return true;
    } else {
        cUIThing* sub = mpWidget;
        if (((char*)sub) != 0) {
            return sub->onInput(in);
        }
        return false;
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ui/uipair", render2D__7cUIPairff);
#ifdef SKIP_ASM
/**
 * Draws both widgets of a pair at the pair's position plus the given offset.
 *
 * @param x  parent x offset
 * @param y  parent y offset
 */
void cUIPair::render2D(float x, float y)
{
    cUIThing* entry = mpEntry;
    if (entry != 0) {
        entry->render2D(x + mPosition.x, y + mPosition.y);
    }
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        widget->render2D(x + mPosition.x, y + mPosition.y);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uipair", update__7cUIPairUs);
#ifdef SKIP_ASM
/**
 * Updates the pair's animation for a frame, then both of its widgets.
 *
 * @param ev  the frame number (On Tour FrameNum)
 */
void cUIPair::update(unsigned short ev)
{
    cUIThing::update(ev);
    cUIThing* entry = mpEntry;
    if (entry != 0) {
        entry->update(ev);
    }
    cUIThing* widget = mpWidget;
    if (widget != 0) {
        widget->update(ev);
    }
}
#endif
