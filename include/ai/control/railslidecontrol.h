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

    void gainFocus(eControlState prev) __asm__("cRailslideControl_gainFocus");
    void update(const tRailslideCmd& cmd) __asm__("cRailslideControl_update");
    void loseFocus(eControlState next) __asm__("cRailslideControl_loseFocus");
    void chooseRailSpin(bool isCCW) __asm__("cRailslideControl_chooseRailSpin");
    bool checkForUberGrind(int grindHeld) __asm__("cRailslideControl_checkForUberGrind");
    void playGainFocusAnim(bool isLanding) __asm__("cRailslideControl_playGainFocusAnim");
    bool checkAirMotion(const tRailslideCmd& cmd) __asm__("cRailslideControl_checkAirMotion");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cRailslideControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cRailslideControl_readFromReplayFrame");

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
