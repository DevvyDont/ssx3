#ifndef AI_MOTION_GROUNDMOTION_H
#define AI_MOTION_GROUNDMOTION_H
#pragma interface

// cGroundMotion: how a rider rides (MS_Ground). step adds up the snow's push, the friction, the board's edge and the
// boost, turns the board and finds the ground again; resolve deals with what the rider runs into.
// Where the names and offsets come from: docs/classes/motions.md.

#include "ai/rider.h"
#include "bx/math3d.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;

struct cGroundMotionState {     // what a replay frame keeps
    float ChatterTime;          // 0x00 the phase of the board's rattling (cRider::ChatterMag)
    float PowderDepth1G;        // 0x04 how deep the board sinks until the snow carries 1 g ...
    float PowderDepth3G;        // 0x08 ... and 3 g, its deepest
    int ForceNaturalAir;        // 0x0C the ground has gone: resolve switches to MS_Air
    int AITickOnGainFocus;      // 0x10
    int AITickOnLoseFocus;      // 0x14 -1 after a jump pop
};

class cGroundMotion : public cGroundMotionState, virtual public cRider {
public:
    char pad_1C[0x4];

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cGroundMotion() __asm__("cGroundMotion_cGroundMotion");
#else
    cGroundMotion();
#endif
    // Implicit on the PS2, where cRiderHandler's destructor expands it; the host's is in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cGroundMotion();
#endif

    void gainFocus(eMotionState prev) __asm__("cGroundMotion_gainFocus");
    void step() __asm__("cGroundMotion_step");
    void resolve() __asm__("cGroundMotion_resolve");
    void loseFocus(eMotionState next) __asm__("cGroundMotion_loseFocus");

    // The forces, as accelerations.
    float getSnowForce(const tSurfData* snow, float d, float v, float dt) __asm__("cGroundMotion_getSnowForce");
    float getBoostForce(const tSurfData* snow) __asm__("cGroundMotion_getBoostForce");
    float getSlipForce(const tSurfData* snow, float v, float gforce) __asm__("cGroundMotion_getSlipForce");
    float getDigForce(const tSurfData* snow, float dv, float sv, float lean) __asm__("cGroundMotion_getDigForce");

    bool setupGroundVectors(tIntersectInfo& ti, float& latOffset) __asm__("cGroundMotion_setupGroundVectors");
    void checkWallCollisions() __asm__("cGroundMotion_checkWallCollisions");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cGroundMotion_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cGroundMotion_readFromReplayFrame");
};

CHECK_SIZE(cGroundMotionState, 0x18);
CHECK_SIZE(cGroundMotion, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$6cRider", "cGroundMotion_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$13cScriptObject", "cGroundMotion_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$13cGroundMotion$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

extern int kOnGroundSphereMask;                 // the rider's collision spheres that meet walls on the ground

// Curves over the speed in km/h (cfmGraphEval).
extern const t2Vector* kDigMult;                // the edges' hold
extern const t2Vector* kSteerTuneMinAttribEffect; // the lean angle's share for a rider with no edging attribute ...
extern const t2Vector* kSteerTuneMaxAttribEffect; // ... and with a full one
extern const t2Vector* kMaxTurnKickAngle;       // how far the board turns out of its track, in degrees
extern const t2Vector* kKickAngleSpeed;
extern const t2Vector* kLowSpeedRotation;       // turning on the spot
extern const t2Vector* kPowderTiltBwd;          // leaning back in powder

#endif // AI_MOTION_GROUNDMOTION_H
