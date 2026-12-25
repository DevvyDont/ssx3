#ifndef UI_UITEXT_H
#define UI_UITEXT_H
#pragma interface

// cUIText: a text object on a UI screen (object type 0x17: getType, cUIText::getType, returns 0x17).
// cUIScreen::createObjectByStruct allocates it with `cMemMan_alloc(0xBC, "UIText", ...)` and runs its constructor
// cUIText::cUIText, which calls the cUIThing constructor and stores _vt$7cUIText (cUIText_vtbl): 0xBC bytes.
//
// A real subclass of cUIThing (its own members FLAT), like main/game.h: every field at its retail offset, no C++ inheritance or virtuals yet.
// Base class: cUIThing (0x00-0x74, written out below with the names and evidence of ui/uithing.h; cUIThing's own base
// is cListNode). cUIText's members follow at 0x74.
//
// Member names are EA's, from SSX On Tour's PSP DWARF (class cUIText), placed at retail offsets by:
//   [P] the July 2003 preview's inline accessors (setFontIndex/hasShadow/isUnicode lw 0x6C, setShadowColour 0x70,
//       setStaticColour 0x80). Retail keeps their out-of-line copies in the same order (cUIText::getType getType ...
//       cUIText::getStringID in ui/all_in_one_ui), which places each one: retail = preview + 8 (cUIThing grew from 0x6C
//       to 0x74),
//       and + 0x18 after mStaticColour (retail added mDisabledColour, as On Tour has);
//   [R] retail's constructor cUIThing_cUIThing + cUIText::cUIText;
//   [U] how retail code uses the field;
//   [O] On Tour's member order alone, where the fields on both sides of it are placed by [P] or [R].
// Retail = On Tour - 0xC (mAttrText) / - 0x18 (the rest): On Tour aligns tARGB to 16 bytes.
//
// mAttrText is EA's tAttrText (On Tour, LSB first): mFont:2 mShadow:1 mUnicode:1 mStaticColour:1 mDisabledColour:1
// mEllipses:1. EA's type is 1 byte (the constructor uses lbu/sb, cUIText::getFont lbu), but the accessors and most
// methods read and write the aligned word (lw/sw 0x74), so it is an int here and covers the 3 padding bytes.

#include "layout.h"
#include "vtable.h"
#include "ui/uithing.h" // t3Vector, tARGB and the cUIThing members' pointee types

// EA's tAttrText, the type of cUIText::mAttrText (as tAttrThing is cUIThing::mAttr's). [O] On Tour struct tAttrText
// (1 byte, unsigned char bit-fields, LSB first); [P] the preview's inline accessors setFontIndex (bits 0-1), hasShadow
// (2), isUnicode (3), getUseStaticColour (4); [U] retail reads and writes the word (lw/sw 0x74; the views
// sUIThing03F0 mode : 2, cUITextScroll's sibling tAttrTextScroll is a word too), so the bit-fields are unsigned int
// here.
struct tAttrText {
    unsigned int mFont : 2;          // bits 0-1 [O]; [P] setFontIndex; [U] cUIText::getFont, cUIText::setUIData
    unsigned int mShadow : 1;        // bit 2 [O]; [P] hasShadow; [R] the ctor sets it
    unsigned int mUnicode : 1;       // bit 3 [O]; [P] isUnicode; [U] cUIText::getAsciiString / getUnicodeString
    unsigned int mStaticColour : 1;  // bit 4 [O]; [P] getUseStaticColour
    unsigned int mDisabledColour : 1; // bit 5 [O]; [U] get/setUseDisabledColour (On Tour's order)
    unsigned int mEllipses : 1;      // bit 6 [O]; [U] isEllipses / setEllipses (On Tour's order)

    // The bodies of cUIText's inline bit accessors ([O] cUIText hasShadow .. isEllipses, bool const). They are placed
    // on the bit struct because cUIText's own accessors are the out-of-line copies retail keeps (cUIText::hasShadow ..
    // cUIText::isEllipses); callers use these, which inline.
    bool hasShadow() const { return mShadow; }
    bool isUnicode() const { return mUnicode; }
    bool getUseStaticColour() const { return mStaticColour; }
    bool getUseDisabledColour() const { return mDisabledColour; }
    bool isEllipses() const { return mEllipses; }
};

CHECK_SIZE(tAttrText, 0x4);

struct tARGB;
struct cFont;

struct cUIText : public cUIThing {
    // cUIThing (ui/uithing.h, 0x74): the vptr at 0x008:
    //   [R] _vt$7cUIText (cUIText_vtbl), stored by cUIText::cUIText/cUIText::cUIText1
    // cUIText's uses of cUIThing's fields:
    //   mAttr: [U] cUIText::render2D tests mCached/mEnabled/mStatic, reads mLayer
    //   mColour: [U] cUIText::render2D's default text colour
    //   mPosition: [U] cUIText::render2D draws at mPosition + (x, y)
    //   mScale: [U] font scale in cUIText::render2D, cUIText::getTextExtent
    //   mpScreen: [U] cUIText::getFont: mpScreen->mpState->mpEngine's fonts
    //   mSize: [U] cUIText::setUnicodeStringWrap wraps at mSize.x
    // --- cUIText ---
    // cUIText's own slots ([R] cUIText_vtbl; types [O] On Tour's class cUIText):
    virtual char getType();               // 22
    virtual void setShadow(bool a);                                        // 23 cUIText::setShadow
    virtual void setUnicode(bool a);                                       // 24 cUIText::setUnicode
    virtual void setUseStaticColour(int a);                               // 25 cUIText::setUseStaticColour
    virtual void setUseDisabledColour(bool a);                             // 26 cUIText::setUseDisabledColour
    virtual void setEllipses(bool a);                                      // 27 cUIText::setEllipses
    tAttrText mAttrText;             // 0x074 [O]; [P] setFontIndex (bits 0-1), hasShadow (2), isUnicode (3),
                                     //       getUseStaticColour (4)
                                     //       (preview lw 0x6C; retail cUIText::setFontIndex..cUIText::setEllipses, which in On Tour's order also have
                                     //       get/setUseDisabledColour (5) and isEllipses/setEllipses (6)); [R] ctor sets bit 2, clears 3-6;
                                     //       [U] font index in cUIText::getFont, bit 3 in cUIText::getAsciiString/getUnicodeString
    tARGB mShadowColour;             // 0x078 [P] setShadowColour (preview 0x70; retail cUIText::setShadowColour); [U] cUIText::setUIData
                                     //       sets it from the record when the shadow bit is on; cUIText::render2D uses it for the shadow
    tARGB mStaticColour;             // 0x088 [P] setStaticColour (preview 0x80; retail cUIText::setStaticColour); [R] = gStaticColour;
                                     //       [U] cUIText::render2D: the colour when the thing is static and bit 4 is
                                     //       set
    tARGB mDisabledColour;           // 0x098 [O]; [R] = gStaticColour; [U] cUIText::render2D: the colour when the thing is not enabled
                                     //       and bit 5 is set
    int mNumLines;                   // 0x0A8 [O]; [R] = 0; [U] line count from cUIText::getNumTextLines (cUIText::setUnicodeStringPrivate);
                                     //       cUIText::render2D loops over it; cUIText::getNumLinesOfString returns it
    unsigned short** mpLineOffset;   // 0x0AC [O]; [R] = 0; [U] line start pointers (cUIText::setUnicodeStringPrivate), freed by cUIText::deleteText
    int mStringID;                   // 0x0B0 [O]; [R] = 0; [U] cUIText::setUnicodeStringByID stores the id, cUIText::updateLocale looks it
                                     //       up, setAsciiString/setUnicodeString clear it; getStringID (On Tour order) = retail cUIText::getStringID
    unsigned short* mpString;        // 0x0B4 [O]; [R] = 0; [U] the UCS-2 copy (cUIText::setUnicodeStringPrivate), returned by
                                     //       cUIText::getAsciiString/getUnicodeString, freed by cUIText::deleteText
    unsigned short mStringSize;      // 0x0B8 [O]; [R] = 0; [U] = length + 1 (cUIText::setUnicodeStringPrivate)
    unsigned short mLineSize;        // 0x0BA [O]; [R] = 0; [U] = mNumLines when there are 2+ lines (cUIText::setUnicodeStringPrivate)

    void getTextExtent(t3Vector* out);
    virtual ~cUIText();   // g++'s own symbol _$_7cUIText (the retail label renamed)
    void render2D(float x, float y);
    void deleteText();
    const char* getAsciiString() const;                     // [O]
    const unsigned short* getUnicodeString() const;     // [O]
    void setAsciiString(const char* str);
    void setAsciiStringPrivate(const char* str);
    void setUnicodeStringWrap(const unsigned short* str);
    void setUnicodeString(const unsigned short* str);
    void setUnicodeStringPrivate(const unsigned short* str);
    void setUnicodeStringByID(unsigned int id);
    int getNumLinesOfString();
    cFont* getFont();   // [O]
    cUIText(cUIScreen* pScreen, cUIThing* pParent);
    void* cUIText1();
#if !RETAIL_VTABLES
    // Host build: the screen-less constructor; retail has only its out-of-line copy cUIText::cUIText1.
    cUIText();
#endif
    void setFontIndex(unsigned char fontIndex);
    bool hasShadow() const;
    bool isUnicode() const;
    bool getUseStaticColour() const;
    bool getUseDisabledColour() const;
    bool isEllipses() const;
    void setShadowColour(tARGB* in);
    void setStaticColour(tARGB* in);
    int getStringID() const;
    virtual void updateLocale();
    char getNumTextLines();
    virtual void setUIData(tUIBaseObject* pObj);
};

CHECK_OFFSET(cUIText, mAttrText, 0x074);
CHECK_OFFSET(cUIText, mShadowColour, 0x078);
CHECK_OFFSET(cUIText, mStaticColour, 0x088);
CHECK_OFFSET(cUIText, mDisabledColour, 0x098);
CHECK_OFFSET(cUIText, mNumLines, 0x0A8);
CHECK_OFFSET(cUIText, mpLineOffset, 0x0AC);
CHECK_OFFSET(cUIText, mStringID, 0x0B0);
CHECK_OFFSET(cUIText, mpString, 0x0B4);
CHECK_OFFSET(cUIText, mStringSize, 0x0B8);
CHECK_OFFSET(cUIText, mLineSize, 0x0BA);
CHECK_SIZE(cUIText, 0xBC);
RETAIL_VTABLE_ALIAS("_vt$7cUIText", "cUIText_vtbl")

extern unsigned short gUSTRBackSlash;
extern void* cUIText_vtbl[];

extern "C" unsigned char* tAttrText_tAttrText(unsigned char* attr);

#endif /* UI_UITEXT_H */
