#ifndef CAMERA_RACE_DIRECTIONCHASEALGO_H
#define CAMERA_RACE_DIRECTIONCHASEALGO_H
#pragma interface

// The race's own chase cameras: near, normal and far, and one that always looks along a compass direction.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "camera/cameraalgorithms.h"

// The near camera.
struct cDEFAULT_2ChaseAlgorithm : public cLookAtChaseAlgorithm {
    cDEFAULT_2ChaseAlgorithm() __asm__("cDEFAULT_2ChaseAlgorithm_cDEFAULT_2ChaseAlgorithm");
    virtual ~cDEFAULT_2ChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cDEFAULT_2ChaseAlgorithm_snap");
    virtual void update() __asm__("cDEFAULT_2ChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cDEFAULT_2ChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cDEFAULT_2ChaseAlgorithm_getRestDrop");
};

CHECK_SIZE(cDEFAULT_2ChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$24cDEFAULT_2ChaseAlgorithm", "cDEFAULT_2ChaseAlgorithm_vtbl")

// The normal camera; cCamera blends the others into one of these.
struct cDEFAULT_3ChaseAlgorithm : public cLookAtChaseAlgorithm {
    cDEFAULT_3ChaseAlgorithm() __asm__("cDEFAULT_3ChaseAlgorithm_cDEFAULT_3ChaseAlgorithm");
    virtual ~cDEFAULT_3ChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cDEFAULT_3ChaseAlgorithm_snap");
    virtual void update() __asm__("cDEFAULT_3ChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cDEFAULT_3ChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cDEFAULT_3ChaseAlgorithm_getRestDrop");
};

CHECK_SIZE(cDEFAULT_3ChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$24cDEFAULT_3ChaseAlgorithm", "cDEFAULT_3ChaseAlgorithm_vtbl")

// The far camera.
struct cDEFAULT_4ChaseAlgorithm : public cLookAtChaseAlgorithm {
    cDEFAULT_4ChaseAlgorithm() __asm__("cDEFAULT_4ChaseAlgorithm_cDEFAULT_4ChaseAlgorithm");
    virtual ~cDEFAULT_4ChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cDEFAULT_4ChaseAlgorithm_snap");
    virtual void update() __asm__("cDEFAULT_4ChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cDEFAULT_4ChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cDEFAULT_4ChaseAlgorithm_getRestDrop");
};

CHECK_SIZE(cDEFAULT_4ChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$24cDEFAULT_4ChaseAlgorithm", "cDEFAULT_4ChaseAlgorithm_vtbl")

// Looks along a compass direction, whichever way the rider goes.
struct cDirectionChaseAlgorithm : public cLookAtChaseAlgorithm {
    enum eCamDirection {
        DIR_N = 0, DIR_NW = 1, DIR_W = 2, DIR_SW = 3, DIR_S = 4, DIR_SE = 5, DIR_E = 6, DIR_NE = 7, DIR_NUM = 8
    };

    float Angle;                        // 0x390 radians

    cDirectionChaseAlgorithm(eCamDirection dir) __asm__("cDirectionChaseAlgorithm_cDirectionChaseAlgorithm");
    virtual ~cDirectionChaseAlgorithm();
    virtual void snap(int subjectID) __asm__("cDirectionChaseAlgorithm_snap");
    virtual void update() __asm__("cDirectionChaseAlgorithm_update");
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cDirectionChaseAlgorithm_getRaceCamFinalPhaseData");
    virtual float getRestDrop() __asm__("cDirectionChaseAlgorithm_getRestDrop__FPv");
};

CHECK_OFFSET(cDirectionChaseAlgorithm, Angle, 0x390);
CHECK_SIZE(cDirectionChaseAlgorithm, 0x3A0);
RETAIL_VTABLE_ALIAS("_vt$24cDirectionChaseAlgorithm", "cDirectionChaseAlgorithm_vtbl")

#endif /* CAMERA_RACE_DIRECTIONCHASEALGO_H */
