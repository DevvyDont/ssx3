#include "common.h"
#include "vu0.h"
#include "main/gameviewman.h"
#include "camera/trigger/cameratriggeractions.h"
#include "bx/math3d.h"
#include "vtable.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "camera/trigger/triggeralgorithms.h"
#include "replay/replay.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "camera/race/allspinchasealgo.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racealgorithms.h"
#include "placementnew.h"
#include "minmax.h"
#include "eefpu.h"
#include "ai/riderhandler.h"
#include "ai/airpredictor.h"
#include "camera/cameracontroller.h"
#include "pc_hook.h"
#include "camera/cameraalgolist.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "camera/cameraalgorithms.h"
#include "camera/script/scriptcontroller.h"
#include "world/world.h"
#include "intersect/worldline.h"
#include "visualfx/renderstateman.h"
#include "bx/memory.h"
#include "main/ssxappdtor.h"

//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_cSimpleCamera);
#ifdef SKIP_ASM
/**
 * Constructs the simple camera base: an identity-ish pose looking down the X axis.
 *
 * Zeroes the pose position, sets the pose's second vector to (0, 1, 0, 1) and copies t4vect_XAxis into the
 * direction. View, near/far and the matrix are left to init.
 */
cSimpleCamera::cSimpleCamera()
{
    t4Vector poseVec;
    poseVec.x = 0; poseVec.y = 0; poseVec.z = 0; poseVec.w = 0;
    Pose.P = poseVec;
    poseVec.w = 1.0f;
    poseVec.x = 0;
    poseVec.y = 1.0f;
    poseVec.z = 0;
    Pose.Q = poseVec;
    Direction = t4vect_XAxis;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_init);
#ifdef SKIP_ASM
extern "C" void* cSimpleCamera_updateCamMat(void* self);

/**
 * Sets up a camera's lens and resets its pose.
 *
 * View, Near and Far and their limits MaxView, MinNear and MaxFar take @p x, @p y and @p z (the view index is not
 * used). Pose's position becomes (0, 0, 0, 0) and its quaternion (0, 1, 0, 1), as in cSimpleCamera_cSimpleCamera (not
 * a unit quaternion; the identity is (0, 0, 0, 1)), Direction becomes t4vect_XAxis, and CamMat is rebuilt
 * (cSimpleCamera_updateCamMat).
 *
 * @param x  the field of view, also its maximum
 * @param y  the near distance, also its minimum
 * @param z  the far distance, also its maximum
 */
void cSimpleCamera::init(float x, float y, float z, int)
{
    t4Vector poseVec;
    MaxView = x;
    MinNear = y;
    MaxFar = z;
    View = x;
    Near = y;
    Far = z;
    poseVec.x = 0; poseVec.y = 0; poseVec.z = 0; poseVec.w = 0;
    Pose.P = poseVec;
    poseVec.w = 1.0f;
    poseVec.x = 0;
    poseVec.y = 1.0f;
    poseVec.z = 0;
    Pose.Q = poseVec;
    Direction = t4vect_XAxis;
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_getHeading);
#ifdef SKIP_ASM
static inline float atan2_15D780(float y, float x, float zero)
{
    if (x == zero) {
        if (y == zero)
            return y;
        return zero <= y ? 1.5707964f : -1.5707964f;
    }
    float r = func_0031C228(y / x);
    if (x < zero) {
        if (zero < y)
            r += 3.1415927f;
        else
            r -= 3.1415927f;
    }
    return r;
}

/**
 * Returns the camera's heading: atan2 (built on func_0031C228) of the y and x of the axis Pose's quaternion turns y
 * onto.
 *
 * @return the heading (radians)
 */
float cSimpleCamera::getHeading()
{
    t4Vector look;
    float x = 2.0f * (Pose.Q.y * Pose.Q.x - Pose.Q.w * Pose.Q.z);
    float y = 1.0f - 2.0f * (Pose.Q.z * Pose.Q.z + Pose.Q.x * Pose.Q.x);
    float z = 2.0f * (Pose.Q.y * Pose.Q.z + Pose.Q.w * Pose.Q.x);
    look.x = x;
    look.y = y;
    look.z = z;
    look.w = 0;
    float w = look.w;
    return atan2_15D780(y, x, w);
}
#endif
//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_getPitch);
#ifdef SKIP_ASM
/**
 * Returns the camera's pitch: the arcsine (func_0031C128) of z over the length of the axis Pose's quaternion turns y
 * onto.
 *
 * @return the pitch (radians)
 */
float cSimpleCamera::getPitch()
{
    t4Vector look;
    look.x = 2.0f * (Pose.Q.y * Pose.Q.x - Pose.Q.w * Pose.Q.z);
    look.y = 1.0f - 2.0f * (Pose.Q.z * Pose.Q.z + Pose.Q.x * Pose.Q.x);
    look.z = 2.0f * (Pose.Q.y * Pose.Q.z + Pose.Q.w * Pose.Q.x);
    look.w = 0;
    return func_0031C128(look.z / Vec4Length(look));
}
#endif

//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_updateCamMat);
#ifdef SKIP_ASM
extern char CamAxisFlip[];

/**
 * Rebuilds CamMat from Pose: the axis-flip matrix CamAxisFlip times the rotation of Pose's quaternion, translated by
 * minus Pose's position (w = 1). Direction is not updated.
 */
void cSimpleCamera::updateCamMat()
{
    char* view = (char*)&CamMat;
    Mat4CopySetReorderVolatile(view, CamAxisFlip);
    t4Matrix rot;
    QuatToMat4SetReorderVolatile(&rot, Pose.Q);
    Mat4MulSetReorderVolatile(view, view, &rot);
    t4Vector invTranslation;
    t4Vector neg;
    t4Vector pos;
    pos.x = Pose.P.x;
    pos.y = Pose.P.y;
    pos.z = Pose.P.z;
    neg.x = -pos.x;
    neg.y = -pos.y;
    neg.z = -pos.z;
    invTranslation.x = neg.x;
    invTranslation.y = neg.y;
    invTranslation.z = neg.z;
    invTranslation.w = 1.0f;
    Mat4TranslateLocalSetReorderVolatile(view, invTranslation);
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_invalidateSafePosition);
#ifdef SKIP_ASM
/**
 * Marks the first view camera's last safe position as invalid, so it is not used again until re-established.
 *
 * Follows SSXApp->Game's view manager to the first view's camera (PlayerCamera[0]) and sets its
 * LastSafePositionInvalid flag to 1. Only the first view is touched, as in On Tour.
 */
void cCamera::invalidateSafePosition()
{
    cGame* cam = SSXApp->Game;
    cGameViewMan* chase = cam->ViewMan;
    cCamera* camera = chase->PlayerCamera[0];
    camera->LastSafePositionInvalid = 1;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_snapChaseControllers);
#ifdef SKIP_ASM
/**
 * Snaps the chase controller of each view's camera.
 *
 * For the first camera of SSXApp->Game->ViewMan, and for the second when its m_uiNumPlayers is at least 2,
 * calls the ChaseController's snapCurrent (the inherited cCameraController_snapCurrent).
 */
void cCamera::snapChaseControllers()
{
    cGame* cam = SSXApp->Game;
    cGameViewMan* ctx = cam->ViewMan;
    int count = ctx->m_uiNumPlayers;
    ctx->PlayerCamera[0]->ChaseController->snapCurrent();
    if (count >= 2) {
        ctx->PlayerCamera[1]->ChaseController->snapCurrent();
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_onRestart);
#ifdef SKIP_ASM
/**
 * Resets the cameras after a restart: re-arms the camera triggers and restarts each view's chase camera.
 *
 * Calls cCameraTriggerMan_initOnRestart and cCameraTriggerMan_setInGameTriggers on gCamTriggerMan, then for the first view (and the
 * second when the view manager holds two or more): cChaseCameraController_switchCamera_Restart on its chase
 * controller (ChaseController), the controller's snapCurrent and clears LastGroundMove. Only the
 * first view's LastSafePositionInvalid flag is set.
 */
void cCamera::onRestart()
{
    gCamTriggerMan.initOnRestart();
    gCamTriggerMan.setInGameTriggers();
    cGameViewMan* riders = SSXApp->Game->ViewMan;
    int n = riders->m_uiNumPlayers;
    riders->PlayerCamera[0]->ChaseController->switchCamera_Restart();
    riders->PlayerCamera[0]->ChaseController->snapCurrent();
    riders->PlayerCamera[0]->LastGroundMove = 0.0f;
    riders->PlayerCamera[0]->LastSafePositionInvalid = 1;
    if (n >= 2)
    {
        riders->PlayerCamera[1]->ChaseController->switchCamera_Restart();
        riders->PlayerCamera[1]->ChaseController->snapCurrent();
        riders->PlayerCamera[1]->LastGroundMove = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_resetChaseControllerSwitches);
#ifdef SKIP_ASM
extern "C" void cChaseCameraController_switchCamera_SoftReset(cChaseCameraController* self);

/**
 * Soft-resets the camera-switch state of the chase controller in each view.
 *
 * Reads the game's view manager (cGame::ViewMan). It resets PlayerCamera[0], and also PlayerCamera[1] when
 * m_uiNumPlayers is 2 or more (compared signed). Each reset is cChaseCameraController_switchCamera_SoftReset() on
 * that camera's ChaseController. Does nothing without a view manager.
 */
void cCamera::resetChaseControllerSwitches()
{
    cGame* cam = SSXApp->Game;
    cGameViewMan* viewMan = cam->ViewMan;
    if (viewMan != 0) {
        viewMan->PlayerCamera[0]->ChaseController->switchCamera_SoftReset();
        if ((int)viewMan->m_uiNumPlayers >= 2) {
            viewMan->PlayerCamera[1]->ChaseController->switchCamera_SoftReset();
        }
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_cCamera);
#ifdef SKIP_ASM
// PORT: cMemMan_alloc is the game's tagged operator new(size, tag, flags, d); bound by asm label.

/**
 * Constructs a rider's game camera with its three controllers.
 *
 * After the cSimpleCamera base and ResultAlgorithm (a cDEFAULT_3ChaseAlgorithm) are built, creates the manual, chase
 * and script controllers (the last two for the view). StreamFocusID starts at -1; the shake, ground-avoidance and
 * safe-position state is reset (LastSafePositionInvalid = 1).
 *
 * @param idx  view index, passed to the chase and script controllers
 */
cCamera::cCamera(int idx)
{
    ManualController = new ("Manual Cam Controller", 0, 0) cManualCameraController(this);
    ChaseController = new ("Chase Cam Controller", 0, 0) cChaseCameraController(idx, this);
    ScriptController = new ("Script Cam Controller", 0, 0) cScriptCameraController(idx, this);
    StreamFocusID = -1;
    bStreamIsReady = 0;
    MaxShakeVariance = 0.0f;
    DoingCamShake = 0;
    DoingCamShakeLastFrame = 0;
    DominantCamShakeType = 0;
    LastGroundMove = 0.0f;
    LastGroundNormal = t4vect_ZAxis;
    LastSafePosition = t4vect_Origin;
    LastSafePositionInvalid = 1;
    UsingSafePositionLastFrame = 0;
}
#endif

//100%
INCLUDE_ASM("camera/camera", _$_7cCamera);
#ifdef SKIP_ASM
/**
 * Destroys a game camera: clears each controller's algorithm list (clearAlgorithms) and deletes the controller;
 * ResultAlgorithm and the cSimpleCamera base are destroyed after the body.
 */
cCamera::~cCamera()
{
    ManualController->clearAlgorithms();
    ChaseController->clearAlgorithms();
    ScriptController->clearAlgorithms();
    delete ManualController;
    delete ChaseController;
    delete ScriptController;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_init);
#ifdef SKIP_ASM
/**
 * Sets up the camera for one view: limits, controllers, rider target and stream focus.
 *
 * Gives the manual and script controllers input 0 and the chase controller the view's input, selects
 * CAMERA_ALGORITHM_MANUAL, gives the chase controller and ResultAlgorithm a new cRiderCameraTarget on the view's
 * rider, switches the chase camera to the player's choice (CAMERA_ALGORITHM_CHASE_PREFERRED), snaps the result and
 * uses stream focus 0 or 1.
 *
 * @param view  stored as MaxView (the maximum field of view)
 * @param nearPlane  stored as MinNear
 * @param farPlane  stored as MaxFar
 * @param riderIndex  view index (also picks the rider and the stream focus)
 */
void cCamera::init(float view, float nearPlane, float farPlane, int riderIndex)
{
    MaxView = view;
    MinNear = nearPlane;
    MaxFar = farPlane;
    ViewIndex = riderIndex;
    LastGroundMove = 0.0f;
    ManualController->Input = SSXApp->Inputs[0];
    ManualController->setCurrentAlgorithmType(CAMERA_ALGORITHM_MANUAL);
    ChaseController->Input = SSXApp->Inputs[riderIndex];
#if RETAIL_VTABLES
    cRiderCameraTarget* riderRef = (cRiderCameraTarget*)operator new(8, "RiderCameraTarget", 0, 0);
    VPTR_AT(riderRef, 0) = cRiderCameraTarget_vtbl;
#else
    cRiderCameraTarget* riderRef = new ("RiderCameraTarget", 0, 0) cRiderCameraTarget;
#endif /* RETAIL_VTABLES */
    riderRef->Rider = SSXApp->Game->AI->Riders[riderIndex];
    ChaseController->setTarget(riderRef);
    ChaseController->switchCamera_Volume(CAMERA_ALGORITHM_CHASE_PREFERRED, 0, 1.0f);
    ResultAlgorithm.setTarget(riderRef);
    snapResultAlgorithm();
    MaxShakeVariance = 0.0f;
    DoingCamShake = 0;
    DoingCamShakeLastFrame = 0;
    switch (riderIndex) {
    case cGameViewMan::kPlayer1View:
        StreamFocusID = 0;
        break;
    case cGameViewMan::kPlayer2View:
        StreamFocusID = 1;
        break;
    }
    bStreamIsReady = 0;
    ScriptController->Input = SSXApp->Inputs[0];
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_update);
#ifdef SKIP_ASM
extern "C" void* cCamera_updateCamMat(void* self);

/**
 * Updates the current controller, then the camera itself.
 *
 * Calls the current controller's virtual slot 2 (update), then cCamera_updateCamMat (unknown).
 */
void cCamera::update()
{
    Controller->update();
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_setCurrentController);
#ifdef SKIP_ASM
/**
 * Selects which controller drives the camera.
 *
 * 1 = manual, 2 = chase, 3 = script; any other value leaves Controller unchanged.
 *
 * @param mode  controller type (On Tour eCamControllerType)
 */
void cCamera::setCurrentController(int mode)
{
    switch (mode) {
    case CAMERA_CONTROLLER_MANUAL:
        Controller = (cCameraController*)ManualController;
        break;
    case CAMERA_CONTROLLER_CHASE:
        Controller = (cCameraController*)ChaseController;
        break;
    case CAMERA_CONTROLLER_SCRIPT:
        Controller = (cCameraController*)ScriptController;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_snapResultAlgorithm__FPv);
#ifdef SKIP_ASM
/**
 * Snaps the camera's blended result straight to where it should be, skipping the transition.
 *
 * cLookAtChaseAlgorithm_snapCurrent on the result algorithm embedded at +0xC0.
 */
void cCamera::snapResultAlgorithm()
{
    ResultAlgorithm.snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cSimpleCamera_setupCamWithPosAndTarget);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

extern t4Matrix CamAxisFlip_E050 __asm__("CamAxisFlip");


extern "C" void* cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm(void* self);
extern "C" void cLookAtChaseAlgorithm_calcPitchHeading(void* self, int a1);
extern "C" void cLookAtChaseAlgorithm_calcPose(void* self);
void cDEFAULT_3ChaseAlgorithm__cDEFAULT_3ChaseAlgorithm_E050(void* self, int flags)
    __asm__("_$_24cDEFAULT_3ChaseAlgorithm");

/**
 * Points a camera from a position at a target point.
 *
 * Constructs a temporary cDEFAULT_3ChaseAlgorithm on the stack, sets its Position to @p camPos and its CamTargetPos to
 * @p camTargetPos (both with w = 1), computes its pitch and heading (cLookAtChaseAlgorithm_calcPitchHeading with 1) and pose (cLookAtChaseAlgorithm_calcPose), and stores
 * cLookAtChaseAlgorithm_getPose's result in Pose. CamMat becomes the axis-flip matrix CamAxisFlip times the rotation of
 * Pose's quaternion, translated by minus Pose's position; Direction becomes the z column of its rotation rows (w = 0).
 * The temporary is destroyed with cDEFAULT_3ChaseAlgorithm__cDEFAULT_3ChaseAlgorithm.
 *
 * @param camPos  the camera position
 * @param camTargetPos  the point to look at
 */
void cSimpleCamera::setupCamWithPosAndTarget(const t4Vector* camPos, const t4Vector* camTargetPos)
{
    // the temporary lives in raw stack storage and its retail constructor / destructor are called by hand (a declared
    // object of the polymorphic class would also get g++'s implicit ones)
    char lookAtStore[sizeof(cDEFAULT_3ChaseAlgorithm)] __attribute__((aligned(16)));
    cDEFAULT_3ChaseAlgorithm* lookAtAlgo = (cDEFAULT_3ChaseAlgorithm*)lookAtStore;
    cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm(lookAtAlgo);
    lookAtAlgo->CamTargetPos = *camTargetPos;
    lookAtAlgo->Position = *camPos;
    lookAtAlgo->Position.w = 1.0f;
    lookAtAlgo->CamTargetPos.w = 1.0f;
    cLookAtChaseAlgorithm_calcPitchHeading(lookAtAlgo, 1);
    lookAtAlgo->calcPose();
    tPose out = lookAtAlgo->cLookAtChaseAlgorithm::getPose();
    t4Vector* poseQuat = &Pose.Q;
    t4Matrix* camMatrix = &CamMat;
    Pose = out;
    Mat4CopySetReorderVolatile(camMatrix, &CamAxisFlip_E050);
    t4Matrix rot;
    QuatToMat4SetReorderVolatile(&rot, poseQuat);
    Mat4MulInPlaceSetReorderVolatile(camMatrix, &rot);
    t4Vector posePos;
    posePos.x = Pose.P.x;
    posePos.y = Pose.P.y;
    posePos.z = Pose.P.z;
    out.Q.x = -posePos.x;
    out.Q.y = -posePos.y;
    out.Q.z = -posePos.z;
    out.P.x = -posePos.x;
    out.P.y = -posePos.y;
    out.P.z = -posePos.z;
    out.P.w = 1.0f;
    Mat4TranslateLocalSetReorderVolatile(camMatrix, out.P);
    out.P.x = CamMat.row[0].z;
    out.P.y = CamMat.row[1].z;
    out.P.z = CamMat.row[2].z;
    out.P.w = 0.0f;
    Direction = out.P;
    cDEFAULT_3ChaseAlgorithm__cDEFAULT_3ChaseAlgorithm_E050(lookAtAlgo, 2);
}
#endif

//100%
INCLUDE_ASM("camera/camera", InitCamShakeValuesTable);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
// [O] On Tour: float kCamShakeValues[5][4] (one row per shake type: time step, time variance, weight, fade distance).

/**
 * Fills the camera-shake table: five 16-byte entries at kCamShakeValues, one per shake type, and their flags kCamShakeDependsOnDistance.
 *
 * An entry holds the minimum time step and the time variance (passed to cLookAtChaseAlgorithm_setupCameraShake and
 * cLookAtChaseAlgorithm_updateCameraShake), the weight cCamera_shakeCamera scales a request by, and the distance at
 * which a shake fades out (-1: no fade). Type 0: (0.05, 0.01, 0.4, 20000), flag 0; types 1-3 (the boost shakes
 * cCamera_applyCameraShake requests): (0.02, 0.01366, 0.07 / 0.08 / 0.09, -1), flag 1; type 4: (0.1, 0.03, 1.4, -1),
 * flag 1. The flag is cLookAtChaseAlgorithm_updateCameraShake's second argument. Called only by the unit's static
 * initializer __sti__all_in_one_camera_cpp.
 */
extern "C" void InitCamShakeValuesTable(void)
{
    kCamShakeValues[0][0] = 0.05f;
    kCamShakeValues[0][1] = 0.01f;
    kCamShakeValues[0][2] = 0.4f;
    kCamShakeValues[0][3] = 20000.0f;
    kCamShakeDependsOnDistance[0] = 0;
    kCamShakeValues[1][0] = 0.02f;
    kCamShakeValues[1][1] = 0.01366f;
    kCamShakeValues[1][2] = 0.07f;
    kCamShakeValues[1][3] = -1.0f;
    kCamShakeDependsOnDistance[1] = 1;
    kCamShakeValues[2][0] = 0.02f;
    kCamShakeValues[2][1] = 0.01366f;
    kCamShakeValues[2][2] = 0.08f;
    kCamShakeValues[2][3] = -1.0f;
    kCamShakeDependsOnDistance[2] = 1;
    kCamShakeValues[3][0] = 0.02f;
    kCamShakeValues[3][1] = 0.01366f;
    kCamShakeValues[3][2] = 0.09f;
    kCamShakeValues[3][3] = -1.0f;
    kCamShakeDependsOnDistance[3] = 1;
    kCamShakeValues[4][0] = 0.1f;
    kCamShakeValues[4][1] = 0.03f;
    kCamShakeValues[4][2] = 1.4f;
    kCamShakeValues[4][3] = -1.0f;
    kCamShakeDependsOnDistance[4] = 1;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_shakeCamera);
#ifdef SKIP_ASM
struct sCamShake_E360 {
    float f0;
    float f4;
    float weight;   // 0x8
    float range;    // 0xC
};
// View of the tuning block initialised by InitCamShakeValuesTable as one entry per shake type.
extern sCamShake_E360 kCamShakeValues_E360[] __asm__("kCamShakeValues");

#define MIN_E360(a, b) ((a) <= (b) ? (a) : (b))
#define MAX_E360(a, b) ((b) <= (a) ? (a) : (b))

/**
 * Requests a camera shake for this frame, keeping the strongest request.
 *
 * The amount is scaled by the type's weight and by distance: full strength up to half the type's range,
 * fading to 0 at the range (no fade when either is 0). Types 1-4 are ignored during a replay.
 *
 * @param type  shake type, index into the shake table kCamShakeValues
 * @param amount  requested strength
 * @param dist  distance from the shake source
 */
// Requests a camera shake of 'type' with strength 'amount' at 'dist' from the camera; keeps the strongest request.
// Replays ignore types 1-4.
void cCamera::shakeCamera(int type, float amount, float dist)
{
    int state = *(int*)SSXApp->Game->Replay;
    int replay = state != 0 && state < 10;
    if (replay && (unsigned int)(type - 1) < 4) {
        return;
    }
    float scale;
    float range = kCamShakeValues_E360[type].range;
    if (0.0f < dist && 0.0f < range) {
        float falloff = 2.0f - (dist + dist) / range;
        scale = MAX_E360(MIN_E360(falloff, 1.0f), 0.0f);
    } else {
        scale = 1.0f;
    }
    float variance = amount * scale * kCamShakeValues_E360[type].weight;
    if (MaxShakeVariance < variance) {
        DominantCamShakeType = type;
        MaxShakeVariance = variance;
    }
    DoingCamShake = 1;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_applyCameraShake);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// The camera base matrix (set up by __sti__all_in_one_camera_cpp), followed by the camera-shake tuning
// table: one entry per shake type, reset by InitCamShakeValuesTable, plus each type's selector in kCamShakeDependsOnDistance.
struct sCamShake {
    float base;     // passed to cLookAtChaseAlgorithm_setupCameraShake_E460 / cLookAtChaseAlgorithm_updateCameraShake
    float spread;
    float weight;   // scales the requested amount
    float range;    // distance at which the shake fades out
};

extern sCamShake kCamShakeValues_E460[5] __asm__("kCamShakeValues");


extern "C" void cLookAtChaseAlgorithm_updateCameraShake(cLookAtChaseAlgorithm* self, int flag, int sel, float base, float spread, float r);

/**
 * Adds the boost shake and applies this frame's dominant camera shake to the result algorithm.
 *
 * While bit 0 of the pause-mode flags cPauseState_Flags is clear and the target rider's mBoostStrength is over 0.1,
 * requests shake type 1, 2 or 3 (boost over 0.4 or 0.7) with a strength from the target's vector at slot 3
 * (probably the velocity): 0 below 60, rising to 1 at 120 after scaling by 0.036.
 *
 * Starts the shake (cLookAtChaseAlgorithm_setupCameraShake) on the first frame, runs cLookAtChaseAlgorithm_updateCameraShake with the dominant type's table
 * values, then clears the per-frame request.
 */
void cCamera::applyCameraShake()
{
    cCameraTarget* tgt = ChaseController->Target;
    float spd = tgt->getBoostWarp();
    if (((cPauseState_Flags & 1) ^ 1) != 0 && spd > 0.1f) {
        t4Vector velocity = tgt->getVelocity();
        float speedKmh = Vec4Length(velocity) * 0.036f;
        float k;
        if (60.0f <= speedKmh) {
            if (speedKmh <= 120.0f)
                k = (speedKmh - 60.0f) / 60.0f;
            else
                k = 1.0f;
        } else {
            k = 0.0f;
        }
        if (spd > 0.7f)
            shakeCamera(3, k, 0.0f);
        else if (spd > 0.4f)
            shakeCamera(2, k, 0.0f);
        else
            shakeCamera(1, k, 0.0f);
    }
    int idx = DominantCamShakeType;
    float shakeBase = kCamShakeValues_E460[idx].base;
    float timeVariance = kCamShakeValues_E460[idx].spread;
    int sel = kCamShakeDependsOnDistance[idx];
    cLookAtChaseAlgorithm* resultAlgorithm = &ResultAlgorithm;
    float spatialVariance = MaxShakeVariance;
    if (DoingCamShake != 0 && DoingCamShakeLastFrame == 0)
        resultAlgorithm->setupCameraShake(shakeBase, timeVariance, spatialVariance);
    resultAlgorithm->updateCameraShake(DoingCamShake, sel, shakeBase, timeVariance,
            spatialVariance);
    DoingCamShakeLastFrame = DoingCamShake;
    DoingCamShake = 0;
    MaxShakeVariance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_updateCamMat);
#ifdef SKIP_ASM
// cCamera::updateCamMat(void) (SSX On Tour PSP symbols: all_in_one_camera.obj / camera.cpp).
#include "bx/math3d.h"

extern "C" void cCamera_avoidGround(void*);                                   // cCamera::avoidGround
extern t4Matrix CamAxisFlip_E668 __asm__("CamAxisFlip");                  // CamAxisFlip

// A rotation quaternion with EA's constructor, which takes w first (tPose::Q holds it as a t4Vector).
struct tQuatWXYZ : t4Vector {
    tQuatWXYZ(const float& aw, const float& ax, const float& ay, const float& az) { w = aw; x = ax; y = ay; z = az; }
};

// EA's tPose::setIdentity: no rotation, at the origin.
static inline void setIdentityPose(tPose* pose)
{
    pose->Q = tQuatWXYZ(1.0f, 0.0f, 0.0f, 0.0f);
    pose->P = t4vect_Origin;
}

// A t3Vector with EA's constructors and negation (ours has none).
struct t3VectorOps : t3Vector {
    t3VectorOps() {}
    t3VectorOps(float ax, float ay, float az) { x = ax; y = ay; z = az; }
    t3VectorOps(const t4Vector& v) { x = v.x; y = v.y; z = v.z; }
    t3VectorOps operator-() const { return t3VectorOps(-x, -y, -z); }
};

// A t4Vector with EA's constructors (ours has none).
struct t4VectorInit : t4Vector {
    t4VectorInit(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
    t4VectorInit(const t3Vector& v, const float& aw) { x = v.x; y = v.y; z = v.z; w = aw; }
};

// cLookAtChaseAlgorithm::getPose

// PORT: PS2-only VU0 inline asm (scalar * vector).
static inline t4Vector operator*(float s, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4Vector operator+(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (unit quaternion -> rotation matrix, row 3 = identity).
static inline void QuatToMtx_E668(const t4Vector* q, t4Matrix* m)
{
#if EE_INLINE_ASM
    __asm__ __volatile__(
        ".set noreorder\n"
        "lqc2       $vf4, 0x0(%1)\n"
        "vaddw.xyz  $vf1, $vf0, $vf0w\n"
        "vadd.xyz   $vf5, $vf4, $vf4\n"
        "vsub.w     $vf10, $vf10, $vf10\n"
        "vsub.w     $vf11, $vf11, $vf11\n"
        "vsub.w     $vf12, $vf12, $vf12\n"
        "vmul.xyz   $vf6, $vf5, $vf4\n"
        "vmulw.xyz  $vf7, $vf5, $vf4w\n"
        "vopmula.xyz ACC, $vf5, $vf4\n"
        "vmadd.xyz  $vf8, $vf0, $vf0\n"
        "vsubay.x   ACC, $vf1, $vf6y\n"
        "vmsubz.x   $vf10, $vf1, $vf6z\n"
        "vsubaz.y   ACC, $vf1, $vf6z\n"
        "vmsubx.y   $vf11, $vf1, $vf6x\n"
        "vsubax.z   ACC, $vf1, $vf6x\n"
        "vmsuby.z   $vf12, $vf1, $vf6y\n"
        "vaddaz.y   ACC, $vf0, $vf8z\n"
        "vmaddz.y   $vf10, $vf1, $vf7z\n"
        "vaddax.z   ACC, $vf0, $vf8x\n"
        "vmaddx.z   $vf11, $vf1, $vf7x\n"
        "vaddax.y   ACC, $vf0, $vf8x\n"
        "vmsubx.y   $vf12, $vf1, $vf7x\n"
        "vadday.z   ACC, $vf0, $vf8y\n"
        "vmsuby.z   $vf10, $vf1, $vf7y\n"
        "vaddaz.x   ACC, $vf0, $vf8z\n"
        "vmsubz.x   $vf11, $vf1, $vf7z\n"
        "vadday.x   ACC, $vf0, $vf8y\n"
        "vmaddy.x   $vf12, $vf1, $vf7y\n"
        "sqc2       $vf0, 0x30(%0)\n"
        "sqc2       $vf10, 0x0(%0)\n"
        "sqc2       $vf11, 0x10(%0)\n"
        "sqc2       $vf12, 0x20(%0)\n"
        ".set reorder\n"
        :
        : "r"(m), "r"(q)
        : "memory");
#else
    QuatToMat4Volatile(m, *q);
#endif /* EE_INLINE_ASM */
}

static inline float bracket_E668(float lo, float v, float hi)
{
    return (lo <= v) ? MinOf(v, hi) : lo;
}

/**
 * Computes the camera's pose, matrix, direction and lens from its current Controller's algorithm list.
 *
 * With one algorithm in the list, or a first algorithm of AlgorithmType 74, Pose is that algorithm's pose (virtual slot
 * 2, e.g. cLookAtChaseAlgorithm_getPose); when Controller is the ChaseController, ResultAlgorithm's Position and
 * CamTargetPos also take that position and the algorithm's target (slot 6). Otherwise every algorithm whose blend
 * weight (list node +0xC) is over 0.0001 is blended by running weight into ResultAlgorithm's Position and CamTargetPos,
 * and ResultAlgorithm's pitch and heading (cLookAtChaseAlgorithm_calcPitchHeading with 1) and pose (cLookAtChaseAlgorithm_calcPose,
 * cLookAtChaseAlgorithm_getPose) become Pose.
 *
 * For the chase controller it then keeps the eye out of the ground (cCamera_avoidGround), applies the camera shake
 * (cCamera_applyCameraShake) and recomputes Pose from ResultAlgorithm (cLookAtChaseAlgorithm_calcPitchHeading with 0). CamMat becomes the axis
 * flip CamAxisFlip times the rotation of Pose's quaternion, translated by minus Pose's position; Direction its z column.
 * View, Near and Far are blended from the algorithms by lens weight (list node +0x4). Last, cRenderStateMan_update runs
 * for view ViewIndex + 6 at the camera's x/y, Far is capped by that view's draw distance (cRenderStateMan_DrawDistance) with MinNear
 * as the floor and stored in cRenderStateMan::m_farPlane (the render far plane), and View is clamped to [0, MaxView]
 * and Near and Far to
 * [MinNear, MaxFar].
 */
void cCamera::updateCamMat()
{
    cCameraAlgoListNode* algoNode;
    tPose tempPose;
    float totalWeight = 0.0f;

    setIdentityPose(&Pose);
    algoNode = Controller->AlgorithmList->Head;
    cCameraAlgorithm* algo = algoNode->Algorithm;
    bool listLengthOne = Controller->AlgorithmList->Length == 1;
    if (listLengthOne || algo->AlgorithmType == CAMERA_ALGORITHM_CHASE_REPLAY) {
        Pose = algo->getPose();
        if (Controller == (cCameraController*)ChaseController) {
            ResultAlgorithm.Position = Pose.P;
            ResultAlgorithm.CamTargetPos = algo->getTargetPos();
        }
    } else {
        ResultAlgorithm.CamTargetPos = t4vect_Zero;
        ResultAlgorithm.Position = t4vect_Zero;
        for (algoNode = Controller->AlgorithmList->Head; algoNode; algoNode = algoNode->Next) {
            if (algoNode->SmoothWeight > 0.0001f) {
                totalWeight += algoNode->SmoothWeight;
                float weightFactor = algoNode->SmoothWeight / totalWeight;
                tempPose = algoNode->Algorithm->getPose();
                t4Vector tempPosePos = tempPose.P;
                t4Vector tempAlgoPos = ResultAlgorithm.Position;
                ResultAlgorithm.Position = weightFactor * tempPosePos + (1.0f - weightFactor) * tempAlgoPos;
                t4Vector algoTargetPos = algoNode->Algorithm->getTargetPos();
                t4Vector tempAlgoTargetPos = ResultAlgorithm.CamTargetPos;
                ResultAlgorithm.CamTargetPos = weightFactor * algoTargetPos + (1.0f - weightFactor) * tempAlgoTargetPos;
            }
        }
        ResultAlgorithm.Position.w = 1.0f;
        ResultAlgorithm.CamTargetPos.w = 1.0f;
        cLookAtChaseAlgorithm_calcPitchHeading(((char*)&ResultAlgorithm), 1);
        ResultAlgorithm.calcPose();
        Pose = ResultAlgorithm.getPose();
    }
    if (Controller == (cCameraController*)ChaseController) {
        avoidGround();
        applyCameraShake();
        cLookAtChaseAlgorithm_calcPitchHeading(((char*)&ResultAlgorithm), 0);
        ResultAlgorithm.calcPose();
        Pose = ResultAlgorithm.getPose();
    }
    Mat4CopySetReorderVolatile(&CamMat, &CamAxisFlip_E668);
    t4Matrix quaternionMat;
    QuatToMtx_E668(&Pose.Q, &quaternionMat);
    Mat4MulInPlaceSetReorderVolatile(&CamMat, &quaternionMat);
    Mat4TranslateLocalSetReorderVolatile(&CamMat, t4VectorInit(-t3VectorOps(Pose.P.x, Pose.P.y, Pose.P.z), 1.0f));
    Direction = t4VectorInit(CamMat.row[0].z, CamMat.row[1].z, CamMat.row[2].z, 0.0f);
    View = 0.0f;
    Near = 0.0f;
    Far = 0.0f;
    totalWeight = 0.0f;
    for (algoNode = Controller->AlgorithmList->Head; algoNode; algoNode = algoNode->Next) {
        if (algoNode->Weight != 0.0f) {
            totalWeight += algoNode->Weight;
            float weightFactor = algoNode->Weight / totalWeight;
            View = weightFactor * algoNode->Algorithm->View + (1.0f - weightFactor) * View;
            Near = weightFactor * algoNode->Algorithm->Near + (1.0f - weightFactor) * Near;
            Far = weightFactor * algoNode->Algorithm->Far + (1.0f - weightFactor) * Far;
        }
    }
    cRenderStateMan_update(ViewIndex + 6, Pose.P.x, Pose.P.y, -99999.0f);
    Far = bracket_E668(MinNear, Far, cRenderStateMan::DrawDistance(ViewIndex + 6));
    cRenderStateMan::m_farPlane = Far;
    View = bracket_E668(0.0f, View, MaxView);
    Near = bracket_E668(MinNear, Near, MaxFar);
    Far = bracket_E668(MinNear, Far, MaxFar);
    PC_HOOK(track_draw_distance, this);
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_updateStreamFocus);
#ifdef SKIP_ASM
extern "C" void cWorldView_setFocus(void* self, unsigned int i, t4Vector* v, float f);

static inline float clamp_15EC98(float v, float lo, float hi)
{
    float r;
    if (v >= lo)
        r = MinOf(v, hi);
    else
        r = lo;
    return r;
}

/**
 * Moves the camera's stream focus to its position and checks whether streaming has caught up.
 *
 * The radius is Far (clamped to 15000 unless the view manager's m_uiNumView is 1); the focus is set at the
 * camera position with 1.5 x radius and marked active. bStreamIsReady becomes 1 when the world cache's focus distance
 * reaches the radius or 2/3 of it clamped to 15000-30000.
 */
void cCamera::updateStreamFocus()
{
    float viewDist;
    if ((int)SSXApp->Game->ViewMan->m_uiNumView == cGameViewMan::kOneView)
        viewDist = Far;
    else
        viewDist = clamp_15EC98(Far, 0.0f, 15000.0f);
    float streamRadius = viewDist * 1.5f;
    float far = clamp_15EC98(viewDist * (2.0f / 3.0f), 15000.0f, 30000.0f);
    cWorld* sys = cWorld_m_pTheWorld;
    sys->m_pWorldCache->m_WorldView.m_StreamFocus[StreamFocusID].m_bActive = 1;
    cWorldView_setFocus(&sys->m_pWorldCache->m_WorldView, StreamFocusID, (t4Vector*)(&Pose), streamRadius);
    bStreamIsReady = 0;
    t4Vector pos;
    float focusDist;
    if (sys->m_pWorldCache->m_WorldView.getFocus(StreamFocusID, pos, focusDist)) {
        if (far <= focusDist || viewDist <= focusDist)
            bStreamIsReady = 1;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_switchChaseControllerTargetRider);
#ifdef SKIP_ASM
/**
 * Points the chase controller's rider target at another rider.
 *
 * Stores the value as the target's Rider (+0x4) and snaps the chase controller to it (snapCurrent).
 *
 * @param value  the rider to follow (On Tour: cRider *)
 */
void cCamera::switchChaseControllerTargetRider(cRider* value)
{
    cChaseCameraController* obj = ChaseController;
    obj->Target->Rider = value;
    ChaseController->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_avoidGround);
#ifdef SKIP_ASM
// Probe hit record filled by cBXNash_terrainIntersect1 (0x80 bytes).
struct sHit_EE00 {
    t4Vector pos;      // 0x0
    t4Vector normal;   // 0x10
    char pad_0x20[0x60];
} __attribute__((aligned(16)));


static inline const t4Vector& Forward_EE00()
{
    return t4vect_XAxis;
}

// Third-person follow camera: probes beside the look-at line to raise/lower the camera height
// (self+0x460), keeps the eye-target distance, then probes eye->target and moves the eye (ResultAlgorithm's Position,
// +0x100) relative to the target (+0xE0) when it would end up inside geometry.
// cCamera::avoidGround(void) (SSX On Tour symbols).
/**
 * Keeps the chase camera's eye (ResultAlgorithm's Position, +0x100) out of the ground and walls.
 *
 * Ground test: a vertical line through the eye raised by LastGroundMove, 300 / s above and below it (s = the sine of
 * the look direction's slope, at least 0.05) and moved 50 to the side away from LastGroundNormal, is tested against
 * the world SSXApp->Game->BXNash (cWorldLine_cWorldLine builds the line, cBXNash_terrainIntersect1 tests it with IntersectionHint). On a
 * hit, LastGroundMove is raised for an upward-facing hit normal and lowered for a downward one: by 50 / s minus the
 * hit's distance from the eye when the eye is on the side the normal faces, else by that distance plus 50 / s
 * (nothing when that is over 150); LastGroundNormal takes the normal. The eye is then raised by LastGroundMove, put
 * back at its old distance from the target (CamTargetPos, +0xE0), and LastGroundMove decays by 0.97.
 *
 * Extra test, when cChaseCameraController_shouldDoExtraGroundTest on ChaseController is nonzero: a line from 100 above the target to the eye. On a hit
 * the eye moves to LastSafePosition (to target + 180 up + 180 along x when LastSafePositionInvalid), is pushed 50
 * along the hit normal on the first such frame (UsingSafePositionLastFrame), and goes to target + 150 up + 100 along x
 * if it is then within 2 of the target (or within 1 in both x and y); LastSafePosition takes the eye. Finally
 * LastSafePositionInvalid is cleared.
 */
void cCamera::avoidGround()
{
    sHit_EE00 info;
    cBXNash* nash = SSXApp->Game->BXNash;
    t4Vector correctedPos = Vec4Add(ResultAlgorithm.Position, Vec4ScaleOffsettable(t4vect_ZAxis, LastGroundMove));
    t4Vector look = Vec4Sub(ResultAlgorithm.CamTargetPos, correctedPos);
    float lookLen = Vec4Length(look);
    t4Vector levelLook = look;
    levelLook.z = 0.0f;
    float levelLookLen = Vec4Length(levelLook);
    float sinSlopeRaw = levelLookLen / SqrtF(levelLookLen * levelLookLen + lookLen * lookLen);
    float originalLookLen = Vec4Length(Vec4Sub(ResultAlgorithm.CamTargetPos, ResultAlgorithm.Position));
    t4Vector testRoot = Vec4Add(ResultAlgorithm.Position, Vec4ScaleOffsettable(t4vect_ZAxis, LastGroundMove));
    float slopeScalar = 1.0f / MaxOf(sinSlopeRaw, 0.05f);
    float testLen = slopeScalar * 300.0f;
    t4Vector whisker = Vec4ScaleOffsettable(t4vect_ZAxis, testLen);
    float avoidDist = slopeScalar * 50.0f;
    t4Vector testLow = Vec4Sub(testRoot, whisker);
    t4Vector testHigh = Vec4Add(testRoot, whisker);
    t4Vector screenLeft = Vec3Cross(look, t4vect_ZAxis);
    float dir = 1.0f;
    if (Vec4Dot(LastGroundNormal, screenLeft) > 0.0f)
        dir = -1.0f;
    Vec4ScaleInPlace(screenLeft, dir * 50.0f / Vec4Length(screenLeft));
    cWorldLine line(Vec4Add(testHigh, screenLeft), Vec4Add(testLow, screenLeft), 0.5f, kIntPrecision_High);
    float hitFraction = nash->terrainIntersect1(line, *(tIntersectInfo*)&info, &IntersectionHint);
    if (hitFraction > 0.0f) {
        float normZ = info.normal.z;
        float move;
        if (hitFraction > 0.5f) {
            float hitDistance = testLen * (hitFraction + hitFraction - 1.0f);
            if (normZ > 0.0f) {
                move = 0.0f;
                if (hitDistance < avoidDist)
                    move = avoidDist - hitDistance;
                LastGroundMove += move;
            } else {
                move = hitDistance + avoidDist;
                if (move > 150.0f)
                    move = 0.0f;
                LastGroundMove -= move;
            }
        } else {
            float hitDistance = testLen * (1.0f - (hitFraction + hitFraction));
            if (normZ > 0.0f) {
                move = hitDistance + avoidDist;
                if (move > 150.0f)
                    move = 0.0f;
                LastGroundMove += move;
            } else {
                move = 0.0f;
                if (hitDistance < avoidDist)
                    move = avoidDist - hitDistance;
                LastGroundMove -= move;
            }
        }
        LastGroundNormal = info.normal;
    }
    Vec4AddInPlace(ResultAlgorithm.Position, Vec4ScaleOffsettable(t4vect_ZAxis, LastGroundMove));
    t4Vector newLook = Vec4Sub(ResultAlgorithm.CamTargetPos, ResultAlgorithm.Position);
    Vec4ScaleInPlace(newLook, originalLookLen / Vec4Length(newLook));
    ResultAlgorithm.Position = Vec4Sub(ResultAlgorithm.CamTargetPos, newLook);
    LastGroundMove = LastGroundMove * 0.97f;
    if (ChaseController->shouldDoExtraGroundTest() != 0) {
        t4Vector riderPoint = Vec4Add(ResultAlgorithm.CamTargetPos, Vec4ScaleOffsettable(t4vect_ZAxis, 100.0f));
        t4Vector viewPoint = ResultAlgorithm.Position;
        cWorldLine line2(riderPoint, viewPoint, 0.5f, kIntPrecision_High);
        sHit_EE00 info2;
        if (SSXApp->Game->BXNash->terrainIntersect1(line2, *(tIntersectInfo*)&info2, 0) > 0.0f) {
            if (LastSafePositionInvalid != 0)
                ResultAlgorithm.Position = Vec4Add(Vec4Add(ResultAlgorithm.CamTargetPos,
                        Vec4ScaleOffsettable(t4vect_ZAxis, 180.0f)), Vec4ScaleOffsettable(Forward_EE00(), 180.0f));
            else
                ResultAlgorithm.Position = LastSafePosition;
            if (UsingSafePositionLastFrame == 0)
                Vec4AddInPlace(ResultAlgorithm.Position, Vec4ScaleOffsettable(info2.normal, 50.0f));
            UsingSafePositionLastFrame = 1;
            t4Vector look2 = Vec4Sub(ResultAlgorithm.CamTargetPos, ResultAlgorithm.Position);
            if (Vec4Length(look2) < 2.0f || (AbsF(look2.x) < 1.0f && AbsF(look2.y) < 1.0f))
                ResultAlgorithm.Position = Vec4Add(Vec4Add(ResultAlgorithm.CamTargetPos,
                        Vec4ScaleOffsettable(t4vect_ZAxis, 150.0f)), Vec4ScaleOffsettable(Forward_EE00(), 100.0f));
        } else {
            UsingSafePositionLastFrame = 0;
        }
        LastSafePosition = ResultAlgorithm.Position;
    } else {
        UsingSafePositionLastFrame = 0;
    }
    LastSafePositionInvalid = 0;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getPosition);
#ifdef SKIP_ASM
/**
 * Returns the camera target's position: the rider's hips (cRider::getHipPosition of Rider).
 *
 * @return the position
 */
t4Vector cRiderCameraTarget::getPosition() const
{
    return Rider->getHipPosition();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getRotation);
#ifdef SKIP_ASM
/**
 * Returns the rider's orientation as a quaternion.
 *
 * Copies the 16 bytes at +0x120 of the rider (+0x4 of the target).
 *
 * @return the rotation
 */
tQuaternion cRiderCameraTarget::getRotation() const
{
    return reinterpret_cast<const tQuaternion&>(Rider->mRotation);
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getVelocity);
#ifdef SKIP_ASM
/**
 * Returns the rider's velocity.
 *
 * Calls virtual slot 2 (getVelocity) of the rider's cBeing part (+0x6C0) and returns a copy of the result.
 *
 * @return the velocity
 */
t4Vector cRiderCameraTarget::getVelocity() const
{
    return *Rider->getVelocity();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getFront);
#ifdef SKIP_ASM
/**
 * Returns the direction the rider faces.
 *
 * Copies the 16 bytes at +0x1B0 of the rider, the front row of its orientation matrix (side +0x1A0, up +0x1C0).
 *
 * @return the front vector
 */
t4Vector cRiderCameraTarget::getFront() const
{
    return Rider->mMatrix.row[1];
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getSide);
#ifdef SKIP_ASM
/**
 * Returns the rider's sideways axis.
 *
 * Copies the 16 bytes at +0x1A0 of the rider.
 *
 * @return the side vector
 */
t4Vector cRiderCameraTarget::getSide() const
{
    return Rider->mMatrix.row[0];
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getUp);
#ifdef SKIP_ASM
/**
 * Returns the rider's up axis.
 *
 * Copies the 16 bytes at +0x1C0 of the rider.
 *
 * @return the up vector
 */
t4Vector cRiderCameraTarget::getUp() const
{
    return Rider->mMatrix.row[2];
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getLean__FPv);
#ifdef SKIP_ASM
/**
 * Returns how far the rider leans.
 *
 * The float at +0x1F0 of the rider (+0x4 of the target).
 *
 * @return the lean value
 */
float cRiderCameraTarget::getLean() const
{
    return Rider->mSlewed[0].cur;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getNormal);
#ifdef SKIP_ASM
/**
 * Returns the normal of the ground under the rider.
 *
 * Copies the 16 bytes at +0x370 of the rider; the last ground normal follows at +0x380.
 *
 * @return the normal
 */
t4Vector cRiderCameraTarget::getNormal() const
{
    return Rider->mGroundNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getLastGroundNormal);
#ifdef SKIP_ASM
/**
 * Returns the ground normal from the last time the rider touched the ground.
 *
 * Copies the 16 bytes at +0x380 of the rider.
 *
 * @return the normal
 */
t4Vector cRiderCameraTarget::getLastGroundNormal() const
{
    return Rider->LastGroundNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getHandplantSplineTangent__FPv);
#ifdef SKIP_ASM
/**
 * Returns the direction of the handplant motion's path.
 *
 * Address of +0x130 in the rider's handler (cRider mRiderHandler, +0x77C); the handplant target follows at +0x140.
 *
 * @return the tangent
 */
const t4Vector& cRiderCameraTarget::getHandplantSplineTangent() const
{
    return Rider->mRiderHandler->SplineDir;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getHandplantTarget__FPv);
#ifdef SKIP_ASM
/**
 * Returns the point the rider plants a hand on.
 *
 * Address of +0x140 in the rider's handler (+0x77C).
 *
 * @return the target point
 */
const t4Vector& cRiderCameraTarget::getHandplantTarget() const
{
    return Rider->mRiderHandler->SplinePos;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getTotalAirTime__FPv);
#ifdef SKIP_ASM
/**
 * Returns the predicted total time of the rider's current jump.
 *
 * The float at +0x98 of the air predictor at +0x788 of the rider.
 *
 * @return the total air time in seconds
 */
float cRiderCameraTarget::getTotalAirTime() const
{
    return Rider->mAirPredictor->TotalAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getRemainingAirTime);
#ifdef SKIP_ASM
/**
 * Returns how much longer the target rider's current jump will last, from its air predictor.
 *
 * Reads the rider's mAirPredictor: the word at +0x98 (the predicted total air time) minus the one at +0xA0 (the time
 * in the air so far).
 *
 * @return the remaining air time
 */
float cRiderCameraTarget::getRemainingAirTime() const
{
    cRider* rider = Rider;
    cAirPredictor* airPredictor = rider->mAirPredictor;
    return airPredictor->TotalAirTime - airPredictor->CurAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getApexTime);
#ifdef SKIP_ASM
/**
 * Returns the time left until the target rider reaches the top of its jump.
 *
 * Reads the rider's mAirPredictor: the word at +0x9C (the predicted apex time) minus the one at +0xA0 (the time in
 * the air so far).
 *
 * @return the time until the apex (negative once past it)
 */
float cRiderCameraTarget::getApexTime() const
{
    cRider* rider = Rider;
    cAirPredictor* airPredictor = rider->mAirPredictor;
    return airPredictor->ApexTime - airPredictor->CurAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getApexPos__FPv);
#ifdef SKIP_ASM
/**
 * Returns the predicted highest point of the rider's jump.
 *
 * Address of +0x40 in the air predictor at +0x788 of the rider.
 *
 * @return the apex position
 */
const t4Vector& cRiderCameraTarget::getApexPos() const
{
    return Rider->mAirPredictor->GuessApexPos;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getHalfPipeNormal__FPv);
#ifdef SKIP_ASM
/**
 * Returns the normal of the half-pipe wall the rider is using.
 *
 * Address of +0x3C0 in the rider.
 *
 * @return the normal
 */
const t4Vector& cRiderCameraTarget::getHalfPipeNormal() const
{
    return Rider->HalfPipeNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getBoostWarp__FPv);
#ifdef SKIP_ASM
/**
 * Returns how strongly the rider is boosting, for the camera's speed effect.
 *
 * The float at +0x2FC of the rider.
 *
 * @return the boost amount
 */
float cRiderCameraTarget::getBoostWarp() const
{
    return Rider->mBoostStrength;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getCrouch__FPv);
#ifdef SKIP_ASM
/**
 * Returns how far the rider is crouched.
 *
 * The float at +0x220 of the rider.
 *
 * @return the crouch amount
 */
float cRiderCameraTarget::getCrouch() const
{
    return Rider->mSlewed[4].cur;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_isAirPredictorDone);
#ifdef SKIP_ASM
/**
 * Tells whether the target rider's air predictor has finished simulating: its state word (+0xAC) is 1 or 3.
 *
 * @return 1 when done, else 0
 */
bool cRiderCameraTarget::isAirPredictorDone() const
{
    cRider* rider = Rider;
    cAirPredictor* airPredictor = rider->mAirPredictor;
    int simState = airPredictor->SimState;
    int done = 0;
    if (simState == cAirPredictor::kSS_SimDone || simState == cAirPredictor::kSS_SimCheckObjectsDone) {
        done = 1;
    }
    return done;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getSurfaceType__FPv);
#ifdef SKIP_ASM
/**
 * Returns the type of surface the rider is on.
 *
 * The int at +0x438 of the rider.
 *
 * @return the surface type (On Tour eSurfaceType)
 */
int cRiderCameraTarget::getSurfaceType() const
{
    return Rider->mSurfaceType;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getVerticalJump__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's vertical jump value.
 *
 * The float at +0x5A4 of the rider.
 *
 * @return the vertical jump value
 */
float cRiderCameraTarget::getVerticalJump() const
{
    return Rider->VerticalJump;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_didPop__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the rider popped (jumped actively) on takeoff.
 *
 * The int at +0x5A8 of the rider.
 *
 * @return nonzero when the rider popped
 */
bool cRiderCameraTarget::didPop() const
{
    return Rider->DidPop;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getLandingAngle);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


/**
 * Returns the angle at which the target rider's predicted landing meets the ground.
 *
 * Takes the air predictor's vectors at +0x20 and +0x10; when both are non-zero, returns pi/2 minus the angle between
 * the first and the negated second (acosf of their normalised dot product, clamped to [-1, 1]). Returns 0 when either
 * vector is zero or their length product is below 0.001.
 *
 * @return the landing angle in radians, or 0
 */
float cRiderCameraTarget::getLandingAngle() const
{
    cAirPredictor* airPredictor = Rider->mAirPredictor;
    t4Vector landNormal = airPredictor->GuessLandNormal;
    t4Vector landVelocity = airPredictor->GuessLandVelocity;
    int ok = 0;
    if (Vec4Dot(landNormal, landNormal) > 0.0f) {
        if (Vec4Dot(landVelocity, landVelocity) > 0.0f)
            ok = 1;
    }
    if (ok) {
        t4Vector n = Vec4Scale(landVelocity, -1.0f);
        float lengthProduct = SqrtF(Vec4Dot(landNormal, landNormal) * Vec4Dot(n, n));
        if (lengthProduct < 0.001f)
            return 0.0f;
        float cosAngle = Vec4Dot(landNormal, n) / lengthProduct;
        float clampedCos;
        if (cosAngle >= -1.0f)
            clampedCos = MinOf(cosAngle, 1.0f);
        else
            clampedCos = -1.0f;
        return 1.5707964f - func_0031C128(clampedCos);
    }
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_isRidingFlexRail__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the rider is on a flexible rail.
 *
 * The int at +0x5AC of the rider.
 *
 * @return nonzero on a flex rail
 */
bool cRiderCameraTarget::isRidingFlexRail() const
{
    return Rider->RidingFlexRail;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getLandingNormal__FPv);
#ifdef SKIP_ASM
/**
 * Returns the predicted ground normal where the rider will land.
 *
 * Address of +0x20 in the air predictor at +0x788 of the rider.
 *
 * @return the landing normal
 */
const t4Vector& cRiderCameraTarget::getLandingNormal() const
{
    return Rider->mAirPredictor->GuessLandNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cRiderCameraTarget_getLandingVelocity__FPv);
#ifdef SKIP_ASM
/**
 * Returns the rider's predicted velocity on landing.
 *
 * Address of +0x10 in the air predictor at +0x788 of the rider.
 *
 * @return the landing velocity
 */
const t4Vector& cRiderCameraTarget::getLandingVelocity() const
{
    return Rider->mAirPredictor->GuessLandVelocity;
}
#endif
