// pc/ui/uiassets.cpp: the game's assets pc/ui draws with (round UX2; pc/ui/ui.h). Host build only.
//
// Read from the user's disc when the first pc/ui screen opens (plat/cdvd's PlatCdReadPath), never shipped:
//   - the menu font, DATA/FONTS/FEFONT.SFN (FNTS: a glyph table and a PAL4 glyph sheet, cFont::linkFont's layout;
//     TEXTURES.md section 7: the game draws index i at alpha i / 15). Each glyph becomes a signed distance field at
//     twice the sheet's resolution (the sheet's coverage bilinearly sampled at 4x, thresholded at one half, the
//     8-neighbour sequential Euclidean distance transform both ways, averaged down to 2x), so text stays crisp at
//     any size and can be emboldened or outlined. kPcUiFontSpread source pixels map onto the field's alpha.
//   - the button page, shape "helpbutton_ps2" of DATA/UI/FE_1.SSH (PAL8 256 x 256; gfx/prompts' element rects), the
//     PlayStation prompts;
//   - on Windows, the port's Xbox / Switch icon atlas (pc/assets/prompts, gfx/prompts), halved, when that family
//     is in use.
// All of it lives in one RGBA8 page (host/gfx/uipass.h's atlas): the font from the top, the button page at (0, 512),
// a pad family's icons at (512, 512).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "../../host/gfx/prompts.h"
#include "../../host/gfx/texdecode.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"

namespace {

enum {
    kAtlas = kGfxUiAtlasSize,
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
                d += inside[i] ? 0.5f - b : a - 0.5f;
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
        gi.u0 = (float)x / kAtlas, gi.v0 = (float)y / kAtlas;
        gi.u1 = (float)(x + cw) / kAtlas, gi.v1 = (float)(y + ch) / kAtlas;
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
        sGfxTexSource src;
        if (named && GfxShapeTexture(rec, &src) && src.mWidth <= 256 && src.mHeight <= 256) {
            unsigned char* rgba = (unsigned char*)malloc((size_t)src.mWidth * src.mHeight * 4);
            if (rgba && GfxDecodeTexels(&src, 0, rgba, src.mWidth * 4)) {
                for (int yy = 0; yy < src.mHeight; yy++)
                    for (int xx = 0; xx < src.mWidth; xx++) {
                        const unsigned char* s = rgba + ((size_t)yy * src.mWidth + xx) * 4;
                        unsigned char* p = gPixels + ((size_t)(ay + yy) * kAtlas + ax + xx) * 4;
                        p[0] = s[0], p[1] = s[1], p[2] = s[2];
                        p[3] = (unsigned char)(s[3] >= 0x80 ? 255 : s[3] * 2);     // the PS2's 0x80 = 1.0
                    }
                ok = 1;
            }
            free(rgba);
        }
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
    gPixels = (unsigned char*)calloc((size_t)kAtlas * kAtlas, 4);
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
    uv[0] = (kPageX + r[0]) / kAtlas, uv[1] = (kPageY + r[1]) / kAtlas;
    uv[2] = (kPageX + r[2]) / kAtlas, uv[3] = (kPageY + r[3]) / kAtlas;
    *w = r[2] - r[0], *h = r[3] - r[1];
    return 1;
}

int PcUiFamilyCell(int family, int cell, float uv[4])
{
    if (gState <= 0 || cell < 0 || cell >= 16)
        return 0;
    if (gFamilyLoaded != family) {
        int w = 0, h = 0;
        unsigned char* rgba = GfxPromptLoadAtlas(family, &w, &h);
        if (!rgba || w != 2 * kFamilySize || h != 2 * kFamilySize) {
            delete[] rgba;
            gFamilyLoaded = family, gFamilyOk = 0;  // tried: the game's page stands in
            return 0;
        }
        for (int y = 0; y < kFamilySize; y++)       // halved (2 x 2 box, alpha-weighted)
            for (int x = 0; x < kFamilySize; x++) {
                int c[4] = {0, 0, 0, 0};
                for (int k = 0; k < 4; k++) {
                    const unsigned char* s = rgba + ((size_t)(2 * y + (k >> 1)) * w + 2 * x + (k & 1)) * 4;
                    for (int j = 0; j < 3; j++)
                        c[j] += s[j] * s[3];
                    c[3] += s[3];
                }
                unsigned char* p = gPixels + ((size_t)(kFamilyY + y) * kAtlas + kFamilyX + x) * 4;
                for (int j = 0; j < 3; j++)
                    p[j] = (unsigned char)(c[3] ? c[j] / c[3] : 0);
                p[3] = (unsigned char)((c[3] + 2) / 4);
            }
        delete[] rgba;
        gFamilyLoaded = family, gFamilyOk = 1;
        GfxUiSetAtlas(gPixels, ++gVersion);
        HostLog("ui", "prompt icons: family %d", family);
    }
    if (!gFamilyOk)
        return 0;
    const int cellSize = kFamilySize / 4;
    uv[0] = (float)(kFamilyX + (cell % 4) * cellSize) / kAtlas;
    uv[1] = (float)(kFamilyY + (cell / 4) * cellSize) / kAtlas;
    uv[2] = uv[0] + (float)cellSize / kAtlas, uv[3] = uv[1] + (float)cellSize / kAtlas;
    return 1;
}
