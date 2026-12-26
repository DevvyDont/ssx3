#include "common.h"
#include "eefpu.h"
#include "vu0.h"
#include "worldpainter/worldpainterquery.h"
#include "world/worldview.h"
#include "intersect/bxnash.h"
#include "ai/rider.h"
#include "camera/script/scriptcontroller.h"
#include "camera/trigger/cameratriggeractions.h"
#include "camera/trigger/cameratriggervolumes.h"
#include "camera/script/scriptalgorithms.h"
#include "fe/debugfe.h"
#include "camera/trigger/triggeralgorithms.h"
#include "camera/trigger/cameratriggerman.h"
#include "camera/camera.h"
#include "camera/race/allspinchasealgo.h"
#include "render/ps2graphicsman.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "be/beintnewrace.h"
#include "units.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memnew.h"
#include "bx/memory.h"
#include "bx/ps2main.h"
#include "camera/trigger/cameratriggerfactory.h"
#include "fe/ovstate.h"
#include "bx/math3d.h"

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", __17cTriggerAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a trigger camera algorithm: a chase camera that follows the rider from a configurable distance and angle.
 *
 * On top of the cChaseAlgorithm part: AlgorithmType (+0xC) CAMERA_ALGORITHM_TRIGGER_GENERIC (90) and the On Tour
 * cTriggerAlgorithm members' defaults: Position (+0x40) = t4vect_Origin, Heading (+0x50) and Pitch (+0x54) 0,
 * PitchMultiplier (+0x58) 0.8, HeadingAdjustRate (+0x5C) 10.3, PitchAdjustRate (+0x60) 1.1, HeadingLookRate (+0x64) 5,
 * PitchLookRate (+0x68) 10, HeightOffset (+0x6C) 70, IdealDist (+0x70) 400, LeadDistance (+0x74) 0 and PitchOffset
 * (+0x78) 20 (degrees). The bounded camera (cBoundedAlgorithm) builds on it.
 */
cTriggerAlgorithm::cTriggerAlgorithm()
{
    PitchMultiplier = 0.8f;
    HeadingAdjustRate = 10.3f;
    PitchAdjustRate = 1.1f;
    HeadingLookRate = 5.0f;
    PitchLookRate = 10.0f;
    HeightOffset = 70.0f;
    IdealDist = 400.0f;
    LeadDistance = 0.0f;
    PitchOffset = 20.0f;
    Position = t4vect_Origin;
    AlgorithmType = CAMERA_ALGORITHM_TRIGGER_GENERIC;
    Pitch = 0.0f;
    Heading = 0.0f;
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", _$_17cTriggerAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a trigger camera algorithm (it owns nothing); the cCameraAlgorithm part frees it when asked. The bounded
 * camera's destructor chains to it.
 */
cTriggerAlgorithm::~cTriggerAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", snap__17cTriggerAlgorithmi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


// 2-float vector (the horizontal part of a direction, for pitch = atan2(z, |xy|)).
struct sVec2 {
    float x, y;
    sVec2(float ax, float ay) : x(ax), y(ay) {}
};



static inline float wrap_1732E8(float x)
{
    return x - FloorF(x * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

static inline float Len2_1732E8(const sVec2& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

/**
 * Snaps a trigger camera into place behind the rider it follows, when @p key names that rider.
 *
 * Does nothing unless @p key equals the AI index of the rider Target follows (Target->Rider->getAIIndex(), cBeing
 * slot 7). The focus point is Target's getPosition (slot 1) raised by HeightOffset (+0x6C) along
 * t4vect_ZAxis and pushed LeadDistance (+0x74) along getFront (slot 4). Heading (+0x50) becomes the wrapped yaw of the
 * front vector and Pitch (+0x54) the wrapped -PitchMultiplier (+0x58) x the front vector's pitch minus PitchOffset
 * (+0x78, degrees); Position (+0x40) is put IdealDist (+0x70) back from the focus along the direction given by that
 * heading and pitch. Finally it calls its own virtual update (slot 5, cTriggerAlgorithm::update for this class).
 *
 * @param key  the subject to snap for: the rider's AI index (On Tour subjectID)
 */
void cTriggerAlgorithm::snap(int key)
{
    if (key != Target->Rider->getAIIndex())
        return;
    t4Vector focusPos, riderFront, dir;
    {
        cCameraTarget* posTarget = Target;
        focusPos = posTarget->getPosition();
    }
    {
        cCameraTarget* frontTarget = Target;
        riderFront = frontTarget->getFront();
    }
    focusPos += t4vect_ZAxis * HeightOffset;
    focusPos += riderFront * LeadDistance;
    Heading = wrap_1732E8(ATan2F(riderFront.y, riderFront.x));
    float frontPitch = ATan2F(riderFront.z, Len2_1732E8(sVec2(riderFront.x, riderFront.y)));
    float mm = deg2rad(-PitchOffset);
    Pitch = wrap_1732E8(frontPitch * -PitchMultiplier + mm);
    float sinHeading, cosHeading, sinPitch, cosPitch;
    fSinCos(Heading, sinHeading, cosHeading);
    fSinCos(-Pitch, sinPitch, cosPitch);
    dir.x = cosPitch * cosHeading;
    dir.y = cosPitch * sinHeading;
    dir.z = -sinPitch;
    dir.w = 0.0f;
    Position = focusPos - dir * IdealDist;
    update();
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", snapCurrent__17cTriggerAlgorithm);
#ifdef SKIP_ASM
/**
 * Snaps a trigger camera for the rider it currently follows.
 *
 * Calls its own virtual snap (slot 3) with that rider's AI index (slot 7 of the rider's +0x6C0 part, reached through
 * Target +0x30 and its Rider +0x4).
 */
void cTriggerAlgorithm::snapCurrent()
{
    snap(Target->Rider->getAIIndex());
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", update__17cTriggerAlgorithm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.


// 2-float vector (the horizontal part of a direction, for pitch = atan2(z, |xy|)).




// a - b, as Vec4Sub. The PS2 build's form is g++'s named return value: the asm stores straight into the caller's
// result.
#if EE_INLINE_ASM
static inline t4Vector SubN_1736E0(const t4Vector& a, const t4Vector& b) return r
{
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
}
#else
static inline t4Vector SubN_1736E0(const t4Vector& a, const t4Vector& b)
{
    return a - b;
}
#endif /* EE_INLINE_ASM */

static inline float Len2_1736E0(const sVec2& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

static inline float Wrap_1736E0(float v)
{
    return v - FloorF(v * (1.0f / 6.2831855f) + 0.5f) * 6.2831855f;
}

/**
 * Updates a trigger camera each frame: eases its position toward the wanted distance and angle behind the rider, then
 * turns it to look at the rider.
 *
 * The focus point is Target's getPosition (slot 1) + HeightOffset (+0x6C) along t4vect_ZAxis + LeadDistance (+0x74)
 * along getFront (slot 4); it becomes CamTargetPos (+0x20). The new heading moves the current camera-to-focus yaw
 * toward the rider's front yaw by HeadingAdjustRate (+0x5C) / 60 of the wrapped difference, and the new pitch moves
 * toward -PitchMultiplier (+0x58) x the front pitch + PitchOffset (+0x78, degrees) by PitchAdjustRate (+0x60) / 60. The
 * distance moves toward IdealDist (+0x70): at once when more than 5000 off, otherwise by a third of the error, or by
 * error x k / 60 when k = |getVelocity (slot 3)| x 0.0072 + 8 reaches 20.
 *
 * Position (+0x40) is set from those, then Heading (+0x50) and Pitch (+0x54) turn toward the new camera-to-focus
 * direction by HeadingLookRate (+0x64) / 60 and PitchLookRate (+0x68) / 60 (the pitch step is not wrapped).
 */
void cTriggerAlgorithm::update()
{
    t4Vector focusPos = Target->getPosition();
    t4Vector riderVel = Target->getVelocity();
    t4Vector riderFront = Target->getFront();
    {
        t4Vector scaledVec;
        Vec4ScaleOffsettableOutCopy(scaledVec, t4vect_ZAxis, HeightOffset);
        focusPos += scaledVec;
        Vec4ScaleOffsettableOutCopy(scaledVec, riderFront, LeadDistance);
        focusPos += scaledVec;
    }
    CamTargetPos = focusPos;
    t4Vector toFocus = focusPos - Position;
    float yawD = ATan2F(toFocus.y, toFocus.x);
    float yawC = ATan2F(riderFront.y, riderFront.x);
    float diff = Wrap_1736E0(yawC) - yawD;
    float wd = Wrap_1736E0(diff);
    float len3 = Vec4Length(toFocus);
    float dd = IdealDist - len3;
    float yawN = yawD + wd * HeadingAdjustRate * (1.0f / 60.0f);
    float dist;
    if (AbsF(dd) > 5000.0f) {
        dist = len3 + dd;
    } else {
        float k = Vec4Length(riderVel) * 0.0071999994f + 8.0f;
        float x;
        if (k >= 20.0f) {
            x = dd * k * (1.0f / 60.0f);
        } else {
            x = dd * (1.0f / 3.0f);
        }
        dist = len3 + x;
    }
    float pitchD = ATan2F(-toFocus.z, Len2_1736E0(sVec2(toFocus.x, toFocus.y)));
    float pitchC = ATan2F(riderFront.z, Len2_1736E0(sVec2(riderFront.x, riderFront.y)));
    float tp = pitchC * -PitchMultiplier + deg2rad(PitchOffset);
    float pitchN = pitchD + (Wrap_1736E0(tp) - pitchD) * PitchAdjustRate * (1.0f / 60.0f);
    t4Vector dir;
    t4Vector n;
    float sc0, sc1, sc2, sc3;
    fSinCos(yawN, sc0, sc1);
    fSinCos(pitchN, sc2, sc3);
    dir.x = sc3 * sc1;
    dir.y = sc3 * sc0;
    dir.z = -sc2;
    dir.w = 0.0f;
    {
        t4Vector scaledVec;
        Vec4ScaleOffsettableOutCopy(scaledVec, dir, dist);
        n = SubN_1736E0(focusPos, scaledVec);
    }
    Position = n;
    n = SubN_1736E0(focusPos, Position);
    float yawE = ATan2F(n.y, n.x);
    float oy = Heading;
    Heading = oy + Wrap_1736E0(yawE - oy) * HeadingLookRate * (1.0f / 60.0f);
    float pitchE = ATan2F(n.z, Len2_1736E0(sVec2(n.x, n.y)));
    float op = Pitch;
    Pitch = op + (pitchE - op) * PitchLookRate * (1.0f / 60.0f);
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", getPose__17cTriggerAlgorithm);
#ifdef SKIP_ASM

/**
 * Returns a trigger camera's pose: Position turned by Pitch and Heading.
 *
 * Starts from t4mat_Identity translated to Position (+0x40), rotates it about t4vect_YAxis by -Pitch (+0x54) and about
 * t4vect_ZAxis by Heading (+0x50), and splits the matrix into a position and a rotation quaternion with tPose::tPose.
 * Slot 2 of both the trigger (cTriggerAlgorithm_vtbl) and the bounded (cBoundedAlgorithm_vtbl) algorithm vtables.
 *
 * @return the pose: position and rotation quaternion (On Tour tPose), returned by value
 */
tPose cTriggerAlgorithm::getPose()
{
    t4Matrix poseMtx;
    Mat4CopySetReorderVolatile(&poseMtx, &t4mat_Identity);
    poseMtx.translate(Position);
    poseMtx.rotate(t4vect_YAxis, -Pitch);
    poseMtx.rotate(t4vect_ZAxis, Heading);
    return tPose(poseMtx);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("camera/trigger/triggeralgorithms", __17cBoundedAlgorithm);
#ifdef SKIP_ASM
/**
 * Constructs a bounded trigger camera: a trigger camera whose position is kept inside a bound object.
 *
 * On top of the trigger algorithm part: AlgorithmType (+0xC) CAMERA_ALGORITHM_TRIGGER_BOUNDED (91), BoundAction (+0x80)
 * and LeadDistance (+0x74) cleared. cChaseCameraController_createChaseAlgorithmBlend allocates it (0x90 bytes) for a
 * camera type 91 action and stores the action in BoundAction.
 */
cBoundedAlgorithm::cBoundedAlgorithm()
{
    AlgorithmType = CAMERA_ALGORITHM_TRIGGER_BOUNDED;
    BoundAction = 0;
    LeadDistance = 0.0f;
}
#endif

//99.5%
INCLUDE_ASM("camera/trigger/triggeralgorithms", _$_17cBoundedAlgorithm);
#ifdef SKIP_ASM
/**
 * Destroys a bounded trigger camera (it owns nothing; the action it is bound to belongs to the trigger); the trigger
 * algorithm part frees it when asked.
 */
cBoundedAlgorithm::~cBoundedAlgorithm()
{
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", update__17cBoundedAlgorithm);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.


// 2-float vector (the horizontal part of a direction, for pitch = atan2(z, |xy|)).




static inline float Len2_174200(const sVec2& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

/**
 * Updates a bounded trigger camera: takes its settings from the bound action, keeps Position inside the bound object
 * and aims at the target.
 *
 * Copies the action's (BoundAction +0x80, On Tour cCTActionBoundedCam) IdealDist (+0x10), HeightOffset (+0x18),
 * PitchOffset (+0x1C), FieldOfView (+0x14, into View +0x0) and LeadDistance (+0x20) into the algorithm. The look target
 * is the action's TargetPoint (+0x28, w = 1) when its TargetType (+0x24) is 1 (On Tour eCTTargetPoint), otherwise
 * Target's getPosition (slot 1) + LeadDistance along getFront (slot 4) + HeightOffset along t4vect_ZAxis; it becomes
 * CamTargetPos (+0x20). The action's BoundObj (+0x8) then limits Position (+0x40) through its virtual slot 6
 * (limitPoint), and Heading (+0x50) and Pitch (+0x54) are set to look straight from Position at the target.
 */
void cBoundedAlgorithm::update()
{
    cCTActionBoundedCam* act = BoundAction;
    IdealDist = act->IdealDist;
    HeightOffset = act->HeightOffset;
    PitchOffset = act->PitchOffset;
    View = act->FieldOfView;
    LeadDistance = act->LeadDistance;
    t4Vector lookTarget;
    if (act->TargetType == eCTTargetPoint) {
        lookTarget.x = act->TargetPoint.x;
        lookTarget.y = act->TargetPoint.y;
        lookTarget.z = act->TargetPoint.z;
        lookTarget.w = 1.0f;
    } else {
        t4Vector leadPos;
        t4Vector riderPos = Target->getPosition();
        float k = LeadDistance;
        t4Vector leadOffset;
        t4Vector riderFront = Target->getFront();
        Vec4ScaleOffsettableOutCopy(leadOffset, riderFront, k);
        Vec4AddOutCopy(leadPos, riderPos, leadOffset);
        t4Vector heightLift;
        Vec4ScaleOffsettableOutCopy(heightLift, t4vect_ZAxis, HeightOffset);
        Vec4AddOutCopy(lookTarget, leadPos, heightLift);
    }
    CamTargetPos = lookTarget;
    {
        BoundAction->BoundObj->limitPoint(Position);
    }
    t4Vector toTarget = lookTarget - Position;
    Heading = ATan2F(toTarget.y, toTarget.x);
    Pitch = ATan2F(toTarget.z, Len2_174200(sVec2(toTarget.x, toTarget.y)));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", snap__17cBoundedAlgorithmi);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// g++ 2.95 vtable slot: this-pointer adjustment, index, function (F is the slot's function type;
// sVEntry<void> is a raw slot). Virtual calls in this unit go through these by hand.


// 2-float vector (the horizontal part of a direction, for pitch = atan2(z, |xy|)).




static inline float Len2_1744B0(const sVec2& v)
{
    return SqrtF(v.x * v.x + v.y * v.y);
}

/**
 * Snaps a bounded trigger camera into place for the rider @p subjectId names: the trigger camera snap, then the bound object
 * limit.
 *
 * Does nothing unless @p subjectId equals the AI index of the rider Target follows (Target->Rider->getAIIndex()).
 * Computes the look target like cBoundedAlgorithm::update (the action's TargetPoint for TargetType 1, else rider
 * position + lead + height), but with the LeadDistance (+0x74) and HeightOffset (+0x6C) the algorithm held before; only
 * then copies IdealDist, HeightOffset, PitchOffset, FieldOfView and LeadDistance from BoundAction (+0x80). Runs the
 * trigger algorithm snap cTriggerAlgorithm::snap, lets the action's BoundObj limit Position (slot 6), and aims Heading
 * (+0x50) and Pitch (+0x54) from Position at the look target.
 *
 * Quirk: on the first snap after a new action the look target uses the previous action's lead and height.
 *
 * @param subjectId  the subject to snap for: the rider's AI index (On Tour subjectID)
 */
void cBoundedAlgorithm::snap(int subjectId)
{
    if (Target->Rider->getAIIndex() != subjectId)
        return;
    cCTActionBoundedCam* act = BoundAction;
    t4Vector lookTarget;
    if (act->TargetType == eCTTargetPoint) {
        lookTarget.x = act->TargetPoint.x;
        lookTarget.y = act->TargetPoint.y;
        lookTarget.z = act->TargetPoint.z;
        lookTarget.w = 1.0f;
    } else {
        t4Vector leadPos;
        t4Vector riderPos = Target->getPosition();
        float k = LeadDistance;
        t4Vector leadOffset;
        t4Vector riderFront = Target->getFront();
        Vec4ScaleOffsettableOutCopy(leadOffset, riderFront, k);
        Vec4AddOutCopy(leadPos, riderPos, leadOffset);
        t4Vector heightLift;
        Vec4ScaleOffsettableOutCopy(heightLift, t4vect_ZAxis, HeightOffset);
        Vec4AddOutCopy(lookTarget, leadPos, heightLift);
    }
    cCTActionBoundedCam* act2 = BoundAction;
    IdealDist = act2->IdealDist;
    HeightOffset = act2->HeightOffset;
    PitchOffset = act2->PitchOffset;
    View = act2->FieldOfView;
    LeadDistance = act2->LeadDistance;
    cTriggerAlgorithm::snap(subjectId);
    {
        BoundAction->BoundObj->limitPoint(Position);
    }
    t4Vector toTarget = lookTarget - Position;
    Heading = ATan2F(toTarget.y, toTarget.x);
    Pitch = ATan2F(toTarget.z, Len2_1744B0(sVec2(toTarget.x, toTarget.y)));
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", snapCurrent__17cBoundedAlgorithm);
#ifdef SKIP_ASM
/**
 * Snaps a bounded trigger camera for the rider it currently follows.
 *
 * Calls its own virtual snap (slot 3, cBoundedAlgorithm::snap) with that rider's AI index (slot 7 of the rider's +0x6C0 part,
 * through Target +0x30 and its Rider +0x4).
 */
void cBoundedAlgorithm::snapCurrent()
{
    snap(Target->Rider->getAIIndex());
}
#endif

//100%
INCLUDE_ASM("camera/trigger/triggeralgorithms", func_00174808);
#ifdef SKIP_ASM
/**
 * Returns its first argument and ignores the rest (variadic).
 *
 * The body only spills the other argument registers. Nothing in the ELF calls it or stores its address; each of the
 * following units has one such stub too (func_00177610, func_00178F18, func_00179758).
 *
 * @return the first argument
 */
extern "C" void* func_00174808(void* self, ...)
{
    return self;
}
#endif

// cCameraTriggerMan::checkCollisions' query (intersect/nash.h).
#ifdef SKIP_ASM
template struct nash::privy::QueryHelper<CameraCollisionCallback, CameraCollisionCallback, tBoundBox>;
#endif
HEADER_INCLUDE_ASM("camera/trigger/triggeralgorithms", helpX__Q34nash5privyt11QueryHelper3Z23CameraCollisionCallbackZ23CameraCollisionCallbackZ9tBoundBoxRC23CameraCollisionCallbackT1RC9tBoundBoxPCQ24nash4CellRCQ24nash7CellKey);

