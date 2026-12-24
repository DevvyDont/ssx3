#include "vtable.h"
#include "common.h"
#include "minmax.h"
#include "vu0.h"
#include "visualfx/transitionman.h"
#include "bx/appman.h"
#include "bx/execman.h"
#include "bx/math3d.h"
#include "render/graphicsman.h"
#include "ui/uithing.h"
#include "world/worldview.h"
#include "render/particle.h"
#include "render/ps2graphicsman.h"
#include "render/ps2gridmesh.h"
#include "replay/bxreplayframe.h"
#include "bx/bxutil.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "libc.h"
#include "visualfx/visualeffectsman.h"
#include "eefpu.h"
#include "render/bezierman.h"
#include "render/simpletube.h"
#include "render/ps2bezierman.h"
#include "bx/memnew.h"

// R5900 128-bit GPR quadword, for functions that copy a 16-byte block via a
// single lq/sq pair instead of word-by-word.
typedef int cQuad128 __attribute__((mode(TI)));

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_init);
#ifdef SKIP_ASM
/**
 * Initialises a particle emitter's counts, time step, force and blur (On Tour init(num, numblur, duration, blurstep,
 * force, damp), with damp and force swapped).
 *
 * TimeStep = @p x * @p damp / @p w, Force = @p force / @p damp / @p damp, Damp = @p damp, BlurAlpha = 1 / NumBlur, BlurStep = @p y *
 * @p damp, UpperUV = 0 and LowerUV = (1, 1, 0, 0). Damp acts as the time scale: setLife and setTime multiply by it too.
 *
 * @param w  the number of particles (On Tour num)
 * @param numblur  the number of blur copies per particle
 * @param x  the emission duration (On Tour duration)
 * @param y  the blur step (On Tour blurstep)
 * @param damp  the time scale (tParticleData::Damp)
 * @param force  the force vector, divided by damp squared
 */
void tParticleEmitter::init(int w, int numblur, float x, float y, const t4Vector& force, float damp)
{
    NumParticles = w;
    NumBlur = numblur;
    TimeStep = x * damp / (float)w;
    Force = Vec4Div(Vec4Div(force, damp), damp);
    Damp = damp;
    BlurAlpha = 1.0f / (float)NumBlur;
    BlurStep = y * damp;
    t4Vector one;
    one.x = 1.0f;
    one.y = 1.0f;
    one.z = 0.0f;
    one.w = 0.0f;
    UpperUV = t4vect_Zero;
    LowerUV = one;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_randomize);
#ifdef SKIP_ASM
static inline float randf_0036CCB8(float a, float b)
{
    union { int i; float f; } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return a + (b - a) * (u.f - 1.0f);
}

/**
 * Gives the particle system new random seeds.
 *
 * Sets SeedX0, SeedX1, SeedV0, SeedV1, SeedV2, SeedC0, SeedC1, SeedSize and SeedLife each to randf_0036CCB8(1.0, 2.0).
 */
void tParticleEmitter::randomize()
{
    SeedX0 = randf_0036CCB8(1.0f, 2.0f);
    SeedX1 = randf_0036CCB8(1.0f, 2.0f);
    SeedV0 = randf_0036CCB8(1.0f, 2.0f);
    SeedV1 = randf_0036CCB8(1.0f, 2.0f);
    SeedV2 = randf_0036CCB8(1.0f, 2.0f);
    SeedC0 = randf_0036CCB8(1.0f, 2.0f);
    SeedC1 = randf_0036CCB8(1.0f, 2.0f);
    SeedSize = randf_0036CCB8(1.0f, 2.0f);
    SeedLife = randf_0036CCB8(1.0f, 2.0f);
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setSize);
#ifdef SKIP_ASM
/**
 * Sets the particle size range: SizeR = @p sizerandomness, SizeFinalDelta = @p endsize - @p startsize and Size0 = @p startsize - 1.5 * @p sizerandomness.
 *
 * @param startsize  the size at birth
 * @param endsize  the size at death
 * @param sizerandomness  the random size spread
 */
void tParticleEmitter::setSize(float startsize, float endsize, float sizerandomness)
{
    SizeR = sizerandomness;
    SizeFinalDelta = endsize - startsize;
    Size0 = startsize - sizerandomness * 1.5f;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setLife);
#ifdef SKIP_ASM
/**
 * Sets the particle life range scaled by Damp: LifeR = (@p maxlife - @p minlife) * Damp and Life0 = @p minlife * Damp - LifeR.
 *
 * @param minlife  the shortest particle life
 * @param maxlife  the longest particle life
 */
void tParticleEmitter::setLife(float minlife, float maxlife)
{
    float range = maxlife - minlife;
    float dampFactor = Damp;
    minlife = minlife * dampFactor;
    range = range * dampFactor;
    LifeR = range;
    Life0 = minlife - range;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setEternal);
#ifdef SKIP_ASM
/**
 * Makes @p particleEmitter's particles live forever: LifeR = 0 and Life0 = 1e20.
 *
 * No caller.
 *
 */
void tParticleEmitter::setEternal()
{
    LifeR = 0.0f;
    Life0 = 1e20f;
}
#endif
//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setPoint);
#ifdef SKIP_ASM
/**
 * Makes @p particleEmitter emit from a single point: X0 = *@p point and Xr0 = Xr1 = t4vect_Zero.
 *
 * Copies the 16-byte vectors as 128-bit quadwords. No caller.
 *
 * @param particleEmitter  the emitter
 * @param point  the emission point (a 16-byte vector)
 */
void tParticleEmitter::setPoint(const t4Vector *point)
{
    X0 = *point;
    Xr0 = t4vect_Zero;
    Xr1 = t4vect_Zero;
}
#endif
//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setLine);
#ifdef SKIP_ASM
/**
 * Makes particles start along a line segment.
 *
 * Sets X0 to 2 * @p start - @p end, Xr0 to @p end - @p start and Xr1 to zero, so the random emission offsets span the
 * segment (the same scheme as tParticleEmitter_setPlane() with one axis).
 *
 * @param start  one end of the segment
 * @param end  the other end
 */
void tParticleEmitter::setLine(t4Vector* start, t4Vector* end)
{
    X0 = Vec4Sub(Vec4Scale(*start, 2.0f), *end);
    Xr0 = Vec4Sub(*end, *start);
    Xr1 = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setPlane);
#ifdef SKIP_ASM
/**
 * Makes particles start on a parallelogram given by a centre and two axes.
 *
 * Sets X0 to @p center - 3 * (@p axis0 + @p axis1), Xr0 to 2 * @p axis0 and Xr1 to 2 * @p axis1; the emitter adds
 * random multiples of Xr0 and Xr1 to X0.
 *
 * @param center  the centre
 * @param axis0  the first half axis
 * @param axis1  the second half axis
 */
void tParticleEmitter::setPlane(const t4Vector& center, const t4Vector& axis0, const t4Vector& axis1)
{
    X0 = Vec4Sub(center, Vec4Scale(Vec4Add(axis0, axis1), 3.0f));
    Xr0 = Vec4Scale(axis0, 2.0f);
    Xr1 = Vec4Scale(axis1, 2.0f);
}
#endif


//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setMotion);
#ifdef SKIP_ASM
/**
 * Sets how far the emission point drifts over a time.
 *
 * Sets Xi to @p delta * TimeStep / (@p time * Damp), the displacement per particle step; tParticleEmitter_stopMotion()
 * clears it again.
 *
 * @param delta  the total displacement
 * @param time  the time it takes
 */
void tParticleEmitter::setMotion(t4Vector* delta, float time)
{
    Xi = Vec4Div(Vec4Scale(*delta, TimeStep), time * Damp);
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_stopMotion);
#ifdef SKIP_ASM
/**
 * Stops the emitter's own motion: zeroes Xi (On Tour stopMotion).
 */
void tParticleEmitter::stopMotion()
{
    Xi = t4vect_Zero;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setVelocity);
#ifdef SKIP_ASM
// PORT: PS2-only VU0 inline asm (normalize via rsqrt; the result stays in $vf5).
static inline t4Vector gmNormalizeD020(const t4Vector& v)
{
    t4Vector r;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "lqc2      $vf3, %0\n"
        "vaddw.x   $vf6, $vf0, $vf0w\n"
        "vmul.xyzw $vf4, $vf3, $vf3\n"
        "vadday.x  ACC, $vf4, $vf4y\n"
        "vmaddaz.x ACC, $vf6, $vf4z\n"
        "vmaddw.x  $vf4, $vf6, $vf4w\n"
        "vrsqrt    Q, $vf0w, $vf4x\n"
        "vwaitq\n"
        "vmulq.xyzw $vf5, $vf3, Q\n"
        :
        : "m"(v));
    __asm__("sqc2      $vf5, %0\n" : "=m"(r));
#else
    float inv = 1.0f / __builtin_sqrtf(v.x * v.x + v.y * v.y + v.z * v.z + v.w * v.w);
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
#endif /* EE_INLINE_ASM */
    return r;
}

/**
 * Sets the emitter's velocity from a direction and a spread: a cone around @p dir.
 *
 * V0 = @p dir / Damp; with len = |V0| and n = normalize(@p dir x axis) (axis = t4vect_YAxis when dir.x != 0, else
 * t4vect_XAxis), Vr0 = n * spread * len, Vr1 = (V0 x n) * spread, Vr2 = 0, and finally V0 -= 1.5 * (Vr0 + Vr1 + Vr2),
 * so the three random terms are centred on the base velocity. On Tour's matching overload is setVelocity(const
 * t4Vector& v0, float spread). No caller here.
 *
 * @param dir  the base velocity (direction and speed)
 * @param spread  the cone spread, relative to the speed
 */
void tParticleEmitter::setVelocity(const t4Vector* dir, float spread)
{
    *(&V0) = Vec4DivNoClobber(*dir, Damp);
    float len = Vec4Length(*(&V0));
    const t4Vector* axis = (dir->x != 0.0f) ? &t4vect_YAxis : &t4vect_XAxis;
    t4Vector norm = gmNormalizeD020(Vec3CrossNoClobber(*dir, *axis));
    *(&Vr0) = Vec4ScaleNoClobber(Vec4ScaleNoClobber(norm, spread), len);
    *(&Vr1) = Vec4ScaleNoClobber(Vec3CrossNoClobber(*(&V0), norm), spread);
    Vr2 = t4vect_Zero;
    Vec4SubInPlaceNoClobber(*(&V0),
                            Vec4ScaleNoClobber(Vec4AddNoClobber(Vec4AddNoClobber(*(&Vr0), *(&Vr1)), *(&Vr2)), 1.5f));
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setVelocity1);
#ifdef SKIP_ASM
/**
 * Sets the emitter's base velocity and its three random velocity terms.
 *
 * Each input is divided by Damp: Vr0..Vr2 = @p randVel0..2 / Damp, V0 = @p baseVel / Damp - 1.5 * (Vr0 + Vr1 + Vr2)
 * (centring the random terms). Called by cBoardSparkFX_update.
 *
 * @param baseVel  the base velocity (On Tour v0)
 * @param randVel0  random term 0 (vr0)
 * @param randVel1  random term 1 (vr1)
 * @param randVel2  random term 2 (vr2)
 */
void tParticleEmitter::setVelocity1(const t4Vector& baseVel, const t4Vector& randVel0, const t4Vector& randVel1,
                                    const t4Vector& randVel2)
{
    Vr0 = Vec4Div(randVel0, Damp);
    Vr1 = Vec4Div(randVel1, Damp);
    Vr2 = Vec4Div(randVel2, Damp);
    V0 = Vec4SubNoClobber(Vec4Div(baseVel, Damp),
                          Vec4ScaleNoClobber(Vec4AddNoClobber(Vec4AddNoClobber(Vr0, Vr1), Vr2), 1.5f));
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setColour);
#ifdef SKIP_ASM
/**
 * Sets the particles' colour over their life.
 *
 * Sets C0 to @p colStart - 1.5 * (@p colRand0 + @p colRand1), Ct to (@p colEnd - @p colStart) / (@p time * Damp), and
 * Cr0/Cr1 to the two random ranges.
 *
 * @param colStart  the start colour
 * @param colEnd  the colour after @p time
 * @param colRand0  the first random colour range
 * @param colRand1  the second random colour range
 * @param time  the time to go from start to end colour
 */
void tParticleEmitter::setColour(const t4Vector& colStart, const t4Vector& colEnd, const t4Vector& colRand0,
                                 const t4Vector& colRand1, float time)
{
    C0 = Vec4Sub(colStart, Vec4Scale(Vec4Add(colRand0, colRand1), 1.5f));
    Ct = Vec4Div(Vec4Sub(colEnd, colStart), time * Damp);
    Cr0 = colRand0;
    Cr1 = colRand1;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_setTime);
#ifdef SKIP_ASM
/**
 * Sets the emitter's end time: EndTime = @p val * Damp.
 *
 * @param val  the time in seconds (On Tour t)
 */
void tParticleEmitter::setTime(float val)
{
    EndTime = val * Damp;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_step);
#ifdef SKIP_ASM
/**
 * Advances the particle system's clock.
 *
 * Adds @p deltaTime * Damp to EndTime.
 *
 * @param deltaTime  the elapsed time
 */
void tParticleEmitter::step(float deltaTime)
{
    EndTime += deltaTime * Damp;
}
#endif

//100%
INCLUDE_ASM("render/particle", vu0_advanceRandom);
#ifdef SKIP_ASM
/**
 * Advances the VU0 random generator seeded from *@p seed and stores the next value back.
 *
 * Runs vrinit then vrnext on the VU0 R register.
 *
 * @param seed  in/out: the seed
 * @return the new seed
 */
// PORT: PS2-only VU0 random-number unit (R register); the PC port needs a C PRNG.
extern "C" float vu0_advanceRandom(float* seed)
{
    float rngState = *seed;
#if EE_INLINE_ASM
    __asm__ __volatile__(
        "qmtc2.ni  %0, $vf3\n"
        "vrinit    R, $vf3x\n"
        "vrnext.x  $vf3, R\n"
        "qmfc2.ni  %0, $vf3\n"
        : "=r"(rngState)
        : "0"(rngState));
#else
    rngState = Vu0RandomNext(rngState);
#endif /* EE_INLINE_ASM */
    *seed = rngState;
    return rngState;
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_stepContinous);
#ifdef SKIP_ASM
// vu0_advanceRandom returns the new seed in $f0. The unused call_value result is what keeps $f0 busy at the loop-exit
// test (product in $f1), so jump2 does not cross-jump the duplicated exit test.

/**
 * Steps a particle emitter by @p dt, then moves its emission point along its motion for each whole time step that has
 * passed.
 *
 * Calls tParticleEmitter_step; while NumParticles * TimeStep < EndTime it takes TimeStep off EndTime, adds Xi to X0 and
 * advances the seeds SeedX0, SeedX1, SeedV0, SeedV1, SeedV2, SeedC0, SeedC1, SeedSize and SeedLife with vu0_advanceRandom
 * (skipping Damp). Callers: cStaticEmitter_update and cBoardSparkFX_update.
 *
 * @param dt  the frame time
 */
void tParticleEmitter::stepContinous(float dt)
{
    this->step(dt);
    for (;;) {
        float step = TimeStep;
        float time = EndTime;
        if (!((float)NumParticles * step < time)) {
            break;
        }
        EndTime = time - step;
        Vec4AddInPlaceSplitNoReorder(*(&X0), *(&Xi));
        vu0_advanceRandom(&SeedX0);
        vu0_advanceRandom(&SeedX1);
        vu0_advanceRandom(&SeedV0);
        vu0_advanceRandom(&SeedV1);
        vu0_advanceRandom(&SeedV2);
        vu0_advanceRandom(&SeedC0);
        vu0_advanceRandom(&SeedC1);
        vu0_advanceRandom(&SeedSize);
        vu0_advanceRandom(&SeedLife);
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", tParticleEmitter_calcBoundBox);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).
static inline void boxAdd_D500(tBoundBox& b, const t4Vector& p)
{
    if (p.x < b.MinPoint.x) b.MinPoint.x = p.x;
    if (p.y < b.MinPoint.y) b.MinPoint.y = p.y;
    if (p.z < b.MinPoint.z) b.MinPoint.z = p.z;
    if (p.x > b.MaxPoint.x) b.MaxPoint.x = p.x;
    if (p.y > b.MaxPoint.y) b.MaxPoint.y = p.y;
    if (p.z > b.MaxPoint.z) b.MaxPoint.z = p.z;
}

static inline void boxInit_D500(tBoundBox& b, const t4Vector& p)
{
    b.MinPoint = b.MaxPoint = p;
}

// Grows box b by the four extreme trajectory points at time t: start corner + v * t + d * drag(td),
// drag(t) = t * (DRAG_A * t + DRAG_B).
#define ADD_TRAJECTORY_D500(b, start, v, d1, d2, t, td) \
    { \
        float drag = (td) * ((td) * DRAG_A_D500 + DRAG_B_D500); \
        boxAdd_D500(b, Vec4Add(Vec4Add(start.MinPoint, Vec4Scale(v, t)), Vec4Scale(d1, drag))); \
        boxAdd_D500(b, Vec4Add(Vec4Add(start.MinPoint, Vec4Scale(v, t)), Vec4Scale(d2, drag))); \
        boxAdd_D500(b, Vec4Add(Vec4Add(start.MaxPoint, Vec4Scale(v, t)), Vec4Scale(d1, drag))); \
        boxAdd_D500(b, Vec4Add(Vec4Add(start.MaxPoint, Vec4Scale(v, t)), Vec4Scale(d2, drag))); \
    }

#define DRAG_TMAX_D500 2.7f
#define DRAG_A_D500 0.113f
#define DRAG_B_D500 (-0.73f)

// Time at which the trajectory along one axis turns (d/dt = 0), v = velocity, b = velocity-box bound.
#define TURN_TIME_D500(v, b) (((v) / ((b) - (v)) - DRAG_B_D500) * (1.0f / (2.0f * DRAG_A_D500)))

// Bounding box of every particle the emitter can produce over its lifetime.
/**
 * Computes a bounding box for every particle the emitter can produce over its lifetime.
 *
 * life is the larger of Life0 + LifeR and Life0 + 2 * LifeR. The box starts as the spawn-position box (X0 + Xr0 * r1 +
 * Xr1 * r2 (+ Xi * NumParticles), r in [1, 2]); a second box bounds the velocities (V0 + Vr0 * r1 + Vr1 * r2 + Vr2 *
 * r3). Each trajectory corner is then added at time life (drag time clamped to 2.7) and at the six per-axis turning
 * times where the drag curve t * (0.113 * t - 0.73) stops the motion (On Tour's tcx0..tcz1), when positive. Callers:
 * tParticleEmitter_setupEmitter and cStaticEmitter_readFromReplayFrame (the static emitter's bounding box).
 *
 * @param bb  receives the bounding box
 */
void tParticleEmitter::calcBoundBox(tBoundBox* bb)
{
    float lifeA = Life0 + LifeR;
    float lifeB = Life0 + LifeR * 2.0f;
    float life = lifeA > lifeB ? lifeA : lifeB;

    // spawn positions: B0 + C0 * r1 + D0 * r2 (+ E0 * count), r in [1, 2]
    boxInit_D500(*bb, Vec4Add(Vec4Add(X0, Xr0), Xr1));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(X0, Vec4Scale(Xr0, 2.0f)), Xr1));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(X0, Xr0), Vec4Scale(Xr1, 2.0f)));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(X0, Vec4Scale(Xr0, 2.0f)), Vec4Scale(Xr1, 2.0f)));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(Vec4Add(X0, Vec4Scale(Xr0, 2.0f)), Xr1),
        Vec4Scale(Xi, (float)NumParticles)));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(Vec4Add(X0, Xr0), Vec4Scale(Xr1, 2.0f)),
        Vec4Scale(Xi, (float)NumParticles)));
    boxAdd_D500(*bb, Vec4Add(Vec4Add(Vec4Add(X0, Vec4Scale(Xr0, 2.0f)), Vec4Scale(Xr1, 2.0f)),
        Vec4Scale(Xi, (float)NumParticles)));

    tBoundBox start = *bb;

    // velocities: 70 + 80 * r1 + 90 * r2 + A0 * r3, r in [1, 2]
    tBoundBox vel;
    boxInit_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vr0), Vr1), Vr2));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vec4Scale(Vr0, 2.0f)), Vr1), Vr2));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vr0), Vec4Scale(Vr1, 2.0f)), Vr2));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vr0), Vr1), Vec4Scale(Vr2, 2.0f)));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vec4Scale(Vr0, 2.0f)), Vec4Scale(Vr1, 2.0f)),
        Vr2));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vec4Scale(Vr0, 2.0f)), Vr1),
        Vec4Scale(Vr2, 2.0f)));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vr0), Vec4Scale(Vr1, 2.0f)),
        Vec4Scale(Vr2, 2.0f)));
    boxAdd_D500(vel, Vec4Add(Vec4Add(Vec4Add(V0, Vec4Scale(Vr0, 2.0f)), Vec4Scale(Vr1, 2.0f)),
        Vec4Scale(Vr2, 2.0f)));

    t4Vector deltaMax = Vec4Sub(Force, vel.MaxPoint);
    t4Vector deltaMin = Vec4Sub(Force, vel.MinPoint);

    ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, life, MinOf(life, DRAG_TMAX_D500));

    float tx0 = TURN_TIME_D500(Force.x, vel.MinPoint.x);
    float tx1 = TURN_TIME_D500(Force.x, vel.MaxPoint.x);
    float ty0 = TURN_TIME_D500(Force.y, vel.MinPoint.y);
    float ty1 = TURN_TIME_D500(Force.y, vel.MaxPoint.y);
    float tz0 = TURN_TIME_D500(Force.z, vel.MinPoint.z);
    float tz1 = TURN_TIME_D500(Force.z, vel.MaxPoint.z);

    if (tx0 > 0.0f) {
        tx0 = MinOf(tx0, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, tx0, tx0);
    }
    if (tx1 > 0.0f) {
        tx1 = MinOf(tx1, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, tx1, tx1);
    }
    if (ty0 > 0.0f) {
        ty0 = MinOf(ty0, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, ty0, ty0);
    }
    if (ty1 > 0.0f) {
        ty1 = MinOf(ty1, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, ty1, ty1);
    }
    if (tz0 > 0.0f) {
        tz0 = MinOf(tz0, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, tz0, tz0);
    }
    if (tz1 > 0.0f) {
        tz1 = MinOf(tz1, DRAG_TMAX_D500);
        ADD_TRAJECTORY_D500(*bb, start, Force, deltaMax, deltaMin, tz1, tz1);
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", cStaticEmitter_cStaticEmitter);
#ifdef SKIP_ASM
/**
 * Constructs a static particle emitter: the embedded tParticleEmitter at +0x10, then m_initialized 0 and
 * mCurrentFlipTexture 0.
 */
cStaticEmitter::cStaticEmitter()
{
    m_initialized = 0;
    mCurrentFlipTexture = 0.0f;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", tParticleEmitter_setupEmitter);
#ifdef SKIP_ASM
// t4Vector with On Tour's inline constructors t4Vector(), t4Vector(float, float, float, float) and t4Vector(const
// t4vect&); the copy constructor makes the by-value returns below go through memory, as in retail.
struct t4VectorCtor : t4Vector {
    t4VectorCtor() {}
    t4VectorCtor(float ax, float ay, float az, float aw)
    {
        x = ax;
        y = ay;
        z = az;
        w = aw;
    }
    // PORT: 128-bit integer copy (one lq/sq pair).
    t4VectorCtor(const t4VectorCtor& o) { *(cQuad128*)this = *(const cQuad128*)&o; }
};

// The unit's tParticleEmitter_setColour takes pointers; this caller passes the four corners as references to temporaries.
extern "C" void tParticleEmitter_setColour_0058(void* self, const t4Vector& a, const t4Vector& b, const t4Vector& c,
                                   const t4Vector& d, float t) __asm__("tParticleEmitter_setColour");


// PORT: PS2-only VU0 inline asm (a + b).
static inline t4VectorCtor vu0Add_0058(const t4Vector& a, const t4Vector& b)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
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
    t4VectorCtor r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = a.w + b.w;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v * s).
static inline t4VectorCtor vu0Scale_0058(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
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
    t4VectorCtor r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (v / s).
static inline t4VectorCtor vu0Div_0058(const t4Vector& v, float s)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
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
    t4VectorCtor r;
    float inv = 1.0f / s;
    r.x = v.x * inv;
    r.y = v.y * inv;
    r.z = v.z * inv;
    r.w = v.w * inv;
    return r;
#endif /* EE_INLINE_ASM */
}

// PORT: PS2-only VU0 inline asm (m * v).
static inline t4VectorCtor vu0ApplyGM_0058(const t4Matrix* m, const t4Vector& v)
{
#if EE_INLINE_ASM
    t4VectorCtor r;
    __asm__(
        "lqc2      $vf8, %2\n"
        "lqc2      $vf4, 0x0(%1)\n"
        "lqc2      $vf5, 0x10(%1)\n"
        "lqc2      $vf6, 0x20(%1)\n"
        "lqc2      $vf7, 0x30(%1)\n"
        "vmulax.xyzw ACC, $vf4, $vf8x\n"
        "vmadday.xyzw ACC, $vf5, $vf8y\n"
        "vmaddaz.xyzw ACC, $vf6, $vf8z\n"
        "vmaddw.xyzw $vf12, $vf7, $vf8w\n"
        "sqc2      $vf12, %0\n"
        : "=m"(r)
        : "r"(m), "m"(v)
        : "memory");
    return r;
#else
    t4VectorCtor r;
    r.x = m->row[0].x * v.x + m->row[1].x * v.y + m->row[2].x * v.z + m->row[3].x * v.w;
    r.y = m->row[0].y * v.x + m->row[1].y * v.y + m->row[2].y * v.z + m->row[3].y * v.w;
    r.z = m->row[0].z * v.x + m->row[1].z * v.y + m->row[2].z * v.z + m->row[3].z * v.w;
    r.w = m->row[0].w * v.x + m->row[1].w * v.y + m->row[2].w * v.z + m->row[3].w * v.w;
    return r;
#endif /* EE_INLINE_ASM */
}

/**
 * Sets a particle emitter up from particle data placed by a transform (On Tour setupEmitter(transform, particleData,
 * boundBox, seed)).
 *
 * From the tParticleData: setSize(Size, SizeFinal, SizeR) and setLife(Life -/+ LifeR / 2); a negative @p seed randomises
 * the emitter (tParticleEmitter_randomize), otherwise SeedX0 = @p seed. After stopMotion, X0 is the transformed offset (OffX.. OffZ,
 * w 1) and Xr0 / Xr1 the transformed position spreads R0 / R1, with X0 moved back by 1.5 * (Xr0 + Xr1); V0 and
 * Vr0..Vr2 are the transformed velocity and its three spreads divided by Damp, V0 moved back by 1.5 * (Vr0 + Vr1 +
 * Vr2). The start, end and two random colours (scaled by 128) go to tParticleEmitter_setColour with the maximum life, then
 * setTime(Duration < 0 ? maximum life : 0) and calcBoundBox (tParticleEmitter_calcBoundBox) into @p boundBox.
 *
 * The source comment above the function ("camera parameters ... frustum planes") does not describe this code.
 *
 * @param transform  the emitter's world transform (On Tour transform)
 * @param particleData  the tParticleData to read
 * @param boundBox  receives the emitter's bounding box
 * @param seed  the random seed; negative picks a random one
 */
void tParticleEmitter::setupEmitter(
        const t4Matrix& transform, const tParticleData* particleData, tBoundBox& boundBox, float seed)
{
    setSize(particleData->Size, particleData->SizeFinal, particleData->SizeR);
    float halfSpread = particleData->LifeR * 0.5f;
    setLife(particleData->Life - halfSpread, particleData->Life + halfSpread);
    if (seed < 0.0f) {
        randomize();
    } else {
        SeedX0 = seed;
    }
    stopMotion();
    X0 = vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->OffX, particleData->OffY, particleData->OffZ,
        1.0f));
    Xr0 = vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->R0X, particleData->R0Y, particleData->R0Z, 0.0f));
    Xr1 = vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->R1X, particleData->R1Y, particleData->R1Z, 0.0f));
    Vec4SubInPlaceSplit(X0, vu0Scale_0058(vu0Add_0058(Xr0, Xr1), 1.5f));
    V0 = vu0Div_0058(vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->VelX, particleData->VelY,
        particleData->VelZ, 0.0f)), particleData->Damp);
    Vr0 = vu0Div_0058(vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->R0VX, particleData->R0VY,
        particleData->R0VZ, 0.0f)), particleData->Damp);
    Vr1 = vu0Div_0058(vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->R1VX, particleData->R1VY,
        particleData->R1VZ, 0.0f)), particleData->Damp);
    Vr2 = vu0Div_0058(vu0ApplyGM_0058(&transform, t4VectorCtor(particleData->R2VX, particleData->R2VY,
        particleData->R2VZ, 0.0f)), particleData->Damp);
    Vec4SubInPlaceSplit(V0, vu0Scale_0058(vu0Add_0058(vu0Add_0058(Vr0, Vr1), Vr2), 1.5f));
    tParticleEmitter_setColour_0058(this,
                       vu0Scale_0058(t4VectorCtor(particleData->StartColR, particleData->StartColG,
                           particleData->StartColB, particleData->StartColA), 128.0f),
                       vu0Scale_0058(t4VectorCtor(particleData->EndColR, particleData->EndColG, particleData->EndColB,
                           particleData->EndColA), 128.0f),
                       vu0Scale_0058(t4VectorCtor(particleData->R0R, particleData->R0G, particleData->R0B,
                           particleData->R0A), 128.0f),
                       vu0Scale_0058(t4VectorCtor(particleData->R1R, particleData->R1G, particleData->R1B,
                           particleData->R1A), 128.0f),
                       particleData->Life + particleData->LifeR * 0.5f);
    setTime(particleData->Duration < 0.0f ? particleData->Life + particleData->LifeR * 0.5f : 0.0f);
    calcBoundBox(&boundBox);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", cStaticEmitter_setupEmitter);
#ifdef SKIP_ASM
/**
 * Sets a static emitter up from particle data (On Tour setupEmitter(const t4Matrix& transform, const tParticleData*
 * particleData)).
 *
 * Copies NumFlipTextures, FlipTextureRate, TextureId and BlendMode; Duration is the data's Duration when negative
 * (endless), otherwise Duration + Life + LifeR / 2. Runs tParticleEmitter_init on the embedded emitter (+0x10) with
 * NumParticles, NumBlur, the duration (Life + LifeR / 2 for an endless effect), BlurStep, Damp and the force, then
 * tParticleEmitter_setupEmitter with a random seed (-1), writing the bounding box at +0x160.
 *
 * @param transform  the emitter's world transform
 * @param particleData  the tParticleData to read
 */
void cStaticEmitter::setupEmitter(const t4Matrix& transform, const tParticleData* particleData)
{
    mNumFlipTextures = particleData->NumFlipTextures;
    mFlipTextureRate = particleData->FlipTextureRate;
    TextureId = particleData->TextureId;
    BlendMode = particleData->BlendMode;
    float dataDuration = particleData->Duration;
    float totalDuration;
    if (dataDuration < 0.0f) {
        totalDuration = dataDuration;
    } else {
        totalDuration = dataDuration + particleData->Life + particleData->LifeR * 0.5f;
    }
    Duration = totalDuration;
    float x = particleData->Duration >= 0.0f ? particleData->Duration : particleData->Life + particleData->LifeR * 0.5f;
    t4Vector force;
    force.x = particleData->ForceX;
    force.y = particleData->ForceY;
    force.z = particleData->ForceZ;
    force.w = 0.0f;
    Emitter.init(particleData->NumParticles, particleData->NumBlur, x, particleData->BlurStep, force,
            particleData->Damp);
    Emitter.setupEmitter(transform, particleData, BoundBox, -1.0f);
}
#endif

//100%
INCLUDE_ASM("render/particle", cStaticEmitter_setTime);
#ifdef SKIP_ASM
/**
 * Sets the emitter's Duration to @p duration (unless it is 0) and its particle system's time with
 * tParticleEmitter_setTime.
 *
 * A zero @p duration leaves Duration as it is and calls tParticleEmitter_setTime(&Emitter, 0).
 *
 * @param duration  the new duration; 0 resets only the particle time
 */
void cStaticEmitter::setTime(float duration)
{
    if (duration == 0.0f) {
        Emitter.setTime(0.0f);
        return;
    }
    Duration = duration;
    Emitter.setTime(duration);
}
#endif

//100%
INCLUDE_ASM("render/particle", _$_14cStaticEmitter);
#ifdef SKIP_ASM
/**
 * Destroys a static particle emitter; it owns nothing, so this only frees the object when asked.
 *
 * ~cParticleModifier destroys its embedded emitter (+0x50, On Tour cParticleModifier::Emitter) in place.
 */
cStaticEmitter::~cStaticEmitter()
{
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", cStaticEmitter_update);
#ifdef SKIP_ASM
/**
 * Advances a static particle emitter: emits while its timer runs (or forever when negative) and steps its
 * texture animation.
 *
 * The timer counts down by one app tick; at 0 the emitter stops. The animation frame advances by rate times
 * @p dt
 * and wraps at the frame count. Marks the emitter updated (+0xC).
 *
 * @param dt  time step in seconds
 */
void cStaticEmitter::update(float dt)
{
    float timer = Duration;
    if (timer == 0.0f) {
        return;
    }
    if (timer < 0.0f) {
        Emitter.stepContinous(1.0f / (float)cAppMan_TheAppMan->TimerHz);
    } else {
        Emitter.step(1.0f / (float)cAppMan_TheAppMan->TimerHz);
        Duration -= 1.0f / (float)cAppMan_TheAppMan->TimerHz;
        if (Duration < 0.0f) {
            Duration = 0.0f;
        }
    }
    float animFrame = mCurrentFlipTexture + mFlipTextureRate * dt;
    mCurrentFlipTexture = animFrame;
    if ((int)animFrame >= mNumFlipTextures) {
        mCurrentFlipTexture = 0.0f;
    }
    m_initialized = 1;
}
#endif

//100%
INCLUDE_ASM("render/particle", cStaticEmitter_render);
#ifdef SKIP_ASM
extern "C" void cStaticEmitter_render1(cStaticEmitter* self);

/**
 * Stores the emitter's bounding box and position, then renders it.
 *
 * @param bbox  bounding box to cull against (On Tour const tBoundBox&)
 * @param pos  emitter position (On Tour const t4Vector&)
 */
void cStaticEmitter::render(const tBoundBox& bbox, const t4Vector& pos)
{
    *(&BoundBox) = bbox;
    Emitter.X0 = pos;
    render1();
}
#endif

//100%
INCLUDE_ASM("render/particle", cStaticEmitter_render1);
#ifdef SKIP_ASM
/**
 * Draws a static emitter's particles with its texture-animation frame, unless it is culled or hidden.
 *
 * Culls BoundBox against the net matrix (GrMan slots 93 ClipBoundBox and 43 GetNetMatrix), then pushes a render state
 * with the layer for its kind (gBlendTable) and blend flags, draws through GrMan slot 82 (RenderParticleEmitter) and
 * pops the state.
 */
void cStaticEmitter::render1()
{
    cPS2GraphicsMan* gfx = cGraphicsMan_TheGraphicsMan;
    if (gfx->ClipBoundBox(BoundBox.MinPoint, BoundBox.MaxPoint, gfx->GetNetMatrix()) == GM_CLIPCODE_OUTSIDE) {
        return;
    }
    if (m_initialized == 0) {
        return;
    }
    int layer = gBlendTable[BlendMode];
    gfx->m_pCurrentDrawState[1] = gfx->m_pCurrentDrawState[0];
    sDrawState* prev = gfx->m_pCurrentDrawState;
    gfx->m_pCurrentDrawState = prev + 1;
    prev[1].m_bitGroups[2] = ((int)prev[1].m_bitGroups[2] & ~0x3E0) | 0xE0;
    gfx->m_pCurrentDrawState->m_bitGroups[1] = ((int)gfx->m_pCurrentDrawState->m_bitGroups[1] & 0xFFBFFFFF) | 0x400000;
    gfx->m_pCurrentDrawState->m_bitGroups[1] = (int)gfx->m_pCurrentDrawState->m_bitGroups[1] & 0xFE7FFFFF;
    gfx->m_pCurrentDrawState->m_bitGroups[1] = (int)gfx->m_pCurrentDrawState->m_bitGroups[1] & 0xFFCFFFFF;
    gfx->m_pCurrentDrawState->m_bitGroups[1] = ((int)gfx->m_pCurrentDrawState->m_bitGroups[1] & 0xFFF00FFF) | 0x14000;
    gfx->m_pCurrentDrawState->m_bitGroups[1] = ((int)gfx->m_pCurrentDrawState->m_bitGroups[1] & ~0x7C)
        | ((layer << 2) & 0x7C);
    *gfx->m_pCurrentDrawState->m_textureState.m_texid =
        cGraphicsMan_TheGraphicsMan->getEffectTexMap(TextureId + (int)mCurrentFlipTexture);
    gfx->RenderParticleEmitter(Emitter);
    gfx->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("render/particle", cStaticEmitter_writeToReplayFrame);
#ifdef SKIP_ASM
struct sGmSer12 {
    float a;
    float b;
    int c;
};

/**
 * Writes a static emitter's replay state as one 12-byte record.
 *
 * Packs the float at offset 0 (the emitter's remaining time, which cParticleModifier_update watches), the float
 * at 0x18 and the int at 0xC, and writes them through the stream's write virtual (slot 1).
 *
 * @param out  replay stream to write to
 */
void cStaticEmitter::writeToReplayFrame(cBxReplayFrame* out)
{
    sGmSer12 buf;
    buf.a = Duration;
    buf.b = Emitter.EndTime;
    buf.c = m_initialized;
    out->write((const char*)&buf, 12);
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", cStaticEmitter_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores a static emitter from a replay frame: reads 12 bytes (Duration, the emitter's EndTime, m_initialized) with
 * the stream's slot 2 and recomputes the bounding box at +0x160 (tParticleEmitter_calcBoundBox, calcBoundBox).
 *
 * @param stream  the replay frame to read from (On Tour data)
 */
void cStaticEmitter::readFromReplayFrame(cBxReplayFrame* stream)
{
    struct {
        float a;
        float b;
        int c;
    } buf;
    stream->read((char*)&buf, 0xC);
    Duration = buf.a;
    Emitter.EndTime = buf.b;
    Emitter.calcBoundBox(&BoundBox);
    m_initialized = buf.c;
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_cBaseClass_DynamicEmitter);
#ifdef SKIP_ASM
/**
 * Constructs the dynamic particle emitter base: no flip textures, cBaseClass_DynamicEmitter_vtbl, the embedded
 * tParticleEmitter at +0x20 (its constructor), m_initialized 0, m_enabled 1, m_numSubEmitters -1, m_subEmitterId 0,
 * no position or velocity buffers, m_enabledCount 0, and a draw state whose two texture ids (m_textureState, +0x10)
 * are -1 and whose 16 flag bytes are zeroed (memset): retail's inlined sTextureState and sDrawState constructors.
 */
cBaseClass_DynamicEmitter::cBaseClass_DynamicEmitter()
    : mNumFlipTextures(0), mCurrentFlipTexture(0.0f), mFlipTextureRate(0.0f), m_initialized(0), m_enabled(1),
      m_numSubEmitters(-1), m_subEmitterId(0), m_positions(0), m_velocities(0), m_enabledCount(0)
{
    unsigned int* stateBits = mDrawState.m_bitGroups;
    for (unsigned int i = 0; i < 2; i++) {
        mDrawState.m_textureState.m_texid[i] = sTextureState::kNoTexture;
    }
    memset(stateBits, 0, sizeof(mDrawState.m_bitGroups));
}
#endif

//100%
INCLUDE_ASM("render/particle", _$_25cBaseClass_DynamicEmitter);
#ifdef SKIP_ASM
/**
 * Destroys a dynamic emitter: restores its base vtable and releases its particle buffers.
 *
 * purge(1) (called directly: the base's own) frees the two blocks at offsets 0x1A0 and 0x1A4 and resets the emitter;
 * g++ frees the object when its destructor flags ask for it.
 */
cBaseClass_DynamicEmitter::~cBaseClass_DynamicEmitter()
{
    cBaseClass_DynamicEmitter::purge(true);
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cBaseClass_DynamicEmitter__cBaseClass_DynamicEmitter(cBaseClass_DynamicEmitter* self, int flags)
    __asm__("_$_25cBaseClass_DynamicEmitter");
extern "C" void cBaseClass_DynamicEmitter__cBaseClass_DynamicEmitter(cBaseClass_DynamicEmitter* self, int flags)
{
    self->cBaseClass_DynamicEmitter::~cBaseClass_DynamicEmitter();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_Allocate);
#ifdef SKIP_ASM
// PORT: operator_new__FUi is the game's tagged allocator (size, tag, flags, d); bound by asm label
// as operator new[] so the array new-expressions below match.
void* operator new[](unsigned int size, const char* tag, int flags, int d) __asm__("operator_new__FUi");

// t4Vector with an empty default constructor (as On Tour's t4Vector()): the array new-expressions below keep their
// construction loop.
struct t4VectorElem : t4Vector {
    t4VectorElem() {}
};

/**
 * Allocates a dynamic emitter's position and velocity arrays, one 16-byte vector per sub-emitter.
 *
 * The count is m_numSubEmitters; positions go to m_positions ("DynEmitterData Positions") and velocities to
 * m_velocities ("DynEmitterData Velocities").
 */
void cBaseClass_DynamicEmitter::Allocate()
{
    // each destination's address is taken before its allocation, as in retail
    t4Vector** positions = &m_positions;
    *positions = new ("DynEmitterData Positions", 0, 0) t4VectorElem[m_numSubEmitters];
    t4Vector** velocities = &m_velocities;
    *velocities = new ("DynEmitterData Velocities", 0, 0) t4VectorElem[m_numSubEmitters];
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_purge);
#ifdef SKIP_ASM
/**
 * Frees the sub-emitter position and velocity buffers (m_positions, m_velocities); with @p reset also clears
 * m_initialized and sets m_numSubEmitters to -1.
 *
 * @param reset  non-zero to reset the emitter as well (On Tour resetEmitter)
 */
void cBaseClass_DynamicEmitter::purge(bool reset)
{
    if (m_positions != 0) {
        cMemMan_free(m_positions);
        m_positions = 0;
    }
    if (m_velocities != 0) {
        cMemMan_free(m_velocities);
        m_velocities = 0;
    }
    if (reset) {
        m_initialized = 0;
        m_numSubEmitters = -1;
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_reset);
#ifdef SKIP_ASM
/**
 * Resets a dynamic emitter: zeroes both of its vector arrays and its counters.
 *
 * For each of the m_numSubEmitters entries, m_positions[i] and m_velocities[i] are set to zero; m_subEmitterId and
 * m_enabledCount are cleared.
 */
void cBaseClass_DynamicEmitter::reset()
{
    int i;
    m_subEmitterId = 0;
    for (i = 0; i < m_numSubEmitters; i++) {
        m_positions[i] = t4vect_Zero;
        m_velocities[i] = t4vect_Zero;
        m_subEmitterId = 0;
        m_enabledCount = 0;
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_setupEmitter);
#ifdef SKIP_ASM
// Sets one field of a draw-state word.
static inline void setDrawStateBits(unsigned int& word, int mask, int shift, int v)
{
    word = ((int)word & ~mask) | ((v << shift) & mask);
}

static inline float randf_00370DC8()
{
    union { int i; float f; } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

static inline float life_00370DC8(char* vdef)
{
    tParticleData* def = (tParticleData*)vdef;
    float t = def->Duration;
    if (t >= 0.0f) {
        return t;
    }
    return def->Life + def->LifeR * 0.5f;
}

static inline float start_00370DC8(char* vdef)
{
    tParticleData* def = (tParticleData*)vdef;
    float t = def->Duration;
    if (t < 0.0f) {
        return t;
    }
    return t + def->Life + def->LifeR * 0.5f;
}

/**
 * Configures a dynamic emitter from particle data: sub-emitter count, timing, ring size, the particle system and its
 * draw state.
 *
 * Copies the flip-texture count (NumFlipTextures to mNumFlipTextures) and rate (FlipTextureRate to
 * mFlipTextureRate); with two or more flip textures mCurrentFlipTexture starts at count * a BXrand fraction, else 0.
 * TextureId and BlendMode are copied. Duration and the emission life come from the data's Duration, Life and LifeR.
 * The sub-emitter count m_numSubEmitters is ceil(life * 60); when it changes the emitter rebuilds its buffers through
 * vtable slots 1 (purge(0)), 5 (Allocate) and 2 (reset) (On Tour: rebuild). Zeroes m_currPosition, m_currVelocity and
 * m_currColour, then tParticleEmitter_init on m_emitter with NumParticles particles per sub-emitter and
 * tParticleEmitter_setupEmitter with t4mat_Identity and m_boundBox. Sets m_initialized and copies
 * sDrawState_s_defaultDrawState to mDrawState with four bit fields overridden.
 *
 * @param def  the particle data (const tParticleData*)
 * @param seed    the random seed passed on to tParticleEmitter_setupEmitter (-1.0 from the effect modifiers)
 */
void cBaseClass_DynamicEmitter::setupEmitter(const tParticleData* def, float seed)
{
    int n = def->NumFlipTextures;
    mNumFlipTextures = n;
    mFlipTextureRate = def->FlipTextureRate;
    if (n >= 2) {
        float fn = (float)n;
        mCurrentFlipTexture = fn * randf_00370DC8();
    } else {
        mCurrentFlipTexture = 0.0f;
    }
    TextureId = def->TextureId;
    BlendMode = def->BlendMode;
    Duration = start_00370DC8(((char*)def));
    int changed = 0;
    float frames = life_00370DC8(((char*)def)) * 60.0f;
    if (m_numSubEmitters != (int)CeilF(frames)) {
        m_numSubEmitters = (int)CeilF(frames);
        changed = 1;
    }
    m_currPosition = t4vect_Zero;
    m_currVelocity = t4vect_Zero;
    m_currColour = t4vect_Zero;
    float life = life_00370DC8(((char*)def));
    t4Vector force;
    force.x = def->ForceX;
    force.y = def->ForceY;
    force.z = def->ForceZ;
    force.w = 0.0f;
    m_emitter.init(def->NumParticles * m_numSubEmitters, def->NumBlur, life, def->BlurStep, force, def->Damp);
    m_emitter.setupEmitter(t4mat_Identity, def, m_boundBox, seed);
    if (changed) {
        purge(false);
        Allocate();
        reset();
    }
    m_initialized = 1;
    mDrawState = sDrawState::s_defaultDrawState;
    setDrawStateBits(mDrawState.m_bitGroups[1], 0x400000, 22, 1);
    setDrawStateBits(mDrawState.m_bitGroups[1], 0x300000, 20, 0);
    setDrawStateBits(mDrawState.m_bitGroups[1], 0x3, 0, 2);
    setDrawStateBits(mDrawState.m_bitGroups[2], 0x1FFFFC00, 10, 0);
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_updateBASE);
#ifdef SKIP_ASM
static inline float randUnit10D0()
{
    union { int i; float f; } u;
    u.i = ((int)BXrand() & 0x7FFFFF) | 0x3F800000;
    return u.f - 1.0f;
}

/**
 * Records a dynamic emitter's new sub-emitter position and velocity for this frame and advances its ring index and
 * texture flip frame.
 *
 * Returns at once unless m_enabled. m_enabledCount goes down when the entry at m_subEmitterId was enabled (velocity .w
 * > 0) and @p rnd is 0, and up in the opposite case. @p pos and @p vel, when given, replace m_currPosition and
 * m_currVelocity (else those are used). The entry m_positions[m_subEmitterId] gets the position with w = 0 and
 * m_velocities[m_subEmitterId] the velocity with w = 1 + a random value in [0, 1) when @p rnd is set, else 0.
 * m_subEmitterId then steps down, wrapping to m_numSubEmitters - 1, and mCurrentFlipTexture advances by
 * mFlipTextureRate * @p dt, back to 0 at mNumFlipTextures.
 *
 * Callers: cDynamicColourEmitter_update, cDynamicParticleModifier_update and cAttachedEmitterFX_update.
 *
 * @param pos  the new position, or null to reuse m_currPosition
 * @param vel  the new velocity, or null to reuse m_currVelocity
 * @param rnd  non-zero when the sub-emitter is enabled this frame
 * @param dt  the frame time
 */
void cBaseClass_DynamicEmitter::updateBASE(const t4Vector* pos, const t4Vector* vel, int rnd, float dt)
{
    if (m_enabled == 0) {
        return;
    }
    int alive = m_velocities[m_subEmitterId].w > 0.0f;
    if (alive) {
        if (rnd == 0) {
            m_enabledCount = m_enabledCount - 1;
        }
    } else if (rnd) {
        m_enabledCount = m_enabledCount + 1;
    }
    if (pos) {
        m_currPosition = *pos;
    } else {
        pos = (t4Vector*)(&m_currPosition);
    }
    if (vel) {
        m_currVelocity = *vel;
    } else {
        vel = (t4Vector*)(&m_currVelocity);
    }
    m_positions[m_subEmitterId] = *pos;
    m_positions[m_subEmitterId].w = 0.0f;
    m_velocities[m_subEmitterId] = *vel;
    m_velocities[m_subEmitterId].w = rnd ? randUnit10D0() + 1.0f : 0.0f;
    int idx = m_subEmitterId - 1;
    m_subEmitterId = idx;
    if (idx < 0) {
        m_subEmitterId = m_numSubEmitters - 1;
    }
    float frameTime = mCurrentFlipTexture + mFlipTextureRate * dt;
    mCurrentFlipTexture = frameTime;
    if ((int)frameTime >= mNumFlipTextures) {
        mCurrentFlipTexture = 0.0f;
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_setTime);
#ifdef SKIP_ASM
/**
 * Sets the dynamic emitter's particle time.
 *
 * For a non-zero @p duration it stores it in the first word and calls tParticleEmitter_setTime() on the base emitter at
 * +0x20 with it. For 0 it only calls tParticleEmitter_setTime(.., 0) and leaves the stored duration unchanged.
 *
 * @param duration  the time
 */
void cBaseClass_DynamicEmitter::setTime(float duration)
{
    if (duration == 0.0f) {
        m_emitter.setTime(0.0f);
        return;
    }
    Duration = duration;
    m_emitter.setTime(duration);
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Saves a dynamic emitter to a replay frame: writes 0x14 bytes (Duration, the emitter's EndTime, m_enabled,
 * m_initialized, m_subEmitterId) with the stream's slot 1.
 *
 * @param stream  the replay frame to write to (On Tour data)
 */
void cBaseClass_DynamicEmitter::writeToReplayFrame(cBxReplayFrame* stream)
{
    struct {
        float duration;
        float endTime;
        int enabled;
        int initialized;
        int subEmitterId;
    } buf;
    buf.duration = Duration;
    buf.endTime = m_emitter.EndTime;
    buf.initialized = m_initialized;
    buf.enabled = m_enabled;
    buf.subEmitterId = m_subEmitterId;
    stream->write((const char*)&buf, 20);
}
#endif

//100%
INCLUDE_ASM("render/particle", cBaseClass_DynamicEmitter_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Restores a dynamic emitter from a replay frame: reads the 0x14 bytes written by writeToReplayFrame (Duration,
 * EndTime, m_enabled, m_initialized, m_subEmitterId) with the stream's slot 2.
 *
 * @param stream  the replay frame to read from (On Tour data)
 */
void cBaseClass_DynamicEmitter::readFromReplayFrame(cBxReplayFrame* stream)
{
    struct {
        float duration;
        float endTime;
        int enabled;
        int initialized;
        int subEmitterId;
    } buf;
    stream->read((char*)&buf, 20);
    Duration = buf.duration;
    m_emitter.EndTime = buf.endTime;
    m_initialized = buf.initialized;
    m_enabled = buf.enabled;
    m_subEmitterId = buf.subEmitterId;
}
#endif

//100%
INCLUDE_ASM("render/particle", cDynamicEmitter_render);
#ifdef SKIP_ASM
/**
 * Draws a dynamic emitter's particles with its current texture frame and draw state.
 *
 * Returns unless the words at +0x174 and +0x1E0 are set and the graphics manager's effect texture
 * _EffectTexMap[base (+0x4) + (int)frame (+0x10)] is valid. Sets bits 2-6 of the emitter's draw state
 * (+0x1E4) word 1 from its kind (+0x8) through gBlendTable {7, 5, 9, 0}, bits 5-9 of word 2 from @p blend, and
 * the texture id; pushes that state on the graphics manager's draw-state stack, draws through its virtual
 * slot 83 (cPS2GraphicsMan_RenderDynamicParticleEmitter) and pops the state.
 *
 * @param blend  value for bits 5-9 of the draw state's word 2 (On Tour: drawLayer, an eGMDrawLayer)
 */
void cDynamicEmitter::render(int blend)
{
    if (m_enabled == 0) {
        return;
    }
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (m_enabledCount == 0) {
        return;
    }
    int tex = ctx->_EffectTexMap[TextureId + (int)mCurrentFlipTexture];
    if (tex < 0) {
        return;
    }
    mDrawState.m_bitGroups[1] = (unsigned int)(((int)mDrawState.m_bitGroups[1] & ~0x7C) | ((gBlendTable[BlendMode] << 2) & 0x7C));
    mDrawState.m_bitGroups[2] = (unsigned int)(((int)mDrawState.m_bitGroups[2] & ~0x3E0) | ((blend << 5) & 0x3E0));
    mDrawState.m_textureState.m_texid[0] = tex;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
    *ctx->m_pCurrentDrawState = (*(&mDrawState));
    ctx->RenderDynamicParticleEmitter((this));
    ctx->m_pCurrentDrawState--;
}
#endif

//100%
INCLUDE_ASM("render/particle", cDynamicColourEmitter_cDynamicColourEmitter);
#ifdef SKIP_ASM
/**
 * Constructs a dynamic colour emitter: the base emitter, then cDynamicColourEmitter_vtbl; clears m_IsAvalanche and
 * m_colours.
 */
cDynamicColourEmitter::cDynamicColourEmitter() : m_IsAvalanche(0), m_colours(0)
{
}
#endif

//100%
INCLUDE_ASM("render/particle", _$_21cDynamicColourEmitter);
#ifdef SKIP_ASM
/**
 * Destroys a dynamic colour emitter: purges its particles, then runs the base emitter destructor.
 *
 * Stores cDynamicColourEmitter's vtable at +0x1F8 and calls its own purge(0) directly first; the base destructor
 * gets the g++ destructor flags and frees the object when asked.
 */
cDynamicColourEmitter::~cDynamicColourEmitter()
{
    cDynamicColourEmitter::purge(false);
}
#endif

//100%
INCLUDE_ASM("render/particle", cDynamicColourEmitter_Allocate);
#ifdef SKIP_ASM
// From peak3project's fork (github.com/peak3project/ssx3).


/**
 * Allocates a colour emitter's arrays: the base positions and velocities plus one RGBA colour each.
 *
 * The colours (4 bytes per sub-emitter, count at +0x178) go to +0x204, tagged "DynEmitterData Colours".
 */
void cDynamicColourEmitter::Allocate()
{
    tPackedRGBA** pc = (tPackedRGBA**)(&m_colours);
    cBaseClass_DynamicEmitter::Allocate();
    *pc = new ("DynEmitterData Colours", 0, 0) tPackedRGBA[m_numSubEmitters];
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", cDynamicColourEmitter_purge);
#ifdef SKIP_ASM
/**
 * Frees a colour emitter's colour array, then its base arrays.
 *
 * The base purge (cBaseClass_DynamicEmitter_purge) frees the position and velocity arrays and, when @p resetEmitter is set,
 * zeroes +0x170 and sets the count at +0x178 to -1.
 *
 * @param resetEmitter  nonzero to also reset the emitter's count and state word
 */
void cDynamicColourEmitter::purge(bool resetEmitter)
{
    void* colours = m_colours;
    if (colours != 0) {
        cMemMan_free(colours);
        m_colours = 0;
    }
    cBaseClass_DynamicEmitter::purge(resetEmitter);
}
#endif

//100%
INCLUDE_ASM("render/particle", cDynamicColourEmitter_reset);
#ifdef SKIP_ASM
// Function-local static `sRGBA black(0,0,0,0)` and its init guard, spelled out
// as the globals splat named.
extern tPackedRGBA cDynamicColourEmitter_reset_clearColour;
extern int cDynamicColourEmitter_reset_initFlag;

/**
 * Resets a colour emitter: runs the base reset, then sets every colour to transparent black.
 *
 * The (0, 0, 0, 0) colour is a function-local static, constructed on first use.
 */
void cDynamicColourEmitter::reset()
{
    int i;
    cBaseClass_DynamicEmitter::reset();
    for (i = 0; i < m_numSubEmitters; i++) {
        if (cDynamicColourEmitter_reset_initFlag == 0) {
            cDynamicColourEmitter_reset_clearColour.r = 0;
            cDynamicColourEmitter_reset_clearColour.g = 0;
            cDynamicColourEmitter_reset_clearColour.b = 0;
            cDynamicColourEmitter_reset_clearColour.a = 0;
            cDynamicColourEmitter_reset_initFlag = 1;
        }
        m_colours[i] = cDynamicColourEmitter_reset_clearColour;
    }
}
#endif

//100%
INCLUDE_ASM("render/particle", cDynamicColourEmitter_render);
#ifdef SKIP_ASM
/**
 * Draws the colour emitter's sub-emitters.
 *
 * Returns when the emitter is disabled, has no enabled sub-emitters, or its texture (TextureId + mCurrentFlipTexture)
 * is not loaded. Otherwise it writes the blend mode (gBlendTable[BlendMode]) and @p blend (bits 5-9 of draw-state word
 * 2) into mDrawState, sets its texture, pushes it on the graphics manager's draw-state stack, calls GrMan slot 84 with
 * the emitter and pops the state.
 *
 * @param blend  the draw layer (On Tour drawLayer)
 */
void cDynamicColourEmitter::render(int blend)
{
    if (m_enabled == 0) {
        return;
    }
    cPS2GraphicsMan* ctx = cGraphicsMan_TheGraphicsMan;
    if (m_enabledCount == 0) {
        return;
    }
    int tex = ctx->_EffectTexMap[TextureId + (int)mCurrentFlipTexture];
    if (tex < 0) {
        return;
    }
    mDrawState.m_bitGroups[1] = (unsigned int)(((int)mDrawState.m_bitGroups[1] & ~0x7C) | ((gBlendTable[BlendMode] << 2) & 0x7C));
    mDrawState.m_bitGroups[2] = (unsigned int)(((int)mDrawState.m_bitGroups[2] & ~0x3E0) | ((blend << 5) & 0x3E0));
    mDrawState.m_textureState.m_texid[0] = tex;
    ctx->m_pCurrentDrawState[1] = ctx->m_pCurrentDrawState[0];
    ctx->m_pCurrentDrawState++;
    *ctx->m_pCurrentDrawState = (*(&mDrawState));
    ctx->RenderDynamicParticleEmitter1((this));
    ctx->m_pCurrentDrawState--;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("render/particle", cDynamicColourEmitter_update);
#ifdef SKIP_ASM
static inline float clamp17C0(float v, float lo, float hi)
{
    if (v >= lo) {
        return MinOf(v, hi);
    }
    return lo;
}

/**
 * Feeds a dynamic colour emitter one frame: records the colour for the current sub-emitter, then updates position and
 * velocity.
 *
 * When @p col is given it becomes the emitter's current colour (+0x1D0), otherwise the stored one is used; its
 * components times 255, clamped to 0..255, are written as RGBA bytes to m_colours (+0x204) at the current sub-emitter
 * index (+0x17C). Then updateBASE gets (@p position, @p velocity, @p enable, @p dt).
 *
 * @param position   the emitter position (const t4Vector*)
 * @param velocity   the emitter velocity (const t4Vector*, may be 0)
 * @param col  the colour (r, g, b, a floats) or 0 to keep the previous one
 * @param enable   nonzero to emit this frame (On Tour: bool enable)
 * @param dt  the frame time (callers pass 1/60 or their dt)
 */
void cDynamicColourEmitter::update(const t4Vector* position, const t4Vector* velocity, const t4Vector* col,
                                   int enable, float dt)
{
    if (col != 0) {
        *(&m_currColour) = *col;
    } else {
        col = (&m_currColour);
    }
    m_colours[m_subEmitterId].a = (int)clamp17C0(col->w * 255.0f, 0.0f, 255.0f);
    m_colours[m_subEmitterId].r = (int)clamp17C0(col->x * 255.0f, 0.0f, 255.0f);
    m_colours[m_subEmitterId].g = (int)clamp17C0(col->y * 255.0f, 0.0f, 255.0f);
    m_colours[m_subEmitterId].b = (int)clamp17C0(col->z * 255.0f, 0.0f, 255.0f);
    updateBASE(position, velocity, enable, dt);
}
#endif
