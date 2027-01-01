// pc/ui/uirewards.cpp: the achievements' art on the canvas (round ACART; pc/ui/ui.h). Host build only.
//
// The first shapes, so the pages can be built on the calls; the drawn art takes their place.
#include <stdlib.h>
#include <string.h>

#include "ui.h"

namespace {

struct Look {
    const char* id;
    unsigned int a, b;          ///< its two colours (0xAABBGGRR)
};
const Look kBanners[] = {
    {"three-peaks", 0xFF7A4A1Eu, 0xFFC88A4Au}, {"snowfall", 0xFF6A3A14u, 0xFFD8B48Cu},
    {"start-gate", 0xFF2A2A7Au, 0xFF3A3AD0u},  {"finish-line", 0xFF202020u, 0xFF808080u},
    {"cloud-line", 0xFF8A4A2Au, 0xFFE0A878u},  {"untouched", 0xFF806040u, 0xFFE8D0B8u},
    {"full-house", 0xFF3A1E5Au, 0xFF8A3AC8u},  {"ten-riders", 0xFF502A1Eu, 0xFF226AFFu},
    {"split-screen", 0xFF6A3A14u, 0xFF1E3A8Au}};
const Look kPlates[] = {
    {"pinewood", 0xFF2A4E80u, 0xFF4A7AB4u}, {"brushed-steel", 0xFF8A7C70u, 0xFFE0D8D0u},
    {"podium", 0xFF2CB4E8u, 0xFF8EE8FFu},   {"neon", 0xFFC83CFFu, 0xFFFFE63Cu},
    {"blue-run", 0xFFB45A14u, 0xFFFFFFFFu}, {"rope", 0xFF4A78B0u, 0xFF8CC0E8u},
    {"disco", 0xFFC86EEBu, 0xFFF0E0F0u},    {"blueprint", 0xFF8A4A1Eu, 0xFFFFE0C0u}};
const Look kMarks[] = {{"signature", 0xFF226AFFu, 0}, {"lightning", 0xFF3DC2FFu, 0},
                       {"paw-print", 0xFFFFF7EAu, 0}, {"two-up", 0xFF3CF0B8u, 0}};
const Look kCards[] = {{"trail-map", 0xFF6AA050u, 0xFFE8F4F8u}, {"photo-finish", 0xFF3A3AE0u, 0xFFFFFFFFu},
                       {"postcard", 0xFFD0E8F8u, 0xFF4A4AD0u}, {"film-strip", 0xFF181414u, 0xFFE0E0E0u}};

template <int N> const Look* Find(const Look (&list)[N], const char* id)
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

inline float Least(const PcUiRect& r)
{
    return r.w < r.h ? r.w : r.h;
}

inline float Clamp(float v, float lo, float hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

/** A card's scale in @p r (1: a picture of 292, the loading screen's at 16:9). */
inline float CardScale(const PcUiRect& r)
{
    return Clamp(Least(r) / 292.0f, 0.35f, 3.0f);
}
const float kCardBand = 28.0f;  ///< a card's border at scale 1

} // namespace

int PcUiArtSign(const char* sign, const PcUiRect& rect, float alpha)
{
    if (!sign)
        return 0;
    PcUiRect r = Fit(rect, 1.0f);
    float cx = r.x + 0.5f * r.w, cy = r.y + 0.5f * r.h;
    const unsigned int white = PcUiAlpha(kPcUiWhite, alpha), black = PcUiAlpha(0xFF181410u, alpha);
    if (!strcmp(sign, "green")) {
        PcUiCircle(cx, cy, 0.48f * r.w, PcUiAlpha(0xFF50A01Eu, alpha), white, 0.07f * r.w);
    } else if (!strcmp(sign, "blue")) {
        PcUiRect b = {cx - 0.42f * r.w, cy - 0.42f * r.w, 0.84f * r.w, 0.84f * r.w};
        PcUiBox(b, PcUiAlpha(0xFFD06A1Eu, alpha), PcUiAlpha(0xFFD06A1Eu, alpha), false, 0.0f, white, 0.07f * r.w);
    } else if (!strcmp(sign, "black")) {
        PcUiHexagon(cx, cy, 0.48f * r.w, black, white, 0.07f * r.w);
    } else if (!strcmp(sign, "double")) {
        PcUiHexagon(cx - 0.24f * r.w, cy, 0.25f * r.w, black, white, 0.05f * r.w);
        PcUiHexagon(cx + 0.24f * r.w, cy, 0.25f * r.w, black, white, 0.05f * r.w);
    } else {
        return 0;
    }
    return 1;
}

int PcUiArtBannerId(const char* id, const PcUiRect& r, float alpha)
{
    const Look* l = Find(kBanners, id);
    unsigned int a, b;
    if (l)
        a = l->a, b = l->b;
    else if (id && id[0] >= '0' && id[0] <= '9' && !id[1])
        PcUiArtBanner(atoi(id), &a, &b);
    else
        return 0;
    PcUiBox(r, PcUiAlpha(a, alpha), PcUiAlpha(b, alpha), false, 0.0f, 0, 0.0f);
    return 1;
}

float PcUiArtNameplateInset(const PcUiRect& r)
{
    return 16.0f * Clamp(Least(r) / 120.0f, 0.35f, 1.0f);
}

int PcUiArtNameplate(const char* id, const PcUiRect& r, float alpha)
{
    const Look* l = Find(kPlates, id);
    if (!l)
        return 0;
    float t = 0.5f * PcUiArtNameplateInset(r);
    PcUiRect in = {r.x + t, r.y + t, r.w - 2.0f * t, r.h - 2.0f * t};
    PcUiBox(r, 0, 0, false, 0.0f, PcUiAlpha(l->a, alpha), t);
    PcUiBox(in, 0, 0, false, 0.0f, PcUiAlpha(l->b, alpha), 0.4f * t);
    return 1;
}

int PcUiArtMark(const char* id, float x, float y, float size, float alpha)
{
    const Look* l = Find(kMarks, id);
    if (!l)
        return 0;
    PcUiCircle(x + 0.5f * size, y + 0.5f * size, 0.46f * size, PcUiAlpha(l->a, alpha), PcUiAlpha(0xFF301C0Cu, alpha),
               0.1f * size);
    return 1;
}

PcUiRect PcUiArtCardInner(const char* id, const PcUiRect& r)
{
    float t = Find(kCards, id) ? kCardBand * CardScale(r) : 0.0f;
    PcUiRect in = {r.x + t, r.y + t, r.w - 2.0f * t, r.h - 2.0f * t};
    return in;
}

int PcUiArtCard(const char* id, const PcUiRect& r, float alpha)
{
    const Look* l = Find(kCards, id);
    if (!l)
        return 0;
    float t = kCardBand * CardScale(r);
    PcUiRect in = {r.x + 0.7f * t, r.y + 0.7f * t, r.w - 1.4f * t, r.h - 1.4f * t};
    PcUiBox(r, 0, 0, false, 0.0f, PcUiAlpha(l->a, alpha), 0.7f * t);
    PcUiBox(in, 0, 0, false, 0.0f, PcUiAlpha(l->b, alpha), 0.3f * t);
    return 1;
}

int PcUiArtCrest(const PcUiRect& rect, float alpha)
{
    PcUiRect r = Fit(rect, 0.8f);
    PcUiHexagon(r.x + 0.5f * r.w, r.y + 0.42f * r.h, 0.48f * r.w, PcUiAlpha(0xFF482813u, alpha),
                PcUiAlpha(0xFF3CC8F5u, alpha), 0.06f * r.w);
    PcUiRect d = PcUiArtCrestDate(rect);
    PcUiBox(d, PcUiAlpha(0xFFC8F4FFu, alpha), PcUiAlpha(0xFFC8F4FFu, alpha), false, 0.0f, 0, 0.0f);
    return 1;
}

PcUiRect PcUiArtCrestDate(const PcUiRect& rect)
{
    PcUiRect r = Fit(rect, 0.8f);
    PcUiRect d = {r.x + 0.15f * r.w, r.y + 0.81f * r.h, 0.70f * r.w, 0.11f * r.h};
    return d;
}
