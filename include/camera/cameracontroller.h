#ifndef CAMERA_CAMERACONTROLLER_H
#define CAMERA_CAMERACONTROLLER_H
#pragma interface

// cCameraController: what drives a cCamera. It holds the algorithms and blends from one to the next. A camera has
// three: the free one's (cManualCameraController), the chase camera's (camera/race/racecontroller.h) and the
// cut-scenes' (camera/script/scriptcontroller.h).
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "camera/camalgotype.h"

struct cCameraAlgoList;
struct cInput;
struct cCamera;
struct cCameraAlgorithm;
struct cManualCameraAlgorithm;
struct cEditorCameraAlgorithm;

enum eCamControllerType {
    CAMERA_CONTROLLER_GENERIC = 0, CAMERA_CONTROLLER_MANUAL = 1, CAMERA_CONTROLLER_CHASE = 2,
    CAMERA_CONTROLLER_SCRIPT = 3, NUM_CAMERA_CONTROLLERS = 4
};

enum eCamBlendType { CAMERA_BLEND_NORMAL = 0, CAMERA_BLEND_LOCK_ON_TARGET = 1 };

struct cCameraController {
    eCamControllerType Type;            // 0x00
    eCamBlendType BlendType;            // 0x04
    cCameraAlgoList* AlgorithmList;     // 0x08 owned
    cInput* Input;                      // 0x0C
    cCamera* Camera;                    // 0x10
    // 0x14 the vtable pointer

    cCameraController(cCamera* camera);
    virtual ~cCameraController();                                               // 1
    virtual void update();             // 2
    virtual void snap(int subjectID);         // 3
    virtual void snapCurrent();        // 4
    void clearAlgorithms();
    eCamControllerType getType();
    eCamBlendType getBlendType();
    cCameraAlgoList* getAlgorithmList();
};

CHECK_OFFSET(cCameraController, Type, 0x00);
CHECK_OFFSET(cCameraController, BlendType, 0x04);
CHECK_OFFSET(cCameraController, AlgorithmList, 0x08);
CHECK_OFFSET(cCameraController, Input, 0x0C);
CHECK_OFFSET(cCameraController, Camera, 0x10);
CHECK_SIZE(cCameraController, 0x18);
RETAIL_VTABLE_ALIAS("_vt$17cCameraController", "cCameraController_vtbl")

// The free camera's controller: a developer's tool. Its list holds one algorithm, the manual or the editor one.
struct cManualCameraController : public cCameraController {
    cManualCameraAlgorithm* ManualAlgo; // 0x18
    cEditorCameraAlgorithm* EditorAlgo; // 0x1C

    cManualCameraController(cCamera* camera);
    ~cManualCameraController();
    virtual void update();
    virtual void snap(int subjectID);
    virtual void snapCurrent();
    void addAlgorithm(cCameraAlgorithm* algo, bool deleteAlgorithmOnDestruction);
    void setCurrentAlgorithmType(eCamAlgoType type);
    eCamAlgoType getCurrentAlgorithmType();
    cManualCameraAlgorithm* getManualAlgo();
    cEditorCameraAlgorithm* getEditorAlgo();
};

CHECK_OFFSET(cManualCameraController, ManualAlgo, 0x18);
CHECK_OFFSET(cManualCameraController, EditorAlgo, 0x1C);
CHECK_SIZE(cManualCameraController, 0x20);
RETAIL_VTABLE_ALIAS("_vt$23cManualCameraController", "cManualCameraController_vtbl")

#endif /* CAMERA_CAMERACONTROLLER_H */
