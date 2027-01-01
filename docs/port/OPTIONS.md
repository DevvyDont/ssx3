<!-- Published copy of the working note port/OPTIONS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PC options menu: Graphics Options (spec, approved by the user 2026-12-04)

The user asked for the graphics settings a modern PC game has, changeable in real time from the game's own
menus without editing settings.ini or restarting. This file is the approved draft; rounds O1 (the menu) and O2 (the
settings behind it) implement it.

## Shape

- The Options list becomes: **Graphics Options** (new, first), Game Options, Sound Options, **Controls** (the PS2's
  Controller Settings with the PC's rows and tabs; round K2, INPUT.md "The Controls page"), Save/Load, Enter Cheat,
  Credits, DONE. The PS2's **HUD Options** entry is removed; its items move into Graphics
  Options' Interface tab.
- Graphics Options is a native screen in the game's own style (its list widget, font, orange highlight bar, the help
  line at the bottom saying what the focused row does), not a host-drawn overlay.
- Four tabs, switched with L1 / R1: **Display, Quality, Frame Rate, Interface**, shown as a tab strip above the rows
  (the L1 / R1 pictures, every tab's name, the active one highlighted; round O3). Up / down moves, left / right
  changes a value, rows read "Label: Value" like the game's own option rows.
- Changes are staged, not applied (user, 2026-12-04, round O3): left / right changes only the shown value, and the
  row is drawn in the focus bar's orange. Square ("Apply changes" in the button help, shown only while changes are
  staged; round K2 moved it from cross, the same on both PC pages) applies them all and writes settings.ini
  (PlatSettingSet). Cross only selects (Controls: rebind, Restore defaults). Back with staged changes asks "Apply changes?": yes applies, then
  leaves; no drops them and leaves; back stays in the menu. Exception: the HD texture pack applies at the next load.
  When display rows (window mode, resolution, refresh rate, monitor) were applied, "Keep these settings?" follows
  and reverts them all after 15 s unless confirmed.
- Settings that only change the picture are display options (no `classic` effect). Settings that change the game
  (field of view: the game's camera; PS2 30 fps sections) live in pc/ and honour `classic` (pc/README.md).

## Display

| Row | Values (default first or marked) | Key | Notes |
|---|---|---|---|
| Window mode | Windowed / **Borderless** / Exclusive fullscreen | `window_mode` (new; `fullscreen = 1` reads as borderless) | Exclusive changes the display mode; the GPU driver (e.g. NVIDIA Control Panel's scaling) then decides black bars vs stretched, as in most games |
| Resolution | exclusive: every mode the monitor offers (2560x1440, 1920x1080, 1680x1050, 1440x1080, 1280x960 ...); windowed: size presets; borderless: the monitor's size (fixed) | `window_width` / `window_height`, `fullscreen_mode` (new) | |
| Refresh rate | exclusive only: **monitor max** / the mode's other rates | in `fullscreen_mode` | |
| Monitor | 1, 2 ... (only with several) | `monitor` (new) | |
| Aspect ratio | **Dynamic** (the window's / the exclusive mode's shape: 1440x1080 renders 4:3) / 4:3 / 16:9 / 16:10 / 21:9 / 32:9 | `aspect` | |
| Aspect scaling | **Black bars** / Stretched | `aspect_scaling` (new) | windowed / borderless with a fixed ratio (stretched-res without a mode change) |
| Field of view | the game's slider (round F2): the horizontal angle at the picture's shape, "103 (Default)" at 16:9, about 60 to 130 | `fov_vertical` (pc/; older files: `fov`) | the game's camera; classic = PS2; check the game's visibility culling covers a wider view (no pop-in at the edges) |
| Widescreen 3D | **On** / Races only / Off (4:3) | `widescreen` | |
| Cutscene letterbox | **Auto** / Off / PS2 | `cutscene_letterbox` (auto / 0 / 1; round W1) | Auto: the PS2's letterbox only with Widescreen 3D off (round O3 added the row) |
| Brightness | slider 0-100, **50 = PS2** | `brightness` (new) | replaces the PS2's TV calibration |

## Quality

| Row | Values | Key | Notes |
|---|---|---|---|
| Upscaling | **Off** / TAA / DLSS / FSR 1 | `upscaling` (round D2, AA.md) | DLSS listed only when the helper says it is available; else the help line says why ("DLSS: needs an NVIDIA RTX GPU.") |
| Upscaling quality | **Auto** / Quality / Balanced / Performance / Ultra Performance | `upscaling_quality` (round D2) | 67 / 58 / 50 / 33% of the picture (DLSS's modes); Auto by the picture's size (NVIDIA's table). Greyed with Upscaling off |
| Render resolution | 50% ... **100%** ... 200% of the window | `render_resolution` (new, percent; `render_scale` kept for compatibility) | greyed while Upscaling is on or with DLAA (round D2) |
| Anti-aliasing | Off / FXAA / MSAA 2x / **MSAA 4x** / MSAA 8x / TAA / DLAA | `antialiasing` (round A1, AA.md; off and MSAA also write `msaa`) | round D2: DLAA as DLSS; greyed under TAA / DLSS upscaling; under FSR 1 only Off / FXAA count (MSAA, TAA: FXAA) |
| Sharpening | **Auto** / Off / Low / Medium / High | `sharpening` (round D2) | FSR 1's RCAS after TAA, DLAA or upscaling; Auto: AMD's default (High) with FSR 1, else off |
| DLSS preset | **Recommended** / Preset J / K / L / M | `dlss_preset` (round D2) | active with DLSS or DLAA |
| Texture filtering | Bilinear / Trilinear / Anisotropic 2x, **4x**, 8x, 16x | `anisotropy` (bilinear, trilinear, 2..16) | |
| Shadow quality | Low (PS2) / Medium / **High** / Ultra | `shadow_scale` 1..4 | |
| Trail effects (no help line) | Off / **On** | `trail_effects` | |
| HD texture pack | **On** / Off | `texture_pack` | applies at the next load |

## Frame Rate

| Row | Values | Key | Notes |
|---|---|---|---|
| Frame rate limit | **60 (PS2)** / 120 / 144 / 165 / 240 / 360 / Unlimited / Custom | `fps` | races and gameplay |
| Menu frame rate limit | **Monitor refresh** (the current display's rate) / 60 / 120 / 144 / Unlimited | `menu_fps` (new) | the front end and the pause menu |
| V-Sync | **On** / Off | `vsync` | |
| Frame smoothing | **On** / Off | `frame_smoothing` (new; today SSX3_PACE_FX / the pacer) | the blending between game ticks above 60 fps |
| PS2 30 fps sections | **Removed** / Classic | `ps2_30fps_lock` (pc/) | Metro City's heavy area, split screen |
| Background frame rate | **30** / Same / Unlimited | `background_fps` (new) | when the window isn't focused |

## Interface

| Row | Values | Key |
|---|---|---|
| (the PS2's HUD Options items, first, as the game defines them; stored where the game stores them) | | |
| HUD layout | **Anchored** / 4:3 / Stretched | `ui` |
| HUD width on ultrawide | 16:9 / **21:9** / Full width | `ui_width` |
| Full-screen images | Centred / **Extended** / Stretched | `ui_images` |
| Performance overlay | **Off** / On | `perf_overlay` (moved here from Game Options) |
| Overlay items | FPS, Frame time, CPU, GPU, Latency (each on / off) | `perf_overlay_items` |
| Overlay: Ping, Jitter, Packet loss, Input lead, Rollback, Server tick, Connection (round N3E; each on / off; round N3G: on the overlay's row, a second row only when it does not fit) | **On** | `perf_overlay_items` |

Round N3E (docs/online/SESSION.md §14.4): the network rows are drawn only in an online race (a started client),
as a second overlay row under the first; offline the overlay is as before. Ping: the mean round trip of the last 16
clock samples; Jitter: their mean change; Packet loss: in / out over the last 0.5 s; Input lead: how early our inputs
reach the server; Rollback: re-simulated ticks a second and the deepest rollback; Server tick: the server's tick now
and how far ahead of it the client runs; Connection: Player / Catch-up / Watch / Hold (any but Player in the
warning colour). A
settings.ini still holding the old default item list gets the new default (the rows on) for that run.

Round S11: `ui_stretch` (the stretch spots: title, title:cover, snow; S12 femenu, S13 / S13b pause, on by default;
SETTINGS.md) has no row. It is a list of the
user's picks, which one cycling row cannot show cleanly; settings.ini only.

Game Options' row 4 (P1's "Performance overlay", the PS2's Video Calibration) becomes **Intro movies: On / Off**
(`intro_movies`), and the row above it (the PS2's Screen Position) **Subtle monster tricks: On / Off**
(`subtle_monster_tricks`, off by default; the section "Round MT").

## Implemented (round O2, 2026-12-04: the settings; round O1: the screens)

- The rows' settings: host/plat/gfxsettings.h (`PlatGfxChoices` / `PlatGfxValue` / `PlatGfxSet` per row,
  `PlatGfxDisplayBegin` / `Confirm` / `Revert` for "Keep these settings?"), over plat/settings' change appliers.
  Every row applies at the next frame (SETTINGS.md "Live changes"); `texture_pack` at the next load, `intro_movies`
  at the next start. Checked on hidden Windows runs that change each key mid-race with the console's `set`.
- Window mode: SDL3. Exclusive = `SDL_SetWindowFullscreenMode` with the mode `fullscreen_mode` names among
  `SDL_GetFullscreenDisplayModes` of the chosen monitor (the size in pixels, the nearest refresh, or the size's
  highest), then `SDL_SetWindowFullscreen`; borderless = the same with no mode. Hidden windows cannot show it:
  play/ssx3_modetest.bat runs every mode visibly.
- Choices made: Menu frame rate limit caps at no more than Frame rate limit (with 60 (PS2) everything stays 60);
  "gameplay" is a frame with race views and the game's pause flags clear (`cPauseState_Flags` 0). Background frame
  rate under 60 draws every Nth tick. Field of view scales the host projection of the riding camera only (pc/fov.cpp;
  round W1: not cut scenes, replays or the results); culling follows, no pop-in at +30. Round J2: the immediate draws'
  screen matrix takes the same factor (before, board trails and particles sat off the scene at fov not 0; FRAMERATE.md
  §10.6). Hidden and `SSX3_WINDOW` test runs stay windowed.

## Left out (decided)

- A low-latency (extrapolating) pacing mode: the user declined (TELEMETRY.md, "Input latency: decision").
- `track_translucency` (round T5F13: how imported tracks draw their see-through pieces, SETTINGS.md): settings.ini
  only. The menu has no track-look row; one can join the Quality tab if the user wants it there.

## Implemented: the menu (round O1, 2026-12-04)

**The Options list** (cFEStateOptions, the screen "18options": texts "1".."8" in a menu, one help text each in the
"Help Text" group, each entry's state id in its misc data). Hook `options_screen` (onCreateScreen's end,
pc/options.cpp): entries "2".."4" take the names and help lines of the old "1".."3" by the game's own string ids
(so they stay localized) and their state ids (28 Game, 29 Sound, 31 Controller); entry "1" reads "Graphics Options".
HUD Options (the old "4", state 30) is no longer reachable from the list. Hook `options_select` (PC_HOOK_HANDLED,
first in onWidgetEvent's kONNEXT) pushes the Graphics Options state for "1". Coming back selects the entry the
front end remembers by index (gFlowState), so Graphics Options is selected again.

**Graphics Options** (pc/graphicsoptions.cpp, `cPCStateGraphicsOptions : cFEState`). The screen is the game's
Custom Rules screen, "11my_rules" (cFEStateRuleSelect's): a menu of eleven pairs "0".."9", "a" (a name text "Nt" and a
value list box "Nb" with arrows), one help text ("rule help"), the title ("Title"), the button help. Every widget,
font, colour, sound and animation is the game's; only the texts are the PC's, and they live in this state's own
instance of the screen (the real Custom Rules screen is built afresh from the disc's data each time). The state's id
is HUD Options' (30), so cFECustom::getPrevState returns to the Options list.
- Row "0" is the tab row: Display, Quality, Frame Rate, Interface. L1 / R1 switch tabs from any row (onInputBegin),
  left / right on the tab row too. Rows "1".."a" are the tab's settings (at most 10: Interface); unused rows are
  hidden. The menu is scrollable (setScrollableMenu) only so that the state answers kISHIGHLIGHTABLE per row: greyed
  rows (PlatGfxRowActive 0) are skipped and drawn in the game's static colour, as Custom Rules greys a conflicting
  rule (updateMenuColor).
- A value list box holds a window of up to three choices: the previous, the current, the next (entry data -1 / 0 /
  +1). Left / right is the list box's own input (its arrow animation and sound); the kONCHANGE that follows applies
  the neighbour (PlatGfxSet: at once, written to settings.ini) and rebuilds every row of the tab, since a change can
  grey others out or change their choices (window mode: resolution, refresh rate). So sliders (field of view,
  brightness: PlatGfxRange) and long mode lists need no more than the list box's 32 entries.
- Choice labels come from PlatGfxChoices; "On", "Off", "Yes", "No" use the game's kT_CMNOn / Off / Yes / No, so they
  follow the game's language. A value shows about 11 characters: on the focused row it sits between the list box's
  arrows (arrw_left / arrw_right, moved 8 units apart by the menu: the focus bar hides the dashed line the left one
  now crosses; about 165 of 1280 pixels before); a longer one runs under them. So O1 shortened O2's labels
  (host/plat/gfxsettings.c): "Exclusive" (window mode), "1920x1080" (resolution), "Max 240 Hz" (refresh), "Monitor
  240" (menu frame rate), "Aniso 16x" (texture filtering), monitor names cut to 8 characters. A hand-set value
  ("N (custom)") longer than 11 characters shows the value alone, and the help line adds "A value set in
  settings.ini." Row names, the other values and the help lines are English ASCII (not in the game's
  text tables). Help lines are word-wrapped to the help text's width (cUIText::setUnicodeStringWrap).
- The button help: the cross ("Enter game") and square ("Options") lines and icons are hidden; the triangle
  ("Previous") stays. Square returns as "Apply changes" while changes are staged, cross as "Select" on a row that
  has an action (Controls only). Back submits the option interface (as HUD Options' back did) and returns to the Options list.

**Keep these settings?** Display rows (PlatGfxIsDisplayRow: window mode, resolution, refresh rate, monitor) call
PlatGfxDisplayBegin, PlatGfxSet, then push the game's yes / no popup (cFEPopupOptionReset, "111resetopts", the one the
Options list asks "save your options?" with), subclassed as cPCPopupKeepDisplay: its text counts down ("Keep these
settings? Reverting in N s.", host wall clock), "No" is focused, and at 0 it does what pressing "No" does (the popup's
answer, then the item's select animation, which is what lets a popup finish closing: cUIState::onLoseTransition
waits for it). The owner's onPopupEvent then calls PlatGfxDisplayConfirm (yes) or PlatGfxDisplayRevert.

**HUD Options' setting** is the Interface tab's first row, "HUD: Full / Minimal / None" (the game's kT_CMNHUD* texts,
the pause menu's), stored where the PS2 stored it, tBEOptionDB::iHUDDetail, with cFEStateOptions_hudChangedFlag set
(so leaving the Options list asks to save the options, as after HUD Options) and the option interface submitted on
back. The PS2 screen's "Reset options" (square) is not carried over.

**Game Options' entry "7"** is "Intro movies: On / Off" (`intro_movies`, PlatGfxSet), with its help line replaced
("Play the EA and SSX 3 movies when the game starts."; P1's open item).

**Settings layer.** The menu is built on round O2's host/plat/gfxsettings.h (PlatGfxChoices / ChoiceIndex / Value /
Range / Set / RowActive / IsDisplayRow / Display*). Sliders come from PlatGfxRange (field of view -10..30 in 1,
brightness 0..100 in 5), labelled "PS2" / "+N" and "N" / "50 (PS2)". O2's help notes are in the rows' help lines:
the texture pack applies at the next load, the intro movies at the next start, the menu frame rate only lowers it.

**Evidence** (scratch o1/runs; Windows, hidden, audio null, real-FE pad routes):
- g1, g2e: the Options list without HUD Options; Graphics Options' four tabs; a display change shows the popup, the
  timeout and "No" both log "display settings reverted".
- hnone / hfull (two runs, the same route; Interface > HUD set to None, or to Minimal and back to Full): leaving the
  Options list asks "Would you like to save your Options?"; on the race route the real My Rules screen shows its own
  title, rows (Continue, Super AI, AI Headstart ...), values and button help (frame 4500); at frame 7000 of the race
  the None run has no HUD and the Full run has it.
- t169 / t219 (fork f7777f42 with O2's real layer; 1280 x 720 and 2560 x 1080): each tab, then Interface >
  Performance overlay > right: the overlay is on screen at once and settings.ini has `perf_overlay = 1`.
- l169 (a hand-set fps and resolution: "100 (custom)" with its help note, "1000x750" without the suffix) and n169 /
  n43 (1280 x 720 and 1000 x 750, 4:3): the longest labels focused (1920x1080, Aniso 16x after a change, Monitor 240,
  Full width) between the arrows; the 9-character ones touch the arrows' tips but stay readable.

## Round O3 (2026-12-04): the tab strip, staged changes, wrapping lists

**Value lists wrap** (O3_01, the play-test report that Windowed was gone). A value list box holds the current choice and its two
neighbours, and the game's list box wraps. O1's neighbours stopped at the list's ends, so a press past an end wrapped
inside the window and went back the other way: pressing right cycled Borderless / Exclusive and never reached
Windowed. Now a list's neighbours are the wrapped ones (Windowed shows Exclusive on its left), so both directions go
through every choice. A slider (field of view, brightness) does not wrap: the box stops at the ends.

**The tab strip** (O3_02). The tabs are no longer a row: rows "0".."a" are all settings (up to 11 per tab). The
strip is made at runtime from the screen's own object records (cUIScreen::createObjectByStruct, added to the root
group, so the game draws, updates and deletes it with the screen):
- The names are copies of a row's name text ("0t"): the rows' font and scale. Active is white, the others the rows'
  dark brown.
- The highlight is a copy of the focus bar ("hl", a filled 4-vertex cUIVector). It takes the bar's vertex colours
  each frame, and it slides to a new tab in 0.12 s of wall time (ease-out).
- L1 / R1 are copies of the button help's triangle icon showing the FE texture bank's elements 0x699f2 / 0x69a51:
  what the help popup's "ps2l1" / "ps2r1" icons show ("help_popup" screen data, refpack-packed: unpacksizez /
  unpack).
- The strip stands on the screen's dashed rule line (group 0x05c5de78), centred on it. The column line (group
  0x0e75f658) is clipped so it starts under the rule instead of crossing the strip.
- The layout runs in onPreRender2D, which also runs during transitions (onUpdate does not): the strip takes the rows'
  fade-in alpha, and the active name turns white as the focus bar appears. The exit is the front end's whole-screen
  fade. Each tab keeps its focused row. Checked at 16:9, 21:9 (2560 x 1080) and 4:3 (1000 x 750).

**Staged changes** (O3_03; the user's request, the Shape bullet above). host/plat/gfxsettings.c gained a staging
layer:
- PlatGfxStage is PlatGfxSet with its key writes (Store) going to a staged overlay.
- With PlatGfxStagedView on, the layer's reads (Get / GetInt in place of PlatSetting / PlatSettingInt) answer from
  the overlay. So PlatGfxValue / Choices / RowActive show the staged state: after a staged Borderless, Resolution is
  greyed at the monitor's size.
- PlatGfxCommit stores every staged key for real. When display keys are among them, it first calls
  PlatGfxDisplayBegin, so keep / revert covers all of them.
- PlatGfxDiscard drops the overlay. PlatGfxRowStaged compares a row's staged and real values (the menu's marking).
- PlatGfxSet (the console's `set`) is unchanged.

The HUD detail is staged by the menu, and the HUD changed flag is set only when it is applied. Marked rows: the
name and value in the focus bar's orange, or pale gold on the focused row. The button help's square line ("Options" on
Custom Rules) reads "Apply changes" while changes are staged (round K2; O3 had it on cross). "Apply changes?" is the same yes / no popup as
"Keep these settings?" (cPCPopupYesNo); triangle on it closes it as "no" does, marked as a back. A decision made in a
popup is carried out at the menu's next update, since a state cannot be pushed while a popup closes. The leave goes
through the menu's own back path (the selected row's back animation, which the state's exit waits for).

**Cutscene letterbox** (O3_04): Display row "Cutscene letterbox: Auto / Off / PS2" (`cutscene_letterbox`, round W1's
key), staged like the others.

**Evidence** (scratch o3/runs; Windows, hidden, audio null):
- s2 / a2560x1080 / a1000x750: the strip on each tab, mid-slide, enter and exit.
- ra: two rows staged across tabs (marked), back -> "Apply changes?" -> back (stays), back -> No -> leaves; settings.ini
  unchanged.
- rb: No leaves to the Options list, and opening the menu again shows nothing staged.
- rc: Borderless staged (Resolution follows) plus HUD staged, then cross (square since round K2): "Keep these settings?" over the strip, Yes;
  settings.ini gains `window_mode = borderless` only at the keep. Then HUD staged, back -> Yes: applied, back on the
  Options list.

## The shared base (round K2)

Graphics Options and Controls are both `cPCStateTabbedMenu` (pc/optionsmenu.h / .cpp): the screen, the tab strip,
the scrolling, the value windows, the staged marking, the button help and both popups live there; a page supplies
its tabs and rows (count, name, choices, staged, change, help), its staging (pending, commit, discard, submit) and
optionally keep / revert (Graphics Options' display rows), selectable rows and a busy state (Controls' capture).
More rows than the screen's eleven scroll with the game's own scrolling (`cUIMenu::setScrollableMenu`, refilled on
kSCROLLUPDATE, as Custom Rules scrolls its rules). Graphics Options' behaviour is unchanged apart from the apply
button (square). A page can draw over its rows after the screen: `offset()` (round K3) gives the scroll offset, so
screen row i ("0" .. "a") shows the tab's row offset() + i (Controls draws its binding rows' icons so, INPUT.md
"The Controls page").

## Round F2 (2026-12-04): the field of view as the real angle, the game's slider

The user: FOV as the true angle, not a modifier (50 the default, then plain numbers), on the volume sliders' widget with the number shown.

**The angle.** The riding camera is the chase camera's DEFAULT_3 algorithm: retail's
cChaseCameraController::processInput asks for type 61 every frame, so the PS2 has no other camera choice. Its view
is constant. updateFOVWithSpeed runs with speed scalar 0, boost scalar 1 and base 0.9599078 * pi/4, so the view does
not change with speed, boost, tricks or air. That is a half angle of 43.2 degrees across the 4:3 picture: 86.4
horizontal and 70.3 vertical. Other riding cameras blend in by their lens weights: look-back and mid-right 77.1
(4:3 horizontal), mid-left 89.3, the volume cameras DEFAULT_2 / DEFAULT_4 86.9, direction 87.4, and the bounded
trigger cameras their own FieldOfView.

**What the row shows.** The horizontal angle at the race picture's shape, which Hor+ widens. The shape is the
`aspect` setting's, else the window's, and 4:3 with Widescreen 3D off. The default reads 86 at 4:3, 97 at 16:10,
103 at 16:9, 118 at 2560 x 1080 and 136 at 32:9. The choices are the whole degrees, step 1. The PS2's view takes the
place of its own rounded degree as "N (Default)". The font has no degree sign (it draws a box), so there is none.

**Storage.** `fov_vertical` holds the vertical angle (36 to 101; empty for the PS2's), so a window resize keeps the
view, and the shown number follows the window. The range shows 60 to 130 at 16:9; 101 holds the old maximum (+30).
The older `fov` offset is read exactly while `fov_vertical` is empty. The row's first write stores `fov_vertical`
and sets `fov` to 0 (the render_scale pattern). pc/fov.cpp keeps W1's method: the 4:3 horizontal angle the setting
gives, less the PS2's, is added to every riding camera's view, so the default camera shows exactly the set angle and
the others keep their relation to it. Only riding is affected (W1), and classic = 1 gives the PS2's.

**The slider.** It is Sound Options' widget ("141advsettings": cUISlider "2sl" .. "4sl"). Its bar and knob are the FE
texture bank's elements 0x07a2fac2 (160 x 18) and 0x07bbb1e8 (18 x 15, 2 below the bar's top), drawn by
cUISlider::render2D. pc/optionsmenu gains a row kind for it (rowSlider): a slider per screen row, with a 56-unit bar
after the left value arrow and the row's list box after it, left-aligned. The list box keeps the input (left / right,
held repeat, the staged colour, greying), and its label is the number. A page can move the value column left
(valueShift). Graphics Options moves it 88 units, so "103 (Default)" fits beside the bar. The longest name ("HUD
width on ultrawide", 214 units) still clears the focus bar. The keyframes place the rows' objects, so the shift and
the sliders are laid out each frame (layoutColumns follows the keyframed x). Brightness and Render resolution are
sliders too. Controls is unchanged: its frames are byte-identical.

**Layouts tried** (frame sheets in the round's report). (a) The chosen one: the column moved 88, full-size
"N (Default)". (b) A 40-unit move with a smaller, dimmer "(Default)" after the number: cramped, and it runs under the
right arrow. A second line under the number does not fit: rows are 20 units and the text is 13.8 tall. (c) No move,
the number alone and "Default: N" in the help line: "50 (PS2)" then runs past the arrow.

## Round MT (2026-12-15): Subtle monster tricks (fork issue #86)

The play test of 0.8.0 asked for quieter monster tricks: their sound cut before the voice-over, and their words in the
overlay's font instead of the middle of the screen. One setting, **Subtle monster tricks: On / Off**
(`subtle_monster_tricks`, `[game]`, **off by default**; classic = 1 gives the PS2's), pc/monstertricks.cpp. Read again
when the settings change. Round MT put it in Graphics Options' Interface tab, on by default; the user moved it to the
game's own **Game Options, entry "6"** (the PS2's Screen Position, a TV's overscan offsets: no use on a PC; its popup
is no longer opened), off by default (2026-12-15, at landing; pc/options.cpp, beside entry "7"'s Intro movies). Its
help line, "Quieter monster tricks: no voice-over or banner.", goes into the screen's "5 help text": the disc's screen
shows that text while entry "6" has focus (found by labelling each help text; "6 help text" is never shown).

**What a monster trick does on the PS2** (a local human rider's, `cRiderMetrix::LandedMonsterCombo`; the AI's and
the other humans' show nothing):
- the picture: the HUD's fx 50 (1.5 s) sets `f88` = 5, and `cOVStateHUD1P::onRender2D` case 0x32 draws the HUD bank's
  icon 24, the orange "MONSTER TRICK" bitmap, at element 0x4C (320, 190: the screen's upper middle) while it lasts;
- the trick's name (fx 0: "Da Housecat" and the like) stays where every trick's name is: `renderMultiText` in the FE
  font (`mpFEFont`) at element 0x1D (320, 450, scale 0.7, yellow, bottom pivot), the overlay the issue means;
- the sound: `cSSXAudio::SpeakArcadeUberMilestone(8)`, speech event 8499, AUDIO.md "A monster trick's speech". No
  slow motion, camera change or music change.

**With the row on** (round AU2's version, the user's tweaks of 2026-12-15 to round MT's; the hooks
`monster_trick_hud`, `trick_name_hud`, `monster_speech`, `snd_update`, with `arcade_milestone` and `speech_play` as the
fallback; pc/hooks.tsv):
- nothing in the middle: neither the picture nor a "MONSTER TRICK" line (round MT drew one above the trick's name);
- the trick's name (a monster's, "Da Housecat" and the like) in the overlay at the bottom as before, its font, size
  and place unchanged, in the picture's orange in place of the overlay's yellow: the picture's letters are
  (218, 109, 16) (the HUD bank's atlas "UITPage", texture 1599, read from its upload), and the overlay shows its
  definition's colour at 204 of 255, so the name is drawn with (218, 109, 16) / 204. Measured on screen (software
  back end, frame 1580 of a forced monster trick): the PS2's picture letters (218, 109, 16), its yellow name
  (204, 204, 0); with the row on the name (218, 109, 16);
- the sound on a stream of its own (stream 1, which the game never makes), started in the tick the trick lands, never
  behind another line; at half the arcade announcer's level, faded (cubic) from 650 ms to silence at 940 ms (round
  MT: a 40 ms fade at 650 ms). AUDIO.md "The monster trick's sting on a stream of its own" has the method and the
  measurements.

**Round MT's version** (0.8.1): "MONSTER TRICK" drawn by the same `renderMultiText` with element 0x1D's definition one
line above the trick's name for the effect's 1.5 s; the speech on the speech system's stream, cut over 40 ms from
650 ms.

**The other reading.** "The overlay font that the monster trick overlay uses" could mean the HUD's big stroked
pop-out font (element 0x3A: KNOCKOUT, TIMES UP; RACE.md 13.3 names MONSTER TRICK there too, but the race HUD's
MONSTER TRICK is the bitmap): the words in that font, smaller and off the middle. The trick name's overlay fits the
issue's trick text away from the middle better, and is the quieter of the two.

**Presentation only.** Two lockstep Snow Jam races with monster tricks forced from race tick 1,400 (a diag patch,
not landed), the row off and on: every simulation column of the state hashes identical over 6,000 ticks (rand.bx,
the presentation stream, varies between two runs with the row off as well); the sync test (`SSX3_SYNCTEST=8`, every
second rollback mispredicted) across two forced monster tricks with the row on: 0 failures over 2,571 rollbacks, the
speech cut once per trick (the sound seam replays it once); the classic race identical at -O0 and -O2; the Snow Jam
loopback race (tools/online/track_check.sh --retail, the row on): 535 hashes checked, 0 bad. **Proof:** the round's
scratch backup, final/shots (the same monster trick before and after, video with sound, the Windows build at -O2;
the two runs' state hashes identical in every column).

**Round AU2's checks** (the same forced monster tricks, the row off and on): every simulation column of the state
hashes identical (1,420 rows); the sync test 0 failures over 2,571 rollbacks with the sting once per trick; the Snow
Jam loopback race with the row on 535 hashes, 0 bad; the classic race identical at -O0 and -O2. **Proof** (the
round's scratch backup, final/shots): the Windows build at -O2, the same monster trick off and on (videos with sound,
and one frame of each: the PS2's picture and yellow name above, the orange name alone below).

## Round SHF (2026-12-15): Music order (fork issue #95)

The user chose a **Music order** setting (2026-12-15), **Shuffle** by default: no song again until the rest of its
pool has played; **Classic**: the PS2's (any song but the current one). The rule, the proof and what it covers:
AUDIO.md "The music order"; the key: SETTINGS.md `music_order` (`[sound]`; `classic` = 1 gives Classic).

**Its row:** Sound Options' **entry "7"** ("141advsettings": the pair "7", its name text and the list "7lb"), the PS2's
voice chat switch ("EA SPORTS BIG Talk"), which the game shows only on its online path (`cFEStateNet_fePath`, never
online on the PC): offline it is hidden and static, so the row is free, as round MT took Game Options' entry "6".
pc/options.cpp, hooks `options_sound_screen` (onCreateScreen's end: the row shown and selectable, its name "Music
order" (the pair's entry text), its list Shuffle / Classic with the setting's value selected, its help line) and
`options_sound_change` (onWidgetEvent's kONCHANGE, first: "7lb" writes `music_order` at once with `PlatGfxSet`, and
returns 1 so the PS2's code, which would mark the sound options changed, is skipped). It applies at the next song's
pick. The online path keeps the PS2's row. "Reset options" (Square) leaves the music order as it is (the PS2's reset
sets the sound options' own fields; the row is a PC setting, like Game Options' PC rows).

**Its help line** ("Shuffle: no song again until the rest have played. Classic: the PS2's order.", two lines in the help
box, as the PS2's longer help lines; one line ran under the button help): the screen's help texts are the group "Help
text" (hash 03273174; its seven texts' names are not known), text i shown while entry i + 1 has focus (found by
labelling each text on screen). They are not shown by code: each entry's focus frame (its keyframer event 0, played by
`cUIMenu::setSelected`: frames 30, 35 .. 60 for entries 1-7) sets every help text's channels, alpha (channel 13) 255 for
its own entry's text and 0 for the others. The disc's frame 60 (entry "7") gives all seven 0: the PS2's voice chat row
has no help line. So the hook sets, in frame 60, that text's alpha to 255, gives the text that packet's channels at once
(its width 375 and scale 50 %), and sets its string with the game's own wrap at that width
(`cUIText::setUnicodeStringWrap`; all in `ShowHelpOnFocus`; the frames are the screen's data in memory: its own unpacked
copy, or the loaded file's, `cUIScreen::setData`). **Proof:** frames of the software back end (the round's scratch
backup, final/shots, not committed): the row, its values and its help line.
