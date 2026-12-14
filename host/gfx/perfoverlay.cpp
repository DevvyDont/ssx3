// Host graphics: gfx/perfoverlay, the performance overlay (see perfoverlay.h; docs/port/TELEMETRY.md). Never compiled
// by the PS2 build.
#include "perfoverlay.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "console.h"
#include "../plat/eekernel.h"
#include "../plat/hostlog.h"
#include "../plat/perf.h"

#ifdef _WIN32
#include <wchar.h>
#include <windows.h>
#include <d3d11.h>
#include "screenpanel.h"
#endif

namespace {

struct sRgba {
    unsigned char r, g, b, a;
};

// SSX 3's UI: white text, icy blues, a deep navy; the values tint (subtly) past a threshold.
const sRgba kBox = {6, 14, 30, 178};        ///< the box: navy black, 70%
const sRgba kAccent = {56, 150, 255, 235};  ///< the box's left edge: the UI's blue
const sRgba kLabel = {150, 196, 240, 255};  ///< labels and units
const sRgba kValue = {242, 247, 255, 255};
const sRgba kWarn = {255, 206, 110, 255};
const sRgba kBad = {255, 118, 96, 255};

enum { kMaxBoxes = 18, kText = 48 };

/** One metric's box. */
struct sBox {
    char label[kText];              ///< e.g. "FPS:"
    char value[kText];              ///< e.g. "165", "4.2" or "--"
    const char* unit;               ///< e.g. " MS" or ""
    int cells;                      ///< the value's field, in digit cells
    sRgba colour;                   ///< the value's
    int row;                        ///< the row it is laid out on (round N3G: one line, wrapped only when full)
};

// ---- the font: coverage into a mask -------------------------------------------------------------------------------

/** The font for one box height: Windows GDI's (when it loads), else the console's 8 x 8 font scaled. */
struct sFont {
    int boxH;                       ///< the box height it was made for (0: none yet)
    int digitW;                     ///< a digit cell (the widest digit)
    int capH;                       ///< the caps' height in pixels
    int capTop;                     ///< from a string's draw y to its caps' top row
    int scale;                      ///< the 8 x 8 font's pixel scale
    int gdi;                        ///< 1: the GDI font draws
    unsigned char* mask;            ///< coverage (maskW x maskH, one byte a pixel) of the 8 x 8 font
    int maskW, maskH;
};
sFont gFont;

#ifdef _WIN32
/** gdi32, loaded at run time (the link has no gdi32 import library). */
struct sGdi {
    HDC(WINAPI* createCompatibleDC)(HDC);
    HBITMAP(WINAPI* createDIBSection)(HDC, const BITMAPINFO*, UINT, void**, HANDLE, DWORD);
    HGDIOBJ(WINAPI* selectObject)(HDC, HGDIOBJ);
    BOOL(WINAPI* deleteObject)(HGDIOBJ);
    HFONT(WINAPI* createFontW)(int, int, int, int, int, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD,
                               LPCWSTR);
    COLORREF(WINAPI* setTextColor)(HDC, COLORREF);
    int(WINAPI* setBkMode)(HDC, int);
    BOOL(WINAPI* textOutW)(HDC, int, int, LPCWSTR, int);
    BOOL(WINAPI* getTextExtentPoint32W)(HDC, LPCWSTR, int, LPSIZE);
    int(WINAPI* getTextFaceW)(HDC, int, LPWSTR);
    BOOL(WINAPI* gdiFlush)(void);
    int state;                      ///< 0 not tried, 1 loaded, -1 unavailable
    HDC dc;
    HBITMAP bitmap;
    HGDIOBJ oldBitmap;
    unsigned char* bits;            ///< the DIB: top-down BGRA, bitsW x bitsH (the text is white on black)
    int bitsW, bitsH;
    HFONT font;
    HGDIOBJ oldFont;
};
sGdi gGdi;

/** Loads gdi32 and makes the memory DC. @return 1 when GDI text can be drawn */
int GdiLoad()
{
    if (gGdi.state)
        return gGdi.state > 0;
    gGdi.state = -1;
    HMODULE dll = LoadLibraryA("gdi32.dll");
    if (!dll)
        return 0;
#define GDI_PROC(member, name) *(void**)&gGdi.member = (void*)GetProcAddress(dll, name)
    GDI_PROC(createCompatibleDC, "CreateCompatibleDC");
    GDI_PROC(createDIBSection, "CreateDIBSection");
    GDI_PROC(selectObject, "SelectObject");
    GDI_PROC(deleteObject, "DeleteObject");
    GDI_PROC(createFontW, "CreateFontW");
    GDI_PROC(setTextColor, "SetTextColor");
    GDI_PROC(setBkMode, "SetBkMode");
    GDI_PROC(textOutW, "TextOutW");
    GDI_PROC(getTextExtentPoint32W, "GetTextExtentPoint32W");
    GDI_PROC(getTextFaceW, "GetTextFaceW");
    GDI_PROC(gdiFlush, "GdiFlush");
#undef GDI_PROC
    if (!gGdi.createCompatibleDC || !gGdi.createDIBSection || !gGdi.selectObject || !gGdi.deleteObject
        || !gGdi.createFontW || !gGdi.setTextColor || !gGdi.setBkMode || !gGdi.textOutW || !gGdi.getTextExtentPoint32W
        || !gGdi.getTextFaceW || !gGdi.gdiFlush || !(gGdi.dc = gGdi.createCompatibleDC(0)))
        return 0;
    gGdi.setTextColor(gGdi.dc, RGB(255, 255, 255));
    gGdi.setBkMode(gGdi.dc, TRANSPARENT);
    gGdi.state = 1;
    return 1;
}

/** The DIB at least @p w x @p h, cleared to black. @return 0 when it cannot be made */
int GdiSurface(int w, int h)
{
    if (!gGdi.bits || w > gGdi.bitsW || h > gGdi.bitsH) {
        if (gGdi.bitmap) {
            gGdi.selectObject(gGdi.dc, gGdi.oldBitmap);
            gGdi.deleteObject(gGdi.bitmap);
        }
        gGdi.bits = 0;
        gGdi.bitsW = w > gGdi.bitsW ? w : gGdi.bitsW;
        gGdi.bitsH = h > gGdi.bitsH ? h : gGdi.bitsH;
        BITMAPINFO bi;
        memset(&bi, 0, sizeof bi);
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = gGdi.bitsW;
        bi.bmiHeader.biHeight = -gGdi.bitsH;    // top-down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        void* bits = 0;
        gGdi.bitmap = gGdi.createDIBSection(gGdi.dc, &bi, DIB_RGB_COLORS, &bits, 0, 0);
        if (!gGdi.bitmap)
            return 0;
        gGdi.oldBitmap = gGdi.selectObject(gGdi.dc, gGdi.bitmap);
        gGdi.bits = (unsigned char*)bits;
    }
    gGdi.gdiFlush();
    memset(gGdi.bits, 0, (size_t)gGdi.bitsW * gGdi.bitsH * 4);
    return 1;
}

/** A string's width in the GDI font. */
int GdiWidth(const char* s)
{
    WCHAR w[kText];
    int n = 0;
    for (; s[n] && n < kText; n++)
        w[n] = (WCHAR)(unsigned char)s[n];
    SIZE size = {0, 0};
    gGdi.getTextExtentPoint32W(gGdi.dc, w, n, &size);
    return (int)size.cx;
}

/** Selects the first of the UI-like fonts Windows has, @p em pixels to the em. @return 1 when one was made */
int GdiFont(int em)
{
    static const struct {
        const WCHAR* face;
        int weight;
    } kFaces[] = {
        {L"Bahnschrift SemiBold", FW_NORMAL}, {L"Bahnschrift", FW_SEMIBOLD}, {L"Segoe UI Semibold", FW_NORMAL},
        {L"Segoe UI", FW_SEMIBOLD}, {L"Arial", FW_BOLD},
    };
    if (gGdi.font) {
        gGdi.selectObject(gGdi.dc, gGdi.oldFont);
        gGdi.deleteObject(gGdi.font);
        gGdi.font = 0;
    }
    for (int i = 0; i < (int)(sizeof kFaces / sizeof kFaces[0]); i++) {
        HFONT f = gGdi.createFontW(-em, 0, 0, 0, kFaces[i].weight, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS,
                                   CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, kFaces[i].face);
        if (!f)
            continue;
        HGDIOBJ old = gGdi.selectObject(gGdi.dc, f);
        WCHAR got[64];
        int n = gGdi.getTextFaceW(gGdi.dc, 64, got);
        if (n > 0 && !wcsncmp(got, kFaces[i].face, wcslen(got) < 10 ? wcslen(got) : 10)) {
            static int sLogged;
            if (!sLogged++)
                HostLog("perf", "overlay font: %ls, %d px", got, em);
            gGdi.font = f;
            gGdi.oldFont = old;
            return 1;
        }
        gGdi.selectObject(gGdi.dc, old);
        gGdi.deleteObject(f);
    }
    return 0;
}
#endif

/** Makes the font for boxes @p boxH pixels high (the metrics: digit cell, caps' height and offset). */
void FontFor(int boxH)
{
    if (gFont.boxH == boxH)
        return;
    gFont.boxH = boxH;
    gFont.gdi = 0;
#ifdef _WIN32
    if (GdiLoad() && GdiFont((boxH * 16 + 12) / 25) && GdiSurface(boxH * 2, boxH * 2)) {
        gFont.digitW = 0;
        for (char c = '0'; c <= '9'; c++) {
            char s[2] = {c, 0};
            int w = GdiWidth(s);
            gFont.digitW = w > gFont.digitW ? w : gFont.digitW;
        }
        gGdi.textOutW(gGdi.dc, 0, 0, L"H", 1);  // the caps' rows: where "H" has ink
        gGdi.gdiFlush();
        int top = -1, bottom = -1;
        for (int y = 0; y < boxH * 2; y++)
            for (int x = 0; x < boxH * 2; x++)
                if (gGdi.bits[((size_t)y * gGdi.bitsW + x) * 4 + 1] > 96) {
                    top = top < 0 ? y : top;
                    bottom = y;
                }
        if (top >= 0) {
            gFont.capTop = top;
            gFont.capH = bottom - top + 1;
            gFont.gdi = 1;
            return;
        }
    }
#endif
    gFont.scale = boxH >= 28 ? boxH / 14 : 1;
    gFont.digitW = 8 * gFont.scale;
    gFont.capTop = 0;
    gFont.capH = 7 * gFont.scale;
}

/** A string's width. */
int TextWidth(const char* s)
{
#ifdef _WIN32
    if (gFont.gdi)
        return GdiWidth(s);
#endif
    return (int)strlen(s) * 8 * gFont.scale;
}

/** Starts a mask of @p w x @p h, all clear. @return 0 when it cannot be made */
int MaskBegin(int w, int h)
{
#ifdef _WIN32
    if (gFont.gdi)
        return GdiSurface(w, h);
#endif
    if (w * h > gFont.maskW * gFont.maskH) {
        free(gFont.mask);
        gFont.mask = (unsigned char*)malloc((size_t)w * h);
        if (!gFont.mask) {
            gFont.maskW = gFont.maskH = 0;
            return 0;
        }
    }
    gFont.maskW = w;
    gFont.maskH = h;
    memset(gFont.mask, 0, (size_t)w * h);
    return 1;
}

/** Draws @p s into the mask from (@p x, @p capY: the caps' top row). */
void MaskText(int x, int capY, const char* s)
{
#ifdef _WIN32
    if (gFont.gdi) {
        WCHAR w[kText];
        int n = 0;
        for (; s[n] && n < kText; n++)
            w[n] = (WCHAR)(unsigned char)s[n];
        gGdi.textOutW(gGdi.dc, x, capY - gFont.capTop, w, n);
        return;
    }
#endif
    int k = gFont.scale;
    for (; *s; s++, x += 8 * k) {
        const unsigned char* g = GfxConsoleGlyph((unsigned char)*s);
        for (int row = 0; g && row < 8; row++)
            for (int col = 0; col < 8; col++)
                if (g[row] >> col & 1)
                    for (int y = capY + row * k; y < capY + (row + 1) * k; y++)
                        for (int xx = x + col * k; xx < x + (col + 1) * k; xx++)
                            if (y >= 0 && y < gFont.maskH && xx >= 0 && xx < gFont.maskW)
                                gFont.mask[(size_t)y * gFont.maskW + xx] = 255;
    }
}

/** The mask's coverage at (@p x, @p y) (0..255). */
inline int Coverage(int x, int y)
{
#ifdef _WIN32
    if (gFont.gdi)
        return gGdi.bits[((size_t)y * gGdi.bitsW + x) * 4 + 1];
#endif
    return gFont.mask[(size_t)y * gFont.maskW + x];
}

// ---- the row -------------------------------------------------------------------------------------------------------

/** A millisecond value: one decimal under 10, whole above; "--" when not measured. */
void Ms(char* out, float ms)
{
    if (ms < 0.0f)
        snprintf(out, kText, "--");
    else if (ms < 9.95f)
        snprintf(out, kText, "%.1f", ms);
    else
        snprintf(out, kText, "%.0f", ms < 9999.0f ? ms : 9999.0f);
}

/** The value's colour: @p bad past @p badAt, @p warn past @p warnAt (lower is better). */
sRgba Tint(float v, float warnAt, float badAt)
{
    return v < 0.0f ? kValue : v > badAt ? kBad : v > warnAt ? kWarn : kValue;
}

/** The notice (PlatPerfSetNotice) as last read: shown first, also while the overlay is off. */
char gNotice[kText];
/** Round N3E: the SERVER TICK box's unit, this machine's lead over the server's tick. */
char gAhead[16];
/** Round NC: the ROLLBACK box's unit, with the coalescing level ("x2": a rollback at most every 2 ticks). */
char gCoalesce[16];

/** Reads the notice. @return its serial */
unsigned int ReadNotice()
{
    return PlatPerfNotice(gNotice, sizeof gNotice);
}

/** 1 when anything is to be drawn: the overlay, or a notice. */
int Shown()
{
    ReadNotice();
    return PlatPerfOverlayOn() || gNotice[0];
}

/** Round N3E: the network boxes (@p items' kPlatPerfNetItems) of an online race into @p out, after the performance
 *  boxes on the same line (round N3G: Update lays them out). @return how many */
int NetBoxes(const sPlatPerfNet& net, unsigned int items, sBox* out, int max)
{
    int n = 0;
    for (unsigned int bit = kPlatPerfPing; bit <= kPlatPerfNetState && n < max; bit <<= 1) {
        if (!(items & bit))
            continue;
        sBox& b = out[n];
        b.unit = " MS";
        b.cells = 4;
        b.colour = kValue;
        b.row = 0;
        switch (bit) {
        case kPlatPerfPing:
            snprintf(b.label, kText, "PING:");
            Ms(b.value, net.pingMs);
            b.colour = Tint(net.pingMs, 80.0f, 150.0f);
            break;
        case kPlatPerfJitter:
            snprintf(b.label, kText, "JITTER:");
            Ms(b.value, net.jitterMs);
            b.colour = Tint(net.jitterMs, 8.0f, 20.0f);
            break;
        case kPlatPerfLoss:
            snprintf(b.label, kText, "LOSS IN/OUT:");
            if (net.lossInPct < 0.0f || net.lossOutPct < 0.0f)
                snprintf(b.value, kText, "--");
            else
                snprintf(b.value, kText, "%.1f/%.1f", net.lossInPct, net.lossOutPct);
            b.unit = " %";
            b.cells = 8;
            b.colour = Tint(net.lossInPct > net.lossOutPct ? net.lossInPct : net.lossOutPct, 1.0f, 5.0f);
            break;
        case kPlatPerfLead:
            snprintf(b.label, kText, "INPUT LEAD:");
            Ms(b.value, net.leadMs);
            break;
        case kPlatPerfRollback:
            snprintf(b.label, kText, "ROLLBACK:");
            if (net.resimPerS < 0.0f)
                snprintf(b.value, kText, "--");
            else
                snprintf(b.value, kText, "%.0f/S %d", net.resimPerS < 999.0f ? net.resimPerS : 999.0f,
                         net.rollbackMax < 99 ? net.rollbackMax : 99);
            // round NC: the coalescing level (a rollback at most every N ticks), when on
            snprintf(gCoalesce, sizeof gCoalesce, net.coalesce > 0 ? " T x%d" : " T", net.coalesce);
            b.unit = gCoalesce;
            b.cells = 7;
            b.colour = Tint(net.resimPerS, 60.0f, 240.0f);
            break;
        case kPlatPerfServerTick:
            snprintf(b.label, kText, "SERVER TICK:");
            snprintf(b.value, kText, "%d", net.serverTick);
            snprintf(gAhead, sizeof gAhead, " (%+d)", net.ahead);
            b.unit = gAhead;
            b.cells = 6;
            break;
        case kPlatPerfNetState:
            snprintf(b.label, kText, "NET:");
            snprintf(b.value, kText, "%s", net.state);
            b.unit = "";
            b.cells = (TextWidth(b.value) + gFont.digitW - 1) / (gFont.digitW > 0 ? gFont.digitW : 1);
            b.colour = !strcmp(net.state, "PLAYER") ? kValue : kWarn;
            break;
        }
        n++;
    }
    return n;
}

/** The boxes for @p v and the items @p items, after the notice's when there is one; then round N3E's network row
 *  (@p net, online only). @return how many */
int Boxes(const sPlatPerfView& v, const sPlatPerfNet& net, unsigned int items, sBox* out)
{
    static int sHadGpu;
    sHadGpu |= v.gpuMs >= 0.0f;
    int n = 0;
    if (gNotice[0]) {
        sBox& b = out[n++];
        b.label[0] = 0;
        snprintf(b.value, kText, "%s", gNotice);
        b.unit = "";
        b.cells = (TextWidth(gNotice) + gFont.digitW - 1) / (gFont.digitW > 0 ? gFont.digitW : 1);
        b.colour = kWarn;
        b.row = 0;
    }
    for (unsigned int bit = 1; bit <= kPlatPerfTickRate && n < kMaxBoxes; bit <<= 1) {
        if (!(items & bit))
            continue;
        sBox& b = out[n];
        b.unit = " MS";
        b.cells = 4;
        b.colour = kValue;
        b.row = 0;
        switch (bit) {
        case kPlatPerfFps:
            snprintf(b.label, kText, "FPS:");
            snprintf(b.value, kText, v.serial ? "%.0f" : "--", v.fps < 9999.0f ? v.fps : 9999.0f);
            b.unit = "";
            b.colour = !v.serial ? kValue : v.fps < 30.0f ? kBad : v.fps < 57.0f ? kWarn : kValue;
            break;
        case kPlatPerfFrameTime:
            snprintf(b.label, kText, "FRAME TIME:");
            Ms(b.value, v.serial ? v.frameMs : -1.0f);
            break;
        case kPlatPerfCpu:
            snprintf(b.label, kText, "CPU TIME:");
            Ms(b.value, v.serial ? v.cpuMs : -1.0f);
            b.colour = Tint(v.serial ? v.cpuMs : -1.0f, 12.0f, 16.7f);
            break;
        case kPlatPerfTick:
            if (!v.paced)
                continue;                   // at native it is CPU TIME
            snprintf(b.label, kText, "TICK TIME:");
            Ms(b.value, v.serial ? v.tickMs : -1.0f);
            b.colour = Tint(v.serial ? v.tickMs : -1.0f, 12.0f, 16.7f);
            break;
        case kPlatPerfGpu:
            if (!sHadGpu)
                continue;                   // no GPU timing (the software back end)
            snprintf(b.label, kText, "GPU TIME:");
            Ms(b.value, v.gpuMs);
            b.colour = Tint(v.gpuMs, 12.0f, 16.7f);
            break;
        case kPlatPerfLatency:
            snprintf(b.label, kText, "INPUT LATENCY:");
            Ms(b.value, v.latencyMs);
            b.colour = Tint(v.latencyMs, 33.0f, 50.0f);
            break;
        case kPlatPerfTickRate:
            snprintf(b.label, kText, "TICK RATE:");
            snprintf(b.value, kText, v.serial ? "%.0f" : "--", v.tickHz);
            b.unit = " HZ";
            b.cells = 3;
            break;
        }
        n++;
    }
    if (net.on && PlatPerfOverlayOn())
        n += NetBoxes(net, items, out + n, kMaxBoxes - n);
    if (PlatPerfOverlayOn() && n < kMaxBoxes) {     // round VS: the build's version (hostlog.h), last on the line
        sBox& b = out[n++];
        snprintf(b.label, kText, "BUILD:");
        snprintf(b.value, kText, "%s", HostBuildLabel());
        b.unit = "";
        b.cells = (TextWidth(b.value) + gFont.digitW - 1) / (gFont.digitW > 0 ? gFont.digitW : 1);
        b.colour = kLabel;
        b.row = 0;
    }
    return n;
}

/** Fills [x0, x1) x [y0, y1) of an RGBA buffer (@p w wide) with @p c. */
void Fill(unsigned char* px, int w, int x0, int y0, int x1, int y1, sRgba c)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            unsigned char* p = px + ((size_t)y * w + x) * 4;
            p[0] = c.r, p[1] = c.g, p[2] = c.b, p[3] = c.a;
        }
}

/** Puts the mask's coverage over [x0, x1) x [y0, y1) in colour @p c (straight alpha, over what is there). */
void Ink(unsigned char* px, int w, int y0, int y1, int x0, int x1, sRgba c)
{
    for (int y = y0; y < y1; y++)
        for (int x = x0; x < x1; x++) {
            int a = Coverage(x, y) * c.a / 255;
            if (!a)
                continue;
            unsigned char* p = px + ((size_t)y * w + x) * 4;
            int da = p[3] * (255 - a) / 255;          // what shows of the box under the ink
            int oa = a + da;
            for (int k = 0; k < 3; k++) {
                int ink = k == 0 ? c.r : k == 1 ? c.g : c.b;
                p[k] = (unsigned char)((ink * a + p[k] * da + oa / 2) / oa);
            }
            p[3] = (unsigned char)oa;
        }
}

/** The overlay's pixels on the CPU. */
struct sRow {
    unsigned char* px;              ///< w x h RGBA8 (straight alpha)
    int w, h, cap;
    unsigned int serial, items, notice, net;
    int targetW, targetH;
    int valid;
};
sRow gRow;

/** Re-rasterises the row for a @p width x @p height target when the values, the items or the size changed.
 *  @return 1 when the pixels changed */
int Update(int width, int height)
{
    sPlatPerfView v;
    unsigned int serial = PlatPerfView(&v);
    unsigned int items = PlatPerfOverlayOn() ? PlatPerfItems() : 0;
    unsigned int notice = ReadNotice();
    sPlatPerfNet net;
    unsigned int netSerial = PlatPerfNetView(&net);
    if (gRow.valid && serial == gRow.serial && items == gRow.items && notice == gRow.notice && width == gRow.targetW
        && height == gRow.targetH && netSerial == gRow.net)
        return 0;
    gRow.valid = 0;
    gRow.notice = notice;
    gRow.net = netSerial;
    gRow.serial = serial;
    gRow.items = items;
    gRow.targetW = width;
    gRow.targetH = height;
    int boxH = (height * 9 + 200) / 400;    // 1080: 24, 1440: 32, 2160: 49
    boxH = boxH < 12 ? 12 : boxH;
    FontFor(boxH);
    int pad = (boxH + 1) / 3, gap = boxH >= 16 ? boxH / 8 : 2, edge = boxH >= 24 ? boxH / 12 : 1;
    int space = TextWidth(" ") > 0 ? TextWidth(" ") : boxH / 4;
    sBox boxes[kMaxBoxes];
    int n = Boxes(v, net, items, boxes), widths[kMaxBoxes], total = 0, rowW = 0, rows = 1, line = 0;
    // Round N3G: one line, the network boxes (online) after the performance ones. A line a little too long first
    // gives up to a third of each box's inner margin; past that, a box that would cross the target's right edge
    // starts the next line (the user's "a 2nd row only when there is not enough room")
    for (int i = 0; i < n; i++) {
        widths[i] = edge + TextWidth(boxes[i].label) + space + boxes[i].cells * gFont.digitW + TextWidth(boxes[i].unit);
        line += (i ? gap : 0) + widths[i] + 2 * pad;
    }
    if (n > 0 && line > width) {
        int tight = pad - (line - width + 2 * n - 1) / (2 * n);
        if (tight >= pad - pad / 3)
            pad = tight;
    }
    for (int i = 0; i < n; i++) {
        widths[i] += 2 * pad;
        if (rowW > 0 && rowW + gap + widths[i] > width) {
            rows++;
            rowW = 0;
        }
        rowW += (rowW ? gap : 0) + widths[i];
        boxes[i].row = rows - 1;
        total = rowW > total ? rowW : total;
    }
    if (total > width)
        total = width;
    static int sLogged[3] = {-1, -1, -1};
    if (n > 0 && (rows != sLogged[0] || n != sLogged[1] || width != sLogged[2])) {
        sLogged[0] = rows, sLogged[1] = n, sLogged[2] = width;  // a change: the items, the window, online or not
        HostLog("perf", "overlay: %d box%s on %d line%s, %d of %d px (one line: %d px; margins %d px)", n,
                n == 1 ? "" : "es", rows, rows == 1 ? "" : "s", total, width, line, pad);
    }
    if (n == 0 || total <= 0) {
        gRow.w = 0;
        gRow.valid = 1;
        return 1;
    }
    int rowH = boxH + gap, allH = rows * boxH + (rows - 1) * gap;    // a wrapped line under the one before
    if (total * allH > gRow.cap) {
        free(gRow.px);
        gRow.cap = total * allH;
        gRow.px = (unsigned char*)malloc((size_t)gRow.cap * 4);
        if (!gRow.px) {
            gRow.cap = gRow.w = 0;
            return 0;
        }
    }
    gRow.w = total;
    gRow.h = allH;
    memset(gRow.px, 0, (size_t)total * allH * 4);
    if (!MaskBegin(total, allH))
        return 0;
    struct {
        int x0, x1, y0;
        sRgba c;
    } spans[kMaxBoxes * 3];
    int numSpans = 0, x = 0;
    for (int i = 0; i < n; i++) {
        const sBox& b = boxes[i];
        if (i > 0 && b.row != boxes[i - 1].row)
            x = 0;
        int y0 = b.row * rowH, capY = y0 + (boxH - gFont.capH + 1) / 2;
        if (x >= total)
            continue;
        int x1 = x + widths[i] < total ? x + widths[i] : total;
        Fill(gRow.px, total, x, y0, x1, y0 + boxH, kBox);
        Fill(gRow.px, total, x, y0, x + edge < x1 ? x + edge : x1, y0 + boxH, kAccent);
        int tx = x + edge + pad, lw = TextWidth(b.label);
        MaskText(tx, capY, b.label);
        spans[numSpans].x0 = tx, spans[numSpans].x1 = tx + lw, spans[numSpans].y0 = y0, spans[numSpans++].c = kLabel;
        int fieldEnd = tx + lw + space + b.cells * gFont.digitW, cx = fieldEnd;
        for (int k = (int)strlen(b.value) - 1; k >= 0; k--) {     // right-aligned; digits in fixed cells
            char ch[2] = {b.value[k], 0};
            int cw = b.value[k] >= '0' && b.value[k] <= '9' ? gFont.digitW : TextWidth(ch);
            cx -= cw;
            MaskText(cx + (cw - TextWidth(ch)) / 2, capY, ch);
        }
        spans[numSpans].x0 = cx, spans[numSpans].x1 = fieldEnd, spans[numSpans].y0 = y0;
        spans[numSpans++].c = b.colour;
        MaskText(fieldEnd, capY, b.unit);
        spans[numSpans].x0 = fieldEnd, spans[numSpans].x1 = fieldEnd + TextWidth(b.unit), spans[numSpans].y0 = y0;
        spans[numSpans++].c = kLabel;
        x += widths[i] + gap;
    }
#ifdef _WIN32
    if (gFont.gdi)
        gGdi.gdiFlush();
#endif
    for (int i = 0; i < numSpans; i++) {
        int x0 = spans[i].x0 < 0 ? 0 : spans[i].x0, x1 = spans[i].x1 > total ? total : spans[i].x1;
        Ink(gRow.px, total, spans[i].y0, spans[i].y0 + boxH, x0, x1, spans[i].c);
    }
    gRow.valid = 1;
    return 1;
}

} // namespace

void GfxPerfOverlayDrawRgba(unsigned char* rgba, int width, int height, int pitch)
{
    if (!rgba || !Shown())
        return;
    Update(width, height);
    if (!gRow.valid || !gRow.w)
        return;
    int h = gRow.h < height ? gRow.h : height, w = gRow.w < width ? gRow.w : width;
    for (int y = 0; y < h; y++) {
        unsigned char* d = rgba + (size_t)y * pitch;
        const unsigned char* s = gRow.px + (size_t)y * gRow.w * 4;
        for (int x = 0; x < w; x++, d += 4, s += 4)
            for (int k = 0; k < 3; k++)
                d[k] = (unsigned char)((d[k] * (255 - s[3]) + s[k] * s[3] + 127) / 255);
    }
}

#ifdef _WIN32

namespace {

cGfxScreenPanel gPanel("perf overlay");

/** GPU TIME's query sets: a ring, each read back once its results are there. */
enum { kGpuSlots = 8 };
struct sGpuSlot {
    ID3D11Query* disjoint;
    ID3D11Query* begin;
    ID3D11Query* end;
    int state;                      ///< 0 free, 1 begun, 2 ended (results pending), 3 ended, not counted
};
struct sGpu {
    ID3D11Device* device;
    sGpuSlot slots[kGpuSlots];
    int next, open, failed;
};
sGpu gGpu = {0, {}, 0, -1, 0};

/** Releases a COM object and clears the pointer. */
template <class T> void Release(T*& p)
{
    if (p)
        p->Release();
    p = 0;
}

/** The query sets for @p device. @return 0 when they cannot be made */
int GpuCreate(ID3D11Device* device)
{
    for (int i = 0; i < kGpuSlots; i++) {
        Release(gGpu.slots[i].disjoint);
        Release(gGpu.slots[i].begin);
        Release(gGpu.slots[i].end);
        gGpu.slots[i].state = 0;
    }
    gGpu.device = device;
    gGpu.open = -1;
    D3D11_QUERY_DESC dd = {D3D11_QUERY_TIMESTAMP_DISJOINT, 0}, td = {D3D11_QUERY_TIMESTAMP, 0};
    for (int i = 0; i < kGpuSlots; i++) {
        sGpuSlot& s = gGpu.slots[i];
        if (FAILED(device->CreateQuery(&dd, &s.disjoint)) || FAILED(device->CreateQuery(&td, &s.begin))
            || FAILED(device->CreateQuery(&td, &s.end))) {
            HostLog("perf", "D3D11: cannot make timestamp queries: no GPU TIME");
            return 0;
        }
    }
    return 1;
}

/** Reads back every query set whose results are there (never waits). */
void GpuPoll(ID3D11DeviceContext* context)
{
    for (int i = 0; i < kGpuSlots; i++) {
        sGpuSlot& s = gGpu.slots[i];
        if (s.state < 2)
            continue;
        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT dj;
        UINT64 t0, t1;
        if (context->GetData(s.disjoint, &dj, sizeof dj, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK
            || context->GetData(s.begin, &t0, sizeof t0, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK
            || context->GetData(s.end, &t1, sizeof t1, D3D11_ASYNC_GETDATA_DONOTFLUSH) != S_OK)
            continue;
        if (s.state == 2 && !dj.Disjoint && dj.Frequency && t1 >= t0)
            PlatPerfGpuTime((unsigned long long)((double)(t1 - t0) * 1e9 / (double)dj.Frequency));
        s.state = 0;
    }
}

} // namespace

void GfxPerfGpuBegin(ID3D11Device* device, ID3D11DeviceContext* context)
{
    if (!PlatPerfWantGpu() || !device || !context || (gGpu.failed && gGpu.device == device))
        return;
    if (gGpu.device != device)
        gGpu.failed = !GpuCreate(device);
    if (gGpu.failed)
        return;
    if (gGpu.open >= 0) {                   // the last picture was never presented: close it, uncounted
        sGpuSlot& o = gGpu.slots[gGpu.open];
        context->End(o.end);
        context->End(o.disjoint);
        o.state = 3;
        gGpu.open = -1;
    }
    GpuPoll(context);
    sGpuSlot& s = gGpu.slots[gGpu.next];
    if (s.state != 0)
        return;                             // still in flight: this picture is not timed
    context->Begin(s.disjoint);
    context->End(s.begin);
    s.state = 1;
    gGpu.open = gGpu.next;
    gGpu.next = (gGpu.next + 1) % kGpuSlots;
}

void GfxPerfGpuEnd(ID3D11DeviceContext* context)
{
    if (gGpu.open < 0 || !context)
        return;
    sGpuSlot& s = gGpu.slots[gGpu.open];
    context->End(s.end);
    context->End(s.disjoint);
    s.state = 2;
    gGpu.open = -1;
}

void GfxPerfOverlayDrawD3D11(ID3D11Device* device, ID3D11DeviceContext* context, ID3D11RenderTargetView* target,
                             int width, int height)
{
    if (!device || !context || !target || width <= 0 || height <= 0 || !Shown())
        return;
    unsigned long long t0 = HostMonotonicNs();
    int changed = Update(width, height);
    if (gRow.valid && gRow.w > 0 && !gPanel.draw(device, context, target, gRow.px, gRow.w, gRow.h, changed))
        gRow.valid = 0;
    PlatPerfOverlayCost(HostMonotonicNs() - t0);
}

#endif /* _WIN32 */
