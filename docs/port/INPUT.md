<!-- Published copy of the working note port/INPUT.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Input: pads, keyboard and scripted input (port round P5)

The host replaces the PS2 pad device at EA's factory seam. `cPadDevice_construct` is listed in
`host/replaced_functions.txt` as plat/input. It makes a `cPCPadDevice` per player (`host/plat/paddevice.cpp`, two
players, as on the PS2). Each one fills the DualShock 2's 24 values from `host/plat/input.c`. `cPadCache`,
`cInputPad` and the data-driven input map (`DATA/CONFIG/INPUT.MAP`) are the game's, unchanged. The libpad shim
(`plat/pad.c`) stays linked for `cPS2PadDevice`'s code, but nothing constructs one.

## How the game reads a pad

- The vblank tick (`cSSXApp::timerCallback`) runs `cPadCache::cacheInput`, which samples every device into a 30-line
  ring.
- Each logic step (`cSSXApp::preUpdate`) takes the next line in order and feeds `cInputPad::update`.
  - Round C1: the host's hook `pad_line` sees each port's line just before (the controls' filters, CONTROLS.md 12),
    and each sample keeps side data for that ring line (`sPlatPadLine`: the keys bound to each value, the line from
    the other sources). Round C4: the punch guard (`punch_guard = 1`, off by default) zeroes or delays the
    attack values there (CONTROLS.md 5, 10.2); with it off the line is today's.
- A value **> 0 counts as held**, so every source reports exactly 0 at rest.
- After a change, a button ignores changes for 3 updates. A scripted press needs about 4 frames held and 4 released.
- Rumble: the rider, the options screen and the popups call `numActuators()` (2) and `setActuator(0 big / 1 small,
  level)`.

## Mapping

The 24 values are `Button0`..`Button23` in INPUT.MAP. The game's own labels come from the Controller Settings screen.
Every value can be rebound on the Controls page for the gamepads (round C2: all 24) and the keyboard (round K2,
below); the table gives the defaults. The menus read a fixed layout (round C2, "Menus" below).
The keyboard's defaults are its scheme's (round C3, "The keyboard's Spin layer" below): the Spin layer's (the
default), or Classic's in brackets (round K2's first PC keys).

| # | PS2 | Game action (Controller Settings) | Gamepad (SDL3, by position) | Keyboard (default) |
|---|---|---|---|---|
| 0 | Select | Reset | Back / Share / touchpad click | R (Tab) |
| 1 | Start | Pause | Start | Esc (Enter); Enter, keypad Enter |
| 2 | L3 | | left stick click | Q |
| 3 | R3 | | right stick click | E |
| 4-7 | D-pad R L U D | Turn / spin / flip | D-pad | arrow keys; W A S D in the Spin layer |
| 8 | Triangle | (menus: back) | north (Xbox Y) | O (I); Backspace (and Esc in Classic) |
| 9 | Circle | Hand plant | east (Xbox B) | I (L) |
| 10 | Cross | Jump (menus: select) | south (Xbox A) | Space (K, Space) |
| 11 | Square | Boost / Tweak | west (Xbox X) | Left Shift (J) |
| 12 / 13 | L1 / R1 | Grab / Punch | shoulders | K / L (U / O) |
| 14 / 15 | L2 / R2 | Grab board | triggers (analog; press point 30/255, per controller) | J / ; (Y / P) |
| 16-19 | right stick L R U D | Board press | right stick | N , U M (F H T G) |
| 20-23 | left stick L R U D | Turn | left stick | A D W S |

Notes on the mapping:

- **Gamepads.** Buttons are mapped by position, in the PS2 layout. A Switch pad's bottom button (B) is therefore
  Cross. The menus always read them so (round C2).
  - Sticks (round C5: per controller, "Controllers" below): by default the PS2's own curve, the SDL value as the
    DualShock 2's byte (`(v + 32768) >> 8`) through `cPS2PadDevice::sampleButtons`' integer formula per axis (dead
    from 79 to 176, 49 of 128 steps per half-axis; first movement at 38 % deflection). Radial is the option: a radial
    dead zone (default 25 %, XInput's recommended value; before round C5 the only response) rescaled so it reads 0 at
    its edge, and an outer edge read as full. `SSX3_PAD_DEADZONE` forces Radial at its size.
  - Triggers are analog pressures (the PS2 read them that way in pressure mode), past a press point (default 30/255,
    per controller) and rescaled; a release point (hysteresis) and Rapid mode are options, off by default.
- **Rumble.** Motor 0 (variable) drives SDL's low-frequency motor. A level above 0 maps to the PS2 speed range
  50..255. Motor 1 (on / off) drives the high-frequency motor. Each call lasts 1 s and is renewed every 0.5 s while
  the level holds. Round C5: scaled by the controller's Vibration (100 / 75 / 50 / 25 % / Off) and `SSX3_RUMBLE`; only
  a player's active gamepad rumbles.
- **Players** (round C5, CONTROLS.md 6.3; before it the first two gamepads connected were players 1 and 2): one
  gamepad drives a player at a time. Player 1 is the first gamepad to send input (a button, or a stick or trigger past
  half way; connecting does not count); another gamepad takes it over with a button press once player 1's has been
  idle for `pad_takeover_ms` (1000). Player 2 exists only in Multi Play (chosen on the main menu until the main menu
  shows again): the next gamepad to press a button alone. A controller's Player setting can fix it to player 1 or 2,
  or set it Not used or Ignored. SDL's player light shows 1 / 2 on the active gamepads, off on the others.
  - The keyboard merges into player 1 (`SSX3_KEYBOARD`, else controllers.ini's `[keyboard] player`).
  - Player 1 always reads as connected. Player 2 reads as an empty port unless a gamepad drives it or could (another
    usable gamepad is connected), the keyboard plays it or a p2 script entry exists. With one gamepad, the main menu
    greys out Multi Play, as on a PS2.

## Environment

| Variable | Effect |
|---|---|
| `SSX3_PAD_SCRIPT` | scripted input (below); any host, no SDL needed |
| `SSX3_PAD_LOG=1` | logs each frame where the script's inputs change, and `pad frame N (vblank V)` every 600 frames |
| `SSX3_KEYBOARD=0/1/2` | keyboard off / player 1 (default) / player 2; unset: controllers.ini's `[keyboard] player` |
| `SSX3_PAD_DEADZONE` | every gamepad's sticks Radial with this dead zone, 0..0.9 (unset: per controller) |
| `SSX3_RUMBLE` | rumble strength 0..1 (0 = off; default 1), times each controller's Vibration |
| `SSX3_PAD_VIRTUAL_AS_REAL=1` | tests (round C5): SDL's virtual pads count as real ones (Valve's VID stays virtual) |
| `SSX3_PAD_FAKE=xbox,ps5,...` | tests (round C6, Windows): up to 4 SDL virtual gamepads plugged in at the first update (types xbox 045E:0B12, ps4, ps5, switch 057E:2009, steam 28DE:11FF); also lets SDL read pads while no window has focus (a test's window is hidden) |
| `SSX3_PAD_FAKE_SCRIPT` | their script: `pad:from-to:items` entries, comma-separated; items `+`-joined SDL button names (`a`, `dpup`, `leftshoulder`, `back` ...) and `axis=value` (`leftx=0.6`, `righttrigger=0.9`); pad frames as `SSX3_PAD_SCRIPT`'s, `from-+n` too; each change of a pad's buttons is logged |

On Windows, gamepads and keys come through the window's event pump (`plat/window.c`), so they need the D3D11 back
end's window. They are read only while the window has focus, which is SDL's default: SDL drops a pad's presses (not
its releases) while no window of the process has focus, so a hidden test window sees no pad input unless
`SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS=1` (`SSX3_PAD_FAKE` sets it; round C6 found this). The Linux host has the script
only.

## Script syntax

```
SCRIPT := ENTRY[,ENTRY...]
ENTRY  := [pN:]FROM[-TO]:INPUT[+INPUT...]
FROM   := frame | +gap      (+gap: that many frames after the previous entry's last frame)
TO     := frame | +count    (+count: held for count frames); no TO: the single frame FROM
INPUT  := HEX                PS2 button word: 0x0001 Select, 0x0002 L3, 0x0004 R3, 0x0008 Start, 0x0010 Up,
                             0x0020 Right, 0x0040 Down, 0x0080 Left, 0x0100 L2, 0x0200 R2, 0x0400 L1, 0x0800 R1,
                             0x1000 Triangle, 0x2000 Circle, 0x4000 Cross, 0x8000 Square
        | NAME               select start l3 r3 up right down left l2 r2 l1 r1 triangle circle cross square
        | AXIS=VALUE         lx ly rx ry in -1..1 (y < 0 is up); l2 r2 in 0..1
        | key=NAME           a physical key (SDL scancode name), through the bindings; Windows host only
        | pad=NAME           a physical gamepad button (SDL name; lefttrigger / righttrigger), the same
```

- **What a frame is.** A pad frame is one `cacheInput` tick, the game's 60 Hz logic step. Frame 0 is player 1's
  first sample, about vblank 38 at boot.
- **Why it is deterministic.** The game consumes samples in order, so the script is deterministic per logic step,
  even when rendering or loading runs slower than real time.
- **Compatibility with the r3d hack.** The numbers are the same as the r3d scratch hack's port-0 read count, so
  `1300-1306:8` (round S0's Start press) means the same thing.
- **Overlaps and errors.** Overlapping entries merge. An entry that does not parse is logged, and the script ends
  there.

Examples:

- `900-+6:start`: Start held for frames 900..905 (the title to the main menu).
- `900-+6:start,+200-+6:down,+100-+6:cross`: Start, then down, then cross.
- `p2:0:0,900-+6:start`: player 2 connected but idle, so Multi Play is enabled.
- `2000-2300:lx=-1+cross`: hold left and Cross.
- `900-+6:start,kb:+200-+6:cross` with `SSX3_PAD_SCRIPT_TYPE=ps5`: round K1's device tags for the button prompts.
  An entry with the `kb:` prefix counts as keyboard input from its first frame; the others count as a gamepad of
  the type `SSX3_PAD_SCRIPT_TYPE` names (xbox, ps3, ps4, ps5, switch, gamecube; unset: a DualShock 3, so an untyped
  script's runs keep the PS2 pictures). The input itself still goes through the script.

## Testing headless

Scratch scripts from round P5 live in `input/` of the session scratchpad:

- `build.sh`: `host_build.py --host-only --target win32`.
- `run.sh lin|win NAME SECONDS VAR=VALUE...`: hidden on Windows. Frames go to `NAME/frames`, the log to `NAME/run.err`.

Frame dumps come from the user's disc, so they stay in scratch.

Timings on 2026-12-03 (Linux software back end and Windows D3D11 hidden give the same frames):

- The title shows "Press START button" from about frame 600.
- `900-+6:start` reaches the main menu by frame 960.
- Square opens Options. Options, then down down cross, opens Controller Settings. Previews opens and returns.

**Gamepad and keyboard unit test** (scratch `input/ut/ut.c`, Windows, 109 checks). It uses SDL virtual gamepads,
pushed key events and a script, and covers:

- hot-plug, player assignment, and player 2 keeping its pad when player 1's is removed;
- the button mapping, the stick and trigger dead zones, and the rumble levels and renewal;
- the keyboard map, with opposite keys cancelling;
- the script parser and its error path.

**The last step is the user's real-controller test** (visible window).

**host_build caveat.** After `replaced_functions.txt` changes, `--host-only` re-weakens the Linux objects but does
not recompile the win32 unit. Delete `OUT/win/obj/<unit>.o` (here `src_input_inputparse.cpp.o`), or the link reports
a duplicate `_cPadDevice_construct`.

## Findings

- **Crash at Select Character, not input.** Single Event, then cross, shows Select Character and then crashes. It
  also happens with the old `cPS2PadDevice` path.
  - The fault is in `cAnimModel_compile` (animation/animmodel.cpp:368, from `cFERider_compileModel`). It makes a
    hand-written g++ 2.95 vtable call through `*(sVE_comp**)(gfx + 0x10D8)`, slot 109, on GrMan.
  - The host's `cPCGraphicsMan` has no such sub-object. The fix is a `RETAIL_VTABLES` host branch (P4 / S4 work).
- **Debug FE still works.** A race start through the debug FE (`SSX3_DEBUGFE=1` with r3d's patch,
  `SSX3_PAD_SCRIPT=1300-1306:8`) still reaches `cGame_load`, then hits the known `cDataManager_AttachData` crash.

## Button prompts (round K1)

The game's button pictures follow the player's controller or keyboard. The setting is `button_prompts`
(SETTINGS.md): auto (default), xbox, ps4, ps5, switch, keyboard, ps2. `classic` = 1 gives ps2.

- **Where the game draws them.** The fonts have no button glyphs. Every button picture is a rectangle of one 256 x
  256 texture page, `helpbutton_ps2`, in DATA/UI/FE_1, OV_1, SU_1 and GL_1.SSH. Each of the four .LUI texture
  tables has the same 16 elements: the face buttons, Select, Start, the sticks, the d-pad, L1 / R1 / L2 / R2 and
  Controller Settings' DualShock picture. The texts leave a gap for an icon widget; the HUD writes "@name"
  pictures (`gTextPictDB`: the race hints, RECOVER, "Press @skip to skip"). All of them reach
  `GrMan->RenderTriStrip` with 4 vertices and that page bound.
- **The swap.** One choke point: `cPCGraphicsMan::RenderTriStrip` calls `promptStrip` (host/gfx/prompts.cpp).
  `AddTexture` notes which texture ids are the page (the SHAPE's 0x70 name attachment). A strip on the page whose
  UVs are one element's rectangle (within 0.75 texel) is drawn as the family's icon instead. The icon is fitted
  to its own shape inside the element's box, through the strip's own UV-to-position map, so position, scale,
  flips and the vertex colour (fades) carry over. The page is not sampled, so the icons also win over a texture
  pack's replacement of it. In ps2 mode only the whole-picture fix below applies (none in classic).
- **Whole pictures (round P2).** The .LUI rects run from the first texel's centre to the last one's (Cross:
  56.5 .. 76.5). The GS samples pixel i at i, so a quad [x0, x1) shows u0 .. u1 - du, and the pictures' last
  column and row never show, on the PS2 too. 13 of the 14 elements lose content there: the face buttons' bottom
  rim (alpha 183 / 255), Circle's right rim (235), the shoulder tiles' opaque edges (255). At 1x that was one
  pixel; upscaled it is a flat edge, about 3 px at 1440p (and in PCSX2 at high resolutions). Outside classic
  (`PcPromptWholePictures`, pc/prompts.cpp), ps2 draws each picture whole (`PictureRest`). The strip is drawn as
  the game drew it, plus up to 3 quads beside it that share its vertices and map and add the far column and row.
  The picture whole is the rect half a texel wider on each side (the ring beyond is empty on the page), moved half
  a GS pixel. The strip's own pixels do not change. ps4 / ps5's DualShock picture is drawn the same way.
- **Icon boxes (round P2).** Each icon fills its picture's extent: the rect plus half a texel on each side. It is
  fitted in the strip's position units (the UI's 640 x 480, square on the 4:3 picture), not in page texels: the
  page's texels are not square on screen (the help bar's 20 x 19-texel rects are 18 x 18 units; the DualShock
  picture's texels are 1.615 x 1.462). It is moved half a GS pixel right and down, since a box drawn edge to edge
  loses its last half pixel at the right and bottom (RENDERER3D.md "Half-pixel"): the icon's region of the strip's
  map (positions and texture alike) moves by half a GS pixel, so all of it shows. Before P2, the Xbox circles were
  about 6% narrow and lost about 1.5 px at the right / bottom at 1440p; Controller Settings' icons were 10% wide and
  the Controls page's LB / RB tab icons (round K2) were drawn tall. The game's own pictures keep the game's map:
  whole, the face buttons are 18 x 19 units (their 20 x 20 texels at 0.9 x 0.95 units each). The PS2's cut row is
  why they looked round.
- **Face buttons by position.** The game's Cross / Circle / Square / Triangle are the south / east / west / north
  buttons (Mapping). The icon is the label at that position on the player's pad (`PlatInputFaceLabel`,
  `SDL_GetGamepadButtonLabelForType`): Xbox A / B / X / Y, PlayStation the symbols, Switch B / A / Y / X.
- **The DualShock picture (Controller Settings).** The pack has no whole-controller pictures. ps4 / ps5 keep the
  DualShock picture (the same layout) and add their Share / Options and L1 / L2 / R1 / R2 icons. xbox, switch and
  keyboard hide the picture and put the family's icons where its buttons were, so the screen's lines and labels
  point at them.
- **Keyboard.** The icons are the keys bound to each button (`PlatInputKeysFor`: the first key in the map's
  order). The d-pad and sticks show an inverted T of their four keys (arrows, WASD, TFGH).
- **Auto.** `PlatInputLastDevice` (plat/input.c): the last device pressed (a key that is not a repeat; a gamepad
  button, or an axis past half). Before any press: the first pad, then the script's device, then the keyboard.
  SDL's type picks the family: PS4 / PS5 their own, PS3 the PS2 pictures, Switch Pro and Joy-Cons Switch,
  everything else (Xbox, Steam Deck, Steam Input's virtual pads, generic pads) Xbox. Split screen: the HUD has no
  owner per draw, so both players see the last-used device's prompts.
- **Assets.** pc/assets/prompts (README.md there: the pack, its CC0 license and credit), made by
  tools/port/prompt_atlas.py. Each atlas is uploaded at three sizes (cells of 128, 64 and 32 px) and each draw
  uses the smallest one at least its size on screen, so small prompts at 720p stay sharp and 4K uses the full
  cells.

- **The title's prompt** (round T1, TEXT.md): "Press any key" when the prompts' family is the keyboard, else "Press
  any button", and any key, pad button or left click continues (`title_any_input`). The Controls page (below) has
  the Button prompts row.

## Bindings (round K2)

A binding maps a physical input to one of the 24 PS2 values (Mapping above), so the game is unchanged: it still reads a
PS2 pad. They are global: one set for every gamepad and one for the keyboard, for both players. Round C2: they drive
gameplay; the menus read a fixed layout ("Menus" below).

- **Storage.** settings.ini `[keys]`: `key_cross = K` ... one per PS2 value, 24 (SDL scancode names,
  `SDL_GetScancodeFromName`); `[pad]`: `pad_cross = a` ... one per PS2 value, 24 (round C2: `pad_dpad_right` ...
  `pad_dpad_down`, `pad_rs_left` ... `pad_rs_down`, `pad_ls_left` ... `pad_ls_down` beside the 12 buttons). Names: SDL
  gamepad button names (`a b x y back guide start leftstick rightstick leftshoulder rightshoulder dpup dpdown dpleft
  dpright ...`; `SDL_GetGamepadButtonFromString`), `lefttrigger` / `righttrigger`, and a stick's direction
  `-leftx +leftx -lefty +lefty -rightx +rightx -righty +righty` (y < 0 is up). The defaults are the Mapping table's
  (each value from its own input). An unknown name is logged and gives the default. The semicolon key is named
  `Semicolon` (round C1): SDL's ";" starts a comment in settings.ini, so a binding to it came back as the default
  after a restart.
- **Live.** plat/input.c builds its key map and its pad sources from the settings at start and again on any
  `key_*` / `pad_*` / `classic` / `menu_back` /
  `keyboard_scheme` change (`PlatSettingsOnChange`), under its lock.
- **Extras.** Space (Cross), Enter and keypad Enter (Start; Enter since round C3), Esc and Backspace (Triangle)
  still work while no row has them; the touchpad click is Select while no button is bound to Select.
- **Triggers.** A trigger bound to L2 / R2 gives the analog pressure as before; bound elsewhere it is a button
  (pressed past half way), and a button bound to L2 / R2 reads fully pressed.
- **Stick directions and the d-pad (round C2).** A stick direction bound to a button gives its level past the dead
  zone (the PS2's pressure buttons: the d-pad's spin speed reads it); bound to L2 / R2, the trigger's value. A stick
  value (16..23) reads 1 from a button, or from a trigger past half way, and a stick direction's level; each axis is
  its positive half minus its negative half, so the defaults give each stick as before.
- **Classic.** `classic = 1` forces the default bindings, the keyboard's Classic scheme (the classic determinism
  gate's runs).
- **Prompts.** They follow the bindings for both families: `PlatInputKeysFor` reads the live key map, and
  host/gfx/prompts.cpp's `PadCell` draws the picture of the button bound to a PS2 button. Round C2: in menus they
  show the menu layout (`PlatInputPadSource` and `PlatInputKeysFor` follow the context); a value bound to a d-pad or
  stick direction shows that d-pad or stick, and the d-pad and stick pictures show the group their four values come
  from.
- **API** (plat/input.h): `PlatInputBindKey` / `PlatInputBindDefault` (a value's setting and default; keys: the
  scheme's, `PlatInputKeyScheme` / `PlatInputKeySchemeDefault`),
  `PlatInputBindName` (an input's name for a device family: "K", "Enter", "A", "Cross", "ZL", "Menu", ...),
  `PlatInputCaptureBegin` / `Poll` / `End` (the rebinding's capture), `PlatInputPadDevice` (the family of the
  gamepad used last).
- **Capture.** While a capture runs, `PlatInputSample` gives every player an idle pad, so the press reaches no one.
  It arms once nothing is held (so the cross that started it does not bind), takes the first key (Keyboard) or
  gamepad button, trigger, d-pad direction or stick direction past half way (Controller; round C2) pressed, refuses
  the grave key (the console) and the other family's inputs, and Esc cancels. After it ends, the pad stays idle
  until everything is released (a stick under half way).
- **Script.** Entries can name a physical input, which goes through the bindings: `key=NAME` (a scancode name) and
  `pad=NAME` (a gamepad input name, `pad=+leftx` too: fully pushed), Windows host only (Script syntax above). A
  capture takes them too. In menu context they go through the menu layout, as live inputs do.
- **Menus (round C2; CONTROLS.md 3, 12.1).** The menus read the PS2 layout by position whatever the bindings: a
  gamepad's south is Cross, north Triangle (back), west Square, east Circle, the shoulders tabs, the d-pad and the
  left stick move; `[input] menu_back = circle` swaps north and east in menus only. The keyboard's menu keys are
  fixed: arrows and W A S D move, Enter and Space select, Esc and Backspace back, Q / E tabs, F Square, R Circle,
  Tab Select; L2, R2, L3, R3 and the right stick keep their bound keys unless one is a menu key. "A menu" is the
  context of CONTROLS.md 12 (the front end, the hub, pause menus, results, popups, the replay viewers). A button or
  key held across a switch between a menu and gameplay stays idle until released. classic = 1: none of this.

## The keyboard's Spin layer (round C3)

The keyboard has two schemes (CONTROLS.md 4, as built 10.3): `[input] keyboard_scheme = spin` (the default) or
`classic` (`classic = 1` too). The Spin layer's keys are the Mapping table's; from a jump's Space press to the
landing, and in any air, W A S D send the d-pad (spins and flips) instead of the left stick. The layer works on each
consumed line (C1's `pad_line`, `pc/controls/kblayer.c`), so replays and the online client get the line it made;
rollback's re-simulation replays recorded lines. A key keeps the meaning it was pressed with (a key held through a
take-off without Space keeps steering until released; Space switches held keys to the d-pad). Knobs, settings.ini
only: `kb_layer_natural_air = spin | steer`, `kb_layer_takeoff_keys = keep | switch`, `kb_layer_trace = 0 | 1`.
`SSX3_INPUT_SELFTEST=1` runs the layer's self-test at the first pad line and exits (0: passed).

- **Migration.** A settings.ini of an older build (no `keyboard_scheme` line) gets `keyboard_scheme = spin`, and its
  `key_` lines still at the first PC keys take the Spin layer's; changed lines stay (written once, logged).
- **Test keys** (the Keyboard tab): a panel lists the keys the keyboard reports while they are held (its rollover),
  in press order, with their count. Meanwhile every key is held back from the pads (`PlatInputKeyTest`, the typing
  hold of round K4), so nothing reaches the menu or the game; Esc held for 1 s, a gamepad's back or a click leaves,
  and a key still down then stays idle until released.

## The Controls page (round K2)

The Options list's 4th entry (the PS2's Controller Settings) reads **Controls**, "Change controller and keyboard
controls.", and opens `cPCStateControls` (pc/controls.cpp, state id 31, so back returns to the Options list). It is a
tabbed page on the Custom Rules screen, as Graphics Options is: both are `cPCStateTabbedMenu` (pc/optionsmenu.*,
OPTIONS.md). L1 / R1 switch the tabs:

- **Round C6: four tabs**, Controllers, Gamepad, Keyboard, General (CONTROLS.md 10.4, "The Controllers tab" below).
  The PS2 screen's Vibration 1P / 2P and Controller 1P / 2P rows are gone: vibration and the layout are each
  controller's (round C5), on its controller page.
- **General** (round C6): Button prompts (Auto / Xbox / PS4 / PS5 / Switch / Keyboard / PS2), Menu back button
  (round C2: Triangle / Circle, shown as the face buttons' icons), Punch guard (Off / On, round C4: `punch_guard`,
  CONTROLS.md 10.2), Restore defaults (those three). With `classic = 1` also the PS2 screen's Vibration 1P / 2P and
  Configuration 1P / 2P rows (the game's options, as Controller Settings sets them).
- **Gamepad** (25 rows; the Controller tab before C6): a row per PS2 value (round C2: all 24), named by what it does in
  a race (Jump, Boost/Tweak, Hand plant, No function, Grab/Punch (left) / (right), Grab board (left) / (right), Spin
  left / right, Flip forward / back, Steer left / right, Crouch, Brake, Nose press, Tail press, Pivot left / right,
  Pause, Reset, Left / Right stick button; with player 1 on Pro, Circle and Triangle swap names and the d-pad and
  left stick rows read Turn/spin, Crouch/flip forward, Brake/flip back), its value the bound input's icon (round K3,
  below; its name where it has none: Auto, Keyboard: the gamepad used last, else Xbox; a d-pad or stick direction:
  "D-pad left", "LS up"); Restore defaults (the PS2 buttons). One set for every gamepad.
- **Keyboard** (27 rows; round C3): Keyboard scheme (Spin layer / Classic: a switch stages that scheme's keys),
  Test keys (above), the 12 buttons, Steer left / right, Crouch, Brake (with the Spin layer's spin / flip in their
  help), Spin left / right, Flip forward / back (the d-pad), Nose / Tail press, Pivot left / right (the right stick),
  Pause, Reset, the stick buttons, Restore defaults (the scheme's keys).
- **Rebinding.** Cross on a binding row: the value reads "Press a key" / "Press a button" and the help line says how
  to cancel. The next press binds it (a gamepad: a button, a trigger, the d-pad or a stick pushed past half way); Esc,
  the row's own input or 5 s cancel. An input bound to another row of the
  tab swaps with it (both rows marked staged).
- **Staging.** As Graphics Options: changed rows are drawn orange, square applies ("Apply changes" in the button
  help while changes are staged), back with staged changes asks "Apply changes?". Applying writes the `[keys]` /
  `[pad]` / `button_prompts` settings and sets the game's rows as the PS2 screen did (its changed flag, so the
  Options list asks to save). Restore defaults stages the tab's defaults.
- **Icons (round K3).** A binding row's value is the bound input's icon, not its name (the user: button icons in place of raw text, keyboard binds too):
  - *Family.* The Gamepad tab (round C6; the Controller tab before) follows the Button prompts row as the page
    shows it (staged: a change of that row
    redraws the column at once). Auto and Keyboard take the gamepad used last, else Xbox, as the names did (a
    keyboard key's picture for a gamepad binding would say nothing). The face buttons show their label on that
    device. PS2 (and a DualShock 3 under Auto) shows the game's own pictures, drawn whole as P2 draws them (the PS2's
    cut in classic). The Keyboard tab shows the keyboard atlas's key, whatever the family.
  - *Fallback.* An input with no icon keeps its name: a key with no cell of its own in prompts_keyboard.txt (Scroll
    Lock, Pause, the Windows keys ...), Guide, the paddles, Misc (Share / Mic / Capture), the touchpad, a d-pad
    direction set by hand, and every icon where the PC renderer or the atlases are missing (`SSX3_GFX=null`; the
    Linux host has no atlases, only the PS2 pictures). "Press a key" / "Press a button" and the rows that are not
    bindings stay text.
  - *Drawing.* The row's list box gets an empty label, and the page draws the icon after the screen
    (`cPCStateControls::onRender2D`) where the value's text would be: the list box's place and pivot, its alpha (the
    rows' fade in and out) and its draw layer. So it scrolls with the rows, sits on the focus bar, stays under the
    popups and the front end's fades, and keeps the menu's layout at any aspect (a menu's draws stay centred as a
    whole, overlay.cpp). The rows are filled again when the family changes (Auto: another gamepad).
  - *Size.* 18 units tall, the help bar's icons' size (1.04 times the value's 17.4-unit text height), and up to twice
    as wide (Tab, Space, Shift, LB / RB). The help bar's icons are about 1.2 times its own smaller text; at that
    ratio the icons would fill the rows' 20-unit pitch, and the focus bar is 19 units.
  - *Staged rows* keep their name in orange (pale gold when focused); the icon keeps its colours.
  - *API* (host/gfx/prompts.h): `GfxPromptHasInput` / `GfxPromptDrawInput` (family, device, input: an SDL scancode
    or an `ePlatPadInput`; `PlatInputBindInput` parses a binding). The draw is a strip of the button page sent
    through RenderTriStrip with the family and the input's cell forced, so the swap (`promptStrip`) does the fit,
    the atlas level and the half-pixel move; ps2 scales the input's picture as the help bar does (its face buttons
    fill the box's height), at most the box. "@name" text pictures could not do it: `gTextPictDB` is the race HUD's,
    the front end's list boxes draw plain text, and those pictures name only the page's 16 elements, which the
    swap draws as the live family and the live binding, not the staged ones or a given key.
  - *Evidence* (scratch k3/runs; Windows, hidden, lockstep, audio null): e_build_<size>_<family> for 1280 x 720,
    2560 x 1440 and 2560 x 1080 and xbox, ps5, switch, ps2, keyboard (button_prompts by environment): both tabs at
    the top and scrolled to their last row (frames 1700, 2400, 2600, 3500; k3/sheets). sp1_build2: the rows' fade in
    (1455-1530) and out (3355-3450) with the text, the Button prompts row staged through every family (1650-2150:
    the column follows at once), "Press a key" (2450), a staged swap K / J (2600, 2700: the names orange or pale
    gold), Scroll Lock as text (2950), "Apply changes?" over the icons (3250). sp2_build2: Touchpad, Guide and P1
    as text. id_g / id_r: the Options list, Graphics Options' tabs and a race, byte-identical to the fork before
    the round (12 frames).
- **Not done.** Bindings per player.

## Any input on the title (round T1)

`host/plat/anyinput.c` (TEXT.md has the title's side, pc/title.cpp):

- **What counts.** A fresh press of a button value (0..15: the sticks do not count) on a player's sample, a key
  press (not a repeat) or a left mouse click (plat/window passes every SDL event). Start and Cross are the game's
  own continue, so a press that is one of them is left to the game.
- **What it does.** While the title updates (`PlatAnyInputTake` keeps the recording on for 8 samples), the press's
  player gets Start held for 6 samples, and the game's own Start path runs (the menu's sound and animation).
- **Capture.** During a Controls-page capture (`PlatInputCaptureBegin`) nothing is noted.
- **Tests.** `SSX3_CLICK_SCRIPT=frame,...` pushes a left click through SDL's queue at those pad frames (Windows).
  Scripted: `kb:900-+6:triangle` (a key), `900-+6:square` (a pad button), `SSX3_CLICK_SCRIPT=900` (a click) each
  reach the main menu; with `classic = 1` the triangle stays on the title.

## Text input (round K4)

While the game's on-screen keyboard is up, the PC keyboard types into its box. The setting is `keyboard_typing`: 1
by default, and `classic` = 1 gives 0. A gamepad still drives the on-screen keyboard as on the PS2, and you can mix
the two.

- **The on-screen keyboard.** It is `cKeyboardPopup` (fe/fepopup.cpp, screen "Fullkeyboard", 84 keys).
  - *Its characters* come from `cKeyboardPopup_m_KeyValues` / `m_AltValues`: A-Z, a-z, 0-9, space, ~ ! @ # $ % ^ & *
    ( ) _ + - = [ ] { } \ | ; : ' " , . < > / ?. Each screen leaves some out (`mbRegular` / `mbAlternate`).
  - *How it edits.* A key types at the cursor and overwrites there. A full box overwrites its last character.
    Backspace deletes before the cursor. The arrows move the cursor; Clear empties the box; L1 / R1 are Shift and
    Caps. Done ends the entry (refused while the text is shorter than its minimum), and Triangle cancels. It has no
    Delete, Home or End.
  - *Where it opens offline:*
    - the profile's name, on Save game and on a new profile (festateprofile): 8 characters, at least 1, letters,
      digits and space (not first), and the first key clears the default name;
    - the in-game save profile (ovstateprofile): 8 characters;
    - the rider rename in the Lodge (festatelodge) and in the rider bio (festateriderbio): 8 characters;
    - Options entry "6", the cheat-code entry (festateoptions).
  - *Where it opens online* (online is off on the host): the text boxes of `cScreenPopup` (fepopup), the network
    forms (`cFEStateNet`, feasyncfile) and the chat overlay (ovstatetrophy).
- **The PS2 took a USB keyboard here.** `cKeyboardPopup::onInputBegin` takes the typed key that `cFEInput` reads
  from `cUsbKeyboard`. That ring is filled each logic step by `kbReader_*` over Sony's libusbkb, created at every boot.
  - The virtual key picks Back, Return, the arrows, Esc and F1..F10 (the quick messages).
  - Any character >= 0x20 selects its key (`updateToAscii`) and is typed (`AddAsciiEdit`).
  - So the route is the game's own: **host/plat/textinput.c is libusbkb** (`sceUsbKbInit` / `GetInfo` / `Read` /
    `Sync` / `CnvRawCode` ...; they were weak stubs, and Init failed). It reports one keyboard, plugged in unless
    `classic` = 1 at boot (then Init fails, as before this round).
- **What the keyboard sends.** Keys are sent only while the on-screen keyboard has the input. The hook
  `keyboard_update` in `cKeyboardPopup::onUpdate` (pc/textentry.cpp) reports it each step while it is the top state.
  Without a report for 3 steps (a popup over it, or it closed) the typing ends.
  - *Characters* come from SDL_EVENT_TEXT_INPUT, so they follow the user's layout, dead keys and IME included. Each
    one is sent as the US key and Shift state that type it, so the game's own translation (`kbReader_translateKey`,
    `sceUsbKbCnvRawCode` with the US layout) gives it back. A character outside ASCII, or one this box leaves out, is
    dropped.
  - *Backspace, Enter (Done), Left / Right* are those USB keys.
  - *Home / End* are that many Left / Right presses in one read (the cursor and length come from the hook's report).
  - *Delete* is Right, then Backspace. It does nothing on the last place of a full box, where the cursor sits on the
    last character.
  - *Esc* holds Triangle (the menus' Previous) on the keyboard's player for 6 samples. The PS2's USB Esc selected
    the ESC key, which the compact (offline) keyboard does not have.
  - *Tab, the up / down arrows, F1..F10, Shift, Caps Lock* send nothing. The OS applies Shift and Caps Lock to the
    text.
- **The keyboard's pad is off meanwhile.** plat/input gives the keyboard's pad nothing while the entry is active, so
  typing "k" never presses Cross (K2's binding). A key held when the typing ends stays idle until it is released, so
  the Enter that ended a name is not also Start on the next screen. SDL's text input is on only while the entry is
  active (`SDL_StartTextInput` / `SDL_StopTextInput`; it is turned on again after the console closes).
- **The console's key** (grave) keeps opening the console while you type, and it types nothing: its text-input event
  is dropped while the key is held. With `console = 0` it types like any key (the game types ~ for `).
- **Fixes over the PS2's USB path** (pc/textentry.cpp, plat/textinput.c):
  - *The first character.* On a clear-on-first box (the profile's name), the PS2 added the first typed character and
    then cleared the box, losing it. A Backspace now goes first: the game clears the box, and the character follows.
  - *The allowed set.* The PS2 checked a typed character's key against the set the on-screen Shift / Caps state
    shows. So a USB keyboard could put "!" or "*" into a profile name, where the pad's keys leave them out. The hook
    passes the box's characters by the set that holds each one, and only those are sent.
  - *The LED word reads 0.* The game reads its bit 0 (Num Lock, which libusbkb's setup turns on) as the on-screen
    keyboard's Caps (`cKeyboardPopup` constructor and `onGainTransition`). A set bit would start that keyboard in
    capitals for gamepad players too.
- **Prompts.** While typing, the keyboard family's pictures for Cross, Triangle, L1 and R1 are Enter, Esc, Shift and
  Caps Lock (`PlatInputKeysFor`). The on-screen keyboard's help bar then reads "Shift Shift, Caps Lock Caps", and the
  screen behind it reads "Enter Save, Esc Previous". With a gamepad used last, nothing changes.
- **Classic.** The PS2 typed from a USB keyboard. The PC keyboard, though, is the PS2 pad's stand-in, so classic
  keeps it a pad: no USB keyboard and no typing, as before this round.
- **Not done.** Typing in the debug menus (`cMenuSys`) and the online forms outside the on-screen keyboard: they read
  the same USB keyboard, but keys are sent only while the on-screen keyboard is up. F1..F10 for the online quick
  messages are not sent either.
- **Test hook.** `SSX3_TEXT_SCRIPT="FRAME:TOKEN,TOKEN..;FRAME:.."` (Windows) pushes SDL events at a pad frame:
  `t=TEXT` a text-input event, `down=KEY` / `up=KEY` a key press or release (SDL scancode names; `grave`), `KEY` both.
  Each key is logged.
- **Evidence** (scratch k4/runs and k4/sheets; Windows, hidden, lockstep, audio null). Pad route: Options,
  Save/Load, Save game, slot 1. The keyboard is up at pad frame 1800 with "PLAYER 1".
  - *t2_720 / t2_1440.* The script types "Dev1n" (the default name is cleared first), then holds K for 16 frames with
    "k" (k is typed once, so K's Cross never fires). "!" is dropped (not in a profile name), then "X", Backspace,
    Left Left and "Z" (it overwrites the n), Home, End, Enter. The box reads "Dev1Zk", "Save complete." follows,
    and the save holds "Dev1Zk". The help bar shows the Shift and Caps Lock pictures.
  - *t3_720.* A pad Left and Cross type "x" between typed characters. Esc, held 20 frames, cancels to the slot list
    and backs out no further.
  - *t4_720.* The console's key opens and closes the console (the "`" it types is dropped), a "q" typed meanwhile goes
    to the console, then "b"; Home and "Z" give "Zb".
  - *t5_classic* (`classic` = 1, the t2 script): no typing. K is Cross on the selected Done, and the save holds
    "PLAYER 1", as the pad route does.
  - *Identity.* A pad-only entry (Left, Cross, Up, Cross, L1, Cross, R1, Cross, Start: "loOO") and a race (K3's
    id_r): 14 frames, byte-identical to the fork before the round.

### Paste and the keyboard's rules (round H7)
- **Paste:** while the PC keyboard types into the game's on-screen keyboard, Ctrl+V and Shift+Insert type the
  clipboard's first line (trimmed, cut to the room left) through the box's own filter (`PlatTextPaste`,
  host/plat/textinput.c); a pad's Square on the keyboard does the same (hook `keyboard_input` in
  cKeyboardPopup::onInputBegin, pc/textentry.cpp; Square is free there outside the PS2's online path, where it opened
  the keyboard's help). Off with `keyboard_typing = 0` (classic).
- A small letter types its capital in a box that takes capitals only; characters the box refuses are noted
  (`PlatTextTakeRefused`) for a keyboard's rules (`PcTextEntryRules`: capitals only with L1 / R1 held back, and a reason
  in the title with the error sound for named characters; the hub's lobby code: HUB.md 22.5).
- The clipboard: `PlatClipboardSet` / `PlatClipboardGet` (SDL3; none on the Linux host). Tests: `SSX3_CLIPBOARD=TEXT`
  stands in for it (a test never touches the player's clipboard); `SSX3_TEXT_SCRIPT` takes `ctrl+KEY` / `shift+KEY`.

## Controllers (round C5)

The controllers core of the controls revamp (CONTROLS.md 6 and 10; the screen is round C6's). The model is
`pc/controls/devices.c` (pure C, no SDL: the registry, the assignment, the duplicates, the stick and trigger functions,
controllers.ini's text); `host/plat/input.c` owns one under a spinlock and feeds it from the pads thread.

- **Identity.** `VID:PID:serial` when SDL gives a serial (once the pad is open), else `VID:PID:name`; identical
  serial-less pads get `#2`, `#3` by connection order (the first free number: a pad back after a disconnect takes its
  own again).
- **controllers.ini** beside settings.ini (the save folder; `SSX3_SETTINGS` moves both): `[keyboard] player` and a
  section per controller the game keeps settings for (`[controller 054C:0CE6:<serial>]`: name, player, layout,
  vibration, prompts, stick_response, ls_deadzone, rs_deadzone, stick_outer, l2_press, r2_press, trigger_release,
  trigger_mode, twin, used). Press points and the release are 255ths (30 = 12 %, today's dead zone); dead zones and
  the outer edge percent. A controller seen for the first time has the defaults and is not written until something
  about it changes. Main writes the file (whole, atomically) after a change. With `classic = 1` the file is not
  read, nothing is written, and every controller is Auto with the defaults.
- **Assignment** (CONTROLS.md 6.3): input.c's pads thread tells the model each poll's input per pad (a button
  pressed, a stick or trigger crossing half way, any activity past 25 %); the model decides. Decisions that depend on
  another pad (a takeover, Player 2's "alone") wait 25 ms (`kPcDevWindowMs`) so a duplicate's lagging press is seen
  first: a takeover is dropped when the active pad moved in that window, Player 2 when player 1's pad pressed within
  25 ms either side. Multi Play: entered when the main menu's Multi Play row is chosen (hook main_menu_select), left
  when the main menu shows again with no choice made (hook main_menu_online, each frame); pc/controls/players.cpp.
- **The layout per controller** (rule 8): at each event's start (hook game_start, before `cAI::InitPlayers` reads
  it) each human's cControlMap and vibration flag come from the controller driving its pad (its port's active
  gamepad, else the one that drove it last), held for the event. Round C6: the keyboard counts as a controller here:
  when it plays the port and was used there last (or no gamepad drives it), the human gets the keyboard's layout
  (not set yet: the game's row, then kept); log `event start: human 1 (pad 1) plays the keyboard: layout Pro`. Not in
  a descriptor race (online: the descriptor's) nor with classic. Migration: a controller first seen takes its player's rows from the game's save once.
- **Duplicates** (6.5): the same serial on two devices (at once), or button presses (by position) within 25 ms of
  each other 6 times in a row with no press on either alone. The virtual one is kept (SDL's virtual flag, Valve's VID
  28DE, a Steam handle, or an Xbox pad on XInput beside a Switch / PlayStation pad on another back end), else the
  earlier; the other is closed, its player handed to the kept one, the pair remembered (`twin`, `used = twin`), and a
  notice is due once: the Controls page asks "X is also seen as Y (another program). Using Y. Swap?" when it opens.
  At the next start the closed one is not opened while its twin is open (and opens when the twin goes).
- **Ignored**: never opened. Before SDL opens a pad the model is asked (VID, PID, name): declined when every known
  controller of that model is Ignored and none is known by serial; a pad known by serial is opened, its serial read,
  and closed again at once when that identity is Ignored. SDL's `SDL_GAMECONTROLLER_IGNORE_DEVICES` gets the VID / PID
  pairs whose every known controller is Ignored and known by name (none of them `#n`), at start. Declined pads are
  asked again whenever the model changes (a setting, a twin gone, a Swap).
- **SDL hints** at start (settings.ini [pad]): `pad_enhanced_reports = auto` (SDL's default is 1, which switches
  PlayStation and Switch pads to their enhanced reports and breaks DirectInput for other programs), `pad_switch_driver
  = off` (SDL's HIDAPI Switch driver not used), `pad_backends = wgi, rawinput` (those back ends on), and
  `pad_takeover_ms`.
- **API** (host/plat/input.h, for the Controls page and C6): PlatInputControllers (the list), PlatInputControllerGet /
  Set / Swap / Forget / Identify (rumble and a blinking light for 1 s), PlatInputPlayerController,
  PlatInputControllerAdopt, PlatInputControllerNotice, PlatInputSetMultiPlay.
- **The Controls page** (round C6): the Controllers tab and each controller's page (CONTROLS.md 10.4) edit
  controllers.ini through this API; C5's interim Vibration / Controller 1P / 2P rows are gone.
- **The page's hold** (round C6, `PlatInputControllerHold(id, mode)`): while a controller's page shows Dead zones
  (`kPlatHoldSticks`) its sticks and triggers reach no one (no menu moves while testing them; its buttons still
  navigate); on Test (`kPlatHoldAll`) nothing of it reaches anyone, it claims no player and gets no game rumble. When
  the hold ends or moves, the controller stays idle until all its inputs are at rest (no press carried over).
  `PlatInputControllerRaw` reads its raw state, `PlatInputPadValues` the 24 values a raw state gives (bindings and
  sticks as the game would get them), `PlatInputControllerBuzz(id, percent)` a 0.5 s test buzz, and
  `PlatInputKeyboardPlayer` / `PlatInputSetKeyboardPlayer` the keyboard's player and `PlatInputKeyboardLayout` /
  `PlatInputSetKeyboardLayout` its layout (controllers.ini `[keyboard]` player, layout; the keyboard's page).
  `sPlatController` gained `vid`, `pid`.
- **Log lines** (`[input]`): `controller "<id>": <name>, <back end>, wired / wireless`, `player 1: "<id>" (the first
  input)`, `... ("<id>" was idle for 1000 ms)`, `player 2: "<id>" (a press alone, in Multi Play)`, `controllers "<a>"
  and "<b>" are one controller (6 presses in step | one serial): "<kept>" used, the other closed`, `controller ... not
  opened: set to Ignored`, `Multi Play entered / left`, `event start: human 1 (pad 1) plays "<id>": layout ...`.
- **Tests**: `tools/pc/devices_selftest.sh [--win32]` (81 checks: the PS2 curve against the game's formula for all 256
  raw steps and every SDL value, Radial and Threshold against the code they replaced bit for bit, the assignment rules,
  duplicates by serial and by presses, the known pair at the next start, Swap, Ignored and the hint, identities, the
  migration, controllers.ini's round trip). Round C5's scratch pads test linked input.c with SDL3 virtual gamepads on
  Windows (every real back end off; `SSX3_PAD_VIRTUAL_AS_REAL=1`): a twin in step closed and the virtual one kept,
  its press reaching nobody, a takeover after idle, two fixed to one player, Ignored closed and not opened again when
  re-attached, controllers.ini's sections (20 checks).
