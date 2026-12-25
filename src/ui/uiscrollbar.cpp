#include "common.h"
#include "bx/math3d.h"
#include "ui/uiicon.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "ui/uipair.h"
#include "ui/uiprogress.h"
#include "ui/uitext.h"
#include "ui/uivector.h"
#include "ui/uidata.h"
#include "ui/uithing.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uislider.h"
#include "ui/uiscrollbar.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "bx/memory.h"
#include "fe/festaterewards.h"
#include "libc.h"

//100%
INCLUDE_ASM("ui/uiscrollbar", _$_12cUIScrollBar);
#ifdef SKIP_ASM
/**
 * Destroys a scroll bar: deletes its background and knob objects (through their virtual destructors); the cUIThing part
 * does the rest and frees it when asked.
 */
cUIScrollBar::~cUIScrollBar()
{
    delete mpObjBackground;
    delete mpObjKnob;
}
#endif


//100%
INCLUDE_ASM("ui/uiscrollbar", setUIData__12cUIScrollBarP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets a scroll bar up from its screen record: only cUIThing's setUIData.
 *
 * The record (On Tour tUIBaseObject* pUIBase) is not passed on explicitly; it stays in $a1 for the call.
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUIScrollBar::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
}
#endif

//100%
INCLUDE_ASM("ui/uiscrollbar", render2D__12cUIScrollBarff);
#ifdef SKIP_ASM
/**
 * Draws the scroll bar's background and knob (each when visible, slot 17 render2D) at its position plus (@p x, @p y);
 * nothing unless both exist.
 *
 * @param x  the parent's x offset
 * @param y  the parent's y offset
 */
void cUIScrollBar::render2D(float x, float y)
{
    cUIThing* background = mpObjBackground;
    if (((char*)background) != 0 && mpObjKnob != 0) {
        float px = x + mPosition.x;
        float py = y + mPosition.y;
        if (background->mAttr.isVisible()) {
            background->render2D(px, py);
        }
        cUIThing* knob = mpObjKnob;
        if (knob->mAttr.isVisible()) {
            knob->render2D(px, py);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uiscrollbar", setValues__12cUIScrollBariii);
#ifdef SKIP_ASM
/**
 * Updates a scroll bar's position, visible count and total, and resizes its knob to match.
 *
 * When the position goes up (or down) and an up (down) label name is set, the screen plays the frame with that label.
 * With a non-zero total and the vertical flag, the knob is placed at track y + track height * pos / total and sized
 * track height * visible / total (capped at the track). The up and down arrows are hidden at either end. When the knob
 * fills the track, the eScrollBarHide mode meHideState hides the whole bar (All), the arrows and knob
 * (Slider_HArrows) or only the knob (Slider_SArrows); otherwise the knob, track and extra widget are shown. The knob's
 * size is set with setSize.
 *
 * @param pos  first visible item (On Tour pos)
 * @param visible  number of items visible at once (On Tour page)
 * @param total  total number of items (On Tour range)
 */
void cUIScrollBar::setValues(int pos, int visible, int total)
{
    char* name = mszUpAnimation;
    if ((int)strlen(name) != 0 && pos < mValue) {
        cUIScreen* scr = mpScreen;
        if (scr != 0) {
            int frameNum = scr->getFrameByLabel(GetHashValue32(name));
            if (frameNum != cUIScreen::kNoFrame)
                scr->playFrame(frameNum, 1);
        }
    }
    name = mszDownAnimation;
    if ((int)strlen(name) != 0 && mValue < pos) {
        cUIScreen* scr = mpScreen;
        if (scr != 0) {
            int frameNum = scr->getFrameByLabel(GetHashValue32(name));
            if (frameNum != cUIScreen::kNoFrame)
                scr->playFrame(frameNum, 1);
        }
    }
    mNumValues = total;
    mValue = pos;
    mPage = visible;
    if (mpObjBackground == 0 || mpObjKnob == 0)
        return;
    t3Vector tpos = mpObjBackground->mPosition;
    t3Vector npos = mpObjKnob->mPosition;
    t3Vector tsize;
    t3Vector nsize;
    mpObjBackground->getSize(&tsize);
    mpObjKnob->getSize(&nsize);
    setScrollVisibile(true);
    if (mNumValues != 0) {
        if (mAttr.isVertical()) {
            float posRatio = (float)mValue / (float)mNumValues;
            float fv = (float)mPage / (float)mNumValues;
            npos.x = tpos.x;
            nsize.x = tsize.x;
            npos.y = tpos.y + tsize.y * posRatio;
            nsize.y = tsize.y * fv;
            if (tsize.y < nsize.y)
                nsize.y = tsize.y;
        }
        if (mpUpArrow != 0) {
            if (mValue == 0)
                mpUpArrow->setVisible(0);
            else
                mpUpArrow->setVisible(1);
        }
        if (mpDownArrow != 0) {
            if (mValue + mPage >= mNumValues)
                mpDownArrow->setVisible(0);
            else
                mpDownArrow->setVisible(1);
        }
    } else {
        npos.y = tpos.y;
        npos.x = tpos.x;
        nsize.x = tsize.x;
        nsize.y = tsize.y;
    }
    if (nsize.y == tsize.y) {
        switch (meHideState) {
        case eScrollBarHide_All:
            setScrollVisibile(false);
            break;
        case eScrollBarHide_Slider_HArrows:
            if (mpUpArrow != 0)
                mpUpArrow->setVisible(0);
            if (mpDownArrow != 0)
                mpDownArrow->setVisible(0);
            mpObjKnob->setVisible(0);
            break;
        case eScrollBarHide_Slider_SArrows:
            if (mpUpArrow != 0)
                mpUpArrow->setVisible(1);
            if (mpDownArrow != 0)
                mpDownArrow->setVisible(1);
            mpObjKnob->setVisible(0);
            break;
        }
    } else {
        if (mpHideOnEmpty != 0)
            mpHideOnEmpty->setVisible(1);
        mpObjKnob->setVisible(1);
        mpObjBackground->setVisible(1);
    }
    mpObjKnob->mPosition = npos;
    mpObjKnob->setSize(nsize);
}
#endif

//100%
INCLUDE_ASM("ui/uiscrollbar", setScrollVisibile__12cUIScrollBarb);
#ifdef SKIP_ASM
/**
 * Shows or hides the whole scroll bar: setVisible on the up and down arrows and mpHideOnEmpty when they
 * exist, then on the knob and the background (not null-checked).
 *
 * @param bVisible  nonzero to show (On Tour bool bVisible)
 */
void cUIScrollBar::setScrollVisibile(bool bVisible)
{
    cUIThing* element = mpUpArrow;
    if (element != 0) {
        element->setVisible(bVisible);
    }
    element = mpDownArrow;
    if (element != 0) {
        element->setVisible(bVisible);
    }
    element = mpHideOnEmpty;
    if (element != 0) {
        element->setVisible(bVisible);
    }
    mpObjKnob->setVisible(bVisible);
    mpObjBackground->setVisible(bVisible);
}
#endif
