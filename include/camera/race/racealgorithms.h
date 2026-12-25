#ifndef CAMERA_RACE_RACEALGORITHMS_H
#define CAMERA_RACE_RACEALGORITHMS_H
#pragma interface

// The chase cameras of the replay, the look-back button and the camera scripts. Each is cLookAtChaseAlgorithm with its
// own update().
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "camera/cameraalgorithms.h"

struct cRiderCameraTarget;

// Stands still, turns after the rider and zooms in as they ride away.
struct cIdleChaseAlgorithm : public cLookAtChaseAlgorithm {
    cIdleChaseAlgorithm();
    virtual ~cIdleChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cIdleChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$19cIdleChaseAlgorithm", "cIdleChaseAlgorithm_vtbl")

// Circles the rider with the pad: the replay's free camera.
struct cManualChaseAlgorithm : public cLookAtChaseAlgorithm {
    cManualChaseAlgorithm();
    virtual ~cManualChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cManualChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$21cManualChaseAlgorithm", "cManualChaseAlgorithm_vtbl")

// Circles the rider on its own.
struct cMatrixChaseAlgorithm : public cLookAtChaseAlgorithm {
    float LastAngle;                    // 0x390 radians

    cMatrixChaseAlgorithm();
    virtual ~cMatrixChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_OFFSET(cMatrixChaseAlgorithm, LastAngle, 0x390);
CHECK_SIZE(cMatrixChaseAlgorithm, 0x3A0);
RETAIL_VTABLE_ALIAS("_vt$21cMatrixChaseAlgorithm", "cMatrixChaseAlgorithm_vtbl")

// Watches the rider from a fixed angle to the way they ride.
struct cRelativeChaseAlgorithm : public cLookAtChaseAlgorithm {
    float Angle;                        // 0x390 radians, 0 in front of the rider
    bool Initialized;                   // 0x394 LastLook and LastCamTargetPos are set
    t4Vector LastLook;                  // 0x3A0
    t4Vector LastCamTargetPos;          // 0x3B0

    cRelativeChaseAlgorithm(float angle);
    virtual ~cRelativeChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_OFFSET(cRelativeChaseAlgorithm, Angle, 0x390);
CHECK_OFFSET(cRelativeChaseAlgorithm, Initialized, 0x394);
CHECK_OFFSET(cRelativeChaseAlgorithm, LastLook, 0x3A0);
CHECK_OFFSET(cRelativeChaseAlgorithm, LastCamTargetPos, 0x3B0);
CHECK_SIZE(cRelativeChaseAlgorithm, 0x3C0);
RETAIL_VTABLE_ALIAS("_vt$23cRelativeChaseAlgorithm", "cRelativeChaseAlgorithm_vtbl")

// Looks back at the rider from in front.
struct cLookBackChaseAlgorithm : public cLookAtChaseAlgorithm {
    cLookBackChaseAlgorithm();
    virtual ~cLookBackChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cLookBackChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$23cLookBackChaseAlgorithm", "cLookBackChaseAlgorithm_vtbl")

// Trails the rider on a loose leash.
struct cLazyChaseAlgorithm : public cLookAtChaseAlgorithm {
    cLazyChaseAlgorithm();
    virtual ~cLazyChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cLazyChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$19cLazyChaseAlgorithm", "cLazyChaseAlgorithm_vtbl")

// The chase camera with the rider off centre; the two differ in the sign of the shift.
struct cMidLeftChaseAlgorithm : public cLookAtChaseAlgorithm {
    cMidLeftChaseAlgorithm();
    virtual ~cMidLeftChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cMidLeftChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$22cMidLeftChaseAlgorithm", "cMidLeftChaseAlgorithm_vtbl")

// cMidLeftChaseAlgorithm to the other side.
struct cMidRightChaseAlgorithm : public cLookAtChaseAlgorithm {
    cMidRightChaseAlgorithm();
    virtual ~cMidRightChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_SIZE(cMidRightChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$23cMidRightChaseAlgorithm", "cMidRightChaseAlgorithm_vtbl")

// Flies along a curve through four points at a constant speed, looking ahead of the rider.
struct cSplineCamAlgorithm : public cLookAtChaseAlgorithm {
    cCubicSplineInterpolant XOfT;       // 0x390
    cCubicSplineInterpolant YOfT;       // 0x39C
    cCubicSplineInterpolant ZOfT;       // 0x3A8
    float TotalTime;                    // 0x3B4
    float LastEvaluatedTime;            // 0x3B8
    float Speed;                        // 0x3BC cm/s
    float LeadDistance;                 // 0x3C0
    float HeightOffset;                 // 0x3C4

    cSplineCamAlgorithm(const t4Vector& point1, const t4Vector& point2, const t4Vector& point3,
                        const t4Vector& point4, float time, float leadDistance, float heightOffset, float fov);
    virtual ~cSplineCamAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_OFFSET(cSplineCamAlgorithm, XOfT, 0x390);
CHECK_OFFSET(cSplineCamAlgorithm, YOfT, 0x39C);
CHECK_OFFSET(cSplineCamAlgorithm, ZOfT, 0x3A8);
CHECK_OFFSET(cSplineCamAlgorithm, TotalTime, 0x3B4);
CHECK_OFFSET(cSplineCamAlgorithm, LastEvaluatedTime, 0x3B8);
CHECK_OFFSET(cSplineCamAlgorithm, Speed, 0x3BC);
CHECK_OFFSET(cSplineCamAlgorithm, LeadDistance, 0x3C0);
CHECK_OFFSET(cSplineCamAlgorithm, HeightOffset, 0x3C4);
CHECK_SIZE(cSplineCamAlgorithm, 0x3D0);
RETAIL_VTABLE_ALIAS("_vt$19cSplineCamAlgorithm", "cSplineCamAlgorithm_vtbl")

#endif /* CAMERA_RACE_RACEALGORITHMS_H */
