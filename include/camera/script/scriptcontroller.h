#ifndef CAMERA_SCRIPT_SCRIPTCONTROLLER_H
#define CAMERA_SCRIPT_SCRIPTCONTROLLER_H
#pragma interface

// cScriptCameraController: the cut-scene camera controller of a cCamera (cCamera::ScriptController, camera/camera.h
// +0xAC). It owns the view's two script camera objects (cScriptObjCamera, scripter/scriptobjcamera.h); when a script
// camera starts, addCamera creates the camera algorithm for its entity type (manual, target/point, subject/target,
// algorithmic/relative), binds it to the camera object and inserts it into the algorithm list; update blends the
// algorithms by each camera object's weight (smoothstep) and runs them; removeCamera takes one out again.
// EA's source: d:/ssx/code/source/camera/script/scriptcontroller.cpp (July 2003 preview assert strings). Retail
// methods: unit camera/script/scriptcontroller (0x00168FE8 ctor .. 0x00169368 update).
//
// Size 0x20: [R] cCamera_cCamera allocates it with `new ("Script Cam Controller")` (0x20, camera/camera.cpp); the
// ctor writes up to 0x1C. [O] On Tour: 0x20 (IsActive 0x18 as a bool, ScriptObj 0x1C).
// Retail vtable cScriptCameraController_vtbl (0x0045C428, 4 slots: 1 dtor, 2 update, 3 cCameraController_snap,
// 4 cCameraController_snapCurrent) at 0x14.
//
// A real C++ class (`#pragma interface`: no unit emits its vtable; the equate binds g++'s name to the retail table):
// cScriptCameraController : cCameraController (0x18; camera/cameracontroller.h). Evidence tags:
//   [R] retail ctor cScriptCameraController_cScriptCameraController (allocation tags "ScriptObjCamArray" 8,
//       "ScriptObjCam" 0x80), the dtor, the allocation size;
//   [P] tools/layout_xlate.py: 3 paired methods show 0x8, 0x10, 0x14, 0x1C unchanged; the preview's inline
//       IsControllerActive reads 0x18 (bracketed 0x14..0x1C);
//   [U] how retail code uses the field;
//   [O] SSX On Tour's DWARF (cCameraController 0x18, cScriptCameraController 0x20).

#include "layout.h"
#include "vtable.h"
#include "camera/cameracontroller.h"

struct cCamera;
struct cScriptObjCamera;

struct cScriptCameraController : public cCameraController {
    // A script camera entity's kind, cScriptPlayerEntity_GetType's result (names ours, from the algorithm name strings
    // addCamera tags each with: "Manual", "Target", "Subject" and "Algorithmic Script Camera Algo"). [U] addCamera
    // builds a manual, point, target or relative script algorithm for them and ignores other kinds.
    enum eScriptCameraKind {
        kScriptCam_Manual = 0, kScriptCam_Target = 1, kScriptCam_Subject = 2, kScriptCam_Algorithmic = 3
    };
    // --- cCameraController's members (On Tour: 0x18; camera/cameracontroller.h), with notes:
    //   Type 0x00 [O] eCamControllerType; [R] base ctor 0, then 3 (script)
    //   BlendType 0x04 [O] eCamBlendType; [R] base ctor 0
    //   AlgorithmList 0x08 [O]; [R] base ctor: cMemMan_alloc(8, "Algorithm List"); [U] addAlgorithm inserts into it
    //       (cCameraAlgoList_insert, weight 1.0), removeCamera removes from it, update walks its nodes;
    //       cCameraController_snap / snapCurrent
    //   Input 0x0C [O]; [R] base ctor 0
    //   Camera 0x10 [O]; [R] the ctor's camera argument (cCamera_cCamera passes itself); [U] cCameraController_snap /
    //       snapCurrent
    //   the vptr 0x14 [R] cScriptCameraController_vtbl (ctor and dtor)
    // --- cScriptCameraController
    int IsActive;                   // 0x18 [O] bool (word here); [P] IsControllerActive (lw 0x18); [R] ctor 0;
                                    //      [U] addCamera sets 1; removeCamera works only while set and clears it
                                    //      when the algorithm list empties
    cScriptObjCamera** ScriptObj;   // 0x1C [O]; [R] ctor: operator new(8, "ScriptObjCamArray"), then 2 x
                                    //      cScriptObjCamera_cScriptObjCamera(cMemMan_alloc(0x80, "ScriptObjCam"),
                                    //      viewIndex) + cScriptObject_InitScriptObject; [U] the dtor deinitialises and
                                    //      deletes both, then frees the array

    // Methods bound to their retail symbols by asm labels; the virtuals in cScriptCameraController_vtbl's slot order
    // (slots 3 / 4 are cCameraController's snap / snapCurrent).
    cScriptCameraController(int viewIndex, cCamera* camera)
        __asm__("cScriptCameraController_cScriptCameraController");
    ~cScriptCameraController();                                             // 1 (_$_23cScriptCameraController)
    virtual void update() __asm__("cScriptCameraController_update");        // 2
    void addCamera(cScriptObjCamera* cam) __asm__("cScriptCameraController_addCamera");
    void removeCamera(cScriptObjCamera* algo) __asm__("cScriptCameraController_removeCamera");
    void addAlgorithm(cCameraAlgorithm* algo, bool deleteAlgorithmOnDestruction)
        __asm__("cScriptCameraController_addAlgorithm");
    int IsControllerActive() __asm__("cScriptCameraController_IsControllerActive");
};

CHECK_OFFSET(cScriptCameraController, IsActive, 0x18);
CHECK_OFFSET(cScriptCameraController, ScriptObj, 0x1C);
CHECK_SIZE(cScriptCameraController, 0x20);
RETAIL_VTABLE_ALIAS("_vt$23cScriptCameraController", "cScriptCameraController_vtbl")

#endif /* CAMERA_SCRIPT_SCRIPTCONTROLLER_H */
