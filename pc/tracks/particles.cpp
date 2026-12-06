// pc/tracks/particles.cpp: SSX Tricky's particle emitters (effect record 2) on imported tracks (round R2F;
// notes/tracks/TRICKY.md 24, COMPILER.md 23). Host build only.
//
// A compiled world may carry data/worlds/<world>.ptc (tools/tracks/ptcmember.py): Tricky's emitters as SSX 3
// tParticleData, their fires (an emitter, a delay, a place), the instances that fire them without a script, and the
// PARTICLE.SSH images they draw (converted at convert time from the user's disc).
// Tricky's rules (SLUS_203.26, read only; described, not transcribed; TRICKY.md 24):
//  - An emitter takes its parameters and its instance's matrix once (0x1d8490: SSX 3's tParticleEmitter_setupEmitter
//    with SizeFinal = Size); it steps 1/60 s a frame, a timed one counting its duration (plus the particles' life)
//    down and ending at 0, an endless one (duration < 0) stepping on while its instance is in the world (0x147e60).
//  - It draws with no depth write, the particle image the record names and a blend preset (0x1d8bc8).
// The port runs SSX 3's own static-emitter code (tParticleEmitter init / setupEmitter / step / stepContinous) and
// draws through the renderer's RenderParticleEmitter, as cStaticEmitter::render1 does, from hook
// track_particles_render (cGame::render, after SSX 3's own particles). The fires come from the world scripts'
// PlayAudio (SoundId mark | fire: hook track_world_sound, pc/tracks/sounds.cpp), a gem's pickup (pc/tracks/race.cpp),
// a rider's object hit (hook track_object_hits, pc/tracks/hits.cpp), the world's start, and a speed or trick boost's
// hit (round R2H): Tricky's static-object test (0x125088 -> 0x25b878, TRICKY.md 25.3: the rider's body box against the
// boost's world box, then its sphere against the boost's box through a face), run here on presented ticks because the
// port's collision never reports a trigger-only object; the boost's chain ends it (State 2), so it fires once.
// Presentation only: the emitters live in host memory, their random seeds come from this file's generator (never
// BXrand: cStaticEmitter::setupEmitter's randomize is not called), they advance on presented ticks only (nothing
// happens in a rollback's re-simulation), and no game state is read back from them.
#include <new>
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/rider.h"
#include "be/be.h"
#include "be/beintcharacter.h"
#include "be/beinterface.h"
#include "bx/appman.h"
#include "intersect/riderspheretree.h"
#include "main/game.h"
#include "render/graphicsman.h"
#include "render/particle.h"
#include "render/ps2graphicsman.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" void free(void* p);
extern "C" float sqrtf(float x);

namespace {

const unsigned int kHeader = 32;        ///< "PCTP", version, counts, the mark, the box count (ptcmember.py HEAD)
const unsigned int kImage = 20, kData = 0xD8, kFire = 76, kRow = 8, kBox = 76;
const float kRiderSphere = 100.0f;      ///< Tricky's rider sphere (cm) x the character's scale (race.cpp's)
const int kRiderResetting = 3;          ///< cRider motion state 3: the reset (race.cpp's)
const int kMaxLive = 512;               ///< emitters alive at once (Snowdream: ~90 endless ones on its props)
const int kMaxPending = 256;            ///< delayed fires
const int kMaxImages = 38;              ///< PARTICLE.SSH's table
const unsigned int kNoHandle = 0xFFFFFFFFu;
const unsigned int kMaxMember = 4u << 20;

enum { kStart = 0, kPickup = 1, kHit = 2, kBoost = 3 };

/** A boost's box (one per handle with boost rows): Tricky's static-object test against it. */
struct Box {
    unsigned int handle;
    float c[3], axis[3][3], len[3];     ///< the centre, the half-extent vectors and their lengths
    float world[6];                     ///< the world box (min, max)
    int done;                           ///< fired: the boost's chain ended it (State 2)
};

struct Fire {
    int emitter, delay;
    unsigned int target;                ///< kNoHandle: the instance that fires it
    int hasAt;
    t4Matrix at;
};

struct Row {
    unsigned int handle;
    int event, fire;
    int busy;                           ///< a hit row: presented tick before which a new hit is not taken
    int lit;                            ///< a start row: its endless emitter is alive
};

struct Image {
    char name[9];
    int w, h;
    const unsigned char* px;
    int tex;                            ///< the texture id (-1: not made yet)
};

/** A live emitter: SSX 3's static emitter (host memory) and what it came from. */
struct Live {
    cStaticEmitter em;
    int used, fire, row;                ///< row: the start row it belongs to (-1: a one-shot)
    unsigned int handle;                ///< the instance it is placed on or fired by (it ends when that leaves)
};

struct Pending {
    int fire, row, frames;
    unsigned int handle;                ///< the instance the fire is placed on, when it has no matrix of its own
};

struct Particles {
    int loaded, made;
    int nImages, nEmitters, nFires, nRows, nBoxes;
    Box* box;
    unsigned int mark;
    unsigned char* member;
    Image image[kMaxImages];
    tParticleData* data;                ///< nEmitters
    Fire* fire;
    Row* row;
    Pending pending[kMaxPending];
    int nPending;
    unsigned int rng;
    int presented;
    int fired, drawn, culled, dropped;  ///< the log
};

Particles sPt;
Live* sLive;                            ///< kMaxLive, on the heap (over 64 KB; Pool), 16-byte aligned for the type

/** Allocates the live-emitter pool at its first use (a world with particles), aligned to 16 bytes by hand. */
void Pool(void)
{
    if (sLive)
        return;
    const __UINTPTR_TYPE__ raw = (__UINTPTR_TYPE__)malloc(kMaxLive * sizeof(Live) + 15);
    if (!raw)
        HostFatal("tracks", "particles: no memory for %d emitters", kMaxLive);
    sLive = (Live*)((raw + 15) & ~(__UINTPTR_TYPE__)15);
    memset(sLive, 0, kMaxLive * sizeof(Live));
}

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }
int Le16(const unsigned char* p) { return p[0] | p[1] << 8; }
float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int Log(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRACK_PARTICLE_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** This file's generator (xorshift32): the emitters' seeds, never the game's streams. */
unsigned int Rand(void)
{
    unsigned int x = sPt.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sPt.rng = x;
    return x;
}

/** A seed as tParticleEmitter::randomize makes one from BXrand: mantissa = the draw's low 23 bits, in [1, 2). */
float Seed(void)
{
    unsigned int u = (Rand() & 0x7FFFFFu) | 0x3F800000u;
    float f;
    memcpy(&f, &u, 4);
    return f;
}

/** The instance a compiled handle (section | RID << 8) names, or null (its section not loaded). */
tInstanceRecord* Instance(unsigned int handle)
{
    cWorld* w = cWorld_m_pTheWorld;
    if (!w || !w->m_pWorldCache || handle == kNoHandle)
        return 0;
    cWorldCacheTable* sec = w->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (!sec)
        return 0;
    unsigned int m = sec->m_pCacheTable[3].m_pDataTag[handle >> 8].m_bfuiMemLoc;
    return m ? (tInstanceRecord*)(unsigned long)(m << 2) : 0;
}

/**
 * Sets static emitter @p e up from particle data @p d at @p m, as cStaticEmitter::setupEmitter does, with a seed of
 * 0 (tParticleEmitter_setupEmitter then skips randomize, which draws from BXrand) and this file's seeds after it.
 */
void Setup(cStaticEmitter& e, t4Matrix* m, tParticleData* d)
{
    e.mNumFlipTextures = d->NumFlipTextures;
    e.mFlipTextureRate = d->FlipTextureRate;
    e.TextureId = d->TextureId;
    e.BlendMode = d->BlendMode;
    const float life = d->Life + d->LifeR * 0.5f;
    e.Duration = d->Duration < 0.0f ? d->Duration : d->Duration + life;
    t4Vector force;
    force.x = d->ForceX, force.y = d->ForceY, force.z = d->ForceZ, force.w = 0.0f;
    e.Emitter.init(d->NumParticles, d->NumBlur, d->Duration >= 0.0f ? d->Duration : life, d->BlurStep, d->Damp,
                   &force);
    e.Emitter.setupEmitter(m, d, &e.BoundBox, 0.0f);
    tParticleEmitter& p = e.Emitter;
    p.SeedX0 = Seed(), p.SeedX1 = Seed(), p.SeedV0 = Seed(), p.SeedV1 = Seed(), p.SeedV2 = Seed();
    p.SeedC0 = Seed(), p.SeedC1 = Seed(), p.SeedSize = Seed(), p.SeedLife = Seed();
}

/** Starts fire @p f (of start row @p row, or -1) at instance @p inst (its matrix, unless the fire has its own). */
void Start(int f, int row, tInstanceRecord* inst, unsigned int handle)
{
    const Fire& fi = sPt.fire[f];
    t4Matrix m;
    if (fi.hasAt)
        m = fi.at;
    else if (inst)
        memcpy(&m, &inst->m_fmTransform, sizeof m);
    else
        return;
    const int endless = sPt.data[fi.emitter].Duration < 0.0f;
    int k = kMaxLive;
    for (int i = kMaxLive - 1; i >= 0; i--) {
        if (!sLive[i].used)
            k = i;
        else if (endless && sLive[i].fire == f && sLive[i].handle == handle)
            return;                     // an endless emitter its instance already has (its script ran again)
    }
    if (k == kMaxLive) {
        sPt.dropped++;
        return;
    }
    Live& l = sLive[k];
    new (&l.em) cStaticEmitter;
    Setup(l.em, &m, &sPt.data[fi.emitter]);
    l.used = 1, l.fire = f, l.row = row, l.handle = handle;
    sPt.fired++;
    if (Log())
        HostLog("tracks", "particles: fire %d (emitter %d, %d particles) at (%.0f, %.0f, %.0f), %d live", f,
                fi.emitter, sPt.data[fi.emitter].NumParticles, (double)m.row[3].x, (double)m.row[3].y,
                (double)m.row[3].z, k + 1);
}

/** Fire @p f (start row @p row or -1) from instance @p handle: now, or after its delay. */
void Fire_(int f, int row, unsigned int handle)
{
    if (f < 0 || f >= sPt.nFires)
        return;
    const Fire& fi = sPt.fire[f];
    const unsigned int place = fi.target != kNoHandle ? fi.target : handle;
    if (fi.delay <= 0) {
        Start(f, row, Instance(place), place);
        return;
    }
    if (sPt.nPending == kMaxPending) {
        sPt.dropped++;
        return;
    }
    Pending& p = sPt.pending[sPt.nPending++];
    p.fire = f, p.row = row, p.frames = fi.delay, p.handle = place;
}

/** The emitter's duration in frames (its fire's delay included): a hit row takes no new hit before it ends. */
int Frames(int f)
{
    const tParticleData& d = sPt.data[sPt.fire[f].emitter];
    const float s = d.Duration < 0.0f ? 0.0f : d.Duration + d.Life + d.LifeR * 0.5f;
    return sPt.fire[f].delay + (int)(s * 60.0f + 0.5f);
}

/** The rows of @p handle with event @p event fire (a hit row only when its last fire has ended). */
void FireRows(unsigned int handle, int event)
{
    int lo = 0, hi = sPt.nRows;
    while (lo < hi) {                   // the rows are sorted by handle
        const int mid = (lo + hi) / 2;
        if (sPt.row[mid].handle < handle)
            lo = mid + 1;
        else
            hi = mid;
    }
    int fired = 0;
    for (int i = lo; i < sPt.nRows && sPt.row[i].handle == handle; i++) {
        Row& r = sPt.row[i];
        if (r.event != event || (event == kHit && r.busy > sPt.presented))
            continue;
        if (event == kHit)
            r.busy = sPt.presented + Frames(r.fire);
        Fire_(r.fire, -1, handle);
        fired = 1;
    }
    if (fired && Log())
        HostLog("tracks", "particles: instance 0x%x fired its %s rows", handle,
                event == kPickup ? "pickup" : event == kHit ? "hit" : event == kBoost ? "boost" : "start");
}

/**
 * Tricky's sphere against a box (0x23b6e8, in the box's frame; race.cpp's SphereBox): through a face only, the centre
 * within the box on the other two axes and within @p r of the face. @return 1 when it reaches box @p x
 */
int SphereBox(const Box& x, const float* c, float r)
{
    const float d[3] = {c[0] - x.c[0], c[1] - x.c[1], c[2] - x.c[2]};
    float s[3];
    int out = -1;
    for (int a = 0; a < 3; a++) {
        if (!(x.len[a] > 0.0f))
            return 0;
        s[a] = d[0] * x.axis[a][0] + d[1] * x.axis[a][1] + d[2] * x.axis[a][2];
        s[a] = (s[a] < 0.0f ? -s[a] : s[a]) / x.len[a];
        if (s[a] > x.len[a]) {
            if (out >= 0)
                return 0;
            out = a;
        }
    }
    return out < 0 || s[out] < x.len[out] + r;
}

/**
 * The boosts' hits (0x125088 -> 0x25b878 -> 0x13bd40, as race.cpp's Pickups tests the gems): a rider not resetting
 * and not finished whose body box (its sphere tree, race.cpp's Body) overlaps a boost's world box and whose sphere
 * reaches the boost's box fires the boost's rows once. Reads the riders only.
 */
void Boosts(cGame* game)
{
    cAI* ai = game ? game->AI : 0;
    if (!ai || !sPt.nBoxes)
        return;
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        const cRiderSphereTree* t = r ? r->mSphereTree : 0;
        if (!t || r->getMotionState() == kRiderResetting || r->mFinishTime >= 0.0f)
            continue;
        float c[3] = {t->boundCen.x, t->boundCen.y, t->boundCen.z}, lo[3], hi[3];
        for (int k = 0; k < 3; k++)
            lo[k] = hi[k] = c[k];
        for (int s = 0; s < t->listLen && s < 20; s++) {
            const float q[3] = {t->sphList[s].cen.x, t->sphList[s].cen.y, t->sphList[s].cen.z};
            for (int k = 0; k < 3; k++) {
                lo[k] = q[k] - t->sphList[s].rad < lo[k] ? q[k] - t->sphList[s].rad : lo[k];
                hi[k] = q[k] + t->sphList[s].rad > hi[k] ? q[k] + t->sphList[s].rad : hi[k];
            }
        }
        cBECharacterInterface* ch = (cBECharacterInterface*)cBE::getBE()->getInterface(kInt_Character);
        const float rad = kRiderSphere * ch->getScale(r->mAIIndex);
        for (int b = 0; b < sPt.nBoxes; b++) {
            Box& x = sPt.box[b];
            int apart = x.done || !Instance(x.handle);
            for (int k = 0; k < 3 && !apart; k++)
                apart = hi[k] < x.world[k] || lo[k] > x.world[3 + k];
            if (apart || !SphereBox(x, c, rad))
                continue;
            x.done = 1;
            if (Log())
                HostLog("tracks", "particles: rider %d hit boost 0x%x at presented tick %d", i, x.handle,
                        sPt.presented);
            FireRows(x.handle, kBoost);
        }
    }
}

/** The images as textures (on the first draw after the load; the graphics manager owns them until Clear). */
void MakeTextures(void)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (sPt.made || !gfx)
        return;
    sPt.made = 1;
    for (int i = 0; i < sPt.nImages; i++) {
        Image& im = sPt.image[i];
        im.tex = gfx->AddTexture1((const char*)im.px, im.name, (unsigned int)im.w, (unsigned int)im.h, 0,
                                  GM_TEXEL_ARGB8888, 0, 0, 0, 1, -1);
        if (Log())
            HostLog("tracks", "particles: image %d (%s, %d x %d) is texture %d", i, im.name, im.w, im.h, im.tex);
    }
}

/** Draws live emitter @p l as cStaticEmitter::render1 does, with the member's image and blend. */
void Draw(cPS2GraphicsMan* gfx, Live& l)
{
    cStaticEmitter& e = l.em;
    if (!e.m_initialized)
        return;
    if (gfx->ClipBoundBox(e.BoundBox.MinPoint, e.BoundBox.MaxPoint, gfx->GetNetMatrix()) == GM_CLIPCODE_OUTSIDE) {
        sPt.culled++;
        return;
    }
    const int img = e.TextureId >= 0 && e.TextureId < sPt.nImages ? e.TextureId : 0;
    const int layer = e.BlendMode;      // the host's GS alpha mode (ptcmember.py BLEND)
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    sDrawState* prev = gfx->m_pCurrentDrawState;
    gfx->m_pCurrentDrawState = prev + 1;
    sDrawState* ds = gfx->m_pCurrentDrawState;
    ds->m_bitGroups[2] = ((int)ds->m_bitGroups[2] & ~0x3E0) | 0xE0;
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & 0xFFBFFFFF) | 0x400000;
    ds->m_bitGroups[1] = (int)ds->m_bitGroups[1] & 0xFE7FFFFF;
    ds->m_bitGroups[1] = (int)ds->m_bitGroups[1] & 0xFFCFFFFF;
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & 0xFFF00FFF) | 0x14000;
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & ~0x7C) | ((layer << 2) & 0x7C);
    *ds->m_textureState.m_texid = sPt.image[img].tex;
    gfx->RenderParticleEmitter(e.Emitter);
    gfx->m_pCurrentDrawState--;
    sPt.drawn++;
}

}  // namespace

/**
 * Reads world @p world's particle member from the big at overlay path @p path (from PcTracksSoundsLoad). A world
 * without one has no particles; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksParticlesLoad(const char* world, const char* path)
{
    PcTracksParticlesClear();
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.ptc", world);
    if (!PcTracksBigMember(path, want, &off, &len))
        return;
    unsigned char* b = len >= kHeader && len <= kMaxMember ? (unsigned char*)malloc(len) : 0;
    if (!b || PlatOverlayReadPath(path, off, b, len, 0) != (long)len || memcmp(b, "PCTP", 4) != 0 ||
        Le32(b + 4) != 2)
        HostFatal("tracks", "%s: %s is not a version-2 particle member: recompile the track (tools/tracks/compile.py)",
                  world, want);
    sPt.member = b;
    sPt.nImages = (int)Le32(b + 8), sPt.nEmitters = (int)Le32(b + 12), sPt.nFires = (int)Le32(b + 16);
    sPt.nRows = (int)Le32(b + 20), sPt.mark = Le32(b + 24), sPt.nBoxes = (int)Le32(b + 28);
    const unsigned long tables = kHeader + kImage * (unsigned long)sPt.nImages + kData * (unsigned long)sPt.nEmitters +
                                 kFire * (unsigned long)sPt.nFires + kRow * (unsigned long)sPt.nRows +
                                 kBox * (unsigned long)sPt.nBoxes;
    if (sPt.nImages < 1 || sPt.nImages > kMaxImages || sPt.nEmitters < 1 || sPt.nFires < 1 || tables > len ||
        sPt.nBoxes < 0 || sPt.nBoxes > sPt.nRows ||
        !sPt.mark)
        HostFatal("tracks", "%s: %s: bad counts", world, want);
    const unsigned char* p = b + kHeader;
    for (int i = 0; i < sPt.nImages; i++, p += kImage) {
        Image& im = sPt.image[i];
        memcpy(im.name, p, 8);
        im.name[8] = 0;
        im.w = Le16(p + 8), im.h = Le16(p + 10);
        const unsigned int o = Le32(p + 12), n = Le32(p + 16);
        if (n != 4u * (unsigned int)im.w * (unsigned int)im.h || tables + o + n > len)
            HostFatal("tracks", "%s: %s: image %d out of the member", world, want, i);
        im.px = b + tables + o;
        im.tex = -1;
    }
    sPt.data = (tParticleData*)malloc(sizeof(tParticleData) * (unsigned long)sPt.nEmitters);
    sPt.fire = (Fire*)malloc(sizeof(Fire) * (unsigned long)sPt.nFires);
    sPt.row = (Row*)malloc(sizeof(Row) * (unsigned long)(sPt.nRows + 1));
    sPt.box = (Box*)malloc(sizeof(Box) * (unsigned long)(sPt.nBoxes + 1));
    if (!sPt.data || !sPt.fire || !sPt.row || !sPt.box)
        HostFatal("tracks", "particles: out of memory");
    for (int i = 0; i < sPt.nEmitters; i++, p += kData)
        memcpy(&sPt.data[i], p, kData);         // little-endian words, as the host's
    for (int i = 0; i < sPt.nFires; i++, p += kFire) {
        Fire& f = sPt.fire[i];
        f.emitter = Le16(p), f.delay = Le16(p + 2), f.target = Le32(p + 4), f.hasAt = (int)Le32(p + 8);
        for (int k = 0; k < 16; k++)
            (&f.at.row[k / 4].x)[k % 4] = LeF(p + 12 + 4 * k);
        if (f.emitter >= sPt.nEmitters)
            HostFatal("tracks", "%s: %s: fire %d names emitter %d", world, want, i, f.emitter);
    }
    for (int i = 0; i < sPt.nRows; i++, p += kRow) {
        Row& r = sPt.row[i];
        r.handle = Le32(p), r.event = Le16(p + 4), r.fire = Le16(p + 6), r.busy = 0, r.lit = 0;
        if (r.fire >= sPt.nFires || r.event > kBoost || (i && r.handle < sPt.row[i - 1].handle))
            HostFatal("tracks", "%s: %s: row %d", world, want, i);
    }
    for (int i = 0; i < sPt.nBoxes; i++, p += kBox) {
        Box& x = sPt.box[i];
        x.handle = Le32(p), x.done = 0;
        for (int k = 0; k < 3; k++) {
            x.c[k] = LeF(p + 4 + 4 * k);
            for (int j = 0; j < 3; j++)
                x.axis[k][j] = LeF(p + 16 + 12 * k + 4 * j);
            x.len[k] = sqrtf(x.axis[k][0] * x.axis[k][0] + x.axis[k][1] * x.axis[k][1] + x.axis[k][2] * x.axis[k][2]);
        }
        for (int k = 0; k < 6; k++)
            x.world[k] = LeF(p + 52 + 4 * k);
    }
    for (int i = 0; i < sPt.nEmitters; i++)
        if (sPt.data[i].TextureId < 0 || sPt.data[i].TextureId >= sPt.nImages)
            HostFatal("tracks", "%s: %s: emitter %d draws image %d", world, want, i, sPt.data[i].TextureId);
    sPt.rng = 0x1F2E3D4Cu;              // a fixed seed: the same particles on every run (frames, logs)
    Pool();
    sPt.loaded = 1;
    HostLog("tracks", "%s: particles: %d emitters, %d fires, %d instance rows, %d images, %d boosts", world,
            sPt.nEmitters, sPt.nFires, sPt.nRows, sPt.nImages, sPt.nBoxes);
}

/** Forgets the particles (a world picked or left): the live emitters, the textures, the member. */
extern "C" void PcTracksParticlesClear(void)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < sPt.nImages; i++)
        if (sPt.image[i].tex >= 0 && gfx)
            gfx->RemoveTexture(sPt.image[i].tex);
    if (sPt.loaded && sPt.fired)
        HostLog("tracks", "particles: %d fired, %d draws (%d culled), %d dropped this visit", sPt.fired, sPt.drawn,
                sPt.culled, sPt.dropped);
    free(sPt.member);
    free(sPt.data);
    free(sPt.fire);
    free(sPt.row);
    free(sPt.box);
    memset(&sPt, 0, sizeof sPt);
    for (int k = 0; sLive && k < kMaxLive; k++)
        sLive[k].used = 0;
}

/**
 * From the world-sound hook (a world script's PlayAudio, pc/tracks/sounds.cpp): @p sound with the member's mark is
 * fire (sound & ~mark) at instance @p inst. @return nonzero when it was a fire (handled here).
 */
extern "C" int PcTracksParticlesScript(struct tInstanceRecord* inst, int sound)
{
    if (!sPt.loaded || !((unsigned int)sound & sPt.mark))
        return 0;
    if (PcRollbackResimulating() || !inst)
        return 1;
    Fire_((int)((unsigned int)sound & ~sPt.mark), -1, inst->m_RID);
    return 1;
}

/** Instance @p handle's rows of @p event (1 pickup, from pc/tracks/race.cpp) fire, outside a re-simulation. */
extern "C" void PcTracksParticlesFire(unsigned int handle, int event)
{
    if (sPt.loaded && !PcRollbackResimulating())
        FireRows(handle, event);
}

/** From hook track_object_hits (pc/tracks/hits.cpp): rider @p r's @p n static-object hits fire their hit rows. */
extern "C" void PcTracksParticlesHits(struct cRider* r, struct tIntersectInfo* hits, int n)
{
    if (!sPt.loaded || !r || n <= 0 || PcRollbackResimulating())
        return;
    for (int k = 0; k < n; k++)
        if (hits[k].Inst)
            FireRows(hits[k].Inst->m_RID, kHit);
}

/**
 * From PcTracksSoundsTick (hook tick_end), outside a rollback's re-simulation: the start rows of the instances now in
 * the world fire, the delayed fires that are due start, every live emitter steps 1/60 s, and the timed ones that have
 * ended and those whose instance left the world go.
 */
extern "C" void PcTracksParticlesTick(struct cGame* game)
{
    (void)game;
    if (!sPt.loaded || PcRollbackResimulating())
        return;
    sPt.presented++;
    if (Log() && sPt.presented % 600 == 0) {
        int live = 0;
        for (int k = 0; k < kMaxLive; k++)
            live += sLive[k].used;
        HostLog("tracks", "particles: tick %d: %d live, %d fired, %d draws, %d culled, %d dropped", sPt.presented, live,
                sPt.fired, sPt.drawn, sPt.culled, sPt.dropped);
    }
    for (int i = 0; i < sPt.nRows; i++) {
        Row& r = sPt.row[i];
        if (r.event == kStart && !r.lit && Instance(r.handle)) {
            r.lit = 1;
            Fire_(r.fire, i, r.handle);
        }
    }
    Boosts(game);
    int j = 0;
    for (int i = 0; i < sPt.nPending; i++) {
        Pending d = sPt.pending[i];
        if (--d.frames > 0)
            sPt.pending[j++] = d;
        else
            Start(d.fire, d.row, Instance(d.handle), d.handle);
    }
    sPt.nPending = j;
    const float dt = 1.0f / (float)cAppMan_TheAppMan->TimerHz;
    for (int k = 0; k < kMaxLive; k++) {
        Live& l = sLive[k];
        if (!l.used)
            continue;
        if (l.handle != kNoHandle && !Instance(l.handle)) {     // its instance left the world (0x147e60)
            if (l.row >= 0)
                sPt.row[l.row].lit = 0;
            l.used = 0;
            continue;
        }
        l.em.update(dt);
        if (l.em.Duration == 0.0f) {
            if (l.row >= 0)
                sPt.row[l.row].lit = 2;                 // a timed start emitter: once
            l.used = 0;
        }
    }
}

/** Hook track_particles_render (cGame::render, after SSX 3's own particles): the live emitters. */
extern "C" void PcHook_track_particles_render(struct cGame* game)
{
    (void)game;
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (!sPt.loaded || !gfx)
        return;
    MakeTextures();
    for (int k = 0; k < kMaxLive; k++)
        if (sLive[k].used)
            Draw(gfx, sLive[k]);
}
