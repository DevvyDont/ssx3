#include "common.h"
#include "eefpu.h"
#include "bx/math3d.h"
#include "render/2drender.h"
#include "render/ps2lightman.h"
#include "render/font.h"
#include "render/ps2graphicsman.h"
#include "visualfx/visualeffectsman.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "libc.h"
#include "render/graphicsman.h"
#include "minmax.h"
#include "render/bezierman.h"
#include "render/garbageman.h"
#include "bx/bxstring.h"
#include "ui/uianimation.h"
#include "render/simpletube.h"
#include "render/ps2gridmesh.h"
#include "render/particle.h"
#include "render/ps2bezierman.h"
#include "ealib/shape.h"
#include "ealib/mem.h"

//100%
INCLUDE_ASM("render/font", cFont_cFont1);
#ifdef SKIP_ASM
/**
 * Initialises a font object to its defaults without loading anything.
 *
 * Zeroes NumGlyphs, Glyphs, MissingGlyph, FirstCode, LastLinearCode and MaxCharHeight; sets ShadowOffset (0, 0),
 * BaseScale (1, 1), Scale = BaseScale, Color (1, 1, 1, 1), ShadowColor (1, 0, 0, 0), TextureID -1 and FontName to an
 * empty string. Offset and UVScale are left as they are. No caller.
 *
 * @return @p self
 */
void* cFont::cFont1()
{
    ShadowOffset = t2Vector(0.0f, 0.0f);
    BaseScale = t2Vector(1.0f, 1.0f);
    Scale = BaseScale;
    {
        tARGB allOnes;
        allOnes.A = 1.0f; allOnes.R = 1.0f; allOnes.G = 1.0f; allOnes.B = 1.0f;
        Color = allOnes;
    }
    ShadowColor = tARGB(1.0f, 0.0f, 0.0f, 0.0f);
    TextureID = -1;
    NumGlyphs = 0;
    Glyphs = 0;
    MissingGlyph = 0;
    MaxCharHeight = 0;
    FirstCode = 0;
    LastLinearCode = 0;
    FontName[0] = 0;
    return ((char*)this);
}
#endif

//100%
INCLUDE_ASM("render/font", __5cFontPCci);
#ifdef SKIP_ASM
extern "C" void cFont_loadFont(cFont* self, const char* name, int flags);

/**
 * Constructs a font: sets the default draw state, then loads the named font file.
 *
 * MissingGlyph = 0, ShadowOffset (0, 0), BaseScale and Scale (1, 1), Color (1, 1, 1, 1), ShadowColor (1, 0,
 * 0, 0) and an empty FontName, then cFont_loadFont().
 *
 * @param name  font file name (e.g. "data/fonts/debugfnt.sfn")
 * @param flags  memory flags for the font's allocations (On Tour: memtype)
 */
cFont::cFont(const char* name, int flags)
{
    MissingGlyph = 0;
    ShadowOffset = t2Vector(0.0f, 0.0f);
    BaseScale = t2Vector(1.0f, 1.0f);
    Scale = BaseScale;
    {
        tARGB white;
        white.A = 1.0f;
        white.R = 1.0f;
        white.G = 1.0f;
        white.B = 1.0f;
        Color = white;
    }
    ShadowColor = tARGB(1.0f, 0.0f, 0.0f, 0.0f);
    FontName[0] = 0;
    loadFont(name, flags);
}
#endif

//100%
INCLUDE_ASM("render/font", _$_5cFont);
#ifdef SKIP_ASM
/**
 * Destroys a font: calls cFont_purge and frees the object when bit 0 of g++'s delete flag is set.
 *
 * Callers: cDebugFE_purge, cGame_purge and cUIFontInterface_purgeFonts.
 */
cFont::~cFont()
{
    purge();
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_loadFont);
#ifdef SKIP_ASM
extern "C" void* FILE_load(const char* name, int flags);

/**
 * Loads a font file and builds the font's glyph table and texture from it.
 *
 * Writes "font:%24s" with @p name into FontName, loads the whole file with FILE_load() (flags with bit 0x100
 * flipped; memstd's allocator _MEM_allocaligna treats that bit as a "back" flag), builds the font with
 * cFont_linkFont() and frees the file buffer. %24s is a minimum width, not a limit, so a name longer than 26
 * characters would overrun the 32-byte FontName.
 *
 * @param name  font file name
 * @param flags  memory flags for the glyph table (On Tour: memtype)
 */
void cFont::loadFont(const char* name, int flags)
{
    void* data;

    sprintf((char*)&FontName, "font:%24s", name);
    data = FILE_load(name, flags ^ 0x100);
    linkFont(data, flags);
    if (data != 0) {
        cMemMan_free(data);
    }
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_linkFont);
#ifdef SKIP_ASM
/**
 * Builds a font's glyph table from loaded font data and uploads its texture.
 *
 * Records the run of consecutive character codes from the first (LastLinearCode), uses the glyph of kChar_NotSign
 * (0xAC) as the missing glyph, gives kChar_NoBreakSpace (0xA0) the space's metrics, and tracks the tallest glyph.
 *
 * @param vdata  the font file's data (On Tour const char* data)
 * @param flags  memory class for the glyph table (On Tour memtype)
 */
void cFont::linkFont(void* vdata, int flags)
{
    cFont* self = this;
    char* data = (char*)vdata;
    // ORIGINAL-PTR: an .sfn font file (a file blob): its header holds the byte offsets of the glyph table (+0x14) and
    // of the glyph sheet's SHAPE (+0x1C) from the start of the file
    tGlyph* src = (tGlyph*)(data + *(int*)(data + 0x14));
    t2Vector offset;
    offset.x = (float)data[16];
    offset.y = (float)data[17];
    self->Offset = offset;
    self->NumGlyphs = *(short*)(data + 0xA);
    *(tGlyph**)&self->Glyphs = (tGlyph*)operator_new(self->NumGlyphs * 12, "Glyphs", flags, 0);
    int space = 0;
    self->MaxCharHeight = 0;
    self->LastLinearCode = self->FirstCode = src->code;
    for (int i = 0; i < self->NumGlyphs; i++) {
        (self->Glyphs)[i].code = src[i].code;
        (self->Glyphs)[i].width = src[i].width;
        (self->Glyphs)[i].height = src[i].height;
        (self->Glyphs)[i].u = src[i].u;
        (self->Glyphs)[i].v = src[i].v;
        (self->Glyphs)[i].advance = *(unsigned char*)&src[i].advance;
        (self->Glyphs)[i].xoffset = *(unsigned char*)&src[i].xoffset;
        (self->Glyphs)[i].yoffset = src[i].yoffset;
        if (i != 0 && (self->Glyphs)[i].code == self->LastLinearCode + 1) {
            self->LastLinearCode = (self->Glyphs)[i].code;
        }
        if ((self->Glyphs)[i].code == ' ') {
            space = i;
        }
        if ((self->Glyphs)[i].code == kChar_NotSign) {
            *(tGlyph**)&self->MissingGlyph = &(self->Glyphs)[i];
        }
        if ((self->Glyphs)[i].code == kChar_NoBreakSpace) {
            (self->Glyphs)[i].width = src[space].width;
            (self->Glyphs)[i].height = src[space].height;
            (self->Glyphs)[i].u = src[space].u;
            (self->Glyphs)[i].v = src[space].v;
            (self->Glyphs)[i].advance = *(unsigned char*)&src[space].advance;
            (self->Glyphs)[i].xoffset = *(unsigned char*)&src[space].xoffset;
            (self->Glyphs)[i].yoffset = src[space].yoffset;
        }
        if (self->MaxCharHeight < (self->Glyphs)[i].height + (self->Glyphs)[i].yoffset) {
            self->MaxCharHeight = (self->Glyphs)[i].height + (self->Glyphs)[i].yoffset;
        }
    }
    self->downloadTexture((const SHAPEIMAGE*)(data + *(int*)(data + 0x1C)));
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_purge);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Frees a font's glyph table and releases its texture.
 */
void cFont::purge()
{
    if (Glyphs != 0) {
        cMemMan_free(Glyphs);
    }
    Glyphs = 0;
    NumGlyphs = 0;
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    if (TextureID >= 0) {
        ps2GraphicsMan->RemoveTexture(TextureID);
    }
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_downloadTexture);
#ifdef SKIP_ASM
// PORT: operator_new__FUi really takes (size, tag, flags, d); bound by asm label
extern "C" void MEM_fill(void* dst, int c, int n);

/**
 * Uploads a font's 4-bit glyph sheet as a texture with a white palette whose alpha ramps over the 16 indices.
 *
 * The texture height is the next power of two above the sheet's height (double it when it already is one);
 * the
 * UV scale is set to match.
 *
 * @param img  the glyph sheet (On Tour const SHAPE* shape)
 */
void cFont::downloadTexture(const SHAPEIMAGE* img)
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    int newHeight = 1;
    do {
        newHeight <<= 1;
    } while (newHeight <= img->height);
    t2Vector uv;
    uv.y = 1.0f / newHeight;
    uv.x = 1.0f / img->width;
    UVScale = uv;
    unsigned char* pix = (unsigned char*)operator_new((img->width * newHeight) >> 1, "FontTemp", 0x100, 0);
    unsigned char* pal = (unsigned char*)operator_new(0x40, "FontPalTemp", 0x100, 0);
    MEM_fill(pix, 0, (img->width * newHeight) >> 1);
    MEM_fill(pal, 0, 0x40);
    const char* src;
    // ORIGINAL-PTR: a SHAPE file blob: its pixels start img->dataoffset bytes into the shape (flag 0x1000) or right
    // after the 16-byte header
    if (img->flags & 0x1000)
        src = (const char*)img + img->dataoffset;
    else
        src = (const char*)img + 0x10;
    MEM_copy(pix, src, (img->width * img->height) >> 1);
    int i;
    signed char* palEntry;
    for (i = 0, palEntry = (signed char*)pal; i < 16; i++) {
        palEntry[0] = -0x80;
        palEntry[1] = -0x80;
        palEntry[2] = -0x80;
        palEntry[3] = (i << 7) / 15;
        palEntry += 4;
    }
    TextureID = ps2GraphicsMan->AddTexture1((const char*)pix, (const char*)FontName, img->width, newHeight, 0, 11, 1,
                                            (const char*)pal, 0, 1, -1);
    if (pix != 0)
        cMemMan_free(pix);
    if (pal != 0)
        cMemMan_free(pal);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_vtextf);
#ifdef SKIP_ASM
extern char cFont_vtextf_buf[];
int vsprintf_view(char* buf, const char* fmt, void* ap) __asm__("vsprintf");
extern "C" void cFont_text(cFont* self, float x, float y, const char* str);

/**
 * Formats text into a shared static buffer (cFont_vtextf_buf) and draws it at a position.
 *
 * @param fmt  printf-style format (On Tour fmt)
 * @param ap  the format's arguments (On Tour va)
 * @param x  screen x
 * @param y  screen y
 */
void cFont::vtextf(float x, float y, const char* fmt, void* ap)
{
    vsprintf_view(cFont_vtextf_buf, fmt, ap);
    text(x, y, cFont_vtextf_buf);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_text);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors (ours has none): the text position (x, y, 0, 0).
struct t4VectorXYZW : t4Vector {
    t4VectorXYZW(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

static inline int fontGetTex(void* vs)
{
    cFont* s = (cFont*)vs;
    return s->TextureID;
}

/**
 * Draws a string with the font at a screen position, with a drop shadow when the font has a shadow offset.
 *
 * Binds the font texture (fontGetTex) and offsets the position by Offset * Scale. With a nonzero ShadowOffset it
 * first draws the text at the shadow offset in ShadowColor (+0x50), with the draw state's 5-bit field at bits 5-9
 * lowered by one, then restores it; the text itself is drawn in Color (+0x40). Both draws go through GrMan slot 80
 * with Scale and UVScale. Callers: cFont_vtextf (its buffer), the centred / right-aligned text helpers, cDebugFE.
 *
 * @param x  the screen x
 * @param y  the screen y
 * @param str  the text to draw (On Tour const char* str)
 */
void cFont::text(float x, float y, const char* str)
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] = fontGetTex(this);
    t4VectorXYZW pos(x + Offset.x * Scale.x,
                     y + Offset.y * Scale.y, 0.0f, 0.0f);
    if (ShadowOffset.x != 0.0f || ShadowOffset.y != 0.0f) {
        sDrawState* top = ps2GraphicsMan->m_pCurrentDrawState;
        int saved = (unsigned)(((int)top->m_bitGroups[2]) & 0x3E0) >> 5;
        int shadowLayer = saved - 1;
        if (shadowLayer < 0) shadowLayer = 0;
        top->m_bitGroups[2] = (((int)top->m_bitGroups[2]) & ~0x3E0) | ((shadowLayer << 5) & 0x3E0);
        ps2GraphicsMan->DrawString3D(*this, pos.x + ShadowOffset.x, pos.y + ShadowOffset.y, str,
                                     Scale.x, Scale.y, UVScale.x, UVScale.y,
                                     ShadowColor, pos.z);
        sDrawState* top2 = ps2GraphicsMan->m_pCurrentDrawState;
        top2->m_bitGroups[2] = (((int)top2->m_bitGroups[2]) & ~0x3E0) | (saved << 5);
    }
    ps2GraphicsMan->DrawString3D(*this, pos.x, pos.y, str, Scale.x, Scale.y, UVScale.x,
                                 UVScale.y, Color, pos.z);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_text1);
#ifdef SKIP_ASM
static inline int fontGetTex1E30(void* vs)
{
    cFont* s = (cFont*)vs;
    return s->TextureID;
}

/**
 * Draws a 16-bit (Unicode) string with the font at a screen position, with a drop shadow when the font has a shadow
 * offset.
 *
 * The Unicode counterpart of cFont_text: binds the font's TextureID as texture 0 of the current draw state and offsets
 * the position by Offset * Scale. With a nonzero ShadowOffset it first draws the text at the shadow offset in
 * ShadowColor, with the draw state's 5-bit field at bits 5-9 of word 2 lowered by one (not below 0), then restores that
 * field; the text itself is drawn in Color. Both draws go through graphics manager virtual slot 81 (cPS2GraphicsMan_DrawString3D1) with
 * Scale and UVScale.
 *
 * @param x  the screen x
 * @param y  the screen y
 * @param unicodeStr  the 0-terminated 16-bit string
 */
void cFont::text1(float x, float y, const unsigned short* unicodeStr)
{
    cPS2GraphicsMan* ps2GraphicsMan = cGraphicsMan_TheGraphicsMan;
    ps2GraphicsMan->m_pCurrentDrawState->m_textureState.m_texid[0] = fontGetTex1E30(this);
    t4VectorXYZW pos(x + Offset.x * Scale.x,
                     y + Offset.y * Scale.y, 0.0f, 0.0f);
    if (ShadowOffset.x != 0.0f || ShadowOffset.y != 0.0f) {
        sDrawState* top = ps2GraphicsMan->m_pCurrentDrawState;
        int saved = (unsigned)(((int)top->m_bitGroups[2]) & 0x3E0) >> 5;
        int shadowLayer = saved - 1;
        if (shadowLayer < 0) shadowLayer = 0;
        top->m_bitGroups[2] = (((int)top->m_bitGroups[2]) & ~0x3E0) | ((shadowLayer << 5) & 0x3E0);
        ps2GraphicsMan->DrawString3D1(*this, pos.x + ShadowOffset.x, pos.y + ShadowOffset.y,
                unicodeStr, Scale.x, Scale.y, UVScale.x, UVScale.y,
                ShadowColor, pos.z);
        sDrawState* top2 = ps2GraphicsMan->m_pCurrentDrawState;
        top2->m_bitGroups[2] = (((int)top2->m_bitGroups[2]) & ~0x3E0) | (saved << 5);
    }
    ps2GraphicsMan->DrawString3D1(*this, pos.x, pos.y, unicodeStr, Scale.x, Scale.y,
            UVScale.x, UVScale.y, Color, pos.z);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_textExtent);
#ifdef SKIP_ASM
static inline tGlyph* sFontRes1FB0_find(cFont* font, int c)
{
    if (c < font->FirstCode)
        return 0;
    if (c <= font->LastLinearCode)
        return (font->Glyphs) + c - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = font->Glyphs + mid;
        if (c == glyph->code)
            return glyph;
        if (c < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (font->MissingGlyph);
}

/**
 * Measures a string's bounding box in a font at the given scale, including the font's shadow offset.
 *
 * @param f_  the font
 * @param str  the string
 * @param r_  receives the bounding box (On Tour tRect* rect), or 0
 * @param mono  nonzero to measure each character by its advance rather than its glyph width (On Tour
 * addCharAdvanceOnEnd)
 * @param sx  horizontal scale
 * @param sy  vertical scale
 * @return the box's right edge
 */
float cFont::textExtent(const char* str, void* r_, int mono, float sx, float sy)
{
    cFont* font = this;
    tRect* rect = (tRect*)r_;
    tRect localRect;
    tRect* rc = rect ? rect : &localRect;
    rc->X = 0.0f;
    rc->Y = 0.0f;
    rc->W = 0.0f;
    rc->H = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    for (; *str; str++) {
        tGlyph* glyph = sFontRes1FB0_find(font, *(unsigned char*)str);
        if (glyph) {
            float adv = glyph->advance * sx;
            rc->X = MinOf(x + glyph->xoffset * sx, rc->X);
            rc->Y = MinOf(y + glyph->yoffset * sy, rc->Y);
            rc->H = MaxOf(y + (glyph->yoffset + glyph->height) * sy, rc->H);
            float nx;
            if (!mono) {
                rc->W = MaxOf(x + (glyph->xoffset + glyph->width) * sx, rc->W);
                nx = x + adv;
            } else {
                rc->W = MaxOf(x + adv, rc->W);
                nx = x + adv;
            }
            x = nx;
        }
    }
    rc->W = rc->W + rc->X;
    rc->H = rc->H + rc->Y;
    if (font->ShadowOffset.x < 0.0f) {
        rc->X = rc->X - font->ShadowOffset.x;
        rc->W = rc->W - font->ShadowOffset.x;
    } else {
        rc->W = rc->W + font->ShadowOffset.x;
    }
    if (font->ShadowOffset.y < 0.0f) {
        rc->Y = rc->Y - font->ShadowOffset.y;
        rc->H = rc->H - font->ShadowOffset.y;
    } else {
        rc->H = rc->H + font->ShadowOffset.y;
    }
    return rc->W;
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_textExtent1);
#ifdef SKIP_ASM
static inline tGlyph* sFontRes21F0_find(cFont* font, int c)
{
    if (c < font->FirstCode)
        return 0;
    if (c <= font->LastLinearCode)
        return (font->Glyphs) + c - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = font->Glyphs + mid;
        if (c == glyph->code)
            return glyph;
        if (c < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (font->MissingGlyph);
}

/**
 * Measures a 16-bit (Unicode) string: fills a bounding rectangle at the given scale and returns its right edge.
 *
 * The Unicode counterpart of cFont_textExtent. Looks up each character's glyph (linear range, binary search above
 * LastLinearCode, MissingGlyph when not found; codes below FirstCode are skipped) and grows the rectangle from the
 * glyph offsets and sizes times @p sx / @p sy; the right edge uses the glyph's width, or its advance when @p mono is
 * set. Then x0 is added to x1 and y0 to y1, and the ShadowOffset widens the rectangle on its side. Without @p r_ a
 * local rectangle is used.
 *
 * @param f_  the font (this)
 * @param unicodeText  the 0-terminated 16-bit string
 * @param r_  the rectangle (x0, y0, x1, y1) to fill, or null
 * @param mono  nonzero to measure each character by its advance instead of its glyph width
 * @param sx  the horizontal scale
 * @param sy  the vertical scale
 * @return the rectangle's x1 (the text width including the shadow)
 */
float cFont::textExtent1(const unsigned short* unicodeText, void* r_, int mono, float sx, float sy)
{
    cFont* font = this;
    tRect* outRect = (tRect*)r_;
    tRect localRect;
    tRect* rc = outRect ? outRect : &localRect;
    rc->X = 0.0f;
    rc->Y = 0.0f;
    rc->W = 0.0f;
    rc->H = 0.0f;
    float x = 0.0f;
    float y = 0.0f;
    for (; *unicodeText; unicodeText++) {
        tGlyph* glyph = sFontRes21F0_find(font, *unicodeText);
        if (glyph) {
            float adv = glyph->advance * sx;
            rc->X = MinOf(x + glyph->xoffset * sx, rc->X);
            rc->Y = MinOf(y + glyph->yoffset * sy, rc->Y);
            rc->H = MaxOf(y + (glyph->yoffset + glyph->height) * sy, rc->H);
            float nx;
            if (!mono) {
                rc->W = MaxOf(x + (glyph->xoffset + glyph->width) * sx, rc->W);
                nx = x + adv;
            } else {
                rc->W = MaxOf(x + adv, rc->W);
                nx = x + adv;
            }
            x = nx;
        }
    }
    rc->W = rc->W + rc->X;
    rc->H = rc->H + rc->Y;
    if (font->ShadowOffset.x < 0.0f) {
        rc->X = rc->X - font->ShadowOffset.x;
        rc->W = rc->W - font->ShadowOffset.x;
    } else {
        rc->W = rc->W + font->ShadowOffset.x;
    }
    if (font->ShadowOffset.y < 0.0f) {
        rc->Y = rc->Y - font->ShadowOffset.y;
        rc->H = rc->H - font->ShadowOffset.y;
    } else {
        rc->H = rc->H + font->ShadowOffset.y;
    }
    return rc->W;
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_textSmartLimit);
#ifdef SKIP_ASM
static inline tGlyph* sFontRes2430_find(cFont* font, int c)
{
    if (c < font->FirstCode)
        return 0;
    if (c <= font->LastLinearCode)
        return (font->Glyphs) + c - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = font->Glyphs + mid;
        if (c == glyph->code)
            return glyph;
        if (c < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (font->MissingGlyph);
}

/**
 * Copies as much of a string as fits in a width, breaking at a word boundary, and returns where the rest starts.
 *
 * The width is reduced by |ShadowOffset x| (not below 0). Characters are copied into @p dst while their measured width
 * (glyph extents times @p sx, with the previous glyph's trailing advance added) stays below @p width. When a space is
 * reached with the text already too wide, @p dst is cut after the last whole word and the spaces after it are skipped.
 * When the width runs out inside the first word, @p dst is cut before the current character. Copying also stops at
 * @p max - 1 characters; if the text still fits at that point the function returns 0 as if the whole string had been
 * copied (the rest is dropped).
 *
 * @param str  the 0-terminated source string
 * @param dst  the buffer for the part that fits (0-terminated)
 * @param max  the size of @p dst in characters
 * @param sx  the horizontal scale
 * @param width  the available width
 * @return the start of the remaining text, or 0 when everything copied fits
 */
char* cFont::textSmartLimit(const char* str, char* dst, int max, float sx, float width)
{
    cFont* font = this;
    width -= AbsF(font->ShadowOffset.x);
    if (width < 0.0f)
        width = 0.0f;
    const char* start = str;
    float w = 0.0f;
    float pend = w;
    int lastSpace = kNoBreakPoint;
    int n = 0;
    int k = 0;
    while (*str) {
        int sp = *str == ' ';
        if (sp) {
            if (width <= w) {
                dst[lastSpace + 1] = 0;
                const char* rest = start + lastSpace;
                do
                    rest++;
                while (*rest == ' ');
                return (char*)rest;
            }
            if (k > 0 && start[k - 1] != ' ')
                lastSpace = k - 1;
        }
        tGlyph* glyph = sFontRes2430_find(font, *(unsigned char*)str);
        if (glyph) {
            float right = (glyph->xoffset + glyph->width) * sx;
            w += pend + right;
            pend = glyph->advance * sx - right;
        }
        if (width <= w) {
            if (lastSpace == kNoBreakPoint) {
                dst[n] = 0;
                return (char*)str;
            }
        }
        dst[n] = *str;
        n++;
        k++;
        str++;
        if (n == max - 1)
            break;
    }
    if (width <= w) {
        dst[lastSpace + 1] = 0;
        const char* rest = start + lastSpace;
        do
            rest++;
        while (*rest == ' ');
        return (char*)rest;
    }
    dst[n] = 0;
    return 0;
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_textSmartLimit1);
#ifdef SKIP_ASM
static inline tGlyph* sFontRes2680_find(cFont* font, int c)
{
    if (c < font->FirstCode)
        return 0;
    if (c <= font->LastLinearCode)
        return (font->Glyphs) + c - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = font->Glyphs + mid;
        if (c == glyph->code)
            return glyph;
        if (c < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (font->MissingGlyph);
}

/**
 * Copies as much of a 16-bit (Unicode) string as fits in a width, breaking at a word boundary, and returns where the
 * rest starts.
 *
 * The Unicode counterpart of cFont_textSmartLimit, with the same rules: the width is reduced by |ShadowOffset x|, the text is
 * cut after the last whole word (skipping the spaces that follow) or inside the first word when no word fits, and
 * copying stops at @p max - 1 characters, in which case a text that still fits returns 0 and the rest is dropped.
 *
 * @param sx  the horizontal scale
 * @param width  the available width
 * @param str  the 0-terminated source string
 * @param dst  the buffer for the part that fits (0-terminated)
 * @param max  the size of @p dst in characters
 * @return the start of the remaining text, or 0 when everything copied fits
 */
unsigned short* cFont::textSmartLimit1(float sx, float width, const unsigned short* str, unsigned short* dst, int max)
{
    cFont* font = this;
    width -= AbsF(font->ShadowOffset.x);
    if (width < 0.0f)
        width = 0.0f;
    const unsigned short* start = str;
    float w = 0.0f;
    float pend = w;
    int lastSpace = kNoBreakPoint;
    int n = 0;
    int k = 0;
    while (*str) {
        int sp = *str == ' ';
        if (sp) {
            if (width <= w) {
                dst[lastSpace + 1] = 0;
                const unsigned short* rest = start + lastSpace;
                do
                    rest++;
                while (*rest == ' ');
                return (unsigned short*)rest;
            }
            if (k > 0 && start[k - 1] != ' ')
                lastSpace = k - 1;
        }
        tGlyph* glyph = sFontRes2680_find(font, *str);
        if (glyph) {
            float right = (glyph->xoffset + glyph->width) * sx;
            w += pend + right;
            pend = glyph->advance * sx - right;
        }
        if (width <= w) {
            if (lastSpace == kNoBreakPoint) {
                dst[n] = 0;
                return (unsigned short*)str;
            }
        }
        dst[n] = *str;
        n++;
        k++;
        str++;
        if (n == max - 1)
            break;
    }
    if (width <= w) {
        dst[lastSpace + 1] = 0;
        const unsigned short* rest = start + lastSpace;
        do
            rest++;
        while (*rest == ' ');
        return (unsigned short*)rest;
    }
    dst[n] = 0;
    return 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/font", cFont_centertext);
#ifdef SKIP_ASM
/**
 * Draws a string centred on x: measures it with cFont_textExtent at the font's Scale and draws it with cFont_text at x
 * minus half the width.
 *
 * @param x  the centre x
 * @param y  the screen y
 * @param str  the 0-terminated string
 */
void cFont::centertext(float x, float y, const char* str)
{
    float w = textExtent(str, 0, 0, Scale.x, Scale.y);
    text(x - w * 0.5f, y, str);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_centertext1);
#ifdef SKIP_ASM
/**
 * Draws a 16-bit (Unicode) string centred on x: measures it with cFont_textExtent1 at the font's Scale and draws it with
 * cFont_text1 at x minus half the width.
 *
 * @param str  the 0-terminated 16-bit string
 * @param x  the centre x
 * @param y  the screen y
 */
void cFont::centertext1(const unsigned short* str, float x, float y)
{
    float w = textExtent1(str, 0, 0, Scale.x, Scale.y);
    text1(x - w * 0.5f, y, str);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_vcentertextf);
#ifdef SKIP_ASM
extern "C" void cBXString_vprintf(void* str, const char* fmt, void* ap);


/**
 * Formats text and draws it centred on a position.
 *
 * @param fmt  printf-style format
 * @param ap  the format's arguments (On Tour va)
 * @param x  screen x of the centre
 * @param y  screen y
 */
void cFont::vcentertextf(float x, float y, const char* fmt, void* ap)
{
    cBXString txt;
    cBXString_vprintf(&txt, fmt, ap);
    centertext(x, y, txt.Str);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/font", cFont_righttext);
#ifdef SKIP_ASM
/**
 * Draws a string right-aligned at x: measures it with cFont_textExtent at the font's Scale and draws it with cFont_text
 * at x minus the width.
 *
 * @param str  the 0-terminated string
 * @param x  the right edge x
 * @param y  the screen y
 */
void cFont::righttext(const char* str, float x, float y)
{
    float w = textExtent(str, 0, 0, Scale.x, Scale.y);
    text(x - w, y, str);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_righttext1);
#ifdef SKIP_ASM
/**
 * Draws a 16-bit (Unicode) string right-aligned at x: measures it with cFont_textExtent1 at the font's Scale and draws it
 * with cFont_text1 at x minus the width.
 *
 * @param str  the 0-terminated 16-bit string
 * @param x  the right edge x
 * @param y  the screen y
 */
void cFont::righttext1(const unsigned short* str, float x, float y)
{
    float w = textExtent1(str, 0, 0, Scale.x, Scale.y);
    text1(x - w, y, str);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_vrighttextf);
#ifdef SKIP_ASM
/**
 * Formats text and draws it right-aligned to a position.
 *
 * @param fmt  printf-style format
 * @param ap  the format's arguments (On Tour va)
 * @param x  screen x of the right edge
 * @param y  screen y
 */
void cFont::vrighttextf(float x, float y, const char* fmt, void* ap)
{
    cBXString txt;
    cBXString_vprintf(&txt, fmt, ap);
    righttext(txt.Str, x, y);
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_charAdvance);
#ifdef SKIP_ASM
static inline tGlyph* findGlyph(cFont* font, int c)
{
    if (c < font->FirstCode)
        return 0;
    if (c <= font->LastLinearCode)
        return (font->Glyphs) + c - font->FirstCode;
    int lo = font->LastLinearCode - font->FirstCode;
    int hi = font->NumGlyphs;
    do {
        int mid = (lo + hi) >> 1;
        tGlyph* glyph = &(font->Glyphs)[mid];
        if (c == glyph->code)
            return glyph;
        if (c < glyph->code)
            hi = mid;
        else
            lo = mid + 1;
    } while (lo < hi);
    return (font->MissingGlyph);
}

/**
 * Returns the unscaled advance of a character's glyph, or 0 when the font has no glyph for it.
 *
 * Finds the glyph (codes below FirstCode have none; up to LastLinearCode it is indexed directly, above that a binary
 * search by code, falling back to MissingGlyph).
 *
 * @param charCode  the character
 * @return the glyph's advance, or 0.0
 */
float cFont::charAdvance(char charCode)
{
    tGlyph* glyph = findGlyph((this), charCode);
    if (glyph)
        return glyph->advance;
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("render/font", cFont_charAdvance1);
#ifdef SKIP_ASM
/**
 * Returns the unscaled advance of a 16-bit (Unicode) character's glyph, or 0 when the font has no glyph for it.
 *
 * The same glyph lookup as cFont_charAdvance (direct index up to LastLinearCode, binary search above, MissingGlyph as the
 * fallback, nothing below FirstCode).
 *
 * @param charCode  the character code
 * @return the glyph's advance, or 0.0
 */
float cFont::charAdvance1(unsigned short charCode)
{
    tGlyph* glyph = findGlyph((this), charCode);
    if (glyph)
        return glyph->advance;
    return 0.0f;
}
#endif
