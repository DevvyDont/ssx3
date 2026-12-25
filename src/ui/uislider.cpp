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
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "fe/festaterewards.h"

//100%
INCLUDE_ASM("ui/uislider", _$_9cUISlider);
#ifdef SKIP_ASM
/**
 * Destroys a slider: deletes its background and knob objects (through their virtual destructors); the cUIThing part
 * does the rest and frees it when asked.
 */
cUISlider::~cUISlider()
{
    delete mpObjBackground;
    delete mpObjKnob;
}
#endif

//100%
INCLUDE_ASM("ui/uislider", setUIData__9cUISliderP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets a slider up from its screen record: cUIThing's setUIData, then mNumValues 10 and mBackWidth 100.
 *
 * The record (On Tour tUIBaseObject* pUIBase) is not declared here; it stays in $a1 for the cUIThing call.
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUISlider::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
    mNumValues = 10;
    mBackWidth = 100;
}
#endif

//100%
INCLUDE_ASM("ui/uislider", onInput__9cUISliderPC8cUIInput);
#ifdef SKIP_ASM
struct cUIThing;

/**
 * Moves the slider's value one step on left / right and reports it.
 *
 * Left lowers mValue while above 0 (keyframer event 8), right raises it while below mNumValues - 1 (event 9); a change
 * is reported to the screen's state as widget event kONCHANGE (onWidgetEvent) and to slot 2 of the engine's +0x14
 * listener (gUISoundNull when none) with 1.
 *
 * @param input  the input (On Tour const cUIInput* pInput)
 * @return true for left or right (even at the end of the range), else false (On Tour returns bool)
 */
bool cUISlider::onInput(const cUIInput* input)
{
    cUISoundInterface* customSnd = getEngine()->mpSound;
    cUISoundInterface* snd = &gUISoundNull;
    if (customSnd) snd = customSnd;
    if (input->isLeft()) {
        if (mValue > 0) {
            unsigned short ev = getKeyframerEvent(8);
            if (ev != cUIScreen::kNoFrame) {
                mpScreen->playFrame(ev, 1);
            }
            mValue = mValue - 1;
            cUIState* mgr = mpScreen->mpState;
            mgr->onWidgetEvent((cUIThing*)this, cUIState::kONCHANGE);
            snd->playSound(1);
        }
        return true;
    }
    if (input->isRight()) {
        if (mValue + 1 < mNumValues) {
            unsigned short ev = getKeyframerEvent(9);
            if (ev != cUIScreen::kNoFrame) {
                mpScreen->playFrame(ev, 1);
            }
            mValue = mValue + 1;
            cUIState* mgr = mpScreen->mpState;
            mgr->onWidgetEvent((cUIThing*)this, cUIState::kONCHANGE);
            snd->playSound(1);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uislider", render2D__9cUISliderff);
#ifdef SKIP_ASM
/**
 * Draws the slider's background, then its knob moved along it by the value.
 *
 * The knob's x becomes the background's x + (background width - knob width) / (mNumValues - 1) * mValue (stored in
 * the knob's mPosition); both are drawn at the slider's position plus (@p dx, @p dy), with no visibility check.
 * Nothing is drawn unless both exist.
 *
 * @param dx  the parent's x offset (On Tour x)
 * @param dy  the parent's y offset (On Tour y)
 */
void cUISlider::render2D(float dx, float dy)
{
    cUIThing* background = mpObjBackground;
    if (((char*)background) == 0 || (char*)mpObjKnob == 0) {
        return;
    }
    float x = dx + mPosition.x;
    float y = dy + mPosition.y;
    background->render2D(x, y);
    cUIThing* bgObj = mpObjBackground;
    t3Vector pos = bgObj->mPosition;
    t3Vector bgSize;
    bgObj->getSize((t3Vector*)&bgSize);
    cUIThing* knob = mpObjKnob;
    t3Vector knobSize;
    knob->getSize((t3Vector*)&knobSize);
    float w = bgSize.x - knobSize.x;
    cUIThing* knobObj = mpObjKnob;
    t3Vector knobPos = knobObj->mPosition;
    knobPos.x = pos.x + w / ((float)mNumValues - 1.0f) * (float)mValue;
    knobObj->mPosition = knobPos;
    cUIThing* knobWidget = mpObjKnob;
    knobWidget->render2D(x, y);
}
#endif
