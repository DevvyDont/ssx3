// Host graphics: gfx/versionlabel, the build's version always on screen (see versionlabel.h; round VS). Never
// compiled by the PS2 build.
#include <string.h>              // (no <stdlib.h> / <math.h>: glibc's sys/types.h clashes with include/common.h)

#include "pcgraphicsman.h"      // the game's declarations, as the host's renderer sees them (SKIP_ASM, HOST)
#include "versionlabel.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/ssxapp.h"
#include "render/font.h"
#include "ui/uifontinterface.h"
#pragma clang diagnostic pop

#include "gfxdraw.h"            // GfxGetEnv
#include "../plat/hostlog.h"

#ifdef _WIN32
#include <windows.h>
#include <d3d11.h>
#include "screenpanel.h"
#endif

namespace {

// The layout, in units of a 1080-high canvas (pc/ui's), from the picture's bottom-right corner (versionlabel.h)
const float kLine = 20.0f;              ///< the line's height (the font's MaxCharHeight scaled to it)
const float kRight = 12.0f;             ///< the text's right end from the picture's right edge
const float kBaseline = 9.0f;           ///< the baseline from the picture's bottom edge
const float kShadow = 1.5f;             ///< the shadow's offset, down and right
const int kMinLinePx = 12;              ///< the line's least height in pixels (a small window)
// The look: straight-alpha colours
const unsigned char kInk[4] = {255, 255, 255, 179};     ///< white, 70%
const unsigned char kShade[4] = {0, 14, 30, 140};        ///< pc/ui's shadow colour (#000e1e), 55%
// The spacing, in the font's pixels: the menu font is set tight for its size, the label is small
const int kTracking = 1;                ///< after every character
const int kPlusGap = 2;                 ///< more each side of a '+' (the font's is small: "f+l" ran together)

/** The line at the font's own size: coverage 0..255, published once (gReady). */
struct sMask {
    unsigned char* cov;
    int w, h;                           ///< pixels
    int line;                           ///< the font's line (MaxCharHeight)
    int baseline;                       ///< the baseline's row: the bottom of a capital
    int textRight;                      ///< the text's right end (the last glyph's ink or advance)
};
sMask gMask;
int gReady;                             ///< 1 once gMask is complete (release / acquire)
int gGaveUp;                            ///< the font could not be read: logged once, not retried

/** A font's atlas as the renderer decoded it at upload: its coverage (GS alpha 0..0x80 -> 0..255). */
struct sAtlas {
    int id;                             ///< the texture id (-1: free)
    int w, h;
    unsigned char* cov;
};
enum { kAtlases = 4 };                  ///< the boot loads two fonts (the front end's and the HUD's)
sAtlas gAtlas[kAtlases] = {{-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}, {-1, 0, 0, 0}};
int gAtlasNext;                         ///< the slot a new font takes when all are used

/** The glyph for @p code in @p f (the table holds a few hundred; a linear look), or 0. */
const tGlyph* Glyph(const cFont* f, int code)
{
    for (int i = 0; i < f->NumGlyphs; i++)
        if (f->Glyphs[i].code == code)
            return &f->Glyphs[i];
    return 0;
}

/**
 * Builds gMask from font @p f and its atlas @p a: every character of the label at the font's size, pen and offsets
 * as cPCGraphicsMan::drawString places them. @return 1 when built
 */
int BuildMask(const cFont* f, const sAtlas& a)
{
    const int tw = a.w, th = a.h;
    const char* text = HostBuildLabel();
    int minX = 0, maxX = 0, minY = 0, maxY = f->MaxCharHeight, pen = 0, missing = 0;
    for (const char* c = text; *c; c++) {
        const tGlyph* g = Glyph(f, (unsigned char)*c);
        if (!g) {
            missing++;
            continue;
        }
        pen += *c == '+' ? kPlusGap : 0;
        int x0 = pen + g->xoffset;
        minX = x0 < minX ? x0 : minX;
        maxX = x0 + g->width > maxX ? x0 + g->width : maxX;
        minY = g->yoffset < minY ? g->yoffset : minY;
        maxY = g->yoffset + g->height > maxY ? g->yoffset + g->height : maxY;
        pen += g->advance + kTracking + (*c == '+' ? kPlusGap : 0);
    }
    if (maxX <= minX || f->MaxCharHeight <= 0)
        return 0;
    int w = maxX - minX + 2, h = maxY - minY + 2;       // a pixel of border all round (the filters read past it)
    unsigned char* cov = new unsigned char[(size_t)w * h];
    memset(cov, 0, (size_t)w * h);
    pen = 0;
    for (const char* c = text; *c; c++) {
        const tGlyph* g = Glyph(f, (unsigned char)*c);
        if (!g)
            continue;
        pen += *c == '+' ? kPlusGap : 0;
        int ox = pen + g->xoffset - minX + 1, oy = g->yoffset - minY + 1;
        for (int y = 0; y < g->height; y++)
            for (int x = 0; x < g->width; x++) {
                int u = g->u + x, v = g->v + y;
                if (u < 0 || v < 0 || u >= tw || v >= th)
                    continue;
                unsigned char* d = &cov[(size_t)(oy + y) * w + ox + x];
                int sum = *d + a.cov[(size_t)v * tw + u];
                *d = (unsigned char)(sum > 255 ? 255 : sum);
            }
        pen += g->advance + kTracking + (*c == '+' ? kPlusGap : 0);
    }
    const tGlyph* cap = Glyph(f, 'A');
    gMask.cov = cov;
    gMask.w = w;
    gMask.h = h;
    gMask.line = f->MaxCharHeight;
    gMask.baseline = (cap ? cap->yoffset + cap->height : f->MaxCharHeight * 23 / 28) - minY + 1;
    gMask.textRight = maxX - minX + 1;
    HostLog("gfx", "version label: \"%s\" in the game's font \"%.31s\" (%d x %d px at its size, line %d%s)", text,
            f->FontName, w, h, f->MaxCharHeight, missing ? "; characters it lacks left out" : "");
    return 1;
}

/** The mask's coverage at (@p x, @p y) in its pixels, bilinear; 0 outside. */
float Sample(float x, float y)
{
    x -= 0.5f, y -= 0.5f;
    int x0 = (int)__builtin_floorf(x), y0 = (int)__builtin_floorf(y);
    float fx = x - (float)x0, fy = y - (float)y0, v = 0.0f;
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 2; i++) {
            int px = x0 + i, py = y0 + j;
            if (px < 0 || py < 0 || px >= gMask.w || py >= gMask.h)
                continue;
            v += gMask.cov[(size_t)py * gMask.w + px] * (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy);
        }
    return v / 255.0f;
}

/** The label drawn for one size: RGBA8, straight alpha, and where it goes. */
struct sPicture {
    unsigned char* px;
    int w, h;
    int linePx, shadowPx;               ///< what it was made for
    int version;                        ///< bumped when remade (the D3D11 upload)
};

/**
 * The label at @p linePx pixels a line with its shadow @p shadowPx pixels down and right, into @p p (kept while the
 * size stays): each pixel the mean of 4 x 4 bilinear samples of the mask (down- and upscaling alike).
 */
int MakePicture(sPicture* p, int linePx, int shadowPx)
{
    if (p->px && p->linePx == linePx && p->shadowPx == shadowPx)
        return 1;
    float s = (float)linePx / (float)gMask.line;
    int tw = (int)__builtin_ceilf((float)gMask.w * s), th = (int)__builtin_ceilf((float)gMask.h * s);
    int w = tw + shadowPx, h = th + shadowPx;
    float* cov = new float[(size_t)tw * th];
    unsigned char* px = new unsigned char[(size_t)w * h * 4];
    for (int y = 0; y < th; y++)
        for (int x = 0; x < tw; x++) {
            float a = 0.0f;
            for (int j = 0; j < 4; j++)
                for (int i = 0; i < 4; i++)
                    a += Sample(((float)x + (i + 0.5f) / 4.0f) / s, ((float)y + (j + 0.5f) / 4.0f) / s);
            cov[(size_t)y * tw + x] = a / 16.0f;
        }
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++) {
            float ink = x < tw && y < th ? cov[(size_t)y * tw + x] : 0.0f;
            int sx = x - shadowPx, sy = y - shadowPx;
            float shade = sx >= 0 && sy >= 0 ? cov[(size_t)sy * tw + sx] : 0.0f;
            float ai = ink * kInk[3] / 255.0f, as = shade * kShade[3] / 255.0f;
            float a = ai + as * (1.0f - ai);                // the ink over the shadow
            unsigned char* o = px + ((size_t)y * w + x) * 4;
            for (int k = 0; k < 3; k++)
                o[k] = (unsigned char)(a > 0.0f ? (kInk[k] * ai + kShade[k] * as * (1.0f - ai)) / a + 0.5f : 0.0f);
            o[3] = (unsigned char)(a * 255.0f + 0.5f);
        }
    delete[] cov;
    delete[] p->px;
    p->px = px;
    p->w = w;
    p->h = h;
    p->linePx = linePx;
    p->shadowPx = shadowPx;
    p->version++;
    return 1;
}

/**
 * The picture for a picture rectangle @p rect (left, top, width, height, pixels) and where its top-left goes
 * (@p x, @p y). @return 0 when there is nothing to draw (no font yet, or off)
 */
int Place(sPicture* p, const int rect[4], int* x, int* y)
{
    if (GfxVersionLabelMode() == kGfxVersionLabelOff || !__atomic_load_n(&gReady, __ATOMIC_ACQUIRE))
        return 0;
    if (rect[2] <= 0 || rect[3] <= 0)
        return 0;
    float unit = (float)rect[3] / 1080.0f;
    int linePx = (int)(kLine * unit + 0.5f);
    linePx = linePx < kMinLinePx ? kMinLinePx : linePx;
    int shadowPx = (int)(kShadow * unit + 0.5f);
    shadowPx = shadowPx < 1 ? 1 : shadowPx;
    if (!MakePicture(p, linePx, shadowPx))
        return 0;
    float s = (float)linePx / (float)gMask.line;
    *x = rect[0] + rect[2] - (int)(kRight * unit + 0.5f) - (int)((float)gMask.textRight * s + 0.5f);
    *y = rect[1] + rect[3] - (int)(kBaseline * unit + 0.5f) - (int)((float)gMask.baseline * s + 0.5f);
    return 1;
}

} // namespace

int GfxVersionLabelMode()
{
    static int sMode = -1;
    if (sMode < 0) {
        const char* e = GfxGetEnv("SSX3_VERSION_LABEL");
        sMode = !e || !*e ? kGfxVersionLabelScreen : !strcmp(e, "0") ? kGfxVersionLabelOff : kGfxVersionLabelDumps;
    }
    return sMode;
}

void GfxVersionLabelNoteTexture(int id, const char* name, const unsigned char* rgba, int width, int height)
{
    if (gReady || gGaveUp || !name || strncmp(name, "font:", 5) || !rgba || width <= 0 || height <= 0
        || GfxVersionLabelMode() == kGfxVersionLabelOff)
        return;
    int k = 0;
    while (k < kAtlases && gAtlas[k].id != id && gAtlas[k].id >= 0)
        k++;
    if (k == kAtlases)
        k = gAtlasNext++ % kAtlases;
    sAtlas& a = gAtlas[k];
    if (!a.cov || a.w != width || a.h != height) {
        delete[] a.cov;
        a.cov = new unsigned char[(size_t)width * height];
    }
    a.id = id, a.w = width, a.h = height;
    for (size_t i = 0; i < (size_t)width * height; i++) {
        int c = rgba[i * 4 + 3] * 2;                    // GS alpha: 0x80 is opaque
        a.cov[i] = (unsigned char)(c > 255 ? 255 : c);
    }
}

void GfxVersionLabelUpdate()
{
    if (gReady || gGaveUp || GfxVersionLabelMode() == kGfxVersionLabelOff)
        return;
    cUIFontInterface* fonts = SSXApp ? SSXApp->Fonts : 0;
    const cFont* f = fonts && fonts->mFontCount > 0 ? fonts->mFontEntry[0].mpFont : 0;
    if (!f || f->NumGlyphs <= 0 || !f->Glyphs)
        return;                             // not loaded yet: the boot's first frames
    int k = 0;
    while (k < kAtlases && (gAtlas[k].id != f->TextureID || !gAtlas[k].cov))
        k++;
    if (k == kAtlases)
        return;                             // its texture not uploaded yet
    if (!BuildMask(f, gAtlas[k])) {
        HostLog("gfx", "version label: the game's font (texture %d) has none of its characters: no label",
                f->TextureID);
        gGaveUp = 1;
    } else {
        __atomic_store_n(&gReady, 1, __ATOMIC_RELEASE);
    }
    for (k = 0; k < kAtlases; k++) {        // built (or given up): the atlases are not needed again
        delete[] gAtlas[k].cov;
        gAtlas[k].cov = 0, gAtlas[k].id = -1;
    }
}

void GfxVersionLabelDrawRgba(unsigned char* rgba, int width, int height, int pitch)
{
    static sPicture sPic;
    const int rect[4] = {0, 0, width, height};
    int x, y;
    if (GfxVersionLabelMode() != kGfxVersionLabelDumps || !Place(&sPic, rect, &x, &y))
        return;
    for (int j = 0; j < sPic.h; j++) {
        if (y + j < 0 || y + j >= height)
            continue;
        for (int i = 0; i < sPic.w; i++) {
            const unsigned char* s = sPic.px + ((size_t)j * sPic.w + i) * 4;
            if (x + i < 0 || x + i >= width || !s[3])
                continue;
            unsigned char* d = rgba + (size_t)(y + j) * pitch + (size_t)(x + i) * 4;
            for (int k = 0; k < 3; k++)
                d[k] = (unsigned char)((s[k] * s[3] + d[k] * (255 - s[3]) + 127) / 255);
        }
    }
}

#ifdef _WIN32
void GfxVersionLabelDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                              int width, int height, const int rect[4])
{
    static sPicture sPic;
    static cGfxScreenPanel sPanel("version label");
    static int sUploaded = -1;
    int x, y;
    if (!Place(&sPic, rect, &x, &y))
        return;
    // inside the target (a picture rectangle is): the panel draws pixel for pixel from its top-left
    x = x + sPic.w > width ? width - sPic.w : x;
    y = y + sPic.h > height ? height - sPic.h : y;
    if (x < 0 || y < 0)
        return;
    if (sPanel.draw(device, context, target, sPic.px, sPic.w, sPic.h, sUploaded != sPic.version, x, y))
        sUploaded = sPic.version;
}
#endif
