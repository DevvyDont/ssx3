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
//
// Round DR2, the finish clock (docs/online/MODES_ONLINE.md 31): a connected player who was stuck, slow or idle held a
// Race to the hub's limit. Now, in a Race and a Marathon Race (the events with no clock of their own from GO), once a
// player is home the others' time is limited (the descriptor's "finish_clock", its numbers: PcFinishClockNumber):
//  - They have kPcFinishPercent of the winner's time after the winner's finish (75 %), however many they are, and
//    kPcFinishLeast seconds (60) on a course too short for that; each heat counts on its own winner.
//  - An idle one holds nobody: while no rider out is riding, kPcFinishCountdown seconds (30) and it is over. A rider is
//    riding when in the last kPcFinishStill seconds (15) its pad was off neutral and it came kPcFinishStep metres (10)
//    down the course. One who rides again has the winner's time and its 75 % again.
//  - The last kPcFinishCountdown seconds of either show: everyone's stopwatch turns into the countdown (hook
//    net_finish_clock), in the game's low-clock colour, flashing as it starts and for the last ten seconds as a timed
//    event's does, with the timed events' beeps (hooks net_finish_clock_sound, net_sound_clock).
//  - At 0 the riders out did not finish, gone players' too, as the 2003 network game ended its races (cAI::
//    onlineAICheck: cRiderState::mDidNotFinish and the finish event): behind everyone home and the computers'
//    estimates. One the game's own estimate brings home within kReachTicks still has them (a rider at the line).
//  - A Race ends kPcFinishRaceEnd seconds after GO even with nobody home (the 2003 game's 15:03).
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
extern "C" int cAI_isRaceFinished(void* ai)
    __asm__("isRaceFinished__3cAI");        // ai/ai: every human is home (or the event ended without it)

namespace {

enum {
    kSlots = 6,                 // the human slots
    kAwayTicks = 600,           // away this long (10 s), a player counts as gone
    kGoneTicks = 7200,          // with no player home and there: this long after the first finish (2 min)
    kReachTicks = 300,          // the finish clock: a rider this close to the line at its zero (5 s) still comes home
    kClockOver = -1,            // PcFinishClock::zero: it ran out
    kAtZero = -1,               // PcFinishClock::left: 0:00, a rider at the line coming in
    kStartTicks = 180,          // the countdown flashes and beeps this long as it starts
    kLowTicks = 600,            // and flashes below this (the game's own for a timed event)
    kFlagHundredths = 8,        // cOVStateHUD1P's flag: the clock with its hundredths
    kSpellsMax = 8              // SSX3_LEAVER_TEST's spells
};

struct Cfg {
    int on;                     // the descriptor's rule, in an event it is for
    int clock[kPcFinishClockNumbers];   // the descriptor's finish clock (PcFinishClockNumber; 0: off)
    int logStill;               // SSX3_FINISH_CLOCK_LOG=ticks: a rider's time without progress, from there, logged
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

/** The metres of the course's units (cm). */
const float kMetre = 100.0f;
/** A rider's distance to the finish this much longer than its mark is another way down (a fork, a Marathon's next
 *  course, a reset), counted from there; less is the same slope ridden up and down. */
const float kOtherWay = 100.0f * kMetre;

/** The finish clock: as Out(). */
PcFinishClock& Clock()
{
    return *PcRaceRollFinishClock();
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

/** The clock's zero at race clock tick @p now: every human still out did not finish, as cAI::onlineAICheck has it. */
void TimeOut(cAI* ai, int tick, int now)
{
    Clock().zero = kClockOver;          // (first: a finish below ends the event, not the leavers' rule)
    Clock().left = 0;
    ai->EndOfRaceTimer = -1;
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++) {
        cPlayer* p = ai->Players[k];
        if (!p || p->mFinishTime >= 0.0f)
            continue;
        if (!PcRollbackResimulating())
            HostLog("race", "race tick %d: the finish clock ran out %d ticks after GO: P%d did not finish (%.0f cm "
                    "left)", tick, now, k + 1, p->mDistToFinish);
        p->mDidNotFinish = 1;
        p->doFinishEvent();
    }
}

/**
 * Whether slot @p k's rider @p r (out on the course) is riding at race clock tick @p now (the file's rule), its marks
 * brought up to date. @param input its pad is off neutral in this tick
 */
bool Riding(int k, const cRider* r, int now, bool input)
{
    PcFinishClock& c = Clock();
    const float d = r->mDistToFinish, step = (float)sCfg.clock[kPcFinishStep] * kMetre;
    if (input)
        c.inputAt[k] = now;
    if (d <= c.mark[k] - step) {
        if (sCfg.logStill && now - c.movedAt[k] >= sCfg.logStill && !PcRollbackResimulating())
            HostLog("race", "SSX3_FINISH_CLOCK_LOG: P%d: no progress for %.1f s to %.1f s after GO, %.0f cm left",
                    k + 1, (now - c.movedAt[k]) / 60.0, now / 60.0, d);
        c.mark[k] = d;
        c.movedAt[k] = now;
    } else if (d > c.mark[k] + kOtherWay) {
        c.mark[k] = d;                  // (the first tick too)
    }
    const int still = sCfg.clock[kPcFinishStill] * 60;
    return now - c.inputAt[k] < still && now - c.movedAt[k] < still;
}

/** The winner's time at race clock tick @p now: that of the first rider home whose player is there; 0: none is. */
int WinnersTime(const cAI* ai, int tick, int now)
{
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++) {
        const cRider* r = ai->Players[k];
        if (r && r->mFinishTime >= 0.0f && !AwayFor(k, tick, kAwayTicks))
            return now > 0 ? now : 1;   // (its finish was in the tick before)
    }
    return 0;
}

/**
 * The finish clock at race tick @p tick, before the riders (the file's rule): who is riding, the time left, the
 * countdown, and the event's end at its zero. A finish in the tick before counts: this tick's riders have not moved.
 * @param pads bit k: slot k's pad is off neutral in this tick
 */
void ClockTick(cAI* ai, int tick, int pads)
{
    PcFinishClock& c = Clock();
    const int now = ai->EventTimerTick, countdown = sCfg.clock[kPcFinishCountdown] * 60;
    if (c.zero == kClockOver)
        return;
    if (cAI_isRaceFinished(ai)) {
        c.left = 0;
        ai->EndOfRaceTimer = -1;
        return;
    }
    bool riding = false, near = false;
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++) {
        cPlayer* p = ai->Players[k];
        if (p && p->mFinishTime < 0.0f && Riding(k, p, now, (pads >> k & 1) != 0) && !AwayFor(k, tick, kAwayTicks))
            riding = true;              // (the bot of a player who is gone holds nobody either)
    }
    const int raceEnd = RaceEvent() ? sCfg.clock[kPcFinishRaceEnd] * 60 : 0;
    if (!c.zero) {
        const int winner = WinnersTime(ai, tick, now);
        if (winner) {
            const int more = (int)((long long)winner * sCfg.clock[kPcFinishPercent] / 100);
            const int least = sCfg.clock[kPcFinishLeast] * 60;
            c.zero = now + (more > least ? more : least);
            if (!PcRollbackResimulating())
                HostLog("race", "race tick %d: the finish clock starts %d ticks after GO: the riders still out have "
                        "%.1f s", tick, now, (c.zero - now) / 60.0);
        }
    }
    const int was = c.stillZero;
    c.stillZero = !c.zero || riding ? 0 : was ? was : now + countdown;
    if ((was != 0) != (c.stillZero != 0) && !PcRollbackResimulating())
        HostLog("race", "race tick %d: %s (%d ticks after GO)", tick,
                was ? "a rider still out rides again: the countdown is off"
                    : "no rider still out is riding: the countdown", now);
    int end = c.zero;
    if (c.stillZero && c.stillZero < end)
        end = c.stillZero;
    if (raceEnd && (!end || raceEnd < end))
        end = raceEnd;
    int left = end ? end - now : countdown + 1;
    if (left <= 0) {
        for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots && left > -kReachTicks; k++) {
            cPlayer* p = ai->Players[k];
            near |= p && p->mFinishTime < 0.0f && p->estimateFinishTick() <= end + kReachTicks;
        }
        if (!near) {
            TimeOut(ai, tick, now);
            return;
        }
    }
    c.left = left > countdown ? 0 : left > 0 ? left : kAtZero;
    ai->EndOfRaceTimer = c.left > 0 ? c.left : -1;
}

} // namespace

extern "C" void PcNetLeaverLoad(const PcRaceDesc* d)
{
    PcRaceLeaversClear();
    memset(&sCfg, 0, sizeof sCfg);
    if (d->fr.on || d->ctm.on)
        return;
    memcpy(sCfg.clock, d->finishClock, sizeof sCfg.clock);
    const char* log = getenv("SSX3_FINISH_CLOCK_LOG");
    sscanf(log ? log : "0", "%d", &sCfg.logStill);
    if (sCfg.clock[0])
        HostLog("race", "load: finish_clock: once a rider is home the others have %d %% of its time, or %d s while "
                "none rides (%d s without input or %d m of progress); a Race ends %d s after GO (round DR2)",
                sCfg.clock[kPcFinishPercent], sCfg.clock[kPcFinishCountdown], sCfg.clock[kPcFinishStill],
                sCfg.clock[kPcFinishStep], sCfg.clock[kPcFinishRaceEnd]);
    sCfg.on = d->leavers != 0;
    for (const char* p = getenv("SSX3_LEAVER_TEST"); p && *p && sCfg.spells < kSpellsMax;) {
        int* e = sCfg.spell[sCfg.spells];
        int used = 0;
        if (sscanf(p, "%d:%d:%d%n", &e[0], &e[1], &e[2], &used) != 3 || used <= 0 || e[0] < 0 || e[0] >= kSlots)
            break;
        sCfg.spells++;
        p += used;
        p += *p == ',';
    }
    if (sCfg.on)
        HostLog("race", "load: leavers 1: the event doesn't wait for a rider whose player is gone (round DR1)%s",
                sCfg.spells ? "; test spells (SSX3_LEAVER_TEST)" : "");
}

extern "C" void PcNetLeaverHeat(void)
{
    PcRaceLeaversClear();
}

/** The leavers' rule at race tick @p tick (the file's first part). */
static void LeaverTick(cAI* ai, int tick)
{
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

extern "C" void PcNetLeaverTick(struct cGame* game, int tick, int pads)
{
    if (!game || !game->AI || game->AI->CurrentAIState != AIS_Race)
        return;
    if (sCfg.on && !Out() && Clock().zero != kClockOver)
        LeaverTick(game->AI, tick);
    if (sCfg.clock[0])
        ClockTick(game->AI, tick, pads);
}

extern "C" int PcNetFinishClockOver(void)
{
    return sCfg.clock[0] && PcRaceActive() && Clock().zero == kClockOver;
}

/** The countdown's ticks left while it shows (0: 0:00, a rider at the line coming in), else -1. */
static int Countdown()
{
    const int left = sCfg.clock[0] && PcRaceActive() ? Clock().left : 0;
    return left ? left > 0 ? left : 0 : -1;
}

/**
 * net_finish_clock (cOVStateHUD1P::onUpdate, the race clock's value for the HUD): the stopwatch turned into the
 * countdown, for the riders home and the spectators too.
 * @param ticks the clock: the time left
 * @param warn  1: a countdown (whole seconds, rounded up; the low clock's colour)
 * @param flags cOVStateHUD1P's, without the clock's hundredths
 * @param low   the colour flashes below this many ticks; -1: it stays
 */
extern "C" void PcHook_net_finish_clock(int* ticks, int* warn, int* flags, int* low)
{
    const int left = Countdown(), full = sCfg.clock[kPcFinishCountdown] * 60;
    if (left < 0)
        return;
    *ticks = left;
    *warn = 1;
    *flags &= ~kFlagHundredths;
    *low = left > full - kStartTicks ? full : left <= kLowTicks ? kLowTicks : -1;
}

/**
 * net_finish_clock_sound (cSSXAudio::UpdateTimedEvent, an event without a time limit).
 * @return 1 while the countdown shows: its seconds beep (PcNetFinishClockSound)
 */
extern "C" int PcHook_net_finish_clock_sound(void)
{
    return Countdown() >= 0;
}

extern "C" void PcNetFinishClockSound(int* secsLeft)
{
    const int left = Countdown(), full = sCfg.clock[kPcFinishCountdown];
    if (left < 0)
        return;
    // the game beeps at 10, 8 and 6 seconds and each one from 4 down; the first three seconds pass for those, a beep
    // each: the change of the clock is heard too
    const int secs = (left + 59) / 60, since = full - secs;
    *secsLeft = secs > 10 && since >= 0 && since < kStartTicks / 60 ? 10 - 2 * since : secs;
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
    if (!Out() && Clock().zero != kClockOver && ai->CurrentAIState == AIS_Race) {
        const int out = OutNow(ai, PcRaceTick());
        if (out)
            End(out, PcRaceTick());
    }
    for (int k = 0; k < ai->NumberOfPlayersAllocated && k < kSlots; k++)
        if ((Out() >> k & 1) && ai->Players[k] && ai->Players[k]->mAIIndex == rider)
            return 1;
    return 0;
}
