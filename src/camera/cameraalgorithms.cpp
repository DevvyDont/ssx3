#include "common.h"
#include "ai/rider.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "camera/camera.h"
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "camera/camerajitterer.h"
#include "camera/cameramath.h"
#include "camera/race/chasetuning.h"
#include "camera/race/racealgorithms.h"
#include "input/input.h"
#include "main/game.h"
#include "main/gameviewman.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "replay/replay.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

// The pad's inputs the two hand-steered cameras read (cInput::getValue; EA's names, eInputStates).
enum {
    kIS_CameraTurn = 48, kIS_CameraPitch = 49, kIS_CameraMove = 50, kIS_CameraStrafe = 51, kIS_CameraBoost = 52,
    kIS_ChaseManualCamHeading = 190, kIS_ChaseManualCamPitch = 191, kIS_ChaseManualCamStrafe = 192
};

//100%
INCLUDE_ASM("camera/cameraalgorithms", __21cBasicCameraAlgorithm);
#ifdef SKIP_ASM
cBasicCameraAlgorithm::cBasicCameraAlgorithm()
{
    Pitch = 0.0f;
    Heading = 0.0f;
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_BASIC;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getPose__21cBasicCameraAlgorithm);
#ifdef SKIP_ASM
tPose cBasicCameraAlgorithm::getPose()
{
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    mat.translate(Position);
    mat.rotate(t4vect_YAxis, -Pitch);
    mat.rotate(t4vect_ZAxis, Heading);
    return tPose(mat);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameraalgorithms", __22cManualCameraAlgorithm);
#ifdef SKIP_ASM
cManualCameraAlgorithm::cManualCameraAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_MANUAL;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__22cManualCameraAlgorithmi);
#ifdef SKIP_ASM
void cManualCameraAlgorithm::snap(int)
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__22cManualCameraAlgorithm);
#ifdef SKIP_ASM
/** Flies the camera with the pad: two axes turn it, two move it, and one says how fast. */
void cManualCameraAlgorithm::update()
{
    cInput* input = SSXApp->Game->ViewMan->PlayerCamera[0]->ManualController->Input;
    float boost = input->getValue(kIS_CameraBoost);
    float pitch = input->getValue(kIS_CameraPitch);
    float turn = input->getValue(kIS_CameraTurn);
    float move = input->getValue(kIS_CameraMove);
    float strafe = input->getValue(kIS_CameraStrafe);
    float turnBoost = MaxOf(boost, 2.0f);
    float newPitch = Pitch + turnBoost * (pitch * 0.62831855f) * kUpdateTime;
    newPitch = bracket(-1.5707964f, newPitch, 1.5707964f);
    float newHeading = Heading + turnBoost * (turn * 0.62831855f) * kUpdateTime;
    newHeading -= FloorF(newHeading * (1.0f / 6.2831855f)) * 6.2831855f;
    t4Vector look(fCos(newPitch) * fCos(newHeading), fCos(newPitch) * fSin(newHeading), fSin(newPitch), 0.0f);
    t4Vector side(fSin(newHeading), -fCos(newHeading), 0.0f, 0.0f);
    t4Vector newPosition = t4Vector(Position) + look * (boost * (move * 25.0f));
    newPosition += side * (boost * (strafe * -25.0f));
    Pitch = newPitch;
    Heading = newHeading;
    Position = newPosition;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameraalgorithms", __22cEditorCameraAlgorithm);
#ifdef SKIP_ASM
cEditorCameraAlgorithm::cEditorCameraAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_EDITOR;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", __15cCameraJitterer);
#ifdef SKIP_ASM
cCameraJitterer::cCameraJitterer()
{
    FocusJitterTime = 0.05f;
    RollJitterTime = 0.05f;
    OldRandomSideJitter = 0.0f;
    OldRandomUpJitter = 0.0f;
    OldRandomRollJitter = 0.0f;
    RandomSideJitter = 0.0f;
    RandomUpJitter = 0.0f;
    RandomRollJitter = 0.0f;
    CurrFocusJitterTime = 1.05f;
    CurrRollJitterTime = 1.05f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", updatePositionalJitter__15cCameraJittererf);
#ifdef SKIP_ASM
/** One tick of the sideways and upward jitter; posJitter is its strength, 0 stops it. */
void cCameraJitterer::updatePositionalJitter(float posJitter)
{
    FocusJitterFactor = posJitter;
    if (posJitter != 0.0f) {
        if (CurrFocusJitterTime > FocusJitterTime) {
            OldRandomSideJitter = RandomSideJitter;
            OldRandomUpJitter = RandomUpJitter;
            RandomSideJitter = (frand() - 0.5f) * 2.0f;
            RandomUpJitter = (frand() - 0.5f) * 2.0f;
            CurrFocusJitterTime = 0.0f;
        } else {
            CurrFocusJitterTime += kUpdateTime;
        }
    } else {
        OldRandomSideJitter = 0.0f;
        OldRandomUpJitter = 0.0f;
        RandomSideJitter = 0.0f;
        RandomUpJitter = 0.0f;
        CurrFocusJitterTime = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", updateRollJitter__15cCameraJittererf);
#ifdef SKIP_ASM
/** One tick of the roll jitter. A new value is at least 0.5 from the last, or it would not show. */
void cCameraJitterer::updateRollJitter(float rollJitter)
{
    RollJitterFactor = rollJitter;
    if (rollJitter != 0.0f) {
        if (CurrRollJitterTime > RollJitterTime) {
            OldRandomRollJitter = RandomRollJitter;
            while (AbsF(OldRandomRollJitter - RandomRollJitter) < 0.5f)
                RandomRollJitter = (frand() - 0.5f) * 2.0f;
            CurrRollJitterTime = 0.0f;
        } else {
            CurrRollJitterTime += kUpdateTime;
        }
    } else {
        CurrRollJitterTime = 0.0f;
        RandomRollJitter = 0.0f;
        OldRandomRollJitter = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getPositionalJitter__15cCameraJittererff);
#ifdef SKIP_ASM
/** Where the jitter moves a camera that looks along heading and pitch. */
t4Vector cCameraJitterer::getPositionalJitter(float heading, float pitch)
{
    if (FocusJitterFactor == 0.0f)
        return t4vect_Zero;
    t4Vector look(fCos(pitch) * fCos(heading), fCos(pitch) * fSin(heading), -fSin(pitch), 0.0f);
    t4Vector side(fSin(heading), -fCos(heading), 0.0f, 0.0f);
    t4Vector up = Vec3Cross(look, side);
    float sideJitter = CurrFocusJitterTime / FocusJitterTime * (RandomSideJitter - OldRandomSideJitter);
    float upJitter = CurrFocusJitterTime / FocusJitterTime * (RandomUpJitter - OldRandomUpJitter);
    t4Vector positionJitter = FocusJitterFactor * 10.0f * (side * sideJitter + up * upJitter);
    return positionJitter;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRollJitter__15cCameraJitterer);
#ifdef SKIP_ASM
float cCameraJitterer::getRollJitter()
{
    if (RollJitterFactor == 0.0f)
        return 0.0f;
    return RollJitterFactor * (CurrRollJitterTime / RollJitterTime * 0.007853982f) *
           (RandomRollJitter - OldRandomRollJitter);
}
#endif

// The hand-steered chase camera. Its heading, pitch and distance outlive it, so that a replay keeps the view.
const float kMinManualDistance_MANUAL = 150.0f;
const float kMaxManualDistance_MANUAL = 850.0f;
const float kAngleSensitivity_MANUAL = 0.05f;
const float kZoomSensitivity_MANUAL = 0.05f;
extern float cManualChaseAlgorithm_update_heading;
extern float cManualChaseAlgorithm_update_pitch;
extern float cManualChaseAlgorithm_update_distance;

//100%
INCLUDE_ASM("camera/cameraalgorithms", __21cManualChaseAlgorithm);
#ifdef SKIP_ASM
cManualChaseAlgorithm::cManualChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MANUAL;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_21cManualChaseAlgorithm);
#ifdef SKIP_ASM
cManualChaseAlgorithm::~cManualChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRestDrop__21cManualChaseAlgorithm);
#ifdef SKIP_ASM
float cManualChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRaceCamFinalPhaseData__21cManualChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cManualChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__21cManualChaseAlgorithm);
#ifdef SKIP_ASM
void cManualChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    cInput* input = SSXApp->Inputs[SSXApp->Game->Replay->PadNum];
    float dh = input->getValue(kIS_ChaseManualCamHeading);
    float dp = input->getValue(kIS_ChaseManualCamPitch);
    float dl = -input->getValue(kIS_ChaseManualCamStrafe);
    dh *= AbsF(dh);
    dp *= AbsF(dp);
    dl *= AbsF(dl);

    const float twoPI = 6.2831855f;
    cManualChaseAlgorithm_update_heading += dh * kAngleSensitivity_MANUAL;
    if (cManualChaseAlgorithm_update_heading > twoPI)
        cManualChaseAlgorithm_update_heading -= twoPI;
    else if (cManualChaseAlgorithm_update_heading < 0.0f)
        cManualChaseAlgorithm_update_heading += twoPI;
    const float almostHalfPI = 1.5079645f;
    cManualChaseAlgorithm_update_pitch += dp * kAngleSensitivity_MANUAL;
    cManualChaseAlgorithm_update_pitch = bracket(0.0f, cManualChaseAlgorithm_update_pitch, almostHalfPI);
    Pitch = cManualChaseAlgorithm_update_pitch;
    Heading = cManualChaseAlgorithm_update_heading;
    t4Vector look;
    calcLookVectorFromPitchAndHeading(&look);
    normalizeInPlace(look);
    float newDistance = cManualChaseAlgorithm_update_distance * (dl * kZoomSensitivity_MANUAL + 1.0f);
    cManualChaseAlgorithm_update_distance = bracket(kMinManualDistance_MANUAL, newDistance, kMaxManualDistance_MANUAL);
    CamTargetPos = setup.TPos;
    Position = CamTargetPos - look * cManualChaseAlgorithm_update_distance;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__21cManualChaseAlgorithmi);
#ifdef SKIP_ASM
void cManualChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

// The camera that circles the rider.
const float kVerticalTargetOffset_MATRIX = 0.0f;
const float kVerticalPositionOffset_MATRIX = -0.5597707f;
const float kHorizontalOffset_MATRIX = 216.23183f;
const float kRotationRate_MATRIX = 0.06135241f;             // radians a tick: 1.7 seconds a turn

//100%
INCLUDE_ASM("camera/cameraalgorithms", __21cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
cMatrixChaseAlgorithm::cMatrixChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_MATRIX;
    LastAngle = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_21cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
cMatrixChaseAlgorithm::~cMatrixChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRestDrop__21cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
float cMatrixChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRaceCamFinalPhaseData__21cMatrixChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cMatrixChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__21cMatrixChaseAlgorithm);
#ifdef SKIP_ASM
void cMatrixChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    t4Vector frontLevel;
    if (__builtin_fabsf(setup.TVel.x) > 0.001f || __builtin_fabsf(setup.TVel.y) > 0.001f) {
        frontLevel = setup.TVel;
    } else {
        frontLevel = Target->getFront();
        if (__builtin_fabsf(frontLevel.x) < 0.001f && __builtin_fabsf(frontLevel.y) < 0.001f)
            frontLevel = t4vect_XAxis;
    }
    frontLevel.z = 0.0f;
    t4Vector leftLevel = Vec3Cross(t4vect_ZAxis, frontLevel);
    normalizeInPlace(frontLevel);
    normalizeInPlace(leftLevel);
    LastAngle += kRotationRate_MATRIX;
    LastAngle = minradian(LastAngle);
    CamTargetPos = Target->getPosition() + t4vect_ZAxis * kVerticalTargetOffset_MATRIX;
    Position = CamTargetPos + frontLevel * (fCos(LastAngle) * kHorizontalOffset_MATRIX) +
               leftLevel * (fSin(LastAngle) * kHorizontalOffset_MATRIX) +
               t4vect_ZAxis * kVerticalPositionOffset_MATRIX;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__21cMatrixChaseAlgorithmi);
#ifdef SKIP_ASM
void cMatrixChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(100.0f, 100.0f);
        update();
    }
}
#endif

// The camera at a fixed angle to the rider.
const float kVerticalTargetOffset_RELATIVE = 0.0f;
const float kVerticalPositionOffset_RELATIVE = 53.241573f;
const float kHorizontalOffset_RELATIVE = 385.9184f;

//100%
INCLUDE_ASM("camera/cameraalgorithms", __23cRelativeChaseAlgorithmf);
#ifdef SKIP_ASM
cRelativeChaseAlgorithm::cRelativeChaseAlgorithm(float angle)
{
    Angle = angle;
    Initialized = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_23cRelativeChaseAlgorithm);
#ifdef SKIP_ASM
cRelativeChaseAlgorithm::~cRelativeChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRestDrop__23cRelativeChaseAlgorithm);
#ifdef SKIP_ASM
float cRelativeChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRaceCamFinalPhaseData__23cRelativeChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cRelativeChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__23cRelativeChaseAlgorithm);
#ifdef SKIP_ASM
void cRelativeChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    t4Vector frontLevel;
    if (__builtin_fabsf(setup.TVel.x) > 0.001f || __builtin_fabsf(setup.TVel.y) > 0.001f) {
        frontLevel = setup.TVel;
    } else {
        frontLevel = Target->getFront();
        if (__builtin_fabsf(frontLevel.x) < 0.001f && __builtin_fabsf(frontLevel.y) < 0.001f)
            frontLevel = t4vect_XAxis;
    }
    frontLevel.z = 0.0f;
    t4Vector leftLevel = Vec3Cross(t4vect_ZAxis, frontLevel);
    normalizeInPlace(frontLevel);
    normalizeInPlace(leftLevel);
    CamTargetPos = Target->getPosition() + t4vect_ZAxis * kVerticalTargetOffset_RELATIVE;
    const float kCamTargetSmooth_RELATIVE = 0.64f;
    if (Initialized)
        CamTargetPos = LastCamTargetPos * kCamTargetSmooth_RELATIVE + CamTargetPos * (1.0f - kCamTargetSmooth_RELATIVE);
    LastCamTargetPos = CamTargetPos;
    Position = CamTargetPos + frontLevel * (fCos(Angle) * kHorizontalOffset_RELATIVE) +
               leftLevel * (fSin(Angle) * kHorizontalOffset_RELATIVE) +
               t4vect_ZAxis * kVerticalPositionOffset_RELATIVE;
    if (Initialized) {
        t4Vector look = CamTargetPos - Position;
        const float smoothness = 0.97f;
        t4Vector newLook = LastLook * smoothness + look * (1.0f - smoothness);
        Position = CamTargetPos - newLook;
    }
    LastLook = CamTargetPos - Position;
    Initialized = true;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__23cRelativeChaseAlgorithmi);
#ifdef SKIP_ASM
void cRelativeChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(100.0f, 100.0f);
        Initialized = false;
        update();
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", __19cSplineCamAlgorithmRC8t4VectorN31ffff);
#ifdef SKIP_ASM
/** The points are reached at 0, a third, two thirds and all of time. */
cSplineCamAlgorithm::cSplineCamAlgorithm(const t4Vector& point1, const t4Vector& point2, const t4Vector& point3,
                                         const t4Vector& point4, float time, float leadDistance, float heightOffset,
                                         float fov)
{
    LeadDistance = leadDistance;
    HeightOffset = heightOffset;
    View = fov;
    AlgorithmType = CAMERA_ALGORITHM_SPLINE;
    XOfT.initAsNatural(4);
    YOfT.initAsNatural(4);
    ZOfT.initAsNatural(4);
    const float t1 = time * 0.333333f;
    const float t2 = time * 0.666667f;
    XOfT.addPoint(0.0f, point1.x);
    XOfT.addPoint(t1, point2.x);
    XOfT.addPoint(t2, point3.x);
    XOfT.addPoint(time, point4.x);
    YOfT.addPoint(0.0f, point1.y);
    YOfT.addPoint(t1, point2.y);
    YOfT.addPoint(t2, point3.y);
    YOfT.addPoint(time, point4.y);
    ZOfT.addPoint(0.0f, point1.z);
    ZOfT.addPoint(t1, point2.z);
    ZOfT.addPoint(t2, point3.z);
    ZOfT.addPoint(time, point4.z);
    TotalTime = time;
    LastEvaluatedTime = 0.0f;

    // The speed: the curve's length, in steps, over the time, and a little less.
    const int segments = 100;
    float length = 0.0f;
    t4Vector lastPoint(XOfT.evaluate(0.0f), YOfT.evaluate(0.0f), ZOfT.evaluate(0.0f), 1.0f);
    for (int i = 1; i <= segments; i++) {
        float testTime = MinOf(time * (float)i * (1.0f / segments), time);
        t4Vector nextPoint(XOfT.evaluate(testTime), YOfT.evaluate(testTime), ZOfT.evaluate(testTime), 1.0f);
        length += Vec4Length(nextPoint - lastPoint);
        lastPoint = nextPoint;
    }
    const float heuristicScalar = 0.9f;
    Speed = length * heuristicScalar / time;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_19cSplineCamAlgorithm);
#ifdef SKIP_ASM
cSplineCamAlgorithm::~cSplineCamAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRestDrop__19cSplineCamAlgorithm);
#ifdef SKIP_ASM
float cSplineCamAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRaceCamFinalPhaseData__19cSplineCamAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cSplineCamAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__19cSplineCamAlgorithm);
#ifdef SKIP_ASM
/**
 * Moves the eye along the curve by one tick at Speed. The curve is not run at an even pace: it is tried one tick on,
 * and the time then shortened or lengthened by how far off that was.
 */
void cSplineCamAlgorithm::update()
{
    const float nextTime = MinOf(LastEvaluatedTime + kUpdateTime, TotalTime);
    const float desiredDistance = Speed * kUpdateTime;
    {
        t4Vector savedPos = Position;
        t4Vector stepPos(XOfT.evaluate(nextTime), YOfT.evaluate(nextTime), ZOfT.evaluate(nextTime), 1.0f);
        t4Vector step = stepPos - savedPos;
        float stepLen = Vec4Length(step);
        if (0.0f < stepLen) {
            float overshootRatio = stepLen / desiredDistance;
            float accurateStepTime = (nextTime - LastEvaluatedTime) / overshootRatio;
            float newTime = MinOf(LastEvaluatedTime + accurateStepTime, TotalTime);
            LastEvaluatedTime = newTime;
            Position = t4Vector(XOfT.evaluate(newTime), YOfT.evaluate(newTime), ZOfT.evaluate(newTime), 1.0f);
        }
    }
    CamTargetPos = Target->getPosition() + t4vect_ZAxis * HeightOffset + LeadDistance * Target->getFront();
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__19cSplineCamAlgorithmi);
#ifdef SKIP_ASM
void cSplineCamAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        cLookAtChaseAlgorithm::snap(subjectID);
        update();
    }
}
#endif

// The camera that stands still.
const float kIdleTargetHeight_IDLE = 13.495581f;
const float kIdleHeight_IDLE = 100.05f;
const float kMinFOVDistance_IDLE = 531.66046f;              // beyond it the camera zooms in
const float kDefaultBackDist_IDLE = 559.744f;
const float kDefaultHeight_IDLE = 300.0f;

//100%
INCLUDE_ASM("camera/cameraalgorithms", __19cIdleChaseAlgorithm);
#ifdef SKIP_ASM
cIdleChaseAlgorithm::cIdleChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_IDLE;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", _$_19cIdleChaseAlgorithm);
#ifdef SKIP_ASM
cIdleChaseAlgorithm::~cIdleChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRestDrop__19cIdleChaseAlgorithm);
#ifdef SKIP_ASM
float cIdleChaseAlgorithm::getRestDrop()
{
    return 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", getRaceCamFinalPhaseData__19cIdleChaseAlgorithmP22cRaceCamFinalPhaseData);
#ifdef SKIP_ASM
void cIdleChaseAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
{
    data_outArg->DoPitchBlending = false;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", update__19cIdleChaseAlgorithm);
#ifdef SKIP_ASM
void cIdleChaseAlgorithm::update()
{
    cChaseSetup setup;
    setupChaseData(setup, knormalVelMinSmoothness_COMMON, knormalVelMaxSmoothness_COMMON, knormalVelStartSlope_COMMON,
                   knormalVelEndSlope_COMMON, kpowderVelMinSmoothness_COMMON, kpowderVelMaxSmoothness_COMMON,
                   kpowderVelStartSlope_COMMON, kpowderVelEndSlope_COMMON);
    CamTargetPos = Target->getPosition() + t4vect_ZAxis * kIdleTargetHeight_IDLE;
    float distance = Vec4Length(CamTargetPos - Position);
    if (0.0f < distance) {
        float factor = MinOf(kMinFOVDistance_IDLE / distance, 1.0f);
        View = factor * 0.7853982f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", snap__19cIdleChaseAlgorithmi);
#ifdef SKIP_ASM
void cIdleChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        Position = Target->getPosition() + t4vect_ZAxis * kIdleHeight_IDLE + t4vect_XAxis;
        cLookAtChaseAlgorithm::snap(subjectID);
        setupInitialCamDir(kDefaultBackDist_IDLE, kDefaultHeight_IDLE);
        update();
    }
}
#endif
