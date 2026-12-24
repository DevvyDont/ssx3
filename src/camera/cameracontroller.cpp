#include "common.h"
#include "camera/cameracontroller.h"
#include "camera/race/racecontroller.h"
#include "camera/cameraalgolist.h"
#include "camera/cameraalgorithms.h"
#include "camera/camera.h"
#include "visualfx/splashfx.h"
#include "bx/memnew.h"
#include "camera/trigger/cameratriggeractions.h"
#include "bx/math3d.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "camera/trigger/triggeralgorithms.h"
#include "replay/replay.h"
#include "camera/race/allspinchasealgo.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racealgorithms.h"
#include "placementnew.h"

//100%
INCLUDE_ASM("camera/cameracontroller", cCameraController_cCameraController);
#ifdef SKIP_ASM
/**
 * Constructs the camera controller base for a camera, with an empty algorithm list and no input.
 *
 * After cCameraController's vtable, allocates the 8-byte "Algorithm List" (AlgorithmList), stores @p camera and
 * zeroes Input, Type and BlendType.
 *
 * @param camera  the owning cCamera
 */
cCameraController::cCameraController(cCamera* camera)
{
    AlgorithmList = new ("Algorithm List", 0x20000000, 0) cCameraAlgoList;
    Camera = camera;
    Input = 0;
    Type = 0;
    BlendType = 0;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", _$_17cCameraController);
#ifdef SKIP_ASM
/**
 * Destroys a camera controller: deletes its algorithm list, then frees the controller when asked to.
 *
 * Restores cCameraController's vtable and destroys AlgorithmList (flags 3) when it is set.
 */
cCameraController::~cCameraController()
{
    void* algoList = AlgorithmList;
    if (algoList != 0) {
        delete (cCameraAlgoList*)algoList;
    }
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cCameraController_snap);
#ifdef SKIP_ASM
// PORT: the unit declares cCameraController_snap(void* self), but the body takes a
// second argument (callers pass it in $5); the real body is bound by asm label.

/**
 * Snaps every camera algorithm in the controller's list to a subject, then snaps the camera's result algorithm.
 *
 * Calls each algorithm's snap virtual (slot 3) with @p subjectID, walking AlgorithmList, then
 * cCamera_snapResultAlgorithm__FPv (On Tour cCamera::snapResultAlgorithm) and cSplashManager_CameraSnapped (On Tour
 * cSplashManager::CameraSnapped) on Camera (+0x10).
 *
 * @param subjectID  the subject (rider index) to snap to
 */
void cCameraController::snap(int subjectID)
{
    for (cCameraAlgoListNode* n = AlgorithmList->Head; n != 0; n = n->Next)
    {
        n->Algorithm->snap(subjectID);
    }
    Camera->snapResultAlgorithm();
    cSplashManager::CameraSnapped(Camera);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cCameraController_snapCurrent);
#ifdef SKIP_ASM
struct sCamCtrlNodeB {
    void* obj;           // 0x0
    char pad_0x04[0x10];
    sCamCtrlNodeB* next; // 0x14
};


/**
 * Snaps every camera algorithm in the controller's list to its current subject, then snaps the result algorithm.
 *
 * Calls each algorithm's snapCurrent virtual (slot 4), walking AlgorithmList (+0x8), then cCamera_snapResultAlgorithm__FPv
 * (On Tour cCamera::snapResultAlgorithm) and cSplashManager_CameraSnapped (On Tour cSplashManager::CameraSnapped) on Camera (+0x10).
 */
void cCameraController::snapCurrent()
{
    for (sCamCtrlNodeB* n = *(sCamCtrlNodeB**)AlgorithmList; n != 0; n = n->next)
    {
        cCameraAlgorithm* obj = (cCameraAlgorithm*)n->obj;
        obj->snapCurrent();
    }
    Camera->snapResultAlgorithm();
    cSplashManager::CameraSnapped(Camera);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cCameraController_clearAlgorithms__FPv);
#ifdef SKIP_ASM
/**
 * Removes every algorithm from the controller's algorithm list, deleting the ones the list owns.
 *
 * Calls cCameraAlgoList_removeAll on the list that AlgorithmList (+0x8) points to.
 */
void cCameraController::clearAlgorithms()
{
    AlgorithmList->removeAll();
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_cManualCameraController);
#ifdef SKIP_ASM
extern "C" void cManualCameraController_setCurrentAlgorithmType(cManualCameraController* self, int msg);

/**
 * Constructs a manual camera controller with its own manual and editor camera algorithms, starting in the
 * manual one.
 *
 * After the cCameraController constructor and cManualCameraController's vtable, sets Type to 1, allocates the
 * 0x40-byte "Manual Cam Algo" (ManualAlgo) and "Editor Cam Algo" (EditorAlgo) and selects algorithm type 0x51 with
 * setCurrentAlgorithmType().
 *
 * @param camera  the owning cCamera
 */
cManualCameraController::cManualCameraController(cCamera* camera)
    : cCameraController(camera)
{
    Type = 1;
    ManualAlgo = new ("Manual Cam Algo", 0x20000000, 0) cManualCameraAlgorithm;
    EditorAlgo = new ("Editor Cam Algo", 0x20000000, 0) cEditorCameraAlgorithm;
    setCurrentAlgorithmType(CAMERA_ALGORITHM_MANUAL);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", _$_23cManualCameraController);
#ifdef SKIP_ASM
/**
 * Destroys the manual camera controller: deletes its manual and editor algorithms, then runs the base destructor.
 *
 * Restores cManualCameraController_vtbl and deletes ManualAlgo and EditorAlgo (their virtual destructors) when set;
 * the base destructor ~cCameraController follows.
 */
cManualCameraController::~cManualCameraController()
{
    cCameraAlgorithm* manualAlgo = ManualAlgo;
    if (manualAlgo != 0) {
        delete manualAlgo;
    }
    cCameraAlgorithm* editorAlgo = EditorAlgo;
    if (editorAlgo != 0) {
        delete editorAlgo;
    }
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_snap);
#ifdef SKIP_ASM
/**
 * Snaps the camera to a subject: the base controller's snap, then the manual algorithm's.
 *
 * Calls cCameraController::snap and the snap virtual (slot 3) of ManualAlgo.
 *
 * @param subjectID  the subject to snap to (On Tour subjectID), passed only to the manual algorithm
 */
void cManualCameraController::snap(int subjectID)
{
    cCameraController::snap(subjectID);
    ManualAlgo->snap(subjectID);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera to its current subject: the base controller's snapCurrent, then the manual algorithm's.
 *
 * Calls cCameraController::snapCurrent and the snapCurrent virtual (slot 4) of ManualAlgo
 * (+0x18).
 */
void cManualCameraController::snapCurrent()
{
    cCameraController::snapCurrent();
    ManualAlgo->snapCurrent();
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_addAlgorithm);
#ifdef SKIP_ASM
/**
 * Makes an algorithm the manual controller's only one: clears the list, then inserts it with a full blend.
 *
 * Calls cCameraController_clearAlgorithms__FPv to empty AlgorithmList, then cCameraAlgoList_insert(AlgorithmList (+0x8), @p algo, @p deleteAlgorithmOnDestruction, 1.0f).
 *
 * @param algo  the camera algorithm to use
 * @param deleteAlgorithmOnDestruction  nonzero when the list should delete the algorithm when it removes it
 */
void cManualCameraController::addAlgorithm(cCameraAlgorithm* algo, bool deleteAlgorithmOnDestruction)
{
    clearAlgorithms();
    AlgorithmList->insert(algo, 1.0f, deleteAlgorithmOnDestruction);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_setCurrentAlgorithmType);
#ifdef SKIP_ASM
/**
 * Switches the manual camera controller to its editor or its manual algorithm.
 *
 * CAMERA_ALGORITHM_EDITOR (80) selects the editor algorithm (+0x1C) and CAMERA_ALGORITHM_MANUAL (81) the manual one
 * (+0x18); other types are ignored.
 * cManualCameraController_addAlgorithm empties the algorithm list and inserts the chosen algorithm at weight 1.0.
 *
 * @param msg  the eCamAlgoType to select (On Tour type): CAMERA_ALGORITHM_EDITOR or CAMERA_ALGORITHM_MANUAL
 */
void cManualCameraController::setCurrentAlgorithmType(eCamAlgoType msg)
{
    switch (msg) {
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
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_getCurrentAlgorithmType);
#ifdef SKIP_ASM
/**
 * Returns the AlgorithmType of the first algorithm in the controller's AlgorithmList.
 *
 * @return the algorithm type (an eCamAlgoType)
 */
int cManualCameraController::getCurrentAlgorithmType()
{
    return AlgorithmList->Head->Algorithm->AlgorithmType;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cManualCameraController_update);
#ifdef SKIP_ASM
/**
 * Updates the manual camera: runs the update virtual (slot 5) of the first algorithm in its AlgorithmList (+0x8).
 */
void cManualCameraController::update()
{
    AlgorithmList->Head->Algorithm->update();
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cChaseCameraController_shouldDoExtraGroundTest);
#ifdef SKIP_ASM
/**
 * Returns whether the chase camera is in a replay camera other than CAMERA_ALGORITHM_WEBCAM (93) and
 * CAMERA_ALGORITHM_CHASE_DEFAULT_2 (60).
 *
 * True when CamSwitchRecord.IsInReplay is set and CamSwitchRecord.LatestReplayType is neither of them.
 *
 * @return 1 or 0
 */
int cChaseCameraController::shouldDoExtraGroundTest()
{
    int replayCamActive = 0;
    if (CamSwitchRecord.IsInReplay) {
        int replayType = CamSwitchRecord.LatestReplayType;
        if (replayType != CAMERA_ALGORITHM_WEBCAM) {
            replayCamActive = replayType != CAMERA_ALGORITHM_CHASE_DEFAULT_2;
        }
    }
    return replayCamActive;
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cChaseCameraController_createChaseAlgorithmCut);
#ifdef SKIP_ASM
/**
 * Switches the chase camera to an algorithm type with an immediate cut (no blend).
 *
 * Calls cChaseCameraController_createChaseAlgorithmBlend(self, @p type, @p action, 1.0f): a blend rate of 1 switches at
 * once.
 *
 * @param type    the camera algorithm type (On Tour eCamAlgoType)
 * @param action  the camera-trigger action that asked for the switch, if any (On Tour cCTAction*)
 */
void cChaseCameraController::createChaseAlgorithmCut(int type, cCTAction* action)
{
    createChaseAlgorithmBlend(type, action, 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/cameracontroller", cChaseCameraController_createChaseAlgorithmBlend);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


// The vector types cCTBoundObjLine::worldPoint1 / worldPoint2 and cCTSpline::worldPoint return by value
// (camera/trigger/cameratriggervolumes: a t4Vector with constructors). Seen from here: t4Vectors that the calls build
// in
// place.
struct sCtmV : t4Vector {
    sCtmV() {}
};
struct t4VectorCtor : t4Vector {
    t4VectorCtor() {}
};

static inline int camNetActive_D0A0(int n) { return n != 0 && n < 10; }

/**
 * Creates the chase-camera algorithm for a camera type, aims it at the controller's target and blends it in.
 *
 * Types include idle, mid left and right, manual, lazy, look back, matrix, eight "Direction N" and relative-angle
 * cameras, CAMERA_ALGORITHM_TRIGGER_BOUNDED (a superpipe camera along an eCTBoundObjLine target, else a bounded
 * camera), CAMERA_ALGORITHM_TRIGGER_SPLINE and post-race; most others use DEFAULT_3. CAMERA_ALGORITHM_CHASE_SUPERPIPE
 * and unlisted types leave no algorithm and then call through a null pointer.
 *
 * @param kind  the camera algorithm type (On Tour eCamAlgoType type)
 * @param action  the camera action that asked for it: a cCTActionBoundedCam for CAMERA_ALGORITHM_TRIGGER_BOUNDED,
 *                a cCTActionSpline for CAMERA_ALGORITHM_TRIGGER_SPLINE
 * @param blend  blend rate; a replay (CamSwitchRecord.IsInReplay) forces an instant switch (1.0)
 */
// Creates the chase-camera algorithm for the given kind and blends it in.
void cChaseCameraController::createChaseAlgorithmBlend(int kind, cCTAction* action, float blend)
{
    cChaseAlgorithm* algo = 0;
    float blendRate = blend;
    if (CamSwitchRecord.IsInReplay) {
        blendRate = 1.0f;
    }
    switch (kind) {
    case CAMERA_ALGORITHM_TRIGGER_BOUNDED: {
        int n = SSXApp->Game->Replay->State;
        if (!camNetActive_D0A0(n)) {
            cCTBoundObj* target = static_cast<cCTActionBoundedCam*>(action)->BoundObj;
            if (target->Type == eCTBoundObjLine) {
                void* mem = cMemMan_alloc(944, "SUPERPIPE Chase Camera Algorithm", 0x20000000, 0);
                sCtmV lineStart = static_cast<cCTBoundObjLine*>(target)->worldPoint1();
                sCtmV lineEnd = static_cast<cCTBoundObjLine*>(target)->worldPoint2();
                algo = new (mem) cSUPERPIPEChaseAlgorithm(&lineStart, &lineEnd);
                break;
            }
        }
        algo = new ("Bounded Camera Algorithm", 0x20000000, 0) cBoundedAlgorithm;
        static_cast<cBoundedAlgorithm*>(algo)->BoundAction = static_cast<cCTActionBoundedCam*>(action);
        break;
    }
    case CAMERA_ALGORITHM_TRIGGER_SPLINE: {
        cCTActionSpline* splineAction = static_cast<cCTActionSpline*>(action);
        cCTSpline* target = splineAction->Spline;
        void* mem = cMemMan_alloc(976, "Spline Camera Algorithm", 0x20000000, 0);
        t4VectorCtor point1 = target->worldPoint(0);
        t4VectorCtor point2 = target->worldPoint(1);
        t4VectorCtor point3 = target->worldPoint(2);
        t4VectorCtor point4 = target->worldPoint(3);
        algo = new (mem) cSplineCamAlgorithm(&point1.x, &point2.x, &point3.x, &point4.x, splineAction->Time,
                splineAction->LeadDistance, splineAction->HeightOffset, splineAction->FieldOfView);
        break;
    }
    case CAMERA_ALGORITHM_CHASE_IDLE:
        algo = new ("Idle Chase Camera Algorithm", 0x20000000, 0) cIdleChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MID_RIGHT:
        algo = new ("Mid Right Chase Camera Algorithm", 0x20000000, 0) cMidRightChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MID_LEFT:
        algo = new ("Mid Left Chase Camera Algorithm", 0x20000000, 0) cMidLeftChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MANUAL:
        algo = new ("Manual Chase Camera Algorithm", 0x20000000, 0) cManualChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_LAZY:
        algo = new ("Lazy Chase Camera Algorithm", 0x20000000, 0) cLazyChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_N:
        algo = new ("Direction N Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(0);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NW:
        algo = new ("Direction NW Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(1);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_W:
        algo = new ("Direction W Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(2);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SW:
        algo = new ("Direction SW Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(3);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_S:
        algo = new ("Direction S Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(4);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SE:
        algo = new ("Direction SE Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(5);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_E:
        algo = new ("Direction E Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(6);
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NE:
        algo = new ("Direction NE Chase Camera Algorithm", 0x20000000, 0) cDirectionChaseAlgorithm(7);
        break;
    case CAMERA_ALGORITHM_CHASE_LOOKBACK:
        algo = new ("Look Back Chase Camera Algorithm", 0x20000000, 0) cLookBackChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_MATRIX:
        algo = new ("Matrix Chase Camera Algorithm", 0x20000000, 0) cMatrixChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR_LEFT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_REAR_RIGHT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_RIGHT:
    case CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT_RIGHT: {
        float angle = (float)(kind - CAMERA_ALGORITHM_CHASE_RELATIVE_FRONT) * 0.7853982f;
        algo = new ("Relative Chase Camera Algorithm", 0x20000000, 0) cRelativeChaseAlgorithm(angle);
        algo->AlgorithmType = kind;
        break;
    }
    case CAMERA_ALGORITHM_CHASE_NEAR: case CAMERA_ALGORITHM_CHASE_DEFAULT_2:
        algo = new ("DEFAULT_2 Chase Camera Algorithm", 0x20000000, 0) cDEFAULT_2ChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_FAR: case CAMERA_ALGORITHM_CHASE_DEFAULT_4:
        algo = new ("DEFAULT_4 Chase Camera Algorithm", 0x20000000, 0) cDEFAULT_4ChaseAlgorithm;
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
        algo = new ("DEFAULT_3 Chase Camera Algorithm", 0x20000000, 0) cDEFAULT_3ChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_SPOKE:
        algo = new ("SPOKE Chase Camera Algorithm", 0x20000000, 0) cSPOKEChaseAlgorithm;
        break;
    case CAMERA_ALGORITHM_CHASE_SUPERPIPE:
        algo = 0;
        break;
    case CAMERA_ALGORITHM_CHASE_POST_RACE_1:
        algo = new ("POST_RACE_1 Chase Camera Algorithm", 0x20000000, 0) cPOST_RACE_1ChaseAlgorithm(Target);
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_RIGHT:
        algo = new ("Relative Chase Camera Algorithm", 0x20000000, 0) cRelativeChaseAlgorithm(-0.3926991f);
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_LEFT:
        algo = new ("Relative Chase Camera Algorithm", 0x20000000, 0) cRelativeChaseAlgorithm(0.3926991f);
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_RIGHT:
        algo = new ("Relative Chase Camera Algorithm", 0x20000000, 0) cRelativeChaseAlgorithm(-2.3561945f);
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_LEFT:
        algo = new ("Relative Chase Camera Algorithm", 0x20000000, 0) cRelativeChaseAlgorithm(2.3561945f);
        algo->AlgorithmType = kind;
        break;
    }
    algo->setTarget(Target);
    addAlgorithm(algo, blendRate);
    algo->snapCurrent();
}
#endif
