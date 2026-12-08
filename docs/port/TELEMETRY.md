<!-- Published copy of the working note port/TELEMETRY.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Performance telemetry: the overlay, its metrics, and the input pump before each vblank (round P1, 2026-12-04)

The user asked (2026-12-04) for telemetry at the top left of the screen, as modern shooters show it:
FPS, CPU time, GPU time, input latency, clean and consistent with the game's UI, a toggle, something to leave on.
Host only (host/plat/perf, host/gfx/perfoverlay, host/gfx/screenpanel). The PS2 build is untouched.

## Using it

- `perf_overlay = 1` in settings.ini (`SSX3_PERF_OVERLAY=1`), or the console's `perf on` / `perf off` / `perf toggle`.
  `perf` alone prints the current values; `perf items fps,cpu,gpu` changes the boxes for the session.
- `perf_overlay_items` (default `fps,frametime,cpu,tick,gpu,latency` since round R2, below): any of `fps`, `frametime`,
  `cpu`, `tick`, `gpu`, `latency`, `tickrate`, `ping`, always drawn in that order. `tick` shows only when `fps` is not
  native (it equals CPU TIME there). `ping` is reserved for the online mode (`PlatPerfSetPing`): hidden until something
  sets it.
- `SSX3_PERF_LOG=N`: every N seconds one `[perf]` line with every value and its parts (below), one line about the
  presentation (round R2: Present()'s time and the wait for the display per picture, and the process's CPU use in
  cores, CPU time over wall time since the last line), and one line about the vblank input pumps.
- In the game: Options > Graphics Options > Interface > "Performance overlay" (round O1, OPTIONS.md; until then
  Game Options' entry "7", end of this file), with the overlay's items below it. It switches at once and writes
  `perf_overlay` to settings.ini.

## The look

One row at the window's very top-left corner: a box per metric, 24 px high at 1080 (the window height x 9 / 400,
at least 12), pixel-snapped, separated by 3 px gaps. Each box is navy black at 70% with a 2 px edge on its left in
the UI's blue; the caps label in an icy blue and the value in white. A millisecond value has one decimal under 10
(`4.2 MS`) and none above (`25 MS`). The values sit right-aligned in fixed digit cells (4 for ms and FPS), so the boxes
never change width. Values tint amber or coral past a threshold: FPS under 57 / 30, CPU / TICK / GPU over 12 /
16.7 ms, latency over 33 / 50 ms. The values change twice a second (0.5 s windows).

Round N3G: online, the network boxes (docs/online/SESSION.md §14.4) follow on the same row; a box that would cross
the window's right edge starts a second row under the first (the box gap); a row only a little too long first gives
up to a third of each box's inner margin. With the default items one row fits at 16:9 and 21:9 at the native frame
rate, and wraps at 4:3 and, with TICK (uncapped), at 16:9 (SESSION.md §16.4 has the measurements). Each layout
change is logged: `[perf] overlay: N boxes on L lines, W of X px (one line: T px; margins M px)`.

Font: Bahnschrift SemiBold, the condensed DIN-like face Windows 10 and 11 ship, drawn through GDI with grayscale
anti-aliasing at 15 px for a 24 px box. If it is missing: Segoe UI Semibold, then Arial Bold. gdi32 is loaded at run
time, because the link has no gdi32 import library. The Linux host (software back end, dumps only) uses the console's
8 x 8 font. **The game's own fonts were not used.** The UI fonts are `cFont` glyph atlases (src/render/lightman.cpp,
include/ui/font.h: `tGlyph` u, v, width, height, advance), 4-bit textures sized for 448-line TV output, loaded from
the UI data (`cUIFontInterface::loadFonts`). Drawing one crisply at a 15 px cap height needs the atlas's pixels on the
CPU (the host has them only while it uploads the texture) and a downscale that would blur 1-px strokes. A later step
could capture the HUD font's atlas at upload (`cFont::downloadTexture`) and draw the labels from it, at 2x or larger.

Placement: checked clear of the race HUD's place indicator (its top is about 44 px down at 1080) and of the FE's title
text at 4:3, 16:9, 21:9 and 32:9. At 16:9 the row touches the top of the main menu's orange "3" swoosh, which is
decoration, not a title bar. Drawn before the developer console, which covers it when open.

## The metrics (definitions)

All are means over the 0.5 s window, measured, never estimated from settings.

| Box | Definition | Where |
|---|---|---|
| FPS | Pictures presented per second: swap chain Presents (D3D11), frame ends (software). | `cGfxD3D11Backend::present` |
| FRAME TIME | The window's wall time / its pictures. | |
| CPU TIME | The main thread's (EE thread 1) busy time per picture: the time it runs (holds the baton), plus the pacer's pictures it draws while it waits, minus the time inside the swap chain's Present (the display's wait with vsync, or a full queue when the GPU is behind). The pacer's wait for the display before a picture (vsync with fps not native, round R2) is not in it either. At `fps = native` it is the game's update and render submit per tick. 1000 / CPU TIME is the rate a CPU-bound game would reach. | plat/eekernel `HostMainWaitNs` (Reschedule notes when main stops and starts running), the pacer's `Present` |
| TICK TIME | Main's running time (minus Present) per game frame (`cPCGraphicsMan::DrawFrame`): the game's update(s) and render submit of one tick. Shown only when paced. | `PlatPerfGameFrame` |
| GPU TIME | D3D11 timestamps around a picture: before its first command (`BeginFrame`) and after its last (the overlay and console included, before Present), with a disjoint query. An 8-slot ring is read back with `GetData(DONOTFLUSH)` a few pictures later, so it never stalls; a picture whose slot is still in flight is not timed. GPU idle time between the two stamps counts (the usual timestamp-pair caveat). Hidden on the software back end. | perfoverlay.cpp `GfxPerfGpuBegin` / `End` |
| INPUT LATENCY | Per picture, *present time - the pad sample time of the newest pad line its tick consumed*, plus the mean wait of an input for that sample. The wait is modelled from the real pump and sample times: an input reaches plat/input's state at the next window pump, then the game at the next pad sample after that pump. Integrating `sample - t` over uniformly distributed input times t gives the wait. It needs no input to measure, and it is the honest number for polled gamepads, whose SDL events are stamped at the pump. On Linux (no pumps) the wait is half a tick. The display's scan-out and compositor are not included. | plat/input `PlatInputSample` (the sample, timer thread), `PlatInputLinesRead` (plat/cheats.cpp: cached lines - unread, the game's `cPadCache`), DrawFrame (lines per frame), present |
| TICK RATE | Game frames per second (DrawFrame). | |
| PING | Reserved. | `PlatPerfSetPing` |

The pad line a picture shows: the timer thread samples player 1 once per vblank (`cPadCache::cacheInput` ->
`PlatInputSample`; line = `PlatInputFrame`). At each DrawFrame the lines the game has taken from its cache
(`cached - unread`) say which samples this tick's updates consumed. The newest one's sample time is kept with the frame
number, and every picture of that frame measures from it. With the pacer, a picture shows the newer tick B with the 3D
interpolated from A, so its 3D lags B by up to a tick (FRAMERATE.md); the definition counts B.

`SSX3_PERF_LOG` also measures what the model predicts, from SDL events' own timestamps (keys, gamepad buttons, stick
motion past 25%): the wait from the event to the pad sample that carried it, and event to the first picture of the
tick that consumed it. For `SSX3_PAD_SCRIPT` changes it logs sample to first picture.

## The input pump before each vblank (P1_02)

**The finding.** At `fps = native` the window's events were pumped once per tick, at the end of the frame
(`cGfxD3D11Backend::EndFrame`), right after Present. The tick's pad sample had happened just before that, at the
vblank that started the tick. So an input waited on average half a tick for the pump, then almost a whole tick for the
next sample: modelled 20-24 ms, about 1.4 ticks. Uncapped pumped at every picture (about 6 ms apart): 12 ms.

**The fix.** plat/eekernel's `Deliver` calls `PumpBeforeVblank` before a vblank's handlers (which wake the timer thread
that samples the pads). It runs the window's event pump: `PumpEvents`, the second half of `PlatWindowPump` (events,
Alt+Enter, the console's keys, plat/input's update), without its test counters, so `SSX3_WINDOW_RESIZE`'s pump numbers
are unchanged. SDL events belong to the window's thread, so:
- main delivering the vblank itself (it was the idle thread, or it called the kernel) pumps there, the kernel lock
  released;
- another thread delivering it while main waits in `Reschedule` sets `gPumpWanted` and signals main's condition. Main
  pumps (lock released), counts it and broadcasts; the vblank waits for that, at most 1.5 ms;
- main running the game (state RUN) is not asked: its frame end pumps anyway;
- round R2: main in the pacer's present (with vsync, a picture whose refresh has come may run past the vblank,
  FRAMERATE.md §8): the vblank first waits for it to come back (the same 1.5 ms at most), then asks for the pump as
  above. Before R2 it was not asked, and a picture under way at the vblank pumped only after the pad sample.

`SSX3_VBLANK_PUMP=0` turns it off (for comparisons).

## Results

The same race (s10's route: the real FE, a race, the pause at 5000), 1920 x 1080, D3D11, Windows, `SSX3_PERF_LOG`;
means over the race. Before: SSX3_VBLANK_PUMP=0 builds' behaviour (runs t_nat, t_unc); after: P1_02 (a_nat, a_unc).

| fps | | FPS | CPU TIME | GPU TIME | INPUT LATENCY | = sample to present | + modelled wait |
|---|---|---|---|---|---|---|---|
| native | before | 59.6 | 5.08 ms | 0.70 ms | 25.2 ms | 5.0 | 20.3 |
| native | after | 59.5 | 4.84 ms | 0.69 ms | **13.2 ms** | 4.7 | 8.5 |
| uncapped | before | 164.4 | 1.91 ms | 0.67 ms | 21.8 ms | 9.3 | 12.5 |
| uncapped | after | 157.7 | 1.99 ms | 0.68 ms | **17.2 ms** | 8.6 | 8.6 |

The wait is now about half a tick (8.3 ms) in both modes, as it should be: an input waits for the next sample, not
for the next present. Uncapped is still above native because a picture shows the newest tick with its 3D interpolated
from the one before (sample to present 8.6 ms against 4.7). Uncapped's FPS was 164 before and 158 after, one run each;
the pump itself costs far less than that difference (below), so it is run-to-run spread until a longer A/B says
otherwise.

The pumps (per 2 s log period): native 5 by main itself and 113 by waking it, 0 missed over the race; 0.049 ms a
pump, and a woken pump delays its vblank by 0.069 ms (the timer thread waits for it). Uncapped: 1 and 116, 0 missed,
0.026 ms a pump, 0.048 ms delay. That is under 0.4% of a core, and the delay is under 0.5% of a tick.

The SDL event-to-present times in the log (16.1-16.8 ms over 12 events, before and after) come from SDLTEST's
injected keys, which are pushed inside the frame-end pump (PlatWindowPump's test hook), so they never wait for a later
pump and do not show the fix. Real input arrives at random times: that is what the model integrates.

**Scripted routes are unaffected.** F1's real-FE route with SSX3_SYNC_LOG=1 (pad_realfe.txt, 80 s, scratch
f1/cmp_sync.py): pump off at native, against pump on at native and uncapped, gives 26 / 26 sync lines with the same FE
state changes on the same pad lines. The only row that differs is at pad line 2904 (2905 or 2906 with the pump), with
no FE state on top (the race loading), and the pump-off run itself differs from F1's reference run (fe6n) by 8 such
rows of 1 line. SSX3_PAD_SCRIPT feeds plat/input's state from the sample itself, so a pump cannot move it.

## Cost

The overlay's CPU time, measured inside `GfxPerfOverlayDrawD3D11` (the redraw twice a second included): 0.006 ms per
picture uncapped and 0.012 ms at native, both at 1920 x 1080. GPU TIME in the same race, with the overlay on and off:
0.67 and 0.68 ms (t_unc against t_unc_off), no difference to measure. The budget was 0.2 ms. The measuring itself
costs a few clock reads per picture and per kernel switch of main, and the GPU queries run only while the overlay or
`SSX3_PERF_LOG` is on.

## The in-game Options entry (P1_03, P1_04)

**Moved (round O1).** The overlay's row is now in Graphics Options' Interface tab (OPTIONS.md, "Implemented"), and
Game Options' entry "7" is "Intro movies: On / Off" with its own help line (the open item below is done). The
mechanism described here (the two options_game_* hooks) is unchanged.

**Where.** Game Options (`cFEStateOptionsGame`, src/fe/festateoptions.cpp, the screen "19game_opt" from the UI
data). Its rows on NTSC: Speed units, Widescreen, Screen position (entry "6", `cFEPopupScreenPos`: the TV's overscan
offsets) and Video calibration (entry "7", `cFEPopupVideoCalibration`). The screens are data from the disc, so nothing
can be added without shipping data; on the PC, entry "7" becomes the overlay's toggle. It reads "Performance overlay:
On" or "...: Off" in the menu's sentence case (entry "7" is a `cUIText`, type 0x17, set with `setAsciiString`).
Selecting it (X) switches the overlay at once (`PlatPerfSetOverlay`), writes `perf_overlay` (`PlatSettingSet`:
in place, atomic; SETTINGS.md) and relabels; the calibration popup is not opened. The PS2 path is unchanged.

**How.** Two hooks, X1's mechanism (include/pc_hook.h, pc/hooks.tsv, pc/README.md):
- `PC_HOOK(options_game_screen, this);` at the end of `cFEStateOptionsGame::onCreateScreen`: pc/options.cpp finds
  entry "7" on the screen (`cUIScreen::getObjectByHashName(GetHashValue32("7"))`), then the first `cUIText` at or
  under it, and sets the label.
- `if (PC_HOOK_HANDLED(options_game_select, this, widget)) break;` first in `onWidgetEvent`'s `kONNEXT`. The new
  expression form is the literal 0 on the PS2 (arguments never evaluated, the branch folds away) and
  `PcHook_<name>(args) != 0` on the host; the hook is declared with `PC_HOOK_DECL_INT` and returns 1 for entry "7".
- Proofs: festateoptions.cpp's ee-gcc object is identical with and without both sites (scratch race/hcmp1.sh, roots
  from `git archive 95de771e`), and a probe unit using both forms is identical in C and C++.
  tools/port/override_check.py now also reads `PC_HOOK_DECL_INT` and `PC_HOOK_HANDLED` (0 findings; the old checker
  reports `options_game_select` as never used).

**Evidence** (16:9, 1280 x 720, scratch p1/ev): the entry reads Off with no overlay (frame 1640); X at pad line 1700
shows the overlay and "On" by frame 1761; X again at 1850 hides it (1910), X at 2000 shows it (2061). Each press
logged `[settings] perf_overlay = 1 / 0 / 1 (written ...)`, and the file differs from a fresh defaults file only in
that line. A restart with the same save folder shows the overlay from the title on, and the entry reads On.

**Open.** The help line under the menu still reads "Calibrate your TV." when entry "7" is focused: it is the item's
help string in the UI data, shown by the UI engine. Replacing it needs the help text's source located (the focus
handler or the locale table); not done. Entry "6" (Screen position) could later carry another PC setting (fps).

## Round R2: FRAME TIME by default (2026-12-04)

A play-test question (the frame rate capped at about 180 fps, the CPU / GPU times 0.6-1.1 ms) showed what the row was
missing: CPU TIME and GPU TIME are work, and nothing said where the rest of a picture's time went. The pictures were
waiting (FRAMERATE.md §8: millisecond sleeps, the pacer's schedule, the deadlines). FRAME TIME is now in the default
row, between FPS and CPU TIME: when it is well above both CPU and GPU, the pictures wait for something (the display's
refresh with vsync, the fps cap, the game's tick at `fps = native`), and FRAMERATE.md §8.3 says which. A settings file
written before R2 has round P1's default list, which reads as the new one (plat/perf.c); any other list is kept as
written. `SSX3_PERF_LOG`'s new `present:` line splits the waiting: Present()'s own time and the pacer's wait for the
display per picture, and the process's CPU use in cores.

## Input latency: decision (user, 2026-12-04)

The overlay reads about 17 ms at high fps. Its parts: the game samples the pad once per 60 Hz tick (an input waits
8.3 ms on average; the floor while the logic stays at 60 Hz), the tick (about 1.4 ms), drawing and presenting (about
1 ms at vsync 0), and the pacer's interpolation (the newest tick is fully shown only by the end of the next one).
The overlay's mean over every picture also leans high at very high fps (most pictures come late in a tick); input to
the first responding picture is about 11 ms at vsync 0. Options offered: an honest press-to-first-response number,
and an opt-in extrapolating ("low latency") pacing mode. The user declined both
(under 20 ms of latency already feels right, and the game's feel must not change). Don't propose them again unless the user asks.

## The version label (round VS, 2026-12-07)

The user asked (2026-12-07) for the build's version on screen at all times, as many online games show theirs,
tagged alpha, so a tester's screenshot or clip shows which build they run. The scheme (the fork's tools/pc/VERSION,
the build ids, releases) is in online/ALPHA.md (private notes) section 5 and the fork's tools/pc/README.md "Versions".
- **Where:** host/gfx/versionlabel.{h,cpp}, presentation only (it reads the font, never game state). The text is
  host/plat/hostlog.h HostBuildLabel: "ALPHA 0.2.0 (579dd0a6)" for a release, "ALPHA 0.2.0 dev (2fd4882f+local)" for
  any other build (HostBuildLabelOf turns a build id into it; other ids, such as alpha 1's a1-579dd0a6-713e6c8d, are
  shown as they are).
- **The font:** the game's front-end font (FEFONT.SFN, SSXApp->Fonts' entry 0, as pc/ui's text uses it). Its atlas
  is kept as the renderer decodes it at upload (cPCGraphicsMan::uploadTexture -> GfxVersionLabelNoteTexture, the
  textures named "font:"; the game's texels are gone by the next frame), and the first DrawFrame with the font loaded
  composes the line once into a coverage mask at the font's size (29 px a line). The boot's first ~0.5 s (the load
  icon, before the font) have no label; everything after, movies included, does.
- **Layout:** anchored to the picture's bottom-right corner like the race HUD's right-hand groups (S10 / U1: never
  stretched), in units of a 1080-high canvas: a 20-unit line, 12 units in from the right edge, the baseline 9 units
  up, at least 12 px. Below everything in that corner at 4:3, 16:9 and 21:9: the race HUD's boost meter and "S",
  the loading screen's "Press X to skip", the menus' button legends and pc/ui's prompt bar all end at least ~40
  units higher (checked in frame dumps of the title, menus, loading, race, results and the hub's sign-in).
- **Look:** white at 70% over a #000e1e shadow at 55%, offset 1.5 units down-right; the font's characters a pixel
  apart (two more round '+'), scaled from the mask with 4 x 4 bilinear supersampling (rebuilt only when the size
  changes). Drawn last: after the picture, pc/ui, the performance overlay and the console.
- **Back ends:** D3D11 draws it in present() on the back buffer through a cGfxScreenPanel at a pixel position (the
  panel's shader now samples by uv, so it can sit anywhere). The software back end (640 x 448 frames) blends it into
  its frame only for dumps that ask for it.
- **Frame dumps and gates:** `SSX3_VERSION_LABEL` unset: on screen, never in dumps (D3D11 draws it after its window
  dump), so dumps compare across builds; `=1`: in the dumps too (for checking it by eye); `=0`: off (tests only).
  No setting hides it.
- **Elsewhere:** the log's first line (`[build] ALPHA 0.2.0 dev (...), build id ...`: HostLogBuild, before any
  other line on both hosts), crash reports (host/plat/wincrash.c), the performance overlay's last box (BUILD), the
  input record's header (the commit), the hub's admin status / accounts, and Update needed ("You have X; the server
  needs Y": pc/hub PcHubUpdateText from the 426's `need`).
