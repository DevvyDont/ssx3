#ifndef UI_UITEXTSCROLL_H
#define UI_UITEXTSCROLL_H
#pragma interface

// cUITextScroll: a scrolling multi-line text box (record type 0x20), word-wrapped into lines and optionally driven by
// a cUIScrollBar. Size 0xD0: cUIScreen::createObjectByStruct does operator new(0xD0, str_cUITextScroll) + the ctor
// cUITextScroll_cUITextScroll (cUIThing ctor cUIThing_cUIThing, vtable cUITextScroll_vtbl, mList ctor cList_cList, zeroes 0xB8..0xCC,
// cUITextScroll::setInputMap fills mInputMap), then moves the record's children into mList. Default ctor cUITextScroll::cUITextScroll1
// (ui/all_in_one_ui). Base: cUIThing (ui/uithing.h, 0x74) <- cListNode, written out flat below. EA source:
// d:/ssx/code/source/ui/uitextscroll.cpp (preview assert path); retail keeps its methods in ui/uitextscroll
// (0x3A1148-0x3A2068) and its inline accessors in ui/all_in_one_ui (0x3A6250-0x3A64F8).
// Methods: vtable cUITextScroll_vtbl slots 0 ~cUITextScroll (cUITextScroll__cUITextScroll), 9 setUIData (cUITextScroll::setUIData), 14 onInput
// (cUITextScroll::onInput), 15 updateLocale (cUITextScroll::updateLocale), 16 render2D (cUITextScroll::render2D), 21 getType (cUITextScroll::getType); line
// buffer helpers cUITextScroll::getFont, cUITextScroll::clearBuffer (free lines), cUITextScroll::allocLine, cUITextScroll::deleteLineByIndex; text setters
// cUITextScroll::addAsciiString / cUITextScroll::setAsciiString (ASCII), cUITextScroll::addUnicodeString, cUITextScroll::setUnicodeStringWrap / cUITextScroll::addUnicodeStringWrap (Unicode),
// cUITextScroll::addUnicodeStringByID (string id).
// Class name: the preview's cUITextScroll::getType (builds/x/v2/name_map_v2.tsv, cUITextScroll::getType) and On Tour.
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h. Members: SSX On Tour's DWARF (class cUITextScroll 0xF0: its cUIThing is 0x80 and
// it aligns tARGB to 16, so the members sit 0xC-0x20 later there; same order and types).

#include "layout.h"
#include "ui/uithing.h"
#include "util/list.h"

// EA's tAttrTextScroll (On Tour: 1 byte). Retail's accessors read and write it as a word (lw/sw 0x74); the ctor
// cUITextScroll_cUITextScroll clears bits 0/3/4/5 as a byte (lbu, andi 0xC6, sb).
struct tAttrTextScroll {
    unsigned int mMode : 1;          // bit 0 [O]; [U] cUITextScroll::setChatWindowMode (set), cUITextScroll::isChatWindowMode (get)
    unsigned int mFont : 2;          // bits 1-2 [O]; [U] cUITextScroll::setFontIndex setFont
    unsigned int mShadow : 1;        // bit 3 [O]; [U] cUITextScroll::hasShadow (get), cUITextScroll::setShadow (set)
    unsigned int mUnicode : 1;       // bit 4 [O]; [U] cUITextScroll::isUnicode (get), cUITextScroll::setUnicode (set)
    unsigned int mStaticColour : 1;  // bit 5 [O]; [R] the ctor clears it

    // The bodies of cUITextScroll's inline bit accessors ([O] hasShadow / isChatWindowMode, bool const), placed on the
    // bit struct because cUITextScroll's own accessors are the out-of-line copies retail keeps
    // (cUITextScroll::hasShadow, cUITextScroll::isChatWindowMode); callers use these, which inline.
    bool hasShadow() const { return mShadow; }
    bool isChatWindowMode() const { return mMode; }
};

CHECK_SIZE(tAttrTextScroll, 0x4);

struct cUIInput;

struct tARGB;
struct cFont;

struct cUITextScroll : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] cUITextScroll_vtbl (the ctor cUITextScroll_cUITextScroll, cUITextScroll::cUITextScroll1, the dtor
    //       cUITextScroll__cUITextScroll)
    // --- cUITextScroll
    // cUITextScroll's own slots ([R] cUITextScroll_vtbl; types [O] On Tour's class cUITextScroll):
    virtual char getType();   // 22 cUITextScroll::getType
    virtual void setShadow(bool a);                                        // 23 cUITextScroll::setShadow
    virtual void setUnicode(bool a);                                       // 24 cUITextScroll::setUnicode
    tAttrTextScroll mAttrTextScroll; // 0x074 [O]; [R] ctor cUITextScroll_cUITextScroll clears mMode/mShadow/mUnicode/mStaticColour
                                     //       (lbu/andi 0xC6/sb 0x74), cUITextScroll::cUITextScroll1 calls its ctor tAttrTextScroll_tAttrTextScroll; [U] setUIData
                                     //       cUITextScroll::setUIData (lw/sw), accessors cUITextScroll::setFontIndex..cUITextScroll::setUnicode, cUITextScroll::setChatWindowMode/90
    tARGB mShadowColour;             // 0x078 [O]; [U] setUIData cUITextScroll::setUIData copies it (ldl/ldr); cUITextScroll::setShadowColour (set)
    char mInputMap[4];               // 0x088 [O]; [R] cUITextScroll::setInputMap (called by the ctor) fills the four bytes; [U] onInput
                                     //       cUITextScroll::onInput (lb 0x88 / 0x89)
    cList mList;                     // 0x08C [O] the text lines' child objects (util/list.h); [R] ctor cList_cList on
                                     //       this + 0x8C, dtor cUITextScroll__cUITextScroll (cList::destroyList, vptrs 0xA4 / 0xA0 / 0x94);
                                     //       createObjectByStruct adds the record's children (cList::addToEnd on o + 0x8C);
                                     //       [U] cUITextScroll::first..cUITextScroll::addToEnd (first/last/getByIndex/addToFront/addToEnd)
    tARGB mSelectedColour;           // 0x0A8 [O]; [U] cUITextScroll::setSelectedColour (set, ldl/ldr), render2D cUITextScroll::render2D
    cUIThing* mpScrollBar;           // 0x0B8 [O] cUIScrollBar*; [R] = 0; [U] cUITextScroll::setScrollBar setScrollBar (sw); render2D
    unsigned short** mpLineOffset;   // 0x0BC [O] line start offsets (allocated); [R] = 0; [U] cUITextScroll::allocLine,
                                     //       cUITextScroll::clearBuffer (free), cUITextScroll::deleteLineByIndex, cUITextScroll::addUnicodeString, render2D
    unsigned int mStringID;          // 0x0C0 [O]; [R] = 0; [U] cUITextScroll::setAsciiString / cUITextScroll::addUnicodeStringByID (sw), cUITextScroll::updateLocale (lw)
    unsigned short mSelectedIndex;   // 0x0C4 [O]; [R] = 0 (sh); [U] cUITextScroll::setSelectedIndex (sh), cUITextScroll::getSelectedIndex (lhu), onInput
    unsigned short mLinesOffset;     // 0x0C6 [O]; [R] = 0; [U] cUITextScroll::setLineOffset (sh), cUITextScroll::getLineOffset (lhu), onInput, render2D
    unsigned short mLineSize;        // 0x0C8 [O] line count; [R] = 0; [U] cUITextScroll::getLineSize (lhu), allocLine / cUITextScroll::clearBuffer
    char unk_0CA[0x2];               // 0x0CA padding
    float mPixelOffset;              // 0x0CC [O] float; [R] = 0 (sw zero); [U] render2D cUITextScroll::render2D (lwc1 $f13 = y offset)

    // Methods bound to their retail symbols by asm labels.
    void updateLocale();
    virtual bool onInput(const cUIInput* input);
    void render2D(float x, float y);
    void clearBuffer();
    int allocLine();
    void addAsciiString(char* str);
    void addUnicodeString(const unsigned short* str);
    void setAsciiString(char* str);
    void setUnicodeStringWrap(const unsigned short* pString);
    void addUnicodeStringWrap(const unsigned short* vstr);
    void addUnicodeStringByID(unsigned int id);
    void deleteLineByIndex(int idx);
    int getStringByIndex(int i);
    void* cUITextScroll1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUITextScroll::cUITextScroll1.
    cUITextScroll();
    // Host build: the constructor (On Tour cUITextScroll(cUIScreen* pState, cUIThing* pParent)) and the
    // destructor; the PS2 build keeps retail's cUITextScroll_cUITextScroll / cUITextScroll__cUITextScroll as C.
    cUITextScroll(cUIScreen* pState, cUIThing* pParent) __asm__("cUITextScroll_cUITextScroll");
    virtual ~cUITextScroll();
#endif
    void setFontIndex(unsigned char font);
    bool hasShadow() const;
    bool isUnicode() const;
    void setShadowColour(tARGB* in);
    void setChatWindowMode();
    bool isChatWindowMode() const;
    void setSelectedColour(tARGB* in);
    void setScrollBar(cUIThing* scrollBar);
    void setLineOffset(short linesOffset);
    unsigned short getLineOffset();
    unsigned short getLineSize();
    void setSelectedIndex(short selectedIndex);
    unsigned short getSelectedIndex();
    cFont* getFont();   // [O]
    void setInputMap(char value);
    virtual void setUIData(tUIBaseObject* pObj);
    // the line-list wrappers (ui/all_in_one_ui)
    cListNode* first();
    int* last();
    cListNode* getByIndex(int index);
    void addToFront(cListNode* node);
    void addToEnd(cListNode* node);
};

CHECK_OFFSET(cUITextScroll, mAttrTextScroll, 0x074);
CHECK_OFFSET(cUITextScroll, mShadowColour, 0x078);
CHECK_OFFSET(cUITextScroll, mInputMap, 0x088);
CHECK_OFFSET(cUITextScroll, mList, 0x08C);
CHECK_OFFSET(cUITextScroll, mSelectedColour, 0x0A8);
CHECK_OFFSET(cUITextScroll, mpScrollBar, 0x0B8);
CHECK_OFFSET(cUITextScroll, mpLineOffset, 0x0BC);
CHECK_OFFSET(cUITextScroll, mStringID, 0x0C0);
CHECK_OFFSET(cUITextScroll, mSelectedIndex, 0x0C4);
CHECK_OFFSET(cUITextScroll, mLinesOffset, 0x0C6);
CHECK_OFFSET(cUITextScroll, mLineSize, 0x0C8);
CHECK_OFFSET(cUITextScroll, unk_0CA, 0x0CA);
CHECK_OFFSET(cUITextScroll, mPixelOffset, 0x0CC);
CHECK_SIZE(cUITextScroll, 0xD0);

extern void* cUITextScroll_vtbl[];

extern "C" unsigned char* tAttrTextScroll_tAttrTextScroll(unsigned char* attr);

#endif /* UI_UITEXTSCROLL_H */
