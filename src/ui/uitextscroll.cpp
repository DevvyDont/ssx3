#include "common.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "fe/ovstatehud.h"
#include "ui/uiengine.h"
#include "util/locale.h"
#include "ui/uifontinterface.h"
#include "ui/uiscreen.h"
#include "ui/uidata.h"
#include "render/font.h"
#include "ui/uiinput.h"
#include "ui/uitextscroll.h"
#include "ui/uithing.h"
#include "ui/uivector.h"
#include "render/ps2graphicsman.h"
#include "vtable.h"
#include "ui/uitext.h"
#include "ui/uiscrollbar.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "util/bxps2memcard.h"

#ifdef SKIP_ASM
void cMemMan_free(void*);
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern "C" void USTR_copy(unsigned short* dst, const unsigned short* src);
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", cUITextScroll_cUITextScroll);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self, int a1, int a2);
extern "C" void* cList_cList(void* self);
extern "C" void setInputMap__13cUITextScrollc(cUITextScroll* self, char a1);

/**
 * Constructs an empty text scroll.
 *
 * Runs the cUIThing constructor (cUIThing_cUIThing) with the screen and parent, stores cUITextScroll_vtbl, clears mMode,
 * mShadow, mUnicode and mStaticColour, constructs mList and clears mpScrollBar, mpLineOffset, mStringID,
 * mSelectedIndex, mLinesOffset, mLineSize and mPixelOffset; then cUITextScroll::setInputMap(self, 0).
 *
 * @param pState  the screen (On Tour cUIScreen* pState)
 * @param pParent  the parent object (On Tour cUIThing* pParent)
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" void* cUITextScroll_cUITextScroll(cUITextScroll* self, int pState, int pParent)
{
    cUIThing_cUIThing(self, pState, pParent);
    VPTR_OF(cListNode, self) = cUITextScroll_vtbl;
    *(unsigned char*)&self->mAttrTextScroll &= 0xC6;
    cList_cList(&self->mList);
    self->mpScrollBar = 0;
    self->mpLineOffset = 0;
    self->mStringID = (unsigned int)0;
    self->mSelectedIndex = 0;
    self->mLinesOffset = 0;
    self->mLineSize = 0;
    self->mPixelOffset = 0.0f;
    self->setInputMap(0);
    return ((void*)self);
}
#else
/**
 * Constructs an empty text scroll: chat-window mode, shadow, unicode and static colour clear (the font is kept), an
 * empty line list, no scroll bar, line offsets or string, the first line selected, and the default input map.
 *
 * @param pState  the screen (On Tour cUIScreen* pState)
 * @param pParent  the parent widget (On Tour cUIThing* pParent)
 */
cUITextScroll::cUITextScroll(cUIScreen* pState, cUIThing* pParent) : cUIThing(pState, pParent)
{
    mAttrTextScroll.mMode = 0;
    mAttrTextScroll.mShadow = 0;
    mAttrTextScroll.mUnicode = 0;
    mAttrTextScroll.mStaticColour = 0;
    mpScrollBar = 0;
    mpLineOffset = 0;
    mStringID = 0;
    mSelectedIndex = 0;
    mLinesOffset = 0;
    mLineSize = 0;
    mPixelOffset = 0.0f;
    setInputMap(0);
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", setUIData__13cUITextScrollP13tUIBaseObject);
#ifdef SKIP_ASM
// PORT: called with only self here (the unit declares two arguments).
extern "C" void addUnicodeStringByID__13cUITextScrollUi(cUITextScroll* self, int id);

// A tARGB with EA's constructors (ours has none): mShadowColour is a tARGB ([O]).
struct tARGBInit : tARGB {
    tARGBInit() {}
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

/**
 * Sets a text scroll up from its screen record.
 *
 * Runs cUIThing's setUIData, takes mFont from the record's +0x20 byte, calls slot 23 (cUITextScroll::setShadow) with bit 0 of
 * its +0x21 byte, and loads the record's text id (+0x24) when nonzero (clear, cUITextScroll::clearBuffer; add, cUITextScroll::addUnicodeStringByID).
 * When mShadow is then set, takes mShadowColour from its RGBA bytes (+0x28, scaled by 1/255).
 *
 * @param pObj  the screen record (On Tour tUIBaseObject* pUIBase)
 */
void cUITextScroll::setUIData(tUIBaseObject* pObj)
{
    tUITextScroll* data = (tUITextScroll*)pObj;
    cUIThing::setUIData(pObj);
    mAttrTextScroll.mFont = data->mFontID & 3;
    setShadow(data->mTextFlags & 1);
    if (((int)data->mStringID) != 0) {
        clearBuffer();
        addUnicodeStringByID((data->mStringID));
    }
    if (mAttrTextScroll.hasShadow()) {
        mShadowColour = tARGBInit(data->mSColour.a * (1.0f / 255.0f),
                                        data->mSColour.r * (1.0f / 255.0f),
                                        data->mSColour.g * (1.0f / 255.0f),
                                        data->mSColour.b * (1.0f / 255.0f));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", getFont__13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Returns the text box's font: the mpFont of entry mFont (bits 1-2 of mAttrTextScroll) in the UI engine's font table
 * (mpFontInterface->mFontEntry), the engine being mpScreen->mpState->mpEngine.
 *
 * @return the cFont, or 0 without an engine
 */
cFont* cUITextScroll::getFont()
{
    cUIEngine* engine = mpScreen->mpState->mpEngine;
    if (((void*)engine) != 0) {
        return (&engine->mpFontInterface->mFontEntry[0])[mAttrTextScroll.mFont].mpFont;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", setInputMap__13cUITextScrollc);
#ifdef SKIP_ASM
/**
 * Fills mInputMap with input ids 0, 1, 2, 3 when @p value is 0, else 4, 5, 6, 7.
 *
 * @param value  which input set to use
 */
void cUITextScroll::setInputMap(char value)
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
INCLUDE_ASM("ui/uitextscroll", updateLocale__13cUITextScroll);
#ifdef SKIP_ASM
extern "C" void setUnicodeStringWrap__13cUITextScrollPCUs(cUITextScroll* self, void* a1);

/**
 * Reloads the text scroll's string (mStringID) in the engine's current language and sets it cached (slot 5).
 *
 * Does nothing without a string id or a locale; the text is replaced (cUITextScroll::setUnicodeStringWrap) only when the locale has it.
 */
void cUITextScroll::updateLocale()
{
    int id = (int)mStringID;
    if (id != 0) {
        cUILocaleInterface* strings = mpScreen->mpState->mpEngine->mpLocaleInterface;
        if (strings != 0) {
            unsigned short* wideStr = strings->getStringByHash(id);
            if (wideStr != 0) {
                setUnicodeStringWrap(wideStr);
            }
            ((cUIThing*)(this))->setCached(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", onInput__13cUITextScrollPC8cUIInput);
#ifdef SKIP_ASM
/**
 * Scrolls the text, or moves the selection in a selectable list (mMode), on the keys in mInputMap.
 *
 * Rows that fit = mSize.y / (line height + 3). Selection mode: up / down (mInputMap[0] / [1], getState) move
 * mSelectedIndex within the lines and return true; with neither key, mLinesOffset is moved to keep the selection in
 * view (false is returned). Plain mode: up / down move mLinesOffset within 0 .. lines - rows and return true. Nothing
 * happens without a font.
 *
 * @param input  the input (On Tour const cUIInput* pInput)
 * @return true when a key was used, else false (On Tour returns bool)
 */
bool cUITextScroll::onInput(const cUIInput* input)
{
    cFont* font = this->getFont();
    if (font == 0) {
        return false;
    }
    signed char rows = (int)(mSize.y / (mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y) + 3.0f));
    if (mAttrTextScroll.mMode) {
        if (input->getState(mInputMap[0])) {
            if (mSelectedIndex != 0) {
                mSelectedIndex--;
            }
            return true;
        }
        if (input->getState(mInputMap[1])) {
            if (mSelectedIndex < mLineSize - 1) {
                mSelectedIndex++;
            }
            return true;
        }
        short rowOffset = mSelectedIndex - mLinesOffset;
        if (rowOffset < 0) {
            mLinesOffset = mSelectedIndex;
        } else if (rowOffset >= rows) {
            mLinesOffset = mSelectedIndex - rows + 1;
        }
    } else {
        if (input->getState(mInputMap[0])) {
            if (mLinesOffset != 0) {
                mLinesOffset--;
            }
            return true;
        }
        if (!input->getState(mInputMap[1])) {
            return false;
        }
        if (mLinesOffset < mLineSize - rows) {
            mLinesOffset++;
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", render2D__13cUITextScrollff);
#ifdef SKIP_ASM
extern "C" float textExtent1__5cFontPCUsPviff(void* font, int str, void* out, int flags, float sx, float sy);
extern "C" void text1__5cFontffPCUs(void* font, float x, float y, int str);

struct sV3_1588 {
    float x, y, z;
    sV3_1588() {}
    sV3_1588(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};


struct sLayerBits_1588 {
    unsigned char lo;
    unsigned char layer : 5;
};


/**
 * Draws the visible lines of the text scroll from mLinesOffset, then updates its scroll bar.
 *
 * Calls slot 16 (cUITextScroll::updateLocale) first unless mCached is set; needs a font. Uses mScale, mShadow (mShadowColour with
 * its first component from mColour, at (2, 2)) and draw layer mLayer + 9. Each line that fits in mSize.y is drawn at
 * the position plus (@p x, @p y), mPixelOffset lower, in mColour (mSelectedColour for the selected line in mMode);
 * then mpScrollBar gets the offset, the rows and the line count (cUIScrollBar::setValues).
 *
 * @param x  the parent's x offset
 * @param y  the parent's y offset
 */
void cUITextScroll::render2D(float x, float y)
{
    if (!mAttr.isCached()) {
        updateLocale();
    }
    cFont* font = this->getFont();
    if (font == 0) {
        return;
    }
    t2Vector textScale(mScale.x, mScale.y);
    font->Scale.x = font->BaseScale.x * textScale.x;
    font->Scale.y = font->BaseScale.y * textScale.y;
    if (mAttrTextScroll.hasShadow()) {
        tARGB shadowCol = mShadowColour;
        shadowCol.A = mColour.A;
        font->ShadowColor = shadowCol;
        font->ShadowOffset = t2Vector(2.0f, 2.0f);
    } else {
        font->ShadowOffset = t2Vector(0.0f, 0.0f);
    }
    int* drawFlags = (int*)(&GrMan->m_pCurrentDrawState->m_bitGroups[2]);
    *drawFlags = (*drawFlags & ~0x3E0) | (((((sLayerBits_1588*)&mAttr)->layer + 9) << 5) & 0x3E0);
    sV3_1588 pos(mPosition.x + x, mPosition.y + y, 0.0f);
    float lineH = mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y) + 3.0f;
    signed char rows = (int)(mSize.y / lineH);
    int i = 0;
    if (rows > 0) do {
        unsigned short idx = mLinesOffset + i;
        if (idx >= mLineSize) {
            break;
        }
        if (mAttrTextScroll.mMode && idx == mSelectedIndex) {
            font->Color = mSelectedColour;
        } else {
            font->Color = mColour;
        }
        int str = ((int*)mpLineOffset)[i + mLinesOffset];
        i++;
        tRect textBounds;
        textExtent1__5cFontPCUsPviff(font, str, &textBounds, 0, mScale.x, mScale.y);
        sV3_1588 size(textBounds.W, mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y),
                0.0f);
        sV3_1588 drawPos = pos;
        applyPivot((t3Vector*)&drawPos, *(const t3Vector*)&size);
        pos.y += lineH;
        text1__5cFontffPCUs(font, drawPos.x, drawPos.y + mPixelOffset, str);
    } while (i < rows);
    if (((void*)mpScrollBar) != 0) {
        ((cUIScrollBar*)mpScrollBar)->setValues(mLinesOffset, rows, mLineSize);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", clearBuffer__13cUITextScroll);
#ifdef SKIP_ASM
/**
 * Frees every text line (mpLineOffset[0 .. mLineSize - 1]) and the line array, then zeroes mpLineOffset, mLinesOffset
 * and mLineSize.
 */
void cUITextScroll::clearBuffer()
{
    if (mpLineOffset != 0) {
        unsigned short i;
        for (i = 0; i < mLineSize; i++) {
            if (mpLineOffset[i] != 0) {
                cMemMan_free(mpLineOffset[i]);
            }
        }
        if (mpLineOffset != 0) {
            cMemMan_free(mpLineOffset);
        }
        mpLineOffset = 0;
    }
    mLinesOffset = 0;
    mLineSize = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", allocLine__13cUITextScroll);
#ifdef SKIP_ASM
extern "C" void* func_0041605C(void* dst, const void* src, int n);
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Adds one slot to a scrolling text's line table and returns its index.
 *
 * Grows the line pointer array (+0xBC) by one entry, copies the old pointers and frees the old array. The new
 * slot is cleared only when an old array existed.
 *
 * @return index of the new line slot (the old line count)
 */
int cUITextScroll::allocLine()
{
    unsigned short old = mLineSize;
    mLineSize = old + 1;
    void** arr = (void**)operator_new_tag(mLineSize * 4, "UITEXTSCBUF", 0x100, 0);
    if ((void**)mpLineOffset != 0) {
        func_0041605C(arr, (void**)mpLineOffset, old * 4);
        void** prev = (void**)mpLineOffset;
        arr[old] = 0;
        if (prev != 0) {
            cMemMan_free(prev);
        }
    }
    mpLineOffset = (unsigned short**)arr;
    return old;
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", addAsciiString__13cUITextScrollPc);
#ifdef SKIP_ASM
extern "C" void addUnicodeString__13cUITextScrollPCUs(cUITextScroll* self, unsigned short* str);

/**
 * Appends ASCII text, word-wrapped to the box width (On Tour addAsciiString).
 *
 * Calls virtual slot 5 (cUIThing::setCached) with 1 and needs a font. Widens the text into a temporary UTF-16 buffer
 * (tag str_UITEXTTEMP_b "UITEXTTEMP") and adds lines with addUnicodeString: a doubled backslash or a carriage return ends a
 * line; otherwise character advances (cFont::charAdvance times mScale.x) add up and the line breaks at the last space
 * once the width passes mSize.x. Without a space it breaks before the overflowing character and the character before
 * it is overwritten with the terminator, so that character is lost.
 *
 * @param str  the ASCII text (On Tour pString)
 */
void cUITextScroll::addAsciiString(char* str)
{
    setCached(true);
    cFont* font = this->getFont();
    if (font == 0) {
        return;
    }
    int last = -1;
    int len = strlen(str);
    int i = 0;
    unsigned short* buf = (unsigned short*)operator_new_tag((len + 1) * 2, "UITEXTTEMP", 0x100, 0);
    float w = 0.0f;
    int start = 0;
    strcpy3(buf, str);
    while (i < len) {
        if (buf[i] == '\\' && buf[i + 1] == buf[i]) {
            buf[i] = 0;
            i += 2;
            addUnicodeString(&buf[start]);
            last = -1;
            w = 0.0f;
            start = i;
        } else if (buf[i] == '\r') {
            buf[i] = 0;
            i += 1;
            addUnicodeString(&buf[start]);
            last = -1;
            w = 0.0f;
            start = i;
        } else {
            w += font->charAdvance1(buf[i]) * mScale.x;
            if (buf[i] == ' ') {
                last = i;
            }
            if (w > mSize.x) {
                if (last < 0) {
                    last = i - 1;
                }
                if (last > 0) {
                    buf[last] = 0;
                    i = last;
                    w = 0.0f;
                    addUnicodeString(&buf[start]);
                    last = -1;
                    start = i + 1;
                }
            }
            i++;
        }
    }
    if (start != i) {
        addUnicodeString(&buf[start]);
    }
    if (buf) {
        cMemMan_free(buf);
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uitextscroll", addUnicodeString__13cUITextScrollPCUs);
#ifdef SKIP_ASM
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Appends a copy of a UCS-2 string to a scrolling text as a new line.
 *
 * @param str  the string to add
 */
void cUITextScroll::addUnicodeString(const unsigned short* str)
{
    int idx = allocLine();
    unsigned short* copy = (unsigned short*)operator_new_tag((USTR_length(str) + 1) * 2, "UITXTSCRSTR", 0x100, 0);
    USTR_copy(copy, str);
    mpLineOffset[idx] = copy;
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", setAsciiString__13cUITextScrollPc);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.


/**
 * Replaces the text with ASCII text: clears the lines (cUITextScroll_clearBuffer_1), clears mStringID, calls virtual
 * slot 5 (cUIThing::setCached) with 1 and slot 24 (cUITextScroll::setUnicode) with 0, then addAsciiString.
 *
 * @param str  the ASCII text (On Tour pAscii)
 */
void cUITextScroll::setAsciiString(char* str)
{
    clearBuffer();
    mStringID = (unsigned int)0;
    setCached(true);
    setUnicode(false);
    addAsciiString(str);
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", setUnicodeStringWrap__13cUITextScrollPCUs);
#ifdef SKIP_ASM
extern "C" void addUnicodeStringWrap__13cUITextScrollPCUs(cUITextScroll*, void*);

/**
 * Replaces the text with word-wrapped UTF-16 text: clearBuffer, then addUnicodeStringWrap. mStringID is left as it
 * was.
 *
 * @param pString  the UTF-16 text
 */
void cUITextScroll::setUnicodeStringWrap(const unsigned short* pString)
{
    clearBuffer();
    addUnicodeStringWrap(pString);
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", addUnicodeStringWrap__13cUITextScrollPCUs);
#ifdef SKIP_ASM
/**
 * Appends UTF-16 text, word-wrapped to the box width (On Tour addUnicodeStringWrap).
 *
 * Same as addAsciiString on a heap copy of the text (tag str_UITEXTTEMP_b "UITEXTTEMP"), except that only a doubled
 * backslash forces a line break (a carriage return does not), and with the same lost character on a forced break
 * without a space.
 *
 * @param vstr  the UTF-16 text (On Tour pString)
 */
void cUITextScroll::addUnicodeStringWrap(const unsigned short* vstr)
{
    unsigned short* str = (unsigned short*)vstr;
    setCached(true);
    cFont* font = this->getFont();
    if (font == 0) {
        return;
    }
    int last = -1;
    int len = USTR_length(str);
    int i = 0;
    unsigned short* buf = (unsigned short*)operator_new_tag((len + 1) * 2, "UITEXTTEMP", 0x100, 0);
    float w = 0.0f;
    int start = 0;
    USTR_copy(buf, str);
    while (i < len) {
        if (buf[i] == '\\' && buf[i + 1] == buf[i]) {
            buf[i] = 0;
            i += 2;
            addUnicodeString(&buf[start]);
            last = -1;
            w = 0.0f;
            start = i;
        } else {
            w += font->charAdvance1(buf[i]) * mScale.x;
            if (buf[i] == ' ') {
                last = i;
            }
            if (w > mSize.x) {
                if (last < 0) {
                    last = i - 1;
                }
                if (last > 0) {
                    buf[last] = 0;
                    i = last;
                    w = 0.0f;
                    addUnicodeString(&buf[start]);
                    last = -1;
                    start = i + 1;
                }
            }
            i++;
        }
    }
    if (start != i) {
        addUnicodeString(&buf[start]);
    }
    if (buf) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", addUnicodeStringByID__13cUITextScrollUi);
#ifdef SKIP_ASM
/**
 * Appends the localised string @p id: stores mStringID, looks the string up through the UI engine's string table
 * (engine + 0x10, its virtual slot 4), adds it with addUnicodeStringWrap when found and calls virtual slot 5
 * (cUIThing::setCached) with 1. Does nothing without a string table.
 *
 * @param id  the string's hash id (On Tour hashname)
 */
void cUITextScroll::addUnicodeStringByID(unsigned int id)
{
    mStringID = id;
    cUILocaleInterface* localeInterface = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (localeInterface != 0) {
        unsigned short* unicodeString = localeInterface->getStringByHash(id);
        if (unicodeString != 0) {
            addUnicodeStringWrap(unicodeString);
        }
        ((cUIThing*)(this))->setCached(true);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", deleteLineByIndex__13cUITextScrolli);
#ifdef SKIP_ASM
/**
 * Removes line @p idx: allocates a line array one shorter (tag str_UITEXTSCBUF "UITEXTSCBUF"), copies the lines before and
 * after it, frees the old array and decrements mLineSize.
 *
 * The removed line's own string is not freed, and a negative @p idx is not rejected.
 *
 * @param idx  the line index (On Tour index)
 */
void cUITextScroll::deleteLineByIndex(int idx)
{
    if ((void**)mpLineOffset != 0) {
        unsigned short n = mLineSize;
        if (idx < n) {
            void** arr = (void**)operator_new_tag((n - 1) * 4, "UITEXTSCBUF", 0x100, 0);
            if (idx > 0) {
                func_0041605C(arr, (void**)mpLineOffset, idx * 4);
            }
            if (idx < mLineSize - 1) {
                // PORT: pointer held in int (only spelling found that gives idx-first addu)
                func_0041605C((void*)(idx * 4 + (int)arr), (void*)(idx * 4 + (int)mpLineOffset + 4),
                        (mLineSize - idx - 1) * 4);
            }
            if ((void**)mpLineOffset != 0) {
                cMemMan_free((void**)mpLineOffset);
            }
            mpLineOffset = (unsigned short**)arr;
            (mLineSize)--;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitextscroll", getStringByIndex__13cUITextScrolli);
#ifdef SKIP_ASM
/**
 * Returns entry @p i of a text scroller's line table (+0xBC), or 0 when there is no table or @p i is out of range.
 *
 * The count is the unsigned short at +0xC8. cFEStateCredits::onRender2D uses it.
 *
 * @param i  the line index
 * @return the line, or 0
 */
int cUITextScroll::getStringByIndex(int i)
{
    int* arr = (int*)mpLineOffset;
    if (arr != 0 && i >= 0 && i < mLineSize) {
        return arr[i];
    }
    return 0;
}
#endif
