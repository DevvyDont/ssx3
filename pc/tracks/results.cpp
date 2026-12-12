// pc/tracks/results.cpp: an imported track's results, kept out of the retail save (track import round T0b; PLAN.md
// 2.5, docs/tracks/LOCATION22.md). Host build only.
//
// The retail save never sees an imported track: hook track_save skips each location-keyed save write for location 22
// while a track holds it (pc/tracks/location.cpp), and cGameModeMan::raceFinish already skips stats, rankings and
// rewards for locations 17 and up. The track's own records go to <save folder>/pc/tracks.txt (hook track_finish, at
// raceFinish): a versioned text file, one line per record, the best five per (slug, ruleset, sim id, event, mode),
// written whole and atomically (SaveFsWriteAtomic). The slug, ruleset and sim id come with packages (T1, PLAN.md 6);
// the dev track's are "dev.<engine name>", 0 and 0.
//
//   # SSX 3 PC: imported-track records (pc/tracks/results.cpp)
//   version 1
//   record <slug> <ruleset> <sim id> <event> <mode> <character> <score> <name>
// The score is the game's (uiFinalScores): race ticks for timed modes (race, time challenge: lower is better), points
// otherwise.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "pc_hook.h"
#include "tracks.h"

extern tBELocationDB cBELibrary_locationDB[];
extern cBERaceDB cBELibrary_raceDB;
int cBELibrary_getProfileIndex(int index);              // be/belibrary: a rider's profile (0, 1 humans; 2 computers)
signed char cBELibrary_getCharacterID(int index);
extern "C" void free(void* p);                         // not <stdlib.h> (common.h's ulong)
extern "C" void* malloc(unsigned long size);

enum { kMaxRecords = 512, kKeep = 5 };

/** One record line. */
struct Record {
    char slug[64];
    int ruleset;
    unsigned int simId;
    int event, mode, character;
    unsigned int score;
    char name[16];
};

static Record sRec[kMaxRecords];
static int sNumRec;
static int sLoaded;
static unsigned int sSkipped[kPcTrackSaveSites];

static const char* const kSiteName[kPcTrackSaveSites] = {"rider bests", "top-5 tables", "ranking", "visited bit",
                                                         "collect-pool bits"};

extern "C" void PcTracksNoteSkippedSave(int site)
{
    if (site < 0 || site >= kPcTrackSaveSites)
        return;
    if (!sSkipped[site]++)
        HostLog("tracks", "%s for location %d kept out of the retail save", kSiteName[site], kPcTracksLocation);
}

/** The records file: <save folder>/pc/tracks.txt (in @p path, @p n bytes). */
static void FilePath(char* path, unsigned int n)
{
    snprintf(path, n, "%s/pc/tracks.txt", SaveFsRoot());
}

/** Reads the records file once (a missing file is no records; lines it does not know are dropped). */
static void Load(void)
{
    char path[512];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (sLoaded)
        return;
    sLoaded = 1;
    FilePath(path, sizeof path);
    if (SaveFsReadAll(path, &data, &size) != 0 || !data)
        return;
    char* p = (char*)data;
    char* end = p + size;
    while (p < end && sNumRec < kMaxRecords) {
        char* nl = (char*)memchr(p, '\n', end - p);
        char line[256];
        unsigned int len = (unsigned int)((nl ? nl : end) - p);
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        p = nl ? nl + 1 : end;
        Record r;
        memset(&r, 0, sizeof r);
        if (sscanf(line, "record %63s %d %u %d %d %d %u %15s", r.slug, &r.ruleset, &r.simId, &r.event, &r.mode,
                   &r.character, &r.score, r.name) == 8)
            sRec[sNumRec++] = r;
    }
    free(data);
}

/** Writes every record (atomically: a crash keeps the old file). */
static void Save(void)
{
    const int kText = kMaxRecords * 160 + 128;
    static char* text;                  // over 64 KB: on the heap, at the first save (round R2I)
    if (!text && !(text = (char*)malloc(kText))) {
        HostLog("tracks", "records: no memory to save them");
        return;
    }
    char path[512], dir[512];
    int n = snprintf(text, kText, "# SSX 3 PC: imported-track records (pc/tracks/results.cpp)\nversion 1\n");
    for (int i = 0; i < sNumRec && n < kText; i++) {
        const Record& r = sRec[i];
        n += snprintf(text + n, (unsigned long)(kText - n), "record %s %d %u %d %d %d %u %s\n", r.slug, r.ruleset,
                      r.simId,
                      r.event, r.mode, r.character, r.score, r.name[0] ? r.name : "-");
    }
    if (n > kText - 1)
        n = kText - 1;                  // a truncated last line: write what the buffer holds
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
    FilePath(path, sizeof path);
    if (SaveFsWriteAtomic(path, text, (unsigned int)n) != 0)
        HostLog("tracks", "%s: not written (%s)", path, SaveFsError());
}

/** 1 when @p a is a better result than @p b in a mode whose lower scores win when @p timed. */
static int Better(unsigned int a, unsigned int b, int timed)
{
    return timed ? a < b : a > b;
}

/**
 * track_finish (cGameModeMan::raceFinish, after the retail results, for every rider that finishes): while a track
 * holds location 22, a human rider's result becomes a record of the track's own (the retail path skips locations
 * 17 and up, so nothing reaches the retail save). A tick a rollback re-simulates writes nothing (round T3A: the
 * sync test re-simulated the finish 4 times and wrote 5 records). Round T5F5: a did-not-finish is no result (a
 * Slopestyle whose clock ran out, a race given up), and the results' replay finishing again writes nothing (retail's
 * raceFinish keeps no stats while its replay plays, cReplay::State 1-9).
 * @param rider  the rider slot
 * @param score  its final score (uiFinalScores: race ticks when timed, else points)
 */
extern "C" void PcHook_track_finish(int rider, unsigned int score)
{
    PcFreeRideFinish(rider, &score);    // a standalone free ride's points become its score (pc/tracks/freeride.cpp)
    if (!PcTracksActive() || cBELibrary_raceDB.iLocationIdx != kPcTracksLocation)
        return;
    if (PcRollbackResimulating())
        return;                 // a rollback re-simulating the finish: the record was written in the tick's first run
    if (PcRaceActive())
        return;                 // round TO: an online (descriptor) race's runs go on the hub's boards, not this PC's
    const int replay = SSXApp && SSXApp->Game && SSXApp->Game->Replay ? SSXApp->Game->Replay->State : 0;
    if (replay > 0 && replay < 10)
        return;                 // the results' replay finishing again: retail's raceFinish keeps no stats then either
    if (cGameModeMan::bDidNotFinish[rider])
        return (void)HostLog("tracks", "rider %d did not finish: no record", rider);     // no result (round T5F5)

    int profile = cBELibrary_getProfileIndex(rider);
    if (profile < 0 || profile >= 2)
        return;
    Load();
    Record r;
    memset(&r, 0, sizeof r);
    snprintf(r.slug, sizeof r.slug, "dev.%s", cBELibrary_locationDB[kPcTracksLocation].fileName);
    r.event = cBELibrary_raceDB.cGameEvent;
    r.mode = cBELibrary_raceDB.cGameMode;
    r.character = cBELibrary_getCharacterID(rider);
    r.score = score;
    snprintf(r.name, sizeof r.name, "P%d", profile + 1);
    int timed = r.mode == kGAMEMODE_RACE || r.mode == kGAMEMODE_TIMECHALLENGE;
    // the same key's records, best first: insert, keep the best kKeep
    int same[kKeep + 1], ns = 0;
    for (int i = 0; i < sNumRec; i++) {
        const Record& o = sRec[i];
        if (!strcmp(o.slug, r.slug) && o.ruleset == r.ruleset && o.simId == r.simId && o.event == r.event &&
            o.mode == r.mode && ns < kKeep)
            same[ns++] = i;
    }
    int place = ns;
    for (int k = 0; k < ns; k++) {
        if (Better(r.score, sRec[same[k]].score, timed)) {
            place = k;
            break;
        }
    }
    if (place >= kKeep) {
        HostLog("tracks", "%s: rider %d's score %u is not in the best %d", r.slug, rider, score, kKeep);
        return;
    }
    if (ns == kKeep) {                  // drop the worst of the key
        int drop = same[kKeep - 1];
        memmove(&sRec[drop], &sRec[drop + 1], (sNumRec - drop - 1) * sizeof(Record));
        sNumRec--;
    }
    if (sNumRec == kMaxRecords) {
        HostLog("tracks", "%d records: none added", kMaxRecords);
        return;
    }
    sRec[sNumRec++] = r;                // the file keeps insertion order; readers sort by key and score
    Save();
    HostLog("tracks", "%s: rider %d (P%d) score %u, place %d of the track's records (pc/tracks.txt)", r.slug, rider,
            profile + 1, score, place + 1);
}
