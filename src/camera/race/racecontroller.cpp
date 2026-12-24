#include "common.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "camera/cameracontroller.h"
#include "camera/cameraalgolist.h"
#include "ai/rider.h"
#include "ai/ai.h"
#include "camera/race/racealgorithms.h"
#include "camera/cameraalgorithms.h"
#include "camera/camera.h"
#include "camera/race/racecontroller.h"
#include "camera/script/scriptcontroller.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "replay/replay.h"
#include "bx/memory.h"
#include "main/ssxappdtor.h"

#ifdef SKIP_ASM
extern "C" void cChaseCameraController_switchCamera_SoftReset(cChaseCameraController* self);
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_HardReset);
#ifdef SKIP_ASM
/**
 * Fully resets the chase camera's switch state for a view.
 *
 * Clears the volume/replay/slow flags and timers, sets the preferred, replay and volume types to 0x3D (none),
 * drops the trigger action and restores the view's persistent player choice.
 *
 * @param i  view index into persistentPlayerChoiceType
 */
void cChaseCameraController::switchCamera_HardReset(int i)
{
    PreferredChaseAlgoLastFrame = 61;
    TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    CamSwitchRecord.IsInReplay = 0;
    CamSwitchRecord.IsInVolume = 0;
    CamSwitchRecord.IsSlow = 0;
    GoingSlow = 0;
    NumFramesSlowGround = 0;
    CamSwitchRecord.LatestReplayType = 61;
    CamSwitchRecord.PlayerChoiceType = persistentPlayerChoiceType[i];
    CamSwitchRecord.VolumeType = 61;
    CamSwitchRecord.TriggerAction = 0;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_cChaseCameraController);
#ifdef SKIP_ASM
/**
 * Constructs a chase camera controller for one view.
 *
 * Runs the base cCameraController constructor, then sets Type 2, BlendType 1 and no Target. It then clears the
 * camera-switch state with switchCamera_HardReset(), which also takes the view's persistent camera choice
 * (persistentPlayerChoiceType).
 *
 * @param idx     view index, used to pick persistentPlayerChoiceType[idx]
 * @param camera  owning cCamera, passed to the base constructor
 */
cChaseCameraController::cChaseCameraController(int idx, cCamera* camera) : cCameraController(camera)
{
    Type = 2;
    BlendType = 1;
    Target = 0;
    switchCamera_HardReset(idx);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", _$_22cChaseCameraController);
#ifdef SKIP_ASM
/**
 * Destroys the chase camera controller: frees its rider camera target; the base cCameraController destructor then
 * deletes the algorithm list.
 *
 * Target is released with operator delete (no destructor runs).
 */
cChaseCameraController::~cChaseCameraController()
{
    operator_delete((int*)Target);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_setTarget);
#ifdef SKIP_ASM
/**
 * Replaces the chase controller's rider target, deleting the old one.
 *
 * @param target  the new cRiderCameraTarget (owned by the controller)
 */
void cChaseCameraController::setTarget(cRiderCameraTarget* target)
{
    cRiderCameraTarget* old = Target;
    if (old != 0) {
        operator_delete((int*)old);
    }
    Target = target;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_getRider);
#ifdef SKIP_ASM
/**
 * Returns the rider the chase camera follows: Target's Rider (Target is not checked for 0).
 *
 * @return the rider
 */
cRider* cChaseCameraController::getRider()
{
    return Target->Rider;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_processInput);
#ifdef SKIP_ASM
extern "C" void cChaseCameraController_switchCamera_UserChange(cChaseCameraController* self, int v);
extern "C" void cChaseCameraController_switchCamera_Slow(cChaseCameraController* self);
extern "C" void cChaseCameraController_switchCamera_EndSlow(cChaseCameraController* self);

/**
 * Per-frame chase camera choice: player preference and the slow camera.
 *
 * The preferred algorithm is always 0x3D here, so the user-change path only fires once after something else
 * was preferred (and not while the latest algorithm is 0x4A). The slow camera starts when the rider's motion
 * state is 5 (MS_Handplant) and ends once the speed (velocity x 0.036) is over 35.
 */
void cChaseCameraController::processInput()
{
    int mode = 61;
    if (PreferredChaseAlgoLastFrame != mode && LatestAlgoType != CAMERA_ALGORITHM_CHASE_REPLAY)
        switchCamera_UserChange(mode);
    PreferredChaseAlgoLastFrame = mode;
    float speed = Vec4Length(Target->getVelocity()) * 0.036f;
    int boarding = Target->Rider->getMotionState() == MS_Handplant;
    if (GoingSlow == 0) {
        if (boarding) {
            GoingSlow = 1;
            switchCamera_Slow();
        }
    } else if (speed > 35.0f) {
        GoingSlow = 0;
        switchCamera_EndSlow();
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_update);
#ifdef SKIP_ASM
extern "C" void cChaseCameraController_switchCamera_Volume(cChaseCameraController* self, int mode, int arg, float blend);


static inline float Approach_161BB8(float cur, float target, float rate)
{
    if (target + rate < cur)
        return cur - rate;
    if (cur < target - rate)
        return cur + rate;
    return target;
}

static inline float ApproachZero_161BB8(float cur, float rate)
{
    if (rate < cur)
        return cur - rate;
    if (cur < -rate)
        return cur + rate;
    return 0.0f;
}

static inline void Smooth_161BB8(cCameraAlgoListNode* n, float u)
{
    float u2 = u * u;
    float s = u2 * 3.0f - (u2 + u2) * u;
    n->Weight = u;
    if (s > 1.0f)
        s = 1.0f;
    n->SmoothWeight = s;
}

static inline int InRace_161BB8(int* st)
{
    return *st && *st < 10;
}

/**
 * Updates the chase controller: blends its algorithm list and re-suggests the player's camera.
 *
 * While bit 0 of the pause-mode flags cPauseState_Flags is clear: processes input, blends the head algorithm's
 * weight towards 1 and the others towards 0, dropping finished ones (type 0x4A at once).
 *
 * During a replay (replay state 1-9) of type 0x5D showing another camera than the player's choice, switches
 * back to the player's choice after 10 s; the timer is held at 0 while the replay's word at +0x484 is 0.
 */
void cChaseCameraController::update()
{
    if ((cPauseState_Flags & 1) == 0) {
        processInput();
        cCameraAlgoListNode* n = (AlgorithmList->Head);
        n->Algorithm->updateAlgorithm(false);
        float rate = n->BlendRate;
        Smooth_161BB8(n, Approach_161BB8(n->Weight, 1.0f, rate));
        n = n->Next;
        while (n) {
            Smooth_161BB8(n, ApproachZero_161BB8(n->Weight, rate));
            if (n->Algorithm->AlgorithmType == CAMERA_ALGORITHM_CHASE_REPLAY)
                n->Weight = 0.0f;
            if (n->Weight <= 0.0f || n->SmoothWeight <= 0.0f) {
                n = AlgorithmList->remove(n);
            } else {
                n->Algorithm->updateAlgorithm(true);
                n = n->Next;
            }
        }
    }
    int* st = (int*)SSXApp->Game->Replay;
    int idle = InRace_161BB8(st) && st[1156 / 4] == 0;
    if (idle)
        TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    if (InRace_161BB8(st) && CamSwitchRecord.LatestReplayType == CAMERA_ALGORITHM_WEBCAM &&
        LatestAlgoType != CamSwitchRecord.PlayerChoiceType) {
        TimeSinceLastSuggestedVolumeTrigger += 1.0f / 60.0f;
        if (TimeSinceLastSuggestedVolumeTrigger > 10.0f) {
            TimeSinceLastSuggestedVolumeTrigger = 0.0f;
            switchCamera_Volume(CamSwitchRecord.PlayerChoiceType, 0, 1.0f);
        }
    } else {
        TimeSinceLastSuggestedVolumeTrigger = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_addAlgorithm);
#ifdef SKIP_ASM
/**
 * Adds a chase algorithm to the controller's blend list.
 *
 * Records its type as LatestAlgoType. Into an empty list it goes in at weight 1; a blend rate of 1.0 clears
 * the list first (a cut).
 *
 * @param algo  the algorithm to add
 * @param w  blend rate (1.0 = cut)
 */
void cChaseCameraController::addAlgorithm(cCameraAlgorithm* algo, float w)
{
    LatestAlgoType = algo->AlgorithmType;
    cCameraAlgoList* list = AlgorithmList;
    if (list->Length == 0) {
        list->insert(algo, 1.0f, true);
        return;
    }
    if (w == 1.0f) {
        AlgorithmList->removeAll();
    }
    AlgorithmList->insert(algo, w, true);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_UserChange);
#ifdef SKIP_ASM
/**
 * Stores the player's chosen chase camera and switches to it when nothing overrides it.
 *
 * Also saves it in persistentPlayerChoiceType for the rider's index (+0x870); switches (cChaseCameraController_createChaseAlgorithmCut) only
 * when no volume, replay or slow flag is set.
 *
 * @param type  the chosen algorithm type
 */
void cChaseCameraController::switchCamera_UserChange(int type)
{
    CamSwitchRecord.PlayerChoiceType = type;
    persistentPlayerChoiceType[Target->Rider->mViewIndex] = type;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay && !CamSwitchRecord.IsSlow) {
        createChaseAlgorithmCut(type, 0);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_EndReplay);
#ifdef SKIP_ASM
/**
 * Leaves replay camera mode and cuts back to the normal chase camera.
 *
 * Clears the volume and replay flags and cuts (cChaseCameraController_createChaseAlgorithmCut) to the slow camera 0x42 when slow, else the
 * player's choice, keeping the trigger action.
 */
void cChaseCameraController::switchCamera_EndReplay()
{
    int mode;
    CamSwitchRecord.IsInReplay = 0;
    CamSwitchRecord.IsInVolume = 0;
    mode = 66;
    if (!CamSwitchRecord.IsSlow) {
        mode = CamSwitchRecord.PlayerChoiceType;
    }
    createChaseAlgorithmCut(mode, CamSwitchRecord.TriggerAction);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_ReplayToggle);
#ifdef SKIP_ASM
/**
 * Enters replay camera mode with the given camera type.
 *
 * Sets IsInReplay. Algorithm types: 0x3D none, 0x42 slow camera, 0x44 end of race, 0x4C the player's choice, 0x5D
 * replay. 0x4C cuts to the player's choice; 0x5D cuts to the volume camera, the slow camera or the player's choice
 * by IsInVolume and IsSlow; other types are used as is. The type is kept as LatestReplayType.
 *
 * @param mode  replay camera type
 */
void cChaseCameraController::switchCamera_ReplayToggle(int mode)
{
    CamSwitchRecord.IsInReplay = 1;
    if (mode == CAMERA_ALGORITHM_CHASE_PREFERRED) {
        mode = CamSwitchRecord.PlayerChoiceType;
        createChaseAlgorithmCut(mode, 0);
    } else if (mode == CAMERA_ALGORITHM_WEBCAM) {
        if (CamSwitchRecord.IsInVolume)
            createChaseAlgorithmCut(CamSwitchRecord.VolumeType, CamSwitchRecord.TriggerAction);
        else if (CamSwitchRecord.IsSlow)
            createChaseAlgorithmCut(CAMERA_ALGORITHM_CHASE_SPOKE, 0);
        else
            createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
    } else {
        createChaseAlgorithmCut(mode, 0);
    }
    CamSwitchRecord.LatestReplayType = mode;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_Volume);
#ifdef SKIP_ASM
/**
 * Switches the chase camera for a camera-trigger volume.
 *
 * 0x4C (leave the volume) clears the volume flag and uses the player's choice; any other type is stored with
 * its action. The blend is made unless a replay is on with a type other than 0x5D.
 *
 * @param mode  camera type of the volume (0x4C = back to the player's choice)
 * @param action  the trigger's action (cCTAction *)
 * @param blend  blend rate
 */
void cChaseCameraController::switchCamera_Volume(int mode, cCTAction* action, float blend)
{
    if (mode == CAMERA_ALGORITHM_CHASE_PREFERRED) {
        CamSwitchRecord.IsInVolume = 0;
        mode = CamSwitchRecord.PlayerChoiceType;
    } else {
        CamSwitchRecord.VolumeType = mode;
        CamSwitchRecord.IsInVolume = 1;
        CamSwitchRecord.TriggerAction = action;
    }
    int ok = !CamSwitchRecord.IsInReplay ? 1 : CamSwitchRecord.LatestReplayType == CAMERA_ALGORITHM_WEBCAM;
    if (ok) {
        createChaseAlgorithmBlend(mode, action, blend);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_Chapter);
#ifdef SKIP_ASM
/**
 * Re-applies the chase camera at a chapter change.
 *
 * Clears the volume flag, marks view 0's camera safe position invalid (cCamera_invalidateSafePosition sets its
 * LastSafePositionInvalid) and cuts to the latest replay type, or the player's choice when that is 0x5D.
 */
void cChaseCameraController::switchCamera_Chapter()
{
    int mode = CamSwitchRecord.LatestReplayType;
    CamSwitchRecord.IsInVolume = 0;
    if (mode == CAMERA_ALGORITHM_WEBCAM)
        mode = CamSwitchRecord.PlayerChoiceType;
    cCamera::invalidateSafePosition();
    createChaseAlgorithmBlend(mode, 0, 1.0f);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_SoftReset);
#ifdef SKIP_ASM
/**
 * Resets the chase camera's switch flags, keeping the player's choice.
 *
 * Clears the volume, replay and slow flags, the slow state and the trigger action and sets the volume type to
 * the player's choice.
 */
void cChaseCameraController::switchCamera_SoftReset()
{
    CamSwitchRecord.IsInReplay = 0;
    CamSwitchRecord.IsInVolume = 0;
    CamSwitchRecord.IsSlow = 0;
    CamSwitchRecord.VolumeType = CamSwitchRecord.PlayerChoiceType;
    GoingSlow = 0;
    NumFramesSlowGround = 0;
    CamSwitchRecord.TriggerAction = 0;
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_Restart);
#ifdef SKIP_ASM
/**
 * Soft-resets the chase camera and cuts to the player's choice.
 *
 * @return whatever cChaseCameraController_createChaseAlgorithmCut returns (callers ignore it)
 */
void cChaseCameraController::switchCamera_Restart()
{
    switchCamera_SoftReset();
    createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_Slow);
#ifdef SKIP_ASM
/**
 * Starts the slow-speed chase camera (0x42).
 *
 * Sets the slow flag; unless a volume or replay is active, blends to 0x42 at 1.2/60 per frame in motion state
 * 5 (handplant), else 0.6/60.
 */
void cChaseCameraController::switchCamera_Slow()
{
    CamSwitchRecord.IsSlow = 1;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay) {
        float blendTime = Target->Rider->getMotionState() == MS_Handplant ? 1.2f
                                                                               : 0.6f;
        createChaseAlgorithmBlend(CAMERA_ALGORITHM_CHASE_SPOKE, 0,
                                                         blendTime * (1.0f / 60.0f));
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_EndSlow);
#ifdef SKIP_ASM
/**
 * Ends the slow-speed chase camera.
 *
 * Clears the slow flag; unless a volume or replay is active, blends back to the player's choice at about
 * 1/150 per frame.
 */
void cChaseCameraController::switchCamera_EndSlow()
{
    CamSwitchRecord.IsSlow = 0;
    if (!CamSwitchRecord.IsInVolume && !CamSwitchRecord.IsInReplay) {
        createChaseAlgorithmBlend(CamSwitchRecord.PlayerChoiceType, 0,
                                                         0.0066666673f);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_EndRace);
#ifdef SKIP_ASM
/**
 * Blends to the end-of-race camera (0x44) unless a volume camera is active.
 */
void cChaseCameraController::switchCamera_EndRace()
{
    if (!CamSwitchRecord.IsInVolume) {
        createChaseAlgorithmBlend(68, 0, 0.016793445f);
    }
}
#endif


//100%
INCLUDE_ASM("camera/race/racecontroller", cChaseCameraController_switchCamera_EndPostRace__FPv);
#ifdef SKIP_ASM
/**
 * Switches the chase camera back to the player's chosen algorithm with a cut.
 *
 * Calls cChaseCameraController_createChaseAlgorithmCut with CamSwitchRecord.PlayerChoiceType and no trigger action.
 */
void cChaseCameraController::switchCamera_EndPostRace()
{
    createChaseAlgorithmCut(CamSwitchRecord.PlayerChoiceType, 0);
}
#endif
