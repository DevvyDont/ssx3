// pc/ctm/coopsign.cpp: the sign that the partner runs a Big Challenge (round COSCREEN; pc/ctm/coopsign.h): what it is,
// the partner's name, the challenge's and what its scripts count, under the collectibles at the top left; at its end
// "Complete" or "Failed" for a moment. A result shows once its tick is confirmed (a prediction's pass never flashes).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "fe/ovstatehud.h"
#include "render/font.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/teams.h"
#include "../net/teamui.h"
#include "coophud.h"
#include "coopmission.h"
#include "coopsign.h"

extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetConfirmedTick(void);                // an online client's confirmed tick (else INT_MAX)
extern "C" unsigned long long HostMonotonicNs(void);

namespace {

const float kFade = 0.25f, kEndTime = 3.5f;         ///< seconds
const float kLeft = 20.0f, kTop = 92.0f;            ///< under the collectibles,
const float kTopOwn = 156.0f;                       ///<   and under this player's own challenge's lines (100 .. 148)
const float kHeadScale = 0.6f, kNameScale = 0.62f, kTextScale = 0.68f;
const float kLine = 19.0f;
const float kPad = 9.0f;
const float kMost = 226.0f;                         ///< its text's widest (the combo's points stand beside it at 4:3)
const float kMove = 400.0f;                         ///< units a second between the two places

enum End { kNone, kComplete, kFailed };

struct Sign {
    int on;                         ///< a challenge is shown
    PcCtmMissionNow now;            ///< as it ran last
    int passes, fails;              ///< the counts taken
    int pendingTick;                ///< a count changed at this tick, not confirmed yet (-1 none)
    End end;
    unsigned long long endNs, lastNs, goneNs;
    float shown;                    ///< its fade
    float top, high;                ///< where it stands (0: not placed yet), its height
} sS;

float Seconds(unsigned long long from, unsigned long long to)
{
    return to > from ? (float)((double)(to - from) / 1e9) : 0.0f;
}

float Width(cFont* font, const char* text, float scale)
{
    tRect ext;
    font->setScale(t2Vector(scale, scale));
    font->textExtent(text, &ext, false);
    font->setScale(t2Vector(1.0f, 1.0f));
    return ext.W;
}

/** @p text at the space that leaves its two lines most alike, when one line is too long. @return the lines */
int Split(cFont* font, const char* text, char out[2][48])
{
    snprintf(out[0], sizeof out[0], "%s", text);
    out[1][0] = 0;
    if (Width(font, text, kTextScale) <= kMost)
        return 1;
    const int n = (int)strlen(text);
    int best = 0, least = n;
    for (int i = 1; i < n - 1 && i < 47; i++) {
        const int off = i > n / 2 ? i - n / 2 : n / 2 - i;
        if (text[i] == ' ' && off < least)
            best = i, least = off;
    }
    if (!best)
        return 1;
    out[0][best] = 0;
    snprintf(out[1], sizeof out[1], "%s", text + best + 1);
    return 2;
}

void Follow(int partner, unsigned long long now)
{
    PcCtmMissionNow m;
    PcCtmMissionNowOf(partner, &m);
    if (m.passes < sS.passes || m.fails < sS.fails)
        sS.passes = m.passes, sS.fails = m.fails, sS.pendingTick = -1;      // (a new segment, a rollback)
    if (m.passes != sS.passes || m.fails != sS.fails) {
        if (sS.pendingTick < 0)
            sS.pendingTick = PcRaceTick();
        if (!PcNetSessionOn() || PcNetConfirmedTick() >= sS.pendingTick) {
            if (sS.on) {
                sS.end = m.passes > sS.passes ? kComplete : kFailed;
                sS.endNs = now;
                HostLog("card", "the partner's Big Challenge: \"%s\" %s", sS.now.name, sS.end == kComplete ? "complete"
                        : "failed");
            }
            sS.passes = m.passes, sS.fails = m.fails, sS.pendingTick = -1;
        }
        return;
    }
    sS.pendingTick = -1;
    if (m.id >= 0) {
        if (!sS.on || sS.now.id != m.id || sS.end != kNone)
            HostLog("card", "the partner's Big Challenge: \"%s\" (%s)", m.name, m.progress);
        sS.now = m;
        sS.on = 1;
        sS.end = kNone;
        sS.goneNs = 0;
        return;
    }
    if (!sS.on)
        return;
    if (sS.end != kNone) {
        if (Seconds(sS.endNs, now) > kEndTime)
            sS.on = 0;
    } else if (!sS.goneNs) {
        sS.goneNs = now;
    } else if (Seconds(sS.goneNs, now) > 0.5f) {
        sS.on = 0;                  // (given up, or its place left)
    }
}

} // namespace

void PcCtmSignReset(void)
{
    memset(&sS, 0, sizeof sS);
    sS.pendingTick = -1;
}

float PcCtmSignBottom(void)
{
    return sS.on ? (sS.top > 0.0f ? sS.top : kTop) + (sS.high > 0.0f ? sS.high : 3.0f * kLine + 11.0f) : 0.0f;
}

void PcCtmSignFrame(cOVStateHUD1P* h, int view, int show)
{
    const unsigned long long now = HostMonotonicNs();
    const float dt = Seconds(sS.lastNs, now);
    sS.lastNs = now;
    Follow(1 - view, now);
    sS.shown += (sS.on ? dt : -dt) / kFade;
    sS.shown = sS.shown < 0.0f ? 0.0f : sS.shown > 1.0f ? 1.0f : sS.shown;
    // (this player on a challenge too: its goal, count and height stand there)
    const unsigned int own = cOVStateHUD1P::kRenderFlag_MissionPoints | cOVStateHUD1P::kRenderFlag_MissionCount
                             | cOVStateHUD1P::kRenderFlag_MissionHeight;
    const float at = h->mRenderFlags & own ? kTopOwn : kTop, way = at - sS.top, most = kMove * dt;
    sS.top = sS.shown <= 0.0f || (way < most && way > -most) ? at : sS.top + (way < 0.0f ? -most : most);
    if (!show || sS.shown <= 0.0f)
        return;
    const float a = sS.shown;
    char name[32];
    PcCtmPartnerName(1 - view, name, sizeof name);
    char text[2][48];               // (a long description on two lines)
    const int lines = Split(h->mpFEFont, sS.now.name, text);
    sS.high = (2.0f + (float)lines) * kLine + 11.0f;
    const char* right = sS.end == kComplete ? "Complete" : sS.end == kFailed ? "Failed" : sS.now.progress;
    unsigned char rgb[3];
    PcTeamsColour(PcTeamOf(1 - view), view, rgb);
    const float team[4] = {a, rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f};
    PcTeamsLight(rgb);
    const float light[4] = {a, rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f};
    const float white[4] = {a, 1.0f, 1.0f, 1.0f}, green[4] = {a, 0.45f, 1.0f, 0.35f}, red[4] = {a, 1.0f, 0.45f, 0.35f};
    const float back[4] = {0.78f * a, 0.0f, 0.06f, 0.13f};
    const float* ends = sS.end == kComplete ? green : sS.end == kFailed ? red : white;
    static const char kHead[] = "BIG CHALLENGE";
    const float hd = Width(h->mpHUDFont, kHead, kHeadScale);
    const float r = right[0] ? Width(h->mpFEFont, right, kTextScale) : 0.0f;
    float n = Width(h->mpHUDFont, name, kNameScale), ns = kNameScale;
    float t = Width(h->mpFEFont, text[0], kTextScale), ts = kTextScale;
    const float second = lines > 1 ? Width(h->mpFEFont, text[1], kTextScale) : 0.0f;
    t = second > t ? second : t;
    const float room = r > 0.0f ? kMost - r - 12.0f : kMost;
    if (n > room)
        ns *= room / n, n = room;
    if (t > kMost)
        ts *= kMost / t, t = kMost;
    float w = n + (r > 0.0f ? 12.0f + r : 0.0f);
    w = hd > w ? hd : w;
    w = t > w ? t : w;
    const float x = kLeft + kPad, y = sS.top;
    PcTeamGroup(kLeft, kTop);
    PcTeamQuad(h, kLeft, y, w + 2.0f * kPad, sS.high, back, 9);
    PcTeamQuad(h, kLeft, y, 4.0f, sS.high, team, 10);
    PcTeamText(h, 0, kHead, x, y + 6.0f, -1, kHeadScale, white, 10);
    PcTeamText(h, 0, name, x, y + 6.0f + kLine, -1, ns, light, 10);
    if (r > 0.0f)
        PcTeamText(h, 1, right, x + w, y + 3.0f + kLine, 1, kTextScale, ends, 10);
    for (int i = 0; i < lines; i++)
        PcTeamText(h, 1, text[i], x, y + 4.0f + (2.0f + (float)i) * kLine, -1, ts, white, 10);
}
