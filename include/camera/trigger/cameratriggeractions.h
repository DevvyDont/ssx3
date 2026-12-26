#ifndef CAMERA_TRIGGER_CAMERATRIGGERACTIONS_H
#define CAMERA_TRIGGER_CAMERATRIGGERACTIONS_H
#pragma interface

// What a camera trigger does to the camera of a rider who comes in or goes out (cCameraTriggerMan::doTriggerAction).
// The names are EA's, from SSX On Tour's debug data; so are the values of the enums. Where the sizes come from:
// docs/classes/cameratriggervolumes.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "bx/mathconst.h"
#include "camera/trigger/cameratriggervolumes.h"

// The numbers a trigger file has for the actions.
enum eCTActionType {
    eCTActionSwitchCam = 0, eCTActionBoundedCam = 1, eCTActionSpline = 2, eCTActionNone = 3, eCTActionNum = 4
};
// The camera a switch goes to: the eCamAlgoType of the same name.
enum eCTSwitchType {
    eCTSwitchMid = 0, eCTSwitchNear = 1, eCTSwitchFar = 2, eCTSwitchHalfPipe = 3, eCTSwitchIdle = 4, eCTSwitchTight = 5,
    eCTSwitchSlopeStyle = 6, eCTSwitchFirstPerson = 7, eCTSwitchTricky = 8, eCTSwitchMidLeft = 9,
    eCTSwitchMidRight = 10, eCTSwitchManual = 11, eCTSwitchMidFOV = 12, eCTSwitchLazy = 13, eCTSwitchStubborn = 14,
    eCTSwitchVeryFar = 15, eCTSwitchBootLeft = 16, eCTSwitchBootRight = 17, eCTSwitchDirection_N = 18,
    eCTSwitchDirection_NW = 19, eCTSwitchDirection_W = 20, eCTSwitchDirection_SW = 21, eCTSwitchDirection_S = 22,
    eCTSwitchDirection_SE = 23, eCTSwitchDirection_E = 24, eCTSwitchDirection_NE = 25, eCTSwitchPaulStubborn = 26,
    eCTSwitchLarryStubborn = 27, eCTSwitchDynamicLarryStubborn = 28, eCTSwitchDynamicPaulStubborn = 29,
    eCTSwitchDynamicStubborn = 30, eCTSwitchHighStubborn = 31, eCTSwitchLookBack = 32, eCTSwitchMatrix = 33,
    eCTSwitchRelativeFront = 34, eCTSwitchRelativeFrontLeft = 35, eCTSwitchRelativeLeft = 36,
    eCTSwitchRelativeRearLeft = 37, eCTSwitchRelativeRear = 38, eCTSwitchRelativeRearRight = 39,
    eCTSwitchRelativeRight = 40, eCTSwitchRelativeFrontRight = 41, eCTSwitchPreferred = 42, eCTSwitchCustom = 43,
    eCTSwitchARA1 = 44, eCTSwitchASS1 = 45, eCTSwitchABA1 = 46, eCTSwitchABC1 = 47, eCTSwitchBRA2 = 48,
    eCTSwitchBHP1 = 49, eCTSwitchCRA3 = 50, eCTSwitchCHP2 = 51, eCTSwitchCBA2 = 52, eCTSwitchDRA4 = 53,
    eCTSwitchDBC2 = 54, eCTSwitchDSS2 = 55, eCTSwitchERA5 = 56, eCTSwitchESS3 = 57, eCTSwitchEBA3 = 58,
    eCTSwitchEHP3 = 59, eCTSwitchEBC3 = 60, eCTSwitchDEFAULT_1 = 61, eCTSwitchDEFAULT_2 = 62, eCTSwitchDEFAULT_3 = 63,
    eCTSwitchDEFAULT_4 = 64, eCTSwitchDEFAULT_5 = 65, eCTSwitchSAFE_LOW = 66, eCTSwitchSAFE_HIGH = 67,
    eCTSwitchSPOKE = 68, eCTSwitchSUPERPIPE = 69, eCTSwitchPOST_RACE_1 = 70, eCTSwitchPOST_RACE_2 = 71,
    eCTSwitchPOST_RACE_3 = 72, eCTSwitchPOST_RACE_4 = 73, eCTSwitchPOST_RACE_5 = 74, eCTSwitchPOST_RACE_6 = 75
};
// What a bounded camera looks at.
enum eCTTargetType { eCTTargetRider = 0, eCTTargetPoint = 1, eCTTargetInstance = 2 };

struct cCTAction {
    int Type;                   // 0x00 eCTActionType

    cCTAction() {}
    virtual void purge() {}     // frees what the action has
};

CHECK_OFFSET(cCTAction, Type, 0x00);
CHECK_SIZE(cCTAction, 0x8);
RETAIL_VTABLE_ALIAS("_vt$9cCTAction", "cCTAction_vtbl")

// Changes to another of the chase cameras.
struct cCTActionSwitchCam : cCTAction {
    int SwitchType;             // 0x08 eCTSwitchType
    float BlendTime;            // 0x0C seconds, as in the others

    cCTActionSwitchCam()
    {
        Type = eCTActionSwitchCam;
        SwitchType = eCTSwitchMid;
        BlendTime = 1.0f;
    }
};

CHECK_OFFSET(cCTActionSwitchCam, SwitchType, 0x08);
CHECK_OFFSET(cCTActionSwitchCam, BlendTime, 0x0C);
CHECK_SIZE(cCTActionSwitchCam, 0x10);
RETAIL_VTABLE_ALIAS("_vt$18cCTActionSwitchCam", "cCTAction_vtbl")        // retail has its base's

// A camera that is kept in a shape (cBoundedAlgorithm); with a line, the superpipe's camera.
struct cCTActionBoundedCam : cCTAction {
    cCTBoundObj* BoundObj;      // 0x08
    float BlendTime;            // 0x0C
    float IdealDist;            // 0x10
    float FieldOfView;          // 0x14
    float HeightOffset;         // 0x18
    float PitchOffset;          // 0x1C
    float LeadDistance;         // 0x20
    int TargetType;             // 0x24 eCTTargetType
    t3Vector TargetPoint;       // 0x28 for eCTTargetPoint

    cCTActionBoundedCam()
    {
        Type = eCTActionBoundedCam;
        BoundObj = 0;
        BlendTime = 1.0f;
        FieldOfView = 0.5235988f;       // 30 degrees
        IdealDist = 400.0f;
        PitchOffset = 25.0f;
        HeightOffset = 70.0f;
        TargetType = eCTTargetRider;
        TargetPoint = t3vect_Zero;
        LeadDistance = 0.0f;
    }
    virtual void purge()
    {
        if (BoundObj) delete BoundObj;
    }
};

CHECK_OFFSET(cCTActionBoundedCam, BoundObj, 0x08);
CHECK_OFFSET(cCTActionBoundedCam, BlendTime, 0x0C);
CHECK_OFFSET(cCTActionBoundedCam, IdealDist, 0x10);
CHECK_OFFSET(cCTActionBoundedCam, FieldOfView, 0x14);
CHECK_OFFSET(cCTActionBoundedCam, HeightOffset, 0x18);
CHECK_OFFSET(cCTActionBoundedCam, PitchOffset, 0x1C);
CHECK_OFFSET(cCTActionBoundedCam, LeadDistance, 0x20);
CHECK_OFFSET(cCTActionBoundedCam, TargetType, 0x24);
CHECK_OFFSET(cCTActionBoundedCam, TargetPoint, 0x28);
CHECK_SIZE(cCTActionBoundedCam, 0x34);
RETAIL_VTABLE_ALIAS("_vt$19cCTActionBoundedCam", "cCTActionBoundedCam_vtbl")

// A camera that runs along a spline (cSplineCamAlgorithm).
struct cCTActionSpline : cCTAction {
    cCTSpline* Spline;          // 0x08
    float BlendTime;            // 0x0C
    float FieldOfView;          // 0x10
    float LeadDistance;         // 0x14
    float Time;                 // 0x18
    float HeightOffset;         // 0x1C

    cCTActionSpline()
    {
        Type = eCTActionSpline;
        Spline = 0;
        BlendTime = 1.0f;
        FieldOfView = 0.5235988f;       // 30 degrees
        LeadDistance = 0.0f;
        Time = 4.0f;
        HeightOffset = 0.0f;
    }
    virtual void purge()
    {
        if (Spline) delete Spline;
    }
};

CHECK_OFFSET(cCTActionSpline, Spline, 0x08);
CHECK_OFFSET(cCTActionSpline, BlendTime, 0x0C);
CHECK_OFFSET(cCTActionSpline, FieldOfView, 0x10);
CHECK_OFFSET(cCTActionSpline, LeadDistance, 0x14);
CHECK_OFFSET(cCTActionSpline, Time, 0x18);
CHECK_OFFSET(cCTActionSpline, HeightOffset, 0x1C);
CHECK_SIZE(cCTActionSpline, 0x20);
RETAIL_VTABLE_ALIAS("_vt$15cCTActionSpline", "cCTActionSpline_vtbl")

// Leaves the camera as it is.
struct cCTActionNone : cCTAction {
    cCTActionNone() { Type = eCTActionNone; }
};

CHECK_SIZE(cCTActionNone, 0x8);
RETAIL_VTABLE_ALIAS("_vt$13cCTActionNone", "cCTAction_vtbl")

#endif /* CAMERA_TRIGGER_CAMERATRIGGERACTIONS_H */
