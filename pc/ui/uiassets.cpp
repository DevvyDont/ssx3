// pc/ui/uiassets.cpp: the game's assets pc/ui draws with (round UX2; pc/ui/ui.h). Host build only.
//
// Read from the user's disc when the first pc/ui screen opens (plat/cdvd's PlatCdReadPath), never shipped:
//   - the menu font, DATA/FONTS/FEFONT.SFN (FNTS: a glyph table and a PAL4 glyph sheet, cFont::linkFont's layout;
//     TEXTURES.md section 7: the game draws index i at alpha i / 15). Each glyph becomes a signed distance field at
//     twice the sheet's resolution (the sheet's coverage bilinearly sampled at 4x, thresholded at one half, the
//     8-neighbour sequential Euclidean distance transform both ways, averaged down to 2x), so text scales to any
//     size and can be emboldened or outlined. kPcUiFontSpread source pixels map onto the field's alpha. Round H7:
//     within a source pixel of the edge the field is the coverage itself, and the pass ramps the edge over at least
//     a source pixel (gfx/uipass), so large text has the soft edge of the game's own (the sheet drawn bilinear)
//     instead of the sheet's pixel stairs drawn sharp.
//   - the button page, shape "helpbutton_ps2" of DATA/UI/FE_1.SSH (PAL8 256 x 256; gfx/prompts' element rects), the
//     PlayStation prompts;
//   - on Windows, the port's icon atlas of the family in use (pc/assets/prompts, gfx/prompts: Xbox, PS4, PS5, Switch;
//     round H7: the keyboard's keys too, each halved into one of 16 slots when first asked for), halved: pc/ui
//     draws the pictures the game's own prompts draw (cPCGraphicsMan::promptStrip).
//   - round UX4: the pictures the lobby, Match found and the loading screen show: the ten riders' portraits
//     (CHARPIC.BIG's `<rider>_small_flat`, PAL8 256 x 128, the shape the game's Multi Play load screen uses) and the
//     course pictures (COURSPIC.BIG's `<location code>.ssh`, PAL8 256 x 256), read when first asked for.
// All of it lives in one RGBA8 page (host/gfx/uipass.h's atlas, 1024 x 2048): the font from the top, the button page at
// (0, 512), a pad family's icons at (512, 512); the portraits from row 1024 (four a row), the course pictures in eight
// 256 x 256 slots from row 1408 (the least recently used one makes room).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "ui.h"
#include "../../host/gfx/prompts.h"
#include "../../host/gfx/texdecode.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"

typedef char tPcUiSpreadsAgree[kPcUiFontSpread == kGfxUiGlyphSpread ? 1 : -1];   // the field and the pass's ramp

namespace {

enum {
    kAtlas = kGfxUiAtlasSize,
    kAtlasH = kGfxUiAtlasHeight,
    kPortraitY = 1024, kPortraitW = 256, kPortraitH = 128,  ///< the riders' portraits: four a row
    kCourseY = 1408, kCourseSize = 256, kCourseSlots = 8,   ///< the course pictures' slots: four a row, two rows
    kFontPad = 3,               ///< source pixels of field around each glyph (kPcUiFontSpread / 2)
    kFontTop = 512,             ///< the font's part of the page (rows 0 .. kFontTop - 1)
    kPageX = 0, kPageY = 512,   ///< the button page
    kFamilyX = 512, kFamilyY = 512, kFamilySize = 256,
    kMaxCode = 0x2200
};

unsigned char* gPixels;         // the atlas page
int gVersion;
int gState;                     // 0 not tried, 1 ready, -1 failed
PcUiGlyphInfo gGlyph[256];      // Latin-1
int gHaveGlyph[256];
int gFamilyLoaded = -1;         // the pad family whose icons were tried at (512, 512)
int gFamilyOk;                  // 1: they are there

unsigned int Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
}

/** The whole disc file @p path (malloc'd; free it), its size in @p size. */
unsigned char* ReadFile(const char* path, unsigned int* size)
{
    unsigned int n = 0;
    if (PlatCdReadPath(path, 0, 0, 0, &n) < 0 || n == 0)
        return 0;
    unsigned char* buf = (unsigned char*)malloc(n);
    if (buf && PlatCdReadPath(path, 0, buf, n, 0) != (long)n) {
        free(buf);
        buf = 0;
    }
    *size = n;
    return buf;
}

/** A cell of the 8SSEDT: the offset to the nearest seed. */
struct Cell {
    int dx, dy;
};

inline int Dist2(const Cell& c)
{
    return c.dx * c.dx + c.dy * c.dy;
}

inline void Compare(Cell* g, int w, int h, int x, int y, int ox, int oy)
{
    int nx = x + ox, ny = y + oy;
    if (nx < 0 || ny < 0 || nx >= w || ny >= h)
        return;
    Cell o = g[ny * w + nx];
    o.dx += ox, o.dy += oy;
    if (Dist2(o) < Dist2(g[y * w + x]))
        g[y * w + x] = o;
}

/** The 8-neighbour sequential Euclidean distance transform: each cell's offset to the nearest seed (offset 0). */
void Edt(Cell* g, int w, int h)
{
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            Compare(g, w, h, x, y, -1, 0), Compare(g, w, h, x, y, 0, -1);
            Compare(g, w, h, x, y, -1, -1), Compare(g, w, h, x, y, 1, -1);
        }
        for (int x = w - 1; x >= 0; x--)
            Compare(g, w, h, x, y, 1, 0);
    }
    for (int y = h - 1; y >= 0; y--) {
        for (int x = w - 1; x >= 0; x--) {
            Compare(g, w, h, x, y, 1, 0), Compare(g, w, h, x, y, 0, 1);
            Compare(g, w, h, x, y, -1, 1), Compare(g, w, h, x, y, 1, 1);
        }
        for (int x = 0; x < w; x++)
            Compare(g, w, h, x, y, -1, 0);
    }
}

/**
 * Glyph (@p gx, @p gy, @p gw x @p gh on the sheet @p cover, @p sw x @p sh coverages 0 .. 1) as a distance field
 * into the atlas at (@p ax, @p ay): (gw + 2 pad) x (gh + 2 pad) source pixels at 2 texels each.
 */
void GlyphField(const float* cover, int sw, int sh, int gx, int gy, int gw, int gh, int ax, int ay)
{
    const int w4 = 4 * (gw + 2 * kFontPad), h4 = 4 * (gh + 2 * kFontPad);
    const Cell kFar = {4000, 4000}, kSeed = {0, 0};
    Cell* in = new Cell[w4 * h4];
    Cell* out = new Cell[w4 * h4];
    unsigned char* inside = new unsigned char[w4 * h4];
    float* cov = new float[w4 * h4];
    for (int y = 0; y < h4; y++)
        for (int x = 0; x < w4; x++) {
            float sx = gx - kFontPad + (x + 0.5f) / 4.0f - 0.5f, sy = gy - kFontPad + (y + 0.5f) / 4.0f - 0.5f;
            int x0 = (int)(sx + 1.0f) - 1, y0 = (int)(sy + 1.0f) - 1;
            float fx = sx - x0, fy = sy - y0, v = 0.0f;
            for (int k = 0; k < 4; k++) {
                int px = x0 + (k & 1), py = y0 + (k >> 1);
                // only the glyph's own box (its neighbours on the sheet are not part of it)
                bool own = px >= gx && py >= gy && px < gx + gw && py < gy + gh && px < sw && py < sh;
                float c = own ? cover[py * sw + px] : 0.0f;
                v += c * ((k & 1) ? fx : 1.0f - fx) * ((k >> 1) ? fy : 1.0f - fy);
            }
            int i = y * w4 + x;
            cov[i] = v;
            inside[i] = v >= 0.5f;
            in[i] = inside[i] ? kSeed : kFar;       // to the nearest inside sample
            out[i] = inside[i] ? kFar : kSeed;      // to the nearest outside sample
        }
    Edt(in, w4, h4);
    Edt(out, w4, h4);
    for (int y = 0; y < h4 / 2; y++)
        for (int x = 0; x < w4 / 2; x++) {
            float d = 0.0f;                         // signed (positive outside), 4x texels
            for (int k = 0; k < 4; k++) {
                int i = (2 * y + (k >> 1)) * w4 + 2 * x + (k & 1);
                float a = __builtin_sqrtf((float)Dist2(in[i])), b = __builtin_sqrtf((float)Dist2(out[i]));
                float e = inside[i] ? 0.5f - b : a - 0.5f;  // to the half-coverage line, 4x texels
                // round H7: within a source pixel of the edge the coverage itself (0.5 - v source pixels, the way the
                // game's bilinear text fades) takes over from the transform's distance, which follows the sheet's
                // pixel stairs: so a ramp one source pixel wide shows the game's own edge
                float t = __builtin_fabsf(e) / 4.0f;
                if (t < 1.0f && cov[i] > 0.0f && cov[i] < 1.0f)
                    e = (4.0f * (0.5f - cov[i])) * (1.0f - t) + e * t;
                d += e;
            }
            float src = d / 4.0f / 4.0f;            // the mean, in source pixels
            float alpha = 0.5f - src / kPcUiFontSpread;
            alpha = alpha < 0.0f ? 0.0f : alpha > 1.0f ? 1.0f : alpha;
            unsigned char* p = gPixels + ((size_t)(ay + y) * kAtlas + ax + x) * 4;
            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(alpha * 255.0f + 0.5f);
        }
    delete[] in;
    delete[] out;
    delete[] inside;
    delete[] cov;
}

/** FEFONT.SFN into the atlas's top. @return 1 */
int LoadFont()
{
    unsigned int size = 0;
    unsigned char* d = ReadFile("DATA/FONTS/FEFONT.SFN", &size);
    if (!d || size < 0x24 || memcmp(d, "FNTS", 4)) {
        HostLog("ui", "FEFONT.SFN: %s", d ? "not a font" : "not found on the disc");
        free(d);
        return 0;
    }
    int count = (short)(d[0xA] | (d[0xB] << 8));
    unsigned int table = Le32(d + 0x14), sheet = Le32(d + 0x1C);
    int sw = sheet + 16 <= size ? d[sheet + 4] | (d[sheet + 5] << 8) : 0;
    int sh = sheet + 16 <= size ? d[sheet + 6] | (d[sheet + 7] << 8) : 0;
    if ((d[sheet] & 0x7F) != 1 || sw <= 0 || sh <= 0 || sheet + 16 + (unsigned)(sw * sh / 2) > size
        || table + 12u * count > size) {
        HostLog("ui", "FEFONT.SFN: an unexpected glyph sheet (type %d, %d x %d)", d[sheet], sw, sh);
        free(d);
        return 0;
    }
    float* cover = new float[sw * sh];
    const unsigned char* px = d + sheet + 16;
    for (int i = 0; i < sw * sh; i++)
        cover[i] = ((i & 1) ? px[i >> 1] >> 4 : px[i >> 1] & 15) / 15.0f;     // low nibble first (PSMT4)
    int x = 0, y = 0, rowH = 0, made = 0;
    for (int g = 0; g < count; g++) {
        const unsigned char* e = d + table + 12 * g;
        int code = e[0] | (e[1] << 8), w = e[2], h = e[3], u = e[4] | (e[5] << 8), v = e[6] | (e[7] << 8);
        int advance = (signed char)e[8], xo = (signed char)e[9], yo = (signed char)e[10];
        if (code >= 256 || h > 64)
            continue;                               // Latin-1 only (the disc's English)
        int cw = 2 * (w + 2 * kFontPad), ch = 2 * (h + 2 * kFontPad);
        if (x + cw > kAtlas)
            x = 0, y += rowH + 1, rowH = 0;
        if (y + ch > kFontTop)
            break;
        if (w > 0 && h > 0)
            GlyphField(cover, sw, sh, u, v, w, h, x, y);
        PcUiGlyphInfo& gi = gGlyph[code];
        gi.x = (float)(xo - kFontPad), gi.y = (float)(yo - kFontPad);
        gi.w = (float)(w + 2 * kFontPad), gi.h = (float)(h + 2 * kFontPad);
        gi.advance = (float)advance;
        gi.ink = w > 0 && h > 0 && code != ' ' && code != 0xA0;
        gi.u0 = (float)x / kAtlas, gi.v0 = (float)y / kAtlasH;
        gi.u1 = (float)(x + cw) / kAtlas, gi.v1 = (float)(y + ch) / kAtlasH;
        gHaveGlyph[code] = w > 0 && h > 0 ? 1 : 2;  // 2: a space (advance only)
        x += cw + 1, rowH = ch > rowH ? ch : rowH, made++;
    }
    if (gHaveGlyph[' '] && !gHaveGlyph[0xA0])
        gGlyph[0xA0] = gGlyph[' '], gHaveGlyph[0xA0] = 2;
    delete[] cover;
    free(d);
    HostLog("ui", "FEFONT.SFN: %d glyphs as a distance field (%d rows of the atlas)", made, y + rowH);
    return made > 0;
}

/**
 * Decodes shape record @p rec (its header and the blocks after it) into the atlas at (@p ax, @p ay) when it is at most
 * @p maxW x @p maxH; its size in @p w, @p h (may be 0). @return 1 when it was put there
 */
int PutShape(const unsigned char* rec, int maxW, int maxH, int ax, int ay, int* w, int* h)
{
    sGfxTexSource src;
    if (!GfxShapeTexture(rec, &src) || src.mWidth > maxW || src.mHeight > maxH)
        return 0;
    unsigned char* rgba = (unsigned char*)malloc((size_t)src.mWidth * src.mHeight * 4);
    int ok = 0;
    if (rgba && GfxDecodeTexels(&src, 0, rgba, src.mWidth * 4)) {
        for (int yy = 0; yy < src.mHeight; yy++)
            for (int xx = 0; xx < src.mWidth; xx++) {
                const unsigned char* s = rgba + ((size_t)yy * src.mWidth + xx) * 4;
                unsigned char* p = gPixels + ((size_t)(ay + yy) * kAtlas + ax + xx) * 4;
                p[0] = s[0], p[1] = s[1], p[2] = s[2];
                p[3] = (unsigned char)(s[3] >= 0x80 ? 255 : s[3] * 2);     // the PS2's 0x80 = 1.0
            }
        ok = 1;
        if (w)
            *w = src.mWidth;
        if (h)
            *h = src.mHeight;
    }
    free(rgba);
    return ok;
}

/** Shape @p name (its 4-letter id @p tag) of SHPS file @p path, decoded into the atlas at (@p ax, @p ay). */
int LoadShape(const char* path, const char* tag, const char* name, int ax, int ay)
{
    unsigned char head[16];
    unsigned int size = 0;
    if (PlatCdReadPath(path, 0, head, 16, &size) != 16 || memcmp(head, "SHPS", 4))
        return 0;
    unsigned int n = Le32(head + 8);
    if (n == 0 || n > 4096)
        return 0;
    unsigned char* dir = (unsigned char*)malloc(8 * n);
    if (!dir || PlatCdReadPath(path, 16, dir, 8 * n, 0) != (long)(8 * n)) {
        free(dir);
        return 0;
    }
    int ok = 0;
    for (unsigned int i = 0; i < n && !ok; i++) {
        if (memcmp(dir + 8 * i, tag, 4))
            continue;
        unsigned int at = Le32(dir + 8 * i + 4), end = size;
        for (unsigned int j = 0; j < n; j++)       // the record runs to the next one (or the file's end)
            if (Le32(dir + 8 * j + 4) > at && Le32(dir + 8 * j + 4) < end)
                end = Le32(dir + 8 * j + 4);
        unsigned char* rec = end > at ? (unsigned char*)malloc(end - at) : 0;
        if (!rec || PlatCdReadPath(path, at, rec, end - at, 0) != (long)(end - at)) {
            free(rec);
            continue;
        }
        int named = 0;                              // the long name block (0x70) says which shape it is
        for (unsigned int b = 0; b + 4 < end - at;) {
            unsigned int next = rec[b + 1] | (rec[b + 2] << 8) | (rec[b + 3] << 16);
            if (rec[b] == 0x70 && !strncmp((const char*)rec + b + 4, name, end - at - b - 4))
                named = 1;
            if (!next)
                break;
            b += next;
        }
        if (named)
            ok = PutShape(rec, 256, 256, ax, ay, 0, 0);
        free(rec);
    }
    free(dir);
    HostLog("ui", "%s: %s %s", path, name, ok ? "loaded" : "not found");
    return ok;
}

/** gfx/prompts' button page elements (its kSlotRect, whole pictures): triangle, square, cross, circle, R1, L1. */
const float kPageRect[6][4] = {{12, 123, 33, 143}, {34, 123, 55, 143}, {56, 123, 77, 143}, {78, 123, 98, 143},
                               {121, 157, 149, 173}, {151, 157, 179, 173}};

} // namespace

namespace {

pthread_t gWarm;                // the warm-up thread (PcUiWarm)
int gWarmState;                 // 0 none, 1 running (gWarm to join), 2 joined
int gBuilt;                     // Build's result

/** The atlas's font and button page from the disc (PcUiAssetsLoad's work, on the warm-up thread or the caller's). */
int Build()
{
    unsigned long long t0 = HostMonotonicNs();
    gPixels = (unsigned char*)calloc((size_t)kAtlas * kAtlasH, 4);
    if (!gPixels || !LoadFont())
        return 0;
    LoadShape("DATA/UI/FE_1.SSH", "help", "helpbutton_ps2", kPageX, kPageY);
    HostLog("ui", "the atlas built in %.1f ms", (HostMonotonicNs() - t0) / 1e6);
    return 1;
}

void* WarmMain(void*)
{
    gBuilt = Build();
    GfxUiPrecompile();          // the D3D11 pass's shaders (Windows)
    return 0;
}

} // namespace

void PcUiWarm(void)
{
    if (gState || gWarmState)
        return;
    if (pthread_create(&gWarm, 0, WarmMain, 0) == 0) {
        gWarmState = 1;
        HostLog("ui", "warm-up: the atlas and the pass's shaders are built on a thread");
    } else {
        gWarmState = 2;         // no thread: the first screen builds them
    }
}

int PcUiAssetsLoad(void)
{
    if (gState)
        return gState > 0;
    if (gWarmState == 1) {
        unsigned long long t0 = HostMonotonicNs();
        pthread_join(gWarm, 0);
        gWarmState = 2;
        HostLog("ui", "warm-up joined (waited %.1f ms)", (HostMonotonicNs() - t0) / 1e6);
    } else {
        gBuilt = Build();
    }
    gState = -1;
    if (!gBuilt)
        return 0;
    gState = 1;
    GfxUiSetAtlas(gPixels, ++gVersion);
    return 1;
}

const PcUiGlyphInfo* PcUiFontGlyph(unsigned int code)
{
    if (code >= 256 || !gHaveGlyph[code])
        code = '?';
    return gHaveGlyph[code] ? &gGlyph[code] : 0;
}

int PcUiPageGlyph(int action, float uv[4], float* w, float* h)
{
    static const signed char kElement[kPcUiActions] = {2, 0, 1, 3, 5, 4, -1, -1, -1, -1};
    if (gState <= 0 || action < 0 || action >= kPcUiActions || kElement[action] < 0)
        return 0;
    const float* r = kPageRect[(int)kElement[action]];
    uv[0] = (kPageX + r[0]) / kAtlas, uv[1] = (kPageY + r[1]) / kAtlasH;
    uv[2] = (kPageX + r[2]) / kAtlas, uv[3] = (kPageY + r[3]) / kAtlasH;
    *w = r[2] - r[0], *h = r[3] - r[1];
    return 1;
}

namespace {

float gCellBox[16][4];          // the family region's cells: each one's drawn part (alpha > 8), atlas texels
int gKeySlot[16];               // the keyboard: the atlas cell each slot holds (-1: none)
int gKeyNext;                   // the slot the next new key takes
unsigned char* gKeyRgba;        // the keyboard's atlas, kept while that family is in use
int gKeyW, gKeyH;

/** Halves the @p cw x @p ch cell at (@p sx, @p sy) of @p rgba (@p w wide) into the family region's slot @p slot. */
void PutCell(const unsigned char* rgba, int w, int sx, int sy, int cw, int ch, int slot)
{
    const int size = kFamilySize / 4, ox = kFamilyX + (slot % 4) * size, oy = kFamilyY + (slot / 4) * size;
    int x0 = size, y0 = size, x1 = -1, y1 = -1;
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++) {
            int c[4] = {0, 0, 0, 0};
            for (int k = 0; k < 4 && 2 * x < cw && 2 * y < ch; k++) {      // 2 x 2 box, alpha-weighted colour
                const unsigned char* q = rgba + ((size_t)(sy + 2 * y + (k >> 1)) * w + sx + 2 * x + (k & 1)) * 4;
                for (int j = 0; j < 3; j++)
                    c[j] += q[j] * q[3];
                c[3] += q[3];
            }
            unsigned char* p = gPixels + ((size_t)(oy + y) * kAtlas + ox + x) * 4;
            for (int j = 0; j < 3; j++)
                p[j] = (unsigned char)(c[3] ? c[j] / c[3] : 0);
            p[3] = (unsigned char)((c[3] + 2) / 4);
            if (p[3] > 8)
                x0 = x < x0 ? x : x0, x1 = x > x1 ? x : x1, y0 = y < y0 ? y : y0, y1 = y > y1 ? y : y1;
        }
    float* b = gCellBox[slot];
    if (x1 < 0)
        x0 = y0 = 0, x1 = y1 = size - 1;
    b[0] = (float)(ox + x0), b[1] = (float)(oy + y0), b[2] = (float)(ox + x1 + 1), b[3] = (float)(oy + y1 + 1);
}

} // namespace

int PcUiFamilyCell(int family, int cell, float uv[4], float* aspect)
{
    if (gState <= 0 || cell < 0 || family <= kGfxPromptPS2 || family >= kGfxPromptFamilies)
        return 0;
    const bool keys = family == kGfxPromptKeyboard;
    if (gFamilyLoaded != family) {
        delete[] gKeyRgba;
        gKeyRgba = 0;
        int w = 0, h = 0;
        unsigned char* rgba = GfxPromptLoadAtlas(family, &w, &h);
        bool ok = rgba && (keys ? w % 16 == 0 && w / 16 >= 2 && h >= w / 16 : w == 2 * kFamilySize && h == w);
        gFamilyLoaded = family, gFamilyOk = ok;     // not there: the game's page stands in
        for (int k = 0; k < 16; k++)
            gKeySlot[k] = -1;
        gKeyNext = 0;
        if (!ok) {
            delete[] rgba;
            return 0;
        }
        if (keys) {             // round H7: the keyboard's 128 cells are halved into the 16 slots as keys are asked for
            gKeyRgba = rgba, gKeyW = w, gKeyH = h;
        } else {                // a pad family: its 16 cells, halved
            for (int c = 0; c < 16; c++)
                PutCell(rgba, w, (c % 4) * (w / 4), (c / 4) * (w / 4), w / 4, w / 4, c);
            delete[] rgba;
            GfxUiSetAtlas(gPixels, ++gVersion);
        }
        HostLog("ui", "prompt icons: family %d", family);
    }
    if (!gFamilyOk)
        return 0;
    int slot = cell;
    if (keys) {
        const int size = gKeyW / 16, cells = 16 * (gKeyH / size);
        if (cell >= cells || !gKeyRgba)
            return 0;
        for (slot = 0; slot < 16 && gKeySlot[slot] != cell; slot++) {
        }
        if (slot == 16) {       // not in a slot yet: it takes the next one (the oldest key)
            slot = gKeyNext, gKeyNext = (gKeyNext + 1) % 16;
            gKeySlot[slot] = cell;
            PutCell(gKeyRgba, gKeyW, (cell % 16) * size, (cell / 16) * size, size, size, slot);
            GfxUiSetAtlas(gPixels, ++gVersion);
        }
    } else if (cell >= 16) {
        return 0;
    }
    const float* b = gCellBox[slot];
    uv[0] = b[0] / kAtlas, uv[1] = b[1] / kAtlasH, uv[2] = b[2] / kAtlas, uv[3] = b[3] / kAtlasH;
    if (aspect)
        *aspect = (b[2] - b[0]) / (b[3] - b[1]);
    return 1;
}

// ---- round UX4: the riders' portraits and the course pictures ----

namespace {

const char* const kRiderFiles[kPcUiRiders] = {"moby", "kaori", "allegra", "mac", "zoe",
                                              "griff", "elise", "nate", "psymon", "viggo"};
/** The location codes (eBELocationID, be/beintnewrace.h): COURSPIC.BIG's member names. */
const char* const kCourseCodes[] = {"ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3", "ABA1",
                                    "CBA2", "EBA3", "BHP1", "CHP2", "EHP3", "ABC1", "DBC2", "EBC3"};
const int kCourseCount = (int)(sizeof kCourseCodes / sizeof kCourseCodes[0]);

int gPortrait[kPcUiRiders];     // 1 in the atlas, -1 missing
int gPortraitsTried;
struct CourseSlot {
    int location;               // the location + 1 (0: empty)
    unsigned int used;          // the clock at its last use
    int w, h;
} gCourse[kCourseSlots];
unsigned int gCourseClock;
unsigned int gCourseMissing;    // bit per location: tried, not on the disc

unsigned int Be32(const unsigned char* p)
{
    return ((unsigned int)p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3];
}

/** Member @p member (case ignored) of BIGF file @p big on the disc (malloc'd; free it), its size in @p size. */
unsigned char* ReadBigMember(const char* big, const char* member, unsigned int* size)
{
    unsigned char head[16];
    unsigned int total = 0;
    if (PlatCdReadPath(big, 0, head, 16, &total) != 16 || memcmp(head, "BIGF", 4))
        return 0;
    unsigned int count = Be32(head + 8), dirEnd = Be32(head + 12);
    if (count == 0 || count > 4096 || dirEnd <= 16 || dirEnd > total)
        return 0;
    unsigned char* dir = (unsigned char*)malloc(dirEnd);
    unsigned char* out = 0;
    if (dir && PlatCdReadPath(big, 0, dir, dirEnd, 0) == (long)dirEnd) {
        unsigned int p = 16;
        for (unsigned int i = 0; i < count && p + 9 <= dirEnd && !out; i++) {
            unsigned int at = Be32(dir + p), n = Be32(dir + p + 4);
            const char* name = (const char*)dir + p + 8;
            unsigned int len = (unsigned int)strnlen(name, dirEnd - p - 8);
            p += 8 + len + 1;
            if (len != strlen(member) || strncasecmp(name, member, len) || n == 0 || at + n > total)
                continue;
            out = (unsigned char*)malloc(n);
            if (out && PlatCdReadPath(big, at, out, n, 0) != (long)n) {
                free(out);
                out = 0;
            }
            if (out)
                *size = n;
        }
    }
    free(dir);
    return out;
}

/** The first shape of SHPS file @p d (@p n bytes), into the atlas at (@p ax, @p ay). @return 1 when put there */
int PutFirstShape(const unsigned char* d, unsigned int n, int maxW, int maxH, int ax, int ay, int* w, int* h)
{
    if (n < 24 || memcmp(d, "SHPS", 4) || Le32(d + 8) == 0)
        return 0;
    unsigned int at = Le32(d + 20);
    return at + 16 < n ? PutShape(d + at, maxW, maxH, ax, ay, w, h) : 0;
}

void LoadPortraits()
{
    gPortraitsTried = 1;
    unsigned long long t0 = HostMonotonicNs();
    int made = 0;
    for (int c = 0; c < kPcUiRiders; c++) {
        char member[48];
        snprintf(member, sizeof member, "%s_small_flat.ssh", kRiderFiles[c]);
        unsigned int n = 0;
        unsigned char* d = ReadBigMember("DATA/UI/CHARPIC.BIG", member, &n);
        int ax = (c % 4) * kPortraitW, ay = kPortraitY + (c / 4) * kPortraitH;
        gPortrait[c] = d && PutFirstShape(d, n, kPortraitW, kPortraitH, ax, ay, 0, 0) ? 1 : -1;
        made += gPortrait[c] > 0;
        free(d);
    }
    GfxUiSetAtlas(gPixels, ++gVersion);
    HostLog("ui", "CHARPIC.BIG: %d of %d portraits (%.1f ms)", made, kPcUiRiders, (HostMonotonicNs() - t0) / 1e6);
}

} // namespace

int PcUiPortrait(int character, float uv[4])
{
    if (gState <= 0 || character < 0 || character >= kPcUiRiders)
        return 0;
    if (!gPortraitsTried)
        LoadPortraits();
    if (gPortrait[character] <= 0)
        return 0;
    float x = (float)((character % 4) * kPortraitW), y = (float)(kPortraitY + (character / 4) * kPortraitH);
    uv[0] = x / kAtlas, uv[1] = y / kAtlasH;
    uv[2] = (x + kPortraitW) / kAtlas, uv[3] = (y + kPortraitH) / kAtlasH;
    return 1;
}

int PcUiCoursePicture(int location, float uv[4])
{
    if (gState <= 0 || location < 0 || location >= kCourseCount || (gCourseMissing >> location & 1))
        return 0;
    int slot = -1;
    for (int i = 0; i < kCourseSlots && slot < 0; i++)
        if (gCourse[i].location == location + 1)
            slot = i;
    if (slot < 0) {                                 // the empty or least recently used slot takes it
        slot = 0;
        for (int i = 1; i < kCourseSlots; i++)
            if (gCourse[i].used < gCourse[slot].used)
                slot = i;
        char member[16];
        snprintf(member, sizeof member, "%s.ssh", kCourseCodes[location]);
        unsigned int n = 0;
        unsigned char* d = ReadBigMember("DATA/UI/COURSPIC.BIG", member, &n);
        int ax = (slot % 4) * kCourseSize, ay = kCourseY + (slot / 4) * kCourseSize, w = 0, h = 0;
        int ok = d && PutFirstShape(d, n, kCourseSize, kCourseSize, ax, ay, &w, &h);
        free(d);
        HostLog("ui", "COURSPIC.BIG: %s %s", member, ok ? "loaded" : "not found");
        if (!ok) {
            gCourseMissing |= 1u << location;
            return 0;
        }
        gCourse[slot].location = location + 1;      // 0: empty (the table starts zeroed)
        gCourse[slot].w = w, gCourse[slot].h = h;
        GfxUiSetAtlas(gPixels, ++gVersion);
    }
    gCourse[slot].used = ++gCourseClock;
    float x = (float)((slot % 4) * kCourseSize), y = (float)(kCourseY + (slot / 4) * kCourseSize);
    uv[0] = x / kAtlas, uv[1] = y / kAtlasH;
    uv[2] = (x + gCourse[slot].w) / kAtlas, uv[3] = (y + gCourse[slot].h) / kAtlasH;
    return 1;
}
