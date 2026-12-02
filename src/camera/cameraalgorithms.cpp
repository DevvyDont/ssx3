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
#if !RETAIL_VTABLES
// Host build: the classes the factory constructs by name (the PS2 build calls their constructors by their C
// names), placement new for the two built in memory allocated ahead of their constructor arguments, and the
// game's tagged operator new (cMemMan_alloc) the others are allocated with.
#include "camera/race/allspinchasealgo.h"
#include "camera/race/directionchasealgo.h"
#include "camera/race/racealgorithms.h"
#include "placementnew.h"
void* operator new(unsigned int size, const char* tag, unsigned int flags, int d) __asm__("cMemMan_alloc");
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("camera/cameraalgorithms", cChaseCameraController_createChaseAlgorithmBlend);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void* cMemMan_alloc(unsigned int size, const char* tag, int flags, int d);
extern char str_SUPERPIPE_Chase_Camera_Algorithm[], str_Bounded_Camera_Algorithm[], str_Spline_Camera_Algorithm[], D_0045B2B0[], D_0045B2D8[], str_DEFAULT_4_Chase_Camera_Algorithm[];
extern char str_Idle_Chase_Camera_Algorithm[], str_Mid_Right_Chase_Camera_Algorithm[], str_Mid_Left_Chase_Camera_Algorithm[], str_Manual_Chase_Camera_Algorithm[], str_Lazy_Chase_Camera_Algorithm[];
extern char str_Direction_N_Chase_Camera_Algorithm[], str_Direction_NW_Chase_Camera_Algorithm[], str_Direction_W_Chase_Camera_Algorithm[], str_Direction_SW_Chase_Camera_Algorithm[], str_Direction_S_Chase_Camera_Algorithm[], str_Direction_SE_Chase_Camera_Algorithm[], str_Direction_E_Chase_Camera_Algorithm[], str_Direction_NE_Chase_Camera_Algorithm[];
extern char D_0045B510[], D_0045B538[], D_0045B558[], D_0045B578[], str_POST_RACE_1_Chase_Camera_Algorithm[];


extern "C" void cCTBoundObjLine_worldPoint1(t4Vector* out, cCTBoundObjLine* line);
extern "C" void cCTBoundObjLine_worldPoint2(t4Vector* out, cCTBoundObjLine* line);
extern "C" void cCTSpline_worldPoint(t4Vector* out, cCTSpline* spline, int corner);
extern "C" cChaseAlgorithm* cSUPERPIPEChaseAlgorithm_cSUPERPIPEChaseAlgorithm(void* mem, t4Vector* a, t4Vector* b);
extern "C" cBoundedAlgorithm* cBoundedAlgorithm_cBoundedAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cSplineCamAlgorithm_cSplineCamAlgorithm(void* mem, t4Vector* a, t4Vector* b, t4Vector* c,
                               t4Vector* d, float f0, float f1, float f2, float f3);
extern "C" cChaseAlgorithm* cIdleChaseAlgorithm_cIdleChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cMidRightChaseAlgorithm_cMidRightChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cMidLeftChaseAlgorithm_cMidLeftChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cManualChaseAlgorithm_cManualChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cLazyChaseAlgorithm_cLazyChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(void* mem, int index);
extern "C" cChaseAlgorithm* cLookBackChaseAlgorithm_cLookBackChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cMatrixChaseAlgorithm_cMatrixChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(void* mem, float angle);
extern "C" cChaseAlgorithm* cDEFAULT_2ChaseAlgorithm_cDEFAULT_2ChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cDEFAULT_4ChaseAlgorithm_cDEFAULT_4ChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cSPOKEChaseAlgorithm_cSPOKEChaseAlgorithm(void* mem);
extern "C" cChaseAlgorithm* cPOST_RACE_1ChaseAlgorithm_cPOST_RACE_1ChaseAlgorithm(void* mem, void* target);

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
                void* mem = cMemMan_alloc(944, str_SUPERPIPE_Chase_Camera_Algorithm, 0x20000000, 0);
                t4Vector lineStart;
                cCTBoundObjLine_worldPoint1(&lineStart, static_cast<cCTBoundObjLine*>(target));
                t4Vector lineEnd;
                cCTBoundObjLine_worldPoint2(&lineEnd, static_cast<cCTBoundObjLine*>(target));
#if RETAIL_VTABLES
                algo = cSUPERPIPEChaseAlgorithm_cSUPERPIPEChaseAlgorithm(mem, &lineStart, &lineEnd);
#else
                algo = new (mem) cSUPERPIPEChaseAlgorithm(&lineStart, &lineEnd);
#endif /* RETAIL_VTABLES */
                break;
            }
        }
#if RETAIL_VTABLES
        algo = cBoundedAlgorithm_cBoundedAlgorithm(cMemMan_alloc(144, str_Bounded_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Bounded_Camera_Algorithm, 0x20000000, 0) cBoundedAlgorithm;
#endif /* RETAIL_VTABLES */
        static_cast<cBoundedAlgorithm*>(algo)->BoundAction = static_cast<cCTActionBoundedCam*>(action);
        break;
    }
    case CAMERA_ALGORITHM_TRIGGER_SPLINE: {
        cCTActionSpline* splineAction = static_cast<cCTActionSpline*>(action);
        cCTSpline* target = splineAction->Spline;
        void* mem = cMemMan_alloc(976, str_Spline_Camera_Algorithm, 0x20000000, 0);
        t4Vector point1;
        cCTSpline_worldPoint(&point1, target, 0);
        t4Vector point2;
        cCTSpline_worldPoint(&point2, target, 1);
        t4Vector point3;
        cCTSpline_worldPoint(&point3, target, 2);
        t4Vector point4;
        cCTSpline_worldPoint(&point4, target, 3);
#if RETAIL_VTABLES
        algo = cSplineCamAlgorithm_cSplineCamAlgorithm(mem, &point1, &point2, &point3, &point4,
                          splineAction->Time, splineAction->LeadDistance, splineAction->HeightOffset,
                          splineAction->FieldOfView);
#else
        algo = new (mem) cSplineCamAlgorithm(&point1.x, &point2.x, &point3.x, &point4.x, splineAction->Time,
                splineAction->LeadDistance, splineAction->HeightOffset, splineAction->FieldOfView);
#endif /* RETAIL_VTABLES */
        break;
    }
    case CAMERA_ALGORITHM_CHASE_IDLE:
#if RETAIL_VTABLES
        algo = cIdleChaseAlgorithm_cIdleChaseAlgorithm(cMemMan_alloc(912, str_Idle_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Idle_Chase_Camera_Algorithm, 0x20000000, 0) cIdleChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_MID_RIGHT:
#if RETAIL_VTABLES
        algo = cMidRightChaseAlgorithm_cMidRightChaseAlgorithm(cMemMan_alloc(912, str_Mid_Right_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Mid_Right_Chase_Camera_Algorithm, 0x20000000, 0) cMidRightChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_MID_LEFT:
#if RETAIL_VTABLES
        algo = cMidLeftChaseAlgorithm_cMidLeftChaseAlgorithm(cMemMan_alloc(912, str_Mid_Left_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Mid_Left_Chase_Camera_Algorithm, 0x20000000, 0) cMidLeftChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_MANUAL:
#if RETAIL_VTABLES
        algo = cManualChaseAlgorithm_cManualChaseAlgorithm(cMemMan_alloc(912, str_Manual_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Manual_Chase_Camera_Algorithm, 0x20000000, 0) cManualChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_LAZY:
#if RETAIL_VTABLES
        algo = cLazyChaseAlgorithm_cLazyChaseAlgorithm(cMemMan_alloc(912, str_Lazy_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_Lazy_Chase_Camera_Algorithm, 0x20000000, 0) cLazyChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_N:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_N_Chase_Camera_Algorithm, 0x20000000, 0), 0);
#else
        algo = new (str_Direction_N_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(0);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NW:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_NW_Chase_Camera_Algorithm, 0x20000000, 0), 1);
#else
        algo = new (str_Direction_NW_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(1);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_W:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_W_Chase_Camera_Algorithm, 0x20000000, 0), 2);
#else
        algo = new (str_Direction_W_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(2);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SW:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_SW_Chase_Camera_Algorithm, 0x20000000, 0), 3);
#else
        algo = new (str_Direction_SW_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(3);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_S:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_S_Chase_Camera_Algorithm, 0x20000000, 0), 4);
#else
        algo = new (str_Direction_S_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(4);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_SE:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_SE_Chase_Camera_Algorithm, 0x20000000, 0), 5);
#else
        algo = new (str_Direction_SE_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(5);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_E:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_E_Chase_Camera_Algorithm, 0x20000000, 0), 6);
#else
        algo = new (str_Direction_E_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(6);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_DIRECTION_NE:
#if RETAIL_VTABLES
        algo = cDirectionChaseAlgorithm_cDirectionChaseAlgorithm(cMemMan_alloc(928, str_Direction_NE_Chase_Camera_Algorithm, 0x20000000, 0), 7);
#else
        algo = new (str_Direction_NE_Chase_Camera_Algorithm, 0x20000000, 0) cDirectionChaseAlgorithm(7);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_LOOKBACK:
#if RETAIL_VTABLES
        algo = cLookBackChaseAlgorithm_cLookBackChaseAlgorithm(cMemMan_alloc(912, D_0045B510, 0x20000000, 0));
#else
        algo = new (D_0045B510, 0x20000000, 0) cLookBackChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_MATRIX:
#if RETAIL_VTABLES
        algo = cMatrixChaseAlgorithm_cMatrixChaseAlgorithm(cMemMan_alloc(928, D_0045B538, 0x20000000, 0));
#else
        algo = new (D_0045B538, 0x20000000, 0) cMatrixChaseAlgorithm;
#endif /* RETAIL_VTABLES */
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
#if RETAIL_VTABLES
        algo = cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(cMemMan_alloc(0x3C0, D_0045B558, 0x20000000, 0), angle);
#else
        algo = new (D_0045B558, 0x20000000, 0) cRelativeChaseAlgorithm(angle);
#endif /* RETAIL_VTABLES */
        algo->AlgorithmType = kind;
        break;
    }
    case CAMERA_ALGORITHM_CHASE_NEAR: case CAMERA_ALGORITHM_CHASE_DEFAULT_2:
#if RETAIL_VTABLES
        algo = cDEFAULT_2ChaseAlgorithm_cDEFAULT_2ChaseAlgorithm(cMemMan_alloc(912, D_0045B2D8, 0x20000000, 0));
#else
        algo = new (D_0045B2D8, 0x20000000, 0) cDEFAULT_2ChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_FAR: case CAMERA_ALGORITHM_CHASE_DEFAULT_4:
#if RETAIL_VTABLES
        algo = cDEFAULT_4ChaseAlgorithm_cDEFAULT_4ChaseAlgorithm(cMemMan_alloc(912, str_DEFAULT_4_Chase_Camera_Algorithm, 0x20000000, 0));
#else
        algo = new (str_DEFAULT_4_Chase_Camera_Algorithm, 0x20000000, 0) cDEFAULT_4ChaseAlgorithm;
#endif /* RETAIL_VTABLES */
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
#if RETAIL_VTABLES
        algo = cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm(cMemMan_alloc(912, D_0045B2B0, 0x20000000, 0));
#else
        algo = new (D_0045B2B0, 0x20000000, 0) cDEFAULT_3ChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_SPOKE:
#if RETAIL_VTABLES
        algo = cSPOKEChaseAlgorithm_cSPOKEChaseAlgorithm(cMemMan_alloc(928, D_0045B578, 0x20000000, 0));
#else
        algo = new (D_0045B578, 0x20000000, 0) cSPOKEChaseAlgorithm;
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_CHASE_SUPERPIPE:
        algo = 0;
        break;
    case CAMERA_ALGORITHM_CHASE_POST_RACE_1:
#if RETAIL_VTABLES
        algo = cPOST_RACE_1ChaseAlgorithm_cPOST_RACE_1ChaseAlgorithm(cMemMan_alloc(944,
                str_POST_RACE_1_Chase_Camera_Algorithm, 0x20000000, 0), Target);
#else
        algo = new (str_POST_RACE_1_Chase_Camera_Algorithm, 0x20000000, 0) cPOST_RACE_1ChaseAlgorithm(Target);
#endif /* RETAIL_VTABLES */
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_RIGHT:
#if RETAIL_VTABLES
        algo = cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(cMemMan_alloc(0x3C0, D_0045B558, 0x20000000, 0), -0.3926991f);
#else
        algo = new (D_0045B558, 0x20000000, 0) cRelativeChaseAlgorithm(-0.3926991f);
#endif /* RETAIL_VTABLES */
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_FRONT_LEFT:
#if RETAIL_VTABLES
        algo = cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(cMemMan_alloc(0x3C0, D_0045B558, 0x20000000, 0), 0.3926991f);
#else
        algo = new (D_0045B558, 0x20000000, 0) cRelativeChaseAlgorithm(0.3926991f);
#endif /* RETAIL_VTABLES */
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_RIGHT:
#if RETAIL_VTABLES
        algo = cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(cMemMan_alloc(0x3C0, D_0045B558, 0x20000000, 0), -2.3561945f);
#else
        algo = new (D_0045B558, 0x20000000, 0) cRelativeChaseAlgorithm(-2.3561945f);
#endif /* RETAIL_VTABLES */
        algo->AlgorithmType = kind;
        break;
    case CAMERA_ALGORITHM_REPLAY_REAR_LEFT:
#if RETAIL_VTABLES
        algo = cRelativeChaseAlgorithm_cRelativeChaseAlgorithm(cMemMan_alloc(0x3C0, D_0045B558, 0x20000000, 0), 2.3561945f);
#else
        algo = new (D_0045B558, 0x20000000, 0) cRelativeChaseAlgorithm(2.3561945f);
#endif /* RETAIL_VTABLES */
        algo->AlgorithmType = kind;
        break;
    }
    algo->setTarget(Target);
    addAlgorithm(algo, blendRate);
    algo->snapCurrent();
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSimpleCamera_cSimpleCamera);
#ifdef SKIP_ASM

extern t4Vector t4vect_XAxis;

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
INCLUDE_ASM("camera/cameraalgorithms", cSimpleCamera_init);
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
    cSimpleCamera_updateCamMat(this);
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cSimpleCamera_getHeading);
#ifdef SKIP_ASM

extern "C" float func_0031C228(float);

static inline float atan2_15D780(float y, float x, float zero)
{
    if (x == zero) {
        if (y == zero)
            return y;
        return zero <= y ? 1.5707963705062866f : -1.5707963705062866f;
    }
    float r = func_0031C228(y / x);
    if (x < zero) {
        if (zero < y)
            r += 3.1415927410125732f;
        else
            r -= 3.1415927410125732f;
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
INCLUDE_ASM("camera/cameraalgorithms", cSimpleCamera_getPitch);
#ifdef SKIP_ASM

extern "C" float func_0031C128(float x);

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
INCLUDE_ASM("camera/cameraalgorithms", cSimpleCamera_updateCamMat);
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
INCLUDE_ASM("camera/cameraalgorithms", cCamera_invalidateSafePosition);
#ifdef SKIP_ASM

/**
 * Marks the first view camera's last safe position as invalid, so it is not used again until re-established.
 *
 * Follows SSXApp->Game's view manager to the first view's camera (PlayerCamera[0]) and sets its
 * LastSafePositionInvalid flag to 1. Only the first view is touched, as in On Tour.
 */
extern "C" void cCamera_invalidateSafePosition(void)
{
    cGame* cam = SSXApp->Game;
    cGameViewMan* chase = cam->ViewMan;
    cCamera* camera = chase->PlayerCamera[0];
    camera->LastSafePositionInvalid = 1;
}
#endif

//100%
INCLUDE_ASM("camera/cameraalgorithms", cCamera_snapChaseControllers);
#ifdef SKIP_ASM

/**
 * Snaps the chase controller of each view's camera.
 *
 * For the first camera of SSXApp->Game->ViewMan, and for the second when its m_uiNumPlayers is at least 2,
 * calls the ChaseController's snapCurrent (the inherited cCameraController_snapCurrent).
 */
extern "C" void cCamera_snapChaseControllers(void)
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
INCLUDE_ASM("camera/cameraalgorithms", cCamera_onRestart);
#ifdef SKIP_ASM
extern "C" void cCameraTriggerMan_initOnRestart(void* self);
extern "C" void cChaseCameraController_switchCamera_Restart(void* cam);


/**
 * Resets the cameras after a restart: re-arms the camera triggers and restarts each view's chase camera.
 *
 * Calls cCameraTriggerMan_initOnRestart and cCameraTriggerMan_setInGameTriggers on gCamTriggerMan, then for the first view (and the
 * second when the view manager holds two or more): cChaseCameraController_switchCamera_Restart on its chase
 * controller (ChaseController), the controller's snapCurrent and clears LastGroundMove. Only the
 * first view's LastSafePositionInvalid flag is set.
 */
extern "C" void cCamera_onRestart(void)
{
    cCameraTriggerMan_initOnRestart(((char*)&gCamTriggerMan));
    gCamTriggerMan.setInGameTriggers();
    cGameViewMan* riders = SSXApp->Game->ViewMan;
    int n = riders->m_uiNumPlayers;
    cChaseCameraController_switchCamera_Restart(riders->PlayerCamera[0]->ChaseController);
    riders->PlayerCamera[0]->ChaseController->snapCurrent();
    riders->PlayerCamera[0]->LastGroundMove = 0.0f;
    riders->PlayerCamera[0]->LastSafePositionInvalid = 1;
    if (n >= 2)
    {
        cChaseCameraController_switchCamera_Restart(riders->PlayerCamera[1]->ChaseController);
        riders->PlayerCamera[1]->ChaseController->snapCurrent();
        riders->PlayerCamera[1]->LastGroundMove = 0.0f;
    }
}
#endif

