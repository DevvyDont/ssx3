#include "vtable.h"
#include "common.h"
#include "vu0.h"
#include "ai/airpredictor.h"
#include "ai/rider.h"
#include "bx/math3d.h"
#include "bx/memory.h"
#include "intersect/bxnash.h"
#include "intersect/worldline.h"
#include "main/game.h"
#include "main/ssxapp.h"
#include "main/updaterate.h"
#include "replay/frameptr.h"
#include "visualfx/splashfx.h"
#include "world/patchrecord.h"

// The flight. On Tour's names; per second, as kUpdateTime is.
const float kAirDamping = -0.2f;                // of the horizontal speed
const float kAirGravUp = -850.0f;               // half the gravity while the rider still rises
const float kAirGravDown = -1900.0f;
const float kLongestIntersectRay = 4500.0f;     // how far one ray of the search may reach
const float kMaxRayCosineError = 0.99f;         // and how far the path may bend away from it
const float kMaxPossibleAirSec = 60.0f;

//100%
INCLUDE_ASM("ai/airpredictor", __13cAirPredictor);
#ifdef SKIP_ASM
cAirPredictor::cAirPredictor()
{
    GuessLandPatchRID = 0xFFFFFFFF;
    reset();
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", _$_13cAirPredictor);
#ifdef SKIP_ASM
cAirPredictor::~cAirPredictor()
{
}
#endif
#if !RETAIL_VTABLES
/** Host build: retail's destructor under g++ 2.95's name, with its delete flag (bit 0), for the C callers of it. */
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
INCLUDE_ASM("ai/airpredictor", reset__13cAirPredictor);
#ifdef SKIP_ASM
void cAirPredictor::reset()
{
    SimState = kSS_Sim;
    CurAirTime = 0.0f;
    TotalAirTime = 0.0f;
    ApexTime = 0.0f;
    PrevTickTime = 0.0f;
    GuessLandNormal = t4vect_ZAxis;
    GuessLandVelocity = t4vect_Zero;
    GuessLandSurface = eST_Undefined;
    GuessLandPatchRID = 0xFFFFFFFF;
    GuessLandPatchUV = t2vect_Zero[0];
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", simStep__13cAirPredictor);
#ifdef SKIP_ASM
/**
 * Flies on as long as the path is straight enough for one ray, then looks along that ray for the landing: in the
 * terrain, or once that has taken too long (kSS_SimCheckObjects) in the objects.
 */
void cAirPredictor::simStep()
{
    t4Vector prevPos = CurSimPos;
    t4Vector prevVel = CurSimVel;
    t4Vector uPrevVel = Vec4Normalize(CurSimVel);
    float numSubStep = 0.0f;
    float maxResampleSteps = kLongestIntersectRay * kFrameUpdateHz / TerminalVel;
    float speed;
    do {
        TotalAirTime += kUpdateTime;
        numSubStep += 1.0f;
        float prevZ = CurSimPos.z;
        speed = simOneTick(CurSimPos, CurSimVel, CurSimPos, CurSimVel);
        if (prevZ <= CurSimPos.z) {
            ApexTime = TotalAirTime;
            GuessApexPos = CurSimPos;
        }
        if (maxResampleSteps < numSubStep)
            break;
    } while (!(speed * kMaxRayCosineError > Vec4Dot(uPrevVel, CurSimVel)));

    t4Vector p0 = prevPos;
    t4Vector p1 = CurSimPos;
    t4Vector ray = p1 - p0;
    ray *= 0.02f; // a little longer at both ends
    p0 -= ray;
    Vec4AddInPlaceSplitNoReorder(p1, ray); // p1 += ray: retail leaves the slot after the next call empty
    tIntersectInfo ti;
    cWorldLine w1(p1, p0, 1.0f, kIntPrecision_Med);
    float param;
    if (SimState == kSS_Sim)
        param = SSXApp->Game->BXNash->terrainIntersect1(w1, ti, 0);
    else
        param = SSXApp->Game->BXNash->staticObjectIntersect1(w1, ti, false);
    if (param >= 0.0f && Vec4Dot(ray, ti.Inorm) < 0.0f) {
        GuessLandPosition = ti.Ipos;
        TotalAirTime -= numSubStep * (param * kUpdateTime);
        GuessLandVelocity = prevVel * param + CurSimVel * (1.0f - param);
        if (SimState == kSS_SimCheckObjects) {
            SimState = kSS_SimCheckObjectsDone;
            GuessLandNormal = t4vect_ZAxis;
            GuessLandSurface = eST_Impassable;
        } else if (this) { // FAKEMATCH: identical arms; with one arm two registers swap in this function
            SimState = kSS_SimDone;
            GuessLandNormal = ti.Inorm;
            GuessLandSurface = ti.Stype;
        } else {
            SimState = kSS_SimDone;
            GuessLandNormal = ti.Inorm;
            GuessLandSurface = ti.Stype;
        }
        if (ti.Patch != 0 && SimState == kSS_SimDone) {
            SurfaceFlags = ti.Patch->m_sSurfaceFlags;
            GuessLandPatchRID = ti.Patch->m_RID;
            GuessLandPatchUV.x = ti.u;
            GuessLandPatchUV.y = ti.v;
        } else {
            SurfaceFlags = kNoSurfaceFlags;
            GuessLandPatchRID = 0xFFFFFFFF;
        }
    }
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", startLaunchIntoAir__13cAirPredictorRC8t4VectorT1f);
#ifdef SKIP_ASM
void cAirPredictor::startLaunchIntoAir(const t4Vector& launchPos, const t4Vector& launchVel, float terminalVel)
{
    reset();
    TerminalVel = terminalVel;
    initLaunch(launchPos, launchVel);
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", initLaunch__13cAirPredictorRC8t4VectorT1);
#ifdef SKIP_ASM
void cAirPredictor::initLaunch(const t4Vector& launchPos, const t4Vector& launchVel)
{
    SimState = kSS_Sim;
    PrevTickPos = launchPos;
    PrevTickVel = launchVel;
    CurSimPos = launchPos;
    CurSimVel = launchVel;
    TotalAirTime = CurAirTime;
}
#endif

//100% - objdiff report; single-function view differs only in a relocation name
INCLUDE_ASM("ai/airpredictor", updateFlightPath__13cAirPredictorfR8t4VectorT2);
#ifdef SKIP_ASM
/**
 * Moves the rider dt along the flight, and searches on for the landing, at least one step a call and always ahead of
 * the rider. After a minute without terrain below, it takes any object, and after another it gives up: the origin.
 *
 * @param airPos  in: where to launch again, if the search has to start over; out: where the rider is after dt
 */
void cAirPredictor::updateFlightPath(float dt, t4Vector& airPos, t4Vector& airVel)
{
    if (TotalAirTime > kMaxPossibleAirSec) {
        if (SimState == kSS_SimCheckObjects) {
            SimState = kSS_SimCheckObjectsDone;
            GuessLandPosition = t4vect_Origin;
            GuessLandVelocity = t4vect_XAxis;
            GuessLandNormal = t4vect_ZAxis;
            GuessLandSurface = eST_Impassable;
        } else {
            initLaunch(airPos, airVel);
            SimState = kSS_SimCheckObjects;
        }
    } else {
        // The rider has flown through the landing: look for the next one.
        if (SimState == kSS_SimDone && TotalAirTime - CurAirTime < -0.2f)
            initLaunch(airPos, airVel);
        if (SimState == kSS_Sim) {
            simStep();
            while (SimState == kSS_Sim && TotalAirTime < CurAirTime + dt)
                simStep();
        } else if (SimState == kSS_SimCheckObjects) {
            simStep();
            while (SimState == kSS_SimCheckObjects && TotalAirTime < CurAirTime + dt)
                simStep();
        }
    }

    float sinceLastTick = CurAirTime - PrevTickTime + dt;
    while (sinceLastTick >= kUpdateTime) {
        sinceLastTick -= kUpdateTime;
        simOneTick(PrevTickPos, PrevTickVel, PrevTickPos, PrevTickVel);
        PrevTickTime += kUpdateTime;
    }
    if (sinceLastTick > 0.01f) {
        t4Vector nextSimPos;
        t4Vector nextSimVel;
        simOneTick(PrevTickPos, PrevTickVel, nextSimPos, nextSimVel);
        float p = sinceLastTick * (1.0f / kUpdateTime);
        airPos = nextSimPos * p + PrevTickPos * (1.0f - p);
        airVel = nextSimVel * p + PrevTickVel * (1.0f - p);
        airPos.w = 1.0f;
    } else {
        airPos = PrevTickPos;
        airVel = PrevTickVel;
    }
    CurAirTime += dt;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", land__13cAirPredictorRC8t4VectorT1);
#ifdef SKIP_ASM
void cAirPredictor::land(const t4Vector& landPos, const t4Vector& landVel)
{
    TotalAirTime = 0.0f;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", simOneTick__13cAirPredictorRC8t4VectorT1R8t4VectorT3);
#ifdef SKIP_ASM
/**
 * One update of a flight. The result may go where the start came from.
 *
 * @return the new speed
 */
float cAirPredictor::simOneTick(const t4Vector& curPos, const t4Vector& curVel, t4Vector& nextPos, t4Vector& nextVel)
{
    nextPos = curPos + curVel * kUpdateTime;
    float dx = curVel.x * (kAirDamping * kUpdateTime);
    float dy = curVel.y * (kAirDamping * kUpdateTime);
    float dz = curVel.z > 0.0f ? kAirGravUp * kUpdateTime : kAirGravDown * kUpdateTime;
    nextVel = curVel + t4Vector(dx, dy, dz, 0.0f);
    float vLen = Vec4Length(nextVel);
    if (TerminalVel < vLen) {
        nextVel *= TerminalVel / vLen;
        vLen = TerminalVel;
    }
    return vLen;
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", func_00113A98);
#ifdef SKIP_ASM
/** Empty, and nothing calls it. */
extern "C" void func_00113A98(void)
{
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", writeToReplayFrame__13cAirPredictorP15cReplayFramePtr);
#ifdef SKIP_ASM
void cAirPredictor::writeToReplayFrame(cReplayFramePtr* data)
{
    data->write((const char*)this, sizeof(cAirPredictor));
}
#endif

//100%
INCLUDE_ASM("ai/airpredictor", readFromReplayFrame__13cAirPredictorP15cReplayFramePtr);
#ifdef SKIP_ASM
void cAirPredictor::readFromReplayFrame(cReplayFramePtr* data)
{
    data->read((char*)this, sizeof(cAirPredictor));
}
#endif
