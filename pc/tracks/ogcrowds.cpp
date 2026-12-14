// pc/tracks/ogcrowds.cpp: SSX (2000)'s crowd stands (the CrowdBox node, 17) on imported tracks (round OM3;
// docs/tracks/OG.md 32, COMPILER.md 58). Host build only.
//
// A compiled world may carry data/worlds/<world>.ogc (tools/tracks/ptcmember.py crowdbox_member): per placer its
// matrix, box, row step and three lists of Script records (OG's level 2, 1, then any other), each record a pick weight
// and its frames' instances (the base pose and 8 frames of one sequence, models of the course's library cell).
// SSX (2000)'s rules (SLUS_200.95, read only; described, not transcribed):
//  - Set-up (0x12bce8, the placer's signal 1 after its records): the draw matrix's rows are the placer's row 0 with
//    z = 0, (0, 0, 1) and its row 2 with x and y negated; the column step is row 0 x 200 cm, the row step row 2 x
//    -(row step), the base the placer's place. The rows are built at level of detail 0; then each row's 4 slots pick
//    a record, a frame (a draw modulo the row's list count) and two flipbook frames (& 7 each); then one step.
//  - Rows (0x12c0b0): three rows, each built from one list by the level of detail (0-5): lists (a, b, c) are (0, 1, 2)
//    with an empty list replaced by the next; rows by level: 0 (b, a, a), 1 (b, b, a), 2 (c, b, a), 3 (c, b, b),
//    4 (c, c, b), 5 (c, c, c). List 0 makes 4 one-person entries at -1.5..1.5 columns (0x12c290), list 1 two
//    two-person entries in slots 0 and 2 at -1 and 1 columns (0x12c390), list 2 one four-person entry (0x12c4a8);
//    row r lies r row steps from the base; the entries keep their state (their record taken modulo the new count).
//  - Step (0x12bb88; the update 0x12baf0 every 5th frame): each entry of a row (slot stride 1, 2 or 4): at frame 0 it
//    picks a record (0x12c008: the first whose cumulative weight >= a draw in 0..1000) and sets frame 1; then the
//    frame goes up by one and wraps to 0 at 9: the frames shown are 2..8, then 0 (the base pose).
//  - Draw (0x12c5a0, each view): nothing when the placer's box is out of view (0x1be110); every 16th drawn frame the
//    level of detail is the camera distance x 0.00128 (gp-29792), at most 5, the rows rebuilt when it changed. Each
//    entry draws its frame instance's model at the draw matrix with the entry's place (0x12c788 / 0x12c968 /
//    0x12cbc8), its meshes 2k and 2k + 1 textured by their materials' flipbooks at the two picks of slot (entry + k).
//    OG lights an entry with the placer's light set, lights 0 and 2 reversed (0x12bea0); the port keeps the library
//    instance's own baked colours, alike on faces that look up or out (OG.md 32.1).
// The port keeps the placers in host memory and draws each entry from hook track_models_render (cGame::render, after
// the world's models) as a copy of its library instance's record at the entry's matrix, with its own copy of the
// material block: nothing in game memory changes, the random draws are this file's generator (never the game's), and
// the entries step on presented ticks only (not in a rollback's re-simulation). Presentation only.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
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

const int kRows = 3, kSlots = 4, kFrames = 9, kLists = 3;
const int kMaxMats = 16;                ///< a frame model's materials at most (OG's four-person models have 8)
const int kMatBytes = 20;               ///< a compiled material record (compile.py encode_material)
const unsigned int kHead = 16, kPlacer = 104, kRecord = 40;     ///< the member's layout (ptcmember.py)
const unsigned int kNone = 0xFFFFFFFFu;
const float kColumn = 200.0f;           ///< cm: the column step along the placer's row 0 (0x12bd4c)
const float kLodScale = 0.00128f;       ///< the level of detail per cm of camera distance (gp-29792)
const int kLodMax = 5;
const int kStepEvery = 5;               ///< the entries step every 5th frame (0x12bb24)
const int kLodEvery = 16;               ///< the level of detail is taken every 16th drawn frame (0x12c63c)

struct Record {
    float weight;
    unsigned int handle[kFrames];
};

/** A row's slot (OG's 32-byte entry: +0 the record, +2 the frame, +4 / +6 the flipbook picks, +16 the place). */
struct Entry {
    int rec, frame, flip[2];
    float pos[3];
};

/** A row (OG's 160-byte row record): +0 the kind (the slot stride: 1, 2, 4), +2 the entries, +4 the list's count. */
struct Row {
    int kind, n, list, count, active;
    Entry e[kSlots];
};

/** An entry's material block: the count and its pointers, then the copies they point at. */
struct Block {
    int count;
    void* list[kMaxMats];
    unsigned char mat[kMaxMats][kMatBytes];
};

struct Placer {
    float m[3][3];                      ///< the draw matrix's rows 0-2
    float base[3], col[3], step[3];
    float lo[3], hi[3];
    int first[kLists], count[kLists];
    int on, lod, draws;
    Row row[kRows];
    tInstanceRecord inst[kRows][kSlots];    ///< the entries' records: stable, the renderer's records' owners
    Block block[kRows][kSlots];
};

struct Crowds {
    int loaded, n, nRec;
    int presented;                      ///< presented ticks since the load: the step's clock
    unsigned int rng;
    int drawn, culled;                  ///< entries drawn, placers out of view (the log)
    Placer* p;
    Record* rec;
};

Crowds sOc;

unsigned int Le32(const unsigned char* b) { return b[0] | b[1] << 8 | b[2] << 16 | (unsigned int)b[3] << 24; }

float LeF(const unsigned char* b)
{
    unsigned int u = Le32(b);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

int Log(void)
{
    static int on = -1;
    if (on < 0) {
        const char* e = getenv("SSX3_TRACK_CROWD_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** This file's generator (xorshift32): SSX 2000's rand calls (0x2109b0), never the game's streams. */
unsigned int Rand(void)
{
    unsigned int x = sOc.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sOc.rng = x;
    return x >> 8;
}

/** The instance a compiled handle (section | RID << 8) names, or null (its section not loaded). */
tInstanceRecord* Instance(unsigned int handle)
{
    cWorld* w = cWorld_m_pTheWorld;
    if (handle == kNone || !w || !w->m_pWorldCache)
        return 0;
    cWorldCacheTable* sec = w->m_pWorldCache->m_pSectionCacheTable[handle & 0xFF];
    if (!sec)
        return 0;
    unsigned int m = sec->m_pCacheTable[3].m_pDataTag[handle >> 8].m_bfuiMemLoc;
    return m ? (tInstanceRecord*)(unsigned long)(m << 2) : 0;
}

/** 0x12c008: the first record of row @p r's list whose cumulative weight reaches a draw in 0..1000, else 0. */
int Pick(const Placer& p, const Row& r)
{
    const float x = (float)(Rand() & 0xFFFFFF) * (1.0f / 16777216.0f) * 1000.0f;
    for (int i = 0; i < r.count; i++)
        if (x <= sOc.rec[p.first[r.list] + i].weight)
            return i;
    return 0;
}

/** 0x12c290 / 0x12c390 / 0x12c4a8: row @p k of placer @p p from list @p list. */
void Build(Placer& p, int k, int list)
{
    static const int kKind[kLists] = {1, 2, 4}, kN[kLists] = {4, 2, 1};
    static const float kFrom[kLists] = {-1.5f, -1.0f, 0.0f};
    Row& r = p.row[k];
    if (p.count[list] == 0) {
        r.active = 0;
        return;
    }
    r.kind = kKind[list], r.n = kN[list], r.list = list, r.count = p.count[list], r.active = 1;
    for (int j = 0; j < r.n; j++) {
        Entry& e = r.e[j * r.kind];
        const float c = kFrom[list] + (float)(j * r.kind);      // the columns: 1 a slot apart
        for (int a = 0; a < 3; a++)
            e.pos[a] = p.base[a] + p.step[a] * (float)k + p.col[a] * c;
        if (list != 0)
            e.rec %= r.count;
    }
}

/** 0x12c0b0: the rows of placer @p p at level of detail @p lod. */
void Rows(Placer& p, int lod)
{
    p.lod = lod;
    int a = 0, b = 1, c = 2;
    if (!p.count[0]) {
        a = p.count[1] ? 1 : 2;
        b = p.count[1] ? 1 : 2;
    } else if (p.count[1]) {
        c = p.count[2] ? 2 : 1;
    } else {
        b = c = p.count[2] ? 2 : 0;
    }
    const int kind[kLodMax + 1][kRows] = {{b, a, a}, {b, b, a}, {c, b, a}, {c, b, b}, {c, c, b}, {c, c, c}};
    for (int k = 0; k < kRows; k++)
        Build(p, k, kind[lod < 0 ? 0 : lod > kLodMax ? kLodMax : lod][k]);
}

/** 0x12bb88: every entry of placer @p p moves on a frame (a new record at frame 0). */
void Step(Placer& p)
{
    for (int k = 0; k < kRows; k++) {
        Row& r = p.row[k];
        if (r.kind <= 0)
            continue;
        for (int s = 0; s < kSlots; s += r.kind) {
            Entry& e = r.e[s];
            if (e.frame == 0) {
                e.rec = Pick(p, r);
                e.frame = 1;
            }
            if (++e.frame >= kFrames)
                e.frame = 0;
        }
    }
}

/** 0x12bce8: placer @p p from its matrix @p mat (row vectors) and row step @p rowStep (cm). */
void Setup(Placer& p, const float* mat, float rowStep)
{
    p.on = 0;
    if (!p.count[0] && !p.count[1] && !p.count[2])
        return;
    const float m[3][3] = {{mat[0], mat[1], 0.0f}, {0.0f, 0.0f, 1.0f}, {-mat[8], -mat[9], mat[10]}};
    memcpy(p.m, m, sizeof m);
    for (int a = 0; a < 3; a++) {
        p.col[a] = mat[a] * kColumn;
        p.step[a] = mat[8 + a] * -rowStep;
        p.base[a] = mat[12 + a];
    }
    Rows(p, p.lod);
    for (int k = 0; k < kRows; k++) {
        Row& r = p.row[k];
        for (int s = 0; s < kSlots; s++) {
            Entry& e = r.e[s];
            e.rec = Pick(p, r);
            const unsigned int x = Rand();
            e.frame = r.count > 0 ? (int)(x % (unsigned int)r.count) : 0;
            e.flip[0] = (int)(Rand() & 7);
            e.flip[1] = (int)(Rand() & 7);
        }
    }
    Step(p);
    p.on = 1;
}

/**
 * Entry @p s of row @p k of placer @p p, a model of @p persons people: its frame instance's record copied to the
 * entry's matrix, its meshes' flipbooks at the picks of slots s.. s + persons - 1, drawn with render flags @p flags.
 */
void DrawEntry(cPS2GraphicsMan* gfx, Placer& p, int k, int s, int persons, int flags)
{
    const Row& r = p.row[k];
    const Entry& e = r.e[s];
    if (e.rec < 0 || e.rec >= r.count || e.frame < 0 || e.frame >= kFrames)
        return;
    const tInstanceRecord* src = Instance(sOc.rec[p.first[r.list] + e.rec].handle[e.frame]);
    const tMaterialBlockRecord* mb = src ? src->m_MaterialBlock : 0;
    if (!src || !src->m_Model || !mb || mb->m_iNumMaterials > kMaxMats)
        return;
    t4Matrix mat;
    for (int a = 0; a < 3; a++) {
        mat.row[a].x = p.m[a][0], mat.row[a].y = p.m[a][1], mat.row[a].z = p.m[a][2], mat.row[a].w = 0.0f;
    }
    mat.row[3].x = e.pos[0], mat.row[3].y = e.pos[1], mat.row[3].z = e.pos[2], mat.row[3].w = 1.0f;
    tInstanceRecord& in = p.inst[k][s];
    memcpy(&in, src, sizeof in);
    memcpy(&in.m_fmTransform, &mat, sizeof mat);
    // the library's box in its own frame (its rows are orthonormal), its 8 corners carried to the entry's matrix
    const float* lm = (const float*)&src->m_fmTransform;
    float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
    for (int c = 0; c < 8; c++) {
        const float w[3] = {c & 1 ? src->m_fvMax.m[0] : src->m_fvMin.m[0], c & 2 ? src->m_fvMax.m[1] :
                            src->m_fvMin.m[1], c & 4 ? src->m_fvMax.m[2] : src->m_fvMin.m[2]};
        float l[3];
        for (int j = 0; j < 3; j++)
            l[j] = (w[0] - lm[12]) * lm[4 * j] + (w[1] - lm[13]) * lm[4 * j + 1] + (w[2] - lm[14]) * lm[4 * j + 2];
        for (int a = 0; a < 3; a++) {
            const float v = e.pos[a] + l[0] * p.m[0][a] + l[1] * p.m[1][a] + l[2] * p.m[2][a];
            lo[a] = v < lo[a] ? v : lo[a];
            hi[a] = v > hi[a] ? v : hi[a];
        }
    }
    for (int a = 0; a < 3; a++) {
        in.m_fvMin.m[a] = lo[a], in.m_fvMax.m[a] = hi[a];
        in.m_fvBSphere.m[a] = (lo[a] + hi[a]) * 0.5f;
    }
    in.m_fvBSphere.m[3] = __builtin_sqrtf((hi[0] - lo[0]) * (hi[0] - lo[0]) + (hi[1] - lo[1]) * (hi[1] - lo[1]) +
                                          (hi[2] - lo[2]) * (hi[2] - lo[2])) * 0.5f;
    Block& b = p.block[k][s];
    tMaterialRecord** list = mb->GetMaterialRecordList();
    b.count = mb->m_iNumMaterials;
    for (int m = 0; m < b.count; m++) {
        if (!list[m])
            return;
        memcpy(b.mat[m], list[m], kMatBytes);
        b.list[m] = b.mat[m];
        const tTextureFlipRecord* t = list[m]->m_TextureFlip.m_pTextureFlip;
        const int pick = m / 2 < persons && s + m / 2 < kSlots ? r.e[s + m / 2].flip[m & 1] : -1;
        if (t && pick >= 0 && pick < t->m_iNumTextures)
            ((tMaterialRecord*)b.mat[m])->m_sTexture = (short)t->GetTextureTable()[pick];
    }
    in.m_MaterialBlock = (tMaterialBlockRecord*)&b;
    gfx->RenderModel(&in, (const tMaterialBlockRecord*)&b, mat, 1.0f, 0, 0, flags);
    sOc.drawn++;
}

}  // namespace

/**
 * Reads world @p world's crowd stands from the big at overlay path @p path (from PcTracksSoundsLoad). A world without
 * the member has none; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksOgCrowdsLoad(const char* world, const char* path)
{
    PcTracksOgCrowdsClear();
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.ogc", world);
    if (!PcTracksBigMember(path, want, &off, &len))
        return;
    unsigned char* buf = (unsigned char*)malloc(len ? len : 1);
    if (!buf)
        HostFatal("tracks", "ogcrowds: out of memory");
    const int ok = len >= kHead && PlatOverlayReadPath(path, off, buf, len, 0) == (long)len &&
                   memcmp(buf, "PCTO", 4) == 0 && Le32(buf + 4) == 1 &&
                   len == kHead + Le32(buf + 8) * kPlacer + Le32(buf + 12) * kRecord;
    if (!ok)
        HostFatal("tracks", "%s: %s is not a version-1 crowd stand member: recompile the track "
                  "(tools/tracks/compile.py)", world, want);
    sOc.n = (int)Le32(buf + 8);
    sOc.nRec = (int)Le32(buf + 12);
    sOc.p = (Placer*)malloc(sizeof(Placer) * (unsigned long)(sOc.n ? sOc.n : 1));
    sOc.rec = (Record*)malloc(sizeof(Record) * (unsigned long)(sOc.nRec ? sOc.nRec : 1));
    if (!sOc.p || !sOc.rec)
        HostFatal("tracks", "ogcrowds: out of memory");
    memset(sOc.p, 0, sizeof(Placer) * (unsigned long)sOc.n);
    const unsigned char* rb = buf + kHead + (unsigned int)sOc.n * kPlacer;
    for (int i = 0; i < sOc.nRec; i++) {
        sOc.rec[i].weight = LeF(rb + kRecord * i);
        for (int f = 0; f < kFrames; f++)
            sOc.rec[i].handle[f] = Le32(rb + kRecord * i + 4 + 4 * f);
    }
    sOc.rng = 0x5C0FFEE1u;                  // a fixed seed: the same stands on every run (frames, logs)
    int on = 0;
    for (int i = 0; i < sOc.n; i++) {
        Placer& p = sOc.p[i];
        const unsigned char* b = buf + kHead + kPlacer * (unsigned int)i;
        float mat[16];
        for (int k = 0; k < 16; k++)
            mat[k] = LeF(b + 4 * k);
        for (int a = 0; a < 3; a++)
            p.lo[a] = LeF(b + 64 + 4 * a), p.hi[a] = LeF(b + 76 + 4 * a);
        for (int l = 0; l < kLists; l++) {
            p.first[l] = b[92 + 4 * l] | b[93 + 4 * l] << 8;
            p.count[l] = b[94 + 4 * l] | b[95 + 4 * l] << 8;
            if (p.first[l] + p.count[l] > sOc.nRec)
                HostFatal("tracks", "%s: %s: placer %d names records past the %d there", world, want, i, sOc.nRec);
        }
        Setup(p, mat, LeF(b + 88));
        on += p.on;
    }
    free(buf);
    sOc.loaded = 1;
    HostLog("tracks", "%s: crowd stands: %d placers (%d set up), %d records", world, sOc.n, on, sOc.nRec);
}

/** Forgets the crowd stands (a world picked or left). */
extern "C" void PcTracksOgCrowdsClear(void)
{
    free(sOc.p);
    free(sOc.rec);
    memset(&sOc, 0, sizeof sOc);
}

/** From PcTracksSoundsTick (hook tick_end), presented ticks only: every 5th, the entries step (0x12baf0). */
extern "C" void PcTracksOgCrowdsTick(void)
{
    if (!sOc.loaded || PcRollbackResimulating())
        return;
    if (Log() && sOc.presented % 300 == 0)
        HostLog("tracks", "ogcrowds: tick %d: %d entries drawn, %d placer draws out of view since the last",
                sOc.presented, sOc.drawn, sOc.culled);
    if (sOc.presented % 300 == 0)
        sOc.drawn = sOc.culled = 0;
    if (sOc.presented++ % kStepEvery != 0)
        return;
    for (int i = 0; i < sOc.n; i++)
        if (sOc.p[i].on)
            Step(sOc.p[i]);
}

/** Hook track_models_render (cGame::render, after the world's models): view @p view's crowd stands (0x12c5a0). */
extern "C" void PcHook_track_models_render(struct cGame* game, int view)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    cGameViewMan* views = game ? game->ViewMan : 0;
    if (!sOc.loaded || !gfx || !views || view < 0 || view > 1 || !views->PlayerCamera[view])
        return;
    const t4Vector eye = views->PlayerCamera[view]->Pose.P;
    const t4Matrix net = gfx->GetNetMatrix();
    const int flags = views->m_uiNumView >= 2 ? 0 : 0x800;     // cGame::renderModels' state, the box clipped
    for (int i = 0; i < sOc.n; i++) {
        Placer& p = sOc.p[i];
        if (!p.on)
            continue;
        t4Vector lo, hi;
        lo.x = p.lo[0], lo.y = p.lo[1], lo.z = p.lo[2], lo.w = 1.0f;
        hi.x = p.hi[0], hi.y = p.hi[1], hi.z = p.hi[2], hi.w = 1.0f;
        if (gfx->ClipBoundBox(lo, hi, net) == GM_CLIPCODE_OUTSIDE) {
            sOc.culled++;
            continue;
        }
        if (p.draws++ % kLodEvery == 0) {
            const float dx = p.base[0] - eye.x, dy = p.base[1] - eye.y, dz = p.base[2] - eye.z;
            const int lod = (int)(__builtin_sqrtf(dx * dx + dy * dy + dz * dz) * kLodScale);
            if ((lod < kLodMax ? lod : kLodMax) != p.lod)
                Rows(p, lod < kLodMax ? lod : kLodMax);
        }
        for (int k = 0; k < kRows; k++) {
            const Row& r = p.row[k];
            if (!r.active)
                continue;
            for (int s = 0; s < kSlots; s += r.kind)
                DrawEntry(gfx, p, k, s, r.kind, flags);
        }
    }
}
