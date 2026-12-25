// pc/ui/uitext.cpp: pc/ui's text, drawn by the game's own text path (round H8; docs/online/HUB.md section 29). Host
// build only.
//
// pc/ui has no font of its own. Every string it shows goes through the front end's font and code:
//   - the font: SSXApp->Fonts' entry 0, FEFONT.SFN as cSSXApp::initload loads it (cFont::linkFont's glyph table,
//     cFont::downloadTexture's texture): the cFont every front-end text widget draws with;
//   - the drawing: cFont::text, set up as cUIText::render2D sets up a widget's line (Scale, Color, and the widget's
//     drop shadow: kDefaultShadowOffset in the shadow colour); the renderer makes the front end's glyph sprites of it
//     (cPCGraphicsMan::DrawString3D: its glyph lookup, metrics, UVs and colour) in the frame's list;
//   - those draws are moved out of the frame's list into pc/ui's (GfxUiTextTake) as a run in pc/ui's order (a
//     kGfxUiText quad), and each back end draws a run with its own 2D drawing between pc/ui's shapes (host/gfx/uipass.h
//     tGfxUiTextDraw: the front-end text's shader, the font's texture as the back end holds it, its sampler and blend);
//   - widths: cFont::textExtent, as cUIText measures a line.
// Sizes: a pc/ui text size is its line's height in canvas units (1080 high): the font's line, kLine source pixels,
// is that many units. Canvas -> the front end's 2D layout units: x * 640 / 1440 and y * 480 / 1080 (its 640 x 480
// layout, which the 2D viewport's screen matrix puts on the 448 lines: glyphs keep the sheet's shape, as the front
// end's do), with the layout's left edge at the canvas's.
// Styles: kPcUiShadow is the front end's drop shadow (cUIText's: cFont's shadow at kDefaultShadowOffset; the colour,
// a widget's data there, is pc/ui's own shadow colour, kShadow); kPcUiBold has no game equivalent (the font has one
// weight): the regular weight is drawn. Colours: pc/ui's are the shown values (Argb). A character the font lacks is
// left out (logged once).
// Round OL4 (docs/online/HUB.md section 32): every draw sets up the front end's 2D itself (Scope2D:
// cUIEngine::render2D's draw state, view and 640 x 480 orthographic viewport), so the text draws in any state. The
// hub's pages draw inside a UI engine's render2D and had it; the loading screen (game_load_2d replaces
// cUIEngine::render2D) did not, and its glyphs went through whatever view the game had left: no text at all on the
// user's loading screen. Each draw is checked (Check): a string with glyphs that makes no draw, a draw without the
// font's texture or one a back end skips, or glyphs far from where they were asked for, is logged as "[ui] text: NOT
// DRAWN" (the gates fail on it).
#define SKIP_ASM 1
#define HOST 1

#include <stdlib.h>
#include <string.h>

#include "main/ssxapp.h"
#include "render/2drender.h"
#include "render/font.h"
#include "render/graphicsman.h"
#include "ui/uifontinterface.h"

#include "ui.h"
#include "uiint.h"
#include "../../host/gfx/gfxdraw.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/hostlog.h"

extern t2Vector kDefaultShadowOffset;   // ui/uivector: the text widgets' drop shadow offset, (2, 2)
extern cGraphicsMan* sUiGrMan __asm__("GrMan");                                    // the game's renderer
extern sDrawState sUiDefaultDrawState __asm__("sDrawState_s_defaultDrawState");    // cUIEngine::render2D's base
extern t4Matrix sUiIdentity __asm__("t4mat_Identity");

namespace {

const float kLine = 28.0f;                  ///< the menu font's line, source pixels (its baseline at 23)
const float kGsX = 640.0f / 1440.0f;        ///< canvas units -> GS units of the front end's 4:3 layout, x
const float kGsY = 480.0f / 1080.0f;        ///< ... y: the 2D layout is 480 high (the screen matrix: 448 lines)
const unsigned int kShadow = 0x8C1E0E00u;   ///< the drop shadow: pc/ui's (#000e1e, 55% of the text's alpha)

sGfxUiText gText;                           ///< this frame's text: the game's draws of it
const cFont* gHasFont;                      ///< the font gHas was made for
unsigned char gHas[256];                    ///< 1: the font has a glyph for the code
unsigned char gWarned[256];                 ///< 1: its lack was logged
int gFaults;                                ///< round OL4: strings Check found not drawn (PcUiTextFaults)
unsigned int gFaultLogged;                  ///< the fault kinds logged (one line each)

/**
 * Round OL4: cUIEngine::render2D's 2D set-up around one draw: the draw state pushed and reset to the default with the
 * UI's bits (word 0: clamp 3; word 1: blend mode 5, AREF 20, alpha test off, Z mask on, Z test 2: the words
 * StateFromDrawState reads, host/gfx/pcgraphicsman.cpp), the view (identity) and the viewport (0, 0, 640 x 480,
 * orthographic) pushed and set; all popped after. Nested inside a UI engine's own render2D it sets the same.
 */
struct Scope2D {
    cGraphicsMan* gm;
    explicit Scope2D(cGraphicsMan* g) : gm(g)
    {
        if (!gm)
            return;
        sDrawState*& top = gm->m_pCurrentDrawState;
        top[1] = top[0];
        top++;
        *top = sUiDefaultDrawState;
        gm->PushView();
        gm->PushViewport();
        gm->SetViewportOrthographic(0.0f, 0.0f, 640.0f, 480.0f, -1.0f, 1.0f, 0, 1);
        gm->SetView1(sUiIdentity);
        top->m_bitGroups[1] = (top->m_bitGroups[1] & ~(0x1Fu << 2 | 0xFFu << 12 | 3u << 20 | 1u << 22 | 3u << 23))
                              | 5u << 2 | 20u << 12 | 1u << 22 | 2u << 23;
        top->m_bitGroups[0] = (top->m_bitGroups[0] & ~(3u << 2)) | 3u << 2;
    }
    ~Scope2D()
    {
        if (!gm)
            return;
        gm->PopViewport();
        gm->PopView();
        gm->m_pCurrentDrawState--;
    }
};

/** The front end's menu font (FEFONT.SFN), or 0 before the game loaded it. */
cFont* Font()
{
    cUIFontInterface* fonts = SSXApp ? SSXApp->Fonts : 0;
    cFont* f = fonts && fonts->mFontCount > 0 ? fonts->mFontEntry[0].mpFont : 0;
    if (f && f != gHasFont) {
        memset(gHas, 0, sizeof gHas);
        for (int i = 0; i < f->NumGlyphs; i++)
            if (f->Glyphs[i].code < 256)
                gHas[f->Glyphs[i].code] = 1;
        gHasFont = f;
        HostLog("ui", "text: the game's font \"%.31s\" (%d glyphs, line %d, offset %g %g, base scale %g %g, "
                "texture %d)", f->FontName, f->NumGlyphs, f->MaxCharHeight, f->Offset.x, f->Offset.y,
                f->BaseScale.x, f->BaseScale.y, f->TextureID);
    }
    return f;
}

/** @p text into @p out (at most @p size bytes) without the characters the font lacks. */
void Filter(const char* text, char* out, int size)
{
    int n = 0;
    for (const unsigned char* c = (const unsigned char*)text; *c && n < size - 1; c++) {
        if (gHas[*c]) {
            out[n++] = (char)*c;
        } else if (!gWarned[*c]) {
            gWarned[*c] = 1;
            HostLog("ui", "text: the game's font has no character 0x%02x (left out)", *c);
        }
    }
    out[n] = 0;
}

/** The font's state a draw or a measure changes, put back after it (the widgets set it for every line they draw). */
struct sSaved {
    t2Vector scale, shadowOffset;
    tARGB colour, shadowColour;
    explicit sSaved(const cFont* f)
        : scale(f->Scale), shadowOffset(f->ShadowOffset), colour(f->Color), shadowColour(f->ShadowColor)
    {
    }
    void restore(cFont* f) const
    {
        f->Scale = scale, f->ShadowOffset = shadowOffset, f->Color = colour, f->ShadowColor = shadowColour;
    }
};

/**
 * pc/ui's colour (0xAABBGGRR) as the cFont colour that shows it: the renderer packs R, G, B * 204 and A * 128 (the
 * front end's 1.0 shows as 204, the palette its widgets' colours were picked in), so R, G, B are c / 204 (packed back
 * to c) and A is a / 255 (packed to the GS's 0 .. 128).
 */
tARGB Argb(unsigned int c)
{
    tARGB a;
    a.R = ((c & 0xFF) + 0.25f) / 204.0f;
    a.G = (((c >> 8) & 0xFF) + 0.25f) / 204.0f;
    a.B = (((c >> 16) & 0xFF) + 0.25f) / 204.0f;
    a.A = (c >> 24) / 255.0f;
    return a;
}

/** The width of @p text (filtered) at GS scale @p s, canvas units: cFont::textExtent, as cUIText measures a line. */
float Extent(cFont* f, const char* text, float s)
{
    if (!*text)
        return 0.0f;
    sSaved saved(f);
    f->ShadowOffset.x = f->ShadowOffset.y = 0.0f;   // the shadow widens the box: not part of the text's width
    tRect r;
    memset(&r, 0, sizeof r);
    f->textExtent(text, &r, 0, s, s);
    saved.restore(f);
    return r.W / kGsX;
}

/**
 * Round OL4: whether the game drew pc/ui's string @p text (@p n of its draws from index @p first of gText) where a
 * back end shows it: some draw for a string with glyphs; each draw the font's texture @p tex, the frame's own (no
 * pass, record or target), every channel written; its first glyph within half a line of the anchor asked for (@p x,
 * @p y, canvas units; the clip space of ToClip: the 640 x 448 screen, the 480-line layout on its 448 lines, x from
 * the layout's left edge). A fault is counted and logged once a kind.
 */
void Check(const char* text, int first, int n, int tex, float x, float y, float size)
{
    const char* why = 0;
    unsigned int kind = 0;
    float cx = 0.0f, cy = 0.0f;
    if (n <= 0) {
        why = "no draw made", kind = 1;
    } else {
        for (int i = first; i < first + n && !why; i++) {
            const sGfxDraw& d = gText.mDraws[i];
            if (d.mState.mTexture != tex)
                why = "not the font's texture", kind = 2;
            else if (d.mPass >= 0 || d.mRecord >= 0 || d.mTarget >= 0)
                why = "a draw the back ends skip", kind = 4;
            else if (d.mState.mWriteMask)
                why = "a draw that writes no colour", kind = 8;
        }
        const sGfxVertex* v = gText.mVertices + gText.mDraws[first].mFirstVertex;
        float ex = x * kGsX / 320.0f - 1.0f, ey = 1.0f - y * kGsY * (448.0f / 480.0f) / 224.0f;
        float tol = 0.5f * (size * 2.0f) * kGsY * (448.0f / 480.0f) / 224.0f + 0.05f;
        cx = v->mX, cy = v->mY;
        if (!why && (!(cx > ex - tol && cx < ex + tol) || !(cy > ey - tol - 0.1f && cy < ey + tol)))
            why = "drawn away from its place", kind = 16;
    }
    if (!why)
        return;
    gFaults++;
    if (gFaultLogged & kind)
        return;
    gFaultLogged |= kind;
    HostLog("ui", "text: NOT DRAWN (%s): \"%.40s\" at %.0f, %.0f (first corner %.3f, %.3f), texture %d, %d draws",
            why, text, x, y, cx, cy, tex, n);
}

} // namespace

int PcUiTextFaults(void)
{
    return gFaults;
}

void PcUiTextBegin(void)
{
    gText.mNumDraws = gText.mNumVertices = 0;
}

const sGfxUiText* PcUiTextEnd(float opacity)
{
    if (opacity < 1.0f)
        for (int i = 0; i < gText.mNumVertices; i++)
            gText.mVertices[i].mA = (unsigned char)(gText.mVertices[i].mA * (opacity < 0.0f ? 0.0f : opacity) + 0.5f);
    return &gText;
}

int PcUiTextVertices(void)
{
    return gText.mNumVertices;
}

void PcUiTextFadeFrom(int first, float alpha)
{
    float a = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
    for (int i = first < 0 ? 0 : first; i < gText.mNumVertices; i++)
        gText.mVertices[i].mA = (unsigned char)(gText.mVertices[i].mA * a + 0.5f);
}

float PcUiTextWidth(float size, const char* text)
{
    cFont* f = text && *text ? Font() : 0;
    if (!f)
        return 0.0f;
    char buf[512];
    Filter(text, buf, sizeof buf);
    return Extent(f, buf, size * kGsY / kLine);
}

float PcUiText(float x, float y, float size, unsigned int colour, const char* text, int flags)
{
    cFont* f = text && *text ? Font() : 0;
    if (!f)
        return 0.0f;
    char buf[512];
    Filter(text, buf, sizeof buf);
    const float s = size * kGsY / kLine;            // GS units a source pixel (cFont::Scale)
    const float w = Extent(f, buf, s);
    int align = flags & 3;
    if (align == kPcUiAlignCentre)
        x -= 0.5f * w;
    else if (align == kPcUiAlignRight)
        x -= w;
    int mark[2];
    if (!*buf || !GfxUiTextMark(mark))
        return w;
    sSaved saved(f);
    f->Scale.x = f->Scale.y = s;
    f->Color = Argb(colour);
    if (flags & kPcUiShadow) {                      // cUIText's shadow: the default offset, in pc/ui's colour
        f->ShadowOffset = kDefaultShadowOffset;
        f->ShadowColor = Argb(PcUiAlpha(kShadow, (colour >> 24) / 255.0f));
    } else {
        f->ShadowOffset.x = f->ShadowOffset.y = 0.0f;
    }
    {
        // round OL4: the front end's 2D whatever the caller's state (SSX3_UI_TEXT_SCOPE=0, a test: without it)
        static const int kScope = !getenv("SSX3_UI_TEXT_SCOPE") || atoi(getenv("SSX3_UI_TEXT_SCOPE")) != 0;
        Scope2D scope(kScope ? sUiGrMan : 0);
        f->text(x * kGsX, y * kGsY, buf);
    }
    saved.restore(f);
    int first = gText.mNumDraws, n = GfxUiTextTake(mark, &gText);
    Check(buf, first, n, f->TextureID, x, y, size);
    if (n <= 0)
        return w;
    sGfxUiQuad* last = PcUiQuadLast();              // a run straight after the last one joins it
    if (last && (last->shape & kGfxUiKindMask) == kGfxUiText && last->fill + last->fill2 == (unsigned int)first) {
        last->fill2 += (unsigned int)n;
        last->x0 = x < last->x0 ? x : last->x0, last->y0 = y < last->y0 ? y : last->y0;
        last->x1 = x + w > last->x1 ? x + w : last->x1, last->y1 = y + size > last->y1 ? y + size : last->y1;
    } else if (sGfxUiQuad* q = PcUiQuadNew(kGfxUiText)) {
        q->fill = (unsigned int)first, q->fill2 = (unsigned int)n;
        q->x0 = x, q->y0 = y, q->x1 = x + w, q->y1 = y + size;
    }
    return w;
}

namespace {

/** PcUiTextWrap's lines: drawn when @p draw. @return the height */
float Wrap(float x, float y, float width, float size, unsigned int colour, const char* text, int flags, bool draw)
{
    char line[256];
    float lh = size * 1.15f, top = y;
    const char* p = text;
    while (p && *p) {
        int n = 0, cut = 0;
        while (p[n] && p[n] != '\n' && n < (int)sizeof line - 1) {
            memcpy(line, p, n + 1);
            line[n + 1] = 0;
            if (PcUiTextWidth(size, line) > width && cut > 0)
                break;
            if (p[n] == ' ')
                cut = n;
            n++;
        }
        int take = p[n] && p[n] != '\n' && cut > 0 ? cut : n;
        memcpy(line, p, take);
        line[take] = 0;
        if (draw)
            PcUiText(x, y, size, colour, line, flags);
        y += lh;
        p += take;
        while (*p == ' ' || *p == '\n')
            p++;
    }
    return y - top;
}

} // namespace

float PcUiTextWrap(float x, float y, float width, float size, unsigned int colour, const char* text, int flags)
{
    return Wrap(x, y, width, size, colour, text, flags, true);
}

float PcUiTextHeight(float width, float size, const char* text)
{
    return Wrap(0.0f, 0.0f, width, size, 0, text, 0, false);
}
