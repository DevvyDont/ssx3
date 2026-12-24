#ifndef CAMERA_CAMERAALGORITHMS_H
#define CAMERA_CAMERAALGORITHMS_H
#pragma interface

// The camera algorithms: each works out one pose a tick. A camera controller keeps a list of them and blends their
// poses, so that a change of camera is a glide. The race's cameras derive from cLookAtChaseAlgorithm:
//
//   cCameraAlgorithm            view, near and far, the type
//    +- cBasicCameraAlgorithm   a free camera: position, pitch and heading (cManual-, cEditorCameraAlgorithm)
//    +- cChaseAlgorithm         follows a rider
//        +- cLookAtChaseAlgorithm   the steps the chase cameras are made of; every chase camera is a list of calls to
//                                   them with its own numbers (camera/race/*.h)
//
// Where the names and offsets come from: docs/classes/camera.md.

#include "layout.h"
#include "vtable.h"
#include "ai/motionstate.h"
#include "bx/math3d.h"
#include "bx/cubicspline.h"
#include "bx/memman.h"
#include "camera/camalgotype.h"

struct cRiderCameraTarget;

// A PID controller over the last five values.
struct cPIDFilter {
    enum { kHistorySize = 5 };

    float InputHistory[kHistorySize];       // 0x00
    float ResultHistory[kHistorySize];      // 0x14
    float Difference[kHistorySize];         // 0x28 input - result
    int NextFreeIndex;                      // 0x3C
    float ProportionFactor;                 // 0x40
    float ErrorHistoryFactor;               // 0x44
    float DerrivativeFactor;                // 0x48 (EA's spelling)

    /** reset, for the start. */
    void start(float initialValue) { reset(initialValue); }
    cPIDFilter(float initialValue)
    {
        ProportionFactor = getDefaultProportionFactor();
        ErrorHistoryFactor = getDefaultErrorHistoryFactor();
        DerrivativeFactor = getDefaultDerrivativeFactor();
        reset(initialValue);
    }
    static float getDefaultProportionFactor() __asm__("cPIDFilter_getDefaultProportionFactor");
    static float getDefaultErrorHistoryFactor() __asm__("cPIDFilter_getDefaultErrorHistoryFactor");
    static float getDefaultDerrivativeFactor() __asm__("cPIDFilter_getDefaultDerrivativeFactor");
    void reset(float initialValue) __asm__("cPIDFilter_reset");

    /** reset(0), inline. */
    void clear()
    {
        NextFreeIndex = 0;
        for (int i = 0; i < kHistorySize; i++) {
            InputHistory[i] = 0.0f;
            ResultHistory[i] = 0.0f;
            Difference[i] = 0.0f;
        }
    }

    float getErrorSum() const
    {
        float sum = 0.0f;
        for (int i = 0; i < kHistorySize; i++)
            sum += Difference[i];
        return sum;
    }

    float getLastInput() const
    {
        int index = (NextFreeIndex + kHistorySize - 1) % kHistorySize;
        return InputHistory[index];
    }

    float getLastResult() const
    {
        int index = (NextFreeIndex + kHistorySize - 1) % kHistorySize;
        return ResultHistory[index];
    }

    void updateHistory(float input, float result)
    {
        InputHistory[NextFreeIndex] = input;
        ResultHistory[NextFreeIndex] = result;
        Difference[NextFreeIndex] = input - result;
        NextFreeIndex = (NextFreeIndex + 1) % kHistorySize;
    }

    /** Takes the next input and returns the filtered value. */
    float update(float input)
    {
        float D = input - getLastResult();
        float result = getLastResult() + D * ProportionFactor + getErrorSum() * ErrorHistoryFactor +
                       (getLastInput() - input) * DerrivativeFactor;
        updateHistory(input, result);
        return result;
    }
};

CHECK_OFFSET(cPIDFilter, InputHistory, 0x00);
CHECK_OFFSET(cPIDFilter, ResultHistory, 0x14);
CHECK_OFFSET(cPIDFilter, Difference, 0x28);
CHECK_OFFSET(cPIDFilter, NextFreeIndex, 0x3C);
CHECK_OFFSET(cPIDFilter, ProportionFactor, 0x40);
CHECK_OFFSET(cPIDFilter, ErrorHistoryFactor, 0x44);
CHECK_OFFSET(cPIDFilter, DerrivativeFactor, 0x48);
CHECK_SIZE(cPIDFilter, 0x4C);

// What the steps of one tick of a chase camera hand to each other: setupChaseData fills most of it from the rider.
struct cChaseSetup {
    t4Vector SavedPos;              // 0x00 the eye before this tick
    t4Vector TPos;                  // 0x10 the rider's position
    t4Vector TVel;                  // 0x20 the rider's velocity, its level part smoothed
    t4Vector CameraDirection;       // 0x30 the way the camera looks: setupCamDirection
    eMotionState MotionState;       // 0x40
    float TargetSpeed;              // 0x44 the length of TVel, cm/s
    float HandplantBlendOut;        // 0x48 1 during a handplant, then down to 0: setupHandplantBlend
    float Boost;                    // 0x4C
    float VisualBoost;              // 0x50 0 without boost, else 0.5 to 1
    float Crouch;                   // 0x54
    bool WipedOut;                  // 0x58
    bool Handplanting;              // 0x5C
    bool Airborne;                  // 0x60
    bool RailSliding;               // 0x64
};

HOST_OWN_LAYOUT(cChaseSetup); // lives on the stack for one update; adjacent bools
CHECK_OFFSET(cChaseSetup, SavedPos, 0x00);
CHECK_OFFSET(cChaseSetup, TPos, 0x10);
CHECK_OFFSET(cChaseSetup, TVel, 0x20);
CHECK_OFFSET(cChaseSetup, CameraDirection, 0x30);
CHECK_OFFSET(cChaseSetup, MotionState, 0x40);
CHECK_OFFSET(cChaseSetup, TargetSpeed, 0x44);
CHECK_OFFSET(cChaseSetup, HandplantBlendOut, 0x48);
CHECK_OFFSET(cChaseSetup, Boost, 0x4C);
CHECK_OFFSET(cChaseSetup, VisualBoost, 0x50);
CHECK_OFFSET(cChaseSetup, Crouch, 0x54);
CHECK_OFFSET(cChaseSetup, WipedOut, 0x58);
CHECK_OFFSET(cChaseSetup, Handplanting, 0x5C);
CHECK_OFFSET(cChaseSetup, Airborne, 0x60);
CHECK_OFFSET(cChaseSetup, RailSliding, 0x64);
CHECK_SIZE(cChaseSetup, 0x70);

// How far and how smoothly a chase camera may tilt in a tick (updatePitchBlending).
struct cRaceCamFinalPhaseData {
    float PitchBlendingMaxAngleUp;      // 0x00 degrees
    float PitchBlendingMaxAngleDown;    // 0x04
    float PitchBlendingSmoothnessUp;    // 0x08
    float PitchBlendingSmoothnessDown;  // 0x0C
    bool DoPitchBlending;               // 0x10
};

CHECK_OFFSET(cRaceCamFinalPhaseData, PitchBlendingMaxAngleUp, 0x00);
CHECK_OFFSET(cRaceCamFinalPhaseData, PitchBlendingMaxAngleDown, 0x04);
CHECK_OFFSET(cRaceCamFinalPhaseData, PitchBlendingSmoothnessUp, 0x08);
CHECK_OFFSET(cRaceCamFinalPhaseData, PitchBlendingSmoothnessDown, 0x0C);
CHECK_OFFSET(cRaceCamFinalPhaseData, DoPitchBlending, 0x10);
CHECK_SIZE(cRaceCamFinalPhaseData, 0x14);

// The base of all camera algorithms.
struct cCameraAlgorithm {
    float View;                         // 0x00 the field of view, radians
    float Near;                         // 0x04
    float Far;                          // 0x08
    eCamAlgoType AlgorithmType;         // 0x0C
    // 0x10 the vtable pointer

    cCameraAlgorithm()
    {
        View = getDefaultView();
        AlgorithmType = CAMERA_ALGORITHM_GENERIC;
        Near = 10.0f;
        Far = 30000.0f;
    }
    virtual ~cCameraAlgorithm() {}                                                                  // 1
    virtual tPose getPose() = 0;                                                                    // 2
    virtual void snap(int subjectID) __asm__("cCameraAlgorithm_snap__FPv");                         // 3
    virtual void snapCurrent() __asm__("cCameraAlgorithm_snapCurrent__FPv");                        // 4
    virtual void update() __asm__("cCameraAlgorithm_update__FPv");                                  // 5
    virtual t4Vector getTargetPos() __asm__("cCameraAlgorithm_getTargetPos");                       // 6
    virtual void getRaceCamFinalPhaseData(cRaceCamFinalPhaseData* data_outArg)
        __asm__("cCameraAlgorithm_getRaceCamFinalPhaseData__FPv");                                  // 7
    virtual void doRaceCamFinalPhase(bool ignoreCollisions)
        __asm__("cCameraAlgorithm_doRaceCamFinalPhase__FPv");                                       // 8
    virtual void updateAlgorithm(bool ignoreCollisions) __asm__("cCameraAlgorithm_updateAlgorithm"); // 9
    virtual void notifyMoveZ(bool didMoveZ) __asm__("cCameraAlgorithm_notifyMoveZ__FPv");           // 10
    virtual bool shouldSnapOnUpdate() __asm__("cCameraAlgorithm_shouldSnapOnUpdate__FPv");          // 11

    float getDefaultView() __asm__("cCameraAlgorithm_getDefaultView");
    void setAlgorithmType(eCamAlgoType type) __asm__("cCameraAlgorithm_setAlgorithmType");
    eCamAlgoType getType() __asm__("cCameraAlgorithm_getType");
    void func_001762F0() __asm__("func_001762F0");
};

CHECK_OFFSET(cCameraAlgorithm, View, 0x00);
CHECK_OFFSET(cCameraAlgorithm, Near, 0x04);
CHECK_OFFSET(cCameraAlgorithm, Far, 0x08);
CHECK_OFFSET(cCameraAlgorithm, AlgorithmType, 0x0C);
CHECK_SIZE(cCameraAlgorithm, 0x14);
RETAIL_VTABLE_ALIAS("_vt$16cCameraAlgorithm", "cCameraAlgorithm_vtbl")

// A free camera: it stands at a position and looks along a heading and a pitch.
struct cBasicCameraAlgorithm : public cCameraAlgorithm {
    t4Vector Position;                  // 0x20
    float Pitch;                        // 0x30 radians
    float Heading;                      // 0x34

    cBasicCameraAlgorithm() __asm__("cBasicCameraAlgorithm_cBasicCameraAlgorithm");
    virtual tPose getPose() __asm__("cBasicCameraAlgorithm_getPose");
    void setPosition(const t4Vector& pos) __asm__("cBasicCameraAlgorithm_setPosition");
    void setPitch(float pitch) __asm__("cBasicCameraAlgorithm_setPitch");
    void setHeading(float heading) __asm__("cBasicCameraAlgorithm_setHeading");
    t4Vector getPosition() __asm__("cBasicCameraAlgorithm_getPosition");
    float getPitch() __asm__("cBasicCameraAlgorithm_getPitch");
    float getHeading() __asm__("cBasicCameraAlgorithm_getHeading");
};

CHECK_OFFSET(cBasicCameraAlgorithm, Position, 0x20);
CHECK_OFFSET(cBasicCameraAlgorithm, Pitch, 0x30);
CHECK_OFFSET(cBasicCameraAlgorithm, Heading, 0x34);
CHECK_SIZE(cBasicCameraAlgorithm, 0x40);
RETAIL_VTABLE_ALIAS("_vt$21cBasicCameraAlgorithm", "cBasicCameraAlgorithm_vtbl")

// The free camera flown with the pad: a developer's tool.
struct cManualCameraAlgorithm : public cBasicCameraAlgorithm {
    cManualCameraAlgorithm() __asm__("cManualCameraAlgorithm_cManualCameraAlgorithm");
    virtual ~cManualCameraAlgorithm();
    virtual void snap(int subjectID) __asm__("cManualCameraAlgorithm_snap__FPv");
    virtual void update() __asm__("cManualCameraAlgorithm_update");
};

CHECK_SIZE(cManualCameraAlgorithm, 0x40);
RETAIL_VTABLE_ALIAS("_vt$22cManualCameraAlgorithm", "cManualCameraAlgorithm_vtbl")

// The free camera of EA's level editor; nothing in the game moves it.
struct cEditorCameraAlgorithm : public cBasicCameraAlgorithm {
    cEditorCameraAlgorithm() __asm__("cEditorCameraAlgorithm_cEditorCameraAlgorithm");
    virtual ~cEditorCameraAlgorithm();
};

CHECK_SIZE(cEditorCameraAlgorithm, 0x40);
RETAIL_VTABLE_ALIAS("_vt$22cEditorCameraAlgorithm", "cEditorCameraAlgorithm_vtbl")

// A camera that follows a rider.
struct cChaseAlgorithm : public cCameraAlgorithm {
    t4Vector CamTargetPos;              // 0x20 the point the camera looks at
    cRiderCameraTarget* Target;         // 0x30 the rider

    cChaseAlgorithm() __asm__("cChaseAlgorithm_cChaseAlgorithm");
    virtual void setTarget(cRiderCameraTarget* camTarget) __asm__("cChaseAlgorithm_setTarget__FPvi");   // 12
    virtual t4Vector getTargetPos() __asm__("cChaseAlgorithm_getTargetPos");
};

CHECK_OFFSET(cChaseAlgorithm, CamTargetPos, 0x20);
CHECK_OFFSET(cChaseAlgorithm, Target, 0x30);
CHECK_SIZE(cChaseAlgorithm, 0x40);
RETAIL_VTABLE_ALIAS("_vt$15cChaseAlgorithm", "cChaseAlgorithm_vtbl")

// The race's chase camera. Position is the eye and CamTargetPos the point it looks at. A subclass's update() is a list
// of calls: the setup steps read the rider into a cChaseSetup, then each update step moves the eye, the point or the
// view a little (distance behind, drop, handplant, jump, half-pipe, rail ...). "Smoothness" is everywhere the share of
// last tick's value that stays, so 1 never moves. doRaceCamFinalPhase makes the pose of the two points.
struct cLookAtChaseAlgorithm : public cChaseAlgorithm {
    enum eCamAttributeBlendState { CABS_BlendingIn = 0, CABS_BlendingOut = 1, CABS_FullyIn = 2, CABS_FullyOut = 3 };

    t4Vector Position;                  // 0x040 the eye
    float Heading;                      // 0x050
    float Pitch;                        // 0x054
    float CamRoll;                      // 0x058
    tPose CalculatedPose;               // 0x060

    // What the steps keep from one tick to the next.
    t4Vector LastCamDir;                // 0x080
    t4Vector LastVelLookahead;          // 0x090 not used
    t4Vector LastRiderPos;              // 0x0A0 not used
    t4Vector LastHandplantLook;         // 0x0B0
    t4Vector LastRailMove;              // 0x0C0
    t4Vector LastHalfPipeMove;          // 0x0D0 not used
    t4Vector LastHalfPipeDistCorrection; // 0x0E0 not used
    t4Vector LastLookaheadSkew;         // 0x0F0 not used
    t4Vector LastHorizontalVel;         // 0x100
    t4Vector HalfPipeInboundLook;       // 0x110 eye to rider at take-off
    t4Vector HalfPipeExitLook;          // 0x120 eye to rider at landing
    t4Vector HalfPipeRotator;           // 0x130 the axis that turns the one into the other
    t4Vector HalfPipeNewLook;           // 0x140
    t4Vector HalfPipeFullOut;           // 0x150 how far out from the wall the eye ends up
    t4Vector HalfPipeOut;               // 0x160
    t4Vector HalfPipeBlendOutLastLook;  // 0x170
    t4Vector HalfPipeBlendOutLastTargetDelta; // 0x180
    t4Vector LastSlowVelocity;          // 0x190 not used
    t4Vector SlowCamEnterLook;          // 0x1A0
    t4Vector LastOriginalVel;           // 0x1B0
    t4Vector LastDirectionVel;          // 0x1C0
    float LastDist;                     // 0x1D0
    float LastDrop;                     // 0x1D4
    float LastPitch;                    // 0x1D8
    float LastViewScalar;               // 0x1DC
    float SecondsSinceLastHandplant;    // 0x1E0
    float LastHeight;                   // 0x1E4
    float ExtraBoostDist;               // 0x1E8
    float LastBoostWarp;                // 0x1EC
    float LastCameraSwing;              // 0x1F0 not used
    float AirCamTimeInAir;              // 0x1F4
    float AirSplineScalar;              // 0x1F8
    float AirTimeScalar;                // 0x1FC
    float AirCamMaxTime;                // 0x200
    float LastCrouchFactor;             // 0x204
    float LastTargetCrouchFactor;       // 0x208
    float LastAirTargetDelta;           // 0x20C
    float LastAirPositionDelta;         // 0x210
    float ViewCamLastFactor;            // 0x214
    float FullAirCamTimeInAir;          // 0x218
    float LastFullAirTargetDelta;       // 0x21C
    float LastFullAirPositionDelta;     // 0x220
    float AirExitSmoothness;            // 0x224
    float VerticalJumpFactor;           // 0x228
    float HalfPipeInitWait;             // 0x22C
    float HalfPipeTimeToLand;           // 0x230
    float HalfPipeTimeInAir;            // 0x234
    float HalfPipeRotatorAngle;         // 0x238
    float HalfPipeBlendOutTimeLeft;     // 0x23C
    float HalfPipeCrossBlendTime;       // 0x240
    float HalfPipeCrossBlendFullTime;   // 0x244
    float SlowCamBlend;                 // 0x248
    float LastHorizontalMoveLen;        // 0x24C not used
    float LastEnemyPullback;            // 0x250 not used

    // The shake: on each axis the camera eases from a last to a next random target; a second, smaller and faster set
    // lies on top of the first.
    float ShakeNextXTime;               // 0x254 seconds from one target to the next
    float ShakeNextYTime;               // 0x258
    float ShakeNextZTime;               // 0x25C
    float ShakeXTarget;                 // 0x260
    float ShakeYTarget;                 // 0x264
    float ShakeZTarget;                 // 0x268
    float ShakeLastXTarget;             // 0x26C
    float ShakeLastYTarget;             // 0x270
    float ShakeLastZTarget;             // 0x274
    float ShakeXCounter;                // 0x278 seconds since the last target
    float ShakeYCounter;                // 0x27C
    float ShakeZCounter;                // 0x280
    float SecondaryShakeNextXTime;      // 0x284
    float SecondaryShakeNextYTime;      // 0x288
    float SecondaryShakeNextZTime;      // 0x28C
    float SecondaryShakeXTarget;        // 0x290
    float SecondaryShakeYTarget;        // 0x294
    float SecondaryShakeZTarget;        // 0x298
    float SecondaryShakeLastXTarget;    // 0x29C
    float SecondaryShakeLastYTarget;    // 0x2A0
    float SecondaryShakeLastZTarget;    // 0x2A4
    float SecondaryShakeXCounter;       // 0x2A8
    float SecondaryShakeYCounter;       // 0x2AC
    float SecondaryShakeZCounter;       // 0x2B0
    float ShakeBlendOutTime;            // 0x2B4

    float LastHandplantRise;            // 0x2B8
    float SteerTime;                    // 0x2BC not used
    int FramesSinceHandplant;           // 0x2C0
    int AirCamSetupCountdown;           // 0x2C4 ticks until the jump's curves are built
    int JiggleFrameCount;               // 0x2C8 not used
    int LastAirFrame;                   // 0x2CC the AI tick
    bool DoingHalfPipeCam;              // 0x2D0
    bool AirborneLastFrame;             // 0x2D4
    bool HalfPipeCamInitialized;        // 0x2D8
    bool BoostingLastFrame;             // 0x2DC not used
    bool ApplyingAirFunc;               // 0x2E0
    bool HitGroundSinceStartingAirFunc; // 0x2E4
    bool ApplyingFullAirFunc;           // 0x2E8
    bool ShakingLastFrame;              // 0x2EC
    bool DoSnap;                        // 0x2F0 snap at the next update
    float Setup_Boost;                  // 0x2F4 copies from the last cChaseSetup
    float Setup_VisualBoost;            // 0x2F8
    bool Setup_IsTargetHandplanting;    // 0x2FC
    eCamAttributeBlendState SlowCamState; // 0x300

    // The height added to CamTargetPos and to Position through a jump: "full" for a long air, the others stretched to
    // the predicted air time.
    cCubicSplineInterpolant AirTargetSpline;       // 0x304
    cCubicSplineInterpolant AirPositionSpline;     // 0x310
    cCubicSplineInterpolant FullAirTargetSpline;   // 0x31C
    cCubicSplineInterpolant FullAirPositionSpline; // 0x328
    cCubicSplineInterpolant HalfPipeAngleSpline;   // 0x334
    cPIDFilter TurningPIDFilter;        // 0x340

    cLookAtChaseAlgorithm() __asm__("cLookAtChaseAlgorithm_cLookAtChaseAlgorithm");
    virtual ~cLookAtChaseAlgorithm();
    virtual tPose getPose() __asm__("cLookAtChaseAlgorithm_getPose");
    virtual void snap(int subjectID) __asm__("cLookAtChaseAlgorithm_snap");
    virtual void snapCurrent() __asm__("cLookAtChaseAlgorithm_snapCurrent");
    virtual void update() = 0;
    virtual void doRaceCamFinalPhase(bool ignoreCollisions) __asm__("cLookAtChaseAlgorithm_doRaceCamFinalPhase");
    virtual void updateAlgorithm(bool ignoreCollisions) __asm__("cLookAtChaseAlgorithm_updateAlgorithm");
    virtual bool shouldSnapOnUpdate() __asm__("cLookAtChaseAlgorithm_shouldSnapOnUpdate__FPv");
    virtual float getRestDrop() = 0;                                                                // 13

    // The setup steps.
    void setupChaseData(cChaseSetup& chaseSetup_outArg, float normalVelMinSmoothness, float normalVelMaxSmoothness,
                        float normalVelStartSlope, float normalVelEndSlope, float powderVelMinSmoothness,
                        float powderVelMaxSmoothness, float powderVelStartSlope, float powderVelEndSlope)
        __asm__("cLookAtChaseAlgorithm_setupChaseData");
    void setupHandplantBlend(cChaseSetup& chaseSetup_outArg) __asm__("cLookAtChaseAlgorithm_setupHandplantBlend");
    void setupHalfPipeCam(cChaseSetup& setup_outArg) __asm__("cLookAtChaseAlgorithm_setupHalfPipeCam");
    void setupCamDirection(cChaseSetup& chaseSetup_outArg) __asm__("cLookAtChaseAlgorithm_setupCamDirection");

    // The steps that move the camera.
    void updateCamTarget(const cChaseSetup& setup) __asm__("cLookAtChaseAlgorithm_updateCamTarget");
    void updateCamTargetLate(const cChaseSetup& setup, float defaultHeight, float height, float crouchCorrection,
                             float boostHeight, float smoothness) __asm__("cLookAtChaseAlgorithm_updateCamTargetLate");
    void updateFollowDistance(const cChaseSetup& setup, float stoppedDist, float distPerSpeed, float reduceSpeed,
                              float boostDist, float boostBleed, float accelSmoothness, float decelSmoothness)
        __asm__("cLookAtChaseAlgorithm_updateFollowDistance");
    void updateLateralShift(const cChaseSetup& setup, float proportion, float targetProportion)
        __asm__("cLookAtChaseAlgorithm_updateLateralShift");
    void updateDropWithSpeed(const cChaseSetup& setup, float dropPerSpeed, float defaultRise, float boostDrop,
                             float crouchDrop, float smoothness) __asm__("cLookAtChaseAlgorithm_updateDropWithSpeed");
    void updateFOVWithSpeed(const cChaseSetup& setup, float fOVSpeedScalar, float defaultViewScalar,
                            float fOVBoostScalar, float smoothness)
        __asm__("cLookAtChaseAlgorithm_updateFOVWithSpeed");
    void updateHandplant(const cChaseSetup& setup, float distanceAlongTangent, float distanceAboveTangent,
                         float speedToTarget, float exitDelay, float rise, float riseEnterSmoothness,
                         float riseExitSmoothness, float zScalar) __asm__("cLookAtChaseAlgorithm_updateHandplant");
    void updateAirCam(const cChaseSetup& setup, float fullScalar, float blendTime, float amplitude,
                      float exitSmoothness) __asm__("cLookAtChaseAlgorithm_updateAirCam");
    void updateRailCam(const cChaseSetup& setup, float rise, float smoothness)
        __asm__("cLookAtChaseAlgorithm_updateRailCam");
    void updateViewCam(const cChaseSetup& setup, float side, float back, float up, float smoothness)
        __asm__("cLookAtChaseAlgorithm_updateViewCam");
    void updateHalfPipeCam(const cChaseSetup& setup, float blendOutTime)
        __asm__("cLookAtChaseAlgorithm_updateHalfPipeCam");
    void updateSlowSpeedCam(const cChaseSetup& setup, float slowSpeed, float blendInTime, float blendOutTime)
        __asm__("cLookAtChaseAlgorithm_updateSlowSpeedCam");
    void updateRotation(float angle) __asm__("cLookAtChaseAlgorithm_updateRotation");

    // The final phase, the shake and the rest.
    void updatePitchBlending(float maxAngleUp, float maxAngleDown, float smoothnessUp, float smoothnessDown)
        __asm__("cLookAtChaseAlgorithm_updatePitchBlending");
    void updateDebugCam() __asm__("cLookAtChaseAlgorithm_updateDebugCam__FPv");
    void calcPitchHeading(bool skipHeadingTest) __asm__("cLookAtChaseAlgorithm_calcPitchHeading");
    void calcPose() __asm__("cLookAtChaseAlgorithm_calcPose");
    void calcLookVectorFromPitchAndHeading(t4Vector* look_outArg)
        __asm__("cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading");
    void setupInitialCamDir(const float backDist, const float height)
        __asm__("cLookAtChaseAlgorithm_setupInitialCamDir");
    void setupCameraShake(float minTimeStep, float timeVariance, float spatialVariance)
        __asm__("cLookAtChaseAlgorithm_setupCameraShake");
    void updateCameraShake(bool doShake, bool dependsOnDistance, float minTimeStep, float timeVariance,
                           float spatialVariance) __asm__("cLookAtChaseAlgorithm_updateCameraShake");
    void verify() __asm__("cLookAtChaseAlgorithm_verify");

    // The splines in use this tick, for EA's debug graphs.
    static cCubicSplineInterpolant* curAirPositionSpline __asm__("cLookAtChaseAlgorithm_curAirPositionSpline");
    static cCubicSplineInterpolant* curAirTargetSpline __asm__("cLookAtChaseAlgorithm_curAirTargetSpline");
    static cCubicSplineInterpolant* curHalfPipeAngleSpline __asm__("cLookAtChaseAlgorithm_curHalfPipeAngleSpline");
    static int airSplineActiveFlag __asm__("cLookAtChaseAlgorithm_airSplineActiveFlag");
    static int halfPipeSplineActiveFlag __asm__("cLookAtChaseAlgorithm_halfPipeSplineActiveFlag");
};

CHECK_OFFSET(cLookAtChaseAlgorithm, Position, 0x040);
CHECK_OFFSET(cLookAtChaseAlgorithm, Heading, 0x050);
CHECK_OFFSET(cLookAtChaseAlgorithm, Pitch, 0x054);
CHECK_OFFSET(cLookAtChaseAlgorithm, CamRoll, 0x058);
CHECK_OFFSET(cLookAtChaseAlgorithm, CalculatedPose, 0x060);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastCamDir, 0x080);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastVelLookahead, 0x090);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastRiderPos, 0x0A0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHandplantLook, 0x0B0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastRailMove, 0x0C0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHalfPipeMove, 0x0D0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHalfPipeDistCorrection, 0x0E0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastLookaheadSkew, 0x0F0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHorizontalVel, 0x100);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeInboundLook, 0x110);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeExitLook, 0x120);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeRotator, 0x130);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeNewLook, 0x140);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeFullOut, 0x150);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeOut, 0x160);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeBlendOutLastLook, 0x170);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeBlendOutLastTargetDelta, 0x180);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastSlowVelocity, 0x190);
CHECK_OFFSET(cLookAtChaseAlgorithm, SlowCamEnterLook, 0x1A0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastOriginalVel, 0x1B0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastDirectionVel, 0x1C0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastDist, 0x1D0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastDrop, 0x1D4);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastPitch, 0x1D8);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastViewScalar, 0x1DC);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondsSinceLastHandplant, 0x1E0);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHeight, 0x1E4);
CHECK_OFFSET(cLookAtChaseAlgorithm, ExtraBoostDist, 0x1E8);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastBoostWarp, 0x1EC);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastCameraSwing, 0x1F0);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirCamTimeInAir, 0x1F4);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirSplineScalar, 0x1F8);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirTimeScalar, 0x1FC);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirCamMaxTime, 0x200);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastCrouchFactor, 0x204);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastTargetCrouchFactor, 0x208);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastAirTargetDelta, 0x20C);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastAirPositionDelta, 0x210);
CHECK_OFFSET(cLookAtChaseAlgorithm, ViewCamLastFactor, 0x214);
CHECK_OFFSET(cLookAtChaseAlgorithm, FullAirCamTimeInAir, 0x218);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastFullAirTargetDelta, 0x21C);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastFullAirPositionDelta, 0x220);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirExitSmoothness, 0x224);
CHECK_OFFSET(cLookAtChaseAlgorithm, VerticalJumpFactor, 0x228);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeInitWait, 0x22C);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeTimeToLand, 0x230);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeTimeInAir, 0x234);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeRotatorAngle, 0x238);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeBlendOutTimeLeft, 0x23C);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeCrossBlendTime, 0x240);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeCrossBlendFullTime, 0x244);
CHECK_OFFSET(cLookAtChaseAlgorithm, SlowCamBlend, 0x248);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHorizontalMoveLen, 0x24C);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastEnemyPullback, 0x250);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeNextXTime, 0x254);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeNextYTime, 0x258);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeNextZTime, 0x25C);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeXTarget, 0x260);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeYTarget, 0x264);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeZTarget, 0x268);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeLastXTarget, 0x26C);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeLastYTarget, 0x270);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeLastZTarget, 0x274);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeXCounter, 0x278);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeYCounter, 0x27C);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeZCounter, 0x280);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeNextXTime, 0x284);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeNextYTime, 0x288);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeNextZTime, 0x28C);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeXTarget, 0x290);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeYTarget, 0x294);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeZTarget, 0x298);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeLastXTarget, 0x29C);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeLastYTarget, 0x2A0);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeLastZTarget, 0x2A4);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeXCounter, 0x2A8);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeYCounter, 0x2AC);
CHECK_OFFSET(cLookAtChaseAlgorithm, SecondaryShakeZCounter, 0x2B0);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakeBlendOutTime, 0x2B4);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastHandplantRise, 0x2B8);
CHECK_OFFSET(cLookAtChaseAlgorithm, SteerTime, 0x2BC);
CHECK_OFFSET(cLookAtChaseAlgorithm, FramesSinceHandplant, 0x2C0);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirCamSetupCountdown, 0x2C4);
CHECK_OFFSET(cLookAtChaseAlgorithm, JiggleFrameCount, 0x2C8);
CHECK_OFFSET(cLookAtChaseAlgorithm, LastAirFrame, 0x2CC);
CHECK_OFFSET(cLookAtChaseAlgorithm, DoingHalfPipeCam, 0x2D0);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirborneLastFrame, 0x2D4);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeCamInitialized, 0x2D8);
CHECK_OFFSET(cLookAtChaseAlgorithm, BoostingLastFrame, 0x2DC);
CHECK_OFFSET(cLookAtChaseAlgorithm, ApplyingAirFunc, 0x2E0);
CHECK_OFFSET(cLookAtChaseAlgorithm, HitGroundSinceStartingAirFunc, 0x2E4);
CHECK_OFFSET(cLookAtChaseAlgorithm, ApplyingFullAirFunc, 0x2E8);
CHECK_OFFSET(cLookAtChaseAlgorithm, ShakingLastFrame, 0x2EC);
CHECK_OFFSET(cLookAtChaseAlgorithm, DoSnap, 0x2F0);
CHECK_OFFSET(cLookAtChaseAlgorithm, Setup_Boost, 0x2F4);
CHECK_OFFSET(cLookAtChaseAlgorithm, Setup_VisualBoost, 0x2F8);
CHECK_OFFSET(cLookAtChaseAlgorithm, Setup_IsTargetHandplanting, 0x2FC);
CHECK_OFFSET(cLookAtChaseAlgorithm, SlowCamState, 0x300);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirTargetSpline, 0x304);
CHECK_OFFSET(cLookAtChaseAlgorithm, AirPositionSpline, 0x310);
CHECK_OFFSET(cLookAtChaseAlgorithm, FullAirTargetSpline, 0x31C);
CHECK_OFFSET(cLookAtChaseAlgorithm, FullAirPositionSpline, 0x328);
CHECK_OFFSET(cLookAtChaseAlgorithm, HalfPipeAngleSpline, 0x334);
CHECK_OFFSET(cLookAtChaseAlgorithm, TurningPIDFilter, 0x340);
CHECK_SIZE(cLookAtChaseAlgorithm, 0x390);
RETAIL_VTABLE_ALIAS("_vt$21cLookAtChaseAlgorithm", "cLookAtChaseAlgorithm_vtbl")

extern void* cCameraAlgorithm_vtbl[];

#endif /* CAMERA_CAMERAALGORITHMS_H */
