// pc/ctm/coopsign.cpp: the sign that the partner runs a Big Challenge (round COSCREEN; pc/ctm/coopsign.h): the partner's
// name, the challenge's and what its scripts count, under the collectibles at the top left; at its end "Complete" or
// "Failed" for a moment. A result shows once its tick is confirmed (a prediction's pass never flashes).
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
const float kLeft = 20.0f, kTop = 92.0f;            ///< under the collectibles
const float kNameScale = 0.5f, kTextScale = 0.6f;
const float kMost = 222.0f;                         ///< its widest (the combo's points stand beside it at 4:3)

enum End { kNone, kComplete, kFailed };

struct Sign {
    int on;                         ///< a challenge is shown
    PcCtmMissionNow now;            ///< as it ran last
    int passes, fails;              ///< the counts taken
    int pendingTick;                ///< a count changed at this tick, not confirmed yet (-1 none)
    End end;
    unsigned long long endNs, lastNs, goneNs;
    float shown;                    ///< its fade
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

int PcCtmSignUp(void)
{
    return sS.on;
}

void PcCtmSignFrame(cOVStateHUD1P* h, int view, int show)
{
    const unsigned long long now = HostMonotonicNs();
    const float dt = Seconds(sS.lastNs, now);
    sS.lastNs = now;
    Follow(1 - view, now);
    sS.shown += (sS.on ? dt : -dt) / kFade;
    sS.shown = sS.shown < 0.0f ? 0.0f : sS.shown > 1.0f ? 1.0f : sS.shown;
    if (!show || sS.shown <= 0.0f)
        return;
    const float a = sS.shown;
    char name[32];
    PcCtmPartnerName(1 - view, name, sizeof name);
    const char* text = sS.now.name;
    const char* right = sS.end == kComplete ? "Complete" : sS.end == kFailed ? "Failed" : sS.now.progress;
    unsigned char rgb[3];
    PcTeamsColour(PcTeamOf(1 - view), view, rgb);
    const float team[4] = {a, rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f};
    const float white[4] = {a, 1.0f, 1.0f, 1.0f}, green[4] = {a, 0.45f, 1.0f, 0.35f}, red[4] = {a, 1.0f, 0.4f, 0.3f};
    const float back[4] = {0.45f * a, 0.0f, 0.05f, 0.1f};
    const float* ends = sS.end == kComplete ? green : sS.end == kFailed ? red : white;
    const float kPad = 9.0f, line = 17.0f;
    const float n = Width(h->mpHUDFont, name, kNameScale), r = right[0] ? Width(h->mpFEFont, right, kTextScale) : 0.0f;
    float t = Width(h->mpFEFont, text, kTextScale), scale = kTextScale;
    if (t > kMost)
        scale *= kMost / t, t = kMost;
    const float top = n + (r > 0.0f ? 16.0f + r : 0.0f), w = t > top ? t : top;
    PcTeamGroup(kLeft, kTop);
    PcTeamQuad(h, kLeft, kTop, w + 2.0f * kPad, 2.0f * line + 8.0f, back, 9);
    PcTeamQuad(h, kLeft, kTop, 3.0f, 2.0f * line + 8.0f, team, 10);
    PcTeamText(h, 0, name, kLeft + kPad, kTop + 6.0f, -1, kNameScale, team, 10);
    if (r > 0.0f)
        PcTeamText(h, 1, right, kLeft + kPad + w, kTop + 4.0f, 1, kTextScale, ends, 10);
    PcTeamText(h, 1, text, kLeft + kPad, kTop + 4.0f + line, -1, scale, white, 10);
}
