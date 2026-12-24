// pc/tracks/catchup.cpp: SSX Tricky's AI catch-up on imported tracks, in place of SSX 3's rubber band (track import
// round R4C; docs/tracks/TRICKY.md 29, COMPILER.md 28). Host build only.
//
// SSX 3's cComputer::getControlCmd moves a computer's time scale (mTimeScale, the factor on its physics' time step)
// toward cComputer::setupWarp's warp by at most 1/1200 a tick. setupWarp measures the gap to the computer's rival (the
// first human) as the difference of their distances left and, past the difficulty's thresholds, returns
// 0.909 / (gap / mRubberBandAhead) (no lower bound) or a speed-up; riders 2-5 slow down only. SSX Tricky
// (SLUS_203.26) has the same two steps with its own rule:
//  - its computer's getControlCmd (0x1384b8) calls its setupWarp (0x13a0f0), then the time scale's step (0x11cff0,
//    rider +300) of 0.008446 a tick;
//  - its setupWarp measures the gap in the world: rel = -(the rival's offset from the computer, horizontal, along the
//    computer's AI path heading) (the race manager's distance and direction table 0x115a80, the heading 0x118090:
//    from the path point to the path's point 800 cm on); rel below the behind threshold k (negative) gives
//    ((rel - k) / k + 1) x 1.135985, above the ahead threshold k2 gives 2.048727 / (rel - k2), else 1, clamped to
//    0.700055 - 1.502260;
//  - the rivals and thresholds (0x115100, every 6th race manager tick): in a race (game modes PRACTICE_RACE 2, a
//    single event, and CIRCUIT_RACE 4) the computers, in place order, are dealt to the humans, in place order, in
//    blocks of riders / humans. A computer ahead of its human in place gets an ahead threshold from its rider slot's
//    table, plus the course's offset x a difficulty factor, plus, while the human's best progress is under the
//    course's early distance, that progress x (1 - the difficulty's early share); one behind its human gets the
//    slot's behind threshold plus the same offset, none while the human is within the early distance. The other
//    threshold is the course length (never reached).
// The course's early distance and offset (0x115100's switch on the course index, jump table 0x3650e0) come with the
// world (the behaviour member's version 13, the IR manifest's catch_up); the tables and factors are Tricky's code's.
// SSX 3's game path picks the mode: a world circuit is CIRCUIT_RACE, a single event PRACTICE_RACE; a multiplayer
// (online) race keeps SSX 3's rule, which has no warp there (Tricky has no online play). The difficulty is SSX 3's
// race difficulty (the profile's, 0-2, as setIndividualRiderDifficulty takes it) for Tricky's three.
//
// The rivals and thresholds are kept by the AI tick they were set at (hook tick_input, through PcTracksTickInput,
// every 6th tick), in the track's simulation page (round TN: the rollback set restores it, the state hash covers it),
// so a tick a rollback re-simulates reads the ones its own ticks set; the warp itself keeps no state (the time scale
// is the rider's).
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/beintnewrace.h"
#include "be/beintplayer.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "path/trackpath.h"

#include "../../host/plat/hostlog.h"
#include "sim.h"
#include "tracks.h"

t4Vector PcTracksPathPos(void* path, float param, int* inRange = 0) __asm__("cPath_getPathPos");
extern "C" void* cBE_getBE();
void* PcTracksBEInterface(void* be, int kind) __asm__("cBE_getInterface__Fv");

namespace {

enum {
    kRiders = 6,                ///< cAI::Riders
    kEvery = 6,                 ///< 0x115120: the race manager's tick % 6: the rivals' and thresholds' update
    kRing = 4,                  ///< updates kept (round TN: in the simulation page, which rollback restores)
    kModes = 2,                 ///< PRACTICE_RACE (a single event), CIRCUIT_RACE
    kLevels = 3,                ///< the difficulty's values
    kNoRivals = kModes          ///< ModeRow: an event with no rivals
};

const float kWarpUp = 1.1359849f;           ///< 0x13a16c: lui 0x3f91, ori 0x67f4
const float kWarpDown = 2.0487268f;         ///< 0x13a1a0: lui 0x4003, ori 0x1e57
const float kWarpMin = 0.700054765f;        ///< 0x13a1cc: lui 0x3f33, ori 0x36ca
const float kWarpMax = 1.50225973f;         ///< 0x13a1d8: lui 0x3fc0, ori 0x4a0c
const float kWarpStep = 0.00844634138f;     ///< 0x11cff0: lui 0x3c0a, ori 0x6286, the time scale's step a tick
const float kHeadingAhead = 800.0f;         ///< 0x118120: lui 0x4448, the heading's point past the path position

/** 0x365060 / 0x365090: the behind thresholds by rider slot (cm), PRACTICE_RACE / CIRCUIT_RACE. */
const float kBehind[kModes][kRiders] = {
    {-800.169678f, -1101.80322f, -1415.93469f, -1809.32983f, -3506.75391f, -3911.97998f},
    {-1869.04358f, -2147.75439f, -2427.93994f, -2937.53174f, -3560.37671f, -4086.20752f}};
/** 0x365078 / 0x3650a8: the ahead thresholds by rider slot (cm). */
const float kAheadOf[kModes][kRiders] = {
    {6030.36328f, 5509.68652f, 5008.21973f, 5000.68262f, 4017.698f, 1508.16052f},
    {5014.83936f, 4519.08154f, 4034.01294f, 4097.28467f, 3029.93384f, 2022.42322f}};
/** 0x115848-0x115888 (G+11028) / 0x1157c0-0x115800 (G+11020): the course offset's factor by difficulty. */
const float kOffsetFactor[kModes][kLevels] = {{0.600728989f, 0.400650591f, 0.350134104f},
                                              {0.600117445f, 0.399999619f, 0.350523859f}};
/** The same sites: the share of the human's early progress the ahead threshold does not get (1 - it is added). */
const float kEarlyShare[kLevels] = {1.0f, 0.5f, 0.0f};

/** One update: whether it is kept, the AI tick it was made at, each rider's rival (-1 none) and thresholds. */
struct Update {
    int live;
    int tick;
    signed char rival[kRiders];
    float behind[kRiders], ahead[kRiders];
};

/** Round TN: this file's part of the track's simulation page (pc/tracks/sim.h; it was a host global). */
struct Catch {
    Update u[kRing];
};
typedef char CatchFits[sizeof(Catch) <= kPcTracksSimCatchupBytes ? 1 : -1];  // (the page's layout: sim.h)
Catch& Sim()
{
    return *static_cast<Catch*>(PcTracksSimPart(kPcTracksSimCatchup));
}

/** The current AI tick (-1 outside a race). */
int AiTick()
{
    return SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : -1;
}

/** The update made last at or before AI tick @p tick, or 0. */
const Update* At(int tick)
{
    const Update* best = 0;
    for (int i = 0; i < kRing; i++)
        if (Sim().u[i].live && Sim().u[i].tick <= tick && (!best || Sim().u[i].tick > best->tick))
            best = &Sim().u[i];
    return best;
}

/**
 * The mode's row: 0 PRACTICE_RACE (a single event race), 1 CIRCUIT_RACE (a world circuit race), kNoRivals (another
 * event: Tricky's Showoff and Freeride modes give no rival, 0x1159d0), or -1: a multiplayer race keeps SSX 3's rule.
 */
int ModeRow()
{
    if (cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_MULTIPLAYER)
        return -1;
    if (cBENewRaceInterface_newRace.cGameMode != kGAMEMODE_RACE)
        return kNoRivals;
    return cBENewRaceInterface_newRace.cGamePath == kGAMEPATH_WORLDCIRCUIT ? 1 : 0;
}

/** SSX 3's race difficulty (cComputer::updateRiderDifficulty's), 0-2. */
int Level()
{
    cBENewPlayerInterface* be = (cBENewPlayerInterface*)PcTracksBEInterface(cBE_getBE(), 1);
    int level = be ? be->getDifficultyLevel(cBENewRaceInterface_newRace.cGameMode == 0) : 1;
    return level < 0 ? 0 : level >= kLevels ? kLevels - 1 : level;
}

/** A rider's best progress from its track path's start (Tricky's rider +888, the best of +884), cm. */
float BestProgress(cRider* r)
{
    cTrackPath* t = r->TrackPath;
    float p = t ? t->BaseDistanceLeft - r->MinDistanceLeft : 0.0f;
    return p > 0.0f ? p : 0.0f;
}

/** Tricky's 0x115100 in a race: each computer's rival and thresholds into @p u. */
void Assign(cAI* ai, int n, Update* u)
{
    const int mode = ModeRow(), level = Level();
    int order[kRiders], humans[kRiders], comps[kRiders], nh = 0, nc = 0;
    for (int i = 0; i < n; i++)
        order[i] = i;
    for (int i = 1; i < n; i++)         // by place (SSX 3's RaceRanking; Tricky's +272 by its progress sort)
        for (int k = i; k > 0 && ai->Riders[order[k]]->RaceRanking < ai->Riders[order[k - 1]]->RaceRanking; k--) {
            int t = order[k];
            order[k] = order[k - 1];
            order[k - 1] = t;
        }
    for (int i = 0; i < n; i++) {
        if (ai->Riders[order[i]]->isHuman())
            humans[nh++] = order[i];
        else
            comps[nc++] = order[i];
    }
    if (mode < 0 || !nh || n < 2)
        return;                         // 0x115120: fewer than 2 riders or no human: as it was
    if (mode == kNoRivals) {
        for (int i = 0; i < n; i++)
            u->rival[i] = -1;           // 0x1159d0: no rival in another mode
        return;
    }
    const float early = PcTracksCatchupEarly(), offset = PcTracksCatchupOffset() * kOffsetFactor[mode][level];
    const int block = n / nh;
    for (int c = 0, h = 0; c < nc; c++) {
        cRider* cr = ai->Riders[comps[c]];
        cRider* hr = ai->Riders[humans[h]];
        const int slot = comps[c];
        const float best = BestProgress(hr);
        float len = hr->TrackPath ? hr->TrackPath->BaseDistanceLeft : 0.0f;
        if (len <= 0.0f)
            len = 1.0f;                 // 0x1155d0: a course length not above 0 counts as 1
        u->rival[slot] = (signed char)humans[h];
        u->ahead[slot] = len;
        u->behind[slot] = -len;
        if (cr->RaceRanking < hr->RaceRanking) {
            float k2 = kAheadOf[mode][slot];
            k2 = k2 < 0.0f ? len : k2 + offset;
            u->ahead[slot] = k2 + (best < early ? best * (1.0f - kEarlyShare[level]) : 0.0f);
        } else if (!(best < early)) {
            float k = kBehind[mode][slot];
            u->behind[slot] = 0.0f < k ? -len : k + offset;
        }
        if ((c + 1) % block == 0)
            h++;                        // 0x1159c4: the next human after a block of computers
        if (h >= nh)
            h = nh - 1;
    }
}

} // namespace

/** Leaving a race: no updates kept (PcTracksRaceClear). */
extern "C" void PcTracksCatchupClear(void)
{
    PcTracksSimClear(kPcTracksSimCatchup);
}

/**
 * Tricky's rivals and thresholds every 6th AI tick (hook tick_input, through PcTracksTickInput; a re-simulated tick
 * replaces the updates of the ticks after it).
 * @param ai the race's AI
 */
extern "C" void PcTracksCatchupTick(cAI* ai)
{
    const int tick = AiTick();
    if (!ai || !PcTracksCatchup() || tick < 0 || tick % kEvery)
        return;
    const Update* prev = At(tick - 1);
    Update u;
    if (prev)
        u = *prev;                      // fewer than 2 riders or no human: the last update stands (0x115120)
    else {
        memset(&u, 0, sizeof u);
        for (int i = 0; i < kRiders; i++)
            u.rival[i] = -1;            // 0x116f20: no rival until the first update
    }
    u.live = 1;
    u.tick = tick;
    int n = ai->NumberOfRidersAllocated < kRiders ? ai->NumberOfRidersAllocated : kRiders;
    for (int i = 0; i < n; i++)
        if (!ai->Riders[i])
            n = i;
    Assign(ai, n, &u);
    for (int i = 0; i < kRing; i++)
        if (Sim().u[i].live && Sim().u[i].tick >= tick)
            Sim().u[i].live = 0;       // a discarded future's (a rollback), or an earlier race's (a restart)
    int k = 0;                          // a free slot, else the oldest
    for (int i = 1; i < kRing && Sim().u[k].live; i++)
        if (!Sim().u[i].live || Sim().u[i].tick < Sim().u[k].tick)
            k = i;
    Sim().u[k] = u;
}

/**
 * Hook track_warp (cComputer::getControlCmd): on a world with Tricky's catch-up, Tricky's setupWarp (0x13a0f0) and
 * its time scale step (0x11cff0) in place of SSX 3's.
 * @return 1 (the time scale set: SSX 3's rubber band skipped), 0 (SSX 3's rule)
 */
extern "C" int PcHook_track_warp(cRider* r)
{
    if (!r || !PcTracksCatchup() || ModeRow() < 0)
        return 0;
    cAI* ai = SSXApp->Game->AI;
    const Update* u = At(AiTick());
    int slot = -1;
    for (int i = 0; i < kRiders && slot < 0; i++)
        if (ai->Riders[i] == r)
            slot = i;
    float warp = 1.0f;
    const int rival = u && slot >= 0 ? u->rival[slot] : -1;
    if (rival >= 0 && ai->Riders[rival] && r->AIPath) {
        cRider* h = ai->Riders[rival];
        const t4Vector ahead = PcTracksPathPos(r->AIPath, r->PathParam + kHeadingAhead);
        float hx = ahead.x - r->PathPos.x, hy = ahead.y - r->PathPos.y;
        if (hx == 0.0f && hy == 0.0f)
            hx = 1.0f;                  // 0x118214: the two points meet: heading 0
        const float dx = h->mPosition.x - r->mPosition.x, dy = h->mPosition.y - r->mPosition.y;
        const float rel = -(dx * hx + dy * hy) / __builtin_sqrtf(hx * hx + hy * hy);
        const float k = u->behind[slot], k2 = u->ahead[slot];
        if (rel < k)
            warp = ((rel - k) / k + 1.0f) * kWarpUp;
        else if (k2 < rel)
            warp = 1.0f / (rel - k2) * kWarpDown;
        if (warp < kWarpMin)
            warp = kWarpMin;
        else if (kWarpMax < warp)
            warp = kWarpMax;
    }
    float cur = r->mTimeScale;
    if (warp + kWarpStep < cur)
        warp = cur - kWarpStep;
    else if (cur < warp - kWarpStep)
        warp = cur + kWarpStep;
    r->mTimeScale = warp;
    return 1;
}
