// pc/net/feats.cpp: the race server's counters for the achievements (round ACLOG, 2027-01-01; the lines, what each
// number is and why: docs/online/SESSION.md section 45). Host build only.
//
// It only counts. pc/net/netgame.cpp calls it at the end of each tick the server simulates (each once: a server never
// rolls back), it reads the riders, and it writes only its own memory and the log. Nothing here is simulation state, so
// the state hash and the ride are the same with and without it.
//
// The game's own totals (cRiderMetrix::Totals) are the source for ubers, falls and resets, by what each tick added: they
// go back to zero at a heat's restart, a Free Ride's reset and a career's next part (cRiderMetrix::reset and
// resetTotals: SumTick, the totals' own tick count, falls), and a difference is never counted twice. Three things are
// not in the totals as an achievement needs them:
//  - AirTime and RailDist are never written by the game (only the longest of each): here from the trick in progress.
//  - NumResets also counts the finish line (cFinishLineControl), a Transport and a mission's start: here only a reset in
//    the reset state (fade out, back on the course).
//  - Which monster trick: the name is gone once the trick is paid. The game calls the sound system for each one
//    (LandedMonsterCombo), which asks the hook snd_player for any rider; the trick is still in progress then, and
//    building its name again on a copy says which.
//
// Bot time: a tick the server's bot drove counts for nothing. And what the bot began is not the player's: after the
// bot, tricks, falls and resets count again from the first tick the rider is plainly on the ground.
//
// When the lines go out (round ACLIVE; docs/online/HUB.md 98): the hub tells a step in the ride, so what one may hang on
// (the first uber, a monster trick, Touch Snow, a new top speed, points, a course reached) is written within a second,
// the slow counts (air, rails, hours) with the line each minute.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#define private public                  // buildTrickName, on a copy (PcNetFeatMonster)
#include "ai/ridermetrix.h"
#undef private
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#pragma clang diagnostic pop

#include "../ctm/ctm.h"
#include "feats.h"
#include "freeride.h"

namespace {

enum {
    kRiders = 6,
    kMinute = 3600,             ///< the line's interval in ticks
    kSoon = 60,                 ///< the shortest time between a slot's lines
    kPoints = 10000             ///< points worth a line (the steps are multiples of it)
};
const float kFast = 2778.0f;    ///< 100 km/h in cm/s: a new top speed from here on is worth a line
const int kTopTicks = 60;       ///< a speed counts from a second on the snow: a landing brings the air's along
const float kSnowSpeed = 1000.0f / 36.0f;   ///< 1 km/h in cm/s (cWipeoutControl::updateGround's "stopped")

/** One human slot's counts in the heat, and what the last tick left. */
struct Slot {
    PcNetHands hands;
    unsigned int airTicks;
    double railCm;
    int ubers, supers, falls, resets, snow;
    unsigned int monsters;
    float topCms;
    int ridden;                 ///< ticks on the snow in a row
    unsigned int ticks;         ///< the heat's so far for this slot, the bot's too
    int score;                  ///< the most points its player had in the heat: none counted from the bot's first tick on
    int botRode;
    int told, toldTop, toldScore;   ///< in its last line: the steps' counts (News), the speed, the points
    unsigned int toldAt;        ///< s.ticks at that line (0: none yet)
    // the last tick's state
    int have;                   ///< the rest is set
    float sumTick, airSec, railDist;
    int numUbers, numSupers, numFalls, numResets, numLanded;
    int foreign;                ///< the bot drove since the rider was last on the ground: no event is the player's
    unsigned int pending;       ///< monster tricks named, their trick not landed yet
    int stuck;                  ///< lies stopped without its board: the coming reset is Touch Snow
};

/** A rider's way down (Free Ride, the career's world): the location last written, and how much of the way since the bot rode. */
struct Way {
    int loc, starts;
    unsigned int ticks, bot;
};

struct Feats {
    int heat;                   ///< 0: nothing counts (a client, or no heat yet)
    int closed;                 ///< the heat's last line is out
    unsigned int ticks;
    int rider[kNetMaxSlots];
    int bot[kNetMaxSlots];
    Slot slot[kNetMaxSlots];
    Way way[kNetMaxSlots];
    unsigned int named[kRiders];    ///< by rider: monster tricks the game named in this tick
} s;

cRider* RiderOf(cGame* game, int rider)
{
    const cAI* ai = game ? game->AI : 0;
    for (int i = 0; ai && i < ai->NumberOfRidersAllocated && i < kRiders; i++)
        if (ai->Riders[i] && ai->Riders[i]->mAIIndex == rider)
            return ai->Riders[i];
    return 0;
}

/** What @p now added to @p was: a total that restarted this tick (@p fresh) counts from zero. */
int Added(int now, int was, bool fresh)
{
    const int d = fresh ? now : now - was;
    return d > 0 ? d : 0;
}

/** A number that changes when slot @p c has something new a step may hang on, beside its speed and points. */
int News(const Slot& c)
{
    return (c.ubers > 0) + 2 * c.snow + (int)(c.monsters << 8);
}

/** Slot @p i 's line, with its counts so far. */
void Line(int i)
{
    Slot& c = s.slot[i];
    fprintf(stderr, "[feat] heat %d slot %d: hands_ms %u, air_ms %u, rail_cm %u, ubers %d, supers %d, monsters %X, "
            "falls %d, resets %d, snow %d, top_cms %d, score %d, ms %u\n", s.heat, i,
            (unsigned int)(c.hands.ticks * 1000ull / 60), (unsigned int)(c.airTicks * 1000ull / 60),
            (unsigned int)c.railCm, c.ubers, c.supers, c.monsters, c.falls, c.resets, c.snow, (int)c.topCms, c.score,
            (unsigned int)(c.ticks * 1000ull / 60));
    c.told = News(c);
    c.toldTop = (int)c.topCms;
    c.toldScore = c.score;
    c.toldAt = s.ticks;
}

void Keep(Slot& c, const cRiderMetrix* m)
{
    c.have = 1;
    c.sumTick = m->Totals.SumTick;
    c.airSec = m->CurTrickAirSec;
    c.railDist = m->CurTrickRailslideDist;
    c.numUbers = m->Totals.NumUberTricks;
    c.numSupers = m->Totals.NumSuperUberTricks;
    c.numFalls = m->Totals.NumWipeouts + m->Totals.NumDeaths;
    c.numResets = m->Totals.NumResets;
    c.numLanded = m->Totals.NumTricksLanded;
}

} // namespace

extern "C" void PcNetFeatHeat(int heat)
{
    memset(&s, 0, sizeof s);
    s.heat = heat;
    for (int i = 0; i < kNetMaxSlots; i++) {
        s.rider[i] = s.way[i].loc = -1;
        s.slot[i].hands.run = -1;
    }
}

extern "C" void PcNetFeatMonster(struct cRider* rider)
{
    if (!s.heat || !rider || !rider->mMetrix || rider->mAIIndex < 0 || rider->mAIIndex >= kRiders)
        return;
    // The name again, on a copy: buildTrickName turns the spin round for a switch take-off, and the game's own call
    // has done that. Only the landing in the pipe or not isn't known here: a name that matches is the one.
    for (int pipe = 0; pipe < 2; pipe++) {
        char copy[sizeof(cRiderMetrix)] __attribute__((aligned(16)));
        memcpy(copy, rider->mMetrix, sizeof copy);
        cRiderMetrix* m = (cRiderMetrix*)copy;
        m->HUDfx = 0;
        if (m->InitTrickIsFakie)
            m->CurTrickSpinAng = -m->CurTrickSpinAng;
        tTrickNameDef tn;
        if (m->buildTrickName(tn, false, pipe != 0, kRSM_None, kPM_None) && m->checkForMonsterTrick(tn) > 0) {
            for (int i = 0; i < kNumMonsterTricks; i++)
                if (gMonsterComboTable[i].id == (int)tn.monster)
                    s.named[rider->mAIIndex] |= 1u << i;
            return;
        }
    }
    fprintf(stderr, "[feat] rider %d: a monster trick whose name did not build again\n", rider->mAIIndex);
}

extern "C" void PcNetFeatSlot(struct cGame* game, int slot, int rider, const PcNetPad* pad, int bot, int over)
{
    if (!s.heat || s.closed || slot < 0 || slot >= kNetMaxSlots || rider < 0 || rider >= kRiders)
        return;
    Slot& c = s.slot[slot];
    const unsigned int named = s.named[rider];
    s.named[rider] = 0;
    s.rider[slot] = rider;
    s.bot[slot] = bot;
    cRider* r = RiderOf(game, rider);
    const cRiderMetrix* m = r ? r->mMetrix : 0;
    if (!m || over || (game->Replay && game->Replay->isPlayback())) {
        c.have = 0;             // (a replay playing back runs old ticks through the same counters)
        c.pending = 0;
        c.stuck = 0;
        c.ridden = 0;
        return;
    }
    PcNetHandsTick(&c.hands, pad, bot);
    c.ticks++;
    c.botRode |= bot != 0;
    const eControlState cs = r->getControlState();
    const bool ground = r->getMotionState() == MS_Ground && cs != CS_Wipeout && cs != CS_Reset;
    if (!c.have) {
        c.foreign = bot;
        c.pending = 0;
        c.stuck = 0;
        c.ridden = 0;
        Keep(c, m);
        return;
    }
    const tRiderStats& t = m->Totals;
    const bool fresh = t.SumTick < c.sumTick;
    if (!c.botRode && t.TotalPoints > c.score)
        c.score = t.TotalPoints;
    if (bot) {
        c.foreign = 1;
        c.pending = 0;
        c.stuck = 0;
        c.ridden = 0;
        Keep(c, m);
        return;
    }
    // In the air and on rails: what the trick in progress grew by (a new one from zero).
    if (m->CurTrickAirSec >= 0.0f && m->CurTrickAirSec != c.airSec)
        c.airTicks++;
    if (m->CurTrickRailslideDist >= 0.0f) {
        const float d = m->CurTrickRailslideDist;
        c.railCm += c.railDist >= 0.0f && d >= c.railDist ? d - c.railDist : d;
    }
    // The top speed is the snow's: in the air, on a rail and in a fall the game holds every rider to the same 120 km/h
    // (updateTerminalVelocity), which each long drop reaches.
    c.ridden = ground ? c.ridden + 1 : 0;
    if (c.ridden >= kTopTicks) {
        const t4Vector& v = r->mVelocity;
        const float speed = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        c.topCms = speed > c.topCms ? speed : c.topCms;
    }
    if (!c.foreign) {
        const int fell = Added(t.NumWipeouts + t.NumDeaths, c.numFalls, fresh);
        const int reset = cs == CS_Reset ? Added(t.NumResets, c.numResets, fresh) : 0;
        c.ubers += Added(t.NumUberTricks, c.numUbers, fresh);
        c.supers += Added(t.NumSuperUberTricks, c.numSupers, fresh);
        c.falls += fell;
        c.resets += reset;
        // A monster trick is named when it is landed, or in the air as a second spin begins: that one counts once its
        // trick is landed.
        c.pending |= named;
        if (Added(t.NumTricksLanded, c.numLanded, fresh)) {
            c.monsters |= c.pending;
            c.pending = 0;
        } else if (fell || reset || ground) {
            c.pending = 0;
        }
        // Touch Snow: the board gone, stopped, left lying (not the recovery meter's way out), then put back.
        const cRiderHandler* h = r->mRiderHandler;
        if (cs == CS_Wipeout) {
            const float speed2 = r->mVelocity.x * r->mVelocity.x + r->mVelocity.y * r->mVelocity.y
                                 + r->mVelocity.z * r->mVelocity.z;
            c.stuck = h && h->RiderState == cWipeoutControlState::kRS_Stuck && h->isYardsale() && h->RecoverPercent < 1.0f
                      && (c.stuck || speed2 < kSnowSpeed * kSnowSpeed);
        } else if (cs != CS_Reset || !h || !h->IsAutoReset || h->RecoverPercent >= 1.0f) {
            c.stuck = 0;
        } else if (reset) {
            c.snow += c.stuck;
            c.stuck = 0;
        }
    }
    if (ground)
        c.foreign = 0;
    Keep(c, m);
}

extern "C" void PcNetFeatTick(int slots, int t)
{
    if (!s.heat || s.closed)
        return;
    memset(s.named, 0, sizeof s.named);
    if (PcNetFreeRideOn()) {             // (the career's world too: One Long Line can be ridden in either)
        for (int i = 0; i < slots && i < kNetMaxSlots; i++) {
            Way& w = s.way[i];
            const int loc = PcNetFreeRideRiderLocation(s.rider[i], 0);
            int how = 0;
            const int starts = 1 + PcNetFreeRideStarts(s.rider[i], &how);
            if (loc < 0)
                continue;
            w.ticks++;
            w.bot += s.bot[i] != 0;
            if (loc == w.loc && starts == w.starts)
                continue;
            // the bot's ride is not the player's: at the gate, or over a tenth of the way, it carried the rider there
            const bool carried = how == kPcFreeRideByTransport || s.bot[i] || w.bot > w.ticks / 10;
            fprintf(stderr, "[feat] slot %d at location %d, tick %d, by %s\n", i, loc, t,
                    starts != w.starts ? "start" : carried ? "transport" : "ride");
            w.loc = loc;
            w.starts = starts;
            w.ticks = w.bot = 0;
            s.slot[i].told = -1;        // (the line with it)
        }
    }
    s.ticks++;
    for (int i = 0; i < slots && i < kNetMaxSlots; i++) {
        const Slot& c = s.slot[i];
        const bool news = c.told != News(c) || c.score / kPoints > c.toldScore / kPoints
                          || (c.topCms >= kFast && (int)c.topCms > c.toldTop);
        if (s.ticks % kMinute == 0 || (news && s.ticks - c.toldAt >= kSoon))
            Line(i);
    }
}

extern "C" void PcNetFeatLog(int slots, int last)
{
    if (!s.heat || s.closed || !s.ticks)
        return;
    s.closed = last;
    for (int i = 0; i < slots && i < kNetMaxSlots; i++)
        Line(i);
}
