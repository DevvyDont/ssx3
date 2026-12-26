#ifndef UI_UILISTBOX_H
#define UI_UILISTBOX_H
#pragma interface

// cUIListBox: a list of up to 32 text entries (ASCII, Unicode or string-table id, each with a user data pointer), one of
// them current (record type 0x12). Size 0x31C: cUIScreen::createObjectByStruct does operator new(0x31C, "UIListBox"...)
// + the ctor cUIListBox_cUIListBox (cUIThing ctor cUIThing_cUIThing, vtable cUIListBox_vtbl, clears the entries, mNumEntries,
// mCurrentEntry, mStaticColour = gStaticColour); default ctor cUIListBox::cUIListBox1 (ui/all_in_one_ui). Base:
// cUIThing (ui/uithing.h,
// 0x74) <- cListNode, written out flat below. EA source: d:/ssx/code/source/ui/uilistbox.cpp (preview assert path);
// retail keeps its methods in ui/uilistbox (0x399768-0x3993F8), ui/uilistbox (0x39A3F8-0x39A928) and its inline
// accessors in ui/all_in_one_ui (0x3A5658-0x3A57B8).
// Methods: vtable cUIListBox_vtbl slots 0 ~cUIListBox (_$_10cUIListBox), 9 setUIData (cUIListBox::setUIData), 14
// onInput (cUIListBox::onInput), 15 updateLocale (cUIListBox::updateLocale), 16 render2D (cUIListBox::render2D), 21
// getType (cUIListBox::getType), 22 setShadow (cUIListBox::setShadow), 23 setUseStaticColour
// (cUIListBox::setUseStaticColour); cUIListBox_addEntryByAsciiString, cUIListBox::addEntryByUnicodeString,
// cUIListBox::addEntryByStringID, cUIListBox::deleteAllEntries (clear; the dtor calls it),
// cUIListBox::getCurrentAsciiText / cUIListBox::getCurrentEntryData (current entry's ASCII text / data),
// cUIListBox_getEntryByData (find by data), cUIListBox::setCurrentEntryByIndex (setCurrentEntry),
// cUIListBox::setEntryDataByIndex (setEntryData), cUIListBox::setEntryByAsciiString, cUIListBox::setCallbackListBox,
// cUIListBox::getFont, cUIListBox::setUnicodePrivate (setEntryUnicode).
// Class name: the preview's cUIListBox::getType (builds/x/v2/name_map_v2.tsv, cUIListBox::getType) and On Tour.
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h. Members: SSX On Tour's DWARF (class cUIListBox 0x340: its cUIThing is 0x80 and it
// aligns tARGB to 16, so mAttrListBox / the colours / the entries sit 0xC / 0x18 later there; the entry array is
// the same 32 x 0x14).

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h"

// EA's tAttrListBox (On Tour: 1 byte). Retail's accessors read and write it as a word (lw/sw 0x74); only the ctor
// cUIListBox_cUIListBox touches it as a byte (lbu/sb 0x74).
struct tAttrListBox {
    unsigned int mFont : 2;          // bits 0-1 [O]; [U] cUIListBox::setFontIndex setFont
    unsigned int mShadow : 1;        // bit 2 [O]; [R] ctor sets it; [U] cUIListBox::hasShadow hasShadow, cUIListBox::setShadow setShadow
    unsigned int mUnicode : 1;       // bit 3 [O]; [R] ctor clears it
    unsigned int mCallback : 1;      // bit 4 [O]; [R] ctor clears it
    unsigned int mStaticColour : 1;  // bit 5 [O]; [U] cUIListBox::getUseStaticColour getUseStaticColour, cUIListBox::setUseStaticColour setUseStaticColour

    // The bodies of cUIListBox's inline bit accessors ([O] hasShadow / getUseStaticColour, bool const), placed on the
    // bit struct because cUIListBox's own accessors are the out-of-line copies retail keeps (cUIListBox::hasShadow,
    // cUIListBox::getUseStaticColour); callers use these, which inline.
    bool hasShadow() const { return mShadow; }
    bool getUseStaticColour() const { return mStaticColour; }
};

CHECK_SIZE(tAttrListBox, 0x4);

// EA's tListBoxEntry (On Tour: 0x14, same in retail: the ctor's clear loop steps 20 bytes, 32 times).
struct tListBoxEntry {
    unsigned int mStringID;          // 0x00 [O]; [U] cUIListBox::addEntryByStringID; updateLocale cUIListBox::updateLocale (lw 0x98 + i*0x14)
    const unsigned short* mpString;  // 0x04 [O]; [U] cUIListBox::setUnicodePrivate / setEntryByAsciiString free and replace it (lw/sw 0x9C + i*0x14)
    const char* mpAsciiString;       // 0x08 [O]; [U] cUIListBox_addEntryBy* (sw 0xA0 + i*0x14), cUIListBox::getCurrentAsciiText (lw)
    void* mpData;                    // 0x0C [O]; [U] cUIListBox_addEntryBy* (sw 0xA4 + i*0x14), cUIListBox::getCurrentEntryData / cUIListBox_getEntryByData (lw),
                                     //      cUIListBox::setEntryDataByIndex (sw)
    char mUnicodeBufferSize;         // 0x10 [O]; [U] cUIListBox::setEntryByAsciiString (lb 0xA8 + i*0x14)
    char unk_11[0x3];                // 0x11 padding

    // Constructor / destructor: g++ 2.95 names their symbols itself (__<n>cX, _$_<n>cX).
    tListBoxEntry() __asm__("__13tListBoxEntry");
};

CHECK_OFFSET(tListBoxEntry, mStringID, 0x00);
CHECK_OFFSET(tListBoxEntry, mpString, 0x04);
CHECK_OFFSET(tListBoxEntry, mpAsciiString, 0x08);
CHECK_OFFSET(tListBoxEntry, mpData, 0x0C);
CHECK_OFFSET(tListBoxEntry, mUnicodeBufferSize, 0x10);
CHECK_SIZE(tListBoxEntry, 0x14);

struct tARGB;

struct cUIListBox : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] cUIListBox_vtbl (the ctor cUIListBox_cUIListBox, cUIListBox::cUIListBox1, the dtor cUIListBox__cUIListBox)
    // --- cUIListBox
    // EA's tUILBEvent: the Event a state's onWidgetListBox(pListBox, Event) receives. [O] On Tour enum
    // cUIListBox::tUILBEvent, names and values; [U] cUIListBox::onInput (ui/uilistbox) sends kONLEFT / kONRIGHT for a
    // horizontal box, kONDOWN / kONUP for a vertical one (down selects the previous entry) and kONPREVIOUS for back.
    enum tUILBEvent {
        kONLEFT = 0,
        kONRIGHT = 1,
        kONUP = 2,
        kONDOWN = 3,
        kONPREVIOUS = 4
    };

    // cUIListBox's own slots ([R] cUIListBox_vtbl; types [O] On Tour's class cUIListBox):
    virtual char getType();            // 22
    virtual void setShadow(bool a);                                        // 23 cUIListBox::setShadow
    virtual void setUseStaticColour(bool a);                               // 24 cUIListBox::setUseStaticColour
    tAttrListBox mAttrListBox;       // 0x074 [O] tAttrListBox; [R] the ctor cUIListBox_cUIListBox sets mShadow, clears mUnicode /
                                     //       mCallback (lbu/sb 0x74), cUIListBox::cUIListBox1 calls its ctor tAttrListBox_tAttrListBox; [U] setUIData
                                     //       cUIListBox::setUIData (lw/sw), accessors cUIListBox::setFontIndex..cUIListBox::setUseStaticColour (lw/sw)
    tARGB mShadowColour;             // 0x078 [O]; [U] setUIData cUIListBox::setUIData copies it from the record; cUIListBox::setShadowColour
                                     //       setShadowColour (ldl/ldr); render2D
    tARGB mStaticColour;             // 0x088 [O]; [R] = gStaticColour (the ctor); [U] setUIData; cUIListBox::setStaticColour setStaticColour
    tListBoxEntry mpEntries[32];     // 0x098 [O]; [R] the ctor clears all 32 (sw/sb loop + memset(this + 0x98, 0, 640));
                                     //       [U] cUIListBox_addEntryBy*, cUIListBox::setEntryByAsciiString, cUIListBox::deleteAllEntries (clear),
                                     //       cUIListBox::getCurrentAsciiText..cUIListBox::setEntryDataByIndex, updateLocale cUIListBox::updateLocale, render2D
    unsigned char mNumEntries;       // 0x318 [O]; [R] = 0; [U] lbu/sb in the add/clear functions; cUIListBox::getNumEntries (lbu)
    unsigned char mCurrentEntry;     // 0x319 [O]; [R] = 0; [U] onInput cUIListBox::onInput (lbu/sb), cUIListBox::setCurrentEntryByIndex setCurrent;
                                     //       cUIListBox::getCurrentEntryIndex getCurrentEntryIndex (lbu)
    char unk_31A[0x2];               // 0x31A padding

    // Methods bound to their retail symbols by asm labels.
    virtual ~cUIListBox();   // g++'s own symbol _$_10cUIListBox (the retail label renamed)
    int getFont();
    void setUnicodePrivate(unsigned char idx, const unsigned short* str);
    unsigned char addEntryByAsciiString(const char* text, unsigned int data)
        __asm__("cUIListBox_addEntryByAsciiString");
    unsigned char addEntryByUnicodeString(unsigned short* str, int data);
    unsigned char addEntryByStringID(unsigned int id, void* data);
    void deleteAllEntries();
    int getCurrentAsciiText();
    int getCurrentEntryData() const;
    bool getEntryByData(int key, unsigned char* out) __asm__("cUIListBox_getEntryByData");
    void setCurrentEntryByIndex(int Index);
    void setEntryDataByIndex(int Index, int value);
    void setEntryByAsciiString(unsigned char idx, const char* text, void* data);  // [O] signature
    void setCallbackListBox(int count);
    void* cUIListBox1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUIListBox::cUIListBox1.
    cUIListBox();
    // Host build: the constructor (On Tour cUIListBox(cUIScreen* pState, cUIThing* pParent)); the PS2 build keeps
    // retail's cUIListBox_cUIListBox as a C function.
    cUIListBox(cUIScreen* pState, cUIThing* pParent) __asm__("cUIListBox_cUIListBox");
#endif
    void setFontIndex(unsigned char font);
    bool hasShadow() const;
    bool getUseStaticColour() const;
    bool isWrapping() const;
    void setWrapping(bool enable);
    void setShadowColour(tARGB* in);
    void setStaticColour(tARGB* in);
    unsigned char getCurrentEntryIndex() const { return mCurrentEntry; }
    unsigned char getNumEntries() { return mNumEntries; }
    virtual void updateLocale();
    virtual void render2D(float x, float y);
    virtual void setUIData(tUIBaseObject* pObj);
    virtual bool onInput(const cUIInput* in);
};

CHECK_OFFSET(cUIListBox, mAttrListBox, 0x074);
CHECK_OFFSET(cUIListBox, mShadowColour, 0x078);
CHECK_OFFSET(cUIListBox, mStaticColour, 0x088);
CHECK_OFFSET(cUIListBox, mpEntries, 0x098);
CHECK_OFFSET(cUIListBox, mNumEntries, 0x318);
CHECK_OFFSET(cUIListBox, mCurrentEntry, 0x319);
CHECK_OFFSET(cUIListBox, unk_31A, 0x31A);
CHECK_SIZE(cUIListBox, 0x31C);
RETAIL_VTABLE_ALIAS("_vt$10cUIListBox", "cUIListBox_vtbl")

extern void* cUIListBox_vtbl[];

extern "C" unsigned char* tAttrListBox_tAttrListBox(unsigned char* attr);

#endif /* UI_UILISTBOX_H */
