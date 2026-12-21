// pc/ctm/event_trick.cpp: online Conquer the Mountain, the solo Freestyle event segment (round K3d, 2026-12-21;
// docs/online/CTM3_TECH.md 11; CTM3_DESIGN.md 1.1, 1.2). Host build only; behind the race descriptor's "career 1"
// without "freeride 1" and a Freestyle event: without it every function here returns at once and nothing changes.
//
// A Freestyle event segment is round K3's event segment (pc/ctm/event.cpp: one session, the heats restarted as a
// match's, the end commit at the deciding heat's E + 1, the input log v3) on a Freestyle course: Slopestyle (5-7),
// Big Air (8-10) or Super Pipe (11-13), the event kinds 1-3. The course loads on the career's path (path 0) with the
// event's own game mode, so the retail handler runs it: cGMBigAirHandler (kHANDLER_BIGAIR), the human alone on the
// course against five simulated scores (getSimThreshold: the location's simDB row per heat, the record's Freestyle
// difficulty, a jitter on the game modes' stream GMrand), its time limit per heat (a Slopestyle's checkpoints add
// time; a time-out is a did-not-finish: no points), its heats, medal, cash, difficulty and awards, nothing of ours:
//  - heat 1: ranked on the human's heat 1 against the simulated heats 1 + 2: a top 3 goes straight to the final,
//    else heat 2;
//  - heat 2: ranked on heats 1 + 2: a top 3 goes to the final (a heat-2 1st a Freestyle difficulty win), else heat 1
//    again (the human's scores cleared; a difficulty loss);
//  - the final: ranked on its own scores; a top 3 decides the event (its medal, platinum over the platinumDB score, the
//    cash and awards in the record, a difficulty win), else the final again (a loss).
// What this file adds to round K3's segment (event.cpp dispatches on the event kind): the descriptor's rules, the
// event's decision (the handler's own: the final's results locked with no next heat; the Race handler's bIsEventDone
// has no twin here), the heat's line with the scores, and the tests' knobs. Co-op Freestyle (career 2: the duo's score
// against the podium doubled, CTM3_DESIGN.md 3) is round K11b's: refused here, but each human's part (the score read,
// the standings line) takes a human index so a second human's run slots in.
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "be/beintreward.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "replay/replay.h"

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "event.h"
#include "event_trick.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PlatInputFrame(void);                    // host/plat/input.h: the last sample's pad frame
signed char cBELibrary_getCharacterID(int index);       // be/belibrary: a race rider's character
extern int cGameModeMan_iRanking[];                     // main/gamemode: each rider's place (0-based)
extern cGameModeHandler* cGameModeMan_aHandler[];       // main/gamemode: the handlers (kHANDLER_BIGAIR's)
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern unsigned int gNextEarningsLimit;                 // be/beintreward: the next earnings award's level (S13)
extern int gNextCollectiblesLimit[];                    // be/beintreward: per peak, the next collectibles award's
extern int gNextBigChallengesLimit[];                   //   and Big Challenges award's levels

namespace {

enum {
    kHumans = 1,                    ///< the humans of a Freestyle event segment (round K11b: 2, the duo)
    kSims = 5,                      ///< the handler's simulated riders (iSimAI 5: riders 1-5 of its tables)
    kHeats = 3,                     ///< the handler's heats (uiScore's rows)
    kTestScores = 16                ///< SSX3_CTM_TEST_SCORES's values at most
};

/** Not simulation state: the segment's kind and the tests' settings (the decision reads the game's own state). */
struct Cfg {
    int on;                         ///< a Freestyle event segment runs (PcCtmTrickBegin)
};
Cfg sCfg;

/** Each Freestyle event's game mode and courses (CTM3_DESIGN.md 1.1; the hub's EVENT_CODES). */
struct Kind {
    int event, mode, first, last;
    const char* name;
};
const Kind kKinds[] = {
    {kGAMEEVENT_SLOPESTYLE, kGAMEMODE_SLOPESTYLE, 5, 7, "Slopestyle"},
    {kGAMEEVENT_BIGAIR, kGAMEMODE_BIGAIR, 8, 10, "Big Air"},
    {kGAMEEVENT_SUPERPIPE, kGAMEMODE_HALFPIPE, 11, 13, "Super Pipe"},
};

const Kind* KindOf(int event)
{
    for (const Kind& k : kKinds)
        if (k.event == event)
            return &k;
    return 0;
}

/** The Freestyle handler while it runs a career heat (path 0), else null. */
cGMBigAirHandler* Handler()
{
    const cGameModeMan* gm = cGameModeHandler_pManager;
    if (!gm || gm->iCurrModeHandler != cGameModeMan::kHANDLER_BIGAIR || cBENewRaceInterface_newRace.cGamePath != 0)
        return 0;
    return static_cast<cGMBigAirHandler*>(cGameModeMan_aHandler[cGameModeMan::kHANDLER_BIGAIR]);
}

/** The heat under way as uiScore's row (0-2). */
int HeatRow()
{
    const int h = cGameModeHandler_pManager ? cGameModeHandler_pManager->iHeatNum : 1;
    return h < 1 ? 0 : h > kHeats ? kHeats - 1 : h - 1;
}

/** Human @p k's rider (0: the player's; round K11b: 1 the partner's). */
int HumanRider(int k)
{
    return k;
}

/** Human @p k's score in the heat under way (the handler's own, set at its finish), 0 before. */
int HumanScore(int k)
{
    const cGMBigAirHandler* h = Handler();
    return h ? (int)h->uiScore[HeatRow()][HumanRider(k)] : 0;
}

/** Rider @p i's score as the heat's line gives it: the handler's, -1 for a human's did-not-finish (the time ran out:
 *  the handler's 0, cGameModeMan::bDidNotFinish). */
int LineScore(const cGMBigAirHandler* h, int i)
{
    return i < kHumans && cGameModeMan::bDidNotFinish[HumanRider(i)] ? -1 : (int)h->uiScore[HeatRow()][i];
}

/**
 * The heat's standings into @p out ("0: cC pP sS; 1: ..."): the humans, then the simulated riders 1-5, each its
 * character (a cheat character's own id), the place the handler ranked it (cGameModeMan_iRanking, 1-based) and its
 * score in the heat (uiScore).
 */
void Standings(char* out, int size)
{
    const cGMBigAirHandler* h = Handler();
    const cGameModeMan* gm = cGameModeHandler_pManager;
    int n = 0;
    out[0] = 0;
    if (!h || !gm)
        return;
    for (int i = 0; i < kHumans + kSims && n < size - 40; i++) {
        const int ch = gm->iCheatCharacters[i] ? gm->iCheatCharacters[i] : gm->iCharacters[i];
        n += snprintf(out + n, (size_t)(size - n), "%s%d: c%d p%d s%d", i ? "; " : "", i, ch,
                      cGameModeMan_iRanking[i] + 1, LineScore(h, i));
    }
}

const char* MedalName(int m)
{
    static const char* const kName[] = {"platinum", "gold", "silver", "bronze"};
    return m >= 0 && m < 4 ? kName[m] : "no medal";
}

} // namespace

extern "C" int PcCtmTrickEvent(const PcRaceDesc* d)
{
    return d && KindOf(d->gameEvent) != 0;
}

extern "C" int PcCtmTrickCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const Kind* k = KindOf(d->gameEvent);
    if (d->ctm.on == 2) {
        snprintf(err, (size_t)errSize, "career 2 without freeride 1: a co-op Freestyle event (event %d at location %d) "
                 "is round K11b's (the duo's score against the podium doubled); co-op events are Races so far",
                 d->gameEvent, d->location);
        return 0;
    }
    if (!k || d->gamePath != 0 || d->fr.on || d->humans != kHumans || d->statsMax || d->gameMode != k->mode
        || d->location < k->first || d->location > k->last || d->ai != 0 || d->riders != kHumans || d->mission
        || d->format || d->match.heats > 1 || d->match.host >= 0 || d->dropIn || d->ctm.commitTicks) {
        snprintf(err, (size_t)errSize, "career 1 without freeride 1: a Freestyle career event (round K3d: Slopestyle "
                 "mode 1 event 1 at 5-7, Big Air mode 2 event 3 at 8-10, Super Pipe mode 3 event 2 at 11-13; path 0, "
                 "one human and no AI rider, stats_max 0, no format, match, dropin or career_commit lines): path %d, "
                 "mode %d, event %d, location %d, humans %d, ai %d, riders %d, stats_max %d", d->gamePath,
                 d->gameMode, d->gameEvent, d->location, d->humans, d->ai, d->riders, d->statsMax);
        return 0;
    }
    return 1;
}

extern "C" void PcCtmTrickBegin(const PcRaceDesc* d)
{
    memset(&sCfg, 0, sizeof sCfg);
    if (!d || !d->ctm.on || d->fr.on || !PcCtmTrickEvent(d))
        return;
    sCfg.on = 1;
    HostLog("ctm", "event segment: location %d, the career's %s (path 0: cGMBigAirHandler's heats against five "
            "simulated scores, its medal, cash, Freestyle difficulty and awards); the event starts as its gate starts "
            "it offline", d->location, KindOf(d->gameEvent)->name);
}

extern "C" int PcCtmTrickOn(void)
{
    return sCfg.on;
}

extern "C" int PcCtmTrickDecided(void)
{
    const cGameModeMan* gm = cGameModeHandler_pManager;
    return sCfg.on && Handler() && gm->iHeatNum == cGameModeMan::kFinalHeat && gm->bAreResultsLocked
           && gm->iNextHeat == 0;
}

extern "C" int PcCtmTrickHeatEnd(int run, int tick, int place, int next, const char* state)
{
    const int score = HumanScore(0);
    if (!sCfg.on || PcRollbackResimulating())
        return score;
    char who[320];
    Standings(who, (int)sizeof who);
    const cGameModeMan* gm = cGameModeHandler_pManager;
    HostLog("ctm", "event heat %d (segment heat %d) over at race tick %d: place %d, score %d; next heat %d; %s; "
            "riders %s", gm ? gm->iHeatNum : 0, run, tick, place, Handler() ? LineScore(Handler(), 0) : score, next,
            state, who);
    return score;
}

namespace {

/** SSX3_CTM_TEST_SCORES (PcCtmTrickDiag): the list, read once. */
struct TestScores {
    int read, n;
    int v[kTestScores];
    int offline;                    ///< the Freestyle heats started offline (no segment: the n-th heat's count)
    int was;                        ///< the game flow at the last tick (an EventStart counts an offline heat; the
                                    ///< results' background replay rides from the gate again without one)
};
TestScores sTest;

void TestScoresTick(cGame* game)
{
    if (!sTest.read) {
        sTest.read = 1;
        const char* e = getenv("SSX3_CTM_TEST_SCORES");
        for (const char* p = e; p && *p && sTest.n < kTestScores;) {
            int v, used = 0;
            if (sscanf(p, "%d%n", &v, &used) != 1 || used <= 0)
                break;
            sTest.v[sTest.n++] = v;
            p += used;
            p += *p == ',';
        }
        if (sTest.n)
            HostLog("ctm", "SSX3_CTM_TEST_SCORES: the human's points in its career Freestyle heats held at %d value(s) "
                    "(a test)", sTest.n);
    }
    const int state = game->mCurrentStateID;
    const int riding = state == kGFSM_Riding;
    if (state == kGFSM_EventStart && sTest.was != kGFSM_EventStart && !PcCtmEventOn() && Handler())
        sTest.offline++;
    sTest.was = state;
    const int replay = game->Replay ? game->Replay->State : 0;
    if (!sTest.n || !riding || (replay > 0 && replay < 10) || !Handler() || !game->AI || !game->AI->Riders[0]
        || !game->AI->Riders[0]->mMetrix)
        return;
    const int heat = PcCtmEventOn() ? PcCtmEventHeat() : sTest.offline;    // (1-based; a segment's heat run)
    if (heat < 1 || heat > sTest.n)
        return;
    game->AI->Riders[0]->mMetrix->Totals.TotalPoints = sTest.v[heat - 1];
}

} // namespace

extern "C" void PcCtmTrickDiag(struct cGame* game)
{
    static int sOn = -1, sWas = -1;
    if (!game || !game->AI || !SSXApp || !SSXApp->GameModeMan)
        return;
    TestScoresTick(game);
    if (sOn < 0) {
        const char* e = getenv("SSX3_CTM_EVENT_LOG");
        sOn = e && *e == '1';
    }
    const int state = game->mCurrentStateID, was = sWas;
    const int first = was == kGFSM_Riding && state != kGFSM_Riding;    // (a heat's ride over: its finish line, or not)
    sWas = state;
    const cGameModeMan* gm = SSXApp->GameModeMan;
    if (sOn && state != was && !PcRollbackResimulating())   // (the mode's heats with the flow: a test's route)
        HostLog("ctm", "SSX3_CTM_EVENT_LOG: flow %d -> %d: handler %d path %d event %d location %d heat %d next %d "
                "restore %d locked %d done %d", was, state, gm->iCurrModeHandler, cBENewRaceInterface_newRace.cGamePath,
                gm->iCurrentGameEvent, cBENewRaceInterface_newRace.iLocationIdx, gm->iHeatNum, gm->iNextHeat,
                gm->iRestoreHeat, gm->bAreResultsLocked, gm->bIsEventDone);
    if (!sOn || !first || !Handler() || PcRollbackResimulating())
        return;
    const cRider* human = game->AI->Riders[0];
    const int ch = human ? (int)cBELibrary_getCharacterID(human->mAIIndex) : -1;
    if (ch < 0 || ch >= 10)
        return;
    const cBECharProfileDB& r = cBELibrary_profileLib[0][ch];
    char medals[kNumScoreTypes + 1];            // each score type's best medal: 0-3, '-' none
    int golds = 0;
    for (int k = 0; k < kNumScoreTypes; k++) {
        const int m = r.mScoreStats[k].BestMedal;
        medals[k] = m >= 0 && m <= 9 ? (char)('0' + m) : '-';
        golds += r.mScoreStats[k].iNumGoldOrPlat;
    }
    medals[kNumScoreTypes] = 0;
    char who[320];
    Standings(who, (int)sizeof who);
    const int decided = gm->iHeatNum == cGameModeMan::kFinalHeat && gm->bAreResultsLocked && gm->iNextHeat == 0;
    HostLog("ctm", "SSX3_CTM_EVENT_LOG: Freestyle location %d event %d heat %d next %d decided %d locked %d; human "
            "place %d score %d; character %d money %d earned %u freestyle difficulty %d difference %d; medals %s "
            "golds %d; last event medal %d (%s) cash %u; earnings award at %u, collectibles %d %d %d, Big Challenges "
            "%d %d %d; time limit %u; event timer %d; flow %d -> %d at pad frame %d",
            cBENewRaceInterface_newRace.iLocationIdx,
            gm->iCurrentGameEvent, gm->iHeatNum, gm->iNextHeat, decided, gm->bAreResultsLocked,
            cGameModeMan_iRanking[0] + 1, HumanScore(0), ch, r.mMoney, r.mTotalMoneyEarned, r.mFreestyleDifficulty,
            r.mFreestyleDifference, medals, golds,
            cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -9,
            MedalName(cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventMedal : -9),
            cBERewardInterface_instance ? cBERewardInterface_instance->mLastEventCashReward : 0, gNextEarningsLimit,
            gNextCollectiblesLimit[0], gNextCollectiblesLimit[1], gNextCollectiblesLimit[2], gNextBigChallengesLimit[0],
            gNextBigChallengesLimit[1], gNextBigChallengesLimit[2], gm->uiTimeLimit, game->AI->EventTimerTick, was,
            state, PlatInputFrame());
    HostLog("ctm", "SSX3_CTM_EVENT_LOG: Freestyle heat %d standings: %s", gm->iHeatNum, who);
    const char* dump = getenv("SSX3_CTM_TEST_DUMP");
    if (decided && dump && *dump && !PcCtmEventOn()) {  // (the comparison: the offline career's records after it)
        char name[512];
        snprintf(name, sizeof name, "%s.end", dump);
        FILE* f = fopen(name, "wb");
        const size_t n = sizeof cBELibrary_profileLib[0];
        const int ok = f && fwrite(cBELibrary_profileLib[0], 1, n, f) == n;
        if (f && fclose(f) != 0)
            f = 0;
        HostLog("ctm", "SSX3_CTM_TEST_DUMP: profile 0's records after the Freestyle event written to %s (%s)", name,
                ok && f ? "ok" : "failed");
    }
}
