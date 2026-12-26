#ifndef UI_UIMENU_H
#define UI_UIMENU_H
#pragma interface

// cUIMenu: a UI group whose children are selectable items (the "Menu0000" / "MenuFroms" widgets of the FE and overlay
// screens). EA's source is d:/ssx/code/source/ui/uimenu.cpp (preview assert path). Retail spreads its code over
// ui/uimenu (cUIMenu::setFocus .. cUIMenu::getNext, cUIMenu::getPrev), ui/uimenu (cUIMenu::setSelected ..
// cUIMenu::setSelectedByIndex) and ui/all_in_one_ui (the constructor cUIMenu::cUIMenu, the destructor cUIMenu__cUIMenu,
// getType
// and the out-of-line inline accessors tAttrMenu::tAttrMenu .. cUIMenu::getSelectedIndex).
//
// Size 0xA8: cUIScreen::createObjectByStruct (record type 0x13) does operator new(0xA8, "UIMenu") and builds it inline
// (cUIThing ctor cUIThing_cUIThing, cUIGroup's vtable, cList ctor cList_cList at 0x74, cUIMenu's vtable, tAttrMenu ctor
// tAttrMenu::tAttrMenu at 0x90, then the stores below); cUIMenu::cUIMenu is the same constructor out of line. Retail vtable
// _vt$7cUIMenu = D_00494928 (cUIMenu_vtbl).
// Bases: cUIGroup (0x90 bytes: cUIThing 0x74 + cList mList 0x1C; ui/uigroup.h, tag "cUIGroup" 0x90) <- cUIThing <-
// cListNode, written out flat below. The vptr is cUIThing's (0x8).
//
// A real subclass of cUIGroup (its own members FLAT), like main/game.h: every field at its retail offset, no C++ inheritance or virtuals.
// Member names are EA's, from SSX On Tour's PSP DWARF (class cUIMenu, size 0xC0: its cUIGroup is 0xA0, so every
// cUIMenu member sits exactly 0x10 later there), placed at retail offsets by:
//   [P] the July 2003 preview's inline accessors (linkonce names isFlipInput / setFlipInput / getScrollIndex /
//       getScrollOffset / getScrollNum / setScrollIndex / setScrollNum / setScrollOffset / getSelected /
//       getSelectedIndex, in that declaration order). Retail keeps out-of-line copies of them in the same order in
//       ui/all_in_one_ui (cUIMenu::isFlipInput .. cUIMenu::getSelectedIndex), which places each one; retail adds
//       get/set pairs for two more
//       tAttrMenu bits (cUIMenu::isDisableDirSound/cUIMenu::setDisableDirSound bit 3, cUIMenu::isCreateThead/cUIMenu::setCreateThread bit 0);
//   [R] retail's constructors (cUIMenu::cUIMenu and the inlined copy in cUIScreen::createObjectByStruct), the
//       destructor cUIMenu__cUIMenu and the 0xA8 allocation;
//   [U] how retail code uses the field;
//   [O] On Tour's member order and types alone, where the fields on both sides of it are placed by [P] or [R].
//
// mAttrMenu is EA's tAttrMenu (On Tour: 1 byte, unsigned char bitfields, LSB first), defined below. Its constructor
// tAttrMenu::tAttrMenu clears the 4 bits with a byte access (lbu/andi 0xF0/sb), while every accessor and the menu code
// read-modify-write the aligned word at 0x90 (lw/sw): g++ 2.95 does exactly that for a 1-byte bitfield struct
// embedded in a word-aligned object (SLOW_BYTE_ACCESS). Checked with ee-gcc 2.95.3 -O2: `p->mFlipInput = 0 ...` on a
// tAttrMenu* gives lbu/andi 0xf0/sb, `self->mAttrMenu.mFlipInput = enable != 0` gives retail cUIMenu::setFlipInput's
// lw/sltu/li -3/sll/and/or/sw, and a bool getter gives lw/sra/andi (cUIMenu::isFlipInput). mInputMap follows at 0x91.

#include "layout.h"
#include "vtable.h"
#include "ui/uigroup.h"
#include "ui/uithing.h"
#include "util/list.h"

struct cUIAnimation;
struct cUIScreen;
struct cListNode;
struct cUIScrollBar;

// EA's tAttrMenu (On Tour DWARF: struct tAttrMenu, size 0x1). Retail: tAttrMenu::tAttrMenu() is tAttrMenu::tAttrMenu.
struct tAttrMenu {
    unsigned char mCreateThread : 1;    // bit 0 [U] cUIMenu::isCreateThead/cUIMenu::setCreateThread; passed to cUIMenu::setSelected by onInputChangeItem
    unsigned char mFlipInput : 1;       // bit 1 [P] isFlipInput/setFlipInput
                                        //       (cUIMenu::isFlipInput/cUIMenu::setFlipInput)
    unsigned char mScrollMenu : 1;      // bit 2 [O]; [U] cUIMenu::setScrollableMenu sets it; getNext / cUIMenu::getPrev
                                        //       / cUIMenu::findFirstHighlightable /
                                        //       cUIMenu::reverseFindFirstHighlightable / onInputChangeItem test it
    unsigned char mDisableDirSound : 1; // bit 3 [O]; [U] cUIMenu::isDisableDirSound/cUIMenu::setDisableDirSound; cUIMenu::onInput tests it

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    tAttrMenu() __asm__("__9tAttrMenu");
};

CHECK_SIZE(tAttrMenu, 0x1);

struct cUIThing;

struct cUIMenu : public cUIGroup {
    // cUIGroup (ui/uigroup.h, 0x90): the vptr at 0x008:
    //   [R] _vt$7cUIMenu D_00494928 (cUIMenu_vtbl), stored after cUIGroup's D_004949E8; the destructor stores
    //       cUIGroup's back
    // cUIMenu's uses of cUIThing's fields:
    //   mAttr: [U] cUIMenu::setFocus, cUIMenu::getNext and cUIMenu::onInput test its bits
    //   mpEvents: [U] cUIThing::getKeyframerEvent
    //   mPosition: [U] cUIMenu::render2D
    //   mpScreen: [U] cUIScreen::playFrame(mpScreen, ...) in cUIMenu::setSelected, cUIMenu::setFocus, cUIMenu::onInput
    //   mList: [U] cList::size(&mList) in cUIMenu::setScrollableMenu / setUIData, cList::getByIndex in the menu code
    // --- cUIMenu
    // EA's tUIMenuEvent: the Event a state's onWidgetMenu(pMenu, Event, index) receives. [O] On Tour enum
    // cUIMenu::tUIMenuEvent, names and values. [U] retail fits: cUIMenu::getNext / getPrev ask kISHIGHLIGHTABLE (1)
    // for each row; cUIMenu::onInputChangeItem sends kSCROLLUP (2) or kSCROLLDOWN (3), then kSCROLLUPDATE (4) with the
    // new offset and kSCROLLCHANGE (5); cUIMenu::onInput sends kONNEXT / kONPREVIOUS / kONOPTION / kONMISC (6..9) for
    // the state events kONNEXT / kONPREV / kONOPTION / kONMISC (5..8).
    enum tUIMenuEvent {
        kISSELECTABLE = 0,
        kISHIGHLIGHTABLE = 1,
        kSCROLLUP = 2,
        kSCROLLDOWN = 3,
        kSCROLLUPDATE = 4,
        kSCROLLCHANGE = 5,
        kONNEXT = 6,
        kONPREVIOUS = 7,
        kONOPTION = 8,
        kONMISC = 9
    };

    // What a state's onWidgetMenu / onWidgetPair answers a key with, as bits (names ours). [U] cUIMenu::onInput plays
    // the
    // row's keyframer event for kREPLY_PLAYEVENT and hands back the row's sound 1 (select) or 0 (error) for the other
    // two.
    enum tUIMenuReply {
        kREPLY_NOTHING = 0,
        kREPLY_SELECTSOUND = 1,
        kREPLY_ERRORSOUND = 0x10,
        kREPLY_PLAYEVENT = 0x100,
        kREPLY_DEFAULT = kREPLY_PLAYEVENT | kREPLY_SELECTSOUND,
        kREPLY_REFUSE = kREPLY_PLAYEVENT | kREPLY_ERRORSOUND
    };

    // The "no item" index (names ours): [U] cUIMenu::findFirstHighlightable returns it when no item can be highlighted
    // and treats it as "from the start"; [R] the ctor stores it in mStoredIndex.
    enum { kNoItem = 0xFF };

    // cUIMenu's own slots ([R] cUIMenu_vtbl; types [O] On Tour's class cUIMenu):
    virtual char getType();   // 22 cUIMenu::getType
    tAttrMenu mAttrMenu;             // 0x090 [O] tAttrMenu; [P] isFlipInput/setFlipInput (bit 1, lw/sw the word at 0x90;
                                     //       retail cUIMenu::isFlipInput/cUIMenu::setFlipInput); [R] tAttrMenu() tAttrMenu::tAttrMenu clears
                                     //       bits 0-3 (byte); [U] cUIMenu::getNext / onInput / setScrollableMenu (bit
                                     //       2)
    signed char mInputMap[4];        // 0x091 [O] char mInputMap[4]; [U] cUIMenu::setInputMap stores 4 bytes (sb 0x91..0x94),
                                     //       cUIMenu::onInput reads them (lb)
    unsigned char mScrollItemCurrent; // 0x095 [P] getScrollIndex/setScrollIndex/getSelectedIndex (lbu/sb 0x95; retail
                                     //       cUIMenu::getScrollIndex/cUIMenu::setScrollIndex/cUIMenu::getSelectedIndex); [R] = 0; [U] the selected row
                                     //       (fe/fepopupmisc reads/writes menu + 0x95)
    unsigned char mScrollItemNum;    // 0x096 [P] getScrollNum/setScrollNum (lbu/sb 0x96; retail cUIMenu::getScrollNum/cUIMenu::setScrollNum);
                                     //       [R] = 0; [U] cUIMenu::setUIData / setScrollableMenu store the item count
    unsigned char mScrollItemNumVisible; // 0x097 [O]; [R] = 0; [U] cUIMenu::setUIData / setScrollableMenu store it,
                                     //       cUIMenu::render2D / onInputChangeItem / setSelectedByIndex read it
    unsigned char mScrollItemOffset; // 0x098 [P] getScrollOffset/setScrollOffset (lbu/sb 0x98; retail cUIMenu::getScrollOffset/
                                     //       cUIMenu::setScrollOffset); [R] = 0
    char unk_099[0x3];               // 0x099 padding
    cUIScrollBar* mpScrollBar;       // 0x09C [O]; [R] = 0; [U] cUIMenu::setScrollBar stores it, cUIMenu::render2D reads it
    cUIThing* mpSelected;            // 0x0A0 [P] getSelected (lw 0xA0; retail cUIMenu::getSelected); [R] = 0; [U] cUIMenu::setSelected
                                     //       stores the item, cUIMenu::setFocus / onInput read it
    unsigned char mStoredIndex;      // 0x0A4 [O]; [R] = 0xFF; [U] cUIMenu::setSelected / setSelectedByIndex store it (sb),
                                     //       cUIMenu::setFocus reads it (lbu)
    char unk_0A5[0x3];               // 0x0A5 padding (placed by the 0xA8 allocation)

    cUIMenu(cUIScreen* pScreen, cUIThing* pParent);
    void setInputMap(char value);
    unsigned char getNext();
    unsigned char getPrev();
    void setSelected(cUIThing* item, bool play);
    bool onInputChangeItem(unsigned char OldScrollItemCurrent);
    void setScrollableMenu(unsigned char NumItems);
    void setScrollBar(cUIScrollBar* scrollBar);
    unsigned char findFirstHighlightable(unsigned char start);
    unsigned char reverseFindFirstHighlightable(unsigned char idx);
    void setSelectedByIndex(unsigned char idx);
    bool isFlipInput() const;
    void setFlipInput(bool enable);
    bool isDisableDirSound() const;
    void setDisableDirSound(bool enable) { mAttrMenu.mDisableDirSound = enable != 0; }
    bool isCreateThead() const;
    void setCreateThread(int createThread);
    unsigned char getScrollIndex() const;
    unsigned char getScrollOffset() const;
    unsigned char getScrollNum() const { return mScrollItemNum; }
    void setScrollIndex(unsigned char scrollItemCurrent);
    void setScrollNum(unsigned char scrollItemNum);
    void setScrollOffset(unsigned char scrollItemOffset);
    cUIThing* getSelected() const;
    unsigned char getSelectedIndex() const { return mScrollItemCurrent; }
    virtual void setUIData(tUIBaseObject*);
    virtual void setFocus(int on);
    virtual void render2D(float x, float y);
    virtual bool onInput(const cUIInput* in);
};

CHECK_OFFSET(cUIMenu, mAttrMenu, 0x090);
CHECK_OFFSET(cUIMenu, mInputMap, 0x091);
CHECK_OFFSET(cUIMenu, mScrollItemCurrent, 0x095);
CHECK_OFFSET(cUIMenu, mScrollItemNum, 0x096);
CHECK_OFFSET(cUIMenu, mScrollItemNumVisible, 0x097);
CHECK_OFFSET(cUIMenu, mScrollItemOffset, 0x098);
CHECK_OFFSET(cUIMenu, unk_099, 0x099);
CHECK_OFFSET(cUIMenu, mpScrollBar, 0x09C);
CHECK_OFFSET(cUIMenu, mpSelected, 0x0A0);
CHECK_OFFSET(cUIMenu, mStoredIndex, 0x0A4);
CHECK_OFFSET(cUIMenu, unk_0A5, 0x0A5);
CHECK_SIZE(cUIMenu, 0xA8);
RETAIL_VTABLE_ALIAS("_vt$7cUIMenu", "cUIMenu_vtbl")

extern void* cUIMenu_vtbl[];

#endif /* UI_UIMENU_H */
