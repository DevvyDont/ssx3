// pc/fov.cpp: the race camera's field of view (round O2; notes/port/OPTIONS.md "Display"). Host build only.
//
// The setting fov: degrees added to the horizontal field of view the game's camera asks for (-10 to 30; 0: the PS2's
// view). The host's projection (cNullGraphicsMan::setPerspectiveProjection, the game's SetViewportPerspective) scales
// a race view's x and y by PcFovScale, so the picture keeps its shape and the view widens on both axes; the game's
// visibility culling follows, as it does for Hor+ (RENDERER3D.md S8: the octree query, ClipBoundBox and the rider
// clip all come from the host's matrices). The front end's 3D keeps the PS2's view. A pc/ feature that changes the
// game's camera: `classic = 1` gives the PS2's (PcSettingOr). Read again whenever the settings change.
#define HOST 1
#include "classic.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

#include <math.h>
#include <stdlib.h>

namespace {

const float kPi = 3.14159265f;
const float kMinDegrees = -10.0f, kMaxDegrees = 30.0f;

/** The setting fov in degrees (0 with classic = 1), clamped; read again when the settings change. */
float Degrees()
{
    static float sDegrees;
    static unsigned int sGen = ~0u;
    if (sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        float d = (float)atof(PcSettingOr("fov", "0"));
        d = d < kMinDegrees ? kMinDegrees : (d > kMaxDegrees ? kMaxDegrees : d);
        if (d != sDegrees)
            HostLog("pc", "fov: %+.0f degrees on the race camera's view%s", d, d == 0.0f ? " (the PS2's)" : "");
        sDegrees = d;
    }
    return sDegrees;
}

} // namespace

/**
 * The factor on a race view's projection scale for the fov setting: tan(@p halfFov) / tan(@p halfFov + fov / 2), so
 * the horizontal field of view grows by fov degrees (the vertical one by the same factor). 1 at fov = 0.
 *
 * @param halfFov  the game's half horizontal field of view, radians (SetViewportPerspective's fov)
 */
extern "C" float PcFovScale(float halfFov)
{
    float d = Degrees();
    if (d == 0.0f || halfFov <= 0.0f)
        return 1.0f;
    float wide = halfFov + d * 0.5f * kPi / 180.0f;
    wide = wide < 0.05f ? 0.05f : (wide > 1.45f ? 1.45f : wide);
    static int sLogged;
    if (!sLogged++)
        HostLog("pc", "fov: the race camera's half angle %.1f degrees -> %.1f", halfFov * 180.0f / kPi,
                wide * 180.0f / kPi);
    return tanf(halfFov) / tanf(wide);
}
