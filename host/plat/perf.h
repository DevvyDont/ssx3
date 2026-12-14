// Host platform layer: plat/perf, the performance telemetry (round P1; docs/port/TELEMETRY.md). Never compiled by the
// PS2 build.
//
// The measurements behind the performance overlay (gfx/perfoverlay) and SSX3_PERF_LOG: pictures per second, the main
// thread's work per picture and per game frame, the GPU's time per picture, and the input latency. The back ends, the
// pacer, the kernel and the input module report events here; every 0.5 s the window's values are published as one
// sPlatPerfView. Each hook is a few clock reads and adds; it runs whether the overlay shows or not.
//
// Definitions (TELEMETRY.md has the details):
//   FPS         pictures presented per second (swap chain Presents; the software back end: its frame ends).
//   FRAME TIME  the window's wall time / its pictures.
//   CPU TIME    the main thread's (EE thread 1) busy time / pictures: its running time (not waiting for the tick, a
//               load, another thread) plus the pacer's pictures drawn in its waits, minus the time inside the swap
//               chain's Present (the display or a full queue). At fps = native, one picture per tick: the game's
//               update and render submit.
//   TICK TIME   the main thread's running time (minus Present) per game frame (cPCGraphicsMan::DrawFrame): the
//               game's update(s) and render submit of a tick. Equal to CPU TIME at fps = native.
//   GPU TIME    D3D11 timestamps from a picture's first command (BeginFrame) to its last before Present, read back a
//               few pictures later; < 0 when there is none (the software back end).
//   LATENCY     per picture: present - the pad sample time of the newest pad line its tick consumed, plus the mean
//               wait of an input for that sample, modelled from the window's pumps and samples: an input waits for
//               the next pump (plat/window's events into plat/input's state), then for the next pad sample (half a
//               tick when there are no pumps: Linux). SSX3_PERF_LOG also logs measured waits and event-to-present
//               times of SDL events (their timestamps) and of SSX3_PAD_SCRIPT's changes.
#ifndef HOST_PLAT_PERF_H
#define HOST_PLAT_PERF_H
#ifdef __cplusplus
extern "C" {
#endif

/** The overlay's boxes (perf_overlay_items), in the order they are drawn. */
enum {
    kPlatPerfFps = 1 << 0,
    kPlatPerfFrameTime = 1 << 1,
    kPlatPerfCpu = 1 << 2,
    kPlatPerfTick = 1 << 3,         ///< shown only when fps is not native (else it equals CPU TIME)
    kPlatPerfGpu = 1 << 4,
    kPlatPerfLatency = 1 << 5,
    kPlatPerfTickRate = 1 << 6,
    // round N3E: the network boxes, a second row shown only in an online race (PlatPerfSetNet)
    kPlatPerfPing = 1 << 7,         ///< the round trip to the server
    kPlatPerfJitter = 1 << 8,       ///< the round trip's variation
    kPlatPerfLoss = 1 << 9,         ///< packets lost, in / out
    kPlatPerfLead = 1 << 10,        ///< how early the inputs reach the server
    kPlatPerfRollback = 1 << 11,    ///< ticks re-simulated per second, the deepest rollback
    kPlatPerfServerTick = 1 << 12,  ///< the server's tick (estimated) and this machine's lead over it
    kPlatPerfNetState = 1 << 13,    ///< the session's state: PLAYER, CATCH-UP, WATCH, HOLD
    kPlatPerfNetItems = 0x7F << 7   ///< all of them
};

/** Round N3E: an online race's network telemetry (pc/net publishes it twice a second; negative: not measured). */
typedef struct sPlatPerfNet {
    int on;                         ///< 1 in an online race: the network row shows (0: hidden)
    float pingMs;                   ///< the round trip, the mean of the recent clock samples
    float jitterMs;                 ///< the mean change between successive round trips
    float lossInPct, lossOutPct;    ///< datagrams lost from / to the server over the window
    float leadMs;                   ///< the inputs' mean earliness at the server (the input lead)
    float resimPerS;                ///< ticks re-simulated per second (rollbacks' frames)
    int rollbackMax;                ///< the deepest rollback in the window, in ticks
    int coalesce;                   ///< round NC: the rollbacks' coalescing level (at most one every N ticks; 0: off)
    int serverTick;                 ///< the server's tick, estimated now
    int ahead;                      ///< this machine's tick minus the server's
    char state[16];                 ///< "PLAYER", "CATCH-UP", "WATCH", "HOLD"
} sPlatPerfNet;

/** One window's values (negative: not measured, the box shows "--" or is hidden). */
typedef struct sPlatPerfView {
    unsigned int serial;            ///< changes with each published window (0: none yet)
    float fps;                      ///< pictures per second
    float frameMs;                  ///< mean time between pictures
    float cpuMs;                    ///< main thread busy time per picture
    float tickMs;                   ///< main thread running time per game frame
    float gpuMs;                    ///< GPU time per picture; < 0 none
    float latencyMs;                ///< input latency estimate; < 0 none yet
    float tickHz;                   ///< game frames per second
    float pingMs;                   ///< < 0: hidden
    float refreshHz;                ///< the display's refresh (0: unknown): the FPS box's threshold
    int paced;                      ///< fps is not native (pictures between ticks)
} sPlatPerfView;

/** 1 when the overlay shows (settings perf_overlay, the console's `perf`). */
int PlatPerfOverlayOn(void);
/** Shows (1) or hides (0) the overlay. */
void PlatPerfSetOverlay(int on);
/** The boxes shown (kPlatPerf* bits; perf_overlay_items). */
unsigned int PlatPerfItems(void);
/** 1 when GPU timing is wanted (the overlay or SSX3_PERF_LOG): the D3D11 back end's queries run only then. */
int PlatPerfWantGpu(void);
/** Copies the latest window into @p view. @return its serial (0: no window yet) */
unsigned int PlatPerfView(sPlatPerfView* view);

/** A picture was presented: @p frame is the game frame it shows (sGfxDrawList::mFrame); @p swapNs the time spent
 *  inside the swap chain's Present. Main thread. Ends the 0.5 s window when it is due. */
void PlatPerfPresented(int frame, unsigned long long swapNs);
/** A picture's GPU time (D3D11 timestamps), reported when its queries resolve. */
void PlatPerfGpuTime(unsigned long long ns);
/** The game handed the back end its frame @p frame (cPCGraphicsMan::DrawFrame): one game frame. Main thread. */
void PlatPerfGameFrame(int frame);
/** Round R2: the pacer waited @p ns for the display to take a picture (vsync with a waitable swap chain). */
void PlatPerfDisplayWait(unsigned long long ns);
/** The pacer draws a picture in main's wait (cGfxPaceBackend::Present): its time counts as main's work. */
void PlatPerfPresenterBegin(void);
/** End of PlatPerfPresenterBegin's picture. */
void PlatPerfPresenterEnd(void);
/** An SDL input event (key, gamepad button or axis) stamped @p hostNs (HostMonotonicNs time). Main thread. */
void PlatPerfInputEvent(unsigned long long hostNs);
/** The input events so far are in the players' live state (plat/input's update after the window's pump). */
void PlatPerfInputApplied(void);
/** The game sampled player 1's pad: pad line @p line (0-based, PlatInputFrame); @p scriptChange: SSX3_PAD_SCRIPT's
 *  inputs changed at this line (a test input: its event time is the sample). Timer thread. */
void PlatPerfPadSample(int line, int scriptChange);
/** What the overlay took to draw one picture (CPU). */
void PlatPerfOverlayCost(unsigned long long ns);
/** The PING box's value in ms; < 0 hides it (round N3E: PlatPerfSetNet sets it with the other network values). */
void PlatPerfSetPing(float ms);
/** Round N3E: the network row's values (null, or on = 0: an offline game, the row hidden). Any thread. */
void PlatPerfSetNet(const sPlatPerfNet* net);
/** Round N3E: copies the network values into @p out. @return their serial (changes with each PlatPerfSetNet) */
unsigned int PlatPerfNetView(sPlatPerfNet* out);
/** A short notice shown first in the overlay's row, also while the overlay is off (the online session's "connection
 *  lost", round N1F); null or "" removes it. Any thread. */
void PlatPerfSetNotice(const char* text);
/** Copies the notice into @p out (@p n bytes; "" when none). @return its serial (changes with every new notice) */
unsigned int PlatPerfNotice(char* out, int n);
/** The console's `perf` command. */
void PlatPerfCommand(int argc, char** argv);

#ifdef __cplusplus
}
#endif
#endif /* HOST_PLAT_PERF_H */
