// pc/tracks/hits.cpp: SSX Tricky's Cracked node (type 14) for imported tracks: the panes that crack and break under
// the riders (Tokyo Megaplex's 20 Mdl_Glass_Pane; round R2B; notes/tracks/TRICKY.md 20, COMPILER.md 17). Host build
// only.
//
// SSX 3 has no node with a strength, so the strength lives here; everything else is the world's own SSX 3 scripts and
// nodes (the compiler binds them to the pane):
//  - The pane's collide script is its crack look (MakeObject + AddTexFlip at frame 1, not running: Tricky's embedded
//    TexFlip, 0x142c78). This file runs it, through cWScriptMan::doOnCollideScript, at the pane's first hit.
//  - The pane's expire script is Tricky's slot 4, the break (0x1455a0): MakeDead on the pane and on its solid surface
//    (both drawn and collision instances), MakeMeshAnim on its shatter twin. This file runs it, through
//    cWScriptMan::doOnExpireScript, when the strength reaches 0. The dead pane is SSX 3's cDeadNode: game memory, kept
//    for the rest of the event (Tricky's DeadNode is never removed either: its end, lose-focus and signal are empty).
// Tricky's rule (SLUS_203.26, read only; described, not transcribed):
//  - A hit (0x145808) with strength > 0 subtracts |Direct . Normal| x |closing speed| x 0.036 (cm/s to km/h) and
//    starts a 30-frame cooldown; hits within the cooldown are ignored (the hit virtual 0x1457e8). The node's first hit
//    is the contact that made it (the constructor 0x145458 calls the hit at once).
//  - The contact (the rider's object test 0x125088) holds the normalised velocity, the contact normal (flattened
//    against the ground normal on the ground) and the closing speed: SSX 3's tCollideInfo, built the same way by
//    cRider::checkObjectCollisions. SSX 3 passes on only the one hit it picks (walls first), so each pane hit of the
//    rider's static-object test (cRider::objectIntersect) is turned into that contact here, as checkObjectCollisions
//    does (with SSX 3's guard for a normal that flattens to nothing).
//  - SSX 3's sphere test stays above the ground: it never reaches a pane 20 cm under its glass surface (its cover),
//    where Tricky's rider sphere does when a jump lands on it. A touchdown on the cover (cAirMotion::resolve) is the
//    pane's contact: the air contact (no flattening), the cover's normal (parallel to the pane's), the closing speed.
//    Riding along the glass costs nothing in both games: on the ground the flattened normal is about 0.
// Determinism and rollback: the state is kept per AI tick in a ring (as race.cpp's LapBoost state): the tick_input of
// tick t starts tick t's entry from tick t - 1's, so a rollback's re-simulation starts each tick from the state the
// tick before it had. The hits come from the simulation (the riders' positions, velocities and object tests) and are
// applied in rider order at cRider::updateSplit10 (the game's own collide-script point); the scripts run there, so the
// nodes they make are game memory (the rollback set). Nothing here is presentation; the log is off by default
// (SSX3_TRACK_HIT_LOG=1).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/instancenode.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptman.h"

#include "../../host/plat/hostlog.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern cWScriptMan* sHitsWScriptMan __asm__("cWScriptMan_TheWScriptMan");   // the class static TheWScriptMan

namespace {

enum {
    kMaxPanes = 64,         ///< Megaplex 20 (the only Tricky course with Cracked nodes, RECON_U.md 2.1)
    kRing = 256,            ///< ticks of state kept (deeper than any rollback: checked each tick)
    kCooldown = 30,         ///< frames a hit locks the next out (0x1455a0 counts it down, 0x145808 sets it)
    kRiders = 6,
    kPending = 4            ///< pane hits kept per rider per tick (the first of each pane)
};
const float kKmh = 0.036f;              ///< Tricky's factor: cm/s to km/h (0x145854: 0x3d1374bd)
const float kFlatMin = 0.0010000000474974513f;  ///< SSX 3's checkObjectCollisions: a flattened normal shorter than
                                                ///< this is replaced by the ground normal

/** A pane: its drawn instance, the one that takes its hits, its cover's collision (or kNone), its strength. */
struct Pane {
    unsigned int drawn, hit, cover;
    float strength;
};
const unsigned int kNone = 0xFFFFFFFFu;

/** A pane's state in one tick: the strength left, the cooldown, whether it has cracked (its look made) or broken. */
struct PaneState {
    float strength;
    unsigned char cool;
    unsigned char cracked;
    unsigned char broken;
    unsigned char pad;
};

struct HitTick {
    int tick;
    PaneState pane[kMaxPanes];
};

/** A pane hit of a rider's object test this tick, as SSX 3 would pass it on: the contact and the intersection. */
struct Pending {
    int pane;
    float loss;             ///< km/h: |Direct . Reflect| x Vel x 0.036
    tCollideInfo info;
    tIntersectInfo hit;
};

struct Hits {
    int count;
    Pane pane[kMaxPanes];
    HitTick ring[kRing];
    int cur;                ///< the ring entry of the tick being simulated, or -1
    tInstanceRecord* hitInst[kMaxPanes];    ///< the panes' hit instances this tick (resident ones; 0 otherwise)
    tInstanceRecord* coverInst[kMaxPanes];  ///< their covers' collision instances (0: none or not resident)
    int nPending[kRiders];
    Pending pending[kRiders][kPending];
    int log, logRead;
    int cracks, breaks;     ///< the log line only: first hits and breaks since the world was picked
} sHits;

int Log(void)
{
    if (!sHits.logRead) {
        const char* v = getenv("SSX3_TRACK_HIT_LOG");
        sHits.log = v && v[0] == '1';
        sHits.logRead = 1;
    }
    return sHits.log;
}

float Dot4(const t4Vector& a, const t4Vector& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

/** The instance record of handle @p handle (index << 8 | section) in the loaded world, or 0 (not resident). */
tInstanceRecord* Instance(unsigned int handle)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cWorldCache* wc = game && game->World ? game->World->m_pWorldCache : 0;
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

/** The pane whose hit instance (@p cover 0) or cover (@p cover 1) is @p inst, or -1. */
int PaneOf(const tInstanceRecord* inst, int cover)
{
    if (!inst)
        return -1;
    for (int i = 0; i < sHits.count; i++)
        if (inst == (cover ? sHits.coverInst[i] : sHits.hitInst[i]))
            return i;
    return -1;
}

/**
 * Hit @p h of rider @p r as the contact cRider::checkObjectCollisions builds from it (tCollideInfo: the position, the
 * normalised velocity, the normal, flattened against the ground normal when @p flatten and the rider has one, the
 * closing speed relative to the hit's own velocity, 0 when separating), and Tricky's strength loss from it (0x145808).
 */
float Contact(cRider* r, const tIntersectInfo& h, tCollideInfo& info, int flatten)
{
    t4Vector n = h.Inorm;
    if (flatten && r->isGroundNormalValid()) {
        const t4Vector& g = r->mGroundNormal;
        float d = Dot4(n, g);
        t4Vector f = {n.x - g.x * d, n.y - g.y * d, n.z - g.z * d, n.w - g.w * d};
        float len = __builtin_sqrtf(Dot4(f, f));
        if (len < kFlatMin) {
            n = g;
        } else {
            float inv = 1.0f / len;
            n.x = f.x * inv;
            n.y = f.y * inv;
            n.z = f.z * inv;
            n.w = f.w * inv;
        }
    }
    const t4Vector& v = r->mVelocity;
    t4Vector rel = {v.x - h.Ivel.x, v.y - h.Ivel.y, v.z - h.Ivel.z, v.w - h.Ivel.w};
    float k = -Dot4(n, rel);
    if (!(k >= 0.0f))
        k = 0.0f;
    float sp = __builtin_sqrtf(Dot4(v, v));
    float inv = sp > 0.0f ? 1.0f / sp : 0.0f;
    info.Pos = h.Ipos;
    info.Direct.x = v.x * inv;
    info.Direct.y = v.y * inv;
    info.Direct.z = v.z * inv;
    info.Direct.w = v.w * inv;
    info.Reflect = n;
    info.Vel = k;
    return Abs(Dot4(info.Direct, n) * k) * kKmh;
}

}  // namespace

extern "C" void PcTracksHitsAdd(unsigned int drawn, unsigned int hit, unsigned int cover, float strength)
{
    if (sHits.count >= kMaxPanes)
        return;
    Pane& p = sHits.pane[sHits.count++];
    p.drawn = drawn;
    p.hit = hit;
    p.cover = cover;
    p.strength = strength;
}

extern "C" void PcTracksHitsClear(void)
{
    if (sHits.count && (sHits.cracks || sHits.breaks))
        HostLog("tracks", "Cracked: %d pane(s) cracked, %d broken this visit", sHits.cracks, sHits.breaks);
    sHits.count = sHits.cracks = sHits.breaks = 0;
    sHits.cur = -1;
    memset(sHits.ring, 0, sizeof sHits.ring);
    memset(sHits.nPending, 0, sizeof sHits.nPending);
}

extern "C" int PcTracksHitsMax(void)
{
    return kMaxPanes;
}

/**
 * Hook tick_input (through PcTracksTickInput, before cAI::update): tick @p ai->AITick's state starts from the last
 * tick's, each cooldown one frame lower (0x1455a0); an entry of another tick (the race's first, a restart) starts
 * every pane whole. Pending hits are dropped (a tick's hits are applied within it).
 */
extern "C" void PcTracksHitsTick(cAI* ai)
{
    sHits.cur = -1;
    memset(sHits.nPending, 0, sizeof sHits.nPending);
    if (!sHits.count || !ai)
        return;
    if (PcRollbackRingTicks() >= kRing)
        HostFatal("tracks", "rollback depth %d ticks: the Cracked state keeps %d", PcRollbackRingTicks(), kRing);
    const int tick = ai->AITick;
    HitTick& prev = sHits.ring[(unsigned int)(tick - 1) % kRing];
    HitTick& cur = sHits.ring[(unsigned int)tick % kRing];
    if (prev.tick == tick - 1 && tick > 0) {
        memcpy(cur.pane, prev.pane, sizeof cur.pane);
        for (int i = 0; i < sHits.count; i++)
            if (cur.pane[i].cool)
                cur.pane[i].cool--;
    } else {
        memset(cur.pane, 0, sizeof cur.pane);
        for (int i = 0; i < sHits.count; i++)
            cur.pane[i].strength = sHits.pane[i].strength;
    }
    cur.tick = tick;
    sHits.cur = (int)((unsigned int)tick % kRing);
    for (int i = 0; i < sHits.count; i++) {
        sHits.hitInst[i] = Instance(sHits.pane[i].hit);
        sHits.coverInst[i] = sHits.pane[i].cover == kNone ? 0 : Instance(sHits.pane[i].cover);
    }
}

namespace {

/** Keeps rider @p r's contact @p h with pane @p p for this tick (the first per pane); @p flatten as Contact's. */
void Keep(cRider* r, int p, const tIntersectInfo& h, int flatten)
{
    const int ri = r->mAIIndex;
    int j = 0;
    while (j < sHits.nPending[ri] && sHits.pending[ri][j].pane != p)
        j++;
    if (j < sHits.nPending[ri] || j >= kPending)
        return;
    Pending& e = sHits.pending[ri][j];
    e.pane = p;
    e.hit = h;
    e.loss = Contact(r, h, e.info, flatten);
    sHits.nPending[ri]++;
}

}  // namespace

/**
 * Hook track_object_hits (cRider::objectIntersect, after the static-object test): rider @p r's @p n hits this test.
 * Each hit on a Cracked pane is kept (the first per pane and tick) with its contact and loss, to be applied at the
 * rider's collide point (hook track_rider_collide). No state of the game changes here.
 */
extern "C" void PcHook_track_object_hits(cRider* r, tIntersectInfo* hits, int n)
{
    if (sHits.cur < 0 || !r || r->mAIIndex < 0 || r->mAIIndex >= kRiders)
        return;
    for (int k = 0; k < n; k++) {
        int p = PaneOf(hits[k].Inst, 0);
        if (p >= 0)
            Keep(r, p, hits[k], 1);
    }
}

/**
 * Hook track_rider_touchdown (cAirMotion::resolve, a touchdown: the board's probe meets a surface it moves into):
 * rider @p r landing on @p hit. A landing on a pane's cover is the pane's contact: Tricky's rider sphere reaches the
 * pane 20 cm under its glass surface when a jump lands on it; SSX 3's sphere test stays above the ground. The contact
 * is the air one (no flattening, as Tricky's off the ground): the cover's normal (the pane's: they are parallel) and
 * the closing speed into it. Kept as the object hits are.
 */
extern "C" void PcHook_track_rider_touchdown(cRider* r, tIntersectInfo* hit)
{
    if (sHits.cur < 0 || !r || !hit || r->mAIIndex < 0 || r->mAIIndex >= kRiders)
        return;
    int p = PaneOf(hit->Inst, 1);
    if (p >= 0)
        Keep(r, p, *hit, 0);
}

/**
 * Hook track_rider_collide (cRider::updateSplit10, before the game's own collide dispatch): rider @p r's pane hits of
 * this tick, by Tricky's rule. A pane's first hit runs its collide script (the crack look) as SSX 3 would for a hit it
 * passed on; a hit outside the cooldown takes its loss off the strength; at 0 the pane's expire script breaks it.
 */
extern "C" void PcHook_track_rider_collide(cRider* r)
{
    if (sHits.cur < 0 || !r || r->mAIIndex < 0 || r->mAIIndex >= kRiders)
        return;
    const int ri = r->mAIIndex;
    HitTick& cur = sHits.ring[sHits.cur];
    for (int j = 0; j < sHits.nPending[ri]; j++) {
        Pending& e = sHits.pending[ri][j];
        PaneState& st = cur.pane[e.pane];
        if (st.broken || (st.cracked && st.cool))
            continue;
        const float before = st.strength;
        st.strength -= e.loss;
        st.cool = kCooldown;
        if (!st.cracked) {
            st.cracked = 1;
            if (!PcRollbackResimulating())
                sHits.cracks++;
            sHitsWScriptMan->doOnCollideScript(&e.info, &e.hit, static_cast<cBeing*>(r));
        }
        if (Log() && !PcRollbackResimulating())
            HostLog("tracks", "Cracked: tick %d rider %d pane %d (%#x): |dir . n| %.3f x %.0f cm/s -> %.2f km/h, "
                    "strength %.2f -> %.2f", cur.tick, ri, e.pane, sHits.pane[e.pane].hit,
                    (double)Abs(Dot4(e.info.Direct, e.info.Reflect)), (double)e.info.Vel, (double)e.loss,
                    (double)before, (double)st.strength);
        if (st.strength <= 0.0f) {
            st.broken = 1;
            tInstanceRecord* drawn = Instance(sHits.pane[e.pane].drawn);
            if (drawn)
                sHitsWScriptMan->doOnExpireScript(drawn);
            if (!PcRollbackResimulating()) {
                sHits.breaks++;
                HostLog("tracks", "Cracked: tick %d rider %d broke pane %d (%#x)", cur.tick, ri, e.pane,
                        sHits.pane[e.pane].drawn);
            }
        }
    }
    sHits.nPending[ri] = 0;
}
