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
