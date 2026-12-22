// pc/hub/hubvote.cpp: round TV2's drawing pieces of matchmaking's track vote and the match lobby (docs: TRACKVOTE.md
// section 12, HUB.md section 65). Host build only.
//
//   - a ballot card's event line (PcHubVoteLine; round MF: the course type and the mode) and the card itself
//     (PcHubUiVoteCard: the course picture (round VC: below its own name's band) or Random's "?" (round TV2p: our
//     own, PcUiRandomArt), the name, the event line, the MARATHON / RANDOM tag, the count, the voters' chips, your
//     vote's mark; dimmed when it lost, Random's flip to its drawn track);
//   - the vote's timer ring (PcHubUiVoteRing) and a match lobby rider's state chip (PcHubUiWhereChip: Go again, Back,
//     Results with its moving dots, Left, AI);
//   - the late rider's note (PcHubLateNote: the Play tab's dialog when the group went on without you: the hub's words).
// The screens using them: Match found's vote and the match lobby (pc/hub/hublobby.cpp), the Play tab (hubplay.cpp).
#include <stdio.h>
#include <string.h>

#include "hub.h"
#include "hubui.h"
#include "../tracks/packs.h"

extern "C" float sinf(float x);
extern "C" float cosf(float x);

namespace {

const unsigned int kCardFill = 0xF04A3213u;     ///< a card's body (#13324a)
const unsigned int kCardEdge = 0xFF86622Fu;     ///< its edge (#2f6286)
const unsigned int kLine = 0xFF4AE09Fu;         ///< the event line (#9fe04a)
const unsigned int kDeep = 0xE6402A0Fu;         ///< the count's and the ring's middle (#0f2a40, 90 %)

/**
 * Round VC: the part of a card's picture (atlas rect @p uv) shown in @p pic. Both kinds are 256 x 256 (round TV2p: a
 * Track Packs thumbnail whole, no longer halved) in one layout: SSX 3's course pictures (COURSPIC.BIG) have a black
 * frame of 3 to 11 texels and the course's name in a band across their top 44 rows, and the thumbnail camera's
 * pictures copy both (pc/tracks/thumbs.cpp: Frame, Title). The card's name row says the name below and the count
 * sits in that corner, so the part inside the frame and below the band, its middle in @p pic's shape (no stretch).
 */
void CardArt(float uv[4], const PcUiRect& pic)
{
    float x0 = 4.0f / 256.0f, y0 = 44.0f / 256.0f, x1 = 244.0f / 256.0f, y1 = 244.0f / 256.0f;
    float want = pic.h > 1.0f ? pic.w / pic.h : 1.0f, have = (x1 - x0) / (y1 - y0);
    if (have > want) {                  // wider than the box: its middle columns
        float c = 0.5f * (x0 + x1), half = 0.5f * (y1 - y0) * want;
        x0 = c - half, x1 = c + half;
    } else {                            // taller: its middle rows
        float c = 0.5f * (y0 + y1), half = 0.5f * (x1 - x0) / want;
        y0 = c - half, y1 = c + half;
    }
    float u = uv[0], v = uv[1], du = uv[2] - uv[0], dv = uv[3] - uv[1];
    uv[0] = u + x0 * du, uv[2] = u + x1 * du;
    uv[1] = v + y0 * dv, uv[3] = v + y1 * dv;
}

/** Track @p t's picture: an SSX 3 location's course picture, a Track Packs course's thumbnail (round TV2p: whole, in
 *  one of PcUiThumbImage's four large slots; halved it was magnified 3 to 6 times), as CardArt shows it in @p pic.
 *  @return 1 with its atlas rect in @p uv */
int CardPicture(const PcHubTrack& t, const PcUiRect& pic, float uv[4])
{
    int ok = t.pack >= 0 && t.engine[0] ? PcUiThumbImage(t.engine, uv, 1)
                                        : t.location >= 0 && t.location <= 16 && PcUiCoursePicture(t.location, uv);
    if (ok)
        CardArt(uv, pic);
    return ok;
}

/** The text @p s at @p size or smaller (to 70 %) so that it fits @p room. @return the size */
float Fit(const char* s, float size, float room)
{
    float k = size;
    while (k > size * 0.7f && PcUiTextWidth(k, s) > room)
        k -= 1.0f;
    return k;
}

} // namespace

void PcHubVoteLine(const PcHubBallotOption& o, int format, char* buf, int size)
{
    char label[48];
    if (o.random) {                     // Random's card: the format (its track unknown until it wins)
        snprintf(buf, size, "%s", format != kPcHubFormatNone ? PcHubFormatName(format) : "Race");
    } else if (o.marathon || o.track.type == kPcHubTypeMarathon) {
        snprintf(buf, size, "Marathon  -  %s", format != kPcHubFormatNone ? PcHubFormatName(format) : "Race");
    } else if (o.track.pack >= 0) {     // a Track Packs course: its event and mode, and its pack
        int event = o.event >= 0 ? o.event : PcHubTrackEvent(o.track);
        snprintf(buf, size, "%s  -  %s", PcHubEventLabel(event, format, PcHubBackcountry(o.track), label, sizeof label),
                 PcPacksName(o.track.pack));
    } else {                            // round MF (fork issue #104): the course type and the mode ("Backcountry  -
        snprintf(buf, size, "%s", PcHubTrackLabel(o.track, format, label, sizeof label));     // Jam"; a race "Race")
    }
}

void PcHubUiCheck(float x, float y, float size, unsigned int colour)
{
    // a tick of dots along its two strokes (pc/ui draws no lines): (4, 12.5) -> (9, 17.5) -> (20, 6.5) of 24
    static const float kPts[3][2] = {{4.0f, 12.5f}, {9.0f, 17.5f}, {20.0f, 6.5f}};
    float k = size / 24.0f, rad = 1.7f * k;
    for (int s = 0; s < 2; s++)
        for (int i = 0; i <= 10; i++) {
            float t = i / 10.0f;
            float px = kPts[s][0] + (kPts[s + 1][0] - kPts[s][0]) * t;
            float py = kPts[s][1] + (kPts[s + 1][1] - kPts[s][1]) * t;
            PcUiCircle(x + px * k, y + py * k, rad, colour, 0, 0.0f);
        }
}

void PcHubUiVoteRing(float cx, float cy, float radius, float frac, const char* text, float a)
{
    PcUiCircle(cx, cy, radius, PcUiAlpha(kDeep, a), PcUiAlpha(0xFF634A2Au, a), 7.0f);
    // the time left: an orange arc from the top, clockwise, draining (dots: pc/ui draws no arcs)
    const int kDots = 72;
    int n = (int)(frac * kDots + 0.5f);
    for (int i = 0; i < n && i < kDots; i++) {
        float ang = 6.2831853f * (float)i / kDots;
        PcUiCircle(cx + sinf(ang) * (radius - 3.5f), cy - cosf(ang) * (radius - 3.5f), 3.6f,
                   PcUiAlpha(kPcUiOrange, a), 0, 0.0f);
    }
    PcUiText(cx, cy - 17.0f, 32.0f, PcUiAlpha(kPcUiWhite, a), text, kPcUiAlignCentre | kPcUiBold);
}

float PcHubUiWhereChip(float right, float cy, int where, float a)
{
    struct Look {
        const char* text;
        unsigned int fill, edge, ink;
    };
    static const Look kLooks[] = {
        {"AI", 0xFFD64B6Cu, 0xFFD64B6Cu, kPcUiWhite},           // (where -1: an AI rider's row)
        {"", 0, 0, 0},
        {"Results", 0x2418C5F5u, 0xFF18C5F5u, 0xFF7AE2FFu},
        {"Back", 0x66402A0Fu, 0xFFA68E6Fu, 0xFFEEE0CFu},
        {"Go again", 0x294AE09Fu, 0xFF4AE09Fu, 0xFFA6F5D4u},
        {"Left", 0, 0xFF93754Du, 0xFFCCB38Fu},
        {"Watching", 0x24F5B86Fu, 0xFFF5B86Fu, 0xFFFFE0B0u},  // round ML: the match's replay
    };
    int k = where < 0 ? 0 : where > kPcHubWhereWatching ? 1 : where + 1;
    const Look& l = kLooks[k];
    if (!l.text[0])
        return 0.0f;
    bool dots = where == kPcHubWhereResults;
    float tw = PcUiTextWidth(18.0f, l.text), w = tw + 24.0f + (dots ? 26.0f : 0.0f);
    w = w < 124.0f ? 124.0f : w;
    PcUiRect r = {right - w, cy - 16.0f, w, 32.0f};
    PcUiBox(r, PcUiAlpha(l.fill, a), PcUiAlpha(l.fill, a), false, 0.0f, PcUiAlpha(l.edge, a), 1.5f);
    float x = r.x + 0.5f * (w - tw - (dots ? 26.0f : 0.0f));
    if (dots) {                         // still on the results: three dots, the brightest moving along
        int step = (int)(PcHubNowMs() / 300u) % 3;
        for (int i = 0; i < 3; i++) {
            float o = (i == step ? 1.0f : (i + 1) % 3 == step ? 0.4f : 0.7f) * a;
            PcUiCircle(x + 4.0f + i * 8.0f, cy, 3.0f, PcUiAlpha(l.ink, o), 0, 0.0f);
        }
        x += 26.0f;
    }
    PcUiText(x, cy - 11.0f, 18.0f, PcUiAlpha(l.ink, a), l.text, kPcUiBold);
    return w;
}

void PcHubUiVoteCard(const PcUiRect& box, const PcHubVoteCard& c, float a)
{
    const PcHubBallotOption& o = *c.option;
    // Random's flip (its win): the card narrows to its edge on the "?", then opens on the drawn track
    bool drawnFace = c.flip >= 0.5f && c.drawn;
    float sx = c.flip < 0.0f ? 1.0f : c.flip < 0.5f ? 1.0f - 2.0f * c.flip : 2.0f * c.flip - 1.0f;
    sx = sx < 0.02f ? 0.02f : sx;
    float grow = c.winner ? 1.03f : 1.0f;
    PcUiRect r = {box.x + 0.5f * box.w * (1.0f - sx * grow), box.y - 0.5f * box.h * (grow - 1.0f), box.w * sx * grow,
                  box.h * grow};
    float al = a * c.dim;
    unsigned int edge = c.winner ? kPcUiLime : c.mine ? kPcUiOrange : kCardEdge;
    r.x += 6.0f * c.focus;
    PcUiBox(r, PcUiAlpha(kCardFill, al), PcUiAlpha(kCardFill, al), false, 0.0f, PcUiAlpha(edge, al),
            c.mine || c.winner ? 3.0f : 2.0f);
    if (sx >= 0.9f)                     // the focus under the picture and the words (they stay readable)
        PcUiFocusBox(r, c.focus * a, c.shine, false);
    float picH = r.w < r.h - 116.0f ? r.w : r.h - 116.0f;
    PcUiRect pic = {r.x + 3.0f, r.y + 3.0f, r.w - 6.0f, picH - 3.0f};
    float uv[4];
    const PcHubTrack& t = drawnFace ? *c.drawn : o.track;
    if (o.random && !drawnFace) {
        PcUiBox(pic, PcUiAlpha(0xFF86592Au, al), PcUiAlpha(0xFF3A1F10u, al), true, 0.0f, 0, 0.0f);
        // round TV2p: our own "?" (PcUiRandomArt: drawn from its outline; the font's glyph at 140 was a 28-pixel
        // glyph magnified 5 to 10 times), narrowing with the card's flip, over a soft shadow
        float quv[4];
        if (PcUiRandomArt(quv)) {
            float qh = 0.48f * pic.h, qw = qh * (160.0f / 256.0f) * (sx < 1.0f ? sx : 1.0f);
            PcUiRect q = {pic.x + 0.5f * (pic.w - qw), pic.y + 0.5f * (pic.h - qh), qw, qh};
            PcUiRect sh = {q.x + 0.03f * qh, q.y + 0.04f * qh, q.w, q.h};
            PcUiImage(sh, quv, PcUiAlpha(0x59100804u, al), 0.0f, false);
            PcUiImage(q, quv, PcUiAlpha(0xF2FFFFFFu, al), 0.0f, false);
        } else if (sx > 0.5f) {
            PcUiText(pic.x + 0.5f * pic.w, pic.y + 0.5f * pic.h - 70.0f, 140.0f, PcUiAlpha(0xD9FFFFFFu, al), "?",
                     kPcUiAlignCentre | kPcUiBold);
        }
    } else if (CardPicture(t, pic, uv)) {
        PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, al), 0.0f, false);
    } else {                            // (no picture yet: a Track Packs thumbnail still to make)
        PcUiBox(pic, PcUiAlpha(0xFF6E4A24u, al), PcUiAlpha(0xFF3A2614u, al), true, 0.0f, 0, 0.0f);
    }
    if (sx < 0.9f)                      // mid-flip: the faces only
        return;
    // the tag (top left) and the count (top right) over the picture (round VC: its scenery, the name's band cut off)
    const char* tag = drawnFace || (o.random && c.winner && c.drawn) ? "RANDOM" : o.marathon ? "MARATHON" : 0;
    if (tag)
        PcHubUiBadge(pic.x + 10.0f, pic.y + 24.0f, tag, drawnFace ? kLine : kPcUiAmber, 0xFF1A2E0Cu, al);
    char num[8];
    snprintf(num, sizeof num, "%d", o.count);
    float ccx = pic.x + pic.w - 28.0f, ccy = pic.y + 28.0f;
    PcUiCircle(ccx, ccy, 20.0f, PcUiAlpha(kDeep, al), PcUiAlpha(o.count ? kPcUiOrange : kCardEdge, al), 2.5f);
    PcUiText(ccx, ccy - 12.0f, 24.0f, PcUiAlpha(kPcUiWhite, al), num, kPcUiAlignCentre | kPcUiBold);
    // the name (your vote's tick after it), the event line, the voters' chips
    float x = r.x + 14.0f, y = pic.y + pic.h + 10.0f, w = r.w - 28.0f;
    const char* name = drawnFace ? t.title : o.random ? "Random" : t.title;
    float tick = c.mine ? 30.0f : 0.0f, ns = Fit(name, 30.0f, w - tick);
    float nw = PcUiText(x, y + (30.0f - ns) * 0.5f, ns, PcUiAlpha(kPcUiWhite, al), name, kPcUiBold);
    if (c.mine)                         // (white on the focus's orange)
        PcHubUiCheck(x + nw + 6.0f, y + 2.0f, 26.0f, PcUiAlpha(PcUiMix(kPcUiOrange, kPcUiWhite, c.focus), al));
    char line[64];
    if (drawnFace) {
        PcHubBallotOption d = o;        // the drawn track's own line
        d.random = false, d.track = *c.drawn, d.event = -1;
        PcHubVoteLine(d, c.format, line, sizeof line);
    } else {
        PcHubVoteLine(o, c.format, line, sizeof line);
    }
    PcUiText(x, y + 36.0f, Fit(line, 21.0f, w), PcUiAlpha(PcUiMix(kLine, kPcUiWhite, c.focus), al), line,
             kPcUiBold);                // (white on the focus's orange too)
    // the chips in rows (as many rows as fit); more voters than fit: "+N" ends the last row
    float top = y + 68.0f, bottom = r.y + r.h - 8.0f, plusW = PcUiTextWidth(17.0f, "+5") + 18.0f;
    int rows = (int)((bottom - top + 4.0f) / 34.0f);
    float px[kPcHubSlots], cw[kPcHubSlots];
    int row[kPcHubSlots], n = c.voters < kPcHubSlots ? c.voters : kPcHubSlots, shown = n;
    for (int i = 0, rowAt = 0; i < n; i++) {
        float cx = i ? px[i - 1] + cw[i - 1] + 6.0f : x;
        cw[i] = PcUiTextWidth(17.0f, c.voterNames[i]) + 32.0f;
        if (i && cx + cw[i] > x + w)
            cx = x, rowAt++;
        px[i] = cx, row[i] = rowAt;
        if (rowAt >= rows && shown == n)
            shown = i;
    }
    if (shown < n)                      // room for "+N" after the last chip shown
        while (shown > 0 && row[shown - 1] == rows - 1 && px[shown - 1] + cw[shown - 1] + 6.0f + plusW > x + w)
            shown--;
    for (int i = 0; i < shown; i++) {
        PcUiRect chip = {px[i], top + row[i] * 34.0f, cw[i], 30.0f};
        unsigned int fill = c.voterYou[i] ? 0x30226AFFu : 0x14FFFFFFu;
        PcUiBox(chip, PcUiAlpha(fill, al), PcUiAlpha(fill, al), false, 0.0f, 0, 0.0f);
        PcUiCircle(chip.x + 13.0f, chip.y + 15.0f, 5.0f, PcHubUiSlotColour(c.voterSlots[i], al), 0, 0.0f);
        PcUiText(chip.x + 24.0f, chip.y + 5.0f, 17.0f, PcUiAlpha(kPcUiWhite, al), c.voterNames[i], kPcUiBold);
    }
    if (shown < n && rows > 0) {
        char more[8];
        snprintf(more, sizeof more, "+%d", n - shown);
        bool after = shown > 0 && row[shown - 1] == rows - 1;
        PcUiRect m = {after ? px[shown - 1] + cw[shown - 1] + 6.0f : x, top + (rows - 1) * 34.0f, plusW, 30.0f};
        PcUiBox(m, PcUiAlpha(0x24FFFFFFu, al), PcUiAlpha(0x24FFFFFFu, al), false, 0.0f, 0, 0.0f);
        PcUiText(m.x + 0.5f * plusW, m.y + 5.0f, 17.0f, PcUiAlpha(kPcUiSoft, al), more, kPcUiAlignCentre | kPcUiBold);
    }
}

int PcHubLateNote(const char* text, int* searchAgain)
{
    static const char* const kB[] = {"OK", "Search again"};
    int b = PcUiDialog(text && text[0] ? text : "Your group started the next event.", "", kB, 2, 1, kPcUiToneInfo);
    if (searchAgain)
        *searchAgain = b == 1;
    return b;
}
