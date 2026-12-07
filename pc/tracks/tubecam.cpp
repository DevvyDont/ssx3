// pc/tracks/tubecam.cpp: the chase camera through an imported track's snap boxes (round T5F14; notes/tracks/TRICKY.md
// section 41). Host build only; presentation only: nothing here reaches the simulation (the camera's update runs
// after the frame's ticks, cGameViewMan_updateAll; the tick logs and state hashes equal SSX3_TUBE_CAMERA=0's).
//
//  - The catch-up. A ZBoost snap (race.cpp Forces: Tokyo Megaplex's Mdl_Endboost_Z, 441 m up the lap tube in one tick)
//    moves the rider and with it SSX 3's chase camera, which keeps its distance (Position = CamTargetPos - direction *
//    LastDist): the picture cut. Tricky's camera (cBxCamera, 0x174238) eases its eye toward the eye it wants by 0.2 a
//    frame (eye = 0.8 * eye + 0.2 * wanted) and takes its angles from the pose it wants, so across the snap the eye
//    flies up the tube along the look and the rider is in view again after about 16 frames. Here the eye drawn is the
//    camera's own plus -snap * 0.8^n (n: ticks since the snap), stood in for while a frame is drawn (hooks
//    game_render_views / game_render_top, as pc/net/prerace.cpp's wait camera); the camera's own state is untouched.
//  - The jump camera. After a jump, SSX 3's chase camera swoops (cLookAtChaseAlgorithm::updateAirCam: world-z curves
//    for the look-at point and the eye over up to 4 s of air, scaled by the take-off's vertical speed), shaped for a
//    jump's arc. A jump into the tube keeps the rider in the air for about 3 s of rising, and the eye's late rise (to
//    11 m times the jump's amplitude) took it level with or past the rider: out of view. Tricky's camera has no swoop.
//    While the tube's forces hold a rider (LapBoost, the ZBoost's catch, TubeEndBoost), the chase cameras that follow
//    it end the swoop as a landing does (hook tick_end): the curves stop and what they added fades out.
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#include "placementnew.h"
#include "ai/rider.h"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racecontroller.h"
#include "main/game.h"
#include "main/gameviewman.h"

#include "../../host/gfx/framepace.h"
#include "../../host/plat/hostlog.h"
#include "../net/rollback.h"
#include "tracks.h"

extern "C" char* getenv(const char* name);  // not <stdlib.h>: its ulong clashes with common.h's

namespace {

const int kRiders = 6;
const float kEyeKeep = 0.8f;            ///< Tricky's eye: 0.8 of the old, 0.2 of the wanted, a frame (0x174238)
const float kDoneUnits = 1.0f;          ///< the catch-up ends when the eye is this close to the camera's own
const float kLandSmoothness = 0.93f;    ///< updateAirCam's landing decay after a short air (its Lerp's start)

/** A rider's catch-up after its last snap: the snap's move and the ticks presented since. */
struct sSnap {
    int on;
    float dz;                           ///< the snap's move (world z; x and y stay)
    int ticks;                          ///< presented ticks since the snap (1 on the first frame drawn after it)
};

/** The real camera's fields a drawn frame's eye stands in for (PcTracksCameraRender / PcTracksCameraRestore). */
struct sSaved {
    cCamera* cam;
    tPose pose;
    t4Matrix camMat;
};

struct {
    int on;                             ///< SSX3_TUBE_CAMERA (default 1; 0: the camera as before T5F14), -1 unread
    sSnap snap[kRiders];
    int held[kRiders];                  ///< a tube force held the rider this tick (PcTracksTubeCamHold)
    sSaved saved[2];
    int nSaved;
    int swoopsEnded;                    ///< the log's count
} s = {-1, {}, {}, {}, 0, 0};

unsigned char sCamBuf[sizeof(cCamera)] __attribute__((aligned(16)));

int On()
{
    if (s.on < 0) {
        const char* e = getenv("SSX3_TUBE_CAMERA");
        s.on = !(e && *e == '0');
    }
    return s.on;
}

/** The race rider index view camera @p cam follows with its chase controller, or -1. */
int ChaseRider(cCamera* cam)
{
    cChaseCameraController* chase = cam ? cam->ChaseController : 0;
    if (!chase || cam->Controller != chase || !chase->Target || !chase->Target->Rider)
        return -1;
    const int r = chase->Target->Rider->mAIIndex;
    return r >= 0 && r < kRiders ? r : -1;
}

/** Ends chase algorithm @p a's jump swoop as updateAirCam's landing does; 1 when one was running. */
int EndSwoop(cLookAtChaseAlgorithm* a)
{
    const int was = a->ApplyingAirFunc || a->ApplyingFullAirFunc;
    if (was && !a->HitGroundSinceStartingAirFunc)
        a->AirExitSmoothness = kLandSmoothness;
    a->ApplyingAirFunc = 0;
    a->ApplyingFullAirFunc = 0;
    a->HitGroundSinceStartingAirFunc = 1;
    if (a->AirCamSetupCountdown >= 0)
        a->AirCamSetupCountdown = -1;   // no curves built while held (they are built at 14 and at 0, counting down)
    return was;
}

} // namespace

/** Race rider @p rider was moved @p dz world units in z by a snap box this tick (race.cpp Forces; first runs only). */
extern "C" void PcTracksTubeCamSnap(int rider, float dz)
{
    if (rider < 0 || rider >= kRiders || !On())
        return;
    s.snap[rider].on = 1;
    s.snap[rider].dz = dz;
    s.snap[rider].ticks = 0;
}

/** A tube force (LapBoost, a ZBoost's catch, TubeEndBoost) holds race rider @p rider this tick (race.cpp Forces). */
extern "C" void PcTracksTubeCamHold(int rider)
{
    if (rider >= 0 && rider < kRiders)
        s.held[rider] = 1;
}

/**
 * Hook tick_end (pc/hooks.cpp), after each AI tick: the chase cameras of the riders a tube force held end their jump
 * swoop; the catch-ups count the tick. Re-simulated ticks (online rollback) only forget the holds.
 */
extern "C" void PcTracksCameraTick(struct cGame* game)
{
    int held[kRiders];
    memcpy(held, s.held, sizeof held);
    memset(s.held, 0, sizeof s.held);
    if (PcRollbackResimulating() || !On())
        return;
    for (int r = 0; r < kRiders; r++)
        if (s.snap[r].on)
            s.snap[r].ticks++;
    cGameViewMan* vm = game ? game->ViewMan : 0;
    if (!vm)
        return;
    for (int v = 0; v < 2; v++) {
        cCamera* cam = vm->PlayerCamera[v];
        const int r = ChaseRider(cam);
        if (r < 0 || !held[r] || !cam->ChaseController->AlgorithmList)
            continue;
        for (cCameraAlgoListNode* n = cam->ChaseController->AlgorithmList->Head; n; n = n->Next) {
            cCameraAlgorithm* algo = n->Algorithm;
            if (!algo || algo->AlgorithmType != CAMERA_ALGORITHM_CHASE_DEFAULT_3)
                continue;
            cLookAtChaseAlgorithm* chase = static_cast<cDEFAULT_3ChaseAlgorithm*>(algo);
            if (EndSwoop(chase) && s.swoopsEnded++ < 8)
                HostLog("tracks", "view %d: the jump camera's swoop ends as a tube force holds rider %d", v, r);
        }
    }
}

/**
 * Hook game_render_views (pc/net/prerace.cpp's, before the views are drawn): a view whose rider snapped is drawn from
 * the eye Tricky's camera would have, -snap * 0.8^n from the camera's own (same look); PcTracksCameraRestore puts it
 * back.
 */
extern "C" void PcTracksCameraRender(struct cGame* game)
{
    s.nSaved = 0;
    cGameViewMan* vm = game ? game->ViewMan : 0;
    if (!vm || !On())
        return;
    for (int v = 0; v < 2; v++) {
        cCamera* cam = vm->PlayerCamera[v];
        const int r = ChaseRider(cam);
        if (r < 0 || !s.snap[r].on)
            continue;
        sSnap& sn = s.snap[r];
        float keep = 1.0f;
        for (int k = 0; k < sn.ticks; k++)
            keep *= kEyeKeep;
        const float off = -sn.dz * keep;
        if (off * off < kDoneUnits * kDoneUnits || sn.ticks <= 0) {
            if (sn.ticks > 0) {
                sn.on = 0;
                HostLog("tracks", "rider %d: the camera caught up with its snap after %d ticks", r, sn.ticks);
            }
            continue;
        }
        sSaved& sv = s.saved[s.nSaved++];
        sv.cam = cam;
        sv.pose = cam->Pose;
        sv.camMat = cam->CamMat;
        cCamera* c = new (sCamBuf) cCamera(*cam);     // the matrix from the pose, as the game builds it
        c->Pose.P.z += off;
        c->cSimpleCamera::updateCamMat();
        cam->Pose = c->Pose;
        cam->CamMat = c->CamMat;
        // the eye moved (keep / 0.8 - keep) * dz further than the camera's own since the tick before: no cut
        const float leap = (keep / kEyeKeep - keep) * (sn.dz < 0.0f ? -sn.dz : sn.dz);
        GfxPaceViewLeap(leap);
        if (sn.ticks == 1)
            HostLog("tracks", "rider %d: view %d's eye catches up with a %.0f-unit snap (0.8 a tick, Tricky's)", r, v,
                    sn.dz);
    }
}

/** Hook game_render_top (pc/net/prerace.cpp's, after the UI): the cameras' own pose and matrix back. */
extern "C" void PcTracksCameraRestore(void)
{
    for (int k = 0; k < s.nSaved; k++) {
        s.saved[k].cam->Pose = s.saved[k].pose;
        s.saved[k].cam->CamMat = s.saved[k].camMat;
    }
    s.nSaved = 0;
}

/** A new race: no catch-up, no hold. */
extern "C" void PcTracksTubeCamClear(void)
{
    memset(s.snap, 0, sizeof s.snap);
    memset(s.held, 0, sizeof s.held);
    s.swoopsEnded = 0;
}
