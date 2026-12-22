// pc/tracks/packs.cpp: the Track Packs registry (round FE2; packs.h, docs/tracks/FE.md). Host build only.
//
// The registry reads every "/DATA/WORLDS/<engine>.JSON" the file overlay lists (one per track, written beside its
// worlds) once, on the browser's first use. A track's JSON is one flat object:
//   {"pack": "tricky", "order": 1, "engine": "TRK_GARI", "title": "Garibaldi", "description": "...",
//    "modes": ["race", "freestyle", "freeride"], "row": "0/44/-1", "picture": "/DATA/WORLDS/TRK_GARI.SSH"}
// and optionally "unbuilt": the help line for a listed mode whose world is missing (round T7G: a world the compiler
// could not build, as SSX (2000)'s Tokyo Megaplex Slopestyle).
// "engine" defaults to the file's name, "row" (the map row, as SSX3_DEV_TRACK_ROW's explicit form) to the host
// event's, "order" to the title's. A malformed file is logged and skipped, never fatal: the browser shows what it can.
// Starting a mode fills location 22 as the dev selector does (pc/tracks/devtrack.cpp), but at the pick, so the loading
// screen already reads the track's title; the front end then goes on as after a retail event (My Rules, loading).
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/be.h"
#include "be/beintnewrace.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "packs.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");

extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records
extern "C" int cBENewRaceInterface_bIsBamLocation;

/** One row of cSectionMan_mLocationMap / cSectionMan_mLocationModeMap (as pc/tracks/location.cpp). */
struct PackMapRow {
    int LocationID, iNumSection, iBESkySectionID, iBETransportSectionID, iBESectionID[6];
};
struct PackModeEntry {
    int LocationID, Mode;
};
extern PackMapRow cSectionMan_mLocationMap[];
extern PackModeEntry cSectionMan_mLocationModeMap[];

namespace {

/** The event the picks run through: Snow Jam (location 0), as the dev selector's (devtrack.cpp kDevHost). */
const int kHost = 0;
/** The largest track JSON read (bytes). */
const unsigned kJsonMax = 4096;

/** Each mode: its JSON name, its world's suffix, the game mode and event the race gets, its menu name. */
const struct {
    const char* key;
    char suffix;
    int gameMode, gameEvent;
    const char* name;           // ASCII, or a game text key ("kT_...")
    int ported;                 // 1: the port runs this kind of event on an imported track (T0.md, T5)
} kModes[kPcModeCount] = {
    {"race", 'R', kGAMEMODE_RACE, kGAMEEVENT_RACE, "Race", 1},
    {"freestyle", 'S', kGAMEMODE_SLOPESTYLE, kGAMEEVENT_SLOPESTYLE, "Slopestyle", 1},
    {"bigair", 'S', kGAMEMODE_BIGAIR, kGAMEEVENT_BIGAIR, "Big Air", 1},
    {"rival", 'R', kGAMEMODE_TIMECHALLENGE, kGAMEEVENT_RIVALTIME, "kT_TITLERivalChallenge", 1},
    {"freeride", 'F', kGAMEMODE_FREERIDE, kGAMEEVENT_FREERIDE, "Free Ride", 1},
};

/**
 * Round BC1: the imported courses that are not race courses (PcCourseKind; the user, 2026-12-22): both games' Untracked
 * is a backcountry course and SSX Tricky's Trick Tutorial a Big Air course. The kind is the port's (neither source game
 * offers these events there: docs/online/MODES_ONLINE.md 29.1), so it is named here, not read from the course. One row
 * a line, in this form (tools/online/hub_stub.py --self-test compares it with PACK_KINDS).
 */
const struct {
    const char* engine;
    int kind;
} kCourseKinds[] = {
    {"TRK_UNTRACK", kPcCourseBackcountry},
    {"OG_UNTRACK", kPcCourseBackcountry},
    {"TRK_TRICK", kPcCourseBigAir},
};

const char* const kPackKeys[kPcPackCount] = {"ssx", "tricky", "custom"};
const char* const kPackNames[kPcPackCount] = {"SSX (2000)", "SSX Tricky", "Custom"};

struct {
    int scanned;
    int count;
    PcPackTrack tracks[kPcPackMaxTracks];
    int byPack[kPcPackCount][kPcPackMaxTracks];     // indices into tracks, in each pack's order
    int packCount[kPcPackCount];
    const PcPackTrack* picked;
    int pickedMode;
    const PcPackTrack* ended;   // a pick whose game module ended (PcPacksEnded), or 0
    int endedMode;
} s;

// ---- a reader for the tracks' flat JSON objects ----

/** Finds "key": in @p json; @return the value's first character (spaces skipped), or 0. */
const char* Value(const char* json, const char* key)
{
    char want[40];
    snprintf(want, sizeof want, "\"%s\"", key);
    for (const char* p = strstr(json, want); p; p = strstr(p + 1, want)) {
        const char* q = p + strlen(want);
        while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n')
            q++;
        if (*q != ':')
            continue;
        q++;
        while (*q == ' ' || *q == '\t' || *q == '\r' || *q == '\n')
            q++;
        return q;
    }
    return 0;
}

/**
 * Copies the JSON string at @p p (its opening quote) into @p out (@p size bytes; ASCII escapes \" \\ \/ \n, other
 * escapes and non-ASCII bytes as '?'). @return the character after its closing quote, or 0 when it is not a string
 */
const char* String(const char* p, char* out, unsigned size)
{
    unsigned n = 0;
    if (!p || *p != '"')
        return 0;
    for (p++; *p && *p != '"'; p++) {
        char c = *p;
        if (c == '\\' && p[1]) {
            c = *++p;
            c = c == 'n' ? ' ' : c == '"' || c == '\\' || c == '/' ? c : '?';
        }
        if ((unsigned char)c >= 0x80 || (unsigned char)c < 0x20)
            c = (unsigned char)c < 0x20 ? ' ' : '?';
        if (n + 1 < size)
            out[n++] = c;
    }
    if (size)
        out[n] = 0;
    return *p == '"' ? p + 1 : 0;
}

/** The JSON string at "key" into @p out; 0 (and @p out untouched) when absent or not a string. */
int StringAt(const char* json, const char* key, char* out, unsigned size)
{
    char tmp[kPcPackDescMax];
    if (!String(Value(json, key), tmp, sizeof tmp))
        return 0;
    snprintf(out, size, "%s", tmp);
    return 1;
}

/** 1 when @p name is 1-13 of [A-Za-z0-9_] (an engine name with room for "_R"). */
int IsBaseName(const char* name)
{
    int n = 0;
    for (; name[n]; n++) {
        char c = name[n];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return n >= 1 && n <= 13;
}

/** Parses an explicit map row "S1,S2,.../SKY/TRANSPORT" (as devtrack.cpp's ParseRow). @return 1, or 0 */
int ParseRow(const char* text, PcTrackLocation* t)
{
    char* p = (char*)text;
    t->numSections = 0;
    for (;;) {
        char* end;
        long v = strtol(p, &end, 10);
        if (end == p || v < 0 || v > 49 || t->numSections == 6)
            return 0;
        t->sections[t->numSections++] = (int)v;
        p = end;
        if (*p != ',')
            break;
        p++;
    }
    if (*p++ != '/')
        return 0;
    char* end;
    t->sky = (int)strtol(p, &end, 10);
    if (end == p || *end != '/')
        return 0;
    p = end + 1;
    t->transport = (int)strtol(p, &end, 10);
    return end != p && *end == 0 && t->sky >= -1 && t->sky <= 49 && t->transport >= -1 && t->transport <= 49;
}

/** 1 when a mount serves /DATA/WORLDS/<engine>_<suffix>.BIG. */
int WorldMounted(const char* engine, char suffix)
{
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s_%c.BIG", engine, suffix);
    return PlatOverlayMountOf(path) != 0;
}

/** Reads the track JSON at game path @p path into a new entry. @return 1, or 0 (logged) */
int Load(const char* path)
{
    static char json[kJsonMax + 1];
    unsigned int size = 0;
    long n = PlatOverlayReadPath(path, 0, json, kJsonMax, &size);
    if (n <= 0 || size > kJsonMax)
        return HostLog("packs", "%s: unreadable or over %u bytes; skipped", path, kJsonMax), 0;
    json[n] = 0;
    if (s.count == kPcPackMaxTracks)
        return HostLog("packs", "%s: more than %d tracks; skipped", path, kPcPackMaxTracks), 0;
    PcPackTrack* t = &s.tracks[s.count];
    memset(t, 0, sizeof *t);
    const char* base = strrchr(path, '/') + 1;
    char engine[24];
    snprintf(engine, sizeof engine, "%.*s", (int)(strcspn(base, ".")), base);
    StringAt(json, "engine", engine, sizeof engine);
    if (!IsBaseName(engine))
        return HostLog("packs", "%s: engine \"%s\" is not 1-13 of A-Z a-z 0-9 _; skipped", path, engine), 0;
    snprintf(t->engine, sizeof t->engine, "%s", engine);
    if (!StringAt(json, "title", t->title, sizeof t->title))
        snprintf(t->title, sizeof t->title, "%s", engine);
    StringAt(json, "description", t->description, sizeof t->description);
    StringAt(json, "picture", t->picture, sizeof t->picture);
    StringAt(json, "unbuilt", t->unbuilt, sizeof t->unbuilt);
    char pack[16] = "custom";
    StringAt(json, "pack", pack, sizeof pack);
    t->pack = kPcPackCustom;
    for (int k = 0; k < kPcPackCount; k++)
        if (!strcmp(pack, kPackKeys[k]))
            t->pack = k;
    const char* order = Value(json, "order");
    t->order = order ? (int)strtol(order, 0, 10) : 0;
    const char* m = Value(json, "modes");
    if (m && *m == '[') {
        for (m++; m && *m && *m != ']';) {
            char mode[16];
            while (*m == ' ' || *m == ',' || *m == '\r' || *m == '\n' || *m == '\t')
                m++;
            if (*m == ']')
                break;
            m = String(m, mode, sizeof mode);
            for (int k = 0; m && k < kPcModeCount; k++)
                if (!strcmp(mode, kModes[k].key))
                    t->modes |= 1u << k;
        }
    }
    for (int k = 0; k < kPcModeCount; k++)
        if (WorldMounted(t->engine, kModes[k].suffix))
            t->worlds |= 1u << k;
    // location 22's record: the host event's, with the track's title and map row (as the dev selector's)
    const tBELocationDB* host = &cBELibrary_locationDB[kHost];
    const PackMapRow* hostRow = &cSectionMan_mLocationMap[kHost];
    PcTrackLocation* loc = &t->loc;
    snprintf(loc->engine, sizeof loc->engine, "%s", t->engine);
    snprintf(loc->file, sizeof loc->file, "%s", t->engine);
    snprintf(loc->title, sizeof loc->title, "%s", t->title);
    memcpy(loc->shortName, host->shortName, sizeof loc->shortName);
    loc->peak = host->segmentID;
    loc->type = host->type;
    loc->scriptID = -1;
    loc->difficulty = host->difficulty;
    loc->mode = cSectionMan_mLocationModeMap[kHost].Mode;
    char row[48] = "";
    StringAt(json, "row", row, sizeof row);
    if (!row[0] || !ParseRow(row, loc)) {
        if (row[0])
            HostLog("packs", "%s: row \"%s\" is not S1,S2,.../SKY/TRANSPORT; the host event's row", path, row);
        loc->numSections = hostRow->iNumSection;
        memcpy(loc->sections, hostRow->iBESectionID, sizeof loc->sections);
        loc->sky = hostRow->iBESkySectionID;
        loc->transport = hostRow->iBETransportSectionID;
    }
    HostLog("packs", "%s: %s \"%s\" (%s), modes 0x%x, worlds 0x%x%s%s", path, kPackKeys[t->pack], t->title, t->engine,
            t->modes, t->worlds, t->picture[0] ? ", picture " : "", t->picture);
    s.count++;
    return 1;
}

/** The pack order: "order", then the title. */
int Before(const PcPackTrack* a, const PcPackTrack* b)
{
    if (a->order != b->order)
        return a->order < b->order;
    return strcmp(a->title, b->title) < 0;
}

} // namespace

extern "C" int PcPacksScan(void)
{
    if (s.scanned)
        return s.count;
    s.scanned = 1;
    const char* path;
    for (int i = 0; (path = PlatOverlayPathAt(i, 0)) != 0; i++) {
        size_t n = strlen(path);
        if (n > 18 && !strncmp(path, "/DATA/WORLDS/", 13) && !strcmp(path + n - 5, ".JSON"))
            Load(path);
    }
    for (int i = 0; i < s.count; i++) {         // insertion into each pack's list, in order
        int p = s.tracks[i].pack, k = s.packCount[p]++;
        while (k > 0 && Before(&s.tracks[i], &s.tracks[s.byPack[p][k - 1]])) {
            s.byPack[p][k] = s.byPack[p][k - 1];
            k--;
        }
        s.byPack[p][k] = i;
    }
    HostLog("packs", "%d tracks: SSX (2000) %d, SSX Tricky %d, Custom %d", s.count, s.packCount[kPcPackSsx],
            s.packCount[kPcPackTricky], s.packCount[kPcPackCustom]);
    return s.count;
}

extern "C" int PcPacksCount(int pack)
{
    PcPacksScan();
    return pack >= 0 && pack < kPcPackCount ? s.packCount[pack] : 0;
}

extern "C" const PcPackTrack* PcPacksTrack(int pack, int index)
{
    if (index < 0 || index >= PcPacksCount(pack))
        return 0;
    return &s.tracks[s.byPack[pack][index]];
}

extern "C" int PcPacksCourseKind(const char* engine)
{
    for (unsigned k = 0; engine && k < sizeof kCourseKinds / sizeof kCourseKinds[0]; k++) {
        const size_t n = strlen(kCourseKinds[k].engine);
        if (!strncmp(engine, kCourseKinds[k].engine, n) && (engine[n] == 0 || (engine[n] == '_' && engine[n + 1]
                                                                               && engine[n + 2] == 0)))
            return kCourseKinds[k].kind;
    }
    return kPcCourseStandard;
}

extern "C" int PcPacksRaceKind(void)
{
    if (cBENewRaceInterface_newRace.iLocationIdx != kPcTracksLocation || !PcTracksActive())
        return kPcCourseStandard;
    return PcPacksCourseKind(cBELibrary_locationDB[kPcTracksLocation].bigfileName);
}

extern "C" const char* PcPacksName(int pack)
{
    return pack >= 0 && pack < kPcPackCount ? kPackNames[pack] : "";
}

extern "C" const char* PcPacksModeName(int mode)
{
    static char id[kPcModeCount][12];
    if (mode < 0 || mode >= kPcModeCount)
        return "";
    if (strncmp(kModes[mode].name, "kT_", 3))
        return kModes[mode].name;
    snprintf(id[mode], sizeof id[mode], "@%08x", (unsigned)GetHashValue32(kModes[mode].name));
    return id[mode];
}

extern "C" const char* PcPacksModeLabel(int mode)
{
    // the game's English for the "kT_" names (pc/ui draws ASCII only): kT_TITLERivalChallenge's "Rival Challenge"
    static const char* const kLabels[kPcModeCount] = {"Race", "Slopestyle", "Big Air", "Rival Challenge", "Free Ride"};
    return mode >= 0 && mode < kPcModeCount ? kLabels[mode] : "";
}

extern "C" const char* PcPacksTrackModeLabel(const PcPackTrack* t, int mode)
{
    if (t && PcPacksCourseKind(t->engine) == kPcCourseBackcountry) {
        if (mode == kPcModeFreestyle)
            return "Backcountry Jam";
        if (mode == kPcModeRival || mode == kPcModeRace)
            return "Backcountry Race";
    }
    return PcPacksModeLabel(mode);
}

extern "C" int PcPacksModeReady(const PcPackTrack* t, int mode, const char** why)
{
    const char* no = 0;
    if (!t || mode < 0 || mode >= kPcModeCount || !(t->modes >> mode & 1))
        no = "This track has no such event.";
    else if (!kModes[mode].ported)
        no = "Not available yet on imported tracks.";
    else if (!(t->worlds >> mode & 1))
        no = t->unbuilt[0] ? t->unbuilt : "Its world is not built: run tools/pc/play.sh with your disc.";
    if (why)
        *why = no;
    return no == 0;
}

extern "C" int PcPacksStart(const PcPackTrack* t, int mode)
{
    if (!PcPacksModeReady(t, mode, 0))
        return 0;
    cBENewRaceInterface* race = (cBENewRaceInterface*)cBE::getBE()->getInterface(0);
    PcTrackLocation loc = t->loc;
    snprintf(loc.engine, sizeof loc.engine, "%s_%c", t->engine, kModes[mode].suffix);
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.BIG", loc.engine);
    PcTracksRaceLoad(loc.engine, path);
    PcTracksSkyLoad(loc.engine, path);  // the sky's clear colour (R4), as the dev selector loads it
    int gameMode = kModes[mode].gameMode, gameEvent = kModes[mode].gameEvent;
    if (mode == kPcModeFreestyle && (PcPacksCourseKind(t->engine) == kPcCourseBackcountry
                                     || PcTracksShowoffClock() == 0)) {
        // a backcountry course (Untracked; round BC1), or any other with no Showoff clock, runs SSX 3's Happiness Jam
        // (round T5F4; FREESTYLE.md 3.2, 7.3)
        gameMode = kGAMEMODE_PNTSCHALLENGE;
        gameEvent = kGAMEEVENT_RIVALPOINTS;
    }
    // as the map's event accept (cUITemplate_MAP_onWidgetEvent, style 0): the location, BAM, the mode and event
    cBENewRaceInterface_newRace.iLocationIdx = kHost;
    cBENewRaceInterface_bIsBamLocation = 1;
    if (!race->setGameMode(gameMode))
        HostLog("packs", "%s: game mode %d not allowed on game path %d; set directly", loc.engine, gameMode,
                cBENewRaceInterface_newRace.cGamePath),
            cBENewRaceInterface_newRace.cGameMode = (signed char)gameMode;
    race->setGameEvent(gameEvent);
    race->submit();
    if (!PcTracksEnter(&loc, kHost))
        return HostLog("packs", "%s: location %d not entered", loc.engine, kPcTracksLocation), 0;
    s.picked = t;
    s.pickedMode = mode;
    s.ended = 0;
    HostLog("packs", "picked %s \"%s\": %s (game mode %d, event %d, game path %d) loads %s", PcPacksName(t->pack),
            t->title, kModes[mode].key, gameMode, gameEvent,
            cBENewRaceInterface_newRace.cGamePath, loc.engine);
    return 1;
}

extern "C" const PcPackTrack* PcPacksPicked(int* mode)
{
    if (s.picked && !PcTracksActive()) {        // the game module ended (hook fe_start left location 22)
        s.ended = s.picked;
        s.endedMode = s.pickedMode;
        s.picked = 0;
    }
    if (mode)
        *mode = s.pickedMode;
    return s.picked;
}

extern "C" const PcPackTrack* PcPacksEnded(int* mode)
{
    PcPacksPicked(0);
    const PcPackTrack* t = s.ended;
    if (mode)
        *mode = s.endedMode;
    s.ended = 0;
    return t;
}

extern "C" void PcPacksCancel(void)
{
    if (!PcPacksPicked(0))
        return;
    HostLog("packs", "pick of \"%s\" dropped", s.picked->title);
    s.picked = 0;
    PcTracksLeave();
}
