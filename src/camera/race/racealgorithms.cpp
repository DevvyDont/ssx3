#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "camera/cameracontroller.h"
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
#include "placementnew.h"
#include "units.h"
#include "bx/bxutil.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "bx/math3d.h"

#ifdef SKIP_ASM
extern "C" void cLookAtChaseAlgorithm_calcPitchHeading(void* self, int a1);
extern "C" void cLookAtChaseAlgorithm_calcPose(void* self);
extern "C" void cLookAtChaseAlgorithm_updateCameraShake(cLookAtChaseAlgorithm* self, int flag, int sel, float base,
    float spread,
        float r);
extern "C" void cLookAtChaseAlgorithm_setupChaseData(void* self, struct cChaseSetup* out, float a, float b, float c,
    float d,
                              float e, float f, float g, float h);
extern "C" void cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading(void* self, void* out);
extern "C" void cLookAtChaseAlgorithm_snap(void* self, int id);
extern "C" void cLookAtChaseAlgorithm_setupInitialCamDir(cLookAtChaseAlgorithm* self, float a, float b);
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cChaseAlgorithm_cChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a chase camera algorithm on top of the base camera algorithm (default view, near 10, far 30000):
 * AlgorithmType CAMERA_ALGORITHM_CHASE_GENERIC (0x53).
 */
cChaseAlgorithm::cChaseAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_CHASE_GENERIC;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cChaseAlgorithm_setTarget__FPvi);
#ifdef SKIP_ASM
/**
 * Sets the rider a chase camera algorithm follows.
 *
 * Stores @p val at +0x30.
 *
 * @param val  the camera target (On Tour cRiderCameraTarget *camTarget)
 */
void cChaseAlgorithm::setTarget(cRiderCameraTarget* val)
{
    Target = val;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
// From candidtheartist's fork (github.com/candidtheartist/ssx3), via its pull request to this repository.
extern "C" float cPIDFilter_getDefaultProportionFactor(void);

/**
 * Constructs the race chase camera algorithm with its default tuning.
 *
 * Builds the cChaseAlgorithm part and the five splines at +0x304..+0x334, and resets TurningPIDFilter
 * (cPIDFilter_reset with 0). Then sets Position to t4vect_Origin, pitch, heading and roll 0, AlgorithmType
 * CAMERA_ALGORITHM_CHASE_LOOKAT_GENERIC (0x54), the zero vectors (LastVelLookahead, LastRailMove and the half-pipe
 * moves), LastDist 200, LastDrop 0, LastViewScalar 1, SecondsSinceLastHandplant 10, FramesSinceHandplant 5000,
 * half-pipe flags 0, View pi/4 and the PID factors (P 0.0114, history 0, D 0.00128).
 */
cLookAtChaseAlgorithm::cLookAtChaseAlgorithm()
{
    cPIDFilter* filter = &TurningPIDFilter;
    TurningPIDFilter.ProportionFactor = cPIDFilter::getDefaultProportionFactor();
    TurningPIDFilter.ErrorHistoryFactor = cPIDFilter::getDefaultErrorHistoryFactor();
    TurningPIDFilter.DerrivativeFactor = cPIDFilter::getDefaultDerrivativeFactor();
    filter->reset(0.0f);
    Position = t4vect_Origin;
    *(int*)&Pitch = 0;
    AlgorithmType = CAMERA_ALGORITHM_CHASE_LOOKAT_GENERIC;
    *(int*)&Heading = 0;
    *(int*)&CamRoll = 0;
    LastVelLookahead = t4vect_Zero;
    LastDist = 200.0f;
    *(int*)&LastDrop = 0;
    LastPitch = Pitch;
    LastViewScalar = 1.0f;
    SecondsSinceLastHandplant = 10.0f;
    LastHeight = Pitch;
    FramesSinceHandplant = 5000;
    DoingHalfPipeCam = 0;
    HalfPipeCamInitialized = 0;
    LastRailMove = t4vect_Zero;
    LastHalfPipeMove = t4vect_Zero;
    LastHalfPipeDistCorrection = t4vect_Zero;
    View = 0.7853982f;
    TurningPIDFilter.DerrivativeFactor = 0.0012785085f;
    TurningPIDFilter.ErrorHistoryFactor = Pitch;
    TurningPIDFilter.ProportionFactor = 0.011394524f;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", _$_21cLookAtChaseAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a chase camera algorithm: its five splines (+0x334 down to +0x304), then the cCameraAlgorithm part (which
 * frees it when asked).
 */
cLookAtChaseAlgorithm::~cLookAtChaseAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateAlgorithm);
#ifdef SKIP_ASM
/**
 * Runs one frame of the chase camera: snaps first when DoSnap is set, then updates through its virtuals.
 *
 * Calls slot 4 (snapCurrent) when DoSnap is set, then slot 5 (the subclass's per-frame setup) and slot 8
 * (cLookAtChaseAlgorithm_doRaceCamFinalPhase) with @p ignoreCollisions.
 *
 * @param ignoreCollisions  passed on to slot 8 (On Tour updateAlgorithm(bool ignoreCollisions))
 */
void cLookAtChaseAlgorithm::updateAlgorithm(bool ignoreCollisions)
{
    if (DoSnap != 0) {
        snapCurrent();
    }
    update();
    doRaceCamFinalPhase(ignoreCollisions);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_00162560);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_00162560(void) {

}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupChaseData);
#ifdef SKIP_ASM
static inline t4Vector cmLerp_162568(const t4Vector& a, const t4Vector& b, float t)
{
    t4Vector r = Vec4Add(Vec4Scale(a, t), Vec4Scale(b, 1.0f - t));
    return r;
}

// The chase target's position (a copy of its getPosition()).
static inline t4Vector TargetPosition_162568(const cCameraTarget* target)
{
    t4Vector pos = target->getPosition();
    return pos;
}

static inline void SetFrame_162568(cChaseSetup* out, const t4Vector& savedPos, t4Vector tVel, t4Vector tPos)
{
    out->SavedPos = savedPos;
    out->TPos = tPos;
    out->TVel = tVel;
}

/**
 * Fills a chase setup with this frame's target data and the smoothed target velocity.
 *
 * The target's velocity (Target virtual slot 3, cRiderCameraTarget_getVelocity) is replaced by LastOriginalVel when
 * slower than 27.78 and stored back there. Its horizontal part is smoothed into LastHorizontalVel with a lerp factor
 * between the min and max smoothness, picked by the steepness of the velocity (|z| of its direction, mapped from the
 * start slope to the end slope): the powder parameters (@p powderVelMinSmoothness .. @p powderVelEndSlope) when the target's surface type (slot 20) is 2, 3
 * or 13, else the normal ones (@p normalVelMinSmoothness .. @p normalVelEndSlope). While airborne (motion state 1) with a horizontal speed under 27.78,
 * LastHorizontalVel is the target of the lerp instead.
 *
 * The setup gets: SavedPos = Position, TPos = the target's position (slot 1), TVel = smoothed horizontal velocity +
 * the vertical part, MotionState (cRider_getMotionState of Target's Rider), TargetSpeed = the length of TVel, Boost
 * (slot 17), VisualBoost = (Boost + 1) / 2 when Boost is over 0 else 0, Crouch (slot 18), and the words WipedOut
 * (state 2), Handplanting (state 5), Airborne (state 1) and RailSliding (state 4). Setup_Boost, Setup_VisualBoost
 * and Setup_IsTargetHandplanting copy Boost, VisualBoost and Handplanting.
 *
 * @param out  the setup to fill (On Tour's cChaseSetup)
 * @param normalVelMinSmoothness  minimum smoothness on normal snow
 * @param normalVelMaxSmoothness  maximum smoothness on normal snow
 * @param normalVelStartSlope  slope at which normal smoothing starts rising from the minimum
 * @param normalVelEndSlope  slope at which normal smoothing reaches the maximum
 * @param powderVelMinSmoothness  minimum smoothness on powder
 * @param powderVelMaxSmoothness  maximum smoothness on powder
 * @param powderVelStartSlope  slope at which powder smoothing starts rising
 * @param powderVelEndSlope  slope at which powder smoothing reaches the maximum
 */
void cLookAtChaseAlgorithm::setupChaseData(cChaseSetup& out, float normalVelMinSmoothness,
                                           float normalVelMaxSmoothness, float normalVelStartSlope,
                                           float normalVelEndSlope, float powderVelMinSmoothness,
                                           float powderVelMaxSmoothness, float powderVelStartSlope,
                                           float powderVelEndSlope)
{
    t4Vector targetVelocity = Target->getVelocity();
    int mode = Target->Rider->getMotionState();
    if (Vec4Length(targetVelocity) < kph2cps(1.0f)) {
        targetVelocity = LastOriginalVel;
    }
    LastOriginalVel = targetVelocity;
    t4Vector w = targetVelocity;
    w.z = 0.0f;
    t4Vector dz = Vec4Sub(targetVelocity, w);
    t4Vector n = Vec4Dot(targetVelocity,
            targetVelocity) > 0.0f ? Vec4Normalize(targetVelocity) : t4vect_Zero;
    int k = Target->getSurfaceType();
    float lo, hi, startSlope, endSlope;
    if ((unsigned)(k - eST_Snow_Powder) < 2 || k == eST_Impassable) {
        lo = powderVelMinSmoothness;
        hi = powderVelMaxSmoothness;
        startSlope = powderVelStartSlope;
        endSlope = powderVelEndSlope;
    } else {
        lo = normalVelMinSmoothness;
        hi = normalVelMaxSmoothness;
        startSlope = normalVelStartSlope;
        endSlope = normalVelEndSlope;
    }
    float x = __builtin_fabsf(n.z);
    float frac;
    if (x >= startSlope) {
        if (x <= endSlope) {
            frac = (x - startSlope) / (endSlope - startSlope);
        } else {
            frac = 1.0f;
        }
    } else {
        frac = 0.0f;
    }
    float smoothness = lo + (hi - lo) * frac;
    if (mode == MS_Air) {
        if (Vec4Length(w) < kph2cps(1.0f)) {
            w = LastHorizontalVel;
        }
    }
    t4Vector nf = cmLerp_162568(LastHorizontalVel, w, smoothness);
    LastHorizontalVel = nf;
    t4Vector chaseVelocity = Vec4Add(nf, dz);
    out.RailSliding = mode == MS_Railslide;
    out.WipedOut = mode == MS_Wipeout;
    out.Handplanting = mode == MS_Handplant;
    out.Airborne = mode == MS_Air;
    out.MotionState = mode;
    out.Boost = Target->getBoostWarp();
    out.Crouch = Target->getCrouch();
    SetFrame_162568(&out, Position, chaseVelocity, TargetPosition_162568(Target));
    out.TargetSpeed = Vec4Length(out.TVel);
    float visualBoost;
    if (out.Boost > 0.0f) {
        visualBoost = (out.Boost + 1.0f) * 0.5f;
    } else {
        visualBoost = 0.0f;
    }
    out.VisualBoost = visualBoost;
    Setup_Boost = out.Boost;
    Setup_VisualBoost = out.VisualBoost;
    Setup_IsTargetHandplanting = out.Handplanting;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupHandplantBlend);
#ifdef SKIP_ASM
/**
 * Sets the chase setup's handplant blend-out weight (+0x48, On Tour HandplantBlendOut) from the frames since the last
 * handplant.
 *
 * While the setup says the rider is handplanting (+0x5C) FramesSinceHandplant is reset and the weight is 1. Otherwise
 * the counter counts up (capped at 820); the weight stays 1 for 120 frames, then falls by 1/700 per frame to 0.
 *
 * @param obj  the frame's chase setup (On Tour cChaseSetup& chaseSetup_outArg)
 */
void cLookAtChaseAlgorithm::setupHandplantBlend(cChaseSetup& obj)
{
    float handplantBlendOut;
    if (obj.Handplanting == 0) {
        if (FramesSinceHandplant < 820)
            FramesSinceHandplant = FramesSinceHandplant + 1;
        int elapsedFrames = FramesSinceHandplant;
        handplantBlendOut = 1.0f;
        if (elapsedFrames >= 0x78)
            handplantBlendOut = 1.0f - ((float)elapsedFrames - 120.0f) * 0.0014285714f;
        if (handplantBlendOut < 0.0f)
            handplantBlendOut = 0.0f;
    } else {
        FramesSinceHandplant = 0;
        handplantBlendOut = 1.0f;
    }
    obj.HandplantBlendOut = handplantBlendOut;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupHalfPipeCam);
#ifdef SKIP_ASM
static inline void Normalize_162A20(t4Vector& v)
{
    Vec4DivInPlace(v, Vec4Length(v));
}

/**
 * Tracks take-offs for the air cameras and decides whether the half-pipe swing camera should run.
 *
 * While the setup is airborne (+0x60): on the first airborne frame (AirborneLastFrame clear), when the speed (+0x44)
 * is positive, the normalised velocity (+0x20) points steeply up (z > 0.85) and the target's last ground normal (slot
 * 9) is nearly horizontal (z < 0.1, a wall), it starts the half-pipe cam (HalfPipeInitWait 0, DoingHalfPipeCam 1). It
 * then sets AirborneLastFrame and, when no air function is running and at least 31 AI ticks (AITick, AITick)
 * have passed since LastAirFrame, AirCamSetupCountdown = 15. Every airborne frame stores the AI tick in LastAirFrame.
 * On the first frame back on the ground it clears AirborneLastFrame, DoingHalfPipeCam and HalfPipeCamInitialized.
 *
 * @param trig  the frame's chase setup, not a trigger (On Tour cChaseSetup& setup_outArg)
 */
void cLookAtChaseAlgorithm::setupHalfPipeCam(cChaseSetup& trig)
{
    if (trig.Airborne)
    {
        if (AirborneLastFrame == 0)
        {
            t4Vector dir = trig.TVel;
            if (trig.TargetSpeed > 0.0f)
            {
                Normalize_162A20(dir);
                if (dir.z > 0.85f)
                {
                    cRiderCameraTarget* obj = Target;
                    t4Vector groundNormal = obj->getLastGroundNormal();
                    if (groundNormal.z < 0.1f)
                    {
                        HalfPipeInitWait = 0.0f;
                        DoingHalfPipeCam = 1;
                    }
                }
            }
            AirborneLastFrame = 1;
            int late = AITick() - LastAirFrame >= 31;
            if (ApplyingAirFunc == 0 && late)
                AirCamSetupCountdown = 15;
        }
        else
        {
            LastAirFrame = AITick();
            return;
        }
    }
    else if (AirborneLastFrame)
    {
        AirborneLastFrame = 0;
        DoingHalfPipeCam = 0;
        HalfPipeCamInitialized = 0;
    }
    if (trig.Airborne)
        LastAirFrame = AITick();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateCamTarget);
#ifdef SKIP_ASM
/**
 * Aims the chase camera at the rider: copies the setup's target position (TPos) into CamTargetPos.
 *
 * @param setup  the frame's chase setup (On Tour const cChaseSetup&)
 */
void cLookAtChaseAlgorithm::updateCamTarget(const cChaseSetup& setup)
{
    CamTargetPos = setup.TPos;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateCamTargetLate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"




static inline float Min_162B90(float a, float b)
{
    return MinOf(a, b);
}

static inline float ClampLo_162B90(float v, float lo)
{
    if (v >= lo) {
        return v;
    }
    return lo;
}



/**
 * Raises the look-at point above the rider by a smoothed height that grows with speed, boost and crouch.
 *
 * t = min(max(speed - 1388.9, 0) / 1944.4, 1) (speeds are cm/s: 50 km/h up to 120 km/h). The crouch term x is the
 * setup's Crouch (+0x54), or LastTargetCrouchFactor while airborne (+0x60), and is stored in LastTargetCrouchFactor.
 * LastHeight = e * LastHeight + (1 - e) * (a + t * b + Boost (+0x4C) * d + c * x); CamTargetPos += Z * LastHeight,
 * then cLookAtChaseAlgorithm_verify (the eye sanity check) runs.
 *
 * @param src  the frame's chase setup (On Tour const cChaseSetup&)
 * @param defaultHeight  base height (On Tour defaultHeight)
 * @param height  extra height at full speed (On Tour height)
 * @param crouchCorrection  height per unit of crouch (On Tour crouchCorrection)
 * @param boostHeight  height per unit of boost (On Tour boostHeight)
 * @param smoothness  smoothing: the weight kept from last frame (On Tour smoothness)
 */
void cLookAtChaseAlgorithm::updateCamTargetLate(const cChaseSetup& src, float defaultHeight, float height,
        float crouchCorrection, float boostHeight, float smoothness)
{
    float dist = src.TargetSpeed - kph2cps(50.0f);
    float speedFrac = Min_162B90(ClampLo_162B90(dist, 0.0f) * 0.0005142857f, 1.0f);
    float x;
    if (src.Airborne != 0) x = LastTargetCrouchFactor;
    else x = src.Crouch;
    LastTargetCrouchFactor = x;
    float smoothedHeight = smoothness * LastHeight
            + (1.0f - smoothness)
                    * (defaultHeight + speedFrac * height + src.Boost * boostHeight + crouchCorrection * x);
    LastHeight = smoothedHeight;
    Vec4AddInPlaceSplitNoClobberSetReorder(CamTargetPos, Vec4ScaleOffsettable(t4vect_ZAxis, smoothedHeight));
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupCamDirection);
#ifdef SKIP_ASM
static inline void Normalize_162C78(t4Vector& v)
{
    Vec4DivInPlace(v, Vec4Length(v));
}

static inline float Clamp_162C78(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

static inline void LerpTo_162C78(t4Vector& out, const t4Vector& p, const t4Vector& q, float t)
{
    out = Vec4Add(Vec4Scale(p, t), Vec4Scale(q, 1.0f - t));
}

/**
 * Computes the frame's chase direction (the setup's CameraDirection) from the rider's velocity, damping turns with
 * TurningPIDFilter.
 *
 * Above 27.8 cm/s (1 km/h): takes the target's velocity (slot 3; LastDirectionVel when shorter than 1) into
 * LastDirectionVel and gets an angle term between it and LastCamDir (pi/2 - func_0031C128 (acosf) of their normalised
 * dot product), less 0.19 rad and floored at 0. TurningPIDFilter runs inline on that term (InputHistory,
 * ResultHistory, Difference, NextFreeIndex). Its result sets a weight s from 0.995 (no turn) down to 0.956 (0.40 or
 * more); s becomes its fourth root when the rider's mGroundMaterial (a world section id, see ai/rider.cpp) is 11..13.
 * LastCamDir = s * LastCamDir + (1 - s) * velocity / speed. Below that speed LastCamDir is kept. The normalised
 * result goes to the setup.
 *
 * @param info  the frame's chase setup (On Tour cChaseSetup& chaseSetup_outArg)
 */
void cLookAtChaseAlgorithm::setupCamDirection(cChaseSetup& info)
{
    t4Vector n;
    if (info.TargetSpeed > kph2cps(1.0f)) {
        t4Vector velocity = Target->getVelocity();
        if (Vec4Dot(velocity, velocity) < 1.0f) {
            velocity = LastDirectionVel;
        }
        LastDirectionVel = velocity;
        float ang;
        float len = SqrtF(Vec4Dot(LastCamDir, LastCamDir) *
                          Vec4Dot(LastDirectionVel, LastDirectionVel));
        if (len < 0.001f) {
            ang = 0.0f;
        } else {
            ang = 1.5707964f -
                  func_0031C128(Clamp_162C78(Vec4Dot(LastCamDir, LastDirectionVel) / len, -1.0f, 1.0f));
        }
        ang = MaxOf(ang - 0.19082478f, 0.0f);
        float prev = TurningPIDFilter.ResultHistory[(TurningPIDFilter.NextFreeIndex + 4) % 5];
        float error = ang - TurningPIDFilter.ResultHistory[(TurningPIDFilter.NextFreeIndex + 4) % 5];
        cPIDFilter* pidFilter = &TurningPIDFilter;
        float sum = 0.0f;
        for (int i = 0; i < 5; i++) {
            sum += pidFilter->Difference[i];
        }
        int prevIndex = (pidFilter->NextFreeIndex + 4) % 5;
        float val = prev + error * pidFilter->ProportionFactor + sum * pidFilter->ErrorHistoryFactor +
                    (pidFilter->InputHistory[prevIndex] - ang) * pidFilter->DerrivativeFactor;
        pidFilter->InputHistory[pidFilter->NextFreeIndex] = ang;
        pidFilter->ResultHistory[pidFilter->NextFreeIndex] = val;
        pidFilter->Difference[pidFilter->NextFreeIndex] = ang - val;
        float smoothing = (1.0f - MaxOf(MinOf(val * 2.521413f, 1.0f), 0.0f)) * 0.039464056f +
                  0.9555266f;
        pidFilter->NextFreeIndex = (pidFilter->NextFreeIndex + 1) % 5;
        if ((unsigned)(Target->Rider->mGroundMaterial - 11) < 3) {
            smoothing = SqrtF(SqrtF(smoothing));
        }
        LerpTo_162C78(n, LastCamDir, Vec4Scale((*(&info.TVel)), 1.0f / info.TargetSpeed), smoothing);
        LastCamDir = n;
    } else {
        n = LastCamDir;
    }
    Normalize_162C78(n);
    (*(&info.CameraDirection)) = n;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateFollowDistance);
#ifdef SKIP_ASM
// FAKEMATCH: a dead two-statement chain `int u = 0; int w = u;` in the select's else arm (it outlives jump1's unused-set pass, so the
// `pk = &f` select is rewritten only after purge_addressof, which then gives g the lower stack slot); plain form 99.95%. Byte-identical and behaves like the plain form; landed marked under
// the 2026-11-14 ruling (portable, behaviour-preserving steering only); replace it when an honest spelling matches.
extern "C" void* cLookAtChaseAlgorithm_verify(void* self);


// PORT: PS2 sqrt.s asm helper; use sqrtf on PC.
static inline float Sqrt_163010(float x)
{
#if EE_INLINE_ASM
    float r;
    __asm__("sqrt.s %0,%1" : "=f"(r) : "f"(x));
    return r;
#else
    return __builtin_sqrtf(x);
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Length_163010(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place v *= s).
static inline void ScaleEq_163010(t4Vector& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4Vector Sub_163010(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

extern "C" void cLookAtChaseAlgorithm_updateFollowDistance_impl(char* self, char* trig, float a0, float b, float c, float d, float e, float f, float g) __asm__("cLookAtChaseAlgorithm_updateFollowDistance");
/**
 * Sets how far the eye trails the look-at point, from the rider's speed and boost, smoothed in LastDist.
 *
 * The wanted distance is a0 + b * 1e-4 * h^1.5 with h = max(speed (+0x44) - c, 0), clamped to [a0, 5 * a0]. When the
 * setup's Boost (+0x4C) rises above LastBoostWarp, ExtraBoostDist restarts at d * sqrt(boost); each frame it loses e
 * (floored at 0) and is added on; LastBoostWarp takes the boost. LastDist = k * LastDist + (1 - k) * wanted, with k =
 * g when the distance shrinks and f when it grows. Position = CamTargetPos - CameraDirection (+0x30) scaled to
 * LastDist, then cLookAtChaseAlgorithm_verify (the eye sanity check). Callers pass seven floats; On Tour's eighth
 * (defaultViewScalar) is gone.
 *
 * @param trig  the frame's chase setup, not a trigger (On Tour const cChaseSetup& setup)
 * @param stoppedDist  distance when stopped (On Tour stoppedDist)
 * @param distPerSpeed  distance added with speed (On Tour distPerSpeed)
 * @param reduceSpeed  speed below which no distance is added (On Tour reduceSpeed)
 * @param boostDist  boost distance (On Tour boostDist)
 * @param boostBleed  boost distance lost per frame (On Tour boostBleed)
 * @param accelSmoothness  smoothing while the distance grows (On Tour accelSmoothness)
 * @param decelSmoothness  smoothing while it shrinks (On Tour decelSmoothness)
 */
extern "C" void cLookAtChaseAlgorithm_updateFollowDistance_impl(char* self, char* trig, float stoppedDist, float distPerSpeed, float reduceSpeed, float boostDist, float boostBleed, float accelSmoothness, float decelSmoothness)
{
    t4Vector cameraDirection = *(t4Vector*)(trig + 0x30);
    float reducedSpeed = *(float*)(trig + 0x44) - reduceSpeed;
    if (reducedSpeed < 0.0f)
        reducedSpeed = 0.0f;
    float idealDist = stoppedDist + distPerSpeed * (reducedSpeed * 9.999999747378752e-05f) * Sqrt_163010(reducedSpeed);
#if EE_INLINE_ASM
    idealDist = (stoppedDist * 5.0f) <? (idealDist >? stoppedDist);
#else
    idealDist = MinOf(stoppedDist * 5.0f, MaxOf(idealDist, stoppedDist));
#endif /* EE_INLINE_ASM */
    if (*(float*)(self + 0x1EC) < *(float*)(trig + 0x4C))
        *(float*)(self + 0x1E8) = boostDist * Sqrt_163010(*(float*)(trig + 0x4C));
#if EE_INLINE_ASM
    float extra = (*(float*)(self + 0x1E8) - boostBleed) >? 0.0f;
#else
    float bledBoostDist = *(float*)(self + 0x1E8) - boostBleed;
    float extra = MaxOf(bledBoostDist, 0.0f);
#endif /* EE_INLINE_ASM */
    *(float*)(self + 0x1EC) = *(float*)(trig + 0x4C);
    *(float*)(self + 0x1E8) = extra;
    idealDist += extra;
    const float* pk;
    if (idealDist < *(float*)(self + 0x1D0))
        pk = &decelSmoothness;
    else
    {
        int deadZero = 0; // FAKEMATCH: dead chain, see header
        int w = deadZero;
        pk = &accelSmoothness;
    }
    const float& k = *pk;
    float cur = k * *(float*)(self + 0x1D0) + (1.0f - k) * idealDist;
    *(float*)(self + 0x1D0) = cur;
    ScaleEq_163010(cameraDirection, cur / Length_163010(cameraDirection));
    t4Vector eyePos = Sub_163010(*(t4Vector*)(self + 0x20), cameraDirection);
    *(t4Vector*)(self + 0x40) = eyePos;
    cLookAtChaseAlgorithm_verify(self);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateLateralShift);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"



// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4Vector Sub_163158(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__ volatile(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add into destination).
static inline void AddTo_163158(t4Vector& r, const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__ volatile(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
#else
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector Scale_163158(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
    int t;
    __asm__ volatile(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector times scalar).
static inline void ScaleEq_163158(t4Vector& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__ volatile(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4Vector Cross_163158(const t4Vector* a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__ volatile(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(*a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a->y * b.z - b.y * a->z;
    r.y = a->z * b.x - b.z * a->x;
    r.z = a->x * b.y - b.x * a->y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Length_163158(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__ volatile(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Shifts the eye, and part of the way the look-at point, sideways from the line of sight.
 *
 * The shift is Z x (CamTargetPos - Position) scaled to @p proportion times the eye distance. When it is nonzero,
 * Position moves by it and CamTargetPos by it times @p targetProportion. Ends with cLookAtChaseAlgorithm_verify (the eye sanity
 * check).
 *
 * @param info  the frame's chase setup; not read
 * @param proportion  the sideways shift as a fraction of the eye distance; the sign picks the side
 * @param targetProportion  the fraction of the shift also applied to the look-at point
 */
void cLookAtChaseAlgorithm::updateLateralShift(const cChaseSetup& info, float proportion, float targetProportion)
{
    float zero = 0.0f;
    t4Vector look = Sub_163158(CamTargetPos, Position);
    t4Vector left = Cross_163158(&t4vect_ZAxis, look);
    float len = Length_163158(left);
    if (len > zero) {
        ScaleEq_163158(left, proportion * Length_163158(look) / len);
        AddTo_163158(Position, Position, left);
        t4Vector targetShift = Scale_163158(left, targetProportion);
        AddTo_163158(CamTargetPos, CamTargetPos, targetShift);
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateDropWithSpeed);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// The per-frame camera input record (0x70 bytes) that cLookAtChaseAlgorithm_setupChaseData fills from the target for the chase algorithms.



/**
 * Lowers the eye by a smoothed drop that grows with speed, less a fixed rise, plus a crouch or boost term.
 *
 * t ramps from 0 to 1 between speeds 833.3 and 1666.7 cm/s (30 to 60 km/h). The crouch term x = t^2 * d * (Crouch
 * (+0x54) - 0.5), or LastCrouchFactor while airborne (+0x60), is stored in LastCrouchFactor. LastDrop = e * LastDrop
 * + (1 - e) * (a * 1e-4 * s^1.5 - b + max(x, c * sqrt(Boost))), with s = max(speed - 1388.9, 0); Position -= Z *
 * LastDrop, then cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param src  the frame's chase setup (On Tour const cChaseSetup&)
 * @param dropPerSpeed  drop added with speed (On Tour dropPerSpeed)
 * @param defaultRise  constant rise (On Tour defaultRise)
 * @param boostDrop  drop per square root of boost (On Tour boostDrop)
 * @param crouchDrop  drop per unit of crouch at speed (On Tour crouchDrop)
 * @param smoothness  smoothing: the weight kept from last frame (On Tour smoothness)
 */
void cLookAtChaseAlgorithm::updateDropWithSpeed(cChaseSetup* src, float dropPerSpeed, float defaultRise,
        float boostDrop, float crouchDrop, float smoothness)
{
    float dist = ClampLo_162B90(src->TargetSpeed - kph2cps(50.0f), 0.0f);
    float speedFrac;
    if (src->TargetSpeed >= kph2cps(30.0f)) {
        if (src->TargetSpeed <= kph2cps(60.0f))
            speedFrac = (src->TargetSpeed - kph2cps(30.0f)) / kph2cps(30.0f);
        else
            speedFrac = 1.0f;
    } else {
        speedFrac = 0.0f;
    }
    float tt = speedFrac * speedFrac;
    float x;
    if (src->Airborne != 0) x = LastCrouchFactor;
    else x = tt * crouchDrop * (src->Crouch - 0.5f);
    LastCrouchFactor = x;
    float smoothedDrop = smoothness * LastDrop
            + (1.0f - smoothness) * (dropPerSpeed * (dist * 0.0001f) * SqrtF(dist) - defaultRise
                    + MaxOf(x, boostDrop * SqrtF(src->Boost)));
    LastDrop = smoothedDrop;
    Vec4SubInPlaceSplitNoClobberSetReorder(Position, Vec4ScaleOffsettable(t4vect_ZAxis, smoothedDrop));
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateFOVWithSpeed);
#ifdef SKIP_ASM
/**
 * Widens the field of view with speed and boost.
 *
 * x = 1 + fOVSpeedScalar * 1e-7 * speed^2 + (fOVBoostScalar - 1) * Boost (+0x4C). The smoothing is @p smoothness on
 * the ground; for setup motion state (+0x40) 1 (MS_Air) it is 1, freezing the view, and 0.999 for the other states.
 * LastViewScalar = k * LastViewScalar + (1 - k) * x; View = defaultViewScalar * pi/4 * LastViewScalar. Ends with
 * cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param obj  the frame's chase setup (On Tour const cChaseSetup& setup)
 * @param fOVSpeedScalar  how much speed widens the view
 * @param defaultViewScalar  the base view as a multiple of pi/4
 * @param fOVBoostScalar  the view multiple at full boost
 * @param smoothness  the smoothing in motion state 0 (MS_Ground)
 */
void cLookAtChaseAlgorithm::updateFOVWithSpeed(const cChaseSetup& obj, float fOVSpeedScalar, float defaultViewScalar,
                                               float fOVBoostScalar, float smoothness)
{
    float k = obj.TargetSpeed;
    float x = fOVSpeedScalar * (k * 1.0e-7f) * k + 1.0f + (fOVBoostScalar - 1.0f) * obj.Boost;
    int mode = obj.MotionState;
    if (mode == MS_Air)
        smoothness = 1.0f;
    else if (mode != 0)
        smoothness = 0.999f;
    LastViewScalar = smoothness * LastViewScalar + (1.0f - smoothness) * x;
    View = defaultViewScalar * 0.7853982f * LastViewScalar;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateHandplant);
#ifdef SKIP_ASM
/**
 * Handles the eye around handplants: holds the look vector while planted, eases back afterwards and adds a smoothed
 * rise.
 *
 * While the setup says handplanting (+0x5C): SecondsSinceLastHandplant = 0 and LastHandplantLook = CamTargetPos -
 * Position. After it, for up to 5 s the counter advances by 1/60, and while it is under @p exitDelay Position blends by a
 * smoothstep from CamTargetPos - LastHandplantLook back to the current eye. LastRiderPos takes the setup's position
 * (+0x10). LastHandplantRise = f * LastHandplantRise + (1 - f) * e while planted and g * LastHandplantRise after;
 * Position.z rises by it, then cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * The first three floats are not read: On Tour's tangent-following handplant camera is gone. Callers pass an eighth
 * float (0.455, On Tour zScalar) that is not declared either.
 *
 * @param trig  the frame's chase setup, not a trigger (On Tour const cChaseSetup& setup)
 * @param distanceAlongTangent  not read (On Tour distanceAlongTangent; callers pass 348.6)
 * @param distanceAboveTangent  not read (On Tour distanceAboveTangent; callers pass 66.3)
 * @param speedToTarget  not read (On Tour speedToTarget; callers pass 162.3)
 * @param exitDelay  seconds over which the eye eases back after a handplant (On Tour exitDelay)
 * @param rise  rise while planted (On Tour rise)
 * @param riseEnterSmoothness  smoothing of the rise while planted (On Tour riseEnterSmoothness)
 * @param riseExitSmoothness  per-frame decay of the rise after the handplant (On Tour riseExitSmoothness)
 */
void cLookAtChaseAlgorithm::updateHandplant(cChaseSetup* trig, float distanceAlongTangent, float distanceAboveTangent,
                                            float speedToTarget, float exitDelay, float rise,
                                            float riseEnterSmoothness, float riseExitSmoothness)
{
    if (trig->Handplanting)
    {
        t4Vector look = Vec4Sub(*(&CamTargetPos), *(&Position));
        SecondsSinceLastHandplant = 0.0f;
        *(&LastHandplantLook) = look;
    }
    else if (SecondsSinceLastHandplant < 5.0f)
    {
        SecondsSinceLastHandplant += 1.0f / 60.0f;
        if (SecondsSinceLastHandplant < exitDelay)
        {
            float fractionDone = SecondsSinceLastHandplant / exitDelay;
            float fractionSquared = fractionDone * fractionDone;
            float smoothFraction = fractionSquared * 3.0f - (fractionSquared + fractionSquared) * fractionDone;
            if (smoothFraction > 1.0f)
                smoothFraction = 1.0f;
            t4Vector blendedPos = Vec4Add(Vec4Scale(Vec4Sub(*(&CamTargetPos), *(&LastHandplantLook)),
                    1.0f - smoothFraction),
                                             Vec4Scale(*(&Position), smoothFraction));
            *(&Position) = blendedPos;
        }
    }
    *(&LastRiderPos) = trig->TPos;
    float z;
    if (trig->Handplanting)
        z = riseEnterSmoothness * LastHandplantRise + (1.0f - riseEnterSmoothness) * rise;
    else
        z = riseExitSmoothness * LastHandplantRise;
    LastHandplantRise = z;
    Position.z += z;
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001635C0);
#ifdef SKIP_ASM
/**
 * Does nothing (nothing in the code or data refers to it).
 */
extern "C" void func_001635C0(void) {

}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001635C8);
#ifdef SKIP_ASM
/**
 * Returns 0.0f; nothing in the code or data refers to it.
 *
 * One of a run of unreferenced stubs (func_001635C0 .. doRenderAirTargetGraph) before the camera's air-spline getters
 * getAirPositionCamCSI and getAirTargetCamCSI.
 *
 * @return 0.0f
 */
extern "C" float func_001635C8(void) {
    return 0.0f;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderAirPositionGraph);
#ifdef SKIP_ASM
/**
 * Returns 0; nothing in the code or data refers to it.
 *
 * One of the unreferenced stubs func_001635C0 .. doRenderAirTargetGraph.
 *
 * @return 0
 */
extern "C" int doRenderAirPositionGraph(void) {
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderAirTargetGraph);
#ifdef SKIP_ASM
/**
 * Returns 0; nothing in the code or data refers to it.
 *
 * The last of the unreferenced stubs func_001635C0 .. doRenderAirTargetGraph.
 *
 * @return 0
 */
extern "C" int doRenderAirTargetGraph(void) {
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getAirPositionCamCSI);
#ifdef SKIP_ASM
/**
 * Returns cLookAtChaseAlgorithm::curAirPositionSpline: the AirPositionSpline that cLookAtChaseAlgorithm_updateAirCam
 * evaluated this frame, or 0.
 *
 * @return the spline's address (0 when no air curve is running; cLookAtChaseAlgorithm::airSplineActiveFlag is the
 * matching flag)
 */
extern "C" cCubicSplineInterpolant* getAirPositionCamCSI(void) {
    return cLookAtChaseAlgorithm::curAirPositionSpline;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getAirTargetCamCSI);
#ifdef SKIP_ASM
/**
 * Returns cLookAtChaseAlgorithm::curAirTargetSpline: the AirTargetSpline that cLookAtChaseAlgorithm_updateAirCam
 * evaluated this frame, or 0.
 *
 * @return the spline's address (0 when no air curve is running)
 */
extern "C" cCubicSplineInterpolant* getAirTargetCamCSI(void) {
    return cLookAtChaseAlgorithm::curAirTargetSpline;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateAirCam);
#ifdef SKIP_ASM
// 0 below lo, 1 above hi, linear in between.
static inline float Ramp_1635F8(const float& x, float lo, float hi)
{
    if (lo <= x) {
        if (x <= hi) {
            return (x - lo) / (hi - lo);
        }
        return 1.0f;
    }
    return 0.0f;
}

// Walks x toward limit by one 60 Hz frame.
static inline void Approach_1635F8(float& x, float limit)
{
    if (limit - 1.0f / 60.0f <= x) {
        x = limit;
    } else {
        x = MinOf(x + (1.0f / 60.0f), limit);
    }
}

static inline float Lerp_1635F8(float a, float b, float t)
{
    return t * b + (1.0f - t) * a;
}

#define I_1635F8 ((char*)info)
/**
 * Adds the jump camera's vertical swoop: builds height curves for the look-at point and the eye at take-off, plays
 * them through the air and fades them out after landing.
 *
 * While airborne (+0x60) outside the half-pipe cam, AirCamSetupCountdown counts down (cut short once the target's air
 * predictor is done, slot 19). At 14 it builds the full-air curves (FullAirTargetSpline, FullAirPositionSpline: 13
 * keys over 4 s) scaled by amplitude * fullScalar * a 0..1 ramp of the target's vertical jump (slot 21, 300..500),
 * and sets ApplyingFullAirFunc. At 0 it builds AirTargetSpline and AirPositionSpline with the same keys stretched to
 * the total air time (slot 12) and scaled by amplitude * VerticalJumpFactor * a smoothstep of the air time over
 * 1.7..2.8 s, and sets ApplyingAirFunc. Running curves are evaluated (cCubicSplineInterpolant_evaluate,
 * cCubicSplineInterpolant::evaluate) into the Last*Delta fields; cLookAtChaseAlgorithm::airSplineActiveFlag,
 * cLookAtChaseAlgorithm::curAirPositionSpline and cLookAtChaseAlgorithm::curAirTargetSpline publish the
 * active air splines. On landing AirExitSmoothness is set (0.93 toward @p exitSmoothness over 1.2..2.2 s of full-air
 * time, then halfway toward 1 for landing angles 1.05..1.4, slot 23), the curves stop, and from then on the deltas
 * decay by it each frame. The deltas, blended by AirCamTimeInAir / @p blendTime and scaled by eye distance / 300,
 * raise CamTargetPos and Position; after cLookAtChaseAlgorithm_verify (the eye sanity check) the eye is put back at its old distance
 * (at least 50).
 *
 * @param info  the frame's chase setup (On Tour const cChaseSetup& setup)
 * @param fullScalar  scale of the full-air curves relative to @p amplitude
 * @param blendTime  seconds over which the air curves take over from the full-air curves
 * @param amplitude  overall height of the curves
 * @param exitSmoothness  the landing decay factor reached after long airs
 */
// Builds and evaluates the chase camera's jump/landing curves (splines at +0x304..+0x328).
void cLookAtChaseAlgorithm::updateAirCam(const cChaseSetup& info, float fullScalar, float blendTime, float amplitude,
                                         float exitSmoothness)
{
    float dist = Vec4Length(Vec4Sub(*(&CamTargetPos), *(&Position)));
    if (info.Airborne != 0 && DoingHalfPipeCam == 0) {
        float start = 0.0f;
        if (--AirCamSetupCountdown > 0 && Target->isAirPredictorDone()) {
            start = (float)(16 - AirCamSetupCountdown) * (1.0f / 60.0f);
            AirCamSetupCountdown = 0;
        }
        if (AirCamSetupCountdown == 14) {
            FullAirCamTimeInAir = 1.0f / 60.0f;
            float k = Ramp_1635F8(Target->getVerticalJump(), 300.0f, 500.0f);
            float airAmplitude = amplitude * fullScalar * k;
            VerticalJumpFactor = k;
            if (0.0f < airAmplitude) {
                cCubicSplineInterpolant* sa = &FullAirTargetSpline;
                cCubicSplineInterpolant* sb = &FullAirPositionSpline;
                sa->initAsNatural(13);
                sa->addPoint(0.0f, 0.0f);
                sa->addPoint(0.33f, airAmplitude * -121.13467f);
                sa->addPoint(0.66f, airAmplitude * -217.74011f);
                sa->addPoint(0.99888545f, airAmplitude * -254.97467f);
                sa->addPoint(1.33f, airAmplitude * -250.59221f);
                sa->addPoint(1.66f, airAmplitude * -193.38156f);
                sa->addPoint(2.0f, airAmplitude * -63.029514f);
                sa->addPoint(2.33f, airAmplitude * 110.80419f);
                sa->addPoint(2.66f, airAmplitude * 307.4677f);
                sa->addPoint(3.0f, airAmplitude * 496.44952f);
                sa->addPoint(3.33f, airAmplitude * 689.6501f);
                sa->addPoint(3.66f, airAmplitude * 820.5334f);
                sa->addPoint(4.0f, airAmplitude * 849.3922f);
                sb->initAsNatural(13);
                sb->addPoint(0.0f, 0.0f);
                sb->addPoint(0.33f, airAmplitude * -22.06366f);
                sb->addPoint(0.66f, airAmplitude * -34.630375f);
                sb->addPoint(1.0f, airAmplitude * 13.823331f);
                sb->addPoint(1.3290001f, airAmplitude * 92.12851f);
                sb->addPoint(1.6595f, airAmplitude * 213.19124f);
                sb->addPoint(2.0000672f, airAmplitude * 383.46198f);
                sb->addPoint(2.3337116f, airAmplitude * 624.283f);
                sb->addPoint(2.6603856f, airAmplitude * 813.0821f);
                sb->addPoint(3.0f, airAmplitude * 977.6587f);
                sb->addPoint(3.33f, airAmplitude * 1070.9467f);
                sb->addPoint(3.6596754f, airAmplitude * 1104.7699f);
                sb->addPoint(4.0f, airAmplitude * 1131.4308f);
                AirCamMaxTime = 4.0f;
                ApplyingFullAirFunc = 1;
                AirSplineScalar = 1.0f;
                AirTimeScalar = 1.0f;
                HitGroundSinceStartingAirFunc = 0;
            }
        }
        if (AirCamSetupCountdown == 0) {
            AirCamTimeInAir = start;
            float len = Target->getTotalAirTime();
            float sx = len * 0.25f;
            float k;
            if (1.7f <= len) {
                if (len <= 2.8f) {
                    float airTimeFrac = (len - 1.7f) / (2.8f - 1.7f);
                    float airTimeFracSq = airTimeFrac * airTimeFrac;
                    k = airTimeFracSq * 3.0f - (airTimeFrac + airTimeFrac) * airTimeFracSq;
                    if (k > 1.0f) {
                        k = 1.0f;
                    }
                } else {
                    k = 1.0f;
                }
            } else {
                k = 0.0f;
            }
            float airAmplitude = k * amplitude * VerticalJumpFactor;
            if (0.0f < airAmplitude) {
                cCubicSplineInterpolant* sc = &AirTargetSpline;
                cCubicSplineInterpolant* sd = &AirPositionSpline;
                sc->initAsNatural(13);
                sc->addPoint(0.0f, 0.0f);
                sc->addPoint(sx * 0.33f, airAmplitude * -121.13467f);
                sc->addPoint(sx * 0.66f, airAmplitude * -217.74011f);
                sc->addPoint(sx * 0.99888545f, airAmplitude * -254.97467f);
                sc->addPoint(sx * 1.33f, airAmplitude * -250.59221f);
                sc->addPoint(sx * 1.66f, airAmplitude * -193.38156f);
                sc->addPoint(sx * 2.0f, airAmplitude * -63.029514f);
                sc->addPoint(sx * 2.33f, airAmplitude * 110.80419f);
                sc->addPoint(sx * 2.66f, airAmplitude * 307.4677f);
                sc->addPoint(sx * 3.0f, airAmplitude * 496.44952f);
                sc->addPoint(sx * 3.33f, airAmplitude * 689.6501f);
                sc->addPoint(sx * 3.66f, airAmplitude * 820.5334f);
                sc->addPoint(sx * 4.0f, airAmplitude * 849.3922f);
                sd->initAsNatural(13);
                sd->addPoint(0.0f, 0.0f);
                sd->addPoint(sx * 0.33f, airAmplitude * -22.06366f);
                sd->addPoint(sx * 0.66f, airAmplitude * -34.630375f);
                sd->addPoint(sx * 1.0f, airAmplitude * 13.823331f);
                sd->addPoint(sx * 1.3290001f, airAmplitude * 92.12851f);
                sd->addPoint(sx * 1.6595f, airAmplitude * 213.19124f);
                sd->addPoint(sx * 2.0000672f, airAmplitude * 383.46198f);
                sd->addPoint(sx * 2.3337116f, airAmplitude * 624.283f);
                sd->addPoint(sx * 2.6603856f, airAmplitude * 813.0821f);
                sd->addPoint(sx * 3.0f, airAmplitude * 977.6587f);
                sd->addPoint(sx * 3.33f, airAmplitude * 1070.9467f);
                sd->addPoint(sx * 3.6596754f, airAmplitude * 1104.7699f);
                sd->addPoint(sx * 4.0f, airAmplitude * 1131.4308f);
                ApplyingAirFunc = 1;
                AirSplineScalar = 1.0f;
                AirTimeScalar = 1.0f;
                AirCamMaxTime = len;
                HitGroundSinceStartingAirFunc = 0;
            }
        }
    }
    if (ApplyingFullAirFunc != 0) {
        if (4.0f - 1.0f / 60.0f <= FullAirCamTimeInAir) {
            FullAirCamTimeInAir = 4.0f;
        } else {
            FullAirCamTimeInAir = MinOf(FullAirCamTimeInAir + (1.0f / 60.0f), 4.0f);
        }
        float yb = AirSplineScalar * FullAirPositionSpline.evaluate(AirTimeScalar * FullAirCamTimeInAir);
        float ya = AirSplineScalar * FullAirTargetSpline.evaluate(AirTimeScalar * FullAirCamTimeInAir);
        LastFullAirPositionDelta = yb;
        LastFullAirTargetDelta = ya;
    }
    if (ApplyingAirFunc != 0) {
        Approach_1635F8(AirCamTimeInAir, AirCamMaxTime);
        float yd = AirSplineScalar * AirPositionSpline.evaluate(AirTimeScalar * AirCamTimeInAir);
        float yc = AirSplineScalar * AirTargetSpline.evaluate(AirTimeScalar * AirCamTimeInAir);
        LastAirPositionDelta = yd;
        LastAirTargetDelta = yc;
        cLookAtChaseAlgorithm::airSplineActiveFlag = 1;
        // PORT: spline pointers kept in int globals.
        cLookAtChaseAlgorithm::curAirPositionSpline = &AirPositionSpline;
        cLookAtChaseAlgorithm::curAirTargetSpline = &AirTargetSpline;
    } else {
        cLookAtChaseAlgorithm::airSplineActiveFlag = 0;
        cLookAtChaseAlgorithm::curAirPositionSpline = 0;
        cLookAtChaseAlgorithm::curAirTargetSpline = 0;
    }
    if (info.Airborne == 0) {
        if (HitGroundSinceStartingAirFunc == 0) {
            AirExitSmoothness = Lerp_1635F8(0.93f, exitSmoothness, Ramp_1635F8(FullAirCamTimeInAir, 1.2f, 2.2f));
            float landAngle = Target->getLandingAngle();
            float cur = AirExitSmoothness;
            float up = cur + (1.0f - cur) * 0.5f;
            float impactFraction = Ramp_1635F8(landAngle, 1.05f, 1.4f);
            AirExitSmoothness = Lerp_1635F8(AirExitSmoothness, up, impactFraction);
        }
        ApplyingAirFunc = 0;
        HitGroundSinceStartingAirFunc = 1;
        ApplyingFullAirFunc = 0;
    }
    if (HitGroundSinceStartingAirFunc != 0) {
        float smoothness = AirExitSmoothness;
        LastAirTargetDelta *= smoothness;
        LastAirPositionDelta *= smoothness;
        LastFullAirTargetDelta *= smoothness;
        LastFullAirPositionDelta *= smoothness;
    }
    float w;
    if (ApplyingAirFunc != 0) {
        w = MinOf(AirCamTimeInAir / blendTime, 1.0f);
    } else {
        w = 0.0f;
    }
    float scale = Vec4Length(Vec4Sub(*(&CamTargetPos), *(&Position))) *
                  (1.0f / 300.0f);
    float ue = Lerp_1635F8(scale * LastFullAirTargetDelta, scale * LastAirTargetDelta, w);
    float ul = Lerp_1635F8(scale * LastFullAirPositionDelta, scale * LastAirPositionDelta, w);
    Vec4AddInPlaceNoReorder(*(&CamTargetPos), Vec4Scale(t4vect_ZAxis, ue));
    Vec4AddInPlaceNoReorder(*(&Position), Vec4Scale(t4vect_ZAxis, ul));
    verify();
    t4Vector off = Vec4Sub(*(&CamTargetPos), *(&Position));
    Vec4ScaleInPlace(off, MaxOf(dist, 50.0f) / Vec4Length(off));
    *(&Position) = Vec4Sub(*(&CamTargetPos), off);
}
#undef I_1635F8
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateViewCam);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.




// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline t4Vector Cross_41C0(const t4Vector* a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(*a), "m"(b)
        : "memory");
    return r;
#else
    t4Vector r;
    r.x = a->y * b.z - b.y * a->z;
    r.y = a->z * b.x - b.z * a->x;
    r.z = a->x * b.y - b.x * a->y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Pulls the eye back, up and sideways while the rider is on a flex rail.
 *
 * ViewCamLastFactor eases toward 1 while the target's virtual slot 24 (isRidingFlexRail in On Tour's order) is true
 * and toward 0 otherwise, keeping @p ease of the old value. The offset is the unit eye-minus-target direction times
 * factor * b, plus Z * factor * c, plus its horizontal perpendicular (Z x offset) scaled to factor * a; it is added
 * to Position, then cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param setup  the frame's chase setup, which every caller passes (not read)
 * @param side  sideways offset (On Tour side)
 * @param back  backward offset (On Tour back)
 * @param up  upward offset (On Tour up)
 * @param ease  smoothing: the weight kept from last frame (On Tour smoothness)
 */
void cLookAtChaseAlgorithm::updateViewCam(const cChaseSetup& setup, float side, float back, float up, float ease)
{
    int onFlexRail = Target->isRidingFlexRail();
    t4Vector eyeOffset = Vec4Sub(Position, CamTargetPos);
    float wantedFactor = 0.0f;
    if (onFlexRail) {
        wantedFactor = 1.0f;
    }
    float factor = ease * ViewCamLastFactor + (1.0f - ease) * wantedFactor;
    ViewCamLastFactor = factor;
    t4Vector offset = Vec4Scale(Vec4Normalize(eyeOffset), factor * back);
    offset.z += factor * up;
    t4Vector cr = Cross_41C0(&t4vect_ZAxis, offset);
    if (0.0f < Vec4DotClobber(cr, cr)) {
        Vec4ScaleInPlace(cr, factor * side / Vec4LengthClobber(cr));
    }
    t4Vector sum = Vec4Add(offset, cr);
    Vec4AddInPlaceSetReorder(Position, sum);
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateSlowSpeedCam);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (in-place v *= s).
static inline void ScaleEq_1643A8(t4Vector& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Length_1643A8(const t4Vector& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

#define S_1643A8 ((char*)self)
#define I_1643A8 ((char*)info)
/**
 * Blends to a held look direction while the rider is nearly stopped.
 *
 * Slow means speed * 0.036 (km/h) under @p slowSpeed while neither airborne (+0x60) nor handplanting (+0x5C).
 * SlowCamState: 3 (off) goes to 0 (blending in) when slow, recording SlowCamEnterLook = CamTargetPos - Position; 0
 * goes to 2 (held) once SlowCamBlend reaches 1; 0 or 2 go to 1 (blending out) when no longer slow; 1 goes back to 0
 * if slow again, or to 3 at blend 0. SlowCamBlend changes by 1 / (60 * blendInTime) or 1 / (60 * blendOutTime) per
 * frame. While not off, with s = smoothstep(SlowCamBlend), the look vector blends toward SlowCamEnterLook (length the
 * mean of the two), CamTargetPos toward the setup's position (+0x10) and Position = CamTargetPos - look. Ends with
 * cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param info  the frame's chase setup (On Tour const cChaseSetup& setup)
 * @param slowSpeed  the speed threshold in km/h
 * @param blendInTime  seconds to blend in
 * @param blendOutTime  seconds to blend out
 */
void cLookAtChaseAlgorithm::updateSlowSpeedCam(const cChaseSetup& info, float slowSpeed, float blendInTime,
                                               float blendOutTime)
{
    int trig = info.TargetSpeed * 0.036f < slowSpeed && info.Airborne == 0 &&
               info.Handplanting == 0;
    if (SlowCamState == CABS_FullyOut && trig) {
        SlowCamState = CABS_BlendingIn;
        SlowCamBlend = 0.0f;
        *(&SlowCamEnterLook) = Vec4Sub(*(&CamTargetPos), *(&Position));
    } else if (SlowCamState == CABS_FullyIn && !trig) {
        SlowCamState = CABS_BlendingOut;
        SlowCamBlend = 1.0f;
    } else if (SlowCamState == CABS_BlendingIn && !trig) {
        SlowCamState = CABS_BlendingOut;
    } else if (SlowCamState == CABS_BlendingOut && trig) {
        SlowCamState = CABS_BlendingIn;
    }
    if (SlowCamState == CABS_BlendingIn) {
        SlowCamBlend = MinOf(SlowCamBlend + (1.0f / 60.0f) / blendInTime, 1.0f);
        if (SlowCamBlend == 1.0f)
            SlowCamState = CABS_FullyIn;
    } else if (SlowCamState == CABS_BlendingOut) {
        SlowCamBlend = MaxOf(SlowCamBlend - (1.0f / 60.0f) / blendOutTime, 0.0f);
        if (SlowCamBlend == 0.0f)
            SlowCamState = CABS_FullyOut;
    }
    if (SlowCamState != CABS_FullyOut) {
        float fractionIn = SlowCamBlend;
        float fractionSquared = fractionIn * fractionIn;
        float smoothFraction = fractionSquared * 3.0f - (fractionSquared + fractionSquared) * fractionIn;
        if (smoothFraction > 1.0f)
            smoothFraction = 1.0f;
        t4Vector look = Vec4Sub(*(&CamTargetPos), *(&Position));
        t4Vector newLook = Vec4Add(Vec4Scale(look, 1.0f - smoothFraction), Vec4Scale(*(&SlowCamEnterLook),
                smoothFraction));
        float lookLen = Length_1643A8(look);
        float newLookLen = Length_1643A8(newLook);
        ScaleEq_1643A8(newLook, (lookLen * 0.5f + newLookLen * 0.5f) / newLookLen);
        *(&CamTargetPos) =
            Vec4Add(Vec4Scale(*(&CamTargetPos), 1.0f - smoothFraction), Vec4Scale(info.TPos, smoothFraction));
        *(&Position) = Vec4Sub(*(&CamTargetPos), newLook);
    }
    verify();
}
#undef S_1643A8
#undef I_1643A8
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateRailCam);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// Global vectors and a matrix in .bss that the camera code reads (set up elsewhere at startup).



static inline t4Vector cmLerp_1646A0(const t4Vector& a, const t4Vector& b, float t)
{
    t4Vector r = Vec4Add(Vec4Scale(a, t), Vec4Scale(b, 1.0f - t));
    return r;
}

// Sets the velocity and moves the position by it.
static inline void cmStep_1646A0(t4Vector& pos, t4Vector& vel, t4Vector v)
{
    vel = v;
    Vec4AddInPlaceSetReorder(pos, v);
}


/**
 * Moves the eye in line behind the rider while rail-sliding.
 *
 * When the setup's TargetSpeed is positive the wanted eye is CamTargetPos minus its TVel scaled to the current eye
 * distance, raised by Z * @p rise; otherwise the current eye. The correction toward it counts only while the setup
 * is RailSliding and is zero otherwise; LastRailMove = b * LastRailMove + (1 - b) * correction is stored and
 * added to Position, then cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param src  the frame's chase setup (On Tour const cChaseSetup& setup)
 * @param rise  rise of the eye above the rail line (On Tour rise)
 * @param smoothness  smoothing: the weight kept from last frame (On Tour smoothness)
 */
void cLookAtChaseAlgorithm::updateRailCam(const cChaseSetup& src, float rise, float smoothness)
{
    t4Vector wantedEye;
    if (0.0f < src.TargetSpeed) {
        float eyeDist = Vec4LengthByValue(Vec4Sub(CamTargetPos, Position));
        float velocityLen = Vec4LengthByValue(src.TVel);
        float scale = eyeDist / velocityLen;
        t4Vector sv = src.TVel;
        Vec4ScaleInPlaceVolatile(sv, scale);
        Vec4SubInPlaceByValue(sv, Vec4ScaleOffsettable(&t4vect_ZAxis, rise));
        wantedEye = Vec4Sub(CamTargetPos, sv);
    } else {
        wantedEye = Position;
    }
    t4Vector correction = Vec4Sub(wantedEye, Position);
    const t4Vector* pe = src.RailSliding ? &correction : &t4vect_Zero;
    t4Vector appliedCorrection = *pe;
    cmStep_1646A0(Position, LastRailMove,
                  cmLerp_1646A0(LastRailMove, appliedCorrection, smoothness));
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", doRenderHalfPipeAngleGraph);
#ifdef SKIP_ASM
/**
 * Returns 0; nothing in the code or data refers to it.
 *
 * An unreferenced stub between cLookAtChaseAlgorithm_updateRailCam and getHalfPipeAngleCSI.
 *
 * @return 0
 */
extern "C" int doRenderHalfPipeAngleGraph(void) {
    return 0;
}
#endif
//100%
INCLUDE_ASM("camera/race/racealgorithms", getHalfPipeAngleCSI);
#ifdef SKIP_ASM
/**
 * Returns cLookAtChaseAlgorithm::curHalfPipeAngleSpline: the HalfPipeAngleSpline that
 * cLookAtChaseAlgorithm_updateHalfPipeCam last evaluated.
 *
 * @return the spline's address (0 until one is evaluated; never cleared afterwards,
 * cLookAtChaseAlgorithm::halfPipeSplineActiveFlag is the activity flag)
 */
extern "C" cCubicSplineInterpolant* getHalfPipeAngleCSI(void) {
    return cLookAtChaseAlgorithm::curHalfPipeAngleSpline;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateHalfPipeCam);
#ifdef SKIP_ASM
struct sVec_164878 {
    float x, y, z, w;
    sVec_164878() {}
    sVec_164878(float ax, float ay, float az, float aw) : x(ax), y(ay), z(az), w(aw) {}
} __attribute__((aligned(16)));

extern sVec_164878 t4vect_ZAxis_v164878 __asm__("t4vect_ZAxis");
// cCubicSplineInterpolant::initAsClamped(n, start, end) under its C name (its g++ 2.95 symbol says
// (void*, float, float)).

// PORT: PS2-only VU0 inline asm (a - b).
static inline sVec_164878 Sub_164878(const sVec_164878& a, const sVec_164878& b)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec_164878 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a + b).
static inline sVec_164878 Add_164878(const sVec_164878& a, const sVec_164878& b)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec_164878 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place v += b).
static inline void AddEq_164878(sVec_164878& v, const sVec_164878& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v)
        : "m"(b)
        : "memory");
#else
    v.x += b.x;
    v.y += b.y;
    v.z += b.z;
    v.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place v -= b).
static inline void SubEq_164878(sVec_164878& v, const sVec_164878& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %0\n"
        "lqc2      $vf4, %1\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v)
        : "m"(b)
        : "memory");
#else
    v.x -= b.x;
    v.y -= b.y;
    v.z -= b.z;
    v.w -= b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline sVec_164878 Scale_164878(const sVec_164878& v, float s)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sVec_164878 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place v *= s).
static inline void ScaleEq_164878(sVec_164878& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "lqc2      $vf4, %0\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    v.x *= s;
    v.y *= s;
    v.z *= s;
    v.w *= s;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place v /= s).
static inline void DivEq_164878(sVec_164878& v, float s)
{
#if EE_INLINE_ASM
    int t;
    __asm__(
        "mfc1      %1, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %0\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf4, Q\n"
        "sqc2      $vf5, %0\n"
        : "+m"(v), "=&r"(t)
        : "f"(s)
        : "memory");
#else
    float inv = 1.0f / s;
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
    v.w *= inv;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (dot product).
static inline float Dot_164878(const sVec_164878& a, const sVec_164878& b)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "lqc2      $vf5, %3\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf5\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "qmfc2.ni  %1, $vf4\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(a), "m"(b));
    return r;
#else
    float r;
    r = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Length_164878(const sVec_164878& v)
{
#if EE_INLINE_ASM
    float r;
    int t;
    __asm__(
        "lqc2      $vf3, %2\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vsqrt     Q, $vf4x\n"
        "vwaitq\n"
        "cfc2.ni   %1, $vi22\n"
        "mtc1      %1, %0\n"
        : "=f"(r), "=&r"(t)
        : "m"(v));
    return r;
#else
    float r;
    r = __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sVec_164878 Cross_164878(const sVec_164878& a, const sVec_164878& b)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec_164878 r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (rotate v by quaternion q).
static inline sVec_164878 Rot_164878(const sVec_164878& q, const sVec_164878& v)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    sVec_164878 r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline void Normalize_164878(sVec_164878& v)
{
    DivEq_164878(v, Length_164878(v));
}

// The part of v along n.
static inline sVec_164878 Project_164878(const sVec_164878& v, const sVec_164878& n)
{
    return Scale_164878(n, Dot_164878(v, n) / Dot_164878(n, n));
}

struct sQuat_164878 {
    float x, y, z, w;
    sQuat_164878() {}
    sQuat_164878(float ax, float ay, float az, float aw)
    {
        w = aw;
        x = ax;
        y = ay;
        z = az;
    }
} __attribute__((aligned(16)));

static inline sQuat_164878 Quat_164878(float x, float y, float z, float w)
{
    sQuat_164878 r(x, y, z, w);
    return r;
}

// PORT: PS2-only VU0 inline asm (rotate v by quaternion q).
static inline sVec_164878 RotQ_164878(const sQuat_164878& q, const sVec_164878& v)
{
#if EE_INLINE_ASM
    sVec_164878 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    sVec_164878 r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// 3t^2 - 2t^3, capped at 1.
static inline float Smooth_164878(float t)
{
    float t2 = t * t;
    float s = t2 * 3.0f - (t2 + t2) * t;
    if (s > 1.0f) {
        s = 1.0f;
    }
    return s;
}

#define MAX_164878(a, b) ((b) <= (a) ? (a) : (b))


// A t4Vector member seen as the unit's VU0 vector type (the same 16 bytes).
#define V_164878(member) (*(sVec_164878*)&(member))
/**
 * Swings the eye around the rider through a half-pipe air (DoingHalfPipeCam) and blends it back afterwards.
 *
 * Set-up, once the target's air predictor is done (slot 19; HalfPipeInitWait counts the wait): HalfPipeInboundLook =
 * CamTargetPos - Position; HalfPipeTimeToLand = max(total air time (slot 12) - wait, 2.3); HalfPipeBlendOutTimeLeft =
 * @p blendOut; HalfPipeExitLook mirrors the inbound look about the half-pipe normal (slot 16) with z negated, bent 20
 * % toward the wall's side vector and kept at the inbound length (pushed 200 sideways and 100 down when it would pass
 * close to the normal); HalfPipeFullOut is its component along the normal; HalfPipeRotator and HalfPipeRotatorAngle
 * are the axis (inbound x exit) and the angle term (pi/2 - func_0031C128 (acosf) of their normalised dot); the 9-key
 * ease curve goes into HalfPipeAngleSpline. Then HalfPipeCamInitialized is set.
 *
 * During the swing the spline value at HalfPipeTimeInAir / HalfPipeTimeToLand rotates the inbound look about the axis
 * (HalfPipeNewLook) and scales FullOut (HalfPipeOut); cLookAtChaseAlgorithm::halfPipeSplineActiveFlag and
 * cLookAtChaseAlgorithm::curHalfPipeAngleSpline publish the spline. CamTargetPos
 * eases toward the setup's position over the first 30 % and Position = CamTargetPos - NewLook + Out. After the swing,
 * while HalfPipeBlendOutTimeLeft lasts, both points blend back toward the chase pose, saving
 * HalfPipeBlendOutLastLook, HalfPipeBlendOutLastTargetDelta and the cross-blend times, which a following half-pipe
 * swing blends out of. Finally the eye is kept at least 60 % of its starting distance from the target, then
 * cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param info  the frame's chase setup (On Tour const cChaseSetup& setup)
 * @param blendOut  seconds to blend back after the swing (On Tour blendOutTime)
 */
// Air swing for drops: swings the eye around the rider while airborne (spline +0x334), then blends back.
void cLookAtChaseAlgorithm::updateHalfPipeCam(const cChaseSetup& info, float blendOut)
{
    cLookAtChaseAlgorithm::halfPipeSplineActiveFlag = 0;
    sVec_164878 off0 = Sub_164878(V_164878(CamTargetPos), V_164878(Position));
    sVec_164878 eye0 = V_164878(Position);
    if (DoingHalfPipeCam != 0) {
        if (HalfPipeCamInitialized == 0) {
            HalfPipeInitWait += 1.0f / 60.0f;
            if (Target->isAirPredictorDone()) {
                V_164878(HalfPipeInboundLook) = Sub_164878(V_164878(CamTargetPos), V_164878(Position));
                float dist = Length_164878(V_164878(HalfPipeInboundLook));
                float* dur = &HalfPipeTimeToLand;
                *dur = MAX_164878(Target->getTotalAirTime() - HalfPipeInitWait, 2.3f);
                HalfPipeBlendOutTimeLeft = blendOut;
                HalfPipeTimeInAir = 0.0f;
                const sVec_164878& up = (const sVec_164878&)Target->getHalfPipeNormal();
                sVec_164878 side = Cross_164878(t4vect_ZAxis_v164878, up);
                Normalize_164878(side);
                if (Dot_164878(side, *(sVec_164878*)&info.TVel) < 0.0f) {
                    ScaleEq_164878(side, -1.0f);
                }
                ScaleEq_164878(side, dist / Length_164878(side));
                V_164878(HalfPipeExitLook) = Sub_164878(V_164878(HalfPipeInboundLook),
                                                        Scale_164878(Project_164878(V_164878(HalfPipeInboundLook), up),
                                                                     2.0f));
                V_164878(HalfPipeExitLook).z = -V_164878(HalfPipeExitLook).z;
                if (Dot_164878(V_164878(HalfPipeExitLook), V_164878(HalfPipeExitLook)) <= 0.0f) {
                    V_164878(HalfPipeExitLook) = side;
                }
                ScaleEq_164878(V_164878(HalfPipeExitLook), 0.8f);
                AddEq_164878(V_164878(HalfPipeExitLook), Scale_164878(side, 0.2f));
                ScaleEq_164878(V_164878(HalfPipeExitLook), dist / Length_164878(V_164878(HalfPipeExitLook)));
                V_164878(HalfPipeFullOut) = Project_164878(V_164878(HalfPipeExitLook), up);
                sVec_164878 lat = Sub_164878(V_164878(HalfPipeExitLook), V_164878(HalfPipeFullOut));
                if (Dot_164878(lat, lat) < 40000.0f) {
                    lat.z = 0.0f;
                    float length = Length_164878(lat);
                    if (1.0f < length) {
                        ScaleEq_164878(lat, 200.0f / length);
                        AddEq_164878(V_164878(HalfPipeExitLook), lat);
                        SubEq_164878(V_164878(HalfPipeExitLook), Scale_164878(t4vect_ZAxis_v164878, 100.0f));
                    }
                }
                V_164878(HalfPipeRotator) = Cross_164878(V_164878(HalfPipeInboundLook), V_164878(HalfPipeExitLook));
                Normalize_164878(V_164878(HalfPipeRotator));
                float ang;
                float len = Dot_164878(V_164878(HalfPipeInboundLook), V_164878(HalfPipeInboundLook)) *
                            Dot_164878(V_164878(HalfPipeExitLook), V_164878(HalfPipeExitLook));
                len = SqrtF(len);
                if (len < 0.001f) {
                    ang = 0.0f;
                } else {
                    float cosAngle = Dot_164878(V_164878(HalfPipeInboundLook), V_164878(HalfPipeExitLook)) / len;
                    if (-1.0f <= cosAngle) {
                        cosAngle = MinOf(cosAngle, 1.0f);
                    } else {
                        cosAngle = -1.0f;
                    }
                    ang = 1.5707964f - func_0031C128(cosAngle);
                }
                HalfPipeRotatorAngle = ang;
                cCubicSplineInterpolant* spl = &HalfPipeAngleSpline;
                spl->initAsClamped(9, 0.0f, 0.0f);
                spl->addPoint(0.0f, 0.0f);
                spl->addPoint(0.125f, 0.06397259f);
                spl->addPoint(0.25f, 0.3078525f);
                spl->addPoint(0.375f, 0.5528385f);
                spl->addPoint(0.5f, 0.6577425f);
                spl->addPoint(0.625f, 0.7288736f);
                spl->addPoint(0.75f, 0.82708687f);
                spl->addPoint(0.875f, 0.94143844f);
                spl->addPoint(1.0f, 1.0f);
                HalfPipeCamInitialized = 1;
            }
        }
        if (HalfPipeCamInitialized != 0) {
            HalfPipeTimeInAir += 1.0f / 60.0f;
            if (HalfPipeTimeInAir < HalfPipeTimeToLand) {
                float timeFraction = HalfPipeTimeInAir / HalfPipeTimeToLand;
                cLookAtChaseAlgorithm::halfPipeSplineActiveFlag = 1;
                cLookAtChaseAlgorithm::curHalfPipeAngleSpline = &HalfPipeAngleSpline;
                float fraction = HalfPipeAngleSpline.evaluate(timeFraction);
                float sn, cs;
                fSinCos(&sn, &cs, fraction * HalfPipeRotatorAngle * 0.5f);
                sQuat_164878 rotation = Quat_164878(sn * V_164878(HalfPipeRotator).x, sn * V_164878(HalfPipeRotator).y,
                                                    sn * V_164878(HalfPipeRotator).z, cs);
                V_164878(HalfPipeNewLook) = RotQ_164878(rotation, V_164878(HalfPipeInboundLook));
                V_164878(HalfPipeOut) = Scale_164878(V_164878(HalfPipeFullOut), fraction);
            }
            float k = MaxOf(MinOf(HalfPipeTimeInAir / (HalfPipeTimeToLand * 0.3f), 1.0f), 0.0f);
            k = Smooth_164878(k);
            V_164878(CamTargetPos) = Add_164878(Scale_164878(V_164878(CamTargetPos), 1.0f - k),
                                                Scale_164878(*(sVec_164878*)&info.TPos, k));
            V_164878(Position) = Add_164878(Sub_164878(V_164878(CamTargetPos), V_164878(HalfPipeNewLook)),
                                            V_164878(HalfPipeOut));
        }
    } else if (0.0f < HalfPipeBlendOutTimeLeft) {
        float bt = MaxOf(HalfPipeBlendOutTimeLeft - (1.0f / 60.0f), 0.0f);
        float fraction = bt / blendOut;
        HalfPipeBlendOutTimeLeft = bt;
        fraction = Smooth_164878(fraction);
        sVec_164878 eye = V_164878(CamTargetPos);
        V_164878(CamTargetPos) = Add_164878(Scale_164878(V_164878(CamTargetPos), 1.0f - fraction),
                                            Scale_164878(*(sVec_164878*)&info.TPos, fraction));
        V_164878(Position) = Add_164878(Scale_164878(V_164878(Position), 1.0f - fraction),
                                    Scale_164878(Add_164878(Sub_164878(*(sVec_164878*)&info.TPos,
                                                                       V_164878(HalfPipeNewLook)),
                                                            V_164878(HalfPipeOut)),
                                                 fraction));
        V_164878(HalfPipeBlendOutLastLook) = Sub_164878(V_164878(CamTargetPos), V_164878(Position));
        V_164878(HalfPipeBlendOutLastTargetDelta) = Sub_164878(V_164878(CamTargetPos), eye);
        HalfPipeCrossBlendFullTime = HalfPipeCrossBlendTime = HalfPipeBlendOutTimeLeft;
    }
    if (DoingHalfPipeCam != 0 && 0.0f < HalfPipeCrossBlendTime && 0.0f < HalfPipeCrossBlendFullTime) {
        float bt = MaxOf(HalfPipeCrossBlendTime - (1.0f / 60.0f), 0.0f);
        float fraction = bt / HalfPipeCrossBlendFullTime;
        HalfPipeCrossBlendTime = bt;
        fraction = Smooth_164878(fraction);
        sVec_164878 look = Sub_164878(V_164878(CamTargetPos), V_164878(Position));
        sVec_164878 dd = Add_164878(Scale_164878(V_164878(HalfPipeBlendOutLastLook), fraction),
                                    Scale_164878(look, 1.0f - fraction));
        AddEq_164878(V_164878(CamTargetPos), Scale_164878(V_164878(HalfPipeBlendOutLastTargetDelta), fraction));
        V_164878(Position) = Sub_164878(V_164878(CamTargetPos), dd);
    }
    sVec_164878 cur = Sub_164878(V_164878(CamTargetPos), V_164878(Position));
    float lmin = Length_164878(off0) * 0.6f;
    float length = Length_164878(cur);
    if (length < lmin) {
        if (1.0f < length) {
            ScaleEq_164878(cur, lmin / length);
            V_164878(Position) = Sub_164878(V_164878(CamTargetPos), cur);
        } else {
            V_164878(Position) = eye0;
        }
    }
    verify();
}
#undef V_164878
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateRotation);
#ifdef SKIP_ASM
// A t4Vector with EA's constructors (ours has none).
struct t4VectorRot : t4Vector {
    t4VectorRot() {}
    t4VectorRot(const t4Vector& v) : t4Vector(v) {}
    t4VectorRot(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};


// PORT: PS2-only VU0 inline asm (a - b).
static inline t4VectorRot Sub_165540(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorRot r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorRot r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (rotate v by quaternion q).
static inline t4VectorRot Rot_165540(const t4Vector& q, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorRot r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vsub.w    $vf8, $vf8, $vf8\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vopmula.xyz ACC, $vf4, $vf6\n"
        "vopmsub.xyz $vf7, $vf6, $vf4\n"
        "vmulaw.xyz ACC, $vf5, $vf0w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf6, $vf4w\n"
        "vmaddaw.xyz ACC, $vf7, $vf0w\n"
        "vmaddw.xyz $vf8, $vf7, $vf0w\n"
        "sqc2      $vf8, %0\n"
        : "=m"(r)
        : "m"(q), "m"(v)
        : "memory");
    return r;
#else
    t4VectorRot r;
    float diff = q.y * v.z - v.y * q.z;
    float prod = diff * q.w;
    float diff1 = q.x * v.y - v.x * q.y;
    float diff2 = q.z * v.x - v.z * q.x;
    float diff3 = q.y * diff1 - diff2 * q.z;
    float prod1 = diff2 * q.w;
    float diff4 = q.z * diff - diff1 * q.x;
    float prod2 = diff1 * q.w;
    float diff5 = q.x * diff2 - diff * q.y;
    r.x = v.x + prod + prod + diff3 + diff3;
    r.y = v.y + prod1 + prod1 + diff4 + diff4;
    r.z = v.z + prod2 + prod2 + diff5 + diff5;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline t4VectorRot AxisAngle_165540(const t4Vector& axis, float ang)
{
    float s, c;
    fSinCos(&s, &c, ang * 0.5f);
    t4VectorRot r(s * axis.x, s * axis.y, s * axis.z, c);
    return r;
}

/**
 * Turns the eye around the look-at point to a fixed world heading, keeping its horizontal distance and its height.
 *
 * With off = CamTargetPos - Position, if its horizontal length is positive the X axis scaled to that length, with
 * off's z, is rotated by @p ang about Z (axis-angle quaternion) and Position = CamTargetPos - that. Ends with
 * cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param ang  the heading in radians (cDirectionChaseAlgorithm passes its Angle; On Tour angle)
 */
void cLookAtChaseAlgorithm::updateRotation(float ang)
{
    t4VectorRot off = Sub_165540(CamTargetPos, Position);
    t4VectorRot dir = t4vect_XAxis;
    float z = off.z;
    off.z = 0.0f;
    float len = Vec4Length(off);
    if (off.z < len)
    {
        Vec4ScaleInPlace(dir, len);
        dir.z = z;
        t4VectorRot rotator = AxisAngle_165540(t4vect_ZAxis, ang);
        t4VectorRot rd = Rot_165540(rotator, dir);
        t4VectorRot newPos = Sub_165540(CamTargetPos, rd);
        Position = newPos;
    }
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupCameraShake);
#ifdef SKIP_ASM
// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_1656B0()
{
    union {
        int i;
        float f;
    } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float RandRange_1656B0(float lo, float hi)
{
    return lo + (hi - lo) * randf_1656B0();
}

/**
 * Starts a camera shake: seeds each axis's first period and target offset for the primary and secondary shakes.
 *
 * Primary: periods base + spread * random, targets random within +-spatialVariance (z within +-1.6 times that); last
 * targets and counters cleared. Secondary: the same at half the period, spread and amplitude. Also clears
 * ShakingLastFrame and ShakeBlendOutTime.
 *
 * @param base  the minimum seconds between targets (On Tour minTimeStep)
 * @param spread  the random extra seconds (On Tour timeVariance)
 * @param spatialVariance  the largest x/y offset (On Tour spatialVariance)
 */
void cLookAtChaseAlgorithm::setupCameraShake(float base, float spread, float spatialVariance)
{
    ShakeNextXTime = base + spread * randf_1656B0();
    ShakeNextYTime = base + spread * randf_1656B0();
    ShakeNextZTime = base + spread * randf_1656B0();
    float rz = spatialVariance * 1.6f;
    ShakeXTarget = RandRange_1656B0(-spatialVariance, spatialVariance);
    ShakeYTarget = RandRange_1656B0(-spatialVariance, spatialVariance);
    ShakeZTarget = RandRange_1656B0(-rz, rz);
    ShakeLastXTarget = 0.0f;
    ShakeLastYTarget = 0.0f;
    ShakeLastZTarget = 0.0f;
    ShakeXCounter = 0.0f;
    ShakeYCounter = 0.0f;
    ShakeZCounter = 0.0f;
    base *= 0.5f;
    spread *= 0.5f;
    spatialVariance *= 0.5f;
    rz *= 0.5f;
    SecondaryShakeNextXTime = base + spread * randf_1656B0();
    SecondaryShakeNextYTime = base + spread * randf_1656B0();
    SecondaryShakeNextZTime = base + spread * randf_1656B0();
    SecondaryShakeXTarget = RandRange_1656B0(-spatialVariance, spatialVariance);
    SecondaryShakeYTarget = RandRange_1656B0(-spatialVariance, spatialVariance);
    SecondaryShakeZTarget = RandRange_1656B0(-rz, rz);
    SecondaryShakeLastXTarget = 0.0f;
    SecondaryShakeLastYTarget = 0.0f;
    SecondaryShakeLastZTarget = 0.0f;
    SecondaryShakeXCounter = 0.0f;
    SecondaryShakeYCounter = 0.0f;
    SecondaryShakeZCounter = 0.0f;
    ShakingLastFrame = 0;
    ShakeBlendOutTime = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateCameraShake);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// 16-byte vector with inline constructors (a non-POD sibling of t4Vector, as in ai/ai); stores x, y, z, w.
struct sVec4 : t4Vector
{
    sVec4() {}
    sVec4(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));


// Uniform float in [0, 1) built from the random mantissa bits.
static inline float randf_165938()
{
    union {
        int i;
        float f;
    } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float RandRange_165938(float lo, float hi)
{
    return lo + (hi - lo) * randf_165938();
}

// Smooth (3t^2 - 2t^3) ramp: 0 below lo, 1 above hi, in between eased on t = x / hi
// (the callers always start the ramp at lo = 0).
static inline float SmoothStep_165938(float lo, float hi, float x)
{
    if (x >= lo) {
        if (x <= hi) {
            float t = x / hi;
            float sq = t * t;
            float e = 3.0f * sq - 2.0f * t * sq;
            if (e > 1.0f) {
                e = 1.0f;
            }
            return e;
        }
        return 1.0f;
    }
    return 0.0f;
}

static inline float Lerp_165938(const float& a, const float& b, float k)
{
    return k * b + (1.0f - k) * a;
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline sVec4 Sub_165938(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sVec4 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sVec4 Scale_165938(const sVec4& v, float s)
{
#if EE_INLINE_ASM
    sVec4 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sVec4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Shakes the look-at point while @p flag is set and for a 2 s fade after it clears.
 *
 * Each active frame the three primary counters advance by 1/60; an axis whose counter passes its period picks a new
 * period and target, keeping the old target as the last one. The secondary set is re-rolled the same way at half
 * scale, but its counters are never advanced here, so after setupCameraShake it never re-rolls and adds nothing (its
 * last targets stay 0). Each axis eases from its last to its new target by a smoothstep of counter / period. The sum
 * is added to CamTargetPos scaled by the fade (ShakeBlendOutTime / 2, else 1) times 15, or a tenth of the eye
 * distance when @p sel is set and the eye is within 150.
 *
 * @param flag  nonzero to shake this frame (On Tour doShake)
 * @param sel  nonzero to scale the shake with a close eye's distance (On Tour dependsOnDistance)
 * @param base  the minimum seconds between targets (On Tour minTimeStep)
 * @param spread  the random extra seconds (On Tour timeVariance)
 * @param spatialVariance  the largest x/y offset (On Tour spatialVariance)
 */
// Camera shake update: re-rolls each axis's target when its timer runs out, eases between the
// previous and new targets and adds the result (scaled by the fade-out and distance) to the position.
void cLookAtChaseAlgorithm::updateCameraShake(int flag, int sel, float base, float spread, float spatialVariance)
{
    if (flag) {
        ShakeBlendOutTime = 0.0f;
    } else if (ShakingLastFrame) {
        ShakeBlendOutTime = 2.0f;
    }
    ShakingLastFrame = flag;
    if (ShakeBlendOutTime > 0.0f) {
        ShakeBlendOutTime = MaxOf(ShakeBlendOutTime - (1.0f / 60.0f), 0.0f);
    }
    float scale;
    if (ShakeBlendOutTime > 0.0f) {
        scale = ShakeBlendOutTime * 0.5f;
    } else {
        scale = 1.0f;
    }
    if (!flag && !(ShakeBlendOutTime > 0.0f)) {
        return;
    }
    ShakeXCounter += 1.0f / 60.0f;
    ShakeYCounter += 1.0f / 60.0f;
    ShakeZCounter += 1.0f / 60.0f;
    if (ShakeXCounter > ShakeNextXTime) {
        ShakeNextXTime = base + spread * randf_165938();
        ShakeLastXTarget = ShakeXTarget;
        ShakeXTarget = RandRange_165938(-spatialVariance, spatialVariance);
        ShakeXCounter -= ShakeNextXTime;
    }
    if (ShakeYCounter > ShakeNextYTime) {
        ShakeNextYTime = base + spread * randf_165938();
        ShakeLastYTarget = ShakeYTarget;
        ShakeYTarget = RandRange_165938(-spatialVariance, spatialVariance);
        ShakeYCounter -= ShakeNextYTime;
    }
    float rz = spatialVariance * 1.6f;
    if (ShakeZCounter > ShakeNextZTime) {
        ShakeNextZTime = base + spread * randf_165938();
        ShakeLastZTarget = ShakeZTarget;
        ShakeZTarget = RandRange_165938(-rz, rz);
        ShakeZCounter -= ShakeNextZTime;
    }
    rz *= 0.5f;
    float base2 = base * 0.5f;
    float spread2 = spread * 0.5f;
    float secondaryVariance = spatialVariance * 0.5f;
    if (SecondaryShakeXCounter > SecondaryShakeNextXTime) {
        SecondaryShakeNextXTime = base2 + spread2 * randf_165938();
        SecondaryShakeLastXTarget = SecondaryShakeXTarget;
        SecondaryShakeXTarget = RandRange_165938(-secondaryVariance, secondaryVariance);
        SecondaryShakeXCounter -= SecondaryShakeNextXTime;
    }
    if (SecondaryShakeYCounter > SecondaryShakeNextYTime) {
        SecondaryShakeNextYTime = base2 + spread2 * randf_165938();
        SecondaryShakeLastYTarget = SecondaryShakeYTarget;
        SecondaryShakeYTarget = RandRange_165938(-secondaryVariance, secondaryVariance);
        SecondaryShakeYCounter -= SecondaryShakeNextYTime;
    }
    if (SecondaryShakeZCounter > SecondaryShakeNextZTime) {
        SecondaryShakeNextZTime = base2 + spread2 * randf_165938();
        SecondaryShakeLastZTarget = SecondaryShakeZTarget;
        SecondaryShakeZTarget = RandRange_165938(-rz, rz);
        SecondaryShakeZCounter -= SecondaryShakeNextZTime;
    }
    float xFraction = SmoothStep_165938(0.0f, ShakeNextXTime, ShakeXCounter);
    float yFraction = SmoothStep_165938(0.0f, ShakeNextYTime, ShakeYCounter);
    float zFraction = SmoothStep_165938(0.0f, ShakeNextZTime, ShakeZCounter);
    float xSecondaryFraction = SmoothStep_165938(0.0f, SecondaryShakeNextXTime, SecondaryShakeXCounter);
    float ySecondaryFraction = SmoothStep_165938(0.0f, SecondaryShakeNextYTime, SecondaryShakeYCounter);
    float zSecondaryFraction = SmoothStep_165938(0.0f, SecondaryShakeNextZTime, SecondaryShakeZCounter);
    float x = Lerp_165938(ShakeLastXTarget, ShakeXTarget, xFraction);
    float y = Lerp_165938(ShakeLastYTarget, ShakeYTarget, yFraction);
    float z = Lerp_165938(ShakeLastZTarget, ShakeZTarget, zFraction);
    x += Lerp_165938(SecondaryShakeLastXTarget, SecondaryShakeXTarget, xSecondaryFraction);
    y += Lerp_165938(SecondaryShakeLastYTarget, SecondaryShakeYTarget, ySecondaryFraction);
    z += Lerp_165938(SecondaryShakeLastZTarget, SecondaryShakeZTarget, zSecondaryFraction);
    float amp;
    if (sel && Vec4Length(Sub_165938(CamTargetPos, Position)) <= 150.0f) {
        amp = Vec4Length(Sub_165938(CamTargetPos, Position)) * 0.1f;
    } else {
        amp = 15.0f;
    }
    Vec4AddInPlaceSplitRef(CamTargetPos, Scale_165938(sVec4(x, y, z, 0.0f), scale * amp));
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_doRaceCamFinalPhase);
#ifdef SKIP_ASM
extern "C" void cLookAtChaseAlgorithm_updatePitchBlending(cLookAtChaseAlgorithm* self, float x, float y, float z, float w);

/**
 * Finishes a race camera frame: pitch, optional pitch blending and the final pose.
 *
 * Gets the final-phase data from the algorithm (virtual slot 7, getRaceCamFinalPhaseData), recomputes pitch and
 * heading (cLookAtChaseAlgorithm_calcPitchHeading, calcPitchHeading(false)), runs updatePitchBlending with the data's four values when its
 * DoPitchBlending flag is set, then updateDebugCam and calcPose (cLookAtChaseAlgorithm_calcPose). On Tour's takes a bool
 * ignoreCollisions; this one takes none.
 */
void cLookAtChaseAlgorithm::doRaceCamFinalPhase(bool)
{
    cRaceCamFinalPhaseData finalPhaseData;
    getRaceCamFinalPhaseData(&finalPhaseData);
    cLookAtChaseAlgorithm_calcPitchHeading(this, 0);
    if (finalPhaseData.DoPitchBlending != 0)
        updatePitchBlending(finalPhaseData.PitchBlendingMaxAngleUp, finalPhaseData.PitchBlendingMaxAngleDown,
                finalPhaseData.PitchBlendingSmoothnessUp, finalPhaseData.PitchBlendingSmoothnessDown);
    updateDebugCam();
    calcPose();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updatePitchBlending);
#ifdef SKIP_ASM
static inline float Clamp_1662A0(float v, float lo, float hi)
{
    if (v >= lo)
        return MinOf(v, hi);
    return lo;
}

static inline float Angle_1662A0(const t4Vector& a, const t4Vector& b)
{
    float l = SqrtF(Vec4Dot(a, a) * Vec4Dot(b, b));
    if (l < 0.001f)
        return 0.0f;
    return 1.5707964f - func_0031C128(Clamp_1662A0(Vec4Dot(a, b) / l, -1.0f, 1.0f));
}

#define S_1662A0 ((char*)self)
/**
 * Smooths pitch changes and caps how far the look line may move in a frame, then re-aims the look-at point.
 *
 * When Pitch has risen above LastPitch it uses smoothing @p w and limit @p y, else @p z and @p x. Pitch = k *
 * LastPitch + (1 - k) * Pitch; if the angle between the eye's look (CamTargetPos - Position) and the new
 * pitch/heading look vector (cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading) exceeds the limit (degrees), k is divided by angle / limit and the blend
 * redone from the original pitch. LastPitch takes the result. CamTargetPos becomes the rider position (target slot 1)
 * projected onto the new look line through Position, then cLookAtChaseAlgorithm_verify (the eye sanity check).
 *
 * @param x  the angle limit in degrees while pitch falls (On Tour maxAngleUp)
 * @param y  the angle limit while pitch rises (On Tour maxAngleDown)
 * @param z  the smoothing while pitch falls (On Tour smoothnessUp)
 * @param w  the smoothing while pitch rises (On Tour smoothnessDown)
 */
void cLookAtChaseAlgorithm::updatePitchBlending(float x, float y, float z, float w)
{
    float k, ang;
    int up = LastPitch < Pitch;
    if (up) {
        k = w;
        ang = y;
    } else {
        k = z;
        ang = x;
    }
    float old = Pitch;
    Pitch = k * LastPitch + (1.0f - k) * old;
    t4Vector toTarget = Vec4Sub(*(&CamTargetPos), *(&Position));
    t4Vector look;
    calcLookVectorFromPitchAndHeading(&look);
    float bearing = Angle_1662A0(toTarget, look);
    float lim = deg2rad(ang);
    float historyFactor;
    if (lim < bearing)
        historyFactor = k / (bearing / lim);
    else
        historyFactor = k;
    LastPitch = Pitch = historyFactor * LastPitch + (1.0f - historyFactor) * old;
    t4Vector newLook;
    calcLookVectorFromPitchAndHeading(&newLook);
    t4Vector off = Vec4Sub(Target->getPosition(), *(&Position));
    float alongLook = Vec4Dot(off, newLook) / Vec4Dot(newLook, newLook);
    t4Vector sc = Vec4Scale(newLook, alongLook);
    *(&CamTargetPos) = Vec4Add(*(&Position), sc);
    verify();
}
#undef S_1662A0
#endif


//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_updateDebugCam__FPv);
#ifdef SKIP_ASM
/**
 * On Tour's updateDebugCam, reduced to the eye sanity check: calls cLookAtChaseAlgorithm_verify.
 */
void cLookAtChaseAlgorithm::updateDebugCam()
{
    verify();
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_setupInitialCamDir);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.




/**
 * Seeds LastCamDir for a snap: the target's front (slot 4) times @p backDist, minus Z times @p height, normalised.
 *
 * @param backDist  the horizontal part of the starting look direction
 * @param height  the downward part of the starting look direction
 */
void cLookAtChaseAlgorithm::setupInitialCamDir(float backDist, float height)
{
    t4Vector& camDir = LastCamDir;
    camDir = Vec4ScaleOffsettable(Target->getFront(), backDist);
    Vec4SubOut(camDir, camDir, Vec4ScaleOffsettable(t4vect_ZAxis, height));
    Vec4DivInPlace(camDir, Vec4Length(camDir));
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_calcPitchHeading);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"





static inline float Angle_166640(const t4Vector& a, const t4Vector& b)
{
    float l = SqrtF(Vec4Dot(a, a) * Vec4Dot(b, b));
    if (l < 0.001f)
        return 0.0f;
    float c = Vec4Dot(a, b) / l;
    c = (c >= -1.0f) ? MinOf(c, 1.0f) : -1.0f;
    return 1.5707964f - func_0031C128(c);
}

/**
 * Computes Heading and Pitch for looking from the eye (Position) at CamTargetPos.
 *
 * Pitch = -func_0031C228(dz / horizontal distance) (an arctangent). Heading is the angle between the horizontal look
 * direction and the x axis (an arccosine through func_0031C128), or 2 pi minus it when the direction's y is not
 * positive, and 0 when the horizontal distance is 0. Callers pass a second argument (1 or 0) that is not read.
 */
void cLookAtChaseAlgorithm::calcPitchHeading()
{
    const t4Vector& off0 = Vec4Sub(CamTargetPos, Position);
    t4Vector off = off0;
    float* headingPtr = &Heading;
    float z = off.z;
    off.z = 0.0f;
    float len = Vec4Length(off);
    Pitch = -func_0031C228(z / len);
    if (0.0f < len) {
        float heading;
        if (0.0f < Vec4DotOffsettableSecond(off, t4vect_YAxis)) {
            heading = Angle_166640(off, t4vect_XAxis);
        } else {
            heading = 6.2831855f - Angle_166640(off, t4vect_XAxis);
        }
        *headingPtr = heading;
    } else {
        *headingPtr = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_calcLookVectorFromPitchAndHeading);
#ifdef SKIP_ASM
static inline void SinCos_1668B8(float* s, float* c, float angle)
{
    fSinCos(s, c, angle);
}

static inline void Rotate_1668B8(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix tm;
    Mat4CopySetReorderVolatile(&tm, m);
    t4Vector pos = *(t4Vector*)((float (*)[4])&tm.row[0])[3];
    *(t4Vector*)((float (*)[4])&tm.row[0])[3] = t4vect_Origin;
    float s;
    float c;
    SinCos_1668B8(&s, &c, angle);
    float one = 1.0f;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&m->row[0])[0][0] = tx * x + c;
    ((float (*)[4])&m->row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&m->row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&m->row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&m->row[0])[1][1] = ty * y + c;
    ((float (*)[4])&m->row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&m->row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&m->row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&m->row[0])[2][2] = tz * z + c;
    ((float (*)[4])&m->row[0])[3][0] = 0.0f;
    ((float (*)[4])&m->row[0])[3][1] = 0.0f;
    ((float (*)[4])&m->row[0])[3][2] = 0.0f;
    ((float (*)[4])&m->row[0])[3][3] = one;
    ((float (*)[4])&m->row[0])[0][3] = 0.0f;
    ((float (*)[4])&m->row[0])[1][3] = 0.0f;
    ((float (*)[4])&m->row[0])[2][3] = 0.0f;
    *(t4Vector*)((float (*)[4])&m->row[0])[3] = pos;
    Mat4MulInPlaceSetReorderVolatile(m, &tm);
}

static inline t4Vector Row_1668B8(const t4Matrix& m, int i)
{
    return *(const t4Vector*)((float (*)[4])&m.row[0])[i];
}

/**
 * Computes the look vector for the current Pitch and Heading: row 0 of t4mat_Identity turned by -Pitch about the y
 * axis and then by -Heading about the z axis.
 *
 * @param out  receives the look vector
 */
void cLookAtChaseAlgorithm::calcLookVectorFromPitchAndHeading(t4Vector* out)
{
    t4Matrix lookMatrix;
    Mat4CopySetReorderVolatile(&lookMatrix, &t4mat_Identity);
    Rotate_1668B8(&lookMatrix, t4vect_YAxis, -Pitch);
    Rotate_1668B8(&lookMatrix, t4vect_ZAxis, -Heading);
    *out = Row_1668B8(lookMatrix, 0);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_snap);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.


// 16-byte vector with inline constructors (a non-POD sibling of t4Vector, as in ai/ai); stores x, y, z, w.

// Global vectors and a matrix in .bss that the camera code reads (set up elsewhere at startup).


extern "C" void f_6C60_def(void* self, int id) __asm__("cLookAtChaseAlgorithm_snap");


/**
 * Snaps the chase camera to the target rider, resetting its smoothing state, when @p id is the rider's subject id.
 *
 * Compares @p id with slot 7 of the target rider's cRider vtable (+0x6C0). On a match: FramesSinceHandplant 5000,
 * SecondsSinceLastHandplant 10, LastViewScalar 1, VerticalJumpFactor 1, AirExitSmoothness 0.92, SlowCamBlend 0.5; the
 * rail and half-pipe vectors are zeroed and most timers and flags cleared. LastCamDir and LastDirectionVel come from
 * the target's front (slot 4; the latter doubled), LastSlowVelocity and LastHorizontalVel from its velocity (slot 3,
 * z cleared), SlowCamEnterLook is front * 250, LastLookaheadSkew is t4vect_ZAxis x front, LastDrop is the algorithm's
 * slot 13, and the PID filter histories are cleared. Finishes with slot 5 and slot 8 (with 1).
 *
 * @param algorithm  the chase algorithm (this)
 * @param id  the subject id to snap to (On Tour snap(int subjectID))
 */
extern "C" void f_6C60_def(void* algorithm, int id)
{
    cLookAtChaseAlgorithm* self = (cLookAtChaseAlgorithm*)algorithm;
    if (id == self->Target->Rider->getAIIndex()) {
        t4Vector front = self->Target->getFront();
        t4Vector velocity = self->Target->getVelocity();
        t4Vector vecCopy;
        t4Vector scratchVec;
        t4Vector directionVel;
        self->FramesSinceHandplant = 5000;
        self->SecondsSinceLastHandplant = 10.0f;
        self->LastViewScalar = 1.0f;
        self->LastHeight = 0.0f;
        self->DoingHalfPipeCam = 0;
        self->HalfPipeCamInitialized = 0;
        self->LastRailMove = t4vect_Zero;
        self->LastHalfPipeMove = t4vect_Zero;
        self->LastHalfPipeDistCorrection = t4vect_Zero;
        self->LastCamDir = front;
        self->LastDrop = self->getRestDrop();
        self->ExtraBoostDist = 0.0f;
        self->LastBoostWarp = 0.0f;
        Vec3CrossOutOffsettableFirst(scratchVec, t4vect_ZAxis, front);
        vecCopy = scratchVec;
        self->AirExitSmoothness = 0.92f;
        self->LastLookaheadSkew = scratchVec;
        self->HitGroundSinceStartingAirFunc = 1;
        self->AirCamSetupCountdown = -1;
        self->VerticalJumpFactor = 1.0f;
        self->LastCameraSwing = 0.0f;
        self->JiggleFrameCount = 0;
        self->BoostingLastFrame = 0;
        self->AirSplineScalar = 0.0f;
        self->ApplyingAirFunc = 0;
        self->LastCrouchFactor = 0.0f;
        self->LastTargetCrouchFactor = 0.0f;
        self->LastAirPositionDelta = 0.0f;
        self->LastAirTargetDelta = 0.0f;
        self->LastFullAirPositionDelta = 0.0f;
        self->LastFullAirTargetDelta = 0.0f;
        self->ViewCamLastFactor = 0.0f;
        self->ApplyingFullAirFunc = 0;
        self->LastAirFrame = 0;
        self->HalfPipeBlendOutTimeLeft = 0.0f;
        self->HalfPipeBlendOutLastLook = t4vect_Zero;
        self->HalfPipeCrossBlendFullTime = 0.0f;
        self->HalfPipeCrossBlendTime = 0.0f;
        self->LastSlowVelocity = velocity;
        Vec4ScaleOut(scratchVec, front, 250.0f);
        self->SlowCamState = 1;
        vecCopy = scratchVec;
        self->SlowCamEnterLook = scratchVec;
        self->SlowCamBlend = 0.5f;
        self->LastHorizontalMoveLen = 0.0f;
        self->LastEnemyPullback = 0.0f;
#if RETAIL_VTABLES
        {
            // getFront (slot 4) by hand: the result goes straight into vecCopy (an assignment from the virtual call
            // would build it in a temporary first)
            cRiderCameraTarget* target = self->Target;
            sVEntry<void(t4Vector*, const void*)>* vt = *(sVEntry<void(t4Vector*, const void*)>**)target;
            vt[4].fn(&vecCopy, vthis(target, vt[4]));
        }
#else
        vecCopy = self->Target->getFront();
#endif /* RETAIL_VTABLES */
        self->ShakingLastFrame = 0;
        self->LastOriginalVel = vecCopy;
        self->ShakeBlendOutTime = 0.0f;
        self->LastHandplantRise = 0.0f;
        self->DoSnap = false;
        self->SteerTime = 0.0f;
        self->TurningPIDFilter.NextFreeIndex = 0;
        int* pidHistory = (int*)(&self->TurningPIDFilter);
        for (int i = 4; i >= 0; i--) {
            pidHistory[0] = 0;
            pidHistory[5] = 0;
            pidHistory[10] = 0;
            pidHistory++;
        }
#if RETAIL_VTABLES
        {
            // getFront (slot 4) by hand: the result goes straight into scratchVec (an assignment from the virtual call
            // would build it in a temporary first)
            cRiderCameraTarget* target = self->Target;
            sVEntry<void(t4Vector*, const void*)>* vt = *(sVEntry<void(t4Vector*, const void*)>**)target;
            vt[4].fn(&scratchVec, vthis(target, vt[4]));
        }
#else
        scratchVec = self->Target->getFront();
#endif /* RETAIL_VTABLES */
        Vec4ScaleOut(directionVel, scratchVec, 2.0f);
        vecCopy = directionVel;
        self->LastDirectionVel = directionVel;
        self->LastHorizontalVel = velocity;
        self->LastHorizontalVel.z = 0.0f;
        self->update();
        self->doRaceCamFinalPhase(true);
    }
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_snapCurrent);
#ifdef SKIP_ASM
/**
 * Snaps the camera to its current target: calls its own slot 3 (snap) with the target rider's subject id.
 *
 * The id comes from slot 7 of the target rider's cRider vtable (+0x6C0, getAIIndex). The vtable entry is read by
 * hand: a real virtual call `snap(...)` re-derives the entry address and schedules differently.
 */
void cLookAtChaseAlgorithm::snapCurrent()
{
    snap(Target->Rider->getAIIndex());
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_calcPose);
#ifdef SKIP_ASM
// tPose_tPose (bx/ps2main) returns the matrix's pose by value: on the PS2 that is this out-pointer form (the result
// slot in $a0, returned in $v0). On i386 a by-value result is a hidden pointer the callee pops, so the host calls the
// by-value form through a wrapper.
#ifdef HOST
extern "C" tPose tPose_tPose_166F90v(t4Matrix* m) __asm__("tPose_tPose");
static inline tPose* tPose_tPose_166F90(tPose* out, t4Matrix* m)
{
    *out = tPose_tPose_166F90v(m);
    return out;
}
#else
extern "C" tPose* tPose_tPose_166F90(tPose* out, t4Matrix* m) __asm__("tPose_tPose");
#endif /* HOST */

static inline void SinCos_166F90(float* s, float* c, float angle)
{
    fSinCos(s, c, angle);
}

static inline void Rotate_166F90(t4Matrix* m, const t4Vector& axis, float angle)
{
    t4Matrix tm;
    Mat4CopySetReorderVolatile(&tm, m);
    t4Vector pos = *(t4Vector*)((float (*)[4])&tm.row[0])[3];
    *(t4Vector*)((float (*)[4])&tm.row[0])[3] = t4vect_Origin;
    float s;
    float c;
    SinCos_166F90(&s, &c, angle);
    float one = 1.0f;
    float t = one - c;
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float tx = t * x;
    float ty = t * y;
    float tz = t * z;
    float sx = s * x;
    float sy = s * y;
    float sz = s * z;
    ((float (*)[4])&m->row[0])[0][0] = tx * x + c;
    ((float (*)[4])&m->row[0])[1][0] = tx * y + sz;
    ((float (*)[4])&m->row[0])[2][0] = tx * z - sy;
    ((float (*)[4])&m->row[0])[0][1] = ty * x - sz;
    ((float (*)[4])&m->row[0])[1][1] = ty * y + c;
    ((float (*)[4])&m->row[0])[2][1] = ty * z + sx;
    ((float (*)[4])&m->row[0])[0][2] = tz * x + sy;
    ((float (*)[4])&m->row[0])[1][2] = tz * y - sx;
    ((float (*)[4])&m->row[0])[2][2] = tz * z + c;
    ((float (*)[4])&m->row[0])[3][0] = 0.0f;
    ((float (*)[4])&m->row[0])[3][1] = 0.0f;
    ((float (*)[4])&m->row[0])[3][2] = 0.0f;
    ((float (*)[4])&m->row[0])[3][3] = one;
    ((float (*)[4])&m->row[0])[0][3] = 0.0f;
    ((float (*)[4])&m->row[0])[1][3] = 0.0f;
    ((float (*)[4])&m->row[0])[2][3] = 0.0f;
    *(t4Vector*)((float (*)[4])&m->row[0])[3] = pos;
    Mat4MulInPlaceSetReorderVolatile(m, &tm);
}

static inline t4Vector ConjF_166F90(float x, float y, float z, float w)
{
    t4Vector r;
    r.w = w;
    r.x = -x;
    r.y = -y;
    r.z = -z;
    return r;
}

/**
 * Builds CalculatedPose from Position, Pitch and Heading.
 *
 * Sets Position.w to 1, translates t4mat_Identity to Position, turns it by -Pitch about the y axis and by -Heading
 * about the z axis, converts the matrix with tPose_tPose into CalculatedPose, and then negates the quaternion's x,
 * y and z (its conjugate).
 */
void cLookAtChaseAlgorithm::calcPose()
{
    Position.w = 1.0f;
    t4Vector* pos = &Position;
    t4Matrix poseMatrix;
    Mat4CopySetReorderVolatile(&poseMatrix, &t4mat_Identity);
    Mat4TranslateLocalSetReorderVolatile(&poseMatrix, pos);
    Rotate_166F90(&poseMatrix, t4vect_YAxis, -Pitch);
    Rotate_166F90(&poseMatrix, t4vect_ZAxis, -Heading);
    {
        tPose xf;
        tPose_tPose_166F90(&xf, &poseMatrix);
        CalculatedPose = xf;
    }
    CalculatedPose.Q = ConjF_166F90(CalculatedPose.Q.x, CalculatedPose.Q.y, CalculatedPose.Q.z,
                                          CalculatedPose.Q.w);
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", cLookAtChaseAlgorithm_getPose);
#ifdef SKIP_ASM
/**
 * Returns the camera pose (position and rotation) the algorithm computed.
 *
 * Copies the two 16-byte halves of CalculatedPose (P and Q).
 *
 * @return the pose
 */
tPose cLookAtChaseAlgorithm::getPose()
{
    return CalculatedPose;
}
#endif

//100%
INCLUDE_ASM("camera/race/racealgorithms", func_001673B8);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (a varargs stub, like a compiled-out debug print).
 *
 * @return @p self
 */
extern "C" void* func_001673B8(void* self, ...)
{
    return self;
}
#endif
