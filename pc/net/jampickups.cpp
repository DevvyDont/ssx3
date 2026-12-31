// pc/net/jampickups.cpp: a Jam's own pickups on SSX 3's courses (round JP; docs/online/MODES_ONLINE.md section 13).
// Host build only; nothing runs outside a Jam (pc/net/format.cpp).
//
// SSX 3's trick courses carry world-script pickups: trick multipliers (x2-x10, Slopestyle), point icons (+2000 to
// +10000, every trick course) and the career's collectibles. Each is an instance whose focus script makes a move node
// with a halo and a magnet (cMagnetModifier, radius 400 or 200). The game's rule (one shared world): the first human
// that touches the magnet takes it (runCollide stores its being), the pickup flies to that rider (update) and, within
// 50 units, its collide script gives the effect to that rider (AIEvent: points, or a multiplier in the air or on a
// rail; Collect: the collectible's cash) and hides the instance until it leaves every human's focus. In a Jam every
// rider has its own:
//  - Touch (hook jam_pickup_touch, cMagnetModifier::runCollide): the shared magnet never takes a rider. A human that
//    touches a pickup it has not taken in the heat, and has not in flight, starts its own flight from the pickup's
//    place (a PcJamFlight in the format's page: the rollback set).
//  - Flight (PcNetJamPickupsTick, hook tick_end, re-simulated ticks too): cMagnetModifier::update's step per flight;
//    within 50 units (or a step past the rider) the rider takes it.
//  - Take: the slot's bit is set and the pickup's own collide script runs for that rider (cWScriptMan's being and
//    instance) with only its effect: hook wscript_callc answers AIEvent (cRider::flagEventWorld, as AIEventFunc) and
//    Collect (the collectible's cash and event for that rider; no career record) and drops every other call (the
//    debounce, the halo's removal, the burst, MakeDead: the shared object stays as it is for the others).
//  - Drawing (hooks jam_pickup_hidden, jam_pickup_flight, jam_pickup_xf, jam_pickup_box: cMoveNode::render;
//    presentation only): the shown rider's (the local rider, or the watched one while spectating) taken pickups are
//    not drawn; one in flight to it is drawn and culled at its flight's place, its halo with it (round PM, fork issue
//    #39: the X's flight, which only the game's rule showed, and the icons' glow). The take's sound plays for the shown
//    rider only (the game's icon sound plays for a local human; a watched rider's is played here; the collectible's
//    chime, which the game plays for any taker, only for the shown rider).
//  - Bursts (round PM, fork issue #39): the collide script's AddParticle (the take's particle burst, which the game
//    adds to the shared move node) is the shown rider's only: its parameters (AddParticleFunc's defaults and the
//    script's arguments) go to an emitter in host memory at the take's place, stepped on first-run ticks and drawn
//    after the game's particles (hook track_particles_render). Another rider's take draws none on this screen; nothing
//    of it is in the rollback set or reads BXrand (this file's seeds), and a take re-simulated within 2 s of one
//    already shown is not shown again.
//  - Heats: the format's heat restart clears the state; the world's restart rebuilds the shared pickups.
// Each rider takes a pickup once per heat (the game brings one back only after it left every human's focus: on these
// one-way courses, not within a run). Showoff, races and offline play keep the game's shared rule.

#include <new>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "object/being.h"
#include "object/effectmodifier.h"
#include "object/movenode.h"
#include "object/magnetmodifier.h"
#include "object/modifierblock.h"
#include "luno/lunovar.h"
#include "render/particle.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "wscript/wscriptcache.h"
#include "wscript/wscriptman.h"

#include "../../host/plat/hostlog.h"
#include "jampickups.h"
#include "../ctm/coopmission.h"
#include "rollback.h"

struct cSSXAudio;
struct cBEInterface;
extern cWScriptMan* cWScriptMan_TheWScriptMan;
extern "C" int cWorld_getWScriptHeaderId(void* world, tInstanceRecord* inst, int flag)
    __asm__("getWScriptHeaderId__C6cWorldPC15tInstanceRecordi");
extern "C" float cObjectInterface_getUpdateTime();
extern "C" t4Vector* cObjectInterface_getPosition(int id);
extern "C" cBeing* cObjectInterface_getBeing(int id);
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" void cSSXAudio_PlayIconSound(void*, int, void*, float)
    __asm__("PlayIconSound__9cSSXAudio9eIconTypeP6cRiderf");
extern "C" void* cBE_getBE();
cBEInterface* cBE_getInterface_Fv(void* be, int kind) __asm__("cBE_getInterface__Fv");
extern "C" int cBENewRaceInterface_getLocationPeak1(void* iface);
extern "C" int cBEEconInterface_getCollectableCash(void* self, int level);
extern "C" void cRider_flagEventAddCollectible(void* rider, int level, int a2)
    __asm__("flagEventAddCollectible__6cRiderii");
extern "C" void cInstanceNode_buildMeshMat(tInstanceRecord* inst, int mesh, t4Matrix* out);
extern "C" void cObjectInterface_renderSimpleLightHalo(t4Vector* pos, void* colour, int type, float size, float angle);
extern const int AddParticleFunc_types[];   // AddParticle's argument types (eLunoVar_Int / eLunoVar_Float per word)

namespace {

enum {
    kFuncAddParticle = 25,      // gLunoCFunctions: AddParticleFunc (the take's burst)
    kFuncAIEvent = 27,          // gLunoCFunctions: AIEventFunc
    kFuncCollect = 39,          // CollectFunc
    kFuncCurrentInstance = 61,  // CurrentInstanceFunc (a query)
    kFuncIsIconEnabled = 99,    // IsIconEnabledFunc (a query)
    kIconTrickMultiplier = 2,   // cSSXAudio::PlayIconSound's kinds
    kIconPoints = 3,
    kIconCollectible = 5,
    kWorldTrickMultiplier = 3,  // cRider::flagEventWorld's kinds
    kWorldPoints = 6,
};

/** The take in progress (set while the pickup's collide script runs for one rider). */
struct Take {
    int on;
    int slot;
    cRider* rider;
    float at[3];                // round PM: the take's place (the flight's end, or the pickup's at a touch)
};
Take sTake;

enum {
    kBursts = 16,               ///< bursts alive at once (one lasts about 1 s)
    kBurstWords = 0xE0 / 4,     ///< AddParticle's parameter block (tParticleData and its instance id)
    kBurstInstWord = 0xD8 / 4,  ///< the block's instance id (-1: the script's instance)
    kShown = 32,                ///< the takes shown (a re-simulated take is not shown twice)
    kShownTicks = 120,          ///< the same pickup and slot within 2 s: the same take
    kBurstTicks = 180,          ///< an endless burst's end (the game's ends with its node's debounce: 1 s)
};

/** A burst: an emitter in host memory (never the rollback set's), as the game's cParticleModifier holds one. */
struct Burst {
    unsigned char mem[sizeof(cStaticEmitter)] __attribute__((aligned(16)));
    int used;
    int ticks;                  ///< first-run ticks alive (an endless one ends at kBurstTicks)
    cStaticEmitter* em() { return (cStaticEmitter*)mem; }
};
Burst sBurst[kBursts];

/** A take whose burst was shown (rid, slot, AI tick). */
struct Shown {
    unsigned int rid;
    int slot, tick;
};
Shown sShown[kShown];
int sShownNext;
unsigned int sBurstRng = 0x9E3779B9u;   ///< the bursts' generator (xorshift32): never BXrand

/** Diagnostics (first runs only, never in the rollback set). */
struct Stats {
    int touches;                // a rider touched its own taken or in-flight pickup (0 with jam_object_hits)
    int takes;
    int logged;
    int dropped;                // ticks a rider's own taken or in-flight pickup left its hits (jam_object_hits)
    int freed;                  // of those, ticks another hit stayed (the collision went to it, not to the pickup)
    int bursts;                 // round PM: bursts shown (the shown rider's takes)
    int burstsOther;            // another rider's take: no burst on this screen
    int burstsAgain;            // a re-simulated take already shown
    int burstsLogged;
};
Stats sStats;

cRider* RiderOf(int aiIndex)
{
    cAI* ai = SSXApp && SSXApp->Game ? SSXApp->Game->AI : 0;
    return ai && aiIndex >= 0 && aiIndex < 6 ? ai->Riders[aiIndex] : 0;
}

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

PcJamPickup* Find(PcJamPickups* s, unsigned int rid, int add)
{
    for (int k = 0; k < s->n; k++)
        if (s->pickup[k].rid == rid)
            return &s->pickup[k];
    if (!add || s->n >= kPcJamPickups)
        return 0;
    PcJamPickup* p = &s->pickup[s->n++];
    p->rid = rid;
    p->taken = 0;
    return p;
}

PcJamFlight* FlightOf(PcJamPickups* s, unsigned int rid, int slot)
{
    for (int k = 0; k < kPcJamFlights; k++)
        if (s->flight[k].slot == slot + 1 && s->flight[k].rid == rid)
            return &s->flight[k];
    return 0;
}

/** The magnet node of @p node's pickup, or null (not a pickup: no magnet root transform). */
cMagnetModifier* MagnetOf(cMoveNode* node)
{
    tModifierBlock* b = node ? node->ModifierBlock : 0;
    cTransformModifier* t = b ? b->RootTransform : 0;
    if (!t || t->getTransformType() != cTransformModifier::kTransform_Magnet)
        return 0;
    return static_cast<cMagnetModifier*>(t);
}

/** Whether the shown rider is @p r and another machine's (its icon sounds are not played by the game). */
int ShownRemote(int slot, const cRider* r)
{
    return slot == PcNetFormatJamShownSlot() && r && !(r->mIsHuman && r->mIsLocal) && !PcRollbackResimulating();
}

/**
 * The take: slot @p slot's rider takes pickup @p rid at @p at (x, y, z). Its bit is set and its collide script runs
 * for that rider with only its effect (wscript_callc below), as cWScriptMan::doOnCollideScript runs it for the game's
 * taker.
 */
void Land(PcJamPickups* s, unsigned int rid, int slot, const float* at)
{
    PcJamPickup* p = Find(s, rid, 1);
    const int aiIndex = PcNetFormatJamRider(slot);
    cRider* r = RiderOf(aiIndex);
    tInstanceRecord* inst = InstanceOf(rid);
    if (p)
        p->taken |= 1u << slot;
    cWScriptMan* m = cWScriptMan_TheWScriptMan;
    if (!r || !inst || !m)
        return;
    int id = cWorld_getWScriptHeaderId(m->World, inst, kInstScript_Collide);
    if (id == -1)
        return;
    const int being = m->Being;
    tInstanceRecord* const was = m->Inst;
    cWScriptProcess* const process = m->CurrentProcess;
    cWScriptTask* const task = m->CurrentTask;
    m->Being = aiIndex;
    m->Inst = inst;
    m->CurrentProcess = 0;
    m->CurrentTask = 0;
    sTake.on = 1;
    sTake.slot = slot;
    sTake.rider = r;
    for (int i = 0; i < 3; i++)
        sTake.at[i] = at[i];
    m->runScript(tResourceID(id));
    sTake.on = 0;
    m->Being = being;
    m->Inst = was;
    m->CurrentProcess = process;
    m->CurrentTask = task;
    if (!PcRollbackResimulating()) {
        sStats.takes++;
        if (sStats.logged < 400) {
            sStats.logged++;
            HostLog("jam", "slot %d (rider %d) took pickup %#x (its own) at AI tick %d: points %d, multiplier %g", slot,
                    aiIndex, rid, SSXApp->Game->AI->AITick, r->mMetrix ? r->mMetrix->Totals.TotalPoints : -1,
                    r->mMetrix ? (double)r->mMetrix->CurTrickPointMult : 0.0);
        }
    }
}

/** AIEvent for the taker (AIEventFunc's call: Being -1 is the script's rider, here the taker). */
void TakeEvent(const luno_cLunoCArg* args, int n)
{
    int ev = 0;
    float amt = 0.0f;
    for (int k = 0; k < n; k++) {
        const luno_cLunoVar& v = args[k].Arg;
        const float f = v.Type == eLunoVar_Float ? v.Data.Float : (float)v.Data.Int;
        if (args[k].Index == 1)
            ev = v.Type == eLunoVar_Float ? (int)v.Data.Float : v.Data.Int;
        else if (args[k].Index == 2)
            amt = f;
    }
    cRider* r = sTake.rider;
    const int motion = r->getMotionState();
    r->flagEventWorld(ev, amt);
    if (ShownRemote(sTake.slot, r)) {        // the game plays a local human's icon sound only
        if (ev == kWorldPoints)
            cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), kIconPoints, 0, 1.0f);
        else if (ev == kWorldTrickMultiplier && (motion == MS_Air || motion == MS_Railslide))
            cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), kIconTrickMultiplier, 0, amt);
    }
}

/**
 * Collect for the taker (CollectFunc, then cWScriptMan::collect): the cash and the add-collectible event for that
 * rider, the chime for the shown rider only. The pool's collected bit (cCollectPool::collect: the career's record,
 * which a restart's CollectInst reads to leave a collected one dead) is not set: each rider has its own collectibles
 * in every heat, and an online race keeps no career record (pc/net/race.cpp puts the player's profiles back).
 * @return Collect's result (1: collected)
 */
int TakeCollect(const luno_cLunoCArg* args, int n)
{
    cRider* r = sTake.rider;
    if (r->isComputer())
        return 0;
    int pool = -1;
    for (int k = 0; k < n; k++)
        if (args[k].Index == 0)
            pool = args[k].Arg.Type == eLunoVar_Float ? (int)args[k].Arg.Data.Float : args[k].Arg.Data.Int;
    if (pool == -1)
        return 0;
    cWScriptMan* m = cWScriptMan_TheWScriptMan;
    if (*(int*)&m->CollectPools[0] == pool) {
        if (sTake.slot == PcNetFormatJamShownSlot() && !PcRollbackResimulating())
            cSSXAudio_PlayIconSound(cAudioInterface_bxAudio(), kIconCollectible, 0, 1.0f);
        void* newRace = cBE_getInterface_Fv(cBE_getBE(), 0);
        void* econ = cBE_getInterface_Fv(cBE_getBE(), 11);
        const int lvl = cBENewRaceInterface_getLocationPeak1(newRace);
        const int cash = cBEEconInterface_getCollectableCash(econ, lvl);
        cRider_flagEventAddCollectible(r, lvl, cash);
        if (!PcRollbackResimulating())
            HostLog("jam", "slot %d took collectible %#x: peak %d, cash %d (the game's collect for that rider)",
                    sTake.slot, m->Inst->m_RID, lvl, cash);
    }
    return 1;
}

/** The bursts' generator (xorshift32). */
unsigned int BurstRand()
{
    unsigned int x = sBurstRng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sBurstRng = x;
    return x;
}

/** A seed as tParticleEmitter::randomize makes one from BXrand: mantissa = the draw's low 23 bits, in [1, 2). */
float BurstSeed()
{
    unsigned int u = (BurstRand() & 0x7FFFFFu) | 0x3F800000u;
    float f;
    memcpy(&f, &u, 4);
    return f;
}

/** AddParticleFunc's defaults (its first call's sAddParticleDefaults; the Jam's takes never ran it). */
void BurstDefaults(tParticleData* d)
{
    memset(d, 0, sizeof *d);
    d->NumParticles = 1;
    d->Duration = -1.0f;
    d->Damp = 1.0f;
    d->Size = 4.0f;
    d->StartColA = 1.0f;
    d->EndColA = d->EndColR = d->EndColG = d->EndColB = 1.0f;
    d->R0A = 1.0f;
    d->R1A = 1.0f;
    d->TextureId = 16;
    d->NumFlipTextures = 1;
    d->FlipTextureRate = 20.0f;
}

/** Whether slot @p slot's take of @p rid was shown within kShownTicks of AI tick @p tick (else it is noted). */
int ShownBefore(unsigned int rid, int slot, int tick)
{
    for (int k = 0; k < kShown; k++) {
        const Shown& w = sShown[k];
        if (w.rid == rid && w.slot == slot + 1 && w.tick - tick < kShownTicks && tick - w.tick < kShownTicks)
            return 1;
    }
    Shown& w = sShown[sShownNext];
    sShownNext = (sShownNext + 1) % kShown;
    w.rid = rid, w.slot = slot + 1, w.tick = tick;
    return 0;
}

/**
 * AddParticle for the taker (round PM, fork issue #39): the game's burst (cMoveNode::addParticle's cParticleModifier
 * on the shared node) as an emitter in host memory at the take's place, for the shown rider's takes only. The block
 * is AddParticleFunc's (its defaults, each argument stored by its field type, LifeR at most Life); the emitter is set
 * up as the modifier's (cStaticEmitter::setupEmitter) with this file's seeds in place of BXrand's.
 */
void TakeBurst(const luno_cLunoCArg* args, int n)
{
    cWScriptMan* m = cWScriptMan_TheWScriptMan;
    const unsigned int rid = m && m->Inst ? m->Inst->m_RID : 0;
    const int tick = SSXApp && SSXApp->Game && SSXApp->Game->AI ? SSXApp->Game->AI->AITick : 0;
    const int resim = PcRollbackResimulating();
    if (sTake.slot != PcNetFormatJamShownSlot()) {
        if (!resim)
            sStats.burstsOther++;
        return;                         // another rider's take: its burst is not on this screen
    }
    if (ShownBefore(rid, sTake.slot, tick)) {
        sStats.burstsAgain++;
        return;
    }
    unsigned int buf[kBurstWords];
    tParticleData* d = (tParticleData*)buf;
    BurstDefaults(d);
    buf[kBurstInstWord] = 0xFFFFFFFFu;
    for (int k = 0; k < n; k++) {
        const int idx = args[k].Index;
        if (idx < 0 || idx >= kBurstWords)
            continue;
        if (args[k].Arg.Type != AddParticleFunc_types[idx] && AddParticleFunc_types[idx] == eLunoVar_Float) {
            const float f = (float)args[k].Arg.Data.Int;    // setArgField: an int where the field is a float
            memcpy(&buf[idx], &f, 4);
        } else {
            buf[idx] = (unsigned int)args[k].Arg.Data.Int;
        }
    }
    if (d->LifeR > d->Life)
        d->LifeR = d->Life;
    tInstanceRecord* inst = buf[kBurstInstWord] == 0xFFFFFFFFu ? (m ? m->Inst : 0) : InstanceOf(buf[kBurstInstWord]);
    if (!inst)
        return;
    t4Matrix xf;
    cInstanceNode* node = inst->m_pActiveNode;
    if (node)
        xf = *node->getRootTransform();
    else
        memcpy(&xf, &inst->m_fmTransform, sizeof xf);
    if (buf[kBurstInstWord] == 0xFFFFFFFFu) {   // the taken pickup's: where the take was (the game's node was there)
        xf.row[3].x = sTake.at[0];
        xf.row[3].y = sTake.at[1];
        xf.row[3].z = sTake.at[2];
    }
    int k = 0;
    while (k < kBursts && sBurst[k].used)
        k++;
    if (k == kBursts)
        return;
    cStaticEmitter* e = new (sBurst[k].mem) cStaticEmitter;
    e->mNumFlipTextures = d->NumFlipTextures;
    e->mFlipTextureRate = d->FlipTextureRate;
    e->TextureId = d->TextureId;
    e->BlendMode = d->BlendMode;
    const float life = d->Life + d->LifeR * 0.5f;
    e->Duration = d->Duration < 0.0f ? d->Duration : d->Duration + life;
    t4Vector force;
    force.x = d->ForceX, force.y = d->ForceY, force.z = d->ForceZ, force.w = 0.0f;
    e->Emitter.init(d->NumParticles, d->NumBlur, d->Duration >= 0.0f ? d->Duration : life, d->BlurStep, force,
                    d->Damp);
    e->Emitter.setupEmitter(xf, d, e->BoundBox, 0.0f);   // seed 0: no randomize (BXrand); the seeds below
    tParticleEmitter& p = e->Emitter;
    p.SeedX0 = BurstSeed(), p.SeedX1 = BurstSeed(), p.SeedV0 = BurstSeed(), p.SeedV1 = BurstSeed();
    p.SeedV2 = BurstSeed(), p.SeedC0 = BurstSeed(), p.SeedC1 = BurstSeed(), p.SeedSize = BurstSeed();
    p.SeedLife = BurstSeed();
    sBurst[k].used = 1;
    sBurst[k].ticks = 0;
    sStats.bursts++;
    if (sStats.burstsLogged < 40) {
        sStats.burstsLogged++;
        HostLog("jam", "burst: slot %d's take of pickup %#x at AI tick %d%s: %d particles, texture %d, blend %d, "
                "duration %g, life %g at (%.0f, %.0f, %.0f)", sTake.slot, rid, tick, resim ? " (re-simulated)" : "",
                d->NumParticles, d->TextureId, d->BlendMode, (double)d->Duration, (double)d->Life,
                (double)xf.row[3].x, (double)xf.row[3].y, (double)xf.row[3].z);
    }
}

/** The bursts end (no Jam: a race left, or another format). */
void BurstsClear()
{
    for (int k = 0; k < kBursts; k++)
        sBurst[k].used = 0;
}

} // namespace

/**
 * jam_pickup_touch (cMagnetModifier::runCollide): in a Jam the shared magnet takes no rider; a human touching a pickup
 * it has neither taken nor in flight starts its own flight. @return 1 in a Jam (the game's rule skipped), else 0
 */
extern "C" int PcHook_jam_pickup_touch(struct cMagnetModifier* magnet, int being)
{
    PcJamPickups* s = PcNetFormatJamPickups();
    if (!s || !magnet || !magnet->Instance)
        return 0;
    const int slot = PcNetFormatJamSlot(being);
    cBeing* b = cObjectInterface_getBeing(being);
    if (slot < 0 || !b || !b->isHuman())
        return 1;
    const unsigned int rid = magnet->Instance->m_RID;
    PcJamPickup* p = Find(s, rid, 1);
    if ((p && (p->taken >> slot & 1)) || FlightOf(s, rid, slot)) {
        if (!PcRollbackResimulating())
            sStats.touches++;
        return 1;
    }
    for (int k = 0; k < kPcJamFlights; k++) {
        PcJamFlight& f = s->flight[k];
        if (f.slot)
            continue;
        f.rid = rid;
        f.slot = slot + 1;
        f.off[0] = magnet->Offset.x;
        f.off[1] = magnet->Offset.y;
        f.off[2] = magnet->Offset.z;
        f.time = 0.0f;
        f.speed = magnet->Speed;
        return 1;
    }
    const float at[3] = {magnet->Offset.x, magnet->Offset.y, magnet->Offset.z};
    Land(s, rid, slot, at);     // no free flight (24 at once): taken at the touch
    return 1;
}

/**
 * wscript_callc (luno's VM, a C call): during a Jam's take, the pickup's collide script gives only its effect to the
 * taker: AIEvent and Collect are answered here, the queries run, every other call is dropped (nil).
 * @return 1 when handled (*ret set)
 */
extern "C" int PcHook_wscript_callc(int func, int numArgs, void* args, void* ret)
{
    if (!sTake.on)
        return PcCtmMissionCallC(func, numArgs, args, ret);    // round K10: co-op Big Challenges (pc/ctm)
    if (func == kFuncCurrentInstance || func == kFuncIsIconEnabled)
        return 0;
    luno_cLunoVar* r = (luno_cLunoVar*)ret;
    r->Type = eLunoVar_Nil;
    r->Data.Int = 0;
    if (func == kFuncAddParticle) {
        TakeBurst((const luno_cLunoCArg*)args, numArgs);
    } else if (func == kFuncAIEvent) {
        TakeEvent((const luno_cLunoCArg*)args, numArgs);
    } else if (func == kFuncCollect) {
        r->Type = eLunoVar_Int;
        r->Data.Int = TakeCollect((const luno_cLunoCArg*)args, numArgs);
    }
    return 1;
}

/** Hook tick_end: each flight steps as cMagnetModifier::update and lands within 50 units of its rider. */
extern "C" void PcNetJamPickupsTick(struct cGame* game)
{
    (void)game;
    PcJamPickups* s = PcNetFormatJamPickups();
    if (!s) {
        BurstsClear();
        return;
    }
    if (!PcRollbackResimulating()) {    // round PM: the bursts step on first runs (presentation)
        const float dt = 1.0f / 60.0f;
        for (int k = 0; k < kBursts; k++) {
            if (!sBurst[k].used)
                continue;
            cStaticEmitter* e = sBurst[k].em();
            e->update(dt);
            if (e->Duration == 0.0f || ++sBurst[k].ticks >= kBurstTicks)
                sBurst[k].used = 0;     // a timed burst's end (cParticleModifier::update's Complete)
        }
    }
    for (int k = 0; k < kPcJamFlights; k++) {
        PcJamFlight& f = s->flight[k];
        if (!f.slot)
            continue;
        const int slot = f.slot - 1;
        const int aiIndex = PcNetFormatJamRider(slot);
        if (aiIndex < 0) {
            f.slot = 0;
            continue;
        }
        f.time += cObjectInterface_getUpdateTime();
        const t4Vector* pos = cObjectInterface_getPosition(aiIndex);
        const float d[3] = {pos->x - f.off[0], pos->y - f.off[1], pos->z - f.off[2]};
        const float len = __builtin_sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        int land = len < 50.0f;
        if (!land) {
            const float k2 = f.speed / len * f.time;
            const float step[3] = {d[0] * k2, d[1] * k2, d[2] * k2};
            if (len < __builtin_sqrtf(step[0] * step[0] + step[1] * step[1] + step[2] * step[2])) {
                land = 1;
                for (int i = 0; i < 3; i++)
                    f.off[i] = d[i] + f.off[i];   // the rider's place
            } else {
                for (int i = 0; i < 3; i++)
                    f.off[i] += step[i];
            }
        }
        if (land) {
            const unsigned int rid = f.rid;
            const float at[3] = {f.off[0], f.off[1], f.off[2]};
            f.slot = 0;
            Land(s, rid, slot, at);
        }
    }
}

/** jam_pickup_hidden (cMoveNode::render; presentation only): @return 1 when the shown rider took this pickup */
extern "C" int PcHook_jam_pickup_hidden(struct cMoveNode* node)
{
    PcJamPickups* s = PcNetFormatJamPickups();
    if (!s)
        return PcCtmMissionIconHidden(node);    // round K10: a co-op career's Big Challenge icons per rider (pc/ctm)
    if (!node || !node->Instance || !MagnetOf(node))
        return 0;
    const int slot = PcNetFormatJamShownSlot();
    const PcJamPickup* p = slot >= 0 ? Find(s, node->Instance->m_RID, 0) : 0;
    return p && (p->taken >> slot & 1);
}

/**
 * The way pickup @p node has flown to the shown rider: its flight's place less its home (the shared magnet's Offset,
 * which a Jam never moves). @return 0 when it is not in flight to the shown rider
 */
static int FlightMove(cMoveNode* node, float* d)
{
    PcJamPickups* s = PcNetFormatJamPickups();
    cMagnetModifier* g = s && node && node->Instance ? MagnetOf(node) : 0;
    const int slot = PcNetFormatJamShownSlot();
    const PcJamFlight* f = g && slot >= 0 ? FlightOf(s, node->Instance->m_RID, slot) : 0;
    if (!f)
        return 0;
    d[0] = f->off[0] - g->Offset.x;
    d[1] = f->off[1] - g->Offset.y;
    d[2] = f->off[2] - g->Offset.z;
    return 1;
}

/**
 * jam_pickup_flight (cMoveNode::render, before its modifier block's render; presentation only): a pickup in flight to
 * the shown rider. The block (its halo at home) is not rendered: its halos are drawn here at the flight's place, as
 * cHaloModifier::render draws each (the instance's mesh matrix's translation, moved by the flight's way), so the
 * icon's glow flies with it as in the game's rule (round PM, fork issue #39). @return 1 when it is in flight to the
 * shown rider
 */
extern "C" int PcHook_jam_pickup_flight(struct cMoveNode* node)
{
    float d[3];
    if (!FlightMove(node, d))
        return 0;
    for (cEffectLink* e = node->ModifierBlock ? node->ModifierBlock->Effect.Next : 0; e; e = e->Next) {
        if (e->getType() != cEffectLink::kEffect_Halo)
            continue;
        cHaloModifier* h = static_cast<cHaloModifier*>(e);
        t4Matrix m;
        cInstanceNode_buildMeshMat(h->Instance, h->Mesh, &m);
        t4Vector at = m.row[3];
        at.x += d[0], at.y += d[1], at.z += d[2];
        cObjectInterface_renderSimpleLightHalo(&at, &h->Color, h->Type, h->Radius, h->Angle);
    }
    return 1;
}

/**
 * jam_pickup_xf (cMoveNode::render, the model's transform): a pickup in flight to the shown rider, at its place. The
 * transform moves by the flight's way from home: the root transform's translation goes to the flight's place, and the
 * identity that a model with animation matrices is drawn with (the trick multipliers' spinning X: its matrices hold
 * the world transform at home) becomes that move. Round PM (fork issue #39): the flight's place replaced the identity's
 * translation, which drew such a pickup at about twice its coordinates, out of sight, from its flight's first tick.
 */
extern "C" void PcHook_jam_pickup_xf(struct cMoveNode* node, void* xf)
{
    static t4Matrix sFlightXf;
    const t4Matrix** m = (const t4Matrix**)xf;
    float d[3];
    if (!m || !*m || !FlightMove(node, d))
        return;
    sFlightXf = **m;
    sFlightXf.row[3].x += d[0];
    sFlightXf.row[3].y += d[1];
    sFlightXf.row[3].z += d[2];
    *m = &sFlightXf;
}

/**
 * jam_pickup_box (cMoveNode::render, its cull box; round PM, fork issue #39): a pickup in flight to the shown rider is
 * culled at its flight's place, as the game's box moves with its magnet (cMoveNode::updateOverlapSystem). The shared
 * magnet's stays at home, which the camera passes before the flight ends: the pickup would be culled there, or drawn
 * without the clip flag where its model crosses the screen's edge.
 */
extern "C" void PcHook_jam_pickup_box(struct cMoveNode* node, void* box)
{
    static tBoundBox sFlightBox;
    const tBoundBox** b = (const tBoundBox**)box;
    float d[3];
    if (!b || !*b || !FlightMove(node, d))
        return;
    sFlightBox = **b;
    sFlightBox.MinPoint.x += d[0], sFlightBox.MinPoint.y += d[1], sFlightBox.MinPoint.z += d[2];
    sFlightBox.MaxPoint.x += d[0], sFlightBox.MaxPoint.y += d[1], sFlightBox.MaxPoint.z += d[2];
    *b = &sFlightBox;
}

/**
 * jam_object_hits (cRider::objectIntersect, the rider's static-object hits): rider @p r's own taken or in-flight
 * pickups leave its hits, as the game's taken pickup (hidden, not collidable) is not hit: the deepest-contact pick (one
 * collision per rider and tick) goes to whatever else the rider touches.
 */
extern "C" void PcHook_jam_object_hits(struct cRider* r, struct tIntersectInfo* hits, int* n)
{
    PcJamPickups* s = PcNetFormatJamPickups();
    if (!s)
        PcCtmMissionHits(r, hits, n);       // round COCHAL: the partner's Big Challenge's objects (pc/ctm)
    if (!s || !r || !hits || !n || *n <= 0)
        return;
    const int slot = PcNetFormatJamSlot(r->mAIIndex);
    if (slot < 0)
        return;
    int keep = 0;
    for (int i = 0; i < *n; i++) {
        const tInstanceRecord* inst = hits[i].Inst;
        if (inst) {
            const PcJamPickup* p = Find(s, inst->m_RID, 0);
            if ((p && (p->taken >> slot & 1)) || FlightOf(s, inst->m_RID, slot))
                continue;
        }
        if (keep != i)
            hits[keep] = hits[i];
        keep++;
    }
    if (keep != *n && !PcRollbackResimulating()) {
        sStats.dropped++;
        sStats.freed += keep > 0;
    }
    *n = keep;
}

/**
 * From hook track_particles_render (cGame::render, after the game's particles; pc/tracks/particles.cpp): the shown
 * rider's take bursts, as cParticleModifier::render draws its emitter (cStaticEmitter::render1).
 */
extern "C" void PcNetJamPickupsRender(struct cGame* game)
{
    (void)game;
    if (!PcNetFormatJamPickups()) {
        BurstsClear();
        return;
    }
    for (int k = 0; k < kBursts; k++)
        if (sBurst[k].used)
            sBurst[k].em()->render1();
}

/** The round's counts at the process's end (the log; tests). */
__attribute__((destructor)) static void JamPickupsReport()
{
    if (sStats.takes || sStats.touches || sStats.dropped)
        fprintf(stderr, "[jam] pickups: %d own takes; own taken or in-flight pickups left a rider's hits on %d ticks, "
                "another hit stayed on %d; %d touches of an own pickup\n", sStats.takes, sStats.dropped, sStats.freed,
                sStats.touches);
    if (sStats.bursts || sStats.burstsOther)
        fprintf(stderr, "[jam] bursts: %d shown (the shown rider's takes), %d not (another rider's takes), %d "
                "re-simulated takes already shown\n", sStats.bursts, sStats.burstsOther, sStats.burstsAgain);
}
