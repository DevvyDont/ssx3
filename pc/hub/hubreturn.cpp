// pc/hub/hubreturn.cpp: the way back from an online race to the menus on pc/ui (round LS; docs/online/HUB.md section
// 35). Host build only.
//
// After an online (descriptor) race with a local rider, the game leaves its module (cGame_exit) for the front end
// through two load screens: cPreFELoadScreen (black, the load indicator) and cFELoadScreen (the front end's load:
// "data/ui/fl", the Multi Play statistics screen with two portraits on game path 2). Online both show this screen
// instead, built like the loading screen (pc/hub/hubload.cpp):
//   - the plate "Results  -  <event>" ("Match results  -  <event>" after heats);
//   - the riders down the left in finishing order, a landscape card each: the place (orange for you), the rider's
//     portrait, the name and a badge (YOU, AI, AUTO), the rider, and the result (a race's time, a trick event's
//     points, a match's total, DNF);
//   - the panel on the right: the course picture, the track and the event, "Back to the lobby" and the front end's
//     load ("Loading the menus  -  41%", then "Ready").
// Hooks: fe_preload_2d / fe_load_2d (the two screens' render: nonzero skips their own 2D) and fe_load_hold
// (cLoadScreen::loseFocus once the load is at 100%: nonzero keeps the screen). The screen stays at least kHoldMs and
// until the front end has loaded; then, when the hub takes over (hub_return opens the lobby or the hub's page), the
// front-end load screen leaves without its fade to black, the front end's fade from black is not drawn, and the hub's
// page draws this screen on top of its first frames (PcHubReturnTop) at 1 -> 0 over kCrossMs. Without the hub (an
// ssx3_online.bat race) the screen fades out with the load screen's own fade, and the front end fades in as before.
// The data: the race's standings as this machine ended it (pc/net/race.h PcRaceLastResults: the places, the scores, a
// format's or a match's results); no network. Presentation only: nothing here reaches a race.
// Round K13: after a co-op career event, under your result the duo's medal and each rider's place, medal and cash.
// Round RP3: after a replay watched from the hub (pc/hub/hubreplays.cpp), the same screen: the plate "Replay", your
// row (when you rode in it) as yours, "Back to Replays" or "Back to the lobby"; a replay left before its end shows the
// panel alone (no standings), and Watch again (the viewer's restart) shows no screen.
#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"

#include <stdio.h>
#include <string.h>

#include "fe/fereal.h"
#include "main/loadscreens.h"
#include "main/ssxapp.h"

#include "hub.h"
#include "hubpage.h"
#include "hubui.h"
#include "hubach.h"
#include "coopload.h"
#include "../classic.h"
#include "../ctm/coophud.h"
#include "../net/nethub.h"
#include "../net/race.h"

extern "C" unsigned long long PlatNetNowNs(void);  // host/plat/udp.h: the monotonic wall clock
#include "../../host/plat/hostlog.h"

namespace {

const double kHoldMs = 2500.0;  ///< the screen's shortest showing (from its first frame)
const double kHoldCareerMs = 6000.0;    ///< round K15: an online career's event: its medals and cash are only here
const double kInMs = 250.0;     ///< its fade in over the black the race left
const double kCrossMs = 700.0;  ///< its dissolve over the hub's page

/**
 * The screen's steps: shown (the two load screens), then either the crossfade into the hub's page (kCross) or, without
 * the hub, out with the front-end load screen's fade to black (kFadeOut); kDone till the next race's end.
 */
enum Step { kOff = 0, kShown, kCross, kFadeOut, kDone };

struct Return {
    int step;
    int race;                   ///< the race shown (PcRaceLastResults' number)
    int shownRace;              ///< the newest race this screen was shown for (once a race)
    int of;                     ///< the riders your place is among ("2 of 6")
    PcRaceDesc desc;
    int local;
    int count;
    PcRaceResultRow row[kPcRaceSlots];  ///< by place
    unsigned long long openNs, crossNs;
    const cLoadScreen* feLoad;  ///< the front-end load screen this screen stands in for (fe_load_hold's)
    bool loaded;                ///< the front end's load reached 100%
    bool holdSaid;
    const char* back;           ///< the panel's "Back to the lobby" (kept through the crossfade: the hub opened then)
    bool replay;                ///< round RP3: after a replay's watch
} gRet;

/** Milliseconds since @p ns (whole ones in integer arithmetic first: no 64-bit count through x87; HUB.md 33). */
double MsSince(unsigned long long ns)
{
    unsigned long long now = PlatNetNowNs();
    return now > ns ? (double)(unsigned int)((now - ns) / 1000000ull) : 0.0;
}

/** Opens the screen for the race that just ended here, once a race. @return true when it is up */
bool Open()
{
    if (gRet.step == kShown || gRet.step == kCross)
        return true;
    if (PcClassic() || !PcHubNewUi())
        return false;
    PcRaceResultRow rows[kPcRaceSlots];
    int race = 0, local = -1;
    PcRaceDesc d;
    int n = PcRaceLastResults(rows, kPcRaceSlots, &race, &local, &d);
    const bool replay = PcHubWatchReturning() != 0;     // round RP3
    if (replay) {
        if (PcHubWatchRestarting() || PcRaceNumber() <= 0 || PcRaceNumber() == gRet.shownRace)
            return false;           // (Watch again: the race loads again at once)
        if (n <= 0 || race != PcRaceNumber()) {
            n = 0;                  // left before its end: the panel alone
            if (!PcNetHubReplayDesc(&d))
                return false;
        }
        race = PcRaceNumber();
        local = PcHubWatchYouSlot();
    } else if (n <= 0 || race <= 0 || race == gRet.shownRace || race != PcRaceNumber() || local < 0) {
        return false;
    }
    memset(&gRet.row, 0, sizeof gRet.row);
    gRet.step = kShown;
    gRet.race = gRet.shownRace = race;
    gRet.desc = d;
    gRet.local = local;
    gRet.count = n;
    gRet.of = d.ctm.on == 2 && PcCtmCoopResultsDuo() ? 4 : n;    // round DUOUI: the duo's place, among the four duos
    gRet.openNs = PlatNetNowNs();
    gRet.crossNs = 0;
    gRet.feLoad = 0;
    gRet.loaded = gRet.holdSaid = false;
    gRet.back = 0;
    gRet.replay = replay;
    // finishing order (a free ride: the riders' order); ties keep the riders' order
    bool free = PcHubLoadEvent(d) == kPcHubEventFreeRide;
    for (int i = 0; i < n; i++) {
        int k = i;
        while (k > 0 && !free && gRet.row[k - 1].place > rows[i].place) {
            gRet.row[k] = gRet.row[k - 1];
            k--;
        }
        gRet.row[k] = rows[i];
    }
    HostLog("hub", "back to the menus: pc/ui's results screen for race %d (%d riders, local slot %d)", race, n, local);
    return true;
}

/** Rider @p r's player name ("AI rider" for the AI). */
void Name(const PcRaceResultRow& r, char* buf, int size)
{
    if (r.rider >= gRet.desc.humans) {
        snprintf(buf, size, "AI rider");
        return;
    }
    const PcRaceDesc& d = gRet.desc;
    snprintf(buf, size, "%.*s", (int)sizeof d.slot[r.rider].name, d.slot[r.rider].name);   // (12: no NUL)
    if (!buf[0])
        snprintf(buf, size, "Player %d", r.rider + 1);
}

/** A race time in ticks as m:ss.cc, by the game's own clock (a tick is 1/60 s on its HUD and results; the hub's
 *  results the same), though a tick lasts 1001/60 ms of real time at 59.94 Hz. */
void Time(int ticks, char* buf, int size)
{
    long long ms = (long long)ticks * 1000 / 60;
    snprintf(buf, size, "%d:%02d.%02d", (int)(ms / 60000), (int)(ms / 1000 % 60), (int)(ms / 10 % 100));
}

/** Points with thousands separators. */
void Points(int v, char* buf, int size)
{
    if (v >= 1000000)
        snprintf(buf, size, "%d,%03d,%03d pts", v / 1000000, v / 1000 % 1000, v % 1000);
    else if (v >= 1000)
        snprintf(buf, size, "%d,%03d pts", v / 1000, v % 1000);
    else
        snprintf(buf, size, "%d pts", v);
}

/** Row @p r's result as the results screen gives it. */
void Result(const PcRaceResultRow& r, char* buf, int size)
{
    const PcRaceDesc& d = gRet.desc;
    int e = PcHubLoadEvent(d);
    if (e == kPcHubEventFreeRide) {
        snprintf(buf, size, "%s", r.dnf ? "-" : "Done");
        return;
    }
    // round MH (fork issue #35): a Marathon Race is a race (its riders' times; it listed them as points)
    const bool race = e == kPcHubEventRace || e == kPcHubEventMarathonRace;
    if (r.dnf && (d.match.heats <= 1 || race)) {
        snprintf(buf, size, "DNF");
        return;
    }
    if (race && (d.match.heats <= 1 || d.match.raceScore == kPcMatchTime))
        Time(r.score, buf, size);
    else
        Points(r.score, buf, size);
}

/** One rider's card. */
void Card(int k, const PcUiRect& r, float in)
{
    const PcRaceResultRow& row = gRet.row[k];
    const float ch = r.h, s = ch / 160.0f < 0.86f ? 0.86f : ch / 160.0f > 1.0f ? 1.0f : ch / 160.0f;
    bool ai = row.rider >= gRet.desc.humans, you = row.rider == gRet.local;
    float a = in * (ai ? 0.88f : 1.0f);
    PcUiShadow(r, PcUiAlpha(0x60000000u, a), -16.0f, 12.0f);
    PcUiBox(r, PcUiAlpha(0xF060460Eu, a), PcUiAlpha(0xF5302005u, a), false, -16.0f, 0, 0.0f);
    PcUiBox(r, 0, 0, false, -16.0f, PcUiAlpha(you ? kPcUiOrange : 0x4DF5D678u, a), you ? 3.0f : 2.0f);
    char name[24], res[32];
    Name(row, name, sizeof name);
    const PcUiRect plate = {r.x + 60.0f + 2.0f * ch, r.y, r.w - 60.0f - 2.0f * ch, ch};
    if (!ai)
        PcHubUiNameplate(name, plate, a);       // round ACGAME: what the rider wears (the mark after the name)
    PcUiRect strip = {r.x, r.y, 60.0f, ch};
    unsigned int medal = row.place == 1 ? 0xFF3CC8F5u : row.place == 2 ? 0xFFD8D0C8u : row.place == 3 ? 0xFF3C80C8u
                         : 0x12FFFFFFu;
    if (you)
        PcUiBox(strip, PcUiAlpha(0xFF3886FFu, a), PcUiAlpha(0xFF0F53E9u, a), true, 0.0f, 0, 0.0f);
    else
        PcUiBox(strip, PcUiAlpha(0x12FFFFFFu, a), PcUiAlpha(0x12FFFFFFu, a), true, 0.0f, 0, 0.0f);
    PcUiRect bar = {r.x, r.y + 10.0f, 6.0f, ch - 20.0f};
    PcUiBox(bar, PcHubUiSlotColour(row.rider, a), PcHubUiSlotColour(row.rider, a), false, 0.0f, 0, 0.0f);
    char num[8];
    bool free = PcHubLoadEvent(gRet.desc) == kPcHubEventFreeRide;
    snprintf(num, sizeof num, "%d", free ? row.rider + 1 : row.place);
    float ns = 44.0f * s;
    unsigned int numInk = you ? kPcUiWhite : free || row.place > 3 ? kPcUiInk : medal | 0xFF000000u;
    PcUiText(r.x + 33.0f, r.y + 0.5f * ch - 0.5f * ns - 4.0f, ns, PcUiAlpha(numInk, a), num,
             kPcUiAlignCentre | kPcUiBold | kPcUiShadow);
    PcUiRect pic = {r.x + 60.0f, r.y, 2.0f * ch, ch};
    float face[4];
    if (row.guest[0] && PcUiFace(row.cheat, face)) {    // round K16: a cheat character: its face in a portrait's frame
        PcUiBox(pic, PcUiAlpha(0xFFFFFFFFu, a), PcUiAlpha(0xFFFFFFFFu, a), false, 0.0f, 0, 0.0f);
        PcUiRect in1 = {pic.x + 3.0f, pic.y + 3.0f, pic.w - 6.0f, pic.h - 6.0f};
        PcUiBox(in1, PcUiAlpha(0xFFE9EBB2u, a), PcUiAlpha(0xFFB2AC44u, a), true, 0.0f, 0, 0.0f);
        const float fw = in1.h * 100.0f / 128.0f;
        PcUiRect fr = {in1.x + 0.5f * (in1.w - fw), in1.y, fw, in1.h};
        PcUiImage(fr, face, PcUiAlpha(kPcUiWhite, a), 0.0f, false);
    } else {
        PcHubUiPortrait(pic, ai ? (row.character >= 0 && !row.guest[0] ? row.character : -1)
                                : gRet.desc.slot[row.rider].character, false,
                        a);
    }
    float x = pic.x + pic.w + 20.0f, right = r.x + r.w - 24.0f, y = r.y + 0.5f * ch;
    float nameS = 28.0f * s, subS = 20.0f, resS = 34.0f * s;
    float top = y - 0.5f * (nameS * 1.15f + subS * 1.3f);
    Result(row, res, sizeof res);
    // round K16: long points beside the name on a narrow card (4:3) ran into it: the result gets smaller, then the name
    const float room = right - x - 16.0f - (ai ? 0.0f : PcHubUiMarkWidth(name, 28.0f * s));
    while (resS > 22.0f && PcUiTextWidth(nameS, name) + PcUiTextWidth(resS, res) > room)
        resS -= 1.0f;
    while (nameS > 18.0f && PcUiTextWidth(nameS, name) + PcUiTextWidth(resS, res) > room)
        nameS -= 1.0f;
    float nw = PcUiText(x, top, nameS, ai ? PcUiAlpha(kPcUiSoft, a) : PcUiAlpha(kPcUiWhite, a), name, kPcUiBold);
    nw += ai ? 0.0f : PcHubUiMark(name, x + nw, top + 0.57f * nameS, 28.0f * s, a);
    float bx = x + nw + 12.0f, by = top + 0.5f * nameS * 1.1f;
    // (the badge goes to the second line where the first has no room for it)
    const float resX = right - PcUiTextWidth(resS, res), badgeW = PcUiTextWidth(16.0f, you ? "YOU" : "AI") + 18.0f;
    if ((you || ai) && bx + badgeW > resX - 8.0f) {
        const char* c2 = row.guest[0] ? row.guest : !ai ? PcHubCharacterName(gRet.desc.slot[row.rider].character)
                         : row.character >= 0 ? PcHubCharacterName(row.character) : "AI";
        bx = x + PcUiTextWidth(subS, c2) + 12.0f;
        by = top + nameS * 1.15f + 0.6f * subS;
        while (resS > 22.0f && bx + badgeW > right - PcUiTextWidth(resS, res) - 8.0f)
            resS -= 1.0f;                       // (a long character's name: the badge beside it clears the points too)
    }
    if (you)
        bx += PcHubUiBadge(bx, by, "YOU", kPcUiWhite, 0xFF0C41C2u, a) + 8.0f;
    else if (ai)
        bx += PcHubUiBadge(bx, by, "AI", 0xFFF2E6CFu, 0xFF50350Bu, a) + 8.0f;
    if (row.autoRode && !ai)
        PcHubUiBadge(bx, by, "AUTO", 0xFFFF8CB1u, 0xFF330F1Au, a);
    int c = row.character >= 0 ? row.character : ai ? -1 : gRet.desc.slot[row.rider].character;
    PcUiText(x, top + nameS * 1.15f, subS, PcUiAlpha(kPcUiMuted, a),
             row.guest[0] ? row.guest : c >= 0 ? PcHubCharacterName(c) : "AI", 0);
    bool dnf = !strcmp(res, "DNF");
    PcUiText(right, y - 0.5f * resS - 2.0f, resS, PcUiAlpha(dnf ? 0xFFA3E0FFu : you ? kPcUiLime : kPcUiWhite, a), res,
             kPcUiAlignRight | kPcUiBold | kPcUiShadow);
}

/**
 * Round K13: a co-op career event's end under your result (pc/ctm/coophud.cpp PcCtmCoopEndSummary, K11's numbers):
 * the duo's medal, then each rider's name, place, medal and cash. @return its height (0: not a co-op event's end)
 */
float CoopBlock(float x, float y, float w, float in)
{
    char duo[16], medal[2][16];
    int place[2];
    unsigned int cash[2];
    if (gRet.replay || !PcCtmCoopEndSummary(duo, (int)sizeof duo, place, medal, cash))
        return 0.0f;
    const float h = 62.0f + 2.0f * 34.0f + 12.0f;
    PcUiRect box = {x, y, w, h};
    PcUiBox(box, PcUiAlpha(0x0FFFFFFFu, in), PcUiAlpha(0x0FFFFFFFu, in), false, 0.0f, 0, 0.0f);
    PcUiText(x + 14.0f, y + 6.0f, 15.0f, PcUiAlpha(kPcUiSmall, in), "THE DUO", kPcUiBold);
    char v[64];
    snprintf(v, sizeof v, "%s", duo[0] ? duo : "No medal");
    PcUiText(x + 14.0f, y + 28.0f, 23.0f, PcUiAlpha(duo[0] ? kPcUiLime : kPcUiWhite, in), v, kPcUiBold);
    for (int k = 0; k < 2; k++) {
        const PcRaceResultRow* row = 0;
        for (int i = 0; i < gRet.count; i++)
            row = gRet.row[i].rider == k ? &gRet.row[i] : row;
        char name[40];
        if (row)
            Name(*row, name, sizeof name);
        else
            snprintf(name, sizeof name, "Player %d", k + 1);
        const float ry = y + 66.0f + k * 34.0f;
        PcUiText(x + 14.0f, ry, 20.0f, PcUiAlpha(k == gRet.local ? kPcUiInk : kPcUiWhite, in), name, 0);
        const char* th = place[k] == 1 ? "st" : place[k] == 2 ? "nd" : place[k] == 3 ? "rd" : "th";
        snprintf(v, sizeof v, "%d%s   %s   $%u", place[k], th, medal[k][0] ? medal[k] : "-", cash[k]);
        PcUiText(x + w - 14.0f - PcUiTextWidth(20.0f, v), ry, 20.0f, PcUiAlpha(0xFFF2E6CFu, in), v, 0);
    }
    return h;
}

/** The event panel on the right: the course, the event, "Back to the lobby" and the front end's load. */
void Panel(const PcUiRect& p, float in)
{
    const bool narrow = p.w < 600.0f;
    const float pad = narrow ? 20.0f : 24.0f;
    PcUiPanel(p, in);
    const PcRaceDesc& d = gRet.desc;
    float x = p.x + pad, y = p.y + pad, art = narrow ? 196.0f : 292.0f;
    float uv[4];
    PcUiRect ar = {x, y, art, art};
    if (PcHubUiCoursePicture(d.location, d.track.on ? d.track.engine : 0, uv)) {  // (round LU: a pack's thumbnail)
        PcUiShadow(ar, PcUiAlpha(0x70000000u, in), 0.0f, 10.0f);
        PcUiImage(PcHubUiCardInner(ar), uv, PcUiAlpha(kPcUiWhite, in), 0.0f, false);
        PcHubUiCard(ar, in);                    // round ACGAME: your loading card
    } else {
        PcUiBox(ar, PcUiAlpha(0xFFB0805Au, in), PcUiAlpha(0xFF50301Au, in), true, 0.0f, PcUiAlpha(0xFFFEFBF4u, in),
                3.0f);
    }
    const PcHubMatch& m = PcHubGetMatch();
    const bool career = d.ctm.on && !gRet.replay;           // round K15: a career's place, never the last match's
    bool hub = m.known && PcHubEnabled() && !gRet.replay && !career;    // (round RW: a replay's course, not the
                                                                        // lobby's match)
    const char* track = career ? PcHubCtmPlaceName(d.location) : hub && m.track.title[0] ? m.track.title
                        : PcHubLoadTrackName(d);
    float tx = x + art + (narrow ? 16.0f : 24.0f), tw = p.x + p.w - pad - tx, ty = y + 4.0f;
    const char* pack = (hub ? m.track.pack >= 0 : d.track.on != 0) ? "Track Packs" : "SSX 3";
    float cw = PcUiTextWidth(17.0f, pack) + 20.0f;
    PcUiRect chip = {tx, ty, cw, 28.0f};
    PcUiBox(chip, PcUiAlpha(0xD11E1404u, in), PcUiAlpha(0xD11E1404u, in), false, 0.0f, 0, 0.0f);
    PcUiText(tx + 10.0f, ty + 4.0f, 17.0f, PcUiAlpha(kPcUiInk, in), pack, kPcUiBold);
    ty += 40.0f;
    const float ts = PcHubUiFitWord(track, narrow ? 34.0f : 40.0f, tw);
    ty += PcUiTextWrap(tx, ty, tw, ts, PcUiAlpha(kPcUiWhite, in), track, 0) + 4.0f;
    char mode[64];
    PcHubLoadEventLabel(d, false, mode, sizeof mode);
    if (d.match.heats > 1) {
        size_t n = strlen(mode);
        snprintf(mode + n, sizeof mode - n, "  -  %d heats", d.match.heats);
    }
    PcUiText(tx, ty, narrow ? 20.0f : 23.0f, PcUiAlpha(0xFFF2E6CFu, in), mode, 0);
    // your result, large
    const PcRaceResultRow* me = 0;
    for (int k = 0; k < gRet.count; k++)
        me = gRet.row[k].rider == gRet.local ? &gRet.row[k] : me;
    float fy = y + art + 16.0f, fw = (p.w - 2.0f * pad - 8.0f) * 0.5f;
    PcUiRect f1 = {x, fy, fw, 62.0f}, f2 = {x + fw + 8.0f, fy, fw, 62.0f};
    PcUiBox(f1, PcUiAlpha(0x0FFFFFFFu, in), PcUiAlpha(0x0FFFFFFFu, in), false, 0.0f, 0, 0.0f);
    PcUiBox(f2, PcUiAlpha(0x0FFFFFFFu, in), PcUiAlpha(0x0FFFFFFFu, in), false, 0.0f, 0, 0.0f);
    bool free = PcHubLoadEvent(d) == kPcHubEventFreeRide;
    char v[48];
    const bool mine = !gRet.replay || me;      // (round RP3: a replay you did not ride in: the riders, the winner)
    const PcRaceResultRow* top = gRet.count ? &gRet.row[0] : 0;
    PcUiText(f1.x + 14.0f, fy + 6.0f, 15.0f, PcUiAlpha(kPcUiSmall, in), free || !mine ? "RIDERS" : "YOUR PLACE",
             kPcUiBold);
    if (free || !me)    // (round RP3: a replay left before its end: the descriptor's riders)
        snprintf(v, sizeof v, "%d", gRet.count || !gRet.replay ? gRet.count : d.humans + d.ai);
    else
        snprintf(v, sizeof v, "%d of %d", me->place, gRet.of);
    PcUiText(f1.x + 14.0f, fy + 28.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), v, kPcUiBold);
    PcUiText(f2.x + 14.0f, fy + 6.0f, 15.0f, PcUiAlpha(kPcUiSmall, in), mine ? "YOUR RESULT" : "WINNER", kPcUiBold);
    if (me)
        Result(*me, v, sizeof v);
    else if (!mine && top && !free)
        Result(*top, v, sizeof v);
    else
        snprintf(v, sizeof v, "-");
    PcUiText(f2.x + 14.0f, fy + 28.0f, 23.0f, PcUiAlpha(kPcUiWhite, in), v, kPcUiBold);
    CoopBlock(x, fy + 62.0f + 8.0f, p.w - 2.0f * pad, in);     // (round K13: a co-op career event's end)
    // the foot: "Back to the lobby" and the front end's load
    int pct = SSXApp ? (int)(SSXApp->LoadTimer.loadpercent + 0.5f) : 0;
    pct = pct < 0 ? 0 : pct > 100 ? 100 : pct;
    char line[64];
    if (gRet.loaded || pct >= 100)
        snprintf(line, sizeof line, "Ready");
    else
        snprintf(line, sizeof line, "Loading the menus  -  %d%%", pct);
    float by = p.y + p.h - pad - 26.0f;
    PcUiText(x, by, 21.0f, PcUiAlpha(gRet.loaded || pct >= 100 ? kPcUiLime : 0xFFF2E6CFu, in), line, 0);
    by -= 10.0f + 14.0f;
    PcUiRect track2 = {x, by, p.w - 2.0f * pad, 10.0f};
    PcUiSlantBox(track2, PcUiAlpha(0x29FFFFFFu, in), PcUiAlpha(0x29FFFFFFu, in), -0.25f);
    PcUiRect fill = {x, by, (p.w - 2.0f * pad) * pct / 100.0f, 10.0f};
    if (pct > 0)
        PcUiSlantBox(fill, PcUiAlpha(kPcUiInk, in), PcUiAlpha(kPcUiInk, in), -0.25f);
    by -= 14.0f + 60.0f;
    // (round P94: a voted match (TRACKVOTE.md 12) goes back to its match lobby, which the hub makes at the race's end:
    // after the first one it usually comes in after this screen has left, so the match's vote says so too)
    bool voted = m.known && m.ballot.known && m.id == PcHubGetRace().raceId;
    if (gRet.step == kShown || !gRet.back)
        gRet.back = gRet.replay ? PcHubWatchBackText() : gRet.desc.ctm.on && PcCtmRunMissed() ? "The run again"
                    : gRet.desc.ctm.on ? "Back to the mountain"
                    : !PcHubRaceReturning() ? "Back to the menus"
                    : PcHubGetLobby().state != kPcHubLobbyNone || voted ? "Back to the lobby" : "Back to the hub";
    float bs = narrow ? 44.0f : 52.0f;
    const float bw = PcUiTextWidth(bs, gRet.back), room = 0.97f * (p.w - 2.0f * pad);
    if (bw > room)
        bs *= room / bw;                        // round K15: "Back to the mountain" on a narrow panel
    PcUiText(x, by, bs, PcUiAlpha(kPcUiWhite, in), gRet.back, kPcUiBold | kPcUiShadow);
}

/** The frame: the backdrop, the plate, the cards, the panel (pc/hub/hubload.cpp's layout). */
void Draw()
{
    double t = MsSince(gRet.openNs) / 1000.0;
    float w = PcUiWidth();
    PcUiRect all = {0.0f, 0.0f, w, 1080.0f};
    PcUiBox(all, 0xFF5A2E0Cu, 0xFF1E1404u, true, 0.0f, 0, 0.0f);
    PcUiRect glow = {-0.1f * w, 700.0f, 1.2f * w, 600.0f};
    PcUiShadow(glow, 0x30F5D678u, 300.0f, 220.0f);
    PcUiRect safe = PcUiSafe();
    bool narrow = w < 1600.0f;
    float colW = narrow ? 760.0f : 940.0f, panelW = narrow ? 512.0f : 760.0f;
    // the plate, "Results  -  <event>" ("Match results" after heats); with no room before the panel (24 short of
    // it) the event goes: the panel's mode line has it
    char plate[96], event[64];
    PcHubLoadEventLabel(gRet.desc, false, event, sizeof event);
    const char* what = gRet.replay ? "Replay" : gRet.desc.match.heats > 1 ? "Match results" : "Results";
    snprintf(plate, sizeof plate, "%s  -  %s", what, event);
    if (safe.x + PcUiTextWidth(54.0f, plate) + 74.0f + 24.0f > safe.x + safe.w - panelW)
        snprintf(plate, sizeof plate, "%s", what);
    PcHubUiPlate(plate, 1.0f);
    int n = gRet.count < 1 ? 1 : gRet.count > kPcRaceSlots ? kPcRaceSlots : gRet.count;
    float ch = (780.0f - 10.0f * (n - 1)) / n;
    ch = ch > 160.0f ? 160.0f : (float)(int)ch;
    float colTop = 172.0f, colBottom = 1080.0f - 128.0f;
    float y = colTop + 0.5f * (colBottom - colTop - (n * ch + (n - 1) * 10.0f));
    for (int i = 0; i < gRet.count && i < kPcRaceSlots; i++) {
        float in = (float)((t - 0.06 * i) / 0.25);
        in = in < 0.0f ? 0.0f : in > 1.0f ? 1.0f : in;
        float ease = 1.0f - (1.0f - in) * (1.0f - in);
        PcUiRect r = {safe.x - (1.0f - ease) * 120.0f, y + i * (ch + 10.0f), colW, ch};
        Card(i, r, ease);
    }
    PcUiRect p = {safe.x + safe.w - panelW, 54.0f, panelW, 1080.0f - 128.0f - 54.0f};
    Panel(p, 1.0f);
}

/**
 * One of the two load screens' frames: this screen, fading in over the black the race left (and, kFadeOut, out by
 * @p out: the load screen's own fade to black, 0 .. 1).
 */
int Frame(float out)
{
    if (gRet.step != kFadeOut && (!Open() || gRet.step != kShown))
        return 0;
    if (!PcUiAssetsLoad())
        return 0;
    float a = (float)(MsSince(gRet.openNs) / kInMs);
    a = a > 1.0f ? 1.0f : a;
    a *= out < 0.0f ? 1.0f : out > 1.0f ? 0.0f : 1.0f - out;
    PcUiBegin();
    PcUiMarkPos mark = PcUiMark();
    Draw();
    PcUiFadeSince(mark, a);
    PcUiEnd();
    return 1;
}

} // namespace

/** fe_preload_2d (cPreFELoadScreen::render): after an online race, the results instead of the load indicator. */
extern "C" int PcHook_fe_preload_2d(struct cPreFELoadScreen* screen)
{
    (void)screen;
    if (PcCoopLoadLeaving())
        return PcCoopLoadFrame(false);      // round COOPLOAD: a co-op part's end: the loading screen from here on
    return Frame(0.0f);
}

/** fe_load_2d (cFELoadScreen::render): after an online race, the results instead of the front-end load screen. */
extern "C" int PcHook_fe_load_2d(struct cFELoadScreen* screen)
{
    if (PcCoopLoadLeaving()) {
        gRet.feLoad = screen;
        return PcCoopLoadFrame(true);
    }
    if (gRet.step == kShown && screen)
        gRet.feLoad = screen;   // (cFELoadScreen : cLoadScreen)
    if (gRet.step == kFadeOut)
        return screen == gRet.feLoad ? Frame(screen->FadeTimer * 5.0f) : 0;   // (drawFade's alpha)
    return Frame(0.0f);
}

/**
 * fe_load_hold (cLoadScreen::loseFocus, every load screen's, once its load is at 100%): the front-end load screen stays
 * while the results have shown less than kHoldMs. Released, it leaves without its fade to black when the hub's page
 * takes over (the crossfade, PcHubReturnTop).
 */
extern "C" int PcHook_fe_load_hold(struct cLoadScreen* screen)
{
    if (screen && screen == gRet.feLoad && PcCoopLoadLeaving()) {
        gRet.feLoad = 0;            // (the next load screen may get its address)
        screen->FadeTimer = 0.2f;   // round COOPLOAD: nothing to read here: the front end at once, with no fade
        HostLog("hub", "back to the menus: the front end is loaded: the co-op loading screen goes on");
        return 0;
    }
    if (gRet.step == kFadeOut && screen == gRet.feLoad && screen->FadeTimer >= 0.2f)
        gRet.step = kDone;      // (its fade to black is whole: cFadeScreen::loseFocus passes, the screen leaves now)
    if (gRet.step != kShown || !screen || screen != gRet.feLoad)
        return 0;
    gRet.loaded = true;
    double ms = MsSince(gRet.openNs), hold = gRet.desc.ctm.on && !gRet.replay ? kHoldCareerMs : kHoldMs;
    if (ms < hold) {
        if (!gRet.holdSaid)
            HostLog("hub", "back to the menus: the front end is loaded %.2f s after the results' first frame: held "
                    "to %.1f s", ms / 1000.0, hold / 1000.0);
        gRet.holdSaid = true;
        return 1;
    }
    if (PcHubRaceReturning()) {
        screen->FadeTimer = 0.2f;   // (cFadeScreen::loseFocus passes now: no fade to black)
        gRet.step = kCross;
        gRet.crossNs = 0;
        HostLog("hub", "back to the menus: the results leave after %.2f s: the crossfade into the hub", ms / 1000.0);
    } else {
        gRet.step = kFadeOut;
        HostLog("hub", "back to the menus: the results leave after %.2f s (the load screen's fade to black)",
                ms / 1000.0);
    }
    return 0;
}

void PcHubReturnOpened(void)
{
    if (gRet.step != kCross)
        return;
    cAppModule* fe = SSXApp ? SSXApp->ActiveModule : 0;   // (hub_return runs in cRealFE::gainFocus: the front end)
    if (fe)
        static_cast<cFE*>(fe)->FadeTimer = 0.0f;    // its fade from black: the results cover its first frames
}

void PcHubReturnTop(void)
{
    if (gRet.step != kCross)
        return;
    if (!gRet.crossNs)
        gRet.crossNs = PlatNetNowNs();
    double ms = MsSince(gRet.crossNs);
    float a = (float)(1.0 - ms / kCrossMs);
    if (a <= 0.0f) {
        gRet.step = kDone;
        HostLog("hub", "back to the menus: the crossfade into the hub's page done");
        return;
    }
    PcUiMarkPos mark = PcUiMark();
    Draw();
    PcUiFadeSince(mark, a);
}
