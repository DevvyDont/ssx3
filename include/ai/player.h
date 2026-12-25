#ifndef AI_PLAYER_H
#define AI_PLAYER_H
#pragma interface

// cPlayer: a rider a person steers, here or on another machine: a pad's inputs become the rider's commands, and the
// rider's bumps shake the pad. cMissionRider is one too, steered by a recording. Where the names and offsets come from:
// docs/classes/player.md.

#include "layout.h"
#include "vtable.h"
#include "ai/rider.h"
#include "ai/riderhandler.h"

struct cInput;
struct cPadDevice;
struct cReplayCache;

union tControlCmd;
struct cReplayFramePtr;

class cPlayer : public cRiderHandler {
public:
    // 0x000 cRiderHandler
    cInput* Input;             // 0xDF0
    cPadDevice* Pad;           // 0xDF4 the pad to shake, or 0
    cReplayCache* ReplayCache; // 0xDF8 the race's commands, for the replay
    float mVibrationBump;      // 0xDFC the pad's two levels, in this order: updatePadVibration takes them as an array
    float mVibrationRumble;    // 0xE00
    // 0xE10 cRider, the virtual base

    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPlayer() __asm__("cPlayer_cPlayer");
#else
    cPlayer();
#endif /* RETAIL_VTABLES */
    ~cPlayer();

    virtual void getControlCmd(tControlCmd& cmd);
    virtual void writeToReplayFrame(cReplayFramePtr* data);
    virtual void readFromReplayFrame(cReplayFramePtr* data);
    virtual void vibrationReset();
    virtual void vibrationBump(float val);
    virtual void vibrationRumble(float val);
    virtual void vibrationUpdate();
    virtual float scorePath(cAIPath* path);

    void setInput(cInput* input, cPadDevice* device);
    cInput* getInput();
    int getGrabHeld();
    int getUberGrindHeld();
};

CHECK_OFFSET(cPlayer, Input, 0xDF0);
CHECK_OFFSET(cPlayer, Pad, 0xDF4);
CHECK_OFFSET(cPlayer, ReplayCache, 0xDF8);
CHECK_OFFSET(cPlayer, mVibrationBump, 0xDFC);
CHECK_OFFSET(cPlayer, mVibrationRumble, 0xE00);
CHECK_SIZE(cPlayer, 0x1950);
RETAIL_VTABLE_ALIAS("_vt$7cPlayer", "cPlayer_vtbl")
RETAIL_VTABLE_ALIAS("_vt$7cPlayer$6cRider", "cPlayer_cRider_vtbl")
RETAIL_VTABLE_ALIAS("_vt$7cPlayer$13cScriptObject", "cPlayer_cScriptObject_vtbl")
RETAIL_VTABLE_ALIAS("_vt$7cPlayer$15cScriptObjRider", "cRider_cScriptObjRider_vtbl")

#endif /* AI_PLAYER_H */
