// pc/hub/hubtracks.cpp: the online lobby's track table (round TB, fork issue #26; docs/online/HUB.md section 37). Host
// build only.
//
// One row per SSX 3 track a private lobby offers: its location (the race descriptor's), its type (the track browser's
// group and the card's green label), its peak (the browser's Peak filter; a Marathon run sits under the peak it starts
// on, All Peak under Peak 3) and the modes the lobby offers on it (Race, Jam, Showoff, Free Ride). kTypes says which
// event each mode runs on a track of that type: Jam and Showoff are one trick event's two formats.
//
// Everything that asks "what runs on this track" reads these two tables: the track browser and the Rules' Mode row
// (pc/hub/hublobby.cpp), the track's event (PcHubTrackEvent, pc/hub/hubrules.cpp) and so what the client sends. The
// service's twin is tools/online/hub_stub.py's COURSES and TYPE_EVENTS (the same rows in the same order): change both
// together; `hub_stub.py --self-test` reads this file and compares.
//   - A row with no modes is not listed: a track that cannot be played online yet is hidden, not greyed.
//   - The rows of a type follow the peaks' order (the game's own: cBELibrary_locationDB's segmentID); the types' order
//     is the browser's (PcHubTrackType).
//   - Round FC (fork issue #27): Free Ride on every course's row (the course's gate to its finish, again and again;
//     MODES_ONLINE.md section 17). Round MR (#24) adds the Marathon rows and kTypes' Marathon events; their titles
//     are the 2003 game's names for its peak runs (round MR2: "Peak 1 Race" .. "All Peak Jam"). A new event
//     also needs PcHubEventKind, the stub's EVENT_CODES and the race server's own check (pc/net/format.cpp
//     CourseRuns).
#include <stdio.h>
#include <string.h>

#include "hub.h"
#include "hubui.h"
#include "../tracks/packs.h"

namespace {

/** A row's modes: one bit per PcHubMode. */
const unsigned int kRace = 1u << kPcHubModeRace;
const unsigned int kJam = 1u << kPcHubModeJam;
const unsigned int kShowoff = 1u << kPcHubModeShowoff;
const unsigned int kFreeRide = 1u << kPcHubModeFreeRide;

/**
 * The track table: {location, type, peak, modes, title (0: the game's location name)}. One row a line, in this form
 * (hub_stub.py --self-test parses it).
 */
const PcHubCourse kCourses[] = {
    {0, kPcHubTypeRace, 1, kRace | kFreeRide, 0},                              // Snow Jam
    {1, kPcHubTypeRace, 1, kRace | kFreeRide, 0},                              // Metro-City
    {2, kPcHubTypeRace, 2, kRace | kFreeRide, 0},                              // Ruthless Ridge
    {3, kPcHubTypeRace, 2, kRace | kFreeRide, 0},                              // Intimidator
    {4, kPcHubTypeRace, 3, kRace | kFreeRide, 0},                              // Gravitude
    {5, kPcHubTypeSlopestyle, 1, kJam | kShowoff | kFreeRide, 0},              // R&B
    {6, kPcHubTypeSlopestyle, 2, kJam | kShowoff | kFreeRide, 0},              // Style Mile
    {7, kPcHubTypeSlopestyle, 3, kJam | kShowoff | kFreeRide, 0},              // Kick Doubt
    {8, kPcHubTypeBigAir, 1, kJam | kShowoff | kFreeRide, 0},                  // Crow's Nest
    {9, kPcHubTypeBigAir, 2, kJam | kShowoff | kFreeRide, 0},                  // Launch Time
    {10, kPcHubTypeBigAir, 3, kJam | kShowoff | kFreeRide, 0},                 // Much-2-Much
    {11, kPcHubTypeSuperPipe, 1, kJam | kShowoff | kFreeRide, 0},              // The Junction
    {12, kPcHubTypeSuperPipe, 2, kJam | kShowoff | kFreeRide, 0},              // Schizophrenia
    {13, kPcHubTypeSuperPipe, 3, kJam | kShowoff | kFreeRide, 0},              // Perpendiculous
    {14, kPcHubTypeBackcountry, 1, kRace | kJam | kShowoff | kFreeRide, 0},    // Happiness
    {15, kPcHubTypeBackcountry, 2, kRace | kJam | kShowoff | kFreeRide, 0},    // Ruthless
    {16, kPcHubTypeBackcountry, 3, kRace | kJam | kShowoff | kFreeRide, 0},    // The Throne
    {14, kPcHubTypeMarathon, 1, kRace | kJam | kShowoff | kFreeRide, "Peak 1"},   // from Happiness (round MR)
    {15, kPcHubTypeMarathon, 2, kRace | kJam | kShowoff | kFreeRide, "Peak 2"},   // from Ruthless
    {16, kPcHubTypeMarathon, 3, kRace | kJam | kShowoff | kFreeRide, "All Peak"},     // from The Throne
};
const int kCourseCount = (int)(sizeof kCourses / sizeof kCourses[0]);

/**
 * A type: its name, its key on the wire, its default mode (a pick that names no mode: the tests' `loc=`, the stub's
 * presets; the game's own event at its locations: Free Ride on the backcountry) and the event (PcHubEventKind) each
 * PcHubMode runs on it (-1: none).
 */
struct TypeRow {
    const char* name;
    const char* key;
    int mode;                           ///< PcHubMode
    int event[kPcHubModeCount];         ///< Race, Jam, Showoff, Free Ride
};
const TypeRow kTypes[kPcHubTypeCount] = {
    {"Race", "race", kPcHubModeRace, {kPcHubEventRace, -1, -1, kPcHubEventFreeRide}},
    {"Slopestyle", "slopestyle", kPcHubModeJam,
     {-1, kPcHubEventSlopestyle, kPcHubEventSlopestyle, kPcHubEventFreeRide}},
    {"Big Air", "bigair", kPcHubModeJam, {-1, kPcHubEventBigAir, kPcHubEventBigAir, kPcHubEventFreeRide}},
    {"Super Pipe", "superpipe", kPcHubModeJam,
     {-1, kPcHubEventSuperPipe, kPcHubEventSuperPipe, kPcHubEventFreeRide}},
    {"Backcountry", "backcountry", kPcHubModeFreeRide,
     {kPcHubEventRace, kPcHubEventBackcountryJam, kPcHubEventBackcountryJam, kPcHubEventFreeRide}},
    // round MR (fork issue #24): the peak runs (Race: the time run; Jam / Showoff: the points run); Free Ride from the
    // run's top is the backcountry's
    {"Marathon", "marathon", kPcHubModeRace,
     {kPcHubEventMarathonRace, kPcHubEventMarathonJam, kPcHubEventMarathonJam, kPcHubEventFreeRide}},
};

/** The PcPackMode a track carries for event @p event (PcHubTrack::mode: race, free ride, else the trick events'). */
int PackMode(int event)
{
    // (round MR: a Marathon Race is a race's mode, its points run a trick event's)
    return event == kPcHubEventRace || event == kPcHubEventMarathonRace ? kPcModeRace
           : event == kPcHubEventFreeRide ? kPcModeFreeRide
           : event == kPcHubEventBigAir ? kPcModeBigAir : kPcModeFreestyle;
}

} // namespace

int PcHubCourseCount(void)
{
    return kCourseCount;
}

const PcHubCourse* PcHubCourseAt(int i)
{
    return i >= 0 && i < kCourseCount ? &kCourses[i] : 0;
}

int PcHubCourseIndex(const PcHubTrack& t)
{
    if (t.pack >= 0)
        return -1;
    int first = -1;
    for (int i = 0; i < kCourseCount; i++) {
        if (kCourses[i].location != t.location)
            continue;
        if (kCourses[i].type == t.type)
            return i;
        if (first < 0)
            first = i;
    }
    return first;
}

const char* PcHubCourseTitle(const PcHubTrack& t)
{
    int i = PcHubCourseIndex(t);
    if (i >= 0 && kCourses[i].title)
        return kCourses[i].title;
    const char* own = PcHubLocationName(t.location);
    return own && own[0] ? own : t.title;
}

const char* PcHubTypeName(int type)
{
    return type >= 0 && type < kPcHubTypeCount ? kTypes[type].name : "Race";
}

const char* PcHubTypeKey(int type)
{
    return type >= 0 && type < kPcHubTypeCount ? kTypes[type].key : "race";
}

int PcHubTypeOfKey(const char* key)
{
    for (int i = 0; key && i < kPcHubTypeCount; i++)
        if (!strcmp(key, kTypes[i].key))
            return i;
    return -1;
}

const char* PcHubModeName(int mode)
{
    static const char* const kNames[kPcHubModeCount] = {"Race", "Jam", "Showoff", "Free Ride"};
    return mode >= 0 && mode < kPcHubModeCount ? kNames[mode] : "Race";
}

const char* PcHubModeKey(int mode)
{
    static const char* const kKeys[kPcHubModeCount] = {"race", "jam", "showoff", "freeride"};
    return mode >= 0 && mode < kPcHubModeCount ? kKeys[mode] : "race";
}

int PcHubCourseDefaultMode(int row)
{
    const PcHubCourse* c = PcHubCourseAt(row);
    if (!c)
        return -1;
    if (c->modes & (1u << kTypes[c->type].mode))
        return kTypes[c->type].mode;
    for (int m = 0; m < kPcHubModeCount; m++)
        if (c->modes & (1u << m))
            return m;
    return -1;
}

int PcHubModeEvent(int type, int mode)
{
    if (type < 0 || type >= kPcHubTypeCount || mode < 0 || mode >= kPcHubModeCount)
        return -1;
    return kTypes[type].event[mode];
}

int PcHubLobbyMode(const PcHubTrack& t, const PcHubRules& r)
{
    int event = PcHubTrackEvent(t);
    if (event == kPcHubEventFreeRide)
        return kPcHubModeFreeRide;
    if (PcHubEventTrick(event))
        return r.format == kPcHubFormatShowoff ? kPcHubModeShowoff : kPcHubModeJam;
    return kPcHubModeRace;
}

void PcHubCourseTrack(int row, int mode, PcHubTrack* t)
{
    memset(t, 0, sizeof *t);
    t->pack = -1;
    const PcHubCourse* c = PcHubCourseAt(row);
    if (!c)
        return;
    t->location = c->location;
    t->type = c->type;
    int event = PcHubModeEvent(c->type, mode);
    t->mode = PackMode(event >= 0 ? event : kPcHubEventRace);
    snprintf(t->title, sizeof t->title, "%s", PcHubCourseTitle(*t));
}

const char* PcHubModeLabel(int type, int mode, char* buf, int size)
{
    int event = PcHubModeEvent(type, mode);
    if (event >= 0 && PcHubEventTrick(event))       // a trick event's format beside it ("Big Air Showoff")
        snprintf(buf, size, "%s %s", PcHubEventName(event), PcHubModeName(mode));
    else
        snprintf(buf, size, "%s", PcHubModeName(mode));
    return buf;
}

int PcHubModePlayable(int mode, int riders, char* why, int size)
{
    if (mode == kPcHubModeShowoff && riders > kPcHubShowoffRiders) {     // the service refuses it too (409)
        if (why)
            snprintf(why, size, "Showoff is 1v1: this lobby has %d riders.", riders);
        return 0;
    }
    if (why && size > 0)
        why[0] = 0;
    return 1;
}

// ---- round LB3: a match's leaderboard (docs/online/LEADERBOARDS.md section 1; the service's board_of) ----

const char* PcHubLocationCode(int location)
{
    static const char* const kCodes[] = {"ARA1", "BRA2", "CRA3", "DRA4", "ERA5", "ASS1", "DSS2", "ESS3", "ABA1",
                                         "CBA2", "EBA3", "BHP1", "CHP2", "EHP3", "ABC1", "DBC2", "EBC3"};
    return location >= 0 && location < (int)(sizeof kCodes / sizeof kCodes[0]) ? kCodes[location] : "";
}

int PcHubBoardIdOf(const PcHubTrack& t, int format, char* out, int size)
{
    if (size > 0)
        out[0] = 0;
    int event = PcHubTrackEvent(t);
    const char* code = PcHubLocationCode(t.location);
    // no board: a Track Packs track (alpha A7), Free Ride (no objective); round LE (the user, 2026-12-11): a Showoff's
    // runs go on its event's Jam board, the format only tags their rows
    (void)format;
    if (t.pack >= 0 || event == kPcHubEventFreeRide || !code[0])
        return 0;
    int n = snprintf(out, size, "%s-%s", PcHubEventKey(event), code);
    for (int i = (int)strlen(PcHubEventKey(event)) + 1; i < n && i < size; i++)
        out[i] = (char)(out[i] >= 'A' && out[i] <= 'Z' ? out[i] - 'A' + 'a' : out[i]);
    return 1;
}
