// pc/tracks/freestyle.cpp: Freestyle (SSX Tricky's Showoff) as a standalone single event on an imported track (round
// T5F; docs/tracks/FREESTYLE.md). Host build only.
//
// Track Packs' Freestyle (pc/tracks/packs.cpp) starts SSX 3's slopestyle, kGAMEMODE_SLOPESTYLE / kGAMEEVENT_SLOPESTYLE,
// on the single-event path on an imported track's freestyle world (`_S`: Showoff's objects, paths, lanes, time gates;
// tools/tracks compile.py mode_view). It runs as SSX 3's own slopestyle event: its gate and countdown, its HUD (the
// points and the time left), its trick scoring, its checkpoints (a time bonus each: Tricky's time gates), its finish
// overlay and results with Restart and Quit. Tricky's rules where SSX 3's differ (the user's D11 and the evidence in
// FREESTYLE.md 1):
//  - hook freestyle_rules (cGMBigAirHandler::init, at its end): solo, as Tricky's Showoff. SSX 3's single-event
//    slopestyle races one computer and ranks the rider against five simulated scores; here no computer is loaded and
//    no score is simulated (iNumberAI, iSimAI 0: the load's computer count is their difference), so the results list
//    the rider alone. The time limit is Showoff's clock of the track (Tricky's course table, carried by the world's
//    behaviour member: PcTracksShowoffClock), not location 0's slopestyle limit (a world with no clock would run
//    untimed, bIsTimedEvent 0; no such course starts slopestyle since round T5F4: below).
//  - The clock at 0: SSX 3's own rule (cRider::updateFinishTest), the user's decision of round T5F5 (FREESTYLE.md 11):
//    the run is did-not-finish, its score 0 (cGMBigAirHandler::raceFinish), the results show DNF, no medal and no
//    best or record is kept. (Tricky's clock at 0 runs the finish for every rider, 0x1138b0 -> 0x11da40, and its
//    points stand: rounds T5F-T5F4 followed that with a hook, freestyle_timeout, now gone.)
//  - hook freestyle_results_medal (round T5F4, the user's decision 1): the medal by the run's points from Tricky's own
//    Showoff thresholds (SLUS_203.26's table 0x335370 and Pipedream's constants, carried by the behaviour member,
//    version 7: PcTracksShowoffMedals), Tricky's rule (0x16baa8: the first of gold, silver, bronze the score
//    reaches); the track's best medal and best score in <save folder>/pc/freestyle.txt. A did-not-finish has none.
//  - The results' replay (round T5F5): the time limit each replay frame was saved with comes back with the frame
//    (PcFreestyleFrameSave / PcFreestyleFrameRestore), so the replay's checkpoints add their bonuses to the limit the
//    run had there, not again to the run's final one, and a run the clock ended ends there in its replay too.
//  - hook freestyle_preevent (round T5F4): the pre-event screen states the goal (the three thresholds) and the clock
//    in place of the single event's standings; its record score is the track's best.
// A course with no Showoff clock (Untracked; the user's decision 2, FREESTYLE.md 3.2) runs SSX 3's Happiness Jam
// instead: PcPacksStart picks game mode 6 / event 5 (kGAMEMODE_PNTSCHALLENGE / kGAMEEVENT_RIVALPOINTS), and
// retail's cGMRivalPointHandler runs it (one computer rival, no checkpoints, the score decides, gold for a win, its own
// pre-event, HUD and results); hook freestyle_jam sets the jam's own time limit (simDB row 14: 300 s), and
// freestyle_results_medal keeps its best. FREESTYLE.md 8.
// The gems (pc/tracks/race.cpp Pickups) and Megaplex's laps (LapsOn) run in any world that has them. Restart and Quit
// are the game's; after Quit the front end opens Track Packs on the track's modes (pc/fe/trackpacks.cpp).
//
// A standalone Freestyle is kGAMEMODE_SLOPESTYLE on a path other than the career's while a Track Packs freestyle pick
// holds location 22. Retail slopestyle events never match it.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/be.h"
#include "be/beintnewrace.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/ssxapp.h"
#include "path/pathsys.h"
#include "replay/replay.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/savefs.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "pc_hook.h"
#include "packs.h"
#include "tracks.h"

int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" void cUIState_hideObjSafe(void* self, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* self, char* name) __asm__("showObjSafe__8cUIStatePc");
extern "C" int cBENewPlayerInterface_getHumanRider(void* iface, bool a1)
    __asm__("getHumanRider__21cBENewPlayerInterfaceb");
extern "C" void free(void* p);                         // not <stdlib.h> (common.h's ulong)
extern int cGameModeMan_iRanking[];
extern char str_gold[];         // the results' medal icons and help text (cOVState_FINAL_STANDINGS)
extern char str_silver[];
extern char str_bronze[];
extern char str_helptext_b[];
extern char str_rider_pct_d[];  // the pre-event's standings rows (cOVState_FREESTYLE_PREEVENT): "rider%d", their runs
extern char str_run_1_pct_d[];
extern char str_run_2_pct_d[];
extern char str_total_pct_d[];
extern char str_objText1[];
extern char str_objText2[];
extern char str_topScore[];
extern char gPaths[];           // the race's cPathSys (path/pathsys): its checkpoints

namespace {
/** The HUD's flag for the standings panel (cOVStateHUD1P::onUpdate: the top three against uiFinalScores). */
const int kHudStandings = 0x10;

/**
 * The pre-event screen's ("41freestyle_pre") standings: its title, the rank, riders and score column heads and each
 * row's rank ("rank_%d"); the rows' riders and runs are the code's names (cOVState_FREESTYLE_PREEVENT::
 * onCreateScreen). The names match the screen's object hashes (GetHashValue32; FREESTYLE.md 8.3).
 */
const char* const kStandings[] = {"currentStandings", "rank", "riders", "heat1"};
const char kRankRow[] = "rank_%d";

/** The medals, as Tricky's medal routine (0x16baa8) codes them. */
enum { kGold = 0, kSilver = 1, kBronze = 2, kNoMedal = 3 };
const char* const kMedalName[4] = {"gold", "silver", "bronze", "none"};
/** The rules a track's Freestyle runs: Showoff's (a solo course) or the jam's. */
const char kRuleShowoff[] = "showoff";
const char kRuleJam[] = "jam";
const char kRuleBigAir[] = "bigair";        // round BC1: SSX Tricky's Trick Tutorial, SSX 3's Big Air
/**
 * The results' event line ("track_event": SSX 3's "<location> - <event>", kT_cmnSlopeCaps for a slopestyle): a solo
 * course names the imported track and SSX 3's own event, "SLOPESTYLE" (the user, 2026-12-06: the mode is Slopestyle
 * everywhere; round R2H had put Tricky's "SHOWOFF" here; FREESTYLE.md 5).
 */
const char kEventLine[] = "track_event";
const char kSlopestyleCaps[] = "SLOPESTYLE";
const char kBigAirCaps[] = "BIG AIR";       // round BC1 (kT_cmnBigAirCaps's English)
/** The results' help text for a rider outside the medals (cOVState_FINAL_STANDINGS: rank 4 and below, a DNF's). */
const char kSorryLose[] = "kT_OVRHELPSorryLose";

/**
 * Tricky's Showoff medal (0x16baa8): the first of gold, silver and bronze whose least score @p score reaches (Tricky
 * tests score >= the table's value; Pipedream's constants in its code, score > value - 1, are the same rule).
 */
int MedalByScore(unsigned int score, const unsigned int least[3])
{
    for (int k = kGold; k <= kBronze; k++)
        if (score >= least[k])
            return k;
    return kNoMedal;
}

/** @p v with thousands separators ("55,000") in @p out (16 bytes); @return @p out */
const char* Thousands(unsigned int v, char* out)
{
    if (v >= 1000000)
        snprintf(out, 16, "%u,%03u,%03u", v / 1000000, v / 1000 % 1000, v % 1000);
    else if (v >= 1000)
        snprintf(out, 16, "%u,%03u", v / 1000, v % 1000);
    else
        snprintf(out, 16, "%u", v);
    return out;
}

cUIText* Text(cUIState* state, const char* name)
{
    return state->mpScreen ? (cUIText*)state->mpScreen->getObjectByHashName(GetHashValue32(name)) : 0;
}

/** The text of game string @p id ("kT_...") into object @p name. */
void SetTextId(cUIState* state, const char* name, const char* id)
{
    if (cUIText* t = Text(state, name))
        t->setUnicodeStringByID(GetHashValue32(id));
}

void SetAscii(cUIState* state, const char* name, const char* text)
{
    if (cUIText* t = Text(state, name))
        t->setAsciiString(text);
}

// ---- the bests: <save folder>/pc/freestyle.txt ----
//   # SSX 3 PC: Freestyle bests on imported tracks (pc/tracks/freestyle.cpp)
//   version 1
//   best <slug> <rule> <medal> <score>
// One line per (track, rule): the best medal and, apart from it, the best score the track's Freestyle has given.
// The slug is "dev.<engine>" until packages bring theirs (T1, PLAN.md 6), as pc/tracks.txt's; the rule "showoff" (a
// solo course, the medal by score) or "jam" (the medal by place); the medal gold, silver, bronze or none.

/** One track's bests. */
struct Best {
    char slug[48];
    char rule[12];
    int medal;              ///< kGold .. kNoMedal
    unsigned int score;
};

enum { kMaxBests = 256 };
Best sBest[kMaxBests];
int sNumBest, sBestLoaded;

void BestPath(char* path, unsigned int n)
{
    snprintf(path, n, "%s/pc/freestyle.txt", SaveFsRoot());
}

/** Reads the file once (a missing file: no bests; lines it does not know are dropped). */
void LoadBests(void)
{
    char path[512];
    unsigned char* data = 0;
    unsigned int size = 0;
    if (sBestLoaded)
        return;
    sBestLoaded = 1;
    BestPath(path, sizeof path);
    if (SaveFsReadAll(path, &data, &size) != 0 || !data)
        return;
    const char* p = (const char*)data;
    const char* end = p + size;
    while (p < end && sNumBest < kMaxBests) {
        const char* nl = (const char*)memchr(p, '\n', end - p);
        char line[160], medal[12];
        unsigned int len = (unsigned int)((nl ? nl : end) - p);
        if (len >= sizeof line)
            len = sizeof line - 1;
        memcpy(line, p, len);
        line[len] = 0;
        p = nl ? nl + 1 : end;
        Best b;
        memset(&b, 0, sizeof b);
        if (sscanf(line, "best %47s %11s %11s %u", b.slug, b.rule, medal, &b.score) != 4)
            continue;
        b.medal = -1;
        for (int k = kGold; k <= kNoMedal; k++)
            if (!strcmp(medal, kMedalName[k]))
                b.medal = k;
        if (b.medal >= 0)
            sBest[sNumBest++] = b;
    }
    free(data);
    HostLog("freestyle", "%s: %d track best(s)", path, sNumBest);
}

/** Writes every best (atomically: a crash keeps the old file). */
void SaveBests(void)
{
    static char text[kMaxBests * 96 + 128];
    char path[512], dir[512];
    int n = snprintf(text, sizeof text, "# SSX 3 PC: Slopestyle bests on imported tracks (pc/tracks/freestyle.cpp)\n"
                                        "version 1\n");
    for (int i = 0; i < sNumBest && n < (int)sizeof text; i++)
        n += snprintf(text + n, sizeof text - n, "best %s %s %s %u\n", sBest[i].slug, sBest[i].rule,
                      kMedalName[sBest[i].medal], sBest[i].score);
    snprintf(dir, sizeof dir, "%s/pc", SaveFsRoot());
    SaveFsMkdirs(dir);
    BestPath(path, sizeof path);
    if (SaveFsWriteAtomic(path, text, (unsigned int)n) != 0)
        HostLog("freestyle", "%s: not written (%s)", path, SaveFsError());
}

/** The bests of track @p engine under @p rule, or 0. */
const Best* FindBest(const char* engine, const char* rule)
{
    char slug[48];
    LoadBests();
    snprintf(slug, sizeof slug, "dev.%s", engine);
    for (int i = 0; i < sNumBest; i++)
        if (!strcmp(sBest[i].slug, slug) && !strcmp(sBest[i].rule, rule))
            return &sBest[i];
    return 0;
}

/** Keeps @p medal and @p score as track @p engine's bests under @p rule where they beat the file's; writes it then. */
void RecordBest(const char* engine, const char* rule, int medal, unsigned int score)
{
    Best* b = (Best*)FindBest(engine, rule);
    if (!b) {
        if (sNumBest == kMaxBests)
            return (void)HostLog("freestyle", "%d track bests: none added", kMaxBests);
        b = &sBest[sNumBest++];
        memset(b, 0, sizeof *b);
        snprintf(b->slug, sizeof b->slug, "dev.%s", engine);
        snprintf(b->rule, sizeof b->rule, "%s", rule);
        b->medal = medal;
        b->score = score;
    } else if (medal < b->medal || score > b->score) {
        if (medal < b->medal)
            b->medal = medal;
        if (score > b->score)
            b->score = score;
    } else {
        return (void)HostLog("freestyle", "%s (%s): %s, %u points; the bests stay %s, %u points", b->slug, rule,
                             kMedalName[medal], score, kMedalName[b->medal], b->score);
    }
    SaveBests();
    HostLog("freestyle", "%s (%s): bests now %s, %u points (pc/freestyle.txt)", b->slug, rule, kMedalName[b->medal],
            b->score);
}
} // namespace

/** simDB's time-limit row: location, round, value (s); be/beintnewrace.cpp's definition (getTimeLimit reads it). */
struct sRaceLookup_00440B38 {
    short key;
    short kind;
    char pad_0x04[0xA];
    short value;
};
extern sRaceLookup_00440B38 cBELibrary_simDB[];

namespace {
/** Happiness Jam's location (kLOCATION_ABC1): its simDB row is the jam's time limit (FREESTYLE.md 7.3). */
const int kJamLocation = 14;
/** Round BC1: Crow's Nest (kLOCATION_ABA1): its simDB row is Big Air's time limit (60 s, as the other two's). */
const int kBigAirLocation = 8;
/** The simDB's rows (getTimeLimit scans 30). */
const int kSimRows = 30;

/** simDB's time limit for @p location, round 1 (as getTimeLimit(1)): seconds, or -1 when it has no row. */
int SimTimeLimit(int location)
{
    for (int i = 0; i < kSimRows; i++)
        if (cBELibrary_simDB[i].key == location && cBELibrary_simDB[i].kind == 1)
            return cBELibrary_simDB[i].value;
    return -1;
}
} // namespace

extern "C" int PcTracksEventClock(int gameEvent)
{
    if (gameEvent != kGAMEEVENT_RIVALPOINTS && gameEvent != kGAMEEVENT_BIGAIR)
        return PcTracksShowoffClock();
    const int s = SimTimeLimit(gameEvent == kGAMEEVENT_BIGAIR ? kBigAirLocation : kJamLocation);
    return s > 0 ? s * 100 : 0;
}

namespace {
/**
 * The time limit each replay frame was saved with (round T5F5). cReplay::saveFrame keeps the game's state at a key
 * frame and cReplay::restoreFrame puts it back for the results' replay, but not cGameModeMan::uiTimeLimit, which the
 * checkpoints raise (cGMBigAirHandler::riderCheckpointHit): the replay's checkpoints added their bonuses again to the
 * run's final limit (the user's log: 270 -> 360 -> 450 s), and a run the clock ended ran on in its replay. Keyed by
 * the frame, as pc/net/race.cpp keeps its streams; a frame saved again replaces its entry.
 */
struct FrameLimit {
    const void* frame;
    unsigned int limit;
};
enum { kFrameLimits = 256 };   ///< more than a replay's frames (cReplay keeps them in a fixed pool)
FrameLimit sFrameLimit[kFrameLimits];
int sFrameLimitNext;

/** Whether the game's replay plays (cReplay::State 1-9), the rule cGameModeMan::raceFinish keeps its stats by. */
int ReplayPlays(void)
{
    const cGame* g = SSXApp ? SSXApp->Game : 0;
    const int st = g && g->Replay ? g->Replay->State : 0;
    return st > 0 && st < 10;
}
} // namespace

extern "C" void PcFreestyleFrameSave(const void* frame)
{
    if (!frame || !SSXApp || !SSXApp->GameModeMan || !PcFreestyleStandalone())
        return;
    FrameLimit* e = 0;
    for (int k = 0; k < kFrameLimits && !e; k++)
        if (sFrameLimit[k].frame == frame)
            e = &sFrameLimit[k];
    for (int k = 0; k < kFrameLimits && !e; k++)
        if (!sFrameLimit[k].frame)
            e = &sFrameLimit[k];
    if (!e) {
        e = &sFrameLimit[sFrameLimitNext];
        sFrameLimitNext = (sFrameLimitNext + 1) % kFrameLimits;
    }
    e->frame = frame;
    e->limit = SSXApp->GameModeMan->uiTimeLimit;
}

extern "C" void PcFreestyleFrameRestore(const void* frame)
{
    if (!frame || !SSXApp || !SSXApp->GameModeMan || !PcFreestyleStandalone())
        return;
    cGameModeMan* gm = SSXApp->GameModeMan;
    for (int k = 0; k < kFrameLimits; k++)
        if (sFrameLimit[k].frame == frame) {
            gm->uiTimeLimit = sFrameLimit[k].limit;
            return;
        }
}

extern "C" int PcFreestyleJam(void)
{
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_PNTSCHALLENGE ||
        cBENewRaceInterface_newRace.cGameEvent != kGAMEEVENT_RIVALPOINTS ||
        cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT)
        return 0;
    int mode = -1;
    return PcPacksPicked(&mode) != 0 && mode == kPcModeFreestyle;
}

/** Round BC1: 1 while the standalone event is Big Air (SSX Tricky's Trick Tutorial), else 0 (Slopestyle). */
static int BigAir()
{
    return cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_BIGAIR;
}

extern "C" int PcFreestyleStandalone(void)
{
    if ((cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_SLOPESTYLE && !BigAir()) ||
        cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT)
        return 0;
    int mode = -1;
    return PcPacksPicked(&mode) != 0 && mode == (BigAir() ? kPcModeBigAir : kPcModeFreestyle);
}

/**
 * Hook freestyle_rules (cGMBigAirHandler::init, at its end; it runs at each heat's start, a restart's too): a
 * standalone Freestyle is solo and timed by Showoff's clock (the file comment).
 * @param gm  the game-mode manager the handler set up
 */
extern "C" void PcHook_freestyle_rules(struct cGameModeMan* gm)
{
    if (!gm || !PcFreestyleStandalone())
        return;
    const int cs = PcTracksEventClock(cBENewRaceInterface_newRace.cGameEvent);     // 1/100 s
    gm->iNumberAI = 0;
    gm->iSimAI = 0;
    memset(sFrameLimit, 0, sizeof sFrameLimit);     // a new run's frames
    sFrameLimitNext = 0;
    gm->uiTimeLimit = (unsigned int)(cs * 60 / 100);   // AI ticks (60 a second), as getTimeLimit's seconds * 60
    gm->bIsTimedEvent = cs > 0;
    cGameModeMan::uiFinalScores[0] = 0;
    gm->sortScores(1);
    HostLog("freestyle", "solo, heat %d: %s", gm->iHeatNum,
            BigAir() ? "Big Air on SSX 3's own Big Air clock (its simDB)"
            : cs > 0 ? "timed by Showoff's clock" : "untimed (the track has no Showoff clock)");
    if (cs > 0)
        HostLog("freestyle", "time limit %d.%02d s (%u ticks)", cs / 100, cs % 100, gm->uiTimeLimit);
}

/**
 * Hook freestyle_jam (cGMRivalPointHandler::init, at its end; each start, a restart's too): a Track Packs Freestyle on
 * a course with no Showoff clock is SSX 3's Happiness Jam (packs.cpp PcPacksStart: game mode 6, event 5), whose
 * handler has set retail's rule: one heat, one computer rival (getRival: the track's peak 0 gives Mac, or Griff when
 * the player rides Mac), no point target, timed. Its time limit there is getTimeLimit(1) of the race's location, and
 * location 22 has no simDB row (the lookup falls back to another location's); the jam's own is simDB row 14's
 * (kLOCATION_ABC1: 300 s), set here.
 * @param gm  the game-mode manager the handler set up
 */
extern "C" void PcHook_freestyle_jam(struct cGameModeMan* gm)
{
    if (!gm || !PcFreestyleJam())
        return;
    const int s = PcTracksEventClock(kGAMEEVENT_RIVALPOINTS) / 100;
    if (s <= 0) {
        HostLog("freestyle", "Happiness Jam: simDB has no time limit for location %d; the handler's %u ticks kept",
                kJamLocation, gm->uiTimeLimit);
        return;
    }
    gm->uiTimeLimit = (unsigned int)(s * 60);
    HostLog("freestyle", "Happiness Jam's rule: characters %d vs %d, %d computer(s), time limit %d s (simDB row %d), "
            "heat %d", gm->iCharacters[0], gm->iCharacters[1], gm->iNumberAI, s, kJamLocation, gm->iHeatNum);
}

/**
 * Hook freestyle_multi (cGMMPSlopeHandler::init, at its end; round BC1): a Track Packs Slopestyle or Big Air for two
 * players (Multi Play). The handler's limit is getTimeLimit(3) of the race's location, and location 22 has no simDB
 * row (-1: no limit in effect): the event's own clock here, as the solo event's. An online race sets its own
 * (pc/net/format.cpp ImportedClock).
 * @param gm  the game-mode manager the handler set up
 */
extern "C" void PcHook_freestyle_multi(struct cGameModeMan* gm)
{
    int mode = -1;
    if (!gm || PcRaceActive() || cBENewRaceInterface_newRace.cGamePath != kGAMEPATH_MULTIPLAYER || !PcPacksPicked(&mode)
        || (mode != kPcModeFreestyle && mode != kPcModeBigAir))
        return;
    const int cs = PcTracksEventClock(cBENewRaceInterface_newRace.cGameEvent);     // 1/100 s
    gm->uiTimeLimit = (unsigned int)(cs * 60 / 100);
    gm->bIsTimedEvent = cs > 0;
    HostLog("freestyle", "Multi Play: time limit %d.%02d s", cs / 100, cs % 100);
}

/**
 * Hook freestyle_hud (cOVStateHUD1P::onUpdate, its flags just taken from the event's row): a standalone Freestyle's
 * HUD has no standings panel (flag 0x10: the rider's place against the other scores; there are none).
 * @param flags  the HUD's flags, changed
 */
extern "C" void PcHook_freestyle_hud(int* flags)
{
    if (flags && PcFreestyleStandalone())
        *flags &= ~kHudStandings;
}

/**
 * Hook freestyle_results (cOVState_FINAL_STANDINGS::onGainTransition, the rider rows' count just chosen): a standalone
 * Freestyle lists its rider alone (the other rows are hidden as for a smaller field).
 * @param count  the rows shown, changed
 */
extern "C" void PcHook_freestyle_results(int* count)
{
    if (count && PcFreestyleStandalone())
        *count = 1;
}

/**
 * Hook freestyle_results_medal (cOVState_FINAL_STANDINGS::onGainTransition, the medal and the help text just set).
 * A solo course: the event line names the track and the event (kSlopestyleCaps); the medal by the run's points from
 * Tricky's Showoff thresholds (MedalByScore; the world's behaviour member, version 7), its icon and SSX 3's own
 * congratulation for it; no medal, no icon and no help text (a world with no thresholds: none either). The jam:
 * retail's gold for a win, nothing for a loss, kept. Either way the track's
 * best medal and score are kept in pc/freestyle.txt.
 * @param state  the results overlay
 */
extern "C" void PcHook_freestyle_results_medal(struct cUIState* state)
{
    if (!state || (!PcFreestyleStandalone() && !PcFreestyleJam()))
        return;
    const PcPackTrack* t = PcPacksPicked(0);
    const int human = cBENewPlayerInterface_getHumanRider(cBE::getBE()->getInterface(1), false);
    if (!t || human < 0 || human > 1)
        return;
    const unsigned int score = cGameModeMan::uiFinalScores[human];
    if (PcFreestyleJam()) {         // retail's rule: gold for first (FREESTYLE.md 7.3); the screen is retail's
        const int rank = cGameModeMan_iRanking[human];
        const int medal = rank == 0 ? kGold : kNoMedal;
        HostLog("freestyle", "jam results: place %d of 2, %u points against %u: %s", rank + 1, score,
                cGameModeMan::uiFinalScores[1 - human], medal == kGold ? "gold (a win)" : "no medal (a loss)");
        RecordBest(t->engine, kRuleJam, medal, score);
        return;
    }
    char line[64];
    snprintf(line, sizeof line, "%s - %s", t->title, BigAir() ? kBigAirCaps : kSlopestyleCaps);
    SetAscii(state, kEventLine, line);
    char* const hide[] = {str_gold, str_silver, str_bronze, str_helptext_b};
    for (unsigned i = 0; i < sizeof hide / sizeof hide[0]; i++)
        cUIState_hideObjSafe(state, hide[i]);
    if (cGameModeMan::bDidNotFinish[human]) {
        // SSX 3's single event: a did-not-finish scores 0, its row reads DNF (the screen's own code), it ranks below
        // the simulated scores, so no medal and the help text for a rider outside the medals; no best is kept
        SetTextId(state, str_helptext_b, kSorryLose);
        cUIState_showObjSafe(state, str_helptext_b);
        HostLog("freestyle", "results: did not finish (the clock ran out): DNF, no medal, no best (SSX 3's rule)");
        return;
    }
    unsigned int least[3];
    if (!PcTracksShowoffMedals(least)) {
        HostLog("freestyle", "results: %u points, the rider alone; the world has no medal thresholds", score);
        RecordBest(t->engine, BigAir() ? kRuleBigAir : kRuleShowoff, kNoMedal, score);
        return;
    }
    const int medal = MedalByScore(score, least);
    if (medal != kNoMedal) {
        static const char* const kText[3] = {"kT_OVRCongratulationsGold", "kT_OVRCongratulationsSilver",
                                             "kT_OVRCongratulationsBronze"};
        cUIState_showObjSafe(state, hide[medal]);
        SetTextId(state, str_helptext_b, kText[medal]);
        cUIState_showObjSafe(state, str_helptext_b);
    }
    HostLog("freestyle", "results: %u points, the rider alone: %s (gold %u, silver %u, bronze %u)", score,
            kMedalName[medal], least[0], least[1], least[2]);
    RecordBest(t->engine, kRuleShowoff, medal, score);
}

/**
 * Hook freestyle_preevent (cOVState_FREESTYLE_PREEVENT::onCreateScreen, at its end; before the run and after a
 * Restart). SSX 3's screen states the single event's goal ("Place in the top three to earn a medal") over a table of
 * the simulated riders' standings, filled before freestyle_rules makes the event solo. A solo course states its goal
 * instead: the medals' least scores (objText1) and the clock (objText2); the standings' rows are hidden, the record
 * score is the track's best (pc/freestyle.txt). The jam has its own pre-event screen (retail's rival one).
 * @param state  the pre-event overlay
 */
extern "C" void PcHook_freestyle_preevent(struct cUIState* state)
{
    if (!state || !PcFreestyleStandalone())
        return;
    const PcPackTrack* t = PcPacksPicked(0);
    char name[32], text[96];
    for (unsigned k = 0; k < sizeof kStandings / sizeof kStandings[0]; k++)
        cUIState_hideObjSafe(state, (char*)kStandings[k]);
    for (int i = 1; i <= 3; i++) {
        const char* const rows[] = {kRankRow, str_rider_pct_d, str_run_1_pct_d, str_run_2_pct_d, str_total_pct_d};
        for (unsigned k = 0; k < sizeof rows / sizeof rows[0]; k++) {
            snprintf(name, sizeof name, rows[k], i);
            cUIState_hideObjSafe(state, name);
        }
    }
    unsigned int least[3];
    if (PcTracksShowoffMedals(least)) {
        char g[16], sv[16], b[16];
        snprintf(text, sizeof text, "Medals: gold %s, silver %s, bronze %s points.", Thousands(least[0], g),
                 Thousands(least[1], sv), Thousands(least[2], b));
        SetAscii(state, str_objText1, text);
    } else if (BigAir()) {      // round BC1: SSX 3's goal line (its medals) goes with its simulated riders
        SetAscii(state, str_objText1, "Score as many points as you can.");
    }
    const int cs = PcTracksEventClock(cBENewRaceInterface_newRace.cGameEvent);
    const int gates = reinterpret_cast<cPathSys*>(gPaths)->CheckpointList[0].DistanceLeft != 0.0f;
    snprintf(text, sizeof text, "Time limit %d:%02d.%s", cs / 6000, cs / 100 % 60,
             gates ? " Each checkpoint adds time." : "");
    SetAscii(state, str_objText2, text);
    const Best* best = t ? FindBest(t->engine, BigAir() ? kRuleBigAir : kRuleShowoff) : 0;
    snprintf(text, sizeof text, "%u", best ? best->score : 0u);
    SetAscii(state, str_topScore, text);
    HostLog("freestyle", "pre-event: the goal and the clock (%d:%02d); best %u points, %s", cs / 6000, cs / 100 % 60,
            best ? best->score : 0u, best ? kMedalName[best->medal] : "none");
}

/**
 * Each AI tick (hook tick_input, through PcTracksTickInput): the log only. In a standalone Freestyle, a change of the
 * time limit (a checkpoint's bonus: cGMBigAirHandler::riderCheckpointHit) is logged with the race tick and the
 * rider's points. Writes no game state.
 */
extern "C" void PcFreestyleTick(struct cGame* game)
{
    static unsigned int limit = 0;
    static int dnf = 0;
    if (!game || !game->AI || !SSXApp || !SSXApp->GameModeMan || !PcFreestyleStandalone() ||
        PcRollbackResimulating())
        return;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    const cRider* r = game->AI->Riders[0];
    const char* const in = ReplayPlays() ? " (the replay)" : "";
    if (gm->uiTimeLimit != limit && limit != 0 && gm->uiTimeLimit > limit && game->AI->EventTimerTick > 0)
        HostLog("freestyle", "checkpoint at race tick %d: +%u s, time limit %u s, %d points%s",
                game->AI->EventTimerTick, (gm->uiTimeLimit - limit) / 60, gm->uiTimeLimit / 60,
                r && r->mMetrix ? r->mMetrix->Totals.TotalPoints : -1, in);
    limit = gm->uiTimeLimit;
    const int now = r && r->mDidNotFinish && r->mFinishTime >= 0.0f;
    if (now && !dnf)
        HostLog("freestyle", "rider 0: the clock ran out at race tick %d (limit %u s): did not finish, SSX 3's rule%s",
                game->AI->EventTimerTick, gm->uiTimeLimit / 60, in);
    dnf = now;
}
