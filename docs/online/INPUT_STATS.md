<!-- Published copy of the working note online/INPUT_STATS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Input statistics: how often would rollback mispredict? (round N0d, 2026-12-04)

DESIGN.md §4.4: a client rolls back only when a remote rider's confirmed input differs from its prediction ("repeat
the last input"). How often that happens sets the rollback cost. No disc has human input recordings (PLAYBACK.BIG is
empty), so the PC port records them: a tester plays 3-5 races with the recorder on, and
`tools/online/input_stats.py` turns the files into the numbers below. **The results so far come from scripted runs:
bot input, not human. The user's races are still to be recorded (the last section).**

## For the user: recording your races

1. Build as usual: `SSX3_ISO=... tools/port/play.sh --build-only`. That also writes the new launcher
   `play\ssx3_record.bat` (`\\wsl.localhost\ssx\home\<user>\ssx\play\ssx3_record.bat`). It is `ssx3.bat` with
   `SSX3_INPUT_RECORD=1`.
2. Start `ssx3_record.bat` and play **3-5 ordinary races** the way you normally play: Race events, one player, a
   controller, ideally on 2-3 different tracks, finishing each one. Restarts and the pause menu are fine. A trick event
   (Slope Style, Big Air) as a 6th file would be a useful extra.
3. Quit the game the normal way (close the window). Each race is a file in `%APPDATA%\SSX3\input_records\`, named
   `<date>-<time>_<track>_e<event>_<n>.ssxin`, about 150-400 KB each.
4. **Nothing needs to be uploaded or sent.** The files are your own inputs, not game data, and they stay on your PC
   (`*.ssxin` is gitignored in the workspace). Tell the coordinator they are recorded. An agent then runs
   `python3 tools/online/input_stats.py` from WSL, which finds `/mnt/c/Users/<user>/AppData/Roaming/SSX3/input_records` by
   itself. Only the statistics text goes into this note. To keep a set apart, copy the folder to
   `\\wsl.localhost\ssx\home\<user>\ssx\play\input_records\` (gitignored) and name that folder on the command line.

The recorder costs nothing you can notice (below). It only reads the game, so the race is the same with it on or off.
`input_record = 1` in settings.ini also turns it on (docs/port/SETTINGS.md).

## What is recorded

- **Where:** `pc/record/inputrecord.cpp`, at a new hook `tick_input` (include/pc_hook.h, pc/hooks.tsv). The hook is in
  `cGame::update`, just before `cAI::update`: once per simulation tick, when the pads hold the input that tick reads.
  That is after `cSSXApp::preUpdate`'s `cInputPad::update` and, online, after `cInputSync::aiupdate`. On the PS2 the
  hook is `((void)0)`. Later the hook is also the online client's input seam: the quantise-decode of the local pad and
  the remote riders' inputs (DESIGN.md §4.1).
- **What:** for each human rider (`cAI::Players[0..1]`), the 24 values of its `cInputPad` (`Buttons[k].Value`). These
  are the values `cInputSync` samples and sends online (main/inputsync.h; `compressinput` sends `(int)(value * 255)`).
  Each record also holds the AI tick, the race clock (`cAI::EventTimerTick`), the AI state, and a "past the finish
  line" flag (`mFinishTime >= 0`). The value layout is INPUT.md's: 0-13 buttons (digital on the PC), 14-15 the analog
  triggers, 16-19 the right stick's half-axes, 20-23 the left stick's.
- **The file:** little-endian. A 64-byte header: "SSX3INP1", the version, the player count, a flag for scripted (bot)
  input (`SSX3_PAD_SCRIPT`) and lockstep, the track (`cBERaceDB::iLocationIdx`), the event, mode, path, humans, the
  start time and the build. Then 16 bytes per tick and player plus 4 bytes per value that changed (a 24-bit mask).
  The source file's header comment has the exact layout.
- **When:** from the race's pre-race intro to the end of the race. A new file starts on a new race, and on a restart
  once the countdown has begun. `cAI::commonInit` zeroes the AI tick once between the intro and the countdown, so a
  reader splits runs where the AI tick does not follow on. Records reach the file every 600 ticks (10 s), when the AI
  state changes, and at exit.
- **The rules it keeps:** it never calls game code, allocates nothing in the game's heap, and reads no EE clock, so
  lockstep virtual time stays the same. It reads its key with `PlatSetting`, not `PcSettingOr`: it has no effect on the
  game, which exempts it (pc/README.md "Classic"), so it also records with `classic = 1`.

## Evidence (scripted runs; fork 02be6bf0 + the round's patches)

| Check | Result |
|---|---|
| Classic gate (Linux), recorder off | identical: 3,000 race ticks |
| Classic gate (Linux), recorder on (`SSX3_INPUT_RECORD=1` through a wrapper; the recording kept in scratch) | identical: 3,000 race ticks |
| Windows exe, the gate's route (hidden, lockstep, classic, null audio), recorder on, tick log vs the reference | identical: 3,000 race ticks |
| Linux vs Windows recordings of that route | 3,336 common ticks (the Linux run ends at a kill, before its last write): every record identical |
| A whole race (synthetic analog bot, Linux): the file split | the 156 intro ticks + 15,909 ticks of countdown, race and end of race in one file; the next race in a new one |
| Cost, Linux (16,066 ticks) | 0.68 µs per tick mean (max 44.5); 28 writes, 34 µs mean (max 131); opening the file 0.37 ms (at the intro) |
| Cost, Windows (3,366 ticks; the save folder on `\\wsl.localhost`, a slow network path: upper bounds) | 1.04 µs per tick mean (max 6.2); 7 writes, 0.70 ms mean (max 0.87); opening 8.4 ms (at the intro) |
| Recorder off | one call and one compare per tick |
| `input_stats.py --selftest` (synthetic recordings with known answers) | all 16 checks pass: format round trip, change rates, quantisation (float32 product), run lengths, the band, 30 Hz, the rollback simulator, the union of 5 riders, the depth formula |

## Method (tools/online/input_stats.py)

- **Ticks that count:** the race itself (AI state free ride or race, the rider not past the finish line). Use
  `--all-ticks` for every tick, `--race-ticks LO-HI` for a window of the race clock, and `--humans-only` to drop bot
  files.
- **Quantisation:** every value as `cInputSync` would send it, `(int)(value * (2^bits - 1))` with the product rounded
  to float32 as the game does, at 8 bits (the 2003 format), 7 and 6.
- **Change rate:** the fraction of ticks whose quantised input differs from the tick before. It is reported for the
  whole pad and per group (buttons, triggers, sticks).
- **Misprediction under "repeat the last input":** frames arrive in order, once per tick. When frame T arrives, the
  client's prediction for T is the last confirmed input. If an earlier frame was mispredicted, the client predicted T
  again from it. If not, every later frame matched its prediction. Either way the prediction for T is the input of
  T-1. So a remote rider mispredicts at T exactly when its input changed at T: the change rate.
- **Rollbacks with 5 remote humans:** a client rolls back at T when any of the 5 changed. The tool measures this by
  playing 5 recordings side by side. With fewer files it uses one recording at 5 far-apart offsets (circular shifts).
  It also reports `1 - prod(1 - p_i)` for independent riders.
- **Depth at an RTT:** D = ceil(RTT / 16.7 ms) + 1 tick of lead margin, so 4, 7 and 10 ticks at 50, 100 and 150 ms
  (DESIGN.md §4.1). A client runs ahead of the server by its one-way latency plus the margin, and frame T reaches it
  one more one-way trip later. The cost per rollback is a restore (0.9 ms, DESIGN.md §2's high-water figure; the page
  journal's restore should be lower) plus D steps at 0.24 ms.
- **Cheaper inputs (levers, DESIGN.md §4.4):**
  - *30 Hz:* a sample every second tick, as the 2003 game's `numsamples = 2`.
  - *A sender-side band:* an analog value is sent again only when it moves `band` steps from the last value sent, or
    reaches rest or full deflection. A receiver-side dead band cannot work: any difference changes the simulation, so
    the band must define the input itself, and the local rider uses the banded value too (R4).
  - *Extrapolating predictor:* sticks extrapolated linearly, simulated exactly. A prediction made D ticks ahead stands
    until a confirmed frame differs.

## Results from scripted runs (bot input, not human)

**The classic route** (the gate's s0c script: digital steering at lx ±0.5, a held tuck, no buttons; 3,030 race ticks,
Windows file):

| | per rider | any of 5 remote | rollbacks/s |
|---|---|---|---|
| 8 / 7 / 6 bits (identical: the script's values are 0, ±0.5, ±1) | 4.5% | 20.9% (independent: 20.5%) | 12.5 |

Run lengths: mean 22.1 ticks, median 8. The extrapolating predictor is worse here (6.5% per rider): it overshoots
steps.

**A synthetic analog bot** (lx a slow sine plus a random walk, a new value every 2-6 frames, a held tuck, a jump every
3-6 s; race ticks 0-3,700 of a Linux run):

| | per rider | any of 5 remote | rollbacks/s | ms/s at 100 ms RTT (D 7) |
|---|---|---|---|---|
| 8 bits | 25.0% | 76.8% | 46.0 | 119 |
| 7 bits | 24.4% | 75.8% | 45.4 | 117 |
| 6 bits | 23.1% | 72.8% | 43.7 | — |
| 7 bits, band 2 | 21.8% | 70.7% | 42.4 | 109 |
| 7 bits, band 4 | 17.3% | 60.5% | 36.3 | 94 |

The bot changes its stick every 2-6 ticks by construction, so these numbers test the pipeline, not people. They do
show the arithmetic: with a per-rider change rate p, 5 remote riders roll back on 1 - (1 - p)^5 of the ticks. Already
at p = 5% that is about one tick in five. Coarser sticks help only as much as a human's stick dwells within a step.

## The user's races (2026-12-05, build 423e970d)

Four races a tester played with `play\ssx3_record.bat` (keyboard / pad as they normally play; the short second
file of each pair is the post-race part, 0-1,800 ticks):

| Recording | Track, event | Race ticks | per rider 8 / 7 / 6 bits | 7 bits band 2 / 4 | 30 Hz |
|---|---|---|---|---|---|
| 20261205-064553_1 | ARA1, Race | 9456 | 50.1% / 49.2% / 45.8% | 43.7% / 38.3% | 29.3% |
| 20261205-064844_3 | ASS1, Slope Style | 8079 | 39.7% / 39.1% / 37.2% | 35.8% / 32.6% | 24.8% |
| 20261205-065112_5 | ABC1, Rival Time | 11077 | 52.0% / 51.4% / 47.9% | 46.2% / 40.0% | 31.3% |
| 20261205-065427_7 | BRA2, Race | 9333 | 51.8% / 51.4% / 47.9% | 46.3% / 40.3% | 30.3% |

All files together (39,873 ticks, 665 s): the input changes on **46.5% of ticks** at 8 bits (sticks 38.5%, buttons
7.9%, triggers 1.3%; 27.9 changes a second); unchanged runs are short (mean 2.1 ticks, p90 4). Coarser sticks help
little: 6 bits 42.9%, a band of 4 36.2%, 30 Hz sampling 27.7%. Extrapolating the sticks predicts worse than repeating
the last input (47.2% vs 45.9% mispredicted).

**With 5 remote humans a client mispredicts on 93-99% of ticks** (any of 5 changed; 99.2% at 8 bits, 92.9% with a
band of 4): online, a rollback every tick is the normal case, not the worst case. With 1 remote human (the 2-player
N1 races), about 46% of ticks. The depth is the round trip in ticks plus the lead: about 4 / 7 / 10 ticks at 50 /
100 / 150 ms.

What it costs at today's measured speed (ROLLBACK.md part 4: about 0.55-0.6 ms per re-simulated tick with its
render and point, plus the restore): at 100 ms with 5 remote humans about 4 ms of rollback work per tick, which is
the sync test's "K = 4-8 every tick" row: Linux 0.61-0.77x and Windows 0.66-0.76x of offline fps (ROLLBACK.md §11).
The 0.90x target (DESIGN §4.2) is therefore not met for 6-human races by rollback cost cuts alone; the levers left
are the ones DESIGN §4.2.5-4.2.6 names: the render thread (pictures no longer wait for re-simulation) and the -O2
build (the update's 0.19 ms and the render's share), plus a band-of-4 sender rule (-10% rollbacks, invisible on a
stick). For 2-human races the cost is about half.
