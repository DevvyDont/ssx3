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
//
// Round K11b: co-op Freestyle ("career 2": two humans, each on its own career; CTM3_DESIGN.md 3 A; the user's answers
// 8, 11 in CTM3_TECH.md 11). Both ride the course at once (no contact between them: pc/net/format.cpp's
// net_contact_off), and the handler ranks one duo score (both riders' points added) against its own five simulated
// scores doubled: gold beats twice the 1st, silver twice the 2nd, bronze twice the 3rd, and heats 1-2 qualify at twice
// the 3rd, so the game's balance per head stays exactly the solo one. The handler is the game's (its heats, draws,
// line-up and time limit); the co-op part is four hooks: the simulated scores doubled where the game makes them
// (career_coop_podium, the end of fillScoreTable), each rider's finish kept in the handler's unused columns 6-7 and,
// once both are across, the duo's score in rider 0's column decided by the game's own heat rules
// (career_coop_event_finish), each rider's stats and best with its own heat score (career_coop_score), and at the
// final's lock both careers ranked with the duo's place, platinum at twice the platinum score (pc/ctm/event.cpp
// career_coop_ranking). The Freestyle difficulty moves both records, the simulated scores read the higher one (S16,
// career_difficulty).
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
#include "../net/teams.h"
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
    kHumans = 1,                    ///< the humans of a solo Freestyle event segment (round K11b: 2, the duo)
    kSims = 5,                      ///< the handler's simulated riders (iSimAI 5: riders 1-5 of its tables)
    kHeats = 3,                     ///< the handler's heats (uiScore's rows)
    kTestScores = 16,               ///< SSX3_CTM_TEST_SCORES's values at most
    kDuoCol = 0,                    ///< round K11b: co-op, the duo's score in rider 0's column (the handler ranks it)
    kOwnCol = 6,                    ///< round K11b: co-op, human k's own heat score in column 6 + k (unused by the
                                    ///<   handler: its table is 10 riders wide, a Freestyle event uses 6)
    kBars = 3                       ///< the podium's places that give a medal
};

/** Not simulation state: the segment's kind and the tests' settings (the decision reads the game's own state). */
struct Cfg {
    int on;                         ///< a Freestyle event segment runs (PcCtmTrickBegin)
    int coop;                       ///< round K11b: "career 2", the duo
    int podiumPair;                 ///< round COFLOW: "career_podium 1", the podium's two are the sheet's first duo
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

/** Round K11b: a co-op Freestyle event's heat runs (the career's handler, two humans). */
int Coop()
{
    return sCfg.on && sCfg.coop && Handler() != 0;
}

/** Human @p k's score in the heat under way (the handler's own, set at its finish), 0 before. Round K11b: in co-op
 *  each rider's own (column 6 + k; rider 0's column holds the duo's score). */
int HumanScore(int k)
{
    const cGMBigAirHandler* h = Handler();
    return !h ? 0 : (int)h->uiScore[HeatRow()][Coop() ? kOwnCol + k : HumanRider(k)];
}

/** Rider @p i's score as the heat's line gives it: the handler's, -1 for a human's did-not-finish (the time ran out:
 *  the handler's 0, cGameModeMan::bDidNotFinish). */
int LineScore(const cGMBigAirHandler* h, int i)
{
    return i < kHumans && cGameModeMan::bDidNotFinish[HumanRider(i)] ? -1 : (int)h->uiScore[HeatRow()][i];
}

/** Round K11b: human @p k's character (the descriptor's, as the race loaded it). */
int HumanChar(int k)
{
    return cBENewPlayerInterface_instance ? (int)cBENewPlayerInterface_instance->getRiderCharID(HumanRider(k)) : -1;
}

/** Round K11b: the three best simulated scores (doubled in co-op) of row @p row, or with @p sum of rows 0 + 1 (heat
 *  2's ranking), into @p out (best first). */
void Bars(const cGMBigAirHandler* h, int row, int sum, unsigned int out[kBars])
{
    unsigned int v[kSims];
    for (int i = 0; i < kSims; i++)
        v[i] = sum ? h->uiScore[0][i + 1] + h->uiScore[1][i + 1] : h->uiScore[row][i + 1];
    for (int b = 0; b < kBars; b++) {
        int best = b;
        for (int i = b + 1; i < kSims; i++)
            if (v[i] > v[best])
                best = i;
        const unsigned int t = v[b];
        v[b] = v[best];
        v[best] = t;
        out[b] = v[b];
    }
}

/**
 * Round K11b: the co-op heat's standings into @p out: the humans as slots 0 and 1 (each its own character and score,
 * -1 for its did-not-finish, the duo's place), the simulated riders as slots 2-6 (their characters, places and
 * doubled scores as the handler ranked them against the duo).
 */
void CoopStandings(char* out, int size)
{
    const cGMBigAirHandler* h = Handler();
    const cGameModeMan* gm = cGameModeHandler_pManager;
    int n = 0;
    out[0] = 0;
    if (!h || !gm)
        return;
    for (int k = 0; k < 2; k++)
        n += snprintf(out + n, (size_t)(size - n), "%s%d: c%d p%d s%d", k ? "; " : "", k, HumanChar(k),
                      cGameModeMan_iRanking[kDuoCol] + 1,
                      cGameModeMan::bDidNotFinish[HumanRider(k)] ? -1 : (int)h->uiScore[HeatRow()][kOwnCol + k]);
    for (int i = 1; i <= kSims && n < size - 40; i++) {
        const int ch = gm->iCheatCharacters[i] ? gm->iCheatCharacters[i] : gm->iCharacters[i];
        n += snprintf(out + n, (size_t)(size - n), "; %d: c%d p%d s%d", i + 1, ch, cGameModeMan_iRanking[i] + 1,
                      (int)h->uiScore[HeatRow()][i]);
    }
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
    const int humans = d->ctm.on == 2 ? 2 : kHumans;    // round K11b: co-op, the duo (two humans, no AI rider)
    if (!k || d->gamePath != 0 || d->fr.on || d->humans != humans || d->statsMax || d->gameMode != k->mode
        || d->location < k->first || d->location > k->last || d->ai != 0 || d->riders != humans || d->mission
        || d->format || d->match.heats > 1 || d->match.host >= 0 || d->dropIn || d->ctm.commitTicks) {
        snprintf(err, (size_t)errSize, "career %d without freeride 1: a Freestyle career event (round K3d: Slopestyle "
                 "mode 1 event 1 at 5-7, Big Air mode 2 event 3 at 8-10, Super Pipe mode 3 event 2 at 11-13; path 0, "
                 "%s and no AI rider, stats_max 0, no format, match, dropin or career_commit lines): path %d, "
                 "mode %d, event %d, location %d, humans %d, ai %d, riders %d, stats_max %d", d->ctm.on,
                 humans == 2 ? "two humans (round K11b: co-op)" : "one human", d->gamePath,
                 d->gameMode, d->gameEvent, d->location, d->humans, d->ai, d->riders, d->statsMax);
        return 0;
    }
    return 1;
}

/**
 * Round DUOUI: a co-op Freestyle event's teams on the score sheet: three duos at the doubled 1st, 2nd and 3rd scores,
 * the first the peak's rival pair, the others of the characters neither player rides (a rival one of them rides: a
 * stand-in). From the descriptor alone (its course and its riders), so every machine names the same.
 */
extern "C" void PcCtmTrickTeams(const PcRaceDesc* d, struct PcTeamTable* t)
{
    int pair[2], pool[10], n = 0;
    PcCtmEventRivalPair(d->location, &pair[0], &pair[1]);
    const int a = d->slot[0].character, b = d->slot[1].character;
    for (int i = 0; i < 10; i++)
        if (i != a && i != b && i != pair[0] && i != pair[1])
            pool[n++] = i;
    unsigned int x = 2166136261u ^ (unsigned int)d->location;       // (the course's own order: no game stream's draw)
    for (int i = n - 1; i > 0; i--) {
        x = x * 1664525u + 1013904223u;
        const int k = (int)((x >> 16) % (unsigned int)(i + 1)), was = pool[i];
        pool[i] = pool[k];
        pool[k] = was;
    }
    int at = 0;
    for (int i = 0; i < 2; i++)
        if (pair[i] == a || pair[i] == b)
            pair[i] = pool[at++];
    t->teams = 1 + kBars;
    for (int i = 1; i <= kBars; i++) {
        t->team[i].riders = 2;
        for (int k = 0; k < 2; k++) {
            t->team[i].rider[k].rider = -1;
            t->team[i].rider[k].character = i == 1 ? pair[k] : at < n ? pool[at++] : -1;
        }
    }
}

extern "C" int PcCtmTrickTable(unsigned int score[1 + kPcCtmTrickBars][3], unsigned int own[2][3], int* heat, int live)
{
    const cGMBigAirHandler* h = Handler();
    if (!Coop() || !h)
        return 0;
    const int row = HeatRow(), fin = row == kHeats - 1;
    *heat = row + 1;
    for (int r = 0; r < kHeats; r++) {
        const int use = fin ? r == row : r <= row;          // (the final stands alone; heats 1 and 2 add up)
        for (int k = 0; k < 2; k++)
            own[k][r] = use ? h->uiScore[r][kOwnCol + k] : 0;
        if (live && r == row) {
            const cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
            for (int k = 0; k < 2; k++) {
                const cRider* x = ai ? ai->Riders[HumanRider(k)] : 0;
                if (x && x->mMetrix && x->mFinishTime < 0.0f)
                    own[k][r] = x->mMetrix->Totals.TotalPoints > 0 ? x->mMetrix->Totals.TotalPoints : 0;
            }
        }
        score[0][r] = own[0][r] + own[1][r];
    }
    int col[kSims];                                         // the simulated scores, best first by what ranks them here
    for (int i = 0; i < kSims; i++)
        col[i] = i + 1;
    const int sum = row == 1;
    for (int i = 0; i < kSims; i++)
        for (int j = i + 1; j < kSims; j++) {
            const unsigned int vi = sum ? h->uiScore[0][col[i]] + h->uiScore[1][col[i]] : h->uiScore[row][col[i]];
            const unsigned int vj = sum ? h->uiScore[0][col[j]] + h->uiScore[1][col[j]] : h->uiScore[row][col[j]];
            if (vj > vi) {
                const int was = col[i];
                col[i] = col[j];
                col[j] = was;
            }
        }
    for (int b = 0; b < kPcCtmTrickBars; b++)
        for (int r = 0; r < kHeats; r++)
            score[1 + b][r] = (fin ? r == row : r <= row) ? h->uiScore[r][col[b]] : 0;
    return 1;
}

extern "C" void PcCtmTrickBegin(const PcRaceDesc* d)
{
    memset(&sCfg, 0, sizeof sCfg);
    if (!d || !d->ctm.on || d->fr.on || !PcCtmTrickEvent(d))
        return;
    sCfg.on = 1;
    sCfg.coop = d->ctm.on == 2;
    sCfg.podiumPair = d->ctm.podiumPair;
    if (sCfg.coop)
        HostLog("ctm", "event segment: location %d, the career's %s in co-op (path 0: cGMBigAirHandler's heats; the "
                "duo's score, both riders' points added, against its five simulated scores doubled; the duo's medal "
                "for both careers, platinum at twice the platinum score); the event starts as its gate starts it "
                "offline", d->location, KindOf(d->gameEvent)->name);
    else
        HostLog("ctm", "event segment: location %d, the career's %s (path 0: cGMBigAirHandler's heats against five "
                "simulated scores, its medal, cash, Freestyle difficulty and awards); the event starts as its gate "
                "starts it offline", d->location, KindOf(d->gameEvent)->name);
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
    char who[400];
    const cGameModeMan* gm = cGameModeHandler_pManager;
    const cGMBigAirHandler* h = Handler();
    if (Coop() && h) {                              // round K11b: the duo's heat (slots 0-1 the humans, 2-6 the bars)
        CoopStandings(who, (int)sizeof who);
        const int row = HeatRow();
        HostLog("ctm", "event heat %d (segment heat %d) over at race tick %d: place %d, score %d; next heat %d; %s; "
                "riders %s", gm ? gm->iHeatNum : 0, run, tick, place,
                cGameModeMan::bDidNotFinish[HumanRider(0)] ? -1 : score, next, state, who);
        unsigned int bars[kBars], sums[kBars];      // the doubled podium's 1st-3rd: this heat's, heats 1 + 2's
        Bars(h, row, 0, bars);
        Bars(h, 0, 1, sums);
        HostLog("ctm", "co-op event heat %d (segment heat %d): the duo's score %u (%d + %d) against the podium "
                "doubled (this heat's bars %u / %u / %u; on heats 1 + 2: %u / %u / %u, the duo's %u), the duo %d of 6; "
                "partner score %d", gm ? gm->iHeatNum : 0, run, h->uiScore[row][kDuoCol], HumanScore(0),
                HumanScore(1), bars[0], bars[1], bars[2], sums[0], sums[1], sums[2],
                h->uiScore[0][kDuoCol] + h->uiScore[1][kDuoCol], cGameModeMan_iRanking[kDuoCol] + 1,
                cGameModeMan::bDidNotFinish[HumanRider(1)] ? -1 : HumanScore(1));
        return score;
    }
    Standings(who, (int)sizeof who);
    HostLog("ctm", "event heat %d (segment heat %d) over at race tick %d: place %d, score %d; next heat %d; %s; "
            "riders %s", gm ? gm->iHeatNum : 0, run, tick, place, h ? LineScore(h, 0) : score, next,
            state, who);
    return score;
}

// ---- Round K11b: co-op Freestyle (CTM3_DESIGN.md 3 A; CTM3_TECH.md 11) ------------------------------------------

/**
 * career_coop_podium (cGMBigAirHandler::fillScoreTable, last; pc_hook.h): in a co-op Freestyle event the five simulated
 * scores of every heat doubled where the game makes them (heat 1 of a new event): the bars of the duo's score, so the
 * handler's own ranking reads "gold beats twice the 1st, silver twice the 2nd, bronze twice the 3rd, heats 1-2
 * qualify at twice the 3rd". A simulated rider the game named after the partner's character takes the line-up's next
 * one (iCharacters 6), so no bar wears a human's name. No draw of its own: the game's line-up and scores stay the solo
 * event's (the same seed gives the same five, doubled). Round COFLOW, with
 * "career_podium 1": the two best of the final, whom the game then loads for the podium (cGMBigAirHandler::init),
 * take the characters of the sheet's first duo (PcTeams' team 1), so that duo stands together on its step
 * (pc/net/podium.cpp).
 */
extern "C" void PcHook_career_coop_podium(struct cGMBigAirHandler* h)
{
    if (!Coop() || !h || h != Handler())
        return;
    cGameModeMan* gm = cGameModeHandler_pManager;
    for (int row = 0; row < kHeats; row++)
        for (int i = 1; i <= kSims; i++)
            h->uiScore[row][i] *= 2u;
    for (int i = 1; i <= kSims; i++)
        cGameModeMan::uiFinalScores[i] = h->uiScore[0][i];
    const int partner = HumanChar(1);
    int moved = -1;
    for (int i = 1; i <= kSims; i++)
        if (gm->iCharacters[i] == partner && gm->iCheatCharacters[i] == 0) {
            gm->iCharacters[i] = gm->iCharacters[kSims + 1];
            gm->iCharacters[kSims + 1] = partner;
            moved = i;
        }
    const PcTeamTable* t = PcTeams();
    int best[2] = {0, 0};
    if (sCfg.podiumPair && t && t->teams > 1 && t->team[1].riders == 2 && t->team[1].rider[0].rider < 0) {
        for (int i = 1; i <= kSims; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[kHeats - 1][i];
        const unsigned int own = cGameModeMan::uiFinalScores[0];
        cGameModeMan::uiFinalScores[0] = 0;
        gm->sortScores(kSims + 1);              // (the game's own order: init sorts so for the podium's two)
        best[0] = cGameModeMan::iCharRank[0];
        best[1] = cGameModeMan::iCharRank[1];
        cGameModeMan::uiFinalScores[0] = own;
        for (int i = 1; i <= kSims; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[0][i];
        gm->sortScores(kSims + 1);
        for (int k = 0; k < 2; k++) {
            const int c = t->team[1].rider[k].character, at = best[k];
            if (c < 0 || at < 1 || at > kSims || gm->iCheatCharacters[at])
                continue;
            for (int i = 1; i < cGameModeMan::kMaxRiders; i++)
                if (i != at && gm->iCharacters[i] == c && !gm->iCheatCharacters[i])
                    gm->iCharacters[i] = gm->iCharacters[at];
            gm->iCharacters[at] = c;
        }
        if (!PcRollbackResimulating())
            HostLog("ctm", "co-op Freestyle: the podium's two riders: characters %d, %d (the sheet's first duo)",
                    gm->iCharacters[best[0]], gm->iCharacters[best[1]]);
    }
    if (!PcRollbackResimulating())
        HostLog("ctm", "co-op Freestyle: the podium doubled: heat 1's simulated scores %u %u %u %u %u (the duo's "
                "bars); %s", h->uiScore[0][1], h->uiScore[0][2], h->uiScore[0][3], h->uiScore[0][4], h->uiScore[0][5],
                moved > 0 ? "a simulated rider named after the partner renamed" : "no simulated rider is a human");
}

extern "C" int PcCtmTrickCoopFinish(int idx)
{
    cGMBigAirHandler* h = Handler();
    if (!Coop() || !h)
        return 0;
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    const int k = idx == HumanRider(0) ? 0 : idx == HumanRider(1) ? 1 : -1;
    if (!ai || k < 0 || !ai->Riders[idx] || !ai->Riders[idx]->mMetrix)
        return 1;
    cGameModeMan* gm = cGameModeHandler_pManager;
    const int row = HeatRow(), n = gm->iNumberAI + 1;
    cRider* r = ai->Riders[idx];
    const int dnf = r->mDidNotFinish != 0;
    h->uiScore[row][kOwnCol + k] = dnf ? 0u : (unsigned int)r->mMetrix->Totals.TotalPoints;
    cGameModeMan::bDidNotFinish[idx] = dnf ? 1 : 0;
    unsigned int own[kPcTeamRiders] = {0, 0, 0, 0, 0, 0};   // the duo's score: the riders across so far (the
    int in[kPcTeamRiders] = {0, 0, 0, 0, 0, 0};             //   other's later)
    for (int j = 0; j < 2; j++) {
        const cRider* x = ai->Riders[HumanRider(j)];
        own[HumanRider(j)] = h->uiScore[row][kOwnCol + j];
        in[HumanRider(j)] = j == k || (x && x->mFinishTime >= 0.0f);
    }
    const unsigned int duo = PcTeamsSum(PcTeamOf(idx), own, in);
    h->uiScore[row][kDuoCol] = duo;
    if (!ai->isRaceFinished())
        return 1;                                   // (the partner still rides: its finish decides)
    // both across: the game's heat rules (cGMBigAirHandler::raceFinish on path 0) with the duo's column as the human's
    int on = 0, win = 0, loss = 0;
    switch (gm->iHeatNum) {
    case cGameModeMan::kHeat1: {
        gm->iRestoreHeat = gm->iNextHeat;
        for (int i = 0; i < n; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[0][i] + h->uiScore[1][i];
        gm->sortScores(n);
        const int top = cGameModeMan_iRanking[kDuoCol] < kBars;
        gm->iNextHeat = top ? cGameModeMan::kFinalHeat : gm->iHeatNum + 1;
        for (int i = 0; i < n; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[0][i];
        if (!top)
            gm->sortScores(n);
        on = top || cGameModeMan_iRanking[kDuoCol] < kBars;
        break;
    }
    case cGameModeMan::kHeat2:
        for (int i = 0; i < n; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[0][i] + h->uiScore[1][i];
        gm->sortScores(n);
        for (int i = 0; i < n; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[1][i];
        gm->iRestoreHeat = gm->iNextHeat;
        on = cGameModeMan_iRanking[kDuoCol] < kBars;
        gm->iNextHeat = on ? cGameModeMan::kFinalHeat : cGameModeMan::kHeat1;
        win = on && cGameModeMan_iRanking[kDuoCol] == 0;
        loss = !on;
        break;
    case cGameModeMan::kFinalHeat:
        gm->bAreResultsLocked = 1;
        for (int i = 0; i < n; i++)
            cGameModeMan::uiFinalScores[i] = h->uiScore[2][i];
        gm->sortScores(n);
        gm->iRestoreHeat = gm->iNextHeat;
        on = cGameModeMan_iRanking[kDuoCol] < kBars;
        gm->iNextHeat = on ? 0 : cGameModeMan::kFinalHeat;
        if (on)
            gm->iRestoreHeat = 0;
        win = on;
        loss = !on;
        break;
    }
    if (win || loss) {                              // (each record's Freestyle difficulty, as the game moves profile 0)
        PcCtmEventCoopDifficulty(0, 0, win);
        PcCtmEventCoopDifficulty(1, 0, win);
    }
    const int place = cGameModeMan_iRanking[kDuoCol];
    for (int j = 0; j < 2; j++) {
        cRider* x = ai->Riders[HumanRider(j)];
        if (x)
            x->ShouldCelebrateAtFinish = on;
        if (ai->Players[j])
            ai->Players[j]->BoostPowerBar = place == 0 ? 0.699999988079071f : place == 1 ? 0.3499999940395355f : 0.0f;
    }
    if (!PcRollbackResimulating())
        HostLog("ctm", "co-op Freestyle heat %d decided: the duo's %u (%u + %u), place %d of %d; %s%s",
                gm->iHeatNum, h->uiScore[row][kDuoCol], h->uiScore[row][kOwnCol], h->uiScore[row][kOwnCol + 1],
                place + 1, n, gm->iHeatNum == cGameModeMan::kFinalHeat ? (on ? "the medal decided" : "the final again")
                : gm->iNextHeat == cGameModeMan::kFinalHeat ? "on to the final" : gm->iNextHeat == cGameModeMan::kHeat2
                ? "heat 2 next" : "heat 1 again", win ? "; a Freestyle difficulty win for both" : loss
                ? "; a Freestyle difficulty loss for both" : "");
    return 1;
}

extern "C" int PcCtmTrickCoopScore(int idx, unsigned int* score)
{
    const cGMBigAirHandler* h = Handler();
    const int k = idx == HumanRider(0) ? 0 : idx == HumanRider(1) ? 1 : -1;
    if (!Coop() || !h || k < 0 || !score)
        return 0;
    *score = h->uiScore[HeatRow()][kOwnCol + k];
    return 1;
}

extern "C" int PcCtmTrickCoopSoFar(int idx, int* value)
{
    cGMBigAirHandler* h = Handler();
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    if (!h || !Coop() || !ai || idx < 0 || idx >= kHumans || !ai->Riders[idx] || ai->Riders[idx]->mFinishTime < 0.0f
        || ai->isRaceFinished())
        return 0;
    *value = (int)h->uiScore[HeatRow()][kDuoCol];
    return 1;
}

extern "C" int PcCtmTrickCoopRank(int* rank, int* score)
{
    const cGMBigAirHandler* h = Handler();
    if (!Coop() || !h)
        return 0;
    const int place = cGameModeMan_iRanking[kDuoCol];
    *rank = place >= 0 && place < kBars ? place : 3;
    *score = (int)(h->uiScore[cGameModeMan::kFinalHeat - 1][kDuoCol] / 2u);   // (the duo's at twice the target)
    return 1;
}

extern "C" int PcCtmTrickCoopHeat(int* place1, int* score1)
{
    const cGMBigAirHandler* h = Handler();
    if (!Coop() || !h)
        return 0;
    *place1 = cGameModeMan_iRanking[kDuoCol] + 1;
    *score1 = cGameModeMan::bDidNotFinish[HumanRider(1)] ? -1 : HumanScore(1);
    return 1;
}

namespace {

/** SSX3_CTM_TEST_SCORES (PcCtmTrickDiag): the list, read once (an event segment's: at its start). */
struct TestScores {
    int read, race, n, n1;
    int v[kTestScores];
    int v1[kTestScores];            ///< round K11b: SSX3_CTM_TEST_SCORES1, the co-op partner's (rider 1)
    int offline;                    ///< the Freestyle heats started offline (no segment: the n-th heat's count)
    int was;                        ///< the game flow at the last tick (an EventStart counts an offline heat; the
                                    ///< results' background replay rides from the gate again without one)
};
TestScores sTest;

void TestScoresTick(cGame* game)
{
    // (round K15: read again for each event segment: a client rides many in one process, a test's switches with them)
    if (!sTest.read || (PcCtmEventOn() && sTest.race != PcRaceNumber())) {
        sTest.read = 1;
        sTest.race = PcRaceNumber();
        sTest.n = sTest.n1 = 0;
        const char* e = getenv("SSX3_CTM_TEST_SCORES");
        for (const char* p = e; p && *p && sTest.n < kTestScores;) {
            int v, used = 0;
            if (sscanf(p, "%d%n", &v, &used) != 1 || used <= 0)
                break;
            sTest.v[sTest.n++] = v;
            p += used;
            p += *p == ',';
        }
        const char* e1 = getenv("SSX3_CTM_TEST_SCORES1");      // round K11b: the co-op partner's
        for (const char* p = e1; p && *p && sTest.n1 < kTestScores;) {
            int v, used = 0;
            if (sscanf(p, "%d%n", &v, &used) != 1 || used <= 0)
                break;
            sTest.v1[sTest.n1++] = v;
            p += used;
            p += *p == ',';
        }
        if (sTest.n || sTest.n1)
            HostLog("ctm", "SSX3_CTM_TEST_SCORES: the human's points in its career Freestyle heats held at %d "
                    "value(s), the co-op partner's at %d (a test)", sTest.n, sTest.n1);
    }
    const int state = game->mCurrentStateID;
    const int riding = state == kGFSM_Riding;
    if (state == kGFSM_EventStart && sTest.was != kGFSM_EventStart && !PcCtmEventOn() && Handler())
        sTest.offline++;
    sTest.was = state;
    const int replay = game->Replay ? game->Replay->State : 0;
    const int e = cBENewRaceInterface_newRace.cGameEvent;
    const int points = PcCtmEventOn() && (e == kGAMEEVENT_RIVALPOINTS || (e >= kGAMEEVENT_POINTS_PEAK1
                                                                          && e <= kGAMEEVENT_POINTS_PEAK3));
    if ((!sTest.n && !sTest.n1) || !riding || (replay > 0 && replay < 10) || !(Handler() || points) || !game->AI)
        return;                                 // (round K16: the backcountry's points events too)
    const int heat = PcCtmEventOn() ? PcCtmEventHeat() : sTest.offline;    // (1-based; a segment's heat run)
    for (int k = 0; k < 2; k++) {
        const int n = k ? sTest.n1 : sTest.n;
        cRider* r = k < game->AI->NumberOfPlayersAllocated ? game->AI->Riders[HumanRider(k)] : 0;
        if (heat < 1 || heat > n || !r || !r->mMetrix)
            continue;
        r->mMetrix->Totals.TotalPoints = k ? sTest.v1[heat - 1] : sTest.v[heat - 1];
    }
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
