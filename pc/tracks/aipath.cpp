// pc/tracks/aipath.cpp: SSX Tricky's AI path rules on imported tracks, its reset placement and its path switch (track
// import round R4; docs/tracks/TRICKY.md 27, COMPILER.md 24). Host build only.
//
// SSX 3 puts a reset rider back where it is: cRider::switchToResetPath picks a reset path near the rider and
// cAIPath_getResetPos lands 50 cm ahead of the rider's own path position. SSX Tricky (SLUS_203.26) lands ahead of it:
//  - its reset request (0x118f10) keeps a lead, the rider's speed (the length of its velocity, 0x119028) x 0.8003 s;
//  - its switchToResetPath (0x118c08) moves a probe that far along the rider's AI path (past the path's end, on along
//    the last segment), takes up to 6 reset paths near the probe (cPathSys::getNearResetPaths), skips one whose point
//    nearest the probe lies within 200 cm of its end (for every rider, where SSX 3 skips only for computers), scores
//    the others by the squared distance from the probe to that point plus that to the path's point 800 cm further on,
//    keeps the rider's own path when it scores best, and measures the path position at the probe;
//  - its getResetPos (0x196758) starts both bounds at that position, with no 50 cm: a jump zone over it raises the
//    upper bound to the zone's end, which wins when no reset zone moved the lower one (SSX 3's form starts both at the
//    position + 50, so its jump term never wins), so a reset inside a take-off's span lands past the take-off.
// A world whose behaviour member's rules word has kRuleResetAhead (the IR manifest's rider_rules.reset_in_place false)
// takes Tricky's placement through two hooks: track_reset_begin (cResetControl::gainFocus, the reset's start) records
// the lead, track_reset_path (cRider::switchToResetPath, halfway through the reset's fade) places the rider instead of
// SSX 3's code. The lead is kept per rider with the AI tick it was taken at, in the track's simulation page (round TN:
// the rollback set restores it), so a tick a rollback re-simulates reads the lead its own reset took.
//
// SSX (2000)'s placement (0x1071f0; docs/tracks/OG.md 14.3, 15.4) replaces it on a world whose rules word has
// kRuleResetOwnPath (rider_rules.reset_nearest_path false): no lead and no path search, the rider stays on its own AI
// path at its own path position, which 0x19c0b0 moves past a jump zone or to a reset zone's end / start by Tricky's
// rule (TrickyResetPos). Not ported: OG's start speed along the path (833 cm/s, gp-32432): SSX 3's reset puts the
// rider down from rest and gives its own boost (cResetControl::update).
//
// Tricky's path switch (0x118830) replaces SSX 3's on a world whose rules word has kRulePathWeights (rider_rules.
// path_scoring false): hook track_path_switch (cRider::checkAIPathSwitch). SSX 3's computers score a candidate by
// cComputer::scorePath (nearness, the difficulty bits, how few other computers use the path, a random term); Tricky's
// take the distance score SSX 3 gives its humans (the probe 800 cm ahead along the velocity, the path's point 800 cm
// on) less (100 - |weight - target|) x 23187.36 cm^2 (0x118b0c), the weight being the path's extra 100 (0-100; the
// compiler keeps it in the attributes' bits 16-23). The target is 50, Tricky's default and the value its skill roll
// falls back to (0x1189d8); its other targets (0 or 100 by the rider's place, a progress value and a mode word,
// 0x1188dc-0x118994) are not ported (TRICKY.md 27.4).
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "path/aipath.h"
#include "path/basepath.h"
#include "path/pathsys.h"

#include "../../host/plat/hostlog.h"
#include "sim.h"
#include "tracks.h"

extern char gPaths[];                       // the race's cPathSys (path/pathsys)
extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" float cPath_intersectPath(void* path, void* pos, void* out, void* dist, int flat);
extern "C" float cPath_intersectPath1(void* path, void* pos, void* out, void* dist, void* hint, int flat);
extern "C" float cPath_getLength(void* path);
extern "C" t4Vector cPath_getPathHeading(void* path, float param);
t4Vector PcTracksPathPos(void* path, int* inRange, float param) __asm__("cPath_getPathPos");
int PcTracksNearResetPaths(void* sys, void* pos, void** out, int maxOut) __asm__("cPathSys_getNearResetPaths__FPv");

namespace {

enum {
    kRiders = 6,                ///< cAI::Riders
    kLeads = 4,                 ///< leads kept per rider (the newest at or before a tick is read)
    kNearPaths = 6,             ///< 0x118d1c: the reset paths asked for
    kZoneEvents = 12            ///< cComputer::getPrewindCmd's event buffer (round TF2's bot jump)
};

const float kLeadSeconds = 0.800319493f;    ///< 0x119130: lui 0x3f4c, ori 0xe1bd (x the speed, cm/s)
const float kEndMargin = 200.0f;            ///< 0x118d74: a candidate's nearest point within this of its end: skipped
const float kResetSpeed = 833.3333f;         ///< SSX 2000's reset start (0x1071f0: gp-32432, 30 km/h), cm/s
const float kAhead = 800.0f;                ///< 0x118d94: the scored point and the aim point past the path position
const float kWeightScore = 23187.357f;      ///< 0x118b0c: lui 0x46b5, ori 0x26b7: cm^2 per point of weight match
const int kTargetWeight = 50;               ///< 0x11886c: the target weight (li s3, 50)
const int kWeightShift = 16;                ///< the attributes' bits 16-23: the weight (tools/tracks/paths.py)
const float kPrewindAhead = 50.0f;          ///< cComputer::getPrewindCmd: the jump held to PathParam + 50 cm

/** One reset's lead: the AI tick its reset began at and the distance along the AI path. */
struct Lead {
    int tick;
    float cm;
};

struct RiderLeads {
    int rider;                  ///< the rider's AI index + 1 (cRider::mAIIndex), 0: a free entry
    Lead lead[kLeads];          ///< by the tick, newest last
};

/**
 * Round TN: this file's part of the track's simulation page (pc/tracks/sim.h; it was a host global, keyed by the
 * rider's address): the rollback set restores it with the game's memory, the state hash covers it.
 */
struct Resets {
    RiderLeads r[kRiders];
};
typedef char ResetsFit[sizeof(Resets) <= kPcTracksSimResetBytes ? 1 : -1];  // (the page's layout: sim.h)

Resets& Sim()
{
    return *static_cast<Resets*>(PcTracksSimPart(kPcTracksSimReset));
}

/** The current AI tick (-1 outside a race). */
int AiTick()
{
    return SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : -1;
}

RiderLeads* Slot(cRider* rider, int make)
{
    const int key = rider->mAIIndex + 1;
    RiderLeads* r = Sim().r;
    for (int i = 0; i < kRiders; i++)
        if (r[i].rider == key)
            return &r[i];
    if (!make)
        return 0;
    for (int i = 0; i < kRiders; i++)
        if (!r[i].rider) {
            memset(&r[i], 0, sizeof r[i]);
            r[i].rider = key;
            for (int k = 0; k < kLeads; k++)
                r[i].lead[k].tick = -1;
            return &r[i];
        }
    return 0;
}

/** The lead of the reset that began last at or before AI tick @p tick (a rollback's discarded ticks are skipped). */
float LeadAt(cRider* rider, int tick)
{
    RiderLeads* s = Slot(rider, 0);
    float cm = 0.0f;
    int best = -1;
    for (int k = 0; s && k < kLeads; k++)
        if (s->lead[k].tick >= 0 && s->lead[k].tick <= tick && s->lead[k].tick >= best) {
            best = s->lead[k].tick;
            cm = s->lead[k].cm;
        }
    return cm;
}

float Dist2(const t4Vector& a, const t4Vector& b)
{
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

/**
 * Tricky's getResetPos (0x196758) on @p path at *@p param: both bounds start at *@p param; each event whose span holds
 * it moves them: a jump (Tricky 100, PE_Jump) raises the upper bound to its end, a reset zone's start (Tricky 103)
 * lowers the lower bound to its start, a reset zone's end (Tricky 105) raises the lower bound to its end. *@p param
 * becomes the upper bound when the lower one did not move, else the lower one.
 */
t4Vector TrickyResetPos(cAIPath* path, float* param)
{
    cPath* p = (cPath*)path;
    float at = *param, lo = at, hi = at;
    for (int i = 0; i < p->NumEvents; i++) {
        const tPathEventNode& e = p->Events[i];
        if (at < e.ParamStart || e.ParamEnd < at)
            continue;
        if (e.Type == PE_Jump)
            hi = e.ParamEnd > hi ? e.ParamEnd : hi;
        else if (e.Type == PE_ResetZoneStart)
            lo = e.ParamStart < lo ? e.ParamStart : lo;
        else if (e.Type == PE_ResetZoneEnd)
            lo = e.ParamEnd > lo ? e.ParamEnd : lo;
    }
    *param = lo == at ? hi : lo;
    return PcTracksPathPos(path, 0, *param);
}

} // namespace

/** Leaving a race: no leads kept (PcTracksRaceClear). */
extern "C" void PcTracksResetClear(void)
{
    PcTracksSimClear(kPcTracksSimReset);
}

/**
 * Hook track_reset_begin (cResetControl::gainFocus): a reset begins; on a world with Tricky's reset rule the rider's
 * lead (its speed x 0.8003 s, 0x118f10) is kept with the AI tick for track_reset_path.
 */
extern "C" void PcHook_track_reset_begin(cRider* rider)
{
    if (!rider || !PcTracksResetAhead())
        return;
    RiderLeads* s = Slot(rider, 1);
    if (!s)
        return;
    const t4Vector& v = rider->mVelocity;
    const int tick = AiTick();
    for (int i = 0; i < kLeads; i++)
        if (s->lead[i].tick >= tick)
            s->lead[i].tick = -1;               // a discarded future's (a rollback), or an earlier race's (a restart)
    int k = 0;                                  // the oldest slot
    for (int i = 1; i < kLeads; i++)
        if (s->lead[i].tick < s->lead[k].tick)
            k = i;
    s->lead[k].tick = tick;
    s->lead[k].cm = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z) * kLeadSeconds;
}

/**
 * Hook track_reset_end (cResetControl::update, as the reset hands the rider back to natural air): on a world with SSX
 * 2000's reset start (kRuleResetMoving) the rider resumes at 833.33 cm/s along its AI path's horizontal direction
 * (0x1071f0: 0x19ba80's direction at the path position, z 0, x gp-32432, given to the put-down 0x109448); its
 * vertical speed is kept. SSX 3's reset hands it over from rest.
 */
extern "C" void PcHook_track_reset_end(cRider* r)
{
    if (!r || !r->AIPath || !PcTracksResetMoving())
        return;
    const t4Vector d = cPath_getPathHeading(r->AIPath, r->PathParam);
    const float h = __builtin_sqrtf(d.x * d.x + d.y * d.y);
    if (!(h > 0.0f))
        return;
    r->mVelocity.x = d.x / h * kResetSpeed;
    r->mVelocity.y = d.y / h * kResetSpeed;
    HostLog("tracks", "rider %d: the reset starts it at %.0f cm/s toward (%.3f, %.3f), path position %.0f", r->mAIIndex,
            kResetSpeed, d.x / h, d.y / h, r->PathParam);
}

/**
 * Hook track_reset_path (cRider::switchToResetPath): on a world with Tricky's reset rule, Tricky's switchToResetPath
 * (0x118c08) and its getResetPos (0x196758) place the rider: AIPath, PathParam, PathPos, PathDistXY, IntersectPos and
 * PrevPathParam as SSX 3's code leaves them for cResetControl::update's putAt. On a world with SSX 2000's rule
 * (kRuleResetOwnPath) the rider keeps its AI path and path position, moved as getResetPos moves it (0x19c0b0).
 * @return 1 (placed: SSX 3's code skipped), 0 (SSX 3's rule)
 */
extern "C" int PcHook_track_reset_path(cRider* r)
{
    if (!r || !(PcTracksResetAhead() || PcTracksResetOwnPath()))
        return 0;
    cAIPath* cur = r->AIPath;
    if (!cur)
        return 1;                               // as SSX 3's: no AI path, no placement
    if (PcTracksResetOwnPath()) {
        // SSX 2000's 0x1071f0: its own path at its own path position (+692), moved by 0x19c0b0; aimed 800 cm on
        r->PrevPathParam = r->PathParam;
        r->IntersectPos = PcTracksPathPos(cur, 0, r->PathParam + kAhead);
        r->PathPos = TrickyResetPos(cur, &r->PathParam);
        return 1;
    }
    // the probe: the lead along the AI path from the rider's path position, on along the last segment past its end
    const float lead = LeadAt(r, AiTick()), len = cPath_getLength(cur), to = r->PathParam + lead;
    t4Vector probe;
    if (to <= len) {
        probe = PcTracksPathPos(cur, 0, to);
    } else {
        t4Vector dir = cPath_getPathHeading(cur, len), end = PcTracksPathPos(cur, 0, len);
        float over = to - len;
        probe = end;
        probe.x += dir.x * over;
        probe.y += dir.y * over;
        probe.z += dir.z * over;
    }
    void* paths[kNearPaths];
    int n = PcTracksNearResetPaths(gPaths, &probe, paths, kNearPaths);
    cAIPath* best = 0;
    float bestD = 1e37f;
    for (int i = 0; i < n; i++) {
        t4Vector near;
        float dist;
        float at = cPath_intersectPath(paths[i], &probe, &near, &dist, 1);
        if (cPath_getLength(paths[i]) - kEndMargin < at)
            continue;
        t4Vector ahead = PcTracksPathPos(paths[i], 0, at + kAhead);
        float d = Dist2(probe, ahead) + Dist2(probe, near);
        if (d < bestD) {
            bestD = d;
            best = (cAIPath*)paths[i] == cur ? 0 : (cAIPath*)paths[i];
        }
    }
    if (best)
        r->AIPath = best;
    r->mAIPathHint->NodeID = -1;
    float at = cPath_intersectPath1(r->AIPath, &probe, &r->PathPos, &r->PathDistXY, r->mAIPathHint, 1);
    r->PathParam = at;
    r->PrevPathParam = at;
    r->IntersectPos = PcTracksPathPos(r->AIPath, 0, at + kAhead);
    r->PathPos = TrickyResetPos(r->AIPath, &r->PathParam);
    return 1;
}

extern "C" int cPathSys_getNearAIPaths(void* tree, void* pos, cAIPath** out, int maxOut, int a4);

/**
 * Hook track_path_switch (cRider::checkAIPathSwitch): Tricky's path switch (0x118830). The probe lies 800 cm ahead
 * along the rider's velocity; of up to 6 AI paths near it (the rider's own skipped when @p keep), one whose point
 * nearest the probe lies within 200 cm of its end is skipped; the others score the squared distance from the probe to
 * the path's point 800 cm past that point plus the squared distance from the rider to that point, a computer's less
 * its weight bonus; the lowest wins; the rider's own path winning keeps it.
 * @return 1 (switched or kept: SSX 3's code skipped), 0 (SSX 3's rule)
 */
extern "C" int PcHook_track_path_switch(cRider* r, int keep)
{
    if (!r || !PcTracksPathWeights())
        return 0;
    const bool computer = r->isComputer();
    const t4Vector& v = r->mVelocity;
    float len = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
    t4Vector probe = r->mPosition;
    if (len > 0.0f) {
        probe.x += v.x * (kAhead / len);
        probe.y += v.y * (kAhead / len);
        probe.z += v.z * (kAhead / len);
    }
    cAIPath* paths[kNearPaths];
    int n = cPathSys_getNearAIPaths(gPaths, &probe, paths, kNearPaths, 0);
    cAIPath* best = 0;
    float bestD = 1e37f;
    for (int i = 0; i < n; i++) {
        if (paths[i] == r->AIPath && keep)
            continue;
        t4Vector near;
        float dist;
        float at = cPath_intersectPath(paths[i], &probe, &near, &dist, 1);
        if (cPath_getLength(paths[i]) - kEndMargin < at)
            continue;
        t4Vector ahead = PcTracksPathPos(paths[i], 0, at + kAhead);
        float d = Dist2(probe, ahead) + Dist2(r->mPosition, near);
        if (computer) {
            int w = (paths[i]->PathAttributes >> kWeightShift) & 0xFF, off = w - kTargetWeight;
            d -= (float)(100 - (off < 0 ? -off : off)) * kWeightScore;
        }
        if (d < bestD) {
            bestD = d;
            best = paths[i] == r->AIPath ? 0 : paths[i];
        }
    }
    if (best) {
        r->AIPath = best;
        r->mAIPathHint->NodeID = -1;
        float at = cPath_intersectPath1(best, &r->mPosition, &r->PathPos, &r->PathDistXY, r->mAIPathHint, 1);
        r->PathParam = at;
        r->IntersectPos = PcTracksPathPos(best, 0, at + kAhead);
        r->PrevPathParam = at;
    }
    return 1;
}

/**
 * Round TF2: the input bot's jump on an imported track (pc/net/netglue.cpp PcNetGlueBot: the development autopilot
 * and the server's bot for an absent human). The bot jumped only after two seconds slow, so it rode off every lip
 * without an ollie (Merquery's sewer gap, docs/tracks/OG.md 25.3). It now holds Cross through the course's own jump
 * zones as SSX 3's computers do: cComputer::jumpSetupCruise presses at a jump event's start and getPrewindCmd holds
 * while a PE_Jump of the rider's AI path lies in PrevPathParam .. PathParam + 50 cm, so the release, the ollie, comes
 * at the zone's end (the lip). The zones are the source game's AI path jumps (SSX 2000's event 14, Tricky's 100).
 * Reads the rider's path state after the previous tick (simulated state): no state of its own.
 * @param r the bot's rider
 * @return 1 while the bot holds the jump for a zone, 0 off an imported track or outside every zone
 */
extern "C" int PcTracksBotJump(struct cRider* r)
{
    if (!PcTracksActive() || !r || !r->AIPath)
        return 0;
    tPathEventNode ev[kZoneEvents];
    const int n = r->AIPath->getEventsInRange(r->PrevPathParam, r->PathParam + kPrewindAhead, ev, kZoneEvents);
    int zone = -1;
    for (int i = 0; i < n && zone < 0; i++)
        if (ev[i].Type == PE_Jump)
            zone = i;
    // The log only (SSX3_TRACK_RACE_STATS=1): a line when a rider's hold begins; no simulated state
    static int sLog = -1, sHeld[kRiders];
    if (sLog < 0) {
        const char* e = getenv("SSX3_TRACK_RACE_STATS");
        sLog = e && !strcmp(e, "1");
    }
    const int k = r->mAIIndex >= 0 && r->mAIIndex < kRiders ? r->mAIIndex : 0;
    if (sLog && zone >= 0 && !sHeld[k])
        HostLog("tracks", "bot: rider %d holds the jump for a zone %.0f-%.0f cm along its AI path (at %.0f, AI tick "
                "%d)", k, ev[zone].ParamStart, ev[zone].ParamEnd, r->PathParam,
                SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : -1);
    sHeld[k] = zone >= 0;
    return zone >= 0;
}
