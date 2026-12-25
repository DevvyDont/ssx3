// pc/tracks/sky.cpp: an imported track's sky clear colour (track import round R4; docs/tracks/COMPILER.md 14,
// TRICKY.md 15) and its draw distance (round T7N; docs/tracks/OG.md 20.9, COMPILER.md 45). Host build only.
//
// SSX 3's game frames clear to black (the load screens, cGame::loseFocus and a scripted scene's frame,
// cGame::renderVideo, set it; nothing sets another colour in the game). SSX Tricky's sky models are open bands (+19.7
// degrees at the top on 9 worlds): Tricky clears its frame to a colour of each world's own (SLUS_203.26's world table,
// set when its game module gains focus), and above the band the player sees that colour. A compiled world may carry
// it in its sky member, data/worlds/<world>.sky (tools/tracks/compile.py sky_member):
//  - read once, when the dev selector picks the world (PcTracksSkyLoad, beside the behaviour member);
//  - hook track_clear_colour (cGame::render and cGame::renderVideo, just before DrawFrame): while a track holds
//    location 22, each world frame clears to the member's colour. The host's DrawFrame reads the colour then (x 255,
//    alpha 0x80, as the PS2's clear); the load screens and cGame::loseFocus set black again, as Tricky's module does on
//    leaving.
// SSX (2000) sets its camera's far plane each frame from the course's record (SLUS_200.95 0x1bf350, the table filled by
// 0x21be10): 400 m on Pipe Dream, Untracked and Warm Up, never under 300 m in a race. It culls the world by that plane
// alone (cells, sub-cells and patches by the view frustum), with no fog and no fade. SSX 3 caps the camera's far at the
// world painter's draw distance (300 m by default: location 22 has no painter data) and the view manager's MaxFar
// (300 m, 200 m for two players), and its patch manager drops a view's patches past 900 / 220 / 50 / 75 per LOD list
// (cPS2BezierMan::AddPatch); SSX (2000) files every visible patch, any LOD, in one pool of 2048 records a view
// (0x1d6918, 0x1d5d98). The member's version 2 carries the course's draw distance and the pool:
//  - hook track_draw_distance (cCamera::updateCamMat, at its end): while a track holds location 22, the camera's far
//    is the track's draw distance in place of SSX 3's 300 m defaults (an algorithm's own far is kept);
//  - PcTracksPatchPool (host/gfx/nullfactories.cpp, cNullBezierMan::AddPatch): while a track holds location 22, a view
//    queues patches up to the pool, whatever their lists, in place of the lists' caps.
// Render only: no game state changes, so lockstep, prediction and re-simulation are unaffected (the camera's far
// reaches the projection, the frustum lists and the stream focus; an imported world is resident whole). Retail
// locations and the classic route: no track holds location 22, the frame stays black and the far SSX 3's.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "render/ps2graphicsman.h"
#include "render/playerlights.h"
#pragma clang diagnostic pop

#include "../../host/plat/hostlog.h"
#include "../../host/plat/overlay.h"
#include "pc_hook.h"
#include "tracks.h"

namespace {

enum {
    kSkyVersion = 2,        ///< the newest member this reader takes
    kSkySize1 = 16,         ///< version 1: magic, version, flags, r, g, b, 0
    kSkySize2 = 24,         ///< version 2: + f32 the draw distance (cm), u32 the patch pool
    kSkyClear = 1,          ///< flags: the frame clears to the colour
    kSkyFar = 2,            ///< flags (version 2): the camera's far plane is the draw distance
    kSkyPool = 4            ///< flags (version 2): a view draws up to the pool's patches, any LOD
};

/** The picked world's sky member: its clear colour (0-255) and its draw distance (cm), each when it sets one. */
struct SkyState {
    int clear;
    unsigned char rgb[3];
    float far;              ///< the draw distance, cm; 0: SSX 3's (the painter's and MaxFar)
    int pool;               ///< the patches a view draws at most, any LOD; 0: SSX 3's lists' caps
};
SkyState sSky;

float LeF32(const unsigned char* p)
{
    unsigned int w = (unsigned int)p[3] << 24 | (unsigned int)p[2] << 16 | (unsigned int)p[1] << 8 | p[0];
    float f;
    memcpy(&f, &w, sizeof f);
    return f;
}

unsigned int Be32(const unsigned char* p)
{
    return (unsigned int)p[0] << 24 | (unsigned int)p[1] << 16 | (unsigned int)p[2] << 8 | p[3];
}

unsigned int Le32(const unsigned char* p)
{
    return (unsigned int)p[3] << 24 | (unsigned int)p[2] << 16 | (unsigned int)p[1] << 8 | p[0];
}

/**
 * Finds member @p want (an exact, lower-case name, as the compiler writes it) in the BIGF big @p path through the
 * overlay: its offset and size. The same walk as race.cpp's FindMember (file-local there). @return 1 when found
 */
int FindSkyMember(const char* path, const char* want, unsigned int* off, unsigned int* len)
{
    static unsigned char dir[0x800];
    unsigned int size = 0;
    if (PlatOverlayReadPath(path, 0, dir, 16, &size) != 16 || memcmp(dir, "BIGF", 4) != 0)
        return 0;
    unsigned int count = Be32(dir + 8), hsize = Be32(dir + 12);
    if (hsize < 16 || hsize > sizeof dir || PlatOverlayReadPath(path, 0, dir, hsize, 0) != (long)hsize)
        return 0;
    for (unsigned int i = 0, o = 16; i < count && o + 8 < hsize; i++) {
        unsigned int at = o + 8, end = at;
        while (end < hsize && dir[end])
            end++;
        if (end >= hsize)
            return 0;
        if (strcmp((const char*)dir + at, want) == 0) {
            *off = Be32(dir + o);
            *len = Be32(dir + o + 4);
            return *off <= size && *len <= size - *off;
        }
        o = end + 1;
    }
    return 0;
}

} // namespace

/**
 * Reads world @p world's sky member from the big at overlay path @p path (PcTracksDevGameStart, once the world is
 * picked). A world without one keeps SSX 3's black; a malformed one stops the game (HostFatal), as the behaviour
 * member does. Layout (little-endian; COMPILER.md 14, 45): "PCTS", u32 version 1 or 2, u32 flags (1: the clear colour,
 * 2: the draw distance, 4: the patch pool), u8 r, g, b, 0; version 2: f32 the draw distance (cm, over 0 with flag 2),
 * u32 the patch pool (1 to 65,535 with flag 4).
 * @param world  the engine name (the compiler's lower-case member names: data/worlds/<world>.sky)
 * @param path   the world big's overlay path
 */
extern "C" void PcTracksSkyLoad(const char* world, const char* path)
{
    char want[48];
    unsigned char buf[kSkySize2];
    unsigned int off = 0, len = 0;
    memset(&sSky, 0, sizeof sSky);
    PcTracksSunLoad(world);             // round SUN: the course's sun setting (pc/tracks/sun.cpp)
    snprintf(want, sizeof want, "data/worlds/%s.sky", world);
    for (char* c = want; *c; c++)
        *c = *c >= 'A' && *c <= 'Z' ? (char)(*c + 32) : *c;
    if (!FindSkyMember(path, want, &off, &len)) {
        HostLog("tracks", "%s: no sky member (the frame clears to black)", world);
        return;
    }
    unsigned int ver = len >= 8 && PlatOverlayReadPath(path, off, buf, 8, 0) == 8 ? Le32(buf + 4) : 0;
    unsigned int want_len = ver == 1 ? kSkySize1 : ver == 2 ? kSkySize2 : 0;
    if (!want_len || len != want_len || PlatOverlayReadPath(path, off, buf, len, 0) != (long)len ||
        memcmp(buf, "PCTS", 4) != 0)
        HostFatal("tracks", "%s: %s is not a version-1 to -%d sky member: recompile the track "
                  "(tools/tracks/compile.py)", world, want, kSkyVersion);
    unsigned int flags = Le32(buf + 8);
    sSky.clear = (flags & kSkyClear) != 0;
    memcpy(sSky.rgb, buf + 12, 3);
    if (ver >= 2 && (flags & kSkyFar)) {
        float far = LeF32(buf + 16);
        if (!(far > 0.0f && far < 1e7f))
            HostFatal("tracks", "%s: %s's draw distance %g is out of range: recompile the track", world, want,
                      (double)far);
        sSky.far = far;
    }
    if (ver >= 2 && (flags & kSkyPool)) {
        unsigned int pool = Le32(buf + 20);
        if (pool < 1 || pool > 65535)
            HostFatal("tracks", "%s: %s's patch pool %u is out of range: recompile the track", world, want, pool);
        sSky.pool = (int)pool;
    }
    if (sSky.clear)
        HostLog("tracks", "%s: the frame clears to %u, %u, %u (the source game's sky colour)", world, sSky.rgb[0],
                sSky.rgb[1], sSky.rgb[2]);
    if (sSky.far > 0.0f)
        HostLog("tracks", "%s: the camera's far plane is %.0f cm (the source game's draw distance)", world,
                (double)sSky.far);
    if (sSky.pool > 0)
        HostLog("tracks", "%s: a view draws up to %d patches, any LOD (the source game's world pass)", world,
                sSky.pool);
}

/**
 * The patch pool cNullBezierMan::AddPatch queues a view's patches against (host/gfx/nullfactories.cpp): the picked
 * world's, while a track holds location 22. @return the pool, or 0 for SSX 3's per-list caps
 */
extern "C" int PcTracksPatchPool(void)
{
    return sSky.pool > 0 && PcTracksActive() ? sSky.pool : 0;
}

/**
 * Hook track_clear_colour (cGame::render and cGame::renderVideo, just before DrawFrame): while a track holds location
 * 22 and its sky member sets a clear colour, the frame clears to that colour.
 * @param game  the game (unused: the colour is the picked world's)
 */
extern "C" void PcHook_track_clear_colour(struct cGame* game)
{
    (void)game;
    if (!sSky.clear || !PcTracksActive())
        return;
    tRGB c;
    c.R = (float)sSky.rgb[0] / 255.0f;
    c.G = (float)sSky.rgb[1] / 255.0f;
    c.B = (float)sSky.rgb[2] / 255.0f;
    GrMan->SetScreenClearColour(c);
}

/**
 * Hook track_draw_distance (cCamera::updateCamMat, at its end): while a track holds location 22 and its sky member
 * sets a draw distance, the camera's far plane is recomputed: the algorithms' far blended by weight as updateCamMat
 * blends it, where an algorithm still at its constructor's far (kAlgorithmFar) counts as the track's draw distance,
 * then floored at MinNear. That stands in for SSX 3's three 300 m caps, the algorithms' default far, the world
 * painter's draw distance (location 22 has no painter data: tWPInGameData_Camera's default) and the view manager's
 * MaxFar (200 m with two players): SSX (2000)'s camera takes the course's far alone (SLUS_200.95 0x1bf350). A camera
 * whose algorithm sets its own far (a script camera's header) keeps it.
 * @param camera  the game camera whose View / Near / Far updateCamMat just set
 */
extern "C" void PcHook_track_draw_distance(struct cCamera* camera)
{
    const float kAlgorithmFar = 30000.0f;   // cCameraAlgorithm's constructor (include/camera/cameraalgorithms.h)
    if (!(sSky.far > 0.0f) || !camera || !camera->Controller || !camera->Controller->AlgorithmList ||
        !PcTracksActive())
        return;
    float far = 0.0f, total = 0.0f;
    for (cCameraAlgoListNode* n = camera->Controller->AlgorithmList->Head; n; n = n->Next) {
        if (n->Weight != 0.0f) {
            total += n->Weight;
            float w = n->Weight / total;
            float a = n->Algorithm->Far == kAlgorithmFar ? sSky.far : n->Algorithm->Far;
            far = w * a + (1.0f - w) * far;
        }
    }
    if (total == 0.0f)
        return;
    camera->Far = far < camera->MinNear ? camera->MinNear : far;
}
