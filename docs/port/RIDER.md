<!-- Published copy of the working note port/RIDER.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Rider pose and physics on the PC (round R1)

Round R1 (2026-12-03). A tester played fork 2200304d and reported that the riders sat halfway through the ground,
rotated wrong, with their feet away from the bindings; that tricks, wipeouts and handplants looked glitchy; and that
riders sometimes glided across the ground or fell through the track. Reference: the PS2 in PCSX2, Snow Jam race,
00:00:03 after GO. That reference used an HD texture pack, upscaling and a widescreen patch, so the comparison is of
poses, positions, board contact and animation only.

## Verdict: game state (the drafts' 32-bit masks), not render, not float semantics

The brief's three hypotheses, with what the evidence showed:

- **A, render (host/gfx/charcache.\*): ruled out.** The skinned meshes follow the game's own bones. In the frame
  records, the player's BootsA_H z-min is -230165.2 and BindingsA_H's is -230165.7. Frames show boots in the
  bindings once the bones are right. No charcache change.
- **B, game state (layout / ABI): the cause.** Two drafts had 32-bit masks:
  - func_0030F2B0, the animation blend: `unsigned long` masks, and `mask >> b` with b >= 32 (undefined on i386);
  - cAnimModel_compile: the part masks, `(unsigned long)-1 << (64-n-nb)`.

  On the EE, `long` is 64 bits. On i386 these masks dropped the upper bones, so the blend never drove the hips,
  middle spine, upper spine or neck: one distinct localRot over 3,700 ticks, the rest pose. The body then rooted at
  the board, and the leg IK (cRider_doLegIK) pulled the feet to their binding targets 67-84 units *below* the ground
  contact. Animation also drove the board root, which sat about 110 units to the side. S0e fixed both drafts (ulong
  masks, 14:18) plus cRider_loadRider's host offsets.
- **C, float semantics: no site in the rider's motion, animation or IK.** See "The FP trap switch" below. In 13,164
  rider-state dumps (6 riders), no NaN or Inf in pos, rot, ground normal, contact or velocity.

## Numbers

Method: a debug patch dumps every rider after cRider_updateSplit9:
- mPosition, mRotation, the ground normal and contact, SnowOffset and the surface type;
- the bones (local and world), the leg targets (boardChild ∘ BoardRelativePose) and the velocity.

The scripts live in the scratch dir: py/pose.py, ground.py, landings.py, falls.py.

**Start line (Gate, t=60), all 6 riders, Linux build lr1 (S0e's drafts + R1 patches):**
- |foot - binding target|: 0.00-0.01 (both feet, every rider);
- feet +10.0..+14.0 above the ground contact (along the normal); board root +1.6..+3.1;
- hips +65..+70; head +82..+94.

The Windows hidden run (w2) gives the same values (board root +1.55..+3.03, feet +9.97..+13.38). With the old drafts
(build lfix), the feet were on the targets but the targets sat 67-84 *below* the contact; hips +0.3, head +10..+36.
Old loadRider + new masks (lorig) gives the same start numbers as lnew, so the masks were the cause.

**Frames:** at the user's moment (00:00:03), PS2 | Linux | Windows:
`$S/r1/R1/cmp_moment_final.png`.
Old drafts beside the PS2: `.../R1/cmp_moment.png`. A trick (stalefish grab, landed): `.../R1/zoom_trick.png`,
`grid_trick.png`. A wipeout and recovery: `.../R1/grid_wipe.png`.

**Rides.** The autopilot plus SSX3_AUTO_TRICKS=1, a debug option that cycles through four jump modes: a grab released
in the air, a grab held into the landing, a spin, and nothing. Snow Jam, 100 s at SSX3_SPEED=4, about 4.4 race
minutes, which covers the 3-minute ride.

| run | build | landings: none / spin / released grab / held grab | rider below the contact, packed snow | fall-throughs |
|---|---|---|---|---|
| cmpold | old drafts, plain autopilot | 94 landings, 0 wipeouts | median -0.7 | **29 (AI riders)** |
| cmpnew | new drafts, plain autopilot | 85 landings, 0 wipeouts | median -0.7 | 0 |
| fp2 | new drafts, tricks | 17/17, 8/8, 10/18, 5/20 clean | median -0.7, p5 -2.4, p95 +0.5 | 0 |
| v2 | new + R1 patches, tricks | 17/17, 4/4, 9/18, 3/21 clean | median -0.6 | 0 |
| win1 | Windows w2, tricks | 16/16, 3/3, 8/14, 3/21 clean | median -0.6 | 0 |

- **The P8d observation (every landing crashed) is gone:** every landing without a trick, and every spin, lands
  clean. A held grab wipes out, as it should. Released grabs wipe out when the landing comes within about 12-17
  frames of the release; that is the trick's unwind, and the user should check it in PCSX2.
- **The surface tolerance:**
  - On packed snow and ice, the rider's position stays within -3..+3 units of the ground contact (p1-p99); the
    larger excursions are 2-3 dumps of recovery right after leaving powder.
  - In powder (surface 2), the game's own SnowOffset sinks the rider: median -12.7, down to -50. That is the surface
    data's PowderDepth, by design; the depth still needs the user's eye in PCSX2.
  - A wipeout (ms 2) slides with the ground contact following it.
- **Fall-throughs** (falls.py): an air or wipeout phase that ends in a reset more than 3,000 units below the last
  ground contact.
  - Old drafts: 29 in one ride, all AI riders, starting 3,334 units from the player. A rider leaves the ground, passes
    the contact and keeps falling, wipes out mid-air, and resets back up the track.
  - New drafts: none, in 4 Linux rides and 1 Windows ride.

  So the play-test report of falling through the track came from the old drafts too. The rider's collision follows its bones, and
  the old drafts had the board root about 110 units off. The player never fell through in any run.

## The FP trap switch (SSX3_FPTRAP)

The code: `host/plat/fptrap.c` / `fptrap.h` (new), plus one line in `eekernel.c` HostThreadMain:
`FpTrapThreadInit()`, because MXCSR is per thread. The main thread is armed by the module's constructor (103). Off by
default; the PS2 build never sees it.

| env | effect |
|---|---|
| SSX3_FPTRAP=1 | unmask IE (invalid: NaN made, comiss on NaN) and ZE (x / 0) on the game's threads |
| =2 | adds OE (overflow) |
| =3 | adds UE and DE (underflow, denormal operands: where the EE's flush to zero differs) |
| SSX3_FPTRAP_MAX | distinct sites logged (default 64) |
| SSX3_FPTRAP_ABORT=1 | abort at the first trap |

**On a trap**, it logs one line per new site to stderr:
- `[fptrap] site N eip 0x.. IE|ZE|.. mxcsr .. code <8 bytes> xmm <low lanes of xmm0-7> bt <EBP return addresses>`.

Then it masks the exceptions in the trapped context, single-steps the instruction (TF) and re-arms. Linux uses
SIGFPE / SIGTRAP; Windows uses a VEH for 0xC00002B4 / 0xC00002B5 and single-step. Both chain to hwmap's handlers. A
per-site count summary prints at exit or SIGTERM. Symbolize with
`llvm-symbolizer-18 --obj=OUT/ssx3_host` (the scratch py/fpsites.py does it per site).

**Sites, SSX3_FPTRAP=1, the 4.4-minute trick ride (fp2: 65,680 traps at 35 sites):**

| function (caller) | count | what | status |
|---|---|---|---|
| Vec4Normalize (cBoardWakeFX_update, cBoardTrailFX_update) | 3,820 / 4,531 | zero vector: 1/sqrt(0) = Inf, 0*Inf = NaN; the EE's vrsqrt(0) = +max, 0*max = 0 | fixed (R1_02) |
| TriNormal_B6E0 (IsPatchInt) | 67 | degenerate terrain triangle; both builds flag it and skip it (inv > 10), the host left n.y / n.z NaN | fixed (R1_03) |
| cSpeedBoostFX_UpdateSpeedBoostTrail (boardwakefx.cpp ~6448) | 4,278 | `1.0f / max(|d|...)` of 0, then 4 x 0*Inf | S0g GP_03: `DIVF_EXPR` (eefpu.h; the PS2 keeps the plain division), hcmp1 identical; 0 traps after (MODES.md) |
| cSpeedBoostFX_render, setVtx_7A10 | 282 / 1,128 | `1.0f / ((n-1)*(n-1))` with n = 1; `acc / len` with len 0 | S0g GP_03, as above |
| cSSXAudio_Calc3DPos, Atan2_5930, cBankMonitorInstance_Update3D, cCrowdInstance_Update | 16-80 | 0/0 in the distance panning | open (sound/, not rider code) |
| tParticleEmitter_init, tParticleEmitter_calcBoundBox | setup | ZE / IE at emitter setup | open, harmless |

At =3 (denormals and underflow): mostly the audio mixer (MIXI_*, lpc), FX, the camera's Lerp and QuatToMat4. Also
cComputer_scorePath (ZE then IE, fixed by R1_04) and cRider_updateSplit3 (UE, harmless). After the R1 patches, the
=1 ride (v2) has 34,517 traps at 20 sites. The wake, trail and terrain-normal sites are gone; the speed boost, audio
and particle setup sites remain.

**The float-semantics choice: (a), per-site EE-semantics helpers.**
- The sites cluster in one shared helper (vu0.h Vec4Normalize) and a few FX loops. Nothing in the rider's motion,
  IK or collision needs an IR pass.
- FTZ / DAZ or round-toward-zero MXCSR modes are not justified by any rider evidence. The =3 sites are audio, FX and
  camera, with no visible effect found.
- (b), the IR pass, and (c), the MXCSR modes, stay available if a later symptom needs them. The switch is how to look.

## The patches (fork HEAD c1318d81; scratch .../r1/R1/patches)

Each patch is PS2 byte-identical by race/hcmp1.sh (B=r1b W=r1w): every unit it touches compiles to the same object.

| patch | what | hcmp1 |
|---|---|---|
| R1_01_layout_scriptcam_rider_rows | cScriptTargetAlgorithm::update read `rider + 0x1B0 / 0x1C0` (cRider mMatrix rows 1 / 2: retail 0x1A0, host 0x1C0) and `rider + 0x780` + 0x140: now `mMatrix.row[1]` / `row[2]` and `mAnimModel->ScaleVect` through a typed `vec_16A510(const t4Vector&)` overload | scriptcontroller.cpp identical; readability 4/5 before and after |
| R1_02_float_vu0_normalize_zero | vu0.h Vec4Normalize's host branch: a zero vector normalizes to 0 (vrsqrt(0) = +max) | boardwakefx, particle identical; vu0_equiv vu0.h 117 PASS before and after |
| R1_03_float_trinormal_degenerate | riderspheretree.cpp TriNormal_B6E0's host branch: the same for a degenerate triangle | riderspheretree identical; vu0_equiv unit 24 PASS / 1 SKIP before and after |
| R1_04_float_scorepath_divf | eefpu.h `DivF(a, b)`: div.s's division by zero (+-max) on the host, the plain division on the PS2; cComputer_scorePath's `calculateAheadDist(1) / len` (a standing rider at the start: Inf, then a NaN look-ahead position and score) | computer.cpp, rider.cpp identical; readability 4/5 before and after |
| R1_host_fptrap | host/plat/fptrap.c / .h + the eekernel.c hook | host only |

Builds: lr1 (Linux) and w2 (win32), both with --jobs 10 from HEAD, with S0e's drafts. trap_check: 0. cc_check
(--out w2): 0 fatal.

DivF in boardwakefx.cpp (the speed boost sites) changed the PS2 object, so it was reverted. Passing the WAKE_MAX
macro's result as a parameter evaluates it once, and the render's register allocation moved. Those sites need a
spelling that keeps the codegen.

## Open, and what needs the user's eye in PCSX2

- **Handplants** were not reached: the autopilot never entered MS_Handplant (5) in any ride. Rails: 4 dumps of
  MS_Railslide. Check a handplant and a rail on both.
- **Powder depth:** riders sink to SnowOffset -50 in powder. Compare the boot depth in deep powder.
- **Released-grab landings:** about half are clean (9/18 in v2). Is landing about 12-17 frames after releasing a
  grab a wipeout on the PS2 too?
- **AI resets near the finish:** when the player is far behind (44,000-78,000 units), AI riders reset in a loop at
  y ~159,700, about 3,800 before the finish line. Each one rides at speed on the ground, then resets (ms 3, cs 9)
  back about 3,300 units, every ~200 ticks. This is not a fall-through, and the cause is not known. Check whether
  AI riders far ahead of a slow player wait or loop before the finish on the PS2.
- The FX and audio NaN sites above, for a later round.
- The debug tools (scratch only, not for the fork): the zz_dbg_* patches (the pose dump, the blend log, the trick
  autopilot) and race4's autopilot input.c.

## The sit-down start (round GS1, 2026-12-21: the user's idea, a proof of concept to watch and refine)

The user's idea (2026-12-21): on the starts with no gate or no countdown, all riders sit, the countdown plays, and
the get-up is timed to complete as GO! appears; in Free Ride there is no countdown and each player gets up when
ready. Fork: pc/sitstart.cpp (new), three host-only hooks, rider_reset shared.

**The game's own sit.** The career's Big Challenges start sitting (CAREER.md): cRider::initForMission puts the rider
static (MS_Static), sets the gate control's state kGS_Sit and the control state CS_Gate; cGateControl::gainFocus then
plays kAID_SitCycle (the idle) instead of the gate rock. Each tick cGateControl::doSit reads the gate command (a
human's forward push: cPlayer::getControlCmd's Anticipate from input 26) and, on a push, plays kAID_SitToCruiseFwd
(the get-up) and goes to kGS_GetupFromSit; cGateControl::doGetupFromSit pushes the rider off at the get-up's halfway
(555.56 cm/s along its front, the gate's plain 20 km/h; MS_Ground) and hands it to CS_Cruise when the animation ends.
The get-up is 53 frames at 30 per second: 1.733 s, 104 ticks at the rider's time scale 1.

**Where it applies** (pc/sitstart.cpp Mode, from the race's mode and course only):

- *Every Free Ride*: Track Packs' standalone free ride (PcFreeRideStandalone) and every descriptor free ride
  (PcNetFreeRideOn: online Free Ride on any course, SSX 3's own included, and an offline SSX3_RACE one). Not the
  career's free roam (path 0) nor the online career's world (PcCtmWorldOn). No countdown (as before); each rider sits
  until its player pushes up, then the game's own get-up runs (doSit / doGetupFromSit unchanged). Online that is
  each player's own pad from the tick's input, so each gets up on its own.
- *The countdown courses* (kCountdownCourses, location 22's world): SSX Tricky's Untracked (TRK_UNTRACK) and Trick
  Tutorial (TRK_TRICK), SSX (2000)'s Untracked (OG_UNTRACK), every event but Free Ride. Today that is one start:
  Untracked's Slopestyle, which runs SSX 3's Happiness Jam (game mode 6, FREESTYLE.md 3.2), whose start skips the
  gate state's countdown (cGFGateState::gainFocus: modes 4-6); hook gate_countdown runs the race's countdown there.
  Trick Tutorial's Big Air and Untracked's Rival Challenge are not ported; they get it when they are. SSX (2000)'s
  Untracked has Free Ride only.

**Hooks.** rider_reset (cRider::initAlways's end: the event start, a restart, a heat, a Free Ride's finish-zone
reset) now dispatches in pc/hooks.cpp to the drop-in hold (pc/net/dropin.cpp, renamed PcNetDropInRiderReset) and
PcSitStartRiderReset, which sits a race rider as initForMission does (no speed). gate_sit (doSit) keeps a sitting
rider still and its sit cycle playing (an online finish zone's reset places the rider after initAlways: its
cleanupAfterPutAt pushes it and stops the current animation); it and gate_getup (doGetupFromSit) take over only in
the countdown start; gate_countdown (gainFocus) runs the countdown there. The
input bot (pc/net/netglue.cpp PcNetGlueBot: the race server's stand-in for an absent human, and the test autopilot)
holds the stick up while its rider waits at a Free Ride's sit (PcSitStartWaiting), so an absent player's rider gets
up at once and rides as before; it stays hands-off at a gate and at the career's Big Challenge sit.

**The countdown start, timed** (GS1's, kept as the descriptor's `sit_start 1`; round GS1c's below is `sit_start 2`,
what new races run). The countdown is the race's: 180 ticks, the beeps 3 / 2 / 1 at its ticks 0, 60
and 120, the riders let go (AIS_Race) on tick 180. The gate state's update sends the HUD its GO event at the start of
tick 180's frame and the HUD first draws GO! in tick 181's frame (measured: one software frame per tick, frame 2979
of the clip run, the frame after tick 181's update). So each rider's get-up starts on tick 78 (102 ticks before the
let-go, 18 after the "2" beep), plays its 104 steps at its natural speed (its sequence's time scale fitted to the
ticks left each tick: 1.0001 at its start, a get-up of another length would end on time too) and ends on tick 181,
GO!'s first frame. The rider is held static while it gets up and pushed off on tick 180 (the let-go), at the
get-up's 1.700 of 1.733 s, as the game's get-up pushes; it cruises (the player's controls) from tick 182, when the
game's doGetupFromSit sees the get-up over. The pad is not read while
sitting there, so a held button never starts it early. The AI rival gets up with the player. The event clock runs
from GO (race tick 0 until then), as before; the song starts at the pre-event's close as before (no change in the
music log at GO); the gate-drop sound plays at GO as in any race.

**Free Ride, measured** (Untracked's Free Ride from Track Packs, the pad's up held from pad frame 2700): the rider
sat from AI tick 0, got up from tick 258 (the tick after doSit saw the push) and was pushed off on tick 310, 0.883 s
into the get-up (the game's halfway rule), the rest of the get-up played while riding. Free Ride's session clock
runs while the rider sits (unchanged).

**Determinism.** Every input is simulation state: the race's mode and course, the AI's countdown, the riders' pads;
the hooks write only game memory (the gate state, the motion state, the velocity, the get-up's time scale), which
rollback snapshots carry. The file's own state is logging only. SSX3_SIT_TRACE=1 logs rider 0's get-up tick by tick.

**The descriptor's `sit_start 1`** (round GS1b, 2026-12-21; REPLAYS.md 19). GS1 keyed the start on nothing a log
records, so a log made before it (0.9.9 and earlier) re-ran another race on a build with it: a real 0.9.9 Free Ride
log on Untracked differed at race tick 30 (round RH1). Now the start rides on the descriptor, as REPLAYS.md 3.1's
rule asks of a gameplay change (`dropin 2`, `dropin 3`): a descriptor race (online, the viewer, a kept log's re-run,
an SSX3_RACE run) has the sit-down start only with `sit_start 1` (pc/net/race.h `PcRaceSitStart`); without it, the old
starts. The machine that makes the descriptor adds the line: the race server to the text its clients and its input
log take (pc/net/netgame.cpp ReadDescriptor) and race.cpp's own load of the same file, never a re-run (SSX3_NET_REPLAY:
the log's own descriptor decides) and not with SSX3_SIT_START=0 (`PcRaceSitStartEnv`). The hub writes nothing, and the
client's rules line leaves the key out (pc/hub/hubrace.cpp: not a rule, hub_check compares that line with the hub's
descriptor). A race from the menus (Track Packs' standalone Free Ride and Slopestyle) keeps no log: it has the start
unless SSX3_SIT_START=0, which no longer changes a descriptor race (the descriptor alone decides, the same on every
machine). The line goes into every descriptor a GS1b server makes (a few bytes, one rule for every event); the start
still applies only where `Mode` says. A build before GS1b refuses the key, as it must (it cannot ride the new start).
Each race's load logs `load: the starts: ...`, and a race the start would have had logs `the old start (the race's
descriptor has no sit_start ...)` once.

**The countdown start's roll (round GS1c, 2026-12-22; `sit_start 2`).** The user watched GS1's clips: Free Ride's
start is right as it is; the countdown's was awkward (the rider held still through its whole get-up, pushed off only
at GO). The user's ask: a bit of forward momentum as the rider stands up, the way Free Ride's get-up pushes off, so the
rider already rolls during the countdown, with the player's full control exactly at GO. pc/sitstart.cpp RollingGetup:

- *The get-up* is GS1's: from tick 78, its 104 steps fitted to end on tick 181, GO!'s first frame (kept: the push then
  falls where Free Ride's does, below).
- *The push*, as the game's doGetupFromSit pushes in Free Ride: once a tick's control pass sees more than half of the
  get-up played, the rider gets 555.56 cm/s along its front and MS_Ground. Counted on the race clock (kPushTicks: 49
  ticks before the let-go), so every rider, human or AI, is pushed on the same tick: **tick 131**, 11 ticks after
  the "1" beep, at the get-up's 0.883 of 1.733 s (Free Ride's own push measured 0.883 s too).
- *The roll*: the rider stays in the gate control (CS_Gate, kGS_GetupFromSit) with the get-up's crouch and no brake.
  Nothing reads the pad there: the gate command's one axis (the push forward) is ignored by the hook, and the cruise
  command, which holds the steering, jump, tuck, boost, tricks and reset, is only built in CS_Cruise. The AI's
  command is the same gate command, so it rides no line either. Measured: the face and shoulder buttons and the stick
  held from tick about 50 through GO (cross, square, circle, triangle, L1, R1, L2, R2, stick up-left) give the same
  riders' states, tick by tick to tick 180, as no input at all.
- *The controls at GO*: on the let-go tick (180) the hook hands the rider over as the game's get-up does at its end
  (CS_Cruise, or CS_NaturalAir in the air; the gate state back to the gate rock), so the cruise control reads the
  pad from **tick 181**, the frame that first shows GO!: the first frame with GO! on screen is the first that can show
  the player's input (the held cross put the rider in CS_Prewind on tick 181; the AI rival leaned from tick 181).
  Before, cruise was set on tick 182 and read the pad from tick 183. Tick 181 rather than 180: the player sees GO!
  drawn first in tick 181's frame (kGoDrawLag), the get-up ends there, and the let-go tick's own frame would show a
  steer one frame before GO! appears.
- *The roll's numbers* (Linux -O2 lockstep; from the push to the let-go tick's end):

| Start | Riders | Speed at GO | Rolled | Before GO |
|---|---|---|---|---|
| Tricky's Untracked, Slopestyle from Track Packs (mode 6) | 2 (player, AI rival) | 46.3, 47.0 km/h | 7.8, 7.9 m (5.6-5.9 m down) | rolling only; 1.0 m apart at the closest |
| the same course, an online Jam (mode 1, 2 clients) | 2 | 46.5, 47.2 km/h | 7.8, 7.9 m | rolling only |
| the same, a 6-human Jam (descriptor; ghosted) | 6 | 46.4-48.1 km/h | 7.8-8.0 m | rolling only; two lanes overlap (ghosted) |
| Tricky's Trick Tutorial, race and freestyle worlds (descriptor only) | 6 | 54.5 km/h | 9.5 m (4.6 m down) | rolling only; 1.8 m apart |
| Tricky's Untracked, race (rival) world (descriptor only) | 6 (1 human, 5 AI) | 43-44 km/h | 7.8-8.5 m | airborne from tick 172-174 off a lip, in the air at GO (CS_NaturalAir) |

- *Fairness*: Untracked's start is steep (about 45 degrees): the riders reach about 46 km/h by GO, as a Free Ride
  rider on the same start does when its get-up hands it control (52 ticks from its push there, 49 here).
  Every rider gets the same push on the same tick, so nobody gains on anyone; the lanes' own slopes differ a little
  (up to 1.7 km/h between Untracked's lanes at GO), as they did after GO before. Against GS1's start the race is the
  same one 49 ticks (0.82 s, about 8 m) further on at GO. No rider crashed, bumped, left the course or touched a wall
  before GO on any of them. The Untracked race world's airborne start and its overlapping lanes come from the converted
  start lanes; no menu or hub offers that world (Rival Challenge is not ported), so it is a note for when it is.
- *A Jam's second heat* (tools/online/track_check.sh --event jam, 2 heats, Untracked; PASS, 0 bad hashes): the
  riders sit on the same spot as in heat 1 and are pushed on the same tick, but the push leaves them at 15.7 km/h
  after its tick against heat 1's 20.6 (both riders alike), so heat 2 reaches GO at 43.2 / 43.9 km/h, 6.7 m rolled,
  against heat 1's 46.5 / 47.2 km/h, 7.6 m. The push goes along the rider's front (as the game's get-up push does),
  so the rider's front after the heat's restart is likely not along the slope as it is at the race's load; GS1's
  push at GO uses the same front (not measured). Within a heat every rider is alike; open (notes/TODO.md (private notes)).
- *The descriptor*: `sit_start 2` (pc/net/race.h kPcSitStartVersion), written by every race server and SSX3_RACE
  run since GS1c (PcRaceSitStartEnv), and what a race from the menus runs. `sit_start 1` keeps GS1's held get-up
  exactly (HeldGetup), so 0.9.10's logs re-run as raced; 0 or none, the old starts. Free Ride is the same under 1 and
  2. A build before GS1c refuses `sit_start 2` (0.9.10: "sit_start 2 (0-1)"). SSX3_SIT_START=1 (a test switch) gives
  GS1's start in a race from the menus and in a descriptor made on that machine; SSX3_SIT_TRACE=1 now also logs every
  countdown rider each tick from its get-up to 30 ticks after GO (pc/hooks.cpp tick_end; read only).
- *Round BC1b (2026-12-22), `sit_start 2` only* (online/MODES_ONLINE.md 29.7): on SSX (2000)'s Untracked the riders face
  14 degrees right of the hold's opening (`kFacings`), where the fall ends in a normal landing, not a medium one (over
  1,250 cm/s into the snow: the rider bent over on the hands for a second); Free Ride too. The computer's riders throw
  their first punch 120 ticks after GO, not from GO on. SSX3_SIT_TRACE=1 logs 4 s after GO now, with the animation, the
  landing's speed into the snow and the board's angles, and a Free Ride's start too.
- *Measured on the logs* (REPLAYS.md 19): a 0.9.10 online Jam on Untracked (`sit_start 1`, 2 clients) re-runs on GS1c
  to MATCH (544 motion and state hashes, 0 differ; the same log set to `sit_start 2`: MISMATCH at tick 150, the first
  hash after the push); GS1c's own online Jam (`sit_start 2`, 2 clients, 0 bad hashes on each) to MATCH (592; set to
  1: MISMATCH at tick 150); 0.9.10's and GS1c's online Free Rides to MATCH, each under both 1 and 2.
- *Clips* (local only, ~/ssx-scratch-backup/gs1c/review/, never in git): the countdown start in real time with
  sound, the get-up to GO at a quarter speed, GS1's and GS1c's starts side by side, a 3 x 2 frame strip (3, 2, the
  push, the roll, the let-go, GO!) with rider 0's distance and speed, and the two-client online Jam's log played in the
  viewer.

**Checks.** Offline Linux -O2 lockstep: Untracked's Slopestyle from Track Packs (the countdown start, 2 riders) and
its Free Ride (above). The sync test (SSX3_SYNCTEST=8, SSX3_SYNCTEST_WRONG=2: every second rollback mispredicted) on
both starts: 0 failures (the countdown start to race tick 400, a Free Ride's push and get-up to race tick 1,500).
Online loopback (tools/online/track_check.sh --event freeride on Untracked): server and client agree (0 bad hashes,
PASS), the client's rider up on tick 3 (its pad holds up from the start), the absent human's rider up through the
bot. SSX3_SIT_START=0 rides off at once as before. classic_check -O0 / -O2 identical. Not exercised: the sit after
an online finish zone's reset (no rider crossed Untracked's finish in the loopback's 150 s). Found on the way, not
this round's: `track_check.sh --event freeride --autopilot` desyncs at tick 30 on fork main as well (the client's
autopilot rider in a Free Ride; TODO). The review clips in
~/ssx-scratch-backup/gs1/review/ (never in git): the countdown start in real time with sound, its last 1.4 s and GO!
at a quarter speed, and a Free Ride start (the rider sits 4.3 s, the player pushes up).

**Other starts with no gate or no countdown** (for the user; unchanged):

- SSX 3's own offline Happiness Jams, backcountry Jams and peak challenges (game modes 5 and 6: no gate, no
  countdown, the riders off at once) and the career's free roam: the classic game, left as it is.
- Online, the backcountry's trick events (Backcountry Jam and Showoff) keep round DT's drop-in start (MODES_ONLINE.md
  16.7).
- Track Packs' Slopestyle on the timed courses (Garibaldi, Snowdream, Megaplex, Pipedream, Elysium, Mesa, Merqury,
  Aloha, Alaska) has the countdown; whether its worlds show a start gate was not checked (Tricky hides its gate in
  Showoff: HideStartGate runs from NoCountDown, TRICKY.md 49.2). SSX (2000)'s Megaplex start gates are an open item
  (OG.md 26.4).

**Open (for the user):** (round GS1c answered the countdown's push: at the get-up's halfway, the controls at GO); a
prompt to push up in Free Ride; whether Free Ride's clock
should wait for the get-up; whether a finish-zone or Select reset should sit the rider again (it does: it is the
game's reset for a new run); the countdown start on other courses.
