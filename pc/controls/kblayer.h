// pc/controls/kblayer.h: round C3, the keyboard's Spin layer (docs/port/CONTROLS.md 4). Host build only.
//
// keyboard_scheme = spin (the default; classic = 1 or keyboard_scheme = classic: none of this): from a jump's Space
// press to the landing, the keys bound to the left stick's four directions (W A S D by default) send the PS2 d-pad
// instead (the prewind's wind-up, spins and flips); on the ground, a rail or a hand plant they steer, crouch, brake
// and balance as the stick. PcKbLayerStep is the layer's state machine (CONTROLS.md 4.3) as a pure function of one
// consumed line's keys and the rider's state after the last tick; PcControlsKbLayer is the consume-time filter that
// pc/controls/state.cpp's driver runs per port (CONTROLS.md 12), and writes the line before cInputPad sees it: the
// game, its replay and the online client use the filtered line, and rollback's re-simulation (which replays recorded
// lines) never runs it.
#ifndef PC_CONTROLS_KBLAYER_H
#define PC_CONTROLS_KBLAYER_H

#include "state.h"

#ifdef __cplusplus
extern "C" {
#endif

/** The layer's keys (PcKbLayerIn::keys): the keys bound to the left stick's directions, and to Cross. */
enum {
    kPcKbLeft = 1,                  ///< the left stick's left (A)
    kPcKbRight = 2,                 ///< right (D)
    kPcKbUp = 4,                    ///< up (W)
    kPcKbDown = 8,                  ///< down (S)
    kPcKbDirs = 15,                 ///< the four directions
    kPcKbSpace = 16                 ///< Cross (Space)
};

/**
 * The rider states the layer keys on: ai/riderhandler.h's eControlState and eMotionState values (pc/controls/
 * state.cpp checks them against the game's enums at compile time).
 */
enum {
    kPcKbCsCruise = 0, kPcKbCsBoardPress = 1, kPcKbCsPrewind = 2, kPcKbCsBump = 3, kPcKbCsNaturalAir = 4,
    kPcKbCsSpin = 5, kPcKbCsGate = 6, kPcKbCsRailslide = 7, kPcKbCsWipeout = 8, kPcKbCsReset = 9,
    kPcKbCsFinishLine = 10, kPcKbCsHandplant = 11, kPcKbCsUberGrind = 12, kPcKbCsVoid = 13
};
enum { kPcKbMsGround = 0, kPcKbMsAir = 1, kPcKbMsWipeout = 2, kPcKbMsStatic = 3, kPcKbMsRailslide = 4,
       kPcKbMsHandplant = 5 };

/** One consumed line, as the layer sees it. */
typedef struct PcKbLayerIn {
    unsigned keys;                  ///< kPcKb* bits of the keys down
    int gameplay;                   ///< the line is consumed in gameplay (not a menu, not paused: ePlatInputContext)
    int valid;                      ///< a rider is published for the port (PcRiderState::valid)
    int control;                    ///< its control state after the last tick (kPcKbCs*)
    int motion;                     ///< its motion state (kPcKbMs*)
} PcKbLayerIn;

/** The layer's state across lines (one per port; all zero: off, nothing held). */
typedef struct PcKbLayerState {
    int on;                         ///< the layer's value at the last line
    int spent;                      ///< Space was down at a hard end: it turns the layer on again only after a release
    unsigned keys;                  ///< the keys at the last line (kPcKb*)
    unsigned dpad;                  ///< kPcKbDirs bits: what each direction key sends while held (1 the d-pad, 0 the
                                    ///< stick), decided at its press and changed at the transitions of CONTROLS.md 4.3
} PcKbLayerState;

/** The tuning knobs (settings.ini only, CONTROLS.md 4.5). */
typedef struct PcKbLayerKnobs {
    int naturalAir;                 ///< kb_layer_natural_air: 1 spin (a take-off without Space turns the layer on),
                                    ///< 0 steer (only Space does)
    int takeoffKeep;                ///< kb_layer_takeoff_keys: 1 keep (keys held when the layer comes on without a
                                    ///< Space press keep the stick until released), 0 switch (they send the d-pad)
} PcKbLayerKnobs;

/** Why the layer has its value: the rule of CONTROLS.md 4.3 that decided it (PcKbLayerStep's @p rule). */
enum {
    kPcKbRuleHardEnd = 1,           ///< 1: a crash, a reset, the finish, the gate, no rider, or not gameplay: off
    kPcKbRuleGame,                  ///< 2: the game prewinds or the rider is in the air: on
    kPcKbRuleSpace,                 ///< 3: Space went down where it is the game's jump: on
    kPcKbRuleHeld,                  ///< 4: on at the last line and Space held: on
    kPcKbRuleOff                    ///< 5: otherwise off
};

/**
 * The layer for one consumed line (CONTROLS.md 4.3): updates @p s from @p in (rules 1-5, Space "spent" by a hard end,
 * each held key's meaning) and, in @p rule (may be 0), the kPcKbRule* that decided. Pure: it depends only on its
 * arguments.
 * @return the directions (kPcKbDirs bits) whose keys are down and send the d-pad on this line
 */
unsigned PcKbLayerStep(PcKbLayerState* s, const PcKbLayerIn* in, const PcKbLayerKnobs* knobs, int* rule);

/**
 * Writes a line: the keys of @p side (sPlatPadLine::keys) composed again with the left stick's directions in
 * @p dpad (kPcKbDirs bits) moved to the d-pad (PlatInputLineCompose). Only the d-pad's and the left stick's values of
 * @p values change, and only where they still hold what the keys made (a value an earlier filter changed stays; a
 * direction whose stick value an earlier filter changed is not moved).
 * @param values the line, 24 values
 */
void PcKbLayerApply(const sPlatPadLine* side, unsigned dpad, float* values);

/**
 * The consume-time filter (pc/controls/state.cpp's driver, CONTROLS.md 12): with keyboard_scheme = spin (through
 * PcSettingOr: classic = 1 never), runs the port's layer and writes the line in gameplay. kb_layer_trace = 1 logs
 * each change of the layer, the keys or what they send.
 */
void PcControlsKbLayer(PcPadLine* pl);

/**
 * SSX3_INPUT_SELFTEST: the layer's self-test, PcKbLayerStep over scripted rider-state / key traces of every case in
 * CONTROLS.md 4.3 and PcKbLayerApply over composed lines; each case and the total are logged.
 * @return the failed checks (0: passed)
 */
int PcKbLayerSelfTest(void);

#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_KBLAYER_H */
