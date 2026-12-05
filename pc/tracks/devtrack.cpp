// pc/tracks/devtrack.cpp: the development track selector (track import round T0a, notes/tracks/T0.md). Host build
// only.
//
// SSX3_DEV_TRACK=<name> (a development switch, not a setting): Snow Jam's own record (location 0, ARA1) loads the world
// data/worlds/<name>.big instead of BAM.BIG. Everything else about the event stays retail: its sections come from the
// location map, its scripts from fileName "ARA1". cGame::loadTrack opens "data/worlds/" + bigfileName + ".big" and
// cWorld_load reads that big's members "data/worlds/<bigfileName>.sdb" / ".ssb", so the big must name its members
// after itself (T0a's copy of BAM.BIG: tools/tracks/t0_devcopy.py). The big is served by the file overlay
// (SSX3_MOUNTS, host/plat/overlay.h); the selector checks the file table holds it and otherwise leaves the record
// alone. The write happens once, at the disc's listing during boot, before any event can load: a data change only.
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

extern tBELocationDB cBELibrary_locationDB[];   // the 23 location records (beintnewrace.h's note: 0x0043D950)

/** The location whose record the selector repoints: Snow Jam (ARA1), BAM's first event. */
static const int kDevLocation = 0;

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

extern "C" void PcTracksOnFileList(void)
{
    const char* name = getenv("SSX3_DEV_TRACK");
    tBELocationDB* rec = &cBELibrary_locationDB[kDevLocation];
    char path[64];
    int mount;

    if (!name || !*name)
        return;
    if (!IsEngineName(name)) {
        HostLog("tracks", "SSX3_DEV_TRACK=%s: not an engine name (1-15 of A-Z a-z 0-9 _); ignored", name);
        return;
    }
    strcpy(path, "/DATA/WORLDS/");
    strcat(path, name);
    strcat(path, ".BIG");
    mount = PlatOverlayMountOf(path);
    if (!mount) {
        HostLog("tracks", "SSX3_DEV_TRACK=%s: no mount serves %s; %s keeps %s", name, path, rec->fileName,
                rec->bigfileName);
        return;
    }
    HostLog("tracks", "dev track: location %d (%s) loads data/worlds/%s.big (mount %d) instead of %s.big",
            kDevLocation, rec->fileName, name, mount, rec->bigfileName);
    strcpy(rec->bigfileName, name);
}
