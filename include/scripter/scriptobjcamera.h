#ifndef SCRIPTER_SCRIPTOBJCAMERA_H
#define SCRIPTER_SCRIPTOBJCAMERA_H
#pragma interface

// cScriptObjCamera: a script-driven camera object: a camera entity (mpCameraEntity), its weight in the camera
// manager's blend (mWeight), the algorithm that moves it (mpCameraAlgorithm), the player it serves and its base
// transform / rotation. The camera manager points at two (On Tour cScriptObjCameraManager::mpCameraObjects[2]).
// Methods in scripter/ssxscriptengine and scripter/all_in_one_scripter.
//
// Size 0x80 (On Tour's; retail's methods reach mViewIndex at size - 4). Base cScriptObject (scripter/scriptobj.h,
// 0x10; the ctor gets 1, keScriptObjectType_Camera) with its vptr at 0xC: cScriptObjCamera_vtbl (7 slots: 1 the
// implicit destructor, out of line as cScriptObjCamera__cScriptObjCamera; 2-7 this class's overrides). Member names,
// order and offsets are EA's, from SSX On Tour's PSP DWARF ([O]), and every retail access in the methods falls on a
// member start. Enums and bools are words.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "scripter/scriptobj.h"

struct cScriptAlgorithm;
struct cScriptEntityCamera;
struct cScriptObjCameraManager;

struct cScriptObjCamera : public cScriptObject {
    // cScriptObject: [R] the ctor's base gets type 1 (camera); [U] cScriptObjCameraManager_RemoveCameraObject matches
    //   cameras by mObjID; the vptr 0xC [R] cScriptObjCamera_vtbl (ctor); [U] SetCameraEntity's virtual calls
    cScriptObjCameraManager* mpCameraManager; // 0x010 [O]
    cScriptEntityCamera* mpCameraEntity;      // 0x014 [O]
    float mWeight;                            // 0x018 [O]
    cScriptAlgorithm* mpCameraAlgorithm;      // 0x01C [O]
    int mPlayerID;                            // 0x020 [O]
    char unk_024[0xC];                        // 0x024 padding
    t4Matrix mBaseTransform;                  // 0x030 [O]
    float mBaseRotX;                          // 0x070 [O]
    float mBaseRotY;                          // 0x074 [O]
    float mBaseRotZ;                          // 0x078 [O]
    int mViewIndex;                           // 0x07C [O]

    // Methods bound to their retail symbols by asm labels; the virtuals in cScriptObjCamera_vtbl's slot order.
    cScriptObjCamera(int viewIndex) __asm__("cScriptObjCamera_cScriptObjCamera");
    virtual void PauseObjScript() __asm__("cScriptObjCamera_PauseObjScript");                       // 2
    virtual void ResumeObjScript() __asm__("cScriptObjCamera_ResumeObjScript");                     // 3
    virtual void OnStartObjectUse(int playerID) __asm__("cScriptObjCamera_OnStartObjectUse");       // 4
    virtual void OnEndObjectUse(int playerID) __asm__("cScriptObjCamera_OnEndObjectUse");           // 5
    virtual int GetNumScriptEntities() __asm__("cScriptObjCamera_GetNumScriptEntities");            // 6
    virtual cScriptEntity* GetScriptEntity(int index) __asm__("cScriptObjCamera_GetScriptEntity");  // 7
    void SetCameraManager(cScriptObjCameraManager* val) __asm__("cScriptObjCamera_SetCameraManager__FPvi");
    void SetCameraEntity(cScriptEntityCamera* anim) __asm__("cScriptObjCamera_SetCameraEntity");
    void SetCameraWeight(float val) __asm__("cScriptObjCamera_SetCameraWeight__FPvf");
    bool IsInUseByPlayer(int val) __asm__("cScriptObjCamera_IsInUseByPlayer");
    cScriptEntityCamera* GetCameraEntity() __asm__("cScriptObjCamera_GetCameraEntity");
    t4Matrix* GetBaseTransform() __asm__("cScriptObjCamera_GetBaseTransform");
    float GetCameraWeight() __asm__("cScriptObjCamera_GetCameraWeight");
    float GetBaseRotX() __asm__("cScriptObjCamera_GetBaseRotX");
    float GetBaseRotY() __asm__("cScriptObjCamera_GetBaseRotY");
    float GetBaseRotZ() __asm__("cScriptObjCamera_GetBaseRotZ");
    int GetViewIndex() __asm__("cScriptObjCamera_GetViewIndex");
    cScriptObjCameraManager* GetCameraManager() __asm__("cScriptObjCamera_GetCameraManager");
    void SetCameraAlgorithm(cScriptAlgorithm* algorithm) __asm__("cScriptObjCamera_SetCameraAlgorithm");
    cScriptAlgorithm* GetCameraAlgorithm() __asm__("cScriptObjCamera_GetCameraAlgorithm");
};

CHECK_OFFSET(cScriptObjCamera, mpCameraManager, 0x010);
CHECK_OFFSET(cScriptObjCamera, mpCameraEntity, 0x014);
CHECK_OFFSET(cScriptObjCamera, mWeight, 0x018);
CHECK_OFFSET(cScriptObjCamera, mpCameraAlgorithm, 0x01C);
CHECK_OFFSET(cScriptObjCamera, mPlayerID, 0x020);
CHECK_OFFSET(cScriptObjCamera, mBaseTransform, 0x030);
CHECK_OFFSET(cScriptObjCamera, mBaseRotX, 0x070);
CHECK_OFFSET(cScriptObjCamera, mBaseRotY, 0x074);
CHECK_OFFSET(cScriptObjCamera, mBaseRotZ, 0x078);
CHECK_OFFSET(cScriptObjCamera, mViewIndex, 0x07C);
CHECK_SIZE(cScriptObjCamera, 0x80);
RETAIL_VTABLE_ALIAS("_vt$16cScriptObjCamera", "cScriptObjCamera_vtbl")

#endif
