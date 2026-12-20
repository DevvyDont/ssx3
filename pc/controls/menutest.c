// pc/controls/menutest.c: the menus filter's self-test (round C2; docs/port/CONTROLS.md 3, 12). Host build only, and
// only with PC_MENUS_SELFTEST_MAIN: tools/pc/menus_selftest.sh builds it with pc/controls/menus.c alone (no SDL, no
// game). In the game this unit is empty.
//
// It drives PcMenuIdleStep, PcControlsMenus and PcControlsMenusIdle with scripted lines: no switch passes everything;
// a button held across a switch (either way, twice in a row, analog) reads 0 until it is released, then presses
// again; a value pressed after the switch, the sticks and the first line pass; the menu line replaces the line in
// menu context only, not with classic = 1 or without side data; the ports are independent. Exit 0 when every check
// passed.
#ifdef PC_MENUS_SELFTEST_MAIN
#include "menus.h"

#include <stdio.h>
#include <string.h>

static int gFails, gChecks, gClassic;

int PcClassic(void)
{
    return gClassic;
}

void HostLog(const char* module, const char* fmt, ...)
{
    (void)module;
    (void)fmt;
}

#define CHECK(cond, what)                                                                                             \
    do {                                                                                                              \
        gChecks++;                                                                                                    \
        if (!(cond)) {                                                                                                \
            gFails++;                                                                                                 \
            printf("FAIL line %d: %s\n", __LINE__, what);                                                             \
        }                                                                                                             \
    } while (0)

enum { M = kPlatContextMenu, G = kPlatContextGameplay, kCross = 10, kL2 = 14, kLsLeft = 20 };

/** One line through PcMenuIdleStep: @p v's value @p a at @p av (and @p b at @p bv, -1: none). @return value @p a */
static float Step(PcMenuIdle* s, int context, int a, float av, int b, float bv, float* other)
{
    float v[kPlatInputValues];
    memset(v, 0, sizeof v);
    v[a] = av;
    if (b >= 0)
        v[b] = bv;
    PcMenuIdleStep(s, context, v, kPlatInputValues);
    if (other)
        *other = b >= 0 ? v[b] : 0.0f;
    return v[a];
}

int main(void)
{
    PcMenuIdle s;
    float o;
    int i;
    // the first line and no switch: everything passes
    memset(&s, 0, sizeof s);
    CHECK(Step(&s, G, kCross, 1.0f, -1, 0, 0) == 1.0f, "the first line passes (no switch before it)");
    for (i = 0; i < 5; i++)
        CHECK(Step(&s, G, kCross, i & 1 ? 0.0f : 1.0f, -1, 0, 0) == (i & 1 ? 0.0f : 1.0f), "no switch: passes");
    // Cross held from the pause menu into the race: 0 until released, then it presses again
    memset(&s, 0, sizeof s);
    Step(&s, M, kCross, 1.0f, -1, 0, 0);
    CHECK(Step(&s, G, kCross, 1.0f, -1, 0, 0) == 0.0f, "held across menu -> gameplay: 0");
    for (i = 0; i < 30; i++)
        CHECK(Step(&s, G, kCross, 1.0f, -1, 0, 0) == 0.0f, "still held: 0");
    CHECK(Step(&s, G, kCross, 0.0f, -1, 0, 0) == 0.0f && s.idle == 0, "released: no longer idle");
    CHECK(Step(&s, G, kCross, 1.0f, -1, 0, 0) == 1.0f, "pressed again: passes");
    // and the other way (gameplay -> menu: the Start that paused, the Cross of a jump into a menu)
    memset(&s, 0, sizeof s);
    Step(&s, G, 1, 1.0f, -1, 0, 0);
    CHECK(Step(&s, M, 1, 1.0f, -1, 0, 0) == 0.0f, "held across gameplay -> menu: 0");
    CHECK(Step(&s, M, 1, 0.0f, -1, 0, 0) == 0.0f && Step(&s, M, 1, 1.0f, -1, 0, 0) == 1.0f, "released, pressed");
    // a value not held at the switch passes at once; the sticks are never idle
    memset(&s, 0, sizeof s);
    Step(&s, M, kCross, 1.0f, kLsLeft, 1.0f, 0);
    CHECK(Step(&s, G, kCross, 1.0f, kLsLeft, 1.0f, &o) == 0.0f && o == 1.0f, "the stick held across: passes");
    CHECK(Step(&s, G, kCross, 1.0f, 11, 1.0f, &o) == 0.0f && o == 1.0f, "Square pressed after the switch: passes");
    // two switches in a row with Cross held: idle again at the second
    memset(&s, 0, sizeof s);
    Step(&s, M, kCross, 1.0f, -1, 0, 0);
    Step(&s, G, kCross, 1.0f, -1, 0, 0);
    CHECK(Step(&s, M, kCross, 1.0f, -1, 0, 0) == 0.0f, "back into the menu, still held: 0");
    CHECK(Step(&s, M, kCross, 0.0f, -1, 0, 0) == 0.0f && Step(&s, M, kCross, 1.0f, -1, 0, 0) == 1.0f, "released");
    // an analog value (L2's pressure) held across: 0 until it reads 0
    memset(&s, 0, sizeof s);
    Step(&s, M, kL2, 0.4f, -1, 0, 0);
    CHECK(Step(&s, G, kL2, 0.3f, -1, 0, 0) == 0.0f && Step(&s, G, kL2, 0.01f, -1, 0, 0) == 0.0f, "L2 held: 0");
    CHECK(Step(&s, G, kL2, 0.0f, -1, 0, 0) == 0.0f && Step(&s, G, kL2, 0.5f, -1, 0, 0) == 0.5f, "L2 released");
    // the switch line with nothing held: nothing idle
    memset(&s, 0, sizeof s);
    Step(&s, M, kCross, 0.0f, -1, 0, 0);
    CHECK(Step(&s, G, kCross, 0.0f, -1, 0, 0) == 0.0f && s.idle == 0 && Step(&s, G, kCross, 1.0f, -1, 0, 0) == 1.0f,
          "nothing held at the switch");

    // the filters: the menu line in menu context only; the idle per port; classic = 1: neither
    {
        sPlatPadLine side;
        float v[kPlatInputValues];
        PcPadLine pl;
        memset(&side, 0, sizeof side);
        memset(&pl, 0, sizeof pl);
        side.menu[kCross] = 1.0f;       // the line has Circle (a swapped binding), the menu line Cross
        pl.count = kPlatInputValues, pl.values = v, pl.side = &side;
        memset(v, 0, sizeof v);
        v[9] = 1.0f;
        pl.context = G;
        PcControlsMenus(&pl);
        CHECK(v[9] == 1.0f && v[kCross] == 0.0f, "gameplay: the line");
        pl.context = M;
        PcControlsMenus(&pl);
        CHECK(v[9] == 0.0f && v[kCross] == 1.0f, "menu: the menu line");
        memset(v, 0, sizeof v);
        v[9] = 1.0f;
        pl.side = 0;
        PcControlsMenus(&pl);
        CHECK(v[9] == 1.0f && v[kCross] == 0.0f, "no side data: the line");
        pl.side = &side;
        gClassic = 1;
        PcControlsMenus(&pl);
        CHECK(v[9] == 1.0f && v[kCross] == 0.0f, "classic: the line");
        // the idle: port 1 switches with Circle held, port 2 does not see it; classic: no idle
        gClassic = 0;
        pl.pad = 0, pl.context = M;
        PcControlsMenusIdle(&pl);
        pl.context = G;
        PcControlsMenusIdle(&pl);
        CHECK(v[9] == 0.0f, "port 1: held across: 0");
        v[9] = 1.0f;
        pl.pad = 1, pl.context = G;
        PcControlsMenusIdle(&pl);
        CHECK(v[9] == 1.0f, "port 2: its own state (its first line)");
        gClassic = 1;
        pl.pad = 0;
        PcControlsMenusIdle(&pl);
        CHECK(v[9] == 1.0f, "classic: no idle");
    }
    printf("menus self-test: %d checks, %d failed\n", gChecks, gFails);
    return gFails ? 1 : 0;
}
#endif /* PC_MENUS_SELFTEST_MAIN */
