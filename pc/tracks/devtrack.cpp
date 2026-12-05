// pc/tracks/devtrack.cpp: the development track selector (track import rounds T0a, T0b; notes/tracks/T0.md). Host build
// only.
//
// SSX3_DEV_TRACK=<engine name> (a development switch, not a setting; the FE rows come after decision D6): every event
// at Snow Jam (location 0, the host event) runs through the virtual location 22 instead (pc/tracks/location.cpp),
// loading the world data/worlds/<name>.big. cGame::loadTrack opens "data/worlds/" + bigfileName + ".big" and
// cWorld_load reads that big's members "data/worlds/<name>.sdb" / ".ssb", so the big names its members after itself
// (tools/tracks/t0_devcopy.py --name). The big is served by the file overlay (SSX3_MOUNTS, host/plat/overlay.h); at
// boot the selector checks the file table holds it, and otherwise stays off.
// Location 22 gets: fileName = bigfileName = the name; locationName = SSX3_DEV_TRACK_TITLE (else the name); the host
// record's short name, peak, type and difficulty; script id -1 (as the debug track: no script names it); the host's
// mode map entry; and the map row SSX3_DEV_TRACK_ROW:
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

/** The dev track, once the boot's file listing found it. */
static struct {
    int ok;
    int races;              // SSX3_DEV_TRACK_RACES (0: every one)
    int taken;              // game modules entered through location 22 so far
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

extern "C" void PcTracksOnFileList(void)
{
    const char* name = getenv("SSX3_DEV_TRACK");
    const char* rowText = getenv("SSX3_DEV_TRACK_ROW");
    const char* title = getenv("SSX3_DEV_TRACK_TITLE");
    const tBELocationDB* host = &cBELibrary_locationDB[kDevHost];
    const DevMapRow* hostRow = &cSectionMan_mLocationMap[kDevHost];
    PcTrackLocation* t = &sDev.loc;
    char path[64];

    PcTracksPoolsInit();
    if (!name || !*name)
        return;
    if (!IsEngineName(name)) {
        HostLog("tracks", "SSX3_DEV_TRACK=%s: not an engine name (1-15 of A-Z a-z 0-9 _); ignored", name);
        return;
    }
    strcpy(path, "/DATA/WORLDS/");
    strcat(path, name);
    strcat(path, ".BIG");
    int mount = PlatOverlayMountOf(path);
    if (!mount) {
        HostLog("tracks", "SSX3_DEV_TRACK=%s: no mount serves %s; off", name, path);
        return;
    }
    memset(t, 0, sizeof *t);
    strcpy(t->engine, name);
    const char* file = getenv("SSX3_DEV_TRACK_FILE");     // a diagnostic: a retail location's event data
    strcpy(t->file, file && IsEngineName(file) ? file : name);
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
        HostLog("tracks", "SSX3_DEV_TRACK_ROW=%s: not host, dbg or S1,S2,.../SKY/TRANSPORT; off", rowText);
        return;
    }
    const char* races = getenv("SSX3_DEV_TRACK_RACES");
    sDev.races = races ? (int)strtol(races, 0, 10) : 0;
    sDev.ok = 1;
    HostLog("tracks", "dev track %s (mount %d): %s's events run through location %d", name, mount, host->fileName,
            kPcTracksLocation);
}

extern "C" void PcTracksDevGameStart(void)
{
    if (!sDev.ok || cBENewRaceInterface_newRace.iLocationIdx != kDevHost)
        return;
    if (sDev.races > 0 && sDev.taken >= sDev.races) {
        HostLog("tracks", "dev track %s: %d game modules taken (SSX3_DEV_TRACK_RACES); this one is retail",
                sDev.loc.engine, sDev.taken);
        return;
    }
    if (PcTracksEnter(&sDev.loc, kDevHost))
        sDev.taken++;
}
