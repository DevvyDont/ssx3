#include "common.h"
#include "ui/uiengine.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uithing.h"
#include "ui/uiprogress.h"
#include "ui/uipair.h"
#include "ui/uimenu.h"
#include "ui/uiscrollbar.h"
#include "bx/mathconst.h"
#include "fe/festaterewards.h"

#ifdef SKIP_ASM
struct cUIThing;
#endif

//100%
INCLUDE_ASM("ui/uiprogress", _$_11cUIProgress);
#ifdef SKIP_ASM
/**
 * Destroys a progress bar: deletes its background and knob objects (through their virtual destructors); the cUIThing
 * part does the rest and frees it when asked.
 */
cUIProgress::~cUIProgress()
{
    delete mpObjBackground;
    delete mpObjKnob;
}
#endif

//100%
INCLUDE_ASM("ui/uiprogress", setUIData__11cUIProgressP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets up a progress bar from its UI data, then sets its default range.
 *
 * Runs the base cUIThing::setUIData(), then stores 10 at 0x80 (the full-scale value that the bar setter
 * cUIProgress::setValue() divides by) and 100 at 0x84.
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUIProgress::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
    mNumValues = 10;
    mBackWidth = 100;
}
#endif

//100%
INCLUDE_ASM("ui/uiprogress", render2D__11cUIProgressff);
#ifdef SKIP_ASM
/**
 * Draws a progress bar's two widgets (when both exist) at its position plus the given offset.
 *
 * @param x  parent x offset
 * @param y  parent y offset
 */
void cUIProgress::render2D(float x, float y)
{
    cUIThing* background = mpObjBackground;
    if (background != 0 && mpObjKnob != 0) {
        float px = x + mPosition.x;
        float py = y + mPosition.y;
        background->render2D(px, py);
        cUIThing* knob = mpObjKnob;
        knob->render2D(px, py);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiprogress", update__11cUIProgressUs);
#ifdef SKIP_ASM
/**
 * Updates the progress bar's own animation for a frame, then its two widgets.
 *
 * @param ev  the frame number (On Tour FrameNum)
 */
void cUIProgress::update(unsigned short ev)
{
    if (mpAnim != 0) {
        mpAnim->updateThing(this, mAnimPlaybackStatus, ev);
        mpAnim->updateFrame(mAnimPlaybackStatus);
    }
    cUIThing* knob = mpObjKnob;
    if (knob != 0) {
        knob->update(ev);
    }
    cUIThing* background = mpObjBackground;
    if (background != 0) {
        background->update(ev);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiprogress", setValue__11cUIProgressi);
#ifdef SKIP_ASM
/**
 * Sets the progress value and resizes the knob to match (On Tour setValue(int value)).
 *
 * Stores mValue, takes the background's size (virtual slot 20, getSize; zero without a background) and, when there is
 * a knob and mNumValues is non-zero, scales the width (horizontal, mAttr bit 0 clear) or the height (vertical) by
 * mValue / mNumValues and gives it to the knob (slot 21, setSize). The value is not clamped.
 *
 * @param pos  the new value (On Tour value)
 */
void cUIProgress::setValue(int pos)
{
    mValue = pos;
    cUIThing* background = mpObjBackground;
    t3Vector newSize = t3vect_Zero;
    if (background != 0) {
        background->getSize(&newSize);
    }
    if (mpObjKnob != 0) {
        int n = mNumValues;
        if (n != 0) {
            if (mAttr.isHorizontal()) {
                newSize.x *= (float)mValue / (float)n;
            } else {
                newSize.y *= (float)mValue / (float)n;
            }
            mpObjKnob->setSize(newSize);
        }
    }
}
#endif
