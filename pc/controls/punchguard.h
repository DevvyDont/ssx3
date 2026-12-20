// pc/controls/punchguard.h: round C4, the punch guard (docs/port/CONTROLS.md 5). Host build only.
//
// SSX 3 punches from the attack buttons (the PS2's L1, R1, L2, R2) on the snow (CS_Cruise) and at the first update of
// a natural air (a roll-off), the same buttons that grab in the air and grind on a rail (CONTROLS.md 1.1, 1.2). The
// guard, off by default (`[input] punch_guard = 0 | 1`), drops the punches a player makes by accident: a grab still
// held at a landing or carried off a lip, a grab pressed a moment too early after a rail, a jump or a landing, and a
// grab pressed just before a jump. It is a filter on the local player's own pad line at the moment the game consumes
// it (pc/controls/state.cpp, hook pad_line), after the bindings and the keyboard layer, so the filtered line is what
// the game uses, its replay records and the online client sends; rollback's re-simulation replays recorded lines and
// never runs it. It only ever turns an attack value to 0 or delays its press by the prewind window; it never adds a
// press, so every filtered stream is one a player could have pressed (allowed in ranked).
//
// PcPunchGuardStep is the rules (CONTROLS.md 5.2) as a pure function of the line, the rider's state after the last
// tick, the windows and its own state: the self-test (pc/controls/pgtest.c, tools/pc/punchguard_selftest.sh) drives
// it with scripted traces. PcControlsPunchGuard is the driver's call: it reads the settings (the windows also live
// from settings.ini while the game runs: PlatSettingsReload), runs the step for the port and logs its decisions with
// `punch_guard_trace = 1`.
#ifndef PC_CONTROLS_PUNCHGUARD_H
#define PC_CONTROLS_PUNCHGUARD_H

#ifdef __cplusplus
extern "C" {
#endif

/**
 * The game's control and motion states the guard keys on (eControlState, eMotionState: ai/riderhandler.h), as plain
 * numbers for this C unit; pc/controls/state.cpp checks them against the game's enums.
 */
enum ePgControl {
    kPgCruise = 0, kPgBoardPress = 1, kPgPrewind = 2, kPgBump = 3, kPgNaturalAir = 4, kPgSpin = 5, kPgGate = 6,
    kPgRailslide = 7, kPgWipeout = 8, kPgReset = 9, kPgFinishLine = 10, kPgHandplant = 11, kPgUberGrind = 12,
    kPgVoid = 13
};
enum ePgMotion {
    kPgGround = 0, kPgAir = 1, kPgMotionWipeout = 2, kPgStatic = 3, kPgMotionRail = 4, kPgMotionPlant = 5
};

enum {
    kPgButtons = 4,             ///< the attack values: L1, R1, L2, R2
    kPgFirstValue = 12,         ///< their place in the pad line (host/plat/input.h: 12 L1, 13 R1, 14 L2, 15 R2)
    kPgCrossValue = 10,         ///< the jump input (PS2 Cross)
    kPgHistory = 64,            ///< lines of each attack value kept for the prewind window's delayed delivery
    kPgMaxWindowMs = 1000,      ///< a window's largest value (settings beyond it are clamped)
    kPgMaxEvents = 8            ///< decisions one step reports at most (the trace)
};

/** The guard's settings, as one step uses them: on / off and the four windows in game ticks (0: that rule off). */
typedef struct PcGuardConfig {
    int on;                     ///< punch_guard (classic = 1: 0)
    int railTicks;              ///< C1: punch_guard_rail_ms
    int jumpTicks;              ///< C2: punch_guard_jump_ms
    int landTicks;              ///< C3: punch_guard_land_ms
    int prewindTicks;           ///< D: punch_guard_prewind_ms
} PcGuardConfig;

/** One consumed line, as the step sees it. */
typedef struct PcGuardLine {
    int gameplay;               ///< the line is consumed in gameplay (ePlatInputContext): the guard acts only there
    int riderValid;             ///< the port drives a rider (PcRiderState::valid)
    int control;                ///< its control state after the last tick (ePgControl)
    int motion;                 ///< its motion state (ePgMotion)
    float cross;                ///< the line's Cross value (the jump input)
    float attack[kPgButtons];   ///< the line's L1, R1, L2, R2: written in place
} PcGuardLine;

/** What a decision was (the trace's words: PcPunchGuardRuleName). */
enum ePgRule {
    kPgRuleAirCarry,            ///< A: the first natural-air update's line: every attack value 0
    kPgRuleHeldThrough,         ///< B: held when the rider came back to the snow: 0 until released
    kPgRuleRailExit,            ///< C1: a fresh press inside the rail-exit window: 0 until released
    kPgRuleJump,                ///< C2: inside the jump window (the last Cross press or release)
    kPgRuleLanding,             ///< C3: inside the landing window
    kPgRuleHeldBack,            ///< D: a fresh press on the snow held back for the prewind window
    kPgRuleDroppedJump,         ///< D: a jump came inside the window: the held-back press dropped (0 until released)
    kPgRuleDelivered,           ///< D: no jump: the press delivered late by the window, as long as it was held
    kPgRuleLeftGround,          ///< D: the rider left the snow inside the window: the press passes from here
    kPgRuleUnmask,              ///< a masked or held-back button passes again (prewind, spin, rail)
    kPgRuleCount
};

/** One decision: the button (0 L1, 1 R1, 2 L2, 3 R2), the rule, and the age of the window's event in ticks. */
typedef struct PcGuardEvent {
    int button;
    int rule;                   ///< ePgRule
    int age;                    ///< C1-C3: ticks since the rail exit / jump edge / landing; D: since the press
    int window;                 ///< the rule's window in ticks
} PcGuardEvent;

/** A button's mode in the guard. */
enum ePgMode { kPgPass = 0, kPgMasked, kPgPending, kPgDelayed };

/** One player's guard state (zero it to start; PcPunchGuardReset). */
typedef struct PcPunchGuard {
    int started;                ///< a gameplay line with a rider was seen since the last reset
    int prevControl;            ///< the rider's states at the previous gameplay line
    int prevMotion;
    int prevCross;              ///< Cross held at the previous gameplay line
    unsigned clock;             ///< gameplay lines with a rider (one per game tick)
    unsigned railExit;          ///< the clock at the last rail exit (valid with haveRail)
    unsigned jumpEdge;          ///< ... at the last Cross press or release
    unsigned landing;           ///< ... at the last landing
    int haveRail, haveJump, haveLand;
    struct {
        int mode;               ///< ePgMode
        unsigned since;         ///< kPgPending: the clock at the press
        float prev;             ///< the raw value at the previous line (fresh presses)
        float hist[kPgHistory]; ///< the raw values, by clock % kPgHistory
    } button[kPgButtons];
} PcPunchGuard;

/** @p ms (a window's setting) in game ticks of 16.683 ms (59.94 Hz), rounded; clamped to 0..kPgMaxWindowMs. */
int PcPunchGuardTicks(int ms);

/** Clears @p g (every button passes, no event remembered). */
void PcPunchGuardReset(PcPunchGuard* g);

/**
 * The rules (CONTROLS.md 5.2) on one consumed line: writes @p line->attack in place and reports the decisions in
 * @p events (at most kPgMaxEvents). With @p cfg->on 0 it resets @p g and leaves the line untouched; off gameplay or
 * without a rider the line passes and the held-back presses become masked (0 until released, as a button held across
 * a menu). Deterministic: the result depends only on the arguments and @p g. @return the number of events
 */
int PcPunchGuardStep(PcPunchGuard* g, const PcGuardConfig* cfg, PcGuardLine* line, PcGuardEvent* events);

/** "air carry", "held through", "rail exit" ... */
const char* PcPunchGuardRuleName(int rule);

/** "L1", "R1", "L2", "R2". */
const char* PcPunchGuardButtonName(int button);

struct PcPadLine;
/**
 * The driver's call for one consumed line (pc/controls/state.cpp, after the keyboard layer): with the guard on, the
 * port's rider valid and the line in gameplay, its attack values follow the rules; otherwise the line is untouched.
 */
void PcControlsPunchGuard(struct PcPadLine* line);

#ifdef __cplusplus
}
#endif
#endif /* PC_CONTROLS_PUNCHGUARD_H */
