#include "common.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/memman.h"
#include "camera/camera.h"
#include "camera/cameraalgolist.h"
#include "camera/race/racecontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/ssxappdtor.h"
#include "main/updaterate.h"
#include "replay/replay.h"
#include "units.h"

// getPreferredChaseAlgorithm(), which EA had inline here.
const eCamAlgoType kPreferredChaseAlgorithm = CAMERA_ALGORITHM_CHASE_DEFAULT_3;

const float kBlendTime_POST_RACE_1 = 0.9924508f; // seconds

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_HardReset__22cChaseCameraControlleri);
#ifdef SKIP_ASM
/** Forgets everything but the player's choice. */
void cChaseCameraController::switchCamera_HardReset(int viewIndex)
{
    PreferredChaseAlgoLastFrame = kPreferredChaseAlgorithm;
    TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    CamSwitchRecord.IsInReplay = false;
    CamSwitchRecord.IsInVolume = false;
    CamSwitchRecord.IsSlow = false;
    GoingSlow = false;
    NumFramesSlowGround = 0;
    CamSwitchRecord.LatestReplayType = kPreferredChaseAlgorithm;
    CamSwitchRecord.PlayerChoiceType = persistentPlayerChoiceType[viewIndex];
    CamSwitchRecord.VolumeType = kPreferredChaseAlgorithm;
    CamSwitchRecord.TriggerAction = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/racecontroller", __22cChaseCameraControlleriP7cCamera);
#ifdef SKIP_ASM
cChaseCameraController::cChaseCameraController(int viewIndex, cCamera* camera) : cCameraController(camera)
{
    Type = CAMERA_CONTROLLER_CHASE;
    BlendType = CAMERA_BLEND_LOCK_ON_TARGET;
    Target = 0;
    switchCamera_HardReset(viewIndex);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", _$_22cChaseCameraController);
#ifdef SKIP_ASM
cChaseCameraController::~cChaseCameraController()
{
    delete Target;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", setTarget__22cChaseCameraControllerP18cRiderCameraTarget);
#ifdef SKIP_ASM
/** The controller owns the target from now on. */
void cChaseCameraController::setTarget(cRiderCameraTarget* target)
{
    if (Target)
        delete Target;
    Target = target;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", getRider__22cChaseCameraController);
#ifdef SKIP_ASM
cRider* cChaseCameraController::getRider()
{
    return Target->Rider;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", processInput__22cChaseCameraController);
#ifdef SKIP_ASM
/** Starts the slow camera with a handplant and ends it when the rider is fast again. */
void cChaseCameraController::processInput()
{
    eCamAlgoType preferred = kPreferredChaseAlgorithm; // no button changes the camera in this version
    if (PreferredChaseAlgoLastFrame != preferred && LatestAlgoType != CAMERA_ALGORITHM_CHASE_REPLAY)
        switchCamera_UserChange(preferred);
    PreferredChaseAlgoLastFrame = preferred;

    const float fast = 35.0f; // km/h
    float speed = cps2kph(Vec4Length(Target->getVelocity()));
    bool couldGoSlow = Target->Rider->getMotionState() == MS_Handplant;
    if (!GoingSlow) {
        if (couldGoSlow) {
            GoingSlow = true;
            switchCamera_Slow();
        }
    } else if (speed > fast) {
        GoingSlow = false;
        switchCamera_EndSlow();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", update__22cChaseCameraController);
#ifdef SKIP_ASM
// rateslide (bx/bxutil.h) to 0.
static inline float slideToZero(float val, float step)
{
    if (step < val)
        return val - step;
    if (val < -step)
        return val + step;
    return 0.0f;
}

/**
 * Runs the algorithms, blends the newest one in and the older ones out, and drops those that are out. In a replay
 * that follows the race's own camera, a volume's camera gives way to the player's choice after ten seconds.
 */
void cChaseCameraController::update()
{
    if (!isPaused(1)) {
        processInput();
        cCameraAlgoListNode* algoNode = AlgorithmList->Head;
        algoNode->Algorithm->updateAlgorithm(false);
        float blendRate = algoNode->BlendRate;
        algoNode->Weight = rateslide(algoNode->Weight, 1.0f, blendRate);
        algoNode->SmoothWeight = smoothStep_0_to_1(algoNode->Weight);
        algoNode = algoNode->Next;
        while (algoNode) {
            algoNode->Weight = slideToZero(algoNode->Weight, blendRate);
            algoNode->SmoothWeight = smoothStep_0_to_1(algoNode->Weight);
            if (algoNode->Algorithm->AlgorithmType == CAMERA_ALGORITHM_CHASE_REPLAY)
                algoNode->Weight = 0.0f;
            if (algoNode->Weight <= 0.0f || algoNode->SmoothWeight <= 0.0f) {
                algoNode = AlgorithmList->remove(algoNode);
            } else {
                algoNode->Algorithm->updateAlgorithm(true);
                algoNode = algoNode->Next;
            }
        }
    }

    cReplay* replay = SSXApp->Game->Replay;
    if (replay->isStartOfPlayback())
        TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    if (replay->isPlayback() && CamSwitchRecord.LatestReplayType == CAMERA_ALGORITHM_WEBCAM &&
        LatestAlgoType != CamSwitchRecord.PlayerChoiceType) {
        const float kMaxTime = 10.0f;
        TimeSinceLastSuggestedVolumeTrigger += kUpdateTime;
        if (TimeSinceLastSuggestedVolumeTrigger > kMaxTime) {
            TimeSinceLastSuggestedVolumeTrigger = 0.0f;
            switchCamera_Volume(CamSwitchRecord.PlayerChoiceType, 0, 1.0f);
        }
    } else {
        TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", addAlgorithm__22cChaseCameraControllerP16cCameraAlgorithmf);
#ifdef SKIP_ASM
/** Blends to algo; a blendRate of 1 cuts. */
void cChaseCameraController::addAlgorithm(cCameraAlgorithm* algo, float blendRate)
{
    LatestAlgoType = algo->AlgorithmType;
    if (AlgorithmList->Length == 0) {
        AlgorithmList->insert(algo, 1.0f, true);
        return;
    }
    if (blendRate == 1.0f)
        AlgorithmList->removeAll();
    AlgorithmList->insert(algo, blendRate, true);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_UserChange);
#ifdef SKIP_ASM
/** The player chose a camera. It waits while a volume, a replay or the slow camera is on. */
void cChaseCameraController::switchCamera_UserChange(eCamAlgoType type)
{
    CamSwitchRecord.PlayerChoiceType = type;
    persistentPlayerChoiceType[Target->Rider->mViewIndex] = type;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay && !CamSwitchRecord.IsSlow)
        createChaseAlgorithmCut(type, 0);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_EndReplay__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_EndReplay()
{
    eCamAlgoType nextType;
    CamSwitchRecord.IsInReplay = false;
    CamSwitchRecord.IsInVolume = false;
    nextType = CAMERA_ALGORITHM_CHASE_SPOKE;
    if (!CamSwitchRecord.IsSlow)
        nextType = CamSwitchRecord.PlayerChoiceType;
    createChaseAlgorithmCut(nextType, CamSwitchRecord.TriggerAction);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_ReplayToggle);
#ifdef SKIP_ASM
/** A replay's camera. CHASE_PREFERRED is the player's choice, WEBCAM whichever camera the race would have. */
void cChaseCameraController::switchCamera_ReplayToggle(eCamAlgoType type)
{
    CamSwitchRecord.IsInReplay = true;
    if (type == CAMERA_ALGORITHM_CHASE_PREFERRED) {
        type = CamSwitchRecord.PlayerChoiceType;
        createChaseAlgorithmCut(type, 0);
    } else if (type == CAMERA_ALGORITHM_WEBCAM) {
        if (CamSwitchRecord.IsInVolume)
            createChaseAlgorithmCut(CamSwitchRecord.VolumeType, CamSwitchRecord.TriggerAction);
        else if (CamSwitchRecord.IsSlow)
            createChaseAlgorithmCut(CAMERA_ALGORITHM_CHASE_SPOKE, 0);
        else
            createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
    } else {
        createChaseAlgorithmCut(type, 0);
    }
    CamSwitchRecord.LatestReplayType = type;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_Volume);
#ifdef SKIP_ASM
/** The rider is in a camera volume; CHASE_PREFERRED: has left it. */
void cChaseCameraController::switchCamera_Volume(eCamAlgoType type, cCTAction* action, float blendRate)
{
    if (type == CAMERA_ALGORITHM_CHASE_PREFERRED) {
        CamSwitchRecord.IsInVolume = false;
        type = CamSwitchRecord.PlayerChoiceType;
    } else {
        CamSwitchRecord.VolumeType = type;
        CamSwitchRecord.IsInVolume = true;
        CamSwitchRecord.TriggerAction = action;
    }
    bool doSwitch = !CamSwitchRecord.IsInReplay ? true : CamSwitchRecord.LatestReplayType == CAMERA_ALGORITHM_WEBCAM;
    if (doSwitch)
        createChaseAlgorithmBlend(type, action, blendRate);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_Chapter__22cChaseCameraController);
#ifdef SKIP_ASM
/** A replay jumped to another place. */
void cChaseCameraController::switchCamera_Chapter()
{
    eCamAlgoType type = CamSwitchRecord.LatestReplayType;
    CamSwitchRecord.IsInVolume = false;
    if (type == CAMERA_ALGORITHM_WEBCAM)
        type = CamSwitchRecord.PlayerChoiceType;
    cCamera::invalidateSafePosition();
    createChaseAlgorithmBlend(type, 0, 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_SoftReset__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_SoftReset()
{
    CamSwitchRecord.IsInReplay = false;
    CamSwitchRecord.IsInVolume = false;
    CamSwitchRecord.IsSlow = false;
    CamSwitchRecord.VolumeType = CamSwitchRecord.PlayerChoiceType;
    GoingSlow = false;
    NumFramesSlowGround = 0;
    CamSwitchRecord.TriggerAction = 0;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_Restart__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_Restart()
{
    switchCamera_SoftReset();
    createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_Slow__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_Slow()
{
    CamSwitchRecord.IsSlow = true;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay) {
        const float blendRateScalar = Target->Rider->getMotionState() == MS_Handplant ? 1.2f : 0.6f;
        createChaseAlgorithmBlend(CAMERA_ALGORITHM_CHASE_SPOKE, 0, blendRateScalar * kUpdateTime);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_EndSlow__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_EndSlow()
{
    CamSwitchRecord.IsSlow = false;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay) {
        const float blendRateScalar = 0.4f;
        createChaseAlgorithmBlend(CamSwitchRecord.PlayerChoiceType, 0, blendRateScalar * kUpdateTime);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_EndRace__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_EndRace()
{
    if (!CamSwitchRecord.IsInVolume)
        createChaseAlgorithmBlend(CAMERA_ALGORITHM_CHASE_POST_RACE_1, 0, kUpdateTime / kBlendTime_POST_RACE_1);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", switchCamera_EndPostRace__22cChaseCameraController);
#ifdef SKIP_ASM
void cChaseCameraController::switchCamera_EndPostRace()
{
    createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
}
#endif
