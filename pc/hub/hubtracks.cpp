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
// service's twin is tools/online/ssx3hub/courses.py's COURSES, TYPE_EVENTS (the same rows, the same order): change both
// together; `hub_stub.py --self-test` reads this file and compares.
//   - A row with no modes is not listed: a track that cannot be played online yet is hidden, not greyed.
//   - The rows of a type follow the peaks' order (the game's own: cBELibrary_locationDB's segmentID); the types' order
//     is the browser's (PcHubTrackType).
//   - Round FC (fork issue #27): Free Ride on every course's row (the course's gate to its finish, again and again;
//     MODES_ONLINE.md section 17). Round MR (#24) adds the Marathon rows and kTypes' Marathon events; their titles
//     are the 2003 game's names for its peak runs (round MR2: "Peak 1 Race" .. "All Peak Jam"). A new event
//     also needs PcHubEventKind, the stub's EVENT_CODES and the race server's own check (pc/net/format.cpp
//     CourseRuns).
//   - Round TO (alpha A7; HUB.md section 47): the hub's Track Packs tracks (GET /v1/me's `tracks`, its catalogue of
//     the packs its race servers mount) are rows past the table's, of type Track Packs (kPcHubTypePack: Race, Jam and
//     Showoff on its Slopestyle, Free Ride), each with its pack, engine, content hash and what this PC lacks for it.
//     Round BC1: a course of another kind (pc/tracks/packs.cpp kCourseKinds) is a row of that type, with its events:
//     both games' Untracked Backcountry, SSX Tricky's Trick Tutorial Big Air (PcHubPackType).
//     The browser lists them under their game's tab. This PC's own pack tracks and their hashes (from the packs'
//     manifests) go to the hub as PUT /v1/me/tracks (PcHubInstalledTracks).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hub.h"
#include "hubui.h"
#include "../net/track.h"
#include "../tracks/packman.h"
#include "../tracks/packs.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/savefs.h"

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
    // round TO (alpha A7): a Track Packs track: its race, its Slopestyle as Jam or Showoff, its Free Ride
    {"Track Packs", "pack", kPcHubModeRace,
     {kPcHubEventRace, kPcHubEventSlopestyle, kPcHubEventSlopestyle, kPcHubEventFreeRide}},
};

/** Round TO: the hub's Track Packs tracks (PcHubSetPacks) and their rows past kCourses. */
PcHubPackTrack gPacks[kPcHubPackTracksMax];
PcHubCourse gPackRows[kPcHubPackTracksMax];
int gPackCount;

} // namespace

int PcHubPackType(const char* engine)
{
    const int kind = PcPacksCourseKind(engine);
    return kind == kPcCourseBackcountry ? kPcHubTypeBackcountry : kind == kPcCourseBigAir ? kPcHubTypeBigAir
                                                                                          : kPcHubTypePack;
}

namespace {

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
    return kCourseCount + gPackCount;
}

const PcHubCourse* PcHubCourseAt(int i)
{
    return i >= 0 && i < kCourseCount ? &kCourses[i]
           : i >= kCourseCount && i < kCourseCount + gPackCount ? &gPackRows[i - kCourseCount] : 0;
}

const PcHubPackTrack* PcHubCoursePack(int i)
{
    return i >= kCourseCount && i < kCourseCount + gPackCount ? &gPacks[i - kCourseCount] : 0;
}

void PcHubSetPacks(const PcHubPackTrack* t, int n)
{
    gPackCount = n < 0 ? 0 : n > kPcHubPackTracksMax ? kPcHubPackTracksMax : n;
    for (int i = 0; i < gPackCount; i++) {
        gPacks[i] = t[i];
        PcHubCourse c = {kPcTracksLocation, PcHubPackType(t[i].engine), 0, t[i].modes, gPacks[i].title};
        gPackRows[i] = c;
    }
}

int PcHubPackCount(void)
{
    return gPackCount;
}

const PcHubPackTrack* PcHubPackOf(const PcHubTrack& t)
{
    for (int i = 0; t.pack >= 0 && i < gPackCount; i++)
        if (gPacks[i].pack == t.pack && !strcmp(gPacks[i].engine, t.engine))
            return &gPacks[i];
    return 0;
}

int PcHubCourseIndex(const PcHubTrack& t)
{
    if (t.pack >= 0) {                  // round TO: a Track Packs track's row past the table's
        const PcHubPackTrack* p = PcHubPackOf(t);
        return p ? kCourseCount + (int)(p - gPacks) : -1;
    }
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
    if (i >= 0 && PcHubCourseAt(i)->title)
        return PcHubCourseAt(i)->title;
    if (t.pack >= 0)                    // round TO: a Track Packs track the hub no longer lists: its own title
        return t.title;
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
    if (const PcHubPackTrack* p = PcHubCoursePack(row)) {      // round TO: a Track Packs track
        t->pack = p->pack;
        snprintf(t->engine, sizeof t->engine, "%s", p->engine);
    }
    t->location = c->location;
    t->type = t->pack >= 0 ? (int)kPcHubTypePack : c->type;     // (round BC1: the wire's; the row has its kind's type)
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
    // no board: Free Ride (no objective); round LE (the user, 2026-12-11): a Showoff's runs go on its event's Jam
    // board, the format only tags their rows. Round TO: a Track Packs track's boards are its conversion's,
    // "<event>-<game>-<the content hash's first 12 hex digits>" (the service's pack_board_id)
    (void)format;
    if (event == kPcHubEventFreeRide)
        return 0;
    if (t.pack >= 0) {
        const PcHubPackTrack* p = PcHubPackOf(t);
        if (!p || strlen(p->hash) < 12 || (t.pack != kPcPackSsx && t.pack != kPcPackTricky))
            return 0;
        snprintf(out, size, "%s-%s-%.12s", PcHubEventKey(event), t.pack == kPcPackSsx ? "ssx" : "tricky", p->hash);
        return 1;
    }
    if (!code[0])
        return 0;
    int n = snprintf(out, size, "%s-%s", PcHubEventKey(event), code);
    for (int i = (int)strlen(PcHubEventKey(event)) + 1; i < n && i < size; i++)
        out[i] = (char)(out[i] >= 'A' && out[i] <= 'Z' ? out[i] - 'A' + 'a' : out[i]);
    return 1;
}

// ---- round TO (alpha A7): this PC's Track Packs tracks for the hub (PUT /v1/me/tracks) ----

namespace {

/** The installed tracks' text (PcHubInstalledTracks) and what it was made from. */
char gInstalled[kPcHubInstalledMax];
unsigned int gInstalledGen = ~0u;
int gInstalledCount = -1;
int gInstalledListed;

/**
 * The content hash of pack track @p engine in its pack's manifest (mount @p mount's folder: manifest.json beside its
 * DATA, as tools/tracks/convert_pack.py writes it), its first kPcHubPackHashHex hex digits into @p hex. @return 1
 */
int ManifestHash(int mount, const char* engine, char* hex)
{
    const char* dir = PlatOverlayMountDir(mount);
    if (!dir)
        return 0;
    char path[1100], key[24];
    snprintf(path, sizeof path, "%s" SAVEFS_SEP "manifest.json", dir);
    unsigned char* data = 0;
    unsigned int size = 0;
    if (SaveFsReadAll(path, &data, &size) < 0 || !data)
        return 0;
    // the writer's own layout (json.dumps, sorted keys): "tracks": {"<ENGINE>": {"clock": .., "files": {..},
    // "hash": "<64 hex>", ...}}; the files' keys are "<ENGINE>.JSON" ..., so the first "hash" after the key is its
    char* text = (char*)realloc(data, size + 1);
    int ok = 0;
    if (text) {
        text[size] = 0;
        snprintf(key, sizeof key, "\"%s\": {", engine);
        const char* at = strstr(text, key);
        const char* h = at ? strstr(at, "\"hash\": \"") : 0;
        if (h) {
            h += 9;
            int n = 0;
            while (n < kPcHubPackHashHex && ((h[n] >= '0' && h[n] <= '9') || (h[n] >= 'a' && h[n] <= 'f')))
                n++;
            if (n == kPcHubPackHashHex) {
                memcpy(hex, h, n);
                hex[n] = 0;
                ok = 1;
            }
        }
    }
    free(text ? text : (char*)data);
    return ok;
}

} // namespace

const char* PcHubInstalledTracks(int* count)
{
    int n = PcPacksScan();
    unsigned int gen = PcPackmanGeneration();
    if (gen != gInstalledGen || n != gInstalledCount) {
        gInstalledGen = gen, gInstalledCount = n;
        int len = 0, listed = 0, hashed = 0;
        gInstalled[0] = 0;
        for (int p = 0; p < kPcPackCount; p++) {
            for (int i = 0; i < PcPacksCount(p); i++) {
                const PcPackTrack* t = PcPacksTrack(p, i);
                char path[48], hex[kPcHubPackHashHex + 1] = "";
                snprintf(path, sizeof path, "/DATA/WORLDS/%s.JSON", t->engine);
                if (!ManifestHash(PlatOverlayMountOf(path), t->engine, hex)) {
                    // a mount with no manifest (the dev flow's SSX3_MOUNTS of a course's own folder): hashed here,
                    // as the race's check does (pc/net/track.cpp; about 50 MB, once per change of the packs)
                    unsigned char h[kPcTrackHashBytes];
                    if (!PcNetTrackHash(t->engine, h, 0, 0))
                        continue;
                    for (int k = 0; k < kPcHubPackHashHex / 2; k++)
                        snprintf(hex + 2 * k, 3, "%02x", h[k]);
                    hashed++;
                }
                int w = snprintf(gInstalled + len, sizeof gInstalled - len, "%s\"%s\":\"%s\"", listed ? "," : "",
                                 t->engine, hex);
                if (w < 0 || len + w >= (int)sizeof gInstalled - 1)
                    break;
                len += w, listed++;
            }
        }
        HostLog("hub", "tracks: %d Track Packs tracks here for the hub (%d hashed here, the rest from manifests)",
                listed, hashed);
        gInstalledCount = n;
        gInstalledListed = listed;
    }
    if (count)
        *count = gInstalledListed;
    return gInstalled;
}

const char* PcHubNeedsFix(int needs, const PcHubTrack& t, char* out, int size)
{
    const char* pack = t.pack >= 0 ? PcPacksName(t.pack) : "its Track Pack";
    if (needs == kPcHubNeedsUpdate)
        snprintf(out, size, "Your %s pack needs updating: open the SSX3+ launcher to update it.", pack);
    else if (needs)
        snprintf(out, size, "You need %s for %s: add it in the SSX3+ launcher.", pack, t.title);
    else if (size > 0)
        out[0] = 0;
    return out;
}
