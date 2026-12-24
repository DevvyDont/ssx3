#ifndef CAMERA_RACE_RACECONTROLLER_H
#define CAMERA_RACE_RACECONTROLLER_H
#pragma interface

// cChaseCameraController: picks a rider's chase camera, out of what the player chose, the camera volume the rider is
// in, a replay's cameras and the slow camera, and blends or cuts to it.
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "camera/cameracontroller.h"

struct cCamera;
struct cRiderCameraTarget;
struct cRider;
struct cCTAction;
struct cCameraAlgorithm;

// Which camera each reason asks for. A replay goes before a volume, a volume before the slow camera, that before the
// player's choice.
struct tCameraSwitchRecord {
    eCamAlgoType PlayerChoiceType;      // 0x00
    eCamAlgoType VolumeType;            // 0x04
    eCamAlgoType LatestReplayType;      // 0x08
    unsigned int IsInVolume : 1;        // 0x0C
    unsigned int IsInReplay : 1;
    unsigned int IsSlow : 1;
    cCTAction* TriggerAction;           // 0x10 the volume's
};

CHECK_OFFSET(tCameraSwitchRecord, PlayerChoiceType, 0x00);
CHECK_OFFSET(tCameraSwitchRecord, VolumeType, 0x04);
CHECK_OFFSET(tCameraSwitchRecord, LatestReplayType, 0x08);
CHECK_OFFSET(tCameraSwitchRecord, TriggerAction, 0x10);
CHECK_SIZE(tCameraSwitchRecord, 0x14);

struct cChaseCameraController : public cCameraController {
    eCamAlgoType LatestAlgoType;        // 0x18
    eCamAlgoType PreferredChaseAlgoLastFrame; // 0x1C
    cRiderCameraTarget* Target;         // 0x20 owned
    tCameraSwitchRecord CamSwitchRecord; // 0x24
    float TimeSinceLastSuggestedVolumeTrigger; // 0x38 seconds
    bool GoingSlow;                     // 0x3C
    int NumFramesSlowGround;            // 0x40

    cChaseCameraController(int viewIndex, cCamera* camera) __asm__("cChaseCameraController_cChaseCameraController");
    ~cChaseCameraController();
    virtual void update() __asm__("cChaseCameraController_update");
    void processInput() __asm__("cChaseCameraController_processInput");
    void addAlgorithm(cCameraAlgorithm* algo, float blendRate) __asm__("cChaseCameraController_addAlgorithm");
    void createChaseAlgorithmBlend(eCamAlgoType type, cCTAction* action, float blendRate)
        __asm__("cChaseCameraController_createChaseAlgorithmBlend");
    void createChaseAlgorithmCut(eCamAlgoType type, cCTAction* action)
        __asm__("cChaseCameraController_createChaseAlgorithmCut");
    bool shouldDoExtraGroundTest() __asm__("cChaseCameraController_shouldDoExtraGroundTest");
    void setTarget(cRiderCameraTarget* target) __asm__("cChaseCameraController_setTarget");
    cRiderCameraTarget* getTarget() __asm__("cChaseCameraController_getTarget");
    cRider* getRider() __asm__("cChaseCameraController_getRider");
    eCamAlgoType getLatestAlgoType() __asm__("cChaseCameraController_getLatestAlgoType");
    static eCamAlgoType getPreferredChaseAlgorithm() __asm__("cChaseCameraController_getPreferredChaseAlgorithm");

    void switchCamera_UserChange(eCamAlgoType type) __asm__("cChaseCameraController_switchCamera_UserChange");
    void switchCamera_EndReplay() __asm__("cChaseCameraController_switchCamera_EndReplay");
    void switchCamera_ReplayToggle(eCamAlgoType type) __asm__("cChaseCameraController_switchCamera_ReplayToggle");
    void switchCamera_Volume(eCamAlgoType type, cCTAction* action, float blendRate)
        __asm__("cChaseCameraController_switchCamera_Volume");
    void switchCamera_Chapter() __asm__("cChaseCameraController_switchCamera_Chapter");
    void switchCamera_Restart() __asm__("cChaseCameraController_switchCamera_Restart");
    void switchCamera_Slow() __asm__("cChaseCameraController_switchCamera_Slow");
    void switchCamera_EndSlow() __asm__("cChaseCameraController_switchCamera_EndSlow");
    void switchCamera_EndRace() __asm__("cChaseCameraController_switchCamera_EndRace");
    void switchCamera_EndPostRace() __asm__("cChaseCameraController_switchCamera_EndPostRace__FPv");
    void switchCamera_HardReset(int viewIndex) __asm__("cChaseCameraController_switchCamera_HardReset");
    void switchCamera_SoftReset() __asm__("cChaseCameraController_switchCamera_SoftReset");
};

CHECK_OFFSET(cChaseCameraController, LatestAlgoType, 0x18);
CHECK_OFFSET(cChaseCameraController, PreferredChaseAlgoLastFrame, 0x1C);
CHECK_OFFSET(cChaseCameraController, Target, 0x20);
CHECK_OFFSET(cChaseCameraController, CamSwitchRecord, 0x24);
CHECK_OFFSET(cChaseCameraController, TimeSinceLastSuggestedVolumeTrigger, 0x38);
CHECK_OFFSET(cChaseCameraController, GoingSlow, 0x3C);
CHECK_OFFSET(cChaseCameraController, NumFramesSlowGround, 0x40);
CHECK_SIZE(cChaseCameraController, 0x44);
RETAIL_VTABLE_ALIAS("_vt$22cChaseCameraController", "cChaseCameraController_vtbl")

extern eCamAlgoType persistentPlayerChoiceType[2]; // by view; outlives the controllers

#endif /* CAMERA_RACE_RACECONTROLLER_H */
