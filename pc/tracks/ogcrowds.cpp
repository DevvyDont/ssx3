// pc/tracks/ogcrowds.cpp: SSX (2000)'s crowd stands (the CrowdBox node, 17) and its leader-following car on imported
// tracks (rounds OM3, OM4; docs/tracks/OG.md 32, 33, COMPILER.md 58, 59). Host build only.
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
//
// The leader-following car (member version 2, round OM4; Megaplex's crowd ferris wheel, `octocar_00`): a SplinePath of
// sequence 3 and an AnimTexFlip in SSX (2000) (SLUS_200.95; described, not transcribed):
//  - Its update (0x1e7130, each frame): the distance along the spline goes up by the speed (cm a frame; the record's
//    m/s x 100 / 60 at the start, 0x1e6c84); at or past the spline's length the speed becomes 0 (0x1e71f4).
//  - Its draw (0x1e7628, each view): for an owner that is not solid (the car), while the spline's box is in view
//    (0x218ad0), the copy's place and tangent at the distance (0x1e72d0; the distance wraps at the length, below 0
//    the first segment goes on, 0x218a00) and then the speed (0x1e7538): (the leader's position . tangent + 6000 cm -
//    the copy's . tangent) / 10, the leader the rider with the least distance left (+156; the first of equals).
//  - The copy is drawn with S x A (0x1e7628; S turns the model's y up), A its heading at its place: here SSX 3's
//    cMultiSplineModifier's matrix for the orientation and Heading = 90 degrees + the record's (the importer's rule for
//    the chair lifts' AddMultiSpline, which draws as OG's), the model's own animation and flipbooks on it.
//  - The AnimTexFlip: an AnimObject cycle (SSX 3's cAnimObjectNode::updateCycle: from the animation's start to the
//    model's length, rate x 30 frames a second) and a TexFlip of the model's flipbooks from the start frame (below 0:
//    1-7 drawn) at its frames a second, wrapping (0x19ee90).
// The port keeps the car in host memory: the distance, the animation and the flip step on presented ticks (hook
// tick_end, not in a rollback's re-simulation; the race's restart starts it again), the speed is taken in the draw
// from the presented riders (read only), and the car's instances (hidden: the world never draws them) are drawn as
// copies at its place from hook track_models_render. It writes no game memory.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "placementnew.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "object/animframe.h"
#include "object/spline3d.h"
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
const unsigned int kHead1 = 16, kHead = 20, kPlacer = 104, kRecord = 40, kCar = 68;  ///< the member (ptcmember.py)
const unsigned int kNone = 0xFFFFFFFFu;
const float kColumn = 200.0f;           ///< cm: the column step along the placer's row 0 (0x12bd4c)
const float kLodScale = 0.00128f;       ///< the level of detail per cm of camera distance (gp-29792)
const int kLodMax = 5;
const int kStepEvery = 5;               ///< the entries step every 5th frame (0x12bb24)
const int kLodEvery = 16;               ///< the level of detail is taken every 16th drawn frame (0x12c63c)
const int kCarParts = 4;                ///< a car's instances (a split model's groups; ptcmember.py OGC_CAR_HANDLES)
const int kCarMeshes = 24;              ///< a car part's meshes at most (the PS2's scratchpad's 24 bones)
const int kMaxCars = 4;                 ///< cars a world (Megaplex: 1)
const float kOgFrames = 60.0f;          ///< SSX 2000's frames a second (its updates' step)
const float kAnimFps = 30.0f;           ///< an AnimObject's frames a second at rate 1 (0x19cd58; SSX 3's 1 / 30)
const float kCmPerMs = 100.0f / 60.0f;  ///< a SplinePath's speed: m/s x 100 / 60 cm a frame (0x1e6c84)
const float kDegToRad = 0.01745329424738884f;   ///< SSX 3's (cMultiSplineModifier's HeadTweak)
const int kOrientPitch = 1, kOrientHeading = 2; ///< SSX 3's kSplineOrient_ bits (OG's 3 - its own, SPLINE_ORIENT)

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

/** A part's flipbook copy and animation: its material block (Block) and its meshes' frames. */
struct CarPart {
    tInstanceRecord inst;               ///< the copy the renderer draws (stable while the frame is filed)
    Block block;
    t4Matrix bones[kCarMeshes];         ///< the meshes' matrices for RenderModel (16-byte aligned: t4Matrix)
    cMeshAnimFrame* frame;              ///< its animated meshes' frames (frameBuf, aligned), set up at the first draw
    unsigned char* frameBuf;
    int nFrames, setUp;
    float time;                         ///< the AnimObject's time (s)
    float from, to;                     ///< its cycle (s): the record's frames or the model's start time and length
};

/** A leader-following car (member version 2): its record and its state in host memory. */
struct Car {
    unsigned int handle[kCarParts];
    unsigned int splineId;
    float speed0, heading, lead, gain;  ///< m/s; rad; cm; the share of the gap a frame
    int orient, copies, animType, flipStart;
    float from, to, rate, fps;          ///< the AnimObject's frames (below 0: the default) and rate; the TexFlip's fps
    int ready;                          ///< its spline is set up (the world is in)
    cSpline spline;
    tSplineSegmentRecord* first;        ///< the spline's first segment (a distance below 0 goes on along it)
    float dist, speed;                  ///< cm along the spline; cm a frame
    float flip;                         ///< the TexFlip's frame
    int lastTick;                       ///< the AI tick last presented (a smaller one: the race started again)
    float pos[3];                       ///< its place as last drawn (the log)
    int leader;                         ///< the leader's rider index as last drawn (the log; -1 none)
    CarPart part[kCarParts];
};

struct Crowds {
    int loaded, n, nRec, nCars;
    int presented;                      ///< presented ticks since the load: the step's clock
    unsigned int rng;
    int drawn, culled;                  ///< entries drawn, placers out of view (the log)
    Placer* p;
    Record* rec;
    Car* car;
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

/** The car's start (its load and the race's restart): the spline's start, the record's speed, the cycles' starts. */
void CarStart(Car& c)
{
    c.dist = 0.0f;
    c.speed = c.speed0 * kCmPerMs;
    c.leader = -1;
    c.flip = c.flipStart >= 0 ? (float)c.flipStart : (float)(1 + Rand() % 7);
    for (int k = 0; k < kCarParts; k++)
        c.part[k].time = -1.0f;     // the AnimObject's from, once the part's model is known (CarDraw)
}

/**
 * The car's place and unit tangent at distance @p d (0x218a00: past the length it wraps, below 0 the first segment;
 * its segment code 0x218710 scales the tangent by 1 / its length, vrsqrt, where SSX 3's getPos gives the cubic's
 * derivative).
 */
void CarAt(Car& c, float d, t4Vector& pos, t4Vector& dir)
{
    t4Vector acc;
    if (d < 0.0f && c.first)
        static_cast<cSplineSegment*>(c.first)->getPos(d, pos, dir, acc);
    else
        c.spline.getPos(d, &pos, &dir, &acc);
    const float n2 = dir.x * dir.x + dir.y * dir.y + dir.z * dir.z;
    const float inv = n2 > 0.0f ? 1.0f / __builtin_sqrtf(n2) : 0.0f;
    dir.x *= inv, dir.y *= inv, dir.z *= inv;
}

/** The leader (0x1e7538): the index of the rider with the least distance left, the first of equals; or -1. */
int Leader(cAI* ai)
{
    int lead = -1;
    for (int i = 0; ai && i < ai->NumberOfRidersAllocated && i < 6; i++) {
        const cRider* r = ai->Riders[i];
        if (r && (lead < 0 || r->mDistToFinish < ai->Riders[lead]->mDistToFinish))
            lead = i;
    }
    return lead;
}

/**
 * Part @p k of car @p c drawn at @p root (S x the heading matrix, its place in row 3): its meshes' matrices from the
 * model's animation at the part's time (cAnimNode::makeAnimMats' rule: a frame matrix or the mesh's own, the
 * translation x the instance scale, under its parent) and its flipbooks at the car's frame.
 */
void CarDraw(cPS2GraphicsMan* gfx, Car& c, int k, const t4Matrix& root, int flags)
{
    CarPart& pt = c.part[k];
    const tInstanceRecord* src = Instance(c.handle[k]);
    const tModelRecord* model = src ? src->m_Model : 0;
    const tMaterialBlockRecord* mb = src ? src->m_MaterialBlock : 0;
    if (!model || !mb || model->m_iNumMeshes > kCarMeshes || mb->m_iNumMaterials > kMaxMats)
        return;
    const tMeshHeirarchyRecord* hier = model->m_MeshHeirarchy;
    if (!pt.setUp) {
        pt.setUp = 1;
        for (int i = 0; i < model->m_iNumMeshes; i++)
            pt.nFrames += hier[i].m_MeshAnim != 0;
        pt.frameBuf = (unsigned char*)malloc(sizeof(cMeshAnimFrame) * (unsigned long)(pt.nFrames + 1));
        if (!pt.frameBuf)
            HostFatal("tracks", "ogcrowds: out of memory");
        pt.frame = (cMeshAnimFrame*)(((unsigned long)pt.frameBuf + 15) & ~15ul);
        for (int i = 0, f = 0; i < model->m_iNumMeshes; i++)
            if (hier[i].m_MeshAnim) {
                cMeshAnimFrame* fr = new (&pt.frame[f++]) cMeshAnimFrame();    // as cAnimNode_setAnimMeshCache
                fr->setAnimRecord((float*)hier[i].m_MeshAnim);
            }
    }
    if (pt.time < 0.0f) {
        // SSX 3's AnimObject (cAnimObjectNode's ctor and setRate): from the first animated mesh's start time or the
        // record's frame / 30, to the model's length or the record's frame / 30
        pt.from = c.from >= 0.0f ? c.from / kAnimFps : pt.nFrames ? pt.frame[0].getStartTime() : 0.0f;
        pt.to = c.to >= 0.0f ? c.to / kAnimFps : model->m_fAnimTime;
        pt.time = pt.from;
    }
    const float to = pt.to;
    const float s = src->m_fScale;
    for (int i = 0, f = 0; i < model->m_iNumMeshes; i++) {
        t4Matrix local;
        if (hier[i].m_MeshAnim) {
            cMeshAnimFrame* fr = &pt.frame[f++];
            fr->cMeshAnimFrame::update(pt.time < to ? pt.time : to);
            local = fr->FrameMatrix;
        } else {
            memcpy(&local, hier[i].m_pMeshMatrix, sizeof local);
        }
        local.row[3].x *= s, local.row[3].y *= s, local.row[3].z *= s;
        const int up = hier[i].m_iParentID;
        if (up != tMeshHeirarchyRecord::kNoParent && up >= 0 && up < i) {
            t4Matrix m;
            for (int r = 0; r < 4; r++) {
                const float* a = &local.row[r].x;
                float* o = &m.row[r].x;
                for (int j = 0; j < 4; j++)
                    o[j] = a[0] * (&pt.bones[up].row[0].x)[j] + a[1] * (&pt.bones[up].row[1].x)[j] +
                           a[2] * (&pt.bones[up].row[2].x)[j] + a[3] * (&pt.bones[up].row[3].x)[j];
            }
            local = m;
        }
        pt.bones[i] = local;
    }
    tInstanceRecord& in = pt.inst;
    memcpy(&in, src, sizeof in);
    memcpy(&in.m_fmTransform, &root, sizeof root);
    // the box: the home box's corners carried from the home matrix to the car's, grown by half its size (the wheel
    // turns within it)
    const float* lm = (const float*)&src->m_fmTransform;
    float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
    for (int q = 0; q < 8; q++) {
        const float w[3] = {q & 1 ? src->m_fvMax.m[0] : src->m_fvMin.m[0], q & 2 ? src->m_fvMax.m[1] :
                            src->m_fvMin.m[1], q & 4 ? src->m_fvMax.m[2] : src->m_fvMin.m[2]};
        float l[3];
        for (int j = 0; j < 3; j++)
            l[j] = (w[0] - lm[12]) * lm[4 * j] + (w[1] - lm[13]) * lm[4 * j + 1] + (w[2] - lm[14]) * lm[4 * j + 2];
        const float* rm = &root.row[0].x;
        for (int a = 0; a < 3; a++) {
            const float v = rm[12 + a] + l[0] * rm[a] + l[1] * rm[4 + a] + l[2] * rm[8 + a];
            lo[a] = v < lo[a] ? v : lo[a];
            hi[a] = v > hi[a] ? v : hi[a];
        }
    }
    float r2 = 0.0f;
    for (int a = 0; a < 3; a++) {
        const float g = (hi[a] - lo[a]) * 0.5f;
        in.m_fvMin.m[a] = lo[a] - g, in.m_fvMax.m[a] = hi[a] + g;
        in.m_fvBSphere.m[a] = (lo[a] + hi[a]) * 0.5f;
        r2 += 4.0f * g * g;
    }
    in.m_fvBSphere.m[3] = __builtin_sqrtf(r2) * 2.0f;
    Block& b = pt.block;
    tMaterialRecord** list = mb->GetMaterialRecordList();
    b.count = mb->m_iNumMaterials;
    for (int m = 0; m < b.count; m++) {
        if (!list[m])
            return;
        memcpy(b.mat[m], list[m], kMatBytes);
        b.list[m] = b.mat[m];
        const tTextureFlipRecord* t = list[m]->m_TextureFlip.m_pTextureFlip;
        if (t && t->m_iNumTextures > 0)
            ((tMaterialRecord*)b.mat[m])->m_sTexture = (short)t->GetTextureTable()[(int)c.flip % t->m_iNumTextures];
    }
    in.m_MaterialBlock = (tMaterialBlockRecord*)&b;
    gfx->RenderModel(&in, (const tMaterialBlockRecord*)&b, root, 1.0f, pt.bones, 0, flags);
}

/**
 * Car @p c in a view (0x1e7628): while its spline is in view, its place and tangent and then its speed from the leader
 * of @p ai (0x1e7538); then each copy drawn at S x the heading matrix (the file's note).
 */
void CarView(cPS2GraphicsMan* gfx, Car& c, cAI* ai, int flags)
{
    if (c.ready != 1 || !c.spline.isVisible())
        return;                         // OG computes and draws the copies only then
    t4Vector p, d;
    CarAt(c, c.dist, p, d);
    c.leader = Leader(ai);
    const cRider* lead = c.leader >= 0 ? ai->Riders[c.leader] : 0;
    if (lead)
        c.speed = (lead->mPosition.x * d.x + lead->mPosition.y * d.y + lead->mPosition.z * d.z + c.lead -
                   (p.x * d.x + p.y * d.y + p.z * d.z)) * c.gain;
    c.pos[0] = p.x, c.pos[1] = p.y, c.pos[2] = p.z;
    // cMultiSplineModifier::updateNodes' matrix (heading rz = -atan2(dir.y, dir.x), pitch ry = atan2(dir.z, |dir.xy|),
    // rx 0) turned by HeadTweak about z first, after OG's S (rows (1 0 0), (0 0 1), (0 -1 0))
    const float rz = (c.orient & kOrientHeading) ? -__builtin_atan2f(d.y, d.x) : 0.0f;
    const float ry = (c.orient & kOrientPitch) ? __builtin_atan2f(d.z, __builtin_sqrtf(d.x * d.x + d.y * d.y)) : 0.0f;
    const float sy = __builtin_sinf(ry), cy = __builtin_cosf(ry), sz = __builtin_sinf(rz), cz = __builtin_cosf(rz);
    const float n[3][3] = {{cy * cz, -cy * sz, sy}, {sz, cz, 0.0f}, {-sy * cz, sy * sz, cy}};
    const float h = c.heading + 90.0f * kDegToRad;
    const float sh = __builtin_sinf(h), ch = __builtin_cosf(h);
    const float rot[3][3] = {{ch, -sh, 0.0f}, {sh, ch, 0.0f}, {0.0f, 0.0f, 1.0f}};
    const float sm[3][3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, -1.0f, 0.0f}};
    float sr[3][3], m[3][3];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            sr[i][j] = sm[i][0] * rot[0][j] + sm[i][1] * rot[1][j] + sm[i][2] * rot[2][j];
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m[i][j] = sr[i][0] * n[0][j] + sr[i][1] * n[1][j] + sr[i][2] * n[2][j];
    t4Matrix root;
    for (int i = 0; i < 3; i++)
        root.row[i].x = m[i][0], root.row[i].y = m[i][1], root.row[i].z = m[i][2], root.row[i].w = 0.0f;
    root.row[3].x = p.x, root.row[3].y = p.y, root.row[3].z = p.z, root.row[3].w = 1.0f;
    for (int k = 0; k < kCarParts; k++)
        if (c.handle[k] != kNone)
            CarDraw(gfx, c, k, root, flags);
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
    const int read = len >= kHead1 && PlatOverlayReadPath(path, off, buf, len, 0) == (long)len &&
                     memcmp(buf, "PCTO", 4) == 0;
    const unsigned int version = read ? Le32(buf + 4) : 0, head = version == 2 ? kHead : kHead1;
    const unsigned int cars = version == 2 && len >= kHead ? Le32(buf + 16) : 0;
    const int ok = read && (version == 1 || version == 2) && cars <= (unsigned int)kMaxCars &&
                   len == head + Le32(buf + 8) * kPlacer + Le32(buf + 12) * kRecord + cars * kCar;
    if (!ok)
        HostFatal("tracks", "%s: %s is not a version-2 crowd member: recompile the track "
                  "(tools/tracks/compile.py)", world, want);
    sOc.n = (int)Le32(buf + 8);
    sOc.nRec = (int)Le32(buf + 12);
    sOc.nCars = (int)cars;
    sOc.p = (Placer*)malloc(sizeof(Placer) * (unsigned long)(sOc.n ? sOc.n : 1));
    sOc.rec = (Record*)malloc(sizeof(Record) * (unsigned long)(sOc.nRec ? sOc.nRec : 1));
    if (!sOc.p || !sOc.rec)
        HostFatal("tracks", "ogcrowds: out of memory");
    memset(sOc.p, 0, sizeof(Placer) * (unsigned long)sOc.n);
    const unsigned char* rb = buf + head + (unsigned int)sOc.n * kPlacer;
    for (int i = 0; i < sOc.nRec; i++) {
        sOc.rec[i].weight = LeF(rb + kRecord * i);
        for (int f = 0; f < kFrames; f++)
            sOc.rec[i].handle[f] = Le32(rb + kRecord * i + 4 + 4 * f);
    }
    sOc.rng = 0x5C0FFEE1u;                  // a fixed seed: the same stands on every run (frames, logs)
    int on = 0;
    for (int i = 0; i < sOc.n; i++) {
        Placer& p = sOc.p[i];
        const unsigned char* b = buf + head + kPlacer * (unsigned int)i;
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
    if (sOc.nCars) {
        sOc.car = (Car*)malloc(sizeof(Car) * (unsigned long)sOc.nCars);
        if (!sOc.car)
            HostFatal("tracks", "ogcrowds: out of memory");
        memset(sOc.car, 0, sizeof(Car) * (unsigned long)sOc.nCars);
    }
    const unsigned char* cb = rb + (unsigned int)sOc.nRec * kRecord;
    for (int i = 0; i < sOc.nCars; i++) {
        Car& c = sOc.car[i];
        const unsigned char* b = cb + kCar * (unsigned int)i;
        for (int k = 0; k < kCarParts; k++)
            c.handle[k] = Le32(b + 4 * k);
        c.splineId = Le32(b + 16);
        c.speed0 = LeF(b + 20), c.heading = LeF(b + 24), c.lead = LeF(b + 28), c.gain = LeF(b + 32);
        c.orient = (int)Le32(b + 36), c.copies = (int)Le32(b + 40), c.animType = (int)Le32(b + 44);
        c.from = LeF(b + 48), c.to = LeF(b + 52), c.rate = LeF(b + 56);
        c.flipStart = (int)Le32(b + 60), c.fps = LeF(b + 64);
        // OG's orientation (+16: 0 heading and pitch, 1 heading, 2 pitch, 3 none; 0x1e7370) as SSX 3's
        c.orient = 3 - (c.orient & 3);
        CarStart(c);
    }
    free(buf);
    sOc.loaded = 1;
    HostLog("tracks", "%s: crowd stands: %d placers (%d set up), %d records; %d leader-following car(s)", world, sOc.n,
            on, sOc.nRec, sOc.nCars);
}

/** Forgets the crowd stands (a world picked or left). */
extern "C" void PcTracksOgCrowdsClear(void)
{
    for (int i = 0; i < sOc.nCars; i++)
        for (int k = 0; k < kCarParts; k++)
            free(sOc.car[i].part[k].frameBuf);
    free(sOc.car);
    free(sOc.p);
    free(sOc.rec);
    memset(&sOc, 0, sizeof sOc);
}

/**
 * From PcTracksSoundsTick (hook tick_end), presented ticks only: every 5th, the entries step (0x12baf0); each car's
 * distance, animation and flip step (0x1e7130; the race's restart, an AI tick below the last, starts it again).
 */
extern "C" void PcTracksOgCrowdsTick(struct cGame* game)
{
    if (!sOc.loaded || PcRollbackResimulating())
        return;
    const int tick = game && game->AI ? game->AI->AITick : 0;
    for (int i = 0; i < sOc.nCars; i++) {
        Car& c = sOc.car[i];
        if (!c.ready && cWorld_m_pTheWorld) {
            c.spline.SplineId = 0xFFFFFFFFu, c.spline.Seg = 0, c.spline.SegIndex = 0, c.spline.Length = 0.0f;
            c.spline.init(c.splineId);
            c.first = c.spline.Seg;
            c.ready = c.spline.Seg && c.spline.Length > 0.0f ? 1 : -1;
            HostLog("tracks", "ogcrowds: car %d: spline %#x, %.0f cm", i, c.splineId, (double)c.spline.Length);
        }
        if (tick < c.lastTick)
            CarStart(c);
        c.lastTick = tick;
        if (c.ready != 1)
            continue;
        c.dist += c.speed;
        if (c.dist >= c.spline.Length)
            c.speed = 0.0f;             // sequence 3 at the end (0x1e71f4)
        for (int k = 0; k < kCarParts; k++) {
            CarPart& pt = c.part[k];
            if (pt.time < 0.0f || c.animType != 1)
                continue;               // the cycle (SSX 3's updateCycle); the importer gives only cycles
            pt.time += c.rate / kOgFrames;     // SSX 3's AnimSpeed: Speed (30 x rate) / 30 / TimerHz s a tick
            if (pt.time > pt.to)
                pt.time = pt.from + (pt.time - pt.to);
        }
        c.flip += c.fps / kOgFrames;
        if (Log() && sOc.presented % 300 == 0)
            HostLog("tracks", "ogcrowds: tick %d: car %d at %.0f of %.0f cm, %.1f cm a frame, place %.0f %.0f %.0f, "
                    "leader %d", tick, i, (double)c.dist, (double)c.spline.Length, (double)c.speed, (double)c.pos[0],
                    (double)c.pos[1], (double)c.pos[2], c.leader);
    }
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

/**
 * Hook track_models_render (cGame::render, after the world's models): view @p view's crowd stands (0x12c5a0) and cars
 * (0x1e7628).
 */
extern "C" void PcHook_track_models_render(struct cGame* game, int view)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    cGameViewMan* views = game ? game->ViewMan : 0;
    if (!sOc.loaded || !gfx || !views || view < 0 || view > 1 || !views->PlayerCamera[view])
        return;
    const t4Vector eye = views->PlayerCamera[view]->Pose.P;
    const t4Matrix net = gfx->GetNetMatrix();
    const int flags = views->m_uiNumView >= 2 ? 0 : 0x800;     // cGame::renderModels' state, the box clipped
    for (int i = 0; i < sOc.nCars; i++)
        CarView(gfx, sOc.car[i], game->AI, flags);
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
