#ifndef UI_UISCROLLBAR_H
#define UI_UISCROLLBAR_H
#pragma interface

// cUIScrollBar: a scroll bar (record type 0x21): background, knob, up/down arrows and an object hidden when the list
// is empty; cUITextScroll points at one (mpScrollBar). Size 0xCC: cUIScreen::createObjectByStruct does
// operator new(0xCC, "UIScroll"...) + the cUIThing ctor cUIThing_cUIThing, zeroes 0x74..0x88 and 0xC0..0xC8, clears the
// two animation names, stores its vtable cUIScrollBar_vtbl and adopts the children named at rec+0x20 / rec+0x24.
// Default ctors cUIScrollBar::cUIScrollBar1 / cUIScrollBar::cUIScrollBar (ui/all_in_one_ui). Base: cUIThing
// (ui/uithing.h, 0x74) <- cListNode,
// written out flat below. Class name: SSX On Tour's DWARF (class cUIScrollBar 0xE0, the only On Tour widget with these
// members); the preview keeps no name for it. EA's source file is not known; ui/uiscrollbar.h is our name.
// Methods: vtable cUIScrollBar_vtbl slots 0 ~cUIScrollBar (cUIScrollBar__cUIScrollBar), 9 setUIData (cUIScrollBar::setUIData), 16 render2D
// (cUIScrollBar::render2D), 21 getType (cUIScrollBar::getType); cUIScrollBar::setValues (update position: pos, visible, total), cUIScrollBar::setScrollVisibile
// (show/hide arrows); accessors cUIScrollBar::setBackgroundObject..cUIScrollBar::getValue (ui/all_in_one_ui). Retail
// methods: ui/uiscrollbar 0x39D8C0-0x39DF28.
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h. Members: On Tour's (each 0xC later there), placed by [R] the ctors and [U] the
// accessors, which follow On Tour's member order.

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h"

// What cUIScrollBar::meHideState hides when the knob fills the track. [O] On Tour enum eScrollBarHide, names and
// values; [U] cUIScrollBar::setValues hides the whole bar (All), the arrows and knob (Slider_HArrows) or only the knob,
// showing the arrows (Slider_SArrows).
enum eScrollBarHide {
    eScrollBarHide_All = 0,
    eScrollBarHide_Slider_HArrows = 1,
    eScrollBarHide_Slider_SArrows = 2,
    eScrollBarHide_None = 3
};

struct cUIScrollBar : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] cUIScrollBar_vtbl (createObjectByStruct, cUIScrollBar::cUIScrollBar1, cUIScrollBar::cUIScrollBar, the dtor
    //       cUIScrollBar__cUIScrollBar)
    // --- cUIScrollBar
    // cUIScrollBar's own slots ([R] cUIScrollBar_vtbl; types [O] On Tour's class cUIScrollBar):
    virtual char getType();          // 22
    cUIThing* mpObjBackground;       // 0x074 [O]; [R] = 0, then the record's child (hash rec+0x20); [U] cUIScrollBar::setBackgroundObject (sw);
                                     //       the dtor cUIScrollBar__cUIScrollBar deletes it; render2D cUIScrollBar::render2D; cUIScrollBar::setValues
    cUIThing* mpObjKnob;             // 0x078 [O]; [R] = 0, then the child named at rec+0x24; [U] cUIScrollBar::setKnobObject; the dtor
                                     //       deletes it; cUIScrollBar::setValues / cUIScrollBar::setScrollVisibile move it
    cUIThing* mpUpArrow;             // 0x07C [O]; [R] = 0; [U] cUIScrollBar::setUpArrowObject (sw); cUIScrollBar::setScrollVisibile
    cUIThing* mpDownArrow;           // 0x080 [O]; [R] = 0; [U] cUIScrollBar::setDownArrowObject (sw); cUIScrollBar::setScrollVisibile
    cUIThing* mpHideOnEmpty;         // 0x084 [O]; [R] = 0; [U] cUIScrollBar::setHideOnEmpty (sw); cUIScrollBar::setScrollVisibile
    int meHideState;                 // 0x088 [O] eScrollBarHide; [R] = 0; [U] cUIScrollBar::setHideState (sw)
    char mszUpAnimation[25];         // 0x08C [O]; [R] [0] = 0 (sb); [U] cUIScrollBar::setUpAnimationName strcpy()s the name in; cUIScrollBar::setValues
                                     //       plays the frame it labels
    char mszDownAnimation[25];       // 0x0A5 [O]; [R] [0] = 0 (sb); [U] cUIScrollBar::setDownAnimationName strcpy; cUIScrollBar::setValues
    char unk_0BE[0x2];               // 0x0BE padding
    int mValue;                      // 0x0C0 [O]; [R] = 0; [U] cUIScrollBar::getValue getValue (lw); cUIScrollBar::setValues stores the position
    int mNumValues;                  // 0x0C4 [O]; [R] = 0; [U] cUIScrollBar::setValues (sw)
    int mPage;                       // 0x0C8 [O]; [R] = 0; [U] cUIScrollBar::setValues (sw)

    virtual ~cUIScrollBar();   // g++'s own symbol _$_12cUIScrollBar (the retail label renamed)
    void setScrollVisibile(bool bVisible);
    void setValues(int pos, int visible, int total);
    cUIScrollBar(cUIScreen* pScreen, cUIThing* pParent);
    void* cUIScrollBar1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUIScrollBar::cUIScrollBar1.
    cUIScrollBar();
#endif
    void setBackgroundObject(cUIThing* background);
    void setKnobObject(cUIThing* knob);
    void setUpArrowObject(cUIThing* upArrow);
    void setDownArrowObject(cUIThing* downArrow);
    void setHideOnEmpty(cUIThing* hideOnEmpty);
    void setHideState(int hideState);
    void setUpAnimationName(char* str);
    void setDownAnimationName(char* str);
    int getValue();
    virtual void render2D(float x, float y);
    virtual void setUIData(tUIBaseObject*);
};

CHECK_OFFSET(cUIScrollBar, mpObjBackground, 0x074);
CHECK_OFFSET(cUIScrollBar, mpObjKnob, 0x078);
CHECK_OFFSET(cUIScrollBar, mpUpArrow, 0x07C);
CHECK_OFFSET(cUIScrollBar, mpDownArrow, 0x080);
CHECK_OFFSET(cUIScrollBar, mpHideOnEmpty, 0x084);
CHECK_OFFSET(cUIScrollBar, meHideState, 0x088);
CHECK_OFFSET(cUIScrollBar, mszUpAnimation, 0x08C);
CHECK_OFFSET(cUIScrollBar, mszDownAnimation, 0x0A5);
CHECK_OFFSET(cUIScrollBar, unk_0BE, 0x0BE);
CHECK_OFFSET(cUIScrollBar, mValue, 0x0C0);
CHECK_OFFSET(cUIScrollBar, mNumValues, 0x0C4);
CHECK_OFFSET(cUIScrollBar, mPage, 0x0C8);
CHECK_SIZE(cUIScrollBar, 0xCC);
RETAIL_VTABLE_ALIAS("_vt$12cUIScrollBar", "cUIScrollBar_vtbl")

extern void* cUIScrollBar_vtbl[];

#endif /* UI_UISCROLLBAR_H */
