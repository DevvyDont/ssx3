// pc/testctl.cpp: a running client's live test control (round K15; docs/online/HUB.md section 89). Host build only.
//
// SSX3_TEST_CTL=FILE (a development build only: a release build ignores it and says so): a test script writes commands
// into FILE (a temporary file renamed to it, so it is never read half written); the game thread takes them a quarter
// of a second later at the latest and deletes FILE. tools/online/ctm_session.py drives whole co-op career sessions with
// it: one client process through many segments, each doing something else, which the per-process test switches could
// not. One command a line:
//   env NAME=VALUE    the process's variable NAME (empty: unset), for the switches read as a segment starts
//                     (SSX3_CTM_TRANSPORT_TEST, SSX3_CTM_SESSION_TEST, SSX3_NET_PAD, ...)
//   hub STEPS         SSX3_HUB_TEST steps, run after the ones still waiting (pc/hub/hub.cpp)
//   press KEYS [N]    the pad's KEYs (start.up.cross ...), one every N frames (20), as a player presses them; while
//                     they run the pad script and the autopilot let go of the pad
//   pad K=V [K=V...]  the pad's values (pc/net's order: 10 Cross, 22 the stick forward) held in the autopilot's place;
//                     none: let go
//   auto 0|1          the development autopilot off or on (SSX3_TRACK_AUTOPILOT=1 made it possible)
//   shot NAME         the next frame's picture into SSX3_FRAME_DIR, its number in the log ("shot NAME: frame N")
//   where             the race tick and each human's place, in the log
//   transport L [E]   the map's Yes on the entry of location L with game event E (0-11; none: the place)
//   session P         Session point P: the Session map's Yes
//   states            the front end's state stack (hash, mode, on, shown, its screen), in the log
//   cut MS            the race's link cut both ways for MS (with SSX3_NET_SIM set: its conditioner)
//   say TEXT          TEXT in the log (a marker)
// Nothing here is simulation state: a press reaches the game as the pad's own, an env switch as that switch does.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "testctl.h"

#include "../host/gfx/framedump.h"
#include "../host/plat/hostlog.h"
#include "../host/plat/input.h"

extern "C" int PcRaceTick(void);                    // pc/net/race.cpp
extern "C" void PcNetTestCut(int ms);               // pc/net/netgame.cpp
extern "C" int PcCtmWorldRiderLocation(int rider);  // pc/ctm/world.cpp
extern "C" int PcCtmRiderPlace(int rider, float* xyz);
extern "C" int PcHook_ctm_transport(int location, int event);
extern "C" int PcHook_ctm_session(int id);

namespace {

enum {
    kPollFrames = 15,           ///< the file looked for this often
    kPressFrames = 4,           ///< a press's length (the pad's own test presses)
    kPressEvery = 20,
    kMaxKeys = 48,
    kPadValues = 24
};

struct TestCtl {
    int on;                     ///< -1: not read yet
    char path[512];
    int frame;
    int autoOff;
    int padOn;
    float pad[kPadValues];
    int keys[kMaxKeys], numKeys, nextKey, every, wait;
} gT = {-1, {0}, 0, 0, 0, {0.0f}, {0}, 0, 0, 0, 0};

const struct {
    const char* name;
    int bits;
} kKeys[] = {{"start", 0x0008}, {"up", 0x0010}, {"right", 0x0020}, {"down", 0x0040}, {"left", 0x0080},
             {"triangle", 0x1000}, {"circle", 0x2000}, {"cross", 0x4000}, {"square", 0x8000}, {"none", 0},
             {"l2", 0x0100}, {"r2", 0x0200}, {"l1", 0x0400}, {"r1", 0x0800}};

void SetEnv(char* kv)
{
    char* eq = strchr(kv, '=');
    if (!eq || strncmp(kv, "SSX3_", 5) != 0)
        return;
#ifdef _WIN32
    _putenv(kv);                // (NAME= takes it out)
#else
    *eq = 0;
    if (eq[1])
        setenv(kv, eq + 1, 1);
    else
        unsetenv(kv);
#endif
}

void Press(const char* p)
{
    gT.numKeys = gT.nextKey = gT.wait = 0;
    size_t all = strcspn(p, " ");
    gT.every = p[all] && atoi(p + all) > kPressFrames ? atoi(p + all) : kPressEvery;
    while (*p && *p != ' ' && gT.numKeys < kMaxKeys) {
        const size_t len = strcspn(p, ". ");
        for (unsigned k = 0; k < sizeof kKeys / sizeof kKeys[0]; k++)
            if (strlen(kKeys[k].name) == len && !strncmp(p, kKeys[k].name, len))
                gT.keys[gT.numKeys++] = kKeys[k].bits;
        p += len + (p[len] == '.');
    }
}

void Run(char* line)
{
    line[strcspn(line, "\r\n")] = 0;
    if (!line[0])
        return;
    HostLog("test", "control: %s (race tick %d)", line, PcRaceTick());
    char* arg = strchr(line, ' ');
    if (arg)
        *arg++ = 0;
    else
        arg = line + strlen(line);
    if (!strcmp(line, "env")) {
        SetEnv(arg);
    } else if (!strcmp(line, "hub")) {
        PcHubTestSteps(arg);
    } else if (!strcmp(line, "press")) {
        Press(arg);
    } else if (!strcmp(line, "pad")) {
        memset(gT.pad, 0, sizeof gT.pad);
        gT.padOn = 0;
        int k, used;
        float v;
        for (const char* p = arg; sscanf(p, " %d=%f%n", &k, &v, &used) == 2; p += used)
            if (k >= 0 && k < kPadValues)
                gT.pad[k] = v, gT.padOn = 1;
    } else if (!strcmp(line, "auto")) {
        gT.autoOff = atoi(arg) == 0;
    } else if (!strcmp(line, "shot")) {
        GfxShotAsk(arg);
    } else if (!strcmp(line, "transport")) {
        int loc = -1, event = -1;
        if (sscanf(arg, "%d %d", &loc, &event) >= 1)
            PcHook_ctm_transport(loc, event + 1);
    } else if (!strcmp(line, "cut")) {
        PcNetTestCut(atoi(arg));
    } else if (!strcmp(line, "session")) {
        PcHook_ctm_session(atoi(arg));
    } else if (!strcmp(line, "states")) {
        PcHubTestStates();
    } else if (!strcmp(line, "where")) {
        for (int r = 0; r < 2; r++) {
            float p[3];
            if (PcCtmRiderPlace(r, p))
                HostLog("test", "rider %d at location %d, (%.0f %.0f %.0f)", r, PcCtmWorldRiderLocation(r), p[0], p[1],
                        p[2]);
        }
    }
}

} // namespace

void PcTestCtlFrame(void)
{
    if (gT.on < 0) {
        const char* e = getenv("SSX3_TEST_CTL");
        gT.on = e && *e;
        snprintf(gT.path, sizeof gT.path, "%s", e ? e : "");
#ifdef SSX3_RELEASE_BUILD
        if (gT.on)
            HostLog("test", "SSX3_TEST_CTL: ignored (a release build; the test control is a development build's)");
        gT.on = 0;
#endif
    }
    if (!gT.on)
        return;
    if (gT.nextKey < gT.numKeys && --gT.wait <= 0) {
        if (gT.keys[gT.nextKey])
            PlatInputTestPress(0, (unsigned int)gT.keys[gT.nextKey], kPressFrames);
        gT.nextKey++;
        gT.wait = gT.every;
    } else if (gT.numKeys && gT.nextKey >= gT.numKeys && --gT.wait <= 0) {
        gT.numKeys = gT.nextKey = 0;        // (the last press's time over: the pad's own again)
    }
    if (++gT.frame % kPollFrames)
        return;
    FILE* f = fopen(gT.path, "r");
    if (!f)
        return;
    static char text[8192];
    const size_t n = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    remove(gT.path);
    text[n] = 0;
    for (char* p = text; *p;) {
        char* end = strchr(p, '\n');
        char* next = end ? end + 1 : p + strlen(p);
        if (end)
            *end = 0;
        Run(p);
        p = next;
    }
}

int PcTestCtlPadHeld(void)
{
    return gT.on > 0 && gT.numKeys > 0;
}

int PcTestCtlPad(float* v, int n)
{
    if (gT.on <= 0 || !gT.padOn)
        return 0;
    for (int k = 0; k < n; k++)
        v[k] = k < kPadValues ? gT.pad[k] : 0.0f;
    return 1;
}

int PcTestCtlAutopilot(void)
{
    return gT.on <= 0 || !gT.autoOff;
}
