#ifndef AI_CONTROL_SPINCONTROL_H
#define AI_CONTROL_SPINCONTROL_H
#pragma interface

// cSpinControl: in the air after a jump (CS_Spin): spins, flips, grabs and leaning.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bx/math3d.h"
#include "bool32.h"
#include "eefpu.h"
#include "layout.h"
#include "units.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tSpinCmd;

struct cSpinControlState {
    // What the left stick does: leans the rider (AirAdj), spins him (Spin after a wound-up jump, LateSpin with the
    // button), or nothing during a grab.
    enum eAirAdjState { kAS_AirAdj = 0, kAS_Spin = 1, kAS_LateSpin = 2, kAS_None = 3 };
    // Locked: the hand is on its way and the grab will count.
    enum eGrabState {
        kGS_Start = 0, kGS_Locked = 1, kGS_Hold = 2, kGS_TweakLocked = 3, kGS_TweakHold = 4, kGS_Over = 5
    };
    enum eSpinState { kSS_Into = 0, kSS_Cycle = 1, kSS_OutOf = 2, kSS_None = 3 };
    enum { kNoGrab = -1 };

    eAirAdjState AirAdjState;   // 0x00
    eGrabState GrabState;       // 0x04
    int CurrentGrab;            // 0x08 a grab, or kNoGrab
    eSpinState SpinState;       // 0x0C

    // Angles in radians: a spin to the right and a flip forward count up.
    float DesFlip;              // 0x10 where the trick ends
    float DesSpin;              // 0x14
    float CurFlip;              // 0x18 and where it is
    float CurSpin;              // 0x1C
    float TrickSpin;            // 0x20 how far the body is turned, for the pose
    float TrickFlip;            // 0x24
    float AirAdjSpin;           // 0x28 and how far he leans
    float AirAdjFlip;           // 0x2C
    float TotalSpinAng;         // 0x30 since the trick began, for the points
    float TotalFlipAng;         // 0x34
    float MaxSpinAngVel;        // 0x38 radians a second
    float MaxFlipAngVel;        // 0x3C
    float FlipAxisWeight;       // 0x40 0 flips about the side, 1 about the front (calcFlipAxisWeight)
    bool32 IsPartialLateSpin;   // 0x44 a spin joined a flip or a grab, or a flip a spin

    float DesSpinInputSec;      // 0x48 how long the stick has asked for a spin
    float DesFlipInputSec;      // 0x4C and for a flip
    float FlipSpinInputAng;     // 0x50 which way it points
    float NullFlipSpinInputSec; // 0x54 how long it has been let go
};

class cSpinControl : public cSpinControlState, virtual public cRider {
public:
    char pad_5C[0x4];

    void loseFocus(eControlState next) __asm__("cSpinControl_loseFocus");
    // The player has turned the rider in the air by hand.
    bool isManualAirAdjSpin() const { return deg2rad(5.0f) < AbsF(AirAdjSpin); }
    float getSpinAttrib() const;        // inline, in spincontrol.cpp
    void applyFlipSpinAngle(tPose& root) __asm__("cSpinControl_applyFlipSpinAngle");
    float calcFlipAxisWeight() const __asm__("cSpinControl_calcFlipAxisWeight");
    bool isGrabPlaying(int grabHeld, bool isTweaked) __asm__("cSpinControl_isGrabPlaying");
    void initDesSpin(float flip, float spin) __asm__("cSpinControl_initDesSpin");
    bool checkChangeFakieAir() __asm__("cSpinControl_checkChangeFakieAir");
    void predictSpinSec(float& cur, float& next) __asm__("cSpinControl_predictSpinSec");
    void predictFlipSec(float& cur, float& next) __asm__("cSpinControl_predictFlipSec");
    bool isGrabHeld() const __asm__("cSpinControl_isGrabHeld");
    bool isTweakHeld() const __asm__("cSpinControl_isTweakHeld");
    bool isUberHeld() const __asm__("cSpinControl_isUberHeld");
    float getFlipSpinAng(bool& isNull) const __asm__("cSpinControl_getFlipSpinAng");
    float getFlipSpinInputAng(bool& isNull) const __asm__("cSpinControl_getFlipSpinInputAng");
    float getInvertScale() const __asm__("cSpinControl_getInvertScale");
    float getOffAxisScale() const __asm__("cSpinControl_getOffAxisScale");
    void update(const tSpinCmd& cmd) __asm__("cSpinControl_update");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cSpinControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cSpinControl_readFromReplayFrame");
    void gainFocus(eControlState prev) __asm__("cSpinControl_gainFocus");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cSpinControl();
#endif
};

CHECK_OFFSET(cSpinControlState, NullFlipSpinInputSec, 0x54);
CHECK_SIZE(cSpinControlState, 0x58);
CHECK_SIZE(cSpinControl, 0x60 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$6cRider", "cSpinControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$13cScriptObject", "cSpinControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$12cSpinControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

extern const float kMaxAdjFlipAng;
extern const float kMaxAdjSpinAng;
extern float kAirAdjFwdMaxAng;
extern float kFlipNoDecayThresh;
extern float kIntoSpinAbortAng;
extern float kMaxPressFlipAng;
extern float kSpinNoDecayThresh;
extern float kSpinOutOfAng;

#endif // AI_CONTROL_SPINCONTROL_H
