<!-- Published copy of the working note online/REPLAYS.md (privacy-scrubbed and regenerated): do not edit it here. -->

# Replays: design v1 (round RY, 2026-12-17)

Status: **design v1, waiting on the user's answers (section 10).** A minor 0.9.x feature (0.10.0 is Conquer the
Mountain co-op). The ask (the user, 2026-12-17): save replays of events; the game plays a replay from a code; the
website gives a run's or an event's code to watch in the game. The user wasn't sure about the technical concerns, how
long to keep replays or how big one is: this note works those out, with numbers measured in round RY. A scratch
prototype proves the viewer (section 6.1).

Read with: LEADERBOARDS.md 3 and 12 (the input log, the hub's kept logs, the re-run tool), DESIGN.md 4.6-4.7
(determinism), RACE.md (a race from a descriptor) 13-16 (nametags, spectating, its HUD), HUB.md 22.5 (the code
keyboard), 40 (the internal API), 42 (kept logs), 60 (the Last match panel), WEB.md 4 (the routes), RANKED.md 7.4 and
SOCIAL.md 2.5 (privacy), OPS.md (private notes) 17-18 (the box's kept logs, packs).

**What the design decides on its own (the user may overrule):** a replay is the race server's input log re-simulated
by the game, never a video (1); one code per match, all its heats and riders (4.1); a replay plays on later builds
and stops itself where the race changed, and the box re-checks only the saved ones at each release (3.2); the log
gains a motion hash so a change to the state hash alone doesn't end replays (3.1); the viewer runs offline once the
log is downloaded (5); names come from the hub at viewing time, never from the file (4.3); replays sit outside the
nightly backup's 14 copies (8).

## 1. What a replay is

- **The input log** every race server already writes (`runs/<race>/inputs.ssx3il`, LEADERBOARDS.md 12.1): each human
  slot's 24 pad values and flags for every tick (an absent rider's bot commands included), the descriptor with the
  names blanked, each heat's first tick, the host's end, the crossings, and the server's state hash every 30 ticks.
  The AI riders need nothing: the seed and the simulation make them.
- **The game re-simulates it:** it loads the course from the descriptor, starts the race with no server, feeds each
  tick's frame from the file and compares its own hashes with the file's every 30 ticks. A real difference (3.1)
  stops the replay there: the file proves how the race went, so a build that would show another race can't pass.
- **Not a video:** a 4-minute race of six is 40-160 KB (2), a video 50-100 MB. No GPU on the box, no disc data
  leaves it, the viewer is free to move the camera.
- **SSX 3's own replay** (PS2, `cReplay`, src/replay/): key frames (80 KB state blocks, about 0.8 MB in all) plus each
  player's command cache, played after the finish with 9 cameras (Web-cam, Manual, Near, Mid, Far, the 2:00 / 10:00
  / 4:00 / 8:00 angles) and the course's replay camera triggers; it saves to the memory card. Online it already plays
  behind the results, with a cache for every human (SESSION.md 22.4). It can't serve a download (it lives in the
  game's heap, from snapshots of this machine's race), but its cameras can serve the viewer (5.3).

## 2. Sizes

Measured in round RY (Linux loopbacks on fork main: one client riding a person-like pad, see below; the other human
slots on the server's bot, AUTO), the file as the race server wrote it:

| Event | Length | Slots (person + bots) | The file | Per person | Every slot a person (estimate) |
|---|---|---|---|---|---|
| Race, Snow Jam | 18,083 ticks (5:01) | 1 + 5 | 41.4 KB | 85 B/s | 6: about 160 KB (4 minutes: 130 KB) |
| Jam, R&B Slopestyle, 3 heats | 32,109 (8:55) | 1 + 3 | 64.0 KB | 72 B/s | 4: about 165 KB |
| Showoff, The Junction Super Pipe, 3 heats | 14,349 (4:00) | 1 + 1 | 25.9 KB | 84 B/s | 2: about 45 KB |
| Track Packs Race, Garibaldi (Tricky) | 24,382 (6:46) | 1 + 5 | 59.3 KB | 85 B/s | 6: about 220 KB |
| Marathon, Peak 1 (stopped at 16:31: the pad script ran out before its finish) | 59,490 (16:31) | 1 + 5 | 150.4 KB | 86 B/s | 6: about 530 KB |
| (round L4) Snow Jam, the tests' ride (forward, a jump every 5 s) + 5 bots | 14,107 (3:55) | 6 | 15.3 KB | | |

- **A person's pad** changes on 46.5 % of ticks (INPUT_STATS.md, the user's four races); round RY's pad script
  changes on 39 % (the left stick a random walk, tuck, jumps, grabs). It costs **72-85 bytes a second** a rider in
  the log's run-length coding (less between heats); a bot's slot 4-10 B/s; the state hashes 16 B/s; the descriptor
  and header about 1.1 KB (a Track Packs race's track line adds 80 bytes).
- **So a match of N people takes about N x 85 B/s plus 16 B/s:** 20 KB a person for 4 minutes. A Race of six about
  130 KB, a 3-heat Jam of four about 165 KB, a 17-minute Marathon (Peak 2) of six about 540 KB. gzip or xz save
  20-30 % more; not worth a format change. A download of any of them is nothing.
- **The box's real numbers** (top-10 logs kept since 0.6.0): the coordinator can read them (section 11, commands).

**Storage on the box** (every match kept; the alpha's match count is not in the notes: 50 a day assumed, the
commands in 11 give the real one; 10x for a public season):

| | per day | per month | 1 year |
|---|---|---|---|
| alpha (50 matches a day, 3 people and 5 minutes each: about 80 KB a match) | 4 MB | 120 MB | 1.5 GB |
| 10x (500 a day) | 40 MB | 1.2 GB | 15 GB |

Storage is not the constraint: the box's disk takes even 10x for a year. Two cautions: the nightly backup keeps 14
copies of state/, so replays live outside it (8); and what limits a replay's life is the build (3).

**Retention options:**

| Option | Kept | Cost (10x) | Note |
|---|---|---|---|
| A. 14 days (today's runs/ folders) | every match | 570 MB | nothing to build but the code |
| B. 30 days, saved ones longer | every match 30 days; a rider's "Save" keeps it while it still plays | 1.2 GB + the saved (20 a rider: 1.6 MB) | **recommended** (Q-RY1) |
| C. Forever | every match | 15 GB a year | grows without end; a gameplay change ends old ones anyway (3) |
| D. Saved only | what a rider saves, plus the top-10 runs' logs (today's) | under 50 MB | a code exists only after Save |

## 3. Builds: the hard part

A log re-simulates only on the simulation that made it: the same code, the same disc data (the data hash), the same
race tables, the same converted course (a Track Packs race's content hash). Today the race server refuses any other
build id (`[replay] REFUSED`), and the build id changes with every commit: with two releases a day in the alpha
(13 releases from 0.6.0 on 2026-12-11 to 0.9.1 on 2026-12-17), a replay tied to its build lives about half a day.

### 3.1 Measured: do older releases' logs still play on today's build?

Round RY built 7 releases (0.6.2, 0.7.0, 0.7.3, 0.8.0, 0.8.3, 0.9.0, 0.9.1) and fork main 6777870b from their
commits (the logs since L4 come from 0.6.0 on), raced one Race (Snow Jam, 2 humans + 4 AI, the host's end at race
tick 6,000: 200 state hashes) and one Jam (R&B Slopestyle, 2 humans, 1 heat, about 12,400 ticks: 414 hashes) on each,
and re-ran each log on its own build, the next release and main, with the build check off (a scratch switch,
`SSX3_NET_REPLAY_ANY_BUILD`). Every log matched on its own build. On the later ones:

| Log made on | Race: next release / main | Jam: next release / main |
|---|---|---|
| 0.6.2 | 0.7.0: all 200 hashes differ from tick 30; crossings equal / main: the same | the same (414 differ); both crossings equal |
| 0.7.0 | 0.7.3 MATCH / MATCH | MATCH / MATCH |
| 0.7.3 | 0.8.0 MATCH / MATCH | MATCH / MATCH |
| 0.8.0 | 0.8.3 MATCH / MATCH | MATCH / MATCH |
| 0.8.3 | 0.9.0 MATCH / MATCH | MATCH / MATCH |
| 0.9.0 | 0.9.1 MATCH / MATCH | MATCH / MATCH |
| 0.9.1 | main MATCH | MATCH |

- **One break in 7 release steps, and it was the hash, not the race.** Round DS (0.7.0) added the riders' uber
  tricks to the state hash's group 9, so every 0.6.x hash differs on any later build. The race itself was the same:
  the frames (which hold the bots' commands, computed from the riders' state) are byte-identical from 0.6.2 to 0.8.3,
  and the crossings are equal. A strict state hash check throws away replays that would play.
- **What does break a replay:** a change to the event it shows. HB4 (0.8.3) changed every backcountry heat's start;
  DT (0.9.2) changes the backcountry trick events' start. Both are switched on by a descriptor line (`dropin 2`,
  `dropin 3`), so an older log, whose descriptor lacks it, re-runs the old start on the new build. Keep that rule for
  gameplay changes; it is what makes replays (and the kept logs' checks) survive releases. Round GS1b's
  `sit_start 1` follows it (section 19), and round GS1c's `sit_start 2` (the countdown start's new roll; 1 keeps GS1's).
  Round DR1's `leavers 1` (MODES_ONLINE.md 30) and `reset_loops 1` (tracks/TRICKY.md 52) too, and round DR2's
  `finish_clock` (MODES_ONLINE.md 31) with its numbers, so new numbers don't change a kept race either.
- **A whole race too:** a full 0.8.0 Snow Jam race (2 humans + 4 AI, to both humans' finish and the log's end,
  16,542 ticks) re-ran on main: 551 hashes, MATCH. And today's fork main (b50c33fa: DT and AK landed) re-ran
  section 2's logs from 6777870b, the 3-heat Jam (1,070 hashes) and the 3-heat Showoff (478) among them: all MATCH.
- **Not covered:** other events and courses, 6 humans, heats, rejoins. The checks of 3.2 cover whatever is kept.
- **Track Packs:** the converted course is part of a replay's identity (its content hash in the descriptor). Tricky's
  converter from 0.7.0 to 0.8.0 changed all 11 courses' hashes, from 0.8.0 to main one (Tokyo Megaplex); 0.8.3's OGS
  changed 4 SSX (2000) courses. A player's game holds only the current conversion, so a course's replays end when
  the converter changes that course, unless the change is drawn only: round AK (2026-12-17) changed 7 Tricky courses'
  hashes for their drawn objects and kept their boards through the manifest's `board` (LEADERBOARDS.md 14.5,
  checked unchanged races). The viewer takes the same map: a log of hash X plays on a conversion whose `board` is X.
  *(Round RH1, section 18: no longer. A kept board may be the user's choice where the ride changed (AK2); a log of
  another conversion plays only on one whose manifest lists its hash in `replays`, a proven identical race.)*

**The log's version 2** (round RP1): beside the state hash, a **motion hash** every 30 ticks: the riders' position,
rotation and velocity groups only (+8 bytes per 30 ticks, 16 B/s), whose definition changes far less often, and a
`hash_version` header line. A state hash that differs where the motion hash matches is a hash change, not another
race: the replay plays on. Version 1 logs (0.6.0-0.9.x) fall back to the crossings and the heats' results.

### 3.2 What happens to old replays at a release

| Option | What | Verdict |
|---|---|---|
| a. Refuse ("Made on 0.9.1") | the client compares build ids | simple, but a replay lives until the next release (hours to days in the alpha) while the measurement says most would still play |
| b. **The client plays and checks** | the client plays a log of any build with its data and tables hashes and course; it compares the hashes as it goes (3.1's motion hash in v2) and stops at the first real difference: "This replay changed with 0.9.2" | **recommended**: free, and the log carries its own check |
| c. **The box re-checks the saved ones** | at each release the box re-runs the saved replays (and the top-10 logs) on the new release's server, as OPS.md (private notes) 17's `inputlog-check` does; each gets "plays" or "changed in 0.9.2" for the website and the Replays page; dead ones go at their expiry | **recommended** with b: a small set |
| d. Old simulation on demand | the launcher downloads the release that made the log (the box keeps releases; a game zip is 16.8 MB) into a side folder and starts it in viewer mode | later, if the user wants old replays: only releases that have the viewer; a Track Packs race also needs that release's conversion (minutes, from the disc) |
| e. Render a video on the box | the box plays the replay and encodes it | no: a GPU, disc data and bandwidth on the box |

- **The re-check's cost:** a log re-runs in 15-20 s on this PC (load included; the dev -O0 build; L4: 18 s for a
  4-minute race), so re-checking every match of 30 days at the alpha's rate (about 1,500 logs) would take 6-8 hours
  of a core at each release, twice a day: hence only the saved ones (c) and the client's own check (b).
- **A release note line** from the re-check ("replays: N of M saved still play") shows which change cost them, as
  the boards' epochs do (LEADERBOARDS.md 4).

## 4. Codes, privacy, abuse

### 4.1 The code
- **Format:** 8 characters from the lobby codes' alphabet (no 0, 1, I, L, O), shown `ABCD-EFGH`: about 40 bits,
  random, not derived from the race. Typed in any case, with or without the dash, through the game's code keyboard
  (HUB.md 22.5; a lobby code has 6). One code per match: all its heats and riders.
- **Rider and heat:** the viewer opens on the rider and heat the code came with when it came from a page (the
  website's link names them; a typed code opens on the best-placed human), and switches from there.
- **When a code exists:** at the match's end, for every match whose server wrote a log (Q-RY3).

### 4.2 Who sees and watches
- **Watch:** anyone signed in who has the code (the game is signed in anyway).
- **Listed:** the match's riders see it on the results screen and in their recent matches; the website shows it on
  the match page, on board rows with a log and on profiles.
- **Hide my stats** (RANKED.md 7.4) leaves the rider's matches off their profile, so their codes too; the match page
  and the other riders' lists keep it (the results are public facts there already).

### 4.3 Names
- The file has slots only (no names, ids or addresses: LEADERBOARDS.md 12.1), and stays so. The hub sends the names
  with the download, as the match page shows them: each rider's current name, "Deleted rider" for a deleted account,
  the character's name for an AI rider.
- **A rider who wants out** of a replay others watch: Q-RY4 (recommended: no per-replay hiding; the results already
  name them; a moderator removes a replay on request).

### 4.4 Abuse
- **Enumeration:** 40 bits (8.5 x 10^11 codes) against a few thousand live ones; lookups limited per account and
  per address (30 a minute, then 10 minutes locked, as the invite page's bucket); an unknown, expired and removed code
  answer the same.
- **What a code gives:** a file of pad values and a list of names already public on the match page. No address,
  account id or chat.
- **Removal:** a moderator removes a replay (`replays remove CODE REASON`, the internal API's write, mod_log); a
  removed board run keeps its log as evidence (LEADERBOARDS.md 12.2) but its code stops answering.

## 5. The viewer in the game

### 5.1 Where
- **The hub:** a Replays entry (the Profile tab beside Records, or the Play tab's More): "Enter code", then your
  recent matches and your saved ones, each with its track, mode, date, place and whether it still plays.
- **The results screen** (the Last match panel, HUB.md 60): the match's code, with Copy, and Save. Watch from there
  waits for the log (the server writes it at its exit, seconds after the podium).
- **The website's code** in Enter code (Paste works there: HUB.md 22.5).

### 5.2 Loading
- `GET /v1/replays/{code}` (8): the match's facts, the names, whether it plays on this build, the log's size; then the
  log itself. The game checks the build answer and, for a Track Packs race, that the course's content hash is in the
  player's packs, or a conversion whose `replays` names it (18; was its `board`, 3.1) ("Update Track Packs to
  watch" otherwise; a conversion that changed the course: not playable).
- The game loads the race from the descriptor as an online race loads it (no server, no lobby) and runs the log's
  frames: a third net mode beside client and server, "viewer", server-like for input (the frames from the file),
  client-like for presentation (the camera, HUD, nametags, sound).
- **Offline:** once the file is here nothing else is needed; the game may keep watched files in the save folder.

### 5.3 Cameras and controls
- **Follow a rider:** the chase camera on any rider, L1 / R1 to switch (today's spectating: RACE.md 13.4, 15).
- **The game's replay cameras** (1): Near, Mid, Far, the fixed angles and the course's camera triggers' replay set,
  one button to cycle, as the PS2's replay does. They must stay presentation only; the viewer's own hash check
  catches it if they don't.
- **Pause, speed** (0.25x to 4x through the vblank rate), **skip** (to the next heat, or 10 s on, at 32x without
  drawing), **restart**. Seeking back means re-simulating from the start at 32x (a 4-minute race in about 18 s); a
  snapshot every 10 s (about 4 MB each, ROLLBACK.md) would make it instant: later.
- **HUD:** the watched rider's (the spectator HUD, RACE.md 15), the nametags with the hub's names, the match's clock.
  The PA stays silent (as when spectating, RACE.md 16).

### 5.4 After the end
The log ends a few seconds after the last crossing; the viewer then shows the match's results from the download (not
the game's results flow) with Watch again / Back.

## 6. The proof (round RY's prototype)

### 6.1 What was run
The Linux game (fork main + a scratch patch: `SSX3_NET_REPLAY_ANY_BUILD`, `SSX3_REPLAY_RATE`; ~/ssx-scratch-backup/ry/
final/proof.patch), not the race server: no `SSX3_DEDICATED`, local slot 0, the software back end with frame dumps,
`SSX3_NET_REPLAY` = the log of a 6-slot Snow Jam race (one person-like pad, five bots; 18,083 ticks, 5:01), no hub,
no network. Today's replay path is the server's (frames from the file, the state hash compared every 30 ticks), so
the game ran it as is.

| Run | What it showed | Hashes |
|---|---|---|
| view1: follow rider 0 | the intro shot, then the chase camera on rider 0 with its HUD (place 6/6, clock, points, boost, progress) down the whole course to "FINISH! 00:04:51" (its crossing at tick 17,462: 4:51.0), the podium, the results | 602 compared, 0 differ: MATCH |
| view2: switch riders | the same log, spectating from tick 60 with three test presses: "SPECTATING P3 / P5 / P2", the HUD and place of each (2nd, 4th, 1st), a watched rider who finishes passes the view on | MATCH |

A third run took local slot 3 (`SSX3_RACE_SLOT=3`, no graphics): MATCH too, so the viewer can start on any rider.
Frames stay on this PC (~/ssx-scratch-backup/ry/final/shots/: two contact sheets). So rendering, the camera,
spectating, the HUD and the local slot don't touch the simulation: a log replays in the game exactly as on the
server.

**What broke or is missing** (each is RP1's work):
- **The end:** after the log the game runs its own flow: podium, results ("PLAYER 1", "PLAYER 2" and the characters'
  names), then the front end (here the dev selector). The viewer needs its own end (5.4) and the way back to the hub;
  the test scripts had to tell the game to exit.
- **Names:** blank in the file, so the results and nametags read "PLAYER 1"; the hub's names must reach the HUD,
  the nametags and the results card (4.3).
- **Spectating's rules:** switching opens only past the local rider's finish (or a test's `SSX3_NET_SPECTATE_FROM`);
  the viewer wants it from the first tick (the start rider is the local slot: any slot works, view3).
- **Speed:** at 32 vblanks a tick the game draws about one picture in six ticks (fine for a check, not for watching);
  the viewer plays at 1 and fast-forwards at 32.
- **The mode:** the replay is the server's path (`PcNetIsServer()` is true), so presentation that tests it (the
  standings, the transitions, the music keep: pc/net/match.cpp) is off; a "viewer" mode is server-like for input and
  client-like for presentation.
- **The intro:** the race's opening shot and "Press X to skip" show at the start (harmless; the viewer may skip it).

## 7. The website
- **Codes:** on the match page (`/races/{run_key}`: "Replay ABCD-EFGH" with a Copy button, and "changed in 0.9.2"
  when the current build no longer plays it), on board rows with a log (a small replay icon), on profiles' recent
  matches. A code links to the match page with `?rider=N&heat=H` so a copied code carries the rider.
- **Later:** a link that opens the game (`ssx3plus://replay/ABCD-EFGH`, registered by the launcher), and a short
  "How to watch" line.

## 8. The hub: storage and API

- **Files:** at a race server's exit the hub copies `inputs.ssx3il` (its header and sum checked, as L4 does) to
  `/srv/ssx3/replays/<run_key>.ssx3il` (`--replays DIR`; 0600, uid ssx3), beside state/ and outside its nightly tar
  (14 copies of 1.2 GB would be 17 GB); a saved replay is also copied into state/ (small, backed up). A cap
  (`--replays-cap MB`, default 2,048) drops the oldest unsaved first. The top-10 logs (state/inputlogs/) stay as
  they are.
- **results.db schema 4:** `replays` (code, run_key, file, bytes, sha256, build, build_id, data_hash, tables_hash,
  track_hash, ticks, heats, created_at, expires_at, removed_at, removed_by, removed_reason), `replay_saves`
  (code, account_id, saved_at), `replay_builds` (code, build_id, result, first_bad_tick, checked_at).
- **The game's API (/v1, signed in):**
  - `GET /v1/replays/{code}`: `{code, run_key, track, event, format, heats, at, riders: [{slot, name, character, ai,
    place, value}], build, plays: true|false, changed_in, bytes}`; 404 `not_found` (unknown, expired, removed alike);
    429 over the limit.
  - `GET /v1/replays/{code}/log`: the file (`application/octet-stream`).
  - `PUT` / `DELETE /v1/replays/{code}/save`: a rider of the match saves or unsaves (20 saved each, Q-RY5).
  - `GET /v1/me/replays`: recent (the rider's last 20 matches) and saved.
  - `race.results` gains `replay` (the code, or null when no log).
- **The internal API:** `replay` (the code) on races and board rows; `POST /i/v1/replays/{code}/remove` and
  `/restore` (moderator, X-Actor, X-Reason, mod_log).
- **Ops:** `ssx3-ops replays-check [RELEASE]` (the re-check of 3.2 c, in the release's image as inputlog-check runs);
  `release-add` runs it once the release is in place; `replays` / `replays remove CODE REASON` on the admin socket.

## 9. Rounds

| Round | What | Size |
|---|---|---|
| RP1 | the viewer mode in the game from a file: net mode "viewer", frames from the log, the hash check and its stop, spectating's camera and HUD from tick 0, nametags from a side file, pause / speed / skip / restart, the results card; the log's version 2 (the motion hash, `hash_version`) in the race server and the re-run tool; Linux and Windows | M |
| RP2 | the hub: replays/ and schema 4, codes at a race's end, `race.results.replay`, /v1/replays, saves, the cap and expiry, `replays-check` and the release step, admin socket, self-tests | M |
| RP3 | the game's Replays page, Enter code, the Last match panel's code / Copy / Save / Watch, the download and the build answer, Track Packs' check | M |
| RP4 | the website: codes on the match page, board rows, profiles; Copy | S |
| later | the game's replay cameras (5.3), snapshots for instant seeking, old releases on demand (3.2 d), the URL scheme | |

RP1 first: it shows whether the viewer works on its own before any hub work.

## 10. Questions for the user

- **Q-RY1 How long to keep a replay?** Recommended: every match 30 days; a match a rider saved, while the current
  release still plays it (B in 2). Storage is small either way.
- **Q-RY2 Old replays at a release:** recommended: a replay keeps playing on later builds and stops itself where the
  race changed (measured: 6 of 7 release steps changed nothing for a Race and a Jam); the box re-checks the saved ones
  and marks the dead "changed in 0.9.x" (3.2 b + c). Keeping old releases to play old replays (3.2 d) is a bigger
  job: later, if wanted.
- **Q-RY3 Which events get a code?** Recommended: every match with a log, solo races with AI included; Free Ride not
  (no result, long sessions).
- **Q-RY4 Can a rider hide themselves in others' replays?** Recommended: no (the results name them already); Hide my
  stats keeps their matches off their profile; a moderator removes a replay on request.
- **Q-RY5 Save:** recommended: any rider of the match can save it; 20 saved replays per rider.
- **Q-RY6 0.9.x scope:** recommended: RP1-RP4 (viewer, hub, game page, website codes: about four rounds); the
  replay cameras, instant seeking and the URL scheme later.

**Answers (the user, 2026-12-17):** go ahead with the replays: all six recommendations (Q-RY1..6 as above; RP1-RP4
in 0.9.x, the later items later). Rounds RP1 (the viewer) and RP2 (the hub) run first, side by side; RP3 and RP4 after.

## 11. For the coordinator: the box's numbers (read only)

The alpha's match count and its real logs' sizes fill section 2's assumptions. Read only; no names printed:
```
sudo ssx3-ops admin records backup        # state/results.backup.db, a consistent copy (OPS.md (private notes) 6)
sudo python3 -I - <<'PY'
import sqlite3
c = sqlite3.connect("file:/srv/ssx3/state/results.backup.db?mode=ro", uri=True)
print("day, matches, humans, heats (finished or ended)")
for r in c.execute("SELECT date(started_at, 'unixepoch'), count(*), sum(humans), sum(heats) FROM races"
                   " WHERE outcome IN ('finished', 'ended') GROUP BY 1 ORDER BY 1"):
    print(*r)
print("kept top-10 logs: count, bytes, mean bytes, mean ticks, largest")
print(*c.execute("SELECT count(*), sum(bytes), avg(bytes), avg(ticks), max(bytes) FROM input_logs").fetchone())
PY
sudo rm -f /srv/ssx3/state/results.backup.db
sudo find /srv/ssx3/runs -name inputs.ssx3il -printf '%s\n' \
  | awk '{n++; s+=$1} END {print n, "logs in runs/,", s, "bytes"}'
```

**The box's numbers (read 2026-12-17, the coordinator):** 73 finished or ended matches over 6 days (28 on the busiest
day; the last 5 days 6, 5, 17, 28, 14). The 53 kept top-10 logs: 1.9 MB, 36 KB on average (22,600 ticks: 6:17), the
largest 172 KB; runs/ holds 61 logs, 2.0 MB. So every match for 30 days at the busiest day's rate: 28 x 36 KB x 30,
about 30 MB; a year of every match about 370 MB.

## 12. RP1: the viewer (round RP1, 2026-12-17)

Section 5 as built, from a file (RP3 adds the hub's Replays page, the download and Enter code):
- **The entry:** `ssx3.exe --replay FILE [--names FILE] [--slot N]` (Linux: `ssx3_host`). A constructor reads the
  command line before the others read the environment (as `--thumbs-run` does) and sets `SSX3_NET_REPLAY`,
  `SSX3_REPLAY_VIEW=1`, `SSX3_REPLAY_NAMES`, `SSX3_REPLAY_SLOT` and `SSX3_DEBUGFE` (the race loads from the debug
  front end, as a descriptor race does). The names' file holds the descriptor's own lines, `name <slot> <text>` (up to
  12 ASCII characters; names never travel in the log, 4.3): RP3 writes it from `GET /v1/replays/{code}`'s riders.
  The view starts on `--slot`, else the human slot whose player (not the bot) crossed first, else slot 0. Exit codes:
  0 left (Triangle, the card's Leave), 6 refused (the log can't play here: unreadable, another disc's data, other
  race tables, a descriptor this build refuses, its course not here; the reason logged as `[replay] REFUSED: ...`),
  7 the race changed (below).
- **Net mode "viewer"** (pc/net/netgame.cpp, `g.viewer`): the race server's input path (each tick's frame from the
  log, the AI from the seed, no socket: round L4's replay) with a client's presentation: `PcNetIsServer()` is 0, so
  the camera, HUD, nametags, heat standings, podium and sound are a client's; the slots' AUTO tags come from the log's
  flags (`PcNetSlotOnAuto`). The game's own pads are neutral from boot (the game never gets the viewer's presses); the
  PA is silent (pc/net/announcer.cpp: the camera moves from rider to rider, 5.3).
- **The check** (every 30 ticks, `ReplayHash`): on the log's own build (same build id) the state hash; on another
  build a version 2 log's motion hash (3.1); a version 1 log of another build has no hash that tells, so its finish
  crossings decide (each re-run crossing's heat, slot and tick against the log's, in order; one of the log's past
  due). A difference stops the race there: no tick after it, the picture held, the sound paused, and the message
  "This replay was made on <version>; the race changed here." (the build's label up to its "+") until a press or
  10 s, then exit 7. A state hash that
  differs where the motion hash matches is logged once (the hash's definition changed, not the race) and the replay
  plays on.
- **Track Packs:** the course by the descriptor's content hash, as online; failing that, a conversion of the course
  whose manifest's `board` names the log's hash (round AK's map) plays it, its hash put in the race's place
  (`PcNetTrackBoardKept`, pc/net/track.cpp; logged); where a reconversion changed the ride (round AK2's boards kept
  by the user's choice) the check stops the replay there. Only the board's own hash maps: a log made on a conversion
  that itself kept an older board (its hash not the board) needs that conversion. *(Round RH1, section 18: the map
  is the manifest's `replays` now, `PcNetTrackReplayKept`; the board opens no replay.)*
- **Cameras and HUD** (pc/net/spectate.cpp in viewer mode): spectating's chase camera and spectator HUD from the race's
  first tick, L1 / R1 round every rider still racing, the local slot's rider among them (its own camera while it
  rides); the label names the rider shown, whoever it is; the nametags over every human but the one shown.
- **Controls** (pc/net/replayview.cpp; player 1's pad and keys as bound, `PlatInputNeutralPresses`, so the prompts'
  glyphs are right):

  | Button | Does |
  |---|---|
  | L1 / R1 | the previous / next rider |
  | Cross or Start | pause / play (the frame held as the free camera's freeze, the sound paused) |
  | Circle | the speed: 1x, 2x, 4x, 0.5x (the vblank rate: every tick simulated and drawn); left / right step it, unlisted (the PS2 prompts have no glyph for them) |
  | Square | to the next heat's start, or to the end: 32 vblanks a tick, the race's pictures dropped, the effects muted ("SKIPPING"); Cross, Start or Square again stops it |
  | Select (View) | again from the start (the race abandoned and loaded again) |
  | Triangle | leave |

  A chip under the spectating label shows REPLAY with the speed, PAUSED or SKIPPING; the prompt bar shows at the
  start, while paused and 4 s after a press. While the race loads a press is the intro's skip, as online.
- **The end:** after a finish the podium plays (as online; Cross skips it: `PcNetPodiumSkip`, as the game's own skip
  never sees the viewer's press), then the results card: the course and event, each rider's
  place, name (the side file's; P<n> without one; a computer's character), AUTO, and time (m:ss.cc) or points, as the
  hub's results screen gives them; Cross watches again, Triangle leaves. A log that ends before the race does (a
  host's end, a run cut short) shows the card at its last tick. The game's own results and menus never show.
- **Version 2 of the log** (pc/net/inputlog.h; `kPcInputLogVersion` 2, the oldest read 1): after `hashes`, the lines
  `hash_version <state> <motion>` (`kStateHashVersion`, `kMotionHashVersion`: both 1) and `motion <count>` (0, or one
  per state hash); the motion hashes follow the state hashes in the payload and its sum. The motion hash: FNV-1a 64
  over the six riders' pos and vel group values of the state hash (groups r x 10 + 0 and + 2:
  `PcStateHashMotionGroup`), chained as the state hash is. It costs 16 B/s, 8 bytes every 30 ticks: +4.8 KB on a
  5-minute race (46.3 KB against version 1's 41.4 KB). The race server writes version 2; the game, the race server's
  replay, `inputlog_check.py` (versions 1 and 2, `--info` lists the motion hashes, `--tamper` keeps them) and the hub
  (round RP2's `inputlog_header`) read both.
- **The release check's server side** (13, RP2's TODO): the race server's replay takes `SSX3_NET_REPLAY_ANY_BUILD=1`
  (`inputlog_check.py --any-build`, `replays_check.py`): another build's log re-runs; a version 2 log's motion hash
  then decides (`[replay] MISMATCH: the motion hash of race tick T ...`; the motion line says "(they decide"), the
  state hash's differences logged only; a version 1 log's state hashes decide as before (replays_check.py tells a
  changed hash from a changed race by the crossings and results). `inputlog_check.py` reports "motion hashes N
  compared, D differ (another build's log: the motion hash decides)".

**Proof (round RP1):** the Linux game (-O0; the software back end's frames, local only) on fresh version 2 logs of
this build's race server (Linux loopbacks: one client on round RY's person-like pad, the other human slots on the bot),
each watched at 1x, 2x and 4x with rider switches, then skipped heat by heat to the end (every tick simulated and
hashed), the card, Leave:

| Event (log) | Ticks | Version 2 file | State hashes equal | Card |
|---|---|---|---|---|
| Race, Snow Jam, 6 slots | 18,083 | 46.3 KB (version 1: 41.4) | 602 of 602, twice (Watch again) | times |
| Jam, R&B, 4 slots, 3 heats | 32,109 | 72.6 KB | 1,070 of 1,070 | points |
| Showoff, The Junction, 2 slots, 3 heats | 14,349 | 29.8 KB | 478 of 478 | points |
| Track Packs Race, Garibaldi (Tricky) | 24,382 | 65.8 KB | 812 of 812 | times |
| Marathon, Peak 1, unfinished (ended by the test at 21:43) | 78,199 | 179.8 KB | 2,606 of 2,606 | at the log's end |

The motion hashes were equal at every check too. **Version 1 logs** (round RY's, 0.9.1) on this build: Race, Jam,
Showoff and the Marathon play to the end by the crossings, every state hash equal as well (602, 1,011 of a run
restarted at heat 2, 478, 1,982); Garibaldi's (course hash 8aaa40d4, before round AK's reconversion) plays through the
manifest's `board` on today's conversion (fcac10ec), 812 hashes equal. **Another build** (a test-only build with a
switch, not delivered) on the version 2 Race: plays by the motion hash (602 equal); a change to the state hash alone
(the timers group from tick 3,000) plays on (497 state hashes differ, the motion hash equal, logged once); a change to
the race (rider 0 moved 4 units at tick 3,000) stops at race tick 3,180 (the first check after it: the event clock
runs 180 ticks behind the race tick) with the message, exit 7. **The release check** on that build (`inputlog_check.py
--any-build`, `replays_check.py`'s own verdict): plays (MATCH), plays (the hash-only change), changed at 3,180,
unknown without `--any-build` (the build refusal), plays (the 0.9.1 log, by its state hashes). **L4's checks** with
this build's server: MATCH; 30 ticks of steering changed (sum redone) MISMATCH at race tick 3,000 (a single tick's
press reached nothing, as in L4); the sum kept REFUSED; another build id REFUSED. Controls (test presses,
`SSX3_REPLAY_TEST`): L1 / R1, the speeds, pause and play, skip to each heat, Select's restart mid-race and Watch
again, the podium's skip, Leave. Gates: elf_check byte-identical; classic identical at -O0 and -O2; the determinism
audit OK on both binaries at -O0 and -O2; trap 0; ODR within the baseline; fmt 0 SHORT; override 0; pun_check at the
baseline; net_selftest (the input log's version 2 round trip, a version 1 file read, version 3 refused); `hub_stub.py
--self-test` all suites OK on RP2's fork main with this round; the win32 and Linux builds link. **Windows (D3D11):**
not run: the user-game check found the user's game running under ~/ssx/play at each try (11:38 .. 11:55), so no
Windows game process was started; the win32 builds (-O0, -O2) link and pass the static gates above; the Windows run
(and net_selftest --win32) is left for the landing.

## 13. RP2: the hub (round RP2, 2026-12-17; HUB.md 61, OPS.md (private notes) 19)

Section 8 as built, with these details:
- **Codes:** 8 characters of the hub's code alphabet (A-Z and 2-9 without I, L, O, 0, 1: 31^8, about 8.5 x 10^11),
  from `secrets.SystemRandom`; typed in any case with dashes or spaces anywhere, shown ABCD-EFGH. A match gets its
  code at its end (`Race.finish`: race.results' `replay`), as a row with no file yet; the file comes at the race
  server's exit (`Race.keep_replay`, after L4's `keep_inputlog`): its header and sum checked (versions 1 and 2:
  round RP1's `hash_version H M` and `motion N` lines, the motion hashes after the state hashes), copied 0600 as
  `<run_key>.ssx3il`. A missing or damaged log, or a full cap, drops the code (logged); a code whose log has not
  come in 10 minutes answers 404. Which matches (Q-RY3): finished or ended; a crashed one only when its server wrote
  a log; never Free Ride, a failed start or a called-off race.
- **Schema 4** (`Records.SCHEMA_4`, `CREATE ... IF NOT EXISTS`: a schema-3 file gains the tables on open, one log
  line, nothing else changed; an older hub opens a schema-4 file and ignores them): section 8's `replays` plus
  `version` (the log's); `replay_saves`; `replay_builds (code, build, result, first_bad_tick, detail, checked_at)`,
  keyed by the build's label (SSX3_BUILD_REV: the X-SSX3-Build header, the release id), not its 32-bit id.
- **Retention** (Q-RY1; `replays_sweep` at the start and every 10 minutes): past its 30 days a replay goes, unless a
  rider saved it and the current release (the first `--builds` id) still plays it (not `changed` there). **The cap**
  (`--replays-cap`, 2,048 MB): before a new file goes in, the oldest unsaved replays (removed ones first among
  equals: by age) go; when every one is saved, the new one is not kept (logged). The saved replays' copies are in
  `state/replays-saved/` (the nightly backup); at the start the hub puts a saved replay's missing file back from its
  copy, drops the codes whose file is gone (none when no file at all is there: another folder, logged), removes stray
  files, and turns replays off (logged) when the folder can't be written.
- **`plays`** for the caller's X-SSX3-Build: `true` when made on that build or the release check found it plays
  there; `false` with `changed_in` (that build's version, e.g. `0.9.3`) and `changed_tick`; `null` when not checked
  (the game checks as it plays: 3.2 b).
- **The release check** (3.2 c; `tools/online/replays_check.py`, `ssx3-ops replays-check`, release-add runs it):
  each saved replay not yet checked on the release's build re-runs through `inputlog_check.py --any-build` on that
  release's race server. `plays`: MATCH, or (a version 1 log, which has no motion hash) only the state hashes differ
  while every crossing and heat result is equal; `changed`: any other difference (its first race tick), or a refusal
  for the simulation data or race tables hash; anything else (a time-out, a log version the server doesn't read, its
  build refusal) is `unknown` and not recorded. A replay made on that build plays with no re-run.
  **The race server's part is still to do:** `--any-build` hands the server `SSX3_NET_REPLAY_ANY_BUILD=1`, which the
  fork's `ReplayOpen` (pc/net/netgame.cpp) does not read yet (round RY's switch was a scratch change; pc/net is round
  RP1's): until it does, every saved replay of another build comes back `unknown`, nothing is recorded, and the
  game's own check stays the answer (TODO).
- **Limits** (4.4): the by-code calls (the info, the log, the save) count 30 a minute per account and per address,
  then 10 minutes locked (429 `rate_limited`, `retry_ms`), always (not only with `--alpha`). An unknown, expired,
  removed or malformed code answers the same 404 `not_found` ("No replay with that code.").
- **Privacy** (Q-RY4): the riders' names come from the results (`race_riders`: today's name, "Deleted rider", an AI
  rider by its character), never from the log; no account id in any reply; Hide my stats keeps a rider's recent
  matches, and so their codes, off their profile for others (the profile's `recent` is null); an account's deletion
  removes its saves (its rides stay, as its runs do); the export lists them (`replay_saves`).
- **Website (RP4):** `replay` on the internal API's races, race detail (and `replay_info`, any state), board rows,
  bests and profile recent rows; `GET /i/v1/replays/{code}`; `POST .../remove|restore` (mod_log `replay CODE`);
  web/contracts/internal-api.json lists them (schemas ReplayAdmin, ReplayCheck, ReplayReply, ReplayChanged).

**Proof (round RP2):** `hub_stub.py --self-test` all suites OK with the new `replays self-test` (HUB.md 61); the
internal self-test (the fixture deterministic with its replays) and `web/build.sh contract` (13 of 13, the new calls
included); the 0.9.2 hub's own `--fixture` results.db (schema 3, round LM's migration in it) opened by this hub:
schema 4, one log line, its 23 races, 95 runs and 96 rating events kept, a second open silent; the 0.9.2 hub then
opens the schema-4 file as before (it ignores the tables). A loopback race on this PC (release_race.sh's flow: this
hub with the 0.9.2 release's Linux race server and one headless client, fake_discord.py): Snow Jam, 1 human and 5
AI, 14,296 ticks; at the server's exit the hub logged `replay Q94H-P8XN` (5,176 bytes); a second account read
`GET /v1/replays/q94h-p8xn` (200: the run, Snow Jam, ready, plays true on 0.9.2, the six riders by the results' names,
the AI by their characters), downloaded `/log` (200, 5,176 bytes, version 1, the payload's size and FNV-1a sum hold),
was refused the save (403 `not_a_rider`), and the admin's `replays` listed it.

## 14. RP3: the game (round RP3, 2026-12-17; HUB.md 64)

Section 5 as built, with these details (the code: pc/hub/hubreplays.cpp, the hub's model and calls in hub.h / hub.cpp
/ hubhttp.cpp, the view in this process in pc/net/netgame.cpp's `PcNetHubReplay*`):
- **Where:** a **Replays** tab of its own after Records (Play, Riders, Records, Replays, Friends, Profile), not 5.1's
  Profile tab or a More entry: replays are past matches as the records are, L1 / R1 reach it, and the Play tab keeps
  one main action. Left: **Enter code** (the game's keyboard, "Replay code", the code alphabet's rules: no 0, 1, I,
  L or O; Ctrl+V and the prompt bar's Paste; any case, with or without the dash), then **Recent** and **Saved N/20**
  (`GET /v1/me/replays`): each row the track, the mode ("Big Air Showoff", "Slopestyle Jam, 2 heats"), the date, your
  place, and a chip: "Changed in 0.9.3" (`plays` false), "Preparing" (no log yet), "Saved" (on Recent). Square
  removes the focused Saved row. Right: the replay picked (Select on a row, a typed code; at the first look the
  list's first): the course picture, SSX 3 or the pack's name, the code, the riders by place (the hub's names: "AI
  rider", "Deleted rider", YOU, AUTO, the time or score), **Watch**, **Save** / **Remove from Saved** (a rider of the
  match only: `can_save`), **Copy code**. When it can't play here, Watch is dimmed and the reason shows in amber:
  "Preparing", "Changed in X", "Needs the SSX Tricky pack" (no course of that engine in the player's packs), "Update
  Track Packs to watch" (the manifest's hash of the course is another and its `replays` don't list the replay's:
  18; was its `board`),
  "Not available here" (a process that can't run a view). A 404 shows "No replay with that code" and the code.
- **The Last match card** (HUB.md 60) has a band at its foot when race.results' `replay` is set (66 px; the card
  that much taller): REPLAY, the code, Copy; Save / Saved; Watch, "Preparing" until the hub has the log, "Gone" on
  its 404.
- **Polling** (13's limit of 30 by-code calls a minute): a replay's info at most once a minute; while it is being
  saved every 3 s for 30 s, then every 15 s (a log that never comes answers 404 after 10 minutes). The lists are read
  at the records' age and again after a save.
- **Watching:** the log downloads into the save folder's `pc/replays/<CODE>-<sha12>.ssx3il` (written atomically by
  the Http worker; kept: watching it again downloads nothing while its size is the hub's `bytes`; the newest 30 logs
  stay), the riders' names beside it (`<CODE>.names`, RP1's side file: the humans' names today, "Deleted", ASCII, 12
  characters). Then RP1's viewer runs **in this process**: `PcNetHubReplayOpen()` starts the session the viewer
  process's boot would (net mode server with no socket, the log, the names, your slot or else the first finisher),
  its checks run in the next frames (the data hash, the log's version and build, the race tables, the descriptor, the
  course or a kept board), and the race loads from the front end as a hub race's does (`PcRaceFrontEndSubmit`, the
  custom page's case 23). The viewer's controls and results card are RP1's. A leave (Triangle, the card's Leave, a
  race that changed: exit 7's case) ends the race to the front end instead of the process (`PcReplayViewOutcome`);
  hook hub_return then opens the page the watch began on, the Replays tab (`kPcHubFocusReplays`) or the lobby on its
  Last match view, after the return screen ("Replay - Race"; your place when you rode in it, else the winner; "Back
  to Replays" / "Back to the lobby"; a replay left before its end shows the panel without standings). **Watch
  again** (the card's Cross) loads the race again from the page: no return screen, the music unchanged. The online
  loading screen says "Replay - <event>", every rider loads on this PC, and REPLAY with the code stands where the
  server was.
- **Refusals in words** (a toast; nothing exits): the viewer's refusal (exit 6's reasons) "Your game data differs
  from the replay's.", "This replay changed in this version.", "Update Track Packs to watch.", "This replay can't
  play here."; a race that changed during the watch (exit 7's case) "Replay stopped: the race changed in this
  version"; a download's error "Can't download the replay: <the hub's words>".
- **Errors** (hub.h, with the hub's words): `kPcHubReplayGone` "No replay with that code.", `kPcHubReplayNotReady`
  "The replay is still being saved.", `kPcHubReplaySaveLimit` "You have 20 saved replays. Remove one first.",
  `kPcHubReplayNotRider` "Only the match's riders can save it.", `kPcHubReplaysOff` "Replays are off right now.". The
  table also lacked round S3's four texts (`kPcHubGone`, `kPcHubSocialOff`, `kPcHubRateLimited`,
  `kPcHubPartyRefused`): `PcHubErrorText()` gave a null pointer for them; they have their words now.
- **Not yet:** a lobby race that starts while you watch can't hand off (a session runs): that slot rides on AUTO
  until the Rejoin tile (TODO). The website's code opens no page in the game (the URL scheme: 9's "later").

**Proof (round RP3):** Linux 4:3 dumps against the Fake hub (`replays:KIND`, HUB.md 64), each frame looked at: the
tab (Recent, Saved, a code typed, Changed in 0.9.3, Needs the SSX Tricky pack, Update Track Packs to watch with a
made-up pack manifest, a stranger's replay without Save, a gone code, the keyboard, the cap's refusal toast, none
yet, replays off, slow answers, a process that can't watch), the Last match band (Preparing, then Watch), and the
watch in this process with a real version 2 log (RP1's race0h6, another build: the motion hash decides): left at
tick 900 (back on the Replays tab, "Replay - Race" panel), watched to the end (18,083 ticks, 602 motion hashes
compared, 0 differ: MATCH; the results card's Leave, the standings, back on the tab), from the band (back on the
Last match view), and Watch again (back on the tab, the race loads again at once). Against hub_stub.py on loopback
(its `--fixture` state, a new account by the test sign-in): the empty lists, a fixture code's info (Snow Jam, 6
riders, made on 0.6.0, `plays` not checked), its log downloaded (454 bytes: the fixture's made-up log) and the
viewer's refusal as the toast "This replay can't play here." (no exit). Six tabs at 4:3 (Replays, and Friends with
social on) overlapped the ping chip: the tab row may shrink to 60 % now (was 80 %). The gates: determinism audit 0
findings at -O0 and -O2 (both binaries), traps 0, ODR in its baselines, fmt, override, pun at its baseline,
net_selftest passed, elf_check (the checksum, the hybrid build byte-identical). Not run: Windows (the D3D11 dumps at
16:9 and 21:9, the watch on Windows): the user's game was open throughout the round (TODO).

## 15. RP4: the website (round RP4, 2026-12-17; WEB.md 6.16)

Section 7 as built, with these details:
- **What shows:** a small chip, the code as `ABCD-EFGH` and a Copy button ("Copied"), nothing more (the user's
  labels-only rule): on the race page ("Replay" before it; "Changed in 0.9.3" when the current release no longer
  plays it), on a board's podium and rows (a "Replay" column; under the name on a phone), and after each of a
  profile's recent races (and the account page's). Section 7's "small replay icon" on board rows became the same
  chip, and its `?rider=N&heat=H` link is not built (a code opens on the best-placed human, 4.1); the "open in game"
  link and "How to watch" stay later. No download link.
- **None** where the hub's `replay` is null: removed, expired, still saving, Free Ride, a hub before RP2; and none on
  a profile whose rider hides their stats (4.2, Q-RY4: the page reads no races for others). A race page whose replay
  is still saving isn't kept in the anonymous output cache.
- **Copy** is a small same-origin script (`js/copy.js`, one click handler on the document), so the static pages need
  no circuit; where the clipboard is refused the code is selected instead.
- **The moderator** (4.4): a race's admin page shows its replay in any state (`replay_info`), and staff with
  runs.moderate remove or restore it with a reason (`POST /i/v1/replays/{code}/remove|restore`, X-Actor, X-Reason;
  the website's audit log `replays.remove|restore`, the hub's mod_log `replay CODE`). No own-match guard yet: the race
  read names no accounts (TODO).
- **RP2's contract** needed no change.

**Proof (round RP4):** `web/build.sh ci` green (components 390, 40 new; contract 14, 1 new; e2e 153 + 1 skipped, 5
new); screenshots at 1440 and 390 of the board, the race, a profile and the admin's race page (removed, ready),
looked at.

## 16. RM1: the watched rider's effects, the back button (round RM1, 2026-12-21)

The user's 0.9.9 reports: (1) in a replay, the main player's (the viewer's slot's) out-of-bounds warp or manual
respawn hit the watched rider's camera, and the dynamic music zones did the same: every effect of the kind must
follow the rider watched; (2) the viewer's Triangle / Circle prompts ignored Options > Controls > General > Menu back
button (a regression from the controls rework, round C2).

**The reset's white fade.** A reset (the reset button, an automatic one: out of bounds, a bad crash;
`cRider::checkForReset`) fades its rider's view to white and back (`cResetControl::gainFocus`: two white
`cFade_TObj` on the view's `cTransitionMan`, driven by the rider's `FadePercent`; only for a local rider with a view,
`shouldTransition`). The viewer's slot rider is the local rider, so its resets whitened the rider shown, and the
shown rider's own resets drew nothing. Now, at the render only (pc/net/spectate.cpp; the simulation and the
transition manager's state untouched): while the view is on another rider W, the local rider's reset fade is not
drawn (hook `transition_alpha`, `PcNetSpectateTransitionAlpha`: the transition whose external time is its
`FadePercent`), and W's reset draws the same fade (white, in over the first half of `FadePercent`, out over the
second) in the transitions' layer under the HUD. The same holds when spectating after the finish online.

**Every other effect of the kind, checked:**

| Effect | Follows | How |
|---|---|---|
| The chase camera, its snap at a reset | the rider shown | spectate (RP1); `cleanupAfterPutAt`'s snap moves only the camera that follows that rider (the result camera and the splash reset at any rider's reset are the game's, for computers too) |
| The reset's white fade | the rider shown | new (above) |
| Fog, the screen tint, the world painter's light glow | the camera | `cVisualEffectsMan::commonUpdate` by the camera's place (round MW) |
| Lightning, the sky | the rider shown | round MW (`world_flash`, `PcNetViewRider`) |
| Snow splashes and impacts | the camera | by distance |
| The rider's own sounds (the reset sound included) | the rider shown | round SS (AUDIO.md) |
| Music zones, mix and ambience regions, the music's dip after a crash or reset, its duck in a long air, the crowd's fall cheer | the rider shown | new (AUDIO.md, "The watched rider's music and crowd") |
| Free Ride's finish-zone song change | the rider shown | new (FREERIDE.md 8) |
| Rumble | the rider shown | new: the pad gets the shown human's motors (`PcRaceRouteRumble`), none while a computer is shown (no pad); a live spectator's pad never rumbles (round SV1, unchanged) |
| The HUD (panel, tracker, boost bar) | the rider shown | spectate (RP1, SS) |
| The finish's music, the PA | the local player | rounds HS, ANN (the PA is silent while watching) |
| A world script's camera shake (`CameraShakeFunc`) | the local rider's distance | left (TODO.md (private notes)): the shakes come from a few course scripts |

**The back button.** The viewer holds the game's pads neutral and reads player 1's presses itself
(`PlatInputNeutralPresses`), and those came from the bindings, while its prompts (the menu context) show the menu
layout: with Menu back = Circle the Leave prompt showed Circle, but Circle cycled the speed and Triangle left.
`PlatInputNeutralPresses` now gives, in the menu context (not classic), the menus' presses (CONTROLS.md 12.1), so
the viewer's Leave is Circle and its Speed Triangle with Circle back, as its prompts say, and the keyboard's are the
menu keys the prompts show (Esc / Backspace leave, R the speed).

**Measured** (Linux -O2, software frames; a loopback race on Snow Jam, 2 humans and 4 computers; slot 0 presses
reset at race ticks 1,200, 2,400 and 3,600 and takes an automatic reset at 3,438; the viewer of its log):
- Slot 0 watching slot 1: on fork main the screen went white over slot 1 at each of slot 0's resets (mean luma 166 ->
  238 at the peak); with RM1 the same frames stay as they were (the four "not drawn" lines; luma 168).
- Slot 1 watching slot 0: on fork main nothing showed at slot 0's resets; with RM1 its white fade (luma 175 -> 240).
- Every run MATCH (state and motion hashes, 0 differ). Frames in the round's scratch (final/shots).

## 17. A solo event's restart in a replay (round SR1, 2026-12-21; MODES_ONLINE.md 28)

A restarted solo event's input log holds every attempt's frames from tick 0: a re-run must simulate them. The log's
heats line starts at the run's first tick (R + 2), and its finish lines are the run's. The viewer fast-forwards from
the start to that tick when it is after tick 0, as its skip does (pc/net/netgame.cpp ReplayFrame skips the attempts
before it), so a kept run's replay opens on the run. Square then skips through the run's own heats. The hub's
kept log and replay need no change.

## 18. Replays across a conversion (round RH1, 2026-12-21; LEADERBOARDS.md 14.5, PACKAGING.md)

Round PF1 re-converted Alaska, Megaplex, Mesa and Untracked (importer 51, TRICKY.md 51) without changing their race,
and the boards carried over. But Alaska's and Mesa's replays saved on 0.9.3-0.9.9 stopped playing:

- **Why only those two.** A log carries its conversion's content hash; the viewer mapped a log only when that hash
  was the new conversion's `board` (3.1, `PcNetTrackBoardKept`). Alaska's and Mesa's 0.9.3-0.9.9 conversions
  (importer 50, round AK2) themselves kept 0.9.1's boards, so PF1's `board` is 0.9.1's hash, not the logs'
  (ac777dce, c9fb8e24). Megaplex's and Untracked's boards are their 0.9.9 hashes, the logs' own, so theirs mapped.
- **The race server had no map at all.** Its re-run (inputlog_check, the box's replays-check) loads the course by
  the log's hash and stopped at the start on any other conversion: every re-converted course's saved replay was
  `unknown` at a release check, so a release could never mark it `plays`.
- **A board is no proof.** AK2 kept the boards though the ride changed (the user's choice): a log of 0.9.1's
  Alaska re-run on a later conversion is another race. The board map played it anyway (the hash check stopped it
  at the first difference).

**The rule.** A conversion plays a log of another conversion's hash only when the race is proven identical:
compare_runs identical on the course (PF1's re-run, TRICKY.md 51.4) and a real saved log of the old conversion
MATCH on the new one. tools/tracks/convert_pack.py's `REPLAYS_KEPT`, beside BOARDS_KEPT, lists per pack and course
{a conversion's content hash: [the hashes whose races it re-runs identically]}; the manifest carries it as the
track's `replays` (PACKAGING.md), and check_pack refuses a list the converter does not make. Never a blanket list of
the course's hashes: a converter change to a listed course states its own list after its own check. PF1's lines: each
importer 51 conversion plays its 0.9.9 conversion's replays (Alaska ac777dce, Mesa c9fb8e24, Megaplex 95c3ebb6,
Untracked 62d32c80). Not Alaska's and Mesa's 0.9.1 / 0.9.2 conversions: their ride differs (AK2).

**Where it applies.** pc/net/track.cpp `PcNetTrackReplayKept` (the course's files must hash to the manifest's
`hash`, or the list proves nothing) and `PcNetTrackReplaysListed`, in place of `PcNetTrackBoardKept`:

- the viewer (`--replay` and the hub's view; ViewerOpen): the race loads the listed conversion, logged;
- the Replays tab's course check (pc/hub/hubreplays.cpp CourseNeeds): such a replay is watchable, not "Update Track
  Packs to watch";
- the race server's re-run (netgame.cpp Open; race.cpp's SSX3_RACE load, only with SSX3_NET_REPLAY): so
  inputlog_check and replays-check re-run it; inputlog_check prints a `course:` line, and a refusal now names the
  server's FATAL line;
- `ssx3-ops inputlog-check` passes the release's own Track Packs set (OPS.md (private notes) 18), so `--release` re-runs an earlier
  release's run on its conversion.

The hub needs nothing: it serves the log and the release check's verdict (`plays`). **Stricter than before:** a
kept board opens no replay. Alaska's and Mesa's 0.9.1 / 0.9.2 logs (no replay code: codes start at 0.9.3) are
refused up front instead of stopping at the first difference.

**Measured** (real replays made on the 0.9.9 release's hub, server and Linux client on 0.9.9's conversion, then
checked on RH1's build and conversion; fork main before RH1 beside it):

| Check | Alaska 6KQF (26,758 ticks) | Mesa S48U (17,387) | Megaplex AKXU (26,693) | Fork main |
|---|---|---|---|---|
| viewer `--replay` | MATCH, 891 / 0 | MATCH, 579 / 0 | MATCH, 889 / 0 | Alaska, Mesa refused |
| hub: save, Saved, watch | MATCH | MATCH | MATCH | - |
| inputlog_check `--any-build` | MATCH | MATCH | MATCH | stopped (FATAL) |
| replays-check (3 saved) | plays | plays | plays | 3 unknown |

(state hashes compared / differing; the motion hashes the same.) The hub (RH1's hub_stub, the 0.9.9 records copied)
listed the three as Track Packs courses, ready and watchable, and after the verdicts as playing; the board rows
(0.9.1's Alaska and Mesa boards, Megaplex's 0.9.9 board) kept their runs with their logs. Refused as they should be:
a log carrying Alaska's board hash (fork main played it through the board map), a manifest without the line, and a
manifest whose `hash` is not the files'. The 0.9.9 server re-runs its logs on the old set and stops on the new one,
hence the ops change. Untracked: no 0.9.9 Slopestyle replay was made (the 0.9.9 hub's test steps could not pick its
Slopestyle); a real 0.9.9 Free Ride log of it (36,002 ticks; Free Ride keeps no replay) loads the listed conversion
and re-runs all of it with no difference with `SSX3_SIT_START=0`. Without that switch it differs at tick 30 on the old
and the new conversion alike: round GS1's sit-down start, a build change (RIDER.md), which by its code also changes
Untracked's Slopestyle (game mode 6, a countdown; Tricky's and SSX's Untracked): such replays from 0.9.9 and before
re-run another race on a build with GS1, whatever the conversion (notes/TODO.md (private notes)). *(Round GS1b, section 19: the start
now rides on the descriptor's `sit_start 1`, so these logs re-run as raced; and no Untracked Slopestyle replay exists:
the course has no Showoff clock, so the hub never offered it online.)*

## 19. The sit-down start in old logs (round GS1b, 2026-12-21; port/RIDER.md "The sit-down start", MODES_ONLINE.md 27)

Round GS1 changed how some starts run (every Free Ride sits until its player pushes up; Tricky's Untracked and Trick
Tutorial and SSX (2000)'s Untracked sit through a countdown, up at GO) and keyed it on nothing a log records, against
3.1's rule. So a log made before it re-ran another race on a build with it (section 18's Free Ride log, at tick 30).

**Which online events it reaches** (measured on the 0.9.9 hub, whose rules fork main's hub keeps):

| Course | Its worlds, Showoff clock | Online events (lobby, matchmaker) | Board / replay / kept log |
|---|---|---|---|
| Tricky's Untracked | freestyle, rival, free ride; no clock | Free Ride only (Slopestyle needs the clock) | none |
| Tricky's Trick Tutorial | big air, free ride; no clock | Free Ride only (no Big Air on a pack track) | none |
| SSX (2000)'s Untracked | free ride | Free Ride only | none |
| Every course's Free Ride | | private lobbies only, never the matchmaker | none: `board_of` "Free Ride (no objective)", `replay_reserve` never Free Ride, kept logs are top-10 runs only |

So no board, saved replay or kept log was ever made of an event the new start changes, and the box's replays-check
and inputlog-check never meet one. What it did reach: each Free Ride's own server log (runs/<race>/inputs.ssx3il)
and anyone re-running one (the viewer's `--replay`, inputlog_check), and offline the countdown courses' Slopestyle
from the Track Packs menu, which keeps no log.

**The fix: `sit_start 1` in the descriptor.** The race server adds the line to every descriptor it makes (pc/net/
netgame.cpp ReadDescriptor: the text its clients take and its input log keeps), and race.cpp's own load of the same
file does too; a kept log's re-run (SSX3_NET_REPLAY) adds nothing: the log's own descriptor decides. pc/sitstart.cpp
then runs the sit-down start in a descriptor race only with the line (pc/net/race.h `PcRaceSitStart`), the old
starts without it, the same on every machine; the viewer, the server's re-run, inputlog_check and replays-check (which
runs inputlog_check) honour it with no change of their own. SSX3_SIT_START=0 is no longer needed for an old log: it
now only keeps the line out of a descriptor made on that machine and the menus' races on the old starts. The hub
writes nothing; the client's rules line leaves the key out (hub_check compares it with the hub's descriptor). No
protocol change (16): the line travels in the accept's descriptor, whose builds already match. A build before GS1b
refuses a log with the line (an unknown key), as it should: it cannot ride the new start. Fork main's dev logs made
between GS1 and GS1b (no release had GS1: 0.9.9 is the box's) re-run with the old start: not for the box.

**Measured** (GS1b on fork main 4a0e6391, Linux -O2; real 0.9.9 logs from the 0.9.9 release's hub and race server and
a Linux client of its commit, 2 humans, a 300 s session each, on 0.9.9's conversion of the packs):

| Log (Free Ride, 18,002 ticks) | Fork main before GS1b (viewer, inputlog_check) | GS1b (viewer, inputlog_check) |
|---|---|---|
| 0.9.9, Tricky's Untracked | MISMATCH at race tick 30 (600 of 600 motion hashes differ) | MATCH: 600 motion and 600 state hashes, 0 differ; the load logs `no sit_start, the old ones` |
| 0.9.9, Peak 1 (an SSX 3 course: every Free Ride sits) | MISMATCH at race tick 30 | MATCH (as above) |
| 0.9.9, SSX (2000)'s Untracked | MISMATCH at race tick 30 | MATCH (as above) |
| GS1b's own, Tricky's Untracked through the hub | refused: unknown key "sit_start" | MATCH; the descriptor in the log has `sit_start 1`, the hub's race.txt and the clients' rules line have not, both riders sat and got up |
| the same log with the line taken out (the sum redone) | | MISMATCH at race tick 30: the line alone decides |

No SSX3_SIT_START anywhere in these runs. The viewer has no end for a Free Ride (it goes back to the menus at the
session's timer, its "[replay] done" line then given on exit), as before.

**The boards.** None to carry over: no online board exists on Untracked (either game) or the Trick Tutorial, as no
boarded event runs there, and Free Ride has no board anywhere. If the user later opens Slopestyle there online (a
Showoff clock for Untracked), its board starts with GS1b's start and needs no epoch. Offline, Track Packs' Slopestyle
on Untracked (SSX 3's Happiness Jam, game mode 6) keeps each player's own best in pc/tracks.txt: the old start sends the riders off on the event's first tick with no warning,
GS1's sits through the 3 s countdown and pushes off at GO! at the gate's 20 km/h (GS1's measurement: the get-up ends
on GO!'s first frame), both with the event's 300 s from the let-go. That moves a run's start by under a second in a
5-minute points event: comparable, by the code and GS1's timing (not measured here: the race server
refuses game mode 6 on a pack's freestyle world, and Track Packs' own start has no scripted path). Whether those
local bests carry over is the user's call; nothing in them records the start.

**Round GS1c (2026-12-22): `sit_start 2`.** The countdown start changed again (port/RIDER.md "The countdown start's
roll": the riders pushed off at their get-up's halfway, tick 131, controls at GO), so it took a new value, as 3.1's
rule asks: the race server writes `sit_start 2` since GS1c (pc/net/race.h kPcSitStartVersion), `sit_start 1` keeps
GS1's held get-up exactly (pc/sitstart.cpp HeldGetup), Free Ride is the same under both. Measured (GS1c on fork main
2863aa93, Linux -O2; real 0.9.10 logs from a 0.9.10 build, commit 8a2921d7, its server and 2 Linux clients, and
GS1c's own; Tricky's Untracked; inputlog_check `--any-build` for a log of the other build):

| Log | Re-run on 0.9.10 | Re-run on GS1c |
|---|---|---|
| 0.9.10 Jam (descriptor, 2 humans; `sit_start 1`; 0 bad hashes on both clients) | MATCH | MATCH: 544 motion and 544 state hashes, 0 differ; finish crossings equal |
| the same log set to `sit_start 2` (the sum redone) | refused: "sit_start 2 (0-1)" | MISMATCH at race tick 150 (the first hash after the push): the line decides |
| GS1c Jam (`sit_start 2`; 0 bad hashes on both clients) | | MATCH: 592 hashes, 0 differ |
| the same log set to `sit_start 1` | | MISMATCH at race tick 150 |
| GS1c Jam, a Windows D3D11 client and a Linux client (`sit_start 2`) | | 0 bad hashes on both; the clients' countdown traces identical tick by tick |
| 0.9.10 and GS1c Free Rides (2 humans each), each under 1 and 2 | | MATCH (4 of 4) |

The boards: still none on these courses (above); offline, Track Packs' Untracked Slopestyle runs now start about 8 m
and 46 km/h further on at GO than GS1's, with the event's 300 s from the let-go as before: whether the local bests
in pc/tracks.txt carry over stays the user's call (notes/TODO.md (private notes)).
