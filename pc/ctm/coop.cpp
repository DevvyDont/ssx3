// pc/ctm/coop.cpp: online Conquer the Mountain, the co-op world and shared credit (round K9, 2026-12-21;
// docs/online/CTM3_TECH.md 8.2 and 11 (shared credit)). Host build only; behind the race descriptor's "career 2" (a
// co-op world segment: two humans, rider 0 on the host's career in profile 0, rider 1 on the partner's in profile 1):
// without it every hook here answers "not handled" and nothing changes.
//
// Shared credit (CTM3_TECH.md 11): each player rides and plays on their own, and whatever either one collects counts
// for both careers (a co-op 100 % run), with an alert to the partner. The game has one write site for a collectible,
// cWScriptMan::collect (the script's Collect: the pool's bit in profile 0's record at the race's location, the pickup
// chime, the taker's cash event); here, in a co-op world (hook career_collect):
//  - The instance's place: its location is the one whose pool holds it (pc/ctm/world.cpp's per-location pools, the
//    offline pool bit for bit), tried in order: the taker's location, its next one, the host's (the race's), the
//    other rider's, then the lowest location that lists it; its bit is its place in that pool.
//  - Both records: each career that lacks the bit gets it (the count recounted as setBit does) and is paid as the game
//    pays a taker: that career's rider's flagEventAddCollectible (the collectible's cash by the location's peak, the
//    money popup on that rider's HUD, the explore trophies' check), so the partner is paid in full too (answer 7). A
//    career that already had the bit gets nothing again; a take that neither lacks (the flake brought back after
//    leaving every human's focus) pays nobody.
//  - The awards' targets (S13): the game caches one set (gNextEarningsLimit, gNextCollectiblesLimit[3],
//    gNextBigChallengesLimit[3]) from profile 0's record at the track start; profile 1's set lives in this page and is
//    swapped in around every award for rider 1 (hook career_awards in cRiderMetrix::evAddCash, and the collect's own
//    explore check), so each career's trophies follow its own record.
//  - At a section's load (S5, hook career_collect_keep): an instance leaves the world only when both records have its
//    bit (one found by one partner in an earlier session stays for the other; taking it credits the other).
//  - The scripts' count (S19, hook career_collect_count): the instances both records have.
//  - The chime plays for the machine's own rider's take only (presentation; the partner hears nothing of a far take).
//  - The alert (presentation): a take by the other rider shows "Partner: Collectible N/T" (the shown rider's record at
//    that location, the location's total) on this machine's HUD for 3 s, once per instance, when the take's tick is
//    confirmed (online: the partner's take mostly comes to a client through a rollback's re-run) and the record still
//    holds the bit (a take a rollback undid is dropped).
//  - The HUD's collectibles' row reads the shown rider's own location (hook career_hud_location).
// Everything that decides (the banks) is simulation state: one page in the rollback set (PcCtmCoopRollRange) and in
// the state hash (PcCtmCoopHash). The alerts' queue and the chime are per machine, never rolled back.
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "pc_hook.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/bedbprofile.h"
#include "be/beintnewrace.h"
#include "be/beintreward.h"
#include "fe/ovstatehud.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/instancenode.h"
#include "object/objnode.h"
#include "ui/uistate.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptman.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../net/race.h"
#include "../net/rollback.h"
#include "../net/viewer.h"
#include "ctm.h"
#include "coop.h"
#include "event.h"
#include "coopmission.h"
#include "world.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" int atoi(const char* s);
extern void* cWScriptMan_TheWScriptMan;
extern cBECharProfileDB cBELibrary_profileLib[][10];    // be/belibrary, [3][10]: players 1, 2, the computers
extern tBELocationDB cBELibrary_locationDB[];          // be/beintnewrace: the 23 locations (their peak)
extern signed char cBELibrary_secCollectibles[];       // be/beintmission: each location's collectibles
extern unsigned int gNextEarningsLimit;                // be/beintreward: the awards' cached targets (S13)
extern int gNextCollectiblesLimit[];
extern int gNextBigChallengesLimit[];
extern "C" void* cBE_getBE();
struct cBEInterface;
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBEEconInterface_getCollectableCash(void* self, int level);
extern "C" void cRider_flagEventAddCollectible(void* rider, int level, int money);
extern "C" void* cAudioInterface_bxAudio();
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float);
extern "C" int PcNetSessionOn(void);                    // pc/net/netgame.cpp
extern "C" int PcNetIsServer(void);
extern "C" int PcNetConfirmedTick(void);
extern "C" int PcNetFreeRideRiderLocation(int rider, int next);   // pc/net/freeride.cpp
extern "C" int PcNetCardBegin(cOVStateHUD1P* h);        // pc/net/notice.cpp: the HUD's 2D pass (its 640 x 480 view)
extern "C" void PcNetCardEnd(void);
extern "C" void PcNetCardText(cOVStateHUD1P* h, int fe, const char* text, float x, float y, int align, float scale,
                              const float argb[4]);
extern "C" int cRenderToggles_m_DisableHUD;             // the debug menu's HUD toggle
int GetHashValue32(const char* str) __asm__("GetHashValue32__FPc");
extern "C" unsigned long long HostMonotonicNs(void);
extern "C" t4Vector* cObjectInterface_getPosition(int id);
extern cBERaceDB cBELibrary_raceDB;

namespace {

enum {
    kCareers = 2,                   ///< profiles 0 and 1: the host's and the partner's careers
    kLocations = 23,                ///< eBELocationID's
    kPoolIds = 64,                  ///< cCollectPool::InstIds
    kBankWords = 7,                 ///< gNextEarningsLimit, gNextCollectiblesLimit[3], gNextBigChallengesLimit[3]
    kSwapDepth = 4,                 ///< career_awards' nesting (an award inside an award)
    kAlerts = 8,                    ///< the partner's alerts queued on this machine
    kWatch = 16,                    ///< SSX3_CTM_FLAKE_LOG's watched instances
    kTypes = 32                     ///< tObjNodeType's values tried for the log
};
const float kAlertSeconds = 3.0f;   ///< an alert's time on screen (its last 0.5 s fading)

/** Simulation state: restored with the game by the rollback (PcCtmCoopRollRange). */
struct CSim {
    int on;
    int banksReady;                 ///< bank[1] computed from profile 1's record (at its first award)
    unsigned int bank[kCareers][kBankWords];    ///< each profile's award targets (S13); the globals hold cur's
    int cur;                        ///< the profile whose targets the game's globals hold (0 outside a swap)
    int depth;
    int stack[kSwapDepth];
    int takes;                      ///< shared takes this segment (the collect hook's)
    int paid[kCareers];             ///< collectibles paid to each career this segment
} __attribute__((aligned(4096)));
CSim sS;

/** A partner's take waiting to be shown on this machine (never rolled back). */
struct Alert {
    unsigned int inst;
    int loc, bit, taker, tick;
    unsigned long long shownNs;     ///< 0: not shown yet
    int done;
};

/** Per process (never rolled back). */
struct CCfg {
    int on;
    Alert alert[kAlerts];
    int alerts;
    int flakeLog;                   ///< SSX3_CTM_FLAKE_LOG=1: the takes and the taken instances' nodes (a test's log)
    unsigned int watch[kWatch];
    int watchType[kWatch];
    int watched;
    int alertLogs;
};
CCfg sC;

cWScriptMan* WM()
{
    return (cWScriptMan*)cWScriptMan_TheWScriptMan;
}

bool First()
{
    return !PcRollbackResimulating();
}

int Tick()
{
    return PcRaceTick();
}

cBECharProfileDB* Record(int p)
{
    const int ch = PcCtmCareerCharacter(p);
    return ch >= 0 ? &cBELibrary_profileLib[p][ch] : 0;
}

bool HasBit(const cBECharProfileDB* r, int loc, int bit)
{
    return r && (r->mCollectibles[loc].uiCollectedBits[bit >> 5] >> (bit & 31) & 1u) != 0;
}

/** cBEMissionInterface::setBit's write at location @p loc (not the race's): the bit, then the count of set bits. */
void SetBit(cBECharProfileDB* r, int loc, int bit)
{
    tBEProfileCollectBits& c = r->mCollectibles[loc];
    c.uiCollectedBits[bit >> 5] |= 1u << (bit & 31);
    int n = 0;
    for (int i = 0; i < 64; i++)
        n += (int)(c.uiCollectedBits[i >> 5] >> (i & 31) & 1u);
    c.cTotalCollected = (signed char)n;
}

/** The instance record of resource id @p rid (the world cache's instance table), or null (as jampickups.cpp's). */
tInstanceRecord* InstanceOf(unsigned int rid)
{
    cWorldCache* wc = cWorld_m_pTheWorld ? cWorld_m_pTheWorld->m_pWorldCache : 0;
    if (!wc || !wc->mp_DataHeader || !wc->m_pSectionCacheTable || (rid & 0xFF) >= wc->mp_DataHeader->m_uiNumSections)
        return 0;
    cWorldCacheTable* t = wc->m_pSectionCacheTable[rid & 0xFF];
    if (!t)
        return 0;
    const tWorldCacheDataTable& d = t->m_pCacheTable[kBxStreamData_Instance];
    if (!d.m_pDataTag || (rid >> 8) >= d.m_uiNumTag || !d.m_pDataTag[rid >> 8].m_bfuiMemLoc)
        return 0;
    return (tInstanceRecord*)(unsigned long)(d.m_pDataTag[rid >> 8].m_bfuiMemLoc << 2);
}

/** SSX3_CTM_FLAKE_LOG: instance @p rid's active node, as its type (-1 none, -2 no record, 99 another type). */
int NodeType(unsigned int rid)
{
    tInstanceRecord* inst = InstanceOf(rid);
    if (!inst)
        return -2;
    cInstanceNode* n = inst->m_pActiveNode;
    if (!n)
        return -1;
    static const int kOrder[] = {ATYPE_DEAD, ATYPE_DEADFADE, ATYPE_HIDE, ATYPE_RESTORE, ATYPE_DEBOUNCE};
    for (unsigned int i = 0; i < sizeof kOrder / sizeof kOrder[0]; i++)
        if (n->isType(kOrder[i]))
            return kOrder[i];
    for (int t = 0; t < kTypes; t++)
        if (n->isType(t))
            return t;
    return 99;
}

/** SSX3_CTM_FLAKE_LOG: the distance from rider @p r to instance @p rid (-1: unknown). */
float Distance(int r, unsigned int rid)
{
    tInstanceRecord* inst = InstanceOf(rid);
    cGame* g = SSXApp ? SSXApp->Game : 0;
    if (!inst || !g || !g->AI || r < 0 || r >= 2 || !g->AI->Riders[r])
        return -1.0f;
    const t4Vector* p = cObjectInterface_getPosition(r);
    if (!p)
        return -1.0f;
    const float dx = p->x - inst->m_fmTransform.m[3][0], dy = p->y - inst->m_fmTransform.m[3][1];
    const float dz = p->z - inst->m_fmTransform.m[3][2];
    return __builtin_sqrtf(dx * dx + dy * dy + dz * dz);
}

/**
 * Where instance @p inst lies for the collect of rider @p rider: the location whose pool holds it, tried in order
 * (the taker's location, its next, the host's, the other rider's and its next, then every location from 0), and its
 * bit (its place in that pool). @return 1 found, 0 in no pool
 */
int Locate(int rider, unsigned int inst, int* loc, int* bit)
{
    if (!PcCtmWorldOn()) {          // round K11: a co-op event: the race's own pool, as cCollectPool::collect's bit
        const cWScriptMan* wm = WM();
        if (!wm)
            return 0;
        const cCollectPool& pool = wm->CollectPools[0];
        const int l = cBELibrary_raceDB.iLocationIdx + (int)pool.PoolId;
        for (int i = 0; i < pool.NumInstIds && i < kPoolIds && l >= 0 && l < kLocations; i++)
            if ((unsigned int)pool.InstIds[i] == inst) {
                *loc = l;
                *bit = i;
                return 1;
            }
        return 0;
    }
    int order[6 + kLocations], n = 0;
    order[n++] = PcCtmWorldRiderLocation(rider);
    order[n++] = PcNetFreeRideRiderLocation(rider, 1);
    order[n++] = PcCtmWorldRiderLocation(0);
    order[n++] = PcCtmWorldRiderLocation(1 - rider);
    order[n++] = PcNetFreeRideRiderLocation(1 - rider, 1);
    for (int l = 0; l < kLocations; l++)
        order[n++] = l;
    unsigned int ids[kPoolIds];
    for (int k = 0; k < n; k++) {
        const int l = order[k];
        if (l < 0 || l >= kLocations)
            continue;
        const int m = PcCtmWorldPoolOf(l, ids);
        for (int i = 0; i < m; i++)
            if (ids[i] == inst) {
                *loc = l;
                *bit = i;
                return 1;
            }
    }
    return 0;
}

void BankLoad(int p)
{
    gNextEarningsLimit = sS.bank[p][0];
    for (int k = 0; k < 3; k++) {
        gNextCollectiblesLimit[k] = (int)sS.bank[p][1 + k];
        gNextBigChallengesLimit[k] = (int)sS.bank[p][4 + k];
    }
}

void BankStore(int p)
{
    sS.bank[p][0] = gNextEarningsLimit;
    for (int k = 0; k < 3; k++) {
        sS.bank[p][1 + k] = (unsigned int)gNextCollectiblesLimit[k];
        sS.bank[p][4 + k] = (unsigned int)gNextBigChallengesLimit[k];
    }
}

/**
 * Profile 1's targets, as cBERewardInterface::clearUserAwards computes profile 0's at the track start: once, at its
 * first award (the targets above the record's totals then).
 */
void BanksReady()
{
    if (sS.banksReady)
        return;
    sS.banksReady = 1;
    cBERewardInterface* rw = cBERewardInterface_instance;
    const int ch = PcCtmCareerCharacter(1);
    if (!rw || ch < 0)
        return;
    sS.bank[1][0] = (unsigned int)rw->calculateNextEarningsLevel(1, ch);
    for (int k = 0; k < 3; k++) {
        sS.bank[1][1 + k] = (unsigned int)rw->calculateNextCollectiblesLevel(1, ch, k);
        sS.bank[1][4 + k] = (unsigned int)rw->calculateNextBigChallengesLevel(1, ch, k);
    }
    if (First())
        HostLog("ctm", "co-op: the partner's award targets from its record: earnings $%u, collectibles %d / %d / %d, "
                "Big Challenges %d / %d / %d", sS.bank[1][0], (int)sS.bank[1][1], (int)sS.bank[1][2],
                (int)sS.bank[1][3], (int)sS.bank[1][4], (int)sS.bank[1][5], (int)sS.bank[1][6]);
}

/** The award targets of profile @p p into the game's globals (nested; Leave puts the previous ones back). */
void Enter(int p)
{
    if (sS.depth >= kSwapDepth) {
        sS.depth++;                         // (deeper than the stack: no swap, counted so Leave stays balanced)
        return;
    }
    sS.stack[sS.depth++] = sS.cur;
    if (p == sS.cur || p < 0 || p >= kCareers)
        return;
    BanksReady();
    BankStore(sS.cur);
    BankLoad(p);
    sS.cur = p;
}

void Leave()
{
    if (sS.depth <= 0)
        return;
    if (--sS.depth >= kSwapDepth)
        return;
    const int was = sS.stack[sS.depth];
    if (was == sS.cur)
        return;
    BankStore(sS.cur);
    BankLoad(was);
    sS.cur = was;
}

/** Queues a partner's take for this machine's alert (once per instance; the oldest dropped when full). */
void QueueAlert(unsigned int inst, int loc, int bit, int taker)
{
    for (int i = 0; i < sC.alerts; i++)
        if (sC.alert[i].inst == inst)
            return;                         // (a re-run of a take already queued)
    if (sC.alerts >= kAlerts) {
        memmove(&sC.alert[0], &sC.alert[1], (kAlerts - 1) * sizeof(Alert));
        sC.alerts--;
    }
    Alert& a = sC.alert[sC.alerts++];
    memset(&a, 0, sizeof a);
    a.inst = inst;
    a.loc = loc;
    a.bit = bit;
    a.taker = taker;
    a.tick = Tick();
}

void Watch(unsigned int inst)
{
    for (int i = 0; i < sC.watched; i++)
        if (sC.watch[i] == inst)
            return;
    if (sC.watched >= kWatch)
        return;
    sC.watch[sC.watched] = inst;
    sC.watchType[sC.watched++] = -3;
}

} // namespace

extern "C" void PcCtmCoopBegin(int on)
{
    memset(&sS, 0, sizeof sS);
    memset(&sC, 0, sizeof sC);
    if (!on)
        return;
    sS.on = 1;
    sC.on = 1;
    const char* fl = getenv("SSX3_CTM_FLAKE_LOG");
    sC.flakeLog = fl && atoi(fl) > 0;
    HostLog("ctm", "co-op world: two careers, shared credit (a collectible either rider takes counts for both; the "
            "partner's alert), each career's award targets its own");
}

extern "C" void PcCtmCoopRollRange(unsigned int* lo, unsigned int* hi)
{
    *lo = (unsigned int)(unsigned long)&sS;
    *hi = sS.on && PcCtmCoop() ? *lo + (unsigned int)sizeof sS : *lo;
}

extern "C" unsigned int PcCtmCoopHash(unsigned int h)
{
    if (!sS.on || !PcCtmCoop())
        return h;
    const unsigned int* w = (const unsigned int*)&sS;
    for (unsigned int i = 0; i < offsetof(CSim, paid) / 4 + kCareers; i++)
        h = (h ^ w[i]) * 16777619u;
    return h;
}

extern "C" void PcCtmCoopTickEnd(struct cGame* game)
{
    (void)game;
    if (!sS.on || !PcCtmCoop() || !sC.flakeLog || !First())
        return;
    for (int i = 0; i < sC.watched; i++) {      // SSX3_CTM_FLAKE_LOG: a taken instance's node as it changes
        const int t = NodeType(sC.watch[i]);
        if (t == sC.watchType[i])
            continue;
        HostLog("ctm", "flake %#x: node %d -> %d at tick %d (rider 0 %.0f, rider 1 %.0f away)", sC.watch[i],
                sC.watchType[i], t, Tick(), Distance(0, sC.watch[i]), Distance(1, sC.watch[i]));
        sC.watchType[i] = t;
    }
}

/**
 * career_collect (cWScriptMan::collect, first; pc_hook.h): in a co-op world the take of instance @p inst (pool @p
 * poolId) by rider @p rider is shared credit (this file's header). @return 1 handled (the game does nothing more)
 */
extern "C" int PcHook_career_collect(int rider, int poolId, int inst)
{
    if (!sS.on || !PcCtmCoop() || (!PcCtmWorldOn() && !PcCtmEventOn()))   // (round K11: a co-op event's too)
        return 0;
    cWScriptMan* wm = WM();
    if (!wm || (int)wm->CollectPools[0].PoolId != poolId)
        return 1;                           // (another pool's: the game does nothing either)
    if (PcCtmWorldRiderParked(rider))
        return 1;                           // round K12: a parked rider takes nothing (CTM3_TECH.md 5.6)
    const unsigned int id = (unsigned int)inst;
    int loc = -1, bit = -1;
    const int found = Locate(rider, id, &loc, &bit);
    if (sC.flakeLog && First()) {
        Watch(id);
        HostLog("ctm", "flake %#x taken by rider %d at tick %d: node %d; location %d bit %d (%s); records %d / %d",
                id, rider, Tick(), NodeType(id), loc, bit, found ? "its pool" : "in NO pool",
                found ? (int)HasBit(Record(0), loc, bit) : -1, found ? (int)HasBit(Record(1), loc, bit) : -1);
    }
    // the game's chime, the own take only; every run of the tick alike (round K10b: no First(), so a re-simulation's
    // call matches the first run's in pc/net/sndseam.cpp rather than undoing it: a rollback cut the chime)
    if (rider == PcNetViewRider())
        cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), 5, 0, 1.0f);
    const int peak = found ? cBELibrary_locationDB[loc].segmentID : cBENewRaceInterface_newRace.iLocationIdx >= 0
                     ? cBELibrary_locationDB[cBENewRaceInterface_newRace.iLocationIdx].segmentID : 0;
    const int cash = cBEEconInterface_getCollectableCash(cBE_getInterface_Fv(cBE_getBE(), 11), peak);
    int paid = 0;
    for (int p = 0; p < kCareers; p++) {
        cBECharProfileDB* r = Record(p);
        const int slot = PcCtmCareerSlot(p);
        cGame* g = SSXApp ? SSXApp->Game : 0;
        if (!r || slot < 0 || !g || !g->AI || !g->AI->Riders[slot])
            continue;
        if (PcCtmWorldRiderParked(slot))
            continue;                       // round K12: a parked rider's career earns nothing (CTM3_TECH.md 5.6)
        if (found) {
            if (HasBit(r, loc, bit))
                continue;                   // (this career had it: nothing again)
            SetBit(r, loc, bit);
        }
        Enter(p);
        cRider_flagEventAddCollectible(g->AI->Riders[slot], peak, cash);   // the cash, its popup, the explore check
        Leave();
        sS.paid[p]++;
        paid |= 1 << p;
    }
    sS.takes++;
    if (First())
        HostLog("ctm", "co-op: rider %d took collectible %#x at tick %d: location %d bit %d, $%d to %s", rider, id,
                Tick(), loc, bit, cash, paid == 3 ? "both careers" : paid == 1 ? "the host's career only"
                : paid == 2 ? "the partner's career only" : "neither (both had it)");
    const int view = PcNetViewRider();
    if (found && paid && view >= 0 && view < kCareers && view != rider && (paid >> view & 1))
        QueueAlert(id, loc, bit, rider);    // (a re-run's take too: the partner's mostly arrives in one)
    return 1;
}

/**
 * career_collect_keep (cCollectPool_collectInst, profile 0's bit found; pc_hook.h): in a co-op world the instance stays
 * unless profile 1's record has bit @p bit of the race's location (the section's, pc/ctm/world.cpp) too (S5: dead at
 * load only when both have it). @return 1 keep it in the world
 */
extern "C" int PcHook_career_collect_keep(int bit, int poolId)
{
    if (!sS.on || !PcCtmCoop() || (!PcCtmWorldOn() && !PcCtmEventOn()) || bit < 0 || bit >= kPoolIds)
        return 0;
    const int loc = cBELibrary_raceDB.iLocationIdx + poolId;
    if (loc < 0 || loc >= kLocations)
        return 0;
    return !HasBit(Record(1), loc, bit);
}

/**
 * career_collect_count (cCollectPool_collectCount; pc_hook.h): in a co-op world the count of pool @p poolId's
 * instances both records have at the race's location (S19), into @p out. @return 1 handled
 */
extern "C" int PcHook_career_collect_count(int poolId, int* out)
{
    if (!sS.on || !PcCtmCoop() || (!PcCtmWorldOn() && !PcCtmEventOn()) || !out)
        return 0;
    const int loc = cBELibrary_raceDB.iLocationIdx + poolId;
    const cBECharProfileDB *a = Record(0), *b = Record(1);
    if (loc < 0 || loc >= kLocations || !a || !b)
        return 0;
    int n = 0;
    for (int i = 0; i < 64; i++)
        n += HasBit(a, loc, i) && HasBit(b, loc, i);
    *out = n;
    return 1;
}

/**
 * career_awards (cRiderMetrix::evAddCash, around its earnings award; pc_hook.h): with @p on 1 the award targets of
 * the profile of AI index @p aiIndex's rider stand in the game's globals, with 0 the previous ones come back (S13).
 */
extern "C" void PcHook_career_awards(int aiIndex, int on)
{
    if (!sS.on || !PcCtmCoop())
        return;
    if (!on) {
        Leave();
        return;
    }
    int p = 0;
    for (int k = 0; k < kCareers; k++)
        if (PcCtmCareerSlot(k) == aiIndex)
            p = k;
    Enter(p);
}

extern "C" void PcCtmCoopAwardsEnter(int profile)
{
    if (sS.on && PcCtmCoop())
        Enter(profile);
}

extern "C" void PcCtmCoopAwardsLeave(void)
{
    if (sS.on && PcCtmCoop())
        Leave();
}

/**
 * career_hud_location (cOVStateHUD1P::renderCollectibles; pc_hook.h): in a co-op world the collectibles' row reads the
 * shown rider's own location into @p id (presentation).
 */
extern "C" void PcHook_career_hud_location(int* id)
{
    if (!sS.on || !PcCtmCoop() || !id)
        return;
    const int loc = PcCtmWorldRiderLocation(PcNetViewRider());
    if (loc >= 0 && loc < kLocations)
        *id = loc;
}

extern "C" void PcCtmCoopHudRender(struct cUIState* state)
{
    static int hud;
    PcCtmMissionHudRender(state);           // round K10: the Big Challenge offer's card, the notices (coopmission.cpp)
    if (PcCtmCoop() && state && !cRenderToggles_m_DisableHUD) {     // round K11: the gate's ask (world.cpp)
        static int hudName;
        if (!hudName)
            hudName = GetHashValue32("hud");
        if (state->mHashName == hudName)
            PcCtmGateHudRender((cOVStateHUD1P*)state);
    }
    if (!sC.on || !PcCtmCoop() || !state || !sC.alerts || cRenderToggles_m_DisableHUD)
        return;
    if (!hud)
        hud = GetHashValue32("hud");
    if (state->mHashName != hud)
        return;
    const int view = PcNetViewRider();
    const cBECharProfileDB* r = view >= 0 && view < kCareers ? Record(view) : 0;
    if (!r)
        return;
    const bool online = PcNetSessionOn() && !PcNetIsServer();
    const unsigned long long now = HostMonotonicNs();
    Alert* show = 0;
    for (int i = 0; i < sC.alerts && !show; i++) {
        Alert& a = sC.alert[i];
        if (a.done)
            continue;
        if (!a.shownNs) {
            if (online && PcNetConfirmedTick() < a.tick)
                continue;                   // (not confirmed yet: a rollback may still undo it)
            if (!HasBit(r, a.loc, a.bit)) {
                a.done = 1;                 // (undone by a rollback)
                continue;
            }
            a.shownNs = now;
            if (sC.alertLogs++ < 50)
                HostLog("ctm", "co-op: the partner's alert on this screen: rider %d's collectible %#x (location %d, "
                        "%d/%d), taken at tick %d", a.taker, a.inst, a.loc, r->mCollectibles[a.loc].cTotalCollected,
                        cBELibrary_secCollectibles[a.loc], a.tick);
        }
        if ((now - a.shownNs) / 1e9 >= kAlertSeconds) {
            a.done = 1;
            continue;
        }
        show = &a;
    }
    while (sC.alerts && sC.alert[0].done) {
        memmove(&sC.alert[0], &sC.alert[1], (kAlerts - 1) * sizeof(Alert));
        sC.alerts--;
    }
    if (!show)
        return;
    cOVStateHUD1P* h = (cOVStateHUD1P*)state;
    const float age = (float)((now - show->shownNs) / 1e9);
    char text[64];
    snprintf(text, sizeof text, "Partner: Collectible %d/%d", r->mCollectibles[show->loc].cTotalCollected,
             cBELibrary_secCollectibles[show->loc]);
    const float fade = age > kAlertSeconds - 0.5f ? (kAlertSeconds - age) * 2.0f : 1.0f;
    const float argb[4] = {fade < 0.0f ? 0.0f : fade, 1.0f, 1.0f, 1.0f};
    if (!PcNetCardBegin(h))
        return;
    PcNetCardText(h, 1, text, 320.0f, 112.0f, 0, 1.0f, argb);
    PcNetCardEnd();
}
