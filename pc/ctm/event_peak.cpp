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
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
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
};
Cfg sCfg;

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
    const cRider* human = game->AI->Riders[0];
    const int c = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
    if (c < 0 || c >= 10)
        return;
    const tBEStatDefault& d = cBELibrary_statDefault[c];
    tBEStatDB& to = cBELibrary_profileLib[0][c].statDB;
    to.cSpeed = (signed char)(d.cMaxSpeed * 5);
    to.cAccel = (signed char)(d.cMaxAccel * 5);
    to.cTrick = (signed char)(d.cMaxTrick * 5);
    to.cEdging = (signed char)(d.cMaxEdging * 5);
    to.cSpin = (signed char)(d.cMaxSpin * 5);
    to.cToughness = (signed char)(d.cMaxToughness * 5);
    to.cStability = (signed char)(d.cMaxStability * 5);
    cBEStatInterface_currentStat[0][c] = to;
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

extern "C" int PcCtmPeakCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const int kind = PcCtmPeakKindOf(d->gameEvent);
    if (kind == kPcCtmPeakNone)
        return -1;
    if (d->ctm.on != 1) {
        snprintf(err, (size_t)errSize, "career %d: a co-op career's rival events and peak runs come with a later round "
                 "(K11b); event %d is a solo career event", d->ctm.on, d->gameEvent);
        return 0;
    }
    const int rival = kind == kPcCtmPeakRival;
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
    char why[120];
    if (!PcCtmPeakUnlocked(d->gameEvent, d->location, PcCtmCareerCharacter(0), why, (int)sizeof why))
        HostFatal("ctm", "event segment: %s (the career's record, pinned): stopped, the event does not start", why);
    if (sCfg.kind == kPcCtmPeakRival)
        HostLog("ctm", "event segment: location %d, the career's %s (path 0: %s, the human against the peak's rival; "
                "gold for a win, the heat again otherwise); the event starts as the map starts it offline",
                d->location, EventName(d->gameEvent), d->gameEvent == kGAMEEVENT_RIVALTIME ? "cGMRivalTimeHandler"
                : "cGMRivalPointHandler");
    else
        HostLog("ctm", "event segment: location %d, the career's %s (path 0: %s, the human alone against the tier "
                "above its best medal; the run again over the goal); the Marathon's world (each location's sections, "
                "paths and finish line), the career's goal and rewards", d->location, EventName(d->gameEvent),
                d->gameEvent <= kGAMEEVENT_TIME_PEAK3 ? "cGMTimeHandler" : "cGMPointHandler");
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (sCfg.kind == kPcCtmPeakRun && gm) {
        // the race layer set the peak run's handler up at the descriptor's submit (PcNetMarathonSubmit, the game's
        // restart of a peak event), before the career's records were pinned: its goal tier came from another record
        // (cGMTimeHandler / cGMPointHandler::init read profile 0's best medal there). Set up again on the career's.
        gm->initGameMode((unsigned int)d->gameEvent);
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
    static int sLogged = -1;                    // (the log only: not simulation state)
    const int at = sCfg.kind == kPcCtmPeakRun && game ? PcNetMarathonRiderLocation(0) : -1;
    if (at < 0 || at >= kLocations)
        return;
    void* player = cBE_getInterface_Fv(cBE_getBE(), 1);
    if (at >= kHubFirst && at <= kHubLast)
        cBENewPlayerInterface_setLastHub(player, 0, at);
    cBENewPlayerInterface_setFirstTimeOnTrack(player, 0, 0, at);   // the visited flag (the location start's)
    if (at != sLogged && !PcRollbackResimulating()) {
        sLogged = at;
        HostLog("ctm", "the %s's rider at location %d: the record's visited flag%s, as the offline location start",
                EventName(sCfg.event), at, at >= kHubFirst && at <= kHubLast ? " and last hub" : "");
    }
}

extern "C" int PcCtmPeakWhy(char* buf, int size, int outcome, const char* medal, int place, int score, int run)
{
    if (!sCfg.kind)
        return 0;
    const int rival = sCfg.kind == kPcCtmPeakRival;
    const int time = ModeOf(sCfg.event) == kGAMEMODE_TIMECHALLENGE;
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
    const int kind = PcCtmPeakKindOf(event);
    const int peak = kind == kPcCtmPeakRival ? location - kFirstBackcountry : RunPeak(event);
    if (kind == kPcCtmPeakNone || peak < 0 || peak >= kBackcountries || character < 0 || character >= 10
        || (kind == kPcCtmPeakRun && location != kFirstBackcountry + peak)) {
        snprintf(why, (size_t)size, "event %d at location %d is no backcountry event", event, location);
        return 0;
    }
    const cBECharProfileDB& r = cBELibrary_profileLib[0][character];
    if ((peak == 1 && r.bPeak2Locked) || (peak == 2 && r.bPeak3Locked)) {
        snprintf(why, (size_t)size, "Peak %d is locked for this rider", peak + 1);
        return 0;
    }
    cBENewPlayerInterface* np = cBENewPlayerInterface_instance;
    const int locked = !np ? 1 : kind == kPcCtmPeakRival
        ? np->isRivalEventLocked(0, character, peak, event == kGAMEEVENT_RIVALTIME)
        : np->isEventLocked(0, character, event);
    if (locked) {
        snprintf(why, (size_t)size, "the %s is locked for this rider (the map's rule)", EventName(event));
        return 0;
    }
    return 1;
}
