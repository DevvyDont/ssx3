// pc/ctm/event.cpp: online Conquer the Mountain, the solo event segment (round K3, 2026-12-21; docs/online/CTM3_TECH.md
// 5.2, 7.3, 8.1, 11; CTM3_DESIGN.md 1.2). Host build only; behind the race descriptor's "career 1" without
// "freeride 1": without it every function here returns at once and nothing changes.
//
// An event segment is one career event as one race session from the records the world segment committed (pc/ctm/ctm.cpp
// pins them): the course loads on the career's path (path 0) as the world circuit loads it, and the event starts as
// the event's gate starts it offline (cSectionMan::eventbegin: the track start goes on to the event start with its
// start flag 1; pc/net/freeride.cpp freeroam_track_start), so the retail handler runs the event: cGMRaceHandler's
// heats, line-ups, difficulty and the medal's rewards into the record (cGameModeMan::raceFinish), nothing of ours.
//  - A heat ends at the first finish-line tick E, as a match's heat does (pc/net/match.cpp; the results gate makes E
//    the same on every machine). By then the handler has decided at the human's finish: the next heat (top 3), the
//    same heat again (else), the event's end (the final's top 3: bIsEventDone, the medal and its cash in the record).
//  - Between heats no machine simulates past E + 1 (an online client: until E + 1 is confirmed); after a short wait
//    the next heat restarts as a match's (cGame::restart: the handler's next heat or the same one, its line-up's AI
//    riders loaded by EventStart on path 0; not the heat standings' kGFSM_NextHeat, whose transport waits on the
//    world's streaming while the AI ticks: pc/net/race.cpp PcRaceCareerHeatRestart), under the race's load and
//    barrier as a match's heat restart, its computer riders set up again as the offline next heat's new ones are
//    (PcCtmEventHeatComputers: the heat's path and rider difficulty, the final's rival on its shortcuts); the session
//    starts it at a server tick every machine shares (pc/net/netgame.cpp: the heat's START, through
//    pc/net/match.cpp's functions, which answer from here while an event segment runs). Race ticks run on across heats.
//  - The end: once the event is decided (or after kPcCtmEventRuns heats without it: a quit's end), the race is over at
//    E + 1 (pc/net/race.cpp race_hold) and the segment's end commit (pc/ctm/ctm.cpp) writes the record with the
//    event's rewards; a dedicated server exits after it.
//  - The rollback keeps the event page (its heats' results); the state hash takes it (PcCtmSimHash).
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "event.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned long long PlatNetNowNs(void);       // host/plat/udp.h
extern "C" int PlatInputFrame(void);                    // host/plat/input.h: the last sample's pad frame
extern "C" int PcNetConfirmedTick(void);    // pc/net/netgame.cpp: an online client's confirmed tick (else INT_MAX)
extern "C" void PcRaceHeatEndSign(struct cGame* game);  // pc/net/race.cpp
extern "C" int PcRaceCareerHeatRestart(struct cGame* game, int run, int base);
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern tBEStatDefault cBELibrary_statDefault[];         // be/belibrary: each character's start and maximum levels
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer, [3][10]: the attributes a race reads
extern unsigned int gNextEarningsLimit;                 // be/beintreward: the next earnings award's level (S13)
extern int gNextCollectiblesLimit[];                    // be/beintreward: per peak, the next collectibles award's
extern int gNextBigChallengesLimit[];                   //   and Big Challenges award's levels

namespace {

enum {
    kWaitMs = 1500,                 ///< between heats: the last picture held this long before the next heat's restart
    kHumanRider = 0,                ///< the human's rider (slot 0; one human)
    kRaceRiders = 6,                ///< the human and 5 AI riders (cGMRaceHandler: iNumberAI 5)
    kLastCourse = 13                ///< locations 0-13 are the courses (14-16 the backcountry peaks)
};

/** One heat as it ended (the first finish-line tick). */
struct Run {
    int heat;                       ///< the handler's heat (cGameModeMan::iHeatNum: 1, 2, 3 the final)
    int next;                       ///< its next (iNextHeat: heat + 1, the same again, 0 after the final)
    int place;                      ///< the human's place (1-6)
    int time;                       ///< the human's time (cGameModeMan::uiFinalScores: ticks)
    int done;                       ///< the event decided at this heat (bIsEventDone)
    int endTick;                    ///< E: the race tick
};

/** Simulation state: restored with the game by the rollback (one page, PcCtmEventRollRange). */
struct Sim {
    int on;                         ///< an event segment runs
    int run;                        ///< the heat under way: 1, 2, ... (a repeated heat counts again)
    int base;                       ///< its first race tick (run > 1)
    int endTick;                    ///< its end E, -1 before
    int outcome;                    ///< PcCtmEventOutcome after the last heat's end
    int medal;                      ///< cBERewardInterface::mLastEventMedal at the event's end (-1: none)
    unsigned int cash;              ///< mLastEventCashReward then
    Run runs[kPcCtmEventRuns];
    char pad[4096 - 7 * 4 - kPcCtmEventRuns * (int)sizeof(Run)];
} __attribute__((aligned(4096)));
Sim sSim;

/** Not simulation state: the between-heats wait and the logs. */
struct Cfg {
    int on;
    int location;
    unsigned long long cardNs;      ///< the wait's start (PlatNetNowNs; 0: none)
    int waitLogged;
    char why[160];                  ///< the end commit's reason
};
Cfg sCfg;

/** The heat under way is the event's last: decided (the game's own flag, live: set at the human's finish), or out of
 *  heats. */
int Last()
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    return (gm && gm->bIsEventDone) || sSim.outcome != kPcCtmEventRunning || sSim.run >= kPcCtmEventRuns;
}

const char* MedalName(int m)
{
    static const char* const kName[] = {"platinum", "gold", "silver", "bronze"};
    return m >= 0 && m < 4 ? kName[m] : "no medal";
}

} // namespace

extern "C" int PcCtmEventCheck(const PcRaceDesc* d, char* err, int errSize)
{
    if (d->gamePath != 0 || d->fr.on || d->humans != 1 || d->statsMax || d->gameMode != kGAMEMODE_RACE
        || d->gameEvent != kGAMEEVENT_RACE || d->location < 0 || d->location > kLastCourse || d->ai != 5
        || d->riders != kRaceRiders || d->mission || d->format || d->match.heats > 1 || d->match.host >= 0
        || d->dropIn || d->ctm.commitTicks) {
        snprintf(err, (size_t)errSize, "career 1 without freeride 1: a career event (round K3: a Race at a course, "
                 "path 0, one human and 5 AI, stats_max 0, no format, match, dropin or career_commit lines): path %d, "
                 "mode %d, event %d, location %d, humans %d, ai %d, riders %d, stats_max %d", d->gamePath, d->gameMode,
                 d->gameEvent, d->location, d->humans, d->ai, d->riders, d->statsMax);
        return 0;
    }
    return 1;
}

extern "C" void PcCtmEventBegin(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    memset(&sCfg, 0, sizeof sCfg);
    if (!d || !d->ctm.on || d->fr.on)
        return;
    sSim.on = 1;
    sSim.run = 1;
    sSim.endTick = -1;
    sSim.medal = -1;
    sCfg.on = 1;
    sCfg.location = d->location;
    HostLog("ctm", "event segment: location %d, the career's Race (path 0: cGMRaceHandler's heats, line-ups, "
            "difficulty and rewards); the event starts as its gate starts it offline", d->location);
}

extern "C" void PcCtmEventEnd(void)
{
    if (!sCfg.on)
        return;
    const Run* r = sSim.run >= 1 && sSim.run <= kPcCtmEventRuns ? &sSim.runs[sSim.run - 1] : 0;
    if (sSim.outcome == kPcCtmEventDone)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: %s, place %d in the final (heat %d of the segment)",
                 MedalName(sSim.medal), r ? r->place : 0, sSim.run);
    else if (sSim.outcome == kPcCtmEventRunsOut)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: %d heats without the final placed (a quit's end)",
                 sSim.run);
    else
        snprintf(sCfg.why, sizeof sCfg.why, "a quit in heat %d of the segment (the event not decided)", sSim.run);
    HostLog("ctm", "event over: %s; medal %s, cash $%u", sCfg.why, MedalName(sSim.medal), sSim.cash);
    sCfg.on = 0;
    sSim.on = 0;
}

extern "C" int PcCtmEventOn(void)
{
    return sCfg.on;
}

extern "C" const char* PcCtmEventWhy(const char* why)
{
    return sCfg.why[0] ? sCfg.why : why;
}

extern "C" int PcCtmEventHeats(void)
{
    if (!sCfg.on || !PcRaceActive())
        return 0;
    return Last() ? sSim.run : kPcCtmEventRuns;
}

extern "C" int PcCtmEventHeat(void)
{
    return sCfg.on && PcRaceActive() ? sSim.run : 0;
}

extern "C" void PcCtmEventTickEnd(struct cGame* game)
{
    if (!sCfg.on || !game || !game->AI || sSim.endTick >= 0)
        return;
    const int tick = PcRaceTick();
    if (tick < 0 || game->mCurrentStateID != kGFSM_Finishline)
        return;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    sSim.endTick = tick;                                        // the heat's end: the results gate's tick
    Run& r = sSim.runs[sSim.run - 1];
    r.heat = gm->iHeatNum;
    r.next = gm->iNextHeat;
    r.place = cGameModeMan_iRanking[kHumanRider] + 1;
    r.time = (int)cGameModeMan::uiFinalScores[kHumanRider];
    r.done = gm->bIsEventDone != 0;
    r.endTick = tick;
    if (r.done || sSim.run >= kPcCtmEventRuns) {
        sSim.outcome = r.done ? kPcCtmEventDone : kPcCtmEventRunsOut;
        sSim.medal = r.done && cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -1;
        sSim.cash = r.done && cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventCashReward : 0;
    }
    sCfg.cardNs = 0;
    sCfg.waitLogged = 0;
    if (PcRollbackResimulating())
        return;
    char who[200];
    int n = 0;
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kRaceRiders && n < (int)sizeof who - 32; i++) {
        const cRider* rd = game->AI->Riders[i];
        n += snprintf(who + n, sizeof who - (size_t)n, "%s%d: c%d p%d t%u", i ? "; " : "", i,
                      rd ? (int)cBELibrary_getCharacterID(rd->mAIIndex) : -1, cGameModeMan_iRanking[i] + 1,
                      cGameModeMan::uiFinalScores[i]);
    }
    HostLog("ctm", "event heat %d (segment heat %d) over at race tick %d: place %d, time %d; next heat %d; %s; "
            "riders %s", r.heat, sSim.run, tick, r.place, r.time, r.next, r.done ? "the event decided"
            : sSim.run >= kPcCtmEventRuns ? "out of heats" : "another heat", who);
}

extern "C" int PcCtmEventHold(struct cGame* game)
{
    if (!sCfg.on || sSim.endTick < 0 || Last() || !game)
        return 0;
    if (PcRaceTick() <= sSim.endTick)
        return 0;                                               // the heat's last tick (E + 1) runs first
    const int confirmed = PcNetConfirmedTick();
    if (confirmed < sSim.endTick + 1) {
        if (!sCfg.waitLogged++)
            HostLog("ctm", "event heat over at race tick %d: waiting for it to be confirmed (confirmed %d)",
                    sSim.endTick, confirmed);
        return 1;
    }
    const unsigned long long now = PlatNetNowNs();
    if (!sCfg.cardNs) {
        sCfg.cardNs = now;
        PcRaceHeatEndSign(game);                                // the finish line's Loading sign down
        HostLog("ctm", "event heat over (race tick %d): the next heat in %d ms (the handler's next heat and "
                "line-up, restarted as a match's heat)", sSim.endTick, kWaitMs);
    }
    if (now - sCfg.cardNs < (unsigned long long)kWaitMs * 1000000ull)
        return 1;
    const int base = sSim.endTick + 2;
    sSim.run++;
    sSim.base = base;
    sSim.endTick = -1;
    PcRaceCareerHeatRestart(game, sSim.run, base);
    return 1;
}

extern "C" unsigned long long PcCtmEventCardDueNs(void)
{
    return sCfg.on && sCfg.cardNs ? sCfg.cardNs + (unsigned long long)kWaitMs * 1000000ull : 0;
}

extern "C" void PcCtmEventHeatComputers(struct cGame* game)
{
    cAI* ai = game ? game->AI : 0;
    if (!sCfg.on || !ai)
        return;
    for (int i = 0; i < ai->NumberOfComputersAllocated && i < 5; i++) {
        cComputer* c = ai->Computers[i];
        if (!c)
            continue;
        c->Init();                                  // (as the offline next heat's new ones: cAI::initComputerRiders)
        c->setAttributeLevels();
        c->updateRiderDifficulty();
        ai->applyComputerRulesCustom(c);
    }
    if (!PcRollbackResimulating())
        HostLog("ctm", "event heat %d (segment heat %d): %d computer riders set up for it as the offline next heat's "
                "(Init, attribute levels, difficulty, custom rules)", SSXApp && SSXApp->GameModeMan
                ? SSXApp->GameModeMan->iHeatNum : -1, sSim.run, ai->NumberOfComputersAllocated);
}

extern "C" int PcCtmEventHeatBase(void)
{
    return sCfg.on && sSim.run > 1 ? sSim.base : 0;
}

extern "C" int PcCtmEventBetweenHeats(void)
{
    return sCfg.on && sSim.endTick >= 0 && !Last() && PcRaceActive() && PcRaceTick() > sSim.endTick;
}

extern "C" int PcCtmEventLockFrom(void)
{
    return sCfg.on && sSim.endTick >= 0 && !Last() ? sSim.endTick + 1 : -1;
}

extern "C" int PcCtmEventNextHeat(void)
{
    return sCfg.on && PcRaceActive() ? sSim.run : 0;
}

extern "C" int PcCtmEventOver(void)
{
    return sCfg.on && sSim.endTick >= 0 && Last() && PcRaceTick() > sSim.endTick
           && PcNetConfirmedTick() >= sSim.endTick + 1;
}

extern "C" void PcCtmEventRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sCfg.on ? *lo + (unsigned int)sizeof sSim : *lo;
}

extern "C" unsigned int PcCtmEventHash(unsigned int h)
{
    if (!sCfg.on)
        return h;
    const unsigned int* w = (const unsigned int*)&sSim;
    for (size_t i = 0; i < offsetof(Sim, pad) / 4; i++)
        h = (h ^ w[i]) * 16777619u;
    return h;
}

namespace {
/**
 * SSX3_CTM_TEST_MAXSTATS=1 (a test, round K3): in a career Race's start (EventStart to the gate, every heat's) the
 * human's record (profile 0) and the attributes a race reads go to the character's maximum (tBEStatDefault's cMax*
 * levels at 5 points each), so the test's autopilot places in the top 3 (at the fixture career's own attributes it
 * placed 6th). Every machine of a test sets it, offline or online, as a ride file; never in play.
 */
void TestMaxStats(cGame* game)
{
    static int sOn = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_TEST_MAXSTATS");
        sOn = e && *e == '1';
        if (sOn)
            HostLog("ctm", "SSX3_CTM_TEST_MAXSTATS: a career Race's rider at the character's maximum attributes from "
                    "each heat's start (a test)");
    }
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    const int st = game ? game->mCurrentStateID : 0;
    if (!sOn || !game || !game->AI || !gm || st < kGFSM_EventStart || st > kGFSM_Gate
        || cBENewRaceInterface_newRace.cGamePath != 0 || gm->iCurrModeHandler != cGameModeMan::kHANDLER_RACE)
        return;
    const cRider* human = game->AI->Riders[kHumanRider];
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
/**
 * SSX3_CTM_TEST_DUMP=FILE (a test, round K3b: the comparison starts both sides from one record): outside an event
 * segment, at the first change of a career's game flow (path 0) to the event start at a course (locations 0-13),
 * profile 0's ten records as they are (SSX3_NET_TABLES_DUMP's layout: tools/online/career_rec.py from-dump makes the
 * career file a segment starts from) and the back end's race as a descriptor (FILE.race.txt).
 */
void TestDump(cGame* game)
{
    static int sOn = -1, sWas = -1;
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_TEST_DUMP");
        sOn = e && *e;
    }
    if (sOn != 1 || !game || PcCtmEventOn() || PcRollbackResimulating())
        return;
    const int state = game->mCurrentStateID;
    const int first = state == kGFSM_EventStart && sWas != kGFSM_EventStart;
    sWas = state;
    const int loc = cBENewRaceInterface_newRace.iLocationIdx;
    if (!first || cBENewRaceInterface_newRace.cGamePath != 0 || loc < 0 || loc > kLastCourse)
        return;                                 // (a new career's opening EventStart at its peak: not an event)
    sOn = 2;                                    // once
    const char* path = getenv("SSX3_CTM_TEST_DUMP");
    FILE* f = fopen(path, "wb");
    const size_t n = sizeof cBELibrary_profileLib[0];
    const int ok = f && fwrite(cBELibrary_profileLib[0], 1, n, f) == n;
    if (f && fclose(f) != 0)
        f = 0;
    HostLog("ctm", "SSX3_CTM_TEST_DUMP: profile 0's records at the event start (location %d, earnings award at %u) "
            "written to %s (%s)", loc, gNextEarningsLimit, path, ok && f ? "ok" : "failed");
    PcRaceDesc d;                               // and the back end's race as a descriptor (FILE.race.txt)
    static char text[kPcRaceTextMax], name[512];
    snprintf(name, sizeof name, "%s.race.txt", path);
    FILE* g = PcRaceDescribe(&d) && PcRaceFormat(&d, text, (int)sizeof text) > 0 ? fopen(name, "w") : 0;
    if (g) {
        fputs(text, g);
        fclose(g);
    }
}
} // namespace

extern "C" void PcCtmEventDiag(struct cGame* game)
{
    static int sOn = -1, sWas = -1;
    TestMaxStats(game);
    TestDump(game);
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_EVENT_LOG");
        sOn = e && *e == '1';
    }
    if (!sOn || !game || !game->AI || !SSXApp || !SSXApp->GameModeMan || PcRollbackResimulating())
        return;
    const int state = game->mCurrentStateID;
    const int first = state == kGFSM_Finishline && sWas != kGFSM_Finishline;
    if (state != sWas)      // the flow's changes with the pad frame (a pad script's frame numbers: a test's route)
        HostLog("ctm", "SSX3_CTM_EVENT_LOG: game flow %d -> %d at pad frame %d (earnings award at %u)", sWas, state,
                PlatInputFrame(), gNextEarningsLimit);
    const int riding = state == kGFSM_Riding && sWas != kGFSM_Riding;
    sWas = state;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    if (riding && cBENewRaceInterface_newRace.cGamePath == 0 && gm->iCurrModeHandler == cGameModeMan::kHANDLER_RACE) {
        char ais[400];                          // each computer rider's difficulty as the heat's ride starts
        int an = 0;
        for (int i = 0; i < game->AI->NumberOfComputersAllocated && i < 5 && an < (int)sizeof ais - 80; i++) {
            const cComputer* c = game->AI->Computers[i];
            const cRider* rd = c;
            an += snprintf(ais + an, sizeof ais - (size_t)an, "%s%d: c%d sc %d path %d rider %.2f trick %.2f glue %d "
                           "band %.0f %.0f", i ? "; " : "", rd->mAIIndex, (int)cBELibrary_getCharacterID(rd->mAIIndex),
                           c->mShouldTakeShortcuts, (int)c->mPathDifficulty, (double)c->mRiderDifficulty,
                           (double)c->mTrickDifficulty, rd->mGlueStrengthLevel, (double)rd->mRubberBandBehind,
                           (double)rd->mRubberBandAhead);
        }
        HostLog("ctm", "SSX3_CTM_EVENT_LOG: heat %d riding: computers %s", gm->iHeatNum, ais);
    }
    if (!first || cBENewRaceInterface_newRace.cGamePath != 0 || gm->iCurrModeHandler != cGameModeMan::kHANDLER_RACE)
        return;
    const cRider* human = game->AI->Riders[kHumanRider];
    const int ch = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
    if (ch < 0 || ch >= 10)
        return;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][ch];
    const int loc = cBENewRaceInterface_newRace.iLocationIdx;
    char medals[kNumScoreTypes + 1];            // each score type's best medal: 0-3, '-' none
    int golds = 0;
    for (int k = 0; k < kNumScoreTypes; k++) {
        const int m = r.mScoreStats[k].BestMedal;
        medals[k] = m >= 0 && m <= 9 ? (char)('0' + m) : '-';
        golds += r.mScoreStats[k].iNumGoldOrPlat;
    }
    medals[kNumScoreTypes] = 0;
    char who[200];
    int n = 0;
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < kRaceRiders && n < (int)sizeof who - 32; i++) {
        const cRider* rd = game->AI->Riders[i];
        n += snprintf(who + n, sizeof who - (size_t)n, "%s%d: c%d p%d t%u", i ? "; " : "", i,
                      rd ? (int)cBELibrary_getCharacterID(rd->mAIIndex) : -1, cGameModeMan_iRanking[i] + 1,
                      cGameModeMan::uiFinalScores[i]);
    }
    HostLog("ctm", "SSX3_CTM_EVENT_LOG: location %d heat %d next %d done %d locked %d; human place %d time %u; "
            "character %d money %d earned %u difficulty %d difference %d; medals %s golds %d; last event medal %d "
            "cash %u; earnings award at %u, collectibles %d %d %d, Big Challenges %d %d %d; race difficulty %d; "
            "riders %s", loc, gm->iHeatNum, gm->iNextHeat, gm->bIsEventDone,
            gm->bAreResultsLocked, cGameModeMan_iRanking[kHumanRider] + 1, cGameModeMan::uiFinalScores[kHumanRider], ch,
            r.mMoney, r.mTotalMoneyEarned, r.mDifficulty, r.mDifference, medals, golds,
            cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -9,
            cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventCashReward : 0, gNextEarningsLimit,
            gNextCollectiblesLimit[0], gNextCollectiblesLimit[1], gNextCollectiblesLimit[2], gNextBigChallengesLimit[0],
            gNextBigChallengesLimit[1], gNextBigChallengesLimit[2], cBENewRaceInterface_newRace.cDifficultyLevel, who);
}
