#include "vtable.h"
#include "common.h"
#include "ui/uiengine.h"
#include "ui/uistate.h"
#include "ui/uiscreen.h"
#include "ui/uithing.h"
#include "ui/uilistbox.h"
#include "ui/uimenu.h"
#include "util/locale.h"
#include "bx/memory.h"
#include "ui/uiinput.h"
#include "ui/uiprogress.h"
#include "ui/uipair.h"
#include "ui/uiscrollbar.h"
#include "fe/festaterewards.h"

//100%
INCLUDE_ASM("ui/uimenu", setFocus__7cUIMenui);
#ifdef SKIP_ASM
struct cUIThing;


/**
 * Gives or removes focus on a menu, refocusing its stored, selected or first selectable item.
 *
 * Sets mAttr's mFocused bit. A stored index (set before the screen was ready) wins. Focus changes of the item are
 * reported to the screen's state (slot 19: 1 gained, 2 lost).
 *
 * @param on  nonzero to focus (On Tour focus)
 */
void cUIMenu::setFocus(int on)
{
    mAttr.mFocused = on != 0;
    if (on) {
        if (mStoredIndex != cUIMenu::kNoItem) {
            setSelectedByIndex(mStoredIndex);
            return;
        }
        cUIThing* cur = mpSelected;
        if (((char*)cur) == 0) {
            unsigned char idx = findFirstHighlightable(0);
            if (idx == cUIMenu::kNoItem)
                idx = 0;
            setSelectedByIndex(idx);
        } else if (!cur->mAttr.isFocused()) {
            unsigned short ev = cur->getKeyframerEvent(0);
            if (ev != cUIScreen::kNoFrame) {
                cUIScreen* scr = mpSelected->mpScreen;
                if (scr != 0) {
                    scr->playFrame(ev, 1);
                }
            }
            cUIThing* selected = mpSelected;
            selected->setFocus(1);
            cUIState* owner = mpScreen->mpState;
            owner->onWidgetEvent(mpSelected, 1);
        }
    } else {
        cUIThing* cur = mpSelected;
        if (((char*)cur) != 0) {
            unsigned short ev = cur->getKeyframerEvent(1);
            if (ev != cUIScreen::kNoFrame) {
                cUIScreen* scr = mpSelected->mpScreen;
                if (scr != 0) {
                    scr->playFrame(ev, 1);
                }
            }
            cUIThing* selected = mpSelected;
            selected->setFocus(0);
            cUIState* owner = mpScreen->mpState;
            owner->onWidgetEvent(mpSelected, 2);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", setUIData__7cUIMenuP13tUIBaseObject);
#ifdef SKIP_ASM
extern "C" char size__5cList(void*);
extern "C" void setInputMap__7cUIMenuc(cUIMenu* self, char a1);

/**
 * Sets a menu up from its screen data: one row per child widget, all visible, with the vertical input map.
 *
 * On Tour passes the screen-data record; this build's declaration drops it.
 *
 * @param pObj  the object's screen-data record (On Tour tUIBaseObject* pObj)
 */
void cUIMenu::setUIData(tUIBaseObject* pObj)
{
    cUIThing::setUIData(pObj);
    char count = size__5cList((char*)&mList);
    mScrollItemNumVisible = count;
    mScrollItemNum = count;
    setInputMap(0);
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", setInputMap__7cUIMenuc);
#ifdef SKIP_ASM
/**
 * Chooses which inputs move a menu's selection: 0 maps inputs 0-3, anything else inputs 4-7.
 *
 * @param value  0 for the first input set, nonzero for the second
 */
void cUIMenu::setInputMap(char value)
{
    if (value == 0) {
        mInputMap[0] = 0;
        mInputMap[1] = 1;
        mInputMap[2] = 2;
        mInputMap[3] = 3;
    } else {
        mInputMap[0] = 4;
        mInputMap[1] = 5;
        mInputMap[2] = 6;
        mInputMap[3] = 7;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", getNext__7cUIMenu);
#ifdef SKIP_ASM
/**
 * Finds the next selectable item after the current one, wrapping to the start when the menu wraps (mAttr bit
 * 7).
 *
 * Scrollable menus ask the screen's state (slot 20); others skip child widgets whose mAttr mStatic bit is set.
 *
 * @return the next item's index, or the current one at the end of a non-wrapping menu
 */
unsigned char cUIMenu::getNext()
{
    unsigned char i = mScrollItemCurrent + 1;
    unsigned char n = mScrollItemNum;
    do {
        if (i < mScrollItemNum) {
            if (mAttrMenu.mScrollMenu) {
                cUIState* owner = mpScreen->mpState;
                if (owner->onWidgetMenu(this, 1, i) != 0) return i;
            } else {
                cUIThing* item = (cUIThing*)mList.getByIndex(i);
                bool isStatic = item->mAttr.mStatic;
                if (!isStatic) return i;
            }
            i = i + 1;
        } else {
            bool wrap = mAttr.mWrap;
            if (!wrap) return mScrollItemCurrent;
            i = 0;
        }
    } while (n-- != 0);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", getPrev__7cUIMenu);
#ifdef SKIP_ASM
/**
 * Finds the selectable item before the current one (mScrollItemCurrent), wrapping to the last when mWrap is set.
 *
 * An item is selectable when the screen's state accepts it (onWidgetMenu(self, 1, i), slot 20) for a scrollable menu
 * (mScrollMenu), else when its mStatic bit is clear. Without mWrap, running off the start (the index wraps to kNoItem)
 * returns the current index. Gives up after mScrollItemNum + 1 tries.
 *
 * @return the item index, the current index (start reached without wrap), or 0 when none is selectable
 */
unsigned char cUIMenu::getPrev()
{
    unsigned char n = mScrollItemNum;
    unsigned char i = mScrollItemCurrent - 1;
    do {
        if (i != kNoItem) {
            if (mAttrMenu.mScrollMenu) {
                cUIState* mgr = mpScreen->mpState;
                if (mgr->onWidgetMenu(this, 1, i)) {
                    return i;
                }
            } else {
                cUIThing* item = (cUIThing*)mList.getByIndex(i);
                bool isStatic = item->mAttr.mStatic;
                if (!isStatic) {
                    return i;
                }
            }
            i--;
        } else {
            bool wrap = mAttr.mWrap;
            if (!wrap) {
                return mScrollItemCurrent;
            }
            i = mScrollItemNum - 1;
        }
        n--;
    } while (n != 0xFF);
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", setSelected__7cUIMenuP8cUIThingb);
#ifdef SKIP_ASM
struct cUIThing;

/**
 * Moves the menu's selection to a widget: unfocuses the old one (its "lose" animation event), focuses the new
 * one.
 *
 * Both changes are reported to the screen's state (onWidgetEvent: 2 lost, 1 gained). The new item's "gain" event is
 * played, or jumped to when @p play is 0.
 *
 * @param item  the widget to select (On Tour cUIThing* pWidget)
 * @param play  nonzero to play the selection animation, 0 to jump to its end (On Tour createContext)
 */
void cUIMenu::setSelected(cUIThing* item, bool play)
{
    mStoredIndex = 0xFF;
    cUIThing* cur = mpSelected;
    if (((char*)cur) != 0 && cur->mAttr.isFocused()) {
        unsigned short ev = cur->getKeyframerEvent(1);
        if (ev != cUIScreen::kNoFrame) {
            cUIScreen* scr = mpSelected->mpScreen;
            if (scr != 0) {
                scr->playFrame(ev, 1);
            }
        }
        cUIThing* oldSelected = mpSelected;
        oldSelected->setFocus(0);
        mpScreen->mpState->onWidgetEvent(mpSelected, cUIState::kONLOSEFOCUS);
    }
    mpSelected = (cUIThing*)item;
    mpScreen->mpState->onWidgetEvent(item, cUIState::kONGAINFOCUS);
    cUIThing* newSelected = mpSelected;
    newSelected->setFocus(1);
    unsigned short ev2 = mpSelected->getKeyframerEvent(0);
    if (ev2 != cUIScreen::kNoFrame) {
        cUIScreen* scr = mpSelected->mpScreen;
        if (scr != 0) {
            if (play) {
                scr->playFrame(ev2, 1);
            } else {
                scr->jumpToFrame(ev2);
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", onInputChangeItem__7cUIMenuUc);
#ifdef SKIP_ASM
// PORT: called with an int index here (the unit declares an unsigned char parameter).


/**
 * Keeps a scrolled menu's new current item inside the visible window and selects it, notifying the scroll
 * changes.
 *
 * Scrolling up or down sends menu events 2 or 3 and 4 with the new offset; the change sends event 5.
 *
 * @param selfp  the menu
 * @param OldScrollItemCurrent  the current item before the input
 * @return true when the current item changed, otherwise false
 */
// cUIMenu::onInputChangeItem(unsigned char OldScrollItemCurrent) (On Tour debug 0x0027E39C):
// keeps the selected row (0x95) inside the visible window (top 0x98, rows 0x97), then reselects.
// MenuEntryIndex is a short in On Tour's DWARF; the short is what keeps the second 0x95 load.
bool cUIMenu::onInputChangeItem(unsigned char OldScrollItemCurrent)
{
    if (OldScrollItemCurrent != mScrollItemCurrent) {
        short MenuEntryIndex = mScrollItemCurrent - mScrollItemOffset;
        if (MenuEntryIndex < 0) {
            mScrollItemOffset = mScrollItemCurrent;
            MenuEntryIndex = 0;
            mpScreen->mpState->onWidgetMenu(this, 2, mScrollItemOffset);
            mpScreen->mpState->onWidgetMenu(this, 4, mScrollItemOffset);
        } else if (MenuEntryIndex >= mScrollItemNumVisible) {
            mScrollItemOffset = mScrollItemCurrent - mScrollItemNumVisible + 1;
            MenuEntryIndex = mScrollItemNumVisible - 1;
            mpScreen->mpState->onWidgetMenu(this, 3, mScrollItemOffset);
            mpScreen->mpState->onWidgetMenu(this, 4, mScrollItemOffset);
        }
        char* pNextSelected = (char*)mList.getByIndex(MenuEntryIndex);
        setSelected((cUIThing*)pNextSelected, *(int*)&mAttrMenu & 1);
        mpScreen->mpState->onWidgetMenu(this, 5, mScrollItemOffset);
        return true;
    }
    return false;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uimenu", onInput__7cUIMenuPC8cUIInput);
#ifdef SKIP_ASM
// tAttrMenu::mDisableDirSound. The PS2 build reads it as bit 3 of the word at 0x90 (lw, as EA's inline
// isDisableDirSound does); the 1-byte bit-field reads with lbu.
static inline int disableDirSound_B000(cUIMenu* menu)
{
#if RETAIL_VTABLES
    return (*(int*)((char*)menu + 144) >> 3) & 1;
#else
    return menu->mAttrMenu.mDisableDirSound;
#endif /* RETAIL_VTABLES */
}

static inline void playEvent_B000(cUIThing* thing, int which)
{
    unsigned short ev = thing->getKeyframerEvent(which);
    if (ev != cUIScreen::kNoFrame) {
        cUIScreen* scr = thing->mpScreen;
        if (scr != 0) {
            scr->playFrame(ev, 1);
        }
    }
}

/**
 * Handles input for a menu: the focused item gets it first, then the direction buttons move the selection and
 * the
 * other buttons are reported to the state.
 *
 * Horizontal menus (mAttr bit 0) use left and right. Inputs 4-8 are reported to the item (widget event) and
 * to the
 * state's menu handler, whose result flags pick the item's animation and sound; the UI sound player plays it.
 *
 * @param in  the input (On Tour const cUIInput*)
 * @return true when the menu used the input, otherwise false
 */
bool cUIMenu::onInput(const cUIInput* in)
{
    if (mAttr.isStatic() || (char*)mpSelected == 0) {
        return false;
    }
    cUIThing* cur = mpSelected;
    if (!mAttr.isFocused()) {
        return false;
    }
    if (cur->mAttr.isEnabled() && !cur->mAttr.isStatic()) {
        if (cur->onInput(in) != 0) {
            return true;
        }
    }
    int result = 0;
    unsigned char old = mScrollItemCurrent;
    int moveResult;
    if ((in->getState(mInputMap[3]) && mAttr.isHorizontal()) ||
        (in->getState(mInputMap[1]) && mAttr.isVertical())) {
        unsigned short ev;
        if (in->getState(mInputMap[3]) && mAttr.isHorizontal()) {
            ev = getKeyframerEvent(9);
        } else {
            ev = getKeyframerEvent(7);
        }
        if (ev != cUIScreen::kNoFrame) {
            cUIScreen* scr = mpScreen;
            if (scr != 0) {
                scr->playFrame(ev, 1);
            }
        }
        mScrollItemCurrent = getNext();
        int moved = onInputChangeItem(old);
        if (!disableDirSound_B000(this)) {
            if (moved) {
                result = 1;
            } else {
                result = mpSelected->getSound(0);
            }
        }
    } else if ((in->getState(mInputMap[2]) && mAttr.isHorizontal()) ||
               (in->getState(mInputMap[0]) && mAttr.isVertical())) {
        unsigned short ev;
        if (in->getState(mInputMap[2]) && mAttr.isHorizontal()) {
            ev = getKeyframerEvent(8);
        } else {
            ev = getKeyframerEvent(6);
        }
        if (ev != cUIScreen::kNoFrame) {
            cUIScreen* scr = mpScreen;
            if (scr != 0) {
                scr->playFrame(ev, 1);
            }
        }
        mScrollItemCurrent = getPrev();
        int moved = onInputChangeItem(old);
        if (!disableDirSound_B000(this)) {
            if (moved) {
                result = 1;
            } else {
                result = mpSelected->getSound(0);
            }
        }
    } else if (in->isNext()) {
        cUIThing* item = (cUIThing*)mList.getByIndex(mScrollItemCurrent - mScrollItemOffset);
        mpScreen->mpState->onWidgetEvent(item, cUIState::kONNEXT);
        moveResult = mpScreen->mpState->onWidgetMenu(this, 6, mScrollItemCurrent - mScrollItemOffset);
        if (moveResult & 0x100) {
            playEvent_B000(item, 2);
        }
        if (moveResult & 1) {
            result = mpSelected->getSound(1);
        } else if (moveResult & 0x10) {
            result = mpSelected->getSound(0);
        }
    } else if (in->isPrevious()) {
        cUIThing* item = (cUIThing*)mList.getByIndex(mScrollItemCurrent - mScrollItemOffset);
        mpScreen->mpState->onWidgetEvent(item, cUIState::kONPREV);
        moveResult = mpScreen->mpState->onWidgetMenu(this, 7, mScrollItemCurrent - mScrollItemOffset);
        if (moveResult & 0x100) {
            playEvent_B000(item, 3);
        }
        if (moveResult & 1) {
            result = mpSelected->getSound(1);
        } else if (moveResult & 0x10) {
            result = mpSelected->getSound(0);
        }
    } else if (in->isMisc()) {
        cUIThing* item = (cUIThing*)mList.getByIndex(mScrollItemCurrent - mScrollItemOffset);
        mpScreen->mpState->onWidgetEvent(item, cUIState::kONMISC);
        moveResult = mpScreen->mpState->onWidgetMenu(this, 9, mScrollItemCurrent - mScrollItemOffset);
        if (moveResult & 0x100) {
            playEvent_B000(item, 5);
        }
        if (moveResult & 1) {
            result = mpSelected->getSound(1);
        } else if (moveResult & 0x10) {
            result = mpSelected->getSound(0);
        }
    } else if (in->isOption()) {
        cUIThing* item = (cUIThing*)mList.getByIndex(mScrollItemCurrent - mScrollItemOffset);
        mpScreen->mpState->onWidgetEvent(item, cUIState::kONOPTION);
        moveResult = mpScreen->mpState->onWidgetMenu(this, 8, mScrollItemCurrent - mScrollItemOffset);
        if (moveResult & 0x100) {
            playEvent_B000(item, 4);
        }
        if (moveResult & 1) {
            result = mpSelected->getSound(1);
        } else if (moveResult & 0x10) {
            result = mpSelected->getSound(0);
        }
    } else if (in->isSelect()) {
        cUIThing* item = (cUIThing*)mList.getByIndex(mScrollItemCurrent - mScrollItemOffset);
        mpScreen->mpState->onWidgetEvent(item, cUIState::kONSELECT);
    } else {
        return false;
    }
    cUIEngine* owner = (cUIEngine*)((char*)getEngine());
    cUISoundInterface* listener = owner->mpSound;
    if (listener == 0) {
        listener = &gUISoundNull;
    }
    if (listener != 0) {
        listener->playSound(result);
    }
    return true;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", render2D__7cUIMenuff);
#ifdef SKIP_ASM
/**
 * Draws the menu's scroll bar and its visible child widgets at the menu's position plus the given offset.
 *
 * @param x  parent x offset
 * @param y  parent y offset
 */
void cUIMenu::render2D(float x, float y)
{
    cUIScrollBar* scrollBar = mpScrollBar;
    if (scrollBar != 0) {
        scrollBar->setValues(mScrollItemOffset, mScrollItemNumVisible, mScrollItemNum);
    }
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
INCLUDE_ASM("ui/uimenu", setScrollableMenu__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Makes the menu scroll over @p NumItems items with as many visible rows as it has widgets, starting at the
 * top.
 *
 * @param NumItems  total number of items
 */
void cUIMenu::setScrollableMenu(unsigned char NumItems)
{
    mScrollItemCurrent = 0;
    mScrollItemNum = NumItems;
    mAttrMenu.mScrollMenu = true;
    mScrollItemNumVisible = mList.size();
    mScrollItemOffset = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", setScrollBar__7cUIMenuP12cUIScrollBar);
#ifdef SKIP_ASM
/**
 * Sets a menu's scroll bar (+0x9C).
 *
 * Nothing in the retail code references it.
 *
 * @param scrollBar  the scroll bar widget
 */
void cUIMenu::setScrollBar(cUIScrollBar* scrollBar)
{
    mpScrollBar = scrollBar;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", findFirstHighlightable__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Finds the first menu item, from a start index, that can be highlighted.
 *
 * With menu attribute bit 2 set the screen's state decides per index (onWidgetMenu with the menu, 1 and the index);
 * otherwise an item qualifies when bit 5 of its flags (+0x14) is clear.
 *
 * @param start  the first index to try (On Tour startIndex); kNoItem (0xFF) means 0
 * @return the item's index, or kNoItem when none qualifies
 */
unsigned char cUIMenu::findFirstHighlightable(unsigned char start)
{
    unsigned char i = start == kNoItem ? 0 : start;
    for (; i < mScrollItemNum; i++) {
        cUIThing* item = (cUIThing*)mList.getByIndex(i);
        if (mAttrMenu.mScrollMenu) {
            cUIState* mgr = mpScreen->mpState;
            if (mgr->onWidgetMenu(this, 1, i)) {
                return i;
            }
        } else {
            bool isStatic = item->mAttr.mStatic;
            if (!isStatic) {
                return i;
            }
        }
    }
    return 0xFF;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", reverseFindFirstHighlightable__7cUIMenuUc);
#ifdef SKIP_ASM
/**
 * Finds the last selectable item at or before @p idx (clamped to mScrollItemNum - 1), searching down to 0.
 *
 * Selectable as in cUIMenu::getPrev: accepted by the state's onWidgetMenu(self, 1, i) for a scrollable menu, else its
 * mStatic bit is clear.
 *
 * @param idx  the index to start from (On Tour startIndex)
 * @return the item index, or 0xFF when none is selectable
 */
unsigned char cUIMenu::reverseFindFirstHighlightable(unsigned char idx)
{
    short i;
    unsigned char cnt;
    cUIThing* item;

    cnt = mScrollItemNum;
    if (idx >= cnt) {
        idx = cnt - 1;
    }
    i = idx;
    for (; i >= 0; i--) {
        item = (cUIThing*)mList.getByIndex(i);
        if (mAttrMenu.mScrollMenu) {
            if (mpScreen->mpState->onWidgetMenu(this, 1, i)) {
                return i;
            }
        } else if (!item->mAttr.isStatic()) {
            return i;
        }
    }
    return 0xFF;
}
#endif

//100%
INCLUDE_ASM("ui/uimenu", setSelectedByIndex__7cUIMenuUc);
#ifdef SKIP_ASM
// PORT: called with an int index here (the unit declares an unsigned char parameter).


/**
 * Selects a menu item by index, scrolling the window to it; before the screen is ready it only stores the
 * index.
 *
 * @param idx  the item index (On Tour Index)
 */
void cUIMenu::setSelectedByIndex(unsigned char idx)
{
    if (!mAttr.isFocused() || ((mpScreen->mpState->mAttrState >> 5) & 1) == 0) {
        mStoredIndex = idx;
        return;
    }
    unsigned char top = mScrollItemOffset;
    unsigned char vis = mScrollItemNumVisible;
    mScrollItemCurrent = idx;
    if (idx >= top + vis) {
        mScrollItemOffset = idx - vis + 1;
        mpScreen->mpState->onWidgetMenu(this, 3, mScrollItemOffset);
        mpScreen->mpState->onWidgetMenu(this, 4, mScrollItemOffset);
    } else if (idx < top) {
        mScrollItemOffset = idx;
        mpScreen->mpState->onWidgetMenu(this, 2, mScrollItemOffset);
        mpScreen->mpState->onWidgetMenu(this, 4, mScrollItemOffset);
    }
    setSelected((cUIThing*)mList.getByIndex(idx - mScrollItemOffset), true);
}
#endif
