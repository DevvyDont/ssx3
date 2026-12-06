// Host platform layer: plat/perf, the performance telemetry (see perf.h; notes/port/TELEMETRY.md). Never compiled by
// the PS2 build.
#include "perf.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "console.h"
#include "eekernel.h"
#include "hostlog.h"
#include "input.h"
#include "settings.h"
#include "window.h"

enum {
    kWindowNs = 500000000,          ///< the published values' window: 0.5 s
    kLines = 64,                    ///< pad lines remembered (the game's cache holds 30)
    kFrames = 16                    ///< game frames remembered (the pacer shows the last two)
};

/** A pad line: when it was sampled, and the input event it carries (0: none). */
typedef struct {
    int line;
    unsigned long long sampleNs, eventNs;
    int script;                     ///< the event is SSX3_PAD_SCRIPT's (its time is the sample's)
} sLine;

/** A game frame: the newest pad line its tick consumed, and an event first shown by it. */
typedef struct {
    int frame;
    unsigned long long sampleNs, eventNs;
    int script, shown;              ///< shown: the event's first picture was counted
} sFrameRec;

/** The window's sums (main thread, except where the lock is noted). */
typedef struct {
    unsigned long long startNs, mainWait0;
    int pictures, gameFrames;
    unsigned long long swapRunNs, swapPresenterNs, presenterNs;
    unsigned long long displayNs;   ///< round R2: the pacer's waits for the display (PlatPerfDisplayWait)
    unsigned long long gpuNs;
    int gpuCount;
    double latencyMs;               ///< sum of present - sample
    int latencyCount;
    unsigned long long overlayNs;
} sWindow;

static pthread_mutex_t gLock = PTHREAD_MUTEX_INITIALIZER;     // gLines, gPending*, gEventWait (the timer thread)
// round R1: the measuring window (gWin, gFrames, gView): the render thread's pictures (PlatPerfPresented, GpuTime,
// DisplayWait, PresenterBegin / End) and main's game frames (PlatPerfGameFrame). Taken before gLock
static pthread_mutex_t gWinLock = PTHREAD_MUTEX_INITIALIZER;
static int gInit;
static int gOverlay;                // perf_overlay / `perf on|off`
static unsigned int gItems;
static int gLogEvery;               // SSX3_PERF_LOG=N: a log line every N seconds (0: none)
static FILE* gTimes;                // SSX3_PERF_TIMES=file: each picture's game frame and interval (round N0A2)
static unsigned long long gLastPictureNs;
static sLine gLines[kLines];
static unsigned long long gPendingEventNs, gAppliedEventNs;
static double gEventWaitMs = -1.0;  // the measured wait of an SDL event for its pad sample (EMA; < 0: none seen)
static int gEventWaits;
static unsigned long long gPumpNs, gPumpSampledNs;  // the last pump (PlatPerfInputApplied); the last one sampled
static double gModelAcc, gModelSpan;    // the window's modelled event wait (see PlatPerfPadSample), ns^2 and ns
static double gModelMs = -1.0;          // the last window's (< 0: none yet)
static sFrameRec gFrames[kFrames];
static int gLinesRead;
static unsigned long long gLastSampleNs, gPresenterStartNs;
static int gInPresenter;
static sWindow gWin;
static sPlatPerfView gView;
static float gPing = -1.0f;
static sPlatPerfNet gNet;                                       // round N3E: PlatPerfSetNet (gLock)
static unsigned int gNetSerial;
static char gNotice[96];                                        // PlatPerfSetNotice (gLock)
static unsigned int gNoticeSerial;
static unsigned long long gNextLogNs;
static double gLogEventMs[2];       // since the last log line: event-to-first-present sums ([0] SDL, [1] script)
static double gLogCpuSec, gLogCpuWallSec;  // round R2: the process's CPU time and the wall time at the last log line
static int gLogEventCount[2];

static const struct {
    const char* name;
    unsigned int bit;
} kItems[] = {
    {"fps", kPlatPerfFps}, {"frametime", kPlatPerfFrameTime}, {"cpu", kPlatPerfCpu}, {"tick", kPlatPerfTick},
    {"gpu", kPlatPerfGpu}, {"latency", kPlatPerfLatency}, {"tickrate", kPlatPerfTickRate}, {"ping", kPlatPerfPing},
    {"jitter", kPlatPerfJitter}, {"loss", kPlatPerfLoss}, {"lead", kPlatPerfLead}, {"rollback", kPlatPerfRollback},
    {"servertick", kPlatPerfServerTick}, {"netstate", kPlatPerfNetState},
};
enum { kNumItems = sizeof kItems / sizeof kItems[0] };

/** The kPlatPerf* bits of a comma / blank separated list of item names (unknown names are logged and skipped). */
static unsigned int ParseItems(const char* list)
{
    unsigned int bits = 0;
    const char* p = list;
    while (*p) {
        size_t n = strcspn(p, ", \t");
        int i;
        for (i = 0; n && i < kNumItems; i++)
            if (strlen(kItems[i].name) == n && !strncmp(kItems[i].name, p, n))
                break;
        if (n && i < kNumItems)
            bits |= kItems[i].bit;
        else if (n)
            HostLog("perf", "perf_overlay_items: unknown item '%.*s'", (int)n, p);
        p += n;
        p += strspn(p, ", \t");
    }
    return bits;
}

/** Round O2: perf_overlay or perf_overlay_items changed (the Graphics Options menu): shown at once. */
static void SettingChanged(const char* key, const char* value, void* user)
{
    (void)user;
    if (!strcmp(key, "perf_overlay"))
        gOverlay = atoi(value) != 0;
    else
        gItems = ParseItems(value);
}

/** Reads the settings once; round O2: then follows their changes (SettingChanged). */
static void Init(void)
{
    const char* e;
    if (gInit)
        return;
    gInit = 1;
    PlatSettingsOnChange("perf_overlay", SettingChanged, 0);
    PlatSettingsOnChange("perf_overlay_items", SettingChanged, 0);
    gOverlay = PlatSettingInt("perf_overlay", 0) != 0;
    e = PlatSetting("perf_overlay_items");
    // rounds R2, N3E: an older default, untouched, is the new one (for this run: the menu's rows show it; the file
    // takes it at the next change)
    if (!strcmp(e, "fps,cpu,tick,gpu,latency") || !strcmp(e, "fps,frametime,cpu,tick,gpu,latency"))
        PlatSettingApply("perf_overlay_items", PlatSettingDefault("perf_overlay_items"));
    gItems = ParseItems(PlatSetting("perf_overlay_items"));
    e = getenv("SSX3_PERF_LOG");
    gLogEvery = e ? atoi(e) : 0;
    // SSX3_PERF_TIMES=file (round N0A2, a measurement option): a line "frame interval-us" a picture, for frame-time
    // percentiles (online rollback's cost against DESIGN.md §4.2)
    e = getenv("SSX3_PERF_TIMES");
    if (e && *e && !(gTimes = fopen(e, "w")))
        HostLog("perf", "SSX3_PERF_TIMES: cannot write %s", e);
    gView.gpuMs = gView.latencyMs = gView.pingMs = -1.0f;
}

int PlatPerfOverlayOn(void)
{
    Init();
    return gOverlay;
}

void PlatPerfSetOverlay(int on)
{
    Init();
    gOverlay = on != 0;
}

unsigned int PlatPerfItems(void)
{
    Init();
    return gItems;
}

int PlatPerfWantGpu(void)
{
    Init();
    return gOverlay || gLogEvery > 0;
}

unsigned int PlatPerfView(sPlatPerfView* view)
{
    unsigned int serial;
    Init();
    pthread_mutex_lock(&gWinLock);      // round R1
    *view = gView;
    serial = gView.serial;
    pthread_mutex_unlock(&gWinLock);
    view->pingMs = gPing;
    return serial;
}

/** Round R2: the CPU time of the whole process (every thread) in s, or < 0 when the system cannot tell. */
static double ProcessCpuSec(void)
{
    struct timespec ts;
    if (clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &ts) != 0)
        return -1.0;
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

/** Starts a new window at @p now. */
static void ResetWindow(unsigned long long now)
{
    memset(&gWin, 0, sizeof gWin);
    gWin.startNs = now;
    gWin.mainWait0 = HostMainWaitNs();
}

/** Publishes the window ending at @p now and starts the next. */
static void EndWindow(unsigned long long now)
{
    sWindow* w = &gWin;
    double wallNs = (double)(now - w->startNs);
    double waitNs = (double)(HostMainWaitNs() - w->mainWait0);
    double runNs = wallNs - waitNs;                         // main holding the baton
    double busyNs = runNs + (double)w->presenterNs - (double)(w->swapRunNs + w->swapPresenterNs);
    double eventWait;
    sPlatPerfView v = gView;

    if (runNs < 0.0)
        runNs = 0.0;
    v.serial = gView.serial + 1 ? gView.serial + 1 : 1;
    v.fps = (float)(w->pictures * 1e9 / wallNs);
    v.frameMs = (float)(wallNs / 1e6 / w->pictures);
    v.cpuMs = (float)(busyNs > 0.0 ? busyNs / 1e6 / w->pictures : 0.0);
    v.tickHz = (float)(w->gameFrames * 1e9 / wallNs);
    if (w->gameFrames)
        v.tickMs = (float)((runNs - (double)w->swapRunNs) / 1e6 / w->gameFrames);
    if (w->gpuCount)
        v.gpuMs = (float)((double)w->gpuNs / 1e6 / w->gpuCount);
    pthread_mutex_lock(&gLock);
    if (gModelSpan > 0.0)
        gModelMs = gModelAcc / gModelSpan / 1e6;
    gModelAcc = gModelSpan = 0.0;
    eventWait = gModelMs >= 0.0 ? gModelMs : (double)HostVblankPeriodNs() / 2e6;   // no pumps (Linux): half a tick
    pthread_mutex_unlock(&gLock);
    if (w->latencyCount)
        v.latencyMs = (float)(w->latencyMs / w->latencyCount + eventWait);
    v.refreshHz = PlatWindowRefreshRate();
    v.paced = strcmp(PlatSetting("fps"), "native") != 0;     // round O2: as it is now
    gView = v;
    if (gLogEvery > 0 && now >= gNextLogNs) {
        gNextLogNs = now + (unsigned long long)gLogEvery * 1000000000ull;
        HostLog("perf", "%.1f fps (%.2f ms), cpu %.2f ms/picture, tick %.2f ms x %.1f/s, gpu %.2f ms (%d), latency "
                "%.1f ms = sample-to-present %.1f + event wait %.1f (modelled; measured %.1f over %d SDL events); "
                "event-to-present: SDL %.1f ms (%d), script %.1f ms (%d); main waits %.0f%%; overlay %.3f ms/picture",
                v.fps, v.frameMs, v.cpuMs, v.tickMs, v.tickHz, w->gpuCount ? v.gpuMs : -1.0f, w->gpuCount, v.latencyMs,
                w->latencyCount ? w->latencyMs / w->latencyCount : -1.0, eventWait, gEventWaitMs, gEventWaits,
                gLogEventCount[0] ? gLogEventMs[0] / gLogEventCount[0] : -1.0, gLogEventCount[0],
                gLogEventCount[1] ? gLogEventMs[1] / gLogEventCount[1] : -1.0, gLogEventCount[1],
                waitNs * 100.0 / wallNs, (double)w->overlayNs / 1e6 / w->pictures);
        {
            double cpu = ProcessCpuSec(), wall = (double)now / 1e9;
            HostLog("perf", "present: Present() %.3f ms + display wait %.3f ms per picture; process CPU %.2f cores "
                    "(CPU time / wall time since the last line)",
                    (double)(w->swapRunNs + w->swapPresenterNs) / 1e6 / w->pictures,
                    (double)w->displayNs / 1e6 / w->pictures,
                    gLogCpuWallSec > 0.0 && cpu >= 0.0 ? (cpu - gLogCpuSec) / (wall - gLogCpuWallSec) : -1.0);
            gLogCpuSec = cpu;
            gLogCpuWallSec = wall;
        }
        {
            static unsigned int sDirect, sWoken, sMissed;
            static unsigned long long sPumpNs, sDelayNs;
            unsigned int direct, woken, missed, n;
            unsigned long long pumpNs, delayNs;
            HostInputPumpStats(&direct, &woken, &missed, &pumpNs, &delayNs);
            n = direct - sDirect + woken - sWoken;
            HostLog("perf", "vblank input pumps: %u by main, %u woken (%u missed); %.3f ms a pump, the vblank "
                    "delayed %.3f ms a woken pump", direct - sDirect, woken - sWoken, missed - sMissed,
                    n ? (double)(pumpNs - sPumpNs) / 1e6 / n : 0.0,
                    woken > sWoken ? (double)(delayNs - sDelayNs) / 1e6 / (woken - sWoken) : 0.0);
            sDirect = direct, sWoken = woken, sMissed = missed, sPumpNs = pumpNs, sDelayNs = delayNs;
        }
        memset(gLogEventMs, 0, sizeof gLogEventMs);
        memset(gLogEventCount, 0, sizeof gLogEventCount);
    }
    ResetWindow(now);
}

/** The record of game frame @p frame, or the newest one before it (0 when none is kept). */
static sFrameRec* FindFrame(int frame)
{
    sFrameRec* best = 0;
    int i;
    for (i = 0; i < kFrames; i++) {
        sFrameRec* r = &gFrames[i];
        if (r->frame == frame && r->sampleNs)
            return r;
        if (r->sampleNs && r->frame < frame && (!best || r->frame > best->frame))
            best = r;
    }
    return best;
}

/** PlatPerfPresented's work (gWinLock held). */
static void Presented(int frame, unsigned long long swapNs)
{
    unsigned long long now = HostMonotonicNs();
    sFrameRec* r;
    Init();
    if (!gWin.startNs) {
        ResetWindow(now);
        return;
    }    gWin.pictures++;
    if (gTimes && gLastPictureNs)
        fprintf(gTimes, "%d %llu\n", frame, (now - gLastPictureNs) / 1000ull);
    gLastPictureNs = now;
    if (gInPresenter)
        gWin.swapPresenterNs += swapNs;
    else
        gWin.swapRunNs += swapNs;
    r = FindFrame(frame);
    if (r && now > r->sampleNs) {
        gWin.latencyMs += (double)(now - r->sampleNs) / 1e6;
        gWin.latencyCount++;
        if (r->eventNs && !r->shown && r->frame == frame) {
            r->shown = 1;
            gLogEventMs[r->script] += (double)(now - r->eventNs) / 1e6;
            gLogEventCount[r->script]++;
        }
    }
    if (now - gWin.startNs >= kWindowNs && gWin.pictures > 0)
        EndWindow(now);
}

void PlatPerfPresented(int frame, unsigned long long swapNs)
{
    pthread_mutex_lock(&gWinLock);
    Presented(frame, swapNs);
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfGpuTime(unsigned long long ns)
{
    pthread_mutex_lock(&gWinLock);
    gWin.gpuNs += ns;
    gWin.gpuCount++;
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfGameFrame(int frame)
{
    int read = PlatInputLinesRead(), l;
    sFrameRec* r = &gFrames[(unsigned int)frame % kFrames];
    Init();
    pthread_mutex_lock(&gWinLock);
    gWin.gameFrames++;
    memset(r, 0, sizeof *r);
    r->frame = frame;
    pthread_mutex_lock(&gLock);
    if (read > gLinesRead) {                // the lines this tick's updates consumed: the newest, and an event's
        for (l = read - 1; l >= gLinesRead && l >= read - kLines; l--) {
            const sLine* s = &gLines[(unsigned int)l % kLines];
            if (s->line != l)
                continue;
            if (l == read - 1)
                gLastSampleNs = s->sampleNs;
            if (s->eventNs && (!r->eventNs || s->eventNs < r->eventNs)) {
                r->eventNs = s->eventNs;
                r->script = s->script;
            }
        }
        gLinesRead = read;
    } else if (read >= 0 && read < gLinesRead) {
        gLinesRead = read;                  // (a new pad cache)
    }
    pthread_mutex_unlock(&gLock);
    r->sampleNs = gLastSampleNs;
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfDisplayWait(unsigned long long ns)
{
    pthread_mutex_lock(&gWinLock);
    gWin.displayNs += ns;
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfPresenterBegin(void)
{
    gInPresenter = 1;
    gPresenterStartNs = HostMonotonicNs();
}

void PlatPerfPresenterEnd(void)
{
    pthread_mutex_lock(&gWinLock);
    gWin.presenterNs += HostMonotonicNs() - gPresenterStartNs;
    gInPresenter = 0;
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfInputEvent(unsigned long long hostNs)
{
    pthread_mutex_lock(&gLock);
    if (!gPendingEventNs || hostNs < gPendingEventNs)
        gPendingEventNs = hostNs;
    pthread_mutex_unlock(&gLock);
}

void PlatPerfInputApplied(void)
{
    unsigned long long now = HostMonotonicNs();
    pthread_mutex_lock(&gLock);
    gPumpNs = now;
    if (gPendingEventNs && (!gAppliedEventNs || gPendingEventNs < gAppliedEventNs))
        gAppliedEventNs = gPendingEventNs;
    gPendingEventNs = 0;
    pthread_mutex_unlock(&gLock);
}

void PlatPerfPadSample(int line, int scriptChange)
{
    unsigned long long now = HostMonotonicNs();
    sLine* s;
    if (line < 0)
        return;
    pthread_mutex_lock(&gLock);
    if (gPumpNs > gPumpSampledNs && gPumpNs <= now) {
        // The modelled event wait: an input at time t reaches the live state at the next pump and the game at the
        // next pad sample after that pump. Every t in (the last pump before the previous sample, the last pump before
        // this one] is sampled now: integrate (now - t) over that span (uniformly distributed inputs).
        if (gPumpSampledNs) {
            double from = (double)gPumpSampledNs, to = (double)gPumpNs, at = (double)now;
            gModelAcc += (to - from) * (at - (from + to) / 2.0);
            gModelSpan += to - from;
        }
        gPumpSampledNs = gPumpNs;
    }
    s = &gLines[(unsigned int)line % kLines];
    s->line = line;
    s->sampleNs = now;
    s->eventNs = 0;
    s->script = 0;
    if (gAppliedEventNs && gAppliedEventNs <= now) {
        double wait = (double)(now - gAppliedEventNs) / 1e6;
        s->eventNs = gAppliedEventNs;
        gEventWaitMs = gEventWaitMs < 0.0 ? wait : gEventWaitMs + (wait - gEventWaitMs) / 16.0;
        gEventWaits++;
        gAppliedEventNs = 0;
    } else if (scriptChange) {
        s->eventNs = now;
        s->script = 1;
    }
    pthread_mutex_unlock(&gLock);
}

void PlatPerfOverlayCost(unsigned long long ns)
{
    pthread_mutex_lock(&gWinLock);
    gWin.overlayNs += ns;
    pthread_mutex_unlock(&gWinLock);
}

void PlatPerfSetPing(float ms)
{
    gPing = ms;
}

void PlatPerfSetNet(const sPlatPerfNet* net)
{
    pthread_mutex_lock(&gLock);
    if (net && net->on)
        gNet = *net;
    else
        memset(&gNet, 0, sizeof gNet);
    gNetSerial++;
    pthread_mutex_unlock(&gLock);
}

unsigned int PlatPerfNetView(sPlatPerfNet* out)
{
    unsigned int serial;
    pthread_mutex_lock(&gLock);
    *out = gNet;
    serial = gNetSerial;
    pthread_mutex_unlock(&gLock);
    return serial;
}

void PlatPerfSetNotice(const char* text)
{
    pthread_mutex_lock(&gLock);
    snprintf(gNotice, sizeof gNotice, "%s", text ? text : "");
    gNoticeSerial++;
    pthread_mutex_unlock(&gLock);
}

unsigned int PlatPerfNotice(char* out, int n)
{
    unsigned int serial;
    pthread_mutex_lock(&gLock);
    snprintf(out, (size_t)n, "%s", gNotice);
    serial = gNoticeSerial;
    pthread_mutex_unlock(&gLock);
    return serial;
}

void PlatPerfCommand(int argc, char** argv)
{
    sPlatPerfView v;
    Init();
    if (argc >= 2 && (!strcmp(argv[1], "on") || !strcmp(argv[1], "1")))
        gOverlay = 1;
    else if (argc >= 2 && (!strcmp(argv[1], "off") || !strcmp(argv[1], "0")))
        gOverlay = 0;
    else if (argc >= 2 && !strcmp(argv[1], "toggle"))
        gOverlay = !gOverlay;
    else if (argc >= 3 && !strcmp(argv[1], "items"))
        gItems = ParseItems(argv[2]);
    else if (argc >= 2) {
        PlatConsolePrint("usage: perf [on|off|toggle|items fps,frametime,cpu,tick,gpu,latency,tickrate,ping]");
        return;
    }
    PlatPerfView(&v);
    PlatConsolePrint("perf overlay %s; %.1f fps (%.2f ms), cpu %.2f ms, tick %.2f ms, gpu %.2f ms, latency %.1f ms",
                     gOverlay ? "on" : "off", v.fps, v.frameMs, v.cpuMs, v.tickMs, v.gpuMs, v.latencyMs);
}
