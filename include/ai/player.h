#ifndef AI_PLAYER_H
#define AI_PLAYER_H
#pragma interface

// cPlayer: a human-controlled rider (one per local or remote human; cAI::Players[2]). Allocated by cAI_InitPlayers
// as `cPlayer_cPlayer(cMemMan_alloc(0x1950, "Player", 0x80000000, 0), 1)`; the mission rider (cMissionRider,
// "MissionRider", also 0x1950) is a cPlayer too (cAI_initMissionRiders calls cPlayer_cPlayer(self, 0)).
// EA's source is d:/ssx/code/source/ai/player.cpp (preview assert path); the header name is the unit's.
//
// Size 0x1950: [R] the allocation above; = 0xE10 + sizeof(cRider) 0xB40.
// Bases (On Tour: class cPlayer : cRiderHandler, with cRider a *virtual* base):
//   0x000-0xDF0  cRiderHandler (ai/riderhandler.h): its 31 rider parts (cGroundMotion ... cCheatFX), each deriving
//                virtually from cRider, then cPlayerLights, MotionState, ControlState and the vptr (0xDE8, here
//                _vt$7cPlayer = cPlayer_vtbl: getControlCmd, writeToReplayFrame, readFromReplayFrame). Shared with
//                cComputer (ai/computer.h): same offsets.
//   0xDF0-0xE10  cPlayer's own fields.
//   0xE10-0x1950 cRider, the virtual base (ai/rider.h); cRider's vtables there are _vt$7cPlayer$6cRider
//                (cPlayer_cRider_vtbl, deltas -0xE10/-0x14D0) and _vt$7cPlayer$13cScriptObject
//                (cPlayer_cScriptObject_vtbl).
//                cPlayer overrides cRider's slots 16-20: vibrationReset / Bump / Rumble / Update and scorePath
//                (names from builds/x/v2/name_map_v2.tsv, preview slots).
//
// Member names: [O] SSX On Tour's PSP DWARF (cPlayer: Input, Pad, ReplayCache), placed by [P] the July 2003 preview's
// inline accessors (getInput lw 0xDB0, setInput sw 0xDB0/0xDB4), which retail moved by +0x40 (tools/layout_xlate.py:
// 62 aligned observations 0xDB0 -> 0xDF0), and by [R] retail's constructor cPlayer_cPlayer and the out-of-line
// accessors in ai/control/handplantcontrol (cPlayer_setInput setInput, cPlayer_getInput getInput); [U] how retail
// code uses the field. Unnamed fields are unk_XXX; rename only with evidence.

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
    // ---- cPlayer ----
    cInput* Input;             // 0xDF0 [P] getInput/setInput; [R] cPlayer_getInput, cPlayer_setInput; [O]
    cPadDevice* Pad;           // 0xDF4 [P] setInput's second argument; [R] ctor = 0, cPlayer_setInput; [O];
                               //       [U] vibrationUpdate (cPlayer_vibrationUpdate) rumbles it
    cReplayCache* ReplayCache; // 0xDF8 [R] ctor = cReplay_addCache(Game->Replay), released by ~cPlayer; [O]
    float mVibrationBump;      // 0xDFC bump level (name ours): [R] ctor = 0; [U] vibrationReset = 0, vibrationBump
                               //       raises it to its argument; decayed with 0xE00 by
                               //       updatePadVibration(&mVibrationBump, Pad, on) (a pair of floats)
    float mVibrationRumble;    // 0xE00 rumble level (name ours): [R] ctor = 0; [U] vibrationReset = 0,
                               //       vibrationRumble(float) stores it
    // 0xE10: the cRider virtual base ([R] cPlayer_cPlayer: cRider_cRider(this + 0xE10) when in charge)

    // [R] cPlayer_cPlayer (ai/player.cpp; cMissionRider's inlined constructor runs it not in charge) and
    // cPlayer__cPlayer.
    // The retail label on the PS2 build only (a class with a virtual base: see cSndPlayOpts in sound/bankmonitor.h).
#if RETAIL_VTABLES
    cPlayer() __asm__("cPlayer_cPlayer");
#else
    cPlayer();
#endif /* RETAIL_VTABLES */
    ~cPlayer();
    // Overrides of cRiderHandler's virtuals (_vt$7cPlayer, cPlayer_vtbl slots 1-3).
    virtual void getControlCmd(tControlCmd& cmd) __asm__("cPlayer_getControlCmd");
    virtual void writeToReplayFrame(cReplayFramePtr* data) __asm__("cPlayer_writeToReplayFrame__FPv");
    virtual void readFromReplayFrame(cReplayFramePtr* data) __asm__("cPlayer_readFromReplayFrame__FPv");
    // Overrides of cRider's slots 16-20 (cPlayer_cRider_vtbl).
    virtual void vibrationReset() __asm__("cPlayer_vibrationReset__FPv");
    virtual void vibrationBump(float val) __asm__("cPlayer_vibrationBump");
    virtual void vibrationRumble(float val) __asm__("cPlayer_vibrationRumble__FPvf");
    virtual void vibrationUpdate() __asm__("cPlayer_vibrationUpdate");
    virtual float scorePath(cAIPath* path) __asm__("cPlayer_scorePath__FPv");

    // Methods bound to their retail symbols by asm labels.
    void setInput(cInput* input, cPadDevice* device) __asm__("cPlayer_setInput");
    cInput* getInput() __asm__("cPlayer_getInput");
    int getGrabHeld() __asm__("cPlayer_getGrabHeld");
    int getUberGrindHeld() __asm__("cPlayer_getUberGrindHeld");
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
