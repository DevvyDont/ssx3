// pc/controls/devtest.c: the controllers core's self-test (round C5; docs/port/CONTROLS.md section 6). Host build
// only, and only with PC_DEVICES_SELFTEST_MAIN: tools/pc/devices_selftest.sh builds it with pc/controls/devices.c
// alone (no SDL, no game) for Linux and Windows. In the game this unit is empty.
//
// It drives the model (devices.h) with scripted devices and times: the PS2's stick curve against cPS2PadDevice's
// formula for all 256 raw steps (and every SDL value), Radial and the triggers against today's ReadStick and
// ReadTrigger, the assignment rules (6.3: the first input, the takeover after pad_takeover_ms and its window, Player 2
// in Multi Play pressing alone, fixed players, two fixed to one player), duplicates (one serial, presses in step, the
// virtual one kept, a known pair at the next start, Swap), Ignored (never opened; the SDL hint), identities (#2) and
// controllers.ini's round trip. Exit 0 when every check passed.
#ifdef PC_DEVICES_SELFTEST_MAIN
#include "devices.h"

#include "../../host/plat/input.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static int gFails, gChecks, gVerbose;
static char gLastLog[512];

/** plat/hostlog's stand-in: the line kept (and printed with -v). */
void HostLog(const char* module, const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(gLastLog, sizeof gLastLog, fmt, ap);
    va_end(ap);
    if (gVerbose)
        printf("  [%s] %s\n", module, gLastLog);
}

#define CHECK(cond, ...)                                                                                              \
    do {                                                                                                              \
        gChecks++;                                                                                                    \
        if (!(cond)) {                                                                                                \
            gFails++;                                                                                                 \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                               \
            printf(__VA_ARGS__);                                                                                      \
            printf("\n");                                                                                             \
        }                                                                                                             \
    } while (0)

// ---- references (copies of the code the model replaces or follows) ----

/** src/input/inputparse.cpp's Analog_326EB0. */
static float RefAnalog(int v)
{
    if (v < 0)
        v = 0;
    return v * 0.003921568859368563f;
}

/** host/plat/input.c's ReadStick before round C5 (dead zone 0.25). */
static void RefStick(int ax, int ay, float dz, float* x, float* y)
{
    float fx = ax / 32767.0f;
    float fy = ay / 32767.0f;
    float m = sqrtf(fx * fx + fy * fy);
    float k;
    if (m <= dz) {
        *x = *y = 0.0f;
        return;
    }
    k = (m > 1.0f ? 1.0f : (m - dz) / (1.0f - dz)) / m;
    *x = fx * k < -1.0f ? -1.0f : fx * k > 1.0f ? 1.0f : fx * k;
    *y = fy * k < -1.0f ? -1.0f : fy * k > 1.0f ? 1.0f : fy * k;
}

/** host/plat/input.c's ReadTrigger before round C5 (kTriggerDeadZone 30). */
static float RefTrigger(int raw)
{
    float v = raw / 32767.0f, dz = 30 / 255.0f, r;
    if (v <= dz)
        return 0.0f;
    r = (v - dz) / (1.0f - dz);
    return r < 0.0f ? 0.0f : r > 1.0f ? 1.0f : r;
}

static float Clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

static void TestSticks(void)
{
    int raw, v, bad = 0, firstNeg = -1, firstPos = -1;
    for (raw = 0; raw < 256; raw++) {
        // the game's own expressions, data[4] = raw (an unsigned char promoted to int)
        float neg = RefAnalog(((79 - raw) * 0xFF) / 79);
        float pos = RefAnalog(((raw - 176) * 0xFF) / 79);
        bad += PcDevPs2Half(raw, 0) != neg || PcDevPs2Half(raw, 1) != pos;
        if (neg > 0.0f)
            firstNeg = raw;
        if (pos > 0.0f && firstPos < 0)
            firstPos = raw;
    }
    CHECK(!bad, "the PS2 curve differs from cPS2PadDevice's formula at %d of 256 raw steps", bad);
    CHECK(firstNeg == 78 && firstPos == 177, "first movement at raw %d / %d (78 / 177)", firstNeg, firstPos);
    CHECK(PcDevPs2Half(0, 0) == 1.0f && PcDevPs2Half(255, 1) == 1.0f, "full deflection reads 1");
    for (v = -32768, bad = 0; v <= 32767; v++) {   // every SDL value: one half non-zero, split back exactly
        float x, y;
        int r = PcDevPs2Raw(v);
        PcDevStickPs2(v, 0, &x, &y);
        bad += r != (v + 32768) / 256 || Clamp01(-x) != PcDevPs2Half(r, 0) || Clamp01(x) != PcDevPs2Half(r, 1)
               || y != 0.0f;
    }
    CHECK(!bad, "the PS2 curve over SDL's values: %d bad", bad);
    for (v = -32768, bad = 0; v <= 32767; v += 97) {   // Radial, outer edge 0: today's ReadStick
        int w;
        for (w = -32768; w <= 32767; w += 1031) {
            float x0, y0, x1, y1;
            RefStick(v, w, 0.25f, &x0, &y0);
            PcDevStickRadial(v, w, 0.25f, 0.0f, &x1, &y1);
            bad += x0 != x1 || y0 != y1;
        }
    }
    CHECK(!bad, "Radial (25 %%, outer 0) differs from today's ReadStick at %d points", bad);
    {
        float x, y;
        PcDevStickRadial(26500, 0, 0.25f, 0.2f, &x, &y);    // past 1 - outer: full
        CHECK(x == 1.0f && y == 0.0f, "outer edge 20 %%: 81 %% reads full (%f)", x);
    }
}

static void TestTriggers(void)
{
    PcDevTrigger t;
    int v, bad = 0;
    memset(&t, 0, sizeof t);
    for (v = 0; v <= 32767; v++)
        bad += PcDevTriggerRead(&t, v, 30, 0, kPcDevThreshold) != RefTrigger(v);
    CHECK(!bad, "Threshold (30, release 0) differs from today's ReadTrigger at %d values", bad);
    memset(&t, 0, sizeof t);
    CHECK(PcDevTriggerRead(&t, 5000, 30, 10, kPcDevThreshold) > 0.0f, "past 30/255: pressed");
    CHECK(PcDevTriggerRead(&t, 3000, 30, 10, kPcDevThreshold) == 1.0f / 255.0f, "within the release: held");
    CHECK(PcDevTriggerRead(&t, 2400, 30, 10, kPcDevThreshold) == 0.0f, "under the release point: released");
    CHECK(PcDevTriggerRead(&t, 3000, 30, 10, kPcDevThreshold) == 0.0f, "released, under the press point: 0");
    memset(&t, 0, sizeof t);
    CHECK(PcDevTriggerRead(&t, 30000, 30, 0, kPcDevRapid) > 0.0f, "Rapid: a press");
    CHECK(PcDevTriggerRead(&t, 26000, 30, 0, kPcDevRapid) == 0.0f, "Rapid: 12 %% up from the top releases");
    CHECK(PcDevTriggerRead(&t, 29500, 30, 0, kPcDevRapid) > 0.0f, "Rapid: 10 %% down from the lowest presses");
    CHECK(PcDevTriggerRead(&t, 0, 30, 0, kPcDevRapid) == 0.0f, "Rapid: at rest");
}

/** A device's facts. */
static PcDevFacts Facts(unsigned short vid, unsigned short pid, const char* name, const char* serial, int device,
                        int isVirtual, int xinput)
{
    PcDevFacts f;
    memset(&f, 0, sizeof f);
    f.vid = vid, f.pid = pid;
    snprintf(f.name, sizeof f.name, "%s", name);
    snprintf(f.serial, sizeof f.serial, "%s", serial);
    f.device = f.realDevice = device;
    f.isVirtual = isVirtual;
    f.xinput = xinput;
    f.wireless = -1;
    snprintf(f.backend, sizeof f.backend, "%s", xinput ? "XInput" : "HIDAPI");
    return f;
}

/** Opens a device (arrival then open). @return its entry, or -1 when the model declined it */
static int Plug(PcDevModel* m, unsigned int handle, PcDevFacts f, long long now)
{
    char serial[kPcDevNameMax];
    snprintf(serial, sizeof serial, "%s", f.serial);
    f.serial[0] = 0;
    if (!PcDevArrive(m, handle, &f, now))
        return -1;
    snprintf(f.serial, sizeof f.serial, "%s", serial);
    return PcDevOpened(m, handle, &f, now);
}

/** A button press (down this poll, up the next) of entry @p d at @p t, and the model stepped. */
static void Press(PcDevModel* m, int d, long long t)
{
    PcDevInput(m, d, t, 1, 1, 1);
    PcDevStep(m, t);
    PcDevInput(m, d, t + 1, 0, 0, 0);
    PcDevStep(m, t + 1);
}

static void Run(PcDevModel* m, long long from, long long to)
{
    long long t;
    for (t = from; t <= to; t++)
        PcDevStep(m, t);
}

static void TestAssignment(void)
{
    PcDevModel m;
    int a, b, c;
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 1, Facts(0x045E, 0x0B13, "Xbox Series", "", kPlatDeviceXbox, 0, 1), 0);
    b = Plug(&m, 2, Facts(0x054C, 0x0CE6, "DualSense", "aa:bb", kPlatDevicePS5, 0, 0), 0);
    CHECK(a >= 0 && b >= 0 && a != b, "two pads open (%d, %d)", a, b);
    CHECK(PcDevActive(&m, 0) < 0, "connecting does not make player 1");
    PcDevInput(&m, a, 100, 0, 0, 1);            // a stick at 30 %: activity, no claim
    Run(&m, 100, 140);
    CHECK(PcDevActive(&m, 0) < 0, "drift does not make player 1");
    Press(&m, a, 200);
    CHECK(PcDevActive(&m, 0) == a, "the first press makes player 1 (%d)", PcDevActive(&m, 0));
    Press(&m, b, 700);
    Run(&m, 702, 800);
    CHECK(PcDevActive(&m, 0) == a, "a press while player 1's pad was used 500 ms ago takes nothing");
    Press(&m, b, 1300);
    Run(&m, 1302, 1400);
    CHECK(PcDevActive(&m, 0) == b, "a press after 1100 ms idle takes player 1 over");
    CHECK(PcDevActive(&m, 1) < 0, "no player 2 outside Multi Play");
    // the takeover's window: the idle pad moves within it (a duplicate lagging): no takeover
    Press(&m, a, 3000);
    PcDevInput(&m, b, 3010, 1, 1, 1);
    PcDevStep(&m, 3010);
    PcDevInput(&m, b, 3011, 0, 0, 0);
    Run(&m, 3011, 3100);
    CHECK(PcDevActive(&m, 0) == b, "a press with the active pad pressing 10 ms later takes nothing (%d)",
          PcDevActive(&m, 0));
    // Multi Play: player 2 is the next pad to press alone
    CHECK(PcDevPlayerPresent(&m, 1) == 1, "player 2 reads connected while a candidate exists");
    PcDevSetMultiPlay(&m, 1);
    Press(&m, a, 5000);
    Press(&m, b, 5005);                         // with player 1's: not alone
    Run(&m, 5006, 5100);
    CHECK(PcDevActive(&m, 1) < 0, "a press with player 1's within the window is not player 2");
    Press(&m, a, 6000);
    Run(&m, 6002, 6100);
    CHECK(PcDevActive(&m, 1) == a, "a press alone in Multi Play makes player 2 (%d)", PcDevActive(&m, 1));
    c = Plug(&m, 3, Facts(0x057E, 0x2009, "Pro Controller", "98:b6", kPlatDeviceSwitch, 0, 0), 6200);
    Press(&m, c, 9000);
    Run(&m, 9002, 9100);
    CHECK(PcDevActive(&m, 0) == c && PcDevActive(&m, 1) == a, "player 2 keeps its pad; player 1 idle: taken over");
    PcDevSetMultiPlay(&m, 0);
    CHECK(PcDevActive(&m, 1) < 0, "leaving Multi Play frees player 2");
    // fixed: b to player 1 drives it, even without input; an Auto press does not take it
    CHECK(PcDevSet(&m, b, "player", "1"), "set player 1");
    PcDevStep(&m, 9200);
    CHECK(PcDevActive(&m, 0) == b, "a pad fixed to player 1 drives it (%d)", PcDevActive(&m, 0));
    Press(&m, c, 12000);
    Run(&m, 12002, 12100);
    CHECK(PcDevActive(&m, 0) == b, "an Auto pad does not take a fixed player");
    // two fixed to player 1: the last used (the takeover rule)
    CHECK(PcDevSet(&m, c, "player", "1"), "set player 1");
    Press(&m, c, 15000);
    Run(&m, 15002, 15100);
    CHECK(PcDevActive(&m, 0) == c, "two fixed to player 1: the other one after idle (%d)", PcDevActive(&m, 0));
    Press(&m, b, 15200);
    Run(&m, 15202, 15300);
    CHECK(PcDevActive(&m, 0) == c, "two fixed to player 1: not while the active one is in use");
    CHECK(PcDevSet(&m, a, "player", "unused") && PcDevPlayerOf(&m, a) < 0, "Not used drives nobody");
    PcDevGone(&m, 3);
    CHECK(PcDevActive(&m, 0) < 0 || PcDevActive(&m, 0) == b, "a disconnect frees its player");
    PcDevStep(&m, 15400);
    CHECK(PcDevActive(&m, 0) == b, "the other fixed pad drives player 1 again");
}

static void TestTwins(void)
{
    PcDevModel m, m2;
    int a, b, i;
    char ini[8192], hint[256];
    // one serial on two devices: the virtual one kept at once
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 10, Facts(0x057E, 0x2009, "Pro Controller", "98:b6:e9", kPlatDeviceSwitch, 0, 0), 0);
    Press(&m, a, 100);
    b = Plug(&m, 11, Facts(0x28DE, 0x11FF, "Steam Virtual Gamepad", "98:b6:e9", kPlatDeviceXbox, 1, 1), 500);
    CHECK(m.dev[a].closeAsked && !m.dev[b].closeAsked, "one serial: the real one closed, the virtual kept");
    CHECK(PcDevActive(&m, 0) == b, "player 1 moves to the kept one");
    CHECK(PcDevNoticeDue(&m) == a, "the notice is due for the new pair");
    PcDevClosed(&m, a);
    // presses in step: an emulator's Xbox pad (XInput) beside a real Switch pad, no serials
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 20, Facts(0x057E, 0x2009, "Pro Controller", "", kPlatDeviceSwitch, 0, 0), 0);
    b = Plug(&m, 21, Facts(0x045E, 0x028E, "Xbox 360 Controller", "", kPlatDeviceXbox, 0, 1), 0);
    for (i = 0; i < 5; i++) {
        Press(&m, a, 1000 + i * 300);
        Press(&m, b, 1000 + i * 300 + 8);
    }
    Run(&m, 2500, 2600);
    CHECK(!m.dev[a].closeAsked && !m.dev[b].closeAsked, "5 presses in step: not yet a pair");
    Press(&m, a, 3000);                         // alone: the count starts again
    Run(&m, 3002, 3100);
    for (i = 0; i < 5; i++) {
        Press(&m, b, 4000 + i * 300);
        Press(&m, a, 4000 + i * 300 + 12);
    }
    Run(&m, 5500, 5600);
    CHECK(!m.dev[a].closeAsked && !m.dev[b].closeAsked, "a solo press resets the count");
    Press(&m, b, 6000);
    Press(&m, a, 6004);
    CHECK(m.dev[a].closeAsked && !m.dev[b].closeAsked, "6 in step: one controller; the XInput Xbox pad kept");
    CHECK(PcDevActive(&m, 0) == b, "player 1 on the kept one (%d)", PcDevActive(&m, 0));
    PcDevClosed(&m, a);
    CHECK(PcDevPlayerPresent(&m, 1) == 0, "a closed twin is no player 2 candidate");
    // remembered: the next start does not open the real one while its twin is open
    PcDevFormat(&m, ini, sizeof ini);
    PcDevInit(&m2, 0, 1000);
    PcDevParse(&m2, ini);
    b = Plug(&m2, 31, Facts(0x045E, 0x028E, "Xbox 360 Controller", "", kPlatDeviceXbox, 0, 1), 0);
    a = Plug(&m2, 30, Facts(0x057E, 0x2009, "Pro Controller", "", kPlatDeviceSwitch, 0, 0), 0);
    CHECK(b >= 0 && a < 0, "a known pair: the real one not opened (%d, %d)", b, a);
    PcDevGone(&m2, 31);                         // the program closed: the real one opens when asked again
    a = Plug(&m2, 30, Facts(0x057E, 0x2009, "Pro Controller", "", kPlatDeviceSwitch, 0, 0), 100);
    CHECK(a >= 0, "its twin gone: the real one opens");
    b = Plug(&m2, 32, Facts(0x045E, 0x028E, "Xbox 360 Controller", "", kPlatDeviceXbox, 0, 1), 200);
    CHECK(b >= 0 && m2.dev[a].closeAsked, "the twin back: the real one closed again");
    CHECK(PcDevNoticeDue(&m2) < 0 || !m2.dev[PcDevNoticeDue(&m2)].noticeDue, "no second notice");
    PcDevClosed(&m2, a);
    // Swap: the real one used, the virtual one closed
    CHECK(PcDevSwap(&m2, b), "swap");
    CHECK(m2.dev[b].closeAsked && m2.dev[a].twinUsed == 0 && m2.dev[b].twinUsed == 1, "swapped");
    PcDevClosed(&m2, b);
    CHECK(PcDevArrive(&m2, 30, &m2.dev[a].facts, 300) == 1, "the used one opens");
    // Ignored
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 40, Facts(0x057E, 0x2009, "Pro Controller", "", kPlatDeviceSwitch, 0, 0), 0);
    CHECK(PcDevSet(&m, a, "player", "ignored") && m.dev[a].closeAsked, "Ignored closes it");
    PcDevClosed(&m, a);
    PcDevGone(&m, 40);
    CHECK(Plug(&m, 41, Facts(0x057E, 0x2009, "Pro Controller", "", kPlatDeviceSwitch, 0, 0), 10) < 0,
          "Ignored: never opened again");
    CHECK(PcDevIgnoreHint(&m, hint, sizeof hint) == 1 && !strcmp(hint, "0x057E/0x2009"), "the SDL hint: %s", hint);
    PcDevGone(&m, 41);
    // two identical pads with serials, one ignored: opened to read the serial, the ignored one closed again
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 50, Facts(0x054C, 0x0CE6, "DualSense", "s1", kPlatDevicePS5, 0, 0), 0);
    b = Plug(&m, 51, Facts(0x054C, 0x0CE6, "DualSense", "s2", kPlatDevicePS5, 0, 0), 0);
    PcDevSet(&m, b, "player", "ignored");
    PcDevFormat(&m, ini, sizeof ini);
    PcDevInit(&m2, 0, 1000);
    PcDevParse(&m2, ini);
    a = Plug(&m2, 60, Facts(0x054C, 0x0CE6, "DualSense", "s2", kPlatDevicePS5, 0, 0), 0);
    CHECK(a >= 0 && m2.dev[a].closeAsked, "an ignored serial: closed again once read");
    PcDevClosed(&m2, a);
    CHECK(PcDevArrive(&m2, 60, &m2.dev[a].facts, 5) == 0, "and not opened again when asked again");
    CHECK(PcDevIgnoreHint(&m2, hint, sizeof hint) == 0, "no hint while a pad of that VID / PID is used");
}

static void TestIni(void)
{
    PcDevModel m, m2;
    int a, b, k;
    char ini[8192], v1[32], v2[32];
    static const char* const keys[] = {"player", "layout", "vibration", "prompts", "stick_response", "ls_deadzone",
                                       "rs_deadzone", "stick_outer", "l2_press", "r2_press", "trigger_release",
                                       "trigger_mode"};
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 1, Facts(0x054C, 0x0CE6, "DualSense", "aa:bb", kPlatDevicePS5, 0, 0), 0);
    b = Plug(&m, 2, Facts(0x045E, 0x0B13, "Xbox Series", "", kPlatDeviceXbox, 0, 1), 0);
    CHECK(!strcmp(m.dev[a].id, "054C:0CE6:aa:bb") && !strcmp(m.dev[b].id, "045E:0B13:Xbox Series"),
          "identities: %s, %s", m.dev[a].id, m.dev[b].id);
    CHECK(PcDevSet(&m, a, "vibration", "75") && PcDevSet(&m, a, "layout", "pro") && PcDevSet(&m, a, "prompts",
          "switch") && PcDevSet(&m, a, "stick_response", "radial") && PcDevSet(&m, a, "ls_deadzone", "10")
          && PcDevSet(&m, a, "l2_press", "51") && PcDevSet(&m, a, "trigger_mode", "rapid"), "settings set");
    CHECK(!PcDevSet(&m, a, "vibration", "60") && !PcDevSet(&m, a, "ls_deadzone", "51")
          && !PcDevSet(&m, a, "nope", "1"), "bad values refused");
    CHECK(PcDevPromptDevice(&m, a) == kPlatDeviceSwitch, "prompts Switch");
    PcDevFormat(&m, ini, sizeof ini);
    CHECK(strstr(ini, "[controller 054C:0CE6:aa:bb]") && !strstr(ini, "Xbox Series"), "fresh entries not written");
    PcDevInit(&m2, 0, 1000);
    PcDevParse(&m2, ini);
    a = PcDevById(&m2, "054C:0CE6:aa:bb");
    for (k = 0; k < (int)(sizeof keys / sizeof keys[0]) && a >= 0; k++) {
        PcDevGet(&m, PcDevById(&m, "054C:0CE6:aa:bb"), keys[k], v1, sizeof v1);
        PcDevGet(&m2, a, keys[k], v2, sizeof v2);
        CHECK(!strcmp(v1, v2), "%s: %s after the round trip, %s before", keys[k], v2, v1);
    }
    CHECK(a >= 0 && m2.dev[a].facts.vid == 0x054C && m2.dev[a].facts.pid == 0x0CE6, "VID / PID from the identity");
    // classic: the defaults whatever the file says
    m2.classic = 1;
    CHECK(PcDevSettingsOf(&m2, a)->vibration == 100 && PcDevSettingsOf(&m2, a)->stick == kPcDevStickPS2,
          "classic: the defaults");
    // identical serial-less pads: #2 by connection order; the first back takes its own identity again
    PcDevInit(&m, 0, 1000);
    a = Plug(&m, 1, Facts(0x0F0D, 0x00C1, "HORI Pad", "", kPlatDeviceSwitch, 0, 0), 0);
    b = Plug(&m, 2, Facts(0x0F0D, 0x00C1, "HORI Pad", "", kPlatDeviceSwitch, 0, 0), 0);
    CHECK(!strcmp(m.dev[b].id, "0F0D:00C1:HORI Pad#2"), "the second identical pad: %s", m.dev[b].id);
    PcDevGone(&m, 1);
    a = Plug(&m, 3, Facts(0x0F0D, 0x00C1, "HORI Pad", "", kPlatDeviceSwitch, 0, 0), 10);
    CHECK(a >= 0 && !strcmp(m.dev[a].id, "0F0D:00C1:HORI Pad"), "reconnected: %s", a >= 0 ? m.dev[a].id : "-");
    // the migration: a fresh active pad takes the save's layout and vibration once
    Press(&m, a, 100);
    CHECK(PcDevAdopt(&m, 0, 1, 0) == 1 && m.dev[a].set.layout == 1 && m.dev[a].set.vibration == 0, "adopted");
    CHECK(PcDevAdopt(&m, 0, 0, 1) == 0, "only once");
}

int main(int argc, char** argv)
{
    gVerbose = argc > 1 && !strcmp(argv[1], "-v");
    TestSticks();
    TestTriggers();
    TestAssignment();
    TestTwins();
    TestIni();
    printf("devices self-test: %d checks, %d failed\n", gChecks, gFails);
    return gFails ? 1 : 0;
}
#else
typedef int PcDevTestUnused;        ///< (an empty unit otherwise)
#endif /* PC_DEVICES_SELFTEST_MAIN */
