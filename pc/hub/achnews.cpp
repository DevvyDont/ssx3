// pc/hub/achnews.cpp: the message when something was earned (round ACGAME; HUB.md section 97). Host build only.
//
// The hub sends the steps earned and not told yet (achievements.new: after an event's results, between two parts of a
// career, at the sign-in). They wait here until a screen that may show them draws: the hub's pages, the lobby with the
// last match, the career's page, a loading screen; never a ride. One to three are a card each (sign, name, what was done,
// XP, reward), more are one line, those of the history one card. The sound plays once a message. After kSeenMs on the
// screen the hub is told (POST .../seen) and doesn't send them again; a game closed before that gets them at its next
// start. A message cut short before that (a load that ended) comes again on the next screen.
#include <stdio.h>
#include <string.h>

#include "hubach.h"
#include "hubui.h"
#include "../net/promptsound.h"
#include "../trails.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/eekernel.h"

namespace {

const float kInMs = 260.0f, kOutMs = 260.0f, kUpMs = 5200.0f, kEachMs = 1300.0f, kSeenMs = 1500.0f;
enum { kCards = 3, kChallengePatch = 16, kNoneShown = -1, kFresh = 0, kHistory = 1 };

struct News {
    PcHubAchNews wait[2];       ///< not shown yet: new ones, the history's
    bool told[kPcHubAchMax + kPcHubAchSpecialMax][kPcHubAchStepsMax + 1];   ///< shown by this game already
    PcHubAchNews up;            ///< the message on the screen
    int kind;                   ///< kNoneShown, kFresh, kHistory
    float ms;                   ///< how long it has been drawn
    unsigned int last;          ///< pc/ui's clock at its last frame
    unsigned long long lastNs;
    bool seen, sounded;
};
News gN = {{}, {}, {}, kNoneShown, 0.0f, 0, 0, false, false};

/** One achievement's line in a message: its highest step and the XP of all its steps in it. */
struct Entry {
    int ach, step, xp;
};

int Entries(const PcHubAchNews& n, Entry* out)
{
    int count = 0;
    for (int i = 0; i < n.count; i++) {
        int k = 0;
        while (k < count && out[k].ach != n.items[i].ach)
            k++;
        if (k == count) {
            out[count].ach = n.items[i].ach;
            out[count].step = out[count].xp = 0;
            count++;
        }
        out[k].step = n.items[i].step > out[k].step ? n.items[i].step : out[k].step;
        out[k].xp += n.items[i].xp;
    }
    return count;
}

const char* Xp(int xp, char* buf, int size)
{
    snprintf(buf, size, xp >= 1000 ? "+%d,%03d XP" : "+%d XP", xp >= 1000 ? xp / 1000 : xp, xp % 1000);
    return buf;
}

/** The next message, when one waits. */
void Next(void)
{
    gN.kind = gN.wait[kHistory].count ? kHistory : gN.wait[kFresh].count ? kFresh : kNoneShown;
    if (gN.kind == kNoneShown)
        return;
    gN.up = gN.wait[gN.kind];
    gN.wait[gN.kind].count = 0;
    gN.ms = 0.0f;
    gN.seen = gN.sounded = false;
    Entry e[kPcHubAchNewsMax];
    const int n = Entries(gN.up, e);
    HostLog("hub", "ui: achievements: the message: %d%s (%s%s)", n, gN.kind == kHistory ? " from the history" : "",
            PcHubAchId(e[0].ach), n > 1 ? ", ..." : "");
}

/** Its rewards at (@p x, @p y): the pictures and the names, as far as @p right. */
void RewardLine(const Entry& e, float x, float y, float right, float a)
{
    for (int i = 0; i < PcHubRewardCount(); i++) {
        const PcHubReward& w = PcHubRewardAt(i);
        const bool mine = e.ach >= kPcHubAchMax ? w.from == kPcHubFromSpecial && w.arg == e.ach - kPcHubAchMax
                                                : w.from == kPcHubFromAch && w.arg == e.ach && w.step == e.step;
        if (!mine)
            continue;
        char t[64];
        snprintf(t, sizeof t, "%s: %s", PcHubRewardKindName(w.kind), w.name);
        if (x + PcUiTextWidth(20.0f, t) > right)
            return;
        x += PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiAmber, a), t, kPcUiBold) + 22.0f;
    }
}

void Plate(const PcUiRect& r, float a)
{
    PcUiShadow(r, PcUiAlpha(0x90000000u, a), -16.0f, 16.0f);
    PcUiBox(r, PcUiAlpha(0xFA60460Eu, a), PcUiAlpha(0xFA302005u, a), false, -16.0f, PcUiAlpha(kPcUiAmber, a), 2.5f);
}

void Sign(const Entry& e, const PcUiRect& r, float a)
{
    if (e.ach >= kPcHubAchMax)
        PcUiArtCrest(r, a);
    else
        PcUiArtSign(PcHubSignKey(PcHubAchStepAt(e.ach, e.step).sign), r, a);
}

void Card(const Entry& e, const PcUiRect& r, float a)
{
    Plate(r, a);
    const PcUiRect sign = {r.x + 18.0f, r.y + 20.0f, 72.0f, 72.0f};
    Sign(e, sign, a);
    const float x = r.x + 108.0f, right = r.x + r.w - 22.0f;
    char xp[24];
    const float xw = PcUiText(right, r.y + 14.0f, 26.0f, PcUiAlpha(kPcUiLime, a), Xp(e.xp, xp, sizeof xp),
                              kPcUiAlignRight | kPcUiBold);
    const char* name = PcHubAchName(e.ach);
    float s = 30.0f;
    while (s > 18.0f && PcUiTextWidth(s, name) > right - xw - 20.0f - x)
        s -= 1.0f;
    PcUiText(x, r.y + 12.0f, s, PcUiAlpha(kPcUiWhite, a), name, kPcUiBold);
    const char* text = e.ach >= kPcHubAchMax ? PcHubAchSpecialAt(e.ach - kPcHubAchMax).text
                                             : PcHubAchStepAt(e.ach, e.step).text;
    s = 19.0f;
    while (s > 14.0f && PcUiTextWidth(s, text) > right - x)
        s -= 1.0f;
    PcUiText(x, r.y + 49.0f, s, PcUiAlpha(kPcUiSoft, a), text, 0);
    RewardLine(e, x, r.y + 77.0f, right, a);
}

/** Many in one line: some of their signs, how many, the XP. */
void Line(const Entry* e, int n, bool history, const PcUiRect& r, float a)
{
    Plate(r, a);
    float x = r.x + 20.0f;
    int xp = 0;
    for (int i = 0; i < n; i++) {
        xp += e[i].xp;
        if (i < 4) {
            const PcUiRect s = {x, r.y + 15.0f, 46.0f, 46.0f};
            Sign(e[i], s, a);
            x += 34.0f;
        }
    }
    x += 28.0f;
    char t[64], b[24];
    snprintf(t, sizeof t, history ? "%d achievement%s from your history" : "%d achievement%s", n, n == 1 ? "" : "s");
    PcUiText(x, r.y + 23.0f, 27.0f, PcUiAlpha(kPcUiWhite, a), t, kPcUiBold);
    PcUiText(r.x + r.w - 22.0f, r.y + 24.0f, 26.0f, PcUiAlpha(kPcUiLime, a), Xp(xp, b, sizeof b),
             kPcUiAlignRight | kPcUiBold);
}

} // namespace

void PcHubAchNewsAdd(const PcHubAchNews& n)
{
    PcHubAchNews again;
    memset(&again, 0, sizeof again);
    PcHubAchNews& w = gN.wait[n.history ? kHistory : kFresh];
    for (int i = 0; i < n.count; i++) {
        const PcHubAchItem& x = n.items[i];
        bool have = false;
        if (x.ach < 0 || x.ach >= kPcHubAchMax + kPcHubAchSpecialMax || x.step < 1 || x.step > kPcHubAchStepsMax)
            continue;
        if (gN.told[x.ach][x.step]) {           // (shown before, and the hub didn't hear of it)
            again.items[again.count++] = x;
            continue;
        }
        for (int k = 0; k < 2; k++)
            for (int j = 0; j < gN.wait[k].count; j++)
                have = have || (gN.wait[k].items[j].ach == x.ach && gN.wait[k].items[j].step == x.step);
        for (int j = 0; gN.kind != kNoneShown && j < gN.up.count; j++)
            have = have || (gN.up.items[j].ach == x.ach && gN.up.items[j].step == x.step);
        if (!have && w.count < kPcHubAchNewsMax)
            w.items[w.count++] = x;
    }
    if (again.count)
        PcHubAchSeen(again.items, again.count);
}

void PcHubAchNewsClear(void)
{
    memset(&gN, 0, sizeof gN);
    gN.kind = kNoneShown;
}

void PcHubAchNewsDraw(bool frontEnd)
{
    if (gN.kind == kNoneShown)
        Next();
    if (gN.kind == kNoneShown)
        return;
    const unsigned int now = PcUiNowMs();
    const unsigned long long ns = HostMonotonicNs();
    if (gN.ms > 0.0f && ns - gN.lastNs > 1500000000ull) {       // (a ride, or a long load, between)
        if (gN.seen) {
            Next();
            if (gN.kind == kNoneShown)
                return;
        }
        gN.ms = 0.0f;
    }
    const float dt = gN.ms > 0.0f ? (float)(now - gN.last) : 1.0f;
    gN.ms += dt < 0.0f ? 0.0f : dt > 100.0f ? 100.0f : dt;
    gN.last = now;
    gN.lastNs = ns;
    Entry e[kPcHubAchNewsMax];
    const int n = Entries(gN.up, e);
    const bool cards = gN.kind == kFresh && n <= kCards;
    const float all = kUpMs + (cards ? n - 1 : 0) * kEachMs;
    if (gN.ms >= all) {
        gN.kind = kNoneShown;
        return;
    }
    if (!gN.sounded && gN.ms < 2000.0f) {       // (the menus' bank: the main one in the front end, else the co-op ride's)
        gN.sounded = PcPromptSound(frontEnd ? kPcPromptMain : kPcPromptMenus, kChallengePatch) >= 0;
        if (gN.sounded)
            HostLog("hub", "ui: achievements: its sound, %.0f ms in", gN.ms);
    }
    if (!gN.seen && gN.ms >= kSeenMs) {
        gN.seen = true;
        for (int i = 0; i < gN.up.count; i++)
            gN.told[gN.up.items[i].ach][gN.up.items[i].step] = true;
        PcHubAchSeen(gN.up.items, gN.up.count);
    }
    float a = gN.ms / kInMs;
    a = a > 1.0f ? 1.0f : a;
    if (all - gN.ms < kOutMs)
        a = (all - gN.ms) / kOutMs;
    const float slide = (1.0f - a) * (1.0f - a) * 50.0f, w = cards ? 760.0f : gN.kind == kHistory ? 880.0f : 720.0f, h = cards ? 112.0f : 76.0f;
    const PcUiRect safe = PcUiSafe();
    const float x = safe.x + 0.5f * (safe.w - w), foot = 1080.0f - 128.0f - 14.0f;
    const int rows = cards ? n : 1;
    for (int i = 0; i < rows; i++) {
        const PcUiRect r = {x, foot - (rows - i) * (h + 10.0f) + 10.0f + slide, w, h};
        if (cards)
            Card(e[i], r, a);
        else
            Line(e, n, gN.kind == kHistory, r, a);
    }
    PcUiToastBottom(foot - rows * (h + 10.0f));
}

int PcHubAchTells(int kind, const char* name)
{
    for (int i = 0; name && i < PcHubRewardCount(); i++) {
        const PcHubReward& w = PcHubRewardAt(i);
        if (w.kind == kind && !strcmp(w.name, name))
            return w.from == kPcHubFromAch || (w.from == kPcHubFromSpecial && w.arg == 0);
    }
    return 0;
}
