#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "be/beinterface.h"
#include "render/font.h"
#include "render/2drender.h"
#include "bx/math3d.h"
#include "sound/ssxaudio.h"
#include "ui/uiengine.h"
#include "fe/textpictline.h"
#include "fe/ovstatehud.h"
#include "ui/uithing.h"
#include "be/beintnewrace.h"
#include "fe/festatelodge.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "render/graphicsman.h"
#include "util/locale.h"
#include "ui/uifontinterface.h"
#include "be/be.h"
#include "be/beintplayer.h"
#include "fe/fecustom.h"
#include "ui/uiscreen.h"
#include "bx/bxutil.h"
#include "ealib/ustr.h"
#include "libc.h"
#include "sound/audiointerface.h"
#include "util/bxps2memcard.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/ridermetrix.h"
#include "ai/hudfx.h"
#include "be/begamemode.h"
#include "be/beintnetwork.h"
#include "be/beintoption.h"
#include "main/gamemode.h"
#include "main/gameviewman.h"
#include "main/pausestate.h"
#include "pc_hook.h"
#include "scripter/ssxscriptengine.h"
#include "wscript/wscriptman.h"

//100%
INCLUDE_ASM("fe/ovstatehud", onCreateScreen__19cOVStateHiScoreList);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

static inline int HasScores1E8FF0(char* hs)
{
    return *(int*)(hs + 0x18) >= 0 || *(int*)(hs + 0x1C) >= 0;
}

/**
 * Builds the high-score list ("hiscorelist") and shows its help texts for the current event.
 *
 * For cGameMode 0 / 5 it shows "helptext02", otherwise it hides "helptext01"; without a new record for either
 * player (score interface +0x18 / +0x1C both negative) "helptxt01" and "helptxt02" are hidden. Plays UI event
 * 0xE.
 */
// Builds the hi-score list screen and shows/hides its panels for the current game mode.
void cOVStateHiScoreList::onCreateScreen()
{
    cUIEngine* engine = mpEngine;
    cUIScreen* screen = (cUIScreen*)engine->addScreenByHashName(this, GetHashValue32("hiscorelist"), 0);
    mpScreen = screen;
    if (screen != 0) {
        screen->playFrame(0, 0);
    }
    cOVState::onCreateScreen();
    cBE::getBE()->getInterface(0);
    switch (cBENewRaceInterface_newRace.cGameMode) {
    case kGAMEMODE_RACE: case kGAMEMODE_TIMECHALLENGE:
        showObjSafe("helptext02");
        break;
    case kGAMEMODE_SLOPESTYLE: case kGAMEMODE_BIGAIR: case kGAMEMODE_HALFPIPE: case kGAMEMODE_FREERIDE:
    case kGAMEMODE_PNTSCHALLENGE:
    default:
        hideObjSafe("helptext01");
        break;
    }
    char* hs = (char*)cBE::getBE()->getInterface(8);
    if (!HasScores1E8FF0(hs)) {
        hideObjSafe("helptxt01");
        hideObjSafe("helptxt02");
    }
    cAudioInterface::bxAudio()->MenuSound(keMenuSoundType_IGOverlayPopup);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onWidgetEvent__19cOVStateHiScoreListP8cUIThingUi);
#ifdef SKIP_ASM
/**
 * On Cross, pushes the front end's next state for the item with choice 1.
 *
 * Other items push a null state, which cUIStateStack::push() does not check.
 *
 * @param item  the chosen item; ignored when null
 * @param Event  the widget event; only kONNEXT (Cross) acts
 */
void cOVStateHiScoreList::onWidgetEvent(cUIThing* item, unsigned int Event)
{
    if (((void*)item) != 0 && Event == cUIState::kONNEXT) {
        void* nextState = 0;
        if (item->mMiscData == 1) {
            cUICustomInterface* factory = mpEngine->mpCustom;
            nextState = factory->getNextState(this, 1);
        }
        mpEngine->mStateStack.push((cUIState*)nextState);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getColour__C7tHUDDefR5tARGB);
#ifdef SKIP_ASM
/**
 * Copies a HUD element definition's colour into @p clr in alpha, red, green, blue order.
 *
 * The four floats at +0x10..+0x1C (x, y, z, w in this unit's cOVStateHUDElem view; On Tour tHUDDef::a, r, g, b) are
 * copied unchanged. The text renderers (cOVStateHUD1P_renderTime1, cOVStateHUD1P_renderText, cOVStateHUD1P_renderMultiText, ...) use it for an element's
 * default colour.
 *
 * @param clr  receives the colour as four floats (a tARGB: alpha, red, green, blue)
 */
void tHUDDef::getColour(tARGB& clr) const
{
    clr.A = a;
    clr.R = r;
    clr.G = g;
    clr.B = b;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", getColour__C7tHUDDefR8t4Vector);
#ifdef SKIP_ASM
/**
 * Copies a HUD element definition's colour into @p clr as an (r, g, b, a) vector.
 *
 * The alpha at +0x10 goes to the fourth float and red, green, blue (+0x14..+0x1C) to the first three. The blending text
 * renderers cOVStateHUD1P::renderText1 and cOVStateHUD1P::renderText3 use it to interpolate two elements' colours with VU0 vector maths.
 *
 * @param clr  receives the colour as an (r, g, b, a) 4-vector
 */
void tHUDDef::getColour(t4Vector& clr) const
{
    clr.w = a;
    clr.x = r;
    clr.y = g;
    clr.z = b;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", tHUDDef_getPos);
#ifdef SKIP_ASM
/**
 * Writes a HUD element definition's screen position into @p outPos.
 *
 * The position is the two shorts at +0x0 and +0x2 (On Tour tHUDDef::px, py), converted to float.
 *
 * @param outPos  receives (x, y)
 */
void tHUDDef::getPos(void* outPos)
{
    short* in = (short*)this;
    float* out = (float*)outPos;
    out[0] = in[0];
    out[1] = in[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", tHUDDef_getSize);
#ifdef SKIP_ASM
/**
 * Writes a HUD element definition's size into @p outVec, taking unset dimensions from a texture element.
 *
 * Each dimension comes from the shorts at +0x4/+0x6 (On Tour tHUDDef::sx, sy). A negative value means "not set": the
 * dimension becomes 0, or the texture element's width or height (+0x4/+0x8, On Tour cTextureElement::mWidth/mHeight)
 * when @p fallback is given. cOVStateHUD1P_renderMultiText and cOVStateHUD1P_renderMultiText1 pass no texture and use the width as their wrap width.
 *
 * @param outVec  receives (width, height)
 * @param fallback  a texture element whose mWidth/mHeight replace unset dimensions, or 0
 */
void tHUDDef::getSize(void* outVec, void* fallback)
{
    short* in = (short*)this;
    float* out = (float*)outVec;
    float* def = (float*)fallback;
    float x = in[2];
    if (x >= 0.0f) {
        out[0] = x;
    } else {
        out[0] = 0.0f;
        if (def != 0) {
            out[0] = def[1];
        }
    }
    float y = in[3];
    if (y >= 0.0f) {
        out[1] = y;
    } else {
        out[1] = 0.0f;
        if (def != 0) {
            out[1] = def[2];
        }
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", tHUDDef_getScale__FPvT0);
#ifdef SKIP_ASM
/**
 * Writes a HUD element definition's x and y scale into @p outRange.
 *
 * Copies the definition's xx and xy (On Tour tHUDDef::xx, xy). Every renderer multiplies the element's size and font
 * scale by them.
 *
 * @param outRange  receives (scale x, scale y)
 */
void tHUDDef::getScale(void* outRange)
{
    const tHUDDef* def = (const tHUDDef*)this;
    float* out = (float*)outRange;
    float scaleX = def->xx;
    out[0] = scaleX;
    out[1] = def->xy;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", splitTextPictLine);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.

/**
 * Lays out a HUD text line with inline pictures: splits its 16-bit text into text and picture segments and measures
 * them.
 *
 * The line object (filled by makeTextPictLineAscii / makeTextPictLine) holds the total width (+0x0), height (+0x4), font (+0x8),
 * text y offset (+0xC), scale (+0x10, +0x14), segment count (+0x18), six (width, pointer) segments (+0x1C) and the text
 * (+0x4C). First the font's Scale is set to BaseScale times the line scale. Each '@' ends the current text segment (it
 * is overwritten with 0) and starts a picture name that runs to the next space or the end; the name's GetHashValue32 is
 * looked up in the picture table gTextPictDB (0x24-byte records: hash, texture, width +0xC, height +0x10, uvs; On Tour
 * tHUDPictureDB) and the record becomes the next segment, so even segments are text and odd ones pictures. Text
 * segments are measured with cFont::textExtent1, with the end advance before a picture and without it for the last one. It
 * stores the total width, the height max(font MaxCharHeight * BaseScale.y * scale y, tallest picture) and the y offset
 * that centres the text in that height.
 *
 * Likely bugs: a name missing from the table leaves a null record that is read anyway, and nothing limits the segments
 * to the six slots (a third picture writes past them into the text). The picture name is copied from 16-bit characters
 * into an 8-bit buffer, keeping the low byte of each.
 *
 * @param textLine  the text line to lay out
 */
extern "C" void splitTextPictLine(tTextPictLine* textLine)
{
    tTextPictLine* self = textLine;
    unsigned short* cursor;
    int n = 0;
    cFont* font = (self->pFont);
    tTextPictElemSpec* segs = ((&self->elems[0]));
    char buf[16];
    char name[32];
    font->Scale.x = font->BaseScale.x * self->fontScaleBase.x;
    font->Scale.y = font->BaseScale.y * self->fontScaleBase.y;
    ((&self->elems[0]))[0].width = 0;
    float maxh = ((&self->elems[0]))[0].width;
    self->numElems = 0;
    ((&self->elems[0]))[0].pText = ((unsigned short*)&self->text[0]);
    cursor = ((&self->elems[0]))[0].pText;
    float total = maxh;
    while (*cursor != 0) {
        if (*cursor == '@') {
            *cursor = 0;
            cursor++;
            if (*segs[n].pText != 0) {
                float w = font->textExtent1(segs[n].pText, buf, 1, font->Scale.x, font->Scale.y);
                total += w;
                segs[n].width = w;
            }
            n++;
            char* namePos = name;
            do {
                if (*cursor == ' ' || *cursor == 0) break;
                *namePos = *cursor;
                cursor++;
                namePos++;
            } while (1);
            *namePos = 0;
            int hash = GetHashValue32(name);
            tHUDPictureDB* picture = 0;
            for (tHUDPictureDB* candidate = gTextPictDB; ((int)candidate->ident) != 0; candidate++) {
                if (((int)candidate->ident) == hash) { picture = candidate; break; }
            }
            segs[n].pPicture = picture;
            float ew = picture->size[0];
            segs[n].width = ew;
            total += ew;
            n++;
            if (maxh < picture->size[1]) maxh = picture->size[1];
            segs[n].pText = cursor;
            segs[n].width = 0;
            if (*cursor != 0) cursor++;
        } else {
            cursor++;
        }
    }
    if (*segs[n].pText != 0) {
        float w = font->textExtent1(segs[n].pText, buf, 0, font->Scale.x, font->Scale.y);
        total += w;
        segs[n].width = w;
        n++;
    }
    self->numElems = n;
    float textHeight = (float)font->MaxCharHeight * font->BaseScale.y * self->fontScaleBase.y;
    self->width = total;
    float lineHeight = MaxOf(textHeight, maxh);
    self->height = lineHeight;
    self->fontOffsetY = (lineHeight - textHeight) * 0.5f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatehud", makeTextPictLineAscii);
#ifdef SKIP_ASM
struct sVec2f { float x, y; };

/**
 * Sets a HUD text line from an 8-bit string and lays it out.
 *
 * Widens @p str into the line's 16-bit text (+0x4C) with strcpy3, stores @p font (+0x8) and @p scale (+0x10),
 * then runs splitTextPictLine. cOVStateHUD1P::onCreateScreen fills three of its message lines this way with the HUD's
 * mpFEFont font.
 *
 * @param str  the text; "@name" embeds a picture from gTextPictDB
 * @param font  the font (a cFont*) to measure and draw with
 * @param scale  the line's x and y scale
 */
extern "C" void makeTextPictLineAscii(tTextPictLine* self, char* str, cFont* font, const t2Vector& scale)
{
    strcpy3((unsigned short*)(&self->text[0]), str);
    self->pFont = font;
    self->fontScaleBase = scale;
    splitTextPictLine(self);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("fe/ovstatehud", makeTextPictLine);
#ifdef SKIP_ASM
extern "C" unsigned short* strcpy1(unsigned short* dst, unsigned short* src);
/**
 * Sets a HUD text line from a 16-bit string and lays it out.
 *
 * Copies @p str into the line's text (+0x4C) with strcpy1, stores @p font (+0x8) and @p scale (+0x10), then runs
 * splitTextPictLine. cOVStateHUD1P::onCreateScreen uses it for a line built with USTR_sprintf.
 *
 * @param str  the 16-bit text; "@name" embeds a picture from gTextPictDB
 * @param font  the font (a cFont*) to measure and draw with
 * @param scale  the line's x and y scale
 */
extern "C" void makeTextPictLine(tTextPictLine* self, unsigned short* str, cFont* font, const t2Vector& scale)
{
    strcpy1((unsigned short*)(&self->text[0]), str);
    self->pFont = font;
    self->fontScaleBase = scale;
    splitTextPictLine(self);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", drawTextPictLine);
#ifdef SKIP_ASM
static inline int texOf_E95A0(tHUDPictureDB* i) { return i->texID; }

static inline void setScale_E95A0(cFont* f, const t2Vector& s)
{
    f->Scale.x = f->BaseScale.x * s.x;
    f->Scale.y = f->BaseScale.y * s.y;
}

/**
 * Draws a laid-out HUD text line, pictures included, at a screen position.
 *
 * Does nothing for a line without segments. Sets the line font's Scale to BaseScale * line scale * @p scale, its Color
 * to @p color and its ShadowColor to the saved shadow colour with the alpha multiplied by @p color's alpha. @p alignX
 * / @p alignY place the line around @p pos: 0 centres it, a positive value puts its right (bottom) edge there, a
 * negative one its left (top) edge. It then walks the segments left to right, advancing pos[0] (the caller's array is
 * modified): text segments are drawn with cFont::text1 at y plus the line's text offset; picture segments are drawn as
 * a quad (the record's texture id into the current draw state's texture slot, its uvs, its size times @p scale, centred
 * vertically on the line, colour channels times 128) through GrMan's virtual slot 71 (cPS2GraphicsMan::RenderTriStrip).
 * Finally the shadow colour is restored and the font Scale reset to BaseScale.
 *
 * @param pos  screen position (x, y); updated in place, x ends after the last segment
 * @param scale  extra x and y scale
 * @param color  the colour (tARGB: alpha, red, green, blue)
 * @param alignX  horizontal pivot: 0 centre, > 0 right edge at pos, < 0 left edge
 * @param alignY  vertical pivot: 0 centre, > 0 bottom edge at pos, < 0 top edge
 */
extern "C" void drawTextPictLine(tTextPictLine* self, float* pos, float* scale, tARGB* color, int alignX, int alignY)
{
    if (self->numElems == 0) {
        return;
    }
    float alpha = color->A;
    tARGB saved = (self->pFont)->ShadowColor;
    tARGB shadow = saved;
    t2Vector sz;
    float sx0 = scale[0];
    sz.x = self->fontScaleBase.x * sx0;
    sz.y = self->fontScaleBase.y * scale[1];
    shadow.A *= alpha;
    setScale_E95A0((self->pFont), sz);
    (self->pFont)->Color = *color;
    (self->pFont)->ShadowColor = shadow;
    if (alignX == 0) {
        float axisScale = scale[0];
        pos[0] -= self->width * axisScale * 0.5f;
    } else if (alignX > 0) {
        float axisScale = scale[0];
        pos[0] -= self->width * axisScale;
    }
    if (alignY == 0) {
        float axisScale = scale[1];
        pos[1] -= self->height * axisScale * 0.5f;
    } else if (alignY > 0) {
        float axisScale = scale[1];
        pos[1] -= self->height * axisScale;
    }
    float lineOff = self->fontOffsetY * scale[1];
    float yc = pos[1] + self->height * scale[1] * 0.5f;
    tBxVertex verts[4];
    for (int i = 0; i < 4; i++) {
        verts[i].a = (int)(color->A * 128.0f);
        verts[i].r = (int)(color->R * 128.0f);
        verts[i].g = (int)(color->G * 128.0f);
        verts[i].b = (int)(color->B * 128.0f);
        verts[i].one = 1.0f;
    }
    tTextPictElemSpec* entry = ((&self->elems[0]));
    for (int i = 0; i < self->numElems; i++, entry++) {
        if (!(i & 1)) {
            unsigned short* str = entry->pText;
            if (*str != 0) {
                self->pFont->text1(pos[0], pos[1] + lineOff, str);
                float sx = scale[0];
                pos[0] += entry->width * sx;
            }
        } else {
            tHUDPictureDB* img = entry->pPicture;
            t2Vector wh;
            float w = img->size[0] * scale[0];
            float scaledHeight = img->size[1] * scale[1];
            wh.x = w;
            wh.y = scaledHeight;
            float x0 = pos[0];
            float x1 = x0 + wh.x;
            float y0 = yc - wh.y * 0.5f;
            float y1 = y0 + wh.y;
            verts[0].u = img->uv0[0];
            verts[0].v = img->uv0[1];
            verts[1].u = img->uv1[0];
            verts[1].v = img->uv0[1];
            verts[2].u = img->uv0[0];
            verts[2].v = img->uv1[1];
            verts[3].u = img->uv1[0];
            verts[3].v = img->uv1[1];
            t4Vector corner;
            corner.x = x0;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[0].p = corner;
            corner.x = x1;
            corner.y = y0;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[1].p = corner;
            corner.x = x0;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[2].p = corner;
            corner.x = x1;
            corner.y = y1;
            corner.z = 0.0f;
            corner.w = 1.0f;
            verts[3].p = corner;
            *GrMan->m_pCurrentDrawState->m_textureState.m_texid = texOf_E95A0(img);
            GrMan->RenderTriStrip(4, verts, 0);
            pos[0] += wh.x;
        }
    }
    (self->pFont)->ShadowColor = saved;
    t2Vector one;
    one.x = 1.0f;
    one.y = 1.0f;
    setScale_E95A0((self->pFont), one);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", __13cOVStateHUD1PP9cUIEnginei);
#ifdef SKIP_ASM
/**
 * Constructs the one-player HUD overlay state.
 *
 * Runs the cUIState constructor with @p engine; the two rider infos mRiderInfo are built as members (each one's
 * radar by its cHUDRadar constructor). Then sets mGlow.mSourceShape to -1, clears mbHideHUD, mHideHUDOV, mGlow.mTop
 * and mGlow.mLeft and sets mGlow's mWidth, mHeight, mRight and mBottom to 1.0. The caller (gameload) allocates 3224
 * bytes and passes a third argument, 0, which is not used.
 *
 * @param engine  the UI engine
 */
cOVStateHUD1P::cOVStateHUD1P(cUIEngine* engine, int) : cUIState(engine)
{
    mGlow.mSourceShape = -1;
    mbHideHUD = 0;
    mHideHUDOV = 0;
    mGlow.mWidth = 1.0f;
    mGlow.mHeight = 1.0f;
    mGlow.mTop = 0.0f;
    mGlow.mLeft = 0.0f;
    mGlow.mRight = 1.0f;
    mGlow.mBottom = 1.0f;
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onCreateScreen__13cOVStateHUD1P);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).






// (prototype from their definition at line 316)
extern "C" void makeTextPictLineAscii_reen(tTextPictLine* line, char* str, cFont* font, sVec2f* scale)
    __asm__("makeTextPictLineAscii");

// (prototype from their definition at line 328)
extern "C" void makeTextPictLine_reen(tTextPictLine* line, unsigned short* str, cFont* font, sVec2f* scale)
    __asm__("makeTextPictLine");

extern "C" void USTR_sprintf(unsigned short* dst, const unsigned short* fmt, ...);
extern char str_pct_s_at_skip_pct_s[];
extern int D_004C88D8[26];
extern int D_004C8940[5][3];
extern char* D_004A21E4;
extern char* D_004A21EC;
extern char* D_004A21D0[2];
extern char* D_004A21D8;
extern sVec2f D_004A4F50;
extern sVec2f D_004A4F58;

// t2Vector (with the accessor form onRender2D's codegen needs) is in bx/math3d.h.

// HUD element layout record (0x24 bytes, const tables in .rodata).
struct sHudElem_9AD0 {
    short x, y;         // 0x00
    short w, h;         // 0x04
    float sx, sy;       // 0x08
    float col[4];       // 0x10
    char alignX;        // 0x20
    char alignY;        // 0x21
    char blend;         // 0x22
};
extern const sHudElem_9AD0 D_00477000;
extern const sHudElem_9AD0 D_00477B40;
extern const sHudElem_9AD0 D_00476940;
extern const sHudElem_9AD0 D_00477480;
extern const sHudElem_9AD0 D_00477048;
extern const sHudElem_9AD0 D_00477B88;
void getElemPos_9AD0(const sHudElem_9AD0* e, t2Vector* out) __asm__("tHUDDef_getPos");
void getElemSize_9AD0(const sHudElem_9AD0* e, t2Vector* out, void* def) __asm__("tHUDDef_getSize");
void getElemScale_9AD0(const sHudElem_9AD0* e, t2Vector* out) __asm__("tHUDDef_getScale__FPvT0");

struct tARGB_9AD0 {
    float r, g, b, a;
    tARGB_9AD0() {}
    tARGB_9AD0(float r_, float g_, float b_, float a_) : r(r_), g(g_), b(b_), a(a_) {}
};

struct tRect_9AD0 {
    float x, y, w, h;
};

struct sTok_9AD0 {
    int hash;       // 0x00
    int name;       // 0x04
    int tex;        // 0x08
    float width;    // 0x0C
    float height;   // 0x10
    t2Vector uv0;   // 0x14
    t2Vector uv1;   // 0x1C
};
extern sTok_9AD0 gTextPictDB_9AD0[] __asm__("gTextPictDB");

class cBeing_9AD0 {
public:
    virtual ~cBeing_9AD0();
    virtual const void* getVelocity() const;
    virtual int isIntersecting(void* rec) const;
    virtual void applyBoost(const void* impulse);
    virtual const void* getPosition() const;
    virtual const void* getTransform() const;
    virtual int getAIIndex() const;
};

struct sRiderPanel {
    int aiIndex;        // 0x00
    int rider;          // 0x04
    char trophy[0x3C];  // 0x08
    int f44;            // 0x44
    float f48;          // 0x48
    float f4C;          // 0x4C
    int f50;            // 0x50
    tARGB_9AD0 col;     // 0x54
    float f64;          // 0x64
    float f68;          // 0x68
    int f6C;            // 0x6C
    float f70;          // 0x70
    int f74;            // 0x74
    float f78;          // 0x78
    int f7C;            // 0x7C
    int f80;            // 0x80
    int f84;            // 0x84
    int f88;            // 0x88
};

struct sSlot_9AD0 {
    int pad0[3];
    int id;
    int pad10[2];
};


struct sGameOpts_9AD0 {
    unsigned int flags;         // 0x000: bits 22-24 = language
    char pad[0x284];
};
extern sGameOpts_9AD0 cBEOptionInterface_mOption;

// One texture dimension in pixels, set from the unsigned value the renderer reports: mGlow's width and height on
// onCreateScreen's PS2 side, sHUD1P's scrW / scrH. The stores are struct-member stores (MEM_IN_STRUCT) through an
// inline call on the member's own address, so g++ 2.95 schedules the next GrMan reload above them, as retail does; a
// plain member store or a float& helper does not.
struct sScreenDim_9AD0 {
    float pixels;
    void set(unsigned int v) { pixels = v; }
};
// The HUD by its retail offsets. The unit's C reads cOVStateHUD1P's members; this view is left for the host drafts of
// functions below that are still asm (onRender2D's reads its state through it).
struct sHUD1P {
    char pad0[0xC];
    int hash;                   // 0x00C
    char* engine;               // 0x010
    char pad14[0x48 - 0x14];
    sRiderPanel panels[2];      // 0x048
    int f160, f164, f168;       // 0x160
    float w16C, w170, w174, w178; // 0x16C
    int f17C, f180, f184, f188; // 0x17C
    unsigned f18C;              // 0x18C
    float f190;                 // 0x190
    int f194, f198;             // 0x194
    char pad19C[0x3A4 - 0x19C];
    int f3A4, f3A8;             // 0x3A4
    char pad3AC[0x3B4 - 0x3AC];
    unsigned f3B4;              // 0x3B4
    char pad3B8[0x3C0 - 0x3B8];
    float f3C0;                 // 0x3C0
    int f3C4, f3C8, f3CC;       // 0x3C4
    float f3D0;                 // 0x3D0
    char pad3D4[0x3E0 - 0x3D4];
    sSlot_9AD0 slots[3];        // 0x3E0
    int bank428;                // 0x428
    void* font;                 // 0x42C
    char* fontName;             // 0x430
    void* w434, *w438, *w43C, *w440; // 0x434
    void* w444[11];             // 0x444
    void* w470;                 // 0x470
    int mode;                   // 0x474
    sScreenDim_9AD0 scrW, scrH; // 0x478
    char pad480[0x490 - 0x480];
    unsigned f490;              // 0x490
    void* icons[26];            // 0x494
    void* boost[5][3];          // 0x4FC
    void* w538;                 // 0x538
    tBarConfig bars[4];         // 0x53C
    int rnd;                    // 0x55C
    char box560[0x14C];         // 0x560
    char box6AC[0x14C];         // 0x6AC
    char box7F8[0x14C];         // 0x7F8
    char pad944[0xA44 - 0x944];
    int fA44;                   // 0xA44
    char padA48[0xB48 - 0xA48];
    char boxB48[0x14C];         // 0xB48
    float fC94;                 // 0xC94
};

static inline cTextureElement* findElem_9AD0(cUIEngine* engine, char* name)
{
    int hash = GetHashValue32(name);
    return engine->mTextureBank.getElementByHashname(hash);
}
static inline cFont* findFont_9AD0(cUIFontInterface* fonts, char* name)
{
    return fonts->getFontByHashName(GetHashValue32(name));
}

#if RETAIL_VTABLES
struct sRace_9AD0 {
    char pad0[0x40];
    char* riders[15];       // 0x40
    int numRiders;          // 0x7C
};
static inline sRace_9AD0* getRace_9AD0() { return (sRace_9AD0*)SSXApp->Game->AI; }
#else
// The host reads the race's players through cAI's members (onCreateScreen).
#endif /* RETAIL_VTABLES */

// Segment count of a vertical bar: one 23-pixel segment per 23 pixels of height d above the base (rounded).
static inline void calcBarSegments_9AD0(int& n, float d)
{
    if (d > 23.0f) {
        n = (int)(d * (1.0f / 23.0f));
        if (((float)n + 0.5f) * 23.0f < d) {
            n++;
        }
    } else {
        n = 1;
    }
}

// A vertical bar of 23-pixel segments over a 54-pixel base: segment count and scale for an element height h.
static inline void setupVertBar_9AD0(tBarConfig* b, const float& h)
{
    calcBarSegments_9AD0(b->numMidSegments, h - 54.0f);
    b->partScale = h / ((float)b->numMidSegments * 23.0f + 54.0f);
}

// Localised string by name from the game's text table (SSXApp + 0x8C; vptr at 0x4, slot 4 = lookup by hash).
static inline unsigned short* getLocString_9AD0(char* id)
{
    return SSXApp->FELocale->getStringByHash(GetHashValue32(id));
}

/**
 * Sets up the single-player HUD: resolves its textures, fonts and elements, resets its timers, and gives each
 * local rider a panel.
 *
 * Names the state "hud" and fills the token table gTextPictDB with texture handles and UVs. Each local rider
 * (cRider::mIsLocal) gets the next of two panels with its rider and AI index; the panels' display objects are
 * placed from layout D_00477000 (one rider) or D_00477B40 (two, the second mirrored).
 * Looks up "fefont" / "hudfont", the countdown (nm3w, nm2w, nm1w, go) and "switch" elements, the place digits
 * nm1w-nm6w with st_w / nd_w / rd_w / th_w and "slash", "Sphere", 26 icons and 5x3 boost textures; sizes the
 * bars; picks ":" or "'" as the time separator by the language bits 22-24 of cBEOptionInterface_mOption and measures "00",
 * "-" and "11". Builds the hint boxes: a random Uber trick (L1 or R1 + Square, BXrand() & 1 kept in
 * mTextUberIndexLast), RECOVER and "%s @skip %s" (kT_OVRCMNPress, kT_OVRCMNToSkip).
 *
 */
void cOVStateHUD1P::onCreateScreen()
{
    mHashName = GetHashValue32("hud");
    sTok_9AD0* entry = gTextPictDB_9AD0;
    while (entry->hash != 0) {
        cTextureElement* it = mpEngine->mTextureBank.getElementByHashname(entry->name);
        entry->tex = it->mSourceShape;
        entry->uv0 = t2Vector(it->mLeft, it->mTop);
        entry->uv1 = t2Vector(it->mRight, it->mBottom);
        entry++;
    }
    mEventStateHFX = 80;
    mLastSongNameHashId = 0xF0000000;
    mTimeAlertAnimFrame = -1.0f;
    mEventStateFrame = -1.0f;
    mEventStateData = 0;
    mBigRadioAnimFrame = -1.0f;
    mBigRadioBkgdAnimFrame = 0.0f;
    mBigRadioTextAnimFrame = 0.0f;
    mBigRadioTextLinesNum = 0;
    mBigRadioTextLineSongIndexMax = 0;
    mMessageFrame = 0.0f;
    mNISSkipMessageFrame = -1.0f;
    mRenderFlags = 0;
    for (int i = 0; i < 2; i++) {
        mRiderInfo[i].currRank = -1;
        mRiderInfo[i].rider = -1;
        mRiderInfo[i].playerID = -1;
        mRiderInfo[i].rankAnimFrame = 1.0f;
        mRiderInfo[i].rankGlowFrame = -1.0f;
        tARGB white;
        white.A = 1.0f;
        white.R = 1.0f;
        white.G = 1.0f;
        white.B = 1.0f;
        mRiderInfo[i].uberGlowColour = white;
        mRiderInfo[i].uberGlowFrame = -1.0f;
        mRiderInfo[i].uberSpinFrame = 0.5f;
        mRiderInfo[i].lastPotentialTrickLevel = -1;
        mRiderInfo[i].potentialTrickLevelChangeAnimFrame = -1.0f;
        mRiderInfo[i].beatPointChallenge = 0;
        mRiderInfo[i].pointChallengeSuccessAnimFrame = -1.0f;
        mRiderInfo[i].renderFilterMask = 0;
        mRiderInfo[i].renderAddMask = 0;
        mRiderInfo[i].renderCenterAreaDisplay = 0;
        mRiderInfo[i].pointOffset = 0;
    }
    mbFlashIcon = 0;
    mFlashIconPhase = 0.0f;
    mFlashIconTime = 0.0f;
    for (int i = 0; i < 3; i++) {
        mSlopeStylePlaceInfo[i].aiIndex = -1;
    }
    signed char n = 0;
#if RETAIL_VTABLES
    for (int i = 0; i < getRace_9AD0()->numRiders; i++) {
        char* r = getRace_9AD0()->riders[i];
        if (*(int*)(*(char**)(r + 0x18) + 0x87C) != 0) {
            mRiderInfo[n].playerID = i;
            mRiderInfo[n].rider = ((cBeing_9AD0*)(*(char**)(r + 0x18) + 0x6C0))->getAIIndex();
            n++;
        }
    }
#else
    for (int i = 0; i < SSXApp->Game->AI->NumberOfPlayersAllocated; i++) {
        cPlayer* player = SSXApp->Game->AI->Players[i];
        if (player->mIsLocal != 0) {
            mRiderInfo[n].playerID = i;
            mRiderInfo[n].rider = player->getAIIndex();
            n++;
        }
    }
#endif /* RETAIL_VTABLES */
    tRect scr;
    scr.X = 0.0f;
    scr.Y = 0.0f;
    scr.W = 640.0f;
    scr.H = 480.0f;
    if (n == 1) {
        t2Vector a;
        t2Vector size;
        t2Vector sc;
        getElemPos_9AD0(&D_00477000, &a);
        getElemSize_9AD0(&D_00477000, &size, 0);
        getElemScale_9AD0(&D_00477000, &sc);
        size.x *= sc.x;
        size.y *= sc.y;
        t2Vector outPos;
        outPos.x = 1.0f;
        outPos.y = 1.0f;
        sc = outPos;
        calcElemPos(&outPos.x, &a.x, &size.x, &sc.x, D_00477000.alignX, D_00477000.alignY, 0);
        tRect r;
        r.X = outPos.x;
        r.Y = outPos.y;
        r.W = size.x;
        r.H = size.y;
        mRiderInfo[0].radar.init(&scr, &r);
        mRiderInfo[1].radar.init(&scr, &r);
    } else {
        t2Vector a;
        t2Vector size;
        t2Vector sc;
        getElemPos_9AD0(&D_00477B40, &a);
        getElemSize_9AD0(&D_00477B40, &size, 0);
        getElemScale_9AD0(&D_00477B40, &sc);
        size.x *= sc.x;
        size.y *= sc.y;
        t2Vector outPos;
        outPos.x = 1.0f;
        outPos.y = 1.0f;
        sc = outPos;
        calcElemPos(&outPos.x, &a.x, &size.x, &sc.x, D_00477B40.alignX, D_00477B40.alignY, 0);
        tRect radarRect0;
        radarRect0.X = outPos.x;
        radarRect0.Y = outPos.y;
        radarRect0.W = size.x;
        radarRect0.H = size.y;
        mRiderInfo[0].radar.init(&scr, &radarRect0);
        calcElemPos(&outPos.x, &a.x, &size.x, &sc.x, D_00477B40.alignX, D_00477B40.alignY, 1);
        tRect radarRect1;
        radarRect1.X = outPos.x;
        radarRect1.Y = outPos.y;
        radarRect1.W = size.x;
        radarRect1.H = size.y;
        mRiderInfo[1].radar.init(&scr, &radarRect1);
    }
    cBE::getBE()->getInterface(4);
    mpFEFont = findFont_9AD0(mpEngine->mpFontInterface, "fefont");
    mpHUDFont = findFont_9AD0(mpEngine->mpFontInterface, "hudfont");
    mpCountdownElements[3] = findElem_9AD0(mpEngine, "nm3w");
    mpCountdownElements[2] = findElem_9AD0(mpEngine, "nm2w");
    mpCountdownElements[1] = findElem_9AD0(mpEngine, "nm1w");
    mpCountdownElements[0] = findElem_9AD0(mpEngine, "go");
    unk_470 = findElem_9AD0(mpEngine, "switch");
    for (int i = 0; i < 26; i++) {
        mpGenTexElem[i] = mpEngine->mTextureBank.getElementByHashname(D_004C88D8[i]);
    }
    cPS2GraphicsMan* gfx = GrMan;
    mGlow.mSourceShape = gfx->_EffectTexMap[0];
    mGlow.mHashID = 0xDEEDDEED;
#if RETAIL_VTABLES
    {
        ((sScreenDim_9AD0*)&mGlow.mWidth)->set(GrMan->GetTextureWidth(mGlow.mSourceShape));
    }
    {
        ((sScreenDim_9AD0*)&mGlow.mHeight)->set(GrMan->GetTextureHeight(mGlow.mSourceShape));
    }
#else
    mGlow.mWidth = GrMan->GetTextureWidth(mGlow.mSourceShape);
    mGlow.mHeight = GrMan->GetTextureHeight(mGlow.mSourceShape);
#endif /* RETAIL_VTABLES */
    mpNumWhite[0] = findElem_9AD0(mpEngine, "nm1w");
    mpNumWhite[1] = findElem_9AD0(mpEngine, "nm2w");
    mpNumWhite[2] = findElem_9AD0(mpEngine, "nm3w");
    mpNumWhite[3] = findElem_9AD0(mpEngine, "nm4w");
    mpNumWhite[4] = findElem_9AD0(mpEngine, "nm5w");
    mpNumWhite[5] = findElem_9AD0(mpEngine, "nm6w");
    mpNumOrdinal[0] = findElem_9AD0(mpEngine, "st_w");
    mpNumOrdinal[1] = findElem_9AD0(mpEngine, "nd_w");
    mpNumOrdinal[2] = findElem_9AD0(mpEngine, "rd_w");
    mpNumOrdinal[3] = findElem_9AD0(mpEngine, "th_w");
    mpNumSlash = findElem_9AD0(mpEngine, "slash");
    for (int i = 0; i < 5; i++) {
        for (int j = 0; j < 3; j++) {
            mpAdrenalinElem[i][j] = mpEngine->mTextureBank.getElementByHashname(D_004C8940[i][j]);
        }
    }
    unk_538 = findElem_9AD0(mpEngine, "Sphere");
    {
    t2Vector a;
    getElemSize_9AD0(&D_00476940, &a, 0);
    setupVertBar_9AD0(&unk_53C[0], a.y);
    getElemSize_9AD0(&D_00477480, &a, 0);
    setupVertBar_9AD0(&unk_53C[1], a.y);
    getElemSize_9AD0(&D_00477048, &a, 0);
    mWipeoutMeterConfig1P.numMidSegments = 1;
    mWipeoutMeterConfig1P.partScale = 1.0f;
    a.x -= 23.0f;
    if (a.x - 18.0f < 0.0f) {
        mWipeoutMeterConfig1P.numMidSegments = 0;
        mWipeoutMeterConfig1P.partScale = a.x * (1.0f / 18.0f);
    }
    getElemSize_9AD0(&D_00477B88, &a, 0);
    mWipeoutMeterConfig2P.numMidSegments = 1;
    mWipeoutMeterConfig2P.partScale = 1.0f;
    a.x -= 23.0f;
    if (a.x - 18.0f < 0.0f) {
        mWipeoutMeterConfig2P.numMidSegments = 0;
        mWipeoutMeterConfig2P.partScale = a.x * (1.0f / 18.0f);
    }
    }
    {
    sGameOpts_9AD0 opts = cBEOptionInterface_mOption;
    switch ((opts.flags >> 22) & 7) {
    case 0:
    case 2:
        mpTimeDivider = D_004A21E4;
        break;
    case 1:
    case 3:
        mpTimeDivider = D_004A21EC;
        break;
    }
    }
    mTimeSeparatorWidth = mpHUDFont->textExtent(mpTimeDivider, 0, 0, 1.0f, 1.0f);
    mTimeValueWidth = mpHUDFont->textExtent("00", 0, 0, 1.0f, 1.0f);
    mTimePrefixWidth = mpHUDFont->textExtent("-", 0, 0, 1.0f, 1.0f);
    mDigitOneOffsetX = (mTimeValueWidth - mpHUDFont->textExtent("11", 0, 0, 1.0f, 1.0f)) * 0.25f;
    mTimeHour = 0;
    mTimeMin = 0;
    mTimeSec = 0;
    mTimeSecFrac = 0;
    mLastMissionID = 0xFFFFFFFF;
    mTextUberIndexLast = BXrand() & 1;
    makeTextPictLineAscii_reen(&mTextUberHelp, D_004A21D0[mTextUberIndexLast], mpFEFont, &D_004A4F50);
    makeTextPictLineAscii_reen(&mTextRecoverHelp, D_004A21D8, mpFEFont, &D_004A4F50);
    makeTextPictLineAscii_reen(&mTextRecoverHelpAlt, D_004A21D8, mpFEFont, &D_004A4F50);
    unsigned short fmt[32];
    USTR_strcpyA((short*)fmt, str_pct_s_at_skip_pct_s);
    unsigned short* name = getLocString_9AD0("kT_OVRCMNPress");
    unsigned short* skip = getLocString_9AD0("kT_OVRCMNToSkip");
    unsigned short buf[32];
    USTR_sprintf(buf, fmt, name, skip);
    makeTextPictLine_reen(&mSkipMessage, buf, mpFEFont, &D_004A4F58);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", onUpdate__13cOVStateHUD1P);
#ifdef SKIP_ASM
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" void updateRadarRiders(void);
extern int D_00478078[];                    // the HUD elements of each game event (On Tour kGameEventHUDElem)
extern const sHudElem_9AD0 D_00477120;      // the "Now Playing" text's element
extern const sHudElem_9AD0 D_00476BEC;      // the score targets' text
extern char* D_004A227C;                    // the "Now Playing" heading
extern char str_pct_d_j[];
extern tARGB kUberGlowColourLevel1;
extern tARGB kUberGlowColourLevel2;
extern tARGB kUberGlowColourLevel3;
extern tARGB kUberGlowColourLevel4;

/**
 * Moves an animation's phase on and stops it at the end.
 *
 * @param animPercent  the phase; -1 once it has been at @p end for a step
 * @param step  how far it moves
 * @param end  where it ends
 * @return false when it has ended
 */
static inline bool updateAnimPlayOnce(float& animPercent, float step, float end)
{
    if (animPercent >= end) {
        animPercent = -1.0f;
        return false;
    }
    animPercent += step;
    if (animPercent > end)
        animPercent = end;
    return true;
}

/** Moves a looping animation's phase on by @p step; past @p end it starts again. */
static inline void updateAnimPlayCycle(float& animPercent, float step, float end)
{
    animPercent += step;
    while (animPercent > end)
        animPercent -= end;
}

/** cSSXScriptEngine::IsNISActive, inline: a cut-scene list is playing. */
static inline bool isNISActive(cSSXScriptEngine* engine) { return engine->mPlayingNISList != keNISList_Num; }

static inline cAI* AI() { return SSXApp->getGame()->getAI(); }

// Seconds of an update, and the phase steps of the animations: the seconds over each one's length (names ours, after
// On Tour's kNISSkipTextAnimCycleLength, kMessageDuration, kRankGlowCycle ...).
const float kUpdateTime = 1.0f / 60.0f;
const float kNISSkipTextStep = 1.0f / 120.0f;
const float kMessageStep = 0.0033334857f;
const float kRankChangeStep = 0.14841716f;
const float kFirstPlaceChangeStep = 0.026456889f;
const float kRankGlowStep = 0.026782159f;
const float kUberGlowCycleMin = 0.02997256f;    // seconds of a cycle as the uber runs out ...
const float kUberGlowCycleRange = 0.9104144f;   // ... and how much longer it is at the start
const float kUberSpinStep = 0.087916344f;
const float kTrickLevelStep = 1.0f / 48.0f;
// The "Now Playing" box (names ours).
const float kTextScale = 0.75001717f;       // the song's lines against the heading
const float kHeadingHeight = 20.99884f;
const float kTitleGap = 2.999871f;          // under the title's last line
const float kBoxMarginX = 40.0f;
const float kBoxMarginY = 28.004713f;

/**
 * Updates the HUD (cUIState's onUpdate, once a frame): what is shown, and the phases of its animations. onRender2D
 * draws from what this leaves in the members.
 *
 * In order: the HUD elements of the event (mRenderFlags); the "press X to skip" line; the "Now Playing" box, whose
 * text is laid out in its first frame and which lives 8 seconds; the three score targets, with the player's score at
 * its place; the career's mission (Big Challenge) and its counters; the mission's start and success and the message
 * line; the clock, which counts down with a time limit and warns in its last ten seconds; the flashing icon; what the
 * minimal HUD and the end of the race leave out. Then each local rider's panel: finished or not, the centre message,
 * the rank, the uber letters' glow, the trick in progress and the point target.
 */
void cOVStateHUD1P::onUpdate()
{
    cBE::getBE()->getInterface(0);
    int gameEvent = cBENewRaceInterface_newRace.cGameEvent;
#ifdef HOST
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
    PC_HOOK(freeride_hud, &gameEvent, &gameMode); // PC: a standalone free ride's HUD (pc/tracks/freeride.cpp)
#endif /* HOST */
    mRenderFlags = D_00478078[gameEvent] | (mRenderFlags & 0x70000);
    PC_HOOK(freestyle_hud, (int*)&mRenderFlags); // PC: a solo Freestyle: no standings panel (pc/tracks/freestyle.cpp)
    cGameModeMan* pGameMode = SSXApp->getGameManager();
#ifndef HOST
    int gameMode = cBENewRaceInterface_newRace.cGameMode;
#endif /* !HOST */
    bool doHeatPointAcc = false;
    if (pGameMode->iHeatNum == cGameModeMan::kHeat2
        && (gameMode == kGAMEMODE_SLOPESTYLE || gameMode == kGAMEMODE_BIGAIR || gameMode == kGAMEMODE_HALFPIPE))
        doHeatPointAcc = true;
    if (pGameMode->bHasPointTarget) {
        mRenderFlags |= kRenderFlag_PointTarget | 0x2;
        mRenderFlags &= ~0x100;
    }
    if (AI()->getNumPlayers() + AI()->getNumComputers() >= 2) {
        mRenderFlags |= kRenderFlag_Rank;
        mRenderFlags &= ~(kRenderFlag_ScoreTargets | kRenderFlag_PointTarget);
        cBE::getBE()->getInterface(7);
        if (cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER
            || cBENetworkInterface_networkOpt.bIsNetworkGame) {
            if (gameMode != kGAMEMODE_RACE && gameMode != kGAMEMODE_TIMECHALLENGE)
                mRenderFlags |= 0x8000000;
        }
    }
#ifdef HOST
    // PC (round UX2): online trick events: the standings panel with every rider's live score (pc/net/format.cpp)
    int liveId[3], liveScore[3];
    const bool live = PC_HOOK_HANDLED(net_hud_standings, (int*)&mRenderFlags, liveId, liveScore);
#endif /* HOST */
    int showClockState = kClock_None;
    if (gameMode != kGAMEMODE_FREERIDE) {
        if (AI()->getAIState() != AIS_EndRace) {
            showClockState = kClock_Event;
            if (AI()->getAIState() != AIS_Race)
                mRenderFlags &= ~kRenderFlag_Rank;
        } else {
            mRenderFlags &= ~(kRenderFlag_ScoreTargets | kRenderFlag_PointTarget);
        }
    }
    if (cPauseState::isActive(cPauseState::kStopScripts) && isNISActive(ScriptEngine)
        && ScriptEngine->IsActiveNISSkippable()
        && !PC_HOOK_HANDLED(nis_skip_prompt, 0)) { // PC: no prompt where no skip is taken (pc/net/dropin.cpp)
        if (mNISSkipMessageFrame >= 0.0f)
            updateAnimPlayCycle(mNISSkipMessageFrame, kNISSkipTextStep, 1.0f);
        else
            mNISSkipMessageFrame = 0.0f;
    } else {
        mNISSkipMessageFrame = -1.0f;
    }
    if (cPauseState::isPaused())
        return;

    if (mRenderFlags & kRenderFlag_BigRadio) {
        float frame = mBigRadioAnimFrame;
        float lineHeight = 0.0f;
        if (frame < 0.0f) {
            mBigRadioAnimFrame = 0.0f;
            mBigRadioBkgdAnimFrame = 0.0f;
            mBigRadioTextAnimFrame = 0.0f;
            mBigRadioTextLinesNum = 0;
            mBigRadioTextLineSongIndexMax = 0;
            t2Vector shadow(0.0f, 0.0f);
            float height;
            float maxWidth = height = 0.0f;
            t2Vector scale;
            getElemScale_9AD0(&D_00477120, &scale);
            mpHUDFont->setScale(scale);
            mpFEFont->setScale(t2Vector(scale.x * kTextScale, scale.y * kTextScale));
            mpHUDFont->setShadowOffset(shadow);
            mpFEFont->setShadowOffset(shadow);
            lineHeight = mpFEFont->MaxCharHeight * mpFEFont->BaseScale.y * scale.y * kTextScale;
            cSSXAudio* audio = cAudioInterface::bxAudio();
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, D_004A227C);
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpHUDFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            height = mBigRadioText[mBigRadioTextLinesNum].height = kHeadingHeight;
            mBigRadioTextLinesNum++;
            const char* pStr = audio->GetSongTitle(-1);
            do {
                pStr = mpFEFont->textSmartLimit(pStr, mBigRadioText[mBigRadioTextLinesNum].text, 0x60, 300.0f);
                mBigRadioText[mBigRadioTextLinesNum].width =
                    mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
                if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                    maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
                mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
                height += mBigRadioText[mBigRadioTextLinesNum].height;
                mBigRadioTextLinesNum++;
            } while (pStr);
            mBigRadioTextLineSongIndexMax = mBigRadioTextLinesNum - 1;
            mBigRadioText[mBigRadioTextLineSongIndexMax].height += kTitleGap;
            height += kTitleGap;
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, audio->GetSongArtist(-1));
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
            height += mBigRadioText[mBigRadioTextLinesNum].height;
            mBigRadioTextLinesNum++;
            strcpy(mBigRadioText[mBigRadioTextLinesNum].text, audio->GetSongAlbum(-1));
            mBigRadioText[mBigRadioTextLinesNum].width =
                mpFEFont->textExtent(mBigRadioText[mBigRadioTextLinesNum].text);
            if (maxWidth < mBigRadioText[mBigRadioTextLinesNum].width)
                maxWidth = mBigRadioText[mBigRadioTextLinesNum].width;
            mBigRadioText[mBigRadioTextLinesNum].height = lineHeight;
            height += mBigRadioText[mBigRadioTextLinesNum].height;
            mBigRadioTextLinesNum++;
            mBigRadioBkgdSize[0] = maxWidth + kBoxMarginX;
            mBigRadioBkgdSize[1] = height + kBoxMarginY;
            t2Vector defShadow(2.0f, 2.0f);
            mpHUDFont->setScale(t2Vector(1.0f, 1.0f));
            mpFEFont->setScale(t2Vector(1.0f, 1.0f));
            mpHUDFont->setShadowOffset(defShadow);
            mpFEFont->setShadowOffset(defShadow);
        } else {
            mBigRadioAnimFrame += kUpdateTime;
            if (mBigRadioAnimFrame < 0.4f) {
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioBkgdAnimFrame = mBigRadioAnimFrame * 2.5f;
            } else if (mBigRadioAnimFrame < 0.8f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = (mBigRadioAnimFrame - 0.4f) * 2.5f;
            } else if (mBigRadioAnimFrame < 7.2f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = 1.0f;
            } else if (mBigRadioAnimFrame < 7.6f) {
                mBigRadioBkgdAnimFrame = 1.0f;
                mBigRadioTextAnimFrame = 1.0f - (mBigRadioAnimFrame - 7.2f) * 2.5f;
            } else if (mBigRadioAnimFrame < 8.0f) {
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioBkgdAnimFrame = 1.0f - (mBigRadioAnimFrame - 7.6f) * 2.5f;
            } else {
                mLastSongNameHashId = 0xF0000000;
                mRenderFlags &= ~kRenderFlag_BigRadio;
                mBigRadioAnimFrame = -1.0f;
                mBigRadioBkgdAnimFrame = 0.0f;
                mBigRadioTextAnimFrame = 0.0f;
                mBigRadioTextLinesNum = 0;
                mBigRadioTextLineSongIndexMax = 0;
            }
        }
    }

    if (mRenderFlags & kRenderFlag_ScoreTargets) {
        cPlayer* pCurrPlayer = AI()->getPlayer(0);
        int pointTotal = pCurrPlayer->mMetrix->Totals.TotalPoints;
        if (doHeatPointAcc)
            pointTotal += pGameMode->getHeatScore(pCurrPlayer->getAIIndex(), 0);
        t2Vector placeTextScale;
        getElemScale_9AD0(&D_00476BEC, &placeTextScale);
        mpHUDFont->setScale(placeTextScale);
        mMaxScoreTextWidth = 0.0f;
        int currRankIndex = 0;
        for (signed char placeInfoIndex = 0; placeInfoIndex < 3; placeInfoIndex++) {
#ifdef HOST
            if (live) { // PC: the live standings (a place no rider holds: empty, not drawn)
                tSSPlaceInfo& place = mSlopeStylePlaceInfo[placeInfoIndex];
                place.aiIndex = liveId[placeInfoIndex] < -1 ? -1 : liveId[placeInfoIndex];
                place.scoreText[0] = 0;
                if (liveId[placeInfoIndex] >= -1)
                    sprintf(place.scoreText, str_pct_d_j, liveScore[placeInfoIndex]);
                place.scoreOffsetX = mpHUDFont->textExtent(place.scoreText);
                if (place.scoreOffsetX > mMaxScoreTextWidth)
                    mMaxScoreTextWidth = place.scoreOffsetX;
                continue;
            }
#endif /* HOST */
            signed char riderIndex = cGameModeMan::iCharRank[currRankIndex];
            int currRankScore = cGameModeMan::uiFinalScores[riderIndex];
            if (pointTotal >= currRankScore) {
                mSlopeStylePlaceInfo[placeInfoIndex].aiIndex = pCurrPlayer->getAIIndex();
                sprintf(mSlopeStylePlaceInfo[placeInfoIndex].scoreText, str_pct_d_j, pointTotal);
                pointTotal = -1;
            } else {
                mSlopeStylePlaceInfo[placeInfoIndex].aiIndex = -1;
                sprintf(mSlopeStylePlaceInfo[placeInfoIndex].scoreText, str_pct_d_j, currRankScore);
                currRankIndex++;
            }
            float scoreWidth = mpHUDFont->textExtent(mSlopeStylePlaceInfo[placeInfoIndex].scoreText);
            mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX = scoreWidth;
            if (scoreWidth > mMaxScoreTextWidth)
                mMaxScoreTextWidth = scoreWidth;
        }
        for (signed char placeInfoIndex = 0; placeInfoIndex < 3; placeInfoIndex++)
            mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX =
                mMaxScoreTextWidth - mSlopeStylePlaceInfo[placeInfoIndex].scoreOffsetX;
    }

    PC_HOOK(career_hud_bank, 1); // PC: a co-op career: the shown rider's Big Challenge (pc/ctm/coopmission.cpp)
    cWScriptMan* pWScriptMan = cWScriptMan::TheWScriptMan;
    unsigned int currMissionID = pWScriptMan->LocalMissionId;
    if (currMissionID != 0xFFFFFFFF && pWScriptMan->isLocalMissionActive()) {
        mLastMissionID = currMissionID;
        mRenderFlags |= kRenderFlag_MissionIndicator;
        mRenderFlags &= ~0x80;
        if (pWScriptMan->MissionPointsEnable) {
            mRenderFlags |= kRenderFlag_MissionPoints;
            mRenderFlags &= ~0x302;
        }
        if (pWScriptMan->MissionCountEnable)
            mRenderFlags |= kRenderFlag_MissionCount;
        if (pWScriptMan->MissionHeightEnable)
            mRenderFlags |= kRenderFlag_MissionHeight;
        if (pWScriptMan->MissionTrickEnable)
            mRenderFlags |= 0x6000;
        if (pWScriptMan->MissionTicksEnable)
            showClockState = kClock_Mission;
    }
    PC_HOOK(career_hud_bank, 0);

    if (mEventStateHFX != kEventState_None) {
        if (!updateAnimPlayOnce(mEventStateFrame, kUpdateTime, 1.0f)) {
            mEventStateHFX = kEventState_None;
            mEventStateFrame = 0.0f;
        }
    }
    if (mRenderFlags & kRenderFlag_Message) {
        if (!updateAnimPlayOnce(mMessageFrame, kMessageStep, 1.0f)) {
            mRenderFlags &= ~kRenderFlag_Message;
            mMessage[0] = 0;
        }
    }

    bool newEventState = false;
    // PC: a multi-rider free ride: the session clock (pc/net)
    PC_HOOK(freeroam_hud, (int*)&mRenderFlags, &showClockState);
    if (showClockState != kClock_None) {
        int timeTicks;
        int isTimedEvent = 0;
        mRenderFlags |= kRenderFlag_Clock;
        if (showClockState == kClock_Event) {
            timeTicks = AI()->getEventTimerTick();
            isTimedEvent = pGameMode->bIsTimedEvent && !cBERules_mRules.getNoCheckPoints();
            if (isTimedEvent) {
                int timeLimit = (int)(unsigned int)(SSXApp->getGameManager()->uiTimeLimit * kUpdateTime);
                timeTicks = timeLimit * 60 - timeTicks;
                PC_HOOK(net_hud_clock, &timeTicks); // PC: online Jam: the local rider's own clock (pc/net/format.cpp)
            }
        } else {
            PC_HOOK(career_hud_bank, 1); // PC: the same rider's clock
            isTimedEvent = pWScriptMan->MissionTicksDir < 0;
            timeTicks = pWScriptMan->MissionTicks;
            PC_HOOK(career_hud_bank, 0);
            mRenderFlags |= kRenderFlag_ClockFraction;
        }
        PC_HOOK(freeroam_hud_clock, &timeTicks, &isTimedEvent); // PC: a multi-rider free ride's time left (pc/net)
#ifdef HOST
        int alertTicks = 600;           // PC: online, the stopwatch turned countdown (pc/net/leaver.cpp)
        PC_HOOK(net_finish_clock, &timeTicks, &isTimedEvent, (int*)&mRenderFlags, &alertTicks);
#else
        const int alertTicks = 600;
#endif /* HOST */
        if (timeTicks <= 0) {
            mTimeHour = 0;
            mTimeMin = 0;
            mTimeSec = 0;
            mTimeSecFrac = 0;
        } else {
            float timeFloat = timeTicks * kUpdateTime;
            int timeInt = (int)timeFloat;
            if (!(mRenderFlags & kRenderFlag_ClockFraction)) {
                mTimeSecFrac = 0;
                if (isTimedEvent && timeTicks - timeInt * 60 > 0)
                    timeInt++;
            } else {
                mTimeSecFrac = (int)((timeFloat - timeInt) * 100.0f);
            }
            mTimeHour = timeInt / 3600;
            timeInt = timeInt % 3600;
            mTimeMin = timeInt / 60;
            mTimeSec = timeInt % 60;
        }
#ifdef HOST
        if (isTimedEvent && alertTicks < 0) // PC: always the warning colour, without the flashing
            mTimeAlertAnimFrame = 0.5f;
        else
#endif /* HOST */
        if (isTimedEvent && timeTicks <= alertTicks) {
            if (timeTicks > 0) {
                if (mTimeAlertAnimFrame < 0.0f)
                    mTimeAlertAnimFrame = 0.0f;
                else
                    updateAnimPlayCycle(mTimeAlertAnimFrame, kUpdateTime, 1.0f);
            } else {
                mTimeAlertAnimFrame = 0.5f;
            }
        } else {
            mTimeAlertAnimFrame = -1.0f;
        }
    }

    if (mbFlashIcon && !mbHideHUD && !mHideHUDOV) {
        mRenderFlags |= kRenderFlag_FlashIcon;
        updateAnimPlayCycle(mFlashIconPhase, kUpdateTime, 1.0f);
        if (!updateAnimPlayOnce(mFlashIconTime, kUpdateTime, 5.0f)) {
            mbFlashIcon = 0;
            mFlashIconPhase = 0.0f;
            mFlashIconTime = 0.0f;
            mRenderFlags &= ~kRenderFlag_FlashIcon;
        }
    }

    if (SSXApp->getGame()->getViewMan()->getNumView() >= 2)
        mRenderFlags &= ~0x1000000;

    cBENewPlayerInterface* pPlayerInt = (cBENewPlayerInterface*)cBE::getBE()->getInterface(1);
    cBE::getBE()->getInterface(4);
    bool isMinHUD = false;
    tBEOptionDB options = cBEOptionInterface::mOption;
    if (options.iHUDDetail == 1) {
        isMinHUD = true;
        mRenderFlags &= 0xF8EF7FBF;
        if (!(mRenderFlags & 0x2000))
            mRenderFlags &= ~0x4000;
    }
    if (AI()->isRaceFinished())
        mRenderFlags &= 0x170000;

    for (int currRiderIndex = 0; currRiderIndex < 2; currRiderIndex++) {
        tHUDRiderInfo* pCurrRiderInfo = &mRiderInfo[currRiderIndex];
        pCurrRiderInfo->renderFilterMask = 0;
        pCurrRiderInfo->renderAddMask = 0;
        pCurrRiderInfo->pointOffset = 0;
        pCurrRiderInfo->renderCenterAreaDisplay = 0;
        if (pCurrRiderInfo->rider < 0)
            break;
        cRider* pRider = AI()->getRider(pCurrRiderInfo->rider);
        if (doHeatPointAcc)
            pCurrRiderInfo->pointOffset = pGameMode->getHeatScore(pRider->getAIIndex(), 0);
        if (gameMode != kGAMEMODE_FREERIDE && pRider->isPastFinishLine()) {
            if (pRider->mDidNotFinish)
                pCurrRiderInfo->renderCenterAreaDisplay = 2;
            else
                pCurrRiderInfo->renderCenterAreaDisplay = 1;
            pCurrRiderInfo->renderFilterMask = 0xFFEFFFFF;
            continue;
        }
        if (pPlayerInt->hasVisitedPeakWC(pCurrRiderInfo->rider, 1)
            || pPlayerInt->hasVisitedPeakWC(pCurrRiderInfo->rider, 2))
            pCurrRiderInfo->renderFilterMask |= 0x1000000;
        cRiderMetrix* pRiderMetrix = pRider->mMetrix;
        if (mRenderFlags & kRenderFlag_CenterArea) {
            if ((mRenderFlags & kRenderFlag_Clock) && (pRiderMetrix->hasActiveHUDfx(kHFX_CheckpointTime)
                                                       || pRiderMetrix->hasActiveHUDfx(kHFX_SplitTime)
                                                       || pRiderMetrix->hasActiveHUDfx(kHFX_SplitPoints))) {
                pCurrRiderInfo->renderFilterMask |= kRenderFlag_CenterArea;
            } else if (pRiderMetrix->hasActiveHUDfx(kHFX_WrongWay)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 4;
            } else if ((mRenderFlags & 0x4000) && pRiderMetrix->hasActiveHUDfx(kHFX_EarnMonsterTrick)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 5;
            } else if (pRiderMetrix->hasActiveHUDfx(kHFX_Frag)) {
                pCurrRiderInfo->renderCenterAreaDisplay = 6;
            }
        }
        if (pRiderMetrix->hasActiveHUDfx(kHFX_EarnCollectible)) {
            pCurrRiderInfo->renderAddMask |= 0x80;
            pCurrRiderInfo->renderFilterMask |= 0x8400031;
            if (pCurrRiderInfo->renderCenterAreaDisplay == 0 || pCurrRiderInfo->renderCenterAreaDisplay >= 4)
                pCurrRiderInfo->renderCenterAreaDisplay = 3;
        }
        if (pRiderMetrix->hasActiveHUDfx(kHFX_WipeoutRecover) || pRiderMetrix->hasActiveHUDfx(kHFX_EarnWipeoutRecover))
            pCurrRiderInfo->renderFilterMask |= 0x4000;
        if (mRenderFlags & kRenderFlag_Rank) {
            bool inFirstPlace = pRider->RaceRanking == 0;
            if (pCurrRiderInfo->currRank >= 0) {
                if (pCurrRiderInfo->rankAnimFrame >= 0.0f) {
                    float animStep = kRankChangeStep;
                    if (inFirstPlace)
                        animStep = kFirstPlaceChangeStep;
                    updateAnimPlayOnce(pCurrRiderInfo->rankAnimFrame, animStep, 1.0f);
                }
                if (pCurrRiderInfo->currRank != pRider->RaceRanking)
                    pCurrRiderInfo->rankAnimFrame = 0.0f;
            }
            pCurrRiderInfo->currRank = pRider->RaceRanking;
            if (inFirstPlace) {
                if (pCurrRiderInfo->rankGlowFrame >= 0.0f)
                    updateAnimPlayCycle(pCurrRiderInfo->rankGlowFrame, kRankGlowStep, 2.0f);
                else
                    pCurrRiderInfo->rankGlowFrame = 0.0f;
            } else {
                pCurrRiderInfo->rankGlowFrame = -1.0f;
            }
        } else if (pCurrRiderInfo->currRank >= 0) {
            pCurrRiderInfo->currRank = -1;
            pCurrRiderInfo->rankAnimFrame = -1.0f;
            pCurrRiderInfo->rankGlowFrame = -1.0f;
        }

        cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_UberState);
        if (!hfx->isExpired()) {
            int uberState = hfx->getData();
            if (uberState < 5)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel1;
            else if (uberState < 10)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel2;
            else if (uberState == 10)
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel3;
            else
                pCurrRiderInfo->uberGlowColour = kUberGlowColourLevel4;
            if (hfx->getAnimPercent() == 1.0f) {
                pCurrRiderInfo->uberGlowFrame = -1.0f;
                mTextUberIndexLast = (mTextUberIndexLast + 1) % 2;
                makeTextPictLineAscii_reen(&mTextUberHelp, D_004A21D0[mTextUberIndexLast], mpFEFont, &D_004A4F50);
            } else {
                if (pCurrRiderInfo->uberGlowFrame < 0.0f)
                    pCurrRiderInfo->uberGlowFrame = 1.0f;
                else
                    updateAnimPlayCycle(pCurrRiderInfo->uberGlowFrame,
                                        kUpdateTime * 2.0f
                                        / ((1.0f - hfx->getAnimPercent()) * kUberGlowCycleRange + kUberGlowCycleMin),
                                        2.0f);
                if (!pRiderMetrix->hasActiveHUDfx(kHFX_TrickName)
                    && !pRiderMetrix->hasActiveHUDfx(kHFX_EarnWipeoutRecover)
                    && !pRiderMetrix->hasActiveHUDfx(kHFX_WipeoutRecover))
                    pCurrRiderInfo->renderAddMask |= 0x2000000;
            }
        } else {
            pCurrRiderInfo->uberGlowFrame = -1.0f;
        }

        hfx = pRiderMetrix->getHUDfx(kHFX_AirUber);
        if (!hfx->isExpired()) {
            if (pCurrRiderInfo->uberSpinFrame < 0.0f)
                pCurrRiderInfo->uberSpinFrame = 0.5f;
            else
                updateAnimPlayCycle(pCurrRiderInfo->uberSpinFrame, kUberSpinStep, 1.0f);
        } else {
            pCurrRiderInfo->uberSpinFrame = -1.0f;
        }

        hfx = pRiderMetrix->getHUDfx(kHFX_PotentialPoints);
        if (!hfx->isExpired()) {
            int currTrickLevel = hfx->getData();
            if (pCurrRiderInfo->potentialTrickLevelChangeAnimFrame >= 0.0f)
                updateAnimPlayOnce(pCurrRiderInfo->potentialTrickLevelChangeAnimFrame, kTrickLevelStep, 1.0f);
            if (pCurrRiderInfo->lastPotentialTrickLevel >= 0
                && pCurrRiderInfo->lastPotentialTrickLevel != currTrickLevel)
                pCurrRiderInfo->potentialTrickLevelChangeAnimFrame = 0.0f;
            pCurrRiderInfo->lastPotentialTrickLevel = currTrickLevel;
        } else if (pCurrRiderInfo->lastPotentialTrickLevel >= 0) {
            pCurrRiderInfo->lastPotentialTrickLevel = -1;
            pCurrRiderInfo->potentialTrickLevelChangeAnimFrame = -1.0f;
        }

        if (mRenderFlags & kRenderFlag_PointTarget) {
            int pointTotal = pRider->mMetrix->Totals.TotalPoints;
            int pointTarget = pGameMode->uiPointTarget;
            if (pCurrRiderInfo->pointChallengeSuccessAnimFrame >= 0.0f) {
                updateAnimPlayOnce(pCurrRiderInfo->pointChallengeSuccessAnimFrame, kUpdateTime, 1.0f);
            } else if (!pCurrRiderInfo->beatPointChallenge && pointTotal >= pointTarget) {
                pCurrRiderInfo->pointChallengeSuccessAnimFrame = 0.0f;
                pCurrRiderInfo->beatPointChallenge = 1;
            } else if (pCurrRiderInfo->beatPointChallenge && pointTotal < pointTarget) {
                pCurrRiderInfo->beatPointChallenge = 0;
                pCurrRiderInfo->pointChallengeSuccessAnimFrame = -1.0f;
            }
        } else if (pCurrRiderInfo->beatPointChallenge && !pGameMode->bHasPointTarget) {
            pCurrRiderInfo->beatPointChallenge = 0;
            pCurrRiderInfo->pointChallengeSuccessAnimFrame = -1.0f;
        }

        if (!newEventState) {
            cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_MissionStart);
            if (!hfx->isExpired() && hfx->getAnimPercent() == 0.0f) {
                newEventState = true;
                mEventStateFrame = 0.0f;
                mEventStateHFX = 8;
                mEventStateData = 0;
            }
        }
        if (!newEventState) {
            cHUDFX* hfx = pRiderMetrix->getHUDfx(kHFX_MissionSuccess);
            if (!hfx->isExpired()) {
                mRenderFlags |= kRenderFlag_MissionIndicator;
                if (hfx->getAnimPercent() == 0.0f) {
                    newEventState = true;
                    mEventStateFrame = 0.0f;
                    mEventStateHFX = 0x3A;
                    mEventStateData = hfx->getDisplayInt();
                }
            }
        }
        if (isMinHUD)
            pCurrRiderInfo->renderAddMask &= 0xF8EF7FBF;
    }
    if (mEventStateHFX != kEventState_None)
        mRenderFlags &= ~kRenderFlag_CenterArea;
    cHUDRadar::showRadarFlag = ((int)mRenderFlags >> 6) & 1;
    updateRadarRiders();
    PC_HOOK(marathon_radar, mRenderFlags); // PC: a Marathon run's progress bar: the whole run (pc/net/marathon.cpp)
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", handleEvent__13cOVStateHUD1PiPv);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).

/**
 * Handles a notification sent to the HUD (virtual slot 24): sets its flags, counters and message texts.
 *
 * 0 / 1 set and clear +0x3D4 (sent by the script data manager); 2 / 3 / 4 reset, raise and lower the
 * open-overlay count +0x3D8 (cOVState::onCreateScreen / onDestroyScreen send 3 / 4); 5 rechecks the current
 * song and restarts the Now Playing popup on a new title; 6 start gate opened; 7 restart reset; 8 / 9 start
 * and stop the flashing icon (mbFlashIcon; gen texture 4, likely the new-mail icon); 12 / 13 and 14 / 15 set
 * and clear the message texts at +0x944 and +0xA48 (flags 0x20000 / 0x40000).
 *
 * @param msg  the notification code
 * @param pParam  the text for codes 12 and 14 (On Tour pParam)
 * @return always 0
 */
// HUD overlay message handler: flags, counters, the two message strings and the track-name hash.
int cOVStateHUD1P::handleEvent(int msg, void* pParam)
{
    unsigned short* str = (unsigned short*)pParam;
    switch (msg) {
    case 0:
        mbHideHUD = 1;
        break;
    case 1:
        mbHideHUD = 0;
        break;
    case 2:
        mHideHUDOV = 0;
        break;
    case 3:
        mHideHUDOV += 1;
        break;
    case 4:
        if (mHideHUDOV > 0) {
            mHideHUDOV -= 1;
        }
        break;
    case 12:
        mRenderFlags |= 0x20000;
        mMessageFrame = 0.0f;
        strcpy1((unsigned short*)(&mMessage[0]), str);
        break;
    case 13:
        mMessage[0] = 0;
        mMessageFrame = 0.0f;
        mRenderFlags &= ~0x20000;
        break;
    case 14:
        mRenderFlags |= 0x40000;
        strcpy1((unsigned short*)(&mNetStatusMessage[0]), str);
        break;
    case 15:
        mNetStatusMessage[0] = 0;
        mRenderFlags &= ~0x40000;
        break;
    case 5: {
        mRenderFlags &= ~0x10000;
        char* name = (char*)cAudioInterface::bxAudio()->GetSongTitle(-1);
        unsigned int hash = 0xF0000000;
        if (name != 0 && *name != 0) {
            mRenderFlags |= 0x10000;
            hash = GetHashValue32(name);
        }
        if (!(mRenderFlags & 0x10000) || hash != mLastSongNameHashId) {
            mLastSongNameHashId = (unsigned int)hash;
            mBigRadioAnimFrame = -1.0f;
            mBigRadioTextAnimFrame = 0.0f;
            mBigRadioTextLinesNum = 0;
            mBigRadioTextLineSongIndexMax = 0;
            mBigRadioBkgdAnimFrame = 0.0f;
        }
        break;
    }
    case 6:
        mEventStateData = 0;
        mEventStateFrame = 0.0f;
        mEventStateHFX = 8;
        break;
    case 7:
        mRenderFlags &= 0xFFBDC3FF;
        mEventStateHFX = 80;
        mEventStateFrame = 0.0f;
        mMessageFrame = 0.0f;
        mMessage[0] = 0;
        mLastMissionID = 0xFFFFFFFF;
        break;
    case 8:
        mFlashIconTime = 0.0f;
        mbFlashIcon = 1;
        break;
    case 9:
        mbFlashIcon = 0;
        mFlashIconTime = 0.0f;
        mFlashIconPhase = 0.0f;
        break;
    }
    return 0;
}
#endif

INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_onRender2D);

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_calcElemPos);
#ifdef SKIP_ASM
extern "C" float cOVStateHUD1P_calcElemPosX(void* self, int align, int flags, float pos, float size, float scale);
extern "C" float calcElemPosY__13cOVStateHUD1Piifff(void* self, int align, float pos, float size, float scale);

/**
 * Computes the screen position of a HUD element's top-left corner from its anchor, size, scale and pivots.
 *
 * out.x = cOVStateHUD1P_calcElemPosX: with bit 0 of @p flags it mirrors x about 640 and, unless bit 1 is also set, flips the
 * horizontal pivot; pivot 0 then subtracts half the scaled width, a positive pivot the whole scaled width. out.y =
 * cOVStateHUD1P::calcElemPosY: the same for the vertical pivot, without mirroring.
 *
 * @param out  receives the corner (x, y)
 * @param pos  the element's anchor position
 * @param size  its unscaled size
 * @param scale  its scale
 * @param alignX  horizontal pivot (On Tour pivotX): 0 centre, > 0 right edge at the anchor, < 0 left edge
 * @param alignY  vertical pivot (On Tour pivotY), the same way
 * @param flags  reflect bits: 1 mirrors x about 640, 2 then keeps the horizontal pivot unflipped
 */
void cOVStateHUD1P::calcElemPos(float* out, float* pos, float* size, float* scale, int alignX, int alignY, int flags)
{
    out[0] = cOVStateHUD1P_calcElemPosX(this, alignX, flags, pos[0], size[0], scale[0]);
    out[1] = calcElemPosY__13cOVStateHUD1Piifff(this, alignY, pos[1], size[1], scale[1]);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderBitmap);
#ifdef SKIP_ASM
static inline int texOf_001F1190(cTextureElement* e) { return e->mSourceShape; }

/**
 * Draws a texture element as a coloured quad.
 *
 * Does nothing when @p elem is 0. Puts the element's texture (word +0x0) into the current draw state's texture slot,
 * colours four vertices with @p color times 128 (alpha, red, green, blue), takes the uvs from the element's left, top,
 * right and bottom (+0x10, +0xC, +0x14, +0x18: On Tour cTextureElement::mLeft, mTop, mRight, mBottom; this unit's
 * cOVStateHUDElem view calls them x, rangeMax, y, z), spans @p pos to @p pos + @p size * @p scale and draws the strip
 * through GrMan's virtual slot 71 (cPS2GraphicsMan::RenderTriStrip).
 *
 * @param elem  the texture element (typed cOVStateHUDElem* here), or 0
 * @param pos  the top-left corner
 * @param size  the unscaled size
 * @param scale  the scale
 * @param color  the colour (tARGB, 1.0 = full)
 */
void cOVStateHUD1P::renderBitmap(cTextureElement* elem, float* pos, float* size, float* scale, float* color)
{
    if (elem != 0) {
        GrMan->m_pCurrentDrawState->m_textureState.m_texid[0] = texOf_001F1190(elem);
        tBxVertex verts[4];
        int alpha = (int)(color[0] * 128.0f);
        int red = (int)(color[1] * 128.0f);
        int green = (int)(color[2] * 128.0f);
        int blue = (int)(color[3] * 128.0f);
        for (int i = 0; i < 4; i++) {
            verts[i].a = alpha;
            verts[i].r = red;
            verts[i].g = green;
            verts[i].b = blue;
            verts[i].one = 1.0f;
        }
        float x0 = pos[0];
        float y0 = pos[1];
        float x1 = x0 + size[0] * scale[0];
        float y1 = y0 + size[1] * scale[1];
        verts[0].u = elem->mLeft;
        verts[0].v = elem->mTop;
        verts[1].u = elem->mRight;
        verts[1].v = elem->mTop;
        verts[2].u = elem->mLeft;
        verts[2].v = elem->mBottom;
        verts[3].u = elem->mRight;
        verts[3].v = elem->mBottom;
        t4Vector corner;
        corner.x = x0;
        corner.y = y0;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[0].p = corner;
        corner.x = x1;
        corner.y = y0;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[1].p = corner;
        corner.x = x0;
        corner.y = y1;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[2].p = corner;
        corner.x = x1;
        corner.y = y1;
        corner.z = 0.0f;
        corner.w = 1.0f;
        verts[3].p = corner;
        GrMan->RenderTriStrip(4, verts, 0);
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderQuad);
#ifdef SKIP_ASM
/**
 * Draws an untextured coloured quad.
 *
 * Spans @p pos to @p pos + @p size * @p scale with texture -1 and draws it through GrMan's virtual slot 71
 * (cPS2GraphicsMan::RenderTriStrip). The alpha is scaled by 128 but red, green and blue by 255, unlike cOVStateHUD1P_renderBitmap
 * (all by 128); on the PS2's 0x80 = 1.0 colour scale that doubles the colour (likely a bug, or a deliberate
 * brightening).
 *
 * @param pos  the top-left corner
 * @param size  the unscaled size
 * @param scale  the scale
 * @param color  the colour (tARGB)
 */
void cOVStateHUD1P::renderQuad(float* pos, float* size, float* scale, float* color)
{
    tBxVertex verts[4];
    int alpha = (int)(color[0] * 128.0f);
    int red = (int)(color[1] * 255.0f);
    int green = (int)(color[2] * 255.0f);
    int blue = (int)(color[3] * 255.0f);
    for (int i = 0; i < 4; i++) {
        verts[i].a = alpha;
        verts[i].r = red;
        verts[i].g = green;
        verts[i].b = blue;
        verts[i].one = 1.0f;
    }
    float x0 = pos[0];
    float y0 = pos[1];
    float x1 = x0 + size[0] * scale[0];
    float y1 = y0 + size[1] * scale[1];
    t4Vector corner;
    corner.x = x0;
    corner.y = y0;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[0].p = corner;
    corner.x = x1;
    corner.y = y0;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[1].p = corner;
    corner.x = x0;
    corner.y = y1;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[2].p = corner;
    corner.x = x1;
    corner.y = y1;
    corner.z = 0.0f;
    corner.w = 1.0f;
    verts[3].p = corner;
    *GrMan->m_pCurrentDrawState->m_textureState.m_texid = -1;
    GrMan->RenderTriStrip(4, verts, 0);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderExplodeText);
#ifdef SKIP_ASM
static inline tGlyph* findGlyph_1F14B0(cFont* t, int c)
{
    if (c < t->FirstCode)
        return 0;
    if (c <= t->LastLinearCode)
        return (t->Glyphs) + c - t->FirstCode;
    int lo = t->LastLinearCode - t->FirstCode;
    int hi = t->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* g = &(t->Glyphs)[mid];
        if (c == g->code)
            return g;
        if (c < g->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (t->MissingGlyph);
}


/**
 * Draws a string one character at a time, each flung away from its place by an amount ("exploding" text).
 *
 * Character i is drawn with cFont::text at (@p x, @p y) plus @p amp times a per-character offset: up by (2 * d * ((c &
 * 0x7F) >> 1) * 5) & 0x7F and sideways by (d * (c & 0xF) * 4) & 0x7F, where c is the character code and d its distance
 * from the middle character (the middle counts as 1); characters left of the middle move left. x then advances by the
 * glyph's width plus x offset (tGlyph width and xoffset) times the font's Scale / BaseScale. cOVStateHUD1P_onRender2D
 * is the only caller.
 *
 * @param str  the text
 * @param font  the font (a cFont)
 * @param amp  how far the characters fly out (0 draws the plain text)
 * @param x  the left edge
 * @param y  the top
 */
void cOVStateHUD1P::renderExplodeText(const char* str, cFont* font, float amp, float x, float y)
{
    t2Vector sc;
    sc.x = font->Scale.x / font->BaseScale.x;
    sc.y = font->Scale.y / font->BaseScale.y;
    int len = strlen(str);
    char buf[2];
    buf[1] = 0;
    for (int i = 0; i < len; i++) {
        buf[0] = str[i];
        int centreDistance = i - (len >> 1);
        int neg = 0;
        if (centreDistance == 0) {
            centreDistance = 1;
        } else if (centreDistance < 0) {
            neg = 1;
            centreDistance = -centreDistance;
        }
        unsigned char ch = buf[0];
        int doubledDistance = centreDistance * 2;
        int half = (ch & 0x7F) >> 1;
        int riseOffset = (doubledDistance * half * 5) & 0x7F;
        int sideOffset = (centreDistance * (ch & 0xF) * 4) & 0x7F;
        float oy = (float)riseOffset;
        float ox = (float)sideOffset;
        oy = -oy;
        if (neg) {
            ox = -ox;
        }
        font->text(x + amp * ox, y + amp * oy, buf);
        tGlyph* glyph = findGlyph_1F14B0(font, buf[0]);
        x += (float)(glyph->xoffset + glyph->width) * sc.x;
    }
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderTime1);
#ifdef SKIP_ASM
extern "C" void cOVStateHUD1P_renderTime(cOVStateHUD1P* self, int a1, int a2, int a3, int a4, int a5, float* pos, float* scale, tARGB* color, int align, int flags, int a11);

/**
 * Draws a clock time placed, scaled and coloured by a HUD element definition.
 *
 * Takes element @p idx of @p defs: its position (tHUDDef_getPos) plus @p posOff when given, its scale (tHUDDef_getScale)
 * times @p scaleMul when given, and its colour (tHUDDef::getColour) unless @p color overrides it, then passes these,
 * the element's pivots (+0x20, +0x21) and @p reflect to cOVStateHUD1P_renderTime.
 *
 * @param hour  the first field (hours)
 * @param minute  the second field (minutes)
 * @param sec  the third field (seconds)
 * @param secFrac  hundredths, drawn with flag bit 0
 * @param timeRenderFlags  bit 0 hundredths, bit 1 a "-" sign, bit 2 a "+" sign
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx  the element index
 * @param reflect  reflect bits for cOVStateHUD1P_calcElemPos (bit 0 mirrors x about 640)
 * @param scaleMul  extra scale, or 0
 * @param posOff  offset added to the position, or 0
 * @param color  colour override (tARGB), or 0 for the element's
 */
void cOVStateHUD1P::renderTime1(int hour, int minute, int sec, int secFrac, int timeRenderFlags, tHUDDef* defs,
                                int idx, int reflect, float* scaleMul, float* posOff, tARGB* color)
{
    float pos[4];
    float scale[4];
    tARGB col;
    tHUDDef* elemDef = &defs[idx];
    elemDef->getPos(pos);
    elemDef->getScale(scale);
    if (scaleMul != 0) {
        scale[0] *= scaleMul[0];
        scale[1] *= scaleMul[1];
    }
    if (posOff != 0) {
        pos[0] += posOff[0];
        pos[1] += posOff[1];
    }
    if (color == 0) {
        elemDef->getColour(col);
    } else {
        col = *color;
    }
    renderTime(hour, minute, sec, secFrac, timeRenderFlags, pos, scale, &col, (defs[idx].pivotX),
            (defs[idx].pivotY), reflect);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderTime);
#ifdef SKIP_ASM
static inline float oneAdj_001F1840(const char* s, float w)
{
    float adj = 0.0f;
    if (s[0] == '1') adj = w;
    if (s[1] == '1') adj += w;
    return adj;
}

/**
 * Draws a clock as two-digit fields joined by the time separator, placed by the element's alignment.
 *
 * The box is three fields wide (four with hundredths); cOVStateHUD1P_calcElemPos places it from @p pos, @p scale, the two
 * alignments and @p reflect. Flag bit 0 appends ".hh" from @p secFrac, bits 1 / 2 prefix "-" / "+". Each '1' digit is
 * nudged right by +0x178 (probably to centre the narrow glyph). The struct field called digitW (+0x16C) holds
 * the separator's width and f170 the width of "00", so the locals sepW / digW are swapped; the sign's advance
 * (f174) is not scaled.
 *
 * @param hour  the first field, hours (On Tour hour)
 * @param minute  the second field, minutes
 * @param sec  the third field, seconds
 * @param secFrac  hundredths, drawn only with flag bit 0 (On Tour secFrac)
 * @param timeRenderFlags  the time flags: bit 0 hundredths, bit 1 a "-" sign, bit 2 a "+" sign
 * @param pos  the element position (x, y)
 * @param scale  the x / y scale, also applied to the font
 * @param color  the text colour
 * @param align  the horizontal alignment (the element's alignX; On Tour pivotX)
 * @param flags  the vertical alignment, despite the name (alignY; On Tour pivotY)
 * @param reflect  the reflect flags for cOVStateHUD1P_calcElemPos: bit 0 mirrors x about 640, bit 1 then keeps the horizontal
 *             alignment unflipped
 */
void cOVStateHUD1P::renderTime(int hour, int minute, int sec, int secFrac, int timeRenderFlags, float* pos,
                               float* scale, tARGB* color, int align, int flags, int reflect)
{
    cOVStateHUD1P* self = this;
    float size[2];
    float out[2];
    char bufs[3][4];
    float n = 3.0f;
    if (timeRenderFlags & 1) n = 4.0f;
    size[1] = (float)(self->mpHUDFont)->MaxCharHeight * (self->mpHUDFont)->BaseScale.y;
    size[0] = self->mTimeValueWidth * n + (self->mTimeSeparatorWidth + 2.0f + 2.0f) * (n - 1.0f);
    self->calcElemPos(out, pos, size, scale, align, flags, reflect);
    cFont* font = (self->mpHUDFont);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
    (self->mpHUDFont)->Color = *color;
    float sepW = (self->mTimeValueWidth + 2.0f) * scale[0];
    float digW = (self->mTimeSeparatorWidth + 2.0f) * scale[0];
    float oneW = self->mDigitOneOffsetX * scale[0];
    if (timeRenderFlags & 6) {
        if (timeRenderFlags & 2)
            self->mpHUDFont->text(out[0], out[1], "-");
        else
            self->mpHUDFont->text(out[0], out[1], "+");
        out[0] += self->mTimePrefixWidth;
    }
    sprintf(bufs[0], "%02d", hour);
    sprintf(bufs[1], "%02d", minute);
    sprintf(bufs[2], "%02d", sec);
    self->mpHUDFont->text(out[0] + oneAdj_001F1840(bufs[0], oneW), out[1], bufs[0]);
    out[0] += sepW;
    for (int i = 1; i < 3; i++) {
        self->mpHUDFont->text(out[0], out[1], self->mpTimeDivider);
        out[0] += digW;
        char* fieldText = bufs[i];
        self->mpHUDFont->text(out[0] + oneAdj_001F1840(fieldText, oneW), out[1], fieldText);
        out[0] += sepW;
    }
    if (timeRenderFlags & 1)
        self->mpHUDFont->textf(out[0], out[1], ".%02d", secFrac);
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderText);
#ifdef SKIP_ASM
// A tARGB with EA's constructors (ours has none): the renderers build colour temporaries. (cFont keeps its tARGBs,
// Color and ShadowColor, as float[4]: the same four floats.)
struct tARGBInit : tARGB {
    tARGBInit() {}
    tARGBInit(float a, float r, float g, float b) { A = a; R = r; G = g; B = b; }
};



/**
 * Draws an 8-bit string placed, scaled and coloured by a HUD element definition.
 *
 * From element @p idx of @p defs it takes the position (tHUDDef_getPos) and the scale (tHUDDef_getScale, times @p scaleMul
 * when given). The font's Scale becomes BaseScale times that scale and the text is measured with cFont_textExtent. The
 * pivots are the element's (+0x20, +0x21) unless @p align / @p flags give one (kPivotFromDef means "use the
 * element's"); cOVStateHUD1P_calcElemPos places the measured box with reflect bits @p reflect, @p posOff is added and
 * @p rect receives the box. The colour is the element's (tHUDDef::getColour) or @p color. The element's layer byte
 *         (+0x22, On Tour tHUDDef::layer) goes
 * into bits 5-9 of the current draw state's word 2, the font's Color is set and its ShadowColor becomes (colour alpha,
 * 0, 0, 0); cFont::text draws the text. Afterwards ShadowColor is reset to (1, 0, 0, 0) and Scale to BaseScale.
 *
 * @param font  the font
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx  the element index
 * @param str  the text
 * @param reflect  reflect bits for cOVStateHUD1P_calcElemPos (bit 0 mirrors x about 640)
 * @param scaleMul  extra scale, or 0
 * @param posOff  offset added after placing, or 0
 * @param color  colour override (tARGB), or 0 for the element's
 * @param rect  receives the drawn box (x, y, width, height), or 0
 * @param align  horizontal pivot override, kPivotFromDef for the element's
 * @param flags  vertical pivot override, kPivotFromDef for the element's
 */
void cOVStateHUD1P::renderText(cFont* font, tHUDDef* defs, int idx, const char* str, int reflect, float* scaleMul,
                               float* posOff, tARGB* color, float* rect, int align, int flags)
{
    float scale[2];
    float pos[4];
    float escale[2];
    float extent[4];
    float out[2];
    float size[2];
    tARGB col;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    tHUDDef* hudDef = &defs[idx];
    hudDef->getPos(pos);
    hudDef->getScale(escale);
    if (scaleMul != 0) {
        escale[0] *= scaleMul[0];
        escale[1] *= scaleMul[1];
    }
    font->Scale.x = font->BaseScale.x * escale[0];
    font->Scale.y = font->BaseScale.y * escale[1];
    font->textExtent(str, extent, 0, font->Scale.x, font->Scale.y);
    int ax = (align == kPivotFromDef) ? (hudDef->pivotX) : align;
    int ay = (flags == kPivotFromDef) ? (defs[idx].pivotY) : flags;
    size[0] = extent[2];
    size[1] = extent[3];
    calcElemPos(out, pos, size, scale, ax, ay, reflect);
    if (posOff != 0) {
        out[0] += posOff[0];
        out[1] += posOff[1];
    }
    if (rect != 0) {
        rect[0] = out[0];
        rect[1] = out[1];
        rect[2] = extent[2];
        rect[3] = extent[3];
    }
    if (color == 0) {
        defs[idx].getColour(col);
    } else {
        col = *color;
    }
    tARGBInit shadowColour(col.A, 0.0f, 0.0f, 0.0f);
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[idx].layer << 5) & 0x3E0);
    font->Color = col;
    font->ShadowColor = shadowColour;
    font->text(out[0], out[1], str);
    font->ShadowColor = tARGBInit(1.0f, 0.0f, 0.0f, 0.0f);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText1__13cOVStateHUD1PfP5cFontP7tHUDDefiiPCciPfT8P5tARGBT8ii);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// NOTE w1 2026-10-21: cOVStateHUD1P::renderText1 best 99.94 (not committed). Only residual: 4 insns at the start of the
// last block before the jal cFont::text: $f0..$f3 numbering of the font->f38/f3C = f30/f34 * resEsc[] loads
// is swapped (local alloc; sx regs reports nothing). Tried operand order / statement order / locals (99.78-99.94).
// Sibling cOVStateHUD1P::renderText3 is identical except: cFont::textExtent1 instead of cFont_textExtent (str is const unsigned
// short*),
// cFont::text1 instead of cFont::text. Needs sColor_001F16C0, sHudElemDef_001F16C0 from cOVStateHUD1P_renderTime1's
// block.
// Lessons: dead stores of dOutT/dOut land in the frame because arrays are written; col shares the slot of dOutT when
// dOutT/dOut live in an inner block; nested by-value VU0 helper calls in ONE expression share one temp slot;
// a 4-float ctor temp + struct copy gives the 'swc1 x4; ldl/ldr/sdl/sdr' colour build.





/**
 * Draws an 8-bit string blended between two HUD element definitions, interpolating position, scale and colour by @p blend.
 *
 * Measures the text at the font's BaseScale (cFont_textExtent), reads the position and scale of elements @p idx1
 * and @p idx2 (both times @p scaleMul when given), places each scaled box with cOVStateHUD1P_calcElemPos (pivots as in
 * cOVStateHUD1P_renderText, kPivotFromDef = the element's; reflect bits @p reflect) and interpolates position and scale
 * linearly by @p blend; then @p posOff is added and @p rect filled. Without @p color the two element colours
 * (tHUDDef::getColour, as r, g, b, a vectors) are interpolated with VU0 vector maths, the end colour's alpha forced to
 * 0 so the text fades out toward @p blend = 1; with @p color its alpha is multiplied by 1 - @p blend. The draw state's
 * layer bits (5-9 of word 2) come from element 26's layer byte whatever the indices. Draws with cFont::text at the
 * blended scale and resets Scale to BaseScale; unlike cOVStateHUD1P_renderText it leaves ShadowColor alone.
 *
 * @param ctx  the HUD state, passed on to cOVStateHUD1P_calcElemPos
 * @param blend  the blend: 0 = element @p idx1, 1 = element @p idx2
 * @param font  the font
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx1  the element at @p blend = 0
 * @param idx2  the element at @p blend = 1
 * @param str  the text
 * @param reflect  reflect bits for cOVStateHUD1P_calcElemPos (bit 0 mirrors x about 640)
 * @param scaleMul  extra scale, or 0
 * @param posOff  offset added after placing, or 0
 * @param color  colour override (tARGB), or 0 to blend the elements' colours
 * @param rect  receives the drawn box (x, y, width, height), or 0
 * @param align  horizontal pivot override, kPivotFromDef for the elements'
 * @param flags  vertical pivot override, kPivotFromDef for the elements'
 */
// Draws text blended between two HUD element layouts (t = 0 is element idx1, t = 1 is element idx2).
void cOVStateHUD1P::renderText1(float blend, cFont* font, tHUDDef* defs, int idx1, int idx2, const char* str,
                                int reflect, float* scaleMul, float* posOff, tARGB* color, float* rect, int align,
                                int flags)
{
    float scale[2];
    float extent[4];
    float pos1[4];
    float esc1[2];
    float pos2[4];
    float esc2[2];
    float out1[2];
    float out2[2];
    float size1[2];
    float size2[2];
    float resEsc[2];
    float resPos[2];
    float dEsc[2];
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    font->Scale.x = font->BaseScale.x;
    font->Scale.y = font->BaseScale.y;
    font->textExtent(str, extent, 0, font->Scale.x, font->Scale.y);
    tHUDDef* startDef = &defs[idx1];
    startDef->getPos(pos1);
    startDef->getScale(esc1);
    if (scaleMul != 0) {
        esc1[0] *= scaleMul[0];
        esc1[1] *= scaleMul[1];
    }
    tHUDDef* endDef = &defs[idx2];
    endDef->getPos(pos2);
    endDef->getScale(esc2);
    if (scaleMul != 0) {
        esc2[0] *= scaleMul[0];
        esc2[1] *= scaleMul[1];
    }
    size1[0] = extent[2] * esc1[0];
    size1[1] = extent[3] * esc1[1];
    size2[0] = extent[2] * esc2[0];
    size2[1] = extent[3] * esc2[1];
    int ax1 = (align == kPivotFromDef) ? (startDef->pivotX) : (signed char)align;
    int ay1 = (flags == kPivotFromDef) ? (defs[idx1].pivotY) : (signed char)flags;
    int ax2 = (align == kPivotFromDef) ? (defs[idx2].pivotX) : (signed char)align;
    int ay2 = (flags == kPivotFromDef) ? (defs[idx2].pivotY) : (signed char)flags;
    calcElemPos(out1, pos1, size1, scale, ax1, ay1, reflect);
    calcElemPos(out2, pos2, size2, scale, ax2, ay2, reflect);
    dEsc[0] = esc2[0] - esc1[0];
    dEsc[1] = esc2[1] - esc1[1];
    {
        float dOutT[2];
        float dOut[2];
        dOut[0] = out2[0] - out1[0];
        dOut[1] = out2[1] - out1[1];
        dOutT[0] = dOut[0] * blend;
        dOutT[1] = dOut[1] * blend;
        resPos[0] = dOutT[0] + out1[0];
        resPos[1] = dOutT[1] + out1[1];
        resEsc[0] = dEsc[0] * blend + esc1[0];
        resEsc[1] = dEsc[1] * blend + esc1[1];
    }
    if (posOff != 0) {
        resPos[0] = resPos[0] + posOff[0];
        resPos[1] = resPos[1] + posOff[1];
    }
    if (rect != 0) {
        rect[0] = resPos[0];
        rect[1] = resPos[1];
        rect[2] = extent[2] * resEsc[0];
        rect[3] = extent[3] * resEsc[1];
    }
    tARGB col;
    if (color == 0) {
        t4Vector startColour;
        t4Vector endColour;
        defs[idx1].getColour(startColour);
        defs[idx2].getColour(endColour);
        endColour.w = 0.0f;
        t4Vector blendedColour = (endColour - startColour) * blend + startColour;
        col = tARGBInit(blendedColour.w, blendedColour.x, blendedColour.y, blendedColour.z);
    } else {
        col = *color;
        col.A = col.A * (1.0f - blend);
    }
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[26].layer << 5) & 0x3E0);
    font->Color = col;
    float baseScaleX = font->BaseScale.x;
    float blendScaleX = resEsc[0];
    float blendScaleY = resEsc[1];
    float baseScaleY = font->BaseScale.y;
    font->Scale.y = baseScaleY * blendScaleY;
    font->Scale.x = baseScaleX * blendScaleX;
    font->text(resPos[0], resPos[1], str);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderText2);
#ifdef SKIP_ASM
/**
 * Draws a 16-bit string placed, scaled and coloured by a HUD element definition.
 *
 * The same as cOVStateHUD1P_renderText except that the text is measured with cFont::textExtent1 and drawn with cFont::text1: element
 * position and scale (times @p scaleMul), pivots from the element unless overridden (not kPivotFromDef), placement by
 * cOVStateHUD1P_calcElemPos with reflect bits @p reflect, @p posOff, the box into @p rect, the element's or @p color's
 * colour, the layer byte into bits 5-9 of the draw state's word 2, ShadowColor (colour alpha, 0, 0, 0) while drawing,
 * then ShadowColor (1, 0, 0, 0) and Scale = BaseScale again.
 *
 * @param font  the font
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx  the element index
 * @param str  the 16-bit text
 * @param reflect  reflect bits for cOVStateHUD1P_calcElemPos (bit 0 mirrors x about 640)
 * @param scaleMul  extra scale, or 0
 * @param posOff  offset added after placing, or 0
 * @param color  colour override (tARGB), or 0 for the element's
 * @param rect  receives the drawn box (x, y, width, height), or 0
 * @param align  horizontal pivot override, kPivotFromDef for the element's
 * @param flags  vertical pivot override, kPivotFromDef for the element's
 */
void cOVStateHUD1P::renderText2(cFont* font, tHUDDef* defs, int idx, const unsigned short* str, int reflect,
                                float* scaleMul, float* posOff, tARGB* color, float* rect, int align, int flags)
{
    float scale[2];
    float pos[4];
    float escale[2];
    float extent[4];
    float out[2];
    float size[2];
    tARGB col;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    tHUDDef* hudDef = &defs[idx];
    hudDef->getPos(pos);
    hudDef->getScale(escale);
    if (scaleMul != 0) {
        escale[0] *= scaleMul[0];
        escale[1] *= scaleMul[1];
    }
    font->Scale.x = font->BaseScale.x * escale[0];
    font->Scale.y = font->BaseScale.y * escale[1];
    font->textExtent1(str, extent, 0, font->Scale.x, font->Scale.y);
    int ax = (align == kPivotFromDef) ? (hudDef->pivotX) : align;
    int ay = (flags == kPivotFromDef) ? (defs[idx].pivotY) : flags;
    size[0] = extent[2];
    size[1] = extent[3];
    calcElemPos(out, pos, size, scale, ax, ay, reflect);
    if (posOff != 0) {
        out[0] += posOff[0];
        out[1] += posOff[1];
    }
    if (rect != 0) {
        rect[0] = out[0];
        rect[1] = out[1];
        rect[2] = extent[2];
        rect[3] = extent[3];
    }
    if (color == 0) {
        defs[idx].getColour(col);
    } else {
        col = *color;
    }
    tARGBInit shadowColour(col.A, 0.0f, 0.0f, 0.0f);
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[idx].layer << 5) & 0x3E0);
    font->Color = col;
    font->ShadowColor = shadowColour;
    font->text1(out[0], out[1], str);
    font->ShadowColor = tARGBInit(1.0f, 0.0f, 0.0f, 0.0f);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", renderText3__13cOVStateHUD1PfP5cFontP7tHUDDefiiPCUsiPfT8P5tARGBT8ii);
#ifdef SKIP_ASM
/**
 * Draws a 16-bit string blended between two HUD element definitions, interpolating position, scale and colour by @p blend.
 *
 * The same as cOVStateHUD1P::renderText1 except that the text is measured with cFont::textExtent1 and drawn with cFont::text1: both
 * elements' positions and scales (times @p scaleMul), boxes placed by cOVStateHUD1P_calcElemPos with reflect bits @p reflect, linear
 * interpolation by @p blend, @p posOff and @p rect, colours blended with VU0 maths toward an end alpha of 0 (or @p color
 * with its alpha times 1 - @p blend), and the layer bits taken from element 26 whatever the indices. Nothing in retail
 * calls it.
 *
 * @param ctx  the HUD state, passed on to cOVStateHUD1P_calcElemPos
 * @param blend  the blend: 0 = element @p idx1, 1 = element @p idx2
 * @param font  the font
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx1  the element at @p blend = 0
 * @param idx2  the element at @p blend = 1
 * @param str  the 16-bit text
 * @param reflect  reflect bits for cOVStateHUD1P_calcElemPos (bit 0 mirrors x about 640)
 * @param scaleMul  extra scale, or 0
 * @param posOff  offset added after placing, or 0
 * @param color  colour override (tARGB), or 0 to blend the elements' colours
 * @param rect  receives the drawn box (x, y, width, height), or 0
 * @param align  horizontal pivot override, kPivotFromDef for the elements'
 * @param flags  vertical pivot override, kPivotFromDef for the elements'
 */
// Draws text blended between two HUD element layouts (t = 0 is element idx1, t = 1 is element idx2).
void cOVStateHUD1P::renderText3(float blend, cFont* font, tHUDDef* defs, int idx1, int idx2, const unsigned short* str,
                                int reflect, float* scaleMul, float* posOff, tARGB* color, float* rect, int align,
                                int flags)
{
    float scale[2];
    float extent[4];
    float pos1[4];
    float esc1[2];
    float pos2[4];
    float esc2[2];
    float out1[2];
    float out2[2];
    float size1[2];
    float size2[2];
    float resEsc[2];
    float resPos[2];
    float dEsc[2];
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    font->Scale.x = font->BaseScale.x;
    font->Scale.y = font->BaseScale.y;
    font->textExtent1(str, extent, 0, font->Scale.x, font->Scale.y);
    tHUDDef* startDef = &defs[idx1];
    startDef->getPos(pos1);
    startDef->getScale(esc1);
    if (scaleMul != 0) {
        esc1[0] *= scaleMul[0];
        esc1[1] *= scaleMul[1];
    }
    tHUDDef* endDef = &defs[idx2];
    endDef->getPos(pos2);
    endDef->getScale(esc2);
    if (scaleMul != 0) {
        esc2[0] *= scaleMul[0];
        esc2[1] *= scaleMul[1];
    }
    size1[0] = extent[2] * esc1[0];
    size1[1] = extent[3] * esc1[1];
    size2[0] = extent[2] * esc2[0];
    size2[1] = extent[3] * esc2[1];
    int ax1 = (align == kPivotFromDef) ? (startDef->pivotX) : (signed char)align;
    int ay1 = (flags == kPivotFromDef) ? (defs[idx1].pivotY) : (signed char)flags;
    int ax2 = (align == kPivotFromDef) ? (defs[idx2].pivotX) : (signed char)align;
    int ay2 = (flags == kPivotFromDef) ? (defs[idx2].pivotY) : (signed char)flags;
    calcElemPos(out1, pos1, size1, scale, ax1, ay1, reflect);
    calcElemPos(out2, pos2, size2, scale, ax2, ay2, reflect);
    dEsc[0] = esc2[0] - esc1[0];
    dEsc[1] = esc2[1] - esc1[1];
    {
        float dOutT[2];
        float dOut[2];
        dOut[0] = out2[0] - out1[0];
        dOut[1] = out2[1] - out1[1];
        dOutT[0] = dOut[0] * blend;
        dOutT[1] = dOut[1] * blend;
        resPos[0] = dOutT[0] + out1[0];
        resPos[1] = dOutT[1] + out1[1];
        resEsc[0] = dEsc[0] * blend + esc1[0];
        resEsc[1] = dEsc[1] * blend + esc1[1];
    }
    if (posOff != 0) {
        resPos[0] = resPos[0] + posOff[0];
        resPos[1] = resPos[1] + posOff[1];
    }
    if (rect != 0) {
        rect[0] = resPos[0];
        rect[1] = resPos[1];
        rect[2] = extent[2] * resEsc[0];
        rect[3] = extent[3] * resEsc[1];
    }
    tARGB col;
    if (color == 0) {
        t4Vector startColour;
        t4Vector endColour;
        defs[idx1].getColour(startColour);
        defs[idx2].getColour(endColour);
        endColour.w = 0.0f;
        t4Vector blendedColour = (endColour - startColour) * blend + startColour;
        col = tARGBInit(blendedColour.w, blendedColour.x, blendedColour.y, blendedColour.z);
    } else {
        col = *color;
        col.A = col.A * (1.0f - blend);
    }
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[26].layer << 5) & 0x3E0);
    font->Color = col;
    float baseScaleX = font->BaseScale.x;
    float blendScaleX = resEsc[0];
    float blendScaleY = resEsc[1];
    float baseScaleY = font->BaseScale.y;
    font->Scale.y = baseScaleY * blendScaleY;
    font->Scale.x = baseScaleX * blendScaleX;
    font->text1(resPos[0], resPos[1], str);
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderMultiText);
#ifdef SKIP_ASM
static inline float alignPos_001F2AA0(float v, int a, float size)
{
    if (a == 0)
        v -= size * 0.5f;
    else if (a > 0)
        v -= size;
    return v;
}

/**
 * Draws an 8-bit string word-wrapped to a HUD element's width, as lines stacked from the element's position.
 *
 * The wrapping uses the HUD state's font mpFEFont (cOVStateHUD1P's "fefont"; every caller also passes it as @p font),
 * scaled to the element's scale: cFont_textSmartLimit cuts lines of at most 50 characters to fit the element's width
 * (tHUDDef_getSize). The colour is the element's (no override) and its layer byte goes into the draw state as in
 * cOVStateHUD1P_renderText. The block's top is the element's y moved up by half (pivot 0) or all (pivot > 0) of the total height,
 * lines * MaxCharHeight * BaseScale.y * scale y. Each line is measured with cFont_textExtent at @p font's current
 * Scale, placed by the horizontal pivot (bit 0 of @p flags mirrors x about 640 and, without bit 1, flips the pivot) and
 * drawn with cFont::text. @p rect, when given, receives the leftmost x, the top, the widest line and the total height.
 * Finally @p font's Scale is reset to BaseScale.
 *
 * Likely bug: nothing stops the wrap loop at five lines, so a longer text overruns the 5 x 50 line buffer on the stack.
 *
 * @param font  the font to draw with
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx  the element index
 * @param str  the text
 * @param flags  reflect bits: 1 mirrors x about 640, 2 then keeps the pivot unflipped
 * @param rect  receives the drawn area (x, y, width, height), or 0
 */
void cOVStateHUD1P::renderMultiText(cFont* font, tHUDDef* defs, int idx, const char* str, int flags, float* rect)
{
    float wrap[2];
    float pos[2];
    float escale[2];
    char lines[5][50];
    tARGB col;
    float scale[2];
    int n = 0;
    tHUDDef* hudDef = &defs[idx];
    hudDef->getSize(wrap, 0);
    hudDef->getPos(pos);
    hudDef->getScale(escale);
    cFont* sf = mpFEFont;
    sf->Scale.x = sf->BaseScale.x * escale[0];
    sf->Scale.y = sf->BaseScale.y * escale[1];
    const char* remaining = str;
    while (remaining != 0) {
        remaining = mpFEFont->textSmartLimit(remaining, lines[n], 50, mpFEFont->Scale.x, wrap[0]);
        n++;
    }
    defs[idx].getColour(col);
    font->Color = col;
    float fn = (float)n;
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[idx].layer << 5) & 0x3E0);
    float lineH = (float)font->MaxCharHeight * font->BaseScale.y * escale[1];
    float totalH = lineH * fn;
    float y = alignPos_001F2AA0(pos[1], (defs[idx].pivotY), totalH);
    if (rect != 0) {
        rect[0] = 65536.0f;
        rect[1] = y;
        rect[2] = 0.0f;
        rect[3] = totalH;
    }
    int i = 0;
    if (n > 0) do {
        char* line = lines[i];
        float w = font->textExtent(line, 0, 0, font->Scale.x, font->Scale.y);
        float x = pos[0];
        int al = (defs[idx].pivotX);
        if (flags & 1) {
            x = 640.0f - x;
            if (!(flags & 2)) al = -al;
        }
        if (al == 0)
            x -= w * 0.5f;
        else if (al > 0)
            x -= w;
        font->text(x, y, line);
        if (rect != 0) {
            if (x < rect[0]) rect[0] = x;
            if (rect[2] < w) rect[2] = w;
        }
        y += lineH;
    } while (++i < n);
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif

//100%
INCLUDE_ASM("fe/ovstatehud", cOVStateHUD1P_renderMultiText1);
#ifdef SKIP_ASM
static inline float alignPos_001F2DB0(float v, int a, float size)
{
    if (a == 0)
        v -= size * 0.5f;
    else if (a > 0)
        v -= size;
    return v;
}

/**
 * Draws a 16-bit string word-wrapped to a HUD element's width, as lines stacked from the element's position.
 *
 * The same as cOVStateHUD1P_renderMultiText with 16-bit text: cFont::textSmartLimit1 wraps it (HUD state font
 * mpFEFont, scaled to the element), cFont::textExtent1 measures and cFont::text1 draws each line, with the element's
 * colour, layer, pivots, @p flags reflect bits and the @p rect out. Up to five lines of 50 characters fit the stack
 * buffer and nothing enforces it.
 *
 * Likely bug: the wrap width always comes from element 29 (tHUDDef_getSize on defs[29]), not from element @p idx.
 *
 * @param font  the font to draw with
 * @param defs  the HUD definition table (0x24-byte records)
 * @param idx  the element index
 * @param str  the 16-bit text
 * @param flags  reflect bits: 1 mirrors x about 640, 2 then keeps the pivot unflipped
 * @param rect  receives the drawn area (x, y, width, height), or 0
 */
void cOVStateHUD1P::renderMultiText1(cFont* font, tHUDDef* defs, int idx, const unsigned short* str, int flags,
                                     float* rect)
{
    float wrap[2];
    float pos[2];
    float escale[2];
    unsigned short lines[5][50];
    tARGB col;
    float scale[2];
    int n = 0;
    defs[29].getSize(wrap, 0);
    tHUDDef* hudDef = &defs[idx];
    hudDef->getPos(pos);
    hudDef->getScale(escale);
    cFont* sf = mpFEFont;
    sf->Scale.x = sf->BaseScale.x * escale[0];
    sf->Scale.y = sf->BaseScale.y * escale[1];
    const unsigned short* remaining = str;
    while (remaining != 0) {
        remaining = mpFEFont->textSmartLimit1(mpFEFont->Scale.x, wrap[0], remaining, lines[n], 50);
        n++;
    }
    defs[idx].getColour(col);
    font->Color = col;
    float fn = (float)n;
    sDrawState* rs = GrMan->m_pCurrentDrawState;
    rs->m_bitGroups[2] = (((int)rs->m_bitGroups[2]) & ~0x3E0) | ((defs[idx].layer << 5) & 0x3E0);
    float lineH = (float)font->MaxCharHeight * font->BaseScale.y * escale[1];
    float totalH = lineH * fn;
    float y = alignPos_001F2DB0(pos[1], (defs[idx].pivotY), totalH);
    if (rect != 0) {
        rect[0] = 65536.0f;
        rect[1] = y;
        rect[2] = 0.0f;
        rect[3] = totalH;
    }
    int i = 0;
    if (n > 0) do {
        unsigned short* line = lines[i];
        float w = font->textExtent1(line, 0, 0, font->Scale.x, font->Scale.y);
        float x = pos[0];
        int al = (defs[idx].pivotX);
        if (flags & 1) {
            x = 640.0f - x;
            if (!(flags & 2)) al = -al;
        }
        if (al == 0)
            x -= w * 0.5f;
        else if (al > 0)
            x -= w;
        font->text1(x, y, line);
        if (rect != 0) {
            if (x < rect[0]) rect[0] = x;
            if (rect[2] < w) rect[2] = w;
        }
        y += lineH;
    } while (++i < n);
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    font->Scale.x = font->BaseScale.x * scale[0];
    font->Scale.y = font->BaseScale.y * scale[1];
}
#endif
