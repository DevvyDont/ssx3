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
//  - Round K3d: a Freestyle event (Slopestyle, Big Air, Super Pipe) rides this same segment on cGMBigAirHandler; its
//    descriptor rules, decision, heat line and test knobs are pc/ctm/event_trick.cpp's (dispatched on the event kind).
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
#include "be/beintmission.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "be/beintscore.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/teams.h"
#include "../net/rollback.h"
#include "coop.h"
#include "coopstand.h"
#include "event.h"
#include "eventvote.h"
#include "heatbody.h"
#include "../net/viewer.h"
#include "event_trick.h"
#include "event_peak.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" unsigned long long PlatNetNowNs(void);       // host/plat/udp.h
extern "C" int PlatInputFrame(void);                    // host/plat/input.h: the last sample's pad frame
extern "C" int PcNetIsServer(void);         // pc/net/netgame.cpp
extern "C" int PcNetConfirmedTick(void);    // pc/net/netgame.cpp: an online client's confirmed tick (else INT_MAX)
extern "C" void PcRaceHeatEndSign(struct cGame* game);  // pc/net/race.cpp
extern "C" int PcRaceCareerHeatRestart(struct cGame* game, int run, int base);
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern tBEMissionInfo cBELibrary_missionInfo[];        // be/beintmission: the 88 Big Challenges
extern tBELocationDB cBELibrary_locationDB[];          // be/beintnewrace: the 23 locations
extern tBEStatDefault cBELibrary_statDefault[];         // be/belibrary: each character's start and maximum levels
extern tBEStatDB cBEStatInterface_currentStat[][10];    // be/beintplayer, [3][10]: the attributes a race reads
extern unsigned int gNextEarningsLimit;                 // be/beintreward: the next earnings award's level (S13)
extern int gNextCollectiblesLimit[];                    // be/beintreward: per peak, the next collectibles award's
extern int gNextBigChallengesLimit[];                   //   and Big Challenges award's levels
extern "C" unsigned int GMrand(void);                   // main/gamemodehandler: the game modes' random stream
extern "C" void shuffleIntArray(int* arr, unsigned int n);
extern int cGameModeMan_iCharRank[];                    // main/gamemodehandler: the riders in place order (sortTimes)
extern cBERaceDB cBELibrary_raceDB;                     // be/belibrary: the race's riders (playerID per rider slot)

namespace {

enum {
    kWaitMs = 1500,                 ///< between heats: the last picture held this long before the next heat's restart
    kStandMs = 10500,               ///< round DUOUI: co-op: then the standings by team this long (server and clients)
    kAgainMs = 500,                 ///< round COCHAL: before a Restart Event's heat 1
    kHumanRider = 0,                ///< the human's rider (slot 0; one human)
    kRaceRiders = 6,                ///< the human and 5 AI riders (cGMRaceHandler: iNumberAI 5)
    kLastCourse = 13,               ///< locations 0-13 are the courses (14-16 the backcountry peaks)
    kLastRaceCourse = 4,            ///< locations 0-4 are the Race courses (round K11's co-op events)
    kPartner = 1,                   ///< round K11: the co-op partner's rider (slot 1, profile 1)
    kDuos = 3,                      ///< round K11: 2v2v2: the humans (riders 0-1), two AI duos (2-3, 4-5)
    kCoopAi = 4,                    ///< round K11: the AI riders of a co-op Race (6 riders - 2 humans: S25)
    kDnfTicks = 360000              ///< the handler's did-not-finish time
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

/** Round K11: a co-op heat's other half (the partner and the duos), beside its Run. */
struct CoopRun {
    int place1;                     ///< the partner's place (1-6)
    int time1;                      ///< the partner's time (ticks)
    int duo;                        ///< the humans' duo's place among the three (1-3)
    int points[kDuos];              ///< each duo's place points: the humans', AI duo A (riders 2-3), B (4-5)
    int medal;                      ///< the final's duo medal as a rank (0 gold, 1 silver, 2 bronze; 3 none); -1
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
    // round K11, a co-op event (hashed only then: a solo event's hash words as before)
    int coop;                       ///< "career 2": two humans, 2v2v2
    int medal1;                     ///< the partner's record's mLastEventMedal at the event's end (-1: none)
    unsigned int cash1;             ///< its mLastEventCashReward then
    int ranked;                     ///< the segment heat (run) whose lock gave both records their medal, 0 none
    CoopRun coopRuns[kPcCtmEventRuns];
    // round COCHAL: End Event and Restart Event (eventvote.cpp)
    PcCtmEventVote vote;
    int again;                      ///< the heat under way ended for a Restart Event: heat 1 next, a new event
    int cut;                        ///< PcCtmEventVoteWhat: the part ends for it (the server: PcCtmEventCutAsked)
    int first;                      ///< the segment heat the event started (again) at: 1, ...
    char pad[4096 - 14 * 4 - (int)sizeof(PcCtmEventVote)
             - kPcCtmEventRuns * (int)(sizeof(Run) + sizeof(CoopRun))];
} __attribute__((aligned(4096)));
Sim sSim;

/** Not simulation state: the between-heats wait and the logs. */
struct Cfg {
    int on;
    int location;
    unsigned long long cardNs;      ///< the wait's start (PlatNetNowNs; 0: none)
    int waitLogged;
    char why[160];                  ///< the end commit's reason
    int cut;                        ///< round CTMDROP1: the last event ended undecided (a Quit, the server's end)
};
Cfg sCfg;

/** The event decided at the heat under way: the game's own flag (live: set at the human's finish); round K3d: a
 *  Freestyle event's handler has none, its decision is the final placed (event_trick.cpp). */
int Decided()
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    return PcCtmTrickOn() ? PcCtmTrickDecided() : gm && gm->bIsEventDone;
}

/**
 * Round K14: an event's end clears every rider's first-time flag (bFirstTimeWorldCircuit, S13's globals), as the
 * offline PostEvent state does on the career's path (cGFPostEventState::gainFocus: setIsFirstTimeWC(i, 0) for each of
 * the race's riders), which an event segment, ended at E + 1, never reaches: so the end commit carries it.
 */
void PostEventFirstTime()
{
    if (cBENewRaceInterface_newRace.cGamePath != 0 || !cBENewPlayerInterface_instance)
        return;
    for (int i = 0; i < cBENewRaceInterface_newRace.iNumberRiders && i < kRaceRiders; i++)
        cBENewPlayerInterface_instance->setIsFirstTimeWC(i, 0);
}

/**
 * Round K14: the heat under way was a lost final (a Race's or a Freestyle event's, solo or the duo's: its results
 * locked with the final next again). Offline the final's standings then go back to the mountain (Cross and Down +
 * Cross both lead to PostEvent and the world; K3d's measurement) and the next entry starts at heat 1, so the segment
 * ends there as offline, where K3's rule retried the final in place. A rival event and a peak run keep theirs (their
 * own handlers: the repeat of a lost rival heat; a missed run ends its segment, round K3e).
 */
int LostFinal()
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    return sCfg.on && gm && !PcCtmPeakOn() && gm->iHeatNum == cGameModeMan::kFinalHeat && gm->bAreResultsLocked
           && gm->iNextHeat == cGameModeMan::kFinalHeat && !Decided();
}

/** Round K15: the event as the screens still show it once its part is over (sCfg goes with the end commit; the finish
 *  banner and overlays come after): co-op, Freestyle. */
struct Shown {
    int coop, trick;
    int given, medal[2];            ///< round K16: the ranking's: each career's medal (a duel's differ)
} sShown;

/** The heat under way is the event's last: decided, or out of heats (round K3e: a peak run's segment runs it once). */
int Last()
{
    if (sSim.again)
        return 0;                                       // (round COCHAL: a Restart Event)
    return Decided() || sSim.outcome != kPcCtmEventRunning || sSim.run >= PcCtmPeakHeatsMax(kPcCtmEventRuns);
}

const char* MedalName(int m)
{
    static const char* const kName[] = {"platinum", "gold", "silver", "bronze"};
    return m >= 0 && m < 4 ? kName[m] : "no medal";
}

/** Round K11: a co-op career Race runs (two humans, the career path's Race handler). */
int CoopRace()
{
    const cGameModeMan* gm = cGameModeHandler_pManager;
    return sCfg.on && sSim.coop && gm && gm->iCurrModeHandler == cGameModeMan::kHANDLER_RACE
           && cBENewRaceInterface_newRace.cGamePath == 0;
}

/** The rider of human @p k (0 the host, 1 the partner) and its character. */
int HumanRider(int k)
{
    const int r = cBENewPlayerInterface_instance ? cBENewPlayerInterface_instance->getHumanRider(k) : -1;
    return r >= 0 && r < kRaceRiders ? r : k;
}

int HumanChar(int k)
{
    return cBENewPlayerInterface_instance ? (int)cBENewPlayerInterface_instance->getRiderCharID(HumanRider(k)) : 0;
}

/**
 * Round K14: the partner as the game's rider 0, or back (its own inverse: call it before and after). The message
 * functions that processRiderRanking and the medal's rewards call (queueRivalResultMessage,
 * sendPendingChallengeMessages, queueRivalChallengeMessages, setChallengeMessagePending, queueForeshadowMessage:
 * fe/messagecenter.cpp) read and write rider 0's record only (getMessageList, isMessageFlagSet and setMessageFlag
 * take index 0; the challenges' checks read index 0's locks, played events and character), so the partner's ranking
 * queued its messages in the host's record (round K11b's finding). Every one of them finds its record through the
 * race's rider slots (cBELibrary_raceDB's playerID: getProfileIndex, getPlayerID, getHumanRider), so with slots 0 and
 * the partner's exchanged (and the inverse riderID with them) rider 0 is the partner: its profile 1, its character,
 * its own messages, flags, locks and played events, as an offline career of the partner's would see them. The
 * ranking itself then runs for rider 0 (profile 1), paying the partner's record as before. Nothing else runs in
 * between; the slots are put back at once.
 */
void PartnerAsRiderZero()
{
    const int h1 = HumanRider(1);
    if (h1 <= 0 || h1 >= kRaceRiders)
        return;
    int* pid = cBELibrary_raceDB.playerID;
    const int a = pid[0], b = pid[h1];
    pid[0] = b;
    pid[h1] = a;
    if (a >= 0 && a < kRaceRiders && b >= 0 && b < kRaceRiders) {
        const int t = cBELibrary_raceDB.riderID[a];
        cBELibrary_raceDB.riderID[a] = cBELibrary_raceDB.riderID[b];
        cBELibrary_raceDB.riderID[b] = t;
    }
}

/** The peak's rival pair (CTM3_DESIGN.md 1.3): Mac and Griff, Nate and Zoe, Psymon and Elise. */
void RivalPair(int location, int* a, int* b)
{
    const int peak = cBENewRaceInterface_instance ? cBENewRaceInterface_instance->getLocationPeak(location) : kPEAK_1;
    *a = peak == kPEAK_2 ? kCHAR_NATE : peak == kPEAK_3 ? kCHAR_PSYMON : kCHAR_MAC;
    *b = peak == kPEAK_2 ? kCHAR_ZOE : peak == kPEAK_3 ? kCHAR_ELISE : kCHAR_GRIFF;
}

/**
 * Round K11: the co-op event's line-ups (CTM3_DESIGN.md 5, the AI duos as the game's own line-ups): the humans in
 * riders 0 and 1, the AI duos in 2-3 and 4-5. Heat 1: the two cheat characters the game draws (GMrand, as
 * cGMRaceHandler::buildHeatLineups) as one duo, two others; heat 2: heat 1's best two AI as one duo (set at its start),
 * two new; the final: the peak's rival pair as one duo (a member who is one of the humans: a new rider stands in),
 * heat 2's best two (set at its start). The others are the characters 0-9 but the humans' and the pair's, shuffled
 * (shuffleIntArray, the game's stream).
 */
void CoopLineups(cGMRaceHandler* h)
{
    const int a = HumanChar(0), p = HumanChar(1);
    int r1, r2;
    RivalPair(cBENewRaceInterface_newRace.iLocationIdx, &r1, &r2);
    const int c0 = (int)(GMrand() % 7) + 10;
    const unsigned int roll = GMrand() % 6;
    const int c1 = (int)roll + 10 >= c0 ? (int)roll + 11 : (int)roll + 10;
    int pool[10], n = 0;
    for (int i = 0; i < 10; i++)
        if (i != a && i != p && i != r1 && i != r2)
            pool[n++] = i;
    shuffleIntArray(pool, (unsigned int)n);
    int k = 0;
    for (int row = 0; row < 3; row++) {
        h->mLineup[row][0] = a;
        h->mLineup[row][1] = p;
    }
    h->mLineup[0][2] = c0;
    h->mLineup[0][3] = c1;
    h->mLineup[0][4] = pool[k++];
    h->mLineup[0][5] = pool[k++];
    h->mLineup[1][2] = h->mLineup[1][3] = -1;   // (heat 1's best two AI, at heat 2's start)
    h->mLineup[1][4] = pool[k++];
    h->mLineup[1][5] = pool[k++];
    h->mLineup[2][2] = r1 == a || r1 == p ? pool[k++] : r1;
    h->mLineup[2][3] = r2 == a || r2 == p ? pool[k++] : r2;
    h->mLineup[2][4] = h->mLineup[2][5] = -1;   // (heat 2's best two AI, at the final's start)
}

/** The best two AI riders of the heat just ranked (cGameModeMan_iCharRank), their characters (a cheat character's
 *  own id), into @p dst[0..1] (as the game's fillOthers, both humans skipped). */
void CoopBestAi(int* dst)
{
    const cGameModeMan* gm = cGameModeHandler_pManager;
    const int h0 = HumanRider(0), h1 = HumanRider(1);
    int n = 0;
    for (int i = 0; i < 10 && n < 2; i++) {
        const int v = cGameModeMan_iCharRank[i];
        if (v == h0 || v == h1 || v < 0 || v >= kRaceRiders)
            continue;
        dst[n++] = gm->iCheatCharacters[v] ? gm->iCheatCharacters[v] : gm->iCharacters[v];
    }
}

/** The heat's line-up row into the game mode's characters (cGMRaceHandler::applyHeatLineup for two humans): a
 *  cheat character rides on the host's character, each human with its own cheat character. */
void CoopApply(cGMRaceHandler* h)
{
    cGameModeMan* gm = cGameModeHandler_pManager;
    const int k = gm->iHeatNum - 1 < 0 ? 0 : gm->iHeatNum - 1 > 2 ? 2 : gm->iHeatNum - 1;
    const int a = HumanChar(0);
    h->mLineup[k][0] = a;
    h->mLineup[k][1] = HumanChar(1);
    for (int i = 0; i < kRaceRiders; i++) {
        int id = h->mLineup[k][i];
        if (id >= 10) {
            gm->iCheatCharacters[i] = id;
            id = a;
        } else {
            gm->iCheatCharacters[i] = 0;
        }
        gm->iCharacters[i] = id;
    }
    for (int j = 0; j < 2; j++)
        gm->iCheatCharacters[HumanRider(j)] = cBENewPlayerInterface_instance
            ? cBENewPlayerInterface_instance->getRiderCheatCharID(HumanRider(j)) : 0;
}

/**
 * Round DUOUI: the co-op segment's teams (pc/net/teams.h), given with it: the humans' duo first; a Race's two AI duos
 * (riders 2-3 and 4-5) by the points of its riders' places (CTM3_DESIGN.md 5: 2v2v2); a Freestyle event's three duos on
 * the score sheet by points added (event_trick.cpp names them); a rival event's pair; a peak run, and the world, the
 * humans' alone.
 */
void GiveTeams(const PcRaceDesc* d)
{
    PcTeamTable t;
    memset(&t, 0, sizeof t);
    if (!d || d->ctm.on != 2 || d->humans != 2) {
        PcTeamsSet(0);
        return;
    }
    t.teams = 1;
    if (!d->fr.on && PcCtmTrickEvent(d)) {
        t.scoring = kPcTeamScoreSum;
        PcCtmTrickTeams(d, &t);
    } else if (!d->fr.on && d->gameEvent == kGAMEEVENT_RACE) {
        static const int kPoints[kPcTeamRiders] = {10, 8, 6, 4, 2, 1};      // (online's kPlacePoints)
        t.scoring = kPcTeamScorePlaces;
        memcpy(t.placePoints, kPoints, sizeof kPoints);
        t.teams = kDuos;
    } else if (!d->fr.on && (d->gameEvent == kGAMEEVENT_RIVALTIME || d->gameEvent == kGAMEEVENT_RIVALPOINTS)) {
        static const int kPoints[kPcTeamRiders] = {3, 2, 1, 0, 0, 0};       // (round K11b's)
        t.scoring = d->gameEvent == kGAMEEVENT_RIVALTIME ? kPcTeamScorePlaces : kPcTeamScoreSum;
        memcpy(t.placePoints, kPoints, sizeof kPoints);
        t.teams = 2;
        if (d->ai == 0) {                               // the duel: one against the other
            for (int i = 0; i < 2; i++) {
                t.team[i].riders = 1;
                t.team[i].rider[0].rider = i;
            }
            PcTeamsSet(&t);
            return;
        }
    }
    for (int i = 0; i < t.teams; i++) {
        if (t.team[i].riders)
            continue;                                   // (named above: on the sheet)
        t.team[i].riders = 2;
        for (int k = 0; k < 2; k++)
            t.team[i].rider[k].rider = i * 2 + k;
    }
    PcTeamsSet(&t);
}

/**
 * 2v2v2's scoring (CTM3_DESIGN.md 5): @p place[i] rider i's place (0-based), @p fin the final. The event's teams score
 * by their riders' places (pc/net/teams.h: a tie goes to the team with the better single place); the humans' is the
 * table's first, its place among them @p duo (1-3); in the final the medal as a rank (@p medal: 0 gold for 1st, 1 silver
 * for 2nd, 2 bronze for 3rd only when one of the humans placed in the top 3, else 3: none), 3 in heats 1-2. @return 1
 * when the duo goes on (heats 1-2: not last; the final: a medal), 0 when the heat is ridden again. The self-test's too.
 */
int CoopScore(const int place[kRaceRiders], int fin, int pts[kDuos], int* duo, int* medal)
{
    int all[kPcTeams] = {0, 0, 0, 0, 0, 0}, at[kPcTeams] = {kDuos};
    PcTeamsPlaceScore(place, all, at);
    for (int d = 0; d < kDuos; d++)
        pts[d] = all[d];
    *duo = at[0];
    const int top3 = (place[0] >= 0 && place[0] < 3) || (place[1] >= 0 && place[1] < 3);
    *medal = !fin ? 3 : *duo == 1 ? 0 : *duo == 2 ? 1 : top3 ? 2 : 3;
    return fin ? *medal < 3 : *duo < kDuos;
}

/**
 * SSX3_CTM_COOP_SCORE_TEST=1 (a test, round K11): at the first co-op event's start, every order of the six riders
 * (720) through CoopScore, heats and final, summed up in the log (how many go on, each medal, and the rule checks:
 * gold only for the duo first on points, bronze only with a human in the top 3, a tie by the better single place).
 */
void CoopScoreTest()
{
    const char* e = getenv("SSX3_CTM_COOP_SCORE_TEST");
    if (!e || *e != '1')
        return;
    int perm[kRaceRiders] = {0, 1, 2, 3, 4, 5}, n = 0, onHeat = 0, medals[4] = {0, 0, 0, 0}, bad = 0;
    for (;;) {
        int place[kRaceRiders], pts[kDuos], duo, medal;
        for (int i = 0; i < kRaceRiders; i++)
            place[perm[i]] = i;                 // perm: the riders in place order
        onHeat += CoopScore(place, 0, pts, &duo, &medal);
        const int on = CoopScore(place, 1, pts, &duo, &medal);
        medals[medal]++;
        n++;
        const int top3 = place[0] < 3 || place[1] < 3;
        int ahead = 0;                          // the duos with more points, or as many and a better single place
        for (int d = 1; d < kDuos; d++) {
            const int bd = place[2 * d] < place[2 * d + 1] ? place[2 * d] : place[2 * d + 1];
            const int bh = place[0] < place[1] ? place[0] : place[1];
            ahead += pts[d] > pts[0] || (pts[d] == pts[0] && bd < bh);
        }
        bad += duo != ahead + 1 || (medal == 0) != (duo == 1) || (medal == 2 && !top3) || (medal == 2 && duo != 3)
               || on != (medal < 3) || (duo == 2 && medal != 1);
        if (n <= 3 || (place[0] == 0 && place[1] == 5 && place[2] == 1))
            HostLog("ctm", "SSX3_CTM_COOP_SCORE_TEST: places %d %d | %d %d | %d %d: points %d / %d / %d, the duo %d, "
                    "the final's %s", place[0] + 1, place[1] + 1, place[2] + 1, place[3] + 1, place[4] + 1,
                    place[5] + 1, pts[0], pts[1], pts[2], duo, medal < 3 ? MedalName(medal + 1) : "no medal");
        int i = kRaceRiders - 2;                // the next order (lexicographic)
        while (i >= 0 && perm[i] > perm[i + 1])
            i--;
        if (i < 0)
            break;
        int j = kRaceRiders - 1;
        while (perm[j] < perm[i])
            j--;
        int t = perm[i];
        perm[i] = perm[j];
        perm[j] = t;
        for (int a = i + 1, b = kRaceRiders - 1; a < b; a++, b--) {
            t = perm[a];
            perm[a] = perm[b];
            perm[b] = t;
        }
    }
    // round K11b: two orders seen on K13's screens, named: the humans 1st and 3rd (10 + 6 = 16 points against 12 and
    // 3: the duo 1st, on in heats 1-2, gold in the final) and the humans 5th and 6th (2 + 1 = 3 points against 18 and
    // 10: the duo 3rd, the heat again; no medal in the final)
    static const int kCase[2][kRaceRiders] = {{0, 2, 1, 3, 4, 5}, {4, 5, 0, 1, 2, 3}};
    static const int kWant[2][5] = {{16, 1, 1, 0, 1}, {3, 3, 0, 3, 0}};   // points, the duo, on (heats), medal, on
    for (int c = 0; c < 2; c++) {
        int pts[kDuos], duo, medal, medalF;
        const int onH = CoopScore(kCase[c], 0, pts, &duo, &medal);
        const int onF = CoopScore(kCase[c], 1, pts, &duo, &medalF);
        const int ok = pts[0] == kWant[c][0] && duo == kWant[c][1] && onH == kWant[c][2] && medalF == kWant[c][3]
                       && onF == kWant[c][4];
        bad += !ok;
        HostLog("ctm", "SSX3_CTM_COOP_SCORE_TEST: the humans %d and %d: points %d / %d / %d, the duo %d, heats 1-2 %s, "
                "the final's %s: %s", kCase[c][0] + 1, kCase[c][1] + 1, pts[0], pts[1], pts[2], duo,
                onH ? "on" : "again", medalF < 3 ? MedalName(medalF + 1) : "no medal", ok ? "as the rules" : "WRONG");
    }
    HostLog("ctm", "SSX3_CTM_COOP_SCORE_TEST: %d orders: heats 1-2 go on %d; the final gold %d, silver %d, bronze %d, "
            "again %d; rule check failures %d", n, onHeat, medals[0], medals[1], medals[2], medals[3], bad);
}

/** A career's difficulty step for a Race win (@p up 1) or loss (0), as cBENewPlayerInterface::recordDifficultyWin /
 *  recordDifficultyLoss do for profile 0's (S16): here profile @p p's record of its rider's character; round K11b:
 *  @p which 0 the Freestyle difficulty (a co-op Freestyle event's). */
void CoopDifficulty(int p, int up, int which = 1)
{
    const int c = HumanChar(p);
    if (c < 0 || c >= 10)
        return;
    cBECharProfileDB& r = cBELibrary_profileLib[p][c];
    short level = which ? r.mDifficulty : r.mFreestyleDifficulty;
    short difference = which ? r.mDifference : r.mFreestyleDifference;
    if (up) {
        if (++difference >= 2) {
            if (level < 2)
                level++;
            difference = 0;
        }
    } else if (--difference < -1) {
        if (level != 0)
            level--;
        difference = 0;
    }
    (which ? r.mDifficulty : r.mFreestyleDifficulty) = level;
    (which ? r.mDifference : r.mFreestyleDifference) = difference;
}

} // namespace

extern "C" void PcCtmEventRivalPair(int location, int* a, int* b)
{
    RivalPair(location, a, b);
}

extern "C" void PcCtmEventCoopDifficulty(int profile, int which, int up)
{
    if (profile == 0 || profile == 1)
        CoopDifficulty(profile, up, which);
}

extern "C" int PcCtmEventGhosts(void)
{
    return sCfg.on && sSim.coop && (PcCtmTrickOn() || PcCtmPeakGhosts());
}

extern "C" int PcCtmEventCheck(const PcRaceDesc* d, char* err, int errSize)
{
    if (PcCtmTrickEvent(d))                             // round K3d: a Freestyle event (event_trick.cpp)
        return PcCtmTrickCheck(d, err, errSize);
    if (PcCtmPeakEvent(d))                              // round K3e: a rival event or a peak run (event_peak.cpp)
        return PcCtmPeakCheck(d, err, errSize);
    const int coop = d->ctm.on == 2;                    // round K11: a co-op Race (two humans, 4 AI, a Race course)
    if (coop && (d->gamePath != 0 || d->fr.on || d->humans != 2 || d->statsMax || d->gameMode != kGAMEMODE_RACE
                 || d->gameEvent != kGAMEEVENT_RACE || d->location < 0 || d->location > kLastRaceCourse
                 || d->ai != kCoopAi || d->riders != kRaceRiders || d->mission || d->format || d->match.heats > 1
                 || d->match.host >= 0 || d->dropIn || d->ctm.commitTicks)) {
        snprintf(err, (size_t)errSize, "career 2 without freeride 1: a co-op career event (round K11: a Race at a Race "
                 "course, path 0, two humans and 4 AI, stats_max 0, no format, match, dropin or career_commit lines): "
                 "path %d, mode %d, event %d, location %d, humans %d, ai %d, riders %d, stats_max %d", d->gamePath,
                 d->gameMode, d->gameEvent, d->location, d->humans, d->ai, d->riders, d->statsMax);
        return 0;
    }
    if (!coop && (d->gamePath != 0 || d->fr.on || d->humans != 1 || d->statsMax || d->gameMode != kGAMEMODE_RACE
        || d->gameEvent != kGAMEEVENT_RACE || d->location < 0 || d->location > kLastCourse || d->ai != 5
        || d->riders != kRaceRiders || d->mission || d->format || d->match.heats > 1 || d->match.host >= 0
        || d->dropIn || d->ctm.commitTicks)) {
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
    GiveTeams(d);                                       // round DUOUI: who rides with whom (pc/net/teams.h)
    PcCtmEventVoteBegin(0);
    PcCtmBodiesReset();                                 // round HEATBODY
    PcCtmTrickBegin(d);                                 // round K3d: a Freestyle event's part (event_trick.cpp)
    sShown.coop = d && d->ctm.on == 2 && !d->fr.on;     // round K15
    sShown.trick = PcCtmTrickOn();
    sShown.given = 0;
    if (!d || !d->ctm.on || d->fr.on)
        return;
    sSim.on = 1;
    sSim.run = 1;
    sSim.endTick = -1;
    sSim.medal = -1;
    sSim.medal1 = -1;
    sSim.coop = d->ctm.on == 2;
    sSim.first = 1;
    if (sSim.coop)
        PcCtmEventVoteBegin(&sSim.vote);                // round COCHAL: End Event, Restart Event
    sCfg.on = 1;
    if (sSim.coop && d->gameEvent == kGAMEEVENT_RACE)
        CoopScoreTest();
    sCfg.location = d->location;
    if (PcCtmTrickOn() || PcCtmPeakBegin(d))            // (round K3d's line is event_trick.cpp's; round K3e's
                                                        //  rival event or peak run: event_peak.cpp's)
        return;
    if (sSim.coop)
        HostLog("ctm", "event segment: location %d, the career's Race in co-op (path 0: 2v2v2, the humans' duo and two "
                "AI duos, place points 10/8/6/4/2/1; the duo's medal for both careers); the event starts as its gate "
                "starts it offline", d->location);
    else
        HostLog("ctm", "event segment: location %d, the career's Race (path 0: cGMRaceHandler's heats, line-ups, "
                "difficulty and rewards); the event starts as its gate starts it offline", d->location);
}

extern "C" void PcCtmEventEnd(void)
{
    if (!sCfg.on)
        return;
    const Run* r = sSim.run >= 1 && sSim.run <= kPcCtmEventRuns ? &sSim.runs[sSim.run - 1] : 0;
    const CoopRun* c = r ? &sSim.coopRuns[sSim.run - 1] : 0;
    const int peak = sSim.outcome == kPcCtmEventDone ? 1 : sSim.outcome == kPcCtmEventRunsOut ? 2 : 0;
    if (PcCtmPeakWhy(sCfg.why, (int)sizeof sCfg.why, peak, MedalName(sSim.medal), r ? r->place : 0, r ? r->time : 0,
                     sSim.run))
        ;                                               // round K3e: a rival event's or a peak run's (event_peak.cpp)
    else if (sSim.coop && sSim.outcome == kPcCtmEventDone && PcCtmTrickOn())     // round K11b: the duo's Freestyle
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: the duo's %s, the duo %d of 6 in the final (the duo's "
                 "score %d; heat %d of the segment)", MedalName(c && c->medal >= 0 && c->medal < 3 ? c->medal + 1
                 : -1), c ? c->duo : 0, (r && r->time > 0 ? r->time : 0) + (c && c->time1 > 0 ? c->time1 : 0),
                 sSim.run);
    else if (sSim.coop && sSim.outcome == kPcCtmEventDone)  // round K11: the duo's
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: the duo's %s, the duo %d of 3 in the final (places %d "
                 "and %d; heat %d of the segment)", MedalName(c && c->medal >= 0 && c->medal < 3 ? c->medal + 1 : -1),
                 c ? c->duo : 0, r ? r->place : 0, c ? c->place1 : 0, sSim.run);
    else if (sSim.coop && sSim.outcome == kPcCtmEventLost && PcCtmTrickOn())     // round K14: the duo's lost final
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: the duo lost the final, the duo %d of 6 (the duo's score "
                 "%d; heat %d of the segment): no medal, back to the mountain", c ? c->duo : 0,
                 (r && r->time > 0 ? r->time : 0) + (c && c->time1 > 0 ? c->time1 : 0), sSim.run);
    else if (sSim.coop && sSim.outcome == kPcCtmEventLost)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: the duo lost the final, the duo %d of 3 (places %d and "
                 "%d; heat %d of the segment): no medal, back to the mountain", c ? c->duo : 0, r ? r->place : 0,
                 c ? c->place1 : 0, sSim.run);
    else if (sSim.outcome == kPcCtmEventLost)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: the final lost, place %d (heat %d of the segment): no "
                 "medal, back to the mountain", r ? r->place : 0, sSim.run);
    else if (sSim.outcome == kPcCtmEventDone)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: %s, place %d in the final (heat %d of the segment)",
                 MedalName(sSim.medal), r ? r->place : 0, sSim.run);
    else if (sSim.outcome == kPcCtmEventRunsOut)
        snprintf(sCfg.why, sizeof sCfg.why, "the event's end: %d heats without the final placed (a quit's end)",
                 sSim.run);
    else
        snprintf(sCfg.why, sizeof sCfg.why, "a quit in heat %d of the segment (the event not decided)", sSim.run);
    if (sSim.coop)
        HostLog("ctm", "event over: %s; medal %s, cash $%u; partner medal %s, cash $%u", sCfg.why,
                MedalName(sSim.medal), sSim.cash, MedalName(sSim.medal1), sSim.cash1);
    else
        HostLog("ctm", "event over: %s; medal %s, cash $%u", sCfg.why, MedalName(sSim.medal), sSim.cash);
    sCfg.cut = sSim.outcome != kPcCtmEventDone && sSim.outcome != kPcCtmEventRunsOut
               && sSim.outcome != kPcCtmEventLost;
    PcCtmPeakEnd();
    PcCtmEventVoteBegin(0);
    sCfg.on = 0;
    sSim.on = 0;
}

extern "C" int PcCtmEventOn(void)
{
    return sCfg.on;
}

extern "C" int PcCtmEventRiding(void)
{
    return sCfg.on && PcRaceActive() && PcRaceTick() >= 0 && sSim.endTick < 0 && !sSim.cut && SSXApp && SSXApp->Game
           && SSXApp->Game->mCurrentStateID == kGFSM_Riding;
}

extern "C" int PcCtmEventRestartOk(void)
{
    // (a peak run's restart is a new part, as its missed goal's; else the three heats must fit after this one)
    return sCfg.on && sSim.coop && (PcCtmPeakHeatsMax(kPcCtmEventRuns) == 1 || sSim.run <= kPcCtmEventRuns - 3);
}

extern "C" int PcCtmEventCutAsked(void)
{
    return sCfg.on ? sSim.cut : 0;
}

extern "C" int PcCtmEventAgreed(void)
{
    return sSim.coop && (sSim.cut || (sSim.vote.outcome == 1 && sSim.vote.apply));
}

extern "C" int PcCtmEventCut(void)
{
    return !sCfg.on && sCfg.cut;
}

extern "C" const char* PcCtmEventWhy(const char* why)
{
    return sCfg.why[0] ? sCfg.why : why;
}

extern "C" int PcCtmEventHeats(void)
{
    if (!sCfg.on || !PcRaceActive())
        return 0;
    return Last() ? sSim.run : PcCtmPeakHeatsMax(kPcCtmEventRuns);   // (round K3e: a peak run's 1)
}

extern "C" int PcCtmEventHeat(void)
{
    return sCfg.on && PcRaceActive() ? sSim.run : 0;
}

/**
 * Rider @p i's place, from 1; 0: none. Round K16: a peak run under its goal ranks nobody: the places keep the 9s they
 * are cleared to, and the hub's records took 151587082 (0x09090909 + 1) from the server's line.
 */
extern "C" int PcCtmEventPlace(int i)
{
    const int place = cGameModeMan_iRanking[i] + 1;
    return place >= 1 && place <= kRaceRiders ? place : 0;
}

extern "C" void PcCtmEventTickEnd(struct cGame* game)
{
    if (!sCfg.on || !game || !game->AI || sSim.endTick >= 0)
        return;
    PcCtmPeakTickEnd(game);                     // round K3e: a peak run's locations in the record (event_peak.cpp)
    const int tick = PcRaceTick();
    if (tick < 0 || sSim.cut)
        return;
    const int over = game->mCurrentStateID == kGFSM_Finishline;
    int voted = sSim.coop ? over ? PcCtmEventVoteHeatEnd() : PcCtmEventVoteTick() : 0;     // round COCHAL
    if (over && (Decided() || LostFinal()))
        voted = 0;                                              // (the event is over: its own end stands)
    if (voted == kPcCtmVoteEnd || (voted && PcCtmPeakHeatsMax(kPcCtmEventRuns) == 1)) {
        sSim.cut = voted;                                       // (a peak run's restart: the hub's new part of it)
        if (!PcRollbackResimulating())
            HostLog("ctm", "co-op event: %s at race tick %d: this part ends", voted == kPcCtmVoteEnd ? "End Event"
                    : "Restart Event", tick);
        return;
    }
    if (voted) {
        sSim.endTick = tick;
        sSim.again = 1;
        sCfg.cardNs = 0;
        sCfg.waitLogged = 0;
        if (!PcRollbackResimulating())
            HostLog("ctm", "co-op event: Restart Event at race tick %d (segment heat %d): heat 1 again", tick,
                    sSim.run);
        return;
    }
    if (!over)
        return;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    sSim.endTick = tick;                                        // the heat's end: the results gate's tick
    Run& r = sSim.runs[sSim.run - 1];
    r.heat = gm->iHeatNum;
    r.next = gm->iNextHeat;
    r.place = PcCtmEventPlace(kHumanRider);
    r.time = (int)cGameModeMan::uiFinalScores[kHumanRider];    // (round K3d: a Freestyle event's score, below)
    r.done = Decided();
    const int lost = !r.done && LostFinal();                    // round K14: a lost final ends the event (offline's)
    r.endTick = tick;
    if (sSim.coop) {                                            // round K11: the partner (its medal: the lock's)
        CoopRun& c = sSim.coopRuns[sSim.run - 1];
        c.place1 = PcCtmEventPlace(kPartner);
        c.time1 = (int)cGameModeMan::uiFinalScores[kPartner];
        int duo, p0, p1;
        if (PcCtmTrickCoopHeat(&c.place1, &c.time1)) {          // round K11b: Freestyle: the duo's place, own score
            r.place = c.place1;
            c.duo = c.place1;
        } else if (PcCtmPeakCoopHeat(&duo, &p0, &p1)) {         // a rival event's, a peak run's
            c.duo = duo;
            c.points[0] = p0;
            c.points[1] = p1;
        }
        if (!CoopRace() && !r.done)
            c.medal = -1;                                       // (undecided: no duo medal; the ranking sets one)
    }
    const int heats = PcCtmPeakHeatsMax(kPcCtmEventRuns);    // round K3e: a peak run's segment runs it once
    if (r.done || lost || sSim.run >= heats) {
        sSim.outcome = r.done ? kPcCtmEventDone : lost ? kPcCtmEventLost : kPcCtmEventRunsOut;
        if (r.done || lost)
            PostEventFirstTime();                               // round K14: PostEvent's first-time flags (S13)
        if (!sSim.coop) {
            sSim.medal = r.done && cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -1;
            sSim.cash = r.done && cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventCashReward : 0;
        }
    }
    sCfg.cardNs = 0;
    sCfg.waitLogged = 0;
    if (PcCtmTrickOn()) {                                       // round K3d: the heat's score and line (its own)
        r.time = PcCtmTrickHeatEnd(sSim.run, tick, r.place, r.next, r.done ? "the event decided"
                                   : lost ? "the final lost: the event over, as offline"
                                   : sSim.run >= kPcCtmEventRuns ? "out of heats" : "another heat");
        if (sSim.coop) {                                        // round K11b: the duo's score (the screens' points)
            CoopRun& c = sSim.coopRuns[sSim.run - 1];
            c.points[0] = (r.time > 0 ? r.time : 0) + (c.time1 > 0 ? c.time1 : 0);
        }
        return;
    }
    if (PcRollbackResimulating())
        return;
    char who[200];
    int n = 0;
    const int racing = PcCtmPeakCoopRiders() ? PcCtmPeakCoopRiders() : kRaceRiders;   // round K11b: no podium actors
    for (int i = 0; i < game->AI->NumberOfRidersAllocated && i < racing && n < (int)sizeof who - 32; i++) {
        const cRider* rd = game->AI->Riders[i];
        n += snprintf(who + n, sizeof who - (size_t)n, "%s%d: c%d p%d t%u", i ? "; " : "", i,
                      rd ? (int)cBELibrary_getCharacterID(rd->mAIIndex) : -1, PcCtmEventPlace(i),
                      cGameModeMan::uiFinalScores[i]);
    }
    HostLog("ctm", "event heat %d (segment heat %d) over at race tick %d: place %d, time %d; next heat %d; %s; "
            "riders %s", r.heat, sSim.run, tick, r.place, r.time, r.next, r.done ? "the event decided"
            : lost ? "the final lost: the event over, as offline" : sSim.run >= heats ? "out of heats"
            : "another heat", who);
    if (sSim.coop && CoopRace()) {
        const CoopRun& c = sSim.coopRuns[sSim.run - 1];
        HostLog("ctm", "co-op event heat %d (segment heat %d): partner place %d, time %d; the duo %d of 3, points %d / "
                "%d / %d", r.heat, sSim.run, c.place1, c.time1, c.duo, c.points[0], c.points[1], c.points[2]);
    } else if (sSim.coop) {                                     // round K11b: a rival event's, a peak run's
        const CoopRun& c = sSim.coopRuns[sSim.run - 1];
        HostLog("ctm", "co-op event heat %d (segment heat %d): partner place %d, %s %d; the duo's result %d (%d / %d)",
                r.heat, sSim.run, c.place1, gm->iCurrModeHandler == cGameModeMan::kHANDLER_RIVALPOINT
                || gm->iCurrModeHandler == cGameModeMan::kHANDLER_POINT ? "score" : "time", c.time1, c.duo,
                c.points[0], c.points[1]);
    }
}

/** From a heat's end to the next heat's restart (ms). */
static int GapMs()
{
    return sSim.again ? kAgainMs : sSim.coop ? kWaitMs + kStandMs : kWaitMs;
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
                "line-up, restarted as a match's heat)", sSim.endTick, GapMs());
    }
    const int left = GapMs() - (int)((now - sCfg.cardNs) / 1000000ull);
    if (left > 0) {
        if (sSim.coop && !sSim.again && left <= kStandMs)
            PcCtmStandFrame(game, left);
        return 1;
    }
    PcCtmStandClose(game);
    const int base = sSim.endTick + 2;
    sSim.run++;
    sSim.base = base;
    sSim.endTick = -1;
    if (sSim.again) {
        // round COCHAL: a new event to its handler, as cGameModeMan::initGameMode starts one: heat 1, new line-ups
        cGameModeMan* gm = SSXApp->GameModeMan;
        gm->bIsEventDone = true;
        gm->bAreResultsLocked = false;
        gm->iNextHeat = 0;
        gm->iRestoreHeat = 0;
        sSim.again = 0;
        sSim.first = sSim.run;
        sSim.ranked = 0;
    }
    PcRaceCareerHeatRestart(game, sSim.run, base);
    return 1;
}

extern "C" unsigned long long PcCtmEventCardDueNs(void)
{
    return sCfg.on && sCfg.cardNs ? sCfg.cardNs + (unsigned long long)GapMs() * 1000000ull : 0;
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

extern "C" int PcCtmEventCoopResult(struct PcCtmCoopResult* out)
{
    if (!sCfg.on || !sSim.coop || !out)
        return 0;
    const int run = sSim.endTick >= 0 && !sSim.again ? sSim.run : sSim.run - 1;
    if (run < sSim.first || run > kPcCtmEventRuns)
        return 0;
    const Run& r = sSim.runs[run - 1];
    const CoopRun& c = sSim.coopRuns[run - 1];
    out->run = run;
    out->heat = r.heat;
    out->next = r.next;
    out->over = run == sSim.run && sSim.endTick >= 0;
    out->last = out->over && Last();
    out->endTick = r.endTick;
    out->place[0] = r.place;
    out->place[1] = c.place1;
    out->duo = c.duo;
    for (int d = 0; d < kDuos; d++)
        out->points[d] = c.points[d];
    out->duoMedal = c.medal;
    out->medal[0] = sSim.medal;
    out->medal[1] = sSim.medal1;
    out->cash[0] = sSim.cash;
    out->cash[1] = sSim.cash1;
    out->own[0] = r.time;
    out->own[1] = c.time1;
    const int peak = PcCtmPeakCoopKind();                  // round K11b: what points[] holds, by the event's kind
    out->kind = PcCtmTrickOn() ? kPcCtmCoopResultFreestyle : peak ? peak : kPcCtmCoopResultRace;
    return 1;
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
    const size_t n = (sSim.coop ? offsetof(Sim, pad) : offsetof(Sim, coop)) / 4;  // (round K11's words: co-op only)
    for (size_t i = 0; i < n; i++)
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
    for (int p = 0; p < (sSim.coop ? 2 : 1); p++) {    // (round K11: both humans of a co-op event, each its profile)
        const cRider* human = game->AI->Riders[p ? kPartner : kHumanRider];
        const int c = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
        if (c < 0 || c >= 10)
            continue;
        const tBEStatDefault& d = cBELibrary_statDefault[c];
        tBEStatDB& to = cBELibrary_profileLib[p][c].statDB;
        to.cSpeed = (signed char)(d.cMaxSpeed * 5);
        to.cAccel = (signed char)(d.cMaxAccel * 5);
        to.cTrick = (signed char)(d.cMaxTrick * 5);
        to.cEdging = (signed char)(d.cMaxEdging * 5);
        to.cSpin = (signed char)(d.cMaxSpin * 5);
        to.cToughness = (signed char)(d.cMaxToughness * 5);
        to.cStability = (signed char)(d.cMaxStability * 5);
        cBEStatInterface_currentStat[p][c] = to;
    }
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
    PcCtmTrickDiag(game);           // round K3d: a Freestyle event's log and test knob (event_trick.cpp)
    PcCtmPeakDiag(game);            // round K3e: the backcountry events' tests (event_peak.cpp)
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

// ---- Round K11: a co-op career Race (CTM3_DESIGN.md 5, 8, 10.3; CTM3_TECH.md 11; CTM.md: S25, S16, S18) ----------
//
// "career 2" without "freeride 1": the two humans (riders 0 and 1, profiles 0 and 1, each on its own career) and four
// AI riders race the career's Race at a Race course, its three heats, as two AI duos and the humans' duo (2v2v2). The
// game's handler (cGMRaceHandler) is the solo one (iNumberAI 5, one human ranked, the medal for the last human across);
// with co-op on its init and raceFinish are these (hooks career_coop_heat, career_coop_finish), the medals at the
// results' lock (career_coop_ranking) go to both records, and the computers' difficulty is the higher career's
// (career_difficulty). Everything else (the riders' load, the race, the finish, the records' rewards) is the game's.

/**
 * career_coop_heat (cGMRaceHandler::init; pc_hook.h): a co-op Race's heat start: cGMRaceHandler::init's own steps
 * with four AI riders (S25: five overran the six slots, CTM.md 6.1) and the co-op line-ups (CoopLineups, CoopBestAi,
 * CoopApply in place of buildHeatLineups, fillOthers and applyHeatLineup). Path 0 only (a co-op event's).
 * @return 1 when handled (a co-op Race), else 0
 */
extern "C" int PcHook_career_coop_heat(struct cGMRaceHandler* h)
{
    if (!CoopRace() || !h)
        return 0;
    cGameModeMan* gm = cGameModeHandler_pManager;
    gm->bAreResultsLocked = 0;
    gm->iHeatNum = gm->iNextHeat;
    gm->uiPointTarget = 0;
    gm->bHasPointTarget = 0;
    switch (gm->iHeatNum) {
    case 0:
    case cGameModeMan::kHeat1:
        gm->bIsLastHeat = 0;
        gm->iHeatNum = 1;
        gm->iSimAI = 0;
        gm->iNumberAI = kCoopAi;
        if (gm->bIsEventDone == true) {             // (a new event: the line-ups drawn once)
            CoopLineups(h);
            CoopApply(h);
        }
        memset(h->uiTime, 9, sizeof h->uiTime);
        h->cleanRiderRanksTime();
        gm->iNextLocation = -1;
        gm->iNextHeat = 1;
        gm->iRestoreHeat = 1;
        gm->uiTimeLimit = 0;
        gm->unk_80 = 0;
        gm->bIsEventDone = 0;
        gm->bIsTimedEvent = 0;
        gm->unk_90 = 1;
        gm->unk_94 = 0;
        h->mHeat2Ready = 0;
        h->mHeat3Ready = 0;
        break;
    case cGameModeMan::kHeat2:
    case cGameModeMan::kFinalHeat: {
        const int fin = gm->iHeatNum == cGameModeMan::kFinalHeat;
        gm->bIsLastHeat = fin;
        gm->iNumberAI = kCoopAi;
        gm->iSimAI = 0;
        if (!(fin ? h->mHeat3Ready : h->mHeat2Ready)) {     // (not again for a repeated heat)
            CoopBestAi(fin ? &h->mLineup[2][4] : &h->mLineup[1][2]);
            CoopApply(h);
        }
        gm->iNextLocation = -1;
        gm->iNextHeat = gm->iHeatNum;
        gm->iRestoreHeat = gm->iHeatNum;
        memset(cGameModeMan::uiFinalScores, 9, 40);
        memset(cGameModeMan_iRanking, fin ? 9 : 0, 40);     // (as the game's: the final's places 9s, heat 2's 0s)
        memset(h->uiTime[fin ? 2 : 1], 9, 40);
        gm->uiTimeLimit = 0;
        gm->unk_80 = 0;
        gm->bIsEventDone = 0;
        gm->bIsTimedEvent = 0;
        gm->unk_90 = 0;
        gm->unk_94 = 0;
        h->mHeat3Ready = fin;
        h->mHeat2Ready = !fin;
        break;
    }
    }
    if (!PcRollbackResimulating()) {
        const int k = gm->iHeatNum - 1 < 0 ? 0 : gm->iHeatNum - 1 > 2 ? 2 : gm->iHeatNum - 1;
        HostLog("ctm", "co-op event heat %d: the duos: humans c%d c%d; AI duo c%d c%d; AI duo c%d c%d (cheats %d %d %d "
                "%d)", gm->iHeatNum, gm->iCharacters[0], gm->iCharacters[1], h->mLineup[k][2], h->mLineup[k][3],
                h->mLineup[k][4], h->mLineup[k][5], gm->iCheatCharacters[2], gm->iCheatCharacters[3],
                gm->iCheatCharacters[4], gm->iCheatCharacters[5]);
    }
    return 1;
}

/**
 * career_coop_finish (cGMRaceHandler::raceFinish; pc_hook.h): a co-op Race's finish of rider @p idx: its time stored
 * as the game's (a did-not-finish 360000; a human across before its partner gets its own time in the final scores
 * now, for the records' stats the game takes at once). Once both humans are across (cAI::isRaceFinished), every
 * rider is ranked by time (the riders still riding by the game's estimate), each place gives its points (10 / 8 / 6 /
 * 4 / 2 / 1) to its duo (the humans 0-1, the AI duos 2-3 and 4-5), a tie goes to the duo with the better single
 * place. Heats 1-2: the humans' duo goes on unless last; the final: 1st gold, 2nd silver, 3rd bronze only when one
 * of the humans placed in the top 3, else the final again (CTM3_DESIGN.md 5). Both careers' difficulty moves (S16):
 * a win when the duo won the heat with a human first, ahead of the best AI rider by the game's margin (600 / 300 /
 * 180 ticks); a loss when the duo does not go on (the game's: heat 1 out of the top 3, the final last).
 * @return 1 when handled (a co-op Race), else 0
 */
extern "C" int PcHook_career_coop_finish(struct cGMRaceHandler* h, int idx)
{
    if (!CoopRace() || !h)
        return 0;
    cGameModeMan* gm = cGameModeHandler_pManager;
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!ai || idx < 0 || idx >= kRaceRiders || !ai->Riders[idx])
        return 1;
    const int heat = gm->iHeatNum - 1 < 0 ? 0 : gm->iHeatNum - 1 > 2 ? 2 : gm->iHeatNum - 1;
    const int over = ai->isRaceFinished();
    cRider* r = ai->Riders[idx];
    if (!over || !r->isComputer()) {
        h->uiTime[heat][idx] = r->mDidNotFinish ? (unsigned int)kDnfTicks : (unsigned int)r->mFinishTick;
        cGameModeMan::bDidNotFinish[idx] = r->mDidNotFinish ? 1 : 0;
        cGameModeMan::uiFinalScores[idx] = h->uiTime[heat][idx];
    }
    if (!over || !r->isHuman())
        return 1;
    for (int i = 0; i < kRaceRiders; i++) {         // every rider (S25: the game's loop stopped at iNumberAI + 1)
        cRider* x = ai->Riders[i];
        if (!x)
            continue;
        if (x->mFinishTime < 0.0f)
            h->uiTime[heat][i] = (unsigned int)x->estimateFinishTick();
        cGameModeMan::uiFinalScores[i] = h->uiTime[heat][i];
    }
    gm->sortTimes(10);
    const int h0 = HumanRider(0), h1 = HumanRider(1);      // (riders 0 and 1: PcCtmEventCheck's slots)
    int place[kRaceRiders], pts[kDuos], duo, medal;
    for (int i = 0; i < kRaceRiders; i++)
        place[i] = cGameModeMan_iRanking[i];
    gm->iRestoreHeat = gm->iNextHeat;
    const int fin = gm->iHeatNum == cGameModeMan::kFinalHeat;
    const int on = CoopScore(place, fin, pts, &duo, &medal);
    if (on) {
        gm->iNextHeat = gm->iHeatNum + 1;
        if (fin) {
            gm->bIsEventDone = 1;
            gm->iNextHeat = 3;
        }
        unsigned int bestHuman = cGameModeMan::uiFinalScores[h0] < cGameModeMan::uiFinalScores[h1]
                                 ? cGameModeMan::uiFinalScores[h0] : cGameModeMan::uiFinalScores[h1];
        unsigned int bestAi = 0xFFFFFFFFu;
        for (int i = 0; i < kRaceRiders; i++)
            if (i != h0 && i != h1 && cGameModeMan::uiFinalScores[i] < bestAi)
                bestAi = cGameModeMan::uiFinalScores[i];
        const unsigned int margin = gm->iHeatNum < cGameModeMan::kHeat2 ? 600 : gm->iHeatNum == cGameModeMan::kHeat2
                                    ? 300 : 180;
        if (duo == 1 && (place[h0] == 0 || place[h1] == 0) && bestAi > bestHuman && bestAi - bestHuman > margin) {
            CoopDifficulty(0, 1);
            CoopDifficulty(1, 1);
        }
        if (fin) {
            gm->iNextHeat = 0;
            gm->iRestoreHeat = 0;
        }
    } else {
        gm->iNextHeat = gm->iHeatNum;
        h->mHeat2Ready = 1;
        h->mHeat3Ready = 1;
        CoopDifficulty(0, 0);
        CoopDifficulty(1, 0);
    }
    if (ai->Riders[h0])
        ai->Riders[h0]->ShouldCelebrateAtFinish = on;
    if (ai->Riders[h1])
        ai->Riders[h1]->ShouldCelebrateAtFinish = on;
    if (fin)
        gm->bAreResultsLocked = 1;
    for (int k = 0; k < 2; k++) {                   // each human's boost by its own place (the game's: Players[0])
        const int place = cGameModeMan_iRanking[HumanRider(k)];
        if (ai->Players[k])
            ai->Players[k]->BoostPowerBar = place == 0 ? 0.699999988079071f : place == 1 ? 0.3499999940395355f : 0.0f;
    }
    if (sSim.run >= 1 && sSim.run <= kPcCtmEventRuns) {
        CoopRun& c = sSim.coopRuns[sSim.run - 1];
        c.duo = duo;
        for (int d = 0; d < kDuos; d++)
            c.points[d] = pts[d];
        c.medal = fin ? medal : -1;
    }
    if (!PcRollbackResimulating())
        HostLog("ctm", "co-op event heat %d decided: places %d %d (humans), points %d / %d / %d, the duo %d of 3; %s",
                gm->iHeatNum, cGameModeMan_iRanking[h0] + 1, cGameModeMan_iRanking[h1] + 1, pts[0], pts[1], pts[2],
                duo, fin ? (medal < 3 ? MedalName(medal + 1) : "no medal: the final again")
                : on ? "the next heat" : "the heat again");
    return 1;
}

/**
 * career_coop_ranking (cGameModeMan::raceFinish, at the results' lock; pc_hook.h): a co-op event's medal for both
 * records at once (the game's gave it to the rider whose finish locked the results only, S25), once per heat: each
 * human's processRiderRanking with the duo's place as the rank (0 gold, 1 silver, 2 bronze, 3 none) and the faster
 * human's time (platinum: CTM3_DESIGN.md 5), so each record is paid and walked by its own rules (a better medal in
 * full, a repeat half; its trophies, unlocks, messages and the mountain's check, S18); the partner's inside its own
 * award targets (S13: PcCtmCoopAwardsEnter).
 * Round K11b: the other co-op events the same way, each kind's rank and score from its own file: Freestyle the duo's
 * place, platinum at twice the target (PcCtmTrickCoopRank); a rival event the duo's win (the faster human's time, the
 * duo's score halved), the duel the winner's gold and the loser's silver; a peak run the slower (lower) rider's tier
 * (PcCtmPeakCoopRank).
 * Round K14: the partner's ranking runs with the partner as the game's rider 0 (PartnerAsRiderZero), so its result,
 * rival and challenge messages land in its own record (the message functions are rider 0's), not the host's.
 * @return 1 when handled (a co-op event), else 0
 */
extern "C" int PcHook_career_coop_ranking(int idx)
{
    (void)idx;
    if (!sCfg.on || !sSim.coop)
        return 0;
    int rank[2] = {3, 3}, score[2] = {0, 0}, extra[2] = {-1, -1};
    const char* kind = "the faster time";
    if (CoopRace()) {
        if (sSim.run < 1 || sSim.run > kPcCtmEventRuns)
            return 1;
        const CoopRun& c = sSim.coopRuns[sSim.run - 1];
        rank[0] = rank[1] = c.medal >= 0 && c.medal < 3 ? c.medal : 3;
        const unsigned int t0 = cGameModeMan::uiFinalScores[HumanRider(0)];
        const unsigned int t1 = cGameModeMan::uiFinalScores[HumanRider(1)];
        score[0] = score[1] = (int)(t0 < t1 ? t0 : t1);
    } else if (PcCtmTrickCoopRank(&rank[0], &score[0])) {       // round K11b: co-op Freestyle
        rank[1] = rank[0];
        score[1] = score[0];
        kind = "half the duo's score";
    } else if (PcCtmPeakCoopRank(0, &rank[0], &score[0], &extra[0])) {   // a rival event, a peak run
        PcCtmPeakCoopRank(1, &rank[1], &score[1], &extra[1]);
        kind = "the platinum check's";
    } else {
        return 0;
    }
    if (sSim.ranked == sSim.run || sSim.run < 1 || sSim.run > kPcCtmEventRuns || !cBEScoreInterface_instance)
        return 1;                                   // (once per heat; the later finishers nothing)
    sSim.ranked = sSim.run;
    const int ev = cBENewRaceInterface_newRace.cGameEvent;
    const int rival = ev == kGAMEEVENT_RIVALTIME || ev == kGAMEEVENT_RIVALPOINTS;
    for (int k = 0; k < 2; k++) {
        if (k == 1) {
            PcCtmCoopAwardsEnter(1);
            PartnerAsRiderZero();                   // round K14: its messages into its own record (rider 0's view)
        }
        cBEScoreInterface_instance->processRiderRanking(k == 1 && HumanRider(1) > 0 ? 0 : HumanRider(k), rank[k],
                                                        score[k]);
        if (k == 1)
            PartnerAsRiderZero();
        if (extra[k] == kMEDAL_SILVER)              // (round K11b: the duel's loser: silver)
            PcCtmPeakCoopSilver(k, HumanRider(k));
        if (k == 1)
            PcCtmCoopAwardsLeave();
        const int paid = extra[k] >= 0 || (rival ? rank[k] == 0 : rank[k] < 3);
        const int m = paid && cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -1;
        const unsigned int cash = paid && cBERewardInterface_instance
                                  ? cBERewardInterface_instance->mLastEventCashReward : 0;
        (k ? sSim.medal1 : sSim.medal) = m;
        (k ? sSim.cash1 : sSim.cash) = cash;
    }
    sShown.given = 1;                               // (round K16: the finish overlays': career_coop_rider)
    sShown.medal[0] = sSim.medal;
    sShown.medal[1] = sSim.medal1;
    if (sSim.run >= 1 && sSim.run <= kPcCtmEventRuns && !CoopRace())   // (the heat's record: the duo's medal rank)
        sSim.coopRuns[sSim.run - 1].medal = rank[0] < 3 && (!rival || rank[0] == 0) ? rank[0] : 3;
    if (!PcRollbackResimulating())
        HostLog("ctm", "co-op event: the duo's %s for both careers (%s %d / %d): host %s $%u, partner %s $%u",
                rank[0] != rank[1] ? "duel" : rank[0] < 3 && (!rival || rank[0] == 0) ? MedalName(rank[0] + 1)
                : "no medal", kind, score[0], score[1], MedalName(sSim.medal), sSim.cash, MedalName(sSim.medal1),
                sSim.cash1);
    return 1;
}

/** career_coop_event_finish (cGameModeMan::raceFinish, in place of the handler's raceFinish; pc_hook.h), round K11b:
 *  a co-op Freestyle event, rival event or peak run (each file's). @return 1 handled, else 0 (a co-op Race keeps the
 *  Race handler's hooks: career_coop_heat, career_coop_finish) */
extern "C" int PcHook_career_coop_event_finish(int idx)
{
    if (!sCfg.on || !sSim.coop)
        return 0;
    return PcCtmTrickCoopFinish(idx) || PcCtmPeakCoopFinish(idx);
}

/** career_coop_score (cGameModeMan::raceFinish, the score its stats and best take; pc_hook.h), round K11b: in a co-op
 *  Freestyle event each rider's own heat score (the handler's rider 0 column holds the duo's). */
extern "C" void PcHook_career_coop_score(int idx, unsigned int* score)
{
    if (sCfg.on && sSim.coop)
        PcCtmTrickCoopScore(idx, score);
}

/** career_coop_total (cOVStateHUD1P::renderFinishMessage; pc_hook.h), round K15: the finish banner's number on rider
 *  @p idx's screen in a co-op Freestyle event: the duo's score, as on the host's (column 0). Drawing only; the event's
 *  part is over by then (its end commit), so what it was is kept in sShown. Round K16: the next heat's set-up fills the
 *  table with 9s while the finish still stands on the screen ("701:47:31"): the banner keeps what it showed. */
extern "C" void PcHook_career_coop_total(int idx, int* value)
{
    static int shown[kRaceRiders];
    const int kCleared = 0x09090909;                    // (cGameModeMan's clear, a memset with 9)
    if (sShown.coop && sShown.trick && idx == 1)
        *value = (int)cGameModeMan::uiFinalScores[0];
    if (sShown.coop && sShown.trick)
        PcCtmTrickCoopSoFar(idx, value);                // round CTMPOL1 (CTM_PLAY2.md B5): 0 until the partner was in
    if (!PcNetSessionOn() || idx < 0 || idx >= kRaceRiders)
        return;
    if (*value == kCleared) {
        *value = shown[idx];
        HostLog("ctm", "finish banner: rider %d's time is cleared for the next heat: %d kept", idx, *value);
    } else
        shown[idx] = *value;
}

extern "C" int PcCtmEventGaveMedal(void)
{
    if (sShown.coop)
        return sShown.given && (sShown.medal[0] >= 0 || sShown.medal[1] >= 0);
    return cBERewardInterface_instance && cBERewardInterface_instance->mLastEventMedal >= 0;
}

/** career_coop_rider (the finish overlays' onCreateScreen; pc_hook.h), round K15: the partner's screen shows its own
 *  place and time or points in a co-op Race, rival event or peak run (rider 0's there: the host's); Freestyle: the
 *  duo's, column 0. The medal beside it is the duo's either way; round K16: in a duel each player's own (the game reads
 *  the last one given, the partner's: the winner's banner wore the loser's silver). Drawing only (the segment's end
 *  commit is made by then). */
extern "C" void PcHook_career_coop_rider(int* rider)
{
    if (sShown.coop && sShown.given && cBERewardInterface_instance && !PcNetIsServer())
        cBERewardInterface_instance->mLastEventMedal = sShown.medal[PcNetViewRider() == 1 ? 1 : 0];
    if (sShown.coop && !sShown.trick && PcNetViewRider() == 1)
        *rider = 1;
}

/**
 * career_highlights (cBERewardInterface::isMountainConquered; pc_hook.h): the co-op partner's mountain asks its own
 * highlights: the game sums the record of profile 0 for every profile (S18), so the partner's last medal, collectible
 * or challenge never gave it the mountain.
 */
extern "C" void PcHook_career_highlights(int profile, int character, int* total)
{
    if (!PcCtmCoop() || profile != 1 || character < 0 || character >= 10 || !total)
        return;
    *total = 0;
    for (int i = 0; i < 8; i++)
        *total += cBELibrary_profileLib[1][character].mCareerHighlights[i];
}

/**
 * career_missions_done (cBERewardInterface::getBigChallengesMedal, awardUserBigChallenge; pc_hook.h): in a co-op career
 * a peak's completed Big Challenges are the asked profile's own. The game counts rider 0's record for anyone
 * (cBEMissionInterface::isMissionCompleted), so the partner's explore trophy (and the pass it gives), its peaks and its
 * mountain followed the host's challenges, and in an event's ranking the host's record of the partner's character.
 */
extern "C" void PcHook_career_missions_done(int profile, int character, int peak, int* count)
{
    if (!PcCtmCoop() || profile < 0 || profile > 1 || character < 0 || character >= 10 || !count)
        return;
    *count = 0;
    for (int i = 0; i < 88; i++)
        if (cBELibrary_locationDB[cBELibrary_missionInfo[i].locationID].segmentID == peak)
            *count += cBELibrary_profileLib[profile][character].mMissions[i].bIsCompleted;
}

/**
 * career_difficulty (cBENewPlayerInterface::getDifficultyLevel; pc_hook.h): in a co-op event the computers ride at
 * the higher of the two careers' levels (CTM3_DESIGN.md 5; the game reads profile 0's only, S16).
 * @return 1 with *@p level set in a co-op event, else 0
 */
extern "C" int PcHook_career_difficulty(int which, short* level)
{
    if (!sCfg.on || !sSim.coop || !level || cBENewRaceInterface_newRace.cGamePath != 0)
        return 0;
    short v = 0;
    for (int p = 0; p < 2; p++) {
        const int c = HumanChar(p);
        if (c < 0 || c >= 10)
            continue;
        const cBECharProfileDB& r = cBELibrary_profileLib[p][c];
        const short x = which ? r.mDifficulty : r.mFreestyleDifficulty;
        v = x > v ? x : v;
    }
    *level = v;
    return 1;
}
