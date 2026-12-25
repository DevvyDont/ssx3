#include "common.h"
#include "bx/memnew.h"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/cameracontroller.h"
#include "camera/race/allspinchasealgo.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racealgorithms.h"
#include "camera/race/racecontroller.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/trigger/triggeralgorithms.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "replay/replay.h"
#include "visualfx/splashfx.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

const unsigned int kAllocFlags = 0x20000000; // for cMemMan_alloc, which does not look at this bit

//100%
INCLUDE_ASM("camera/cameracontroller", __17cCameraControllerP7cCamera);
#ifdef SKIP_ASM
cCameraController::cCameraController(cCamera* camera)
{
    AlgorithmList = new ("Algorithm List", kAllocFlags, 0) cCameraAlgoList;
    Camera = camera;
    Input = 0;
    Type = CAMERA_CONTROLLER_GENERIC;
    BlendType = CAMERA_BLEND_NORMAL;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", _$_17cCameraController);
#ifdef SKIP_ASM
cCameraController::~cCameraController()
{
    if (AlgorithmList)
        delete AlgorithmList;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", snap__17cCameraControlleri);
#ifdef SKIP_ASM
/** Puts the camera where it wants to be, without gliding there. */
void cCameraController::snap(int subjectID)
{
    for (cCameraAlgoListNode* algoNode = AlgorithmList->Head; algoNode != 0; algoNode = algoNode->Next)
        algoNode->Algorithm->snap(subjectID);
    Camera->snapResultAlgorithm();
    cSplashManager::CameraSnapped(Camera);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", snapCurrent__17cCameraController);
#ifdef SKIP_ASM
void cCameraController::snapCurrent()
{
    for (cCameraAlgoListNode* algoNode = AlgorithmList->Head; algoNode != 0; algoNode = algoNode->Next)
        algoNode->Algorithm->snapCurrent();
    Camera->snapResultAlgorithm();
    cSplashManager::CameraSnapped(Camera);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", clearAlgorithms__17cCameraController);
#ifdef SKIP_ASM
void cCameraController::clearAlgorithms()
{
    AlgorithmList->removeAll();
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", __23cManualCameraControllerP7cCamera);
#ifdef SKIP_ASM
cManualCameraController::cManualCameraController(cCamera* camera) : cCameraController(camera)
{
    Type = CAMERA_CONTROLLER_MANUAL;
    ManualAlgo = new ("Manual Cam Algo", kAllocFlags, 0) cManualCameraAlgorithm;
    EditorAlgo = new ("Editor Cam Algo", kAllocFlags, 0) cEditorCameraAlgorithm;
    setCurrentAlgorithmType(CAMERA_ALGORITHM_MANUAL);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", _$_23cManualCameraController);
#ifdef SKIP_ASM
cManualCameraController::~cManualCameraController()
{
    if (ManualAlgo)
        delete ManualAlgo;
    if (EditorAlgo)
        delete EditorAlgo;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", snap__23cManualCameraControlleri);
#ifdef SKIP_ASM
void cManualCameraController::snap(int subjectID)
{
    cCameraController::snap(subjectID);
    ManualAlgo->snap(subjectID);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", snapCurrent__23cManualCameraController);
#ifdef SKIP_ASM
void cManualCameraController::snapCurrent()
{
    cCameraController::snapCurrent();
    ManualAlgo->snapCurrent();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", addAlgorithm__23cManualCameraControllerP16cCameraAlgorithmb);
#ifdef SKIP_ASM
void cManualCameraController::addAlgorithm(cCameraAlgorithm* algo, bool deleteAlgorithmOnDestruction)
{
    clearAlgorithms();
    AlgorithmList->insert(algo, 1.0f, deleteAlgorithmOnDestruction);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", setCurrentAlgorithmType__23cManualCameraController12eCamAlgoType);
#ifdef SKIP_ASM
void cManualCameraController::setCurrentAlgorithmType(eCamAlgoType type)
{
    switch (type) {
    case CAMERA_ALGORITHM_EDITOR:
        addAlgorithm(EditorAlgo, false);
        break;
    case CAMERA_ALGORITHM_MANUAL:
        addAlgorithm(ManualAlgo, false);
        break;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", getCurrentAlgorithmType__23cManualCameraController);
#ifdef SKIP_ASM
eCamAlgoType cManualCameraController::getCurrentAlgorithmType()
{
    return AlgorithmList->Head->Algorithm->AlgorithmType;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", update__23cManualCameraController);
#ifdef SKIP_ASM
void cManualCameraController::update()
{
    AlgorithmList->Head->Algorithm->update();
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", shouldDoExtraGroundTest__22cChaseCameraController);
#ifdef SKIP_ASM
/** A replay's camera may stand where the race's never is, with a hill between it and the rider. */
bool cChaseCameraController::shouldDoExtraGroundTest()
{
    bool doTest = false;
    if (CamSwitchRecord.IsInReplay) {
        if (CamSwitchRecord.LatestReplayType != CAMERA_ALGORITHM_WEBCAM)
            doTest = CamSwitchRecord.LatestReplayType != CAMERA_ALGORITHM_CHASE_DEFAULT_2;
    }
    return doTest;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cChaseCameraController_createChaseAlgorithmCut);
#ifdef SKIP_ASM
void cChaseCameraController::createChaseAlgorithmCut(eCamAlgoType type, cCTAction* action)
{
    createChaseAlgorithmBlend(type, action, 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cChaseCameraController_createChaseAlgorithmBlend);
#ifdef SKIP_ASM
/**
 * Makes the camera of a type and blends to it; a replay always cuts. Most of EA's types have no camera of their own any
 * more and get the normal one. A type without one here (CHASE_SUPERPIPE, or one not listed) crashes.
 */
void cChaseCameraController::createChaseAlgorithmBlend(eCamAlgoType type, cCTAction* action, float blendRate)
{
    cChaseAlgorithm* algo = 0;
    if (CamSwitchRecord.IsInReplay)
        blendRate = 1.0f;
    switch (type) {
    case CAMERA_ALGORITHM_TRIGGER_BOUNDED: {
        cCTActionBoundedCam* boundAction = static_cast<cCTActionBoundedCam*>(action);
        if (!SSXApp->Game->Replay->isPlayback() && boundAction->BoundObj->Type == eCTBoundObjLine) {
            // A line is a superpipe's axis.
            cCTBoundObjLine* line = static_cast<cCTBoundObjLine*>(boundAction->BoundObj);
            algo = new ("SUPERPIPE Chase Camera Algorithm", kAllocFlags, 0)
                cSUPERPIPEChaseAlgorithm(line->worldPoint1(), line->worldPoint2());
            break;
        }
        algo = new ("Bounded Camera Algorithm", kAllocFlags, 0) cBoundedAlgorithm;
        static_cast<cBoundedAlgorithm*>(algo)->BoundAction = boundAction;
        break;
    }
    case CAMERA_ALGORITHM_TRIGGER_SPLINE: {
        cCTActionSpline* splineAction = static_cast<cCTActionSpline*>(action);
        cCTSpline* spline = splineAction->Spline;
        algo = new ("Spline Camera Algorithm", kAllocFlags, 0)
            cSplineCamAlgorithm(spline->worldPoint(0), spline->worldPoint(1), spline->worldPoint(2),
                                spline->worldPoint(3), splineAction->Time, splineAction->LeadDistance,
                                splineAction->HeightOffset, splineAction->FieldOfView);
        break;
    }
    case CAMERA_ALGORITHM_CHASE_IDLE:
        algo = new ("Idle Chase Camera Algorithm", kAllocFlags, 0) cIdleChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MID_RIGHT:
        algo = new ("Mid Right Chase Camera Algorithm", kAllocFlags, 0) cMidRightChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MID_LEFT:
        algo = new ("Mid Left Chase Camera Algorithm", kAllocFlags, 0) cMidLeftChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MANUAL:
        algo = new ("Manual Chase Camera Algorithm", kAllocFlags, 0) cManualChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_LAZY:
        algo = new ("Lazy Chase Camera Algorithm", kAllocFlags, 0) cLazyChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_N:
        algo = new ("Direction N Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_N);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NW:
        algo = new ("Direction NW Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_NW);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_W:
        algo = new ("Direction W Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_W);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SW:
        algo = new ("Direction SW Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_SW);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_S:
        algo = new ("Direction S Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_S);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SE:
        algo = new ("Direction SE Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_SE);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_E:
        algo = new ("Direction E Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_E);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NE:
        algo = new ("Direction NE Chase Camera Algorithm", kAllocFlags, 0)
            cDirectionChaseAlgorithm(cDirectionChaseAlgorithm::DIR_NE);
        break;
    case CAMERA_ALGORITHM_CHASE_LOOKBACK:
        algo = new ("Look Back Chase Camera Algorithm", kAllocFlags, 0) cLookBackChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MATRIX:
        algo = new ("Matrix Chase Camera Algorithm", kAllocFlags, 0) cMatrixChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR_RIGHT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_RIGHT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT_RIGHT: {
        float angle = (float)(type - CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT) * 0.7853982f;
        algo = new ("Relative Chase Camera Algorithm", kAllocFlags, 0) cRelativeChaseAlgorithm(angle);
        algo->AlgorithmType = type;
        break;
    }
    case CAMERA_ALGORITHM_CHASE_NEAR:
    case CAMERA_ALGORITHM_CHASE_DEFAULT_2:
        algo = new ("DEFAULT_2 Chase Camera Algorithm", kAllocFlags, 0) cDEFAULT_2ChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_FAR:
    case CAMERA_ALGORITHM_CHASE_DEFAULT_4:
        algo = new ("DEFAULT_4 Chase Camera Algorithm", kAllocFlags, 0) cDEFAULT_4ChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MID:
    case CAMERA_ALGORITHM_CHASE_FIRST_PERSON:
    case CAMERA_ALGORITHM_CHASE_HALFPIPE:
    case CAMERA_ALGORITHM_CHASE_TIGHT:
    case CAMERA_ALGORITHM_CHASE_SLOPE_STYLE:
    case CAMERA_ALGORITHM_CHASE_TRICKY:
    case CAMERA_ALGORITHM_CHASE_MID_FOV:
    case CAMERA_ALGORITHM_CHASE_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_VERY_FAR:
    case CAMERA_ALGORITHM_CHASE_BOOT_LEFT:
    case CAMERA_ALGORITHM_CHASE_BOOT_RIGHT:
    case CAMERA_ALGORITHM_CHASE_PAUL_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_LARRY_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_DYNAMIC_LARRY_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_DYNAMIC_PAUL_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_DYNAMIC_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_HIGH_STUBBORN:
    case CAMERA_ALGORITHM_CHASE_ARA1:
    case CAMERA_ALGORITHM_CHASE_ASS1:
    case CAMERA_ALGORITHM_CHASE_ABA1:
    case CAMERA_ALGORITHM_CHASE_ABC1:
    case CAMERA_ALGORITHM_CHASE_BRA2:
    case CAMERA_ALGORITHM_CHASE_BHP1:
    case CAMERA_ALGORITHM_CHASE_CRA3:
    case CAMERA_ALGORITHM_CHASE_CHP2:
    case CAMERA_ALGORITHM_CHASE_CBA2:
    case CAMERA_ALGORITHM_CHASE_DRA4:
    case CAMERA_ALGORITHM_CHASE_DBC2:
    case CAMERA_ALGORITHM_CHASE_DSS2:
    case CAMERA_ALGORITHM_CHASE_ERA5:
    case CAMERA_ALGORITHM_CHASE_ESS3:
    case CAMERA_ALGORITHM_CHASE_EBA3:
    case CAMERA_ALGORITHM_CHASE_EHP3:
    case CAMERA_ALGORITHM_CHASE_EBC3:
    case CAMERA_ALGORITHM_CHASE_DEFAULT_1:
    case CAMERA_ALGORITHM_CHASE_DEFAULT_3:
    case CAMERA_ALGORITHM_CHASE_DEFAULT_5:
    case CAMERA_ALGORITHM_CHASE_SAFE_LOW:
    case CAMERA_ALGORITHM_CHASE_SAFE_HIGH:
    case CAMERA_ALGORITHM_CHASE_REPLAY:
        algo = new ("DEFAULT_3 Chase Camera Algorithm", kAllocFlags, 0) cDEFAULT_3ChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_SPOKE:
        algo = new ("SPOKE Chase Camera Algorithm", kAllocFlags, 0) cSPOKEChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_SUPERPIPE:
        algo = 0;
        break;
    case CAMERA_ALGORITHM_CHASE_POST_RACE_1:
        algo = new ("POST_RACE_1 Chase Camera Algorithm", kAllocFlags, 0) cPOST_RACE_1ChaseAlgorithm(Target);
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_RIGHT:
        algo = new ("Relative Chase Camera Algorithm", kAllocFlags, 0) cRelativeChaseAlgorithm(-0.3926991f);
        algo->AlgorithmType = type;
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_LEFT:
        algo = new ("Relative Chase Camera Algorithm", kAllocFlags, 0) cRelativeChaseAlgorithm(0.3926991f);
        algo->AlgorithmType = type;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_RIGHT:
        algo = new ("Relative Chase Camera Algorithm", kAllocFlags, 0) cRelativeChaseAlgorithm(-2.3561945f);
        algo->AlgorithmType = type;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_LEFT:
        algo = new ("Relative Chase Camera Algorithm", kAllocFlags, 0) cRelativeChaseAlgorithm(2.3561945f);
        algo->AlgorithmType = type;
        break;
    }
    algo->setTarget(Target);
    addAlgorithm(algo, blendRate);
    algo->snapCurrent();
}
#endif
