// pc/hub/hubprofile.cpp: the Profile view on pc/ui (round R3; docs/online/RANKED.md 6.4, HUB.md section 53). Host
// build only.
//
// Two places draw it, from pc/hub's profile reads (PcHubProfileFetch: GET /v1/me/profile and
// /v1/riders/{name}/profile):
//   - the hub's Profile tab (pc/hub/hubplay.cpp): your own, with the XP bar and every section;
//   - another rider's profile sheet, over the screen showing (the lobby's roster through its action sheet, the Last
//     match card's rows, a Records board's rows, the Profile tab's own sheet for tests): the level only (no XP
//     numbers), no Titles & frames, no Account.
// The header: the level hexagon in the frame's colours, the name, the title, the XP bar (yours), the main rider and
// member since; the two ladders' rank rows (the badge in its tier's colour, the bar in the division, the placement
// "Placement 3 / 5", Champion's gate "Diamond III: Champion at 8 opponents, 3 so far", "ranks among N riders" while a
// ladder has fewer than 10 placed riders, the season's peak). The sections (left; the focus picks one): Overview (the
// totals, the favourite course, the ranked summary), Courses (Square changes the order: most raced, best rank, most
// time, name), Records (the top five and how many boards), Matches (the last ten; Confirm opens a match's detail: the
// RP change as place and catch-up, your XP), Titles & frames (yours: Confirm shows an owned one), Account (yours:
// rider name, account, region, "Hide my stats" left / right, Sign out). A hidden rider's stats read "NAME keeps their
// stats private" (everyone's do until RANKED.md R4's import). Each state is logged once ("ui: profile: ...") for the
// tests. Round URC (RANKED.md 19): the ladders are Race and Freestyle (Jam and Showoff; round LM: was Trick); no
// level gate, no "ranked" tags (every match of 2+ humans is rated); "Show ranks" in Account (off: no rank rows,
// ranked summary or RP anywhere here, yours or anyone's; levels and XP still show).
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include "hubui.h"
#include "hub.h"
#include "../tracks/packs.h"
#include "../ui/ui.h"
#include "../../host/plat/hostlog.h"

namespace {

enum Section { kOverview = 0, kCourses, kRecords, kMatches, kUnlocks, kAccount, kSections };
const char* const kSectionNames[kSections] = {"Overview", "Courses", "Records", "Matches", "Titles & frames",
                                              "Account"};
enum Sort { kSortRaced = 0, kSortRank, kSortTime, kSortName, kSorts };
const char* const kSortNames[kSorts] = {"Most events", "Best rank", "Most time", "Name"};

/** The titles and frames the service gives (ssx3hub/levels.py LEVEL_TITLES, PLAY_TITLES, FRAMES; RANKED.md 5.5). */
struct Named {
    const char* id;
    const char* name;
    int level;                  ///< the level that earns it (0: earned by play)
    const char* earn;           ///< what earns it (a play title's)
};
const Named kTitles[] = {
    {"fresh-tracks", "Fresh Tracks", 1, 0},   {"rookie", "Rookie", 5, 0},
    {"regular", "Regular", 10, 0},            {"shredder", "Shredder", 20, 0},
    {"local", "Local", 30, 0},                {"ripper", "Ripper", 40, 0},
    {"big-mountain", "Big Mountain", 50, 0},  {"legend", "Legend", 75, 0},
    {"summit", "Summit", 100, 0},             {"century", "Century", 0, "100 finished events"},
    {"thousand-club", "Thousand Club", 0, "1,000 finished events"},
    {"podium-regular", "Podium Regular", 0, "50 podiums"},
    {"freerider", "Freerider", 0, "10 h of Free Ride with others"},
    {"mountain-guide", "Mountain Guide", 0, "A run on every SSX 3 board"},
    {"collector", "Collector", 0, "A run on every Track Packs board you have"},
    {"peak-to-peak", "Peak to Peak", 0, "The All Peak Race finished"},
    {"record-holder", "Record Holder", 0, "A #1 on a board of 5 riders or more"},
    {"showoff", "Showoff", 0, "25 Showoff wins"},    {"jam-session", "Jam Session", 0, "50 Jams"},
    {"heat-seeker", "Heat Seeker", 0, "Every heat of a 3-heat match won"},
    {"alpha-tester", "Alpha Tester", 0, "Played in the alpha season"},
};
const int kNumTitles = sizeof kTitles / sizeof kTitles[0];
const Named kFrames[] = {
    {"plain", "Plain", 1, 0},      {"powder", "Powder", 10, 0},      {"ice", "Ice", 20, 0},
    {"glacier", "Glacier", 30, 0}, {"aurora", "Aurora", 40, 0},      {"summit", "Summit", 50, 0},
    {"storm", "Storm", 60, 0},     {"avalanche", "Avalanche", 70, 0}, {"cornice", "Cornice", 80, 0},
    {"couloir", "Couloir", 90, 0}, {"peak", "Peak", 100, 0},
};
const int kNumFrames = sizeof kFrames / sizeof kFrames[0];
const Named* Find(const Named* list, int n, const char* id)
{
    for (int i = 0; id && i < n; i++)
        if (!strcmp(list[i].id, id))
            return &list[i];
    return 0;
}

/** The view's memory: the tab's and the sheet's apart. */
struct View {
    int section;
    int sort;
    int firstRow;               ///< the list's first row in view (Courses, Matches, Titles & frames)
    int detail;                 ///< Matches: the match whose detail is open (-1: the list)
    char name[kPcHubNameMax];   ///< the sheet's rider ("": yours)
    bool open;                  ///< the sheet is up
    char logged[200];           ///< the state last logged
    int action;                 ///< the tab: what the host screen does (PcHubProfileAction)
};
View gTab = {kOverview, kSortRaced, 0, -1, "", false, "", 0};
View gSheet = {kOverview, kSortRaced, 0, -1, "", false, "", 0};

void LogState(View& v, const char* line)
{
    if (!strcmp(line, v.logged))
        return;
    snprintf(v.logged, sizeof v.logged, "%s", line);
    HostLog("hub", "ui: profile: %s", line);
}

/** A rank label's own part: "Placed: Gold II" is Gold II's. */
const char* RankPart(const char* label)
{
    return label && !strncmp(label, "Placed: ", 8) ? label + 8 : label;
}

/** A tier's colour (the chip's edge; without the art its fill) by its label's first word. */
unsigned int TierColour(const char* label)
{
    label = RankPart(label);
    if (!label || !label[0] || !strncmp(label, "Placement", 9) || !strncmp(label, "No-show", 7))
        return 0x60FFFFFFu;
    if (!strncmp(label, "Bronze", 6))
        return 0xFF3A6EB0u;
    if (!strncmp(label, "Silver", 6))
        return 0xFFB0A8A0u;
    if (!strncmp(label, "Gold", 4))
        return 0xFF2A9CD8u;
    if (!strncmp(label, "Platinum", 8))
        return 0xFFA8A048u;
    if (!strncmp(label, "Diamond", 7))
        return 0xFFE08850u;
    return kPcUiOrange;         // Champion
}

/**
 * Round R5A: a rank label's badge (pc/ui PcUiArt): "Gold II" badge-gold-2, "Champion" / "Champion #2" badge-champion,
 * "Placed: Gold II" its rank's, "Placement 3/5" badge-unranked; 0 for none ("No-show", "": a change alone).
 */
const char* BadgeOf(const char* label, char* buf, int size)
{
    static const char* const kTierWords[] = {"Bronze", "Silver", "Gold", "Platinum", "Diamond"};
    static const char* const kTierIds[] = {"bronze", "silver", "gold", "platinum", "diamond"};
    label = RankPart(label);
    if (!label || !label[0] || !strncmp(label, "No-show", 7))
        return 0;
    if (!strncmp(label, "Placement", 9))
        return "badge-unranked";
    if (!strncmp(label, "Champion", 8))
        return "badge-champion";
    for (int i = 0; i < 5; i++) {
        size_t n = strlen(kTierWords[i]);
        if (strncmp(label, kTierWords[i], n) || (label[n] && label[n] != ' '))
            continue;
        const char* d = label[n] ? label + n + 1 : "";
        // (round LM: the numeral is the badge's: III three pips, the tier's best; a tier alone reads as its first)
        int division = !strncmp(d, "III", 3) ? 3 : !strncmp(d, "II", 2) ? 2 : 1;
        snprintf(buf, size, "badge-%s-%d", kTierIds[i], division);
        return buf;
    }
    return 0;
}

/** Round R5A: the rank chip's badge (its atlas rect in @p uv) when @p label has one and the art is there. */
bool ChipBadge(const char* label, float uv[4])
{
    char b[32];
    const char* badge = BadgeOf(label, b, sizeof b);
    return badge && PcUiArt(badge, 30.0f, uv);
}

/** m:ss on the game's clock or points (PcHubRecordValue). */
const char* Value(int value, bool time, char* buf, int size)
{
    return PcHubRecordValue(value, time, buf, size);
}

/** "1st", "2nd" ... */
const char* Ordinal(int n, char* buf, int size)
{
    const char* s = (n % 100 >= 11 && n % 100 <= 13) ? "th" : n % 10 == 1 ? "st" : n % 10 == 2 ? "nd"
                    : n % 10 == 3 ? "rd" : "th";
    snprintf(buf, size, "%d%s", n, s);
    return buf;
}

/** An event's word as the player reads it. */
const char* EventWord(const char* e)
{
    static const struct {
        const char* word;
        const char* name;
    } kEvents[] = {{"race", "Race"},           {"slopestyle", "Slopestyle"}, {"bigair", "Big Air"},
                   {"superpipe", "Super Pipe"}, {"freeride", "Free Ride"},   {"bcjam", "Backcountry"},
                   {"peakrace", "Peak Race"},   {"marathon", "Marathon"}};
    for (unsigned i = 0; i < sizeof kEvents / sizeof kEvents[0]; i++)
        if (!strcmp(e, kEvents[i].word))
            return kEvents[i].name;
    return e;
}

/**
 * Round MF (fork issue #104): a recent match's event with its course type and mode, as the other screens say it
 * ("Backcountry  -  Jam", "Big Air  -  Showoff", "Marathon  -  Race", "Race": PcHubEventLabel). The profile's rows
 * carry no location: the backcountry's race reads "Race". @return buf
 */
const char* MatchLabel(const PcHubProfileMatch& m, char* buf, int size)
{
    int e = -1;
    for (int i = 0; i < kPcHubEventCount && e < 0; i++)
        e = !strcmp(m.event, PcHubEventKey(i)) ? i : -1;
    if (e < 0) {
        snprintf(buf, size, "%s", EventWord(m.event));
        return buf;
    }
    return PcHubEventLabel(e, !strcmp(m.format, "showoff") ? kPcHubFormatShowoff : kPcHubFormatJam, 0, buf, size);
}

/** The rank's small line: the peak, Champion's gate, a small ladder; the matches and wins if @p matches. */
void RankNote(const PcHubProfile& p, int ladder, char* out, int size, bool matches)
{
    const PcHubRank& r = p.ranks[ladder];
    out[0] = 0;
    int k = 0;
    if (r.gateOf > 0)
        k += snprintf(out + k, size - k, "Champion at %d opponents, %d so far", r.gateOf, r.gateOpponents);
    else if (r.peak[0] && strcmp(r.peak, r.label) != 0)
        k += snprintf(out + k, size - k, "Peak %s", r.peak);
    if (r.state == kPcHubRankRanked && p.seasonRiders[ladder] > 0 && p.seasonRiders[ladder] < 10 && k < size)
        k += snprintf(out + k, size - k, "%sranks among %d riders", k ? "  -  " : "", p.seasonRiders[ladder]);
    if (matches && r.state == kPcHubRankRanked && r.matches > 0 && k < size - 1)
        snprintf(out + k, size - k, "%s%d matches, %d wins", k ? "  -  " : "", r.matches, r.wins);
}

/** One ladder's rank row at (@p x, @p y), @p w wide: caption, badge, bar, RP; the note under it. */
void RankRow(const PcHubProfile& p, int ladder, float x, float y, float w, float in)
{
    const PcHubRank& r = p.ranks[ladder];
    PcUiText(x, y + 6.0f, 20.0f, PcUiAlpha(kPcUiSmall, in), ladder == kPcHubLadderFreestyle ? "FREESTYLE" : "RACE",
             kPcUiBold);
    float bx = x + PcUiTextWidth(20.0f, "FREESTYLE") + 24.0f, cy = y + 18.0f;     // (R3b: the caption's own width)
    char text[64], note[128];
    if (r.state == kPcHubRankRanked && r.label[0]) {
        if (r.championPlace > 0)
            snprintf(text, sizeof text, "Champion #%d", r.championPlace);
        else
            snprintf(text, sizeof text, "%s", r.label);
        char bid[32];
        const char* badge = BadgeOf(r.label, bid, sizeof bid);
        float uv[4], bw;
        if (badge && PcUiArt(badge, 40.0f, uv)) {   // round R5A: the badge (our art), then the rank in words
            PcUiRect bi = {bx - 4.0f, cy - 20.0f, 40.0f, 40.0f};
            PcUiImage(bi, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
            // (round R5B: no drop shadow on the panel: its fixed offset read as a ghost line under the rank)
            PcUiText(bx + 42.0f, cy - 12.0f, 22.0f, PcUiAlpha(kPcUiWhite, in), text, kPcUiBold);
            bw = 42.0f + PcUiTextWidth(22.0f, text);
        } else {
            bw = PcUiTextWidth(22.0f, text) + 24.0f;
            PcUiRect b = {bx, cy - 16.0f, bw, 32.0f};
            PcUiBox(b, PcUiAlpha(TierColour(r.label), in), PcUiAlpha(TierColour(r.label), in), false, 5.0f,
                    PcUiAlpha(0x60FFFFFFu, in), 1.5f);
            PcUiText(bx + 12.0f, cy - 12.0f, 22.0f, PcUiAlpha(kPcUiWhite, in), text, kPcUiBold | kPcUiShadow);
        }
        float barX = bx + bw + 16.0f, barW = w - (barX - x) - 110.0f;
        barW = barW > 200.0f ? 200.0f : barW;
        if (barW > 40.0f && r.championPlace <= 0) {
            PcUiRect track = {barX, cy - 4.0f, barW, 8.0f};
            float q = r.inDivision < 0 ? 0.0f : r.inDivision > 100 ? 1.0f : r.inDivision / 100.0f;
            PcUiRect fill = {barX, cy - 4.0f, barW * q, 8.0f};
            PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 4.0f, 0, 0.0f);
            if (q > 0.0f)
                PcUiBox(fill, PcUiAlpha(kPcUiLime, in), PcUiAlpha(kPcUiLime, in), false, 4.0f, 0, 0.0f);
            snprintf(text, sizeof text, "%d / 100", r.inDivision < 0 ? 0 : r.inDivision > 100 ? 100 : r.inDivision);
            PcUiText(barX + barW + 12.0f, cy - 11.0f, 20.0f, PcUiAlpha(kPcUiInk, in), text, 0);
        } else {
            snprintf(text, sizeof text, "%d RP", r.rp);
            PcUiText(bx + bw + 16.0f, cy - 11.0f, 20.0f, PcUiAlpha(kPcUiInk, in), text, 0);
        }
    } else {
        // (round URC: no level gate: an older hub's locked reads as unranked)
        if (r.state == kPcHubRankPlacement || (r.of > 0 && r.state != kPcHubRankLocked))
            snprintf(text, sizeof text, "Placement %d / %d", r.played, r.of);
        else if (r.state == kPcHubRankUnranked || r.state == kPcHubRankLocked)
            snprintf(text, sizeof text, "Unranked this season");
        else
            snprintf(text, sizeof text, "-");
        PcUiText(bx, cy - 13.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), text, kPcUiBold);
    }
    RankNote(p, ladder, note, sizeof note, true);
    float room = w - (bx - x) - 8.0f;   // round R3b: too long for the row (Champion's gate): the Overview has them
    if (PcUiTextWidth(17.0f, note) > room)
        RankNote(p, ladder, note, sizeof note, false);
    float ns = 17.0f;
    while (ns > 14.0f && PcUiTextWidth(ns, note) > room)
        ns -= 1.0f;
    if (note[0])
        PcUiText(bx, y + 40.0f, ns, PcUiAlpha(kPcUiMuted, in), note, 0);
}

/** The header in @p r: the hexagon, the name, the title, the XP bar (yours), the ranks (right). */
void Header(const PcHubProfile& p, const PcUiRect& r, bool own, float in)
{
    PcUiPanel(r, in);
    unsigned int bl, br;                // round R5A: the banner's colours, a stripe along the top (RANKED.md 5.5)
    PcUiArtBanner(p.banner, &bl, &br);
    PcUiRect stripe = {r.x + 2.0f, r.y + 2.0f, r.w - 26.0f, 6.0f};
    PcUiBox(stripe, PcUiAlpha(bl, in), PcUiAlpha(br, in), false, 0.0f, 0, 0.0f);
    float hx = r.x + 74.0f, hy = r.y + 0.5f * r.h;
    PcHubUiLevelFrame(hx, hy, 46.0f, p.level, p.frame, in);
    float x = r.x + 140.0f, y = r.y + 20.0f;
    bool ranks = PcHubShowRanks();      // round URC: Show ranks off: no ranks, the left side has the width
    float rankW = !ranks ? 0.0f : r.w * 0.5f > 640.0f ? 640.0f : r.w * 0.5f;
    float leftW = r.w - rankW - 140.0f - 30.0f;
    float nw = PcUiText(x, y, 40.0f, PcUiAlpha(kPcUiWhite, in), p.name, kPcUiBold);
    if (p.title[0] && nw + 16.0f + PcUiTextWidth(24.0f, p.title) < leftW)
        PcUiText(x + nw + 16.0f, y + 12.0f, 24.0f, PcUiAlpha(kPcUiAmber, in), p.title, 0);
    y += 56.0f;
    char line[96];
    snprintf(line, sizeof line, "Level %d", p.level > 0 ? p.level : 1);
    float lw = PcUiText(x, y, 24.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiBold);
    if (own && p.levelXp > 0) {
        snprintf(line, sizeof line, "%d / %d XP", p.intoLevel, p.levelXp);
        float bw = leftW - lw - 18.0f - 12.0f - PcUiTextWidth(20.0f, line) - 10.0f;    // (R3b: the text's width)
        bw = bw > 260.0f ? 260.0f : bw;
        if (bw > 60.0f) {
            PcUiRect track = {x + lw + 18.0f, y + 9.0f, bw, 10.0f};
            float q = (float)p.intoLevel / p.levelXp;
            q = q < 0.0f ? 0.0f : q > 1.0f ? 1.0f : q;
            PcUiRect fill = {track.x, track.y, bw * q, 10.0f};
            PcUiBox(track, PcUiAlpha(0x33FFFFFFu, in), PcUiAlpha(0x33FFFFFFu, in), false, 5.0f, 0, 0.0f);
            if (q > 0.0f)
                PcUiBox(fill, PcUiAlpha(kPcUiOrange, in), PcUiAlpha(kPcUiAmber, in), false, 5.0f, 0, 0.0f);
            PcUiText(track.x + bw + 12.0f, y + 2.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
        }
    } else if (!own) {
        const Named* f = Find(kFrames, kNumFrames, p.frame);
        if (f && strcmp(f->id, "plain") != 0) {
            snprintf(line, sizeof line, "%s frame", f->name);
            PcUiText(x + lw + 16.0f, y + 2.0f, 20.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
        }
    }
    y += 36.0f;
    int k = 0;
    line[0] = 0;
    if (p.mainCharacter >= 0 && p.mainCharacter < kPcHubCharacters)
        k += snprintf(line + k, sizeof line - k, "Main rider %s", PcHubCharacterName(p.mainCharacter));
    if (own && p.nextLevel > 0 && k < (int)sizeof line)
        k += snprintf(line + k, sizeof line - k, "%sNext: %s at level %d", k ? "  -  " : "", p.nextUnlock,
                      p.nextLevel);
    else if (p.memberSince[0] && k < (int)sizeof line)
        snprintf(line + k, sizeof line - k, "%sSince %s", k ? "  -  " : "", p.memberSince);
    if (line[0] && PcUiTextWidth(19.0f, line) < leftW)
        PcUiText(x, y, 19.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
    // the ranks, right
    if (!ranks)
        return;
    float rx = r.x + r.w - rankW - 10.0f;
    PcUiRect sep = {rx - 18.0f, r.y + 16.0f, 2.0f, r.h - 32.0f};
    PcUiBox(sep, PcUiAlpha(0x30FFFFFFu, in), PcUiAlpha(0x30FFFFFFu, in), false, 0.0f, 0, 0.0f);
    if (!p.ranksKnown) {
        PcUiText(rx, r.y + 0.5f * r.h - 12.0f, 22.0f, PcUiAlpha(kPcUiMuted, in), "No ranks to show", 0);
        return;
    }
    RankRow(p, kPcHubLadderRace, rx, r.y + 14.0f, rankW, in);
    RankRow(p, kPcHubLadderFreestyle, rx, r.y + 14.0f + 0.5f * (r.h - 20.0f), rankW, in);
}

/** A message in the middle of @p r (the private, empty, loading and error states). */
void Message(const PcUiRect& r, const char* title, unsigned int colour, const char* body, float in)
{
    float y = r.y + 0.5f * r.h - 60.0f;
    PcUiText(r.x + 0.5f * r.w, y, 28.0f, PcUiAlpha(colour, in), title, kPcUiAlignCentre | kPcUiBold);
    if (body && body[0])
        PcUiTextWrap(r.x + 0.5f * r.w, y + 46.0f, r.w - 120.0f, 22.0f, PcUiAlpha(kPcUiMuted, in), body,
                     kPcUiAlignCentre);
}

void Private(const PcHubProfile& p, const PcUiRect& r, float in)
{
    char t[64];
    snprintf(t, sizeof t, "%s keeps their stats private", p.name);
    Message(r, t, kPcUiInk, PcHubShowRanks() ? "Ranks and top records still show." : "Top records still show.", in);
}

/** A stat tile: the number over its caption. */
void Stat(float x, float y, float w, const char* value, const char* caption, float in)
{
    PcUiRect b = {x, y, w, 92.0f};
    PcUiBox(b, PcUiAlpha(0x14FFFFFFu, in), PcUiAlpha(0x08FFFFFFu, in), true, -14.0f, 0, 0.0f);
    PcUiText(x + 18.0f, y + 12.0f, 36.0f, PcUiAlpha(kPcUiWhite, in), value, kPcUiBold);
    PcUiText(x + 18.0f, y + 58.0f, 19.0f, PcUiAlpha(kPcUiMuted, in), caption, 0);
}

void Overview(const PcHubProfile& p, const PcUiRect& r, float in)
{
    float x = r.x + 26.0f, w = r.w - 52.0f, y = r.y + 22.0f;
    char v[32], line[128];
    if (p.statsKnown) {
        float tw = (w - 3.0f * 14.0f) / 4.0f;
        snprintf(v, sizeof v, "%d", p.races), Stat(x, y, tw, v, "Events", in);
        snprintf(v, sizeof v, "%d", p.wins), Stat(x + (tw + 14.0f), y, tw, v, "Wins", in);
        snprintf(v, sizeof v, "%d", p.podiums), Stat(x + 2.0f * (tw + 14.0f), y, tw, v, "Podiums", in);
        snprintf(v, sizeof v, "%d", p.finished), Stat(x + 3.0f * (tw + 14.0f), y, tw, v, "Finished", in);
        y += 106.0f;
        snprintf(v, sizeof v, "%d.%d h", p.rideMinutes / 60, p.rideMinutes % 60 / 6), Stat(x, y, tw, v, "Riding", in);
        snprintf(v, sizeof v, "%d.%d h", p.freeRideMinutes / 60, p.freeRideMinutes % 60 / 6);
        Stat(x + (tw + 14.0f), y, tw, v, "Free Ride", in);
        snprintf(v, sizeof v, "%d", p.courses), Stat(x + 2.0f * (tw + 14.0f), y, tw, v, "Courses", in);
        snprintf(v, sizeof v, "%d", p.heats), Stat(x + 3.0f * (tw + 14.0f), y, tw, v, "Heats", in);
        y += 118.0f;
        if (p.favourite[0]) {
            snprintf(line, sizeof line, "Favourite: %s", p.favourite);
            PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiInk, in), line, 0);
            y += 36.0f;
        }
    } else {
        PcUiRect m = {r.x, r.y, r.w, 230.0f};
        Private(p, m, in);
        y += 240.0f;
    }
    if (!PcHubShowRanks())              // round URC: Show ranks off: no ranks
        return;
    PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiSmall, in), "RANKS THIS SEASON", kPcUiBold);
    if (p.season[0])
        PcHubUiBadge(x + PcUiTextWidth(20.0f, "RANKS THIS SEASON") + 14.0f, y + 11.0f, p.season, 0x40FFFFFFu,
                     kPcUiInk, in);
    y += 34.0f;
    for (int l = 0; l < kPcHubLadders && p.ranksKnown; l++) {
        const PcHubRank& k = p.ranks[l];
        if (k.state == kPcHubRankRanked)
            snprintf(line, sizeof line, "%s: %s, %d matches, %d wins%s%s", PcHubLadderName(l), k.label,
                     k.matches, k.wins, k.peak[0] ? ", peak " : "", k.peak);
        else if (k.state == kPcHubRankPlacement)
            snprintf(line, sizeof line, "%s: placement %d of %d matches", PcHubLadderName(l), k.played, k.of);
        else
            snprintf(line, sizeof line, "%s: no rated match yet", PcHubLadderName(l));
        PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiInk, in), line, 0);
        y += 32.0f;
    }
}

/** A list's rows: ids @p prefix0.., @p n rows of @p rowH in @p r from v.firstRow; the focus scrolls it. */
int Visible(const PcUiRect& r, float top, float rowH)
{
    int n = (int)((r.h - (top - r.y) - 12.0f) / rowH);
    return n < 1 ? 1 : n;
}

/** The courses in order @p sort (indexes into p.courseList). */
int CourseOrder(const PcHubProfile& p, int sort, int* idx)
{
    int n = p.courseCount;
    for (int i = 0; i < n; i++)
        idx[i] = i;
    for (int i = 1; i < n; i++) {           // (24 at most: an insertion sort)
        int k = idx[i], j = i - 1;
        for (; j >= 0; j--) {
            const PcHubProfileCourse& a = p.courseList[idx[j]];
            const PcHubProfileCourse& b = p.courseList[k];
            bool after = sort == kSortRaced ? a.races < b.races
                         : sort == kSortTime ? a.minutes < b.minutes
                         : sort == kSortName ? strcasecmp(a.title, b.title) > 0
                         : (a.bestRank <= 0 ? 1 << 20 : a.bestRank) > (b.bestRank <= 0 ? 1 << 20 : b.bestRank);
            if (!after)
                break;
            idx[j + 1] = idx[j];
        }
        idx[j + 1] = k;
    }
    return n;
}

void Courses(View& v, const PcHubProfile& p, const PcUiRect& r, float in)
{
    if (!p.statsKnown) {
        Private(p, r, in);
        return;
    }
    float x = r.x + 22.0f, w = r.w - 44.0f, y = r.y + 18.0f;
    char line[96], val[24];
    snprintf(line, sizeof line, "%d course%s", p.courseCount, p.courseCount == 1 ? "" : "s");
    PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiBold);
    snprintf(line, sizeof line, "Order: %s", kSortNames[v.sort]);
    PcUiText(x + w, y, 20.0f, PcUiAlpha(kPcUiMuted, in), line, kPcUiAlignRight);
    y += 40.0f;
    if (!p.courseCount) {
        PcUiRect m = {r.x, y, r.w, r.h - (y - r.y)};
        Message(m, "No courses yet", kPcUiInk, "A course shows here after its first event.", in);
        return;
    }
    int idx[kPcHubProfileCourses];
    int n = CourseOrder(p, v.sort, idx);
    const float rowH = 58.0f;
    int vis = Visible(r, y, rowH);
    if (v.firstRow > n - vis)
        v.firstRow = n - vis > 0 ? n - vis : 0;
    for (int i = v.firstRow; i < n && i < v.firstRow + vis; i++) {
        const PcHubProfileCourse& c = p.courseList[idx[i]];
        char id[8];
        snprintf(id, sizeof id, "pc%d", i);
        PcUiRect row = {x - 8.0f, y, w + 16.0f, rowH - 6.0f};
        PcUiItemState st = PcUiItem(id, row, 0, "Square changes the order.");
        if (st.focused) {           // the focus scrolls the list
            if (i == v.firstRow && i > 0)
                v.firstRow--;
            else if (i == v.firstRow + vis - 1 && i < n - 1)
                v.firstRow++;
        }
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        float uv[4];
        PcUiRect pic = {row.x + 8.0f, row.y + 5.0f, 84.0f, 42.0f};
        if (c.pack < 0 && PcHubUiCoursePicture(c.location, 0, uv))
            PcUiImage(pic, uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        else
            PcUiBox(pic, PcUiAlpha(0x20FFFFFFu, in), PcUiAlpha(0x20FFFFFFu, in), false, 4.0f, 0, 0.0f);
        float tx = row.x + 108.0f;
        float tw = PcUiText(tx, row.y + 4.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), c.title, kPcUiBold);
        PcUiText(tx + tw + 12.0f, row.y + 8.0f, 18.0f, PcUiAlpha(kPcUiMuted, in), EventWord(c.event), 0);
        snprintf(line, sizeof line, "%d event%s  -  %d win%s  -  %d min", c.races, c.races == 1 ? "" : "s", c.wins,
                 c.wins == 1 ? "" : "s", c.minutes);
        PcUiText(tx, row.y + 30.0f, 18.0f, PcUiAlpha(kPcUiSoft, in), line, 0);
        if (c.best >= 0) {
            PcUiText(row.x + row.w - 12.0f, row.y + 4.0f, 23.0f, PcUiAlpha(kPcUiWhite, in),
                     Value(c.best, c.bestTime, val, sizeof val), kPcUiAlignRight | kPcUiBold);
            snprintf(line, sizeof line, "#%d of %d", c.bestRank, c.bestEntries);
            PcUiText(row.x + row.w - 12.0f, row.y + 30.0f, 18.0f,
                     PcUiAlpha(c.bestRank > 0 && c.bestRank <= 3 ? 0xFF3CC8F5u : kPcUiMuted, in), line,
                     kPcUiAlignRight);
        }
        y += rowH;
    }
}

void Records(const PcHubProfile& p, const PcUiRect& r, float in)
{
    if (p.recordCount)                  // round R3b: the boards' names come from the index (read once a minute)
        PcHubRecordsFetch(kPcHubReadBoards, 0, false);
    float x = r.x + 22.0f, w = r.w - 44.0f, y = r.y + 18.0f;
    char line[96], val[24];
    snprintf(line, sizeof line, "Top records  -  %d board%s in all", p.recordsTotal, p.recordsTotal == 1 ? "" : "s");
    PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiInk, in), line, kPcUiBold);
    y += 44.0f;
    if (!p.recordCount) {
        PcUiRect m = {r.x, y, r.w, r.h - (y - r.y)};
        Message(m, "No records yet", kPcUiInk, "A finished run on a leaderboard shows here.", in);
        return;
    }
    for (int i = 0; i < p.recordCount; i++) {
        const PcHubProfileRecord& rec = p.records[i];
        const PcHubBoardInfo* info = PcHubBoardInfoOf(rec.board);
        PcUiRect row = {x - 8.0f, y, w + 16.0f, 50.0f};
        PcUiBox(row, PcUiAlpha(0x10FFFFFFu, in), PcUiAlpha(0x10FFFFFFu, in), false, -12.0f, 0, 0.0f);
        snprintf(line, sizeof line, "#%d", rec.rank);
        PcUiText(row.x + 40.0f, row.y + 11.0f, 26.0f, PcUiAlpha(rec.rank <= 3 ? 0xFF3CC8F5u : kPcUiWhite, in), line,
                 kPcUiAlignCentre | kPcUiBold);
        PcUiText(row.x + 90.0f, row.y + 13.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), info ? info->name : rec.board,
                 kPcUiBold);
        snprintf(line, sizeof line, "of %d", rec.entries);
        float vw = PcUiText(row.x + row.w - 14.0f, row.y + 13.0f, 23.0f, PcUiAlpha(kPcUiWhite, in),
                            Value(rec.value, rec.time, val, sizeof val), kPcUiAlignRight | kPcUiBold);
        PcUiText(row.x + row.w - 14.0f - vw - 18.0f, row.y + 16.0f, 18.0f, PcUiAlpha(kPcUiMuted, in), line,
                 kPcUiAlignRight);
        y += 58.0f;
    }
}

/** An RP change chip at (@p x, @p cy) ("+20" green, "-8" red). @return its width */
float Change(float x, float cy, int change, float in)
{
    char t[16];
    snprintf(t, sizeof t, "%+d RP", change);
    return PcHubUiBadge(x, cy, t, change >= 0 ? 0xFF2E9A3Cu : 0xFF3030C0u, kPcUiWhite, in);
}

void MatchDetail(View& v, const PcHubProfile& p, const PcUiRect& r, float in)
{
    const PcHubProfileMatch& m = p.matches[v.detail];
    float x = r.x + 26.0f, y = r.y + 22.0f;
    char line[128], val[24], ord[8], label[48];
    snprintf(line, sizeof line, "%s  -  %s", m.title, MatchLabel(m, label, sizeof label));
    PcUiText(x, y, 28.0f, PcUiAlpha(kPcUiWhite, in), line, kPcUiBold);
    y += 42.0f;
    bool ranks = PcHubShowRanks();      // round URC: the rating it counted toward; no RP with Show ranks off
    snprintf(line, sizeof line, "%s%s%s  -  %d human%s, %d riders", m.at, m.ranked && ranks ? "  -  rated: " : "",
             m.ranked && ranks ? PcHubLadderName(m.ladder) : "", m.humans, m.humans == 1 ? "" : "s", m.riders);
    PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiMuted, in), line, 0);
    y += 46.0f;
    if (m.place > 0)
        snprintf(line, sizeof line, "%s place", Ordinal(m.place, ord, sizeof ord));
    else
        snprintf(line, sizeof line, "No place");
    float pw = PcUiText(x, y, 34.0f, PcUiAlpha(kPcUiWhite, in), line, kPcUiBold);
    if (m.value >= 0)
        PcUiText(x + pw + 24.0f, y + 6.0f, 26.0f, PcUiAlpha(kPcUiInk, in), Value(m.value, m.time, val, sizeof val), 0);
    y += 60.0f;
    if (m.rpChange != kPcHubNoChange && ranks) {
        float cw = Change(x, y + 14.0f, m.rpChange, in);
        if (m.rpPlace != kPcHubNoChange) {
            snprintf(line, sizeof line, "Place %+d, catch-up %+d: where you finished, and how far your RP is from your "
                     "skill.", m.rpPlace, m.rpCatchUp != kPcHubNoChange ? m.rpCatchUp : 0);     // (round URC: words)
            PcUiTextWrap(x + cw + 16.0f, y + 2.0f, r.w - 52.0f - cw - 16.0f, 20.0f, PcUiAlpha(kPcUiSoft, in), line, 0);
        }
        y += 60.0f;
    } else if (m.ranked && ranks) {
        PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiSoft, in), "A placement match: no RP change yet.", 0);
        y += 44.0f;
    }
    if (m.xp >= 0) {
        snprintf(line, sizeof line, "+%d XP", m.xp);
        PcUiText(x, y, 26.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiBold);
    }
}

void Matches(View& v, const PcHubProfile& p, const PcUiRect& r, float in)
{
    if (!p.statsKnown) {
        Private(p, r, in);
        return;
    }
    if (v.detail >= 0 && v.detail < p.matchCount) {
        MatchDetail(v, p, r, in);
        return;
    }
    v.detail = -1;
    float x = r.x + 22.0f, w = r.w - 44.0f, y = r.y + 18.0f;
    char line[128], val[24], ord[8];
    PcUiText(x, y, 22.0f, PcUiAlpha(kPcUiInk, in), "The last ten matches", kPcUiBold);
    y += 40.0f;
    if (!p.matchCount) {
        PcUiRect m = {r.x, y, r.w, r.h - (y - r.y)};
        Message(m, "No matches yet", kPcUiInk, "Play online: your matches show here.", in);
        return;
    }
    const float rowH = 58.0f;
    int vis = Visible(r, y, rowH), n = p.matchCount;
    if (v.firstRow > n - vis)
        v.firstRow = n - vis > 0 ? n - vis : 0;
    for (int i = v.firstRow; i < n && i < v.firstRow + vis; i++) {
        const PcHubProfileMatch& m = p.matches[i];
        char id[8];
        snprintf(id, sizeof id, "pm%d", i);
        PcUiRect row = {x - 8.0f, y, w + 16.0f, rowH - 6.0f};
        PcUiItemState st = PcUiItem(id, row, 0, "Select shows the match's detail.");
        if (st.focused) {
            if (i == v.firstRow && i > 0)
                v.firstRow--;
            else if (i == v.firstRow + vis - 1 && i < n - 1)
                v.firstRow++;
        }
        if (st.activated) {
            v.detail = i;
            HostLog("hub", "ui: profile: %s: match %d's detail (%s)", p.name, i, m.title);
        }
        PcUiFocusBox(row, st.focus * in, st.shine, false);
        if (m.place > 0)
            Ordinal(m.place, ord, sizeof ord);
        else
            snprintf(ord, sizeof ord, "-");
        PcUiText(row.x + 44.0f, row.y + 10.0f, 28.0f, PcUiAlpha(m.place == 1 ? 0xFF3CC8F5u : kPcUiWhite, in), ord,
                 kPcUiAlignCentre | kPcUiBold);
        float tx = row.x + 96.0f;
        PcUiText(tx, row.y + 4.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), m.title, kPcUiBold);   // (URC: no RANKED tag)
        char label[48];                 // (round MF: the course type and the mode)
        snprintf(line, sizeof line, "%s  -  %s", MatchLabel(m, label, sizeof label), m.at);
        PcUiText(tx, row.y + 30.0f, 18.0f, PcUiAlpha(kPcUiSoft, in), line, 0);
        float rx = row.x + row.w - 12.0f;
        if (m.xp >= 0) {
            snprintf(line, sizeof line, "+%d XP", m.xp);
            rx -= PcUiText(rx, row.y + 8.0f, 22.0f, PcUiAlpha(kPcUiLime, in), line, kPcUiAlignRight | kPcUiBold)
                  + 16.0f;
        }
        if (m.rpChange != kPcHubNoChange && PcHubShowRanks()) {
            char t[16];
            snprintf(t, sizeof t, "%+d RP", m.rpChange);
            float cw = PcUiTextWidth(16.0f, t) + 18.0f;
            Change(rx - cw, row.y + 20.0f, m.rpChange, in);
            rx -= cw + 16.0f;
        }
        if (m.value >= 0)
            PcUiText(rx, row.y + 8.0f, 22.0f, PcUiAlpha(kPcUiInk, in), Value(m.value, m.time, val, sizeof val),
                     kPcUiAlignRight);
        y += rowH;
    }
}

bool Owned(const PcHubProfile& p, bool title, const char* id)
{
    int n = title ? p.titleCount : p.frameCount;
    for (int i = 0; i < n; i++)
        if (!strcmp(title ? p.titles[i] : p.frames[i], id))
            return true;
    return !title && !strcmp(id, "plain");
}

/** One column of Titles & frames: owned ones selectable, locked ones with what earns them. */
void Column(View& v, const PcHubProfile& p, bool title, float x, float y, float w, float bottom, float in)
{
    const Named* list = title ? kTitles : kFrames;
    int n = title ? kNumTitles : kNumFrames;
    PcUiText(x, y, 20.0f, PcUiAlpha(kPcUiSmall, in), title ? "TITLES" : "FRAMES", kPcUiBold);
    y += 34.0f;
    const char* chosen = title ? p.prefTitle : p.prefFrame;
    int shown = 0;
    const float rowH = 46.0f;
    int vis = (int)((bottom - y) / rowH);
    int first = title ? v.firstRow : 0;     // (the titles scroll; eleven frames fit)
    if (first > n - vis)
        first = n - vis > 0 ? n - vis : 0;
    if (title)
        v.firstRow = first;
    for (int i = first; i < n && shown < vis; i++, shown++) {
        const Named& e = list[i];
        bool own = Owned(p, title, e.id);
        bool on = chosen[0] ? !strcmp(chosen, e.id) : title ? !strcmp(p.title, e.name) : !strcmp(p.frame, e.id);
        char id[8];
        snprintf(id, sizeof id, "%c%d", title ? 't' : 'f', i);
        PcUiRect row = {x - 8.0f, y, w + 16.0f, rowH - 6.0f};
        PcUiItemState st = PcUiItem(id, row, own ? 0 : kPcUiDisabled, own ? "Select shows it on your profile."
                                    : "Not earned yet.");
        if (st.focused && title) {
            if (i == first && i > 0)
                v.firstRow--;
            else if (shown == vis - 1 && i < n - 1)
                v.firstRow++;
        }
        float a = in * (own ? 1.0f : 0.5f);
        PcUiFocusBox(row, st.focus * in, st.shine, !own);
        if (!title)
            PcHubUiLevelFrame(row.x + 24.0f, row.y + 20.0f, 15.0f, 0, e.id, a);
        PcUiText(row.x + (title ? 14.0f : 50.0f), row.y + 8.0f, 22.0f, PcUiAlpha(kPcUiWhite, a), e.name, kPcUiBold);
        char earn[48];
        if (e.level > 0)
            snprintf(earn, sizeof earn, "Level %d", e.level);
        else
            snprintf(earn, sizeof earn, "%s", e.earn);
        if (on)
            PcHubUiBadge(row.x + row.w - 12.0f - PcUiTextWidth(16.0f, "SHOWN") - 18.0f, row.y + 20.0f, "SHOWN",
                         kPcUiOrange, kPcUiWhite, in);
        else if (!own)
            PcUiText(row.x + row.w - 12.0f, row.y + 11.0f, 17.0f, PcUiAlpha(kPcUiMuted, in), earn, kPcUiAlignRight);
        if (st.activated && own && !on) {
            PcHubProfileSetPrefs(-1, title ? e.id : 0, title ? 0 : e.id);
            PcHubToastNow(title ? "Title shown on your profile" : "Frame shown on your profile", kPcUiToneInfo);
        }
        y += rowH;
    }
}

void Titles(View& v, const PcHubProfile& p, const PcUiRect& r, float in)
{
    float x = r.x + 26.0f, w = 0.5f * (r.w - 52.0f) - 18.0f;
    Column(v, p, true, x, r.y + 18.0f, w, r.y + r.h - 10.0f, in);
    Column(v, p, false, x + w + 36.0f, r.y + 18.0f, w, r.y + r.h - 10.0f, in);
}

void Account(View& v, const PcHubProfile* p, const PcUiRect& r, float in)
{
    const PcHubMe& me = PcHubGetMe();
    const PcHubAuth& auth = PcHubGetAuth();
    bool canOut = auth.state == kPcHubAuthSignedIn && !auth.dev;
    bool hidden = p && p->prefHidden, ranks = PcHubShowRanks();
    // round URC (RANKED.md 19.4): Show ranks, this PC's (the hub keeps no such pref), after Hide my stats
    const char* labels[6] = {"Rider name", "Account", "Region", "Hide my stats", "Show ranks", "Sign out"};
    const char* values[6] = {me.known ? me.name : "-",
                             me.known && me.account[0] ? me.account
                             : auth.state == kPcHubAuthSignedIn ? "Signed in" : "Signing in",
                             "Auto", hidden ? "On" : "Off", ranks ? "On" : "Off", ""};
    const char* helps[6] = {"Your name on the name tags and in results. It changes once a month (later).",
                            auth.dev ? "This game signs in with a test name (the setting online_name)."
                                     : "How you sign in to SSX 3 Online. This PC keeps the sign-in for you.",
                            "Left / right. Auto picks the lowest ping (one region for now).",
                            "Left / right. On: others see your level, ranks and top records, not your matches.",
                            "Left / right. Off hides all ranks and RP, yours and others'. Levels and XP stay.",
                            canOut ? "This PC forgets your sign-in; you sign in again next time."
                                   : "A test name (online_name) has nothing to sign out of."};
    const char* ids[6] = {"pn", "pa", "pr", "ph", "pk", "ps"};
    float x = r.x + 26.0f, w = r.w - 52.0f, ry = r.y + 22.0f;
    w = w > 760.0f ? 760.0f : w;
    for (int i = 0; i < 6; i++) {
        PcUiRect row = {x, ry, w, 66.0f};
        bool flip = i == 2 || i == 3 || i == 4, dis = (i == 5 && !canOut) || (i == 3 && !p);
        PcUiItemState st = PcUiItem(ids[i], row, (flip ? kPcUiFlip : 0) | (dis ? kPcUiDisabled : 0), helps[i]);
        float a = in * (dis ? 0.45f : 1.0f);
        PcUiRect shown = {row.x + 6.0f * st.focus, row.y, row.w, row.h};
        PcUiBox(shown, PcUiAlpha(0x10FFFFFFu, a), PcUiAlpha(0x10FFFFFFu, a), false, -20.0f, 0, 0.0f);
        PcUiFocusBox(shown, st.focus * in, st.shine, dis);
        PcUiText(shown.x + 22.0f, shown.y + 20.0f, 25.0f, PcUiAlpha(kPcUiInk, a), labels[i], kPcUiBold);
        float vx = shown.x + shown.w - 22.0f;
        if (flip) {
            PcUiText(vx, shown.y + 20.0f, 25.0f, PcUiAlpha(0xCCFFFFFFu, a), ">", kPcUiAlignRight);
            vx -= 24.0f;
        }
        float vw = PcUiText(vx, shown.y + 20.0f, 25.0f, PcUiAlpha(kPcUiWhite, a), values[i],
                            kPcUiAlignRight | kPcUiBold);
        if (flip)
            PcUiText(vx - vw - 10.0f, shown.y + 20.0f, 25.0f, PcUiAlpha(0xCCFFFFFFu, a), "<", kPcUiAlignRight);
        if (i == 2 && (st.flip || st.activated)) {
            PcHubToastNow("One region for now: Auto.", kPcUiToneInfo);
        } else if (i == 3 && !dis && (st.flip || st.activated)) {
            PcHubProfileSetPrefs(hidden ? 0 : 1, 0, 0);
            PcHubToastNow(hidden ? "Your stats show to everyone" : "Your stats are private now", kPcUiToneInfo);
        } else if (i == 4 && (st.flip || st.activated)) {
            PcHubSetShowRanks(!ranks);
            PcHubToastNow(ranks ? "Ranks hidden" : "Ranks shown", kPcUiToneInfo);
        } else if (i == 0 && st.activated) {
            PcHubToastNow("Changing your name comes in a later update.", kPcUiToneInfo);
        } else if (i == 5 && st.activated) {
            v.action = kPcHubProfileSignOut;    // the hub asks first (UX1.md 2.2)
        }
        ry += 76.0f;
    }
}

/** The whole view in @p area: header, sections, content; @p own the Profile tab (yours). */
void Build(View& v, const char* name, const PcUiRect& area, bool own, float in)
{
    PcHubProfileFetch(name, false);         // asked for when it opens, then once a minute
    const PcHubReadState& st = PcHubProfileState(name);
    const PcHubProfile* p = PcHubGetProfile(name);
    bool mine = !name || !name[0];
    const float headH = 150.0f;
    PcUiRect head = {area.x, area.y, area.w, headH};
    char line[200];
    if (!p) {
        PcUiPanel(area, in);
        if (st.error && !st.busy) {
            Message(area, st.error == kPcHubLobbyNotFound ? "No such rider" : "Can't load the profile", kPcUiAmber,
                    st.text, in);
            PcUiRect b = {area.x + 0.5f * area.w - 130.0f, area.y + 0.5f * area.h + 50.0f, 260.0f, 54.0f};
            if (PcHubUiButton("pfr", b, "Try again", 0, "Asks SSX 3 Online for the profile again.", true, in).activated)
                PcHubProfileFetch(name, true);
            snprintf(line, sizeof line, "%s: error: %s", mine ? "you" : name, st.text);
        } else {
            PcUiSpinner(area.x + 0.5f * area.w, area.y + 0.5f * area.h - 30.0f, 16.0f);
            PcUiText(area.x + 0.5f * area.w, area.y + 0.5f * area.h + 4.0f, 22.0f, PcUiAlpha(kPcUiMuted, in),
                     "Loading the profile...", kPcUiAlignCentre);
            snprintf(line, sizeof line, "%s: loading", mine ? "you" : name);
        }
        LogState(v, line);
        return;
    }
    Header(*p, head, mine, in);
    int sections = own ? kSections : kUnlocks;
    float listW = area.w < 1500.0f ? 260.0f : 300.0f;
    float y = area.y + headH + 14.0f, h = area.y + area.h - y;
    PcUiRect list = {area.x, y, listW, h}, content = {area.x + listW + 14.0f, y, area.w - listW - 14.0f, h};
    PcUiPanel(list, in);
    for (int i = 0; i < sections; i++) {
        char id[8];
        snprintf(id, sizeof id, "psec%d", i);
        PcUiRect row = {list.x + 14.0f, list.y + 16.0f + i * 62.0f, list.w - 28.0f, 54.0f};
        PcUiItemState s = PcUiItem(id, row, i == v.section ? kPcUiDefault : 0, "The profile's sections.");
        if (s.focused && v.section != i) {
            v.section = i;
            v.firstRow = 0;
            v.detail = -1;
        }
        PcUiRect shown = {row.x + 6.0f * s.focus, row.y, row.w, row.h};
        if (i == v.section)
            PcUiBox(shown, PcUiAlpha(0x30226AFFu, in), PcUiAlpha(0x08226AFFu, in), false, -14.0f,
                    PcUiAlpha(kPcUiOrange, in), 2.0f);
        PcUiFocusBox(shown, s.focus * in, s.shine, false);
        PcUiText(shown.x + 20.0f, shown.y + 14.0f, 24.0f, PcUiAlpha(kPcUiWhite, in), kSectionNames[i], kPcUiBold);
    }
    if (v.section >= sections)
        v.section = kOverview;
    PcUiPanel(content, in);
    switch (v.section) {
    case kOverview: Overview(*p, content, in); break;
    case kCourses: Courses(v, *p, content, in); break;
    case kRecords: Records(*p, content, in); break;
    case kMatches: Matches(v, *p, content, in); break;
    case kUnlocks: Titles(v, *p, content, in); break;
    default: Account(v, p, content, in); break;
    }
    if (st.busy)
        PcUiSpinner(area.x + area.w - 24.0f, area.y + 24.0f, 10.0f);
    snprintf(line, sizeof line, "%s: %s, level %d, race %s, freestyle %s, %s%s%s", mine ? "you" : p->name,
             kSectionNames[v.section], p->level, p->ranks[0].label[0] ? p->ranks[0].label
             : p->ranks[0].state == kPcHubRankPlacement ? "placement" : p->ranks[0].state == kPcHubRankLocked
             ? "locked" : "unranked", p->ranks[1].label[0] ? p->ranks[1].label
             : p->ranks[1].state == kPcHubRankPlacement ? "placement" : p->ranks[1].state == kPcHubRankLocked
             ? "locked" : "unranked", p->statsKnown ? "stats shown" : "keeps their stats private",
             v.section == kMatches && v.detail >= 0 ? ", a match's detail" : "",
             PcHubShowRanks() ? "" : ", ranks hidden");
    LogState(v, line);
}

/** The view's own keys (Square: the courses' order; Back: a match's detail closes). @return 1 when Back was taken */
bool Keys(View& v)
{
    if (v.section == kCourses && PcUiTake(kPcUiAlt)) {
        v.sort = (v.sort + 1) % kSorts;
        v.firstRow = 0;
        HostLog("hub", "ui: profile: the courses by %s", kSortNames[v.sort]);
    }
    if (v.section == kMatches && v.detail >= 0 && PcUiTake(kPcUiBack)) {
        v.detail = -1;
        return true;
    }
    return false;
}

int Prompts(const View& v, bool sheet, int* actions, const char** labels, int max)
{
    int n = 0;
    if (n < max)
        actions[n] = kPcUiConfirm, labels[n++] = "Select";
    if (v.section == kCourses && n < max)
        actions[n] = kPcUiAlt, labels[n++] = "Order";
    if (v.section == kMatches && v.detail >= 0 && n < max)
        actions[n] = kPcUiBack, labels[n++] = "Matches";
    else if (sheet && n < max)
        actions[n] = kPcUiBack, labels[n++] = "Close";
    return n;
}

} // namespace

void PcHubUiLevelFrame(float cx, float cy, float radius, int level, const char* frame, float a)
{
    unsigned int fill, line;
    char id[32];
    snprintf(id, sizeof id, "frame-%s", PcUiArtFrame(frame, &fill, &line));
    float uv[4], half = 1.25f * radius;         // round R5A: the frame's art (its hexagon 0.4 of the square)
    if (PcUiArt(id, 2.0f * half, uv)) {
        PcUiRect r = {cx - half, cy - half, 2.0f * half, 2.0f * half};
        PcUiImage(r, uv, PcUiAlpha(kPcUiWhite, a), 0.0f, false);
    } else {
        PcUiHexagon(cx, cy, radius, PcUiAlpha(fill, a), PcUiAlpha(line, a), radius > 30.0f ? 4.0f : 2.5f);
    }
    if (level > 0) {
        char b[8];
        snprintf(b, sizeof b, "%d", level);
        // (in the frame's face; round R5B: 1.15 radius, "100" met R5A's rings at 1.3)
        float size = 1.05f * radius, w = PcUiTextWidth(size, b), room = 1.15f * radius;
        if (w > room)
            size *= room / w;
        PcUiText(cx, cy - 0.5f * size, size, PcUiAlpha(kPcUiWhite, a), b, kPcUiAlignCentre | kPcUiBold);
    }
}

/**
 * Round R5B: a chip's text widths: @p label's, the gap after it and @p change's ("+20"; 0 and no gap for none). On
 * Windows' 1080p dumps a space's width left about a pixel between "Silver I" and "+4" (it read "Silver HH"), and the
 * font's 1 is the I of the rank's numeral ("Gold II-1"): a fixed gap keeps the change apart.
 */
static float ChipTextWidths(const char* label, int change, char* changeText, int size, float* gap, float* changeW)
{
    *gap = *changeW = 0.0f;
    changeText[0] = 0;
    float lw = label[0] ? PcUiTextWidth(16.0f, label) : 0.0f;
    if (change != kPcHubNoChange) {
        snprintf(changeText, size, "%+d", change);
        *gap = label[0] ? 8.0f : 0.0f;
        *changeW = PcUiTextWidth(16.0f, changeText);
    }
    return lw;
}

float PcHubUiRankChip(float x, float cy, const char* label, int change, float a)
{
    char ct[16];
    float gap, cw, lw = ChipTextWidths(label, change, ct, sizeof ct, &gap, &cw);
    float uv[4];
    bool art = ChipBadge(label, uv);
    float lead = art ? 31.0f : 9.0f;            // the text's start: round R5A: after the badge
    float w = lw + gap + cw + lead + 9.0f;
    PcUiRect r = {x, cy - 13.0f, w, 26.0f};
    unsigned int tier = label[0] ? TierColour(label) : 0x60FFFFFFu;
    // a dark chip edged in the tier's colour (round R5B: "No-show" and a change alone too), the badge over its left
    // end; the text without the front end's drop shadow (at 16 px its fixed offset read as a second, ghost line)
    PcUiBox(r, PcUiAlpha(0xE0301C0Cu, a), PcUiAlpha(0xE0301C0Cu, a), false, 4.0f, PcUiAlpha(tier, a), 1.5f);
    if (art) {
        PcUiRect bi = {x - 2.0f, cy - 15.0f, 30.0f, 30.0f};
        PcUiImage(bi, uv, PcUiAlpha(kPcUiWhite, a), 0.0f, false);
    }
    if (label[0])
        PcUiText(x + lead, cy - 9.0f, 16.0f, PcUiAlpha(kPcUiWhite, a), label, kPcUiBold);
    if (ct[0])                          // the change in green or red after the label
        PcUiText(x + lead + lw + gap, cy - 9.0f, 16.0f, PcUiAlpha(change >= 0 ? 0xFF60FF90u : 0xFF7070FFu, a), ct,
                 kPcUiBold);
    return w;
}

float PcHubUiRankChipWidth(const char* label, int change)
{
    char ct[16];
    float gap, cw, lw = ChipTextWidths(label, change, ct, sizeof ct, &gap, &cw);
    float uv[4];
    return lw + gap + cw + (ChipBadge(label, uv) ? 31.0f : 9.0f) + 9.0f;
}

float PcHubUiRankMark(float x, float cy, const PcHubLadderLine& l, float a, bool draw)
{
    // round LM (RANKED.md 21; the user's notes): the badge says the rank, so no rank words: the badge and the RP
    // change (green, red), the placement's badge and "3/5", a rider placed now its new rank's badge and "Placed", a
    // no-show "No-show" (with its RP change in the separate queue)
    char text[24] = "", bid[32];
    unsigned int ink = kPcUiMuted;
    const char* badge = 0;
    if (l.noShow) {
        snprintf(text, sizeof text, l.change != kPcHubNoChange ? "No-show %+d" : "No-show", l.change);
        ink = 0xFF7070FFu;
        badge = l.label[0] ? BadgeOf(l.label, bid, sizeof bid) : 0;
    } else if (l.label[0] && l.placedNow) {
        snprintf(text, sizeof text, "Placed");
        ink = kPcUiInk;
        badge = BadgeOf(l.label, bid, sizeof bid);
    } else if (l.label[0]) {
        if (l.change != kPcHubNoChange)
            snprintf(text, sizeof text, "%+d", l.change);
        ink = l.change > 0 ? 0xFF60FF90u : l.change < 0 ? 0xFF7070FFu : kPcUiMuted;
        badge = BadgeOf(l.label, bid, sizeof bid);
    } else {
        snprintf(text, sizeof text, "%d/%d", l.played, l.of > 0 ? l.of : 5);
        badge = "badge-unranked";
    }
    float uv[4];
    bool art = badge && PcUiArt(badge, 30.0f, uv);
    float lead = art ? 36.0f : 0.0f, tw = text[0] ? PcUiTextWidth(19.0f, text) : 0.0f;
    if (draw) {
        if (art) {
            PcUiRect bi = {x, cy - 16.0f, 32.0f, 32.0f};
            PcUiImage(bi, uv, PcUiAlpha(kPcUiWhite, a), 0.0f, false);
        }
        if (text[0])
            PcUiText(x + lead, cy - 11.0f, 19.0f, PcUiAlpha(ink, a), text, kPcUiBold);
    }
    return lead + tw;
}

int PcHubProfileTab(const PcUiRect& area, float in, bool over)
{
    gTab.action = 0;
    Build(gTab, 0, area, true, in);
    if (!over)
        Keys(gTab);
    return gTab.action;
}

int PcHubProfileTabPrompts(int* actions, const char** labels, int max)
{
    return Prompts(gTab, false, actions, labels, max);
}

bool PcHubProfileTabBack(void)
{
    return gTab.section == kMatches && gTab.detail >= 0;
}

void PcHubProfileSheetOpen(const char* name, const char* why)
{
    View& v = gSheet;
    snprintf(v.name, sizeof v.name, "%s", name && PcHubNameValid(name, 0, 0) ? name : "");
    v.open = true;
    v.section = kOverview;
    v.firstRow = 0;
    v.detail = -1;
    v.logged[0] = 0;
    PcHubProfileFetch(v.name, true);
    HostLog("hub", "ui: profile: the sheet of %s opens (%s)", v.name[0] ? v.name : "you", why);
}

int PcHubProfileSheetShown(void)
{
    return gSheet.open;
}

int PcHubProfileSheetBuild(void)
{
    View& v = gSheet;
    if (!v.open)
        return 0;
    PcUiPushLayer("profile");
    float in = PcUiAppear("profile-sheet", 220.0f), w = PcUiWidth();
    PcUiRect dim = {0.0f, 0.0f, w, 1080.0f};
    PcUiBox(dim, PcUiAlpha(0xD00A0703u, in), PcUiAlpha(0xD00A0703u, in), false, 0.0f, 0, 0.0f);
    PcUiRect safe = PcUiSafe();
    float sw = safe.w < 1300.0f ? safe.w : 1300.0f;
    PcUiRect area = {0.5f * (w - sw), 120.0f + (1.0f - in) * 60.0f, sw, 940.0f - 120.0f};
    bool social = PcHubSocialOn() && v.name[0] && PcHubRelationOf(v.name) != kPcHubRelYou;
    if (social)                         // round S3 (SOCIAL.md 6.4): a row of social buttons under the sheet
        area.h -= 72.0f;
    Build(v, v.name, area, false, in);
    if (social) {
        PcUiRect row = {area.x + area.w - 840.0f, area.y + area.h + 14.0f, 840.0f, 56.0f};
        PcHubSocialButtons(v.name, row, in);
    }
    bool back = Keys(v);
    if (!back && (PcUiTake(kPcUiBack) || PcUiTake(kPcUiOption))) {
        v.open = false;
        HostLog("hub", "ui: profile: the sheet closed");
    }
    PcUiPopLayer();
    return 1;
}

int PcHubProfileSheetPrompts(int* actions, const char** labels, int max)
{
    return Prompts(gSheet, true, actions, labels, max);
}
