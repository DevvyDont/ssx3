#include "common.h"
#include "ai/ai.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/ps2main.h"
#include "camera/camera.h"
#include "camera/cameramath.h"
#include "camera/race/racealgorithms.h"
#include "main/updaterate.h"
#include "units.h"

// Parts of this file were first matched in peak3project's fork (github.com/peak3project/ssx3).

// How the camera follows a turn: the angle between its direction and the rider's, less a dead zone, goes through a PID
// filter, and the larger the result the less of the old direction stays.
const float kMinDirSmooth_COMMON = 0.9555266f;
const float kMaxDirSmooth_COMMON = 0.99499065f;
const float kTurningDerrivativeFactor_COMMON = 0.0012785085f;
const float kTurningErrorHistoryFactor_COMMON = 0.0f;
const float kTurningProportionFactor_COMMON = 0.011394524f;
const float kMaxTurningDeviation_COMMON = 0.396603f;
const float kTurningDeadZone_COMMON = 0.19082478f;

const float kShakeVerticalScalar = 1.6f; // a shake is stronger up and down

//100%
INCLUDE_ASM("camera/race/racealgorithms", __15cChaseAlgorithm);
#ifdef SKIP_ASM
cChaseAlgorithm::cChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_GENERIC;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setTarget__15cChaseAlgorithmP18cRiderCameraTarget);
#ifdef SKIP_ASM
void cChaseAlgorithm::setTarget(cRiderCameraTarget* camTarget)
{
    Target = camTarget;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", __21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
cLookAtChaseAlgorithm::cLookAtChaseAlgorithm() : TurningPIDFilter(0.0f)
{
    Position = t4vect_Origin;
    Pitch = 0.0f;
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LOOKAT_GENERIC;
    Heading = 0.0f;
    CamRoll = 0.0f;
    LastVelLookahead = t4vect_Zero;
    LastDist = 200.0f;
    LastDrop = 0.0f;
    LastPitch = Pitch;
    LastViewScalar = 1.0f;
    SecondsSinceLastHandplant = 10.0f;
    LastHeight = Pitch;
    FramesSinceHandplant = 5000;
    DoingHalfPipeCam = false;
    HalfPipeCamInitialized = false;
    LastRailMove = t4vect_Zero;
    LastHalfPipeMove = t4vect_Zero;
    LastHalfPipeDistCorrection = t4vect_Zero;
    View = 0.7853982f;
    TurningPIDFilter.DerrivativeFactor = kTurningDerrivativeFactor_COMMON;
    TurningPIDFilter.ErrorHistoryFactor = kTurningErrorHistoryFactor_COMMON;
    TurningPIDFilter.ProportionFactor = kTurningProportionFactor_COMMON;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", _$_21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
cLookAtChaseAlgorithm::~cLookAtChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateAlgorithm__21cLookAtChaseAlgorithmb);
#ifdef SKIP_ASM
/** One tick of the camera. */
void cLookAtChaseAlgorithm::updateAlgorithm(bool ignoreCollisions)
{
    if (DoSnap)
        snapCurrent();
    update();
    doRaceCamFinalPhase(ignoreCollisions);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_00162560);
#ifdef SKIP_ASM
/** Empty; nothing calls it. */
extern "C" void func_00162560()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupChaseData__21cLookAtChaseAlgorithmR11cChaseSetupffffffff);
#ifdef SKIP_ASM
/**
 * Reads the rider into the setup. The level part of the velocity is smoothed (LastHorizontalVel), more on a slope than
 * on the flat and more in powder; the vertical part is taken as it is. A rider who stands still keeps the last
 * velocity.
 */
void cLookAtChaseAlgorithm::setupChaseData(cChaseSetup& chaseSetup_outArg, float normalVelMinSmoothness,
                                           float normalVelMaxSmoothness, float normalVelStartSlope,
                                           float normalVelEndSlope, float powderVelMinSmoothness,
                                           float powderVelMaxSmoothness, float powderVelStartSlope,
                                           float powderVelEndSlope)
{
    t4Vector originalVel = Target->getVelocity();
    eMotionState motionState = (eMotionState)Target->Rider->getMotionState();
    if (Vec4Length(originalVel) < kph2cps(1.0f))
        originalVel = LastOriginalVel;
    LastOriginalVel = originalVel;

    t4Vector horizontalVel = originalVel;
    horizontalVel.z = 0.0f;
    const t4Vector verticalVel = originalVel - horizontalVel;
    const t4Vector originalVelNorm = Vec4Dot(originalVel, originalVel) > 0.0f ? Vec4Normalize(originalVel)
                                                                              : t4vect_Zero;
    const eSurfaceType surfaceType = Target->getSurfaceType();
    float minBlend, maxBlend, blendStartSlope, blendEndSlope;
    if (surfaceType == eST_Snow_Powder || surfaceType == eST_Snow_DeepPowder || surfaceType == eST_Impassable) {
        minBlend = powderVelMinSmoothness;
        maxBlend = powderVelMaxSmoothness;
        blendStartSlope = powderVelStartSlope;
        blendEndSlope = powderVelEndSlope;
    } else {
        minBlend = normalVelMinSmoothness;
        maxBlend = normalVelMaxSmoothness;
        blendStartSlope = normalVelStartSlope;
        blendEndSlope = normalVelEndSlope;
    }
    const float blend = minBlend + (maxBlend - minBlend) *
                                       rampStep(blendStartSlope, blendEndSlope, __builtin_fabsf(originalVelNorm.z));
    if (motionState == MS_Air && Vec4Length(horizontalVel) < kph2cps(1.0f))
        horizontalVel = LastHorizontalVel;
    t4Vector newHorizontalVel;
    asymptote(newHorizontalVel, LastHorizontalVel, horizontalVel, blend);
    t4Vector targetVelocity = newHorizontalVel + verticalVel;

    chaseSetup_outArg.RailSliding = motionState == MS_Railslide;
    chaseSetup_outArg.WipedOut = motionState == MS_Wipeout;
    chaseSetup_outArg.Handplanting = motionState == MS_Handplant;
    chaseSetup_outArg.Airborne = motionState == MS_Air;
    chaseSetup_outArg.MotionState = motionState;
    chaseSetup_outArg.Boost = Target->getBoostWarp();
    chaseSetup_outArg.Crouch = Target->getCrouch();
    t4Vector targetVel = targetVelocity;
    t4Vector targetPos;
    targetPos = Target->getPosition();
    chaseSetup_outArg.SavedPos = Position;
    chaseSetup_outArg.TPos = targetPos;
    chaseSetup_outArg.TVel = targetVel;
    chaseSetup_outArg.TargetSpeed = Vec4Length(chaseSetup_outArg.TVel);
    float visualBoost = chaseSetup_outArg.Boost > 0.0f ? (chaseSetup_outArg.Boost + 1.0f) * 0.5f : 0.0f;
    chaseSetup_outArg.VisualBoost = visualBoost;
    Setup_Boost = chaseSetup_outArg.Boost;
    Setup_VisualBoost = chaseSetup_outArg.VisualBoost;
    Setup_IsTargetHandplanting = chaseSetup_outArg.Handplanting;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupHandplantBlend__21cLookAtChaseAlgorithmR11cChaseSetup);
#ifdef SKIP_ASM
/** HandplantBlendOut: 1 during a handplant and for two seconds after it, then down to 0. */
void cLookAtChaseAlgorithm::setupHandplantBlend(cChaseSetup& chaseSetup_outArg)
{
    const int kDeadFrames = 120;
    const int kBlendFrames = 700;
    const int kTotalFrames = kDeadFrames + kBlendFrames;
    float handplantBlendOut;
    if (!chaseSetup_outArg.Handplanting) {
        if (FramesSinceHandplant < kTotalFrames)
            FramesSinceHandplant++;
        handplantBlendOut = 1.0f;
        if (FramesSinceHandplant >= kDeadFrames)
            handplantBlendOut = 1.0f - ((float)FramesSinceHandplant - (float)kDeadFrames) * (1.0f / kBlendFrames);
        if (handplantBlendOut < 0.0f)
            handplantBlendOut = 0.0f;
    } else {
        FramesSinceHandplant = 0;
        handplantBlendOut = 1.0f;
    }
    chaseSetup_outArg.HandplantBlendOut = handplantBlendOut;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupHalfPipeCam__21cLookAtChaseAlgorithmR11cChaseSetup);
#ifdef SKIP_ASM
/**
 * On take-off picks the camera of the jump: the half-pipe's when the rider goes almost straight up from a wall, else
 * the air curves of updateAirCam, unless the last jump was half a second ago or less.
 */
void cLookAtChaseAlgorithm::setupHalfPipeCam(cChaseSetup& setup_outArg)
{
    if (setup_outArg.Airborne && !AirborneLastFrame) {
        t4Vector launchVel = setup_outArg.TVel;
        if (setup_outArg.TargetSpeed > 0.0f) {
            normalizeInPlace(launchVel);
            if (launchVel.z > 0.85f && Target->getLastGroundNormal().z < 0.1f) {
                HalfPipeInitWait = 0.0f;
                DoingHalfPipeCam = true;
            }
        }
        AirborneLastFrame = true;
        const int soonestAirCam = 30;
        bool notTooSoon = AITick() - LastAirFrame > soonestAirCam;
        if (!ApplyingAirFunc && notTooSoon)
            AirCamSetupCountdown = 15;
    } else if (!setup_outArg.Airborne && AirborneLastFrame) {
        AirborneLastFrame = false;
        DoingHalfPipeCam = false;
        HalfPipeCamInitialized = false;
    }
    if (setup_outArg.Airborne)
        LastAirFrame = AITick();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateCamTarget__21cLookAtChaseAlgorithmRC11cChaseSetup);
#ifdef SKIP_ASM
/** Looks at the rider. */
void cLookAtChaseAlgorithm::updateCamTarget(const cChaseSetup& setup)
{
    CamTargetPos = setup.TPos;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateCamTargetLate__21cLookAtChaseAlgorithmRC11cChaseSetupfffff);
#ifdef SKIP_ASM
/** Raises the point the camera looks at, with speed (50 to 120 km/h), boost and crouch. A jump keeps its crouch. */
void cLookAtChaseAlgorithm::updateCamTargetLate(const cChaseSetup& setup, float defaultHeight, float height,
                                                float crouchCorrection, float boostHeight, float smoothness)
{
    float reducedSpeed = setup.TargetSpeed - kph2cps(50.0f);
    reducedSpeed = reducedSpeed >= 0.0f ? reducedSpeed : 0.0f;
    const float speedFraction = MinOf(reducedSpeed * (1.0f / kph2cps(70.0f)), 1.0f);
    float crouchFactor = setup.Airborne ? LastTargetCrouchFactor : setup.Crouch;
    LastTargetCrouchFactor = crouchFactor;
    float actualHeight;
    asymptote(actualHeight, LastHeight,
              defaultHeight + speedFraction * height + setup.Boost * boostHeight + crouchCorrection * crouchFactor,
              smoothness);
    moveBy(CamTargetPos, t4vect_ZAxis * actualHeight);
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupCamDirection__21cLookAtChaseAlgorithmR11cChaseSetup);
#ifdef SKIP_ASM
/** Turns the camera's direction after the rider's, behind the turn (see the constants at the top). */
void cLookAtChaseAlgorithm::setupCamDirection(cChaseSetup& chaseSetup_outArg)
{
    t4Vector cameraDirection;
    if (chaseSetup_outArg.TargetSpeed > kph2cps(1.0f)) {
        t4Vector vel = Target->getVelocity();
        if (Vec4Dot(vel, vel) < 1.0f)
            vel = LastDirectionVel;
        LastDirectionVel = vel;
        float angle = angleInRadians(LastCamDir, LastDirectionVel);
        angle = MaxOf(angle - kTurningDeadZone_COMMON, 0.0f);
        float nextValue = TurningPIDFilter.update(angle);
        float lucidFraction = MaxOf(MinOf(nextValue * (1.0f / kMaxTurningDeviation_COMMON), 1.0f), 0.0f);
        float smoothness = kMinDirSmooth_COMMON +
                           (1.0f - lucidFraction) * (kMaxDirSmooth_COMMON - kMinDirSmooth_COMMON);
        // World sections 11 to 13: the half-pipe courses.
        if ((unsigned)(Target->Rider->mGroundMaterial - 11) < 3)
            smoothness = SqrtF(SqrtF(smoothness));
        asymptote(cameraDirection, LastCamDir,
                  chaseSetup_outArg.TVel * (1.0f / chaseSetup_outArg.TargetSpeed), smoothness);
    } else {
        cameraDirection = LastCamDir;
    }
    normalizeInPlace(cameraDirection);
    chaseSetup_outArg.CameraDirection = cameraDirection;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateFollowDistance__21cLookAtChaseAlgorithmRC11cChaseSetupfffffff);
#ifdef SKIP_ASM
/**
 * Puts the eye behind the rider: further with speed (above reduceSpeed; at most five times stoppedDist), and with a
 * jolt when boost begins, which bleeds away.
 */
void cLookAtChaseAlgorithm::updateFollowDistance(const cChaseSetup& setup, float stoppedDist, float distPerSpeed,
                                                 float reduceSpeed, float boostDist, float boostBleed,
                                                 float accelSmoothness, float decelSmoothness)
{
    t4Vector cameraDirection = setup.CameraDirection;
    float reducedSpeed = setup.TargetSpeed - reduceSpeed;
    if (reducedSpeed < 0.0f)
        reducedSpeed = 0.0f;
    float idealDist = stoppedDist + distPerSpeed * (reducedSpeed * 0.0001f) * SqrtF(reducedSpeed);
    const float maxDistFactor = 5.0f;
    idealDist = MinOf(stoppedDist * maxDistFactor, MaxOf(idealDist, stoppedDist));
    if (LastBoostWarp < setup.Boost)
        ExtraBoostDist = boostDist * SqrtF(setup.Boost);
    float extraBoostDist = MaxOf(ExtraBoostDist - boostBleed, 0.0f);
    LastBoostWarp = setup.Boost;
    ExtraBoostDist = extraBoostDist;
    idealDist += ExtraBoostDist;
    const float& smoothness = idealDist < LastDist ? decelSmoothness : accelSmoothness;
    float actualDist;
    asymptote(actualDist, LastDist, idealDist, smoothness);
    makeLength(cameraDirection, actualDist);
    Position = CamTargetPos - cameraDirection;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateLateralShift__21cLookAtChaseAlgorithmRC11cChaseSetupff);
#ifdef SKIP_ASM
/** Moves the eye sideways by a share of its distance, and the point it looks at by a share of that. */
void cLookAtChaseAlgorithm::updateLateralShift(const cChaseSetup& setup, float proportion, float targetProportion)
{
    t4Vector levelLook = CamTargetPos - Position;
    t4Vector left = leftOf(levelLook);
    float leftLen = Vec4Length(left);
    if (leftLen > 0.0f) {
        left *= proportion * Vec4Length(levelLook) / leftLen;
        Position += left;
        CamTargetPos += left * targetProportion;
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateDropWithSpeed);
#ifdef SKIP_ASM
/** Lowers the eye with speed (above 50 km/h) and with crouch or boost, whichever asks for more. */
void cLookAtChaseAlgorithm::updateDropWithSpeed(const cChaseSetup& setup, float dropPerSpeed, float defaultRise,
                                                float boostDrop, float crouchDrop, float smoothness)
{
    float speed = setup.TargetSpeed - kph2cps(50.0f);
    speed = speed >= 0.0f ? speed : 0.0f;
    float crouchSpeedFraction = rampStep(kph2cps(30.0f), kph2cps(60.0f), setup.TargetSpeed);
    crouchSpeedFraction *= crouchSpeedFraction;
    float crouchFactor = setup.Airborne ? LastCrouchFactor
                                        : crouchSpeedFraction * crouchDrop * (setup.Crouch - 0.5f);
    LastCrouchFactor = crouchFactor;
    float boostFactor = boostDrop * SqrtF(setup.Boost);
    float idealDrop = dropPerSpeed * (speed * 0.0001f) * SqrtF(speed) - defaultRise + MaxOf(crouchFactor, boostFactor);
    float actualDrop;
    asymptote(actualDrop, LastDrop, idealDrop, smoothness);
    Vec4SubInPlaceSetReorder(Position, t4vect_ZAxis * actualDrop);
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateFOVWithSpeed__21cLookAtChaseAlgorithmRC11cChaseSetupffff);
#ifdef SKIP_ASM
/** Widens the view with speed and boost. In the air it holds, and off the snow it hardly moves. */
void cLookAtChaseAlgorithm::updateFOVWithSpeed(const cChaseSetup& setup, float fOVSpeedScalar, float defaultViewScalar,
                                               float fOVBoostScalar, float smoothness)
{
    float idealViewScalar = fOVSpeedScalar * (setup.TargetSpeed * 1.0e-7f) * setup.TargetSpeed + 1.0f +
                            (fOVBoostScalar - 1.0f) * setup.Boost;
    if (setup.MotionState == MS_Air)
        smoothness = 1.0f;
    else if (setup.MotionState != MS_Ground)
        smoothness = 0.999f;
    float viewScalar;
    asymptote(viewScalar, LastViewScalar, idealViewScalar, smoothness);
    View = defaultViewScalar * 0.7853982f * viewScalar;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateHandplant__21cLookAtChaseAlgorithmRC11cChaseSetupffffffff);
#ifdef SKIP_ASM
/**
 * After a handplant eases the eye, over exitDelay seconds, from the view it had back to where the other steps put it,
 * and raises it during the plant. The tangent, speed and z numbers have no use any more.
 */
void cLookAtChaseAlgorithm::updateHandplant(const cChaseSetup& setup, float distanceAlongTangent,
                                            float distanceAboveTangent, float speedToTarget, float exitDelay,
                                            float rise, float riseEnterSmoothness, float riseExitSmoothness,
                                            float zScalar)
{
    if (setup.Handplanting) {
        t4Vector look = CamTargetPos - Position;
        SecondsSinceLastHandplant = 0.0f;
        LastHandplantLook = look;
    } else if (SecondsSinceLastHandplant < 5.0f) {
        SecondsSinceLastHandplant += kUpdateTime;
        if (SecondsSinceLastHandplant < exitDelay) {
            float fractionDone = SecondsSinceLastHandplant / exitDelay;
            float smoothFraction = smoothStep_0_to_1(fractionDone);
            Position = (CamTargetPos - LastHandplantLook) * (1.0f - smoothFraction) + Position * smoothFraction;
        }
    }
    LastRiderPos = setup.TPos;
    float actualRise;
    if (setup.Handplanting)
        actualRise = riseEnterSmoothness * LastHandplantRise + (1.0f - riseEnterSmoothness) * rise;
    else
        actualRise = riseExitSmoothness * LastHandplantRise;
    LastHandplantRise = actualRise;
    Position.z += actualRise;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001635C0);
#ifdef SKIP_ASM
/** Empty, as are the next three; the names are those of EA's debug graphs of the jump's curves. */
extern "C" void func_001635C0()
{
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001635C8);
#ifdef SKIP_ASM
extern "C" float func_001635C8()
{
    return 0.0f;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderAirPositionGraph);
#ifdef SKIP_ASM
extern "C" int doRenderAirPositionGraph()
{
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderAirTargetGraph);
#ifdef SKIP_ASM
extern "C" int doRenderAirTargetGraph()
{
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getAirPositionCamCSI);
#ifdef SKIP_ASM
/** The curve updateAirCam is on, or 0. */
extern "C" cCubicSplineInterpolant* getAirPositionCamCSI(void) {
    return cLookAtChaseAlgorithm::curAirPositionSpline;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getAirTargetCamCSI);
#ifdef SKIP_ASM
extern "C" cCubicSplineInterpolant* getAirTargetCamCSI(void) {
    return cLookAtChaseAlgorithm::curAirTargetSpline;
}
#endif

// The camera's height through a jump, as EA drew it for one of four seconds and an eye 3 m from the rider: seconds and
// cm. The point it looks at (airTarget) dips and the eye (airPosition) follows later; both end up high above the
// landing.
const float airTarget_X1 = 0.33f, airTarget_Y1 = -121.13467f;
const float airTarget_X2 = 0.66f, airTarget_Y2 = -217.74011f;
const float airTarget_X3 = 0.99888545f, airTarget_Y3 = -254.97467f;
const float airTarget_X4 = 1.33f, airTarget_Y4 = -250.59221f;
const float airTarget_X5 = 1.66f, airTarget_Y5 = -193.38156f;
const float airTarget_X6 = 2.0f, airTarget_Y6 = -63.029514f;
const float airTarget_X7 = 2.33f, airTarget_Y7 = 110.80419f;
const float airTarget_X8 = 2.66f, airTarget_Y8 = 307.4677f;
const float airTarget_X9 = 3.0f, airTarget_Y9 = 496.44952f;
const float airTarget_X10 = 3.33f, airTarget_Y10 = 689.6501f;
const float airTarget_X11 = 3.66f, airTarget_Y11 = 820.5334f;
const float airTarget_X12 = 4.0f, airTarget_Y12 = 849.3922f;
const float airPosition_X1 = 0.33f, airPosition_Y1 = -22.06366f;
const float airPosition_X2 = 0.66f, airPosition_Y2 = -34.630375f;
const float airPosition_X3 = 1.0f, airPosition_Y3 = 13.823331f;
const float airPosition_X4 = 1.3290001f, airPosition_Y4 = 92.12851f;
const float airPosition_X5 = 1.6595f, airPosition_Y5 = 213.19124f;
const float airPosition_X6 = 2.0000672f, airPosition_Y6 = 383.46198f;
const float airPosition_X7 = 2.3337116f, airPosition_Y7 = 624.283f;
const float airPosition_X8 = 2.6603856f, airPosition_Y8 = 813.0821f;
const float airPosition_X9 = 3.0f, airPosition_Y9 = 977.6587f;
const float airPosition_X10 = 3.33f, airPosition_Y10 = 1070.9467f;
const float airPosition_X11 = 3.6596754f, airPosition_Y11 = 1104.7699f;
const float airPosition_X12 = 4.0f, airPosition_Y12 = 1131.4308f;

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateAirCam__21cLookAtChaseAlgorithmRC11cChaseSetupffff);
#ifdef SKIP_ASM
/**
 * The jump. At take-off it starts on the curves of a four-second jump (FullAir), since the landing is not known yet;
 * when the air predictor is done, or 15 ticks in, it adds the same curves stretched to the predicted air time and
 * blends to them over blendTime. Low and short jumps get flatter curves or none. After the landing what is left fades,
 * faster after a long jump and slower when the rider came in along the slope. The distance to the rider stays.
 */
void cLookAtChaseAlgorithm::updateAirCam(const cChaseSetup& setup, float fullScalar, float blendTime, float amplitude,
                                         float exitSmoothness)
{
    const float meanDistance = 300.0f; // the curves are drawn for an eye this far from the rider
    const float maxAirTime = 4.0f;
    float originalDist = Vec4Length(CamTargetPos - Position);
    if (setup.Airborne && !DoingHalfPipeCam) {
        float timeLag = 0.0f;
        if (--AirCamSetupCountdown > 0 && Target->isAirPredictorDone()) {
            timeLag = (float)(16 - AirCamSetupCountdown) * kUpdateTime;
            AirCamSetupCountdown = 0;
        }
        if (AirCamSetupCountdown == 14) {
            FullAirCamTimeInAir = kUpdateTime;
            VerticalJumpFactor = rampStep(300.0f, 500.0f, Target->getVerticalJump());
            const float yfs = amplitude * fullScalar * VerticalJumpFactor;
            if (0.0f < yfs) {
                FullAirTargetSpline.initAsNatural(13);
                FullAirTargetSpline.addPoint(0.0f, 0.0f);
                FullAirTargetSpline.addPoint(airTarget_X1, yfs * airTarget_Y1);
                FullAirTargetSpline.addPoint(airTarget_X2, yfs * airTarget_Y2);
                FullAirTargetSpline.addPoint(airTarget_X3, yfs * airTarget_Y3);
                FullAirTargetSpline.addPoint(airTarget_X4, yfs * airTarget_Y4);
                FullAirTargetSpline.addPoint(airTarget_X5, yfs * airTarget_Y5);
                FullAirTargetSpline.addPoint(airTarget_X6, yfs * airTarget_Y6);
                FullAirTargetSpline.addPoint(airTarget_X7, yfs * airTarget_Y7);
                FullAirTargetSpline.addPoint(airTarget_X8, yfs * airTarget_Y8);
                FullAirTargetSpline.addPoint(airTarget_X9, yfs * airTarget_Y9);
                FullAirTargetSpline.addPoint(airTarget_X10, yfs * airTarget_Y10);
                FullAirTargetSpline.addPoint(airTarget_X11, yfs * airTarget_Y11);
                FullAirTargetSpline.addPoint(airTarget_X12, yfs * airTarget_Y12);
                FullAirPositionSpline.initAsNatural(13);
                FullAirPositionSpline.addPoint(0.0f, 0.0f);
                FullAirPositionSpline.addPoint(airPosition_X1, yfs * airPosition_Y1);
                FullAirPositionSpline.addPoint(airPosition_X2, yfs * airPosition_Y2);
                FullAirPositionSpline.addPoint(airPosition_X3, yfs * airPosition_Y3);
                FullAirPositionSpline.addPoint(airPosition_X4, yfs * airPosition_Y4);
                FullAirPositionSpline.addPoint(airPosition_X5, yfs * airPosition_Y5);
                FullAirPositionSpline.addPoint(airPosition_X6, yfs * airPosition_Y6);
                FullAirPositionSpline.addPoint(airPosition_X7, yfs * airPosition_Y7);
                FullAirPositionSpline.addPoint(airPosition_X8, yfs * airPosition_Y8);
                FullAirPositionSpline.addPoint(airPosition_X9, yfs * airPosition_Y9);
                FullAirPositionSpline.addPoint(airPosition_X10, yfs * airPosition_Y10);
                FullAirPositionSpline.addPoint(airPosition_X11, yfs * airPosition_Y11);
                FullAirPositionSpline.addPoint(airPosition_X12, yfs * airPosition_Y12);
                AirCamMaxTime = maxAirTime;
                ApplyingFullAirFunc = true;
                AirSplineScalar = 1.0f;
                AirTimeScalar = 1.0f;
                HitGroundSinceStartingAirFunc = false;
            }
        }
        if (AirCamSetupCountdown == 0) {
            AirCamTimeInAir = timeLag;
            const float totalAirTime = Target->getTotalAirTime();
            const float ft = totalAirTime * (1.0f / maxAirTime);
            const float yfs = smoothStep(1.7f, 2.8f, totalAirTime) * amplitude * VerticalJumpFactor;
            if (0.0f < yfs) {
                AirTargetSpline.initAsNatural(13);
                AirTargetSpline.addPoint(0.0f, 0.0f);
                AirTargetSpline.addPoint(ft * airTarget_X1, yfs * airTarget_Y1);
                AirTargetSpline.addPoint(ft * airTarget_X2, yfs * airTarget_Y2);
                AirTargetSpline.addPoint(ft * airTarget_X3, yfs * airTarget_Y3);
                AirTargetSpline.addPoint(ft * airTarget_X4, yfs * airTarget_Y4);
                AirTargetSpline.addPoint(ft * airTarget_X5, yfs * airTarget_Y5);
                AirTargetSpline.addPoint(ft * airTarget_X6, yfs * airTarget_Y6);
                AirTargetSpline.addPoint(ft * airTarget_X7, yfs * airTarget_Y7);
                AirTargetSpline.addPoint(ft * airTarget_X8, yfs * airTarget_Y8);
                AirTargetSpline.addPoint(ft * airTarget_X9, yfs * airTarget_Y9);
                AirTargetSpline.addPoint(ft * airTarget_X10, yfs * airTarget_Y10);
                AirTargetSpline.addPoint(ft * airTarget_X11, yfs * airTarget_Y11);
                AirTargetSpline.addPoint(ft * airTarget_X12, yfs * airTarget_Y12);
                AirPositionSpline.initAsNatural(13);
                AirPositionSpline.addPoint(0.0f, 0.0f);
                AirPositionSpline.addPoint(ft * airPosition_X1, yfs * airPosition_Y1);
                AirPositionSpline.addPoint(ft * airPosition_X2, yfs * airPosition_Y2);
                AirPositionSpline.addPoint(ft * airPosition_X3, yfs * airPosition_Y3);
                AirPositionSpline.addPoint(ft * airPosition_X4, yfs * airPosition_Y4);
                AirPositionSpline.addPoint(ft * airPosition_X5, yfs * airPosition_Y5);
                AirPositionSpline.addPoint(ft * airPosition_X6, yfs * airPosition_Y6);
                AirPositionSpline.addPoint(ft * airPosition_X7, yfs * airPosition_Y7);
                AirPositionSpline.addPoint(ft * airPosition_X8, yfs * airPosition_Y8);
                AirPositionSpline.addPoint(ft * airPosition_X9, yfs * airPosition_Y9);
                AirPositionSpline.addPoint(ft * airPosition_X10, yfs * airPosition_Y10);
                AirPositionSpline.addPoint(ft * airPosition_X11, yfs * airPosition_Y11);
                AirPositionSpline.addPoint(ft * airPosition_X12, yfs * airPosition_Y12);
                ApplyingAirFunc = true;
                AirSplineScalar = 1.0f;
                AirTimeScalar = 1.0f;
                AirCamMaxTime = totalAirTime;
                HitGroundSinceStartingAirFunc = false;
            }
        }
    }
    if (ApplyingFullAirFunc) {
        if (maxAirTime - kUpdateTime <= FullAirCamTimeInAir)
            FullAirCamTimeInAir = maxAirTime;
        else
            FullAirCamTimeInAir = MinOf(FullAirCamTimeInAir + kUpdateTime, maxAirTime);
        float dp = AirSplineScalar * FullAirPositionSpline.evaluate(AirTimeScalar * FullAirCamTimeInAir);
        float dt = AirSplineScalar * FullAirTargetSpline.evaluate(AirTimeScalar * FullAirCamTimeInAir);
        LastFullAirPositionDelta = dp;
        LastFullAirTargetDelta = dt;
    }
    if (ApplyingAirFunc) {
        if (AirCamMaxTime - kUpdateTime <= AirCamTimeInAir)
            AirCamTimeInAir = AirCamMaxTime;
        else
            AirCamTimeInAir = MinOf(AirCamTimeInAir + kUpdateTime, AirCamMaxTime);
        float dp = AirSplineScalar * AirPositionSpline.evaluate(AirTimeScalar * AirCamTimeInAir);
        float dt = AirSplineScalar * AirTargetSpline.evaluate(AirTimeScalar * AirCamTimeInAir);
        LastAirPositionDelta = dp;
        LastAirTargetDelta = dt;
        airSplineActiveFlag = 1;
        curAirPositionSpline = &AirPositionSpline;
        curAirTargetSpline = &AirTargetSpline;
    } else {
        airSplineActiveFlag = 0;
        curAirPositionSpline = 0;
        curAirTargetSpline = 0;
    }
    if (!setup.Airborne) {
        if (!HitGroundSinceStartingAirFunc) {
            float airTimeFactor = rampStep(1.2f, 2.2f, FullAirCamTimeInAir);
            AirExitSmoothness = airTimeFactor * exitSmoothness + (1.0f - airTimeFactor) * 0.93f;
            float landAngle = Target->getLandingAngle();
            const float maxImpactSmoothness = AirExitSmoothness + (1.0f - AirExitSmoothness) * 0.5f;
            const float impactFraction = rampStep(1.05f, 1.4f, landAngle);
            AirExitSmoothness = impactFraction * maxImpactSmoothness + (1.0f - impactFraction) * AirExitSmoothness;
        }
        ApplyingAirFunc = false;
        HitGroundSinceStartingAirFunc = true;
        ApplyingFullAirFunc = false;
    }
    if (HitGroundSinceStartingAirFunc) {
        LastAirTargetDelta *= AirExitSmoothness;
        LastAirPositionDelta *= AirExitSmoothness;
        LastFullAirTargetDelta *= AirExitSmoothness;
        LastFullAirPositionDelta *= AirExitSmoothness;
    }
    float blend = ApplyingAirFunc ? MinOf(AirCamTimeInAir / blendTime, 1.0f) : 0.0f;
    const float distanceFactor = Vec4Length(CamTargetPos - Position) * (1.0f / meanDistance);
    float actualCamTargetPosDelta = lerp(distanceFactor * LastFullAirTargetDelta,
                                         distanceFactor * LastAirTargetDelta, blend);
    float actualPositionDelta = lerp(distanceFactor * LastFullAirPositionDelta,
                                     distanceFactor * LastAirPositionDelta, blend);
    moveBy(CamTargetPos, t4vect_ZAxis * actualCamTargetPosDelta);
    moveBy(Position, t4vect_ZAxis * actualPositionDelta);
    verify();
    t4Vector look = CamTargetPos - Position;
    makeLength(look, MaxOf(originalDist, 50.0f));
    Position = CamTargetPos - look;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateViewCam__21cLookAtChaseAlgorithmRC11cChaseSetupffff);
#ifdef SKIP_ASM
/** Moves the eye back, up and to the side while the rider is on a flex rail. */
void cLookAtChaseAlgorithm::updateViewCam(const cChaseSetup& setup, float side, float back, float up, float smoothness)
{
    bool willPullBack = Target->isRidingFlexRail();
    t4Vector direction = Position - CamTargetPos;
    float actualFactor;
    asymptote(actualFactor, ViewCamLastFactor, willPullBack ? 1.0f : 0.0f, smoothness);
    t4Vector displacement = Vec4Normalize(direction) * (actualFactor * back);
    displacement.z += actualFactor * up;
    t4Vector skew = leftOf(displacement);
    if (0.0f < Vec4Dot(skew, skew))
        makeLength(skew, actualFactor * side);
    moveBy(Position, displacement + skew);
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateSlowSpeedCam__21cLookAtChaseAlgorithmRC11cChaseSetupfff);
#ifdef SKIP_ASM
/** Eases to the look the camera had when the rider slowed down below slowSpeed (km/h), and back. */
void cLookAtChaseAlgorithm::updateSlowSpeedCam(const cChaseSetup& setup, float slowSpeed, float blendInTime,
                                               float blendOutTime)
{
    float speed = cps2kph(setup.TargetSpeed);
    const bool couldDoSlowCam = speed < slowSpeed && !setup.Airborne && !setup.Handplanting;
    if (SlowCamState == CABS_FullyOut && couldDoSlowCam) {
        SlowCamState = CABS_BlendingIn;
        SlowCamBlend = 0.0f;
        SlowCamEnterLook = CamTargetPos - Position;
    } else if (SlowCamState == CABS_FullyIn && !couldDoSlowCam) {
        SlowCamState = CABS_BlendingOut;
        SlowCamBlend = 1.0f;
    } else if (SlowCamState == CABS_BlendingIn && !couldDoSlowCam) {
        SlowCamState = CABS_BlendingOut;
    } else if (SlowCamState == CABS_BlendingOut && couldDoSlowCam) {
        SlowCamState = CABS_BlendingIn;
    }

    if (SlowCamState == CABS_BlendingIn) {
        SlowCamBlend = MinOf(SlowCamBlend + kUpdateTime / blendInTime, 1.0f);
        if (SlowCamBlend == 1.0f)
            SlowCamState = CABS_FullyIn;
    } else if (SlowCamState == CABS_BlendingOut) {
        SlowCamBlend = MaxOf(SlowCamBlend - kUpdateTime / blendOutTime, 0.0f);
        if (SlowCamBlend == 0.0f)
            SlowCamState = CABS_FullyOut;
    }

    if (SlowCamState != CABS_FullyOut) {
        float fractionIn = smoothStep_0_to_1(SlowCamBlend);
        t4Vector look = CamTargetPos - Position;
        t4Vector newLook = look * (1.0f - fractionIn) + SlowCamEnterLook * fractionIn;
        float lookLen = Vec4Length(look);
        float newLookLen = Vec4Length(newLook);
        newLook *= (lookLen * 0.5f + newLookLen * 0.5f) / newLookLen;
        CamTargetPos = CamTargetPos * (1.0f - fractionIn) + setup.TPos * fractionIn;
        Position = CamTargetPos - newLook;
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateRailCam__21cLookAtChaseAlgorithmRC11cChaseSetupff);
#ifdef SKIP_ASM
/** On a rail, puts the eye in line behind the rider. */
void cLookAtChaseAlgorithm::updateRailCam(const cChaseSetup& setup, float rise, float smoothness)
{
    t4Vector idealCamPos;
    if (0.0f < setup.TargetSpeed) {
        float followDist = Vec4Length(CamTargetPos - Position);
        t4Vector velLook = setup.TVel;
        makeLength(velLook, followDist);
        velLook -= t4vect_ZAxis * rise;
        idealCamPos = CamTargetPos - velLook;
    } else {
        idealCamPos = Position;
    }
    t4Vector dPos = idealCamPos - Position;
    t4Vector idealMove = setup.RailSliding ? dPos : t4vect_Zero;
    t4Vector actualMove;
    asymptote(actualMove, LastRailMove, idealMove, smoothness);
    moveBy(Position, actualMove);
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderHalfPipeAngleGraph);
#ifdef SKIP_ASM
/** Empty: the name is that of EA's debug graph. */
extern "C" int doRenderHalfPipeAngleGraph()
{
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getHalfPipeAngleCSI);
#ifdef SKIP_ASM
/** The curve updateHalfPipeCam was last on, or 0. */
extern "C" cCubicSplineInterpolant* getHalfPipeAngleCSI(void) {
    return cLookAtChaseAlgorithm::curHalfPipeAngleSpline;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateHalfPipeCam__21cLookAtChaseAlgorithmRC11cChaseSetupf);
#ifdef SKIP_ASM
/**
 * A half-pipe jump. When the air predictor knows the landing, works out the look the camera will have there: the look
 * at take-off mirrored on the wall, bent toward the way the rider goes. Through the jump it turns the one look into
 * the other while the eye moves out from the wall. Afterwards it blends back over blendOutTime; a jump that starts
 * during that blend starts from where it is (the cross blend).
 */
void cLookAtChaseAlgorithm::updateHalfPipeCam(const cChaseSetup& setup, float blendOutTime)
{
    halfPipeSplineActiveFlag = 0;
    t4Vector savedLook = CamTargetPos - Position;
    t4Vector savedPos = Position;
    if (DoingHalfPipeCam) {
        if (!HalfPipeCamInitialized) {
            HalfPipeInitWait += kUpdateTime;
            if (Target->isAirPredictorDone()) {
                HalfPipeInboundLook = CamTargetPos - Position;
                float followDistance = Vec4Length(HalfPipeInboundLook);
                const float minAirTime = 2.3f;
                HalfPipeTimeToLand = minAirTime <= Target->getTotalAirTime() - HalfPipeInitWait
                                 ? Target->getTotalAirTime() - HalfPipeInitWait
                                 : minAirTime;
                HalfPipeBlendOutTimeLeft = blendOutTime;
                HalfPipeTimeInAir = 0.0f;

                const t4Vector& normal = Target->getHalfPipeNormal();
                t4Vector halfPipeLateral = Vec3Cross(t4vect_ZAxis, normal);
                normalizeInPlace(halfPipeLateral);
                if (Vec4Dot(halfPipeLateral, setup.TVel) < 0.0f)
                    halfPipeLateral *= -1.0f;
                makeLength(halfPipeLateral, followDistance);

                HalfPipeExitLook = HalfPipeInboundLook - projectedOnto(HalfPipeInboundLook, normal) * 2.0f;
                HalfPipeExitLook.z = -HalfPipeExitLook.z;
                if (Vec4Dot(HalfPipeExitLook, HalfPipeExitLook) <= 0.0f)
                    HalfPipeExitLook = halfPipeLateral;
                const float fractionOfLateral = 0.2f;
                HalfPipeExitLook *= 1.0f - fractionOfLateral;
                HalfPipeExitLook += halfPipeLateral * fractionOfLateral;
                makeLength(HalfPipeExitLook, followDistance);

                HalfPipeFullOut = projectedOnto(HalfPipeExitLook, normal);
                t4Vector diff = HalfPipeExitLook - HalfPipeFullOut;
                const float maxDiffLen = 200.0f;
                if (Vec4Dot(diff, diff) < maxDiffLen * maxDiffLen) {
                    diff.z = 0.0f;
                    float newDiffLen = Vec4Length(diff);
                    if (1.0f < newDiffLen) {
                        diff *= maxDiffLen / newDiffLen;
                        HalfPipeExitLook += diff;
                        HalfPipeExitLook -= t4vect_ZAxis * (maxDiffLen * 0.5f);
                    }
                }

                HalfPipeRotator = Vec3Cross(HalfPipeInboundLook, HalfPipeExitLook);
                normalizeInPlace(HalfPipeRotator);
                HalfPipeRotatorAngle = angleInRadians(HalfPipeInboundLook, HalfPipeExitLook);
                HalfPipeAngleSpline.initAsClamped(9, 0.0f, 0.0f);
                HalfPipeAngleSpline.addPoint(0.0f, 0.0f);
                HalfPipeAngleSpline.addPoint(0.125f, 0.06397259f);
                HalfPipeAngleSpline.addPoint(0.25f, 0.3078525f);
                HalfPipeAngleSpline.addPoint(0.375f, 0.5528385f);
                HalfPipeAngleSpline.addPoint(0.5f, 0.6577425f);
                HalfPipeAngleSpline.addPoint(0.625f, 0.7288736f);
                HalfPipeAngleSpline.addPoint(0.75f, 0.82708687f);
                HalfPipeAngleSpline.addPoint(0.875f, 0.94143844f);
                HalfPipeAngleSpline.addPoint(1.0f, 1.0f);
                HalfPipeCamInitialized = true;
            }
        }
        if (HalfPipeCamInitialized) {
            HalfPipeTimeInAir += kUpdateTime;
            if (HalfPipeTimeInAir < HalfPipeTimeToLand) {
                float timeFraction = HalfPipeTimeInAir / HalfPipeTimeToLand;
                halfPipeSplineActiveFlag = 1;
                curHalfPipeAngleSpline = &HalfPipeAngleSpline;
                float rotationFraction = HalfPipeAngleSpline.evaluate(timeFraction);
                tQuaternion rotation;
                rotation.setAxisAngle(HalfPipeRotator, rotationFraction * HalfPipeRotatorAngle);
                HalfPipeNewLook = rotation.xform(HalfPipeInboundLook);
                HalfPipeOut = HalfPipeFullOut * rotationFraction;
            }
            float targetBlendFraction = MaxOf(MinOf(HalfPipeTimeInAir / (HalfPipeTimeToLand * 0.3f), 1.0f), 0.0f);
            targetBlendFraction = smoothStep_0_to_1(targetBlendFraction);
            CamTargetPos = CamTargetPos * (1.0f - targetBlendFraction) + setup.TPos * targetBlendFraction;
            Position = CamTargetPos - HalfPipeNewLook + HalfPipeOut;
        }
    } else if (0.0f < HalfPipeBlendOutTimeLeft) {
        HalfPipeBlendOutTimeLeft = MaxOf(HalfPipeBlendOutTimeLeft - kUpdateTime, 0.0f);
        float fraction = HalfPipeBlendOutTimeLeft / blendOutTime;
        fraction = smoothStep_0_to_1(fraction);
        float fractionCompliment = 1.0f - fraction;
        t4Vector savedTargetPos = CamTargetPos;
        CamTargetPos = CamTargetPos * fractionCompliment + setup.TPos * fraction;
        Position = Position * fractionCompliment + (setup.TPos - HalfPipeNewLook + HalfPipeOut) * fraction;
        HalfPipeBlendOutLastLook = CamTargetPos - Position;
        HalfPipeBlendOutLastTargetDelta = CamTargetPos - savedTargetPos;
        HalfPipeCrossBlendFullTime = HalfPipeCrossBlendTime = HalfPipeBlendOutTimeLeft;
    }

    if (DoingHalfPipeCam && 0.0f < HalfPipeCrossBlendTime && 0.0f < HalfPipeCrossBlendFullTime) {
        HalfPipeCrossBlendTime = MaxOf(HalfPipeCrossBlendTime - kUpdateTime, 0.0f);
        float fraction = HalfPipeCrossBlendTime / HalfPipeCrossBlendFullTime;
        fraction = smoothStep_0_to_1(fraction);
        float fractionCompliment = 1.0f - fraction;
        t4Vector rawLook = CamTargetPos - Position;
        t4Vector crossBlendedLook = HalfPipeBlendOutLastLook * fraction + rawLook * fractionCompliment;
        CamTargetPos += HalfPipeBlendOutLastTargetDelta * fraction;
        Position = CamTargetPos - crossBlendedLook;
    }

    // Never let the eye come much closer than it was.
    t4Vector newLook = CamTargetPos - Position;
    const float minShrink = 0.6f;
    const float smallestLen = Vec4Length(savedLook) * minShrink;
    float newLookLen = Vec4Length(newLook);
    if (newLookLen < smallestLen) {
        if (1.0f < newLookLen) {
            newLook *= smallestLen / newLookLen;
            Position = CamTargetPos - newLook;
        } else {
            Position = savedPos;
        }
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateRotation__21cLookAtChaseAlgorithmf);
#ifdef SKIP_ASM
/** Turns the eye around the rider until it looks along angle, a compass heading; distance and height stay. */
void cLookAtChaseAlgorithm::updateRotation(float angle)
{
    t4Vector look = CamTargetPos - Position;
    t4Vector northLook = t4vect_XAxis;
    float z = look.z;
    look.z = 0.0f;
    float levelLookLen = Vec4Length(look);
    if (0.0f < levelLookLen) {
        northLook *= levelLookLen;
        northLook.z = z;
        tQuaternion rotator;
        rotator.setAxisAngle(t4vect_ZAxis, angle);
        t4Vector newLook = rotator.xform(northLook);
        Position = CamTargetPos - newLook;
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupCameraShake__21cLookAtChaseAlgorithmfff);
#ifdef SKIP_ASM
/** Starts a shake: the first target and the time to it, for each axis and both sets. */
void cLookAtChaseAlgorithm::setupCameraShake(float minTimeStep, float timeVariance, float spatialVariance)
{
    ShakeNextXTime = minTimeStep + timeVariance * frand();
    ShakeNextYTime = minTimeStep + timeVariance * frand();
    ShakeNextZTime = minTimeStep + timeVariance * frand();
    float verticalVariance = spatialVariance * kShakeVerticalScalar;
    ShakeXTarget = frand(-spatialVariance, spatialVariance);
    ShakeYTarget = frand(-spatialVariance, spatialVariance);
    ShakeZTarget = frand(-verticalVariance, verticalVariance);
    ShakeLastXTarget = 0.0f;
    ShakeLastYTarget = 0.0f;
    ShakeLastZTarget = 0.0f;
    ShakeXCounter = 0.0f;
    ShakeYCounter = 0.0f;
    ShakeZCounter = 0.0f;

    minTimeStep *= 0.5f;
    timeVariance *= 0.5f;
    spatialVariance *= 0.5f;
    verticalVariance *= 0.5f;
    SecondaryShakeNextXTime = minTimeStep + timeVariance * frand();
    SecondaryShakeNextYTime = minTimeStep + timeVariance * frand();
    SecondaryShakeNextZTime = minTimeStep + timeVariance * frand();
    SecondaryShakeXTarget = frand(-spatialVariance, spatialVariance);
    SecondaryShakeYTarget = frand(-spatialVariance, spatialVariance);
    SecondaryShakeZTarget = frand(-verticalVariance, verticalVariance);
    SecondaryShakeLastXTarget = 0.0f;
    SecondaryShakeLastYTarget = 0.0f;
    SecondaryShakeLastZTarget = 0.0f;
    SecondaryShakeXCounter = 0.0f;
    SecondaryShakeYCounter = 0.0f;
    SecondaryShakeZCounter = 0.0f;

    ShakingLastFrame = false;
    ShakeBlendOutTime = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateCameraShake__21cLookAtChaseAlgorithmbT1fff);
#ifdef SKIP_ASM
// One axis's next target, when it is time for it.
static inline void nextShakeTarget(float& counter, float& nextTime, float& lastTarget, float& target,
                                   float minTimeStep, float timeVariance, float spatialVariance)
{
    if (counter > nextTime) {
        nextTime = minTimeStep + timeVariance * frand();
        lastTarget = target;
        target = frand(-spatialVariance, spatialVariance);
        counter -= nextTime;
    }
}

// smoothStep (bx/bxutil.h) from 0: how far an axis is from its last to its next target.
static inline float shakeFraction(float minX, float maxX, float x)
{
    if (minX <= x) {
        if (x <= maxX) {
            float t = x / maxX;
            float t2 = t * t;
            float y = t2 * 3.0f - t * 2.0f * t2;
            if (y > 1.0f)
                y = 1.0f;
            return y;
        }
        return 1.0f;
    }
    return 0.0f;
}

/**
 * Shakes the point the camera looks at, while doShake is set and for two seconds after. Retail bug: the secondary set's
 * counters are never advanced, so it stays on its last targets, 0, and adds nothing.
 */
void cLookAtChaseAlgorithm::updateCameraShake(bool doShake, bool dependsOnDistance, float minTimeStep,
                                              float timeVariance, float spatialVariance)
{
    const float kShakeBlendTime = 2.0f;
    if (doShake)
        ShakeBlendOutTime = 0.0f;
    else if (ShakingLastFrame)
        ShakeBlendOutTime = kShakeBlendTime;
    ShakingLastFrame = doShake;
    if (ShakeBlendOutTime > 0.0f)
        ShakeBlendOutTime = MaxOf(ShakeBlendOutTime - kUpdateTime, 0.0f);
    float blendScalar = ShakeBlendOutTime > 0.0f ? ShakeBlendOutTime * (1.0f / kShakeBlendTime) : 1.0f;
    if (!doShake && !(ShakeBlendOutTime > 0.0f))
        return;

    ShakeXCounter += kUpdateTime;
    ShakeYCounter += kUpdateTime;
    ShakeZCounter += kUpdateTime;
    nextShakeTarget(ShakeXCounter, ShakeNextXTime, ShakeLastXTarget, ShakeXTarget, minTimeStep, timeVariance,
                    spatialVariance);
    nextShakeTarget(ShakeYCounter, ShakeNextYTime, ShakeLastYTarget, ShakeYTarget, minTimeStep, timeVariance,
                    spatialVariance);
    float verticalVariance = spatialVariance * kShakeVerticalScalar;
    nextShakeTarget(ShakeZCounter, ShakeNextZTime, ShakeLastZTarget, ShakeZTarget, minTimeStep, timeVariance,
                    verticalVariance);

    verticalVariance *= 0.5f;
    float actualMinTimeStep = minTimeStep * 0.5f;
    float actualTimeVariance = timeVariance * 0.5f;
    float actualSpatialVariance = spatialVariance * 0.5f;
    nextShakeTarget(SecondaryShakeXCounter, SecondaryShakeNextXTime, SecondaryShakeLastXTarget, SecondaryShakeXTarget,
                    actualMinTimeStep, actualTimeVariance, actualSpatialVariance);
    nextShakeTarget(SecondaryShakeYCounter, SecondaryShakeNextYTime, SecondaryShakeLastYTarget, SecondaryShakeYTarget,
                    actualMinTimeStep, actualTimeVariance, actualSpatialVariance);
    nextShakeTarget(SecondaryShakeZCounter, SecondaryShakeNextZTime, SecondaryShakeLastZTarget, SecondaryShakeZTarget,
                    actualMinTimeStep, actualTimeVariance, verticalVariance);

    float xFraction = shakeFraction(0.0f, ShakeNextXTime, ShakeXCounter);
    float yFraction = shakeFraction(0.0f, ShakeNextYTime, ShakeYCounter);
    float zFraction = shakeFraction(0.0f, ShakeNextZTime, ShakeZCounter);
    float xSecondaryFraction = shakeFraction(0.0f, SecondaryShakeNextXTime, SecondaryShakeXCounter);
    float ySecondaryFraction = shakeFraction(0.0f, SecondaryShakeNextYTime, SecondaryShakeYCounter);
    float zSecondaryFraction = shakeFraction(0.0f, SecondaryShakeNextZTime, SecondaryShakeZCounter);
    float xShift = lerp(ShakeLastXTarget, ShakeXTarget, xFraction);
    float yShift = lerp(ShakeLastYTarget, ShakeYTarget, yFraction);
    float zShift = lerp(ShakeLastZTarget, ShakeZTarget, zFraction);
    xShift += lerp(SecondaryShakeLastXTarget, SecondaryShakeXTarget, xSecondaryFraction);
    yShift += lerp(SecondaryShakeLastYTarget, SecondaryShakeYTarget, ySecondaryFraction);
    zShift += lerp(SecondaryShakeLastZTarget, SecondaryShakeZTarget, zSecondaryFraction);
    const float maxDistance = 150.0f;
    const float distanceScalar = dependsOnDistance && Vec4Length(CamTargetPos - Position) <= maxDistance
                                     ? Vec4Length(CamTargetPos - Position) * 0.1f
                                     : maxDistance * 0.1f;
    CamTargetPos += t4Vector(xShift, yShift, zShift, 0.0f) * (blendScalar * distanceScalar);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", doRaceCamFinalPhase__21cLookAtChaseAlgorithmb);
#ifdef SKIP_ASM
/** Makes the pose, once the update steps have placed the eye and the point it looks at. */
void cLookAtChaseAlgorithm::doRaceCamFinalPhase(bool)
{
    cRaceCamFinalPhaseData finalPhaseData;
    getRaceCamFinalPhaseData(&finalPhaseData);
    calcPitchHeading(false);
    if (finalPhaseData.DoPitchBlending)
        updatePitchBlending(finalPhaseData.PitchBlendingMaxAngleUp, finalPhaseData.PitchBlendingMaxAngleDown,
                            finalPhaseData.PitchBlendingSmoothnessUp, finalPhaseData.PitchBlendingSmoothnessDown);
    updateDebugCam();
    calcPose();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updatePitchBlending__21cLookAtChaseAlgorithmffff);
#ifdef SKIP_ASM
/**
 * Smooths the pitch, more where it would otherwise swing by more than a set number of degrees, then moves the point the
 * camera looks at onto the new line of sight, next to the rider.
 */
void cLookAtChaseAlgorithm::updatePitchBlending(float maxAngleUp, float maxAngleDown, float smoothnessUp,
                                                float smoothnessDown)
{
    bool goingDown = LastPitch < Pitch;
    float smoothness, maxAngle;
    if (goingDown) {
        smoothness = smoothnessDown;
        maxAngle = maxAngleDown;
    } else {
        smoothness = smoothnessUp;
        maxAngle = maxAngleUp;
    }
    float savedPitch = Pitch;
    Pitch = smoothness * LastPitch + (1.0f - smoothness) * savedPitch;
    t4Vector toTarget = CamTargetPos - Position;
    t4Vector look;
    calcLookVectorFromPitchAndHeading(&look);
    float bearing = angleInRadians(toTarget, look);
    float historyFactor;
    if (deg2rad(maxAngle) < bearing)
        historyFactor = smoothness / (bearing / deg2rad(maxAngle));
    else
        historyFactor = smoothness;
    asymptote(Pitch, LastPitch, savedPitch, historyFactor);
    t4Vector newLook;
    calcLookVectorFromPitchAndHeading(&newLook);
    t4Vector toRider = Target->getPosition() - Position;
    t4Vector toRiderOntoLook = projectedOnto(toRider, newLook);
    CamTargetPos = Position + toRiderOntoLook;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", updateDebugCam__21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
/** EA's debug camera is gone; only the check at its end is left. */
void cLookAtChaseAlgorithm::updateDebugCam()
{
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", setupInitialCamDir__21cLookAtChaseAlgorithmff);
#ifdef SKIP_ASM
/** For a snap: starts behind the rider, looking down by height over backDist. */
void cLookAtChaseAlgorithm::setupInitialCamDir(const float backDist, const float height)
{
    LastCamDir = Target->getFront() * backDist;
    LastCamDir -= t4vect_ZAxis * height;
    normalizeInPlace(LastCamDir);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", calcPitchHeading__21cLookAtChaseAlgorithmb);
#ifdef SKIP_ASM
/** Pitch and Heading of the line from the eye to CamTargetPos. skipHeadingTest is not read. */
void cLookAtChaseAlgorithm::calcPitchHeading(bool skipHeadingTest)
{
    float& heading = Heading;
    t4Vector toTarget = CamTargetPos - Position;
    t4Vector toTargetLevel = toTarget;
    float z = toTargetLevel.z;
    toTargetLevel.z = 0.0f;
    float h = Vec4Length(toTargetLevel);
    Pitch = -ATanF(z / h);
    if (0.0f < h)
        heading = 0.0f < Vec4DotOffsettableSecond(toTargetLevel, t4vect_YAxis)
                      ? angleInRadians(toTargetLevel, t4vect_XAxis)
                      : 6.2831855f - angleInRadians(toTargetLevel, t4vect_XAxis);
    else
        heading = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", calcLookVectorFromPitchAndHeading__21cLookAtChaseAlgorithmP8t4Vector);
#ifdef SKIP_ASM
void cLookAtChaseAlgorithm::calcLookVectorFromPitchAndHeading(t4Vector* look_outArg)
{
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    preRotate(mat, t4vect_YAxis, -Pitch);
    preRotate(mat, t4vect_ZAxis, -Heading);
    t4Vector xAxis = mat.getXAxis();
    *look_outArg = xAxis;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", snap__21cLookAtChaseAlgorithmi);
#ifdef SKIP_ASM
/** Puts the camera behind the rider at once, with nothing of the past to smooth, when subjectID is the rider's. */
void cLookAtChaseAlgorithm::snap(int subjectID)
{
    if (subjectID == Target->Rider->getAIIndex()) {
        t4Vector front = Target->getFront();
        t4Vector targetVel = Target->getVelocity();
        FramesSinceHandplant = 5000;
        SecondsSinceLastHandplant = 10.0f;
        LastViewScalar = 1.0f;
        LastHeight = 0.0f;
        DoingHalfPipeCam = false;
        HalfPipeCamInitialized = false;
        LastRailMove = t4vect_Zero;
        LastHalfPipeMove = t4vect_Zero;
        LastHalfPipeDistCorrection = t4vect_Zero;
        LastCamDir = front;
        LastDrop = getRestDrop();
        ExtraBoostDist = 0.0f;
        LastBoostWarp = 0.0f;
        LastLookaheadSkew = leftOf(front);
        AirExitSmoothness = 0.92f;
        HitGroundSinceStartingAirFunc = true;
        AirCamSetupCountdown = -1;
        VerticalJumpFactor = 1.0f;
        LastCameraSwing = 0.0f;
        JiggleFrameCount = 0;
        BoostingLastFrame = false;
        AirSplineScalar = 0.0f;
        ApplyingAirFunc = false;
        LastCrouchFactor = 0.0f;
        LastTargetCrouchFactor = 0.0f;
        LastAirPositionDelta = 0.0f;
        LastAirTargetDelta = 0.0f;
        LastFullAirPositionDelta = 0.0f;
        LastFullAirTargetDelta = 0.0f;
        ViewCamLastFactor = 0.0f;
        ApplyingFullAirFunc = false;
        LastAirFrame = 0;
        HalfPipeBlendOutTimeLeft = 0.0f;
        HalfPipeBlendOutLastLook = t4vect_Zero;
        HalfPipeCrossBlendFullTime = 0.0f;
        HalfPipeCrossBlendTime = 0.0f;
        LastSlowVelocity = targetVel;
        SlowCamEnterLook = front * 250.0f;
        SlowCamState = CABS_BlendingOut;
        SlowCamBlend = 0.5f;
        LastHorizontalMoveLen = 0.0f;
        LastEnemyPullback = 0.0f;
        LastOriginalVel = Target->getFront();
        ShakingLastFrame = false;
        ShakeBlendOutTime = 0.0f;
        LastHandplantRise = 0.0f;
        DoSnap = false;
        SteerTime = 0.0f;
        TurningPIDFilter.clear();
        LastDirectionVel = Target->getFront() * 2.0f;
        LastHorizontalVel = targetVel;
        LastHorizontalVel.z = 0.0f;
        update();
        doRaceCamFinalPhase(true);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", snapCurrent__21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
void cLookAtChaseAlgorithm::snapCurrent()
{
    snap(Target->Rider->getAIIndex());
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", calcPose__21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
/** CalculatedPose from Position, Pitch and Heading. */
void cLookAtChaseAlgorithm::calcPose()
{
    Position.w = 1.0f;
    const t4Vector& pos = Position;
    t4Matrix mat;
    Mat4CopySetReorderVolatile(&mat, &t4mat_Identity);
    mat.translate(pos);
    preRotate(mat, t4vect_YAxis, -Pitch);
    preRotate(mat, t4vect_ZAxis, -Heading);
    CalculatedPose = tPose(mat);
    CalculatedPose.Q = inverse(CalculatedPose.Q);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", getPose__21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
tPose cLookAtChaseAlgorithm::getPose()
{
    return CalculatedPose;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001673B8);
#ifdef SKIP_ASM
/** Returns its first argument; nothing calls it (a debug print that is gone). */
extern "C" void* func_001673B8(void* self, ...)
{
    return self;
}
#endif
