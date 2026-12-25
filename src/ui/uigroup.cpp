#include "common.h"
#include "ui/uidata.h"
#include "fe/ovstatehud.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "ui/uigroup.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "fe/festaterewards.h"

//100%
INCLUDE_ASM("ui/uigroup", setUIData__8cUIGroupP13tUIBaseObject);
#ifdef SKIP_ASM
/**
 * Sets the group's UI data using the base cUIThing::setUIData().
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUIGroup::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", setFocus__8cUIGroupi);
#ifdef SKIP_ASM
/**
 * Gives or removes focus on a widget group and all of its children.
 *
 * @param on  nonzero to focus (On Tour focus)
 */
void cUIGroup::setFocus(int on)
{
    {
        cListOpSetFocus focusOp(on);
        mList.traverseFlat(&focusOp);
    }
    mAttr.mFocused = on != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", getObjectByHashName__8cUIGroupUi);
#ifdef SKIP_ASM
/**
 * Finds a widget by name hash in a group: the group itself, or the first child (searched recursively) that
 * matches.
 *
 * @param id  the name's hash (On Tour hashname)
 * @return the widget, or 0
 */
cUIThing* cUIGroup::getObjectByHashName(unsigned int id)
{
    if (cUIThing::getObjectByHashName(id) != 0) {
        return this;
    }
    cUIThing* n = (cUIThing*)mList.first();
    if (((void*)n) != 0) {
        do {
            cUIThing* found = n->getObjectByHashName(id);
            if (found != 0) {
                return found;
            }
            n = (cUIThing*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", updateLocale__8cUIGroup);
#ifdef SKIP_ASM
/**
 * Refreshes the localised text of every object in a UI group.
 *
 * Calls updateLocale (vtable slot 16) on each child in the group's list.
 */
void cUIGroup::updateLocale()
{
    cUIThing* n = (cUIThing*)mList.first();
    if (((void*)n) != 0) {
        do {
            n->updateLocale();
            n = (cUIThing*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", onInput__8cUIGroupPC8cUIInput);
#ifdef SKIP_ASM
/**
 * Offers an input to a group's children until one of them uses it; a disabled group (bit 5 of its flags)
 * ignores input.
 *
 * @param pInput  the input
 * @return true when a child used the input, otherwise false
 */
bool cUIGroup::onInput(const cUIInput* pInput)
{
    if (mAttr.isStatic()) {
        return false;
    }
    cListOpOnInput inputOp(pInput);
    return mList.traverseFlat(&inputOp) != 0;
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", render3D__8cUIGroupP16cUIRenderContext);
#ifdef SKIP_ASM
/**
 * Renders a group's children in 3D.
 *
 * @param pRenCon  the render context (On Tour cUIRenderContext*)
 */
void cUIGroup::render3D(cUIRenderContext* pRenCon)
{
    cUIThing* n = (cUIThing*)mList.first();
    if (((void*)n) != 0) {
        while (!n->isSentinel()) {
            n->render3D(pRenCon);
            n = (cUIThing*)((void*)n->mpNext);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", render2D__8cUIGroupff);
#ifdef SKIP_ASM
/**
 * Draws a group's visible children at the group's position plus the given offset.
 *
 * @param x  parent x offset
 * @param y  parent y offset
 */
void cUIGroup::render2D(float x, float y)
{
    cUIThing* n = (cUIThing*)mList.first();
    if (((void*)n) != 0) {
        do {
            if (n->mAttr.isVisible()) {
                n->render2D(mPosition.x + x, mPosition.y + y);
            }
            n = (cUIThing*)((void*)n->mpNext);
        } while (!n->isSentinel());
    }
}
#endif

//100%
INCLUDE_ASM("ui/uigroup", update__8cUIGroupUs);
#ifdef SKIP_ASM
/**
 * Updates every object in a UI group for a frame, then the group itself.
 *
 * Calls update (vtable slot 19) on each child in the group's list, then cUIThing::update() on the group.
 *
 * @param ev  frame number (On Tour: FrameNum), passed to every update
 */
void cUIGroup::update(unsigned short ev)
{
    cUIThing* n = (cUIThing*)mList.first();
    if (((void*)n) != 0) {
        while (!n->isSentinel()) {
            n->update(ev);
            n = (cUIThing*)((void*)n->mpNext);
        }
    }
    cUIThing::update(ev);
}
#endif
