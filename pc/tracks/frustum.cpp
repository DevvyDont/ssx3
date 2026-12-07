// pc/tracks/frustum.cpp: an imported track's frustum lists, filed by the PS2's guard band (round T7B;
// notes/tracks/OG.md 13.1). Host build only.
//
// FrustumIntersector (src/main/ssxapp.cpp) files each visible patch, instance and fog volume of a crossing octree cell
// by VU0 0xDB8's test (notes/port/VU0_MICRO.md): inside the view (0, 3) or across the guard band (4), a band about
// three view widths wide (the GS's 2048-pixel window). The lists are fixed arrays with no bounds check, sized for the
// PS2's split: patches 2048 inside / 512 crossing, instances 2048 / 1024, fog volumes 128 / 64. The host clips in
// hardware and stands the view frustum in for the band, so there "crossing" is every box across a screen edge.
// SSX 3's open courses stay under 512 that way; SSX (2000)'s Pipe Dream is a closed tube (patches up to 200 m above
// the floor, 300 m wide): looking down it, 553 patches straddle the screen's edges, the crossing list runs into
// lastpatch and numfogvolumesinside, and the fog pass reads patch records as fog volumes (a SIGSEGV at race tick
// ~1,465). By the PS2's band the crossing list peaks at 133 there.
//  - Hook track_guard_band (the constructor's host block): while an imported track holds location 22, the band
//    matrix becomes the PS2's: the view's net matrix with its clip x and y columns scaled by w / gw and h / gh, the
//    viewport window over the band (cPS2GraphicsMan's mGuardView; host/gfx/nullgraphicsman.cpp
//    setPerspectiveProjection, which keeps the same product as mGuardBandMatrix). SSX 3's own tracks keep the
//    host's stand-in.
// Which list a box lands in changes nothing drawn on the host (the patch clip flag is unused, RenderModel drops the
// band retest: notes/port/RENDERER3D.md 7.9): only the lists' sizes are protected.
#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "render/2drender.h"
#include "render/ps2graphicsman.h"
#pragma clang diagnostic pop

#include "tracks.h"

/**
 * Hook track_guard_band (FrustumIntersector's constructor, host block): the PS2's guard band in place of the view
 * while an imported track holds location 22.
 * @param m  the band matrix (16 floats, row vectors: world -> clip), the view's net matrix on entry
 */
extern "C" void PcHook_track_guard_band(float* m)
{
    if (!PcTracksActive() || !GrMan)
        return;
    tRect win = GrMan->GetViewportWindow();
    const float sw = 640.0f, sh = 448.0f;  // cNullGraphicsMan::kScreenWidth / kScreenHeight, the PS2's frame
    float cx = (win.W * 0.5f - sw * 0.5f) + win.X;
    float cy = (win.H * 0.5f - sh * 0.5f) + win.Y;
    float gw = 2048.0f - 2.0f * __builtin_fabsf(cx);
    float gh = 2048.0f - 2.0f * __builtin_fabsf(cy);
    if (!(win.W > 0.0f && win.H > 0.0f && gw > 0.0f && gh > 0.0f))
        return;
    float kx = win.W / gw, ky = win.H / gh;
    for (int r = 0; r < 4; r++) {
        m[4 * r + 0] *= kx;
        m[4 * r + 1] *= ky;
    }
}
