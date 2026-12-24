#include "common.h"
#include "ai/rider.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "camera/camera.h"
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "camera/cameramath.h"
#include "camera/race/racecontroller.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

// The static constructors of camera/ (EA compiled the folder as one file) and the compiler's own copies of the inline
// functions of its headers.

//100%
INCLUDE_ASM("camera/all_in_one_camera", __sti__all_in_one_camera_cpp);
#ifdef SKIP_ASM
// Only to run their constructors.
struct tAnimID {
    unsigned char a;
    unsigned int b : 24;
    tAnimID(int aa, int ab) : a(aa), b(ab) {}
};

struct tCamAxisFlip {
    float m[4][4];
    tCamAxisFlip(const float& m00, const float& m01, const float& m02, const float& m03,
                 const float& m10, const float& m11, const float& m12, const float& m13,
                 const float& m20, const float& m21, const float& m22, const float& m23,
                 const float& m30, const float& m31, const float& m32, const float& m33)
    {
        m[0][0] = m00; m[1][0] = m10; m[2][0] = m20; m[3][0] = m30;
        m[0][1] = m01; m[1][1] = m11; m[2][1] = m21; m[3][1] = m31;
        m[0][2] = m02; m[1][2] = m12; m[2][2] = m22; m[3][2] = m32;
        m[0][3] = m03; m[1][3] = m13; m[2][3] = m23; m[3][3] = m33;
    }
};

CFM_SAV_DECLARE(camera)
WPR_DECLARE(camera)
extern tAnimID kAnimIDInvalid_camera;

/** Colour table, region types, the axis flip, the shakes, the players' first choice of camera. */
extern "C" void __sti__all_in_one_camera_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(camera);
        kNullNameField_camera_word1 = 0;
        kNullNameField_camera = 0;
        WPR_CONSTRUCT(camera);
        new (&CamAxisFlip) tCamAxisFlip(0.0f, 0.0f, 1.0f, 0.0f,
                                        -1.0f, 0.0f, 0.0f, 0.0f,
                                        0.0f, 1.0f, 0.0f, 0.0f,
                                        0.0f, 0.0f, 0.0f, 1.0f);
        InitCamShakeValuesTable();
        new (&kAnimIDInvalid_camera) tAnimID(-1, -1);
        persistentPlayerChoiceType[0] = CAMERA_ALGORITHM_CHASE_DEFAULT_3;
        persistentPlayerChoiceType[1] = CAMERA_ALGORITHM_CHASE_DEFAULT_3;
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultProportionFactor);
#ifdef SKIP_ASM
float cPIDFilter::getDefaultProportionFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultErrorHistoryFactor);
#ifdef SKIP_ASM
float cPIDFilter::getDefaultErrorHistoryFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultDerrivativeFactor);
#ifdef SKIP_ASM
float cPIDFilter::getDefaultDerrivativeFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_reset);
#ifdef SKIP_ASM
void cPIDFilter::reset(float initialValue)
{
    NextFreeIndex = 0;
    for (int i = 0; i < kHistorySize; i++) {
        InputHistory[i] = initialValue;
        ResultHistory[i] = initialValue;
        Difference[i] = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm__cCameraAlgorithm);
#ifdef SKIP_ASM
// The deleting destructors of the classes that have an inline one: bit 0 of flags frees the object.
extern "C" void cCameraAlgorithm__cCameraAlgorithm(cCameraAlgorithm* self, int flags)
{
    self->cCameraAlgorithm::~cCameraAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_snap__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::snap(int)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_snapCurrent__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::snapCurrent()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_update__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::update()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getDefaultView);
#ifdef SKIP_ASM
float cCameraAlgorithm::getDefaultView()
{
    return 0.7853982f; // 45 degrees
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getTargetPos);
#ifdef SKIP_ASM
t4Vector cCameraAlgorithm::getTargetPos()
{
    return t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getRaceCamFinalPhaseData__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData*)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_doRaceCamFinalPhase__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::doRaceCamFinalPhase(bool)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_updateAlgorithm);
#ifdef SKIP_ASM
void cCameraAlgorithm::updateAlgorithm(bool)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_notifyMoveZ__FPv);
#ifdef SKIP_ASM
void cCameraAlgorithm::notifyMoveZ(bool)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_shouldSnapOnUpdate__FPv);
#ifdef SKIP_ASM
bool cCameraAlgorithm::shouldSnapOnUpdate()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm__cBasicCameraAlgorithm);
#ifdef SKIP_ASM
extern "C" void cBasicCameraAlgorithm__cBasicCameraAlgorithm(cBasicCameraAlgorithm* self, int flags)
{
    self->cBasicCameraAlgorithm::~cBasicCameraAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_setPosition);
#ifdef SKIP_ASM
void cBasicCameraAlgorithm::setPosition(const t4Vector& pos)
{
    Position = pos;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_setPitch);
#ifdef SKIP_ASM
void cBasicCameraAlgorithm::setPitch(float pitch)
{
    Pitch = pitch;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_setHeading);
#ifdef SKIP_ASM
void cBasicCameraAlgorithm::setHeading(float heading)
{
    Heading = heading;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getPosition);
#ifdef SKIP_ASM
t4Vector cBasicCameraAlgorithm::getPosition()
{
    return Position;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getPitch);
#ifdef SKIP_ASM
float cBasicCameraAlgorithm::getPitch()
{
    return Pitch;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getHeading);
#ifdef SKIP_ASM
float cBasicCameraAlgorithm::getHeading()
{
    return Heading;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", _$_22cManualCameraAlgorithm);
#ifdef SKIP_ASM
cManualCameraAlgorithm::~cManualCameraAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", _$_22cEditorCameraAlgorithm);
#ifdef SKIP_ASM
cEditorCameraAlgorithm::~cEditorCameraAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseAlgorithm__cChaseAlgorithm);
#ifdef SKIP_ASM
extern "C" void cChaseAlgorithm__cChaseAlgorithm(cChaseAlgorithm* self, int flags)
{
    self->cChaseAlgorithm::~cChaseAlgorithm();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseAlgorithm_getTargetPos);
#ifdef SKIP_ASM
t4Vector cChaseAlgorithm::getTargetPos()
{
    return CamTargetPos;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cLookAtChaseAlgorithm_shouldSnapOnUpdate__FPv);
#ifdef SKIP_ASM
bool cLookAtChaseAlgorithm::shouldSnapOnUpdate()
{
    return DoSnap;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_update__FPv);
#ifdef SKIP_ASM
void cCameraController::update()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_setAlgorithmType);
#ifdef SKIP_ASM
void cCameraAlgorithm::setAlgorithmType(eCamAlgoType type)
{
    AlgorithmType = type;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getType);
#ifdef SKIP_ASM
eCamAlgoType cCameraAlgorithm::getType()
{
    return AlgorithmType;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getType);
#ifdef SKIP_ASM
eCamControllerType cCameraController::getType()
{
    return Type;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getBlendType);
#ifdef SKIP_ASM
eCamBlendType cCameraController::getBlendType()
{
    return BlendType;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getAlgorithmList);
#ifdef SKIP_ASM
cCameraAlgoList* cCameraController::getAlgorithmList()
{
    return AlgorithmList;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getLatestAlgoType);
#ifdef SKIP_ASM
eCamAlgoType cChaseCameraController::getLatestAlgoType()
{
    return LatestAlgoType;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getTarget);
#ifdef SKIP_ASM
cRiderCameraTarget* cChaseCameraController::getTarget()
{
    return Target;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00167FF8);
#ifdef SKIP_ASM
extern "C" void func_00167FF8()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168000);
#ifdef SKIP_ASM
extern "C" void func_00168000()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168008);
#ifdef SKIP_ASM
extern "C" void func_00168008()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168010);
#ifdef SKIP_ASM
extern "C" void func_00168010()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getPreferredChaseAlgorithm);
#ifdef SKIP_ASM
eCamAlgoType cChaseCameraController::getPreferredChaseAlgorithm()
{
    return CAMERA_ALGORITHM_CHASE_DEFAULT_3;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cManualCameraController_getManualAlgo);
#ifdef SKIP_ASM
cManualCameraAlgorithm* cManualCameraController::getManualAlgo()
{
    return ManualAlgo;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cManualCameraController_getEditorAlgo);
#ifdef SKIP_ASM
cEditorCameraAlgorithm* cManualCameraController::getEditorAlgo()
{
    return EditorAlgo;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera__cSimpleCamera);
#ifdef SKIP_ASM
extern "C" void cSimpleCamera__cSimpleCamera(cSimpleCamera* self, int flags)
{
    self->cSimpleCamera::~cSimpleCamera();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_update__FPv);
#ifdef SKIP_ASM
void cSimpleCamera::update()
{
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getFOV);
#ifdef SKIP_ASM
float cSimpleCamera::getFOV()
{
    return View;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getNear);
#ifdef SKIP_ASM
float cSimpleCamera::getNear()
{
    return Near;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getFar);
#ifdef SKIP_ASM
float cSimpleCamera::getFar()
{
    return Far;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getCamMat);
#ifdef SKIP_ASM
const t4Matrix& cSimpleCamera::getCamMat()
{
    return CamMat;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getPosition);
#ifdef SKIP_ASM
const t4Vector& cSimpleCamera::getPosition()
{
    return Pose.P;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getPose);
#ifdef SKIP_ASM
const tPose& cSimpleCamera::getPose()
{
    return Pose;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getDirection);
#ifdef SKIP_ASM
const t4Vector& cSimpleCamera::getDirection()
{
    return Direction;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setPosition);
#ifdef SKIP_ASM
void cSimpleCamera::setPosition(const t4Vector& position)
{
    Pose.P = position;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setOrientation);
#ifdef SKIP_ASM
void cSimpleCamera::setOrientation(const tQuaternion& orientation)
{
    Pose.Q = orientation;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setPose);
#ifdef SKIP_ASM
void cSimpleCamera::setPose(const tPose& pose)
{
    Pose.P = pose.P;
    Pose.Q = pose.Q;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setFOV);
#ifdef SKIP_ASM
void cSimpleCamera::setFOV(float fov)
{
    View = fov;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMaxFar);
#ifdef SKIP_ASM
void cSimpleCamera::setMaxFar(float maxFar)
{
    MaxFar = maxFar;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMinNear);
#ifdef SKIP_ASM
void cSimpleCamera::setMinNear(float minNear)
{
    MinNear = minNear;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMaxFOV);
#ifdef SKIP_ASM
void cSimpleCamera::setMaxFOV(float maxFOV)
{
    MaxView = maxFOV;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getCurrentController);
#ifdef SKIP_ASM
cCameraController* cCamera::getCurrentController()
{
    return Controller;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getManualController);
#ifdef SKIP_ASM
cManualCameraController* cCamera::getManualController()
{
    return ManualController;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getChaseController);
#ifdef SKIP_ASM
cChaseCameraController* cCamera::getChaseController()
{
    return ChaseController;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getScriptController);
#ifdef SKIP_ASM
cScriptCameraController* cCamera::getScriptController()
{
    return ScriptController;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_isStreamReady);
#ifdef SKIP_ASM
bool cCamera::isStreamReady()
{
    return bStreamIsReady;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getStreamFocusID);
#ifdef SKIP_ASM
eStreamFocusID cCamera::getStreamFocusID()
{
    return StreamFocusID;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cRiderCameraTarget_setRider);
#ifdef SKIP_ASM
void cRiderCameraTarget::setRider(cRider* rider)
{
    Rider = rider;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cRiderCameraTarget_getRider);
#ifdef SKIP_ASM
cRider* cRiderCameraTarget::getRider()
{
    return Rider;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cLookAtChaseAlgorithm_verify);
#ifdef SKIP_ASM
/** Every step ends with it: an eye that has ended up on the rider, or nowhere, starts again behind them. */
void cLookAtChaseAlgorithm::verify()
{
    t4Vector look = CamTargetPos - Position;
    float len = Vec4Length(look);
    if (len < 20.0f || len > 1.0e20f) {
        t4Vector front = Target->Rider->mMatrix.getYAxis();
        t4Vector pos = Target->getPosition();
        Position = pos - front * 200.0f + t4vect_ZAxis * 50.0f;
        CamTargetPos = pos;
        DoSnap = true;
    }
}
#endif

//99.38%
INCLUDE_ASM("camera/all_in_one_camera", func_00168298__FPv);
#ifdef SKIP_ASM
void func_00168298(void* self)
{
    __sti__all_in_one_camera_cpp(1, 0xffff);
}
#endif
