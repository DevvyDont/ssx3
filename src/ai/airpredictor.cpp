#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "ai/riderhandler.h"
#include "be/beintoption.h"
#include "animation/rideranimbase.h"
#include "ai/rideranim.h"
#include "sound/ssxaudio.h"
#include "ai/computer.h"
#include "main/ssxapp.h"
#include "ai/rider.h"
#include "main/game.h"
#include "ai/ai.h"
#include "object/instancenode.h"
#include "ai/airpredictor.h"
#include "path/aipath.h"
#include "path/trackpath.h"
#include "visualfx/splashfx.h"
#include "bx/math3d.h"
#include "replay/frameptr.h"
#include "be/beintnewrace.h"
#include "be/beintaggression.h"
#include "be/beintbagt.h"
#include "be/beintplayer.h"
#include "be/beintstat.h"
#include "replay/replay.h"
#include "bx/mathconst.h"
#include "bx/memory.h"
#include "intersect/worldline.h"

//100%
INCLUDE_ASM("ai/airpredictor", __13cAirPredictor);
#ifdef SKIP_ASM
/**
 * Constructs an air predictor: marks it unused and resets its flight state.
 *
 * Stores -1 at +0x30, then cAirPredictor_reset.
 */
cAirPredictor::cAirPredictor()
{
    GuessLandPatchRID = 0xFFFFFFFF;
    reset();
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", _$_13cAirPredictor);
#ifdef SKIP_ASM
/**
 * Destroys an air predictor; it owns nothing, so this only frees the object when asked.
 */
cAirPredictor::~cAirPredictor()
{
}
#endif
#if !RETAIL_VTABLES
/**
 * Host build: retail's destructor under g++ 2.95's name, with its delete flag, for the C callers that name it.
 *
 * @param flags  g++ destructor flags; bit 0 set frees the object's memory
 */
extern "C" void cAirPredictor__cAirPredictor(cAirPredictor* self, int flags) __asm__("_$_13cAirPredictor");
extern "C" void cAirPredictor__cAirPredictor(cAirPredictor* self, int flags)
{
    self->cAirPredictor::~cAirPredictor();
    if (flags & 1) {
        operator_delete((int*)self);
    }
}
#endif /* !RETAIL_VTABLES */

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_reset);
#ifdef SKIP_ASM
struct sQuadR {
    int x[4];
} __attribute__((aligned(16)));

struct sPair8 {
    int x[2];
};

extern sQuadR t4vect_ZAxis_2 __asm__("t4vect_ZAxis");
extern sQuadR t4vect_Zero_2 __asm__("t4vect_Zero");
extern sPair8 t2vect_Zero_2[] __asm__("t2vect_Zero");

/**
 * Clears the air predictor's flight: no landing found yet (patch -1), zero times, zero vectors and default
 * landing data.
 */
void cAirPredictor::reset()
{
    SimState = 0;
    *(int*)&CurAirTime = 0;
    *(int*)&TotalAirTime = 0;
    *(int*)&ApexTime = 0;
    *(int*)&PrevTickTime = 0;
    *(sQuadR*)&GuessLandNormal = t4vect_ZAxis_2;
    *(sQuadR*)&GuessLandVelocity = t4vect_Zero_2;
    GuessLandSurface = -1;
    GuessLandPatchRID = 0xFFFFFFFF;
    *(sPair8*)&GuessLandPatchUV[0] = t2vect_Zero_2[0];
}
#endif

extern "C" void cAirPredictor_simStep(cAirPredictor* vself);

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_simStep);
#ifdef SKIP_ASM


extern sQuadR t4vect_ZAxis_2 __asm__("t4vect_ZAxis");
// cAirPredictor_simOneTick is defined later in the unit (with its own vector type).
float cAirPredictor_simOneTick_3200(void* self, t4Vector* pos, t4Vector* vel, t4Vector* outPos, t4Vector* outVel) __asm__("cAirPredictor_simOneTick");
extern "C" float cBXNash_terrainIntersect1(void* world, cWorldLine* ray, tIntersectInfo* hit, int c);
extern "C" float cBXNash_staticObjectIntersect1(void* world, cWorldLine* ray, tIntersectInfo* hit, int c);

// PORT: PS2-only VU0 inline asm (vector add-assign).
static inline void vu0AddEq_3200(t4Vector& a, const t4Vector& b)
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
        : "=m"(a)
        : "m"(a), "m"(b));
#else
    a.x += b.x;
    a.y += b.y;
    a.z += b.z;
    a.w += b.w;
#endif /* EE_INLINE_ASM */
}

/**
 * Runs the air predictor's simulation forward until the flight changes direction, then looks for the landing.
 *
 * Saves CurSimPos/CurSimVel (0x50/0x60), then repeatedly adds 1/60 to TotalAirTime (+0x98) and steps the sim one tick
 * (cAirPredictor_simOneTick), recording ApexTime/GuessApexPos (+0x9C/+0x40) while the height keeps rising; it stops when the new
 * velocity's direction differs from the start (speed * 0.99 > dot of the old unit velocity and the new velocity) or
 * after 270000 / TerminalVel (+0xA8) ticks. It then casts a capsule (cWorldLine_cWorldLine) along the travelled segment,
 * lengthened by 2% at each end, against the world (cBXNash_terrainIntersect1 in SimState 0, cBXNash_staticObjectIntersect1 otherwise). A hit facing
 * the motion sets GuessLandPosition, rewinds TotalAirTime by the unused part of the step, blends GuessLandVelocity from
 * the old and new velocities, and sets SimState 1 with the hit's normal and surface (or 3 with the Z axis and surface
 * 13 when SimState was 2); the landing patch's flags, resource id and UV come from the hit object when SimState is 1,
 * else -1. The duplicated "else if (self)" branch is a marked fakematch steering, not game logic.
 *
 * @param vself  the cAirPredictor (this)
 */
// cAirPredictor::simStep (On Tour names; the loop is a do-while in SSX 3).
extern "C" void cAirPredictor_simStep(cAirPredictor* vself)
{
    cAirPredictor* self = vself;
    t4Vector prevPos = self->CurSimPos;
    t4Vector prevVel = self->CurSimVel;
    t4Vector uPrevVel = Vec4Normalize(self->CurSimVel);
    float numSubStep = 0.0f;
    float maxResampleSteps = 270000.0f / self->TerminalVel;
    float speed;
    do {
        self->TotalAirTime += 0.01666666753590107f;
        numSubStep += 1.0f;
        float prevZ = (self->CurSimPos).z;
        speed = cAirPredictor_simOneTick_3200(self, (&self->CurSimPos), (&self->CurSimVel), (&self->CurSimPos), (&self->CurSimVel));
        if (prevZ <= (self->CurSimPos).z) {
            self->ApexTime = self->TotalAirTime;
            self->GuessApexPos = self->CurSimPos;
        }
        if (maxResampleSteps < numSubStep) break;
    } while (!(speed * 0.9900000095367432f > Vec4Dot(uPrevVel, self->CurSimVel)));
    t4Vector segStart = prevPos;
    t4Vector segEnd = self->CurSimPos;
    t4Vector ray = segEnd - segStart;
    ray *= 0.019999999552965164f;
    segStart -= ray;
    vu0AddEq_3200(segEnd, ray);
    tIntersectInfo ti;
    cWorldLine w1(segEnd, segStart, 1.0f, kIntPrecision_Med);
    float hitParam;
    if (self->SimState == 0) {
        hitParam = cBXNash_terrainIntersect1(SSXApp->Game->BXNash, &w1, &ti, 0);
    } else {
        hitParam = cBXNash_staticObjectIntersect1(SSXApp->Game->BXNash, &w1, &ti, 0);
    }
    if (hitParam >= 0.0f && Vec4Dot(ray, ti.Inorm) < 0.0f) {
        self->GuessLandPosition = ti.Ipos;
        self->TotalAirTime = self->TotalAirTime - numSubStep * (hitParam * 0.01666666753590107f);
        self->GuessLandVelocity = prevVel * hitParam + self->CurSimVel * (1.0f - hitParam);
        if (self->SimState == 2) {
            self->SimState = 3;
            *(sQuadR*)(&self->GuessLandNormal) = t4vect_ZAxis_2;
            self->GuessLandSurface = 13;
        } else if (self) { // FAKEMATCH: identical arms, see header
            self->SimState = 1;
            self->GuessLandNormal = ti.Inorm;
            self->GuessLandSurface = ti.Stype;
        } else {
            self->SimState = 1;
            self->GuessLandNormal = ti.Inorm;
            self->GuessLandSurface = ti.Stype;
        }
        char* hitObj = ((char*)ti.Patch);
        if (hitObj != 0 && self->SimState == 1) {
            self->SurfaceFlags = *(short*)(hitObj + 0xA);
            self->GuessLandPatchRID = *(int*)(hitObj + 0x150);
            self->GuessLandPatchUV[0] = ti.u;
            self->GuessLandPatchUV[1] = ti.v;
        } else {
            self->SurfaceFlags = -1;
            self->GuessLandPatchRID = 0xFFFFFFFF;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_startLaunchIntoAir);
#ifdef SKIP_ASM
/**
 * Starts predicting a jump: resets the predictor, sets the terminal velocity and seeds the flight with the
 * launch state.
 *
 * @param launchPos  launch position (On Tour const t4Vector&)
 * @param launchVel  launch velocity (On Tour const t4Vector&)
 * @param terminalVel  maximum falling speed
 */
void cAirPredictor::startLaunchIntoAir(const t4Vector& launchPos, const t4Vector& launchVel, float terminalVel)
{
    reset();
    TerminalVel = terminalVel;
    initLaunch(launchPos, launchVel);
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_initLaunch__FPcP5sQuadT1);
#ifdef SKIP_ASM
/**
 * Seeds the predicted flight with a launch position and velocity, as both the start and the current
 * simulation state.
 *
 * @param launchPos  launch position (On Tour const t4Vector&)
 * @param launchVel  launch velocity (On Tour const t4Vector&)
 */
void cAirPredictor::initLaunch(const t4Vector& launchPos, const t4Vector& launchVel)
{
    SimState = 0;
    PrevTickPos = launchPos;
    PrevTickVel = launchVel;
    CurSimPos = launchPos;
    CurSimVel = launchVel;
    TotalAirTime = CurAirTime;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/airpredictor", cAirPredictor_updateFlightPath);
#ifdef SKIP_ASM
extern sQuadR t4vect_Origin_2 __asm__("t4vect_Origin");
extern sQuadR t4vect_XAxis_2 __asm__("t4vect_XAxis");


// cAirPredictor_simOneTick is defined later in the unit (with its own vector type).

/**
 * Advances the predicted flight by @p dt and returns the rider's position and velocity along it.
 *
 * Past 60 s of simulated time (+0x98) it gives up: in kSS_SimCheckObjects (+0xAC) it switches to
 * kSS_SimCheckObjectsDone with a fixed frame (t4vect_Origin, t4vect_XAxis, t4vect_ZAxis) and +0x90 = 13, otherwise it
 * re-launches from @p airPos / @p airVel (cAirPredictor_initLaunch) in kSS_SimCheckObjects. Otherwise, in kSS_SimDone a
 * sim more than 0.2 s behind the clock (+0xA0) is re-launched, and in kSS_Sim and kSS_SimCheckObjects
 * cAirPredictor_simStep (On Tour simStep) runs until the sim passes the clock + dt or the state changes.
 *
 * Then the air position/velocity (+0x70/+0x80) are stepped in fixed 1/60 s ticks with cAirPredictor_simOneTick (On Tour
 * simOneTick), +0xA4 counting the time done. A remainder over 0.01 s is blended linearly between this tick and a
 * predicted next one (position w = 1), else the current values are copied out. The clock +0xA0 then advances by @p dt.
 *
 * @param airPos  receives the predicted air position (On Tour airPos); also the launch position on a re-launch
 * @param airVel  receives the predicted air velocity (On Tour airVel); also the launch velocity on a re-launch
 * @param dt  seconds to advance
 */
void cAirPredictor::updateFlightPath(float dt, t4Vector& airPos, t4Vector& airVel)
{
    if (TotalAirTime > 60.0f) {
        if (SimState == kSS_SimCheckObjects) {
            SimState = kSS_SimCheckObjectsDone;
            *(sQuadR*)&GuessLandPosition = t4vect_Origin_2;
            *(sQuadR*)&GuessLandVelocity = t4vect_XAxis_2;
            *(sQuadR*)&GuessLandNormal = t4vect_ZAxis_2;
            GuessLandSurface = 13;
        } else {
            initLaunch(airPos, airVel);
            SimState = kSS_SimCheckObjects;
        }
    } else {
        if (SimState == kSS_SimDone && TotalAirTime - CurAirTime < -0.2f) {
            initLaunch(airPos, airVel);
        }
        int st = SimState;
        if (st == kSS_Sim) {
            simStep();
            while (SimState == kSS_Sim && TotalAirTime < CurAirTime + dt) {
                simStep();
            }
        } else if (st == kSS_SimCheckObjects) {
            simStep();
            while (SimState == kSS_SimCheckObjects && TotalAirTime < CurAirTime + dt) {
                simStep();
            }
        }
    }
    float sinceLastTick = CurAirTime - PrevTickTime + dt;
    while (sinceLastTick >= 1.0f / 60.0f) {
        sinceLastTick -= 1.0f / 60.0f;
        simOneTick(((PrevTickPos)), ((PrevTickVel)), ((PrevTickPos)), ((PrevTickVel)));
        PrevTickTime += 1.0f / 60.0f;
    }
    if (sinceLastTick > 0.01f) {
        t4Vector nextSimPos;
        t4Vector nextSimVel;
        simOneTick(((PrevTickPos)), ((PrevTickVel)), nextSimPos, nextSimVel);
        float k = sinceLastTick * 59.999996f;
        airPos = nextSimPos * k + PrevTickPos * (1.0f - k);
        airVel = nextSimVel * k + PrevTickVel * (1.0f - k);
        airPos.w = 1.0f;
    } else {
        airPos = PrevTickPos;
        airVel = PrevTickVel;
    }
    CurAirTime += dt;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_land__FPv);
#ifdef SKIP_ASM
/**
 * Clears the air predictor's TotalAirTime (+0x98) when the rider lands.
 *
 * cWipeoutMotion_resolveAirMotion calls it with the rider's mPosition and mVelocity, which are ignored (the C
 * declaration takes only self).
 */
void cAirPredictor::land()
{
    *(int*)&TotalAirTime = 0;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_simOneTick);
#ifdef SKIP_ASM
/**
 * Advances a flight by one 1/60 s tick and returns the new speed.
 *
 * nextPos = curPos + curVel / 60. nextVel = curVel plus a drag of -vel.x / 300 and -vel.y / 300 and gravity -31.67 per
 * tick (-14.17 while still rising). When the new speed exceeds TerminalVel (+0xA8) the velocity is scaled down to it.
 * Input and output may be the same vectors (cAirPredictor_simStep passes them so).
 *
 * @param pos  the current position
 * @param vel  the current velocity
 * @param outPos  receives the next position
 * @param outVel  receives the next velocity
 * @return the length of the new velocity, at most TerminalVel
 */
float cAirPredictor::simOneTick(const t4Vector& pos, const t4Vector& vel, t4Vector& outPos, t4Vector& outVel)
{
    outPos = pos + vel * (1.0f / 60.0f);
    float dx = vel.x * -0.0033333336f;
    float dy = vel.y * -0.0033333336f;
    float gravity = -31.666668f;
    if (vel.z > 0.0f) gravity = -14.166667f;
    outVel = vel + t4Vector(dx, dy, gravity, 0.0f);
    float len = Vec4Length(outVel);
    if (TerminalVel < len)
    {
        outVel *= TerminalVel / len;
        len = TerminalVel;
    }
    return len;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", func_00113A98);
#ifdef SKIP_ASM
/**
 * Does nothing (an empty body). Nothing in the source calls it.
 */
extern "C" void func_00113A98(void) {

}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_writeToReplayFrame);
#ifdef SKIP_ASM
/**
 * Writes the whole air predictor (0xB0 bytes) into a replay frame: calls @p obj's virtual slot 1 with (self, 176).
 *
 * @param obj  the replay frame (cReplayFramePtr)
 */
void cAirPredictor::writeToReplayFrame(cReplayFramePtr* obj)
{
    obj->write((const char*)this, 176);
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", cAirPredictor_readFromReplayFrame);
#ifdef SKIP_ASM
/**
 * Reads the whole air predictor (0xB0 bytes) back from a replay frame: calls @p obj's virtual slot 2 with (self, 176).
 *
 * @param obj  the replay frame (cReplayFramePtr)
 */
void cAirPredictor::readFromReplayFrame(cReplayFramePtr* obj)
{
    obj->read((char*)this, 176);
}
#endif
