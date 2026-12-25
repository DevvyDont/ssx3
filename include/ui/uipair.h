#ifndef UI_UIPAIR_H
#define UI_UIPAIR_H
#pragma interface

// cUIPair: a UI object that pairs a label ("entry") with a widget (record type 0x15; menus use it for option rows).
// Size 0x80: cUIScreen::createObjectByStruct does operator new(0x80, "UIPair") + the cUIThing ctor cUIThing_cUIThing, stores
// cUIPair_vtbl (D_00494868), constructs mAttrPair (tAttrPair::tAttrPair on this + 0x74), sets cUIThing::mAttr bit 1, zeroes
// mpEntry / mpWidget, then adopts the two children the record names. Default ctors cUIPair::cUIPair1 / cUIPair::cUIPair
// (ui/all_in_one_ui). Base: cUIThing (ui/uithing.h, 0x74) <- cListNode, written out flat below. EA source:
// d:/ssx/code/source/ui/uipair.cpp (preview assert path); retail keeps its methods in ui/uipair (0x39BAB0-0x39C240).
// Methods: vtable slots 0 ~cUIPair (cUIPair__cUIPair), 1-2 traverseFlat/traverseRecurse, 3 setActive, 6 setFocus,
// 8 setVisible, 9 setUIData, 14 onInput, 15 updateLocale, 16 render2D, 18 update, 21 getType; cUIPair::destroyPair;
// accessors cUIPair::getEntry..cUIPair::setWidget (ui/all_in_one_ui).
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h. Members: SSX On Tour's DWARF (class cUIPair 0x90; each member 0xC later there).

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h"

// EA's tAttrPair (On Tour: 2 bytes; unsigned char bitfields, each pivot in its own byte).
struct tAttrPair {
    unsigned char mEntryPivot : 6;   // byte 0 [O]; [R] cleared by tAttrPair::tAttrPair (lbu/sb 0)
    unsigned char mWidgetPivot : 6;  // byte 1 [O]; [R] cleared by tAttrPair::tAttrPair (lbu/sb 1)

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    tAttrPair() __asm__("__9tAttrPair");
};

CHECK_SIZE(tAttrPair, 0x2);

struct cUIThing;

struct cUIPair : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] cUIPair_vtbl D_00494868 (createObjectByStruct, cUIPair::cUIPair1, cUIPair::cUIPair, the dtor)
    // --- cUIPair
    // EA's tUIPairEvent: the Event a state's onWidgetPair(pPair, Event) receives. [O] On Tour enum
    // cUIPair::tUIPairEvent, names and values; [U] cUIPair::onInput reports the state events kONNEXT / kONPREV (5 / 6)
    // as kONNEXT / kONPREVIOUS.
    enum tUIPairEvent {
        kONNEXT = 0,
        kONPREVIOUS = 1
    };

    // cUIPair's own slots ([R] cUIPair_vtbl; types [O] On Tour's class cUIPair):
    virtual char getType();               // 22
    tAttrPair mAttrPair;             // 0x074 [O] tAttrPair (2 bytes); [R] its ctor tAttrPair::tAttrPair on this + 0x74
                                     //       (createObjectByStruct, cUIPair::cUIPair1, cUIPair::cUIPair)
    char unk_076[0x2];               // 0x076 padding
    cUIThing* mpEntry;               // 0x078 [O]; [R] = 0, then the record's first child (hash rec+0x20);
                                     //       [U] cUIPair::getEntry getEntry (lw), cUIPair::setEntry setEntry (deletes the old one);
                                     //       cUIPair::destroyPair, setActive/setVisible/setFocus, traverseRecurse, render2D, update
    cUIThing* mpWidget;              // 0x07C [O]; [R] = 0, then the second child (its mAttr bit 0 cleared);
                                     //       [U] cUIPair::getWidget getWidget (lw), cUIPair::setWidget setWidget; the same methods

    virtual ~cUIPair();   // g++'s own symbol _$_7cUIPair (the retail label renamed)
    void destroyPair();
    cUIPair(cUIScreen* pScreen, cUIThing* pParent);
    void* cUIPair1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUIPair::cUIPair1.
    cUIPair();
#endif
    cUIThing* getEntry() const;
    void setEntry(cUIThing* obj);
    cUIThing* getWidget() const;
    void setWidget(cUIThing* obj);
    virtual void setActive(bool on);
    virtual void setVisible(int on);
    virtual void setFocus(int on);
    virtual void updateLocale();
    virtual void render2D(float x, float y);
    virtual void update(unsigned short ev);
    virtual void* traverseRecurse(cListOperator* pOperator);
    virtual void setUIData(tUIBaseObject*);
    virtual void* traverseFlat(cListOperator* pOperator);
    virtual bool onInput(const cUIInput* in);
};

CHECK_OFFSET(cUIPair, mAttrPair, 0x074);
CHECK_OFFSET(cUIPair, unk_076, 0x076);
CHECK_OFFSET(cUIPair, mpEntry, 0x078);
CHECK_OFFSET(cUIPair, mpWidget, 0x07C);
CHECK_SIZE(cUIPair, 0x80);
RETAIL_VTABLE_ALIAS("_vt$7cUIPair", "cUIPair_vtbl")

extern void* cUIPair_vtbl[];

#endif /* UI_UIPAIR_H */
