// pc/ui/uirewards.cpp: the achievements' art on the canvas (round ACART; pc/ui/ui.h). Host build only.
//
// The pictures come from uirewards.inc, which tools/pc/brand/make_rewards.py draws (flat shapes, no game art): a page of
// sprites in pc/ui's atlas from row 2816 on, beside uiart.inc's. Signs, marks, frames and the crest are one sprite each.
// A nameplate and a loading card are borders in slices: a corner keeps its shape, a side repeats a whole number of times
// (stretched a little to fit), so they go round a box of any shape. A banner is a run of colour with its picture at the
// right end, or, in a low box, a repeated stripe.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"
#include "uiint.h"
#include "../../host/gfx/uipass.h"
#include "../../host/plat/hostlog.h"
#include "../tracks/thumbs.h"

namespace {

#include "uirewards.inc"

const int kRewardY = 2816;      ///< the page's first row in the atlas
typedef char RewardsFit[kRewardY + kPcUiRewardPageH <= kGfxUiAtlasHeight && kPcUiRewardPageW == kGfxUiAtlasSize ? 1 : -1];
int gRewards;                   // 1 in the atlas

const float kPlateCorner = 40.0f, kPlateRepeat = 80.0f;     ///< make_rewards.py's PC and PS - 2 PC
const float kCardCorner = 72.0f, kCardRepeat = 72.0f;       ///< its CC and CS - 2 CC
const float kBannerAspect = 3.0f, kStripeAspect = 24.0f, kStripeMost = 20.0f;

template <class T, int N> const T* Find(const T (&list)[N], const char* id)
{
    for (int i = 0; id && i < N; i++)
        if (!strcmp(list[i].id, id))
            return &list[i];
    return 0;
}

/** The largest box of shape @p aspect (width / height) in the middle of @p r. */
PcUiRect Fit(const PcUiRect& r, float aspect)
{
    PcUiRect o = r;
    if (r.w > r.h * aspect)
        o.w = r.h * aspect, o.x = r.x + 0.5f * (r.w - o.w);
    else
        o.h = r.w / aspect, o.y = r.y + 0.5f * (r.h - o.h);
    return o;
}

inline float Clamp(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

inline float Least(const PcUiRect& r)
{
    return r.w < r.h ? r.w : r.h;
}

/** Sprite @p kind-@p id over @p r. @return 1, or 0 when there is none */
int Picture(const char* kind, const char* id, const PcUiRect& r, float alpha)
{
    char name[48];
    float uv[4];
    if (!id || !id[0])
        return 0;
    snprintf(name, sizeof name, "%s-%s", kind, id);
    if (!PcUiArt(name, r.w, uv))
        return 0;
    PcUiImage(r, uv, PcUiAlpha(kPcUiWhite, alpha), 0.0f, false);
    return 1;
}

/** Slices of a border: @p corner and @p repeat long and @p deep at scale 1, drawn inside @p r at scale @p s. */
void Border(const char* kind, const char* id, const PcUiRect& r, float corner, float repeat, float deep, float s, float alpha)
{
    const unsigned int tint = PcUiAlpha(kPcUiWhite, alpha);
    const float c = floorf(corner * s + 0.5f);
    char name[48];
    float uv[4];
    // the sides first, each half a unit under its neighbours so no seam shows at any window size
    static const char* const kSide[4] = {"t", "b", "l", "r"};
    for (int k = 0; k < 4; k++) {
        const bool across = k < 2;
        const float run = (across ? r.w : r.h) - 2.0f * c, d = ceilf(deep) * s, one = repeat * s;
        snprintf(name, sizeof name, "%s-%s-%s", kind, id, kSide[k]);
        if (run <= 0.0f || !PcUiArt(name, across ? one : d, uv))
            continue;
        int n = (int)(run / one + 0.5f);
        float u0 = across ? uv[0] : uv[1], u1 = across ? uv[2] : uv[3];
        if (run < 0.75f * one) {        // less than one repeat: its middle, not squeezed
            float mid = 0.5f * (u0 + u1), half = 0.5f * (u1 - u0) * run / one;
            u0 = mid - half, u1 = mid + half;
        }
        n = n < 1 ? 1 : n;
        const float step = run / n, over = 0.5f, du = (u1 - u0) * over / step;
        for (int i = 0; i < n; i++) {
            const float at = c + i * step - over, len = step + 2.0f * over;
            PcUiRect q;
            if (across)
                q.x = r.x + at, q.w = len, q.h = d, q.y = k == 0 ? r.y : r.y + r.h - d;
            else
                q.y = r.y + at, q.h = len, q.w = d, q.x = k == 2 ? r.x : r.x + r.w - d;
            float v[4] = {across ? u0 - du : uv[0], across ? uv[1] : u0 - du, across ? u1 + du : uv[2], across ? uv[3] : u1 + du};
            PcUiImage(q, v, tint, 0.0f, false);
        }
    }
    static const char* const kCorner[4] = {"tl", "tr", "bl", "br"};
    for (int k = 0; k < 4; k++) {
        snprintf(name, sizeof name, "%s-%s-%s", kind, id, kCorner[k]);
        PcUiRect q = {k & 1 ? r.x + r.w - c : r.x, k & 2 ? r.y + r.h - c : r.y, c, c};
        if (PcUiArt(name, c, uv))
            PcUiImage(q, uv, tint, 0.0f, false);
    }
}

/** A nameplate's scale in @p r: 1 from 120 high (or wide) on, smaller in a row, its corners never over each other. */
float PlateScale(const PcUiRect& r)
{
    float most = Least(r) / (2.0f * kPlateCorner);
    return fminf(Clamp(Least(r) / 120.0f, 0.35f, 1.0f), most);
}

/** A card's scale in @p r (1: a picture of 292, the loading screen's at 16:9). */
float CardScale(const PcUiRect& r)
{
    return fminf(Clamp(Least(r) / 292.0f, 0.35f, 3.0f), Least(r) / (2.0f * kCardCorner));
}

} // namespace

void PcUiRewardsBuild(unsigned char* rgba)
{
    unsigned char* png = (unsigned char*)malloc(strlen(kPcUiRewardPng) / 4 * 3 + 3);
    int w = 0, h = 0;
    unsigned char* page = png ? PcThumbDecodePng(png, PcUiUnbase64(kPcUiRewardPng, png), &w, &h) : 0;
    gRewards = page && w == kPcUiRewardPageW && h == kPcUiRewardPageH ? 1 : -1;
    if (gRewards > 0)
        memcpy(rgba + (size_t)kRewardY * w * 4, page, (size_t)w * h * 4);
    free(page);
    free(png);
    HostLog("ui", "our art (the achievements'): %s", gRewards > 0 ? "in the atlas" : "NOT decoded");
}

int PcUiRewardSprite(const char* id, float size, float uv[4])
{
    if (gRewards <= 0)
        return 0;
    const size_t n = strlen(id);
    const PcUiRewardRect* best = 0;
    for (unsigned int i = 0; i < sizeof kPcUiRewardRects / sizeof kPcUiRewardRects[0]; i++) {
        const PcUiRewardRect& r = kPcUiRewardRects[i];
        if (strncmp(r.id, id, n) || r.id[n] != '@')
            continue;
        if (!best || (best->w < size ? r.w > best->w : r.w >= size && r.w < best->w))   // (PcUiArt's choice)
            best = &r;
    }
    if (!best)
        return 0;
    uv[0] = (float)best->x / kGfxUiAtlasSize, uv[1] = (float)(kRewardY + best->y) / kGfxUiAtlasHeight;
    uv[2] = (float)(best->x + best->w) / kGfxUiAtlasSize;
    uv[3] = (float)(kRewardY + best->y + best->h) / kGfxUiAtlasHeight;
    return 1;
}

const char* PcUiRewardFrame(const char* frame, unsigned int* fill, unsigned int* line)
{
    const PcUiFrameLook* f = Find(kPcUiRewardFrames, frame);
    if (!f)
        return 0;
    if (fill)
        *fill = f->fill;
    if (line)
        *line = f->line;
    return f->id;
}

int PcUiArtSign(const char* sign, const PcUiRect& r, float alpha)
{
    return Picture("sign", sign, Fit(r, 1.0f), alpha);
}

int PcUiArtMark(const char* id, float x, float y, float size, float alpha)
{
    PcUiRect r = {x, y, size, size};
    return Picture("mark", id, r, alpha);
}

int PcUiArtBannerId(const char* id, const PcUiRect& r, float alpha, float text)
{
    if (id && id[0] >= '0' && id[0] <= '9' && !id[1]) {     // a level banner: its two colours (RANKED.md 5.5)
        unsigned int a, b;
        PcUiArtBanner(id[0] - '0', &a, &b);
        PcUiBox(r, PcUiAlpha(a, alpha), PcUiAlpha(b, alpha), false, 0.0f, 0, 0.0f);
        return 1;
    }
    const PcUiBannerLook* l = Find(kPcUiRewardBanners, id);
    const unsigned int tint = PcUiAlpha(kPcUiWhite, alpha);
    char name[48];
    float uv[4];
    if (!l)
        return 0;
    if (r.h <= kStripeMost) {
        const float one = kStripeAspect * r.h;
        snprintf(name, sizeof name, "stripe-%s", id);
        if (r.h <= 0.0f || !PcUiArt(name, one, uv))
            return 0;
        int n = (int)(r.w / one + 0.5f);
        n = n < 1 ? 1 : n;
        for (int i = 0; i < n; i++) {
            PcUiRect q = {r.x + i * r.w / n, r.y, r.w / n, r.h};
            PcUiImage(q, uv, tint, 0.0f, false);
        }
        return 1;
    }
    PcUiRect p = {r.x + r.w - kBannerAspect * r.h, r.y, kBannerAspect * r.h, r.h};
    snprintf(name, sizeof name, "banner-%s", id);
    if (!PcUiArt(name, p.w, uv))
        return 0;
    if (p.x < r.x) {                    // a short box: the picture's right part
        uv[0] += (uv[2] - uv[0]) * (r.x - p.x) / p.w;
        p.w = r.w, p.x = r.x;
    } else {
        PcUiRect run = {r.x, r.y, p.x - r.x + 0.5f, r.h};
        PcUiBox(run, PcUiAlpha(l->left, alpha), PcUiAlpha(l->right, alpha), false, 0.0f, 0, 0.0f);
    }
    PcUiImage(p, uv, tint, 0.0f, false);
    const float end = fminf(floorf(r.x + text), r.x + r.w);      // (whole: two boxes meet there)
    if (end > p.x) {                    // the run's colour over the picture as far as the name goes, then fading out
        const unsigned int veil = PcUiAlpha(l->right, 0.78f * alpha);
        const float fade = fminf(0.6f * r.h, r.x + r.w - end);
        PcUiRect v = {p.x, r.y, end - p.x, r.h}, f = {end, r.y, fade, r.h};
        PcUiBox(v, veil, veil, false, 0.0f, 0, 0.0f);
        if (fade > 0.0f)
            PcUiBox(f, veil, PcUiAlpha(l->right, 0.0f), false, 0.0f, 0, 0.0f);
    }
    const float foot = fmaxf(2.0f, r.h / 24.0f);
    PcUiRect f = {r.x, r.y + r.h - foot, r.w, foot};
    PcUiBox(f, PcUiAlpha(l->foot, alpha), PcUiAlpha(l->foot, alpha), false, 0.0f, 0, 0.0f);
    return 1;
}

float PcUiArtNameplateInset(const PcUiRect& r)
{
    return 16.0f * PlateScale(r);
}

int PcUiArtNameplate(const char* id, const PcUiRect& r, float alpha)
{
    const PcUiBorderLook* l = Find(kPcUiRewardPlates, id);
    if (!l || gRewards <= 0 || !PcUiAtlasReady())
        return 0;
    Border("plate", id, r, kPlateCorner, kPlateRepeat, l->deep, PlateScale(r), alpha);
    return 1;
}

PcUiRect PcUiArtCardInner(const char* id, const PcUiRect& r)
{
    const PcUiBorderLook* l = Find(kPcUiRewardCards, id);
    if (!l)
        return r;
    const float s = CardScale(r), *in = l->in;
    PcUiRect o = {r.x + in[0] * s, r.y + in[1] * s, r.w - (in[0] + in[2]) * s, r.h - (in[1] + in[3]) * s};
    return o;
}

int PcUiArtCard(const char* id, const PcUiRect& r, float alpha)
{
    const PcUiBorderLook* l = Find(kPcUiRewardCards, id);
    if (!l || gRewards <= 0 || !PcUiAtlasReady())
        return 0;
    Border("card", id, r, kCardCorner, kCardRepeat, l->deep, CardScale(r), alpha);
    return 1;
}

int PcUiArtCrest(const PcUiRect& rect, float alpha)
{
    PcUiRect r = Fit(rect, 0.8f);
    float uv[4];
    if (!PcUiArt("crest", r.w, uv))
        return 0;
    PcUiImage(r, uv, PcUiAlpha(kPcUiWhite, alpha), 0.0f, false);
    return 1;
}

PcUiRect PcUiArtCrestDate(const PcUiRect& rect)
{
    PcUiRect r = Fit(rect, 0.8f);       // (the ribbon between its two gold lines)
    PcUiRect d = {r.x + 0.15f * r.w, r.y + 0.82f * r.h, 0.70f * r.w, 0.088f * r.h};
    return d;
}
