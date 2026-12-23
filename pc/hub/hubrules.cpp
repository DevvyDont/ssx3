// pc/hub/hubrules.cpp: a private lobby's rules, and Quick Match's defaults (round OL1b; docs/online/HUB.md section
// 25, MODES_ONLINE.md sections 6.1-6.2 and 10.4). Host build only.
//
// The rules are the lobby settings' `rules` (PcHubRules): the host picks them on the lobby's rules sheet
// (pc/hub/hublobby.cpp), the service keeps them with the lobby and writes them into every member's race descriptor
// (tools/online/ssx3hub/courses.py: `format`, `heats`, `heat_score`, `race_score`, `contact`; Free Ride's `freeride 1`,
// `start`, `session`, `finish`). The event is the course's (PcHubTrackEvent); only the rules of that event apply:
//   - races: heats (1-3), how heats add up (points per place, or total time), contact, AI riders in the open slots
//     (round PM, fork issue #49; the service's `ai` count, 0 with them off; round HUI, fork issue #83: off by default
//     on the backcountry's Race, PcHubRulesAiDefault, and the host's choice holds for the lobby: PcHubLobbyAi);
//   - Slopestyle, Big Air and Super Pipe: the format (Jam: 1-6 riders, ghosted; Showoff: the 1v1), heats (1-3), how
//     heats add up (the best heat or the total), contact for Showoff (round PM, fork issue #50: a Jam's riders are
//     always ghosts, so a Jam has no contact rule and its descriptor no `contact` line);
//   - Free Ride (private lobbies only): the location, the start point, the timer, the finish zones;
//   - round EV: the backcountry Jam (private lobbies only) as the trick events; a Race on the backcountry as a race.
// Round TB: which events a track runs is the track table's (pc/hub/hubtracks.cpp): PcHubTrackEvent reads it.
// Quick Match's defaults (the user's D2 and D7, main's choices): a race 1 heat with contact; Slopestyle 1 heat; Big
// Air and Super Pipe 2 heats, the best counts; Jam without contact, Showoff with it. A new private lobby starts from
// the same defaults.
#include <stdio.h>
#include <string.h>

#include "hub.h"
#include "../tracks/packs.h"

namespace {

/** Free Ride's start points the host can pick, per location (round OF1's list: MODES_ONLINE.md 8.1; OF2's 12.1). */
struct FreeRidePlace {
    int location;               ///< eBELocationID
    int points;                 ///< the location's start points, 0 .. points - 1 (the descriptor's `start`)
    const char* const* names;   ///< each point's name for the player
    const int* order;           ///< the sheet's order of the points (top down), or null: by index
};

/** Peak 1's backcountry (location 14): OF1's measured points: 0-2 at the top, 3-8 down the peak, 9 by the lodge. */
const char* const kPeak1Points[] = {"The top, 1", "The top, 2", "The top, 3", "Down the peak, 1",
                                    "Down the peak, 2", "Down the peak, 3", "Down the peak, 4", "Down the peak, 5",
                                    "Down the peak, 6", "By the lodge"};
/** Peak 2's backcountry (location 15; OF2): 0, 2 and 8 at the top (height 278,000), 1 and 3-7 down the peak. */
const char* const kPeak2Points[] = {"The top, 1", "Down the peak, 1", "The top, 2", "Down the peak, 2",
                                    "Down the peak, 3", "Down the peak, 4", "Down the peak, 5", "Down the peak, 6",
                                    "The top, 3"};
const int kPeak2Order[] = {0, 2, 8, 1, 3, 4, 5, 6, 7};
/** Peak 3's backcountry (location 16; OF2): 0-2 at the top (height 740,000), 3-6 down the peak. */
const char* const kPeak3Points[] = {"The top, 1", "The top, 2", "The top, 3", "Down the peak, 1",
                                    "Down the peak, 2", "Down the peak, 3", "Down the peak, 4"};

const FreeRidePlace kFreeRide[] = {
    {14, (int)(sizeof kPeak1Points / sizeof kPeak1Points[0]), kPeak1Points, 0},
    {15, (int)(sizeof kPeak2Points / sizeof kPeak2Points[0]), kPeak2Points, kPeak2Order},
    {16, (int)(sizeof kPeak3Points / sizeof kPeak3Points[0]), kPeak3Points, 0},
};
const int kFreeRideCount = (int)(sizeof kFreeRide / sizeof kFreeRide[0]);

/** The timer's choices, seconds (0: no limit). */
const int kTimers[] = {300, 600, 900, 1800, 0};
const int kTimerCount = (int)(sizeof kTimers / sizeof kTimers[0]);

const FreeRidePlace* Place(int location)
{
    for (int i = 0; i < kFreeRideCount; i++)
        if (kFreeRide[i].location == location)
            return &kFreeRide[i];
    return 0;
}

bool Trick(int event)
{
    return event == kPcHubEventSlopestyle || event == kPcHubEventBigAir || event == kPcHubEventSuperPipe
           || event == kPcHubEventBackcountryJam || event == kPcHubEventMarathonJam;
}

} // namespace

int PcHubTrackEvent(const PcHubTrack& t)
{
    if (t.pack >= 0) {                      // a Track Packs track: its mode; round BC1: its course's kind names the
        int e = PcHubModeEvent(PcHubPackType(t.engine), t.mode == kPcModeRace       // trick event (Slopestyle, the
                               ? kPcHubModeRace : t.mode == kPcModeFreeRide         // backcountry's, Big Air)
                               ? kPcHubModeFreeRide : kPcHubModeJam);
        return e >= 0 ? e : kPcHubEventRace;
    }
    int row = PcHubCourseIndex(t);          // round TB: the track table's row (pc/hub/hubtracks.cpp)
    if (row >= 0) {
        const PcHubCourse* c = PcHubCourseAt(row);
        // the track's mode says which: a race, a free ride, else the type's trick event (Jam or Showoff)
        int mode = t.mode == kPcModeRace ? kPcHubModeRace : t.mode == kPcModeFreeRide ? kPcHubModeFreeRide
                                                                                      : kPcHubModeJam;
        int event = PcHubModeEvent(c->type, mode), first = -1;
        bool runs = false;              // the row offers that event (a mode it lacks: the row's first mode's)
        for (int m = kPcHubModeCount - 1; m >= 0; m--) {
            if (!(c->modes & (1u << m)))
                continue;
            runs = runs || (event >= 0 && PcHubModeEvent(c->type, m) == event);
            first = PcHubModeEvent(c->type, m);
        }
        if (runs)
            return event;
        if (first >= 0)
            return first;
    }
    int l = t.location;                     // SSX 3's locations (MODES_ONLINE.md 1.1)
    return l >= 5 && l <= 7 ? kPcHubEventSlopestyle : l >= 8 && l <= 10 ? kPcHubEventBigAir
           : l >= 11 && l <= 13 ? kPcHubEventSuperPipe : l >= 14 && l <= 21 ? kPcHubEventFreeRide : kPcHubEventRace;
}

const char* PcHubEventName(int event)
{
    static const char* const kNames[kPcHubEventCount] = {"Race",      "Slopestyle",  "Big Air",
                                                         "Super Pipe", "Free Ride",   "Backcountry",
                                                         "Marathon Race", "Marathon"};
    return event >= 0 && event < kPcHubEventCount ? kNames[event] : "Race";
}

const char* PcHubEventKey(int event)
{
    static const char* const kKeys[kPcHubEventCount] = {"race",      "slopestyle", "bigair",
                                                        "superpipe", "freeride",   "bcjam",
                                                        "peakrace",  "peakjam"};
    return event >= 0 && event < kPcHubEventCount ? kKeys[event] : "race";
}

int PcHubEventMarathon(int event)
{
    return event == kPcHubEventMarathonRace || event == kPcHubEventMarathonJam ? 1 : 0;
}

int PcHubEventTrick(int event)
{
    return Trick(event) ? 1 : 0;
}

int PcHubEventTakesAi(int event)
{
    return event == kPcHubEventRace ? 1 : 0;
}

int PcHubBackcountry(const PcHubTrack& t)
{
    return t.pack >= 0 ? PcPacksCourseKind(t.engine) == kPcCourseBackcountry : t.location >= 14 && t.location <= 16;
}

int PcHubRulesAiDefault(const PcHubTrack& t)
{
    // round HUI (fork issue #83): a race at 14-16 is the backcountry's (its peak runs are the Marathon's own events)
    return PcHubEventTakesAi(PcHubTrackEvent(t)) && !PcHubBackcountry(t) ? 1 : 0;
}

int PcHubRulesHaveContact(const PcHubRules& r, int event)
{
    return event != kPcHubEventFreeRide && !(Trick(event) && r.format == kPcHubFormatJam) ? 1 : 0;
}

const char* PcHubFormatName(int format)
{
    return format == kPcHubFormatJam ? "Jam" : format == kPcHubFormatShowoff ? "Showoff" : "";
}

const char* PcHubEventLabel(int event, int format, int backcountry, char* buf, int size)
{
    if (event == kPcHubEventFreeRide)
        snprintf(buf, size, "Free Ride");
    else if (event == kPcHubEventMarathonRace)
        snprintf(buf, size, "Marathon  -  Race");
    else if (Trick(event))          // the trick event's name is its course type ("Backcountry", "Marathon" too)
        snprintf(buf, size, "%s  -  %s", PcHubEventName(event), format == kPcHubFormatShowoff ? "Showoff" : "Jam");
    else
        snprintf(buf, size, "%s", backcountry ? "Backcountry  -  Race" : "Race");
    return buf;
}

const char* PcHubTrackLabel(const PcHubTrack& t, int format, char* buf, int size)
{
    return PcHubEventLabel(PcHubTrackEvent(t), format, PcHubBackcountry(t), buf, size);
}

void PcHubRulesDefault(PcHubRules* r, int event, int format)
{
    memset(r, 0, sizeof *r);
    r->format = Trick(event) ? (format == kPcHubFormatShowoff ? kPcHubFormatShowoff : kPcHubFormatJam)
                             : kPcHubFormatNone;
    r->heats = event == kPcHubEventBigAir || event == kPcHubEventSuperPipe ? 2 : 1;
    r->heatScore = kPcHubHeatBest;
    r->raceScore = kPcHubRacePoints;
    r->contact = r->format == kPcHubFormatJam ? 0 : 1;   // D7: races and Showoff on, Jam off
    r->start = event == kPcHubEventFreeRide ? 0 : -1;
    r->session = event == kPcHubEventFreeRide ? 600 : 0;  // MODES_ONLINE.md D3: 10 minutes by default
    r->finish = 1;
    r->ai = PcHubEventTakesAi(event);                     // round PM (fork issue #49): a race's open slots: AI riders
}

void PcHubRulesFit(PcHubRules* r, int event, int location)
{
    if (!Trick(event))
        r->format = kPcHubFormatNone;
    else if (r->format != kPcHubFormatShowoff && r->format != kPcHubFormatJam)
        r->format = kPcHubFormatJam;
    if (event == kPcHubEventFreeRide) {
        r->heats = 1;
        r->contact = 1;
        const FreeRidePlace* p = Place(location);
        if (!p || r->start < -1 || r->start >= p->points)
            r->start = p ? 0 : -1;
        int k = 0;
        while (k < kTimerCount && kTimers[k] != r->session)
            k++;
        if (k == kTimerCount)
            r->session = 600;
        r->finish = r->finish ? 1 : 0;          // round FZ (fork issue #80): on every course too (FC kept it on)
    } else {
        r->heats = r->heats < 1 ? 1 : r->heats > kPcHubHeatsMax ? kPcHubHeatsMax : r->heats;
        if (PcHubEventMarathon(event))      // round MR: one run down the peak (the service's rules_fit, the race
            r->heats = 1;                   // server's check)
        r->contact = r->contact ? 1 : 0;
        if (Trick(event) && r->format == kPcHubFormatJam)
            r->contact = 0;                 // round PM (fork issue #50): a Jam's riders are ghosts, no contact rule
        r->start = -1;
        r->session = 0;
        r->finish = 1;
    }
    r->heatScore = r->heatScore == kPcHubHeatTotal ? kPcHubHeatTotal : kPcHubHeatBest;
    r->raceScore = r->raceScore == kPcHubRaceTime ? kPcHubRaceTime : kPcHubRacePoints;
    r->ai = PcHubEventTakesAi(event) && r->ai ? 1 : 0;   // round PM: only a race takes AI riders
}

const char* PcHubScoreName(const PcHubRules& r, int event)
{
    if (Trick(event))
        return r.heatScore == kPcHubHeatTotal ? "Total of the heats" : "Best heat";
    return r.raceScore == kPcHubRaceTime ? "Total time" : "Points per place";
}

const char* PcHubTimerName(int seconds, char* buf, int size)
{
    if (seconds <= 0)
        snprintf(buf, size, "No limit");
    else
        snprintf(buf, size, "%d min", seconds / 60);
    return buf;
}

int PcHubTimerStep(int seconds, int step)
{
    int k = 0;
    while (k < kTimerCount && kTimers[k] != seconds)
        k++;
    k = k == kTimerCount ? 1 : (k + kTimerCount + step) % kTimerCount;
    return kTimers[k];
}

int PcHubStartPoints(int location)
{
    const FreeRidePlace* p = Place(location);
    return p ? p->points : 0;
}

int PcHubStartStep(int location, int point, int step)
{
    const FreeRidePlace* p = Place(location);
    if (!p || p->points <= 0)
        return -1;
    int k = 0;                          // the point's place in the sheet's order
    while (k < p->points && (p->order ? p->order[k] : k) != point)
        k++;
    k = k == p->points ? 0 : (k + p->points + step) % p->points;
    return p->order ? p->order[k] : k;
}

const char* PcHubStartName(int location, int point)
{
    const FreeRidePlace* p = Place(location);
    if (!p || point < 0 || point >= p->points)
        return "The location's start";
    return p->names[point];
}

int PcHubRulesText(const PcHubRules& r, int event, int location, char* line1, int size1, char* line2, int size2)
{
    char t[24];
    line1[0] = line2[0] = 0;
    if (event == kPcHubEventFreeRide) {
        snprintf(line1, size1, "Start: %s", PcHubStartName(location, r.start));
        snprintf(line2, size2, "Timer: %s  -  finish zones %s", PcHubTimerName(r.session, t, sizeof t),
                 r.finish ? "on" : "off");
        return 2;
    }
    const char* contact = r.contact ? "contact on" : "contact off";
    if (r.heats > 1)
        snprintf(line1, size1, "%d heats  -  %s", r.heats, PcHubScoreName(r, event));
    else
        snprintf(line1, size1, "1 heat");
    if (Trick(event) && r.format != kPcHubFormatShowoff)
        snprintf(line2, size2, "1-6 riders  -  ghosts");     // round PM (fork issue #50): no contact rule in a Jam
                                                                // (round SJ: a private lobby's Jam starts alone too)
    else if (Trick(event))
        snprintf(line2, size2, "A 1v1  -  %s", contact);
    else if (PcHubEventTakesAi(event))
        snprintf(line2, size2, "%s  -  %s", r.contact ? "Contact on" : "Contact off",
                 r.ai ? "AI riders on" : "AI riders off");  // round PM (fork issue #49)
    else
        snprintf(line2, size2, "%s", r.contact ? "Contact on" : "Contact off");
    return 2;
}

int PcHubRulesLines(const PcHubRules& r, int event, char* buf, int size)
{
    int n = 0;
    buf[0] = 0;
    if (event == kPcHubEventFreeRide) {
        n += snprintf(buf + n, size - n, "freeride 1; start %d; session %d; finish %d", r.start, r.session, r.finish);
    } else {
        if (Trick(event))
            n += snprintf(buf + n, size - n, "format %s; ", r.format == kPcHubFormatShowoff ? "showoff" : "jam");
        n += snprintf(buf + n, size - n, "heats %d; ", r.heats);
        if (Trick(event))
            n += snprintf(buf + n, size - n, "heat_score %s; ", r.heatScore == kPcHubHeatTotal ? "total" : "best");
        else
            n += snprintf(buf + n, size - n, "race_score %s; ", r.raceScore == kPcHubRaceTime ? "time" : "points");
        if (PcHubRulesHaveContact(r, event))       // round PM (fork issue #50): a Jam has no contact line
            n += snprintf(buf + n, size - n, "contact %d", r.contact);
        else if (n >= 2)
            buf[n -= 2] = 0;                        // (the last "; ")
        if (PcHubEventTakesAi(event))               // round PM (fork issue #49): the open slots (not a line)
            n += snprintf(buf + n, size - n, "; AI riders %s", r.ai ? "on" : "off");
    }
    return n;
}
