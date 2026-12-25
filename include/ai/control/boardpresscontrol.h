#ifndef AI_CONTROL_BOARDPRESSCONTROL_H
#define AI_CONTROL_BOARDPRESSCONTROL_H
#pragma interface

// cBoardPressControl: riding on the nose or the tail of the board (CS_BoardPress): a balance to keep, and pivots from
// one end to the other.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bool32.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tBoardPressCmd;

struct cBoardPressControlState {
    enum eBoardPressState { kBP_Into = 0, kBP_Balance = 1, kBP_IntoAir = 2, kBP_Exit = 3 };

    eBoardPressState State;     // 0x00
    float BalanceSec;           // 0x04 how long he has kept the balance: the longer, the harder it gets
    float OffBalanceSec;        // 0x08 how long he has leaned all the way over
    float PressTimer;           // 0x0C how long the stick has been let go
    bool32 IsOllieHeld;         // 0x10
};

class cBoardPressControl : public cBoardPressControlState, virtual public cRider {
public:
    char pad_18[0x8];

    void update(const tBoardPressCmd& cmd);
    void loseFocus(eControlState next);
    void changeFakieBoardPress();
    bool checkForFakie();
    bool checkForOllie(const tBoardPressCmd& cmd);
    bool checkForPivot(const tBoardPressCmd& cmd);
    bool checkForWipeout(const tBoardPressCmd& cmd);
    bool checkForExit(const tBoardPressCmd& cmd);
    void forceExit();
    void autoCompletePivot();
    void blendOutOfPivot();
    void writeToReplayFrame(cReplayFramePtr* data);
    void readFromReplayFrame(cReplayFramePtr* data);
    void gainFocus(eControlState prev);
    bool checkAirMotion();
    void handleIntoState(const tBoardPressCmd& cmd);
    void handleBalanceState(const tBoardPressCmd& cmd);
    void handleIntoAirState(const tBoardPressCmd& cmd);
    void handleExitState(const tBoardPressCmd& cmd);

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cBoardPressControl();
#endif
};

CHECK_OFFSET(cBoardPressControlState, IsOllieHeld, 0x10);
CHECK_SIZE(cBoardPressControlState, 0x14);
CHECK_SIZE(cBoardPressControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$6cRider", "cBoardPressControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$13cScriptObject", "cBoardPressControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$18cBoardPressControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif // AI_CONTROL_BOARDPRESSCONTROL_H
