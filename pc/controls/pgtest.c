// pc/controls/pgtest.c: the punch guard's self-test (round C4; docs/port/CONTROLS.md 5, 10). Host build only, and only
// with PC_PUNCHGUARD_SELFTEST_MAIN: tools/pc/punchguard_selftest.sh builds it with pc/controls/punchguard.c's pure part
// alone (no game, no SDL, no settings) for Linux and Windows. In the game this unit is empty.
//
// Each case scripts the rider's states (as the game publishes them at each tick's end, CONTROLS.md 1.2: a roll-off is
// Cruise/Air for one line, then NaturalAir; a jump is Prewind from the line after the Cross press, Spin/Air from the
// line after the release), the Cross value and the attack values per consumed line, runs PcPunchGuardStep over them
// and checks what the game would get, line by line, and which rules acted. -v prints each case's trace (the decisions,
// as the game's punch_guard_trace words them). The windows are the defaults: rail 50 ms (3 ticks), jump 100 ms (6),
// landing 100 ms (6), prewind 50 ms (3). Exit 0 when every check passed.
#ifdef PC_PUNCHGUARD_SELFTEST_MAIN
#include "punchguard.h"

#include <stdio.h>
#include <string.h>

enum { kLines = 160, L1 = 0, R1 = 1, L2 = 2, R2 = 3 };

/** A scripted run: per line the rider and the line's values; after Run, what the guard let through and its events. */
typedef struct Script {
    int count;
    int gameplay[kLines], valid[kLines], cs[kLines], ms[kLines];
    float cross[kLines], in[kLines][kPgButtons], out[kLines][kPgButtons];
    int rules[kLines];                  // bit r: rule r acted on this line (any button)
    int ruleButton[kLines][kPgRuleCount];   // the button of rule r's last event on this line
} Script;

static int gFails, gChecks, gVerbose;
static Script gS;
static const char* gCase = "";

static const char* const kCs[] = {"Cruise", "BoardPress", "Prewind", "Bump", "NaturalAir", "Spin", "Gate",
                                  "Railslide", "Wipeout", "Reset", "FinishLine", "Handplant", "UberGrind", "Void"};
static const char* const kMs[] = {"Ground", "Air", "Wipeout", "Static", "Railslide", "Handplant"};

static void Check(int ok, int line, const char* what)
{
    gChecks++;
    if (!ok) {
        gFails++;
        printf("FAIL %s: line %d: %s\n", gCase, line, what);
    }
}

static PcGuardConfig Defaults(void)
{
    PcGuardConfig c;
    c.on = 1;
    c.railTicks = PcPunchGuardTicks(50);
    c.jumpTicks = PcPunchGuardTicks(100);
    c.landTicks = PcPunchGuardTicks(100);
    c.prewindTicks = PcPunchGuardTicks(50);
    return c;
}

/** A new script of @p count lines, gameplay, the rider in @p cs / @p ms, nothing pressed. */
static void Begin(const char* name, int count, int cs, int ms)
{
    memset(&gS, 0, sizeof gS);
    gCase = name;
    gS.count = count;
    for (int i = 0; i < count; i++)
        gS.gameplay[i] = gS.valid[i] = 1, gS.cs[i] = cs, gS.ms[i] = ms;
    if (gVerbose)
        printf("-- %s\n", name);
}

/** Lines @p from..@p to (inclusive): the rider in @p cs / @p ms. */
static void State(int from, int to, int cs, int ms)
{
    for (int i = from; i <= to && i < kLines; i++)
        gS.cs[i] = cs, gS.ms[i] = ms;
}

/** Lines @p from..@p to: button @p b at @p value. */
static void Press(int b, int from, int to, float value)
{
    for (int i = from; i <= to && i < kLines; i++)
        gS.in[i][b] = value;
}

static void Cross(int from, int to)
{
    for (int i = from; i <= to && i < kLines; i++)
        gS.cross[i] = 1.0f;
}

static void Run(const PcGuardConfig* cfg)
{
    PcPunchGuard g;
    PcPunchGuardReset(&g);
    for (int i = 0; i < gS.count; i++) {
        PcGuardLine line;
        PcGuardEvent ev[kPgMaxEvents];
        line.gameplay = gS.gameplay[i];
        line.riderValid = gS.valid[i];
        line.control = gS.cs[i];
        line.motion = gS.ms[i];
        line.cross = gS.cross[i];
        memcpy(line.attack, gS.in[i], sizeof line.attack);
        const int n = PcPunchGuardStep(&g, cfg, &line, ev);
        memcpy(gS.out[i], line.attack, sizeof line.attack);
        for (int k = 0; k < n; k++) {
            gS.rules[i] |= 1 << ev[k].rule;
            gS.ruleButton[i][ev[k].rule] = ev[k].button;
            if (gVerbose)
                printf("  line %3d %s/%s%s: %s %s (age %d, window %d)\n", i, kCs[gS.cs[i]], kMs[gS.ms[i]],
                       gS.cross[i] > 0.0f ? " cross" : "", PcPunchGuardButtonName(ev[k].button),
                       PcPunchGuardRuleName(ev[k].rule), ev[k].age, ev[k].window);
        }
    }
}

/** Lines @p from..@p to: button @p b reached the game at @p value. */
static void Out(int b, int from, int to, float value)
{
    for (int i = from; i <= to; i++) {
        char what[96];
        snprintf(what, sizeof what, "%s %.2f, expected %.2f", PcPunchGuardButtonName(b), (double)gS.out[i][b],
                 (double)value);
        Check(gS.out[i][b] == value, i, what);
    }
}

/** Line @p line: rule @p rule acted (on button @p b; -1: any). */
static void Rule(int line, int rule, int b)
{
    char what[96];
    snprintf(what, sizeof what, "rule %s expected", PcPunchGuardRuleName(rule));
    Check((gS.rules[line] >> rule) & 1 && (b < 0 || gS.ruleButton[line][rule] == b), line, what);
}

/** No line in @p from..@p to saw rule @p rule. */
static void NoRule(int from, int to, int rule)
{
    for (int i = from; i <= to; i++) {
        char what[96];
        snprintf(what, sizeof what, "rule %s not expected", PcPunchGuardRuleName(rule));
        Check(!((gS.rules[i] >> rule) & 1), i, what);
    }
}

/** Every line passed untouched. */
static void Untouched(void)
{
    for (int i = 0; i < gS.count; i++)
        Check(!memcmp(gS.in[i], gS.out[i], sizeof gS.in[i]), i, "the line changed");
}

int main(int argc, char** argv)
{
    gVerbose = argc > 1 && !strcmp(argv[1], "-v");
    PcGuardConfig cfg = Defaults();
    Check(cfg.railTicks == 3 && cfg.jumpTicks == 6 && cfg.landTicks == 6 && cfg.prewindTicks == 3, 0,
          "the default windows in ticks (3, 6, 6, 3)");
    Check(PcPunchGuardTicks(0) == 0 && PcPunchGuardTicks(-5) == 0 && PcPunchGuardTicks(5000) == 60, 0,
          "0 turns a window off; 1000 ms at most");

    // A: a roll-off holding L1 (a held grab carried off a lip): delivered on the snow (D: 3 ticks late), 0 on the
    // first natural-air update's line, then a grab again.
    Begin("A roll-off holding L1", 60, kPgCruise, kPgGround);
    Press(L1, 5, 59, 1.0f);
    State(30, 30, kPgCruise, kPgAir);
    State(31, 49, kPgNaturalAir, kPgAir);
    State(50, 59, kPgSpin, kPgAir);
    Run(&cfg);
    Out(L1, 5, 7, 0.0f);
    Rule(5, kPgRuleHeldBack, L1);
    Rule(8, kPgRuleDelivered, L1);
    Out(L1, 8, 30, 1.0f);
    Out(L1, 31, 31, 0.0f);
    Rule(31, kPgRuleAirCarry, L1);
    Out(L1, 32, 59, 1.0f);

    // A: L1 pressed on the roll-off's own line (Cruise/Air): held back, passes off the snow, 0 at the first update.
    Begin("A press on the roll-off line", 40, kPgCruise, kPgGround);
    Press(L1, 20, 39, 1.0f);
    State(20, 20, kPgCruise, kPgAir);
    State(21, 39, kPgNaturalAir, kPgAir);
    Run(&cfg);
    Out(L1, 20, 21, 0.0f);
    Rule(21, kPgRuleLeftGround, L1);
    Rule(21, kPgRuleAirCarry, L1);
    Out(L1, 22, 39, 1.0f);

    // B: a landing holding grabs (L1, R2 analog): pass in the air, 0 from the landing until released; a new press
    // well after the landing punches 3 ticks late (D).
    Begin("B landing holding grabs", 70, kPgSpin, kPgAir);
    Press(L1, 0, 20, 1.0f);
    Press(R2, 0, 25, 0.8f);
    State(10, 69, kPgCruise, kPgGround);
    Press(L1, 40, 50, 1.0f);
    Run(&cfg);
    Out(L1, 0, 9, 1.0f);
    Out(R2, 0, 9, 0.8f);
    Rule(10, kPgRuleHeldThrough, -1);
    Out(L1, 10, 39, 0.0f);
    Out(R2, 10, 69, 0.0f);
    Out(L1, 40, 42, 0.0f);
    Out(L1, 43, 53, 1.0f);
    Out(L1, 54, 69, 0.0f);

    // B, then unmask: a grab held from a landing (masked) off a lip: no air carry event (already 0), and the grab
    // passes again once natural air hands over to CS_Spin.
    Begin("B then unmask at Spin", 50, kPgSpin, kPgAir);
    Press(L1, 0, 49, 1.0f);
    State(5, 19, kPgCruise, kPgGround);
    State(20, 20, kPgCruise, kPgAir);
    State(21, 29, kPgNaturalAir, kPgAir);
    State(30, 49, kPgSpin, kPgAir);
    Run(&cfg);
    Rule(5, kPgRuleHeldThrough, L1);
    Out(L1, 5, 29, 0.0f);
    NoRule(21, 21, kPgRuleAirCarry);
    Rule(30, kPgRuleUnmask, L1);
    Out(L1, 30, 49, 1.0f);

    // C1: off a rail onto the snow at line 10; a press 2 ticks later (~40 ms) is dropped until released ...
    Begin("C1 rail exit, press at 40 ms", 40, kPgRailslide, kPgMotionRail);
    State(10, 39, kPgCruise, kPgGround);
    Press(R1, 12, 20, 1.0f);
    Run(&cfg);
    Rule(12, kPgRuleRailExit, R1);
    Out(R1, 12, 39, 0.0f);
    // ... and 4 ticks later (~60 ms) it is only held back (D)
    Begin("C1 rail exit, press at 60 ms", 40, kPgRailslide, kPgMotionRail);
    State(10, 39, kPgCruise, kPgGround);
    Press(R1, 14, 20, 1.0f);
    Run(&cfg);
    NoRule(14, 14, kPgRuleRailExit);
    Rule(14, kPgRuleHeldBack, R1);
    Out(R1, 14, 16, 0.0f);
    Out(R1, 17, 23, 1.0f);
    Out(R1, 24, 39, 0.0f);
    // a rail prewind (CS_Prewind on MS_Railslide) is still the rail: the exit is when it ends
    Begin("C1 rail prewind", 40, kPgRailslide, kPgMotionRail);
    State(8, 11, kPgPrewind, kPgMotionRail);
    State(12, 13, kPgSpin, kPgAir);
    State(14, 39, kPgCruise, kPgGround);
    Press(L2, 16, 30, 0.5f);            // 4 ticks after the exit (line 12), 2 after the landing (line 14)
    Run(&cfg);
    Rule(16, kPgRuleLanding, L2);
    Out(L2, 16, 39, 0.0f);

    // C2: the jump edge (the Cross release that took off at line 16), a quick landing at line 19, then a press. With
    // the landing window off, 5 ticks after the release (~90 ms) is dropped ...
    PcGuardConfig noLand = cfg;
    noLand.landTicks = 0;
    Begin("C2 jump, press at 90 ms", 50, kPgCruise, kPgGround);
    Cross(10, 15);
    State(11, 16, kPgPrewind, kPgGround);
    State(17, 18, kPgSpin, kPgAir);
    Press(L1, 21, 30, 1.0f);
    Run(&noLand);
    Rule(21, kPgRuleJump, L1);
    Out(L1, 21, 49, 0.0f);
    // ... and 7 ticks after it (~110 ms) it is held back, then delivered (D)
    Begin("C2 jump, press at 110 ms", 50, kPgCruise, kPgGround);
    Cross(10, 15);
    State(11, 16, kPgPrewind, kPgGround);
    State(17, 18, kPgSpin, kPgAir);
    Press(L1, 23, 30, 1.0f);
    Run(&noLand);
    NoRule(23, 23, kPgRuleJump);
    Rule(23, kPgRuleHeldBack, L1);
    Out(L1, 23, 25, 0.0f);
    Out(L1, 26, 33, 1.0f);
    // ... with every window on, the same press 4 ticks after the landing falls in the landing window (C3)
    Begin("C3 landing, press at 70 ms", 50, kPgCruise, kPgGround);
    Cross(10, 15);
    State(11, 16, kPgPrewind, kPgGround);
    State(17, 18, kPgSpin, kPgAir);
    Press(L1, 23, 30, 1.0f);
    Run(&cfg);
    Rule(23, kPgRuleLanding, L1);
    Out(L1, 23, 49, 0.0f);
    // C3 alone: a long air (no jump edge near), a press 7 ticks after the landing passes the window
    Begin("C3 landing, press at 120 ms", 50, kPgNaturalAir, kPgAir);
    State(10, 49, kPgCruise, kPgGround);
    Press(R1, 16, 20, 1.0f);
    Press(L1, 17, 20, 1.0f);
    Run(&cfg);
    Rule(16, kPgRuleLanding, R1);       // 6 ticks: inside
    Out(R1, 16, 49, 0.0f);
    Rule(17, kPgRuleHeldBack, L1);      // 7 ticks: outside
    Out(L1, 20, 23, 1.0f);

    // D: L1 then Cross 2 ticks later (inside the 50 ms): the press is dropped, then passes once the game prewinds (a
    // grab at the take-off, never a punch)
    Begin("D L1 then Cross within 50 ms", 50, kPgCruise, kPgGround);
    Press(L1, 10, 40, 1.0f);
    Cross(12, 30);
    State(13, 30, kPgPrewind, kPgGround);
    State(31, 49, kPgSpin, kPgAir);
    Run(&cfg);
    Out(L1, 10, 12, 0.0f);
    Rule(12, kPgRuleDroppedJump, L1);
    Rule(13, kPgRuleUnmask, L1);
    Out(L1, 13, 40, 1.0f);
    // ... and Cross 4 ticks after it: the punch was delivered at 3 ticks (the player's own)
    Begin("D L1 then Cross after 50 ms", 50, kPgCruise, kPgGround);
    Press(L1, 10, 40, 1.0f);
    Cross(14, 30);
    State(15, 30, kPgPrewind, kPgGround);
    State(31, 49, kPgSpin, kPgAir);
    Run(&cfg);
    Rule(13, kPgRuleDelivered, L1);
    Out(L1, 13, 14, 1.0f);
    NoRule(14, 14, kPgRuleDroppedJump);
    // D: a tap shorter than the window still punches, as long as it was held, 3 ticks late; an analog L2 keeps its
    // values
    Begin("D short tap and analog", 50, kPgCruise, kPgGround);
    Press(R1, 10, 11, 1.0f);
    Press(L2, 20, 20, 0.3f);
    Press(L2, 21, 21, 0.6f);
    Press(L2, 22, 26, 1.0f);
    Run(&cfg);
    Out(R1, 10, 12, 0.0f);
    Out(R1, 13, 14, 1.0f);
    Out(R1, 15, 49, 0.0f);
    Out(L2, 20, 22, 0.0f);
    Out(L2, 23, 23, 0.3f);
    Out(L2, 24, 24, 0.6f);
    Out(L2, 25, 29, 1.0f);
    Out(L2, 30, 49, 0.0f);
    // D: two quick taps inside the delay are both delivered
    Begin("D two taps", 40, kPgCruise, kPgGround);
    Press(L1, 10, 10, 1.0f);
    Press(L1, 12, 12, 1.0f);
    Run(&cfg);
    Out(L1, 10, 12, 0.0f);
    Out(L1, 13, 13, 1.0f);
    Out(L1, 14, 14, 0.0f);
    Out(L1, 15, 15, 1.0f);
    Out(L1, 16, 39, 0.0f);

    // Menus: a press held back when the pause comes is masked (0 until released, as a button held across a menu);
    // in the menu the line passes (L1 / R1 change tabs there)
    Begin("menu context", 40, kPgCruise, kPgGround);
    Press(L1, 10, 25, 1.0f);
    for (int i = 11; i < 20; i++)
        gS.gameplay[i] = 0;
    Press(R1, 14, 15, 1.0f);
    Run(&cfg);
    Out(L1, 10, 10, 0.0f);
    Out(L1, 11, 19, 1.0f);              // the menu reads the line as it is
    Out(R1, 14, 15, 1.0f);
    Out(L1, 20, 39, 0.0f);              // back in the race, still held: 0 until released

    // No rider (front end, a load): the line passes and nothing carries over to the next rider
    Begin("no rider", 40, kPgSpin, kPgAir);
    Press(L1, 0, 30, 1.0f);
    for (int i = 10; i < 20; i++)
        gS.valid[i] = 0;
    State(20, 39, kPgCruise, kPgGround);
    Run(&cfg);
    Out(L1, 10, 19, 1.0f);
    NoRule(20, 20, kPgRuleHeldThrough); // a new rider's first line: no transition
    Out(L1, 20, 30, 1.0f);

    // Windows at 0: rules C1-C3 and D off: a press right after a rail and a landing punches at once; A and B stay
    PcGuardConfig zero = cfg;
    zero.railTicks = zero.jumpTicks = zero.landTicks = zero.prewindTicks = 0;
    Begin("windows 0", 40, kPgRailslide, kPgMotionRail);
    State(10, 19, kPgCruise, kPgGround);
    Press(L1, 11, 13, 1.0f);
    State(20, 20, kPgCruise, kPgAir);
    State(21, 25, kPgNaturalAir, kPgAir);
    State(26, 39, kPgCruise, kPgGround);
    Press(R1, 15, 30, 1.0f);
    Run(&zero);
    Out(L1, 11, 13, 1.0f);
    Out(R1, 15, 20, 1.0f);
    Out(R1, 21, 21, 0.0f);
    Rule(21, kPgRuleAirCarry, R1);
    Out(R1, 22, 25, 1.0f);
    Rule(26, kPgRuleHeldThrough, R1);
    Out(R1, 26, 39, 0.0f);

    // Off: every line untouched, whatever happens (the classic path)
    PcGuardConfig off = cfg;
    off.on = 0;
    Begin("off", 80, kPgCruise, kPgGround);
    Press(L1, 5, 60, 1.0f);
    Press(R2, 12, 13, 0.4f);
    Cross(20, 25);
    State(21, 26, kPgPrewind, kPgGround);
    State(27, 30, kPgSpin, kPgAir);
    State(40, 40, kPgCruise, kPgAir);
    State(41, 50, kPgNaturalAir, kPgAir);
    State(60, 70, kPgRailslide, kPgMotionRail);
    Run(&off);
    Untouched();

    printf("punch guard self-test: %d checks, %d failed\n", gChecks, gFails);
    return gFails != 0;
}
#else
typedef int PcPunchGuardTestUnused;     ///< (an empty unit otherwise)
#endif /* PC_PUNCHGUARD_SELFTEST_MAIN */
