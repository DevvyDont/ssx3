// pc/hub/hubachpage.cpp: the Profile's pages Achievements and Rewards (round ACGAME; HUB.md section 97). Host build only.
//
// Achievements: the 100 % bar, the groups with their counts, one row each: the next step's sign, the name, what to do for
// that step, its bar with numbers, its reward and XP; done ones with their date. Nearest to done first, then the ones that
// can't be earned yet, then the done ones, newest first. The Track Packs' group only with a pack on this PC; the special
// ones apart. Select on a done one picks it for the profile (three at most). Another rider's page is the same; one who
// hides their stats shows only what is earned (the hub sends no more).
// Rewards: a page per kind: the owned ones first (Select wears one, and takes it off again), then the rest with what earns
// them; beside the list the focused one on the player's own name.
// Colours, panels and the focus are pc/ui's, the pictures round ACART's (pc/ui/uirewards.cpp).
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "hubach.h"
#include "hubui.h"
#include "../tracks/packs.h"
#include "../trails.h"
#include "../../host/plat/hostlog.h"

namespace {

enum { kGroupAll = 0, kGroupFirst = 1, kGroupSpecial = kGroupFirst + kPcHubAchGroups, kGroupCount };
const unsigned int kSignColour[4] = {0xFF58C850u, 0xFFFF9040u, 0xFF303030u, 0xFF303030u};

float Clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

/** A text size from @p size down to @p least at which @p text fits @p width. */
float Fit(const char* text, float size, float least, float width)
{
    while (size > least && PcUiTextWidth(size, text) > width)
        size -= 1.0f;
    return size;
}

const char* Date(unsigned int at, char* buf, int size)
{
    const time_t t = (time_t)at;
    const struct tm* m = at ? localtime(&t) : 0;
    buf[0] = 0;
    if (m)
        snprintf(buf, size, "%04d-%02d-%02d", m->tm_year + 1900, m->tm_mon + 1, m->tm_mday);
    return buf;
}

void Bar(float x, float y, float w, float h, float q, unsigned int c, unsigned int c2, float in)
{
    const PcUiRect track = {x, y, w, h};
    PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 0.5f * h, 0, 0.0f);
    PcUiRect fill = track;
    fill.w = w * Clamp01(q);
    if (fill.w >= 1.0f)
        PcUiBox(fill, PcUiAlpha(c, in), PcUiAlpha(c2, in), false, 0.5f * (fill.w < h ? fill.w : h), 0, 0.0f);
}

/** Whether the Track Packs' bar @p bar (-1: Then and Now) shows: with its pack, or on a page that has something in it. */
bool PackBar(const PcHubProfile& p, int bar)
{
    const bool ssx = PcPacksCount(kPcPackSsx) > 0, tricky = PcPacksCount(kPcPackTricky) > 0;
    if (bar < 0)
        return ssx && tricky;
    return (bar == kPcHubAchBarSsx ? ssx : tricky) || p.ach.steps[bar] > 0;
}

bool Shows(const PcHubProfile& p, int i)
{
    const PcHubAch& a = PcHubAchAt(i);
    return a.group != kPcHubAchGroupPacks || PackBar(p, a.bar) || p.ach.list[i].step > 0;
}

bool Done(const PcHubProfile& p, int i) { return p.ach.list[i].step >= PcHubAchAt(i).steps; }

int Goal(const PcHubAchievements& h, int i)
{
    const PcHubAchStep& s = PcHubAchStepAt(i, h.list[i].step + 1);
    return s.at ? s.at : h.list[i].of;
}

/** How near achievement @p i's next step is (0 .. 1). */
float Near(const PcHubAchievements& h, int i)
{
    const int goal = Goal(h, i);
    return goal > 0 ? Clamp01((float)h.list[i].n / (float)goal) : 0.0f;
}

/** The place in the list: smaller comes first. */
double Order(const PcHubProfile& p, int i)
{
    const PcHubAchState& s = p.ach.list[i];
    if (Done(p, i))
        return 3.0 + 1.0 - s.at[PcHubAchAt(i).steps - 1] / 4294967296.0;
    return (PcHubAchStepAt(i, s.step + 1).later ? 2.0 : 1.0) - Near(p.ach, i);
}

/** Group @p g's achievements in the page's order. @return how many */
int List(const PcHubProfile& p, int g, int* out)
{
    int n = 0;
    if (g == kGroupSpecial) {
        for (int pass = 0; pass < 2; pass++)        // (the ones it has first)
            for (int i = 0; i < PcHubAchSpecialCount(); i++)
                if (p.ach.special[i] == (pass == 0) && (p.ach.special[i] || !p.hidden || p.you))
                    out[n++] = kPcHubAchMax + i;
        return n;
    }
    double key[kPcHubAchMax];
    for (int i = 0; i < PcHubAchCount(); i++) {
        if (!Shows(p, i) || (g == kGroupAll ? PcHubAchAt(i).group == kPcHubAchGroupPacks
                                            : PcHubAchAt(i).group != g - kGroupFirst)
            || (p.hidden && !p.you && !p.ach.list[i].step))
            continue;
        const double k = Order(p, i);
        int j = n++;
        for (; j > 0 && key[j - 1] > k; j--)
            key[j] = key[j - 1], out[j] = out[j - 1];
        key[j] = k, out[j] = i;
    }
    return n;
}

/** Group @p g's finished ones and how many there are. */
void Count(const PcHubProfile& p, int g, int* done, int* of)
{
    *done = *of = 0;
    if (g == kGroupAll) {
        *done = p.ach.done[kPcHubAchBarMain], *of = p.ach.of[kPcHubAchBarMain];
    } else if (g == kGroupSpecial) {
        *of = PcHubAchSpecialCount();
        for (int i = 0; i < *of; i++)
            *done += p.ach.special[i];
    } else {
        for (int i = 0; i < PcHubAchCount(); i++)
            if (PcHubAchAt(i).group == g - kGroupFirst && Shows(p, i))
                (*of)++, *done += Done(p, i);
    }
}

/** The small picture of a reward in @p r (a title has none: false). */
bool Thumb(int kind, const char* id, const PcUiRect& r, float a)
{
    const float cy = r.y + 0.5f * r.h, s = r.h < r.w ? r.h : r.w;
    if (kind == kPcHubRewardTrail) {
        PcUiBox(r, PcUiAlpha(0x60201005u, a), PcUiAlpha(0x60201005u, a), false, 4.0f, 0, 0.0f);
        PcTrailPreview(r, PcTrailOf(id), a);
    } else if (kind == kPcHubRewardNameplate) {
        PcUiArtNameplate(id, r, a);
    } else if (kind == kPcHubRewardMark) {
        PcUiArtMark(id, r.x + 0.5f * (r.w - s), cy - 0.5f * s, s, a);
    } else if (kind == kPcHubRewardBanner) {
        PcUiArtBannerId(id, r, a);
    } else if (kind == kPcHubRewardFrame) {
        PcHubUiLevelFrame(r.x + 0.5f * r.w, cy, 0.4f * s, 0, id, a);
    } else if (kind == kPcHubRewardCard) {
        PcUiArtCard(id, r, a);
    } else {
        return false;
    }
    return true;
}

/** The focus treatment of a list row; the selected group's or kind's box when @p on. */
void GroupRow(const PcUiRect& r, const PcUiItemState& st, bool on, const char* name, const char* count, bool full, float in)
{
    const PcUiRect s = {r.x + 4.0f * st.focus, r.y, r.w, r.h};
    if (on)
        PcUiBox(s, PcUiAlpha(0x30226AFFu, in), PcUiAlpha(0x08226AFFu, in), false, -10.0f, PcUiAlpha(kPcUiOrange, in), 2.0f);
    PcUiFocusBox(s, st.focus * in, st.shine, false);
    const float cw = PcUiText(s.x + s.w - 12.0f, s.y + 0.5f * s.h - 10.0f, 18.0f,
                              PcUiAlpha(full ? kPcUiLime : kPcUiMuted, in), count, kPcUiAlignRight | kPcUiBold);
    const float room = s.w - 24.0f - cw - 8.0f, ts = Fit(name, 21.0f, 15.0f, room);
    PcUiText(s.x + 12.0f, s.y + 0.5f * (s.h - ts) - 1.0f, ts, PcUiAlpha(kPcUiWhite, in), name, kPcUiBold);
}

/**
 * Entry @p i of the left list has the focus: it opens. Coming in from the rows or from the sections, the focus goes to
 * the entry that is open instead (@p open; the nearest one in height would open another).
 */
void Opens(PcHubAchPage& v, int i, const char* open, bool clicked)
{
    if (i == v.group)
        return;
    if (!v.inGroups && !clicked) {
        PcUiFocus(open);
        return;
    }
    v.group = i;
    v.first = v.row = 0;
}

/** Scrolls by the focus: row @p i of @p n, @p vis of them in view. */
void Follow(PcHubAchPage& v, int i, int n, int vis)
{
    v.row = i;
    if (i == v.first && i > 0)
        v.first--;
    else if (i == v.first + vis - 1 && i < n - 1)
        v.first++;
}

void ScrollBar(const PcHubAchPage& v, int n, int vis, float x, float y, float h, float in)
{
    if (n <= vis)
        return;
    const PcUiRect b = {x, y + h * v.first / n, 4.0f, h * vis / n};
    PcUiBox(b, PcUiAlpha(0x60FFFFFFu, in), PcUiAlpha(0x60FFFFFFu, in), false, 2.0f, 0, 0.0f);
}

int ShownAt(const PcHubAchievements& h, int ach)
{
    for (int i = 0; i < h.shownCount; i++)
        if (h.shown[i] == ach)
            return i;
    return -1;
}

/** Select on a done row of your own: on the profile, or off it. */
void ToggleShown(const PcHubProfile& p, int ach)
{
    int list[kPcHubAchShownMax + 1], n = 0;
    const int at = ShownAt(p.ach, ach);
    for (int i = 0; i < p.ach.shownCount; i++)
        if (i != at)
            list[n++] = p.ach.shown[i];
    if (at < 0) {
        if (n == kPcHubAchShownMax) {
            PcHubToastNow("Three are on your profile already", kPcUiToneInfo);
            return;
        }
        list[n++] = ach;
    }
    PcHubProfileShowAch(list, n);
}

/** Achievement @p i's (or special one's) row in @p r. */
void AchRow(const PcHubProfile& p, int ach, const PcUiRect& r, float in)
{
    const bool special = ach >= kPcHubAchMax;
    const PcHubAchSpecial* sp = special ? &PcHubAchSpecialAt(ach - kPcHubAchMax) : 0;
    const PcHubAch* a = special ? 0 : &PcHubAchAt(ach);
    const PcHubAchState* s = special ? 0 : &p.ach.list[ach];
    // (one who hides their stats: the steps done, nothing of the next)
    const bool all = special ? p.ach.special[ach - kPcHubAchMax] : Done(p, ach) || (p.hidden && !p.you);
    const int k = special ? 1 : all ? s->step : s->step + 1;        // (the step the row is about)
    const PcHubAchStep* step = special ? 0 : &PcHubAchStepAt(ach, k);
    const bool later = !all && (special ? sp->later : step->later);
    const float dim = in * (later ? 0.55f : 1.0f);
    char line[96], num[32], goal[32];
    // the sign, its steps under it
    const float sx = r.x + 12.0f;
    if (special) {
        const PcUiRect c = {sx, r.y + 0.5f * r.h - 26.0f, 42.0f, 52.0f};
        if (ach == kPcHubAchMax)
            PcUiArtCrest(c, dim * (all ? 1.0f : 0.5f));
        else
            PcUiHexagon(sx + 21.0f, r.y + 0.5f * r.h, 19.0f, PcUiAlpha(all ? 0xFF2A9CD8u : 0x30FFFFFFu, dim),
                        PcUiAlpha(0x60FFFFFFu, dim), 2.0f);
    } else {
        const bool dots = a->steps > 1;
        const PcUiRect c = {sx, r.y + (dots ? 10.0f : 0.5f * r.h - 23.0f), 46.0f, 46.0f};
        PcUiArtSign(PcHubSignKey(step->sign), c, dim);
        for (int i = 0; dots && i < a->steps; i++) {
            const PcUiRect d = {sx + 23.0f + (i - 0.5f * a->steps) * 14.0f + 1.0f, r.y + 63.0f, 12.0f, 6.0f};
            const unsigned int c2 = i < s->step ? kPcUiLime : 0x40FFFFFFu;
            PcUiBox(d, PcUiAlpha(c2, in), PcUiAlpha(c2, in), false, 2.0f, 0, 0.0f);
        }
    }
    // right: the reward and the XP; under them the bar, or the date
    const float right = r.x + r.w - 16.0f, tx = r.x + 72.0f, sideW = r.w < 900.0f ? 250.0f : 330.0f;
    float x = right, y = r.y + 9.0f;
    if (step) {
        snprintf(line, sizeof line, "+%d XP", PcHubSignXp(step->sign));
        x -= PcUiText(x, y + 1.0f, 19.0f, PcUiAlpha(all ? kPcUiMuted : kPcUiLime, dim), line, kPcUiAlignRight | kPcUiBold)
             + 14.0f;
    }
    for (int i = 0; i < PcHubRewardCount(); i++) {
        const PcHubReward& w = PcHubRewardAt(i);
        if (special ? w.from != kPcHubFromSpecial || w.arg != ach - kPcHubAchMax
                    : w.from != kPcHubFromAch || w.arg != ach || w.step != k)
            continue;
        // (a picture says its kind; a title, or the second of two, in words)
        const float pw = w.kind == kPcHubRewardTitle ? 0.0f : w.kind == kPcHubRewardMark || w.kind == kPcHubRewardFrame
                                                     ? 30.0f : 58.0f;
        float ns = 18.0f;
        const float need = PcUiTextWidth(ns, w.name) + (pw > 0.0f ? pw + 8.0f : 0.0f) + 14.0f;
        if (x - need < tx + 150.0f)
            continue;
        const float nw = PcUiText(x, y + 2.0f, ns, PcUiAlpha(w.kind == kPcHubRewardTitle ? kPcUiAmber : kPcUiInk, dim),
                                  w.name, kPcUiAlignRight | kPcUiBold);
        x -= nw + 8.0f;
        if (pw > 0.0f) {
            const PcUiRect pic = {x - pw, y - 2.0f, pw, 28.0f};
            Thumb(w.kind, w.id, pic, dim);
            x -= pw + 8.0f;
        }
        x -= 6.0f;
    }
    const float nameRoom = x - tx;
    // the name; picked for the profile
    const char* name = PcHubAchName(ach);
    const bool shown = ShownAt(p.ach, ach) >= 0;
    const float badge = shown ? PcUiTextWidth(16.0f, "ON PROFILE") + 30.0f : 0.0f;
    const float fs = Fit(name, 25.0f, 17.0f, nameRoom - badge);
    const float nw = PcUiText(tx, r.y + 8.0f + 0.5f * (25.0f - fs), fs, PcUiAlpha(kPcUiWhite, dim), name, kPcUiBold);
    if (shown && nw + badge <= nameRoom)
        PcHubUiBadge(tx + nw + 12.0f, r.y + 23.0f, "ON PROFILE", kPcUiOrange, kPcUiWhite, in);
    // what to do
    PcUiTextWrap(tx, r.y + 38.0f, right - sideW - 18.0f - tx, 18.0f, PcUiAlpha(all ? kPcUiMuted : kPcUiSoft, dim),
                 special ? sp->text : step->text, 0);
    const float by = r.y + 52.0f;
    const unsigned int at = all ? special ? p.ach.specialAt[ach - kPcHubAchMax] : s->at[k - 1] : 0;
    if (all) {
        Date(at, line, sizeof line);
        PcUiText(right, by - 5.0f, 20.0f, PcUiAlpha(kPcUiLime, in), line[0] ? line : "Done", kPcUiAlignRight | kPcUiBold);
    } else if (later) {
        PcUiText(right, by - 5.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), "Coming later", kPcUiAlignRight | kPcUiBold);
    } else if (step && step->unit != kPcHubAchUnitNone) {
        PcHubAchNumber(s->n, step->unit, num, sizeof num);
        PcHubAchNumber(Goal(p.ach, ach), step->unit, goal, sizeof goal);
        snprintf(line, sizeof line, "%s / %s", num, goal);
        PcUiText(right, by - 9.0f, 18.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiAlignRight);
        Bar(right - sideW, by + 16.0f, sideW, 8.0f, Near(p.ach, ach), kPcUiOrange, kPcUiAmber, in);
    }
}

/** The strip at the page's top: what is done, of what. @return its height */
float Strip(const PcHubProfile& p, int group, const PcUiRect& r, float in)
{
    const PcHubAchievements& h = p.ach;
    char line[64];
    const float x = r.x + 22.0f, w = r.w - 44.0f, y = r.y + 14.0f;
    if (group == kGroupFirst + kPcHubAchGroupPacks) {       // each game's own bar
        static const char* const kGames[3] = {"", "SSX Tricky", "SSX (2000)"};
        int n = 0;
        const bool both = PackBar(p, kPcHubAchBarTricky) && PackBar(p, kPcHubAchBarSsx);
        for (int b = kPcHubAchBarTricky; b <= kPcHubAchBarSsx; b++) {
            if (!PackBar(p, b))
                continue;
            const float bw = both ? 0.5f * (w - 40.0f) : w, bx = x + n++ * (bw + 40.0f);
            const float nw = PcUiText(bx, y + 10.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), kGames[b], kPcUiBold);
            snprintf(line, sizeof line, "%d / %d", h.done[b], h.of[b]);
            const float cw = PcUiText(bx + bw, y + 10.0f, 23.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiAlignRight | kPcUiBold);
            Bar(bx + nw + 16.0f, y + 18.0f, bw - nw - cw - 32.0f, 12.0f,
                h.ofSteps[b] ? (float)h.steps[b] / h.ofSteps[b] : 0.0f, kPcUiOrange, kPcUiAmber, in);
        }
        return 62.0f;
    }
    const int b = kPcHubAchBarMain;
    const bool all = h.of[b] > 0 && h.done[b] == h.of[b];
    const PcUiRect crest = {x, r.y + 8.0f, 40.0f, 50.0f};
    PcUiArtCrest(crest, in * (all ? 1.0f : 0.4f));
    snprintf(line, sizeof line, "%d / %d", h.done[b], h.of[b]);
    const float nw = PcUiText(x + 54.0f, y, 34.0f, PcUiAlpha(all ? kPcUiLime : kPcUiWhite, in), line, kPcUiBold);
    snprintf(line, sizeof line, "%d %%", h.ofSteps[b] ? 100 * h.steps[b] / h.ofSteps[b] : 0);
    const float pw = PcUiText(x + w, y + 7.0f, 24.0f, PcUiAlpha(all ? kPcUiLime : kPcUiInk, in), line,
                              kPcUiAlignRight | kPcUiBold);
    const float bx = x + 54.0f + nw + 22.0f;
    Bar(bx, y + 13.0f, x + w - pw - 18.0f - bx, 14.0f, h.ofSteps[b] ? (float)h.steps[b] / h.ofSteps[b] : 0.0f,
        all ? kPcUiLime : kPcUiOrange, all ? kPcUiLime : kPcUiAmber, in);
    return 62.0f;
}

// ---- the rewards ----

struct RewardRow {
    int kind;
    char id[kPcHubRewardIdMax];
    const PcHubReward* r;       ///< its entry in the list (0: a season's title)
    bool own;
};

bool Owns(const PcHubProfile& p, int kind, const char* id)
{
    if (kind == kPcHubRewardBanner && id[0] >= '0' && id[0] <= '5' && !id[1])
        return true;            // (the six slot colours are everyone's)
    if (kind == kPcHubRewardFrame && !strcmp(id, "plain"))
        return true;
    for (int i = 0; i < p.ownedCount; i++)
        if (p.owned[i].kind == kind && !strcmp(p.owned[i].id, id))
            return true;
    return false;
}

/** Kind @p kind's rewards: the owned ones first. @return how many, @p owned of them owned */
int Rewards(const PcHubProfile& p, int kind, RewardRow* out, int max, int* owned)
{
    int n = 0;
    *owned = 0;
    for (int pass = 0; pass < 3; pass++) {      // owned; to earn now; coming later
        for (int i = 0; i < PcHubRewardCount() && n < max; i++) {
            const PcHubReward& w = PcHubRewardAt(i);
            if (w.kind != kind)
                continue;
            const bool own = Owns(p, kind, w.id);
            if (pass != (own ? 0 : w.later ? 2 : 1) || (!own && w.from == kPcHubFromOld))
                continue;
            out[n].kind = kind, out[n].r = &w, out[n].own = own;
            snprintf(out[n++].id, sizeof out[0].id, "%s", w.id);
        }
        for (int i = 0; pass == 0 && i < p.ownedCount && n < max; i++) {
            if (p.owned[i].kind != kind || PcHubRewardOf(kind, p.owned[i].id))
                continue;
            out[n].kind = kind, out[n].r = 0, out[n].own = true;
            snprintf(out[n++].id, sizeof out[0].id, "%s", p.owned[i].id);
        }
        if (pass == 0)
            *owned = n;
    }
    return n;
}

/** What shows now: the choice, else the level's title or frame. */
bool Wears(const PcHubProfile& p, const RewardRow& w)
{
    const char* pref = p.pref.id[w.kind];
    if (pref[0])
        return !strcmp(pref, w.id);
    if (w.kind == kPcHubRewardTitle)
        return w.r && !strcmp(p.title, w.r->name);
    if (w.kind == kPcHubRewardFrame)
        return !strcmp(p.frame, w.id);
    return false;
}

/** What earns it, in one line ("Podium Regular", "Level 20"). */
const char* Earn(const PcHubReward* r, char* buf, int size)
{
    buf[0] = 0;
    if (r && r->from == kPcHubFromLevel)
        snprintf(buf, size, "Level %d", r->arg);
    else if (r && r->from == kPcHubFromAch)
        snprintf(buf, size, "%s", PcHubAchAt(r->arg).name);
    else if (r && r->from == kPcHubFromSpecial)
        snprintf(buf, size, "%s", PcHubAchSpecialAt(r->arg).name);
    else if (r && r->from == kPcHubFromBar)
        snprintf(buf, size, "%s", r->earn);
    return buf;
}

/** The focused reward on the player's own name, in @p r. */
void Preview(const PcHubProfile& p, const RewardRow& w, const PcUiRect& r, float in)
{
    const float cx = r.x + 0.5f * r.w, x = r.x + 24.0f, iw = r.w - 48.0f, a = in;
    char name[40], line[160], num[32], goal[32];
    PcHubRewardName(w.kind, w.id, name, sizeof name);
    // the picture's box
    const PcUiRect box = {x, r.y + 24.0f, iw, 236.0f};
    PcUiBox(box, PcUiAlpha(0x50301404u, a), PcUiAlpha(0x70402008u, a), true, -14.0f, PcUiAlpha(0x30FFFFFFu, a), 1.5f);
    const float cy = box.y + 0.5f * box.h;
    if (w.kind == kPcHubRewardTitle) {
        const float ns = Fit(p.name, 44.0f, 24.0f, iw - 40.0f), ts = Fit(name, 30.0f, 18.0f, iw - 40.0f);
        PcUiText(cx, cy - ns - 2.0f, ns, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiAlignCentre | kPcUiBold);
        PcUiText(cx, cy + 10.0f, ts, PcUiAlpha(kPcUiAmber, a), name, kPcUiAlignCentre | kPcUiBold);
    } else if (w.kind == kPcHubRewardTrail) {
        const PcUiRect t = {box.x + 12.0f, box.y + 46.0f, box.w - 24.0f, box.h - 92.0f};
        PcTrailPreview(t, PcTrailOf(w.id), a);
    } else if (w.kind == kPcHubRewardNameplate || w.kind == kPcHubRewardBanner) {
        // a roster's row with it
        const float h = w.kind == kPcHubRewardBanner ? 104.0f : 96.0f;
        const PcUiRect row = {box.x + 16.0f, cy - 0.5f * h, box.w - 32.0f, h};
        const float ns = Fit(p.name, 34.0f, 20.0f, row.w - 130.0f);
        PcUiBox(row, PcUiAlpha(0xF060460Eu, a), PcUiAlpha(0xF5302005u, a), false, 0.0f, 0, 0.0f);
        if (w.kind == kPcHubRewardBanner)
            PcUiArtBannerId(w.id, row, a, 110.0f + PcUiTextWidth(ns, p.name));
        else
            PcUiArtNameplate(w.id, row, a);
        PcHubUiLevelFrame(row.x + 56.0f, cy, 24.0f, p.level, p.frame, a);
        PcUiText(row.x + 96.0f, cy - 0.5f * ns - 2.0f, ns, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold | kPcUiShadow);
    } else if (w.kind == kPcHubRewardMark) {
        const float ns = Fit(p.name, 40.0f, 22.0f, iw - 120.0f), ms = 1.3f * ns;
        const float tw = ms + 10.0f + PcUiTextWidth(ns, p.name);
        PcUiText(cx - 0.5f * tw, cy - 0.5f * ns - 2.0f, ns, PcUiAlpha(kPcUiWhite, a), p.name, kPcUiBold);
        PcUiArtMark(w.id, cx + 0.5f * tw - ms, cy - 0.5f * ms, ms, a);
    } else if (w.kind == kPcHubRewardFrame) {
        PcHubUiLevelFrame(cx, cy, 82.0f, p.level, w.id, a);
    } else {
        const float s = box.h - 16.0f;
        const PcUiRect card = {cx - 0.5f * s, box.y + 8.0f, s, s}, pic = PcUiArtCardInner(w.id, card);
        float uv[4];
        if (PcHubUiCoursePicture(0, 0, uv))
            PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, a), 0.0f, false);
        else
            PcUiBox(pic, PcUiAlpha(0xFFB0805Au, a), PcUiAlpha(0xFF50301Au, a), true, 0.0f, 0, 0.0f);
        PcUiArtCard(w.id, card, a);
    }
    // its name, and what earns it
    float y = box.y + box.h + 18.0f;
    const float ts = Fit(name, 30.0f, 18.0f, iw);
    PcUiText(x, y, ts, PcUiAlpha(kPcUiWhite, a), name, kPcUiBold);
    y += 42.0f;
    if (!w.r)
        return;
    if (w.r->from != kPcHubFromAch) {
        const char* earn = w.r->from == kPcHubFromSpecial ? PcHubAchSpecialAt(w.r->arg).text : Earn(w.r, line, sizeof line);
        y += PcUiTextWrap(x, y, iw, 21.0f, PcUiAlpha(kPcUiSoft, a), earn, 0) + 10.0f;
        if (w.r->later && !w.own)
            PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiMuted, a), "Coming later", kPcUiBold);
        return;
    }
    const PcHubAch& ach = PcHubAchAt(w.r->arg);
    const PcHubAchStep& step = PcHubAchStepAt(w.r->arg, w.r->step);
    const PcHubAchState& s = p.ach.list[w.r->arg];
    const PcUiRect sign = {x, y, 34.0f, 34.0f};
    PcUiArtSign(PcHubSignKey(step.sign), sign, a);
    PcUiText(x + 46.0f, y + 5.0f, Fit(ach.name, 23.0f, 16.0f, iw - 46.0f), PcUiAlpha(kPcUiInk, a), ach.name, kPcUiBold);
    y += 46.0f;
    y += PcUiTextWrap(x, y, iw, 20.0f, PcUiAlpha(kPcUiSoft, a), step.text, 0) + 14.0f;
    if (w.own) {
        if (s.step >= w.r->step && s.at[w.r->step - 1])
            PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiLime, a), Date(s.at[w.r->step - 1], line, sizeof line), kPcUiBold);
    } else if (step.later) {
        PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiMuted, a), "Coming later", kPcUiBold);
    } else if (step.unit != kPcHubAchUnitNone && p.ach.known) {
        // (a count toward an earlier step of other things, "feats at level 2", is not this one's)
        const int goalN = step.at ? step.at : s.of;
        const bool next = s.step + 1 == w.r->step;
        PcHubAchNumber(next || s.n < goalN ? s.n : 0, step.unit, num, sizeof num);
        PcHubAchNumber(goalN, step.unit, goal, sizeof goal);
        snprintf(line, sizeof line, "%s / %s", num, goal);
        PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiInk, a), line, 0);
        Bar(x, y + 28.0f, iw, 9.0f, goalN > 0 ? (float)s.n / goalN : 0.0f, kPcUiOrange, kPcUiAmber, a);
    }
}

} // namespace

void PcHubAchBuild(PcHubAchPage& v, const PcHubProfile& p, const PcUiRect& r, bool own, float in)
{
    if (!p.ach.known) {
        PcUiText(r.x + 0.5f * r.w, r.y + 0.5f * r.h - 14.0f, 26.0f, PcUiAlpha(kPcUiMuted, in), "No achievements to show",
                 kPcUiAlignCentre);
        return;
    }
    const float groupW = r.w < 1100.0f ? 214.0f : 250.0f;
    if (v.group < 0 || v.group >= kGroupCount)
        v.group = kGroupAll;
    const float top = r.y + Strip(p, v.group, r, in) + 6.0f;
    float y = top;
    char id[12], open[12], line[48];
    bool groupFocused = false;
    snprintf(open, sizeof open, "ag%d", v.group);
    for (int g = 0; g < kGroupCount; g++) {
        int done, of;
        Count(p, g, &done, &of);
        if (!of)
            continue;                           // (the Track Packs without a pack)
        const PcUiRect row = {r.x + 14.0f, y, groupW - 14.0f, 46.0f};
        snprintf(id, sizeof id, "ag%d", g);
        const PcUiItemState st = PcUiItem(id, row, 0, "");
        if (st.focused) {
            groupFocused = true;
            Opens(v, g, open, st.activated);
        }
        if (g == kGroupSpecial)
            snprintf(line, sizeof line, "%d", done);
        else
            snprintf(line, sizeof line, "%d / %d", done, of);
        GroupRow(row, st, g == v.group, g == kGroupAll ? "All" : g == kGroupSpecial ? "Special"
                 : PcHubAchGroupName(g - kGroupFirst), line, done == of, in);
        y += 51.0f;
    }
    int list[kPcHubAchMax + kPcHubAchSpecialMax];
    const int n = List(p, v.group, list);
    const float rowH = 86.0f, lx = r.x + groupW + 12.0f, lw = r.w - groupW - 12.0f - 18.0f, bottom = r.y + r.h - 10.0f;
    int vis = (int)((bottom - top + 6.0f) / rowH);
    vis = vis < 1 ? 1 : vis;
    v.first = v.first > n - vis ? n - vis : v.first;
    v.first = v.first < 0 ? 0 : v.first;
    if (!n)
        PcUiText(lx + 0.5f * lw, top + 120.0f, 24.0f, PcUiAlpha(kPcUiMuted, in), "Nothing earned yet", kPcUiAlignCentre);
    const int first = v.first;
    for (int i = first; i < n && i < first + vis; i++) {
        const PcUiRect row = {lx, top + (i - first) * rowH, lw, rowH - 6.0f};
        const int ach = list[i];
        const bool done = ach >= kPcHubAchMax ? p.ach.special[ach - kPcHubAchMax] : p.ach.list[ach].step > 0;
        snprintf(id, sizeof id, "ar%d", i);
        const PcUiItemState st = PcUiItem(id, row, 0, !own || !done ? "" : ShownAt(p.ach, ach) >= 0
                                          ? "Select takes it off your profile." : "Select shows it on your profile.");
        if (st.focused)
            Follow(v, i, n, vis);
        PcUiBox(row, PcUiAlpha(0x0CFFFFFFu, in), PcUiAlpha(0x0CFFFFFFu, in), false, -12.0f, 0, 0.0f);
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        AchRow(p, ach, row, in);
        if (st.activated && own && done)
            ToggleShown(p, ach);
    }
    v.inGroups = groupFocused;
    ScrollBar(v, n, vis, r.x + r.w - 12.0f, top, bottom - top, in);
}

void PcHubRewardsBuild(PcHubAchPage& v, const PcHubProfile& p, const PcUiRect& r, float in)
{
    static RewardRow rows[kPcHubOwnedMax], other[kPcHubOwnedMax];
    const float kindW = r.w < 1100.0f ? 226.0f : 262.0f, top = r.y + 18.0f;
    if (v.group < 0 || v.group >= kPcHubRewardKinds)
        v.group = 0;
    char id[12], open[12], line[64], name[40];
    bool kindFocused = false;
    snprintf(open, sizeof open, "rk%d", v.group);
    for (int k = 0; k < kPcHubRewardKinds; k++) {
        int owned;
        const int n = Rewards(p, k, other, kPcHubOwnedMax, &owned);
        const PcUiRect row = {r.x + 14.0f, top + k * 51.0f, kindW - 14.0f, 46.0f};
        snprintf(id, sizeof id, "rk%d", k);
        const PcUiItemState st = PcUiItem(id, row, 0, "");
        if (st.focused) {
            kindFocused = true;
            Opens(v, k, open, st.activated);
        }
        snprintf(line, sizeof line, "%d / %d", owned, n);
        GroupRow(row, st, k == v.group, PcHubRewardPageName(k), line, owned == n, in);
    }
    int owned;
    const int n = Rewards(p, v.group, rows, kPcHubOwnedMax, &owned);
    const float prevW = r.w < 1100.0f ? 372.0f : 470.0f, lx = r.x + kindW + 12.0f, lw = r.w - kindW - prevW - 36.0f;
    const float rowH = 54.0f, bottom = r.y + r.h - 10.0f;
    int vis = (int)((bottom - top + 6.0f) / rowH);
    vis = vis < 1 ? 1 : vis;
    int worn = 0;                               // from the kinds the preview shows what is worn, else the first: in view
    for (int i = 0; i < n && !worn; i++)
        worn = Wears(p, rows[i]) ? i : 0;
    if (kindFocused)
        v.first = worn < vis ? 0 : worn - vis / 2;
    v.first = v.first > n - vis ? n - vis : v.first;
    v.first = v.first < 0 ? 0 : v.first;
    const int first = v.first;
    for (int i = first; i < n && i < first + vis; i++) {
        const RewardRow& w = rows[i];
        const PcUiRect row = {lx, top + (i - first) * rowH, lw, rowH - 6.0f};
        const bool on = Wears(p, w), chosen = p.pref.id[w.kind][0] && on;
        const char* help = !w.own ? "" : chosen ? "Select takes it off." : on ? "" : "Select wears it.";
        snprintf(id, sizeof id, "rw%d", i);
        const PcUiItemState st = PcUiItem(id, row, w.own ? 0 : kPcUiDisabled, help);
        if (st.focused)
            Follow(v, i, n, vis);
        const float a = in * (w.own ? 1.0f : 0.55f);
        PcUiFocusBox(row, st.focus * in, st.shine, !w.own);
        float x = row.x + 14.0f;
        if (w.kind != kPcHubRewardTitle) {
            const float pw = w.kind == kPcHubRewardMark || w.kind == kPcHubRewardFrame ? 36.0f : 66.0f;
            const PcUiRect pic = {x, row.y + 7.0f, pw, 34.0f};
            Thumb(w.kind, w.id, pic, a);
            x += pw + 12.0f;
        }
        float right = row.x + row.w - 12.0f;
        PcHubRewardName(w.kind, w.id, name, sizeof name);
        const float ns = Fit(name, 22.0f, 16.0f, right - x), nw = PcUiTextWidth(ns, name);
        PcUiText(x, row.y + 0.5f * (row.h - ns) - 1.0f, ns, PcUiAlpha(kPcUiWhite, a), name, kPcUiBold);
        if (on) {
            const float bw = PcUiTextWidth(16.0f, "WORN") + 18.0f;
            PcHubUiBadge(right - bw, row.y + 0.5f * row.h, "WORN", kPcUiOrange, kPcUiWhite, in);
        } else if (!w.own) {
            Earn(w.r, line, sizeof line);
            const float es = Fit(line, 17.0f, 14.0f, right - x - nw - 14.0f);
            if (strcmp(line, name) && PcUiTextWidth(es, line) <= right - x - nw - 14.0f)
                PcUiText(right, row.y + 0.5f * (row.h - es), es, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
        }
        if (st.activated && w.own && (chosen || !on))
            PcHubProfileWear(w.kind, chosen ? "" : w.id);
    }
    v.inGroups = kindFocused;
    v.row = v.row >= n ? n - 1 : v.row < 0 ? 0 : v.row;
    ScrollBar(v, n, vis, lx + lw + 4.0f, top, bottom - top, in);
    const PcUiRect side = {r.x + r.w - prevW - 4.0f, r.y + 8.0f, prevW, r.h - 16.0f};
    const PcUiRect sep = {side.x - 2.0f, r.y + 20.0f, 2.0f, r.h - 40.0f};
    PcUiBox(sep, PcUiAlpha(0x30FFFFFFu, in), PcUiAlpha(0x30FFFFFFu, in), false, 0.0f, 0, 0.0f);
    const int show = kindFocused ? worn : v.row;
    if (n)
        Preview(p, rows[show], side, in);
}

float PcHubAchShown(const PcHubProfile& p, float x, float y, float w, float in)
{
    if (!p.ach.known || !p.ach.shownCount)
        return 0.0f;
    const float gap = 14.0f, cw = (w - 2.0f * gap) / 3.0f, h = 64.0f;
    for (int i = 0; i < p.ach.shownCount; i++) {
        const int ach = p.ach.shown[i];
        const PcUiRect c = {x + i * (cw + gap), y, cw, h};
        PcUiBox(c, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x08FFFFFFu, in), true, -12.0f, 0, 0.0f);
        const PcUiRect sign = {c.x + 12.0f, c.y + 10.0f, 44.0f, 44.0f};
        if (ach == kPcHubAchMax)
            PcUiArtCrest(sign, in);
        else if (ach > kPcHubAchMax)
            PcUiHexagon(sign.x + 22.0f, sign.y + 22.0f, 19.0f, PcUiAlpha(0xFF2A9CD8u, in), PcUiAlpha(0x60FFFFFFu, in), 2.0f);
        else
            PcUiArtSign(PcHubSignKey(PcHubAchStepAt(ach, p.ach.list[ach].step).sign), sign, in);
        const char* name = PcHubAchName(ach);
        const float fs = Fit(name, 21.0f, 15.0f, cw - 80.0f);
        const bool two = PcUiTextWidth(fs, name) > cw - 80.0f;
        if (two)
            PcUiTextWrap(c.x + 68.0f, c.y + 13.0f, cw - 76.0f, 17.0f, PcUiAlpha(kPcUiWhite, in), name, kPcUiBold);
        else
            PcUiText(c.x + 68.0f, c.y + 0.5f * (h - fs) - 1.0f, fs, PcUiAlpha(kPcUiWhite, in), name, kPcUiBold);
    }
    return h;
}
