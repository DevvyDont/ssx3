// pc/tracks/particles.cpp: SSX Tricky's particle emitters (effect record 2) on imported tracks (round R2F;
// docs/tracks/TRICKY.md 24, COMPILER.md 23). Host build only.
//
// A compiled world may carry data/worlds/<world>.ptc (tools/tracks/ptcmember.py): Tricky's emitters as SSX 3
// tParticleData, their fires (an emitter, a delay, a place), the instances that fire them without a script, and the
// PARTICLE.SSH images they draw (converted at convert time from the user's disc).
// Tricky's rules (SLUS_203.26, read only; described, not transcribed; TRICKY.md 24):
//  - An emitter takes its parameters and its instance's matrix once (0x1d8490: SSX 3's tParticleEmitter::setupEmitter
//    with SizeFinal = Size); it steps 1/60 s a frame, a timed one counting its duration (plus the particles' life)
//    down and ending at 0, an endless one (duration < 0) stepping on while its instance is in the world (0x147e60).
//  - It draws with no depth write, the particle image the record names and a blend preset (0x1d8bc8).
//  - Its VU1 program clamps a particle's alpha to 0..255 as it does RGB; SSX 3's leaves the alpha unclamped, so the
//    port draws Tricky's emitters with GfxSetParticleAlphaClamp (round R2J: Snowdream's darken flare smoke went black
//    where its colour spread and fade take the alpha below 0).
// The port runs SSX 3's own static-emitter code (tParticleEmitter init / setupEmitter / step / stepContinous) and
// draws through the renderer's RenderParticleEmitter, as cStaticEmitter::render1 does, from hook
// track_particles_render (cGame::render, after SSX 3's own particles). The fires come from the world scripts'
// PlayAudio (SoundId mark | fire: hook track_world_sound, pc/tracks/sounds.cpp), a pickup taken (a gem, or since round
// R5 a speed or trick boost: pc/tracks/race.cpp's Pickups, Tricky's static-object test in the tick; round R2H's own
// test of the boosts on presented ticks is gone), a rider's object hit (hook track_object_hits, pc/tracks/hits.cpp) and
// the world's start.
// Round T7P (docs/tracks/OG.md 22): SSX (2000)'s emitters come the same way (the same parameter block), and a
// version-4 member adds trigger boxes (a hit-only trigger is no instance: a rider entering its box fires its fires,
// each behind its record-4 test, drawn once per hit; the fireworks) and the snowfall (pc/tracks/snowfall.cpp).
// Round T7T (OG.md 26): a version-5 member adds SSX 2000's TrickTrigger boxes (the fireworks of a landing that scored)
// and the box rows' sounds (after their waits, behind their tests: pc/tracks/sounds.cpp plays them).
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
#include "ai/riderhandler.h"
#include "ai/ridermetrix.h"
#include "bx/appman.h"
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
#include "../net/jampickups.h"
#include "../net/rollback.h"
#include "snowfall.h"
#include "tracks.h"

void GfxSetParticleAlphaClamp(int on);          // host/gfx/gfxdraw.h: Tricky's alpha clamp (round R2J)

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" void free(void* p);

namespace {

const unsigned int kHeader = 32;        ///< "PCTP", version, counts, the mark, 0 (ptcmember.py HEAD)
const unsigned int kImage = 20, kData = 0xD8, kFire = 76, kRow = 8;
const unsigned int kBox = 56, kBoxFire = 4, kTest = 8, kSnow = 72;  ///< version 4 (round T7P; ptcmember.py)
const unsigned int kBox5 = 68, kSound = 16;     ///< version 5 (round T7T): a box, a sound (its box sounds: kBoxFire)
const int kMaxBoxes = 1024, kMaxTests = 4096, kMaxSounds = 4096;
const unsigned int kBoxOnce = 1, kBoxTrick = 2;     ///< a box's flags (ptcmember.py BOX_ONCE, BOX_TRICK)
const int kMaxLive = 512;               ///< emitters alive at once (Snowdream: ~90 endless ones on its props)
const int kMaxPending = 256;            ///< delayed fires
const int kMaxImages = 38;              ///< PARTICLE.SSH's table
const unsigned int kNoHandle = 0xFFFFFFFFu;
const unsigned int kMaxMember = 4u << 20;

enum { kStart = 0, kPickup = 1, kHit = 2 };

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

/** A trigger's box (version 4): a rider entering it fires its box fires (SSX 2000's hit-only triggers). */
struct Box {
    float centre[3], axis[3][3], len2[3];
    int first, count, once;
    int done;                           ///< a `once` box that has fired
    int busy;                           ///< presented tick before which it takes no new hit (its fires' length)
    unsigned int inside;                ///< the riders inside it last tick (bit per rider)
    int firstSound, sounds;             ///< version 5: its box sounds
    int trick;                          ///< version 5: a TrickTrigger (OG 0x12e4d8): fires on a landing that scored
    int points, hold;                   ///< the points to gain (its +56) and the frames it holds after (+72)
    int armed;                          ///< the rider its hit armed it for (-1: none: OG's +76)
    int base;                           ///< that rider's points at the hit (OG's +60)
};
/** A box sound (version 5): the sound, and the test it waits on, or -1. */
struct BoxSound {
    int sound, test;
};
/** A sound (version 5): the course bank's patch, its delay (frames), its place (cm). */
struct Sound {
    int patch, delay;
    float at[3];
};
/** A box fire: the fire, and the test (SSX 2000's record 4) it waits on, or -1. */
struct BoxFire {
    int fire, test;
};
/** A test (record 4): kind 0 the rider's speed, 1 a random draw; flags 0 fails when value < x, 1 when x < value. */
struct Test {
    int kind, flags;
    float value;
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
    int sound;                          ///< version 5: a delayed sound (fire -1), else -1
};

struct Particles {
    int loaded, made;
    int nImages, nEmitters, nFires, nRows;
    unsigned int mark;
    unsigned char* member;
    Image image[kMaxImages];
    tParticleData* data;                ///< nEmitters
    Fire* fire;
    Row* row;
    int nBoxes, nBoxFires, nTests, nWorld, nBoxSounds, nSounds;
    int worldLit;                       ///< the world fires have fired (on the first presented tick)
    Box* box;
    BoxFire* boxFire;
    Test* test;
    BoxSound* boxSound;                 ///< version 5
    Sound* sound;
    int* world;                         ///< the world fires: undrawn objects' start emitters (version 4)
    Pending pending[kMaxPending];
    int nPending;
    unsigned int rng;
    int presented;
    int fired, drawn, culled, dropped;  ///< the log
    int boxHits, failed;                ///< the log: boxes entered, box fires a test stopped
    int tricks, tricksFired, soundsPlayed;  ///< the log: TrickTrigger hits, their fireworks, box sounds played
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
 * 0 (tParticleEmitter::setupEmitter then skips randomize, which draws from BXrand) and this file's seeds after it.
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
    e.Emitter.init(d->NumParticles, d->NumBlur, d->Duration >= 0.0f ? d->Duration : life, d->BlurStep, force,
                   d->Damp);
    e.Emitter.setupEmitter(*m, d, e.BoundBox, 0.0f);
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
    p.fire = f, p.row = row, p.frames = fi.delay, p.handle = place, p.sound = -1;
}

/** Box sound @p k (version 5): now, or after its delay (counted on presented ticks, as the fires' delays). */
void Sound_(int k)
{
    const Sound& sd = sPt.sound[k];
    if (sd.delay <= 0) {
        PcTracksSoundsAt(sd.patch, sd.at);
        sPt.soundsPlayed++;
        return;
    }
    if (sPt.nPending == kMaxPending) {
        sPt.dropped++;
        return;
    }
    Pending& p = sPt.pending[sPt.nPending++];
    p.fire = -1, p.row = -1, p.frames = sd.delay, p.handle = kNoHandle, p.sound = k;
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
                event == kPickup ? "pickup" : event == kHit ? "hit" : "start");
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
    GfxSetParticleAlphaClamp(1);
    gfx->RenderParticleEmitter(e.Emitter);
    GfxSetParticleAlphaClamp(0);
    gfx->m_pCurrentDrawState--;
    sPt.drawn++;
}

/** Reads version 4's (5's) boxes, box fires (box sounds, sounds) and tests at @p p (bounds checked by the loader). */
void LoadBoxes(const char* world, const char* want, const unsigned char* p, unsigned int version)
{
    const unsigned int boxSize = version >= 5 ? kBox5 : kBox;
    sPt.boxSound = (BoxSound*)malloc(sizeof(BoxSound) * (unsigned long)(sPt.nBoxSounds + 1));
    sPt.sound = (Sound*)malloc(sizeof(Sound) * (unsigned long)(sPt.nSounds + 1));
    if (!sPt.boxSound || !sPt.sound)
        HostFatal("tracks", "particles: out of memory");
    sPt.box = (Box*)malloc(sizeof(Box) * (unsigned long)(sPt.nBoxes + 1));
    sPt.boxFire = (BoxFire*)malloc(sizeof(BoxFire) * (unsigned long)(sPt.nBoxFires + 1));
    sPt.test = (Test*)malloc(sizeof(Test) * (unsigned long)(sPt.nTests + 1));
    sPt.world = (int*)malloc(sizeof(int) * (unsigned long)(sPt.nWorld + 1));
    if (!sPt.box || !sPt.boxFire || !sPt.test || !sPt.world)
        HostFatal("tracks", "particles: out of memory");
    int next = 0, nextSound = 0;
    for (int i = 0; i < sPt.nBoxes; i++, p += boxSize) {
        Box& x = sPt.box[i];
        memset(&x, 0, sizeof x);
        for (int k = 0; k < 3; k++)
            x.centre[k] = LeF(p + 4 * k);
        for (int a = 0; a < 3; a++) {
            for (int k = 0; k < 3; k++)
                x.axis[a][k] = LeF(p + 12 + 12 * a + 4 * k);
            x.len2[a] = x.axis[a][0] * x.axis[a][0] + x.axis[a][1] * x.axis[a][1] + x.axis[a][2] * x.axis[a][2];
        }
        x.first = Le16(p + 48), x.count = Le16(p + 50), x.once = (int)(Le32(p + 52) & kBoxOnce);
        x.armed = -1;
        if (version >= 5) {
            x.trick = (int)(Le32(p + 52) & kBoxTrick) != 0;
            x.firstSound = Le16(p + 56), x.sounds = Le16(p + 58);
            x.points = (int)Le32(p + 60), x.hold = (int)Le32(p + 64);
            if (x.firstSound != nextSound || (x.trick && (x.once || x.points < 0 || x.hold < 0)))
                HostFatal("tracks", "%s: %s: box %d's sounds or TrickTrigger", world, want, i);
            nextSound += x.sounds;
        }
        if (x.first != next)
            HostFatal("tracks", "%s: %s: box %d's fires", world, want, i);
        next += x.count;
    }
    for (int i = 0; i < sPt.nBoxFires; i++, p += kBoxFire) {
        BoxFire& f = sPt.boxFire[i];
        f.fire = Le16(p), f.test = Le16(p + 2) == 0xFFFF ? -1 : Le16(p + 2);
        if (f.fire >= sPt.nFires || f.test >= sPt.nTests)
            HostFatal("tracks", "%s: %s: box fire %d", world, want, i);
    }
    if (version >= 5) {
        for (int i = 0; i < sPt.nBoxSounds; i++, p += kBoxFire) {
            BoxSound& f = sPt.boxSound[i];
            f.sound = Le16(p), f.test = Le16(p + 2) == 0xFFFF ? -1 : Le16(p + 2);
            if (f.sound >= sPt.nSounds || f.test >= sPt.nTests)
                HostFatal("tracks", "%s: %s: box sound %d", world, want, i);
        }
        p += 4;
        for (int i = 0; i < sPt.nSounds; i++, p += kSound) {
            Sound& sd = sPt.sound[i];
            sd.patch = Le16(p), sd.delay = Le16(p + 2);
            for (int k = 0; k < 3; k++)
                sd.at[k] = LeF(p + 4 + 4 * k);
            if (sd.patch > 255)
                HostFatal("tracks", "%s: %s: sound %d's patch %d", world, want, i, sd.patch);
        }
    }
    p += 4;
    for (int i = 0; i < sPt.nTests; i++, p += kTest) {
        Test& t = sPt.test[i];
        t.kind = p[0], t.flags = p[1], t.value = LeF(p + 4);
        if (t.kind > 1 || t.flags > 1)
            HostFatal("tracks", "%s: %s: test %d", world, want, i);
    }
    p += 4;
    for (int i = 0; i < sPt.nWorld; i++, p += kBoxFire) {
        sPt.world[i] = Le16(p);
        if (sPt.world[i] >= sPt.nFires || !sPt.fire[sPt.world[i]].hasAt)
            HostFatal("tracks", "%s: %s: world fire %d", world, want, i);
    }
}

/**
 * Test @p t (SSX 2000's record 4, 0x12321c) for rider @p r: kind 0 its speed (flags 1: km/h, gp-29980 = 27.7778),
 * kind 1 a draw in 0..1 (this file's generator). @return nonzero when the effect goes on.
 */
int Pass(const Test& t, const cRider* r)
{
    float x;
    if (t.kind == 0) {
        if (!r)
            return 1;                   // 0x12323c: no rider, no test
        const t4Vector& v = r->mVelocity;
        x = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        const float value = t.flags ? t.value * 27.777779f : t.value;
        return t.flags ? !(x < value) : !(value < x);
    }
    x = (float)(Rand() >> 8) * (1.0f / 16777216.0f);
    return t.flags ? !(x < t.value) : !(t.value < x);
}

/** Rider @p r's points so far (SSX 3's cRiderMetrix totals; OG's rider +0x83d0 +112, the score 0x159328 medals). */
int Points(const cRider* r)
{
    return r && r->mMetrix ? r->mMetrix->Totals.TotalPoints : 0;
}

/**
 * Box @p i fires for rider @p who: its box fires and (version 5) its box sounds, each test drawn once for the hit.
 * @return the frames its fires last
 */
int FireBox(cAI* ai, int i, int who)
{
    Box& x = sPt.box[i];
    int tested[8], passed[8], nt = 0, frames = 0;
    for (int k = 0; k < x.count + x.sounds; k++) {
        const int test = k < x.count ? sPt.boxFire[x.first + k].test : sPt.boxSound[x.firstSound + k - x.count].test;
        if (test >= 0) {
            int j = 0;
            while (j < nt && tested[j] != test)
                j++;
            if (j == nt && nt < 8) {
                tested[nt] = test, passed[nt] = Pass(sPt.test[test], ai->Riders[who]);
                nt++;
            }
            if (j == 8 || !passed[j]) {
                sPt.failed++;
                continue;
            }
        }
        if (k >= x.count) {
            Sound_(sPt.boxSound[x.firstSound + k - x.count].sound);
            continue;
        }
        const BoxFire& f = sPt.boxFire[x.first + k];
        Fire_(f.fire, -1, kNoHandle);
        const int n = Frames(f.fire);
        frames = n > frames ? n : frames;
    }
    if (Log())
        HostLog("tracks", "particles: rider %d %s box %d (%d fires, %d sounds, %d tests)", who,
                x.trick ? "set off TrickTrigger" : "entered", i, x.count, x.sounds, nt);
    return frames;
}

/**
 * Round T7T: a TrickTrigger box (SSX 2000's node 21, ctor 0x12e4d8, update 0x12e6c0; OG.md 26), each presented tick.
 * A rider in the box arms it when it holds no rider and is not held (the hit: the hit dispatch 0x122e10 refuses a hit
 * while the owner has a node), with its points then; the armed rider then, in the same tick as OG's node updates
 * after the hit: out of the box, the node ends (0x1221d8: armed again by the next hit); in the air (rider +844 == 1:
 * MS_Air) it waits; on the ground (or a rail) with the points gained it fires (slot 4: the box's fires and sounds)
 * and holds the box its +72 frames; short of them the node ends.
 */
void TrickTick(cAI* ai, int i, unsigned int now)
{
    Box& x = sPt.box[i];
    if (x.armed < 0) {
        if (x.busy > sPt.presented)
            return;
        for (int r = 0; r < ai->NumberOfRidersAllocated && r < 6 && x.armed < 0; r++)
            if (now & 1u << r) {
                x.armed = r, x.base = Points(ai->Riders[r]);
                sPt.tricks++;
                if (Log())
                    HostLog("tracks", "particles: rider %d armed TrickTrigger box %d at %d points", r, i, x.base);
            }
        if (x.armed < 0)
            return;
    }
    cRider* rd = x.armed < ai->NumberOfRidersAllocated ? ai->Riders[x.armed] : 0;
    if (!rd || !(now & 1u << x.armed)) {
        x.armed = -1;
        return;
    }
    if (rd->getMotionState() == MS_Air)
        return;
    const int gained = Points(rd) - x.base;
    if (gained >= x.points) {
        if (Log())
            HostLog("tracks", "particles: rider %d landed in TrickTrigger box %d with %d points gained (%d asked)",
                    x.armed, i, gained, x.points);
        FireBox(ai, i, x.armed);
        sPt.tricksFired++;
        x.busy = sPt.presented + (x.hold > 0 ? x.hold : 1);
    }
    x.armed = -1;
}

/**
 * Round T7P: the trigger boxes. A rider entering a box (inside now, not last tick) fires its box fires when it is not
 * busy (a `once` box only the first time), each test drawn once for the hit; the box is then busy for its fires'
 * length (Tricky's hit rows' rule). A TrickTrigger box (version 5) takes TrickTick's rule instead.
 */
void BoxTick(cGame* game)
{
    cAI* ai = game ? game->AI : 0;
    if (!ai || !sPt.nBoxes)
        return;
    for (int i = 0; i < sPt.nBoxes; i++) {
        Box& x = sPt.box[i];
        unsigned int now = 0;
        int who = -1;
        for (int r = 0; r < ai->NumberOfRidersAllocated && r < 6; r++) {
            const cRider* rd = ai->Riders[r];
            if (!rd)
                continue;
            const float d[3] = {rd->mPosition.x - x.centre[0], rd->mPosition.y - x.centre[1],
                                rd->mPosition.z - x.centre[2]};
            int in = 1;
            for (int a = 0; a < 3 && in; a++) {
                const float t = d[0] * x.axis[a][0] + d[1] * x.axis[a][1] + d[2] * x.axis[a][2];
                in = t <= x.len2[a] && -t <= x.len2[a];
            }
            if (in) {
                now |= 1u << r;
                if (who < 0 && !(x.inside & 1u << r))
                    who = r;
            }
        }
        x.inside = now;
        if (x.trick) {
            TrickTick(ai, i, now);
            continue;
        }
        if (who < 0 || x.done || x.busy > sPt.presented)
            continue;
        x.done = x.once;
        sPt.boxHits++;
        const int frames = FireBox(ai, i, who);
        x.busy = sPt.presented + (frames > 0 ? frames : 1);
    }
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
    const unsigned int version = b && PlatOverlayReadPath(path, off, b, len, 0) == (long)len &&
                                 memcmp(b, "PCTP", 4) == 0 ? Le32(b + 4) : 0;
    if ((version != 3 || Le32(b + 28) != 0) && version != 4 && version != 5)
        HostFatal("tracks", "%s: %s is not a version-3, -4 or -5 particle member: recompile the track "
                  "(tools/tracks/compile.py)", world, want);
    sPt.member = b;
    sPt.nImages = (int)Le32(b + 8), sPt.nEmitters = (int)Le32(b + 12), sPt.nFires = (int)Le32(b + 16);
    sPt.nRows = (int)Le32(b + 20), sPt.mark = Le32(b + 24);
    sPt.nBoxes = version >= 4 ? (int)Le32(b + 28) : 0;
    const unsigned long boxSize = version >= 5 ? kBox5 : kBox;
    unsigned long tables = kHeader + kImage * (unsigned long)sPt.nImages + kData * (unsigned long)sPt.nEmitters +
                           kFire * (unsigned long)sPt.nFires + kRow * (unsigned long)sPt.nRows;
    const unsigned long boxes = tables;
    const unsigned char* snow = 0;
    if (version >= 4) {                 // the boxes, their fires, the tests, the snowfall (round T7P)
        const int nb = sPt.nBoxes < 0 || sPt.nBoxes > kMaxBoxes ? 0 : sPt.nBoxes;
        unsigned long at = tables + boxSize * (unsigned long)nb;
        for (int i = 0; i < sPt.nBoxes && at <= len && i < kMaxBoxes; i++) {
            sPt.nBoxFires += Le16(b + tables + boxSize * (unsigned long)i + 50);
            if (version >= 5)
                sPt.nBoxSounds += Le16(b + tables + boxSize * (unsigned long)i + 58);
        }
        at += kBoxFire * (unsigned long)sPt.nBoxFires;
        if (version >= 5) {             // the box sounds and the sounds (round T7T)
            at += kBoxFire * (unsigned long)sPt.nBoxSounds;
            sPt.nSounds = at + 4 <= len ? (int)Le32(b + at) : -1;
            at += 4 + kSound * (unsigned long)(sPt.nSounds < 0 || sPt.nSounds > kMaxSounds ? 0 : sPt.nSounds);
            if (sPt.nSounds < 0 || sPt.nSounds > kMaxSounds)
                HostFatal("tracks", "%s: %s: bad sound counts", world, want);
        }
        sPt.nTests = at + 4 <= len ? (int)Le32(b + at) : -1;
        at += 4 + kTest * (unsigned long)(sPt.nTests < 0 || sPt.nTests > kMaxTests ? 0 : sPt.nTests);
        sPt.nWorld = at + 4 <= len ? (int)Le32(b + at) : -1;
        at += 4 + kBoxFire * (unsigned long)(sPt.nWorld < 0 || sPt.nWorld > kMaxLive ? 0 : sPt.nWorld);
        const unsigned int hasSnow = at + 4 <= len ? Le32(b + at) : 2;
        snow = hasSnow == 1 ? b + at + 4 : 0;
        tables = at + 4 + (hasSnow == 1 ? kSnow : 0);
        if (sPt.nBoxes < 0 || sPt.nBoxes > kMaxBoxes || sPt.nTests < 0 || sPt.nTests > kMaxTests || sPt.nWorld < 0 ||
            sPt.nWorld > kMaxLive || hasSnow > 1)
            HostFatal("tracks", "%s: %s: bad box counts", world, want);
    }
    if (sPt.nImages < 1 || sPt.nImages > kMaxImages || sPt.nEmitters < (version >= 4 ? 0 : 1) ||
        sPt.nFires < (version >= 4 ? 0 : 1) || tables > len || !sPt.mark)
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
    if (!sPt.data || !sPt.fire || !sPt.row)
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
        if (r.fire >= sPt.nFires || r.event > kHit || (i && r.handle < sPt.row[i - 1].handle))
            HostFatal("tracks", "%s: %s: row %d", world, want, i);
    }
    for (int i = 0; i < sPt.nEmitters; i++)
        if (sPt.data[i].TextureId < 0 || sPt.data[i].TextureId >= sPt.nImages)
            HostFatal("tracks", "%s: %s: emitter %d draws image %d", world, want, i, sPt.data[i].TextureId);
    if (version >= 4)
        LoadBoxes(world, want, b + boxes, version);
    PcTracksSnowfallLoad(world, snow);
    if (snow && (PcTracksSnowfallImage() >= sPt.nImages))
        HostFatal("tracks", "%s: %s: the snowfall draws image %d", world, want, PcTracksSnowfallImage());
    sPt.rng = 0x1F2E3D4Cu;              // a fixed seed: the same particles on every run (frames, logs)
    Pool();
    sPt.loaded = 1;
    HostLog("tracks", "%s: particles: %d emitters, %d fires, %d instance rows, %d images, %d boxes (%d fires, %d "
            "sounds, %d tests), %d world fires", world, sPt.nEmitters, sPt.nFires, sPt.nRows, sPt.nImages, sPt.nBoxes,
            sPt.nBoxFires, sPt.nBoxSounds, sPt.nTests, sPt.nWorld);
}

/** Forgets the particles (a world picked or left): the live emitters, the textures, the member. */
extern "C" void PcTracksParticlesClear(void)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    for (int i = 0; i < sPt.nImages; i++)
        if (sPt.image[i].tex >= 0 && gfx)
            gfx->RemoveTexture(sPt.image[i].tex);
    if (sPt.loaded && sPt.fired)
        HostLog("tracks", "particles: %d fired, %d draws (%d culled), %d dropped, %d boxes entered (%d fires a test "
                "stopped), %d TrickTrigger hits (%d fireworks), %d box sounds this visit", sPt.fired, sPt.drawn,
                sPt.culled, sPt.dropped, sPt.boxHits, sPt.failed, sPt.tricks, sPt.tricksFired, sPt.soundsPlayed);
    PcTracksSnowfallLoad("", 0);
    free(sPt.box);
    free(sPt.boxFire);
    free(sPt.test);
    free(sPt.boxSound);
    free(sPt.sound);
    free(sPt.world);
    free(sPt.member);
    free(sPt.data);
    free(sPt.fire);
    free(sPt.row);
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
    if (!sPt.loaded || PcRollbackResimulating())
        return;
    sPt.presented++;
    PcTracksSnowfallTick();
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
    int j = 0;
    for (int i = 0; i < sPt.nPending; i++) {
        Pending d = sPt.pending[i];
        if (--d.frames > 0) {
            sPt.pending[j++] = d;
        } else if (d.sound >= 0) {
            PcTracksSoundsAt(sPt.sound[d.sound].patch, sPt.sound[d.sound].at);
            sPt.soundsPlayed++;
        } else {
            Start(d.fire, d.row, Instance(d.handle), d.handle);
        }
    }
    sPt.nPending = j;
    if (!sPt.worldLit) {                // round T7P: undrawn objects' start emitters, once, at their own matrices
        sPt.worldLit = 1;
        for (int i = 0; i < sPt.nWorld; i++)
            Fire_(sPt.world[i], -1, kNoHandle);
    }
    BoxTick(game);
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

/**
 * Hook track_particles_render (cGame::render, after SSX 3's own particles): the live emitters; first a Jam's take
 * bursts (round PM, fork issue #39: pc/net/jampickups.cpp).
 */
extern "C" void PcHook_track_particles_render(struct cGame* game)
{
    PcNetJamPickupsRender(game);
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (!sPt.loaded || !gfx)
        return;
    MakeTextures();
    const int snow = PcTracksSnowfallImage();
    if (snow >= 0)
        PcTracksSnowfallRender(game, sPt.image[snow].tex);
    for (int k = 0; k < kMaxLive; k++)
        if (sLive[k].used)
            Draw(gfx, sLive[k]);
}
