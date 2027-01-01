// pc/ui/uiassets.cpp: the game's assets pc/ui draws with (round UX2; pc/ui/ui.h). Host build only.
//
// Read from the user's disc when the first pc/ui screen opens (plat/cdvd's PlatCdReadPath), never shipped:
//   - (round H8: no font: pc/ui's text is the game's own, drawn by its text path: pc/ui/uitext.cpp)
//   - the button page, shape "helpbutton_ps2" of DATA/UI/FE_1.SSH (PAL8 256 x 256; gfx/prompts' element rects), the
//     PlayStation prompts;
//   - on Windows, the port's icon atlas of the family in use (pc/assets/prompts, gfx/prompts: Xbox, PS4, PS5, Switch;
//     round H7: the keyboard's keys too, each halved into one of 16 slots when first asked for), halved: pc/ui
//     draws the pictures the game's own prompts draw (cPCGraphicsMan::promptStrip).
//   - round UX4: the pictures the lobby, Match found and the loading screen show: the ten riders' portraits
//     (CHARPIC.BIG's `<rider>_small_flat`, PAL8 256 x 128, the shape the game's Multi Play load screen uses) and the
//     course pictures (COURSPIC.BIG's `<location code>.ssh`, PAL8 256 x 256), read when first asked for.
// All of it lives in one RGBA8 page (host/gfx/uipass.h's atlas, 1024 x 2048): its top 512 rows unused (round H8: the
// font's distance field was there), the button page at (0, 512), a pad family's icons at (512, 512); the portraits
// from row 1024 (four a row), the course pictures in eight 256 x 256 slots from row 1408 (the least recently used one
// makes room); round TB: the course pictures halved (128 x 128), a slot each by location, from row 0 (eight a row).
// Round R5A: rows 2048 on hold SSX3+'s own art, drawn by tools/pc/brand/make_ranks.py (rank badges, level frames,
// banners; RANKED.md 3.1, 5.5): a page stored in pc/ui/uiart.inc as a base64 PNG, decoded when the atlas is built.
// Round TV2p (TRACKVOTE.md 15): rows 2560-2815, three more large Track Packs pictures (the vote's cards show three at
// once, whole) and the vote's Random "?", drawn here from its outline (our own art: no font, no file).
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "ui.h"
#include "uiint.h"
#include "../../host/gfx/prompts.h"
#include "../../host/gfx/texdecode.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../tracks/thumbs.h"

namespace {

enum {
    kAtlas = kGfxUiAtlasSize,
    kAtlasH = kGfxUiAtlasHeight,
    kPortraitY = 1024, kPortraitW = 256, kPortraitH = 128,  ///< the riders' portraits: four a row
    kCourseY = 1408, kCourseSize = 256, kCourseSlots = 8,   ///< the course pictures' slots: four a row, two rows
    kThumbY = 0, kThumbSize = 128, kThumbRow = 8,           ///< round TB: the halved course pictures, by location
    kPageX = 0, kPageY = 512,   ///< the button page
    kFamilyX = 512, kFamilyY = 512, kFamilySize = 256,
    kMaxCode = 0x2200
};

unsigned char* gPixels;         // the atlas page
int gVersion;
int gState;                     // 0 not tried, 1 ready, -1 failed
int gFamilyLoaded = -1;         // the pad family whose icons were tried at (512, 512)
int gFamilyOk;                  // 1: they are there

unsigned int Le32(const unsigned char* p)
{
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((unsigned int)p[3] << 24);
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

/** Shape @p name (its 4-letter id @p tag) of SHPS file @p path: its record (malloc'd; free it), or 0. */
unsigned char* ReadShape(const char* path, const char* tag, const char* name)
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
    unsigned char* out = 0;
    for (unsigned int i = 0; i < n && !out; i++) {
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
            out = rec;
        else
            free(rec);
    }
    free(dir);
    return out;
}

/** Shape @p name (its 4-letter id @p tag) of SHPS file @p path, decoded into the atlas at (@p ax, @p ay). */
int LoadShape(const char* path, const char* tag, const char* name, int ax, int ay)
{
    unsigned char* rec = ReadShape(path, tag, name);
    const int ok = rec && PutShape(rec, 256, 256, ax, ay, 0, 0);
    free(rec);
    HostLog("ui", "%s: %s %s", path, name, ok ? "loaded" : "not found");
    return ok;
}

/**
 * gfx/prompts' button page elements (its kSlotRect, whole pictures): triangle, square, cross, circle, R1, L1, and
 * (round HL2) Select.
 */
const float kPageRect[7][4] = {{12, 123, 33, 143}, {34, 123, 55, 143}, {56, 123, 77, 143}, {78, 123, 98, 143},
                               {121, 157, 149, 173}, {151, 157, 179, 173}, {103, 128, 122, 139}};

} // namespace

// ---- round R5A: SSX3+'s own art (tools/pc/brand/make_ranks.py; pc/ui/ui.h PcUiArt) ----

namespace {

#include "uiart.inc"

const int kArtY = 2048;         ///< the art's page in the atlas: rows kArtY .. kArtY + kPcUiArtPageH
typedef char ArtFits[kArtY + kPcUiArtPageH <= kAtlasH && kPcUiArtPageW <= kAtlas ? 1 : -1];   ///< (fits the atlas)
int gArt;                       // 1 in the atlas, -1 not decoded (the callers draw their plain shapes)

} // namespace

/** Base64 text @p s (to its end or its '=') as bytes into @p out (room for 3 / 4 of its length). @return the count */
unsigned int PcUiUnbase64(const char* s, unsigned char* out)
{
    unsigned int n = 0, acc = 0;
    int bits = 0;
    for (; *s && *s != '='; s++) {
        char c = *s;
        int v = c >= 'A' && c <= 'Z'   ? c - 'A'
                : c >= 'a' && c <= 'z' ? c - 'a' + 26
                : c >= '0' && c <= '9' ? c - '0' + 52
                : c == '+'             ? 62
                : c == '/'             ? 63
                                       : -1;
        if (v < 0)
            continue;
        acc = (acc << 6) | (unsigned int)v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out[n++] = (unsigned char)(acc >> bits);
        }
    }
    return n;
}

int PcUiAtlasReady(void)
{
    return gState > 0;
}

namespace {

/** The art's page into the atlas (Build's work: the warm-up thread's or the first screen's). */
void ArtBuild()
{
    size_t len = strlen(kPcUiArtPng);
    unsigned char* png = (unsigned char*)malloc(len / 4 * 3 + 3);
    int w = 0, h = 0;
    unsigned char* rgba = png ? PcThumbDecodePng(png, PcUiUnbase64(kPcUiArtPng, png), &w, &h) : 0;
    gArt = rgba && w == kPcUiArtPageW && h == kPcUiArtPageH ? 1 : -1;
    for (int y = 0; gArt > 0 && y < h; y++)
        memcpy(gPixels + (size_t)(kArtY + y) * kAtlas * 4, rgba + (size_t)y * w * 4, (size_t)w * 4);
    free(rgba);
    free(png);
    HostLog("ui", "our art (rank badges, level frames, banners): %s", gArt > 0 ? "in the atlas" : "NOT decoded");
}

const int kArtFrames = (int)(sizeof kPcUiArtFrames / sizeof kPcUiArtFrames[0]);
const int kArtBanners = (int)(sizeof kPcUiArtBanners / sizeof kPcUiArtBanners[0]);

} // namespace

int PcUiArt(const char* id, float size, float uv[4])
{
    if (gState <= 0 || !id || !id[0])
        return 0;
    size_t n = strlen(id);
    const PcUiArtRect* best = 0;
    for (unsigned int i = 0; gArt > 0 && i < sizeof kPcUiArtRects / sizeof kPcUiArtRects[0]; i++) {
        const PcUiArtRect& r = kPcUiArtRects[i];
        if (strncmp(r.id, id, n) || (r.id[n] && r.id[n] != '@'))
            continue;
        // the smallest at least @p size, else the largest (a bilinear shrink of at most 2x: no mip levels)
        if (!best || (best->w < size ? r.w > best->w : r.w >= size && r.w < best->w))
            best = &r;
    }
    if (!best)
        return PcUiRewardSprite(id, size, uv);      // round ACART: the achievements' art
    uv[0] = (float)best->x / kAtlas, uv[1] = (float)(kArtY + best->y) / kAtlasH;
    uv[2] = (float)(best->x + best->w) / kAtlas, uv[3] = (float)(kArtY + best->y + best->h) / kAtlasH;
    return 1;
}

const char* PcUiArtFrame(const char* frame, unsigned int* fill, unsigned int* line)
{
    if (const char* reward = PcUiRewardFrame(frame, fill, line))
        return reward;
    int f = 0;
    for (int i = 0; frame && i < kArtFrames; i++)
        if (!strcmp(kPcUiArtFrames[i].id, frame))
            f = i;
    if (fill)
        *fill = kPcUiArtFrames[f].fill;
    if (line)
        *line = kPcUiArtFrames[f].line;
    return kPcUiArtFrames[f].id;
}

void PcUiArtBanner(int banner, unsigned int* left, unsigned int* right)
{
    int b = banner >= 0 && banner < kArtBanners ? banner : 0;
    *left = kPcUiArtBanners[b][0];
    *right = kPcUiArtBanners[b][1];
}

namespace {

pthread_t gWarm;                // the warm-up thread (PcUiWarm)
int gWarmState;                 // 0 none, 1 running (gWarm to join), 2 joined
int gBuilt;                     // Build's result

/** The atlas's button page from the disc (PcUiAssetsLoad's work, on the warm-up thread or the caller's). */
int Build()
{
    unsigned long long t0 = HostMonotonicNs();
    gPixels = (unsigned char*)calloc((size_t)kAtlas * kAtlasH, 4);
    if (!gPixels)
        return 0;
    LoadShape("DATA/UI/FE_1.SSH", "help", "helpbutton_ps2", kPageX, kPageY);
    ArtBuild();                 // round R5A: our own art (no disc needed)
    PcUiRewardsBuild(gPixels);  // round ACART: the achievements'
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

int PcUiPageGlyph(int action, float uv[4], float* w, float* h)
{
    static const signed char kElement[kPcUiActions] = {2, 0, 1, 3, 5, 4, -1, -1, -1, -1, 6};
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
int gThumb[32][2];              // round TB: a location's halved picture's size (0: not made yet)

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

// ---- round K16: the cheat characters' faces ----

namespace {

enum {
    kFaceFirst = 10, kFaces = 20,           ///< the cheat characters' ids (the reward database's, in its order)
    kFaceW = 100, kFaceH = 128,             ///< a face of the pages (whole texels)
    kFaceSlots = 5, kFaceX = 512, kFaceY = kPortraitY + 2 * kPortraitH  ///< beside the portraits' last two
};
/** Each one's place on FE_1.SSH's face pages (CharsOnline01 .. 05), which the game's cheat character menu shows
 *  (the texture table's "<name>face"): Brodi, Eddie, JP, Luther, Marisol, Marty, Seeiah, Hiro, Jurgen, Svelte Luther,
 *  Stretch, Cudmore, Bunny San, Churchill, Gutless, Snowballs, NW Legend, Unknown Rider, Canhuck, Far East Myth. */
const struct { unsigned char page, col, row; } kFaceAt[kFaces] = {
    {1, 4, 0}, {1, 0, 1}, {1, 4, 1}, {1, 1, 2}, {1, 3, 2}, {1, 4, 2}, {1, 4, 3}, {1, 3, 1}, {3, 1, 1}, {1, 1, 3},
    {2, 0, 1}, {1, 3, 0}, {3, 0, 1}, {5, 0, 0}, {2, 1, 0}, {2, 0, 0}, {3, 0, 0}, {4, 0, 0}, {1, 2, 0}, {1, 0, 0}};
int gFace[kFaceSlots];                      // the slot's face (its id; 0: empty)
unsigned int gFaceUsed[kFaceSlots], gFaceClock;
unsigned int gFaceMissing;                  // bit per face: tried, not on the disc

/** Face @p f's texels into the atlas at (@p ax, @p ay). @return 1 when put there */
int PutFace(int f, int ax, int ay)
{
    char name[16];
    snprintf(name, sizeof name, "CharsOnline%02d", kFaceAt[f].page);
    unsigned char* rec = ReadShape("DATA/UI/FE_1.SSH", "Char", name);
    sGfxTexSource src;
    const int sx = kFaceAt[f].col * kFaceW, sy = kFaceAt[f].row * kFaceH;
    int ok = 0;
    if (rec && GfxShapeTexture(rec, &src) && sx + kFaceW <= src.mWidth && sy + kFaceH <= src.mHeight) {
        unsigned char* rgba = (unsigned char*)malloc((size_t)src.mWidth * src.mHeight * 4);
        if (rgba && GfxDecodeTexels(&src, 0, rgba, src.mWidth * 4)) {
            for (int y = 0; y < kFaceH; y++)
                for (int x = 0; x < kFaceW; x++) {
                    const unsigned char* s = rgba + ((size_t)(sy + y) * src.mWidth + sx + x) * 4;
                    unsigned char* p = gPixels + ((size_t)(ay + y) * kAtlas + ax + x) * 4;
                    p[0] = s[0], p[1] = s[1], p[2] = s[2], p[3] = 255;
                }
            ok = 1;
        }
        free(rgba);
    }
    free(rec);
    HostLog("ui", "FE_1.SSH: cheat character %d's face (%s) %s", kFaceFirst + f, name, ok ? "loaded" : "not found");
    return ok;
}

} // namespace

int PcUiFace(int cheat, float uv[4])
{
    const int f = cheat - kFaceFirst;
    if (gState <= 0 || f < 0 || f >= kFaces || (gFaceMissing >> f & 1))
        return 0;
    int slot = 0;
    for (int i = 0; i < kFaceSlots; i++)            // its own slot, else the empty or least recently used one
        if (gFace[i] == cheat || (gFace[slot] != cheat && gFaceUsed[i] < gFaceUsed[slot]))
            slot = i;
    const int ax = kFaceX + slot * kFaceW;
    if (gFace[slot] != cheat) {
        if (!PutFace(f, ax, kFaceY)) {
            gFaceMissing |= 1u << f;
            return 0;
        }
        gFace[slot] = cheat;
        GfxUiSetAtlas(gPixels, ++gVersion);
    }
    gFaceUsed[slot] = ++gFaceClock;
    uv[0] = (float)ax / kAtlas, uv[1] = (float)kFaceY / kAtlasH;
    uv[2] = (float)(ax + kFaceW) / kAtlas, uv[3] = (float)(kFaceY + kFaceH) / kAtlasH;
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

int PcUiCourseThumb(int location, float uv[4])
{
    if (location < 0 || location >= kCourseCount || location >= (int)(sizeof gThumb / sizeof gThumb[0]))
        return 0;
    int tx = (location % kThumbRow) * kThumbSize, ty = kThumbY + (location / kThumbRow) * kThumbSize;
    if (!gThumb[location][0]) {
        float full[4];
        if (!PcUiCoursePicture(location, full))     // the picture first (a slot of eight), then halved into its own
            return 0;
        int sx = (int)(full[0] * kAtlas + 0.5f), sy = (int)(full[1] * kAtlasH + 0.5f);
        int w = (int)((full[2] - full[0]) * kAtlas + 0.5f) / 2, h = (int)((full[3] - full[1]) * kAtlasH + 0.5f) / 2;
        w = w > kThumbSize ? kThumbSize : w < 1 ? 1 : w;
        h = h > kThumbSize ? kThumbSize : h < 1 ? 1 : h;
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                unsigned char* d = gPixels + ((size_t)(ty + y) * kAtlas + tx + x) * 4;
                const unsigned char* s0 = gPixels + ((size_t)(sy + 2 * y) * kAtlas + sx + 2 * x) * 4;
                const unsigned char* s1 = s0 + (size_t)kAtlas * 4;
                for (int c = 0; c < 4; c++)             // a 2 x 2 box
                    d[c] = (unsigned char)((s0[c] + s0[c + 4] + s1[c] + s1[c + 4] + 2) / 4);
            }
        }
        gThumb[location][0] = w, gThumb[location][1] = h;
        GfxUiSetAtlas(gPixels, ++gVersion);
    }
    uv[0] = (float)tx / kAtlas, uv[1] = (float)ty / kAtlasH;
    uv[2] = (float)(tx + gThumb[location][0]) / kAtlas, uv[3] = (float)(ty + gThumb[location][1]) / kAtlasH;
    return 1;
}

// ---- round TH: the Track Packs courses' thumbnails (pc/tracks/thumbs.h) ----

namespace {

/** The halved thumbnails' 32 slots: four rows of eight 128 x 128 the other pictures leave free. */
const int kPackThumbRowY[4] = {384, 768, 896, 1920};
const int kPackThumbSlots = 32;
const int kBigThumbX = 256, kBigThumbY = 512;      ///< the first 256 x 256 slot (beside the button page; the preview's)
const int kBigSlots = 4;                            ///< round TV2p: the large slots (the others in rows 2560-2815)
const int kBigRowY = 2560;
struct PackThumb {
    char engine[16];            // "" empty
    int state;                  // 1 in the atlas, -1 none (no thumbnail yet); round FE3: 2 the disc's loading picture
                                // in the atlas (PcUiPackPicture), -2 no thumbnail and no loading picture either
    unsigned int used;
} gPackThumb[kPackThumbSlots + kBigSlots];          // the last kBigSlots: the large slots
unsigned int gPackThumbClock;
int gPackThumbGen;              // PcUiThumbReload's calls

/** Slot @p slot's place in the atlas: a halved one's, or (round TV2p) a large one's (from kPackThumbSlots). */
void SlotAt(int slot, int* x, int* y)
{
    int big = slot - kPackThumbSlots;
    if (big < 0)
        *x = (slot % 8) * 128, *y = kPackThumbRowY[slot / 8];
    else if (big == 0)
        *x = kBigThumbX, *y = kBigThumbY;
    else
        *x = (big - 1) * kPcThumbSize, *y = kBigRowY;
}

/** Puts @p side x @p side of @p rgba (@p w square) into the atlas at (@p ax, @p ay), each texel a k x k box. */
void PutHalved(const unsigned char* rgba, int w, int side, int ax, int ay)
{
    int k = w / side;
    for (int y = 0; y < side; y++)
        for (int x = 0; x < side; x++) {
            unsigned char* d = gPixels + ((size_t)(ay + y) * kAtlas + ax + x) * 4;
            for (int c = 0; c < 4; c++) {           // a k x k box
                int sum = 0;
                for (int yy = 0; yy < k; yy++)
                    for (int xx = 0; xx < k; xx++)
                        sum += rgba[((size_t)(y * k + yy) * w + x * k + xx) * 4 + c];
                d[c] = (unsigned char)((sum + k * k / 2) / (k * k));
            }
        }
}

/**
 * Round FE3: the course's loading picture, game path @p path (an SSH beside its worlds in the pack's mount: 8-bit, 256
 * square, the palette in the PS2's order as SSX 3's pictures keep it), as RGBA (malloc'd; the caller frees), 256
 * square (a smaller one fills its top-left), or 0.
 */
unsigned char* LoadPackPicture(const char* path)
{
    unsigned int size = 0;
    if (!path || !path[0] || PlatOverlayReadPath(path, 0, 0, 0, &size) < 0 || size < 24 || size > (1u << 20))
        return 0;
    unsigned char* d = (unsigned char*)malloc(size);
    unsigned char* out = 0;
    sGfxTexSource src;
    if (d && PlatOverlayReadPath(path, 0, d, size, 0) == (long)size && !memcmp(d, "SHPS", 4) && Le32(d + 8) != 0
        && Le32(d + 20) + 16 < size && GfxShapeTexture(d + Le32(d + 20), &src) && src.mWidth <= kPcThumbSize
        && src.mHeight <= kPcThumbSize) {
        unsigned char* rgba = (unsigned char*)malloc((size_t)src.mWidth * src.mHeight * 4);
        out = (unsigned char*)calloc((size_t)kPcThumbSize * kPcThumbSize, 4);
        if (rgba && out && GfxDecodeTexels(&src, 0, rgba, src.mWidth * 4)) {
            for (int y = 0; y < src.mHeight; y++)
                for (int x = 0; x < src.mWidth; x++) {
                    const unsigned char* s = rgba + ((size_t)y * src.mWidth + x) * 4;
                    unsigned char* p = out + ((size_t)y * kPcThumbSize + x) * 4;
                    p[0] = s[0], p[1] = s[1], p[2] = s[2];
                    p[3] = (unsigned char)(s[3] >= 0x80 ? 255 : s[3] * 2);     // the PS2's 0x80 = 1.0
                }
        } else {
            free(out);
            out = 0;
        }
        free(rgba);
    }
    free(d);
    return out;
}

/**
 * The slot of @p engine (@p big: the large slot), made when it has none: its thumbnail, else (round FE3, with
 * @p picture) the loading picture at that game path. @return the slot
 */
int PackSlot(const char* engine, int big, const char* picture)
{
    int slot = -1;
    int from = big ? kPackThumbSlots : 0, to = big ? kPackThumbSlots + kBigSlots : kPackThumbSlots;
    for (int i = from; i < to && slot < 0; i++)
        if (!strcmp(gPackThumb[i].engine, engine))
            slot = i;
    if (slot >= 0 && gPackThumb[slot].state == -1 && picture && picture[0])
        gPackThumb[slot].engine[0] = 0, slot = -1;  // (made for the online browser: no picture tried yet)
    if (slot < 0) {                                 // the empty or least recently used slot takes it
        slot = from;
        for (int i = from + 1; i < to; i++)
            if (gPackThumb[i].used < gPackThumb[slot].used)
                slot = i;
        PackThumb& t = gPackThumb[slot];
        snprintf(t.engine, sizeof t.engine, "%s", engine);
        unsigned char* pic = PcThumbLoad(engine);   // kPcThumbSize square, or 0
        t.state = pic ? 1 : -1;
        if (!pic && picture && picture[0]) {
            pic = LoadPackPicture(picture);
            t.state = pic ? 2 : -2;
            HostLog("ui", "%s: no thumbnail yet; the loading picture %s %s", engine, picture,
                    pic ? "loaded" : "not loaded");
        }
        if (pic) {
            int side = big ? kPcThumbSize : kPcThumbSize / 2, ax = 0, ay = 0;
            SlotAt(slot, &ax, &ay);
            PutHalved(pic, kPcThumbSize, side, ax, ay);
            free(pic);
            GfxUiSetAtlas(gPixels, ++gVersion);
        }
    }
    gPackThumb[slot].used = ++gPackThumbClock;
    return slot;
}

} // namespace

int PcUiPackPicture(const char* engine, const char* picture, float uv[4])
{
    if (gState <= 0 || !engine || !engine[0])
        return 0;
    int slot = PackSlot(engine, 0, picture);
    if (gPackThumb[slot].state <= 0)
        return 0;
    float x = (float)((slot % 8) * 128), y = (float)kPackThumbRowY[slot / 8];
    uv[0] = x / kAtlas, uv[1] = y / kAtlasH;
    uv[2] = (x + kPcThumbSize / 2) / kAtlas, uv[3] = (y + kPcThumbSize / 2) / kAtlasH;
    return gPackThumb[slot].state;
}

int PcUiThumbImage(const char* engine, float uv[4], int big)
{
    if (gState <= 0 || !engine || !engine[0])
        return 0;
    int slot = PackSlot(engine, big, 0);
    PackThumb& t = gPackThumb[slot];
    if (t.state != 1)                               // (round FE3: a loading picture is not a thumbnail)
        return 0;
    float side = big ? (float)kPcThumbSize : kPcThumbSize / 2.0f;
    int ax = 0, ay = 0;
    SlotAt(slot, &ax, &ay);
    float x = (float)ax, y = (float)ay;
    uv[0] = x / kAtlas, uv[1] = y / kAtlasH;
    uv[2] = (x + side) / kAtlas, uv[3] = (y + side) / kAtlasH;
    return 1;
}

int PcUiThumbPreview(const unsigned char* rgba, float uv[4])
{
    PackThumb& t = gPackThumb[kPackThumbSlots];
    if (gState <= 0)
        return 0;
    if (rgba) {
        for (int y = 0; y < kPcThumbSize; y++)
            memcpy(gPixels + ((size_t)(kBigThumbY + y) * kAtlas + kBigThumbX) * 4, rgba + (size_t)y * kPcThumbSize * 4,
                   (size_t)kPcThumbSize * 4);
        snprintf(t.engine, sizeof t.engine, "#preview");
        t.state = 1;
        GfxUiSetAtlas(gPixels, ++gVersion);
    }
    if (strcmp(t.engine, "#preview"))
        return 0;
    uv[0] = (float)kBigThumbX / kAtlas, uv[1] = (float)kBigThumbY / kAtlasH;
    uv[2] = (float)(kBigThumbX + kPcThumbSize) / kAtlas, uv[3] = (float)(kBigThumbY + kPcThumbSize) / kAtlasH;
    return 1;
}

int PcUiThumbGeneration(void)
{
    return gPackThumbGen;
}

int PcUiThumbReload(const char* engine)
{
    int n = 0;
    gPackThumbGen++;
    for (int i = 0; i < kPackThumbSlots + kBigSlots; i++)
        if (gPackThumb[i].engine[0] && (!engine || !strcmp(gPackThumb[i].engine, engine))) {
            gPackThumb[i].engine[0] = 0;
            gPackThumb[i].used = 0;
            n++;
        }
    return n;
}

// ---- round TV2p: the vote's Random "?" (TRACKVOTE.md 15) ----

namespace {

const int kRandomX = 768 + 48, kRandomY = 2560;     ///< its box in the atlas (the band's last square, centred)
const int kRandomW = 160, kRandomH = 256;           ///< 100 x 160 design units, 1.6 texels a unit
int gRandom;                                        // 1 drawn into the atlas

/** The distance from (@p px, @p py) to the segment (@p ax, @p ay) - (@p bx, @p by). */
float SegmentDistance(float px, float py, float ax, float ay, float bx, float by)
{
    float dx = bx - ax, dy = by - ay, qx = px - ax, qy = py - ay;
    float t = (qx * dx + qy * dy) / (dx * dx + dy * dy);
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    qx -= t * dx, qy -= t * dy;
    return __builtin_sqrtf(qx * qx + qy * qy);
}

/**
 * The "?" into the atlas: white, its coverage in alpha (a texel's ramp from the outline's signed distance). The
 * design, in units of a 100 x 160 box (y down): a stroke 22 wide with round ends along an arc of radius 30 about
 * (50, 50) from 196 degrees (its left end, a little above the middle) clockwise over the top to 64 degrees, then
 * (no corner) an arc the other way, radius 23.4 about (73.4, 98.0), that turns it straight down at (50, 98.0), and the
 * stem to (50, 108); the dot a disc of radius 13 at (50, 141). Plain arithmetic, no libm (the arcs' ends are
 * constants): the determinism audit's rule for host code.
 */
void RandomBuild()
{
    const float k = kRandomH / 160.0f, cx = 50.0f, cy = 50.0f, rad = 30.0f, half = 11.0f;
    const float e0x = -0.961262f, e0y = -0.275637f;     // cos, sin of 196 degrees: the hook's left end
    const float e1x = 0.438371f, e1y = 0.898794f;       // ... of 64 degrees: where the second arc takes over
    const float ax0 = cx + rad * e0x, ay0 = cy + rad * e0y, ax1 = cx + rad * e1x, ay1 = cy + rad * e1y;
    const float c2x = 73.416f, c2y = 98.010f, rad2 = 23.416f;   // the second arc: 244 degrees down to 180
    const float f1x = -0.438371f, f1y = -0.898794f;     // cos, sin of 244 degrees
    for (int y = 0; y < kRandomH; y++)
        for (int x = 0; x < kRandomW; x++) {
            float px = (x + 0.5f) / k, py = (y + 0.5f) / k, vx = px - cx, vy = py - cy, d;
            // the hook: outside its gap (64 .. 196 degrees, under 180) the ring's distance, else its nearer end's
            if (e1x * vy - e1y * vx >= 0.0f && vx * e0y - vy * e0x >= 0.0f) {
                float d0 = (px - ax0) * (px - ax0) + (py - ay0) * (py - ay0);
                float d1 = (px - ax1) * (px - ax1) + (py - ay1) * (py - ay1);
                d = __builtin_sqrtf(d0 < d1 ? d0 : d1);
            } else {
                float len = __builtin_sqrtf(vx * vx + vy * vy);
                d = len > rad ? len - rad : rad - len;
            }
            // the second arc (180 .. 244 degrees about its centre), else its ends' distance (the hook's, the stem's)
            float wx = px - c2x, wy = py - c2y, a2;
            if (-wy >= 0.0f && wx * f1y - wy * f1x >= 0.0f) {
                float len = __builtin_sqrtf(wx * wx + wy * wy);
                a2 = len > rad2 ? len - rad2 : rad2 - len;
            } else {
                float d1 = (px - ax1) * (px - ax1) + (py - ay1) * (py - ay1);
                float d2 = (px - 50.0f) * (px - 50.0f) + (py - c2y) * (py - c2y);
                a2 = __builtin_sqrtf(d1 < d2 ? d1 : d2);
            }
            float stem = SegmentDistance(px, py, 50.0f, c2y, 50.0f, 108.0f);
            d = a2 < d ? a2 : d;
            d = (stem < d ? stem : d) - half;
            float dot = __builtin_sqrtf((px - 50.0f) * (px - 50.0f) + (py - 141.0f) * (py - 141.0f)) - 13.0f;
            d = dot < d ? dot : d;
            float cover = 0.5f - d * k;
            cover = cover < 0.0f ? 0.0f : cover > 1.0f ? 1.0f : cover;
            unsigned char* p = gPixels + ((size_t)(kRandomY + y) * kAtlas + kRandomX + x) * 4;
            p[0] = p[1] = p[2] = 255;
            p[3] = (unsigned char)(cover * 255.0f + 0.5f);
        }
}

} // namespace

int PcUiRandomArt(float uv[4])
{
    if (gState <= 0)
        return 0;
    if (!gRandom) {
        RandomBuild();
        gRandom = 1;
        GfxUiSetAtlas(gPixels, ++gVersion);
    }
    uv[0] = (float)kRandomX / kAtlas, uv[1] = (float)kRandomY / kAtlasH;
    uv[2] = (float)(kRandomX + kRandomW) / kAtlas, uv[3] = (float)(kRandomY + kRandomH) / kAtlasH;
    return 1;
}
