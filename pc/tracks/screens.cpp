// pc/tracks/screens.cpp: SSX Tricky's waving flags (Flag, node 13) and jumbotron screens (Movie, node 23) on imported
// tracks (round R2H; notes/tracks/TRICKY.md 26, COMPILER.md 26). Host build only.
//
// A compiled world may carry data/worlds/<world>.scn (tools/tracks/ptcmember.py screens_member): its flags (Tricky's
// set-up, done at convert time: the 8 x 2 grid in the node's space, its texture coordinates, the draw matrix, the
// colour, the wave's rate and amplitude), its screen instances and the course's video, decoded at convert time from
// the user's disc (Tricky's DXT1 rule) into the PS2's 16-bit texels.
// Tricky's rules (SLUS_203.26, read only; described, not transcribed; TRICKY.md 26):
//  - Flag (0x144e48 -> 0x144ec8): with a lifetime the node ends when it counts down to 0; otherwise the phase grows by
//    the rate a frame and wraps at 1, and column i of the grid moves along the node's x by amplitude x i / 8 x
//    sin(i / 8 x 2 pi - phase x 2 pi), the still end's column not at all. The set-up (0x144938) takes a random phase
//    (and a random rate or amplitude when the record asks); the grid is drawn (0x145258) with the draw matrix in place
//    of the model.
//  - Movie (0x148b28, 0x148d28, the manager 0x1ffa88): one stream a course, opened while a screen exists; the next
//    frame every 60 / 15 = 4 game frames, looping; every material of a screen's model shows it.
// The port: the flags' grids are host vertex arrays the renderer's RenderModel draws in place of the flag's model
// (PcTracksFlagMesh: the model's own first context, so its material, blend and depth rules), the video a host texture
// whose texels change every fourth presented tick, and a screen instance is drawn with a copy of its material block
// whose textures are the video (PcTracksMovieMaterial, as pc/tracks/crowds.cpp's crowds). Presentation only: nothing
// in game memory changes, the random draws are this file's generator, and both advance on presented ticks only (not
// in a rollback's re-simulation).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/graphicsman.h"
#include "render/ps2graphicsman.h"
#include "world/instancerecord.h"
#include "world/world.h"
#include "world/worldcache.h"
#include "world/worldrecords.h"
#pragma clang diagnostic pop

#include "../../host/gfx/modelcache.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern "C" void* malloc(unsigned long size);
extern "C" void free(void* p);
extern "C" float sinf(float x);

namespace {

const unsigned int kHeader = 28;            ///< "PCTV", version, counts, the period, the loop (ptcmember.py SCN_HEAD)
const unsigned int kFlagBytes = 416;        ///< ptcmember.py SCN_FLAG
const unsigned int kMaxMember = 16u << 20;  ///< the video: ~4 MB a course
const int kGrid = 8;                        ///< the grid's columns (two rows)
const int kVerts = 2 * kGrid, kIndices = 3 * (kVerts - 2);
const int kVideoW = 128, kVideoH = 64;
const int kMaxBlock = 4;                    ///< a screen's materials (the stream's block holds four: 0x1ff6f0)
const int kMatBytes = 20;                   ///< a compiled material record (compile.py encode_material)
const unsigned int kNoHandle = 0xFFFFFFFFu;
const float kTwoPi = 6.2831855f;            ///< 0x40c90fdb (0x144ec8)
const float kSixtieth = 1.0f / 60.0f;       ///< 0x3c888889

/** One flag (one compiled handle): Tricky's node, its grid and the mesh RenderModel draws. */
struct Flag {
    unsigned int handle;
    int end, life0, rnd;                    ///< the still end (0: column 0), the lifetime (frames, 0 none), random bits
    float rate0, amp0, drawX;
    unsigned char rgba[4];
    float m[16];                            ///< the draw matrix (the instance's rows x the draw scale; floats: the
                                            ///< pool is malloc's, not 16-byte aligned)
    float rows[2][kGrid][3], uvs[2][kGrid][2];
    // the node (made when the instance is in the world, as its start chain makes it)
    int on, life, dead;
    float phase, rate, amp;
    // the mesh RenderModel draws (positions in the node's space)
    sGfxModelMesh mesh;
    sGfxModelContext ctx;
    int first[2];
    sGfxModelVertex v[kVerts];
    unsigned short idx[kIndices];
    unsigned char col[4 * kVerts];
};

/** One screen instance and its copy of its material block, every texture the video. */
struct Screen {
    unsigned int handle;
    const tMaterialBlockRecord* model;      ///< the block the copy was made from
    struct Block {
        int count;
        void* list[kMaxBlock];
        unsigned char mat[kMaxBlock][kMatBytes];
    } block;
    int valid;
};

struct Screens {
    int loaded;
    unsigned char* member;
    int nFlags, nScreens, nFrames, period, loop;
    Flag* flag;
    Screen* screen;
    const unsigned char* frames;            ///< nFrames x 128 x 64 u16 (RGBA5551)
    unsigned char* texels;                  ///< 128 x 64 RGBA8 (PS2 alpha), the frame shown
    int tex;                                ///< the video's texture (-1: not made)
    int open, clock, frame, shownFrame;     ///< the stream: open while a screen is in the world
    unsigned int rng;
    int presented, drawnFlags, drawnScreens;
};

Screens sSc;

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }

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
        const char* e = getenv("SSX3_TRACK_SCREENS_LOG");
        on = e && *e == '1';
    }
    return on;
}

/** This file's generator (xorshift32), never the game's streams. */
unsigned int Rand(void)
{
    unsigned int x = sSc.rng;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    sSc.rng = x;
    return x;
}

/** 0x23d4a8's draw as 0x144938 uses it: a mantissa from the low 23 bits, in [1, 2), less 1. */
float Rand01(void)
{
    unsigned int u = (Rand() & 0x7FFFFFu) | 0x3F800000u;
    float f;
    memcpy(&f, &u, 4);
    return f - 1.0f;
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

/** 0x144ec8: flag @p f's grid at its phase, into its mesh's vertices. */
void Grid(Flag& f)
{
    float off[kGrid];
    const float base = f.phase * -kTwoPi;
    for (int i = 0; i < kGrid; i++)
        off[i] = 0.0f;
    for (int i = 1; i < kGrid; i++) {
        const float t = (float)i * 0.125f;
        const float s = f.amp * t * sinf(base + t * kTwoPi);
        off[f.end ? kGrid - 1 - i : i] = s;
    }
    for (int r = 0; r < 2; r++)
        for (int i = 0; i < kGrid; i++) {
            sGfxModelVertex& v = f.v[2 * i + r];
            v.mX = f.rows[r][i][0] + off[i];
            v.mY = f.rows[r][i][1];
            v.mZ = f.rows[r][i][2];
        }
}

/** 0x144938: the node is made (its instance came into the world): a random phase and, when asked, rate / amplitude. */
void Start(Flag& f)
{
    f.on = 1, f.dead = 0;
    f.life = f.life0;
    f.amp = f.amp0;
    if (f.rnd & 2)
        f.amp = (Rand01() * 45.0f + 5.0f) * kSixtieth / f.drawX;
    f.rate = f.rate0;
    if (f.rnd & 1)
        f.rate = (Rand01() * 1.5f + 0.5f) * kSixtieth;
    f.phase = Rand01() + 0.0f;
    Grid(f);
}

/** 0x144e48: one frame of flag @p f. */
void Step(Flag& f)
{
    if (f.life > 0 && --f.life == 0) {
        f.dead = 1;                         // the node ends (vtable +176): the model is drawn as it was
        return;
    }
    f.phase += f.rate;
    if (f.phase >= 1.0f)
        f.phase -= 1.0f;
    Grid(f);
}

/** The flag whose handle is @p h (binary search: the member sorts them), or null. */
Flag* FindFlag(unsigned int h)
{
    int lo = 0, hi = sSc.nFlags - 1;
    while (lo <= hi) {
        const int mid = (lo + hi) / 2;
        const unsigned int k = sSc.flag[mid].handle;
        if (k == h)
            return &sSc.flag[mid];
        if (k < h)
            lo = mid + 1;
        else
            hi = mid - 1;
    }
    return 0;
}

Screen* FindScreen(unsigned int h)
{
    for (int i = 0; i < sSc.nScreens; i++)
        if (sSc.screen[i].handle == h)
            return &sSc.screen[i];
    return 0;
}

/** Video frame @p k as RGBA8 (the GS's 16-bit expansion: 5-bit channels << 3, the A bit as 0x80) into the texture. */
void ShowFrame(int k)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (!gfx || !sSc.texels || k == sSc.shownFrame)
        return;
    const unsigned char* p = sSc.frames + (unsigned long)k * 2 * kVideoW * kVideoH;
    for (int i = 0; i < kVideoW * kVideoH; i++) {
        const unsigned int c = p[2 * i] | p[2 * i + 1] << 8;
        sSc.texels[4 * i] = (unsigned char)((c & 31) << 3);
        sSc.texels[4 * i + 1] = (unsigned char)(((c >> 5) & 31) << 3);
        sSc.texels[4 * i + 2] = (unsigned char)(((c >> 10) & 31) << 3);
        sSc.texels[4 * i + 3] = (c & 0x8000) ? 0x80 : 0;
    }
    if (sSc.tex < 0) {
        sSc.tex = gfx->AddTexture1((const char*)sSc.texels, "pctrkvid", kVideoW, kVideoH, 0, GM_TEXEL_ARGB8888, 0, 0,
                                   0, 1, -1);
        for (int i = 0; i < sSc.nScreens; i++)
            sSc.screen[i].model = 0;        // made again with the texture
    } else {
        gfx->SetNewTextureData1(sSc.tex, (const char*)sSc.texels, kVideoW, kVideoH, 0, GM_TEXEL_ARGB8888, 0, 0, 1);
    }
    sSc.shownFrame = k;
}

/** Screen @p s's copy of its instance's material block, every texture the video's (made again when the block
 * changed). */
void Bind(Screen& s, const tInstanceRecord* inst)
{
    const tMaterialBlockRecord* m = inst ? inst->m_MaterialBlock : 0;
    if (m == s.model)
        return;
    s.model = m;
    s.valid = 0;
    if (!m || m->m_iNumMaterials < 1 || m->m_iNumMaterials > kMaxBlock || sSc.tex < 0)
        return;
    tMaterialRecord** list = ((tMaterialBlockRecord*)m)->GetMaterialRecordList();
    s.block.count = m->m_iNumMaterials;
    for (int k = 0; k < s.block.count; k++) {
        if (!list[k])
            return;
        memcpy(s.block.mat[k], list[k], kMatBytes);
        short* tex = (short*)s.block.mat[k];
        tex[0] = (short)sSc.tex;            // the stream's material: the video, no second texture (0x1ff6f0)
        tex[1] = -1;
        s.block.list[k] = s.block.mat[k];
    }
    s.valid = 1;
}

/** Builds flag @p f's mesh frame (indices, texture coordinates, normals, colours) once at the load. */
void MakeMesh(Flag& f)
{
    for (int r = 0; r < 2; r++)
        for (int i = 0; i < kGrid; i++) {
            sGfxModelVertex& v = f.v[2 * i + r];
            v.mU = f.uvs[r][i][0], v.mV = f.uvs[r][i][1];
            v.mNx = 1.0f, v.mNy = 0.0f, v.mNz = 0.0f;       // 0x144ec8's normals
        }
    for (int k = 0; k + 2 < kVerts; k++) {                  // the strip A0 B0 A1 B1 ... as a list, alternate winding
        const int a = k & 1 ? k + 1 : k, b = k & 1 ? k : k + 1;
        f.idx[3 * k] = (unsigned short)a, f.idx[3 * k + 1] = (unsigned short)b;
        f.idx[3 * k + 2] = (unsigned short)(k + 2);
    }
    for (int i = 0; i < kVerts; i++)
        memcpy(&f.col[4 * i], f.rgba, 4);
    f.first[0] = 0, f.first[1] = 1;
    f.mesh.mNumMeshes = 1;
    f.mesh.mFirstContext = f.first;
    f.mesh.mContexts = &f.ctx;
    f.mesh.mNumContexts = 1;
    f.mesh.mVertices = f.v;
    f.mesh.mNumVertices = kVerts;
    f.mesh.mIndices = f.idx;
    f.mesh.mNumIndices = kIndices;
    f.mesh.mBadBatches = 0;
}

}  // namespace

/**
 * Reads world @p world's screens member from the big at overlay path @p path (from PcTracksSoundsLoad). A world
 * without one has no flags or screens; a malformed one stops the game (HostFatal).
 */
extern "C" void PcTracksScreensLoad(const char* world, const char* path)
{
    PcTracksScreensClear();
    char want[48];
    unsigned int off = 0, len = 0;
    snprintf(want, sizeof want, "data/worlds/%s.scn", world);
    if (!PcTracksBigMember(path, want, &off, &len))
        return;
    unsigned char* b = len >= kHeader && len <= kMaxMember ? (unsigned char*)malloc(len) : 0;
    if (!b || PlatOverlayReadPath(path, off, b, len, 0) != (long)len || memcmp(b, "PCTV", 4) != 0 || Le32(b + 4) != 1)
        HostFatal("tracks", "%s: %s is not a version-1 screens member: recompile the track (tools/tracks/compile.py)",
                  world, want);
    sSc.member = b;
    sSc.nFlags = (int)Le32(b + 8), sSc.nScreens = (int)Le32(b + 12), sSc.nFrames = (int)Le32(b + 16);
    sSc.period = (int)Le32(b + 20), sSc.loop = (int)Le32(b + 24);
    const unsigned long need = kHeader + kFlagBytes * (unsigned long)sSc.nFlags + 4ul * (unsigned long)sSc.nScreens +
                               2ul * kVideoW * kVideoH * (unsigned long)sSc.nFrames;
    if (sSc.nFlags < 0 || sSc.nScreens < 0 || sSc.nFrames < 0 || need != len ||
        (sSc.nScreens && (sSc.nFrames < 1 || sSc.period < 1)))
        HostFatal("tracks", "%s: %s: bad counts", world, want);
    sSc.flag = (Flag*)malloc(sizeof(Flag) * (unsigned long)(sSc.nFlags + 1));
    sSc.screen = (Screen*)malloc(sizeof(Screen) * (unsigned long)(sSc.nScreens + 1));
    sSc.texels = sSc.nScreens ? (unsigned char*)malloc(4ul * kVideoW * kVideoH) : 0;
    if (!sSc.flag || !sSc.screen || (sSc.nScreens && !sSc.texels))
        HostFatal("tracks", "screens: out of memory");
    memset(sSc.flag, 0, sizeof(Flag) * (unsigned long)(sSc.nFlags + 1));
    memset(sSc.screen, 0, sizeof(Screen) * (unsigned long)(sSc.nScreens + 1));
    const unsigned char* p = b + kHeader;
    for (int i = 0; i < sSc.nFlags; i++, p += kFlagBytes) {
        Flag& f = sSc.flag[i];
        f.handle = Le32(p), f.end = (int)Le32(p + 4), f.life0 = (int)Le32(p + 8), f.rnd = (int)Le32(p + 12);
        f.rate0 = LeF(p + 16), f.amp0 = LeF(p + 20), f.drawX = LeF(p + 24);
        memcpy(f.rgba, p + 28, 4);
        const unsigned char* q = p + 32;
        for (int k = 0; k < 16; k++, q += 4)
            f.m[k] = LeF(q);
        for (int r = 0; r < 2; r++)
            for (int k = 0; k < kGrid; k++)
                for (int c = 0; c < 3; c++, q += 4)
                    f.rows[r][k][c] = LeF(q);
        for (int r = 0; r < 2; r++)
            for (int k = 0; k < kGrid; k++)
                for (int c = 0; c < 2; c++, q += 4)
                    f.uvs[r][k][c] = LeF(q);
        if ((i && f.handle <= sSc.flag[i - 1].handle) || !(f.drawX > 0.0f) || f.life0 < 0)
            HostFatal("tracks", "%s: %s: flag %d", world, want, i);
        MakeMesh(f);
    }
    for (int i = 0; i < sSc.nScreens; i++, p += 4)
        sSc.screen[i].handle = Le32(p);
    sSc.frames = p;
    sSc.tex = -1, sSc.shownFrame = -1;
    sSc.rng = 0x5C2E3D4Bu;                  // a fixed seed: the same phases on every run (frames, logs)
    sSc.loaded = 1;
    HostLog("tracks", "%s: screens: %d flags, %d screens, %d video frames (one every %d frames%s)", world, sSc.nFlags,
            sSc.nScreens, sSc.nFrames, sSc.period, sSc.loop ? ", looping" : "");
}

/** Forgets the flags and screens (a world picked or left): the video texture, the member. */
extern "C" void PcTracksScreensClear(void)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (sSc.tex >= 0 && gfx)
        gfx->RemoveTexture(sSc.tex);
    if (sSc.loaded && sSc.presented)
        HostLog("tracks", "screens: %d presented ticks, %d flag draws, %d screen draws this visit", sSc.presented,
                sSc.drawnFlags, sSc.drawnScreens);
    free(sSc.member);
    free(sSc.flag);
    free(sSc.screen);
    free(sSc.texels);
    memset(&sSc, 0, sizeof sSc);
    sSc.tex = -1;
}

/**
 * From PcTracksSoundsTick (hook tick_end), outside a rollback's re-simulation: each flag whose instance is in the
 * world steps (its node made when the instance came in, gone when it left); the video runs while a screen is in the
 * world, the next frame every `period` ticks, looping (closed when none is: it starts again from frame 0).
 */
extern "C" void PcTracksScreensTick(struct cGame* game)
{
    (void)game;
    if (!sSc.loaded || PcRollbackResimulating())
        return;
    sSc.presented++;
    for (int i = 0; i < sSc.nFlags; i++) {
        Flag& f = sSc.flag[i];
        if (!Instance(f.handle))
            f.on = 0;
        else if (!f.on)
            Start(f);
        else if (!f.dead)
            Step(f);
    }
    int any = 0;
    for (int i = 0; i < sSc.nScreens && !any; i++)
        any = Instance(sSc.screen[i].handle) != 0;
    if (!any) {
        sSc.open = 0;
        return;
    }
    if (!sSc.open) {
        sSc.open = 1, sSc.clock = 0, sSc.frame = 0;
    } else if (++sSc.clock >= sSc.period) {
        sSc.clock = 0;
        if (++sSc.frame >= sSc.nFrames)
            sSc.frame = sSc.loop ? 0 : sSc.nFrames - 1;
    }
    ShowFrame(sSc.frame);
    if (Log() && sSc.presented % 600 == 0)
        HostLog("tracks", "screens: tick %d: video frame %d, %d flag draws, %d screen draws", sSc.presented, sSc.frame,
                sSc.drawnFlags, sSc.drawnScreens);
}

/**
 * The renderer's RenderModel (host/gfx/pcgraphicsman.cpp), the instance's mesh @p mesh, draw matrix @p object and
 * colours @p rgba just chosen: a flag instance whose node runs is drawn as its grid (the model's first context: its
 * material) with Tricky's draw matrix and colour. @return the grid's mesh (and @p object, @p rgba changed), or null.
 */
extern "C" const struct sGfxModelMesh* PcTracksFlagMesh(const struct tInstanceRecord* inst,
                                                         const struct sGfxModelMesh* mesh, t4Matrix* object,
                                                         const unsigned char** rgba)
{
    if (!sSc.loaded || !sSc.nFlags || !inst || !mesh || mesh->mNumMeshes != 1 || mesh->mFirstContext[1] < 1)
        return 0;
    Flag* f = FindFlag(inst->m_RID);
    if (!f || !f->on || f->dead)
        return 0;
    f->ctx = mesh->mContexts[mesh->mFirstContext[0]];
    f->ctx.mFirstVertex = 0, f->ctx.mNumVertices = kVerts, f->ctx.mFirstIndex = 0, f->ctx.mNumIndices = kIndices;
    f->mesh.mSource = mesh->mSource;
    f->mesh.mId = mesh->mId;
    memcpy(object, f->m, sizeof f->m);
    *rgba = f->col;
    sSc.drawnFlags++;
    return &f->mesh;
}

/**
 * The renderer's RenderModel: a screen instance is drawn with its copy of its material block (the video's texture in
 * every material) while the video runs; anything else with @p material.
 */
extern "C" const struct tMaterialBlockRecord* PcTracksMovieMaterial(const struct tInstanceRecord* inst,
                                                                    const struct tMaterialBlockRecord* material)
{
    if (!sSc.loaded || !sSc.nScreens || !inst || !sSc.open || sSc.tex < 0)
        return material;
    Screen* s = FindScreen(inst->m_RID);
    if (!s || material != inst->m_MaterialBlock)
        return material;
    Bind(*s, inst);
    if (!s->valid)
        return material;
    sSc.drawnScreens++;
    return (const tMaterialBlockRecord*)&s->block;
}
