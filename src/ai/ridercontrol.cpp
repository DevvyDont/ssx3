#include "pc_hook.h"
#include "common.h"
#include "minmax.h"
#include "eefpu.h"
#include "vu0.h"
#include "ai/rideranim.h"
#include "ai/riderhandler.h"
#include "bx/math3d.h"
#include "animation/animmodel.h"
#include "ai/ai.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "units.h"
#include "ai/airpredictor.h"
#include "replay/replay.h"
#include "wscript/wscriptman.h"
#include "bx/cubicspline.h"
#include "bx/memory.h"
#include "bx/ps2main.h"

/**
 * Does nothing: the shutdown state handler's update step (slot 3, word 7, of cShutdownHandler_vtbl).
 *
 * cAI_AIStateUpdate runs it every AI tick in the shutdown state.
 */
void cShutdownHandler::OnUpdate(cAI&)
{
}

/**
 * Does nothing: the shutdown state handler's exit step (slot 2, word 5, of cShutdownHandler_vtbl).
 *
 * cAI_AIStateUpdate calls it when the AI leaves the shutdown state.
 */
void cShutdownHandler::OnLoseState(cAI&)
{
}

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_setupLean);
#ifdef SKIP_ASM
static inline float Clamp_3E80(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Sets the target lean and how fast the lean channel slews toward it.
 *
 * Below 694.5 speed (|mVelocity|) the lean is scaled by speed / 694.5. The slew rate is |lean - current| x 12.0 clamped
 * to 0.1 .. 14.0, x 0.756 on surface types 2, 3 and 0xD (mSurfaceType; On Tour kLeanRatePowderDamp), x 1/60. Writes
 * lean channel mSlewed[0]: target (+0x1F8) and rate (+0x1F4). Called by the rider controls (cCruiseControl_update,
 * cBumpControl_update, cPrewindControl_update, ...).
 *
 * @param desLean  the desired lean (the steering input)
 */
void cRider::setupLean(float desLean)
{
    float speedScale = Vec4Length(*(&mVelocity)) / 694.5388f;
    if (speedScale < 1.0f)
        desLean = desLean * speedScale;
    float rawRate = AbsF(desLean - mSlewed[0].cur) * 12.002403f;
    float leanRate = Clamp_3E80(rawRate, 0.1f, 14.001209f);
    int st = mSurfaceType;
    if (st == eST_Snow_Powder || st == eST_Snow_DeepPowder || st == eST_Impassable)
        leanRate = leanRate * 0.756134f;
    mSlewed[0].target = desLean;
    mSlewed[0].rate = leanRate * (1.0f / 60.0f);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_setupRailBalance);
#ifdef SKIP_ASM
static inline float Clamp_3F38(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

/**
 * Sets the target rail balance and how fast it slews toward it.
 *
 * The slew rate is |balance - current| x 7 clamped to 0.1 .. 8, x 1/60. Writes mSlewed[5] (+0x22C): target (+0x234) and
 * rate (+0x230). Called by cRailslideControl_update, cUberGrindControl_update and the board-press, prewind and bump
 * controls.
 *
 * @param desBal  the desired balance (the stick input)
 */
void cRider::setupRailBalance(float desBal)
{
    float rawRate = AbsF(desBal - mSlewed[5].cur) * 7.0f;
    float desRate = Clamp_3F38(rawRate, 0.1f, 8.0f);
    mSlewed[5].target = desBal;
    mSlewed[5].rate = desRate * (1.0f / 60.0f);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_setupCrouchBrake);
#ifdef SKIP_ASM
static inline float Clamp_3F88(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}


// Steering flips when the board points backwards: |dir| within th while tilting back, or dir < -th while tilt < th.
static inline float flipBackwards_3F88(float b, char *vvself, float th)
{
    cRider* vself = (cRider*)vvself;
    cRider* self = (cRider*)vself;
    if (AbsF(self->mSlewed[3].cur) <= th && self->mSlewed[0].cur < 0.0f)
        return -b;
    if (self->mSlewed[3].cur < -th && self->mSlewed[0].cur < th)
        return -b;
    return b;
}

/**
 * Sets the crouch and brake channel targets, releasing one before the other engages.
 *
 * The brake is mSlewed[3] (+0x214: current, rate, target) and the crouch mSlewed[4] (+0x220). A crouch request while
 * still braking first releases the brake (target 0 at 2.5/60), and a brake request while still crouched first releases
 * the crouch (6/60). Otherwise the crouch target is @p desCrouch at rate |delta| x 6/60 (0.6/60 below a 0.1 delta); the brake
 * request is dropped while crouched or moving backward (mVelocity . mGroundForward < 0), its sign follows the board
 * direction (current brake and lean values), and its rate is clamp(|delta|, 0.1, 1) x 2.5/60.
 *
 * @param desCrouch  the desired crouch, 0..1
 * @param desBrake  the desired brake, 0..1
 */
void cRider::setupCrouchBrake(float desCrouch, float desBrake)
{
    if (0.0f < desCrouch && mSlewed[3].cur != 0.0f) {
        mSlewed[3].target = 0.0f;
        mSlewed[3].rate = 0.041662414f;
        return;
    }
    if (0.0f < desBrake && mSlewed[4].cur != 0.0f) {
        mSlewed[4].target = 0.0f;
        mSlewed[4].rate = 0.10000183f;
        return;
    }
    if (0.0f < desCrouch && mSlewed[3].cur != 0.0f) {
        desCrouch = 0.0f;
    }
    float crouchDelta = AbsF(desCrouch - mSlewed[4].cur);
    float crouchRate = (0.1f <= crouchDelta) ? crouchDelta * 0.10000183f : 0.010000183f;
    mSlewed[4].target = desCrouch;
    mSlewed[4].rate = crouchRate;
    if (0.0f < desBrake) {
        if (0.0f < mSlewed[4].cur) {
            desBrake = 0.0f;
        } else if (Vec4Dot(*(&mVelocity), *(&mGroundForward)) < 0.0f) {
            desBrake = 0.0f;
        }
    }
    desBrake = flipBackwards_3F88(desBrake, ((char*)this), 0.1f);
    float brakeDelta = Clamp_3F88(AbsF(desBrake - mSlewed[3].cur), 0.1f, 1.0f);
    mSlewed[3].target = desBrake;
    mSlewed[3].rate = brakeDelta * 0.041662414f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_setupBoostWarp);
#ifdef SKIP_ASM
extern "C" int cAudioInterface_bxAudio();
extern "C" void cSSXAudio_TurboOn(int mgr, char* rider, bool b);
extern "C" void cSSXAudio_TurboDeny(int mgr, char* rider);
extern "C" void cSSXAudio_TurboOff(int mgr, char* rider);

/**
 * Handles the boost button: starts, sustains or denies a boost and burns the boost bar.
 *
 * A press sends cheat input 0 (cCheatFX_setCheatInput on the handler's +0xD20). While held with boost in the bar
 * (+0x2F8 > 0): with no boost active (mBoostStrength == 0) it sets the strength from the bar (> 2/3: 1.0, > 1/3: 0.625,
 * else 0.25) and starts the turbo sound (cSSXAudio_TurboOn, On Tour TurboOn); the bar burns 0.0015068 per tick unless
 * mPowerUpBoostTimer is running, mBoostMode is 0 or mUberLevel >= 10. A press with an empty bar plays
 * cSSXAudio_TurboDeny. In every other case an active boost is stopped (cSSXAudio_TurboOff, On Tour TurboOff) and
 * mBoostStrength cleared.
 *
 * @param isHeld  nonzero while the boost button is held
 * @param isPressed  nonzero on the frame the boost button is pressed
 */
void cRider::setupBoostWarp(bool isHeld, bool isPressed)
{
    if (isPressed) mRiderHandler->setCheatInput(0);
    if (isHeld) {
        if (BoostPowerBar > 0.0f) {
            if (mBoostStrength == 0.0f) {
                float x = BoostPowerBar;
                if (x > 2.0f / 3.0f) mBoostStrength = 1.0f;
                else if (x > 1.0f / 3.0f) mBoostStrength = 0.625f;
                else mBoostStrength = 0.25f;
                cSSXAudio_TurboOn(cAudioInterface_bxAudio(), ((char*)this), isPressed);
            }
            if (mPowerUpBoostTimer == 0.0f && mBoostMode != 0 && mUberLevel < 10) {
                BoostPowerBar -= 0.0015067994f;
            }
            return;
        }
        if (isPressed) cSSXAudio_TurboDeny(cAudioInterface_bxAudio(), ((char*)this));
    }
    if (mBoostStrength > 0.0f) cSSXAudio_TurboOff(cAudioInterface_bxAudio(), ((char*)this));
    mBoostStrength = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_applyJumpPop);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cReplay_eventJump(int a, int b, void* c);
extern void* cWScriptMan_TheWScriptMan;

// 4-float vector with a component constructor.
struct sV4_4298 {
    float x, y, z, w;
    sV4_4298() {}
    sV4_4298(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

extern sV4_4298 t4vect_XAxis_4298 __asm__("t4vect_XAxis");
extern sV4_4298 t4vect_ZAxis_4298 __asm__("t4vect_ZAxis");

// PORT: PS2-only VU0 inline asm (4-component vector length).
static inline float Len_4298(const sV4_4298& v)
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

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float Dot_4298(const sV4_4298& a, const sV4_4298& b)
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

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline sV4_4298 Scale_4298(const sV4_4298& v, float s)
{
#if EE_INLINE_ASM
    sV4_4298 r;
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
    sV4_4298 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (in-place vector times scalar).
static inline void ScaleEq_4298(sV4_4298& v, float s)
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

// PORT: PS2-only VU0 inline asm (in-place vector divided by scalar). Assembled in noreorder mode: retail
// leaves the final sqc2 out of a following branch delay slot (as btAddEq in visualfx/boardtrailfx).
static inline void DivEq_4298(sV4_4298& v, float s)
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
        ".set push\n"
        ".set noreorder\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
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

// PORT: PS2-only VU0 inline asm (vector add).
static inline sV4_4298 Add_4298(const sV4_4298& a, const sV4_4298& b)
{
#if EE_INLINE_ASM
    sV4_4298 r;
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
    sV4_4298 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a += b).
static inline void AddEq_4298(sV4_4298& a, const sV4_4298& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (vector subtract).
static inline sV4_4298 Sub_4298(const sV4_4298& a, const sV4_4298& b)
{
#if EE_INLINE_ASM
    sV4_4298 r;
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
    sV4_4298 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    r.w = a.w - b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a -= b).
static inline void SubEq_4298(sV4_4298& a, const sV4_4298& b)
{
#if EE_INLINE_ASM
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(a)
        : "m"(a), "m"(b)
        : "memory");
#else
    a.x -= b.x;
    a.y -= b.y;
    a.z -= b.z;
    a.w -= b.w;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (cross product, w = 0). The first operand is "o" (offsettable): a global
// operand is then addressed through a base register (lui; addiu; lqc2 0($r)) as in retail.
static inline sV4_4298 Cross_4298(const sV4_4298& a, const sV4_4298& b)
{
#if EE_INLINE_ASM
    sV4_4298 r;
    __asm__(
        "lqc2      $vf4, %1\n"
        "lqc2      $vf5, %2\n"
        "vopmula.xyz ACC, $vf4, $vf5\n"
        "vopmsub.xyz $vf6, $vf5, $vf4\n"
        "vsub.w    $vf6, $vf6, $vf6\n"
        "sqc2      $vf6, %0\n"
        : "=m"(r)
        : "o"(a), "m"(b)
        : "memory");
    return r;
#else
    sV4_4298 r;
    r.x = a.y * b.z - b.y * a.z;
    r.y = a.z * b.x - b.z * a.x;
    r.z = a.x * b.y - b.x * a.y;
    r.w = 0.0f;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline sV4_4298 Normalize_4298(const sV4_4298& v)
{
#if EE_INLINE_ASM
    sV4_4298 r;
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
    sV4_4298 r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

static inline float Clamp_4298(float v, float lo, float hi)
{
    return (v >= lo) ? MinOf(v, hi) : lo;
}

static inline sV4_4298 Up_4298(cRider* r) { return *(sV4_4298*)&r->mMatrix.row[2]; }
// retail reads SurfaceFlags signed (lh)
static inline int Flags_4298(cRider* r) { return *(short*)&r->SurfaceFlags; }

#define VEL_4298 (*(sV4_4298*)&this->mVelocity)

/**
 * Adds a jump's pop to the rider's mVelocity and reports the takeoff.
 *
 * A negative @p speedFactor (the resolve routines pass -1) sets the ground motion's AITickOnLoseFocus to -1 and uses a
 * fixed pop of 0.1634; otherwise the pop is speedFactor squared times a speed-dependent amount, clamped to
 * 361.2..708.4. In motion state 4 the pop goes along the up axis (mMatrix.row[2]). Otherwise it goes along
 * normalized (mGroundNormal + 0.2 * mGroundForward), unless the slope term (mGroundNormal.z between cos 50 and cos 70
 * degrees), mGroundForward.z and the vertical speed are all non-negative: then the velocity turns towards the side
 * direction (blend up to 0.95, by the side vector's z between sin 0 and sin 20 degrees) and half the pop is added. It
 * reports the jump (cReplay_eventJump, cWScriptMan_eventJump) and adds cRiderMetrix_evTakeoff's boost
 * (cRider_flagEventBoostPowerUp).
 *
 * After that: on steep ground the part of the change that opposes the old horizontal velocity is taken back, scaled in
 * between 0.5 and 0.7 of the top speed (TerminalVelocity). The flat heading of LastGroundNormal (t4vect_XAxis when
 * zero) goes to HalfPipeNormal; when the slope LastGroundNormal.z is within 0.05 of 0 the velocity loses its heading
 * part, mPosition moves 4 along it and, without surface flag 0x20 (SurfaceFlags), the velocity is scaled by 0.8. The
 * speed is capped at TerminalVelocity and, for a nonnegative factor with mGroundMaterial outside 11-13, scaled by 0.694
 * rising to 1 over the time since the ground motion gained focus. Last it stores a side-speed value in VerticalJump
 * and whether @p speedFactor is positive in DidPop.
 *
 * @param speedFactor  the jump strength, 0 to 1, or negative for a fixed small pop
 */
// Applies the rider's push (speedFactor in [0, 1]; negative = no push) and the slope/heading corrections.
void cRider::applyJumpPop(float speedFactor)
{
    int steered = 0;
    float speed = Len_4298(VEL_4298);
    sV4_4298 oldVel = VEL_4298;
    float push;
    if (speedFactor < 0.0f) {
        mRiderHandler->AITickOnLoseFocus = -1;
        push = 0.16339834f;
    } else {
        push = speedFactor * speedFactor;
        push *= speed < 972.18085f ? speed * 0.35714668f + 361.20312f : 708.41425f;
        push = Clamp_4298(push, 361.20312f, 708.41425f);
    }
    float lo = fCos(deg2rad(50.0f));
    float hi = fCos(deg2rad(70.0f));
    if (getMotionState() == MS_Railslide) {
        AddEq_4298(VEL_4298, Scale_4298(Up_4298(this), push));
    } else {
        float tParam = (mGroundNormal.z - lo) * (1.0f / (hi - lo));
        sV4_4298 dir = Normalize_4298(Add_4298(*(sV4_4298*)&mGroundNormal,
                                               Scale_4298(*(sV4_4298*)&mGroundForward, 0.2f)));
        if (mGroundForward.z < 0.0f || tParam < 0.0f || mVelocity.z < 0.0f) {
            AddEq_4298(VEL_4298, Scale_4298(dir, push));
        } else {
            sV4_4298 flat = Normalize_4298(sV4_4298(mGroundNormal.x, mGroundNormal.y, 0.0f, 0.0f));
            sV4_4298 side = Normalize_4298(
                Sub_4298(*(sV4_4298*)&mGroundForward,
                         Scale_4298(flat, Dot_4298(*(sV4_4298*)&mGroundForward, flat))));
            sV4_4298 vdir = Normalize_4298(Sub_4298(VEL_4298, Scale_4298(flat, Dot_4298(VEL_4298, flat))));
            float sinLow = fSin(0.0f);
            float sinHigh = fSin(deg2rad(20.0f));
            float sideBlend = tParam * (side.z - sinLow) * (1.0f / (sinHigh - sinLow));
            sideBlend = Clamp_4298(sideBlend, 0.0f, 0.95f);
            steered = 1;
            dir = Normalize_4298(Add_4298(Scale_4298(dir, 1.0f - sideBlend), Scale_4298(side, sideBlend)));
            VEL_4298 = Add_4298(Add_4298(Scale_4298(VEL_4298, 1.0f - sideBlend), Scale_4298(vdir, sideBlend * speed)), Scale_4298(Scale_4298(dir, push), 0.5f));
        }
    }
    cReplay_eventJump((int)SSXApp->Game->Replay, mAIIndex, &mMetrix->Totals);
    ((cWScriptMan*)cWScriptMan_TheWScriptMan)->eventJump();
    flagEventBoostPowerUp(1, mMetrix->evTakeoff(IsRidingFakie != IsGoofyStance, steered));
    if (mGroundNormal.z > hi + 0.02f) {
        sV4_4298 dv = Sub_4298(VEL_4298, oldVel);
        sV4_4298 ov = oldVel;
        ov.z = 0.0f;
        dv.z = 0.0f;
        if (Dot_4298(ov, dv) < 0.0f) {
            float slowSpeed = TerminalVelocity * 0.5f;
            float fastSpeed = TerminalVelocity * 0.7f;
            float k;
            if (slowSpeed <= speed) {
                if (speed <= fastSpeed)
                    k = (speed - slowSpeed) / (fastSpeed - slowSpeed);
                else
                    k = 1.0f;
            } else {
                k = 0.0f;
            }
            SubEq_4298(VEL_4298, Scale_4298(dv, k));
        }
    }
    float slope = LastGroundNormal.z;
    sV4_4298 headingDir = *(sV4_4298*)&LastGroundNormal;
    headingDir.z = 0.0f;
    if (AbsF(headingDir.x) > 0.0f || AbsF(headingDir.y) > 0.0f)
        DivEq_4298(headingDir, Len_4298(headingDir));
    else
        headingDir = t4vect_XAxis_4298;
    *(sV4_4298*)&HalfPipeNormal = headingDir;
    if (slope < 0.05f && slope > -0.05f) {
        sV4_4298 lat = Scale_4298(headingDir, Dot_4298(VEL_4298, headingDir) / Dot_4298(headingDir, headingDir));
        SubEq_4298(VEL_4298, lat);
        AddEq_4298(*(sV4_4298*)&mPosition, Scale_4298(headingDir, 4.0f));
        if (!(Flags_4298(this) & 0x20))
            ScaleEq_4298(VEL_4298, 0.7999756f);
    }
    float len = Len_4298(VEL_4298);
    if (TerminalVelocity < len)
        ScaleEq_4298(VEL_4298, TerminalVelocity / len);
    if (speedFactor >= 0.0f && (mGroundMaterial < 11 || mGroundMaterial > 13) &&
        !PC_HOOK_HANDLED(takeoff_damping, this)) {
        float tParam = (float)(AITick() - mRiderHandler->AITickOnGainFocus) * (1.0f / 60.0f);
        float k;
        if (tParam <= 0.53888726f) {
            k = 0.69398826f;
        } else {
            float rampUp = MinOf((tParam - 0.53888726f) * 1.2326726f, 1.0f);
            k = rampUp + (1.0f - rampUp) * 0.69398826f;
        }
        ScaleEq_4298(VEL_4298, k);
    }
    sV4_4298 velCross = Cross_4298(t4vect_ZAxis_4298, VEL_4298);
    float cl = Len_4298(velCross);
    if (cl > 0.0f) {
        ScaleEq_4298(velCross, 1.0f / cl);
        sV4_4298 side = Cross_4298(velCross, *(sV4_4298*)&mGroundNormal);
        VerticalJump = Dot_4298(VEL_4298, *(sV4_4298*)&mGroundNormal) * Len_4298(side);
    } else {
        VerticalJump = 0.0f;
    }
    DidPop = speedFactor > 0.0f;
}

#undef VEL_4298
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_isChangeFakieGround);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
struct Q_4CC0 {
    float x, y, z, w;
    Q_4CC0() {}
    Q_4CC0(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

struct V3_4CC0 {
    float x, y, z;
    V3_4CC0() {}
    V3_4CC0(float ax, float ay, float az) { x = ax; y = ay; z = az; }
} __attribute__((aligned(16)));

static inline V3_4CC0 Vec3Of_4CC0(t4Vector v)
{
    return V3_4CC0(v.x, v.y, v.z);
}

static inline Q_4CC0 Make_4CC0(const V3_4CC0& t)
{
    return Q_4CC0(t.x, t.y, t.z, 0.0f);
}


// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4Vector QuatMul_4CC0(const Q_4CC0& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}


/**
 * Switches the rider to fakie (or back) when it slides backward on the ground.
 *
 * Only while not braking (brake channel mSlewed[3] current == 0) and moving backward faster than 111.1 along
 * mGroundForward (+0x3A0): it turns mRotation 180 degrees about the up axis (mMatrix row 2 as a pure quaternion), re-
 * derives the orientation (cRider_updateOrientationImplicit) and flips the stance (cRider_doChangeFakie, doChangeFakie).
 *
 * @param vrider  the rider (this)
 * @return true when the rider switched
 */
extern "C" bool cRider_isChangeFakieGround(char* vrider)
{
    cRider* rider = (cRider*)vrider;
    float k = kph2cps(4.0f);
    if (rider->mSlewed[3].cur != 0.0f) {
        return false;
    }
    float fwdSpeed = Vec4Dot(rider->mVelocity, rider->mGroundForward);
    if (-k < fwdSpeed) {
        return false;
    }
    rider->mRotation = QuatMul_4CC0(Make_4CC0(Vec3Of_4CC0(rider->mMatrix.row[2])), rider->mRotation);
    rider->updateOrientationImplicit();
    rider->doChangeFakie();
    return true;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_isChangeFakieAir);
#ifdef SKIP_ASM
extern "C" void cRider_updateOrientationImplicit(cRider* self);
extern "C" void cRider_doChangeFakie(cRider* s);
extern "C" void cAirPredictor_startLaunchIntoAir(cAirPredictor* ap, t4Vector* pos, t4Vector* vel, float t);
extern float D_004A0EA8[];
extern t4Vector t4vect_Origin_4DB8 __asm__("t4vect_Origin");

// PORT: PS2-only VU0 inline asm (4-component dot product).
static inline float Dot_4DB8(const t4Vector& a, const t4Vector& b)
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

// PORT: PS2-only VU0 inline asm (vector times scalar).
static inline t4Vector Scale_4DB8(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (a - b).
static inline t4Vector Sub_4DB8(const t4Vector& a, const t4Vector& b)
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

// PORT: PS2-only VU0 inline asm (a - b, b an offsettable memory operand).
static inline t4Vector SubO_4DB8(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
    __asm__(
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vsub.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        : "=m"(r)
        : "m"(a), "o"(b)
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

// PORT: PS2-only VU0 inline asm (normalize via rsqrt).
static inline t4Vector Normalize_4DB8(const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r;
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v rotated by quaternion q).
static inline t4Vector Rot_4DB8(const t4Vector& q, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4Vector r;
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
    t4Vector r;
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

// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void AddEq_4DB8(t4Vector& dst, const t4Vector& b)
{
#if EE_INLINE_ASM
    __asm__(
        ".set push\n"
        ".set noreorder\n"
        "lqc2      $vf3, %1\n"
        "lqc2      $vf4, %2\n"
        "vadd.xyzw $vf5, $vf3, $vf4\n"
        "sqc2      $vf5, %0\n"
        ".set pop\n"
        : "=m"(dst)
        : "m"(dst), "m"(b)
        : "memory");
#else
    dst.x += b.x;
    dst.y += b.y;
    dst.z += b.z;
    dst.w += b.w;
#endif /* EE_INLINE_ASM */
}

// A vector built in place from four floats (the original used a vector type with a ctor).
struct sV4_4DB8 : t4Vector {
    sV4_4DB8(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
};

/**
 * Switches the rider's stance on landing when it comes down backward.
 *
 * Only while the air predictor's state (+0xAC) is 1 or 3. The landing normal and velocity come from the predictor
 * (+0x20, +0x10), or are unk_180 and mVelocity when the landing surface (SSXApp game SurfPropCache entry, 0xB0 bytes)
 * is type 0x12 or has +0x44 set. The landing must face up along unk_180, the forward speed (unk_170 . mVelocity) must
 * be <= 277.8 and unk_170 . normal <= 0.9, and the rider's forward direction projected on the landing plane must point
 * against the velocity (<= D_004A0EA8[0]). Then mPosition moves by twice the hip bone's horizontal offset (rotated by
 * mRotation), the orientation is re-derived (cRider_updateOrientationImplicit), the stance flips (cRider_doChangeFakie) and
 * the air predictor relaunches (cAirPredictor_startLaunchIntoAir, 3333.3).
 *
 * @param rider  the rider (this)
 * @return 1 when the rider switched, else 0
 */
// FAKEMATCH: variable reuse: one `char* s` holds rider->mAirPredictor and then its state word (s = (char*)*(int*)(s + 0xAC);
// compared with (char*)1 / (char*)3), so the pointer and the state share one pseudo; plain form 98.94%. Byte-identical and
// behaves like the plain form; landed marked under the 2026-11-14 ruling (portable, behaviour-preserving steering only);
// replace it when an honest spelling matches.
extern "C" int cRider_isChangeFakieAir(cRider* rider)
{
    int ok = 0;
    char* airState = (char*)rider->mAirPredictor;
    airState = (char*)*(int*)(airState + 0xAC);
    if (airState == (char*)1 || airState == (char*)3) {
        ok = 1;
    }
    if (!ok) {
        return 0;
    }
    char* ap = (char*)rider->mAirPredictor;
    int n = *(int*)(ap + 0x90);
    char* tbl = (char*)SSXApp->Game->SurfPropCache + n * 0xB0;
    t4Vector dir;
    t4Vector vel;
    t4Vector up = rider->RiderRoot.row[2];
    if (n == 18 || *(int*)(tbl + 0x44) != 0) {
        dir = up;
        vel = rider->mVelocity;
    } else {
        dir = *(t4Vector*)(ap + 0x20);
        vel = *(t4Vector*)(ap + 0x10);
    }
    if (Dot_4DB8(up, dir) < 0.0f) {
        return 0;
    }
    t4Vector front = rider->RiderRoot.row[1];
    float frontDot = Dot_4DB8(front, rider->mVelocity);
    if (frontDot > 277.77777099609375f) {
        return 0;
    }
    frontDot = Dot_4DB8(front, dir);
    if (frontDot > 0.8999999761581421f) {
        return 0;
    }
    t4Vector side = Normalize_4DB8(Sub_4DB8(front, Scale_4DB8(dir, frontDot)));
    vel = Normalize_4DB8(Sub_4DB8(vel, Scale_4DB8(dir, Dot_4DB8(vel, dir))));
    if (Dot_4DB8(side, vel) > D_004A0EA8[0]) {
        return 0;
    }
    cAnimModel* animModel = rider->mAnimModel;
    float* hipBone = (float*)((rider->mBoneHips << 4) + (int)animModel->localPos);
    {
        const t4Vector& origin = t4vect_Origin_4DB8;
        t4Vector off = SubO_4DB8(sV4_4DB8(hipBone[0] * animModel->ScaleVect.x, hipBone[1] * animModel->ScaleVect.y,
                                         hipBone[2] * animModel->ScaleVect.z, hipBone[3] * animModel->ScaleVect.w),
                                origin);
        off.z = 0.0f;
        AddEq_4DB8(rider->mPosition, Rot_4DB8(rider->mRotation, Scale_4DB8(off, 2.0f)));
    }
    cRider_updateOrientationImplicit(rider);
    cRider_doChangeFakie(rider);
    cAirPredictor_startLaunchIntoAir(rider->mAirPredictor, &rider->mPosition, &rider->mVelocity, 3333.33349609375f);
    return 1;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_doChangeFakie);
#ifdef SKIP_ASM
struct Q_5168 {
    float x, y, z, w;
    Q_5168() {}
    Q_5168(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

extern Q_5168 t4vect_Origin_view __asm__("t4vect_Origin");
extern Q_5168 t4vect_ZAxis_view __asm__("t4vect_ZAxis");

static inline Q_5168 AxisAngle_5168(const Q_5168& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return Q_5168(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline void SetHeading_5168(cRiderAnim* a, float angle)
{
    *(Q_5168*)&a->OrientationOffset.P = t4vect_Origin_view;
    *(Q_5168*)&a->OrientationOffset.Q = AxisAngle_5168(t4vect_ZAxis_view, -angle);
}

/**
 * Flips the rider between regular and fakie.
 *
 * Toggles the fakie flag at +0x320 (IsRidingFakie; On Tour IsRidingFakie), turns the animation heading by pi
 * (cRiderAnimBase_changeHeadingOffset on mRiderAnim) and resets its heading pose (+0x30 = t4vect_Origin, +0x40 = a pi
 * turn about t4vect_ZAxis when fakie, none otherwise), copies the flag to mRiderAnim +0x18, negates mGroundForward
 * (+0x3A0) and mGroundSide (+0x3B0), and negates the current and target values of slewed channels 0 (lean), 1, 2, 3
 * (brake) and 12 (+0x280).
 *
 */
void cRider::doChangeFakie()
{
    IsRidingFakie ^= 1;
    mRiderAnim->changeHeadingOffset(3.1415927f);
    if (IsRidingFakie) {
        SetHeading_5168(mRiderAnim, 3.1415927f);
    } else {
        SetHeading_5168(mRiderAnim, 0.0f);
    }
    mRiderAnim->IsFlipped = IsRidingFakie;
    mGroundForward = Vec4Scale(mGroundForward, -1.0f);
    mGroundSide = Vec4Scale(mGroundSide, -1.0f);
    mSlewed[0].cur = -mSlewed[0].cur;
    mSlewed[0].target = -mSlewed[0].target;
    mSlewed[3].cur = -mSlewed[3].cur;
    mSlewed[3].target = -mSlewed[3].target;
    mSlewed[2].cur = -mSlewed[2].cur;
    mSlewed[2].target = -mSlewed[2].target;
    mSlewed[1].cur = -mSlewed[1].cur;
    mSlewed[1].target = -mSlewed[1].target;
    mSlewed[12].cur = -mSlewed[12].cur;
    mSlewed[12].target = -mSlewed[12].target;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_doRailslideModeOrientation);
#ifdef SKIP_ASM
struct V3_5358 {
    float x, y, z;
    V3_5358() {}
    V3_5358(t4Vector v) { x = v.x; y = v.y; z = v.z; }
};

struct Q_5358 {
    float x, y, z, w;
    Q_5358() {}
    Q_5358(const V3_5358& v, float aw) { x = v.x; y = v.y; z = v.z; w = aw; }
} __attribute__((aligned(16)));

// cRider::rotateOrientation reads its axis through a t4Vector*. The PS2 passes a 16-byte vector by value as the address
// of a caller-made copy, which is what the definition reads; on the host it travels on the stack, so the host passes
// the copy's address itself.
#ifdef HOST
static inline void cRider_rotateOrientation_5358(void* self, Q_5168 dir, float angle)
{
    ((cRider*)self)->rotateOrientation(*(t4Vector*)&dir, angle);
}
#else
extern "C" void cRider_rotateOrientation_5358(void* self, Q_5168 dir, float angle) __asm__("cRider_rotateOrientation");
#endif /* HOST */
// PORT: the unit defines cRider_verifyRailslideModeDEBUG with no parameters; this caller passes the rider.
extern "C" void cRider_verifyRailslideModeDEBUG_5358(void* self) __asm__("cRider_verifyRailslideModeDEBUG");

// PORT: PS2-only VU0 macro-mode asm (quaternion product a * b).
static inline t4Vector QuatMul_5358(const Q_5358& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4Vector r;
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
        : "m"(a), "m"(b));
    return r;
#else
    t4Vector r;
    r.x = a.x * b.w + b.x * a.w + (a.y * b.z - b.y * a.z);
    r.y = a.y * b.w + b.y * a.w + (a.z * b.x - b.z * a.x);
    r.z = a.z * b.w + b.z * a.w + (a.x * b.y - b.x * a.y);
    r.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Turns the rider to suit its rail-slide style, then refreshes its orientation.
 *
 * Styles 1 and 2 need a stance: the rider half-turns when its current stance (IsRidingFakie) disagrees. Other
 * styles
 * half-turn back when needed, then turn the rider and its animation heading a quarter turn (+90 degrees for
 * style 4, else -90).
 */
void cRider::doRailslideModeOrientation()
{
    // Half turn about the up axis (quaternion (up, 0)) whenever the landing state disagrees with the stance flag.
    int state = RailslideMode;
    if (state == kRSM_Fakie) {
        if (IsRidingFakie == 0) {
            mRotation = QuatMul_5358(Q_5358(V3_5358(mMatrix.row[2]), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
    } else if (state == kRSM_Riding) {
        if (IsRidingFakie != 0) {
            mRotation = QuatMul_5358(Q_5358(V3_5358(mMatrix.row[2]), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
    } else {
        if (IsRidingFakie != 0) {
            mRotation = QuatMul_5358(Q_5358(V3_5358(mMatrix.row[2]), 0.0f), mRotation);
            updateOrientationImplicit();
            doChangeFakie();
        }
        if (RailslideMode == kRSM_BS) {
            cRider_rotateOrientation_5358(this, *(Q_5168*)&mMatrix.row[2], 1.5707964f);
            mRiderAnim->changeHeadingOffset(1.5707964f);
            SetHeading_5168(mRiderAnim, 1.5707964f);
        } else {
            cRider_rotateOrientation_5358(this, *(Q_5168*)&mMatrix.row[2], -1.5707964f);
            mRiderAnim->changeHeadingOffset(-1.5707964f);
            SetHeading_5168(mRiderAnim, -1.5707964f);
        }
    }
    cRider_verifyRailslideModeDEBUG_5358(this);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_undoRailslideModeOrientation);
#ifdef SKIP_ASM
struct Q_5640 {
    float x, y, z, w;
    Q_5640() {}
    Q_5640(float ax, float ay, float az, float aw) { x = ax; y = ay; z = az; w = aw; }
} __attribute__((aligned(16)));

// cRider::rotateOrientation reads its axis through a t4Vector*. The PS2 passes a 16-byte vector by value as the address
// of a caller-made copy, which is what the definition reads; on the host it travels on the stack, so the host passes
// the copy's address itself.
#ifdef HOST
extern "C" void cRider_rotateOrientation(void* self, t4Vector* dir, float angle);
static inline void cRider_rotateOrientation(void* self, t4Vector dir, float angle)
{
    ((cRider*)self)->rotateOrientation(dir, angle);
}
#else
extern "C" void cRider_rotateOrientation(void* self, t4Vector dir, float angle);
#endif /* HOST */
// PORT: the unit defines cRider_verifyRailslideModeDEBUG with no parameters; this caller passes the rider.
extern "C" void cRider_verifyRailslideModeDEBUG_p(void* self) __asm__("cRider_verifyRailslideModeDEBUG");
extern Q_5640 t4vect_Origin_5640 __asm__("t4vect_Origin");
extern Q_5640 t4vect_ZAxis_5640 __asm__("t4vect_ZAxis");

static inline Q_5640 AxisAngle_5640(const Q_5640& axis, float angle)
{
    float s, c;
    fSinCos(&s, &c, angle * 0.5f);
    return Q_5640(s * axis.x, s * axis.y, s * axis.z, c);
}

static inline void SetHeading_5640(cRiderAnim* a, float angle)
{
    *(Q_5640*)&a->OrientationOffset.P = t4vect_Origin_5640;
    *(Q_5640*)&a->OrientationOffset.Q = AxisAngle_5640(t4vect_ZAxis_5640, -angle);
}

/**
 * Undoes the sideways rail-slide orientation when the rider leaves a rail.
 *
 * Nothing to do while the rail-slide mode (RailslideMode, +0x328; On Tour RailslideMode) is 0. In the air (motion state 1)
 * modes 3 and 4 reset the animation heading, and it plays 0x11A (mode 3), 0x115 (mode 4) or 0x10C (other modes). On the
 * ground (motion state 0) modes 3 and 4 turn the rider back by +-90 degrees about the up axis (cRider_rotateOrientation
 * and cRiderAnimBase_changeHeadingOffset) and reset the heading, then it plays 5. Finally the mode is cleared and
 * cRider_verifyRailslideModeDEBUG runs (an empty stub: On Tour verifyRailslideModeDEBUG).
 */
// Finishes a pending turn-around request (state 3 = left, 4 = right) of the rider.
void cRider::undoRailslideModeOrientation()
{
    if (RailslideMode == kRSM_None)
        return;
    if (getMotionState() == MS_Air) {
        if (RailslideMode == kRSM_FS || RailslideMode == kRSM_BS)
            SetHeading_5640(mRiderAnim, 0.0f);
        if (RailslideMode == kRSM_FS)
            mRiderAnim->play(282, false, -1.0f);
        else if (RailslideMode == kRSM_BS)
            mRiderAnim->play(277, false, -1.0f);
        else
            mRiderAnim->play(268, false, -1.0f);
    } else if (getMotionState() == MS_Ground) {
        if (RailslideMode == kRSM_FS) {
            cRider_rotateOrientation(((char*)this), mMatrix.row[2], 1.5707964f);
            mRiderAnim->changeHeadingOffset(1.5707964f);
            SetHeading_5640(mRiderAnim, 0.0f);
        } else if (RailslideMode == kRSM_BS) {
            cRider_rotateOrientation(((char*)this), mMatrix.row[2], -1.5707964f);
            mRiderAnim->changeHeadingOffset(-1.5707964f);
            SetHeading_5640(mRiderAnim, 0.0f);
        }
        mRiderAnim->play(5, false, -1.0f);
    }
    RailslideMode = 0;
    cRider_verifyRailslideModeDEBUG_p((char*)this);
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_snapAxisIncrement);
#ifdef SKIP_ASM
static inline float Atan2_58B8(float y, float x)
{
    if (x == 0.0f)
    {
        if (y == 0.0f)
            return y;
        if (y >= 0.0f)
            return 1.5707964f;
        return -1.5707964f;
    }
    float a = func_0031C228(y / x);
    if (x < 0.0f)
    {
        if (y > 0.0f)
            a += 3.1415927f;
        else
            a -= 3.1415927f;
    }
    return a;
}

static inline float Clamp_58B8(float v, float lo, float hi)
{
    return v >= lo ? MinOf(v, hi) : lo;
}

/**
 * Snaps a two-axis stick input to the nearest multiple of an angle step, keeping its length.
 *
 * Components within @p eps of 0 are zeroed first, and a zero vector is left alone. Otherwise the angle atan2(y, x) is
 * rounded to the nearest multiple of @p step and the vector rebuilt from it with the same length (fSinCos
 * sin/cos), each component clamped to -1 .. 1 and zeroed below 0.001. cPrewindControl_update and cSpinControl_update
 * call it with a pi/4 step.
 *
 * @param y  in/out: the vertical axis value
 * @param x  in/out: the horizontal axis value
 * @param step  the angle increment in radians (On Tour rad)
 * @param eps  the dead zone (On Tour deadZone)
 */
void cRider::snapAxisIncrement(float& y, float& x, float step, float eps)
{
    float px, py, len, ang, steps, rounded;
    float sc[2];
    if (AbsF(x) <= eps) x = 0.0f;
    if (AbsF(y) <= eps) y = 0.0f;
    px = x;
    py = y;
    len = SqrtF(px * px + py * py);
    if (len == 0.0f) return;
    ang = Atan2_58B8(py, px);
    steps = ang / step;
    if (ang < 0.0f) rounded = steps + -0.5f;
    else rounded = steps + 0.5f;
    fSinCos(&sc[0], &sc[1], (float)(int)rounded * step);
    x = Clamp_58B8(sc[1] * len, -1.0f, 1.0f);
    y = Clamp_58B8(sc[0] * len, -1.0f, 1.0f);
    if (__builtin_fabsf(x) < 0.001f) x = 0.0f;
    if (__builtin_fabsf(y) < 0.001f) y = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_getStartGateKneeOffset);
#ifdef SKIP_ASM
extern "C" int cBE_getBE();
extern "C" int cBE_getInterface__Fv(int, int);
extern "C" float cBECharacterInterface_getScale(int, int);

/**
 * Returns how far the rider crouches at the start gate, from its character's model scale (75 - 90 x scale).
 *
 * @return the knee offset
 */
float cRider::getStartGateKneeOffset()
{
    return (cBECharacterInterface_getScale(cBE_getInterface__Fv(cBE_getBE(), 2), (mAIIndex)) * -90.0f) + 75.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_getStartGateHorizOffset);
#ifdef SKIP_ASM
/**
 * Returns how far the rider's start position moves forward for its character's size.
 *
 * The value is the character's scale (cBECharacterInterface_getScale on BE interface 2, for the rider's +0x86C) times
 * 90, minus 90. cRider_putAtDropOffBC, cRider_initPath and cRider_DoInSeqAnimUpdate add it along the rider's front.
 *
 * @return the offset (0 at scale 1)
 */
float cRider::getStartGateHorizOffset()
{
    return (cBECharacterInterface_getScale(cBE_getInterface__Fv(cBE_getBE(), 2), (mAIIndex)) * 90.0f) - 90.0f;
}
#endif

//100%
INCLUDE_ASM("ai/ridercontrol", cRider_checkForReaction);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
extern "C" void cSSXAudio_SpeakCheer(int snd, void* rider, int side);

/**
 * Plays a queued reaction animation (cheer or sulk) and clears the reaction.
 *
 * The pending reaction is the type at +0x358 (header ReactionEventType; On Tour ReactionEventType: 1 Pos, 2 UberPos, 3
 * EarnComboPos, 4 Neg, 5 UberOn, 6 UberOff) flagged at the AI tick at +0x354 (header ReactionEventTick; On Tour
 * ReactionEventTick). Nothing happens while channel 2's animation category is 5 or 10 or channel 1 plays anything.
 * Within 180 ticks of the flag it plays 0x13B for types 1 .. 3 (with the animation filter at +0x8C8 for that play;
 * types 1 and 2 also cue cSSXAudio_SpeakCheer), 0x13A for type 4, and 0x13E for types 5 and 6 when |mSlewed[1].cur| < 0.75 and
 * the control state is 0. The reaction is then cleared (type 0, tick -1), also when it is older than 180 ticks.
 */
void cRider::checkForReaction()
{
    if (ReactionEventType == kREACT_None) {
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Bobble) {
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(1) != 0) {
        return;
    }
    if (mRiderAnim->getCurrentAnimCategory(2) == kANCAT_Land) {
        return;
    }
    int delTick = AITick() - ReactionEventTick;
    if (delTick < 180) {
        if (delTick < 0) {
            return;
        }
        switch (ReactionEventType) {
        case kREACT_Pos:
            mRiderAnim->GraftMask = GraftFromUpperSpine;
            mRiderAnim->play(315, false, -1.0f);
            mRiderAnim->GraftMask = -1;
            cSSXAudio_SpeakCheer(cAudioInterface_bxAudio(), ((char*)this), 0);
            break;
        case kREACT_UberPos:
            mRiderAnim->GraftMask = GraftFromUpperSpine;
            mRiderAnim->play(315, false, -1.0f);
            mRiderAnim->GraftMask = -1;
            cSSXAudio_SpeakCheer(cAudioInterface_bxAudio(), ((char*)this), 1);
            break;
        case kREACT_EarnComboPos:
            mRiderAnim->GraftMask = GraftFromUpperSpine;
            mRiderAnim->play(315, false, -1.0f);
            mRiderAnim->GraftMask = -1;
            break;
        case kREACT_Neg:
            mRiderAnim->GraftMask = GraftFromUpperSpine;
            mRiderAnim->play(314, false, -1.0f);
            mRiderAnim->GraftMask = -1;
            break;
        case kREACT_UberOn:
        case kREACT_UberOff:
            if (AbsF(mSlewed[1].cur) < 0.75f && getControlState() == 0) {
                mRiderAnim->play(318, false, -1.0f);
            }
            break;
        }
    }
    ReactionEventType = kREACT_None;
    ReactionEventTick = -1;
}
#endif
