#ifndef SCRIPTER_SCRIPTOBJCAMERA_H
#define SCRIPTER_SCRIPTOBJCAMERA_H
#pragma interface

// cScriptObjCamera: one camera of a script. While a script uses it (OnStartObjectUse), it is with the view's
// cScriptCameraController, which moves the view by the camera's algorithm; two at a time are blended by their weights
// (cScriptObjCameraManager).
//
// The names are EA's, from SSX On Tour's debug data. Where the layout comes from: docs/classes/ssxscriptengine.md.

#include "layout.h"
#include "vtable.h"
#include "bx/math3d.h"
#include "scripter/scriptobj.h"

struct cScriptAlgorithm;
struct cScriptEntityCamera;
struct cScriptObjCameraManager;

struct cScriptObjCamera : public cScriptObject {
    cScriptObjCameraManager* mpCameraManager;   // 0x010
    cScriptEntityCamera* mpCameraEntity;        // 0x014 the entity it plays, 0 when it is not in use
    float mWeight;                              // 0x018 0 to 1
    cScriptAlgorithm* mpCameraAlgorithm;        // 0x01C
    int mPlayerID;                              // 0x020 the script player's (cScriptPlayerMain::mID), or -1
    char unk_024[0xC];
    t4Matrix mBaseTransform;                    // 0x030 where the script's own positions start from
    float mBaseRotX;                            // 0x070 and its angles, radians
    float mBaseRotY;                            // 0x074
    float mBaseRotZ;                            // 0x078
    int mViewIndex;                             // 0x07C

    cScriptObjCamera(int viewIndex);
    virtual void PauseObjScript();
    virtual void ResumeObjScript();
    virtual void OnStartObjectUse(int playerID);
    virtual void OnEndObjectUse(int playerID);
    virtual int GetNumScriptEntities() { return 0; }
    virtual cScriptEntity* GetScriptEntity(int index) { return 0; }
    void SetCameraManager(cScriptObjCameraManager* pManager);
    void SetCameraEntity(cScriptEntityCamera* pCameraEntity);
    void SetCameraWeight(float weight);
    bool IsInUseByPlayer(int playerID);
    void CalculateBaseTransform(cScriptEntityCamera* pCameraEntity);
    cScriptEntityCamera* GetCameraEntity() { return mpCameraEntity; }
    t4Matrix* GetBaseTransform() { return &mBaseTransform; }
    float GetCameraWeight() { return mWeight; }
    float GetBaseRotX() { return mBaseRotX; }
    float GetBaseRotY() { return mBaseRotY; }
    float GetBaseRotZ() { return mBaseRotZ; }
    int GetViewIndex() { return mViewIndex; }
    cScriptObjCameraManager* GetCameraManager() { return mpCameraManager; }
    void SetCameraAlgorithm(cScriptAlgorithm* algorithm) { mpCameraAlgorithm = algorithm; }
    cScriptAlgorithm* GetCameraAlgorithm() { return mpCameraAlgorithm; }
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
