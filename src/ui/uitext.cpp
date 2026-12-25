#include "common.h"
#include "bx/math3d.h"
#include "ui/uistate.h"
#include "vtable.h"
#include "ui/uidata.h"
#include "ui/uiscreen.h"
#include "ui/uitext.h"
#include "ui/uithing.h"
#include "ui/uiengine.h"
#include "ui/uifontinterface.h"
#include "util/locale.h"
#include "render/2drender.h"
#include "fe/ovstatehud.h"
#include "render/font.h"
#include "ui/uiinput.h"
#include "ui/uivector.h"
#include "render/ps2graphicsman.h"
#include "ui/uiscrollbar.h"
#include "bx/mathconst.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "util/bxps2memcard.h"

//100%
INCLUDE_ASM("ui/uitext", __7cUITextP9cUIScreenP8cUIThing);
#ifdef SKIP_ASM

struct cUIText_cUIText_sQuad {
    int a, b, c, d;
};
extern cUIText_cUIText_sQuad gStaticColour;


/**
 * Constructs a cUIText in place.
 *
 * Runs the cUIThing constructor (cUIThing_cUIThing) with the screen and parent, stores cUIText_vtbl, sets tAttrText's
 * shadow bit (bit 2) and clears bits 3-6 (unicode, static colour, disabled colour, ellipses), zeroes mNumLines,
 * mpLineOffset, mStringID, mpString, mStringSize and mLineSize, and copies the default colour gStaticColour into
 * mStaticColour and mDisabledColour. cUIScreen::createObjectByStruct calls it on a 0xBC-byte "UIText" allocation;
 * cUIText::cUIText1 is the default constructor.
 *
 * @param pScreen  the screen that owns the widget (On Tour pScreen)
 * @param pParent  the parent widget, or 0 (On Tour pParent)
 */
cUIText::cUIText(cUIScreen* pScreen, cUIThing* pParent) : cUIThing(pScreen, pParent)
{
    (*(unsigned char*)&mAttrText) = ((*(unsigned char*)&mAttrText) | 4) & 0x87;
    mNumLines = 0;
    mpLineOffset = 0;
    mStringID = 0;
    mpString = 0;
    mStringSize = 0;
    mLineSize = 0;
    (*(cUIText_cUIText_sQuad*)&mStaticColour) = gStaticColour;
    (*(cUIText_cUIText_sQuad*)&mDisabledColour) = gStaticColour;
}
#endif

//100%
INCLUDE_ASM("ui/uitext", setUIData__7cUITextP13tUIBaseObject);
#ifdef SKIP_ASM
struct cUIText;

// tARGB with EA's 4-float constructor (ours has none).
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b)
    {
        A = a;
        R = r;
        G = g;
        B = b;
    }
};

/**
 * Sets a text widget up from its screen-data record: font, visibility, localized string and, when enabled,
 * colour.
 *
 * @param pObj  the widget's record (On Tour tUIBaseObject* pUIBase)
 */
void cUIText::setUIData(tUIBaseObject* pObj)
{
    tUIText* data = (tUIText*)pObj;
    cUIThing::setUIData(pObj);
    mAttrText.mFont = data->mFontID & 3;
    setShadow(data->mBools1 & 1);
    setUnicodeStringByID((data->mStringID));
    bool shadow = mAttrText.mShadow;
    if (shadow) {
        mShadowColour = tARGBInit(data->mSColour.a * (1.0f / 255.0f),
                                        data->mSColour.r * (1.0f / 255.0f),
                                        data->mSColour.g * (1.0f / 255.0f),
                                        data->mSColour.b * (1.0f / 255.0f));
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getFont__7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the font of the text widget's font slot from the UI engine's font interface.
 *
 * @return the cFont, or 0 without a font interface
 */
cFont* cUIText::getFont()
{
    cUIEngine* engine = mpScreen->mpState->mpEngine;
    if (engine != 0) {
        // the font index is tAttrText::mFont, read as the low byte of mAttrText (EA's tAttrText is one byte);
        // indexing from &mFontEntry[0] keeps retail's index-first address add
        return (&engine->mpFontInterface->mFontEntry[0])[*(unsigned char*)&mAttrText & 3].mpFont;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uitext", updateLocale__7cUIText);
#ifdef SKIP_ASM

/**
 * Reloads a text widget's localized string for the current language, wrapping it when the widget wraps.
 */
void cUIText::updateLocale()
{
    int id = mStringID;
    if (id != 0) {
        cUIScreen* screen = mpScreen;
        cUIState* state = screen->mpState;
        cUIEngine* engine = state->mpEngine;
        cUILocaleInterface* loc = engine->mpLocaleInterface;
        if (loc != 0) {
            unsigned short* str = loc->getStringByHash(id);
            if (str != 0) {
                if (mAttr.isWrap() || mAttrText.isEllipses()) {
                    setUnicodeStringWrap(str);
                } else {
                    setUnicodeStringPrivate(str);
                }
            }
            setCached(true);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", render2D__7cUITextff);
#ifdef SKIP_ASM
// The unit declares these with the string as int; bind pointer-typed views.
extern "C" void usprintf(unsigned short* dst, unsigned short* fmt, unsigned short* str);
void cMemMan_free(void*);
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label
void* operator_new_tag(unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");
extern unsigned short str_pct_s_d[];
extern unsigned short cUIText_render2D_widthTestText[];

struct sV3_05E8 {
    float x, y, z;
    sV3_05E8() {}
    sV3_05E8(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};

// Default drop-shadow offset ($gp-relative, 8 bytes).


struct sLayerBits_05E8 {
    unsigned char lo;
    unsigned char layer : 5;
};



/**
 * The locale interface's mTextNumChar flag (tAttrLocale, its byte at 0x3). The PS2 reads it as bit 27 of the word at
 * 0x0, as g++ 2.95 widens the bit-field; the host has the vptr there and reads the member.
 *
 * @param loc  the locale interface
 * @return 1 when the flag is set, else 0
 */
static inline int localeTextNumChar(cUILocaleInterface* loc)
{
#if RETAIL_VTABLES
    return (*(int*)loc >> 27) & 1;
#else
    return loc->mAttrLocale.mTextNumChar;
#endif /* RETAIL_VTABLES */
}

/**
 * Draws a text object's lines at its position plus an offset.
 *
 * Refreshes the string through updateLocale (slot 16) when there is none or the cached bit is clear. Picks
 * the static colour (static thing with use-static-colour set), the disabled colour (disabled thing with
 * use-disabled-colour set) or the normal colour, and adds a drop shadow when the shadow bit is set. Each line
 * is measured, placed by cUIThing::applyPivot and drawn 3 pixels below the last; with ellipses on and several lines,
 * only the first line is drawn, followed by "...". When the engine's locale interface has mTextNumChar set (the
 * kDisplayNumChar display mode), every line is replaced by a row of 'W's as wide as the object.
 *
 * @param x  horizontal offset added to the object's position
 * @param y  vertical offset added to the object's position
 */
void cUIText::render2D(float x, float y)
{
    if (mpString == 0 || !mAttr.isCached()) {
        updateLocale();
    }
    cUILocaleInterface* ov = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (ov != 0 && localeTextNumChar(ov)) {
        cFont* font = (cFont*)getFont();
        if (font == 0) {
            return;
        }
        int n = (int)(mSize.x / (font->charAdvance('W') * mScale.x));
        int i = 0;
        if (n < 0x400) {
            for (i = 0; i < n; i++) {
                cUIText_render2D_widthTestText[i] = 'W';
            }
        }
        cUIText_render2D_widthTestText[i] = 0;
    }
    if (mpString == 0) {
        return;
    }
    cFont* font = (cFont*)getFont();
    if (font == 0) {
        return;
    }
    t2Vector textScale(mScale.x, mScale.y);
    font->Scale.x = font->BaseScale.x * textScale.x;
    font->Scale.y = font->BaseScale.y * textScale.y;
    if (mAttr.isStatic() && mAttrText.getUseStaticColour()) {
        font->Color = *(&mStaticColour);
    } else if (!mAttr.isEnabled() && mAttrText.getUseDisabledColour()) {
        font->Color = *(&mDisabledColour);
    } else {
        font->Color = *(&mColour);
    }
    if (mAttrText.hasShadow()) {
        tARGB shadowCol = *(&mShadowColour);
        shadowCol.A = (*(&mColour)).A;
        font->ShadowColor = shadowCol;
        font->ShadowOffset = kDefaultShadowOffset;
    } else {
        font->ShadowOffset = t2Vector(0.0f, 0.0f);
    }
    int* drawFlags = (int*)(&GrMan->m_pCurrentDrawState->m_bitGroups[2]);
    *drawFlags = (*drawFlags & ~0x3E0) | (((((sLayerBits_05E8*)&mAttr)->layer + 9) << 5) & 0x3E0);
    sV3_05E8 pos(mPosition.x + x, mPosition.y + y, 0.0f);
    int i = 0;
    if (mNumLines > 0) do {
        unsigned short* str;
        if (i != 0) {
            str = mpLineOffset[i];
        } else {
            str = mpString;
        }
        if (ov != 0 && localeTextNumChar(ov)) {
            str = cUIText_render2D_widthTestText;
        }
        if (mAttrText.isEllipses() && mNumLines >= 2) {
            unsigned short* buf = (unsigned short*)operator_new_tag((USTR_length(str) + 5) * 2, "UITEXTTEMP", 0x100, 0);
            usprintf(buf, str_pct_s_d, str);
            tRect textBounds;
            font->textExtent1(buf, &textBounds, 0, textScale.x, textScale.y);
            sV3_05E8 size(textBounds.W, mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y),
                    0.0f);
            sV3_05E8 drawPos = pos;
            applyPivot((t3Vector*)&drawPos, *(const t3Vector*)&size);
            pos.y += (float)font->MaxCharHeight * font->BaseScale.y * textScale.y + 3.0f;
            font->text1(drawPos.x, drawPos.y, buf);
            if (buf != 0) {
                cMemMan_free(buf);
            }
            return;
        }
        tRect textBounds;
        font->textExtent1(str, &textBounds, 0, textScale.x, textScale.y);
        i++;
        sV3_05E8 size(textBounds.W, mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y),
                0.0f);
        sV3_05E8 drawPos = pos;
        applyPivot((t3Vector*)&drawPos, *(const t3Vector*)&size);
        pos.y += (float)font->MaxCharHeight * font->BaseScale.y * textScale.y + 3.0f;
        font->text1(drawPos.x, drawPos.y, str);
    } while (i < mNumLines);
}
#endif

//100%
INCLUDE_ASM("ui/uitext", deleteText__7cUIText);
#ifdef SKIP_ASM
/**
 * Frees the text object's string and line table and resets its line count.
 *
 * Sets mNumLines to 0, then frees mpLineOffset and mpString when they are set and clears both pointers.
 */
void cUIText::deleteText()
{
    mNumLines = 0;
    if ((void*)mpLineOffset != 0) {
        cMemMan_free(mpLineOffset);
        mpLineOffset = (unsigned short**)0;
    }
    if ((void*)mpString != 0) {
        cMemMan_free(mpString);
        mpString = (unsigned short*)0;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getNumTextLines__7cUIText);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
/**
 * Counts the lines of a text object's string.
 *
 * A carriage return (13) or a doubled line-break character (gUSTRBackSlash twice) starts a new line.
 *
 * @return the number of lines, or 0 when there is no string
 */
char cUIText::getNumTextLines()
{
    unsigned short* text = mpString;
    if (text == 0) return 0;
    unsigned short* cursor = text;
    int n = 1;
    while (*cursor != 0) {
        unsigned short curChar = *cursor;
        unsigned short next = cursor[1];
        if (curChar == gUSTRBackSlash && next == curChar) {
            cursor += 2;
            n++;
        } else if (curChar == '\r') {
            cursor++;
            n++;
        } else {
            cursor++;
        }
    }
    return n;
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getAsciiString__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the text's string when the text is not flagged as Unicode.
 *
 * Tests the mUnicode bit (bit 3) of mAttrText.
 *
 * @return mpString when the bit is clear, otherwise 0
 */
const char* cUIText::getAsciiString() const
{
    if (!mAttrText.isUnicode()) {
        return (const char*)mpString;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getUnicodeString__C7cUIText);
#ifdef SKIP_ASM
/**
 * Returns the text's string when the text is flagged as Unicode.
 *
 * Tests the mUnicode bit (bit 3) of mAttrText.
 *
 * @return mpString when the bit is set, otherwise 0
 */
const unsigned short* cUIText::getUnicodeString() const
{
    if (mAttrText.isUnicode()) {
        return mpString;
    }
    return 0;
}
#endif

extern "C" void setAsciiStringPrivate__7cUITextPCc(cUIText* self, const char* str);

//100%
INCLUDE_ASM("ui/uitext", setAsciiString__7cUITextPCc);
#ifdef SKIP_ASM
/**
 * Replaces the text with an ASCII string, detaching it from any localised string ID.
 *
 * Clears mStringID, then calls cUIText::setAsciiStringPrivate(), which converts @p str to UCS-2 and stores it
 * (strings of 511 or more characters are ignored).
 *
 * @param str  NUL-terminated ASCII text
 */
void cUIText::setAsciiString(const char* str)
{
    mStringID = 0;
    setAsciiStringPrivate(str);
}
#endif

//100%
INCLUDE_ASM("ui/uitext", setAsciiStringPrivate__7cUITextPCc);
#ifdef SKIP_ASM
extern "C" void setUnicodeStringPrivate__7cUITextPCUs(cUIText* self, const unsigned short* str);

/**
 * Sets a text object's string from an ASCII string.
 *
 * Marks the text cached (setCached(1), slot 5) and not Unicode (setUnicode(0), slot 24), then converts the
 * string to UCS-2 and stores it with cUIText::setUnicodeStringPrivate(). A string of 0x200 characters or more
 * is ignored.
 *
 * @param str  the ASCII string
 */
void cUIText::setAsciiStringPrivate(const char* str)
{
    unsigned short buf[0x200];
    setCached(true);
    setUnicode(false);
    if ((int)strlen(str) + 1 < 0x200) {
        UIAsciiToUnicode(buf, str);
        setUnicodeStringPrivate(buf);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", setUnicodeStringWrap__7cUITextPCUs);
#ifdef SKIP_ASM
extern "C" void USTR_copy(unsigned short* dst, const unsigned short* src);
// PORT: operator_new really takes (size, tag, flags, d); bound by asm label

/**
 * Sets a text object's string, word-wrapped to the object's width.
 *
 * Copies the string, then walks it adding up character widths (scaled by mScale.x); when a line gets wider
 * than mSize.x, the last space is replaced by a carriage return. Doubled line-break markers reset the line
 * width. The result goes to cUIText::setUnicodeStringPrivate(). Nothing happens when the text has no font.
 *
 * @param str  the UCS-2 string
 */
void cUIText::setUnicodeStringWrap(const unsigned short* str)
{
    setCached(true);
    cFont* font = getFont();
    if (font == 0) {
        return;
    }
    int last = -1;
    float w = 0.0f;
    int len = USTR_length(str);
    unsigned short* buf = (unsigned short*)operator_new_tag((len + 1) * 2, "UITEXTTEMP", 0x100, 0);
    int i = 0;
    USTR_copy(buf, str);
    while (i < len) {
        if (buf[i] == gUSTRBackSlash && buf[i + 1] == buf[i]) {
            last = -1;
            w = 0.0f;
            i += 2;
        } else {
            w += font->charAdvance1(buf[i]) * mScale.x;
            if (buf[i] == ' ') {
                last = i;
            }
            if (w > mSize.x && last >= 0) {
                buf[last] = 13;
                i = last;
                w = 0.0f;
                last = -1;
            }
            i++;
        }
    }
    setUnicodeStringPrivate(buf);
    if (buf) {
        cMemMan_free(buf);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", setUnicodeString__7cUITextPCUs);
#ifdef SKIP_ASM
/**
 * Replaces the text with a UCS-2 string, detaching it from any localised string ID.
 *
 * Clears mStringID, then calls cUIText::setUnicodeStringPrivate() to copy @p str and split it into lines.
 *
 * @param str  NUL-terminated UCS-2 text
 */
void cUIText::setUnicodeString(const unsigned short* str)
{
    mStringID = 0;
    setUnicodeStringPrivate(str);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uitext", setUnicodeStringPrivate__7cUITextPCUs);
#ifdef SKIP_ASM
/**
 * Stores a copy of a UCS-2 string in a text object and splits it into lines.
 *
 * Marks the text cached and Unicode (slots 5 and 24), deletes the old text, copies the string (ignored if
 * longer than 800 characters) and counts its lines. With two or more lines it builds the line-start table,
 * cutting the copy at each carriage return and doubled line-break marker.
 *
 * @param str    the string to store
 */
void cUIText::setUnicodeStringPrivate(const unsigned short* str)
{
    setCached(true);
    setUnicode(true);
    deleteText();
    int len = USTR_length((unsigned short*)str);
    if (len < 801) {
        mStringSize = len + 1;
        mpString = (unsigned short*)operator_new_tag((len + 1) * 2, "UITextUStr", 0x100, 0);
        USTR_copy(mpString, (unsigned short*)str);
        int n = getNumTextLines();
        mNumLines = n;
        if (n >= 2) {
            unsigned short** lines = (unsigned short**)operator_new_tag(n * 4, "UITextLine", 0x100, 0);
            unsigned short* text = mpString;
            mpLineOffset = lines;
            mLineSize = mNumLines;
            lines[0] = text;
            int k = 1;
            unsigned short* cursor = text;
            while (*cursor != 0) {
                unsigned short curChar = *cursor;
                unsigned short next = cursor[1];
                if (curChar == gUSTRBackSlash && next == curChar) {
                    *cursor = 0;
                    cursor += 2;
                    lines[k++] = cursor;
                } else if (curChar == '\r') {
                    *cursor = 0;
                    cursor++;
                    lines[k++] = cursor;
                } else {
                    cursor++;
                }
            }
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", setUnicodeStringByID__7cUITextUi);
#ifdef SKIP_ASM
/**
 * Makes a text widget show a localised string, given the string's id.
 *
 * Stores @p id in mStringID and calls setCached(0) (vtable slot 5) so the text is no longer treated as cached.
 *
 * @param id  string id (hash of the text's key)
 */
void cUIText::setUnicodeStringByID(unsigned int id)
{
    mStringID = id;
    setCached(false);  // virtual cUIThing::setCached(false)
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getTextExtent__7cUITextP8t3Vector);
#ifdef SKIP_ASM
/**
 * Returns the size of a UI text's string at its font and scale.
 *
 * Refreshes the text first (virtual slot 16) when it has no string (+0xB4) or bit 2 of +0x14 is clear; then measures
 * the string with cFont::textExtent1 using cUIText::getFont and mScale and returns the measured tRect's W and H as x
 * and y. Without a string or font it returns t3vect_Zero. cFEStateUberTrick::updateTrickMenu uses it to size
 * the trick menu.
 *
 * @param out  receives the size (x, y)
 */
void cUIText::getTextExtent(t3Vector* out)
{
    if (mpString == 0 || !mAttr.isCached()) {
        updateLocale();
    }
    cFont* font = getFont();
    unsigned short* str = mpString;
    if (str != 0 && font != 0) {
        tRect textRect;
        font->textExtent1(str, &textRect, 0, mScale.x, mScale.y);
        out->x = textRect.W;
        out->y = textRect.H;
    } else {
        *out = t3vect_Zero;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uitext", getNumLinesOfString__7cUIText);
#ifdef SKIP_ASM
/**
 * Returns a UI text's line count (+0xA8), refreshing the text first (virtual slot 16) when needed.
 *
 * The refresh condition is the one cUIText::getTextExtent uses. Nothing in the retail code references it.
 *
 * @return the number of lines
 */
int cUIText::getNumLinesOfString()
{
    if (mpString == 0 || !mAttr.isCached()) {
        updateLocale();
    }
    return mNumLines;
}
#endif
