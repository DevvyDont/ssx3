// pc/tracks/devtrack.cpp: the development track selector (track import rounds T0a, T0b, T2C; notes/tracks/T0.md).
// Host build only.
//
// SSX3_DEV_TRACK=<engine name> (a development switch, not a setting; the FE rows come after decision D6): every event
// at Snow Jam (location 0, the host event) runs through the virtual location 22 instead (pc/tracks/location.cpp),
// loading a world big. cGame::loadTrack opens "data/worlds/" + bigfileName + ".big" and cWorld_load reads that big's
// members "data/worlds/<world>.sdb" / ".ssb", so a big names its members after itself (tools/tracks/compile.py --name,
// t0_devcopy.py --name). The bigs are served by the file overlay (SSX3_MOUNTS, host/plat/overlay.h).
// One world per event mode (round T2C, notes/tracks/COMPILER.md 7.6): a T2 world cannot hide objects per event, so a
// track whose objects differ by mode is compiled once per mode (compile.py --modes). At the game module's start the
// event's game mode picks <name>_F (free ride and the two challenges), <name>_R (race) or <name>_S (slopestyle, big
// air, half pipe), else <name> itself (a world for every mode).
// The selector never falls back to retail Snow Jam (round T2C): a malformed setting, no mount serving any of the
// worlds, a big without its two members, or an event whose mode has no world stops the game (HostFatal: the message
// ends the log; play\ssx3_track.bat shows it).
// Location 22 gets: bigfileName = the world; fileName = the name (the records' key, pc/tracks/results.cpp);
// locationName = SSX3_DEV_TRACK_TITLE (else the name); the host record's short name, peak, type and difficulty; script
// id -1 (as the debug track: no script names it); the host's mode map entry; and the map row SSX3_DEV_TRACK_ROW:
//  - "host" (the default): the host location's sections, sky and transport (Snow Jam: BE 0, 37, 40, sky 44, transport
//    43), the T0b gate's form;
//  - "dbg": one course section BE 49 (bound to the world's section named dbg, else to world section 0), the host's
//    sky, no transport. A diagnostic only: BE 49 is 22 or more, so cAI::swaploadInjectedPathFile refuses the
//    course's path file, the riders find no start point and the load faults (T0.md 8). An imported course binds a
//    retail event section's BE id instead (0-16, by its name in the world);
//  - "S1,S2,.../SKY/TRANSPORT": explicit BE ids (1-6 sections; -1 for no sky or no transport), e.g. "0,37,40/44/-1".
// SSX3_DEV_TRACK_FILE=<name> (a diagnostic): location 22's fileName, so the event data keyed by it (scripts, filter
// table, avalanche, cameras) is a retail location's (ARA1) while the world stays the dev track's.
// SSX3_DEV_TRACK_RACES=N (a test switch): only the first N game modules at Snow Jam go through location 22; later
// ones are retail Snow Jam again (a race after a track's, in the same process: T0.md 7).
// Round T0a's form (Snow Jam's own record repointed) is gone: the track never touches a retail record.
// The world's pools are set here too, at boot (PcTracksPoolsInit, pc/tracks/pools.cpp), track or not.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/beintnewrace.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" long strtol(const char* s, char** end, int base);

extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (beintnewrace.h's note: 0x0043D950)

/** One row of cSectionMan_mLocationMap / cSectionMan_mLocationModeMap (as pc/tracks/location.cpp). */
struct DevMapRow {
    int LocationID, iNumSection, iBESkySectionID, iBETransportSectionID, iBESectionID[6];
};
struct DevModeEntry {
    int LocationID, Mode;
};
extern DevMapRow cSectionMan_mLocationMap[];
extern DevModeEntry cSectionMan_mLocationModeMap[];

/** The event whose races the dev track takes over: Snow Jam (ARA1), BAM's first event. */
static const int kDevHost = 0;
/** BE section 49: the debug track's one section, named "dbg". */
static const int kDevDbgSection = 49;
/** The world kinds by event mode: the suffix of <name>_<suffix>, compile.py's --modes, what the log calls it. */
static const struct {
    char suffix;
    const char* modes;
    const char* what;
} kDevKinds[] = {{'F', "freeride", "free ride"}, {'R', "race", "race"}, {'S', "freestyle", "slopestyle"}};
enum { kDevKindCount = 3 };
/** The longest BIGF directory the check reads (the compiler writes 90 bytes, a BAM copy under 0x800). */
enum { kDevBigDirMax = 0x4000 };

/** The dev track, once the boot's file listing found its worlds. */
static struct {
    int ok;
    int races;              // SSX3_DEV_TRACK_RACES (0: every one)
    int taken;              // game modules entered through location 22 so far
    char worlds[kDevKindCount][16];     // the world per kind (kDevKinds): <name>_<suffix>, else <name>; "" = none
    PcTrackLocation loc;
} sDev;

/** 1 when @p name is an engine name: 1 to 15 characters of [A-Za-z0-9_] (PLAN.md 2.3), so it fits bigfileName. */
static int IsEngineName(const char* name)
{
    int n = 0;
    for (; name[n]; n++) {
        char c = name[n];
        if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'))
            return 0;
    }
    return n >= 1 && n < (int)sizeof cBELibrary_locationDB[0].bigfileName;
}

/** Parses an explicit row "S1,S2,.../SKY/TRANSPORT" into @p t. @return 1, or 0 when it is malformed */
static int ParseRow(const char* text, PcTrackLocation* t)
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

/** A big-endian u32 (the BIGF directory's words). */
static unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

/** 1 when @p a equals @p b ignoring ASCII case. */
static int SameName(const char* a, const char* b)
{
    for (;; a++, b++) {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
        if (!x)
            return 1;
    }
}

/**
 * Checks the mounted big @p path (mount @p mount) before any event loads it: a BIGF directory holding cWorld_load's
 * two members, "data/worlds/<world>.sdb" and ".ssb", inside the file. Anything else would fault or hang in the load
 * with no word of why, so it stops the game here (HostFatal) with what to do.
 */
static void CheckWorldBig(const char* world, const char* path, int mount)
{
    static unsigned char dir[kDevBigDirMax];
    unsigned int size = 0;
    char want[2][48];
    int found = 0;

    snprintf(want[0], sizeof want[0], "data/worlds/%s.sdb", world);
    snprintf(want[1], sizeof want[1], "data/worlds/%s.ssb", world);
    for (char* c = want[0]; c < want[0] + sizeof want; c++)    // as the compiler writes them (any case matches)
        *c = *c >= 'A' && *c <= 'Z' ? (char)(*c + 32) : *c;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        HostFatal("tracks", "SSX3_DEV_TRACK: %s (mount %d, %u bytes) is not a BIGF world big: compile the track "
                  "with tools/tracks/compile.py (notes/tracks/COMPILER.md)", path, mount, size);
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (count < 2 || hsize < 16 || hsize > kDevBigDirMax || hsize > size ||
        PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        HostFatal("tracks", "SSX3_DEV_TRACK: %s (mount %d): a malformed BIGF directory (%u members, %u bytes)", path,
                  mount, count, hsize);
    for (unsigned int i = 0, o = 16; i < count; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            HostFatal("tracks", "SSX3_DEV_TRACK: %s (mount %d): member %u runs past the BIGF directory", path, mount,
                      i);
        unsigned int off = Be32(dir + o), len = Be32(dir + o + 4);
        for (int k = 0; k < 2; k++) {
            if (!SameName((const char*)dir + at, want[k]))
                continue;
            if (len == 0 || off > size || len > size - off)
                HostFatal("tracks", "SSX3_DEV_TRACK: %s (mount %d): %s lies outside the file (%u + %u of %u bytes)",
                          path, mount, want[k], off, len, size);
            found |= 1 << k;
        }
        o = end + 1;
    }
    if (found != 3)
        HostFatal("tracks", "SSX3_DEV_TRACK: %s (mount %d) holds no %s: a world big names its members after itself "
                  "(tools/tracks/compile.py --name %s)", path, mount, want[found & 1 ? 1 : 0], world);
}

/** The game mode's world kind (kDevKinds): race, freestyle (slopestyle, big air, half pipe), else free ride. */
static int KindOf(int gameMode)
{
    if (gameMode == kGAMEMODE_RACE)
        return 1;
    if (gameMode >= kGAMEMODE_SLOPESTYLE && gameMode <= kGAMEMODE_HALFPIPE)
        return 2;
    return 0;
}

extern "C" void PcTracksOnFileList(void)
{
    const char* name = getenv("SSX3_DEV_TRACK");
    const char* rowText = getenv("SSX3_DEV_TRACK_ROW");
    const char* title = getenv("SSX3_DEV_TRACK_TITLE");
    const char* mounts = getenv("SSX3_MOUNTS");
    const tBELocationDB* host = &cBELibrary_locationDB[kDevHost];
    const DevMapRow* hostRow = &cSectionMan_mLocationMap[kDevHost];
    PcTrackLocation* t = &sDev.loc;
    char path[64], world[24];
    int plain = 0, any = 0;

    PcTracksPoolsInit();
    if (!name || !*name)
        return;
    if (!IsEngineName(name))
        HostFatal("tracks", "SSX3_DEV_TRACK=%s: not an engine name (1-15 of A-Z a-z 0-9 _)", name);
    memset(&sDev, 0, sizeof sDev);
    for (int k = -1; k < kDevKindCount; k++) {      // -1: the name itself, a world for every mode
        if (k < 0)
            snprintf(world, sizeof world, "%s", name);
        else
            snprintf(world, sizeof world, "%s_%c", name, kDevKinds[k].suffix);
        if (!IsEngineName(world))
            continue;                               // no room for the suffix: <name> only
        snprintf(path, sizeof path, "/DATA/WORLDS/%s.BIG", world);
        int mount = PlatOverlayMountOf(path);
        if (!mount)
            continue;
        CheckWorldBig(world, path, mount);
        HostLog("tracks", "dev track %s: %s (mount %d) for %s", name, path, mount, k < 0 ? "every mode" :
                kDevKinds[k].what);
        if (k < 0)
            plain = 1;
        else
            strcpy(sDev.worlds[k], world);
        any = 1;
    }
    if (!any)
        HostFatal("tracks", "SSX3_DEV_TRACK=%s: no mount serves /DATA/WORLDS/%s.BIG nor its %s_F / _R / _S.BIG "
                  "(SSX3_MOUNTS=%s): stopped, not falling back to retail Snow Jam", name, name, name,
                  mounts ? mounts : "unset: the save folder's mounts.txt");
    for (int k = 0; k < kDevKindCount; k++)
        if (!sDev.worlds[k][0] && plain)
            strcpy(sDev.worlds[k], name);
    memset(t, 0, sizeof *t);
    strcpy(t->engine, name);
    const char* file = getenv("SSX3_DEV_TRACK_FILE");     // a diagnostic: a retail location's event data
    if (file && *file && !IsEngineName(file))
        HostFatal("tracks", "SSX3_DEV_TRACK_FILE=%s: not an engine name", file);
    strcpy(t->file, file && *file ? file : name);
    strncpy(t->title, title && *title ? title : name, sizeof t->title - 1);
    memcpy(t->shortName, host->shortName, sizeof t->shortName);
    t->peak = host->segmentID;
    t->type = host->type;
    t->scriptID = -1;
    t->difficulty = host->difficulty;
    t->mode = cSectionMan_mLocationModeMap[kDevHost].Mode;
    if (!rowText || !*rowText || !strcmp(rowText, "host")) {
        t->numSections = hostRow->iNumSection;
        memcpy(t->sections, hostRow->iBESectionID, sizeof t->sections);
        t->sky = hostRow->iBESkySectionID;
        t->transport = hostRow->iBETransportSectionID;
    } else if (!strcmp(rowText, "dbg")) {
        t->numSections = 1;
        t->sections[0] = kDevDbgSection;
        t->sky = hostRow->iBESkySectionID;
        t->transport = -1;
    } else if (!ParseRow(rowText, t)) {
        HostFatal("tracks", "SSX3_DEV_TRACK_ROW=%s: not host, dbg or S1,S2,.../SKY/TRANSPORT", rowText);
    }
    const char* races = getenv("SSX3_DEV_TRACK_RACES");
    if (races && *races) {
        char* end;
        sDev.races = (int)strtol(races, &end, 10);
        if (end == races || *end || sDev.races < 0)
            HostFatal("tracks", "SSX3_DEV_TRACK_RACES=%s: not a count (0 or more)", races);
    }
    sDev.ok = 1;
    HostLog("tracks", "dev track %s: %s's events run through location %d (free ride %s, race %s, slopestyle %s)", name,
            host->fileName, kPcTracksLocation, sDev.worlds[0][0] ? sDev.worlds[0] : "-",
            sDev.worlds[1][0] ? sDev.worlds[1] : "-", sDev.worlds[2][0] ? sDev.worlds[2] : "-");
}

extern "C" void PcTracksDevGameStart(void)
{
    if (!sDev.ok || cBENewRaceInterface_newRace.iLocationIdx != kDevHost)
        return;
    if (sDev.races > 0 && sDev.taken >= sDev.races) {
        HostLog("tracks", "dev track %s: %d game modules taken (SSX3_DEV_TRACK_RACES); this one is retail",
                sDev.loc.file, sDev.taken);
        return;
    }
    int mode = cBENewRaceInterface_newRace.cGameMode;
    int k = KindOf(mode);
    const char* name = getenv("SSX3_DEV_TRACK");
    if (!sDev.worlds[k][0])
        HostFatal("tracks", "dev track %s: no world for this %s event (game mode %d): mount %s_%c.BIG "
                  "(tools/tracks/compile.py --modes %s --name %s_%c) or %s.BIG; stopped, not falling back to retail "
                  "Snow Jam", name, kDevKinds[k].what, mode, name, kDevKinds[k].suffix, kDevKinds[k].modes, name,
                  kDevKinds[k].suffix, name);
    strcpy(sDev.loc.engine, sDev.worlds[k]);
    char path[64];
    snprintf(path, sizeof path, "/DATA/WORLDS/%s.BIG", sDev.loc.engine);
    PcTracksRaceLoad(sDev.loc.engine, path);
    PcTracksSkyLoad(sDev.loc.engine, path);
    if (!PcTracksEnter(&sDev.loc, kDevHost))
        HostFatal("tracks", "dev track %s: location %d not entered (the line above says why); stopped, not falling "
                  "back to retail Snow Jam", sDev.loc.engine, kPcTracksLocation);
    HostLog("tracks", "dev track %s: a %s event (game mode %d) loads %s", name, kDevKinds[k].what, mode,
            sDev.loc.engine);
    sDev.taken++;
}
