#ifndef AI_CONTROL_HANDPLANTCONTROL_H
#define AI_CONTROL_HANDPLANTCONTROL_H
#pragma interface

// cHandplantControl: on one hand (CS_Handplant): the balance, and which way he comes off.
// Where the names come from: docs/classes/ridercontrols.md.

#include "ai/rider.h"
#include "bool32.h"
#include "layout.h"
#include "vtable.h"

struct cReplayFramePtr;
struct tHandplantCmd;
struct tIntersectInfo;

struct cHandplantControlState {
    enum eHandplantType { kHT_HS = 0, kHT_TS = 1, kHT_Num = 2 };        // his heels or his toes to the wall

    float EnterSec;             // 0x00 how long the way into it takes
    float CurBalance;           // 0x04 the way the stick pulls him, -1 to 1, a little behind it
    bool32 IsMissedHandplant;   // 0x08
    bool32 IsRailSpline;        // 0x0C on a rail, not on the edge of a pipe
    eHandplantType HandplantType;   // 0x10
};

class cHandplantControl : public cHandplantControlState, virtual public cRider {
public:
    char pad_18[0x8];

    void gainFocus(eControlState prev) __asm__("cHandplantControl_gainFocus");
    void init(float enterSec, const tIntersectInfo& ti, bool isToeside) __asm__("cHandplantControl_init");
    void update(const tHandplantCmd& cmd) __asm__("cHandplantControl_update");
    void loseFocus(eControlState next) __asm__("cHandplantControl_loseFocus");
    void playHandplantAnim(eHandplantMode mode, eHandplantType type) __asm__("cHandplantControl_playHandplantAnim");
    void writeToReplayFrame(cReplayFramePtr* data) __asm__("cHandplantControl_writeToReplayFrame");
    void readFromReplayFrame(cReplayFramePtr* data) __asm__("cHandplantControl_readFromReplayFrame");

    // Implicit on the PS2 (cRiderHandler's destructor expands it); the host has it in ai/all_in_one_ai_begin.cpp.
#if !RETAIL_VTABLES
    ~cHandplantControl();
#endif
};

CHECK_OFFSET(cHandplantControlState, HandplantType, 0x10);
CHECK_SIZE(cHandplantControlState, 0x14);
CHECK_SIZE(cHandplantControl, 0x20 + sizeof(cRider));
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$6cRider", "cHandplantControl_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$13cScriptObject", "cHandplantControl_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$17cHandplantControl$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

// How a handplant looks, kHandplantAnim[HandplantMode][HandplantType].
struct tHandplantAnimInfo {
    int TypeAnim;               // 0x0 a tAIAnimID
    bool32 IsRotate180;         // 0x4 it needs him the other way round
};

CHECK_SIZE(tHandplantAnimInfo, 0x8);

extern int kNullNameField_ai;
extern int kNullNameField_ai_word1;
extern tHandplantAnimInfo kHandplantAnim[7][2];

#endif // AI_CONTROL_HANDPLANTCONTROL_H
