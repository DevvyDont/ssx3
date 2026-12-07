// pc/tracks/snowfall.cpp: SSX (2000)'s snowfall on an imported track (round T7P; notes/tracks/OG.md 22,
// COMPILER.md 44). Host build only.
//
// SSX 2000's SnowFallMan (SLUS_200.95, read only; described, not transcribed) fills a lattice of 350 cm cells around
// the camera, 4 cells each way, with flakes at random places in each cell: trunc(d x 350^3 / 1e6) of them, d the
// course's density (0.05 + 0.15 r, drawn per world load), each a sprite of the whole `str2` image with a half size of
// a..b world cm (5 + r .. 7 - r), grey (128) at alpha 0.1875, added to the frame; the lattice falls 300 cm/s.
// A cell draws one of 8 flake sets, so the pattern repeats every 2 cells.
//
// The port draws it through SSX 3's snow box (chain 5's program 0x0, RenderSnowBoxFlakes): 8 boxes (OG's 8 sets),
// each the lattice's whole cube (9 cells a side) centred on the camera, each with the cube's flakes / 8 at its own
// seeds and one size of a..b (the 8 sizes spread over the range: OG's per-flake size). A flake keeps its world place
// (the boxes' offset is the fall minus the camera, modulo the cube), as SSX 3's own snow does, so round F2's pacer
// draws the boxes at each picture's camera at an uncapped frame rate.
// Presentation only: host memory, the presented ticks' count, nothing read back. Not ported (OG.md 22): OG's choice
// of when it snows (a 25% draw per load, under 3 riders: the port snows on every visit, SSX3_TRACK_SNOW=0 turns it
// off), the per-load density draw (the port takes the range's middle), the camera rider's covered fade and the
// fade from 6 to 7 cells away.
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
#include "visualfx/snowbox.h"
#pragma clang diagnostic pop
#include "../../host/plat/hostlog.h"
#include "snowfall.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's
extern sDrawState sDrawState_s_defaultDrawState_t7p[] __asm__("sDrawState_s_defaultDrawState");

namespace {

const int kSets = 8;                    ///< OG's flake sets (a cell's x, y, z parity)

struct Snow {
    int on;
    int image, layer;                   ///< the member's image, the host's GS alpha mode
    float cell, fall, alpha, size[2];
    int cells, perCell;
    unsigned char colour[3];
    int flakes[kSets], seed[kSets][3];
    double fallZ;                       ///< the lattice's fall so far, modulo the cube (cm)
};
Snow sSnow;

unsigned int Le32(const unsigned char* p) { return p[0] | p[1] << 8 | p[2] << 16 | (unsigned int)p[3] << 24; }
float LeF(const unsigned char* p)
{
    unsigned int u = Le32(p);
    float f;
    memcpy(&f, &u, 4);
    return f;
}

/** @p x - floor(@p x) for the offsets (no libm: the host links none here). */
float Frac(float x)
{
    float f = (float)(long long)x;
    if (f > x)
        f -= 1.0f;
    return x - f;
}

}  // namespace

extern "C" void PcTracksSnowfallLoad(const char* world, const unsigned char* b)
{
    memset(&sSnow, 0, sizeof sSnow);
    sSnow.image = -1;
    if (!b)
        return;
    const char* e = getenv("SSX3_TRACK_SNOW");
    if (e && *e == '0') {
        HostLog("tracks", "%s: snowfall: off (SSX3_TRACK_SNOW=0)", world);
        return;
    }
    // SNOW: image, mode, chance, density[2], per_cm3, cell, cells, fade[2], fall, size_a[2], size_b[2], alpha,
    // colour[4], rider count
    const float chance = LeF(b + 8), d = LeF(b + 12) + LeF(b + 16) * 0.5f, perCm3 = LeF(b + 20);
    sSnow.cell = LeF(b + 24), sSnow.cells = (int)Le32(b + 28), sSnow.fall = LeF(b + 40);
    sSnow.size[0] = LeF(b + 44) + LeF(b + 48) * 0.5f, sSnow.size[1] = LeF(b + 52) + LeF(b + 56) * 0.5f;
    sSnow.alpha = LeF(b + 60);
    memcpy(sSnow.colour, b + 64, 3);
    if (!(chance > 0.0f) || !(sSnow.cell > 0.0f) || sSnow.cells < 1 || sSnow.cells > 16)
        return;
    sSnow.perCell = (int)(d * sSnow.cell * sSnow.cell * sSnow.cell * perCm3);    // 0x1c1fd8: trunc
    const int side = 2 * sSnow.cells + 1, total = sSnow.perCell * side * side * side;
    unsigned int x = 0x9E3779B9u;       // fixed seeds: the same flakes on every visit (frames, logs)
    for (int j = 0; j < kSets; j++) {
        sSnow.flakes[j] = total * (j + 1) / kSets - total * j / kSets;
        for (int k = 0; k < 3; k++) {
            x ^= x << 13, x ^= x >> 17, x ^= x << 5;
            sSnow.seed[j][k] = (int)(x & 0x7FFFFFu);
        }
    }
    sSnow.image = (int)Le32(b), sSnow.layer = (int)Le32(b + 4);
    sSnow.on = total > 0;
    HostLog("tracks", "%s: snowfall: %d flakes a %.0f cm cell, %d flakes in %d boxes of %.0f cm, sizes %.2f..%.2f cm",
            world, sSnow.perCell, (double)sSnow.cell, total, kSets, (double)(sSnow.cell * (float)side),
            (double)sSnow.size[0], (double)sSnow.size[1]);
}

extern "C" int PcTracksSnowfallImage(void)
{
    return sSnow.on ? sSnow.image : -1;
}

extern "C" void PcTracksSnowfallTick(void)
{
    if (!sSnow.on)
        return;
    const double cube = (double)sSnow.cell * (2 * sSnow.cells + 1);
    sSnow.fallZ += (double)sSnow.fall / 60.0;       // 0x1c20d0: the velocity x 1/60 a frame
    while (sSnow.fallZ < 0.0)
        sSnow.fallZ += cube;
    while (sSnow.fallZ >= cube)
        sSnow.fallZ -= cube;
}

extern "C" void PcTracksSnowfallRender(struct cGame* game, int tex)
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    cGameViewMan* views = game ? game->ViewMan : 0;
    if (!sSnow.on || !gfx || !views || tex < 0)
        return;
    const int k = (int)views->m_uiCurrentView;
    if (k < 0 || k > 1 || !views->PlayerCamera[k])
        return;
    const t4Vector eye = views->PlayerCamera[k]->Pose.P;
    // the draw state as cSnowFall::render's, with the member's blend and image
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    gfx->m_pCurrentDrawState++;
    sDrawState* ds = gfx->m_pCurrentDrawState;
    *ds = sDrawState_s_defaultDrawState_t7p[0];
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & ~0x400000) | 0x400000;
    ds->m_bitGroups[2] = ((int)ds->m_bitGroups[2] & ~0x3E0) | (7 << 5);
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & ~0x7C) | ((sSnow.layer << 2) & 0x7C);
    ds->m_bitGroups[1] = ((int)ds->m_bitGroups[1] & ~0x3) | 2;
    ds->m_bitGroups[2] = (int)ds->m_bitGroups[2] & ~0x1FFFFC00;
    *ds->m_textureState.m_texid = tex;
    // box -> view: the view's turn (its rows with the eye at the origin) times the cube's scale
    const float scale = sSnow.cell * (float)(2 * sSnow.cells + 1);
    const t4Matrix* view = gfx->GetView();
    t4Matrix box;
    for (int r = 0; r < 3; r++) {
        box.row[r].x = view->row[r].x * scale, box.row[r].y = view->row[r].y * scale;
        box.row[r].z = view->row[r].z * scale, box.row[r].w = 0.0f;
    }
    box.row[3].x = 0.0f, box.row[3].y = 0.0f, box.row[3].z = 0.0f, box.row[3].w = 1.0f;
    // a flake's world place is eye + scale (r + offset), r its stream: offset = (fall - eye) / scale, in
    // [min - 2, min - 1) so that the renderer's one wrap brings r + offset into [min, min + 1)
    const float lo = -0.5f;
    const float o[3] = {lo - 2.0f + Frac(-eye.x / scale), lo - 2.0f + Frac(-eye.y / scale),
                        lo - 2.0f + Frac((float)sSnow.fallZ / scale - eye.z / scale)};
    for (int j = 0; j < kSets; j++) {
        tSnowBoxData info;
        memset(&info, 0, sizeof info);
        info.mSnowBoxToWorldMatrix = box;
        info.mParticleOffset.x = o[0], info.mParticleOffset.y = o[1], info.mParticleOffset.z = o[2];
        info.mParticleOffset.w = 0.0f;
        t4Vector colour;
        colour.x = sSnow.colour[0], colour.y = sSnow.colour[1], colour.z = sSnow.colour[2];
        colour.w = sSnow.alpha * 128.0f;
        *(t4Vector*)&info.mColour = colour;     // R, G, B, A x 128 (cSnowBox::render's quadword)
        info.mNumFlakes = sSnow.flakes[j];
        info.mRandSeed = sSnow.seed[j][0], info.mRandSeed2 = sSnow.seed[j][1], info.mRandSeed3 = sSnow.seed[j][2];
        info.mMinX = lo, info.mMinY = lo, info.mMinZ = lo;
        info.mMaxX = lo + 1.0f, info.mMaxY = lo + 1.0f, info.mMaxZ = lo + 1.0f;
        info.mFlakeSize = sSnow.size[0] + (sSnow.size[1] - sSnow.size[0]) * ((float)j + 0.5f) / (float)kSets;
        info.mBoxScale = scale;
        gfx->RenderSnowBoxFlakes(info);
    }
    gfx->m_pCurrentDrawState--;
}
