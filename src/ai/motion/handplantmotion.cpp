#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "be/beintnewrace.h"
#include "world/worldrecords.h"
#include "intersect/worldrider.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "ai/rideranim.h"
#include "replay/playbackman.h"
#include "replay/frameptr.h"
#include "ai/ai.h"
#include "ai/riderhandler.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "ai/player.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "intersect/worldline.h"
#include "units.h"
#include "be/beintstat.h"
#include "wscript/wscriptman.h"
#include "ai/rider.h"
#include "bx/cubicspline.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "bx/ps2main.h"

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_gainFocus);
#ifdef SKIP_ASM
/**
 * Sets the rider's velocity so it reaches the handplant's spline position in the entry time.
 *
 * When the handplant motion gains focus, the rider's mVelocity becomes (SplinePos - mPosition) / EnterSec,
 * computed with VU0 instructions.
 */
void cHandplantMotion::gainFocus()
{
    cRider* rider = this;
    rider->mVelocity = Vec4DivNoClobberVolatile(Vec4SubNoClobberVolatile(SplinePos, rider->mPosition), EnterSec);
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_init);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"
#include "placementnew.h"

// Global vectors and a matrix in .bss read by the handplant code (set up elsewhere at startup).



// t4Vector with the constructors the handplant math uses (this one stores w first).
struct sQ_8BA0 : t4Vector {
    sQ_8BA0() {}
    sQ_8BA0(const float& ax, const float& ay, const float& az, const float& aw) { w = aw; x = ax; y = ay; z = az; }
};

struct sV_8BA0 : sQ_8BA0 {
    sV_8BA0(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sQ_8BA0 Sub_8BA0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sQ_8BA0 r;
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
    sQ_8BA0 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline sQ_8BA0 Normalize_8BA0(const t4Vector& v)
{
#if EE_INLINE_ASM
    sQ_8BA0 r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
    return r;
#else
    sQ_8BA0 r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0).
static inline sQ_8BA0 Cross_8BA0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sQ_8BA0 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(a), "o"(b)
        : "memory");
    return r;
#else
    sQ_8BA0 r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector divided by scalar).
static inline sQ_8BA0 Div_8BA0(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    sQ_8BA0 r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "qmtc2.ni  %1, $vf3\n"
        "vdiv      Q, $vf0w, $vf3x\n"
        "lqc2      $vf4, %2\n"
        "vwaitq\n"
        "vmulq.xyzw $vf4, $vf4, Q\n"
        "sqc2      $vf4, %0\n"
        : "=m"(r), "=&r"(t)
        : "m"(v), "f"(s)
        : "memory");
    return r;
#else
    sQ_8BA0 r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline sQ_8BA0 QuatMul_8BA0(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    sQ_8BA0 r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    sQ_8BA0 r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline sQ_8BA0 AxisAngle_8BA0(const t4Vector& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return sQ_8BA0(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline sQ_8BA0 Conj_8BA0(const t4Vector& q)
{
    sQ_8BA0 r(q.x, q.y, q.z, q.w);
    r.x = -r.x;
    r.y = -r.y;
    r.z = -r.z;
    return r;
}

static inline t4Vector up_8BA0(cRider* r) { return r->mMatrix.row[2]; }

/**
 * Starts a handplant on a wall hit: records the start and plant points and the rotation to the plant pose.
 *
 * InitPos takes the rider's position, SplinePos and SplineDir the hit point and normal, ApproachDir the unit
 * vector from the rider's mBoneHead bone to the plant point, InitTangentSpeed the velocity along SplineDir
 * and IsRailSpline bit 0 of the hit spline's flags (Spline->m_iFlags); ExitVel and ElapsedSec
 * start at 0. The plant pose is the rider turned upright, then about the vertical until its side axis lines
 * up with the horizontal wall direction or its reverse, whichever is nearer (IsToeside marks the reverse and
 * is toggled when the rider IsRidingFakie). SnapRotationAxis gets the axis of the rotation from the current
 * orientation to that pose and SnapRotationRate its angle / EnterSec.
 *
 * @param hit  the wall hit (On Tour tIntersectInfo): position, then normal; the caller points the normal
 *             along the velocity
 * @param dur  entry time in seconds, stored as EnterSec (the caller passes 0.25-0.75 s, shorter when faster)
 */
// Starts a handplant on a hit: stores the start/target, and works out the spin axis and angle that turn the rider
// from its current orientation to one facing the wall.
void cHandplantMotion::init(float dur, tIntersectInfo* hit)
{
    cRider* rider = this;
    InitPos = rider->mPosition;
    ExitVel = t4vect_Zero;
    SplineDir = hit->Inorm;
    SplinePos = hit->Ipos;
    sAnimModelBone* head = rider->mAnimModel->bones + rider->mBoneHead;
    ApproachDir = Normalize_8BA0(Sub_8BA0(SplinePos, head->pos));
    EnterSec = dur;
    ElapsedSec = 0.0f;
    InitTangentSpeed = Vec4Dot(mVelocity, SplineDir);
    int isRail = 0;
    if (hit->Spline)
        isRail = hit->Spline->m_iFlags & 1;
    IsRailSpline = isRail;
    t4Vector idealOrientation = mRotation;
    sQ_8BA0 deltaRot;
    sQ_8BA0 axis;
    axis = Cross_8BA0(up_8BA0(this), t4vect_ZAxis);
    float len = Vec4Length(axis);
    if (0.001f < len) {
        Vec4DivInPlace(axis, len);
        deltaRot = AxisAngle_8BA0(axis, func_0031C128(MinOf(len, 1.0f)));
        idealOrientation = QuatMul_8BA0(deltaRot, idealOrientation);
    }
    sQ_8BA0 fwd;
    fwd.x = 1.0f - 2.0f * (idealOrientation.y * idealOrientation.y + idealOrientation.z * idealOrientation.z);
    fwd.y = 2.0f * (idealOrientation.x * idealOrientation.y + idealOrientation.w * idealOrientation.z);
    fwd.z = 2.0f * (idealOrientation.x * idealOrientation.z - idealOrientation.w * idealOrientation.y);
    fwd.w = 0.0f;
    t4Vector flatSplineDir = SplineDir;
    flatSplineDir.z = 0.0f;
    sQ_8BA0 n = Normalize_8BA0(flatSplineDir);
    IsToeside = Vec4Dot(n, fwd) < 0.0f;
    if (IsToeside)
        Vec4ScaleInPlace(n, -1.0f);
    if (IsRidingFakie)
        IsToeside ^= 1;
    axis = Cross_8BA0(fwd, n);
    len = Vec4Length(axis);
    if (0.001f < len) {
        Vec4DivInPlace(axis, len);
        deltaRot = AxisAngle_8BA0(axis, func_0031C128(MinOf(len, 1.0f)));
        idealOrientation = QuatMul_8BA0(deltaRot, idealOrientation);
    }
    deltaRot = QuatMul_8BA0(idealOrientation, Conj_8BA0(mRotation));
    float ang;
    if (0.0f < deltaRot.w) {
        ang = (1.5707964f - func_0031C128(MinOf(deltaRot.w, 1.0f))) * 2.0f;
        SnapRotationRate = ang;
        if (ang >= 0.00001f)
            SnapRotationAxis = Div_8BA0(sV_8BA0(deltaRot.x, deltaRot.y, deltaRot.z, 0.0f),
                    fSin(ang * 0.5f));
        else
            SnapRotationAxis = t4vect_XAxis;
    } else {
        ang = (1.5707964f - func_0031C128(-MaxOf(deltaRot.w, -1.0f))) * 2.0f;
        SnapRotationRate = ang;
        if (ang >= 0.00001f)
            SnapRotationAxis = Div_8BA0(sV_8BA0(deltaRot.x, deltaRot.y, deltaRot.z, 0.0f),
                    fSin(ang * -0.5f));
        else
            SnapRotationAxis = t4vect_XAxis;
    }
    SnapRotationRate = SnapRotationRate / EnterSec;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_loseFocus);
#ifdef SKIP_ASM
// cHandplantMotion_calcExitVel returns a value in $2 that is unused here; declaring it with its bool return (not void)
// keeps $2 free as the target has it.
extern "C" bool cHandplantMotion_calcExitVel(void* self);


/**
 * Ends the handplant motion: makes sure the exit velocity is computed and gives it to the rider.
 *
 * Calls cHandplantMotion_calcExitVel() (On Tour calcExitVel: fills ExitVel from the handplant kind at rider +0x32C unless it
 * is already set), then copies ExitVel into the rider's mVelocity.
 */
// Updates the hand plant and copies its position into the rider's hand target.
void cHandplantMotion::loseFocus()
{
    calcExitVel();
    *(&mVelocity) = *(&ExitVel);
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_step);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"

// t4Vector with an element-wise constructor (w stored first).
struct t4VectorWXYZ : t4Vector {
    t4VectorWXYZ() {}
    t4VectorWXYZ(float ax, float ay, float az, float aw) { w = aw; x = ax; y = ay; z = az; }
};

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline t4VectorWXYZ vu0Sub_91A8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorWXYZ r;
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
    t4VectorWXYZ r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector add).
static inline t4VectorWXYZ vu0Add_91A8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorWXYZ r;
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
    t4VectorWXYZ r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorWXYZ vu0ScaleP_91A8(const t4Vector* v, float s)
{
#if EE_INLINE_ASM
    t4VectorWXYZ r;
    int t;
    __asm__(
        "mfc1      %1, %3\n"
        "lqc2      $vf4, %2\n"
        "qmtc2.ni  %1, $vf3\n"
        "vmulx.xyzw $vf5, $vf4, $vf3x\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r), "=&r"(t)
        : "o"(*v), "f"(s)
        : "memory");
    return r;
#else
    t4VectorWXYZ r;
    r.x = v->x * s;
    r.y = v->y * s;
    r.z = v->z * s;
    r.w = v->w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4VectorWXYZ vu0Scale_91A8(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorWXYZ r;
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
    t4VectorWXYZ r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4VectorWXYZ QuatMul_91A8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorWXYZ r;
    __asm__(
        "lqc2       $vf4, %1\n"
        "lqc2       $vf5, %2\n"
        "vmul.xyzw  $vf7, $vf4, $vf5\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vmulaw.xyz ACC, $vf4, $vf5w\n"
        "vmaddaw.xyz ACC, $vf5, $vf4w\n"
        "vsubax.w   ACC, $vf7, $vf7x\n"
        "vmsubay.w  ACC, $vf0, $vf7y\n"
        "vmsubz.w   $vf8, $vf0, $vf7z\n"
        "vmaddw.xyz $vf8, $vf6, $vf0w\n"
        "sqc2       $vf8, %0\n"
        : "=m"(r)
        : "m"(a), "m"(b)
        : "memory");
    return r;
#else
    t4VectorWXYZ r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline int eq_91A8(cHandplantMotion* handplantMotion, const t4Vector& b)
{
    return handplantMotion->ExitVel.x == b.x && handplantMotion->ExitVel.y == b.y &&
           handplantMotion->ExitVel.z == b.z && handplantMotion->ExitVel.w == b.w;
}

static inline int landed_91A8(cAirPredictor* ap)
{
    int st = ap->SimState;
    int ok = 0;
    if (st == 1 || st == 3) ok = 1;
    return ok;
}

/**
 * Advances the handplant one frame: eases the rider onto the plant point, then holds it and plans the exit.
 *
 * The time step is mTimeScale / 60. While ElapsedSec <= EnterSec the position eases out from InitPos to
 * SplinePos (InitPos + (InitPos - SplinePos) * u(u - 2), u = ElapsedSec / EnterSec) and the orientation turns
 * about SnapRotationAxis at SnapRotationRate. After that the rider sits at SplinePos with zero velocity.
 * While ExitVel is still zero it calls cHandplantMotion_calcExitVel() (calcExitVel); once that succeeds it launches the air
 * predictor from 5 units above SplinePos with ExitVel and steps it (cAirPredictor_updateFlightPath, 1/60 s) at least 8 times
 * and until it has a landing. Later frames keep stepping the prediction until it has a landing, then, if the
 * landing normal faces ExitVel, turn the rider toward it (cRider_alignRiderAxis, at most 380 degrees/s).
 */
void cHandplantMotion::step()
{
    float step = mTimeScale * (1.0f / 60.0f);
    ElapsedSec += step;
    if (ElapsedSec <= EnterSec) {
        float progress = ElapsedSec / EnterSec;
        mPosition =
            vu0Add_91A8(vu0Scale_91A8(vu0Sub_91A8(InitPos, SplinePos), progress * (progress - 2.0f)),
                        InitPos);
        mPosition.w = 1.0f;
        t4VectorWXYZ deltaRot;
        {
            float sinHalf, cosHalf;
            fSinCos(&sinHalf, &cosHalf, SnapRotationRate * step * 0.5f);
            deltaRot = t4VectorWXYZ(sinHalf * SnapRotationAxis.x, sinHalf * SnapRotationAxis.y,
                                    sinHalf * SnapRotationAxis.z, cosHalf);
        }
        mRotation = QuatMul_91A8(deltaRot, mRotation);
    } else {
        mPosition = SplinePos;
        mVelocity = t4vect_Zero;
        if (eq_91A8((this), t4vect_Zero)) {
            if (calcExitVel()) {
                AirPredictorPos = vu0Add_91A8(SplinePos, vu0ScaleP_91A8(&t4vect_ZAxis, 5.0f));
                AirPredictorVel = ExitVel;
                mAirPredictor->startLaunchIntoAir(AirPredictorPos, AirPredictorVel, kph2cps(120.0f));
                for (int i = 0; i < 8 || !landed_91A8(mAirPredictor); i++)
                    mAirPredictor->updateFlightPath(1.0f / 60.0f, AirPredictorPos, AirPredictorVel);
            }
        } else {
            if (landed_91A8(mAirPredictor)) {
                cAirPredictor* ap = mAirPredictor;
                if (0.0f < Vec4Dot(ap->GuessLandNormal, ExitVel))
                    static_cast<cRider*>(this)->alignRiderAxis(ap->GuessLandNormal, ap->GuessLandVelocity,
                                                              mTimeScale + mTimeScale,
                                                              mTimeScale * deg2rad(380.0f));
            } else {
                mAirPredictor->updateFlightPath(1.0f / 60.0f, AirPredictorPos, AirPredictorVel);
            }
        }
    }
    updateOrientationImplicit();
}
#endif


//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_resolve__FPv);
#ifdef SKIP_ASM
/**
 * Resolves the handplant motion: only refreshes the rider's bounds with cRider_updateBoundBox(rider, 0).
 */
void cHandplantMotion::resolve()
{
    cRider_updateBoundBox(this, 0);
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_calcExitVel);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
#include "bx/math3d.h"


static inline int neq_9548(cHandplantMotion* a, const t4Vector& b)
{
    return a->ExitVel.x != b.x || a->ExitVel.y != b.y || a->ExitVel.z != b.z || a->ExitVel.w != b.w;
}

// PORT: PS2-only VU0 inline asm (dst = normalized v via rsqrt).
static inline void vu0NormTo_9548(t4Vector& dst, const t4Vector& v)
{
    t4Vector r;
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(v)
        : "memory");
#else
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
#endif /* EE_INLINE_ASM */
    dst = r;
}

/**
 * Works out the handplant's exit velocity (ExitVel) from the rider's HandplantMode; returns whether it is set.
 *
 * Returns true at once when ExitVel is already non-zero. Speeds are in km/h (x 27.78). kHM_TransitionReflect:
 * SplineDir times 0.7 x InitTangentSpeed, minus 2 km/h (15 with IsRailSpline) along the horizontal normal of SplineDir
 * signed by ApproachDir, and a vertical 0 (10) km/h. kHM_ExitBalanceThrough and kHM_ExitBalanceReflect: 5 (15) km/h
 * along the horizontal normal of SplineDir, turned toward ApproachDir for Through and away from it for Reflect, and a
 * vertical 0 (5) km/h. kHM_ExitBalanceCenter: SplineDir x 30 km/h plus 15 km/h upward. The vertical value overwrites
 * ExitVel.z in the first three. Other modes return false.
 *
 * @return true when ExitVel is set
 */
bool cHandplantMotion::calcExitVel()
{
    if (neq_9548(this, t4vect_Zero))
        return true;
    int kind = HandplantMode;
    t4Vector n;
    if (kind == kHM_TransitionReflect) {
        t4Vector exitVel;
        Vec3CrossOffsettableOutCopy(exitVel, t4vect_ZAxis, SplineDir);
        vu0NormTo_9548(n, exitVel);
        float tangentSpeed = InitTangentSpeed * 0.7f;
        float k = 2.0f;
        if (IsRailSpline != 0)
            k = 15.0f;
        float approachDot = Vec4Dot(ApproachDir, n);
        float sideSpeed = kph2cps(k);
        if (approachDot < 0.0f)
            sideSpeed = -sideSpeed;
        t4Vector alongVel;
        Vec4ScaleOutCopy(alongVel, SplineDir, tangentSpeed);
        t4Vector sideVel;
        Vec4ScaleOutCopy(sideVel, n, sideSpeed);
        Vec4SubOutCopy(exitVel, alongVel, sideVel);
        ExitVel = exitVel;
        float z = 0.0f;
        if (IsRailSpline != 0)
            z = 10.0f;
        ExitVel.z = kph2cps(z);
        return true;
    }
    if (kind == kHM_ExitBalanceThrough) {
        t4Vector exitVel;
        Vec3CrossOffsettableOutCopy(exitVel, SplineDir, t4vect_ZAxis);
        vu0NormTo_9548(n, exitVel);
        float z = 0.0f;
        float approachDot = Vec4Dot(n, ApproachDir);
        if (approachDot < z)
            Vec4ScaleInPlaceSplitNoClobber(n, -1.0f);
        float k = 5.0f;
        if (IsRailSpline != 0)
            k = 15.0f;
        float kphScale = kph2cps(1.0f);
        Vec4ScaleOutCopy(exitVel, n, k * kphScale);
        ExitVel = exitVel;
        if (IsRailSpline != 0)
            z = 5.0f;
        k = z * kphScale;
        ExitVel.z = k;
        return true;
    }
    if (kind == kHM_ExitBalanceReflect) {
        t4Vector exitVel;
        Vec3CrossOffsettableOutCopy(exitVel, SplineDir, t4vect_ZAxis);
        vu0NormTo_9548(n, exitVel);
        float z = 0.0f;
        float approachDot = Vec4Dot(n, ApproachDir);
        if (z < approachDot)
            Vec4ScaleInPlaceSplitNoClobber(n, -1.0f);
        float k = 5.0f;
        if (IsRailSpline != 0)
            k = 15.0f;
        float kphScale = kph2cps(1.0f);
        Vec4ScaleOutCopy(exitVel, n, k * kphScale);
        ExitVel = exitVel;
        if (IsRailSpline != 0)
            z = 5.0f;
        k = z * kphScale;
        ExitVel.z = k;
        return true;
    }
    if (kind == kHM_ExitBalanceCenter) {
        Vec4ScaleOutCopy(n, SplineDir, kph2cps(30.0f));
        ExitVel = n;
        ExitVel.z += kph2cps(15.0f);
        return true;
    }
    return false;
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the handplant state (its first 0xA0 bytes, cHandplantMotionState) to a replay frame.
 *
 * Calls the stream's write virtual (slot 1) with this object and the size 0xA0.
 *
 * @param obj  replay stream to write to (On Tour cReplayFramePtr*)
 */
void cHandplantMotion::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)static_cast<cHandplantMotionState*>(this), 160);
}
#endif

//100%
INCLUDE_ASM("ai/motion/handplantmotion", cHandplantMotion_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the handplant state (its first 0xA0 bytes, cHandplantMotionState) back from a replay frame.
 *
 * Calls the stream's read virtual (slot 2) with this object and the size 0xA0.
 *
 * @param obj  replay stream to read from (On Tour cReplayFramePtr*)
 */
void cHandplantMotion::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)static_cast<cHandplantMotionState*>(this), 160);
}
#endif
