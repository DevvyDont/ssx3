// pc/net/match.cpp: a private lobby's match rules (round OL1a; notes/online/MODES_ONLINE.md section 10): heats for
// every event, contact, the host's end. The descriptor's lines (pc/net/race.cpp) are `heats N`, `heat_score
// best|total`, `race_score points|time`, `contact 0|1` and `host S`; the free ride's `end T` ends any event for tests.
//
// Heats. A heat ends at the first tick the game flow is at the finish line (kGFSM_Finishline): the results gate
// releases the finish there at finish + 32 on every machine (notes/online/ROLLBACK.md section 13), so the heat's end
// tick E is the same everywhere. Each rider's place, score (trick events: points; races: the finish time in 1/60 s)
// and did-not-finish are recorded then, in a page the rollback keeps (a re-simulated end records again). After a heat
// other than the last, no machine simulates a tick past E: an online client waits until E is confirmed (every input
// up to it final: the riders past the line ride with neutral input, so the state at E is the server's), each machine
// shows a short standings card, then restarts the event as the game's own restart does (cGame::restart: the partial
// restart, the mode handler's heat restart, the event's start) with the race's streams seeded again from (seed, heat).
// The load ends at the barrier (PreEvent) as a race's first load does; the online session starts the next heat there
// at a server tick every machine shares (pc/net/netgame.cpp: the heat's START), its first race tick E + 1, so race
// ticks run on across heats and the session's frames, inputs and hashes never see a tick twice. The last heat's end
// puts the match's standings into the game's tables for the results screen (hook net_results_rows):
//  - races by points: 10, 8, 6, 4, 2, 1 for places 1-6, 0 for a did-not-finish; ties by the best single heat's place,
//    then the last heat's place;
//  - races by time: the heats' times added; a did-not-finish in any heat ranks after every rider who finished all;
//  - trick events: the best heat's score or the heats' total (a did-not-finish scores 0); ties by the last heat.
//
// Contact. `contact 0` ghosts every pair of riders (net_contact_off: no push apart, no momentum, no shove, so no
// knock-down), in races and trick events; absent, the format's default (races and Showoff on, Jam off).
//
// The host's end. The session's (pc/net/netgame.cpp: the hub's command on the server, or the host's pause menu's End
// match through the server) or the descriptor's `end T`: at race tick T on every machine the results so far are
// logged, marked "ended by the host", and the race is left for the lobby. Between heats the match ends at once.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "be/beintnewrace.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uiengine.h"
#include "ui/uitext.h"
#include "fe/ovstatehud.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "match.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern int cGameModeMan_iRanking[];         // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];        // main/gamemode: the rider at each place
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_timePointspct_d[];          // "timePoints%d": a results row's score
extern "C" int PcRaceHeatRestart(struct cGame* game, int heat, int base);  // pc/net/race.cpp
extern "C" int PcNetConfirmedTick(void);    // pc/net/netgame.cpp: an online client's confirmed tick (else INT_MAX)
extern "C" int PcNetIsServer(void);         // pc/net/netgame.cpp
extern "C" void PcNetClientQuit(const char* why);
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_getTimeLimit(void* iface, int heat);
extern "C" void PcNetDrawCardText(struct cOVStateHUD1P* h, const char* text, float r, float g, float b, float a,
                                  float scale, float dy, float dim);   // pc/net/notice.cpp

namespace {

enum {
    kRiders = 6,
    kMPSlopeHandler = 9,        ///< cGameModeMan_aHandler[9]: cGMMPSlopeHandler (the descriptor's trick events)
    kCardFrames = 300,          ///< the between-heats card's frames (5 s at 60 fps; SSX3_HEAT_CARD_FRAMES)
    kNever = 0x7FFFFFFF,
};

const int kPlacePoints[kRiders] = {10, 8, 6, 4, 2, 1};     // main's table (MODES_ONLINE.md section 10)

/** One rider's result in one heat. */
struct HeatRes {
    int place;                  // 0-based (cGameModeMan_iRanking)
    int score;                  // trick events: points; races: the finish time in 1/60 s (cGameModeMan uiFinalScores)
    int dnf;                    // did not finish (the clock ran out, or not over the line)
};

/** The match's settings (not simulation state). */
struct Cfg {
    PcMatchDesc m;
    int heats;                  // 1 .. 3 (1 without a line)
    int trick;                  // a trick event (Slopestyle, Big Air, Super Pipe)
    int contact;                // the contact in force (1 on, 0 off)
    int riders;                 // riders ranked (the race's riders)
    int humans;
    int format;
    int endAt;                  // the descriptor's `end T` (race tick; 0 none)
    int sessionEnd;             // the session's host's end (race tick; -1 none)
    int cardFrames;             // the card's length in frames
    int card;                   // frames the card has been shown this gap
    int waitLogged;
    char endWhy[64];
};
Cfg sCfg;

/** Simulation state: restored with the game by the rollback (one page, PcNetMatchRollRange). */
struct Sim {
    int on;                     // 1 while a match with rules is loaded
    int heat;                   // the heat under way (1-based)
    int base;                   // its first race tick
    int endTick;                // its end tick (-1: running)
    int recorded;               // heats recorded
    HeatRes res[kPcMatchMaxHeats][kRiders];
    int standings;              // the match's standings are in the game's tables (the last heat's end)
    int total[kRiders];         // the match's totals (points, 1/60 s, or score)
    int fin[kRiders];           // heats finished
    int ended;                  // the host's end: 1 at its tick (the race is left)
    int endedTick;
} __attribute__((aligned(4096)));  // (one page)
Sim sSim;

const char* EventName(int trick)
{
    return trick ? "trick event" : "race";
}

cAI* Ai()
{
    return SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
}

/** The slot of rider index @p rider (a human), or -1 (an AI rider). */
int SlotOfRider(const cAI* ai, int rider)
{
    for (int k = 0; ai && k < sCfg.humans && k < ai->NumberOfPlayersAllocated; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mAIIndex == rider)
            return k;
    }
    return -1;
}

/** A rider's name for the card and the log: its player's name, else P<slot + 1>, else RIDER <index + 1>. */
void RiderName(const cAI* ai, int rider, char* buf, int size)
{
    const int k = SlotOfRider(ai, rider);
    if (k >= 0 && PcRaceSlotName(k, buf, size) && buf[0])
        return;
    if (k >= 0)
        snprintf(buf, (size_t)size, "P%d", k + 1);
    else
        snprintf(buf, (size_t)size, "RIDER %d", rider + 1);
}

int Riders(const cAI* ai)
{
    int n = ai ? ai->NumberOfRidersAllocated : 0;
    return n > kRiders ? kRiders : n;
}

/** Records heat @p h's results from the game's tables (the heat's end tick). */
void Record(const cAI* ai, int h)
{
    const int n = Riders(ai);
    for (int r = 0; r < kRiders; r++) {
        HeatRes& x = sSim.res[h][r];
        x.place = r < n ? cGameModeMan_iRanking[r] : -1;
        x.dnf = r < n ? cGameModeMan::bDidNotFinish[r] != 0 : 1;
        x.score = r < n && !x.dnf ? (int)cGameModeMan::uiFinalScores[r] : 0;
    }
    sSim.recorded = h + 1;
}

/** The match's totals over the recorded heats, and its places (@p place: each rider's, 0-based). */
void Totals(int n, int* place)
{
    int key[kRiders][3];        // the sort keys, best first: (primary, tie 1, tie 2), smaller is better
    for (int r = 0; r < n; r++) {
        int total = 0, fin = 0, bestPlace = kRiders, best = 0;
        for (int h = 0; h < sSim.recorded; h++) {
            const HeatRes& x = sSim.res[h][r];
            fin += !x.dnf;
            if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
                total += x.dnf ? 0 : x.score;
            else if (!sCfg.trick)
                total += x.dnf || x.place < 0 || x.place >= kRiders ? 0 : kPlacePoints[x.place];
            else if (sCfg.m.heatScore == kPcMatchTotal)
                total += x.dnf ? 0 : x.score;
            else
                best = !x.dnf && x.score > best ? x.score : best;
            if (!x.dnf && x.place >= 0 && x.place < bestPlace)
                bestPlace = x.place;
        }
        if (sCfg.trick && sCfg.m.heatScore != kPcMatchTotal)
            total = best;
        sSim.total[r] = total;
        sSim.fin[r] = fin;
        const int last = sSim.recorded ? sSim.res[sSim.recorded - 1][r].place : kRiders;
        if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime) {
            key[r][0] = sSim.recorded - fin;                    // every heat finished first
            key[r][1] = total;
            key[r][2] = last;
        } else {
            key[r][0] = -total;                                 // the most points / the best score
            key[r][1] = sCfg.trick ? last : bestPlace;
            key[r][2] = sCfg.trick ? r : last;
        }
    }
    for (int r = 0; r < n; r++) {
        place[r] = 0;
        for (int o = 0; o < n; o++) {
            if (o == r)
                continue;
            int better = 0, k = 0;
            while (k < 3 && key[o][k] == key[r][k])
                k++;
            better = k < 3 ? key[o][k] < key[r][k] : o < r;     // full ties: the lower rider index first
            place[r] += better;
        }
    }
}

/** The last heat's end: the match's standings into the game's tables (the results screen and the standings log). */
void Standings(const cAI* ai)
{
    const int n = Riders(ai);
    int place[kRiders];
    Totals(n, place);
    for (int r = 0; r < n; r++) {
        cGameModeMan_iRanking[r] = place[r];
        cGameModeMan_iCharRank[place[r]] = r;
        cGameModeMan::uiFinalScores[r] = (unsigned int)sSim.total[r];
        cGameModeMan::bDidNotFinish[r] = !sCfg.trick && sCfg.m.raceScore == kPcMatchTime ? sSim.fin[r] < sSim.recorded
                                         : sSim.fin[r] == 0;
    }
    sSim.standings = 1;
}

/** The log lines of heat @p h (first simulations only). */
void LogHeat(const cAI* ai, int h)
{
    char line[600];
    int n = 0;
    for (int r = 0; r < Riders(ai) && n < (int)sizeof line - 80; r++) {
        const HeatRes& x = sSim.res[h][r];
        n += snprintf(line + n, sizeof line - (size_t)n, "%s%d: place %d, %s %d, dnf %d", r ? "; " : "", r,
                      x.place + 1, sCfg.trick ? "score" : "time", x.score, x.dnf);
    }
    HostLog("match", "heat %d of %d over at race tick %d: %s", h + 1, sCfg.heats, sSim.endTick, line);
}

/** The text of a total: "12 PTS", "1:23.45" or "4,520". */
void TotalText(int r, char* buf, int size)
{
    const int v = sSim.total[r];
    if (!sCfg.trick && sCfg.m.raceScore == kPcMatchTime) {
        const int cs = v * 100 / 60;
        snprintf(buf, (size_t)size, "%d:%02d.%02d", cs / 6000, cs / 100 % 60, cs % 100);
    } else if (!sCfg.trick) {
        snprintf(buf, (size_t)size, "%d PTS", v);
    } else {
        snprintf(buf, (size_t)size, "%d", v);
    }
}

/**
 * A trick event's clock for the heat starting (its first tick, every machine; re-simulated alike): the two-player
 * handler (cGMMPSlopeHandler::init) runs a single last heat, the career's heat 3, on getTimeLimit(race, 3); a match
 * of N heats runs the career's last N, heat h on getTimeLimit(race, 3 - N + h), so its last heat is the event's own.
 * Only while the clock is still the handler's (no checkpoint bonus yet).
 */
void HeatClock(int tick)
{
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (!gm || gm->iCurrModeHandler != kMPSlopeHandler)
        return;
    void* race = cBE_getInterface_Fv(cBE_getBE(), 0);
    const int career = 3 - sCfg.heats + sSim.heat;
    const unsigned int own = (unsigned int)cBENewRaceInterface_getTimeLimit(race, 3) * 60u;
    const unsigned int want = (unsigned int)cBENewRaceInterface_getTimeLimit(race, career) * 60u;
    const unsigned int was = gm->uiTimeLimit;
    if (was == own && want > 0)
        gm->uiTimeLimit = want;
    if (!PcRollbackResimulating())
        HostLog("match", "heat %d of %d: the clock %u s (the career's heat %d; getTimeLimit 1 / 2 / 3: %d / %d / %d s) "
                "at race tick %d", sSim.heat, sCfg.heats, gm->uiTimeLimit / 60, career,
                cBENewRaceInterface_getTimeLimit(race, 1), cBENewRaceInterface_getTimeLimit(race, 2),
                cBENewRaceInterface_getTimeLimit(race, 3), tick);
}

/** The end of the match by the host (every machine at the same tick): the results so far, then the lobby. */
void EndByHost(const cAI* ai, const char* why)
{
    sSim.ended = 1;
    sSim.endedTick = PcRaceTick();
    if (PcRollbackResimulating())
        return;
    if (ai && sSim.recorded > 0) {
        int place[kRiders];
        Totals(Riders(ai), place);
    }
    HostLog("match", "the match is ended by the host (%s) at race tick %d, heat %d of %d: %d heat%s complete",
            why, sSim.endedTick, sSim.heat, sCfg.heats, sSim.recorded, sSim.recorded == 1 ? "" : "s");
    PcNetMatchLogResults(PcRaceNumber());
    PcNetClientQuit("the match was ended by the host");
    PcRaceLeave("the match was ended by the host");
    PcRaceAbort();              // between heats: the race is at its load or barrier (the leave's own way there)
}

} // namespace


// ---- the descriptor ---------------------------------------------------------------------------------------------

extern "C" void PcNetMatchDescInit(PcMatchDesc* m)
{
    m->heats = 0;
    m->heatScore = -1;
    m->raceScore = -1;
    m->contact = -1;
    m->host = -1;
}

extern "C" int PcNetMatchParseKey(const char* key, const char* value, PcMatchDesc* m)
{
    char word[16];
    if (!strcmp(key, "heats"))
        return sscanf(value, "%d", &m->heats) == 1 && m->heats >= 1 && m->heats <= kPcMatchMaxHeats;
    if (!strcmp(key, "contact"))
        return sscanf(value, "%d", &m->contact) == 1 && (m->contact == 0 || m->contact == 1);
    if (!strcmp(key, "host"))
        return sscanf(value, "%d", &m->host) == 1 && m->host >= -1 && m->host < kPcRaceSlots;
    if (!strcmp(key, "heat_score")) {
        if (sscanf(value, "%15s", word) != 1)
            return 0;
        m->heatScore = !strcmp(word, "best") ? kPcMatchBest : !strcmp(word, "total") ? kPcMatchTotal : -2;
        return m->heatScore >= 0;
    }
    if (!strcmp(key, "race_score")) {
        if (sscanf(value, "%15s", word) != 1)
            return 0;
        m->raceScore = !strcmp(word, "points") ? kPcMatchPoints : !strcmp(word, "time") ? kPcMatchTime : -2;
        return m->raceScore >= 0;
    }
    return -1;
}

extern "C" int PcNetMatchFormat(const PcMatchDesc* m, char* buf, int size, int n)
{
    char line[160];
    int k = 0;
    line[0] = 0;
    if (m->heats > 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "heats %d\n", m->heats);
    if (m->heatScore >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "heat_score %s\n", m->heatScore ? "total" : "best");
    if (m->raceScore >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "race_score %s\n", m->raceScore ? "time" : "points");
    if (m->contact >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "contact %d\n", m->contact);
    if (m->host >= 0)
        k += snprintf(line + k, sizeof line - (size_t)k, "host %d\n", m->host);
    if (!k)
        return n;
    int w = snprintf(n < size ? buf + n : 0, n < size ? (size_t)(size - n) : 0, "%s", line);
    return w > 0 ? n + w : n;
}

extern "C" int PcNetMatchCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const PcMatchDesc& m = d->match;
    const int trick = d->gameMode >= 1 && d->gameMode <= 3;
    if (m.heats > 1 && d->fr.on) {
        snprintf(err, (size_t)errSize, "heats %d: a free ride has no heats", m.heats);
        return 0;
    }
    if (m.heatScore >= 0 && !trick) {
        snprintf(err, (size_t)errSize, "heat_score is the trick events' (Slopestyle, Big Air, Super Pipe), not mode %d",
                 d->gameMode);
        return 0;
    }
    if (m.raceScore >= 0 && d->gameMode != 0) {
        snprintf(err, (size_t)errSize, "race_score is the races', not mode %d", d->gameMode);
        return 0;
    }
    if (m.host >= d->humans) {
        snprintf(err, (size_t)errSize, "host %d is not a human slot (humans %d)", m.host, d->humans);
        return 0;
    }
    return 1;
}

// ---- the match --------------------------------------------------------------------------------------------------

extern "C" void PcNetMatchLoad(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    memset(&sCfg, 0, sizeof sCfg);
    sCfg.m = d->match;
    sCfg.heats = d->match.heats > 1 ? d->match.heats : 1;
    sCfg.trick = d->gameMode >= 1 && d->gameMode <= 3;
    sCfg.humans = d->humans;
    sCfg.format = d->format;
    sCfg.contact = d->match.contact >= 0 ? d->match.contact : d->format == kPcRaceFormatJam ? 0 : 1;
    sCfg.endAt = !d->fr.on && d->fr.end > 0 ? d->fr.end : 0;     // a free ride ends itself (pc/net/freeride.cpp)
    sCfg.sessionEnd = -1;
    const char* e = getenv("SSX3_HEAT_CARD_FRAMES");
    sCfg.cardFrames = e && *e ? atoi(e) : kCardFrames;
    sSim.heat = 1;
    sSim.endTick = -1;
    sSim.endedTick = -1;
    sSim.on = sCfg.heats > 1 || sCfg.contact == 0 || sCfg.endAt > 0 || d->match.host >= 0;
    if (!sSim.on)
        return;
    const char* scoring = sCfg.heats < 2 ? "" : sCfg.trick ? (d->match.heatScore == kPcMatchTotal
                          ? " (the total of the heats)" : " (the best heat)") : (d->match.raceScore == kPcMatchTime
                          ? " (total time)" : " (points per place)");
    HostLog("match", "match rules: %s, %d heat%s%s, contact %s; the host's slot %d", EventName(sCfg.trick),
            sCfg.heats, sCfg.heats == 1 ? "" : "s", scoring, sCfg.contact ? "on" : "off (every pair ghosted)",
            d->match.host);
    if (sCfg.endAt > 0)
        HostLog("match", "the descriptor's end: the host's end at race tick %d (a test stand-in)", sCfg.endAt);
}

extern "C" int PcNetMatchHeats(void)
{
    return PcRaceActive() ? sCfg.heats : 0;
}

extern "C" int PcNetMatchHeat(void)
{
    return PcRaceActive() ? sSim.heat : 0;
}

extern "C" int PcNetMatchIsHost(int slot)
{
    return PcRaceActive() && sCfg.m.host >= 0 && slot == sCfg.m.host;
}

extern "C" int PcNetMatchHostSlot(void)
{
    return PcRaceActive() ? sCfg.m.host : -1;
}

extern "C" int PcNetMatchContactOff(void)
{
    return sSim.on && !sCfg.contact && PcRaceActive();
}

extern "C" void PcNetMatchTickEnd(struct cGame* game)
{
    if (!sSim.on || !game || !game->AI || !PcRaceActive() || sSim.ended)
        return;
    const int tick = PcRaceTick();
    if (tick < 0)
        return;
    if (sCfg.trick && sCfg.heats > 1 && tick == (sSim.heat > 1 ? sSim.base : 0))
        HeatClock(tick);
    const int endAt = sCfg.sessionEnd >= 0 ? sCfg.sessionEnd : sCfg.endAt;
    if (endAt > 0 && tick >= endAt && sSim.endTick < 0) {
        EndByHost(game->AI, sCfg.sessionEnd >= 0 ? sCfg.endWhy : "the descriptor's end");
        return;
    }
    if (sSim.endTick >= 0 || game->mCurrentStateID != kGFSM_Finishline || sCfg.heats < 2)
        return;
    sSim.endTick = tick;                                        // the heat's end: the results gate's tick
    Record(game->AI, sSim.heat - 1);
    if (sSim.heat == sCfg.heats)
        Standings(game->AI);
    if (!PcRollbackResimulating()) {
        LogHeat(game->AI, sSim.heat - 1);
        if (sSim.heat < sCfg.heats)
            HostLog("match", "heat %d: the next heat starts at race tick %d (after the barrier)", sSim.heat + 1,
                    tick + 2);
    }
}

extern "C" int PcNetMatchHold(struct cGame* game)
{
    if (!sSim.on || sSim.endTick < 0 || sSim.heat >= sCfg.heats || !game || sSim.ended)
        return 0;
    if (PcRaceTick() <= sSim.endTick)
        return 0;                                               // the heat's last tick (E + 1) runs first
    if (sCfg.sessionEnd >= 0) {
        EndByHost(game->AI, sCfg.endWhy);                       // the host's end, due later: between heats, now
        return 1;
    }
    const int confirmed = PcNetConfirmedTick();
    if (confirmed < sSim.endTick + 1) {
        if (!sCfg.waitLogged++)
            HostLog("match", "heat %d over at race tick %d: waiting for it to be confirmed (confirmed %d)", sSim.heat,
                    sSim.endTick, confirmed);
        return 1;
    }
    if (sCfg.card == 0) {
        int place[kRiders];
        Totals(Riders(game->AI), place);
        HostLog("match", "heat %d of %d over (race tick %d): the standings card for %d frames", sSim.heat,
                sCfg.heats, sSim.endTick, sCfg.cardFrames);
    }
    if (sCfg.card++ < sCfg.cardFrames)
        return 1;
    const int base = sSim.endTick + 2;
    sCfg.card = 0;
    sCfg.waitLogged = 0;
    sSim.heat++;
    sSim.base = base;
    sSim.endTick = -1;
    PcNetFormatHeatRestart(sSim.heat, base);                    // a Showoff's AUTO spells carry on (frozen at 0)
    PcRaceHeatRestart(game, sSim.heat, base);
    return 1;
}

extern "C" int PcNetMatchHeatBase(void)
{
    return sSim.on && sSim.heat > 1 ? sSim.base : 0;
}

extern "C" int PcNetMatchBetweenHeats(void)
{
    return sSim.on && sSim.endTick >= 0 && sSim.heat < sCfg.heats && !sSim.ended && PcRaceActive()
           && PcRaceTick() > sSim.endTick;
}

extern "C" int PcNetMatchLockFrom(void)
{
    return sSim.on && sSim.endTick >= 0 && sSim.heat < sCfg.heats && !sSim.ended ? sSim.endTick + 1 : -1;
}

extern "C" int PcNetMatchNextHeat(void)
{
    return sSim.on && PcRaceActive() ? sSim.heat : 0;
}

extern "C" void PcNetMatchEndAt(int tick, const char* why)
{
    if (!PcRaceActive() || sSim.ended)
        return;
    snprintf(sCfg.endWhy, sizeof sCfg.endWhy, "%s", why ? why : "the host's end");
    if (!sSim.on) {                                             // (a race with no match lines: the end still holds)
        sSim.on = 1;
        sSim.heat = 1;
        sSim.endTick = -1;
    }
    if (tick < 0 || PcNetMatchBetweenHeats()) {
        EndByHost(Ai(), sCfg.endWhy);
        return;
    }
    if (sCfg.sessionEnd < 0 || tick < sCfg.sessionEnd) {
        sCfg.sessionEnd = tick;
        HostLog("match", "the host's end: the match ends at race tick %d (%s)", tick, sCfg.endWhy);
    }
}

extern "C" int PcNetMatchEnded(void)
{
    return sSim.ended;
}

extern "C" int PcNetMatchEndTick(void)
{
    return sCfg.sessionEnd >= 0 ? sCfg.sessionEnd : sCfg.endAt > 0 ? sCfg.endAt : -1;
}

extern "C" int PcNetMatchSlotTotal(int slot, int* score, int* finished)
{
    cAI* ai = Ai();
    if (!sSim.on || sCfg.heats < 2 || sSim.heat < sCfg.heats || !ai || slot < 0
        || slot >= ai->NumberOfPlayersAllocated)
        return 0;                                               // (a heat before the last: the heat's own result)
    if (sSim.recorded < sSim.heat)
        Record(ai, sSim.heat - 1);                              // the last heat's results, as the game has them now
    const cRider* r = ai->Players[slot];
    int place[kRiders];
    Totals(Riders(ai), place);
    *score = sSim.total[r->mAIIndex];
    *finished = sSim.fin[r->mAIIndex] > 0;
    return 1;
}

extern "C" int PcNetMatchLiveScore(int rider, int heatScore)
{
    if (!sSim.on || !sCfg.trick || sCfg.heats < 2 || rider < 0 || rider >= kRiders)
        return heatScore;
    int best = heatScore, total = heatScore;
    for (int h = 0; h < sSim.heat - 1 && h < sSim.recorded; h++) {     // the heats before this one
        const HeatRes& x = sSim.res[h][rider];
        if (x.dnf)
            continue;
        total += x.score;
        best = x.score > best ? x.score : best;
    }
    return sCfg.m.heatScore == kPcMatchTotal ? total : best;
}

// ---- the results ------------------------------------------------------------------------------------------------

/**
 * net_results_rows (cOVState_FINAL_STANDINGS::onGainTransition, before its rows are filled): a match's last heat
 * puts its standings into the game's tables again (the post-race replay may have put a frame's tables back).
 * @param count the rows the screen lists
 */
extern "C" void PcHook_net_results_rows(int* count)
{
    (void)count;
    cAI* ai = Ai();
    if (!sSim.on || !sSim.standings || !ai)
        return;
    Standings(ai);
}

extern "C" int PcNetMatchResultsScreen(struct cUIState* state)
{
    cAI* ai = Ai();
    if (!sSim.on || !sSim.standings || !ai || !state)
        return 0;
    const cUIState* st = state;
    char buf[32], text[32];
    for (int i = 0; i < Riders(ai); i++) {
        const int r = cGameModeMan_iCharRank[i];
        snprintf(buf, sizeof buf, str_timePointspct_d, i + 1);
        cUIThing* t = st->mpScreen ? cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(buf)) : 0;
        if (!t || r < 0 || r >= kRiders)
            continue;
        TotalText(r, text, sizeof text);
        if (cGameModeMan::bDidNotFinish[r] && !sCfg.trick && sCfg.m.raceScore == kPcMatchTime)
            snprintf(text, sizeof text, "DNF");
        ((cUIText*)t)->setAsciiString(text);
    }
    HostLog("match", "results: the match's standings over %d heats", sSim.recorded);
    return 0;                                                   // (the medals: the caller's rule, on these places)
}

extern "C" void PcNetMatchLogResults(int race)
{
    cAI* ai = Ai();
    if (!sSim.on || !ai || (sCfg.heats < 2 && !sSim.ended))
        return;
    int place[kRiders];
    const int n = Riders(ai);
    Totals(n, place);
    char line[900];
    int k = 0;
    for (int r = 0; r < n && k < (int)sizeof line - 120; r++) {
        char name[24];
        RiderName(ai, r, name, sizeof name);
        k += snprintf(line + k, sizeof line - (size_t)k, "; %d: place %d, total %d, finished %d, heats", r,
                      place[r] + 1, sSim.total[r], sSim.fin[r]);
        for (int h = 0; h < sSim.recorded && k < (int)sizeof line - 40; h++)
            k += snprintf(line + k, sizeof line - (size_t)k, " %d/%d/%d", sSim.res[h][r].place + 1,
                          sSim.res[h][r].score, sSim.res[h][r].dnf);
    }
    HostLog("race", "race %d match: heats %d, played %d, scoring %s, contact %d, ended %s%s", race, sCfg.heats,
            sSim.recorded, sCfg.trick ? (sCfg.m.heatScore == kPcMatchTotal ? "total" : "best")
            : (sCfg.m.raceScore == kPcMatchTime ? "time" : "points"), sCfg.contact,
            sSim.ended ? "by the host" : "complete", line);
}

extern "C" void PcNetMatchRenderTop(struct cGame* game)
{
    if (!PcNetMatchBetweenHeats() || !game || !game->UI)
        return;
    static int hud;
    if (!hud)
        hud = GetHashValue32("hud");
    cOVStateHUD1P* h = (cOVStateHUD1P*)game->UI->mStateStack.findState(hud);
    cAI* ai = game->AI;
    if (!h || !ai)
        return;
    char text[48];
    snprintf(text, sizeof text, "HEAT %d OF %d", sSim.heat, sCfg.heats);
    PcNetDrawCardText(h, text, 1.0f, 0.75f, 0.2f, 1.0f, 1.0f, -150.0f, 0.55f);
    int place[kRiders];
    const int n = Riders(ai);
    Totals(n, place);
    for (int p = 0; p < n; p++) {
        for (int r = 0; r < n; r++) {
            if (place[r] != p)
                continue;
            char name[24], total[24];
            RiderName(ai, r, name, sizeof name);
            TotalText(r, total, sizeof total);
            snprintf(text, sizeof text, "%d  %s  %s", p + 1, name, total);
            const int k = SlotOfRider(ai, r);
            const int local = k >= 0 && k == PcRaceLocalSlot();
            PcNetDrawCardText(h, text, 1.0f, 1.0f, local ? 0.3f : 1.0f, 1.0f, 0.6f, -90.0f + 34.0f * (float)p, 0.0f);
        }
    }
}

extern "C" void PcNetMatchRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sSim.on ? *lo + (unsigned int)sizeof sSim : *lo;
}
