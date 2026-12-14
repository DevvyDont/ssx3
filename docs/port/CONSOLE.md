<!-- Published copy of the working note port/CONSOLE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# The developer console (round C1)

Round C1 (2026-12-03). The user asked for a dev console on the grave key, for quick cheats and edits: a command that
gives the rider max stats, and one that turns on the "spectral" cheat without its tedious button code.

## Using it

- **Open / close:** the grave key (the key left of 1; SDL scancode GRAVE, so any keyboard layout). Escape also closes
  it. The setting `console = 0` (settings.ini, `[game]`; or `SSX3_CONSOLE=0`) disables the key.
- **While it is open:** typed text goes to the prompt line, and the game's keyboard pad gets no keys. Keys held when it
  opens are released. Gamepads still drive the game, and the game keeps running underneath (it does not pause).
- **Editing:**
  - Left / Right, Home / End, Backspace / Delete;
  - Up / Down: the last 32 lines;
  - Tab: completes a command name (several matches: their common start, and the list);
  - PageUp / PageDown: scroll back (the prompt line shows `[-N]`);
  - Ctrl+L clears the scrollback, Ctrl+U deletes the line before the cursor;
  - Enter runs the line.
- **Output:** every command line (`] line`) and every reply also goes to the log as `[console] ...` (stderr, ssx3.log).

## Commands

| command | what |
|---|---|
| `help [cmd]` | the command list, or one command's usage |
| `clear` | clears the scrollback |
| `echo text...` | prints its arguments |
| `perf [on\|off\|toggle\|items LIST]` | the performance overlay (TELEMETRY.md): shows / hides it for the session, or sets its boxes (`items fps,cpu,gpu,latency`); no argument: the current values |
| `set KEY VALUE` | round O2: a setting: a Graphics Options row (plat/gfxsettings.h: `resolution`, `refresh`, `perf_fps` ...) or any settings.ini key; applied at once and written to settings.ini (SETTINGS.md "Live changes") |
| `get KEY` | round O2: a setting's value in effect; for a row, also its choices (`value=label`, `*` the current one) |
| `display begin\|keep\|revert` | round O2: the menu's "Keep these settings?": after `begin`, display rows apply but are not written until `keep`; `revert` restores them |
| `rider` | the race rider (player 1): slot, position, speed, motion and control state, uber level, boost bar and mode, the cheat code's state, and the race's view of its stats (the per-slot attributes and the speed / trick / spin factors) |
| `stats [level]` | player 1's character's seven attributes (the FE scale, 1.0-11.0); with a level 1-11, sets all seven to it |
| `maxstats [all]` | every attribute 11.0 for player 1's character; `all`: every character of profile 0 |
| `spectral [on\|off]` | in a race: enters the cheat code that gives the glowing "spectral" rider with unlimited boost; `off` leaves it |
| `bolt CHAR [ID [on\|off]]` | round AR1: character CHAR's (moby .. viggo, or 0-9) bolt-ons that carry an effect in player 1's profile (Flaming Head 233, Flaming Hands 234, Hand Flares 235, Flaming Board 236, Smoking Board 237, and some characters' own, e.g. Zoe's Mega Booster 180), with their flags (2 bought, 0x10 shown, 4 its stored copy); with ID: bought and shown, or `off` hidden, as the equip screen leaves them (`cBECharProfileDB::setBoltBought` / `setBoltVisible`, then `storeVisibleFlags`). The front end's riders rebuild their effects at once; a race's riders take the profile's bolts when they load. For checking the effects without a save that owns them (`SSX3_CONSOLE_SCRIPT=1600:bolt kaori 235 on`) |
| `freecam [on\|off\|freeze [0\|1]\|hud 0\|1\|speed M\|sens S\|invert 0\|1\|fov DEG\|show]` | round FCAM: a free-flying camera, offline, on any course (SSX 3's own and imported); no argument toggles it. The section "The free camera" below |
| `sun [show\|none\|on\|yaw D\|pitch D\|dir Y P\|here\|colour R G B\|intensity X\|lens X\|radius X\|type N\|reset\|line\|look [Y P [FOV]]\|look off]` | round SUN: the sun record (tracks/SUN.md 4): `show` on any course; on an imported course sets its sun live (`here`: the view's direction; `line`: the JSON and the table's row); `look` turns the view towards the sun |

### maxstats: where the stats live

- **Two tables, seven bytes per character (tBEStatDB):** speed, accel, trick, edging, spin, toughness, stability.
  - `cBELibrary_profileLib[human][character].statDB`: the profile, which the save holds. The lodge's
    `cBEEconInterface::buyAttribute` adds its points here, up to `kAttribPointsMax` (55).
  - `cBEStatInterface_currentStat[human][character]`: the working copy. It is read by `getHuman*` (the FE's Select
    Character) and by the per-slot `get*` (`getSpeed(slot)` ...). `discard()` reloads it from the profiles, and
    `submit()` writes it back.
- **The FE shows points x 0.2,** so 55 shows as 11.0.
- **The race reads the working table on every use:** `cBEStatInterface::getSpeedAttrib(slot, mStatsIndex)` and the
  other `get*Attrib`. The value is the level (points / 5) over the character's maximum, from `cBELibrary_statDefault`.
  So a change takes effect in a running race at once; nothing needs a reload.
- **What `maxstats` does:** it writes 55 to all seven bytes of the profile's statDB, as buyAttribute would, and sets the
  working table through `setHuman*` (that one row only).
  - Player 1's character is `cBELibrary_playerDB[0].cCharacterID`, and the human profile is 0.
  - It changes the saved profile, so the change persists if the game saves afterwards. Its reply says so.
  - A race slot with `mStatsIndex > 0` would use that fixed level instead; `rider` says when it does. The player's
    was 0 in the test race.

### spectral: what the cheat is

- **The code.** `cCheatFX` is the last part of every `cRiderHandler`. The rider's controls send each boost press
  (`cRider::setupBoostWarp`), jump press (`checkForPrewind`) and handplant (`checkHandplantCollisions`) to
  `cCheatFX::setCheatInput`. `cCheatFX::updateState` then runs once per AI tick (from `cCheatFX::update` in
  `cAI`'s update) and works on `tCheatState`:
  - It counts boosts between jumps against `cCheatFX_m_cheatStateEnterCounts`: 5, 1, 0, 4, 1, 0, 3, 1, 0. That is 9
    steps, 15 boosts and 9 jumps.
  - Each press counts once: the held bit 0 of `m_misc` must clear, on a tick with no input, before the next press
    counts.
  - A wrong count fails the code (state -1). A handplant starts it over.
- **When it is on** (`kCheat_On`), `cCheatFX::update` holds the rider in this state every tick:
  - `mUberLevel = eUS_UltraUber` (11), `BoostPowerBar = 1`, boost mode 0 (unlimited);
  - the uber, power-up trick and power-up boost timers at 60;
  - the speed pulled toward `mBoostMaxSpeed`.
  - Level 11 is what makes `cRider::renderBody` draw the rider and the board additive (the glow), and
    `cSpeedBoostFX::update` use the ultra trail (texture 61; the uber ribbons are 57-60).
  - The cheat is not available online: `update` forces it off in a network game.
  - **Naming.** The user's fourth uber state is the tier after the three uber levels (the ultra trail is the fourth
    ribbon after the base one). It is not `eUS_UberThree` (4), which is an ordinary uber level.
- **Off.** A jump and a handplant together set `cCheatFX_m_resetStates = 8`. Each rider's next update then runs
  `resetStates`, and `update` drops the level to 0 and the boost mode back to 1.
- **What `spectral` does.** It enters that same code through the game's own input path:
  1. `cCheatFX::resetStates()`, to start the code clean whatever the player pressed before.
  2. Then, one per update, the presses through `setCheatInput`. Each one waits until `updateState` has taken the
     last one (`getInput() == 0`) and cleared the held bit.
  3. Once the last press is in, it checks `m_state == kCheat_On` and replies with the uber state.

  Details:
  - If the player's own boost or jump presses break the code, it starts over, up to 3 times.
  - It gives up after 1,200 frames without finishing (for example, when the game is paused).
  - `spectral off` sends a jump and a handplant together.
  - It takes about 49 frames, under a second.

## How it fits together

| piece | file | thread |
|---|---|---|
| core: the scrollback, the input line, history, completion, the command queue, the script, the generic commands | host/plat/console.c, console.h | window (keys), game (commands) |
| the game commands (rider, stats, maxstats, spectral, warp), their per-frame work and their rider changes by AI tick (PlatCheatsTick, from tick_input) | host/plat/cheats.cpp | game |
| the drawing: the panel, an 8 x 8 font (font8x8_basic, public domain) scaled to the target | host/gfx/console.cpp, console.h | game (present) |

The hooks are one call each:

- `plat/window.c` PlatWindowPump: `PlatConsolePump(gWindow)` before the event loop, and
  `PlatConsoleSdlEvent(&e, gWindow)` before the input's own handler. That handler takes the toggle, and every key and
  text event while the console is open.
- `plat/input.c`: `PlatInputReleaseKeys()`, which clears the keyboard pad's held keys when the console opens.
- `gfx/nullgraphicsman.cpp`, at the end of `cNullGraphicsMan::DrawFrame`: `PlatConsoleFrame()`. That point is the
  frame boundary on the game thread, after the present and before the next update, on both hosts. It runs the queued
  lines, then the due script entries, then `PlatCheatsFrame`. Game state is touched only here.
- `gfx/d3d11backend.cpp` present(): `GfxConsoleDrawD3D11(...)`, after the picture is in the back buffer and before
  the window dump and the Present.
  - The console is rasterised on the CPU into a dynamic texture, only when what it shows changes. It is drawn as
    one alpha-blended triangle with its own two small shaders.
  - The pipeline state it changes is saved and restored.
- `gfx/swbackend.cpp` EndFrame: `GfxConsoleDrawRgba(...)` before the PNG is written.
- `plat/settings.c`: the `console` key.

On Windows the window thread is the game's main thread: the pump runs in the back end's EndFrame. The command queue
still keeps typing and execution apart, so the lines would also be safe from another thread.

**Panel geometry:**
- the top 40% of the target, at the target's own resolution: the window's back buffer on D3D11, 640 x 448 on the
  software back end;
- the font is scaled by (height + 270) / 540: 1 at 448 and 720, 2 at 1080, 4 at 2160;
- 8 pixels a character, 10 a line.

## Adding a command

1. In `host/plat/cheats.cpp` (game state) or `console.c` (generic), write a handler `void CmdX(int argc, char**
   argv)`. It runs on the game thread at a frame end: read or change game state through the game's classes (the
   file includes the game headers as the game's host units see them: `SKIP_ASM`, `HOST`). Reply with
   `PlatConsolePrint(fmt, ...)` (one line per call; `\n` splits).
2. Add a row `{"name", "usage", "help line", CmdX}` to `kPlatGameCommands` (or `kGenericCommands`). Tab completion
   and `help` pick it up.
3. Work that spans frames goes in `PlatCheatsFrame` (see spectral's `SpectralFrame`).
4. A race-only command finds the rider with `PlayerRider()`. It returns 0 unless the game module is the active one,
   the AI is between GameInit and Shutdown, and player 1's rider has finished loading.

## Testing without a screen

| variable | effect |
|---|---|
| `SSX3_CONSOLE_SCRIPT="FRAME:LINE;..."` | both hosts: runs LINE at the first frame end at or after pad frame FRAME (the pad script's numbers). `!open` / `!close` show / hide the console, `!type TEXT` puts TEXT in the input line; any other LINE runs as typed |
| `SSX3_CONSOLE_SDLTEST="FRAME:TOKEN,...;..."` | Windows: pushes synthetic SDL events at pad frame FRAME into the window's real event path. Tokens: `grave esc enter tab bs del left right home end up down pgup pgdn w` (a press and a release each) and `t=TEXT` (a text-input event); round FCAM: `kd=KEY` / `ku=KEY` / `k=KEY` (any key by its SDL scancode name, e.g. `kd=Left Shift`: a press, a release, both), `mm=DX/DY` (a relative mouse motion), `mw=N` (wheel steps) |
| `SSX3_FREECAM_FIXED=1` | round FCAM: the free camera steps 1/59.94 s a frame instead of the clock's time (the same path in every run, for lockstep tests) |
| `SSX3_FREECAM_TRACE=N` | round FCAM: the free camera's pose in the log every N frames |

Frames: the software back end draws the console into `SSX3_FRAME_DIR`'s `frame_*.png`. D3D11 draws it into the back
buffer, so use `SSX3_FRAME_WINDOW=1` (`window_*.png`). The game-resolution `frame_*.png` of D3D11 never shows the
console.

## Results (round C1, fork 013b5d54 + C1_01 / C1_02)

The runs went to ARA1 (Snow Jam) through the real-FE race route (`s0c_realfe_route_ara1` + `s0c_ride_realfe_ara1`,
GO near pad frame 3,500), with `SSX3_MOVIES=0` so the route's frames still hold. Frames are in the session scratch
dir `c1/` (the user's disc's pictures: they stay there):

| run | host | how | frames |
|---|---|---|---|
| l1, l2 | Linux, software back end, 640 x 448 | SSX3_CONSOLE_SCRIPT | `c1/l1_3600_3900.png`, `c1/l2_grid.png` |
| w1 | Windows, D3D11, hidden 1920 x 1080 | SSX3_CONSOLE_SDLTEST, SSX3_FRAME_WINDOW=1 | `c1/w1_grid.png` |

- **The key path (w1, synthetic SDL events only).** These all worked:
  - grave opens; `hel` + Tab gives `help`; Enter runs it; Esc closes;
  - `rid` + Tab gives `rider`;
  - Up Up recalls `rider` past `spectral`;
  - `spectrxal`, then Left Left Backspace End and ` of` + `f`, gives `spectral off`;
  - PageUp shows `[-28]`, and PageDown returns.
- **maxstats.** The test profile was new, at 1.0 everywhere. maxstats moved the race's speed / trick / spin factors
  from 0.091 to 1.000 at once (character 4's maximum is 11). `stats 5`, `maxstats all` and the no-character / no-race
  replies work too.
- **spectral.**
  - On: 24 presses (15 boosts, 9 jumps) took 49 frames and reached `kCheat_On`, with uber level 11, boost bar 1.0
    and boost mode 0. The frames show the additive glowing rider, the ultra trail and the HUD's SUPER UBER lit.
  - Off: `spectral off` dropped it to level 0 in 3 frames.
  - A second `spectral` while the first goes in answers "busy".
  - The Linux and Windows logs agree line for line, positions included.
- **Checks.**
  - trap_check: 0 on both binaries.
  - cc_check (`--host-dir` with the patches): 0 fatal, the same 11,942 bindings as HEAD's host.
  - The PS2 build is untouched (host/ only).

## Replays: the rider changes at AI ticks (round T5F8, 2026-12-06; fork 4e399140)

**The play-test crash** (after a Merqury City race, in its replay; build d6649f6d -O2): a read fault in
`cRiderAnimBase::play` (`kSequencerPriority[slot]` with a garbage slot) <- `cSpinControl::isGrabPlaying`'s new-grab
branch (`getGrabAnim(kGrabDB[GrabID])`, anim 0x2F72) <- `cSpinControl::update` <- `cRiderHandler::updateControl`.
The spin command's GrabID was out of kGrabDB's 15 grabs.

**Cause.** The user had typed `spectral` in that race. SSX 3's replay re-rides the race: its frames hold the full state
(the cheat state too, `cCheatFX::writeToReplayFrame`), and between them the riders run on the recorded control commands
(`cReplayCache`). The command is a union packed per control state (`tControlCmd`). The game's own cheat presses come
from the rider's controls, so a replay makes them again. The console called `cCheatFX::setCheatInput` /
`resetStates` directly at a frame end, outside the commands. The replay's rider therefore rode without the cheat (no
unlimited boost), parted from the race, and read the recorded commands in other control states: a spin command made of
another state's bits, its GrabID out of range. `warp` (`cRider::transport` at a frame end) had the same flaw.

**Measured** (Linux -O2 lockstep, Merqury race, the dev autopilot; `SSX3_TICK_LOG=60`, the race and its replay loops
compared tick for tick):

| run | console | replay vs race |
|---|---|---|
| fork 777764ca | none | the same over 3 loops |
| fork 777764ca | `spectral` at pad 3900 | differs from race tick 120 (rider 0: 1,802 against 2,893 cm/s), every loop |
| the fix | `spectral` at pad 3900, `warp` at pad 4400 | the same (128 ticks, one every 60) |
| the fix, Aloha | `spectral` at pad 3900 (12 pickups / resets in the race) | the same (125 ticks), no fault |
| the fix, Windows -O2 (hidden) | as the Merqury run above | the same (112 ticks); the race = Linux's, 189 ticks |

**The fix (host/plat/cheats.cpp, pc/hooks.cpp):**
- `spectral`'s presses (and its reset of the code) and `warp` queue an op.
- `PlatCheatsTick`, called first in tick_input (just before `cAI::update`), makes each queued op at the AI tick of
  a live tick and keeps it with that tick (512 per event).
- Every tick, live, replayed or re-simulated by a rollback, makes the kept ops of its tick again. A replay's frame
  restores the state up to its tick, so an op before the frame is in it, and one after is made again in order.
- A live tick earlier than the last one starts a new list (a restart, another event).
- Both commands refuse in a replay ("not in a replay").
- With no console use, the list is empty: no change to any run.

**Caveat: `stats` / `maxstats` in a race.** They change the profile's attributes, which a race reads live. Its replay
reads them too, from its first tick, so a race whose attributes changed mid-race replays with the new values from the
start and can part from the race in the same way. Change attributes before a race (the FE or the pause menu's
Restart).

## The free camera (round FCAM, 2026-12-14)

`freecam` flies a free camera over the course being raced, SSX 3's own or an imported one: for looking around, for
screenshots and for the thumbnail cameras (THUMBNAILS.md section 5). Host build only (pc/freecam.cpp), offline only.

- **Starts and ends:** it starts at the game camera's pose (eye, direction, field of view). `freecam off`, Esc or the
  pad's Back / View / Select leaves it, and the game camera is back as it was (it ran underneath, never written).
  Leaving the race for the menus turns it off too (not exercised by the tests below).
- **Refusals** (a console line, nothing else): online, `offline only (online it would let a racer look ahead)`
  (a client's session or a race server); outside a race, `no race is running (ride a course first)`; split screen,
  `one view only (not in split screen)`.
- **The riders get no input** while it is on: every pad port is held neutral (keyboard pad and gamepads; the AI
  riders race on). After it ends, the ports stay neutral until every input is released, so the press that left it
  reaches no one.
- **Controller** (any gamepad, by position): left stick moves (forward along the view, sideways along the horizon),
  right stick looks (yaw, pitch; pitch stops at 85 degrees), right / left trigger up / down, the bumpers halve /
  double the speed, a stick click (held) boosts 4x, d-pad up / down the field of view. Faces: west (Square / X)
  freezes, south (Cross / A) previews the thumbnail, north (Triangle / Y) saves the thumbnail camera, east (Circle /
  B) shows / hides the overlay.
- **Keyboard and mouse:** WASD move, the mouse looks (captured, SDL's relative mode, while the camera is on, the
  window has the focus and the console is closed), Q / E down / up, Shift fast (4x), Ctrl slow (1/4), the wheel the
  field of view, F freeze, H the overlay, Enter preview, Ctrl+S save, Esc leave. While the console is open the keys
  and the mouse are the console's.
- **Motion:** time-based (the host clock between frame ends, at most 0.1 s a step); the velocity and the right
  stick's turn ease toward their targets with time constants (0.12 s, 0.06 s), so it flies alike at any frame rate.
  The stick's turn is squared for fine aim, 150 degrees a second at full stick and sensitivity 1; the mouse 0.12
  degrees a count. Speed 10 m/s by default (0.5 to 500). With `fps` uncapped the pacer interpolates its steps.
- **Freeze:** the world holds (race_hold skips cGame::update: the riders, AI, particles, crowds and the imported
  tracks' behaviours stop, as at the online barrier) and the sound pauses as the pause menu pauses it, with no menu;
  the camera still flies. Unfreezing (or leaving) resumes from the same tick.
- **Overlay:** a small panel top left: the title (FROZEN while frozen), speed, field of view, position, the controls
  for the device in use (the keyboard's, or the pad's with its own button names), and the last action's line. Hidden
  by H / east face / `freecam hud 0`, and never in a thumbnail shot.
- **Thumbnails:** preview and save need an imported course; on SSX 3's own the line says
  `Thumbnails need an imported course (Track Packs)`. Preview shoots the thumbnail from the free camera's pose and
  shows it top right (then the free camera flies on); save writes it to thumbcams.txt as `thumbcam save` does.
  `thumbcam` itself (show, `from`, `save`) takes the free camera's pose while it is on.
- **Settings:** `freecam speed M` (m/s), `sens S` (0.05 to 10, both look inputs), `invert 0|1` (up looks down),
  `hud 0|1`, `fov DEG` (10 to 120, while on); kept for the session (until the game exits), not in settings.ini.
- **Determinism:** the camera writes nothing the simulation reads: it stands in for the game camera only while a
  frame is drawn (pc/tracks/thumbcam.cpp, as `thumbcam`), and its pose lives in pc/freecam.cpp. The freeze skips
  whole ticks (the race resumes the tick it held). The one stream that differs is rand.bx, the presentation
  generator, which advances per drawn frame (DETERMINISM.md).

Results (round FCAM, on fork edd5113a; gates again on c06438ad):

- Linux, Snow Jam (classic route, lockstep, no ride input): the free camera on at pad frame 2600, flown by the pad
  script (sticks, triggers), frozen 100 frames, speed doubled, preview and save refused (an SSX 3 course), the
  overlay hidden and shown, left by Back. compare_runs against the same run without it: identical over 1,637 ticks
  (to race tick 1300), every field group but rand.bx (it differs from AI tick 557, the camera's first flying frames).
- Linux, Tricky's Garibaldi (an offline descriptor race on our own converted pack): on at pad 500, flown, frozen,
  preview (the thumbnail written, shown top right), save (thumbcams.txt: `TRK_GARI R ...`), `thumbcam from` took the
  free camera's pose, `freecam off`. compare_runs: identical over 1,085 ticks but rand.bx.
- Windows (D3D11, hidden window, 1280 x 720): Garibaldi flown by scripted keys and mouse (`SSX3_CONSOLE_SDLTEST`):
  W, mouse look, E up, F freeze and unfreeze, D strafe while frozen, the wheel (FOV 70 -> 80), Enter (preview),
  Ctrl+S (saved), Shift+W, H twice, W with the console open (the camera did not move), Esc (left; the ports' guard
  released at the next frame). Snow Jam flown by the pad script likewise. Online (a Linux race server, the Windows
  client): `freecam` refused with the line above.
- Windows, `fps` native against uncapped (~2,400 pictures a second; the host clock, not SSX3_FREECAM_FIXED): W held
  for 120 pad frames flies 19.7 m and 19.9 m, D for 60 frames 9.75 m and 9.74 m; the pacer interpolated the
  camera's views in every tick of the flight with no cut (`SSX3_PACE_LOG`); the only cuts were at the return to
  the game camera.
- Open (notes/TODO.md (private notes)): a real gamepad, a real mouse and keyboard on a visible desktop (all of the above were
  synthetic: pad scripts and SDL events); not checked: how far the camera can fly from the rider on SSX 3's
  streamed mountain before the world's sections thin out (the flights above stayed near the riders' line).

## Open: untested on a visible desktop

- Typing on a real keyboard. Text goes through SDL text input (`SDL_StartTextInput` while the console is open), so
  layouts and IMEs are SDL's. The hidden run pushed `SDL_EVENT_TEXT_INPUT` events itself. The grave key is matched
  by scancode, and its `` ` `` / `~` characters are dropped from the line.
- Held keys: auto-repeat of Backspace and the arrows comes from SDL's repeat events, which are handled but were not
  exercised.
- That no key reaches the keyboard pad while the console is open. Its key events never reach `PlatInputSdlEvent`,
  and the held keys are cleared at open. This is by construction, not observed.
- Resizing or going fullscreen while the console is open. The panel texture follows the back buffer's size.
- The game keeps running under the console. If the user wants it to pause, that is a later choice.
