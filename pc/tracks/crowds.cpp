// pc/tracks/crowds.cpp: SSX Tricky's crowds (CrowdBox, node 17) on imported tracks (round R2D; notes/tracks/TRICKY.md
// 22.6, COMPILER.md 20). Host build only.
//
// A compiled world may carry data/worlds/<world>.crw (tools/tracks/sndmember.py crowd_member): the crowd instances
// by compiled handle with their rows x columns (16 cells), CROWD.SSH's 16 images by texture id, and Tricky's tables
// (SLUS_203.26, read at convert time). The importer binds material k of each crowd model to image frames[0][k] (the
// identity), so the 16 images are resident with the crowd's section, and their loaded texture ids are read off the
// model's own materials.
// Tricky's rules (SLUS_203.26, read only; described, not transcribed):
//  - Set-up (0x145c00): each cell a frame (0-15) and a variant (0-3), drawn at random.
//  - Update (0x145c88), every `period` frames: the excitement is 0, or (the reaction + offset) & mask for each human
//    rider within `range` of the instance (the last one wins). The reaction (round R2I) is the crowd system's current
//    cheer on the rider's view (0x2213f8(gpCrowdSys, rider +56) = cCrowdSys::GetCurrentCheer: 0 none, 1..3 a trick
//    or anticipation cheer, -1..-3 a fall's; CROWD.INF's cheers, which SSX 3's cCrowdSys plays here: sounds.cpp), so
//    a quiet crowd near a human gives 4, a cheer 5-7, a fall's groan 3-1. Tricky's riders are the race's riders
//    (+136 of them at +196) and a human is rider +1052 == 1 with view +56 (0x217d50 tests the same two before a
//    cheer: SSX 3's cSSXAudio::Land tests mIsHuman, mIsLocal and takes mViewIndex). Not ported: 7 for every crowd
//    while the race object's word +28 is 1 (0x145ce0): the state is not identified (TRICKY.md 31.2).
//  - Apply (0x145e08): at excitement 0 nothing moves; else each cell's frame advances by one, and at each multiple of
//    16 the cell takes a new variant and, below excitement 7, pauses when (rand & 0xFF) < pause[e] (its frame becomes
//    -(rand & 63)). Cell k shows image frames[variant][(frame + k) & 15], or frames[variant][0] while paused.
//  - Draw (0x145fc0): the instance's model with the node's 16 materials in place of its own.
// The port keeps the cells in host memory and draws each crowd instance with its own copy of its model's material
// block (PcTracksCrowdMaterial, from the renderer's RenderModel): nothing in game memory changes, the random draws are
// this file's generator (never the game's), and the animation advances on presented ticks only (not in a rollback's
// re-simulation). Presentation only.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "ai/ai.h"
#include "ai/player.h"
#include "ai/rider.h"
#include "main/game.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" void free(void* p);

namespace {

const int kCells = 16;
const int kMaxCrowds = 1024;            ///< handles (Alaska: 197 instances)
const int kHash = 4096;                 ///< instance pointer -> crowd (power of two)
const unsigned int kHeader = 152;       ///< the .crw member's header (sndmember.py crowd_member)
const int kMatBytes = 20;               ///< a compiled material record (compile.py encode_material, no flip table)

/** One crowd instance: its cells and its own material block (count + 16 pointers) and records. */
struct Crowd {
    unsigned int handle;
    int rows, cols;
    tInstanceRecord* inst;              ///< resolved per presented tick (null: its section not loaded)
    const tMaterialBlockRecord* model;  ///< the block the copy was made from
    int frame[kCells], variant[kCells];
    short img[kCells];                  ///< the 16 images' texture ids as the loaded model's materials hold them
    struct Block {
        int count;
        void* list[kCells];
        unsigned char mat[kCells][kMatBytes];
    } block;
    int valid;                          ///< block is a copy of model's (16 materials)
};

struct Crowds {
    int loaded, n;
    int period, offset, mask;
    float range;                        ///< cm
    int pause[7];
    short tex[kCells];
    unsigned char frames[4][kCells];
    int presented;                      ///< presented ticks since the load: the update's clock
    unsigned int rng;
    int excited;                        ///< crowds that moved at the last update (the log)
    int cheer[2];                       ///< the views' cheers at the last update (the log)
    int drawn;                          ///< crowd draws since the last presented tick (the log)
    Crowd* c;
    const tInstanceRecord* hashKey[kHash];
    short hashVal[kHash];
};

Crowds sCr;

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }

int Log(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRACK_CROWD_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** This file's generator (xorshift32): Tricky's rand calls, never the game's streams. */
unsigned int Rand(void)
{
    unsigned int x = sCr.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sCr.rng = x;
    return x >> 8;
}

/** The instance a compiled handle (section | RID << 8) names, or null (its section not loaded). */
tInstanceRecord* Instance(unsigned int handle)
{
    cWorld* w = cWorld_m_pTheWorld;
    if (!w || !w->m_pWorldCache)
        return 0;
    cWorldCacheTable* sec = w->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (!sec)
        return 0;
    unsigned int m = sec->m_pCacheTable[3].m_pDataTag[handle >> 8].m_bfuiMemLoc;
    return m ? (tInstanceRecord*)(unsigned long)(m << 2) : 0;
}

unsigned int Slot(const tInstanceRecord* p) { return (unsigned int)((unsigned long)p >> 4) * 2654435761u >> 20; }

void HashBuild(void)
{
    memset(sCr.hashKey, 0, sizeof sCr.hashKey);
    for (int i = 0; i < sCr.n; i++) {
        const tInstanceRecord* p = sCr.c[i].inst;
        if (!p || !sCr.c[i].valid)
            continue;
        unsigned int s = Slot(p) & (kHash - 1);
        while (sCr.hashKey[s])
            s = (s + 1) & (kHash - 1);
        sCr.hashKey[s] = p;
        sCr.hashVal[s] = (short)i;
    }
}

/** Crowd @p c's materials show its cells' images (0x145e08's second half). */
void Show(Crowd& c)
{
    for (int k = 0; k < kCells; k++) {
        const int f = c.frame[k], v = c.variant[k] & 3;
        const int img = sCr.frames[v][f < 0 ? 0 : (f + k) & 15];
        short* tex = (short*)c.block.mat[k];
        *tex = c.img[img];
    }
}

/** Crowd @p c's copy of its instance's material block, made again when the block changed. */
void Bind(Crowd& c)
{
    const tMaterialBlockRecord* m = c.inst ? c.inst->m_MaterialBlock : 0;
    if (m == c.model)
        return;
    c.model = m;
    c.valid = 0;
    if (!m || m->m_iNumMaterials != kCells)
        return;
    tMaterialRecord** list = m->GetMaterialRecordList();
    c.block.count = kCells;
    for (int k = 0; k < kCells; k++) {
        if (!list[k])
            return;
        memcpy(c.block.mat[k], list[k], kMatBytes);
        c.block.list[k] = c.block.mat[k];
        c.img[sCr.frames[0][k]] = list[k]->m_sTexture;     // the importer bound material k to image frames[0][k]
    }
    static int told;
    if (!told && memcmp(c.img, sCr.tex, sizeof c.img) != 0) {
        told = 1;
        HostLog("tracks", "crowds: the loaded materials hold texture %d for the crowd's image 0 (compiled %d)",
                c.img[0], sCr.tex[0]);
    }
    c.valid = 1;
    Show(c);
}

/** 0x145e08's first half at excitement @p e: the cells move on. */
void Advance(Crowd& c, int e)
{
    if (e == 0)
        return;
    for (int k = 0; k < kCells; k++) {
        const int f = ++c.frame[k];
        if (f < 16 || (f & 15) != 0)
            continue;
        const unsigned int r = Rand();
        c.variant[k] = (int)(r & 3);
        if (e < 7 && (int)(r & 0xFF) < sCr.pause[e])
            c.frame[k] = -(int)(r & 63);
    }
}

/**
 * The excitement at crowd @p c (0x145c88): (reaction + offset) & mask for the last human rider within range; the
 * reaction is @p cheer[view] (the crowd system's current cheer of each view, read once an update).
 */
int Excitement(cAI* ai, const Crowd& c, const int* cheer)
{
    int e = 0;
    if (!ai || !c.inst)
        return 0;
    const float* at = c.inst->m_fmTransform.m[3];
    for (int i = 0; i < ai->NumberOfRidersAllocated && i < 6; i++) {
        cRider* r = ai->Riders[i];
        if (!r || !r->mIsHuman || !r->mIsLocal)
            continue;
        const float dx = r->mPosition.x - at[0], dy = r->mPosition.y - at[1], dz = r->mPosition.z - at[2];
        if (__builtin_sqrtf(dx * dx + dy * dy + dz * dz) <= sCr.range)
            e = (cheer[r->mViewIndex >= 0 && r->mViewIndex < 2 ? r->mViewIndex : 2] + sCr.offset) & sCr.mask;
    }
    return e;
}

}  // namespace

/**
 * Reads world @p world's crowd member from the big at overlay path @p path (from PcTracksSoundsLoad). A world without
 * one has no crowds; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksCrowdsLoad(const char* world, const char* path)
{
    PcTracksCrowdsClear();
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.crw", world);
    if (!PcTracksBigMember(path, want, &off, &len))
        return;
    static unsigned char buf[kHeader + kMaxCrowds * 8];
    if (len < kHeader || len > sizeof buf || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTC", 4) != 0 || Le32(buf + 4) != 1 || len != kHeader + Le32(buf + 8) * 8)
        HostFatal("tracks", "%s: %s is not a version-1 crowd member: recompile the track (tools/tracks/compile.py)",
                  world, want);
    sCr.n = (int)Le32(buf + 8);
    sCr.period = (int)Le32(buf + 12);
    unsigned int u = Le32(buf + 16);
    memcpy(&sCr.range, &u, 4);
    sCr.offset = (int)Le32(buf + 20);
    sCr.mask = (int)Le32(buf + 24);
    for (int e = 0; e < 7; e++)
        sCr.pause[e] = (int)Le32(buf + 28 + 4 * e);
    for (int k = 0; k < kCells; k++)
        sCr.tex[k] = (short)(buf[56 + 2 * k] | buf[57 + 2 * k] << 8);
    memcpy(sCr.frames, buf + 88, sizeof sCr.frames);
    if (sCr.period < 1)
        HostFatal("tracks", "%s: %s has an update period of %d", world, want, sCr.period);
    sCr.c = (Crowd*)malloc(sizeof(Crowd) * (unsigned long)sCr.n);
    if (!sCr.c)
        HostFatal("tracks", "crowds: out of memory");
    memset(sCr.c, 0, sizeof(Crowd) * (unsigned long)sCr.n);
    sCr.rng = 0x2D6E5A1Bu;                  // a fixed seed: the same cells on every run (frames, logs)
    for (int i = 0; i < sCr.n; i++) {
        Crowd& c = sCr.c[i];
        const unsigned char* p = buf + kHeader + 8 * i;
        c.handle = Le32(p);
        c.rows = p[4] | p[5] << 8;
        c.cols = p[6] | p[7] << 8;
        for (int k = 0; k < kCells; k++) {      // 0x145c00
            c.frame[k] = (int)(Rand() & 15);
            c.variant[k] = (int)(Rand() & 3);
        }
    }
    sCr.loaded = 1;
    HostLog("tracks", "%s: crowds: %d crowd instances, update every %d frames, range %.0f m", world, sCr.n,
            sCr.period, (double)sCr.range / 100.0);
}

/** Forgets the crowds (a world picked or left). */
extern "C" void PcTracksCrowdsClear(void)
{
    if (sCr.c)
        free(sCr.c);
    memset(&sCr, 0, sizeof sCr);
}

/**
 * From PcTracksSoundsTick (hook tick_end), outside a rollback's re-simulation: resolves the crowd instances, binds
 * their material copies, and every period runs Tricky's update and apply.
 */
extern "C" void PcTracksCrowdsTick(struct cGame* game)
{
    if (!sCr.loaded || PcRollbackResimulating())
        return;
    int moved = 0;
    for (int i = 0; i < sCr.n; i++) {
        Crowd& c = sCr.c[i];
        tInstanceRecord* p = Instance(c.handle);
        if (p != c.inst) {
            c.inst = p;
            moved = 1;
        }
        const int was = c.valid;
        Bind(c);
        moved |= was != c.valid;
    }
    if (moved)
        HashBuild();
    if (Log() && sCr.drawn && sCr.presented % 60 == 0)
        HostLog("tracks", "crowds: tick %d: %d crowd draws", sCr.presented, sCr.drawn);
    sCr.drawn = 0;
    const int due = sCr.presented++ % sCr.period == 0;
    if (!due)
        return;
    cAI* ai = game ? game->AI : 0;
    const int cheer[3] = {PcTracksSoundsCheer(0), PcTracksSoundsCheer(1), 0};    // [2]: a rider without a view
    if (Log() && (cheer[0] != sCr.cheer[0] || cheer[1] != sCr.cheer[1]))
        HostLog("tracks", "crowds: tick %d: the cheer %d / %d", sCr.presented - 1, cheer[0], cheer[1]);
    sCr.cheer[0] = cheer[0];
    sCr.cheer[1] = cheer[1];
    int excited = 0;
    for (int i = 0; i < sCr.n; i++) {
        Crowd& c = sCr.c[i];
        if (!c.valid)
            continue;
        const int e = Excitement(ai, c, cheer);
        Advance(c, e);
        Show(c);
        excited += e != 0;
    }
    if (Log() && excited != sCr.excited)
        HostLog("tracks", "crowds: tick %d: %d of %d crowds excited", sCr.presented - 1, excited, sCr.n);
    sCr.excited = excited;
}

/**
 * The renderer's RenderModel (host/gfx/pcgraphicsman.cpp): a crowd instance is drawn with its own material block;
 * anything else with @p material.
 */
extern "C" const struct tMaterialBlockRecord* PcTracksCrowdMaterial(const struct tInstanceRecord* inst,
                                                                    const struct tMaterialBlockRecord* material)
{
    if (!sCr.loaded || !inst)
        return material;
    unsigned int s = Slot(inst) & (kHash - 1);
    while (sCr.hashKey[s]) {
        if (sCr.hashKey[s] == inst) {
            Crowd& c = sCr.c[sCr.hashVal[s]];
            if (c.valid && c.model == material) {
                sCr.drawn++;
                return (const tMaterialBlockRecord*)&c.block;
            }
            static int told;
            if (!told++)
                HostLog("tracks", "crowds: a crowd instance drawn with another material block than its own");
            return material;
        }
        s = (s + 1) & (kHash - 1);
    }
    return material;
}
