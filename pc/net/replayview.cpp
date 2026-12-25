// pc/net/replayview.cpp: the replay viewer (round RP1; docs/online/REPLAYS.md 5, 12; replayview.h). Host build only;
// inert unless the game starts as a viewer. Presentation only: the race is the log's (pc/net/netgame.cpp: its frames,
// its checks, its stop, its end, the restart), nothing here writes simulation state.
//
// - The entry: `--replay FILE [--names FILE] [--slot N]` on the game's command line (read by a constructor before the
//   others read the environment, as `--thumbs-run` is): SSX3_NET_REPLAY, SSX3_REPLAY_VIEW=1, SSX3_REPLAY_NAMES,
//   SSX3_REPLAY_SLOT, and SSX3_DEBUGFE (the race loads from the debug front end, as a descriptor race's does). The
//   names' file holds "name <slot> <text>" lines (names never travel in the log: REPLAYS.md 4.3); the hub's download
//   gives them (round RP3, which also starts the viewer from its Replays page).
// - The controls: the game gets no input at all (PlatInputSetNeutral, from boot); the viewer reads player 1's presses
//   beside the hold (PlatInputNeutralPresses: the pad and the keys as the player bound them, so the prompts' glyphs
//   are the right keys). Cross or Start pause and play; L1 / R1 the previous / next rider (pc/net/spectate.cpp, from
//   the first tick); Circle the speed, round 1x, 2x, 4x, 0.5x (the vblank rate, every tick simulated and drawn; left
//   / right a step down / up, unlisted: the PS2 prompts have no glyph for them); Square skips to the next heat's
//   start, or to the end (32 vblanks a tick, the race's pictures dropped, the sound effects muted; Cross, Start or
//   Square again stops it there); Select (View) starts again; Triangle leaves. The prompt bar shows at the start,
//   while paused and for a few seconds after a press. While loading, a press is the intro's skip (pc/net/prerace.cpp
//   reads it there).
// - The pause holds the frame as the free camera's freeze does (race_hold: drawn, not simulated; the sound paused).
// - The overlay (pc/ui, game_render_top): top left "REPLAY" with the speed, PAUSED or SKIPPING; the prompt bar at the
//   start, while paused and for a few seconds after a press. The race changed (netgame's stop): "This replay was made
//   on <build>; the race changed here.", then back (a press, or after kStopShowMs; exit 7). The end: the results card
//   (the race's own standings, the names from the side file), Watch again or Leave (exit 0); after a finish the
//   podium plays first, as online.
// - Round RP3: the online hub's Replays page starts a view in its own process (pc/net/netgame.cpp PcNetHubReplayOpen,
//   PcReplayViewBegin): the same viewer, but a leave (Triangle, the card's Leave, the race changed) ends the race to
//   the front end instead of exiting, and the hub reads the outcome (PcReplayViewOutcome: 0, 7) on its way back.
// - Tests: SSX3_REPLAY_TEST="T:b[,T:b...]" presses button b (cross, start, l1, r1, left, right, square, select,
//   triangle, circle) at race tick T, "wMS:b" MS ms after the entry before it fired (a pause runs no tick), or
//   "card:b" once the results card shows, "podium:b" while the podium plays; one at a time, kTestGap frames apart, none while a restart loads (T is the
//   new race's tick after a restart).
#include <stdio.h>
#include <string.h>

#define SKIP_ASM 1
#define HOST 1
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Weverything"
#include "main/game.h"
#include "sound/ssxaudio.h"
#pragma clang diagnostic pop

#include "../../host/plat/eekernel.h"
#include "../../host/plat/hostlog.h"
#include "../../host/plat/input.h"
#include "../hub/hub.h"
#include "../hub/hubui.h"
#include "../ui/ui.h"
#include "match.h"
#include "podium.h"
#include "race.h"
#include "replayview.h"
#include "rollback.h"
#include "spectate.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

extern "C" char* getenv(const char* name);      // not <stdlib.h> (common.h's ulong)
extern "C" int atoi(const char* s);
extern "C" int setenv(const char* name, const char* value, int overwrite);
extern "C" void exit(int code) __attribute__((noreturn));
extern "C" cSSXAudio* cAudioInterface_bxAudio() __asm__("bxAudio__15cAudioInterface");
extern "C" int cPauseState_Flags;
extern "C" int cPauseState_FlagsTable[];

namespace {

/** The PS2 button word's bits (plat/input's script layout). */
enum {
    kSelect = 0x0001, kStart = 0x0008, kRight = 0x0020, kLeft = 0x0080, kL1 = 0x0400, kR1 = 0x0800,
    kTriangle = 0x1000, kCircle = 0x2000, kCross = 0x4000, kSquare = 0x8000
};

enum {
    kSpeeds = 4,
    kNormal = 1,                ///< kSpeed's 1x
    kHintMs = 4000,             ///< the prompt bar after a press
    kStartHintMs = 6000,        ///< and at the race's start
    kStopShowMs = 10000,        ///< the race changed: the message's longest showing
    kExitChanged = 7,           ///< the exit after the race changed (0: the viewer left; 6: refused, netgame.cpp)
    kTests = 32,
    kTestGap = 10               ///< frames between two test presses (each is read before the next)
};
const float kSpeed[kSpeeds] = {0.5f, 1.0f, 2.0f, 4.0f};
const char* const kSpeedName[kSpeeds] = {"0.5x", "1x", "2x", "4x"};
const char* const kCharName[10] = {"Moby", "Kaori", "Allegra", "Mac", "Zoe", "Griff", "Elise", "Nate", "Psymon",
                                   "Viggo"};

struct sTest {
    int tick;                   ///< race tick, or (wait) ms after the entry before
    int wait;                   ///< 1: tick is a wait in ms; 2: at the results card; 3: during the podium
    unsigned int button;
};

struct {
    int on;                     ///< a viewer process (the constructor), or the hub's in-process view (round RP3)
    int hub;                    ///< round RP3: the hub's in-process view (a leave ends the race, no exit)
    int outcome;                ///< round RP3: how it ended (PcReplayViewOutcome; -1: running)
    int speed;                  ///< kSpeed's index
    int paused;
    int skipping, skipTo;       ///< a skip under way, to that race tick
    int card;                   ///< the results card shows
    int warmed;
    int frozen, savedFlags, pausedAudio;    ///< the pause's freeze (as pc/freecam.cpp's)
    unsigned long long hintUntil;           ///< the prompt bar shows until then (HostMonotonicNs)
    unsigned long long stopNs;              ///< the race changed: when the message began
    int started;                ///< the race's first tick was seen (the start's hint)
    int restarting;             ///< the race is to load again: nothing until it has (the old race's last frames)
    sTest tests[kTests];
    int nTests, nextTest, testGap;
    unsigned long long testNs;  ///< when the last test fired
} sv = {0, 0, -1, kNormal};

unsigned long long NowNs()
{
    return HostMonotonicNs();
}

/** Sets "NAME=value" in the environment (the C library's and, on Windows, the process block too). */
void PutEnv(const char* name, const char* value)
{
#ifdef _WIN32
    _putenv_s(name, value);
#else
    setenv(name, value, 1);
#endif
}

/** The command line's arguments after the program, as UTF-8 (at most @p max, each up to 1 KB): the count. */
int Args(char (*out)[1024], int max)
{
    int n = 0;
#ifdef _WIN32
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    for (int i = 1; argv && i < argc && n < max; i++)
        if (WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, out[n], 1024, NULL, NULL) > 0)
            n++;
    if (argv)
        LocalFree(argv);
#else
    static char buf[8192];
    FILE* f = fopen("/proc/self/cmdline", "rb");
    if (!f)
        return 0;
    size_t len = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[len] = 0;
    for (size_t at = strlen(buf) + 1; at < len && n < max; at += strlen(buf + at) + 1)
        snprintf(out[n++], 1024, "%s", buf + at);
#endif
    return n;
}

/**
 * `--replay FILE [--names FILE] [--slot N]`: the viewer's variables, before any constructor reads the environment
 * (pc/net/netgame.cpp's Boot reads SSX3_NET_REPLAY; the clean exe's disc check runs at priority 103).
 */
__attribute__((constructor(102))) void ReplayArgs(void)
{
    static char args[16][1024];
    const int n = Args(args, 16);
    for (int i = 0; i + 1 < n; i++) {
        if (!strcmp(args[i], "--replay")) {
            PutEnv("SSX3_NET_REPLAY", args[i + 1]);
            PutEnv("SSX3_REPLAY_VIEW", "1");
        } else if (!strcmp(args[i], "--names")) {
            PutEnv("SSX3_REPLAY_NAMES", args[i + 1]);
        } else if (!strcmp(args[i], "--slot")) {
            PutEnv("SSX3_REPLAY_SLOT", args[i + 1]);
        }
    }
    const char* v = getenv("SSX3_REPLAY_VIEW");
    const char* r = getenv("SSX3_NET_REPLAY");
    sv.on = v && *v == '1' && r && *r;
    if (!sv.on)
        return;
    PutEnv("SSX3_DEBUGFE", "1");    // the race loads from the debug front end, as a descriptor race's does
    HostLog("replay", "the replay viewer: %s", r);
}

/** SSX3_REPLAY_TEST's presses (tests). */
void ReadTests()
{
    static const char* const kName[] = {"select", "start", "right", "left", "l1", "r1", "triangle", "circle",
                                        "cross", "square"};
    static const unsigned int kBit[] = {kSelect, kStart, kRight, kLeft, kL1, kR1, kTriangle, kCircle, kCross,
                                        kSquare};
    for (const char* t = getenv("SSX3_REPLAY_TEST"); t && *t && sv.nTests < kTests;) {
        sTest& e = sv.tests[sv.nTests];
        e.wait = !strncmp(t, "card:", 5) ? 2 : !strncmp(t, "podium:", 7) ? 3 : *t == 'w';
        e.tick = e.wait >= 2 ? 0 : atoi(t + e.wait);
        const char* c = strchr(t, ':');
        if (!c)
            break;
        e.button = 0;
        for (unsigned k = 0; k < sizeof kName / sizeof kName[0]; k++)
            if (!strncmp(c + 1, kName[k], strlen(kName[k])))
                e.button = kBit[k];
        if (e.button)
            sv.nTests++;
        t = strchr(c, ',');
        t = t ? t + 1 : 0;
    }
    if (sv.nTests)
        HostLog("replay", "test: %d presses (SSX3_REPLAY_TEST)", sv.nTests);
}

/** The test presses due now (each as one press, on player 1's pad: PlatInputTestPress, read back as the player's). */
void Tests(int tick)
{
    if (sv.testGap > 0) {
        sv.testGap--;
        return;
    }
    if (sv.nextTest < sv.nTests) {
        const sTest& e = sv.tests[sv.nextTest];
        const bool due = e.wait == 3 ? PcNetPodiumOn() != 0
                         : e.wait == 2 ? sv.card != 0
                         : e.wait ? sv.testNs && NowNs() - sv.testNs >= (unsigned long long)e.tick * 1000000ull
                                  : tick >= e.tick;
        if (!due)
            return;
        PlatInputTestPress(0, e.button, 4);
        HostLog("replay", "test: button 0x%04x pressed at race tick %d", e.button, tick);
        sv.testNs = NowNs();
        sv.testGap = kTestGap;
        sv.nextTest++;
    }
}

/** The pause's freeze (pc/freecam.cpp's): the sound paused with the pause state's flags, the frame held by the caller. */
void Freeze(int on)
{
    if (on == sv.frozen)
        return;
    cSSXAudio* a = cAudioInterface_bxAudio();
    if (on) {
        sv.savedFlags = cPauseState_Flags;
        cPauseState_Flags = cPauseState_FlagsTable[2];
        sv.pausedAudio = a && !a->mAudioPaused;
        if (sv.pausedAudio)
            a->PauseAudio();
    } else {
        cPauseState_Flags = sv.savedFlags;
        if (sv.pausedAudio && a)
            a->ResumeAudio();
        sv.pausedAudio = 0;
    }
    sv.frozen = on;
}

void Hint(int ms)
{
    const unsigned long long until = NowNs() + (unsigned long long)ms * 1000000ull;
    sv.hintUntil = until > sv.hintUntil ? until : sv.hintUntil;
}

void SkipEnd(const char* why)
{
    if (!sv.skipping)
        return;
    sv.skipping = 0;
    PcNetViewerFast(0);
    HostLog("replay", "the skip ends at race tick %d (%s)", PcRaceTick(), why);
}

/** Back to the start: the race again from its load; the viewer's own state as at the start. */
void Again(const char* why)
{
    HostLog("replay", "again from the start (%s)", why);
    SkipEnd("again");
    Freeze(0);
    sv.paused = sv.card = 0;
    sv.started = 0;
    sv.stopNs = 0;
    sv.restarting = 1;
}

/**
 * The viewer leaves with exit code @p code (0 left, 7 the race changed). Round RP3: the hub's in-process view ends
 * the race to the front end instead (a running race now, PcRaceLeave; a finished one by the caller's return, race.cpp)
 * and keeps the code for the hub (PcReplayViewOutcome).
 */
void Leave(int code, const char* why)
{
    Freeze(0);
    HostLog("replay", "the viewer leaves (%s)", why);
    if (!sv.hub)
        exit(code);
    SkipEnd("the leave");
    sv.outcome = code;
    sv.paused = sv.card = 0;
    HostSetVblankRate(1.0);
    if (!PcRaceFinished())
        PcRaceLeave(why);           // (back to the front end at the frame's end: race_hold's LeaveAsked)
}

/** The controls while the race runs (presses @p press). @return 1 when the race is to load again (restart) */
int Controls(unsigned int press, int tick)
{
    if (press)
        Hint(kHintMs);
    if (press & kTriangle) {
        Leave(0, "Triangle");
        return 1;                   // (round RP3: the hub's view, whose race now leaves: nothing more this frame)
    }
    if (press & kSelect) {
        Again("Select");
        PcNetViewerRestart();
        return 1;
    }
    if (sv.skipping && (press & (kCross | kStart | kSquare))) {
        SkipEnd("stopped by a press");
        return 0;
    }
    if (press & (kCross | kStart)) {
        sv.paused = !sv.paused;
        HostLog("replay", "%s at race tick %d", sv.paused ? "paused" : "playing", tick);
    }
    if (press & kL1)
        PcNetSpectatePress(-1);
    if (press & kR1)
        PcNetSpectatePress(1);
    const int was = sv.speed;
    if ((press & kLeft) && sv.speed > 0)
        sv.speed--;
    if ((press & kRight) && sv.speed < kSpeeds - 1)
        sv.speed++;
    if (press & kCircle)
        sv.speed = sv.speed == kSpeeds - 1 ? 0 : sv.speed + 1;     // 1x, 2x, 4x, 0.5x, 1x ...
    if (sv.speed != was) {
        HostLog("replay", "speed %s at race tick %d", kSpeedName[sv.speed], tick);
        if (!sv.skipping)
            HostSetVblankRate(kSpeed[sv.speed]);
    }
    if ((press & kSquare) && !sv.skipping) {
        const int to = PcNetViewerSkipTarget();
        if (to > tick) {
            sv.skipping = 1;
            sv.skipTo = to;
            sv.paused = 0;
            HostLog("replay", "skip from race tick %d to %d", tick, to);
            PcNetViewerFast(1);
        }
    }
    return 0;
}

/** Rider @p r's name on the card: its player's (the side file's), P<n> without one, a computer's character. */
void RowName(const PcRaceResultRow& r, int humans, char* buf, int size)
{
    if (r.rider < humans) {
        if (!PcRaceSlotName(r.rider, buf, size) || !buf[0])
            snprintf(buf, size, "P%d", r.rider + 1);
    } else {
        snprintf(buf, size, "%s", r.character >= 0 && r.character < 10 ? kCharName[r.character] : "CPU");
    }
}

/** Row @p r's result as the hub's results screen gives it (pc/hub/hubreturn.cpp): a race's time (m:ss.cc, the game's
 *  clock), a trick event's points, DNF. */
void RowResult(const PcRaceResultRow& r, const PcRaceDesc& d, char* buf, int size)
{
    const int e = PcHubLoadEvent(d);
    const bool race = e == kPcHubEventRace || e == kPcHubEventMarathonRace;
    const int v = r.score;
    if (e == kPcHubEventFreeRide) {
        snprintf(buf, size, "%s", r.dnf ? "-" : "Done");
    } else if (r.dnf && (d.match.heats <= 1 || race)) {
        snprintf(buf, size, "DNF");
    } else if (race && (d.match.heats <= 1 || d.match.raceScore == kPcMatchTime)) {
        const long long ms = (long long)v * 1000 / 60;
        snprintf(buf, size, "%d:%02d.%02d", (int)(ms / 60000), (int)(ms / 1000 % 60), (int)(ms / 10 % 100));
    } else if (v >= 1000000) {
        snprintf(buf, size, "%d,%03d,%03d pts", v / 1000000, v / 1000 % 1000, v % 1000);
    } else if (v >= 1000) {
        snprintf(buf, size, "%d,%03d pts", v / 1000, v % 1000);
    } else {
        snprintf(buf, size, "%d pts", v);
    }
}

void DrawCard()
{
    PcRaceDesc d;
    PcRaceResultRow rows[kPcRaceSlots];
    if (!PcRaceGetDesc(&d))
        return;
    int n = PcRaceStandingsNow(rows, kPcRaceSlots);
    for (int a = 1; a < n; a++)                 // by place
        for (int b = a; b > 0 && rows[b].place < rows[b - 1].place; b--) {
            PcRaceResultRow t = rows[b];
            rows[b] = rows[b - 1];
            rows[b - 1] = t;
        }
    const float W = PcUiWidth();
    PcUiRect all = {0.0f, 0.0f, W, 1080.0f};
    PcUiBox(all, 0xF0100A04u, 0xF8100A04u, true, 0.0f, 0, 0.0f);   // over the game's own results
    const float pw = 960.0f, rh = 78.0f, top = 190.0f;
    PcUiRect panel = {0.5f * (W - pw), top, pw, 150.0f + rh * (float)n};
    PcUiPanel(panel, 0.95f);
    char label[96], title[160];
    PcHubLoadEventLabel(d, false, label, sizeof label);
    snprintf(title, sizeof title, "%s  -  %s", PcHubLoadTrackName(d), label);
    PcUiText(panel.x + 48.0f, top + 34.0f, 30.0f, kPcUiMuted, "RESULTS", kPcUiBold);
    PcUiText(panel.x + 48.0f, top + 72.0f, 40.0f, kPcUiInk, title, kPcUiBold);
    for (int i = 0; i < n; i++) {
        const float y = top + 140.0f + rh * (float)i;
        char place[8], name[24], result[24];
        snprintf(place, sizeof place, "%d", rows[i].place);
        RowName(rows[i], d.humans, name, sizeof name);
        RowResult(rows[i], d, result, sizeof result);
        const unsigned int ink = rows[i].rider < d.humans ? kPcUiInk : kPcUiSoft;
        PcUiText(panel.x + 64.0f, y, 44.0f, rows[i].place == 1 ? kPcUiAmber : kPcUiMuted, place, kPcUiBold);
        PcUiText(panel.x + 150.0f, y + 4.0f, 38.0f, ink, name, 0);
        if (rows[i].autoRode)
            PcUiText(panel.x + 160.0f + PcUiTextWidth(38.0f, name), y + 12.0f, 26.0f, kPcUiSmall, "AUTO", 0);
        PcUiText(panel.x + pw - 64.0f, y + 4.0f, 38.0f, ink, result, kPcUiAlignRight);
    }
    const int actions[] = {kPcUiBack, kPcUiConfirm};
    const char* const labels[] = {"Leave", "Watch again"};
    PcUiPromptBar("", actions, labels, 2);
}

void DrawStop(const PcReplayViewInfo& in)
{
    const float W = PcUiWidth(), pw = 1100.0f;
    char text[200];
    // the build's version (its label up to "+": the commit after it means nothing to a player)
    snprintf(text, sizeof text, "This replay was made on %.*s; the game changed here.", (int)strcspn(in.build, "+"),
             in.build);
    const float th = PcUiTextHeight(pw - 96.0f, 36.0f, text);
    PcUiRect panel = {0.5f * (W - pw), 420.0f, pw, th + 96.0f};
    PcUiPanel(panel, 0.95f);
    PcUiTextWrap(panel.x + 48.0f, panel.y + 48.0f, pw - 96.0f, 36.0f, kPcUiInk, text, 0);
    const int actions[] = {kPcUiBack};
    const char* const labels[] = {"Leave"};
    PcUiPromptBar("", actions, labels, 1);
}

void DrawRace(const PcReplayViewInfo& in)
{
    // bottom centre, under the spectating label (the game's HUD keeps the corners and the top)
    const char* state = sv.skipping ? "SKIPPING" : sv.paused ? "PAUSED" : kSpeedName[sv.speed];
    const float ts = 28.0f, W = PcUiWidth();
    const float w1 = PcUiTextWidth(ts, "REPLAY"), w2 = PcUiTextWidth(ts, state);
    const float cw = w1 + w2 + 76.0f, y = 912.0f;
    PcUiRect chip = {0.5f * (W - cw), y, cw, 52.0f};
    PcUiPanel(chip, 0.8f);
    PcUiText(chip.x + 24.0f, y + 12.0f, ts, kPcUiOrange, "REPLAY", kPcUiBold);
    PcUiText(chip.x + 52.0f + w1, y + 12.0f, ts, sv.skipping || sv.paused ? kPcUiAmber : kPcUiInk, state, kPcUiBold);
    if (!sv.paused && NowNs() > sv.hintUntil)
        return;
    const int actions[] = {kPcUiTabPrev, kPcUiTabNext, kPcUiConfirm, kPcUiOption, kPcUiAlt, kPcUiView, kPcUiBack};
    const char* const labels[] = {"", "Rider", sv.paused ? "Play" : "Pause", "Speed",
                                  in.heat > 0 && in.heat < in.heats ? "Next heat" : "Skip to end", "Restart", "Leave"};
    PcUiPromptBar("", actions, labels, 7);
}

} // namespace

extern "C" int PcReplayViewOn(void)
{
    return sv.on;
}

extern "C" void PcReplayViewBegin(void)
{
    Freeze(0);
    sv.on = 1;
    sv.hub = 1;
    sv.outcome = -1;
    sv.speed = kNormal;
    sv.paused = sv.skipping = sv.skipTo = sv.card = 0;
    sv.hintUntil = sv.stopNs = 0;
    sv.started = sv.restarting = 0;
    sv.nTests = sv.nextTest = sv.testGap = 0;
    sv.testNs = 0;
    sv.warmed = 0;                  // (the tests read again: SSX3_REPLAY_TEST holds for each view)
    HostLog("replay", "the replay viewer, from the hub (in this process)");
}

extern "C" void PcReplayViewEnd(void)
{
    if (!sv.hub)
        return;
    Freeze(0);
    SkipEnd("the view's end");
    sv.on = sv.hub = 0;
    HostLog("replay", "the hub's replay view is over (outcome %d)", sv.outcome);
}

extern "C" int PcReplayViewOutcome(void)
{
    return sv.outcome;
}

extern "C" float PcReplayViewRate(void)
{
    return kSpeed[sv.speed];
}

extern "C" int PcReplayViewHold(struct cGame* game)
{
    if (!sv.on || !game || PcRollbackResimulating())
        return 0;
    if (sv.hub && sv.outcome >= 0)
        return 1;                   // round RP3: left: the race leaves at race_hold's next LeaveAsked
    if (!sv.warmed) {
        sv.warmed = 1;
        PcUiWarm();                 // the prompts' atlas on a thread, while the race loads
        ReadTests();
    }
    PcReplayViewInfo in;
    PcNetViewerInfo(&in);
    if (sv.restarting) {
        if (!in.loaded)
            return 0;               // the old race's frames, to its leave (the load is at the front end's next frame)
        sv.restarting = 0;
    }
    const int tick = PcRaceTick();
    const int finished = PcRaceFinished();
    if (finished && in.stopTick < 0) {      // the race is over: the podium (Cross skips it), then the card
        SkipEnd("the race's end");          // (PcReplayViewRaceEnd reads the presses there)
        Freeze(0);
        Tests(tick);
        if (PcNetPodiumOn() && (PlatInputNeutralPresses() & (kCross | kStart)))
            PcNetPodiumSkip();
        return 0;
    }
    unsigned int press = 0;
    if (tick >= 0) {                // (while loading, a press is the intro's skip: pc/net/prerace.cpp)
        Tests(tick);
        press = PlatInputNeutralPresses();
    }
    if (in.stopTick >= 0) {         // the race changed: the message, then back
        SkipEnd("the race changed");
        Freeze(1);
        if (!sv.stopNs) {
            sv.stopNs = NowNs();
            HostLog("replay", "the race changed at race tick %d: the replay stops (made on %s)", in.stopTick,
                    in.build);
        }
        if ((press & (kCross | kTriangle | kCircle | kStart)) || NowNs() - sv.stopNs > kStopShowMs * 1000000ull)
            Leave(kExitChanged, "the race changed");
        return 1;                   // (round RP3: the hub's view leaves at the next frame)
    }
    if (tick >= 0 && !sv.started) {
        sv.started = 1;
        Hint(kStartHintMs);
    }
    if (sv.skipping && (tick >= sv.skipTo || in.ended))
        SkipEnd(in.ended ? "the log's end" : "the heat's start");
    if (in.ended) {                 // the log is over before the race (a host's end, a run cut short): the card
        if (!sv.card)
            HostLog("replay", "the log's end at race tick %d: the results card", tick);
        sv.card = 1;
        Freeze(1);
        if (press & kCross) {
            Again("Watch again");
            PcNetViewerRestart();
            return 0;               // (the frame runs on to the race's abort: race_hold)
        }
        if (press & kTriangle)
            Leave(0, "the results card");
        return 1;
    }
    if (tick >= 0 && PcRaceActive()) {
        if (Controls(press, tick))
            return 0;
        if (sv.paused) {
            Freeze(1);
            return 1;
        }
    }
    Freeze(0);
    return 0;
}

extern "C" int PcReplayViewRaceEnd(struct cGame* game)
{
    if (!sv.on || !game)
        return 0;
    if (sv.hub && sv.outcome >= 0)
        return 2;                   // round RP3: left (the hub's view): the race leaves to the front end
    if (sv.restarting)
        return 0;
    if (!sv.card) {
        sv.card = 1;
        HostLog("replay", "the race's end: the results card");
    }
    Tests(PcRaceTick());
    const unsigned int press = PlatInputNeutralPresses();
    if (press & kCross) {
        Again("Watch again");
        return 1;
    }
    if (press & kTriangle) {
        Leave(0, "the results card");
        return 2;                   // (round RP3: the hub's view: race.cpp leaves to the front end)
    }
    return 0;
}

extern "C" void PcReplayViewDraw(void)
{
    if (!sv.on)
        return;
    PcReplayViewInfo in;
    PcNetViewerInfo(&in);
    const bool race = PcRaceActive() && PcRaceTick() >= 0 && !PcRaceFinished();  // (not over the podium)
    if (!race && !sv.card && in.stopTick < 0 && !sv.skipping)
        return;
    PcUiBegin();
    if (in.stopTick >= 0)
        DrawStop(in);
    else if (sv.card)
        DrawCard();
    else
        DrawRace(in);
    PcUiEnd();
}
