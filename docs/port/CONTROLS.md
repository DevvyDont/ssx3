<!-- Published copy of the working note port/CONTROLS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Controls: bindings, menus, the keyboard Spin layer, the punch guard, the controllers screen

Status: **design v2 (rounds CT and CT2, 2026-12-20): approved. The user tried the prototype and asked for the full
implementation (2026-12-20): rounds C1 (section 12), C5 (10.1), C4 (10.2), C2 (12.1), C3 (10.3) and C6
(10.4) done: the revamp is built.**
Round CT (v1) designed the bindings, the menus, a keyboard layer, the punch guard and dead zones; the user answered
its questions; round CT2 folded the answers in, made the keyboard scheme one mode with an exact state machine,
redesigned the punch guard as context windows and added a controllers screen. A parallel round (CT-P) builds a dev
build of the keyboard scheme for the user to try (section 4.6). Today's input path: INPUT.md.

- Round CT's v1 (cited as "v1 section N"): `~/ssx-scratch-backup/ct/final/DESIGN.md`; round CT2's working copy of this
  design: `~/ssx-scratch-backup/ct2/final/DESIGN.md`.
- Mockups (self-contained HTML drawn from scratch, live where it helps; outside the repo):
  `~/ssx-scratch-backup/ct2/final/mockups/index.html`; generators in `~/ssx-scratch-backup/ct2/src/`.
- Marks: **[M]** measured, **[C]** read in our code or the disc's INPUT.MAP / INPUT2.MAP, **[U]** unconfirmed (SDL /
  Steam / tool behaviour, or untestable without the hardware). Code read at fork main aec2fe4c.
- The questions still open for the user: section 11.

## 1. How SSX 3 reads the pad (the facts the design rests on)

v1 section 1 stands (the 24 values, INPUT.MAP / INPUT2.MAP, the per-state commands, Default vs Pro). Added this round:

### 1.1 Who reads what, per control state [C]

`cPlayer::getControlCmd` (src/ai/rider.cpp) packs only the current control state's fields:

| Control state | Reads (INPUT.MAP statement) | Notes |
|---|---|---|
| CS_Cruise (0) | CruiseTurn = Turn, CruiseCrouch = MAX(DPadU, LStickU), CruiseBrake = MAX(DPadD, LStickD), JumpPressed / JumpHeld, Boost, Handplant, **AttackLeft = MAX(L1, L2), AttackRight = MAX(R1, R2)** (raw values), BoardPress | **On the ground the d-pad and the left stick steer alike** (Turn = MAX(DPadR, LStickR) - MAX(DPadL, LStickL)) |
| CS_BoardPress (1) | Jump, Boost, OllieHeld, RailBalance, CruiseTurn, BoardPress / Pivot | no attacks |
| CS_Prewind (2) | JumpHeld, BoostHeld, PrewindSpin = DPadR - DPadL, PrewindFlip = DPadU - DPadD, PrewindTurn = LStick (+-0.5), RailBalance | Pro: PrewindSpin / Flip = Turn / Tilt, PrewindTurn 0 |
| CS_Bump (3) | Boost, CruiseTurn, RailBalance | no jump, no attacks |
| CS_NaturalAir (4) | Handplant, **AttackLeft / Right**, GrabID (latch only), CruiseTurn, CruiseCrouch | d-pad and stick alike (Turn, MAX) |
| CS_Spin (5) | Spin / Flip = d-pad, AirAdjRotLR / FB = left stick, LateSpin (Pro: Cross), GrabID, Tweak, Handplant, BoardPress | Pro: Spin / Flip 0, AirAdjRot = Turn / Tilt |
| CS_Railslide (7), CS_UberGrind (12) | Jump, Boost, UberGrindID (L1 L2 R1 R2 .held), RailBalance = LStick, RailSpin = DPadR - DPadL | |
| CS_Handplant (11) | Handplant, HandplantBalance = LStick | no jump |
| CS_Wipeout (8) | Reset, Recover = Square.pressed | |
| CS_Gate (6), CS_FinishLine (10), CS_Reset (9), CS_Void (13) | (one analog value, or nothing) | |

**In Pro the d-pad and the left stick are alike everywhere the layer could matter** (Turn / Tilt in prewind, the air
and rails; Spin / Flip are 0). So the keyboard layer changes nothing for Pro players: Pro already prewinds and spins
with the stick (section 4.4).

### 1.2 The order inside a tick, and the transitions the layer and the guard key on [C]

`cAI::update` runs each pass over every rider: pass 2 (`cRider::updateSplit2`) is `getControlCmd` then the control
state's `update`; pass 5 (`updateSplit5`) steps the motion. So within tick T the **control update runs before the
motion step**:

- **Roll-off (natural air):** tick T: cruise update, then the motion step leaves the ground (MS_Air). Tick T+1: the
  cruise command is packed; `cCruiseControl::update` calls `checkAirMotion` -> CS_NaturalAir and **returns before
  `checkForPunch`**. Tick T+2: the first `cNaturalAirControl::update`: `gainFocus` set `IsPunchHeld = 1`, the first
  update sets `IsPunchHeld = (AttackLeft | AttackRight)` and, while held, `checkForPunch` plays the punch and **returns
  early: no grab, no switch to CS_Spin**. Once an attack is seen released, natural air never punches again.
- **Jump:** in cruise, `checkForPrewind(JumpHeld, JumpPressed)` runs **before** `checkForPunch`: a jump press the same
  tick wins. `cCruiseControl::gainFocus` and `cRailslideControl::gainFocus` zero `JumpHeldSec`, so **a jump held at a
  landing (or a rail touchdown) starts a prewind at the first update**. `cPrewindControl::update` on the release:
  snaps the wind-up, pops unless already airborne (a prewind carried over a lip takes off without a pop), sets MS_Air
  and **always** goes to CS_Spin. A reset during a prewind goes to CS_Reset.
- **Rails:** `cRailslideControl::update`: reset, `checkAirMotion` (off the rail into the air: CS_Spin when RailSpin is
  not 0, else CS_NaturalAir), `checkForPrewind` (a rail prewind: CS_Prewind with a rail mode), uber grind, then
  RailSpin (d-pad L-R in Default) **starts a rail spin at any tick it is not 0**.
- **Air:** CS_Spin after a prewind starts with `AirAdjState = kAS_Spin`: the stick also spins until it is let go for
  0.3 s; a d-pad input switches to kAS_AirAdj and spins by itself. A natural-air entry starts at kAS_None ->
  kAS_AirAdj: the stick only adjusts.
- **Punches** start only in `checkForPunch` from CS_Cruise and CS_NaturalAir (src/seg/seg_14B10.cpp,
  src/ai/ai.cpp). A punch can never start from a press made in the air after the first natural-air update.

### 1.3 When a pad line is made and when it is used [C]

- The vblank (`cSSXApp::timerCallback`) samples every pad into a 30-line ring (`cPadCache::cacheInput` ->
  `PlatInputSample`); each logic tick's `cSSXApp::preUpdate` takes **one** line (`nextInput`) into
  `cInputPad::update`. Online, the client reads `InputPads[0]` after that, quantises it and sends it
  (pc/net/netgame.cpp, netglue.cpp); the replay records the packed command (offline) or each slot's 24 values (online).
- In steady state the vblank sample for tick T+1 is taken after tick T finished, so `PlatInputSample` sees the state
  after T. But when vblanks are delivered late (a long frame: two samples back to back), a line is consumed one tick
  after it was made, and a filter that ran at sample time would see the rider one tick old [C from the ring; how
  often: to measure].
- **Design:** the layer and the guard run **at consume time**: one `PC_HOOK(pad_line, i, values)` in
  `cSSXApp::preUpdate` just before `cInputPad_update(InputPads[i], ...)`. `PlatInputSample` stores, per ring line and
  player, the sample without the keyboard's W A S D contribution plus the 5 key bits (W A S D, Space) and the
  attack inputs' raw levels; the hook runs the two state machines with the rider state after the last tick (exact,
  always) and writes the line. The filtered line is what `cInputPad` sees, so it is what the game, its replay and the
  online sender use. Rollback re-simulation feeds recorded samples and never runs the hook. Prototype (CT-P): sample
  time is fine; it logs how often a line is consumed late.
- **Rider state source:** `PC_HOOK(tick_end)` (exists: the end of each AI tick) publishes, for each rider a local pad
  drives (offline: player p's rider; online: the local slot's), its `ControlState`, `MotionState`, `RailslideMode` and
  the tick number. AI riders and other humans' riders are never filtered.

## 2. Gamepad bindings (v1 point 1, unchanged in substance)

The **Gamepad** tab binds all 24 PS2 values for every gamepad: the 12 buttons as today, plus Spin left / right,
Flip forward / back (the PS2 d-pad), Steer left / right, Crouch, Brake (the left stick), Nose press, Tail press,
Pivot left / right (the right stick). Sources: any button, trigger, d-pad direction or stick direction
(`-leftx +leftx -lefty +lefty -rightx +rightx -righty +righty`); the capture accepts the d-pad and stick directions;
an input another row has swaps with it (K2's rule). Defaults = the PS2 (each value from its own input). With Pro the
d-pad and stick rows read "Turn/spin left" ... (alike in Pro). Settings: `[pad] pad_dpad_*`, `pad_ls_*`, `pad_rs_*`
(12 new keys) beside today's 12. The bindings stay **shared by every gamepad** (question 2 asks about per-controller
bindings).

## 3. Menus (decided: option b)

- Menus always read the PS2 layout by position, whatever the in-game bindings: south select, north back, west
  option, east misc, shoulders tabs, d-pad and left stick move. **Menu back button: Triangle (PS2) / Circle**
  (`[input] menu_back = triangle | circle`; Circle swaps north and east in menus only). The values show the player's
  own icons.
- Keyboard menu keys (fixed): arrows and W A S D move, Enter and Space select, Esc and Backspace back, Q / E tabs,
  F option, R misc, Tab the PS2 Select.
- "A menu" = not gameplay: the host's own predicate (`GfxPaceSetGameplay(mRaceViews && cPauseState_Flags == 0)`,
  host/gfx/nullgraphicsman.cpp). Gameplay reads the bindings; the front end, the pause menu, results, the hub,
  popups, **the post-race replay viewer and the online replay viewer** read the menu layout.
- A button or key held across the switch stays idle until released (no jump on unpause; the Cross that chose
  Continue never jumps).
- Pre-race intros and NIS skips are gameplay (the player's own Cross; the prompt shows it). The online pause overlay
  reads the menu layout while the rider gets neutral input (as now).
- `classic = 1`: the PS2's own menus (Triangle back), the same.

## 4. The keyboard scheme (one combined mode)

### 4.1 The choice

`[input] keyboard_scheme = spin | classic` (default **spin**; `classic = 1` forces classic). One row on the Keyboard
tab: **Keyboard scheme: Spin layer / Classic**. Classic = today's K2 keys (arrows d-pad, W A S D stick, I J K L the
face buttons, Y U O P the shoulders), no layer. Spin layer = the keys below plus the layer. Restore defaults restores
the chosen scheme's keys; switching the scheme loads its keys (staged). No behaviour rows remain in the menu
(4.5 lists the settings.ini knobs kept for tuning).

### 4.2 Spin layer keys (every key rebindable)

| Hand | Keys | PS2 |
|---|---|---|
| left fingers | W A S D | left stick (steer, crouch, brake); **the d-pad while the layer is on** |
| left thumb | Space | Cross: jump, prewind (it also turns the layer on) |
| left pinky | Left Shift | Square: boost on the ground, tweak in the air |
| left | R | Select: reset |
| left | Esc | Start: pause (menus: back) |
| left | Q / E | L3 / R3 |
| right fingers | **J K L ;** | **L2 L1 R1 R2** (decided) |
| right | I / O | Circle (Default hand plant) / Triangle (Pro hand plant) |
| right | U / M, N / , | right stick up / down (nose / tail press), left / right (pivot) |
| right | arrows | the d-pad, always (bindable) |

The worst case (Space + a direction + four grabs + tweak) is 6 ordinary keys + Left Shift: inside 6KRO; the Keyboard
tab's Test keys shows what a given keyboard reports (v1 section 4, rollover).

### 4.3 The layer: an exact state machine

**Inputs per consumed line** (section 1.3): the key bits of W A S D and Space (the keys bound to the left stick's
four directions and to Cross), and the rider state S after the last tick: control state `cs`, motion state `ms`.
Derived:

- `air` = `ms == MS_Air` or `cs in {CS_Spin, CS_NaturalAir}`
- `jumpable` = `cs in {CS_Cruise, CS_BoardPress, CS_Railslide, CS_UberGrind, CS_Prewind}` or `air` (the states where
  Space is the game's jump, or where the layer is already on)
- `hardEnd` = `cs in {CS_Wipeout, CS_Reset, CS_FinishLine, CS_Gate, CS_Void}` or not gameplay (pause, menus)

**The layer's value** (`on`), evaluated every line, in this order:

1. `hardEnd` -> **off**; Space then counts again only after it is released (it is "spent").
2. `cs == CS_Prewind` or `air` -> **on** (the game itself is prewinding or airborne).
3. Space went down this line (and is not spent) and `jumpable` -> **on**. This bridges the tick between the press and
   the game's CS_Prewind.
4. `on` last line and Space held -> **on** (a jump held into a landing, or onto a rail, keeps it: the game prewinds at
   once there, 1.2).
5. otherwise **off**.

So the layer is on from the Space press through the prewind, the release, the take-off and the whole air time, and
goes off at the first line where the rider is back on the ground, a rail or a hand plant with Space up. **Between the
Space release and the take-off there is no off line**: at the release line the game is still CS_Prewind (rule 2),
the next line it is CS_Spin + MS_Air (rule 2).

**What W A S D send:** off -> their bound left-stick directions (steer, crouch, brake; rail and hand-plant balance).
On -> the d-pad (W up = flip forward, S down = flip back, A / D = spin; in a prewind, the wind-up). Opposite keys
cancel, as today. The arrows send the d-pad at all times.

**A key held across a transition** (each key remembers the meaning it was pressed with):

| Transition | A held W A S D key | Why |
|---|---|---|
| Space pressed (rule 3), on the ground or a rail | **switches to the d-pad at once** | holding D and then pressing Space winds a spin right (the user's idea) |
| Space pressed in the air | switches to the d-pad | Space always means "the keys are tricks now" |
| Take-off **without** Space (a lip, a rail's end, a bump into the air: rule 2 by `air`) | **keeps the stick until released**; new presses send the d-pad | the player was carving; in natural air the d-pad and stick steer alike (MAX), but a held S (brake) would otherwise become a back flip when natural air hands over to CS_Spin |
| The layer ends (landing, onto a rail, into a hand plant) | **switches to the stick at once** | on the ground the d-pad and stick steer alike, so a held turn carries on; on a rail it becomes balance, never a rail spin |
| A hard end (crash, reset, finish, gate, pause) | switches to the stick; across the pause every key stays idle until released (section 3) | |

**Edge cases:**

| Case | What happens |
|---|---|
| Jump released on a rail (rail prewind) | CS_Prewind (rail mode) -> release -> pop, CS_Spin: rule 2 throughout; held keys stay the d-pad: the rail prewind's spin carries into the air |
| Ramp take-off without Space | the motion step sets MS_Air: on from the next line (rule 2); held keys keep the stick (table above); a fresh D spins once natural air has handed over to CS_Spin |
| Ground-to-air drop while holding Space (a prewind over a lip) | CS_Prewind (rule 2), MS_Air; the release takes off without a pop (1.2); no change |
| Landing straight into another jump (Space held at the landing) | rule 4 keeps it on; the game prewinds at its first cruise update; held keys stay the d-pad (no steer line in between) |
| Space pressed again just before landing | rule 2 while airborne, then rule 4 at the landing: same as above |
| Landing on a rail without Space | off at the first rail line: held keys become rail balance (Default's RailSpin is the d-pad, so no accidental rail spin) |
| Landing on a rail with Space held | the rail's `gainFocus` zeroes JumpHeldSec: a rail prewind at once, rule 2 / 4: on |
| Crash (CS_Wipeout) mid-air or on landing | off (rule 1); Space spent until released |
| Reset (Select) during a prewind or in the air | CS_Reset: off; spent |
| Space still held when the rider is back up after a crash or reset | the line still carries Cross, so the game's cruise `gainFocus` (JumpHeldSec = 0) prewinds at once, as a held Cross does on the PS2; the layer follows the game (rule 2); held keys keep the stick until released (no fresh press) |
| Space in a bump or a hand plant | not `jumpable`: no layer (the game ignores Cross there too); the layer comes on when the game prewinds (rule 2) |
| Space re-pressed within the game's 3-update debounce on the ground | the game may not see a new press (JumpPressed debounced) and not prewind; rule 4 keeps the layer on while Space is held. Harmless in cruise (d-pad = stick there); on a rail it could send RailSpin: rare, logged by the trace |
| Space and a direction in the same line | Space is evaluated first: the direction is pressed with the layer on (d-pad) |
| Window focus lost | every key up (today's rule): layer per rules 1-5 |
| Pro layout | the layer runs, but the game reads the d-pad and the stick alike: no visible effect (4.4) |

**Costs (as accepted in round CT):** no prewind steering (PrewindTurn, at most half lock), no landing adjust with
the keyboard in the air (W A S D send the d-pad there and the arrows are the d-pad too; question 4 offers the arrows
as the stick while the layer is on), no rail balance while prewinding on a rail (Pro has none there either).

### 4.4 Default vs Pro with the layer

| | Default | Pro |
|---|---|---|
| Ground | W A S D steer | the same |
| Prewind | W A S D wind up spins / flips (PrewindSpin / Flip = d-pad) | the same through Turn / Tilt (the layer is not needed) |
| Air after a prewind | held keys keep spinning (d-pad Spin; also kAS_Spin); fresh presses add spins / flips at any time | the stick and d-pad alike (AirAdjRot); a new spin needs LateSpin (Space held) + a direction, as on the PS2 |
| Air after a roll-off | new presses spin / flip (d-pad) | as Pro on the PS2 |

### 4.5 Settings and migration

- `[input] keyboard_scheme = spin | classic` (spin).
- Tuning knobs (settings.ini only, read live; the prototype's knobs, kept until the scheme is approved):
  `kb_layer_natural_air = spin | steer` (spin: the layer comes on at a take-off without Space; steer: only Space
  turns it on), `kb_layer_takeoff_keys = keep | switch` (keep), `kb_layer_trace = 0 | 1` (a log line per layer change:
  the line, S, the keys, what W A S D sent).
- Migration: the first run writes every default into settings.ini, so an old file holds the K2 keys as if chosen. A
  file without `keyboard_scheme` gets `spin`, and every `key_*` line equal to its K2 default is rewritten to the Spin
  layer default; changed lines stay. (The testers may also start from a fresh file: the alpha's friends reinstall.)
- `classic = 1`: Classic keys, no layer (the classic gate's scripted runs never use the keyboard).

### 4.6 The prototype (round CT-P, in parallel)

*History: round C3 built the scheme (section 10.3) with this section's names and the knobs' defaults spin / keep.*

CT-P builds this scheme behind env / settings knobs at sample time. Differences to reconcile at implementation:
consume time (1.3); the natural-air rule (CT-P's brief starts the layer at Space only; this design turns it on at any
take-off with held keys kept: `kb_layer_natural_air`); "Space spent" after a hard end; the names (CT-P's
`keyboard_layout = wasd` and `SSX3_CTP_TRACE` become `keyboard_scheme = spin` and `kb_layer_trace`). The play-test of CT-P decides these knobs' defaults.

## 5. The punch guard: context windows

Off by default (the PS2). `[input] punch_guard = 0 | 1` (General tab). A filter on the local player's own pad, in
the consume-time hook (1.3), after the bindings and the keyboard layer, **before** `cInputPad` sees the line: the
filtered line is what the game uses, records and sends. It only ever turns an attack input to 0 (or delays its
press); it never adds one.

### 5.1 What it filters

The **attack inputs** = the PS2 L1, L2, R1, R2 values (AttackLeft = MAX(L1, L2), AttackRight = MAX(R1, R2)). They are
punches only in CS_Cruise and at the first CS_NaturalAir update (1.1, 1.2); elsewhere they are grabs (CS_Spin),
uber grinds (rails) or unread. The guard acts only where they would punch.

### 5.2 The rules (per local player, per consumed line; windows counted in ticks of the game, 16.68 ms)

| Rule | Keys on | Effect |
|---|---|---|
| **A. Air carry** | the line consumed by the first CS_NaturalAir update: S.cs == CS_NaturalAir and the previous line's S.cs was not (entered from CS_Cruise, CS_BoardPress, CS_Bump, a rail) | every attack input reads 0 on that line: `IsPunchHeld` clears, so **no punch in that air**; from the next line they pass (grabs: the latch, then CS_Spin) |
| **B. Held through** | an attack input held when the rider enters CS_Cruise from the air, a rail, a hand plant or a board press | reads 0 until released (no punch from a grab still held after a landing or a rail) |
| **C1. Rail exit** (`punch_guard_rail_ms`, **50**) | ticks since the rider left CS_Railslide / CS_UberGrind (or a rail prewind) | a fresh press within the window is dropped: 0 until released |
| **C2. Jump** (`punch_guard_jump_ms`, **100**) | ticks since the last jump input edge: the Cross value's press or release, wherever the rider was | a fresh press within the window is dropped (a jump made too early that lands at once, then a grab press on the snow) |
| **C3. Landing** (`punch_guard_land_ms`, **100**) | ticks since the rider landed (MS_Air -> not air, or CS_Spin / CS_NaturalAir -> CS_Cruise) | a fresh press within the window is dropped |
| **D. Prewind** (`punch_guard_prewind_ms`, **50**) | a fresh press in CS_Cruise that passed A-C | held back for the window; if Cross is pressed within it, the press is dropped (0 until released); otherwise it is delivered late by the window, for as long as it was held (a tap shorter than the window still punches) |
| Unmask | the rider enters CS_Prewind, CS_Spin, CS_Railslide or CS_UberGrind | a masked button passes again there (it is a grab there; unmasking at the prewind gives the game's 3-update debounce time to pass before the take-off) |

- "Fresh press" = the value goes from 0 to above 0 on this line (L2 / R2 at their press point, section 7).
- Rule A acts on one line only. The game's debounce then sees a release and a new press of a grab held through the
  take-off: its `.held` (GrabID) comes back up to 3 ticks later [C: cInputPad's DebounceCount; feel to check].
- A deliberate punch in cruise costs the D window (50 ms) and nothing else; C1-C3 only drop presses right after a
  rail, a jump or a landing.
- With the guard off nothing runs (the classic path is unchanged).

### 5.3 Tuning

- The four windows are settings.ini keys (`[input] punch_guard_rail_ms`, `_jump_ms`, `_land_ms`, `_prewind_ms`; 0 turns
  a window off), read live (a change applies at the next line), so the user can iterate without a rebuild.
- `punch_guard_trace = 1` logs every decision: the tick, S, the button, the rule and the window's age ("tick 4123: L1
  press dropped: landing 3 ticks ago (window 6)"). The menu shows only On / Off; the values move into the menu only if
  tuning shows players need them (question 5).
- The mockup `punch_guard.html` simulates the rules on a timeline with sliders for the four windows.

### 5.4 Determinism and ranked

As v1 section 7: the guard runs on the client's own pad before quantisation; the quantised sample is what the client
uses, sends and the server logs; re-simulation after a rollback replays recorded samples and never runs the filter;
it reads the client's own (predicted) rider state; offline the replay records the command made from the filtered
line. The server's input bot and AI riders are untouched. **Ranked: allowed**: every filtered stream is one a
player could have pressed.

## 6. The controllers screen (new)

### 6.1 What it replaces

Today's Controller tab carries Vibration 1P / 2P and Controller 1P / 2P (layout) rows; v1 added a Controllers popup
and a global Dead zones screen. v2: a **Controllers** tab lists every controller the game sees and the keyboard,
assigns each to a player, and opens **a controller page** with its own settings, its own dead zones and a live input
test. The P1 / P2 rows go away.

### 6.2 The model

- **A controller** = a device SDL lists, or the keyboard. Its **identity** (for its settings and assignment):
  `VID:PID:serial` when SDL gives a serial (`SDL_GetJoystickSerial`), else `VID:PID:name`, with `#2`, `#3` for
  identical ones by connection order (two identical pads without serials share settings, and their fixed assignments
  follow the order) [C: SDL API; U: which pads report a serial].
- **Shown facts:** name, type (Xbox / PlayStation / Switch / GameCube / other, from `SDL_GetGamepadType` and
  `SDL_GetRealGamepadType`), connection (`SDL_GetJoystickConnectionState`: USB / wireless), back end (the GUID's
  driver: HIDAPI, XInput, RawInput, WGI, DirectInput, virtual) [U: the GUID byte meanings beyond 'h' = HIDAPI, which
  round CT measured], virtual (`SDL_IsJoystickVirtual`, Steam's 28DE vendor), VID:PID.
- **Player** per controller: **Auto** (default), **Player 1**, **Player 2**, **Not used** (open, shown in the test,
  never drives a player), **Ignored** (never opened: our filter before `SDL_OpenGamepad` and
  `SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES`, so neither SDL nor the game talks to it). The keyboard: Player 1 /
  Player 2 / Not used (default Player 1, as today; `SSX3_KEYBOARD` still overrides).
- The game has 2 local players (`kPlatInputPlayers`, the PS2's two ports; Multi Play's split screen runs on the host:
  port/MODES.md). The list and the storage take more players later without a change of format; online uses Player 1
  only (the local human).

### 6.3 Assignment rules

1. **One gamepad drives a player at a time** (its *active* gamepad), never two at once. The keyboard adds on top
   (merged into its player, as today: it can never be a duplicate of a pad).
2. **Player 1 = the first input.** With no gamepad fixed to Player 1, the first Auto gamepad to send input (a button,
   or a stick or trigger past half: drift never counts) becomes Player 1's active gamepad. Connecting a pad does not.
3. **Last used, safely:** another Auto gamepad (not Player 2's) takes Player 1 over when it presses a button while
   Player 1's active gamepad has been idle for `pad_takeover_ms` (1000). Two devices moving together (a duplicate, or
   a second person) never trade Player 1 back and forth; a press while Player 1's gamepad is in use does nothing
   outside Multi Play.
4. **Player 2 exists in Multi Play only** (its front end and its events): the next Auto gamepad to press a button
   **alone** (no press on Player 1's gamepad within 2 polls, so an undetected duplicate never becomes Player 2) and
   not a known duplicate; it keeps Player 2 until Multi Play is left, it disconnects or its setting changes, and it
   never takes Player 1 over. For the main menu's check (Multi Play greyed with one pad), Player 2 counts as connected
   while such a candidate exists.
5. **Fixed** (Player 1 / Player 2): the controller always drives that player; rules 2-4 skip that player. Two
   controllers fixed to one player: the last used drives (rule 3's takeover), never both.
6. **Duplicates** (6.5): the one not used of a pair is treated as Not used while its twin is connected.
7. **Lights:** `SDL_SetGamepadPlayerIndex` 0 / 1 on the active gamepads, -1 (off) on the others.
8. **Layout per controller:** the game's per-player layout (cControlMap, Default / Pro) is set from the layout of the
   controller that player used last, **when an event starts**, and held for the event (online it is in the race
   descriptor; a mid-race change would desync). The front end shows the active controller's.

### 6.4 Per-controller settings

| Setting | Values (default first) | Notes |
|---|---|---|
| Player | Auto, Player 1, Player 2, Not used, Ignored | 6.3 |
| Layout | Default, Pro | 6.3 rule 8 |
| Vibration | 100 %, 75 %, 50 %, 25 %, Off | host-side scale on SDL's rumble (the game's own rumble flag stays on); replaces Vibration 1P / 2P |
| Button prompts | Auto (by type), Xbox, PlayStation, Switch, PS2 | refines the global Button prompts = Auto (a mis-typed pad, an emulated Xbox pad that is really a Switch pad) |
| Stick response | PS2, Radial | section 7 |
| Left / Right stick dead zone | 0-50 % (25) | Radial only (PS2: the PS2's fixed curve) |
| Stick outer edge | 0-30 % (0) | |
| L2 / R2 press point | 1-60 % (12: today's 30 / 255) | |
| Trigger release | 0-20 % (0) | hysteresis; 0 = today's |
| Trigger mode | Threshold, Rapid | Rapid off by default |
| Identify | (action) | rumble and blink its light for 1 s |
| Forget | (action) | drops its saved settings and assignment |

The keyboard's row opens the Keyboard tab (its scheme, keys and key test).

### 6.5 Duplicates and the Switch fixes

- **Detection** [C feasible; U: what each tool exposes]:
  1. the same serial on two devices: the same pad through two back ends (instant);
  2. **input correlation**: two devices whose button presses (by position) land within 2 polls of each other 6
     times in a row, with no press on one alone: the same controller (works whatever the IDs; the pads thread polls
     at about 1 kHz);
  3. hints that pick which to keep: a virtual device (SDL's flag, Steam's 28DE, an emulator's Xbox 360 pad on
     XInput) beside a real Switch / PlayStation pad.
- **Which one is used:** when a virtual twin exists, another program (Steam Input, an Xbox emulator) is driving the
  real pad, and our HIDAPI driver opening it too is the likely cause of the sporadic inputs (v1 section 5). So the
  default keeps the **virtual** one and closes the real one (Ignored, by twin); a one-time notice in the front end
  says so and offers Swap. The pair is remembered (`twin` in controllers.ini), so next time the real one is not
  opened once its twin appears. The kept virtual pad's prompts can be set to Switch on its page.
- `[pad] pad_enhanced_reports = auto` (SDL's `SDL_JOYSTICK_ENHANCED_REPORTS`; SDL's own default is 1, which breaks
  DirectInput for other programs on Switch pads) [C: hint text; U: whether the Switch driver reads full-resolution
  sticks in auto]. `pad_switch_driver = hidapi | off` and `pad_backends` (WGI / RawInput on) stay as settings.ini
  escapes for stubborn cases.
- round CT's `paddiag` stays the friend's first step; its log names the duplicate pair.

### 6.6 The screens

**Controls page, Controllers tab** (mockup `controls_controllers.html`, live): one line per controller:
type icon, name, connection and back end (small), a status mark (active: lime dot; same as another: amber "Same as
..."), and the **Player** value (left / right change it; staged, square applies, as every Controls row). Confirm
opens the controller page; Circle: Identify. Help line: the facts only ("Player 1. Wireless, HIDAPI."). A duplicate
pair shows both lines marked.

**Controller page** (mockups `controller_settings.html`, `controller_deadzones.html`, `controller_test.html`): title =
the controller's name; tabs **Settings | Dead zones | Test** (L1 / R1):
- Settings: the rows of 6.4 (Player, Layout, Vibration with a test buzz, Button prompts, Identify, Forget, Restore
  defaults); on the right its facts (type, connection, back end, VID:PID) and a drawn outline of its type.
- Dead zones: v1's screen, now per controller (stick response, dead zones, outer edge, press points, release,
  mode; the live rings and bars on the right, with the press counter that applies the game's 3-update debounce).
- **Test**: the controller drawn whole; every button lights, both sticks show the raw dot and the game's dot, the
  triggers their bars with the press point and the game's held state, the d-pad; a column lists **what the game
  receives**: the 24 PS2 values after dead zones and bindings, or (Select / Tab switches) the game's actions in the
  layout (Steer, Crouch, Brake, Spin, Flip, Board press, Jump, Boost, Hand plant, Grab). It also says whom the input
  reaches ("Drives Player 1", "Not used") and warns when another controller moves in step ("Also moving: ...").
  While the Test tab is open the tested controller's input reaches no one and does not navigate; **hold the back
  button 1 s** to leave (a ring fills on its prompt); the keyboard and the mouse navigate as usual.
- Drawn with pc/ui over the front end's backdrop where it needs free drawing (the live views), as the Track Packs
  menu does; the rows stay the tabbed menu's.

### 6.7 Storage

`controllers.ini` beside settings.ini (the save folder), written by plat/input: one section per controller identity
(`[controller 054C:0CE6:<serial>]`) with `name`, `player`, `layout`, `vibration`, `prompts`, `stick_response`,
`ls_deadzone`, `rs_deadzone`, `stick_outer`, `l2_press`, `r2_press`, `trigger_release`, `trigger_mode`, `twin`,
`used` (this | twin). A controller seen for the first time gets the defaults (the PS2's). settings.ini keeps the
global keys (section 9). The game's own save still holds Vibration and Controller per player (the PS2 screen's
rows); the PC writes them from the active controllers and they no longer show on the Controls page.

## 7. Sticks and triggers (now per controller)

- **Stick response: PS2** (decided default): the SDL value mapped to the DualShock 2's 0..255 (`(v + 32768) >> 8`)
  and run through `cPS2PadDevice::sampleButtons`' own integer formula per axis: dead below 80 / above 175 (96 of 256
  steps), then `(79 - raw) * 255 / 79` and `(raw - 176) * 255 / 79` [C, src/input/inputparse.cpp]. **Radial**
  (today's 25 % with rescale) is the option. A current player feels a larger dead zone near the centre (v1 table:
  first movement at 38 % deflection instead of 26 %); the user may compare with PCSX2.
- **Triggers:** press point **30 / 255** (12 %, today's dead zone), the value above it rescaled to the game's L2 / R2
  as today; **Trigger release 0** by default (no hysteresis: today's behaviour exactly; a hysteresis only if a play
  test shows it plays the same and keeps taps); **Trigger mode: Threshold**, Rapid optional (a press on 8 % of
  movement down from the lowest point, a release on 8 % up from the highest).
- `SSX3_PAD_DEADZONE` keeps forcing Radial at that size (tests). `classic = 1`: PS2 response, 12 %, no release, Threshold.

## 8. The Controls page after the revamp

Four tabs (mockups `controls_*.html`):

| Tab | Rows |
|---|---|
| **Controllers** | one line per controller and the keyboard (Player value; Confirm opens its page) |
| **Gamepad** | Jump, Boost/Tweak, Hand plant, No function, Grab/Punch (left / right), Grab board (left / right), Spin left / right, Flip forward / back, Steer left / right, Crouch, Brake, Nose press, Tail press, Pivot left / right, Pause, Reset, Left / Right stick button, Restore defaults (29 rows; shared by every gamepad; names follow the active controller's layout) |
| **Keyboard** | Keyboard scheme (Spin layer / Classic), Test keys, the 24 keys, Restore defaults |
| **General** | Button prompts (Auto / Xbox / PlayStation / Switch / PS2 / Keyboard), Menu back button (Triangle (PS2) / Circle), Punch guard (Off / On), Restore defaults |

Every row is staged (orange until square applies); help lines stay one short line (memory ui-text-concise).

## 9. All settings

**settings.ini** (global):

| Key | Section | Values (default first) | classic = 1 |
|---|---|---|---|
| `pad_*` (24 bindings) | pad | an input name; default its own | defaults |
| `key_*` (24) | keys | a key name; the scheme's default | Classic keys |
| `keyboard_scheme` | input | spin, classic | classic |
| `kb_layer_natural_air`, `kb_layer_takeoff_keys`, `kb_layer_trace` | input | spin / steer; keep / switch; 0 / 1 | - |
| `menu_back` | input | triangle, circle | triangle |
| `button_prompts` | input | auto, xbox, ps4, ps5, switch, keyboard, ps2 (exists) | - |
| `punch_guard` | input | 0, 1 | 0 |
| `punch_guard_rail_ms`, `_jump_ms`, `_land_ms`, `_prewind_ms` | input | 50, 100, 100, 50 (0: off) | - |
| `punch_guard_trace` | input | 0, 1 | - |
| `pad_takeover_ms` | pad | 1000 | 1000 |
| `pad_enhanced_reports` | pad | auto, 1, 0 | - |
| `pad_switch_driver` | pad | hidapi, off | - |
| `pad_backends` | pad | empty, or wgi / rawinput | - |

**controllers.ini** (per controller, 6.7): player, layout, vibration, prompts, stick_response, ls_deadzone,
rs_deadzone, stick_outer, l2_press, r2_press, trigger_release, trigger_mode, twin, used. classic = 1 ignores it (the
PS2 values, Auto).

## 10. Implementation rounds

| Round | Scope | Files | Tests | Risks |
|---|---|---|---|---|
| **C1 groundwork** (done: section 12) | the rider-state publication (tick_end); the consume-time hook `pad_line` in `cSSXApp::preUpdate` (PC_HOOK: nothing on the PS2) with per-line side data from `PlatInputSample`; the menu-context predicate in plat/input | src/main/ssxapp.cpp (one PC_HOOK line), pc/controls/state.cpp (new), host/plat/input.c/.h, pc/hooks.tsv | elf_check (the PS2 build byte-identical), classic race identical at -O0 / -O2 (the hook passes lines through), a scripted Snow Jam with a trace of S per tick (roll-off, jump, rail, landing, crash) checked against 1.2, the late-line count | the hook's placement against the online client's read (after preUpdate: unchanged) |
| **C2 menus + bindings** (done: section 12) | v1 CT1: 24 pad sources and the capture of d-pad / stick directions; menu context with Menu back button; held-across-switch idle; prompts follow the context; replays in menu context | input.c, settings.c, pc/controls.cpp, host/gfx/prompts.cpp, pc/ui | scripted `pad=` runs (every source to every value, swaps, a context switch), frames of the tabs | menus that read gameplay buttons (online pause overlay, replay viewers) |
| **C3 keyboard scheme** (done: section 10.3) | Spin layer keys and migration, the layer (4.3) as a pure function plus its consume-time driver, the Keyboard tab rows, Test keys | input.c, pc/controls/kblayer.c (new), settings.c, pc/controls.cpp | a self-test (`SSX3_INPUT_SELFTEST`): the layer function against scripted S / key traces for every edge case in 4.3 (headless, both hosts); `key=` scripts through each case on Windows in Snow Jam; migration on old files; net_selftest and a loopback race with the layer on (0 bad hashes); classic race identical | Space's debounce corner; the play feel (CT-P iterates first) |
| **C4 punch guard** (done: section 10.2) | the rules (5.2) as a pure function, the windows live from settings.ini, the trace | pc/controls/punchguard.c (new), input.c | self-test traces per rule (roll-off holding L1, landing holding grabs, a rail exit and a press at 40 / 60 ms, a jump edge and a press at 90 / 110 ms, L1 then Cross within 50 ms, a tap shorter than the D window); forced cases in a race with the trace; sync test 0 failures | the debounce after rule A; the D window's feel |
| **C5 controllers core** (done: section 10.1) | the registry and identity, assignment (6.3), duplicates (serial, correlation), Ignored = never opened, the twin choice and notice, `pad_enhanced_reports = auto`, controllers.ini, per-controller vibration / layout / prompts / sticks / triggers in input.c; today's P1 / P2 rows edit the active controllers until C6 | input.c (the pads thread, FollowLinks, AssignPlayers), pc/controls/devices.c (new), settings.c | SDL virtual gamepads (`SDL_AttachVirtualJoystick`) as a twin moving in step, a takeover after idle, two fixed to one player, Ignored never opened (log); the PS2 curve against the formula for all 256 raw steps; the friend's paddiag before / after | no Switch pad here (the friend tests); identity of serial-less identical pads |
| **C6 controllers screen** (done: section 10.4) | the Controllers tab, the controller page (Settings / Dead zones / Test with pc/ui live views), the General tab; the P1 / P2 rows removed | pc/controls.cpp, pc/controls/devicepage.cpp (new), pc/ui | frames of every tab and page (Xbox, PlayStation, Switch prompts), a scripted pass through the test view, hold-to-leave | the test view's input isolation; layout at 4:3 and 21:9 (native UI, no stretch) |

Order: **C1 first** (no behaviour change). **C2, C3 and C4 can land before the controllers screen**, in any order
(C3 and C4 need only C1). **C5 also lands before the screen** and carries the Switch friend's fixes (no double read,
enhanced reports auto, the duplicate notice) with settings.ini / controllers.ini as the interface; **C6** last. Every
round: elf_check byte-identical, fmt / override / trap / ODR, the determinism audit, pun_check, both host builds link,
the classic race identical at -O0 / -O2; C3 and C4 also net_selftest and track_check on Snow Jam.

### 10.1 Round C5 as built (2026-12-20)

The controllers core landed as section 6 describes, with these choices (details: INPUT.md "Controllers"):
- **The model is pure C** (`pc/controls/devices.c`, no SDL): input.c owns it under a spinlock, the pads thread feeds
  it each poll; `tools/pc/devices_selftest.sh` drives it with scripted devices on Linux and Windows (81 checks).
- **A 25 ms window instead of "2 polls"** (6.3 rule 4, 6.5): real pads report every 4-16 ms (a Bluetooth Switch Pro
  about every 15 ms) and a virtual twin trails its source, so presses within 25 ms count as one moment. A takeover or
  a Player 2 claim waits the window out: a duplicate's late press cancels it.
- **Multi Play** is the main menu's choice: hook main_menu_select (the Multi Play row: entered, any other row: left)
  and main_menu_online (each main menu frame with no choice made: left). Online never passes the row.
- **The layout at an event's start**: hook game_start sets each human's cControlMap and the game's vibration flag
  from the controller driving its pad (getRiderCtrlID's port), skipped in descriptor races and with classic. A
  controller first seen takes the game's saved rows once (the migration).
- **Ignored** is filtered before SDL opens a pad by VID, PID and name; a controller known by serial is opened, read,
  and closed again (one open, logged). The SDL ignore hint lists only VID / PID pairs whose every known controller is
  Ignored and known by name. A twin-closed pad is never put in the hint (it would hide the only pad when the other
  program is not running) [U: whether SDL's HIDAPI driver still holds such a pad's HID device; the friend's paddiag
  tells; `pad_switch_driver = off` is the escape].
- **The notice** is a yes / no popup on the Controls page when it opens ("X is also seen as Y (another program).
  Using Y. Swap?"), once per new pair, and a log line; a front-end-wide notice and a Swap row wait for C6.
- **Today's P1 / P2 rows** edit the player's controller (Vibration in 5 steps, Controller = its layout) and the
  game's rows with them; with no controller yet, or classic, the game's rows as before.
- **Settings**: `pad_takeover_ms`, `pad_enhanced_reports` (auto), `pad_switch_driver` (hidapi), `pad_backends` in
  settings.ini [pad]; controllers.ini as 6.7, press points and release in 255ths (exact today's 30 / 255).
- Not done here: the friend's paddiag before / after (no Switch pad on this desk; the unit tests simulate it),
  Identify's light on pads without player LEDs [U], the online layout per controller (the descriptor's, as before).

### 10.2 Round C4 as built (2026-12-20)

The punch guard landed as section 5 describes (`[input] punch_guard = 1`; off by default), with these choices:
- **A pure step and a driver** (`pc/controls/punchguard.c`): `PcPunchGuardStep` takes one line (S and the four
  attack values) and returns the filtered values and its decisions; `PcControlsPunchGuard` is C4's filter in C1's
  `PcControlsPadLine` (after C2 and C3), one state per player's pad. `tools/pc/punchguard_selftest.sh` runs
  `pgtest.c`'s scripted cases (Linux, `--win32`).
- **The clock** counts gameplay lines with a rider (not frames): a pause or a menu line does not age a window, and a
  rollback never runs the filter (it replays the recorded samples). A window is inclusive (age <= window) in ticks
  of 16.683 ms rounded (50 ms = 3, 100 ms = 6), clamped to 0 .. 1000 ms.
- **Menu lines** pass untouched; a press held back or delivered late when a menu line comes is masked if still held,
  else forgotten. **No rider** (front end, loading): all state is forgotten.
- **D in detail**: a held-back press keeps a history of the button, so it is delivered as it was pressed, the window
  late (a tap shorter than the window still punches; an analog L2 / R2 keeps its shape). A Cross press while held
  back drops it (masked until released or unmasked). Leaving CS_Cruise while held back (the air, a rail, a crash)
  lets it pass at once: there it is a grab, not a punch.
- **B** keys on the line that enters CS_Cruise from the air, a rail, a hand plant or a board press; a press made on
  that very line is not "held through" (it goes to the C rules).
- **Live windows**: `PlatSettingsReload` (host/plat/settings.c, new) re-reads the listed keys when settings.ini's
  modification time or size changes, checked once a second of lines (not with classic); an environment override
  still wins. The menu and the console's `set` take effect at the next line (PlatSettingsGeneration).
- **The defaults file**: its writer's buffer went from 12 KB to 24 KB (the six keys took it to 12.4 KB; past the
  buffer the file is not written). Rounds that add keys after this one have room.
- **The menu row**: "Punch guard" (Off / On) on today's Controls page, Controller tab, after Button prompts, until C6
  builds the General tab; Restore defaults stages Off. Help lines: the approved mockup's.
- **The trace** (`punch_guard_trace = 1`): `[punchguard] p1 line 2734 AI tick 682 Cruise/Ground: L1 press dropped:
  landing 2 ticks ago (window 6)`; a line per decision (held back, dropped by a rule or a jump, delivered, passes
  again, air carry, held through).
- **Tests**: the self-test, 765 checks, 0 failed on Linux and on Windows; forced cases in Snow Jam races (each
  rule logged at the expected tick; a landing press dropped while the guard-off race punches: frames in the round's
  shots); the sync test (SSX3_SYNCTEST=8) with the guard acting 63 times: 0 failures over 3,171 rollbacks; the classic
  race identical at -O0 and -O2; the default race with the guard off identical to fork main's (3,000 ticks);
  net_selftest passed; track_check --retail on Snow Jam with the guard on: 535 hashes, 0 bad (its client's pad is
  scripted past the device line, so the guard has nothing to filter there); the same race with the client's
  device pad scripted (attack presses around every jump): the guard decided 180 times, 517 hashes, 0 bad;
  elf_check byte-identical.
- Not done here: the feel of the windows (the play-test), C6's General tab.

### 10.3 Round C3 as built (2026-12-20)

The keyboard scheme landed as section 4 describes (INPUT.md "Mapping" and "The keyboard's Spin layer"):
- **The layer is a pure function** (`pc/controls/kblayer.c` `PcKbLayerStep`): per consumed line the keys bound to the
  left stick's four directions and to Cross (the side data's `keys`: the keyboard and script `key=` items; a gamepad
  never drives the layer) and the rider state published at the last tick's end in, the layer's value, the deciding
  rule (4.3's 1-5) and the directions sent on the d-pad out. Each direction keeps the meaning it was pressed with:
  the stick while off; the d-pad when pressed with the layer on, at a Space press, or (`kb_layer_takeoff_keys =
  switch`) at a take-off without Space. With `kb_layer_natural_air = steer` the air keeps the layer on only once
  Space turned it on.
- **Its consume-time filter** (`PcControlsKbLayer`, C1's driver, after C2's place): only in gameplay context (menu
  lines pass untouched; the layer is off there by rule 1), per port, reset while the scheme is Classic. The line is
  composed again from the side data (`PcKbLayerApply` through `PlatInputLineCompose`) with the moved keys on the
  d-pad, so a gamepad's stick and opposite keys mix as before; a value an earlier filter changed is left alone.
- **The self-test**: `SSX3_INPUT_SELFTEST=1` runs it at the first pad line and exits 0 / 1 (the driver's runner):
  16 cases, 77 lines (every edge case of 4.3 and both knobs) and 5 composed lines; it fails on each of
  6 deliberate mutations of the rules (a scratch harness).
- **Keys**: the 24 `key_` defaults are the Spin layer's (4.2); Enter also acts as Start while no binding names it
  (Space, keypad Enter, Esc and Backspace as before). Classic is round K2's keys (`PlatInputKeySchemeDefault`).
- **The defaults file**: its writer sizes the buffer from the table (C4's fixed 24 KB before it): no cap; the file
  of today's keys is about 13 KB.
- **Migration** as 4.5, written once into the file; a log line counts the moved and kept lines, and one names a kept
  line that now shares a key with a moved one (both act until rebound).
- **The Keyboard tab**: Keyboard scheme (switching stages that scheme's 24 keys), Test keys, the 24 keys in the
  mockup's order and names (Jump, Boost/Tweak, ... Steer left / right, Crouch, Brake with "Spin layer: spin left."
  and so on in their help while the staged scheme is Spin), Restore defaults (the staged scheme's keys).
- **Test keys** (Cross on its row): a pc/ui panel over the page as the mockup's (title, the keys held as caps in the
  order they went down, "Held: N", "Hold Esc to leave" with a bar filling); meanwhile every key is held back from the
  pads (K4's typing hold), so the menu and the game see none; Esc held 1 s, a gamepad's back or a click leave, and a
  key still down then stays idle until released. The Linux host has no keyboard (an empty panel).
- **Trace** (`kb_layer_trace = 1`): `[kblayer] line L pP frame F: layer on (rule 3, Space), rider Cruise/Ground, keys
  right=d-pad Space` at each change of the layer, its keys or what they send.
- **Measured**: the self-test on both hosts; Windows `key=` runs in Snow Jam (pre-wind into a held spin, a roll-off
  with a held key and a fresh press in the air, a rail pre-wind and jump, a crash with Space held, a reset, a pause)
  checked line by line against these rules written again in a script (0 differences over 1,140 / 909 / 3,040 / 1,809
  gameplay lines); the classic race identical at -O0 and -O2; a default race with the layer on and only pad input
  identical to the build before it; the migration of a K2-era file; net_selftest; track_check on Snow Jam (Linux
  loopback, and a Windows client playing a key script through the layer: 0 bad hashes).
- **Menus**: C2's menu layout (section 12.1) keeps the menus' keys whatever the scheme (Esc and Backspace back, Space
  and Enter, the arrows and W A S D); the layer works on gameplay lines only. In a race Esc is Start (pause).

### 10.4 Round C6 as built (2026-12-20)

The Controls page is the four tabs of section 8 (INPUT.md "The Controls page" and "Controllers"):
- **Controllers**: the keyboard's line (Player 1 / Player 2 / Not used: controllers.ini `[keyboard]`), then every
  controller the game knows (connected first, as PlatInputControllers lists them), each with a drawn badge (gamepad
  body with XB / PS / NS, or a keyboard: shapes and letters, no logos), its name and a status chip: P1 / P2 in lime,
  "Same as <name>" in amber for a twin not used, Waiting, Not used, Closed (Ignored), Not connected. The value is the
  Player setting (Auto / Player 1 / Player 2 / Not used / Ignored), staged as on every tab. The help line has the
  facts ("Player 1. Wireless, HIDAPI.", "The same controller as X. Not used."). Cross opens the controller's page
  (the keyboard's line: the keyboard's page, below); Circle, or a click on the "Identify" prompt drawn beside the
  button help, runs Identify. The list is read again each update and refilled when a controller comes, goes or changes.
- **The duplicate notice** replaces C5's popup: a panel over the tab (the mockup's toast: "X is also seen as Y
  (another program). Using: Y", Square Swap, Cross OK, both clickable), once per new pair while the Controllers tab
  shows; the pair's chip stays amber.
- **The controller page** (`pc/controls/devicepage.cpp`, state id 31, back to the Controllers tab with that line
  focused): the title plate reads Controller (the mockup), the controller's name is drawn above the tabs; L1 / R1
  switch Settings, Dead zones and Test; a dark pc/ui panel on the right holds each tab's live view:
  - *Settings*: Player, Layout, Vibration (100 / 75 / 50 / 25 % / Off; a change buzzes the controller 0.5 s at the
    new strength), Button prompts (Auto / Xbox / PlayStation / Switch / PS2), Identify, Forget (asks), Swap (only for
    a pair), Restore defaults; the view: the controller's outline and badge, Type, Connection, Back end, ID (VID:PID)
    and Now (Player N / Not used).
  - *Dead zones*: Stick response (PS2 default / Radial), Left / Right stick dead zones (0-50 %, "PS2" and inactive
    while the response is PS2's: its curve has its own), Outer edge (0-30 %, Radial only, as C5 applies it), L2 / R2
    press point (1-60 %; 12 % = 30 / 255), Trigger release (0-20 %), Trigger mode (Threshold / Rapid), Restore
    defaults; the view: both sticks' rings (the raw position and the game's after the response), the triggers' bars
    with the press point, the travel and a press counter ("taps N" by 8 % movement, "game N" through the staged
    response and the game's 3-update debounce). Meanwhile the controller's sticks and triggers reach no one, so
    testing them does not move the menu; its buttons still navigate.
  - *Test*: no rows (the focus bar and dashed line hidden); the whole controller drawn live from the mockup's
    760 x 400 drawing (face buttons by position with their label on that device, d-pad, shoulders, trigger bars with
    the press point, Select / Start, both sticks with raw and game dots, a stick click lights its ring), "Drives
    Player N" / "Not used", "Also moving: <name>" in amber when another open controller moves in the same update,
    and a column of the 24 PS2 values (bars) or, with Select / Tab ("Values" / "Actions" beside the button help), the
    game's actions as the player's layout names them. Nothing of the tested controller reaches anyone (it claims no
    player, gets no game rumble and does not navigate); holding its back button (Menu back button: north, or east
    for Circle) 1 s leaves to Dead zones while a ring fills around the back prompt; the keyboard, the mouse and other
    controllers navigate as usual. Leaving Test or Dead zones, the controller stays idle until released.
  - Changes are staged (orange), Square applies (PlatInputControllerSet per changed key), back with changes asks
    "Apply changes?".
- **The keyboard's page** (the coordinator's decision, 2026-12-20: the keyboard is a controller): one Settings tab
  with Player (Player 1 / Player 2 / Not used), Layout (Default / Pro: controllers.ini `[keyboard] layout`), Keys (to
  the Keyboard tab) and Restore defaults; no vibration, dead zones or buzz; on the right its badge, scheme and
  player. The layout is applied at each event's start as a gamepad's (players.cpp): when the keyboard plays a port
  and was used there last, or no gamepad drives it, its layout is that human's; not set yet, the game's row is
  adopted and kept (the migration). So a keyboard-only player can pick Pro.
- **Gamepad**: the 24 bindings and Restore defaults, one set for every gamepad (Default / Pro is each controller's).
- **Keyboard**: round C3's rows and Test keys panel.
- **General**: Button prompts, Menu back button, Punch guard (Off / On), Restore defaults (those three). With
  `classic = 1` (the coordinator's decision: classic keeps the PS2's own controller options) also the PS2 screen's
  rows with its texts, Vibration 1P / 2P (On / Off) and the Configuration 1P / 2P layout (Default / Pro), editing the
  game's options as Controller Settings does (`setUseDualShock` / `setControllerMapping`, the changed flag so the
  Options list asks to save; vibration switched on buzzes that player's pad); Restore defaults also stages On and
  Default there.
- **Removed**: C5's Vibration / Controller 1P / 2P rows outside classic; there the game's rows come from the
  controllers (and the keyboard) at each event's start (players.cpp).
- **The base page** (`cPCStateTabbedMenu`, pc/optionsmenu.*) gained `forward()` (leave to `forwardState()` through
  the screen's own way out, asking "Apply changes?" first), `backState()`, `compactRows()` (narrower rows: the focus
  bar, names and values moved left to make room for a view), `rowGeometry()`, `buttonLine()` and `setHelp()`.
- **Layout**: every pc/ui draw is placed from the screen's own objects (rows, focus bar, dashed line, button help)
  mapped to the canvas, the views from the layout's 640 x 480 units at the menu's place, so 4:3, 16:9 and 21:9 keep
  the menu's proportions (native UI, no stretch); the views end 10 units from the canvas's right edge.
- **Tests**: `SSX3_PAD_FAKE` / `SSX3_PAD_FAKE_SCRIPT` (INPUT.md "Environment"): SDL virtual gamepads with a script.
  Frames need `SSX3_FRAME_WINDOW=1`: the `frame_*` dumps are the game's picture without pc/ui, `window_*` the window.
- **Measured** (Windows, hidden window, real time, scratch saves; Xbox, PS5 and Switch prompts at 1280 x 720 and
  1024 x 768, Xbox at 1680 x 720): four virtual pads (Xbox, DualSense, Pro Controller, Steam) and the scripted pad
  through the notice (the Pro / Steam pair found by 6 presses in step), the Controllers tab, the DualSense's page
  (Settings, Dead zones with sticks and triggers moving and 3 trigger presses counted, Test with buttons, sticks and
  triggers, the Xbox pad moving in step for "Also moving", Select to the actions), the back button held from pad
  frame 3200: Dead zones about 1 s later with the button still held and no move back to the Controllers tab until
  the script's own back at 3400, then the line focused, and the Gamepad, Keyboard and General tabs. A first Linux
  pass (software frames) opened every tab and the page with no fault. The classic race identical at -O0 and -O2,
  elf_check byte-identical, the C++ gates at baseline.

## 11. Questions for the user

**Answered (the user, 2026-12-20):** the mockups are approved, except that the Spin layer and punch guard explainer
pages (mockups keyboard_scheme.html, punch_guard.html) are not built into the game: the Keyboard tab's scheme row and
the General tab's punch guard On / Off row are all the game shows. Answers: 1 per controller; 2 shared; 3 switches on;
4 stays the d-pad; 5 yes (the windows stay in settings.ini, never in the menu); 6 after 1 s idle; 7 keep the virtual
pad; 8 the tabs as named. **Not final yet:** the user tests the keyboard prototype (round CT-P) first; rounds C1-C6
wait for that.


1. **Layout per controller** (Default / Pro), taken from the controller a player used last when an event starts, as
   designed; or keep the layout per player (a Player 1 / Player 2 setting on the Controllers tab)?
2. **Bindings:** one set shared by every gamepad (designed), or each controller its own set (with "copy from")?
3. **Take-off without Space** (rolling off a lip): the layer comes on so W A S D can spin, with keys already held
   kept as steering until released (designed); or only Space turns the layer on (then no spins off a roll-off on the
   keyboard in the Default layout)?
4. **Air adjust on the keyboard:** the layer gives up landing adjust in the air (accepted in round CT). Should the
   arrows become the left stick while the layer is on (air adjust on the arrows, the d-pad on W A S D), or stay the
   d-pad always (designed)?
5. **Punch guard windows:** start with rail 50 ms, jump 100 ms, landing 100 ms, prewind delay 50 ms, tuned in
   settings.ini with the trace; and only On / Off in the menu for now?
6. **Takeover:** another controller takes Player 1 after 1 s of the current one being idle (designed), or Player 1
   stays with the first controller until changed on the Controllers tab?
7. **Duplicates:** when the same controller shows up twice and one is a virtual pad from another program (Steam
   Input, an emulator), keep the virtual one and close the real one by default (designed, it avoids two programs
   talking to the pad), or keep the real one?
8. **Tabs:** Controllers, Gamepad, Keyboard, General: names and order OK?

## 12. The consume-time interface (round C1, for C2-C4; round C2's menus)

Round C1 built the groundwork of 1.3 with no behaviour change (the line passes through; classic and a default run
identical). C2-C4 plug in here and touch src/ no more. Round C2's part: 12.1.

- **The hook.** `PC_HOOK(pad_line, i, valueCount, values)` in `cSSXApp::preUpdate` (src/main/ssxapp.cpp, its only
  line), for port 0 then port 1, just before `cInputPad_update(InputPads[i], ...)`; count 0: no device in the port.
  `PcHook_pad_line` (pc/hooks.cpp) calls the driver, `PcControlsPadLine` (pc/controls/state.cpp). Never in a
  re-simulated tick (rollback restores `InputPads` from its records and skips preUpdate); the online client reads
  `InputPads[0]` after preUpdate, so it sends the filtered line, and the replay records it.
- **The driver.** At port 0's call it evaluates the context and hands it to plat/input (`PlatInputSetContext`). Per
  port it builds a `PcPadLine` (pc/controls/state.h: pad, count, values, side, rider, context, late, line) and runs
  the filters in order: C2 menus, C3 keyboard layer, C4 punch guard (a comment marks each one's place), then C2's
  idle last (12.1). A filter is a `PcControls*(PcPadLine*)` in its own file (C2 menus.c, C3 kblayer.c, C4
  punchguard.c) over a pure function the self-tests drive. It writes `values` in place only where its setting is on (`PcSettingOr`; classic = 1: never), and depends
  only on the line, the side data, the rider state and its own state (determinism).
- **Side data** (`sPlatPadLine`, host/plat/input.h; `PlatInputLine(cPadCache::CacheReadPos, pad)`). The sample of each
  ring line keeps it per player: `cPCPadDevice::sampleButtons` passes `CacheWritePos` to `PlatInputSampleLine`.
  Fields: the pad frame; the rider stamp; the context at the sample; flags (`kPlatLineHeld`: held neutral); `keys`
  (bit v: a key bound to value v was down: the keyboard player's keys and the script's `key=` items); `base` (the line
  from every other source: pads, other script items, test presses, the title's any input, the text pad's Esc); and
  `menu` (round C2: the line as the menus read it, 12.1). `PlatInputLineCompose(side, keys, out)` makes a line
  from `base` and any key mask: buttons held by a key read 1, a stick axis takes the larger of the keys' -1 / 0 / 1 and
  the base. C3 calls it with W A S D's bits moved to the d-pad. With `side->keys` it gives the line back, except a
  script item and a key at one axis's same magnitude (0 differences in C1's traces).
- **The rider state** (`PcControlsRider(pad)`, published at tick_end, after the race pads go back and before the
  rollback's record; re-simulated ticks too, so a rollback leaves the latest). Offline: the human whose
  `cPlayer::Pad` is that port's device; a descriptor race: this machine's slot, port 0 only. Fields: valid, control
  (eControlState), motion (eMotionState), railMode, finished, aiState, aiTick, slot, stamp.
- **Late lines.** `PlatInputRiderStamp()` counts tick ends (`PlatInputRiderTick`). A line whose `side->stamp` is
  older was sampled before the last tick ran (`pl.late`). A sample-time filter would have seen an older rider there;
  the consume-time one never does.
- **The context** (`PlatInputContext()`, any thread: C2's prompts read it). Menu: no game module (front end, hub,
  loads), the online replay viewer, paused (`cPauseState_Flags`), a replay playing back (cReplay states 1..9), a
  visible state on the game UI's normal stack (the pause menus, results, popups, dialogs), and (round C2) the online
  pause menu, open over the running race with the flags at 0 (`cOVStateManager_pauseOverlayActive`, also before its
  state is drawn). Gameplay: the rest, including the intros, the start gate and the cut scenes.
- **The trace.** `SSX3_CONTROLS_TRACE=1` logs rider-state changes, context changes, late lines and a summary every
  1800 lines; `=2` adds every gameplay line and checks the side data against the line. Round C1's checker of 1.2
  against such a trace: `~/ssx-scratch-backup/c1/final/scripts/trace_check.py`.

Measured in round C1:
- A scripted Snow Jam (the classic gate's ride plus Cross holds, lockstep): roll-offs (Cruise/Air for one tick,
  then NaturalAir), jumps (Prewind on the line holding Cross, Spin/Air on the line releasing it), landings, a rail
  and crashes as 1.2 says.
- Side data differences: 0, also on Windows with `key=` items (D, K, A+D, Space, a key bound by name).
- Late lines: 0 in each run (the ride's 3,340 race lines and the menus before them): lockstep, Linux in real
  time, and Windows (hidden D3D11) in real time. Long frames would make them; none came up in these runs.

### 12.1 Round C2: the menus' layout, the idle, the 24 sources

- **The 24 sources** (host/plat/input.c). Every value has a `[pad]` binding (`pad_dpad_*`, `pad_ls_*`, `pad_rs_*`
  beside K2's 12; one set for every gamepad). A source is a button, a trigger, a d-pad direction or a stick
  direction (`-leftx` ... `+righty`: `ePlatPadInput` 34..41, `kPlatPadLeftXNeg` ...). `PadBound` reads a pad through
  a table: a button value is 1 from a button, the analog pressure from a trigger on L2 / R2 (else a press past half
  way), a stick direction's level (`sPadState::press`, the PS2's pressure buttons; on L2 / R2 the trigger axis); a
  stick half-axis is 1 from a button or a trigger past half way, a stick direction's level, and each axis is its
  positive half minus its negative one. With the defaults that gives today's state exactly (each axis is its own
  stick's value again). The capture takes a stick direction past half way (and the d-pad); a stick past half way
  counts as held for the capture's release.
- **The menu line.** Beside each sample plat/input makes the line the menus read (`sPlatPadLine::menu`): the
  gamepads through the default table by position (`kDefaultSource`; `menu_back = circle` swaps north and east), the
  keyboard player's keys through the fixed menu keys (`kMenuKeys`: arrows and W A S D, Enter and Space, Esc and
  Backspace, Q / E, F, R, Tab), then the bound keys of the values those leave (L2, R2, L3, R3, the right stick) when
  the key is not a menu key; the script's PS2 items as they are, its `pad=` / `key=` items through the menu tables;
  held neutral, test presses and the title's any input as the line. classic = 1: the line itself
  (`PlatInputMenuLayout()` 0).
- **The filter** (pc/controls/menus.c, `PcControlsMenus` at C2's place): in menu context the values become
  `side->menu`. classic = 1 or no side data: nothing.
- **The idle** (`PcControlsMenusIdle`, after every filter, over the pure `PcMenuIdleStep`): at a change of context
  every button value (0..15) held in the new line goes idle and reads 0 until the line has it at 0; the sticks never
  idle. It runs last because C3 composes the line again from the side data, which would undo the zeros. classic: off.
  The trace (`SSX3_CONTROLS_TRACE=1`) logs each start and release.
- **Prompts.** `PlatInputPadSource(0..23)` and `PlatInputKeysFor` follow the context: in menus (not classic) the menu
  tables, in gameplay the bindings. host/gfx/prompts.cpp's `PadCell`: a value bound to a d-pad or stick direction
  shows that d-pad or stick; the d-pad and stick pictures show the group their four values come from when one gives
  all four. pc/ui reads `PlatInputPadSource`, so it follows too. The PS2 pictures stay the PS2 buttons (with Circle
  back the menus still show Triangle's picture for back: TODO).
- **The Controls page.** The Controller tab: Button prompts, Punch guard (C4), Menu back button (Triangle / Circle,
  the face icons; C6 moves both to General), the PS2 screen's four rows, then the 24 bindings in section 8's order,
  Restore defaults (also Triangle back). Direction bindings show their name ("LS up", "D-pad left"): the atlases have no direction
  cells. The menu context's other readers (the hub, the online pause overlay, the replay viewers) take the menu line
  as the game's own menus do.
- **Round RM1 (2026-12-21): the replay viewer's buttons.** The viewer holds the game's pads neutral and reads player
  1's presses itself (`PlatInputNeutralPresses`), and those came from the bindings' line, while its prompts (in menu
  context) showed the menu line: with Menu back = Circle the prompt showed Circle for Leave, but Circle changed the
  speed and Triangle left (the user's 0.9.8 report). `PlatInputNeutralPresses` now gives, in menu context (not
  classic), the presses of the menu line (by position, menu_back's swap, the fixed menu keys), in gameplay the
  bindings' as before; both are drained at each call. The viewer and the online intro's skip read it. pc/ui's key
  caps without a picture (`KeyName`: the Linux build, a key with no cell) name the key `PlatInputKeysFor` gives (the
  menu keys in menus) before the bound key.
- **Tests.** `tools/pc/menus_selftest.sh` (the idle and the filter: 55 checks). In round C2's scratch: an SDL
  virtual-gamepad test of input.c on Windows (2,218 checks: every source on every value with the page's swap, the
  menu line by position, Circle back, the context-following prompts and keys, the capture of directions, classic).

Measured in round C2 (lockstep runs on the user's disc):
- The classic race at -O0 and -O2 is identical to the reference; a default run (no classic) at -O0 and -O2 is
  identical to fork main's, although the idle acts twice in it: the classic ride's Cross held across the pre-event
  screen (frame 1902) and across the race's start (2054) reads 0 until released, and the race is the same.
- Windows, the navigation and the race through `pad=` items with Cross / Circle swapped and the d-pad's four
  directions scrambled in the bindings (the menus took them by position), and through `key=` items with K / L
  swapped and the arrows scrambled (the fixed menu keys): both races identical to the default run.
- The context through a Conquer the Mountain free ride (the CTM route, 4,500 frames riding, Triangle and Cross
  pressed): gameplay throughout the ride, the same contexts and rider states as fork main.
- Frames (scratch): the Controller tab top and bottom (Jump bound to "LS left" shows the name), Menu back staged to
  Circle (the B icon), the capture's help line, Steer left captured from `pad=+righty` ("RS down") and swapped with
  Tail press (both staged); with Circle back applied, the help bar's Previous is B, north does nothing on the page
  and east goes back.

## History: rounds CT and CT2

| # | The user's answer to round CT (paraphrased) | v2 |
|---|---|---|
| 1 | Menus: (b) | Decided: menus read the PS2 layout by position; **Menu back button: Triangle (PS2) / Circle** (General tab). Section 3. |
| 2 | Keyboard menu keys as proposed | Decided (section 3). |
| 3 | Replays read the menu keys | Decided: the post-race replay viewer and the online replay viewer are menu context (section 3). |
| 4 | J K L ; = L2 L1 R1 R2 | Decided (section 4.2). |
| 5 | One combined mode; no steering gap after the pre-wind | **The keyboard scheme is one setting: Spin layer / Classic.** The three v1 behaviour rows are gone. The layer is an exact state machine that spans Space press -> prewind -> release -> take-off -> air -> landing with no gap, keyed on the rider's real control and motion state (section 4.3). |
| 6 | PS2 stick curve as the default | Decided (section 7). |
| 7 | Triggers: today's dead zone as the baseline | Default press point 30 / 255 (11.8 %, today's), **release hysteresis 0** (today's behaviour exactly); the release row stays for tuning (section 7). |
| 8 | Rapid trigger: recommendation | An option, **off** (section 7). |
| 9 | Punch guard as context windows | Redesigned: an air-carry rule, a held-through rule and four tunable windows (rail exit 50 ms, jump 100 ms, landing 100 ms, prewind delay 50 ms), keyed on game states and the jump input; still a filter on the player's own pad before recording and sending (section 5). |
| 10 | Controllers: assignment, list, input test, per-controller settings | **New Controllers tab and controller page** (Settings / Dead zones / Test) replace the duplicated P1 / P2 rows; duplicates are detected and never read twice for one player (section 6). |
| 11 | Player 1 = the first controller to send input | Decided: first input, not first connected; then the last used one, by a takeover rule that a duplicate can never trigger (section 6.3). |
| 12 | Prototype dev build | Round CT-P builds it in parallel; this design's state machine is the target (section 4.6). |

Also new in v2: the filters run at the moment the game consumes a pad line (section 1.3); four tabs on the Controls
page (section 8); per-controller settings in `controllers.ini` (section 9).
