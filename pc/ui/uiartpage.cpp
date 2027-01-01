// pc/ui/uiartpage.cpp: our art's test page (round ACART). Host build only; a development build's.
//
// SSX3_UI_ART_PAGE=N draws page N in the place of whatever pc/ui screen is up, each item at the size a page uses it and
// larger, on the hub's dark and a light page: 1 signs, marks, level frames, the crest; 2 banners; 3 nameplates; 4 loading
// cards. "N,N,..." shows them in turn, two seconds each (a frame dump of them all in one run).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "uiint.h"
#include "../hub/hubui.h"

namespace {

const char* const kSigns[] = {"green", "blue", "black", "double"};
const char* const kMarks[] = {"two-up", "lightning", "signature", "paw-print"};
const char* const kFrames[] = {"four-corners", "compass", "everest", "last-chair"};
const char* const kBanners[] = {"start-gate",  "untouched",  "three-peaks",  "finish-line", "snowfall",
                                "full-house", "ten-riders", "cloud-line", "split-screen"};
const char* const kPlates[] = {"blue-run", "pinewood", "rope", "podium", "brushed-steel", "neon", "disco", "blueprint"};
const char* const kCards[] = {"film-strip", "trail-map", "photo-finish", "postcard"};
const char kWide[] = "WWWWWWWWWWWWWWWW";        ///< a name of 16 wide letters
const unsigned int kDark = 0xFF3A2410u, kLight = 0xFFF6EFE6u;

/** A row of a roster in @p r: its level, name and second line, as the lobby lays them out. */
void Row(const PcUiRect& r, const char* frame, const char* mark, const char* second)
{
    PcHubUiLevelFrame(r.x + 42.0f, r.y + 0.5f * r.h, 17.0f, 100, frame, 1.0f);
    float w = PcUiText(r.x + 72.0f, r.y + 0.5f * r.h - 30.0f, 27.0f, kPcUiWhite, kWide, kPcUiBold | kPcUiShadow);
    PcUiText(r.x + 72.0f, r.y + 0.5f * r.h + 4.0f, 20.0f, kPcUiSoft, second, kPcUiShadow);
    PcUiArtMark(mark, r.x + 72.0f + w + 8.0f, r.y + 0.5f * r.h - 28.0f, 24.0f, 1.0f);
}

void Small(const PcUiRect& all, unsigned int back, unsigned int ink)
{
    PcUiBox(all, back, back, false, 0.0f, 0, 0.0f);
    float x = all.x + 30.0f, y = all.y + 24.0f;
    for (int i = 0; i < 4; i++) {
        static const float kSizes[] = {16.0f, 24.0f, 40.0f, 96.0f};
        float cx = x, cy = y + i * 104.0f;
        for (int k = 0; k < 4; k++) {
            PcUiRect r = {cx, cy + 0.5f * (96.0f - kSizes[k]), kSizes[k], kSizes[k]};
            PcUiArtSign(kSigns[i], r, 1.0f);
            cx += kSizes[k] + 12.0f;
        }
        for (int k = 0; k < 4; k++) {
            PcUiArtMark(kMarks[i], cx + 20.0f, cy + 0.5f * (96.0f - kSizes[k]), kSizes[k], 1.0f);
            cx += kSizes[k] + 12.0f;
        }
    }
    y += 4 * 104.0f;
    for (int i = 0; i < 4; i++) {
        PcHubUiLevelFrame(x + 72.0f + i * 150.0f, y + 74.0f, 58.0f, i == 3 ? 100 : 47, kFrames[i], 1.0f);
        PcHubUiLevelFrame(x + 40.0f + i * 150.0f, y + 190.0f, 34.0f, 100, kFrames[i], 1.0f);
        PcHubUiLevelFrame(x + 110.0f + i * 150.0f, y + 190.0f, 17.0f, 47, kFrames[i], 1.0f);
    }
    PcUiRect big = {x, y + 246.0f, 232.0f, 290.0f}, mid = {x + 260.0f, y + 340.0f, 120.0f, 150.0f};
    PcUiArtCrest(big, 1.0f);
    PcUiArtCrest(mid, 1.0f);
    PcUiRect d = PcUiArtCrestDate(big);
    PcUiText(d.x + 0.5f * d.w, d.y + 2.0f, 20.0f, 0xFF301C0Cu, "1 Jan 2027", kPcUiAlignCentre);
    PcUiText(x + 400.0f, y + 400.0f, 22.0f, ink, "Crest 232 and 120", 0);
}

void Page(int page)
{
    const float W = PcUiWidth();
    PcUiRect all = {0.0f, 0.0f, W, 1080.0f};
    PcUiBox(all, kDark, kDark, false, 0.0f, 0, 0.0f);
    const float m = 40.0f;
    if (page == 1) {
        PcUiRect l = {0.0f, 0.0f, 0.5f * W, 1080.0f}, r = {0.5f * W, 0.0f, 0.5f * W, 1080.0f};
        Small(l, kDark, kPcUiWhite);
        Small(r, kLight, 0xFF301C0Cu);
    } else if (page == 2) {
        const float w = 0.5f * (W - 3.0f * m);
        for (int i = 0; i < 9; i++) {
            PcUiRect r = {m + (i % 2) * (w + m), 24.0f + (i / 2) * 172.0f, w, 84.0f};
            PcUiArtBannerId(kBanners[i], r, 1.0f, 72.0f + PcUiTextWidth(27.0f, kWide) + 32.0f);
            Row(r, "everest", "paw-print", kBanners[i]);
            PcUiRect big = {r.x, r.y + 92.0f, 300.0f, 56.0f}, s = {r.x + 316.0f, r.y + 104.0f, w - 316.0f, 6.0f},
                     s2 = {r.x + 316.0f, r.y + 124.0f, w - 316.0f, 14.0f};
            PcUiArtBannerId(kBanners[i], big, 1.0f);
            PcUiArtBannerId(kBanners[i], s, 1.0f);
            PcUiArtBannerId(kBanners[i], s2, 1.0f);
        }
        PcUiRect h = {m, 884.0f, W - 2.0f * m, 170.0f};     // a profile's header
        PcUiArtBannerId("three-peaks", h, 1.0f);
        PcUiText(h.x + 140.0f, h.y + 20.0f, 40.0f, kPcUiWhite, kWide, kPcUiBold | kPcUiShadow);
        PcHubUiLevelFrame(h.x + 74.0f, h.y + 85.0f, 46.0f, 100, "last-chair", 1.0f);
    } else if (page == 3) {
        const float w = 0.5f * (W - 3.0f * m);
        for (int i = 0; i < 8; i++) {
            PcUiRect r = {m + (i % 2) * (w + m), 24.0f + (i / 2) * 100.0f, w, 84.0f};
            PcUiBox(r, 0xFF6A4420u, 0xFF4A2C14u, true, 0.0f, 0, 0.0f);
            Row(r, kFrames[i % 4], kMarks[i % 4], kPlates[i]);
            PcUiArtNameplate(kPlates[i], r, 1.0f);
            PcUiRect n = {m + (i % 4) * 0.25f * (W - 2.0f * m), 436.0f + (i / 4) * 60.0f, 0.25f * (W - 2.0f * m) - 16.0f, 44.0f};
            PcUiBox(n, 0xFF6A4420u, 0xFF4A2C14u, true, 0.0f, 0, 0.0f);      // a friend's low row
            PcUiText(n.x + 20.0f, n.y + 11.0f, 20.0f, kPcUiWhite, "Nameplate 44", kPcUiShadow);
            PcUiArtNameplate(kPlates[i], n, 1.0f);
        }
        const float cw = (W - 2.0f * m - 7.0f * 20.0f) / 8.0f;
        for (int i = 0; i < 8; i++) {
            PcUiRect c = {m + i * (cw + 20.0f), 572.0f, cw, 230.0f}, e = {m + (i % 4) * 0.25f * (W - 2.0f * m), 826.0f + (i / 4) * 124.0f,
                                                                          0.25f * (W - 2.0f * m) - 16.0f, 112.0f};
            PcUiBox(c, 0xFF6A4420u, 0xFF4A2C14u, true, 0.0f, 0, 0.0f);
            PcUiArtNameplate(kPlates[i], c, 1.0f);
            PcUiBox(e, kLight, kLight, false, 0.0f, 0, 0.0f);
            PcUiText(e.x + 30.0f, e.y + 44.0f, 24.0f, 0xFF301C0Cu, kPlates[i], 0);
            PcUiArtNameplate(kPlates[i], e, 1.0f);
        }
    } else {
        float uv[4];
        const int ok = PcUiCoursePicture(0, uv);
        const float step = (W - 2.0f * m) / 4.0f;
        for (int i = 0; i < 4; i++) {
            const float x = m + i * step, big = step - 24.0f;
            PcUiRect c[4] = {{x, 30.0f, 292.0f, 292.0f}, {x, 340.0f, 196.0f, 196.0f}, {x, 556.0f, big, big * 0.62f},
                             {x + 212.0f, 340.0f, 120.0f, 120.0f}};
            for (int k = 0; k < 4; k++) {
                if (k == 3 && c[k].x + c[k].w > x + step)
                    c[k].w = c[k].h = x + step - 8.0f - c[k].x;
                if (ok)
                    PcUiImage(PcUiArtCardInner(kCards[i], c[k]), uv, kPcUiWhite, 0.0f, false);
                else
                    PcUiBox(c[k], 0xFFD8A060u, 0xFF804020u, true, 0.0f, 0, 0.0f);
                PcUiArtCard(kCards[i], c[k], 1.0f);
            }
            PcUiText(x, 1000.0f, 26.0f, kPcUiWhite, kCards[i], 0);
        }
    }
}

} // namespace

void PcUiArtPage(void)
{
    static const char* sPages = getenv("SSX3_UI_ART_PAGE");
    if (!sPages || !sPages[0])
        return;
    static int sFrame;
    int count = 1, want, page = 0;
    for (const char* p = sPages; *p; p++)
        count += *p == ',';
    want = (sFrame++ / 120) % count;
    const char* p = sPages;
    for (; want > 0 && p; want--)
        p = strchr(p, ',') + 1;
    page = atoi(p);
    PcUiListClear();
    Page(page);
}
