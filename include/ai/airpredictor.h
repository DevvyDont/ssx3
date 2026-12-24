#ifndef AI_AIRPREDICTOR_H
#define AI_AIRPREDICTOR_H

// cAirPredictor: flies a rider's jump ahead of the rider, in updates of 1/60 s, until it meets the ground: where, when
// and on what the rider will land, and where the top of the jump is. The flight itself follows the same path. The
// motions, the computer riders, the camera, the sound and the tricks ask it.
// Where the names and offsets come from: docs/classes/airpredictor.md.

#include "layout.h"
#include "bx/math3d.h"
#include "bx/memory.h"

struct cReplayFramePtr;

struct cAirPredictor {
    // kSS_Sim looks for the landing in the terrain. When a minute's flight has found none, kSS_SimCheckObjects starts
    // over and takes any object. The two Done states have a landing, or have given up.
    enum eSimState { kSS_Sim = 0, kSS_SimDone = 1, kSS_SimCheckObjects = 2, kSS_SimCheckObjectsDone = 3 };
    enum { kNoSurfaceFlags = -1 };  // SurfaceFlags when the landing is not on a patch (name ours)

    t4Vector GuessLandPosition;     // 0x00 the landing
    t4Vector GuessLandVelocity;     // 0x10
    t4Vector GuessLandNormal;       // 0x20
    unsigned int GuessLandPatchRID; // 0x30 -1: not on a patch
    t2Vector GuessLandPatchUV;      // 0x34
    char unk_3C[0x4];
    t4Vector GuessApexPos;          // 0x40 the top of the jump
    t4Vector CurSimPos;             // 0x50 how far the search has got (TotalAirTime)
    t4Vector CurSimVel;             // 0x60
    t4Vector PrevTickPos;           // 0x70 the rider's last whole update (PrevTickTime)
    t4Vector PrevTickVel;           // 0x80
    int GuessLandSurface;           // 0x90 eSurfaceType
    short SurfaceFlags;             // 0x94 the patch's (tIntersectInfo::isPatch...)
    char unk_96[0x2];
    float TotalAirTime;             // 0x98 seconds from the launch to the landing, once it is found
    float ApexTime;                 // 0x9C
    float CurAirTime;               // 0xA0 where the rider is
    float PrevTickTime;             // 0xA4
    float TerminalVel;              // 0xA8
    int SimState;                   // 0xAC eSimState

    cAirPredictor();
    ~cAirPredictor();
    static void operator delete(void* p) { operator_delete((int*)p); }

    bool isSimDone() const { return SimState == kSS_SimDone || SimState == kSS_SimCheckObjectsDone; }
    float getAirTimeLeft() const { return TotalAirTime - CurAirTime; }
    float getCurrentAirTime() const { return CurAirTime; }
    const t4Vector& getLandNormal() const { return GuessLandNormal; }
    const t4Vector& getLandVelocity() const { return GuessLandVelocity; }
    int getLandSurfaceType() const { return GuessLandSurface; }
    short getSurfaceFlags() const { return SurfaceFlags; }

    void reset() __asm__("cAirPredictor_reset");
    void startLaunchIntoAir(const t4Vector& launchPos, const t4Vector& launchVel, float terminalVel)
        __asm__("cAirPredictor_startLaunchIntoAir");
    void initLaunch(const t4Vector& launchPos, const t4Vector& launchVel)
        __asm__("cAirPredictor_initLaunch__FPcP5sQuadT1");
    void updateFlightPath(float dt, t4Vector& airPos, t4Vector& airVel) __asm__("cAirPredictor_updateFlightPath");
    void land(const t4Vector& landPos, const t4Vector& landVel) __asm__("cAirPredictor_land__FPv");
    void simStep() __asm__("cAirPredictor_simStep");
    float simOneTick(const t4Vector& curPos, const t4Vector& curVel, t4Vector& nextPos, t4Vector& nextVel)
        __asm__("cAirPredictor_simOneTick");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cAirPredictor_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cAirPredictor_readFromReplayFrame");
};

CHECK_OFFSET(cAirPredictor, GuessApexPos, 0x40);
CHECK_OFFSET(cAirPredictor, GuessLandSurface, 0x90);
CHECK_OFFSET(cAirPredictor, TotalAirTime, 0x98);
CHECK_OFFSET(cAirPredictor, SimState, 0xAC);
CHECK_SIZE(cAirPredictor, 0xB0);

#endif /* AI_AIRPREDICTOR_H */
