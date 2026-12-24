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

    cSPOKEChaseAlgorithm() __asm__("cSPOKEChaseAlgorithm_cSPOKEChaseAlgorithm");
    virtual ~cSPOKEChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cSPOKEChaseAlgorithm_snap");
    virtual void update() __asm__("cSPOKEChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cSPOKEChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cSPOKEChaseAlgorithm_getRestDrop");

    t4Vector getRiderPosition() __asm__("cSPOKEChaseAlgorithm_getRiderPosition");
    t4Vector getDesiredPosition(const t4Vector& vel) __asm__("cSPOKEChaseAlgorithm_getDesiredPosition");
};

CHECK_OFFSET(cSPOKEChaseAlgorithm, LastLookDir, 0x390);
CHECK_SIZE(cSPOKEChaseAlgorithm, 0x3A0);
RETAIL_VTABLE_ALIAS("_vt$20cSPOKEChaseAlgorithm", "cSPOKEChaseAlgorithm_vtbl")

// Rides down the middle of a superpipe, level with the rider.
struct cSUPERPIPEChaseAlgorithm : public cLookAtChaseAlgorithm {
    t4Vector Point1;                    // 0x390 two points on the pipe's axis
    t4Vector Point2;                    // 0x3A0

    cSUPERPIPEChaseAlgorithm(const t4Vector& point1, const t4Vector& point2)
        __asm__("cSUPERPIPEChaseAlgorithm_cSUPERPIPEChaseAlgorithm");
    virtual ~cSUPERPIPEChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cSUPERPIPEChaseAlgorithm_snap");
    virtual void update() __asm__("cSUPERPIPEChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cSUPERPIPEChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cSUPERPIPEChaseAlgorithm_getRestDrop");

    t4Vector getIdealPosition() __asm__("cSUPERPIPEChaseAlgorithm_getIdealPosition");
    t4Vector getIdealTargetPos() __asm__("cSUPERPIPEChaseAlgorithm_getIdealTargetPos");
};

CHECK_OFFSET(cSUPERPIPEChaseAlgorithm, Point1, 0x390);
CHECK_OFFSET(cSUPERPIPEChaseAlgorithm, Point2, 0x3A0);
CHECK_SIZE(cSUPERPIPEChaseAlgorithm, 0x3B0);
RETAIL_VTABLE_ALIAS("_vt$24cSUPERPIPEChaseAlgorithm", "cSUPERPIPEChaseAlgorithm_vtbl")

// After the finish: swings slowly from side to side behind the way the rider came in.
struct cPOST_RACE_1ChaseAlgorithm : public cLookAtChaseAlgorithm {
    t4Vector StartDir;                  // 0x390 level, length 1
    int AgeInFrames;                    // 0x3A0

    cPOST_RACE_1ChaseAlgorithm(cRiderCameraTarget* target)
        __asm__("cPOST_RACE_1ChaseAlgorithm_cPOST_RACE_1ChaseAlgorithm");
    virtual ~cPOST_RACE_1ChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cPOST_RACE_1ChaseAlgorithm_snap");
    virtual void update() __asm__("cPOST_RACE_1ChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cPOST_RACE_1ChaseAlgorithm_getRaceCamFinalPhaseData__FPvT0");
    virtual float getRestDrop() __asm__("cPOST_RACE_1ChaseAlgorithm_getRestDrop__FPv");
};

CHECK_OFFSET(cPOST_RACE_1ChaseAlgorithm, StartDir, 0x390);
CHECK_OFFSET(cPOST_RACE_1ChaseAlgorithm, AgeInFrames, 0x3A0);
CHECK_SIZE(cPOST_RACE_1ChaseAlgorithm, 0x3B0);
RETAIL_VTABLE_ALIAS("_vt$26cPOST_RACE_1ChaseAlgorithm", "cPOST_RACE_1ChaseAlgorithm_vtbl")

#endif /* CAMERA_RACE_ALLSPINCHASEALGO_H */
