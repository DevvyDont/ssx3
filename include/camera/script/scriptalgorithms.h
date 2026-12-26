#ifndef CAMERA_SCRIPT_SCRIPTALGORITHMS_H
#define CAMERA_SCRIPT_SCRIPTALGORITHMS_H
#pragma interface

// The cameras of the scripts (the cut scenes). A script's camera entity (cScriptObjCamera) gets one of four by its
// type, from cScriptCameraController::addCamera; each frame it reads the entity's values and makes a camera of them.
//
//   cCameraAlgorithm
//    +- cScriptAlgorithm
//        +- cScriptManualAlgorithm       stands and looks where the script says
//        +- cScriptPointAlgorithm        circles a point: a distance, a heading and a pitch
//        +- cScriptTargetAlgorithm       stands where the script says and looks at a rider
//        +- cScriptRelativeAlgorithm     follows a rider at a distance, a heading and a pitch
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/ssxscriptengine.md.

#include "layout.h"
#include "vtable.h"
#include "camera/cameraalgorithms.h"
#include "bx/math3d.h"
#include "camera/camerajitterer.h"

struct cScriptObjCamera;
struct cScriptCameraController;

// The entities' values in this frame (scripter/scriptdbobject.h). Angles and the field of view are in degrees; places
// are relative to the script object's base transform.
struct tSSXFrameCameraManual {
    float posX;                         // 0x00
    float posY;                         // 0x04
    float posZ;                         // 0x08
    float targetX;                      // 0x0C
    float targetY;                      // 0x10
    float targetZ;                      // 0x14
    float roll;                         // 0x18
    float fov;                          // 0x1C
    float jitterFocus;                  // 0x20
    float jitterRoll;                   // 0x24
};

CHECK_OFFSET(tSSXFrameCameraManual, posX, 0x00);
CHECK_OFFSET(tSSXFrameCameraManual, posY, 0x04);
CHECK_OFFSET(tSSXFrameCameraManual, posZ, 0x08);
CHECK_OFFSET(tSSXFrameCameraManual, targetX, 0x0C);
CHECK_OFFSET(tSSXFrameCameraManual, targetY, 0x10);
CHECK_OFFSET(tSSXFrameCameraManual, targetZ, 0x14);
CHECK_OFFSET(tSSXFrameCameraManual, roll, 0x18);
CHECK_OFFSET(tSSXFrameCameraManual, fov, 0x1C);
CHECK_OFFSET(tSSXFrameCameraManual, jitterFocus, 0x20);
CHECK_OFFSET(tSSXFrameCameraManual, jitterRoll, 0x24);
CHECK_SIZE(tSSXFrameCameraManual, 0x28);

struct tSSXFrameCameraTarget {
    float targetX;                      // 0x00
    float targetY;                      // 0x04
    float targetZ;                      // 0x08
    float targetDistance;               // 0x0C
    float pitch;                        // 0x10
    float heading;                      // 0x14
    float roll;                         // 0x18
    float fov;                          // 0x1C
    float jitterFocus;                  // 0x20
    float jitterRoll;                   // 0x24
};

CHECK_OFFSET(tSSXFrameCameraTarget, targetX, 0x00);
CHECK_OFFSET(tSSXFrameCameraTarget, targetY, 0x04);
CHECK_OFFSET(tSSXFrameCameraTarget, targetZ, 0x08);
CHECK_OFFSET(tSSXFrameCameraTarget, targetDistance, 0x0C);
CHECK_OFFSET(tSSXFrameCameraTarget, pitch, 0x10);
CHECK_OFFSET(tSSXFrameCameraTarget, heading, 0x14);
CHECK_OFFSET(tSSXFrameCameraTarget, roll, 0x18);
CHECK_OFFSET(tSSXFrameCameraTarget, fov, 0x1C);
CHECK_OFFSET(tSSXFrameCameraTarget, jitterFocus, 0x20);
CHECK_OFFSET(tSSXFrameCameraTarget, jitterRoll, 0x24);
CHECK_SIZE(tSSXFrameCameraTarget, 0x28);

struct tSSXFrameCameraSubject {
    float posX;                         // 0x00
    float posY;                         // 0x04
    float posZ;                         // 0x08
    float targetLeadDistance;           // 0x0C the point it looks at: in front of the rider
    float targetLeadHeight;             // 0x10 and above
    float roll;                         // 0x14
    float fov;                          // 0x18
    float jitterFocus;                  // 0x1C
    float jitterRoll;                   // 0x20
};

CHECK_OFFSET(tSSXFrameCameraSubject, posX, 0x00);
CHECK_OFFSET(tSSXFrameCameraSubject, posY, 0x04);
CHECK_OFFSET(tSSXFrameCameraSubject, posZ, 0x08);
CHECK_OFFSET(tSSXFrameCameraSubject, targetLeadDistance, 0x0C);
CHECK_OFFSET(tSSXFrameCameraSubject, targetLeadHeight, 0x10);
CHECK_OFFSET(tSSXFrameCameraSubject, roll, 0x14);
CHECK_OFFSET(tSSXFrameCameraSubject, fov, 0x18);
CHECK_OFFSET(tSSXFrameCameraSubject, jitterFocus, 0x1C);
CHECK_OFFSET(tSSXFrameCameraSubject, jitterRoll, 0x20);
CHECK_SIZE(tSSXFrameCameraSubject, 0x24);

struct tSSXFrameCameraAlgorithmic {
    float targetLeadDistance;           // 0x00
    float targetLeadHeight;             // 0x04
    float optimalTargetDistance;        // 0x08 from the point it looks at
    float optimalPitch;                 // 0x0C
    float optimalHeading;               // 0x10
    float roll;                         // 0x14
    float fov;                          // 0x18
    float jitterFocus;                  // 0x1C
    float jitterRoll;                   // 0x20
};

CHECK_OFFSET(tSSXFrameCameraAlgorithmic, targetLeadDistance, 0x00);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, targetLeadHeight, 0x04);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, optimalTargetDistance, 0x08);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, optimalPitch, 0x0C);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, optimalHeading, 0x10);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, roll, 0x14);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, fov, 0x18);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, jitterFocus, 0x1C);
CHECK_OFFSET(tSSXFrameCameraAlgorithmic, jitterRoll, 0x20);
CHECK_SIZE(tSSXFrameCameraAlgorithmic, 0x24);

struct cScriptAlgorithm : public cCameraAlgorithm {
    cScriptObjCamera* ScriptObj;        // 0x14
    cScriptCameraController* Controller; // 0x18
    char unk_1C[0x4];                   // 0x1C
    t4Vector Target;                    // 0x20 the point it looks at

    cScriptAlgorithm();
    void setScriptObj(cScriptObjCamera* scriptObj);
    virtual t4Vector getTargetPos() { return Target; }
    cScriptObjCamera* getScriptObj();
};

CHECK_OFFSET(cScriptAlgorithm, ScriptObj, 0x14);
CHECK_OFFSET(cScriptAlgorithm, Controller, 0x18);
CHECK_OFFSET(cScriptAlgorithm, unk_1C, 0x1C);
CHECK_OFFSET(cScriptAlgorithm, Target, 0x20);
CHECK_SIZE(cScriptAlgorithm, 0x30);
RETAIL_VTABLE_ALIAS("_vt$16cScriptAlgorithm", "cScriptAlgorithm_vtbl")

struct cScriptManualAlgorithm : public cScriptAlgorithm {
    t4Vector Position;                  // 0x30
    float Roll;                         // 0x40
    float Heading;                      // 0x44
    float Pitch;                        // 0x48
    tSSXFrameCameraManual FrameInfo;    // 0x4C
    cCameraJitterer Jitterer;           // 0x74
    char unk_A4[0xC];                   // 0xA4

    cScriptManualAlgorithm();
    virtual ~cScriptManualAlgorithm() {}
    virtual tPose getPose();
    virtual void snap(int subjectID);
    virtual void snapCurrent();
    virtual void update();
};

CHECK_OFFSET(cScriptManualAlgorithm, Position, 0x30);
CHECK_OFFSET(cScriptManualAlgorithm, Roll, 0x40);
CHECK_OFFSET(cScriptManualAlgorithm, Heading, 0x44);
CHECK_OFFSET(cScriptManualAlgorithm, Pitch, 0x48);
CHECK_OFFSET(cScriptManualAlgorithm, FrameInfo, 0x4C);
CHECK_OFFSET(cScriptManualAlgorithm, Jitterer, 0x74);
CHECK_OFFSET(cScriptManualAlgorithm, unk_A4, 0xA4);
CHECK_SIZE(cScriptManualAlgorithm, 0xB0);
RETAIL_VTABLE_ALIAS("_vt$22cScriptManualAlgorithm", "cScriptManualAlgorithm_vtbl")

struct cScriptPointAlgorithm : public cScriptAlgorithm {
    t4Vector Position;                  // 0x30
    float Roll;                         // 0x40
    float Heading;                      // 0x44
    float Pitch;                        // 0x48
    tSSXFrameCameraTarget FrameInfo;    // 0x4C
    cCameraJitterer Jitterer;           // 0x74
    char unk_A4[0xC];                   // 0xA4

    cScriptPointAlgorithm();
    virtual ~cScriptPointAlgorithm() {}
    virtual tPose getPose();
    virtual void snap(int subjectID);
    virtual void snapCurrent();
    virtual void update();
};

CHECK_OFFSET(cScriptPointAlgorithm, Position, 0x30);
CHECK_OFFSET(cScriptPointAlgorithm, Roll, 0x40);
CHECK_OFFSET(cScriptPointAlgorithm, Heading, 0x44);
CHECK_OFFSET(cScriptPointAlgorithm, Pitch, 0x48);
CHECK_OFFSET(cScriptPointAlgorithm, FrameInfo, 0x4C);
CHECK_OFFSET(cScriptPointAlgorithm, Jitterer, 0x74);
CHECK_OFFSET(cScriptPointAlgorithm, unk_A4, 0xA4);
CHECK_SIZE(cScriptPointAlgorithm, 0xB0);
RETAIL_VTABLE_ALIAS("_vt$21cScriptPointAlgorithm", "cScriptPointAlgorithm_vtbl")

struct cScriptTargetAlgorithm : public cScriptAlgorithm {
    t4Vector Position;                  // 0x30
    float Roll;                         // 0x40
    float Heading;                      // 0x44
    float Pitch;                        // 0x48
    tSSXFrameCameraSubject FrameInfo;   // 0x4C
    cCameraJitterer Jitterer;           // 0x70

    cScriptTargetAlgorithm();
    virtual ~cScriptTargetAlgorithm() {}
    virtual tPose getPose();
    virtual void snap(int subjectID);
    virtual void snapCurrent();
    virtual void update();
};

CHECK_OFFSET(cScriptTargetAlgorithm, Position, 0x30);
CHECK_OFFSET(cScriptTargetAlgorithm, Roll, 0x40);
CHECK_OFFSET(cScriptTargetAlgorithm, Heading, 0x44);
CHECK_OFFSET(cScriptTargetAlgorithm, Pitch, 0x48);
CHECK_OFFSET(cScriptTargetAlgorithm, FrameInfo, 0x4C);
CHECK_OFFSET(cScriptTargetAlgorithm, Jitterer, 0x70);
CHECK_SIZE(cScriptTargetAlgorithm, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$22cScriptTargetAlgorithm", "cScriptTargetAlgorithm_vtbl")

struct cScriptRelativeAlgorithm : public cScriptAlgorithm {
    t4Vector Position;                  // 0x30
    float Roll;                         // 0x40
    float Heading;                      // 0x44
    float Pitch;                        // 0x48
    tSSXFrameCameraAlgorithmic FrameInfo; // 0x4C
    cCameraJitterer Jitterer;           // 0x70

    cScriptRelativeAlgorithm();
    virtual ~cScriptRelativeAlgorithm() {}
    virtual tPose getPose();
    virtual void snap(int subjectID);
    virtual void snapCurrent();
    virtual void update();
};

CHECK_OFFSET(cScriptRelativeAlgorithm, Position, 0x30);
CHECK_OFFSET(cScriptRelativeAlgorithm, Roll, 0x40);
CHECK_OFFSET(cScriptRelativeAlgorithm, Heading, 0x44);
CHECK_OFFSET(cScriptRelativeAlgorithm, Pitch, 0x48);
CHECK_OFFSET(cScriptRelativeAlgorithm, FrameInfo, 0x4C);
CHECK_OFFSET(cScriptRelativeAlgorithm, Jitterer, 0x70);
CHECK_SIZE(cScriptRelativeAlgorithm, 0xA0);
RETAIL_VTABLE_ALIAS("_vt$24cScriptRelativeAlgorithm", "cScriptRelativeAlgorithm_vtbl")

#endif /* CAMERA_SCRIPT_SCRIPTALGORITHMS_H */
