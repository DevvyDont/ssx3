#ifndef AI_CONTROL_RAILSLIDECONTROL_H
#define AI_CONTROL_RAILSLIDECONTROL_H
#pragma interface

// cRailslideControl: on a rail (CS_Railslide): the balance, turning along it and across it.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tRailslideCmd;

struct cRailslideControlState {
    enum { kNoGrind = -1 };

    float RSpinAngle;           // 0x00 how far he has turned on the rail, radians
    int PrevGrindHeld;          // 0x04 the uber grind asked for last tick, or kNoGrind
};

class cRailslideControl : public cRailslideControlState, virtual public cRider {
public:
    char pad_0C[0x4];

    void gainFocus(eControlState prev);
    void update(const tRailslideCmd& cmd);
    void loseFocus(eControlState next);
    void chooseRailSpin(bool isCCW);
    bool checkForUberGrind(int grindHeld);
    void playGainFocusAnim(bool isLanding);
    bool checkAirMotion(const tRailslideCmd& cmd);
    void writeToReplayFrame(cReplayFramePtr* data);
    void readFromReplayFrame(cReplayFramePtr* data);

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cRailslideControl();
#endif
};

CHECK_OFFSET(cRailslideControlState, PrevGrindHeld, 0x04);
CHECK_SIZE(cRailslideControlState, 0x08);
CHECK_SIZE(cRailslideControl, 0x10 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$6cRider", "cRailslideControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$13cScriptObject", "cRailslideControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cRailslideControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_RAILSLIDECONTROL_H
