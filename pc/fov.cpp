// pc/fov.cpp: the riding camera's field of view (round O2; round W1: riding only; notes/port/OPTIONS.md "Display").
// Host build only.
//
// The setting fov: degrees added to the horizontal field of view the game's camera asks for (-10 to 30; 0: the PS2's
// view). The host's projection (cNullGraphicsMan::SetViewportPerspective, the game's SetViewportPerspective) scales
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
            HostLog("pc", "fov: %+.0f degrees on the riding camera's view%s", d, d == 0.0f ? " (the PS2's)" : "");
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

/**
 * The factor on a perspective projection's scale for the fov setting: tan(@p halfFov) / tan(@p halfFov + w fov / 2),
 * so the horizontal field of view grows by w fov degrees (the vertical one by the same factor), w the riding weight
 * of the view being projected (RidingWeight: 1 on the riding camera, 0 elsewhere, between during a blended switch).
 * 1 at fov = 0 and away from the riding camera.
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
