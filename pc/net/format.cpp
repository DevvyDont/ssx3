// pc/net/format.cpp: the online trick events' formats (round OM1a; notes/online/MODES_ONLINE.md sections 6.1 and 9).
//
// The descriptor's "format" line sits beside its event (pc/net/race.cpp). Showoff (the 1v1) is SSX 3's own two-player
// trick event, the 2003 online game's and Multi Play's (game path 2, handler cGMMPSlopeHandler): one shared clock that
// the leader extends at each checkpoint (the first rider to reach it), the pickups and every world object shared, and
// contact between the riders (shoulder checks, shoves, knock-downs) as in races. This file adds what the user's rules
// (MODES_ONLINE 6.1, 6.2: D4, D6, D7) need on top:
//  - The descriptor's rules (PcNetFormatCheck): a trick event on path 2, exactly two humans, no AI, no free ride.
//  - A dropped rider (D6): while the server's bot rides the slot (the frames' kNetSlotAuto, simulation input on every
//    machine: PcNetFormatSetAuto beside each Feed; offline, SSX3_SHOWOFF_AUTO for tests) its score is frozen at the
//    value it had when the bot took over (cRiderMetrix::Totals.TotalPoints held at each tick's start and end, and the
//    finish's score taken from it: hook net_trick_finish), and it rides ghosted: no contact with the other rider
//    (hook net_contact_off in cRider::checkOpponentCollisions), so a bot never knocks the remaining human down. A
//    handover (the player back) unfreezes it from the frozen value, and contact returns. The clock and the shared
//    checkpoints follow the game's rules throughout: a checkpoint the bot reaches first extends the shared clock as
//    the dropped player's would have (only ever more time for both; MODES_ONLINE 9.3).
//  - The result (hook net_trick_ranked, after the game's sortScores(2)): a did-not-finish (the clock ran out) scores 0;
//    both did not finish: a draw; one did not finish: the finisher wins; else the higher score wins, equal scores
//    draw. A rider who finished under the bot (never came back) is a finish with the frozen score. The places follow
//    the result (the winner first; a draw in slot order), the same on every machine whatever the host's qsort does
//    with equal scores. The results screen gives both riders their place's medal (none for a did-not-finish; D4) and
//    a one-line outcome; the race's end logs the result line the hub reads (tools/online/hub_stub.py).
// The format's state (each slot's AUTO spell, frozen score and finish) is simulation state: one page in the rollback
// set while a Showoff is loaded (PcNetFormatRollRange), none otherwise. Without a format line nothing here acts.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/ridermetrix.h"
#include "ai/riderhandler.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/ssxapp.h"
#include "be/beintnewrace.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "match.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern int cGameModeMan_iRanking[];         // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];        // main/gamemode: the rider at each place
extern cGameModeHandler* cGameModeMan_aHandler[];   // main/gamemode: the handlers by iCurrModeHandler
extern "C" int cAI_isRaceFinished(void* ai);
extern "C" void cUIState_hideObjSafe(void* state, char* name);
extern "C" void cUIState_showObjSafe(void* state, char* name);
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash);
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_gold[];                     // the results' medal icons, one each, by the first three rows
extern char str_silver[];
extern char str_bronze[];
extern char str_helptext_b[];               // the results' help line (the game's two-player "congratulations")

namespace {

enum {
    kSlots = 2,                 // Showoff's riders
    kRing = 256,                // ticks of AUTO flags kept per slot (as pc/net/race.cpp's input timeline)
    kSpellsMax = 8,             // SSX3_SHOWOFF_AUTO's spells
    kMPSlopeHandler = 9,        // cGameModeMan_aHandler[9]: cGMMPSlopeHandler (path 2's trick events)
    kOutcomeNone = 0,
    kOutcomeWin = 1,
    kOutcomeDraw = 2,
};

/** One slot's AUTO flag at one tick (the net session's, -1 tick: none). */
struct AutoIn {
    int tick;
    int on;
};

/** The format's settings and input (not simulation state: kept across rollbacks). */
struct Cfg {
    int format;                         // PcRaceFormat of the loaded descriptor race
    int event;                          // the descriptor's event (1 Slopestyle, 3 Big Air, 2 Super Pipe)
    int location;
    AutoIn in[kSlots][kRing];           // the net session's AUTO flags by race tick
    int spells;                         // SSX3_SHOWOFF_AUTO="slot:from:to,..." (race ticks; to -1: to the end)
    int spell[kSpellsMax][3];
    int loggedTick;                     // the newest tick whose verification lines were written (first runs only)
    short lastHits[kSlots];             // the checkpoint counts and the clock at the last logged tick
    unsigned int lastLimit;
    int lastMotion[kSlots];             // each rider's motion state at the last logged tick
    int lastContact;                    // the AI tick of the newest contact logged
    int seen[3];                        // the pair's CollideTick, P1's and P2's PunchTick last seen (a change: a
                                        // contact)
};
Cfg sCfg;

/** Simulation state: restored with the game by the rollback (one page, PcNetFormatRollRange). */
struct Sim {
    int on;                             // 1 while a Showoff race is loaded
    int autoNow[kSlots];                // 1: the bot rides the slot this tick (the score frozen, no contact)
    int frozen[kSlots];                 // the score at the spell's start
    int autoFrom[kSlots];               // the race tick the spell began (-1: none)
    int botTicks[kSlots];               // ticks ridden by the bot in all
    int spells[kSlots];                 // AUTO spells begun
    int finished[kSlots];               // raceFinish seen: 1 finished, 2 did not finish (the clock ran out)
    int score[kSlots];                  // the final score (0 for a did-not-finish)
    int endedAuto[kSlots];              // 1: finished or timed out under the bot (never came back): AUTO
    int outcome;                        // kOutcomeNone until both are done
    int winner;                         // the winning slot (-1: a draw)
    int discarded[kSlots];              // points the bot's riding made while frozen, put back (diagnostics)
} __attribute__((aligned(4096)));       // (one page: sizeof is 4096)
Sim sSim;

const char* EventName(int event)
{
    return event == kGAMEEVENT_SLOPESTYLE ? "slopestyle" : event == kGAMEEVENT_BIGAIR ? "bigair"
           : event == kGAMEEVENT_SUPERPIPE ? "superpipe" : "other";
}

/** The game's AI, or null outside a game. */
cAI* Ai()
{
    return SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
}

/** The slot (0 or 1) whose rider is rider index @p rider, or -1. */
int SlotOfRider(const cAI* ai, int rider)
{
    for (int k = 0; ai && k < kSlots && k < ai->NumberOfPlayersAllocated; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mAIIndex == rider)
            return k;
    }
    return -1;
}

/** Slot @p k's rider's metrics (null before the race's riders exist). */
cRiderMetrix* Metrix(const cAI* ai, int k)
{
    if (!ai || k >= ai->NumberOfPlayersAllocated || !ai->Players[k])
        return 0;
    const cRider* r = ai->Players[k];
    return r->mMetrix;
}

/** Slot @p slot's AUTO flag at race tick @p tick: the net session's, else a test spell's, else 0. */
int AutoAt(int slot, int tick)
{
    const AutoIn& a = sCfg.in[slot][tick & (kRing - 1)];
    if (a.tick == tick)
        return a.on;
    for (int i = 0; i < sCfg.spells; i++)
        if (sCfg.spell[i][0] == slot && tick >= sCfg.spell[i][1] && (sCfg.spell[i][2] < 0 || tick < sCfg.spell[i][2]))
            return 1;
    return 0;
}

/** A frozen score held: each AUTO slot's points put back to the value at its spell's start. */
void HoldFrozen(const cAI* ai)
{
    for (int k = 0; k < kSlots; k++) {
        cRiderMetrix* m = sSim.autoNow[k] ? Metrix(ai, k) : 0;
        if (!m)
            continue;
        sSim.discarded[k] += m->Totals.TotalPoints - sSim.frozen[k];
        m->Totals.TotalPoints = sSim.frozen[k];
    }
}

/** The name the results and the log give slot @p k: its player's name, else P<k + 1>. */
void SlotName(int k, char* buf, int size)
{
    if (k < 0 || !PcRaceSlotName(k, buf, size) || !buf[0])
        snprintf(buf, (size_t)size, "P%d", k + 1);
}

/**
 * The verification lines (first simulations only): the shared clock, each checkpoint count, contacts between the
 * riders and the knock-downs that follow, each rider's finish. Diagnostics; nothing here changes the race.
 */
void LogTick(const cAI* ai, int tick)
{
    cGameModeMan* gm = SSXApp->GameModeMan;
    if (!gm || tick <= sCfg.loggedTick)
        return;
    const int first = sCfg.loggedTick < 0;
    sCfg.loggedTick = tick;
    const cGMMPSlopeHandler* h = gm->iCurrModeHandler == kMPSlopeHandler
                                     ? (const cGMMPSlopeHandler*)cGameModeMan_aHandler[kMPSlopeHandler] : 0;
    if (first) {
        HostLog("showoff", "race tick %d (AI %d): the shared clock %u s, handler %d%s", tick, ai->AITick,
                gm->uiTimeLimit / 60, gm->iCurrModeHandler, h ? " (the game's two-player trick rules)" : "");
    }
    for (int k = 0; h && k < kSlots; k++) {
        if (h->LastCheckpointHit[k] == sCfg.lastHits[k] && !first)
            continue;
        if (!first) {
            const char* why = " (the first there: its bonus)";
            if (gm->uiTimeLimit == sCfg.lastLimit)
                why = h->LastCheckpointHit[1 - k] < h->LastCheckpointHit[k] ? " (no bonus: the clock had run out)"
                      : k ? " (no bonus: P1 was there first)"
                          : " (no bonus: P2 was there first)";
            HostLog("showoff", "race tick %d (AI %d): P%d's checkpoint %d (P%d's count %d): the clock %u -> %u s%s",
                    tick, ai->AITick, k + 1, h->LastCheckpointHit[k], 2 - k, h->LastCheckpointHit[1 - k],
                    sCfg.lastLimit / 60, gm->uiTimeLimit / 60, why);
        }
        sCfg.lastHits[k] = h->LastCheckpointHit[k];
    }
    if (gm->uiTimeLimit != sCfg.lastLimit && !first && !(h && (h->LastCheckpointHit[0] || h->LastCheckpointHit[1])))
        HostLog("showoff", "race tick %d: the clock %u -> %u s", tick, sCfg.lastLimit / 60, gm->uiTimeLimit / 60);
    sCfg.lastLimit = gm->uiTimeLimit;
    cRider* a = ai->NumberOfPlayersAllocated > 1 ? (cRider*)ai->Players[0] : 0;
    cRider* b = a ? (cRider*)ai->Players[1] : 0;
    if (a && b) {
        const sRiderPair& ab = a->mRelations[b->mAIIndex];     // P2's record in P1's table, and P1's in P2's
        const sRiderPair& ba = b->mRelations[a->mAIIndex];
        const int now[3] = {ab.CollideTick, ba.PunchTick, ab.PunchTick};    // (a shove marks the victim's record)
        const int bump = now[0] != sCfg.seen[0], shove1 = now[1] != sCfg.seen[1], shove2 = now[2] != sCfg.seen[2];
        if (!first && (bump || shove1 || shove2)) {
            HostLog("showoff", "race tick %d (AI %d): contact P1-P2 (%s)", tick, ai->AITick,
                    shove1 ? "P1 shoves P2" : shove2 ? "P2 shoves P1" : "a bump");
            sCfg.lastContact = ai->AITick;
        }
        memcpy(sCfg.seen, now, sizeof now);
        cRider* rs[kSlots] = {a, b};
        for (int k = 0; k < kSlots; k++) {
            int ms = rs[k]->getMotionState();
            if (ms == MS_Wipeout && sCfg.lastMotion[k] != MS_Wipeout)
                HostLog("showoff", "race tick %d (AI %d): P%d wipes out%s", tick, ai->AITick, k + 1,
                        sCfg.lastContact >= 0 && ai->AITick - sCfg.lastContact <= 10 ? " (knocked down: a contact "
                        "within 10 ticks)" : "");
            sCfg.lastMotion[k] = ms;
        }
    }
}

/**
 * The outcome from the game's tables (cGameModeMan::uiFinalScores, bDidNotFinish: the hooks' values); with @p rank
 * (the event's end, in the simulation) the places follow it.
 */
void Decide(const cAI* ai, int rank)
{
    int r[kSlots], fin[kSlots];
    unsigned int sc[kSlots];
    for (int k = 0; k < kSlots; k++) {
        const cRider* p = ai->Players[k];
        r[k] = p->mAIIndex;
        fin[k] = !cGameModeMan::bDidNotFinish[r[k]];
        sc[k] = fin[k] ? cGameModeMan::uiFinalScores[r[k]] : 0u;
        int total, any;
        if (PcNetMatchSlotTotal(k, &total, &any)) {             // round OL1a: a match over heats: its totals
            fin[k] = any;
            sc[k] = (unsigned int)total;
        }
        sSim.score[k] = (int)sc[k];
    }
    if (!fin[0] && !fin[1])
        sSim.winner = -1;                                       // both ran out of time: a draw (the shared clock)
    else if (fin[0] != fin[1])
        sSim.winner = fin[0] ? 0 : 1;                           // a finisher beats a did-not-finish
    else
        sSim.winner = sc[0] == sc[1] ? -1 : sc[0] > sc[1] ? 0 : 1;
    sSim.outcome = sSim.winner < 0 ? kOutcomeDraw : kOutcomeWin;
    if (!rank)
        return;
    const int first = sSim.winner < 0 ? 0 : sSim.winner;
    cGameModeMan_iRanking[r[first]] = 0;
    cGameModeMan_iRanking[r[1 - first]] = 1;
    cGameModeMan_iCharRank[0] = r[first];
    cGameModeMan_iCharRank[1] = r[1 - first];
}

} // namespace

// ---- the descriptor ---------------------------------------------------------------------------------------------

extern "C" int PcNetFormatParse(const char* value, int* format)
{
    char word[16];
    if (sscanf(value, "%15s", word) != 1)
        return 0;
    *format = !strcmp(word, "showoff") ? kPcRaceFormatShowoff : !strcmp(word, "jam") ? kPcRaceFormatJam
              : !strcmp(word, "none") ? kPcRaceFormatNone : -1;
    return *format >= 0;
}

extern "C" const char* PcNetFormatName(int format)
{
    return format == kPcRaceFormatShowoff ? "showoff" : format == kPcRaceFormatJam ? "jam" : "none";
}

extern "C" int PcNetFormatCheck(const PcRaceDesc* d, char* err, int errSize)
{
    char dummy[8];
    if (!err) {
        err = dummy;
        errSize = sizeof dummy;
    }
    if (d->format == kPcRaceFormatJam) {
        snprintf(err, (size_t)errSize, "format jam is not available yet (online Jam comes with round OM1b)");
        return 0;
    }
    if (d->format != kPcRaceFormatShowoff)
        return 1;
    // the trick events: (mode, event, first location); three locations each (eBELocationID)
    static const int kEvents[3][3] = {{kGAMEMODE_SLOPESTYLE, kGAMEEVENT_SLOPESTYLE, 5}, {2, kGAMEEVENT_BIGAIR, 8},
                                      {kGAMEMODE_HALFPIPE, kGAMEEVENT_SUPERPIPE, 11}};
    int e = 0;
    while (e < 3 && !(d->gameMode == kEvents[e][0] && d->gameEvent == kEvents[e][1]))
        e++;
    if (d->gamePath != 2 || e == 3) {
        snprintf(err, (size_t)errSize, "format showoff is a trick event on path 2: Slopestyle (mode 1, event 1), Big "
                 "Air (mode 2, event 3) or Super Pipe (mode 3, event 2), not path %d, mode %d, event %d", d->gamePath,
                 d->gameMode, d->gameEvent);
        return 0;
    }
    if (d->location != 22 && (d->location < kEvents[e][2] || d->location > kEvents[e][2] + 2)) {
        snprintf(err, (size_t)errSize, "format showoff: location %d is not a %s course (%d-%d, or 22: an imported "
                 "track)", d->location, EventName(d->gameEvent), kEvents[e][2], kEvents[e][2] + 2);
        return 0;
    }
    if (d->humans != 2 || d->ai || d->mission || d->riders != 2 || d->fr.on) {
        snprintf(err, (size_t)errSize, "format showoff is a 1v1: exactly 2 humans and no AI (humans %d, ai %d, "
                 "mission %d, riders %d%s)", d->humans, d->ai, d->mission, d->riders, d->fr.on ? ", freeride 1" : "");
        return 0;
    }
    return 1;
}

extern "C" void PcNetFormatLoad(const PcRaceDesc* d)
{
    memset(&sSim, 0, sizeof sSim);
    sCfg.format = d->format;
    sCfg.event = d->gameEvent;
    sCfg.location = d->location;
    for (int k = 0; k < kSlots; k++) {
        for (int t = 0; t < kRing; t++)
            sCfg.in[k][t].tick = -1;
        sSim.autoFrom[k] = -1;
        sCfg.lastHits[k] = 0;
        sCfg.lastMotion[k] = -1;
    }
    sCfg.loggedTick = -1;
    sCfg.lastLimit = 0;
    sCfg.lastContact = -1;
    memset(sCfg.seen, 0, sizeof sCfg.seen);
    sCfg.spells = 0;
    sSim.winner = -1;
    if (d->format != kPcRaceFormatShowoff)
        return;
    sSim.on = 1;
    for (const char* p = getenv("SSX3_SHOWOFF_AUTO"); p && *p && sCfg.spells < kSpellsMax;) {
        int* e = sCfg.spell[sCfg.spells];
        int used = 0;
        if (sscanf(p, "%d:%d:%d%n", &e[0], &e[1], &e[2], &used) != 3 || used <= 0 || e[0] < 0 || e[0] >= kSlots)
            break;
        sCfg.spells++;
        p += used;
        p += *p == ',';
    }
    HostLog("showoff", "Showoff (the 1v1): %s at location %d, two humans, contact on; the game's two-player rules%s",
            EventName(d->gameEvent), d->location, sCfg.spells ? "; test AUTO spells (SSX3_SHOWOFF_AUTO)" : "");
}

extern "C" int PcNetFormatShowoff(void)
{
    return sCfg.format == kPcRaceFormatShowoff && sSim.on && PcRaceActive();
}

extern "C" int PcNetFormatAutoMatters(void)
{
    return PcNetFormatShowoff();
}

extern "C" void PcNetFormatSetAuto(int slot, int tick, int on)
{
    if (sCfg.format != kPcRaceFormatShowoff || slot < 0 || slot >= kSlots || tick < 0)
        return;
    AutoIn& a = sCfg.in[slot][tick & (kRing - 1)];
    a.tick = tick;
    a.on = on != 0;
}

// ---- the simulation ---------------------------------------------------------------------------------------------

extern "C" void PcNetFormatTickBegin(struct cGame* game)
{
    if (!PcNetFormatShowoff() || !game || !game->AI)
        return;
    const cAI* ai = game->AI;
    const int tick = PcRaceTick(), resim = PcRollbackResimulating();
    for (int k = 0; k < kSlots; k++) {
        cRiderMetrix* m = Metrix(ai, k);
        if (!m)
            continue;
        const int on = AutoAt(k, tick);
        if (on && !sSim.autoNow[k]) {
            sSim.autoNow[k] = 1;
            sSim.frozen[k] = m->Totals.TotalPoints;
            sSim.autoFrom[k] = tick;
            sSim.spells[k]++;
            HostLog("showoff", "race tick %d: P%d on AUTO: the score frozen at %d, no contact%s", tick, k + 1,
                    sSim.frozen[k], resim ? " (re-simulated)" : "");
        } else if (!on && sSim.autoNow[k]) {
            sSim.autoNow[k] = 0;
            HostLog("showoff", "race tick %d: P%d back from AUTO (the bot rode %d ticks; %d points of its riding "
                    "discarded): the score unfrozen at %d, contact back%s", tick, k + 1, tick - sSim.autoFrom[k],
                    sSim.discarded[k], sSim.frozen[k], resim ? " (re-simulated)" : "");
        }
        sSim.botTicks[k] += sSim.autoNow[k];
    }
    HoldFrozen(ai);
}

extern "C" void PcNetFormatTickEnd(struct cGame* game)
{
    if (!PcNetFormatShowoff() || !game || !game->AI)
        return;
    HoldFrozen(game->AI);
    if (!PcRollbackResimulating() && PcRaceTick() >= 0)
        LogTick(game->AI, PcRaceTick());
}

extern "C" void PcNetFormatRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sCfg.format == kPcRaceFormatShowoff ? *lo + (unsigned int)sizeof sSim : *lo;   // none outside a Showoff
}

extern "C" void PcNetFormatHeatRestart(int heat, int base)
{
    if (!PcNetFormatShowoff())
        return;
    for (int k = 0; k < kSlots; k++) {
        if (sSim.autoNow[k]) {
            sSim.frozen[k] = 0;         // the new heat's score starts at 0: held there while the bot rides
            sSim.autoFrom[k] = base;
        }
        sSim.finished[k] = 0;
        sSim.score[k] = 0;
        sSim.endedAuto[k] = 0;
    }
    sSim.outcome = kOutcomeNone;
    sSim.winner = -1;
    sCfg.loggedTick = base - 1;
    sCfg.lastHits[0] = sCfg.lastHits[1] = 0;
    HostLog("showoff", "heat %d from race tick %d: P1 %s, P2 %s", heat, base, sSim.autoNow[0] ? "on AUTO (frozen at 0)"
            : "playing", sSim.autoNow[1] ? "on AUTO (frozen at 0)" : "playing");
}

extern "C" int PcNetFormatSlotAuto(int slot)
{
    return PcNetFormatShowoff() && slot >= 0 && slot < kSlots && sSim.autoNow[slot];
}

/**
 * net_trick_finish (cGMMPSlopeHandler::raceFinish, a rider's finish or time-out, before its score is stored): in a
 * Showoff a rider under the bot (never came back) finishes with its frozen score, whatever the bot did (it scores
 * nothing, and its time-out is no did-not-finish).
 * @param rider  the rider index
 * @param points the score the game stores (in: the rider's points)
 * @param dnf    the game's did-not-finish (the clock ran out)
 * @return 1 when the rider finishes after all (on AUTO: *points is the frozen score), 0 for the game's verdict
 */
extern "C" int PcHook_net_trick_finish(int rider, int* points, int dnf)
{
    cAI* ai = Ai();
    if (!PcNetFormatShowoff() || !ai)
        return 0;
    const int k = SlotOfRider(ai, rider);
    if (k < 0)
        return 0;
    int done = 0;
    if (sSim.autoNow[k]) {
        sSim.endedAuto[k] = 1;
        *points = sSim.frozen[k];
        done = dnf != 0;
        dnf = 0;
    }
    sSim.finished[k] = dnf ? 2 : 1;
    if (!PcRollbackResimulating())
        HostLog("showoff", "race tick %d: P%d %s, score %d%s (%d points of the bot's riding discarded)", PcRaceTick(),
                k + 1, dnf ? "did not finish (the clock ran out)" : "finished", dnf ? 0 : *points,
                sSim.endedAuto[k] ? " (AUTO: the frozen score; the bot rode it in)" : "", sSim.discarded[k]);
    return done;
}

/**
 * net_trick_ranked (cGMMPSlopeHandler::raceFinish, the event over, after the game's sortScores(2)): a Showoff's
 * result (the file's rules) and the places that follow it.
 * @param rider the rider whose finish ended the event
 */
extern "C" void PcHook_net_trick_ranked(int rider)
{
    (void)rider;
    cAI* ai = Ai();
    if (!PcNetFormatShowoff() || !ai || ai->NumberOfPlayersAllocated < kSlots)
        return;
    Decide(ai, 1);
    if (!PcRollbackResimulating()) {
        char name[16];
        SlotName(sSim.winner, name, sizeof name);
        HostLog("showoff", "race tick %d: the result: %s (P1 %d%s, P2 %d%s)", PcRaceTick(),
                sSim.winner < 0 ? "a draw" : name, sSim.score[0], sSim.finished[0] == 2 ? " DNF" : "", sSim.score[1],
                sSim.finished[1] == 2 ? " DNF" : "");
    }
}

/**
 * net_contact_off (cRider::checkOpponentCollisions, each pair of riders each tick): no contact between @p a and @p b
 * (no push apart, no momentum, no shove): in a Showoff while either rides under the bot (D6: the bot is ghosted).
 * @return 1 to skip the pair
 */
extern "C" int PcHook_net_contact_off(struct cRider* a, struct cRider* b)
{
    if (PcNetMatchContactOff())
        return 1;                       // round OL1a: `contact 0`: every pair ghosted, in races and trick events
    if (!sSim.on || !PcNetFormatShowoff())
        return 0;
    const cAI* ai = Ai();
    const cRider* ra = a;
    const cRider* rb = b;
    const int ka = SlotOfRider(ai, ra->mAIIndex), kb = SlotOfRider(ai, rb->mAIIndex);
    return (ka >= 0 && sSim.autoNow[ka]) || (kb >= 0 && sSim.autoNow[kb]);
}

// ---- the results ------------------------------------------------------------------------------------------------

extern "C" void PcNetFormatLogResults(const struct cGame* game, int race)
{
    if (!PcNetFormatShowoff() || !game || !game->AI)
        return;
    if (sSim.outcome == kOutcomeNone && game->AI->NumberOfPlayersAllocated >= kSlots)
        Decide(game->AI, 0);                                    // (the results without the game's end: a left race)
    char line[400];
    int n = 0;
    for (int k = 0; k < kSlots && n < (int)sizeof line - 100; k++)
        n += snprintf(line + n, sizeof line - (size_t)n, "; %d: score %d, dnf %d, auto %d, bot_ticks %d, spells %d, "
                      "discarded %d", k, sSim.score[k], sSim.finished[k] == 2, sSim.endedAuto[k], sSim.botTicks[k],
                      sSim.spells[k], sSim.discarded[k]);
    HostLog("race", "race %d format showoff: event %s, location %d, outcome %s, winner %d%s", race,
            EventName(sCfg.event), sCfg.location, sSim.outcome == kOutcomeDraw ? "draw" : "win", sSim.winner, line);
}

extern "C" int PcNetFormatResultsScreen(struct cUIState* state)
{
    cAI* ai = Ai();
    if (!PcNetFormatShowoff() || !ai || !state || ai->NumberOfPlayersAllocated < kSlots)
        return 0;
    if (sSim.outcome == kOutcomeNone)
        Decide(ai, 0);
    char* const icon[3] = {str_gold, str_silver, str_bronze};
    for (int m = 0; m < 3; m++)
        cUIState_hideObjSafe(state, icon[m]);
    char shown[40] = "";
    int n = 0;
    for (int k = 0; k < kSlots; k++) {
        const cRider* r = ai->Players[k];
        const int place = cGameModeMan_iRanking[r->mAIIndex];
        if (place < 0 || place > 2 || cGameModeMan::bDidNotFinish[r->mAIIndex])
            continue;                                           // a did-not-finish gets no medal
        cUIState_showObjSafe(state, icon[place]);
        n += snprintf(shown + n, sizeof shown - (size_t)n, "%sP%d %s", n ? ", " : "", k + 1, icon[place]);
        if (n >= (int)sizeof shown)
            n = (int)sizeof shown - 1;
    }
    char text[40], name[16];
    SlotName(sSim.winner, name, sizeof name);
    if (sSim.winner < 0)
        snprintf(text, sizeof text, "Draw");
    else
        snprintf(text, sizeof text, "%s wins", name);
    const cUIState* st = state;
    cUIThing* help = st->mpScreen ? cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(str_helptext_b)) : 0;
    if (help) {
        cUIText* line = (cUIText*)help;
        line->setAsciiString(text);
        help->setVisible(1);
    }
    HostLog("showoff", "results: medals %s; the outcome line \"%s\"%s", n ? shown : "none", text,
            help ? "" : " (no help line on this screen)");
    return 1;
}

extern "C" void PcNetFormatRowName(int rider, char* name, int size)
{
    const int k = PcNetFormatShowoff() ? SlotOfRider(Ai(), rider) : -1;
    const size_t len = strlen(name);
    if (k >= 0 && sSim.endedAuto[k] && len + 5 < (size_t)size)
        memcpy(name + len, " AUTO", 6);
}
