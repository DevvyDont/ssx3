<!-- Published copy of the working note tracks/FREERIDE.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Free Ride as a standalone single event (round FR1, 2026-12-05)

Track Packs' Free Ride (FE.md) started SSX 3's free ride, `kGAMEMODE_FREERIDE` / `kGAMEEVENT_FREERIDE` (game mode 4,
event 12), on the single-event game path (1) on an imported track's `_F` world. SSX 3 has free ride only inside
Conquer the Mountain (the career's path, `kGAMEPATH_WORLDCIRCUIT`, 0), so the game behaved as in the career: its HUD
(collectibles and money), the race song stuck in its intro, and no end (the finish waited for the peak's transport).
Round FR1 makes it a real standalone event in pc/, on the game's own screens. Fork 39cfcdc2 + the FR1 patch.
Frames for the user: review/fr1/ (win32 -O2, hidden; 07 from the Linux run).

## 1. Recon: what free ride does in the career

| Part | Where | What it does |
|---|---|---|
| HUD | `cOVStateHUD1P::onUpdate` (host/drafts) | the HUD's widget flags are `D_00478078[event]`: event 12 = `0x1530C380` (0x80 collectibles, 0x100 money, the clock bit 0x4 off, no points 0x2); the points events (6-11) = `0x1530C006` (points top right, the clock) |
| Gate | `cGFGateState::gainFocus` | game modes 4-6 (free ride, the two peak challenges) skip the gate: straight to Riding |
| Music | `cSSXAudio::CountdownBeep` / `CountdownGateDrop` | the race song starts paused at beep 1 and leaves its intro (music state 36) at the gate drop: state 0, or 37 on the race music's first start. A free ride skips the gate, so the song stayed at 36 |
| Finish | `cGFFinishlineState` sub-state 2 | goes on by itself only for game path 0 and mode 4 (the career's transport); on path 1 it waited forever: the softlock |
| Finish overlay | `cOVStateManager_triggerFinishOverlay` | opens none for free ride |
| Results | `cOVStateManager_gotoOverlay`, `kGFSM_PostEvent` | the post-event route has no free-ride results |
| Pause | `cOVState_PAUSE_FREERIDE` (7 rows) | the career's pause menu (Transport, Session, Map ...); the single events use `cOVState_PAUSE_QUICKPLAY` (5: Resume, Restart, Audio, Options, Quit) |

How a single event ends: the finish line, the event's finish overlay (cOVStateManager_triggerFinishOverlay), then
the post-event results overlay, whose options (Restart, Quit, ...) are the game's (`cOVState_overlayOptionTextIDs`).
The points challenge (`kGAMEMODE_PNTSCHALLENGE`, the peaks' backcountry "score points" events) is SSX 3's own
one-rider points event and has all of it: `kOVSTATE_BASSSP_QUAL_FINISHOV` (the finish overlay with the points) and
`kOVSTATE_PEAKCHAL_RESULTS` (a one-rider results screen with a time / score pair and three options).

## 2. Design: free ride ridden, the points challenge shown

The run stays SSX 3's free ride (one rider, no gate, no rules, the `_F` world and its start; every test of
`kGAMEMODE_FREERIDE` while riding behaves as before) and is **presented** as the points challenge. No new screen.
The standalone predicate (`PcFreeRideStandalone`, pc/tracks/freeride.cpp): game mode free ride, a path other than
the career's, and an active Track Packs free-ride pick (location 22). The career never matches it.

| Hook | Site | What it does |
|---|---|---|
| `freeride_hud` | `cOVStateHUD1P::onUpdate` (host/drafts) | the HUD reads the points challenge's flags row and game mode: points top right, the clock (counting up: no target, no limit), the speed / boost meter; no collectibles, money or radar |
| `freeride_start` | `cGFGateState::gainFocus` (the gate it skips) | the race music's countdown cues without the countdown: beep 1's song start when none plays (a restart), then the gate drop's (resume, reset, state 0 or 37); not in a replay |
| `track_finish` (existing) | `cGameModeMan::raceFinish` (pc/tracks/results.cpp) | the rider's points (`Totals.TotalPoints`, 0 when not finished) become the final score, place 1, the results locked, the event done; the run's time kept |
| `freeride_overlay` | `triggerFinishOverlay`, `gotoOverlay`'s post-event case | the finish opens `kOVSTATE_BASSSP_QUAL_FINISHOV`; the post-event route takes `kOVSTATE_PEAKCHAL_RESULTS` |
| `freeride_screen` | their `onCreateScreen` (src/fe/fepopupmisc.cpp) | the finish overlay without run number or place; the results read "Freeride", the track, "Event Results", "Your time" and "Your score", with Restart and Quit (the third option hidden) |
| `track_pause_menu` (existing) | location.cpp | the single events' pause menu (with Restart) instead of the career's |
| `track_packs_return` (new, pc/fe) | `cRealFE::loadStartState`'s title case | after a free ride's Quit, Track Packs opens on that track's modes, Free Ride focused, instead of the title |

Restart and Quit are the game's own options. Quit leaves the game module; `PcPacksEnded` (pc/tracks/packs.cpp)
remembers the pick that ended, once, and the front end's start opens the browser with it. A race from Track Packs
still leaves to the title, as retail's single events do.

**The browser's start focus** (pc/fe/trackpacks.cpp): `cUIMenu::setSelectedByIndex` only stores the index before the
screen is focused and enabled, and a plain menu never applies it, so a browser opened at step 2 showed its first
mode. The focus is now applied once the menu takes it (`mPendingFocus`, in `onPreRender2D`). FE2's back from My
Rules opens the browser the same way, so it now focuses the picked mode too (not run this round).

**The dev autopilot** (`SSX3_TRACK_AUTOPILOT`, pc/tracks/race.cpp; N3D's finding, RACE.md §12): it lets go of the
pad once the rider has finished, the race is over (`AIS_EndRace`, `cAI::isRaceFinished`) or a replay plays or has
played (`cReplay::State` 1-9, 13, 14), so a pad script or no input drives the results; it logs each take and let-go.

## 3. Checks (Linux lockstep -O2 unless noted; fork 39cfcdc2 + the patch)

| Check | Result |
|---|---|
| Untracked, autopilot | music 36 -> 0 at the run start; finish at race tick 13,831 (as at HEAD); "FINISH!", the overlay "0 pts", results "Freeride / Untracked / Your time 03:50 / Your score 0"; the autopilot lets go at AI tick 13,832 |
| Garibaldi, a pad script with tricks (no autopilot) | 2,290 points on the HUD and the results, time 10:26 |
| Tokyo Megaplex, autopilot | 6,187 points, time 03:14 |
| Restart from the results | Yes -> a new run: music state 0, a song playing (before the beep-1 cue: state 10, no song); finish, results again |
| Restart from the pause menu | the quick-play menu (5 options); Restart -> a new run, 1,160 points |
| Quit from the results | Yes -> Track Packs, Untracked's modes, Free Ride focused; Cross -> a second free ride to its results |
| No softlock | every run reaches the results by itself after the finish overlay (Untracked, Megaplex: within the same 600-vblank log window as the finish, under 10 s) and leaves them on a pad press |
| CTM free ride (a new career's Peak 1 free roam, scripted, ridden from the start to the lodge prompt) | tick log identical to HEAD's (149 lines at `SSX3_TICK_LOG=30`), frames identical; its HUD unchanged (collectibles 0/5, $0) |
| Track Packs Race, Garibaldi (scripted) | tick log identical to HEAD's (3,835 lines, race ticks 0-15,120) |
| classic_check -O0 / -O2 | identical, 3,000 race ticks |
| trap / odr / determinism (Linux -O0, -O2) | 0 / 0 outside the baselines / 0 findings |

**A descriptor race's results replay** (SSX3_RACE, Snow Jam, 1 human + 5 AI, `SSX3_TICK_LOG=30`): the replay behind
the results does **not** follow the race, with or without the autopilot. Rider 0 is 13 units off at replay tick 0,
726 at tick 1,200, 12,608 at 2,400; the riders end tens of thousands of units off. The tick logs of HEAD and FR1 are
identical (whatever HEAD's autopilot wrote during the replay did not change it), and a race with no autopilot at all
drifts as much (21,930 units at most over the first loop). So the drift is the replay's own (its recorded input on
the host), not the autopilot's. In both autopilot runs the game faulted in the second replay loop (replay tick
2,250, 14,400 frames into the results); the run without the autopilot played three loops with no fault. With the
fix a scripted Cross leaves the results 1.8 s after they open ("back to the menus (the player's choice)").
*Round G2:* the drift and the fault were the descriptor race's (pc/net/race.cpp: the unpinned attributes and the
per-rider AIrand streams outside the replay frames); fixed, the replay now equals the race tick for tick (RACE.md §12).

## 4. Open

1. ~~**The replay drift and the second-loop fault** above~~: fixed in round G2 (online, RACE.md §12): a descriptor
   race's replay used the player's own attributes and lost the per-rider AIrand streams; it now follows the race.
2. **Points in free ride** are SSX 3's trick points (`Totals.TotalPoints`); no target, medal or record table: the
   results show the run only. A best-points record per track could use pc/tracks.txt (the race records' file).
3. **Text**: the results' title is the game's "Freeride" (`kT_CMNStateFreeRide`); "Free Ride" would need a PC string.
4. A retail peak's standalone free ride (from Single Event) would add its own source to `PcFreeRideStandalone`.

## 5. Laps in free ride (round FR2, 2026-12-05)

The user's F4 (PLAYTEST_USER_1.md (private notes)): on Megaplex a free ride showed no "X LAPS TO GO" and ended "at the position above
the finish line". Fork 36c2cf94 + the FR2 patch.

**Cause.** The lap gate's switch (`LapsOn`, pc/tracks/race.cpp) asked for `kGAMEMODE_RACE`, so in a free ride none of
it ran, though the `_F` world carries the gate (`lap gate 4 pass(es) of 137842 cm, marker 3612 cm` at load):
- no laps in the distance left (hooks `track_path_init`, `track_path_dist`), so the path events (the finish) were
  not held back to the last lap;
- no lap counter, so no lap texts, and LapBoost lifted on every pass (no last-lap pass-through).

With no lap offset the path events fire at any new low of the measured distance left
(`cRider_checkTrackPathEvents`), and the measure is the rider's xy against the race line (a 2D intersection). At HEAD
the autopilot's free ride ended at race tick 11,673 (03:14, 6,187 points), just after its third lift, at the tube's
top: (109, -4,798, 3,261), about 22 m in xy from where it had just passed the finish line at the tube's bottom
(race tick 11,520: (-252, -6,954, -45,188)). [I: the top's xy there measures past the finish; a player's line
decides on which pass it happens.]

**Tricky's rule** [verified: SLUS_203.26]. Free ride runs the laps as a race does:
- The lap counter's start (0x116fac .. 0x117008) tests the course alone: 4 when the course word (0x32DE88) is 8,
  Megaplex, else 0; no game-mode test.
- The race-line events (0x11a348) process the marker (code 13: the message, the counter's drop) and the finish
  (code 10, only at counter 0) unless the race manager's +52 object is set. That object's code loads
  `data\tutorial\%s%02d.inp`: the tutorial. A tutorial's finish only sets the object's done flag (0x14d930).
- The finish (0x11da40) reads the word after the course (0x32DE8C; [I] the game mode) only to flag values 3 and 5
  with a zero time; it runs in every mode but the tutorial.

So in every Tricky mode but the tutorial, Megaplex is the start section plus three laps.

**Fix.** `LapsOn` now runs the gate in a race or a standalone free ride (`PcFreeRideStandalone`, which needs an
imported track's Track Packs pick). Showoff is unchanged (no gate). Tricky's evidence says its Showoff runs the laps
too: see §6. Megaplex is the only one of the 11 compiled tracks with a `lap_gate` behaviour.
Every other course's free ride is unchanged (no gate: `LapsOn` is 0 as before).

**Checks** (Linux lockstep -O2, the autopilot, the FR1 mount snapshot):

| Check | Result |
|---|---|
| Megaplex free ride | the lap marker at race ticks 960, 6,120, 11,460, 16,500 (counter 4 -> 3 -> 2 -> 1 -> 0); "3 LAPS TO GO", "2 LAPS TO GO", "FINAL LAP" on the free-ride HUD; three lifts, then "Tricky's lap counter 0: LapBoost lets it through"; the finish at race tick 16,663 (04:37, 10,267 points); the overlay, then the results (Restart, Quit) |
| Frames | review/fr2/: the three texts, frame 03 (FINAL LAP at 03:13, 6,187 points: where HEAD's ride ended), the finish, the results |
| Megaplex Race (Track Packs, 6 riders, SSX3_CLOCK fixed) | tick log identical to HEAD's: 15,949 lines in common (the race to the autopilot's let-go at AI tick 19,656, then the results' replay loops), the same 23 lap-marker lines. Without a fixed clock two runs of one build differ at race tick 0 (the AI riders' start offsets) |
| Garibaldi free ride (no gate) | tick log identical to HEAD's (497 lines), the finish at race tick 14,890 and the results as at HEAD |
| Megaplex free ride before HEAD's finish | tick lines identical to HEAD's up to race tick 11,640 (195 lines): the ride is the same, only the gate differs |
| classic_check -O0 / -O2 | identical, 3,000 race ticks |
| elf_check | the hybrid build byte-identical to retail |
| trap / odr / override / cc | 0 / 0 outside the baselines (-O0, -O2) / 0 findings (26 overrides, 56 hooks) / 0 fatal |
| determinism audit (Linux -O0, -O2) | 0 findings |

## 6. Open (FR2)

1. **Showoff on Megaplex**: Tricky runs the laps in every mode but the tutorial (§5), so Tricky's Showoff on Megaplex
   would be three laps with the texts. The port's Showoff (`_S`) still rides it as before: no laps, the finish on the
   first new low of the distance left, LapBoost on every pass. Whether Tricky offers Showoff on Megaplex at all
   (its event list) was not checked. A user decision: run the gate in Showoff too (one more mode in `LapsOn`).

**Resolved (main, 2026-12-05, memory track-mechanics-from-data):** Tricky offers Showoff on Megaplex (the user's
mode list: every course but Untracked, Pipedream and the tutorial), and its lap rule has no mode test, so Showoff on
Megaplex runs the laps too: `LapsOn` gains Showoff when round T5 makes Freestyle runnable on imported tracks (a T5 gate
item). Nothing changes now (Freestyle is disabled for imported tracks).

**Done (round T5F, FREESTYLE.md):** `LapsOn` includes a standalone Freestyle; Megaplex's Freestyle counts its laps
(the marker 4 -> 3 -> 2 logged) and its checkpoints repeat once a pass.

## 7. Online Free Ride's finish zones on the imported courses (round FZ, 2026-12-14; fork issue #80)

The online lobby's Finish zones setting is now the host's on the Track Packs courses too (MODES_ONLINE.md 26). An
imported course's finish zone is the finish event on its race line, which the importer reads from the source game's
data (Tricky's track code 9, SSX (2000)'s race-line code 10) and the compiler writes into the `_F` world's path file.
All 20 courses have one, and an offline run reaches each (Elysium Alps and SSX (2000)'s Elysium with the input bot).
Tokyo Megaplex's finish counts after its three laps (section 5), online too, and a reset there restarts the laps.
Past the line every course ends in a closed finish area, where the rider rides around until the player presses the
reset button. A course built without a race chunk (compile.py's stand-in path, no events) would have no finish zone,
so the setting would change nothing there. The standalone (offline) free ride (sections 1-4) is unchanged: its
finish line still ends the run with the results.

## 8. A reset moves the music to the next song (round AU2, 2026-12-15; fork issue #92)

The user's 0.8.1 play test: in Free Ride one song played the whole session; a reset should move to the next song, as
the career's free ride and the peak events do at a transition spot (AUDIO.md "The Marathon's music": each station's
music trigger).

**The game's rule** (the world painter's music triggers, `func_0028D988`, the region the focus rider enters): a
transition spot's trigger 18, in free ride outside the peak challenges and once the last region was left
(`mMusicTriggerReady`), records music state 18 (`cSSXAudio::SetLastMusicState`) and, when that changed, calls
`cSSXAudio::SwitchToNextSong(0)`: the playing song gets state 18 (its ending), fades out over 2 s (unless the DJ
speaks), the playlist's next song is picked (`PickRandomSong`) and started 2 s later (`PostMusicRequest`, state 0).
With an arcade line playing it tries again 100 ms later. A Free Ride on one course passes no such spot.

**Built** (pc/freeridemusic.cpp; hooks `player_reset_sound` in `cSSXAudio::PlayerResetEvent`, after the reset sound,
and the shared `snd_update`; no setting, classic = 1 the PS2's): in Free Ride (Track Packs' standalone free ride,
`PcFreeRideStandalone`; online's and a descriptor's, `PcNetFreeRideOn`, on SSX 3's courses, the backcountry and the
pack courses) a local human's reset outside a replay asks for the next song: the reset button, an automatic reset
(`cRider::checkForReset`, `PlayerResetEvent`'s only caller), and online's finish-zone reset (section 7; pc/net/
freeride.cpp `Respawn`, first-run ticks only). The next audio update makes the transition spot's move:
`SetLastMusicState(18)`, then `SwitchToNextSong(0)`. The career's free ride (Conquer the Mountain) keeps the PS2's
rule: its spots only.

**Two resets close together make one change.** While a switch is under way (the old song in its ending, then no song
until the next one starts, about 2 s) a reset asks for nothing more (the log says so); once the next
song plays, the next reset moves on again. A song is never skipped unheard. Without music (no song comes) the switch
is over after 600 race ticks.

**Online: presentation only**, each machine's own music. `PlayerResetEvent` is a sound seam call
(pc/net/sndseam.cpp): run once in a first-run frame, never again in a re-simulation; the switch runs in
`cSSXAudio::Update`, the sound's own call.

**Tests** (Linux lockstep -O2; Snow Jam's Free Ride from a descriptor (location 0, mode 4, event 12, `freeride 1`),
the reset button at race ticks 1,500, 1,620, 3,000 and 4,500, `SSX3_MUSIC_TRACE=1`):

| Run | Result |
|---|---|
| Offline | 1,500: the next song ('Good' ends at 1,501, 'Screw Up' from 1,622); 1,620: held (the next song had not started); 3,000: 'Jerk' from 3,122; 4,500 (state 1): 'Knows' from 4,621. 3 switches, 1 held |
| Sync test (`SSX3_SYNCTEST=8`, `SSX3_SYNCTEST_WRONG=2`) | 0 failures over 5,591 rollbacks; the same 3 switches and 1 held, each once, the same songs at the same ticks |
| Online loopback (tools/online/track_check.sh --retail --event freeride --humans 1 --reset-at 1500,1620,3000,4500) | PASS: 299 hashes, 0 bad; the client: 3 switches, the reset at 1,620 held (the next song's request pending) |
| Windows -O2 (lockstep, D3D11) | the same lines; a video of the reset and the song change in the round's scratch backup (final/shots) |

Not run live: Track Packs' standalone free ride (the FE's route; the same hook, only `PcFreeRideStandalone` differs).

**Round MUS (2026-12-15; fork issue #95): one switch at a time, again.** Long sessions showed the rule above broken in
two cases: a switch held by an arcade or DJ line (`RetrySwitchToNextSong` every 100 ms) and the gap after a switch
(state 18 clears `mSongPlaying`) did not count as under way, so later resets made two or three switches at once (each
picking a song and restarting the last pick), and under a long line the retries filled the monitor's 48 callbacks and
the music stopped changing. Fixed in pc/freeridemusic.cpp; with the mountain radio a reset now changes nothing. The
song pick is the PS2's (AUDIO.md, "The song order, and the next song between heats").

**Round RM1 (2026-12-21): only a full reset, and a song plays 2:30 first.** The user's 0.9.9 report: online Free Ride
changed the song at every bail or manual respawn (Tab, the Share button); the song should change only at the full
course reset to the start, and no sooner than 2 min 30 s after the last change (Super Pipe's and Big Air's runs reach
their finish zones every 30-60 s).
- **The game's own rule** (above): resets never change the song in SSX 3's free ride, only its transition spots. The
  reset switch was ours (round AU2), and offline too: Track Packs' standalone free ride changed songs at each reset.
  Fixed there as well: offline (classic or not) the resets keep the song again, as SSX 3 does; its full reset is the
  game's own Restart, unchanged.
- **Now** (pc/freeridemusic.cpp): the hook `player_reset_sound` is gone (it moved on at every reset: the reset
  button away from a finish zone, an automatic reset, a bail's). Only online's (and a descriptor's) finish-zone reset
  (section 7, `Respawn`: back to the start as a new run) asks for the next song, for the rider this machine shows
  (`PcNetViewRider`: its own, or the rider it watches: REPLAYS.md 16). And only once the playing song has played
  2:30 of race ticks since it started (any song's start: the session's first, a switch's, the next after a song's
  end; hook `music_song`); an earlier one keeps the song and says so in the log. `SSX3_FREERIDE_SONG_MIN=S` (tests):
  S seconds instead. One switch at a time (round MUS) still holds.
- **Measured** (Linux -O2 loopbacks, `tools/online/track_check.sh --retail --event freeride --humans 1 --finish 1`:
  Snow Jam, the fixed ride, the reset button every 15 s from race tick 4,800, and at 1,500 and 3,000):
  fork main, a 200 s session: each of the 10 resets changed the song (12 songs started); RM1, a 420 s session: the
  other 24 presses of the reset button kept the song, the one finish-zone reset (race tick 15,601, after the finish
  line at 14,821) changed it ('Deep' from 15,726); 3 songs started in all (the session's, the start's, that one). With
  `SSX3_FREERIDE_SONG_MIN=300` the same reset kept the song (its log: the song started at race tick 350,
  254 s earlier, under 300 s). Every run PASS, 0 bad hashes.

## 9. The sit-down start (round GS1, 2026-12-21; port/RIDER.md "The sit-down start")

Every Free Ride now starts sitting: Track Packs' standalone free ride and every descriptor (online) Free Ride, SSX 3's
courses included. The rider sits in the career's Big Challenge idle (kGS_Sit, kAID_SitCycle) with no countdown, as
before, until its player pushes up; then the game's own get-up (kAID_SitToCruiseFwd, 1.733 s) runs and pushes it
off at its halfway. Measured on Untracked: the push read on AI tick 257, the get-up from 258, pushed off on 310.
The session clock runs while the rider sits. A reset to the start (a finish zone's, Select's) sits it again: it is
the game's reset for a new run (cRider::initAlways). Track Packs' Untracked Slopestyle (game mode 6) gets the timed
countdown start instead (RIDER.md). Open for the user: a push-up prompt; the clock waiting for the get-up.
