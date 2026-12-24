#include "common.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "camera/cameracontroller.h"
#include "camera/cameraalgolist.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "camera/race/racealgorithms.h"
#include "camera/cameraalgorithms.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "replay/replay.h"
#include "placementnew.h"
#include "util/cfm_sav.h"
#include "worldpainter/regiontypes.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
extern "C" void InitCamShakeValuesTable(void);
extern "C" float cPIDFilter_getDefaultProportionFactor(void);
extern "C" void* cLookAtChaseAlgorithm_verify(void* self);
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", __sti__all_in_one_camera_cpp);
#ifdef SKIP_ASM
struct sFlags_1673F8 {
    unsigned char a;
    unsigned int b : 24;
    sFlags_1673F8(int aa, int ab) : a(aa), b(ab) {}
};

struct sMatrix_1673F8 {
    float m[4][4];
    sMatrix_1673F8(const float& m00, const float& m01, const float& m02, const float& m03,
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
extern sMatrix_1673F8 CamAxisFlip;
extern sFlags_1673F8 kAnimIDInvalid_camera;



/**
 * Constructs camera/camera.cpp's static constants (its static initializer).
 *
 * Runs only when @p initialize is set and @p priority is 0xFFFF. Zeroes the 8-byte name field kNullNameField_camera,
 * builds the fourteen region-type keys kWPR_* with ids 0-13 and 56 float4 colour constants cfm_sav_*
 * (the same per-unit copies the world-painter unit's func_002BBC38 builds), sets the axis-flip matrix CamAxisFlip (rows
 * (0, 0, 1, 0), (-1, 0, 0, 0), (0, 1, 0, 0), (0, 0, 0, 1)) that CamMat is built from, fills the camera-shake table
 * (InitCamShakeValuesTable), builds the key kAnimIDInvalid_camera with id -1, and sets both views'
 * persistentPlayerChoiceType to 61 (0x3D, no choice). func_00168298 calls it from the constructor table.
 *
 * @param initialize  nonzero to construct (nothing is done for 0)
 * @param priority  the init priority; only 0xFFFF does anything
 */
extern "C" void __sti__all_in_one_camera_cpp(int initialize, int priority)
{
    if (priority == DEFAULT_INIT_PRIORITY && initialize != 0) {
        CFM_SAV_CONSTRUCT(camera);
        kNullNameField_camera_word1 = 0;
        kNullNameField_camera = 0;
        WPR_CONSTRUCT(camera);
        new (&CamAxisFlip) sMatrix_1673F8(0.0f, 0.0f, 1.0f, 0.0f,
                                         -1.0f, 0.0f, 0.0f, 0.0f,
                                         0.0f, 1.0f, 0.0f, 0.0f,
                                         0.0f, 0.0f, 0.0f, 1.0f);
        InitCamShakeValuesTable();
        new (&kAnimIDInvalid_camera) sFlags_1673F8(-1, -1);
        persistentPlayerChoiceType[0] = 61;
        persistentPlayerChoiceType[1] = 61;
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultProportionFactor);
#ifdef SKIP_ASM
/**
 * Returns 0.1f, the value cLookAtChaseAlgorithm_cLookAtChaseAlgorithm first stores in TurningPIDFilter's
 * ProportionFactor.
 *
 * @return 0.1f
 */
float cPIDFilter::getDefaultProportionFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultErrorHistoryFactor);
#ifdef SKIP_ASM
/**
 * Returns 0.1f, the value cLookAtChaseAlgorithm_cLookAtChaseAlgorithm first stores in TurningPIDFilter's
 * ErrorHistoryFactor.
 *
 * @return 0.1f
 */
float cPIDFilter::getDefaultErrorHistoryFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_getDefaultDerrivativeFactor);
#ifdef SKIP_ASM
/**
 * Returns 0.1f, the value cLookAtChaseAlgorithm_cLookAtChaseAlgorithm first stores in TurningPIDFilter's
 * DerrivativeFactor.
 *
 * @return 0.1f
 */
float cPIDFilter::getDefaultDerrivativeFactor()
{
    return 0.1f;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cPIDFilter_reset);
#ifdef SKIP_ASM
/**
 * Resets the PID filter: InputHistory and ResultHistory all @p value, Difference and NextFreeIndex 0.
 *
 * @param value  the starting input and result
 */
void cPIDFilter::reset(float value)
{
    int i;
    NextFreeIndex = 0;
    for (i = 0; i < 5; i++) {
        InputHistory[i] = value;
        ResultHistory[i] = value;
        Difference[i] = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm__cCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a camera algorithm base: restores cCameraAlgorithm's vtable (cCameraAlgorithm_vtbl) and frees the object when bit 0
 * of @p flags is set (operator delete).
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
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
/**
 * Does nothing: cCameraAlgorithm's default for vtable slot 3, which cLookAtChaseAlgorithm_snap overrides.
 */
void cCameraAlgorithm::snap(int)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_snapCurrent__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cCameraAlgorithm's default for vtable slot 4, which cLookAtChaseAlgorithm_snapCurrent overrides.
 */
void cCameraAlgorithm::snapCurrent()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cCameraAlgorithm's default for vtable slot 5, which the chase algorithms' update functions (e.g.
 * cIdleChaseAlgorithm_update) override.
 */
void cCameraAlgorithm::update()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getDefaultView);
#ifdef SKIP_ASM
/**
 * Returns the default field of view of a camera algorithm: pi/4.
 *
 * @return pi/4 (45 degrees)
 */
float cCameraAlgorithm::getDefaultView()
{
    return 0.7853982f;
}
#endif


//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getTargetPos);
#ifdef SKIP_ASM
/**
 * Returns t4vect_Zero: cCameraAlgorithm's default for vtable slot 6, which cChaseAlgorithm::getTargetPos overrides.
 *
 * @return t4vect_Zero (through the hidden return slot)
 */
t4Vector cCameraAlgorithm::getTargetPos()
{
    return t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getRaceCamFinalPhaseData__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cCameraAlgorithm's default for vtable slot 7 (no class in the camera unit overrides it).
 */
void cCameraAlgorithm::getRaceCamFinalPhaseData(cRaceCamFinalPhaseData*)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_doRaceCamFinalPhase__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: cCameraAlgorithm's default for vtable slot 8, which cLookAtChaseAlgorithm_doRaceCamFinalPhase
 * overrides.
 */
void cCameraAlgorithm::doRaceCamFinalPhase(bool)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_updateAlgorithm);
#ifdef SKIP_ASM
/**
 * Base updateAlgorithm: just calls the algorithm's update (virtual slot 5). On Tour's takes a bool ignoreCollisions.
 */
void cCameraAlgorithm::updateAlgorithm(bool)
{
    update();
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_notifyMoveZ__FPv);
#ifdef SKIP_ASM
/**
 * Default handler for the camera having moved vertically: does nothing.
 *
 * Empty base-class virtual; the On Tour flag argument (didMoveZ) is unused, so the C omits it.
 */
void cCameraAlgorithm::notifyMoveZ(bool)
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_shouldSnapOnUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Returns 0 (false): cCameraAlgorithm's default for vtable slot 11, which cLookAtChaseAlgorithm_shouldSnapOnUpdate__FPv
 * overrides.
 *
 * @return 0
 */
bool cCameraAlgorithm::shouldSnapOnUpdate()
{
    return false;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm__cBasicCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a basic camera algorithm: restores the base vtable cCameraAlgorithm_vtbl.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object (operator delete)
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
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
/**
 * Sets Position: a 16-byte copy of *@p position.
 *
 * @param basicCameraAlgorithm  the algorithm
 * @param position  the new position
 */
void cBasicCameraAlgorithm::setPosition(const t4Vector& position)
{
    Position = position;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_setPitch);
#ifdef SKIP_ASM
/**
 * Sets the camera algorithm's pitch (Pitch).
 *
 * @param fparg0  the new pitch (radians)
 */
void cBasicCameraAlgorithm::setPitch(float fparg0)
{
    Pitch = fparg0;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_setHeading);
#ifdef SKIP_ASM
/**
 * Sets the camera algorithm's heading (Heading).
 *
 * @param fparg0  the new heading (radians)
 */
void cBasicCameraAlgorithm::setHeading(float fparg0)
{
    Heading = fparg0;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getPosition);
#ifdef SKIP_ASM
/**
 * Returns Position by value: copies it into @p outPosition.
 *
 * @param outPosition  the hidden return slot
 * @param algorithm  the algorithm (a cBasicCameraAlgorithm)
 * @return @p outPosition
 */
extern "C" t4Vector* cBasicCameraAlgorithm_getPosition(t4Vector* outPosition, cBasicCameraAlgorithm* algorithm)
{
    *outPosition = algorithm->Position;
    return outPosition;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getPitch);
#ifdef SKIP_ASM
/**
 * Returns the camera algorithm's pitch (Pitch).
 *
 * @return the pitch (radians)
 */
float cBasicCameraAlgorithm::getPitch()
{
    return (Pitch);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cBasicCameraAlgorithm_getHeading);
#ifdef SKIP_ASM
/**
 * Returns the camera algorithm's heading (Heading).
 *
 * @return the heading (radians)
 */
float cBasicCameraAlgorithm::getHeading()
{
    return (Heading);
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", _$_22cManualCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a manual camera algorithm (the class adds no fields; the cCameraAlgorithm part frees it when asked).
 */
cManualCameraAlgorithm::~cManualCameraAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", _$_22cEditorCameraAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys an editor camera algorithm (the class adds no fields; the cCameraAlgorithm part frees it when asked).
 */
cEditorCameraAlgorithm::~cEditorCameraAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseAlgorithm__cChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a chase camera algorithm: restores the base vtable cCameraAlgorithm_vtbl.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object (operator delete)
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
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
/**
 * Returns the chase algorithm's target position (CamTargetPos).
 *
 * The result goes through the hidden t4Vector return slot (a0); the algorithm itself comes second (a1).
 *
 * @return a copy of CamTargetPos (+0x20)
 */
t4Vector cChaseAlgorithm::getTargetPos()
{
    return CamTargetPos;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cLookAtChaseAlgorithm_shouldSnapOnUpdate__FPv);
#ifdef SKIP_ASM
/**
 * Tells whether the look-at chase algorithm should snap on its next update.
 *
 * @return the DoSnap flag
 */
bool cLookAtChaseAlgorithm::shouldSnapOnUpdate()
{
    return DoSnap;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_update__FPv);
#ifdef SKIP_ASM
/**
 * Does nothing: the camera controller's update has an empty body.
 */
void cCameraController::update()
{
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_setAlgorithmType);
#ifdef SKIP_ASM
/**
 * Sets the camera algorithm's type (AlgorithmType).
 *
 * @param algoType  the new type (an eCamAlgoType)
 */
void cCameraAlgorithm::setAlgorithmType(eCamAlgoType algoType)
{
    AlgorithmType = algoType;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraAlgorithm_getType);
#ifdef SKIP_ASM
/**
 * Returns the camera algorithm's type (AlgorithmType).
 *
 * @return the type (an eCamAlgoType)
 */
int cCameraAlgorithm::getType()
{
    return (AlgorithmType);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getType);
#ifdef SKIP_ASM
/**
 * Returns the camera controller's Type.
 *
 * @return the type (an eCamControllerType)
 */
int cCameraController::getType()
{
    return Type;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getBlendType);
#ifdef SKIP_ASM
/**
 * Returns the controller's BlendType.
 *
 * Declared on cChaseCameraController but reads the field every cCameraController has.
 *
 * @return BlendType (an eCamBlendType)
 */
int cCameraController::getBlendType()
{
    return (BlendType);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCameraController_getAlgorithmList);
#ifdef SKIP_ASM
/**
 * Returns the controller's AlgorithmList.
 *
 * Declared on cChaseCameraController but reads the field every cCameraController has.
 *
 * @return AlgorithmList (a cCameraAlgoList pointer, returned as int)
 */
cCameraAlgoList* cCameraController::getAlgorithmList()
{
    return AlgorithmList;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getLatestAlgoType);
#ifdef SKIP_ASM
/**
 * Returns LatestAlgoType, the type of the algorithm cChaseCameraController_addAlgorithm added last.
 *
 * @return the algorithm type (an eCamAlgoType)
 */
int cChaseCameraController::getLatestAlgoType()
{
    return (LatestAlgoType);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getTarget);
#ifdef SKIP_ASM
/**
 * Returns Target, the camera target the chase controller follows.
 *
 * @return the target (a cRiderCameraTarget*)
 */
cRiderCameraTarget* cChaseCameraController::getTarget()
{
    return Target;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00167FF8);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_00167FF8(void) {

}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168000);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_00168000(void) {

}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168008);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_00168008(void) {

}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", func_00168010);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_00168010(void) {

}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cChaseCameraController_getPreferredChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Returns 61 (0x3D, the "no algorithm" eCamAlgoType that cChaseCameraController_switchCamera_HardReset stores).
 *
 * @return 61
 */
int cChaseCameraController::getPreferredChaseAlgorithm() {
    return 61;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cManualCameraController_getManualAlgo);
#ifdef SKIP_ASM
/**
 * Returns the manual camera controller's manual algorithm (+0x18, the "Manual Cam Algo" its constructor creates).
 *
 * @return the algorithm (a cManualCameraAlgorithm*)
 */
cManualCameraAlgorithm* cManualCameraController::getManualAlgo()
{
    return ManualAlgo;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cManualCameraController_getEditorAlgo);
#ifdef SKIP_ASM
/**
 * Returns the manual camera controller's editor algorithm (+0x1C, the "Editor Cam Algo" its constructor creates).
 *
 * @return the algorithm (a cEditorCameraAlgorithm*)
 */
cEditorCameraAlgorithm* cManualCameraController::getEditorAlgo()
{
    return EditorAlgo;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera__cSimpleCamera);
#ifdef SKIP_ASM
/**
 * Destroys a simple camera: restores its vtable pointer, then frees the object when asked to.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
// deleting destructor: reset the vtable, free when bit 0 of flags is set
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
/**
 * Rebuilds the camera matrix from the pose (cSimpleCamera_updateCamMat).
 */
void cSimpleCamera::update()
{
    updateCamMat();
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getFOV);
#ifdef SKIP_ASM
/**
 * Returns the camera's field of view (View).
 *
 * @return the field of view (radians)
 */
float cSimpleCamera::getFOV()
{
    return View;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getNear);
#ifdef SKIP_ASM
/**
 * Returns Near, the near plane distance.
 *
 * @return the near distance
 */
float cSimpleCamera::getNear()
{
    return (Near);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getFar);
#ifdef SKIP_ASM
/**
 * Returns Far, the far plane distance.
 *
 * @return the far distance
 */
float cSimpleCamera::getFar()
{
    return (Far);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getCamMat);
#ifdef SKIP_ASM
/**
 * Returns the address of CamMat (camera + 0x40).
 *
 * @param camera  the camera's address (a cSimpleCamera)
 * @return the matrix's address
 */
extern "C" int cSimpleCamera_getCamMat(int camera) {
    return camera + 0x40;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getPosition);
#ifdef SKIP_ASM
/**
 * Returns the address of Pose (camera + 0x20), whose position comes first.
 *
 * @param camera  the camera's address (a cSimpleCamera)
 * @return the pose's address
 */
extern "C" int cSimpleCamera_getPosition(int camera) {
    return camera + 0x20;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getPose);
#ifdef SKIP_ASM
/**
 * Returns the address of Pose (camera + 0x20).
 *
 * @param camera  the camera's address (a cSimpleCamera)
 * @return the pose's address
 */
extern "C" int cSimpleCamera_getPose(int camera) {
    return camera + 0x20;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_getDirection);
#ifdef SKIP_ASM
/**
 * Returns the address of Direction (camera + 0x80).
 *
 * @param camera  the camera's address (a cSimpleCamera)
 * @return the direction's address
 */
extern "C" int cSimpleCamera_getDirection(int camera) {
    return camera + 0x80;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setPosition);
#ifdef SKIP_ASM
/**
 * Sets Pose's position: a 16-byte copy of *@p position.
 *
 * @param simpleCamera  the camera
 * @param position  the new position
 */
void cSimpleCamera::setPosition(const t4Vector& position)
{
    Pose.P = position;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setOrientation);
#ifdef SKIP_ASM
/**
 * Sets Pose's rotation quaternion (Pose.Q): a 16-byte copy of *@p orientation.
 *
 * @param simpleCamera  the camera
 * @param orientation  the new quaternion
 */
void cSimpleCamera::setOrientation(const t4Vector* orientation)
{
    Pose.Q = *orientation;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setPose);
#ifdef SKIP_ASM
/**
 * Sets Pose: copies the position (+0x0) and the quaternion (+0x10) of @p pose.
 *
 * @param simpleCamera  the camera
 * @param pose  the new pose (a tPose)
 */
void cSimpleCamera::setPose(const tPose& pose)
{
    Pose.P = pose.P;
    Pose.Q = pose.Q;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setFOV);
#ifdef SKIP_ASM
/**
 * Sets the camera's field of view (View).
 *
 * @param fov  the new field of view (radians)
 */
void cSimpleCamera::setFOV(float fov)
{
    View = fov;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMaxFar);
#ifdef SKIP_ASM
/**
 * Sets MaxFar, the upper limit for Near and Far.
 *
 * @param fparg0  the new limit
 */
void cSimpleCamera::setMaxFar(float fparg0)
{
    MaxFar = fparg0;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMinNear);
#ifdef SKIP_ASM
/**
 * Sets MinNear, the lower limit for Near and Far.
 *
 * @param fparg0  the new limit
 */
void cSimpleCamera::setMinNear(float fparg0)
{
    MinNear = fparg0;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cSimpleCamera_setMaxFOV);
#ifdef SKIP_ASM
/**
 * Sets MaxView, the upper limit for the field of view.
 *
 * @param fparg0  the new limit (radians)
 */
void cSimpleCamera::setMaxFOV(float fparg0)
{
    MaxView = fparg0;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getCurrentController);
#ifdef SKIP_ASM
/**
 * Returns Controller, the controller currently driving the camera.
 *
 * @return the controller (a cCameraController*)
 */
cCameraController* cCamera::getCurrentController()
{
    return Controller;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getManualController);
#ifdef SKIP_ASM
/**
 * Returns the camera's manual controller (ManualController).
 *
 * @return the manual controller
 */
cManualCameraController* cCamera::getManualController()
{
    return ManualController;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getChaseController);
#ifdef SKIP_ASM
/**
 * Returns the camera's chase controller (ChaseController).
 *
 * @return the chase controller
 */
cChaseCameraController* cCamera::getChaseController()
{
    return ChaseController;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getScriptController);
#ifdef SKIP_ASM
/**
 * Returns the camera's script controller (ScriptController).
 *
 * @return the script controller
 */
cScriptCameraController* cCamera::getScriptController()
{
    return ScriptController;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_isStreamReady);
#ifdef SKIP_ASM
/**
 * Returns bStreamIsReady, which cCamera_updateStreamFocus sets.
 *
 * @return nonzero when the camera's stream is ready
 */
int cCamera::isStreamReady()
{
    return (bStreamIsReady);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cCamera_getStreamFocusID);
#ifdef SKIP_ASM
/**
 * Returns StreamFocusID (0 for view 0, 1 for view 1, -1 before cCamera_init).
 *
 * @return the stream focus id (an eStreamFocusID)
 */
int cCamera::getStreamFocusID()
{
    return (StreamFocusID);
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cRiderCameraTarget_setRider);
#ifdef SKIP_ASM
/**
 * Sets the camera target's Rider (+0x4).
 *
 * @param rider  the rider
 */
void cRiderCameraTarget::setRider(cRider* rider)
{
    Rider = rider;
}
#endif
//100%
INCLUDE_ASM("camera/all_in_one_camera", cRiderCameraTarget_getRider);
#ifdef SKIP_ASM
/**
 * Returns the camera target's Rider.
 *
 * @return the rider
 */
cRider* cRiderCameraTarget::getRider()
{
    return Rider;
}
#endif

//100%
INCLUDE_ASM("camera/all_in_one_camera", cLookAtChaseAlgorithm_verify);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.



/**
 * Puts the eye back behind the target when it is too close to or too far from it.
 *
 * When the distance from Position to CamTargetPos is under 20 or over 1e20, CamTargetPos becomes the target's position
 * (Target virtual slot 1, cRiderCameraTarget_getPosition), Position becomes that position minus 200 times the front
 * row of the Rider's mMatrix (mMatrix.row[1]), plus 50 up (t4vect_ZAxis), and DoSnap is set.
 */
// cLookAtChaseAlgorithm::verify(void): if the camera is closer to / farther from its target than the
// allowed range, snap it back behind the target.
void cLookAtChaseAlgorithm::verify()
{
    t4Vector eyeToTarget = Vec4Sub(CamTargetPos, Position);
    float len = Vec4Length(eyeToTarget);
    if (len < 20.0f || len > 1.0e20f) {
        cRiderCameraTarget* riderTarget = Target;
        t4Vector x = riderTarget->Rider->mMatrix.row[1];
        t4Vector targetPos = riderTarget->getPosition();
        int one = 1;
        float liftHeight = 50.0f;
        t4Vector np = Vec4Add(Vec4SubVolatile(targetPos, Vec4Scale(x, 200.0f)), Vec4ScaleOffsettable(&t4vect_ZAxis,
                liftHeight));
        Position = np;
        CamTargetPos = targetPos;
        DoSnap = one;
    }
}
#endif

extern "C" void __sti__all_in_one_camera_cpp(int, int);

//99.38%
INCLUDE_ASM("camera/all_in_one_camera", func_00168298__FPv);
#ifdef SKIP_ASM
/**
 * Runs the camera unit's static initializer __sti__all_in_one_camera_cpp(1, 0xFFFF): a global constructor entry.
 */
void func_00168298(void* self)
{
    __sti__all_in_one_camera_cpp(1, 0xffff);
}
#endif
