// pc/tracks/race.cpp: race logic for imported tracks that SSX 3 has no native form for (track import round T3A;
// notes/tracks/COMPILER.md 8, PLAN.md 4.3 and 4.5). Host build only.
//
// 1. Reset volumes. A compiled world may carry a behaviour member, data/worlds/<world>.beh (tools/tracks/compile.py),
//    next to its .sdb / .ssb. It lists oriented boxes: a rider whose position is inside one resets, as SSX 3's own
//    reset surfaces do (cRider::checkForReset, here with eAR_Scripted: the scripts' reset kind). Only what has no
//    native form comes here: a reset patch is the patch flag 0x02 (m_sSurfaceFlags, the game's own), but SSX 3's
//    surface table has no reset surface (IsResetSurface is 0 in all its rows) for a collision object to use, and a
//    trigger with no collision (Tricky's ResetZone planes) needs a world script. So Tricky's reset objects (the
//    ResetZones, the rivers, the reset crowd stands: COMPILER.md 8) are volumes.
//    - It is part of the simulation. It keeps no state: every AI tick (hook tick_input, before cAI::update, also on
//      a tick rollback re-simulates) it reads the riders' positions and motion states, and a rider already resetting
//      (motion state 3) or past the finish line is left alone. The test is float32 dot products only.
//    - The member is read once, when the dev selector picks the world (PcTracksDevGameStart); a world without one
//      (retail, T0-T2 worlds) has no volumes and the tick does nothing.
// 2. Behaviours (round T5A; COMPILER.md 11, TRICKY.md 13): the member's version 2 adds Tricky's object behaviours.
//    - Forces (the boost nodes): a rider inside a box gains dir * (target - v . dir) * rate / 60 a tick when that gap
//      is positive (cm/s; Tricky's 60 Hz frame = SSX 3's AI tick, so the rate needs no scaling). A ZBoost box acts
//      only below its target height: it stops the horizontal motion, and within `snap` of the target the rider is
//      moved up to it (cRider::transport, the game's own teleport). Stateless: positions and velocities only.
//    - Toggles (the doors): a rider inside a trigger box hides the door and turns its collision off, by clearing the
//      state bits of its instance records (m_iFlags: 3 drawn, 0x20 / 0x40 collides). Those records are the state: they
//      are game memory (the rollback set), and cWorld::resetMap restores them on a restart.
//    - The lap gate: the finish line counts on the last of `passes` passes. A rider's distance left (hooks
//      track_path_init and track_path_dist, in cRider::initPath and cRider_checkTrackPathEvents) carries the laps it
//      has still to ride; the count is recomputed every tick from the lowest distance left so far (MinDistanceLeft, a
//      rider field) and the distance just measured, so the race position, the AI's catch-up and the results'
//      estimates count laps, and the path events (the finish) fire on the last lap only, where the offset is 0.
// 3. The development autopilot, SSX3_TRACK_AUTOPILOT=1 (a test switch, not a setting; COMPILER.md 8): the local human's
//    pad comes from pc/net's input bot (PcNetGlueBot: the stick toward the AI path ahead, tuck, a jump when slow) in a
//    descriptor race (SSX3_RACE: the bot's values become the device pad that pc/net/race.cpp samples). Off by default;
//    it never runs in a retail path.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "be/beintnewrace.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "input/inputpad.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldview.h"

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../../host/plat/perf.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int PcNetGlueBot(struct cGame* game, int rider, float* v);   // pc/net/netglue.cpp

namespace {

/** An oriented box: centre and three half-extent vectors (cm, world space). */
struct ResetVolume {
    float centre[3];
    float axis[3][3];
    float axisLen2[3];      ///< axis[k] . axis[k]: the point is inside when |d . axis[k]| <= this for all k
    unsigned int group;     ///< a reset volume: the toggle group whose opening turns it off (a door's), or kNoGroup
};

/** A force box (a boost node): the box, a unit direction, the target speed along it, the rate, a ZBoost's height. */
struct Force {
    ResetVolume box;
    float dir[3];
    float target;           ///< cm/s along dir
    float rate;             ///< 1/s: the share of the gap closed per second
    unsigned int flags;     ///< kForceFlat, kForceSnap, kForceHold
    float zTarget;          ///< kForceSnap: the height it lifts to (world z, cm)
    float snap;             ///< kForceSnap: within this below zTarget the rider is moved to it (cm)
};

/** A toggle's trigger box and its group; a toggle target: an instance handle, its group and actions. */
struct Trigger {
    ResetVolume box;
    unsigned int group;
};
struct Target {
    unsigned int handle;    ///< index << 8 | section, as the world cache's tables are indexed
    unsigned int group;
    unsigned int actions;   ///< kActHide, kActNoCollision
};

enum {
    kMaxVolumes = 512,      ///< more than any Tricky world's reset objects (Elysium 256)
    kMaxForces = 128,       ///< Megaplex 42
    kMaxTriggers = 128,     ///< Megaplex 16
    kMaxTargets = 64,       ///< Megaplex 12 (6 doors, each drawn + its collision carrier)
    kBehVersion = 2,        ///< 1 (T3A): reset volumes only, still read
    kBehHeader = 32,
    kNoGroup = -1,
    kRiderResetting = 3,    ///< cRider motion state 3: the reset (cRider::checkForReset sets it)
    kForceFlat = 1,
    kForceSnap = 2,
    kForceHold = 4,         ///< LapBoost: the horizontal motion damped (kHoldDamp a tick) and pulled to the box's axis
    kActHide = 1,
    kActNoCollision = 2,
    kInstDrawn = 3,         ///< m_iFlags: both bits set = drawn (cSSXApp's visOk)
    kInstCollides = 0x60,   ///< m_iFlags: a static box (0x20) or an active node (0x40) (terrainIntersect)
    kNoticeTicks = 180      ///< how long a lap call-out stays (3 s)
};
const float kHoldDamp = 0.92f;  ///< LapBoost's own velocity damping (TRICKY.md 13.2)

struct RaceState {
    int count;
    ResetVolume vol[kMaxVolumes];
    int nForces, nTriggers, nTargets;
    Force force[kMaxForces];
    Trigger trigger[kMaxTriggers];
    Target target[kMaxTargets];
    int lapPasses;          ///< 0: no lap gate
    float lapLength;        ///< cm a lap adds to the distance left
    int resets;             ///< resets the volumes started since the world was picked (the log line)
    int snaps, opened;      ///< the log lines: ZBoost moves, door instances changed
    int lapShown[6];        ///< presentation only: the lap count each rider was last logged / called out at
    int noticeTick;         ///< presentation only: the AI tick the call-out was shown (0: none)
    char notice[24];
    int autopilot;          ///< SSX3_TRACK_AUTOPILOT, read once
    int autopilotRead;
} sRace;

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Le32(const unsigned char* p)
{
    return (unsigned int)p[0] | (unsigned int)p[1] << 8 | (unsigned int)p[2] << 16 | (unsigned int)p[3] << 24;
}

float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int SameName(const char* a, const char* b)
{
    for (; *a && *b; a++, b++) {
        char x = *a >= 'A' && *a <= 'Z' ? (char)(*a + 32) : *a, y = *b >= 'A' && *b <= 'Z' ? (char)(*b + 32) : *b;
        if (x != y)
            return 0;
    }
    return *a == *b;
}

/**
 * Finds member @p want in the BIGF big @p path (through the overlay): its offset and size. @return 1 when found.
 */
int FindMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (SameName((const char*)dir + at, want)) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

/** Reads an oriented box (12 f32) at @p p into @p v. */
void ReadBox(const unsigned char* p, ResetVolume& v)
{
    for (int k = 0; k < 3; k++)
        v.centre[k] = LeF(p + 4 * k);
    for (int a = 0; a < 3; a++) {
        for (int k = 0; k < 3; k++)
            v.axis[a][k] = LeF(p + 12 + 12 * a + 4 * k);
        v.axisLen2[a] = v.axis[a][0] * v.axis[a][0] + v.axis[a][1] * v.axis[a][1] + v.axis[a][2] * v.axis[a][2];
    }
}

} // namespace

/**
 * Reads world @p world's behaviour member from the big at overlay path @p path (PcTracksDevGameStart, once the world
 * is picked). A world without one has no volumes; a malformed one stops the game (HostFatal), as the selector does.
 * Layout (little-endian; COMPILER.md 8, 11): version 1: "PCTB", u32 1, u32 volume count, the volumes (f32 centre[3],
 * f32 axis[3][3], half extents in cm). Version 2: "PCTB", u32 2, u32 counts of the reset volumes, forces, toggle
 * triggers and toggle targets, u32 lap passes, f32 lap length; then the volumes (a box, u32 toggle group); the forces
 * (a box, f32 dir[3], target, rate, u32 flags, f32 zTarget, snap); the triggers (a box, u32 group); the targets (u32
 * handle, group, actions).
 */
extern "C" void PcTracksRaceLoad(const char* world, const char* path)
{
    char want[48];
    unsigned int off = 0, len = 0;
    PcTracksRaceClear();
    snprintf(want, sizeof want, "data/worlds/%s.beh", world);
    if (!FindMember(path, want, &off, &len)) {
        HostLog("tracks", "%s: no behaviour member (no reset volumes)", world);
        return;
    }
    static unsigned char buf[kBehHeader + kMaxVolumes * 52 + kMaxForces * 80 + kMaxTriggers * 52 + kMaxTargets * 12];
    unsigned int ver = 0;
    if (len < 12 || len > sizeof buf || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTB", 4) != 0 || ((ver = Le32(buf + 4)) != 1 && ver != kBehVersion) ||
        (ver == kBehVersion && len < kBehHeader))
        HostFatal("tracks", "%s: %s is not a version-1 or -%d behaviour member: recompile the track "
                  "(tools/tracks/compile.py)",
                  world, want, kBehVersion);
    unsigned int n = Le32(buf + 8), nf = 0, nt = 0, ng = 0, passes = 0;
    float lap = 0.0f;
    const unsigned char* p = buf + 12;
    unsigned int vsize = 48;
    if (ver == kBehVersion) {
        vsize = 52;
        nf = Le32(buf + 12);
        nt = Le32(buf + 16);
        ng = Le32(buf + 20);
        passes = Le32(buf + 24);
        lap = LeF(buf + 28);
        p = buf + kBehHeader;
    }
    if (n > kMaxVolumes || nf > kMaxForces || nt > kMaxTriggers || ng > kMaxTargets || passes > 16 ||
        (passes && !(lap > 0.0f)) || len != (unsigned int)(p - buf) + vsize * n + 80 * nf + 52 * nt + 12 * ng)
        HostFatal("tracks", "%s: %s: %u volumes, %u forces, %u triggers, %u targets, %u passes in %u bytes", world,
                  want, n, nf, nt, ng, passes, len);
    for (unsigned int i = 0; i < n; i++, p += vsize) {
        ReadBox(p, sRace.vol[i]);
        sRace.vol[i].group = vsize == 52 ? Le32(p + 48) : (unsigned int)kNoGroup;
    }
    for (unsigned int i = 0; i < nf; i++, p += 80) {
        Force& f = sRace.force[i];
        ReadBox(p, f.box);
        for (int k = 0; k < 3; k++)
            f.dir[k] = LeF(p + 48 + 4 * k);
        f.target = LeF(p + 60);
        f.rate = LeF(p + 64);
        f.flags = Le32(p + 68);
        f.zTarget = LeF(p + 72);
        f.snap = LeF(p + 76);
    }
    for (unsigned int i = 0; i < nt; i++, p += 52) {
        ReadBox(p, sRace.trigger[i].box);
        sRace.trigger[i].group = Le32(p + 48);
    }
    for (unsigned int i = 0; i < ng; i++, p += 12) {
        sRace.target[i].handle = Le32(p);
        sRace.target[i].group = Le32(p + 4);
        sRace.target[i].actions = Le32(p + 8);
    }
    sRace.count = (int)n;
    sRace.nForces = (int)nf;
    sRace.nTriggers = (int)nt;
    sRace.nTargets = (int)ng;
    sRace.lapPasses = (int)passes;
    sRace.lapLength = lap;
    HostLog("tracks", "%s: %d reset volume(s), %d force(s), %d toggle trigger(s) for %d instance(s), lap gate %d "
            "pass(es) of %.0f cm", world, sRace.count, sRace.nForces, sRace.nTriggers, sRace.nTargets,
            sRace.lapPasses, sRace.lapLength);
}

/** Leaving the track (PcTracksLeave): no volumes until the next world is picked. */
extern "C" void PcTracksRaceClear(void)
{
    if (sRace.count || sRace.resets || sRace.nForces || sRace.nTargets)
        HostLog("tracks", "behaviours: %d reset(s), %d ZBoost move(s), %d door instance(s) opened this visit",
                sRace.resets, sRace.snaps, sRace.opened);
    sRace.count = sRace.nForces = sRace.nTriggers = sRace.nTargets = sRace.lapPasses = 0;
    sRace.lapLength = 0.0f;
    sRace.resets = sRace.snaps = sRace.opened = 0;
}

namespace {

/** Whether position @p p (cm) is inside volume @p v. */
int Inside(const ResetVolume& v, const float* p)
{
    float d[3] = {p[0] - v.centre[0], p[1] - v.centre[1], p[2] - v.centre[2]};
    for (int a = 0; a < 3; a++) {
        float t = d[0] * v.axis[a][0] + d[1] * v.axis[a][1] + d[2] * v.axis[a][2];
        if (t > v.axisLen2[a] || -t > v.axisLen2[a])
            return 0;
    }
    return 1;
}

/** The autopilot: the local human's pad from the input bot, as the device pad (SSX3_TRACK_AUTOPILOT=1). */
void Autopilot(cGame* game)
{
    if (!sRace.autopilotRead) {
        const char* e = getenv("SSX3_TRACK_AUTOPILOT");
        sRace.autopilot = e && !strcmp(e, "1");
        sRace.autopilotRead = 1;
        if (sRace.autopilot)
            HostLog("tracks", "SSX3_TRACK_AUTOPILOT: the input bot drives player 1 (a test switch)");
    }
    cInputPad* dev = SSXApp ? SSXApp->InputPads[0] : 0;
    if (!sRace.autopilot || !dev || !game->AI || !game->AI->Players[0])
        return;
    float v[24];
    if (!PcNetGlueBot(game, static_cast<cRider*>(game->AI->Players[0])->mAIIndex, v))
        return;
    for (int k = 0; k < 24 && k < dev->NumButtons; k++)
        dev->Buttons[k].Value = v[k];
}

/** The instance record of handle @p handle (index << 8 | section) in the loaded world, or 0 (not resident). */
tInstanceRecord* InstanceOf(cGame* game, unsigned int handle)
{
    cWorldCache* wc = game->World ? game->World->m_pWorldCache : 0;
    if (!wc || !wc->mp_DataHeader || !wc->m_pSectionCacheTable || (handle & 0xFF) >= wc->mp_DataHeader->m_uiNumSections)
        return 0;
    cWorldCacheTable* t = wc->m_pSectionCacheTable[handle & 0xFF];
    if (!t)
        return 0;
    const tWorldCacheDataTable& d = t->m_pCacheTable[kBxStreamData_Instance];
    if (!d.m_pDataTag || (handle >> 8) >= d.m_uiNumTag || !d.m_pDataTag[handle >> 8].m_bfuiMemLoc)
        return 0;
    return (tInstanceRecord*)(unsigned long)(d.m_pDataTag[handle >> 8].m_bfuiMemLoc << 2);
}

/** Whether toggle group @p group is open: every target's action bits are clear (the instance records are the state). */
int GroupOpen(cGame* game, unsigned int group)
{
    int any = 0;
    for (int k = 0; k < sRace.nTargets; k++) {
        const Target& g = sRace.target[k];
        if (g.group != group)
            continue;
        const tInstanceRecord* rec = InstanceOf(game, g.handle);
        int mask = ((g.actions & kActHide) ? kInstDrawn : 0) | ((g.actions & kActNoCollision) ? kInstCollides : 0);
        if (rec && (rec->m_iFlags & mask))
            return 0;
        any = 1;
    }
    return any;
}

/** The toggles: a rider inside a trigger box applies its group's actions to the group's instance records. */
void Toggles(cGame* game, cAI* ai)
{
    for (int t = 0; t < sRace.nTriggers; t++) {
        const Trigger& tr = sRace.trigger[t];
        int who = -1;
        for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6 && who < 0; i++) {
            const cRider* r = ai->Riders[i];
            const float p[3] = {r ? r->mPosition.x : 0.0f, r ? r->mPosition.y : 0.0f, r ? r->mPosition.z : 0.0f};
            if (r && Inside(tr.box, p))
                who = i;
        }
        if (who < 0)
            continue;
        for (int k = 0; k < sRace.nTargets; k++) {
            const Target& g = sRace.target[k];
            tInstanceRecord* rec = g.group == tr.group ? InstanceOf(game, g.handle) : 0;
            int mask = ((g.actions & kActHide) ? kInstDrawn : 0) | ((g.actions & kActNoCollision) ? kInstCollides : 0);
            if (!rec || !(rec->m_iFlags & mask))
                continue;
            rec->m_iFlags &= ~mask;
            if (!PcRollbackResimulating()) {
                sRace.opened++;
                HostLog("tracks", "trigger %d (rider %d): instance %u/%u: flags &= ~0x%x (toggle group %u)", t, who,
                        g.handle >> 8, g.handle & 0xFF, mask, g.group);
            }
        }
    }
}

/** The forces on rider @p r (not resetting): each box it is inside acts once a tick, in the box order. */
void Forces(cRider* r)
{
    const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
    for (int k = 0; k < sRace.nForces; k++) {
        const Force& f = sRace.force[k];
        if (!Inside(f.box, p))
            continue;
        if (f.flags & kForceSnap) {
            if (r->mPosition.z >= f.zTarget)
                continue;
            if (f.zTarget - r->mPosition.z < f.snap) {
                t4Vector v = r->mVelocity;
                t4Matrix to = r->mMatrix;
                to.row[0] = r->mMatrix.row[1];      // the front: transport's heading
                to.row[3].z = f.zTarget;
                to.row[3].w = 1.0f;
                r->transport(&to);
                t4Vector back = {v.x - r->mVelocity.x, v.y - r->mVelocity.y, v.z - r->mVelocity.z, 0.0f};
                r->applyBoost(&back);               // a lift, not a stop: the velocity carries on
                if (!PcRollbackResimulating()) {
                    sRace.snaps++;
                    HostLog("tracks", "rider %d: force %d moves it from z %.0f to %.0f", r->mAIIndex, k, p[2],
                            f.zTarget);
                }
                return;                             // its position changed: the other boxes act next tick
            }
        }
        // the change goes through cRider::applyBoost (the game's own impulse: it relaunches the air predictor of a
        // rider in the air, whose motion a plain velocity write would not change)
        t4Vector v = r->mVelocity;
        t4Vector imp = {0.0f, 0.0f, 0.0f, 0.0f};
        if ((f.flags & kForceSnap) && (f.flags & kForceFlat)) {
            imp.x = -v.x;
            imp.y = -v.y;
            v.x = v.y = 0.0f;
        } else if (f.flags & kForceHold) {
            float hx = v.x * kHoldDamp + (f.box.centre[0] - p[0]) * f.rate * (1.0f / 60.0f);
            float hy = v.y * kHoldDamp + (f.box.centre[1] - p[1]) * f.rate * (1.0f / 60.0f);
            imp.x = hx - v.x;
            imp.y = hy - v.y;
            v.x = hx;
            v.y = hy;
        }
        float gap = f.target - (v.x * f.dir[0] + v.y * f.dir[1] + v.z * f.dir[2]);
        if (gap > 0.0f) {
            float a = gap * f.rate * (1.0f / 60.0f);
            imp.x += f.dir[0] * a;
            imp.y += f.dir[1] * a;
            imp.z += f.dir[2] * a;
        }
        if (imp.x != 0.0f || imp.y != 0.0f || imp.z != 0.0f)
            r->applyBoost(&imp);
    }
}

/** Whether the lap gate runs: an imported track's race with a gate. */
int LapsOn(void)
{
    return sRace.lapPasses > 1 && PcTracksActive() && cBENewRaceInterface_newRace.cGameMode == kGAMEMODE_RACE;
}

/** Presentation only: logs rider @p r reaching @p left laps still to ride after this one, and calls it out for player
 *  1 ("3 LAPS TO GO" ... "FINAL LAP", Tricky's own call-outs) through the overlay's notice. */
void LapCallout(cRider* r, int left)
{
    int i = r->mAIIndex;
    if (i < 0 || i >= 6 || left >= sRace.lapShown[i] || PcRollbackResimulating())
        return;
    sRace.lapShown[i] = left;
    HostLog("tracks", "rider %d: lap %d of %d (%.0f cm left)", i, sRace.lapPasses - 1 - left, sRace.lapPasses - 1,
            r->mDistToFinish);
    cGame* game = SSXApp ? SSXApp->Game : 0;
    if (!game || !game->AI || static_cast<cRider*>(game->AI->Players[0]) != r)
        return;
    if (left)
        snprintf(sRace.notice, sizeof sRace.notice, "%d LAPS TO GO", left + 1);
    else
        snprintf(sRace.notice, sizeof sRace.notice, "FINAL LAP");
    PlatPerfSetNotice(sRace.notice);
    sRace.noticeTick = game->AI->AITick ? game->AI->AITick : 1;
}

/** Clears the lap call-out after kNoticeTicks, unless another notice replaced it. */
void LapNoticeTick(cAI* ai)
{
    if (!sRace.noticeTick || PcRollbackResimulating() || ai->AITick - sRace.noticeTick < kNoticeTicks)
        return;
    char cur[sizeof sRace.notice];
    PlatPerfNotice(cur, sizeof cur);
    if (!strcmp(cur, sRace.notice))
        PlatPerfSetNotice("");
    sRace.noticeTick = 0;
}

} // namespace

/**
 * Hook track_path_init (cRider::initPath, the rider's distance left just set at its start): on a lap track the laps
 * after the first pass of the finish line are added to the distance left and to the lowest distance left so far.
 * @param r the rider placed on its start's paths
 */
extern "C" void PcHook_track_path_init(cRider* r)
{
    if (!r || !LapsOn())
        return;
    float add = (float)(sRace.lapPasses - 1) * sRace.lapLength;
    r->mDistToFinish += add;
    r->MinDistanceLeft += add;
    if (r->mAIIndex >= 0 && r->mAIIndex < 6)
        sRace.lapShown[r->mAIIndex] = sRace.lapPasses - 1;
}

/**
 * Hook track_path_dist (cRider_checkTrackPathEvents, the distance left just measured on the rider's track path, before
 * it is stored): on a lap track the laps still to ride are added. Their count is the whole number of laps nearest to
 * (MinDistanceLeft - the measured distance) / the lap length, between 0 and passes - 1: the course wraps (the tube's
 * end to the top) where the measured distance jumps by one lap, and the count drops by one there.
 * @param r the rider
 * @param distLeft the distance left on its track path (cm), in and out
 */
extern "C" void PcHook_track_path_dist(cRider* r, float* distLeft)
{
    if (!r || !distLeft || !LapsOn())
        return;
    float x = (r->MinDistanceLeft - *distLeft) / sRace.lapLength + 0.5f;
    int left = x > 0.0f ? (int)x : 0;
    if (left > sRace.lapPasses - 1)
        left = sRace.lapPasses - 1;
    *distLeft += (float)left * sRace.lapLength;
    LapCallout(r, left);
}

/**
 * Hook tick_input (cGame::update, each AI tick before cAI::update; pc/hooks.cpp runs it first): the autopilot, the
 * lap call-out's end, the toggles, then per rider (in the AI's order) the forces and the reset volumes.
 */
extern "C" void PcTracksTickInput(struct cGame* game)
{
    if (!game)
        return;
    PcTracksStatsTick(game);
    Autopilot(game);
    cAI* ai = game->AI;
    if (!ai || !PcTracksActive())
        return;
    LapNoticeTick(ai);
    Toggles(game, ai);
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (!r || r->getMotionState() == kRiderResetting)
            continue;
        if (sRace.nForces)
            Forces(r);
        if (r->mFinishTime >= 0.0f)
            continue;
        const float p[3] = {r->mPosition.x, r->mPosition.y, r->mPosition.z};
        for (int k = 0; k < sRace.count; k++) {
            if (!Inside(sRace.vol[k], p) ||
                (sRace.vol[k].group != (unsigned int)kNoGroup && GroupOpen(game, sRace.vol[k].group)))
                continue;           // an opened door's reset (Megaplex's pinball doors reset on contact) is off
            if (r->checkForReset(0, eAR_Scripted) && !PcRollbackResimulating()) {
                sRace.resets++;     // the log only: a re-simulated tick resets again, silently
                HostLog("tracks", "rider %d in reset volume %d at (%.0f, %.0f, %.0f): reset", r->mAIIndex, k, p[0],
                        p[1], p[2]);
            }
            break;
        }
    }
}
