#include "vtable.h"
#include "common.h"
#include "render/font.h"
#include "render/2drender.h"
#include "ui/uidata.h"
#include "bx/math3d.h"
#include "fe/ovstatehud.h"
#include "ui/uiscreen.h"
#include "ui/uiinput.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uithing.h"
#include "ui/uilistbox.h"
#include "ui/uiicon.h"
#include "render/ps2graphicsman.h"
#include "util/locale.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "ealib/ustr.h"
#include "fe/festaterewards.h"
#include "libc.h"
#include "main/all_in_one_main.h"
#include "render/graphicsman.h"
#include "ui/uimenu.h"

#ifdef SKIP_ASM
struct cListNode;
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_cUIListBox);
#ifdef SKIP_ASM
extern "C" void* cUIThing_cUIThing(void* self);




/**
 * Constructs an empty list box.
 *
 * Runs the cUIThing constructor (cUIThing_cUIThing; the screen and parent, On Tour pState / pParent, are not declared
 * here and stay in $a1/$a2), stores cUIListBox_vtbl, sets mShadow and clears mUnicode and mCallback, clears the 32
 * entries (and memsets them), mNumEntries and mCurrentEntry, and sets mStaticColour from gStaticColour.
 *
 * @return @p self
 */
#if RETAIL_VTABLES
extern "C" cUIListBox* cUIListBox_cUIListBox(cUIListBox* self)
{
    cUIThing_cUIThing((self));
    VPTR_OF(cListNode, self) = cUIListBox_vtbl;
    *(unsigned char*)&self->mAttrListBox = (*(unsigned char*)&self->mAttrListBox | 4) & 0xC4;
    tListBoxEntry* listBoxEntry = ((&self->mpEntries[0]));
    for (int i = 31; i != -1; i--, listBoxEntry++) {
        listBoxEntry->mStringID = 0;
        listBoxEntry->mpString = 0;
        listBoxEntry->mpAsciiString = 0;
        listBoxEntry->mpData = 0;
        listBoxEntry->mUnicodeBufferSize = 0;
    }
    self->mNumEntries = 0;
    self->mCurrentEntry = 0;
    memset(((&self->mpEntries[0])), 0, 640);
    (*(&self->mStaticColour)) = gStaticColour;
    return (self);
}
#else
/**
 * Constructs an empty list box: font 0 with a shadow, no unicode, callback or static colour; the 32 entries cleared
 * (tListBoxEntry's constructor, then the whole array zeroed); no entries and the first one current; the static
 * colour gStaticColour.
 *
 * @param pState  the screen (On Tour cUIScreen* pState)
 * @param pParent  the parent widget (On Tour cUIThing* pParent)
 */
cUIListBox::cUIListBox(cUIScreen* pState, cUIThing* pParent) : cUIThing(pState, pParent)
{
    mAttrListBox.mFont = 0;
    mAttrListBox.mShadow = 1;
    mAttrListBox.mUnicode = 0;
    mAttrListBox.mCallback = 0;
    mAttrListBox.mStaticColour = 0;
    mNumEntries = 0;
    mCurrentEntry = 0;
    memset(mpEntries, 0, sizeof(mpEntries));
    mStaticColour = gStaticColour;
}
#endif /* RETAIL_VTABLES */
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setUIData);
#ifdef SKIP_ASM
// A tARGB built from its four components (A, R, G, B).
struct tARGBInit : tARGB {
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};

/**
 * Sets a list box up from its screen record.
 *
 * Runs cUIThing's setUIData, takes the font (mFont) from the record's mFontID, calls slot 23 (cUIListBox_setShadow)
 * with bit 0 of its mFlags and, when mShadow is then set, takes mShadowColour from its mSColour bytes (scaled by
 * 1/255). Always sets mWrap (bit 7 of mAttr).
 *
 * @param pObj  the screen record (On Tour tUIBaseObject* pUIBase)
 */
void cUIListBox::setUIData(tUIBaseObject* pObj)
{
    tUIListBox* data = (tUIListBox*)pObj;
    cUIThing::setUIData(pObj);
    mAttrListBox.mFont = data->mFontID & 3;
    // slot 23 (cUIListBox_setShadow) by hand: cUIListBox declares no virtual for it
    setShadow(data->mFlags & 1);
    // hasShadow, read as cUIListBox_hasShadow does: mShadow from the attribute word
    if (mAttrListBox.hasShadow()) {
        mShadowColour = tARGBInit(data->mSColour.a * (1.0f / 255.0f),
                                        data->mSColour.r * (1.0f / 255.0f),
                                        data->mSColour.g * (1.0f / 255.0f),
                                        data->mSColour.b * (1.0f / 255.0f));
    }
    mAttr.mWrap = true;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_getFont);
#ifdef SKIP_ASM
struct cUIListBox_getFont_sEntry {
    int a;
    int b;
    int c;
};

/**
 * Returns the list box's font: entry mFont + 1 of the UI engine's font table (engine + 8, 12-byte entries), found
 * through getEngine (cUIThing_getEngine).
 *
 * @return the cFont (as an int), or 0 without an engine
 */
int cUIListBox::getFont()
{
    cUIEngine* engine = (cUIEngine*)getEngine();
    if (((void*)engine) != 0) {
        cUIListBox_getFont_sEntry* fonts = (cUIListBox_getFont_sEntry*)engine->mpFontInterface;
        return fonts[(*(unsigned char*)&mAttrListBox & 3) + 1].a;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_onInput);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Moves the list box's current entry on left / right (or down / up when vertical) and reports it to the state.
 *
 * Does nothing without entries. Left (horizontal) or down (vertical, mOrientation set) selects the previous entry,
 * right or up the next, wrapping when mWrap is set; a change is reported to the screen's state as widget event 9
 * (onWidgetEvent). The state's onWidgetListBox then gets the direction (0 / 3 back, 1 / 2 forward): result bit 0x100
 * plays keyframer event 8 or 9, bit 1 gives 1 and bit 0x10 the widget's mSound[0]. Previous (back) reports event 6
 * and direction 4 (keyframer event 3; bit 1 gives mSound[1]). The result is played through the engine's sound
 * interface (mpSound's playSound; gUISoundNull when none).
 *
 * @param in  the input (On Tour const cUIInput* pInput)
 * @return true when the input was used, else false (On Tour returns bool)
 */
bool cUIListBox::onInput(const cUIInput* in)
{
    if (mNumEntries == 0)
        return false;
    int result = 0;
    cUISoundInterface* listener = &gUISoundNull;
    cUIEngine* owner = (cUIEngine*)((char*)getEngine());
    if (owner->mpSound != 0) {
        listener = owner->mpSound;
    }
    int moveResult;
    if ((in->isLeft() && mAttr.isHorizontal())
        || (in->isDown() && mAttr.isVertical())) {
        int cur = mCurrentEntry;
        if (cur != 0) {
            mCurrentEntry = cur - 1;
            mpScreen->mpState->onWidgetEvent(this, cUIState::kONCHANGE);
        } else {
            if (mAttr.isWrap()) {
                mCurrentEntry = mNumEntries - 1;
                mpScreen->mpState->onWidgetEvent(this, cUIState::kONCHANGE);
            }
        }
        if (mAttr.isHorizontal())
            moveResult = mpScreen->mpState->onWidgetListBox(this, 0);
        else
            moveResult = mpScreen->mpState->onWidgetListBox(this, 3);
        if (moveResult & 0x100) {
            unsigned short ev = getKeyframerEvent(8);
            if (ev != cUIScreen::kNoFrame && mpScreen != 0) {
                mpScreen->playFrame(ev, 1);
            }
        }
        if (moveResult & 1) {
            result = 1;
        } else if (moveResult & 0x10) {
            result = getSound(0);
        }
        if (listener != 0) {
            listener->playSound(result);
        }
        return true;
    } else if ((in->isRight() && mAttr.isHorizontal())
               || (in->isUp() && mAttr.isVertical())) {
        int next = mCurrentEntry + 1;
        if (next < mNumEntries) {
            mCurrentEntry = next;
            mpScreen->mpState->onWidgetEvent(this, cUIState::kONCHANGE);
        } else {
            if (mAttr.isWrap()) {
                mCurrentEntry = 0;
                mpScreen->mpState->onWidgetEvent(this, cUIState::kONCHANGE);
            }
        }
        if (mAttr.isHorizontal())
            moveResult = mpScreen->mpState->onWidgetListBox(this, 1);
        else
            moveResult = mpScreen->mpState->onWidgetListBox(this, 2);
        if (moveResult & 0x100) {
            unsigned short ev = getKeyframerEvent(9);
            if (ev != cUIScreen::kNoFrame && mpScreen != 0) {
                mpScreen->playFrame(ev, 1);
            }
        }
        if (moveResult & 1) {
            result = 1;
        } else if (moveResult & 0x10) {
            result = getSound(0);
        }
        if (listener != 0) {
            listener->playSound(result);
        }
        return true;
    } else if (in->isPrevious()) {
        mpScreen->mpState->onWidgetEvent(this, cUIState::kONPREV);
        moveResult = mpScreen->mpState->onWidgetListBox(this, 4);
        if (moveResult & 0x100) {
            unsigned short ev = getKeyframerEvent(3);
            if (ev != cUIScreen::kNoFrame) {
                mpScreen->playFrame(ev, 1);
            }
        }
        if (moveResult & 1) {
            result = getSound(1);
        } else if (moveResult & 0x10) {
            result = getSound(0);
        }
        if (listener != 0) {
            listener->playSound(result);
        }
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setUnicodePrivate);
#ifdef SKIP_ASM
extern "C" void USTR_copy(unsigned short* dst, const unsigned short* src);

struct cUIListBox_setUnicodePrivate_sEntry {
    unsigned short* str;
    int pad[4];
};

/**
 * Replaces the Unicode text of entry @p idx with a heap copy of @p str (tag str_UILISTBOXSTR "UILISTBOXSTR"), freeing the
 * old copy.
 *
 * Does nothing unless the UI engine (mpScreen->mpState->mpEngine) has its string table at +0x10.
 *
 * @param idx  the entry index (On Tour Index); not range-checked
 * @param str  the UTF-16 text (On Tour pUnicode)
 */
void cUIListBox::setUnicodePrivate(unsigned char idx, const unsigned short* str)
{
    cUIScreen* screen = mpScreen;
    cUIState* state = screen->mpState;
    cUIEngine* engine = state->mpEngine;
    if (engine->mpLocaleInterface != 0) {
        cUIListBox_setUnicodePrivate_sEntry* tbl = (cUIListBox_setUnicodePrivate_sEntry*)(&mpEntries[0].mpString);
        cUIListBox_setUnicodePrivate_sEntry* entry = &tbl[idx];
        if (entry->str) {
            cMemMan_free(entry->str);
        }
        unsigned short* tempString = (unsigned short*)operator_new((USTR_length(str) + 1) * 2, "UILISTBOXSTR",
                                                                       0x100, 0);
        USTR_copy(tempString, str);
        entry->str = tempString;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ui/uilistbox", cUIListBox_updateLocale);
#ifdef SKIP_ASM
/**
 * The locale interface's mTextBox flag (tAttrLocale, its byte at 0x3). The PS2 reads it as bit 26 of the word at
 * 0x0, as g++ 2.95 widens the bit-field; the host has the vptr there and reads the member.
 *
 * @param loc  the locale interface
 * @return 1 when the flag is set, else 0
 */
static inline int localeTextBox(cUILocaleInterface* loc)
{
#if RETAIL_VTABLES
    return (*(int*)loc >> 26) & 1;
#else
    return loc->mAttrLocale.mTextBox;
#endif /* RETAIL_VTABLES */
}

/**
 * Re-reads every entry's localised text after a language change.
 *
 * For each entry with a string id (mStringID), looks the text up in the engine's locale (getStringByHash, slot 4) and
 * stores it (cUIListBox_setUnicodePrivate); then sets the box cached (slot 5, setCached(1)). Does nothing without a
 * locale.
 */
void cUIListBox::updateLocale()
{
    cUIScreen* screen = mpScreen;
    cUIState* state = screen->mpState;
    cUIEngine* engine = state->mpEngine;
    cUILocaleInterface* loc = engine->mpLocaleInterface;
    if (loc != 0) {
        for (unsigned char i = 0; i < mNumEntries; i++) {
            int id = mpEntries[i].mStringID;
            if (id != 0) {
                unsigned short* unicodeStr = loc->getStringByHash(id);
                if (unicodeStr != 0) {
                    setUnicodePrivate(i, unicodeStr);
                }
            }
        }
        setCached(true);
    }
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_render2D);
#ifdef SKIP_ASM
extern "C" float cFont_textExtent1(void* font, int str, void* out, int flags, float sx, float sy);
extern "C" void cFont_text1(void* font, float x, float y, int str);

struct sV3_9F00 {
    float x, y, z;
    sV3_9F00() {}
    sV3_9F00(float ax, float ay, float az) : x(ax), y(ay), z(az) {}
};
struct sV4_9F00 {
    float x, y, z, w;
    sV4_9F00() {}
    sV4_9F00(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));


struct sLayerBits_9F00 {
    unsigned char lo;
    unsigned char layer : 5;
};

struct sStrEntry_9F00 {
    int str;
    int pad[4];
};


static inline void setLayer_9F00(cUIListBox* self)
{
    int* d = (int*)&GrMan->m_pCurrentDrawState->m_bitGroups[2];
    *d = (*d & ~0x3E0) | (((((sLayerBits_9F00*)&self->mAttr)->layer + 9) << 5) & 0x3E0);
}

/**
 * Draws the list box's current entry (entry 0 when mCallback is set) at its position plus (@p x, @p y).
 *
 * Returns when the box has no font or no entries. Uses the font at mScale, mStaticColour when both mStatic and
 * mUseStaticColour are set (else mColour) and, with mShadow, mShadowColour (its first component from mColour.A) at
 * offset (2, 2). When the locale's mTextBox flag is set (a debug outline), also draws mSize as a red outline, or as a
 * translucent red box when the text is wider than mSize.x.
 *
 * @param x  the parent's x offset
 * @param y  the parent's y offset
 */
void cUIListBox::render2D(float x, float y)
{
    cFont* font = (cFont*)getFont();
    if (font == 0 || mNumEntries == 0) {
        return;
    }
    t2Vector listScale(mScale.x, mScale.y);
    font->Scale.x = font->BaseScale.x * listScale.x;
    font->Scale.y = font->BaseScale.y * listScale.y;
    if (mAttr.isStatic() && mAttrListBox.getUseStaticColour()) {
        font->Color = (*(&mStaticColour));
    } else {
        font->Color = (*(&mColour));
    }
    if (mAttrListBox.hasShadow()) {
        tARGB shadow = (*(&mShadowColour));
        shadow.A = mColour.A;
        font->ShadowColor = shadow;
        font->ShadowOffset = t2Vector(2.0f, 2.0f);
    } else {
        font->ShadowOffset = t2Vector(0.0f, 0.0f);
    }
    int str;
    if (mAttrListBox.mCallback) {
        str = ((sStrEntry_9F00*)&mpEntries[0].mpString)[0].str;
    } else {
        str = ((sStrEntry_9F00*)&mpEntries[0].mpString)[mCurrentEntry].str;
    }
    setLayer_9F00((this));
    int over = 0;
    float* box = &mSize.x;
    {
        tRect textRect;
        cFont_textExtent1(font, str, &textRect, 0, listScale.x, listScale.y);
        if (mSize.x < textRect.W) {
            over = 1;
        }
        sV3_9F00 size(textRect.W, mScale.y * ((float)font->MaxCharHeight * font->BaseScale.y), 0.0f);
        sV3_9F00 position(mPosition.x + x, mPosition.y + y, 0.0f);
        applyPivot((t3Vector*)&position, *(const t3Vector*)&size);
        cFont_text1(font, position.x, position.y, str);
    }
    cUILocaleInterface* loc = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (loc == 0) {
        return;
    }
    if (localeTextBox(loc)) {
        sV3_9F00 position = *(sV3_9F00*)&mPosition;
        position.x += x;
        position.y += y;
        applyPivot((t3Vector*)&position, *(const t3Vector*)box);
        setLayer_9F00((this));
        tBxVertex verts[5];
        unsigned int i;
        if (!over) {
            for (i = 0; i < 5; i++) {
                verts[i].one = 1.0f;
                verts[i].u = 0.0f;
                verts[i].v = 0.0f;
                verts[i].a = 0xFF;
                verts[i].r = 0xFF;
                verts[i].g = 0;
                verts[i].b = 0;
                t4Vector vertexPos;
                vertexPos.x = position.x;
                vertexPos.y = position.y;
                vertexPos.z = position.z;
                vertexPos.w = 1.0f;
                verts[i].p = vertexPos;
            }
            verts[1].p.x += mSize.x;
            verts[2].p.x += mSize.x;
            verts[2].p.y += mSize.y;
            verts[3].p.y += mSize.y;
            GrMan->RenderLineStrip(5, verts, 0);
        } else {
            GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = sTextureState::kNoTexture;
            for (i = 0; i < 4; i++) {
                verts[i].one = 1.0f;
                verts[i].u = 0.0f;
                verts[i].v = 0.0f;
                verts[i].a = 0x40;
                verts[i].r = 0x80;
                verts[i].g = 0;
                verts[i].b = 0;
                t4Vector vertexPos;
                vertexPos.x = position.x;
                vertexPos.y = position.y;
                vertexPos.z = position.z;
                vertexPos.w = 1.0f;
                verts[i].p = vertexPos;
            }
            verts[1].p.x += mSize.x;
            verts[2].p.y += mSize.y;
            verts[3].p.x += mSize.x;
            verts[3].p.y += mSize.y;
            GrMan->RenderTriStrip(4, verts, 0);
        }
    }
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_addEntryByAsciiString);
#ifdef SKIP_ASM
/**
 * Appends a list-box entry showing an ASCII string, converted to a new Unicode copy ("UILBAscii").
 *
 * The list box has room for 32 entries and nothing checks the count.
 *
 * @param text  the entry's text (On Tour pAscii); the pointer is kept too
 * @param data  caller data stored with the entry (On Tour void* pData)
 * @return the new entry's index
 */
unsigned char cUIListBox::addEntryByAsciiString(const char* text, int data)
{
    unsigned short* wide = (unsigned short*)operator_new(((int)strlen(text) + 1) * 2, "UILBAscii", 0x100, 0);
    UIAsciiToUnicode(wide, text);
    mpEntries[mNumEntries].mpAsciiString = text;
    mpEntries[mNumEntries].mpString = wide;
    *(int*)&mpEntries[mNumEntries].mpData = data;
    return (mNumEntries)++;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_addEntryByUnicodeString);
#ifdef SKIP_ASM
extern "C" void USTR_copy(unsigned short* dst, const unsigned short* src);

/**
 * Appends an entry with a heap copy of @p str (tag str_UILISTBOXSTR "UILISTBOXSTR") as its text, no ASCII text and @p data
 * as its data.
 *
 * There is no check against the 32-entry array; mStringID of the new entry is left as it was.
 *
 * @param str  the UTF-16 text (On Tour pUnicode)
 * @param data  the entry's user data (On Tour pData)
 * @return the new entry's index
 */
unsigned char cUIListBox::addEntryByUnicodeString(unsigned short* str, int data)
{
    unsigned short* tempString = (unsigned short*)operator_new((USTR_length(str) + 1) * 2, "UILISTBOXSTR", 0x100,
                                                                   0);
    USTR_copy(tempString, str);
    mpEntries[mNumEntries].mpAsciiString = 0;
    mpEntries[mNumEntries].mpString = tempString;
    *(int*)&mpEntries[mNumEntries].mpData = data;
    return (mNumEntries)++;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_addEntryByStringID);
#ifdef SKIP_ASM
/**
 * Appends a list-box entry showing a localized string, copied from the UI string table ("UILBStrID").
 *
 * When the string table or the string is missing the entry is left unset but the count still grows.
 *
 * @param id  the string's ID
 * @param data  caller data stored with the entry (On Tour void* pData)
 * @return the new entry's index
 */
unsigned char cUIListBox::addEntryByStringID(unsigned int id, void* data)
{
    cUILocaleInterface* loc = mpScreen->mpState->mpEngine->mpLocaleInterface;
    if (loc != 0) {
        unsigned short* str = loc->getStringByHash(id);
        if (str != 0) {
            unsigned short* wide = (unsigned short*)operator_new((USTR_length(str) + 1) * 2, "UILBStrID", 0x100, 0);
            USTR_copy(wide, str);
            mpEntries[mNumEntries].mpAsciiString = 0;
            mpEntries[mNumEntries].mpString = wide;
            mpEntries[mNumEntries].mpData = data;
            mpEntries[mNumEntries].mStringID = id;
        }
    }
    return (mNumEntries)++;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_deleteAllEntries);
#ifdef SKIP_ASM
/**
 * Deletes all entries of a list box: frees their strings and sets the entry count and current index to 0.
 *
 * With mAttrListBox.mCallback (bit 0x10) set, one shared buffer (the first entry's mpString) is freed; otherwise each
 * of the mNumEntries entries frees its mpString. Then mCurrentEntry and mNumEntries are cleared. The options,
 * rule-select and network screens call it before refilling a list.
 */
void cUIListBox::deleteAllEntries()
{
    if (mAttrListBox.mCallback) {
        if (mpEntries[0].mpString != 0) {
            cMemMan_free((void*)mpEntries[0].mpString);
        }
    } else {
        for (int i = 0; i < mNumEntries; i++) {
            tListBoxEntry* entry = &mpEntries[i];
            if (entry->mpString != 0) {
                cMemMan_free((void*)entry->mpString);
            }
        }
    }
    mCurrentEntry = 0;
    mNumEntries = 0;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_getCurrentAsciiText);
#ifdef SKIP_ASM
/**
 * Returns the ASCII text of the current entry (mpAsciiString), or 0 when mCurrentEntry is out of range.
 *
 * @return the text pointer (as an int)
 */
int cUIListBox::getCurrentAsciiText()
{
    if (mCurrentEntry < mNumEntries) {
        return (int)mpEntries[mCurrentEntry].mpAsciiString;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_getCurrentEntryData);
#ifdef SKIP_ASM
/**
 * Returns the user data of the current entry (mpData), or 0 when mCurrentEntry is out of range.
 *
 * @return the data (as an int)
 */
int cUIListBox::getCurrentEntryData() const
{
    if (mCurrentEntry < mNumEntries) {
        return (int)mpEntries[mCurrentEntry].mpData;
    }
    return 0;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_getEntryByData);
#ifdef SKIP_ASM
/**
 * Finds the first entry whose user data equals @p key and stores its index in @p out.
 *
 * @param key  the data to look for (On Tour pData)
 * @param out  receives the entry index (On Tour pIndex)
 * @return true when found, false otherwise
 */
bool cUIListBox::getEntryByData(int key, unsigned char* out)
{
    int i;
    for (i = 0; i < mNumEntries; i++) {
        if ((int)mpEntries[i].mpData == key) {
            *out = i;
            return true;
        }
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setCurrentEntryByIndex);
#ifdef SKIP_ASM
/**
 * Makes entry @p Index current; the index is truncated to a byte and ignored when not below mNumEntries.
 *
 * @param Index  the entry index
 */
void cUIListBox::setCurrentEntryByIndex(int Index)
{
    unsigned char entryIndex = (unsigned char)Index;
    if (entryIndex < mNumEntries) {
        mCurrentEntry = entryIndex;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setEntryDataByIndex);
#ifdef SKIP_ASM
/**
 * Sets the user data of entry @p Index; the index is truncated to a byte and ignored when not below mNumEntries.
 *
 * @param Index  the entry index
 * @param value  the new user data (On Tour pData)
 */
void cUIListBox::setEntryDataByIndex(int Index, int value)
{
    unsigned char entryIndex = (unsigned char)Index;
    if (entryIndex < mNumEntries) {
        *(int*)&mpEntries[entryIndex].mpData = value;
    }
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setEntryByAsciiString);
#ifdef SKIP_ASM
/**
 * Sets a list box entry's text from an ASCII string, plus its data word.
 *
 * The text is converted to 16-bit characters in the entry's buffer. An existing buffer is reused unless the new
 * length is below the entry's recorded size, in which case it is freed and a new "UIListBoxEntry" buffer of the
 * new length is allocated; the size is not updated. The ASCII pointer is kept too.
 *
 * @param idx   the entry index
 * @param text  the ASCII text
 * @param data  the data pointer stored with the entry (mpData)
 */
void cUIListBox::setEntryByAsciiString(unsigned char idx, const char* text, void* data)
{
    int len = (int)strlen(text) + 1;
    unsigned short* wide = (unsigned short*)mpEntries[idx].mpString;
    if (wide != 0) {
        if (len < mpEntries[idx].mUnicodeBufferSize) {
            cMemMan_free(wide);
            wide = 0;
        }
    }
    if (wide == 0) {
        wide = (unsigned short*)operator_new(len * 2, "UIListBoxEntry", 0x100, 0);
    }
    UIAsciiToUnicode(wide, text);
    mpEntries[idx].mpString = wide;
    mpEntries[idx].mpAsciiString = text;
    mpEntries[idx].mpData = data;
}
#endif

//100%
INCLUDE_ASM("ui/uilistbox", cUIListBox_setCallbackListBox);
#ifdef SKIP_ASM
/**
 * Turns the list box into a callback list of @p count entries: mNumEntries = count, mCurrentEntry 0, sets mCallback
 * (bit 4 of mAttrListBox) and notifies the owning state (mpScreen->mpState) through its virtual slot 19 with (this,
 * 9).
 *
 * @param count  the number of entries (On Tour NumEntries)
 */
void cUIListBox::setCallbackListBox(int count)
{
    mNumEntries = count;
    mCurrentEntry = 0;
    mAttrListBox.mCallback = true;
    cUIState* obj = mpScreen->mpState;
    obj->onWidgetEvent((cUIThing*)this, 9);
}
#endif
