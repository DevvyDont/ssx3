#include "common.h"
#include "ai/ai.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "camera/cameramath.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "camera/trigger/cameratriggerman.h"
#include "intersect/bxnash.h"
#include "intersect/worldline.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "main/ssxappdtor.h"
#include "pc_hook.h"
#include "replay/replay.h"
#include "units.h"
#include "visualfx/renderstateman.h"
#include "world/world.h"
#include "world/worldcache.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

//100%
INCLUDE_ASM("camera/camera", __13cSimpleCamera);
#ifdef SKIP_ASM
cSimpleCamera::cSimpleCamera()
{
    Pose.P = t4Vector(0.0f, 0.0f, 0.0f, 0.0f);
    Pose.Q = tQuaternion(1.0f, 0.0f, 1.0f, 0.0f); // sic: not a unit quaternion
    Direction = t4vect_XAxis;
}
#endif

//100%
INCLUDE_ASM("camera/camera", init__13cSimpleCamerafffi);
#ifdef SKIP_ASM
void cSimpleCamera::init(float v, float nearPlane, float farPlane, int riderIndex)
{
    MaxView = v;
    MinNear = nearPlane;
    MaxFar = farPlane;
    View = v;
    Near = nearPlane;
    Far = farPlane;
    Pose.P = t4Vector(0.0f, 0.0f, 0.0f, 0.0f);
    Pose.Q = tQuaternion(1.0f, 0.0f, 1.0f, 0.0f);
    Direction = t4vect_XAxis;
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getHeading__13cSimpleCamera);
#ifdef SKIP_ASM
float cSimpleCamera::getHeading()
{
    t4Vector look(2.0f * (Pose.Q.y * Pose.Q.x - Pose.Q.w * Pose.Q.z),
                  1.0f - 2.0f * (Pose.Q.z * Pose.Q.z + Pose.Q.x * Pose.Q.x),
                  2.0f * (Pose.Q.y * Pose.Q.z + Pose.Q.w * Pose.Q.x), 0.0f);
    return ATan2F(look.y, look.x);
}
#endif
//100%
INCLUDE_ASM("camera/camera", getPitch__13cSimpleCamera);
#ifdef SKIP_ASM
float cSimpleCamera::getPitch()
{
    t4Vector look(2.0f * (Pose.Q.y * Pose.Q.x - Pose.Q.w * Pose.Q.z),
                  1.0f - 2.0f * (Pose.Q.z * Pose.Q.z + Pose.Q.x * Pose.Q.x),
                  2.0f * (Pose.Q.y * Pose.Q.z + Pose.Q.w * Pose.Q.x), 0.0f);
    return ASinF(look.z / Vec4Length(look));
}
#endif

//100%
INCLUDE_ASM("camera/camera", updateCamMat__13cSimpleCamera);
#ifdef SKIP_ASM
/** CamMat from Pose. */
void cSimpleCamera::updateCamMat()
{
    Mat4CopySetReorderVolatile(&CamMat, &CamAxisFlip);
    t4Matrix quaternionMat;
    QuatToMat4SetReorderVolatile(&quaternionMat, Pose.Q);
    CamMat *= quaternionMat;
    CamMat.translate(t4Vector(-t3Vector(Pose.P.x, Pose.P.y, Pose.P.z), 1.0f));
}
#endif

//100%
INCLUDE_ASM("camera/camera", invalidateSafePosition__7cCamera);
#ifdef SKIP_ASM
/** Only the first view's, though two players have a camera each. */
void cCamera::invalidateSafePosition()
{
    SSXApp->Game->ViewMan->PlayerCamera[cGameViewMan::kPlayer1View]->LastSafePositionInvalid = true;
}
#endif

//100%
INCLUDE_ASM("camera/camera", snapChaseControllers__7cCamera);
#ifdef SKIP_ASM
void cCamera::snapChaseControllers()
{
    cGameViewMan* viewMan = SSXApp->Game->ViewMan;
    int numPlayers = viewMan->m_uiNumPlayers;
    viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->ChaseController->snapCurrent();
    if (numPlayers >= 2)
        viewMan->PlayerCamera[cGameViewMan::kPlayer2View]->ChaseController->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/camera", onRestart__7cCamera);
#ifdef SKIP_ASM
/** The race starts again: the camera triggers and each player's camera do too. */
void cCamera::onRestart()
{
    gCamTriggerMan.initOnRestart();
    gCamTriggerMan.setInGameTriggers();
    cGameViewMan* viewMan = SSXApp->Game->ViewMan;
    int numPlayers = viewMan->m_uiNumPlayers;
    viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->ChaseController->switchCamera_Restart();
    viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->ChaseController->snapCurrent();
    viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->LastGroundMove = 0.0f;
    viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->LastSafePositionInvalid = true;
    if (numPlayers >= 2) {
        viewMan->PlayerCamera[cGameViewMan::kPlayer2View]->ChaseController->switchCamera_Restart();
        viewMan->PlayerCamera[cGameViewMan::kPlayer2View]->ChaseController->snapCurrent();
        viewMan->PlayerCamera[cGameViewMan::kPlayer2View]->LastGroundMove = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", resetChaseControllerSwitches__7cCamera);
#ifdef SKIP_ASM
void cCamera::resetChaseControllerSwitches()
{
    cGameViewMan* viewMan = SSXApp->Game->ViewMan;
    if (viewMan != 0) {
        viewMan->PlayerCamera[cGameViewMan::kPlayer1View]->ChaseController->switchCamera_SoftReset();
        if ((int)viewMan->m_uiNumPlayers >= 2)
            viewMan->PlayerCamera[cGameViewMan::kPlayer2View]->ChaseController->switchCamera_SoftReset();
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", __7cCamerai);
#ifdef SKIP_ASM
cCamera::cCamera(int viewIndex)
{
    ManualController = new ("Manual Cam Controller", 0, 0) cManualCameraController(this);
    ChaseController = new ("Chase Cam Controller", 0, 0) cChaseCameraController(viewIndex, this);
    ScriptController = new ("Script Cam Controller", 0, 0) cScriptCameraController(viewIndex, this);
    StreamFocusID = kStreamFocus_Unknown;
    bStreamIsReady = false;
    MaxShakeVariance = 0.0f;
    DoingCamShake = false;
    DoingCamShakeLastFrame = false;
    DominantCamShakeType = eCST_Avalanche;
    LastGroundMove = 0.0f;
    LastGroundNormal = t4vect_ZAxis;
    LastSafePosition = t4vect_Origin;
    LastSafePositionInvalid = true;
    UsingSafePositionLastFrame = false;
}
#endif

//100%
INCLUDE_ASM("camera/camera", _$_7cCamera);
#ifdef SKIP_ASM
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
INCLUDE_ASM("camera/camera", init__7cCamerafffi);
#ifdef SKIP_ASM
/** Ties the camera to a player's rider, pad and stream focus. The matrix comes with the first update. */
void cCamera::init(float v, float nearPlane, float farPlane, int riderIndex)
{
    MaxView = v;
    MinNear = nearPlane;
    MaxFar = farPlane;
    ViewIndex = riderIndex;
    LastGroundMove = 0.0f;
    ManualController->Input = SSXApp->Inputs[0];
    ManualController->setCurrentAlgorithmType(CAMERA_ALGORITHM_MANUAL);
    ChaseController->Input = SSXApp->Inputs[riderIndex];
    cRiderCameraTarget* camTarget = new ("RiderCameraTarget", 0, 0) cRiderCameraTarget;
    camTarget->Rider = SSXApp->Game->AI->Riders[riderIndex];
    ChaseController->setTarget(camTarget);
    ChaseController->switchCamera_Volume(CAMERA_ALGORITHM_CHASE_PREFERRED, 0, 1.0f);
    ResultAlgorithm.setTarget(camTarget);
    snapResultAlgorithm();
    MaxShakeVariance = 0.0f;
    DoingCamShake = false;
    DoingCamShakeLastFrame = false;
    switch (riderIndex) {
    case cGameViewMan::kPlayer1View:
        StreamFocusID = kStreamFocus_0;
        break;
    case cGameViewMan::kPlayer2View:
        StreamFocusID = kStreamFocus_1;
        break;
    }
    bStreamIsReady = false;
    ScriptController->Input = SSXApp->Inputs[0];
}
#endif

//100%
INCLUDE_ASM("camera/camera", update__7cCamera);
#ifdef SKIP_ASM
void cCamera::update()
{
    Controller->update();
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_setCurrentController);
#ifdef SKIP_ASM
void cCamera::setCurrentController(eCamControllerType type)
{
    switch (type) {
    case CAMERA_CONTROLLER_MANUAL:
        Controller = ManualController;
        break;
    case CAMERA_CONTROLLER_CHASE:
        Controller = ChaseController;
        break;
    case CAMERA_CONTROLLER_SCRIPT:
        Controller = ScriptController;
        break;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", snapResultAlgorithm__7cCamera);
#ifdef SKIP_ASM
void cCamera::snapResultAlgorithm()
{
    ResultAlgorithm.snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/camera", setupCamWithPosAndTarget__13cSimpleCameraRC8t4VectorT1);
#ifdef SKIP_ASM
/** Stands the camera at one point and points it at another. */
void cSimpleCamera::setupCamWithPosAndTarget(const t4Vector& camPos, const t4Vector& camTargetPos)
{
    cDEFAULT_3ChaseAlgorithm tempAlgo; // for its arithmetic
    tempAlgo.CamTargetPos = camTargetPos;
    tempAlgo.Position = camPos;
    tempAlgo.Position.w = 1.0f;
    tempAlgo.CamTargetPos.w = 1.0f;
    tempAlgo.calcPitchHeading(true);
    tempAlgo.calcPose();
    Pose = tempAlgo.cLookAtChaseAlgorithm::getPose();
    Mat4CopySetReorderVolatile(&CamMat, &CamAxisFlip);
    t4Matrix quaternionMat;
    QuatToMat4SetReorderVolatile(&quaternionMat, Pose.Q);
    CamMat *= quaternionMat;
    CamMat.translate(t4Vector(-t3Vector(Pose.P.x, Pose.P.y, Pose.P.z), 1.0f));
    Direction = t4Vector(CamMat.row[0].z, CamMat.row[1].z, CamMat.row[2].z, 0.0f);
}
#endif

//100%
INCLUDE_ASM("camera/camera", InitCamShakeValuesTable);
#ifdef SKIP_ASM
/** Called with the file's static constructors. */
extern "C" void InitCamShakeValuesTable(void)
{
    kCamShakeValues[eCST_Avalanche][kMinTimeStep] = 0.05f;
    kCamShakeValues[eCST_Avalanche][kTimeVariance] = 0.01f;
    kCamShakeValues[eCST_Avalanche][kSpatialVariance] = 0.4f;
    kCamShakeValues[eCST_Avalanche][kMaxRange] = 20000.0f;
    kCamShakeDependsOnDistance[eCST_Avalanche] = false;
    kCamShakeValues[eCST_MinBoost][kMinTimeStep] = 0.02f;
    kCamShakeValues[eCST_MinBoost][kTimeVariance] = 0.01366f;
    kCamShakeValues[eCST_MinBoost][kSpatialVariance] = 0.07f;
    kCamShakeValues[eCST_MinBoost][kMaxRange] = -1.0f;
    kCamShakeDependsOnDistance[eCST_MinBoost] = true;
    kCamShakeValues[eCST_MedBoost][kMinTimeStep] = 0.02f;
    kCamShakeValues[eCST_MedBoost][kTimeVariance] = 0.01366f;
    kCamShakeValues[eCST_MedBoost][kSpatialVariance] = 0.08f;
    kCamShakeValues[eCST_MedBoost][kMaxRange] = -1.0f;
    kCamShakeDependsOnDistance[eCST_MedBoost] = true;
    kCamShakeValues[eCST_MaxBoost][kMinTimeStep] = 0.02f;
    kCamShakeValues[eCST_MaxBoost][kTimeVariance] = 0.01366f;
    kCamShakeValues[eCST_MaxBoost][kSpatialVariance] = 0.09f;
    kCamShakeValues[eCST_MaxBoost][kMaxRange] = -1.0f;
    kCamShakeDependsOnDistance[eCST_MaxBoost] = true;
    kCamShakeValues[eCST_Wipeout][kMinTimeStep] = 0.1f;
    kCamShakeValues[eCST_Wipeout][kTimeVariance] = 0.03f;
    kCamShakeValues[eCST_Wipeout][kSpatialVariance] = 1.4f;
    kCamShakeValues[eCST_Wipeout][kMaxRange] = -1.0f;
    kCamShakeDependsOnDistance[eCST_Wipeout] = true;
}
#endif

//100%
INCLUDE_ASM("camera/camera", cCamera_shakeCamera);
#ifdef SKIP_ASM
/**
 * Asks for a shake this tick; the strongest one is done. It weakens from half the type's range on. In a replay only
 * the avalanche's counts.
 */
void cCamera::shakeCamera(eCamShakeType type, float arbitraryScalar, float sourceDistance)
{
    if (SSXApp->Game->Replay->isPlayback() && (type >= eCST_MinBoost && type <= eCST_Wipeout))
        return;
    float distanceScalar;
    const float maxRange = kCamShakeValues[type][kMaxRange];
    if (0.0f < sourceDistance && 0.0f < maxRange) {
        float falloff = 2.0f - 2.0f * sourceDistance / maxRange;
        // (between 0 and 1: EA's MIN inside its MAX, macros that work an argument out twice)
        distanceScalar = 0.0f <= (falloff <= 1.0f ? falloff : 1.0f) ? (falloff <= 1.0f ? falloff : 1.0f) : 0.0f;
    } else {
        distanceScalar = 1.0f;
    }
    const float shakeVariance = arbitraryScalar * distanceScalar * kCamShakeValues[type][kSpatialVariance];
    if (MaxShakeVariance < shakeVariance) {
        DominantCamShakeType = type;
        MaxShakeVariance = shakeVariance;
    }
    DoingCamShake = true;
}
#endif

//100%
INCLUDE_ASM("camera/camera", applyCameraShake__7cCamera);
#ifdef SKIP_ASM
/** Does this tick's shake. A boosting rider shakes the camera too, from 60 km/h on. */
void cCamera::applyCameraShake()
{
    cRiderCameraTarget* target = ChaseController->Target;
    float boost = target->getBoostWarp();
    bool enableShake = !isPaused(1);
    if (enableShake && boost > 0.1f) {
        float speedScalar = rampStep(60.0f, 120.0f, cps2kph(Vec4Length(target->getVelocity())));
        if (boost > 0.7f)
            shakeCamera(eCST_MaxBoost, speedScalar, 0.0f);
        else if (boost > 0.4f)
            shakeCamera(eCST_MedBoost, speedScalar, 0.0f);
        else
            shakeCamera(eCST_MinBoost, speedScalar, 0.0f);
    }
    float minTimeStep = kCamShakeValues[DominantCamShakeType][kMinTimeStep];
    float timeVariance = kCamShakeValues[DominantCamShakeType][kTimeVariance];
    bool dependsOnDistance = kCamShakeDependsOnDistance[DominantCamShakeType];
    float spatialVariance = MaxShakeVariance;
    if (DoingCamShake && !DoingCamShakeLastFrame)
        ResultAlgorithm.setupCameraShake(minTimeStep, timeVariance, spatialVariance);
    ResultAlgorithm.updateCameraShake(DoingCamShake, dependsOnDistance, minTimeStep, timeVariance, spatialVariance);
    DoingCamShakeLastFrame = DoingCamShake;
    DoingCamShake = false;
    MaxShakeVariance = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/camera", updateCamMat__7cCamera);
#ifdef SKIP_ASM
/**
 * The camera from its controller's algorithms: the pose by their smooth weights, the view, near and far by the plain
 * ones. The chase camera then stays out of the ground and shakes. Far ends where the world is drawn to.
 */
void cCamera::updateCamMat()
{
    cCameraAlgoListNode* algoNode;
    tPose tempPose;
    float totalWeight = 0.0f;

    setIdentity(Pose);
    algoNode = Controller->AlgorithmList->Head;
    cCameraAlgorithm* algo = algoNode->Algorithm;
    bool listLengthOne = Controller->AlgorithmList->Length == 1;
    if (listLengthOne || algo->AlgorithmType == CAMERA_ALGORITHM_CHASE_REPLAY) {
        Pose = algo->getPose();
        if (Controller == ChaseController) {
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
        ResultAlgorithm.calcPitchHeading(true);
        ResultAlgorithm.calcPose();
        Pose = ResultAlgorithm.getPose();
    }
    if (Controller == ChaseController) {
        avoidGround();
        applyCameraShake();
        ResultAlgorithm.calcPitchHeading(false);
        ResultAlgorithm.calcPose();
        Pose = ResultAlgorithm.getPose();
    }

    Mat4CopySetReorderVolatile(&CamMat, &CamAxisFlip);
    t4Matrix quaternionMat;
    QuatToMat4SetReorderVolatile(&quaternionMat, Pose.Q);
    CamMat *= quaternionMat;
    CamMat.translate(t4Vector(-t3Vector(Pose.P.x, Pose.P.y, Pose.P.z), 1.0f));
    Direction = t4Vector(CamMat.row[0].z, CamMat.row[1].z, CamMat.row[2].z, 0.0f);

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
    cRenderStateMan::update((eRenderStateQueryId)(ViewIndex + eRSCamera0), Pose.P.x, Pose.P.y, -99999.0f);
    Far = bracket(MinNear, Far, cRenderStateMan::DrawDistance(ViewIndex + 6));
    cRenderStateMan::m_farPlane = Far;
    View = bracket(0.0f, View, MaxView);
    Near = bracket(MinNear, Near, MaxFar);
    Far = bracket(MinNear, Far, MaxFar);
    PC_HOOK(track_draw_distance, this);
}
#endif

//100%
INCLUDE_ASM("camera/camera", updateStreamFocus__7cCamera);
#ifdef SKIP_ASM
/** Has the world loaded around the camera, as far as it sees and half as far again (less with two views). */
void cCamera::updateStreamFocus()
{
    float fStreamFar;
    if ((int)SSXApp->Game->ViewMan->m_uiNumView == cGameViewMan::kOneView)
        fStreamFar = Far;
    else
        fStreamFar = bracket(0.0f, Far, 15000.0f);
    float fStreamLoadRadius = fStreamFar * 1.5f;
    float fMinStreamRadius = bracket(15000.0f, fStreamFar * (2.0f / 3.0f), 30000.0f);
    cWorld* pWorld = cWorld::getTheWorld();
    pWorld->m_pWorldCache->m_WorldView.m_StreamFocus[StreamFocusID].m_bActive = true;
    pWorld->m_pWorldCache->m_WorldView.setFocus(StreamFocusID, Pose.P, fStreamLoadRadius);
    bStreamIsReady = false;
    t4Vector v4FocusPos;
    float fSafeRadius;
    if (pWorld->m_pWorldCache->m_WorldView.getFocus(StreamFocusID, v4FocusPos, fSafeRadius)) {
        if (fMinStreamRadius <= fSafeRadius || fStreamFar <= fSafeRadius)
            bStreamIsReady = true;
    }
}
#endif

//100%
INCLUDE_ASM("camera/camera", switchChaseControllerTargetRider__7cCameraP6cRider);
#ifdef SKIP_ASM
void cCamera::switchChaseControllerTargetRider(cRider* rider)
{
    ChaseController->Target->Rider = rider;
    ChaseController->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/camera", avoidGround__7cCamera);
#ifdef SKIP_ASM
/**
 * Keeps the chase camera's eye out of the ground. A vertical line through the eye, a little to the side, is tested
 * against the world, and the eye moves up (LastGroundMove, which wears off) to stay clear of it at the same distance
 * from the rider. In a replay the line from the rider to the eye is tested too: with something in between the eye goes
 * to the last place that saw the rider.
 */
void cCamera::avoidGround()
{
    tIntersectInfo info;
    cBXNash* nash = SSXApp->Game->BXNash;
    t4Vector correctedPos = ResultAlgorithm.Position + t4vect_ZAxis * LastGroundMove;
    t4Vector look = ResultAlgorithm.CamTargetPos - correctedPos;
    float lookLen = Vec4Length(look);
    t4Vector levelLook = look;
    levelLook.z = 0.0f;
    float levelLookLen = Vec4Length(levelLook);
    float hypotenuse = SqrtF(levelLookLen * levelLookLen + lookLen * lookLen);
    float sinSlope = levelLookLen / hypotenuse;
    float originalLookLen = Vec4Length(ResultAlgorithm.CamTargetPos - ResultAlgorithm.Position);

    t4Vector testRoot = ResultAlgorithm.Position + t4vect_ZAxis * LastGroundMove;
    float slopeScalar = 1.0f / MaxOf(sinSlope, 0.05f);
    const float testLen = slopeScalar * 300.0f;
    t4Vector whisker = t4vect_ZAxis * testLen;
    const float avoidDist = slopeScalar * 50.0f;
    const float maxOppositeMove = 150.0f;
    t4Vector testLow = testRoot - whisker;
    t4Vector testHigh = testRoot + whisker;
    t4Vector screenLeft = Vec3Cross(look, t4vect_ZAxis);
    float dir = 1.0f;
    if (Vec4Dot(LastGroundNormal, screenLeft) > 0.0f)
        dir = -1.0f;
    makeLength(screenLeft, dir * 50.0f);
    cWorldLine line(testHigh + screenLeft, testLow + screenLeft, 0.5f, kIntPrecision_High);
    float param = nash->terrainIntersect(line, info, &IntersectionHint);
    if (param > 0.0f) {
        float normZ = info.Inorm.z;
        if (param > 0.5f) {
            // The hit is below the eye.
            float d = testLen * (param + param - 1.0f);
            if (normZ > 0.0f) {
                float move = d < avoidDist ? avoidDist - d : 0.0f;
                LastGroundMove += move;
            } else {
                float move = d + avoidDist;
                if (move > maxOppositeMove)
                    move = 0.0f;
                LastGroundMove -= move;
            }
        } else {
            // Above it.
            float d = testLen * (1.0f - (param + param));
            if (normZ > 0.0f) {
                float move = d + avoidDist;
                if (move > maxOppositeMove)
                    move = 0.0f;
                LastGroundMove += move;
            } else {
                float move = d < avoidDist ? avoidDist - d : 0.0f;
                LastGroundMove -= move;
            }
        }
        LastGroundNormal = info.Inorm;
    }
    ResultAlgorithm.Position += t4vect_ZAxis * LastGroundMove;
    t4Vector newLook = ResultAlgorithm.CamTargetPos - ResultAlgorithm.Position;
    makeLength(newLook, originalLookLen);
    ResultAlgorithm.Position = ResultAlgorithm.CamTargetPos - newLook;
    LastGroundMove = LastGroundMove * 0.97f;

    if (ChaseController->shouldDoExtraGroundTest()) {
        t4Vector riderPoint = ResultAlgorithm.CamTargetPos + t4vect_ZAxis * 100.0f;
        t4Vector viewPoint = ResultAlgorithm.Position;
        cWorldLine line(riderPoint, viewPoint, 0.5f, kIntPrecision_High);
        tIntersectInfo info;
        cBXNash* nash = SSXApp->Game->BXNash;
        if (nash->terrainIntersect(line, info, 0) > 0.0f) {
            if (LastSafePositionInvalid)
                ResultAlgorithm.Position = ResultAlgorithm.CamTargetPos + t4vect_ZAxis * 180.0f + t4vect_XAxis * 180.0f;
            else
                ResultAlgorithm.Position = LastSafePosition;
            if (!UsingSafePositionLastFrame)
                ResultAlgorithm.Position += info.Inorm * 50.0f;
            UsingSafePositionLastFrame = true;
            t4Vector look = ResultAlgorithm.CamTargetPos - ResultAlgorithm.Position;
            if (Vec4Length(look) < 2.0f || (AbsF(look.x) < 1.0f && AbsF(look.y) < 1.0f))
                ResultAlgorithm.Position = ResultAlgorithm.CamTargetPos + t4vect_ZAxis * 150.0f + t4vect_XAxis * 100.0f;
        } else {
            UsingSafePositionLastFrame = false;
        }
        LastSafePosition = ResultAlgorithm.Position;
    } else {
        UsingSafePositionLastFrame = false;
    }
    LastSafePositionInvalid = false;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getPosition__C18cRiderCameraTarget);
#ifdef SKIP_ASM
/** The hips: they move with a trick. */
t4Vector cRiderCameraTarget::getPosition() const
{
    return Rider->getHipPosition();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getRotation__C18cRiderCameraTarget);
#ifdef SKIP_ASM
tQuaternion cRiderCameraTarget::getRotation() const
{
    return Rider->mRotation;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getVelocity__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getVelocity() const
{
    return *Rider->getVelocity();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getFront__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getFront() const
{
    return Rider->mMatrix.getYAxis();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getSide__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getSide() const
{
    return Rider->mMatrix.getXAxis();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getUp__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getUp() const
{
    return Rider->mMatrix.getZAxis();
}
#endif

//100%
INCLUDE_ASM("camera/camera", getLean__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getLean() const
{
    return Rider->mSlewed[0].cur;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getNormal__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getNormal() const
{
    return Rider->mGroundNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getLastGroundNormal__C18cRiderCameraTarget);
#ifdef SKIP_ASM
t4Vector cRiderCameraTarget::getLastGroundNormal() const
{
    return Rider->LastGroundNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getHandplantSplineTangent__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getHandplantSplineTangent() const
{
    return Rider->mRiderHandler->SplineDir;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getHandplantTarget__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getHandplantTarget() const
{
    return Rider->mRiderHandler->SplinePos;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getTotalAirTime__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getTotalAirTime() const
{
    return Rider->mAirPredictor->TotalAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getRemainingAirTime__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getRemainingAirTime() const
{
    return Rider->mAirPredictor->TotalAirTime - Rider->mAirPredictor->CurAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getApexTime__C18cRiderCameraTarget);
#ifdef SKIP_ASM
/** Seconds from now; negative once the rider is past it. */
float cRiderCameraTarget::getApexTime() const
{
    return Rider->mAirPredictor->ApexTime - Rider->mAirPredictor->CurAirTime;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getApexPos__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getApexPos() const
{
    return Rider->mAirPredictor->GuessApexPos;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getHalfPipeNormal__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getHalfPipeNormal() const
{
    return Rider->HalfPipeNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getBoostWarp__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getBoostWarp() const
{
    return Rider->mBoostStrength;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getCrouch__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getCrouch() const
{
    return Rider->mSlewed[4].cur;
}
#endif

//100%
INCLUDE_ASM("camera/camera", isAirPredictorDone__C18cRiderCameraTarget);
#ifdef SKIP_ASM
bool cRiderCameraTarget::isAirPredictorDone() const
{
    int simState = Rider->mAirPredictor->SimState;
    return simState == cAirPredictor::kSS_SimDone || simState == cAirPredictor::kSS_SimCheckObjectsDone;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getSurfaceType__C18cRiderCameraTarget);
#ifdef SKIP_ASM
eSurfaceType cRiderCameraTarget::getSurfaceType() const
{
    return (eSurfaceType)Rider->mSurfaceType;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getVerticalJump__C18cRiderCameraTarget);
#ifdef SKIP_ASM
float cRiderCameraTarget::getVerticalJump() const
{
    return Rider->VerticalJump;
}
#endif

//100%
INCLUDE_ASM("camera/camera", didPop__C18cRiderCameraTarget);
#ifdef SKIP_ASM
bool cRiderCameraTarget::didPop() const
{
    return Rider->DidPop;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getLandingAngle__C18cRiderCameraTarget);
#ifdef SKIP_ASM
/** Between the ground's normal and the way the rider comes down: 0 is straight onto it. 0 without a prediction. */
float cRiderCameraTarget::getLandingAngle() const
{
    cAirPredictor* ap = Rider->mAirPredictor;
    t4Vector normal = ap->GuessLandNormal;
    t4Vector vel = ap->GuessLandVelocity;
    bool vectorsOk = Vec4Dot(normal, normal) > 0.0f && Vec4Dot(vel, vel) > 0.0f;
    if (vectorsOk)
        return angleInRadians(normal, vel * -1.0f);
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/camera", isRidingFlexRail__C18cRiderCameraTarget);
#ifdef SKIP_ASM
bool cRiderCameraTarget::isRidingFlexRail() const
{
    return Rider->RidingFlexRail;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getLandingNormal__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getLandingNormal() const
{
    return Rider->mAirPredictor->GuessLandNormal;
}
#endif

//100%
INCLUDE_ASM("camera/camera", getLandingVelocity__C18cRiderCameraTarget);
#ifdef SKIP_ASM
const t4Vector& cRiderCameraTarget::getLandingVelocity() const
{
    return Rider->mAirPredictor->GuessLandVelocity;
}
#endif
