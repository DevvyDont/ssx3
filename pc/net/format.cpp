// pc/net/format.cpp: the online trick events' formats (round OM1a; docs/online/MODES_ONLINE.md sections 6.1 and 9).
//
// The descriptor's "format" line sits beside its event (pc/net/race.cpp). Showoff (the 1v1) is SSX 3's own two-player
// trick event, the 2003 online game's and Multi Play's (game path 2, handler cGMMPSlopeHandler): one shared clock that
// the leader extends at each checkpoint (the first rider to reach it), the pickups and every world object shared, and
// contact between the riders (shoulder checks, shoves, knock-downs) as in races. This file adds what the user's rules
// (MODES_ONLINE 6.1, 6.2: D4, D6, D7) need on top:
//  - The descriptor's rules (PcNetFormatCheck): a trick event on path 2, exactly two humans (round SJ: kLineups), no
//    AI, no free ride.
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
//    a one-line outcome; the race's end logs the result line the hub reads (tools/online/ssx3hub/races.py).
// Jam (round OM1b; MODES_ONLINE section 11) is the 1-6 human trick format (round SJ: a Jam of one is a private
// lobby's solo run; it was 2-6): the same handler (path 2's), the riders ghosts of each other, each with its own
// clock, checkpoints, score and pickups:
//  - Contact is always off (net_contact_off: every pair); the other riders are drawn transparent, fading near the
//    camera (rider_draw -> PcNetFormatGhostAlpha, host/gfx's DrawCharModel; presentation only), the nametags kept.
//  - Each rider's own clock (hooks net_checkpoint, net_rider_clock): a checkpoint adds its seconds to the rider who hit
//    it (unless its own clock had run out), never to the others'; each rider times out on its own: the event's clock
//    (cGameModeMan::uiTimeLimit, unchanged) plus its own checkpoints' seconds (sSim.ext). The HUD's clock and the
//    countdown's beeps are the local rider's (net_hud_clock, net_sound_clock).
//  - The places (net_trick_ranked, after the game's sortScores(2), which ranks riders 0 and 1 only: O1's L1): every
//    rider by score (a did-not-finish scores 0, as the game's rule), a finisher before a did-not-finish on equal
//    scores, then slot order; the top three get their place's medal (D4; none for a did-not-finish).
//  - An imported course's pickups are each rider's own (pc/tracks/race.cpp asks PcNetFormatPickupsPerRider): a rider
//    takes a pickup once, the others still can; the world's other objects stay shared (the user's choice).
//  - A dropped rider: Showoff's freeze (AUTO) for any of the six slots (D6).
// Without a format line, a path-2 trick event with 3-6 riders (O1's L1, L2) gets the game's own rules over the whole
// field: the leader extends the one clock (net_checkpoint: each rider's count here, the handler holds two), and every
// rider is ranked by score. With two riders nothing changes.
// The format's state (each slot's AUTO spell, frozen score and finish, a Jam's clocks and pickups, the checkpoint
// counts) is simulation state: one page in the rollback set while a Showoff, a Jam or a 3-6 rider trick event without
// a format is loaded (PcNetFormatRollRange), none otherwise. Without a format line nothing here acts.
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
#include "path/pathsys.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/gamestate.h"
#include "main/ssxapp.h"
#include "be/beintnewrace.h"
#include "ui/uiscreen.h"
#include "ui/uistate.h"
#include "ui/uitext.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "format.h"
#include "leaver.h"
#include "marathon.h"
#include "match.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"
#include "spectate.h"
#include "jampickups.h"
#include "../ctm/coophud.h"
#include "../ctm/event.h"
#include "../ctm/gear.h"
#include "../ctm/world.h"
#include "../tracks/packs.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern int cGameModeMan_iRanking[];         // main/gamemode: each rider's place (0-based)
extern int cGameModeMan_iCharRank[];        // main/gamemode: the rider at each place
extern cGameModeHandler* cGameModeMan_aHandler[];   // main/gamemode: the handlers by iCurrModeHandler
extern "C" int cAI_isRaceFinished(void* ai) __asm__("isRaceFinished__3cAI");
extern "C" void cUIState_hideObjSafe(void* state, char* name) __asm__("hideObjSafe__8cUIStatePc");
extern "C" void cUIState_showObjSafe(void* state, char* name) __asm__("showObjSafe__8cUIStatePc");
extern "C" cUIThing* cUIScreen_getObjectByHashName(void* self, int hash) __asm__("getObjectByHashName__9cUIScreenUi");
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern char str_gold[];                     // the results' medal icons, one each, by the first three rows
extern char str_silver[];
extern char str_bronze[];
extern char str_helptext_b[];               // the results' help line (the game's two-player "congratulations")
extern char str_timePointspct_d[];          // the results' rows: "timePoints%d", each row's time or score

namespace {

enum {
    kSlots = 6,                 // the riders a format holds (a Jam's six; Showoff's two)
    kShowoffSlots = 2,          // Showoff's riders
    kPickupWords = 8,           // a Jam rider's taken pickups: 256 bits (pc/tracks: kMaxPickups)
    kRing = 256,                // ticks of AUTO flags kept per slot (as pc/net/race.cpp's input timeline)
    kSpellsMax = 8,             // SSX3_SHOWOFF_AUTO's spells
    kMPSlopeHandler = 9,        // cGameModeMan_aHandler[9]: cGMMPSlopeHandler (path 2's trick events)
    kRivalPointHandler = 6,     // cGameModeMan_aHandler[6]: cGMRivalPointHandler (path 2's backcountry Jam; round EV)
    kPointHandler = 7,          // cGameModeMan_aHandler[7]: cGMPointHandler (a Marathon points run; round MR)
    kTrickEvents = 4,           // TrickEvent's events: Slopestyle, Big Air, Super Pipe, the backcountry Jam
    kTrickBackcountry = 3,      // TrickEvent's backcountry Jam (event 5, mode 6 at 14-16; round EV)
};

/**
 * Round SJ: who a descriptor race may hold, per format: the humans (fewest, most) and whether AI riders may fill the
 * other slots (mission riders count as AI). The hub keeps the same rows in the same order (tools/online/ssx3hub/races.py
 * LINEUPS; its self-test reads this table and compares the two) and refuses a lobby's start that this table would
 * refuse, so a race server never starts for a line-up it rejects. Format none is a Race, Free Ride or a Marathon run;
 * Free Ride and a Marathon run are humans only by their own checks (pc/net/race.cpp, pc/net/marathon.cpp).
 */
struct Lineup {
    int format;                 // PcRaceFormat
    int fewest, most;           // the humans
    int ai;                     // 1: AI riders may fill the other slots
};
const Lineup kLineups[] = {
    //  format                fewest  most  ai
    {kPcRaceFormatNone,       1,      6,    1},     // a Race (AI riders or none), Free Ride, a Marathon run
    {kPcRaceFormatJam,        1,      6,    0},     // ghosts, each rider's own clock: a Jam of one is a solo run
    {kPcRaceFormatShowoff,    2,      2,    0},     // the 1v1
};

/**
 * Round SJ: descriptor @p d's line-up against its format's kLineups row ("format jam takes 1-6 humans and no AI (...)"
 * into @p err when refused). @return 1 when the row takes it (or the format has no row), 0 when refused
 */
int LineupCheck(const PcRaceDesc* d, char* err, int errSize)
{
    const Lineup* row = 0;
    for (const Lineup& l : kLineups)
        if (l.format == d->format)
            row = &l;
    if (!row || (d->humans >= row->fewest && d->humans <= row->most
                 && (row->ai || (!d->ai && !d->mission && !d->fr.on))))
        return 1;
    char humans[16];
    if (row->fewest == row->most)
        snprintf(humans, sizeof humans, "exactly %d", row->fewest);
    else
        snprintf(humans, sizeof humans, "%d-%d", row->fewest, row->most);
    snprintf(err, (size_t)errSize, "format %s takes %s humans%s (humans %d, ai %d, mission %d, riders %d%s)",
             PcNetFormatName(d->format), humans, row->ai ? "" : " and no AI", d->humans, d->ai, d->mission, d->riders,
             d->fr.on ? ", freeride 1" : "");
    return 0;
}
const float kGateSpacing = 250.0f;     // round EV: the backcountry's gate for 3-6 riders, between neighbours (cm)
enum {
    kOutcomeNone = 0,
    kOutcomeWin = 1,
    kOutcomeDraw = 2,
};

/** One slot's AUTO flag at one tick (the net session's, -1 tick: none). */
struct AutoIn {
    int tick;
    int on;
};

/**
 * Round BC1: where riders 2-5 of an imported backcountry course stand beside its two 1v1 spots (PcNetPackRowSpawn).
 * SSX 3's backcountry gate has room for a row 250 cm apart; these starts have not (measured: the ground under each
 * place). SSX Tricky's Untracked starts in an aircraft's hold 8 m wide (its freestyle world on the slope under it,
 * which falls away at the row's left end): one row, 120 cm apart, about as the race courses' own lanes stand (127-140).
 * SSX (2000)'s starts in a hold 5 m wide at its opening: two rows of three, 107 cm apart, the second 5 m behind the
 * first, past the first row's cameras (its own lanes 2-5 hang outside the hold, two of them facing back).
 */
struct PackRow {
    const char* engine;
    struct {
        float right, back;      // cm from the middle of the two spots: toward the odd one, and against the start
    } place[kSlots - kShowoffSlots];
};
const PackRow kPackRows[] = {
    {"TRK_UNTRACK", {{-176.5f, 0.0f}, {176.5f, 0.0f}, {-296.5f, 0.0f}, {296.5f, 0.0f}}},
    {"OG_UNTRACK", {{0.0f, 0.0f}, {-107.0f, 500.0f}, {107.0f, 500.0f}, {0.0f, 500.0f}}},
};

/** kPackRows' row of imported course @p engine, or 0. */
const PackRow* PackRowOf(const char* engine)
{
    for (const PackRow& r : kPackRows)
        if (!strcmp(r.engine, engine))
            return &r;
    return 0;
}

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
    int slots;                          // the format's riders (the descriptor's humans)
    int wide;                           // a path-2 trick event with 3-6 riders and no format (L1, L2)
    float ghostAlpha;                   // a Jam's ghosts: the opacity far from the camera (SSX3_JAM_GHOST
    float ghostNear, ghostFar;          // "alpha,near,far"; the fade: ghostAlpha / 4 at ghostNear cm and closer)
    int ghost;                          // rider_draw: 1 while a ghost's model is drawn
    float ghostPos[3];                  // ... and its position
    int ghostLogged;                    // the first ghost's alpha logged
    int gate;                           // round EV: a backcountry event with contact and 3-6 riders: riders 2-5
                                        // across the gate beside the game's two spots (PcNetGateSpawn)
    tPathStartpoint gateSpot[kSlots];   // ... their start points (the game's, moved across the slope)
    int gateLogged;                     // ... logged once a race: a bit per rider
    const struct PackRow* row;          // round BC1: 3-6 riders on an imported backcountry course: riders 2-5's
                                        // places beside its two spots (PcNetPackRowSpawn), else 0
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
    short hits[kSlots];                 // a Jam's (each rider's) or a 3-6 rider event's checkpoint counts
    int ext[kSlots];                    // a Jam rider's own clock: seconds its checkpoints added
    int place[kSlots];                  // a Jam's places (0-based) at the event's end
    unsigned int taken[kSlots][kPickupWords];   // a Jam rider's taken pickups (an imported course's)
    int clockHeat;                      // an imported course: the heat whose clock the track's data set
    PcJamPickups jp;                    // round JP: a Jam's own pickups on SSX 3's courses (pc/net/jampickups.cpp)
} __attribute__((aligned(4096)));       // (one page: sizeof is 4096)
Sim sSim;
typedef char SimIsOnePage[sizeof(Sim) == 4096 ? 1 : -1];   // round JP: the pickups fit the page

const char* EventName(int event)
{
    return event == kGAMEEVENT_SLOPESTYLE ? "slopestyle" : event == kGAMEEVENT_BIGAIR ? "bigair"
           : event == kGAMEEVENT_SUPERPIPE ? "superpipe" : event == kGAMEEVENT_RIVALPOINTS ? "backcountry"
           : event >= kGAMEEVENT_TIME_PEAK1 && event <= kGAMEEVENT_POINTS_PEAK3 ? "marathon" : "other";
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
    for (int k = 0; k < sCfg.slots && k < kSlots; k++) {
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
    for (int k = 0; h && k < kShowoffSlots; k++) {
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
        cRider* rs[kShowoffSlots] = {a, b};
        for (int k = 0; k < kShowoffSlots; k++) {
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
    int r[kShowoffSlots], fin[kShowoffSlots];
    unsigned int sc[kShowoffSlots];
    for (int k = 0; k < kShowoffSlots; k++) {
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

/** A Jam's places (or a 3-6 rider event's): every rider ranked (Rank's rule) into the game's tables. */
void RankAll(const cAI* ai)
{
    const int n = ai->NumberOfPlayersAllocated < kSlots ? ai->NumberOfPlayersAllocated : kSlots;
    int order[kSlots], sc[kSlots], fin[kSlots], r[kSlots];
    for (int k = 0; k < n; k++) {
        const cRider* p = ai->Players[k];
        r[k] = p->mAIIndex;
        fin[k] = !cGameModeMan::bDidNotFinish[r[k]];
        sc[k] = fin[k] ? (int)cGameModeMan::uiFinalScores[r[k]] : 0;
        int total, any;
        if (PcNetMatchSlotTotal(k, &total, &any)) {             // round OL1a: a match over heats: its totals
            fin[k] = any;
            sc[k] = total;
        }
        sSim.score[k] = sc[k];
        order[k] = k;
    }
    // the best score first; on equal scores a finisher before a did-not-finish, then slot order (a stable insertion
    // sort: the same places on every host)
    for (int i = 1; i < n; i++) {
        const int k = order[i];
        int j = i;
        while (j > 0 && (sc[order[j - 1]] < sc[k] || (sc[order[j - 1]] == sc[k] && fin[order[j - 1]] < fin[k]))) {
            order[j] = order[j - 1];
            j--;
        }
        order[j] = k;
    }
    for (int i = 0; i < n; i++) {
        sSim.place[order[i]] = i;
        cGameModeMan_iRanking[r[order[i]]] = i;
        cGameModeMan_iCharRank[i] = r[order[i]];
    }
    const int tie = n > 1 && sc[order[0]] == sc[order[1]] && fin[order[0]] == fin[order[1]];
    sSim.winner = tie ? -1 : order[0];
    sSim.outcome = tie ? kOutcomeDraw : kOutcomeWin;
}

extern "C" int PcTracksEventClock(int gameEvent);   // pc/tracks: the event's clock on the imported course (1/100 s)
extern "C" int PcTracksPairLane(int idx);           // pc/tracks: a 1v1's start points on the imported course

/**
 * An imported course (location 22) in a Showoff or a Jam: each heat's clock is the course's own (Tricky's Showoff
 * clock, the track's data: as Track Packs' solo Freestyle, pc/tracks/freestyle.cpp), set at the heat's first simulated
 * tick; the handler's getTimeLimit has no row for location 22 (a few seconds). Simulation state: every machine alike.
 */
void ImportedClock(cGameModeMan* gm, int tick)
{
    if (!gm || cBENewRaceInterface_newRace.iLocationIdx != 22)
        return;
    const int heat = PcNetMatchHeat() > 0 ? PcNetMatchHeat() : 1;
    const int stage = PcNetMatchStage() > 0 ? PcNetMatchStage() : 1;   // round SR1: a restart's heat 1 is set again
    if (sSim.clockHeat == stage)
        return;
    sSim.clockHeat = stage;
    const int cs = PcTracksEventClock(sCfg.event);  // round BC1: a backcountry's or a Big Air's: SSX 3's own
    const unsigned int was = gm->uiTimeLimit;
    gm->uiTimeLimit = (unsigned int)(cs * 60 / 100);
    gm->bIsTimedEvent = cs > 0;
    if (!PcRollbackResimulating())
        HostLog("jam", "an imported course, heat %d: the clock %u s (%s; the handler's %u s) at race tick %d", heat,
                gm->uiTimeLimit / 60, sCfg.event == kGAMEEVENT_SLOPESTYLE ? "the track's own Showoff clock"
                : "the event's own in SSX 3", was / 60, tick);
}

/** True while the loaded descriptor race is a Jam. */
int Jam()
{
    return sCfg.format == kPcRaceFormatJam && sSim.on && PcRaceActive();
}

/** True while the loaded descriptor race is a path-2 trick event of 3-6 riders without a format (O1's L1, L2). */
int Wide()
{
    return sCfg.wide && sSim.on && PcRaceActive();
}

/** True while a Showoff or a Jam is loaded (the AUTO spells, the frozen scores). */
int Formatted()
{
    return (sCfg.format == kPcRaceFormatShowoff || sCfg.format == kPcRaceFormatJam) && sSim.on && PcRaceActive();
}

/**
 * Round VF (fork issue #8): slot @p k's AUTO in the results: away at the event's end, i.e. it finished or timed out
 * under the bot (never came back), or the event ended unfinished with the bot riding it (a left race). A rider who
 * came back (a reconnect or a Rejoin Race) and finished is its own result, whatever the bot rode meanwhile (botTicks).
 */
int AwayAtEnd(int k)
{
    return sSim.endedAuto[k] || (sSim.autoNow[k] && !sSim.finished[k]);
}

/**
 * The trick event's index: 0 Slopestyle, 1 Big Air, 2 Super Pipe, 3 the backcountry Jam (round EV: the game's Rival
 * Points event, Happiness Jam ..., on path 2 cGMRivalPointHandler); kTrickEvents: not a trick event.
 */
int TrickEvent(const PcRaceDesc* d)
{
    static const int kEvents[kTrickEvents][2] = {{kGAMEMODE_SLOPESTYLE, kGAMEEVENT_SLOPESTYLE}, {2, kGAMEEVENT_BIGAIR},
                                                 {kGAMEMODE_HALFPIPE, kGAMEEVENT_SUPERPIPE},
                                                 {kGAMEMODE_PNTSCHALLENGE, kGAMEEVENT_RIVALPOINTS}};
    int e = 0;
    while (e < kTrickEvents && !(d->gameMode == kEvents[e][0] && d->gameEvent == kEvents[e][1]))
        e++;
    return e;
}

/** Trick event @p e's first SSX 3 location (each has three: eBELocationID); the backcountry Jam's are 14-16. */
int TrickFirstLocation(int e)
{
    return e == kTrickBackcountry ? kLOCATION_ABC1 : 5 + 3 * e;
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
    if (d->format != kPcRaceFormatShowoff && d->format != kPcRaceFormatJam)
        return LineupCheck(d, err, errSize);    // round SJ: format none's row (pc/net/race.cpp checks it first)
    const char* name = PcNetFormatName(d->format);
    const int e = TrickEvent(d), first = TrickFirstLocation(e);  // each trick event's three locations
    const int marathon = PcNetMarathonKind(d);      // round MR: a Marathon points run (its own checks: marathon.cpp)
    if (marathon == 1) {
        snprintf(err, (size_t)errSize, "format %s: a Marathon time run (event %d) is a Race, no format", name,
                 d->gameEvent);
        return 0;
    }
    if (marathon == 0 && (d->gamePath != 2 || e == kTrickEvents)) {
        snprintf(err, (size_t)errSize, "format %s is a trick event on path 2: Slopestyle (mode 1, event 1), Big "
                 "Air (mode 2, event 3), Super Pipe (mode 3, event 2) or the backcountry Jam (mode 6, event 5), not "
                 "path %d, mode %d, event %d", name, d->gamePath, d->gameMode, d->gameEvent);
        return 0;
    }
    const int dev = d->location == 0 && getenv("SSX3_DEV_TRACK");  // the dev selector: Snow Jam's event at 22
    if (!marathon && d->location != 22 && !dev && (d->location < first || d->location > first + 2)) {
        snprintf(err, (size_t)errSize, "format %s: location %d is not a %s course (%d-%d, or 22: an imported "
                 "track; 0 with SSX3_DEV_TRACK)", name, d->location, EventName(d->gameEvent), first, first + 2);
        return 0;
    }
    if (!LineupCheck(d, err, errSize))          // round SJ: the line-up, kLineups' row (Jam 1-6, Showoff 2)
        return 0;
    if (d->format == kPcRaceFormatJam && d->match.contact == 1) {
        snprintf(err, (size_t)errSize, "format jam: the riders are ghosts, contact is always off (contact 1)");
        return 0;
    }
    return 1;
}

namespace {

/**
 * Round HL2: the event of SSX 3 location @p location (the game's getLocationDefaultGameEvent), or -1 past 21. Round
 * EV: the backcountry (14-16) runs two more online events, CourseRuns.
 */
int CourseEvent(int location)
{
    if (location < 0 || location > 21)
        return -1;
    return location <= 4 ? kGAMEEVENT_RACE : location <= 7 ? kGAMEEVENT_SLOPESTYLE : location <= 10 ? kGAMEEVENT_BIGAIR
           : location <= 13 ? kGAMEEVENT_SUPERPIPE : kGAMEEVENT_FREERIDE;
}

/**
 * Round EV: whether SSX 3 location @p location runs online event @p event: its own (CourseEvent), and on the
 * backcountry (Happiness, Ruthless, The Throne: 14-16) a Race (the online race's handler on the course the game's
 * backcountry race rides) and the backcountry Jam (the game's Rival Points event, Happiness Jam ...;
 * MODES_ONLINE.md section 16).
 */
int CourseRuns(int location, int event)
{
    if (CourseEvent(location) == event)
        return 1;
    if (event == kGAMEEVENT_FREERIDE && location >= kLOCATION_ARA1 && location <= kLOCATION_EHP3)
        return 1;
    return location >= kLOCATION_ABC1 && location <= kLOCATION_EBC3
           && (event == kGAMEEVENT_RACE || event == kGAMEEVENT_RIVALPOINTS);
}

/** Round HL2: the game mode of the online events (the game's getDefaultGameMode), or -1 for any other event. */
int EventMode(int event)
{
    return event == kGAMEEVENT_RACE ? kGAMEMODE_RACE : event == kGAMEEVENT_SLOPESTYLE ? kGAMEMODE_SLOPESTYLE
           : event == kGAMEEVENT_SUPERPIPE ? kGAMEMODE_HALFPIPE : event == kGAMEEVENT_BIGAIR ? kGAMEMODE_BIGAIR
           : event == kGAMEEVENT_FREERIDE ? kGAMEMODE_FREERIDE
           : event == kGAMEEVENT_RIVALPOINTS ? kGAMEMODE_PNTSCHALLENGE : -1;     // round EV: the backcountry Jam
}

/** Round HL2: the event's name in the refusals. */
const char* CourseEventName(int event)
{
    return event == kGAMEEVENT_RACE ? "Race" : event == kGAMEEVENT_SLOPESTYLE ? "Slopestyle"
           : event == kGAMEEVENT_SUPERPIPE ? "Super Pipe" : event == kGAMEEVENT_BIGAIR ? "Big Air"
           : event == kGAMEEVENT_FREERIDE ? "Free Ride" : event == kGAMEEVENT_RIVALPOINTS ? "Backcountry Jam"
           : "no online event";
}

} // namespace

extern "C" int PcNetCourseCheck(const PcRaceDesc* d, char* err, int errSize)
{
    char dummy[8];
    if (!err) {
        err = dummy;
        errSize = sizeof dummy;
    }
    if (d->gamePath != kGAMEPATH_MULTIPLAYER && !d->fr.on)
        return 1;
    if (EventMode(d->gameEvent) < 0 || EventMode(d->gameEvent) != d->gameMode) {
        snprintf(err, (size_t)errSize, "mode %d, event %d: not one online event's (Race 0 / 0, Slopestyle 1 / 1, Big "
                 "Air 2 / 3, Super Pipe 3 / 2, Free Ride 4 / 12, Backcountry Jam 6 / 5)", d->gameMode, d->gameEvent);
        return 0;
    }
    const int dev = d->location == 0 && getenv("SSX3_DEV_TRACK");  // the dev selector: an imported course at 0
    if (d->location == 22 || dev || CourseRuns(d->location, d->gameEvent))
        return 1;
    if (CourseEvent(d->location) < 0)
        snprintf(err, (size_t)errSize, "location %d is no SSX 3 course: %s (event %d) does not run there",
                 d->location, CourseEventName(d->gameEvent), d->gameEvent);
    else
        snprintf(err, (size_t)errSize, "location %d is %s's course: %s (event %d) does not run there", d->location,
                 CourseEventName(CourseEvent(d->location)), CourseEventName(d->gameEvent), d->gameEvent);
    return 0;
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
    sCfg.slots = d->humans < kSlots ? d->humans : kSlots;
    sCfg.wide = d->format == kPcRaceFormatNone && d->gamePath == 2 && TrickEvent(d) < kTrickEvents
                && d->riders > kShowoffSlots;
    sCfg.ghost = 0;
    sCfg.ghostLogged = 0;
    // round EV: the backcountry's start has the game's two spots (type-1 start points 0 and 1: its 1v1 events);
    // a race or a contact event of 3-6 riders there spreads riders 2-5 across the gate (a Jam's ghosts share them)
    // (round MR: a Marathon run starts there too, at the same two spots)
    sCfg.gate = (d->gamePath == 2 || PcNetMarathonKind(d)) && d->location >= kLOCATION_ABC1
                && d->location <= kLOCATION_EBC3 && d->riders > kShowoffSlots && d->format != kPcRaceFormatJam;
    sCfg.gateLogged = 0;
    sCfg.row = d->track.on && !d->fr.on && d->riders > kShowoffSlots ? PackRowOf(d->track.engine) : 0;   // round BC1
    sCfg.ghostAlpha = 0.45f, sCfg.ghostNear = 300.0f, sCfg.ghostFar = 1200.0f;
    if (const char* g = getenv("SSX3_JAM_GHOST"))           // tests: "alpha,near,far" (cm)
        sscanf(g, "%f,%f,%f", &sCfg.ghostAlpha, &sCfg.ghostNear, &sCfg.ghostFar);
    sSim.winner = -1;
    if (sCfg.wide) {
        sSim.on = 1;
        HostLog("jam", "a %s with %d riders and no format: the game's two-player rules over the whole field (each "
                "rider's checkpoint count, every rider ranked by score)", EventName(d->gameEvent), d->riders);
        return;
    }
    if (d->format != kPcRaceFormatShowoff && d->format != kPcRaceFormatJam)
        return;
    sSim.on = 1;
    for (const char* p = getenv("SSX3_SHOWOFF_AUTO"); p && *p && sCfg.spells < kSpellsMax;) {
        int* e = sCfg.spell[sCfg.spells];
        int used = 0;
        if (sscanf(p, "%d:%d:%d%n", &e[0], &e[1], &e[2], &used) != 3 || used <= 0 || e[0] < 0 || e[0] >= sCfg.slots)
            break;
        sCfg.spells++;
        p += used;
        p += *p == ',';
    }
    if (d->format == kPcRaceFormatJam)
        HostLog("jam", "Jam: %s at location %d, %d humans, ghosts (no contact; drawn at %.2f, fading from %.0f to "
                "%.0f cm), each rider's own clock, checkpoints, score and pickups%s", EventName(d->gameEvent),
                d->location, d->humans, (double)sCfg.ghostAlpha, (double)sCfg.ghostFar, (double)sCfg.ghostNear,
                sCfg.spells ? "; test AUTO spells (SSX3_SHOWOFF_AUTO)" : "");
    else
        HostLog("showoff", "Showoff (the 1v1): %s at location %d, two humans, contact on; the game's two-player "
                "rules%s", EventName(d->gameEvent), d->location, sCfg.spells ? "; test AUTO spells "
                "(SSX3_SHOWOFF_AUTO)" : "");
}

extern "C" int PcNetFormatShowoff(void)
{
    return sCfg.format == kPcRaceFormatShowoff && sSim.on && PcRaceActive();
}

extern "C" int PcNetFormatJam(void)
{
    return Jam();
}

extern "C" int PcNetFormatNoCountdown(void)
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (PcNetMarathonOn())
        return 1;                       // round MR: a Marathon run (game modes 5 and 6) has no countdown either
    return sSim.on && PcRaceActive() && gm && gm->iCurrModeHandler == kRivalPointHandler;
}

extern "C" int PcNetFormatAutoMatters(void)
{
    return Formatted();
}

extern "C" void PcNetFormatSetAuto(int slot, int tick, int on)
{
    if ((sCfg.format != kPcRaceFormatShowoff && sCfg.format != kPcRaceFormatJam) || slot < 0 || slot >= kSlots
        || tick < 0)
        return;
    AutoIn& a = sCfg.in[slot][tick & (kRing - 1)];
    a.tick = tick;
    a.on = on != 0;
}

// ---- the simulation ---------------------------------------------------------------------------------------------

extern "C" void PcNetFormatTickBegin(struct cGame* game)
{
    if (!Formatted() || !game || !game->AI)
        return;
    const cAI* ai = game->AI;
    const int tick = PcRaceTick(), resim = PcRollbackResimulating();
    const char* tag = sCfg.format == kPcRaceFormatJam ? "jam" : "showoff";
    ImportedClock(SSXApp->GameModeMan, tick);   // round OM1b: an imported course's own clock
    for (int k = 0; k < sCfg.slots; k++) {
        cRiderMetrix* m = Metrix(ai, k);
        if (!m)
            continue;
        const int on = AutoAt(k, tick);
        if (on && !sSim.autoNow[k]) {
            sSim.autoNow[k] = 1;
            sSim.frozen[k] = m->Totals.TotalPoints;
            sSim.autoFrom[k] = tick;
            sSim.spells[k]++;
            HostLog(tag, "race tick %d: P%d on AUTO: the score frozen at %d, no contact%s", tick, k + 1,
                    sSim.frozen[k], resim ? " (re-simulated)" : "");
        } else if (!on && sSim.autoNow[k]) {
            sSim.autoNow[k] = 0;
            HostLog(tag, "race tick %d: P%d back from AUTO (the bot rode %d ticks; %d points of its riding "
                    "discarded): the score unfrozen at %d, contact back%s", tick, k + 1, tick - sSim.autoFrom[k],
                    sSim.discarded[k], sSim.frozen[k], resim ? " (re-simulated)" : "");
        }
        sSim.botTicks[k] += sSim.autoNow[k];
    }
    HoldFrozen(ai);
}

extern "C" void PcNetFormatTickEnd(struct cGame* game)
{
    if (!Formatted() || !game || !game->AI)
        return;
    HoldFrozen(game->AI);
    if (PcNetFormatShowoff() && !PcRollbackResimulating() && PcRaceTick() >= 0)
        LogTick(game->AI, PcRaceTick());
}

extern "C" void PcNetFormatRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(size_t)&sSim;
    *hi = sSim.on ? *lo + (unsigned int)sizeof sSim : *lo;  // none outside a Showoff, a Jam or a 3-6 rider event
}

extern "C" void PcNetFormatHeatRestart(int heat, int base)
{
    if (sSim.on) {                      // round OM1b: each heat its own clocks, checkpoints and pickups
        memset(sSim.hits, 0, sizeof sSim.hits);
        memset(sSim.ext, 0, sizeof sSim.ext);
        memset(sSim.taken, 0, sizeof sSim.taken);
        memset(&sSim.jp, 0, sizeof sSim.jp);   // round JP: SSX 3's pickups anew
        for (int k = 0; k < kSlots; k++)
            sSim.place[k] = 0;
    }
    if (!Formatted())
        return;
    if (Jam()) {
        for (int k = 0; k < sCfg.slots; k++) {
            if (sSim.autoNow[k]) {
                sSim.frozen[k] = 0;
                sSim.autoFrom[k] = base;
            }
            sSim.finished[k] = 0;
            sSim.score[k] = 0;
            sSim.endedAuto[k] = 0;
        }
        sSim.outcome = kOutcomeNone;
        sSim.winner = -1;
        HostLog("jam", "heat %d from race tick %d: each rider's clock, checkpoints and pickups anew", heat, base);
        return;
    }
    for (int k = 0; k < kShowoffSlots; k++) {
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

extern "C" int PcNetFormatSlotResult(int slot, int* score, int* place, int* dnf, int* autoRode)
{
    if (!Formatted() || slot < 0 || slot >= kSlots || slot >= sCfg.slots)
        return 0;
    *score = sSim.score[slot];
    *autoRode = AwayAtEnd(slot);        // round VF (fork issue #8): not botTicks > 0 (a rider who came back)
    if (Jam()) {
        *place = sSim.place[slot] + 1;
        *dnf = 0;
        const cGame* game = SSXApp ? SSXApp->Game : 0;
        if (game && game->AI && slot < game->AI->NumberOfPlayersAllocated && game->AI->Players[slot])
            *dnf = cGameModeMan::bDidNotFinish[game->AI->Players[slot]->mAIIndex] != 0;
        return 1;
    }
    *dnf = sSim.finished[slot] == 2;
    *place = sSim.winner < 0 || sSim.winner == slot ? 1 : 2;
    return 1;
}

extern "C" int PcNetFormatSlotAuto(int slot)
{
    return Formatted() && slot >= 0 && slot < kSlots && sSim.autoNow[slot];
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
    if (!Formatted() || !ai)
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
    if (!PcRollbackResimulating() && Jam())
        HostLog("jam", "race tick %d: P%d %s, score %d%s (its clock %d s: %u + %d)", PcRaceTick(), k + 1,
                dnf ? "did not finish (its own clock ran out)" : "finished", dnf ? 0 : *points,
                sSim.endedAuto[k] ? " (AUTO: the frozen score)" : "",
                (int)(SSXApp->GameModeMan->uiTimeLimit / 60) + sSim.ext[k], SSXApp->GameModeMan->uiTimeLimit / 60,
                sSim.ext[k]);
    else if (!PcRollbackResimulating())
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
    if (ai && sSim.on && PcRaceActive() && (Jam() || sCfg.wide)) {
        RankAll(ai);                    // round OM1b: every rider by score (L1: the game ranks riders 0 and 1 only)
        if (!PcRollbackResimulating()) {
            char line[200];
            int n = 0;
            for (int i = 0; i < ai->NumberOfPlayersAllocated && i < kSlots && n < (int)sizeof line - 24; i++)
                n += snprintf(line + n, sizeof line - (size_t)n, "%s%d. P%d %d%s", i ? ", " : "", i + 1,
                              SlotOfRider(ai, cGameModeMan_iCharRank[i]) + 1,
                              cGameModeMan::uiFinalScores[cGameModeMan_iCharRank[i]],
                              cGameModeMan::bDidNotFinish[cGameModeMan_iCharRank[i]] ? " DNF" : "");
            HostLog("jam", "race tick %d: the places (every rider by score): %s", PcRaceTick(), line);
        }
        return;
    }
    if (!PcNetFormatShowoff() || !ai || ai->NumberOfPlayersAllocated < kShowoffSlots)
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
 * net_event_finish (cGameModeMan::raceFinish, right after the event's handler stored rider @p rider's result, before
 * the back end records it): round EV's backcountry Jam, the game's Rival Points event on path 2
 * (cGMRivalPointHandler), gets the trick formats' rules that cGMMPSlopeHandler takes through net_trick_finish and
 * net_trick_ranked: in a Jam or a Showoff a rider on AUTO (never came back) finishes with its frozen score, and once
 * the event is over every rider is ranked (a Jam, or 3-6 riders without a format) or the 1v1 decided (Showoff). The
 * handler's own ranking (sortScores(2)) covers riders 0 and 1 only (O1's L1), and its celebration the better of the
 * two: the rider whose finish ended the event celebrates when it won. Round AF: first, an online Race's places
 * (PcRaceEventFinish: a rider who never crossed the finish line is placed after every rider who did). Round MR: a
 * Marathon run's places (PcNetMarathonEventFinish: by time or points, not the peak's goal).
 * @param rider the rider index
 */
extern "C" void PcHook_net_event_finish(int rider)
{
    PcRaceEventFinish(rider);   // round AF (fork issue #25): a Race's riders who never crossed (pc/net/race.cpp)
    PcNetMarathonEventFinish(rider);    // round MR (fork issue #24): a Marathon run's places (pc/net/marathon.cpp)
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    cAI* ai = Ai();
    // (round MR: a Marathon points run's Jam or Showoff, cGMPointHandler, the same way)
    const bool points = gm && (gm->iCurrModeHandler == kRivalPointHandler
                               || (gm->iCurrModeHandler == kPointHandler && PcNetMarathonOn()));
    if (!gm || !ai || !points || !sSim.on || !PcRaceActive() || rider < 0 || rider >= kSlots)
        return;
    if (Formatted()) {
        int points = (int)cGameModeMan::uiFinalScores[rider];
        const int dnf = cGameModeMan::bDidNotFinish[rider] != 0;
        if (PcHook_net_trick_finish(rider, &points, dnf))
            cGameModeMan::bDidNotFinish[rider] = 0;     // on AUTO: its time-out is no did-not-finish
        cGameModeMan::uiFinalScores[rider] = cGameModeMan::bDidNotFinish[rider] ? 0u : (unsigned int)points;
    }
    if (!cAI_isRaceFinished(ai))
        return;
    PcHook_net_trick_ranked(rider);
    if (ai->Riders[rider])
        ai->Riders[rider]->ShouldCelebrateAtFinish = cGameModeMan_iRanking[rider] == 0;
}

/**
 * net_contact_off (cRider::checkOpponentCollisions, each pair of riders each tick): no contact between @p a and @p b
 * (no push apart, no momentum, no shove): in a Showoff while either rides under the bot (D6: the bot is ghosted).
 * @return 1 to skip the pair
 */
extern "C" int PcHook_net_contact_off(struct cRider* a, struct cRider* b)
{
    if (a && b && (PcCtmWorldRiderParked(a->mAIIndex) || PcCtmWorldRiderParked(b->mAIIndex)))
        return 1;                       // round K12: a parked co-op rider is a ghost (pc/ctm/world.cpp)
    if (PcCtmEventGhosts())
        return 1;                       // round K11b: a co-op Freestyle event's or peak run's riders (pc/ctm/event.cpp)
    if (PcNetMatchContactOff())
        return 1;                       // round OL1a: `contact 0`: every pair ghosted, in races and trick events
    if (Jam())
        return 1;                       // round OM1b: a Jam's riders are ghosts (D7)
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
    if (Jam() && game && game->AI) {
        const cAI* ai = game->AI;
        if (sSim.outcome == kOutcomeNone)
            RankAll(ai);                                        // (the results without the game's end: a left race)
        char line[700];
        int n = 0;
        for (int k = 0; k < sCfg.slots && k < ai->NumberOfPlayersAllocated && n < (int)sizeof line - 110; k++)
            n += snprintf(line + n, sizeof line - (size_t)n, "; %d: score %d, dnf %d, auto %d, bot_ticks %d, "
                          "spells %d, place %d, checkpoints %d, clock_ext %d", k, sSim.score[k],
                          cGameModeMan::bDidNotFinish[ai->Players[k]->mAIIndex] != 0, AwayAtEnd(k),
                          sSim.botTicks[k], sSim.spells[k], sSim.place[k] + 1, sSim.hits[k], sSim.ext[k]);
        HostLog("race", "race %d format jam: event %s, location %d, outcome %s, winner %d%s", race,
                EventName(sCfg.event), sCfg.location, sSim.outcome == kOutcomeDraw ? "draw" : "win", sSim.winner,
                line);
        return;
    }
    if (!PcNetFormatShowoff() || !game || !game->AI)
        return;
    if (sSim.outcome == kOutcomeNone && game->AI->NumberOfPlayersAllocated >= kShowoffSlots)
        Decide(game->AI, 0);                                    // (the results without the game's end: a left race)
    char line[400];
    int n = 0;
    for (int k = 0; k < kShowoffSlots && n < (int)sizeof line - 100; k++)
        n += snprintf(line + n, sizeof line - (size_t)n, "; %d: score %d, dnf %d, auto %d, bot_ticks %d, spells %d, "
                      "discarded %d", k, sSim.score[k], sSim.finished[k] == 2, AwayAtEnd(k), sSim.botTicks[k],
                      sSim.spells[k], sSim.discarded[k]);
    HostLog("race", "race %d format showoff: event %s, location %d, outcome %s, winner %d%s", race,
            EventName(sCfg.event), sCfg.location, sSim.outcome == kOutcomeDraw ? "draw" : "win", sSim.winner, line);
}

extern "C" void PcNetFormatResultsRows(int* count)
{
    if (PcCtmCoopResultsRows(count))
        return;                                     // round K15: a co-op career's rival event (pc/ctm/coophud.cpp)
    const cAI* ai = Ai();
    if (!ai || !(Jam() || Wide() || PcNetMarathonOn()))   // round MR: a Marathon run's too (the game lists 2)
        return;
    const int n = ai->NumberOfPlayersAllocated < kSlots ? ai->NumberOfPlayersAllocated : kSlots;   // the humans
    // round SJ2: a Jam of one lists its rider alone (the game's two-rider screen showed a "PLAYER 2" row with 0). Only
    // a Jam: it has no AI, so its humans are its riders (a Marathon Race of one keeps its AI rows).
    if (n < 1 || n == *count || (n < *count && !Jam()))
        return;
    HostLog("jam", "results: %d rows, every rider (the game lists %d%s)", n, *count,
            n < *count ? ": a Jam of one" : ": a two-rider event's screen");
    *count = n;
}

namespace {

/**
 * Round RS (fork issue #10): in a Jam's or a 3-6 rider event's results, every row whose rider did not finish reads
 * "DNF" (the game marks the rows of its two humans only; a did-not-finish scores 0, so the others read 0). A match's
 * rows read its totals over the heats (PcNetMatchResultsScreen, before): left as they are.
 * @return the rows marked
 */
int MarkDnfRows(const cAI* ai, const cUIState* st)
{
    int marked = 0;
    for (int i = 0; i < ai->NumberOfPlayersAllocated && i < kSlots && st->mpScreen; i++) {
        const int r = cGameModeMan_iCharRank[i];
        const int k = SlotOfRider(ai, r);
        int total, any;
        if (k < 0 || !cGameModeMan::bDidNotFinish[r] || PcNetMatchSlotTotal(k, &total, &any))
            continue;
        char buf[32];
        snprintf(buf, sizeof buf, str_timePointspct_d, i + 1);
        cUIThing* t = cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(buf));
        if (!t)
            continue;
        ((cUIText*)t)->setAsciiString("DNF");
        marked++;
    }
    return marked;
}

} // namespace

extern "C" int PcNetFormatResultsScreen(struct cUIState* state)
{
    cAI* ai = Ai();
    const int jam = Jam(), wide = Wide();
    // round SJ: a Jam of one too (before, its results took the race's rule: a did-not-finish's gold, no DNF row)
    const int fewest = jam ? 1 : kShowoffSlots;
    if (!(PcNetFormatShowoff() || jam || wide) || !ai || !state || ai->NumberOfPlayersAllocated < fewest)
        return 0;
    if (sSim.outcome == kOutcomeNone && (jam || wide))
        RankAll(ai);
    else if (sSim.outcome == kOutcomeNone)
        Decide(ai, 0);
    const int dnfRows = jam || wide ? MarkDnfRows(ai, state) : 0;
    char* const icon[3] = {str_gold, str_silver, str_bronze};
    for (int m = 0; m < 3; m++)
        cUIState_hideObjSafe(state, icon[m]);
    char shown[60] = "";
    int n = 0;
    for (int k = 0; k < sCfg.slots && k < ai->NumberOfPlayersAllocated; k++) {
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
    if (ai->NumberOfPlayersAllocated == 1)      // round SJ: a Jam of one: a solo run, nobody to beat
        snprintf(text, sizeof text, cGameModeMan::bDidNotFinish[ai->Players[0]->mAIIndex] ? "Did not finish"
                                                                                           : "A solo run");
    else if (sSim.winner < 0)
        snprintf(text, sizeof text, jam || wide ? "A tie for first" : "Draw");
    else
        snprintf(text, sizeof text, "%s wins", name);
    const cUIState* st = state;
    cUIThing* help = st->mpScreen ? cUIScreen_getObjectByHashName(st->mpScreen, GetHashValue32(str_helptext_b)) : 0;
    if (help) {
        cUIText* line = (cUIText*)help;
        line->setAsciiString(text);
        help->setVisible(1);
    }
    HostLog(jam || wide ? "jam" : "showoff", "results: medals %s; the outcome line \"%s\"%s; %d DNF rows",
            n ? shown : "none", text, help ? "" : " (no help line on this screen)", dnfRows);
    return 1;
}

extern "C" void PcNetFormatRowName(int rider, char* name, int size)
{
    const int k = Formatted() ? SlotOfRider(Ai(), rider) : -1;
    const size_t len = strlen(name);
    if (k >= 0 && sSim.endedAuto[k] && len + 5 < (size_t)size)
        memcpy(name + len, " AUTO", 6);
}

// ---- Jam: each rider's own clock and checkpoints (round OM1b) --------------------------------------------------

/**
 * net_checkpoint (cGMMPSlopeHandler::riderCheckpointHit, a human's checkpoint; the handler counts two riders: O1's
 * L2). In a Jam the rider's own count rises and the checkpoint's seconds go to its own clock (sSim.ext) unless that
 * clock had already run out (the game's test, against the AI tick); the other riders' clocks never move. In a 3-6
 * rider trick event without a format, the game's rule over the whole field: the rider extends the one clock when its
 * count passes every other rider's. With two riders and no format (or in a Showoff) the game's own code runs.
 * @param player the rider index (cRider::getAIIndex)
 * @param secs   in: the checkpoint's seconds; out (when handled): 1 when the rider took the bonus (its HUD shows it)
 * @return 1 when handled
 */
extern "C" int PcHook_net_checkpoint(int player, int* secs)
{
    cAI* ai = Ai();
    cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    if (!ai || !gm || !sSim.on || !PcRaceActive() || !(Jam() || sCfg.wide))
        return 0;
    const int k = SlotOfRider(ai, player);
    if (k < 0)
        return 0;
    const int slope = gm->iCurrentGameEvent == kGAMEEVENT_SLOPESTYLE;
    const short count = ++sSim.hits[k];
    int took = 1;
    if (Jam()) {
        const unsigned int limit = gm->uiTimeLimit + (unsigned int)sSim.ext[k] * 60u;
        if (slope && limit < (unsigned int)ai->AITick)
            took = 0;                                   // its own clock had run out (the game's test)
        else if (slope)
            sSim.ext[k] += *secs;
        if (!PcRollbackResimulating())
            HostLog("jam", "race tick %d (AI %d): P%d's checkpoint %d: its clock %u -> %u s%s", PcRaceTick(),
                    ai->AITick, k + 1, count, limit / 60, gm->uiTimeLimit / 60 + (unsigned int)sSim.ext[k],
                    took ? "" : " (no bonus: its clock had run out)");
        *secs = took;
        return 1;
    }
    for (int i = 0; i < sCfg.slots && i < kSlots; i++)
        if (i != k && sSim.hits[i] >= count)
            took = 0;                                   // not ahead of the whole field: no bonus
    if (took && slope) {
        if (gm->uiTimeLimit < (unsigned int)ai->AITick)
            took = 0;
        else
            gm->uiTimeLimit += (unsigned int)*secs * 60u;
    }
    if (!PcRollbackResimulating())
        HostLog("jam", "race tick %d (AI %d): P%d's checkpoint %d (no format, %d riders): %s; the clock %u s",
                PcRaceTick(), ai->AITick, k + 1, count, sCfg.slots, took ? "the leader's bonus" : "no bonus",
                gm->uiTimeLimit / 60);
    *secs = took;
    return 1;
}

/**
 * net_rider_clock (cRider::updateFinishTest): a Jam rider's own clock, the event's plus its checkpoints' seconds.
 * Round DR1: in any event with a clock, a rider whose player is gone when the event ends without it has run out of time
 * (pc/net/leaver.cpp).
 */
extern "C" void PcHook_net_rider_clock(struct cRider* rider, int* secs)
{
    if (!rider)
        return;
    const cRider* r = rider;
    const int k = Jam() ? SlotOfRider(Ai(), r->mAIIndex) : -1;
    if (k >= 0)
        *secs += sSim.ext[k];
    const cAI* ai = Ai();
    for (int i = 0; ai && i < ai->NumberOfPlayersAllocated && i < kSlots; i++)
        if (ai->Players[i] == rider && PcNetLeaverOut(i))
            *secs = 0;
}

/** The slot whose view this machine shows: the watched rider's (spectating), else the local slot; -1: none. */
static int ViewSlot()
{
    const int w = PcNetSpectateWatched();
    const int k = w >= 0 ? SlotOfRider(Ai(), w) : PcRaceLocalSlot();
    return k >= 0 && k < kSlots ? k : -1;
}

// ---- round JP: a Jam's own pickups on SSX 3's courses (pc/net/jampickups.cpp) -----------------------------------

extern "C" PcJamPickups* PcNetFormatJamPickups(void)
{
    return Jam() ? &sSim.jp : 0;
}

extern "C" int PcNetFormatJamSlot(int aiIndex)
{
    return Jam() ? SlotOfRider(Ai(), aiIndex) : -1;
}

extern "C" int PcNetFormatJamShownSlot(void)
{
    return Jam() ? ViewSlot() : -1;
}

extern "C" int PcNetFormatJamRider(int slot)
{
    const cAI* ai = Ai();
    if (!Jam() || !ai || slot < 0 || slot >= kSlots || slot >= ai->NumberOfPlayersAllocated || !ai->Players[slot])
        return -1;
    return ai->Players[slot]->mAIIndex;
}

/** net_hud_clock (cOVStateHUD1P::onUpdate, the clock's ticks left): the shown rider's own clock in a Jam. */
extern "C" void PcHook_net_hud_clock(int* ticksLeft)
{
    const int k = Jam() ? ViewSlot() : -1;
    if (k >= 0)
        *ticksLeft += sSim.ext[k] * 60;
}

/** net_sound_clock (cSSXAudio::UpdateTimedEvent, the countdown's seconds left): the local rider's own clock. */
extern "C" void PcHook_net_sound_clock(int* secsLeft)
{
    const int k = Jam() ? ViewSlot() : -1;
    if (k >= 0)
        *secsLeft += sSim.ext[k];
    PcNetFinishClockSound(secsLeft);            // round DR2: a Race's countdown (pc/net/leaver.cpp)
}

// ---- round UX2: the HUD's live standings (MODES_ONLINE.md L5; presentation only) --------------------------------

/** True while the HUD's standings are live: a Showoff, a Jam, or a 3-6 rider trick event without a format. */
static int LiveStandings()
{
    return sSim.on && PcRaceActive() && (Formatted() || sCfg.wide);
}

/**
 * Every rider's live order by score (@p order: slots, best first; @p score: each slot's score so far): the points
 * banked this heat (Totals.TotalPoints; a frozen score under AUTO is what it holds; 0 once the rider's clock ran out,
 * the game's rule), over heats the match's score with this heat's as it stands (PcNetMatchLiveScore). On equal scores
 * a rider still in before one whose clock ran out, then slot order (RankAll's rule, a stable insertion sort).
 * Reads only. @return the riders ranked
 */
static int LiveOrder(const cAI* ai, int* order, int* score)
{
    const int n = ai->NumberOfPlayersAllocated < kSlots ? ai->NumberOfPlayersAllocated : kSlots;
    int in[kSlots];
    for (int k = 0; k < n; k++) {
        const cRider* p = ai->Players[k];
        const cRiderMetrix* m = p ? p->mMetrix : 0;
        in[k] = p && !cGameModeMan::bDidNotFinish[p->mAIIndex];
        const int heat = in[k] && m ? m->Totals.TotalPoints : 0;
        score[k] = p ? PcNetMatchLiveScore(p->mAIIndex, heat) : 0;
        order[k] = k;
    }
    for (int i = 1; i < n; i++) {
        const int k = order[i];
        int j = i;
        while (j > 0) {
            const int a = order[j - 1];
            if (!(score[a] < score[k] || (score[a] == score[k] && in[a] < in[k])))
                break;
            order[j] = a;
            j--;
        }
        order[j] = k;
    }
    return n;
}

/**
 * net_hud_standings (cOVStateHUD1P::onUpdate, after its flags for two riders or more): where the
 * standings are live (LiveStandings) the HUD is the solo trick event's: the standings panel (flag 0x10: three places
 * with their scores, the shown rider's row its name when it holds one) with the riders' live scores, the first three
 * of LiveOrder, in the top-left corner the place on the course (flag 1, "3RD / 3") held. The game shows that panel
 * with one rider only (its places the simulated scores); with two or more it shows the course place there instead,
 * and path 2's uiFinalScores fill only as riders finish (L5). Presentation only: the HUD's own fields are written,
 * no game state.
 * @param flags  the HUD's flags: 0x10 set, 1 cleared
 * @param rider  receives each of the three places' panel id: the shown rider's AI index on its own row (its name),
 *               -1 on another rider's (the place), -2 on a place no rider holds (fewer than three riders: not drawn)
 * @param score  receives the places' scores
 * @return 1 when the panel is live (the caller fills it from @p rider and @p score), 0: the game's own panel
 */
extern "C" int PcHook_net_hud_standings(int* flags, int* rider, int* score)
{
    const cAI* ai = Ai();
    if (PcCtmCoopHudFlags(flags))               // round COSCREEN: a co-op peak run: the solo run's
        return 0;
    if (!ai || !LiveStandings())
        return 0;
    int order[kSlots], sc[kSlots];
    const int n = LiveOrder(ai, order, sc);
    const int shown = ViewSlot();
    for (int i = 0; i < 3; i++) {
        const int k = i < n ? order[i] : -1;
        rider[i] = k < 0 ? -2 : k == shown ? ai->Players[k]->mAIIndex : -1;
        score[i] = k < 0 ? 0 : sc[k];
    }
    *flags = (*flags | 0x10) & ~1;
    return 1;
}

// ---- Jam: the ghosts (presentation only) -----------------------------------------------------------------------

/**
 * rider_draw (cRider::renderBody, around the model's draw): in a Jam, while the race is live (the pre-event to the
 * finish line; the replays draw every rider solid, as the game does), every rider but the shown one is a ghost: its
 * model's records are blended (host/gfx's DrawCharModel asks PcNetFormatGhostAlpha). Nothing here touches the game.
 */
extern "C" void PcHook_rider_draw(struct cRider* rider, int begin)
{
    PcCtmGearDraw(rider, begin);                // round LODGE1: a co-op rider's new clothes (pc/ctm/gear.cpp)
    sCfg.ghost = 0;
    if (!begin || !rider || !Jam() || !SSXApp || !SSXApp->Game)
        return;
    const int state = SSXApp->Game->mCurrentStateID;
    if (state < kGFSM_PreEvent || state > kGFSM_Finishline)
        return;
    const cRider* r = rider;
    const int k = SlotOfRider(Ai(), r->mAIIndex), view = ViewSlot();
    if (k < 0 || view < 0 || k == view)
        return;
    sCfg.ghost = 1;
    sCfg.ghostPos[0] = r->mPosition.x, sCfg.ghostPos[1] = r->mPosition.y, sCfg.ghostPos[2] = r->mPosition.z;
}

/**
 * The opacity of the character part being drawn (host/gfx's DrawCharModel, @p cam the camera's world position): 1
 * for a solid rider; a ghost's sCfg.ghostAlpha from ghostFar cm away, fading linearly to a quarter of it at ghostNear
 * and closer, so a ghost over the camera never hides the view.
 */
extern "C" float PcNetFormatGhostAlpha(const float cam[3])
{
    if (!sCfg.ghost)
        return 1.0f;
    const float dx = sCfg.ghostPos[0] - cam[0], dy = sCfg.ghostPos[1] - cam[1], dz = sCfg.ghostPos[2] - cam[2];
    const float d = __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
    float f = sCfg.ghostFar > sCfg.ghostNear ? (d - sCfg.ghostNear) / (sCfg.ghostFar - sCfg.ghostNear) : 1.0f;
    f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
    const float a = sCfg.ghostAlpha * (0.25f + 0.75f * f);
    if (sCfg.ghostLogged < 8 && (sCfg.ghostLogged++ < 4 || d < sCfg.ghostNear)) {
        HostLog("jam", "ghost at %.0f cm from the camera: opacity %.3f", (double)d, (double)a);
    }
    return a;
}

// ---- Jam: each rider's pickups (an imported course's; pc/tracks/race.cpp) ---------------------------------------

extern "C" int PcNetFormatPickupsPerRider(void)
{
    return Jam();
}

extern "C" int PcNetFormatPickupTaken(int rider, int pickup)
{
    const int k = Jam() ? SlotOfRider(Ai(), rider) : -1;
    if (k < 0 || pickup < 0 || pickup >= kPickupWords * 32)
        return 0;
    return (sSim.taken[k][pickup >> 5] >> (pickup & 31)) & 1;
}

extern "C" void PcNetFormatPickupTake(int rider, int pickup)
{
    const int k = Jam() ? SlotOfRider(Ai(), rider) : -1;
    if (k >= 0 && pickup >= 0 && pickup < kPickupWords * 32)
        sSim.taken[k][pickup >> 5] |= 1u << (pickup & 31);
}

extern "C" int PcNetFormatPickupViewWord(int word)
{
    const int k = Jam() ? ViewSlot() : -1;
    return k >= 0 && word >= 0 && word < kPickupWords ? (int)sSim.taken[k][word] : 0;
}

// ---- Jam: the start (round OM1b) -------------------------------------------------------------------------------

extern "C" void* cPathSys_getStartpoint(void* paths, int type, int index);
extern char gPaths[];

/**
 * freeroam_spawn (cRider::initPath, putAtStartpoint: the rider's start point, pc/net/freeride.cpp dispatches here
 * first): a trick course's gate has two spots (start points of type 1, indices 0 and 1). In a Jam the riders are
 * split evenly across them: riders 0, 2 and 4 at the first, 1, 3 and 5 at the second (ghosts: riders on one spot
 * overlap). Without this, riders 2-5 took the course's other type-1 points or the first one's place.
 * Round DT: a backcountry Jam with the drop-in ("dropin 3", pc/net/dropin.cpp) holds each rider in the air above its
 * own spot, so riders 2-5 there take the gate's row beside the two spots (PcNetGateRow, the backcountry Race's and the
 * contact events' row) rather than overlapping riders 0 and 1 in the air.
 * @return 1 when *start was replaced
 */
extern "C" int PcNetFormatJamSpawn(struct cRider* rider, struct tPathStartpoint** start)
{
    if (!Jam() || !rider || !start)
        return 0;
    const cRider* r = rider;
    const int idx = r->mAIIndex;
    if (idx < kShowoffSlots || idx >= kSlots)
        return 0;                                   // riders 0 and 1: the gate's own two spots already
    if (PcRaceDropInTrick() && PcNetGateRow(idx, &sCfg.gateSpot[idx])) {
        *start = &sCfg.gateSpot[idx];               // round DT: the drop-in's own spot on the gate's row
        return 1;
    }
    void* p = cPathSys_getStartpoint(gPaths, 1, idx & 1);
    if (!p)
        return 0;
    *start = (struct tPathStartpoint*)p;
    return 1;
}

/**
 * Round EV: the backcountry's start for 3-6 riders with contact (a Race at Happiness, Ruthless or The Throne; the
 * backcountry Jam without a format). Its start points have the game's two spots only, the type-1 points 0 and 1 of
 * its 1v1 events (cGMRivalTimeHandler / cGMRivalPointHandler); getStartpoint gives riders 2-5 the list's first entry,
 * stacked on one spot (or a session point beside it). Here riders 2-5 stand on the gate's line beside the two spots,
 * a row of six: rider k beside spot k & 1, outward (away from the other spot), kGateSpacing x (k / 2) across the
 * spot's direction (horizontal), at its height (cRider_putAt drops a rider onto the ground), with the spot's paths. The
 * same for every rider on every machine: the course's data only. Hook freeroam_spawn (pc/net/freeride.cpp) calls it.
 * @return 1 when *start was replaced
 */
extern "C" int PcNetGateSpawn(struct cRider* rider, struct tPathStartpoint** start)
{
    if (!sCfg.gate || !PcRaceActive() || !rider || !start)
        return 0;
    const cRider* r = rider;
    const int idx = r->mAIIndex;
    if (idx < kShowoffSlots || idx >= kSlots)
        return 0;                                   // riders 0 and 1: the game's own two spots
    tPathStartpoint& sp = sCfg.gateSpot[idx];
    if (!PcNetGateRow(idx, &sp))
        return 0;                                   // not two spots: the game's pick
    *start = &sp;
    if (!(sCfg.gateLogged & (1 << idx)) && !PcRollbackResimulating()) {
        sCfg.gateLogged |= 1 << idx;
        HostLog("race", "the backcountry's gate: rider %d beside spot %d, %.0f across (%.0f, %.0f, %.0f)", idx,
                idx & 1, (double)(kGateSpacing * (float)(idx / 2)), (double)sp.Pos.x, (double)sp.Pos.y,
                (double)sp.Pos.z);
    }
    return 1;
}

extern "C" int PcNetGateRow(int idx, struct tPathStartpoint* out)
{
    if (idx < kShowoffSlots || idx >= kSlots || !out)
        return 0;                                   // riders 0 and 1: the game's own two spots
    const tPathStartpoint* own = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, idx & 1);
    const tPathStartpoint* other = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, 1 - (idx & 1));
    if (!own || !other || own == other)
        return 0;                                   // not two spots
    float ax = -own->Dir.y, ay = own->Dir.x;        // across the spot's direction, horizontal
    const float len = ax * ax + ay * ay;
    if (len < 1e-6f)
        return 0;
    const float inv = 1.0f / __builtin_sqrtf(len);
    ax *= inv, ay *= inv;
    if (ax * (own->Pos.x - other->Pos.x) + ay * (own->Pos.y - other->Pos.y) < 0.0f)
        ax = -ax, ay = -ay;                         // outward: away from the other spot
    *out = *own;
    const float off = kGateSpacing * (float)(idx / 2);
    out->Pos.x += ax * off;
    out->Pos.y += ay * off;
    return 1;
}

/**
 * Round BC1: rider @p idx's (2-5) place @p out on an imported backcountry course (kPackRows' @p row): from the middle
 * of the course's two 1v1 spots, along the line across their mean direction and against it, facing that direction; the
 * height and the paths are its own side's spot's (cRider_putAt drops the rider onto the ground).
 * @return 1 when written
 */
static int PackPlace(int idx, const PackRow& row, struct tPathStartpoint* out)
{
    const tPathStartpoint* even = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, PcTracksPairLane(0));
    const tPathStartpoint* odd = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, PcTracksPairLane(1));
    if (!even || !odd || even == odd)
        return 0;
    float dx = even->Dir.x + odd->Dir.x, dy = even->Dir.y + odd->Dir.y;
    const float len = dx * dx + dy * dy;
    if (len < 1e-6f)
        return 0;                                   // the spots face each other
    const float inv = 1.0f / __builtin_sqrtf(len);
    dx *= inv, dy *= inv;
    float rx = dy, ry = -dx;                        // across, toward the odd spot
    if (rx * (odd->Pos.x - even->Pos.x) + ry * (odd->Pos.y - even->Pos.y) < 0.0f)
        rx = -rx, ry = -ry;
    const float right = row.place[idx - kShowoffSlots].right, back = row.place[idx - kShowoffSlots].back;
    *out = right > 0.0f ? *odd : *even;
    out->Pos.x = 0.5f * (even->Pos.x + odd->Pos.x) + rx * right - dx * back;
    out->Pos.y = 0.5f * (even->Pos.y + odd->Pos.y) + ry * right - dy * back;
    out->Dir.x = dx;
    out->Dir.y = dy;
    return 1;
}

extern "C" int PcNetBackcountry(const PcRaceDesc* d)
{
    return (d->location >= kLOCATION_ABC1 && d->location <= kLOCATION_EBC3)
           || (d->track.on && PcPacksCourseKind(d->track.engine) == kPcCourseBackcountry);
}

extern "C" int PcNetPackRowSpawn(struct cRider* rider, struct tPathStartpoint** start)
{
    if (!sCfg.row || !PcRaceActive() || !rider || !start)
        return 0;
    const cRider* r = rider;
    const int idx = r->mAIIndex;
    if (idx < 0 || idx >= kSlots)
        return 0;
    tPathStartpoint& sp = sCfg.gateSpot[idx];
    if (idx < kShowoffSlots) {
        const tPathStartpoint* p = (const tPathStartpoint*)cPathSys_getStartpoint(gPaths, 1, PcTracksPairLane(idx));
        if (!p)
            return 0;
        sp = *p;
    } else if (!PackPlace(idx, *sCfg.row, &sp)) {
        return 0;
    }
    *start = &sp;
    if (!(sCfg.gateLogged & (1 << idx)) && !PcRollbackResimulating()) {
        sCfg.gateLogged |= 1 << idx;
        HostLog("race", "the backcountry's start on an imported course: rider %d at (%.0f, %.0f, %.0f)", idx,
                (double)sp.Pos.x, (double)sp.Pos.y, (double)sp.Pos.z);
    }
    return 1;
}
