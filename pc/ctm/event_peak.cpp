// pc/ctm/event_peak.cpp: online Conquer the Mountain, the solo rival events and peak runs (round K3e, 2026-12-21;
// docs/online/CTM3_DESIGN.md 1.1-1.3, 4, 8; CTM3_TECH.md 11). Host build only; behind the race descriptor's "career 1"
// without "freeride 1" with a backcountry event (4-11): without it every function here returns at once.
//
// The career's backcountry events run as event segments (pc/ctm/event.cpp: its heats, the end commit, the input log),
// each through the game's own handler, as the offline career's map starts them (cUITemplate_MAP: the mode and event
// set, the location's track start goes on to the event start: a backcountry always does, cGFTrackStartState):
//  - The rival events (4 rival time: cGMRivalTimeHandler; 5 rival points: cGMRivalPointHandler) at a backcountry
//    (14-16): the human against the peak's rival (cBENewRaceInterface::getRival, the handler's own line-up), one heat;
//    the handler decides at the human's finish: first place ends the event (gold; platinum under the time or over the
//    score: processRiderRanking), else the heat is run again (event.cpp's repeat, up to kPcCtmEventRuns heats).
//  - The peak runs (6-8 the time runs: cGMTimeHandler; 9-11 the points runs: cGMPointHandler) from the peak's
//    backcountry down the whole peak: the human alone against the tier above its best medal there; the handler grades
//    a finish inside the clock (bronze, silver, gold by the tiers), else the run again. A run crosses several
//    locations: its world is the Marathon's (pc/net/marathon.cpp: Free Ride's world, each location's sections staged
//    on the tick, each location's path system and finish line), with the career's rules: the handler's goal and
//    grading, the career's medal, prize and unlocks (the Marathon's own ranking, lenient clock and reward skip stay
//    off here).
//
// Round K11b: the co-op versions ("career 2": two humans, each on its own career; CTM3_DESIGN.md 4, 8; the user's
// answers 9, 11, 12 in CTM3_TECH.md 11), on the host's mountain (answer 7, CTM3_DESIGN.md 2.3 A: the host's record
// decides what is open and a peak run's goal tier; each record is paid by its own rules):
//  - A rival event is 2v2 against the peak's rival pair (Mac and Griff, Nate and Zoe, Psymon and Elise) as riders 2-3;
//    a partner who is one of the pair leaves its place to a stand-in (the descriptor's: a character neither human nor
//    of the pair). Rival time: place points 3 / 2 / 1 / 0 among the four, the duo wins on more points, a tie by who
//    crossed first; rival points: the duo's added score against the pair's. A win is gold for both (platinum when the
//    faster human beats the platinum time; rival points: the duo's score at twice the platinum score), a loss the
//    heat again. When the partners are the pair, a duel (no AI): the winner gold, the loser silver.
//  - A peak run: both ride it; both must finish inside the goal, the duo's medal is the tier the slower rider's time
//    beat; a points run: both must reach the target, the duo's medal is the tier the lower score reached (answer 12
//    read for points: nobody carried, each rider's own score against the tiers). Contact is off between them.
//  The game's handlers run them; the hooks: career_coop_rivals (the line-up at the rival handlers' init),
//  career_coop_event_finish (each rider's result, the heat decided once both humans are across) and
//  career_coop_ranking (both records at the lock, pc/ctm/event.cpp).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/ssxapp.h"

#include "../../host/plat/hostlog.h"
#include "../net/marathon.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "ctm.h"
#include "../net/teams.h"
#include "event.h"
#include "event_peak.h"
#include "record.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PlatInputFrame(void);                    // host/plat/input.h: the last sample's pad frame
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern tBEStatDefault cBELibrary_statDefault[];         // be/belibrary: each character's start and maximum levels
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer, [3][10]: the attributes a race reads
extern cGameModeHandler* cGameModeMan_aHandler[];       // main/gamemode: the event handlers
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" void cBENewPlayerInterface_setLastHub(void* player, int a, int b);
extern "C" void cBENewPlayerInterface_setFirstTimeOnTrack(void* player, int flag, int index, int bit);
extern "C" void sendPendingChallengeMessages(void);     // be/beintscore: the queued career messages out (path 0)

namespace {

enum {
    kFirstBackcountry = 14,         ///< kLOCATION_ABC1 (Happiness): Peak 1's backcountry; 15 Ruthless, 16 The Throne
    kBackcountries = 3,
    kPeakFlagsAt = 0x278,           ///< cBECharProfileDB's peak bit fields (be/bedbprofile.h: played, locked)
    kHubFirst = 17, kHubLast = 21,  ///< the five stations (pc/ctm/world.cpp's)
    kLocations = 22,
    kDnfTicks = 360000              ///< the time handlers' did-not-finish time (cGMTimeHandler's)
};

/** Not simulation state: the running segment's kind. */
struct Cfg {
    int kind;                       ///< PcCtmPeakKind
    int event;
    int location;
    int coop;                       ///< round K11b: "career 2", two humans
    int duel;                       ///< round K11b: a co-op rival event whose humans are the rival pair (no AI)
    int ai[2];                      ///< round K11b: a co-op rival event's AI riders (2-3): the pair, or a stand-in
};
Cfg sCfg;

/** Round K11b: the peak's rival pair (CTM3_DESIGN.md 1.3; getRival's two) at backcountry @p location, in @p pair. */
int Pair(int location, int pair[2])
{
    static const signed char kPair[kBackcountries][2] = {{kCHAR_MAC, kCHAR_GRIFF}, {kCHAR_NATE, kCHAR_ZOE},
                                                         {kCHAR_PSYMON, kCHAR_ELISE}};
    const int peak = location - kFirstBackcountry;
    if (peak < 0 || peak >= kBackcountries)
        return 0;
    pair[0] = kPair[peak][0];
    pair[1] = kPair[peak][1];
    return 1;
}

/**
 * Round K11b: the co-op rival line-up rule (the descriptor's check): with humans @p h0 and @p h1 at backcountry
 * @p location, *@p duel 1 when they are the pair (no AI), else @p want[0..1] the pair's members neither human rides,
 * in pair order, -1 for a stand-in's place (one human of the pair). @return 0 at no backcountry
 */
int CoopLineup(int location, int h0, int h1, int* duel, int want[2])
{
    int pair[2];
    if (!Pair(location, pair))
        return 0;
    *duel = (h0 == pair[0] && h1 == pair[1]) || (h0 == pair[1] && h1 == pair[0]);
    int n = 0;
    want[0] = want[1] = -1;
    for (int i = 0; i < 2; i++)
        if (pair[i] != h0 && pair[i] != h1)
            want[n++] = pair[i];
    return 1;
}

/** A peak run's peak (0-2) of event @p event, else -1. */
int RunPeak(int event)
{
    return event >= kGAMEEVENT_TIME_PEAK1 && event <= kGAMEEVENT_TIME_PEAK3 ? event - kGAMEEVENT_TIME_PEAK1
           : event >= kGAMEEVENT_POINTS_PEAK1 && event <= kGAMEEVENT_POINTS_PEAK3 ? event - kGAMEEVENT_POINTS_PEAK1
           : -1;
}

/** The game mode of backcountry event @p event: 5 the time events (4, 6-8), 6 the points events (5, 9-11). */
int ModeOf(int event)
{
    return event == kGAMEEVENT_RIVALTIME || RunPeak(event) >= 0 && event <= kGAMEEVENT_TIME_PEAK3
           ? kGAMEMODE_TIMECHALLENGE : kGAMEMODE_PNTSCHALLENGE;
}

/** The rival at backcountry @p location of a human riding @p human: cBENewRaceInterface::getRival's rule (Mac, Nate,
 *  Psymon by peak; Griff, Zoe, Elise for those three themselves). */
int Rival(int location, int human)
{
    static const signed char kRival[kBackcountries][2] = {{kCHAR_MAC, kCHAR_GRIFF}, {kCHAR_NATE, kCHAR_ZOE},
                                                          {kCHAR_PSYMON, kCHAR_ELISE}};
    const int peak = location - kFirstBackcountry;
    return peak < 0 || peak >= kBackcountries ? -1 : kRival[peak][human == kRival[peak][0]];
}

const char* EventName(int event)
{
    static const char* const kNames[] = {"rival time", "rival points", "Peak 1 time run", "Peak 2 time run",
                                         "All Peaks time run", "Peak 1 points run", "Peak 2 points run",
                                         "All Peaks points run"};
    return event >= kGAMEEVENT_RIVALTIME && event <= kGAMEEVENT_POINTS_PEAK3 ? kNames[event - kGAMEEVENT_RIVALTIME]
           : "?";
}

/** 1 when the game's current event is a career backcountry event (path 0, mode 5 or 6, 4-11) at a backcountry, or
 *  with @p anywhere wherever its rider is (a peak run's race location follows the rider down the peak). */
int BackcountryEventNow(int anywhere = 0)
{
    const cBERaceDB& r = cBENewRaceInterface_newRace;
    const int at = r.iLocationIdx >= kFirstBackcountry && r.iLocationIdx < kFirstBackcountry + kBackcountries;
    return r.cGamePath == 0 && (anywhere || at) && PcCtmPeakKindOf(r.cGameEvent) != kPcCtmPeakNone
           && r.cGameMode == ModeOf(r.cGameEvent);
}

// ---- Tests (round K3e): every machine of a test sets them, offline or online, as a ride file; never in play -----

/**
 * SSX3_CTM_TEST_LOAD=FILE (a test: the offline comparison starts from a record the game's own events made): at the
 * first ride of an offline career (path 0, outside a career segment), profile 0's ten records from career file FILE
 * (tools/online/career_rec.py's layout; pinned as a segment pins them), so the offline map's Transport reaches the
 * backcountry events that record unlocked. Then SSX3_CTM_TEST_DUMP (below) takes the record at the event's start.
 */
void TestLoad(const cGame* game)
{
    static int sState = -1;                     // -1 unread, 0 waiting, 1 done or off
    if (sState < 0) {
        const char* e = getenv("SSX3_CTM_TEST_LOAD");
        sState = e && *e ? 0 : 1;
    }
    if (sState || !game || PcCtmOn() || game->mCurrentStateID != kGFSM_Riding
        || cBENewRaceInterface_newRace.cGamePath != 0)
        return;
    sState = 1;
    const char* path = getenv("SSX3_CTM_TEST_LOAD");
    static unsigned char data[kPcCtmFileMax];
    static PcCtmCareer c;
    FILE* f = fopen(path, "rb");
    const unsigned int n = f ? (unsigned int)fread(data, 1, sizeof data, f) : 0;
    if (f)
        fclose(f);
    char err[200] = "no file";
    const int ok = n && PcCtmFileParse(data, n, &c, 0, err, (int)sizeof err)
                   && PcCtmPinRecords(0, &c, err, (int)sizeof err);
    char hex[65];
    PcCtmHex(c.hash, hex);
    HostLog("ctm", "SSX3_CTM_TEST_LOAD: profile 0's ten records %s %s (career %.16s; %s; a test)",
            ok ? "from" : "NOT from", path, ok ? hex : "-", ok ? "pinned at the career's first ride" : err);
}

/**
 * SSX3_CTM_TEST_MAXSTATS=1 (round K3's test, here for the backcountry events): at a backcountry event's start (event
 * start to the gate, each heat's) the human's record and the attributes a race reads at the character's maximum, as
 * event.cpp does for a career Race.
 */
void TestMaxStats(const cGame* game)
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_TEST_MAXSTATS");
        sOn = e && *e == '1';
    }
    const int st = game ? game->mCurrentStateID : 0;
    if (!sOn || !game || !game->AI || st < kGFSM_EventStart || st > kGFSM_Gate || !BackcountryEventNow())
        return;
    for (int k = 0; k < (sCfg.coop ? 2 : 1); k++) {     // (round K11b: co-op: both humans, each its profile)
        const cRider* human = game->AI->Riders[k];
        const int c = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
        if (c < 0 || c >= 10)
            continue;
        const tBEStatDefault& d = cBELibrary_statDefault[c];
        tBEStatDB& to = cBELibrary_profileLib[k][c].statDB;
        to.cSpeed = (signed char)(d.cMaxSpeed * 5);
        to.cAccel = (signed char)(d.cMaxAccel * 5);
        to.cTrick = (signed char)(d.cMaxTrick * 5);
        to.cEdging = (signed char)(d.cMaxEdging * 5);
        to.cSpin = (signed char)(d.cMaxSpin * 5);
        to.cToughness = (signed char)(d.cMaxToughness * 5);
        to.cStability = (signed char)(d.cMaxStability * 5);
        cBEStatInterface_currentStat[k][c] = to;
    }
}

/** Profile 0's ten records into @p path, and when @p race, the back end's race as a descriptor (@p path.race.txt). */
int DumpRecords(const char* path, int race)
{
    FILE* f = fopen(path, "wb");
    const size_t n = sizeof cBELibrary_profileLib[0];
    int ok = f && fwrite(cBELibrary_profileLib[0], 1, n, f) == n;
    if (f && fclose(f) != 0)
        ok = 0;
    if (!race)
        return ok;
    PcRaceDesc d;
    static char text[kPcRaceTextMax], name[512];
    snprintf(name, sizeof name, "%s.race.txt", path);
    FILE* g = PcRaceDescribe(&d) && PcRaceFormat(&d, text, (int)sizeof text) > 0 ? fopen(name, "w") : 0;
    if (g) {
        fputs(text, g);
        fclose(g);
    }
    return ok;
}

/**
 * SSX3_CTM_TEST_DUMP=FILE (round K3b's test, here for the backcountry events; outside a career segment): at the first
 * event start of a career backcountry event, profile 0's ten records into FILE and the back end's race as a
 * descriptor (FILE.race.txt), as event.cpp's for a Race; at the event's decided finish (its second finish-line tick:
 * the rewards given, as a segment's end commit sees them) the records again into FILE.end.
 */
void TestDump(const cGame* game)
{
    static int sOn = -1, sWas = -1, sFin = 0;
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_TEST_DUMP");
        sOn = e && *e;
    }
    if (!sOn || sOn == 3 || !game || PcCtmOn() || PcRollbackResimulating())
        return;
    const int state = game->mCurrentStateID;
    const int first = state != sWas;
    sWas = state;
    const char* path = getenv("SSX3_CTM_TEST_DUMP");
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (sOn == 1 && first && state == kGFSM_EventStart && BackcountryEventNow()) {
        sOn = 2;
        const int ok = DumpRecords(path, 1);
        HostLog("ctm", "SSX3_CTM_TEST_DUMP: profile 0's records at the start of the career's %s (location %d) written "
                "to %s (%s)", EventName(cBENewRaceInterface_newRace.cGameEvent),
                cBENewRaceInterface_newRace.iLocationIdx, path, ok ? "ok" : "failed");
        return;
    }
    sFin = state == kGFSM_Finishline ? sFin + 1 : 0;
    if (sOn != 2 || sFin != 2 || !gm || !gm->bIsEventDone)
        return;
    sOn = 3;
    char name[512];
    snprintf(name, sizeof name, "%s.end", path);
    const int ok = DumpRecords(name, 0);
    HostLog("ctm", "SSX3_CTM_TEST_DUMP: profile 0's records at the decided finish written to %s (%s)", name,
            ok ? "ok" : "failed");
}

/**
 * SSX3_CTM_EVENT_LOG=1 (round K3's test log, here for the backcountry events, offline careers too): at each heat's
 * first finish-line tick of a career backcountry event the handler's decision and the human's record.
 */
void EventLog(const cGame* game)
{
    static int sOn = -1, sWas = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_EVENT_LOG");
        sOn = e && *e == '1';
    }
    if (!sOn || !game || !game->AI || !SSXApp || !SSXApp->GameModeMan || PcRollbackResimulating())
        return;
    const int state = game->mCurrentStateID;
    const int first = state == kGFSM_Finishline && sWas != kGFSM_Finishline;
    sWas = state;
    if (!first || !BackcountryEventNow(1))
        return;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    const cRider* human = game->AI->Riders[0];
    const int ch = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
    if (ch < 0 || ch >= 10)
        return;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][ch];
    unsigned int peakFlags;
    memcpy(&peakFlags, (const char*)&r + kPeakFlagsAt, sizeof peakFlags);
    char who[120];
    int n = 0;
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < 2 && n < (int)sizeof who - 40; i++) {
        const cRider* rd = game->AI->Riders[i];
        n += snprintf(who + n, sizeof who - (size_t)n, "%s%d: c%d p%d s%u", i ? "; " : "", i,
                      rd ? (int)cBELibrary_getCharacterID(rd->mAIIndex) : -1, cGameModeMan_iRanking[i] + 1,
                      cGameModeMan::uiFinalScores[i]);
    }
    HostLog("ctm", "SSX3_CTM_EVENT_LOG: the career's %s at location %d, heat %d: next %d done %d; human place %d "
            "score %u; money %d earned %u; last event medal %d cash %u; peak flags 0x%05x; riders %s",
            EventName(cBENewRaceInterface_newRace.cGameEvent), cBENewRaceInterface_newRace.iLocationIdx, gm->iHeatNum,
            gm->iNextHeat, gm->bIsEventDone, cGameModeMan_iRanking[0] + 1, cGameModeMan::uiFinalScores[0], r.mMoney,
            r.mTotalMoneyEarned, cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -9,
            cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventCashReward : 0,
            peakFlags & 0xFFFFFu, who);
}

} // namespace

/**
 * ctm_rival_rand (cBEScoreInterface::processRiderRanking, around queueRivalResultMessage; pc_hook.h): a rival event's
 * result message picks its text with BXrand, the presentation's stream, which differs between the server, its clients
 * and the input log's re-run (found by the re-run of a lost rival heat: one message variant apart, the career hash
 * apart from the finish on). In a rival event career_rand's swap stands in, so the pick draws the career's own stream
 * (S12); for every other event (a Race's result queues no message) the hook does nothing, so their draws stay as
 * they were. Outside a career segment career_rand is inert itself.
 */
extern "C" void PcHook_ctm_rival_rand(int profile, int on)
{
    const int e = cBENewRaceInterface_newRace.cGameEvent;
    if (e == kGAMEEVENT_RIVALTIME || e == kGAMEEVENT_RIVALPOINTS)
        PcHook_career_rand(profile, on);
}

extern "C" void PcCtmPeakDiag(struct cGame* game)
{
    TestLoad(game);
    TestMaxStats(game);
    TestDump(game);
    EventLog(game);
}

extern "C" int PcCtmPeakKindOf(int event)
{
    return event == kGAMEEVENT_RIVALTIME || event == kGAMEEVENT_RIVALPOINTS ? kPcCtmPeakRival
           : RunPeak(event) >= 0 ? kPcCtmPeakRun : kPcCtmPeakNone;
}

extern "C" int PcCtmPeakEvent(const PcRaceDesc* d)
{
    return d && PcCtmPeakKindOf(d->gameEvent) != kPcCtmPeakNone;
}

namespace {
/**
 * Round K11b: a co-op backcountry event's descriptor (career 2): path 0, the event's mode, two humans (slots 0-1). A
 * rival event at a backcountry: the rival pair's members neither human rides in slots 2-3 (pair order), a stand-in
 * (a character neither human nor of the pair) for a human of the pair, 4 riders; both humans the pair: the duel, 2
 * riders. A peak run from its peak's backcountry, 2 riders. Round K16: both humans on the same rider too (each on its
 * own career; one of the pair twice: its other half and a stand-in). No stats_max, format, match, dropin,
 * career_commit lines.
 */
int CoopCheck(const PcRaceDesc* d, int rival, char* err, int errSize)
{
    const int where = rival ? -1 : kFirstBackcountry + RunPeak(d->gameEvent);
    int duel = 0, want[2] = {-1, -1};
    const int h0 = d->slot[0].character, h1 = d->riders > 1 ? d->slot[1].character : -1;
    const int at = rival ? CoopLineup(d->location, h0, h1, &duel, want) : d->location == where;
    const int ai = rival && !duel ? 2 : 0;
    int lineup = 1;
    for (int i = 0; i < ai && lineup; i++) {
        const int c = d->riders > 2 + i ? d->slot[2 + i].character : -1;
        int pair[2] = {-1, -1};
        Pair(d->location, pair);
        lineup = want[i] >= 0 ? c == want[i]
                              : c >= 0 && c < 10 && c != h0 && c != h1 && c != pair[0] && c != pair[1];
    }
    if (d->gamePath != 0 || d->fr.on || d->humans != 2 || d->statsMax || d->gameMode != ModeOf(d->gameEvent) || !at
        || d->ai != ai || d->riders != 2 + ai || d->mission || d->format || d->match.heats > 1
        || d->match.host >= 0 || d->dropIn || d->ctm.commitTicks || !lineup) {
        snprintf(err, (size_t)errSize, "career 2 without freeride 1: a co-op career %s (round K11b: path 0, mode %d, "
                 "%s, two humans%s, stats_max 0, no format, match, dropin or career_commit lines): path %d, mode %d, "
                 "event %d, location %d, humans %d, ai %d, riders %d, stats_max %d, characters %d %d %d %d",
                 EventName(d->gameEvent), ModeOf(d->gameEvent), rival ? "a backcountry (14-16)"
                 : where == 14 ? "from location 14" : where == 15 ? "from location 15" : "from location 16",
                 rival ? (duel ? " who are the rival pair (the duel: no AI)" : " and the rival pair in slots 2-3 (a "
                          "stand-in for a human of the pair)") : " alone", d->gamePath, d->gameMode, d->gameEvent,
                 d->location, d->humans, d->ai, d->riders, d->statsMax, h0, h1,
                 d->riders > 2 ? d->slot[2].character : -1, d->riders > 3 ? d->slot[3].character : -1);
        return 0;
    }
    return 1;
}
} // namespace

extern "C" int PcCtmPeakCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const int kind = PcCtmPeakKindOf(d->gameEvent);
    if (kind == kPcCtmPeakNone)
        return -1;
    const int rival = kind == kPcCtmPeakRival;
    if (d->ctm.on == 2)                                 // round K11b: the co-op versions
        return CoopCheck(d, rival, err, errSize);
    const int where = rival ? -1 : kFirstBackcountry + RunPeak(d->gameEvent);
    const int ai = rival ? 1 : 0;
    if (d->gamePath != 0 || d->fr.on || d->humans != 1 || d->statsMax || d->gameMode != ModeOf(d->gameEvent)
        || (rival ? d->location < kFirstBackcountry || d->location >= kFirstBackcountry + kBackcountries
                  : d->location != where)
        || d->ai != ai || d->riders != 1 + ai || d->mission || d->format || d->match.heats > 1 || d->match.host >= 0
        || d->dropIn || d->ctm.commitTicks
        || (rival && d->slot[1].character != Rival(d->location, d->slot[0].character))) {
        snprintf(err, (size_t)errSize, "career 1 without freeride 1: a career %s (round K3e: path 0, mode %d, %s, one "
                 "human%s, stats_max 0, no format, match, dropin or career_commit lines): path %d, mode %d, event %d, "
                 "location %d, humans %d, ai %d, riders %d, stats_max %d, slot 1 character %d", EventName(d->gameEvent),
                 ModeOf(d->gameEvent), rival ? "a backcountry (14-16)" : where == 14 ? "from location 14"
                 : where == 15 ? "from location 15" : "from location 16",
                 rival ? " and the rival (getRival's)" : " alone",
                 d->gamePath, d->gameMode, d->gameEvent, d->location, d->humans, d->ai, d->riders, d->statsMax,
                 d->riders > 1 ? d->slot[1].character : -1);
        return 0;
    }
    return 1;
}

extern "C" int PcCtmPeakBegin(const PcRaceDesc* d)
{
    memset(&sCfg, 0, sizeof sCfg);
    if (!d || !d->ctm.on || d->fr.on)
        return 0;
    sCfg.kind = PcCtmPeakKindOf(d->gameEvent);
    if (sCfg.kind == kPcCtmPeakNone)
        return 0;
    sCfg.event = d->gameEvent;
    sCfg.location = d->location;
    sCfg.coop = d->ctm.on == 2;
    int standIn = 0;
    if (sCfg.coop && sCfg.kind == kPcCtmPeakRival) {    // round K11b: the line-up (the descriptor's, checked)
        int want[2];
        CoopLineup(d->location, d->slot[0].character, d->slot[1].character, &sCfg.duel, want);
        sCfg.ai[0] = sCfg.duel ? -1 : d->slot[2].character;
        sCfg.ai[1] = sCfg.duel ? -1 : d->slot[3].character;
        standIn = !sCfg.duel && want[1] < 0;
    }
    char why[120];
    if (!PcCtmPeakUnlocked(d->gameEvent, d->location, PcCtmCareerCharacter(0), why, (int)sizeof why))
        HostFatal("ctm", "event segment: %s (the career's record, pinned): stopped, the event does not start", why);
    if (sCfg.coop) {                                    // round K11b: the host's mountain (CTM3_DESIGN.md 2.3 A)
        const int open1 = PcCtmPeakUnlockedFor(1, d->gameEvent, d->location, PcCtmCareerCharacter(1), why,
                                               (int)sizeof why);
        HostLog("ctm", "event segment in co-op: the %s on the host's mountain (the host's record has it open); the "
                "partner's record %s", EventName(d->gameEvent), open1 ? "has it open too" : "has it locked: the "
                "partner rides it with the host, its medal walk by its own record");
        if (sCfg.kind == kPcCtmPeakRival && sCfg.duel)
            HostLog("ctm", "event segment: location %d, the career's %s in co-op as a duel (the partners are the "
                    "peak's rival pair: no AI; the winner gold, the loser silver)", d->location,
                    EventName(d->gameEvent));
        else if (sCfg.kind == kPcCtmPeakRival)
            HostLog("ctm", "event segment: location %d, the career's %s in co-op: 2v2 against c%d and c%d (%s; %s); "
                    "the duo's gold for both careers, the heat again otherwise", d->location, EventName(d->gameEvent),
                    sCfg.ai[0], sCfg.ai[1], d->gameEvent == kGAMEEVENT_RIVALTIME ? "place points 3/2/1/0, a tie "
                    "by who crossed first" : "the added scores", standIn ? "the pair's rider and a stand-in for the "
                    "partner of the pair" : "the peak's rival pair");
        else
            HostLog("ctm", "event segment: location %d, the career's %s in co-op (both riders inside the goal; the "
                    "duo's medal the %s rider's tier; no contact between them)", d->location, EventName(d->gameEvent),
                    ModeOf(d->gameEvent) == kGAMEMODE_TIMECHALLENGE ? "slower" : "lower-scoring");
    }
    if (!sCfg.coop && sCfg.kind == kPcCtmPeakRival)
        HostLog("ctm", "event segment: location %d, the career's %s (path 0: %s, the human against the peak's rival; "
                "gold for a win, the heat again otherwise); the event starts as the map starts it offline",
                d->location, EventName(d->gameEvent), d->gameEvent == kGAMEEVENT_RIVALTIME ? "cGMRivalTimeHandler"
                : "cGMRivalPointHandler");
    else if (!sCfg.coop)
        HostLog("ctm", "event segment: location %d, the career's %s (path 0: %s, the human alone against the tier "
                "above its best medal; the run again over the goal); the Marathon's world (each location's sections, "
                "paths and finish line), the career's goal and rewards", d->location, EventName(d->gameEvent),
                d->gameEvent <= kGAMEEVENT_TIME_PEAK3 ? "cGMTimeHandler" : "cGMPointHandler");
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (sCfg.kind == kPcCtmPeakRun && gm) {
        // the race layer set the peak run's handler up at the descriptor's submit (PcNetMarathonSubmit, the game's
        // restart of a peak event), before the career's records were pinned: its goal tier came from another record
        // (cGMTimeHandler / cGMPointHandler::init read profile 0's best medal there). Set up again on the career's.
        gm->initGameMode(d->gameEvent);
        const int time = gm->iCurrModeHandler == cGameModeMan::kHANDLER_TIME;
        const cGameModeHandler* h = cGameModeMan_aHandler[gm->iCurrModeHandler];
        const int tier = !h ? -1 : time ? static_cast<const cGMTimeHandler*>(h)->mCurrentDifficulty
                                        : static_cast<const cGMPointHandler*>(h)->mCurrentDifficulty;
        HostLog("ctm", "the %s's handler set up on the career's record: goal tier %d (%s), %s %u, clock %u ticks",
                EventName(d->gameEvent), tier, tier == 2 ? "gold" : tier == 1 ? "silver" : "bronze",
                time ? "time to beat" : "points to beat", time ? static_cast<const cGMTimeHandler*>(h)->uiTimeToBeat
                : (unsigned int)static_cast<const cGMPointHandler*>(h)->uiScoreToBeat, gm->uiTimeLimit);
    }
    return 1;
}

extern "C" void PcCtmPeakEnd(void)
{
    const int at = sCfg.kind == kPcCtmPeakRun ? PcNetMarathonRiderLocation(0) : -1;
    const cGame* game = SSXApp ? SSXApp->Game : 0;
    if (at >= 0 && at != sCfg.location)        // (the hub's world goes on there: its "career's location" line)
        HostLog("ctm", "AI tick %d: the career's location %d -> %d (where the %s left the rider)",
                game && game->AI ? game->AI->AITick : -1, sCfg.location, at, EventName(sCfg.event));
    memset(&sCfg, 0, sizeof sCfg);
}

extern "C" int PcCtmPeakOn(void)
{
    return sCfg.kind;
}

extern "C" int PcCtmPeakHeatsMax(int heats)
{
    return sCfg.kind == kPcCtmPeakRun ? 1 : heats;
}

extern "C" void PcCtmPeakTickEnd(struct cGame* game)
{
    static int sLogged[2] = {-1, -1};           // (the log only: not simulation state)
    for (int k = 0; k < (sCfg.coop ? 2 : 1); k++) {     // (round K11b: each co-op rider in its own record)
        const int at = sCfg.kind == kPcCtmPeakRun && game ? PcNetMarathonRiderLocation(k) : -1;
        if (at < 0 || at >= kLocations)
            continue;
        void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
        if (at >= kHubFirst && at <= kHubLast)
            cBENewPlayerInterface_setLastHub(player, k, at);
        cBENewPlayerInterface_setFirstTimeOnTrack(player, 0, k, at);   // the visited flag (the location start's)
        if (at != sLogged[k] && !PcRollbackResimulating()) {
            sLogged[k] = at;
            HostLog("ctm", "the %s's rider %d at location %d: the record's visited flag%s, as the offline location "
                    "start", EventName(sCfg.event), k, at, at >= kHubFirst && at <= kHubLast ? " and last hub" : "");
        }
    }
}

// ---- Round K11b: the co-op rival events and peak runs (CTM3_DESIGN.md 4, 8; CTM3_TECH.md 11) ---------------------

namespace {

enum {
    kCoopRiders = 4                 ///< a co-op rival event's riders: the humans (0-1), the pair or a stand-in (2-3)
};

/** 1 while a co-op backcountry event's heat runs on the career's path (its game event and mode). */
int CoopNow()
{
    return sCfg.coop && BackcountryEventNow(1);
}

int TimeEvent()
{
    return ModeOf(sCfg.event) == kGAMEMODE_TIMECHALLENGE;
}

/** A co-op heat's outcome, from the game's own state once both humans are across (pure: the finish and the ranking
 *  read it the same way). */
struct Outcome {
    int decided;                    ///< the heat gives a medal (a win, the duel's end, a run inside its goal)
    int rank[2];                    ///< each human's medal rank (0 gold, 1 silver, 2 bronze, 3 none)
    int score[2];                   ///< each human's score for the game's platinum check (processRiderRanking)
    int duoPts, pairPts;            ///< rival events: the duo's and the pair's place points (time) or scores (points)
    int winner;                     ///< the duel: the winning human (0, 1), -1 none
    int value;                      ///< a peak run: the slower time / the lower score (the graded one)
};

Outcome CoopOutcome()
{
    Outcome o;
    memset(&o, 0, sizeof o);
    o.rank[0] = o.rank[1] = 3;
    o.winner = -1;
    const unsigned int* f = cGameModeMan::uiFinalScores;
    const int time = TimeEvent();
    const int dnf0 = cGameModeMan::bDidNotFinish[0], dnf1 = cGameModeMan::bDidNotFinish[1];
    if (sCfg.kind == kPcCtmPeakRival && sCfg.duel) {    // the duel: the better of the two, the other silver
        const int ok0 = !dnf0 && (time || f[0] > 0), ok1 = !dnf1 && (time || f[1] > 0);
        if (ok0 && (!ok1 || (time ? f[0] < f[1] : f[0] > f[1])))
            o.winner = 0;
        else if (ok1 && (!ok0 || (time ? f[1] < f[0] : f[1] > f[0])))
            o.winner = 1;
        o.decided = o.winner >= 0;
        for (int k = 0; k < 2 && o.decided; k++) {
            o.rank[k] = k == o.winner ? 0 : 1;          // (the loser's silver: the ranking hook gives it)
            o.score[k] = (int)f[k];                     // (each its own: a duel is one against one)
        }
        o.duoPts = (int)f[0];
        o.pairPts = (int)f[1];
        return o;
    }
    if (sCfg.kind == kPcCtmPeakRival) {                 // 2v2 against the pair (riders 2-3)
        if (time) {
            int place[kPcTeamRiders] = {-1, -1, -1, -1, -1, -1}, pts[kPcTeams] = {0}, at[kPcTeams] = {2};
            for (int i = 0; i < kCoopRiders; i++)
                place[i] = cGameModeMan_iRanking[i];
            PcTeamsPlaceScore(place, pts, at);          // round DUOUI: the event's teams (3 / 2 / 1 / 0 by place)
            o.duoPts = pts[0];
            o.pairPts = pts[1];
            o.decided = at[0] == 1;
            const unsigned int faster = f[0] < f[1] ? f[0] : f[1];
            o.score[0] = o.score[1] = (int)faster;      // (platinum: the faster human's time, answer 11)
        } else {
            o.duoPts = (int)PcTeamsSum(0, f, 0);
            o.pairPts = (int)PcTeamsSum(1, f, 0);
            o.decided = o.duoPts > o.pairPts;
            o.score[0] = o.score[1] = o.duoPts / 2;     // (platinum: the duo's score at twice the target, answer 11)
        }
        o.rank[0] = o.rank[1] = o.decided ? 0 : 1;      // (a rival event: first place gold, else none)
        return o;
    }
    // a peak run: both inside the goal; the duo's tier the slower time's / the lower score's (answer 12)
    const cGameModeMan* gm = cGameModeHandler_pManager;
    const cGameModeHandler* h = gm ? cGameModeMan_aHandler[gm->iCurrModeHandler] : 0;
    cBENewRaceInterface* race = cBENewRaceInterface_instance;
    if (!h || !race)
        return o;
    if (time) {
        const unsigned int v = dnf0 || dnf1 ? (unsigned int)kDnfTicks : f[0] > f[1] ? f[0] : f[1];
        const unsigned int goal = static_cast<const cGMTimeHandler*>(h)->uiTimeToBeat;
        o.value = (int)v;
        o.decided = !dnf0 && !dnf1 && v <= goal;
        const unsigned int t2 = (unsigned int)race->getPeakGoal(gm->iCurrentGameEvent, 2) * 60u;
        const unsigned int t1 = (unsigned int)race->getPeakGoal(gm->iCurrentGameEvent, 1) * 60u;
        const int r = t2 >= v ? 0 : t1 >= v ? 1 : 2;
        o.rank[0] = o.rank[1] = o.decided ? r : 3;
    } else {
        const int v = dnf0 || dnf1 ? 0 : (int)(f[0] < f[1] ? f[0] : f[1]);
        o.value = v;
        o.decided = !dnf0 && !dnf1 && v >= (int)gm->uiPointTarget;
        const int p2 = race->getPeakGoal(gm->iCurrentGameEvent, 2) * 100;
        const int p1 = race->getPeakGoal(gm->iCurrentGameEvent, 1) * 100;
        const int r = v >= p2 ? 0 : v >= p1 ? 1 : 2;
        o.rank[0] = o.rank[1] = o.decided ? r : 3;
    }
    o.score[0] = o.score[1] = o.value;                  // (no platinum on the peak runs: getPlatinumGoal's -1)
    return o;
}

} // namespace

extern "C" int PcCtmPeakRunMissed(unsigned int* goal, int* time, int* dnf)
{
    *goal = 0, *time = TimeEvent(), *dnf = 0;
    const cGameModeMan* gm = cGameModeHandler_pManager;
    const cGameModeHandler* h = gm ? cGameModeMan_aHandler[gm->iCurrModeHandler] : 0;
    if (!sCfg.coop || sCfg.kind != kPcCtmPeakRun || !h)
        return 0;
    *goal = *time ? (unsigned int)static_cast<const cGMTimeHandler*>(h)->uiTimeToBeat : gm->uiPointTarget;
    int missed = 0;
    for (int k = 0; k < 2; k++) {
        const unsigned int f = cGameModeMan::uiFinalScores[k];
        if (cGameModeMan::bDidNotFinish[k])
            *dnf |= 1 << k;
        if (cGameModeMan::bDidNotFinish[k] || (*time ? f > *goal : f < *goal))
            missed |= 1 << k;
    }
    return missed;
}

extern "C" int PcCtmPeakWhy(char* buf, int size, int outcome, const char* medal, int place, int score, int run)
{
    if (!sCfg.kind)
        return 0;
    const int rival = sCfg.kind == kPcCtmPeakRival;
    const int time = ModeOf(sCfg.event) == kGAMEMODE_TIMECHALLENGE;
    if (sCfg.coop && (outcome == 1 || (outcome == 2 && !rival))) {     // round K11b: the co-op versions' ends
        const Outcome o = CoopOutcome();
        if (rival && sCfg.duel)
            snprintf(buf, (size_t)size, "the event's end: the %s's duel won by the %s (%s %u / %u; heat %d of the "
                     "segment)", EventName(sCfg.event), o.winner == 1 ? "partner" : "host", time ? "times" : "scores",
                     cGameModeMan::uiFinalScores[0], cGameModeMan::uiFinalScores[1], run);
        else if (rival)
            snprintf(buf, (size_t)size, "the event's end: %s, the duo won the %s against the rival pair (%s %d to "
                     "%d, places %d and %d; heat %d of the segment)", medal, EventName(sCfg.event), time
                     ? "place points" : "scores", o.duoPts, o.pairPts, cGameModeMan_iRanking[0] + 1,
                     cGameModeMan_iRanking[1] + 1, run);
        else if (outcome == 1)
            snprintf(buf, (size_t)size, "the event's end: %s, the %s inside its goal for both, the %s %s %d (heat %d "
                     "of the segment)", medal, EventName(sCfg.event), time ? "slower" : "lower", time ? "time"
                     : "score", o.value, run);
        else
            snprintf(buf, (size_t)size, "the event's end: the %s missed its goal in co-op (the %s %s %d%s): no "
                     "medal, the run again from the top", EventName(sCfg.event), time ? "slower" : "lower",
                     time ? "time" : "score", o.value, time && o.value >= kDnfTicks ? ": out of its clock" : "");
        return 1;
    }
    if (outcome == 1 && rival)
        snprintf(buf, (size_t)size, "the event's end: %s, the %s won against the rival, place %d (heat %d of the "
                 "segment)", medal, EventName(sCfg.event), place, run);
    else if (outcome == 1)
        snprintf(buf, (size_t)size, "the event's end: %s, the %s inside its goal, %s %d (heat %d of the segment)",
                 medal, EventName(sCfg.event), time ? "time" : "score", score, run);
    else if (outcome == 2 && rival)
        snprintf(buf, (size_t)size, "the event's end: %d heats without a win against the rival (a quit's end)", run);
    else if (outcome == 2)
        snprintf(buf, (size_t)size, "the event's end: the %s missed its goal (%s %d%s): no medal, the run again from "
                 "the top", EventName(sCfg.event), time ? "time" : "score", score,
                 time && score >= kDnfTicks ? ": out of its clock" : "");
    else
        snprintf(buf, (size_t)size, "a quit in heat %d of the segment (the %s not decided)", run,
                 EventName(sCfg.event));
    return 1;
}

extern "C" int PcCtmPeakUnlocked(int event, int location, int character, char* why, int size)
{
    return PcCtmPeakUnlockedFor(0, event, location, character, why, size);
}

extern "C" int PcCtmPeakUnlockedFor(int rider, int event, int location, int character, char* why, int size)
{
    const int kind = PcCtmPeakKindOf(event);
    const int peak = kind == kPcCtmPeakRival ? location - kFirstBackcountry : RunPeak(event);
    if (kind == kPcCtmPeakNone || peak < 0 || peak >= kBackcountries || character < 0 || character >= 10
        || (kind == kPcCtmPeakRun && location != kFirstBackcountry + peak)) {
        snprintf(why, (size_t)size, "event %d at location %d is no backcountry event", event, location);
        return 0;
    }
    const int p = rider == 1 ? 1 : 0;           // (round K11b: rider 1 rides profile 1, the co-op partner's record)
    const cBECharProfileDB& r = cBELibrary_profileLib[p][character];
    if ((peak == 1 && r.bPeak2Locked) || (peak == 2 && r.bPeak3Locked)) {
        snprintf(why, (size_t)size, "Peak %d is locked for this rider", peak + 1);
        return 0;
    }
    cBENewPlayerInterface* np = cBENewPlayerInterface_instance;
    const int locked = !np ? 1 : kind == kPcCtmPeakRival
        ? np->isRivalEventLocked(p, character, peak, event == kGAMEEVENT_RIVALTIME)
        : np->isEventLocked(p, character, event);
    if (locked) {
        snprintf(why, (size_t)size, "the %s is locked for this rider (the map's rule)", EventName(event));
        return 0;
    }
    return 1;
}

/**
 * career_coop_rivals (cGMRivalTimeHandler::init, cGMRivalPointHandler::init, last; pc_hook.h): a co-op rival event's
 * line-up: the partner in rider 1 (its character and cheat character), the pair (or the pair's rider and the
 * stand-in) as AI riders 2-3 (cGFEventStartState gives AI rider i iCharacters[humans + i]); the duel has no AI.
 */
extern "C" void PcHook_career_coop_rivals(struct cGameModeMan* gm)
{
    if (!sCfg.coop || sCfg.kind != kPcCtmPeakRival || !gm || cBENewRaceInterface_newRace.cGamePath != 0)
        return;
    cBENewPlayerInterface* np = cBENewPlayerInterface_instance;
    const int p = np ? np->getHumanRider(true) : 1;
    if (np && p >= 0 && p < 10) {
        gm->iCharacters[p] = np->getRiderCharID(p);
        gm->iCheatCharacters[p] = np->getRiderCheatCharID(p);
    }
    gm->iNumberAI = sCfg.duel ? 0 : 2;
    for (int i = 0; i < 2; i++) {
        gm->iCharacters[2 + i] = sCfg.duel ? -1 : sCfg.ai[i];
        gm->iCheatCharacters[2 + i] = 0;
    }
    if (!PcRollbackResimulating())
        HostLog("ctm", "co-op %s heat %d: the humans c%d c%d; %s c%d c%d", EventName(sCfg.event), gm->iHeatNum,
                gm->iCharacters[0], gm->iCharacters[1], sCfg.duel ? "the duel (no AI;" : "against",
                gm->iCharacters[2], gm->iCharacters[3]);
}

extern "C" int PcCtmPeakCoopFinish(int idx)
{
    if (!CoopNow())
        return 0;
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    cGameModeMan* gm = cGameModeHandler_pManager;
    if (!ai || !gm || idx < 0 || idx >= 10 || !ai->Riders[idx])
        return 1;
    cRider* r = ai->Riders[idx];
    const int time = TimeEvent();
    const int over = ai->isRaceFinished();
    if (gm->bAreResultsLocked && over)
        return 1;                                   // (decided: a later finish, an AI's, changes nothing)
    if (!over || !r->isComputer()) {                // each rider's result, as its handler keeps it
        const int dnf = r->mDidNotFinish != 0;
        cGameModeMan::uiFinalScores[idx] = dnf ? (time ? (unsigned int)kDnfTicks : 0u)
                                         : time ? (unsigned int)r->mFinishTick
                                                : (unsigned int)r->mMetrix->Totals.TotalPoints;
        cGameModeMan::bDidNotFinish[idx] = dnf ? 1 : 0;
    }
    if (!over || !r->isHuman())
        return 1;                                   // (the partner still rides: its finish decides)
    const int racing = PcCtmPeakCoopRiders();       // (not the podium actors the duel's race also loads: 2 + AI)
    if (sCfg.kind == kPcCtmPeakRival) {             // the riders still riding by the game's estimate, then the places
        for (int i = 0; i < ai->NumberOfRidersAllocated && i < racing; i++) {
            cRider* x = ai->Riders[i];
            if (x && x->mFinishTime < 0.0f)
                cGameModeMan::uiFinalScores[i] = time ? (unsigned int)x->estimateFinishTick()
                                                      : (unsigned int)x->estimateFinishScore();
        }
        if (time)
            gm->sortTimes(racing);
        else
            gm->sortScores(racing);
    }
    gm->bAreResultsLocked = 1;
    const Outcome o = CoopOutcome();
    if (o.decided && sCfg.kind == kPcCtmPeakRival) {    // (the rival handlers' win)
        gm->bIsEventDone = 1;
        gm->iRestoreHeat = gm->iNextHeat;
        gm->iNextHeat = 0;
    } else if (o.decided) {                         // (the run handlers' inside the goal)
        gm->bIsEventDone = 1;
    } else if (sCfg.kind == kPcCtmPeakRun) {
        gm->iNextHeat = 1;                          // (missed: the run again, the hub's new segment: K3e)
    }
    if (sCfg.kind == kPcCtmPeakRun && o.decided)    // (the handler's own places: the tier as each human's)
        cGameModeMan_iRanking[0] = cGameModeMan_iRanking[1] = o.rank[0];
    for (int k = 0; k < 2; k++)
        if (ai->Riders[k])
            ai->Riders[k]->ShouldCelebrateAtFinish = o.decided && !cGameModeMan::bDidNotFinish[k]
                                                     && (!sCfg.duel || k == o.winner);
    if (!PcRollbackResimulating()) {
        if (sCfg.kind == kPcCtmPeakRival && sCfg.duel)
            HostLog("ctm", "co-op %s decided: the duel, %s %u / %u: %s", EventName(sCfg.event),
                    time ? "times" : "scores", cGameModeMan::uiFinalScores[0], cGameModeMan::uiFinalScores[1],
                    o.winner < 0 ? "no winner, the heat again" : o.winner == 0 ? "the host wins (gold), the partner "
                    "silver" : "the partner wins (gold), the host silver");
        else if (sCfg.kind == kPcCtmPeakRival)
            HostLog("ctm", "co-op %s decided: places %d %d | %d %d, the duo %d against the pair %d (%s): %s",
                    EventName(sCfg.event), cGameModeMan_iRanking[0] + 1, cGameModeMan_iRanking[1] + 1,
                    cGameModeMan_iRanking[2] + 1, cGameModeMan_iRanking[3] + 1, o.duoPts, o.pairPts,
                    time ? "place points" : "added scores", o.decided ? "the duo's win (gold)" : "the heat again");
        else
            HostLog("ctm", "co-op %s decided: %s %u / %u, the %s %d against the goal %u: %s",
                    EventName(sCfg.event), time ? "times" : "scores", cGameModeMan::uiFinalScores[0],
                    cGameModeMan::uiFinalScores[1], time ? "slower" : "lower", o.value,
                    time ? static_cast<const cGMTimeHandler*>(cGameModeMan_aHandler[gm->iCurrModeHandler])->uiTimeToBeat
                         : gm->uiPointTarget, o.decided ? (o.rank[0] == 0 ? "gold for both" : o.rank[0] == 1
                         ? "silver for both" : "bronze for both") : "missed: no medal, the run again");
    }
    return 1;
}

extern "C" int PcCtmPeakCoopRank(int k, int* rank, int* score, int* medal)
{
    if (!CoopNow() || k < 0 || k > 1)
        return 0;
    const Outcome o = CoopOutcome();
    *rank = o.rank[k];
    *score = o.score[k];
    *medal = sCfg.kind == kPcCtmPeakRival && sCfg.duel && o.decided && k != o.winner ? kMEDAL_SILVER : -1;
    return 1;
}

extern "C" int PcCtmPeakCoopHeat(int* duo, int* pts0, int* pts1)
{
    if (!CoopNow())
        return 0;
    const Outcome o = CoopOutcome();
    *duo = sCfg.duel ? (o.winner < 0 ? 0 : o.winner + 1) : o.decided ? 1 : 2;
    *pts0 = sCfg.kind == kPcCtmPeakRun ? o.value : o.duoPts;
    *pts1 = sCfg.kind == kPcCtmPeakRun ? o.rank[0] : o.pairPts;
    return 1;
}

extern "C" int PcCtmPeakCoopRiders(void)
{
    const cGameModeMan* gm = cGameModeHandler_pManager;
    if (!sCfg.coop || sCfg.kind == kPcCtmPeakNone || !gm)
        return 0;
    const int n = 2 + gm->iNumberAI;                // the humans and the handler's AI (a duel's and a run's: none)
    return n < 2 ? 2 : n > kCoopRiders ? kCoopRiders : n;
}

extern "C" int PcCtmPeakCoopKind(void)
{
    if (!sCfg.coop || sCfg.kind == kPcCtmPeakNone)
        return 0;
    return sCfg.kind == kPcCtmPeakRun ? kPcCtmCoopResultRun : sCfg.duel ? kPcCtmCoopResultDuel : kPcCtmCoopResultRival;
}

extern "C" int PcCtmPeakGhosts(void)
{
    return sCfg.coop && sCfg.kind == kPcCtmPeakRun;
}

extern "C" void PcCtmPeakCoopSilver(int k, int rider)
{
    cBERewardInterface* reward = cBERewardInterface_instance;
    if (!sCfg.coop || !sCfg.duel || !reward || cBENewRaceInterface_newRace.cGamePath != 0 || k < 0 || k > 1)
        return;
    sendPendingChallengeMessages();             // (processRiderRanking's path for a medal, its rival message given)
    reward->calculateUserTrackMedalRewards(k, cBELibrary_getCharacterID(rider), sCfg.event, sCfg.location,
                                           kMEDAL_SILVER);
}
