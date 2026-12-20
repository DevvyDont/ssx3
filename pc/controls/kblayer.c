// pc/controls/kblayer.c: round C3, the keyboard's Spin layer (kblayer.h; docs/port/CONTROLS.md 4.3). Host build only.
//
// The driver (pc/controls/state.cpp) calls PcControlsKbLayer for each consumed pad line of each port, after round C2's
// menu filter and before round C4's punch guard. The layer's inputs are the line's side data (sPlatPadLine::keys: the
// keys bound to each of the 24 values that were down at the sample) and the rider state after the last tick
// (PcControlsRider: exact at the consume, also for a line consumed late). In gameplay, with the layer on, the keys of
// the left stick's directions whose meaning is the d-pad are composed again on the d-pad (PcKbLayerApply). Nothing else
// changes: a line without those keys passes as it came, and with keyboard_scheme = classic (or classic = 1) the
// filter does nothing at all.
//
// The settings (settings.ini [input]; read again whenever a setting changes): keyboard_scheme (spin | classic),
// kb_layer_natural_air (spin | steer), kb_layer_takeoff_keys (keep | switch), kb_layer_trace (0 | 1).
#include "kblayer.h"

#include <stdio.h>
#include <string.h>

#include "../classic.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/settings.h"

// ---- the state machine (CONTROLS.md 4.3) ----------------------------------------------------------------------------

/** The rider is in the air: airborne, or in an air control state (a landing's last line included). */
static int Air(const PcKbLayerIn* in)
{
    return in->motion == kPcKbMsAir || in->control == kPcKbCsSpin || in->control == kPcKbCsNaturalAir;
}

/** Rule 1's hard ends: a crash, a reset, the finish line, the start gate, the void, no rider, or not gameplay. */
static int HardEnd(const PcKbLayerIn* in)
{
    const int cs = in->control;
    return !in->gameplay || !in->valid || cs == kPcKbCsWipeout || cs == kPcKbCsReset || cs == kPcKbCsFinishLine
           || cs == kPcKbCsGate || cs == kPcKbCsVoid;
}

/** The states where Space is the game's jump (cruise, a board press, a rail, a prewind), or the air. */
static int Jumpable(const PcKbLayerIn* in)
{
    const int cs = in->control;
    return cs == kPcKbCsCruise || cs == kPcKbCsBoardPress || cs == kPcKbCsRailslide || cs == kPcKbCsUberGrind
           || cs == kPcKbCsPrewind || Air(in);
}

unsigned PcKbLayerStep(PcKbLayerState* s, const PcKbLayerIn* in, const PcKbLayerKnobs* knobs, int* rule)
{
    const unsigned keys = in->keys & (kPcKbDirs | kPcKbSpace);
    const int space = (keys & kPcKbSpace) != 0;
    const int spaceDown = space && !(s->keys & kPcKbSpace);     // Space went down this line
    const int was = s->on;
    int on, why, d;

    if (!space)
        s->spent = 0;                   // released: Space counts again
    if (HardEnd(in)) {
        on = 0, why = kPcKbRuleHardEnd;
        if (space)
            s->spent = 1;
    } else if (in->control == kPcKbCsPrewind || (Air(in) && (knobs->naturalAir || was))) {
        on = 1, why = kPcKbRuleGame;    // steer: the air keeps the layer, only Space turns it on
    } else if (spaceDown && !s->spent && Jumpable(in)) {
        on = 1, why = kPcKbRuleSpace;   // bridges the line between the press and the game's CS_Prewind
    } else if (was && space) {
        on = 1, why = kPcKbRuleHeld;    // a jump held into a landing or onto a rail: the game prewinds at once there
    } else {
        on = 0, why = kPcKbRuleOff;
    }
    for (d = 0; d < 4; d++) {           // each held key's meaning (CONTROLS.md 4.3, "A key held across a transition")
        const unsigned bit = 1u << d;
        const int held = (keys & bit) && (s->keys & bit);
        if (!on)
            s->dpad &= ~bit;            // the layer ends (a landing, a rail, a hard end): the stick at once
        else if (!held || spaceDown || (!was && !knobs->takeoffKeep))
            s->dpad |= bit;             // a press with the layer on; Space: the keys are tricks now; switch
        // else: held through, it keeps its meaning (a take-off without Space keeps the stick until released)
    }
    s->on = on;
    s->keys = keys;
    if (rule)
        *rule = why;
    return s->dpad & keys & kPcKbDirs;
}

// ---- the line -------------------------------------------------------------------------------------------------------

/** The left stick's and the d-pad's values per direction (left, right, up, down: host/plat/input.h's 24). */
static const unsigned char kStickValue[4] = {20, 21, 22, 23};
static const unsigned char kDpadValue[4] = {5, 4, 6, 7};
enum { kCrossValue = 10 };

void PcKbLayerApply(const sPlatPadLine* side, unsigned dpad, float* values)
{
    float orig[kPlatInputValues], moved[kPlatInputValues];
    unsigned keys;
    int d;

    if (!side || !values || !(dpad & kPcKbDirs))
        return;
    PlatInputLineCompose(side, side->keys, orig);
    keys = side->keys;
    for (d = 0; d < 4; d++) {
        const int stick = kStickValue[d];
        if (!((dpad >> d) & 1) || !((keys >> stick) & 1))
            continue;
        if (values[stick] != orig[stick])
            continue;                   // an earlier filter decided this key (round C2: idle until released)
        keys = (keys & ~(1u << stick)) | (1u << kDpadValue[d]);
    }
    if (keys == side->keys)
        return;
    PlatInputLineCompose(side, keys, moved);
    for (d = 0; d < 4; d++) {
        if (values[kStickValue[d]] == orig[kStickValue[d]])
            values[kStickValue[d]] = moved[kStickValue[d]];
        if (values[kDpadValue[d]] == orig[kDpadValue[d]])
            values[kDpadValue[d]] = moved[kDpadValue[d]];
    }
}

// ---- the filter -----------------------------------------------------------------------------------------------------

/** The settings, read again when any setting changes (PlatSettingsGeneration). */
typedef struct {
    int read;                       ///< read once
    unsigned generation;            ///< the settings' generation they were read at
    int on;                         ///< keyboard_scheme = spin (and not classic = 1)
    int trace;                      ///< kb_layer_trace
    PcKbLayerKnobs knobs;
} sKbConfig;

static const sKbConfig* Config(void)
{
    static sKbConfig c;
    const unsigned generation = PlatSettingsGeneration();
    int on;
    if (c.read && c.generation == generation)
        return &c;
    on = !strcmp(PcSettingOr("keyboard_scheme", "classic"), "spin");
    c.knobs.naturalAir = strcmp(PlatSetting("kb_layer_natural_air"), "steer") != 0;
    c.knobs.takeoffKeep = strcmp(PlatSetting("kb_layer_takeoff_keys"), "switch") != 0;
    c.trace = PlatSettingInt("kb_layer_trace", 0) != 0;
    if (!c.read || on != c.on)
        HostLog("kblayer", "keyboard_scheme = %s: %s (natural air %s, take-off keys %s%s)", on ? "spin" : "classic",
                on ? "the Spin layer" : "no layer", c.knobs.naturalAir ? "spin" : "steer",
                c.knobs.takeoffKeep ? "keep" : "switch", c.trace ? ", traced" : "");
    c.on = on;
    c.read = 1;
    c.generation = generation;
    return &c;
}

/** The layer's keys (kPcKb*) of a line's key mask (sPlatPadLine::keys: a bit per value). */
static unsigned LayerKeys(unsigned keys)
{
    unsigned out = 0;
    int d;
    for (d = 0; d < 4; d++)
        if ((keys >> kStickValue[d]) & 1)
            out |= 1u << d;
    if ((keys >> kCrossValue) & 1)
        out |= kPcKbSpace;
    return out;
}

static const char* const kRuleName[] = {"?", "hard end", "the game prewinds or flies", "Space", "Space held", "off"};
static const char* const kControlName[] = {"Cruise", "BoardPress", "Prewind", "Bump", "NaturalAir", "Spin", "Gate",
                                           "Railslide", "Wipeout", "Reset", "FinishLine", "Handplant", "UberGrind",
                                           "Void"};
static const char* const kMotionName[] = {"Ground", "Air", "Wipeout", "Static", "Railslide", "Handplant"};

/** "A=stick D=d-pad Space" of the keys @p keys (kPcKb*) whose directions in @p dpad send the d-pad. */
static void KeysText(unsigned keys, unsigned dpad, char* buf, int size)
{
    static const char* const kName[4] = {"left", "right", "up", "down"};
    int d, n = 0;
    buf[0] = 0;
    for (d = 0; d < 4; d++)
        if ((keys >> d) & 1)
            n += snprintf(buf + n, size - n, "%s%s=%s", n ? " " : "", kName[d], ((dpad >> d) & 1) ? "d-pad" : "stick");
    if (keys & kPcKbSpace)
        n += snprintf(buf + n, size - n, "%sSpace", n ? " " : "");
    if (!n)
        snprintf(buf, size, "-");
}

void PcControlsKbLayer(PcPadLine* pl)
{
    static PcKbLayerState sState[kPlatInputPlayers];
    static unsigned sSent[kPlatInputPlayers];   // the trace: the directions sent on the d-pad at the last line
    const sKbConfig* c = Config();
    PcKbLayerState* s;
    PcKbLayerState was;
    PcKbLayerIn in;
    unsigned dpad;
    int rule;

    if (!pl || pl->pad < 0 || pl->pad >= kPlatInputPlayers)
        return;
    s = &sState[pl->pad];
    if (!c->on) {
        memset(s, 0, sizeof *s);        // a later switch to spin starts with the layer off
        return;
    }
    if (!pl->side || pl->count < kPlatInputValues || !pl->values)
        return;
    in.keys = LayerKeys(pl->side->keys);
    in.gameplay = pl->context == kPlatContextGameplay;
    in.valid = pl->rider && pl->rider->valid;
    in.control = in.valid ? pl->rider->control : -1;
    in.motion = in.valid ? pl->rider->motion : -1;
    was = *s;
    dpad = PcKbLayerStep(s, &in, &c->knobs, &rule);
    if (in.gameplay && dpad)
        PcKbLayerApply(pl->side, dpad, pl->values);
    if (c->trace && (s->on != was.on || dpad != sSent[pl->pad] || (in.gameplay && in.keys != was.keys))) {
        char keys[96];
        KeysText(in.keys, dpad, keys, sizeof keys);
        HostLog("kblayer", "line %u p%d frame %d: layer %s (rule %d, %s), rider %s/%s%s, keys %s", pl->line,
                pl->pad + 1, pl->side->frame, s->on ? "on" : "off", rule, kRuleName[rule],
                in.control >= 0 && in.control <= kPcKbCsVoid ? kControlName[in.control] : "-",
                in.motion >= 0 && in.motion <= kPcKbMsHandplant ? kMotionName[in.motion] : "-",
                in.gameplay ? "" : " (menu)", keys);
    }
    sSent[pl->pad] = dpad;
}

// ---- the self-test (SSX3_INPUT_SELFTEST) ----------------------------------------------------------------------------

/** One line of a case: the keys and the rider state given, and what the layer must say. */
typedef struct {
    unsigned keys;
    int gameplay, valid, control, motion;
    int on;                         ///< the layer's value
    unsigned dpad;                  ///< the directions sent on the d-pad (PcKbLayerStep's result)
    int rule;                       ///< the deciding rule (0: any)
    int spent;                      ///< Space spent after the line (-1: any)
} sKbStep;

typedef struct {
    const char* name;
    int naturalAir, takeoffKeep;    ///< the knobs (1, 1: the defaults)
    int count;
    const sKbStep* steps;
} sKbCase;

// The rider states of the traces (gameplay, valid, control, motion).
#define CRUISE 1, 1, kPcKbCsCruise, kPcKbMsGround
#define CRUISE_AIR 1, 1, kPcKbCsCruise, kPcKbMsAir          /* a roll-off's first tick */
#define PREWIND 1, 1, kPcKbCsPrewind, kPcKbMsGround
#define PREWIND_RAIL 1, 1, kPcKbCsPrewind, kPcKbMsRailslide
#define SPIN 1, 1, kPcKbCsSpin, kPcKbMsAir
#define NATURAL 1, 1, kPcKbCsNaturalAir, kPcKbMsAir
#define RAIL 1, 1, kPcKbCsRailslide, kPcKbMsRailslide
#define UBER 1, 1, kPcKbCsUberGrind, kPcKbMsRailslide
#define PRESS 1, 1, kPcKbCsBoardPress, kPcKbMsGround
#define BUMP 1, 1, kPcKbCsBump, kPcKbMsGround
#define HANDPLANT 1, 1, kPcKbCsHandplant, kPcKbMsHandplant
#define WIPEOUT 1, 1, kPcKbCsWipeout, kPcKbMsWipeout
#define RESET 1, 1, kPcKbCsReset, kPcKbMsStatic
#define GATE 1, 1, kPcKbCsGate, kPcKbMsStatic
#define FINISH 1, 1, kPcKbCsFinishLine, kPcKbMsGround
#define PAUSED 0, 1, kPcKbCsCruise, kPcKbMsGround
#define NO_RIDER 1, 0, -1, -1

enum { L = kPcKbLeft, R = kPcKbRight, U = kPcKbUp, D = kPcKbDown, SP = kPcKbSpace };
enum { HE = kPcKbRuleHardEnd, GM = kPcKbRuleGame, SPC = kPcKbRuleSpace, HLD = kPcKbRuleHeld, OFF = kPcKbRuleOff };

/** Holding D, then Space: D winds a spin up at once, the spin holds through the air, D steers after the landing. */
static const sKbStep kPrewindSpin[] = {
    {R, CRUISE, 0, 0, OFF, -1},             {R | SP, CRUISE, 1, R, SPC, -1},  {R | SP, PREWIND, 1, R, GM, -1},
    {R, PREWIND, 1, R, GM, -1},             {R, SPIN, 1, R, GM, -1},          {R, SPIN, 1, R, GM, -1},
    {R, CRUISE, 0, 0, OFF, -1},
};
/** A roll-off without Space (answer 3): on at the take-off; D held keeps steering until released; fresh keys spin. */
static const sKbStep kRollOff[] = {
    {R, CRUISE, 0, 0, OFF, -1},             {R, CRUISE_AIR, 1, 0, GM, -1},    {R, NATURAL, 1, 0, GM, -1},
    {R | L, NATURAL, 1, L, GM, -1},         {L, NATURAL, 1, L, GM, -1},       {L | R, SPIN, 1, L | R, GM, -1},
    {L | R, CRUISE, 0, 0, OFF, -1},
};
static const sKbStep kRollOffSwitch[] = {
    {R, CRUISE, 0, 0, OFF, -1},             {R, CRUISE_AIR, 1, R, GM, -1},    {R, NATURAL, 1, R, GM, -1},
};
/** kb_layer_natural_air = steer: a roll-off stays off; Space in the air turns it on. */
static const sKbStep kRollOffSteer[] = {
    {R, CRUISE, 0, 0, OFF, -1},             {R, CRUISE_AIR, 0, 0, OFF, -1},   {R, NATURAL, 0, 0, OFF, -1},
    {R | SP, NATURAL, 1, R, SPC, -1},       {R, SPIN, 1, R, GM, -1},          {R, CRUISE, 0, 0, OFF, -1},
};
/** A rail: D balances; Space starts a rail prewind (D winds up), the release pops into a spin. */
static const sKbStep kRailPrewind[] = {
    {R, RAIL, 0, 0, OFF, -1},               {R | SP, RAIL, 1, R, SPC, -1},    {R | SP, PREWIND_RAIL, 1, R, GM, -1},
    {R, PREWIND_RAIL, 1, R, GM, -1},        {R, SPIN, 1, R, GM, -1},
};
/** Landing on a rail without Space: off at the first rail line, a held key balances (no rail spin). */
static const sKbStep kRailLanding[] = {
    {D, SPIN, 1, D, GM, -1},                {D, SPIN, 1, D, GM, -1},          {D, RAIL, 0, 0, OFF, -1},
};
/** Landing on a rail with Space held: rule 4 keeps it on, the rail prewinds at once (rule 2). */
static const sKbStep kRailLandingHeld[] = {
    {0, SPIN, 1, 0, GM, -1},                {SP, SPIN, 1, 0, GM, -1},         {SP | R, RAIL, 1, R, HLD, -1},
    {SP | R, PREWIND_RAIL, 1, R, GM, -1},
};
/** A crash in the air with Space held: off, Space spent until released. */
static const sKbStep kCrash[] = {
    {SP, SPIN, 1, 0, GM, 0},                {SP, WIPEOUT, 0, 0, HE, 1},       {SP, CRUISE, 0, 0, OFF, 1},
    {0, CRUISE, 0, 0, OFF, 0},              {SP, CRUISE, 1, 0, SPC, 0},
};
/** Reset (Select) during a prewind: off, spent. */
static const sKbStep kReset[] = {
    {SP, CRUISE, 1, 0, SPC, 0},             {SP, PREWIND, 1, 0, GM, 0},       {SP, RESET, 0, 0, HE, 1},
    {SP, CRUISE, 0, 0, OFF, 1},
};
/** Space still held when the rider is back up: the game prewinds (rule 2); held keys keep the stick until released. */
static const sKbStep kBackUpHeld[] = {
    {SP | R, SPIN, 1, R, GM, -1},           {SP | R, WIPEOUT, 0, 0, HE, 1},   {SP | R, CRUISE, 0, 0, OFF, 1},
    {SP | R, PREWIND, 1, 0, GM, 1},         {SP, PREWIND, 1, 0, GM, 1},       {SP | R, PREWIND, 1, R, GM, 1},
    {R, SPIN, 1, R, GM, 0},
};
/** Space in a bump or a hand plant: no layer (the game ignores Cross there). */
static const sKbStep kBumpHandplant[] = {
    {SP, BUMP, 0, 0, OFF, -1},              {SP | R, BUMP, 0, 0, OFF, -1},    {0, HANDPLANT, 0, 0, OFF, -1},
    {SP, HANDPLANT, 0, 0, OFF, -1},
};
/** Space and a direction in the same line: the direction is pressed with the layer on. */
static const sKbStep kSameLine[] = {
    {0, CRUISE, 0, 0, OFF, -1},             {SP | L, CRUISE, 1, L, SPC, -1},
};
/** Landing straight into another jump (Space pressed in the air, held at the landing): no steer line between. */
static const sKbStep kChainJump[] = {
    {R, SPIN, 1, R, GM, -1},                {R | SP, SPIN, 1, R, GM, -1},     {R | SP, CRUISE, 1, R, HLD, -1},
    {R | SP, PREWIND, 1, R, GM, -1},
};
/** A pause (menu context) with D and Space held: off, Space spent; after it D steers, Space needs a new press. */
static const sKbStep kPause[] = {
    {R | SP, CRUISE, 1, R, SPC, 0},         {R | SP, PAUSED, 0, 0, HE, 1},    {R | SP, CRUISE, 0, 0, OFF, 1},
    {R, CRUISE, 0, 0, OFF, 0},
};
/** The start gate, the finish line, no rider: hard ends. */
static const sKbStep kGateFinish[] = {
    {SP, GATE, 0, 0, HE, 1},                {SP, CRUISE, 0, 0, OFF, 1},       {0, CRUISE, 0, 0, OFF, 0},
    {SP | R, FINISH, 0, 0, HE, 1},          {SP, NO_RIDER, 0, 0, HE, 1},
};
/** Space released before the game prewinds (its debounce), then pressed again; a board press and an uber grind. */
static const sKbStep kRepress[] = {
    {SP, CRUISE, 1, 0, SPC, -1},            {0, CRUISE, 0, 0, OFF, -1},       {SP, CRUISE, 1, 0, SPC, -1},
    {0, PRESS, 0, 0, OFF, -1},              {SP, PRESS, 1, 0, SPC, -1},       {0, UBER, 0, 0, OFF, -1},
    {SP | U, UBER, 1, U, SPC, -1},
};

#define CASE(name, air, keep, steps) {name, air, keep, (int)(sizeof steps / sizeof steps[0]), steps}
static const sKbCase kCases[] = {
    CASE("prewind into a held spin", 1, 1, kPrewindSpin),
    CASE("roll-off, held keys keep steering", 1, 1, kRollOff),
    CASE("roll-off, kb_layer_takeoff_keys = switch", 1, 0, kRollOffSwitch),
    CASE("roll-off, kb_layer_natural_air = steer", 0, 1, kRollOffSteer),
    CASE("rail prewind", 1, 1, kRailPrewind),
    CASE("landing on a rail without Space", 1, 1, kRailLanding),
    CASE("landing on a rail with Space held", 1, 1, kRailLandingHeld),
    CASE("crash, Space spent", 1, 1, kCrash),
    CASE("reset during a prewind", 1, 1, kReset),
    CASE("Space held when back up", 1, 1, kBackUpHeld),
    CASE("Space in a bump or a hand plant", 1, 1, kBumpHandplant),
    CASE("Space and a direction in one line", 1, 1, kSameLine),
    CASE("landing into another jump", 1, 1, kChainJump),
    CASE("pause", 1, 1, kPause),
    CASE("gate, finish, no rider", 1, 1, kGateFinish),
    CASE("Space re-pressed, board press, uber grind", 1, 1, kRepress),
};
#undef CASE

/** One case through PcKbLayerStep from the off state. @return its failed checks */
static int RunCase(const sKbCase* c)
{
    PcKbLayerState s;
    PcKbLayerKnobs knobs;
    int i, bad = 0;
    memset(&s, 0, sizeof s);
    knobs.naturalAir = c->naturalAir;
    knobs.takeoffKeep = c->takeoffKeep;
    for (i = 0; i < c->count; i++) {
        const sKbStep* t = &c->steps[i];
        PcKbLayerIn in;
        int rule = 0;
        unsigned dpad;
        in.keys = t->keys, in.gameplay = t->gameplay, in.valid = t->valid, in.control = t->control;
        in.motion = t->motion;
        dpad = PcKbLayerStep(&s, &in, &knobs, &rule);
        if (s.on != t->on || dpad != t->dpad || (t->rule && rule != t->rule)
            || (t->spent >= 0 && s.spent != t->spent)) {
            bad++;
            HostLog("kblayer", "self-test FAILED: %s, line %d: on %d dpad %x rule %d spent %d (wanted %d %x %d %d)",
                    c->name, i + 1, s.on, dpad, rule, s.spent, t->on, t->dpad, t->rule, t->spent);
        }
    }
    return bad;
}

/** One composed line through PcKbLayerApply; @p earlier sets value @p at to 0 first (an earlier filter's change). */
static int ApplyCheck(const char* name, unsigned keys, float baseRight, int earlier, unsigned dpad, const int* want,
                      const float* value, int n)
{
    sPlatPadLine side;
    float v[kPlatInputValues];
    int i, bad = 0;
    memset(&side, 0, sizeof side);
    side.valid = 1;
    side.keys = keys;
    side.base[21] = baseRight;
    PlatInputLineCompose(&side, keys, v);
    if (earlier >= 0)
        v[earlier] = 0.0f;
    PcKbLayerApply(&side, dpad, v);
    for (i = 0; i < n; i++)
        if (v[want[i]] != value[i]) {
            bad++;
            HostLog("kblayer", "self-test FAILED: %s: value %d is %.2f (wanted %.2f)", name, want[i],
                    (double)v[want[i]], (double)value[i]);
        }
    return bad;
}

int PcKbLayerSelfTest(void)
{
    static const int kRightAt[] = {4, 21};
    static const float kRightDpad[] = {1.0f, 0.0f};
    static const int kCancelAt[] = {5, 20, 21, 4};
    static const float kCancelDpad[] = {1.0f, 0.0f, 1.0f, 0.0f};
    static const float kBaseKept[] = {1.0f, 0.5f};
    static const float kIdle[] = {0.0f, 0.0f};
    static const int kUpAt[] = {6, 22, 10};
    static const float kUpDpad[] = {1.0f, 0.0f, 1.0f};
    const unsigned bitD = 1u << 21, bitA = 1u << 20, bitW = 1u << 22, bitCross = 1u << 10;
    int k, bad = 0, steps = 0;
    for (k = 0; k < (int)(sizeof kCases / sizeof kCases[0]); k++) {
        int b = RunCase(&kCases[k]);
        steps += kCases[k].count;
        HostLog("kblayer", "self-test: %s: %d lines, %s", kCases[k].name, kCases[k].count, b ? "FAILED" : "ok");
        bad += b;
    }
    bad += ApplyCheck("D on the d-pad", bitD, 0.0f, -1, R, kRightAt, kRightDpad, 2);
    bad += ApplyCheck("A on the d-pad, D on the stick", bitA | bitD, 0.0f, -1, L, kCancelAt, kCancelDpad, 4);
    bad += ApplyCheck("D on the d-pad, a gamepad's stick kept", bitD, 0.5f, -1, R, kRightAt, kBaseKept, 2);
    bad += ApplyCheck("D idle by an earlier filter", bitD, 0.0f, 21, R, kRightAt, kIdle, 2);
    bad += ApplyCheck("W and Space", bitW | bitCross, 0.0f, -1, U, kUpAt, kUpDpad, 3);
    HostLog("kblayer", "self-test: %d cases (%d lines) and 5 lines composed: %d failed checks: %s",
            (int)(sizeof kCases / sizeof kCases[0]), steps, bad, bad ? "FAILED" : "PASSED");
    return bad;
}
