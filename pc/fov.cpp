// pc/fov.cpp: the riding camera's field of view (round O2; round W1: riding only; round F2: the real angle;
// notes/port/OPTIONS.md "Display"). Host build only.
//
// The riding camera is the chase camera's DEFAULT_3 algorithm (the PS2's only choice: cChaseCameraController::
// processInput asks for type 61 every frame). Its view is constant: updateFOVWithSpeed with no speed or boost terms
// and the base 0.9599078 * pi/4, a half angle of 43.2 degrees across the 4:3 picture (kPs2HalfFov): 86.4 degrees
// horizontal, 70.3 vertical. Hor+ keeps the vertical angle on a wider picture (103 degrees horizontal at 16:9).
//
// Round F2: the setting fov_vertical is the vertical angle in degrees (36 to 101; empty: the PS2's), shown in Graphics
// Options as the horizontal angle at the picture's shape, so a window resize keeps the view. Older files' fov (degrees
// added to the 4:3 horizontal angle, -10 to 30) counts while fov_vertical is empty; Graphics Options writes
// fov_vertical and fov = 0 (host/plat/gfxsettings.c). The setting acts as W1's offset: the 4:3 horizontal angle it
// gives less the PS2's, added to every riding camera's view (the look-back and volume cameras keep their own
// relation to the main one).
//
// The host's projection (cNullGraphicsMan::SetViewportPerspective, the game's SetViewportPerspective) scales
// the view's x and y by PcFovScale, so the picture keeps its shape and the view widens on both axes; the game's
// visibility culling follows, as it does for Hor+ (RENDERER3D.md S8: the octree query, ClipBoundBox and the rider
// clip all come from the host's matrices). Round W1 (the user: "FOV should only affect gameplay, not cutscenes"): it
// applies only while the player rides, decided at each projection from the game's own camera state (RidingWeight):
// not in the NIS (script cameras), replays, the post-race cameras of the results, or the front end. A pc/ feature
// that changes the game's camera: `classic = 1` gives the PS2's (PcSettingOr). Read again whenever the settings change.
#define SKIP_ASM 1
#define HOST 1
#include "classic.h"

#include "../host/plat/hostlog.h"
#include "../host/plat/settings.h"

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/ssxapp.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/race/racecontroller.h"
#include "replay/replay.h"
#pragma clang diagnostic pop

#include <math.h>
#include <stdlib.h>

extern "C" float PcFovHorizontal(float vertical, float aspect);

namespace {

const float kPi = 3.14159265f;
const float kDegrees = 180.0f / kPi;
/** The default chase camera's half horizontal angle on the 4:3 picture, radians: cDEFAULT_3ChaseAlgorithm::update's
 *  updateFOVWithSpeed base 0.9599078 * pi/4 (cLookAtChaseAlgorithm::updateFOVWithSpeed). */
const float kPs2HalfFov = 0.9599078297615051f * 0.7853981852531433f;
/** The older fov offset's range (4:3 horizontal degrees) and fov_vertical's (vertical degrees: 60 to 130 horizontal at
 *  16:9; 101 holds the old +30). */
const float kMinOffset = -10.0f, kMaxOffset = 30.0f;
const float kMinVertical = 36.0f, kMaxVertical = 101.0f;

float Clamp(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/** The vertical angle (degrees) of a 4:3 picture whose horizontal angle is @p horizontal43 degrees. */
float VerticalOf43(float horizontal43)
{
    return 2.0f * kDegrees * atanf(0.75f * tanf(horizontal43 * 0.5f / kDegrees));
}

/** fov_vertical's value as degrees, or 0 when it is empty or not a number. */
float ParseVertical(const char* v)
{
    char* end;
    float d = v ? strtof(v, &end) : 0.0f;
    return v && end != v && d > 0.0f ? Clamp(d, kMinVertical, kMaxVertical) : 0.0f;
}

/**
 * The 4:3 horizontal degrees the setting adds to the riding camera's view (0 with classic = 1), read again when the
 * settings change: from fov_vertical, else the older fov offset (exactly, as before round F2).
 */
float Degrees()
{
    static float sDegrees;
    static unsigned int sGen = ~0u;
    if (sGen != PlatSettingsGeneration()) {
        sGen = PlatSettingsGeneration();
        float vertical = ParseVertical(PcSettingOr("fov_vertical", ""));
        float d = vertical > 0.0f ? PcFovHorizontal(vertical, 4.0f / 3.0f) - 2.0f * kPs2HalfFov * kDegrees
                                  : Clamp((float)atof(PcSettingOr("fov", "0")), kMinOffset, kMaxOffset);
        if (d != sDegrees)
            HostLog("pc", "fov: %.1f degrees vertical (%+.2f on the 4:3 view)%s", VerticalOf43(2.0f * kPs2HalfFov
                    * kDegrees + d), d, d == 0.0f ? " (the PS2's)" : "");
        sDegrees = d;
    }
    return sDegrees;
}

/**
 * Whether a chase-controller camera algorithm shows something other than the player riding: the post-race cameras
 * (the results), the replay cameras and the replay's webcam. Every other chase algorithm is ridden with: the
 * player's choices, look-back, the slow camera, the halfpipe / superpipe cameras and the courses' volume cameras.
 */
bool NotRiding(int type)
{
    return (type >= CAMERA_ALGORITHM_CHASE_POST_RACE_1 && type <= CAMERA_ALGORITHM_CHASE_REPLAY) ||
           type >= CAMERA_ALGORITHM_WEBCAM;
}

/**
 * How much the view being projected is the player's riding camera, 0 to 1: the game's view (its ViewMan's current
 * view, the one cGame::render and the effects project) asks for @p halfFov, its camera's current controller is the
 * chase controller (not the script controller of a NIS or the manual one), no replay plays (cReplay::State 1-9,
 * the chase camera's IsInReplay), and the chase controller's algorithms are weighted by their lens weights (as
 * cCamera::updateCamMat blends View), the post-race and replay ones counting 0, so a blended switch ramps.
 */
float RidingWeight(float halfFov)
{
    cGame* game = SSXApp ? SSXApp->Game : 0;
    cGameViewMan* views = game ? game->ViewMan : 0;
    if (!views || views->m_uiCurrentView >= 2)
        return 0.0f;
    cCamera* cam = views->PlayerCamera[views->m_uiCurrentView];
    if (!cam || cam->View != halfFov || !cam->Controller || !cam->ChaseController ||
        cam->Controller->Type != cCamera::CAMERA_CONTROLLER_CHASE)
        return 0.0f;
    cReplay* replay = game->Replay;
    if ((replay && replay->State >= kGamePlayback && replay->State <= kStartAutoReplay) ||
        cam->ChaseController->CamSwitchRecord.IsInReplay)
        return 0.0f;
    float all = 0.0f, riding = 0.0f;
    cCameraAlgoList* list = cam->Controller->AlgorithmList;
    for (cCameraAlgoListNode* n = list ? list->Head : 0; n; n = n->Next) {
        if (!n->Algorithm || n->Weight <= 0.0f)
            continue;
        all += n->Weight;
        if (!NotRiding(n->Algorithm->AlgorithmType))
            riding += n->Weight;
    }
    return all > 0.0f ? riding / all : 1.0f;
}

} // namespace

/** The PS2 riding camera's vertical field of view in degrees (70.3: kPs2HalfFov on the 4:3 picture). */
extern "C" float PcFovDefaultVertical(void)
{
    return VerticalOf43(2.0f * kPs2HalfFov * kDegrees);
}

/** fov_vertical's range in degrees (@p lo, @p hi). */
extern "C" void PcFovLimits(float* lo, float* hi)
{
    *lo = kMinVertical;
    *hi = kMaxVertical;
}

/**
 * The riding camera's vertical angle (degrees) that the settings' values give: @p vertical (fov_vertical) when it
 * is a number (clamped), else the older @p offset (fov: 4:3 horizontal degrees on the PS2's view) when it is not 0,
 * else the PS2's. @p isDefault (may be 0): 1 when neither is set.
 */
extern "C" float PcFovVerticalOf(const char* vertical, const char* offset, int* isDefault)
{
    float v = ParseVertical(vertical);
    float d = offset ? Clamp((float)atof(offset), kMinOffset, kMaxOffset) : 0.0f;
    if (isDefault)
        *isDefault = v <= 0.0f && d == 0.0f;
    if (v > 0.0f)
        return v;
    return d != 0.0f ? Clamp(VerticalOf43(2.0f * kPs2HalfFov * kDegrees + d), kMinVertical, kMaxVertical)
                     : PcFovDefaultVertical();
}

/** The horizontal angle (degrees) of a picture of shape @p aspect (width / height) with the vertical @p vertical. */
extern "C" float PcFovHorizontal(float vertical, float aspect)
{
    return 2.0f * kDegrees * atanf(tanf(vertical * 0.5f / kDegrees) * aspect);
}

/** The vertical angle (degrees) of a picture of shape @p aspect with the horizontal @p horizontal. */
extern "C" float PcFovVerticalFor(float horizontal, float aspect)
{
    return 2.0f * kDegrees * atanf(tanf(horizontal * 0.5f / kDegrees) / aspect);
}

/**
 * The factor on a perspective projection's scale for the field of view setting: tan(@p halfFov) / tan(@p halfFov +
 * w d / 2), so the 4:3 horizontal field of view grows by w d degrees (d: Degrees, from fov_vertical or the older
 * fov; the vertical one by the same factor), w the riding weight of the view being projected (RidingWeight: 1 on the
 * riding camera, 0 elsewhere, between during a blended switch). 1 at the PS2's view and away from the riding camera.
 *
 * @param halfFov  the game's half horizontal field of view, radians (SetViewportPerspective's fov)
 */
extern "C" float PcFovScale(float halfFov)
{
    float d = Degrees();
    if (d == 0.0f || halfFov <= 0.0f)
        return 1.0f;
    float w = RidingWeight(halfFov);
    if (w <= 0.0f)
        return 1.0f;
    float wide = halfFov + w * d * 0.5f * kPi / 180.0f;
    wide = wide < 0.05f ? 0.05f : (wide > 1.45f ? 1.45f : wide);
    static int sLogged;
    if (!sLogged++)
        HostLog("pc", "fov: the riding camera's half angle %.1f degrees -> %.1f", halfFov * 180.0f / kPi,
                wide * 180.0f / kPi);
    return __builtin_tanf(halfFov) / __builtin_tanf(wide);
}
