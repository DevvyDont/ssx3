// pc/tracks/stats.cpp: race statistics for the track gates (track import round T4A; notes/tracks/COMPILER.md 9).
// Host build only. A test switch, not a setting: SSX3_TRACK_RACE_STATS=1, read only from the environment.
//
// The T4 gate compares the AI on an imported track with retail Snow Jam's (PLAN.md 4.4): who finishes when, who
// stalls, who loops in resets. This file watches every race (retail or imported) from hook tick_input and logs:
//   "[tracks] stats: rider R (ai|human) finished at race tick T, place P, ..." when a rider crosses the line;
//   "[tracks] stats: race over at race tick T: ..." and a line per rider when the last human finishes (the race's end,
//   cAI::isRaceFinished), with the distance left of a rider still racing, its longest stall, its resets and
//   wipeouts; the computers are followed on to the line, and "the computers finished" / "all finished" repeat the
//   summary when the last computer / the last rider crosses it.
// A stall is a run of race ticks (after the release, before the rider's finish) in which the rider moves slower than
// kStallSpeed (by its position, not its velocity: a rider held against a wall keeps a velocity). Resets are logged
// (where, and where the rider is put back: its AI path and path position). It reads the riders only and keeps its
// own counters, so it changes nothing in the simulation; a tick a rollback re-simulates is not counted again.
//
// SSX3_TRACK_AI_DIFFICULTY=0..2 (a test switch too): at each game load, the difficulty level the computers take from
// profile 0's current character (cBENewPlayerInterface::setDifficultyLevel, the level a career win raises; cComputer
// reads it at the race's start). It changes the profile, so it is for scratch saves only.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "be/be.h"
#include "be/beinterface.h"
#include "be/beintplayer.h"
#include "main/game.h"
#include "path/aipath.h"
#include "path/pathsys.h"

#include "../../host/plat/hostlog.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's

extern char gPaths[];                       // the race's cPathSys (path/pathsys)

namespace {

enum {
    kRiders = 6,
    kStallSpeed = 300,          ///< cm/s (10.8 km/h): slower than this, a racing rider is stalled
    kTicksPerSecond = 60,       ///< race ticks
    kMaxResetLines = 40         ///< reset lines per race (then counted only)
};

/** One rider's counters for the current race. */
struct RiderStats {
    int finishTick;             ///< race tick it crossed the line (-1: racing)
    int place;                  ///< the order of crossing, 1-6
    int resets, wipeouts;
    int stall, longest;         ///< the current and the longest stall (race ticks)
    int longestAt;              ///< the race tick the longest began
    float longestPos[3];
    int lastControl, lastMotion;
    int moved;                  ///< it has moved faster than kStallSpeed (the stall count starts)
    float last[3];              ///< its position at the previous tick counted
    int seen;                   ///< last[] is set
};

struct Stats {
    int on, read;
    cAI* ai;
    int lastTick;               ///< the last AI tick counted (-1: none)
    int aiTick0;                ///< AITick - EventTimerTick at the first tick counted
    int finished;
    int over, aiDone, allDone;  ///< the summaries logged
    int resetLines;
    RiderStats r[kRiders];
} sStats;

/** The index of rider @p r's AI path in the path file (-1: none). */
int PathIndex(cRider* r)
{
    cPathSys* ps = reinterpret_cast<cPathSys*>(gPaths);
    if (!r->AIPath || !ps->AIPaths || r->AIPath < ps->AIPaths || r->AIPath >= ps->AIPaths + ps->NumAIPaths)
        return -1;
    return (int)(r->AIPath - ps->AIPaths);
}

int IsHuman(cAI* ai, cRider* r)
{
    for (int i = 0; i < ai->NumberOfPlayersAllocated && i < 2; i++)
        if (static_cast<cRider*>(ai->Players[i]) == r)
            return 1;
    return 0;
}

void Reset(cAI* ai)
{
    memset(sStats.r, 0, sizeof sStats.r);
    for (int i = 0; i < kRiders; i++) {
        sStats.r[i].finishTick = -1;
        sStats.r[i].lastControl = -1;
        sStats.r[i].lastMotion = -1;
    }
    sStats.ai = ai;
    sStats.lastTick = -1;
    sStats.finished = 0;
    sStats.over = 0;
    sStats.aiDone = 0;
    sStats.allDone = 0;
    sStats.resetLines = 0;
}

int Enabled()
{
    if (!sStats.read) {
        const char* e = getenv("SSX3_TRACK_RACE_STATS");
        sStats.on = e && !strcmp(e, "1");
        sStats.read = 1;
        if (sStats.on)
            HostLog("tracks", "SSX3_TRACK_RACE_STATS: race statistics on (a test switch)");
    }
    return sStats.on;
}

} // namespace

extern "C" void PcTracksStatsGameStart(void)
{
    const char* e = getenv("SSX3_TRACK_AI_DIFFICULTY");
    if (!e || e[0] < '0' || e[0] > '2' || e[1])
        return;
    ((cBENewPlayerInterface*)cBE::getBE()->getInterface(kInt_Newplayer))->setDifficultyLevel(e[0] - '0', 1);
    HostLog("tracks", "SSX3_TRACK_AI_DIFFICULTY: the computers' difficulty level %c (a test switch)", e[0]);
}

namespace {

/** The summary: each rider's place or distance left, its resets, wipeouts and longest stall. */
void Report(cAI* ai, const char* what, int tick)
{
    int first = -1, last = -1;
    for (int i = 0; i < kRiders; i++) {
        int f = sStats.r[i].finishTick;
        if (f >= 0 && (first < 0 || f < first))
            first = f;
        if (f > last)
            last = f;
    }
    HostLog("tracks", "stats: %s at race tick %d: %d of %d riders finished, the first at %d, the last at %d (+%.1f s)",
            what, tick, sStats.finished, ai->NumberOfRidersAllocated, first, last,
            first < 0 ? 0.0f : (float)(last - first) / kTicksPerSecond);
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < kRiders; i++) {
        cRider* r = ai->Riders[i];
        const RiderStats& s = sStats.r[i];
        if (!r)
            continue;
        char at[48];
        if (s.finishTick >= 0)
            snprintf(at, sizeof at, "P%d at %d (+%.1f s)", s.place, s.finishTick,
                     (float)(s.finishTick - first) / kTicksPerSecond);
        else
            snprintf(at, sizeof at, "racing, %.0f m left", r->getDistanceLeft() / 100.0f);
        HostLog("tracks", "stats: rider %d (%s) %s; resets %d, wipeouts %d; longest stall %.1f s from race tick %d at "
                "(%.0f, %.0f, %.0f)", i, IsHuman(ai, r) ? "human" : "ai", at, s.resets, s.wipeouts,
                (float)s.longest / kTicksPerSecond, s.longestAt, s.longestPos[0], s.longestPos[1], s.longestPos[2]);
    }
}

} // namespace

/**
 * Hook tick_input (pc/tracks/race.cpp, first): counts the tick that just ran for every rider still racing. The clock
 * is the AI tick, so riders are followed after the race is over too (EventTimerTick stops when every human has
 * finished; the computers ride on to the line): its race tick is EventTimerTick continued by the AI ticks.
 */
extern "C" void PcTracksStatsTick(struct cGame* game)
{
    if (!Enabled() || !game || !game->AI || PcRollbackResimulating())
        return;
    cAI* ai = game->AI;
    if (ai != sStats.ai || ai->AITick < sStats.lastTick)
        Reset(ai);                              // a new race (or a restart: the clock went back)
    if (ai->EventTimerTick <= 0 || ai->AITick == sStats.lastTick)
        return;                                 // the countdown, or a tick already counted
    if (sStats.lastTick < 0)
        sStats.aiTick0 = ai->AITick - ai->EventTimerTick;
    sStats.lastTick = ai->AITick;
    int tick = ai->AITick - sStats.aiTick0, humans = 0, humansDone = 0;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < kRiders; i++) {
        cRider* r = ai->Riders[i];
        RiderStats& s = sStats.r[i];
        if (!r)
            continue;
        if (IsHuman(ai, r)) {
            humans++;
            humansDone += r->mFinishTime >= 0.0f;
        }
        if (s.finishTick >= 0)
            continue;
        int control = r->getControlState(), motion = r->getMotionState();
        const t4Vector& p = r->mPosition;
        if (control == CS_Reset && s.lastControl != CS_Reset) {
            s.resets++;
            if (sStats.resetLines++ < kMaxResetLines)
                HostLog("tracks", "stats: rider %d resets at race tick %d at (%.0f, %.0f, %.0f), AI path %d at %.0f",
                        i, tick, p.x, p.y, p.z, PathIndex(r), r->PathParam);
        } else if (control != CS_Reset && s.lastControl == CS_Reset && sStats.resetLines <= kMaxResetLines) {
            HostLog("tracks", "stats: rider %d is back at race tick %d at (%.0f, %.0f, %.0f), AI path %d at %.0f", i,
                    tick, p.x, p.y, p.z, PathIndex(r), r->PathParam);
        }
        if (motion == MS_Wipeout && s.lastMotion != MS_Wipeout)
            s.wipeouts++;
        s.lastControl = control;
        s.lastMotion = motion;
        // the distance it moved since the last tick (not its velocity: a rider pushed into a wall keeps one)
        float d[3] = {p.x - s.last[0], p.y - s.last[1], p.z - s.last[2]};
        if (!s.seen)
            d[0] = d[1] = d[2] = 0.0f;
        s.seen = 1;
        s.last[0] = p.x;
        s.last[1] = p.y;
        s.last[2] = p.z;
        const float step = (float)kStallSpeed / kTicksPerSecond;
        if (d[0] * d[0] + d[1] * d[1] + d[2] * d[2] >= step * step) {
            s.moved = 1;
            s.stall = 0;
        } else if (s.moved && ++s.stall > s.longest) {  // (not before its first move: the gate)
            if (s.stall == 1 || s.longest < s.stall - 1) {
                s.longestAt = tick - s.stall + 1;
                s.longestPos[0] = p.x;
                s.longestPos[1] = p.y;
                s.longestPos[2] = p.z;
            }
            s.longest = s.stall;
        }
        if (r->mFinishTime >= 0.0f) {
            s.finishTick = tick;
            s.place = ++sStats.finished;
            HostLog("tracks", "stats: rider %d (%s) finished at race tick %d%s, place %d; resets %d, wipeouts %d, "
                    "longest stall %.1f s", i, IsHuman(ai, r) ? "human" : "ai", tick,
                    sStats.over ? " (after the race's end)" : "", s.place, s.resets, s.wipeouts,
                    (float)s.longest / kTicksPerSecond);
        }
    }
    if (!sStats.over && humans && humansDone == humans) {
        sStats.over = 1;                        // cAI::isRaceFinished: the race ends with its last human
        Report(ai, "race over", tick);
    }
    if (!sStats.aiDone && sStats.finished - humansDone == ai->NumberOfRidersAllocated - humans) {
        sStats.aiDone = 1;
        Report(ai, "the computers finished", tick);
    }
    if (!sStats.allDone && sStats.finished == ai->NumberOfRidersAllocated) {
        sStats.allDone = 1;
        Report(ai, "all finished", tick);
    }
}
