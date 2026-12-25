#ifndef CAMERA_RACE_ALLSPINCHASEALGO_H
#define CAMERA_RACE_ALLSPINCHASEALGO_H
#pragma interface

// The chase cameras of the handplant, the superpipe and the time after the finish.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "camera/cameraalgorithms.h"

struct cRiderCameraTarget;

// The slow camera, for a handplant: swings gently behind the rider.
struct cSPOKEChaseAlgorithm : public cLookAtChaseAlgorithm {
    t4Vector LastLookDir;               // 0x390

    cSPOKEChaseAlgorithm();
    virtual ~cSPOKEChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();

    t4Vector getRiderPosition();
    t4Vector getDesiredPosition(const t4Vector& vel);
};

CHECK_OFFSET(cSPOKEChaseAlgorithm, LastLookDir, 0x390);
CHECK_SIZE(cSPOKEChaseAlgorithm, 0x3A0);
RETAIL_VTABLE_ALIAS("_vt$20cSPOKEChaseAlgorithm", "cSPOKEChaseAlgorithm_vtbl")

// Rides down the middle of a superpipe, level with the rider.
struct cSUPERPIPEChaseAlgorithm : public cLookAtChaseAlgorithm {
    t4Vector Point1;                    // 0x390 two points on the pipe's axis
    t4Vector Point2;                    // 0x3A0

    cSUPERPIPEChaseAlgorithm(const t4Vector& point1, const t4Vector& point2);
    virtual ~cSUPERPIPEChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();

    t4Vector getIdealPosition();
    t4Vector getIdealTargetPos();
};

CHECK_OFFSET(cSUPERPIPEChaseAlgorithm, Point1, 0x390);
CHECK_OFFSET(cSUPERPIPEChaseAlgorithm, Point2, 0x3A0);
CHECK_SIZE(cSUPERPIPEChaseAlgorithm, 0x3B0);
RETAIL_VTABLE_ALIAS("_vt$24cSUPERPIPEChaseAlgorithm", "cSUPERPIPEChaseAlgorithm_vtbl")

// After the finish: swings slowly from side to side behind the way the rider came in.
struct cPOST_RACE_1ChaseAlgorithm : public cLookAtChaseAlgorithm {
    t4Vector StartDir;                  // 0x390 level, length 1
    int AgeInFrames;                    // 0x3A0

    cPOST_RACE_1ChaseAlgorithm(cRiderCameraTarget* target);
    virtual ~cPOST_RACE_1ChaseAlgorithm();
    virtual void snap(int subjectID);
    virtual void update();
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg);
    virtual float getRestDrop();
};

CHECK_OFFSET(cPOST_RACE_1ChaseAlgorithm, StartDir, 0x390);
CHECK_OFFSET(cPOST_RACE_1ChaseAlgorithm, AgeInFrames, 0x3A0);
CHECK_SIZE(cPOST_RACE_1ChaseAlgorithm, 0x3B0);
RETAIL_VTABLE_ALIAS("_vt$26cPOST_RACE_1ChaseAlgorithm", "cPOST_RACE_1ChaseAlgorithm_vtbl")

#endif /* CAMERA_RACE_ALLSPINCHASEALGO_H */
