// pc/controls/punchguard.c: round C4, the punch guard (docs/port/CONTROLS.md 5; punchguard.h). Host build only.
//
// The rules (CONTROLS.md 5.2), per local player and consumed line, S the rider's state after the last tick and P its
// state at the previous gameplay line; a "fresh press" is an attack value going from 0 to above 0:
//   A  air carry       S is CS_NaturalAir and P was not (the first natural-air update reads this line): every
//                      attack value reads 0 on this one line, so the game's IsPunchHeld clears and that air never
//                      punches; from the next line they pass (grabs).
//   B  held through    S enters CS_Cruise from the air, a rail, a hand plant or a board press: a value still held
//                      (not a fresh press) reads 0 until released.
//   C1 rail exit       a fresh press in CS_Cruise within punch_guard_rail_ms of leaving a rail (CS_Railslide,
//                      CS_UberGrind, or a rail prewind: CS_Prewind on MS_Railslide): 0 until released.
//   C2 jump            ... within punch_guard_jump_ms of the last jump edge (the Cross value's press or release).
//   C3 landing         ... within punch_guard_land_ms of a landing (air -> not air; air = MS_Air, CS_Spin or
//                      CS_NaturalAir).
//   D  prewind delay   any other fresh press in CS_Cruise is held back for punch_guard_prewind_ms: a Cross press (or
//                      CS_Prewind) inside it drops the press (0 until released); else it is delivered late by the
//                      window, for as long as it was held (from the value history: a tap shorter than the window
//                      still punches). Leaving the snow inside the window lets it pass from there.
//   unmask             S enters CS_Prewind, CS_Spin, CS_Railslide or CS_UberGrind: a masked or held-back button
//                      passes again (a grab there; unmasking at the prewind lets the game's 3-update debounce pass
//                      before the take-off).
// The windows are counted in gameplay lines with a rider, one per game tick. Off gameplay (menus, pause) the guard
// passes the line and turns the held-back presses into masked ones; without a rider it forgets everything.
#include "punchguard.h"

#include <string.h>

static const char* const kRuleName[kPgRuleCount] = {"air carry", "held through", "rail exit", "jump", "landing",
                                                    "held back", "dropped: jump", "delivered", "left the snow",
                                                    "unmasked"};
static const char* const kButtonName[kPgButtons] = {"L1", "R1", "L2", "R2"};

int PcPunchGuardTicks(int ms)
{
    if (ms <= 0)
        return 0;
    if (ms > kPgMaxWindowMs)
        ms = kPgMaxWindowMs;
    return (ms * 1000 + 16683 / 2) / 16683;     // 59.94 Hz: 16.683 ms a tick; 50 -> 3, 100 -> 6
}

void PcPunchGuardReset(PcPunchGuard* g)
{
    memset(g, 0, sizeof *g);
}

const char* PcPunchGuardRuleName(int rule)
{
    return rule >= 0 && rule < kPgRuleCount ? kRuleName[rule] : "?";
}

const char* PcPunchGuardButtonName(int button)
{
    return button >= 0 && button < kPgButtons ? kButtonName[button] : "?";
}

/** In the air: MS_Air, or a control state that only runs there. */
static int Air(int control, int motion)
{
    return motion == kPgAir || control == kPgSpin || control == kPgNaturalAir;
}

/** On a rail: sliding, an uber grind, or a rail prewind (CS_Prewind on MS_Railslide). */
static int Rail(int control, int motion)
{
    return control == kPgRailslide || control == kPgUberGrind || (control == kPgPrewind && motion == kPgMotionRail);
}

/** A state where an attack button grabs or grinds again (the unmask rule). */
static int Unmasks(int control)
{
    return control == kPgPrewind || control == kPgSpin || control == kPgRailslide || control == kPgUberGrind;
}

static void Event(PcGuardEvent* events, int* n, int button, int rule, int age, int window)
{
    if (*n >= kPgMaxEvents)
        return;
    events[*n].button = button;
    events[*n].rule = rule;
    events[*n].age = age;
    events[*n].window = window;
    (*n)++;
}

/** A line off gameplay or without a rider: the line passes; held-back presses become masked ones. */
static void Idle(PcPunchGuard* g, PcGuardLine* in)
{
    for (int b = 0; b < kPgButtons; b++) {
        const int held = in->attack[b] > 0.0f;
        if (g->button[b].mode == kPgPending || g->button[b].mode == kPgDelayed)
            g->button[b].mode = held ? kPgMasked : kPgPass;
        if (g->button[b].mode == kPgMasked && !held)
            g->button[b].mode = kPgPass;
        g->button[b].prev = in->attack[b];
    }
    g->prevCross = in->cross > 0.0f;
    if (!in->riderValid) {                  // a new rider (or none): no event or state carries over
        g->started = 0;
        g->haveRail = g->haveJump = g->haveLand = 0;
    }
}

/** The window rule C1-C3 a fresh press at @p t falls in, or -1; its age in @p age, its window in @p window. */
static int Window(const PcPunchGuard* g, const PcGuardConfig* cfg, unsigned t, int* age, int* window)
{
    if (g->haveRail && cfg->railTicks > 0 && t - g->railExit <= (unsigned)cfg->railTicks) {
        *age = (int)(t - g->railExit), *window = cfg->railTicks;
        return kPgRuleRailExit;
    }
    if (g->haveJump && cfg->jumpTicks > 0 && t - g->jumpEdge <= (unsigned)cfg->jumpTicks) {
        *age = (int)(t - g->jumpEdge), *window = cfg->jumpTicks;
        return kPgRuleJump;
    }
    if (g->haveLand && cfg->landTicks > 0 && t - g->landing <= (unsigned)cfg->landTicks) {
        *age = (int)(t - g->landing), *window = cfg->landTicks;
        return kPgRuleLanding;
    }
    return -1;
}

int PcPunchGuardStep(PcPunchGuard* g, const PcGuardConfig* cfg, PcGuardLine* in, PcGuardEvent* events)
{
    int n = 0;
    if (!cfg->on) {
        PcPunchGuardReset(g);
        return 0;
    }
    if (!in->gameplay || !in->riderValid) {
        Idle(g, in);
        return 0;
    }
    const unsigned t = ++g->clock;
    const int cs = in->control, ms = in->motion, cross = in->cross > 0.0f;
    if (!g->started) {                      // the first line: no transition, no edge
        g->started = 1;
        g->prevControl = cs;
        g->prevMotion = ms;
        g->prevCross = cross;
    }
    const int pcs = g->prevControl, pms = g->prevMotion;
    const int wasAir = Air(pcs, pms), wasRail = Rail(pcs, pms);
    const int crossPress = cross && !g->prevCross;
    if (cross != g->prevCross)
        g->jumpEdge = t, g->haveJump = 1;
    if (wasRail && !Rail(cs, ms))
        g->railExit = t, g->haveRail = 1;
    if (wasAir && !Air(cs, ms))
        g->landing = t, g->haveLand = 1;
    const int firstAir = cs == kPgNaturalAir && pcs != kPgNaturalAir;
    const int unmask = Unmasks(cs) && cs != pcs;
    const int intoCruise = cs == kPgCruise && pcs != kPgCruise
                           && (wasAir || wasRail || pcs == kPgHandplant || pcs == kPgBoardPress);
    const int w = cfg->prewindTicks < kPgHistory ? cfg->prewindTicks : kPgHistory - 1;

    for (int b = 0; b < kPgButtons; b++) {
        const float v = in->attack[b];
        const int held = v > 0.0f, fresh = held && !(g->button[b].prev > 0.0f);
        int mode = g->button[b].mode;
        float out = v;
        int age, window, rule;
        g->button[b].hist[t % kPgHistory] = v;
        if (unmask && mode != kPgPass) {
            mode = kPgPass;
            Event(events, &n, b, kPgRuleUnmask, 0, 0);
        }
        if (mode == kPgMasked && !held)
            mode = kPgPass;
        if ((mode == kPgPending || mode == kPgDelayed) && cs != kPgCruise) {
            if (mode == kPgPending)         // off the snow (natural air, a bump, a board press): passes from here
                Event(events, &n, b, kPgRuleLeftGround, (int)(t - g->button[b].since), w);
            mode = kPgPass;
        }
        if (intoCruise && held && !fresh && mode == kPgPass) {
            mode = kPgMasked;
            Event(events, &n, b, kPgRuleHeldThrough, 0, 0);
        }
        if (mode == kPgMasked) {
            out = 0.0f;
        } else if (mode == kPgPending) {
            age = (int)(t - g->button[b].since);
            if (crossPress) {
                mode = kPgMasked;
                out = 0.0f;
                Event(events, &n, b, kPgRuleDroppedJump, age, w);
            } else if (age >= w) {
                mode = kPgDelayed;
                Event(events, &n, b, kPgRuleDelivered, age, w);
            } else {
                out = 0.0f;
            }
        } else if (fresh && cs == kPgCruise) {
            if ((rule = Window(g, cfg, t, &age, &window)) >= 0) {
                mode = kPgMasked;
                out = 0.0f;
                Event(events, &n, b, rule, age, window);
            } else if (mode == kPgPass && w > 0) {
                mode = kPgPending;
                g->button[b].since = t;
                out = 0.0f;
                Event(events, &n, b, kPgRuleHeldBack, 0, w);
            }                               // kPgDelayed: the press flows through the delay below
        }
        if (mode == kPgDelayed) {           // the value as it was w lines ago, until the history is quiet
            out = w > 0 ? g->button[b].hist[(t - (unsigned)w) % kPgHistory] : v;
            if (!(out > 0.0f)) {
                int busy = 0;
                for (int k = 0; k < w && !busy; k++)
                    busy = g->button[b].hist[(t - (unsigned)k) % kPgHistory] > 0.0f;
                if (!busy)
                    mode = kPgPass;
            }
        }
        if (firstAir) {                     // (no press is held back or delayed here: cs is not CS_Cruise)
            if (out > 0.0f)
                Event(events, &n, b, kPgRuleAirCarry, 0, 0);
            out = 0.0f;
        }
        g->button[b].mode = mode;
        g->button[b].prev = v;
        in->attack[b] = out;
    }
    g->prevControl = cs;
    g->prevMotion = ms;
    g->prevCross = cross;
    return n;
}

#ifndef PC_PUNCHGUARD_PURE
// ---- the driver (pc/controls/state.cpp calls PcControlsPunchGuard per consumed line) ----
#include <stdio.h>

#include "../../host/plat/hostlog.h"
#include "../../host/plat/settings.h"
#include "../classic.h"
#include "state.h"

enum { kReloadLines = 60 };                 ///< settings.ini is checked for changes once a second of lines

/** The guard's settings.ini keys, read again from the file when it changes while the game runs. */
static const char* const kKeys[] = {"punch_guard", "punch_guard_rail_ms", "punch_guard_jump_ms",
                                    "punch_guard_land_ms", "punch_guard_prewind_ms", "punch_guard_trace"};

static const char* const kControlNames[] = {"Cruise", "BoardPress", "Prewind", "Bump", "NaturalAir", "Spin", "Gate",
                                            "Railslide", "Wipeout", "Reset", "FinishLine", "Handplant", "UberGrind",
                                            "Void"};
static const char* const kMotionNames[] = {"Ground", "Air", "Wipeout", "Static", "Railslide", "Handplant"};

static PcPunchGuard sGuard[kPlatInputPlayers];
static PcGuardConfig sConfig;
static int sTrace;
static unsigned sGeneration = ~0u;
static int sWasOn = -1;

/** The settings, again whenever one changed (the menu, the console's set, the file: PlatSettingsGeneration). */
static void Config(void)
{
    const unsigned gen = PlatSettingsGeneration();
    if (gen == sGeneration)
        return;
    sGeneration = gen;
    sConfig.on = !strcmp(PcSettingOr("punch_guard", "0"), "1");
    sConfig.railTicks = PcPunchGuardTicks(PlatSettingInt("punch_guard_rail_ms", 50));
    sConfig.jumpTicks = PcPunchGuardTicks(PlatSettingInt("punch_guard_jump_ms", 100));
    sConfig.landTicks = PcPunchGuardTicks(PlatSettingInt("punch_guard_land_ms", 100));
    sConfig.prewindTicks = PcPunchGuardTicks(PlatSettingInt("punch_guard_prewind_ms", 50));
    sTrace = PlatSettingInt("punch_guard_trace", 0);
    if (sConfig.on != sWasOn || sTrace)
        HostLog("punchguard", "%s: windows rail %d, jump %d, landing %d, prewind %d ticks%s", sConfig.on ? "on" : "off",
                sConfig.railTicks, sConfig.jumpTicks, sConfig.landTicks, sConfig.prewindTicks,
                sTrace ? " (trace on)" : "");
    sWasOn = sConfig.on;
}

static const char* ControlName(int cs)
{
    return cs >= 0 && cs < (int)(sizeof kControlNames / sizeof kControlNames[0]) ? kControlNames[cs] : "?";
}

static const char* MotionName(int ms)
{
    return ms >= 0 && ms < (int)(sizeof kMotionNames / sizeof kMotionNames[0]) ? kMotionNames[ms] : "?";
}

/** The trace's line for one decision ("p1 AI tick 4123 Cruise/Ground: L1 press dropped: landing 3 ticks ago"). */
static void Trace(const struct PcPadLine* pl, const PcGuardEvent* e)
{
    char what[96];
    const char* b = PcPunchGuardButtonName(e->button);
    switch (e->rule) {
    case kPgRuleAirCarry:
        snprintf(what, sizeof what, "%s 0 on the first natural-air update (air carry)", b);
        break;
    case kPgRuleHeldThrough:
        snprintf(what, sizeof what, "%s held through: 0 until released", b);
        break;
    case kPgRuleRailExit:
    case kPgRuleJump:
    case kPgRuleLanding:
        snprintf(what, sizeof what, "%s press dropped: %s %d ticks ago (window %d)", b, PcPunchGuardRuleName(e->rule),
                 e->age, e->window);
        break;
    case kPgRuleHeldBack:
        snprintf(what, sizeof what, "%s press held back (window %d)", b, e->window);
        break;
    case kPgRuleDroppedJump:
        snprintf(what, sizeof what, "%s held-back press dropped: jump %d ticks after it (window %d)", b, e->age,
                 e->window);
        break;
    case kPgRuleDelivered:
        snprintf(what, sizeof what, "%s press delivered %d ticks late", b, e->age);
        break;
    case kPgRuleLeftGround:
        snprintf(what, sizeof what, "%s held-back press passes: off the snow %d ticks after it", b, e->age);
        break;
    default:
        snprintf(what, sizeof what, "%s passes again (%s)", b, PcPunchGuardRuleName(e->rule));
        break;
    }
    HostLog("punchguard", "p%d line %u AI tick %d %s/%s: %s", pl->pad + 1, pl->line, pl->rider->aiTick,
            ControlName(pl->rider->control), MotionName(pl->rider->motion), what);
}

void PcControlsPunchGuard(struct PcPadLine* pl)
{
    if (pl->pad == 0 && pl->line % kReloadLines == 0 && !PcClassic())
        PlatSettingsReload(kKeys, (int)(sizeof kKeys / sizeof kKeys[0]));
    Config();
    PcPunchGuard* g = &sGuard[pl->pad];
    if (!sConfig.on) {
        if (g->started || g->clock)
            PcPunchGuardReset(g);
        return;
    }
    if (pl->count < kPgFirstValue + kPgButtons)
        return;
    PcGuardLine line;
    PcGuardEvent events[kPgMaxEvents];
    line.gameplay = pl->context == kPlatContextGameplay;
    line.riderValid = pl->rider->valid;
    line.control = pl->rider->control;
    line.motion = pl->rider->motion;
    line.cross = pl->values[kPgCrossValue];
    memcpy(line.attack, pl->values + kPgFirstValue, sizeof line.attack);
    const int n = PcPunchGuardStep(g, &sConfig, &line, events);
    memcpy(pl->values + kPgFirstValue, line.attack, sizeof line.attack);
    for (int i = 0; sTrace && i < n; i++)
        Trace(pl, &events[i]);
}
#endif /* PC_PUNCHGUARD_PURE */
