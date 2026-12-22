// pc/net/leaver.cpp: an online event doesn't wait for a player who left (round DR1; docs/online/MODES_ONLINE.md 30).
// Host build only.
//
// The server's input bot rides on for a player who drops out, and the game ends an event only when every human's rider
// is home (cAI::isRaceFinished), the bot's too: a bot stuck on the course held everyone for minutes. Now, once a human
// is home, the event waits for the riders whose player may still ride and for no others:
//  - A player is gone once away for kAwayTicks (10 s: a client gives up on a silent server after as long): no packet,
//    a goodbye, or never there. A player who is back, loading or catching up is not away.
//  - With no player there to wait (those home have left too) the riders out have kGoneTicks from the first finish on
//    (two minutes, the 2003 network game's own rule: cAI::onlineAICheck), so a crashed game can still come back; then
//    the event ends for those who finished it. With no rider home it goes on as before.
// A Race (cGMMPRaceHandler) then ends as it does with computer riders still out: hook net_leaver_out has
// cAI::isRaceFinished pass those riders over, the handler gives them the game's estimate and their places by it (never
// ahead of a rider who crossed: PcRaceEventFinish), and a finish of theirs after the end changes nothing (hook
// net_leaver_finish). The events with a clock (Jam, Showoff, the Marathon) have no computer riders: there the clock of
// the riders out runs out at once (hook net_rider_clock), with the results they had before: the score frozen at the
// drop, a Marathon Race's did-not-finish.
//
// Every machine decides alike: from the simulation (who is home) and from the frames' flags kPcMatchCommitTicks before
// the tick, which every client has confirmed by then (it predicts fewer ticks ahead). The outcome is simulation state.
// The rule rides on the descriptor ("leavers 1", which the race server adds: pc/net/race.cpp), so a log made before
// re-runs the race it recorded. Offline, SSX3_LEAVER_TEST=slot:from:to[,...] (race ticks; to -1: to the end) stands in
// for the frames' flags (tests).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wreorder-ctor"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/gamemode.h"
#include "main/gamemodehandler.h"
#include "main/ssxapp.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "leaver.h"
#include "match.h"
#include "pc_hook.h"
#include "race.h"
#include "rollback.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern cGameModeHandler* cGameModeMan_aHandler[];   // main/gamemode: the event handlers by iCurrModeHandler

namespace {

enum {
    kSlots = 6,                 // the human slots
    kAwayTicks = 600,           // away this long (10 s), a player counts as gone
    kGoneTicks = 7200,          // with no player home and there: this long after the first finish (2 min)
    kSpellsMax = 8              // SSX3_LEAVER_TEST's spells
};

struct Cfg {
    int on;                     // the descriptor's rule, in an event it is for
    int spells, spell[kSpellsMax][3];   // SSX3_LEAVER_TEST: slot, from, to
} sCfg;

/**
 * Bit k: the event ended with slot k's rider out, its player gone (0: it has not). Simulation state: restored with the
 * game by the rollback (it sits in the race's page, pc/net/race.cpp).
 */
int& Out()
{
    return *PcRaceRollLeavers();
}

cAI* Ai()
{
    return SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
}

/** Whether the event is a Race with the game's results for computer riders (the online Race's handler). */
bool RaceEvent()
{
    const cGameModeMan* gm = SSXApp ? SSXApp->GameModeMan : 0;
    return gm && gm->iCurrModeHandler == cGameModeMan::kHANDLER_MPRACE;
}

/** Slot @p slot away in race tick @p tick's frame: the session's, else a test spell's. */
int AwayAt(int slot, int tick)
{
    for (int i = 0; i < sCfg.spells; i++)
        if (sCfg.spell[i][0] == slot && tick >= sCfg.spell[i][1] && (sCfg.spell[i][2] < 0 || tick < sCfg.spell[i][2]))
            return 1;
    return sCfg.spells ? 0 : PcNetSlotAway(slot, tick) == 1;
}

/** Whether slot @p slot's player has been away for @p ticks up to the frame every machine has at race tick @p tick. */
bool AwayFor(int slot, int tick, int ticks)
{
    const int last = tick - kPcMatchCommitTicks;
    if (last - ticks + 1 < 0)
        return false;
    for (int t = last; t > last - ticks; t--)
        if (!AwayAt(slot, t))
            return false;
    return true;
}

/**
 * Whether at race tick @p tick a human is home and everyone still out is gone (the file's rule).
 * @return the slots still out, bit k slot k; 0: nobody is out, nobody home yet, or a rider out may still ride home
 */
int OutNow(const cAI* ai, int tick)
{
    const int n = ai->NumberOfPlayersAllocated < kSlots ? ai->NumberOfPlayersAllocated : kSlots;
    int home = 0, out = 0, first = 0;
    for (int k = 0; k < n; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mFinishTime < 0.0f) {
            out |= 1 << k;
        } else if (r) {
            first = !home || r->mFinishTick < first ? r->mFinishTick : first;
            home |= 1 << k;
        }
    }
    if (!home || !out)
        return 0;
    for (int k = 0; k < n; k++)
        if ((out >> k & 1) && !AwayFor(k, tick, kAwayTicks))
            return 0;                                   // its player may still ride home
    for (int k = 0; k < n; k++)
        if ((home >> k & 1) && !AwayFor(k, tick, kAwayTicks))
            return out;                                 // a player is home, watching the others
    return ai->EventTimerTick - first >= kGoneTicks ? out : 0;
}

/** The event ends at race tick @p tick with the riders @p out on the course. */
void End(int out, int tick)
{
    Out() = out;
    if (PcRollbackResimulating())
        return;
    char who[40];
    int n = 0;
    who[0] = 0;
    for (int k = 0; k < kSlots; k++)
        if (out >> k & 1)
            n += snprintf(who + n, sizeof who - (size_t)n, "%sP%d", n ? ", " : "", k + 1);
    HostLog("race", "race tick %d: only riders whose player is gone are still out (%s): the event ends without them%s",
            tick, who, RaceEvent() ? ", as with computer riders still out" : ": their clocks run out");
}

} // namespace

extern "C" void PcNetLeaverLoad(const PcRaceDesc* d)
{
    PcRaceLeaversClear();
    memset(&sCfg, 0, sizeof sCfg);
    sCfg.on = d->leavers != 0 && !d->fr.on && !d->ctm.on;
    if (!sCfg.on)
        return;
    for (const char* p = getenv("SSX3_LEAVER_TEST"); p && *p && sCfg.spells < kSpellsMax;) {
        int* e = sCfg.spell[sCfg.spells];
        int used = 0;
        if (sscanf(p, "%d:%d:%d%n", &e[0], &e[1], &e[2], &used) != 3 || used <= 0 || e[0] < 0 || e[0] >= kSlots)
            break;
        sCfg.spells++;
        p += used;
        p += *p == ',';
    }
    HostLog("race", "load: leavers 1: the event doesn't wait for a rider whose player is gone (round DR1)%s",
            sCfg.spells ? "; test spells (SSX3_LEAVER_TEST)" : "");
}

extern "C" void PcNetLeaverHeat(void)
{
    PcRaceLeaversClear();
}

extern "C" void PcNetLeaverTick(struct cGame* game, int tick)
{
    if (!sCfg.on || Out() || !game || !game->AI || game->AI->CurrentAIState != AIS_Race)
        return;
    cAI* ai = game->AI;
    const int out = OutNow(ai, tick);
    if (!out)
        return;
    End(out, tick);
    if (!RaceEvent())
        return;                                         // (net_rider_clock ends their events in this tick)
    // The last human home finished before the riders out counted as gone: the handler ranks the riders now, as in that
    // rider's finish. (A finish that ends the race itself ranks them in PcHook_net_leaver_finish's caller.)
    int last = -1;
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mFinishTime >= 0.0f && (last < 0 || r->mFinishTick > ai->Players[last]->mFinishTick))
            last = k;
    }
    const int rider = ai->Players[last]->mAIIndex;
    cGameModeMan_aHandler[SSXApp->GameModeMan->iCurrModeHandler]->raceFinish(rider);
    PcRaceEventFinish(rider);
}

extern "C" int PcNetLeaverOut(int slot)
{
    return sCfg.on && PcRaceActive() && slot >= 0 && slot < kSlots && (Out() >> slot & 1);
}

/**
 * net_leaver_out (cAI::isRaceFinished, a human not home): a Race that ended without human @p player's rider (its player
 * gone) is finished, as with computer riders still out.
 * @return 1 when the race doesn't wait for it
 */
extern "C" int PcHook_net_leaver_out(int player)
{
    return PcNetLeaverOut(player) && RaceEvent();
}

/**
 * net_leaver_coasts (cGFFinishlineState::update): the finish line's sequence waits until every human is nearly still;
 * human @p player's rider, whose event ended without it, may ride on down the course.
 * @return 1 when the finish line doesn't wait for it
 */
extern "C" int PcHook_net_leaver_coasts(int player)
{
    return PcNetLeaverOut(player);
}

/**
 * net_leaver_finish (cGameModeMan::raceFinish, before the handler): in a Race, a finish that leaves only riders whose
 * player is gone on the course ends the race: the handler, called next, ranks everyone. A rider the race ended without
 * keeps the handler's estimate when the bot brings it across after all, as a computer rider does.
 * @param rider the rider index that finished
 * @return 1 to leave the handler out (a rider the race ended without), else 0
 */
extern "C" int PcHook_net_leaver_finish(int rider)
{
    cAI* ai = Ai();
    if (!sCfg.on || !ai || !PcRaceActive() || !RaceEvent())
        return 0;
    if (!Out() && ai->CurrentAIState == AIS_Race) {
        const int out = OutNow(ai, PcRaceTick());
        if (out)
            End(out, PcRaceTick());
    }
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++)
        if ((Out() >> k & 1) && ai->Players[k] && ai->Players[k]->mAIIndex == rider)
            return 1;
    return 0;
}
